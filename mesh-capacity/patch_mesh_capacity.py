"""Apply engine fixes and expand native capacity in the supported build."""

import argparse
import hashlib
from pathlib import Path
import struct


BASE_SHA256 = '951a291173799105465d887032beeac0a91b23aa8d5545f181e9391eadbb8cbb'
IMAGE_BASE = 0x400000  # The supported executable's .text RVA equals its file offset.
CAPACITY = 1024

# Each entry gives an instruction address and the opcode before its 32-bit constant.
MESH_LIMIT_SITES = {
    0x41E18C: 'c7 00',       # Array cookie, used when destroying the array.
    0x41E192: '68',          # Number of records to construct.
    0x41E388: '81 7d f8',   # Manager shutdown.
    0x41E4A8: '81 7d ec',   # Loader variant: existing-mesh search.
    0x41E554: '81 7d ec',   # Loader variant: free-slot search.
    0x41E784: '81 7d ec',
    0x41E83C: '81 7d ec',
    0x41EA78: '81 7d ec',
    0x41EB24: '81 7d ec',
    0x41ECBE: '81 7d 08',   # Delete by handle.
    0x41ED6F: '81 7d f8',   # Delete all meshes on level exit.
    0x41EE20: '81 7d 08',   # Handle access.
    0x41EECE: '81 7d 08',   # Handle access.
}

MATERIAL_LIMIT_SITES = {
    0x41C91C: 'c7 00',       # Array cookie.
    0x41C922: '68',          # Constructor count.
    0x41CB18: '81 7d f8',   # Cleanup scan.
    0x41CBFF: '81 7d f8',   # Available-slot scan.
    0x41CCE1: '81 7d 08',   # Release by handle.
    0x41CD6D: '81 7d f8',   # Material lookup scan.
    0x41CE13: '81 7d 08',   # Get by handle.
}

# The manager contains 300 pointers at +4 and its counters and special
# entity fields follow the array. Move those fields as the array grows.
ENTITY_FIELDS = {
    0x4B4: [
        0x45E7D2, 0x460A06, 0x461063, 0x461158, 0x461307,
        0x46156E, 0x4615F4, 0x461B77, 0x461B9D, 0x461D39,
        0x4623D7, 0x4624C7, 0x46257E, 0x462663, 0x4626FD,
        0x4627E7, 0x4628B7, 0x4629E6,
        0x6AFAA2, 0x6AFCC1, 0x78C688, 0x78CB42,
    ],
    0x4B8: [0x461A1D],
    0x4C0: [0x460F95, 0x460FA4, 0x4613E3, 0x4613EF, 0x6AFCB9],
    0x4C4: [0x460F9B],
    0x4C8: [0x460FB1, 0x4615D2, 0x46163E, 0x46164A, 0x461655],
}

# Capacity checks before walking the manager's entity array. Independent
# limits on the ship speed and projectile tracking pools are retained.
ENTITY_SCAN_BOUNDS = [0x460A0A, 0x6AFAA8, 0x6AFCC7, 0x78C68E, 0x78CB48]
MOTION_VA = 0x6AE000
MOTION_FILE_OFFSET = 0x275000


def expand_entities(data, patched):
    old_capacity = 300
    growth = 4 * (CAPACITY - old_capacity)
    fields = [
        (addr, field, field + growth)
        for field, addresses in ENTITY_FIELDS.items()
        for addr in addresses
    ]
    limits = [(addr, old_capacity, CAPACITY) for addr in ENTITY_SCAN_BOUNDS]
    sizes = [
        (0x49F823, 0x4CC, 0x4CC + growth),  # Manager allocation.
        (0x460B99, old_capacity * 4, CAPACITY * 4),  # Clear the pointer array.
    ]
    for address, before, after in fields + limits + sizes:
        offset = (address - MOTION_VA + MOTION_FILE_OFFSET
                  if address >= MOTION_VA else address - IMAGE_BASE)
        if struct.unpack_from('<I', data, offset)[0] != before:
            raise ValueError(f'Unexpected entity operand at 0x{address:08x}')
        struct.pack_into('<I', patched, offset, after)


def patch_simulation_rate(patched, rate):
    scheduler_rate = 0x4A2ABF - IMAGE_BASE  # High dword of the double passed to the timer.
    step_seconds = 0x60F6EC - IMAGE_BASE  # Shared float used by the script clock and countdowns.
    if (patched[scheduler_rate - 1:scheduler_rate + 6] != bytes.fromhex('68 00 00 4e 40 6a 00') or
            patched[step_seconds:step_seconds + 4] != struct.pack('<f', 1 / 60)):
        raise ValueError('Unexpected simulation timing constants.')
    struct.pack_into('<I', patched, scheduler_rate, struct.unpack('<II', struct.pack('<d', rate))[1])
    struct.pack_into('<f', patched, step_seconds, 1 / rate)


def patch_allied_forces_medal(patched):
    offset = 0x4A353C - IMAGE_BASE
    original = bytes.fromhex(
        '8b 45 e8 99 f7 7d e4 89 45 d8 db 45 d8 d9 5d e0 '
        'd9 45 e0 dc 1d 30 31 61 00 df e0 f6 c4 01 75 31'
    )
    if patched[offset:offset + len(original)] != original:
        raise ValueError('Unexpected Allied Forces medal calculation.')

    # At least 75% survived iff losses <= floor(total / 4). Comparing
    # counts avoids both fractional truncation and multiplication overflow.
    replacement = bytes.fromhex(
        '8b 4d e4 '    # mov ecx, [ebp-0x1c]  (total)
        '85 c9 '       # test ecx, ecx
        '7e 4a '       # jle 0x4a358d        (skip award if total <= 0)
        'c1 e9 02 '    # shr ecx, 2
        '39 4d e8 '    # cmp [ebp-0x18], ecx  (losses against floor(total / 4))
        '7f 42'        # jg 0x4a358d         (skip award if too many losses)
    )
    patched[offset:offset + len(original)] = replacement.ljust(len(original), b'\x90')


def expand(data, high_resolution=False, simulation_120=False):
    if hashlib.sha256(data).hexdigest() != BASE_SHA256:
        raise ValueError('Unsupported source executable; expected the radar diagnostic baseline.')
    patched = bytearray(data)
    sites = [
        (addr, opcode, 128, CAPACITY)
        for limits in (MESH_LIMIT_SITES, MATERIAL_LIMIT_SITES)
        for addr, opcode in limits.items()
    ]
    sites.extend([
        (0x41E162, '68', 128 * 0x54 + 4, CAPACITY * 0x54 + 4),
        (0x41C8F2, '68', 128 * 0xB8 + 4, CAPACITY * 0xB8 + 4),
    ])
    for address, opcode, before, after in sites:
        prefix = bytes.fromhex(opcode)
        offset = address - IMAGE_BASE
        immediate = offset + len(prefix)
        if data[offset:immediate + 4] != prefix + struct.pack('<I', before):
            raise ValueError(f'Unexpected instruction at 0x{address:08x}')
        struct.pack_into('<I', patched, immediate, after)
    expand_entities(data, patched)
    patch_allied_forces_medal(patched)
    if simulation_120:
        patch_simulation_rate(patched, 120)
    if high_resolution:
        # Keep 800x600 as the HUD's logical coordinate system. Change the
        # pixel dimensions passed to window setup and device startup together.
        for address in (0x406D07, 0x44D838):
            offset = address - IMAGE_BASE
            before = b'\x68' + struct.pack('<I', 600) + b'\x68' + struct.pack('<I', 800)
            if data[offset:offset + len(before)] != before:
                raise ValueError(f'Unexpected display dimensions at 0x{address:08x}')
            struct.pack_into('<I', patched, offset + 1, 1080)
            struct.pack_into('<I', patched, offset + 6, 1440)
    return patched


def write_radar_texture(game_folder):
    ui = game_folder / 'Resource' / 'ui'
    original = (ui / 'ui_radar.tga').read_bytes()
    width, height = struct.unpack_from('<HH', original, 12)
    if (original[:3] != b'\0\0\2' or original[16] != 32 or
            (width, height) != (64, 64) or len(original) < 18 + width * height * 4):
        raise ValueError('Unexpected original minimap texture format.')
    header = bytearray(original[:18])
    struct.pack_into('<HH', header, 12, width * 2, height * 2)
    output = bytearray(header)
    for y in range(height):
        start = 18 + y * width * 4
        row = b''.join(original[x:x + 4] * 2 for x in range(start, start + width * 4, 4))
        output.extend(row * 2)
    output.extend(b'\0' * 8 + b'TRUEVISION-XFILE.\0')
    (ui / 'pg_radar_128.tga').write_bytes(output)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    parser.add_argument('--1440x1080', dest='high_resolution', action='store_true')
    parser.add_argument('--sharper-radar', action='store_true')
    parser.add_argument('--simulation-120', action='store_true')
    args = parser.parse_args()
    if args.source.resolve() == args.output.resolve():
        parser.error('Use a separate output executable.')
    args.output.write_bytes(expand(args.source.read_bytes(), args.high_resolution, args.simulation_120))
    if args.sharper_radar:
        write_radar_texture(args.output.parent)
