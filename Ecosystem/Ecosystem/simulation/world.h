#pragma once

#include "../ecs/Ecs.h"
#include "SpatialGrid.h"

namespace sim
{

	// Класс World объединяет ECS-реестр, пространственный индекс и вызов всех систем.
	// Это "контейнер" для всей логики симуляции, который приложение использует
	// для управления миром.
	class World
	{
	public:
		World();

		// Выполняет один шаг симуляции (фиксированный dt).
		void step();

		// Перестраивает пространственный индекс. Вызывается автоматически в step(),
		// но можно вызвать вручную, если нужно актуализировать индекс между шагами.
		void rebuildSpatialGrid();

		// Инициализирует мир начальными организмами согласно config.
		void initialize();

		// Полностью очищает мир (удаляет все сущности).
		void clear();

		ecs::Registry& registry() { return m_registry; }
		const ecs::Registry& registry() const { return m_registry; }
		const SpatialGrid& spatialGrid() const { return m_grid; }

	private:
		ecs::Registry m_registry;
		SpatialGrid m_grid;
	};

} // namespace sim