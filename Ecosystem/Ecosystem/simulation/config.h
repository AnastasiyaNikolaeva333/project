#pragma once

#include <random>

namespace sim::config
{
	// Фиксированный seed для воспроизводимости тестов
	inline std::mt19937 g_rng(42);

	// --- Параметры мира ---
	inline constexpr float WorldWidth = 100.0f;
	inline constexpr float WorldHeight = 100.0f;
	inline constexpr float TimeStep = 0.1f;

	// --- Параметры пространственного индекса ---
	inline constexpr float GridCellSize = 5.0f;

	// --- Параметры мутаций ---
	inline constexpr float MutationProbability = 0.05f;

	// --- Начальные популяции ---
	inline constexpr int InitialPlants = 150; // было 200
	inline constexpr int InitialHerbivores = 30; // было 40
	inline constexpr int InitialPredators = 8; // было 10

	inline constexpr int MaxEntities = 3000; // Жёсткий лимит
	inline constexpr int MaxPlants = 1500; // Лимит растений

	inline constexpr float WanderDuration = 6.0f; // Время движения в одном направлении (секунды)
} // namespace sim::config