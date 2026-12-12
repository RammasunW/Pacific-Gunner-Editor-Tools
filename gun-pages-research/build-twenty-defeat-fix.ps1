param([switch]$CollisionPerformance, [switch]$ScaledPresentation, [switch]$NativePresentation,
      [switch]$HighFrameRate, [switch]$HighSimulationRate, [switch]$RadarTextureControl,
      [switch]$WidePresentation, [switch]$D3D9WrapperTest)

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..").Path
$game = Join-Path $root 'twenty-gun-position-test\game'
$base = Join-Path $game 'PacificGunner-radar-diagnostic.exe'
if ((Get-FileHash $base -Algorithm SHA256).Hash -ne '951A291173799105465D887032BEEAC0A91B23AA8D5545F181E9391EADBB8CBB') { throw 'Unexpected baseline executable' }
$pluginName = 'terrain-guntwenty-defeat-fix.dll'
$launcherName = 'Experimental 20 guns defeat fix.exe'
$launcherFlags = @('-DGUN_DEFEAT_FIX_EXPERIMENT')
$extraSources = @()
if ($RadarTextureControl) {
    $pluginName = 'terrain-radar-texture-control.dll'
    $launcherName = 'Experimental 800x600 stock radar texture.exe'
    $launcherFlags = @('-DMESH_CAPACITY_EXPERIMENT', '-DRADAR_TEXTURE_CONTROL_EXPERIMENT')
    $extraSources = @('-DPG_RADAR_TEXTURE_CONTROL')
} elseif ($ScaledPresentation -or $NativePresentation) {
    $pluginName = 'terrain-scaled-presentation.dll'
    $extraSources = @('-DPG_SCALED_CURSOR', '-Wa,--defsym,PG_SCALED_CURSOR=1', '-Wa,--defsym,PG_NATIVE_HUD=1',
        'terrain-minimap-design\scaled_cursor.c', 'terrain-minimap-design\native_hud.c', '-lgdi32')
    if ($NativePresentation) {
        $pluginName = 'terrain-native-presentation.dll'
        $extraSources += '-DPG_NATIVE_SCENE', '-Wa,--defsym,PG_NATIVE_SCENE=1',
            'terrain-minimap-design\native_scene.c'
        if ($HighFrameRate) {
            $pluginName = 'terrain-native-120fps.dll'
            $extraSources += '-DPG_HIGH_FRAME_RATE', '-Wa,--defsym,PG_HIGH_FRAME_RATE=1',
                'terrain-minimap-design\frame_rate.c'
            if ($HighSimulationRate) {
                $pluginName = 'terrain-native-simulation120.dll'
                $extraSources += '-DPG_HIGH_SIMULATION_RATE', '-Wa,--defsym,PG_HIGH_SIMULATION_RATE=1',
                    '-DMESH_COLLISION_PROFILE', 'mesh-capacity\collision_pass.c'
                if ($WidePresentation) {
                    $pluginName = 'terrain-wide-simulation120.dll'
                    $extraSources += '-DPG_WIDE_PRESENTATION', '-Wa,--defsym,PG_WIDE_PRESENTATION=1'
                    if ($D3D9WrapperTest) {
                        $pluginName = 'terrain-wide-d3d9-test.dll'
                        $extraSources += '-DPG_D3D9_WRAPPER_TEST', '-Wa,--defsym,PG_WIDE_STATION_HUD=1',
                            '-Wa,--defsym,PG_WIDE_HUD_CORNERS=1',
                            'terrain-minimap-design\d3d9_wrapper_profile.c', 'terrain-minimap-design\wide_station_hud.c',
                            'gun-pages-research\gun_aim_orientation.c', '-lgdi32'
                    }
                }
            }
        }
    }
} elseif ($CollisionPerformance) {
    $pluginName = 'terrain-collision-performance.dll'
    $launcherName = 'Experimental collision performance.exe'
    $launcherFlags = @('-DMESH_CAPACITY_EXPERIMENT', '-DMESH_COLLISION_PROFILE')
    $extraSources = @('-DMESH_COLLISION_PROFILE', 'mesh-capacity\collision_pass.c')
}
Push-Location $root
try {
    & gcc -std=c99 -O2 -Wall -Wextra -Werror -DGUN_PAGE_PREVIEW -DGUN_ALLOCATOR_PROBE -DGUN_AMMO_PROBE -DGUN_HUD_PROBE -DGUN_PAGE_ROUTING_PROBE -DGUN_PLAYER_PROBE -DGUN_FIRE_PROBE -DGUN_DIGIT_PROBE -DGUN_SESSION_PROBE -DGUN_SHIP_STATION_PROBE -DGUN_OWNER_PROBE -DGUN_PLANE_STATION_PROBE -DGUN_CORE_PROBE -DGUN_RADAR_PAGE_PROBE -DGUN_WORLD_PROBE -DGUN_AUX_PROBE -DGUN_PAGE_CONTROL_PROBE -DGUN_TWENTY_EXPERIMENT -DGUN_RADAR_ALL_20 -DSTATION_MAX=20 '-Wa,--defsym,GUN_DYNAMIC_PAGE=1' -shared terrain-minimap-design\terrain_plugin.c terrain-minimap-design\terrain_radar.c terrain-minimap-design\terrain_hooks.s gun-pages-research\page_preview_hook.s gun-pages-research\extended_storage.c gun-pages-research\index_offsets.c gun-pages-research\allocator_routes.c gun-pages-research\allocator_routes.s gun-pages-research\allocator_install_probe.c gun-pages-research\ammo_install_probe.c gun-pages-research\hud_install_probe.c gun-pages-research\hud_page_routes.s gun-pages-research\hud_page_install_probe.c gun-pages-research\getter_install_probe.c gun-pages-research\player_install_probe.c gun-pages-research\fire_install_probe.c gun-pages-research\digit_selection.c gun-pages-research\digit_selection_hook.c gun-pages-research\digit_selection_hook.s gun-pages-research\digit_install_probe.c gun-pages-research\storage_session.c gun-pages-research\engine_lifecycle.c gun-pages-research\session_probe.c gun-pages-research\session_probe_hooks.s gun-pages-research\session_install_probe.c gun-pages-research\extended_station_ops.c gun-pages-research\ship_station_override.c gun-pages-research\ship_station_install_probe.c gun-pages-research\ship_owner_relocation.c gun-pages-research\plane_owner_relocation.c gun-pages-research\plane_station_override.c gun-pages-research\plane_station_install_probe.c gun-pages-research\core_station_install_probe.c gun-pages-research\radar_install_probe.c gun-pages-research\radar_label_override.c gun-pages-research\radar_label_install.c gun-variation-patch\station_registry.c gun-pages-research\world_station_install_probe.c gun-pages-research\aux_station_install_probe.c gun-pages-research\page_input.c gun-pages-research\page_input_runtime.c gun-pages-research\twenty_slot_enable.c gun-pages-research\engine_slot_limits.c gun-pages-research\player_limits.c gun-pages-research\ship_owner_limits.c gun-pages-research\plane_owner_limits.c gun-pages-research\radar_all_positions.c gun-pages-research\radar_all_hooks.s gun-pages-research\radar_all_install.c gun-pages-research\radar_digit_width_hook.s @extraSources -o (Join-Path $game $pluginName) -lm
    if ($LASTEXITCODE) { throw 'Experimental compact radar build plugin build failed' }
    if ($ScaledPresentation -or $NativePresentation) {
        Get-FileHash (Join-Path $game $pluginName) -Algorithm SHA256
        return
    }
    & gcc -std=c99 -O2 -Wall -Wextra -mwindows @launcherFlags terrain-minimap-design\terrain_window_launcher.c -o (Join-Path $game $launcherName)
    if ($LASTEXITCODE) { throw 'Experimental compact radar build launcher build failed' }
    Get-FileHash (Join-Path $game $pluginName),(Join-Path $game $launcherName) -Algorithm SHA256
} finally { Pop-Location }
