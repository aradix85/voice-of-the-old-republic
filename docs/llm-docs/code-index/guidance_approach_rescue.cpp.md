# guidance_approach_rescue.cpp (1163 lines)

Source: `patches/Accessibility/guidance_approach_rescue.cpp`

Rescuing a stalled approach: the coordinate retry, the sidestep round creatures in the way, the re-issued use, and the "way blocked" message.

## Declarations (in source order)

- L86 `void KeepForResume(bool round)`: Keeps the target of the approach in flight to walk to again.
- L113 `void StopForRescueWalk()`: Clears the failed plan and hands input back: WalkTo manages its own AI level and needs manual input left enabled.
- L124 `bool UseStillQueued()`: A use still in the queue once the PC has stood still for the stall window.
- L134 `Vector RescueDestination(const Vector& tgt)`: Where a rescue walk should go.
- L155 `int NearbyCreatures(const Vector& pc, float radius, Vector* outPos, void** outObj, int maxCount, bool placeablesToo = false)`: Living creatures (party included, the leader not) within `radius` of `pc`, and with `placeablesToo` the placeables as well: what a step should keep clear of.
- L190 `bool ChooseSidestep(const Vector& pc, const Vector& tgt, Vector& out, float& outYaw, float& outNearest)`: Pick a sidestep point kSidestepDist from `pc`: as far from nearby creatures as possible, leaning toward the target, but never straight at it (that line is the one that just failed), never back along an already-tried d...
- L230 `bool CreatureInTheWay(char* name, size_t nameSize)`: Nearest living creature within kInTheWayRadius of the PC, for the final blocked line.
- L255 `bool CompanionInTheWay(const Vector& tgt, char* name, size_t nameSize)`: A party member standing at the target, closer to it than the player and within a few metres: the walk cannot get past them to the use point (Trask on the Endar Spire bridge door).
- L284 `bool IsClosedDoorOtherThan(void* door, void* target)`
- L289 `void* ClosedDoorBy(const Vector& tgt, void* target)`
- L300 `void* ClosedDoorBetween(const Vector& from, const Vector& tgt, void* target)`
- L319 `bool SpeakClosedDoor(void* door, const char* lead)`: Says "A closed Tomb Door stands by it." after `lead` (the refusal the door explains, or null when that has been spoken).
- L338 `bool SpeakClosedDoorOnTheWay()`: The mod's own path ended at a hop that would not start: a closed door between the player and that hop's point, or the one after it, is what stopped it.
- L361 `bool RuleUnreachableTarget(const char* text)`: Feedback-router rule: the engine's own refusal of an attack or a use it cannot path to ("Unable to reach target!", Bash on a sarcophagus behind its door).
- L395 `bool ReplanLoopSeen()`: True once per window in which the queue was re-planned all along and the PC did not move.
- L420 `void TickUnreachableAttack()`
- L453 `void RegisterMsgRule()`
- L457 `bool SpeakClosedDoorBetween(const Vector& from, const Vector& tgt)`
- L470 `bool TryCoordinateWalkRetry(const Vector& tgt)`: The walk never physically started (see the header note): re-issue it as a plain coordinate walk to the target position rather than hand the player a "way blocked" they would reasonably read as "there is no route at all".
- L500 `bool TrySidestep(const Vector& tgt)`: Rooted even after the coordinate retry: step aside and walk again (see kSidestepMax).
- L554 `void ReleaseHandStep()`
- L562 `bool HandStepActive()`
- L566 `void TickHandStep()`
- L576 `bool TryHandStep(const Vector& tgt)`
- L654 `void ResumeAfterSidestep()`: The sidestep landed (or got partway): walk to the target again.
- L681 `bool TryReissueUse(float gap)`: The coordinate-walk retry only walks: it clears the failed plan to free the pathfinder, so the use it replaced is gone by the time the PC arrives.
- L735 `bool StartRouteHop()`: Walks to the current hop of the route.
- L746 `void EndRoute(const char* why)`: The verdicts after the route judge the whole walk: one that walked any hop is a walk that ran, also when its last hop never started.
- L755 `bool TryRouteWalk(const Vector& tgt, const char* why)`
- L799 `void LearnTurnback()`
- L841 `void HoldBeforeDeadlyZone(const Vector& tgt)`: A deadly zone lies on the straight way and the mod knows no way round it, so this walk must not run.
- L876 `void RouteRoundTurnbacks()`
- L892 `void ForgetTurnbackResume()`
- L896 `void TickTurnbackResume()`
- L927 `bool ResumeAfterNoticeOnTheWay()`
- L961 `bool SeesTargetFrom(const Vector& pos, const Vector& tgt)`
- L968 `bool RouteHopDone(const Vector& pos, float nearM)`
- L975 `bool NextRouteHop()`
- L996 `bool RetryRouteHop()`: A hop the engine will not walk is cut in two and the walk goes to its nearer half.
- L1021 `bool TryFloorNearestTarget(const Vector& tgt)`
- L1050 `bool UseNeverLanded()`
- L1057 `bool TryRegionWalk()`: Breaks a blocked approach and announces "way blocked" when the arm asked for it, naming a companion at the target or a creature beside the PC when one is the reason.
- L1078 `void OnBlocked(DWORD stalledMs)`
- L1135 `void SpeakWayBlocked(const char* name, const Vector& targetPos)`
