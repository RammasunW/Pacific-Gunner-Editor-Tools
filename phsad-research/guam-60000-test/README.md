# Guam: 60,000-unit height-grid experiment

Launch game/PacificGunner-guam-60000.exe through the usual Pacific Gunner setup and load Game 1. The Iwo Jima location is **Guam 60000 - Water Off**; the Leyte location is **Guam 60000 - Water On**. Both have eight observer positions spread around the island. They omit the sky entity. Use high LOD.

The patched executable loads a 1,200 x 1,200 grid with the original 50-unit spacing, giving nominal boundaries near -30,000 and +30,000 on each axis. The height loader, getter and setter use a separate 5.76 MB buffer. New gun-position label scaling is experimental. The grid, patch bounds, strides, references and four terrain meshes were checked, and the meshes were accepted by the game's DirectX parser; loading, speed, rendering and collision in game are not yet verified.

Guam comes from the southern landmass of PHSaD Terra/marianna.raw. Its approximately 40 x 50 sample bounds fit in the 60 x 60 sample window at the same provisional 1,000 game units per source sample used in the Iwo test. Water sentinel is changed to -50 and positive land raised to at least 25; the source heights are multiplied by 374/346, roughly matching the maximum value in Pacific Gunner's stock Guam height grid. The map and the four visual mesh tiles sample the same interpolation; they have different resolutions. Four tiles total 7,200 triangles. There are no buildings, airfields, mission objectives or imported PHSaD textures.

In this copy, 26 stock heightmaps are converted to x6_ files and their map entries point to those copies; the original cells and old edge-clamping behavior are represented in the larger grid. The executable itself does not automatically read arbitrary 200x200 or 400x400 files. Stock levels and compatibility remain untested in game. The prior expanded Iwo build is separate and unchanged.

The west observer is positioned at (-17500, 500, -13000), roughly 3,500 units west of the imported southern highlands peak, to make the mountains easier to inspect.
