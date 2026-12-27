#pragma once

#include <random>

namespace sim::config
{
	inline std::mt19937 g_rng(42);

	inline constexpr float WorldWidth = 100.0f;
	inline constexpr float WorldHeight = 100.0f;
	inline constexpr float TimeStep = 0.1f;

	inline constexpr float GridCellSize = 5.0f;

	inline float MutationProbability = 0.05f;
	inline constexpr float InheritMovementProbability = 0.5f;

	inline constexpr int InitialPlants = 150;
	inline constexpr int InitialHerbivores = 30;
	inline constexpr int InitialPredators = 8;

	inline constexpr int MaxEntities = 3000;
	inline constexpr int MaxPlants = 1500;

	inline constexpr float WanderDuration = 6.0f;
} // namespace sim::config