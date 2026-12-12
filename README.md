# PHSaD terrain importer for Pacific Gunner

Convert terrain elevations from *Pearl Harbor: Strike at Dawn*, a separate World War II flight-combat game, into a Pacific Gunner heightmap and matching visible terrain. [Original PHSaD game credits](https://www.mobygames.com/game/42314/pearl-harbor-strike-at-dawn/credits/windows/)

## What you need

- Python 3 with Tk for the desktop importer.
- The selected region’s original `.raw` file from your own PHSaD `Terra` directory. The source game can stay closed. Iwo Jima, for example, uses `iwo.raw`.
- A Pacific Gunner installation for play and for the game definition templates used by complete-package export. Heightmap-only export only needs the source terrain.

## Convert a selection

1. Run `python make_terrain_viewer.py "path\to\Terra"` and open the resulting `terrain-viewer.html` in your browser. This local file contains the elevation data you supplied.
2. Pick a region and size, then click the map to copy its selection. The optional mesh margin extends the visible terrain beyond the central collision area.
3. Run **Import PHSaD Terrain.cmd** or `python terrain_importer_gui.py`. Paste the selection, choose **Save heightmap only** or **Save complete package**, and select the `Terra` directory. Package export also asks for the Pacific Gunner folder.
4. For a complete package, follow the generated `README.txt` to add the `.map`, DirectX `.x` tiles, and definition and script snippets to a level.

Install in Iwo test requires the separately prepared Iwo test installation. Manual package installation works with the stock-size map format. The playable square is 10,000 × 10,000 game units, and water deepens from about −50 near land to −400 offshore. Aircraft and ship models use a separate conversion workflow.

Use `python import_selection.py --help` for the command-line options or run `python -m unittest test_sea_depth` to check bathymetry.
