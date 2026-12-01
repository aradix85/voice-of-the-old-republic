// The nav graph as the mod walks it — see walk_graph.h.

#include "walk_graph.h"

#include <utility>
#include <vector>

#include "door_nodes.h"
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

}  // namespace

FloorQuery FloorQueryOver(WallSet& set) {
    return FloorQuery{FloorUnder, NoWallBetween, &set};
}

bool SnapshotWalkGraph(void* area, NavGraphSnapshot& out) {
    if (!acc::engine::navgraph::SnapshotNavGraph(area, out)) return false;

    WallSet set{nullptr, 0};
    if (acc::spatial::wall_surfaces::CachedArea() != area ||
        !acc::spatial::wall_surfaces::GetCachedWalls(set.walls, set.count)) {
        return true;
    }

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
