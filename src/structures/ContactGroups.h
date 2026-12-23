#pragma once
#include <algorithm>
#include <numeric>
#include <vector>

namespace epi {
// Cumulative contacts only. Leaving a region never splits a group.
class ContactGroups {
    std::vector<int> parent, sizes;

  public:
    int count, largest;
    explicit ContactGroups(int n = 0) : parent(n), sizes(n, 1), count(n), largest(n ? 1 : 0) {
        std::iota(parent.begin(), parent.end(), 0);
    }

    int root(int id) {
        while (id != parent[id]) {
            parent[id] = parent[parent[id]];
            id = parent[id];
        }
        return id;
    }

    void join(int a, int b) {
        a = root(a);
        b = root(b);
        if (a == b)
            return;
        if (sizes[a] < sizes[b])
            std::swap(a, b);
        parent[b] = a;
        sizes[a] += sizes[b];
        largest = std::max(largest, sizes[a]);
        --count;
    }
};
} // namespace epi
