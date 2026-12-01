# floor_route.cpp (260 lines)

Source: `patches/Accessibility/floor_route.cpp`

A way over the walkmesh floor — see floor_route.h.

## Declarations (in source order)

- L48 `Search SearchBox(const FloorQuery& q, const Vector& from, const Vector& to, float marginM, int& asked, std::vector<Vector>& cells)`: The shortest way over the grid cells of the box `marginM` round the two ends, the cells from the first after `from` to `to` itself.
- L153 `bool WideClear(const FloorQuery& q, const Vector& a, const Vector& b)`
- L163 `bool Standable(const FloorQuery& q, const Vector& p)`
- L175 `bool FindFloorRoute(const FloorQuery& q, const Vector& from, const Vector& to, std::vector<Vector>& out, float marginM)`
- L207 `bool RoundObstacles(const FloorQuery& all, const FloorQuery& obstacles, const Vector& from, const Vector& to, std::vector<Vector>& out)`
