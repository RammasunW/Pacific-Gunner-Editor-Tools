$ErrorActionPreference = 'Stop'
$base = Join-Path $PSScriptRoot 'game\PacificGunner-friendly-battle-v2.exe'
if ((Get-FileHash -LiteralPath $base -Algorithm SHA256).Hash -ne 'C939D1A4A093ADF8CD574EAB3F82089F4490CA1593091DF7DA5546141D7484C5') { throw 'Unexpected baseline executable' }
Push-Location $PSScriptRoot
try {
  & gcc -std=c99 -Os -ffreestanding -fno-stack-protector -fno-asynchronous-unwind-tables -c aircraft_attachment.c -o aircraft_attachment.o
  if ($LASTEXITCODE) { throw 'Compilation failed' }
  & gcc -std=c99 -Os -ffreestanding -fno-stack-protector -fno-asynchronous-unwind-tables -c ship_speed.c -o ship_speed.o
  if ($LASTEXITCODE) { throw 'Ship speed compilation failed' }
  & as --32 aircraft_attachment_hooks.s -o aircraft_attachment_hooks.o
  if ($LASTEXITCODE) { throw 'Assembly failed' }
  & ld -T aircraft_attachment.ld -o aircraft_attachment_payload.exe aircraft_attachment_hooks.o aircraft_attachment.o ship_speed.o
  if ($LASTEXITCODE) { throw 'Link failed' }
  $undefined = @(& nm -u aircraft_attachment_payload.exe)
  if ($LASTEXITCODE -or $undefined.Count) { throw "Unresolved symbols: $undefined" }
  & objcopy -O binary -j .payload aircraft_attachment_payload.exe aircraft_attachment.bin
  if ($LASTEXITCODE) { throw 'Payload extraction failed' }
  $symbols = & nm -n aircraft_attachment_payload.exe
  function Symbol([string]$name) {
    $line = @($symbols | Where-Object { $_ -match ('^[0-9a-fA-F]+\s+\w\s+' + [regex]::Escape($name) + '$') })
    if ($line.Count -ne 1) { throw "Missing symbol $name" }
    return [Convert]::ToInt32(($line[0] -split '\s+')[0], 16)
  }
  $old=[IO.File]::ReadAllBytes($base); $payload=[IO.File]::ReadAllBytes((Join-Path $PSScriptRoot 'aircraft_attachment.bin'))
  $pe=[BitConverter]::ToInt32($old,0x3c); $coff=$pe+4; $n=[BitConverter]::ToUInt16($old,$coff+2); $opt=$coff+20
  $sec=$opt+[BitConverter]::ToUInt16($old,$coff+16)+40*($n-1)
  if ([BitConverter]::ToUInt32($old,$sec+12) -ne 0x2ae000 -or [BitConverter]::ToUInt32($old,$sec+16) -ne 0xde000 -or $old.Length -ne 0x353000) { throw 'Unexpected executable layout' }
  $extension=[int]([Math]::Ceiling($payload.Length/4096.0)*4096)
  if ($extension -gt 0x10000) { throw 'Payload too large' }
  $b=[byte[]]::new($old.Length+$extension); [Array]::Copy($old,$b,$old.Length); [Array]::Copy($payload,0,$b,$old.Length,$payload.Length)
  [Array]::Copy([BitConverter]::GetBytes([uint32](0xde000+$extension)),0,$b,$sec+8,4)
  [Array]::Copy([BitConverter]::GetBytes([uint32](0xde000+$extension)),0,$b,$sec+16,4)
  [Array]::Copy([BitConverter]::GetBytes([uint32](0x38c000+$extension)),0,$b,$opt+56,4)
  function Patch([int]$at,[byte[]]$expected,[byte]$op,[string]$symbol,[int]$off) {
    for($i=0;$i -lt $expected.Length;$i++){if($b[$off+$i] -ne $expected[$i]){throw ('Unexpected byte at {0:X}' -f ($at+$i))}}
    $b[$off]=$op; [Array]::Copy([BitConverter]::GetBytes([int32]((Symbol $symbol)-$at-5)),0,$b,$off+1,4)
    for($i=5;$i -lt $expected.Length;$i++){$b[$off+$i]=0x90}
  }
  Patch 0x47fb2c ([byte[]](0xe8,0xc2,0x3a,0xf8,0xff)) 0xe8 '_hook_plane_bind' 0x7fb2c
  Patch 0x47f8e4 ([byte[]](0xe8,0xe1,0xe7,0x22,0x00)) 0xe8 '_hook_plane_finish' 0x7f8e4
  Patch 0x455c1a ([byte[]](0x8b,0x45,0xf0,0x33,0xc9)) 0xe9 '_hook_plane_transform' 0x55c1a
  Patch 0x4a15db ([byte[]](0xe8,0xc7,0xcb,0x20,0x00)) 0xe8 '_hook_plane_frame' 0xa15db
  Patch 0x462540 ([byte[]](0xe9,0x19,0xbd,0x24,0x00)) 0xe9 '_hook_plane_register' 0x62540
  Patch 0x45f2a0 ([byte[]](0xe9,0x5b,0xed,0x24,0x00)) 0xe9 '_hook_plane_collision' 0x5f2a0
  Patch 0x4875b0 ([byte[]](0xe9,0x94,0x6c,0x22,0x00)) 0xe9 '_hook_plane_reset' 0x875b0
  Patch 0x459336 ([byte[]](0xd9,0x98,0xc4,0x02,0x00,0x00)) 0xe9 '_hook_plane_damage' 0x59336
  Patch 0x4854f4 ([byte[]](0xe8,0xe1,0x8c,0x22,0x00)) 0xe8 '_hook_speed_parse' 0x854f4
  Patch 0x485733 ([byte[]](0xe8,0xa2,0x8a,0x22,0x00)) 0xe8 '_hook_speed_parse' 0x85733
  Patch 0x47f3d6 ([byte[]](0xe8,0xb2,0xee,0x22,0x00)) 0xe8 '_hook_speed_bind_plain' 0x7f3d6
  Patch 0x47f5ad ([byte[]](0xe8,0x27,0xed,0x22,0x00)) 0xe8 '_hook_speed_bind_enemy' 0x7f5ad
  Patch 0x47f794 ([byte[]](0xe8,0x1a,0xeb,0x22,0x00)) 0xe8 '_hook_speed_bind_gun' 0x7f794
  Patch 0x4ab4dd ([byte[]](0x8b,0x45,0xf0,0x05,0xf4,0,0,0)) 0xe9 '_hook_speed_scale' 0xab4dd
  # Replace the prior large-ship-only filter, preserving its 25% strength.
  Patch 0x78ae00 ([byte[]](0x9c,0x60,0x8b,0x75,0xf0)) 0xe9 '_hook_ship_rock' 0x351e00
  # VA 0x6ae099 lies in the appended section, not at its normal RVA offset.
  Patch 0x6ae099 ([byte[]](0xe8,0xea,0x13,0x00,0x00)) 0xe8 '_plane_attach_target' 0x275099
  Patch 0x6ae108 ([byte[]](0xe8,0x33,0x1a,0x00,0x00)) 0xe8 '_ship_speed_guard_plain' 0x275108
  Patch 0x6ae142 ([byte[]](0xe8,0x96,0x1a,0x00,0x00)) 0xe8 '_ship_speed_guard_gun' 0x275142
  $out=Join-Path $PSScriptRoot 'game\PacificGunner-ellipse-speed-test.exe'
  [IO.File]::WriteAllBytes($out,$b)
  Get-FileHash -LiteralPath $out -Algorithm SHA256
} finally { Pop-Location }
