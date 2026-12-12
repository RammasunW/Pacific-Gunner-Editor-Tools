"""Build 3D scene updates from the map editor's current level."""

import base64
from functools import lru_cache
from io import BytesIO
import math
import re
import struct


TOKEN = re.compile(r'//[^\n]*|\#[^\n]*|"[^"]*"|[{}]|[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?|[\w.]+')
BLOCK = re.compile(r'//[^\n]*|^[ \t]*;[^\n]*|"[^"]*"|\bstruct\s+(\w+)\s*=\s*\{|[{}]', re.M)


def records(text):
    """Yield a DAT struct's type, own fields, and child structs."""
    stack = []
    for match in BLOCK.finditer(text):
        token = match[0]
        if match[1]:
            if stack:
                stack[-1][1].append(text[stack[-1][3]:match.start()])
            stack.append([match[1], [], [], match.end()])
        elif token == '}' and stack:
            name, fields, children, start = stack.pop()
            fields.append(text[start:match.start()])
            record = (name, ''.join(fields), children)
            if not stack:
                yield record
            else:
                stack[-1][2].append(record)
                stack[-1][3] = match.end()


def string_field(text, key, default=''):
    match = re.search(r'\b' + key + r'\s*=\s*"([^"]*)"', text)
    return match[1] if match else default


def vector_field(text, key):
    match = re.search(r'\b' + key + r'\s*=\s*\(([^)]*)\)', text)
    return tuple(map(float, match[1].split(','))) if match else (0, 0, 0)


def entity_catalog(data_dir):
    sources = []
    for faction in ('friend', 'enemy'):
        path = data_dir / f'{faction}.dat'
        if path.is_file():
            sources.append((faction, path, path.stat().st_mtime_ns))
    return read_entity_catalog(tuple(sources))


@lru_cache(maxsize=8)
def read_entity_catalog(sources):
    result = {'friend': set(), 'enemy': set()}
    for faction, path, _ in sources:
        for kind, fields, _ in records(path.read_text(encoding='latin1')):
            name = string_field(fields, 'name')
            if kind != faction or not name:
                continue
            entity_type = string_field(fields, 'type').upper()
            side = next((side for side in result
                         if entity_type.startswith(f'ENT_TYPE_{side.upper()}_')), faction)
            result[side].add(name)
    return {side: sorted(names, key=str.casefold) for side, names in result.items()}


def x_tokens(data):
    if data[:4] != b'xof ' or data[12:16] not in (b'0032', b'0064'):
        raise ValueError('Invalid DirectX mesh header')
    if data[8:12] == b'txt ':
        for token in TOKEN.findall(data[16:].decode('latin1')):
            if token.startswith(('//', '#')):
                continue
            try:
                yield float(token)
            except ValueError:
                yield token
        return
    if data[8:12] != b'bin ':
        raise ValueError('Unsupported DirectX mesh encoding')
    position = 16
    float_code = 'd' if data[12:16] == b'0064' else 'f'
    while position < len(data):
        token, = struct.unpack_from('<H', data, position)
        position += 2
        if token in (1, 2, 3, 6, 7):
            count, = struct.unpack_from('<I', data, position)
            position += 4
            if token in (1, 2):
                end = position + count
                name = data[position:end].decode('latin1').rstrip('\0')
                yield '"' + name + '"' if token == 2 else name
                position = end + (2 if token == 2 else 0)
            elif token == 3:
                yield count
            else:
                code = 'I' if token == 6 else float_code
                yield from struct.unpack_from(f'<{count}{code}', data, position)
                position += count * struct.calcsize(code)
        elif token == 5:
            position += 16  # GUID in a template
        elif token in (10, 11):
            yield '{' if token == 10 else '}'
        elif token not in (*range(12, 21), 31, *range(40, 53)):
            raise ValueError(f'Unknown DirectX token {token}')


def x_blocks(tokens):
    """Parse named objects and their immediate numeric data."""
    stack = []
    prefix = []
    for token in tokens:
        if token == '{':
            stack.append((prefix[0] if prefix else '', [], []))
            prefix.clear()
        elif token == '}':
            if not stack:
                raise ValueError('Unbalanced DirectX object')
            block = stack.pop()
            if stack:
                stack[-1][2].append(block)
            else:
                yield block
            prefix.clear()
        elif isinstance(token, str) and not token.startswith('"'):
            prefix.append(token)
        elif stack:
            stack[-1][1].append(token)
            prefix.clear()
    if stack:
        raise ValueError('Unclosed DirectX object')


IDENTITY = (1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)


def rotation(angles):
    """DirectX-style row matrices, applying roll, pitch, then yaw."""
    sx, sy, sz = (math.sin(math.radians(a)) for a in angles)
    cx, cy, cz = (math.cos(math.radians(a)) for a in angles)
    pitch = (1, 0, 0, 0, 0, cx, sx, 0, 0, -sx, cx, 0, 0, 0, 0, 1)
    yaw = (cy, 0, -sy, 0, 0, 1, 0, 0, sy, 0, cy, 0, 0, 0, 0, 1)
    roll = (cz, sz, 0, 0, -sz, cz, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1)
    return multiply(multiply(roll, pitch), yaw)


def multiply(a, b):
    return tuple(sum(a[row + k] * b[4 * k + col] for k in range(4))
                 for row in range(0, 16, 4) for col in range(4))


def transform(matrix, x, y, z):
    return tuple(x * matrix[i] + y * matrix[4 + i] + z * matrix[8 + i] + matrix[12 + i]
                 for i in range(3))


def mesh_parts(blocks, matrix=IDENTITY):
    for name, values, children in blocks:
        if name == 'Frame':
            local = next((v for k, v, _ in children if k == 'FrameTransformMatrix'), IDENTITY)
            if len(local) != 16:
                raise ValueError('Invalid DirectX frame matrix')
            yield from mesh_parts(children, multiply(local, matrix))
        elif name == 'Mesh':
            count = int(values[0])
            vertices = [transform(matrix, *values[i:i+3]) for i in range(1, 1 + 3 * count, 3)]
            cursor = 1 + count * 3
            polygons = int(values[cursor])
            cursor += 1
            triangles = []
            for _ in range(polygons):
                size = int(values[cursor])
                face = list(map(int, values[cursor + 1:cursor + size + 1]))
                if len(face) != size or any(i < 0 or i >= count for i in face):
                    raise ValueError('Invalid DirectX face indices')
                triangles.extend((face[0], face[i], face[i + 1]) for i in range(1, size - 1))
                cursor += size + 1
            uv = next((v[1:] for k, v, _ in children if k == 'MeshTextureCoords'), [])
            if len(uv) != count * 2:
                uv = [0] * (count * 2)
            yield vertices, uv, triangles


def packed(code, values):
    return base64.b64encode(struct.pack(f'<{len(values)}{code}', *values)).decode('ascii')


def geometry(vertices, uv, faces, texture=None):
    combined = [value for i, xyz in enumerate(vertices) for value in (*xyz, *uv[2*i:2*i+2])]
    return dict(vertices=packed('f', combined),
                indices=packed('I', [i for face in faces for i in face]), texture=texture)


class GameModels:
    def __init__(self, data_dir):
        self.resource = data_dir.parent
        self.entities = {}
        self.models = {}
        self.shaders = {}
        for filename, destination in [('friend', self.entities), ('enemy', self.entities),
                                      ('model', self.models), ('shader', self.shaders)]:
            path = data_dir / f'{filename}.dat'
            if not path.is_file():
                continue
            for kind, fields, children in records(path.read_text(encoding='latin1')):
                name = string_field(fields, 'name').casefold()
                if kind == filename and name:
                    key = (filename, name) if filename in ('friend', 'enemy') else name
                    destination[key] = (fields, children)
        self.mesh_files = self.files_by_name('models')
        self.texture_files = self.files_by_name('textures')
        self.geometry = {}
        self.textures = {}
        self.parts = {}

    def files_by_name(self, directory):
        folder = self.resource / directory
        return {p.name.casefold(): p for p in folder.iterdir()} if folder.is_dir() else {}

    @staticmethod
    def basename(path):
        return path.replace('\\', '/').rsplit('/', 1)[-1].casefold()

    def texture(self, shader, embedded):
        _, stages = self.shaders.get(shader.casefold(), ('', []))
        names = [string_field(fields, 'texture') for kind, fields, _ in stages
                 if kind == 'texture' and re.search(r'\bstage\s*=\s*0\b', fields)]
        names.append(embedded)
        for name in map(self.basename, names):
            if not name.endswith(('.bmp', '.tga')) or name not in self.texture_files:
                continue
            if name not in self.textures:
                try:
                    if name.endswith('.tga'):
                        from PIL import Image

                        with Image.open(self.texture_files[name]) as image, BytesIO() as output:
                            image.convert('RGBA').save(output, format='PNG')
                            data = output.getvalue()
                    else:
                        data = self.texture_files[name].read_bytes()
                except (OSError, ValueError):
                    continue
                self.textures[name] = base64.b64encode(data).decode('ascii')
            return name
        return None

    def load_mesh(self, filename, shader):
        key = (filename, shader)
        if key not in self.parts:
            self.parts[key] = []
            try:
                data = self.mesh_files[filename].read_bytes()
                embedded = next((t.strip('"') for t in x_tokens(data)
                                 if isinstance(t, str) and t.lower().endswith(('.bmp"', '.tga"'))), '')
                parts = list(mesh_parts(x_blocks(x_tokens(data))))
                texture = self.texture(shader, embedded)
                for vertices, uv, triangles in parts:
                    if vertices and triangles:
                        name = str(len(self.geometry))
                        self.geometry[name] = geometry(vertices, uv, triangles, texture)
                        self.parts[key].append(name)
            except (OSError, ValueError, KeyError, IndexError, OverflowError, struct.error):
                pass
        return self.parts[key]

    def place(self, spawn, position, angles):
        entity = spawn['entity'].casefold()
        faction = spawn['faction'].casefold()
        fields, _ = self.entities.get((faction, entity), ('', []))
        if not fields and faction in ('friend', 'enemy'):
            # Modded plane definitions can be in the opposite DAT table.
            # The entity type still identifies which side the plane belongs to.
            other = 'enemy' if faction == 'friend' else 'friend'
            candidate, _ = self.entities.get((other, entity), ('', []))
            if string_field(candidate, 'type').upper() == f'ENT_TYPE_{faction.upper()}_PLANE':
                fields = candidate
        model = string_field(fields, 'model', entity).casefold()
        _, meshes = self.models.get(model, ('', []))
        world = string_field(fields, 'type').upper() == 'ENT_TYPE_WORLD'
        pitch, yaw, roll = angles
        # The game applies move.dat pitch with the opposite sign to mesh-local pitch.
        placement = (*rotation((-pitch, yaw, roll))[:12], *position, 1)
        instances = []
        for kind, fields, _ in meshes:
            if kind != 'mesh' or re.search(r'\bvisible\s*=\s*0\b', fields):
                continue
            local = (*rotation(vector_field(fields, 'ang'))[:12], *vector_field(fields, 'pos'), 1)
            matrix = multiply(local, placement)
            shader = string_field(fields, 'shader')
            for lod in ('high', 'medium', 'low'):
                filename = self.basename(string_field(fields, 'mesh_lod_' + lod))
                if filename in self.mesh_files and (parts := self.load_mesh(filename, shader)):
                    instances.extend(dict(mesh=part, matrix=matrix, layer='world' if world else 'models')
                                     for part in parts)
                    break
        return instances


def terrain_mesh(data):
    """Bound preview density while preserving peaks in downsampled terrain."""
    rows, columns = data.shape
    step = max(1, math.ceil(max(rows, columns) / 160))
    rs = [*range(0, rows - 1, step), rows - 1]
    cs = [*range(0, columns - 1, step), columns - 1]
    vertices = [((c - (columns // 2 - 1)) * 50,
                 max(0, float(data[r:min(r+step, rows), c:min(c+step, columns)].max())),
                 (r - (rows // 2 - 1)) * 50) for r in rs for c in cs]
    faces = []
    width = len(cs)
    for r in range(len(rs) - 1):
        for c in range(width - 1):
            i = r * width + c
            faces.extend(((i, i + width, i + 1), (i + 1, i + width, i + width + 1)))
    return geometry(vertices, [0] * (2 * len(vertices)), faces)


class SceneAssets:
    """Reuse asset data while edits change only placements and routes."""

    def __init__(self, data_dir, heightmap, bounds, epoch):
        self.models = GameModels(data_dir)
        self.data_dir = data_dir
        self.source = heightmap
        self.bounds = bounds
        self.epoch = epoch
        self.height = None
        x0, x1, z0, z1 = bounds
        water = [(x0, -0.5, z0), (x1, -0.5, z0), (x0, -0.5, z1), (x1, -0.5, z1)]
        self.models.geometry['sea'] = geometry(water, [0] * 8, [(0, 1, 2), (1, 3, 2)])
        if heightmap is not None:
            self.models.geometry['ground'] = terrain_mesh(heightmap)
            self.height = dict(shape=heightmap.shape, values=packed('f', heightmap.ravel()))

    def delta(self, cursor):
        meshes = self.models.geometry
        textures = self.models.textures
        current = (self.epoch, len(meshes), len(textures))
        result = dict(asset_cursor=current)
        if (len(cursor) == 3 and cursor[0] == current[0]
                and 0 <= cursor[1] <= current[1] and 0 <= cursor[2] <= current[2]):
            mesh_start, texture_start = cursor[1:]
        else:
            mesh_start = texture_start = 0
            result['height'] = self.height
        result['meshes'] = dict(list(meshes.items())[mesh_start:])
        result['textures'] = dict(list(textures.items())[texture_start:])
        return result


def make_scene(title, assets, placements, routes, unresolved, points=()):
    models = assets.models
    instances = [dict(mesh='sea', matrix=IDENTITY, layer='sea')]
    if assets.height is not None:
        instances.append(dict(mesh='ground', matrix=IDENTITY, layer='ground'))
    markers = [dict(position=(p['x'], p['y'], p['z']), name=p['name'], fallback=True,
                    point=p['name'], float=p['type'] == 'float',
                    angles=tuple(p[f'angle_{axis}'] for axis in 'xyz')) for p in points]
    missing = set()
    for spawn, position, angles in placements:
        parts = models.place(spawn, position, angles)
        for part in parts:
            part['marker'] = len(markers)
        instances.extend(parts)
        if not parts:
            missing.add(spawn['entity'])
        markers.append(dict(position=position, name=f"{spawn['entity']} · {spawn['placement']}",
                            fallback=not parts, line=spawn['line'], point=spawn.get('preview_point'),
                            float=spawn.get('preview_float', False), angles=angles,
                            aircraft=spawn['faction'] if spawn['is_aircraft_path'] else None))
    return dict(title=title, bounds=assets.bounds,
                instances=instances, routes=routes, markers=markers, missing=sorted(missing),
                unresolved=unresolved)
