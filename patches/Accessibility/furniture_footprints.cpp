// The floor that furniture stands on (furniture_footprints.h).

#include "furniture_footprints.h"

#include <cmath>

namespace acc::guidance::furniture {

namespace {

Face g_faces[kMaxFaces];
int  g_count = 0;

bool Holds(const Face& f, const Vector& p) {
    const Vector corners[3] = {f.a, f.b, f.c};
    return acc::engine::PointInPolygonXY(corners, 3, p.x, p.y);
}

bool AtHeightOf(const Face& f, const Vector& p) {
    return std::fabs(f.a.z - p.z) <= acc::engine::kWallCrossZToleranceM;
}

// The faces [first, end) are one piece.
bool InTheWay(int first, int end, const Vector& a, const Vector& b) {
    bool level = false;
    for (int i = first; i < end; ++i) {
        if (Holds(g_faces[i], a) || Holds(g_faces[i], b)) return false;
        level = level || AtHeightOf(g_faces[i], a) || AtHeightOf(g_faces[i], b);
    }
    return level;
}

}  // namespace

void Set(const Face* faces, int count) {
    g_count = 0;
    if (!faces) return;
    for (int i = 0; i < count && g_count < kMaxFaces; ++i) g_faces[g_count++] = faces[i];
}

void AppendWalls(const Vector& a, const Vector& b,
                 std::vector<acc::engine::WallEdge>& out) {
    for (int first = 0; first < g_count;) {
        int end = first + 1;
        while (end < g_count && g_faces[end].piece == g_faces[first].piece) ++end;
        if (InTheWay(first, end, a, b)) {
            for (int i = first; i < end; ++i) {
                const Face& f = g_faces[i];
                out.push_back(acc::engine::WallEdge{f.a, f.b, -1, -1});
                out.push_back(acc::engine::WallEdge{f.b, f.c, -1, -1});
                out.push_back(acc::engine::WallEdge{f.c, f.a, -1, -1});
            }
        }
        first = end;
    }
}

}  // namespace acc::guidance::furniture
