#pragma once

#include <SFML/Audio/Sound.hpp>
#include <SFML/Audio/SoundBuffer.hpp>
#include <optional>

namespace vault {

class AudioManager {
public:
    void init() noexcept;
    void setEnabled(bool enabled) noexcept { enabled_ = enabled; }
    bool isEnabled() const noexcept { return enabled_; }

    void playClick() noexcept;
    void playSuccess() noexcept;
    void playError() noexcept;
    void playComplete() noexcept;

private:
    bool enabled_ = true;
    bool initialized_ = false;
    sf::SoundBuffer clickBuf_{};
    sf::SoundBuffer successBuf_{};
    sf::SoundBuffer errorBuf_{};
    sf::SoundBuffer completeBuf_{};
    std::optional<sf::Sound> player_{};

    void synthesizeTone(sf::SoundBuffer& buf, float freqHz, float freqEndHz, float durationSec, float volume) noexcept;
};

} // namespace vault
