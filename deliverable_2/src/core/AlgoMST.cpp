#include "core/GraphAlgorithms.h"
#include "core/TextUtil.h"
#include "core/ds/UnionFind.h"
#include "core/ds/MinHeap.h"

// Act 3 — Build the Tunnel and Power the District.
//
// Two routes to the same object. A minimum spanning tree is defined for a connected,
// undirected, weighted graph; on a disconnected graph the honest answer is a minimum
// spanning forest, and both implementations here say so rather than pretending.
//
//   Kruskal  sorts all edges once and walks the sorted list, taking an edge whenever its
//            endpoints are in different components. Union-Find answers that question in
//            near-constant amortised time, so the sort dominates: O(E log E).
//
//   Prim     grows one tree outward from a start district, always taking the cheapest
//            street that crosses from inside the tree to outside. The binary heap holds the
//            crossing candidates: O(E log V).
//
// Both are correct for the same underlying reason — the cut property: for any way of
// splitting the districts into two groups, the cheapest street crossing the split is safe
// to take. Kruskal applies it to the split induced by the components it has built so far;
// Prim applies it to the split between the tree and everything else.

namespace vh {

AlgoResult GraphAlgorithms::kruskal(const Graph& graph, AlgoTrace& trace) {
    AlgoResult result;
    result.reset(graph);

    int n = graph.vertexCount();
    int m = graph.edgeCount();

    IntArray order;
    for (int e = 0; e < m; e = e + 1) { order.push(e); }
    sortEdgeIdsByWeight(graph, order);

    UnionFind sets(n);

    {
        std::string listing;
        for (int i = 0; i < order.size(); i = i + 1) {
            const Edge& e = graph.edge(order.at(i));
            if (i > 0) { listing += ", "; }
            listing += graph.labelOf(e.from) + "-" + graph.labelOf(e.to) + "("
                     + TextUtil::fromInt(e.weight) + ")";
        }
        AlgoStep& step = trace.beginFresh(graph, StepKind::INIT,
            std::string("Sort every street into nondecreasing cost order, then walk the "
                        "list once: ") + listing);
        step.auxKind = AuxKind::COMPONENT;
        step.auxName = "Sorted edges";
        step.auxValues.resize(n, 0);
        for (int v = 0; v < n; v = v + 1) { step.auxValues[v] = v; }
        step.auxList = order;
    }

    for (int i = 0; i < order.size(); i = i + 1) {
        int edgeId = order.at(i);
        const Edge& e = graph.edge(edgeId);

        {
            AlgoStep& step = trace.begin(graph, StepKind::EXAMINE,
                std::string("Consider ") + graph.labelOf(e.from) + " - " + graph.labelOf(e.to)
                + " at cost " + TextUtil::fromInt(e.weight)
                + ". Are its ends already in the same component?");
            step.focusEdge = edgeId;
            step.edgeState[edgeId] = VisState::CURRENT;
        }

        if (e.from == e.to) {
            AlgoStep& step = trace.begin(graph, StepKind::REJECT,
                "A street that returns to its own district is a cycle by itself. Reject.");
            step.focusEdge = edgeId;
            step.edgeState[edgeId] = VisState::REJECTED;
            continue;
        }

        if (sets.unite(e.from, e.to)) {
            result.selectedEdges.push(edgeId);
            result.value = result.value + e.weight;

            AlgoStep& step = trace.begin(graph, StepKind::ACCEPT,
                std::string("Different components, so taking this street cannot close a "
                            "cycle. Accept it; tunnel cost so far ")
                + TextUtil::fromInt(result.value) + ".");
            step.focusEdge = edgeId;
            step.edgeState[edgeId] = VisState::ACCEPTED;
            step.vertexState[e.from] = VisState::ACCEPTED;
            step.vertexState[e.to] = VisState::ACCEPTED;
            step.runningValue = result.value;
            step.auxValues.resize(n, 0);
            for (int v = 0; v < n; v = v + 1) { step.auxValues[v] = sets.find(v); }
        } else {
            AlgoStep& step = trace.begin(graph, StepKind::REJECT,
                std::string("Both ends are already joined, so this street would close a "
                            "cycle. Reject it — and note it is rejected for being "
                            "redundant, not for being expensive."));
            step.focusEdge = edgeId;
            step.edgeState[edgeId] = VisState::REJECTED;
        }

        // Once V-1 streets are in, the tree spans every district and nothing later in the
        // sorted list can improve it.
        if (result.selectedEdges.size() == n - 1) {
            trace.begin(graph, StepKind::FINISH,
                std::string("That is ") + TextUtil::fromInt(n - 1)
                + " streets for " + TextUtil::fromInt(n)
                + " districts — the tree already spans the city, so the rest of the sorted "
                  "list cannot help.");
            break;
        }
    }

    for (int v = 0; v < n; v = v + 1) { result.component[v] = sets.find(v); }
    result.componentCount = sets.componentCount();
    result.isConnected = (result.componentCount == 1);
    result.success = true;

    if (result.isConnected) {
        result.summary = std::string("Minimum spanning tree: ")
                       + TextUtil::fromInt(result.selectedEdges.size())
                       + " streets, total cost " + TextUtil::fromInt(result.value) + ".";
    } else {
        result.summary = std::string("The city is not connected, so no spanning tree exists. "
                                     "The result is a minimum spanning forest of ")
                       + TextUtil::fromInt(result.componentCount) + " trees, total cost "
                       + TextUtil::fromInt(result.value) + ".";
    }

    AlgoStep& report = trace.begin(graph, StepKind::REPORT, result.summary);
    report.runningValue = result.value;
    for (int i = 0; i < result.selectedEdges.size(); i = i + 1) {
        report.edgeState[result.selectedEdges.at(i)] = VisState::ACCEPTED;
    }
    return result;
}

AlgoResult GraphAlgorithms::prim(const Graph& graph, int start, AlgoTrace& trace) {
    AlgoResult result;
    result.reset(graph);

    int n = graph.vertexCount();
    if (n == 0 || start < 0 || start >= n) {
        result.summary = "Prim needs a start district inside the graph.";
        return result;
    }

    BoolArray inTree;
    inTree.resize(n, false);
    inTree.fill(false);

    // best[v] is the cheapest known street crossing from the tree to v. It is kept only for
    // display; the heap is what drives the choice.
    LongArray best;
    best.resize(n, 0);
    best.fill(Graph::infinity());
    best[start] = 0;

    MinHeap heap;
    heap.push(0, start, -1);

    {
        AlgoStep& step = trace.beginFresh(graph, StepKind::INIT,
            std::string("Grow the network outward from ") + graph.labelOf(start)
            + ", always taking the cheapest street that crosses from inside the tree to "
              "a district still outside it.");
        step.focusVertex = start;
        step.vertexState[start] = VisState::FRONTIER;
        step.auxKind = AuxKind::KEY;
        step.auxName = "Crossing edges";
        step.auxValues = best;
        step.auxList.push(start);
    }

    while (!heap.isEmpty()) {
        HeapEntry entry = heap.popMin();
        int current = entry.vertex;
        if (inTree.at(current)) { continue; }   // a stale crossing candidate; skip it

        inTree[current] = true;
        result.order.push(current);

        if (entry.edge >= 0) {
            result.selectedEdges.push(entry.edge);
            result.value = result.value + graph.edge(entry.edge).weight;
            result.parentEdge[current] = entry.edge;
            result.parent[current] = graph.other(entry.edge, current);
        }

        {
            AlgoStep& step = trace.begin(graph, StepKind::ACCEPT,
                entry.edge < 0
                  ? (std::string("Start the tree at ") + graph.labelOf(current) + ".")
                  : (std::string("Cheapest crossing street is ")
                     + graph.labelOf(result.parent.at(current)) + " - "
                     + graph.labelOf(current) + " at cost "
                     + TextUtil::fromInt(graph.edge(entry.edge).weight)
                     + ". Take it; tree cost so far " + TextUtil::fromInt(result.value) + "."));
            step.focusVertex = current;
            step.focusEdge = entry.edge;
            step.vertexState[current] = VisState::ACCEPTED;
            if (entry.edge >= 0) { step.edgeState[entry.edge] = VisState::ACCEPTED; }
            step.runningValue = result.value;
            step.auxValues = best;
            step.auxList.clear();
            for (int k = 0; k < heap.size(); k = k + 1) { step.auxList.push(heap.peekAt(k).vertex); }
        }

        const IntArray& bucket = graph.outgoing(current);
        for (int i = 0; i < bucket.size(); i = i + 1) {
            int edgeId = bucket.at(i);
            const Edge& e = graph.edge(edgeId);
            int neighbour = graph.other(edgeId, current);
            if (neighbour == current) { continue; }        // self-loop crosses nothing
            if (inTree.at(neighbour)) { continue; }        // both ends inside: not a crossing

            if (e.weight < best.at(neighbour)) {
                best[neighbour] = e.weight;
                heap.push(e.weight, neighbour, edgeId);

                AlgoStep& step = trace.begin(graph, StepKind::RELAX,
                    graph.labelOf(neighbour) + " can now be reached for "
                    + TextUtil::fromInt(e.weight) + ", cheaper than before. Offer that street "
                    "as a crossing candidate.");
                step.focusVertex = neighbour;
                step.focusEdge = edgeId;
                step.vertexState[neighbour] = VisState::FRONTIER;
                if (step.edgeState.at(edgeId) == VisState::UNUSED) {
                    step.edgeState[edgeId] = VisState::FRONTIER;
                }
                step.auxValues = best;
                step.auxList.clear();
                for (int k = 0; k < heap.size(); k = k + 1) { step.auxList.push(heap.peekAt(k).vertex); }
            }
        }
    }

    result.success = true;
    result.isConnected = (result.order.size() == n);

    if (result.isConnected) {
        result.summary = std::string("Minimum spanning tree from ") + graph.labelOf(start)
                       + ": " + TextUtil::fromInt(result.selectedEdges.size())
                       + " streets, total cost " + TextUtil::fromInt(result.value) + ".";
    } else {
        // Prim can only grow inside one component, so this is exactly the disconnected case
        // Section 5 asks to be reported.
        result.summary = std::string("No spanning tree exists: Prim reached only ")
                       + TextUtil::fromInt(result.order.size()) + " of "
                       + TextUtil::fromInt(n)
                       + " districts, so the city is disconnected. The tree shown spans the "
                         "component containing " + graph.labelOf(start) + ", at cost "
                       + TextUtil::fromInt(result.value) + ".";
    }

    AlgoStep& report = trace.begin(graph, StepKind::REPORT, result.summary);
    report.runningValue = result.value;
    report.auxValues = best;
    report.auxList.clear();
    for (int i = 0; i < result.selectedEdges.size(); i = i + 1) {
        report.edgeState[result.selectedEdges.at(i)] = VisState::ACCEPTED;
    }
    return result;
}

} // namespace vh
