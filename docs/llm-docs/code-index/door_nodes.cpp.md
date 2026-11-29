# door_nodes.cpp (101 lines)

Source: `patches/Accessibility/door_nodes.cpp`

Nav nodes for the floor behind doors the path file stops at — see door_nodes.h.

## Declarations (in source order)

- L23 `bool DoorOnSegment(const Vector& a, const Vector& b, const Vector& door, bool* outBeside)`
- L48 `std::vector<DoorNode> NodesBehindDoors(const std::vector<Vector>& nodes, const std::vector<std::pair<int, int>>& edges, const std::vector<Vector>& doors, const FloorQuery& q)`
