# exit_memory_zones.cpp (169 lines)

Source: `patches/Accessibility/exit_memory_zones.cpp`

Script zones as places to explore: which ones the player has stood in (kept per area in the save, ACC_ZONE_<area>), the nearest one left for the overview, and the ones no walk got into.

A script zone is a trigger that only runs a script (engine::IsScriptZone). Most are crossed on the way through a room and never matter. One in a corner nobody walks into can be the only way to use what stands there: the orbital shuttles of Citadel Station are part of the hangar's model, with nothing but a script trigger at the ramp. So a zone not stood in yet is a place to explore once the regions are done. It is never named: the makers' name for a trigger says what its script is about to do ("Dobo Ambush").

## Declarations (in source order)

- L47 `void ForEachZone(void* area, Fn fn)`
- L60 `void Persist()`
- L73 `void GiveUp(const char* why)`: Without this a zone the engine starts no walk to (its middle off the walkable floor) would stay the nearest place for good, in front of the door to try and the way out.
- L81 `void TickZoneWalk()`
- L99 `void OnAreaEnteredZones()`
- L107 `void LoadZones()`
- L121 `void TickZones()`
- L141 `void FindZone(const Graph& g, Overview& o)`
- L162 `void WatchZoneWalk(const Vector& pos)`
