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

		std::uniform_real_distribution<float> dist_x(0.0f, config::WorldWidth);
		std::uniform_real_distribution<float> dist_y(0.0f, config::WorldHeight);

		for (int i = 0; i < config::InitialPlants; ++i)
		{
			templates::createPlant(m_registry, dist_x(config::g_rng), dist_y(config::g_rng));
		}

		for (int i = 0; i < config::InitialHerbivores; ++i)
		{
			templates::createHerbivore(m_registry, dist_x(config::g_rng), dist_y(config::g_rng));
		}

		for (int i = 0; i < config::InitialPredators; ++i)
		{
			templates::createPredator(m_registry, dist_x(config::g_rng), dist_y(config::g_rng));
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