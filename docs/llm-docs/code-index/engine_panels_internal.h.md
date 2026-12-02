# engine_panels_internal.h (42 lines)

Source: `patches/Accessibility/engine_panels_internal.h`

Internal to the engine_panels module (engine_panels*.cpp); no other file includes it. The public interface is engine_panels.h.

## Declarations (in source order)

- L35 `void* ResolveGuiInGame()`: engine_panels_reads.cpp: the CGuiInGame*, or nullptr.
- L39 `PanelKind IdentifyByVtable(void* panel)`: engine_panels_vtables.cpp: the kind of a slotless panel by its vtable, or Unknown.

Also 3 constants or variables at namespace scope.
