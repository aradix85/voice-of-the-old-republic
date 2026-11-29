// route_hops: cutting a hop of a route walk in two.

#include "doctest.h"
#include "route_hops.h"

using acc::guidance::HalveHop;
using doctest::Approx;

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
