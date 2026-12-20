#include "world.h"

#include "components.h"
#include "config.h"
#include "systems.h"
#include "templates.h"

#include <random>
#include <vector>

namespace sim
{

	World::World()
		: m_grid(config::WorldWidth, config::WorldHeight, config::GridCellSize)
	{
	}

	void World::step()
	{
		const float dt = config::TimeStep;

		// 1. Базовые процессы
		systems::updateMetabolism(m_registry, dt);
		systems::updatePhotosynthesis(m_registry, dt);

		// 2. Поведение (в порядке приоритета)
		// ВАЖНО: убрали resetVelocity — теперь organism сохраняет направление
		systems::updateFlee(m_registry, m_grid, dt);
		systems::updateFeeding(m_registry, m_grid, dt);
		systems::updateRandomMovement(m_registry, dt);

		// 3. Физика
		systems::updateMovement(m_registry, dt);

		// 4. Перестраиваем индекс после перемещений
		rebuildSpatialGrid();

		// 5. Жизненный цикл
		systems::updateReproduction(m_registry, dt);
		systems::updateDeath(m_registry);
	}

	void World::rebuildSpatialGrid()
	{
		m_grid.rebuild(m_registry);
	}

	void World::initialize()
	{
		clear();

		// Делаем отступ 1.0 метр от краев, чтобы никто не застрял при появлении
		std::uniform_real_distribution<float> dist_x(1.0f, sim::config::WorldWidth - 1.0f);
		std::uniform_real_distribution<float> dist_y(1.0f, sim::config::WorldHeight - 1.0f);

		for (int i = 0; i < sim::config::InitialPlants; ++i)
		{
			sim::templates::createPlant(m_registry, dist_x(sim::config::g_rng), dist_y(sim::config::g_rng));
		}

		for (int i = 0; i < sim::config::InitialHerbivores; ++i)
		{
			sim::templates::createHerbivore(m_registry, dist_x(sim::config::g_rng), dist_y(sim::config::g_rng));
		}

		for (int i = 0; i < sim::config::InitialPredators; ++i)
		{
			sim::templates::createPredator(m_registry, dist_x(sim::config::g_rng), dist_y(sim::config::g_rng));
		}

		rebuildSpatialGrid();
	}

	void World::clear()
	{
		std::vector<ecs::Entity> all_entities;
		m_registry.Each<Position>([&all_entities](ecs::Entity entity, const Position&) {
			all_entities.push_back(entity);
			});

		for (auto entity : all_entities)
		{
			m_registry.DestroyEntity(entity);
		}
	}

} // namespace sim