// The furniture of the area, read from its placeables (furniture_scan.h).

#include "furniture_scan.h"

#include "engine_area.h"
#include "furniture_footprints.h"
#include "log.h"

namespace acc::guidance::furniture {

namespace {

// A .pwk has a handful of faces: the crates of 232tel have two each.
constexpr int kMaxPieceFaces = 256;

Face                  g_scan[kMaxFaces];
acc::engine::FloorTri g_piece[kMaxPieceFaces];

}  // namespace

void Refresh(void* area) {
    int faces = 0, pieces = 0, leftOut = 0;
    if (area) {
        acc::engine::AreaObjectIterator it(area);
        while (void* obj = it.Next()) {
            if (acc::engine::GetObjectKind(obj) !=
                static_cast<int>(acc::engine::GameObjectKind::Placeable)) {
                continue;
            }
            const int got = acc::engine::ReadPlaceableFootprint(obj, g_piece, kMaxPieceFaces);
            if (got == 0) continue;
            if (got < 0 || faces + got > kMaxFaces) {
                ++leftOut;
                continue;
            }
            for (int i = 0; i < got; ++i) {
                g_scan[faces++] = Face{g_piece[i].a, g_piece[i].b, g_piece[i].c, pieces};
            }
            ++pieces;
        }
    }
    Set(g_scan, faces);
    acclog::Trace("Furniture", "%d piece(s) with %d face(s) nobody walks on, %d left out "
                  "(a mesh of more than %d faces, or more than %d faces in all) areaPtr=%p",
                  pieces, faces, leftOut, kMaxPieceFaces, kMaxFaces, area);
}

}  // namespace acc::guidance::furniture
