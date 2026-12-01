// Rescuing a stalled approach: the coordinate retry, the sidestep round
// creatures in the way, the re-issued use, and the "way blocked" message.

#include "guidance_approach_internal.h"

#include "combat_queue.h"       // LeaderAttackOrderTarget
#include "deadly_triggers.h"
#include "dialog_speech.h"      // ConversationHasSpeaker
#include "engine_area.h"
#include "engine_compass.h"
#include "engine_keymap.h"      // the movement keys of the hand step
#include "engine_panels.h"
#include "engine_player.h"
#include "engine_reads.h"
#include "engine_subscreen.h"   // WorldIsPaused
#include "examine_view.h"
#include "exit_memory.h"       // RescueWalk: the region walk under a refused walk
#include "guidance_autowalk.h"
#include "guidance_pathfind.h"  // ComputePath: the route walk
#include "hotkeys.h"            // IsForegroundGame
#include "interact_dispatch.h"
#include "key_inject.h"
#include "log.h"
#include "msg_router.h"         // the "Unable to reach target!" rule
#include "narrated_target.h"
#include "route_hops.h"
#include "spatial_wall_surfaces.h"  // FloorSpotNear
#include "speech.h"
#include "spectator_scene.h"
#include "stand_spot.h"
#include "strings.h"
#include "turnback_zones.h"
#include "walk_graph.h"         // FloorQueryOver: the area's walls as a floor question

namespace acc::guidance {

namespace {

// A retried walk that settles within 4 m is at the object: re-fire the use
// it displaced. Generous because the walk targets the object's centre while
// the walkmesh can stop the PC a metre or two short.
constexpr float kReissueUseMSq = 16.0f;

// Sidestep rescue. When even the coordinate retry leaves the PC rooted, the
// usual cause is creatures packed around it (the beaten duelists round Ajuur
// in the Taris cantina): the engine's planner will not start a path that
// begins inside their collision, and a short step aside frees it. A step that
// moved the PC while the walk to the target still does not start rules the
// crowd out: what the engine refuses is the way or its end, and the mod's own
// path is next. In KOTOR 2's Czerka offices Jana Lorso stands inside a desk,
// a placeable the floor plan does not hold, and the engine starts no walk to
// a point in it: three steps and a step by hand, each of which moved the PC,
// took fourteen seconds before the route walk went (2026-11-29).
constexpr float kSidestepDist   = 2.0f;  // metres per sidestep
constexpr float kObstacleRadius = 3.5f;  // creatures this close shape the step
constexpr float kInTheWayRadius = 2.5f;  // named in the final blocked line
constexpr int   kMaxObstacles   = 24;
constexpr float kRootedMaxM     = 1.5f;  // moved less than this = still rooted
constexpr float kFrontOfTargetM = 1.8f;  // rescue walks stop this far in front
                                         // of a creature or placeable
constexpr DWORD kRefireGuardMs  = 20000; // one talk re-fire per target per 20 s

// Route walk: a hop this long the engine starts where it refuses the whole
// walk, and this often in a row a hop that stalls is halved or passed over.
constexpr float kRouteHopM       = 5.0f;
constexpr int   kRouteHopRetries = 2;

// Turn-back zones (turnback_zones.h). A walk still this far from its target
// has not reached it, and a trigger area this near the PC is the one that
// spoke. The Enter that was turned back is repeated once the message has
// been closed for a moment (the script puts the party back first) and is
// dropped when that takes too long.
constexpr float kTurnbackFarM   = 10.0f;
constexpr float kTurnbackNearM  = 3.0f;
constexpr DWORD kResumeSettleMs = 600;
constexpr DWORD kResumeGiveUpMs = 60000;
constexpr DWORD kNoticeLoopMs   = 10000;
uint32_t g_resumeHandle  = 0;
DWORD    g_resumeSince   = 0;
DWORD    g_resumeClearAt = 0;
// The repeated walk goes round a zone learned just now, and says so. False
// for a walk that a notice merely stopped (ResumeAfterNoticeOnTheWay).
bool     g_resumeRound   = false;

// Keeps the target of the approach in flight to walk to again.
void KeepForResume(bool round) {
    g_resumeHandle  = acc::engine::GetObjectHandle(g_st.targetObj);
    g_resumeSince   = GetTickCount();
    g_resumeClearAt = 0;
    g_resumeRound   = round;
}

// The walk to the floor nearest a target whose use stays queued.
constexpr float kFloorSearchM   = 3.0f;  // floor further from the target than
                                         // this brings no use point in reach
constexpr float kAlreadyThereM  = 1.0f;  // the PC stands at that spot already

// The last talk re-fired after a rescue walk, so a target that still cannot
// be reached does not loop dialog -> retry -> re-fire.
uint32_t g_refireHandle = 0;
DWORD    g_refireAt     = 0;

// The last target handed to the region walk: one such walk per target per
// minute, so a target that walk cannot bring within reach either is not
// walked to in rounds.
constexpr DWORD kRegionWalkGuardMs = 60000;
void* g_regionWalkFor = nullptr;
DWORD g_regionWalkAt  = 0;

// Clears the failed plan and hands input back: WalkTo manages its own AI
// level and needs manual input left enabled. The flag drops so a later
// OnBlocked can't restore twice.
void StopForRescueWalk() {
    acc::guidance::CancelMovement();
    if (g_st.inputDisabled) {
        acc::engine::SetPlayerInputEnabled(true);
        g_st.inputDisabled = false;
    }
}

// A use still in the queue once the PC has stood still for the stall window.
// Done, it would have left the queue, or opened the panel or conversation
// that ends the approach before any rescue runs.
bool UseStillQueued() {
    return g_st.useHandle != 0 && acc::engine::GetPlayerActionQueueDepth() > 0;
}

// Where a rescue walk should go. A creature or placeable often stands where
// the walkmesh cannot reach (a shopkeeper behind a counter), so aim for a
// point in front of it on the player's side; from there the engine's talk or
// use resolves. Where nobody can stand there, the place to stand is looked
// for round the target (stand_spot.h): a wall can lie on the player's side.
// Waypoints and coordinates keep their exact position.
Vector RescueDestination(const Vector& tgt) {
    if (!g_st.targetObj) return tgt;
    const int kind = acc::engine::GetObjectKind(g_st.targetObj);
    if (kind != static_cast<int>(acc::engine::GameObjectKind::Creature) &&
        kind != static_cast<int>(acc::engine::GameObjectKind::Placeable)) {
        return tgt;
    }
    Vector pc;
    if (!acc::engine::GetPlayerPosition(pc)) return tgt;
    // Without a wall cache nothing is floor: the spot in front is kept.
    WallSet set{nullptr, 0};
    acc::spatial::wall_surfaces::GetCachedWalls(set.walls, set.count);
    const FloorQuery floor = FloorQueryOver(set);
    if (DistXY(pc, tgt) < kFrontOfTargetM + 0.7f && SeesTarget(floor, pc, tgt)) return tgt;
    return StandSpotBefore(floor, tgt, pc, kFrontOfTargetM);
}

// Living creatures (party included, the leader not) within `radius` of `pc`,
// and with `placeablesToo` the placeables as well: what a step should keep
// clear of. Fills positions and, when `outObj` is given, the objects. Returns
// the count.
int NearbyCreatures(const Vector& pc, float radius, Vector* outPos,
                    void** outObj, int maxCount, bool placeablesToo = false) {
    void* area = acc::engine::GetCurrentArea();
    if (!area) return 0;
    void* leader = acc::engine::GetPlayerServerCreature();
    int n = 0;
    acc::engine::AreaObjectIterator it(area);
    while (void* obj = it.Next()) {
        if (n >= maxCount) break;
        if (obj == leader) continue;
        const int kind = acc::engine::GetObjectKind(obj);
        if (kind == static_cast<int>(acc::engine::GameObjectKind::Creature)) {
            if (acc::examine_view::IsCreatureDead(obj)) continue;
        } else if (!placeablesToo ||
                   kind != static_cast<int>(acc::engine::GameObjectKind::Placeable)) {
            continue;
        }
        Vector p;
        if (!acc::engine::GetObjectPosition(obj, p)) continue;
        if (DistXY(p, pc) > radius) continue;
        outPos[n] = p;
        if (outObj) outObj[n] = obj;
        ++n;
    }
    return n;
}

// True when the PC can step from `pc` to `c` in a straight line: `c` lies over
// walkable floor and no wall stands between. Also true when the floor cache
// cannot judge (not built, or the PC itself reads as off the floor).
bool StraightStepFree(const Vector& pc, const Vector& c) {
    namespace ws = acc::spatial::wall_surfaces;
    if (!ws::OverWalkableFloor(pc)) return true;
    if (!ws::OverWalkableFloor(c)) return false;
    const acc::engine::WallEdge* walls = nullptr;
    int wallCount = 0;
    if (!ws::GetCachedWalls(walls, wallCount)) return true;
    Vector hit{};
    return !acc::engine::SegmentCrossesWalkmesh(walls, wallCount, pc, c, hit,
                                                /*ignoreZ=*/true);
}

// Pick a sidestep point kSidestepDist from `pc`: as far from nearby creatures
// as possible, leaning toward the target, but never straight at it (that line
// is the one that just failed), never back along an already-tried direction
// and never off the floor or through a wall (WalkTo would move such a point
// to the floor nearest it, metres off in a direction nobody chose). Returns
// false when every direction is hemmed in.
bool ChooseSidestep(const Vector& pc, const Vector& tgt, Vector& out,
                    float& outYaw, float& outNearest) {
    Vector obs[kMaxObstacles];
    const int n = NearbyCreatures(pc, kObstacleRadius, obs, nullptr,
                                  kMaxObstacles);
    const float toTgt = std::atan2(tgt.y - pc.y, tgt.x - pc.x);
    float best = -1.0e9f;
    bool  found = false;
    for (int k = 0; k < 16; ++k) {
        const float a   = k * (2.0f * kPi / 16.0f);
        const float fwd = std::cos(a - toTgt);      // 1 toward target
        if (fwd > 0.9f) continue;                   // the failed line itself
        bool tried = false;
        for (int t = 0; t < g_st.sidestepTries; ++t) {
            if (std::cos(a - g_st.triedYaw[t]) > 0.85f) { tried = true; break; }
        }
        if (tried) continue;
        Vector c{pc.x + std::cos(a) * kSidestepDist,
                 pc.y + std::sin(a) * kSidestepDist, pc.z};
        if (!StraightStepFree(pc, c)) continue;
        float nearest = 99.0f;
        for (int i = 0; i < n; ++i) {
            const float d = DistXY(obs[i], c);
            if (d < nearest) nearest = d;
        }
        if (nearest < 1.2f) continue;               // steps into someone
        const float score = (nearest < 3.0f ? nearest : 3.0f) + 0.75f * fwd;
        if (score > best) {
            best       = score;
            out        = c;
            outYaw     = a;
            outNearest = nearest;
            found      = true;
        }
    }
    return found;
}

// Nearest living creature within kInTheWayRadius of the PC, for the final
// blocked line. Fills `name` (trailing blanks trimmed).
bool CreatureInTheWay(char* name, size_t nameSize) {
    Vector pc;
    if (!acc::engine::GetPlayerPosition(pc)) return false;
    Vector pos[kMaxObstacles];
    void*  obj[kMaxObstacles] = {};
    const int n = NearbyCreatures(pc, kInTheWayRadius, pos, obj, kMaxObstacles);
    int   bestI = -1;
    float bestD = 99.0f;
    for (int i = 0; i < n; ++i) {
        const float d = DistXY(pos[i], pc);
        if (d < bestD) { bestD = d; bestI = i; }
    }
    if (bestI < 0) return false;
    name[0] = '\0';
    if (!acc::engine::GetObjectName(obj[bestI], name, nameSize) || !name[0]) {
        return false;
    }
    size_t len = std::strlen(name);
    while (len > 0 && name[len - 1] == ' ') name[--len] = '\0';
    return len > 0;
}

// A party member standing at the target, closer to it than the player and
// within a few metres: the walk cannot get past them to the use point (Trask
// on the Endar Spire bridge door). Fills `name`.
bool CompanionInTheWay(const Vector& tgt, char* name, size_t nameSize) {
    Vector pc;
    if (!acc::engine::GetPlayerPosition(pc)) return false;
    const float pcGap = DistXY(tgt, pc);
    void* leader = acc::engine::GetPlayerServerCreature();
    uint32_t handles[12] = {};
    const int count = acc::engine::GetPartyMembers(handles, 12);
    for (int i = 0; i < count; ++i) {
        void* obj = acc::engine::ResolveServerObjectHandle(handles[i]);
        if (!obj || obj == leader) continue;
        Vector p;
        if (!acc::engine::GetObjectPosition(obj, p)) continue;
        const float gap = DistXY(tgt, p);
        if (gap > 3.0f || gap >= pcGap) continue;
        name[0] = '\0';
        if (acc::engine::GetObjectName(obj, name, nameSize) && name[0]) {
            return true;
        }
    }
    return false;
}

// A closed door within kDoorByTargetM of the target, other than the target
// itself: the usual reason a target that reads as right there cannot be
// reached. A sarcophagus in the Korriban tombs stands behind its own Tomb
// Door, an urn in an alcove behind a locked one, and neither refusal named the
// door. Fills `name`.
constexpr float kDoorByTargetM = 4.0f;

bool IsClosedDoorOtherThan(void* door, void* target) {
    return door != target && !acc::engine::IsDoorOpen(door) &&
           !acc::engine::IsDoorCosmetic(door);
}

void* ClosedDoorBy(const Vector& tgt, void* target) {
    return acc::engine::NearestDoor(
        acc::engine::GetCurrentArea(), tgt, kDoorByTargetM,
        [target](void* d) { return IsClosedDoorOtherThan(d, target); });
}

// A closed door on the straight line from `from` to the target, within
// kDoorOffLineM of it: the player stands at the target and a door is in
// between (an urn in an alcove, 1.8 metres off behind a locked door).
constexpr float kDoorOffLineM = 1.5f;

void* ClosedDoorBetween(const Vector& from, const Vector& tgt, void* target) {
    const float dx = tgt.x - from.x;
    const float dy = tgt.y - from.y;
    const float lenSq = dx * dx + dy * dy;
    if (lenSq < 0.01f) return nullptr;
    void* found = nullptr;
    acc::engine::ForEachDoor(acc::engine::GetCurrentArea(),
                             [&](void* door, const Vector& q) {
        if (found || !IsClosedDoorOtherThan(door, target)) return;
        const float t = ((q.x - from.x) * dx + (q.y - from.y) * dy) / lenSq;
        if (t <= 0.0f || t >= 1.0f) return;
        const Vector onLine = {from.x + t * dx, from.y + t * dy, q.z};
        if (DistXY(q, onLine) <= kDoorOffLineM) found = door;
    });
    return found;
}

// Says "A closed Tomb Door stands by it." after `lead` (the refusal the door
// explains, or null when that has been spoken). False for no door or no name.
bool SpeakClosedDoor(void* door, const char* lead) {
    char name[64] = "";
    if (!door || !acc::engine::GetObjectName(door, name, sizeof(name)) || !name[0]) {
        return false;
    }
    char msg[128];
    std::snprintf(msg, sizeof(msg),
                  acc::strings::Get(acc::strings::Id::FmtClosedDoorByTarget), name);
    if (lead) acc::speech::Speak(lead, /*interrupt=*/false);
    acc::speech::Speak(msg, /*interrupt=*/false);
    acclog::Write("Approach", "closed door by the target -> [%s]", msg);
    return true;
}

// The mod's own path ended at a hop that would not start: a closed door
// between the player and that hop's point, or the one after it, is what
// stopped it. The game starts no walk through a closed door, and the path
// knows doors only as gaps in the walls. Says which door, and makes it the
// target, so the next Enter opens it or names its lock.
bool SpeakClosedDoorOnTheWay() {
    Vector pc;
    if (g_st.routeCount <= 0 || !acc::engine::GetPlayerPosition(pc)) return false;
    void* door = nullptr;
    for (int at = g_st.routeAt; !door && at < g_st.routeCount && at <= g_st.routeAt + 1; ++at) {
        door = ClosedDoorBetween(pc, g_st.route[at], g_st.targetObj);
    }
    char name[64] = "";
    if (!door || !acc::engine::GetObjectName(door, name, sizeof(name)) || !name[0]) {
        return false;
    }
    char msg[128];
    std::snprintf(msg, sizeof(msg),
                  acc::strings::Get(acc::strings::Id::FmtClosedDoorOnTheWay), name);
    acc::speech::Speak(msg, /*interrupt=*/false);
    acc::narrated_target::Stamp(door, acc::engine::GetObjectHandle(door));
    acclog::Write("Approach", "closed door on the path, the target now -> [%s]", msg);
    return true;
}

// Feedback-router rule: the engine's own refusal of an attack or a use it
// cannot path to ("Unable to reach target!", Bash on a sarcophagus behind its
// door). Claims the line only when there is a door to name after it.
bool RuleUnreachableTarget(const char* text) {
    if (!text || !std::strstr(text, "Unable to reach target")) return false;
    acc::narrated_target::Slot slot;
    if (!acc::narrated_target::TryGet(slot) || slot.isMapPin || !slot.obj) return false;
    Vector tgt = slot.pos;
    acc::engine::GetObjectPosition(slot.obj, tgt);
    return SpeakClosedDoor(ClosedDoorBy(tgt, slot.obj), text);
}

// An attack the engine cannot path to is put back in the action queue for as
// long as it stays ordered: the queue depth changes 8 to 9 times a second and
// the PC stands still (measured in KOTOR 2's 005EBO, three boarders in the
// port dormitory, where the area's path file has no point). A fight that goes
// on changes the depth less than once a second. The engine's "Unable to reach
// target!" is no signal: it came with some of those orders and not with others.
// The combat round is no source for the target either: it stays empty until
// the PC is in range.
constexpr DWORD kReplanWindowMs  = 2000;
constexpr int   kReplanChanges   = 10;     // in one window
constexpr float kReplanMovedM    = 0.5f;   // further than this is a walk that goes
constexpr DWORD kReplanGuardMs   = 15000;  // per target, between two route walks

struct ReplanWatch {
    DWORD  since     = 0;
    int    changes   = 0;
    int    lastDepth = 0;
    Vector at        = {0.0f, 0.0f, 0.0f};
};
ReplanWatch g_replan;
uint32_t    g_replanHandle = 0;
DWORD       g_replanAt     = 0;

// True once per window in which the queue was re-planned all along and the
// PC did not move.
bool ReplanLoopSeen() {
    Vector pc;
    if (acc::engine::WorldIsPaused() || !acc::engine::GetPlayerPosition(pc)) {
        g_replan = {};
        return false;
    }
    const DWORD now   = GetTickCount();
    const int   depth = acc::engine::GetPlayerActionQueueDepth();
    if (g_replan.since == 0) {
        g_replan = {now, 0, depth, pc};
        return false;
    }
    if (depth != g_replan.lastDepth) {
        ++g_replan.changes;
        g_replan.lastDepth = depth;
    }
    if (now - g_replan.since < kReplanWindowMs) return false;
    const bool seen = g_replan.changes >= kReplanChanges &&
                      DistXY(pc, g_replan.at) < kReplanMovedM;
    g_replan = {};
    return seen;
}

}  // namespace

void TickUnreachableAttack() {
    if (!ReplanLoopSeen()) return;
    // The target of the order itself, not the narrated one: the engine moves
    // its own focus to another enemy a moment after the order.
    const uint32_t handle = acc::combat::queue::LeaderAttackOrderTarget();
    void* target = acc::engine::ResolveServerObjectHandle(handle);
    if (!target || !acc::examine_view::IsHostileCreature(target)) return;
    const DWORD now = GetTickCount();
    if (handle == g_replanHandle && now - g_replanAt < kReplanGuardMs) return;
    g_replanHandle = handle;
    g_replanAt     = now;

    ApproachArm arm;
    arm.owner        = ApproachOwner::Interact;
    arm.targetObj    = target;
    arm.speakBlocked = false;   // "way blocked" is no news in a fight
    arm.attackAgain  = true;
    acc::engine::GetObjectName(target, arm.name, sizeof(arm.name));
    acclog::Write("Approach", "the engine re-plans the attack on [%s] (handle 0x%08x) "
        "and the PC stands still: walking the mod's own route", arm.name, handle);
    ArmApproach(arm);
    Vector tgt;
    if (!ResolveTargetPos(tgt) ||
        !TryRouteWalk(tgt, "the engine re-plans an attack it cannot path to")) {
        acclog::Write("Approach", "the engine cannot path to [%s] and the mod has no "
            "route to it either", g_st.name);
        EndApproach(ApproachOutcome::Other);
        return;
    }
    acc::speech::Speak(acc::strings::Get(acc::strings::Id::GuidanceTryingAnotherWay),
                       /*interrupt=*/false);
}

void RegisterMsgRule() {
    acc::msg::Router::Instance().AddRule("UnreachableTarget", RuleUnreachableTarget);
}

bool SpeakClosedDoorBetween(const Vector& from, const Vector& tgt) {
    return SpeakClosedDoor(ClosedDoorBetween(from, tgt, g_st.targetObj), nullptr);
}

// The walk never physically started (see the header note): re-issue it as a
// plain coordinate walk to the target position rather than hand the player a
// "way blocked" they would reasonably read as "there is no route at all".
// Returns true when a retry is in flight — caller must not announce.
//
// Gated on movement, not on the action queue. Both observed shapes of a
// never-started walk look healthy in the queue: the discarded use action leaves
// it flat (0→1→0 in ~50ms), and the unroutable one drives a re-plan loop that
// thrashes 4↔6 for the whole stall window. Neither moves the PC one step.
bool TryCoordinateWalkRetry(const Vector& tgt) {
    if (g_st.movedSinceArm || g_st.coordRetried) return false;

    StopForRescueWalk();
    g_st.coordRetried = true;
    const Vector dest = RescueDestination(tgt);
    MarkWalkStart();
    if (!acc::guidance::WalkTo(dest)) {
        acclog::Write("Approach", "walk never started; coordinate-walk retry "
            "failed to queue name=[%s] — falling through to blocked", g_st.name);
        return false;
    }

    RestartStallWindow();
    // The first rung of the rescue, and two seconds of silence are behind it
    // already: say that the walk is still being worked on. The rungs that
    // follow (sidesteps, the route walk) can take ten more, in which the
    // player took the door for stuck and pressed other keys.
    acc::speech::Speak(acc::strings::Get(acc::strings::Id::GuidanceTryingAnotherWay),
                       /*interrupt=*/false);
    acclog::Write("Approach", "walk never started (PC has not moved since arm) "
        "— retrying as coordinate walk to (%.2f,%.2f,%.2f)%s name=[%s]",
        dest.x, dest.y, dest.z,
        (dest.x != tgt.x || dest.y != tgt.y) ? " (in front of the target)" : "",
        g_st.name);
    return true;
}

// Rooted even after the coordinate retry: step aside and walk again (see
// kSidestepMax). Returns true when a sidestep is in flight.
bool TrySidestep(const Vector& tgt) {
    if (!g_st.coordRetried) return false;
    if (g_st.sidestepTries >= kSidestepMax || g_st.steppedFree) return false;
    Vector pc;
    if (!acc::engine::GetPlayerPosition(pc)) return false;
    if (g_st.haveWalkStart && DistXY(pc, g_st.walkStartPos) > kRootedMaxM) {
        return false;                   // the walk ran; not a crowd problem
    }
    // Only a crowd is worth stepping around. With nobody beside the PC the
    // block is the walkmesh or a closed door, and a sidestep only wastes time.
    {
        Vector beside[kMaxObstacles];
        if (NearbyCreatures(pc, kInTheWayRadius, beside, nullptr,
                            kMaxObstacles) == 0) {
            acclog::Write("Approach", "sidestep skipped: nobody within %.1fm "
                "name=[%s]", kInTheWayRadius, g_st.name);
            return false;
        }
    }
    Vector step{};
    float  yaw = 0.0f, nearest = 0.0f;
    if (!ChooseSidestep(pc, tgt, step, yaw, nearest)) {
        acclog::Write("Approach", "sidestep: every direction hemmed in "
            "name=[%s]", g_st.name);
        return false;
    }
    StopForRescueWalk();
    if (!acc::guidance::WalkTo(step)) {
        acclog::Write("Approach", "sidestep: WalkTo refused name=[%s]",
                      g_st.name);
        return false;
    }
    g_st.triedYaw[g_st.sidestepTries] = yaw;
    ++g_st.sidestepTries;
    g_st.stepping     = true;
    g_st.stepPos      = step;
    RestartStallWindow();
    acclog::Write("Approach", "sidestep %d/%d: rooted, stepping %.1fm to "
        "(%.2f,%.2f) (nearest creature there %.1fm) name=[%s]",
        g_st.sidestepTries, kSidestepMax, kSidestepDist, step.x, step.y,
        nearest, g_st.name);
    return true;
}

namespace {

// The step by hand (TryHandStep): the scancode held down and when to let go.
// Kept outside g_st, which a new arm wipes while the key may still be down.
constexpr DWORD kHandStepMs     = 450;   // about 2.4 m at a run
constexpr float kHandStepNearM  = 1.2f;  // must be free
constexpr float kHandStepFarM   = 2.4f;  // better when free as well
int   g_handKey   = 0;
DWORD g_handUntil = 0;

void ReleaseHandStep() {
    if (g_handKey == 0) return;
    acc::key_inject::Send(g_handKey, /*down=*/false);
    g_handKey = 0;
}

}  // namespace

bool HandStepActive() {
    return g_handKey != 0;
}

void TickHandStep() {
    if (g_handKey == 0) return;
    // Until the time is up, and no longer than the approach or the focus last.
    if (g_st.active && acc::hotkeys::IsForegroundGame() &&
        static_cast<LONG>(GetTickCount() - g_handUntil) < 0) {
        return;
    }
    ReleaseHandStep();
}

bool TryHandStep(const Vector& tgt) {
    if (g_st.handStepped || g_st.steppedFree || g_handKey != 0) return false;
    if (!acc::hotkeys::IsForegroundGame()) return false;
    Vector pc;
    float  camYaw = 0.0f;
    if (!acc::engine::GetPlayerPosition(pc) ||
        !acc::engine::GetCameraYawRadians(camYaw)) {
        return false;
    }
    if (g_st.haveWalkStart && DistXY(pc, g_st.walkStartPos) > kRootedMaxM) {
        return false;                   // the walk ran; the PC is not rooted
    }
    Vector obs[kMaxObstacles];
    const int n = NearbyCreatures(pc, kObstacleRadius + kHandStepFarM, obs, nullptr,
                                  kMaxObstacles, /*placeablesToo=*/true);
    // The walk keys move along the camera: forward, back, and the strafe
    // pair to its left and right.
    using Axis = acc::engine_keymap::MoveAxis;
    static const struct { Axis axis; float turn; const char* word; } kDirs[] = {
        {Axis::Forward,   0.0f,        "forward"},
        {Axis::Backward,  kPi,         "back"},
        {Axis::TurnLeft,  kPi * 0.5f,  "left"},
        {Axis::TurnRight, -kPi * 0.5f, "right"},
    };
    const float toTgt = std::atan2(tgt.y - pc.y, tgt.x - pc.x);
    float       best     = -1.0e9f;
    int         bestKey  = 0;
    const char* bestWord = "";
    Vector      bestSpot = pc;
    for (const auto& d : kDirs) {
        const int vk  = acc::engine_keymap::MoveAxisPrimaryVk(d.axis);
        const int key = vk ? static_cast<int>(MapVirtualKeyA(static_cast<UINT>(vk),
                                                             MAPVK_VK_TO_VSC)) : 0;
        if (key == 0) continue;
        const float a = camYaw + d.turn;
        const Vector nearSpot{pc.x + std::cos(a) * kHandStepNearM,
                              pc.y + std::sin(a) * kHandStepNearM, pc.z};
        const Vector farSpot{pc.x + std::cos(a) * kHandStepFarM,
                             pc.y + std::sin(a) * kHandStepFarM, pc.z};
        if (!StraightStepFree(pc, nearSpot)) continue;
        const bool farFree = StraightStepFree(pc, farSpot);
        float clear = 3.0f;
        for (int i = 0; i < n; ++i) {
            clear = (std::min)(clear, (std::min)(DistXY(obs[i], nearSpot),
                                                 DistXY(obs[i], farSpot)));
        }
        const float score = clear + (farFree ? 1.0f : 0.0f) + 0.5f * std::cos(a - toTgt);
        if (score > best) {
            best     = score;
            bestKey  = key;
            bestWord = d.word;
            bestSpot = farFree ? farSpot : nearSpot;
        }
    }
    if (bestKey == 0) {
        acclog::Write("Approach", "hand step: no free floor forward, back, left "
            "or right of the camera name=[%s]", g_st.name);
        return false;
    }
    StopForRescueWalk();
    acc::key_inject::Send(bestKey, /*down=*/true);
    g_handKey   = bestKey;
    g_handUntil = GetTickCount() + kHandStepMs;
    g_st.handStepped = true;
    g_st.stepping    = true;
    g_st.stepPos     = bestSpot;
    MarkWalkStart();
    g_st.movedSinceArm = false;
    RestartStallWindow();
    acclog::Write("Approach", "hand step: rooted and no walk starts; holding the "
        "%s key (scancode 0x%02x) for %lums toward (%.2f,%.2f), %d obstacle(s) "
        "near name=[%s]", bestWord, bestKey, static_cast<unsigned long>(kHandStepMs),
        bestSpot.x, bestSpot.y, n, g_st.name);
    return true;
}

// The sidestep landed (or got partway): walk to the target again. The re-walk
// counts as a fresh start, so a PC that stays rooted is caught again.
void ResumeAfterSidestep() {
    g_st.stepping    = false;
    g_st.steppedFree = true;
    Vector tgt;
    MarkWalkStart();
    if (!ResolveTargetPos(tgt) || !acc::guidance::WalkTo(RescueDestination(tgt))) {
        acclog::Write("Approach", "sidestep: re-walk could not be queued "
            "name=[%s] — disarm", g_st.name);
        EndApproach(ApproachOutcome::Other);
        return;
    }
    g_st.movedSinceArm = false;
    RestartStallWindow();
    acclog::Write("Approach", "sidestep done — walking to target again "
        "(%.2f,%.2f) name=[%s]", tgt.x, tgt.y, g_st.name);
}

// The coordinate-walk retry only walks: it clears the failed plan to free the
// pathfinder, so the use it replaced is gone by the time the PC arrives. Re-fire
// the use once on arrival so the rescue completes in one press.
//
// Scoped to the retry path. A settle that never needed a retry already ran its
// action — a door bashed at arm's length — and re-firing there would act twice.
//
// Returns true when a use is in flight; the caller must not disarm. Success 1/2
// (conversation / panel) takes it from here, and if nothing surfaces the next
// stall lands back on the quiet disarm with the latch already set.
bool TryReissueUse(float gap) {
    if (!g_st.coordRetried || g_st.useReissued) return false;
    if (gap * gap > kReissueUseMSq) return false;

    // A talk that needed the rescue walk: the conversation it asked for never
    // opened, so ask again from here through the same Enter pipeline. Guarded
    // per target so an unreachable speaker cannot loop. An attack the route
    // walk replaced is ordered again the same way.
    if (g_st.useHandle == 0 && (g_st.isDialog || g_st.attackAgain) && g_st.targetObj) {
        const uint32_t h   = acc::engine::GetObjectHandle(g_st.targetObj);
        const DWORD    now = GetTickCount();
        if (h == 0 || (h == g_refireHandle && now - g_refireAt < kRefireGuardMs)) {
            return false;
        }
        g_st.useReissued = true;
        g_refireHandle   = h;
        g_refireAt       = now;
        void* obj = g_st.targetObj;
        acclog::Write("Approach", "arrived after rescue walk (gap %.2fm) — "
            "%s again handle=0x%08x name=[%s]", gap,
            g_st.attackAgain ? "attacking" : "talking", h, g_st.name);
        EndApproach(ApproachOutcome::Other);
        acc::interact::DispatchInteract(obj, h, /*forceRadial=*/false);
        return true;
    }
    if (g_st.useHandle == 0) return false;

    g_st.useReissued = true;

    // Mirror interact_dispatch's 0x3f7 contract exactly: input off around the
    // use, tracker owns the force-restore if this ends up blocked. At this range
    // the engine resolves the use-node without a walk, so the freeze is
    // momentary and engine_player's queue-watched restore returns control when
    // the queue drains.
    bool disabled = acc::engine::SetPlayerInputEnabled(false);
    if (!acc::guidance::UseObject(g_st.useHandle)) {
        if (disabled) acc::engine::SetPlayerInputEnabled(true);
        acclog::Write("Approach", "arrived after retry but UseObject refused "
            "handle=0x%08x name=[%s] — falling through to quiet disarm",
            g_st.useHandle, g_st.name);
        return false;
    }
    g_st.inputDisabled = disabled;

    RestartStallWindow();
    acclog::Write("Approach", "arrived after coordinate-walk retry (gap %.2fm) — "
        "re-firing use handle=0x%08x name=[%s]", gap, g_st.useHandle, g_st.name);
    return true;
}

namespace {

// Walks to the current hop of the route. The hop counts as a fresh start, so
// one that never moves is caught again.
bool StartRouteHop() {
    MarkWalkStart();
    if (!acc::guidance::WalkTo(g_st.route[g_st.routeAt])) return false;
    g_st.routeMoved    = g_st.routeMoved || g_st.movedSinceArm;
    g_st.movedSinceArm = false;
    RestartStallWindow();
    return true;
}

// The verdicts after the route judge the whole walk: one that walked any hop
// is a walk that ran, also when its last hop never started.
void EndRoute(const char* why) {
    g_st.routing       = false;
    g_st.movedSinceArm = g_st.movedSinceArm || g_st.routeMoved;
    acclog::Write("Approach", "route walk: over at hop %d/%d (%s) name=[%s]",
                  g_st.routeAt + 1, g_st.routeCount, why, g_st.name);
}

}  // namespace

bool TryRouteWalk(const Vector& tgt, const char* why) {
    if (g_st.routeTried || g_st.movedSinceArm) return false;
    g_st.routeTried = true;
    Vector pc;
    void* area = acc::engine::GetCurrentArea();
    if (!area || !acc::engine::GetPlayerPosition(pc)) return false;
    std::vector<Vector> path;
    if (!acc::guidance::ComputePath(area, pc, RescueDestination(tgt), path)) {
        return false;
    }
    // Each leg is clear of walls in a straight line; cut it into hops the
    // engine will start.
    int n = 0;
    Vector from = pc;
    for (const Vector& to : path) {
        const int parts =
            (std::max)(1, static_cast<int>(std::ceil(DistXY(from, to) / kRouteHopM)));
        for (int k = 1; k <= parts; ++k) {
            if (n == kRouteMax) return false;  // too long a way for one rescue
            const float t = static_cast<float>(k) / static_cast<float>(parts);
            g_st.route[n++] = Vector{from.x + (to.x - from.x) * t,
                                     from.y + (to.y - from.y) * t,
                                     from.z + (to.z - from.z) * t};
        }
        from = to;
    }
    if (n == 0) return false;

    StopForRescueWalk();
    g_st.routeCount   = n;
    g_st.routeAt      = 0;
    g_st.routeRetries = 0;
    g_st.routing      = true;
    g_st.coordRetried = true;   // the arrival re-fires a use, as after that retry
    if (!StartRouteHop()) {
        EndRoute("the first hop would not queue");
        return false;
    }
    acclog::Write("Approach", "route walk: %s; walking the mod's own path in %d "
        "hop(s) of up to %.0fm to (%.2f,%.2f) name=[%s]",
        why, n, kRouteHopM, g_st.route[n - 1].x, g_st.route[n - 1].y, g_st.name);
    return true;
}

void LearnTurnback() {
    if (acc::dialog_speech::ConversationHasSpeaker()) return;
    Vector pc, tgt;
    void* area = acc::engine::GetCurrentArea();
    if (!area || !acc::engine::GetPlayerPosition(pc) || !ResolveTargetPos(tgt)) return;
    if (DistXY(pc, tgt) <= kTurnbackFarM) return;

    turnback::ForArea(area);
    int learned = 0;
    acc::engine::AreaObjectIterator it(area);
    while (void* obj = it.Next()) {
        if (acc::engine::GetObjectKind(obj) !=
            static_cast<int>(acc::engine::GameObjectKind::Trigger)) {
            continue;
        }
        // A mine is no script's notice. A way out can be: one that asks before
        // it takes anyone along (the ramp of the shuttle in KOTOR 2's 232tel)
        // speaks to every walk that crosses it.
        if (acc::engine::ReadI32Or0(obj, kTriggerIsTrapOffset) != 0) continue;
        Vector poly[turnback::kMaxVerts];
        const int n = acc::engine::GetTriggerGeometry(obj, poly, turnback::kMaxVerts);
        if (acc::engine::DistToPolygonXY(poly, n, pc.x, pc.y) > kTurnbackNearM) continue;
        if (turnback::Add(poly, n)) ++learned;
    }
    if (learned == 0) return;

    const bool again = g_st.owner == ApproachOwner::Interact && g_st.targetObj;
    if (again) KeepForResume(/*round=*/true);
    acclog::Write("Approach", "turned back at (%.2f,%.2f), %.0fm from the target, by "
        "a message nobody speaks: %d trigger area(s) there are turn-back zones now; "
        "%s name=[%s]", pc.x, pc.y, DistXY(pc, tgt), learned,
        again ? "walking to the target again when the message has closed"
              : "the next walk goes round",
        g_st.name);
}

namespace {

// A deadly zone lies on the straight way and the mod knows no way round it,
// so this walk must not run. With a gate known the approach becomes a plain
// walk to the gate, whose script opens the way; the player picks the target
// again after that. Without one the approach ends here.
void HoldBeforeDeadlyZone(const Vector& tgt) {
    char msg[224];
    ReleaseApproach();
    g_st.inputDisabled = false;
    g_st.isDialog      = false;

    Vector gate;
    if (deadly::Gate(gate)) {
        g_st.targetObj     = nullptr;
        g_st.targetPos     = gate;
        g_st.haveTargetPos = true;
        g_st.useHandle     = 0;
        g_st.talkOrUse     = false;
        g_st.leavesArea    = false;
        g_st.routeTried    = false;
        if (TryRouteWalk(gate, "a deadly zone bars the target; walking to its gate")) {
            std::snprintf(msg, sizeof(msg),
                          acc::strings::Get(acc::strings::Id::FmtDeadlyZoneGate),
                          g_st.name);
            acc::speech::Speak(msg, /*interrupt=*/true);
            acclog::Write("Approach", "deadly zone on the way to (%.2f,%.2f): walking "
                "to its gate at (%.2f,%.2f) -> [%s]", tgt.x, tgt.y, gate.x, gate.y, msg);
            return;
        }
    }
    std::snprintf(msg, sizeof(msg),
                  acc::strings::Get(acc::strings::Id::FmtDeadlyZoneNoWay), g_st.name);
    acc::speech::Speak(msg, /*interrupt=*/true);
    acclog::Write("Approach", "deadly zone on the way to (%.2f,%.2f) and no way "
        "round it: the walk is cancelled -> [%s]", tgt.x, tgt.y, msg);
    EndApproach(ApproachOutcome::Blocked);
}

}  // namespace

void RouteRoundTurnbacks() {
    Vector pc, tgt;
    void* area = acc::engine::GetCurrentArea();
    if (!area || !acc::engine::GetPlayerPosition(pc) || !ResolveTargetPos(tgt)) return;
    deadly::Refresh(area);
    if (!turnback::Crosses(pc, tgt)) return;
    if (TryRouteWalk(tgt, "a zone lies on the straight way")) return;
    if (turnback::CrossesStanding(pc, tgt)) {
        HoldBeforeDeadlyZone(tgt);
        return;
    }
    acclog::Write("Approach", "a turn-back zone lies on the straight way to "
        "(%.2f,%.2f) and the mod has no way round it name=[%s]",
        tgt.x, tgt.y, g_st.name);
}

void ForgetTurnbackResume() {
    g_resumeHandle = 0;
}

void TickTurnbackResume() {
    if (g_resumeHandle == 0) return;
    const DWORD now = GetTickCount();
    if (now - g_resumeSince > kResumeGiveUpMs) {
        g_resumeHandle = 0;
        return;
    }
    if (acc::engine::HasActiveDialogPanel() || acc::engine::IsForegroundUiBlocking() ||
        acc::engine::WorldIsPaused()) {
        g_resumeClearAt = 0;
        return;
    }
    if (g_resumeClearAt == 0) {
        g_resumeClearAt = now;
        return;
    }
    if (now - g_resumeClearAt < kResumeSettleMs) return;

    const uint32_t handle = g_resumeHandle;
    g_resumeHandle = 0;
    void* obj = acc::engine::ResolveServerObjectHandle(handle);
    if (!obj) return;
    if (g_resumeRound) {
        acc::speech::Speak(acc::strings::Get(acc::strings::Id::GuidanceGoingRound),
                           /*interrupt=*/false);
    }
    acclog::Write("Approach", "walking to handle=0x%08x again%s", handle,
                  g_resumeRound ? ", round the zone" : " after the notice on the way");
    acc::interact::DispatchInteract(obj, handle, /*forceRadial=*/false);
}

bool ResumeAfterNoticeOnTheWay() {
    // A walk to an object ends in an act on it, whichever key started it:
    // Enter, Shift+- and Ctrl+L alike. A walk to a bare spot has no object
    // to go back to.
    if (!g_st.targetObj) return false;
    Vector pc, tgt;
    if (!acc::engine::GetPlayerPosition(pc) || !ResolveTargetPos(tgt)) return false;
    // At the object (the measure of the re-issued use) the bark is the
    // object's own answer. Ten metres, the measure of a turn-back, lost the
    // walk to a console twelve metres off: the room spoke after four.
    const float left = DistXY(pc, tgt);
    if (left * left <= kReissueUseMSq) return false;
    // A notice at the same place moments after the walk was started again is
    // a script that stops every walk there: walking again would only meet it
    // again. One that speaks on every entry (KOTOR 2's "This is the Garage.",
    // eight times in one session) is not: the repeated walk starts inside its
    // area and leaves it.
    static void*  s_lastTarget = nullptr;
    static Vector s_lastAt     = {0.0f, 0.0f, 0.0f};
    static DWORD  s_lastTick   = 0;
    const DWORD now = GetTickCount();
    const bool again = s_lastTarget == g_st.targetObj &&
                       DistXY(pc, s_lastAt) <= kTurnbackNearM &&
                       now - s_lastTick < kNoticeLoopMs;
    s_lastTarget = g_st.targetObj;
    s_lastAt     = pc;
    s_lastTick   = now;
    if (again) return false;
    KeepForResume(/*round=*/false);
    acclog::Write("Approach", "a notice surfaced %.0fm short of the target: walking "
        "there again when it has had a moment name=[%s]", left, g_st.name);
    return true;
}

bool SeesTargetFrom(const Vector& pos, const Vector& tgt) {
    // Without a wall cache nothing stands in between.
    WallSet set{nullptr, 0};
    acc::spatial::wall_surfaces::GetCachedWalls(set.walls, set.count);
    return SeesTarget(FloorQueryOver(set), pos, tgt);
}

bool RouteHopDone(const Vector& pos, float nearM) {
    // Without a wall cache every way is open, and the distance decides.
    WallSet set{nullptr, 0};
    acc::spatial::wall_surfaces::GetCachedWalls(set.walls, set.count);
    return HopDone(g_st.route, g_st.routeCount, g_st.routeAt, pos, nearM, FloorQueryOver(set));
}

bool NextRouteHop() {
    if (g_st.routeAt + 1 >= g_st.routeCount) {
        EndRoute("arrived");
        return false;
    }
    ++g_st.routeAt;
    g_st.routeRetries = 0;
    if (StartRouteHop()) return true;
    EndRoute("the next hop would not queue");
    return false;
}

// A hop the engine will not walk is cut in two and the walk goes to its nearer
// half. KOTOR 2 starts no straight walk that ends two rooms on: on Peragus,
// to the lift, three starts of 4.7 m from the corridor through a second room
// into the lift's never moved; from 3.1 m, one room nearer, the walk went.
// A hop that ran and stopped short of its point, too near to cut, is left for
// the next one: somebody stands on the point. In KOTOR 2's Czerka offices a
// companion who had followed the PC stood 0.9 m from the first hop's point,
// the walk stopped 1.53 m short of it, and that ended the whole route
// (2026-11-29).
bool RetryRouteHop() {
    Vector pc;
    if (g_st.routeRetries >= kRouteHopRetries || !acc::engine::GetPlayerPosition(pc)) {
        EndRoute("the hop keeps stalling");
        return false;
    }
    if (HalveHop(g_st.route, g_st.routeCount, kRouteMax, g_st.routeAt, pc, kHopNearM)) {
        acclog::Write("Approach", "route walk: hop %d/%d does not start; halved to "
            "(%.2f,%.2f) name=[%s]", g_st.routeAt + 1, g_st.routeCount,
            g_st.route[g_st.routeAt].x, g_st.route[g_st.routeAt].y, g_st.name);
    } else if (g_st.movedSinceArm && g_st.routeAt + 1 < g_st.routeCount) {
        acclog::Write("Approach", "route walk: hop %d/%d ran and stopped %.2fm short "
            "of its point; on to the next name=[%s]", g_st.routeAt + 1, g_st.routeCount,
            DistXY(g_st.route[g_st.routeAt], pc), g_st.name);
        ++g_st.routeAt;
    } else {
        EndRoute("the hop keeps stalling");
        return false;
    }
    ++g_st.routeRetries;
    if (StartRouteHop()) return true;
    EndRoute("the hop would not queue again");
    return false;
}

bool TryFloorNearestTarget(const Vector& tgt) {
    if (g_st.floorTried || !UseStillQueued()) return false;
    Vector pc, spot;
    if (!acc::engine::GetPlayerPosition(pc)) return false;
    // A target standing on the floor has its use point on the floor too;
    // whatever keeps the use queued, the side is not it.
    if (!acc::spatial::wall_surfaces::FloorSpotNear(tgt, kFloorSearchM, spot)) return false;
    if (DistXY(spot, pc) < kAlreadyThereM) return false;

    StopForRescueWalk();
    MarkWalkStart();
    if (!acc::guidance::WalkTo(spot)) {
        acclog::Write("Approach", "use still queued; walk to the floor nearest the "
            "target failed to queue name=[%s]", g_st.name);
        return false;
    }
    // The arrival re-fires the use through TryReissueUse, as after the
    // coordinate retry.
    g_st.floorTried    = true;
    g_st.coordRetried  = true;
    g_st.useReissued   = false;
    g_st.movedSinceArm = false;
    RestartStallWindow();
    acclog::Write("Approach", "use still queued (the use point is out of reach from "
        "here) — walking to the floor nearest the target (%.2f,%.2f), %.2fm from "
        "it name=[%s]", spot.x, spot.y, DistXY(spot, tgt), g_st.name);
    return true;
}

bool UseNeverLanded() {
    return g_st.floorTried && UseStillQueued();
}

// Breaks a blocked approach and announces "way blocked" when the arm asked
// for it, naming a companion at the target or a creature beside the PC when
// one is the reason. Disarms.
bool TryRegionWalk() {
    void* target = g_st.targetObj;
    const DWORD now = GetTickCount();
    if (!target) return false;
    if (target == g_regionWalkFor && now - g_regionWalkAt < kRegionWalkGuardMs) return false;
    char name[sizeof(g_st.name)];
    std::snprintf(name, sizeof(name), "%s", g_st.name);
    const bool act = g_st.owner == ApproachOwner::Interact;
    // The region walk arms its own steps, so this approach lets go first; the
    // flags drop so that a later OnBlocked does not restore twice.
    ReleaseApproach();
    g_st.inputDisabled = false;
    g_st.isDialog      = false;
    if (!acc::exit_memory::RescueWalk(target, name, act)) return false;
    g_regionWalkFor = target;
    g_regionWalkAt  = now;
    acclog::Write("Approach", "refused walk handed to the region walk name=[%s] "
        "then=%s", name, act ? "act" : "walk up");
    return true;
}

void OnBlocked(DWORD stalledMs) {
    ReleaseApproach();

    if (g_st.speakBlocked) {
        // Scoped Endar Spire spectator battle: a walk toward one of the
        // doomed Republic soldiers can never land (walkmesh gap). Swap the
        // generic "way blocked" for the dramatic in-world line so the repeat
        // reinforces "you can't reach them, press on to the bridge".
        if (acc::spectator::IsScriptedBattleSoldier(g_st.targetObj)) {
            acc::speech::Speak(acc::spectator::DramaticLine(), /*interrupt=*/true);
            acclog::Write("Approach",
                "blocked on scripted-battle soldier -> [%s]",
                acc::spectator::DramaticLine());
        } else {
            Vector tgt;
            char msg[192];
            char who[64];
            if (ResolveTargetPos(tgt) && CompanionInTheWay(tgt, who, sizeof(who))) {
                std::snprintf(msg, sizeof(msg),
                              acc::strings::Get(acc::strings::Id::FmtCompanionInTheWay),
                              who);
                acc::speech::Speak(msg, /*interrupt=*/true);
                acclog::Write("Approach", "blocked with %s at the target -> [%s]",
                              who, msg);
            } else if (!g_st.movedSinceArm &&
                       CreatureInTheWay(who, sizeof(who))) {
                char tail[128];
                std::snprintf(tail, sizeof(tail),
                              acc::strings::Get(acc::strings::Id::FmtCreatureInTheWay),
                              who);
                std::snprintf(msg, sizeof(msg), "%s. %s",
                              acc::strings::Get(acc::strings::Id::InteractWayBlocked),
                              tail);
                acc::speech::Speak(msg, /*interrupt=*/true);
                acclog::Write("Approach", "blocked with %s beside the PC -> [%s]",
                              who, msg);
            } else if (ResolveTargetPos(tgt) && g_st.name[0]) {
                SpeakWayBlocked(g_st.name, tgt);
            } else {
                std::snprintf(msg, sizeof(msg), "%s",
                              acc::strings::Get(acc::strings::Id::InteractWayBlocked));
                acc::speech::Speak(msg, /*interrupt=*/true);
            }
            if (!SpeakClosedDoorOnTheWay() && ResolveTargetPos(tgt)) {
                SpeakClosedDoor(ClosedDoorBy(tgt, g_st.targetObj), nullptr);
            }
        }
    }

    acclog::Write("Approach", "BLOCKED — owner=%d isDialog=%d inputDisabled=%d "
        "stalled=%lums name=[%s] (cancelled approach)",
        static_cast<int>(g_st.owner), g_st.isDialog ? 1 : 0,
        g_st.inputDisabled ? 1 : 0, static_cast<unsigned long>(stalledMs),
        g_st.name);
    EndApproach(ApproachOutcome::Blocked);
}

void SpeakWayBlocked(const char* name, const Vector& targetPos) {
    char msg[192];
    bool built = false;
    if (name && name[0]) {
        Vector playerPos;
        if (acc::engine::GetPlayerPosition(playerPos)) {
            float dx = targetPos.x - playerPos.x;
            float dy = targetPos.y - playerPos.y;
            const int metres = WholeMetresAtLeastOne(std::sqrt(dx * dx + dy * dy));

            const char* dir = acc::strings::Get(
                acc::engine::SectorString(acc::engine::VectorSector(dx, dy)));

            std::snprintf(msg, sizeof(msg),
                acc::strings::Get(acc::strings::Id::FmtInteractWayBlockedTarget),
                name, metres, dir);
            built = true;
        }
    }
    if (!built) {
        std::snprintf(msg, sizeof(msg), "%s",
                      acc::strings::Get(acc::strings::Id::InteractWayBlocked));
    }
    acc::speech::Speak(msg, /*interrupt=*/true);
    acclog::Write("Approach", "way blocked -> [%s]", msg);
}

}  // namespace acc::guidance
