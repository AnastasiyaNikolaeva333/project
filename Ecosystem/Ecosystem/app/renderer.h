#pragma once

#include "../simulation/components.h"
#include "../simulation/config.h"
#include "../simulation/world.h"
#include "../ecs/ecs.h"
#include <SFML/Graphics.hpp>

namespace app
{

	class Renderer
	{
	public:
		Renderer(sf::RenderWindow& window, const sim::World& world);

		void render(const ecs::Registry& registry, float sim_time);

		sf::Vector2f worldToScreen(float world_x, float world_y) const;
		sf::Vector2f screenToWorld(float screen_x, float screen_y) const;

	private:
		sf::RenderWindow& m_window;
		const sim::World& m_world;
		float m_scale_x;
		float m_scale_y;
		sf::Font m_font; // Храним шрифт здесь, чтобы он не удалялся
	};

} // namespace app