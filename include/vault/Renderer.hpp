#pragma once

#include <SFML/Graphics.hpp>
#include "vault/MissionController.hpp"
#include "vault/Theme.hpp"

namespace vault {

class Renderer {
public:
    static sf::Vector2f vertexScreenPos(const Graph& g, int vertexId, const sf::FloatRect& canvas) noexcept;
    static int hitTestVertex(const Graph& g, const sf::FloatRect& canvas, sf::Vector2f point) noexcept;
    static int hitTestEdge(const Graph& g, const sf::FloatRect& canvas, sf::Vector2f point) noexcept;
    static int hitTestQuizOption(const sf::FloatRect& canvas, sf::Vector2f point) noexcept;

    static void drawGraph(sf::RenderWindow& window, const sf::Font* font, const MissionController& ctrl,
                          const sf::FloatRect& canvas, const ThemeColors& theme) noexcept;

    static void drawWorkshopOverlay(sf::RenderWindow& window, const sf::Font* font, const MissionController& ctrl,
                                    const sf::FloatRect& canvas, const ThemeColors& theme) noexcept;
};

} // namespace vault
