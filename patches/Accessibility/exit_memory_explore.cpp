// Walking for the player: Ctrl+Shift+N, region by region to the nearest
// unexplored region (opening doors on the way), and Ctrl+L to the nearest loot.

#include "exit_memory_internal.h"

#include "cycle_input.h"       // WalkToNarratedTarget
#include "endar_softlock.h"    // Trask may not try his own door
#include "examine_view.h"      // IsHostileCreature
#include "engine_area.h"
#include "engine_panels.h"     // IsForegroundUiBlocking
#include "engine_player.h"     // position, yaw, party, player creature
#include "engine_subscreen.h"  // WorldIsPaused (explore walk waits)
#include "guidance_approach.h"
#include "guidance_autowalk.h"
#include "hotkeys.h"
#include "interact_dispatch.h" // Ctrl+Shift+N tries a locked door like Enter
#include "narrated_target.h"
#include "log.h"
#include "speech.h"
#include "same_name_suffix.h"
#include "strings.h"

namespace acc::exit_memory {

namespace {

constexpr int   kChainMaxHops  = 40;
constexpr DWORD kChainSettleMs = 500;   // after a hop: door swing, region commit
constexpr float kChainMinMoveM = 1.0f;  // a hop that moved less made no progress

// A walk this much longer than the straight line, and this many times it,
// goes round a corner.
constexpr float kCornerExtraM = 8.0f;
constexpr float kCornerFactor = 1.5f;

// True while a hop presses Enter on its door (ChainStep): WalkThenAct then
// starts no walk of its own for that door.
bool g_dispatchingHop = false;

void StopChain(const char* why) {
    if (!g_chain.active) return;
    g_chain.active = false;
    acclog::Write("ExitMemory", "explore walk: stop after %d hop(s), goal %d (%s)",
                  g_chain.hops, g_chain.goal, why);
}

// The walk ends short of its goal: says so, with where the target it was for
// is, or the goal region of a walk without one.
void StopBlocked(const char* why) {
    void* target =
        g_chain.thenHandle ? acc::engine::ResolveServerObjectHandle(g_chain.thenHandle) : nullptr;
    Vector at;
    ClusterInfo goal;
    if (target && acc::engine::GetObjectPosition(target, at)) {
        acc::guidance::SpeakWayBlocked(g_chain.name.c_str(), at);
    } else if (acc::room_topology::GetClusterInfo(g_area, g_chain.goal, goal)) {
        acc::guidance::SpeakWayBlocked(g_chain.name.c_str(), goal.centre);
    }
    StopChain(why);
}

// The closed door on the link between the neighbouring regions `a` and `b`,
// or null.
void* ClosedDoorBetween(const Graph& g, void* area, int a, int b) {
    for (const ClusterLink& l : g.links) {
        const bool thisLink = (l.a == a && l.b == b) || (l.b == a && l.a == b);
        if (thisLink && l.viaDoor) return ClosedDoorNear(area, l.doorPos);
    }
    return nullptr;
}

// Whether a closed door stands anywhere on the open walk to region index `t`.
// The engine refuses a walk with a closed door on it, however far off.
bool ClosedDoorOnWay(const Graph& g, void* area, int t) {
    for (int v = t; g.prevOpen[v] >= 0; v = g.prevOpen[v]) {
        if (ClosedDoorBetween(g, area, g.nodes[g.prevOpen[v]].id, g.nodes[v].id)) {
            return true;
        }
    }
    return false;
}

// One hop of the explore walk: from the player's region to the next region on
// the open way to the goal — through the closed door on that link (walked to
// and opened like Enter on it) or to the next region's walk point. False when
// there is no open way or no walk started.
bool ChainStep() {
    Vector player;
    if (!acc::engine::GetPlayerPosition(player)) return false;
    void* area = acc::engine::GetCurrentArea();
    Graph g;
    if (!BuildGraph(area, player, g)) return false;
    const int t = g.IndexOf(g_chain.goal);
    if (t < 0 || g.si < 0 || t == g.si) return false;
    if (g.distOpen[t] >= kFar || g.hopOpen[t] < 0) return false;
    const int hop   = g.hopOpen[t];
    const int hopId = g.nodes[hop].id;
    void* door = ClosedDoorBetween(g, area, g.start, hopId);
    uint32_t before = 0;
    acc::guidance::LastApproachOutcome(&before);
    if (door) {
        // Enter on the door: the engine's own Open walks up to it and opens
        // it. A use (Shift+-) ends a couple of metres short of some doors
        // and leaves them shut.
        const uint32_t doorHandle = acc::engine::GetObjectHandle(door);
        acc::narrated_target::Stamp(door, doorHandle);
        g_dispatchingHop = true;
        acc::interact::DispatchInteract(door, doorHandle, /*forceRadial=*/false);
        g_dispatchingHop = false;
    } else {
        const Vector dest = RegionWalkPoint(area, hopId, g.nodes[hop].centre);
        if (!acc::guidance::WalkTo(dest)) return false;
        acc::guidance::ApproachArm arm;
        arm.owner = acc::guidance::ApproachOwner::Cycle;
        std::snprintf(arm.name, sizeof(arm.name), "%s", g_chain.name.c_str());
        arm.targetPos    = dest;
        // The walk speaks for a step that is blocked (TickExploreChain): the
        // step would give the distance to its own point under the target's
        // name.
        arm.speakBlocked = false;
        acc::guidance::ArmApproach(arm);
    }
    uint32_t serial = 0;
    acc::guidance::LastApproachOutcome(&serial);
    if (serial == before) return false;  // nothing was dispatched
    g_chain.doorTries = (door && door == g_chain.door) ? g_chain.doorTries + 1 : 0;
    g_chain.door     = door;
    g_chain.serial   = serial;
    g_chain.endedAt  = 0;
    g_chain.stepFrom = player;
    acclog::Write("ExitMemory", "explore walk: hop %d region %d -> %d%s (goal %d)",
                  g_chain.hops, g.start, hopId, door ? " through a door" : "",
                  g_chain.goal);
    return true;
}

// The walk of WalkThenInteract reached the target's region: act on the target
// as Enter on it does.
void ActOnArrival() {
    void* obj = g_chain.thenObj;
    const uint32_t handle = g_chain.thenHandle;
    const bool walkOnly = g_chain.thenWalkOnly;
    StopChain("arrived");
    const uint32_t now = obj ? acc::engine::GetObjectHandle(obj) : 0;
    if (now == 0 || ((now ^ handle) & 0x7FFFFFFFu) != 0) {
        acclog::Write("ExitMemory", "walk then act: target 0x%08x is gone", handle);
        return;
    }
    acc::narrated_target::Stamp(obj, handle);
    if (walkOnly) {
        acc::cycle_input::WalkToNarratedTarget();
    } else {
        acc::interact::DispatchInteract(obj, handle, /*forceRadial=*/false);
    }
}

void WalkTowardUnexplored() {
    using acc::strings::Id;
    Overview o;
    if (!CollectOverview(o)) return;
    if (!o.haveTarget || o.targetId < 0) {
        StopChain("nothing left");
        if (o.zone) {
            // A script zone not stood in: walk into it, as Enter on a way out
            // of the area walks into that.
            const uint32_t zoneHandle = acc::engine::GetObjectHandle(o.zone);
            acc::interact::DispatchInteract(o.zone, zoneHandle, /*forceRadial=*/false);
            WatchZoneWalk(o.zonePos);
            acclog::Write("ExitMemory", "explore walk: script zone 0x%08x at (%.0f, %.0f)",
                          zoneHandle, o.zonePos.x, o.zonePos.y);
            return;
        }
        const uint32_t handle =
            o.tryDoor ? acc::engine::GetObjectHandle(o.tryDoor) : 0;
        if (handle != 0) {
            // Only a locked door leads on: try it, exactly as Enter on it.
            // The Trask guard speaks its own reason and refuses.
            if (acc::endar::BlockCompanionAttempt(o.tryDoor)) return;
            acc::narrated_target::Stamp(o.tryDoor, handle);
            acc::interact::DispatchInteract(o.tryDoor, handle,
                                            /*forceRadial=*/false);
            // Queued behind the interact line, which names the door.
            acc::speech::Speak(acc::strings::Get(Id::ExploreTryingDoor),
                         /*interrupt=*/false);
            acclog::Write("ExitMemory", "explore walk: nothing reachable left, "
                          "trying locked door 0x%08x", handle);
            return;
        }
        const uint32_t exitHandle =
            o.exitDoor ? acc::engine::GetObjectHandle(o.exitDoor) : 0;
        char exitName[192] = {0};
        if (exitHandle != 0 &&
            acc::narration::GetSpokenName(o.exitDoor, CycleCategory::Door,
                                          exitName, sizeof(exitName)) &&
            exitName[0]) {
            // Only a way out is left: make it the target and say so. No
            // walk: going through may load another area, so that stays
            // the player's own Enter.
            acc::narrated_target::Stamp(o.exitDoor, exitHandle);
            char line[640];
            std::snprintf(line, sizeof(line),
                          acc::strings::Get(Id::FmtExploreWayOut),
                          Located(exitName, o.exitDoorPos).c_str());
            acc::speech::Speak(line, /*interrupt=*/true);
            acclog::Write("ExitMemory", "explore walk: way out 0x%08x -> [%s]",
                          exitHandle, line);
            return;
        }
        // Nothing reachable left: say why (all explored / behind locks).
        const std::string text = OverviewText(o);
        acc::speech::Speak(text.c_str(), /*interrupt=*/true);
        return;
    }
    g_chain        = ExploreChain{};
    g_chain.active = true;
    g_chain.goal   = o.targetId;
    g_chain.name   = o.targetWhat.empty() ? std::string(acc::strings::Get(Id::ExitAnnoNew))
                                          : o.targetWhat;

    // One line up front: what the walk heads for and how far it is to walk.
    std::string subject = g_chain.name;
    Vector player;
    Graph g;
    if (acc::engine::GetPlayerPosition(player) &&
        BuildGraph(acc::engine::GetCurrentArea(), player, g)) {
        const int t = g.IndexOf(o.targetId);
        if (t >= 0) {
            const std::string way = RouteText(RouteToIndex(g, t, g.nodes[t].centre));
            if (!way.empty()) subject += ", " + way;
        }
    }
    if (!ChainStep()) {
        g_chain.active = false;
        char fail[256];
        std::snprintf(fail, sizeof(fail), acc::strings::Get(Id::FmtGuidingFailed),
                      g_chain.name.c_str());
        acc::speech::Speak(fail, /*interrupt=*/true);
        return;
    }
    char buf[640];
    std::snprintf(buf, sizeof(buf), acc::strings::Get(Id::FmtWalkingTo),
                  subject.c_str());
    acc::speech::Speak(buf, /*interrupt=*/true);
    acclog::Write("ExitMemory", "walk unexplored: %s (goal region %d)", buf,
                  o.targetId);
}

void WalkToNearestLoot() {
    Overview o;
    if (!CollectOverview(o)) return;
    if (o.loot.empty()) {
        acc::speech::Speak(acc::strings::Get(acc::strings::Id::OverviewNothingToSearch),
                     /*interrupt=*/true);
        return;
    }
    const LootSpot& s = o.loot.front();
    if (!s.obj || !s.handle) return;
    if (WalkThenInteract(s.obj, s.handle, s.name.c_str())) return;
    acc::narrated_target::Stamp(s.obj, s.handle);
    acc::cycle_input::WalkToNarratedTarget();
    acclog::Write("ExitMemory", "walk loot: %s", s.name.c_str());
}

// The region walk to a target in another region, and on arrival the request
// again: act on it, or with `walkOnly` walk up to it. `refused`: the engine
// already declined the walk, so no reason is asked for; otherwise the walk
// starts only where the engine is known to fail (a closed door on the way,
// an enemy round a corner).
bool WalkThenAct(void* target, uint32_t handle, const char* name, bool refused,
                 bool walkOnly) {
    if (!target || handle == 0) return false;
    // A hop of the region walk itself was refused: that is its end. And the
    // Enter a hop presses on its door is that hop, not a walk of its own.
    if ((refused && g_chain.active) || g_dispatchingHop) return false;
    // The walk stops when a fight starts, so it is no way to act in one.
    if (acc::engine::IsAnyPartyMemberInCombat()) return false;
    Vector pos;
    Vector player;
    if (!acc::engine::GetObjectPosition(target, pos) ||
        !acc::engine::GetPlayerPosition(player)) {
        return false;
    }
    void* area = acc::engine::GetCurrentArea();
    Graph g;
    if (!BuildGraph(area, player, g)) return false;
    const int t = TargetIndex(g, target, pos);
    if (t < 0 || g.si < 0 || t == g.si || g.distOpen[t] >= kFar || g.hopOpen[t] < 0) {
        acclog::Trace("ExitMemory", "no region walk to [%s] 0x%08x: its region %d, the "
                      "player's %d, %s", name ? name : "?", handle, t >= 0 ? g.nodes[t].id : -1,
                      g.si >= 0 ? g.nodes[g.si].id : -1,
                      (t < 0 || g.si < 0) ? "one of them unknown"
                      : t == g.si         ? "the same region"
                                          : "no open way between them");
        return false;
    }

    const Route route    = RouteToIndex(g, t, pos);
    const float straight = DistXY(player, pos);
    const bool  corner   = route.kind == Route::Open &&
                           static_cast<float>(route.walkM) >= straight + kCornerExtraM &&
                           static_cast<float>(route.walkM) >= straight * kCornerFactor;
    const char* why = "the engine refused the walk";
    if (!refused) {
        const bool door  = ClosedDoorOnWay(g, area, t);
        const bool enemy = corner && acc::examine_view::IsHostileCreature(
                                         acc::engine::ResolveServerObjectHandle(handle));
        if (!door && !enemy) return false;
        why = door ? "closed door on the way" : "enemy round a corner";
    }

    g_chain              = ExploreChain{};
    g_chain.active       = true;
    g_chain.goal         = g.nodes[t].id;
    g_chain.name         = (name && name[0]) ? name : "?";
    g_chain.thenObj      = target;
    g_chain.thenHandle   = handle;
    g_chain.thenWalkOnly = walkOnly;
    if (!ChainStep()) {
        g_chain.active = false;
        return false;
    }
    std::string subject = g_chain.name;
    const std::string way = RouteText(route);
    if (!way.empty()) subject += ", " + way;
    char buf[640];
    std::snprintf(buf, sizeof(buf),
                  acc::strings::Get(acc::strings::Id::FmtWalkingTo), subject.c_str());
    acc::speech::Speak(buf, /*interrupt=*/true);
    acclog::Write("ExitMemory", "walk then %s: %s (goal region %d, %s) target 0x%08x",
                  walkOnly ? "walk up" : "act", buf, g_chain.goal, why, handle);
    return true;
}

}  // namespace

bool WalkThenInteract(void* target, uint32_t handle, const char* name) {
    return WalkThenAct(target, handle, name, /*refused=*/false, /*walkOnly=*/false);
}

bool RescueWalk(void* target, const char* name, bool act) {
    const uint32_t handle = target ? acc::engine::GetObjectHandle(target) : 0;
    return WalkThenAct(target, handle, name, /*refused=*/true, /*walkOnly=*/!act);
}

void TickExploreChain() {
    if (!g_chain.active) return;
    if (acc::guidance::IsAnyModApproachInFlight()) {
        g_chain.endedAt = 0;
        return;
    }
    uint32_t serial = 0;
    const acc::guidance::ApproachOutcome out =
        acc::guidance::LastApproachOutcome(&serial);
    if (serial != g_chain.serial) return StopChain("another walk took over");
    // A door hop is an Enter on the door, which has spoken for itself.
    if (out == acc::guidance::ApproachOutcome::Blocked) {
        return g_chain.door ? StopChain("blocked") : StopBlocked("blocked");
    }
    if (out == acc::guidance::ApproachOutcome::Cancelled) return StopChain("cancelled");
    if (acc::engine::GetCurrentArea() != g_area) return StopChain("area changed");
    // Nothing is started behind a conversation or a panel. A conversation
    // ends the walk. A panel is a notice on the way (KOTOR 2's hint boxes
    // open in the middle of a walk): the walk goes on when it is closed.
    if (acc::engine::HasActiveDialogPanel()) return StopChain("conversation");
    if (acc::engine::IsForegroundUiBlocking()) {
        g_chain.endedAt = 0;
        return;
    }
    if (g_chain.thenHandle != 0) {
        Vector at;
        if (acc::engine::GetPlayerPosition(at) && RegionAt(g_area, at) == g_chain.goal) {
            return ActOnArrival();
        }
    } else if (g_chain.goal == g_current || g_visited.count(g_chain.goal)) {
        return StopChain("arrived");
    }
    if (acc::engine::IsAnyPartyMemberInCombat()) return StopChain("combat");
    const DWORD now = GetTickCount();
    if (g_chain.endedAt == 0) {
        g_chain.endedAt = now;
        return;
    }
    if (now - g_chain.endedAt < kChainSettleMs) return;
    if (acc::engine::WorldIsPaused()) return;  // carries on after unpause
    Vector p;
    if (!acc::engine::GetPlayerPosition(p)) return;
    // A door hop may open the door without a step (the player stood at it);
    // any other hop that left the player where it began made no progress. Its
    // walk ended as arrived, in silence: the tracker takes a walk that ran
    // and stopped within six metres of its point for there.
    if (!g_chain.door && DistXY(p, g_chain.stepFrom) < kChainMinMoveM) {
        return StopBlocked("no progress");
    }
    if (g_chain.doorTries >= 2) return StopChain("door did not open");
    if (++g_chain.hops > kChainMaxHops) return StopChain("hop limit");
    if (!ChainStep()) StopBlocked("no way on");
}

void PollWalkHotkeys() {
    const bool unexplored =
        acc::hotkeys::Pressed(acc::hotkeys::Action::ExploreWalkUnexplored);
    const bool loot = acc::hotkeys::Pressed(acc::hotkeys::Action::ExploreWalkLoot);
    if (!unexplored && !loot) return;
    Vector unused;
    if (!acc::engine::GetPlayerPosition(unused)) return;
    if (acc::engine::IsForegroundUiBlocking()) return;
    if (unexplored) {
        WalkTowardUnexplored();
    } else {
        WalkToNearestLoot();
    }
}

}  // namespace acc::exit_memory
