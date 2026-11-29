# route_hops.h (50 lines)

Source: `patches/Accessibility/route_hops.h`

The hops of a route walk as a plain array, apart from the game.

## Declarations (in source order)

- L12 `inline int Openness(const FloorQuery& q, const Vector& a, const Vector& b)`: How open the straight way from a to b is: 2 with a creature's width clear of walls, 1 with the line alone clear, 0 with a wall on it.
- L24 `inline bool HopDone(const Vector* route, int count, int at, const Vector& pos, float nearM, const FloorQuery& q)`: The walk is done with hop `at` where the player stands, `pos`: within `nearM` of the hop's point, and the way to the hop after it is as open from `pos` as from that point.
- L37 `inline bool HalveHop(Vector* route, int& count, int max, int at, const Vector& from, float nearM)`: Puts the point halfway between `from` and hop `at` into the route before that hop, so that the walk reaches it in two.
