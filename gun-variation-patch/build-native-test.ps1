$ErrorActionPreference = 'Stop'
$binDir = 'C:\MinGW\bin'
$source = Join-Path $PSScriptRoot '..\friendly-cruiser-test\game\PacificGunner.exe'
$temp = Join-Path $PSScriptRoot 'native-section.tmp.exe'
$output = Join-Path $PSScriptRoot 'PacificGunner-gun-variation.exe'
if (Test-Path -LiteralPath $temp) { throw 'Temporary output already exists.' }
if (Test-Path -LiteralPath $output) { throw 'Output already exists.' }
Push-Location $PSScriptRoot
try {
    & "$binDir\gcc.exe" -std=c99 -Os -ffreestanding -fno-stack-protector -fno-asynchronous-unwind-tables -c native_tail.c movement_registry.c native_payload.c entity_ids.c station_registry.c projectile_owners.c
    if ($LASTEXITCODE -ne 0) { throw 'Compilation failed.' }
    & "$binDir\as.exe" --32 -o native_hooks.o native_hooks.s
    if ($LASTEXITCODE -ne 0) { throw 'Assembly failed.' }
    & "$binDir\ld.exe" -T payload.ld -o payload-linked.exe native_hooks.o native_tail.o movement_registry.o native_payload.o entity_ids.o station_registry.o projectile_owners.o
    if ($LASTEXITCODE -ne 0) { throw 'Link failed.' }
    $undefined = @(& "$binDir\nm.exe" -u payload-linked.exe)
    if ($LASTEXITCODE -ne 0 -or $undefined.Count -ne 0) { throw 'Payload has unresolved dependencies.' }
    & "$binDir\objcopy.exe" -O binary -j .payload payload-linked.exe payload.bin
    if ($LASTEXITCODE -ne 0) { throw 'Payload extraction failed.' }
    $symbols = @{}
    foreach ($line in (& "$binDir\nm.exe" -n payload-linked.exe)) {
        if ($line -match '^([0-9a-fA-F]{8})\s+\w\s+(_hook_\w+)$') { $symbols[$Matches[2]] = [Convert]::ToInt32($Matches[1],16) }
    }
    & .\add_patch_section.ps1 -Source $source -Payload (Join-Path $PSScriptRoot 'payload.bin') -Output $temp
    $bytes = [IO.File]::ReadAllBytes($temp)
    function Patch([int]$address,[byte[]]$expected,[string]$symbol,[byte]$opcode) {
        if (-not $symbols.ContainsKey($symbol)) { throw "Missing symbol $symbol" }
        $offset = $address - 0x400000
        for ($i=0; $i -lt $expected.Length; $i++) {
            if ($bytes[$offset+$i] -ne $expected[$i]) { throw ('Unexpected bytes at VA 0x{0:X}' -f ($address+$i)) }
        }
        $bytes[$offset] = $opcode
        [Array]::Copy([BitConverter]::GetBytes([int32]($symbols[$symbol] - ($address+5))),0,$bytes,$offset+1,4)
        for ($i=5; $i -lt $expected.Length; $i++) { $bytes[$offset+$i] = 0x90 }
    }
    Patch 0x4854f4 ([byte[]](0xe8,0xfe,0xd2,0xf7,0xff)) '_hook_event_append' 0xe8
    Patch 0x485733 ([byte[]](0xe8,0xbf,0xd0,0xf7,0xff)) '_hook_event_append' 0xe8
    Patch 0x485b17 ([byte[]](0xe8,0xdb,0xcc,0xf7,0xff)) '_hook_event_append' 0xe8
    Patch 0x4875b0 ([byte[]](0x55,0x8b,0xec,0x83,0xec,0x44)) '_hook_reset' 0xe9
    Patch 0x462540 ([byte[]](0x55,0x8b,0xec,0x83,0xec,0x50)) '_hook_register' 0xe9
    Patch 0x45f2a0 ([byte[]](0x55,0x8b,0xec,0x6a,0xff)) '_hook_collision_owner' 0xe9
    Patch 0x47f3d6 ([byte[]](0xe8,0x18,0x42,0xf8,0xff)) '_hook_bind_plain' 0xe8
    Patch 0x47f29a ([byte[]](0x8b,0x55,0xf0,0x8b,0x42,0x18)) '_hook_conditional_plain' 0xe9
    Patch 0x47f5ad ([byte[]](0xe8,0x41,0x40,0xf8,0xff)) '_hook_bind_enemy' 0xe8
    Patch 0x47f794 ([byte[]](0xe8,0x5a,0x3e,0xf8,0xff)) '_hook_bind_gun' 0xe8
    Patch 0x47f67d ([byte[]](0x68,0x4c,0x38,0x00,0x00)) '_hook_attach_spawn' 0xe9
    Patch 0x47f8e4 ([byte[]](0xe8,0x16,0x2c,0xf8,0xff)) '_hook_attach_finish' 0xe8
    Patch 0x47f8bd ([byte[]](0x8b,0x88,0xbc,0x00,0x00,0x00)) '_hook_gun_override' 0xe9
    Patch 0x47f656 ([byte[]](0x8b,0x4d,0xf0,0x8b,0x51,0x18)) '_hook_conditional_gun' 0xe9
    Patch 0x47f8fd ([byte[]](0x8b,0x45,0xf0,0x8b,0x48,0x18)) '_hook_conditional_plane' 0xe9
    Patch 0x4a15db ([byte[]](0xe8,0xaf,0x0b,0xf6,0xff)) '_hook_id_update' 0xe8
    Patch 0x4a4fb0 ([byte[]](0xe8,0x47,0xc4,0xf5,0xff)) '_hook_station_select' 0xe8
    Patch 0x47bc9a ([byte[]](0x6a,0x01,0x8b,0x4d,0x08)) '_hook_radar_label' 0xe9
    Patch 0x480640 ([byte[]](0xe8,0x51,0x1e,0xf8,0xff)) '_hook_entity_condition' 0xe8
    Patch 0x464743 ([byte[]](0x85,0xc0,0x75,0x04,0xc6,0x45,0xec,0x01)) '_hook_turn' 0xe9
    Patch 0x455b9a ([byte[]](0x85,0xc0,0x75,0x04,0xc6,0x45,0xec,0x01)) '_hook_turn_enemy' 0xe9
    Patch 0x4ab361 ([byte[]](0xdc,0x1d,0x90,0x91,0x61,0x00)) '_hook_threshold' 0xe8
    Patch 0x4ab5e6 ([byte[]](0xe8,0xa6,0x73,0xf5,0xff)) '_hook_camera' 0xe8
    Patch 0x4ab61a ([byte[]](0x0f,0x85,0xd6,0x00,0x00,0x00)) '_hook_marker' 0xe9
    Patch 0x4ab6f6 ([byte[]](0x8b,0x4d,0xf0,0x81,0xc1,0xac,0x00,0x00,0x00)) '_hook_station_transforms' 0xe9
    foreach ($offset in @(0xab638,0xab684,0xab6d4)) {
        $expected = [byte[]](0xe8,0x00,0x00,0x00,0x00)
        if ($bytes[$offset] -ne 0xe8) { throw ('Expected call at 0x{0:X}' -f (0x400000+$offset)) }
        $target = 0x400000 + $offset + 5 + [BitConverter]::ToInt32($bytes,$offset+1)
        if ($target -ne 0x4018cf) { throw ('Unexpected marker call target at 0x{0:X}' -f (0x400000+$offset)) }
        [Array]::Copy([byte[]](0x8b,0x45,0x0c,0x90,0x90),0,$bytes,$offset,5)
    }
    [IO.File]::WriteAllBytes($output,$bytes)
    Remove-Item -LiteralPath $temp
    Get-FileHash -LiteralPath $output -Algorithm SHA256
}
finally { Pop-Location }
