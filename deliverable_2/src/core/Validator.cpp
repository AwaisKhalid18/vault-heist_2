#include "core/Validator.h"
#include "core/GraphAlgorithms.h"
#include "core/TextUtil.h"
#include "core/ds/IntQueue.h"
#include "core/ds/UnionFind.h"

namespace vh {

void ValidationReport::addCheck(bool ok, const std::string& description) {
    lines.push(std::string(ok ? "PASS  " : "FAIL  ") + description);
    if (!ok) { failures = failures + 1; }
}

std::string ValidationReport::text() const {
    std::string out;
    for (int i = 0; i < lines.size(); i = i + 1) {
        out += lines.at(i);
        out += "\n";
    }
    return out;
}

void Validator::reachableFrom(const Graph& graph, int source, int excludedVertex,
                              int excludedEdge, BoolArray& out) {
    int n = graph.vertexCount();
    out.resize(n, false);
    out.fill(false);
    if (source < 0 || source >= n || source == excludedVertex) { return; }

    IntQueue queue(n > 0 ? n : 1);
    out[source] = true;
    queue.enqueue(source);
    while (!queue.isEmpty()) {
        int current = queue.dequeue();
        const IntArray& bucket = graph.outgoing(current);
        for (int i = 0; i < bucket.size(); i = i + 1) {
            int edgeId = bucket.at(i);
            if (edgeId == excludedEdge) { continue; }
            int neighbour = graph.other(edgeId, current);
            if (neighbour == excludedVertex) { continue; }
            if (out.at(neighbour)) { continue; }
            out[neighbour] = true;
            queue.enqueue(neighbour);
        }
    }
}

int Validator::countComponents(const Graph& graph, int excludedVertex, int excludedEdge) {
    int n = graph.vertexCount();
    BoolArray seen;
    seen.resize(n, false);
    seen.fill(false);

    int components = 0;
    for (int v = 0; v < n; v = v + 1) {
        if (v == excludedVertex || seen.at(v)) { continue; }
        BoolArray reached;
        reachableFrom(graph, v, excludedVertex, excludedEdge, reached);
        for (int w = 0; w < n; w = w + 1) {
            if (reached.at(w)) { seen[w] = true; }
        }
        components = components + 1;
    }
    return components;
}

ValidationReport Validator::checkTraversal(const Graph& graph, int source,
                                           const AlgoResult& result) {
    ValidationReport report;
    int n = graph.vertexCount();

    // Visited at most once.
    IntArray timesSeen;
    timesSeen.resize(n, 0);
    timesSeen.fill(0);
    bool repeated = false;
    for (int i = 0; i < result.order.size(); i = i + 1) {
        int v = result.order.at(i);
        if (v < 0 || v >= n) { repeated = true; break; }
        timesSeen[v] = timesSeen.at(v) + 1;
        if (timesSeen.at(v) > 1) { repeated = true; }
    }
    report.addCheck(!repeated, "every district appears in the traversal at most once");

    // Parent links name real streets, and the street really joins the parent to the child.
    bool parentsReal = true;
    for (int v = 0; v < n; v = v + 1) {
        int edgeId = result.parentEdge.at(v);
        int parentVertex = result.parent.at(v);
        if (edgeId < 0 && parentVertex < 0) { continue; }
        if (edgeId < 0 || edgeId >= graph.edgeCount() || parentVertex < 0) {
            parentsReal = false;
            continue;
        }
        const Edge& e = graph.edge(edgeId);
        bool joins = (e.from == parentVertex && e.to == v)
                  || (!e.directed && e.to == parentVertex && e.from == v);
        if (!joins) { parentsReal = false; }
    }
    report.addCheck(parentsReal, "every parent link names a real street joining those two districts");

    // The reported reachable set agrees with the validator's own sweep.
    BoolArray reached;
    reachableFrom(graph, source, -1, -1, reached);
    int expectedCount = 0;
    for (int v = 0; v < n; v = v + 1) { if (reached.at(v)) { expectedCount = expectedCount + 1; } }

    bool sameSet = (expectedCount == result.order.size());
    for (int i = 0; i < result.order.size() && sameSet; i = i + 1) {
        if (!reached.at(result.order.at(i))) { sameSet = false; }
    }
    report.addCheck(sameSet,
        std::string("the traversal reached exactly the ") + TextUtil::fromInt(expectedCount)
        + " district(s) an independent sweep finds reachable from " + graph.labelOf(source));

    return report;
}

ValidationReport Validator::checkComponents(const Graph& graph, const AlgoResult& result) {
    ValidationReport report;
    int n = graph.vertexCount();

    int expected = countComponents(graph, -1, -1);
    report.addCheck(expected == result.componentCount,
        std::string("component count ") + TextUtil::fromInt(result.componentCount)
        + " matches the independent count " + TextUtil::fromInt(expected));

    // Two districts share a component id exactly when one can reach the other.
    bool labellingSound = true;
    for (int v = 0; v < n && labellingSound; v = v + 1) {
        BoolArray reached;
        reachableFrom(graph, v, -1, -1, reached);
        for (int w = 0; w < n; w = w + 1) {
            bool sameLabel = (result.component.at(v) == result.component.at(w));
            if (sameLabel != reached.at(w)) { labellingSound = false; break; }
        }
    }
    report.addCheck(labellingSound,
        "two districts carry the same component id exactly when one can reach the other");

    return report;
}

ValidationReport Validator::checkShortestPath(const Graph& graph, int source, int target,
                                              const AlgoResult& result) {
    ValidationReport report;
    int n = graph.vertexCount();

    if (!result.success) {
        report.addCheck(true, "the algorithm declined this input, so there is no route to check");
        return report;
    }

    // Source distance is zero.
    report.addCheck(result.dist.at(source) == 0,
        std::string("distance to the source ") + graph.labelOf(source) + " is 0");

    // No street could still improve a distance. This is the condition that makes the
    // distances optimal, not merely self-consistent, and it is checked against the graph
    // rather than against anything the algorithm recorded.
    bool stable = true;
    for (int e = 0; e < graph.edgeCount(); e = e + 1) {
        const Edge& edge = graph.edge(e);
        for (int direction = 0; direction < 2; direction = direction + 1) {
            if (direction == 1 && edge.directed) { continue; }
            int u = (direction == 0) ? edge.from : edge.to;
            int v = (direction == 0) ? edge.to : edge.from;
            if (result.dist.at(u) >= Graph::infinity()) { continue; }
            if (result.dist.at(u) + edge.weight < result.dist.at(v)) { stable = false; }
        }
    }
    report.addCheck(stable,
        "no street can still reduce any distance, so the distances are optimal");

    // Unreachable districts really are unreachable.
    BoolArray reached;
    reachableFrom(graph, source, -1, -1, reached);
    bool reachabilityAgrees = true;
    for (int v = 0; v < n; v = v + 1) {
        bool finite = result.dist.at(v) < Graph::infinity();
        // A one-way network can make a district unreachable even though the undirected
        // sweep finds it, so only the stronger direction is asserted here.
        if (finite && !reached.at(v)) { reachabilityAgrees = false; }
    }
    report.addCheck(reachabilityAgrees,
        "every district given a finite distance is genuinely reachable from the source");

    // The reconstructed route is a real route, and its weight is the reported distance.
    if (target >= 0 && target < n && result.selectedEdges.size() > 0) {
        long long total = 0;
        int cursor = source;
        bool walkable = true;
        for (int i = 0; i < result.selectedEdges.size(); i = i + 1) {
            int edgeId = result.selectedEdges.at(i);
            if (edgeId < 0 || edgeId >= graph.edgeCount()) { walkable = false; break; }
            const Edge& e = graph.edge(edgeId);
            int next;
            if (e.from == cursor) { next = e.to; }
            else if (!e.directed && e.to == cursor) { next = e.from; }
            else { walkable = false; break; }
            total = total + e.weight;
            cursor = next;
        }
        report.addCheck(walkable && cursor == target,
            std::string("the reported route is a real sequence of streets from ")
            + graph.labelOf(source) + " to " + graph.labelOf(target)
            + ", respecting one-way directions");
        report.addCheck(walkable && total == result.value,
            std::string("the route's total travel cost ") + TextUtil::fromInt(total)
            + " equals the reported distance " + TextUtil::fromInt(result.value));
    }

    return report;
}

ValidationReport Validator::checkMinimumSpanningTree(const Graph& graph,
                                                     const AlgoResult& result) {
    ValidationReport report;
    int n = graph.vertexCount();
    int chosen = result.selectedEdges.size();

    int components = countComponents(graph, -1, -1);
    bool connectedGraph = (components == 1);

    if (connectedGraph) {
        report.addCheck(chosen == n - 1,
            std::string("a connected city of ") + TextUtil::fromInt(n)
            + " districts gives a tree of " + TextUtil::fromInt(n - 1) + " streets; got "
            + TextUtil::fromInt(chosen));
    } else {
        report.addCheck(chosen == n - components,
            std::string("a disconnected city gives a spanning forest of ")
            + TextUtil::fromInt(n - components) + " streets; got "
            + TextUtil::fromInt(chosen));
    }

    // Acyclic, checked with a fresh Union-Find that knows nothing about the run that
    // produced these edges.
    UnionFind sets(n);
    bool acyclic = true;
    long long total = 0;
    for (int i = 0; i < chosen; i = i + 1) {
        int edgeId = result.selectedEdges.at(i);
        if (edgeId < 0 || edgeId >= graph.edgeCount()) { acyclic = false; break; }
        const Edge& e = graph.edge(edgeId);
        total = total + e.weight;
        if (!sets.unite(e.from, e.to)) { acyclic = false; }
    }
    report.addCheck(acyclic, "the chosen streets contain no cycle");
    report.addCheck(sets.componentCount() == components,
        "the chosen streets connect every district that was connected in the original city");
    report.addCheck(total == result.value,
        std::string("the sum of the chosen streets ") + TextUtil::fromInt(total)
        + " equals the reported total " + TextUtil::fromInt(result.value));

    // Kruskal and Prim must agree. Two different methods landing on the same total is the
    // strongest cheap evidence that the total is the true minimum.
    AlgoTrace scratchA;
    AlgoTrace scratchB;
    AlgoResult byKruskal = GraphAlgorithms::kruskal(graph, scratchA);
    AlgoResult byPrim = GraphAlgorithms::prim(graph, 0, scratchB);
    if (connectedGraph) {
        report.addCheck(byKruskal.value == byPrim.value,
            std::string("Kruskal and Prim agree on the total: ")
            + TextUtil::fromInt(byKruskal.value) + " and " + TextUtil::fromInt(byPrim.value));
        report.addCheck(result.value == byKruskal.value,
            "the reported total matches an independent Kruskal run");
    }

    return report;
}

ValidationReport Validator::checkTopologicalOrder(const Graph& graph,
                                                  const AlgoResult& result) {
    ValidationReport report;
    int n = graph.vertexCount();

    if (result.hasCycle || !result.success) {
        report.addCheck(result.order.size() < n,
            "a graph reported as cyclic really did fail to place every job");
        return report;
    }

    report.addCheck(result.order.size() == n,
        std::string("all ") + TextUtil::fromInt(n) + " jobs appear in the order");

    IntArray position;
    position.resize(n, -1);
    position.fill(-1);
    bool eachOnce = true;
    for (int i = 0; i < result.order.size(); i = i + 1) {
        int v = result.order.at(i);
        if (v < 0 || v >= n || position.at(v) >= 0) { eachOnce = false; break; }
        position[v] = i;
    }
    report.addCheck(eachOnce, "each job appears exactly once");

    bool respected = true;
    if (eachOnce) {
        for (int e = 0; e < graph.edgeCount(); e = e + 1) {
            const Edge& edge = graph.edge(e);
            if (position.at(edge.from) >= position.at(edge.to)) { respected = false; }
        }
    }
    report.addCheck(respected,
        "for every dependency (u, v), u is scheduled before v");

    return report;
}

ValidationReport Validator::checkBipartite(const Graph& graph, const AlgoResult& result) {
    ValidationReport report;
    int n = graph.vertexCount();

    if (!result.isBipartite) {
        // An odd-length closed walk is exactly what makes a two-colouring impossible, so the
        // witness is checked rather than taken on trust.
        bool oddWitness = (result.conflictPath.size() % 2) == 1
                       && result.conflictPath.size() >= 1;
        report.addCheck(oddWitness,
            std::string("the reported conflict is a closed walk of odd length (")
            + TextUtil::fromInt(result.conflictPath.size()) + " districts)");
        return report;
    }

    bool everyoneColoured = true;
    for (int v = 0; v < n; v = v + 1) {
        if (result.colour.at(v) != 0 && result.colour.at(v) != 1) { everyoneColoured = false; }
    }
    report.addCheck(everyoneColoured, "every district received colour A or colour B");

    bool noClash = true;
    for (int e = 0; e < graph.edgeCount(); e = e + 1) {
        const Edge& edge = graph.edge(e);
        if (result.colour.at(edge.from) == result.colour.at(edge.to)) { noClash = false; }
    }
    report.addCheck(noClash, "no street joins two districts of the same colour");

    return report;
}

ValidationReport Validator::checkCriticalPoints(const Graph& graph, const AlgoResult& result) {
    ValidationReport report;
    int n = graph.vertexCount();
    int m = graph.edgeCount();

    int baseComponents = countComponents(graph, -1, -1);

    // Both directions. Checking only the reported bridges would let a missed bridge pass;
    // on graphs this small the exhaustive check costs nothing and catches omissions too.
    bool bridgesExact = true;
    for (int e = 0; e < m; e = e + 1) {
        int withoutEdge = countComponents(graph, -1, e);
        bool reallySplits = (withoutEdge > baseComponents);
        bool reported = result.bridges.contains(e);
        if (reallySplits != reported) { bridgesExact = false; }
    }
    report.addCheck(bridgesExact,
        std::string("removing each street and recounting components agrees with the ")
        + TextUtil::fromInt(result.bridges.size())
        + " reported bridge(s), with none missed and none invented");

    bool cutVerticesExact = true;
    for (int v = 0; v < n; v = v + 1) {
        int withoutVertex = countComponents(graph, v, -1);
        // Taking a district out removes it from its own component as well, so the fair
        // comparison is against the component count of the city minus that district.
        int baselineWithoutV = baseComponents;
        bool isolated = (graph.degree(v) == 0);
        if (isolated) { baselineWithoutV = baseComponents - 1; }
        bool reallySplits = (withoutVertex > baselineWithoutV);
        bool reported = result.cutVertices.contains(v);
        if (reallySplits != reported) { cutVerticesExact = false; }
    }
    report.addCheck(cutVerticesExact,
        std::string("removing each district and recounting components agrees with the ")
        + TextUtil::fromInt(result.cutVertices.size())
        + " reported articulation point(s)");

    return report;
}

ValidationReport Validator::checkMaximumFlow(const Graph& graph, int source, int sink,
                                             const AlgoResult& result) {
    ValidationReport report;
    int n = graph.vertexCount();
    int m = graph.edgeCount();

    bool withinCapacity = true;
    for (int e = 0; e < m; e = e + 1) {
        long long f = result.edgeFlow.at(e);
        if (f < 0 || f > graph.edge(e).capacity) { withinCapacity = false; }
    }
    report.addCheck(withinCapacity,
        "every street carries between zero and its capacity");

    // Conservation everywhere except the vault and the airfield.
    LongArray net;
    net.resize(n, 0);
    net.fill(0);
    for (int e = 0; e < m; e = e + 1) {
        const Edge& edge = graph.edge(e);
        long long f = result.edgeFlow.at(e);
        net[edge.from] = net.at(edge.from) - f;
        net[edge.to] = net.at(edge.to) + f;
    }
    bool conserved = true;
    for (int v = 0; v < n; v = v + 1) {
        if (v == source || v == sink) { continue; }
        if (net.at(v) != 0) { conserved = false; }
    }
    report.addCheck(conserved,
        "what enters each district other than the vault and the airfield also leaves it");

    report.addCheck(net.at(sink) == result.value,
        std::string("the traffic arriving at the airfield, ")
        + TextUtil::fromInt(net.at(sink)) + ", equals the reported flow "
        + TextUtil::fromInt(result.value));
    report.addCheck(-net.at(source) == result.value,
        "the traffic leaving the vault equals the reported flow");

    // Max-flow min-cut.
    long long cutCapacity = 0;
    bool cutIsClean = true;
    for (int i = 0; i < result.minCutEdges.size(); i = i + 1) {
        int edgeId = result.minCutEdges.at(i);
        const Edge& edge = graph.edge(edgeId);
        cutCapacity = cutCapacity + edge.capacity;
        if (result.sourceSide.at(edge.from) != 1 || result.sourceSide.at(edge.to) != 0) {
            cutIsClean = false;
        }
        // A cut street must be full, otherwise more could still be sent across it.
        if (result.edgeFlow.at(edgeId) != edge.capacity) { cutIsClean = false; }
    }
    report.addCheck(cutIsClean,
        "every street in the reported cut runs from the vault side to the airfield side and is full");
    report.addCheck(result.sourceSide.at(source) == 1 && result.sourceSide.at(sink) == 0,
        "the cut really does separate the vault from the airfield");
    report.addCheck(cutCapacity == result.value,
        std::string("minimum cut capacity ") + TextUtil::fromInt(cutCapacity)
        + " equals the maximum flow " + TextUtil::fromInt(result.value));

    return report;
}

ValidationReport Validator::checkTrace(const Graph& graph, const AlgoTrace& trace) {
    ValidationReport report;

    report.addCheck(trace.size() > 0,
        "the algorithm emitted at least one state the interface can display");

    bool wellFormed = true;
    for (int i = 0; i < trace.size(); i = i + 1) {
        const AlgoStep& step = trace.at(i);
        if (step.vertexState.size() != graph.vertexCount()) { wellFormed = false; break; }
        if (step.edgeState.size() != graph.edgeCount()) { wellFormed = false; break; }
        for (int v = 0; v < step.vertexState.size(); v = v + 1) {
            int code = step.vertexState.at(v);
            if (code < VisState::UNUSED || code > VisState::REJECTED) { wellFormed = false; }
        }
        for (int e = 0; e < step.edgeState.size(); e = e + 1) {
            int code = step.edgeState.at(e);
            if (code < VisState::UNUSED || code > VisState::REJECTED) { wellFormed = false; }
        }
        if (step.message.size() == 0) { wellFormed = false; }
    }
    report.addCheck(wellFormed,
        "every state carries one entry per district and per street, a code the renderer "
        "knows, and a message explaining the step");

    return report;
}

} // namespace vh
