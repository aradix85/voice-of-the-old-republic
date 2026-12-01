# hostile_scan.h (23 lines)

Source: `patches/Accessibility/hostile_scan.h`

The living hostile creatures of the current area.

## Declarations (in source order)

- L16 `bool IsLivingHostile(void* serverObject)`: True for a creature that is alive and hostile, as the examine panel's Faction row has it (examine_view::IsHostileCreature): an enemy that has yielded and turned neutral no longer counts.
- L20 `void* Nearest(const Vector& from, float maxM)`: The living hostile creature nearest to `from` in the plane, within `maxM`; null when there is none.

Also 1 constants or variables at namespace scope.
