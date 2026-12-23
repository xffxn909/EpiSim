#include "simulation/ContactSearch.h"
#include <iostream>
#include <random>
#include <stdexcept>

using namespace epi;
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void checkSearches(const std::vector<Agent>& agents) {
    ContactSearch indexed, reference;
    indexed.run(agents, false);
    reference.run(agents, true);
    require(indexed.pairs == reference.pairs, "Contact mismatch");
    require(indexed.checks <= reference.checks, "Duplicate checks");
}

void testSpatialSearch() {
    checkSearches({});
    checkSearches(std::vector<Agent>(64));
    checkSearches({{{0,0}}, {{17,0}}, {{900,570}}, {{899,570}}});
    std::mt19937 random(42);
    for (int count : {1, 8, 9, 200, 1000, 2000}) {
        std::vector<Agent> agents(count);
        for (Agent& agent : agents)
            agent.position = {float(random()%901), float(random()%571)};
        if (count > 8) {
            agents[0].position = {449,285};
            agents[1].position = {466,285};
        }
        checkSearches(agents);
    }
    std::cout << "Spatial search passed 9 fixtures\n";
}

int main() {
    testSpatialSearch();
}
