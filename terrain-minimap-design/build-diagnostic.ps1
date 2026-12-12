$ErrorActionPreference = 'Stop'
$game = (Resolve-Path "$PSScriptRoot\..\ellipse-speed-comparison-test\game").Path
$base = Join-Path $game 'PacificGunner-ellipse-speed-test.exe'
$dest = Join-Path $game 'PacificGunner-radar-diagnostic.exe'
if ((Get-FileHash $base -Algorithm SHA256).Hash -ne '5AC6ACC138342F5E28C780290FE4DF629E87E3CE4491BDC4FE409438557179A8') { throw 'Unexpected baseline executable' }
Push-Location $PSScriptRoot
try {
    & as --32 radar_diagnostic.s -o radar_diagnostic.o
    if ($LASTEXITCODE) { throw 'Assembly failed' }
    & ld -T radar_diagnostic.ld -o radar_diagnostic_linked.exe radar_diagnostic.o
    if ($LASTEXITCODE) { throw 'Link failed' }
    & objcopy -O binary -j .payload radar_diagnostic_linked.exe radar_diagnostic.bin
    if ($LASTEXITCODE) { throw 'Extraction failed' }
    & gcc -std=c99 -Os -Wall -Wextra radar_recorder.c -o (Join-Path $game 'Record radar diagnostic.exe')
    if ($LASTEXITCODE) { throw 'Recorder build failed' }
    $old = [IO.File]::ReadAllBytes($base)
    $payload = [IO.File]::ReadAllBytes((Join-Path $PSScriptRoot 'radar_diagnostic.bin'))
    $pe = [BitConverter]::ToInt32($old,0x3c); $coff=$pe+4; $opt=$coff+20
    $sec=$opt+[BitConverter]::ToUInt16($old,$coff+16)+40*([BitConverter]::ToUInt16($old,$coff+2)-1)
    if ([BitConverter]::ToUInt32($old,$sec+12) -ne 0x2ae000 -or [BitConverter]::ToUInt32($old,$sec+16) -ne 0xe6000 -or $old.Length -ne 0x35b000 -or $payload.Length -gt 0x1000) { throw 'Unexpected executable layout' }
    $b = [byte[]]::new($old.Length+0x1000)
    [Array]::Copy($old,$b,$old.Length); [Array]::Copy($payload,0,$b,$old.Length,$payload.Length)
    [Array]::Copy([BitConverter]::GetBytes([uint32]0xe7000),0,$b,$sec+8,4)
    [Array]::Copy([BitConverter]::GetBytes([uint32]0xe7000),0,$b,$sec+16,4)
    [Array]::Copy([BitConverter]::GetBytes([uint32]0x395000),0,$b,$opt+56,4)
    $off=0x7a8eb; $expected=[byte[]](0x8b,0x45,0x08,0x50,0x8d,0x4d,0xa8)
    for ($i=0;$i -lt $expected.Length;$i++) { if ($b[$off+$i] -ne $expected[$i]) { throw 'Unexpected radar update bytes' } }
    $b[$off]=0xe9
    [Array]::Copy([BitConverter]::GetBytes([int32](0x794000-0x47a8eb-5)),0,$b,$off+1,4)
    $b[$off+5]=0x90; $b[$off+6]=0x90
    [IO.File]::WriteAllBytes($dest,$b)
    Get-FileHash $dest -Algorithm SHA256
} finally { Pop-Location }
