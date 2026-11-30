// scripted_exits: the tags of the unmarked scripted ways out.

#include "doctest.h"
#include "scripted_exits.h"

using acc::scripted_exits::KnownByTag;

TEST_CASE("The shuttle triggers are known, whatever the case") {
    CHECK(KnownByTag("tr_shuttle_1"));
    CHECK(KnownByTag("TR_SHUTTLE_2"));
    CHECK(KnownByTag("tr_shuttle_launch"));
}

TEST_CASE("Other script triggers are not ways out") {
    CHECK_FALSE(KnownByTag("tr_shuttle"));
    CHECK_FALSE(KnownByTag("tr_shuttle_10"));
    CHECK_FALSE(KnownByTag("tr_droidint"));
    CHECK_FALSE(KnownByTag(""));
}
