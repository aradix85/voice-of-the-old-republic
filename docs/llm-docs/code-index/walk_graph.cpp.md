# walk_graph.cpp (105 lines)

Source: `patches/Accessibility/walk_graph.cpp`

The nav graph as the mod walks it — see walk_graph.h.

## Declarations (in source order)

- L18 `bool FloorUnder(const Vector& p, void* ctx)`
- L24 `bool NoWallBetween(const Vector& a, const Vector& b, void* ctx)`
- L34 `void AddLinkedNode(NavGraphSnapshot& g, const Vector& pos, int linkTo)`: Appends `node` to the graph with one link, to `linkTo`.
- L57 `FloorQuery FloorQueryOver(WallSet& set)`
- L61 `bool SnapshotWalkGraph(void* area, NavGraphSnapshot& out)`
