# door_nodes.h (60 lines)

Source: `patches/Accessibility/door_nodes.h`

Nav nodes for the floor behind doors the path file stops at.

The mod's rooms, regions, door walks and routes are all built on the nav graph, on the assumption that a room behind a door holds a path point. In KOTOR 1 it does. KOTOR 2 ships rooms without one: the Ebon Hawk's storage compartment (003EBO), a room of four by four metres behind a door, with the damaged HK unit in it. No nav edge passes that door, so nothing knew a room lay behind it: Enter on the droid started no door walk and the rescue walk ended on the wrong side of a wall. Engine-free, for the unit tests.

## Declarations (in source order)

- L37 `bool DoorOnSegment(const Vector& a, const Vector& b, const Vector& door, bool* outBeside = nullptr)`: True when the door stands on the segment a-b: its projection falls on the segment and it lies within 1.5 m of it.
- L42 `struct DoorNode`: A node to add to the nav graph: where, and the index of the node in front of the door it is linked to.
- L54 `std::vector<DoorNode> NodesBehindDoors(const std::vector<Vector>& nodes, const std::vector<std::pair<int, int>>& edges, const std::vector<Vector>& doors, const FloorQuery& q)`: For every door that no nav edge passes through: when a creature can stand two metres behind it, seen from the nearest node with the door in plain sight, and no node has that spot in plain sight from its own side of th...
