#ifndef VH_CORE_DS_MINHEAP_H
#define VH_CORE_DS_MINHEAP_H

#include "DynArray.h"

// Binary min-heap keyed on a 64-bit cost, carrying a vertex id as its payload. This is the
// priority queue the specification names for Dijkstra, O((V + E) log V), and for Prim,
// O(E log V); both bounds come from this structure's O(log n) push and popMin.
//
// The heap is a complete binary tree held in an array: the children of index i live at
// 2i + 1 and 2i + 2, the parent at (i - 1) / 2. siftUp repairs the heap after a push,
// siftDown after a pop; each walks one root-to-leaf path, hence log n.
//
// Dijkstra and Prim use the lazy-deletion form: an improved key is pushed as a new entry
// and the stale entry is skipped when it surfaces, because that avoids a decrease-key
// index and still meets the stated bound on these graph sizes.

namespace vh {

class HeapEntry {
public:
    HeapEntry() : key(0), vertex(-1), edge(-1) {}
    HeapEntry(long long entryKey, int entryVertex, int entryEdge)
        : key(entryKey), vertex(entryVertex), edge(entryEdge) {}

    long long key;   // tentative distance, or the weight of the crossing edge
    int vertex;      // the vertex this entry is about
    int edge;        // the edge that offered this key, or -1 for a source
};

class MinHeap {
public:
    MinHeap() {}

    bool isEmpty() const { return items.size() == 0; }
    int size() const { return items.size(); }

    void push(long long key, int vertex, int edge) {
        items.push(HeapEntry(key, vertex, edge));
        siftUp(items.size() - 1);
    }

    // Removes and returns the entry with the smallest key; ties break on the lower vertex
    // id so that a run is reproducible and the reference answers in the test report are
    // stable.
    HeapEntry popMin() {
        HeapEntry smallest = items.at(0);
        HeapEntry moved = items.pop();
        if (items.size() > 0) {
            items[0] = moved;
            siftDown(0);
        }
        return smallest;
    }

    const HeapEntry& peekAt(int index) const { return items.at(index); }

    void clear() { items.clear(); }

private:
    bool lessThan(const HeapEntry& a, const HeapEntry& b) const {
        if (a.key != b.key) { return a.key < b.key; }
        return a.vertex < b.vertex;
    }

    void siftUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;
            if (!lessThan(items.at(index), items.at(parent))) { return; }
            swapAt(index, parent);
            index = parent;
        }
    }

    void siftDown(int index) {
        int n = items.size();
        while (true) {
            int left = 2 * index + 1;
            int right = left + 1;
            int smallest = index;
            if (left < n && lessThan(items.at(left), items.at(smallest))) { smallest = left; }
            if (right < n && lessThan(items.at(right), items.at(smallest))) { smallest = right; }
            if (smallest == index) { return; }
            swapAt(index, smallest);
            index = smallest;
        }
    }

    void swapAt(int a, int b) {
        HeapEntry temp = items.at(a);
        items[a] = items.at(b);
        items[b] = temp;
    }

    DynArray<HeapEntry> items;
};

} // namespace vh

#endif
