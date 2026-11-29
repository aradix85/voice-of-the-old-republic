// stand_spot: where to stand to act on a target.

#include "doctest.h"
#include "floor_world.h"
#include "stand_spot.h"

using acc::guidance::SeesTarget;
using acc::guidance::Standable;
using acc::guidance::StandSpotBefore;
using doctest::Approx;
using floor_world::Ask;
using floor_world::Rect;
using floor_world::Wall;
using floor_world::World;

namespace {

// A hold with a corridor north of it and two metres of wall between them:
// the shape of the Ebon Hawk's cargo hold and the way to the port dormitory.
World HoldAndCorridor() {
    World w;
    w.floor = {Rect{25, 30, 35, 39.4f},    // hold
               Rect{22, 41.4f, 42, 43}};   // corridor
    w.walls = {Wall{Vector{25, 39.4f, 0}, Vector{35, 39.4f, 0}},   // hold, north wall
               Wall{Vector{25, 30, 0}, Vector{25, 39.4f, 0}},      // hold, west wall
               Wall{Vector{22, 41.4f, 0}, Vector{42, 41.4f, 0}}};  // corridor, south wall
    return w;
}

}  // namespace

TEST_CASE("On open floor the spot is in front of the target, on the player's side") {
    World world = HoldAndCorridor();
    const Vector spot = StandSpotBefore(Ask(world), Vector{30, 34, 1}, Vector{30, 31, 0}, 1.8f);
    CHECK(spot.x == Approx(30.0f));
    CHECK(spot.y == Approx(32.2f));
    CHECK(spot.z == Approx(1.0f));
}

TEST_CASE("A target against the far side of a wall is stood before on its own side") {
    World world = HoldAndCorridor();
    // The container stands on the hold's north wall; the player comes along
    // the corridor beyond it, so the spot in front lies inside the wall.
    const Vector container{30.3f, 39.4f, 1.8f};
    const Vector spot = StandSpotBefore(Ask(world), container, Vector{22.5f, 42.5f, 1.8f}, 1.8f);
    CHECK(spot.y < 38.9f);                           // in the hold, clear of its wall
    CHECK(Standable(Ask(world), spot));
    CHECK(SeesTarget(Ask(world), spot, container));
    CHECK(DistXY(spot, container) == Approx(1.8f));
    CHECK(spot.x < 30.3f);                           // the side the player comes from
}

TEST_CASE("With nowhere to stand round the target the spot in front is kept") {
    World world;
    world.floor = {Rect{0, 0, 10, 10}};
    const Vector spot = StandSpotBefore(Ask(world), Vector{30, 30, 0}, Vector{30, 20, 0}, 1.8f);
    CHECK(spot.x == Approx(30.0f));
    CHECK(spot.y == Approx(28.2f));
}

TEST_CASE("A target is seen from its own side of a wall and not through one") {
    World world = HoldAndCorridor();
    const Vector container{30.3f, 39.4f, 1.8f};
    CHECK(SeesTarget(Ask(world), Vector{30, 37, 0}, container));
    CHECK_FALSE(SeesTarget(Ask(world), Vector{30, 42, 0}, container));
    CHECK(SeesTarget(Ask(world), Vector{30.3f, 39.1f, 0}, container));   // at the target
}
