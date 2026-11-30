// Script zones as places to explore: which ones the player has stood in
// (kept per area in the save, ACC_ZONE_<area>), the nearest one left for the
// overview, and the ones no walk got into.
//
// A script zone is a trigger that only runs a script (engine::IsScriptZone).
// Most are crossed on the way through a room and never matter. One in a
// corner nobody walks into can be the only way to use what stands there: the
// orbital shuttles of Citadel Station are part of the hangar's model, with
// nothing but a script trigger at the ramp. So a zone not stood in yet is a
// place to explore once the regions are done. It is never named: the makers'
// name for a trigger says what its script is about to do ("Dobo Ambush").

#include "exit_memory_internal.h"

#include "deadly_triggers.h"
#include "engine_area.h"
#include "engine_player.h"     // position
#include "engine_scriptvar.h"  // zones stood in, in the save
#include "guidance_approach.h"
#include "log.h"
#include "save_points.h"
#include "turnback_zones.h"
#include "walkmesh_geometry.h"  // PointInPolygonXY

namespace acc::exit_memory {

namespace {

std::string         g_zoneVar;  // ACC_ZONE_<areaKey>, empty = not persisted
std::vector<Vector> g_stood;    // middles of the zones stood in
std::vector<Vector> g_gaveUp;   // middles of the zones no walk got into

constexpr size_t kMaxSavedZones = 100;
// A zone is the recorded one when its middle is this close to the record:
// the save keeps whole metres.
constexpr float  kSameZoneM     = 1.5f;
// Often enough for a run across a zone a metre wide.
constexpr DWORD  kStoodEveryMs  = 100;
DWORD g_stoodAt = 0;

// The walk Ctrl+Shift+N started for a zone.
bool   g_walkWatched = false;
Vector g_walkPos     = {0.0f, 0.0f, 0.0f};

// Calls fn(trigger, corners, corner count, middle) for each script zone.
template <typename Fn>
void ForEachZone(void* area, Fn fn) {
    acc::engine::AreaObjectIterator it(area);
    while (void* obj = it.Next()) {
        if (!acc::engine::IsScriptZone(obj)) continue;
        Vector poly[acc::guidance::turnback::kMaxVerts];
        const int n = acc::engine::GetTriggerGeometry(
            obj, poly, acc::guidance::turnback::kMaxVerts);
        Vector mid{};
        if (n < 3 || acc::engine::GetTriggerCentroid(obj, mid) == 0) continue;
        fn(obj, poly, n, mid);
    }
}

void Persist() {
    if (!g_saveLoaded || g_zoneVar.empty()) return;
    std::vector<acc::save_points::Spot> spots;
    for (const Vector& p : g_stood) {
        spots.push_back(acc::save_points::At(p));
        if (spots.size() >= kMaxSavedZones) break;
    }
    acc::engine::WritePlayerVar(g_zoneVar, acc::save_points::Format(spots));
}

// Without this a zone the engine starts no walk to (its middle off the
// walkable floor) would stay the nearest place for good, in front of the door
// to try and the way out.
void GiveUp(const char* why) {
    g_walkWatched = false;
    if (NearAny(g_walkPos, g_stood, kSameZoneM)) return;
    g_gaveUp.push_back(g_walkPos);
    acclog::Write("ExitMemory", "script zone at (%.0f, %.0f) left out: %s",
                  g_walkPos.x, g_walkPos.y, why);
}

void TickZoneWalk() {
    if (!g_walkWatched || acc::guidance::IsAnyModApproachInFlight()) return;
    // Whatever walk ended last, the one for the zone or a step of the region
    // walk that took over from it.
    switch (acc::guidance::LastApproachOutcome(nullptr)) {
        case acc::guidance::ApproachOutcome::Blocked:
            GiveUp("the walk to it was blocked");
            break;
        case acc::guidance::ApproachOutcome::None:
            break;
        default:
            g_walkWatched = false;
            break;
    }
}

}  // namespace

void OnAreaEnteredZones() {
    g_zoneVar = g_areaKey.empty() ? std::string()
                                  : std::string("ACC_ZONE_") + g_areaKey;
    g_stood.clear();
    g_gaveUp.clear();
    g_walkWatched = false;
}

void LoadZones() {
    const bool stoodSinceEntry = !g_stood.empty();
    int entries = 0;
    const std::string text = acc::engine::ReadPlayerVar(g_zoneVar);
    for (const acc::save_points::Spot& s : acc::save_points::Parse(text.c_str())) {
        ++entries;
        const Vector at{static_cast<float>(s.x), static_cast<float>(s.y), 0.0f};
        if (!NearAny(at, g_stood, kSameZoneM)) g_stood.push_back(at);
    }
    if (stoodSinceEntry) Persist();
    acclog::Write("ExitMemory", "loaded %s: %d saved zone(s), %d stood in now",
                  g_zoneVar.c_str(), entries, static_cast<int>(g_stood.size()));
}

void TickZones() {
    if (!g_area || acc::engine::GetCurrentArea() != g_area) return;
    TickZoneWalk();
    const DWORD now = GetTickCount();
    if (now - g_stoodAt < kStoodEveryMs) return;
    g_stoodAt = now;
    Vector p;
    if (!acc::engine::GetPlayerPosition(p)) return;
    bool added = false;
    ForEachZone(g_area, [&](void*, const Vector* poly, int n, const Vector& mid) {
        if (NearAny(mid, g_stood, kSameZoneM)) return;
        if (!acc::engine::PointInPolygonXY(poly, n, p.x, p.y)) return;
        g_stood.push_back(mid);
        added = true;
        acclog::Write("ExitMemory", "stood in the script zone at (%.0f, %.0f)",
                      mid.x, mid.y);
    });
    if (added) Persist();
}

void FindZone(const Graph& g, Overview& o) {
    // A zone the mod's own path stays out of is no place to walk into.
    acc::guidance::deadly::Refresh(g.area);
    float best = kFar;
    ForEachZone(g.area, [&](void* obj, const Vector*, int, const Vector& mid) {
        if (NearAny(mid, g_stood, kSameZoneM) || NearAny(mid, g_gaveUp, kSameZoneM)) {
            return;
        }
        if (acc::guidance::turnback::Holds(mid)) return;
        const Route r = RouteTo(g, mid);
        if (r.kind != Route::Here && r.kind != Route::Open) return;
        const float walk = r.kind == Route::Open ? static_cast<float>(r.walkM)
                                                 : DistXY(g.player, mid);
        if (walk >= best) return;
        best      = walk;
        o.zone    = obj;
        o.zonePos = mid;
        o.zoneWay = RouteText(r);
    });
}

void WatchZoneWalk(const Vector& pos) {
    g_walkPos     = pos;
    g_walkWatched = true;
    if (!acc::guidance::IsAnyModApproachInFlight()) GiveUp("no walk to it started");
}

}  // namespace acc::exit_memory
