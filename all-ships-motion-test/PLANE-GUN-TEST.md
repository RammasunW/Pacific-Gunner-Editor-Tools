# Aircraft gun experiment

Launch `game\PacificGunner-plane-gun-health-test.exe`, load Game 9, then choose
**Okinawa Selection - Water On**. The test contains one friendly P-38, two
ordinary observer guns, and no enemies. The first selectable gun station is
the experimental aircraft station; its weapon override is `50_cal`. The other
stations can be used to view the P-38 and test friendly fire.

This is an experiment, not the general `attach_to=` feature. A normal observer
gun supplies the selectable station; the aircraft's transform is copied to that
station each time the aircraft updates. It uses the observer gun's existing
visuals and aim restrictions. The aircraft's current health is copied to its
gun station after each entity update; this was tested with simulated damage,
but its display still needs an in-game check. Its
projectiles are tracked so they can pass through their own plane, including
after switching stations; other stations retain friendly fire. The collision
logic was exercised in a standalone test and the previous build was confirmed
in gameplay.
The station is removed when the plane disappears from the
entity manager, but this also needs a gameplay check. The underlying observer
remains a separate physical entity. This executable is intended only for this
test map; it binds the station to the last friendly aircraft spawned.

The original battle build is unchanged. To rebuild this executable from the
matching baseline, run `build-plane-gun.ps1` with the MinGW tools on PATH.
