// Script triggers that are a way out of the area though the engine does not
// mark them: no Transition cursor, no destination. Engine-free.
//
// A sighted player finds such a trigger by what stands on it. The orbital
// shuttles in Citadel Station's dock module (KOTOR 2, 201tel) are part of the
// hangar's model; the trigger at each ramp (script k_orb_shuttle2) starts the
// conversation 201shu, which offers the flight to the surface. Nothing in the
// trigger tells it from an ambush or a cutscene trigger, and no rule over the
// scripts and conversations does either (tried over KOTOR 2's 457 script
// triggers: the conversations with people it took for boarding outnumbered
// the shuttles), so these are known by tag.
//
// The table names what has been met in play. Every other script trigger is
// found without a name, as a place not stood in yet (exit_memory_zones.cpp).
//
// Read from KOTOR 2's modules (with TSLRCM). The Ebon Hawk's ramps
// (to_ebonhawk_custom) are script triggers too, but each lies on a marked
// transition and needs no entry here.

#pragma once

namespace acc::scripted_exits {

// True for the tag of such a trigger; case does not matter.
bool KnownByTag(const char* tag);

}  // namespace acc::scripted_exits
