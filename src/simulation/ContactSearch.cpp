#include "ContactSearch.h"
#include <algorithm>
#include <chrono>

namespace epi {
void ContactSearch::run(const std::vector<Agent>& population, bool bruteForce) {
    using Clock = std::chrono::steady_clock;
    auto start = Clock::now();
    checks = 0;
    pairs.clear();
    if (!bruteForce)
        tree.rebuild(population);
    int n = int(population.size());
    for (int i = 0; i < n; ++i) {
        Point center = population[i].position;
        auto checkPair = [&](int j) {
            ++checks;
            if (distanceSquared(center, population[j].position) <= radius * radius)
                pairs.emplace_back(i, j);
        };
        if (bruteForce) {
            for (int j = i + 1; j < n; ++j)
                checkPair(j);
        } else {
            tree.findCandidates(center, radius, candidates);
            for (int j : candidates)
                if (j > i)
                    checkPair(j);
        }
    }
    // Both methods must process events in the same order for deterministic replay.
    if (!bruteForce)
        std::sort(pairs.begin(), pairs.end());
    milliseconds = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}
} // namespace epi
