# Build the current Windows test variant

1. Place your existing modded test installation in `twenty-gun-position-test/game/`.
2. Include its `PacificGunner-radar-diagnostic.exe`. The required SHA-256 is `951A291173799105465D887032BEEAC0A91B23AA8D5545F181E9391EADBB8CBB`.
3. Keep the game resources, the 32-bit crosire `d3d8.dll` and your custom HUD artwork in that installation. The full-width HUD expects `Resource/ui/ui_console2.bmp` at 1920 × 135 pixels.
4. With Python and 32-bit MinGW GCC on PATH, run `.\mesh-capacity\build.ps1 -D3D9WrapperTest` in PowerShell. To use a different Python interpreter, pass `-Python` and its path.
5. Start `Experimental 1920x1080 D3D9 wrapper test.exe` in the game folder. The same build creates the companion DLL and game executable.

The other patch folders and `phsad-research/` preserve earlier development sources. Their scripts can depend on the corresponding test installations, fixtures and local paths. A build starting from an untouched retail executable is still a packaging task.

## Stereo audio and profiling

Complete steps 1–4 above. Keep both the diagnostic baseline and the resulting widescreen executable in the game folder. The audio build checks the widescreen executable against SHA-256 `3EC64022EBD44DB0E8BD874741A4916BD3112822D37A50E789BC4E55BC767C8F`.

From the repository root, run the following in PowerShell.

```powershell
.\gun-pages-research\build-twenty-defeat-fix.ps1 -StereoAudio
```

Launch `Profile 120 Hz stereo audio.exe` from `twenty-gun-position-test/game/`. Keep `terrain-stereo.dll` beside it. The original widescreen launcher still selects its own DLL.

For a comparison build, replace `-StereoAudio` with one of `-DistanceAudio`, `-NoAudioCommits`, `-Audio30`, `-Audio60`, or `-UpdateProfile`. These select distance only, skipped spatial commits without replacement, 30 or 60 Hz native commits, or the original simulation profiler, respectively.

To check mission transitions, play Christmas Island, load a busy level, and return to Christmas Island. Rotate the gun past an audible engine. Check these files in the game folder.

- `simulation-stereo.log` records two-second samples of FPS, simulation ticks, update costs, CPU readings, volume and pan changes, and errors.
- `stereo-playback.log` records per-sound playback masks. It includes local paths, so review it before sharing.
- `stereo-transitions.log` appends cleanup results. Check for `unmatched=0` and `remaining3d=0` after each exit.

The first two logs restart on each run. CPU counters depend on Windows support. Reported MHz can stay at nominal frequency even during boost.
