# floor_route.cpp (203 lines)

Source: `patches/Accessibility/floor_route.cpp`

A way over the walkmesh floor — see floor_route.h.

## Declarations (in source order)

- L37 `bool WideClear(const FloorQuery& q, const Vector& a, const Vector& b)`
- L47 `bool Standable(const FloorQuery& q, const Vector& p)`
- L59 `bool FindFloorRoute(const FloorQuery& q, const Vector& from, const Vector& to, std::vector<Vector>& out, float marginM)`
- L155 `bool RoundObstacles(const FloorQuery& all, const FloorQuery& obstacles, const Vector& from, const Vector& to, std::vector<Vector>& out)`
