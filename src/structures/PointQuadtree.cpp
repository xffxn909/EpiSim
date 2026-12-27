#include "PointQuadtree.h"

namespace epi {
void PointQuadtree::rebuild(const std::vector<Agent>& population) {
    nodes.clear();
    nodes.push_back({{0, 0, fieldWidth, fieldHeight}});
    nextId.resize(population.size());
    for (int id = 0; id < int(population.size()); ++id)
        if (population[id].health != Dead)
            insert(0, id, 0, population);
}

void PointQuadtree::insert(int nodeId, int id, int depth, const std::vector<Agent>& population) {
    if (nodes[nodeId].firstChild < 0 && nodes[nodeId].count == capacity && depth < maxDepth)
        split(nodeId, depth, population);

    Node& node = nodes[nodeId];
    if (node.firstChild < 0) {
        nextId[id] = node.head;
        node.head = id;
        ++node.count;
        return;
    }
    Point p = population[id].position;
    const auto& r = node.region;
    int column = p.x >= r.x + r.width / 2;
    int row = p.y >= r.y + r.height / 2;
    insert(node.firstChild + 2 * row + column, id, depth + 1, population);
}

void PointQuadtree::split(int nodeId, int depth, const std::vector<Agent>& population) {
    // Use indexes across push_back because vector growth can move every node.
    Region r = nodes[nodeId].region;
    float w = r.width / 2, h = r.height / 2;
    nodes[nodeId].firstChild = int(nodes.size());
    for (int row = 0; row < 2; ++row)
        for (int column = 0; column < 2; ++column)
            nodes.push_back({{r.x + column * w, r.y + row * h, w, h}});

    int id = nodes[nodeId].head;
    while (id >= 0) {
        int following = nextId[id];
        insert(nodeId, id, depth, population);
        id = following;
    }
}

void PointQuadtree::collect(int nodeId, Point center, float radius, std::vector<int>& result) const {
    const Node& node = nodes[nodeId];
    if (!node.region.overlaps(center, radius))
        return;
    if (node.firstChild < 0) {
        for (int id = node.head; id >= 0; id = nextId[id])
            result.push_back(id);
    } else {
        for (int i = 0; i < 4; ++i)
            collect(node.firstChild + i, center, radius, result);
    }
}

void PointQuadtree::findCandidates(Point center, float radius, std::vector<int>& result) const {
    result.clear();
    if (!nodes.empty())
        collect(0, center, radius, result);
}
} // namespace epi
