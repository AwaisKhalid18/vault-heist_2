#ifndef VH_CORE_DS_DYNARRAY_H
#define VH_CORE_DS_DYNARRAY_H

// Vault Heist — engine container library.
//
// The STL is not available to this project, so every container the engine needs is written
// here by hand. DynArray is the growable sequence that replaces std::vector: it owns a raw
// heap block, doubles the block when it runs out of room, and copies deeply so that nested
// arrays (an adjacency list is a DynArray of DynArray) behave correctly.
//
// Amortised cost of append is O(1): the doubling policy means n appends perform at most
// 2n element copies in total.

namespace vh {

template <class T>
class DynArray {
public:
    DynArray() : items(0), count(0), capacity(0) {}

    explicit DynArray(int initialCapacity) : items(0), count(0), capacity(0) {
        if (initialCapacity > 0) { reserve(initialCapacity); }
    }

    DynArray(const DynArray<T>& other) : items(0), count(0), capacity(0) {
        copyFrom(other);
    }

    DynArray<T>& operator=(const DynArray<T>& other) {
        if (this != &other) {
            release();
            copyFrom(other);
        }
        return *this;
    }

    ~DynArray() { release(); }

    int size() const { return count; }
    bool isEmpty() const { return count == 0; }

    T& operator[](int index) { return items[index]; }
    const T& operator[](int index) const { return items[index]; }

    T& at(int index) { return items[index]; }
    const T& at(int index) const { return items[index]; }

    T& last() { return items[count - 1]; }
    const T& last() const { return items[count - 1]; }

    void push(const T& value) {
        if (count == capacity) { reserve(capacity == 0 ? 4 : capacity * 2); }
        items[count] = value;
        count = count + 1;
    }

    // Removes and returns the final element. The caller must know the array is non-empty.
    T pop() {
        count = count - 1;
        return items[count];
    }

    void clear() { count = 0; }

    // Grows or shrinks to exactly n elements, filling any new slots with fillValue.
    void resize(int n, const T& fillValue) {
        if (n > capacity) { reserve(n); }
        for (int i = count; i < n; i = i + 1) { items[i] = fillValue; }
        count = n;
    }

    // Overwrites every existing element with value, keeping the current length.
    void fill(const T& value) {
        for (int i = 0; i < count; i = i + 1) { items[i] = value; }
    }

    void reverse() {
        int left = 0;
        int right = count - 1;
        while (left < right) {
            T temp = items[left];
            items[left] = items[right];
            items[right] = temp;
            left = left + 1;
            right = right - 1;
        }
    }

    // Linear scan. Used on the small campaign graphs where a scan is cheaper than the
    // bookkeeping a lookup structure would need.
    bool contains(const T& value) const {
        for (int i = 0; i < count; i = i + 1) {
            if (items[i] == value) { return true; }
        }
        return false;
    }

    int indexOf(const T& value) const {
        for (int i = 0; i < count; i = i + 1) {
            if (items[i] == value) { return i; }
        }
        return -1;
    }

    void reserve(int wanted) {
        if (wanted <= capacity) { return; }
        T* grown = new T[wanted];
        for (int i = 0; i < count; i = i + 1) { grown[i] = items[i]; }
        delete[] items;
        items = grown;
        capacity = wanted;
    }

private:
    void copyFrom(const DynArray<T>& other) {
        count = other.count;
        capacity = other.capacity;
        items = 0;
        if (capacity > 0) {
            items = new T[capacity];
            for (int i = 0; i < count; i = i + 1) { items[i] = other.items[i]; }
        }
    }

    void release() {
        delete[] items;
        items = 0;
        count = 0;
        capacity = 0;
    }

    T* items;
    int count;
    int capacity;
};

typedef DynArray<int> IntArray;
typedef DynArray<long long> LongArray;
typedef DynArray<bool> BoolArray;

} // namespace vh

#endif
