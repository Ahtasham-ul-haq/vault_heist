#include "vault/Game.hpp"

#include "vault/Renderer.hpp"
#include "vault/StatePanel.hpp"
#include "vault/Theme.hpp"

#include <cstdio>
#include <optional>

namespace vault {
namespace {

bool contains(sf::FloatRect r, sf::Vector2f p) noexcept {
    return p.x >= r.position.x && p.x <= r.position.x + r.size.x && p.y >= r.position.y &&
           p.y <= r.position.y + r.size.y;
}

} // namespace

Game::Game()
    : window_(sf::VideoMode({1366u, 768u}), "Vault Heist: The Escape Network", sf::Style::Default) {
    window_.setFramerateLimit(60);
    progress_ = SaveManager::load("vault_progress.sav");
    hasFont_ = font_.openFromFile("C:/Windows/Fonts/segoeui.ttf");
    if (!hasFont_) hasFont_ = font_.openFromFile("C:/Windows/Fonts/arial.ttf");
    audio_.init();
    audio_.setEnabled(progress_.sound);
}

void Game::drawText(const char* s, float x, float y, unsigned size, sf::Color color) noexcept {
    if (!hasFont_ || !s || !s[0]) return;
    sf::Text text(font_, s, size);
    text.setFillColor(color);
    text.setPosition({x, y});
    window_.draw(text);
}

void Game::drawButton(sf::FloatRect rect, const char* label, sf::Color fill, sf::Color textColor,
                      sf::Color borderColor, unsigned textSize) noexcept {
    sf::RectangleShape b(rect.size);
    b.setPosition(rect.position);
    b.setFillColor(fill);
    b.setOutlineThickness(1.5f);
    b.setOutlineColor(borderColor);
    window_.draw(b);
    if (hasFont_ && label && label[0]) {
        sf::Text t(font_, label, textSize);
        t.setFillColor(textColor);
        auto bounds = t.getLocalBounds();
        float tx = rect.position.x + (rect.size.x - bounds.size.x) * 0.5f - bounds.position.x;
        float ty = rect.position.y + (rect.size.y - bounds.size.y) * 0.5f - bounds.position.y;
        t.setPosition({tx, ty});
        window_.draw(t);
    }
}

sf::FloatRect Game::graphCanvasRect() const noexcept {
    const float w = static_cast<float>(visibleWidth_);
    const float h = static_cast<float>(visibleHeight_);
    return {{24.0f, 108.0f}, {w * 0.65f - 32.0f, h - 196.0f}};
}

sf::FloatRect Game::statePanelRect() const noexcept {
    const float w = static_cast<float>(visibleWidth_);
    const float h = static_cast<float>(visibleHeight_);
    return {{w * 0.65f + 8.0f, 108.0f}, {w * 0.35f - 32.0f, h - 196.0f}};
}

bool Game::allCampaignComplete() const noexcept {
    for (int i = 0; i < 10; ++i) {
        if (!progress_.completed[i]) return false;
    }
    return true;
}

void Game::startMission(int missionIdx) noexcept {
    selectedMission_ = (missionIdx >= 0 && missionIdx < 10) ? missionIdx : 0;
    hintMessage_[0] = '\0';
    validationMessage_[0] = '\0';
    autoRun_ = false;
    int sz = practiceMode_ ? practiceSize_ : 8;
    int ws = practiceMode_ ? practiceWeightScale_ : 1;
    int var = practiceMode_ ? practiceVariant_ : 0;
    controller_.init(selectedMission_, chosenMode_, sz, ws, var);
    screen_ = Screen::Mission;
}

void Game::submitMission() noexcept {
    if (!controller_.canFinish()) {
        std::snprintf(validationMessage_, sizeof(validationMessage_),
                      controller_.mode() == PlayMode::Automated
                          ? "Step to the end of the execution trace before finishing."
                          : "Complete the mission steps before submitting.");
        audio_.playError();
        return;
    }
    int stars = 0;
    Validation v = controller_.finishAndValidate(stars);
    std::snprintf(validationMessage_, sizeof(validationMessage_), "%s", v.message);
    lastPassed_ = v.valid;
    lastStars_ = stars;
    lastMistakes_ = controller_.score().mistakes();
    lastHints_ = controller_.score().hintsUsed();

    if (v.valid) {
        audio_.playComplete();
        if (!practiceMode_) {
            progress_.completed[selectedMission_] = true;
            if (stars > progress_.stars[selectedMission_]) progress_.stars[selectedMission_] = stars;
            if (progress_.bestMistakes[selectedMission_] < 0 ||
                lastMistakes_ < progress_.bestMistakes[selectedMission_]) {
                progress_.bestMistakes[selectedMission_] = lastMistakes_;
            }
            if (selectedMission_ < 9) progress_.unlocked[selectedMission_ + 1] = true;
            SaveManager::save("vault_progress.sav", progress_);
        }
        screen_ = Screen::Result;
    } else {
        audio_.playError();
    }
}

void Game::run() {
    sf::Clock clock;
    while (window_.isOpen()) {
        while (const std::optional event = window_.pollEvent()) {
            if (event->is<sf::Event::Closed>()) window_.close();
            if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                visibleWidth_ = static_cast<int>(resized->size.x);
                visibleHeight_ = static_cast<int>(resized->size.y);
                if (visibleWidth_ < 800) visibleWidth_ = 800;
                if (visibleHeight_ < 600) visibleHeight_ = 600;
                sf::View view(sf::FloatRect({0.0f, 0.0f},
                                            {static_cast<float>(visibleWidth_), static_cast<float>(visibleHeight_)}));
                window_.setView(view);
            }
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (key->code == sf::Keyboard::Key::Escape) {
                    if (screen_ == Screen::Title)
                        window_.close();
                    else if (screen_ == Screen::Mission)
                        screen_ = practiceMode_ ? Screen::Practice : Screen::Campaign;
                    else
                        screen_ = Screen::Menu;
                }
                if (screen_ == Screen::Mission && controller_.mode() == PlayMode::Automated) {
                    if (key->code == sf::Keyboard::Key::Space) autoRun_ = !autoRun_;
                    if (key->code == sf::Keyboard::Key::Right) {
                        autoRun_ = false;
                        controller_.stepForward();
                    }
                    if (key->code == sf::Keyboard::Key::R) {
                        autoRun_ = false;
                        controller_.restart();
                    }
                }
                if (screen_ == Screen::Practice) {
                    if ((key->code == sf::Keyboard::Key::Equal || key->code == sf::Keyboard::Key::Add) &&
                        practiceSize_ < 20)
                        ++practiceSize_;
                    if ((key->code == sf::Keyboard::Key::Hyphen || key->code == sf::Keyboard::Key::Subtract) &&
                        practiceSize_ > 4)
                        --practiceSize_;
                }
            }
            if (const auto* mouse = event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouse->button == sf::Mouse::Button::Left) {
                    handleClick({static_cast<float>(mouse->position.x), static_cast<float>(mouse->position.y)});
                }
            }
        }

        if (screen_ == Screen::Mission && controller_.mode() == PlayMode::Automated && autoRun_ &&
            clock.getElapsedTime().asSeconds() >= autoSpeedSec_) {
            if (!controller_.stepForward()) autoRun_ = false;
            clock.restart();
        }
        draw();
    }
}

void Game::handleClick(sf::Vector2f p) {
    const float w = static_cast<float>(visibleWidth_);
    const float h = static_cast<float>(visibleHeight_);

    if (screen_ == Screen::Title) {
        if (contains({{w * 0.36f, h * 0.48f}, {w * 0.28f, 54.0f}}, p)) {
            audio_.playClick();
            screen_ = progress_.tutorialSeen ? Screen::Menu : Screen::Tutorial;
        } else if (contains({{w * 0.36f, h * 0.57f}, {w * 0.28f, 46.0f}}, p)) {
            audio_.playClick();
            screen_ = Screen::Settings;
        } else if (contains({{w * 0.36f, h * 0.65f}, {w * 0.28f, 46.0f}}, p)) {
            audio_.playClick();
            progress_.darkTheme = !progress_.darkTheme;
            SaveManager::save("vault_progress.sav", progress_);
        } else if (contains({{w * 0.36f, h * 0.73f}, {w * 0.28f, 46.0f}}, p)) {
            window_.close();
        }
        return;
    }

    if (screen_ == Screen::Menu) {
        for (int i = 0; i < 5; ++i) {
            sf::FloatRect r({w * 0.28f, h * 0.24f + static_cast<float>(i) * 76.0f}, {w * 0.44f, 58.0f});
            if (contains(r, p)) {
                audio_.playClick();
                if (i == 0) {
                    practiceMode_ = false;
                    screen_ = Screen::Campaign;
                } else if (i == 1) {
                    practiceMode_ = true;
                    screen_ = Screen::Practice;
                } else if (i == 2) {
                    screen_ = Screen::Settings;
                } else if (i == 3) {
                    tutorialStep_ = 0;
                    tutorialNodeClicked_ = false;
                    tutorialEdgeClicked_ = false;
                    screen_ = Screen::Tutorial;
                } else {
                    window_.close();
                }
                return;
            }
        }
        return;
    }

    if (screen_ == Screen::Campaign || screen_ == Screen::Practice) {
        if (contains({{24.0f, 20.0f}, {100.0f, 36.0f}}, p)) {
            audio_.playClick();
            screen_ = Screen::Menu;
            return;
        }
        if (screen_ == Screen::Campaign && allCampaignComplete() &&
            contains({{w - 220.0f, 20.0f}, {196.0f, 36.0f}}, p)) {
            audio_.playClick();
            screen_ = Screen::CampaignComplete;
            return;
        }
        if (screen_ == Screen::Practice) {
            // Controls: Size -, Size +, Weight -, Weight +, Variant toggle, Mode toggle
            if (contains({{w * 0.28f, 64.0f}, {34.0f, 30.0f}}, p) && practiceSize_ > 4) {
                --practiceSize_;
                audio_.playClick();
                return;
            }
            if (contains({{w * 0.38f, 64.0f}, {34.0f, 30.0f}}, p) && practiceSize_ < 20) {
                ++practiceSize_;
                audio_.playClick();
                return;
            }
            if (contains({{w * 0.50f, 64.0f}, {34.0f, 30.0f}}, p) && practiceWeightScale_ > 1) {
                --practiceWeightScale_;
                audio_.playClick();
                return;
            }
            if (contains({{w * 0.60f, 64.0f}, {34.0f, 30.0f}}, p) && practiceWeightScale_ < 5) {
                ++practiceWeightScale_;
                audio_.playClick();
                return;
            }
            if (contains({{w * 0.68f, 64.0f}, {140.0f, 30.0f}}, p)) {
                practiceVariant_ = 1 - practiceVariant_;
                audio_.playClick();
                return;
            }
            if (contains({{w * 0.82f, 64.0f}, {140.0f, 30.0f}}, p)) {
                chosenMode_ = (chosenMode_ == PlayMode::Manual) ? PlayMode::Automated : PlayMode::Manual;
                audio_.playClick();
                return;
            }
        }
        for (int i = 0; i < 10; ++i) {
            float y = h * 0.16f + static_cast<float>(i) * (h * 0.076f);
            sf::FloatRect row({w * 0.08f, y}, {w * 0.84f, h * 0.064f});
            if (contains(row, p)) {
                if (screen_ == Screen::Practice || progress_.unlocked[i]) {
                    audio_.playClick();
                    startMission(i);
                } else {
                    audio_.playError();
                }
                return;
            }
        }
        return;
    }

    if (screen_ == Screen::Settings) {
        if (contains({{w * 0.30f, h * 0.28f}, {w * 0.40f, 54.0f}}, p)) {
            progress_.darkTheme = !progress_.darkTheme;
            SaveManager::save("vault_progress.sav", progress_);
            audio_.playClick();
        } else if (contains({{w * 0.30f, h * 0.39f}, {w * 0.40f, 54.0f}}, p)) {
            progress_.sound = !progress_.sound;
            audio_.setEnabled(progress_.sound);
            SaveManager::save("vault_progress.sav", progress_);
            audio_.playClick();
        } else if (contains({{w * 0.30f, h * 0.50f}, {w * 0.40f, 54.0f}}, p)) {
            Progress fresh{};
            fresh.unlocked[0] = true;
            fresh.darkTheme = progress_.darkTheme;
            fresh.sound = progress_.sound;
            progress_ = fresh;
            SaveManager::save("vault_progress.sav", progress_);
            audio_.playSuccess();
        } else if (contains({{w * 0.30f, h * 0.63f}, {w * 0.40f, 50.0f}}, p)) {
            audio_.playClick();
            screen_ = Screen::Menu;
        }
        return;
    }

    if (screen_ == Screen::Tutorial) {
        if (tutorialStep_ == 0) {
            // Interactive mini-graph click checks
            sf::Vector2f n0{w * 0.35f, h * 0.46f};
            sf::Vector2f n1{w * 0.65f, h * 0.46f};
            auto dist = [](sf::Vector2f a, sf::Vector2f b) {
                float dx = a.x - b.x, dy = a.y - b.y;
                return dx * dx + dy * dy;
            };
            if (dist(p, n0) <= 30.0f * 30.0f || dist(p, n1) <= 30.0f * 30.0f) {
                tutorialNodeClicked_ = true;
                audio_.playSuccess();
                return;
            }
            if (p.x > w * 0.38f && p.x < w * 0.62f && p.y > h * 0.42f && p.y < h * 0.50f) {
                tutorialEdgeClicked_ = true;
                audio_.playSuccess();
                return;
            }
        }
        if (contains({{w * 0.36f, h * 0.74f}, {w * 0.28f, 50.0f}}, p)) {
            audio_.playClick();
            if (tutorialStep_ < 3) {
                ++tutorialStep_;
            } else {
                progress_.tutorialSeen = true;
                SaveManager::save("vault_progress.sav", progress_);
                screen_ = Screen::Menu;
            }
        } else if (contains({{24.0f, 20.0f}, {100.0f, 36.0f}}, p)) {
            progress_.tutorialSeen = true;
            SaveManager::save("vault_progress.sav", progress_);
            screen_ = Screen::Menu;
        }
        return;
    }

    if (screen_ == Screen::Mission) {
        // Top bar buttons: Back, Mode Toggle, Variant Toggle
        if (contains({{24.0f, 18.0f}, {90.0f, 36.0f}}, p)) {
            audio_.playClick();
            autoRun_ = false;
            screen_ = practiceMode_ ? Screen::Practice : Screen::Campaign;
            return;
        }
        if (contains({{w - 370.0f, 18.0f}, {165.0f, 36.0f}}, p)) {
            audio_.playClick();
            autoRun_ = false;
            chosenMode_ = (controller_.mode() == PlayMode::Manual) ? PlayMode::Automated : PlayMode::Manual;
            controller_.setMode(chosenMode_);
            hintMessage_[0] = '\0';
            validationMessage_[0] = '\0';
            return;
        }
        if (contains({{w - 195.0f, 18.0f}, {170.0f, 36.0f}}, p)) {
            audio_.playClick();
            practiceVariant_ = 1 - practiceVariant_;
            startMission(selectedMission_);
            return;
        }

        // Bottom control bar
        const float by = h - 72.0f;
        if (controller_.mode() == PlayMode::Automated) {
            if (contains({{24.0f, by}, {130.0f, 46.0f}}, p)) {
                autoRun_ = !autoRun_;
                audio_.playClick();
                return;
            }
            if (contains({{166.0f, by}, {110.0f, 46.0f}}, p)) {
                autoRun_ = false;
                if (controller_.stepForward())
                    audio_.playClick();
                else
                    audio_.playError();
                return;
            }
            if (contains({{288.0f, by}, {110.0f, 46.0f}}, p)) {
                autoRun_ = false;
                controller_.restart();
                audio_.playClick();
                return;
            }
            if (contains({{410.0f, by}, {130.0f, 46.0f}}, p)) {
                speedLevel_ = (speedLevel_ + 1) % 3;
                autoSpeedSec_ = (speedLevel_ == 0) ? 1.0f : (speedLevel_ == 1 ? 0.60f : 0.25f);
                audio_.playClick();
                return;
            }
            if (contains({{w - 164.0f, by}, {140.0f, 46.0f}}, p)) {
                submitMission();
                return;
            }
        } else {
            // Manual Mode bottom bar: up to 4 mission action buttons + Restart + Hint + Finish
            float bx = 24.0f;
            for (int slot = 0; slot < 4; ++slot) {
                if (controller_.actionEnabled(slot)) {
                    if (contains({{bx, by}, {138.0f, 46.0f}}, p)) {
                        if (controller_.onAction(slot)) {
                            audio_.playSuccess();
                            if (controller_.isManualComplete()) submitMission();
                        } else {
                            audio_.playError();
                        }
                        return;
                    }
                    bx += 148.0f;
                }
            }
            if (contains({{w - 420.0f, by}, {115.0f, 46.0f}}, p)) {
                controller_.restart();
                hintMessage_[0] = '\0';
                validationMessage_[0] = '\0';
                audio_.playClick();
                return;
            }
            if (contains({{w - 295.0f, by}, {115.0f, 46.0f}}, p)) {
                std::snprintf(hintMessage_, sizeof(hintMessage_), "%s", controller_.requestHint());
                audio_.playClick();
                return;
            }
            if (contains({{w - 164.0f, by}, {140.0f, 46.0f}}, p)) {
                submitMission();
                return;
            }

            // Graph canvas interactions
            sf::FloatRect canvas = graphCanvasRect();
            if (contains(canvas, p)) {
                if (selectedMission_ == 0 && controller_.repTab() == 3) {
                    int opt = Renderer::hitTestQuizOption(canvas, p);
                    if (opt >= 0) {
                        if (controller_.onAction(10 + opt)) {
                            audio_.playSuccess();
                            if (controller_.isManualComplete()) submitMission();
                        } else {
                            audio_.playError();
                        }
                    }
                    return;
                }
                int vid = Renderer::hitTestVertex(controller_.graph(), canvas, p);
                if (vid >= 0) {
                    if (controller_.onVertexClick(vid)) {
                        audio_.playSuccess();
                        if (controller_.isManualComplete()) submitMission();
                    } else {
                        audio_.playError();
                    }
                    return;
                }
                int eid = Renderer::hitTestEdge(controller_.graph(), canvas, p);
                if (eid >= 0) {
                    if (controller_.onEdgeClick(eid)) {
                        audio_.playSuccess();
                        if (controller_.isManualComplete()) submitMission();
                    } else {
                        audio_.playError();
                    }
                    return;
                }
            }
        }
        return;
    }

    if (screen_ == Screen::Result) {
        if (contains({{w * 0.28f, h * 0.66f}, {w * 0.20f, 50.0f}}, p)) {
            audio_.playClick();
            startMission(selectedMission_);
        } else if (contains({{w * 0.52f, h * 0.66f}, {w * 0.20f, 50.0f}}, p)) {
            audio_.playClick();
            if (!practiceMode_ && allCampaignComplete())
                screen_ = Screen::CampaignComplete;
            else
                screen_ = practiceMode_ ? Screen::Practice : Screen::Campaign;
        }
        return;
    }

    if (screen_ == Screen::CampaignComplete) {
        if (contains({{w * 0.28f, h * 0.70f}, {w * 0.20f, 50.0f}}, p)) {
            audio_.playClick();
            screen_ = Screen::Campaign;
        } else if (contains({{w * 0.52f, h * 0.70f}, {w * 0.20f, 50.0f}}, p)) {
            audio_.playClick();
            screen_ = Screen::Menu;
        }
    }
}

void Game::draw() {
    const ThemeColors t = getTheme(progress_.darkTheme);
    window_.clear(t.bg);
    const float w = static_cast<float>(visibleWidth_);
    const float h = static_cast<float>(visibleHeight_);

    if (screen_ == Screen::Title) {
        drawText("VAULT HEIST", w * 0.36f, h * 0.20f, 54, t.current);
        drawText("THE ESCAPE NETWORK  /  DAA GRAPH SIMULATOR", w * 0.30f, h * 0.30f, 20, t.ink);
        drawButton({{w * 0.36f, h * 0.48f}, {w * 0.28f, 54.0f}}, "Play", t.accepted, sf::Color::White, t.accepted, 20);
        drawButton({{w * 0.36f, h * 0.57f}, {w * 0.28f, 46.0f}}, "Settings", t.panel, t.ink, t.border, 17);
        drawButton({{w * 0.36f, h * 0.65f}, {w * 0.28f, 46.0f}},
                   progress_.darkTheme ? "Theme: Dark" : "Theme: Light", t.panel, t.ink, t.border, 17);
        drawButton({{w * 0.36f, h * 0.73f}, {w * 0.28f, 46.0f}}, "Exit", t.panel, t.rejected, t.border, 17);
    } else if (screen_ == Screen::Menu) {
        drawText("VAULT HEIST: MAIN MENU", w * 0.28f, 54.0f, 32, t.current);
        const char* labels[5] = {"Campaign Mode (5 Acts / 10 Missions)", "Practice Lab (Adjustable Templates)",
                                 "Settings (Theme & Sound)", "Interactive Tutorial", "Exit"};
        for (int i = 0; i < 5; ++i) {
            drawButton({{w * 0.28f, h * 0.24f + static_cast<float>(i) * 76.0f}, {w * 0.44f, 58.0f}}, labels[i],
                       t.panel, i == 4 ? t.rejected : t.ink, t.border, 18);
        }
    } else if (screen_ == Screen::Campaign || screen_ == Screen::Practice) {
        drawButton({{24.0f, 20.0f}, {100.0f, 36.0f}}, "Menu", t.panel, t.ink, t.border, 14);
        drawText(screen_ == Screen::Campaign ? "CAMPAIGN MAP  /  FIVE ACTS" : "PRACTICE LAB  /  ALL MISSIONS",
                 144.0f, 22.0f, 26, t.ink);

        if (screen_ == Screen::Campaign && allCampaignComplete()) {
            drawButton({{w - 220.0f, 20.0f}, {196.0f, 36.0f}}, "Campaign Summary", t.accepted, sf::Color::White,
                       t.accepted, 14);
        }

        if (screen_ == Screen::Practice) {
            char szLbl[32], wtLbl[32];
            std::snprintf(szLbl, sizeof(szLbl), "Size: %d", practiceSize_);
            std::snprintf(wtLbl, sizeof(wtLbl), "Weight x%d", practiceWeightScale_);
            drawText(szLbl, w * 0.315f, 68.0f, 14, t.ink);
            drawButton({{w * 0.28f, 64.0f}, {34.0f, 30.0f}}, "-", t.panel, t.ink, t.border, 16);
            drawButton({{w * 0.38f, 64.0f}, {34.0f, 30.0f}}, "+", t.panel, t.ink, t.border, 16);
            drawText(wtLbl, w * 0.53f, 68.0f, 14, t.ink);
            drawButton({{w * 0.50f, 64.0f}, {34.0f, 30.0f}}, "-", t.panel, t.ink, t.border, 16);
            drawButton({{w * 0.60f, 64.0f}, {34.0f, 30.0f}}, "+", t.panel, t.ink, t.border, 16);
            drawButton({{w * 0.68f, 64.0f}, {140.0f, 30.0f}},
                       practiceVariant_ == 0 ? "Template: A" : "Template: B", t.panel, t.frontier, t.border, 13);
            drawButton({{w * 0.82f, 64.0f}, {140.0f, 30.0f}},
                       chosenMode_ == PlayMode::Manual ? "Mode: Manual" : "Mode: Auto", t.panel, t.current, t.border,
                       13);
        }

        for (int i = 0; i < 10; ++i) {
            float y = h * 0.16f + static_cast<float>(i) * (h * 0.076f);
            bool open = (screen_ == Screen::Practice) || progress_.unlocked[i];
            sf::RectangleShape row({w * 0.84f, h * 0.064f});
            row.setPosition({w * 0.08f, y});
            row.setFillColor(open ? t.panel : t.panelAlt);
            row.setOutlineThickness(1.0f);
            row.setOutlineColor(progress_.completed[i] ? t.accepted : t.border);
            window_.draw(row);

            const MissionInfo& info = LevelManager::info(i);
            char title[96];
            std::snprintf(title, sizeof(title), "%s  %s  (%s)", info.code, info.title, info.algorithm);
            drawText(title, w * 0.10f, y + 10.0f, 15, open ? t.ink : t.muted);

            if (screen_ == Screen::Campaign) {
                char status[48];
                if (progress_.completed[i]) {
                    std::snprintf(status, sizeof(status), "COMPLETE  [%d/3 *]", progress_.stars[i]);
                    drawText(status, w * 0.72f, y + 11.0f, 14, t.accepted);
                } else {
                    drawText(open ? "UNLOCKED  -> PLAY" : "LOCKED", w * 0.74f, y + 11.0f, 14,
                             open ? t.frontier : t.muted);
                }
            } else {
                drawText("PRACTICE ->", w * 0.78f, y + 11.0f, 14, t.frontier);
            }
        }
    } else if (screen_ == Screen::Settings) {
        drawText("SETTINGS", w * 0.42f, 64.0f, 32, t.current);
        drawButton({{w * 0.30f, h * 0.28f}, {w * 0.40f, 54.0f}},
                   progress_.darkTheme ? "Theme: Dark (Click to Switch)" : "Theme: Light (Click to Switch)",
                   t.panel, t.ink, t.border, 17);
        drawButton({{w * 0.30f, h * 0.39f}, {w * 0.40f, 54.0f}},
                   progress_.sound ? "Sound Effects: ON" : "Sound Effects: OFF", t.panel, t.ink, t.border, 17);
        drawButton({{w * 0.30f, h * 0.50f}, {w * 0.40f, 54.0f}}, "Reset Campaign Progress", t.panel, t.rejected,
                   t.border, 17);
        drawButton({{w * 0.30f, h * 0.63f}, {w * 0.40f, 50.0f}}, "Back to Menu", t.accepted, sf::Color::White,
                   t.accepted, 17);
    } else if (screen_ == Screen::Tutorial) {
        drawButton({{24.0f, 20.0f}, {100.0f, 36.0f}}, "Skip", t.panel, t.ink, t.border, 14);
        drawText("INTERACTIVE TUTORIAL", w * 0.36f, 32.0f, 28, t.current);
        const char* titles[4] = {"Step 1: Interacting with the Graph", "Step 2: Manual Mode Decisions",
                                 "Step 3: Automated Execution Mode", "Step 4: Hints, Heat & Validation"};
        const char* bodies[4] = {
            "Click the Vault or Airfield circle below, and click the road between them to test selection.",
            "In Manual Mode, YOU make the algorithm choices: select vertices, relax edges, or accept/reject.",
            "In Automated Mode, use Run/Pause (Space), Step (Right), Restart (R), and Speed controls.",
            "Use Hints (3 levels) if stuck. Finishing runs an independent Validator to award 0-3 stars."};
        drawText(titles[tutorialStep_], w * 0.20f, h * 0.20f, 22, t.frontier);
        drawText(bodies[tutorialStep_], w * 0.14f, h * 0.27f, 16, t.ink);

        if (tutorialStep_ == 0) {
            sf::Vector2f a{w * 0.35f, h * 0.46f}, b{w * 0.65f, h * 0.46f};
            sf::RectangleShape road({b.x - a.x, 5.0f});
            road.setPosition({a.x, a.y - 2.5f});
            road.setFillColor(tutorialEdgeClicked_ ? t.accepted : t.edgeIdle);
            window_.draw(road);

            sf::CircleShape c0(26.0f), c1(26.0f);
            c0.setOrigin({26.0f, 26.0f});
            c1.setOrigin({26.0f, 26.0f});
            c0.setPosition(a);
            c1.setPosition(b);
            c0.setFillColor(tutorialNodeClicked_ ? t.accepted : t.current);
            c1.setFillColor(tutorialNodeClicked_ ? t.accepted : t.frontier);
            window_.draw(c0);
            window_.draw(c1);
            drawText("Vault", a.x - 18.0f, a.y + 32.0f, 14, t.ink);
            drawText("Airfield", b.x - 22.0f, b.y + 32.0f, 14, t.ink);
        }

        drawButton({{w * 0.36f, h * 0.74f}, {w * 0.28f, 50.0f}},
                   tutorialStep_ < 3 ? "Next Step" : "Enter Main Menu", t.accepted, sf::Color::White, t.accepted, 18);
    } else if (screen_ == Screen::Mission) {
        const MissionInfo& info = LevelManager::info(selectedMission_);
        drawButton({{24.0f, 18.0f}, {90.0f, 36.0f}}, "Back", t.panel, t.ink, t.border, 14);
        char hdr[128];
        std::snprintf(hdr, sizeof(hdr), "Mission %s: %s", info.code, info.title);
        drawText(hdr, 128.0f, 16.0f, 24, t.ink);
        drawText(info.act, 128.0f, 48.0f, 13, t.muted);
        drawText(info.algorithm, 128.0f, 68.0f, 14, t.frontier);

        drawButton({{w - 370.0f, 18.0f}, {165.0f, 36.0f}},
                   controller_.mode() == PlayMode::Manual ? "Mode: MANUAL" : "Mode: AUTOMATED", t.panel, t.current,
                   t.border, 13);
        drawButton({{w - 195.0f, 18.0f}, {170.0f, 36.0f}},
                   practiceVariant_ == 0 ? info.variantLabelA : info.variantLabelB, t.panel, t.frontier, t.border, 12);

        sf::FloatRect canvas = graphCanvasRect();
        if (selectedMission_ == 0 && controller_.mode() == PlayMode::Manual) {
            sf::FloatRect topGraph(canvas.position, {canvas.size.x, canvas.size.y * 0.48f});
            Renderer::drawGraph(window_, hasFont_ ? &font_ : nullptr, controller_, topGraph, t);
            Renderer::drawWorkshopOverlay(window_, hasFont_ ? &font_ : nullptr, controller_, canvas, t);
        } else {
            Renderer::drawGraph(window_, hasFont_ ? &font_ : nullptr, controller_, canvas, t);
        }
        StatePanel::draw(window_, hasFont_ ? &font_ : nullptr, controller_, statePanelRect(), t, hintMessage_,
                         validationMessage_, autoRun_);

        // Bottom control bar
        const float by = h - 72.0f;
        if (controller_.mode() == PlayMode::Automated) {
            drawButton({{24.0f, by}, {130.0f, 46.0f}}, autoRun_ ? "Pause" : "Run", t.frontier, sf::Color::White,
                       t.frontier, 15);
            drawButton({{166.0f, by}, {110.0f, 46.0f}}, "Step", t.panel, t.ink, t.border, 15);
            drawButton({{288.0f, by}, {110.0f, 46.0f}}, "Restart", t.panel, t.ink, t.border, 15);
            const char* spd[3] = {"Speed: 0.5x", "Speed: 1x", "Speed: 2x"};
            drawButton({{410.0f, by}, {130.0f, 46.0f}}, spd[speedLevel_], t.panel, t.ink, t.border, 14);
        } else {
            float bx = 24.0f;
            for (int slot = 0; slot < 4; ++slot) {
                if (controller_.actionEnabled(slot)) {
                    drawButton({{bx, by}, {138.0f, 46.0f}}, controller_.actionLabel(slot), t.frontier,
                               sf::Color::White, t.frontier, 14);
                    bx += 148.0f;
                }
            }
            drawButton({{w - 420.0f, by}, {115.0f, 46.0f}}, "Restart", t.panel, t.ink, t.border, 15);
            drawButton({{w - 295.0f, by}, {115.0f, 46.0f}}, "Hint", t.current, sf::Color::White, t.current, 15);
        }
        drawButton({{w - 164.0f, by}, {140.0f, 46.0f}}, "Finish",
                   controller_.canFinish() ? t.accepted : t.panelAlt,
                   controller_.canFinish() ? sf::Color::White : t.muted, t.border, 16);
    } else if (screen_ == Screen::Result) {
        drawText(lastPassed_ ? "MISSION COMPLETE" : "VALIDATION FAILED", w * 0.34f, h * 0.20f, 36,
                 lastPassed_ ? t.accepted : t.rejected);
        char stats[96];
        std::snprintf(stats, sizeof(stats), "Stars Earned: %d / 3    |    Mistakes: %d    |    Hints: %d", lastStars_,
                      lastMistakes_, lastHints_);
        drawText(stats, w * 0.26f, h * 0.35f, 20, t.ink);
        drawText(validationMessage_, w * 0.16f, h * 0.46f, 16, t.frontier);
        drawButton({{w * 0.28f, h * 0.66f}, {w * 0.20f, 50.0f}}, "Replay", t.panel, t.ink, t.border, 17);
        drawButton({{w * 0.52f, h * 0.66f}, {w * 0.20f, 50.0f}}, "Continue", t.accepted, sf::Color::White, t.accepted,
                   17);
    } else if (screen_ == Screen::CampaignComplete) {
        int totalStars = 0, totalMistakes = 0;
        for (int i = 0; i < 10; ++i) {
            totalStars += progress_.stars[i];
            if (progress_.bestMistakes[i] > 0) totalMistakes += progress_.bestMistakes[i];
        }
        drawText("ESCAPE NETWORK MASTERED!", w * 0.27f, h * 0.18f, 38, t.accepted);
        drawText("All 5 Acts & 10 Graph Algorithm Missions Completed", w * 0.27f, h * 0.28f, 20, t.ink);
        char s1[96], s2[96];
        std::snprintf(s1, sizeof(s1), "Total Campaign Stars: %d / 30", totalStars);
        std::snprintf(s2, sizeof(s2), "Missions Completed: 10 / 10   |   Best-Run Mistakes: %d", totalMistakes);
        drawText(s1, w * 0.35f, h * 0.40f, 22, t.current);
        drawText(s2, w * 0.28f, h * 0.48f, 18, t.frontier);
        drawButton({{w * 0.28f, h * 0.70f}, {w * 0.20f, 50.0f}}, "Revisit Missions", t.panel, t.ink, t.border, 17);
        drawButton({{w * 0.52f, h * 0.70f}, {w * 0.20f, 50.0f}}, "Main Menu", t.accepted, sf::Color::White,
                   t.accepted, 17);
    }

    window_.display();
}

} // namespace vault
