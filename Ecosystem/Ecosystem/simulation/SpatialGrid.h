#pragma once

#include "../ecs/Ecs.h"

#include <vector>

namespace sim
{

	// Uniform Grid — равномерная прямоугольная сетка для быстрого поиска соседей.
	// Каждая ячейка хранит список ID сущностей, находящихся в ней.
	// При поиске в радиусе R проверяются только ячейки, пересекающиеся с кругом,
	// а затем для кандидатов проверяется реальное расстояние.
	class SpatialGrid
	{
	public:
		SpatialGrid(float world_width, float world_height, float cell_size);

		// Полностью перестраивает индекс по актуальным Position всех сущностей.
		// Вызывается в начале (или конце) каждого шага симуляции.
		void rebuild(ecs::Registry& registry);

		// Возвращает ID всех сущностей, чьи ячейки пересекаются с кругом (x, y, radius).
		// ВАЖНО: возвращает КАНДИДАТОВ. Вызывающая система обязана проверить
		// реальное расстояние до каждого кандидата.
		std::vector<ecs::Entity> query_candidates(float x, float y, float radius) const;

		// Очищает все ячейки (используется перед rebuild, но можно и отдельно).
		void clear();

		float cell_size() const noexcept { return m_cell_size; }
		std::size_t cols() const noexcept { return m_cols; }
		std::size_t rows() const noexcept { return m_rows; }

	private:
		// Вычисляет индекс ячейки (col, row) по мировым координатам.
		// Координаты клампятся к границам мира, чтобы случайно не выйти в минус.
		std::size_t cell_index(float x, float y) const;

		float m_world_width;
		float m_world_height;
		float m_cell_size;
		std::size_t m_cols;
		std::size_t m_rows;

		// Плоский вектор ячеек. Индекс ячейки = row * m_cols + col.
		// Каждая ячейка — список Entity, находящихся в ней.
		std::vector<std::vector<ecs::Entity>> m_cells;
	};

} // namespace sim