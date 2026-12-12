$ErrorActionPreference='Stop'
$root=$PSScriptRoot
$inputExe=Join-Path $root 'game\PacificGunner-attack-v2.exe'
if((Get-FileHash -LiteralPath $inputExe -Algorithm SHA256).Hash -ne 'A1781AD591DFF58DB28949EDC3780B64543E06A14267A3BF16FCA679D2753E45'){throw 'Unexpected baseline executable'}
$b=[IO.File]::ReadAllBytes($inputExe);$h=[IO.File]::ReadAllBytes((Join-Path $root 'combat_motion_hooks.bin'))
for($i=0;$i -lt $h.Length;$i++){if($b[0x351c00+$i] -ne 0x00){throw ('Code cave occupied at {0:X}' -f (0x78ac00+$i))}}
[Array]::Copy($h,0,$b,0x351c00,$h.Length)
function Patch([int]$addr,[byte[]]$expected,[int]$target){$off=$addr-0x400000;for($i=0;$i -lt $expected.Length;$i++){if($b[$off+$i] -ne $expected[$i]){throw ('Unexpected bytes at {0:X}' -f ($addr+$i))}};$b[$off]=0xe9;[Array]::Copy([BitConverter]::GetBytes([int32]($target-$addr-5)),0,$b,$off+1,4);for($i=5;$i -lt $expected.Length;$i++){$b[$off+$i]=0x90}}
Patch 0x4044b5 ([byte[]](0x8b,0x4d,0x98,0xe8,0x51,0xe5,0xff,0xff)) 0x78ac00
Patch 0x4578c8 ([byte[]](0x8b,0x45,0x98,0x8b,0x10)) 0x78ad00
Patch 0x4ab112 ([byte[]](0x8b,0x4d,0xf0,0xd9,0x45,0xe0)) 0x78ae00
$pe=[BitConverter]::ToInt32($b,0x3c);$coff=$pe+4;$n=[BitConverter]::ToUInt16($b,$coff+2);$opt=$coff+20;$sec=$opt+[BitConverter]::ToUInt16($b,$coff+16)+40*($n-1)
if([BitConverter]::ToUInt32($b,$sec+8) -ne 0xdcb34 -or [BitConverter]::ToUInt32($b,$sec+16) -lt 0xdd000 -or $h.Length -gt 0x400){throw 'Unexpected payload section'}
[Array]::Copy([BitConverter]::GetBytes([uint32](0xdcc00+$h.Length)),0,$b,$sec+8,4)
$out=Join-Path $root 'game\PacificGunner-air-combat-motion.exe'
if(Test-Path -LiteralPath $out){throw 'Output exists'}
[IO.File]::WriteAllBytes($out,$b)
Get-FileHash -LiteralPath $out -Algorithm SHA256
