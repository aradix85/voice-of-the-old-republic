# engine_area_kinds.cpp (192 lines)

Source: `patches/Accessibility/engine_area_kinds.cpp`

What kind of object this is: a usable placeable, an empty container and its item count, a landmark waypoint, a transition trigger and its geometry, a detected trap, and an object's local booleans.

## Declarations (in source order)

- L18 `bool ReadContainerCount(void* gameObject, int& count)`: Item count of a loot container; false for anything else.
- L42 `bool IsUsablePlaceable(void* placeable)`
- L54 `bool IsEmptyContainer(void* gameObject)`
- L59 `bool IsSpentContainer(void* gameObject)`
- L64 `bool IsLandmarkWaypoint(void* waypoint)`
- L68 `bool IsTransitionTrigger(void* trigger)`
- L112 `int GetTriggerGeometry(void* trigger, Vector* out, int maxVerts)`
- L131 `int GetTriggerCentroid(void* trigger, Vector& out)`
- L143 `bool GetObjectLocalBoolean(void* gameObject, int index)`
- L155 `bool TrapDetectedByAnyOf(void* gameObject, const uint32_t* ids, int idCount)`
- L186 `int GetContainerItemCount(void* gameObject)`
