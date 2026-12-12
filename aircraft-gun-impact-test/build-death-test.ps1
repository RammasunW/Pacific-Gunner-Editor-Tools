$ErrorActionPreference='Stop'
$source=Join-Path $PSScriptRoot 'game\PacificGunner-friendly-collision.exe'
if((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash -ne 'B6BB4F3A365D306673E4434DE260BC4045999E2E21B2DE9D713F1F6227776275'){throw 'Unexpected baseline'}
$b=[IO.File]::ReadAllBytes($source);$h=[IO.File]::ReadAllBytes((Join-Path $PSScriptRoot 'friendly_death.bin'));$offset=0x352200
for($i=0;$i -lt $h.Length;$i++){if($b[$offset+$i] -ne 0){throw 'Payload location occupied'}}
[Array]::Copy($h,0,$b,$offset,$h.Length);[byte[]]$expected=0x0f,0x85,0x80,0x10,0,0
for($i=0;$i -lt $expected.Length;$i++){if($b[0x596ab+$i] -ne $expected[$i]){throw 'Unexpected destruction branch'}}
$b[0x596ab]=0xe9;[Array]::Copy([BitConverter]::GetBytes([int32](0x78b200-0x4596b0)),0,$b,0x596ac,4);$b[0x596b0]=0x90
$out=Join-Path $PSScriptRoot 'game\PacificGunner-friendly-battle-v2.exe';if(Test-Path -LiteralPath $out){throw 'Output already exists'};[IO.File]::WriteAllBytes($out,$b);Get-FileHash -LiteralPath $out -Algorithm SHA256
