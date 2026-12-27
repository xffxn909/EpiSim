#include "Simulation.h"
#include <algorithm>
#include <cmath>

namespace epi {
int Simulation::availableDoctors() const {
    return int(std::count_if(agents.begin(), agents.begin() + settings.doctors,
                             [](const Agent& agent) { return agent.canTreat(); }));
}

void Simulation::checkUntreatedCases() {
    while (!riskChecks.empty() && riskChecks.top().due <= tick) {
        RiskCheck check = riskChecks.pop();
        Agent& patient = agents[check.id];
        if (patient.health != Infected)
            continue;
        // Fictional rule: surviving a check leaves the person infected.
        if (random() % 4 != 0) {
            riskChecks.push({tick + riskInterval, check.id});
            continue;
        }
        patient.health = Dead;
        patient.diedAt = tick;
        patient.velocity = {};
        patient.target = -1;
        patient.trail.fill(patient.position);
        --counts[Infected];
        ++counts[Dead];
    }
}

void Simulation::treatNearbyPatients() {
    // Each doctor can treat one person per contact sample. Only patients
    // already within reach enter that doctor's priority queue.
    for (int id = 0; id < settings.doctors; ++id) {
        const Agent& doctor = agents[id];
        if (!doctor.canTreat() || doctor.helpedAt == tick)
            continue;
        BinaryHeap<Request> waiting;
        constexpr float reach = ContactSearch::radius;
        search.tree.findCandidates(doctor.position, reach, neighbors);
        for (int other : neighbors) {
            const Agent& patient = agents[other];
            if (patient.health == Infected &&
                distanceSquared(doctor.position, patient.position) <= reach * reach)
                waiting.push({patient.hasPriority(), patient.infectedAt, other});
        }
        if (waiting.empty())
            continue;
        lastDoctor = id;
        lastPatient = waiting.top().id;
        Agent& patient = agents[lastPatient];
        patient.health = Recovered;
        patient.helpedAt = tick;
        patient.treatedBy = id;
        --counts[Infected];
        ++counts[Recovered];
        ++assisted;
    }
    // Keep the next check in the dashboard accurate after a treatment.
    while (!riskChecks.empty() && agents[riskChecks.top().id].health != Infected)
        riskChecks.pop();
}

static void steer(Agent& agent, Point target, bool away) {
    float dx = target.x - agent.position.x, dy = target.y - agent.position.y;
    float distance = std::sqrt(dx * dx + dy * dy);
    if (distance == 0)
        return;
    float speed = std::hypot(agent.velocity.x, agent.velocity.y);
    float scale = (away ? -speed : speed) / distance;
    agent.velocity = {dx * scale, dy * scale};
}

void Simulation::chooseDirections() {
    bool doctorsAvailable = availableDoctors() > 0;
    for (Agent& agent : agents) {
        agent.target = -1;
        if (counts[Infected] == 0)
            continue;
        bool needsDoctor = agent.health == Infected;
        if (needsDoctor && !doctorsAvailable)
            continue;
        bool avoid = agent.health == Healthy && !agent.isDoctor();
        if (!needsDoctor && !avoid && !agent.canTreat())
            continue;
        float radius = avoid ? avoidanceRadius : careRadius;
        float bestSquared = radius * radius;
        search.tree.findCandidates(agent.position, radius, neighbors);
        for (int id : neighbors) {
            const Agent& other = agents[id];
            bool matches = needsDoctor ? other.canTreat() : other.health == Infected;
            if (!matches)
                continue;
            float squared = distanceSquared(agent.position, other.position);
            bool winsTie = squared == bestSquared && (agent.target < 0 || id < agent.target);
            if (squared < bestSquared || winsTie) {
                bestSquared = squared;
                agent.target = id;
            }
        }
        if (agent.target >= 0)
            steer(agent, agents[agent.target].position, avoid);
    }
}
} // namespace epi
