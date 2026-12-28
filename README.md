# Pacific Gunner Mod and Editor Tools

A Windows mod of *Pacific Gunner*, with a level editor and a terrain importer. The mod expands selectable gun positions, adds friendly aircraft and scripted ship movement, and introduces widescreen rendering and a terrain minimap. The tools work with stock levels and with levels that use the new script options.

## Guides

- [Transfer the stereo preview without imported models](docs/RELEASE.md)
- [Script reference and tutorials for friendly planes, mounted guns and conditional spawns](docs/SCRIPTING.md)
- [Contributor handoff for rendering, timing, sound, collision and maps](docs/HANDOFF.md)
- [Retail memory layout, local co-op and offline aiming research](docs/RETAIL.md)

## Game changes

- **20 selectable gun positions.** The widescreen console shows both banks with ammo and health. Use **1–0** for positions 1–10 and **Q–P** for 11–20. The minimap labels both banks, and defeat checks include all 20 positions.
- **Friendly aircraft.** Spawn friendly formations on aircraft paths, give them weapons that can damage enemies, and attach selectable guns to named aircraft. Friendly planes appear as dark purple dots on the minimap.
- **Moving ships and attached stations.** Set per-ship speed and circular or rotated elliptical routes. Multiple stations can follow one moving ship. Guns mounted on ships or planes share the parent’s health.
- **Widescreen and presentation.** The current test build renders a wider 3D view at 1920×1080. It has a translucent terrain minimap, a built-in FPS readout, and fixes for cursor handling and audio preferences when switching windows.
- **Engine and campaign fixes.** Mesh, material, and entity capacities are raised to 1,024 each. The Allied Forces medal now checks for at least 75% survival among counted friendly units.

See [Changes from the original game](CHANGELOG.md) for the script extensions, PHSaD imports, compatibility notes, and experiments that still need testing.

## Running the current test build

For the latest audio test, start **Profile 120 Hz stereo audio.exe** with **terrain-stereo.dll** in the same game folder. It uses the gun’s position and viewing direction to adjust engine volume and stereo balance. It also unloads spatial effects on mission exit and logs performance. [Build the stereo variant](BUILD.md#stereo-audio-and-profiling) after building the widescreen executable.

Use a separate copy of your Windows installation of *Pacific Gunner* for the mod and back up your saves. The earlier **Experimental 1920x1080 D3D9 wrapper test.exe** remains available for comparison. Both launchers run **PacificGunner-wide-d3d9-test.exe** with their respective patch DLLs. **F10** pauses or resumes gameplay and **F11** toggles the built-in FPS readout during a mission.

The development build uses crosire’s **d3d8to9** wrapper to translate the game’s Direct3D 8 calls to Direct3D 9. The 120 FPS render cap and 120 Hz simulation have been exercised in gameplay, with performance depending on the graphics adapter and the number of active entities. The launcher targets a secondary monitor when one is available. Reports of missing campaign-map UI and poor performance on some dedicated-GPU configurations still need follow-up.

The current development build uses `mesh-capacity/build.ps1 -D3D9WrapperTest` with Python and a 32-bit MinGW toolchain. It expects the matching `PacificGunner-radar-diagnostic.exe` baseline and the resources from the existing test installation. A reproducible setup starting from a clean retail copy is still a packaging task. [Build prerequisites and steps](BUILD.md)

## Level editor

Open **Run Map Viewer.cmd** and select the game folder. The editor uses that installation’s level scripts, terrain maps, placements, aircraft paths, and entity definitions. Edit placements in 2D or use the browser-based 3D preview to inspect terrain and models. The editor can insert and remove spawns, estimate friendly and enemy aircraft starts, edit ship routes and speed, attach guns to ships or aircraft, and reorder up to 20 gun positions.

## Terrain importer

*Pearl Harbor: Strike at Dawn* (PHSaD) is a separate 2001 Windows arcade flight-combat game set in the World War II Pacific theater. Its terrain elevation grids are the source for this importer.

**To generate terrain, you need the selected region’s original `Terra/*.raw` file from your copy of PHSaD.** For example, importing Iwo Jima requires `Terra/iwo.raw`. The importer reads that file directly, so a copy of the extracted file is enough and PHSaD does not need to be installed or running. The text copied from the terrain viewer contains selection coordinates and settings. The elevation samples come from the `.raw` file.

1. Select a square region in the PHSaD terrain viewer and copy its selection text.
2. Open **Import PHSaD Terrain.cmd**, paste the selection, and choose **Save heightmap only** or **Save complete package**. A complete package includes the Pacific Gunner `.map`, tiled DirectX `.x` meshes, and snippets for the level and game data files.
3. Follow the generated instructions to add the terrain to your Pacific Gunner installation. The development copy also offers **Install in Iwo test** for its dedicated test setup. Once a package is generated, playing the resulting Pacific Gunner level requires only its converted assets.

The importer preserves source land elevations at their configured scale, deepens open water toward −400 game units, and can extend visible terrain beyond the playable selection. The map-importer branch includes setup instructions for choosing the PHSaD `Terra` directory and Pacific Gunner game files.

## Repository branches

| Branch | Contents |
|---|---|
| `main` | Game patch sources, build instructions, and the change log |
| [`archive/original-tools`](https://github.com/RammasunW/Pacific-Gunner-Editor-Tools/tree/archive/original-tools) | The existing GitHub history, including the original map viewer, map mixer, and Chinese README |
| [`level-editor`](https://github.com/RammasunW/Pacific-Gunner-Editor-Tools/tree/level-editor) | The current 2D and 3D level editor, tests, and usage documentation |
| [`map-importer`](https://github.com/RammasunW/Pacific-Gunner-Editor-Tools/tree/map-importer) | The current PHSaD terrain importer, bathymetry tools, and usage documentation |

This repository contains patch and tool sources. Use your own copies for the original Pacific Gunner files and any PHSaD terrain data you want to convert.

## Credits

- **RammasunW** created the original editor tools, directed the mod, and tested builds in-game.
- **OpenAI Codex (ChatGPT)** assisted with game analysis, patch and tool development, diagnostics, testing, and documentation.

## References

- **Original editor tools.** The original `mapview.py` and `mix_map.py` are preserved in the repository history. [Original tools at the pre-mod commit](https://github.com/RammasunW/Pacific-Gunner-Editor-Tools/tree/52d4473a187d84dc1bee64d4fb169dc867ef8bf2)
- **Pacific Gunner.** The retail Windows game and its data are the baseline for the patches, level statistics, and editor. [Original Windows game credits](https://www.mobygames.com/game/36649/pacific-gunner/credits/windows/)
- **Pearl Harbor: Strike at Dawn.** The original Windows game supplied the `Terra/*.raw` elevation grids and the aircraft and ship assets used in the conversion experiments. [Original Windows game credits](https://www.mobygames.com/game/42314/pearl-harbor-strike-at-dawn/credits/windows/)
- **d3d8to9 by crosire.** The Direct3D 8-to-9 wrapper used by the widescreen test build. The local `d3d8.dll` identifies itself as d3d8to9, file version `1.16.0.0`. [Upstream project](https://github.com/crosire/d3d8to9)
- **DirectX `.x` format.** The terrain importer writes meshes in this format, and the 3D editor reads the supported text and binary variants. [Microsoft’s DirectX X file documentation](https://learn.microsoft.com/en-us/windows/win32/direct3d9/x-files--legacy-)
