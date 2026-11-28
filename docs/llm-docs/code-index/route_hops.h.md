# route_hops.h (22 lines)

Source: `patches/Accessibility/route_hops.h`

The hops of a route walk as a plain array, apart from the game.

## Declarations (in source order)

- L11 `inline bool HalveHop(Vector* route, int& count, int max, int at, const Vector& from)`: Puts the point halfway between `from` and hop `at` into the route before that hop, so that the walk reaches it in two.
