#pragma once
#include "simulation/Agent.h"
#include <array>

namespace epi {
struct Region {
    float x, y, width, height;
    bool overlaps(Point center, float radius) const {
        return center.x + radius >= x && center.x - radius <= x + width && center.y + radius >= y &&
               center.y - radius <= y + height;
    }
};

// IDs are offsets in the population vector. A leaf owns a chain of IDs.
// Reusing the node pool avoids per-particle allocations on every rebuild.
class PointQuadtree {
    struct Node {
        Region region;
        int firstChild = -1;
        int head = -1;
        int count = 0;
    };
    static constexpr int capacity = 8, maxDepth = 8;
    std::vector<Node> nodes;
    std::vector<int> nextId;

    void insert(int nodeId, int id, int depth, const std::vector<Agent>& population);
    void split(int nodeId, int depth, const std::vector<Agent>& population);
    void collect(int nodeId, Point center, float radius, std::vector<int>& result) const;

  public:
    void rebuild(const std::vector<Agent>& population);
    void findCandidates(Point center, float radius, std::vector<int>& result) const;
    template <class DrawRegion> void forEachLeaf(DrawRegion draw) const {
        for (const auto& node : nodes)
            if (node.firstChild < 0)
                draw(node.region);
    }
};
} // namespace epi
