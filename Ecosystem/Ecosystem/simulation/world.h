#pragma once

#include "../ecs/Ecs.h"
#include "SpatialGrid.h"

namespace sim
{
	class World
	{
	public:
		World();

		void Step();
		void RebuildSpatialGrid();
		void Initialize();
		void Clear();

		ecs::Registry& Registry() { return m_registry; }
		const ecs::Registry& Registry() const { return m_registry; }
		const sim::SpatialGrid& SpatialGrid() const { return m_grid; }

	private:
		ecs::Registry m_registry;
		sim::SpatialGrid m_grid;
	};

} // namespace sim
