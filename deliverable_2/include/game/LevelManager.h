#ifndef VH_GAME_LEVELMANAGER_H
#define VH_GAME_LEVELMANAGER_H

#include <string>
#include "core/Graph.h"
#include "core/AlgoTrace.h"
#include "core/ds/DynArray.h"

// The ten fixed campaign graphs, their mission text and their reference outcomes.
//
// Section 3 asks for five acts and ten missions built on small, fixed graphs so the student
// can concentrate on algorithm correctness. Section 6.3 rules out zoom, pan, drag-to-create
// and force-directed layout, so every district here carries hand-placed coordinates.
//
// The reference answer is never written down by hand. When a level loads, the engine is run
// on that level's graph and the result becomes the reference. That matters for honesty: a
// hand-written answer key would let the game disagree with its own algorithms, and would
// also let the game show a stored answer while pretending to compute one. It also means the
// expected answer and the player's target cannot drift apart when a graph is edited.

namespace vh {

// Which engine entry point a level runs. Named constants on a class, because the project
// rules allow neither enums nor globals.
class AlgorithmKind {
public:
    static constexpr int NONE         = 0;   // Mission 1.1 inspects representations only
    static constexpr int BFS          = 1;
    static constexpr int DIJKSTRA     = 2;
    static constexpr int BELLMAN_FORD = 3;
    static constexpr int KRUSKAL      = 4;
    static constexpr int PRIM         = 5;
    static constexpr int KAHN         = 6;
    static constexpr int BIPARTITE    = 7;
    static constexpr int CRITICAL     = 8;
    static constexpr int MAXFLOW      = 9;
};

// What the player is asked to do. Six shapes cover all ten missions.
class InteractionKind {
public:
    // Click districts in the order the algorithm settles them. BFS, Dijkstra, Kahn.
    static constexpr int VERTEX_SEQUENCE = 0;
    // Click streets in the order the algorithm accepts them. Kruskal, Prim.
    static constexpr int EDGE_SEQUENCE   = 1;
    // Click exactly the right districts, in any order, then submit.
    static constexpr int VERTEX_SET      = 2;
    // Click exactly the right streets, in any order, then submit.
    static constexpr int EDGE_SET        = 3;
    // Click both the critical districts and the critical streets, then submit.
    static constexpr int CRITICAL_SET    = 4;
    // Click a district to flip it between the two crews, then submit.
    static constexpr int TWO_COLOUR      = 5;
};

class Level {
public:
    Level();

    std::string code;        // "2.1"
    std::string actName;     // "Act 2 - Shortest Paths"
    std::string name;        // "Fastest Escape"
    std::string concepts;    // "Dijkstra"
    std::string briefing;    // what the player must do
    std::string method;      // the idea behind the algorithm, shown in the result view
    std::string question;    // the prompt sitting above the canvas

    Graph graph;
    int algorithm;
    int interaction;
    int source;
    int target;

    // Section 2.2: the heat formula applies only to route missions with non-negative travel
    // costs. Everywhere else heat comes from mistakes alone.
    bool routeLevel;
    int mistakeBudget;
    int mistakePenalty;

    // Reference outcome, computed by running the engine when the level is built.
    AlgoResult reference;
    AlgoTrace referenceTrace;
    IntArray expectedVertexOrder;
    IntArray expectedEdgeOrder;
    IntArray expectedVertexSet;
    IntArray expectedEdgeSet;
    IntArray expectedColour;
    int heatCapacity;

    // How many clicks a full answer takes, for the progress readout.
    int targetCount() const;
};

class LevelManager {
public:
    LevelManager();

    int levelCount() const { return levels.size(); }
    Level& level(int index) { return levels[index]; }
    const Level& level(int index) const { return levels.at(index); }

    int starsFor(int index) const { return stars.at(index); }
    void recordStars(int index, int earned);
    int totalStars() const;
    int clearedCount() const;

    // Act 1 is open from the start; after that a level opens once the one before it has
    // been cleared with at least one star.
    bool isUnlocked(int index) const;

private:
    void buildCampaign();
    void computeReference(Level& level);

    DynArray<Level> levels;
    IntArray stars;
};

} // namespace vh

#endif
