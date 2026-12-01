// furniture_footprints: the faces furniture stands on, as walls for a route.

#include <vector>

#include "doctest.h"
#include "furniture_footprints.h"

using acc::engine::WallEdge;
using acc::guidance::furniture::Face;
using acc::guidance::furniture::Holds;
using acc::guidance::furniture::InTheWay;
using acc::guidance::furniture::Set;

namespace {

// A crate of two metres square as two faces, its south-west corner at (x, y).
void AddCrate(std::vector<Face>& faces, float x, float y, float z, int piece) {
    faces.push_back(Face{Vector{x, y, z}, Vector{x + 2, y, z}, Vector{x + 2, y + 2, z}, piece});
    faces.push_back(Face{Vector{x, y, z}, Vector{x + 2, y + 2, z}, Vector{x, y + 2, z}, piece});
}

std::vector<WallEdge> WallsFor(const Vector& a, const Vector& b) {
    std::vector<WallEdge> walls;
    std::vector<Face> faces;
    InTheWay(a, b, walls, faces);
    return walls;
}

}  // namespace

TEST_CASE("The faces of the pieces in the way are the floor they take up") {
    std::vector<Face> all;
    AddCrate(all, 10, 10, 0, 0);
    AddCrate(all, 20, 10, 0, 1);
    Set(all.data(), static_cast<int>(all.size()));
    std::vector<WallEdge> walls;
    std::vector<Face> faces;
    InTheWay(Vector{0, 0, 0}, Vector{21, 11, 0}, walls, faces);   // the goal lies in the second crate
    REQUIRE(faces.size() == 2);
    CHECK(Holds(faces.data(), 2, Vector{11, 11, 0}));
    CHECK(Holds(faces.data(), 2, Vector{10.5f, 11.5f, 0}));
    CHECK_FALSE(Holds(faces.data(), 2, Vector{21, 11, 0}));
    CHECK_FALSE(Holds(faces.data(), 2, Vector{5, 5, 0}));
    CHECK_FALSE(Holds(nullptr, 0, Vector{11, 11, 0}));
}

TEST_CASE("Every side of every face of a piece is a wall") {
    std::vector<Face> faces;
    AddCrate(faces, 10, 10, 0, 0);
    Set(faces.data(), static_cast<int>(faces.size()));
    const std::vector<WallEdge> walls = WallsFor(Vector{0, 0, 0}, Vector{20, 20, 0});
    REQUIRE(walls.size() == 6);
    Vector hit{};
    CHECK(acc::engine::SegmentCrossesWalkmesh(walls.data(), 6, Vector{0, 11, 0},
                                              Vector{20, 11, 0}, hit, /*ignoreZ=*/true));
    CHECK_FALSE(acc::engine::SegmentCrossesWalkmesh(walls.data(), 6, Vector{0, 5, 0},
                                                    Vector{20, 5, 0}, hit, /*ignoreZ=*/true));
}

TEST_CASE("The piece an end stands in is not in the way, its neighbour is") {
    std::vector<Face> faces;
    AddCrate(faces, 10, 10, 0, 0);
    AddCrate(faces, 20, 10, 0, 1);
    Set(faces.data(), static_cast<int>(faces.size()));
    // The goal lies in the second face of the first crate.
    const std::vector<WallEdge> walls = WallsFor(Vector{0, 0, 0}, Vector{10.5f, 11.5f, 0});
    REQUIRE(walls.size() == 6);
    for (const WallEdge& w : walls) CHECK(w.a.x >= 20.0f);
    CHECK(WallsFor(Vector{21, 11, 0}, Vector{11, 11, 0}).empty());
}

TEST_CASE("Furniture on another deck is not in the way") {
    std::vector<Face> faces;
    AddCrate(faces, 10, 10, 0, 0);
    AddCrate(faces, 10, 10, 8, 1);
    Set(faces.data(), static_cast<int>(faces.size()));
    const std::vector<WallEdge> lower = WallsFor(Vector{0, 0, 0.5f}, Vector{20, 20, 0.5f});
    REQUIRE(lower.size() == 6);
    CHECK(lower[0].a.z == doctest::Approx(0.0f));
    // A way between the two decks keeps off both.
    CHECK(WallsFor(Vector{0, 0, 0.5f}, Vector{20, 20, 8.5f}).size() == 12);
}

TEST_CASE("A new set replaces the old one, and none leaves nothing") {
    std::vector<Face> faces;
    AddCrate(faces, 10, 10, 0, 0);
    Set(faces.data(), static_cast<int>(faces.size()));
    Set(nullptr, 0);
    CHECK(WallsFor(Vector{0, 0, 0}, Vector{20, 20, 0}).empty());
}
