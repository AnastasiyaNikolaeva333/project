#pragma once

#include "../simulation/Components.h"
#include "../simulation/Config.h"
#include "../simulation/World.h"
#include "../ecs/Ecs.h"
#include <SFML/Graphics.hpp>

namespace app
{

	struct DebugOverlayFlags
	{
		bool showGrid = false;
		bool showDetectionRadius = false;
		bool showFeedingRadius = false;
		bool showDangerRadius = false;
	};

	class Renderer
	{
	public:
		Renderer(sf::RenderWindow& window, const sim::World& world);

		void Render(const ecs::Registry& registry, float simTime, const DebugOverlayFlags& debugFlags = {});

		sf::Vector2f WorldToScreen(float worldX, float worldY) const;
		sf::Vector2f ScreenToWorld(float screenX, float screenY) const;

	private:
		static constexpr float EnergyBarHeight = 3.0f;
		static constexpr float EnergyBarOffsetY = 5.0f;
		static constexpr float TailHeight = 2.0f;
		static constexpr float TailWidthFactor = 0.8f;
		static constexpr float TrianglePointFactor = 0.7f;

		void RenderDebugGrid(float windowW, float windowH);
		void RenderEntityDebugRadii(const ecs::Registry& registry, ecs::Entity entity, const sf::Vector2f& screenPos, const DebugOverlayFlags& debugFlags);

		void RenderEntity(
			const ecs::Registry& registry,
			ecs::Entity entity,
			const sim::Position& pos,
			const sim::Renderable& render,
			float windowW,
			float windowH,
			const DebugOverlayFlags& debugFlags);

		bool IsEntityVisible(
			const sf::Vector2f& screenPos,
			float halfSize,
			float windowW,
			float windowH) const;

		sf::Color GetColor(sim::ColorType colorType) const;

		void DrawShape(const sf::Vector2f& screenPos, float size, const sim::Renderable& render, sf::Color color);

		void DrawMovementIndicator(const sf::Vector2f& screenPos, float size, sf::Color color);

		void DrawEnergyBar(
			const ecs::Registry& registry,
			ecs::Entity entity,
			const sf::Vector2f& screenPos,
			float size);

		void PrintStats(const ecs::Registry& registry, float simTime);

		sf::RenderWindow& m_window;
		const sim::World& m_world;
		float m_scaleX;
		float m_scaleY;

		sf::ConvexShape m_triangle;
		sf::RectangleShape m_square;
		sf::CircleShape m_circle;
		sf::CircleShape m_debugCircle;
		sf::RectangleShape m_tail;
		sf::RectangleShape m_barBg;
		sf::RectangleShape m_barFill;
	};

} // namespace app