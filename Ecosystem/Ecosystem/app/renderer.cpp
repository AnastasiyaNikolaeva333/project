#include "Renderer.h"
#include "../ecs/Ecs.h"
#include <iostream>
#include <iomanip>
#include <algorithm> // Для std::clamp

namespace app
{

	Renderer::Renderer(sf::RenderWindow& window, const sim::World& world)
		: m_window(window)
		, m_world(world)
	{
		const auto size = window.getSize();
		m_scale_x = static_cast<float>(size.x) / sim::config::WorldWidth;
		m_scale_y = static_cast<float>(size.y) / sim::config::WorldHeight;
	}

	sf::Vector2f Renderer::WorldToScreen(float world_x, float world_y) const
	{
		return sf::Vector2f(world_x * m_scale_x, world_y * m_scale_y);
	}

	sf::Vector2f Renderer::ScreenToWorld(float screen_x, float screen_y) const
	{
		return sf::Vector2f(screen_x / m_scale_x, screen_y / m_scale_y);
	}

	void Renderer::Render(const ecs::Registry& registry, float sim_time)
	{
		// Очистка экрана всегда первой (темно-серый предотвращает белые вспышки ОС)
		m_window.clear(sf::Color(30, 30, 30));

		registry.Each<sim::Position, sim::Renderable>(
			[this, &registry](ecs::Entity entity, const sim::Position& pos, const sim::Renderable& render) {

				if (pos.x < 0.0f || pos.x > sim::config::WorldWidth ||
					pos.y < 0.0f || pos.y > sim::config::WorldHeight) {
					return;
				}

				const auto sp = WorldToScreen(pos.x, pos.y);

				// ИСПРАВЛЕНО: используем точное имя поля из Components.h
				const float size = render.sizePx;

				sf::Color color = sf::Color::White;
				switch (render.color)
				{
				case sim::ColorType::Green:  color = sf::Color::Green; break;
				case sim::ColorType::Yellow: color = sf::Color::Yellow; break;
				case sim::ColorType::Red:    color = sf::Color::Red; break;
				case sim::ColorType::Blue:   color = sf::Color::Blue; break;
				case sim::ColorType::Gray:   color = sf::Color(128, 128, 128); break;
				}

				if (render.shape == sim::ShapeType::Triangle)
				{
					sf::ConvexShape triangle(3);
					triangle.setPoint(0, sf::Vector2f(0, -size));
					triangle.setPoint(1, sf::Vector2f(-size * 0.7f, size * 0.7f));
					triangle.setPoint(2, sf::Vector2f(size * 0.7f, size * 0.7f));
					triangle.setPosition(sp);
					triangle.setFillColor(color);
					m_window.draw(triangle);
				}
				else if (render.shape == sim::ShapeType::Square)
				{
					sf::RectangleShape square(sf::Vector2f(size, size));
					square.setPosition(sf::Vector2f(sp.x - size / 2.0f, sp.y - size / 2.0f));
					square.setFillColor(color);
					m_window.draw(square);
				}
				else
				{
					sf::CircleShape circle(size / 2.0f);
					circle.setPosition(sf::Vector2f(sp.x - size / 2.0f, sp.y - size / 2.0f));
					circle.setFillColor(color);
					m_window.draw(circle);
				}

				// ИСПРАВЛЕНО: используем точное имя поля из Components.h
				if (render.hasMovementIndicator)
				{
					float tailLength = size * 0.8f;
					float tailThickness = 2.0f;
					sf::RectangleShape tail(sf::Vector2f(tailLength, tailThickness));
					tail.setPosition(sf::Vector2f(sp.x + size / 2.0f, sp.y - tailThickness / 2.0f));
					tail.setFillColor(color);
					m_window.draw(tail);
				}

				const auto* energy = registry.FindComponent<sim::Energy>(entity);
				if (energy && energy->max > 0.0f)
				{
					const float bar_width = size;
					const float bar_height = 3.0f;

					// ЗАЩИТА ОТ АРТЕФАКТОВ: жестко ограничиваем от 0.0 до 1.0
					const float fill_ratio = std::clamp(energy->current / energy->max, 0.0f, 1.0f);

					sf::RectangleShape bar_bg(sf::Vector2f(bar_width, bar_height));
					bar_bg.setPosition(sf::Vector2f(sp.x - size / 2.0f, sp.y - size / 2.0f - 5.0f));
					bar_bg.setFillColor(sf::Color(50, 50, 50));
					m_window.draw(bar_bg);

					sf::RectangleShape bar_fill(sf::Vector2f(bar_width * fill_ratio, bar_height));
					bar_fill.setPosition(sf::Vector2f(sp.x - size / 2.0f, sp.y - size / 2.0f - 5.0f));
					bar_fill.setFillColor(sf::Color::White);
					m_window.draw(bar_fill);
				}
			});

		// Статистика в консоль
		static int last_printed_second = -1;
		const int current_second = static_cast<int>(sim_time);
		if (current_second > last_printed_second)
		{
			last_printed_second = current_second;
			int total = 0, photosyn = 0, herbivores = 0, carnivores = 0, movable = 0;

			registry.Each<sim::Position>([&total](ecs::Entity, const sim::Position&) { total++; });
			registry.Each<sim::Photosynthesis>([&photosyn](ecs::Entity, const sim::Photosynthesis&) { photosyn++; });
			registry.Each<sim::Diet>([&herbivores, &carnivores](ecs::Entity, const sim::Diet& diet) {
				if (diet.type == sim::DietType::Herbivore) herbivores++;
				if (diet.type == sim::DietType::Carnivore) carnivores++;
				});
			registry.Each<sim::Movement>([&movable](ecs::Entity, const sim::Movement&) { movable++; });

			std::cout << std::fixed << std::setprecision(1);
			std::cout << "[Stats] Time: " << sim_time << "s"
				<< " | Total: " << total
				<< " | Photosyn: " << photosyn
				<< " | Herbivores: " << herbivores
				<< " | Carnivores: " << carnivores
				<< " | Movable: " << movable
				<< "\n";
		}

		m_window.display();
	}

} // namespace app