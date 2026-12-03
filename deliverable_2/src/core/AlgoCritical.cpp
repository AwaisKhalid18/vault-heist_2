#include "core/GraphAlgorithms.h"
#include "core/TextUtil.h"

// Act 5.1 — Find the Weak Point.
//
// Bridges and articulation points in O(V + E), from a single depth-first search.
//
// The idea: give each district a discovery number, the order DFS first reached it. Then
// give it a low-link, the smallest discovery number reachable from its own DFS subtree
// using tree edges plus at most one back edge. A back edge is a shortcut to an ancestor, so
// a low-link smaller than a district's own discovery number means its subtree has a way
// around its parent.
//
//   bridge              a tree edge (v, child) where low[child] > disc[v]
//                       — the child's whole subtree has no shortcut above v, so that one
//                         street is the only link, and removing it splits the city.
//   articulation point  a non-root v with a child where low[child] >= disc[v]
//                       — same idea, but the subtree can reach back only as far as v
//                         itself, so v is the only way out.
//   the root            is an articulation point exactly when it has two or more DFS
//                         children, because those subtrees could not reach each other
//                         except through the root.
//
// The DFS is iterative. The post-visit work — folding a child's low-link into its parent —
// is done when the child's frame is popped, which is the explicit-stack equivalent of doing
// it after a recursive call returns. Section 5.1 limits these rules to undirected graphs.

namespace vh {

AlgoResult GraphAlgorithms::bridgesAndArticulation(const Graph& graph, AlgoTrace& trace) {
    AlgoResult result;
    result.reset(graph);

    int n = graph.vertexCount();
    if (n == 0) {
        result.summary = "No districts to inspect.";
        return result;
    }

    LongArray discovery;
    LongArray low;
    BoolArray visited;
    BoolArray isCut;
    IntArray childCount;

    discovery.resize(n, -1); discovery.fill(-1);
    low.resize(n, -1);       low.fill(-1);
    visited.resize(n, false); visited.fill(false);
    isCut.resize(n, false);   isCut.fill(false);
    childCount.resize(n, 0);  childCount.fill(0);

    long long timer = 0;

    {
        AlgoStep& step = trace.beginFresh(graph, StepKind::INIT,
            "One depth-first pass. Each district gets a discovery number, and a low-link: "
            "the earliest district its own subtree can still reach using one shortcut.");
        step.auxKind = AuxKind::LOWLINK;
        step.auxName = "DFS stack";
        step.auxValues = discovery;
        step.auxSecond = low;
    }

    for (int root = 0; root < n; root = root + 1) {
        if (visited.at(root)) { continue; }

        DynArray<Frame> frames;
        visited[root] = true;
        discovery[root] = timer;
        low[root] = timer;
        timer = timer + 1;
        frames.push(Frame(root, -1));
        result.order.push(root);

        {
            AlgoStep& step = trace.begin(graph, StepKind::SELECT,
                std::string("Enter ") + graph.labelOf(root) + " as a search root, discovery "
                + TextUtil::fromInt(discovery.at(root)) + ".");
            step.focusVertex = root;
            step.vertexState[root] = VisState::CURRENT;
            step.auxValues = discovery;
            step.auxSecond = low;
            step.auxList.push(root);
        }

        while (frames.size() > 0) {
            Frame& frame = frames[frames.size() - 1];
            const IntArray& bucket = graph.outgoing(frame.vertex);

            if (frame.nextIndex < bucket.size()) {
                int edgeId = bucket.at(frame.nextIndex);
                frame.nextIndex = frame.nextIndex + 1;
                int v = frame.vertex;
                int w = graph.other(edgeId, v);

                // The entry edge is skipped by id, not by endpoint. With two parallel
                // streets between the same pair, the second one is a genuine shortcut and
                // neither street is a bridge — comparing endpoints would wrongly call both
                // of them bridges.
                if (edgeId == frame.entryEdge) { continue; }
                if (w == v) { continue; }   // a self-loop can never disconnect anything

                if (!visited.at(w)) {
                    visited[w] = true;
                    discovery[w] = timer;
                    low[w] = timer;
                    timer = timer + 1;
                    result.parent[w] = v;
                    result.parentEdge[w] = edgeId;
                    childCount[v] = childCount.at(v) + 1;
                    frames.push(Frame(w, edgeId));
                    result.order.push(w);

                    AlgoStep& step = trace.begin(graph, StepKind::SELECT,
                        std::string("Tree edge to ") + graph.labelOf(w) + ", discovery "
                        + TextUtil::fromInt(discovery.at(w)) + ".");
                    step.focusVertex = w;
                    step.focusEdge = edgeId;
                    step.vertexState[w] = VisState::CURRENT;
                    step.edgeState[edgeId] = VisState::VISITED;
                    step.auxValues = discovery;
                    step.auxSecond = low;
                    step.auxList.clear();
                    for (int k = 0; k < frames.size(); k = k + 1) {
                        step.auxList.push(frames.at(k).vertex);
                    }
                } else {
                    if (discovery.at(w) < low.at(v)) {
                        low[v] = discovery.at(w);

                        AlgoStep& step = trace.begin(graph, StepKind::RELAX,
                            std::string("Shortcut from ") + graph.labelOf(v) + " back to "
                            + graph.labelOf(w) + ". Low-link of " + graph.labelOf(v)
                            + " drops to " + TextUtil::fromInt(low.at(v))
                            + ", so this subtree has a way around its parent.");
                        step.focusVertex = v;
                        step.focusEdge = edgeId;
                        step.edgeState[edgeId] = VisState::FRONTIER;
                        step.auxValues = discovery;
                        step.auxSecond = low;
                    }
                }
            } else {
                Frame finished = frames.at(frames.size() - 1);
                frames.pop();
                int child = finished.vertex;

                if (finished.entryEdge >= 0) {
                    int parentVertex = result.parent.at(child);

                    // The post-visit fold: the explicit-stack equivalent of the work a
                    // recursive implementation would do just after the recursive call.
                    if (low.at(child) < low.at(parentVertex)) { low[parentVertex] = low.at(child); }

                    if (low.at(child) > discovery.at(parentVertex)) {
                        result.bridges.push(finished.entryEdge);

                        AlgoStep& step = trace.begin(graph, StepKind::ACCEPT,
                            std::string("low(") + graph.labelOf(child) + ") = "
                            + TextUtil::fromInt(low.at(child)) + " is above disc("
                            + graph.labelOf(parentVertex) + ") = "
                            + TextUtil::fromInt(discovery.at(parentVertex))
                            + ", so nothing in that subtree can get back past "
                            + graph.labelOf(parentVertex)
                            + " any other way. This street is a bridge.");
                        step.focusEdge = finished.entryEdge;
                        step.edgeState[finished.entryEdge] = VisState::ACCEPTED;
                        step.auxValues = discovery;
                        step.auxSecond = low;
                    }

                    bool parentIsRoot = (result.parent.at(parentVertex) < 0
                                         && discovery.at(parentVertex) >= 0
                                         && parentVertex == root);
                    if (!parentIsRoot && low.at(child) >= discovery.at(parentVertex)
                        && !isCut.at(parentVertex)) {
                        isCut[parentVertex] = true;

                        AlgoStep& step = trace.begin(graph, StepKind::ACCEPT,
                            std::string("low(") + graph.labelOf(child)
                            + ") cannot reach above " + graph.labelOf(parentVertex)
                            + ", so removing " + graph.labelOf(parentVertex)
                            + " cuts that subtree off. It is an articulation point.");
                        step.focusVertex = parentVertex;
                        step.vertexState[parentVertex] = VisState::ACCEPTED;
                        step.auxValues = discovery;
                        step.auxSecond = low;
                    }
                }

                AlgoStep& step = trace.begin(graph, StepKind::FINISH,
                    std::string("Leave ") + graph.labelOf(child) + " with low-link "
                    + TextUtil::fromInt(low.at(child)) + ".");
                step.focusVertex = child;
                if (step.vertexState.at(child) != VisState::ACCEPTED) {
                    step.vertexState[child] = VisState::VISITED;
                }
                step.auxValues = discovery;
                step.auxSecond = low;
                step.auxList.clear();
                for (int k = 0; k < frames.size(); k = k + 1) {
                    step.auxList.push(frames.at(k).vertex);
                }
            }
        }

        // A search root is a cut vertex exactly when the search had to restart from it more
        // than once: two or more subtrees that could not reach each other except through it.
        if (childCount.at(root) >= 2 && !isCut.at(root)) {
            isCut[root] = true;
            AlgoStep& step = trace.begin(graph, StepKind::ACCEPT,
                graph.labelOf(root) + " is a search root with "
                + TextUtil::fromInt(childCount.at(root))
                + " separate subtrees, which can only reach each other through it. "
                  "It is an articulation point.");
            step.focusVertex = root;
            step.vertexState[root] = VisState::ACCEPTED;
            step.auxValues = discovery;
            step.auxSecond = low;
        }
    }

    for (int v = 0; v < n; v = v + 1) {
        if (isCut.at(v)) { result.cutVertices.push(v); }
    }

    result.success = true;
    result.value = result.bridges.size();
    result.summary = std::string("Weak points: ")
                   + TextUtil::fromInt(result.cutVertices.size())
                   + " articulation point(s) and " + TextUtil::fromInt(result.bridges.size())
                   + " bridge(s).";

    AlgoStep& report = trace.begin(graph, StepKind::REPORT, result.summary);
    report.auxValues = discovery;
    report.auxSecond = low;
    report.auxList.clear();
    for (int v = 0; v < n; v = v + 1) {
        report.vertexState[v] = isCut.at(v) ? VisState::ACCEPTED : VisState::VISITED;
    }
    for (int e = 0; e < graph.edgeCount(); e = e + 1) {
        report.edgeState[e] = result.bridges.contains(e) ? VisState::ACCEPTED : VisState::UNUSED;
    }
    return result;
}

} // namespace vh
