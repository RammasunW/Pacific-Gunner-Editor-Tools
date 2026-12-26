# Changes from the original Pacific Gunner

## Stereo audio and simulation profiling

- Added an optional 120 Hz test launcher that skips DirectSound's deferred 3D commits. In earlier tests those calls sometimes blocked the game thread for tens of milliseconds.
- Spatial effects use pan-capable buffers with software-calculated distance attenuation and stereo balance. The mix updates at 30 Hz, preserves the game's SFX volume and limits the opposite channel reduction to 12 dB. If buffer conversion fails, the profiler records the fallback. Native 3D effects such as Doppler are not reproduced.
- Stop and unload tracked gameplay spatial sounds when a mission ends. Pausing keeps the sounds allocated. Menu music and interface effects remain available.
- Added per-entity and call-site timings, collision workload, sound buffer lifetime and playback tracking, CPU counters, and side-by-side diagnostic launchers. Heavy combat can still be limited by collision checks.
- Christmas Island testing confirmed successful pan writes in both directions and cleanup on exit. Physical speaker orientation still needs listening verification.

This record covers the current integrated test build and the separate reSunshine and PHSaD prototypes that led to it. Gameplay findings are identified where available. A source check, parser check, or diagnostic trace establishes only the behavior it observes.

## Aircraft and air combat

- Enabled `event_add_entity3` with the `friend` faction. Friendly aircraft use the existing path and formation initialization instead of spawning at the origin. Their definitions can still live in `enemy.dat` because the aircraft loader reads from it.
- Added dark-purple friendly-aircraft radar dots. Earlier prototypes tested several palette and rendering approaches before settling on purple.
- Changed friendly fighter targeting to admit enemy aircraft, ships, and ground structures. Switched aircraft used in the fighter tests from enemy armament to `friend_plane_machine_gun`. Wildcats were observed forming up and attacking enemy targets. Cruiser, bunker, and aircraft traces recorded health and state, with limited ability to attribute hits to specific projectiles.
- Enabled enemy fighters and enemy ships to engage friendly aircraft. Expanded friendly-aircraft hitboxes and player projectile collision. Friendly-aircraft destruction was confirmed in gameplay. Aircraft variants and per-weapon interactions still merit testing.
- Added bomber and torpedo attack classes and surface-target filtering. Friendly bomber behavior was observed in a focused test. PHSaD payload experiments extended the original bomb and air/water torpedo name checks and the approach routine to friendly payloads. TBF release, the transition into water, and damage to the intended ship remain separate verification items.

## Ships and selectable stations

- Added optional `speed=` to `event_add_entity` and `event_add_entity_gun` for moving ships. The value is a multiplier on forward movement. Omitting it gives 1× and supplying it alone leaves a stationary ship stationary. Ship speed and turn limits still affect how closely a ship follows its route.
- Added circular and elliptical ship paths with center, radii, direction, and optional rotation. Earlier turn-rate tests explored `move=turn`, which remains supported for existing scripts. The speed-comparison level uses ellipses and includes 8× and 20× PT boats.
- Reduced pitch and roll to 25% of the original movement-controller angles for friendly and enemy ships, with `a_lcs` and `j_lcs` retaining stock rocking.
- Defined friendly `a_lci` and enemy `j_lci` using the unused LCI model, with bounds derived from the model.
- Added `gun_type=` overrides and multiple stations on a named parent through `attach_to=`. Attachment support covers stationary and moving ships and named friendly aircraft. Ship stations follow hull movement and rotation. Aircraft stations follow their plane, share its health, and omit the independent placeholder structure.
- Kept the plane visible from its attached station. Added protections for the firing platform and for switching into a friendly station before a player projectile arrives. Friendly fire remains possible from another compatible station.
- Routed damage to an occupied aircraft’s gun display, impact sound, and damage-scaled camera shake. Aircraft gun test levels use short delays and give the guns ammunition after creating them. Higher health values used in those scenarios are test tuning.

## Gun HUD and campaign fixes

- Expanded the original ten selectable positions to twenty, including allocation, ownership, firing, ammo, health, radar, death, and level cleanup paths. Fixed mission defeat when positions 1–10 are gone and a position in 11–20 survives.
- Added an initial paged HUD with **Page Up/Page Down**, a page indicator under the score, and independent text color so the indicator stays green at low ammo. Added compact two-digit radar numbers and kept both banks’ radar labels visible across page changes.
- Added direct **QWERTYUIOP** selection for positions 11–20, alongside **1–0** for positions 1–10. Middle mouse toggles the paged HUD view in builds that show a single bank. Moved the original **W** cheat key to **Z**. The 1920×1080 console uses `ui_console2.bmp` to display all twenty positions, with yellow numbers for the unselected second bank and green for the current gun.
- Corrected the Allied Forces medal to award when at least 75% of counted friendlies survive. The calculation avoids the original integer truncation and handles a zero total. The patched check was tested against boundary cases. The Purple Heart and the ten-position survival medal still examine the original ten positions.
- Documented all ten medal criteria, cumulative enemy-ship milestones, original level statistics, and campaign-map research. These investigations are separate from gameplay changes.

## Rendering, input, and performance

- Added a terrain layer to the minimap with dark-green land, gray sea, transparency, circular clipping, and rotation and position tracking for the active gun. Moving and switching stations updates the terrain view alongside the existing markers.
- Built 1440×1080 4:3 and 1920×1080 widescreen variants. The wide renderer expands the horizontal field of view and applies separate UI placement. Mission text and the minimap sit in the top corners. Added HUD, text, and menu scaling and fixes for pause-menu placement and pointer mapping.
- Hid the Windows cursor in gameplay, restored menu cursor behavior across pause and resume, and confined it in the window during gameplay. Added **F10** for pause/resume and **F11** for the in-game FPS readout. Filtered background DirectInput log noise and preserved the user’s SFX setting while the script temporarily mutes effects.
- Separated higher render-cap experiments from the dedicated 120 Hz simulation experiment. Corrected update-dependent ship translation and rocking, aircraft motion and turning, camera movement/zoom, and projectile motion. Torpedo radar colors alternate every 50 ms. Tilted gun camera, reticle, and barrel-vector patches are present in the current build and still need gameplay verification with an X/Z-rotated gun.
- Traced freezes to the DxWnd FPS overlay in the reported setup. The built-in counter gives an alternative. The 1920×1080 wrapper test can target a second monitor without DxWnd. Campaign-map UI omissions and driver/GPU-dependent performance remain open. Native Direct3D 9 and arbitrary refresh-rate simulation were explored as future directions.
- Raised mesh and material limits from 128 to 1,024 each and the entity limit from 300 to 1,024. Stress-tested `area_guad` with both factions’ aircraft and ships, varied guns, terrain and other objects. `area_phil2` exposed high mesh counts and performance issues in regular play. Correct textures above the old mesh limit were observed in gameplay.
- Added collision instrumentation and early rejection of entities that the original pair handler would immediately skip. The collision path still calls the native handler for eligible pairs and remains expensive with many active entities. Several timing diagnostics were run to preserve hits and debris motion while investigating frame drops.

## Level scripting

- Added named instances with `id=`, entity-specific wait conditions, and an enemy ship-count condition alongside the original aircraft-count checks. Repeated definitions can be monitored as separate ships.
- Added `requires_alive=` for one-time checks at scheduled spawns. The carrier test recorded one accepted aircraft spawn before the carrier sank and one skipped afterward. Aircraft already in flight keep their paths.
- General `if`/`else`, labels, jumps, subroutines, and loops remain design work. The existing event runner uses one-shot flags. There is no Vice City-style script runtime in the current build.

## PHSaD terrain and asset experiments

- Investigated PHSaD’s W2S scene hierarchy, W2G geometry, texture dependencies, transforms and material assignment. Converted geometry into DirectX `.x` models and created Pacific Gunner definitions based on corresponding stock classes.
- Built Iwo Jima and Leyte terrain comparisons, plus expanded-grid experiments at 400 × 400 and 1,200 × 1,200. The large-grid tests include Guam and a Philippines selection, with nominal coverage of roughly 60,000 game units at the original 50-unit spacing. Expanded grids require their corresponding executable patches. Adapted stock maps were prepared for those test copies, with in-game compatibility still to be established.
- Converted 16 aircraft across both factions. The imported sets include A6M, Ki-43, Ki-45, Ki-84, G4M, G8N, Ki-21, P-38, P-39, P-47, P-61, A-20, B-17, B-25, B-29, and TBF-3. Added a torpedo G4M variant and separate aircraft-identification, mixed-aircraft, and bomber/torpedo tests.
- Reworked aircraft materials into single RGBA atlases where practical to reduce mesh and material pressure. Applied source UV transforms and wrapping, adjusted propeller placements, replaced selected opaque rigging polygons with thin strips, and switched many meshes to binary `.x`. Some visual and collision details remain approximate.
- Prepared Akagi, Kaga, Yamato, Nagato, Chokai, Yukikaze, Yorktown, Iowa, Indianapolis, and Johnston. The separate TBoat asset was configured as an experimental hostile torpedo boat. Adjusted carrier flight-deck collision boxes and Yukikaze rigging. Fleet definitions inherit stock-class behavior and use fitted model dimensions.

## Editor and map importer

- Extended the original 2D map viewer to load the selected game installation, match scripts to terrain and paths, show event order, and edit or insert script spawns and placements. Added ship-route previews, speed controls, ID and requirement editing, and guarded saves that detect external file changes.
- Added estimated friendly and enemy formation spawn markers and first waypoints, with terrain clearance and the game’s path-initialization bounds. Route branches display as possibilities.
- Added numbered positions up to 20, ship and aircraft gun-attachment editing, and gun reordering. The editor can remap `event_add_ammo` where slot order is unambiguous. Scripts with delays, conditions, or other ambiguous slot changes still need a manual index review.
- Added a WebGL 2 preview sharing the desktop editor’s draft. It shows terrain, world meshes, models, routes, and markers, with placement and spawn editing. It reads supported text and binary DirectX meshes and BMP/TGA textures. Animation and live script execution are outside the preview.
- Added a PHSaD selection exporter for gameplay heightmaps, tiled visuals, definitions, placements and script entries. The exporter samples the actual visual mesh triangles for the interior collision heightmap and uses a coastal depth transition from about −50 to −400 over roughly 1,500 game units. A separate existing-map depth adjustment preserved land in the edited test map.
- The newer PHSaD importer allows extra mesh samples outside the selected area to extend the visuals. The gameplay heightmap stays tied to the selected area. Water-on and water-off copies, high observer guns, and generated install/export packages support terrain inspection.
