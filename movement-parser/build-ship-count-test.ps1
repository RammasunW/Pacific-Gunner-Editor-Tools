$ErrorActionPreference = 'Stop'
$source = Join-Path $PSScriptRoot '..\ellipse-guidance-test\game\PacificGunner-ellipse-v2.exe'
$output = Join-Path $PSScriptRoot 'PacificGunner-ship-count-v2.exe'
if (Test-Path -LiteralPath $output) { throw 'Output already exists.' }
if ((Get-FileHash -LiteralPath $source -Algorithm SHA256).Hash -ne 'B387E204ECC2961A9B86238290240AFC3BCF2F399ED4B3E74052A03935CFE9CF') { throw 'Unexpected source executable.' }
Push-Location $PSScriptRoot
try {
    & C:\MinGW\bin\as.exe --32 -o ship-count-hook.o ship-count-hook.s
    if ($LASTEXITCODE -ne 0) { throw 'Assembler failed.' }
    & C:\MinGW\bin\objcopy.exe -O binary -j .text ship-count-hook.o ship-count-hook.bin
    if ($LASTEXITCODE -ne 0) { throw 'Payload extraction failed.' }
    $symbols = @(& C:\MinGW\bin\nm.exe -n ship-count-hook.o)
    $symbol = $symbols | Where-Object { $_ -match '^([0-9a-fA-F]+)\s+\w\s+ship_category$' } | Select-Object -First 1
    if (-not $symbol -or $symbol -notmatch '^([0-9a-fA-F]+)') { throw 'Category symbol not found.' }
    $categoryOffset = [Convert]::ToInt32($Matches[1],16)
    $code = [IO.File]::ReadAllBytes((Join-Path $PSScriptRoot 'ship-count-hook.bin'))
    $bytes = [IO.File]::ReadAllBytes($source)
    $pe = [BitConverter]::ToInt32($bytes,0x3c)
    $coff = $pe+4; $optional=$coff+20
    $count=[BitConverter]::ToUInt16($bytes,$coff+2)
    $sections=$optional+[BitConverter]::ToUInt16($bytes,$coff+16)
    $header=$sections+40*($count-1)
    $name=[Text.Encoding]::ASCII.GetString($bytes,$header,8).Trim([char]0)
    if ($name -ne '.motion') { throw 'Expected .motion as final section.' }
    $virtual=[BitConverter]::ToUInt32($bytes,$header+8)
    $rva=[BitConverter]::ToUInt32($bytes,$header+12)
    $rawSize=[BitConverter]::ToUInt32($bytes,$header+16)
    $raw=[BitConverter]::ToUInt32($bytes,$header+20)
    if ($rva -ne 0x2ae000 -or $virtual -ne 0x48d20 -or ($virtual+$code.Length) -gt $rawSize) { throw 'Unexpected payload layout or insufficient section space.' }
    $site=0x80640; $expected=[byte[]](0xe8,0x51,0x1e,0xf8,0xff)
    for ($i=0; $i -lt $expected.Length; $i++) { if ($bytes[$site+$i] -ne $expected[$i]) { throw 'Unexpected wait-condition call.' } }
    for ($i=0; $i -lt $code.Length; $i++) { if ($bytes[$raw+$virtual+$i] -ne 0) { throw 'Section padding is not empty.' } }
    $hookVA=0x400000+$rva+$virtual
    $marker=[byte[]](0x68,0xa0,0x6d,0x6f,0x00)
    $found=-1
    for ($i=0; $i -le $code.Length-$marker.Length; $i++) {
        $match=$true
        for ($j=0; $j -lt $marker.Length; $j++) { if ($code[$i+$j] -ne $marker[$j]) { $match=$false; break } }
        if ($match) { if ($found -ne -1) { throw 'Ambiguous string marker.' }; $found=$i }
    }
    if ($found -lt 0) { throw 'String marker not found.' }
    [Array]::Copy([BitConverter]::GetBytes([uint32]($hookVA+$categoryOffset)),0,$code,$found+1,4)
    [Array]::Copy($code,0,$bytes,$raw+$virtual,$code.Length)
    # Reserve the diagnostic counters at VA 0x6f6e00 in the same last page.
    if (($virtual+$code.Length) -gt 0x48e00 -or $rawSize -lt 0x48e10) { throw 'Hook overlaps diagnostic storage.' }
    [Array]::Copy([BitConverter]::GetBytes([uint32]0x48e10),0,$bytes,$header+8,4)
    $bytes[$site]=0xe8
    [Array]::Copy([BitConverter]::GetBytes([int32]($hookVA-(0x480640+5))),0,$bytes,$site+1,4)
    [IO.File]::WriteAllBytes($output,$bytes)
    Get-FileHash -LiteralPath $output -Algorithm SHA256
}
finally { Pop-Location }
