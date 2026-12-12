# Aircraft path control test

Launch `game\PacificGunner-friendly-plane.exe` with `game` as working directory. Load Game 9 and select **Okinawa Selection - Water On** (former Leyte slot 27). Use the eight observers. The scenario has one aircraft event and no other enemy spawn events.

This is a controlled comparison with friendly-plane-iwo-port-test: only the `wildcat_test` type in enemy.dat changes from ENT_TYPE_FRIEND_PLANE to ENT_TYPE_ENEMY_PLANE. The event still says friend and the executable is identical. The plane is deliberately classified as an enemy for this test and may attack the observers. Check whether it now spawns away from the origin and follows a path. The path's first listed point is approximately (-697, 339, 222); actual spawn placement may differ because the initialization adjusts coordinates and height. The game has not been tested with this change.

Static analysis found that aircraft initialization at 0x45498c checks the description type against ENT_TYPE_ENEMY_PLANE. Its enemy branch reads a path-related vector and sets a position; the friend type skips that branch. This is a strong candidate explanation, not yet a gameplay confirmation. Target selection and purple minimap display remain unresolved.
