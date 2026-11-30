# engine_area_walls.cpp (213 lines)

Source: `patches/Accessibility/engine_area_walls.cpp`

Walkmesh extraction: reads each room's collision mesh from CSWSArea's room list, takes its faces to world space, and builds the area's wall cache (perimeter edges minus portals and duplicates, filtered in walkmesh_geometry.cpp) and its floor triangle cache.

## Declarations (in source order)

- L46 `bool ReadCollisionMesh(void* mesh, RoomMesh* m)`: The CSWCollisionMesh every surface mesh starts with; no adjacency.
- L62 `bool ReadRoomMesh(void* surfaceMesh, RoomMesh* m)`
- L72 `void LocalToWorld(void* surfaceMesh, Vector* p)`: CCollisionMesh::LocalToWorld.
- L83 `bool ReadFace(const RoomMesh& m, uint32_t f, Face* out)`: False on a fault: the face is skipped.
- L101 `void ForEachRoomMesh(void* area, Fn fn)`
- L122 `void ForEachSide(const RoomMesh& m, Fn fn)`
- L135 `int CollectTriSides(void* area)`: Fills s_triSides; returns how many it holds.
- L154 `int BuildAreaWallCache(void* area, WallEdge* outBuf, int maxEdges)`
- L180 `int BuildAreaFloorCache(void* area, FloorTri* outBuf, int maxTris)`
- L197 `int ReadPlaceableFootprint(void* placeable, FloorTri* outBuf, int maxTris)`
