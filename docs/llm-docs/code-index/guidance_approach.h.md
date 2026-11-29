# guidance_approach.h (154 lines)

Source: `patches/Accessibility/guidance_approach.h`

Unified approach tracker — the single "I dispatched a walk-to-act, watch whether it arrives, settles, or stalls" state machine.

Replaces three previously-independent observers that all keyed on the same signal (player movement after a dispatch): - guidance_autowalk's in-flight tracker + walk-blocked one-shot (Shift+-), - the interact dispatch's dialog/use watchdog (Enter), - cycle_input's autowalk block-watch (Shift+- announce wrapper).

One arm, one tick, one set of thresholds. Whoever dispatches a walk (Shift+- autowalk, Enter loot/talk/door/...) arms it with the target identity + the lifecycle flags; TickApproach() drives it: - SUCCESS  → a conversation opens (talk), an interaction panel opens (loot), or the PC settles within reach of the target. Disarm quietly. - BLOCKED  → the PC stalls (no movement for the stall window) while still far from the target (wedged against geometry / no walkable point in range). Cancel the bouncing walk, restore input if the caller disabled it, clear dialog-pending state (talk only), and — if the arm asked for it — announce "way blocked" with the target's live distance + direction. - COMBAT   → the party is fighting and the target is someone to talk to or something to use. Released as for BLOCKED and said as "Movement cancelled, combat": a talk or use left pending in a fight zeroes every hit of the party.

Liveness is MOVEMENT, never the action-queue depth: the engine drains its queue to 0 transiently between walkmesh waypoints and UseObject's composite queue never drains, so a depth read mistakes live walks for finished ones.

That same movement signal also sets how much distance "settled within reach" forgives. A walk that ran and wedged gets six metres of slack; a walk that never took a step gets only use range, because at a standstill a small gap can only mean "we were already at it". Six metres there swallowed nine consecutive failed console interactions whole (patch-20260816-095834.log) — each one was inside the radius, so it disarmed silently and the retry below never ran.

That same movement signal separates the two verdicts a stall can carry. A walk that started and then wedged has moved at least once; a walk that never started has not moved at all, and for that case "way blocked" is a lie — the player hears "there is no route" when the route is fine and only the dispatch failed. AddUseObjectAction produces both shapes and reports success for each: it discards the action a frame later when it cannot resolve a use-node (queue 0→1→0 in ~50ms), or it drives a re-plan loop that churns the queue for the whole stall window (4↔6, PC rooted). So on a stall with no movement since the arm, the tracker clears the failed plan and retries once as a plain coordinate walk — the engine's coordinate A* routes over distances the use action refuses — and only announces "way blocked" if that stalls too.

Input restore on SUCCESS stays with engine_player's queue-watched session (TickPlayerInputRestore) — it knows the queue state. This tracker only force-restores on the BLOCKED path, where it is actively intervening, so the two never fight.

## Declarations (in source order)

- L65 `enum class ApproachOwner`: Who armed the approach.
- L67 `struct ApproachArm`
- L94 `void ArmApproach(const ApproachArm& arm)`: Arm / replace the single in-flight approach observation.
- L97 `void TickApproach()`: Per-tick driver.
- L102 `bool IsApproachInFlight()`: True while a Cycle-owned approach is in flight — the Shift+- second-press toggle-cancel queries this.
- L108 `bool IsAnyModApproachInFlight()`: True while ANY mod-armed approach is in flight, regardless of owner.
- L112 `bool HandStepActive()`: True while the approach itself holds a movement key down (its step by hand out of a spot no walk starts from): that key is not the player's.
- L120 `bool CancelByMovement()`: Movement-key cancel: reclaim manual control from an in-flight mod-armed walk.
- L124 `void CancelApproach()`: Clear tracker state without announcing — for the explicit Shift+- / panic cancel paths, where the caller already runs CancelMovement + input restore.
- L131 `void* ApproachTarget()`: The object an in-flight approach is walking to, or nullptr when nothing is armed.
- L139 `enum class ApproachOutcome`: How the most recent approach ended.
- L140 `ApproachOutcome LastApproachOutcome(uint32_t* serial)`
- L146 `void SpeakWayBlocked(const char* name, const Vector& targetPos)`: Announce "way blocked" for a target with the given name + LIVE distance and compass direction (player→target), falling back to the plain phrase when the player position is unreadable.
- L151 `void RegisterMsgRule()`: Registers the feedback-router rule that follows the engine's "Unable to reach target!" with the closed door that stands by the target, when one does.
