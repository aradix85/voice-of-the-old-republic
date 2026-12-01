# default_action_aim.cpp (82 lines)

Source: `patches/Accessibility/default_action_aim.cpp`

Bare R with a target that is no enemy (default_action_aim.h).

## Declarations (in source order)

- L31 `bool InWorldWithoutPanel()`
- L40 `void* EnemyToAimAt()`: The enemy R should go to, null when R is the engine's: its own target is a living enemy already, or no enemy stands near.
- L59 `bool OwnsPress()`
- L65 `bool AttackEnemyInstead()`
