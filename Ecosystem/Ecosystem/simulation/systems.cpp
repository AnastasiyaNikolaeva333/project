#include "systems.h"

#include "components.h"
#include "config.h"
#include "templates.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <vector>

namespace sim::systems
{

	void updateMetabolism(ecs::Registry& registry, float dt)
	{
		registry.Each<Energy, Metabolism>([dt](ecs::Entity, Energy& energy, const Metabolism& meta) {
			energy.current -= meta.cost_per_second * dt;
			if (energy.current < 0.0f)
				energy.current = 0.0f;
			});
	}

	void updatePhotosynthesis(ecs::Registry& registry, float dt)
	{
		registry.Each<Energy, Photosynthesis>([dt](ecs::Entity, Energy& energy, const Photosynthesis& photo) {
			energy.current += photo.gain_per_second * dt;
			if (energy.current > energy.max)
				energy.current = energy.max;
			});
	}

	void resetVelocity(ecs::Registry& registry)
	{
		registry.Each<Velocity>([](ecs::Entity, Velocity& vel) {
			vel.vx = 0.0f;
			vel.vy = 0.0f;
			});
	}

	void updateFlee(ecs::Registry& registry, const SpatialGrid& grid, float /*dt*/)
	{
		registry.Each<Position, Velocity, Movement, Flee, FoodSource>(
			[&registry, &grid](ecs::Entity entity, Position& pos, Velocity& vel, const Movement& move, const Flee& flee, const FoodSource& my_food) {
				auto candidates = grid.query_candidates(pos.x, pos.y, flee.danger_radius);
				float threat_x = 0.0f, threat_y = 0.0f;
				int threat_count = 0;

				for (ecs::Entity cand : candidates)
				{
					if (cand == entity)
						continue;
					const auto* cand_pos = registry.FindComponent<Position>(cand);
					const auto* cand_diet = registry.FindComponent<Diet>(cand);
					if (!cand_pos || !cand_diet)
						continue;

					float dx = cand_pos->x - pos.x;
					float dy = cand_pos->y - pos.y;
					if (dx * dx + dy * dy < flee.danger_radius * flee.danger_radius)
					{
						bool is_threat = false;
						if (cand_diet->type == DietType::Herbivore && my_food.is_plant_food)
							is_threat = true;
						if (cand_diet->type == DietType::Carnivore && my_food.is_animal_food)
							is_threat = true;

						if (is_threat)
						{
							threat_x += cand_pos->x;
							threat_y += cand_pos->y;
							threat_count++;
						}
					}
				}

				// Если есть угроза — ПЕРЕОПРЕДЕЛЯЕМ скорость (убегаем)
				if (threat_count > 0)
				{
					threat_x /= threat_count;
					threat_y /= threat_count;
					float dir_x = pos.x - threat_x;
					float dir_y = pos.y - threat_y;
					float len = std::sqrt(dir_x * dir_x + dir_y * dir_y);
					if (len > 0.001f)
					{
						vel.vx = (dir_x / len) * move.max_speed;
						vel.vy = (dir_y / len) * move.max_speed;
					}
				}
				// Если угрозы нет — НЕ трогаем скорость (organism продолжает двигаться в выбранном направлении)
			});
	}

	void updateFeeding(ecs::Registry& registry, const SpatialGrid& grid, float dt)
	{
		registry.Each<Position, Velocity, Energy, Diet, Movement>(
			[&registry, &grid, dt](ecs::Entity entity, Position& pos, Velocity& vel, Energy& energy, const Diet& diet, const Movement& move) {
				auto candidates = grid.query_candidates(pos.x, pos.y, diet.detection_radius);
				ecs::Entity nearest_food = ecs::Entity::Null();
				float min_dist_sq = diet.detection_radius * diet.detection_radius;

				for (ecs::Entity cand : candidates)
				{
					if (cand == entity)
						continue;
					const auto* cand_pos = registry.FindComponent<Position>(cand);
					const auto* cand_energy = registry.FindComponent<Energy>(cand);
					const auto* cand_food = registry.FindComponent<FoodSource>(cand);
					const auto* cand_diet = registry.FindComponent<Diet>(cand);

					if (!cand_pos || !cand_energy || !cand_food)
						continue;
					if (cand_energy->current <= 0.0f)
						continue;

					bool is_valid_food = false;
					if (diet.type == DietType::Herbivore && cand_food->is_plant_food)
						is_valid_food = true;
					if (diet.type == DietType::Carnivore && cand_food->is_animal_food && (!cand_diet || cand_diet->type != DietType::Carnivore))
						is_valid_food = true;

					if (is_valid_food)
					{
						float dx = cand_pos->x - pos.x;
						float dy = cand_pos->y - pos.y;
						float dist_sq = dx * dx + dy * dy;

						if (dist_sq <= diet.feeding_radius * diet.feeding_radius)
						{
							// Едим! Передаём энергию
							float transfer = std::min({ diet.consumption_rate * dt, cand_energy->current, energy.max - energy.current });
							energy.current += transfer;
							registry.GetComponent<Energy>(cand).current -= transfer;
							// НЕ меняем скорость — organism стоит и ест
							return;
						}
						else if (dist_sq < min_dist_sq)
						{
							min_dist_sq = dist_sq;
							nearest_food = cand;
						}
					}
				}

				// Если нашли еду далеко — ПЕРЕОПРЕДЕЛЯЕМ скорость (идём к еде)
				if (nearest_food)
				{
					const auto* food_pos = registry.FindComponent<Position>(nearest_food);
					if (food_pos)
					{
						float dx = food_pos->x - pos.x;
						float dy = food_pos->y - pos.y;
						float len = std::sqrt(dx * dx + dy * dy);
						if (len > 0.001f)
						{
							vel.vx = (dx / len) * move.max_speed;
							vel.vy = (dy / len) * move.max_speed;
						}
					}
				}
				// Если еды нет — НЕ трогаем скорость (organism продолжает двигаться в выбранном направлении)
			});
	}

	void updateRandomMovement(ecs::Registry& registry, float dt)
	{
		registry.Each<Velocity, Movement>([dt](ecs::Entity, Velocity& vel, Movement& move) {
			// Если organism стоит (скорость = 0) ИЛИ таймер истёк — выбираем новое направление
			if ((vel.vx == 0.0f && vel.vy == 0.0f) || move.wander_timer <= 0.0f)
			{
				float angle = std::uniform_real_distribution<float>(0.0f, 2.0f * 3.14159f)(config::g_rng);
				vel.vx = std::cos(angle) * move.max_speed;
				vel.vy = std::sin(angle) * move.max_speed;
				move.wander_timer = config::WanderDuration; // 6 секунд
			}
			else
			{
				// Organism движется — просто уменьшаем таймер
				move.wander_timer -= dt;
			}
			});
	}

	void updateMovement(ecs::Registry& registry, float dt)
	{
		// Радиус объекта в метрах (20px / 10 scale = 2m / 2 = 1m)
		const float radius = 1.0f;

		registry.Each<Position, Velocity, Movement, Energy>([dt, radius](ecs::Entity, Position& pos, Velocity& vel, const Movement& move, Energy& energy) {
			if (vel.vx == 0.0f && vel.vy == 0.0f)
				return;

			float next_x = pos.x + vel.vx * dt;
			float next_y = pos.y + vel.vy * dt;

			bool hit_wall = false;

			// Проверка по X с учетом радиуса
			if (next_x < radius) {
				next_x = radius;
				hit_wall = true;
			}
			else if (next_x > sim::config::WorldWidth - radius) {
				next_x = sim::config::WorldWidth - radius;
				hit_wall = true;
			}

			// Проверка по Y с учетом радиуса
			if (next_y < radius) {
				next_y = radius;
				hit_wall = true;
			}
			else if (next_y > sim::config::WorldHeight - radius) {
				next_y = sim::config::WorldHeight - radius;
				hit_wall = true;
			}

			// Если ударились о стену — меняем направление
			if (hit_wall) {
				float angle = std::uniform_real_distribution<float>(0.0f, 6.28318f)(sim::config::g_rng);
				vel.vx = std::cos(angle) * move.max_speed;
				vel.vy = std::sin(angle) * move.max_speed;
			}

			// Расход энергии
			float dist = std::sqrt((next_x - pos.x) * (next_x - pos.x) + (next_y - pos.y) * (next_y - pos.y));
			energy.current = std::max(0.0f, energy.current - move.energy_cost_per_meter * dist);

			pos.x = next_x;
			pos.y = next_y;
			});
	}

	void updateReproduction(ecs::Registry& registry, float dt)
	{
		struct ReproEvent
		{
			ecs::Entity parent;
			int count;
			float energy_to_split;
		};
		std::vector<ReproEvent> events;

		int plant_count = 0;
		registry.Each<sim::Photosynthesis>([&plant_count](ecs::Entity, const sim::Photosynthesis&) {
			++plant_count;
			});

		registry.Each<Position, Energy, Reproduction>(
			[dt, &events, &plant_count](ecs::Entity entity, const Position&, Energy& energy, Reproduction& repro) {
				repro.time_since_last += dt;
				if (energy.current >= energy.max * repro.energy_threshold_ratio && repro.time_since_last >= repro.cooldown_seconds)
				{
					if (repro.offspring_count > 1)
					{
						if (plant_count + repro.offspring_count > sim::config::MaxPlants)
							return;
						plant_count += repro.offspring_count;
					}

					events.push_back({ entity, repro.offspring_count, energy.current * repro.energy_transfer_ratio });
					repro.time_since_last = 0.0f;

					if (repro.offspring_count > 1)
					{
						energy.current = 0.0f;
					}
					else
					{
						energy.current -= (energy.max * repro.energy_transfer_ratio);
					}
				}
			});

		int total_entities = 0;
		registry.Each<Position>([&total_entities](ecs::Entity, const Position&) {
			++total_entities;
			});

		for (const auto& ev : events)
		{
			if (total_entities + ev.count > sim::config::MaxEntities)
				break;
			total_entities += ev.count;

			float energy_per_child = ev.energy_to_split / ev.count;
			const auto* parent_pos = registry.FindComponent<Position>(ev.parent);
			if (!parent_pos)
				continue;

			bool is_plant = registry.HasComponent<Photosynthesis>(ev.parent);

			for (int i = 0; i < ev.count; ++i)
			{
				float angle = (static_cast<float>(i) / std::max(1, ev.count)) * 2.0f * 3.14159f;
				float spawn_r = registry.GetComponent<Reproduction>(ev.parent).spawn_radius;

				float sx = std::clamp(parent_pos->x + std::cos(angle) * spawn_r, 0.0f, sim::config::WorldWidth);
				float sy = std::clamp(parent_pos->y + std::sin(angle) * spawn_r, 0.0f, sim::config::WorldHeight);

				ecs::Entity child = registry.CreateEntity();
				registry.AddComponent<Position>(child, Position{ sx, sy });

				float parent_max = registry.GetComponent<Energy>(ev.parent).max;
				registry.AddComponent<Energy>(child, Energy{ energy_per_child, parent_max });

				if (is_plant)
				{
					registry.AddComponent<Photosynthesis>(child, registry.GetComponent<Photosynthesis>(ev.parent));
					registry.AddComponent<FoodSource>(child, registry.GetComponent<FoodSource>(ev.parent));
					registry.AddComponent<Reproduction>(child, registry.GetComponent<Reproduction>(ev.parent));
					registry.AddComponent<Renderable>(child, registry.GetComponent<Renderable>(ev.parent));

					if (std::uniform_real_distribution<float>(0.0f, 1.0f)(sim::config::g_rng) < sim::config::MutationProbability)
					{
						registry.AddComponent<Movement>(child, Movement{ 1.0f, 0.1f, 0.0f });
						registry.AddComponent<Velocity>(child, Velocity{ 0.0f, 0.0f });
						registry.AddComponent<Metabolism>(child, Metabolism{ 0.5f });
						auto& render = registry.GetComponent<Renderable>(child);
						render.has_movement_indicator = true;
						render.color = ColorType::Blue;
					}
				}
				else
				{
					registry.AddComponent<Velocity>(child, Velocity{ 0.0f, 0.0f });
					registry.AddComponent<Movement>(child, registry.GetComponent<Movement>(ev.parent));
					registry.AddComponent<Metabolism>(child, registry.GetComponent<Metabolism>(ev.parent));
					registry.AddComponent<Diet>(child, registry.GetComponent<Diet>(ev.parent));
					registry.AddComponent<FoodSource>(child, registry.GetComponent<FoodSource>(ev.parent));
					registry.AddComponent<Flee>(child, registry.GetComponent<Flee>(ev.parent));
					registry.AddComponent<Reproduction>(child, registry.GetComponent<Reproduction>(ev.parent));
					registry.AddComponent<Renderable>(child, registry.GetComponent<Renderable>(ev.parent));
				}
			}
		}
	}

	void updateDeath(ecs::Registry& registry)
	{
		std::vector<ecs::Entity> to_destroy;

		registry.Each<Energy>([&to_destroy](ecs::Entity entity, const Energy& energy) {
			if (energy.current <= 0.0f)
			{
				to_destroy.push_back(entity);
			}
			});

		for (ecs::Entity entity : to_destroy)
		{
			registry.DestroyEntity(entity);
		}
	}

} // namespace sim::systems