# Ellipse speed comparison

Launch `game\PacificGunner-ellipse-speed-test.exe`, load Game 9 and select
**Ellipse Speed Comparison**. Alternatively, launch `game\Record ellipse
speed.exe` to record entity positions and orientation. The original battle
scenario remains in `area_leyte_terrain_test.dat`.

Five identical PT boats start from left to right at 1x (speed omitted), 0.5x,
2x, 8x, and 20x speed; a gun-equipped cruiser starts farther right at 3x.
Each uses a 1200-by-800 ellipse with an individual center, starting at its
ellipse's positive-X end. Three observer guns overlook the scene. There are no
enemies. The ellipse outlines overlap, so the boats may meet or collide. The
8x and 20x boats may leave the view or fail to follow the tight ellipse.

```text
event_add_entity: 0.0 friend a_ptboat speed_ship_double move=ellipse center_x=-1500 center_z=1200 radius_x=1200 radius_z=800 direction=positive speed=2
event_add_entity_gun: 0.0 friend a_cruiser speed_ship_gun Cru_50 0 move=ellipse center_x=300 center_z=1200 radius_x=1200 radius_z=800 direction=positive speed=3
```

`speed` is a multiplier for a ship using `float` movement, not knots.
Omitting it gives 1x. Accepted values are nonnegative decimals up to 100;
invalid or duplicate `speed` values cause the event to be skipped. A speed
alone does not start movement. Faster ships can overshoot the requested route
because the steering controller has finite turning ability.

The old `move=turn turn_rate=...` syntax remains supported for compatibility
with existing levels. Its `turn_rate` affects the old turning controller but
its exact relationship to degrees per second has not been established.
Ellipse movement uses its own guidance and does not consume `turn_rate`.

The executable is identical to the previous ship-speed executable. The real
level-option parser and injected speed hooks passed standalone integration
checks using ellipse syntax. The new level and high-speed ellipse behavior
have not been tested in gameplay.
