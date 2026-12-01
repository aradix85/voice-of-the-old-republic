# combat_queue_watch.cpp (168 lines)

Source: `patches/Accessibility/combat_queue_watch.cpp`

The live queue announce: attributing an engine-added action to the user's press, and saying when a press queued nothing.

## Declarations (in source order)

- L38 `bool HostileNearby()`
- L53 `void ArmUserQueueAdd()`
- L55 `void ArmNoOpWatch()`
- L57 `void CancelNoOpWatch()`
- L59 `void TickNoOpWatch()`
- L70 `void OnEngineActionAdded(void* combatRound, void* action)`
- L117 `void TickIdleNotice()`
- L152 `void ReportPrePressDepth()`
- L156 `int GetPrePressDepth()`
