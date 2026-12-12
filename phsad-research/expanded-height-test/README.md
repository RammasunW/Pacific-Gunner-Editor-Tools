# Expanded height-grid experiment

Launch game/PacificGunner-expanded-height.exe through the usual Pacific Gunner setup, not the original executable in this copy. Load Game 1, then select Iwo Jima - Water Off (Iwo Jima slot) or Iwo Tiles - Water On (Leyte slot). The water-off version makes the test hill easier to inspect. This is a separate game copy; the previous Iwo test remains untouched.

The experiment replaces the 200x200 height buffer with a separate 400x400 buffer and patches the loader, height reader, and height setter in this specific gun-variation executable. It retains 50 game units per index. The original lookup's truncation and edge clamping remain, with center index 199; the nominal area is approximately -10000 to +10000 on both axes. Existing Iwo samples occupy the middle 200x200 cells. The expanded test heightmap must be used with the patched executable; The stock level entries in this test copy now reference generated 400x400 adaptations of their 200x200 maps. Each adaptation preserves every stock cell at its original world position and replicates edge values outside the old grid. The loader itself still expects 400x400 files, so newly added stock-size maps must also be adapted. In-game compatibility for stock levels remains unverified.

The additional test hill is centered at x=7000, z=0, past the former positive X limit. It has a corresponding visible mesh and height data. The east observer is directly above the test hill at (7000, 500, 0), and the northeast observer is nearby at (7000, 250, -1400). Five other observers are beyond the old boundaries over flat water or ground, and the high observer remains at the center. Turn toward the hill and fire at it, then at adjacent flat ground, comparing visual impacts. The island is a visual landmark as a separate check that the central area still loads. The test does not prove that every gameplay or rendering subsystem supports the expanded area.

The patch was checked against original instruction bytes and disassembled; the generated grid has 400 rows of 400 values, preserves the original center, and has a distinct outside hill. The DirectX parser accepted the test mesh. No in-game test has been performed. Treat crashes, missing visuals, incorrect impacts, or unexpected movement outside the old bounds as test results. No production compatibility is claimed.

build_expanded.py rebuilds this copy using the earlier Iwo test's executable and the Leyte mesh writer; it is not necessary to run before playing.

The daytime sky mesh is enlarged 1.5 times for the expanded test. Gun-position number offsets on the minimap use 10% of their former scale; this does not change world positions or claim to rescale every radar marker. These display changes have been checked in the files and executable but still need an in-game check, including whether the sky remains visible at a distance.

The original stock .map files remain present and unchanged. The adapted copies have an x2_ prefix.
