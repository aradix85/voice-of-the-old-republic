// Bare R in the world: the attack key.
//
// R is the engine's "default action on the current target", and the player
// knows it as the attack key: the idle notice asks for it when the controlled
// character stands idle in a fight. The engine moves and keeps its target by
// itself, and a blind player cannot see that. In KOTOR 2's Echani sparring a
// beaten sister turns neutral while the next one goes on striking, the default
// action on her becomes talk, and that talk forfeits the match. When the last
// enemy of a fight dies the engine's target moves to a party member; a talk
// with her, open at that moment, keeps a script from starting the conversation
// that follows the fight (KOTOR 2, Master Vrook in the Crystal Cave), and
// nothing starts it again.
//
// So R reaches the engine only when its target is a living enemy. Otherwise R
// goes to an enemy within hostiles::kNearM, the narrated target if that is
// one, else the nearest, and with none that near the press is dropped.
// Talking and opening are Enter's.

#pragma once

namespace acc::default_aim {

// The R event in the engine's input route (input_pipeline). True when the
// press is the mod's, so the engine's default action must not run.
bool OwnsPress();

// The R press in the key poll. True when the press was the mod's: it went to
// an enemy, or there was none and it was dropped. False leaves the press, and
// the announce of the engine's attack, as they were.
bool TakePress();

}  // namespace acc::default_aim
