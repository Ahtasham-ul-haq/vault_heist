#pragma once

#include <SFML/Graphics.hpp>
#include "vault/MissionController.hpp"
#include "vault/Theme.hpp"

namespace vault {

class StatePanel {
public:
    static void draw(sf::RenderWindow& window, const sf::Font* font, const MissionController& ctrl,
                     const sf::FloatRect& panelRect, const ThemeColors& theme, const char* hintText,
                     const char* validationText, bool autoRunning) noexcept;
};

} // namespace vault
