$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..").Path
$game = Join-Path $root 'ellipse-speed-comparison-test\game'
$base = Join-Path $game 'PacificGunner-radar-diagnostic.exe'
if ((Get-FileHash $base -Algorithm SHA256).Hash -ne '951A291173799105465D887032BEEAC0A91B23AA8D5545F181E9391EADBB8CBB') { throw 'Unexpected baseline executable' }
Push-Location $root
try {
    & gcc -std=c99 -O2 -Wall -Wextra -Werror -DGUN_PAGE_PREVIEW -DGUN_ALLOCATOR_PROBE -DGUN_AMMO_PROBE -shared terrain-minimap-design\terrain_plugin.c terrain-minimap-design\terrain_radar.c terrain-minimap-design\terrain_hooks.s gun-pages-research\page_preview_hook.s gun-pages-research\extended_storage.c gun-pages-research\index_offsets.c gun-pages-research\allocator_routes.c gun-pages-research\allocator_routes.s gun-pages-research\allocator_install_probe.c gun-pages-research\ammo_install_probe.c -o (Join-Path $game 'terrain-gunammo-probe.dll') -lm
    if ($LASTEXITCODE) { throw 'Ammo probe plugin build failed' }
    & gcc -std=c99 -O2 -Wall -Wextra -DGUN_AMMO_PROBE terrain-minimap-design\terrain_window_launcher.c -o (Join-Path $game 'Diagnose gun ammo.exe')
    if ($LASTEXITCODE) { throw 'Ammo probe launcher build failed' }
    Get-FileHash (Join-Path $game 'terrain-gunammo-probe.dll'),(Join-Path $game 'Diagnose gun ammo.exe') -Algorithm SHA256
} finally { Pop-Location }
