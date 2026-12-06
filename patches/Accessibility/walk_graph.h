// The nav graph as the mod walks it: the engine's path points, or a graph of
// the mod's own where the area has none (floor_graph.h), and a node of the
// mod's own behind every door the path file stops at (door_nodes.h). The
// rooms, the regions and the routes are all built from this one snapshot, so
// a room the path file leaves out is a room to each of them.

#pragma once

#include "engine_area.h"      // WallEdge
#include "engine_navgraph.h"  // NavGraphSnapshot
#include "floor_route.h"      // FloorQuery
#include "furniture_footprints.h"

namespace acc::guidance {

// The walls a floor question is asked against, and the faces of furniture
// whose floor counts as none (furniture_footprints.h).
struct WallSet {
    const acc::engine::WallEdge* walls;
    int                          count;
    const furniture::Face*       taken      = nullptr;
    int                          takenCount = 0;
};

// The floor of the area the wall cache holds but for what `set` has taken,
// and `set` as its walls. `set` must outlive the query.
FloorQuery FloorQueryOver(WallSet& set);

// SnapshotNavGraph, with the nodes behind doors added once the wall cache
// holds this area. The engine's own graph is left as it is: these nodes are
// the mod's, and the engine's points keep their indices. For an area whose
// path file holds no points, a graph laid over the floor instead
// (floor_graph.h); that one needs the wall cache, and is false without it.
bool SnapshotWalkGraph(void* area, acc::engine::navgraph::NavGraphSnapshot& out);

}  // namespace acc::guidance
