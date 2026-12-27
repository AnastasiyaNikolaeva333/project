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

		struct ReproEvent
		{
			ecs::Entity parent;
			int count;
			float energyToSplit;
		};

		// --- Вспомогательные функции расчёта характеристик с учётом модификаторов ---

		float EffectiveSpeed(const ecs::Registry& registry, ecs::Entity entity, const Movement& move)
		{
			if (const auto* mods = registry.FindComponent<TraitModifiers>(entity))
			{
				return move.maxSpeed * mods->speedMultiplier;
			}
			return move.maxSpeed;
		}

		float EffectivePhotoGain(const ecs::Registry& registry, ecs::Entity entity, const Photosynthesis& photo)
		{
			if (const auto* mods = registry.FindComponent<TraitModifiers>(entity))
			{
				return photo.gainPerSecond * mods->photoMultiplier;
			}
			return photo.gainPerSecond;
		}

		// --- Вспомогательные функции работы с ядовитостью и памятью избегания ---

		bool IsAvoidedFood(const ecs::Registry& registry, ecs::Entity eater, ecs::Entity candidate)
		{
			const auto* mem = registry.FindComponent<AvoidedFoodMemory>(eater);
			if (!mem)
			{
				return false;
			}
			for (const auto& entry : mem->entries)
			{
				if (entry.target == candidate && entry.remainingSeconds > 0.0f)
				{
					return true;
				}
			}
			return false;
		}

		void RecordAvoidedFood(ecs::Registry& registry, ecs::Entity eater, ecs::Entity target)
		{
			auto* mem = registry.FindComponent<AvoidedFoodMemory>(eater);
			if (!mem)
			{
				mem = &registry.AddComponent<AvoidedFoodMemory>(eater, AvoidedFoodMemory{});
			}
			for (auto& entry : mem->entries)
			{
				if (entry.target == target)
				{
					entry.remainingSeconds = config::PoisonMemoryDuration;
					return;
				}
			}
			mem->entries.push_back(AvoidedFoodEntry{ target, config::PoisonMemoryDuration });
		}

		void DecayAvoidedFoodMemory(ecs::Registry& registry, float dt)
		{
			registry.Each<AvoidedFoodMemory>([dt](ecs::Entity, AvoidedFoodMemory& mem) {
				for (auto& entry : mem.entries)
				{
					entry.remainingSeconds -= dt;
				}
				std::erase_if(mem.entries, [](const AvoidedFoodEntry& e) { return e.remainingSeconds <= 0.0f; });
				});
		}

		// Применяет эффект яда к потребителю и заносит ядовитую цель в память избегания
		void ApplyPoisonOnEat(
			ecs::Registry& registry,
			ecs::Entity eater,
			ecs::Entity food,
			Energy& eaterEnergy,
			const Poisonous& poison,
			float dt)
		{
			float drain = poison.energyDrainOnEat * dt;
			if (const auto* resist = registry.FindComponent<PoisonResistance>(eater))
			{
				drain *= std::clamp(1.0f - resist->resistance, 0.0f, 1.0f);
			}
			eaterEnergy.current = std::max(0.0f, eaterEnergy.current - drain);
			RecordAvoidedFood(registry, eater, food);
		}

		// --- Вспомогательные функции проверки целей и управления движением ---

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

		// Обрабатывает одно сущностное действие поиска/поедания пищи для выбранной сущности
		void StepEntityFeeding(
			ecs::Registry& registry,
			const SpatialGrid& grid,
			ecs::Entity entity,
			const Position& pos,
			Velocity& vel,
			Energy& energy,
			const Diet& diet,
			const Movement& move,
			std::vector<ecs::Entity>& candidates,
			float dt)
		{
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
				if (cand == entity || IsAvoidedFood(registry, entity, cand))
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

					if (const auto* poison = registry.FindComponent<Poisonous>(cand))
					{
						ApplyPoisonOnEat(registry, entity, cand, energy, *poison, dt);
					}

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
					const float speed = EffectiveSpeed(registry, entity, move);
					SetVelocityTowards(vel, foodPos->x - pos.x, foodPos->y - pos.y, speed);
				}
			}
		}

		// --- Вспомогательные функции размножения и единых мутаций потомков ---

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

		// Применяет мутации модификаторов параметров для любого потомка
		void ApplyParamMutations(
			ecs::Registry& registry,
			ecs::Entity child,
			bool hasPhotoOnChild,
			std::uniform_real_distribution<float>& mutationDist)
		{
			TraitModifiers mods{};
			bool modsChanged = false;

			if (mutationDist(config::g_rng) < config::ParamMutationChance)
			{
				mods.speedMultiplier *= config::SpeedBoostFactor;
				modsChanged = true;
			}
			if (hasPhotoOnChild && mutationDist(config::g_rng) < config::ParamMutationChance)
			{
				mods.photoMultiplier *= config::PhotoBoostFactor;
				modsChanged = true;
			}
			if (mutationDist(config::g_rng) < config::ParamMutationChance)
			{
				mods.maxEnergyMultiplier *= config::MaxEnergyBoostFactor;
				if (auto* energy = registry.FindComponent<Energy>(child))
				{
					energy->max *= config::MaxEnergyBoostFactor;
				}
				modsChanged = true;
			}

			if (modsChanged)
			{
				registry.AddComponent<TraitModifiers>(child, mods);
			}
		}

		// Единая функция мутаций для любого потомка: мутации не наследуются от родителя,
		// каждый потомок получает новые мутации независимо и по одинаковым вероятностям.
		void ApplyUniformChildMutations(
			ecs::Registry& registry,
			ecs::Entity child,
			bool hasPhotoOnChild,
			Renderable& childRender,
			std::uniform_real_distribution<float>& mutationDist)
		{
			ApplyParamMutations(registry, child, hasPhotoOnChild, mutationDist);

			if (!registry.HasComponent<Movement>(child) &&
				mutationDist(config::g_rng) < config::MutationProbability)
			{
				registry.AddComponent<Movement>(child, Movement{ 2.0f, 0.1f, 0.0f });
				registry.AddComponent<Velocity>(child, Velocity{ 0.0f, 0.0f });
				if (!registry.HasComponent<Metabolism>(child))
				{
					registry.AddComponent<Metabolism>(child, Metabolism{ 0.5f });
				}
				childRender.color = ColorType::Blue;
				childRender.hasMovementIndicator = true;
			}

			bool isPoisonous = false;
			if (!registry.HasComponent<Poisonous>(child) &&
				mutationDist(config::g_rng) < config::PoisonMutationChance)
			{
				registry.AddComponent<Poisonous>(child, Poisonous{ config::PoisonDefaultDrain });
				isPoisonous = true;
			}

			if (hasPhotoOnChild &&
				mutationDist(config::g_rng) < config::LosePhotosynthesisChance)
			{
				registry.RemoveComponent<Photosynthesis>(child);
				hasPhotoOnChild = false;
				if (!registry.HasComponent<Movement>(child) && !isPoisonous)
				{
					childRender.color = ColorType::Gray;
				}
			}

			// Ядовитость отмечается пурпурным цветом, чтобы её было видно в симуляции
			if (isPoisonous)
			{
				childRender.color = ColorType::Magenta;
			}
		}

		void AddPlantChild(
			ecs::Registry& registry,
			ecs::Entity child,
			const Photosynthesis* parentPhoto,
			const FoodSource* parentFood,
			const Reproduction& parentRepro,
			const Renderable& parentRender,
			std::uniform_real_distribution<float>& mutationDist)
		{
			bool hasPhoto = false;
			if (parentPhoto)
			{
				registry.AddComponent<Photosynthesis>(child, *parentPhoto);
				hasPhoto = true;
			}
			if (parentFood)
			{
				registry.AddComponent<FoodSource>(child, *parentFood);
			}
			registry.AddComponent<Reproduction>(child, parentRepro);

			Renderable childRender = parentRender;
			childRender.color = hasPhoto ? ColorType::Green : ColorType::Gray;
			childRender.hasMovementIndicator = false;

			ApplyUniformChildMutations(registry, child, hasPhoto, childRender, mutationDist);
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
			const PoisonResistance* parentResist,
			const Reproduction& parentRepro,
			const Renderable& parentRender,
			std::uniform_real_distribution<float>& mutationDist)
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
			if (parentResist)
			{
				registry.AddComponent<PoisonResistance>(child, *parentResist);
			}
			registry.AddComponent<Reproduction>(child, parentRepro);

			Renderable childRender = parentRender;
			childRender.hasMovementIndicator = registry.HasComponent<Movement>(child);

			ApplyUniformChildMutations(registry, child, false, childRender, mutationDist);
			registry.AddComponent<Renderable>(child, childRender);
		}

		// Создаёт потомка с унаследованными базовыми компонентами, но без наследования мутаций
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
			const PoisonResistance* parentResist,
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
					parentRender, mutationDist);
			}
			else
			{
				AddAnimalChild(registry, child, parentMove, parentMeta, parentDiet,
					parentFood, parentFlee, parentResist, parentRepro, parentRender, mutationDist);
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
		registry.Each<Energy, Photosynthesis>([&registry, dt](ecs::Entity entity, Energy& energy, const Photosynthesis& photo) {
			const float gain = EffectivePhotoGain(registry, entity, photo);
			energy.current = std::min(energy.max, energy.current + gain * dt);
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

						const float speed = EffectiveSpeed(registry, entity, move);
						SetVelocityTowards(vel, pos.x - threatX, pos.y - threatY, speed);
					}
			});
	}

	void UpdateFeeding(ecs::Registry& registry, const SpatialGrid& grid, float dt)
	{
		DecayAvoidedFoodMemory(registry, dt);

		std::vector<ecs::Entity> candidates;

		registry.Each<Position, Velocity, Energy, Diet, Movement>(
			[&registry, &grid, &candidates, dt](
				ecs::Entity entity,
				const Position& pos,
				Velocity& vel,
				Energy& energy,
				const Diet& diet,
				const Movement& move) {
					StepEntityFeeding(registry, grid, entity, pos, vel, energy, diet, move, candidates, dt);
			});
	}

	void UpdateRandomMovement(ecs::Registry& registry, float dt)
	{
		std::uniform_real_distribution<float> angleDist(0.0f, twoPi);

		registry.Each<Velocity, Movement>([&registry, dt, &angleDist](ecs::Entity entity, Velocity& vel, Movement& move) {
			const float speed = EffectiveSpeed(registry, entity, move);
			if (vel.vx == 0.0f && vel.vy == 0.0f)
			{
				SetRandomVelocity(vel, speed, angleDist);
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
			[&registry, dt, &angleDist](ecs::Entity entity, Position& pos, Velocity& vel, const Movement& move, Energy& energy) {
				const float speed = EffectiveSpeed(registry, entity, move);
				if (vel.vx == 0.0f && vel.vy == 0.0f)
				{
					if (speed > 0.0f)
					{
						SetRandomVelocity(vel, speed, angleDist);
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
					SetRandomVelocity(vel, speed, angleDist);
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
			const auto* parentResist = registry.FindComponent<PoisonResistance>(ev.parent);

			const float energyPerChild = ev.energyToSplit / static_cast<float>(ev.count);
			totalEntities += ev.count;

			for (int i = 0; i < ev.count; ++i)
			{
				SpawnChild(registry, *parentPos, *parentEnergy, *parentRepro, *parentRender,
					parentPhoto, parentFood, parentMove, parentMeta, parentDiet, parentFlee,
					parentResist,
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