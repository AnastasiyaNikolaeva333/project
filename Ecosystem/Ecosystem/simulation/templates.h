#pragma once

#include "../ecs/Ecs.h"
#include "Components.h"
#include "Config.h"

namespace sim::templates
{
	inline ecs::Entity CreatePlant(ecs::Registry& registry, float x, float y)
	{
		const auto entity = registry.CreateEntity();
		registry.AddComponent<Position>(entity, Position{ x, y });
		registry.AddComponent<Energy>(entity, Energy{ 50.0f, 100.0f });
		registry.AddComponent<Photosynthesis>(entity, Photosynthesis{ 2.0f });
		registry.AddComponent<FoodSource>(entity, FoodSource{ true, false });
		registry.AddComponent<Reproduction>(entity, Reproduction{
			.energyThresholdRatio = 0.7f,
			.cooldownSeconds = 10.0f,
			.offspringCount = 2,
			.energyTransferRatio = 0.5f,
			.spawnRadius = 2.0f,
			.timeSinceLast = 0.0f
			});
		registry.AddComponent<Renderable>(entity, Renderable{
			.shape = ShapeType::Triangle,
			.color = ColorType::Green,
			.sizePx = 18.0f,
			.hasMovementIndicator = false
			});
		return entity;
	}

	inline ecs::Entity CreateHerbivore(ecs::Registry& registry, float x, float y)
	{
		const auto entity = registry.CreateEntity();
		registry.AddComponent<Position>(entity, Position{ x, y });
		registry.AddComponent<Velocity>(entity, Velocity{ 0.0f, 0.0f });
		registry.AddComponent<Energy>(entity, Energy{ 80.0f, 100.0f });
		registry.AddComponent<Movement>(entity, Movement{ 1.5f, 0.1f, 0.0f });
		registry.AddComponent<Metabolism>(entity, Metabolism{ 0.5f });
		registry.AddComponent<Diet>(entity, Diet{
			.type = DietType::Herbivore,
			.detectionRadius = 5.0f,
			.feedingRadius = 1.0f,
			.consumptionRate = 10.0f
			});
		registry.AddComponent<FoodSource>(entity, FoodSource{ false, true });
		registry.AddComponent<Flee>(entity, Flee{ 5.0f });
		registry.AddComponent<Reproduction>(entity, Reproduction{
			.energyThresholdRatio = 0.7f,
			.cooldownSeconds = 8.0f,
			.offspringCount = 1,
			.energyTransferRatio = 0.3f,
			.spawnRadius = 1.5f,
			.timeSinceLast = 0.0f
			});
		registry.AddComponent<Renderable>(entity, Renderable{
			.shape = ShapeType::Square,
			.color = ColorType::Yellow,
			.sizePx = 20.0f,
			.hasMovementIndicator = true
			});
		return entity;
	}

	inline ecs::Entity CreatePredator(ecs::Registry& registry, float x, float y)
	{
		const auto entity = registry.CreateEntity();
		registry.AddComponent<Position>(entity, Position{ x, y });
		registry.AddComponent<Velocity>(entity, Velocity{ 0.0f, 0.0f });
		registry.AddComponent<Energy>(entity, Energy{ 100.0f, 150.0f });
		registry.AddComponent<Movement>(entity, Movement{ 2.0f, 0.15f, 0.0f });
		registry.AddComponent<Metabolism>(entity, Metabolism{ 0.8f });
		registry.AddComponent<Diet>(entity, Diet{
			.type = DietType::Carnivore,
			.detectionRadius = 7.0f,
			.feedingRadius = 1.2f,
			.consumptionRate = 15.0f
			});
		registry.AddComponent<FoodSource>(entity, FoodSource{ false, false });
		registry.AddComponent<Flee>(entity, Flee{ 0.0f });
		registry.AddComponent<Reproduction>(entity, Reproduction{
			.energyThresholdRatio = 0.8f,
			.cooldownSeconds = 12.0f,
			.offspringCount = 1,
			.energyTransferRatio = 0.4f,
			.spawnRadius = 2.0f,
			.timeSinceLast = 0.0f
			});
		registry.AddComponent<Renderable>(entity, Renderable{
			.shape = ShapeType::Square,
			.color = ColorType::Red,
			.sizePx = 20.0f,
			.hasMovementIndicator = true
			});
		return entity;
	}
} // namespace sim::templates
