# Per-ship speed test

Launch `game\PacificGunner-ship-speed-test.exe`, load Game 9 and select
**Ship Speed Comparison**. Alternatively, `game\Record ship speed.exe`
launches that executable and saves position/orientation samples in the game
folder. Three observer guns overlook six ships; there are no enemies.

The five identical PT boats start from left to right with multipliers 1
(omitted), 0.5, 2, 8, and 20. A gun-equipped cruiser starts farther right at
3. The 8x and 20x examples are intentionally extreme and may leave the view
or overshoot their turns. The original battle scenario remains in
`area_leyte_terrain_test.dat`; this test uses a separate level file.

Examples:

```text
event_add_entity: 0.0 friend a_ptboat speed_ship_double move=turn turn_rate=2.0 speed=2
event_add_entity_gun: 0.0 friend a_cruiser speed_ship_gun Cru_50 0 move=turn turn_rate=2.0 speed=3
```

`speed` is a per-instance multiplier of the normal horizontal movement, not
the entity definition's similarly named field and not a value in knots.
`speed=1` and an omitted option keep the old speed; `speed=0.5` halves it;
`speed=0` stops horizontal movement. It can be combined with `move=turn`,
`move=ellipse`, IDs, and the existing gun options. For a gun attached to an
existing ship, an explicit `speed=` changes that ship's multiplier; omitting
it leaves the ship's existing multiplier alone. Speed alone does not make a
stationary ship start moving. This implementation applies to friendly/enemy
ship entities using the game's `float` movement controller, not aircraft or
other movement types.

Values are nonnegative decimals from 0 through 100. Negative, malformed,
duplicate, or larger values cause the corresponding spawn event to be skipped.
Steering itself is unchanged: faster ships normally turn in wider arcs and
may miss an ellipse's tighter curves.

Standalone tests cover the real movement and parser hook entry points,
friendly/enemy/gun spawns, missing/default and invalid values, multiplier
isolation, aircraft attachment and projectile protection. The new level and
very high speeds have not yet been tested in gameplay.
