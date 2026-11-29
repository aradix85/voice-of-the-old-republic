// Nav nodes for the floor behind doors the path file stops at — see
// door_nodes.h.

#include "door_nodes.h"

#include <algorithm>
#include <cmath>

namespace acc::guidance {

namespace {

// A node this far from the door can still be the one in front of it.
constexpr float kInFrontM = 12.0f;
// How far behind the door the new node stands: clear of the door's swing and
// of the frame, and inside a room as small as a storage compartment.
constexpr float kBehindM = 2.0f;

}  // namespace

bool DoorOnSegment(const Vector& a, const Vector& b, const Vector& door,
                   bool* outBeside) {
    constexpr float kMaxPerpM       = 1.5f;
    constexpr float kEndpointSlackM = 1.0f;
    constexpr float kBesideMinM     = 0.3f;

    const float abx = b.x - a.x;
    const float aby = b.y - a.y;
    const float abLenSq = abx * abx + aby * aby;
    if (abLenSq < 0.04f) return false;  // shorter than 0.2 m
    const float len    = std::sqrt(abLenSq);
    const float slackT = kEndpointSlackM / len;

    const float t = ((door.x - a.x) * abx + (door.y - a.y) * aby) / abLenSq;
    if (t < -slackT || t > 1.0f + slackT) return false;
    const float dxC = door.x - (a.x + t * abx);
    const float dyC = door.y - (a.y + t * aby);
    if (dxC * dxC + dyC * dyC > kMaxPerpM * kMaxPerpM) return false;
    if (outBeside) {
        const float pastEnd = (t < 0.0f ? -t : t - 1.0f) * len;
        *outBeside = pastEnd >= kBesideMinM;
    }
    return true;
}

std::vector<DoorNode> NodesBehindDoors(const std::vector<Vector>& nodes,
                                       const std::vector<std::pair<int, int>>& edges,
                                       const std::vector<Vector>& doors,
                                       const FloorQuery& q) {
    std::vector<DoorNode> out;
    for (int d = 0; d < static_cast<int>(doors.size()); ++d) {
        const Vector& door = doors[d];
        const bool joined = std::any_of(edges.begin(), edges.end(), [&](const auto& e) {
            return DoorOnSegment(nodes[e.first], nodes[e.second], door);
        });
        if (joined) continue;

        // The nodes with the door in plain sight, nearest first.
        std::vector<int> inFront;
        for (int i = 0; i < static_cast<int>(nodes.size()); ++i) {
            const float dist = DistXY(nodes[i], door);
            if (dist > 0.2f && dist <= kInFrontM && q.clear(nodes[i], door, q.ctx)) {
                inFront.push_back(i);
            }
        }
        std::sort(inFront.begin(), inFront.end(), [&](int a, int b) {
            return DistXY(nodes[a], door) < DistXY(nodes[b], door);
        });

        for (int from : inFront) {
            const float dist = DistXY(nodes[from], door);
            const float ux = (door.x - nodes[from].x) / dist;
            const float uy = (door.y - nodes[from].y) / dist;
            const Vector spot{door.x + ux * kBehindM, door.y + uy * kBehindM, door.z};
            if (!q.clear(door, spot, q.ctx) || !Standable(q, spot)) continue;

            // A node beyond the door with the spot in plain sight: the graph
            // covers that side already.
            const bool covered = std::any_of(nodes.begin(), nodes.end(), [&](const Vector& n) {
                const bool beyond = (n.x - door.x) * ux + (n.y - door.y) * uy > 0.0f;
                return beyond && DistXY(n, spot) <= kInFrontM && q.clear(n, spot, q.ctx);
            });
            if (!covered) out.push_back(DoorNode{spot, from, d});
            break;
        }
    }
    return out;
}

}  // namespace acc::guidance
