#pragma once
#include "simulation/Simulation.h"
#include <iostream>
#include <stdexcept>
#include <numeric>

inline void require(bool ok, const char* message) {
    if (!ok)
        throw std::runtime_error(message);
}

inline void testStructures() {
    using namespace epi;
    BinaryHeap<RiskCheck> schedule;
    for (int t : {17, 3, 4, 12, 0, 1})
        schedule.push({t, 0});
    for (int t : {0, 1, 3, 4, 12, 17})
        require(schedule.pop().due == t, "Heap order");
    BinaryHeap<Request> requests;
    requests.push({1, 1, 0});
    requests.push({2, 8, 1});
    requests.push({2, 2, 2});
    require(requests.pop().id == 2 && requests.pop().id == 1, "Priority then time");
    ContactGroups groups(5);
    groups.join(1, 2);
    groups.join(3, 4);
    groups.join(4, 2);
    groups.join(2, 1);
    require(groups.count == 2 && groups.largest == 4, "Group size");
    TransmissionGraph graph(5);
    graph.children[0] = {1, 2};
    graph.children[2] = {3};
    require(graph.generation(3, 0) == 2 && graph.generation(4, 0) == -1, "BFS");
    require(graph.countDescendants(0) == 3, "DFS");
    PopulationHistory history;
    for (int i = 0; i < 200; ++i)
        history.record({i, 0, 0, 0});
    require(history.at(0)[0] == 79 && history.at(120)[0] == 199, "History wrap");
    std::cout << "Heap, graph, group and history checks passed\n";
}

inline void testSimulation() {
    using namespace epi;
    Simulation indexed, reference;
    reference.bruteForce = true;
    for (int i = 0; i < 1800; ++i) {
        indexed.step();
        reference.step();
        require(indexed.counts == reference.counts, "Replay mismatch");
        require(indexed.discoveredAt == reference.discoveredAt, "Discovery replay mismatch");
        if (!indexed.discovered())
            require(indexed.counts[Infected] < indexed.settings.discoveryThreshold, "Late discovery");
        if (indexed.discoveredAt == indexed.tick)
            require(indexed.counts[Infected] == indexed.settings.discoveryThreshold,
                    "Wrong trigger count");
        require(indexed.search.pairs == reference.search.pairs, "Pair mismatch");
    }
    require(indexed.graph.children == reference.graph.children, "History mismatch");
    require(indexed.assisted > 0 && indexed.counts[Recovered] > 0, "Assistance and recovery");
    Counts tally{};
    for (auto& agent : indexed.agents) {
        ++tally[agent.health];
        if (agent.health == Recovered)
            require(agent.treatedBy >= 0 && indexed.agents.at(agent.treatedBy).isDoctor(),
                    "Every recovery needs a doctor");
        require(!agent.hasImmunity() || agent.health == Immune, "Immunity changed");
    }
    require(tally == indexed.counts && tally[Immune] == 60, "State totals");
    Simulation quiet({100, 0, 0, 0, 1});
    for (int i = 0; i < 300; ++i)
        quiet.step();
    require(quiet.counts[Healthy] == 100, "Unseeded run");
    require(quiet.infect(0) && !quiet.infect(0), "Seed once");
    std::cout << "1800 replay ticks and population checks passed\n";
    Simulation dense({2000, 8, 5, 15, 42});
    ContactSearch brute;
    brute.run(dense.agents, true);
    require(brute.pairs == dense.search.pairs, "Benchmark mismatch");
    std::cout << "2000 agents: " << dense.search.checks << " vs " << brute.checks << " checks, "
              << brute.pairs.size() << " matching contacts\n";
}
