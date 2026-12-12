# Leyte terrain probe

Open the executable inside this folder's game copy and load Game 1. Select
**Leyte Terrain Probe** on the battle map. This copy points both the original
Leyte Gulf location (27) and the previously accessible Area Alpha slot (7) at
the probe, so either entry runs the same test. Keep the game's LOD set to high.
Three islands sit ahead on the positive Z side. Look for the twin peaks
on the left, the crescent bay on the right, and the rocky outcrop beyond
the channel. The test spawns the same terrain in either encoding.
The copy is set to binary by default. Quit the game and run
`py build_probe.py --format txt` from this folder to switch to text, or use
`--format bin` to switch back. Both versions use the stock e_beach shader.

## Findings from this executable

- The height loader reads 40,000 signed integer tokens. The shipped files
  arrange them as 200 rows of 200 columns and end with an end: marker.
  Columns increase with world X and rows increase with world Z. Mesh
  coordinates use (X, height, Z).
- The game converts each axis to an index with
  clamp(truncate_toward_zero(coordinate / 50) + 99, 0, 199). It reads the
  single integer at that index. The origin cell spans -50 to +50 on both
  axes. Interior cells away from the origin are 50 units wide, and the
  outside cells extend through clamping. The viewer's existing contour
  extent spreads 200 sample positions evenly across -5000 to +5000 and
  draws interpolated contours, so that preview cannot serve as the exact
  collision overlay.
- In the gun variation executable, the loader is at 0x004B0140, the
  height reader is at 0x004A6D80 and the truncation helper is at 0x00513518.
  Callers apply additional rules, including clamping negative heights to
  zero in some paths. The stock terrain entity used as the template has
  collide = 0. Live projectile and movement checks are still needed.
- The Windows 32-bit DirectX file parser accepted both files with the
  standard mesh templates embedded in the game. Each file parsed as a mesh
  with two child objects. In the earlier single-island live comparison,
  binary rendered the textured island. With text selected, the island was
  invisible while projectile impacts still occurred. Use binary for
  visible terrain exports. The three-island binary mesh passed the parser
  check with 5,740 vertices and 11,178 triangles. Exact shoreline and
  collision alignment remain to be checked in-game.

## Authoring and verification

Use the integer grid as the single source of truth. Let the viewer paint
heights or resample a grayscale image into that grid with explicit minimum
and maximum heights and a known row orientation. Show the game's sampled
land mask in the preview. Export the map and a UV-mapped mesh from the same
grid, and wire both into a separate game copy with unique asset names. For
this procedural probe, both outputs sample the same elevation function.
The game map stores rounded heights at cell centers. The render mesh uses
a denser, smoothly shaded surface, so the visible shoreline and ground can
differ from the sampled gameplay surface inside a cell.

For the live check, look ahead and verify that the island renders in each
format. Compare impacts on water, near the shore, and on the slopes.
Repeat with the island entity removed from the test script while keeping
the map in place, and with a flat water map while keeping the mesh. Those
controls separate terrain sampling from rendering and entity collision.

Run build_probe.py with Python to regenerate the probe inside its game copy.
It reads the original game files as inputs. The optional check_mesh.c can be
compiled as a 32-bit Windows executable and takes the game executable followed
by one or more mesh paths. Its embedded-template offset is specific to this
gun variation executable.
