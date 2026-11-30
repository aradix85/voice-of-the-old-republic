// The tags of the unmarked scripted ways out (scripted_exits.h).

#include "scripted_exits.h"

#include <cstring>

namespace acc::scripted_exits {

namespace {

constexpr const char* kTags[] = {
    // 201tel: "Ithorian Orbital Shuttle" and "Czerka Orbital Shuttle".
    "tr_shuttle_1",
    "tr_shuttle_2",
};

}  // namespace

bool KnownByTag(const char* tag) {
    for (const char* known : kTags) {
        if (_stricmp(tag, known) == 0) return true;
    }
    return false;
}

}  // namespace acc::scripted_exits
