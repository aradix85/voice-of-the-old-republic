#include "guidance_pathfind.h"

#include <windows.h>
#include <cmath>
#include <limits>

#include "deadly_triggers.h"
#include "engine_area.h"                // WallEdge, SegmentCrossesWalkmesh
#include "engine_navgraph.h"            // shared snapshot helpers
#include "floor_route.h"
#include "furniture_footprints.h"
#include "furniture_scan.h"
#include "log.h"
#include "spatial_wall_surfaces.h"    // GetCachedWalls
#include "turnback_zones.h"
#include "walk_graph.h"

namespace acc::guidance {

namespace {

// Re-use the navgraph caps so the A* state buffers below have stable
// sizes that match what SnapshotNavGraph can hand us.
constexpr int kMaxNodes = acc::engine::navgraph::kMaxNodes;

// Path costs and the A* heuristic use DistXY: KOTOR areas are flat enough
// that height does not change a path's cost, and the walkmesh edges in
// engine_area work in XY too.

// Pick the path_point a route should start / end on for `target`.
//
// Plain nearest-in-XY is wrong on shipped K2 path data (2026-09-17 log,
// 202tel/203tel .pth): 203tel has an unlinked point half a metre from a
// linked one right outside the Exchange door, so every route to or from
// that door died; 202tel's jail-cell points (a separately linked group
// behind d_Jail) were nearest to corridor positions through the cell wall.
// So, in preference order:
//   1) nearest node that has links AND is walkmesh-clear from target
//   2) nearest node that has links (walls unavailable / nothing clear)
//   3) nearest node at all (degenerate graph with no links)
// This only chooses among existing nodes — it never adds links, so areas
// the author left unconnected stay unreachable. 2D wall test for the same
// reason as the smoother: nodes carry no z; it can only over-block.
//
// `allowed`, when given, limits the choice to the nodes it marks.
int FindAnchorNode(const acc::engine::navgraph::NavGraphSnapshot& graph,
                   const acc::engine::WallEdge* walls, int wallCount,
                   const Vector& target, const char* role,
                   const bool* allowed = nullptr) {
    const int n = static_cast<int>(graph.nodes.size());
    if (n <= 0) return -1;
    const float kInf = std::numeric_limits<float>::infinity();
    int   nearestAny = -1,    nearestLinked = -1,   nearestClear = -1;
    float anySq      = kInf,  linkedSq      = kInf, clearSq      = kInf;
    int   rejectedByWall = 0;
    for (int i = 0; i < n; ++i) {
        if (allowed && !allowed[i]) continue;
        const Vector& p = graph.nodes[i].pos;
        float d = DistXYSq(p, target);
        if (d < anySq) { anySq = d; nearestAny = i; }

        int lo = 0, hi = 0;
        acc::engine::navgraph::NeighbourRange(graph, i, lo, hi);
        if (hi <= lo) continue;
        if (d < linkedSq) { linkedSq = d; nearestLinked = i; }

        // Wall test only for candidates that could still win — keeps the
        // O(nodes × walls) cost to a handful of segment tests in practice.
        if (!walls || wallCount <= 0 || d >= clearSq) continue;
        Vector hit{};
        if (acc::engine::SegmentCrossesWalkmesh(walls, wallCount, target, p,
                                                hit, /*ignoreZ=*/true)) {
            ++rejectedByWall;
            continue;
        }
        clearSq = d; nearestClear = i;
    }

    int chosen = nearestClear >= 0  ? nearestClear
               : nearestLinked >= 0 ? nearestLinked
               : nearestAny;
    if (chosen != nearestAny) {
        acclog::Write("Pathfind", "Anchor(%s): chose node %d (%s, %.2fm) over "
                      "nearest node %d (%.2fm, %s) wallRejects=%d",
                      role, chosen,
                      chosen == nearestClear ? "linked+clear" : "linked, no clear",
                      std::sqrt(DistXYSq(graph.nodes[chosen].pos, target)),
                      nearestAny, std::sqrt(anySq),
                      nearestAny == nearestLinked ? "behind wall" : "unlinked",
                      rejectedByWall);
    } else if (nearestClear < 0) {
        acclog::Write("Pathfind", "Anchor(%s): no linked wall-clear node; "
                      "fallback node %d (%.2fm) walls=%d wallRejects=%d",
                      role, chosen, std::sqrt(anySq), wallCount, rejectedByWall);
    }
    return chosen;
}

// Diagnostic: find the closest (smallest-t along a→b) walkmesh edge that
// blocks the segment a→b. Mirrors SegmentCrossesWalkmesh's geometry but
// returns the offending edge instead of just the hit point. Returns -1
// when no edge blocks (segment is clear).
//
// Used only for smoothing-pass logging — we want to know WHICH edge
// rejected a candidate skip, so we can tell legitimate corridor walls
// apart from spurious room-mesh seams. Linear cost (same as the
// underlying test); fired at most O(N²) times per ComputePath where N
// is the raw waypoint count (typically <10), so total cost negligible.
int FindBlockingEdge(const acc::engine::WallEdge* walls, int wallCount,
                     const Vector& a, const Vector& b, float& outT) {
    if (!walls || wallCount <= 0) return -1;
    float abx = b.x - a.x;
    float aby = b.y - a.y;
    if (abx * abx + aby * aby < 1e-10f) return -1;

    int   bestIdx = -1;
    float bestT   = 1e30f;
    for (int i = 0; i < wallCount; ++i) {
        const acc::engine::WallEdge& w = walls[i];
        float cdx = w.b.x - w.a.x;
        float cdy = w.b.y - w.a.y;
        float denom = abx * cdy - aby * cdx;
        if (denom > -1e-8f && denom < 1e-8f) continue;
        float dx = w.a.x - a.x;
        float dy = w.a.y - a.y;
        float t  = (dx * cdy - dy * cdx) / denom;
        float u  = (dx * aby - dy * abx) / denom;
        if (t < 0.0f || t > 1.0f) continue;
        if (u < 0.0f || u > 1.0f) continue;
        if (t < bestT) {
            bestT   = t;
            bestIdx = i;
        }
    }
    outT = bestT;
    return bestIdx;
}

// True when a→b crosses no outline of a turn-back zone (turnback_zones.h).
bool ClearOfZones(const std::vector<acc::engine::WallEdge>& zoneWalls,
                  const Vector& a, const Vector& b) {
    Vector hit{};
    return !acc::engine::SegmentCrossesWalkmesh(
        zoneWalls.data(), static_cast<int>(zoneWalls.size()), a, b, hit,
        /*ignoreZ=*/true);
}

// The furniture in the way of one path (furniture_footprints.h): its sides
// and the floor it takes up.
struct Furniture {
    std::vector<acc::engine::WallEdge>           walls;
    std::vector<acc::guidance::furniture::Face>  faces;
};

// Replaces each leg of the way from `start` through `waypoints` that crosses
// a wall by a way over the floor, where there is one. The nav graph knows the
// long way; its ends (from the player to the first node, from the last node
// to the goal) lie where it has no node, and a path file can miss a whole
// room: KOTOR 2's 005EBO has no point in the Ebon Hawk's port dormitory,
// where three boarders are put down. A leg that crosses no wall is led round
// the furniture it crosses or grazes. Returns how many legs still cross a
// wall.
int FloorBlockedLegs(const Vector& start, std::vector<Vector>& waypoints,
                     const acc::engine::WallEdge* walls, int wallCount,
                     const Furniture& furniture) {
    std::vector<acc::engine::WallEdge> everything(walls, walls + wallCount);
    everything.insert(everything.end(), furniture.walls.begin(), furniture.walls.end());
    const int faceCount = static_cast<int>(furniture.faces.size());
    WallSet wallSet{walls, wallCount};   // the zones' outlines among them
    WallSet allSet{everything.data(), static_cast<int>(everything.size()),
                   furniture.faces.data(), faceCount};
    WallSet furnitureSet{furniture.walls.data(), static_cast<int>(furniture.walls.size()),
                         furniture.faces.data(), faceCount};
    const FloorQuery wallQuery      = FloorQueryOver(wallSet);
    const FloorQuery query          = FloorQueryOver(allSet);
    const FloorQuery furnitureQuery = FloorQueryOver(furnitureSet);
    std::vector<Vector> out;
    out.reserve(waypoints.size());
    int blocked = 0;
    Vector from = start;
    for (const Vector& to : waypoints) {
        if (wallQuery.clear(from, to, wallQuery.ctx)) {
            const size_t before = out.size();
            const DWORD  began  = GetTickCount();
            const bool   round  = RoundObstacles(query, furnitureQuery, from, to, out);
            if (!round || out.size() - before > 1) {
                acclog::Write("Pathfind", "Floor: the leg (%.2f,%.2f) -> (%.2f,%.2f) passes "
                              "furniture; %zu leg(s) now%s, searched in %lu ms",
                              from.x, from.y, to.x, to.y, out.size() - before,
                              round ? "" : ", and the floor has no way round some of it",
                              GetTickCount() - began);
            }
            from = to;
            continue;
        }
        const size_t before = out.size();
        const DWORD  began  = GetTickCount();
        const bool   found  = FindFloorRoute(query, from, to, out);
        const unsigned long tookMs = GetTickCount() - began;
        if (found) {
            acclog::Write("Pathfind", "Floor: the leg (%.2f,%.2f) -> (%.2f,%.2f) crosses "
                          "a wall; over the floor in %zu leg(s), searched in %lu ms",
                          from.x, from.y, to.x, to.y, out.size() - before, tookMs);
        } else {
            ++blocked;
            out.push_back(to);
            acclog::Write("Pathfind", "Floor: the leg (%.2f,%.2f) -> (%.2f,%.2f) crosses "
                          "a wall and the floor has no way round, searched in %lu ms",
                          from.x, from.y, to.x, to.y, tookMs);
        }
        from = to;
    }
    waypoints = std::move(out);
    return blocked;
}

// Marks the nodes that links clear of the zones reach from `from`.
void MarkReachable(const acc::engine::navgraph::NavGraphSnapshot& graph,
                   const std::vector<acc::engine::WallEdge>& zoneWalls,
                   int from, bool* reached) {
    const int n = static_cast<int>(graph.nodes.size());
    for (int i = 0; i < n; ++i) reached[i] = false;
    static int s_todo[kMaxNodes];
    int todo = 0;
    reached[from] = true;
    s_todo[todo++] = from;
    while (todo > 0) {
        const int cur = s_todo[--todo];
        int lo = 0, hi = 0;
        acc::engine::navgraph::NeighbourRange(graph, cur, lo, hi);
        for (int e = lo; e < hi; ++e) {
            const int nb = static_cast<int>(graph.conns[e]);
            if (nb < 0 || nb >= n || reached[nb]) continue;
            if (!ClearOfZones(zoneWalls, graph.nodes[cur].pos, graph.nodes[nb].pos)) {
                continue;
            }
            reached[nb] = true;
            s_todo[todo++] = nb;
        }
    }
}

}  // namespace

bool ComputePath(void* area,
                 const Vector& start,
                 const Vector& goal,
                 std::vector<Vector>& outWaypoints,
                 PathFailure* failure) {
    outWaypoints.clear();
    // Every early return below is a map-read failure except the exhausted
    // open set, which overrides this; success resets it to None.
    if (failure) *failure = PathFailure::MapUnreadable;
    if (!area) {
        acclog::Write("Pathfind", "ComputePath: area=null");
        return false;
    }

    acc::engine::navgraph::NavGraphSnapshot graph;
    if (!SnapshotWalkGraph(area, graph)) {
        acclog::Write("Pathfind", "ComputePath: nav graph empty / unreadable");
        return false;
    }

    const int nodeCount  = static_cast<int>(graph.nodes.size());
    const int connsCount = static_cast<int>(graph.conns.size());
    if (nodeCount <= 0) {
        acclog::Write("Pathfind", "ComputePath: no nodes loaded");
        return false;
    }

    acclog::Write("Pathfind", "graph nodes=%d conns=%d "
                  "start=(%.2f,%.2f,%.2f) goal=(%.2f,%.2f,%.2f)",
                  nodeCount, connsCount,
                  start.x, start.y, start.z,
                  goal.x,  goal.y,  goal.z);

    // Degenerate: start within reach of goal (0.5m). Skip the graph search
    // entirely; emit a single-point path so consumers can speak "already
    // at destination" without a special-case.
    if (DistXY(start, goal) < 0.5f) {
        outWaypoints.push_back(goal);
        acclog::Write("Pathfind", "ComputePath: start == goal (single-point path)");
        if (failure) *failure = PathFailure::None;
        return true;
    }

    // Wall cache from spatial::wall_surfaces (built once per area load).
    // Used for anchor-node
    // selection and the smoothing pass below; both degrade gracefully if
    // it isn't ready yet.
    const acc::engine::WallEdge* walls = nullptr;
    int wallCount = 0;
    bool haveWalls = acc::spatial::wall_surfaces::GetCachedWalls(
                         walls, wallCount)
                     && walls != nullptr && wallCount > 0;
    if (!haveWalls) { walls = nullptr; wallCount = 0; }

    // Zones the path stays out of (turnback_zones.h; the deadly triggers that
    // stand now are among them): their outlines stand as walls for the
    // anchors and the smoothing, a link across one is closed, and the goal's
    // anchor is a node the start still reaches. With no zone known nothing
    // below differs.
    acc::guidance::deadly::Refresh(area);
    std::vector<acc::engine::WallEdge> zoneWalls;
    acc::guidance::turnback::AppendWalls(start, goal, zoneWalls);
    const bool haveZones = !zoneWalls.empty();

    // The furniture stands on floor the graph's links and the walls know
    // nothing of: the legs of the finished way are led round it.
    acc::guidance::furniture::Refresh(area);
    Furniture furniture;
    acc::guidance::furniture::InTheWay(start, goal, furniture.walls, furniture.faces);
    std::vector<acc::engine::WallEdge> wallsAndZones;
    if (haveZones) {
        if (haveWalls) wallsAndZones.assign(walls, walls + wallCount);
        wallsAndZones.insert(wallsAndZones.end(), zoneWalls.begin(), zoneWalls.end());
        walls     = wallsAndZones.data();
        wallCount = static_cast<int>(wallsAndZones.size());
    }

    int startNode = FindAnchorNode(graph, walls, wallCount, start, "start");
    static bool s_reached[kMaxNodes];
    if (haveZones && startNode >= 0) {
        MarkReachable(graph, zoneWalls, startNode, s_reached);
    }
    int goalNode  = FindAnchorNode(graph, walls, wallCount, goal,  "goal",
                                   haveZones ? s_reached : nullptr);
    if (startNode < 0 || goalNode < 0) {
        acclog::Write("Pathfind", "ComputePath: nearest-node resolution failed");
        return false;
    }

    // Degenerate: start and goal map to same nav-graph node. Path is just
    // the goal anchor.
    if (startNode == goalNode) {
        if (haveZones && !ClearOfZones(zoneWalls, start, goal)) {
            acclog::Write("Pathfind", "ComputePath: start/goal share node %d "
                          "across a turn-back zone; no path", startNode);
            if (failure) *failure = PathFailure::Unreachable;
            return false;
        }
        outWaypoints.push_back(goal);
        if (haveWalls) FloorBlockedLegs(start, outWaypoints, walls, wallCount, furniture);
        acclog::Write("Pathfind", "ComputePath: start/goal share node %d "
                      "(%zu waypoint(s))", startNode, outWaypoints.size());
        if (failure) *failure = PathFailure::None;
        return true;
    }

    // A* over the static graph. Linear-array open set: kMaxNodes is small
    // enough that scanning for min-f beats heap maintenance. Closed flag
    // is part of the per-node state.
    struct AStarNode {
        float g       = std::numeric_limits<float>::infinity();
        float f       = std::numeric_limits<float>::infinity();
        int   parent  = -1;
        bool  closed  = false;
        bool  open    = false;
    };
    static AStarNode s_state[kMaxNodes];
    for (int i = 0; i < nodeCount; ++i) s_state[i] = AStarNode{};

    s_state[startNode].g    = 0.0f;
    s_state[startNode].f    = DistXY(graph.nodes[startNode].pos,
                                     graph.nodes[goalNode].pos);
    s_state[startNode].open = true;

    int expanded = 0;
    while (true) {
        // Pick the open-set entry with lowest f.
        int   best   = -1;
        float bestF  = std::numeric_limits<float>::infinity();
        for (int i = 0; i < nodeCount; ++i) {
            if (s_state[i].open && s_state[i].f < bestF) {
                bestF = s_state[i].f;
                best  = i;
            }
        }
        if (best < 0) {
            // Undirected graph: an exhausted search means start and goal
            // are on separate islands. They can still share a floor.
            outWaypoints.push_back(goal);
            if (haveWalls &&
                FloorBlockedLegs(start, outWaypoints, walls, wallCount, furniture) == 0) {
                acclog::Write("Pathfind", "ComputePath: open set exhausted "
                              "(expanded=%d); the floor joins the two in %zu leg(s)",
                              expanded, outWaypoints.size());
                if (failure) *failure = PathFailure::None;
                return true;
            }
            outWaypoints.clear();
            acclog::Write("Pathfind", "ComputePath: open set exhausted "
                          "(no path) expanded=%d", expanded);
            if (failure) *failure = PathFailure::Unreachable;
            return false;
        }
        if (best == goalNode) break;  // found

        s_state[best].open   = false;
        s_state[best].closed = true;
        ++expanded;

        int lo = 0, hi = 0;
        acc::engine::navgraph::NeighbourRange(graph, best, lo, hi);
        for (int e = lo; e < hi; ++e) {
            int nb = static_cast<int>(graph.conns[e]);
            if (nb < 0 || nb >= nodeCount) continue;
            if (s_state[nb].closed) continue;
            if (haveZones && !ClearOfZones(zoneWalls, graph.nodes[best].pos,
                                           graph.nodes[nb].pos)) {
                continue;
            }

            float tentativeG = s_state[best].g +
                               DistXY(graph.nodes[best].pos,
                                      graph.nodes[nb].pos);
            if (tentativeG < s_state[nb].g) {
                s_state[nb].parent = best;
                s_state[nb].g      = tentativeG;
                s_state[nb].f      = tentativeG +
                                     DistXY(graph.nodes[nb].pos,
                                            graph.nodes[goalNode].pos);
                s_state[nb].open   = true;
            }
        }

        // Defensive: in a malformed graph the search could loop forever.
        // Bound by 2 × nodeCount.
        if (expanded > 2 * nodeCount) {
            acclog::Write("Pathfind", "ComputePath: aborting after %d expansions "
                          "(probable malformed graph)", expanded);
            return false;
        }
    }

    // Reconstruct path goal → start by following parents, then reverse.
    int   chain[kMaxNodes];
    int   len = 0;
    int   cur = goalNode;
    while (cur >= 0 && len < kMaxNodes) {
        chain[len++] = cur;
        if (cur == startNode) break;
        cur = s_state[cur].parent;
    }
    if (len == 0 || chain[len - 1] != startNode) {
        acclog::Write("Pathfind", "ComputePath: parent chain broken "
                      "(len=%d last=%d expected start=%d)",
                      len, len ? chain[len - 1] : -1, startNode);
        return false;
    }

    outWaypoints.reserve(len + 1);
    for (int i = len - 1; i >= 0; --i) {
        outWaypoints.push_back(graph.nodes[chain[i]].pos);
    }
    // Append the original goal as the terminal anchor — the last
    // path_point is `goalNode` (closest node to goal), but the user
    // actually wants to end up AT goal, not at the nearest nav node.
    outWaypoints.push_back(goal);

    acclog::Write("Pathfind", "ComputePath: solved len=%d expanded=%d "
                  "startNode=%d goalNode=%d (raw waypoints incl. goal=%zu)",
                  len, expanded, startNode, goalNode, outWaypoints.size());

    // String-pull pass with `start` (player position) as the implicit
    // anchor. The raw A* output is `[nearestNodeToStart, ..., goal]`,
    // which means the first waypoint is the closest *graph* node —
    // which can sit behind / sideways of the player when the player is
    // mid-corridor between two nav-graph nodes. Walking the path triples
    // (anchor, B, C) and dropping B whenever anchor→C is walkmesh-clear
    // eliminates that backwards-first-hop case (and any other redundant
    // graph-node bounce along the route).
    //
    // Anchor is the player's current position, not outWaypoints[0]: that
    // is exactly the asymmetry that motivates the pass. We do NOT prepend
    // `start` to the output — the consumer already knows where the player
    // is; the path is "where to go from here", not "current position +
    // where to go".
    //
    // Wall cache fetched above; if it isn't ready yet (rare — would mean
    // smoothing requested before the wall cache was built after area
    // enter), skip smoothing and return the raw path.
    if (haveWalls && outWaypoints.size() >= 2) {
        acclog::Write("Pathfind", "Smooth: begin anchor=(%.2f,%.2f) "
                      "wallCount=%d raw=%zu",
                      start.x, start.y, wallCount, outWaypoints.size());
        std::vector<Vector> smoothed;
        smoothed.reserve(outWaypoints.size());
        Vector anchor = start;
        size_t i = 0;
        const size_t n = outWaypoints.size();
        while (i < n) {
            // Extend anchor → outWaypoints[j] as far as LOS allows.
            // bestJ tracks the farthest still-clear index from anchor.
            size_t bestJ = i;
            for (size_t j = i; j < n; ++j) {
                Vector hit{};
                // Pure 2D: nav-graph nodes are 2D (PathPoint has no height
                // field), so the segment endpoints carry no trustworthy z.
                // A 2D test fails safe here — it can only over-block (keep a
                // redundant waypoint), never cut through a real wall.
                bool blocked = acc::engine::SegmentCrossesWalkmesh(
                    walls, wallCount, anchor, outWaypoints[j], hit,
                    /*ignoreZ=*/true);
                if (blocked) {
                    // Diagnostic: log the specific edge that rejected this
                    // skip. We want to spot spurious room-mesh seams (edges
                    // sitting at the middle of an open corridor) vs.
                    // legitimate walls.
                    float blockT = 0.0f;
                    int   eIdx   = FindBlockingEdge(walls, wallCount,
                                                    anchor,
                                                    outWaypoints[j],
                                                    blockT);
                    if (eIdx >= 0) {
                        const acc::engine::WallEdge& e = walls[eIdx];
                        acclog::Write("Pathfind",
                            "Smooth: BLOCK anchor=(%.2f,%.2f) -> wp[%zu]"
                            "=(%.2f,%.2f) at t=%.3f hit~(%.2f,%.2f) "
                            "edge#%d a=(%.2f,%.2f) b=(%.2f,%.2f) "
                            "room=%d mat=%d",
                            anchor.x, anchor.y, j,
                            outWaypoints[j].x, outWaypoints[j].y,
                            blockT, hit.x, hit.y,
                            eIdx, e.a.x, e.a.y, e.b.x, e.b.y,
                            e.room_id, e.material_id);
                    } else {
                        acclog::Write("Pathfind",
                            "Smooth: BLOCK anchor=(%.2f,%.2f) -> wp[%zu]"
                            "=(%.2f,%.2f) hit~(%.2f,%.2f) (no edge "
                            "resolved — mismatch with primary test?)",
                            anchor.x, anchor.y, j,
                            outWaypoints[j].x, outWaypoints[j].y,
                            hit.x, hit.y);
                    }
                    break;
                }
                acclog::Write("Pathfind",
                    "Smooth: CLEAR anchor=(%.2f,%.2f) -> wp[%zu]"
                    "=(%.2f,%.2f)",
                    anchor.x, anchor.y, j,
                    outWaypoints[j].x, outWaypoints[j].y);
                bestJ = j;
            }
            if (bestJ == i) {
                // Even outWaypoints[i] is blocked from anchor — keep it
                // and advance. This shouldn't normally happen because A*
                // already routed through walkable graph nodes; if it does,
                // our wall-cache geometry disagrees with the engine's nav
                // graph for that segment, and we'd rather keep the engine-
                // approved node than drop it on a possibly-wrong test.
                acclog::Write("Pathfind",
                    "Smooth: KEEP wp[%zu]=(%.2f,%.2f) (first-step blocked)",
                    i, outWaypoints[i].x, outWaypoints[i].y);
                smoothed.push_back(outWaypoints[i]);
                anchor = outWaypoints[i];
                ++i;
            } else {
                acclog::Write("Pathfind",
                    "Smooth: ADVANCE to wp[%zu]=(%.2f,%.2f) "
                    "(skipped %zu intermediate)",
                    bestJ, outWaypoints[bestJ].x, outWaypoints[bestJ].y,
                    bestJ - i);
                smoothed.push_back(outWaypoints[bestJ]);
                anchor = outWaypoints[bestJ];
                i = bestJ + 1;
            }
        }
        acclog::Write("Pathfind", "ComputePath: smoothed %zu -> %zu waypoints",
                      outWaypoints.size(), smoothed.size());
        outWaypoints = std::move(smoothed);
    } else if (!haveWalls) {
        acclog::Write("Pathfind", "ComputePath: wall cache unavailable "
                      "(walls=%p count=%d) — skipping smoothing",
                      walls, wallCount);
    }

    // What the smoothing had to keep although it crosses a wall goes over the
    // floor, and every other leg round the furniture.
    if (haveWalls) FloorBlockedLegs(start, outWaypoints, walls, wallCount, furniture);

    // A way round a zone that still crosses one (an anchor with no clear
    // node, no walls to smooth against) is no way round.
    if (haveZones) {
        Vector from = start;
        for (const Vector& to : outWaypoints) {
            if (!ClearOfZones(zoneWalls, from, to)) {
                acclog::Write("Pathfind", "ComputePath: the leg (%.2f,%.2f) -> "
                              "(%.2f,%.2f) crosses a turn-back zone; no path",
                              from.x, from.y, to.x, to.y);
                outWaypoints.clear();
                if (failure) *failure = PathFailure::Unreachable;
                return false;
            }
            from = to;
        }
    }

    if (failure) *failure = PathFailure::None;
    return true;
}

}  // namespace acc::guidance
