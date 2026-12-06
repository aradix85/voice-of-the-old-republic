# engine_reads_items.cpp (296 lines)

Source: `patches/Accessibility/engine_reads_items.cpp`

Item and creature reads on top of the generic readers of engine_reads.cpp: client/server handle translation and item resolution, stack, charge and inventory-row reads, item names in another language, the workbench slots and a creature's Force points. Item descriptions are in engine_reads_items_desc.cpp, action descriptions in _actions.cpp; all are declared in engine_reads.h.

## Declarations (in source order)

- L25 `bool IsItemEntryRow(void* control)`
- L32 `uint32_t ReadItemRowHandle(void* rowControl)`: The obj_id the row was built for (same offset on both row classes); 0 when the control is no row or the read faults.
- L41 `bool ReadItemChargesRaw(void* item, int* outCharges)`: Charged items (max_charges > 0) cannot stack; false for any other item.
- L54 `void* ResolveItemFromRow(void* rowControl)`
- L62 `bool ReadUpgradeItemRowWearer(void* rowControl, char* outBuf, size_t bufSize)`
- L88 `uint32_t ClientToServerObjectId(uint32_t clientHandle)`
- L105 `void* ResolveItemFromServerHandle(uint32_t serverHandle)`
- L118 `void* ResolveItemFromClientHandle(uint32_t clientHandle)`
- L124 `int ReadItemStack(void* item)`: CSWSItem.stack_size; 0 on a fault and for infinite-stock items (the store reads that flag itself).
- L134 `int ReadItemRowStackCount(void* rowControl)`
- L138 `int ReadItemCharges(void* item)`
- L143 `int ReadItemRowCharges(void* rowControl)`
- L151 `bool ItemHasUpgrades(void* item)`: KOTOR 1 keeps an item's upgrades as bits, KOTOR 2 as a table row per slot.
- L168 `bool ItemRowHasUpgrades(void* rowControl)`
- L172 `bool UpgradeItemRowHasUpgrades(void* rowControl)`
- L183 `bool ReadLocStringOtherLanguage(void* base, size_t locStringOffset, char* outBuf, size_t bufSize)`
- L229 `bool ReadItemRowName(void* rowControl, char* outBuf, size_t bufSize)`
- L254 `bool IsInventoryItemRow(void* control)`
- L259 `void* GetWorkbenchSlotInstalledItem(void* upgradePanel, void* slotControl)`
- L269 `WorkbenchPickerInfo GetWorkbenchPickerInfo(void* upgradePanel)`
