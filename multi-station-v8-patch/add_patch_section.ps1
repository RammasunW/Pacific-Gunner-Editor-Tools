param(
    [Parameter(Mandatory=$true)][string]$Source,
    [Parameter(Mandatory=$true)][string]$Payload,
    [Parameter(Mandatory=$true)][string]$Output
)
$ErrorActionPreference = 'Stop'
if (Test-Path -LiteralPath $Output) { throw 'Output already exists.' }
$bytes = [IO.File]::ReadAllBytes((Resolve-Path -LiteralPath $Source))
$payloadBytes = [IO.File]::ReadAllBytes((Resolve-Path -LiteralPath $Payload))
if ((Get-FileHash -LiteralPath $Source -Algorithm SHA256).Hash -ne '970FA957E8D53CF15A2917C083B2E285B42310797B4EDB24B43CEDA61E9988CA') { throw 'Unexpected original executable.' }
if ($payloadBytes.Length -eq 0) { throw 'Empty payload.' }
function U16([int]$offset) { [BitConverter]::ToUInt16($bytes, $offset) }
function U32([int]$offset) { [BitConverter]::ToUInt32($bytes, $offset) }
function Align([long]$value,[long]$alignment) { [long]([Math]::Ceiling($value / [double]$alignment) * $alignment) }
$pe = [int](U32 0x3c)
if ((U16 0) -ne 0x5a4d -or (U32 $pe) -ne 0x4550) { throw 'Not a PE file.' }
$coff = $pe + 4
$count = [int](U16 ($coff + 2))
$optional = $coff + 20
if ((U16 $optional) -ne 0x10b -or (U32 ($optional + 28)) -ne 0x400000) { throw 'Unexpected PE format or image base.' }
$fileAlign = U32 ($optional + 36)
$sectionAlign = U32 ($optional + 32)
if ($fileAlign -ne 0x1000 -or $sectionAlign -ne 0x1000 -or $count -ne 6) { throw 'Unexpected section layout.' }
$sectionTable = $optional + (U16 ($coff + 16))
$newHeader = $sectionTable + 40 * $count
if (($newHeader + 40) -gt (U32 ($optional + 60))) { throw 'No room for a section header.' }
for ($i=0; $i -lt 40; $i++) { if ($bytes[$newHeader+$i] -ne 0) { throw 'Section header area is not empty.' } }
$last = $sectionTable + 40 * ($count - 1)
$rva = Align ((U32 ($last + 12)) + [Math]::Max((U32 ($last + 8)), (U32 ($last + 16)))) $sectionAlign
if ($rva -ne 0x2ae000) { throw ('Unexpected new section address: {0:X}' -f $rva) }
$raw = Align $bytes.Length $fileAlign
$rawSize = Align $payloadBytes.Length $fileAlign
$result = [byte[]]::new($raw + $rawSize)
[Array]::Copy($bytes, $result, $bytes.Length)
[Array]::Copy($payloadBytes, 0, $result, $raw, $payloadBytes.Length)
function Put16([int]$offset,[uint16]$value) { [Array]::Copy([BitConverter]::GetBytes($value),0,$result,$offset,2) }
function Put32([int]$offset,[uint32]$value) { [Array]::Copy([BitConverter]::GetBytes($value),0,$result,$offset,4) }
[Array]::Copy([Text.Encoding]::ASCII.GetBytes('.motion'),0,$result,$newHeader,7)
Put32 ($newHeader+8) $payloadBytes.Length
Put32 ($newHeader+12) $rva
Put32 ($newHeader+16) $rawSize
Put32 ($newHeader+20) $raw
Put32 ($newHeader+36) 3758096416
Put16 ($coff+2) ($count+1)
Put32 ($optional+56) (Align ($rva + $payloadBytes.Length) $sectionAlign)
Put32 ($optional+64) 0
[IO.File]::WriteAllBytes($Output, $result)
Write-Output ('Added .motion at VA 0x{0:X}, raw offset 0x{1:X}, payload {2} bytes.' -f (0x400000+$rva),$raw,$payloadBytes.Length)
