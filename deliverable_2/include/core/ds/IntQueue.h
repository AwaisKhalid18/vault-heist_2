#ifndef VH_CORE_DS_INTQUEUE_H
#define VH_CORE_DS_INTQUEUE_H

// FIFO queue of vertex ids, written as a circular buffer so that both enqueue and dequeue
// are O(1) with no element shifting. BFS, Kahn's algorithm, the bipartite check and the
// Edmonds-Karp augmenting-path search all run on this queue.
//
// peekAt() exists so the state panel can show the queue contents in order without
// destroying them, which Section 6.1 requires: the interface must display algorithm state,
// not only the final answer.

namespace vh {

class IntQueue {
public:
    IntQueue() : items(0), capacity(0), head(0), count(0) {}

    explicit IntQueue(int initialCapacity) : items(0), capacity(0), head(0), count(0) {
        if (initialCapacity > 0) { grow(initialCapacity); }
    }

    IntQueue(const IntQueue& other) : items(0), capacity(0), head(0), count(0) {
        copyFrom(other);
    }

    IntQueue& operator=(const IntQueue& other) {
        if (this != &other) {
            delete[] items;
            items = 0;
            capacity = 0;
            head = 0;
            count = 0;
            copyFrom(other);
        }
        return *this;
    }

    ~IntQueue() { delete[] items; }

    bool isEmpty() const { return count == 0; }
    int size() const { return count; }

    void enqueue(int value) {
        if (count == capacity) { grow(capacity == 0 ? 8 : capacity * 2); }
        int slot = head + count;
        if (slot >= capacity) { slot = slot - capacity; }
        items[slot] = value;
        count = count + 1;
    }

    int dequeue() {
        int value = items[head];
        head = head + 1;
        if (head >= capacity) { head = 0; }
        count = count - 1;
        return value;
    }

    int front() const { return items[head]; }

    // Reads the element that is 'offset' places behind the front, without removing anything.
    int peekAt(int offset) const {
        int slot = head + offset;
        if (slot >= capacity) { slot = slot - capacity; }
        return items[slot];
    }

    void clear() {
        head = 0;
        count = 0;
    }

private:
    void grow(int wanted) {
        int* grown = new int[wanted];
        for (int i = 0; i < count; i = i + 1) {
            int slot = head + i;
            if (slot >= capacity) { slot = slot - capacity; }
            grown[i] = items[slot];
        }
        delete[] items;
        items = grown;
        capacity = wanted;
        head = 0;
    }

    void copyFrom(const IntQueue& other) {
        capacity = other.capacity;
        count = other.count;
        head = 0;
        if (capacity > 0) {
            items = new int[capacity];
            for (int i = 0; i < count; i = i + 1) { items[i] = other.peekAt(i); }
        }
    }

    int* items;
    int capacity;
    int head;
    int count;
};

} // namespace vh

#endif
