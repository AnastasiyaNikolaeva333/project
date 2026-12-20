#define CATCH_CONFIG_MAIN
#include "catch.hpp"
#include "../Ecosystem/ecs/ecs.h"
#include "../Ecosystem/simulation/components.h"
#include "../Ecosystem/simulation/config.h"
#include "../Ecosystem/simulation/templates.h"
#include "../Ecosystem/simulation/world.h"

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

	auto& energy = world.registry().GetComponent<sim::Energy>(plant);
	energy.current = 90.0f; // Почти максимум (100.0f)

	world.step(); // Должен сработать фотосинтез и ограничить максимумом

	REQUIRE(energy.current == 100.0f);
}

TEST_CASE("World Bounds: Entity stays inside")
{
	sim::World world;
	auto entity = sim::templates::createHerbivore(world.registry(), 99.0f, 99.0f);
	auto& vel = world.registry().GetComponent<sim::Velocity>(entity);
	vel.vx = 10.0f; // Попытка улететь за границу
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
	// Форсируем мутацию для теста, временно изменив вероятность
	float old_prob = sim::config::MutationProbability;
	sim::config::MutationProbability = 1.0f; // 100% шанс

	sim::World world;
	auto plant = sim::templates::createPlant(world.registry(), 50.0f, 50.0f);
	auto& repro = world.registry().GetComponent<sim::Reproduction>(plant);
	auto& energy = world.registry().GetComponent<sim::Energy>(plant);

	// Создаем условия для размножения
	energy.current = energy.max;
	repro.time_since_last = repro.cooldown_seconds + 1.0f;

	world.step(); // Происходит размножение и мутация

	// Проверяем, что родитель остался растением (без движения)
	REQUIRE_FALSE(world.registry().HasComponent<sim::Movement>(plant));

	// Проверяем, что появился потомок с Movement
	bool found_mutant = false;
	world.registry().Each<sim::Position, sim::Movement, sim::Photosynthesis>(
		[&](ecs::Entity e, const sim::Position&, const sim::Movement&, const sim::Photosynthesis&) {
			if (e != plant) found_mutant = true;
		});

	REQUIRE(found_mutant);

	// Возвращаем вероятность обратно
	sim::config::MutationProbability = old_prob;
}

TEST_CASE("Determinism: Same steps produce same state")
{
	sim::config::g_rng.seed(42); // Фиксируем seed
	sim::World world1;
	world1.initialize();

	sim::config::g_rng.seed(42); // Сбрасываем seed для второго мира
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

#include <chrono>
#include <iostream>

TEST_CASE("Performance: Measure step time for different population sizes")
{
	std::cout << "\n--- PERFORMANCE MEASUREMENT ---\n";
	std::cout << "Pop. Size | Avg Step Time (ms)\n";
	std::cout << "--------------------------------\n";

	for (int target_pop : {100, 1000, 10000})
	{
		sim::config::g_rng.seed(123);
		sim::World world;

		// Генерируем нужное количество сущностей (смешанные типы)
		int created = 0;
		while (created < target_pop) {
			int type = created % 3;
			if (type == 0) sim::templates::createPlant(world.registry(), rand() % 100, rand() % 100);
			else if (type == 1) sim::templates::createHerbivore(world.registry(), rand() % 100, rand() % 100);
			else sim::templates::createPredator(world.registry(), rand() % 100, rand() % 100);
			created++;
		}
		world.rebuildSpatialGrid();

		// Замеряем 100 шагов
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

	// Тест всегда проходит, так как это замер, а не проверка условия
	REQUIRE(true);
}

