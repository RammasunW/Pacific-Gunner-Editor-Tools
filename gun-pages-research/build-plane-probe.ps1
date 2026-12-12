$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..").Path
$game = Join-Path $root 'ellipse-speed-comparison-test\game'
$base = Join-Path $game 'PacificGunner-radar-diagnostic.exe'
if ((Get-FileHash $base -Algorithm SHA256).Hash -ne '951A291173799105465D887032BEEAC0A91B23AA8D5545F181E9391EADBB8CBB') { throw 'Unexpected baseline executable' }
Push-Location $root
try {
    & gcc -std=c99 -O2 -Wall -Wextra -Werror -DGUN_PAGE_PREVIEW -DGUN_ALLOCATOR_PROBE -DGUN_AMMO_PROBE -DGUN_HUD_PROBE -DGUN_PAGE_ROUTING_PROBE -DGUN_PLAYER_PROBE -DGUN_FIRE_PROBE -DGUN_DIGIT_PROBE -DGUN_SESSION_PROBE -DGUN_SHIP_STATION_PROBE -DGUN_OWNER_PROBE -DGUN_PLANE_STATION_PROBE -shared terrain-minimap-design\terrain_plugin.c terrain-minimap-design\terrain_radar.c terrain-minimap-design\terrain_hooks.s gun-pages-research\page_preview_hook.s gun-pages-research\extended_storage.c gun-pages-research\index_offsets.c gun-pages-research\allocator_routes.c gun-pages-research\allocator_routes.s gun-pages-research\allocator_install_probe.c gun-pages-research\ammo_install_probe.c gun-pages-research\hud_install_probe.c gun-pages-research\hud_page_routes.s gun-pages-research\hud_page_install_probe.c gun-pages-research\getter_install_probe.c gun-pages-research\player_install_probe.c gun-pages-research\fire_install_probe.c gun-pages-research\digit_selection.c gun-pages-research\digit_selection_hook.c gun-pages-research\digit_selection_hook.s gun-pages-research\digit_install_probe.c gun-pages-research\storage_session.c gun-pages-research\engine_lifecycle.c gun-pages-research\session_probe.c gun-pages-research\session_probe_hooks.s gun-pages-research\session_install_probe.c gun-pages-research\extended_station_ops.c gun-pages-research\ship_station_override.c gun-pages-research\ship_station_install_probe.c gun-pages-research\ship_owner_relocation.c gun-pages-research\plane_owner_relocation.c gun-pages-research\plane_station_override.c gun-pages-research\plane_station_install_probe.c -o (Join-Path $game 'terrain-gunplane-probe.dll') -lm
    if ($LASTEXITCODE) { throw 'Aircraft station probe plugin build failed' }
    & gcc -std=c99 -O2 -Wall -Wextra -DGUN_PLANE_STATION_PROBE terrain-minimap-design\terrain_window_launcher.c -o (Join-Path $game 'Diagnose plane gun positions.exe')
    if ($LASTEXITCODE) { throw 'Aircraft station probe launcher build failed' }
    Get-FileHash (Join-Path $game 'terrain-gunplane-probe.dll'),(Join-Path $game 'Diagnose plane gun positions.exe') -Algorithm SHA256
} finally { Pop-Location }
