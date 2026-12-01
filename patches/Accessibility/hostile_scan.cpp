// The living hostile creatures of the current area (hostile_scan.h).

#include "hostile_scan.h"

#include "engine_area.h"    // AreaObjectIterator, positions
#include "engine_reads.h"   // ReadCreatureCurrentHitPoints
#include "examine_view.h"   // IsHostileCreature
#include "filter_objects.h"

namespace acc::hostiles {

void* Nearest(const Vector& from, float maxM) {
    void* area = acc::engine::GetCurrentArea();
    if (!area) return nullptr;
    void* best   = nullptr;
    float bestSq = maxM * maxM;
    acc::engine::AreaObjectIterator it(area);
    while (void* obj = it.Next()) {
        if (!acc::filter::ObjectMatches(obj, acc::filter::CycleCategory::Npc)) continue;
        if (!acc::examine_view::IsHostileCreature(obj)) continue;
        const int hp = acc::engine::ReadCreatureCurrentHitPoints(obj);
        if (hp == 0 || hp < -1) continue;  // dead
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
