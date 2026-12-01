// The floor that furniture stands on (furniture_footprints.h).

#include "furniture_footprints.h"

#include <cmath>

namespace acc::guidance::furniture {

namespace {

Face g_faces[kMaxFaces];
int  g_count = 0;

bool AtHeightOf(const Face& f, const Vector& p) {
    return std::fabs(f.a.z - p.z) <= acc::engine::kWallCrossZToleranceM;
}

// The faces [first, end) are one piece.
bool PieceInTheWay(int first, int end, const Vector& a, const Vector& b) {
    if (Holds(g_faces + first, end - first, a) || Holds(g_faces + first, end - first, b)) {
        return false;
    }
    for (int i = first; i < end; ++i) {
        if (AtHeightOf(g_faces[i], a) || AtHeightOf(g_faces[i], b)) return true;
    }
    return false;
}

}  // namespace

void Set(const Face* faces, int count) {
    g_count = 0;
    if (!faces) return;
    for (int i = 0; i < count && g_count < kMaxFaces; ++i) g_faces[g_count++] = faces[i];
}

bool Holds(const Face* faces, int count, const Vector& p) {
    for (int i = 0; i < count; ++i) {
        const Vector corners[3] = {faces[i].a, faces[i].b, faces[i].c};
        if (acc::engine::PointInPolygonXY(corners, 3, p.x, p.y)) return true;
    }
    return false;
}

void InTheWay(const Vector& a, const Vector& b,
              std::vector<acc::engine::WallEdge>& walls, std::vector<Face>& faces) {
    for (int first = 0; first < g_count;) {
        int end = first + 1;
        while (end < g_count && g_faces[end].piece == g_faces[first].piece) ++end;
        if (PieceInTheWay(first, end, a, b)) {
            for (int i = first; i < end; ++i) {
                const Face& f = g_faces[i];
                walls.push_back(acc::engine::WallEdge{f.a, f.b, -1, -1});
                walls.push_back(acc::engine::WallEdge{f.b, f.c, -1, -1});
                walls.push_back(acc::engine::WallEdge{f.c, f.a, -1, -1});
                faces.push_back(f);
            }
        }
        first = end;
    }
}

}  // namespace acc::guidance::furniture
