# Build the current Windows test variant

1. Place your existing modded test installation in `twenty-gun-position-test/game/`.
2. Include its `PacificGunner-radar-diagnostic.exe`. The required SHA-256 is `951A291173799105465D887032BEEAC0A91B23AA8D5545F181E9391EADBB8CBB`.
3. Keep the game resources, the 32-bit crosire `d3d8.dll` and your custom HUD artwork in that installation. The full-width HUD expects `Resource/ui/ui_console2.bmp` at 1920 × 135 pixels.
4. With Python and 32-bit MinGW GCC on PATH, run `.\mesh-capacity\build.ps1 -D3D9WrapperTest` in PowerShell. To use a different Python interpreter, pass `-Python` and its path.
5. Start `Experimental 1920x1080 D3D9 wrapper test.exe` in the game folder. The same build creates the companion DLL and game executable.

The other patch folders and `phsad-research/` preserve earlier development sources. Their scripts can depend on the corresponding test installations, fixtures and local paths. A build starting from an untouched retail executable is still a packaging task.
