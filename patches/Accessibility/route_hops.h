// The hops of a route walk as a plain array, apart from the game.

#pragma once

#include "engine_offsets_types.h"  // Vector
#include "floor_route.h"           // FloorQuery, WideClear

namespace acc::guidance {

// How open the straight way from a to b is: 2 with a creature's width clear
// of walls, 1 with the line alone clear, 0 with a wall on it.
inline int Openness(const FloorQuery& q, const Vector& a, const Vector& b) {
    if (WideClear(q, a, b)) return 2;
    return q.clear(a, b, q.ctx) ? 1 : 0;
}

// The walk is done with hop `at` where the player stands, `pos`: within
// `nearM` of the hop's point, and the way to the hop after it is as open from
// `pos` as from that point. A route's legs are planned corner to corner; left
// before its corner, a leg starts beside the one it was planned as. In KOTOR
// 2's 003EBO, into the cargo hold, the leg from 0.6 m before the corner
// passed 0.18 m from the door post where the planned one kept 0.56 m, and the
// engine started no walk (2026-11-29).
inline bool HopDone(const Vector* route, int count, int at, const Vector& pos, float nearM,
                    const FloorQuery& q) {
    if (DistXY(route[at], pos) > nearM) return false;
    if (at + 1 >= count) return true;
    return Openness(q, pos, route[at + 1]) >= Openness(q, route[at], route[at + 1]);
}

// Puts the point halfway between `from` and hop `at` into the route before
// that hop, so that the walk reaches it in two. False when the route is full,
// and when that point would lie within `nearM` of `from`: the walk counts a
// hop that near as reached without a step, so it would halve the same hop
// again for as long as the route has room (a closed door in front of the
// player: 1.35 m, halved every two seconds).
inline bool HalveHop(Vector* route, int& count, int max, int at, const Vector& from,
                     float nearM) {
    if (count >= max) return false;
    const Vector mid = {(from.x + route[at].x) * 0.5f, (from.y + route[at].y) * 0.5f,
                        (from.z + route[at].z) * 0.5f};
    if (DistXY(from, mid) <= nearM) return false;
    for (int i = count; i > at; --i) route[i] = route[i - 1];
    route[at] = mid;
    ++count;
    return true;
}

}  // namespace acc::guidance
