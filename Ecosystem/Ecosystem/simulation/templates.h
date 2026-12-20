#pragma once

#include "Components.h"
#include "Config.h"
#include "../ecs/Ecs.h"

namespace sim::templates
{

	inline ecs::Entity createPlant(ecs::Registry& registry, float x, float y)
	{
		auto entity = registry.CreateEntity();
		registry.AddComponent<Position>(entity, Position{ x, y });
		registry.AddComponent<Energy>(entity, Energy{ 50.0f, 100.0f });
		registry.AddComponent<Photosynthesis>(entity, Photosynthesis{ 2.0f });
		registry.AddComponent<FoodSource>(entity, FoodSource{ true, false });
		registry.AddComponent<Reproduction>(entity, Reproduction{
			.energy_threshold_ratio = 0.7f, .cooldown_seconds = 10.0f, .offspring_count = 2,
			.energy_transfer_ratio = 0.5f, .spawn_radius = 2.0f, .time_since_last = 0.0f
			});
		registry.AddComponent<Renderable>(entity, Renderable{
			.shape = ShapeType::Triangle, .color = ColorType::Green,
			.size_px = 18.0f, .has_movement_indicator = false // Увеличено до 18
			});
		return entity;
	}

	inline ecs::Entity createHerbivore(ecs::Registry& registry, float x, float y)
	{
		auto entity = registry.CreateEntity();
		registry.AddComponent<Position>(entity, Position{ x, y });
		registry.AddComponent<Velocity>(entity, Velocity{ 0.0f, 0.0f });
		registry.AddComponent<Energy>(entity, Energy{ 80.0f, 100.0f });
		registry.AddComponent<Movement>(entity, Movement{ 1.5f, 0.1f, 0.0f });
		registry.AddComponent<Metabolism>(entity, Metabolism{ 0.5f });
		registry.AddComponent<Diet>(entity, Diet{ .type = DietType::Herbivore, .detection_radius = 5.0f, .feeding_radius = 1.0f, .consumption_rate = 10.0f });
		registry.AddComponent<FoodSource>(entity, FoodSource{ false, true });
		registry.AddComponent<Flee>(entity, Flee{ 5.0f });
		registry.AddComponent<Reproduction>(entity, Reproduction{
			.energy_threshold_ratio = 0.7f, .cooldown_seconds = 8.0f, .offspring_count = 1,
			.energy_transfer_ratio = 0.3f, .spawn_radius = 1.5f, .time_since_last = 0.0f
			});
		registry.AddComponent<Renderable>(entity, Renderable{
			.shape = ShapeType::Square, .color = ColorType::Yellow,
			.size_px = 20.0f, .has_movement_indicator = true // Увеличено до 20 (максимум по ТЗ)
			});
		return entity;
	}

	inline ecs::Entity createPredator(ecs::Registry& registry, float x, float y)
	{
		auto entity = registry.CreateEntity();
		registry.AddComponent<Position>(entity, Position{ x, y });
		registry.AddComponent<Velocity>(entity, Velocity{ 0.0f, 0.0f });
		registry.AddComponent<Energy>(entity, Energy{ 100.0f, 150.0f });
		registry.AddComponent<Movement>(entity, Movement{ 2.0f, 0.15f, 0.0f });
		registry.AddComponent<Metabolism>(entity, Metabolism{ 0.8f });
		registry.AddComponent<Diet>(entity, Diet{ .type = DietType::Carnivore, .detection_radius = 7.0f, .feeding_radius = 1.2f, .consumption_rate = 15.0f });
		registry.AddComponent<FoodSource>(entity, FoodSource{ false, false });
		registry.AddComponent<Flee>(entity, Flee{ 0.0f });
		registry.AddComponent<Reproduction>(entity, Reproduction{
			.energy_threshold_ratio = 0.8f, .cooldown_seconds = 12.0f, .offspring_count = 1,
			.energy_transfer_ratio = 0.4f, .spawn_radius = 2.0f, .time_since_last = 0.0f
			});
		registry.AddComponent<Renderable>(entity, Renderable{
			.shape = ShapeType::Square, .color = ColorType::Red,
			.size_px = 20.0f, .has_movement_indicator = true // Увеличено до 20
			});
		return entity;
	}

} // namespace sim::templates