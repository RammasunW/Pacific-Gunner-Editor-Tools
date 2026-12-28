# Stereo 120 Hz preview for Windows

Suggested milestone **v0.1.0-preview**, based on source `799dd90`. This is a private transfer recipe for an existing working build. A public source preview can ship the repository and documentation. Keep the game executable, game art, imported assets, personal data and the staged folder out of public uploads.

## Transfer to another copy

Start with a separate writable copy of the same retail installation. The reference retail `PacificGunner.exe` has SHA-256 `970FA957E8D53CF15A2917C083B2E285B42310797B4EDB24B43CEDA61E9988CA`. Back up saves and any conflicting files, especially an existing graphics wrapper. Exit the game. Merge these seven files into the copy, retaining the two subpaths.

| Relative path | Purpose |
|---|---|
| `Profile 120 Hz stereo audio.exe` | Start here. Selects the stereo plugin |
| `PacificGunner-wide-d3d9-test.exe` | Patched x86 game selected by the launcher |
| `terrain-stereo.dll` | Runtime hooks including audio, HUD and profiling |
| `libgcc_s_dw2-1.dll` | 32-bit MinGW dependency of the plugin, sometimes only on the build PC's PATH |
| `d3d8.dll` | x86 [d3d8to9](https://github.com/crosire/d3d8to9) v1.16.0, requires the x86 Microsoft Visual C++ v14 runtime |
| `Resource/ui/ui_console2.bmp` | 1920 × 135 twenty-position console |
| `Resource/ui/pg_radar_128.tga` | Sharpened radar artwork, stock radar fallback available |

Keep the destination's original executable, `PacificGunner.dat`, resources, levels, configuration, scores and campaign saves. No PHSaD installation or model pack is needed for original missions. Omit all old launchers, alternate plugins, diagnostic baseline, build tools and logs. Leave customized `model.dat`, `enemy.dat`, `friend.dat`, weapons, paths and stress missions behind. Engine support alone does not add aircraft definitions or change mission content. Merge individual data edits separately using the [scripting guide](SCRIPTING.md).

### Stage from a working installation

From the repository root in PowerShell, point `-Game` at the working source. Choose a **new** directory outside the repository. Supply `-GccRuntime` with the full DLL path if it isn't beside the game or GCC.

```powershell
.\tools\Stage-LocalOverlay.ps1 -Game .\twenty-gun-position-test\game -Destination ..\PG-local
```

The [allowlist and SHA-256 checks](../tools/Stage-LocalOverlay.ps1) pin this particular build. Rebuilt binaries may differ. Review changes and dependencies before updating the hashes. Copy the contents of the staged folder into the test copy. Launch from the game directory without DxWnd. To undo, discard that test copy after preserving any wanted saves.

### Acceptance checks before calling it stable

1. Test on a machine without MinGW on PATH. Verify launcher startup, complete campaign UI, 1920 × 1080 view, cursor capture, F10 pause/resume and F11 FPS. Check single-monitor placement as well as dual displays.
2. Play Christmas Island, a busy mission, then Christmas Island again. Rotate past an engine, fire at a target, change levels and inspect [audio logs](../BUILD.md). Check frame pacing and hit registration separately.
3. Use a separate twenty-station fixture to test both key banks, ammo, HUD and survival after losing the first ten guns. Keep fixtures out of the overlay.
4. Before public binary distribution, provide a reproducible patch from a verified retail executable, resolve artwork redistribution, include applicable runtime and wrapper license notices, and make profiling opt-in. The [current build](../BUILD.md) still requires an intermediate patched executable. The launcher writes logs that can contain local paths.
