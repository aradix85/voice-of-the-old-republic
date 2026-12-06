# spatial_wall_surfaces.cpp (169 lines)

Source: `patches/Accessibility/spatial_wall_surfaces.cpp`

The wall and floor caches of the current area — see spatial_wall_surfaces.h.

## Declarations (in source order)

- L26 `void Tick()`
- L38 `bool GetCachedWalls(const acc::engine::WallEdge*& outBuf, int& outCount)`
- L45 `void* CachedArea()`
- L49 `int Rebuilds()`
- L53 `void Clear()`
- L58 `void RebuildForArea(void* area)`
- L89 `bool NearestWalkableFloor(const Vector& p, float maxM, Vector& outPoint)`
- L94 `bool FloorSpotNear(const Vector& p, float maxM, Vector& outSpot)`
- L98 `bool OverWalkableFloor(const Vector& p)`
- L102 `bool StraightStepFree(const Vector& from, const Vector& to)`
- L111 `int FloorZCandidatesAt(float x, float y, float* outZ, int maxOut)`
