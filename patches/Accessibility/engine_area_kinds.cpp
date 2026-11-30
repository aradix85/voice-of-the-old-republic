// What kind of object this is: a usable placeable, an empty container and its
// item count, a landmark waypoint, a transition trigger and its geometry, a
// detected trap, and an object's local booleans.

#include "engine_area_internal.h"
#include "engine_reads.h"
#include "scripted_exits.h"

namespace acc::engine {

namespace {

// Item count of a loot container; false for anything else. Gated on kind
// first: has_inventory / item_repository live at placeable offsets that map
// to unrelated fields on other kinds. Switches, computer panels and other
// usable-but-not-lootable placeables carry HasInventory == 0 and a null
// repository.
bool ReadContainerCount(void* gameObject, int& count) {
    if (!gameObject ||
        GetObjectKind(gameObject) != static_cast<int>(GameObjectKind::Placeable)) {
        return false;
    }
    __try {
        auto* base = reinterpret_cast<unsigned char*>(gameObject);
        if (*reinterpret_cast<int*>(base + kPlaceableHasInventoryOffset) == 0) {
            return false;
        }
        void* repo = *reinterpret_cast<void**>(
            base + kPlaceableItemRepositoryOffset);
        if (!repo) return false;
        count = *reinterpret_cast<int*>(
            reinterpret_cast<unsigned char*>(repo) +
            kItemRepositoryItemCountOffset);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

}  // namespace

bool IsUsablePlaceable(void* placeable) {
    if (!placeable) return false;
    __try {
        auto* base = reinterpret_cast<unsigned char*>(placeable);
        uint8_t usable       = *(base + kPlaceableUsableOffset);
        uint8_t hasInventory = *(base + kPlaceableHasInventoryOffset);
        return usable != 0 || hasInventory != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool IsEmptyContainer(void* gameObject) {
    int count = 0;
    return ReadContainerCount(gameObject, count) && count <= 0;
}

bool IsSpentContainer(void* gameObject) {
    return IsEmptyContainer(gameObject) &&
           ReadU8Or0(gameObject, kPlaceableConversationOffset) == 0;
}

bool IsLandmarkWaypoint(void* waypoint) {
    return ReadU8Or0(waypoint, kWaypointHasMapNoteOffset) != 0;
}

bool IsTransitionTrigger(void* trigger) {
    if (!trigger) return false;
    char tag[64] = "";
    if (GetObjectTag(trigger, tag, sizeof(tag)) &&
        acc::scripted_exits::KnownByTag(tag)) {
        return true;
    }
    __try {
        // The engine's own mark: the cursor a sighted player gets over the
        // trigger. Its load sets the Transition cursor on every trigger of
        // type 1 (area transition) and keeps the blueprint's on a generic
        // one, which is how a scripted way out is shown: the loading ramp
        // of the Ebon Hawk in the Peragus hangar starts a conversation and
        // has neither a destination nor a linked module. Of the 874 triggers
        // placed in KOTOR 2's modules (with TSLRCM), 101 are of type 1 and 2
        // are generic ones with this cursor (106per, 262tel); 3 of the area
        // transitions have no destination text (233tel, 403dxn, 410dxn).
        if (*(reinterpret_cast<unsigned char*>(trigger) + kTriggerCursorOffset) ==
            kCursorTransition) {
            return true;
        }
        // A destination without that cursor: three generic triggers on Nar
        // Shaddaa (350nar, "tr_sorry") carry one.
        // CSWSTrigger.transition_destination: the +4 slot holds the TLK
        // strref, or the length of an inline text (the dual-slot convention
        // ExtractTextOrStrRef consumes for doors). A trigger with no
        // destination carries 0 or the GFF "no strref" sentinel 0xFFFFFFFF
        // there, whatever the +0 slot holds (Endar Spire's "nulltrigger",
        // "Trask on Bridge" and the explosion triggers). (Not a Vector
        // test: the sentinel decodes as NaN, and NaN != 0.0f made every
        // destination-less trigger a transition.) One bound for both
        // readings, LookupTlk's: a tighter one for a non-null +0 slot
        // (65536) held in KOTOR 1, whose strrefs stay below it, and hid
        // every KOTOR 2 transition (Peragus Mining Tunnels is 74183). No
        // TLK call: this runs per object per tick.
        const uint32_t aux = *reinterpret_cast<uint32_t*>(
            reinterpret_cast<unsigned char*>(trigger) +
            kTriggerTransitionDestOffset + 4);
        return aux != 0 && aux <= kMaxStrRef;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool IsScriptZone(void* trigger) {
    return GetObjectKind(trigger) == static_cast<int>(GameObjectKind::Trigger) &&
           !IsTransitionTrigger(trigger) &&
           ReadI32Or0(trigger, kTriggerIsTrapOffset) == 0;
}

int GetTriggerGeometry(void* trigger, Vector* out, int maxVerts) {
    if (!trigger || !out || maxVerts <= 0) return 0;
    __try {
        unsigned char* p = reinterpret_cast<unsigned char*>(trigger);
        int count = *reinterpret_cast<int*>(p + kTriggerGeometryCountOffset);
        Vector* verts =
            *reinterpret_cast<Vector**>(p + kTriggerGeometryOffset);
        // Authored polygons are 3..8 vertices; anything outside a sane
        // range is a mis-read (wrong object kind / stale pointer), not a
        // real shape.
        if (!verts || count < 3 || count > 32) return 0;
        if (count > maxVerts) count = maxVerts;
        for (int i = 0; i < count; ++i) out[i] = verts[i];
        return count;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return 0;
    }
}

int GetTriggerCentroid(void* trigger, Vector& out) {
    Vector poly[32];
    const int n = GetTriggerGeometry(trigger, poly, 32);
    if (n < 3) return 0;
    Vector sum = {0, 0, 0};
    for (int v = 0; v < n; ++v) {
        sum.x += poly[v].x; sum.y += poly[v].y; sum.z += poly[v].z;
    }
    out = {sum.x / n, sum.y / n, sum.z / n};
    return n;
}

bool GetObjectLocalBoolean(void* gameObject, int index) {
    if (!gameObject || index < 0 || index >= 96) return false;
    __try {
        uint32_t* words = reinterpret_cast<uint32_t*>(
            reinterpret_cast<unsigned char*>(gameObject) +
            kObjectVarTableOffset);
        return (words[index >> 5] & (1u << (index & 31))) != 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

bool TrapDetectedByAnyOf(void* gameObject,
                         const uint32_t* ids, int idCount) {
    if (!gameObject || !ids || idCount <= 0) return false;
    size_t listOff = 0;
    int kind = GetObjectKind(gameObject);
    if (kind == static_cast<int>(GameObjectKind::Trigger)) {
        listOff = kTriggerTrapDetectedListOffset;
    } else if (kind == static_cast<int>(GameObjectKind::Door)) {
        listOff = kDoorTrapDetectedListOffset;
    } else if (kind == static_cast<int>(GameObjectKind::Placeable)) {
        listOff = kPlaceableTrapDetectedListOffset;
    } else {
        return false;
    }
    __try {
        unsigned char* base = reinterpret_cast<unsigned char*>(gameObject);
        uint32_t* data  = *reinterpret_cast<uint32_t**>(base + listOff);
        int       count = *reinterpret_cast<int*>(base + listOff + 4);
        if (!data || count <= 0) return false;
        if (count > 64) count = 64;  // sanity cap on a corrupt read
        for (int i = 0; i < count; ++i) {
            for (int j = 0; j < idCount; ++j) {
                if (data[i] == ids[j]) return true;
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
    return false;
}

int GetContainerItemCount(void* gameObject) {
    int count = 0;
    return ReadContainerCount(gameObject, count) ? count : -1;
}

}  // namespace acc::engine
