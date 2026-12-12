"""Inventory likely gun-station access sites in the known experimental build.

Candidates need manual review: a matching offset alone does not prove a
reference belongs to a station, and indirect accesses are not exhaustive.
"""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess

EXPECTED = '5ac6acc138342f5e28c780290fe4df629e87e3ce4491bdc4fe409438557179a8'
LINE = re.compile(r'^\s*([0-9a-f]+):\s*((?:[0-9a-f]{2}\s+)+)\s*([a-z][a-z0-9.]*)\s*(.*)$')
HEX = re.compile(r'0x([0-9a-f]+)')


def classify(mnemonic, operands):
    values = [int(v, 16) for v in HEX.findall(operands)]
    hits = []
    if mnemonic == 'imul' and values and values[-1] == 0x11c:
        hits.append('station stride')
    if mnemonic == 'imul' and values and values[-1] == 0x117c:
        hits.append('weapon stride')
    if any(0x2c878 <= n < 0x2d390 for n in values) and '[' in operands:
        hits.append('station field candidate')
    if 0xb328 in values and '[' in operands:
        hits.append('selected slot candidate')
    return hits


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('exe', type=Path)
    parser.add_argument('--objdump', default='objdump')
    args = parser.parse_args()
    digest = hashlib.sha256(args.exe.read_bytes()).hexdigest()
    if digest != EXPECTED:
        raise SystemExit('Unexpected executable; audit addresses need revalidation.')
    proc = subprocess.run([args.objdump, '-d', '-Mintel', str(args.exe)],
                          check=True, capture_output=True, text=True, errors='replace')
    counts = {}
    for line in proc.stdout.splitlines():
        match = LINE.match(line)
        if not match:
            continue
        address, _, mnemonic, operands = match.groups()
        categories = classify(mnemonic, operands)
        for category in categories:
            counts[category] = counts.get(category, 0) + 1
        if categories:
            print(f"{address}\t{', '.join(categories)}\t{mnemonic} {operands}")
    print('\nCandidate counts: ' + ', '.join(f'{k}: {v}' for k, v in sorted(counts.items())))
    print('Candidates can overlap and include unrelated instructions; indirect accesses are omitted.')


if __name__ == '__main__':
    main()
