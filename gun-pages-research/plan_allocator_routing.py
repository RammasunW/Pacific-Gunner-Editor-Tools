"""Enumerate exact stride instructions in the original gun allocator.

This produces an auditable plan only; it never modifies an executable.  A
matching multiply is a candidate, not proof that every resulting access is
safe to redirect.  Branches, flags, exception paths and every surrounding
use still require review before any patch is installed.
"""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import re

EXPECTED = '5ac6acc138342f5e28c780290fe4df629e87e3ce4491bdc4fe409438557179a8'
START, END = 0x4b6cf0, 0x4b8d70
PATTERNS = {
    bytes.fromhex('69 c9 1c 01 00 00'): ('station', 'ecx'),
    bytes.fromhex('69 d2 1c 01 00 00'): ('station', 'edx'),
    bytes.fromhex('69 d2 7c 11 00 00'): ('weapon', 'edx'),
    bytes.fromhex('69 c0 7c 11 00 00'): ('weapon', 'eax'),
}
LINE = re.compile(r'^\s*([0-9a-f]+):\s+((?:[0-9a-f]{2}\s+)+)\s*(\S+)\s*(.*)$')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('exe', type=Path)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    data = args.exe.read_bytes()
    if hashlib.sha256(data).hexdigest() != EXPECTED:
        raise SystemExit('Unexpected executable; allocator addresses must be revalidated.')
    dis = subprocess.check_output(['objdump', '-d', '-Mintel',
        f'--start-address={START}', f'--stop-address={END}', str(args.exe)], text=True)
    sites = []
    for line in dis.splitlines():
        match = LINE.match(line)
        if not match:
            continue
        address, raw, mnemonic, operands = match.groups()
        address = int(address, 16)
        code = bytes.fromhex(raw)
        if code not in PATTERNS:
            continue
        if mnemonic != 'imul' or data[address-0x400000:address-0x400000+len(code)] != code:
            raise SystemExit(f'Disassembly mismatch at {address:#x}')
        kind, register = PATTERNS[code]
        sites.append({'address': f'0x{address:08x}', 'bytes': code.hex(' '),
                      'kind': kind, 'register': register, 'instruction': f'{mnemonic} {operands}'})
    if len(sites) != 151 or len({s['address'] for s in sites}) != len(sites):
        raise SystemExit(f'Unexpected allocator candidate count: {len(sites)}')
    args.output.write_text(json.dumps({'sha256': EXPECTED, 'scope': 'allocator only',
        'warning': 'Candidates require manual verification; no patch was applied.',
        'sites': sites}, indent=2)+'\n', encoding='utf-8')
    print(f'Wrote {len(sites)} allocator candidates to {args.output}')


if __name__ == '__main__':
    main()
