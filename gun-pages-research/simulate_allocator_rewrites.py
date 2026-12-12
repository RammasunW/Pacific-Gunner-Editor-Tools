"""Dry-run the allocator rewrites against the audited executable in memory.

Synthetic trampoline addresses are used deliberately. The result is never
saved as an executable and must not be used as a runtime patch.
"""
import hashlib
import json
from pathlib import Path
import struct

ROOT = Path(__file__).resolve().parent
EXE = ROOT.parent / 'ellipse-speed-comparison-test/game/PacificGunner-ellipse-speed-test.exe'
EXPECTED = '5ac6acc138342f5e28c780290fe4df629e87e3ce4491bdc4fe409438557179a8'
TRAMPOLINES = {('station','ecx'):0x790000, ('station','edx'):0x790100,
               ('weapon','eax'):0x790200, ('weapon','edx'):0x790300}


def main():
    original = EXE.read_bytes()
    if hashlib.sha256(original).hexdigest() != EXPECTED:
        raise SystemExit('Unexpected baseline executable')
    plan = json.loads((ROOT/'allocator-routing-candidates.json').read_text(encoding='utf-8'))
    if plan['sha256'] != EXPECTED or len(plan['sites']) != 151:
        raise SystemExit('Unexpected plan')
    patched = bytearray(original)
    changed = set()
    for site in plan['sites']:
        address = int(site['address'],16)
        pos = address-0x400000
        old = bytes.fromhex(site['bytes'])
        if len(old) != 6 or original[pos:pos+6] != old:
            raise SystemExit(f'Unexpected instruction at {address:#x}')
        if any(i in changed for i in range(pos,pos+6)):
            raise SystemExit(f'Overlapping site at {address:#x}')
        target = TRAMPOLINES[(site['kind'],site['register'])]
        patched[pos:pos+6] = b'\xe8'+struct.pack('<i',target-address-5)+b'\x90'
        changed.update(range(pos,pos+6))
        actual_target = address+5+struct.unpack_from('<i',patched,pos+1)[0]
        if actual_target != target:
            raise SystemExit(f'Invalid call target at {address:#x}')
    compare = 0x4b6d48-0x400000
    if original[compare:compare+4] != bytes.fromhex('83 7d ec 0a'):
        raise SystemExit('Unexpected allocator limit check')
    patched[compare+3] = 20
    changed.add(compare+3)
    if any(before != after and i not in changed for i,(before,after) in enumerate(zip(original,patched))):
        raise SystemExit('Unexpected change outside planned bytes')
    print(f'Simulated and verified {len(plan["sites"])} allocator calls and the 20-slot comparison; no file was modified.')


if __name__ == '__main__':
    main()
