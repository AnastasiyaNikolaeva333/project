#pragma once

#include "../simulation/Components.h"
#include "../simulation/Config.h"
#include "../simulation/World.h"
#include "../ecs/Ecs.h"

#include <SFML/Graphics.hpp>

namespace app
{

    class Renderer
    {
    public:
        Renderer(sf::RenderWindow& window, const sim::World& world);

        void Render(const ecs::Registry& registry, float sim_time);

        sf::Vector2f WorldToScreen(float world_x, float world_y) const;
        sf::Vector2f ScreenToWorld(float screen_x, float screen_y) const;

    private:
        sf::RenderWindow& m_window;
        const sim::World& m_world;
        float m_scale_x;
        float m_scale_y;
    };

} // namespace app