// floor_graph: a nav graph over the floor of an area without path points.

#include <cmath>
#include <vector>

#include "doctest.h"
#include "floor_graph.h"
#include "floor_world.h"

using acc::guidance::BuildFloorGraph;
using acc::guidance::FloorBounds;
using acc::guidance::FloorGraph;
using acc::guidance::Standable;
using acc::guidance::WideClear;
using floor_world::Ask;
using floor_world::Rect;
using floor_world::Wall;
using floor_world::World;

namespace {

// Walls along a closed outline.
void WallOff(World& w, const std::vector<Vector>& outline) {
    for (size_t i = 0; i < outline.size(); ++i) {
        w.walls.push_back(Wall{outline[i], outline[(i + 1) % outline.size()]});
    }
}

// Every node is a spot to stand on and every edge a straight walk.
void CheckWalkable(World& world, const FloorGraph& g) {
    for (const Vector& n : g.nodes) CHECK(Standable(Ask(world), n));
    for (const auto& e : g.edges) {
        CHECK(e.first < e.second);
        CHECK(WideClear(Ask(world), g.nodes[e.first], g.nodes[e.second]));
    }
}

int NodeNearest(const FloorGraph& g, float x, float y) {
    int best = -1;
    float bestD = 1e9f;
    for (int i = 0; i < static_cast<int>(g.nodes.size()); ++i) {
        const float d = std::hypot(g.nodes[i].x - x, g.nodes[i].y - y);
        if (d < bestD) { bestD = d; best = i; }
    }
    return best;
}

// The nodes reached from `from` over the edges.
std::vector<char> ReachedFrom(const FloorGraph& g, int from) {
    std::vector<char> seen(g.nodes.size(), 0);
    std::vector<int> todo{from};
    seen[from] = 1;
    while (!todo.empty()) {
        const int at = todo.back();
        todo.pop_back();
        for (const auto& e : g.edges) {
            const int other = e.first == at ? e.second : e.second == at ? e.first : -1;
            if (other >= 0 && !seen[other]) { seen[other] = 1; todo.push_back(other); }
        }
    }
    return seen;
}

bool AllReached(const FloorGraph& g) {
    for (char c : ReachedFrom(g, 0)) if (!c) return false;
    return true;
}

}  // namespace

TEST_CASE("floor_graph: an open hall is one network of standable nodes") {
    World w;
    w.floor = {Rect{0, 0, 20, 10}};
    WallOff(w, {Vector{0, 0, 0}, Vector{20, 0, 0}, Vector{20, 10, 0}, Vector{0, 10, 0}});

    const FloorGraph g = BuildFloorGraph(Ask(w), FloorBounds{0, 0, 20, 10}, 400);
    CHECK(g.cellM == doctest::Approx(3.0f));
    CHECK(g.nodes.size() == 7 * 4);   // a node in every cell of three metres
    CheckWalkable(w, g);
    CHECK(AllReached(g));
}

TEST_CASE("floor_graph: a corridor of two metres with a corner is walked end to end") {
    // Thirty metres east at y 0.3 to 2.3, then twenty north at x 27.7 to
    // 29.7: neither leg lies on the grid's lines.
    World w;
    w.floor = {Rect{0, 0.3f, 29.7f, 2.3f}, Rect{27.7f, 0.3f, 29.7f, 20}};
    WallOff(w, {Vector{0, 0.3f, 0}, Vector{29.7f, 0.3f, 0}, Vector{29.7f, 20, 0},
                Vector{27.7f, 20, 0}, Vector{27.7f, 2.3f, 0}, Vector{0, 2.3f, 0}});

    const FloorGraph g = BuildFloorGraph(Ask(w), FloorBounds{0, 0.3f, 29.7f, 20}, 400);
    CheckWalkable(w, g);
    const int west = NodeNearest(g, 1, 1.3f), north = NodeNearest(g, 28.7f, 19);
    REQUIRE(west >= 0);
    CHECK(g.nodes[west].x < 3);
    CHECK(g.nodes[north].y > 17);
    CHECK(ReachedFrom(g, west)[north]);
}

TEST_CASE("floor_graph: no edge crosses a wall, so two closed rooms stay apart") {
    World w;
    w.floor = {Rect{0, 0, 20, 10}};
    WallOff(w, {Vector{0, 0, 0}, Vector{20, 0, 0}, Vector{20, 10, 0}, Vector{0, 10, 0}});
    w.walls.push_back(Wall{Vector{10, 0, 0}, Vector{10, 10, 0}});

    const FloorGraph g = BuildFloorGraph(Ask(w), FloorBounds{0, 0, 20, 10}, 400);
    CheckWalkable(w, g);
    const std::vector<char> west = ReachedFrom(g, NodeNearest(g, 2, 5));
    for (size_t i = 0; i < g.nodes.size(); ++i) CHECK((west[i] != 0) == (g.nodes[i].x < 10));
}

TEST_CASE("floor_graph: a wide floor is laid with wider cells to stay within the node limit") {
    World w;
    w.floor = {Rect{0, 0, 100, 100}};
    WallOff(w, {Vector{0, 0, 0}, Vector{100, 0, 0}, Vector{100, 100, 0}, Vector{0, 100, 0}});

    const FloorGraph g = BuildFloorGraph(Ask(w), FloorBounds{0, 0, 100, 100}, 50);
    CHECK(g.nodes.size() <= 50);
    CHECK(g.nodes.size() >= 25);
    CHECK(g.cellM > 3.0f);
    CheckWalkable(w, g);
    CHECK(AllReached(g));
}

TEST_CASE("floor_graph: no floor, or no box to lay the grid over, gives no graph") {
    World w;
    CHECK(BuildFloorGraph(Ask(w), FloorBounds{0, 0, 20, 10}, 400).nodes.empty());
    w.floor = {Rect{0, 0, 20, 10}};
    CHECK(BuildFloorGraph(Ask(w), FloorBounds{0, 0, 0, 10}, 400).nodes.empty());
    CHECK(BuildFloorGraph(Ask(w), FloorBounds{0, 0, 20, 10}, 0).nodes.empty());
}
