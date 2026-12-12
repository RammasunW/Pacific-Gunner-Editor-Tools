"""Preserve the original move.dat while updating its editable point blocks."""
import math
import re


BLOCK = re.compile(r'(?m)^\s*struct\s+move\s*=\s*\r?\n\s*\{[^}]*\};')
NAME = re.compile(r'(string\s+name\s*=\s*")[^"]*("\s*;)')
TYPE = re.compile(r'string\s+type\s*=\s*"(point|float)"\s*;')
POS = re.compile(r'(vec3\s+pos\s*=\s*\()[^)]*(\)\s*;)')
ANG = re.compile(r'(vec3\s+ang\s*=\s*\()[^)]*(\)\s*;)')
VALID_NAME = re.compile(r'[A-Za-z_][A-Za-z0-9_]*\Z')


def save_move_text(original, entities, managed_lines):
    """Rewrite known point blocks by source line, leaving other bytes untouched.

    The text is decoded/encoded as latin-1 by the caller so arbitrary bytes round-trip.
    """
    by_line = {}
    new = []
    for entity in entities:
        if not VALID_NAME.fullmatch(entity['name']):
            raise ValueError('Point names must start with a letter or underscore and contain only letters, digits, and underscores.')
        if any(not math.isfinite(float(entity[k])) for k in ('x', 'y', 'z', 'angle_x', 'angle_y', 'angle_z')):
            raise ValueError('Point coordinates and angles must be finite numbers.')
        line = entity.get('_source_line')
        if line is None:
            new.append(entity)
        elif line in by_line:
            raise ValueError('Duplicate point source reference.')
        else:
            by_line[line] = entity
    seen = set()
    pieces = []
    previous = 0
    for match in BLOCK.finditer(original):
        block = match.group()
        name = NAME.search(block)
        if not name or not TYPE.search(block) or not POS.search(block) or not ANG.search(block):
            continue
        line = original.count('\n', 0, match.start() + name.start()) + 1
        if line not in managed_lines:
            continue
        seen.add(line)
        pieces.append(original[previous:match.start()])
        previous = match.end()
        entity = by_line.get(line)
        if entity is None:
            continue
        old = entity.get('_original')
        current = tuple(entity[k] for k in ('name', 'x', 'y', 'z', 'angle_x', 'angle_y', 'angle_z'))
        if old != current:
            if old is None or old[0] != current[0]:
                block = NAME.sub(lambda m: m.group(1) + entity['name'] + m.group(2), block, count=1)
            if old is None or old[1:4] != current[1:4]:
                value = ', '.join(format(float(entity[k]), '.9g') for k in ('x', 'y', 'z'))
                block = POS.sub(lambda m: m.group(1) + value + m.group(2), block, count=1)
            if old is None or old[4:7] != current[4:7]:
                value = ', '.join(format(float(entity[k]), '.9g') for k in ('angle_x', 'angle_y', 'angle_z'))
                block = ANG.sub(lambda m: m.group(1) + value + m.group(2), block, count=1)
        pieces.append(block)
    if set(managed_lines) != seen or set(by_line) - seen:
        raise ValueError('Could not find all original point blocks; nothing was saved.')
    pieces.append(original[previous:])
    newline = '\r\n' if '\r\n' in original else '\n'
    for entity in new:
        if entity['type'] not in ('point', 'float'):
            raise ValueError('New move entries must be point or float.')
        def vec(keys):
            return ', '.join(format(float(entity[key]), '.9g') for key in keys)
        pieces.append(newline + newline.join(('struct move =', '{',
            f'\tstring name = "{entity["name"]}";', f'\tstring type = "{entity["type"]}";',
            f'\tvec3 pos = ({vec(("x", "y", "z"))});',
            f'\tvec3 ang = ({vec(("angle_x", "angle_y", "angle_z"))});', '};', '')))
    return ''.join(pieces)
