// The hops of a route walk as a plain array, apart from the game.

#pragma once

#include "engine_offsets_types.h"  // Vector

namespace acc::guidance {

// Puts the point halfway between `from` and hop `at` into the route before
// that hop, so that the walk reaches it in two. False when the route is full.
inline bool HalveHop(Vector* route, int& count, int max, int at, const Vector& from) {
    if (count >= max) return false;
    const Vector mid = {(from.x + route[at].x) * 0.5f, (from.y + route[at].y) * 0.5f,
                        (from.z + route[at].z) * 0.5f};
    for (int i = count; i > at; --i) route[i] = route[i - 1];
    route[at] = mid;
    ++count;
    return true;
}

}  // namespace acc::guidance
