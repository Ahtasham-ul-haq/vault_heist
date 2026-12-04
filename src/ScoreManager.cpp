#include "vault/ScoreManager.hpp"

#include <cmath>

namespace vault {

void ScoreManager::reset(bool isRouteMission, int referenceOptimalCost) noexcept {
    isRouteMission_ = isRouteMission;
    referenceCost_ = referenceOptimalCost > 0 ? referenceOptimalCost : 0;
    heat_ = 0;
    if (isRouteMission_) {
        heatCapacity_ = static_cast<int>(std::ceil(1.5 * static_cast<double>(referenceCost_))) + 2;
        if (heatCapacity_ < 4) heatCapacity_ = 4;
    } else {
        heatCapacity_ = 0;
    }
    mistakes_ = 0;
    maxMistakes_ = 6;
    hintsUsed_ = 0;
    actionHintRevealed_ = false;
}

void ScoreManager::recordEdgeCost(int nonNegativeCost) noexcept {
    if (!isRouteMission_ || nonNegativeCost < 0) return;
    heat_ += nonNegativeCost;
}

void ScoreManager::recordMistake(int penalty) noexcept {
    ++mistakes_;
    if (isRouteMission_ && penalty > 0) {
        heat_ += penalty;
    }
}

void ScoreManager::recordHintUsed(int level) noexcept {
    ++hintsUsed_;
    if (level >= 3) {
        actionHintRevealed_ = true;
    }
}

bool ScoreManager::budgetExhausted() const noexcept {
    if (isRouteMission_) {
        return heat_ > heatCapacity_;
    }
    return mistakes_ >= maxMistakes_;
}

int ScoreManager::calculateStars(bool validResult, int achievedCost) const noexcept {
    if (!validResult || budgetExhausted()) return 0;

    int stars = 1;
    if (isRouteMission_) {
        if (achievedCost <= referenceCost_ && mistakes_ == 0) {
            stars = 3;
        } else if (static_cast<double>(achievedCost) <= 1.25 * static_cast<double>(referenceCost_) &&
                   mistakes_ <= 1) {
            stars = 2;
        }
    } else {
        if (mistakes_ == 0) {
            stars = 3;
        } else if (mistakes_ <= 2) {
            stars = 2;
        }
    }

    if (actionHintRevealed_ && stars > 1) {
        --stars;
    }
    return stars;
}

} // namespace vault
