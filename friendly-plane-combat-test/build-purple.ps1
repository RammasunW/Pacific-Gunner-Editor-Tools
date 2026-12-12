$ErrorActionPreference='Stop'
$p=(Resolve-Path "$PSScriptRoot/game/PacificGunner-friendly-plane.exe").Path
$b=[IO.File]::ReadAllBytes($p); $h=[IO.File]::ReadAllBytes((Resolve-Path "$PSScriptRoot/purple_hooks.bin"))
for($i=0;$i -lt $h.Length;$i++){if($b[0x3c00+$i] -ne 0xcc){throw "Code cave not empty at $i"}}
[Array]::Copy($h,0,$b,0x3c00,$h.Length)
function patch([int]$addr,[byte[]]$expected,[int]$target,[byte]$op){$o=$addr-0x400000;for($i=0;$i -lt $expected.Length;$i++){if($b[$o+$i] -ne $expected[$i]){throw ('Unexpected bytes at {0:X}' -f ($addr+$i))}};$b[$o]=$op;[Array]::Copy([BitConverter]::GetBytes([int32]($target-$addr-5)),0,$b,$o+1,4);for($i=5;$i -lt $expected.Length;$i++){$b[$o+$i]=0x90}}
patch 0x461d7f ([byte[]](0x25,0xff,0,0,0,0x85,0xc0,0x0f,0x84,0x1b,0x03,0,0)) 0x404000 0xe9
patch 0x461ebf ([byte[]](0x83,0xf8,0x0d,0x74,0x58)) 0x403c00 0xe9
patch 0x461e53 ([byte[]](0x25,0xff,0xff,0,0)) 0x403d00 0xe8
patch 0x46208c ([byte[]](0x25,0xff,0xff,0,0)) 0x403d00 0xe8
patch 0x478ab3 ([byte[]](0x6a,0x01,0x83,0xec,0x10)) 0x403e00 0xe9
patch 0x47b5ab ([byte[]](0x8b,0x91,0x10,0x03,0,0)) 0x403f00 0xe9
$off=0x7be41+11*4; if([BitConverter]::ToUInt32($b,$off) -ne 0x47ba89){throw 'Unexpected marker table'}; [Array]::Copy([BitConverter]::GetBytes([uint32]0x47b5a6),0,$b,$off,4)
$pe=[BitConverter]::ToInt32($b,0x3c); $coff=$pe+4; $n=[BitConverter]::ToUInt16($b,$coff+2); $opt=$coff+20; $table=$opt+[BitConverter]::ToUInt16($b,$coff+16); $sec=$table+40*($n-1)
if([BitConverter]::ToUInt32($b,$sec+12) -ne 0x2ae000 -or [BitConverter]::ToUInt32($b,$sec+8) -ne 0xdcaac -or [BitConverter]::ToUInt32($b,$sec+16) -lt 0xdcb14){throw 'Unexpected payload section'}
[Array]::Copy([BitConverter]::GetBytes([uint32]0xdcb14),0,$b,$sec+8,4)
[IO.File]::WriteAllBytes((Join-Path (Split-Path $p) 'PacificGunner-purple-v2.exe'),$b)
$t=[IO.File]::ReadAllBytes((Resolve-Path "$PSScriptRoot/game/Resource/ui/ui_blip_red.tga")); if($t.Length -ne 300 -or $t[2] -ne 2 -or $t[16] -ne 32){throw 'Unexpected texture'}; for($i=18;$i -lt 274;$i+=4){$t[$i]=$t[$i+2]}; [IO.File]::WriteAllBytes((Join-Path (Resolve-Path "$PSScriptRoot/game/Resource/ui") 'ui_blip_purple.tga'),$t)
