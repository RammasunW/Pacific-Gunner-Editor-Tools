# For private transfer of the tested build between installations.
param(
    [Parameter(Mandatory)][string]$Game,
    [Parameter(Mandatory)][string]$Destination,
    [string]$GccRuntime
)
$ErrorActionPreference = 'Stop'
$files = [ordered]@{
    'Profile 120 Hz stereo audio.exe' = 'D378C8D58D013775D761CB678F24CA0296EBE0ED1DE9FD9537A4B3AC1E1D734E'
    'terrain-stereo.dll' = '1C89126F8B2655537D53CB8357FFDB7FC7E357CC1818859AC16F178C95B4EE03'
    'PacificGunner-wide-d3d9-test.exe' = '3EC64022EBD44DB0E8BD874741A4916BD3112822D37A50E789BC4E55BC767C8F'
    'd3d8.dll' = '122928CFE225C25D30DECF7184A5D37E490CECF3B58256BA3206C7E1853F8AB8'
    'Resource/ui/ui_console2.bmp' = '0BDA28852E1FD530A3F7FE911030B4F430318C5C9E35EFEED7AE2BB27E82E195'
    'Resource/ui/pg_radar_128.tga' = '6B540A79193F6E6119EEEBD70A8192FDDBB8C35F6A8E2D60BDFF8D81F7B5D93E'
    'libgcc_s_dw2-1.dll' = '2CE9908EDFE339F039C873BDA899C8DB0975AB5D980A11D6BBB43ECCB5246EC7'
}
if (Test-Path -LiteralPath $Destination) { throw 'Choose a new staging directory.' }
$sources = @{}
foreach ($name in $files.Keys) {
    $file = Join-Path $Game $name
    if ($name -eq 'libgcc_s_dw2-1.dll') {
        if ($GccRuntime) { $file = $GccRuntime }
        elseif (!(Test-Path -LiteralPath $file)) {
            $file = (Get-Command gcc.exe).Source | Split-Path | ForEach-Object { Join-Path $_ $name }
        }
    }
    if ((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $files[$name]) {
        throw "Unexpected build or missing file at $file"
    }
    $sources[$name] = $file
}
$root = (New-Item -ItemType Directory -Path $Destination).FullName
New-Item -ItemType Directory -Path (Join-Path $root 'Resource/ui') | Out-Null
foreach ($name in $files.Keys) {
    $target = Join-Path $root $name
    Copy-Item -LiteralPath $sources[$name] -Destination $target
    if ((Get-FileHash -LiteralPath $target).Hash -ne $files[$name]) { throw "Copy failed for $name" }
}
Write-Output "Verified $($files.Count) files in $root"
