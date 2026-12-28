# Retail x86 research, local co-op and aiming assistant

These are historical findings from the separate PG-Multiplayer-Handoff prototype. The filenames below are search terms for maintainers who have that workspace. The prototype sources and binaries are outside this branch. The stereo preview contains no co-op server or aiming bot.

## Runtime map

Retail `PacificGunner.exe` SHA-256 `970FA957E8D53CF15A2917C083B2E285B42310797B4EDB24B43CEDA61E9988CA`. All offsets are hex unless marked decimal. Module means the loaded image base. Follow pointers only within the same game instance. Meanings are inferred from observed behavior. The expanded entity and gun tables require a fresh layout check.

| Base | Offset | Interpretation |
|---|---|---|
| Module | +25A25C, +299BC4 | Screen ID, game pointer. First game byte used as a pause guard |
| Module | +29A058 | Entity manager pointer. Slots +4, count +4B4, retail capacity 300 |
| Module | +29A088 | Event manager pointer. First/end/current +0C/+10/+18, elapsed +2C. Record 212 decimal bytes, duration +8 |
| Game | +1C8, +2C878 | Player pointer, station array. Station stride 11C, angles +0C, sector +68, HP +80 |
| Player | +B328, +3EC | Zero-based station, six aim floats. Yaw indices 0/4 and elevation 1/5 |
| Player | +450, +C334 | Weapons stride 117C, rate +3D0, ammo +1170, enabled +1174. Shot counter at player +C334 |
| Entity | +F4, +108 | XYZ and velocity per simulation update |
| Entity | +280, +282, +284 | Type, state (1 active, 3 observed on removal), hit marker |
| Entity | +28C, +2C4, +2C8 | Radius estimate, HP/life, projectile damage |
| Enemy | +304, +3868, +3870 | Alternate bunker placement, hit response, live target byte |
| Friendly | +3830, +3834, +3840 | Mount index, damage response, active flag. Check initial values per class |

Observed decimal types include 4 player rounds, 6 friendly ship, 7/8 other friendlies, 13 aircraft, 14 hostile ship, 15 bunker and 18 enemy rounds. Retail vtable offsets include friendly +211F04, enemy +2117C8 and ammo +211460. Wrecks can retain positive HP. Slot reuse, departure and kills are different events.

At preferred base 0x400000, inspect event time at 0x47EF2F and 0x47EFA9. Generic damage at 0x453B40 dispatches responses through the object. Enemy and friendly paths lead to 0x459400 and 0x4667C0. Compare radar cleanup near 0x45933F with aircraft retirement near 0x4567DA. Writing HP alone misses side effects.

## Local co-op prototype

Two Windows processes ran independent simulations with shared local coordination. Both selected a substituted Pearl Harbor entry. This establishes a local experiment only. LAN, internet play, matchmaking and PvP remain future work.

* `CoopV1/lobby.py` polled roughly every 30 ms. `seats.py` tracked ten exclusive stations with P1 priority and pending transfers. Gate fire during transfer and test keyboard cycling across reserved seats. `Adapter.cpp` and `Controls.h` separated virtual input by process.
* `waves.py` and `WaveSync.h` used event checkpoints including an opening 4.875-second marker. Compare bunker, landing craft and LST arrivals immediately after the marker. Shared ammo followed the lower count with refill guards. Test a refill and a repair before assuming every increase indicates divergence.
* `aircraft.py` and `Aircraft.h` paired only mutually unique candidates with stable serials. P1 supplied position and velocity. P2 still ran local spawning, orientation, route selection and random decisions. Damage accumulated in thousandths of HP. Track friendly remaining HP and gun repairs separately. The prototype used −1 for departures and −2 for bunker destruction.
* `Shots.h` paired existing type-18 shots. Optional type-4 tracer visuals were approximate and off by default. They cannot establish shared damage.

For a restart, first replay a short local mission with seat contention, simultaneous fire, aircraft leaving alive, a sinking ship and a wave transition. Log paired identities, event cursor and damage totals on both sides. Next give one host ownership of shot creation, impact and score. Deduplicate by shot ID before adding transport. Exchange versioned commands and snapshots with mission hashes. Keep pointers local. Test disconnects, duplicate events and late joins.

## Offline aiming assistant V42

`telemetry.cpp`, `assist42.h` and `aim42.h` belonged to the separate single-player and local P2 experiments. Preserve hand edits before rebuilding because the prototype builder regenerates `Player.cpp`. Verify on the retail simulation before porting any constants to 120 Hz.

1. Read selected weapon, muzzle origin, target position and per-update velocity. Check active flags, terrain, mount arcs and friendly obstructions. `mission20.h` covers terrain and placement exceptions.
2. For trial time `t` in game updates, form `r = target - origin + velocity*t + 0.225*acceleration*t²`. Add `0.005*t*(t+1)` to the vertical component. Find the first crossing of `dot(r,r) - projectileSpeed²*t²` from positive to nonpositive, then bisect 14 times. Reject a missing crossing. These are empirical game constants.
3. Compute yaw with `atan2(x,z)` and elevation with `atan2(y,sqrt(x²+z²))`. Transform to the current mount frame. Check friendly intersections along four-update segments. Verify that the shot counter advances instead of treating a fire command as a hit.
4. V42 favored close targets, damped corrections below 2.5°, used a 0.055° dead zone and capped input at 42 counts. Compare stationary, crossing and turning targets before tuning. Review `formation37.h`, `sustain38.h`, `flights39.h`, `cycle40.h` and `sweep41.h` for target selection, shot tracking and station switching.

For regression reports include game hash, update rate, station, target class, predicted flight updates, actual hit result and whether the mount moved. Test the local bot and manual controls separately.
