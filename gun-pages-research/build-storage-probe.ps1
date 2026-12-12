$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..").Path
$game = Join-Path $root 'ellipse-speed-comparison-test\game'
$base = Join-Path $game 'PacificGunner-radar-diagnostic.exe'
if ((Get-FileHash $base -Algorithm SHA256).Hash -ne '951A291173799105465D887032BEEAC0A91B23AA8D5545F181E9391EADBB8CBB') { throw 'Unexpected baseline executable' }
Push-Location $root
try {
    & gcc -std=c99 -O2 -Wall -Wextra -Werror -DGUN_PAGE_PREVIEW -DGUN_STORAGE_PROBE -shared terrain-minimap-design\terrain_plugin.c terrain-minimap-design\terrain_radar.c terrain-minimap-design\terrain_hooks.s gun-pages-research\page_preview_hook.s gun-pages-research\extended_storage.c gun-pages-research\engine_lifecycle.c gun-pages-research\runtime_storage_probe.c -o (Join-Path $game 'terrain-gunstorage-probe.dll') -lm
    if ($LASTEXITCODE) { throw 'Storage probe plugin build failed' }
    & gcc -std=c99 -O2 -Wall -Wextra -DGUN_STORAGE_PROBE terrain-minimap-design\terrain_window_launcher.c -o (Join-Path $game 'Diagnose extra gun storage.exe')
    if ($LASTEXITCODE) { throw 'Storage probe launcher build failed' }
    Get-FileHash (Join-Path $game 'terrain-gunstorage-probe.dll'),(Join-Path $game 'Diagnose extra gun storage.exe') -Algorithm SHA256
} finally { Pop-Location }
