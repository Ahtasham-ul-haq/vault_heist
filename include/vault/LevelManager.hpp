#pragma once

#include "vault/Graph.hpp"

namespace vault {

struct MissionInfo {
    const char* code;
    const char* title;
    const char* algorithm;
    const char* act;
    const char* complexity;
    const char* variantLabelA;
    const char* variantLabelB;
};

class LevelManager {
public:
    static constexpr int MissionCount = 10;
    static const MissionInfo& info(int mission) noexcept;
    static Graph createGraph(int mission, int size = 0, int weightScale = 1, int variant = 0) noexcept;
};

} // namespace vault
