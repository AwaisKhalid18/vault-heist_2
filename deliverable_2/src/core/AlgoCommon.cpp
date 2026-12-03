#include "core/GraphAlgorithms.h"

namespace vh {

// Merge sort over edge ids. The STL is not available, and Kruskal needs a stable
// nondecreasing order: O(E log E), which is the term that dominates Kruskal's running time.
// Ties break on the lower edge id so that two runs on the same graph always choose the same
// spanning tree, which keeps the reference answers in the test report meaningful.
void GraphAlgorithms::mergeSortRange(const Graph& graph, IntArray& ids, IntArray& scratch,
                                     int left, int right) {
    if (right - left <= 1) { return; }
    int middle = left + (right - left) / 2;
    mergeSortRange(graph, ids, scratch, left, middle);
    mergeSortRange(graph, ids, scratch, middle, right);

    int a = left;
    int b = middle;
    int out = left;
    while (a < middle && b < right) {
        const Edge& first = graph.edge(ids.at(a));
        const Edge& second = graph.edge(ids.at(b));
        bool takeFirst;
        if (first.weight != second.weight) {
            takeFirst = first.weight < second.weight;
        } else {
            takeFirst = first.id <= second.id;
        }
        if (takeFirst) { scratch[out] = ids.at(a); a = a + 1; }
        else           { scratch[out] = ids.at(b); b = b + 1; }
        out = out + 1;
    }
    while (a < middle) { scratch[out] = ids.at(a); a = a + 1; out = out + 1; }
    while (b < right)  { scratch[out] = ids.at(b); b = b + 1; out = out + 1; }
    for (int i = left; i < right; i = i + 1) { ids[i] = scratch.at(i); }
}

void GraphAlgorithms::sortEdgeIdsByWeight(const Graph& graph, IntArray& edgeIds) {
    if (edgeIds.size() < 2) { return; }
    IntArray scratch;
    scratch.resize(edgeIds.size(), 0);
    mergeSortRange(graph, edgeIds, scratch, 0, edgeIds.size());
}

bool GraphAlgorithms::reconstructPath(const Graph& graph, int source, int target,
                                      AlgoResult& result) {
    (void)graph;
    result.selectedEdges.clear();
    if (target < 0 || source < 0) { return false; }
    if (target == source) { return true; }
    if (result.parentEdge.at(target) < 0) { return false; }

    // Walk the parent links backwards from the target, then flip the list, so the route is
    // reported in the direction the thief would actually drive it.
    int cursor = target;
    int guard = 0;
    while (cursor != source) {
        int edgeId = result.parentEdge.at(cursor);
        if (edgeId < 0) { result.selectedEdges.clear(); return false; }
        result.selectedEdges.push(edgeId);
        cursor = result.parent.at(cursor);
        guard = guard + 1;
        if (guard > result.parent.size() + 1) { result.selectedEdges.clear(); return false; }
    }
    result.selectedEdges.reverse();
    return true;
}

} // namespace vh
