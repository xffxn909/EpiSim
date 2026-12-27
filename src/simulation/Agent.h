#pragma once
#include <array>
#include <cstdint>
#include <vector>

namespace epi {
constexpr float fieldWidth = 900, fieldHeight = 570;
constexpr int ticksPerSecond = 60;
enum Health { Healthy, Infected, Recovered, Immune, Dead };
using Counts = std::array<int, Dead + 1>;

struct Point {
    float x = 0, y = 0;
};

inline float distanceSquared(Point a, Point b) {
    float dx = a.x - b.x, dy = a.y - b.y;
    return dx * dx + dy * dy;
}

// Fixed traits, from the least significant bit to the most significant bit.
namespace traitMask {
constexpr std::uint8_t doctor = 1 << 0;
constexpr std::uint8_t speed = 0b00000110;
constexpr std::uint8_t turning = 0b00011000;
constexpr std::uint8_t immune = 1 << 5;
constexpr std::uint8_t limitedSpeed = 1 << 6;
constexpr std::uint8_t priority = 1 << 7;
} // namespace traitMask

struct Agent {
    Point position{}, velocity{};
    // Four recent positions, newest first. Sampled every four ticks.
    std::array<Point, 4> trail{};
    std::uint8_t traits = 0;
    Health health = Healthy;
    int infectedAt = -1, helpedAt = -1, diedAt = -1;
    int treatedBy = -1, target = -1;
    int parent = -1;
    bool isDoctor() const { return traits & traitMask::doctor; }
    bool canTreat() const { return isDoctor() && health != Infected && health != Dead; }
    int speedLevel() const { return (traits & traitMask::speed) >> 1; }
    int movementStyle() const { return (traits & traitMask::turning) >> 3; }
    bool hasImmunity() const { return traits & traitMask::immune; }
    bool hasLimitedSpeed() const { return traits & traitMask::limitedSpeed; }
    bool hasPriority() const { return traits & traitMask::priority; }
};
} // namespace epi
