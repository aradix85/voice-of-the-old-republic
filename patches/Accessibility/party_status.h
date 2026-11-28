// Party status — everyone's health on one key, a notice when someone can
// level up, and who in the party is best at Security.
//
// H speaks only the controlled leader. A sighted player sees every party
// portrait's health bar and the level-up arrow on the portrait at a glance;
// this module gives the same overview:
//
//   Ctrl+H  -> "Korasha 10 of 13, can level up; Trask 27 of 36"
//
// and, once per member each time it becomes true (polled about once a
// second, held back during combat, dialogue and screens):
//
//   "Korasha can level up"
//
// Without that notice a player can walk into "You must level up before you
// pass through the door" with no idea why the door stays shut.
//
// BestSecurity feeds the lock detail ("Security 15, best in your party:
// Trask with 4"). KOTOR 1: skill rank + Wisdom modifier read from
// CSWSCreatureStats (1.03 address DB), the skill's key ability in
// skills.2da; item bonuses are not counted. KOTOR 2: the engine's own
// GetSkillRank, the number the game rolls with.

#pragma once

#include <string>

namespace acc::party_status {

// Ctrl+H (Action::PartyStatusAnnounce). Called from the input poll router.
void PollHotkey();

// "Korasha 10 of 13; Trask 27 of 36". Empty when no party member can be read.
// `forKey` is the answer to Ctrl+H: it adds ", can level up" after a member,
// and for a member who is not with the controlled one where that member is,
// in the words of the cycles ("3 o'clock, 12 metres, behind a locked door").
std::string HealthLine(bool forKey);

// True when a party member is at zero hit points or below.
bool AnyoneDown();

// The companions farther than `beyondM` from the controlled character, by
// name ("Mission, Zaalbar"). Empty when everyone is that near. `outLeftM`
// gets their distances added up: it shrinks while any of them is coming.
std::string MembersBehind(float beyondM, float* outLeftM = nullptr);

// Once per frame (core_tick): the level-up notice.
void Tick();

// Once per frame while the combat mode is watched (combat.cpp). In a fight,
// says "Korasha sinks to 150 of 323" when a party member's health sinks to
// half and again at a quarter; a member who enters the fight that low is told
// at its start. A sighted player sees the portrait bars drain; nothing spoke
// it, and a character fought on at 6 of 323 unnoticed.
void TickHealthWarnings(bool inCombat);

// The party member (player included) with the highest Security, name in
// the game codepage. False when nobody could be read (not in the world).
bool BestSecurity(std::string& outName, int& outScore);

// One creature's Security as BestSecurity counts it. False when it cannot
// be read.
bool SecurityOf(void* serverCreature, int& outScore);

}  // namespace acc::party_status
