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
        if (population[i].health == Dead)
            continue;
        Point center = population[i].position;
        auto checkPair = [&](int j) {
            ++checks;
            if (distanceSquared(center, population[j].position) <= radius * radius)
                pairs.emplace_back(i, j);
        };
        if (bruteForce) {
            for (int j = i + 1; j < n; ++j)
                if (population[j].health != Dead)
                    checkPair(j);
        } else {
            auto firstMatch = pairs.size();
            tree.findCandidates(center, radius, candidates);
            for (int j : candidates)
                if (j > i)
                    checkPair(j);
            // The first ID is already ordered. Only sort its matching neighbors.
            if (pairs.size() > firstMatch + 1)
                std::sort(pairs.begin() + firstMatch, pairs.end());
        }
    }
    milliseconds = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
}
} // namespace epi
