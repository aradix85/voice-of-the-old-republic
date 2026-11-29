// Nav nodes for the floor behind doors the path file stops at.
//
// The mod's rooms, regions, door walks and routes are all built on the nav
// graph, on the assumption that a room behind a door holds a path point. In
// KOTOR 1 it does. KOTOR 2 ships rooms without one: the Ebon Hawk's storage
// compartment (003EBO), a room of four by four metres behind a door, with the
// damaged HK unit in it. No nav edge passes that door, so nothing knew a room
// lay behind it: Enter on the droid started no door walk and the rescue walk
// ended on the wrong side of a wall. Engine-free, for the unit tests.

#pragma once

#include <utility>
#include <vector>

#include "engine_offsets_types.h"  // Vector
#include "floor_route.h"           // FloorQuery

namespace acc::guidance {

// True when the door stands on the segment a-b: its projection falls on the
// segment and it lies within 1.5 m of it. Horizontal only, like the engine's
// path solving.
//
//   - 1.5 m beside: a door panel is about 2 m wide. This leaves room for nav
//     points that hug the frame without admitting a door in the next room
//     4 m away.
//   - 1.0 m of slack past either end: level designers often put a door's
//     centre a metre past the nav point that flanks it.
//
// outBeside (may be null): the door was found in that slack, at least 0.3 m
// past an end of the segment. Such a segment stops in front of the door; what
// joins its two ends is not that door. Nearer than that, the end is a nav
// point standing in the doorway itself, which is on neither side: that
// segment counts as going through. Of the 168 doors in a week of logs, 157
// had only segments through them.
bool DoorOnSegment(const Vector& a, const Vector& b, const Vector& door,
                   bool* outBeside = nullptr);

// A node to add to the nav graph: where, and the index of the node in front
// of the door it is linked to. The link runs straight through the door.
struct DoorNode {
    Vector pos;
    int    linkTo;
    int    door;    // index into `doors`
};

// For every door that no nav edge passes through (an edge with the door on it
// and an end on either side, or one in the doorway): when a creature can stand
// two metres behind it, seen from the nearest node with the door in plain
// sight, and no node has that spot in plain sight from its own side of the
// door, a node there. A door into another area and a door that is set
// dressing have no floor behind them and get none; neither does a door whose
// far side the graph already covers.
std::vector<DoorNode> NodesBehindDoors(const std::vector<Vector>& nodes,
                                       const std::vector<std::pair<int, int>>& edges,
                                       const std::vector<Vector>& doors,
                                       const FloorQuery& q);

}  // namespace acc::guidance
