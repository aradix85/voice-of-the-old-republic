# engine_reads.h (464 lines)

Source: `patches/Accessibility/engine_reads.h`

SEH-guarded read helpers for KOTOR GUI controls. Safe from hook handlers that may run during engine mid-teardown — every deref is __try-wrapped, every potentially-stale pointer is validated before use.

## Declarations (in source order)

- L16 `bool ReadControlNameFields(void* control, const char*& outTip, uint32_t& outTipLen, int& outId)`: True iff the control had non-empty tooltip text.
- L21 `int ReadControlId(void* control)`: CSWGuiControl.id, the .gui "ID" property.
- L29 `uintptr_t ReadVtable(void* object)`: An object's vtable address: 0 for a null object and on a fault.
- L33 `bool HasVtable(void* object, uintptr_t vtable)`: The object is of the class with this vtable.
- L39 `void* ReadVirtual(void* object, size_t slotOffset)`: The function at `slotOffset` bytes into `object`'s vtable (the slot index times the pointer size), or nullptr for a null object, a null slot and on a fault.
- L43 `typedef void (__thiscall* PFN_GuiHandleInputEvent)(void* this_, int code, int state)`: HandleInputEvent of a control or a panel, or nullptr.
- L44 `PFN_GuiHandleInputEvent ReadHandleInputEvent(void* object)`
- L55 `void* CallDowncast(void* object, int vtableIndex)`: vtable[index](object) as __thiscall without arguments: the As* downcasts, which return the object as the asked class or null.
- L58 `bool ReadCExoString(void* base, size_t offset, char* outBuf, size_t bufSize)`: CExoString at base+offset.
- L63 `bool TryReadU32(void* base, size_t offset, uint32_t* out)`: Single-field reads through a pointer the engine may have freed since we captured it (a non-null control pointer is not proof of life).
- L64 `bool TryReadU16(void* base, size_t offset, uint16_t* out)`
- L65 `bool TryReadU8(void* base, size_t offset, uint8_t* out)`
- L66 `bool TryReadPtr(void* base, size_t offset, void** out)`
- L67 `bool TryReadFloat(void* base, size_t offset, float* out)`
- L68 `bool TryReadVector(void* base, size_t offset, Vector* out)`
- L72 `bool TryWriteU32(void* base, size_t offset, uint32_t value)`: Single-field writes, guarded the same way: false for a null base and on a fault.
- L73 `bool TryWriteU16(void* base, size_t offset, uint16_t value)`
- L74 `bool TryWriteFloat(void* base, size_t offset, float value)`
- L75 `bool TryWriteVector(void* base, size_t offset, const Vector& value)`
- L76 `inline bool TryWriteI32(void* base, size_t offset, int32_t value)`
- L81 `inline bool TryReadI32(void* base, size_t offset, int32_t* out)`: A signed 32-bit field, the engine's `int`.
- L87 `inline uint32_t ReadU32Or0(void* base, size_t offset)`: The same reads with a default for a null base and for a fault, for a caller whose default is harmless.
- L92 `inline uint8_t ReadU8Or0(void* base, size_t offset)`
- L97 `inline int ReadI32Or0(void* base, size_t offset)`
- L100 `inline void* ReadPtrOrNull(void* base, size_t offset)`
- L105 `inline float ReadFloatOr0(void* base, size_t offset)`
- L116 `bool LookupTlk(uint32_t strref, char* outBuf, size_t bufSize)`: SEH-wrapped TLK lookup.
- L123 `bool ReadControlTooltip(void* control, char* outBuf, size_t bufSize)`: Mirrors CSWGuiControl::DisplayToolTip @0x418a90: 1.
- L139 `bool ReadGuiString(void* control, size_t guiStringPtrOffset, char* outBuf, size_t bufSize)`: Read directly from CAurGUIStringInternal — the engine's actually- rendered string.
- L143 `bool ExtractTextOrStrRef(void* control, size_t cexoOffset, size_t strRefOffset, char* outBuf, size_t bufSize)`: Inline CExoString, then TLK strref fallback.
- L155 `bool ExtractTextOrStrRefIndirect(void* control, size_t cexoOffset, size_t strRefOffset, size_t textObjectOffset, char* outBuf, size_t bufSize)`: Try every text path: 1.
- L165 `bool ReadLabelText(void* label, char* outBuf, size_t bufSize)`: Read a CSWGuiLabel's rendered text — engine's resolved gui_string path with the strref / CExoString / text_object fallback chain (i.e.
- L169 `inline bool ReadLabelTextAt(void* panel, size_t offset, char* outBuf, size_t bufSize)`: Convenience: panel + label-field offset, for the common case where a label is embedded in the panel struct at a known field.
- L182 `bool ReadButtonText(void* button, char* outBuf, size_t bufSize)`: Read a CSWGuiButton's rendered text — same two-step shape against the button's own field offsets (kButton{GuiStringPtr,Text,StrRef,TextObject} Offset).
- L186 `bool IsToggle(void* control)`: Used by ExtractAnnounceableText (which field reads) and IsChainNavigable (where chain nav can land).
- L187 `bool IsSlider(void* control)`
- L188 `bool IsListBox(void* control)`
- L189 `bool IsEditbox(void* control)`
- L193 `uint32_t ReadControlBitFlags(void* control)`: CSWGuiControl.bit_flags read, SEH-guarded.
- L198 `bool IsControlVisible(void* control)`: bit_flags & kControlVisibleBit — the engine's own "shown" bit, which panels with several stacked listboxes (store, crafting, messages) flip to pick the one on screen.
- L204 `int ReadListBoxRowCount(void* listBox)`: A CSWGuiListBox's rows.
- L206 `void* ReadListBoxRow(void* listBox, int index)`: Row `index`, nullptr out of range.
- L208 `int ReadListBoxSelection(void* listBox)`: selection_index; -1 is also the engine's "no selection".
- L210 `void* ReadListBoxSelectedRow(void* listBox)`: The selected row, nullptr without a selection.
- L212 `int FindListBoxRow(void* listBox, void* row)`: The index of `row` among the rows, -1 when it is not one.
- L218 `bool ReadEditboxText(void* editbox, char* out, size_t cap, uint32_t& outLen)`: A CSWGuiEditbox's text.
- L222 `bool ReadToggleState(void* toggle)`: CSWGuiButtonToggle.field2_0x1c8 bit 0 — HandleInputEvent XORs on activate, Draw branches on (& 1) for which border to render.
- L226 `void DumpControlVtable(void* control, char* out, size_t outSize)`: vtable[0..7] dump.
- L232 `uint32_t ClientToServerObjectId(uint32_t clientHandle)`: Convert a client-side object id to its server-side id via CServerExoApp::ClientToServerObjectId.
- L238 `void* ResolveItemFromClientHandle(uint32_t clientHandle)`: Client-side handles (the kind in row+0x1c4 on CSWGuiStoreItemEntry, CSWGuiInGameItemEntry in Container/Equip-picker) → CSWSItem*.
- L244 `void* ResolveItemFromRow(void* rowControl)`: The CSWSItem* behind an inventory, container, store or crafting row: the row's obj_id (kStoreItemEntryObjIdOffset, the same on every row class) resolved as a client handle.
- L250 `bool ReadUpgradeItemRowWearer(void* rowControl, char* outBuf, size_t bufSize)`: The name of the creature that wears the item of a workbench item-list row (CSWUpgradeItemEntry), as the row itself records it.
- L255 `bool ReadItemPropertyDescription(void* item, char* outBuf, size_t bufSize)`: Multi-line property description (damage / range / on-hit / defence / base description).
- L262 `struct ItemDescriptionBlocks`: The four screen-reader navigation blocks of an item's property description, reconstructed by calling the engine's own per-category builders (the same ones GetPropertyDescription chains) into separate accumulators.
- L272 `bool BuildItemDescriptionBlocks(void* item, ItemDescriptionBlocks* out)`: Build the four blocks for `item` (a CSWSItem*).
- L281 `void* GetWorkbenchSlotInstalledItem(void* upgradePanel, void* slotControl)`: Workbench upgrade slot → installed-mod item.
- L293 `struct WorkbenchPickerInfo`: Layout of the workbench mod-picker (LB_ITEMS) for the currently-open slot.
- L299 `WorkbenchPickerInfo GetWorkbenchPickerInfo(void* upgradePanel)`
- L316 `bool ResolveActionDescriptionFromActionId(uint32_t actionId, char* outBuf, size_t bufSize)`: CSWGuiInterfaceAction.action_id → human-readable description.
- L326 `int ReadItemRowStackCount(void* rowControl)`: Returns: > 1 stackable; caller speaks the count suffix.
- L335 `int ReadItemCharges(void* item)`: Charge readers — for limited-use consumables that carry a current / max charge count (CSWSItem.charges / max_charges).
- L336 `int ReadItemRowCharges(void* rowControl)`
- L342 `bool ItemRowHasUpgrades(void* rowControl)`: True when the item of an inventory, container, equip-picker or store row carries at least one workbench upgrade (CSWSItem upgrade bits, and on KOTOR 2 its upgrade slots).
- L347 `bool UpgradeItemRowHasUpgrades(void* rowControl)`: The same for a row of the workbench's item list (CSWUpgradeItemEntry), a class of its own that ItemRowHasUpgrades does not know.
- L360 `bool ReadItemRowName(void* rowControl, char* outBuf, size_t bufSize)`: Name an item row from the ITEM it points at, not from its own caption.
- L372 `bool ReadLocStringOtherLanguage(void* base, size_t locStringOffset, char* outBuf, size_t bufSize)`: Text of the CExoLocString at base+offset from a substring that is not English, for strings the English game cannot resolve.
- L378 `int ReadItemStack(void* item)`: Raw stack_size for a resolved CSWSItem* (0 on fault / infinite stock).
- L385 `void* ItemFromActionId(uint32_t actionId)`: Resolve the CSWSItem* behind an item-tagged CSWGuiInterfaceAction action_id (high nibble 0x4xxxxxxx, low 28 bits = server game-object id).
- L389 `void* GetFeatRow(uint16_t featIdx)`: The rules rows of a feat (CSWRules::GetFeat) and of a Force power (CSWSpellArray::GetSpell), or nullptr.
- L390 `void* GetSpellRow(int spellId)`
- L394 `bool ReadRowStrRefText(void* row, size_t offset, char* outBuf, size_t bufSize)`: The TLK text of the strref at `offset` of such a row; false when there is none.
- L399 `bool IsInventoryItemRow(void* control)`: CSWGuiInGameItemEntry rows (Inventory + Container loot listbox).
- L413 `bool ReadCreatureForcePoints(void* clientCreature, int* outCur, int* outMax)`: Read a client creature's live Force pool.
- L421 `bool ReadClientCreatureHitPoints(void* clientCreature, int* outCur, int* outMax)`: A client creature's live hit points, from the stats block its character sheet renders (CSWCCreatureStats: +0x4c pregame_current_hp, +0x4e max_hit_points; +0x48 hit_points is the base value, not the live one).
- L427 `int ReadCreatureEffectIconIds(void* serverCreature, int* outIds, int cap)`: Icon ids of a server creature's effect-icon row (CSWSCreature.effect_icons: the icons its portrait shows, priority-sorted, one entry per icon id).
- L432 `int ReadObjectEffectTypes(void* serverObject, int* outTypes, int cap)`: EFFECT_TYPES of the first cap effects in CSWSObject.effects, in list order (a type can repeat).
- L442 `int ReadObjectDamageLevel(void* serverObject)`: The 0..5 visible wound-state bucket for a server object (0 healthy, 1 light, 2 wounded, 3 badly wounded, 4 dying, 5 dead), -1 when unreadable.
- L446 `int ReadObjectCurrentHitPoints(void* serverObject)`: Current hit points of a server object (CSWSObject +0xe0, signed short), -1 on null / fault.
- L451 `int ReadCreatureMaxHitPoints(void* serverCreature)`: Maximum hit points of a server creature (GetMaxHitPoints(1), the same call ReadObjectDamageLevel's KOTOR 2 path makes), -1 on null / fault.
- L456 `int ReadCreatureCurrentHitPoints(void* serverCreature)`: Current hit points through the engine accessor GetCurrentHitPoints(0) (current plus temporary), -1 on null / fault.
- L461 `bool IsPlotObject(void* serverObject)`: True when a server object carries the plot flag (indestructible).

Also 1 constants or variables at namespace scope.
