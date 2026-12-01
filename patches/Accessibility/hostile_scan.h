// The living hostile creatures of the current area.

#pragma once

#include "engine_offsets_types.h"  // Vector

namespace acc::hostiles {

// A hostile this near is one the fight is with: the idle notice asks for R
// when one is, and R then attacks it.
constexpr float kNearM = 25.0f;

// True for a creature that is alive and hostile, as the examine panel's
// Faction row has it (examine_view::IsHostileCreature): an enemy that has
// yielded and turned neutral no longer counts.
bool IsLivingHostile(void* serverObject);

// The living hostile creature nearest to `from` in the plane, within `maxM`;
// null when there is none.
void* Nearest(const Vector& from, float maxM);

}  // namespace acc::hostiles
