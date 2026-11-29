# stand_spot.h (52 lines)

Source: `patches/Accessibility/stand_spot.h`

Where a creature stands to act on a target the engine plots no walk to. Engine-free: the floor and the walls come in as a FloorQuery.

## Declarations (in source order)

- L17 `inline bool SeesTarget(const FloorQuery& q, const Vector& from, const Vector& target)`: No wall between `from` and the side of the target that faces it.
- L31 `inline Vector StandSpotBefore(const FloorQuery& q, const Vector& target, const Vector& toward, float distM)`: The spot `distM` from `target` on the side of `toward`, when a creature can stand there.

Also 1 constants or variables at namespace scope.
