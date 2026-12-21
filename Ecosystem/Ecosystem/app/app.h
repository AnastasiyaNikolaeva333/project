#pragma once

#include "../simulation/World.h"
#include "Renderer.h"

#include <SFML/Graphics.hpp>

namespace app
{

	class App
	{
	public:
		App();
		void Run();

	private:
		const unsigned int m_windowWidth = 1000;
		const unsigned int m_windowHeight = 800;
		const unsigned int m_frameRateLimit = 60;
		const float m_speedStep = 0.5f;
		const float m_minSpeed = 0.5f;
		const float m_maxSpeed = 5.0f;
		const float m_maxAccumulatorSteps = 5.0f;

		sf::RenderWindow m_window;
		sim::World m_world;
		Renderer m_renderer;

		bool m_isPaused = false;
		float m_simulationSpeed = 1.0f;
		float m_timeAccumulator = 0.0f;
		float m_sumTime = 0.0f;
		int m_selectedTemplate = 1;

		sf::Clock m_clock;

		void HandleInput();
		void Update();
		void ResetWorld();
	};

} // namespace app
