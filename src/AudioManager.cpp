#include "vault/AudioManager.hpp"

#include <cmath>
#include <cstdint>

namespace vault {

void AudioManager::synthesizeTone(sf::SoundBuffer& buf, float freqHz, float freqEndHz, float durationSec,
                                  float volume) noexcept {
    constexpr unsigned int sampleRate = 22050;
    const unsigned int count = static_cast<unsigned int>(durationSec * static_cast<float>(sampleRate));
    if (count == 0 || count > 44100) return;
    std::int16_t* samples = new (std::nothrow) std::int16_t[count];
    if (!samples) return;

    float phase = 0.0f;
    for (unsigned int i = 0; i < count; ++i) {
        float t = static_cast<float>(i) / static_cast<float>(count);
        float freq = freqHz + (freqEndHz - freqHz) * t;
        phase += 2.0f * 3.14159265f * freq / static_cast<float>(sampleRate);
        float env = (1.0f - t);
        float s = std::sin(phase) * env * volume * 32767.0f;
        samples[i] = static_cast<std::int16_t>(s);
    }
    (void)buf.loadFromSamples(samples, count, 1, sampleRate, {sf::SoundChannel::Mono});
    delete[] samples;
}

void AudioManager::init() noexcept {
    if (initialized_) return;
    synthesizeTone(clickBuf_, 640.0f, 520.0f, 0.05f, 0.22f);
    synthesizeTone(successBuf_, 520.0f, 780.0f, 0.12f, 0.28f);
    synthesizeTone(errorBuf_, 240.0f, 160.0f, 0.16f, 0.30f);
    synthesizeTone(completeBuf_, 523.25f, 1046.5f, 0.28f, 0.32f);
    initialized_ = true;
}

void AudioManager::playClick() noexcept {
    if (!enabled_ || !initialized_) return;
    player_.emplace(clickBuf_);
    player_->play();
}

void AudioManager::playSuccess() noexcept {
    if (!enabled_ || !initialized_) return;
    player_.emplace(successBuf_);
    player_->play();
}

void AudioManager::playError() noexcept {
    if (!enabled_ || !initialized_) return;
    player_.emplace(errorBuf_);
    player_->play();
}

void AudioManager::playComplete() noexcept {
    if (!enabled_ || !initialized_) return;
    player_.emplace(completeBuf_);
    player_->play();
}

} // namespace vault
