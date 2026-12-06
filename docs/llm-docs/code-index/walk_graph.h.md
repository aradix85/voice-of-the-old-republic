# walk_graph.h (37 lines)

Source: `patches/Accessibility/walk_graph.h`

The nav graph as the mod walks it: the engine's path points, or a graph of the mod's own where the area has none (floor_graph.h), and a node of the mod's own behind every door the path file stops at (door_nodes.h). The rooms, the regions and the routes are all built from this one snapshot, so a room the path file leaves out is a room to each of them.

## Declarations (in source order)

- L18 `struct WallSet`: The walls a floor question is asked against, and the faces of furniture whose floor counts as none (furniture_footprints.h).
- L27 `FloorQuery FloorQueryOver(WallSet& set)`: The floor of the area the wall cache holds but for what `set` has taken, and `set` as its walls.
- L34 `bool SnapshotWalkGraph(void* area, acc::engine::navgraph::NavGraphSnapshot& out)`: SnapshotNavGraph, with the nodes behind doors added once the wall cache holds this area.
