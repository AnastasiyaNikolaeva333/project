#pragma once

#include "../ecs/Ecs.h"
#include "SpatialGrid.h"

namespace sim::systems
{

	void UpdateMetabolism(ecs::Registry& registry, float dt);
	void UpdatePhotosynthesis(ecs::Registry& registry, float dt);
	void ResetVelocity(ecs::Registry& registry);

	void UpdateFlee(ecs::Registry& registry, const SpatialGrid& grid, float dt);
	void UpdateFeeding(ecs::Registry& registry, const SpatialGrid& grid, float dt);
	void UpdateRandomMovement(ecs::Registry& registry, float dt);

	void UpdateMovement(ecs::Registry& registry, float dt);
	void UpdateReproduction(ecs::Registry& registry, float dt);
	void UpdateDeath(ecs::Registry& registry);

} // namespace sim::systems
