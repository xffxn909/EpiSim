#pragma once
#include "ContactSearch.h"
#include "structures/BinaryHeap.h"
#include "structures/ContactGroups.h"
#include "structures/TransmissionGraph.h"
#include <random>

namespace epi {
struct Settings {
    int population = 400;
    int initialCases = 8;
    int doctors = 5;
    int immunityPercent = 15;
    unsigned seed = 42;
    int discoveryThreshold = 40;
};

struct RiskCheck {
    int due, id;
    bool before(RiskCheck other) const { return due < other.due; }
};

struct Request {
    int priority, joined, id;
    bool before(Request other) const {
        if (priority != other.priority)
            return priority > other.priority;
        if (joined != other.joined)
            return joined < other.joined;
        return id < other.id;
    }
};

struct PopulationHistory {
    static constexpr int capacity = 121;
    std::array<Counts, capacity> samples{};
    int head = 0, size = 0;
    void record(Counts counts) {
        samples[head] = counts;
        head = (head + 1) % capacity;
        if (size < capacity)
            ++size;
    }
    Counts at(int i) const { return samples[(head - size + i + capacity) % capacity]; }
};

class Simulation {
    std::mt19937 random;
    std::vector<int> pendingParent;
    int nextPendingCase = -1;
    std::vector<int> neighbors;
    void moveAgents();
    void processContacts();
    void applyPendingCases(int start);
    void checkUntreatedCases();
    void treatNearbyPatients();
    void chooseDirections();

  public:
    static constexpr float careRadius = 120, avoidanceRadius = 50;
    static constexpr int riskInterval = 15 * ticksPerSecond;
    Settings settings;
    int discoveredAt = -1;
    int tick = 0, assisted = 0, lastDoctor = -1, lastPatient = -1;
    bool bruteForce = false;
    std::vector<Agent> agents;
    ContactSearch search;
    ContactGroups groups;
    TransmissionGraph graph;
    BinaryHeap<RiskCheck> riskChecks;
    PopulationHistory history;
    Counts counts{};

    explicit Simulation(Settings options = {});
    bool discovered() const { return discoveredAt >= 0; }
    int availableDoctors() const;
    void step();
    bool infect(int id, int source = -1);
    void refreshSearch();
};
} // namespace epi
