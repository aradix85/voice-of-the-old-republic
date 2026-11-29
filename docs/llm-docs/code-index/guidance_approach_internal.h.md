# guidance_approach_internal.h (205 lines)

Source: `patches/Accessibility/guidance_approach_internal.h`

Internal to the guidance_approach module (guidance_approach*.cpp); no other file includes it. The public interface is guidance_approach.h.

## Declarations (in source order)

- L20 `struct ApproachState`
- L102 `void EndApproach(ApproachOutcome outcome)`: guidance_approach.cpp
- L106 `bool ResolveTargetPos(Vector& out)`: The live target position when the object is readable, else the stamped fallback; false when neither is available.
- L108 `void MarkWalkStart()`
- L111 `void RestartStallWindow()`: Gives a fresh walk or use a full stall window before the next verdict.
- L115 `void ReleaseApproach()`: Ends the engine side of an approach: cancels the walk, hands input back when the arm took it, and clears the dialog-pending state of a talk.
- L118 `bool TickPartyHold(const Vector& pos, DWORD now)`: guidance_approach_gather.cpp.
- L121 `bool TryCoordinateWalkRetry(const Vector& tgt)`: guidance_approach_rescue.cpp
- L122 `bool TrySidestep(const Vector& tgt)`
- L123 `void ResumeAfterSidestep()`
- L129 `bool TryHandStep(const Vector& tgt)`: Rooted where the engine starts no walk at all (inside the footprint of a container, between people): holds the player's own movement key for a moment, toward the freest of forward, back, left and right, as a player wo...
- L131 `void TickHandStep()`: Every tick, armed or not: lets that key go when its time is up.
- L132 `bool TryReissueUse(float gap)`
- L138 `bool TryFloorNearestTarget(const Vector& tgt)`: The PC has settled and the use it was sent to do is still queued: the engine cannot get to the use point from this side (a terminal on a desk that only the far side comes close to).
- L141 `bool UseNeverLanded()`: True when that walk and its re-fired use still left the use queued: the use point cannot be reached, and saying so beats a silent disarm.
- L148 `bool TryRouteWalk(const Vector& tgt, const char* why)`: The mod walks its own path over the nav graph, hop by hop of a few metres; the arrival acts as after the coordinate retry.
- L156 `void TickUnreachableAttack()`: With no approach in flight: the engine keeps re-planning the leader's attack on the target and the PC stands still, so it cannot path there (its path file may not reach the spot: boarders in the Ebon Hawk's port dormi...
- L162 `void LearnTurnback()`: Turn-back zones (turnback_zones.h).
- L165 `void RouteRoundTurnbacks()`: The fresh approach would walk straight into a known zone: walks the mod's own path round it instead.
- L167 `void ForgetTurnbackResume()`: Drops the target kept by LearnTurnback.
- L170 `void TickTurnbackResume()`: With no approach in flight: once the message has closed and the party has been put back, repeats the Enter that was turned back.
- L177 `bool ResumeAfterNoticeOnTheWay()`: A bark surfaced while the walk was not yet at its target: a notice on the way (KOTOR 2's "This is the Garage."), which ends the walk in the engine.
- L180 `bool SeesTargetFrom(const Vector& pos, const Vector& tgt)`: No wall of the area between `pos` and the side of the target that faces it (stand_spot.h: SeesTarget).
- L183 `bool RouteHopDone(const Vector& pos, float nearM)`: The walk is done with the hop it is on, standing at `pos` within `nearM` of its point (route_hops.h: HopDone, against the area's walls).
- L186 `bool NextRouteHop()`: The hop was reached: starts the next one.
- L189 `bool RetryRouteHop()`: A hop stalled short of its point: starts it again, twice at most.
- L195 `bool TryRegionWalk()`: The last rung before "way blocked": the engine does not walk it, but the region graph may know a way.
- L196 `void OnBlocked(DWORD stalledMs)`
- L199 `void TellWhoStayedBehind()`: A walk arrived: names the companions that are far behind (guidance_approach_gather.cpp).
- L202 `bool SpeakClosedDoorBetween(const Vector& from, const Vector& tgt)`: The approach ended at the target without its act: says "A closed Door stands by it." when a closed door is on the line from `from` to the target.

Also 4 constants or variables at namespace scope.
