#include "CoreChecks.h"
using namespace epi;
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
    checkSearches({{{0, 0}}, {{17, 0}}, {{900, 570}}, {{899, 570}}});
    std::mt19937 random(42);
    for (int count : {1, 8, 9, 200, 1000, 2000}) {
        std::vector<Agent> agents(count);
        for (Agent& agent : agents)
            agent.position = {float(random() % 901), float(random() % 571)};
        if (count > 8) {
            agents[0].position = {449, 285};
            agents[1].position = {466, 285};
        }
        checkSearches(agents);
    }
    std::cout << "Spatial search passed 9 fixtures\n";
}

void testMotionAndEvents() {
    Simulation sim({2, 0, 1, 0, 1});
    auto& agent = sim.agents[1];
    agent.position = {8.1f, 200.f};
    agent.velocity = {-42, 0};
    sim.agents[0].position = {650, 300};
    require(!sim.infect(-1) && !sim.infect(2) && !sim.infect(1, 1), "Reject invalid graph endpoints");
    require(sim.infect(1), "Seed failed");
    sim.step();
    require(agent.velocity.x > 0 && agent.trail[0].x == 8.1f, "Trail lost the bounce");
    for (int i = 1; i < 481; ++i)
        sim.step();
    require(sim.assisted == 1 && agent.health == Recovered, "Doctor did not help");
    require(sim.recoveries.empty() && sim.requests.empty(), "Expired entry still visible");
    for (int bits = 0; bits < 256; ++bits) {
        agent.traits = static_cast<std::uint8_t>(bits);
        int decoded = agent.isDoctor() + 2 * agent.speedLevel() + 8 * agent.movementStyle() +
                      32 * agent.hasImmunity() + 64 * agent.hasLimitedSpeed() +
                      128 * agent.hasPriority();
        require(decoded == bits, "Trait byte mismatch");
    }
    std::cout << "Trail, event cleanup and all 256 trait bytes passed\n";
}

int main() {
    testMotionAndEvents();
    testSpatialSearch();
    testStructures();
    testSimulation();
}
