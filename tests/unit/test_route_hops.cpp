// route_hops: cutting a hop of a route walk in two, and when a hop is done.

#include "doctest.h"
#include "floor_world.h"
#include "route_hops.h"

using acc::guidance::HalveHop;
using acc::guidance::HopDone;
using doctest::Approx;
using floor_world::Ask;
using floor_world::Rect;
using floor_world::Wall;
using floor_world::World;

namespace {

// Two rooms side by side, a wall between them at x 10 with a doorway from
// y `doorFrom` to y 6.
World Doorway(float doorFrom) {
    World w;
    w.floor = {Rect{0, 0, 20, 10}};
    w.walls = {Wall{Vector{10, 0, 0}, Vector{10, doorFrom, 0}},
               Wall{Vector{10, 6, 0}, Vector{10, 10, 0}}};
    return w;
}

}  // namespace

TEST_CASE("A hop is done near its point when the next leg is as open from there") {
    World world = Doorway(4.0f);
    // The corner stands before the doorway, 0.6 m from its south post; the
    // next leg runs east through it.
    const Vector route[2] = {Vector{9.8f, 4.6f, 0}, Vector{14, 4.6f, 0}};
    CHECK(HopDone(route, 2, 0, Vector{9.4f, 4.6f, 0}, 0.6f, Ask(world)));        // on the leg
    CHECK_FALSE(HopDone(route, 2, 0, Vector{9.8f, 4.2f, 0}, 0.6f, Ask(world)));  // beside the post
    CHECK(HopDone(route, 2, 0, Vector{9.8f, 4.6f, 0}, 0.6f, Ask(world)));        // at the point
}

TEST_CASE("A hop is not done further from its point than the walk counts as near") {
    World world = Doorway(4.0f);
    const Vector route[2] = {Vector{9.8f, 4.6f, 0}, Vector{14, 4.6f, 0}};
    CHECK_FALSE(HopDone(route, 2, 0, Vector{9.0f, 4.6f, 0}, 0.6f, Ask(world)));
}

TEST_CASE("The last hop is done near its point, whatever stands beyond it") {
    World world = Doorway(4.0f);
    const Vector route[2] = {Vector{5, 5, 0}, Vector{9.8f, 4.2f, 0}};
    CHECK(HopDone(route, 2, 1, Vector{9.6f, 4.1f, 0}, 0.6f, Ask(world)));
}

TEST_CASE("A leg planned through a gap narrower than a creature asks only its line") {
    World world = Doorway(5.2f);   // 0.8 m between the posts
    const Vector route[2] = {Vector{9.4f, 5.6f, 0}, Vector{12, 5.6f, 0}};
    CHECK(HopDone(route, 2, 0, Vector{9.0f, 5.5f, 0}, 0.6f, Ask(world)));         // line clear
    CHECK_FALSE(HopDone(route, 2, 0, Vector{9.4f, 5.05f, 0}, 0.6f, Ask(world)));  // line on the post
}

TEST_CASE("A leg planned across a wall keeps no hop from being done") {
    World world = Doorway(4.0f);
    const Vector route[2] = {Vector{9, 2, 0}, Vector{12, 2, 0}};
    CHECK(HopDone(route, 2, 0, Vector{8.7f, 2.3f, 0}, 0.6f, Ask(world)));
}

TEST_CASE("A halved hop gets its midpoint before it and keeps the rest") {
    Vector route[4] = {Vector{10, 0, 2}, Vector{20, 0, 2}};
    int count = 2;
    REQUIRE(HalveHop(route, count, 4, 0, Vector{0, 4, 0}, 1.5f));
    CHECK(count == 3);
    CHECK(route[0].x == Approx(5.0f));
    CHECK(route[0].y == Approx(2.0f));
    CHECK(route[0].z == Approx(1.0f));
    CHECK(route[1].x == Approx(10.0f));
    CHECK(route[2].x == Approx(20.0f));
}

TEST_CASE("The last hop is halved like any other") {
    Vector route[4] = {Vector{10, 0, 0}, Vector{20, 0, 0}};
    int count = 2;
    REQUIRE(HalveHop(route, count, 4, 1, Vector{12, 0, 0}, 1.5f));
    CHECK(count == 3);
    CHECK(route[0].x == Approx(10.0f));
    CHECK(route[1].x == Approx(16.0f));
    CHECK(route[2].x == Approx(20.0f));
}

TEST_CASE("A full route is left as it is") {
    Vector route[2] = {Vector{10, 0, 0}, Vector{20, 0, 0}};
    int count = 2;
    CHECK_FALSE(HalveHop(route, count, 2, 0, Vector{0, 0, 0}, 1.5f));
    CHECK(count == 2);
    CHECK(route[0].x == Approx(10.0f));
    CHECK(route[1].x == Approx(20.0f));
}

TEST_CASE("A hop whose half the walk already counts as reached is not halved") {
    Vector route[8] = {Vector{2.7f, 0, 0}, Vector{20, 0, 0}};
    int count = 2;
    CHECK_FALSE(HalveHop(route, count, 8, 0, Vector{0, 0, 0}, 1.5f));   // half at 1.35 m
    CHECK(count == 2);
    CHECK(route[0].x == Approx(2.7f));
    CHECK(HalveHop(route, count, 8, 0, Vector{-1, 0, 0}, 1.5f));        // half at 1.85 m
    CHECK(count == 3);
}
