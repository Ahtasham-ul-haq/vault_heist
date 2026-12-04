#pragma once

#include <SFML/Graphics/Color.hpp>

namespace vault {

struct ThemeColors {
    sf::Color bg;
    sf::Color panel;
    sf::Color panelAlt;
    sf::Color border;
    sf::Color ink;
    sf::Color muted;
    sf::Color unvisited; // Neutral grey
    sf::Color current;   // Gold
    sf::Color frontier;  // Blue
    sf::Color visited;   // Muted teal/blue
    sf::Color accepted;  // Green
    sf::Color rejected;  // Red
    sf::Color edgeIdle;
};

inline ThemeColors getTheme(bool dark) noexcept {
    if (dark) {
        return {
            sf::Color(18, 24, 36),    // bg
            sf::Color(28, 37, 54),    // panel
            sf::Color(36, 48, 68),    // panelAlt
            sf::Color(58, 74, 100),   // border
            sf::Color(232, 238, 246), // ink
            sf::Color(145, 160, 182), // muted
            sf::Color(92, 104, 122),  // unvisited (neutral grey)
            sf::Color(235, 178, 56),  // current (gold)
            sf::Color(70, 145, 224),  // frontier (blue)
            sf::Color(52, 134, 148),  // visited (muted teal)
            sf::Color(46, 178, 124),  // accepted (green)
            sf::Color(220, 84, 78),   // rejected (red)
            sf::Color(98, 114, 138)   // edgeIdle
        };
    }
    return {
        sf::Color(242, 246, 250), // bg
        sf::Color(255, 255, 255), // panel
        sf::Color(233, 239, 246), // panelAlt
        sf::Color(206, 216, 228), // border
        sf::Color(24, 33, 48),    // ink
        sf::Color(108, 122, 142), // muted
        sf::Color(142, 152, 166), // unvisited (neutral grey)
        sf::Color(224, 162, 42),  // current (gold)
        sf::Color(52, 118, 198),  // frontier (blue)
        sf::Color(54, 136, 146),  // visited (muted teal)
        sf::Color(28, 148, 104),  // accepted (green)
        sf::Color(204, 68, 62),   // rejected (red)
        sf::Color(168, 182, 198)  // edgeIdle
    };
}

} // namespace vault
