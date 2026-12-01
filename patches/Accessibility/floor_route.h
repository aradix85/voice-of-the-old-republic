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

// How far round the two ends FindFloorRoute looks first.
constexpr float kFloorSearchMarginM = 8.0f;

// Appends the corners of a way from `from` to `to` to `out`, `to` last and
// `from` left out; every leg keeps a creature's shoulder width off the walls
// where the floor allows. The search looks `marginM` round the two ends and
// twice as far each time that holds no way. False, and `out` untouched, when
// an end stands off the floor, the two lie too far apart, or the search has
// cost what a keypress may without finding a way.
bool FindFloorRoute(const FloorQuery& q, const Vector& from, const Vector& to,
                    std::vector<Vector>& out, float marginM = kFloorSearchMarginM);

// The straight leg from `from` to `to` crosses no wall, but things stand on
// the floor that the area's walkmesh does not know (furniture_footprints.h).
// `obstacles` asks about those alone (its floor is every spot that lies in
// none of them), `all` about them and the walls. Appends
// the corners of a way that keeps a creature's shoulder width off them, `to`
// last and `from` left out: the leg itself where it is that open, and a way
// over the floor round each stretch where it is not. A stretch the floor has
// no way round stays straight; false when there was one.
bool RoundObstacles(const FloorQuery& all, const FloorQuery& obstacles,
                    const Vector& from, const Vector& to, std::vector<Vector>& out);

}  // namespace acc::guidance
