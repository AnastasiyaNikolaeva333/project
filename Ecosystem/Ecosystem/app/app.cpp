#include "app.h"

#include "../simulation/components.h"
#include "../simulation/config.h"
#include "../simulation/templates.h"

namespace app
{

App::App()
	: m_window(sf::VideoMode({ 800, 800 }), "Ecosystem Simulator")
	, m_renderer(m_window, m_world)
{
	m_world.initialize();
	m_window.setFramerateLimit(60);
}

void App::run()
{
	while (m_window.isOpen())
	{
		handleInput();
		update();
		m_renderer.render();
	}
}

void App::handleInput()
{
	while (const auto event = m_window.pollEvent())
	{
		if (event->is<sf::Event::Closed>())
		{
			m_window.close();
		}
		else if (const auto* keyEvent = event->getIf<sf::Event::KeyPressed>())
		{
			if (keyEvent->code == sf::Keyboard::Key::Space)
			{
				m_is_paused = !m_is_paused;
			}
			else if (keyEvent->code == sf::Keyboard::Key::R)
			{
				m_world.initialize();
			}
		}
		else if (const auto* mouseEvent = event->getIf<sf::Event::MouseButtonPressed>())
		{
			if (mouseEvent->button == sf::Mouse::Button::Left)
			{
				const auto screen_pos = sf::Vector2f(
					static_cast<float>(mouseEvent->position.x),
					static_cast<float>(mouseEvent->position.y));
				const auto world_pos = m_renderer.screenToWorld(screen_pos.x, screen_pos.y);

				sim::templates::createPlant(m_world.registry(), world_pos.x, world_pos.y);
				m_world.rebuildSpatialGrid();
			}
		}
	}
}

void App::update()
{
	if (m_is_paused)
	{
		m_clock.restart();
		return;
	}

	const float frame_time = m_clock.restart().asSeconds();
	m_time_accumulator += frame_time * m_simulation_speed;

	// Ограничиваем накопитель: не больше 5 шагов за кадр, иначе зависание
	const float dt = sim::config::TimeStep;
	const float max_accumulator = dt * 5.0f;
	if (m_time_accumulator > max_accumulator)
	{
		m_time_accumulator = max_accumulator;
	}

	while (m_time_accumulator >= dt)
	{
		m_world.step();
		m_time_accumulator -= dt;
	}
}

} // namespace app