param([switch]$FirePaths)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..").Path
$base = Join-Path $root 'ellipse-speed-comparison-test\game\PacificGunner-radar-diagnostic.exe'
if ((Get-FileHash $base -Algorithm SHA256).Hash -ne '951A291173799105465D887032BEEAC0A91B23AA8D5545F181E9391EADBB8CBB') { throw 'Unexpected baseline executable' }
$bytes = [IO.File]::ReadAllBytes($base)
$routes = @{
    'station stride imul eax,eax,0x11c' = 0; 'station stride imul ecx,ecx,0x11c' = 1
    'station stride imul edx,edx,0x11c' = 2; 'station stride imul edi,edi,0x11c' = 3
    'weapon stride imul eax,eax,0x117c' = 4; 'weapon stride imul ecx,ecx,0x117c' = 5
    'weapon stride imul edx,edx,0x117c' = 6; 'weapon stride imul esi,esi,0x117c' = 7
}
$out = [Collections.Generic.List[string]]::new()
$out.Add('/* Generated from station-access-candidates.tsv; semantic review required. */')
$arrayName = if ($FirePaths) { 'fire_sites' } else { 'player_sites' }
$out.Add("static const struct player_site $arrayName`[] = {")
$seen = @{}
foreach ($line in [IO.File]::ReadAllLines((Join-Path $PSScriptRoot 'station-access-candidates.tsv'))) {
    if ($line -notmatch '^[0-9a-fA-F]+\t') { continue }
    $fields = $line -split "`t"
    if ($fields.Length -ne 3) { throw 'Unexpected audit format' }
    $at = [Convert]::ToInt32($fields[0],16)
    $minimum = if ($FirePaths) { 0x4b4090 } else { 0x4b25d0 }
    $maximum = if ($FirePaths) { 0x4b67b0 } else { 0x4b4090 }
    if ($at -lt $minimum -or $at -ge $maximum -or $fields[1] -notmatch 'stride') { continue }
    $key = "$($fields[1]) $($fields[2])"
    if (!$routes.ContainsKey($key) -or $seen.ContainsKey($at)) { throw "Unexpected candidate at $($fields[0])" }
    $seen[$at] = $true
    $offset = $at - 0x400000
    $raw = $bytes[$offset..($offset+5)]
    $expectedModrm = @{eax=0xc0;ecx=0xc9;edx=0xd2;edi=0xff;esi=0xf6}
    if ($fields[2] -notmatch '^imul (e[a-z]+),\1,0x(11c|117c)$') { throw "Unexpected instruction $key" }
    $stride = [Convert]::ToInt32($Matches[2],16)
    if ($raw[0] -ne 0x69 -or $raw[1] -ne $expectedModrm[$Matches[1]] -or [BitConverter]::ToInt32($raw,2) -ne $stride) { throw ('Unexpected bytes at 0x{0:X}' -f $at) }
    $hex = ($raw | ForEach-Object { '0x{0:x2}' -f $_ }) -join ', '
    $out.Add(('    {{0x{0:x8}u, {{{1}}}, {2}}},' -f $at,$hex,$routes[$key]))
}
if ($seen.Count -lt 25) { throw 'Incomplete candidate list' }
$out.Add('};')
$filename = if ($FirePaths) { 'fire_sites.generated.h' } else { 'player_sites.generated.h' }
[IO.File]::WriteAllLines((Join-Path $PSScriptRoot $filename),$out)
Write-Output "Recorded $($seen.Count) candidate player routes; semantic review is still required."
