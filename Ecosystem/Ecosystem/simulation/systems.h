#pragma once

#include "../ecs/ecs.h"
#include "spatial_grid.h"

namespace sim::systems
{
// 1. Базовые процессы
void updateMetabolism(ecs::Registry& registry, float dt);
void updatePhotosynthesis(ecs::Registry& registry, float dt);

// 2. Поведение (в порядке приоритета!)
void resetVelocity(ecs::Registry& registry);
void updateFlee(ecs::Registry& registry, const SpatialGrid& grid, float dt);
void updateFeeding(ecs::Registry& registry, const SpatialGrid& grid, float dt);
void updateRandomMovement(ecs::Registry& registry, float dt);

// 3. Физика и жизненный цикл
void updateMovement(ecs::Registry& registry, float dt);
void updateReproduction(ecs::Registry& registry, float dt);
void updateDeath(ecs::Registry& registry);
} // namespace sim::systems