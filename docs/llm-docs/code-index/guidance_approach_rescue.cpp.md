# guidance_approach_rescue.cpp (1114 lines)

Source: `patches/Accessibility/guidance_approach_rescue.cpp`

Rescuing a stalled approach: the coordinate retry, the sidestep round creatures in the way, the re-issued use, and the "way blocked" message.

## Declarations (in source order)

- L78 `void KeepForResume(bool round)`: Keeps the target of the approach in flight to walk to again.
- L105 `void StopForRescueWalk()`: Clears the failed plan and hands input back: WalkTo manages its own AI level and needs manual input left enabled.
- L116 `bool UseStillQueued()`: A use still in the queue once the PC has stood still for the stall window.
- L124 `Vector RescueDestination(const Vector& tgt)`: Where a rescue walk should go.
- L145 `int NearbyCreatures(const Vector& pc, float radius, Vector* outPos, void** outObj, int maxCount, bool placeablesToo = false)`: Living creatures (party included, the leader not) within `radius` of `pc`, and with `placeablesToo` the placeables as well: what a step should keep clear of.
- L175 `bool StraightStepFree(const Vector& pc, const Vector& c)`: True when the PC can step from `pc` to `c` in a straight line: `c` lies over walkable floor and no wall stands between.
- L193 `bool ChooseSidestep(const Vector& pc, const Vector& tgt, Vector& out, float& outYaw, float& outNearest)`: Pick a sidestep point kSidestepDist from `pc`: as far from nearby creatures as possible, leaning toward the target, but never straight at it (that line is the one that just failed), never back along an already-tried d...
- L233 `bool CreatureInTheWay(char* name, size_t nameSize)`: Nearest living creature within kInTheWayRadius of the PC, for the final blocked line.
- L258 `bool CompanionInTheWay(const Vector& tgt, char* name, size_t nameSize)`: A party member standing at the target, closer to it than the player and within a few metres: the walk cannot get past them to the use point (Trask on the Endar Spire bridge door).
- L287 `bool IsClosedDoorOtherThan(void* door, void* target)`
- L292 `void* ClosedDoorBy(const Vector& tgt, void* target)`
- L303 `void* ClosedDoorBetween(const Vector& from, const Vector& tgt, void* target)`
- L322 `bool SpeakClosedDoor(void* door, const char* lead)`: Says "A closed Tomb Door stands by it." after `lead` (the refusal the door explains, or null when that has been spoken).
- L339 `bool RuleUnreachableTarget(const char* text)`: Feedback-router rule: the engine's own refusal of an attack or a use it cannot path to ("Unable to reach target!", Bash on a sarcophagus behind its door).
- L373 `bool ReplanLoopSeen()`: True once per window in which the queue was re-planned all along and the PC did not move.
- L398 `void TickUnreachableAttack()`
- L431 `void RegisterMsgRule()`
- L435 `bool SpeakClosedDoorBetween(const Vector& from, const Vector& tgt)`
- L448 `bool TryCoordinateWalkRetry(const Vector& tgt)`: The walk never physically started (see the header note): re-issue it as a plain coordinate walk to the target position rather than hand the player a "way blocked" they would reasonably read as "there is no route at all".
- L478 `bool TrySidestep(const Vector& tgt)`: Rooted even after the coordinate retry: step aside and walk again (see kSidestepMax).
- L532 `void ReleaseHandStep()`
- L540 `bool HandStepActive()`
- L544 `void TickHandStep()`
- L554 `bool TryHandStep(const Vector& tgt)`
- L632 `void ResumeAfterSidestep()`: The sidestep landed (or got partway): walk to the target again.
- L658 `bool TryReissueUse(float gap)`: The coordinate-walk retry only walks: it clears the failed plan to free the pathfinder, so the use it replaced is gone by the time the PC arrives.
- L712 `bool StartRouteHop()`: Walks to the current hop of the route.
- L723 `void EndRoute(const char* why)`: The verdicts after the route judge the whole walk: one that walked any hop is a walk that ran, also when its last hop never started.
- L732 `bool TryRouteWalk(const Vector& tgt, const char* why)`
- L776 `void LearnTurnback()`
- L819 `void HoldBeforeDeadlyZone(const Vector& tgt)`: A deadly zone lies on the straight way and the mod knows no way round it, so this walk must not run.
- L854 `void RouteRoundTurnbacks()`
- L870 `void ForgetTurnbackResume()`
- L874 `void TickTurnbackResume()`
- L905 `bool ResumeAfterNoticeOnTheWay()`
- L939 `bool NextRouteHop()`
- L955 `bool RetryRouteHop()`: A hop the engine will not walk is cut in two and the walk goes to its nearer half.
- L972 `bool TryFloorNearestTarget(const Vector& tgt)`
- L1001 `bool UseNeverLanded()`
- L1008 `bool TryRegionWalk()`: Breaks a blocked approach and announces "way blocked" when the arm asked for it, naming a companion at the target or a creature beside the PC when one is the reason.
- L1029 `void OnBlocked(DWORD stalledMs)`
- L1086 `void SpeakWayBlocked(const char* name, const Vector& targetPos)`
