// A way over the walkmesh floor — see floor_route.h.

#include "floor_route.h"

#include <algorithm>
#include <cmath>

#include "shortest_paths.h"

namespace acc::guidance {

namespace {

// The room a creature needs on each side. The engine starts no walk to a point
// nearer a wall: in KOTOR 2's 005EBO it refused points 0.43 m and 0.32 m from
// the frame of the port dormitory's doorway (2026-11-29). Half a metre is what
// the nav graph's bridges keep too (kBridgeClearanceM).
constexpr float kShoulderM = 0.5f;
// The grid the search walks. A quarter of a metre leaves two cells in the
// middle of a doorway with 1.5 m of floor between the frames.
constexpr float kCellM = 0.25f;
// How far round the two ends the search looks: a way that needs a wider
// detour is the nav graph's job.
constexpr float kMarginM = 8.0f;
// A box wider than this costs more than a keypress may: no search.
constexpr float kMaxSideM = 40.0f;
// An end hangs on the grid cells this near to it.
constexpr float kAttachM = 1.0f;

// Floor under the spot and all round it at shoulder width, with no wall in
// between.
bool Standable(const FloorQuery& q, const Vector& p) {
    static const float kRing[8][2] = {{1.0f, 0.0f},  {0.707f, 0.707f},  {0.0f, 1.0f},
                                      {-0.707f, 0.707f}, {-1.0f, 0.0f}, {-0.707f, -0.707f},
                                      {0.0f, -1.0f}, {0.707f, -0.707f}};
    if (!q.floor(p, q.ctx)) return false;
    for (const auto& d : kRing) {
        const Vector at{p.x + d[0] * kShoulderM, p.y + d[1] * kShoulderM, p.z};
        if (!q.floor(at, q.ctx) || !q.clear(p, at, q.ctx)) return false;
    }
    return true;
}

// No wall on the line from a to b, nor at shoulder width on either side.
bool WideClear(const FloorQuery& q, const Vector& a, const Vector& b) {
    const float len = DistXY(a, b);
    if (len < 1e-4f) return true;
    const float nx = -(b.y - a.y) / len * kShoulderM;
    const float ny = (b.x - a.x) / len * kShoulderM;
    return q.clear(a, b, q.ctx) &&
           q.clear(Vector{a.x + nx, a.y + ny, a.z}, Vector{b.x + nx, b.y + ny, b.z}, q.ctx) &&
           q.clear(Vector{a.x - nx, a.y - ny, a.z}, Vector{b.x - nx, b.y - ny, b.z}, q.ctx);
}

}  // namespace

bool FindFloorRoute(const FloorQuery& q, const Vector& from, const Vector& to,
                    std::vector<Vector>& out) {
    if (WideClear(q, from, to)) {
        out.push_back(to);
        return true;
    }

    const float minX = (std::min)(from.x, to.x) - kMarginM;
    const float minY = (std::min)(from.y, to.y) - kMarginM;
    const float sideX = (std::max)(from.x, to.x) + kMarginM - minX;
    const float sideY = (std::max)(from.y, to.y) + kMarginM - minY;
    if (sideX > kMaxSideM || sideY > kMaxSideM) return false;
    const int w = static_cast<int>(sideX / kCellM) + 1;
    const int h = static_cast<int>(sideY / kCellM) + 1;
    const auto cellPos = [&](int i, int j) {
        return Vector{minX + static_cast<float>(i) * kCellM,
                      minY + static_cast<float>(j) * kCellM, from.z};
    };

    // Asked once per cell, and only for the cells the search comes to.
    std::vector<signed char> known(static_cast<size_t>(w) * h, -1);
    const auto standable = [&](int i, int j) {
        signed char& s = known[static_cast<size_t>(j) * w + i];
        if (s < 0) s = Standable(q, cellPos(i, j)) ? 1 : 0;
        return s == 1;
    };

    // Nodes: the cells, then the two ends.
    const int fromId = w * h;
    const int toId   = w * h + 1;
    acc::paths::Adjacency adj(static_cast<size_t>(w) * h + 2);
    const auto link = [&](int a, int b, float len) {
        adj[a].emplace_back(b, len);
        adj[b].emplace_back(a, len);
    };
    // An end hangs on the cells round it; one that hangs on none (a spot off
    // the floor) ends the search before the grid is built.
    const auto attach = [&](const Vector& end, int id) {
        const int ci = static_cast<int>((end.x - minX) / kCellM);
        const int cj = static_cast<int>((end.y - minY) / kCellM);
        const int reach = static_cast<int>(kAttachM / kCellM) + 1;
        for (int j = (std::max)(0, cj - reach); j <= (std::min)(h - 1, cj + reach); ++j) {
            for (int i = (std::max)(0, ci - reach); i <= (std::min)(w - 1, ci + reach); ++i) {
                if (!standable(i, j)) continue;
                const Vector p = cellPos(i, j);
                const float d = DistXY(end, p);
                if (d <= kAttachM && q.clear(end, p, q.ctx)) link(id, j * w + i, d);
            }
        }
        return !adj[id].empty();
    };
    if (!attach(from, fromId) || !attach(to, toId)) return false;

    // Each pair of neighbours once: east, north and the two diagonals north.
    static const int kStep[4][2] = {{1, 0}, {0, 1}, {1, 1}, {-1, 1}};
    for (int j = 0; j < h; ++j) {
        for (int i = 0; i < w; ++i) {
            if (!standable(i, j)) continue;
            const Vector p = cellPos(i, j);
            for (const auto& s : kStep) {
                const int ni = i + s[0], nj = j + s[1];
                if (ni < 0 || ni >= w || nj >= h) continue;
                if (!standable(ni, nj)) continue;
                const Vector n = cellPos(ni, nj);
                if (q.clear(p, n, q.ctx)) link(j * w + i, nj * w + ni, DistXY(p, n));
            }
        }
    }

    std::vector<float> dist;
    std::vector<int> firstHop, prev;
    acc::paths::ShortestPaths(adj, fromId, dist, firstHop, &prev);
    if (dist[toId] >= acc::paths::kUnreachable) return false;

    // The cells of the way, from the first after `from` to `to`.
    std::vector<Vector> cells;
    for (int at = toId; at != fromId; at = prev[at]) {
        cells.push_back(at == toId ? to : cellPos(at % w, at / w));
    }
    std::reverse(cells.begin(), cells.end());

    // Straighten: from each corner take the farthest cell a creature can walk
    // straight to, or the next one where even that grazes a wall.
    Vector anchor = from;
    for (size_t i = 0; i < cells.size();) {
        size_t far = i;
        for (size_t j = cells.size(); j-- > i + 1;) {
            if (WideClear(q, anchor, cells[j])) { far = j; break; }
        }
        out.push_back(cells[far]);
        anchor = cells[far];
        i = far + 1;
    }
    return true;
}

}  // namespace acc::guidance
