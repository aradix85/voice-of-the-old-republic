// door_nodes: a nav node behind a door the path file stops at.

#include <utility>
#include <vector>

#include "doctest.h"
#include "door_nodes.h"
#include "floor_world.h"

using acc::guidance::DoorNode;
using acc::guidance::DoorOnSegment;
using acc::guidance::NodesBehindDoors;
using floor_world::Ask;
using floor_world::Rect;
using floor_world::Wall;
using floor_world::World;

namespace {

// A hall of twenty by ten metres and, north of it, a room of five by four
// behind a wall with a doorway of two metres at x 9 to 11. `roomFloor` false
// leaves the room out: the door then leads off the floor.
World HallAndRoom(bool roomFloor = true) {
    World w;
    w.floor = {Rect{0, 0, 20, 10}};
    if (roomFloor) {
        w.floor.push_back(Rect{9, 10, 11, 10.5f});     // the doorway
        w.floor.push_back(Rect{7.5f, 10.5f, 12.5f, 14.5f});
    }
    w.walls = {Wall{Vector{0, 10, 0}, Vector{9, 10, 0}},
               Wall{Vector{11, 10, 0}, Vector{20, 10, 0}},
               Wall{Vector{9, 10, 0}, Vector{9, 10.5f, 0}},
               Wall{Vector{11, 10, 0}, Vector{11, 10.5f, 0}},
               Wall{Vector{7.5f, 10.5f, 0}, Vector{9, 10.5f, 0}},
               Wall{Vector{11, 10.5f, 0}, Vector{12.5f, 10.5f, 0}},
               Wall{Vector{7.5f, 10.5f, 0}, Vector{7.5f, 14.5f, 0}},
               Wall{Vector{12.5f, 10.5f, 0}, Vector{12.5f, 14.5f, 0}},
               Wall{Vector{7.5f, 14.5f, 0}, Vector{12.5f, 14.5f, 0}}};
    return w;
}

const Vector kDoor{10, 10.2f, 2};

}  // namespace

TEST_CASE("A door stands on a segment through it, and beside one that stops in front") {
    bool beside = true;
    CHECK(DoorOnSegment(Vector{10, 5, 0}, Vector{10, 13, 0}, kDoor, &beside));
    CHECK_FALSE(beside);
    CHECK(DoorOnSegment(Vector{10, 5, 0}, Vector{10, 9.5f, 0}, kDoor, &beside));
    CHECK(beside);
    CHECK_FALSE(DoorOnSegment(Vector{10, 2, 0}, Vector{10, 8, 0}, kDoor));     // ends 2.2 m short
    CHECK_FALSE(DoorOnSegment(Vector{14, 5, 0}, Vector{14, 13, 0}, kDoor));    // 4 m beside
}

TEST_CASE("A room behind a door with no path point gets a node, linked through the door") {
    World world = HallAndRoom();
    const std::vector<Vector> nodes = {Vector{4, 5, 0}, Vector{10, 6, 0}, Vector{16, 5, 0}};
    const std::vector<std::pair<int, int>> edges = {{0, 1}, {1, 2}};
    const std::vector<DoorNode> added = NodesBehindDoors(nodes, edges, {kDoor}, Ask(world));
    REQUIRE(added.size() == 1);
    CHECK(added[0].linkTo == 1);               // the node in front of the door
    CHECK(added[0].door == 0);
    CHECK(added[0].pos.x == doctest::Approx(10.0f));
    CHECK(added[0].pos.y == doctest::Approx(12.2f));
    // The mod's own test finds the door on the new link.
    bool beside = true;
    CHECK(DoorOnSegment(nodes[1], added[0].pos, kDoor, &beside));
    CHECK_FALSE(beside);
}

TEST_CASE("A door a nav edge passes through is left alone") {
    World world = HallAndRoom();
    const std::vector<Vector> nodes = {Vector{10, 6, 0}, Vector{10, 12.5f, 0}};
    CHECK(NodesBehindDoors(nodes, {{0, 1}}, {kDoor}, Ask(world)).empty());
}

TEST_CASE("An edge that runs past in front of the door joins nothing behind it") {
    World world = HallAndRoom();
    // The corridor's edge ends 0.9 m before the door and 0.5 m beside it:
    // the door is on it, and both its ends stand in the hall.
    const std::vector<Vector> nodes = {Vector{10.6f, 9.4f, 0}, Vector{13.5f, 8, 0}};
    CHECK(DoorOnSegment(nodes[0], nodes[1], kDoor));
    const std::vector<DoorNode> added = NodesBehindDoors(nodes, {{0, 1}}, {kDoor}, Ask(world));
    REQUIRE(added.size() == 1);
    CHECK(added[0].linkTo == 0);
    CHECK(added[0].pos.y > 10.5f);
    CHECK(floor_world::FloorUnder(added[0].pos, &world));
}

TEST_CASE("A door with no floor behind it gets no node") {
    World world = HallAndRoom(/*roomFloor=*/false);
    const std::vector<Vector> nodes = {Vector{4, 5, 0}, Vector{10, 6, 0}};
    CHECK(NodesBehindDoors(nodes, {{0, 1}}, {kDoor}, Ask(world)).empty());
}

TEST_CASE("A room with a path point of its own that no edge joins gets no second node") {
    World world = HallAndRoom();
    const std::vector<Vector> nodes = {Vector{4, 5, 0}, Vector{10, 6, 0}, Vector{11.5f, 13.5f, 0}};
    CHECK(NodesBehindDoors(nodes, {{0, 1}}, {kDoor}, Ask(world)).empty());
}

TEST_CASE("A node that sees the door at a slant puts the node where the room allows") {
    World world = HallAndRoom();
    // From (7,6) the line through the door runs into the room's east wall
    // side; from (10,3), further off, it runs straight in.
    const std::vector<Vector> nodes = {Vector{7.5f, 7.5f, 0}, Vector{10, 3, 0}};
    const std::vector<DoorNode> added = NodesBehindDoors(nodes, {{0, 1}}, {kDoor}, Ask(world));
    REQUIRE(added.size() == 1);
    CHECK(floor_world::FloorUnder(added[0].pos, &world));
    CHECK(added[0].pos.y > 11.0f);
}
