# interact_dispatch.cpp (647 lines)

Source: `patches/Accessibility/interact_dispatch.cpp`

Enter / Shift+Enter on the narrated target. DispatchInteract is the one pipeline every caller shares (Enter, the bridge, door walk-through, exploration).

## Declarations (in source order)

- L41 `const char* KeyName(bool forceRadial)`
- L52 `void ArmInteractApproach(const char* name, void* target, bool inputDisabled, bool isDialog, uint32_t useHandle = 0, bool leavesArea = false, const Vector* walkEnd = nullptr)`: Arm the approach tracker (guidance_approach) for an Enter dispatch: it announces "way blocked" when the walk-to-act stalls out of range and gives input back on a blocked use.
- L73 `void SpeakNoFocus(const char* why)`
- L81 `void SpeakWithName(acc::strings::Id fmt, const char* name, char* out, size_t cap)`: Speak a format string with the target name in it; `out` keeps the line for the log.
- L90 `void* ResolveInteractTarget(uint32_t* outHandle)`: The interact target is whatever was last spoken as a target name (narrated_target: passive narration, the cycle keys).
- L106 `void ClearStaleApproach(void* target)`: A re-press on the target already being walked to: that attempt is by definition not progressing (a progressing one disarms on success), and stacking another action on its queue only deepens the churn.
- L116 `void LogDispatchCreature()`: Which creature the action will run on, for correlating a leader swap with the engine action that fires.
- L134 `bool RedirectLandmarkToDoor(void* target, const char* name, bool forceRadial)`: A map note placed at a door ("Largo's Apartment" on his door) means the door: a coordinate walk stops against it closed.
- L153 `void* TransitionTriggerNear(const Vector& p)`: The transition trigger nearest to `p` within 10 m, or null: a map note such as "To Sewers" sits at the trigger it names, and a walk to it leaves the area.
- L179 `bool RedirectLandmarkToTransition(void* target, const char* name, bool forceRadial)`: A map note that stands for a way out of the area means that way out.
- L220 `bool RedirectLandmarkToNamesake(void* target, const char* name, bool forceRadial)`
- L268 `bool WalkToTrigger(void* target, uint32_t handle, const char* name, acc::filter::CycleCategory cat, bool forceRadial)`: Transitions and script zones are trigger regions that fire on walk-in and landmarks are waypoints: none has a use node, so a use would never move the PC (and report a false "way blocked").
- L316 `bool WalkThroughOpenDoor(void* target, uint32_t handle, const char* name)`: An open door has no verb, but Enter on it means going through: walk into the region beyond it.
- L358 `void AnnouncePick(const acc::picker::ActionSnapshot& snap, uint32_t handle, const char* name, acc::filter::CycleCategory cat, bool forceRadial, char* msg, size_t cap)`: The pre-roll for a picked action.
- L386 `bool UseWithInputDisabled(uint32_t handle, bool* inputDisabled)`: AddUseObjectAction with input disabled, its proven contract: on success engine_player's queue-watched session gives control back, on a stall the approach tracker does.
- L396 `bool LastUseDidNothing(uint32_t handle)`: A use the engine accepted and never acted on, on this target, the press before: a container that was bashed open takes AddUseObjectAction and does nothing with it.
- L405 `bool DispatchVerb(acc::picker::ActionSnapshot& snap, uint32_t dispatchHandle, const char* name, void* target, bool forceRadial)`: Dispatch the picked verb.
- L448 `acc::strings::Id PreRollFor(acc::filter::CycleCategory c)`
- L468 `bool ShouldSwitchFromInGameMenu()`: The in-game menu (Escape menu and its tabs, which keep the InGameMenu strip in the foreground) is the only blocker the action-menu openers switch out of, as the game's own menu hotkeys do; message boxes, dialogs and s...
- L474 `void OnInteract(bool forceRadial)`
- L496 `void DispatchInteract(void* target, uint32_t handle, bool forceRadial)`
