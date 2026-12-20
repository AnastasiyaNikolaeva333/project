// app/app.h
#pragma once

#include "../simulation/world.h"
#include "renderer.h"

#include <SFML/Graphics.hpp>

namespace app
{

	class App
	{
	public:
		App();
		void run();

	private:
		void handleInput();
		void update();
		void resetWorld();

		sf::RenderWindow m_window;
		sim::World m_world;
		Renderer m_renderer;

		bool m_is_paused = false;
		float m_simulation_speed = 1.0f;
		float m_time_accumulator = 0.0f;
		float m_sim_time = 0.0f;
		int m_selected_template = 1; // 1 = Plant, 2 = Herbivore, 3 = Predator

		sf::Clock m_clock;
	};

} // namespace app
