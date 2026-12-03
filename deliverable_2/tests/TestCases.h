#ifndef VH_TESTS_TESTCASES_H
#define VH_TESTS_TESTCASES_H

#include "TestRunner.h"

namespace vh {

// The Section 7 test matrix, one method per row of it.
class TestCases {
public:
    static void traversal(TestRunner& runner);
    static void componentsAndCycles(TestRunner& runner);
    static void dijkstra(TestRunner& runner);
    static void bellmanFord(TestRunner& runner);
    static void minimumSpanningTree(TestRunner& runner);
    static void topologicalSort(TestRunner& runner);
    static void bipartite(TestRunner& runner);
    static void criticalPoints(TestRunner& runner);
    static void maximumFlow(TestRunner& runner);
    static void containers(TestRunner& runner);

    // Section 7.2: one complete execution per algorithm — initial graph and parameters,
    // intermediate states, final output, correctness verification.
    static void executionEvidence();

private:
    static std::string labelList(const Graph& graph, const IntArray& ids);
    static std::string edgeList(const Graph& graph, const IntArray& ids);
    static std::string distanceList(const Graph& graph, const LongArray& values);
    static std::string numberList(const IntArray& values);
};

} // namespace vh

#endif
