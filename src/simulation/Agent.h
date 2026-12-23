#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace epi {
constexpr float fieldWidth = 900, fieldHeight = 570;
constexpr int ticksPerSecond = 60;
enum Health { Healthy, Infected, Recovered, Immune };
using Counts = std::array<int, 4>;

struct Point {
    float x = 0, y = 0;
};

inline float distanceSquared(Point a, Point b) {
    float dx = a.x - b.x, dy = a.y - b.y;
    return dx * dx + dy * dy;
}

struct Agent {
    Point position, velocity;
    std::uint8_t traits = 0;
    Health health = Healthy;
    int infectedAt = -1, helpedAt = -1;
    int parent = -1;
    bool isDoctor() const { return traits & 1; }
    int speedLevel() const { return (traits >> 1) & 3; }
    int movementStyle() const { return (traits >> 3) & 3; }
    bool hasImmunity() const { return traits & 32; }
    bool staysHome() const { return traits & 64; }
    bool priority() const { return traits & 128; }
};
} // namespace epi
