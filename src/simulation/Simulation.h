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
};

struct Recovery {
    int due, id;
    bool before(Recovery other) const { return due < other.due; }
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
    int doctorCursor = 0, doctorCredit = 0;
    void moveAgents();
    void processContacts();
    void finishRecoveries();
    void scheduleDoctorTurns();
    void discardExpiredEntries();
    void dispatchNextDoctor();

  public:
    Settings settings;
    int tick = 0, assisted = 0, lastDoctor = -1, lastPatient = -1;
    bool bruteForce = false;
    std::vector<Agent> agents;
    ContactSearch search;
    ContactGroups groups;
    TransmissionGraph graph;
    BinaryHeap<Recovery> recoveries;
    BinaryHeap<Request> requests;
    PopulationHistory history;
    Counts counts{};

    explicit Simulation(Settings options = {});
    void step();
    bool infect(int id, int source = -1);
    void refreshSearch();
};
} // namespace epi
