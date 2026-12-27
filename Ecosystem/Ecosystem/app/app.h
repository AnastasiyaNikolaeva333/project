#pragma once

#include "Renderer.h"
#include "../simulation/World.h"
#include <SFML/Graphics.hpp>

namespace app
{

	class App
	{
	public:
		App();
		void Run();

	private:
		void HandleInput();
		void HandleKeyPress(const sf::Event::KeyPressed& keyEvent);
		void HandleMousePress(const sf::Event::MouseButtonPressed& mouseEvent);
		void HandleWindowClosed();

		void UpdateSimulation(float frameTime);
		void RenderFrame();

		void ResetWorld();

		static constexpr unsigned int WindowWidth = 1000;
		static constexpr unsigned int WindowHeight = 800;
		static constexpr unsigned int FrameRateLimit = 60;
		static constexpr float SpeedStep = 0.5f;
		static constexpr float MinSpeed = 0.5f;
		static constexpr float MaxSpeed = 5.0f;
		static constexpr float MaxAccumulatorSteps = 5.0f;

		sf::RenderWindow m_window;
		sim::World m_world;
		Renderer m_renderer;
		DebugOverlayFlags m_debugFlags;

		bool m_isPaused = false;
		float m_simulationSpeed = 1.0f;
		float m_timeAccumulator = 0.0f;
		float m_simTime = 0.0f;
		int m_selectedTemplate = 1;

		sf::Clock m_clock;
	};

} // namespace app