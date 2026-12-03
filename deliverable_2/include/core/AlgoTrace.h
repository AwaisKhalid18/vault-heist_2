#ifndef VH_CORE_ALGOTRACE_H
#define VH_CORE_ALGOTRACE_H

#include <string>
#include "ds/DynArray.h"
#include "Graph.h"

// The seam between the engine and the game.
//
// Section 4.1 requires algorithm logic to stay independent of the graphical interface, and
// Section 6.1 requires the interface to display algorithm state rather than only the final
// answer. Both are satisfied by the same device: every algorithm, as it runs, appends plain
// data records to an AlgoTrace, and returns an AlgoResult. The engine never draws anything
// and never learns what a colour is; the renderer never recomputes anything.
//
// A step carries a *complete* snapshot of the visual state, not a delta, so the player can
// scrub to any step and the Restart control is simply "go back to step 0".

namespace vh {

// Section 6.3's state table, as codes. The renderer maps a code to a colour and to a second
// non-colour cue; the engine only ever sets the code.
class VisState {
public:
    static constexpr int UNUSED   = 0;   // neutral grey
    static constexpr int CURRENT  = 1;   // gold
    static constexpr int FRONTIER = 2;   // blue, a candidate under consideration
    static constexpr int VISITED  = 3;   // muted teal, already processed
    static constexpr int ACCEPTED = 4;   // green, in the final path / tree / flow
    static constexpr int REJECTED = 5;   // red, ruled out
};

// What a step is doing, so the state panel can caption it and the game can tell which steps
// are genuine player decision points.
class StepKind {
public:
    static constexpr int INIT     = 0;   // initial state and input parameters
    static constexpr int SELECT   = 1;   // a vertex or edge was chosen — the decision point
    static constexpr int EXAMINE  = 2;   // an edge is being looked at
    static constexpr int RELAX    = 3;   // a tentative distance improved
    static constexpr int ACCEPT   = 4;   // taken into the answer
    static constexpr int REJECT   = 5;   // discarded, with the reason in the message
    static constexpr int FINISH   = 6;   // a vertex or phase is done
    static constexpr int REPORT   = 7;   // the final output
};

// What the algorithm's auxiliary table means at this step, so the panel can label it.
class AuxKind {
public:
    static constexpr int NONE       = 0;
    static constexpr int QUEUE      = 1;   // BFS / Kahn / bipartite / Edmonds-Karp frontier
    static constexpr int STACK      = 2;   // DFS
    static constexpr int DISTANCE   = 3;   // Dijkstra / Bellman-Ford tentative distances
    static constexpr int COLOUR     = 4;   // bipartite two-colouring
    static constexpr int COMPONENT  = 5;   // component id per vertex
    static constexpr int INDEGREE   = 6;   // Kahn's remaining in-degrees
    static constexpr int LOWLINK    = 7;   // DFS discovery / low-link values
    static constexpr int RESIDUAL   = 8;   // residual capacity per edge
    static constexpr int KEY        = 9;   // Prim's cheapest crossing-edge cost per vertex
};

class AlgoStep {
public:
    AlgoStep()
        : kind(StepKind::INIT), focusVertex(-1), focusEdge(-1),
          auxKind(AuxKind::NONE), runningValue(0) {}

    int kind;
    std::string message;      // one plain sentence explaining this step to the player
    int focusVertex;          // the vertex this step is about, or -1
    int focusEdge;            // the edge this step is about, or -1
    IntArray vertexState;     // VisState per vertex — a full snapshot
    IntArray edgeState;       // VisState per edge   — a full snapshot
    int auxKind;              // what auxValues holds
    std::string auxName;      // the panel's heading for auxList, e.g. "Queue"
    LongArray auxValues;      // per-vertex (or per-edge) table: distances, colours, low-links
    LongArray auxSecond;      // a second table when one is not enough (discovery vs low-link)
    IntArray auxList;         // the live queue or stack contents, front/bottom first
    long long runningValue;   // cost / MST weight / flow accumulated so far
};

class AlgoTrace {
public:
    AlgoTrace() {}

    int size() const { return steps.size(); }
    const AlgoStep& at(int index) const { return steps.at(index); }
    void clear() { steps.clear(); }

    // Opens a new step. The visual state carries forward from the previous step, so an
    // algorithm only has to write what changed, while each stored step is still a complete
    // snapshot the renderer can draw on its own.
    AlgoStep& begin(const Graph& graph, int kind, const std::string& message);

    // Convenience for the common "nothing to carry forward" first step.
    AlgoStep& beginFresh(const Graph& graph, int kind, const std::string& message);

private:
    DynArray<AlgoStep> steps;
};

// One result type for every algorithm. A single shape keeps the game layer simple: it
// always receives the same object, and reads the fields the current mission cares about.
// Fields an algorithm does not produce are left in their initial state.
class AlgoResult {
public:
    AlgoResult();

    void reset(const Graph& graph);

    bool success;             // did the algorithm produce a usable answer at all
    std::string summary;      // the one-line reference answer shown in the result view
    long long value;          // path cost, MST weight, or maximum flow value

    IntArray order;           // traversal order, or topological order
    IntArray parent;          // parent vertex per vertex, -1 at a root
    IntArray parentEdge;      // the edge used to reach a vertex, -1 at a root
    LongArray dist;           // shortest-path distances, Graph::infinity() if unreachable
    IntArray selectedEdges;   // MST edges, path edges, or saturated min-cut edges
    IntArray colour;          // bipartite colour (0/1), -1 if uncoloured
    IntArray component;       // component id per vertex, -1 if not assigned
    IntArray cutVertices;     // articulation points
    IntArray bridges;         // bridge edge ids
    IntArray conflictPath;    // a negative cycle, or an odd cycle witnessing non-bipartiteness
    LongArray edgeFlow;       // flow pushed along each edge, for the max-flow mission
    IntArray minCutEdges;     // edges crossing the minimum cut
    IntArray sourceSide;      // 1 if the vertex is on the source side of the minimum cut

    int componentCount;
    bool hasNegativeCycle;
    bool hasCycle;            // undirected cycle, or a directed cycle for Kahn
    bool isBipartite;
    bool isConnected;
};

} // namespace vh

#endif
