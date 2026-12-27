#include "App.h"
#include "../simulation/Components.h"
#include "../simulation/Config.h"
#include "../simulation/Templates.h"

#include <algorithm>

namespace app
{

	App::App()
		: m_window(
			sf::VideoMode({ WindowWidth, WindowHeight }),
			"Ecosystem Simulator",
			sf::Style::Titlebar | sf::Style::Close)
		, m_renderer(m_window, m_world)
	{
		ResetWorld();
		m_window.setFramerateLimit(FrameRateLimit);
	}

	void App::Run()
	{
		while (m_window.isOpen())
		{
			HandleInput();

			if (m_isPaused)
			{
				m_clock.restart();
				RenderFrame();
				continue;
			}

			const float frameTime = m_clock.restart().asSeconds();
			UpdateSimulation(frameTime);
			RenderFrame();
		}
	}

	void App::UpdateSimulation(float frameTime)
	{
		m_timeAccumulator += frameTime * m_simulationSpeed;

		const float dt = sim::config::TimeStep;
		const float maxAccumulator = dt * MaxAccumulatorSteps;
		if (m_timeAccumulator > maxAccumulator)
		{
			m_timeAccumulator = maxAccumulator;
		}

		while (m_timeAccumulator >= dt)
		{
			m_world.Step();
			m_timeAccumulator -= dt;
			m_simTime += dt;
		}
	}

	void App::RenderFrame()
	{
		m_renderer.Render(m_world.Registry(), m_simTime, m_debugFlags);
	}

	void App::ResetWorld()
	{
		m_world.Initialize();
		m_timeAccumulator = 0.0f;
		m_simTime = 0.0f;
		m_clock.restart();
	}

	void App::HandleInput()
	{
		while (const auto event = m_window.pollEvent())
		{
			if (event->is<sf::Event::Closed>())
			{
				HandleWindowClosed();
				continue;
			}

			if (const auto* keyEvent = event->getIf<sf::Event::KeyPressed>())
			{
				HandleKeyPress(*keyEvent);
				continue;
			}

			if (const auto* mouseEvent = event->getIf<sf::Event::MouseButtonPressed>())
			{
				HandleMousePress(*mouseEvent);
			}
		}
	}

	void App::HandleWindowClosed()
	{
		m_window.close();
	}

	void App::HandleKeyPress(const sf::Event::KeyPressed& keyEvent)
	{
		switch (keyEvent.code)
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
				m_simTime += sim::config::TimeStep;
			}
			break;
		case sf::Keyboard::Key::Equal:
			m_simulationSpeed = std::min(m_simulationSpeed + SpeedStep, MaxSpeed);
			break;
		case sf::Keyboard::Key::Hyphen:
			m_simulationSpeed = std::max(m_simulationSpeed - SpeedStep, MinSpeed);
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
		case sf::Keyboard::Key::F1:
			m_debugFlags.showGrid = !m_debugFlags.showGrid;
			break;
		case sf::Keyboard::Key::F2:
			m_debugFlags.showDetectionRadius = !m_debugFlags.showDetectionRadius;
			break;
		case sf::Keyboard::Key::F3:
			m_debugFlags.showFeedingRadius = !m_debugFlags.showFeedingRadius;
			break;
		case sf::Keyboard::Key::F4:
			m_debugFlags.showDangerRadius = !m_debugFlags.showDangerRadius;
			break;
		default:
			break;
		}
	}

	void App::HandleMousePress(const sf::Event::MouseButtonPressed& mouseEvent)
	{
		if (mouseEvent.button != sf::Mouse::Button::Left)
		{
			return;
		}

		const auto worldPos = m_renderer.ScreenToWorld(
			static_cast<float>(mouseEvent.position.x),
			static_cast<float>(mouseEvent.position.y));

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

} // namespace app