#include "core/GraphAlgorithms.h"
#include "core/TextUtil.h"
#include "core/ds/IntQueue.h"

// Act 4 — Schedule the Heist and Crew Assignment.
//
// Kahn's algorithm, O(V + E): repeatedly take a job with nothing left waiting on it. The
// cycle test falls out of the algorithm rather than needing a separate pass — if the output
// is short of V jobs, every job still unplaced is waiting on another one that is also still
// unplaced, and that is a directed cycle. Topological order applies to directed acyclic
// graphs only, so an undirected street is rejected as meaningless here.
//
// Bipartite BFS, O(V + E): colour a district, colour its neighbours the opposite shade, and
// a street joining two districts of the same shade is a conflict. Such a conflict always
// means an odd cycle, and this implementation reconstructs that cycle, because "not
// bipartite" is a claim the player should be able to see the evidence for.

namespace vh {

static void snapshotQueueOrdering(const IntQueue& queue, IntArray& out) {
    out.clear();
    for (int i = 0; i < queue.size(); i = i + 1) { out.push(queue.peekAt(i)); }
}

AlgoResult GraphAlgorithms::kahnTopologicalSort(const Graph& graph, AlgoTrace& trace) {
    AlgoResult result;
    result.reset(graph);

    int n = graph.vertexCount();
    int m = graph.edgeCount();

    for (int e = 0; e < m; e = e + 1) {
        if (!graph.edge(e).directed) {
            result.success = false;
            result.summary = "A topological order is defined for a directed graph. This "
                             "network contains a two-way street, so the question does not "
                             "apply to it.";
            AlgoStep& step = trace.beginFresh(graph, StepKind::REPORT, result.summary);
            for (int k = 0; k < m; k = k + 1) {
                if (!graph.edge(k).directed) { step.edgeState[k] = VisState::REJECTED; }
            }
            return result;
        }
    }

    IntArray remaining;   // in-degree still outstanding per job
    remaining.resize(n, 0);
    remaining.fill(0);
    for (int e = 0; e < m; e = e + 1) {
        const Edge& edge = graph.edge(e);
        remaining[edge.to] = remaining.at(edge.to) + 1;
    }

    IntQueue ready(n > 0 ? n : 1);
    // Seeded in increasing id order so that, where several orders are valid, this run always
    // produces the same one and the reference answer in the test report stays meaningful.
    for (int v = 0; v < n; v = v + 1) {
        if (remaining.at(v) == 0) { ready.enqueue(v); }
    }

    {
        AlgoStep& step = trace.beginFresh(graph, StepKind::INIT,
            std::string("Count what each job is waiting on. ")
            + TextUtil::fromInt(ready.size())
            + " job(s) are waiting on nothing, so they can start now.");
        step.auxKind = AuxKind::INDEGREE;
        step.auxName = "Ready queue";
        step.auxValues.resize(n, 0);
        for (int v = 0; v < n; v = v + 1) {
            step.auxValues[v] = remaining.at(v);
            if (remaining.at(v) == 0) { step.vertexState[v] = VisState::FRONTIER; }
        }
        snapshotQueueOrdering(ready, step.auxList);
    }

    while (!ready.isEmpty()) {
        int current = ready.dequeue();
        result.order.push(current);

        {
            AlgoStep& step = trace.begin(graph, StepKind::SELECT,
                std::string("Place ") + graph.labelOf(current) + " at position "
                + TextUtil::fromInt(result.order.size())
                + ". Nothing it depends on is still outstanding.");
            step.focusVertex = current;
            step.vertexState[current] = VisState::ACCEPTED;
            snapshotQueueOrdering(ready, step.auxList);
        }

        const IntArray& bucket = graph.outgoing(current);
        for (int i = 0; i < bucket.size(); i = i + 1) {
            int edgeId = bucket.at(i);
            const Edge& e = graph.edge(edgeId);
            if (e.from != current) { continue; }
            int next = e.to;

            remaining[next] = remaining.at(next) - 1;

            AlgoStep& step = trace.begin(graph, StepKind::RELAX,
                graph.labelOf(next) + " is now waiting on "
                + TextUtil::fromInt(remaining.at(next)) + " job(s).");
            step.focusVertex = next;
            step.focusEdge = edgeId;
            step.edgeState[edgeId] = VisState::VISITED;
            step.auxValues.resize(n, 0);
            for (int v = 0; v < n; v = v + 1) { step.auxValues[v] = remaining.at(v); }

            if (remaining.at(next) == 0) {
                ready.enqueue(next);
                step.message = graph.labelOf(next)
                             + " has nothing left waiting on it. Add it to the ready queue.";
                step.vertexState[next] = VisState::FRONTIER;
            }
            snapshotQueueOrdering(ready, step.auxList);
        }
    }

    result.success = true;

    if (result.order.size() < n) {
        // Kahn's own output is the cycle test. Everything unplaced is waiting on something
        // else unplaced, which can only happen inside a directed cycle.
        result.hasCycle = true;
        result.value = result.order.size();
        result.summary = std::string("No valid order exists. Only ")
                       + TextUtil::fromInt(result.order.size()) + " of "
                       + TextUtil::fromInt(n)
                       + " jobs could be placed; the rest are waiting on each other, which "
                         "is a directed cycle.";

        AlgoStep& step = trace.begin(graph, StepKind::REPORT, result.summary);
        step.auxValues.resize(n, 0);
        for (int v = 0; v < n; v = v + 1) {
            step.auxValues[v] = remaining.at(v);
            if (remaining.at(v) > 0) {
                step.vertexState[v] = VisState::REJECTED;
                result.conflictPath.push(v);
            }
        }
        snapshotQueueOrdering(ready, step.auxList);
        return result;
    }

    result.value = result.order.size();
    std::string listing;
    for (int i = 0; i < result.order.size(); i = i + 1) {
        if (i > 0) { listing += " -> "; }
        listing += graph.labelOf(result.order.at(i));
    }
    result.summary = std::string("Valid schedule: ") + listing;

    AlgoStep& report = trace.begin(graph, StepKind::REPORT, result.summary);
    report.auxList.clear();
    for (int v = 0; v < n; v = v + 1) { report.vertexState[v] = VisState::ACCEPTED; }
    return result;
}

AlgoResult GraphAlgorithms::bipartiteCheck(const Graph& graph, AlgoTrace& trace) {
    AlgoResult result;
    result.reset(graph);

    int n = graph.vertexCount();
    result.isBipartite = true;

    IntQueue queue(n > 0 ? n : 1);

    {
        AlgoStep& step = trace.beginFresh(graph, StepKind::INIT,
            "Split the crew in two. Colour a district, colour everyone one street away the "
            "other colour, and look for a street whose two ends end up the same colour.");
        step.auxKind = AuxKind::COLOUR;
        step.auxName = "Queue";
        step.auxValues.resize(n, -1);
        step.auxValues.fill(-1);
    }

    for (int root = 0; root < n && result.isBipartite; root = root + 1) {
        if (result.colour.at(root) >= 0) { continue; }

        result.colour[root] = 0;
        queue.clear();
        queue.enqueue(root);

        {
            AlgoStep& step = trace.begin(graph, StepKind::SELECT,
                graph.labelOf(root) + " is uncoloured, so start a new group from it in "
                "colour A.");
            step.focusVertex = root;
            step.vertexState[root] = VisState::CURRENT;
            step.auxValues.resize(n, -1);
            for (int v = 0; v < n; v = v + 1) { step.auxValues[v] = result.colour.at(v); }
            snapshotQueueOrdering(queue, step.auxList);
        }

        while (!queue.isEmpty() && result.isBipartite) {
            int current = queue.dequeue();
            result.order.push(current);

            const IntArray& bucket = graph.outgoing(current);
            for (int i = 0; i < bucket.size() && result.isBipartite; i = i + 1) {
                int edgeId = bucket.at(i);
                int neighbour = graph.other(edgeId, current);
                if (neighbour == current) {
                    // A district joined to itself is an odd cycle of length one.
                    result.isBipartite = false;
                    result.conflictPath.push(current);
                    AlgoStep& step = trace.begin(graph, StepKind::REPORT,
                        graph.labelOf(current) + " is joined to itself, which cannot be "
                        "split across two groups.");
                    step.focusVertex = current;
                    step.focusEdge = edgeId;
                    step.edgeState[edgeId] = VisState::REJECTED;
                    break;
                }

                if (result.colour.at(neighbour) < 0) {
                    result.colour[neighbour] = 1 - result.colour.at(current);
                    result.parent[neighbour] = current;
                    result.parentEdge[neighbour] = edgeId;
                    queue.enqueue(neighbour);

                    AlgoStep& step = trace.begin(graph, StepKind::ACCEPT,
                        graph.labelOf(neighbour) + " takes colour "
                        + (result.colour.at(neighbour) == 0 ? "A" : "B")
                        + ", the opposite of " + graph.labelOf(current) + ".");
                    step.focusVertex = neighbour;
                    step.focusEdge = edgeId;
                    step.vertexState[neighbour] = VisState::FRONTIER;
                    step.edgeState[edgeId] = VisState::ACCEPTED;
                    step.auxValues.resize(n, -1);
                    for (int v = 0; v < n; v = v + 1) { step.auxValues[v] = result.colour.at(v); }
                    snapshotQueueOrdering(queue, step.auxList);

                } else if (result.colour.at(neighbour) == result.colour.at(current)) {
                    result.isBipartite = false;

                    // A same-colour street is always evidence of an odd cycle. Climb both
                    // ends up the BFS tree to their meeting point and report that cycle, so
                    // the claim is shown rather than asserted.
                    IntArray leftBranch;
                    IntArray rightBranch;
                    int a = current;
                    int b = neighbour;
                    while (a != b && a >= 0 && b >= 0) {
                        leftBranch.push(a);
                        rightBranch.push(b);
                        a = result.parent.at(a);
                        b = result.parent.at(b);
                    }
                    int meeting = (a >= 0) ? a : 0;
                    for (int k = 0; k < leftBranch.size(); k = k + 1) {
                        result.conflictPath.push(leftBranch.at(k));
                    }
                    result.conflictPath.push(meeting);
                    for (int k = rightBranch.size() - 1; k >= 0; k = k - 1) {
                        result.conflictPath.push(rightBranch.at(k));
                    }

                    AlgoStep& step = trace.begin(graph, StepKind::REPORT,
                        std::string("Conflict: ") + graph.labelOf(current) + " and "
                        + graph.labelOf(neighbour) + " are joined by a street but hold the "
                          "same colour. They sit on a cycle of odd length, so no two-way "
                          "split of the crew is possible.");
                    step.focusVertex = neighbour;
                    step.focusEdge = edgeId;
                    step.edgeState[edgeId] = VisState::REJECTED;
                    for (int k = 0; k < result.conflictPath.size(); k = k + 1) {
                        step.vertexState[result.conflictPath.at(k)] = VisState::REJECTED;
                    }
                    step.auxValues.resize(n, -1);
                    for (int v = 0; v < n; v = v + 1) { step.auxValues[v] = result.colour.at(v); }
                    break;
                }
            }

            if (result.isBipartite) {
                AlgoStep& done = trace.begin(graph, StepKind::FINISH,
                    graph.labelOf(current) + " is placed and all its streets check out.");
                done.focusVertex = current;
                done.vertexState[current] = VisState::VISITED;
                snapshotQueueOrdering(queue, done.auxList);
            }
        }
    }

    result.success = true;
    result.value = result.isBipartite ? 1 : 0;

    if (result.isBipartite) {
        int groupA = 0;
        int groupB = 0;
        for (int v = 0; v < n; v = v + 1) {
            if (result.colour.at(v) == 0) { groupA = groupA + 1; }
            else if (result.colour.at(v) == 1) { groupB = groupB + 1; }
        }
        result.summary = std::string("The crew splits cleanly: ")
                       + TextUtil::fromInt(groupA) + " in group A, "
                       + TextUtil::fromInt(groupB) + " in group B.";
        AlgoStep& report = trace.begin(graph, StepKind::REPORT, result.summary);
        report.auxList.clear();
        for (int v = 0; v < n; v = v + 1) { report.vertexState[v] = VisState::ACCEPTED; }
    } else {
        result.summary = "Not bipartite: an odd cycle makes a two-group split impossible.";
    }
    return result;
}

} // namespace vh
