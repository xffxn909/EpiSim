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
    Simulation sim({2, 0, 1, 0, 1, 1});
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
    require(sim.assisted == 0 && agent.health == Infected, "No remote treatment");
    sim.agents[0].position = agent.position;
    for (int i = 0; i < 12; ++i)
        sim.step();
    require(sim.assisted == 1 && agent.health == Recovered, "Doctor did not help");
    require(sim.riskChecks.empty() && agent.treatedBy == 0, "Expired entry still visible");
    for (int bits = 0; bits < 256; ++bits) {
        agent.traits = static_cast<std::uint8_t>(bits);
        int decoded = agent.isDoctor() + 2 * agent.speedLevel() + 8 * agent.movementStyle() +
                      32 * agent.hasImmunity() + 64 * agent.hasLimitedSpeed() +
                      128 * agent.hasPriority();
        require(decoded == bits, "Trait byte mismatch");
    }
    std::cout << "Trail, event cleanup and all 256 trait bytes passed\n";
}

static void advance(Simulation& sim, int ticks) {
    for (int i = 0; i < ticks; ++i)
        sim.step();
}

void testDiscoveryBatch() {
    // Both runs have exactly the same contacts. The control run shows how
    // many infections the entire sample produced before the response.
    Simulation sim({120, 20, 0, 0, 42, 21});
    for (Agent& agent : sim.agents) {
        agent.position = {300, 300};
        agent.velocity = {};
    }
    Simulation control = sim;
    control.settings.discoveryThreshold = 120;
    advance(sim, 5);
    require(!sim.discovered() && sim.counts[Infected] == 20, "Early batch discovery");
    sim.step();
    advance(control, 6);
    require(control.counts[Infected] > 21, "Fixture needs simultaneous cases");
    require(sim.discoveredAt == 6 && sim.counts[Infected] == 21, "Show exact discovery count");
    sim.step();
    require(sim.discoveredAt == 6 && sim.counts == control.counts, "Keep simultaneous cases");
    require(sim.graph.children == control.graph.children, "Keep original parents");
    require(sim.riskChecks.size() == control.riskChecks.size(), "One risk check per case");

    Simulation manual({5, 0, 0, 0, 42, 2});
    advance(manual, 59);
    manual.infect(0);
    require(!manual.infect(0) && !manual.discovered(), "Repeated click must not count twice");
    manual.infect(1);
    require(manual.discoveredAt == 59, "Manual threshold between contact samples");
    manual.infect(2);
    require(manual.discoveredAt == 59, "Keep first discovery time");
    for (int target : {9, 15, 40, 41, 137}) {
        Simulation run({400, 8, 5, 15, 42, target});
        while (!run.discovered() && run.tick < 1800) {
            require(run.counts[Infected] < target, "Late automatic discovery");
            run.step();
        }
        require(run.discoveredAt == run.tick && run.counts[Infected] == target,
                "Wrong automatic threshold");
    }
    std::cout << "Exact threshold, same-sample overflow and manual timing passed\n";
}

void testDiscovery() {
    Simulation custom({2000, 0, 0, 0, 42, 2000});
    for (int id = 0; id < 1999; ++id)
        custom.infect(id);
    require(!custom.discovered(), "Wait until the configured threshold");
    custom.infect(1999);
    require(custom.discovered(), "Discovery at 2000 active cases");

    Simulation sim({4, 0, 1, 0, 42, 2});
    auto& people = sim.agents;
    for (int id = 0; id < 4; ++id) {
        people[id].position = {100.f + id * 45.f, 100};
        people[id].velocity = {0, 25};
    }
    sim.infect(1);
    advance(sim, 6);
    require(!sim.discovered() && people[0].target < 0 && people[2].target < 0, "Early response");
    people[3].position = {500, 400};
    sim.infect(3);
    require(sim.discoveredAt == 6, "Manual discovery");
    advance(sim, 6);
    require(people[0].target == 1 && people[0].velocity.x > 0, "Doctor must approach");
    require(people[1].target == 0 && people[1].velocity.x < 0, "Patient must approach");
    require(people[2].target == 1 && people[2].velocity.x > 0, "Resident must move away");
    require(people[3].target < 0, "No distant target");
    advance(sim, 60);
    require(sim.counts[Recovered] == 1 && sim.discoveredAt == 6, "Discovery stays active");
    Simulation early({2, 0, 1, 0, 42, 2});
    early.infect(1);
    early.agents[0].position = early.agents[1].position;
    advance(early, 6);
    require(early.assisted == 0, "No treatment before discovery");

    Simulation boundary({2, 0, 1, 0, 42, 1});
    Agent& doctor = boundary.agents[0];
    Agent& patient = boundary.agents[1];
    doctor.velocity = patient.velocity = {};
    doctor.position = {100, 100};
    patient.position = {100 + Simulation::careRadius, 100};
    boundary.infect(1);
    advance(boundary, 6);
    require(doctor.target == 1 && patient.target == 0, "Include exactly the search radius");
    patient.position = {115, 115};
    advance(boundary, 6);
    require(patient.health == Infected, "No treatment in corners of contact square");
    patient.position = {100 + ContactSearch::radius, 100};
    advance(boundary, 6);
    require(patient.treatedBy == 0 && doctor.target < 0 && boundary.riskChecks.empty(),
            "Contact boundary and target cleanup");

    Simulation corner({3, 0, 1, 0, 42, 1});
    for (auto& agent : corner.agents)
        agent.velocity = {};
    corner.agents[0].position = {100, 100};
    corner.agents[1].position = {200, 200};
    corner.agents[2].position = {240, 240};
    corner.infect(1);
    advance(corner, 6);
    for (auto& agent : corner.agents)
        require(agent.target == -1, "Square corners lie outside search circles");
    std::cout << "Discovery, pursuit, avoidance and circular range passed\n";
}

void testDoctorOnlyCare() {
    Simulation sim({3, 0, 2, 0, 42, 1});
    for (auto& agent : sim.agents) {
        agent.position = {100, 100};
        agent.velocity = {};
    }
    sim.infect(0);
    sim.infect(2);
    sim.agents[0].traits &= ~traitMask::priority;
    sim.agents[2].traits |= traitMask::priority;
    require(sim.availableDoctors() == 1, "Infected doctors cannot treat");
    advance(sim, 6);
    require(sim.agents[2].treatedBy == 1 && sim.agents[0].health == Infected, "Local priority");
    advance(sim, 6);
    require(sim.agents[0].treatedBy == 1 && sim.availableDoctors() == 2, "Doctor needs another doctor");
    advance(sim, Simulation::riskInterval);
    require(sim.counts[Recovered] == 2 && sim.counts[Dead] == 0, "Ignore obsolete checks");

    Simulation alone({1, 1, 1, 0, 42, 1});
    advance(alone, 1800);
    require(alone.assisted == 0, "No self treatment");
    std::cout << "Doctor eligibility, local priority and permanent recovery passed\n";
}

void testUntreatedCases() {
    Simulation sim({24, 24, 0, 0, 42, 10});
    require(sim.discoveredAt == 0, "Starting cases count toward discovery");
    advance(sim, Simulation::riskInterval - 1);
    require(sim.counts[Infected] == 24, "Early death");
    advance(sim, 1);
    require(sim.counts[Dead] > 0 && sim.counts[Infected] > 0, "Risk check outcomes");
    int id = 0;
    while (sim.agents.at(id).health != Dead)
        ++id;
    const Agent& dead = sim.agents[id];
    Point resting = dead.position;
    require(!sim.infect(id) && dead.diedAt == sim.tick, "Death is final");
    advance(sim, 1200);
    require(distanceSquared(resting, dead.position) == 0 && dead.target < 0, "Dead person moved");
    require(sim.counts[Recovered] == 0 && sim.counts[Infected] + sim.counts[Dead] == 24,
            "Zero doctors means zero recoveries");
    int living = sim.counts[Infected];
    for (auto& agent : sim.agents)
        agent.position = resting;
    sim.refreshSearch();
    checkSearches(sim.agents);
    require(int(sim.search.pairs.size()) == living * (living - 1) / 2, "Only living contacts");
    Simulation history({2, 0, 0, 0, 42, 1});
    history.infect(0);
    history.infect(1, 0);
    history.agents[1].position = history.agents[0].position;
    advance(history, 6);
    advance(history, 60 * Simulation::riskInterval);
    require(history.counts[Dead] == 2 && history.search.pairs.empty(), "No living agents left");
    require(history.groups.count == 1 && history.graph.generation(1, 0) == 1,
            "Deaths must preserve contact and transmission history");
    std::cout << "Untreated cases, death and exclusion from searches passed\n";
}

int main() {
    testDiscoveryBatch();
    testDiscovery();
    testDoctorOnlyCare();
    testUntreatedCases();
    testMotionAndEvents();
    testSpatialSearch();
    testStructures();
    testSimulation();
}
