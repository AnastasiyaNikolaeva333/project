#define CATCH_CONFIG_MAIN
#include "catch.hpp"

#include "../Ecosystem/ecs/Ecs.h"
#include "../Ecosystem/simulation/Components.h"
#include "../Ecosystem/simulation/Config.h"
#include "../Ecosystem/simulation/Systems.h"
#include "../Ecosystem/simulation/Templates.h"
#include "../Ecosystem/simulation/World.h"

#include <chrono>
#include <iomanip>
#include <iostream>
#include <random>

TEST_CASE("ECS Infrastructure: Create, Add, Remove, Destroy")
{
	ecs::Registry registry;
	const auto entity = registry.CreateEntity();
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
	const auto plant = sim::templates::CreatePlant(world.Registry(), 50.0f, 50.0f);

	for (int i = 0; i < 100; ++i)
	{
		world.Step();
	}

	REQUIRE(world.Registry().IsEntityAliveUnchecked(plant));

	const auto& energy = world.Registry().GetComponent<sim::Energy>(plant);
	REQUIRE(energy.current > 50.0f);
	REQUIRE(energy.current <= 100.0f);
}

TEST_CASE("Feeding: Herbivore eats plant, no negative energy")
{
	sim::World world;
	const auto herbivore = sim::templates::CreateHerbivore(world.Registry(), 10.0f, 10.0f);
	const auto plant = sim::templates::CreatePlant(world.Registry(), 10.5f, 10.5f);

	auto& herbEnergy = world.Registry().GetComponent<sim::Energy>(herbivore);
	auto& plantEnergy = world.Registry().GetComponent<sim::Energy>(plant);
	herbEnergy.current = 20.0f;
	plantEnergy.current = 5.0f;

	world.RebuildSpatialGrid();
	sim::systems::UpdateFeeding(world.Registry(), world.SpatialGrid(), sim::config::TimeStep);

	REQUIRE(herbEnergy.current > 20.0f);
	REQUIRE(plantEnergy.current >= 0.0f);
	REQUIRE(plantEnergy.current < 5.0f);
}

TEST_CASE("SpatialGrid: Candidates are filtered by actual distance")
{
	sim::World world;
	const auto center = sim::templates::CreateHerbivore(world.Registry(), 50.0f, 50.0f);
	const auto closePlant = sim::templates::CreatePlant(world.Registry(), 50.5f, 50.0f);
	const auto farPlant = sim::templates::CreatePlant(world.Registry(), 80.0f, 80.0f);
	(void)center;

	world.RebuildSpatialGrid();
	const auto candidates = world.SpatialGrid().QueryCandidates(50.0f, 50.0f, 5.0f);

	int closeCount = 0;
	int farCount = 0;

	for (const auto e : candidates)
	{
		if (e == closePlant) ++closeCount;
		if (e == farPlant) ++farCount;
	}

	REQUIRE(closeCount == 1);
	REQUIRE(farCount == 0);
}

TEST_CASE("World Bounds: Entity stays inside")
{
	sim::World world;
	const auto entity = sim::templates::CreateHerbivore(world.Registry(), 99.0f, 99.0f);
	auto& vel = world.Registry().GetComponent<sim::Velocity>(entity);
	vel.vx = 10.0f;
	vel.vy = 10.0f;

	world.Step();

	const auto& pos = world.Registry().GetComponent<sim::Position>(entity);
	REQUIRE(pos.x >= 0.0f);
	REQUIRE(pos.x <= sim::config::WorldWidth);
	REQUIRE(pos.y >= 0.0f);
	REQUIRE(pos.y <= sim::config::WorldHeight);
}

TEST_CASE("Flee: Entity moves away from threat")
{
	sim::World world;
	const auto herbivore = sim::templates::CreateHerbivore(world.Registry(), 50.0f, 50.0f);
	const auto predator = sim::templates::CreatePredator(world.Registry(), 48.0f, 50.0f);
	(void)predator;

	world.RebuildSpatialGrid();
	sim::systems::UpdateFlee(world.Registry(), world.SpatialGrid(), sim::config::TimeStep);

	const auto& vel = world.Registry().GetComponent<sim::Velocity>(herbivore);
	REQUIRE(vel.vx > 0.0f);
}

TEST_CASE("Reproduction and Death: Energy conserved on split, zero energy removes entity")
{
	sim::World world;
	const auto plant = sim::templates::CreatePlant(world.Registry(), 50.0f, 50.0f);
	auto& energy = world.Registry().GetComponent<sim::Energy>(plant);
	auto& repro = world.Registry().GetComponent<sim::Reproduction>(plant);

	energy.current = 80.0f;
	repro.timeSinceLast = repro.cooldownSeconds;

	const float totalBefore = energy.current;
	sim::systems::UpdateReproduction(world.Registry(), sim::config::TimeStep);

	float totalAfter = 0.0f;
	int count = 0;
	world.Registry().Each<sim::Energy>([&](ecs::Entity, const sim::Energy& e) {
		totalAfter += e.current;
		++count;
		});

	REQUIRE(count > 1);
	REQUIRE(totalAfter <= totalBefore + 0.001f);

	const auto dying = sim::templates::CreateHerbivore(world.Registry(), 20.0f, 20.0f);
	world.Registry().GetComponent<sim::Energy>(dying).current = 0.0f;
	sim::systems::UpdateDeath(world.Registry());
	REQUIRE_FALSE(world.Registry().IsEntityAliveUnchecked(dying));
}

TEST_CASE("Mutation: Qualitative change adds new capabilities")
{
	const float oldProb = sim::config::MutationProbability;
	sim::config::MutationProbability = 1.0f;

	sim::World world;
	const auto plant = sim::templates::CreatePlant(world.Registry(), 50.0f, 50.0f);
	auto& repro = world.Registry().GetComponent<sim::Reproduction>(plant);
	auto& energy = world.Registry().GetComponent<sim::Energy>(plant);

	energy.current = energy.max;
	repro.timeSinceLast = repro.cooldownSeconds + 1.0f;

	world.Step();

	REQUIRE_FALSE(world.Registry().HasComponent<sim::Movement>(plant));

	bool foundMutant = false;
	world.Registry().Each<sim::Position, sim::Movement, sim::Photosynthesis>(
		[&](ecs::Entity e, const sim::Position&, const sim::Movement&, const sim::Photosynthesis&) {
			if (e != plant) foundMutant = true;
		});

	REQUIRE(foundMutant);
	sim::config::MutationProbability = oldProb;
}

TEST_CASE("Determinism: Same steps produce same state")
{
	sim::config::g_rng.seed(42);
	sim::World world1;
	world1.Initialize();

	sim::config::g_rng.seed(42);
	sim::World world2;
	world2.Initialize();

	for (int i = 0; i < 10; ++i)
	{
		world1.Step();
		world2.Step();
	}

	int count1 = 0;
	int count2 = 0;
	world1.Registry().Each<sim::Position>([&count1](ecs::Entity, const sim::Position&) { ++count1; });
	world2.Registry().Each<sim::Position>([&count2](ecs::Entity, const sim::Position&) { ++count2; });

	REQUIRE(count1 == count2);
}

TEST_CASE("Performance: Measure step time for different population sizes")
{
	std::cout << "\n--- PERFORMANCE MEASUREMENT ---\n";
	std::cout << "Pop. Size | Avg Step Time (ms)\n";
	std::cout << "--------------------------------\n";

	std::uniform_real_distribution<float> coordDist(0.0f, sim::config::WorldWidth);

	for (const int targetPop : { 100, 1000, 10000 })
	{
		sim::config::g_rng.seed(123);
		sim::World world;

		for (int created = 0; created < targetPop; ++created)
		{
			const float x = coordDist(sim::config::g_rng);
			const float y = coordDist(sim::config::g_rng);
			const int type = created % 3;

			if (type == 0) sim::templates::CreatePlant(world.Registry(), x, y);
			else if (type == 1) sim::templates::CreateHerbivore(world.Registry(), x, y);
			else sim::templates::CreatePredator(world.Registry(), x, y);
		}

		world.RebuildSpatialGrid();

		constexpr int steps = 100;
		const auto start = std::chrono::steady_clock::now();
		for (int i = 0; i < steps; ++i)
		{
			world.Step();
		}
		const auto end = std::chrono::steady_clock::now();

		const auto durationUs = std::chrono::duration_cast<std::chrono::microseconds>(end - start).count();
		const double avgMs = (static_cast<double>(durationUs) / 1000.0) / static_cast<double>(steps);

		std::cout << std::setw(9) << targetPop << " | " << std::fixed << std::setprecision(3) << avgMs << " ms\n";
	}

	std::cout << "-------------------------------\n\n";
	REQUIRE(true);
}

TEST_CASE("Bonus 6: TraitModifiers affect photosynthesis and movement")
{
	sim::World world;
	const auto plant = sim::templates::CreatePlant(world.Registry(), 50.0f, 50.0f);
	auto& energy = world.Registry().GetComponent<sim::Energy>(plant);
	energy.current = 10.0f;

	world.Registry().AddComponent<sim::TraitModifiers>(plant, sim::TraitModifiers{
		.speedMultiplier = 2.0f,
		.photoMultiplier = 3.0f,
		.maxEnergyMultiplier = 1.5f
		});

	sim::systems::UpdatePhotosynthesis(world.Registry(), 1.0f);
	REQUIRE(energy.current == Approx(16.0f).margin(0.001f));
}

TEST_CASE("Bonus 7: Poisonous food drains energy, resistance mitigates, and eater remembers")
{
	sim::World world;
	const auto eater = sim::templates::CreateHerbivore(world.Registry(), 10.0f, 10.0f);
	const auto poisonPlant = sim::templates::CreatePlant(world.Registry(), 10.2f, 10.0f);
	world.Registry().AddComponent<sim::Poisonous>(poisonPlant, sim::Poisonous{ 50.0f });

	auto& eaterEnergy = world.Registry().GetComponent<sim::Energy>(eater);
	eaterEnergy.current = 50.0f;

	world.RebuildSpatialGrid();
	sim::systems::UpdateFeeding(world.Registry(), world.SpatialGrid(), 0.5f);

	REQUIRE(eaterEnergy.current < 50.0f);
	REQUIRE(world.Registry().HasComponent<sim::AvoidedFoodMemory>(eater));

	const float energyAfterFirstBite = eaterEnergy.current;
	sim::systems::UpdateFeeding(world.Registry(), world.SpatialGrid(), 0.5f);
	REQUIRE(eaterEnergy.current == Approx(energyAfterFirstBite).margin(0.001f));

	const auto resistantEater = sim::templates::CreateHerbivore(world.Registry(), 30.0f, 30.0f);
	const auto poisonPlant2 = sim::templates::CreatePlant(world.Registry(), 30.2f, 30.0f);
	world.Registry().AddComponent<sim::Poisonous>(poisonPlant2, sim::Poisonous{ 50.0f });
	world.Registry().AddComponent<sim::PoisonResistance>(resistantEater, sim::PoisonResistance{ 1.0f });
	world.Registry().GetComponent<sim::Energy>(resistantEater).current = 50.0f;

	world.RebuildSpatialGrid();
	sim::systems::UpdateFeeding(world.Registry(), world.SpatialGrid(), 0.5f);
	REQUIRE(world.Registry().GetComponent<sim::Energy>(resistantEater).current > 50.0f);
}