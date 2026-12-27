#include "Systems.h"

#include "Components.h"
#include "Config.h"
#include "Templates.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <random>
#include <vector>

namespace sim::systems
{

	namespace
	{
		constexpr float twoPi = std::numbers::pi_v<float> *2.0f;
		constexpr float minDirectionLengthSq = 0.000001f;
		constexpr float entityBoundaryRadius = 1.5f;
	} // namespace

	void UpdateMetabolism(ecs::Registry& registry, float dt)
	{
		registry.Each<Energy, Metabolism>([dt](ecs::Entity, Energy& energy, const Metabolism& meta) {
			energy.current = std::max(0.0f, energy.current - meta.costPerSecond * dt);
			});
	}

	void UpdatePhotosynthesis(ecs::Registry& registry, float dt)
	{
		registry.Each<Energy, Photosynthesis>([dt](ecs::Entity, Energy& energy, const Photosynthesis& photo) {
			energy.current = std::min(energy.max, energy.current + photo.gainPerSecond * dt);
			});
	}

	void ResetVelocity(ecs::Registry& registry)
	{
		registry.Each<Velocity>([](ecs::Entity, Velocity& vel) {
			vel.vx = 0.0f;
			vel.vy = 0.0f;
			});
	}

	void UpdateFlee(ecs::Registry& registry, const SpatialGrid& grid, float /*dt*/)
	{
		std::vector<ecs::Entity> candidates;

		registry.Each<Position, Velocity, Movement, Flee, FoodSource>(
			[&registry, &grid, &candidates](
				ecs::Entity entity,
				const Position& pos,
				Velocity& vel,
				const Movement& move,
				const Flee& flee,
				const FoodSource& myFood) {
					if (flee.dangerRadius <= 0.0f)
					{
						return;
					}

					grid.QueryCandidatesInto(pos.x, pos.y, flee.dangerRadius, candidates);
					const float dangerRadiusSq = flee.dangerRadius * flee.dangerRadius;

					float threatX = 0.0f;
					float threatY = 0.0f;
					int threatCount = 0;

					for (const ecs::Entity cand : candidates)
					{
						if (cand == entity)
						{
							continue;
						}

						const auto* candPos = registry.FindComponent<Position>(cand);
						const auto* candDiet = registry.FindComponent<Diet>(cand);
						if (!candPos || !candDiet)
						{
							continue;
						}

						const float dx = candPos->x - pos.x;
						const float dy = candPos->y - pos.y;
						if (dx * dx + dy * dy < dangerRadiusSq)
						{
							const bool isThreat =
								(candDiet->type == DietType::Herbivore && myFood.isPlantFood) ||
								(candDiet->type == DietType::Carnivore && myFood.isAnimalFood);

							if (isThreat)
							{
								threatX += candPos->x;
								threatY += candPos->y;
								++threatCount;
							}
						}
					}

					if (threatCount > 0)
					{
						threatX /= static_cast<float>(threatCount);
						threatY /= static_cast<float>(threatCount);

						const float dirX = pos.x - threatX;
						const float dirY = pos.y - threatY;
						const float lenSq = dirX * dirX + dirY * dirY;
						if (lenSq > minDirectionLengthSq)
						{
							const float invLen = 1.0f / std::sqrt(lenSq);
							vel.vx = dirX * invLen * move.maxSpeed;
							vel.vy = dirY * invLen * move.maxSpeed;
						}
					}
			});
	}

	void UpdateFeeding(ecs::Registry& registry, const SpatialGrid& grid, float dt)
	{
		std::vector<ecs::Entity> candidates;

		registry.Each<Position, Velocity, Energy, Diet, Movement>(
			[&registry, &grid, &candidates, dt](
				ecs::Entity entity,
				const Position& pos,
				Velocity& vel,
				Energy& energy,
				const Diet& diet,
				const Movement& move) {
					if (diet.type == DietType::None || energy.current >= energy.max)
					{
						return;
					}

					grid.QueryCandidatesInto(pos.x, pos.y, diet.detectionRadius, candidates);
					const float feedingRadiusSq = diet.feedingRadius * diet.feedingRadius;

					ecs::Entity nearestFood = ecs::Entity::Null();
					float minDistSq = diet.detectionRadius * diet.detectionRadius;

					for (const ecs::Entity cand : candidates)
					{
						if (cand == entity)
						{
							continue;
						}

						const auto* candPos = registry.FindComponent<Position>(cand);
						const auto* candEnergy = registry.FindComponent<Energy>(cand);
						const auto* candFood = registry.FindComponent<FoodSource>(cand);
						const auto* candDiet = registry.FindComponent<Diet>(cand);

						if (!candPos || !candEnergy || !candFood || candEnergy->current <= 0.0f)
						{
							continue;
						}

						const bool isValidFood =
							(diet.type == DietType::Herbivore && candFood->isPlantFood) ||
							(diet.type == DietType::Carnivore && candFood->isAnimalFood &&
								(!candDiet || candDiet->type != DietType::Carnivore));

						if (!isValidFood)
						{
							continue;
						}

						const float dx = candPos->x - pos.x;
						const float dy = candPos->y - pos.y;
						const float distSq = dx * dx + dy * dy;

						if (distSq <= feedingRadiusSq)
						{
							const float transfer = std::min({
								diet.consumptionRate * dt,
								candEnergy->current,
								energy.max - energy.current });
							energy.current += transfer;
							registry.GetComponent<Energy>(cand).current -= transfer;
							vel.vx = 0.0f;
							vel.vy = 0.0f;
							return;
						}

						if (distSq < minDistSq)
						{
							minDistSq = distSq;
							nearestFood = cand;
						}
					}

					if (nearestFood)
					{
						if (const auto* foodPos = registry.FindComponent<Position>(nearestFood))
						{
							const float dx = foodPos->x - pos.x;
							const float dy = foodPos->y - pos.y;
							const float lenSq = dx * dx + dy * dy;
							if (lenSq > minDirectionLengthSq)
							{
								const float invLen = 1.0f / std::sqrt(lenSq);
								vel.vx = dx * invLen * move.maxSpeed;
								vel.vy = dy * invLen * move.maxSpeed;
							}
						}
					}
			});
	}

	void UpdateRandomMovement(ecs::Registry& registry, float dt)
	{
		std::uniform_real_distribution<float> angleDist(0.0f, twoPi);

		registry.Each<Velocity, Movement>([dt, &angleDist](ecs::Entity, Velocity& vel, Movement& move) {
			if (vel.vx == 0.0f && vel.vy == 0.0f)
			{
				const float angle = angleDist(config::g_rng);
				vel.vx = std::cos(angle) * move.maxSpeed;
				vel.vy = std::sin(angle) * move.maxSpeed;
				move.wanderTimer = config::WanderDuration;
			}
			else
			{
				move.wanderTimer -= dt;
			}
			});
	}

	void UpdateMovement(ecs::Registry& registry, float dt)
	{
		std::uniform_real_distribution<float> angleDist(0.0f, twoPi);

		registry.Each<Position, Velocity, Movement, Energy>(
			[dt, &angleDist](ecs::Entity, Position& pos, Velocity& vel, const Movement& move, Energy& energy) {
				if (vel.vx == 0.0f && vel.vy == 0.0f)
				{
					if (move.maxSpeed > 0.0f)
					{
						const float angle = angleDist(config::g_rng);
						vel.vx = std::cos(angle) * move.maxSpeed;
						vel.vy = std::sin(angle) * move.maxSpeed;
					}
					else
					{
						return;
					}
				}

				float nextX = pos.x + vel.vx * dt;
				float nextY = pos.y + vel.vy * dt;
				bool hitWall = false;

				if (nextX < entityBoundaryRadius)
				{
					nextX = entityBoundaryRadius;
					hitWall = true;
				}
				else if (nextX > config::WorldWidth - entityBoundaryRadius)
				{
					nextX = config::WorldWidth - entityBoundaryRadius;
					hitWall = true;
				}

				if (nextY < entityBoundaryRadius)
				{
					nextY = entityBoundaryRadius;
					hitWall = true;
				}
				else if (nextY > config::WorldHeight - entityBoundaryRadius)
				{
					nextY = config::WorldHeight - entityBoundaryRadius;
					hitWall = true;
				}

				if (hitWall)
				{
					const float angle = angleDist(config::g_rng);
					vel.vx = std::cos(angle) * move.maxSpeed;
					vel.vy = std::sin(angle) * move.maxSpeed;
				}

				const float dx = nextX - pos.x;
				const float dy = nextY - pos.y;
				const float dist = std::sqrt(dx * dx + dy * dy);
				energy.current = std::max(0.0f, energy.current - move.energyCostPerMeter * dist);

				pos.x = nextX;
				pos.y = nextY;
			});
	}

	void UpdateReproduction(ecs::Registry& registry, float dt)
	{
		struct ReproEvent
		{
			ecs::Entity parent;
			int count;
			float energyToSplit;
		};

		std::vector<ReproEvent> events;
		int plantCount = 0;
		registry.Each<Photosynthesis>([&plantCount](ecs::Entity, const Photosynthesis&) {
			++plantCount;
			});

		registry.Each<Position, Energy, Reproduction>(
			[dt, &events, &plantCount](ecs::Entity entity, const Position&, Energy& energy, Reproduction& repro) {
				repro.timeSinceLast += dt;
				if (energy.current >= energy.max * repro.energyThresholdRatio &&
					repro.timeSinceLast >= repro.cooldownSeconds)
				{
					if (repro.offspringCount > 1)
					{
						if (plantCount + repro.offspringCount > config::MaxPlants)
						{
							return;
						}
						plantCount += repro.offspringCount;
					}

					events.push_back({ entity, repro.offspringCount, energy.current * repro.energyTransferRatio });
					repro.timeSinceLast = 0.0f;

					if (repro.offspringCount > 1)
					{
						energy.current = 0.0f;
					}
					else
					{
						energy.current -= (energy.max * repro.energyTransferRatio);
					}
				}
			});

		int totalEntities = 0;
		registry.Each<Position>([&totalEntities](ecs::Entity, const Position&) {
			++totalEntities;
			});

		std::uniform_real_distribution<float> mutationDist(0.0f, 1.0f);

		for (const auto& ev : events)
		{
			if (ev.count <= 0 || totalEntities + ev.count > config::MaxEntities)
			{
				break;
			}

			const auto* parentPos = registry.FindComponent<Position>(ev.parent);
			const auto* parentEnergy = registry.FindComponent<Energy>(ev.parent);
			const auto* parentRepro = registry.FindComponent<Reproduction>(ev.parent);
			const auto* parentRender = registry.FindComponent<Renderable>(ev.parent);
			if (!parentPos || !parentEnergy || !parentRepro || !parentRender)
			{
				continue;
			}

			const bool isPlant = registry.HasComponent<Photosynthesis>(ev.parent);
			const auto* parentPhoto = isPlant ? registry.FindComponent<Photosynthesis>(ev.parent) : nullptr;
			const auto* parentFood = registry.FindComponent<FoodSource>(ev.parent);
			const auto* parentMove = registry.FindComponent<Movement>(ev.parent);
			const auto* parentMeta = registry.FindComponent<Metabolism>(ev.parent);
			const auto* parentDiet = registry.FindComponent<Diet>(ev.parent);
			const auto* parentFlee = registry.FindComponent<Flee>(ev.parent);

			const float energyPerChild = ev.energyToSplit / static_cast<float>(ev.count);
			const float invCount = 1.0f / static_cast<float>(ev.count);
			totalEntities += ev.count;

			for (int i = 0; i < ev.count; ++i)
			{
				const float angle = static_cast<float>(i) * invCount * twoPi;
				const float sx = std::clamp(
					parentPos->x + std::cos(angle) * parentRepro->spawnRadius,
					entityBoundaryRadius,
					config::WorldWidth - entityBoundaryRadius);
				const float sy = std::clamp(
					parentPos->y + std::sin(angle) * parentRepro->spawnRadius,
					entityBoundaryRadius,
					config::WorldHeight - entityBoundaryRadius);

				const ecs::Entity child = registry.CreateEntity();
				registry.AddComponent<Position>(child, Position{ sx, sy });
				registry.AddComponent<Energy>(child, Energy{ energyPerChild, parentEnergy->max });

				if (isPlant)
				{
					if (parentPhoto)
					{
						registry.AddComponent<Photosynthesis>(child, *parentPhoto);
					}
					if (parentFood)
					{
						registry.AddComponent<FoodSource>(child, *parentFood);
					}
					registry.AddComponent<Reproduction>(child, *parentRepro);

					Renderable childRender = *parentRender;
					childRender.color = ColorType::Green;
					childRender.hasMovementIndicator = false;

					bool hasMovement = false;

					if (parentMove && mutationDist(config::g_rng) < config::InheritMovementProbability)
					{
						registry.AddComponent<Movement>(child, *parentMove);
						registry.AddComponent<Velocity>(child, Velocity{ 0.0f, 0.0f });
						if (parentMeta)
						{
							registry.AddComponent<Metabolism>(child, *parentMeta);
						}
						hasMovement = true;
					}
					else if (mutationDist(config::g_rng) < config::MutationProbability)
					{
						registry.AddComponent<Movement>(child, Movement{ 2.0f, 0.1f, 0.0f });
						registry.AddComponent<Velocity>(child, Velocity{ 0.0f, 0.0f });
						registry.AddComponent<Metabolism>(child, Metabolism{ 0.5f });
						hasMovement = true;
					}

					if (hasMovement)
					{
						childRender.color = ColorType::Blue;
						childRender.hasMovementIndicator = true;
					}

					registry.AddComponent<Renderable>(child, childRender);
				}
				else
				{
					registry.AddComponent<Velocity>(child, Velocity{ 0.0f, 0.0f });
					if (parentMove)
					{
						registry.AddComponent<Movement>(child, *parentMove);
					}
					if (parentMeta)
					{
						registry.AddComponent<Metabolism>(child, *parentMeta);
					}
					if (parentDiet)
					{
						registry.AddComponent<Diet>(child, *parentDiet);
					}
					if (parentFood)
					{
						registry.AddComponent<FoodSource>(child, *parentFood);
					}
					if (parentFlee)
					{
						registry.AddComponent<Flee>(child, *parentFlee);
					}
					registry.AddComponent<Reproduction>(child, *parentRepro);
					registry.AddComponent<Renderable>(child, *parentRender);
				}
			}
		}
	}

	void UpdateDeath(ecs::Registry& registry)
	{
		std::vector<ecs::Entity> toDestroy;
		registry.Each<Energy>([&toDestroy](ecs::Entity entity, const Energy& energy) {
			if (energy.current <= 0.0f)
			{
				toDestroy.push_back(entity);
			}
			});

		for (const ecs::Entity entity : toDestroy)
		{
			registry.DestroyEntity(entity);
		}
	}

} // namespace sim::systems