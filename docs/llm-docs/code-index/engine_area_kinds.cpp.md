# engine_area_kinds.cpp (198 lines)

Source: `patches/Accessibility/engine_area_kinds.cpp`

What kind of object this is: a usable placeable, an empty container and its item count, a landmark waypoint, a transition trigger and its geometry, a detected trap, and an object's local booleans.

## Declarations (in source order)

- L18 `bool ReadContainerCount(void* gameObject, int& count)`: Item count of a loot container; false for anything else.
- L42 `bool IsUsablePlaceable(void* placeable)`
- L54 `bool IsEmptyContainer(void* gameObject)`
- L59 `bool IsSpentContainer(void* gameObject)`
- L64 `bool IsLandmarkWaypoint(void* waypoint)`
- L68 `bool IsTransitionTrigger(void* trigger)`
- L112 `bool IsScriptZone(void* trigger)`
- L118 `int GetTriggerGeometry(void* trigger, Vector* out, int maxVerts)`
- L137 `int GetTriggerCentroid(void* trigger, Vector& out)`
- L149 `bool GetObjectLocalBoolean(void* gameObject, int index)`
- L161 `bool TrapDetectedByAnyOf(void* gameObject, const uint32_t* ids, int idCount)`
- L192 `int GetContainerItemCount(void* gameObject)`
