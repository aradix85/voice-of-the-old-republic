# guidance_approach.cpp (411 lines)

Source: `patches/Accessibility/guidance_approach.cpp`

The unified walk-to-act approach tracker: arming it, the per-tick verdict (a conversation, panel or bark proved the act; the walk arrived; it stalled), cancelling it, and the queries.

## Declarations (in source order)

- L45 `bool IsTalkOrUseTarget(void* obj)`: Someone to talk to or something to use.
- L57 `void EndApproach(ApproachOutcome outcome)`
- L65 `bool ResolveTargetPos(Vector& out)`
- L77 `void MarkWalkStart()`
- L83 `void RestartStallWindow()`
- L88 `void ReleaseApproach()`
- L98 `void ArmApproach(const ApproachArm& arm)`
- L150 `void TickApproach()`
- L374 `bool IsApproachInFlight()`
- L378 `void CancelApproach()`
- L382 `ApproachOutcome LastApproachOutcome(uint32_t* serial)`
- L387 `void* ApproachTarget()`
- L391 `bool IsAnyModApproachInFlight()`
- L395 `bool CancelByMovement()`
