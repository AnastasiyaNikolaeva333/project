#include "App.h"
#include "../simulation/Components.h"
#include "../simulation/Config.h"
#include "../simulation/Templates.h"

#include <algorithm>

namespace app
{

	App::App()
		: m_window(
			sf::VideoMode({ m_windowWidth, m_windowHeight }),
			"Ecosystem Simulator",
			sf::Style::Titlebar | sf::Style::Close)
		, m_renderer(m_window, m_world)
	{
		ResetWorld();
		m_window.setFramerateLimit(m_frameRateLimit);
	}

	void App::Run()
	{
		while (m_window.isOpen())
		{
			HandleInput();
			Update();
			m_renderer.Render(m_world.Registry(), m_sumTime);
		}
	}

	void App::ResetWorld()
	{
		m_world.Initialize();
		m_timeAccumulator = 0.0f;
		m_sumTime = 0.0f;
		m_clock.restart();
	}

	void App::HandleInput()
	{
		while (const auto event = m_window.pollEvent())
		{
			if (event->is<sf::Event::Closed>())
			{
				m_window.close();
				continue;
			}

			if (const auto* keyEvent = event->getIf<sf::Event::KeyPressed>())
			{
				switch (keyEvent->code)
				{
				case sf::Keyboard::Key::Space:
					m_isPaused = !m_isPaused;
					break;
				case sf::Keyboard::Key::R:
					ResetWorld();
					break;
				case sf::Keyboard::Key::N:
					if (m_isPaused)
					{
						m_world.Step();
						m_sumTime += sim::config::TimeStep;
					}
					break;
				case sf::Keyboard::Key::Equal:
					m_simulationSpeed = std::min(m_simulationSpeed + m_speedStep, m_maxSpeed);
					break;
				case sf::Keyboard::Key::Hyphen:
					m_simulationSpeed = std::max(m_simulationSpeed - m_speedStep, m_minSpeed);
					break;
				case sf::Keyboard::Key::Num1:
					m_selectedTemplate = 1;
					break;
				case sf::Keyboard::Key::Num2:
					m_selectedTemplate = 2;
					break;
				case sf::Keyboard::Key::Num3:
					m_selectedTemplate = 3;
					break;
				default:
					break;
				}
				continue;
			}

			if (const auto* mouseEvent = event->getIf<sf::Event::MouseButtonPressed>())
			{
				if (mouseEvent->button == sf::Mouse::Button::Left)
				{
					const sf::Vector2f worldPos = sf::Vector2f{
						static_cast<float>(mouseEvent->position.x),
						static_cast<float>(mouseEvent->position.y) };

					if (m_selectedTemplate == 1)
					{
						sim::templates::CreatePlant(m_world.Registry(), worldPos.x, worldPos.y);
					}
					else if (m_selectedTemplate == 2)
					{
						sim::templates::CreateHerbivore(m_world.Registry(), worldPos.x, worldPos.y);
					}
					else if (m_selectedTemplate == 3)
					{
						sim::templates::CreatePredator(m_world.Registry(), worldPos.x, worldPos.y);
					}

					m_world.RebuildSpatialGrid();
				}
			}
		}
	}

	void App::Update()
	{
		if (m_isPaused)
		{
			m_clock.restart();
			return;
		}

		const float frameTime = m_clock.restart().asSeconds();
		m_timeAccumulator += frameTime * m_simulationSpeed;

		const float dt = sim::config::TimeStep;
		const float maxAccumulator = dt * m_maxAccumulatorSteps;
		if (m_timeAccumulator > maxAccumulator)
		{
			m_timeAccumulator = maxAccumulator;
		}

		while (m_timeAccumulator >= dt)
		{
			m_world.Step();
			m_timeAccumulator -= dt;
			m_sumTime += dt;
		}
	}

} // namespace app
