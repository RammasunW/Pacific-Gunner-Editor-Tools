$ErrorActionPreference = 'Stop'
$root = (Resolve-Path "$PSScriptRoot\..").Path
$base = Join-Path $root 'ellipse-speed-comparison-test\game\PacificGunner-radar-diagnostic.exe'
if ((Get-FileHash $base -Algorithm SHA256).Hash -ne '951A291173799105465D887032BEEAC0A91B23AA8D5545F181E9391EADBB8CBB') { throw 'Unexpected baseline executable' }
# Reviewed game-object station accesses; skip unrelated 0x11c-sized vectors
# and the HUD/radar sites with their own page-aware routes.
$addresses = @(
    0x457814,0x457852,0x4611c7,0x46484c,0x46488a,0x46576c,0x466847,
    0x4807d3,0x4807f4,0x4a1621,0x4a1a6f,0x4a250d,0x4a3294,0x4a3ebc,
    0x4a81b1,0x4a81e8,0x4a8203,0x4a8228,0x4a8243,0x4a826e,
    0x4a82be,0x4a8307,0x4a834e,0x4aaf8e,0x4aafc5,0x4aafe0,0x4ab005,
    0x4ab020,0x4ab04b,0x4ab63d,0x4ab689,0x4ab6d9,0x4ac6c7,0x4ac713,
    0x4ac763,0x4accab,0x4accf4,0x4acd40
)
$bytes = [IO.File]::ReadAllBytes($base)
$modrm = @{ 0xc0=0; 0xc9=1; 0xd2=2; 0xff=3 }
$out = [Collections.Generic.List[string]]::new()
$out.Add('/* Audited game-object station accesses; generated from the baseline. */')
$out.Add('static const struct world_site world_sites[] = {')
foreach ($at in $addresses) {
    $offset=$at-0x400000; $raw=$bytes[$offset..($offset+5)]
    if ($raw[0] -ne 0x69 -or !$modrm.ContainsKey([int]$raw[1]) -or [BitConverter]::ToInt32($raw,2) -ne 0x11c) { throw ('Unexpected instruction at 0x{0:X}' -f $at) }
    $hex=($raw | ForEach-Object { '0x{0:x2}' -f $_ }) -join ', '
    $out.Add(('    {{0x{0:x8}u, {{{1}}}, {2}}},' -f $at,$hex,$modrm[[int]$raw[1]]))
}
$out.Add('};')
[IO.File]::WriteAllLines((Join-Path $PSScriptRoot 'world_sites.generated.h'),$out)
Write-Output "Recorded $($addresses.Count) game-object station access sites."
