$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..").Path
$game = Join-Path $root 'ellipse-speed-comparison-test\game'
$base = Join-Path $game 'PacificGunner-radar-diagnostic.exe'
if ((Get-FileHash $base -Algorithm SHA256).Hash -ne '951A291173799105465D887032BEEAC0A91B23AA8D5545F181E9391EADBB8CBB') { throw 'Unexpected baseline executable' }
Push-Location $root
try {
    & 'C:\Users\XYZ\AppData\Local\Programs\Python\Python313\python.exe' gun-pages-research\generate_allocator_sites.py
    if ($LASTEXITCODE) { throw 'Could not generate validated allocator sites' }
    & gcc -std=c99 -O2 -Wall -Wextra -Werror -DGUN_PAGE_PREVIEW -DGUN_ALLOCATOR_PROBE -shared terrain-minimap-design\terrain_plugin.c terrain-minimap-design\terrain_radar.c terrain-minimap-design\terrain_hooks.s gun-pages-research\page_preview_hook.s gun-pages-research\extended_storage.c gun-pages-research\index_offsets.c gun-pages-research\allocator_routes.c gun-pages-research\allocator_routes.s gun-pages-research\allocator_install_probe.c -o (Join-Path $game 'terrain-gunallocator-probe.dll') -lm
    if ($LASTEXITCODE) { throw 'Allocator probe plugin build failed' }
    & gcc -std=c99 -O2 -Wall -Wextra -DGUN_ALLOCATOR_PROBE terrain-minimap-design\terrain_window_launcher.c -o (Join-Path $game 'Diagnose gun allocator.exe')
    if ($LASTEXITCODE) { throw 'Allocator probe launcher build failed' }
    Get-FileHash (Join-Path $game 'terrain-gunallocator-probe.dll'),(Join-Path $game 'Diagnose gun allocator.exe') -Algorithm SHA256
} finally { Pop-Location }
