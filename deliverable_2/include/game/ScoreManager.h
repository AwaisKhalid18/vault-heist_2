#ifndef VH_GAME_SCOREMANAGER_H
#define VH_GAME_SCOREMANAGER_H

#include <string>
#include "LevelManager.h"

// Heat, mistakes and stars — Section 2.2 and Section 2.3.
//
// The specification is careful about one thing and this class is careful about it too:
// heat is a gameplay mechanic and does not represent algorithmic complexity. It never
// enters an algorithm, and no algorithm's edge weight is ever modified to produce it.
//
// Two budget kinds, because Section 2.2 demands exactly two:
//
//   route missions with non-negative travel costs
//       Heat Capacity = ceil(1.5 x reference optimal cost) + 2, and crossing a street adds
//       its travel cost to the heat.
//
//   everything else — MST, traversal, bipartite, maximum flow, and any mission with
//   negative weights
//       The formula must not be applied. The budget is a mistake count, and a wrong choice
//       adds a fixed non-negative penalty. On the Bellman-Ford mission this is the whole
//       point: the algorithm's negative weights stay untouched, and gameplay heat is
//       computed separately from a penalty that is never negative.

namespace vh {

class ScoreManager {
public:
    ScoreManager();

    void beginLevel(const Level& level);

    // A wrong click. Adds the level's fixed, non-negative penalty.
    void registerMistake(const std::string& reason);

    // A correct click on a route mission: the street's travel cost becomes heat. Only ever
    // called with a non-negative cost, and only on a route mission.
    void addTravelHeat(long long travelCost);

    int heat() const { return currentHeat; }
    int capacity() const { return heatCapacity; }
    int mistakes() const { return mistakeCount; }
    bool isRouteLevel() const { return routeLevel; }
    bool budgetExhausted() const { return currentHeat >= heatCapacity; }
    const std::string& lastReason() const { return reason; }

    // Section 2.3's table.
    //
    //   valid optimal result, no mistakes ....................... 3
    //   valid result within 1.25 x reference, at most 1 mistake .. 2   (route levels only)
    //   valid completion before the budget is exhausted ......... 1
    //   invalid result, or budget exhausted ..................... 0
    //
    // For non-route levels the 2-star row cannot compare costs, because Section 2.3 says
    // not to compare unlike quantities such as path cost, MST weight and flow value. So
    // those levels score on correctness and mistakes alone, which is what it asks for.
    int starsEarned(bool resultValid, long long achievedCost, long long referenceCost) const;

    static std::string starText(int stars);

private:
    int currentHeat;
    int heatCapacity;
    int mistakeCount;
    int penalty;
    bool routeLevel;
    std::string reason;
};

} // namespace vh

#endif
