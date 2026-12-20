// app/app.cpp
#include "app.h"
#include "../simulation/components.h"
#include "../simulation/config.h"
#include "../simulation/templates.h"

#include <algorithm>

namespace app
{

	App::App()
		: m_window(sf::VideoMode({ 1000, 800 }), "Ecosystem Simulator",
			sf::Style::Titlebar | sf::Style::Close)
		, m_renderer(m_window, m_world)
	{
		resetWorld();
		m_window.setFramerateLimit(60);
	}

	void App::run()
	{
		while (m_window.isOpen())
		{
			handleInput();
			update();
			m_renderer.render(m_world.registry(), m_sim_time);
		}
	}

	void App::resetWorld()
	{
		m_world.initialize();
		m_time_accumulator = 0.0f;
		m_sim_time = 0.0f;
		m_clock.restart();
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
					resetWorld();
				}
				else if (keyEvent->code == sf::Keyboard::Key::N && m_is_paused)
				{
					m_world.step();
					m_sim_time += sim::config::TimeStep;
				}
				else if (keyEvent->code == sf::Keyboard::Key::Equal)
				{
					m_simulation_speed = std::min(m_simulation_speed + 0.5f, 5.0f);
				}
				else if (keyEvent->code == sf::Keyboard::Key::Hyphen)
				{
					m_simulation_speed = std::max(m_simulation_speed - 0.5f, 0.5f);
				}
				else if (keyEvent->code == sf::Keyboard::Key::Num1)
				{
					m_selected_template = 1;
				}
				else if (keyEvent->code == sf::Keyboard::Key::Num2)
				{
					m_selected_template = 2;
				}
				else if (keyEvent->code == sf::Keyboard::Key::Num3)
				{
					m_selected_template = 3;
				}
			}
			else if (const auto* mouseEvent = event->getIf<sf::Event::MouseButtonPressed>())
			{
				if (mouseEvent->button == sf::Mouse::Button::Left)
				{
					const auto world_pos = m_renderer.screenToWorld(
						static_cast<float>(mouseEvent->position.x),
						static_cast<float>(mouseEvent->position.y));

					if (m_selected_template == 1)
					{
						sim::templates::createPlant(m_world.registry(), world_pos.x, world_pos.y);
					}
					else if (m_selected_template == 2)
					{
						sim::templates::createHerbivore(m_world.registry(), world_pos.x, world_pos.y);
					}
					else if (m_selected_template == 3)
					{
						sim::templates::createPredator(m_world.registry(), world_pos.x, world_pos.y);
					}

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
			m_sim_time += dt;
		}
	}

} // namespace app
