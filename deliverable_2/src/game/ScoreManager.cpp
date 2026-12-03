#include "game/ScoreManager.h"

namespace vh {

ScoreManager::ScoreManager()
    : currentHeat(0), heatCapacity(3), mistakeCount(0), penalty(1), routeLevel(false),
      reason("") {}

void ScoreManager::beginLevel(const Level& level) {
    currentHeat = 0;
    mistakeCount = 0;
    reason = "";
    routeLevel = level.routeLevel;
    penalty = level.mistakePenalty;
    heatCapacity = level.heatCapacity;
    if (heatCapacity < 1) { heatCapacity = 1; }
}

void ScoreManager::registerMistake(const std::string& why) {
    mistakeCount = mistakeCount + 1;
    currentHeat = currentHeat + penalty;   // penalty is fixed and never negative
    reason = why;
}

void ScoreManager::addTravelHeat(long long travelCost) {
    if (!routeLevel) { return; }
    if (travelCost < 0) { return; }        // a negative weight must never reduce heat
    currentHeat = currentHeat + (int)travelCost;
}

int ScoreManager::starsEarned(bool resultValid, long long achievedCost,
                              long long referenceCost) const {
    if (!resultValid) { return 0; }
    if (budgetExhausted()) { return 0; }

    if (mistakeCount == 0 && (!routeLevel || achievedCost == referenceCost)) { return 3; }

    if (routeLevel) {
        // 1.25 x reference, kept in integers: 4 x achieved <= 5 x reference.
        bool withinQuarter = (4 * achievedCost) <= (5 * referenceCost);
        if (withinQuarter && mistakeCount <= 1) { return 2; }
    } else {
        if (mistakeCount <= 1) { return 2; }
    }

    return 1;
}

std::string ScoreManager::starText(int stars) {
    if (stars >= 3) { return std::string("***"); }
    if (stars == 2) { return std::string("** "); }
    if (stars == 1) { return std::string("*  "); }
    return std::string("---");
}

} // namespace vh
