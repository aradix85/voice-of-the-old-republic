// The nav graph as the mod walks it — see walk_graph.h.

#include "walk_graph.h"

#include <algorithm>
#include <utility>
#include <vector>

#include "door_nodes.h"
#include "floor_graph.h"
#include "log.h"
#include "spatial_wall_surfaces.h"

namespace acc::guidance {

namespace {

using acc::engine::navgraph::NavGraphSnapshot;

bool FloorUnder(const Vector& p, void* ctx) {
    const WallSet* set = static_cast<const WallSet*>(ctx);
    return acc::spatial::wall_surfaces::OverWalkableFloor(p) &&
           !furniture::Holds(set->taken, set->takenCount, p);
}

bool NoWallBetween(const Vector& a, const Vector& b, void* ctx) {
    const WallSet* set = static_cast<const WallSet*>(ctx);
    Vector hit{};
    return !acc::engine::SegmentCrossesWalkmesh(set->walls, set->count, a, b, hit,
                                                /*ignoreZ=*/true);
}

// Appends `node` to the graph with one link, to `linkTo`. The authored
// connection array keeps its layout: the linked node's run is appended again
// with the new link in it, as BridgeIslands does.
void AddLinkedNode(NavGraphSnapshot& g, const Vector& pos, int linkTo) {
    const uint32_t added = static_cast<uint32_t>(g.nodes.size());
    acc::engine::navgraph::PathPointSnapshot node{};
    node.pos       = Vector{pos.x, pos.y, 0.0f};   // nodes carry no height
    node.csrOffset = static_cast<uint32_t>(g.conns.size());
    node.connCount = 1;
    g.conns.push_back(static_cast<uint32_t>(linkTo));
    g.nodes.push_back(node);

    int lo = 0, hi = 0;
    acc::engine::navgraph::NeighbourRange(g, linkTo, lo, hi);
    const uint32_t first = static_cast<uint32_t>(g.conns.size());
    for (int k = lo; k < hi; ++k) {
        const uint32_t neighbour = g.conns[k];
        g.conns.push_back(neighbour);
    }
    g.conns.push_back(added);
    g.nodes[linkTo].csrOffset = first;
    g.nodes[linkTo].connCount = static_cast<uint32_t>(hi - lo) + 1;
}

// The graph laid over the floor of an area without path points, kept while
// the wall cache holds the walls it was laid over: laying it asks the floor
// some tens of thousands of questions.
struct FloorGraphCache {
    void*            area     = nullptr;
    int              rebuilds = -1;
    NavGraphSnapshot graph;
};
FloorGraphCache g_floor_graph;

// Half the node buffer of the graph's readers: the rest is for the nodes
// behind doors, and eight links a node keep the connections within theirs.
constexpr int kFloorGraphMaxNodes = acc::engine::navgraph::kMaxNodes / 2;

const NavGraphSnapshot& FloorGraphOf(void* area, WallSet& set) {
    const int rebuilds = acc::spatial::wall_surfaces::Rebuilds();
    if (g_floor_graph.area == area && g_floor_graph.rebuilds == rebuilds) {
        return g_floor_graph.graph;
    }
    g_floor_graph.area     = area;
    g_floor_graph.rebuilds = rebuilds;
    NavGraphSnapshot& g = g_floor_graph.graph;
    g.nodes.clear();
    g.conns.clear();

    FloorBounds box{set.walls[0].a.x, set.walls[0].a.y, set.walls[0].a.x, set.walls[0].a.y};
    for (int i = 0; i < set.count; ++i) {
        for (const Vector* p : {&set.walls[i].a, &set.walls[i].b}) {
            box.minX = (std::min)(box.minX, p->x);
            box.minY = (std::min)(box.minY, p->y);
            box.maxX = (std::max)(box.maxX, p->x);
            box.maxY = (std::max)(box.maxY, p->y);
        }
    }
    // A door that is set dressing closes its doorway for good, but the
    // walkmesh runs on beneath it and the walls have a gap there: 350NAR
    // shuts every side room of the landing pad that way. An outline of a
    // metre round the door closes the gap for the graph; with the shoulder
    // width a link keeps, that fills a doorway of three metres.
    std::vector<acc::engine::WallEdge> closed(set.walls, set.walls + set.count);
    acc::engine::ForEachDoor(area, [&](void* door, const Vector& at) {
        if (!acc::engine::IsDoorCosmetic(door)) return;
        static const float kRound[8][2] = {{1.0f, 0.0f},  {0.707f, 0.707f},  {0.0f, 1.0f},
                                           {-0.707f, 0.707f}, {-1.0f, 0.0f}, {-0.707f, -0.707f},
                                           {0.0f, -1.0f}, {0.707f, -0.707f}};
        for (int k = 0; k < 8; ++k) {
            const float* a = kRound[k];
            const float* b = kRound[(k + 1) % 8];
            closed.push_back(acc::engine::WallEdge{Vector{at.x + a[0], at.y + a[1], 0.0f},
                                                   Vector{at.x + b[0], at.y + b[1], 0.0f}, -1, 0});
        }
    });
    WallSet shut{closed.data(), static_cast<int>(closed.size())};
    const FloorGraph floor = BuildFloorGraph(FloorQueryOver(shut), box, kFloorGraphMaxNodes);

    std::vector<std::vector<uint32_t>> linked(floor.nodes.size());
    for (const auto& e : floor.edges) {
        linked[e.first].push_back(static_cast<uint32_t>(e.second));
        linked[e.second].push_back(static_cast<uint32_t>(e.first));
    }
    for (size_t i = 0; i < floor.nodes.size(); ++i) {
        acc::engine::navgraph::PathPointSnapshot node{};
        node.pos       = floor.nodes[i];
        node.csrOffset = static_cast<uint32_t>(g.conns.size());
        node.connCount = static_cast<uint32_t>(linked[i].size());
        g.conns.insert(g.conns.end(), linked[i].begin(), linked[i].end());
        g.nodes.push_back(node);
    }
    // A doorway between two cells whose nodes do not see each other leaves
    // the floor on either side an island, as a split path file does.
    const acc::engine::navgraph::IslandBridgeStats joined =
        acc::engine::navgraph::BridgeIslands(g, shut.walls, shut.count);
    acclog::Write("WalkGraph", "no path points in this area: a graph laid over the floor, "
        "%d node(s) and %d link(s) on cells of %.1fm; islands %d -> %d (%d link(s) added, "
        "%d blocked by a wall) areaPtr=%p",
        static_cast<int>(floor.nodes.size()), static_cast<int>(floor.edges.size()),
        floor.cellM, joined.islandsBefore, joined.islandsAfter, joined.bridges,
        joined.wallRejects, area);
    return g;
}

}  // namespace

FloorQuery FloorQueryOver(WallSet& set) {
    return FloorQuery{FloorUnder, NoWallBetween, &set};
}

bool SnapshotWalkGraph(void* area, NavGraphSnapshot& out) {
    const bool authored = acc::engine::navgraph::SnapshotNavGraph(area, out);

    WallSet set{nullptr, 0};
    const bool walls = acc::spatial::wall_surfaces::CachedArea() == area &&
                       acc::spatial::wall_surfaces::GetCachedWalls(set.walls, set.count);
    if (!authored) {
        if (!walls || !acc::engine::navgraph::AreaLacksPathPoints(area)) return false;
        out = FloorGraphOf(area, set);
        if (out.nodes.empty()) return false;
    }
    if (!walls) return true;

    std::vector<Vector> nodes;
    std::vector<std::pair<int, int>> edges;
    nodes.reserve(out.nodes.size());
    for (int i = 0; i < static_cast<int>(out.nodes.size()); ++i) {
        nodes.push_back(out.nodes[i].pos);
        int lo = 0, hi = 0;
        acc::engine::navgraph::NeighbourRange(out, i, lo, hi);
        for (int k = lo; k < hi; ++k) {
            const int j = static_cast<int>(out.conns[k]);
            if (j > i && j < static_cast<int>(out.nodes.size())) edges.emplace_back(i, j);
        }
    }
    std::vector<Vector> doors;
    acc::engine::ForEachDoor(area, [&](void* door, const Vector& pos) {
        if (!acc::engine::IsDoorCosmetic(door)) doors.push_back(pos);
    });

    for (const DoorNode& n : NodesBehindDoors(nodes, edges, doors, FloorQueryOver(set))) {
        // The buffers of the graph's readers are sized by these two caps.
        if (static_cast<int>(out.nodes.size()) >= acc::engine::navgraph::kMaxNodes ||
            static_cast<int>(out.conns.size()) + static_cast<int>(out.nodes[n.linkTo].connCount) + 2 >
                acc::engine::navgraph::kMaxEdges) {
            break;
        }
        acclog::Trace("WalkGraph", "node %d (%.1f,%.1f) behind the door at (%.1f,%.1f), "
            "linked to node %d (%.1f,%.1f): no nav edge passes that door areaPtr=%p",
            static_cast<int>(out.nodes.size()), n.pos.x, n.pos.y,
            doors[n.door].x, doors[n.door].y, n.linkTo,
            out.nodes[n.linkTo].pos.x, out.nodes[n.linkTo].pos.y, area);
        AddLinkedNode(out, n.pos, n.linkTo);
    }
    return true;
}

}  // namespace acc::guidance
