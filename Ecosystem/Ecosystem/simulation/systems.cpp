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

		// --- Helpers ---

		bool IsThreat(const Diet& candDiet, const FoodSource& myFood)
		{
			return (candDiet.type == DietType::Herbivore && myFood.isPlantFood) ||
				(candDiet.type == DietType::Carnivore && myFood.isAnimalFood);
		}

		bool IsValidFood(const Diet& diet, const FoodSource& candFood, const Diet* candDiet)
		{
			return (diet.type == DietType::Herbivore && candFood.isPlantFood) ||
				(diet.type == DietType::Carnivore && candFood.isAnimalFood &&
					(!candDiet || candDiet->type != DietType::Carnivore));
		}

		void SetVelocityTowards(Velocity& vel, float dx, float dy, float maxSpeed)
		{
			const float lenSq = dx * dx + dy * dy;
			if (lenSq > minDirectionLengthSq)
			{
				const float invLen = 1.0f / std::sqrt(lenSq);
				vel.vx = dx * invLen * maxSpeed;
				vel.vy = dy * invLen * maxSpeed;
			}
		}

		void SetRandomVelocity(Velocity& vel, float maxSpeed, std::uniform_real_distribution<float>& angleDist)
		{
			const float angle = angleDist(config::g_rng);
			vel.vx = std::cos(angle) * maxSpeed;
			vel.vy = std::sin(angle) * maxSpeed;
		}

		void ClampToWorld(Position& pos, bool& hitWall)
		{
			if (pos.x < entityBoundaryRadius)
			{
				pos.x = entityBoundaryRadius;
				hitWall = true;
			}
			else if (pos.x > config::WorldWidth - entityBoundaryRadius)
			{
				pos.x = config::WorldWidth - entityBoundaryRadius;
				hitWall = true;
			}

			if (pos.y < entityBoundaryRadius)
			{
				pos.y = entityBoundaryRadius;
				hitWall = true;
			}
			else if (pos.y > config::WorldHeight - entityBoundaryRadius)
			{
				pos.y = config::WorldHeight - entityBoundaryRadius;
				hitWall = true;
			}
		}

		struct ReproEvent
		{
			ecs::Entity parent;
			int count;
			float energyToSplit;
		};

		void CollectReproEvents(
			ecs::Registry& registry,
			float dt,
			std::vector<ReproEvent>& events,
			int& plantCount)
		{
			registry.Each<Position, Energy, Reproduction>(
				[dt, &events, &plantCount](ecs::Entity entity, const Position&, Energy& energy, Reproduction& repro) {
					repro.timeSinceLast += dt;
					if (energy.current < energy.max * repro.energyThresholdRatio ||
						repro.timeSinceLast < repro.cooldownSeconds)
					{
						return;
					}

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
				});
		}

		void AddPlantChild(
			ecs::Registry& registry,
			ecs::Entity child,
			const Photosynthesis* parentPhoto,
			const FoodSource* parentFood,
			const Reproduction& parentRepro,
			const Movement* parentMove,
			const Metabolism* parentMeta,
			const Renderable& parentRender,
			std::uniform_real_distribution<float>& mutationDist)
		{
			if (parentPhoto)
			{
				registry.AddComponent<Photosynthesis>(child, *parentPhoto);
			}
			if (parentFood)
			{
				registry.AddComponent<FoodSource>(child, *parentFood);
			}
			registry.AddComponent<Reproduction>(child, parentRepro);

			Renderable childRender = parentRender;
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

		void AddAnimalChild(
			ecs::Registry& registry,
			ecs::Entity child,
			const Movement* parentMove,
			const Metabolism* parentMeta,
			const Diet* parentDiet,
			const FoodSource* parentFood,
			const Flee* parentFlee,
			const Reproduction& parentRepro,
			const Renderable& parentRender)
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
			registry.AddComponent<Reproduction>(child, parentRepro);
			registry.AddComponent<Renderable>(child, parentRender);
		}

		void SpawnChild(
			ecs::Registry& registry,
			const Position& parentPos,
			const Energy& parentEnergy,
			const Reproduction& parentRepro,
			const Renderable& parentRender,
			const Photosynthesis* parentPhoto,
			const FoodSource* parentFood,
			const Movement* parentMove,
			const Metabolism* parentMeta,
			const Diet* parentDiet,
			const Flee* parentFlee,
			bool isPlant,
			int childIndex,
			int totalCount,
			float energyPerChild,
			std::uniform_real_distribution<float>& mutationDist)
		{
			const float angle = static_cast<float>(childIndex) * (1.0f / static_cast<float>(totalCount)) * twoPi;
			const float sx = std::clamp(
				parentPos.x + std::cos(angle) * parentRepro.spawnRadius,
				entityBoundaryRadius,
				config::WorldWidth - entityBoundaryRadius);
			const float sy = std::clamp(
				parentPos.y + std::sin(angle) * parentRepro.spawnRadius,
				entityBoundaryRadius,
				config::WorldHeight - entityBoundaryRadius);

			const ecs::Entity child = registry.CreateEntity();
			registry.AddComponent<Position>(child, Position{ sx, sy });
			registry.AddComponent<Energy>(child, Energy{ energyPerChild, parentEnergy.max });

			if (isPlant)
			{
				AddPlantChild(registry, child, parentPhoto, parentFood, parentRepro,
					parentMove, parentMeta, parentRender, mutationDist);
			}
			else
			{
				AddAnimalChild(registry, child, parentMove, parentMeta, parentDiet,
					parentFood, parentFlee, parentRepro, parentRender);
			}
		}

		int CountEntities(const ecs::Registry& registry)
		{
			int total = 0;
			registry.Each<Position>([&total](ecs::Entity, const Position&) { ++total; });
			return total;
		}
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
						if (dx * dx + dy * dy < dangerRadiusSq && IsThreat(*candDiet, myFood))
						{
							threatX += candPos->x;
							threatY += candPos->y;
							++threatCount;
						}
					}

					if (threatCount > 0)
					{
						threatX /= static_cast<float>(threatCount);
						threatY /= static_cast<float>(threatCount);

						SetVelocityTowards(vel, pos.x - threatX, pos.y - threatY, move.maxSpeed);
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

						if (!IsValidFood(diet, *candFood, candDiet))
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
							SetVelocityTowards(vel, foodPos->x - pos.x, foodPos->y - pos.y, move.maxSpeed);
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
				SetRandomVelocity(vel, move.maxSpeed, angleDist);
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
						SetRandomVelocity(vel, move.maxSpeed, angleDist);
					}
					else
					{
						return;
					}
				}

				Position next{ pos.x + vel.vx * dt, pos.y + vel.vy * dt };
				bool hitWall = false;
				ClampToWorld(next, hitWall);

				if (hitWall)
				{
					SetRandomVelocity(vel, move.maxSpeed, angleDist);
				}

				const float dx = next.x - pos.x;
				const float dy = next.y - pos.y;
				const float dist = std::sqrt(dx * dx + dy * dy);
				energy.current = std::max(0.0f, energy.current - move.energyCostPerMeter * dist);

				pos = next;
			});
	}

	void UpdateReproduction(ecs::Registry& registry, float dt)
	{
		std::vector<ReproEvent> events;
		int plantCount = 0;
		registry.Each<Photosynthesis>([&plantCount](ecs::Entity, const Photosynthesis&) {
			++plantCount;
			});

		CollectReproEvents(registry, dt, events, plantCount);

		int totalEntities = CountEntities(registry);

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
			totalEntities += ev.count;

			for (int i = 0; i < ev.count; ++i)
			{
				SpawnChild(registry, *parentPos, *parentEnergy, *parentRepro, *parentRender,
					parentPhoto, parentFood, parentMove, parentMeta, parentDiet, parentFlee,
					isPlant, i, ev.count, energyPerChild, mutationDist);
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