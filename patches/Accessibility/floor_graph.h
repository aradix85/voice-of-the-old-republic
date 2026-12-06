// A nav graph over the walkmesh floor, for an area whose path file holds no
// points.
//
// The engine plans a long walk over an area's path points, and the mod's
// rooms, regions, door walks and routes are all built on that same graph.
// KOTOR 2 ships areas without a single point: 350NAR (the copy of the Refugee
// Landing Pad the companions cross), 352NAR, 853NIH, 907MAL and 908MAL. There
// a walk of more than a few metres never started and the mod had no route to
// offer in its place. Engine-free, for the unit tests.

#pragma once

#include <utility>
#include <vector>

#include "engine_offsets_types.h"  // Vector
#include "floor_route.h"           // FloorQuery

namespace acc::guidance {

struct FloorGraph {
    std::vector<Vector>              nodes;   // heights left at 0, as path points carry none
    std::vector<std::pair<int, int>> edges;   // first < second, each pair once
    float                            cellM = 0.0f;
};

// The part of the floor plan the grid is laid over.
struct FloorBounds {
    float minX, minY, maxX, maxY;
};

// A door a creature passes through. An authored graph crosses a door with one
// edge through its middle, and the mod knows a door stands on the way by that
// edge (DoorOnSegment): a link that slips past the middle of a wide doorway
// would make the room behind a locked door read as open floor.
struct Doorway {
    Vector at;
    float  throughX, throughY;   // unit, the way through, either sense
    float  closedM;              // radius of the outline that closes it in `shut`
};

// One node in every grid cell that holds a spot a creature can stand on, as
// near to the cell's middle as the floor allows, and an edge between the
// nodes of two neighbouring cells (the diagonal ones too) that a creature
// walks straight between. A corridor from a metre and a half wide gets its
// nodes wherever the grid falls over it. The cells are three metres wide, or
// as much wider as keeps the graph within `maxNodes`.
//
// `shut` is the floor with every doorway closed, `open` the floor as it is.
// The grid is laid over `shut`, so none of its links passes a door. Each of
// `doors` then gets a node on either side, just clear of its closed doorway,
// an edge between the two through the door, and an edge from each to the
// nearest grid node it walks straight to. A door with floor on one side only
// (a way out of the area) gets none.
//
// Floor the grid leaves unjoined stays apart. The caller joins such islands
// as it does those of an authored graph, over `shut`.
FloorGraph BuildFloorGraph(const FloorQuery& shut, const FloorQuery& open,
                           const FloorBounds& bounds, int maxNodes,
                           const std::vector<Doorway>& doors);

}  // namespace acc::guidance
