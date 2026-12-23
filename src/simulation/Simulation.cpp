#include "Simulation.h"
#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace epi {
static int checkedPopulation(Settings s) {
    if (s.population < 1 || s.population > 2000 || s.doctors < 0 || s.doctors > s.population ||
        s.immunityPercent < 0 || s.immunityPercent > 100 || s.initialCases < 0)
        throw std::invalid_argument("Invalid scenario settings");
    return s.population;
}

Simulation::Simulation(Settings options)
    : random(options.seed), pendingParent(checkedPopulation(options), -1), settings(options),
      agents(options.population), groups(options.population), graph(options.population) {
    std::vector<int> order(settings.population);
    std::iota(order.begin(), order.end(), 0);
    std::shuffle(order.begin(), order.end(), random);
    int immuneCount = settings.population * settings.immunityPercent / 100;
    for (int i = 0; i < settings.population; ++i) {
        int id = order[i];
        Agent& agent = agents[id];
        agent.position = {float(9 + random() % 883), float(9 + random() % 553)};
        // Doctors have stable IDs. Immunity is independently shuffled.
        agent.trail.fill(agent.position);
        agent.traits = random() & (traitMask::speed | traitMask::turning | traitMask::priority);
        if (id < settings.doctors)
            agent.traits |= traitMask::doctor;
        if (random() % 10 == 0)
            agent.traits |= traitMask::limitedSpeed;
        if (i < immuneCount)
            agent.traits |= traitMask::immune;
        agent.health = agent.hasImmunity() ? Immune : Healthy;
        ++counts[agent.health];

        float angle = (random() % 6284) * 0.001f;
        float speed = (21 + 9 * agent.speedLevel()) * (agent.hasLimitedSpeed() ? 0.3f : 1.f);
        agent.velocity = {speed * std::cos(angle), speed * std::sin(angle)};
    }
    int seeds = std::min(settings.initialCases, counts[Healthy]);
    for (int i = 0; i < seeds; ++i)
        infect(order[immuneCount + i]);
    refreshSearch();
    for (auto [a, b] : search.pairs)
        groups.join(a, b);
    history.record(counts);
}

void Simulation::refreshSearch() {
    search.run(agents, bruteForce);
    if (bruteForce)
        search.tree.rebuild(agents); // Keep the optional overlay available.
}

bool Simulation::infect(int id, int source) {
    if (id < 0 || id >= settings.population || source < -1 || source >= settings.population)
        return false;
    if (source >= 0 && agents[source].health != Infected)
        return false;
    Agent& agent = agents[id];
    if (agent.health != Healthy)
        return false;
    agent.health = Infected;
    agent.parent = source;
    agent.infectedAt = tick;
    --counts[Healthy];
    ++counts[Infected];
    if (source >= 0)
        graph.children[source].push_back(id);
    recoveries.push({tick + 18 * ticksPerSecond, id});
    requests.push({agent.hasPriority() ? 2 : 1, tick, id});
    return true;
}

static void advanceAxis(float& coordinate, float& velocity, float limit) {
    coordinate += velocity / ticksPerSecond;
    if (coordinate < 8 || coordinate > limit - 8) {
        coordinate = std::clamp(coordinate, 8.f, limit - 8);
        velocity = -velocity;
    }
}

void Simulation::moveAgents() {
    for (int id = 0; id < settings.population; ++id) {
        Agent& agent = agents[id];
        if ((tick - 1) % 4 == 0) {
            auto& trail = agent.trail;
            std::copy_backward(trail.begin(), trail.end() - 1, trail.end());
            trail.front() = agent.position;
        }
        // Four turning styles. Stagger the updates to keep paths continuous.
        if ((tick + id) % 30 == 0) {
            float turn = (int(random() % 201) - 100) * 0.001f * agent.movementStyle();
            float c = std::cos(turn), s = std::sin(turn);
            Point v = agent.velocity;
            agent.velocity = {c * v.x - s * v.y, s * v.x + c * v.y};
        }
        advanceAxis(agent.position.x, agent.velocity.x, fieldWidth);
        advanceAxis(agent.position.y, agent.velocity.y, fieldHeight);
    }
}

void Simulation::processContacts() {
    refreshSearch();
    std::fill(pendingParent.begin(), pendingParent.end(), -1);
    for (auto [a, b] : search.pairs) {
        groups.join(a, b);
        if (agents[b].health == Infected)
            std::swap(a, b);
        if (agents[a].health == Infected && agents[b].health == Healthy && pendingParent[b] < 0 &&
            random() % 10 == 0)
            pendingParent[b] = a;
    }
    // Commit together. A new case cannot pass the token on in the same tick.
    for (int id = 0; id < settings.population; ++id)
        if (pendingParent[id] >= 0)
            infect(id, pendingParent[id]);
}

void Simulation::finishRecoveries() {
    while (!recoveries.empty() && recoveries.top().due <= tick) {
        Agent& agent = agents[recoveries.pop().id];
        if (agent.health != Infected)
            continue; // An earlier assistance event won.
        agent.health = Recovered;
        --counts[Infected];
        ++counts[Recovered];
    }
    discardExpiredEntries();
}

void Simulation::discardExpiredEntries() {
    while (!requests.empty() && agents[requests.top().id].health != Infected)
        requests.pop();
    while (!recoveries.empty() && agents[recoveries.top().id].health != Infected)
        recoveries.pop();
}

void Simulation::scheduleDoctorTurns() {
    // Distribute turns across a six-second cycle. Assistance is remote.
    int doctors = settings.doctors;
    doctorCredit += doctors;
    while (doctorCredit >= 6 * ticksPerSecond) {
        doctorCredit -= 6 * ticksPerSecond;
        dispatchNextDoctor();
    }
}

void Simulation::dispatchNextDoctor() {
    int doctor = doctorCursor++ % settings.doctors;
    if (agents[doctor].health == Infected || requests.empty())
        return;
    int patient = requests.pop().id;
    agents[patient].helpedAt = tick;
    recoveries.push({tick + 2 * ticksPerSecond, patient});
    lastDoctor = doctor;
    lastPatient = patient;
    discardExpiredEntries();
    ++assisted;
}

void Simulation::step() {
    ++tick;
    moveAgents();
    finishRecoveries();
    if (tick % 6 == 0)
        processContacts();
    scheduleDoctorTurns();
    if (tick % 30 == 0)
        history.record(counts);
}
} // namespace epi
