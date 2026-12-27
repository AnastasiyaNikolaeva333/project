#include "Renderer.h"
#include "../ecs/Ecs.h"
#include <iostream>
#include <iomanip>
#include <algorithm>

namespace app
{

	Renderer::Renderer(sf::RenderWindow& window, const sim::World& world)
		: m_window(window)
		, m_world(world)
		, m_triangle(3)
		, m_square({ 1.0f, 1.0f })
		, m_circle(0.5f)
		, m_tail({ 1.0f, TailHeight })
		, m_barBg({ 1.0f, EnergyBarHeight })
		, m_barFill({ 1.0f, EnergyBarHeight })
	{
		const auto size = window.getSize();
		m_scaleX = static_cast<float>(size.x) / sim::config::WorldWidth;
		m_scaleY = static_cast<float>(size.y) / sim::config::WorldHeight;

		m_barBg.setFillColor(sf::Color(50, 50, 50));
		m_barFill.setFillColor(sf::Color::White);
		m_debugCircle.setFillColor(sf::Color::Transparent);
		m_debugCircle.setOutlineThickness(1.5f);
	}

	sf::Vector2f Renderer::WorldToScreen(float worldX, float worldY) const
	{
		return sf::Vector2f(worldX * m_scaleX, worldY * m_scaleY);
	}

	sf::Vector2f Renderer::ScreenToWorld(float screenX, float screenY) const
	{
		return sf::Vector2f(screenX / m_scaleX, screenY / m_scaleY);
	}

	void Renderer::RenderDebugGrid(float windowW, float windowH)
	{
		const float cellW = m_world.SpatialGrid().CellSize() * m_scaleX;
		const float cellH = m_world.SpatialGrid().CellSize() * m_scaleY;
		const sf::Color lineColor(75, 75, 75);

		for (float x = 0.0f; x <= windowW + 0.5f; x += cellW)
		{
			sf::Vertex line[2] = {
				sf::Vertex{ sf::Vector2f(x, 0.0f), lineColor },
				sf::Vertex{ sf::Vector2f(x, windowH), lineColor }
			};
			m_window.draw(line, 2, sf::PrimitiveType::Lines);
		}

		for (float y = 0.0f; y <= windowH + 0.5f; y += cellH)
		{
			sf::Vertex line[2] = {
				sf::Vertex{ sf::Vector2f(0.0f, y), lineColor },
				sf::Vertex{ sf::Vector2f(windowW, y), lineColor }
			};
			m_window.draw(line, 2, sf::PrimitiveType::Lines);
		}
	}

	// Отрисовывает отладочные окружности радиусов поверх объектов
	void Renderer::RenderEntityDebugRadii(
		const ecs::Registry& registry,
		ecs::Entity entity,
		const sf::Vector2f& screenPos,
		const DebugOverlayFlags& debugFlags)
	{
		const float avgScale = (m_scaleX + m_scaleY) * 0.5f;

		if (debugFlags.showDetectionRadius)
		{
			if (const auto* diet = registry.FindComponent<sim::Diet>(entity); diet && diet->detectionRadius > 0.0f)
			{
				const float r = diet->detectionRadius * avgScale;
				m_debugCircle.setRadius(r);
				m_debugCircle.setPosition(sf::Vector2f(screenPos.x - r, screenPos.y - r));
				m_debugCircle.setOutlineColor(sf::Color(255, 220, 60, 210));
				m_window.draw(m_debugCircle);
			}
		}

		if (debugFlags.showFeedingRadius)
		{
			if (const auto* diet = registry.FindComponent<sim::Diet>(entity); diet && diet->feedingRadius > 0.0f)
			{
				const float r = diet->feedingRadius * avgScale;
				m_debugCircle.setRadius(r);
				m_debugCircle.setPosition(sf::Vector2f(screenPos.x - r, screenPos.y - r));
				m_debugCircle.setOutlineColor(sf::Color(0, 220, 255, 230));
				m_window.draw(m_debugCircle);
			}
		}

		if (debugFlags.showDangerRadius)
		{
			if (const auto* flee = registry.FindComponent<sim::Flee>(entity); flee && flee->dangerRadius > 0.0f)
			{
				const float r = flee->dangerRadius * avgScale;
				m_debugCircle.setRadius(r);
				m_debugCircle.setPosition(sf::Vector2f(screenPos.x - r, screenPos.y - r));
				m_debugCircle.setOutlineColor(sf::Color(255, 90, 180, 220));
				m_window.draw(m_debugCircle);
			}
		}
	}

	void Renderer::Render(const ecs::Registry& registry, float simTime, const DebugOverlayFlags& debugFlags)
	{
		m_window.clear(sf::Color(30, 30, 30));

		const auto windowSize = m_window.getSize();
		const float windowW = static_cast<float>(windowSize.x);
		const float windowH = static_cast<float>(windowSize.y);

		if (debugFlags.showGrid)
		{
			RenderDebugGrid(windowW, windowH);
		}

		registry.Each<sim::Position, sim::Renderable>(
			[this, &registry, windowW, windowH, &debugFlags](ecs::Entity entity, const sim::Position& pos, const sim::Renderable& render) {
				RenderEntity(registry, entity, pos, render, windowW, windowH, debugFlags);
			});

		PrintStats(registry, simTime);
		m_window.display();
	}

	void Renderer::RenderEntity(
		const ecs::Registry& registry,
		ecs::Entity entity,
		const sim::Position& pos,
		const sim::Renderable& render,
		float windowW,
		float windowH,
		const DebugOverlayFlags& debugFlags)
	{
		const auto screenPos = WorldToScreen(pos.x, pos.y);
		const float size = render.sizePx;
		const float halfSize = size * 0.5f;

		if (!IsEntityVisible(screenPos, halfSize, windowW, windowH))
		{
			return;
		}

		const sf::Color color = GetColor(render.color);

		DrawShape(screenPos, size, render, color);

		if (render.hasMovementIndicator)
		{
			DrawMovementIndicator(screenPos, size, color);
		}

		DrawEnergyBar(registry, entity, screenPos, size);

		// Рисуем отладочные радиусы поверх фигуры, хвостика и полоски энергии
		RenderEntityDebugRadii(registry, entity, screenPos, debugFlags);
	}

	bool Renderer::IsEntityVisible(
		const sf::Vector2f& screenPos,
		float halfSize,
		float windowW,
		float windowH) const
	{
		return !(screenPos.x - halfSize < 0.0f || screenPos.x + halfSize > windowW ||
			screenPos.y - halfSize < 0.0f || screenPos.y + halfSize > windowH);
	}

	// Возвращает цвет SFML для обозначения способностей и ядовитости
	sf::Color Renderer::GetColor(sim::ColorType colorType) const
	{
		switch (colorType)
		{
		case sim::ColorType::Green:   return sf::Color::Green;
		case sim::ColorType::Yellow:  return sf::Color::Yellow;
		case sim::ColorType::Red:     return sf::Color::Red;
		case sim::ColorType::Blue:    return sf::Color::Blue;
		case sim::ColorType::Magenta: return sf::Color::Magenta;
		case sim::ColorType::Gray:    return sf::Color(128, 128, 128);
		default:                      return sf::Color::White;
		}
	}

	void Renderer::DrawShape(
		const sf::Vector2f& screenPos,
		float size,
		const sim::Renderable& render,
		sf::Color color)
	{
		const float halfSize = size * 0.5f;

		if (render.shape == sim::ShapeType::Triangle)
		{
			m_triangle.setPoint(0, sf::Vector2f(0.0f, -size));
			m_triangle.setPoint(1, sf::Vector2f(-size * TrianglePointFactor, size * TrianglePointFactor));
			m_triangle.setPoint(2, sf::Vector2f(size * TrianglePointFactor, size * TrianglePointFactor));
			m_triangle.setPosition(screenPos);
			m_triangle.setFillColor(color);
			m_window.draw(m_triangle);
		}
		else if (render.shape == sim::ShapeType::Square)
		{
			m_square.setSize(sf::Vector2f(size, size));
			m_square.setPosition(sf::Vector2f(screenPos.x - halfSize, screenPos.y - halfSize));
			m_square.setFillColor(color);
			m_window.draw(m_square);
		}
		else
		{
			m_circle.setRadius(halfSize);
			m_circle.setPosition(sf::Vector2f(screenPos.x - halfSize, screenPos.y - halfSize));
			m_circle.setFillColor(color);
			m_window.draw(m_circle);
		}
	}

	void Renderer::DrawMovementIndicator(
		const sf::Vector2f& screenPos,
		float size,
		sf::Color color)
	{
		const float halfSize = size * 0.5f;

		m_tail.setSize(sf::Vector2f(size * TailWidthFactor, TailHeight));
		m_tail.setPosition(sf::Vector2f(screenPos.x + halfSize, screenPos.y - TailHeight * 0.5f));
		m_tail.setFillColor(color);
		m_window.draw(m_tail);
	}

	void Renderer::DrawEnergyBar(
		const ecs::Registry& registry,
		ecs::Entity entity,
		const sf::Vector2f& screenPos,
		float size)
	{
		const auto* energy = registry.FindComponent<sim::Energy>(entity);
		if (!energy || energy->max <= 0.0f)
		{
			return;
		}

		const float halfSize = size * 0.5f;
		const float fillRatio = std::clamp(energy->current / energy->max, 0.0f, 1.0f);
		const float barY = screenPos.y - halfSize - EnergyBarOffsetY;
		const float barX = screenPos.x - halfSize;

		m_barBg.setSize(sf::Vector2f(size, EnergyBarHeight));
		m_barBg.setPosition(sf::Vector2f(barX, barY));
		m_window.draw(m_barBg);

		m_barFill.setSize(sf::Vector2f(size * fillRatio, EnergyBarHeight));
		m_barFill.setPosition(sf::Vector2f(barX, barY));
		m_window.draw(m_barFill);
	}

	void Renderer::PrintStats(const ecs::Registry& registry, float simTime)
	{
		static int lastPrintedSecond = -1;
		const int currentSecond = static_cast<int>(simTime);
		if (currentSecond <= lastPrintedSecond)
		{
			return;
		}

		lastPrintedSecond = currentSecond;

		int total = 0, photosyn = 0, herbivores = 0, carnivores = 0, movable = 0;

		registry.Each<sim::Position>([&total](ecs::Entity, const sim::Position&) { total++; });
		registry.Each<sim::Photosynthesis>([&photosyn](ecs::Entity, const sim::Photosynthesis&) { photosyn++; });
		registry.Each<sim::Diet>([&herbivores, &carnivores](ecs::Entity, const sim::Diet& diet) {
			if (diet.type == sim::DietType::Herbivore) herbivores++;
			if (diet.type == sim::DietType::Carnivore) carnivores++;
			});
		registry.Each<sim::Movement>([&movable](ecs::Entity, const sim::Movement&) { movable++; });

		std::cout << std::fixed << std::setprecision(1);
		std::cout << "[Stats] Time: " << simTime << "s"
			<< " | Total: " << total
			<< " | Photosyn: " << photosyn
			<< " | Herbivores: " << herbivores
			<< " | Carnivores: " << carnivores
			<< " | Movable: " << movable
			<< "\n";
	}

} // namespace app