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

    const FloorGraph g = BuildFloorGraph(Ask(w), Ask(w), FloorBounds{0, 0, 20, 10}, 400, {});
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

    const FloorGraph g = BuildFloorGraph(Ask(w), Ask(w), FloorBounds{0, 0.3f, 29.7f, 20}, 400, {});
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

    const FloorGraph g = BuildFloorGraph(Ask(w), Ask(w), FloorBounds{0, 0, 20, 10}, 400, {});
    CheckWalkable(w, g);
    const std::vector<char> west = ReachedFrom(g, NodeNearest(g, 2, 5));
    for (size_t i = 0; i < g.nodes.size(); ++i) CHECK((west[i] != 0) == (g.nodes[i].x < 10));
}

TEST_CASE("floor_graph: a wide floor is laid with wider cells to stay within the node limit") {
    World w;
    w.floor = {Rect{0, 0, 100, 100}};
    WallOff(w, {Vector{0, 0, 0}, Vector{100, 0, 0}, Vector{100, 100, 0}, Vector{0, 100, 0}});

    const FloorGraph g = BuildFloorGraph(Ask(w), Ask(w), FloorBounds{0, 0, 100, 100}, 50, {});
    CHECK(g.nodes.size() <= 50);
    CHECK(g.nodes.size() >= 25);
    CHECK(g.cellM > 3.0f);
    CheckWalkable(w, g);
    CHECK(AllReached(g));
}

namespace {

// Two rooms of ten metres side by side behind one outline, a wall between
// them at x 10 with a doorway of two metres at y 4 to 6. `eastFloor` false
// leaves the east room out: the door then leads off the floor.
World TwoRooms(bool eastFloor = true) {
    World w;
    w.floor = {Rect{0, 0, eastFloor ? 20.0f : 10.0f, 10}};
    WallOff(w, {Vector{0, 0, 0}, Vector{20, 0, 0}, Vector{20, 10, 0}, Vector{0, 10, 0}});
    w.walls.push_back(Wall{Vector{10, 0, 0}, Vector{10, 4, 0}});
    w.walls.push_back(Wall{Vector{10, 6, 0}, Vector{10, 10, 0}});
    return w;
}

const acc::guidance::Doorway kDoor{Vector{10, 5, 0}, 1.0f, 0.0f, 1.1f};

// The same floor with the doorway closed by an outline round the door and
// the outline's diameters.
World Shut(World w) {
    static const float kRound[8][2] = {{1.0f, 0.0f},  {0.707f, 0.707f},  {0.0f, 1.0f},
                                       {-0.707f, 0.707f}, {-1.0f, 0.0f}, {-0.707f, -0.707f},
                                       {0.0f, -1.0f}, {0.707f, -0.707f}};
    std::vector<Vector> outline;
    for (const auto& d : kRound) {
        outline.push_back(Vector{kDoor.at.x + d[0] * kDoor.closedM,
                                 kDoor.at.y + d[1] * kDoor.closedM, 0});
    }
    WallOff(w, outline);
    for (int k = 0; k < 4; ++k) w.walls.push_back(Wall{outline[k], outline[k + 4]});
    return w;
}

}  // namespace

TEST_CASE("floor_graph: a door is crossed by one edge through its middle") {
    World open = TwoRooms();
    World shut = Shut(open);

    const FloorGraph g =
        BuildFloorGraph(Ask(shut), Ask(open), FloorBounds{0, 0, 20, 10}, 400, {kDoor});
    int crossings = 0;
    for (const auto& e : g.edges) {
        const Vector& a = g.nodes[e.first];
        const Vector& b = g.nodes[e.second];
        if ((a.x < 10) == (b.x < 10)) continue;
        ++crossings;
        CHECK(a.y == doctest::Approx(5.0f));
        CHECK(b.y == doctest::Approx(5.0f));
        CHECK(std::fabs(a.x - 10) == doctest::Approx(1.85f));
        CHECK(std::fabs(b.x - 10) == doctest::Approx(1.85f));
    }
    CHECK(crossings == 1);
    CHECK(AllReached(g));
}

TEST_CASE("floor_graph: a door with floor on one side only gets no crossing") {
    World open = TwoRooms(/*eastFloor=*/false);
    World shut = Shut(open);

    const FloorGraph without =
        BuildFloorGraph(Ask(shut), Ask(open), FloorBounds{0, 0, 20, 10}, 400, {});
    const FloorGraph with =
        BuildFloorGraph(Ask(shut), Ask(open), FloorBounds{0, 0, 20, 10}, 400, {kDoor});
    CHECK(with.nodes.size() == without.nodes.size());
    CHECK(with.edges.size() == without.edges.size());
}

TEST_CASE("floor_graph: no floor, or no box to lay the grid over, gives no graph") {
    World w;
    CHECK(BuildFloorGraph(Ask(w), Ask(w), FloorBounds{0, 0, 20, 10}, 400, {}).nodes.empty());
    w.floor = {Rect{0, 0, 20, 10}};
    CHECK(BuildFloorGraph(Ask(w), Ask(w), FloorBounds{0, 0, 0, 10}, 400, {}).nodes.empty());
    CHECK(BuildFloorGraph(Ask(w), Ask(w), FloorBounds{0, 0, 20, 10}, 0, {}).nodes.empty());
}
