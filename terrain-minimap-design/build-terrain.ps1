$ErrorActionPreference = 'Stop'
$game = (Resolve-Path "$PSScriptRoot\..\ellipse-speed-comparison-test\game").Path
$base = Join-Path $game 'PacificGunner-ellipse-speed-test.exe'
if ((Get-FileHash $base -Algorithm SHA256).Hash -ne '5AC6ACC138342F5E28C780290FE4DF629E87E3CE4491BDC4FE409438557179A8') { throw 'Unexpected baseline executable' }
$diagnostic = Join-Path $game 'PacificGunner-radar-diagnostic.exe'
if ((Get-FileHash $diagnostic -Algorithm SHA256).Hash -ne '951A291173799105465D887032BEEAC0A91B23AA8D5545F181E9391EADBB8CBB') { throw 'Unexpected diagnostic executable' }
Push-Location $PSScriptRoot
try {
    & gcc -std=c99 -O2 -Wall -Wextra -Werror terrain_radar.c test_terrain_radar.c -o test_terrain_radar.exe
    if ($LASTEXITCODE) { throw 'Sampler build failed' }
    & .\test_terrain_radar.exe
    if ($LASTEXITCODE) { throw 'Sampler tests failed' }
    & gcc -std=c99 -O2 -Wall -Wextra -Werror -shared terrain_plugin.c terrain_radar.c terrain_hooks.s -o (Join-Path $game 'terrain-minimap.dll') -lm
    if ($LASTEXITCODE) { throw 'Plugin build failed' }
    & gcc -std=c99 -O2 -Wall -Wextra terrain_window_launcher.c -o (Join-Path $game 'Play terrain minimap.exe')
    if ($LASTEXITCODE) { throw 'Launcher build failed' }
    Get-FileHash (Join-Path $game 'terrain-minimap.dll'),(Join-Path $game 'Play terrain minimap.exe') -Algorithm SHA256
} finally { Pop-Location }
