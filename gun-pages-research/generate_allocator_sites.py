"""Generate a C table from the separately audited allocator plan."""
import json
from pathlib import Path

root = Path(__file__).resolve().parent
plan = json.loads((root/'allocator-routing-candidates.json').read_text(encoding='utf-8'))
expected = '5ac6acc138342f5e28c780290fe4df629e87e3ce4491bdc4fe409438557179a8'
if plan['sha256'] != expected or len(plan['sites']) != 151:
    raise SystemExit('Unexpected allocator plan')
kinds = {('station','ecx'):0, ('station','edx'):1, ('weapon','eax'):2, ('weapon','edx'):3}
lines = ['/* Generated from allocator-routing-candidates.json; do not edit. */',
         'static const struct allocator_site allocator_sites[] = {']
seen = set()
for site in plan['sites']:
    address = int(site['address'],16)
    raw = bytes.fromhex(site['bytes'])
    if address in seen or len(raw) != 6 or not 0x4b6cf0 <= address < 0x4b8d70:
        raise SystemExit('Invalid allocator site')
    seen.add(address)
    kind = kinds[(site['kind'],site['register'])]
    lines.append(f'    {{0x{address:08x}u, {{{", ".join(f"0x{x:02x}" for x in raw)}}}, {kind}}},')
lines.append('};')
(root/'allocator_sites.generated.h').write_text('\n'.join(lines)+'\n',encoding='ascii')
print(f'Generated {len(seen)} allocator candidates')
