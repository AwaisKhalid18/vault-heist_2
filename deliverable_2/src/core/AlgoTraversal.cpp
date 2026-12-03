#include "core/GraphAlgorithms.h"
#include "core/TextUtil.h"
#include "core/ds/IntQueue.h"
#include "core/ds/IntStack.h"

// Act 1 — Scout the Districts.
//
// Breadth-first and depth-first search, the connected-component sweep built on BFS, and
// undirected cycle detection built on DFS. All four are O(V + E): each vertex is taken off
// its container once and each edge is inspected once from each endpoint it is listed under.

namespace vh {

// Copies a queue into a step's display list without consuming it, so the panel can show the
// frontier in order.
static void snapshotQueue(const IntQueue& queue, IntArray& out) {
    out.clear();
    for (int i = 0; i < queue.size(); i = i + 1) { out.push(queue.peekAt(i)); }
}

static void snapshotStack(const IntStack& stack, IntArray& out) {
    out.clear();
    for (int i = 0; i < stack.size(); i = i + 1) { out.push(stack.peekAt(i)); }
}

AlgoResult GraphAlgorithms::bfs(const Graph& graph, int source, AlgoTrace& trace) {
    AlgoResult result;
    result.reset(graph);

    int n = graph.vertexCount();
    if (n == 0 || source < 0 || source >= n) {
        result.summary = "BFS needs a source district inside the graph.";
        return result;
    }

    BoolArray visited;
    visited.resize(n, false);
    visited.fill(false);

    IntQueue queue(n);

    // BFS measures distance in edges, not in travel cost. That is only a shortest path when
    // the streets are treated as unweighted, which is the condition Section 5.1 states.
    result.dist.fill(Graph::infinity());
    result.dist[source] = 0;
    visited[source] = true;
    queue.enqueue(source);

    {
        AlgoStep& step = trace.beginFresh(graph, StepKind::INIT,
            std::string("Start BFS at ") + graph.labelOf(source)
            + ". Distances count streets crossed, not travel cost.");
        step.focusVertex = source;
        step.vertexState[source] = VisState::FRONTIER;
        step.auxKind = AuxKind::QUEUE;
        step.auxName = "Queue";
        step.auxValues = result.dist;
        snapshotQueue(queue, step.auxList);
    }

    while (!queue.isEmpty()) {
        int current = queue.dequeue();
        result.order.push(current);

        {
            AlgoStep& step = trace.begin(graph, StepKind::SELECT,
                std::string("Dequeue ") + graph.labelOf(current)
                + " at distance " + TextUtil::fromInt(result.dist.at(current))
                + ". It is the oldest district on the frontier, so BFS settles it next.");
            step.focusVertex = current;
            step.vertexState[current] = VisState::CURRENT;
            snapshotQueue(queue, step.auxList);
            step.auxValues = result.dist;
        }

        const IntArray& bucket = graph.outgoing(current);
        for (int i = 0; i < bucket.size(); i = i + 1) {
            int edgeId = bucket.at(i);
            int neighbour = graph.other(edgeId, current);

            if (!visited.at(neighbour)) {
                visited[neighbour] = true;
                result.dist[neighbour] = result.dist.at(current) + 1;
                result.parent[neighbour] = current;
                result.parentEdge[neighbour] = edgeId;
                queue.enqueue(neighbour);

                AlgoStep& step = trace.begin(graph, StepKind::ACCEPT,
                    std::string("Discover ") + graph.labelOf(neighbour) + " from "
                    + graph.labelOf(current) + " at distance "
                    + TextUtil::fromInt(result.dist.at(neighbour))
                    + ". Enqueue it; this street becomes its parent link.");
                step.focusVertex = neighbour;
                step.focusEdge = edgeId;
                step.vertexState[neighbour] = VisState::FRONTIER;
                step.edgeState[edgeId] = VisState::ACCEPTED;
                step.auxValues = result.dist;
                snapshotQueue(queue, step.auxList);
            } else {
                AlgoStep& step = trace.begin(graph, StepKind::REJECT,
                    std::string("Street to ") + graph.labelOf(neighbour)
                    + " leads somewhere already discovered, so BFS ignores it. "
                      "This is why every reachable district is visited exactly once.");
                step.focusVertex = neighbour;
                step.focusEdge = edgeId;
                if (step.edgeState.at(edgeId) == VisState::UNUSED) {
                    step.edgeState[edgeId] = VisState::REJECTED;
                }
                snapshotQueue(queue, step.auxList);
            }
        }

        AlgoStep& done = trace.begin(graph, StepKind::FINISH,
            graph.labelOf(current) + " is fully explored.");
        done.focusVertex = current;
        done.vertexState[current] = VisState::VISITED;
        snapshotQueue(queue, done.auxList);
    }

    result.success = true;
    result.isConnected = (result.order.size() == n);
    result.value = result.order.size();
    result.summary = std::string("BFS from ") + graph.labelOf(source) + " reached "
                   + TextUtil::fromInt(result.order.size()) + " of "
                   + TextUtil::fromInt(n) + " districts.";

    AlgoStep& report = trace.begin(graph, StepKind::REPORT, result.summary);
    report.auxValues = result.dist;
    report.auxList.clear();
    return result;
}

AlgoResult GraphAlgorithms::dfs(const Graph& graph, int source, AlgoTrace& trace) {
    AlgoResult result;
    result.reset(graph);

    int n = graph.vertexCount();
    if (n == 0 || source < 0 || source >= n) {
        result.summary = "DFS needs a source district inside the graph.";
        return result;
    }

    BoolArray visited;
    visited.resize(n, false);
    visited.fill(false);

    // An explicit stack rather than recursion: the player is asked to watch the stack, so
    // the stack has to be a thing the program owns and can show.
    DynArray<Frame> frames;
    IntStack display;

    visited[source] = true;
    result.dist[source] = 0;
    result.order.push(source);
    frames.push(Frame(source, -1));
    display.push(source);

    {
        AlgoStep& step = trace.beginFresh(graph, StepKind::INIT,
            std::string("Start DFS at ") + graph.labelOf(source)
            + ". DFS pushes a district, then dives as deep as it can before backing up.");
        step.focusVertex = source;
        step.vertexState[source] = VisState::CURRENT;
        step.auxKind = AuxKind::STACK;
        step.auxName = "Stack";
        snapshotStack(display, step.auxList);
    }

    while (frames.size() > 0) {
        Frame& frame = frames[frames.size() - 1];
        const IntArray& bucket = graph.outgoing(frame.vertex);

        if (frame.nextIndex < bucket.size()) {
            int edgeId = bucket.at(frame.nextIndex);
            frame.nextIndex = frame.nextIndex + 1;
            int neighbour = graph.other(edgeId, frame.vertex);
            int from = frame.vertex;

            if (!visited.at(neighbour)) {
                visited[neighbour] = true;
                result.parent[neighbour] = from;
                result.parentEdge[neighbour] = edgeId;
                result.dist[neighbour] = result.dist.at(from) + 1;
                result.order.push(neighbour);
                frames.push(Frame(neighbour, edgeId));
                display.push(neighbour);

                AlgoStep& step = trace.begin(graph, StepKind::SELECT,
                    std::string("Push ") + graph.labelOf(neighbour) + ". DFS goes deeper from "
                    + graph.labelOf(from) + " rather than finishing its other streets first.");
                step.focusVertex = neighbour;
                step.focusEdge = edgeId;
                step.vertexState[from] = VisState::VISITED;
                step.vertexState[neighbour] = VisState::CURRENT;
                step.edgeState[edgeId] = VisState::ACCEPTED;
                snapshotStack(display, step.auxList);
            } else {
                AlgoStep& step = trace.begin(graph, StepKind::REJECT,
                    graph.labelOf(neighbour) + " is already on or off the stack, so this "
                    "street is not a tree edge.");
                step.focusVertex = neighbour;
                step.focusEdge = edgeId;
                if (step.edgeState.at(edgeId) == VisState::UNUSED) {
                    step.edgeState[edgeId] = VisState::REJECTED;
                }
                snapshotStack(display, step.auxList);
            }
        } else {
            int finished = frame.vertex;
            frames.pop();
            display.pop();

            AlgoStep& step = trace.begin(graph, StepKind::FINISH,
                std::string("Pop ") + graph.labelOf(finished)
                + ". Every street out of it has been looked at, so DFS backtracks.");
            step.focusVertex = finished;
            step.vertexState[finished] = VisState::VISITED;
            if (display.size() > 0) { step.vertexState[display.top()] = VisState::CURRENT; }
            snapshotStack(display, step.auxList);
        }
    }

    result.success = true;
    result.isConnected = (result.order.size() == n);
    result.value = result.order.size();
    result.summary = std::string("DFS from ") + graph.labelOf(source) + " reached "
                   + TextUtil::fromInt(result.order.size()) + " of "
                   + TextUtil::fromInt(n) + " districts.";

    AlgoStep& report = trace.begin(graph, StepKind::REPORT, result.summary);
    report.auxList.clear();
    return result;
}

AlgoResult GraphAlgorithms::connectedComponents(const Graph& graph, AlgoTrace& trace) {
    AlgoResult result;
    result.reset(graph);

    int n = graph.vertexCount();
    IntQueue queue(n > 0 ? n : 1);
    int componentId = 0;

    {
        AlgoStep& step = trace.beginFresh(graph, StepKind::INIT,
            "Sweep every district. Each unassigned one starts a new component, and a BFS "
            "from it collects everything reachable.");
        step.auxKind = AuxKind::COMPONENT;
        step.auxName = "Queue";
        step.auxValues.resize(n, -1);
        step.auxValues.fill(-1);
    }

    for (int start = 0; start < n; start = start + 1) {
        if (result.component.at(start) >= 0) { continue; }

        result.component[start] = componentId;
        queue.clear();
        queue.enqueue(start);

        {
            AlgoStep& step = trace.begin(graph, StepKind::SELECT,
                graph.labelOf(start) + " has no component yet, so it opens component "
                + TextUtil::fromInt(componentId) + ".");
            step.focusVertex = start;
            step.vertexState[start] = VisState::CURRENT;
            snapshotQueue(queue, step.auxList);
        }

        while (!queue.isEmpty()) {
            int current = queue.dequeue();
            result.order.push(current);

            const IntArray& bucket = graph.outgoing(current);
            for (int i = 0; i < bucket.size(); i = i + 1) {
                int edgeId = bucket.at(i);
                int neighbour = graph.other(edgeId, current);
                if (result.component.at(neighbour) >= 0) { continue; }

                result.component[neighbour] = componentId;
                result.parent[neighbour] = current;
                result.parentEdge[neighbour] = edgeId;
                queue.enqueue(neighbour);

                AlgoStep& step = trace.begin(graph, StepKind::ACCEPT,
                    graph.labelOf(neighbour) + " joins component "
                    + TextUtil::fromInt(componentId) + " through "
                    + graph.labelOf(current) + ".");
                step.focusVertex = neighbour;
                step.focusEdge = edgeId;
                step.vertexState[neighbour] = VisState::VISITED;
                step.edgeState[edgeId] = VisState::ACCEPTED;
                snapshotQueue(queue, step.auxList);
            }

            AlgoStep& done = trace.begin(graph, StepKind::FINISH,
                graph.labelOf(current) + " is settled in component "
                + TextUtil::fromInt(componentId) + ".");
            done.focusVertex = current;
            done.vertexState[current] = VisState::VISITED;
            snapshotQueue(queue, done.auxList);
        }

        componentId = componentId + 1;
    }

    result.success = true;
    result.componentCount = componentId;
    result.isConnected = (componentId <= 1);
    result.value = componentId;
    result.summary = std::string("The city falls into ") + TextUtil::fromInt(componentId)
                   + (componentId == 1 ? " connected component." : " connected components.");

    AlgoStep& report = trace.begin(graph, StepKind::REPORT, result.summary);
    report.auxValues.resize(n, -1);
    for (int v = 0; v < n; v = v + 1) { report.auxValues[v] = result.component.at(v); }
    report.auxList.clear();
    return result;
}

AlgoResult GraphAlgorithms::detectUndirectedCycle(const Graph& graph, AlgoTrace& trace) {
    AlgoResult result;
    result.reset(graph);

    int n = graph.vertexCount();
    BoolArray visited;
    visited.resize(n, false);
    visited.fill(false);

    {
        AlgoStep& step = trace.beginFresh(graph, StepKind::INIT,
            "Run DFS over the whole city. A street that reaches an already-visited district "
            "and is not the street we arrived on closes a cycle.");
        step.auxKind = AuxKind::STACK;
        step.auxName = "Stack";
    }

    for (int root = 0; root < n && !result.hasCycle; root = root + 1) {
        if (visited.at(root)) { continue; }

        DynArray<Frame> frames;
        IntStack display;
        visited[root] = true;
        frames.push(Frame(root, -1));
        display.push(root);
        result.order.push(root);

        while (frames.size() > 0 && !result.hasCycle) {
            Frame& frame = frames[frames.size() - 1];
            const IntArray& bucket = graph.outgoing(frame.vertex);

            if (frame.nextIndex >= bucket.size()) {
                int finished = frame.vertex;
                frames.pop();
                display.pop();
                AlgoStep& step = trace.begin(graph, StepKind::FINISH,
                    std::string("Backtrack from ") + graph.labelOf(finished) + ".");
                step.focusVertex = finished;
                step.vertexState[finished] = VisState::VISITED;
                snapshotStack(display, step.auxList);
                continue;
            }

            int edgeId = bucket.at(frame.nextIndex);
            frame.nextIndex = frame.nextIndex + 1;
            int from = frame.vertex;
            int neighbour = graph.other(edgeId, from);

            // The one street we must not count is the exact street we entered on. Comparing
            // edge ids rather than vertex ids matters: two parallel streets between the same
            // pair of districts really do form a cycle, and a vertex comparison would miss it.
            if (edgeId == frame.entryEdge) { continue; }

            if (!visited.at(neighbour)) {
                visited[neighbour] = true;
                result.parent[neighbour] = from;
                result.parentEdge[neighbour] = edgeId;
                result.order.push(neighbour);
                frames.push(Frame(neighbour, edgeId));
                display.push(neighbour);

                AlgoStep& step = trace.begin(graph, StepKind::SELECT,
                    std::string("Tree edge ") + graph.labelOf(from) + " - "
                    + graph.labelOf(neighbour) + ".");
                step.focusVertex = neighbour;
                step.focusEdge = edgeId;
                step.vertexState[neighbour] = VisState::CURRENT;
                step.edgeState[edgeId] = VisState::VISITED;
                snapshotStack(display, step.auxList);
            } else {
                result.hasCycle = true;

                // Walk the tree parents from this end of the back edge up to the other end;
                // that walk plus the back edge is the cycle.
                result.conflictPath.clear();
                int cursor = from;
                result.conflictPath.push(cursor);
                int guard = 0;
                while (cursor != neighbour && cursor >= 0 && guard <= n) {
                    cursor = result.parent.at(cursor);
                    if (cursor < 0) { break; }
                    result.conflictPath.push(cursor);
                    guard = guard + 1;
                }
                result.conflictPath.reverse();

                AlgoStep& step = trace.begin(graph, StepKind::REPORT,
                    std::string("Back edge ") + graph.labelOf(from) + " - "
                    + graph.labelOf(neighbour) + " reaches a district already on this DFS "
                    "path, so the city contains a cycle.");
                step.focusEdge = edgeId;
                step.focusVertex = neighbour;
                step.edgeState[edgeId] = VisState::REJECTED;
                for (int i = 0; i < result.conflictPath.size(); i = i + 1) {
                    step.vertexState[result.conflictPath.at(i)] = VisState::ACCEPTED;
                }
                snapshotStack(display, step.auxList);
            }
        }
    }

    result.success = true;
    result.value = result.hasCycle ? 1 : 0;
    if (result.hasCycle) {
        result.summary = "The street network contains at least one cycle.";
    } else {
        result.summary = "No cycle: every component is a tree.";
        AlgoStep& report = trace.begin(graph, StepKind::REPORT, result.summary);
        report.auxList.clear();
    }
    return result;
}

} // namespace vh
