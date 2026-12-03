#ifndef VH_CORE_DS_UNIONFIND_H
#define VH_CORE_DS_UNIONFIND_H

#include "DynArray.h"

// Disjoint-set forest with path compression and union by rank — the structure that makes
// Kruskal work. Kruskal's question at every edge is "are these two endpoints already in the
// same component?", because an edge whose endpoints already share a component would close a
// cycle. Union-Find answers that in near-constant amortised time, so Kruskal's cost is
// dominated by the edge sort: O(E log E).
//
// find() walks to the representative of a set and, on the way back, re-points every node it
// passed straight at the root, so the next query on any of them is one hop. unite() hangs
// the shallower tree under the deeper one, which keeps the trees from degenerating into
// chains.

namespace vh {

class UnionFind {
public:
    UnionFind() : setCount(0) {}

    explicit UnionFind(int elementCount) : setCount(0) { reset(elementCount); }

    void reset(int elementCount) {
        parent.resize(elementCount, 0);
        rank.resize(elementCount, 0);
        for (int i = 0; i < elementCount; i = i + 1) {
            parent[i] = i;
            rank[i] = 0;
        }
        setCount = elementCount;
    }

    int find(int element) {
        int root = element;
        while (parent.at(root) != root) { root = parent.at(root); }
        // Path compression: re-point everything on the path directly at the root.
        while (parent.at(element) != root) {
            int next = parent.at(element);
            parent[element] = root;
            element = next;
        }
        return root;
    }

    bool connected(int a, int b) { return find(a) == find(b); }

    // Returns false when the two elements were already in one set, which is exactly the
    // signal Kruskal needs to reject an edge as cycle-closing.
    bool unite(int a, int b) {
        int rootA = find(a);
        int rootB = find(b);
        if (rootA == rootB) { return false; }
        if (rank.at(rootA) < rank.at(rootB)) {
            int swapTemp = rootA;
            rootA = rootB;
            rootB = swapTemp;
        }
        parent[rootB] = rootA;
        if (rank.at(rootA) == rank.at(rootB)) { rank[rootA] = rank.at(rootA) + 1; }
        setCount = setCount - 1;
        return true;
    }

    int componentCount() const { return setCount; }
    int elementCount() const { return parent.size(); }

private:
    IntArray parent;
    IntArray rank;
    int setCount;
};

} // namespace vh

#endif
