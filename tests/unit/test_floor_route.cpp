// floor_route: a way over the floor where the nav graph has no node.

#include <vector>

#include "doctest.h"
#include "floor_route.h"
#include "floor_world.h"

using acc::guidance::FindFloorRoute;
using acc::guidance::RoundObstacles;
using acc::guidance::WideClear;
using floor_world::Ask;
using floor_world::FloorUnder;
using floor_world::NoWallBetween;
using floor_world::Rect;
using floor_world::Wall;
using floor_world::World;

namespace {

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

// Walls along the outline; with `solid` the floor inside it counts as none,
// as under a piece of furniture.
void AddOutline(World& w, const std::vector<Vector>& corners, bool solid) {
    for (size_t i = 0; i < corners.size(); ++i) {
        w.walls.push_back(Wall{corners[i], corners[(i + 1) % corners.size()]});
    }
    if (solid) w.solids.push_back(corners);
}

void AddBox(World& w, float x0, float y0, float x1, float y1) {
    AddOutline(w, {Vector{x0, y0, 0}, Vector{x1, y0, 0}, Vector{x1, y1, 0}, Vector{x0, y1, 0}},
               /*solid=*/true);
}

// The north end of the hangar of KOTOR 2's 232tel: open floor, and the six
// crates that stand across the mouth of the corridor to the control room (the
// bounds of their collision meshes), with a gap of 2.3 m at x 67.3 to 69.5.
World HangarCrates() {
    World w;
    w.floor = {Rect{50, 85, 85, 130}};
    AddBox(w, 65.50f, 117.64f, 67.26f, 119.20f);
    AddBox(w, 65.34f, 116.27f, 66.88f, 117.56f);
    AddBox(w, 70.20f, 116.22f, 72.16f, 118.23f);
    AddBox(w, 69.53f, 118.07f, 71.17f, 119.48f);
    AddBox(w, 63.44f, 116.00f, 65.20f, 117.55f);
    AddBox(w, 61.66f, 116.33f, 63.36f, 117.82f);
    return w;
}

// The middle of that hangar: the shuttle (the outline of its collision mesh,
// 15 m by 17 m) and, with `ramp`, the script zone at the foot of its ramp,
// which opens the shuttle's conversation on whoever steps into it: a zone is
// an outline to stay out of, with floor inside.
World HangarShuttle(bool ramp) {
    World w;
    w.floor = {Rect{46, 80, 86, 116}};
    AddOutline(w, {Vector{63.7f, 96.5f, 0}, Vector{68.6f, 90.5f, 0}, Vector{73.5f, 89.0f, 0},
                   Vector{76.0f, 91.0f, 0}, Vector{75.6f, 96.2f, 0}, Vector{70.8f, 102.2f, 0},
                   Vector{63.3f, 106.4f, 0}, Vector{61.3f, 104.8f, 0}}, /*solid=*/true);
    if (ramp) {
        AddOutline(w, {Vector{68.3f, 88.8f, 0}, Vector{72.5f, 83.7f, 0}, Vector{80.7f, 89.9f, 0},
                       Vector{76.6f, 95.5f, 0}}, /*solid=*/false);
    }
    return w;
}

float PointToSegment(const Vector& p, const Vector& a, const Vector& b) {
    const float dx = b.x - a.x, dy = b.y - a.y;
    const float len2 = dx * dx + dy * dy;
    float t = len2 > 0.0f ? ((p.x - a.x) * dx + (p.y - a.y) * dy) / len2 : 0.0f;
    t = (std::max)(0.0f, (std::min)(1.0f, t));
    return std::hypot(p.x - a.x - t * dx, p.y - a.y - t * dy);
}

// How near the leg from a to b comes to a wall of the world; 0 when it
// crosses one.
float Clearance(World& w, const Vector& a, const Vector& b) {
    if (!NoWallBetween(a, b, &w)) return 0.0f;
    float nearest = 1e9f;
    for (const Wall& wall : w.walls) {
        nearest = (std::min)({nearest, PointToSegment(a, wall.a, wall.b),
                              PointToSegment(b, wall.a, wall.b), PointToSegment(wall.a, a, b),
                              PointToSegment(wall.b, a, b)});
    }
    return nearest;
}

// Every leg of the way keeps off the crates by more than the game asks: it
// started no walk 0.27 m from one and did at 0.36 m. The search stands only
// where a ring of half a metre is free, which lets a corner come to 0.46 m.
// With `startsBeside` the first leg only has to cross none: it leaves a spot
// that stands nearer a crate than that.
void CheckKeepsOff(World& crates, const Vector& from, const std::vector<Vector>& way,
                   bool startsBeside = false) {
    Vector at = from;
    for (size_t i = 0; i < way.size(); ++i) {
        if (i == 0 && startsBeside) {
            CHECK(NoWallBetween(at, way[i], &crates));
        } else {
            CHECK(Clearance(crates, at, way[i]) > 0.4f);
        }
        at = way[i];
    }
}

}  // namespace

TEST_CASE("A leg that keeps off the furniture stays one leg") {
    World crates = HangarCrates();
    const Vector from{68.4f, 114.5f, 6.9f}, to{68.4f, 121.5f, 6.9f};   // the walk the game made
    std::vector<Vector> way;
    CHECK(RoundObstacles(Ask(crates), Ask(crates), from, to, way));
    REQUIRE(way.size() == 1);
    CHECK(way[0].y == doctest::Approx(121.5f));
}

TEST_CASE("A leg that grazes a crate goes through the middle of the gap") {
    World crates = HangarCrates();
    // The hop the game would not start: 0.25 m from the crate west of the gap.
    const Vector from{66.9f, 115.6f, 6.9f}, to{68.49f, 119.92f, 6.9f};
    REQUIRE_FALSE(WideClear(Ask(crates), from, to));
    std::vector<Vector> way;
    CHECK(RoundObstacles(Ask(crates), Ask(crates), from, to, way));
    REQUIRE(way.size() >= 2);
    CHECK(way.back().x == doctest::Approx(68.49f));
    CHECK(way.back().y == doctest::Approx(119.92f));
    // The start stands 0.67 m from the corner of a crate.
    CheckKeepsOff(crates, from, way, /*startsBeside=*/true);
}

TEST_CASE("A long leg is left as it is but for the stretch by the crates") {
    World crates = HangarCrates();
    const Vector from{55.4f, 90.5f, 6.9f}, to{68.49f, 119.92f, 6.9f};   // 32 m across the hangar
    std::vector<Vector> way;
    CHECK(RoundObstacles(Ask(crates), Ask(crates), from, to, way));
    REQUIRE(way.size() >= 3);
    CHECK(way.back().y == doctest::Approx(119.92f));
    CheckKeepsOff(crates, from, way);
    // The first corner lies on the leg itself, where the way leaves it.
    const float t = (way[0].y - from.y) / (to.y - from.y);
    CHECK(way[0].x == doctest::Approx(from.x + (to.x - from.x) * t).epsilon(0.001));
    CHECK(way[0].y > 110.0f);
}

TEST_CASE("A leg straight through a crate goes round it") {
    World crates = HangarCrates();
    const Vector from{66.4f, 113.0f, 6.9f}, to{66.4f, 122.0f, 6.9f};
    std::vector<Vector> way;
    CHECK(RoundObstacles(Ask(crates), Ask(crates), from, to, way));
    CHECK(way.back().y == doctest::Approx(122.0f));
    CheckKeepsOff(crates, from, way);
}

TEST_CASE("A crate with no way round leaves the leg straight and says so") {
    // A corridor two metres wide with a crate across all of it.
    World all;
    all.floor = {Rect{0, 0, 2, 20}};
    all.walls = {Wall{Vector{0, 0, 0}, Vector{0, 20, 0}}, Wall{Vector{2, 0, 0}, Vector{2, 20, 0}}};
    World crate;
    crate.floor = all.floor;
    AddBox(crate, 0.0f, 9.0f, 2.0f, 11.0f);
    AddBox(all, 0.0f, 9.0f, 2.0f, 11.0f);
    std::vector<Vector> way;
    CHECK_FALSE(RoundObstacles(Ask(all), Ask(crate), Vector{1, 2, 0}, Vector{1, 18, 0}, way));
    REQUIRE(way.size() == 1);
    CHECK(way[0].y == doctest::Approx(18.0f));
}

TEST_CASE("A leg through a thing as large as a shuttle goes round it") {
    World shuttle = HangarShuttle(/*ramp=*/false);
    // The link the nav graph's bridge laid across the hangar of 232tel.
    const Vector from{82.4f, 89.9f, 6.9f}, to{47.7f, 97.2f, 6.9f};
    std::vector<Vector> way;
    CHECK(RoundObstacles(Ask(shuttle), Ask(shuttle), from, to, way));
    REQUIRE(way.size() >= 3);
    CHECK(way.back().x == doctest::Approx(47.7f));
    CheckKeepsOff(shuttle, from, way);
}

TEST_CASE("A wall across the leg with the only way round far off is found by a wider look") {
    // The ramp's zone stands as a wall, the shuttle behind it: the way round
    // the two lies 13 m to the side of the straight leg.
    World hangar = HangarShuttle(/*ramp=*/true);
    const Vector from{82.4f, 89.9f, 6.9f}, to{47.7f, 97.2f, 6.9f};
    std::vector<Vector> way;
    REQUIRE(FindFloorRoute(Ask(hangar), from, to, way));
    CHECK(way.back().x == doctest::Approx(47.7f));
    CheckWalkable(hangar, from, way);
    CheckKeepsOff(hangar, from, way, /*startsBeside=*/true);
}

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
