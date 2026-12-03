#ifndef VH_CORE_DS_INTSTACK_H
#define VH_CORE_DS_INTSTACK_H

#include "DynArray.h"

// LIFO stack of vertex ids. The iterative DFS uses it so that the traversal order the player
// sees on screen is produced by a real stack they can watch, rather than by a recursion the
// interface cannot show. peekAt() lets the state panel print the stack bottom-to-top.

namespace vh {

class IntStack {
public:
    IntStack() {}

    bool isEmpty() const { return items.size() == 0; }
    int size() const { return items.size(); }

    void push(int value) { items.push(value); }
    int pop() { return items.pop(); }
    int top() const { return items.at(items.size() - 1); }

    int peekAt(int indexFromBottom) const { return items.at(indexFromBottom); }

    void clear() { items.clear(); }

private:
    IntArray items;
};

} // namespace vh

#endif
