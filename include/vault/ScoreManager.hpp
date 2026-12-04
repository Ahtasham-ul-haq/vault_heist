#pragma once

namespace vault {

class ScoreManager {
public:
    void reset(bool isRouteMission, int referenceOptimalCost = 0) noexcept;

    void recordEdgeCost(int nonNegativeCost) noexcept;
    void recordMistake(int penalty = 2) noexcept;
    void recordHintUsed(int level) noexcept;

    bool isRouteMission() const noexcept { return isRouteMission_; }
    int heat() const noexcept { return heat_; }
    int heatCapacity() const noexcept { return heatCapacity_; }
    int mistakes() const noexcept { return mistakes_; }
    int maxMistakes() const noexcept { return maxMistakes_; }
    int hintsUsed() const noexcept { return hintsUsed_; }
    bool actionHintRevealed() const noexcept { return actionHintRevealed_; }
    bool budgetExhausted() const noexcept;

    int calculateStars(bool validResult, int achievedCost = 0) const noexcept;

private:
    bool isRouteMission_ = false;
    int referenceCost_ = 0;
    int heat_ = 0;
    int heatCapacity_ = 20;
    int mistakes_ = 0;
    int maxMistakes_ = 6;
    int hintsUsed_ = 0;
    bool actionHintRevealed_ = false;
};

} // namespace vault
