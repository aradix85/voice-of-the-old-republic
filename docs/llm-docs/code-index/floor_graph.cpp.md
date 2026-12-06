# floor_graph.cpp (180 lines)

Source: `patches/Accessibility/floor_graph.cpp`

A nav graph over the walkmesh floor — see floor_graph.h.

## Declarations (in source order)

- L31 `Grid LayGrid(const FloorBounds& b, float cellM)`
- L40 `int LatticeLines(float cellM, float stepM)`: The lines of a lattice of `stepM` across a cell, the first half a step in from the cell's edge: line i lies at (i + 0.5) * stepM.
- L44 `float LatticeAt(int line, float stepM)`
- L48 `bool AnyFloorInCell(const FloorQuery& q, const Grid& g, int col, int row)`
- L62 `bool SpotInCell(const FloorQuery& q, const Grid& g, int col, int row, Vector& out)`: The standable spot of the cell nearest its middle.
- L86 `FloorGraph BuildOnGrid(const FloorQuery& q, const Grid& g)`
- L124 `void AddDoorCrossings(const FloorQuery& shut, const FloorQuery& open, const std::vector<Doorway>& doors, FloorGraph& g)`
- L158 `FloorGraph BuildFloorGraph(const FloorQuery& shut, const FloorQuery& open, const FloorBounds& bounds, int maxNodes, const std::vector<Doorway>& doors)`
