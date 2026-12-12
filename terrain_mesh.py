"""Pacific Gunner terrain helpers."""
import re
import struct


def cell_center(index):
    offset = index - 99
    if offset == 0:
        return 0
    return 50 * offset + (25 if offset > 0 else -25)


def binary_mesh(vertices, normals, uv, faces):
    def name(value):
        return struct.pack("<HI", 1, len(value)) + value

    def integer_list(values):
        return struct.pack(f"<HI{len(values)}I", 6, len(values), *values)

    def float_list(rows):
        values = [value for row in rows for value in row]
        return struct.pack(f"<HI{len(values)}f", 7, len(values), *values)

    open_brace, close_brace = struct.pack("<H", 10), struct.pack("<H", 11)
    indices = integer_list([len(faces)] + [v for face in faces for v in (3, *face)])
    return (b"xof 0303bin 0032" + name(b"Mesh") + name(b"Terrain") + open_brace
            + integer_list([len(vertices)]) + float_list(vertices) + indices
            + name(b"MeshNormals") + open_brace
            + integer_list([len(normals)]) + float_list(normals) + indices + close_brace
            + name(b"MeshTextureCoords") + open_brace
            + integer_list([len(uv)]) + float_list(uv) + close_brace + close_brace)


def clone_block(content, kind, original, replacement):
    for block in re.findall(rf"struct {kind} =\s*\{{.*?^\}};", content, re.M | re.S):
        if re.search(rf'\bname\s*= "{original}";', block):
            return block.replace(original, replacement)
    raise ValueError(f"Missing {kind} {original}")
