param([string]$Python = 'python', [switch]$HighResolution, [switch]$ScaledPresentation,
      [switch]$NativePresentation, [switch]$HighFrameRate, [switch]$HighSimulationRate,
      [switch]$WidePresentation, [switch]$D3D9WrapperTest)

$ErrorActionPreference = 'Stop'
$root = Split-Path $PSScriptRoot -Parent
$game = Join-Path $root 'twenty-gun-position-test\game'
$source = Join-Path $game 'PacificGunner-radar-diagnostic.exe'
$expanded = Join-Path $game 'PacificGunner-mesh1024.exe'
$launcher = Join-Path $game 'Experimental 1024 mesh slots.exe'
$plugin = Join-Path $game 'terrain-guntwenty-defeat-fix.dll'
$pythonFlags = @()
$launcherFlags = @('-DMESH_CAPACITY_EXPERIMENT')
if (@($HighResolution, $ScaledPresentation, $NativePresentation, $HighFrameRate, $HighSimulationRate, $WidePresentation, $D3D9WrapperTest).Where({ $_ }).Count -gt 1) {
    throw 'Choose one display experiment.'
}
if ($NativePresentation -or $HighFrameRate -or $HighSimulationRate -or $WidePresentation -or $D3D9WrapperTest) {
    $launcher = Join-Path $game 'Experimental 1440x1080 native.exe'
    $launcherFlags += '-DSCALED_PRESENTATION_EXPERIMENT', '-DNATIVE_PRESENTATION_EXPERIMENT'
    $pythonFlags += '--sharper-radar'
    if ($D3D9WrapperTest) {
        # A distinct executable keeps the existing DxWnd profile out of this comparison.
        $expanded = Join-Path $game 'PacificGunner-wide-d3d9-test.exe'
        $launcher = Join-Path $game 'Experimental 1920x1080 D3D9 wrapper test.exe'
        $launcherFlags += '-DHIGH_FRAME_RATE_EXPERIMENT', '-DHIGH_SIMULATION_RATE_EXPERIMENT', '-DWIDE_PRESENTATION_EXPERIMENT', '-DD3D9_WRAPPER_TEST'
        $pythonFlags += '--simulation-120'
        & (Join-Path $root 'gun-pages-research\build-twenty-defeat-fix.ps1') -NativePresentation -HighFrameRate -HighSimulationRate -WidePresentation -D3D9WrapperTest
        $plugin = Join-Path $game 'terrain-wide-d3d9-test.dll'
    } elseif ($WidePresentation) {
        $expanded = Join-Path $game 'PacificGunner-wide-simulation120.exe'
        $launcher = Join-Path $game 'Experimental 1920x1080 120 Hz Simulation.exe'
        $launcherFlags += '-DHIGH_FRAME_RATE_EXPERIMENT', '-DHIGH_SIMULATION_RATE_EXPERIMENT', '-DWIDE_PRESENTATION_EXPERIMENT'
        $pythonFlags += '--simulation-120'
        & (Join-Path $root 'gun-pages-research\build-twenty-defeat-fix.ps1') -NativePresentation -HighFrameRate -HighSimulationRate -WidePresentation
        $plugin = Join-Path $game 'terrain-wide-simulation120.dll'
    } elseif ($HighSimulationRate) {
        $expanded = Join-Path $game 'PacificGunner-simulation120.exe'
        $launcher = Join-Path $game 'Experimental 1440x1080 120 Hz Simulation.exe'
        $launcherFlags += '-DHIGH_FRAME_RATE_EXPERIMENT', '-DHIGH_SIMULATION_RATE_EXPERIMENT'
        $pythonFlags += '--simulation-120'
        & (Join-Path $root 'gun-pages-research\build-twenty-defeat-fix.ps1') -NativePresentation -HighFrameRate -HighSimulationRate
        $plugin = Join-Path $game 'terrain-native-simulation120.dll'
    } elseif ($HighFrameRate) {
        $expanded = Join-Path $game 'PacificGunner-120fps.exe'
        $launcher = Join-Path $game 'Experimental 1440x1080 120 FPS.exe'
        $launcherFlags += '-DHIGH_FRAME_RATE_EXPERIMENT'
        & (Join-Path $root 'gun-pages-research\build-twenty-defeat-fix.ps1') -NativePresentation -HighFrameRate
        $plugin = Join-Path $game 'terrain-native-120fps.dll'
    } else {
        & (Join-Path $root 'gun-pages-research\build-twenty-defeat-fix.ps1') -NativePresentation
        $plugin = Join-Path $game 'terrain-native-presentation.dll'
    }
} elseif ($ScaledPresentation) {
    $launcher = Join-Path $game 'Experimental 1440x1080 scaled.exe'
    $launcherFlags += '-DSCALED_PRESENTATION_EXPERIMENT'
    $pythonFlags += '--sharper-radar'
    & (Join-Path $root 'gun-pages-research\build-twenty-defeat-fix.ps1') -ScaledPresentation
    $plugin = Join-Path $game 'terrain-scaled-presentation.dll'
} elseif ($HighResolution) {
    $expanded = Join-Path $game 'PacificGunner-1440x1080.exe'
    $launcher = Join-Path $game 'Experimental 1440x1080.exe'
    $pythonFlags += '--1440x1080'
    $launcherFlags += '-DHIGH_RESOLUTION_EXPERIMENT'
}

if (!(Test-Path -LiteralPath $plugin -PathType Leaf)) {
    throw 'Build the existing 20-gun defeat-fix plugin first.'
}
& $Python (Join-Path $PSScriptRoot 'patch_mesh_capacity.py') $source $expanded @pythonFlags
if ($LASTEXITCODE) { throw 'Mesh-capacity executable build failed.' }
& gcc -std=c99 -O2 -Wall -Wextra -mwindows @launcherFlags `
    (Join-Path $root 'terrain-minimap-design\terrain_window_launcher.c') -o $launcher
if ($LASTEXITCODE) { throw 'Mesh-capacity launcher build failed.' }
Get-FileHash -LiteralPath $expanded,$launcher
