#pragma once

#include "../ecs/Ecs.h"
#include <vector>

namespace sim
{

	struct Position
	{
		float x = 0.0f;
		float y = 0.0f;
	};

	struct Velocity
	{
		float vx = 0.0f;
		float vy = 0.0f;
	};

	struct Energy
	{
		float current = 0.0f;
		float max = 100.0f;
	};

	struct Movement
	{
		float maxSpeed = 1.0f;
		float energyCostPerMeter = 0.1f;
		float wanderTimer = 0.0f;
	};

	struct Metabolism
	{
		float costPerSecond = 0.5f;
	};

	struct Photosynthesis
	{
		float gainPerSecond = 2.0f;
	};

	struct FoodSource
	{
		bool isPlantFood = false;
		bool isAnimalFood = false;
	};

	enum class DietType
	{
		None,
		Herbivore,
		Carnivore
	};

	struct Diet
	{
		DietType type = DietType::None;
		float detectionRadius = 5.0f;
		float feedingRadius = 1.0f;
		float consumptionRate = 10.0f;
	};

	struct Flee
	{
		float dangerRadius = 5.0f;
	};

	struct Reproduction
	{
		float energyThresholdRatio = 0.7f;
		float cooldownSeconds = 5.0f;
		int offspringCount = 1;
		float energyTransferRatio = 0.5f;
		float spawnRadius = 2.0f;
		float timeSinceLast = 0.0f;
	};

	enum class ShapeType
	{
		Triangle,
		Square,
		Circle
	};

	enum class ColorType
	{
		Green,
		Yellow,
		Red,
		Blue,
		Magenta,
		Gray
	};

	struct Renderable
	{
		ShapeType shape = ShapeType::Square;
		ColorType color = ColorType::Gray;
		float sizePx = 10.0f;
		bool hasMovementIndicator = false;
	};

	// --- Бонус 6: Модификаторы параметров при мутации ---
	struct TraitModifiers
	{
		float speedMultiplier = 1.0f;
		float photoMultiplier = 1.0f;
		float maxEnergyMultiplier = 1.0f;
	};

	// --- Бонус 7: Ядовитость, устойчивость к яду и память об опасной пище ---
	struct Poisonous
	{
		float energyDrainOnEat = 15.0f;
	};

	struct PoisonResistance
	{
		float resistance = 0.5f; // 0.0 — нет защиты, 1.0 — полный иммунитет
	};

	struct AvoidedFoodEntry
	{
		ecs::Entity target = ecs::Entity::Null();
		float remainingSeconds = 0.0f;
	};

	struct AvoidedFoodMemory
	{
		std::vector<AvoidedFoodEntry> entries;
	};

} // namespace sim
