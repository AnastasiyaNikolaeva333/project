#include "Renderer.h"
#include "../ecs/Ecs.h"

#include <algorithm>
#include <iomanip>
#include <iostream>

namespace app
{
	Renderer::Renderer(sf::RenderWindow& window, const sim::World& world)
		: m_window(window)
		, m_world(world)
		, m_triangle(3)
		, m_square({ 1.0f, 1.0f })
		, m_circle(0.5f)
		, m_tail({ 1.0f, m_tailHeight })
		, m_barBg({ 1.0f, m_energyBarHeight })
		, m_barFill({ 1.0f, m_energyBarHeight })
	{
		const auto size = window.getSize();
		m_scaleX = static_cast<float>(size.x) / sim::config::WorldWidth;
		m_scaleY = static_cast<float>(size.y) / sim::config::WorldHeight;

		m_barBg.setFillColor(sf::Color(50, 50, 50));
		m_barFill.setFillColor(sf::Color::White);
	}

	sf::Vector2f Renderer::WorldToScreen(float worldX, float worldY) const
	{
		return { worldX * m_scaleX, worldY * m_scaleY };
	}

	/*sf::Vector2f Renderer::ScreenToWorld(float screenX, float screenY) const
	{
		return { screenX / m_scaleX, screenY / m_scaleY };
	}*/

	void Renderer::Render(const ecs::Registry& registry, float simTime)
	{
		m_window.clear(sf::Color(30, 30, 30));

		registry.Each<sim::Position, sim::Renderable>(
			[this, &registry](ecs::Entity entity, const sim::Position& pos, const sim::Renderable& render) {
				const auto screenPos = WorldToScreen(pos.x, pos.y);
				const float size = render.sizePx;
				const float halfSize = size * 0.5f;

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
					m_triangle.setPoint(0, { 0.0f, -size });
					m_triangle.setPoint(1, { -size * 0.7f, size * 0.7f });
					m_triangle.setPoint(2, { size * 0.7f, size * 0.7f });
					m_triangle.setPosition(screenPos);
					m_triangle.setFillColor(color);
					m_window.draw(m_triangle);
				}
				else if (render.shape == sim::ShapeType::Square)
				{
					m_square.setSize({ size, size });
					m_square.setPosition({ screenPos.x - halfSize, screenPos.y - halfSize });
					m_square.setFillColor(color);
					m_window.draw(m_square);
				}
				else
				{
					m_circle.setRadius(halfSize);
					m_circle.setPosition({ screenPos.x - halfSize, screenPos.y - halfSize });
					m_circle.setFillColor(color);
					m_window.draw(m_circle);
				}

				if (render.hasMovementIndicator)
				{
					m_tail.setSize({ size * m_tailWidthFactor, m_tailHeight });
					m_tail.setPosition({ screenPos.x + halfSize, screenPos.y - (m_tailHeight * 0.5f) });
					m_tail.setFillColor(color);
					m_window.draw(m_tail);
				}

				const auto* energy = registry.FindComponent<sim::Energy>(entity);
				if (energy && energy->max > 0.0f)
				{
					const float fillRatio = std::clamp(energy->current / energy->max, 0.0f, 1.0f);
					const float barY = screenPos.y - halfSize - m_energyBarOffsetY;
					const float barX = screenPos.x - halfSize;

					m_barBg.setSize({ size, m_energyBarHeight });
					m_barBg.setPosition({ barX, barY });
					m_window.draw(m_barBg);

					m_barFill.setSize({ size * fillRatio, m_energyBarHeight });
					m_barFill.setPosition({ barX, barY });
					m_window.draw(m_barFill);
				}
			});

		static int lastPrintedSecond = -1;
		const int currentSecond = static_cast<int>(simTime);
		if (currentSecond > lastPrintedSecond)
		{
			lastPrintedSecond = currentSecond;

			int total = 0, photosyn = 0, herbivores = 0, carnivores = 0, movable = 0;
			registry.Each<sim::Position>([&total](ecs::Entity, const sim::Position&) { ++total; });
			registry.Each<sim::Photosynthesis>([&photosyn](ecs::Entity, const sim::Photosynthesis&) { ++photosyn; });
			registry.Each<sim::Diet>([&herbivores, &carnivores](ecs::Entity, const sim::Diet& diet) {
				if (diet.type == sim::DietType::Herbivore) ++herbivores;
				if (diet.type == sim::DietType::Carnivore) ++carnivores;
				});
			registry.Each<sim::Movement>([&movable](ecs::Entity, const sim::Movement&) { ++movable; });

			std::cout << std::fixed << std::setprecision(1);
			std::cout << "[Stats] Time: " << simTime << "s"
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