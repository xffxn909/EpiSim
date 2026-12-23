#pragma once
#include <algorithm>
#include <vector>

namespace epi {
// Each entry defines which of two items should be served first.
template <class Entry> class BinaryHeap {
    std::vector<Entry> items;

  public:
    bool empty() const { return items.empty(); }
    int size() const { return int(items.size()); }
    const Entry& top() const { return items.front(); }

    void push(Entry value) {
        items.push_back(value);
        int child = size() - 1;
        while (child > 0) {
            int parent = (child - 1) / 2;
            if (!items[child].before(items[parent]))
                break;
            std::swap(items[child], items[parent]);
            child = parent;
        }
    }

    Entry pop() {
        Entry first = top();
        items.front() = items.back();
        items.pop_back();
        int parent = 0;
        while (2 * parent + 1 < size()) {
            int child = 2 * parent + 1;
            if (child + 1 < size() && items[child + 1].before(items[child]))
                ++child;
            if (!items[child].before(items[parent]))
                break;
            std::swap(items[child], items[parent]);
            parent = child;
        }
        return first;
    }
};
} // namespace epi
