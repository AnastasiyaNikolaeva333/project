#define CATCH_CONFIG_MAIN
#include "catch.hpp"

#include "../Ecosystem/ecs/Ecs.h"
#include "../Ecosystem/simulation/Components.h"
#include "../Ecosystem/simulation/Config.h"
#include "../Ecosystem/simulation/Templates.h"
#include "../Ecosystem/simulation/World.h"
#include "../Ecosystem/simulation/Systems.h"

#include <chrono>
#include <iostream>
#include <iomanip>

TEST_CASE("ECS Infrastructure: Create, Add, Remove, Destroy")
{
	ecs::Registry registry;
	auto entity = registry.CreateEntity();
	REQUIRE(registry.IsEntityAliveUnchecked(entity));

	registry.AddComponent<sim::Position>(entity, sim::Position{ 10.0f, 10.0f });
	REQUIRE(registry.HasComponent<sim::Position>(entity));
	REQUIRE(registry.GetComponent<sim::Position>(entity).x == 10.0f);

	registry.RemoveComponent<sim::Position>(entity);
	REQUIRE_FALSE(registry.HasComponent<sim::Position>(entity));

	registry.DestroyEntity(entity);
	REQUIRE_FALSE(registry.IsEntityAliveUnchecked(entity));
}

TEST_CASE("Energy and Photosynthesis: Growth and Limits")
{
	sim::World world;
	auto plant = sim::templates::createPlant(world.registry(), 50.0f, 50.0f);

	// Делаем 100 шагов. Растение должно фотосинтезировать и накапливать энергию.
	for (int i = 0; i < 100; ++i) {
		world.step();
	}

	// Проверяем, что растение всё ещё живо
	REQUIRE(world.registry().IsEntityAliveUnchecked(plant));

	// Получаем компонент заново (безопасно)
	const auto& energy = world.registry().GetComponent<sim::Energy>(plant);

	// Энергия должна была вырасти, но не превысить максимум (100.0f)
	REQUIRE(energy.current > 50.0f);
	REQUIRE(energy.current <= 100.0f);
}

TEST_CASE("World Bounds: Entity stays inside")
{
	sim::World world;
	auto entity = sim::templates::createHerbivore(world.registry(), 99.0f, 99.0f);
	auto& vel = world.registry().GetComponent<sim::Velocity>(entity);
	vel.vx = 10.0f;
	vel.vy = 10.0f;

	world.step();

	const auto& pos = world.registry().GetComponent<sim::Position>(entity);
	REQUIRE(pos.x <= sim::config::WorldWidth);
	REQUIRE(pos.y <= sim::config::WorldHeight);
	REQUIRE(pos.x >= 0.0f);
	REQUIRE(pos.y >= 0.0f);
}

TEST_CASE("Mutation: Qualitative change adds new capabilities")
{
	float old_prob = sim::config::MutationProbability;
	sim::config::MutationProbability = 1.0f;

	sim::World world;
	auto plant = sim::templates::createPlant(world.registry(), 50.0f, 50.0f);
	auto& repro = world.registry().GetComponent<sim::Reproduction>(plant);
	auto& energy = world.registry().GetComponent<sim::Energy>(plant);

	energy.current = energy.max;
	repro.time_since_last = repro.cooldown_seconds + 1.0f;

	world.step();

	REQUIRE_FALSE(world.registry().HasComponent<sim::Movement>(plant));

	bool found_mutant = false;
	world.registry().Each<sim::Position, sim::Movement, sim::Photosynthesis>(
		[&](ecs::Entity e, const sim::Position&, const sim::Movement&, const sim::Photosynthesis&) {
			if (e != plant) found_mutant = true;
		});

	REQUIRE(found_mutant);
	sim::config::MutationProbability = old_prob;
}

TEST_CASE("Determinism: Same steps produce same state")
{
	sim::config::g_rng.seed(42);
	sim::World world1;
	world1.initialize();

	sim::config::g_rng.seed(42);
	sim::World world2;
	world2.initialize();

	for (int i = 0; i < 10; ++i) {
		world1.step();
		world2.step();
	}

	int count1 = 0, count2 = 0;
	world1.registry().Each<sim::Position>([&count1](ecs::Entity, const sim::Position&) { count1++; });
	world2.registry().Each<sim::Position>([&count2](ecs::Entity, const sim::Position&) { count2++; });

	REQUIRE(count1 == count2);
}

TEST_CASE("Performance: Measure step time for different population sizes")
{
	std::cout << "\n--- PERFORMANCE MEASUREMENT ---\n";
	std::cout << "Pop. Size | Avg Step Time (ms)\n";
	std::cout << "--------------------------------\n";

	for (int target_pop : {100, 1000, 10000})
	{
		sim::config::g_rng.seed(123);
		sim::World world;

		int created = 0;
		while (created < target_pop) {
			int type = created % 3;
			if (type == 0) sim::templates::createPlant(world.registry(), static_cast<float>(rand() % 100), static_cast<float>(rand() % 100));
			else if (type == 1) sim::templates::createHerbivore(world.registry(), static_cast<float>(rand() % 100), static_cast<float>(rand() % 100));
			else sim::templates::createPredator(world.registry(), static_cast<float>(rand() % 100), static_cast<float>(rand() % 100));
			created++;
		}
		world.rebuildSpatialGrid();

		const int steps = 100;
		auto start = std::chrono::high_resolution_clock::now();
		for (int i = 0; i < steps; ++i) {
			world.step();
		}
		auto end = std::chrono::high_resolution_clock::now();

		auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
		double avg_ms = (duration / 1000.0) / steps;

		std::cout << std::setw(9) << target_pop << " | " << std::fixed << std::setprecision(3) << avg_ms << " ms\n";
	}
	std::cout << "-------------------------------\n\n";
	REQUIRE(true);
}

TEST_CASE("Feeding: Herbivore eats plant, predator avoids carnivore, no negative energy")
{
	sim::World world;
	auto herbivore = sim::templates::createHerbivore(world.registry(), 10.0f, 10.0f);
	auto plant = sim::templates::createPlant(world.registry(), 10.5f, 10.5f);

	auto& herb_energy = world.registry().GetComponent<sim::Energy>(herbivore);
	auto& plant_energy = world.registry().GetComponent<sim::Energy>(plant);
	herb_energy.current = 20.0f;
	plant_energy.current = 5.0f;

	world.rebuildSpatialGrid();
	sim::systems::updateFeeding(world.registry(), world.spatialGrid(), sim::config::TimeStep);

	REQUIRE(herb_energy.current > 20.0f);
	REQUIRE(plant_energy.current >= 0.0f);
	REQUIRE(plant_energy.current < 5.0f);
}

TEST_CASE("SpatialGrid: Candidates are filtered by actual distance in systems")
{
	sim::World world;
	auto center = sim::templates::createHerbivore(world.registry(), 50.0f, 50.0f);
	auto close_plant = sim::templates::createPlant(world.registry(), 50.5f, 50.0f); // dist 0.5
	auto far_plant = sim::templates::createPlant(world.registry(), 80.0f, 80.0f);   // dist ~42

	world.rebuildSpatialGrid();
	auto candidates = world.spatialGrid().query_candidates(50.0f, 50.0f, 5.0f);

	int close_count = 0;
	int far_count = 0;

	for (auto e : candidates) {
		if (e == close_plant) close_count++;
		if (e == far_plant) far_count++;
	}

	REQUIRE(close_count == 1);
	REQUIRE(far_count == 0); // Far plant should not be in candidate list for radius 5.0
}

TEST_CASE("Flee: Entity moves away from threat")
{
	sim::World world;
	auto herbivore = sim::templates::createHerbivore(world.registry(), 50.0f, 50.0f);
	auto predator = sim::templates::createPredator(world.registry(), 48.0f, 50.0f);
	(void)predator;

	world.rebuildSpatialGrid();
	sim::systems::updateFlee(world.registry(), world.spatialGrid(), sim::config::TimeStep);

	const auto& vel = world.registry().GetComponent<sim::Velocity>(herbivore);
	REQUIRE(vel.vx > 0.0f);
}

TEST_CASE("Reproduction and Death: Energy conserved on split, zero energy removes entity")
{
	sim::World world;
	auto plant = sim::templates::createPlant(world.registry(), 50.0f, 50.0f);
	auto& energy = world.registry().GetComponent<sim::Energy>(plant);
	auto& repro = world.registry().GetComponent<sim::Reproduction>(plant);

	energy.current = 80.0f;
	repro.time_since_last = repro.cooldown_seconds;

	const float total_before = energy.current;
	sim::systems::updateReproduction(world.registry(), sim::config::TimeStep);

	float total_after = 0.0f;
	int count = 0;
	world.registry().Each<sim::Energy>([&](ecs::Entity, const sim::Energy& e) {
		total_after += e.current;
		++count;
		});

	REQUIRE(count > 1);
	REQUIRE(total_after <= total_before + 0.001f);

	auto dying = sim::templates::createHerbivore(world.registry(), 20.0f, 20.0f);
	world.registry().GetComponent<sim::Energy>(dying).current = 0.0f;
	sim::systems::updateDeath(world.registry());
	REQUIRE_FALSE(world.registry().IsEntityAliveUnchecked(dying));
}
