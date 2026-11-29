// floor_route: a way over the floor where the nav graph has no node.

#include <algorithm>
#include <vector>

#include "doctest.h"
#include "floor_route.h"

using acc::guidance::FindFloorRoute;
using acc::guidance::FloorQuery;

namespace {

struct Rect { float x0, y0, x1, y1; };
struct Wall { Vector a, b; };

// A floor of rectangles and walls of segments.
struct World {
    std::vector<Rect> floor;
    std::vector<Wall> walls;
};

bool FloorUnder(const Vector& p, void* ctx) {
    for (const Rect& r : static_cast<World*>(ctx)->floor) {
        if (p.x >= r.x0 && p.x <= r.x1 && p.y >= r.y0 && p.y <= r.y1) return true;
    }
    return false;
}

// Touching a wall counts as crossing it, as in SegmentCrossesWalkmesh.
bool NoWallBetween(const Vector& a, const Vector& b, void* ctx) {
    for (const Wall& w : static_cast<World*>(ctx)->walls) {
        const float abx = b.x - a.x, aby = b.y - a.y;
        const float cdx = w.b.x - w.a.x, cdy = w.b.y - w.a.y;
        const float denom = abx * cdy - aby * cdx;
        const float dx = w.a.x - a.x, dy = w.a.y - a.y;
        if (denom > -1e-8f && denom < 1e-8f) {
            // Parallel: running along the wall itself is crossing it too.
            const float off = dx * cdy - dy * cdx;
            if (off < -1e-6f || off > 1e-6f) continue;
            const float len2 = cdx * cdx + cdy * cdy;
            const float ta = -(dx * cdx + dy * cdy) / len2;
            const float tb = ta + (abx * cdx + aby * cdy) / len2;
            if ((std::max)(ta, tb) >= 0.0f && (std::min)(ta, tb) <= 1.0f) return false;
            continue;
        }
        const float t = (dx * cdy - dy * cdx) / denom;
        const float u = (dx * aby - dy * abx) / denom;
        if (t >= 0.0f && t <= 1.0f && u >= 0.0f && u <= 1.0f) return false;
    }
    return true;
}

FloorQuery Ask(World& world) { return FloorQuery{FloorUnder, NoWallBetween, &world}; }

// Every leg of the way lies on the floor at both ends and crosses no wall.
void CheckWalkable(World& world, const Vector& from, const std::vector<Vector>& way) {
    Vector at = from;
    for (const Vector& next : way) {
        CHECK(FloorUnder(next, &world));
        CHECK(NoWallBetween(at, next, &world));
        at = next;
    }
}

// Two rooms of ten metres side by side, a wall between them with a door of
// two metres at y 4 to 6.
World TwoRooms() {
    World w;
    w.floor = {Rect{0, 0, 20, 10}};
    w.walls = {Wall{Vector{10, 0, 0}, Vector{10, 4, 0}}, Wall{Vector{10, 6, 0}, Vector{10, 10, 0}}};
    return w;
}

}  // namespace

TEST_CASE("Open floor between the ends is one straight leg") {
    World world = TwoRooms();
    std::vector<Vector> way;
    REQUIRE(FindFloorRoute(Ask(world), Vector{2, 5, 0}, Vector{18, 5, 0}, way));
    REQUIRE(way.size() == 1);
    CHECK(way[0].x == doctest::Approx(18.0f));
}

TEST_CASE("A wall between the ends is passed through its door") {
    World world = TwoRooms();
    const Vector from{2, 1, 0}, to{18, 1, 3};
    std::vector<Vector> way;
    REQUIRE(FindFloorRoute(Ask(world), from, to, way));
    REQUIRE(way.size() >= 2);
    CHECK(way.back().x == doctest::Approx(18.0f));
    CHECK(way.back().y == doctest::Approx(1.0f));
    CHECK(way.back().z == doctest::Approx(3.0f));   // the end is the caller's point
    CheckWalkable(world, from, way);
    // Shoulder room: no corner of the way sits within 0.45 m of the door
    // posts. The engine starts no walk to a point that near a wall.
    for (const Vector& p : way) {
        if (p.x > 9.5f && p.x < 10.5f) {
            CHECK(p.y > 4.45f);
            CHECK(p.y < 5.55f);
        }
    }
}

TEST_CASE("A room that is walled off has no way in, and the output stays as it was") {
    World world;
    world.floor = {Rect{0, 0, 20, 10}};
    world.walls = {Wall{Vector{10, -1, 0}, Vector{10, 11, 0}}};
    std::vector<Vector> way = {Vector{7, 7, 7}};
    CHECK_FALSE(FindFloorRoute(Ask(world), Vector{2, 1, 0}, Vector{18, 1, 0}, way));
    CHECK(way.size() == 1);
}

TEST_CASE("An end off the floor has no way to it") {
    World world = TwoRooms();
    std::vector<Vector> way;
    CHECK_FALSE(FindFloorRoute(Ask(world), Vector{2, 1, 0}, Vector{18, 14, 0}, way));
    CHECK(way.empty());
}

TEST_CASE("Ends too far apart are not searched") {
    World world;
    world.floor = {Rect{0, 0, 200, 10}};
    world.walls = {Wall{Vector{100, 0, 0}, Vector{100, 9, 0}}};
    std::vector<Vector> way;
    CHECK_FALSE(FindFloorRoute(Ask(world), Vector{2, 1, 0}, Vector{190, 1, 0}, way));
}

TEST_CASE("A corridor that turns into a side room is followed round the corner") {
    // The shape of the Ebon Hawk's way into the port dormitory: a corridor
    // running west, a doorway north at its end, the room beyond.
    World world;
    world.floor = {Rect{22, 41, 38, 43},      // corridor, 2 m wide
                   Rect{22, 43, 24, 46},      // doorway, 2 m wide
                   Rect{20, 46, 26, 51}};     // dormitory
    world.walls = {Wall{Vector{24, 43, 0}, Vector{38, 43, 0}},   // corridor north wall
                   Wall{Vector{22, 41, 0}, Vector{38, 41, 0}},   // corridor south wall
                   Wall{Vector{22, 41, 0}, Vector{22, 46, 0}},   // west side up to the room
                   Wall{Vector{24, 43, 0}, Vector{24, 46, 0}},   // doorway east side
                   Wall{Vector{20, 46, 0}, Vector{22, 46, 0}},   // room south wall, west part
                   Wall{Vector{24, 46, 0}, Vector{26, 46, 0}}};  // room south wall, east part
    const Vector from{36.6f, 41.9f, 1.8f}, to{22.9f, 47.5f, 1.8f};
    std::vector<Vector> way;
    REQUIRE(FindFloorRoute(Ask(world), from, to, way));
    CheckWalkable(world, from, way);
    CHECK(way.back().x == doctest::Approx(22.9f));
    CHECK(way.back().y == doctest::Approx(47.5f));
    CHECK(way.size() <= 4);     // corners, not every cell
}
