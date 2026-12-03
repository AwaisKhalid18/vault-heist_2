#include "core/GraphAlgorithms.h"
#include "core/TextUtil.h"
#include "core/ds/IntQueue.h"

// Act 5.2 — Escape Capacity.
//
// Edmonds-Karp: the Ford-Fulkerson method with the augmenting path chosen by breadth-first
// search, so the path taken is always one with the fewest streets. That choice is what
// bounds the work at O(V E^2) instead of leaving it dependent on the capacity values.
//
// The residual network is the whole trick, and it is not stored as a second graph here.
// Each street carries a capacity and the flow pushed along it, and that pair gives both
// residual directions:
//
//     forward residual   capacity - flow     how much more can be sent along the street
//     reverse residual   flow                how much already sent can be taken back
//
// The reverse direction is not bookkeeping — it is what makes the method correct. Sending
// flow down a reverse residual edge cancels an earlier commitment, which is how a greedy
// first choice that turns out to be wrong gets undone without any backtracking.
//
// When no augmenting path remains, the districts still reachable from the vault in the
// residual network form one side of a minimum cut. Every street crossing from that side to
// the other must be full, and their total capacity equals the flow — the max-flow
// min-cut equality the mission asks the player to verify.

namespace vh {

AlgoResult GraphAlgorithms::edmondsKarp(const Graph& graph, int source, int sink,
                                        AlgoTrace& trace) {
    AlgoResult result;
    result.reset(graph);

    int n = graph.vertexCount();
    int m = graph.edgeCount();
    if (n == 0 || source < 0 || source >= n || sink < 0 || sink >= n || source == sink) {
        result.summary = "Maximum flow needs a distinct source and sink inside the graph.";
        return result;
    }

    LongArray flow;
    flow.resize(m, 0);
    flow.fill(0);

    {
        AlgoStep& step = trace.beginFresh(graph, StepKind::INIT,
            std::string("Push escape traffic from ") + graph.labelOf(source) + " to "
            + graph.labelOf(sink)
            + ". Every street starts empty; residual capacity is what is still free.");
        step.focusVertex = source;
        step.vertexState[source] = VisState::CURRENT;
        step.vertexState[sink] = VisState::FRONTIER;
        step.auxKind = AuxKind::RESIDUAL;
        step.auxName = "BFS queue";
        step.auxValues.resize(m, 0);
        for (int e = 0; e < m; e = e + 1) { step.auxValues[e] = graph.edge(e).capacity; }
    }

    int augmentations = 0;

    while (true) {
        // One breadth-first search over the residual network. BFS, rather than any path,
        // is what makes this Edmonds-Karp.
        IntArray cameByEdge;
        BoolArray usedForward;
        BoolArray seen;
        cameByEdge.resize(n, -1); cameByEdge.fill(-1);
        usedForward.resize(n, true); usedForward.fill(true);
        seen.resize(n, false); seen.fill(false);

        IntQueue queue(n);
        seen[source] = true;
        queue.enqueue(source);

        while (!queue.isEmpty() && !seen.at(sink)) {
            int current = queue.dequeue();

            // Streets leaving this district with room left.
            const IntArray& out = graph.outgoing(current);
            for (int i = 0; i < out.size(); i = i + 1) {
                int edgeId = out.at(i);
                const Edge& e = graph.edge(edgeId);
                if (e.from != current) { continue; }
                int next = e.to;
                if (seen.at(next)) { continue; }
                if (e.capacity - flow.at(edgeId) <= 0) { continue; }
                seen[next] = true;
                cameByEdge[next] = edgeId;
                usedForward[next] = true;
                queue.enqueue(next);
            }

            // Streets arriving at this district that already carry flow: that flow can be
            // taken back, which is the reverse residual edge.
            const IntArray& in = graph.incoming(current);
            for (int i = 0; i < in.size(); i = i + 1) {
                int edgeId = in.at(i);
                const Edge& e = graph.edge(edgeId);
                if (e.to != current) { continue; }
                int previous = e.from;
                if (seen.at(previous)) { continue; }
                if (flow.at(edgeId) <= 0) { continue; }
                seen[previous] = true;
                cameByEdge[previous] = edgeId;
                usedForward[previous] = false;
                queue.enqueue(previous);
            }
        }

        if (!seen.at(sink)) {
            AlgoStep& step = trace.begin(graph, StepKind::FINISH,
                "No route from the vault to the airfield has any capacity left. The flow is "
                "maximum.");
            step.auxValues.resize(m, 0);
            for (int e = 0; e < m; e = e + 1) {
                step.auxValues[e] = graph.edge(e).capacity - flow.at(e);
            }
            step.auxList.clear();
            break;
        }

        // The bottleneck: the augmenting path can carry no more than its tightest street.
        long long bottleneck = Graph::infinity();
        int cursor = sink;
        while (cursor != source) {
            int edgeId = cameByEdge.at(cursor);
            const Edge& e = graph.edge(edgeId);
            long long room = usedForward.at(cursor)
                           ? (e.capacity - flow.at(edgeId))
                           : flow.at(edgeId);
            if (room < bottleneck) { bottleneck = room; }
            cursor = usedForward.at(cursor) ? e.from : e.to;
        }

        IntArray pathEdges;
        std::string pathText = graph.labelOf(sink);
        cursor = sink;
        while (cursor != source) {
            int edgeId = cameByEdge.at(cursor);
            const Edge& e = graph.edge(edgeId);
            pathEdges.push(edgeId);
            if (usedForward.at(cursor)) {
                flow[edgeId] = flow.at(edgeId) + bottleneck;
                cursor = e.from;
            } else {
                // Cancelling an earlier commitment rather than sending anything new.
                flow[edgeId] = flow.at(edgeId) - bottleneck;
                cursor = e.to;
            }
            pathText = graph.labelOf(cursor) + " -> " + pathText;
        }
        pathEdges.reverse();

        result.value = result.value + bottleneck;
        augmentations = augmentations + 1;

        AlgoStep& step = trace.begin(graph, StepKind::ACCEPT,
            std::string("Augmenting path ") + TextUtil::fromInt(augmentations) + ": "
            + pathText + ". Its tightest street allows "
            + TextUtil::fromInt(bottleneck) + ", so push that much. Total flow is now "
            + TextUtil::fromInt(result.value) + ".");
        step.focusVertex = sink;
        step.runningValue = result.value;
        step.edgeState.fill(VisState::UNUSED);
        step.vertexState.fill(VisState::UNUSED);
        for (int i = 0; i < pathEdges.size(); i = i + 1) {
            int edgeId = pathEdges.at(i);
            step.edgeState[edgeId] = VisState::ACCEPTED;
            step.vertexState[graph.edge(edgeId).from] = VisState::VISITED;
            step.vertexState[graph.edge(edgeId).to] = VisState::VISITED;
        }
        step.vertexState[source] = VisState::CURRENT;
        step.vertexState[sink] = VisState::CURRENT;
        step.auxValues.resize(m, 0);
        for (int e = 0; e < m; e = e + 1) {
            step.auxValues[e] = graph.edge(e).capacity - flow.at(e);
        }
        step.auxList = pathEdges;
        result.selectedEdges = pathEdges;
    }

    for (int e = 0; e < m; e = e + 1) { result.edgeFlow[e] = flow.at(e); }

    // The minimum cut. Whatever is still reachable from the vault once no augmenting path
    // remains is the source side; everything else is the sink side.
    {
        BoolArray reachable;
        reachable.resize(n, false);
        reachable.fill(false);
        IntQueue queue(n);
        reachable[source] = true;
        queue.enqueue(source);
        while (!queue.isEmpty()) {
            int current = queue.dequeue();
            const IntArray& out = graph.outgoing(current);
            for (int i = 0; i < out.size(); i = i + 1) {
                int edgeId = out.at(i);
                const Edge& e = graph.edge(edgeId);
                if (e.from != current) { continue; }
                if (e.capacity - flow.at(edgeId) <= 0) { continue; }
                if (reachable.at(e.to)) { continue; }
                reachable[e.to] = true;
                queue.enqueue(e.to);
            }
            const IntArray& in = graph.incoming(current);
            for (int i = 0; i < in.size(); i = i + 1) {
                int edgeId = in.at(i);
                const Edge& e = graph.edge(edgeId);
                if (e.to != current) { continue; }
                if (flow.at(edgeId) <= 0) { continue; }
                if (reachable.at(e.from)) { continue; }
                reachable[e.from] = true;
                queue.enqueue(e.from);
            }
        }

        long long cutCapacity = 0;
        for (int v = 0; v < n; v = v + 1) { result.sourceSide[v] = reachable.at(v) ? 1 : 0; }
        for (int e = 0; e < m; e = e + 1) {
            const Edge& edge = graph.edge(e);
            if (reachable.at(edge.from) && !reachable.at(edge.to)) {
                result.minCutEdges.push(e);
                cutCapacity = cutCapacity + edge.capacity;
            }
        }

        result.success = true;
        result.summary = std::string("Maximum escape capacity is ")
                       + TextUtil::fromInt(result.value) + " after "
                       + TextUtil::fromInt(augmentations)
                       + " augmenting path(s). The minimum cut uses "
                       + TextUtil::fromInt(result.minCutEdges.size())
                       + " street(s) with total capacity " + TextUtil::fromInt(cutCapacity)
                       + ", which matches the flow.";

        AlgoStep& report = trace.begin(graph, StepKind::REPORT, result.summary);
        report.vertexState.fill(VisState::UNUSED);
        report.edgeState.fill(VisState::UNUSED);
        for (int v = 0; v < n; v = v + 1) {
            report.vertexState[v] = reachable.at(v) ? VisState::VISITED : VisState::FRONTIER;
        }
        for (int i = 0; i < result.minCutEdges.size(); i = i + 1) {
            report.edgeState[result.minCutEdges.at(i)] = VisState::REJECTED;
        }
        for (int e = 0; e < m; e = e + 1) {
            if (flow.at(e) > 0 && report.edgeState.at(e) == VisState::UNUSED) {
                report.edgeState[e] = VisState::ACCEPTED;
            }
        }
        report.auxValues.resize(m, 0);
        // Residual capacity, the same quantity every other step in this trace carries.
        // The flow itself is in result.edgeFlow, so nothing is lost by keeping one meaning
        // for the table: a panel reading auxValues never has to ask which step it is on.
        for (int e = 0; e < m; e = e + 1) {
            report.auxValues[e] = graph.edge(e).capacity - flow.at(e);
        }
        report.auxList = result.minCutEdges;
        report.runningValue = result.value;
    }

    return result;
}

} // namespace vh
