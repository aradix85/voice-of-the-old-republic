// A way over the walkmesh floor between two spots the nav graph does not
// join: the ends of a route (from the player to the first path point, from
// the last one to the target) and areas whose path file misses points, such
// as the Ebon Hawk's port dormitory in KOTOR 2's 005EBO. Engine-free: the
// floor and the walls come in as two questions, so the unit tests cover it.

#pragma once

#include <vector>

#include "engine_offsets_types.h"  // Vector

namespace acc::guidance {

// What the search asks. Both work on the floor plan (heights ignored), so on
// stacked decks a way can come out that no walk follows.
struct FloorQuery {
    bool (*floor)(const Vector& p, void* ctx);                   // walkable floor under p
    bool (*clear)(const Vector& a, const Vector& b, void* ctx);  // no wall between a and b
    void* ctx;
};

// A creature can stand at p: floor under it and all round it at shoulder
// width (half a metre), with no wall in between.
bool Standable(const FloorQuery& q, const Vector& p);

// A creature walks straight from a to b: no wall on the line, nor at shoulder
// width on either side.
bool WideClear(const FloorQuery& q, const Vector& a, const Vector& b);

// Appends the corners of a way from `from` to `to` to `out`, `to` last and
// `from` left out; every leg keeps a creature's shoulder width off the walls
// where the floor allows. False, and `out` untouched, when the two ends lie
// too far apart for the search or no way joins them.
bool FindFloorRoute(const FloorQuery& q, const Vector& from, const Vector& to,
                    std::vector<Vector>& out);

}  // namespace acc::guidance
