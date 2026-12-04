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


// A follow-up question, asked once the main click interaction has been answered.
//
// Section 3 asks more of some missions than a single click shape can carry. Mission 1.2 is
// not only a traversal: it must also let the player identify the connected components and
// say whether the city contains a cycle. Mission 1.1 asks degree, neighbour and
// representation questions, not one of the three. Rather than bend one interaction into
// doing three jobs, a mission may end with a short list of follow-ups.
//
// Their answers are produced by the engine when the campaign is built, exactly like every
// other reference answer here. Nothing in this file is a hand-written answer key, including
// the distractors, which are derived from the same graph.
class Question {
public:
    Question();

    // Answered by pressing the number printed beside a choice.
    static constexpr int CHOICE          = 0;
    // Answered by clicking districts on the canvas, in order.
    static constexpr int VERTEX_SEQUENCE = 1;

    int kind;
    std::string prompt;
    DynArray<std::string> choices;  // CHOICE only
    int answer;                     // CHOICE: index into choices
    IntArray expectedOrder;         // VERTEX_SEQUENCE only
    // Section 3 asks Mission 1.2 to visualise a queue OR a stack. The queue belongs to
    // BFS, which the level already plays; the stack belongs to DFS, so the DFS follow-up
    // carries its own recorded run and the state panel shows the stack while it is up.
    bool hasTrace;
    AlgoTrace trace;
    std::string explain;            // shown with the reference answer when the mission ends
    std::string rule;               // the reminder given when the answer is wrong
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

    // Extra questions asked after the main interaction is answered. Usually empty.
    DynArray<Question> followUps;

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

    // Section 3 asks Missions 1.1 and 1.2 for more than their click interaction carries,
    // and Mission 2.1 for the route itself rather than only the settle order. Each of
    // these runs the engine again and turns its output into a question.
    static void buildReadingFollowUps(Level& level);      // 1.1 neighbour, representation
    static void buildScoutingFollowUps(Level& level);     // 1.2 DFS, components, cycle
    static void buildRouteFollowUp(Level& level);         // 2.1 reconstruct the route

    DynArray<Level> levels;
    IntArray stars;
};

} // namespace vh

#endif
