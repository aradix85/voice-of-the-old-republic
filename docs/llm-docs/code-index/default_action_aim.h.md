# default_action_aim.h (28 lines)

Source: `patches/Accessibility/default_action_aim.h`

Bare R with a target that is no enemy, while an enemy stands near.

R is the engine's "default action on the current target", and the player knows it as the attack key: the idle notice asks for it when the controlled character stands idle in a fight. The engine keeps its target when that target stops being an enemy. In KOTOR 2's Echani sparring a beaten sister turns neutral while the next one goes on striking, the default action on her becomes talk, and that talk forfeits the match (patch-20261201-174108, 17:51:45Z and 17:52:29Z). A blind player cannot see the target change sides.

So when the engine's target is no living enemy and one stands within hostiles::kNearM, R goes to an enemy instead: the narrated target if that is one, else the nearest. With no enemy near, R stays the engine's.

## Declarations (in source order)

- L21 `bool OwnsPress()`: The R event in the engine's input route (input_pipeline).
- L25 `bool AttackEnemyInstead()`: The R press in the key poll.
