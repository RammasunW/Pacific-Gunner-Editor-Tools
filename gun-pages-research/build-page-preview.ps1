$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..").Path
$game = Join-Path $root 'ellipse-speed-comparison-test\game'
$base = Join-Path $game 'PacificGunner-radar-diagnostic.exe'
if ((Get-FileHash $base -Algorithm SHA256).Hash -ne '951A291173799105465D887032BEEAC0A91B23AA8D5545F181E9391EADBB8CBB') { throw 'Unexpected baseline executable' }
Push-Location $root
try {
    & gcc -std=c99 -O2 -Wall -Wextra -Werror -DGUN_PAGE_PREVIEW -shared terrain-minimap-design\terrain_plugin.c terrain-minimap-design\terrain_radar.c terrain-minimap-design\terrain_hooks.s gun-pages-research\page_preview_hook.s -o (Join-Path $game 'terrain-gunpage-preview.dll') -lm
    if ($LASTEXITCODE) { throw 'Preview plugin build failed' }
    & gcc -std=c99 -O2 -Wall -Wextra -DGUN_PAGE_PREVIEW terrain-minimap-design\terrain_window_launcher.c -o (Join-Path $game 'Preview page indicator.exe')
    if ($LASTEXITCODE) { throw 'Preview launcher build failed' }
    Get-FileHash (Join-Path $game 'terrain-gunpage-preview.dll'),(Join-Path $game 'Preview page indicator.exe') -Algorithm SHA256
} finally { Pop-Location }
