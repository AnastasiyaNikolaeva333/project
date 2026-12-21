#include "World.h"

#include "Components.h"
#include "Config.h"
#include "Systems.h"
#include "Templates.h"

#include <random>
#include <vector>

namespace sim
{

	namespace
	{
		constexpr float spawnMargin = 1.5f;
	} // namespace

	World::World()
		: m_grid(config::WorldWidth, config::WorldHeight, config::GridCellSize)
	{
	}

	void World::Step()
	{
		const float dt = config::TimeStep;

		systems::UpdateMetabolism(m_registry, dt);
		systems::UpdatePhotosynthesis(m_registry, dt);

		systems::UpdateFlee(m_registry, m_grid, dt);
		systems::UpdateFeeding(m_registry, m_grid, dt);
		systems::UpdateRandomMovement(m_registry, dt);

		systems::UpdateMovement(m_registry, dt);
		RebuildSpatialGrid();

		systems::UpdateReproduction(m_registry, dt);
		systems::UpdateDeath(m_registry);
	}

	void World::RebuildSpatialGrid()
	{
		m_grid.Rebuild(m_registry);
	}

	void World::Initialize()
	{
		Clear();

		std::uniform_real_distribution<float> distX(spawnMargin, config::WorldWidth - spawnMargin);
		std::uniform_real_distribution<float> distY(spawnMargin, config::WorldHeight - spawnMargin);

		for (int i = 0; i < config::InitialPlants; ++i)
		{
			templates::CreatePlant(m_registry, distX(config::g_rng), distY(config::g_rng));
		}

		for (int i = 0; i < config::InitialHerbivores; ++i)
		{
			templates::CreateHerbivore(m_registry, distX(config::g_rng), distY(config::g_rng));
		}

		for (int i = 0; i < config::InitialPredators; ++i)
		{
			templates::CreatePredator(m_registry, distX(config::g_rng), distY(config::g_rng));
		}

		RebuildSpatialGrid();
	}

	void World::Clear()
	{
		std::vector<ecs::Entity> allEntities;
		m_registry.Each<Position>([&allEntities](ecs::Entity entity, const Position&) {
			allEntities.push_back(entity);
			});

		for (const auto entity : allEntities)
		{
			m_registry.DestroyEntity(entity);
		}
	}

} // namespace sim
