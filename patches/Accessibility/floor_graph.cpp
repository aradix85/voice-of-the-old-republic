// A nav graph over the walkmesh floor — see floor_graph.h.

#include "floor_graph.h"

#include <algorithm>
#include <cmath>

namespace acc::guidance {

namespace {

// As far apart as the path points of an authored graph mostly lie.
constexpr float kCellM = 3.0f;
// A cell is first asked for floor on this lattice, without the room a
// creature needs: most of an area's box is no floor at all, and a spot a
// creature can stand on has a metre of floor across, so a line of the lattice
// crosses it.
constexpr float kProbeM = 1.0f;
// The spots tried in a cell that has floor. A corridor of a metre and a half
// has a strip of half a metre down its middle that is standable; a spot every
// half metre lands in it.
constexpr float kSpotM = 0.5f;
// A grid of more cells than this is laid wider from the start.
constexpr int kMaxCells = 20000;

struct Grid {
    float x0, y0, cellM;
    int   cols, rows;
};

Grid LayGrid(const FloorBounds& b, float cellM) {
    Grid g{b.minX, b.minY, cellM, 0, 0};
    g.cols = static_cast<int>(std::ceil((b.maxX - b.minX) / cellM));
    g.rows = static_cast<int>(std::ceil((b.maxY - b.minY) / cellM));
    return g;
}

// The lines of a lattice of `stepM` across a cell, the first half a step in
// from the cell's edge: line i lies at (i + 0.5) * stepM.
int LatticeLines(float cellM, float stepM) {
    return (std::max)(1, static_cast<int>(std::ceil(cellM / stepM - 0.5f)));
}

float LatticeAt(int line, float stepM) {
    return (static_cast<float>(line) + 0.5f) * stepM;
}

bool AnyFloorInCell(const FloorQuery& q, const Grid& g, int col, int row) {
    const float x0 = g.x0 + static_cast<float>(col) * g.cellM;
    const float y0 = g.y0 + static_cast<float>(row) * g.cellM;
    const int lines = LatticeLines(g.cellM, kProbeM);
    for (int j = 0; j < lines; ++j) {
        for (int i = 0; i < lines; ++i) {
            const Vector at{x0 + LatticeAt(i, kProbeM), y0 + LatticeAt(j, kProbeM), 0.0f};
            if (q.floor(at, q.ctx)) return true;
        }
    }
    return false;
}

// The standable spot of the cell nearest its middle.
bool SpotInCell(const FloorQuery& q, const Grid& g, int col, int row, Vector& out) {
    const float x0  = g.x0 + static_cast<float>(col) * g.cellM;
    const float y0  = g.y0 + static_cast<float>(row) * g.cellM;
    const float mid = g.cellM / 2;
    struct Spot { float fromMid; Vector at; };
    std::vector<Spot> spots;
    const int lines = LatticeLines(g.cellM, kSpotM);
    for (int j = 0; j < lines; ++j) {
        for (int i = 0; i < lines; ++i) {
            const float dx = LatticeAt(i, kSpotM), dy = LatticeAt(j, kSpotM);
            spots.push_back({std::hypot(dx - mid, dy - mid), Vector{x0 + dx, y0 + dy, 0.0f}});
        }
    }
    std::sort(spots.begin(), spots.end(),
              [](const Spot& a, const Spot& b) { return a.fromMid < b.fromMid; });
    for (const Spot& s : spots) {
        if (Standable(q, s.at)) {
            out = s.at;
            return true;
        }
    }
    return false;
}

FloorGraph BuildOnGrid(const FloorQuery& q, const Grid& g) {
    FloorGraph graph;
    graph.cellM = g.cellM;
    std::vector<int> nodeOf(static_cast<size_t>(g.cols) * g.rows, -1);
    for (int row = 0; row < g.rows; ++row) {
        for (int col = 0; col < g.cols; ++col) {
            Vector spot{};
            if (!AnyFloorInCell(q, g, col, row) || !SpotInCell(q, g, col, row, spot)) continue;
            nodeOf[static_cast<size_t>(row) * g.cols + col] = static_cast<int>(graph.nodes.size());
            graph.nodes.push_back(spot);
        }
    }

    // Each pair once: the four neighbours ahead of a cell.
    static const int kAhead[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
    for (int row = 0; row < g.rows; ++row) {
        for (int col = 0; col < g.cols; ++col) {
            const int a = nodeOf[static_cast<size_t>(row) * g.cols + col];
            if (a < 0) continue;
            for (const auto& d : kAhead) {
                const int c = col + d[0], r = row + d[1];
                if (c >= g.cols || r < 0 || r >= g.rows) continue;
                const int b = nodeOf[static_cast<size_t>(r) * g.cols + c];
                if (b >= 0 && WideClear(q, graph.nodes[a], graph.nodes[b])) {
                    graph.edges.emplace_back((std::min)(a, b), (std::max)(a, b));
                }
            }
        }
    }
    return graph;
}

// How far past its closed doorway a door's two nodes stand: the shoulder
// width a spot needs off the outline, and a little.
constexpr float kDoorStandM = 0.75f;
// A door's node is joined to a grid node this many cells off at most.
constexpr float kDoorLinkCells = 2.5f;

void AddDoorCrossings(const FloorQuery& shut, const FloorQuery& open,
                      const std::vector<Doorway>& doors, FloorGraph& g) {
    const int gridNodes = static_cast<int>(g.nodes.size());
    for (const Doorway& d : doors) {
        const float  off = d.closedM + kDoorStandM;
        const Vector sides[2] = {
            Vector{d.at.x + d.throughX * off, d.at.y + d.throughY * off, 0.0f},
            Vector{d.at.x - d.throughX * off, d.at.y - d.throughY * off, 0.0f}};
        if (!Standable(shut, sides[0]) || !Standable(shut, sides[1]) ||
            !open.clear(sides[0], sides[1], open.ctx)) {
            continue;
        }
        const int first = static_cast<int>(g.nodes.size());
        g.nodes.push_back(sides[0]);
        g.nodes.push_back(sides[1]);
        g.edges.emplace_back(first, first + 1);
        for (int side = first; side <= first + 1; ++side) {
            int   nearest = -1;
            float reach   = kDoorLinkCells * g.cellM;
            for (int i = 0; i < gridNodes; ++i) {
                const float away = std::hypot(g.nodes[i].x - g.nodes[side].x,
                                              g.nodes[i].y - g.nodes[side].y);
                if (away < reach && WideClear(shut, g.nodes[side], g.nodes[i])) {
                    nearest = i;
                    reach   = away;
                }
            }
            if (nearest >= 0) g.edges.emplace_back(nearest, side);
        }
    }
}

}  // namespace

FloorGraph BuildFloorGraph(const FloorQuery& shut, const FloorQuery& open,
                           const FloorBounds& bounds, int maxNodes,
                           const std::vector<Doorway>& doors) {
    if (maxNodes <= 0 || !(bounds.maxX > bounds.minX) || !(bounds.maxY > bounds.minY)) return {};

    float cellM = kCellM;
    const float box = (bounds.maxX - bounds.minX) * (bounds.maxY - bounds.minY);
    cellM = (std::max)(cellM, std::sqrt(box / static_cast<float>(kMaxCells)));
    for (;;) {
        FloorGraph graph = BuildOnGrid(shut, LayGrid(bounds, cellM));
        const int n = static_cast<int>(graph.nodes.size());
        if (n <= maxNodes) {
            AddDoorCrossings(shut, open, doors, graph);
            return graph;
        }
        // Wider cells by the share the nodes are over, and a little more: a
        // wider grid loses fewer nodes than its cells along a wall.
        cellM *= (std::max)(1.2f, 1.1f * std::sqrt(static_cast<float>(n) / static_cast<float>(maxNodes)));
    }
}

}  // namespace acc::guidance
