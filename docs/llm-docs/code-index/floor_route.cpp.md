# floor_route.cpp (152 lines)

Source: `patches/Accessibility/floor_route.cpp`

A way over the walkmesh floor — see floor_route.h.

## Declarations (in source order)

- L31 `bool WideClear(const FloorQuery& q, const Vector& a, const Vector& b)`: No wall on the line from a to b, nor at shoulder width on either side.
- L43 `bool Standable(const FloorQuery& q, const Vector& p)`
- L55 `bool FindFloorRoute(const FloorQuery& q, const Vector& from, const Vector& to, std::vector<Vector>& out)`
