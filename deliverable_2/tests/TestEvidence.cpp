#include "TestCases.h"
#include "TestGraphs.h"
#include "core/GraphAlgorithms.h"
#include "core/TextUtil.h"
#include <iostream>

// Section 7.2 — Algorithm Execution Evidence.
//
// For every implemented algorithm this prints one complete execution: the initial graph and
// the input parameters, every intermediate state the algorithm emitted, the final output,
// and an independent correctness verification. The point of printing the intermediate
// states is to show the algorithm is genuinely running and updating state, not replaying a
// stored answer — the state records come out of the same run that produced the result.

namespace vh {

// A local printer. Declared static so it cannot clash with anything else at link time, and
// so the engine keeps no global state of its own.
static void printRun(const std::string& title, const Graph& graph,
                     const std::string& parameters, const AlgoTrace& trace,
                     const AlgoResult& result, const ValidationReport& report) {
    std::cout << "\n";
    std::cout << "=========================================================================\n";
    std::cout << " " << title << "\n";
    std::cout << "=========================================================================\n";

    std::cout << "\n1. INITIAL GRAPH AND INPUT PARAMETERS\n\n";
    std::cout << "   parameters: " << parameters << "\n\n";
    std::cout << "   adjacency list\n";
    std::cout << graph.adjacencyListText();
    std::cout << "\n   edge list\n";
    std::cout << graph.edgeListText();

    std::cout << "\n2. INTERMEDIATE ALGORITHM STATES (" << trace.size() << " in total)\n\n";
    for (int i = 0; i < trace.size(); i = i + 1) {
        const AlgoStep& step = trace.at(i);
        std::cout << "   step " << TextUtil::padLeft(TextUtil::fromInt(i), 3) << "  "
                  << step.message << "\n";

        if (step.auxList.size() > 0) {
            std::cout << "            " << step.auxName << ": ";
            for (int k = 0; k < step.auxList.size(); k = k + 1) {
                if (k > 0) { std::cout << ", "; }
                std::cout << graph.labelOf(step.auxList.at(k));
            }
            std::cout << "\n";
        }
        if (step.auxKind == AuxKind::DISTANCE || step.auxKind == AuxKind::KEY) {
            std::cout << "            table: ";
            for (int v = 0; v < step.auxValues.size(); v = v + 1) {
                if (v > 0) { std::cout << ", "; }
                std::cout << graph.labelOf(v) << "="
                          << TextUtil::fromDistance(step.auxValues.at(v), Graph::infinity());
            }
            std::cout << "\n";
        }
    }

    std::cout << "\n3. FINAL ALGORITHM OUTPUT\n\n";
    std::cout << "   " << result.summary << "\n";
    std::cout << "   success flag: " << (result.success ? "true" : "false") << "\n";

    std::cout << "\n4. CORRECTNESS VERIFICATION (independent of the algorithm above)\n\n";
    for (int i = 0; i < report.checkCount(); i = i + 1) {
        std::cout << "   " << report.line(i) << "\n";
    }
    std::cout << "\n   verdict: " << (report.passed() ? "VERIFIED" : "FAILED") << "\n";
}

void TestCases::executionEvidence() {
    std::cout << "\n";
    std::cout << "#########################################################################\n";
    std::cout << "#  VAULT HEIST - ALGORITHM EXECUTION EVIDENCE (specification 7.2)       #\n";
    std::cout << "#########################################################################\n";

    {
        Graph g = TestGraphs::connectedCity();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bfs(g, 0, trace);
        printRun("BFS - breadth-first traversal", g, "source = Vault", trace, r,
                 Validator::checkTraversal(g, 0, r));
    }
    {
        Graph g = TestGraphs::connectedCity();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::dfs(g, 0, trace);
        printRun("DFS - depth-first traversal", g, "source = Vault", trace, r,
                 Validator::checkTraversal(g, 0, r));
    }
    {
        Graph g = TestGraphs::splitCity();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::connectedComponents(g, trace);
        printRun("Connected components", g, "whole graph", trace, r,
                 Validator::checkComponents(g, r));
    }
    {
        Graph g = TestGraphs::evenCycle();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::detectUndirectedCycle(g, trace);
        printRun("Undirected cycle detection", g, "whole graph", trace, r,
                 Validator::checkTrace(g, trace));
    }
    {
        Graph g = TestGraphs::dijkstraNetwork();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::dijkstra(g, 0, 3, trace);
        printRun("Dijkstra - single-source shortest paths", g, "source = S, target = T",
                 trace, r, Validator::checkShortestPath(g, 0, 3, r));
    }
    {
        Graph g = TestGraphs::negativeTolls();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bellmanFord(g, 0, 3, trace);
        printRun("Bellman-Ford - shortest paths with negative tolls", g,
                 "source = S, target = T", trace, r,
                 Validator::checkShortestPath(g, 0, 3, r));
    }
    {
        Graph g = TestGraphs::reachableNegativeCycle();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bellmanFord(g, 0, 3, trace);
        printRun("Bellman-Ford - reachable negative cycle", g, "source = S, target = C",
                 trace, r, Validator::checkTrace(g, trace));
    }
    {
        Graph g = TestGraphs::connectedCity();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::kruskal(g, trace);
        printRun("Kruskal with Union-Find - minimum spanning tree", g, "whole graph",
                 trace, r, Validator::checkMinimumSpanningTree(g, r));
    }
    {
        Graph g = TestGraphs::connectedCity();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::prim(g, 0, trace);
        printRun("Prim - minimum spanning tree", g, "start = Vault", trace, r,
                 Validator::checkMinimumSpanningTree(g, r));
    }
    {
        Graph g = TestGraphs::heistPlan();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::kahnTopologicalSort(g, trace);
        printRun("Kahn - topological sort", g, "whole DAG", trace, r,
                 Validator::checkTopologicalOrder(g, r));
    }
    {
        Graph g = TestGraphs::oddCycle();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bipartiteCheck(g, trace);
        printRun("Bipartite BFS - two-colouring", g, "whole graph", trace, r,
                 Validator::checkBipartite(g, r));
    }
    {
        Graph g = TestGraphs::barbell();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::bridgesAndArticulation(g, trace);
        printRun("Bridges and articulation points", g, "whole graph", trace, r,
                 Validator::checkCriticalPoints(g, r));
    }
    {
        Graph g = TestGraphs::flowNetwork();
        AlgoTrace trace;
        AlgoResult r = GraphAlgorithms::edmondsKarp(g, 0, 3, trace);
        printRun("Edmonds-Karp - maximum flow and minimum cut", g, "source = S, sink = T",
                 trace, r, Validator::checkMaximumFlow(g, 0, 3, r));
    }
}

} // namespace vh
