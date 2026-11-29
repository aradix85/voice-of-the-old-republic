// A floor of rectangles and walls of segments, and the two questions the
// floor searches ask of it.

#pragma once

#include <algorithm>
#include <vector>

#include "floor_route.h"

namespace floor_world {

struct Rect { float x0, y0, x1, y1; };
struct Wall { Vector a, b; };

struct World {
    std::vector<Rect> floor;
    std::vector<Wall> walls;
};

inline bool FloorUnder(const Vector& p, void* ctx) {
    for (const Rect& r : static_cast<World*>(ctx)->floor) {
        if (p.x >= r.x0 && p.x <= r.x1 && p.y >= r.y0 && p.y <= r.y1) return true;
    }
    return false;
}

// Touching a wall counts as crossing it, as in SegmentCrossesWalkmesh.
inline bool NoWallBetween(const Vector& a, const Vector& b, void* ctx) {
    for (const Wall& w : static_cast<World*>(ctx)->walls) {
        const float abx = b.x - a.x, aby = b.y - a.y;
        const float cdx = w.b.x - w.a.x, cdy = w.b.y - w.a.y;
        const float denom = abx * cdy - aby * cdx;
        const float dx = w.a.x - a.x, dy = w.a.y - a.y;
        if (denom > -1e-8f && denom < 1e-8f) {
            // Parallel: running along the wall itself is crossing it too.
            const float off = dx * cdy - dy * cdx;
            if (off < -1e-6f || off > 1e-6f) continue;
            const float len2 = cdx * cdx + cdy * cdy;
            const float ta = -(dx * cdx + dy * cdy) / len2;
            const float tb = ta + (abx * cdx + aby * cdy) / len2;
            if ((std::max)(ta, tb) >= 0.0f && (std::min)(ta, tb) <= 1.0f) return false;
            continue;
        }
        const float t = (dx * cdy - dy * cdx) / denom;
        const float u = (dx * aby - dy * abx) / denom;
        if (t >= 0.0f && t <= 1.0f && u >= 0.0f && u <= 1.0f) return false;
    }
    return true;
}

inline acc::guidance::FloorQuery Ask(World& world) {
    return acc::guidance::FloorQuery{FloorUnder, NoWallBetween, &world};
}

}  // namespace floor_world
