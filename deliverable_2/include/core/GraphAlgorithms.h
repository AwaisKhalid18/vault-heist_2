#ifndef VH_CORE_GRAPHALGORITHMS_H
#define VH_CORE_GRAPHALGORITHMS_H

#include "Graph.h"
#include "AlgoTrace.h"
#include "ds/DynArray.h"

// Every algorithm the specification requires, in one place, with one shape:
//
//     AlgoResult f(const Graph& graph, <parameters>, AlgoTrace& trace)
//
// The algorithm computes the answer and, as it goes, appends state records to the trace.
// It does not know whether anything will ever be drawn. The game layer calls one of these,
// shows the trace, and hands the result to Validator for an independent check.
//
// Complexity, with V vertices and E edges, assuming the adjacency-list representation in
// Graph and the binary heap in ds/MinHeap.h:
//
//   bfs                      O(V + E)
//   dfs                      O(V + E)
//   connectedComponents      O(V + E)
//   detectUndirectedCycle    O(V + E)
//   dijkstra                 O((V + E) log V)
//   bellmanFord              O(V E)
//   kruskal                  O(E log E)        dominated by the edge sort
//   prim                     O(E log V)
//   kahnTopologicalSort      O(V + E)
//   bipartiteCheck           O(V + E)
//   bridgesAndArticulation   O(V + E)
//   edmondsKarp              O(V E^2)

namespace vh {

class GraphAlgorithms {
public:
    // One frame of an explicit-stack depth-first search. Recursion is avoided so that the
    // traversal the player sees on screen is driven by a stack they can watch, which is
    // what Mission 1.2 asks for, and so deep graphs cannot overflow the call stack.
    class Frame {
    public:
        Frame() : vertex(-1), entryEdge(-1), nextIndex(0) {}
        Frame(int v, int edge) : vertex(v), entryEdge(edge), nextIndex(0) {}
        int vertex;      // the vertex this frame is exploring
        int entryEdge;   // the edge the search came in on, -1 at a root
        int nextIndex;   // how far through this vertex's adjacency bucket we are
    };

    // --- Act 1: traversal, components, undirected cycle detection ---------------------
    static AlgoResult bfs(const Graph& graph, int source, AlgoTrace& trace);
    static AlgoResult dfs(const Graph& graph, int source, AlgoTrace& trace);
    static AlgoResult connectedComponents(const Graph& graph, AlgoTrace& trace);
    static AlgoResult detectUndirectedCycle(const Graph& graph, AlgoTrace& trace);

    // --- Act 2: shortest paths --------------------------------------------------------
    // target may be -1 for a pure single-source run; when given, the result's selectedEdges
    // hold the reconstructed route.
    static AlgoResult dijkstra(const Graph& graph, int source, int target, AlgoTrace& trace);
    static AlgoResult bellmanFord(const Graph& graph, int source, int target, AlgoTrace& trace);

    // --- Act 3: minimum spanning trees ------------------------------------------------
    static AlgoResult kruskal(const Graph& graph, AlgoTrace& trace);
    static AlgoResult prim(const Graph& graph, int start, AlgoTrace& trace);

    // --- Act 4: ordering and two-colouring --------------------------------------------
    static AlgoResult kahnTopologicalSort(const Graph& graph, AlgoTrace& trace);
    static AlgoResult bipartiteCheck(const Graph& graph, AlgoTrace& trace);

    // --- Act 5: critical structure and flow -------------------------------------------
    static AlgoResult bridgesAndArticulation(const Graph& graph, AlgoTrace& trace);
    static AlgoResult edmondsKarp(const Graph& graph, int source, int sink, AlgoTrace& trace);

    // Sorts edge ids into nondecreasing weight order, breaking ties on the lower id so a
    // run is reproducible. Merge sort, O(E log E), written out because the STL is not
    // available; this is the sort that dominates Kruskal's cost.
    static void sortEdgeIdsByWeight(const Graph& graph, IntArray& edgeIds);

    // Walks parentEdge links back from target to source and fills result.selectedEdges with
    // the route in forward order. Returns false if no route was recorded.
    static bool reconstructPath(const Graph& graph, int source, int target, AlgoResult& result);

private:
    static void mergeSortRange(const Graph& graph, IntArray& ids, IntArray& scratch,
                               int left, int right);
};

} // namespace vh

#endif
