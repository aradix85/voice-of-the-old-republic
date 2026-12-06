# walk_graph.cpp (192 lines)

Source: `patches/Accessibility/walk_graph.cpp`

The nav graph as the mod walks it — see walk_graph.h.

## Declarations (in source order)

- L20 `bool FloorUnder(const Vector& p, void* ctx)`
- L26 `bool NoWallBetween(const Vector& a, const Vector& b, void* ctx)`
- L36 `void AddLinkedNode(NavGraphSnapshot& g, const Vector& pos, int linkTo)`: Appends `node` to the graph with one link, to `linkTo`.
- L71 `const NavGraphSnapshot& FloorGraphOf(void* area, WallSet& set)`
- L140 `FloorQuery FloorQueryOver(WallSet& set)`
- L144 `bool SnapshotWalkGraph(void* area, NavGraphSnapshot& out)`
