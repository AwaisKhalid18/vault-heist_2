#include "TestCases.h"
#include "TestGraphs.h"
#include "core/GraphAlgorithms.h"
#include "core/TextUtil.h"
#include "core/ds/MinHeap.h"
#include "core/ds/UnionFind.h"
#include "core/ds/IntQueue.h"
#include "core/ds/IntStack.h"

namespace vh {

std::string TestCases::labelList(const Graph& graph, const IntArray& ids) {
    std::string out;
    for (int i = 0; i < ids.size(); i = i + 1) {
        if (i > 0) { out += ","; }
        out += graph.labelOf(ids.at(i));
    }
    return out.size() == 0 ? std::string("(empty)") : out;
}

std::string TestCases::edgeList(const Graph& graph, const IntArray& ids) {
    std::string out;
    for (int i = 0; i < ids.size(); i = i + 1) {
        const Edge& e = graph.edge(ids.at(i));
        if (i > 0) { out += ","; }
        out += graph.labelOf(e.from) + "-" + graph.labelOf(e.to);
    }
    return out.size() == 0 ? std::string("(empty)") : out;
}

std::string TestCases::distanceList(const Graph& graph, const LongArray& values) {
    std::string out;
    for (int i = 0; i < values.size(); i = i + 1) {
        if (i > 0) { out += ","; }
        out += graph.labelOf(i) + "=" + TextUtil::fromDistance(values.at(i), Graph::infinity());
    }
    return out;
}

std::string TestCases::numberList(const IntArray& values) {
    std::string out;
    for (int i = 0; i < values.size(); i = i + 1) {
        if (i > 0) { out += ","; }
        out += TextUtil::fromInt(values.at(i));
    }
    return out.size() == 0 ? std::string("(empty)") : out;
}

void TestCases::containers(TestRunner& runner) {
    runner.beginCase("Hand-written containers behave as the algorithms assume",
                     "direct exercise of DynArray, IntQueue, IntStack, MinHeap, UnionFind");

    DynArray<int> array;
    for (int i = 0; i < 40; i = i + 1) { array.push(i * i); }
    DynArray<int> copied = array;      // deep copy, as nested adjacency lists rely on
    copied[0] = -1;
    runner.expectText("DynArray grows past its initial block (size)", "40",
                      TextUtil::fromInt(array.size()));
    runner.expectText("DynArray element 39 survives regrowth", "1521",
                      TextUtil::fromInt(array.at(39)));
    runner.expectText("copying a DynArray copies the elements, not the block", "0",
                      TextUtil::fromInt(array.at(0)));

    IntQueue queue;
    for (int i = 0; i < 5; i = i + 1) { queue.enqueue(i); }
    queue.dequeue();
    queue.dequeue();
    for (int i = 5; i < 9; i = i + 1) { queue.enqueue(i); }
    std::string drained;
    while (!queue.isEmpty()) { drained += TextUtil::fromInt(queue.dequeue()); }
    runner.expectText("IntQueue stays FIFO while the ring buffer wraps", "2345678", drained);

    IntStack stack;
    stack.push(1); stack.push(2); stack.push(3);
    std::string popped;
    while (!stack.isEmpty()) { popped += TextUtil::fromInt(stack.pop()); }
    runner.expectText("IntStack is LIFO", "321", popped);

    MinHeap heap;
    heap.push(5, 0, -1); heap.push(1, 1, -1); heap.push(9, 2, -1); heap.push(1, 3, -1);
    std::string order;
    while (!heap.isEmpty()) {
        HeapEntry entry = heap.popMin();
        order += TextUtil::fromInt(entry.key);
    }
    runner.expectText("MinHeap yields keys in nondecreasing order", "1159", order);

    UnionFind sets(5);
    sets.unite(0, 1);
    sets.unite(3, 4);
    bool rejoin = sets.unite(1, 0);
    runner.expectFalse("UnionFind refuses to unite two elements already in one set", rejoin);
    runner.expectText("UnionFind counts the remaining sets", "3",
                      TextUtil::fromInt(sets.componentCount()));
}

void TestCases::traversal(TestRunner& runner) {
    // --- connected ------------------------------------------------------------------
    {
        Graph g = TestGraphs::connectedCity();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bfs(g, 0, trace);

        runner.beginCase("BFS on a connected city",
                         "6 districts, 7 streets, source Vault");
        runner.expectText("visit order", "Vault,Market,Docks,Bridge,Tower,Airfield",
                          labelList(g, r.order));
        runner.expectText("distances in streets crossed",
                          "Vault=0,Market=1,Docks=1,Bridge=2,Tower=3,Airfield=4",
                          distanceList(g, r.dist));
        runner.expectTrue("every district reached", r.isConnected);
        runner.absorb(Validator::checkTraversal(g, 0, r));
        runner.absorb(Validator::checkTrace(g, trace));
        runner.note(std::string("trace recorded ") + TextUtil::fromInt(trace.size())
                    + " displayable states");

        AlgoTrace dfsTrace;
        AlgoResult d = GraphAlgorithms::dfs(g, 0, dfsTrace);
        runner.beginCase("DFS on the same connected city",
                         "6 districts, 7 streets, source Vault");
        runner.expectText("visit order", "Vault,Market,Docks,Bridge,Tower,Airfield",
                          labelList(g, d.order));
        runner.expectTrue("every district reached", d.isConnected);
        runner.absorb(Validator::checkTraversal(g, 0, d));
        runner.absorb(Validator::checkTrace(g, dfsTrace));
    }

    // --- disconnected ---------------------------------------------------------------
    {
        Graph g = TestGraphs::splitCity();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bfs(g, 0, trace);

        runner.beginCase("BFS on a disconnected city",
                         "5 districts in two pieces {A,B,C} and {D,E}, source A");
        runner.expectText("visit order", "A,B,C", labelList(g, r.order));
        runner.expectFalse("the whole city is reachable", r.isConnected);
        runner.expectText("distance to the unreachable D", "inf",
                          TextUtil::fromDistance(r.dist.at(3), Graph::infinity()));
        runner.absorb(Validator::checkTraversal(g, 0, r));

        AlgoTrace dfsTrace;
        AlgoResult d = GraphAlgorithms::dfs(g, 3, dfsTrace);
        runner.beginCase("DFS started inside the smaller piece",
                         "same city, source D");
        runner.expectText("visit order", "D,E", labelList(g, d.order));
        runner.absorb(Validator::checkTraversal(g, 3, d));
    }

    // --- single vertex ---------------------------------------------------------------
    {
        Graph g = TestGraphs::lonelyDistrict();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bfs(g, 0, trace);

        runner.beginCase("BFS on a single district with no streets",
                         "1 district, 0 streets, source Vault");
        runner.expectText("visit order", "Vault", labelList(g, r.order));
        runner.expectText("its own distance", "0",
                          TextUtil::fromInt(r.dist.at(0)));
        runner.expectTrue("trivially connected", r.isConnected);
        runner.absorb(Validator::checkTraversal(g, 0, r));
        runner.absorb(Validator::checkTrace(g, trace));
    }
}

void TestCases::componentsAndCycles(TestRunner& runner) {
    {
        Graph g = TestGraphs::splitCity();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::connectedComponents(g, trace);

        runner.beginCase("Components of a city in two pieces",
                         "5 districts, 3 streets");
        runner.expectText("number of components", "2", TextUtil::fromInt(r.componentCount));
        runner.expectText("component id per district", "0,0,0,1,1", numberList(r.component));
        runner.absorb(Validator::checkComponents(g, r));
    }
    {
        Graph g = TestGraphs::pathGraph();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::detectUndirectedCycle(g, trace);

        runner.beginCase("Cycle detection on a tree",
                         "path P0-P1-P2-P3, 4 districts, 3 streets");
        runner.expectFalse("a cycle was found", r.hasCycle);
        runner.note("a path is a tree: V-1 streets and no cycle");
    }
    {
        Graph g = TestGraphs::evenCycle();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::detectUndirectedCycle(g, trace);

        runner.beginCase("Cycle detection on a graph that has one",
                         "four-cycle C0-C1-C2-C3-C0");
        runner.expectTrue("a cycle was found", r.hasCycle);
        runner.expectText("the reported cycle", "C0,C1,C2,C3", labelList(g, r.conflictPath));
        runner.absorb(Validator::checkTrace(g, trace));
    }
    {
        Graph g = TestGraphs::splitCity();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::detectUndirectedCycle(g, trace);

        runner.beginCase("Cycle detection across several components",
                         "two pieces, neither containing a cycle");
        runner.expectFalse("a cycle was found", r.hasCycle);
        runner.note("the sweep must restart in every component, not stop after the first");
    }
}

void TestCases::dijkstra(TestRunner& runner) {
    Graph g = TestGraphs::dijkstraNetwork();
    {
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::dijkstra(g, 0, 3, trace);

        runner.beginCase("Dijkstra with two candidate routes and a zero-cost street",
                         "5 districts, 5 one-way streets, source S, target T");
        runner.expectText("distances", "S=0,A=1,B=1,T=3,Island=inf", distanceList(g, r.dist));
        runner.expectText("cheapest cost to T", "3", TextUtil::fromInt(r.value));
        runner.expectText("route", "S-A,A-B,B-T", edgeList(g, r.selectedEdges));
        runner.note("the direct S->B street costs 5; going S->A->B costs 1 + 0, so the "
                    "zero-cost street has to be handled, not skipped");
        runner.absorb(Validator::checkShortestPath(g, 0, 3, r));
        runner.absorb(Validator::checkTrace(g, trace));
    }
    {
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::dijkstra(g, 0, 4, trace);

        runner.beginCase("Dijkstra to a district nothing can reach",
                         "same network, target Island");
        runner.expectText("reported distance", "inf",
                          TextUtil::fromDistance(r.dist.at(4), Graph::infinity()));
        runner.expectText("route length", "0", TextUtil::fromInt(r.selectedEdges.size()));
        runner.absorb(Validator::checkShortestPath(g, 0, 4, r));
    }
    {
        Graph negative = TestGraphs::negativeTolls();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::dijkstra(negative, 0, 3, trace);

        runner.beginCase("Dijkstra must refuse a network with a negative toll",
                         "4 districts, one street of weight -3");
        runner.expectFalse("the algorithm claimed success", r.success);
        runner.note(r.summary);
        runner.note("refusing is the correct behaviour: Dijkstra settles a district "
                    "permanently, which a negative street can later invalidate");
        runner.absorb(Validator::checkTrace(negative, trace));
    }
}

void TestCases::bellmanFord(TestRunner& runner) {
    {
        Graph g = TestGraphs::negativeTolls();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bellmanFord(g, 0, 3, trace);

        runner.beginCase("Bellman-Ford with a negative toll but no negative loop",
                         "4 districts, streets S->A 4, S->B 5, B->A -3, A->T 3, source S");
        runner.expectFalse("a negative loop was reported", r.hasNegativeCycle);
        runner.expectText("distances", "S=0,A=2,B=5,T=5", distanceList(g, r.dist));
        runner.expectText("cheapest cost to T", "5", TextUtil::fromInt(r.value));
        runner.expectText("route", "S-B,B-A,A-T", edgeList(g, r.selectedEdges));
        runner.note("the rebate makes S->B->A cheaper than the direct S->A, which is "
                    "exactly the case Dijkstra would get wrong");
        runner.absorb(Validator::checkShortestPath(g, 0, 3, r));
        runner.absorb(Validator::checkTrace(g, trace));
    }
    {
        Graph g = TestGraphs::reachableNegativeCycle();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bellmanFord(g, 0, 3, trace);

        runner.beginCase("Bellman-Ford on a negative loop the source can reach",
                         "4 districts, loop A->B->C->A of total cost -3, source S");
        runner.expectTrue("a negative loop was reported", r.hasNegativeCycle);
        runner.expectText("districts named in the loop", "3",
                          TextUtil::fromInt(r.conflictPath.size()));
        runner.note(std::string("reported loop: ") + labelList(g, r.conflictPath));
    }
    {
        Graph g = TestGraphs::unreachableNegativeCycle();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bellmanFord(g, 0, 1, trace);

        runner.beginCase("Bellman-Ford must ignore a negative loop the source cannot reach",
                         "5 districts, loop B->C->D->B of cost -4 with no way in from S");
        runner.expectFalse("a negative loop was reported", r.hasNegativeCycle);
        runner.expectText("distance to A", "2", TextUtil::fromInt(r.dist.at(1)));
        runner.expectText("distance to B", "inf",
                          TextUtil::fromDistance(r.dist.at(2), Graph::infinity()));
        runner.note("Section 5.1: only a cycle reachable from the chosen source is detected");
        runner.absorb(Validator::checkShortestPath(g, 0, 1, r));
    }
}

void TestCases::minimumSpanningTree(TestRunner& runner) {
    {
        Graph g = TestGraphs::connectedCity();
        AlgoTrace kruskalTrace;
        AlgoTrace primTrace;
        AlgoResult k = GraphAlgorithms::kruskal(g, kruskalTrace);
        AlgoResult p = GraphAlgorithms::prim(g, 0, primTrace);

        runner.beginCase("Kruskal and Prim on a connected city",
                         "6 districts, 7 streets");
        runner.expectText("Kruskal total weight", "17", TextUtil::fromInt(k.value));
        runner.expectText("Prim total weight", "17", TextUtil::fromInt(p.value));
        runner.expectText("Kruskal street count", "5",
                          TextUtil::fromInt(k.selectedEdges.size()));
        runner.expectText("Prim street count", "5", TextUtil::fromInt(p.selectedEdges.size()));
        runner.expectText("Kruskal chose", "Vault-Docks,Market-Docks,Bridge-Tower,"
                          "Market-Bridge,Tower-Airfield", edgeList(g, k.selectedEdges));
        runner.absorb(Validator::checkMinimumSpanningTree(g, k));
        runner.absorb(Validator::checkMinimumSpanningTree(g, p));
        runner.absorb(Validator::checkTrace(g, kruskalTrace));
    }
    {
        Graph g = TestGraphs::equalWeights();
        AlgoTrace trace;
        AlgoResult k = GraphAlgorithms::kruskal(g, trace);

        runner.beginCase("Kruskal where every street costs the same",
                         "4 districts, 5 streets all of weight 7");
        runner.expectText("street count is V-1", "3",
                          TextUtil::fromInt(k.selectedEdges.size()));
        runner.expectText("total weight", "21", TextUtil::fromInt(k.value));
        runner.note("any spanning tree is minimum here, so the check is that the result is "
                    "still a valid tree of the right size and weight");
        runner.absorb(Validator::checkMinimumSpanningTree(g, k));
    }
    {
        Graph g = TestGraphs::splitCity();
        AlgoTrace kruskalTrace;
        AlgoTrace primTrace;
        AlgoResult k = GraphAlgorithms::kruskal(g, kruskalTrace);
        AlgoResult p = GraphAlgorithms::prim(g, 0, primTrace);

        runner.beginCase("Kruskal and Prim on a disconnected city",
                         "5 districts in two pieces");
        runner.expectFalse("Kruskal reports a spanning tree", k.isConnected);
        runner.expectText("forest street count is V - components", "3",
                          TextUtil::fromInt(k.selectedEdges.size()));
        runner.expectText("forest total weight", "6", TextUtil::fromInt(k.value));
        runner.expectFalse("Prim reports a spanning tree", p.isConnected);
        runner.expectText("Prim covered only its own piece", "2",
                          TextUtil::fromInt(p.selectedEdges.size()));
        runner.note(k.summary);
        runner.note(p.summary);
        runner.absorb(Validator::checkMinimumSpanningTree(g, k));
    }
}

void TestCases::topologicalSort(TestRunner& runner) {
    {
        Graph g = TestGraphs::heistPlan();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::kahnTopologicalSort(g, trace);

        runner.beginCase("Kahn on a plan with more than one valid order",
                         "5 jobs: Case->Tools->Entry->Crack, Lookout->Entry");
        runner.expectFalse("a dependency loop was reported", r.hasCycle);
        runner.expectText("the order produced", "Case,Lookout,Tools,Entry,Crack",
                          labelList(g, r.order));
        runner.note("several orders are valid; the ready queue is seeded in id order so "
                    "this run is reproducible, and the validator checks validity rather "
                    "than insisting on one answer");
        runner.absorb(Validator::checkTopologicalOrder(g, r));
        runner.absorb(Validator::checkTrace(g, trace));
    }
    {
        Graph g = TestGraphs::circularPlan();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::kahnTopologicalSort(g, trace);

        runner.beginCase("Kahn on a plan with a dependency loop",
                         "3 jobs, J0->J1->J2->J0");
        runner.expectTrue("a dependency loop was reported", r.hasCycle);
        runner.expectText("jobs placed before giving up", "0",
                          TextUtil::fromInt(r.order.size()));
        runner.note("nothing starts with an empty wait list, so the ready queue is empty "
                    "from the outset — the cycle test is the algorithm's own output");
        runner.absorb(Validator::checkTopologicalOrder(g, r));
    }
    {
        Graph g = TestGraphs::connectedCity();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::kahnTopologicalSort(g, trace);

        runner.beginCase("Kahn must refuse an undirected graph",
                         "6 districts joined by two-way streets");
        runner.expectFalse("the algorithm claimed success", r.success);
        runner.note(r.summary);
    }
}

void TestCases::bipartite(TestRunner& runner) {
    {
        Graph g = TestGraphs::evenCycle();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bipartiteCheck(g, trace);

        runner.beginCase("Bipartite check on an even cycle",
                         "four-cycle C0-C1-C2-C3-C0");
        runner.expectTrue("the crew splits in two", r.isBipartite);
        runner.expectText("colours", "0,1,0,1", numberList(r.colour));
        runner.absorb(Validator::checkBipartite(g, r));
        runner.absorb(Validator::checkTrace(g, trace));
    }
    {
        Graph g = TestGraphs::pathGraph();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bipartiteCheck(g, trace);

        runner.beginCase("Bipartite check on a tree",
                         "path P0-P1-P2-P3");
        runner.expectTrue("the crew splits in two", r.isBipartite);
        runner.note("every tree is bipartite: colour by depth parity");
        runner.absorb(Validator::checkBipartite(g, r));
    }
    {
        Graph g = TestGraphs::oddCycle();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bipartiteCheck(g, trace);

        runner.beginCase("Bipartite check on an odd cycle",
                         "triangle T0-T1-T2-T0");
        runner.expectFalse("the crew splits in two", r.isBipartite);
        runner.expectText("the odd cycle reported as the conflict", "T1,T0,T2",
                          labelList(g, r.conflictPath));
        runner.absorb(Validator::checkBipartite(g, r));
    }
}

void TestCases::criticalPoints(TestRunner& runner) {
    {
        Graph g = TestGraphs::pathGraph();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bridgesAndArticulation(g, trace);

        runner.beginCase("Weak points of a path",
                         "P0-P1-P2-P3, 4 districts, 3 streets");
        runner.expectText("bridges, in the order the search reports them",
                          "P2-P3,P1-P2,P0-P1", edgeList(g, r.bridges));
        runner.expectText("articulation points", "P1,P2", labelList(g, r.cutVertices));
        runner.note("they come out deepest-first because a bridge is confirmed when the "
                    "child subtree is finished and its frame is popped");
        runner.note("every street on a path is the only link across itself, and every "
                    "internal district is the only way between the two halves");
        runner.absorb(Validator::checkCriticalPoints(g, r));
        runner.absorb(Validator::checkTrace(g, trace));
    }
    {
        Graph g = TestGraphs::evenCycle();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bridgesAndArticulation(g, trace);

        runner.beginCase("Weak points of a simple cycle",
                         "four-cycle, 4 districts, 4 streets");
        runner.expectText("bridges", "(empty)", edgeList(g, r.bridges));
        runner.expectText("articulation points", "(empty)", labelList(g, r.cutVertices));
        runner.note("a cycle has a second way round everywhere, so nothing is critical");
        runner.absorb(Validator::checkCriticalPoints(g, r));
    }
    {
        Graph g = TestGraphs::barbell();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bridgesAndArticulation(g, trace);

        runner.beginCase("Weak points of two triangles joined by one street",
                         "6 districts, 7 streets, the joining street B2-B3");
        runner.expectText("bridges", "B2-B3", edgeList(g, r.bridges));
        runner.expectText("articulation points", "B2,B3", labelList(g, r.cutVertices));
        runner.absorb(Validator::checkCriticalPoints(g, r));
    }
}

void TestCases::maximumFlow(TestRunner& runner) {
    Graph g = TestGraphs::flowNetwork();
    AlgoTrace trace;
    AlgoResult r = GraphAlgorithms::edmondsKarp(g, 0, 3, trace);

    runner.beginCase("Edmonds-Karp on a network with several augmenting paths",
                     "4 districts; capacities S->A 3, S->B 2, A->B 2, A->T 2, B->T 3");
    runner.expectText("maximum flow", "5", TextUtil::fromInt(r.value));
    runner.expectText("minimum cut streets", "S-A,S-B", edgeList(g, r.minCutEdges));
    runner.note("the third augmenting path has to use A->B, so a method that only ever "
                "took direct routes would stop at 4");
    runner.note(r.summary);
    runner.absorb(Validator::checkMaximumFlow(g, 0, 3, r));
    runner.absorb(Validator::checkTrace(g, trace));

    Graph single = TestGraphs::lonelyDistrict();
    single.addVertex("Airfield", 0, 0);
    AlgoTrace narrowTrace;
    AlgoResult narrow = GraphAlgorithms::edmondsKarp(single, 0, 1, narrowTrace);
    runner.beginCase("Edmonds-Karp with no route at all",
                     "2 districts, no streets between them");
    runner.expectText("maximum flow", "0", TextUtil::fromInt(narrow.value));
    runner.expectText("minimum cut streets", "(empty)",
                      edgeList(single, narrow.minCutEdges));
    runner.absorb(Validator::checkMaximumFlow(single, 0, 1, narrow));
}

} // namespace vh
