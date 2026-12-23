#pragma once
#include "structures/PointQuadtree.h"
#include <utility>

namespace epi {
struct ContactSearch {
    static constexpr float radius = 17;
    PointQuadtree tree;
    std::vector<int> candidates;
    std::vector<std::pair<int, int>> pairs;
    int checks = 0;
    double milliseconds = 0;
    void run(const std::vector<Agent>& population, bool bruteForce);
};
} // namespace epi
