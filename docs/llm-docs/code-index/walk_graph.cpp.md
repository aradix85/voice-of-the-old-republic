# walk_graph.cpp (103 lines)

Source: `patches/Accessibility/walk_graph.cpp`

The nav graph as the mod walks it — see walk_graph.h.

## Declarations (in source order)

- L18 `bool FloorUnder(const Vector& p, void* /*ctx*/)`
- L22 `bool NoWallBetween(const Vector& a, const Vector& b, void* ctx)`
- L32 `void AddLinkedNode(NavGraphSnapshot& g, const Vector& pos, int linkTo)`: Appends `node` to the graph with one link, to `linkTo`.
- L55 `FloorQuery FloorQueryOver(WallSet& set)`
- L59 `bool SnapshotWalkGraph(void* area, NavGraphSnapshot& out)`
