# floor_route.h (53 lines)

Source: `patches/Accessibility/floor_route.h`

A way over the walkmesh floor between two spots the nav graph does not join: the ends of a route (from the player to the first path point, from the last one to the target) and areas whose path file misses points, such as the Ebon Hawk's port dormitory in KOTOR 2's 005EBO. Engine-free: the floor and the walls come in as two questions, so the unit tests cover it.

## Declarations (in source order)

- L17 `struct FloorQuery`: What the search asks.
- L25 `bool Standable(const FloorQuery& q, const Vector& p)`: A creature can stand at p: floor under it and all round it at shoulder width (half a metre), with no wall in between.
- L29 `bool WideClear(const FloorQuery& q, const Vector& a, const Vector& b)`: A creature walks straight from a to b: no wall on the line, nor at shoulder width on either side.
- L39 `bool FindFloorRoute(const FloorQuery& q, const Vector& from, const Vector& to, std::vector<Vector>& out, float marginM = kFloorSearchMarginM)`: Appends the corners of a way from `from` to `to` to `out`, `to` last and `from` left out; every leg keeps a creature's shoulder width off the walls where the floor allows.
- L49 `bool RoundObstacles(const FloorQuery& all, const FloorQuery& obstacles, const Vector& from, const Vector& to, std::vector<Vector>& out)`: The straight leg from `from` to `to` crosses no wall, but things stand on the floor that the area's walkmesh does not know (furniture_footprints.h).

Also 1 constants or variables at namespace scope.
