#include "renderer.h"

#include "../ecs/ecs.h"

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

sf::Vector2f Renderer::worldToScreen(float world_x, float world_y) const
{
	return { world_x * m_scale_x, world_y * m_scale_y };
}

sf::Vector2f Renderer::screenToWorld(float screen_x, float screen_y) const
{
	return { screen_x / m_scale_x, screen_y / m_scale_y };
}

void Renderer::render()
{
	m_window.clear(sf::Color(30, 30, 30));

	m_world.registry().Each<sim::Position, sim::Renderable>(
		[this](ecs::Entity entity, const sim::Position& pos, const sim::Renderable& render) {
			const auto screen_pos = worldToScreen(pos.x, pos.y);
			const float size = render.size_px;

			sf::Color color = sf::Color::White;
			switch (render.color)
			{
			case sim::ColorType::Green:
				color = sf::Color::Green;
				break;
			case sim::ColorType::Yellow:
				color = sf::Color::Yellow;
				break;
			case sim::ColorType::Red:
				color = sf::Color::Red;
				break;
			case sim::ColorType::Blue:
				color = sf::Color::Blue;
				break;
			case sim::ColorType::Gray:
				color = sf::Color(128, 128, 128);
				break;
			}

			if (render.shape == sim::ShapeType::Triangle)
			{
				sf::ConvexShape triangle(3);
				triangle.setPoint(0, { 0, -size });
				triangle.setPoint(1, { -size * 0.7f, size * 0.7f });
				triangle.setPoint(2, { size * 0.7f, size * 0.7f });
				triangle.setPosition(screen_pos);
				triangle.setFillColor(color);
				m_window.draw(triangle);
			}
			else if (render.shape == sim::ShapeType::Square)
			{
				sf::RectangleShape square({ size, size });
				square.setPosition({ screen_pos.x - size / 2, screen_pos.y - size / 2 });
				square.setFillColor(color);
				m_window.draw(square);
			}
			else
			{
				sf::CircleShape circle(size / 2);
				circle.setPosition({ screen_pos.x - size / 2, screen_pos.y - size / 2 });
				circle.setFillColor(color);
				m_window.draw(circle);
			}

			if (render.has_movement_indicator)
			{
				sf::RectangleShape tail({ size * 0.8f, 2.0f });
				tail.setPosition({ screen_pos.x + size / 2, screen_pos.y - 1.0f });
				tail.setFillColor(color);
				m_window.draw(tail);
			}

			const auto* energy = m_world.registry().FindComponent<sim::Energy>(entity);
			if (energy && energy->max > 0.0f)
			{
				const float bar_width = size;
				const float bar_height = 3.0f;
				const float fill_ratio = energy->current / energy->max;

				sf::RectangleShape bar_bg({ bar_width, bar_height });
				bar_bg.setPosition({ screen_pos.x - size / 2, screen_pos.y - size / 2 - 5.0f });
				bar_bg.setFillColor(sf::Color(50, 50, 50));
				m_window.draw(bar_bg);

				sf::RectangleShape bar_fill({ bar_width * fill_ratio, bar_height });
				bar_fill.setPosition({ screen_pos.x - size / 2, screen_pos.y - size / 2 - 5.0f });
				bar_fill.setFillColor(sf::Color::White);
				m_window.draw(bar_fill);
			}
		});

	m_window.display();
}

} // namespace app