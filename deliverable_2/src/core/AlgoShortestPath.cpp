#include "core/GraphAlgorithms.h"
#include "core/TextUtil.h"
#include "core/ds/MinHeap.h"

// Act 2 — Fastest Escape and Toll Trap.
//
// Two single-source shortest-path algorithms with deliberately different assumptions, which
// is the whole point of pairing them in one act:
//
//   Dijkstra      settles a vertex permanently the moment it comes off the heap. That is
//                 only sound when no edge can later reduce a settled distance, so every
//                 weight must be non-negative. Section 5.1 states this and the code enforces
//                 it rather than producing a quietly wrong answer.
//                 O((V + E) log V) with the binary heap in ds/MinHeap.h.
//
//   Bellman-Ford  never settles anything. It relaxes every edge V-1 times, which is enough
//                 because a shortest path has at most V-1 edges. That tolerance for negative
//                 weights costs O(V E), and it buys the one thing Dijkstra cannot do: a
//                 V-th pass that still improves something proves a negative cycle.

namespace vh {

AlgoResult GraphAlgorithms::dijkstra(const Graph& graph, int source, int target,
                                     AlgoTrace& trace) {
    AlgoResult result;
    result.reset(graph);

    int n = graph.vertexCount();
    if (n == 0 || source < 0 || source >= n) {
        result.summary = "Dijkstra needs a source district inside the graph.";
        return result;
    }

    // Refusing the input is the correct behaviour here. Dijkstra on a graph with a negative
    // street would return a confident, wrong answer, because a vertex it has already settled
    // could still be improved later.
    if (graph.hasNegativeWeight()) {
        result.success = false;
        result.summary = "This network has a negative travel cost. Dijkstra must not be used "
                         "on it; use Bellman-Ford instead.";
        AlgoStep& step = trace.beginFresh(graph, StepKind::REPORT, result.summary);
        step.focusVertex = source;
        for (int e = 0; e < graph.edgeCount(); e = e + 1) {
            if (graph.edge(e).weight < 0) { step.edgeState[e] = VisState::REJECTED; }
        }
        return result;
    }

    BoolArray settled;
    settled.resize(n, false);
    settled.fill(false);

    result.dist.fill(Graph::infinity());
    result.dist[source] = 0;

    MinHeap heap;
    heap.push(0, source, -1);

    {
        AlgoStep& step = trace.beginFresh(graph, StepKind::INIT,
            std::string("Start at ") + graph.labelOf(source)
            + " with distance 0; every other district starts at infinity.");
        step.focusVertex = source;
        step.vertexState[source] = VisState::FRONTIER;
        step.auxKind = AuxKind::DISTANCE;
        step.auxName = "Heap";
        step.auxValues = result.dist;
        step.auxList.push(source);
    }

    while (!heap.isEmpty()) {
        HeapEntry entry = heap.popMin();
        int current = entry.vertex;

        // Lazy deletion: an improved distance was pushed as a new entry, so a stale entry
        // for an already-settled vertex can surface. Skipping it is cheaper than maintaining
        // a decrease-key index, and it does not change the bound.
        if (settled.at(current)) { continue; }
        settled[current] = true;
        result.order.push(current);

        {
            AlgoStep& step = trace.begin(graph, StepKind::SELECT,
                std::string("Settle ") + graph.labelOf(current) + " at distance "
                + TextUtil::fromDistance(result.dist.at(current), Graph::infinity())
                + ". It is the smallest tentative distance left, and with no negative "
                  "streets nothing can improve it later.");
            step.focusVertex = current;
            step.vertexState[current] = VisState::CURRENT;
            step.auxValues = result.dist;
            step.auxList.clear();
            for (int i = 0; i < heap.size(); i = i + 1) { step.auxList.push(heap.peekAt(i).vertex); }
        }

        const IntArray& bucket = graph.outgoing(current);
        for (int i = 0; i < bucket.size(); i = i + 1) {
            int edgeId = bucket.at(i);
            const Edge& e = graph.edge(edgeId);
            int neighbour = graph.other(edgeId, current);
            if (e.directed && e.from != current) { continue; }   // a one-way street, wrong way

            long long through = result.dist.at(current) + e.weight;

            if (through < result.dist.at(neighbour)) {
                long long before = result.dist.at(neighbour);
                result.dist[neighbour] = through;
                result.parent[neighbour] = current;
                result.parentEdge[neighbour] = edgeId;
                heap.push(through, neighbour, edgeId);

                AlgoStep& step = trace.begin(graph, StepKind::RELAX,
                    std::string("Relax ") + graph.labelOf(current) + " -> "
                    + graph.labelOf(neighbour) + ": "
                    + TextUtil::fromDistance(before, Graph::infinity()) + " becomes "
                    + TextUtil::fromInt(through) + ".");
                step.focusVertex = neighbour;
                step.focusEdge = edgeId;
                if (step.vertexState.at(neighbour) != VisState::VISITED) {
                    step.vertexState[neighbour] = VisState::FRONTIER;
                }
                step.edgeState[edgeId] = VisState::FRONTIER;
                step.auxValues = result.dist;
                step.auxList.clear();
                for (int k = 0; k < heap.size(); k = k + 1) { step.auxList.push(heap.peekAt(k).vertex); }
            } else {
                AlgoStep& step = trace.begin(graph, StepKind::REJECT,
                    std::string("Going through ") + graph.labelOf(current) + " costs "
                    + TextUtil::fromDistance(through, Graph::infinity()) + ", no better than "
                    + graph.labelOf(neighbour) + "'s current "
                    + TextUtil::fromDistance(result.dist.at(neighbour), Graph::infinity())
                    + ". Keep the old route.");
                step.focusVertex = neighbour;
                step.focusEdge = edgeId;
                step.auxValues = result.dist;
            }
        }

        AlgoStep& done = trace.begin(graph, StepKind::FINISH,
            graph.labelOf(current) + " is settled for good.");
        done.focusVertex = current;
        done.vertexState[current] = VisState::VISITED;
    }

    result.success = true;

    if (target >= 0 && target < n) {
        if (result.dist.at(target) >= Graph::infinity()) {
            result.value = Graph::infinity();
            result.summary = std::string("No route reaches ") + graph.labelOf(target) + ".";
        } else {
            reconstructPath(graph, source, target, result);
            result.value = result.dist.at(target);
            result.summary = std::string("Cheapest escape ") + graph.labelOf(source) + " -> "
                           + graph.labelOf(target) + " costs "
                           + TextUtil::fromInt(result.value) + ".";
        }
    } else {
        result.value = 0;
        result.summary = std::string("Shortest distances from ") + graph.labelOf(source)
                       + " are settled.";
    }

    AlgoStep& report = trace.begin(graph, StepKind::REPORT, result.summary);
    report.auxValues = result.dist;
    report.auxList.clear();
    for (int i = 0; i < result.selectedEdges.size(); i = i + 1) {
        int edgeId = result.selectedEdges.at(i);
        report.edgeState[edgeId] = VisState::ACCEPTED;
        report.vertexState[graph.edge(edgeId).from] = VisState::ACCEPTED;
        report.vertexState[graph.edge(edgeId).to] = VisState::ACCEPTED;
    }
    return result;
}

AlgoResult GraphAlgorithms::bellmanFord(const Graph& graph, int source, int target,
                                        AlgoTrace& trace) {
    AlgoResult result;
    result.reset(graph);

    int n = graph.vertexCount();
    int m = graph.edgeCount();
    if (n == 0 || source < 0 || source >= n) {
        result.summary = "Bellman-Ford needs a source district inside the graph.";
        return result;
    }

    result.dist.fill(Graph::infinity());
    result.dist[source] = 0;

    {
        AlgoStep& step = trace.beginFresh(graph, StepKind::INIT,
            std::string("Start at ") + graph.labelOf(source)
            + ". Bellman-Ford relaxes every street " + TextUtil::fromInt(n - 1)
            + " times, because a shortest route can use at most " + TextUtil::fromInt(n - 1)
            + " streets. Negative tolls are allowed here.");
        step.focusVertex = source;
        step.vertexState[source] = VisState::FRONTIER;
        step.auxKind = AuxKind::DISTANCE;
        step.auxName = "Pass";
        step.auxValues = result.dist;
    }

    // V-1 passes. The early exit is not just an optimisation: a pass that changes nothing
    // means the distances have converged, and it is what lets the player see that the work
    // really is finished before the formal bound is reached.
    for (int pass = 1; pass <= n - 1; pass = pass + 1) {
        bool changed = false;

        AlgoStep& passStep = trace.begin(graph, StepKind::SELECT,
            std::string("Pass ") + TextUtil::fromInt(pass) + " of "
            + TextUtil::fromInt(n - 1) + ": relax every street once.");
        passStep.auxValues = result.dist;

        for (int edgeId = 0; edgeId < m; edgeId = edgeId + 1) {
            const Edge& e = graph.edge(edgeId);

            // A one-way street is relaxed in its own direction only; a two-way street is
            // relaxed in both, which is why a negative two-way street is itself a negative
            // cycle and the campaign's Bellman-Ford graphs are directed.
            for (int direction = 0; direction < 2; direction = direction + 1) {
                int u = (direction == 0) ? e.from : e.to;
                int v = (direction == 0) ? e.to : e.from;
                if (direction == 1 && e.directed) { continue; }
                if (result.dist.at(u) >= Graph::infinity()) { continue; }

                long long through = result.dist.at(u) + e.weight;
                if (through < result.dist.at(v)) {
                    long long before = result.dist.at(v);
                    result.dist[v] = through;
                    result.parent[v] = u;
                    result.parentEdge[v] = edgeId;
                    changed = true;

                    AlgoStep& step = trace.begin(graph, StepKind::RELAX,
                        std::string("Relax ") + graph.labelOf(u) + " -> " + graph.labelOf(v)
                        + " over toll " + TextUtil::fromInt(e.weight) + ": "
                        + TextUtil::fromDistance(before, Graph::infinity()) + " becomes "
                        + TextUtil::fromInt(through) + ".");
                    step.focusVertex = v;
                    step.focusEdge = edgeId;
                    step.vertexState[v] = VisState::FRONTIER;
                    step.edgeState[edgeId] = VisState::FRONTIER;
                    step.auxValues = result.dist;
                }
            }
        }

        if (!changed) {
            AlgoStep& step = trace.begin(graph, StepKind::FINISH,
                std::string("Pass ") + TextUtil::fromInt(pass)
                + " changed nothing, so the distances have converged and the remaining "
                  "passes cannot change them either.");
            step.auxValues = result.dist;
            break;
        }
    }

    // The V-th pass. Any further improvement means some route got cheaper by going round a
    // loop, which can only happen if that loop has negative total cost.
    int witness = -1;
    for (int edgeId = 0; edgeId < m && witness < 0; edgeId = edgeId + 1) {
        const Edge& e = graph.edge(edgeId);
        for (int direction = 0; direction < 2 && witness < 0; direction = direction + 1) {
            int u = (direction == 0) ? e.from : e.to;
            int v = (direction == 0) ? e.to : e.from;
            if (direction == 1 && e.directed) { continue; }
            if (result.dist.at(u) >= Graph::infinity()) { continue; }
            if (result.dist.at(u) + e.weight < result.dist.at(v)) {
                witness = v;
                result.parent[v] = u;
                result.parentEdge[v] = edgeId;
            }
        }
    }

    if (witness >= 0) {
        // Section 5.1: only a cycle reachable from the chosen source can be detected, and by
        // construction this one is, because dist[u] was finite. Step back V times from the
        // witness to land certainly inside the cycle, then walk once round it.
        result.hasNegativeCycle = true;
        int cursor = witness;
        for (int i = 0; i < n; i = i + 1) {
            if (result.parent.at(cursor) < 0) { break; }
            cursor = result.parent.at(cursor);
        }
        int cycleStart = cursor;
        result.conflictPath.push(cycleStart);
        int walker = result.parent.at(cycleStart);
        int guard = 0;
        while (walker >= 0 && walker != cycleStart && guard <= n + 1) {
            result.conflictPath.push(walker);
            walker = result.parent.at(walker);
            guard = guard + 1;
        }
        result.conflictPath.reverse();

        result.success = true;
        result.value = 0;
        result.summary = "A negative-cost loop reachable from the source makes the cheapest "
                         "route undefined: go round it again and the cost drops again.";

        AlgoStep& step = trace.begin(graph, StepKind::REPORT, result.summary);
        step.focusVertex = witness;
        for (int i = 0; i < result.conflictPath.size(); i = i + 1) {
            step.vertexState[result.conflictPath.at(i)] = VisState::REJECTED;
        }
        step.auxValues = result.dist;
        return result;
    }

    result.success = true;

    if (target >= 0 && target < n) {
        if (result.dist.at(target) >= Graph::infinity()) {
            result.value = Graph::infinity();
            result.summary = std::string("No route reaches ") + graph.labelOf(target) + ".";
        } else {
            reconstructPath(graph, source, target, result);
            result.value = result.dist.at(target);
            result.summary = std::string("Cheapest route ") + graph.labelOf(source) + " -> "
                           + graph.labelOf(target) + " costs "
                           + TextUtil::fromInt(result.value)
                           + ", with no negative loop reachable from the source.";
        }
    } else {
        result.value = 0;
        result.summary = "Distances converged and no reachable negative loop exists.";
    }

    AlgoStep& report = trace.begin(graph, StepKind::REPORT, result.summary);
    report.auxValues = result.dist;
    for (int i = 0; i < result.selectedEdges.size(); i = i + 1) {
        int edgeId = result.selectedEdges.at(i);
        report.edgeState[edgeId] = VisState::ACCEPTED;
        report.vertexState[graph.edge(edgeId).from] = VisState::ACCEPTED;
        report.vertexState[graph.edge(edgeId).to] = VisState::ACCEPTED;
    }
    return result;
}

} // namespace vh
