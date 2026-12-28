# Mission scripting with the mod

Edit a backup of `Resource/data/area_<level>.dat` with the patched game. Keep the original encoding, one event per line and the existing event order. Times are delays in seconds. A wait earlier in the script can postpone a spawn. Placement, mount and flight path names come from the level and its assets. The examples below are independent edits for different missions.

## Fly a friendly aircraft using only retail assets

1. In `Resource/data/enemy.dat` duplicate the complete `zero` record under a unique name. The flight loader uses this table for both sides. Keep the original Zero intact. This training aircraft looks like a Zero. The type and weapons give it friendly behavior. Retail `weapon.dat` already defines `friend_plane_machine_gun`.

```text
struct enemy =
{
    string name = "friendly_zero";
    string type = "ENT_TYPE_FRIEND_PLANE";
    string model = "zero";
    string sound = "audio\\p_z1.wav";
    string weapon_primary = "friend_plane_machine_gun";
    string weapon_secondary = "friend_plane_machine_gun";
    string impact_entity = "plane_exp_air";
    string impact_water = "plane_exp_water";
    string impact_land = "plane_exp_land";
    float speed = 3.6;
    float damage = 25.0;
    float life = 10.0;
    float bsphere = 12.0;
    int collide = 1;
    int weapon_class = 1;
};
```

2. In `area_xmas.dat` insert the following after the nine original gun spawns and before a blocking wait. `FrPa08c` comes from the Christmas Island flight data (`pth_area_xmas.dat`). Use a free path or separate the flight in time from the original Zero formation. Preserve the trailing group value from a working flight. Stock formations use `f0`, `f1` and `f2` on successive lines. Give each named plane its own ID.

```text
event_add_entity3: 0.25 friend friendly_zero FrPa08c f0 1 id=blue1
```

3. Test the purple radar marker, path entry and enemy targeting. The mod uses the aircraft path initializer for both factions. The first waypoint and spawn position can differ. For a selectable aircraft gun add these lines immediately after the plane.

```text
event_add_entity_gun: 0.50 friend a_sandbag L04_P_sndbg1 Blg_155 0 attach_to=blue1 gun_type=3_inch
event_add_ammo: 0.0 9 100
```

The template supplies the ordinary gun fields. The attachment suppresses the separate sandbag, follows the plane at local offset (0, 2, 0) and uses its health. Check that the tenth gun is selectable with **0** and can fire. Index **9** assumes exactly nine earlier successful allocations. Recheck this after any reorder, skipped spawn or later ammo event.

### Adapt a different model

Start from a working aircraft with similar behavior. Register the mesh and materials in the destination installation first. Check the model key in `model.dat`, sound file, weapon keys and impact effects. Give the new aircraft a distinct `name`, update `model` and tune `bsphere` to its scale. Test one unarmed flight path first if using a noncombat template, then check firing, collision, death and cleanup. Use `friend` plus the new definition key on the spawn line. A locally installed Wildcat or B-29 requires its own assets. Changing the name alone cannot supply a mesh or bomber attack logic.

## Put two guns on one moving escort

Use the Area Alpha escort placement. Replace an existing spawn at that placement to avoid overlapping hulls. The first line creates the parent and its first station. The second adds a different mount to that same hull. Set movement on the parent.

```text
event_add_entity_gun: 0.0 friend a_escort L02_Escort_04 Esc_30 0 id=esc1 move=ellipse center_x=791.08 center_z=-1440.12 radius_x=3000 radius_z=500 direction=positive rotation=40 speed=2
event_add_entity_gun: 0.0 friend a_escort L02_Escort_04 Esc_20a 1 attach_to=esc1
```

Keep the positional fields from a valid level template. The final positional flag does not assign an ammo slot. If these are the first two successful stations, follow with `event_add_ammo: 0.0 0 100` and `event_add_ammo: 0.0 1 100` on separate lines. Confirm that both cameras follow the hull through a turn.

## Launch a plane only while its carrier survives

Christmas Island example. Name the existing carrier on its original line, retaining its original delay. Add the condition to the later flight. Apply it separately to each member if the whole formation depends on the carrier.

```text
event_add_entity: 0.0 enemy j_carrier L04_j_Carrier_01 id=carrier_1
event_add_entity3: 0.25 enemy zero FrPa08c f0 1 requires_alive=carrier_1
```

The guard runs once when the spawn is due. An unknown, unspawned, dead or removed owner skips the event. A surviving plane continues on its own path after the carrier sinks. This does not make the aircraft take off from the ship. Test both outcomes in a copy of the mission.

## Command reference

| Event or suffix | Meaning |
|---|---|
| `event_add_entity: delay side definition placement` | Ordinary spawn. Append ship movement or instance options |
| `event_add_entity3: delay friend definition path formation group` | Friendly flight. Use `enemy` for opposing flights |
| `event_add_entity_gun: delay friend definition placement mount flag` | Allocate a selectable gun. Up to 20 successful positions |
| `id=esc1` | Unique case-sensitive instance name. Use simple letters, digits and underscores |
| `requires_alive=esc1` | Scheduled spawn guard on the three spawn forms above. Flight case tested |
| `attach_to=esc1` | Bind a gun to an existing named ship or friendly aircraft |
| `gun_type=20_mm` | Override a gun with `30_cal`, `50_cal`, `20_mm`, `40_mm`, `3_inch`, `155_mm` or `8_inch` |
| `move=ellipse center_x=0 center_z=0 radius_x=500 radius_z=500 direction=negative` | Ship on either ordinary or gun spawn. Both radii at least 100. Equal radii give a circle. Direction accepts `positive` or `negative`. Optional `rotation=40` in degrees |
| `move=turn turn_rate=2` | Legacy alternative to the ellipse |
| `speed=1.5` | Forward multiplier 0–100, default 1. Requires movement. Fast ships can overshoot turns |
| `event_clear_entity: 0.0 id:carrier_1 0` | Wait for recorded destruction of the named instance. Unknown IDs and removal alone do not count as destruction. Place guarded flights before this wait |
| `event_clear_entity: 0.0 enemy_ship 0` | Wait until the active enemy ship count reaches zero. Original `enemy 0` checks aircraft |
| `event_add_ammo: 0.0 0 100` | Original command. Add ammo to zero-based slot 0 after creation |
| `event_set_lens_flare: 0.0 0 1` | Original sun visibility setting for slot 0. 0 off, 1 on. Verify extended slots separately |

**1 through 0** select positions 1–10 and **QWERTYUIOP** select 11–20. Conditional gun spawns can change every later slot. Keep fixed guns first. The editor can remap straightforward ammo references. Inspect conditional ones manually. No general jumps, subroutines or alternate branches are implied by these extensions.
