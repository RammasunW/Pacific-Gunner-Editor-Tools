# Movement event syntax prototype

This is a standalone parser prototype, not a game patch. The game executable does not yet call it; adding these options to a game level will not activate the movement controller. Do not use these options in the game until integration is implemented and verified.

Proposed backward-compatible syntax:

```text
event_add_entity: 0.0 friend a_cruiser L12_Lst_01 move=turn turn_rate=2.0
event_add_entity_gun: 0.0 friend a_cruiser L12_Cruiser_01 Cru_50 1 move=turn turn_rate=-2.0
```

`turn_rate` is planned to be signed degrees per second, not the per-update steering offset used by the experimental executable. Both `move=turn` and `turn_rate` are required together; either order is accepted. Existing commands without movement options retain `MOVEMENT_ORIGINAL`. This parser stops at each line and does not consume the next event. Unknown movement types and invalid options are rejected. Ellipse syntax and geometry will be designed separately; they are not implemented.

The library parses only the two spawn command shapes above; it ignores other event lines. It captures the faction, entity, placement, and optional gun name so integration can associate settings with the spawn. It does not validate the original mandatory fields or check object names, focus names, or game semantics.

Build and run (with the installed MinGW tools):

```powershell
gcc -std=c99 -Wall -Wextra -Werror -O2 event_options.c validate.c -o validate-events.exe
gcc -std=c99 -Wall -Wextra -Werror -O2 event_options.c test_event_options.c -o test-event-options.exe
.\test-event-options.exe
.\validate-events.exe path\to\area_iwojima.dat
```

Before in-game integration, trace the native parser's event copy and ownership, associate options with the precise spawned instance, preserve the original commands and landing-craft behavior, apply the existing gun and minimap fixes per instance, and test on a disposable game copy. Avoid extending or repacking the executable's fixed-size event records until their layout is verified.

`movement_registry.c` is a separate prototype for associating event ordinals
with individual runtime object pointers. It has explicit level-reset, spawn,
and removal operations, and rejects table overflow. It is not connected to the
game. Its correctness depends on integration calling those operations at all
relevant lifecycle points. Build its standalone tests with:

```powershell
gcc -std=c99 -Wall -Wextra -Werror -O2 movement_registry.c test_movement_registry.c -o test-movement-registry.exe
.\test-movement-registry.exe
```
