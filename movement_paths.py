"""Read and safely edit experimental level-spawn options."""
import math
import re
from pathlib import Path

NAME = re.compile(r"[A-Za-z_][A-Za-z0-9_]{0,62}\Z")
GUN_TYPES = ('30_cal', '50_cal', '20_mm', '40_mm', '3_inch', '155_mm', '8_inch')
GUN_STATIONS = ('Btl_Mn', 'Btl_3a', 'Btl_3b', 'Btl_40', 'Btl_20', 'Des_3', 'Des_40', 'Des_20a', 'Des_20b', 'Cru_3', 'Cru_40', 'Cru_20', 'Cru_50', 'Cru_30', 'Esc_20a', 'Esc_20b', 'Esc_50', 'Esc_30', 'Snd_30', 'Snd_50', 'Blg_50', 'Blg_20', 'Blg_40', 'Blg_155', 'Bsm_30', 'Bsm_50', 'Bsm_20')
NUMBER = re.compile(r"[+-]?(?:\d+(?:\.\d*)?|\.\d+)\Z")
SPEED_NUMBER = re.compile(r"\+?(?:\d+(?:\.\d*)?|\.\d+)\Z")

def ship_speed(value):
    if not SPEED_NUMBER.fullmatch(value) or not 0 <= float(value) <= 100:
        raise ValueError('Speed must be a decimal multiplier from 0 to 100.')
    return float(value)


def number(value):
    if not NUMBER.fullmatch(value):
        raise ValueError("expected a decimal number")
    result = float(value)
    if not math.isfinite(result) or abs(result) > 10000:
        raise ValueError("number outside supported range")
    return result


def read_level_script(filename):
    return parse_level_text(Path(filename).read_text(encoding="utf-8-sig"))


def parse_level_text(text):
    """Return level events, spawns, movements and validation warnings.

    Data describes the script, not entities currently alive during gameplay.
    Aircraft path names are intentionally not treated as move.dat points.
    """
    result = {"events": [], "spawns": [], "movements": [], "conditions": [], "warnings": []}
    ids = set()
    for line_no, raw in enumerate(text.splitlines(), 1):
        stripped = raw.strip()
        if not stripped or stripped.startswith((";", "#")):
            continue
        parts = stripped.split()
        command = parts[0]
        if not command.startswith("event_"):
            continue
        result["events"].append({"line": line_no, "text": stripped})
        if command == "event_clear_entity:" and len(parts) >= 4:
            result["conditions"].append({"line": line_no, "category": parts[2], "threshold": parts[3]})
        if command not in ("event_add_entity:", "event_add_entity_gun:", "event_add_entity3:"):
            continue
        required = 5 if command == "event_add_entity:" else 7
        if len(parts) < required:
            result["warnings"].append(f"Line {line_no}: incomplete spawn event")
            continue
        parts = parts[:required] + list(iter_options(parts[required:]))
        spawn = {"line": line_no, "command": command, "time": parts[1], "faction": parts[2],
                 "entity": parts[3], "placement": parts[4], "options": {}}
        if command == "event_add_entity_gun:":
            spawn.update(gun=parts[5], gun_flag=parts[6])
        if command == "event_add_entity3:":
            spawn.update(formation=parts[5], wave=parts[6], is_aircraft_path=True)
        else:
            spawn["is_aircraft_path"] = False
        result["spawns"].append(spawn)
        options = spawn["options"]
        invalid = False
        for token in parts[required:]:
            if "=" not in token:
                invalid = True
                break
            key, value = token.split("=", 1)
            if key in options:
                invalid = True
                break
            options[key] = value
        if invalid:
            result["warnings"].append(f"Line {line_no}: invalid or duplicate option")
            continue
        for key in ("id", "requires_alive"):
            if key in options and not NAME.fullmatch(options[key]):
                result["warnings"].append(f"Line {line_no}: invalid {key}")
                invalid = True
        if "id" in options:
            if options["id"] in ids:
                result["warnings"].append(f"Line {line_no}: duplicate ID {options['id']}")
            ids.add(options["id"])
        if invalid:
            continue
        movement = options.get("move")
        allowed = {"id", "requires_alive"}
        if "speed" in options:
            try:
                if spawn['is_aircraft_path']:
                    raise ValueError('speed is for ship spawns')
                ship_speed(options['speed'])
                allowed.add('speed')
            except ValueError:
                result['warnings'].append(f"Line {line_no}: invalid ship speed")
        if command == "event_add_entity_gun:":
            allowed |= {"attach_to", "gun_type"}
            if options.get('attach_to') and not NAME.fullmatch(options['attach_to']):
                result['warnings'].append(f"Line {line_no}: invalid attach_to")
            if options.get('gun_type') and options['gun_type'] not in GUN_TYPES:
                result['warnings'].append(f"Line {line_no}: invalid gun_type")
        if movement == "turn":
            try:
                rate = number(options["turn_rate"])
                if set(options) - (allowed | {"move", "turn_rate"}):
                    raise ValueError("unknown option")
            except (KeyError, ValueError):
                result["warnings"].append(f"Line {line_no}: invalid turn options")
                continue
            route = dict(kind="turn", turn_rate=rate)
        elif movement == "ellipse":
            try:
                keys = ("center_x", "center_z", "radius_x", "radius_z")
                values = [number(options[key]) for key in keys]
                rotation = number(options.get('rotation', '0'))
                direction = options["direction"]
                if (min(values[2:]) < 100 or direction not in ("positive", "negative") or
                        set(options) - (allowed | {"move", *keys, "direction", "rotation"})):
                    raise ValueError("invalid ellipse")
            except (KeyError, ValueError):
                result["warnings"].append(f"Line {line_no}: invalid ellipse options")
                continue
            route = dict(zip(keys, values), kind="ellipse", direction=direction, rotation=rotation)
        elif movement is not None:
            result["warnings"].append(f"Line {line_no}: unsupported movement {movement!r}")
            continue
        else:
            if set(options) - allowed:
                result["warnings"].append(f"Line {line_no}: unsupported option")
            continue
        if spawn["is_aircraft_path"]:
            result["warnings"].append(f"Line {line_no}: aircraft path spawns do not use ship movement")
            continue
        route.update(faction=spawn["faction"], entity=spawn["entity"], placement=spawn["placement"],
                     line=line_no, id=options.get("id"), requires_alive=options.get("requires_alive"))
        result["movements"].append(route)
    guns = [s for s in result['spawns'] if s['command'] == 'event_add_entity_gun:']
    for index, spawn in enumerate(guns, 1):
        # Script order is an estimate: a skipped or destroyed gun can change
        # the actual runtime slot allocated to a later spawn.
        spawn['gun_order'] = index
    parents = {s['options']['id']: s for s in result['spawns']
               if s['options'].get('id') and s['faction'].lower() == 'friend' and
               ((s['command'] == 'event_add_entity_gun:' and not s['options'].get('attach_to')) or s['is_aircraft_path'])}
    for spawn in guns:
        parent_id = spawn['options'].get('attach_to')
        if parent_id:
            parent = parents.get(parent_id)
            if parent is None or parent['line'] >= spawn['line']:
                result['warnings'].append(f"Line {spawn['line']}: attachment target {parent_id} is missing or later")
            else:
                spawn['parent_line'] = parent['line']
    if len(guns) > 20:
        result['warnings'].append(f"Script has {len(guns)} gun spawns; the 20-position build supports 20 active slots (some events may occur at different times)")
    return result


class GunOrderAmbiguous(ValueError):
    """A reorder is possible, but slot-based ammo cannot be remapped safely."""


def move_gun_order(text, line_number, direction, allow_ambiguous=False):
    """Swap adjacent gun events and keep their numeric ammo assignments.

    Numbers are stable only for a simple initial group of unconditional gun
    spawns. Ambiguous timing requires explicit opt-in and leaves ammo targets
    unchanged; new out-of-order ID dependencies are always rejected.
    """
    if direction not in (-1, 1):
        raise ValueError('Choose an earlier or later position.')
    level = parse_level_text(text)
    guns = [s for s in level['spawns'] if s['command'] == 'event_add_entity_gun:']
    index = next((i for i, s in enumerate(guns) if s['line'] == line_number), None)
    if index is None or not 0 <= index + direction < len(guns):
        raise ValueError('There is no neighboring gun in that direction.')
    reasons = []
    if len(guns) > 20 or any(s['options'].get('requires_alive') for s in guns):
        reasons.append('conditional spawns or more than 20 gun events')
    other = index + direction
    a, b = sorted((guns[index]['line'], guns[other]['line']))
    events = level['events']
    if any(a < e['line'] < b for e in events):
        reasons.append('other events between these guns')
    if any(e['text'].startswith(('event_wait:', 'event_clear_entity:', 'event_end:'))
           and e['line'] < max(g['line'] for g in guns) for e in events):
        reasons.append('a wait or level boundary before the final gun')
    try:
        if len({number(s['time']) for s in guns}) != 1:
            raise ValueError()
    except ValueError:
        reasons.append('different or invalid gun delays')
    lines = text.splitlines(keepends=True)
    left, right = lines[a-1].rstrip('\r\n'), lines[b-1].rstrip('\r\n')
    left_end, right_end = lines[a-1][len(left):], lines[b-1][len(right):]
    lines[a-1], lines[b-1] = right + left_end, left + right_end
    swapped = parse_level_text(''.join(lines))
    def premature_references(parsed):
        known = {s['options'].get('id') for s in parsed['spawns'] if s['options'].get('id')}
        seen, bad = set(), set()
        for s in parsed['spawns']:
            for key in ('attach_to', 'requires_alive'):
                target = s['options'].get(key)
                if target and target in known and target not in seen:
                    bad.add((s['entity'], s['placement'], key, target))
            if s['options'].get('id'):
                seen.add(s['options']['id'])
        return bad
    newly_bad = premature_references(swapped) - premature_references(level)
    if newly_bad:
        _, _, key, target = next(iter(newly_bad))
        raise ValueError(f'This move would put {key}={target} before its parent spawn.')
    slot_a, slot_b = sorted((index, other))
    ammo = re.compile(r'^(\s*event_add_ammo:\s+\S+\s+)(\d+)(?=\s|$)', re.IGNORECASE)
    matches = []
    for i, line in enumerate(lines):
        match = ammo.match(line)
        if not match or int(match.group(2)) not in (slot_a, slot_b):
            continue
        if i + 1 < b:
            reasons.append('an ammo event before both guns exist')
        matches.append((i, match))
    if reasons and not allow_ambiguous:
        raise GunOrderAmbiguous('Gun slots may differ at runtime because of ' + ', '.join(reasons) +
                                '. Reordering also changes event timing. Ammo assignments will remain unchanged; review them afterward.')
    if reasons:
        return ''.join(lines), guns[other]['line']
    for i, match in matches:
        line = lines[i]
        replacement = slot_b if int(match.group(2)) == slot_a else slot_a
        lines[i] = line[:match.start(2)] + str(replacement) + line[match.end(2):]
    return ''.join(lines), guns[other]['line']


def edit_spawn(text, line_number, identifier, requires, movement, fields):
    """Replace only supported metadata on one spawn, preserving other lines and comments."""
    level = parse_level_text(text)
    spawn = next((s for s in level['spawns'] if s['line'] == line_number), None)
    if spawn is None:
        raise ValueError('This line is not a supported spawn event.')
    for value, label in ((identifier, 'Identifier'), (requires, 'Requires alive')):
        if value and not NAME.fullmatch(value):
            raise ValueError(f'{label} must start with a letter or underscore and contain only letters, digits, and underscores (maximum 63 characters).')
    if identifier and any(s['line'] != line_number and s['options'].get('id') == identifier for s in level['spawns']):
        raise ValueError('Another spawn already uses this identifier.')
    if movement != 'none' and spawn['is_aircraft_path']:
        raise ValueError('Ship movement cannot be applied to an aircraft-path spawn.')
    if 'speed' in fields:
        speed = fields['speed'].strip()
        if speed:
            if spawn['is_aircraft_path']:
                raise ValueError('Speed applies to ship spawns, not aircraft paths.')
            ship_speed(speed)
    is_gun = spawn['command'] == 'event_add_entity_gun:'
    if is_gun and 'attach_to' in fields:
        attach = fields['attach_to'].strip()
        if attach and not NAME.fullmatch(attach):
            raise ValueError('Attachment ID is invalid.')
        if attach and (identifier or movement != 'none'):
            raise ValueError('Edit the parent ship or aircraft to set its ID or route.')
    options = []
    if is_gun and fields.get('attach_to', '').strip():
        options.append('attach_to=' + fields['attach_to'].strip())
    if is_gun and fields.get('gun_type', '').strip():
        weapon = fields['gun_type'].strip()
        if weapon not in GUN_TYPES:
            raise ValueError('Choose a supported gun type.')
        options.append('gun_type=' + weapon)
    if identifier:
        options.append('id=' + identifier)
    if requires:
        options.append('requires_alive=' + requires)
    if 'speed' in fields and speed:
        options.append('speed=' + speed)
    if movement == 'turn':
        number(fields.get('turn_rate', ''))
        options.extend(('move=turn', 'turn_rate=' + fields['turn_rate']))
    elif movement in ('circle', 'ellipse'):
        keys = ('center_x', 'center_z', 'radius_x', 'radius_z')
        values = {key: fields.get(key, '').strip() for key in keys}
        if movement == 'circle':
            values['radius_z'] = values['radius_x']
        try:
            parsed = {key: number(value) for key, value in values.items()}
        except ValueError as exc:
            raise ValueError('Centers and radii must be decimal numbers between -10000 and 10000.') from exc
        if parsed['radius_x'] < 100 or parsed['radius_z'] < 100:
            raise ValueError('Both radii must be at least 100.')
        direction = fields.get('direction', '')
        if direction not in ('positive', 'negative'):
            raise ValueError('Choose a direction.')
        options.append('move=ellipse')
        options.extend(f'{key}={values[key]}' for key in keys)
        options.append('direction=' + direction)
        rotation = fields.get('rotation', '0').strip() or '0'
        try:
            angle = number(rotation)
        except ValueError as exc:
            raise ValueError('Rotation must be a decimal number between -10000 and 10000 degrees.') from exc
        if angle:
            options.append('rotation=' + rotation)
    elif movement != 'none':
        raise ValueError('Unknown movement mode.')

    lines = text.splitlines(keepends=True)
    line = lines[line_number - 1]
    body = line.rstrip('\r\n')
    ending = line[len(body):]
    tokens = list(re.finditer(r'\S+', body))
    required = 5 if spawn['command'] == 'event_add_entity:' else 7
    managed = {'id', 'requires_alive', 'move', 'turn_rate', 'center_x', 'center_z', 'radius_x', 'radius_z', 'direction', 'rotation'}
    if 'speed' in fields:
        managed.add('speed')
    if is_gun:
        if 'attach_to' in fields:
            managed.add('attach_to')
        if 'gun_type' in fields:
            managed.add('gun_type')
        station = fields.get('gun', spawn['gun']).strip()
        facing = fields.get('gun_flag', spawn['gun_flag']).strip()
        if not station or re.search(r'[\s;#]', station):
            raise ValueError('Gun station must be a single nonempty token.')
        if facing not in ('0', '1'):
            raise ValueError('Facing must be 0 or 1.')
    comment = next((i for i, token in enumerate(tokens[required:], required)
                    if token.group().startswith((';', '#'))), len(tokens))
    extras = [token.group() for token in tokens[required:comment]
              if token.group().split('=', 1)[0] not in managed]
    entity = fields.get('entity', spawn['entity']).strip()
    if not entity or re.search(r'[\s;#]', entity):
        raise ValueError('Entity definition must be a single nonempty token.')
    replacements = {3: entity}
    if is_gun:
        replacements.update({5: station, 6: facing})
    if spawn['is_aircraft_path']:
        path = fields.get('aircraft_path', spawn['placement']).strip()
        position = fields.get('formation_position', spawn['formation']).strip()
        formation_id = fields.get('formation_id', spawn['wave']).strip()
        if not path or re.search(r'[\s;#]', path):
            raise ValueError('Aircraft path must be a single nonempty name.')
        if not re.fullmatch(r'[fb][0-5]', position):
            raise ValueError('Formation position must be f0–f5 or b0–b5.')
        if not re.fullmatch(r'[0-9]+', formation_id) or int(formation_id)>2147483647:
            raise ValueError('Formation ID must be a nonnegative integer.')
        replacements.update({4: path, 5: position, 6: formation_id})
    prefix = body[:tokens[required - 1].end()]
    for index, value in sorted(replacements.items(), reverse=True):
        prefix = prefix[:tokens[index].start()] + value + prefix[tokens[index].end():]
    suffix = body[tokens[comment].start():] if comment < len(tokens) else ''
    tail = extras + options
    lines[line_number - 1] = prefix + ((' ' + ' '.join(tail)) if tail else '') + ((' ' + suffix) if suffix else '') + ending
    return ''.join(lines)


def add_attached_gun(text, parent_line, station, facing, identifier='',
                     placeholder_entity='', placeholder_placement=''):
    """Attach to a gunner ship or friendly plane, assigning an ID if needed."""
    level = parse_level_text(text)
    parent = next((s for s in level['spawns'] if s['line'] == parent_line), None)
    plane = bool(parent and parent['is_aircraft_path'] and parent['faction'].lower() == 'friend')
    ship = bool(parent and parent['command'] == 'event_add_entity_gun:' and
                parent['faction'].lower() == 'friend' and not parent['options'].get('attach_to'))
    if not (plane or ship):
        raise ValueError('Select a friendly gunner ship or friendly aircraft first.')
    if not station or re.search(r'[\s;#]', station) or facing not in ('0', '1'):
        raise ValueError('Enter a station and choose facing 0 or 1.')
    existing = parent['options'].get('id', '')
    if existing:
        if sum(s['options'].get('id') == existing for s in level['spawns']) != 1:
            raise ValueError('The parent identifier is used by more than one spawn.')
        identifier = existing
    elif not NAME.fullmatch(identifier):
        raise ValueError('Enter a valid unique parent identifier.')
    elif any(s['options'].get('id') == identifier for s in level['spawns']):
        raise ValueError('Another spawn already uses this identifier.')
    lines = text.splitlines(keepends=True)
    if not existing:
        line = lines[parent_line - 1]
        body = line.rstrip('\r\n')
        ending = line[len(body):]
        comment = re.search(r'(?<!\S)[;#]', body)
        pos = comment.start() if comment else len(body)
        before, after = body[:pos].rstrip(), body[pos:]
        lines[parent_line - 1] = before + ' id=' + identifier + (' ' + after if after else '') + ending
    entity = placeholder_entity if plane else parent['entity']
    placement = placeholder_placement if plane else parent['placement']
    if plane and (not entity or not placement):
        raise ValueError('A valid placeholder entity and point are required for an aircraft gun.')
    text, new_line = insert_spawn(''.join(lines), parent_line, 'after', 'event_add_entity_gun:', '0.0',
                                  parent['faction'], entity, placement, station, facing)
    lines = text.splitlines(keepends=True)
    raw = lines[new_line - 1]
    body = raw.rstrip('\r\n')
    lines[new_line - 1] = body + ' attach_to=' + identifier + (' gun_type=50_cal' if plane else '') + raw[len(body):]
    return ''.join(lines), new_line


def delete_level_spawn(text, line_number):
    """Remove one spawn event; leave placements and all other lines untouched."""
    level = parse_level_text(text)
    spawn = next((s for s in level['spawns'] if s['line'] == line_number), None)
    if not spawn:
        raise ValueError('Select a spawn to remove.')
    name = spawn['options'].get('id')
    if any(name and s['options'].get('attach_to') == name for s in level['spawns']):
        raise ValueError('Remove or reattach this entity’s guns first.')
    lines = text.splitlines(keepends=True)
    del lines[line_number - 1]
    return ''.join(lines)


def delete_gun_spawn(text, line_number):
    spawn = next((s for s in parse_level_text(text)['spawns'] if s['line'] == line_number), None)
    if not spawn or spawn['command'] != 'event_add_entity_gun:':
        raise ValueError('Select a gun spawn to remove.')
    return delete_level_spawn(text, line_number)


def iter_options(tokens):
    for token in tokens:
        if token.startswith((";", "#")):
            break
        yield token


def insert_spawn(text, anchor_line, where, command, delay, faction, entity, placement, extra1='', extra2=''):
    """Insert a spawn before or after an existing event, preserving other text."""
    events = parse_level_text(text)['events']
    if not any(event['line'] == anchor_line for event in events):
        raise ValueError('Select an existing event as the insertion point.')
    if where not in ('before', 'after'):
        raise ValueError('Choose before or after.')
    if command not in ('event_add_entity:', 'event_add_entity_gun:', 'event_add_entity3:'):
        raise ValueError('Choose a spawn command.')
    try:
        if number(delay) < 0:
            raise ValueError()
    except ValueError as exc:
        raise ValueError('Delay must be a nonnegative decimal up to 10000.') from exc
    if faction not in ('friend', 'enemy'):
        raise ValueError('Choose friend or enemy.')
    fields = [entity, placement] + ([extra1, extra2] if command != 'event_add_entity:' else [])
    if any(not value or re.search(r'[\s;#]', value) for value in fields):
        raise ValueError('Entity, placement, and required extra fields must be single nonempty tokens.')
    lines = text.splitlines(keepends=True)
    anchor = lines[anchor_line - 1]
    newline = '\r\n' if '\r\n' in text else '\n'
    new_line = ' '.join([command, delay, faction] + fields) + newline
    if where == 'before':
        lines.insert(anchor_line - 1, new_line)
        line = anchor_line
    else:
        if not anchor.endswith(('\n', '\r')):
            lines[anchor_line - 1] += newline
        lines.insert(anchor_line, new_line)
        line = anchor_line + 1
    return ''.join(lines), line


def read_ship_movements(filename):
    level = read_level_script(filename)
    return level["movements"], level["warnings"]


def ellipse_points(route, count=361):
    sign = 1 if route["direction"] == "positive" else -1
    angle = math.radians(route.get('rotation', 0))
    c, s = math.cos(angle), math.sin(angle)
    points = []
    for i in range(count):
        phase = sign * 2 * math.pi * i / (count - 1)
        x, z = route['radius_x'] * math.cos(phase), route['radius_z'] * math.sin(phase)
        points.append((route['center_x'] + c * x - s * z, route['center_z'] + s * x + c * z))
    return points
