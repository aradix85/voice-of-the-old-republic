# room_topology_internal.h (382 lines)

Source: `patches/Accessibility/room_topology_internal.h`

Internal to the room_topology module (room_topology*.cpp); no other file includes it. The public interface is room_topology.h. Here: what the files share.

## Declarations (in source order)

- L121 `struct DoorRecord`: Cached state for the current area.
- L152 `struct TransitionRecord`: Walk-through area-transition triggers (CSWSTrigger with a non-empty transition destination).
- L168 `struct AreaGraph`
- L225 `struct DoorStabilityState`
- L244 `enum EdgeClass`: Unified edge classifier — Clear / Door / Blocked.
- L250 `struct EdgeResult`
- L288 `struct BuildPasses`: The working set BuildForArea's passes hand to each other.
- L326 `void SnapshotDoors(void* area)`: room_topology_doors.cpp
- L327 `void SnapshotTransitionTriggers(void* area)`
- L328 `int FindDoorOnEdge(const Vector& a, const Vector& b, bool* outBeside = nullptr)`
- L329 `EdgeResult ClassifyEdge(void* areaForDiag, const Vector& a, const Vector& b, const char* callerCtx)`
- L332 `int UFFind(int x)`: room_topology_merge.cpp
- L333 `void UFUnite(int a, int b)`
- L334 `void ComputeChainStraightness(const acc::engine::navgraph::NavGraphSnapshot& g, int n, BuildPasses& bp)`
- L335 `void PassCoreMerge(const acc::engine::navgraph::NavGraphSnapshot& g, int n, BuildPasses& bp)`
- L336 `void PassCornerFold(const acc::engine::navgraph::NavGraphSnapshot& g, int n, BuildPasses& bp)`
- L339 `void AbsorbAdjacentStragglers(const acc::engine::navgraph::NavGraphSnapshot& g, int n, BuildPasses& bp)`: room_topology_absorb.cpp
- L340 `void AbsorbStragglersByBoundingBox(void* area, const acc::engine::navgraph::NavGraphSnapshot& g, int n, BuildPasses& bp)`
- L341 `void AbsorbOpenEndedPendants(const acc::engine::navgraph::NavGraphSnapshot& g, int n, BuildPasses& bp)`
- L344 `int Degree(const acc::engine::navgraph::NavGraphSnapshot& g, int node)`: room_topology_shape.cpp
- L345 `void ComputeNodeShapeFeatures(const acc::engine::navgraph::NavGraphSnapshot& g, int n, bool* nodeOpen, bool* nodeRoom, float* nodeFloorZ, bool* nodeDeadEnd, float (*nodeAxisExt)[4])`
- L346 `bool ComputeCentroidAxis(const Vector& centroid, float floorZ, const float* memberExt, acc::strings::Id& outAxisId)`
- L347 `int AxisOctantMask(acc::strings::Id axisId)`
- L348 `void PassClassifyClusters(void* area, const acc::engine::navgraph::NavGraphSnapshot& g, int n, BuildPasses& bp)`
- L351 `acc::strings::Id OctantFromVector(float dx, float dy)`: room_topology_words.cpp
- L352 `int OctantBit(acc::strings::Id dir)`
- L353 `acc::strings::Id BitToOctant(int bit)`
- L354 `std::string RenderTransitionExit(int trigIdx, const Vector& centroid)`
- L355 `void AppendListEntry(std::string& list, const std::string& entry)`
- L356 `void NoteExit(const std::string& entry, const Vector& pos)`
- L357 `Vector ExitPoint(int doorIdx, const Vector& fallback)`
- L358 `std::string RenderDoorDirection(int doorIdx, const char* dirWord)`
- L359 `std::string RenderCorridorAxis(int bitA, int doorA, bool deadA, int bitB, int doorB, bool deadB, bool rampA, bool rampB, const Vector& posA, const Vector& posB)`
- L360 `std::string DirEntry(acc::strings::Id dirId, bool markDeadEnd, bool markRamp = false)`
- L361 `const char* FarEndSuffix(int bit, const Vector& exitPos, const float* bboxXY)`
- L362 `bool ExitIsRamp(int nb, float clusterFloorZ)`
- L365 `void ClassifyAsArea(const acc::engine::navgraph::NavGraphSnapshot& g, int n, const Vector& centroid, float centroidFloorZ, const int* externalNbs, const int* externalSrcs, const int* externalDoorIdx, int externalCount, int areaHint, bool isLargeArea, const float* bboxXY, const float* axisExt, const bool* nodeDeadEnd, const std::string& trigEntries, std::string& outLabel, int& outKind, int& outSig)`: room_topology_label_kinds.cpp
- L366 `void ClassifyAsDeadEnd(const acc::engine::navgraph::NavGraphSnapshot& g, int n, const Vector& centroid, float centroidFloorZ, const int* externalNbs, const int* externalDoorIdx, int trigCount, bool gateAgrees, const std::string& trigEntries, std::string& outLabel, int& outKind, int& outSig, bool& outFiltered)`
- L367 `void ClassifyAsCorridor(const acc::engine::navgraph::NavGraphSnapshot& g, int n, const Vector& centroid, float centroidFloorZ, const int* externalNbs, const int* externalDoorIdx, const bool* nodeDeadEnd, const std::string& trigEntries, std::string& outLabel, int& outKind, int& outSig)`
- L368 `void ClassifyDemotedToDeadEnd(const Vector& centroid, const int octantDoorIdx[8], const int realExitBits[8], const bool octantAllRamp[8], const Vector octantPos[8], const std::string& trigEntries, std::string& outLabel, int& outKind, int& outSig)`
- L369 `void ClassifyDemotedToCorridor(const Vector& centroid, const int octantDoorIdx[8], const int realExitBits[8], const bool octantAllRamp[8], const Vector octantPos[8], const std::string& trigEntries, std::string& outLabel, int& outKind, int& outSig)`
- L370 `void EmitJunctionLabel(const bool octantHasExit[8], const bool octantAllDeadEnd[8], const int octantDoorIdx[8], const bool octantAllRamp[8], const Vector octantPos[8], const std::string& trigEntries, std::string& outLabel, int& outKind, int& outSig)`
- L373 `void ClassifyCluster(const acc::engine::navgraph::NavGraphSnapshot& g, const Vector& centroid, const int* externalNbs, const int* externalSrcs, const int* externalDoorIdx, int externalCount, const int* trigIdxs, int trigCount, int areaHint, float centroidFloorZ, bool isLargeArea, const float* bboxXY, const float* axisExt, const bool* nodeDeadEnd, bool terminalDeadEndAgrees, std::string& outLabel, int& outKind, int& outSig, bool& outFiltered)`: room_topology_label.cpp
- L376 `void LogDoorSnapshotDetails(void* area)`: room_topology_diag.cpp
- L377 `void LogNavWallCrossings(const acc::engine::navgraph::NavGraphSnapshot& g)`
- L378 `void LogTopologyMetrics(const acc::engine::navgraph::NavGraphSnapshot& g, int n)`
- L379 `void LogClusterMemberAdjacency(const acc::engine::navgraph::NavGraphSnapshot& g, int n)`

Also 27 constants or variables at namespace scope.
