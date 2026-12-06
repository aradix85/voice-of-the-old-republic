// The wall and floor caches of the current area, rebuilt when the player
// enters one. Room shapes, the Q/E wall test, route smoothing and the
// stuck probe read the walls; the wall probe reads the floor heights.

#pragma once

#include "engine_area.h"
#include "engine_offsets.h"

namespace acc::spatial::wall_surfaces {

// Sized for the Endar Spire (405-908 perimeter edges observed); open areas
// plausibly run higher. Overflow is logged per area change.
constexpr int kMaxWallEdges = 4096;

// Main thread, once per frame: rebuilds the caches when the player is in a
// new area. Without a player (menus, chargen, before spawn) the area is
// forgotten, so the next area load rebuilds.
void Tick();

// The cached perimeter edges, portal seams filtered. False before the first
// rebuild or for an area without walls. Borrowed: valid until the next
// rebuild.
bool GetCachedWalls(const acc::engine::WallEdge*& outBuf, int& outCount);

// The area Tick last built the caches for; null without a player. A caller
// that must not take the previous area's walls for the new one's checks this.
void* CachedArea();

// How many times the caches have been rebuilt. What a caller worked out over
// them is stale once this has moved on, also when the next area was given the
// address of the last.
int Rebuilds();

// Rebuilds both caches for this area; a null area clears them.
void RebuildForArea(void* area);

// Back to "no area": the accessors return false or empty.
void Clear();

// About 5500 faces for KOTOR 1's densest observed area, with 3x headroom
// over the Peragus builds; 8192 x 40 B is about 320 KB static. Overflow is
// logged per area change.
constexpr int kMaxFloorTris = 8192;

// Floor heights of the walkmesh triangles containing (x,y), one entry per
// stacked storey (bridge over tunnel), exact on ramps via plane
// interpolation. Fills outZ ascending, returns the count (0 when the point
// is off-mesh or before the first RebuildForArea). Primary source for
// wall_probe::ResolveProbeZ; the walls-only height vote is its fallback.
int FloorZCandidatesAt(float x, float y, float* outZ, int maxOut);

// acc::engine::NearestWalkableFloor over the cached floor: where the floor
// a creature can stand on comes nearest to p. False before the first rebuild.
bool NearestWalkableFloor(const Vector& p, float maxM, Vector& outPoint);

// acc::engine::FloorSpotNear over the cached floor: where to stand to be as
// near to p as the floor allows. False before the first rebuild.
bool FloorSpotNear(const Vector& p, float maxM, Vector& outSpot);

// acc::engine::OverWalkableFloor over the cached floor. False before the
// first rebuild.
bool OverWalkableFloor(const Vector& p);

// True when a creature can step from `from` to `to` in a straight line: `to`
// lies over walkable floor and no wall stands between. Also true when the
// caches cannot judge (not built, or `from` itself reads as off the floor).
bool StraightStepFree(const Vector& from, const Vector& to);

}  // namespace acc::spatial::wall_surfaces
