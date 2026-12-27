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

		sf::RenderWindow m_window;
		sim::World m_world;
		Renderer m_renderer;

		bool m_is_paused = false;
		float m_simulation_speed = 1.0f;
		float m_sim_time = 0.0f;
		int m_selected_template = 1;
	};

} // namespace app