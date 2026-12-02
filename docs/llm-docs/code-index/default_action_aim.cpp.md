# default_action_aim.cpp (88 lines)

Source: `patches/Accessibility/default_action_aim.cpp`

Bare R in the world: the attack key (default_action_aim.h).

## Declarations (in source order)

- L30 `bool InWorldWithoutPanel()`
- L39 `bool EngineTargetIsEnemy()`: The target the engine's default action acts on is the main interface's, not the action descriptor's: the descriptor can still name an earlier target.
- L46 `void* EnemyNear()`: The enemy R goes to when the engine's target is none; null when no enemy stands near.
- L59 `bool OwnsPress()`
- L65 `bool TakePress()`
