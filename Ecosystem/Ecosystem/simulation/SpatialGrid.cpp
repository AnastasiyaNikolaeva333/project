#include "SpatialGrid.h"

#include "Components.h"

#include <algorithm>
#include <cassert>
#include <cmath>

namespace sim
{

	SpatialGrid::SpatialGrid(float world_width, float world_height, float cell_size)
		: m_world_width(world_width)
		, m_world_height(world_height)
		, m_cell_size(cell_size)
		, m_cols(static_cast<std::size_t>(std::ceil(world_width / cell_size)))
		, m_rows(static_cast<std::size_t>(std::ceil(world_height / cell_size)))
	{
		assert(cell_size > 0.0f);
		assert(world_width > 0.0f);
		assert(world_height > 0.0f);
		assert(m_cols > 0 && m_rows > 0);

		m_cells.resize(m_cols * m_rows);
	}

	void SpatialGrid::clear()
	{
		for (auto& cell : m_cells)
		{
			cell.clear();
		}
	}

	void SpatialGrid::rebuild(ecs::Registry& registry)
	{
		clear();

		// ѕроходим по всем сущност€м, у которых есть Position, и раскладываем их по €чейкам.
		registry.Each<Position>([this](ecs::Entity entity, const Position& pos) {
			const auto idx = cell_index(pos.x, pos.y);
			m_cells[idx].push_back(entity);
			});
	}

	std::vector<ecs::Entity> SpatialGrid::query_candidates(float x, float y, float radius) const
	{
		std::vector<ecs::Entity> result;

		// ¬ычисл€ем диапазон €чеек, которые пересекаютс€ с кругом (x, y, radius).
		// »спользуем floor дл€ нижней границы и floor дл€ верхней Ч это даЄт все €чейки,
		// которые хот€ бы касаютс€ круга.
		const auto min_cx = static_cast<std::size_t>(
			std::max(0.0f, std::floor((x - radius) / m_cell_size)));
		const auto max_cx = static_cast<std::size_t>(
			std::min(static_cast<float>(m_cols - 1), std::floor((x + radius) / m_cell_size)));
		const auto min_cy = static_cast<std::size_t>(
			std::max(0.0f, std::floor((y - radius) / m_cell_size)));
		const auto max_cy = static_cast<std::size_t>(
			std::min(static_cast<float>(m_rows - 1), std::floor((y + radius) / m_cell_size)));

		// —обираем всех кандидатов из этих €чеек.
		for (auto cy = min_cy; cy <= max_cy; ++cy)
		{
			for (auto cx = min_cx; cx <= max_cx; ++cx)
			{
				const auto idx = cy * m_cols + cx;
				const auto& cell = m_cells[idx];
				result.insert(result.end(), cell.begin(), cell.end());
			}
		}

		return result;
	}

	std::size_t SpatialGrid::cell_index(float x, float y) const
	{
		//  лампим координаты к границам мира, чтобы избежать выхода за пределы массива.
		// Ёто страховка на случай, если сущность случайно оказалась чуть за границей.
		const auto cx = std::clamp(x, 0.0f, m_world_width - 0.0001f);
		const auto cy = std::clamp(y, 0.0f, m_world_height - 0.0001f);

		const auto col = static_cast<std::size_t>(cx / m_cell_size);
		const auto row = static_cast<std::size_t>(cy / m_cell_size);

		// ≈щЄ одна страховка Ч на случай погрешностей float.
		const auto safe_col = std::min(col, m_cols - 1);
		const auto safe_row = std::min(row, m_rows - 1);

		return safe_row * m_cols + safe_col;
	}

} // namespace sim