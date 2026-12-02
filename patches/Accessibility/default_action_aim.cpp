// Bare R in the world: the attack key (default_action_aim.h).

#include "default_action_aim.h"

#include "engine_area.h"      // ResolveServerObjectHandle, GetObjectHandle
#include "engine_panels.h"    // MainInterfaceTarget, HasActiveDialogPanel
#include "engine_player.h"
#include "engine_reads.h"     // ClientToServerObjectId
#include "floor_puzzle.h"
#include "hostile_scan.h"
#include "hotkeys.h"
#include "interact_dispatch.h"
#include "log.h"
#include "narrated_target.h"

#include <windows.h>

#include <cstdint>

namespace acc::default_aim {

namespace {

// The poll and the engine's event for one press can come in either order and
// a frame apart. After the poll has sent the attack, the engine's target is
// the enemy, and the event for that same press would queue the attack twice.
constexpr DWORD kSamePressMs = 300;
DWORD s_aimedAt = 0;

bool InWorldWithoutPanel() {
    Vector unused;
    return acc::engine::GetPlayerPosition(unused) &&
           !acc::engine::HasActiveDialogPanel() && !acc::floor_puzzle::IsActive() &&
           !acc::engine::IsForegroundUiBlocking();
}

// The target the engine's default action acts on is the main interface's, not
// the action descriptor's: the descriptor can still name an earlier target.
bool EngineTargetIsEnemy() {
    return acc::hostiles::IsLivingHostile(acc::engine::ResolveServerObjectHandle(
        acc::engine::ClientToServerObjectId(acc::engine::MainInterfaceTarget())));
}

// The enemy R goes to when the engine's target is none; null when no enemy
// stands near.
void* EnemyNear() {
    acc::narrated_target::Slot slot;
    if (acc::narrated_target::TryGet(slot) && !slot.isMapPin &&
        acc::hostiles::IsLivingHostile(slot.obj)) {
        return slot.obj;
    }
    Vector p;
    if (!acc::engine::GetPlayerPosition(p)) return nullptr;
    return acc::hostiles::Nearest(p, acc::hostiles::kNearM);
}

}  // namespace

bool OwnsPress() {
    if (!InWorldWithoutPanel()) return false;
    if (s_aimedAt != 0 && GetTickCount() - s_aimedAt < kSamePressMs) return true;
    return !EngineTargetIsEnemy();
}

bool TakePress() {
    if (!acc::hotkeys::Pressed(acc::hotkeys::Action::DialogRepeatLine) ||
        acc::hotkeys::CurrentModifiers() != 0 || !InWorldWithoutPanel() ||
        EngineTargetIsEnemy()) {
        return false;
    }
    void* enemy = EnemyNear();
    if (!enemy) {
        acclog::Write("Interact", "R: no enemy near and the engine's target "
                      "(0x%08x) is none; press dropped",
                      acc::engine::MainInterfaceTarget());
        return true;
    }
    const uint32_t handle = acc::engine::GetObjectHandle(enemy);
    acclog::Write("Interact", "R: the engine's target is no enemy; attacking "
                  "handle=0x%08x instead", handle);
    acc::narrated_target::Stamp(enemy, handle);
    acc::interact::DispatchInteract(enemy, handle, /*forceRadial=*/false);
    s_aimedAt = GetTickCount();
    return true;
}

}  // namespace acc::default_aim
