# Pacific Gunner level and map viewer

Install Python 3 with Tk and run `python -m pip install -r requirements.txt`. Start **Run Map Viewer.cmd** or run `python mapview.py`. Choose the game folder containing the Pacific Gunner executable and `Resource/data/move.dat`. Use a matching mod build for the extended script options.

## Load a level

1. Select **Load Level Script (.dat)** and choose a level file, for example `area_bonin.dat`. A stock name such as `area_bonin.dat` automatically selects the corresponding terrain from the current game copy. For a custom level that appears in the same folder’s `map9.dat`, its matching terrain loads automatically when the match is unambiguous. Otherwise, select the terrain using **Load Terrain (.map)**.
2. The viewer initially uses the current game copy's `move.dat`. If the level comes from a different game copy or uses changed points, select **Load Matching move.dat** and choose that game's file. **Unresolved Placements** lists point names that are missing or ambiguous in the selected file.
3. **Level spawns only** shows placements used by the script, including stationary ships and gunner positions. Guns are numbered on the map in script order, from 1 through 20; position 10 is labeled `10 (0)` because the game shows it as 0, and multiple guns at one placement are grouped in one label. Hover shows the page and number key. These are estimates of initial slot numbers: skipped spawns, destruction, and later spawns can change the actual runtime slots. A gun attached to a ship is shown at its parent ship's starting point; the moving ship will later leave that point. Guns attached to aircraft travel with their parent aircraft. A valid aircraft attachment has no fixed point on the 2D map. In Select mode, drag a marker to edit its underlying `move.dat` point; the viewer warns when multiple level events share that point. Hover over markers for details. The filter can match a point, entity, ID, or option. Use **Edit Level Spawns** for script settings. Uncheck the box to see the original full point display.
4. **Show Level Events** displays the script events in file order, including the new ship-count and identifier conditions. This is a description of the script, not a live execution trace. A marker indicates a defined spawn; it does not mean that entity is currently present, or that all spawns exist simultaneously.

## 3D preview

Load a level and its matching terrain and points, then click **Open 3D Preview** on the Map tab. The 3D editor opens in your default browser using WebGL 2. It shares the desktop editor’s in-memory level and points. Keep the desktop editor open while using 3D.

- Drag to orbit, Shift-drag or right-drag to pan, and scroll to zoom. Use **Focus on a placement** to inspect small models up close.
- Switch between **World meshes** from the level script and the **Heightmap** used for gameplay. The heightmap surface is smoothed for display, and large grids are downsampled.
- Toggle **Models**, **Routes**, and **Markers** independently. Ship ellipses are magenta and aircraft paths are amber. Select a plane to highlight its path in cyan, even with **Routes** off. Cyan and amber aircraft markers make friendly and enemy aircraft visible at map scale. Aircraft models show one estimated reference position per spawn based on the initial path. Missing models appear as markers, and the footer lists their names on hover. Attached guns are represented by their parent model.

Click a model or marker, or choose a spawn in the side panel. **Move on terrain** lets you click or drag to preview a new location. A terrain pick uses the gameplay heightmap, with floats placed at sea level. For exact adjustments, enter XYZ position and XYZ rotation in degrees. The 3D model updates as you type. **Apply placement** updates the shared draft, and **Cancel** or Escape discards the staged placement. The Map tab’s **Edit Point** dialog also offers all six values and previews valid edits in 3D. The editor asks for confirmation before changing a point used by multiple spawns.

Type a prefix in **Entity definition** to see names for the selected faction. Friendly scenery and friendly aircraft appear under **friend**, including aircraft defined in `enemy.dat`. In 3D, **Markers** shows estimated gun numbers in script order. Guns sharing a placement are grouped, and attached guns are labeled at their parent’s placement.

Use **Spawn properties** to edit the entity, route, aircraft path, or gun attachment. **Pick ellipse center** fills the route coordinates from the 3D view. **Preview** updates both views in place and keeps the current 3D camera and layers. **Apply spawn** keeps the draft. **Insert spawn** lets you choose the script position and use an existing point or pick and name a new one. Use the spawn list for events that share a model or lack a resolved position.

**Save level and points** uses the desktop editor’s existing save checks for both files. Prompts for saving and certain spawn or gun changes open in the desktop editor.

The preview reads text and binary DirectX meshes, game model definitions, and BMP or TGA textures. It uses one texture per mesh and simple lighting. Animations, full material and shader behavior, runtime spawn conditions, and flight behavior are outside this preview.

## Insert a spawn

In **Spawn editor**, click **Insert new spawn**. Select any event in the full event list, choose whether to insert before or after it, then enter the spawn command, delay, faction, entity definition, and placement. `event_add_entity` uses a point or float from `move.dat`; `event_add_entity_gun` also needs a gun and flag; `event_add_entity3` needs an aircraft path, formation and wave. The spawn is inserted into the in-memory level and selected in the editor, where you can add movement and an ID. Use **Save Level As** to write the script. Its position relative to waits and conditions matters; the editor does not simulate execution.

To make a new placement, use the Map tab's **Add** mode and click the map, then save `move.dat`. This adds a point, not a level spawn. Use its name as the placement when inserting the spawn. Loading a level enables the read-only spawn view; choosing **Select**, **Add**, or **Delete** automatically returns to point-editing mode. **Select** can drag a point, **Delete move point** removes a point, and **Edit Point** changes its name or angle. These controls edit `move.dat` entries and do not directly insert or delete script events.

Aircraft `event_add_entity3` references are aircraft-path names, not `move.dat` points. When an aircraft spawn is selected in Spawn editor, its path is highlighted in red. The Aircraft path field shows both the name and numeric ID and accepts a path name, an ID, or a dropdown choice. Path names and IDs are read from recognized executables in the selected game folder; path targets come from the matching `pth_area_*.dat` file. If no executable mapping is recognized or the matching path file is missing, the editor reports that it cannot resolve or highlight the path.

For a friendly or enemy aircraft, a cyan star shows the estimated initial formation reference position, and a red dotted line joins it to the first waypoint (a red circle). The friendly estimate applies to the patched game, which uses the same initialization as enemy aircraft. The estimate applies the 5,000-unit three-dimensional minimum distance from the origin, the 1,000-unit altitude cap, and clearance above the loaded terrain seen in the test executable. The editor warns if the calculated position before the game's terrain-clearance adjustment is below the loaded terrain, and shows the adjusted altitude. Formation-member offsets, steering and other runtime behavior are not simulated. Red dashed lines show the immediate possible next routes: `-1` chooses randomly between two path IDs and `-2` switches to one. These are possible route transitions, not a prediction of the actual flight; subsequent branches are not expanded.

For an aircraft, edit **Formation position** (`f0`–`f5` or `b0`–`b5`) and **Formation ID** as well as its path. Formation ID is the numeric field following the position, separate from the optional spawn Identifier. For any supported spawn, **Entity definition** changes its model/entity name in the spawn line; it does not change model.dat or the aircraft path file. Changes preview on the map, then require **Apply edit to level** and saving the level.

## Movement and conditions

**Speed multiplier** sets `speed=` for moving ship spawns created with `event_add_entity` or `event_add_entity_gun`. Leave it blank for the default 1× speed; values from 0 to 100 are accepted. Speed affects ships using float movement and requires a build with the ship-speed patch. It is not a speed in knots, and high values can cause a ship to overshoot its ellipse. Editing an aircraft path does not set ship speed.

Choose **Spawn editor** (or **Edit Level Spawns** on the Map tab), select an event by line number, and enter its identifier, required ID, and movement. Choose **circle** or **ellipse**, enter its center and radii, and choose the direction. A circle uses the X radius for both axes. Set **Rotation (degrees)** to turn the ellipse: positive angles rotate the X radius toward positive Z. Click **Pick center on map** and then click the map to set both center coordinates. Valid edits appear automatically on the map. Click **Apply edit to level** to retain the preview in the in-memory script, then **Save Level As** to write it. Editing a spawn preserves unrelated script lines and comments. The editor warns if an ID is already referenced or a required ID has no earlier spawn. Aircraft path spawns support identifiers and requirements; ship movement settings do not apply to them.

The selected spawn's route and position marker are cyan; other routes are magenta. For turn inputs the spawn marker is highlighted, since there is no defined route to draw.

### Multiple guns and weapon overrides

The spawn editor identifies gun stations in the event list; attached guns show an arrow and their parent ID. Select a friendly aircraft, a primary gunner ship, or one of its attached guns and click **Add gun to ship or plane**. If the parent lacks an ID, the viewer suggests one. The new event is inserted immediately after the parent event. For a ship, select its station and facing, then apply the edit. An aircraft gun starts with a .50-caliber weapon override; edit the gun type if desired. Add ammunition separately and save the level. Aircraft attachments require a game build with the aircraft attachment patch and the `ellipse_observer` placeholder in friend.dat. The placeholder does not represent a separate object at the aircraft's position. Use **Remove selected entity** to remove a gun or other spawn event from the level; this does not delete or alter its move.dat placement. A parent with attached guns cannot be removed until they are removed or reattached.

Insertion and removal can change the numbers assigned to later guns. Review the level's `event_add_ammo` commands and minimap labels. The updated game supports 20 active gun slots; the viewer warns when a script has more than 20 gun spawn events, though some may occur at different times. The original game remains limited to ten. Missing or later attachment IDs are also reported. A selected attached gun highlights its parent ship's route; individual hardcoded mounting offsets are not drawn.

To rearrange guns, select one in the spawn list and use **Gun earlier ↑** or **Gun later ↓**. These move it past the neighboring gun and, when the slots can be determined safely, swap the affected zero-based `event_add_ammo` references so ammunition stays with the same gun. If waits, intervening events, differing delays, conditional spawns, or early ammo commands make the result uncertain, the editor explains the consequence and lets you choose whether to reorder; ammo references then remain unchanged for you to review. A move that would put a gun before its required parent is blocked. Changes stay in memory until saved. Script-order numbers are not a prediction of the slots after guns are destroyed or skipped.

The **Weapon override** field writes `gun_type=`; blank keeps the station default. Overrides require the separate `gun-variation-test/game/PacificGunner-gun-variation.exe` build. Apply the edit, then **Save Level As**; the source file is not changed until saved.

A nonzero angle is saved as `rotation=45` (for example). The default gun-variation executable supports rotated routes; some older experimental executables do not. If rotation is zero the viewer omits it, retaining compatibility with the earlier ellipse patch.

The route is a guidance target. The spawn point and starting heading still come from `move.dat`; changing a route does not move or turn the spawn point. For a clean start, place the ship on the ellipse and orient it along the route using the point editor. A ship may not precisely follow a tight ellipse, depending on its speed and turning limits. The preview shows the defined route, not a simulation of its actual trajectory.

Movement definitions can be combined with `id=` and `requires_alive=`. IDs and requirements appear on the map, and all script events remain visible in **Show Level Events**. The viewer does not evaluate conditions, advance time, or determine which entities survive.

`move=ellipse` draws the defined ellipse and its direction. `move=turn` is a steering input, not a defined circular route, so the viewer marks the spawn and turn rate rather than inventing a path. **Toggle Ship Routes** hides or shows these overlays; **Zoom to Ship Routes** focuses on them. These are script definitions, not recorded tracks.

**Show Iwo Jima Test** loads the bundled example and map. It illustrates turn inputs on an enemy cruiser, a friendly cruiser, and a friendly gunner cruiser.

**Save move.dat As** updates only the point and float blocks edited in the viewer and preserves path definitions and other source data. If the loaded file has changed on disk since it was opened, the viewer refuses to overwrite it; reload before saving.

For the simpler workflow, **Save level and points** writes both the loaded level script and loaded `move.dat` to their current locations, after checking each for outside changes. It also applies the current valid spawn-editor preview. The separate **Save Level As (script only)** and **Save move.dat As** buttons remain available for creating copies. Stars next to the level or move.dat name indicate unsaved changes.

The tool was developed on Windows with Python 3.13. Parser tests: `python -m unittest -v test_movement_paths`. `smoke_viewer.py` exercises the graphical viewer with sample levels.

## Expanded heightmaps

**Load Terrain (.map)** automatically sizes the map from its grid. The viewer supports the original 200 x 200, the 400 x 400 experiment, and the 1,200 x 1,200 (roughly 60,000 x 60,000 game-unit) maps at 50 units per cell. The Philippines and Guam test maps can be selected from their respective game copies. Load the matching level script and move.dat from that same copy to show and edit its placements.

Terrain is shown as a nearest-sample raster rather than smoothed contours. Placement and drag heights follow the game's truncation and edge-clamping lookup, including the wider cell around the origin. The raster's uniform display is an approximation around that special origin cell and at the clipped map edges. Negative terrain is treated as sea level when placing points. These rules apply to the original and expanded builds; loading a larger map into the viewer does not make a stock executable support it.

### Pick a new spawn placement

In **Insert new spawn**, choose a point-based spawn command and click **Pick new placement on map**. The dialog temporarily hides; click the desired position on the map and enter a unique move.dat name. The game height grid determines the entry: water or zero height becomes a `float` at sea level; positive height becomes a `point` at the sampled land height. Load the matching terrain first. Press Escape to cancel the map pick. Aircraft spawns use paths and cannot use this point picker.

The point is staged until **Insert spawn** succeeds; closing the dialog does not create it. Once inserted, use **Save level and points** to save both the script and move.dat, or use the separate save-as controls. Existing overwrite and external-change checks still apply.

## Remove an entity from a level

In **Spawn editor**, select the spawn and click **Remove selected entity**. This removes that one spawn event from the level script and leaves its move.dat definition untouched, even if other spawns share it. Save the level to keep the change. Gun removals can change numbering; a parent with attached guns must have those guns removed or reattached first. The separate Map-tab **Delete move point** mode edits move.dat itself.
