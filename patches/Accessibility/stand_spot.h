// Where a creature stands to act on a target the engine plots no walk to.
// Engine-free: the floor and the walls come in as a FloorQuery.

#pragma once

#include <cmath>

#include "floor_route.h"

namespace acc::guidance {

// A target often stands on the edge of the floor or just beyond it, where the
// line to its centre ends on a wall: the line to this far before it decides.
constexpr float kTargetStepM = 0.5f;

// No wall between `from` and the side of the target that faces it.
inline bool SeesTarget(const FloorQuery& q, const Vector& from, const Vector& target) {
    const float d = DistXY(from, target);
    if (d <= kTargetStepM) return true;
    const Vector before{target.x + (from.x - target.x) / d * kTargetStepM,
                        target.y + (from.y - target.y) / d * kTargetStepM, from.z};
    return q.clear(from, before, q.ctx);
}

// The spot `distM` from `target` on the side of `toward`, when a creature can
// stand there. Where it cannot (the spot lies in a wall, as before a
// container against the far side of the wall the player comes along), the
// spot at that distance round the target where one can stand and sees the
// target, the nearest to that side first. With no such spot, the first one
// after all.
inline Vector StandSpotBefore(const FloorQuery& q, const Vector& target, const Vector& toward,
                              float distM) {
    constexpr int   kSteps = 8;                    // of 22.5 degrees, to either side
    constexpr float kStep  = 3.14159265f / kSteps;
    const float d  = DistXY(toward, target);
    const float ux = d > 1e-4f ? (toward.x - target.x) / d : 1.0f;
    const float uy = d > 1e-4f ? (toward.y - target.y) / d : 0.0f;
    const Vector front{target.x + ux * distM, target.y + uy * distM, target.z};
    if (Standable(q, front)) return front;
    for (int k = 1; k <= kSteps; ++k) {
        for (const float turn : {kStep * static_cast<float>(k), -kStep * static_cast<float>(k)}) {
            const float c = std::cos(turn), s = std::sin(turn);
            const Vector spot{target.x + (ux * c - uy * s) * distM,
                              target.y + (ux * s + uy * c) * distM, target.z};
            if (Standable(q, spot) && SeesTarget(q, spot, target)) return spot;
        }
    }
    return front;
}

}  // namespace acc::guidance
