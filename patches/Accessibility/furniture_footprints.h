// The floor that furniture stands on, kept as the faces of each piece's
// collision mesh.
//
// A placeable brings a walkmesh of its own (its .pwk) whose faces nobody
// walks on. The engine starts no walk that crosses one or passes within a
// creature's width of it, and the area's walkmesh knows nothing of them: a
// row of crates across the mouth of a corridor leaves a gap that only a walk
// through its middle gets through (KOTOR 2's 232tel, six crates between the
// hangar and the control room). The mod's own path keeps off these faces as
// it keeps off walls.
//
// The set is given anew whenever it is used (furniture_scan.h): scripts put
// placeables down and take them away. Engine-free.

#pragma once

#include <vector>

#include "walkmesh_geometry.h"  // WallEdge

namespace acc::guidance::furniture {

// One face of a piece's collision mesh, in world space. Faces of the same
// piece carry the same number.
struct Face {
    Vector a;
    Vector b;
    Vector c;
    int    piece;
};

constexpr int kMaxFaces = 4096;

// Replaces the set. Faces beyond kMaxFaces are left out.
void Set(const Face* faces, int count);

// The pieces in the way of a walk from a to b: every piece that holds neither
// of the two on the floor plan and stands at the height of one of them (within
// kWallCrossZToleranceM). A walk to or from a piece is not kept off it, and
// furniture on another deck is not in the way. Appends their sides to `walls`
// and their faces, the floor they take up, to `faces`.
void InTheWay(const Vector& a, const Vector& b,
              std::vector<acc::engine::WallEdge>& walls, std::vector<Face>& faces);

// True when p lies in one of the faces on the floor plan.
bool Holds(const Face* faces, int count, const Vector& p);

}  // namespace acc::guidance::furniture
