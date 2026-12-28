# Contributor handoff

Start with the [release checklist](RELEASE.md), [build requirements](../BUILD.md) and [change history](../CHANGELOG.md). For mission authors see [worked scripts](SCRIPTING.md). The [retail runtime map and co-op notes](RETAIL.md) cover separate experiments. Addresses here refer to x86 code at preferred base `0x400000`. Match each executable hash and check original bytes at every patch site before porting. Folder names ending in `-test` often preserve one development stage. Running every builder in order is unsafe.

## Which layer owns a bug?

| Symptom | First place to check |
|---|---|
| Missing graphics after many model types | [Resource and entity capacity](../mesh-capacity/). Mesh and material tables each grew from 128 to 1,024. Entity slots grew from 300 to 1,024. Count loaded submeshes and materials separately from live entities |
| Aircraft at origin, wrong side or no damage | [Path initialization](../friendly-plane-path-control/), [target selection](../friendly-plane-attack-v2/), [collision](../friendly-aircraft-collision-test/). Verify side, definition type, weapon, hit response and scoring separately |
| Mount left behind, wrong HP or self-hit | [Multiple stations](../multi-station-v8-patch/), [aircraft mounts](../all-ships-motion-test/), [impact feedback](../aircraft-gun-impact-test/). Check the owner after switching while a projectile is in flight |
| Ship route drifts | [Ellipse parser](../rotated-ellipse-patch/native_tail.c) and [speed parser](../ship-speed-option-test/ship_speed.c). Preserve ordinary events when extension tokens are absent. Test both directions at 1× before increasing speed |
| Spawns disappear or waits hang | [Instance IDs](../entity-identifiers/) and [carrier guards](../carrier-condition-test/). Record the event cursor, owner lifetime and scheduled tick. A skipped spawn cannot satisfy a later dependency |
| Eleventh gun absent, early defeat or stale radar | [Gun storage and routing](../gun-pages-research/). Check allocator, input, selected station, ammo, ownership, radar and teardown. Test last survivor in slot 20, then reload twice |

The control **W** moved its cheat to **Z** to free the second bank. Yellow digits denote inactive second-bank guns and green marks the selected gun. Earlier paging experiments used PgUp/PgDn and middle mouse. The widescreen console shows both banks. Keep defeat and medal logic separate. Allied Forces now tests at least 75% survival with a zero-total guard. Purple Heart and the ten-position survival medal still inspect the original ten. Test immediately below, at and above the threshold.

## Rendering, input and simulation

The game issues D3D8 calls. The local wrapper translates them to D3D9. GPU copy-engine activity alone cannot identify which GPU renders a frame. Compare like-for-like executable paths, driver preferences, monitor, wrapper and overlays. DxWnd's FPS overlay correlated with frozen visuals while sound and firing continued. Reproduce with F11 first. Frequent focus-loss input errors alone did not establish the cause.

In [terrain-minimap-design](../terrain-minimap-design/) start with `terrain_plugin.c` and `terrain_hooks.s`. Trace `native_scene.c` for the wider projection, `native_hud.c` and `wide_station_hud.c` for artwork and `scaled_cursor.c` for input. An 800 × 600 logical menu maps to a centered 1440 × 1080 region, with 240 pixels on either side at 1920 × 1080. Apply the inverse transform to hit testing. The full console and corner overlays have separate anchors. Compare the same camera at 4:3 and 16:9. Side visibility should increase while center objects retain their proportions. Check pause/resume, mission selection, alt-tab, cursor confinement and SFX volume.

`frame_rate.c` separates frame pacing from simulation. The 120 Hz experiment has about 8.33 ms per update and limits catch-up to four steps. Do not assume arbitrary refresh rates are safe. Compare **elapsed seconds** against 60 Hz for ship speed and rocking, aircraft turns, yaw and zoom, projectile travel and cadence, wreck momentum and torpedo blinks (50 ms). Validate tilted X/Z mounts by comparing reticle, impact and both aim limits. That last check is still open.

### Profile before changing collision

Update `0x4A1440` and draw `0x4A1850` are separate. Update landmarks include script `0x4A15CF`, entities `0x4A15DB`, collision `0x4A15E7` and player `0x4A1602`. Compare fresh Christmas Island, busy Guadalcanal and Christmas Island again. Record build hash, level data revision, wave, elapsed time, live counts, pair calls, per-stage time and FPS. A custom stress level is not reproducible with the retail level name alone.

* Heavy scenes have reached roughly 18–25 thousand pair calls and 5–8 ms per tick. [collision_pass.c](../mesh-capacity/collision_pass.c) already excludes some native no-op pairs. A callback can remove or change a later slot. Preserve execution order and revalidate before dispatch.
* Proposed experiment only. At the pair pass near `0x45F332` compare a conservative spatial filter against the native candidate sequence in shadow mode. Cover swept paths, large hulls, moving targets and boundary crossings. Record would-be dropped hits before enabling rejection. Compare impact order, HP, score and removals. Earlier fast builds could silently lose hits.
* A separate slowdown persisted after dense scenes. Trace `0x4A169B` → `0x436350` → `0x436E50`. Native deferred 3D listener commits could block for tens of milliseconds. Reducing frequency or unloading alone did not reliably cure it. The stereo variant retains playback, skips those commits and applies distance attenuation and pan. Check the 64 one-based buffer slots and cleanup around `0x435860`. Compare stereo logs during a full turn and after level exit. Numeric pan changes cannot prove speaker balance.

## Maps and assets

Use [level-editor](https://github.com/RammasunW/Pacific-Gunner-Editor-Tools/tree/level-editor) for event order, aircraft spawn estimates and WebGL preview. Pair each area script with its matching heightmap and path data. Follow formation offsets, bounds and ground clearance before comparing a spawn to the first waypoint. Branch previews are possible routes. Verify in game with one aircraft, then a formation. View a terrain radar from two fixed guns and a moving deck. The dark land and translucent sea should rotate and clip with the radar markers.

Use [map-importer](https://github.com/RammasunW/Pacific-Gunner-Editor-Tools/tree/map-importer) for Pearl Harbor: Strike at Dawn grids. See [setup](../README.md) and [research](../phsad-research/). Selection text supplies bounds and settings. The source RAW supplies heights. Keep gameplay height samples aligned with tiled visual meshes. Optional exterior tiles extend only the view. Preserve land, deepen offshore water toward −400, check the shoreline and sink a large ship. Experimental 400² and 1,200² grids need matching executable changes.

Model conversion is independent. Check texture transforms and wrapping before atlas packing, preserve alpha, validate propellers and thin rigging, then fit collision to local mesh bounds. Check carrier decks with actual impacts. Test one mesh and material set before loading a fleet. Avoid committing extracted assets, personal saves, dumps or unredacted runtime logs.
