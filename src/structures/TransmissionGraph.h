#pragma once
#include <queue>
#include <vector>

namespace epi {
// One incoming edge per non-seed agent. Recovery is permanent in this model.
struct TransmissionGraph {
    std::vector<std::vector<int>> children;
    explicit TransmissionGraph(int n = 0) : children(n) {}

    int generation(int target, int origin) const {
        std::queue<std::pair<int, int>> frontier;
        frontier.emplace(origin, 0);
        while (!frontier.empty()) {
            auto [id, distance] = frontier.front();
            frontier.pop();
            if (id == target)
                return distance;
            for (int child : children[id])
                frontier.emplace(child, distance + 1);
        }
        return -1;
    }

    int countDescendants(int start) const {
        std::vector<int> stack{start};
        int count = 0;
        while (!stack.empty()) {
            int id = stack.back();
            stack.pop_back();
            for (int child : children[id]) {
                ++count;
                stack.push_back(child);
            }
        }
        return count;
    }
};
} // namespace epi
