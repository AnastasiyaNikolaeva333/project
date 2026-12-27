#include "App.h"
#include "../simulation/Components.h"
#include "../simulation/Config.h"
#include "../simulation/Templates.h"

namespace app
{

	App::App()
		: m_window(sf::VideoMode(1000, 800), "Ecosystem Simulator",
			sf::Style::Titlebar | sf::Style::Close)
		, m_renderer(m_window, m_world)
		, m_sim_time(0.0f)
	{
		m_world.Initialize();
		m_window.setVerticalSyncEnabled(true); // Убирает белые вспышки
	}

	void App::Run()
	{
		// ФИКСИРОВАННЫЙ ШАГ ВРЕМЕНИ: скорость не зависит от FPS
		const sf::Time timePerFrame = sf::seconds(sim::config::TimeStep);
		sf::Time timeSinceLastUpdate = sf::Time::Zero;
		sf::Clock clock;

		while (m_window.isOpen())
		{
			HandleInput();

			sf::Time elapsedTime = clock.restart();

			// Защита от "спирали смерти" при сворачивании окна
			if (elapsedTime > sf::seconds(0.25f))
			{
				elapsedTime = sf::seconds(0.25f);
			}

			timeSinceLastUpdate += elapsedTime * m_simulation_speed;

			// Выполняем логику строго фиксированными шагами
			while (timeSinceLastUpdate >= timePerFrame)
			{
				timeSinceLastUpdate -= timePerFrame;
				m_world.Step();
				m_sim_time += sim::config::TimeStep;
			}

			m_renderer.Render(m_world.Registry(), m_sim_time);
		}
	}

	void App::HandleInput()
	{
		sf::Event event;
		// SFML 2: pollEvent принимает event по ссылке
		while (m_window.pollEvent(event))
		{
			if (event.type == sf::Event::Closed)
			{
				m_window.close();
			}
			else if (event.type == sf::Event::KeyPressed)
			{
				if (event.key.code == sf::Keyboard::Space)
					m_is_paused = !m_is_paused;
				else if (event.key.code == sf::Keyboard::R)
				{
					m_world.Initialize();
					m_sim_time = 0.0f;
				}
				else if (event.key.code == sf::Keyboard::N && m_is_paused)
				{
					m_world.Step();
					m_sim_time += sim::config::TimeStep;
				}
				else if (event.key.code == sf::Keyboard::Equal)
					m_simulation_speed = std::min(m_simulation_speed + 0.5f, 5.0f);
				else if (event.key.code == sf::Keyboard::Dash)
					m_simulation_speed = std::max(m_simulation_speed - 0.5f, 0.5f);
				else if (event.key.code == sf::Keyboard::Num1)
					m_selected_template = 1;
				else if (event.key.code == sf::Keyboard::Num2)
					m_selected_template = 2;
				else if (event.key.code == sf::Keyboard::Num3)
					m_selected_template = 3;
			}
			else if (event.type == sf::Event::MouseButtonPressed)
			{
				if (event.mouseButton.button == sf::Mouse::Left)
				{
					const auto screen_pos = sf::Vector2f(
						static_cast<float>(event.mouseButton.x),
						static_cast<float>(event.mouseButton.y));
					const auto world_pos = m_renderer.ScreenToWorld(screen_pos.x, screen_pos.y);

					if (m_selected_template == 1)
						sim::templates::CreatePlant(m_world.Registry(), world_pos.x, world_pos.y);
					else if (m_selected_template == 2)
						sim::templates::CreateHerbivore(m_world.Registry(), world_pos.x, world_pos.y);
					else
						sim::templates::CreatePredator(m_world.Registry(), world_pos.x, world_pos.y);

					m_world.RebuildSpatialGrid();
				}
			}
		}
	}

} // namespace app