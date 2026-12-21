#pragma once

#include "../ecs/Ecs.h"

#include <vector>

namespace sim
{

	class SpatialGrid
	{
	public:
		SpatialGrid(float worldWidth, float worldHeight, float cellSize);

		void Rebuild(ecs::Registry& registry);
		std::vector<ecs::Entity> QueryCandidates(float x, float y, float radius) const;
		void QueryCandidatesInto(float x, float y, float radius, std::vector<ecs::Entity>& outCandidates) const;
		void Clear();

		float CellSize() const noexcept { return m_cellSize; }
		std::size_t Cols() const noexcept { return m_cols; }
		std::size_t Rows() const noexcept { return m_rows; }

	private:
		std::size_t CellIndex(float x, float y) const;

		float m_worldWidth;
		float m_worldHeight;
		float m_cellSize;
		std::size_t m_cols;
		std::size_t m_rows;
		std::vector<std::vector<ecs::Entity>> m_cells;
	};

} // namespace sim
