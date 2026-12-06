# walk_graph.cpp (236 lines)

Source: `patches/Accessibility/walk_graph.cpp`

The nav graph as the mod walks it — see walk_graph.h.

## Declarations (in source order)

- L21 `bool FloorUnder(const Vector& p, void* ctx)`
- L27 `bool NoWallBetween(const Vector& a, const Vector& b, void* ctx)`
- L37 `void AddLinkedNode(NavGraphSnapshot& g, const Vector& pos, int linkTo)`: Appends `node` to the graph with one link, to `linkTo`.
- L85 `bool DoorwayOf(const WallSet& set, const Vector& door, Doorway& out)`: The doorway a door stands in, read off the walls: the nearest wall is a jamb, the way through runs square to the line to it, and an outline that reaches the jambs closes it (the flat sides of an octagon lie at 0.92 of...
- L105 `const NavGraphSnapshot& FloorGraphOf(void* area, WallSet& set)`
- L184 `FloorQuery FloorQueryOver(WallSet& set)`
- L188 `bool SnapshotWalkGraph(void* area, NavGraphSnapshot& out)`
