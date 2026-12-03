#include <iostream>
#include <string>
#include "TestCases.h"

// Engine test suite. This program links only the engine, never the graphical layer, which
// is the practical proof that Section 4.1's separation actually holds: if any algorithm had
// picked up a dependency on the interface, this would not build.
//
//   engine_tests            run the Section 7 test matrix
//   engine_tests --evidence print the Section 7.2 execution evidence instead

int main(int argc, char** argv) {
    bool evidenceMode = false;
    for (int i = 1; i < argc; i = i + 1) {
        if (std::string(argv[i]) == "--evidence") { evidenceMode = true; }
    }

    if (evidenceMode) {
        vh::TestCases::executionEvidence();
        return 0;
    }

    std::cout << "=========================================================\n";
    std::cout << "  VAULT HEIST - ENGINE TEST REPORT\n";
    std::cout << "  Every case prints its input, its expected output and\n";
    std::cout << "  its actual output, then the Section 7.1 invariants as\n";
    std::cout << "  re-checked by the validator.\n";
    std::cout << "=========================================================\n";

    vh::TestRunner runner;

    vh::TestCases::containers(runner);
    vh::TestCases::traversal(runner);
    vh::TestCases::componentsAndCycles(runner);
    vh::TestCases::dijkstra(runner);
    vh::TestCases::bellmanFord(runner);
    vh::TestCases::minimumSpanningTree(runner);
    vh::TestCases::topologicalSort(runner);
    vh::TestCases::bipartite(runner);
    vh::TestCases::criticalPoints(runner);
    vh::TestCases::maximumFlow(runner);

    runner.finish();
    return runner.exitCode();
}
