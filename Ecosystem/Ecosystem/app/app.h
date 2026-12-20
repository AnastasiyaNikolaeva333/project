#pragma once

#include "renderer.h"
#include "../simulation/world.h"

#include <SFML/Graphics.hpp>

namespace app
{

// App управляет главным циклом приложения: обработка ввода, обновление симуляции, рендеринг.
class App
{
public:
	App();

	// Запускает главный цикл приложения.
	void run();

private:
	void handleInput();
	void update();

	sf::RenderWindow m_window;
	sim::World m_world;
	Renderer m_renderer;

	bool m_is_paused = false;
	float m_simulation_speed = 1.0f; // 1.0 = нормальная скорость
	float m_time_accumulator = 0.0f; // Для фиксированного шага dt

	sf::Clock m_clock;
};

} // namespace app