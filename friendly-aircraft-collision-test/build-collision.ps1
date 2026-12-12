$ErrorActionPreference='Stop'
$source=Join-Path $PSScriptRoot 'game\PacificGunner-air-combat-motion.exe'
if((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash -ne 'E55A4A9B6B43DA7D80494C1560CE767C769EE85D39A96105AE8011F3C427B91B'){throw 'Unexpected source executable'}
$old=[IO.File]::ReadAllBytes($source); $payload=[IO.File]::ReadAllBytes((Join-Path $PSScriptRoot 'collision_ship_hooks.bin')); if($payload.Length -gt 0x800){throw 'Payload too large'}
$pe=[BitConverter]::ToInt32($old,0x3c);$coff=$pe+4;$n=[BitConverter]::ToUInt16($old,$coff+2);$opt=$coff+20;$sec=$opt+[BitConverter]::ToUInt16($old,$coff+16)+40*($n-1)
if([BitConverter]::ToUInt32($old,$sec+12) -ne 0x2ae000 -or [BitConverter]::ToUInt32($old,$sec+16) -ne 0xdd000 -or $old.Length -ne 0x352000){throw 'Unexpected executable layout'}
$b=[byte[]]::new($old.Length+0x1000);[Array]::Copy($old,$b,$old.Length);[Array]::Copy($payload,0,$b,0x352000,$payload.Length)
[Array]::Copy([BitConverter]::GetBytes([uint32]0xde000),0,$b,$sec+8,4);[Array]::Copy([BitConverter]::GetBytes([uint32]0xde000),0,$b,$sec+16,4);[Array]::Copy([BitConverter]::GetBytes([uint32]0x38c000),0,$b,$opt+56,4)
function Patch([int]$address,[byte[]]$expected,[int]$target,[byte]$op,[int]$off){for($i=0;$i -lt $expected.Length;$i++){if($b[$off+$i] -ne $expected[$i]){throw ('Unexpected bytes at {0:X}' -f ($address+$i))}};$b[$off]=$op;[Array]::Copy([BitConverter]::GetBytes([int32]($target-$address-5)),0,$b,$off+1,4);for($i=5;$i -lt $expected.Length;$i++){$b[$off+$i]=0x90}}
Patch 0x45f320 ([byte[]](0xe8,0x03,0x27,0xfa,0xff)) 0x78b000 0xe8 0x5f320
Patch 0x78ac00 ([byte[]](0x8b,0x4d,0xf0,0x66,0x83,0xb9,0x80,0x02,0,0,0x0d)) 0x78b100 0xe9 0x351c00
$out=Join-Path $PSScriptRoot 'game\PacificGunner-friendly-collision.exe';if(Test-Path -LiteralPath $out){throw 'Output exists'};[IO.File]::WriteAllBytes($out,$b);Get-FileHash -LiteralPath $out -Algorithm SHA256
