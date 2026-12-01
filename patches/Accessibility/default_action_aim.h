// Bare R with a target that is no enemy, while an enemy stands near.
//
// R is the engine's "default action on the current target", and the player
// knows it as the attack key: the idle notice asks for it when the controlled
// character stands idle in a fight. The engine keeps its target when that
// target stops being an enemy. In KOTOR 2's Echani sparring a beaten sister
// turns neutral while the next one goes on striking, the default action on
// her becomes talk, and that talk forfeits the match (patch-20261201-174108,
// 17:51:45Z and 17:52:29Z). A blind player cannot see the target change sides.
//
// So when the engine's target is no living enemy and one stands within
// hostiles::kNearM, R goes to an enemy instead: the narrated target if that is
// one, else the nearest. With no enemy near, R stays the engine's.

#pragma once

namespace acc::default_aim {

// The R event in the engine's input route (input_pipeline). True when the
// press is the mod's, so the engine's default action must not run.
bool OwnsPress();

// The R press in the key poll. True when it went to an enemy; false leaves
// the press, and the announce of its default action, as they were.
bool AttackEnemyInstead();

}  // namespace acc::default_aim
