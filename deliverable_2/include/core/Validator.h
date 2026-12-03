#ifndef VH_CORE_VALIDATOR_H
#define VH_CORE_VALIDATOR_H

#include <string>
#include "Graph.h"
#include "AlgoTrace.h"
#include "ds/DynArray.h"

// Section 4.2 requires validation to be performed separately from the graphical interface,
// and Section 7.1 lists the invariants. This module is that separate check.
//
// The important discipline here is that the validator does not take the algorithm's word
// for anything. It re-derives what it needs from the graph itself — its own reachability
// sweep, its own component count, its own cycle test — and then asks whether the claimed
// result is consistent with the graph. A validator that reused the algorithm's internals
// would agree with that algorithm's bugs.
//
// Where a check is genuinely cheap on graphs this small, it is done exhaustively rather
// than cleverly: every reported bridge is verified by removing that street and recounting
// components, and every street that was *not* reported is verified the same way, so a
// missing bridge fails too, not only a wrong one.

namespace vh {

class ValidationReport {
public:
    ValidationReport() : failures(0) {}

    void addCheck(bool ok, const std::string& description);

    bool passed() const { return failures == 0; }
    int failureCount() const { return failures; }
    int checkCount() const { return lines.size(); }
    const std::string& line(int index) const { return lines.at(index); }

    std::string text() const;

private:
    DynArray<std::string> lines;
    int failures;
};

class Validator {
public:
    // Section 7.1: every reachable vertex visited at most once; reported parent links
    // correspond to real edges; the reported reachable set matches an independent sweep.
    static ValidationReport checkTraversal(const Graph& graph, int source,
                                           const AlgoResult& result);

    static ValidationReport checkComponents(const Graph& graph, const AlgoResult& result);

    // Section 7.1: the reconstructed route is valid and its total weight equals the reported
    // distance. Also checks that no edge could still improve a distance, which is the
    // condition that makes the distances optimal rather than merely consistent.
    static ValidationReport checkShortestPath(const Graph& graph, int source, int target,
                                              const AlgoResult& result);

    // Section 7.1: V-1 edges, connected and acyclic on a connected graph, weight agrees with
    // the sum of the chosen streets, and Kruskal and Prim agree with each other.
    static ValidationReport checkMinimumSpanningTree(const Graph& graph,
                                                     const AlgoResult& result);

    // Section 7.1: for every directed edge (u, v), u appears before v, and every vertex
    // appears exactly once.
    static ValidationReport checkTopologicalOrder(const Graph& graph, const AlgoResult& result);

    // Section 7.1: no edge connects two vertices of the same colour.
    static ValidationReport checkBipartite(const Graph& graph, const AlgoResult& result);

    // Section 7.1: verify candidates by removing the edge or vertex and recounting
    // components — in both directions, so an omission is caught as well as a false report.
    static ValidationReport checkCriticalPoints(const Graph& graph, const AlgoResult& result);

    // Section 7.1: capacity constraints and flow conservation hold, and the flow value
    // equals the capacity of the reported minimum cut.
    static ValidationReport checkMaximumFlow(const Graph& graph, int source, int sink,
                                             const AlgoResult& result);

    // Confirms a trace is usable by an interface: non-empty, states sized to the graph and
    // holding only codes the renderer knows.
    static ValidationReport checkTrace(const Graph& graph, const AlgoTrace& trace);

    // Independent helpers. These are the validator's own, deliberately simple
    // re-derivations; no algorithm result is consulted.
    static int countComponents(const Graph& graph, int excludedVertex, int excludedEdge);
    static void reachableFrom(const Graph& graph, int source, int excludedVertex,
                              int excludedEdge, BoolArray& out);
};

} // namespace vh

#endif
