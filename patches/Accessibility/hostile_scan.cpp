// The living hostile creatures of the current area (hostile_scan.h).

#include "hostile_scan.h"

#include "engine_area.h"    // AreaObjectIterator, positions
#include "engine_reads.h"   // ReadCreatureCurrentHitPoints
#include "examine_view.h"   // IsHostileCreature
#include "filter_objects.h"

namespace acc::hostiles {

bool IsLivingHostile(void* serverObject) {
    if (!serverObject ||
        !acc::filter::ObjectMatches(serverObject, acc::filter::CycleCategory::Npc) ||
        !acc::examine_view::IsHostileCreature(serverObject)) {
        return false;
    }
    const int hp = acc::engine::ReadCreatureCurrentHitPoints(serverObject);
    return hp != 0 && hp >= -1;  // 0 and below -1 are dead
}

void* Nearest(const Vector& from, float maxM) {
    void* area = acc::engine::GetCurrentArea();
    if (!area) return nullptr;
    void* best   = nullptr;
    float bestSq = maxM * maxM;
    acc::engine::AreaObjectIterator it(area);
    while (void* obj = it.Next()) {
        if (!IsLivingHostile(obj)) continue;
        Vector q;
        if (!acc::engine::GetObjectPosition(obj, q)) continue;
        const float d2 = DistXYSq(q, from);
        if (d2 > bestSq) continue;
        best   = obj;
        bestSq = d2;
    }
    return best;
}

}  // namespace acc::hostiles
