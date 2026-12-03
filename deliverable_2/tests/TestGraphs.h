#ifndef VH_TESTS_TESTGRAPHS_H
#define VH_TESTS_TESTGRAPHS_H

#include "core/Graph.h"

// Small hand-worked graphs with answers that can be checked on paper. Section 7 is explicit
// that a randomised set does not replace carefully chosen edge cases, so every graph here
// exists to exercise one specific condition, named in its comment.

namespace vh {

class TestGraphs {
public:
    // Six districts, connected, undirected. The staple for traversal and MST work.
    //   0 Vault   1 Market  2 Docks   3 Bridge  4 Tower   5 Airfield
    static Graph connectedCity() {
        Graph g;
        g.addVertex("Vault", 0, 0);
        g.addVertex("Market", 0, 0);
        g.addVertex("Docks", 0, 0);
        g.addVertex("Bridge", 0, 0);
        g.addVertex("Tower", 0, 0);
        g.addVertex("Airfield", 0, 0);
        g.addUndirectedEdge(0, 1, 4);
        g.addUndirectedEdge(0, 2, 1);
        g.addUndirectedEdge(1, 2, 2);
        g.addUndirectedEdge(1, 3, 5);
        g.addUndirectedEdge(2, 3, 8);
        g.addUndirectedEdge(3, 4, 3);
        g.addUndirectedEdge(4, 5, 6);
        return g;
    }

    // Two separate pieces: {0,1,2} and {3,4}. Exercises the disconnected case for traversal,
    // components, and the minimum-spanning-forest branch.
    static Graph splitCity() {
        Graph g;
        g.addVertex("A", 0, 0);
        g.addVertex("B", 0, 0);
        g.addVertex("C", 0, 0);
        g.addVertex("D", 0, 0);
        g.addVertex("E", 0, 0);
        g.addUndirectedEdge(0, 1, 2);
        g.addUndirectedEdge(1, 2, 3);
        g.addUndirectedEdge(3, 4, 1);
        return g;
    }

    // One district, no streets. The degenerate case.
    static Graph lonelyDistrict() {
        Graph g;
        g.addVertex("Vault", 0, 0);
        return g;
    }

    // A path 0-1-2-3: no cycle, every internal district a cut vertex, every street a bridge.
    static Graph pathGraph() {
        Graph g;
        g.addVertex("P0", 0, 0);
        g.addVertex("P1", 0, 0);
        g.addVertex("P2", 0, 0);
        g.addVertex("P3", 0, 0);
        g.addUndirectedEdge(0, 1, 1);
        g.addUndirectedEdge(1, 2, 1);
        g.addUndirectedEdge(2, 3, 1);
        return g;
    }

    // A four-cycle: no bridge, no cut vertex, and bipartite because the cycle is even.
    static Graph evenCycle() {
        Graph g;
        g.addVertex("C0", 0, 0);
        g.addVertex("C1", 0, 0);
        g.addVertex("C2", 0, 0);
        g.addVertex("C3", 0, 0);
        g.addUndirectedEdge(0, 1, 1);
        g.addUndirectedEdge(1, 2, 1);
        g.addUndirectedEdge(2, 3, 1);
        g.addUndirectedEdge(3, 0, 1);
        return g;
    }

    // A triangle: an odd cycle, so not bipartite.
    static Graph oddCycle() {
        Graph g;
        g.addVertex("T0", 0, 0);
        g.addVertex("T1", 0, 0);
        g.addVertex("T2", 0, 0);
        g.addUndirectedEdge(0, 1, 1);
        g.addUndirectedEdge(1, 2, 1);
        g.addUndirectedEdge(2, 0, 1);
        return g;
    }

    // Two triangles joined by a single street 2-3. That street is the only bridge, and 2
    // and 3 are the only cut vertices — the standard shape for this test.
    static Graph barbell() {
        Graph g;
        for (int i = 0; i < 6; i = i + 1) {
            g.addVertex(std::string("B") + (char)('0' + i), 0, 0);
        }
        g.addUndirectedEdge(0, 1, 1);
        g.addUndirectedEdge(1, 2, 1);
        g.addUndirectedEdge(2, 0, 1);
        g.addUndirectedEdge(2, 3, 1);   // edge 3: the only bridge
        g.addUndirectedEdge(3, 4, 1);
        g.addUndirectedEdge(4, 5, 1);
        g.addUndirectedEdge(5, 3, 1);
        return g;
    }

    // Weighted one-way network for Dijkstra: two candidate routes to the target, a
    // zero-weight street, and one district nothing can reach.
    //   0 S  1 A  2 B  3 T  4 Island
    static Graph dijkstraNetwork() {
        Graph g;
        g.addVertex("S", 0, 0);
        g.addVertex("A", 0, 0);
        g.addVertex("B", 0, 0);
        g.addVertex("T", 0, 0);
        g.addVertex("Island", 0, 0);
        g.addDirectedEdge(0, 1, 1);
        g.addDirectedEdge(0, 2, 5);
        g.addDirectedEdge(1, 2, 0);    // a zero-cost street
        g.addDirectedEdge(1, 3, 9);
        g.addDirectedEdge(2, 3, 2);
        return g;                       // Island has no incoming street at all
    }

    // Negative tolls, but no negative loop: Dijkstra would be wrong here, Bellman-Ford is not.
    static Graph negativeTolls() {
        Graph g;
        g.addVertex("S", 0, 0);
        g.addVertex("A", 0, 0);
        g.addVertex("B", 0, 0);
        g.addVertex("T", 0, 0);
        g.addDirectedEdge(0, 1, 4);
        g.addDirectedEdge(0, 2, 5);
        g.addDirectedEdge(2, 1, -3);   // a rebate
        g.addDirectedEdge(1, 3, 3);
        return g;                       // S->B->A->T = 5 - 3 + 3 = 5
    }

    // A negative loop the source can reach.
    static Graph reachableNegativeCycle() {
        Graph g;
        g.addVertex("S", 0, 0);
        g.addVertex("A", 0, 0);
        g.addVertex("B", 0, 0);
        g.addVertex("C", 0, 0);
        g.addDirectedEdge(0, 1, 1);
        g.addDirectedEdge(1, 2, 2);
        g.addDirectedEdge(2, 3, -2);
        g.addDirectedEdge(3, 1, -3);   // A -> B -> C -> A costs -3
        return g;
    }

    // The same negative loop, but with no way in from the source. Section 5.1: Bellman-Ford
    // must not report it.
    static Graph unreachableNegativeCycle() {
        Graph g;
        g.addVertex("S", 0, 0);
        g.addVertex("A", 0, 0);
        g.addVertex("B", 0, 0);
        g.addVertex("C", 0, 0);
        g.addVertex("D", 0, 0);
        g.addDirectedEdge(0, 1, 2);     // the part the source can see
        g.addDirectedEdge(2, 3, -2);
        g.addDirectedEdge(3, 4, -3);
        g.addDirectedEdge(4, 2, 1);     // B -> C -> D -> B costs -4, unreachable from S
        return g;
    }

    // Equal weights everywhere: any spanning tree is minimum, so this checks that the
    // implementations still return a valid tree of the right size and weight.
    static Graph equalWeights() {
        Graph g;
        g.addVertex("E0", 0, 0);
        g.addVertex("E1", 0, 0);
        g.addVertex("E2", 0, 0);
        g.addVertex("E3", 0, 0);
        g.addUndirectedEdge(0, 1, 7);
        g.addUndirectedEdge(1, 2, 7);
        g.addUndirectedEdge(2, 3, 7);
        g.addUndirectedEdge(3, 0, 7);
        g.addUndirectedEdge(0, 2, 7);
        return g;
    }

    // A DAG with more than one valid order.
    //   Case -> Tools -> Entry -> Vault ; Lookout -> Entry
    static Graph heistPlan() {
        Graph g;
        g.addVertex("Case", 0, 0);
        g.addVertex("Tools", 0, 0);
        g.addVertex("Lookout", 0, 0);
        g.addVertex("Entry", 0, 0);
        g.addVertex("Crack", 0, 0);
        g.addDirectedEdge(0, 1, 0);
        g.addDirectedEdge(1, 3, 0);
        g.addDirectedEdge(2, 3, 0);
        g.addDirectedEdge(3, 4, 0);
        return g;
    }

    // The same jobs, but with a dependency loop, so no order exists.
    static Graph circularPlan() {
        Graph g;
        g.addVertex("J0", 0, 0);
        g.addVertex("J1", 0, 0);
        g.addVertex("J2", 0, 0);
        g.addDirectedEdge(0, 1, 0);
        g.addDirectedEdge(1, 2, 0);
        g.addDirectedEdge(2, 0, 0);
        return g;
    }

    // A capacity network with more than one augmenting path. Maximum flow S -> T is 5,
    // and the minimum cut is the pair of streets leaving S, 3 + 2 = 5. Three augmenting
    // paths are needed, the third one using A -> B, so the BFS choice matters here.
    //   0 S  1 A  2 B  3 T
    static Graph flowNetwork() {
        Graph g;
        g.addVertex("S", 0, 0);
        g.addVertex("A", 0, 0);
        g.addVertex("B", 0, 0);
        g.addVertex("T", 0, 0);
        g.addCapacityEdge(0, 1, 3);
        g.addCapacityEdge(0, 2, 2);
        g.addCapacityEdge(1, 2, 2);
        g.addCapacityEdge(1, 3, 2);
        g.addCapacityEdge(2, 3, 3);
        return g;
    }
};

} // namespace vh

#endif
