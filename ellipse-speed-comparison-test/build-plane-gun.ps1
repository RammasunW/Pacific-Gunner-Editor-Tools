$ErrorActionPreference = 'Stop'
$base = Join-Path $PSScriptRoot 'game\PacificGunner-friendly-battle-v2.exe'
if ((Get-FileHash -LiteralPath $base -Algorithm SHA256).Hash -ne 'C939D1A4A093ADF8CD574EAB3F82089F4490CA1593091DF7DA5546141D7484C5') { throw 'Unexpected baseline executable' }
Push-Location $PSScriptRoot
try {
  & as --32 plane_gun.s -o plane_gun.o
  if ($LASTEXITCODE) { throw 'Assembly failed' }
  & ld -mi386pe -Ttext 0x78b400 -e _capture_plane plane_gun.o -o plane_gun_payload.exe
  if ($LASTEXITCODE) { throw 'Link failed' }
  & objcopy -O binary -j .text plane_gun_payload.exe plane_gun.bin
  if ($LASTEXITCODE) { throw 'Payload extraction failed' }
  $symbols = & nm -n plane_gun_payload.exe
  function Symbol([string]$name) {
    $line = @($symbols | Where-Object { $_ -match ('^[0-9a-fA-F]+\s+\w\s+' + [regex]::Escape($name) + '$') })
    if ($line.Count -ne 1) { throw "Missing symbol $name" }
    return [Convert]::ToInt32(($line[0] -split '\s+')[0], 16)
  }
  $b = [IO.File]::ReadAllBytes($base)
  $payload = [IO.File]::ReadAllBytes((Join-Path $PSScriptRoot 'plane_gun.bin'))
  if ($payload.Length -gt 0x400) { throw 'Payload overlaps runtime state' }
  for ($i=0; $i -lt $payload.Length; $i++) { if ($b[0x352400+$i] -ne 0) { throw 'Payload space occupied' } }
  [Array]::Copy($payload, 0, $b, 0x352400, $payload.Length)
  function Patch([int]$at, [byte[]]$expected, [byte]$opcode, [int]$target) {
    $off = $at - 0x400000
    for ($i=0; $i -lt $expected.Length; $i++) { if ($b[$off+$i] -ne $expected[$i]) { throw ('Unexpected byte at {0:X}' -f ($at+$i)) } }
    $b[$off] = $opcode
    [Array]::Copy([BitConverter]::GetBytes([int32]($target-$at-5)), 0, $b, $off+1, 4)
  }
  Patch 0x47fb2c ([byte[]](0xe8,0xc2,0x3a,0xf8,0xff)) 0xe8 (Symbol '_capture_plane')
  Patch 0x455c1a ([byte[]](0x8b,0x45,0xf0,0x33,0xc9)) 0xe9 (Symbol '_update_plane_gun')
  Patch 0x4a15db ([byte[]](0xe8,0xc7,0xcb,0x20,0x00)) 0xe8 (Symbol '_after_entities')
  Patch 0x462540 ([byte[]](0xe9,0x19,0xbd,0x24,0x00)) 0xe9 (Symbol '_track_projectile')
  Patch 0x45f2a0 ([byte[]](0xe9,0x5b,0xed,0x24,0x00)) 0xe9 (Symbol '_plane_collision')
  $out = Join-Path $PSScriptRoot 'game\PacificGunner-plane-gun-health-test.exe'
  [IO.File]::WriteAllBytes($out, $b)
  Get-FileHash -LiteralPath $out -Algorithm SHA256
} finally { Pop-Location }
