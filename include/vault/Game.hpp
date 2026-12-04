#pragma once

#include <SFML/Graphics.hpp>
#include "vault/AudioManager.hpp"
#include "vault/MissionController.hpp"
#include "vault/SaveManager.hpp"

namespace vault {

class Game {
public:
    Game();
    void run();

private:
    enum class Screen {
        Title,
        Menu,
        Campaign,
        Practice,
        Mission,
        Settings,
        Tutorial,
        Result,
        CampaignComplete
    };

    sf::RenderWindow window_;
    sf::Font font_;
    bool hasFont_ = false;
    AudioManager audio_{};

    Screen screen_ = Screen::Title;
    Progress progress_{};
    MissionController controller_{};

    int selectedMission_ = 0;
    int visibleWidth_ = 1366;
    int visibleHeight_ = 768;

    bool practiceMode_ = false;
    int practiceSize_ = 8;
    int practiceWeightScale_ = 1;
    int practiceVariant_ = 0;
    PlayMode chosenMode_ = PlayMode::Manual;

    bool autoRun_ = false;
    float autoSpeedSec_ = 0.60f;
    int speedLevel_ = 1; // 0=Slow(1.0s), 1=Normal(0.6s), 2=Fast(0.25s)

    char hintMessage_[160]{};
    char validationMessage_[160]{};
    int lastStars_ = 0;
    int lastMistakes_ = 0;
    int lastHints_ = 0;
    bool lastPassed_ = false;

    // Interactive tutorial state
    int tutorialStep_ = 0;
    bool tutorialNodeClicked_ = false;
    bool tutorialEdgeClicked_ = false;

    void handleClick(sf::Vector2f point);
    void draw();
    void drawButton(sf::FloatRect rect, const char* label, sf::Color fill, sf::Color textColor,
                    sf::Color borderColor, unsigned textSize = 16) noexcept;
    void drawText(const char* text, float x, float y, unsigned size, sf::Color color) noexcept;

    void startMission(int missionIdx) noexcept;
    void submitMission() noexcept;
    bool allCampaignComplete() const noexcept;
    sf::FloatRect graphCanvasRect() const noexcept;
    sf::FloatRect statePanelRect() const noexcept;
};

} // namespace vault
