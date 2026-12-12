"""Build the disposable Leyte terrain experiment from the unmodified game copy."""
from argparse import ArgumentParser
from math import exp, sqrt
from pathlib import Path
import re
import struct

ROOT = Path(__file__).resolve().parent
GAME = ROOT / "game"
SOURCE = ROOT.parent / "gun-variation-test" / "game"
DATA = Path("Resource/data")
MODELS = Path("Resource/models")
SIZE = 200


def cell_center(index):
    offset = index - 99
    if offset == 0:
        return 0
    return 50 * offset + (25 if offset > 0 else -25)


def island_height(radius, height, profile=1.5):
    if radius >= 1:
        return max(-400, -45 * (radius - 1))
    return height * (1 - radius) ** profile


def elevation(x, z):
    # Twin peaks on the left, a low crescent on the right, and a rocky
    # outcrop beyond the channel between them.
    north = (z - 710) / 320
    east = (x + 390 - 100 * north) / 330
    skew = 0.25 * east / (1 + abs(east))
    ridge_radius = east ** 2 + (1 + skew) * north ** 2
    west_peak = exp(-((east + 0.43) ** 2 + (north - 0.15) ** 2) / 0.11)
    east_peak = exp(-((east - 0.40) ** 2 + (north + 0.14) ** 2) / 0.15)
    ridge = island_height(ridge_radius, 52 + 190 * west_peak + 160 * east_peak)

    north = (z - 890) / 300
    east = (x - 390) / 370
    outer = (east ** 2 + north ** 2) ** 0.5
    bay = ((east + 0.23) ** 2 + (north + 0.49) ** 2) ** 0.5
    crescent_radius = max(outer ** 2, 1 + (0.62 - bay) * 2.3)
    crescent = island_height(crescent_radius, 84, 1.25)

    north = (z - 1510) / 135
    east = (x - 55 + 45 * north) / 150
    rock_radius = east ** 2 + north ** 2 + 0.35 * east * north
    rock = island_height(rock_radius, 110, 0.9)
    return max(ridge, crescent, rock)


def geometry():
    step = 20
    xs = range(-800, 821, step)
    zs = range(320, 1701, step)
    vertices, normals, uv, faces = [], [], [], []
    for row, z in enumerate(zs):
        for column, x in enumerate(xs):
            vertices.append((x, elevation(x, z), z))
            dx = (elevation(x + 1, z) - elevation(x - 1, z)) / 2
            dz = (elevation(x, z + 1) - elevation(x, z - 1)) / 2
            length = sqrt(dx * dx + 1 + dz * dz)
            normals.append((-dx / length, 1 / length, -dz / length))
            uv.append((x / 180, z / 180))
            if row < len(zs) - 1 and column < len(xs) - 1:
                a = row * len(xs) + column
                b = a + len(xs)
                faces.extend(((a, b, b + 1), (a, b + 1, a + 1)))
    return vertices, normals, uv, faces


def text_mesh(vertices, normals, uv, faces):
    def records(items, formatter):
        return f"{len(items)};\n" + ",\n".join(map(formatter, items)) + ";\n"

    def floats(item):
        return ";".join(map(str, item)) + ";"

    def face(item):
        return "3;" + ",".join(map(str, item)) + ";"

    indices = records(faces, face)
    return ("xof 0303txt 0032\nMesh Terrain {\n"
            + records(vertices, floats) + indices
            + "MeshNormals {\n" + records(normals, floats) + indices + "}\n"
            + "MeshTextureCoords {\n" + records(uv, floats) + "}\n}\n").encode("ascii")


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


def read_data(name):
    return (SOURCE / DATA / name).read_bytes().decode("latin-1")


def write_data(name, content):
    (GAME / DATA / name).write_bytes(content.encode("latin-1"))


def clone_block(content, kind, original, replacement):
    for block in re.findall(rf"struct {kind} =\s*\{{.*?^\}};", content, re.M | re.S):
        if re.search(rf'\bname\s*= "{original}";', block):
            return block.replace(original, replacement)
    raise ValueError(f"Missing {kind} {original}")


def main():
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("--format", choices=("bin", "txt"), default="bin")
    mesh_format = parser.parse_args().format

    mesh = geometry()
    for label, serialize in (("txt", text_mesh), ("bin", binary_mesh)):
        (GAME / MODELS / f"leyte_{label}.x").write_bytes(serialize(*mesh))
    name = "E_leyte_island"
    models = read_data("model.dat")
    model = clone_block(models, "model", "E_Sarbachi", name)
    model = model.replace("p_mtiwajima.x", f"leyte_{mesh_format}.x")
    model = model.replace('"e_lndgr"', '"e_beach"')
    write_data("model.dat", models + "\r\n" + model + "\r\n")
    friends = read_data("friend.dat")
    friend = clone_block(friends, "friend", "E_Sarbachi", name)
    write_data("friend.dat", friends + "\r\n" + friend + "\r\n")
    write_data("leyte_terrain.map", "".join(
        " ".join(str(round(elevation(cell_center(c), cell_center(r)))) for c in range(SIZE))
        + "\r\n" for r in range(SIZE)
    ) + "end:\r\n")
    print(f"Active format: {mesh_format}. {len(mesh[0])} vertices, {len(mesh[3])} triangles.")
    script = read_data("area_multi_station_test.dat")
    keep = ("event_start_", "event_add_ammo:", "event_set_", "event_wait:", "event_end:")
    lines = [line for line in script.splitlines() if line.startswith(keep)]
    observers = ("south", "west", "high", "north", "east", "ne", "nw", "se")
    spawns = [
        "event_add_entity: 0.0 friend sky_day origin",
        "event_add_entity: 0.0 friend water origin",
        "event_add_entity: 0.0 friend player_ship leyte_probe_ship",
        f"event_add_entity: 0.0 friend {name} origin",
    ]
    spawns.extend(
        f"event_add_entity_gun: 0.0 friend ellipse_observer ellipse_observer_{position} Blg_155 1"
        for position in observers
    )
    lines[2:2] = spawns
    lines.insert(-2, f'event_text: 0.0 "LEYTE SMOOTH TERRAIN: {mesh_format.upper()}" 12.0')
    write_data("area_leyte_terrain_test.dat", "\r\n".join(lines) + "\r\n")
    write_data("move.dat", read_data("move.dat") + '\r\nstruct move =\r\n'
               '{\r\n\tstring name = "leyte_probe_ship";\r\n\tstring type = "point";\r\n'
               '\tvec3 pos = (0, 24, -700);\r\n\tvec3 ang = (0, 0, 0);\r\n};\r\n')
    campaign = read_data("map9.dat")
    for location in (7, 27):
        pattern = rf"(\[loc\] {location}\r?\n)(?:[^\n]*\n){{4}}"
        newline = "\r\n" if "\r\n" in campaign else "\n"
        fields = newline.join(("name: Leyte Terrain Probe",
                               r"config: data\\area_leyte_terrain_test.dat",
                               r"path: data\\pth_area_leytegulf.dat",
                               r"height: data\\leyte_terrain.map", ""))
        campaign, count = re.subn(pattern, lambda match: match[1] + fields, campaign)
        assert count == 1
    write_data("map9.dat", campaign)


if __name__ == "__main__":
    main()
