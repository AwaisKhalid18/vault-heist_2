#include "core/AlgoTrace.h"

namespace vh {

AlgoStep& AlgoTrace::begin(const Graph& graph, int kind, const std::string& message) {
    AlgoStep fresh;
    fresh.kind = kind;
    fresh.message = message;
    if (steps.size() == 0) {
        fresh.vertexState.resize(graph.vertexCount(), VisState::UNUSED);
        fresh.edgeState.resize(graph.edgeCount(), VisState::UNUSED);
        fresh.vertexState.fill(VisState::UNUSED);
        fresh.edgeState.fill(VisState::UNUSED);
    } else {
        const AlgoStep& previous = steps.at(steps.size() - 1);
        // Carry the picture forward: the algorithm writes only what this step changed, but
        // the stored step is still a full snapshot the renderer can draw without replaying
        // anything before it.
        fresh.vertexState = previous.vertexState;
        fresh.edgeState = previous.edgeState;
        fresh.auxKind = previous.auxKind;
        fresh.auxName = previous.auxName;
        fresh.auxValues = previous.auxValues;
        fresh.auxSecond = previous.auxSecond;
        fresh.auxList = previous.auxList;
        fresh.runningValue = previous.runningValue;
    }
    steps.push(fresh);
    return steps[steps.size() - 1];
}

AlgoStep& AlgoTrace::beginFresh(const Graph& graph, int kind, const std::string& message) {
    AlgoStep& step = begin(graph, kind, message);
    step.vertexState.resize(graph.vertexCount(), VisState::UNUSED);
    step.edgeState.resize(graph.edgeCount(), VisState::UNUSED);
    step.vertexState.fill(VisState::UNUSED);
    step.edgeState.fill(VisState::UNUSED);
    step.auxList.clear();
    return step;
}

AlgoResult::AlgoResult()
    : success(false), summary(""), value(0), componentCount(0),
      hasNegativeCycle(false), hasCycle(false), isBipartite(false), isConnected(false) {}

void AlgoResult::reset(const Graph& graph) {
    success = false;
    summary = "";
    value = 0;
    componentCount = 0;
    hasNegativeCycle = false;
    hasCycle = false;
    isBipartite = false;
    isConnected = false;

    int n = graph.vertexCount();
    int m = graph.edgeCount();

    order.clear();
    selectedEdges.clear();
    cutVertices.clear();
    bridges.clear();
    conflictPath.clear();
    minCutEdges.clear();

    parent.resize(n, -1);      parent.fill(-1);
    parentEdge.resize(n, -1);  parentEdge.fill(-1);
    colour.resize(n, -1);      colour.fill(-1);
    component.resize(n, -1);   component.fill(-1);
    sourceSide.resize(n, 0);   sourceSide.fill(0);
    dist.resize(n, 0);         dist.fill(Graph::infinity());
    edgeFlow.resize(m, 0);     edgeFlow.fill(0);
}

} // namespace vh
