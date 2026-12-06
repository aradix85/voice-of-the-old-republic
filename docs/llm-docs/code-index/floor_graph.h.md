# floor_graph.h (63 lines)

Source: `patches/Accessibility/floor_graph.h`

A nav graph over the walkmesh floor, for an area whose path file holds no points.

The engine plans a long walk over an area's path points, and the mod's rooms, regions, door walks and routes are all built on that same graph. KOTOR 2 ships areas without a single point: 350NAR (the copy of the Refugee Landing Pad the companions cross), 352NAR, 853NIH, 907MAL and 908MAL. There a walk of more than a few metres never started and the mod had no route to offer in its place. Engine-free, for the unit tests.

## Declarations (in source order)

- L21 `struct FloorGraph`
- L28 `struct FloorBounds`: The part of the floor plan the grid is laid over.
- L36 `struct Doorway`: A door a creature passes through.
- L58 `FloorGraph BuildFloorGraph(const FloorQuery& shut, const FloorQuery& open, const FloorBounds& bounds, int maxNodes, const std::vector<Doorway>& doors)`: One node in every grid cell that holds a spot a creature can stand on, as near to the cell's middle as the floor allows, and an edge between the nodes of two neighbouring cells (the diagonal ones too) that a creature ...
