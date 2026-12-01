# exit_memory_graph.cpp (503 lines)

Source: `patches/Accessibility/exit_memory_graph.cpp`

The region graph and walking routes: shortest walks with and without locked doors, the exit to take, route words, the two sides of a door, doorway slivers of area doors, reachability flags for the cycles, /rooms.

## Declarations (in source order)

- L42 `bool BuildGraph(void* area, const Vector& player, Graph& g)`
- L102 `std::string ExitToward(const Graph& g, int hop, Vector* outPos)`: The exit of the player's region that leads into region index `hop`, numbered like the cycles ("Door 2 East").
- L129 `bool InPlainReach(const Graph& g, const Vector& targetPos)`: True when the player walks to `targetPos` in a straight line: on the same storey, with no wall between.
- L143 `Route RouteToIndex(const Graph& g, int t, const Vector& targetPos)`: The way from the player to `targetPos`, which lies in region index `t`.
- L167 `int IndexAt(const Graph& g, const Vector& pos)`
- L174 `int TargetIndex(const Graph& g, void* obj, const Vector& pos)`
- L185 `Route RouteTo(const Graph& g, const Vector& targetPos)`
- L189 `std::string RouteText(const Route& r)`
- L219 `bool DoorSides(const Graph& g, const Vector& doorPos, int& nearId, int& farId)`: Where a door leads, from the player's side: the compass direction through it and the region beyond ("leads West, to a corridor, visited"; "leads South, back").
- L292 `std::string DoorBeyond(const Graph& g, const Vector& doorPos, int* outNear)`
- L339 `int DoorwaySliverOwner(void* area, int region, Vector* outCentre)`
- L389 `bool UnreachableFlags(void* const* objs, const Vector* positions, int count, bool* out)`
- L407 `Vector RegionWalkPoint(void* area, int id, const Vector& centre)`
- L437 `bool BeyondDoor(const Vector& doorPos, Vector& out, int* outRegion)`
- L454 `void* OnwardDoor(int region, const Vector& passedDoorPos)`
- L471 `bool ListRegions(std::vector<RegionSummary>& out, std::vector<std::pair<int, int>>& links)`
