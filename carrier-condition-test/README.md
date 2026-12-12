# Carrier-dependent spawn test

Start `game\Start carrier condition v3.exe`, leave the diagnostic window open, choose copied save slot 9, and select **Carrier Condition Test (Leyte Gulf)**. Quit the game afterward so the recorder finishes writing a timestamped `carrier-diagnostic-*.csv` in the game folder.

The test spawns an enemy carrier with `id=carrier_1`. One high-health enemy plane is scheduled with `requires_alive=carrier_1` while the carrier is alive. Then the level waits until that carrier is destroyed and schedules a second plane with the same requirement. The second spawn should be skipped. An aircraft-count condition and a message provide a visual check, but the diagnostic's accepted/skipped counters are more reliable if a plane leaves or crashes.

Expected sequence:
1. At level start, the first plane should appear and the message says the carrier is alive.
2. Destroy the carrier; do not intentionally shoot the first plane.
3. After the carrier is destroyed and a short delay, the message should say the second plane was skipped. Quit and report what happened.

Syntax illustrated by the level:

    event_add_entity: 0.0 enemy carrier_target carrier_test_spawn id=carrier_1
    event_add_entity3: 0.25 enemy ellipse_plane FrPa01a f0 1 requires_alive=carrier_1

`requires_alive` is evaluated once when each spawn event is reached. It skips the spawn if the ID is unknown, not spawned, destroyed or removed. Planes already spawned continue normally. The condition does not make planes take off from the carrier or follow the moving carrier. IDs for aircraft, full conditional blocks, else branches, loops, and save/load are not implemented. The guard is wired to the three existing spawn paths; only the aircraft path is exercised by this test. Invalid requirement syntax increments a diagnostic error and blocks its spawn where the event is within the supported table; 4096 event ordinals are supported for movement/guard metadata. Duplicate or malformed IDs still have no user-facing error. The copy retains existing ship-count, per-ship movement, and ID conditions.

Standalone tests covered a living carrier, destroyed carrier, unknown ID, invalid requirement, a spawn with no requirement, metadata bounds, the existing ID logic, and the old count behavior. Patch-site bytes and disassembly were checked. No gameplay test has been performed for this build. Executable SHA-256: 022545BA6B9765E5B8E6B3DF804F21D71AE4EC3921092EE8440B4A7CCFD1CF76.

## Carrier condition user test

The user reported it seemed to work. Diagnostic `carrier-diagnostic-20261106-221156-8508.csv` recorded carrier alive, one guarded spawn accepted, then carrier destroyed with one guarded spawn skipped and zero ID errors. A subsequent restart reset the counters and accepted the alive-carrier spawn again. This verifies the guarded aircraft-spawn scenario for that carrier; general branching and loops remain unimplemented.

## Starting through DxWnd

For windowed tests, configure DxWnd to launch `PacificGunner-carrier-condition-v3.exe` in this folder. The separate `Attach diagnostic to DxWnd game.exe` waits for that exact game executable and attaches without launching it; it writes `attached-diagnostic-*.csv`. Use the same Windows privilege level for the game and recorder. The attach process lookup passed a self-test, but has not been tried with DxWnd yet.
