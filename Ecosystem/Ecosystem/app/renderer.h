#pragma once

#include "../simulation/components.h"
#include "../simulation/config.h"
#include "../simulation/world.h"

#include <SFML/Graphics.hpp>

namespace app
{

// Renderer отвечает за преобразование мировых координат (метры) в экранные (пиксели)
// и отрисовку всех организмов.
class Renderer
{
public:
	Renderer(sf::RenderWindow& window, const sim::World& world);

	// ќтрисовывает всех организмов и полоски энергии.
	void render();

	// ѕреобразует мировые координаты (метры) в экранные (пиксели).
	sf::Vector2f worldToScreen(float world_x, float world_y) const;

	// ѕреобразует экранные координаты (пиксели) в мировые (метры).
	sf::Vector2f screenToWorld(float screen_x, float screen_y) const;

private:
	sf::RenderWindow& m_window;
	const sim::World& m_world;

	float m_scale_x;
	float m_scale_y;
};

} // namespace app