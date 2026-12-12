# Aircraft gun impact test

Launch `game\PacificGunner-aircraft-impact-test.exe`, load Game 9 and select
**Okinawa Selection - Water On**. Alternatively, launch
`game\Record aircraft impacts.exe` to record aircraft positions and health;
the CSV cannot determine which projectile caused damage.

The level has two observers, 14 friendly aircraft in four formations, and a
selectable gun on each formation leader. Ten enemy fighters and two enemy
ships spawn shortly afterwards. Ammo is added at 1.0 seconds, after all four
aircraft guns have been created at 0.75 seconds; fighters and ships are
scheduled at 1.25 and 1.75 seconds respectively.

When the selected aircraft loses health from a hit, the patch calls the
game's existing damage-scaled camera-shake routine and plays the game's
ricochet impact sound. Shots without health loss do not trigger feedback,
and hits on other aircraft do not shake the selected gun's view. The previous
selected-plane friendly-fire protection remains in place. Health is 80 for
P-38s, 120 for TBFs, 180 for B-17s and 240 for B-29s as in the previous test.

Standalone checks cover the damage/selection gate, forwarding damage to the
game's feedback routine, audio call conventions, and the existing aircraft
attachment and friendly-fire rules. The actual sound, camera shake, ammo and
crowded battle have not been verified in gameplay.
