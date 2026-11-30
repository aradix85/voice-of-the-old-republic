# scripted_exits.h (22 lines)

Source: `patches/Accessibility/scripted_exits.h`

Script triggers that are a way out of the area though the engine does not mark them: no Transition cursor, no destination. Engine-free.

A sighted player finds such a trigger by what stands on it. The orbital shuttles in Citadel Station's dock module (KOTOR 2, 201tel) are part of the hangar's model; the trigger at each ramp (script k_orb_shuttle2) starts the conversation 201shu, which flies to the surface. Nothing in the trigger tells it from an ambush or a cutscene trigger, so these are known by tag.

Read from KOTOR 2's modules (with TSLRCM). The Ebon Hawk's ramps (to_ebonhawk_custom) are script triggers too, but each lies on a marked transition and needs no entry here.

## Declarations (in source order)

- L19 `bool KnownByTag(const char* tag)`: True for the tag of such a trigger; case does not matter.
