#include "vault/SaveManager.hpp"

#include <fstream>

namespace vault {
namespace {

Progress defaults() noexcept {
    Progress p{};
    p.unlocked[0] = true;
    p.sound = true;
    for (int i = 0; i < 10; ++i) p.bestMistakes[i] = -1;
    return p;
}

} // namespace

Progress SaveManager::load(const char* path) noexcept {
    Progress p = defaults();
    if (!path) return p;
    std::ifstream f(path);
    if (!f) return p;
    int version = 0;
    if (!(f >> version) || (version != 1 && version != 2)) return defaults();

    for (int i = 0; i < 10; ++i) {
        int u = 0, c = 0, s = 0;
        if (!(f >> u >> c >> s) || u < 0 || u > 1 || c < 0 || c > 1 || s < 0 || s > 3) return defaults();
        p.unlocked[i] = u != 0;
        p.completed[i] = c != 0;
        p.stars[i] = s;
        if (version == 2) {
            int bm = -1;
            if (!(f >> bm) || bm < -1 || bm > 999) return defaults();
            p.bestMistakes[i] = bm;
        }
    }

    int dark = 0, sound = 1;
    if (!(f >> dark >> sound) || dark < 0 || dark > 1 || sound < 0 || sound > 1) return defaults();
    p.darkTheme = dark != 0;
    p.sound = sound != 0;

    if (version == 2) {
        int tut = 0;
        if (!(f >> tut) || tut < 0 || tut > 1) return defaults();
        p.tutorialSeen = tut != 0;
    }

    p.unlocked[0] = true;
    for (int i = 0; i < 9; ++i) {
        if (p.completed[i]) p.unlocked[i + 1] = true;
    }
    return p;
}

bool SaveManager::save(const char* path, const Progress& p) noexcept {
    if (!path) return false;
    std::ofstream f(path, std::ios::trunc);
    if (!f) return false;
    f << 2 << '\n';
    for (int i = 0; i < 10; ++i) {
        int s = p.stars[i] < 0 ? 0 : (p.stars[i] > 3 ? 3 : p.stars[i]);
        f << (p.unlocked[i] ? 1 : 0) << ' ' << (p.completed[i] ? 1 : 0) << ' ' << s << ' ' << p.bestMistakes[i]
          << '\n';
    }
    f << (p.darkTheme ? 1 : 0) << ' ' << (p.sound ? 1 : 0) << ' ' << (p.tutorialSeen ? 1 : 0) << '\n';
    return f.good();
}

} // namespace vault
