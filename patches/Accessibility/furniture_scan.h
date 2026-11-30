// Reads the floor every placeable of an area takes up into
// furniture_footprints.h.

#pragma once

namespace acc::guidance::furniture {

// Gives the set anew from the placeables that stand in `area` now; a null
// area empties it.
void Refresh(void* area);

}  // namespace acc::guidance::furniture
