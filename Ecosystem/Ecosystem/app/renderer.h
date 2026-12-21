#pragma once

#include "../ecs/Ecs.h"
#include "../simulation/Components.h"
#include "../simulation/Config.h"
#include "../simulation/World.h"
#include <SFML/Graphics.hpp>

namespace app
{

	class Renderer
	{
	public:
		Renderer(sf::RenderWindow& window, const sim::World& world);

		void Render(const ecs::Registry& registry, float simTime);
		sf::Vector2f WorldToScreen(float worldX, float worldY) const;
		//sf::Vector2f ScreenToWorld(float screenX, float screenY) const;

	private:
		const float m_energyBarHeight = 3.0f;
		const float m_energyBarOffsetY = 5.0f;
		const float m_tailHeight = 2.0f;
		const float m_tailWidthFactor = 0.8f;

		sf::RenderWindow& m_window;
		const sim::World& m_world;
		float m_scaleX;
		float m_scaleY;

		sf::ConvexShape m_triangle;
		sf::RectangleShape m_square;
		sf::CircleShape m_circle;
		sf::RectangleShape m_tail;
		sf::RectangleShape m_barBg;
		sf::RectangleShape m_barFill;
	};

} // namespace app
