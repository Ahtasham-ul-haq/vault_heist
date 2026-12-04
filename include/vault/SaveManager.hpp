#pragma once

namespace vault {

struct Progress {
    bool unlocked[10]{};
    bool completed[10]{};
    int stars[10]{};
    int bestMistakes[10]{};
    bool darkTheme = false;
    bool sound = true;
    bool tutorialSeen = false;
};

class SaveManager {
public:
    static Progress load(const char* path) noexcept;
    static bool save(const char* path, const Progress& p) noexcept;
};

} // namespace vault
