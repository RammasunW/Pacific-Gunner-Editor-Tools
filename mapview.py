import os
import math
import sys
import tempfile
import traceback

# The workspace copy can carry its own dependencies without changing the
# original Python installation. A normal environment also works without vendor.
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), "vendor"))

import numpy as np
import matplotlib.pyplot as plt
from matplotlib.colors import TwoSlopeNorm, LinearSegmentedColormap
import tkinter as tk
from tkinter import filedialog, messagebox, simpledialog, ttk
import re
import mplcursors
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg, NavigationToolbar2Tk
from pathlib import Path
from movement_paths import (read_ship_movements, read_level_script, parse_level_text, edit_spawn,
                            insert_spawn, ellipse_points, add_attached_gun, delete_gun_spawn, delete_level_spawn,
                            move_gun_order, GunOrderAmbiguous, GUN_TYPES, GUN_STATIONS)
from move_edit import save_move_text, VALID_NAME, BLOCK as MOVE_BLOCK, NAME as MOVE_NAME
from aircraft_paths import game_path_names, read_aircraft_paths, resolve_aircraft_path, enemy_aircraft_spawn

BASE_DIR = Path(__file__).resolve().parent
GAME_DATA_DIR = None

def on_close():
    if spawn_editor is not None and not spawn_editor.allow_discard():
        return
    if level_dirty and not messagebox.askyesno('Unsaved level edits', 'Discard unsaved level-script edits and close?'):
        return
    if move_has_changes() and not messagebox.askyesno('Unsaved point edits', 'Discard unsaved move.dat edits and close?'):
        return
    if scene_session is not None:
        scene_session.close()
    root.quit()       # stop Tkinter loop
    root.destroy()    # destroy window
    sys.exit()        # kill Python process

# -----------------------------
# GLOBAL VARS
# -----------------------------
current_map = None
current_level = "L"
cb = None
cb_drawn = False
cursor = None
level_val = 0


menu_entries = [
"00 - All",
"01 - Aleutian",
"02 - Alpha",
"03 - Bonin",
"04 - Xmas",
"05 - Coral Sea",
"06 - Corregidor",
"07 - Espiritu Santo",
"08 - Fiji",
"09 - Formosa",
"10 - Guadalcanal",
"11 - Guam",
"12 - Iwo Jima",
"13 - Johnston",
"14 - Kwajalein",
"15 - Leyte Gulf",
"16 - Marcus",
"17 - Midway",
"18 - New Guinea",
"19 - North Pacific",
"20 - Noumea",
"21 - Okinawa",
"22 - Pearl Harbor",
"23 - Philippine Sea",
"24 - Sansapor",
"25 - Sierra Whiskey",
"26 - Tahiti",
"27 - Tarawa",
"28 - Wake",
]

level_names = [
"All",
"aleutian",
"alpha",
"bonin",
"xmas",
"coralsea",
"corregidor",
"santo",
"fiji",
"formosa",
"guadalcanal",
"guam",
"iwojima",
"johnston",
"kwajalein",
"leytegulf",
"marcus",
"midway",
"newguinea",
"npacific",
"noumea",
"okinawa",
"pearl",
"philippinesea",
"sansapor",
"whiskey",
"tahiti",
"tarawa",
"wake",
]


entities = []
current_entities = []
'''
Structure:
        "level": "L69",
        "name": "L69_xxx",
        "type": "float" | "point",
        "x": 2092.02,
        "y": 0,
        "z": -2474.88,
        "angle_x": 0,
        "angle_y": 22.5,
        "angle_z": 0
'''

# For editing
selected_entity = None
mode = "select"   # "select", "add", "delete"
coord_label = None
dragging = False
dragged_entity = None

targets = {}
paths = []
path_ids = []
path_records = {}
path_transitions = {}
path_names = {}
path_mapping_conflict = False
show_paths = True
selected_path_index = -1
ship_movements = []
show_ship_routes = True
loaded_level = None
loaded_level_path = None
move_filename = None
move_original_text = ''
move_managed_lines = set()
level_filter = ''
level_text = ''
level_has_bom = False
level_saved_bytes = None
level_dirty = False
preview_level = None
pick_route_center = False
pick_spawn_target = None
cancel_spawn_map_pick = None
spawn_editor = None
scene_session = None
scene_revision = 0
scene_key = None
scene_snapshot = None
scene_assets = None
placement_preview = None
HIDDEN_PLACEMENTS = {'origin', 'player_ship'}
PLACEMENT_FIELDS = ('x', 'y', 'z', 'angle_x', 'angle_y', 'angle_z')

def load_paths_file(filename):
    global targets, paths, path_ids, path_records, path_transitions
    loaded_targets, loaded_routes, loaded_transitions = read_aircraft_paths(filename, include_transitions=True)
    targets = loaded_targets
    path_records = loaded_routes
    path_transitions = loaded_transitions
    path_ids = sorted(path_records)
    paths = [path_records[index] for index in path_ids]
    if 'path_spin' in globals() and path_ids:
        path_spin.config(to=max(path_ids))
    if spawn_editor is not None:
        spawn_editor.refresh_path_choices()


# -----------------------------
# LOAD MAP
# -----------------------------
def load_map_file():
    global current_map

    filename = filedialog.askopenfilename(
        title="Select heightmap",
        initialdir=str(GAME_DATA_DIR),
        filetypes=[("Map files", "*.map")]
    )

    if not filename:
        return

    try:
        loaded = np.loadtxt(filename, comments="end:")
        if loaded.ndim != 2 or min(loaded.shape) < 2:
            raise ValueError("The heightmap must contain at least two rows and columns.")
    except (OSError, ValueError) as error:
        messagebox.showerror("Cannot load heightmap", str(error))
        return
    current_map = loaded
    update_plot()

# -----------------------------
# LOAD ENTITIES
# -----------------------------
def load_entities(filename=None):
    global entities, move_filename, move_original_text, move_managed_lines
    # -----------------------------
    # READ ENTITY DATA
    # -----------------------------
    filename = Path(filename) if filename else GAME_DATA_DIR / 'move.dat'
    original = filename.read_bytes().decode('latin-1')
    data_lines = original.splitlines(keepends=True)
    loaded = []
        
    num = r'[-+]?\d*\.?\d+(?:[eE][-+]?\d+)?'
    pos_regex = rf'vec3 pos = \(\s*({num})\s*,\s*({num})\s*,\s*({num})\s*\)'
    ang_regex = rf'vec3 ang = \(\s*({num})\s*,\s*({num})\s*,\s*({num})\s*\)'
    name_regex = r'string name = "(\w+)"'
    type_regex = r'string type = "(\w+)"'
    level_regex = r'(L\d{2})'

    for i in range(len(data_lines)-4):
        name_match = re.search(name_regex, data_lines[i])
        level_match = re.search(level_regex, data_lines[i])
        type_match = re.search(type_regex, data_lines[i+1])
        pos_match = re.search(pos_regex, data_lines[i+2])
        ang_match = re.search(ang_regex, data_lines[i+3])
        
        if type_match:
            if type_match.group(1) not in ("point", "float"):
                continue

        if pos_match and name_match and ang_match and type_match:
            
            name = name_match.group(1)
            if "_j_" in name: # Enemy
                if "_P_" in name: # Enemy buildings
                    color = 'yellow'
                else: #Enemy ships
                    color = 'orange'
            # Friendly
            elif "_E_" in name or "_e_" in name: # Terrain
                color = 'green'
            elif "_P_" in name: # Terrain
                if "isle" in name or "bush" in name or "palm" in name or "brbwr" in name:
                    color = 'green'
                else: # Friendly buildings
                    color = 'lightblue'
            else: # Friendly ships
                color = 'navy'
            
            point = {
            "level": level_match.group(1) if level_match else "L00",
            "name": name,
            "type": type_match.group(1),
            "x": float(pos_match.group(1)),
            "y": float(pos_match.group(2)),
            "z": float(pos_match.group(3)),
            "angle_x": float(ang_match.group(1)),
            "angle_y": float(ang_match.group(2)),
            "angle_z": float(ang_match.group(3)),
            "color": color,
            "_source_line": i + 1,
            }
            point['_original'] = tuple(point[k] for k in ('name', 'x', 'y', 'z', 'angle_x', 'angle_y', 'angle_z'))
            loaded.append(point)
    if not loaded:
        raise ValueError('No point or float entries found in move.dat')
    entities = loaded
    move_filename = filename
    move_original_text = original
    move_managed_lines = {point['_source_line'] for point in loaded}
    print('Entities loaded:', len(entities), 'from', filename)


def load_move_file():
    global current_entities, selected_entity
    filename = filedialog.askopenfilename(title='Select the matching move.dat',
                                          initialdir=str(GAME_DATA_DIR),
                                          filetypes=[('DAT files', '*.dat'), ('All files', '*.*')])
    if not filename:
        return
    if move_has_changes() and not messagebox.askyesno('Unsaved point edits', 'Discard unsaved move.dat edits and load another file?'):
        return
    try:
        load_entities(filename)
    except (OSError, UnicodeError, ValueError) as exc:
        messagebox.showerror('Could not load move.dat', str(exc))
        return
    selected_entity = None
    current_entities = [e for e in entities if current_level in e['name']]
    refresh_level_status()
    update_plot()

def placement_values(values):
    result = {key: float(values[key]) for key in PLACEMENT_FIELDS}
    if not all(math.isfinite(value) and abs(value) <= 1e7 for value in result.values()):
        raise ValueError('Enter finite XYZ positions and rotations within ±10,000,000.')
    return result


def placement_references(name):
    level = preview_level if preview_level is not None else loaded_level
    return sum(s['placement'] == name and not s['is_aircraft_path']
               for s in level['spawns']) if level is not None else 0


def edit_selected():

    if selected_entity is None:
        print("No entity selected")
        return

    win = tk.Toplevel(root)
    win.title("Edit Placement")
    win.transient(root)
    win.grab_set()
    point = selected_entity
    name = tk.StringVar(value=point['name'])
    values = {key: tk.StringVar(value=str(point[key])) for key in PLACEMENT_FIELDS}
    for row, (label, variable) in enumerate(zip(
            ('Name', 'Position X', 'Position Y', 'Position Z',
             'Rotation X (°)', 'Rotation Y (°)', 'Rotation Z (°)'), (name, *values.values()))):
        tk.Label(win, text=label).grid(row=row, column=0, sticky='w')
        tk.Entry(win, textvariable=variable).grid(row=row, column=1, sticky='ew')

    def read_values():
        return placement_values({key: var.get() for key, var in values.items()})

    def preview(*_):
        global placement_preview
        try:
            placement_preview = (point['name'], read_values())
        except ValueError:
            pass

    def close(*_):
        global placement_preview
        placement_preview = None
        win.destroy()

    def save():
        try:
            changes = read_values()
            new_name = name.get().strip()
            if not VALID_NAME.fullmatch(new_name):
                raise ValueError('Enter a valid placement name.')
        except ValueError as error:
            messagebox.showerror('Invalid placement', str(error), parent=win)
            return
        refs = placement_references(point['name'])
        if refs > 1 and not messagebox.askyesno('Shared placement',
                f"{refs} spawns use {point['name']}. Change this shared point?", parent=win):
            return
        point.update(changes, name=new_name)
        close()
        refresh_level_status()
        update_plot()

    for variable in values.values():
        variable.trace_add('write', preview)
    win.protocol('WM_DELETE_WINDOW', close)
    win.bind('<Escape>', close)
    tk.Button(win, text='Apply placement', command=save).grid(row=7, column=0)
    tk.Button(win, text='Cancel', command=close).grid(row=7, column=1)


def get_entities_for_level(level):
    global entities
    return [e for e in entities if e["level"] == level]


def resolve_level_spawns(level=None, *, include_origin=False):
    """Resolve point/float spawns; aircraft path references are not points."""
    if loaded_level is None:
        return [], []
    by_name = {}
    for point in entities:
        by_name.setdefault(point['name'], []).append(point)
    resolved, unresolved = [], []
    spawns = (level if level is not None else loaded_level)['spawns']
    for spawn in spawns:
        placement = spawn['placement']
        is_hidden = placement.lower() in HIDDEN_PLACEMENTS
        if include_origin and placement.lower() == 'origin':
            is_hidden = spawn['entity'].lower() in {
                'sky_day', 'sky_dusk', 'sky_morn', 'sky_night', 'water', 'waterh', 'player_ship',
            }
        if spawn['is_aircraft_path'] or (not spawn['options'].get('attach_to') and is_hidden):
            continue
        attachment = spawn['options'].get('attach_to')
        if attachment:
            parent = next((s for s in spawns if s['line'] < spawn['line'] and s['options'].get('id') == attachment), None)
            if parent is None:
                unresolved.append((spawn['line'], 'attachment ' + attachment, 0))
                continue
            if parent['is_aircraft_path']:
                # A valid aircraft attachment gets its position from the parent.
                if spawn.get('parent_line') != parent['line']:
                    unresolved.append((spawn['line'], 'attachment ' + attachment, 0))
                continue
            placement = parent['placement']
        matches = by_name.get(placement, [])
        if len(matches) != 1:
            unresolved.append((spawn['line'], placement, len(matches)))
            continue
        point = dict(matches[0])
        point['spawn'] = spawn
        point['color'] = 'orange' if spawn['faction'] == 'enemy' else 'lightblue'
        resolved.append(point)
    return resolved, unresolved


def refresh_level_status():
    if loaded_level is None:
        ship_status.config(text='No level script loaded')
    else:
        resolved, missing = resolve_level_spawns()
        aircraft = sum(s['is_aircraft_path'] for s in loaded_level['spawns'])
        ship_status.config(text=f"{loaded_level_path.name}{' *' if level_dirty else ''}\n"
                                f"{len(resolved)} points, {aircraft} aircraft\n"
                                f"{len(ship_movements)} movements, {len(loaded_level['conditions'])} waits\n"
                                f"{len(missing)} missing/ambiguous points")
    move_status.config(text=f'move.dat: {move_filename.name}{" *" if move_has_changes() else ""}')


def move_has_changes():
    try:
        return save_move_text(move_original_text, entities, move_managed_lines) != move_original_text
    except ValueError:
        return True

# -----------------------------
# UPDATE PLOT (KEY FUNCTION)
# -----------------------------
def update_plot(clear=True, filter_by=None, *, draw=True):
    global cb_drawn
    global cb
    global cursor
    global entities
    global current_level, current_entities
    global selected_entity
    global targets, paths, show_paths
    
    ax.clear()

    if current_map is None:
        return
    
    if filter_by is not None:
        current_entities = [e for e in entities if filter_by in e["name"]]
    
    plot_level = preview_level if preview_level is not None else loaded_level
    plot_movements = plot_level['movements'] if plot_level is not None else ship_movements
    displayed = (resolve_level_spawns(plot_level)[0] if loaded_level is not None and level_only_var.get()
                 else current_entities)
    displayed = [point for point in displayed if point['name'].lower() not in HIDDEN_PLACEMENTS]
    if loaded_level is not None and level_only_var.get() and level_filter:
        displayed = [point for point in displayed
                     if level_filter in point['name'] or level_filter in point['spawn']['entity']
                     or any(level_filter in value for value in point['spawn']['options'].values())]
    x_coords = [e["x"] for e in displayed]
    y_coords = [e["y"] for e in displayed]
    z_coords = [e["z"] for e in displayed]
    names    = [e["name"] for e in displayed]
    types    = [e["type"] for e in displayed]
    angles   = [e["angle_y"] for e in displayed]
    colors   = [e["color"] for e in displayed]


    # ---- contour ----
    low, high = float(current_map.min()), float(current_map.max())
    if low == high:
        norm = None
        cmap = "Blues"
    elif not low < 0 < high:
        norm = None
        cmap = "Blues" if high <= 0 else "Greens"
    else:
        norm = TwoSlopeNorm(
            vmin=current_map.min(),
            vcenter=0,
            vmax=current_map.max()
        )
        
        cmap = LinearSegmentedColormap.from_list(
        "blue_green",
        [
            (0.0, "darkblue"),
            (0.49, "blue"),
            (0.5, "lightgreen"),
            (1.0, "darkgreen")
        ]
    )

    # ---- Levels (no duplicate 0) ----
    if low == high:
        levels = np.array([low - 0.5, high + 0.5])
    elif low < 0 < high:
        levels = np.unique(np.concatenate([
            np.linspace(low, 0, 10, endpoint=False), np.linspace(0, high, 10)
        ]))
    else:
        levels = np.linspace(low, high, 20)
    
    # Draw discrete samples instead of interpolated contours.  The displayed
    # raster is a close approximation at the special double-width origin cell;
    # placement heights below use the engine's exact truncation and clamping.
    extent = terrain_extent(current_map)
    contour = ax.imshow(current_map, origin='lower', interpolation='nearest',
                        extent=extent, cmap=cmap, norm=norm,
                        vmin=(low - 0.5 if low == high else None),
                        vmax=(high + 0.5 if low == high else None))

    # ---- Entities ----
    scatter = ax.scatter(x_coords, z_coords, c=colors, s=80, edgecolors='black', linewidths=2)
    if plot_level is not None:
        numbered_points = displayed if level_only_var.get() else resolve_level_spawns(plot_level)[0]
        labels_by_position = {}
        for point in numbered_points:
            spawn = point['spawn']
            if spawn.get('gun_order'):
                order = spawn['gun_order']
                labels_by_position.setdefault((point['x'], point['z']), []).append('10 (0)' if order == 10 else str(order))
        for position, numbers in labels_by_position.items():
            ax.annotate('Gun ' + ', '.join(numbers), position, xytext=(7, -10),
                        textcoords='offset points', fontsize=8, color='darkblue', zorder=10,
                        bbox=dict(facecolor='white', alpha=0.8, edgecolor='none', pad=1))
    if loaded_level is not None and level_only_var.get():
        movement_lines = {route['line'] for route in plot_movements}
        for point in displayed:
            spawn = point['spawn']
            if spawn['line'] in movement_lines:
                continue
            metadata = spawn['options']
            label = metadata.get('id', '')
            if metadata.get('requires_alive'):
                label += ('\n' if label else '') + 'requires ' + metadata['requires_alive']
            if label:
                ax.annotate(label, (point['x'], point['z']), xytext=(6, 6),
                            textcoords='offset points', fontsize=8, color='darkmagenta', zorder=8)
    
    # Paths
# ---- PATHS ----
    selected_aircraft_id = None
    if spawn_editor is not None and spawn_editor.line is not None and plot_level is not None:
        selected_aircraft = next((s for s in plot_level['spawns'] if s['line'] == spawn_editor.line and s['is_aircraft_path']), None)
        if selected_aircraft is not None:
            matches = [i for i, name in path_names.items() if name.casefold() == selected_aircraft['placement'].casefold()]
            if len(matches) == 1 and matches[0] in path_records:
                selected_aircraft_id = matches[0]
    if (show_paths or selected_aircraft_id is not None) and paths:
        for idx, path in enumerate(paths):
            path_id = path_ids[idx]
            highlighted = path_id == selected_aircraft_id
            if not highlighted and (not show_paths or (selected_path_index != -1 and path_id != selected_path_index)):
                continue

            xs, zs, dxs, dzs = [], [], [], []

            for i in range(len(path) - 1):
                t1 = path[i]
                t2 = path[i + 1]

                if t1 in targets and t2 in targets:
                    x1, _, z1 = targets[t1]
                    x2, _, z2 = targets[t2]

                    xs.append(x1)
                    zs.append(z1)
                    dxs.append(x2 - x1)
                    dzs.append(z2 - z1)

            if xs:
                ax.quiver(
                    xs, zs,
                    dxs, dzs,
                    angles='xy',
                    scale_units='xy',
                    scale=1,
                    color='red',
                    alpha=1.0 if highlighted else 0.65,
                    width=0.005 if highlighted else 0.002,
                    zorder=9 if highlighted else 3
                )

            if highlighted and path and path[0] in targets:
                first = targets[path[0]]
                # The patched game routes friendly planes through the same
                # formation reference-position initialization as enemy planes.
                if selected_aircraft['faction'].lower() in ('enemy', 'friend'):
                    (sx, sy, sz), uncorrected_y, ground = enemy_aircraft_spawn(
                        first, lambda x, z: get_height(x, z, current_map), include_details=True)
                    ax.scatter([sx], [sz], marker='*', s=200, c='cyan', edgecolors='black', zorder=11)
                    ax.annotate(f'Estimated spawn (Y {sy:.0f})', (sx, sz), xytext=(6, 8),
                                textcoords='offset points', color='cyan', fontsize=8, zorder=12)
                    ax.plot([sx, first[0]], [sz, first[2]], color='red', linestyle=':', linewidth=2, zorder=8)
                    if uncorrected_y < ground:
                        ax.text(0.02, 0.98,
                                f'Warning: unadjusted spawn Y {uncorrected_y:.0f} is below terrain Y {ground:.0f}.\n'
                                f'The game raises the estimated spawn to Y {sy:.0f}.',
                                transform=ax.transAxes, ha='left', va='top', color='darkred',
                                fontsize=9, zorder=13,
                                bbox=dict(facecolor='white', edgecolor='red', alpha=0.9))
                ax.scatter([first[0]], [first[2]], marker='o', s=48, facecolors='none',
                           edgecolors='red', zorder=10)
                # -1 selects randomly between two path IDs; -2 selects one.
                # Draw the immediate alternatives only to avoid implying a
                # deterministic trajectory or endlessly expanding cycles.
                if path[-1] in targets:
                    last = targets[path[-1]]
                    for next_id in path_transitions.get(path_id, []):
                        branch = path_records.get(next_id, [])
                        branch_points = [targets[n] for n in branch if n in targets]
                        if not branch or len(branch_points) != len(branch):
                            continue
                        bx = [last[0]] + [p[0] for p in branch_points]
                        bz = [last[2]] + [p[2] for p in branch_points]
                        ax.plot(bx, bz, '--', color='red', alpha=0.65, linewidth=1.2, zorder=7)
                        label = f'{path_names.get(next_id, "Path")} (ID {next_id})'
                        ax.annotate(label, (branch_points[0][0], branch_points[0][2]),
                                    xytext=(4, -10), textcoords='offset points', fontsize=7,
                                    color='darkred', zorder=10)

    # These overlays show level definitions, not estimated or recorded paths.
    if show_ship_routes or preview_level is not None:
        selected_route_line = spawn_editor.line if spawn_editor is not None else None
        if selected_route_line is not None and plot_level is not None:
            selected_spawn = next((s for s in plot_level['spawns'] if s['line'] == selected_route_line), None)
            if selected_spawn:
                selected_route_line = selected_spawn.get('parent_line', selected_route_line)
        visible_lines = {point['spawn']['line'] for point in displayed} if (
            loaded_level is not None and level_only_var.get() and level_filter) else None
        visible_routes = [route for route in plot_movements
                          if (visible_lines is None or route['line'] in visible_lines)
                          and (show_ship_routes or route['line'] == selected_route_line)]
        for route in visible_routes:
            selected_route = route['line'] == selected_route_line
            route_color = 'cyan' if selected_route else 'magenta'
            width = 3.5 if selected_route else 2
            if route['kind'] == 'ellipse':
                points = ellipse_points(route)
                xs, zs = zip(*points)
                label = f"Defined: {route['entity']} @ {route['placement']}"
                if route.get('id'):
                    label += f" (id={route['id']})"
                if route.get('requires_alive'):
                    label += f" requires {route['requires_alive']}"
                ax.plot(xs, zs, '--', linewidth=width, color=route_color, label=label, zorder=7 if selected_route else 5)
                index = 45
                ax.annotate('', xy=points[index + 3], xytext=points[index],
                            arrowprops=dict(arrowstyle='->', color=route_color, lw=width), zorder=8 if selected_route else 6)
            else:
                position = next((e for e in entities if e['name'] == route['placement']), None)
                if position is None:
                    continue
                label = (f"{route['entity']} ({route['faction']})\n"
                         f"{route['placement']}: turn {route['turn_rate']:+g}")
                if route.get('id'):
                    label += f"\nid={route['id']}"
                if route.get('requires_alive'):
                    label += f"\nrequires={route['requires_alive']}"
                ax.scatter([position['x']], [position['z']], s=220, facecolors='none',
                           edgecolors=route_color, linewidths=width, zorder=7)
                right_side = position['x'] > 1000
                vertical_offset = -18 if route['turn_rate'] < 0 else 12
                ax.annotate(label, (position['x'], position['z']),
                            xytext=(-8 if right_side else 8, vertical_offset),
                            ha='right' if right_side else 'left',
                            textcoords='offset points', fontsize=8, color='darkmagenta',
                            bbox=dict(facecolor='white', alpha=0.8, edgecolor='none'), zorder=8)
        if any(route['kind'] == 'ellipse' for route in visible_routes):
            ax.legend(loc='upper right', fontsize='small')
    
    if selected_entity is not None:
        ax.scatter(
            selected_entity["x"],
            selected_entity["z"],
            s=200,
            facecolors='none',
            edgecolors='red',
            linewidths=3
        )
    if spawn_editor is not None and spawn_editor.line is not None and loaded_level is not None:
        selected = next((p for p in resolve_level_spawns(plot_level)[0]
                         if p['spawn']['line'] == spawn_editor.line), None)
        if selected is not None:
            ax.scatter([selected['x']], [selected['z']], s=300, facecolors='none',
                       edgecolors='cyan', linewidths=2.5, zorder=9)
    
    # ---- Entity Angles ----
    dx = [np.sin(np.radians(a)) for a in angles]
    dz = [np.cos(np.radians(a)) for a in angles]

    ax.quiver(
        x_coords,
        z_coords,
        dx,
        dz,
        color='red',
        scale=30,        # adjust arrow size
        width=0.003
    )

    # ---- Labels ----
    ax.set_xlabel('X')
    ax.set_ylabel('Z')
    ax.set_aspect('equal', adjustable='box')
    ax.set_title(f'Entities + Heightmap ({current_level} {level_names[level_val]}) — {current_map.shape[1]} × {current_map.shape[0]} samples')

    # ---- Colorbar ----
    cax.clear()
    cb = plt.colorbar(contour, cax=cax)
        
    # ---- Hover tool ----
    if cursor is not None:
        cursor.remove()
    
    cursor = mplcursors.cursor(scatter, hover=True)

    @cursor.connect("add")
    def on_add(sel):
        i = sel.index
        text = f'{names[i]}\nType: {types[i]}\n({x_coords[i]},{y_coords[i]},{z_coords[i]})'
        spawn = displayed[i].get('spawn')
        if spawn:
            text += f"\nLine {spawn['line']}: {spawn['faction']} {spawn['entity']}"
            if spawn.get('gun'):
                text += f"\nGun: {spawn['gun']} ({spawn['gun_flag']})"
                order = spawn['gun_order']
                page, button = (order-1)//10+1, order % 10
                text += f"\nEstimated position: {order} (page {page}, key {button}; script order)"
            for key in ('id', 'requires_alive', 'move', 'turn_rate'):
                if key in spawn['options']:
                    text += f"\n{key}={spawn['options'][key]}"
        sel.annotation.set_text(text)


    if draw:
        canvas.draw()

# -----------------------------
# LEVEL CHANGE
# -----------------------------
def change_level(val):
    global level_val, level_name, current_map, current_level, selected_entity
    val = val[:2]
    level_val = int(val)
    current_level = "L" if val == "00" else f"L{int(val):02d}"
    
    if current_level != "L":
        # experimental: change everything in one button
        level_name = level_names[level_val]
        current_map = np.loadtxt(GAME_DATA_DIR / ("area_" + level_name + ".map"), comments="end:")
        
        load_paths_file(GAME_DATA_DIR / ("pth_area_" + level_name + ".dat"))
    
    selected_entity = None
    update_plot(filter_by=current_level)


# -----Get terrain height-----
def terrain_extent(data):
    """Nominal world bounds from the number of 50-unit samples on each axis."""
    rows, columns = data.shape
    def axis_bounds(size):
        center = size // 2 - 1
        return (-(center + 1) * 50, (size - center) * 50)
    return (*axis_bounds(columns), *axis_bounds(rows))


def world_to_grid(x, z, data):
    """Return the game's clamped column and row, including its wide origin cell."""
    rows, columns = data.shape
    column = max(0, min(columns - 1, math.trunc(x / 50) + columns // 2 - 1))
    row = max(0, min(rows - 1, math.trunc(z / 50) + rows // 2 - 1))
    return column, row


def get_height(x, z, data):
    column, row = world_to_grid(x, z, data)
    return data[row, column]

def get_entity_y(x, z, data):
    h = get_height(x, z, data)

    if h < 0:
        return 0   # sea
    else:
        return h   # land


def open_3d_preview():
    from scene_session import SceneSession
    global scene_session
    if loaded_level is None and current_map is None and not current_entities:
        messagebox.showinfo('3D preview', 'Load a level or terrain first.', parent=root)
        return
    try:
        if scene_session is None:
            scene_session = SceneSession(root, dispatch_3d)
        scene_session.open()
    except (OSError, ValueError) as error:
        messagebox.showerror('Could not open 3D preview', str(error), parent=root)


def level_data_directory():
    if loaded_level_path is not None and (loaded_level_path.parent / 'model.dat').is_file():
        return loaded_level_path.parent
    return GAME_DATA_DIR


def entity_suggestions():
    from scene3d import entity_catalog
    return entity_catalog(level_data_directory())


def entity_name_field(parent, variable, faction):
    """Show prefix matches below an editable entity name."""
    frame = ttk.Frame(parent)
    entry = ttk.Entry(frame, textvariable=variable)
    entry.pack(fill='x')
    matches = tk.Listbox(frame, height=5, exportselection=False)

    def suggest(*_):
        prefix = variable.get().casefold()
        options = [name for name in entity_suggestions().get(faction().casefold(), ())
                   if prefix and name.casefold().startswith(prefix)]
        matches.delete(0, 'end')
        if entry.focus_get() is entry and options and options != [variable.get()]:
            matches.insert('end', *options)
            matches.configure(height=min(5, len(options)))
            matches.pack(fill='x')
        else:
            matches.pack_forget()

    def choose(event):
        if event.type == tk.EventType.ButtonRelease:
            index = matches.nearest(event.y)
        else:
            index = matches.curselection()[0] if matches.curselection() else 0
        if matches.size():
            variable.set(matches.get(index))
        entry.focus_set()
        entry.icursor('end')
        return 'break'

    def focus_list(_event):
        if matches.size() and matches.winfo_ismapped():
            matches.selection_set(0)
            matches.focus_set()
            return 'break'

    def hide_unfocused():
        if frame.winfo_exists() and entry.focus_get() not in (entry, matches):
            matches.pack_forget()

    trace = variable.trace_add('write', suggest)
    frame.bind('<Destroy>', lambda event: variable.trace_remove('write', trace) if event.widget is frame else None)
    entry.bind('<FocusIn>', suggest)
    entry.bind('<FocusOut>', lambda _event: frame.after_idle(hide_unfocused))
    entry.bind('<Down>', focus_list)
    matches.bind('<FocusOut>', lambda _event: frame.after_idle(hide_unfocused))
    matches.bind('<ButtonRelease-1>', choose)
    matches.bind('<Return>', choose)
    return frame


def build_3d_scene():
    from scene3d import SceneAssets, make_scene
    global scene_assets

    level = preview_level if preview_level is not None else loaded_level
    point_placements, missing = resolve_level_spawns(level, include_origin=True)
    loose_points = current_entities if level is None else ()
    if placement_preview is not None:
        name, values = placement_preview
        point_placements = [dict(p, **values) if p['name'] == name else p for p in point_placements]
        loose_points = [dict(p, **values) if p['name'] == name else p for p in loose_points]
    placements = [
        (dict(p['spawn'], preview_point=p['name'] if p['name'].lower() not in HIDDEN_PLACEMENTS else None,
              preview_float=p['type'] == 'float'),
         (p['x'], p['y'], p['z']), (p['angle_x'], p['angle_y'], p['angle_z']))
        for p in point_placements if not p['spawn']['options'].get('attach_to')
    ]
    movements = level['movements'] if level is not None else ship_movements
    routes = [dict(aircraft=False, points=[(x, 2, z) for x, z in ellipse_points(route)])
              for route in movements if route['kind'] == 'ellipse']
    unresolved = len(missing)
    used_paths = set()
    aircraft_paths = {}
    if level is not None:
        for spawn in level['spawns']:
            if not spawn['is_aircraft_path']:
                continue
            matching = [i for i, name in path_names.items()
                        if name.casefold() == spawn['placement'].casefold() and i in path_records]
            if len(matching) != 1 or not path_records[matching[0]]:
                unresolved += 1
                continue
            path_id = matching[0]
            aircraft_paths[spawn['line']] = path_id
            first = targets.get(path_records[path_id][0])
            if first is None:
                unresolved += 1
                continue
            position = enemy_aircraft_spawn(
                first, lambda x, z: get_height(x, z, current_map) if current_map is not None else 0)
            heading = math.degrees(math.atan2(first[0] - position[0], first[2] - position[2]))
            placements.append((spawn, position, (0, heading, 0)))
            if path_id not in used_paths:
                routes.append(dict(aircraft=True, path=path_id, points=[position, first]))
            used_paths.add(path_id)
    else:
        used_paths.update(path_records)
    for path_id in sorted(used_paths):
        points = []
        for name in path_records[path_id]:
            point = targets.get(name)
            if point is None:
                if points:
                    routes.append(dict(aircraft=True, path=path_id, points=points))
                points = []
            else:
                points.append(point)
        if points:
            routes.append(dict(aircraft=True, path=path_id, points=points))

    bounds = terrain_extent(current_map) if current_map is not None else (-5000, 5000, -5000, 5000)
    title = loaded_level_path.name if loaded_level_path is not None else current_level
    data_dir = level_data_directory()
    if scene_assets is None or scene_assets.source is not current_map or scene_assets.data_dir != data_dir:
        scene_assets = SceneAssets(data_dir, current_map, bounds, scene_revision)
    scene = make_scene(title, scene_assets, placements, routes, unresolved, loose_points)
    if level is not None:
        markers = {marker['line']: marker for marker in scene['markers']}
        for spawn in level['spawns']:
            gun = spawn.get('gun_order')
            marker = markers.get(spawn.get('parent_line', spawn['line']))
            if gun is not None and marker is not None:
                marker.setdefault('guns', []).append(gun)
    scene['aircraft_paths'] = aircraft_paths
    scene['revision'] = scene_revision
    scene['level'] = str(loaded_level_path or '')
    return scene


def state_3d():
    global scene_revision, scene_key, scene_snapshot
    points = entities if loaded_level is not None else current_entities
    key = (loaded_level_path, move_filename, current_level, level_text, id(current_map), placement_preview,
           spawn_editor.draft_text if preview_level is not None else None,
           tuple(targets.items()), tuple((i, tuple(route)) for i, route in path_records.items()),
           tuple((p['name'], p['type'], p['x'], p['y'], p['z'], p['angle_x'], p['angle_y'],
                  p['angle_z']) for p in points))
    if key != scene_key:
        scene_revision += 1
        scene_key = key
        scene_snapshot = None
    spawns = loaded_level['spawns'] if loaded_level is not None else []
    return dict(revision=scene_revision, line=spawn_editor.line,
                point=selected_entity['name'] if selected_entity is not None else None,
                pick='placement' if pick_spawn_target is not None else 'center' if pick_route_center else '',
                spawns=[dict(line=s['line'], label=f"{s['line']} · {s['entity']} @ {s['placement']}", faction=s['faction'],
                             aircraft=s['is_aircraft_path'], gun=s['command'] == 'event_add_entity_gun:')
                        for s in spawns],
                events=loaded_level['events'] if loaded_level is not None else [],
                entity_names=entity_suggestions(),
                fields={key: value.get() for key, value in spawn_editor.vars.items()},
                status=spawn_editor.status.cget('text'))


def scene_3d_update(cursor=()):
    global scene_snapshot
    if scene_snapshot is None:
        scene_snapshot = build_3d_scene()
    return dict(scene_snapshot, **scene_assets.delta(cursor))


def dispatch_3d(command, data):
    global selected_entity, pick_route_center
    state = state_3d()
    if command == 'state':
        return state
    if command == 'scene':
        return scene_3d_update(data.get('assets', ()))
    if data.get('revision') != scene_revision:
        raise ValueError('The level changed in the desktop editor. Wait for the 3D view to refresh.')

    action = data.get('action')
    editor = spawn_editor
    if action == 'select':
        line = data.get('line')
        if line is not None and loaded_level is not None and editor.line != line:
            index = next((i for i, s in enumerate(loaded_level['spawns']) if s['line'] == line), None)
            if index is None:
                raise ValueError('This spawn is no longer in the level.')
            editor.listing.selection_clear(0, 'end')
            editor.listing.selection_set(index)
            editor.listing.see(index)
            editor.choose()
            if editor.line != line:
                return state_3d()
        name = data.get('point')
        selected_entity = next((p for p in entities if p['name'] == name), None)
        editor.redraw()
    elif action == 'place':
        if placement_preview is not None:
            raise ValueError('Finish editing the placement on the desktop first.')
        name = data.get('point')
        matches = [p for p in entities if p['name'] == name and p['name'].lower() not in HIDDEN_PLACEMENTS]
        if len(matches) != 1:
            raise ValueError('Select a unique move.dat placement.')
        point = matches[0]
        changes = placement_values(data)
        references = placement_references(name)
        if references > 1 and data.get('shared') is not True:
            return dict(confirm=f'{references} spawns use {name}. Change all of them?')
        point.update(changes)
        selected_entity = point
        refresh_level_status()
        editor.redraw()
    elif action in ('surface', 'center'):
        x, z = float(data['x']), float(data['z'])
        if current_map is None or not all(math.isfinite(n) for n in (x, z)):
            raise ValueError('Load a heightmap and pick a location on it.')
        x0, x1, z0, z1 = terrain_extent(current_map)
        if not (x0 <= x <= x1 and z0 <= z <= z1):
            raise ValueError('Choose a point inside the loaded heightmap.')
        if action == 'center' and editor.line is not None and data.get('line') == editor.line:
            pick_route_center = False
            editor.set_center(x, z)
        elif action == 'surface' and pick_spawn_target is not None:
            pick_pending_placement(x, z)
        elif action == 'surface' and pick_route_center:
            pick_route_center = False
            editor.set_center(x, z)
        else:
            raise ValueError('No matching placement or route pick is active.')
    elif action == 'cancel_pick':
        if cancel_spawn_map_pick is not None:
            cancel_spawn_map_pick()
        pick_route_center = False
    elif action == 'fields':
        if editor.line is None or data.get('line') != editor.line:
            raise ValueError('The selected spawn changed.')
        fields = data.get('fields')
        previous = data.get('previous')
        if not isinstance(fields, dict) or not all(key in editor.vars and isinstance(value, str)
                                                  for key, value in fields.items()):
            raise ValueError('Invalid spawn fields.')
        if not isinstance(previous, dict) or any(editor.vars[key].get() != previous.get(key) for key in fields):
            raise ValueError('The desktop spawn fields changed. Discard your local changes before retrying.')
        editor.loading = True
        try:
            for key, value in fields.items():
                editor.vars[key].set(value)
        finally:
            editor.loading = False
        if editor.pending is not None:
            root.after_cancel(editor.pending)
            editor.pending = None
        if data.get('apply'):
            root.lift()
            editor.apply()
        else:
            editor.preview()
    elif action == 'discard_fields':
        if editor.line is not None and data.get('line') == editor.line:
            editor.populate(editor.line)
    elif action == 'insert':
        if loaded_level is None or editor.has_draft():
            raise ValueError('Load a level and apply or discard its current spawn preview first.')
        anchor = next((event for event in loaded_level['events'] if event['line'] == data.get('anchor')), None)
        if anchor is None:
            raise ValueError('Select an existing event as the insertion point.')
        keys = ('where', 'command', 'delay', 'faction', 'entity', 'placement', 'extra1', 'extra2')
        values = data.get('fields', {})
        if not isinstance(values, dict) or not all(isinstance(values.get(key), str) for key in keys):
            raise ValueError('Complete the insertion fields.')
        fields = {key: values[key].strip() for key in keys}
        new_point = None
        location = data.get('location')
        if location is not None and fields['command'] != 'event_add_entity3:':
            x, z = map(float, location)
            new_point = new_spawn_point(fields['placement'], x, z)
        result, new_line = insert_spawn(level_text, anchor['line'], **fields)
        warnings = list(insertion_warnings(anchor, fields, new_point))
        if warnings and data.get('shared') is not True:
            return dict(confirm='\n\n'.join(message for _title, message in warnings))
        commit_spawn_insert(result, new_line, new_point)
    else:
        commands = {'remove': editor.remove_entity,
                    'add_gun': editor.add_gun, 'earlier': lambda: editor.move_gun(-1),
                    'later': lambda: editor.move_gun(1), 'save': save_level_and_points}
        if action not in commands:
            raise ValueError('Unknown 3D editor action.')
        if action in ('remove', 'add_gun', 'earlier', 'later') and data.get('line') != editor.line:
            raise ValueError('The selected spawn changed.')
        root.lift()
        commands[action]()
    state = state_3d()
    cursor = data.get('assets')
    if (state['revision'] != data['revision'] and isinstance(cursor, list)
            and len(cursor) == 3 and all(type(field) is int for field in cursor)):
        state['scene_update'] = scene_3d_update(cursor)
    return state


def pick_pending_placement(x, z):
    global pick_spawn_target
    callback = pick_spawn_target
    pick_spawn_target = None
    try:
        callback(x, z)
    except Exception as error:
        traceback.print_exc()
        if cancel_spawn_map_pick is not None:
            cancel_spawn_map_pick()
        messagebox.showerror('Could not pick placement', str(error), parent=root)


def toggle_paths():
    global show_paths
    show_paths = not show_paths
    update_plot()


# Click to add

def on_press(event):
    global selected_entity, dragging, dragged_entity, pick_route_center

    if event.inaxes != ax or current_map is None:
        return

    x, z = event.xdata, event.ydata
    if pick_spawn_target is not None:
        if event.button == 1:
            pick_pending_placement(x, z)
        return
    if pick_route_center and event.button == 1:
        pick_route_center = False
        spawn_editor.set_center(x, z)
        return

    y = get_entity_y(x, z, current_map)

    # ---- Always show coordinates ----
    coord_label.config(text=f"X={x:.2f}, Y={y:.2f}, Z={z:.2f}")

    candidates = [point for point in current_entities if point['name'].lower() not in HIDDEN_PLACEMENTS]
    if loaded_level is not None and level_only_var.get():
        points, _ = resolve_level_spawns(preview_level if preview_level is not None else loaded_level)
        if level_filter:
            points = [point for point in points if level_filter in point['name'] or
                      level_filter in point['spawn']['entity'] or
                      any(level_filter in value for value in point['spawn']['options'].values())]
        visible_names = {point['name'] for point in points}
        candidates = [point for point in entities if point['name'] in visible_names]

    #current_entities = get_entities_for_level(current_level)

    # ---- ADD MODE ----
    if mode == "add":
        info = prompt_new_entity()
        
        if not info["name"]:
            return
            
        if info["type"] == "float":
            y = 0
        else:
            y = get_entity_y(x, z, current_map)
        
        new_entity = {
            "level": current_level,
            "name": info["name"],
            "type": info["type"],
            "x": x,
            "y": y,
            "z": z,
            "angle_x": 0,
            "angle_y": info["angle"],
            "angle_z": 0,
            "color": "red"
        }
        entities.append(new_entity)
        current_entities.append(new_entity)
        selected_entity = new_entity
        update_plot()
        return

    if not candidates:
        return

    # find closest entity
    closest = min(
        candidates,
        key=lambda e: (e["x"] - x)**2 + (e["z"] - z)**2
    )

    dist = (closest["x"] - x)**2 + (closest["z"] - z)**2

    # ---- DELETE MODE ----
    display_point = ax.transData.transform((x, z))
    display_closest = ax.transData.transform((closest["x"], closest["z"]))
    close_enough = sum((a - b) ** 2 for a, b in zip(display_point, display_closest)) < 12**2

    if mode == "delete" and close_enough:
        entities.remove(closest)
        current_entities.remove(closest)
        update_plot()
        return

    # ---- SELECT + DRAG ----
    if close_enough:
        if loaded_level is not None and level_only_var.get():
            refs = [s for s in loaded_level['spawns'] if not s['is_aircraft_path'] and s['placement'] == closest['name']]
            if len(refs) > 1 and not messagebox.askyesno('Shared placement',
                    f"{len(refs)} level events use {closest['name']}. Moving this point moves all of them. Continue?"):
                return
        selected_entity = closest
        dragged_entity = closest
        dragging = True
        update_plot()
    

def on_motion(event):
    global dragging, dragged_entity

    if not dragging or dragged_entity is None:
        return

    if event.inaxes != ax:
        return

    x, z = event.xdata, event.ydata

    # update position
    dragged_entity["x"] = x
    dragged_entity["z"] = z

    # LIVE HEIGHT UPDATE
    if dragged_entity["type"] == "float":
        dragged_entity["y"] = 0
    else:
        dragged_entity["y"] = get_entity_y(x, z, current_map)

    # update coordinate display
    coord_label.config(
        text=f"X={x:.2f}, Y={dragged_entity['y']:.2f}, Z={z:.2f}"
    )

    update_plot()


def on_release(event):
    global dragging, dragged_entity

    dragging = False
    dragged_entity = None
    refresh_level_status()
  
  
def on_scroll(event):
    global selected_entity

    if selected_entity is None:
        return
    if mode != "select":
        return

    # adjust rotation speed here
    step = 5  # degrees per scroll

    if event.button == 'up':
        selected_entity["angle_y"] += step
    elif event.button == 'down':
        selected_entity["angle_y"] -= step

    # keep angle in [-180, 180] (optional but clean)
    if selected_entity["angle_y"] > 180:
        selected_entity["angle_y"] -= 360
    elif selected_entity["angle_y"] < -180:
        selected_entity["angle_y"] += 360

    update_plot()
    refresh_level_status()


def set_mode(m):
    global mode, mode_var, selected_entity
    mode = m
    if loaded_level is not None and level_only_var.get() and m != 'select':
        level_only_var.set(False)
        coord_label.config(text='Point editing enabled')
    if mode == "add":
        selected_entity = None
    mode_var.set(m)
    update_plot()


def prompt_new_entity():
    dialog = tk.Toplevel(root)
    dialog.title("New Entity")

    result = {"name": None, "angle": 0, "type": "float"}

    tk.Label(dialog, text="Name:").grid(row=0, column=0)
    name_entry = tk.Entry(dialog)
    name_entry.grid(row=0, column=1)

    tk.Label(dialog, text="Angle Y:").grid(row=1, column=0)
    angle_entry = tk.Entry(dialog)
    angle_entry.insert(0, "0")
    angle_entry.grid(row=1, column=1)
    
    tk.Label(dialog, text="Type:").grid(row=2, column=0)
    type_var = tk.StringVar(value="float")
    tk.OptionMenu(dialog, type_var, "float", "point").grid(row=2, column=1)

    def submit():
        result["name"] = name_entry.get()
        try:
            result["angle"] = float(angle_entry.get())
        except:
            result["angle"] = 0
        result["type"] = type_var.get()
        dialog.destroy()

    tk.Button(dialog, text="OK", command=submit).grid(row=3, columnspan=2)

    dialog.grab_set()
    root.wait_window(dialog)

    return result


def save_entities():
    global current_entities, selected_entity
    filename = filedialog.asksaveasfilename(
        title="Save move.dat",
        initialdir=str(move_filename.parent), initialfile=move_filename.name,
        defaultextension=".dat",
        filetypes=[("DAT files", "*.dat")]
    )

    if not filename:
        return

    try:
        output = save_move_text(move_original_text, entities, move_managed_lines)
        destination = Path(filename)
        if destination.resolve() == move_filename.resolve() and destination.read_bytes() != move_original_text.encode('latin-1'):
            raise ValueError('The loaded move.dat changed on disk. Reload it before saving to avoid overwriting those changes.')
        destination.write_bytes(output.encode('latin-1'))
        load_entities(destination)
    except (OSError, UnicodeError, ValueError) as exc:
        messagebox.showerror('Could not save move.dat', str(exc))
        return
    current_entities = get_entities_for_level(current_level) if current_level != 'L' else list(entities)
    selected_entity = None
    refresh_level_status()
    update_plot()


def on_path_select(selection):
    global selected_path_index

    selected_path_index = selection

    update_plot()


def load_paths_file_dialog():
    filename = filedialog.askopenfilename(
        title="Select paths file",
        initialdir=str(GAME_DATA_DIR),
        filetypes=[("Path files", "*.dat")]
    )

    if not filename:
        return

    try:
        load_paths_file(filename)
    except (OSError, UnicodeError, ValueError) as error:
        messagebox.showerror('Could not load paths', str(error))
        return
    update_plot()


def find_level_assets(filename):
    """Resolve unambiguous height and path files from the level's map9.dat."""
    filename = Path(filename)
    map9 = filename.parent / 'map9.dat'
    if not map9.is_file():
        return None, None
    found = {'height': set(), 'path': set()}
    for block in re.split(r'(?m)^\[loc\]\s+\d+\s*$', map9.read_text(encoding='latin-1'))[1:]:
        config = re.search(r'(?im)^config:\s*([^\r\n]+)', block)
        if not config:
            continue
        parts = [part for part in re.split(r'[\\/]+', config.group(1).strip()) if part]
        if len(parts) != 2 or parts[0].lower() != 'data' or parts[1].casefold() != filename.name.casefold():
            continue
        for key in ('height', 'path'):
            match = re.search(rf'(?im)^{key}:\s*([^\r\n]+)', block)
            parts = [part for part in re.split(r'[\\/]+', match.group(1).strip()) if part] if match else []
            if len(parts) != 2 or parts[0].lower() != 'data' or parts[1] in ('.', '..'):
                continue
            candidate = filename.parent / parts[1]
            if candidate.is_file():
                found[key].add(candidate)
    return tuple(next(iter(found[key])) if len(found[key]) == 1 else None for key in ('height', 'path'))


def find_level_heightmap(filename):
    return find_level_assets(filename)[0]


def apply_level_file(filename, auto_map=True):
    global ship_movements, loaded_level, loaded_level_path, selected_entity, level_filter
    global level_text, level_has_bom, level_dirty, preview_level, pick_route_center, level_saved_bytes, current_map
    global current_level, level_val, current_entities, paths, targets, path_ids, path_records
    global scene_assets, scene_key
    raw = Path(filename).read_bytes()
    level_saved_bytes = raw
    text = raw.decode('utf-8-sig')
    level = parse_level_text(text)
    scene_assets = scene_key = None
    level_text = text
    level_has_bom = raw.startswith(b'\xef\xbb\xbf')
    level_dirty = False
    preview_level = None
    pick_route_center = False
    loaded_level = level
    loaded_level_path = Path(filename)
    ship_movements = level['movements']
    selected_entity = None
    level_filter = ''
    level_only_var.set(True)
    if spawn_editor is not None:
        spawn_editor.populate()
    # map9.dat identifies the matching files for stock and custom levels.
    # Do not substitute a similarly named stock map when map9 specifies another.
    stem = Path(filename).stem.lower()
    terrain = stem[5:] if stem.startswith('area_') else ''
    heightmap, path_file = find_level_assets(filename) if auto_map else (None, None)
    if auto_map and heightmap is None and terrain in level_names[1:]:
        index = level_names.index(terrain)
        level_var.set(menu_entries[index])
        change_level(menu_entries[index])
    else:
        if auto_map and terrain in level_names[1:]:
            index = level_names.index(terrain)
            level_var.set(menu_entries[index])
            level_val = index
            current_level = f'L{index:02d}'
            current_entities = get_entities_for_level(current_level)
        if heightmap is not None:
            try:
                loaded_map = np.loadtxt(heightmap, comments='end:')
                if loaded_map.ndim != 2 or min(loaded_map.shape) < 2:
                    raise ValueError('Invalid heightmap dimensions.')
                current_map = loaded_map
            except (OSError, ValueError) as error:
                level['warnings'].append(f'Could not load terrain {heightmap.name}: {error}')
        if auto_map:
            paths.clear()
            targets.clear()
            path_ids.clear()
            path_records.clear()
            path_transitions.clear()
            if spawn_editor is not None:
                spawn_editor.refresh_path_choices()
            if path_file is not None:
                try:
                    load_paths_file(path_file)
                except (OSError, ValueError, IndexError) as error:
                    level['warnings'].append(f'Could not load paths {path_file.name}: {error}')
        update_plot()
    refresh_level_status()
    return level['warnings']


def load_ship_level():
    filename = filedialog.askopenfilename(title="Select a level event file",
                                          initialdir=str(GAME_DATA_DIR),
                                          filetypes=[("DAT files", "*.dat"), ("All files", "*.*")])
    if not filename:
        return
    if spawn_editor is not None and not spawn_editor.allow_discard():
        return
    if level_dirty and not messagebox.askyesno('Unsaved level edits', 'Discard unsaved level-script edits and load another script?'):
        return
    try:
        warnings = apply_level_file(filename)
    except (OSError, UnicodeError, ValueError) as exc:
        messagebox.showerror("Could not load ship routes", str(exc))
        return
    if warnings:
        messagebox.showwarning("Level script warnings", "\n".join(warnings[:12]))


def show_level_events():
    if loaded_level is None:
        messagebox.showinfo('Level events', 'Load a level script first.')
        return
    win = tk.Toplevel(root)
    win.title(f'Level events: {loaded_level_path.name}')
    tk.Label(win, text='Script order (not a live execution trace)').pack(anchor='w')
    frame = tk.Frame(win)
    frame.pack(fill='both', expand=True)
    scrollbar = tk.Scrollbar(frame)
    scrollbar.pack(side='right', fill='y')
    horizontal = tk.Scrollbar(frame, orient='horizontal')
    horizontal.pack(side='bottom', fill='x')
    text = tk.Text(frame, width=110, height=30, wrap='none', yscrollcommand=scrollbar.set,
                   xscrollcommand=horizontal.set)
    text.pack(side='left', fill='both', expand=True)
    scrollbar.config(command=text.yview)
    horizontal.config(command=text.xview)
    for event in loaded_level['events']:
        text.insert('end', f"{event['line']:4d}  {event['text']}\n")
    text.config(state='disabled')


def show_level_unresolved():
    if loaded_level is None:
        messagebox.showinfo('Unresolved placements', 'Load a level script first.')
        return
    _, missing = resolve_level_spawns()
    if not missing:
        messagebox.showinfo('Unresolved placements', 'All point/float spawns matched the loaded move.dat.')
        return
    lines = [f"Line {line}: {name} ({'missing' if not count else 'ambiguous'})" for line, name, count in missing]
    messagebox.showwarning('Unresolved placements',
                           'These spawns cannot be placed using the loaded move.dat:\n\n' + '\n'.join(lines[:40]))


def new_spawn_point(name, x, z):
    if not VALID_NAME.fullmatch(name):
        raise ValueError('Use a placement name with letters, digits and underscores, starting with a letter or underscore.')
    existing = {entity['name'].casefold() for entity in entities}
    for block in MOVE_BLOCK.finditer(move_original_text):
        match = MOVE_NAME.search(block.group())
        if match:
            existing.add(match.group().split('"')[1].casefold())
    if name.casefold() in existing:
        raise ValueError('Choose a name that is not already in the loaded move.dat.')
    if current_map is None:
        raise ValueError('Load the matching terrain before picking a new placement.')
    x0, x1, z0, z1 = terrain_extent(current_map)
    if not (x0 <= x <= x1 and z0 <= z <= z1):
        raise ValueError('Choose a point inside the loaded heightmap.')
    height = float(get_entity_y(x, z, current_map))
    return dict(level=current_level, name=name, type='float' if height == 0 else 'point',
                x=x, y=height, z=z, angle_x=0, angle_y=0, angle_z=0, color='red')


def insertion_warnings(event, fields, new_point):
    if new_point is not None:
        new_spawn_point(new_point['name'], new_point['x'], new_point['z'])
    elif fields['command'] != 'event_add_entity3:':
        matches = sum(e['name'] == fields['placement'] for e in entities)
        if matches != 1:
            yield ('Point not resolved',
                   f'The loaded move.dat contains {matches} points named {fields["placement"]}. The spawn may fail. Insert anyway?')
    if event['text'].startswith('event_end:') and fields['where'] == 'after':
        yield 'After level end', 'This spawn is after event_end and may never run. Insert anyway?'


def commit_spawn_insert(result, new_line, new_point):
    global level_text, loaded_level, ship_movements, level_dirty, preview_level
    level = parse_level_text(result)
    if new_point is not None:
        entities.append(new_point)
        if current_entities is not entities:
            current_entities.append(new_point)
    level_text = result
    loaded_level = level
    ship_movements = level['movements']
    level_dirty = True
    preview_level = None
    spawn_editor.populate(new_line)
    refresh_level_status()
    update_plot()


def insert_level_spawn():
    if loaded_level is None:
        messagebox.showinfo('Insert spawn', 'Load a level script first.')
        return
    if spawn_editor is not None and spawn_editor.has_draft():
        messagebox.showinfo('Unapplied preview', 'Apply or discard the current spawn preview before inserting another event.')
        return
    win = tk.Toplevel(root)
    win.title('Insert a spawn in the level')
    win.transient(root)
    tk.Label(win, text='Select any event, then insert the new spawn before or after it. Script order matters.').pack(anchor='w')
    frame = tk.Frame(win)
    frame.pack(fill='both', expand=True)
    sb = tk.Scrollbar(frame)
    sb.pack(side='right', fill='y')
    listing = tk.Listbox(frame, width=100, height=16, exportselection=False, yscrollcommand=sb.set)
    listing.pack(side='left', fill='both', expand=True)
    sb.config(command=listing.yview)
    for event in loaded_level['events']:
        listing.insert('end', f"{event['line']:4d}  {event['text']}")
    form = tk.Frame(win)
    form.pack(fill='x', padx=8, pady=5)
    values = {key: tk.StringVar(value=value) for key, value in {
        'where': 'before', 'command': 'event_add_entity:', 'delay': '0.0', 'faction': 'enemy',
        'entity': '', 'placement': '', 'extra1': '', 'extra2': ''}.items()}
    rows = [('Insert', 'where'), ('Command', 'command'), ('Delay', 'delay'), ('Faction', 'faction'),
            ('Entity definition', 'entity'), ('Point or aircraft path', 'placement'),
            ('Gun / formation', 'extra1'), ('Gun flag / wave', 'extra2')]
    for index, (label, key) in enumerate(rows):
        tk.Label(form, text=label).grid(row=index, column=0, sticky='w')
        if key in ('where', 'command', 'faction'):
            choices = {'where': ('before', 'after'), 'command': ('event_add_entity:', 'event_add_entity_gun:', 'event_add_entity3:'),
                       'faction': ('enemy', 'friend')}[key]
            tk.OptionMenu(form, values[key], *choices).grid(row=index, column=1, sticky='ew')
        elif key == 'entity':
            entity_name_field(form, values[key], values['faction'].get).grid(row=index, column=1, sticky='ew')
        else:
            tk.Entry(form, textvariable=values[key], width=35).grid(row=index, column=1, sticky='ew')
    tk.Label(form, text='Last two fields are required for gun and aircraft commands.\nAdd movement and IDs afterward in Spawn editor.', justify='left').grid(row=len(rows), columnspan=2, sticky='w')
    picked = {'entity': None}
    pick_status = tk.StringVar(value='Use an existing placement or pick a new point on the map.')
    tk.Label(form, textvariable=pick_status, justify='left', wraplength=400).grid(row=len(rows)+1, columnspan=2, sticky='w')

    def restore_dialog():
        global pick_spawn_target, cancel_spawn_map_pick
        pick_spawn_target = None
        cancel_spawn_map_pick = None
        if win.winfo_exists():
            notebook.select(editor_tab)
            win.deiconify()
            win.update_idletasks()
            win.lift()
            win.focus_force()

    def complete_pick(x, z):
        while True:
            name = simpledialog.askstring('Name new placement', 'Name for the new move.dat placement:', parent=root)
            if name is None:
                restore_dialog()
                return
            try:
                entity = new_spawn_point(name.strip(), x, z)
            except ValueError as error:
                messagebox.showerror('Invalid placement', str(error), parent=root)
                continue
            break
        picked['entity'] = entity
        values['placement'].set(entity['name'])
        pick_status.set(f"Picked {entity['name']}: {entity['type']} at ({x:.1f}, {entity['y']:.1f}, {z:.1f}). Added when you insert the spawn.")
        restore_dialog()

    def begin_pick():
        global pick_spawn_target, cancel_spawn_map_pick, pick_route_center
        if values['command'].get() == 'event_add_entity3:':
            messagebox.showinfo('Aircraft path required', 'Aircraft spawns use paths rather than move.dat points. Choose a point-based spawn command to pick a placement.', parent=win)
            return
        if current_map is None:
            messagebox.showinfo('Terrain required', 'Load the matching terrain before picking a point.', parent=win)
            return
        pick_route_center = False
        pick_spawn_target = complete_pick
        cancel_spawn_map_pick = restore_dialog
        win.withdraw()
        notebook.select(control_frame)
        coord_label.config(text='Click a location on the map; press Esc to cancel.')
        root.lift()

    def close_dialog():
        global pick_spawn_target, cancel_spawn_map_pick
        pick_spawn_target = None
        cancel_spawn_map_pick = None
        win.destroy()

    win.protocol('WM_DELETE_WINDOW', close_dialog)
    tk.Button(form, text='Pick new placement on map', command=begin_pick).grid(row=len(rows)+2, columnspan=2, sticky='ew')

    def insert():
        selected = listing.curselection()
        if not selected:
            messagebox.showinfo('Select an event', 'Choose an event in the list first.', parent=win)
            return
        event = loaded_level['events'][selected[0]]
        fields = {key: value.get().strip() for key, value in values.items()}
        new_point = picked['entity'] if fields['command'] != 'event_add_entity3:' and picked['entity'] and fields['placement'] == picked['entity']['name'] else None
        try:
            result, new_line = insert_spawn(level_text, event['line'], **fields)
            for title, warning in insertion_warnings(event, fields, new_point):
                if not messagebox.askyesno(title, warning, parent=win):
                    return
            commit_spawn_insert(result, new_line, new_point)
        except ValueError as exc:
            messagebox.showerror('Cannot insert spawn', str(exc), parent=win)
            return
        notebook.select(editor_tab)
        win.destroy()

    tk.Button(form, text='Insert spawn', command=insert).grid(row=len(rows)+3, columnspan=2, sticky='ew')


def save_level_as():
    global level_dirty, loaded_level_path, level_has_bom, level_saved_bytes
    if loaded_level is None:
        messagebox.showinfo('Save level script', 'Load a level script first.')
        return
    if spawn_editor is not None and spawn_editor.has_draft():
        if not messagebox.askyesno('Unapplied preview', 'Apply the current preview before saving?'):
            return
        spawn_editor.apply()
        if spawn_editor.has_draft():
            return
    filename = filedialog.asksaveasfilename(title='Save edited level script as',
                 initialdir=str(loaded_level_path.parent),
                 initialfile=loaded_level_path.name, defaultextension='.dat',
                 filetypes=[('Level scripts', '*.dat'), ('All files', '*.*')])
    if not filename:
        return
    try:
        saved = (b'\xef\xbb\xbf' if level_has_bom else b'') + level_text.encode('utf-8')
        Path(filename).write_bytes(saved)
    except OSError as exc:
        messagebox.showerror('Could not save level', str(exc))
        return
    loaded_level_path = Path(filename)
    level_saved_bytes = saved
    level_dirty = False
    refresh_level_status()


def save_level_and_points():
    """Save both loaded files after checking they have not changed externally."""
    global level_dirty, level_saved_bytes, current_entities, selected_entity
    if loaded_level is None or loaded_level_path is None:
        messagebox.showinfo('Save changes', 'Load a level script first. To save only points, use Save move.dat As.')
        return
    if spawn_editor is not None and spawn_editor.has_draft():
        spawn_editor.apply()
        if spawn_editor.has_draft():
            return
    pending = []
    staged = []
    written = []
    try:
        level_path = loaded_level_path.resolve()
        move_path = move_filename.resolve()
        if level_path == move_path:
            raise ValueError('The level and move.dat must be different files.')
        level_new = (b'\xef\xbb\xbf' if level_has_bom else b'') + level_text.encode('utf-8')
        move_old = move_original_text.encode('latin-1')
        move_new = save_move_text(move_original_text, entities, move_managed_lines).encode('latin-1')
        for path, expected, replacement in ((level_path, level_saved_bytes, level_new),
                                             (move_path, move_old, move_new)):
            if expected is None or path.read_bytes() != expected:
                raise ValueError(f'{path.name} changed on disk. Reload it before saving to avoid overwriting changes.')
            if replacement != expected:
                pending.append((path, expected, replacement))
        for path, old, new in pending:
            fd, temporary = tempfile.mkstemp(prefix='.mapviewer-', suffix='.tmp', dir=path.parent)
            staged.append(temporary)
            with os.fdopen(fd, 'wb') as out:
                out.write(new)
            # Recheck immediately before replacement; never overwrite external edits silently.
            if path.read_bytes() != old:
                raise ValueError(f'{path.name} changed while saving. Reload it before retrying.')
        for (path, old, _new), temporary in zip(pending, staged):
            os.replace(temporary, path)
            written.append((path, old))
        if move_new != move_old:
            load_entities(move_path)
            current_entities = get_entities_for_level(current_level) if current_level != 'L' else list(entities)
            selected_entity = None
        level_saved_bytes = level_new
        level_dirty = False
        refresh_level_status()
        update_plot()
    except (OSError, UnicodeError, ValueError) as exc:
        failures = []
        for path, old in reversed(written):
            try:
                path.write_bytes(old)
            except OSError:
                failures.append(str(path))
        detail = '\nCould not restore: ' + ', '.join(failures) if failures else ''
        messagebox.showerror('Could not save changes', str(exc) + detail)
        return
    finally:
        for temporary in staged:
            if os.path.exists(temporary):
                os.unlink(temporary)
    messagebox.showinfo('Changes saved', f'Level: {loaded_level_path}\nPoints: {move_filename}')


class SpawnEditor:
    def __init__(self, parent):
        viewport = tk.Canvas(parent, width=320, highlightthickness=0)
        scrollbar = ttk.Scrollbar(parent, orient='vertical', command=viewport.yview)
        scrollbar.pack(side='right', fill='y')
        viewport.pack(side='left', fill='both', expand=True)
        viewport.configure(yscrollcommand=scrollbar.set)
        content = tk.Frame(viewport)
        window = viewport.create_window((0, 0), window=content, anchor='nw')
        content.bind('<Configure>', lambda _event: viewport.configure(scrollregion=viewport.bbox('all')))
        viewport.bind('<Configure>', lambda event: viewport.itemconfigure(window, width=event.width))
        parent = content
        self.frame = parent
        self.loading = False
        self.pending = None
        self.line = None
        self.draft_text = None
        tk.Button(parent, text='Insert new spawn...', command=insert_level_spawn).pack(fill='x')
        tk.Label(parent, text='Select an event. Edits preview on the map.').pack(anchor='w')
        tk.Label(parent, text='Gun numbers estimate initial script order; skipped or destroyed guns can change runtime slots.',
                 justify='left', wraplength=290).pack(anchor='w')
        box = tk.Frame(parent)
        box.pack(fill='both', expand=True)
        scroll = tk.Scrollbar(box)
        scroll.pack(side='right', fill='y')
        self.listing = tk.Listbox(box, width=39, height=10, exportselection=False, yscrollcommand=scroll.set)
        self.listing.pack(side='left', fill='both', expand=True)
        scroll.config(command=self.listing.yview)
        self.listing.bind('<<ListboxSelect>>', self.choose)
        self.vars = {name: tk.StringVar() for name in ('id', 'requires_alive', 'move', 'turn_rate', 'speed',
                     'center_x', 'center_z', 'radius_x', 'radius_z', 'rotation', 'direction',
                     'gun', 'gun_flag', 'attach_to', 'gun_type', 'entity', 'aircraft_path', 'formation_position', 'formation_id')}
        form = tk.Frame(parent)
        form.pack(fill='x')
        rows = [('Entity definition', 'entity'), ('Aircraft path (name or ID)', 'aircraft_path'),
                ('Formation position', 'formation_position'), ('Formation ID', 'formation_id'),
                ('Identifier', 'id'), ('Requires alive ID', 'requires_alive'), ('Movement', 'move'),
                ('Turn rate', 'turn_rate'), ('Speed multiplier (blank = 1)', 'speed'), ('Center X', 'center_x'), ('Center Z', 'center_z'),
                ('Radius X / circle', 'radius_x'), ('Radius Z', 'radius_z'), ('Rotation (degrees)', 'rotation'), ('Direction', 'direction'),
                ('Gun station', 'gun'), ('Facing', 'gun_flag'), ('Attach to ID', 'attach_to'), ('Weapon override*', 'gun_type')]
        for row, (label, key) in enumerate(rows):
            tk.Label(form, text=label).grid(row=row, column=0, sticky='w')
            if key == 'entity':
                entity_name_field(form, self.vars[key], self.selected_faction).grid(row=row, column=1, sticky='ew')
            elif key == 'aircraft_path':
                self.path_combo = ttk.Combobox(form, textvariable=self.vars[key], values=(), width=16, state='normal')
                self.path_combo.grid(row=row, column=1, sticky='ew')
            elif key == 'formation_position':
                self.formation_combo = ttk.Combobox(form, textvariable=self.vars[key], values=tuple(f'{side}{i}' for side in ('f','b') for i in range(6)), width=16, state='readonly')
                self.formation_combo.grid(row=row, column=1, sticky='ew')
            elif key in ('gun', 'gun_flag', 'gun_type'):
                choices = GUN_STATIONS if key == 'gun' else (('0', '1') if key == 'gun_flag' else ('',) + GUN_TYPES)
                ttk.Combobox(form, textvariable=self.vars[key], values=choices, width=16,
                             state='normal' if key == 'gun' else 'readonly').grid(row=row, column=1, sticky='ew')
            elif key in ('move', 'direction'):
                choices = ('none', 'turn', 'circle', 'ellipse') if key == 'move' else ('positive', 'negative')
                tk.OptionMenu(form, self.vars[key], *choices).grid(row=row, column=1, sticky='ew')
            else:
                entry = tk.Entry(form, textvariable=self.vars[key], width=16)
                entry.grid(row=row, column=1, sticky='ew')
                if key == 'formation_id':
                    self.formation_id_entry = entry
            self.vars[key].trace_add('write', self.schedule)
        tk.Button(parent, text='Pick center on map', command=self.pick_center).pack(fill='x')
        buttons = tk.Frame(parent)
        buttons.pack(fill='x')
        tk.Button(buttons, text='Add gun to ship or plane', command=self.add_gun).pack(side='left', expand=True, fill='x')
        tk.Button(buttons, text='Remove selected entity', command=self.remove_entity).pack(side='left', expand=True, fill='x')
        order_buttons = tk.Frame(parent)
        order_buttons.pack(fill='x')
        tk.Button(order_buttons, text='Gun earlier ↑', command=lambda: self.move_gun(-1)).pack(side='left', expand=True, fill='x')
        tk.Button(order_buttons, text='Gun later ↓', command=lambda: self.move_gun(1)).pack(side='left', expand=True, fill='x')
        tk.Label(parent, text='*Weapon override requires the gun-variation build.', wraplength=290).pack(anchor='w')
        tk.Button(parent, text='Apply edit to level', command=self.apply).pack(fill='x')
        self.status = tk.Label(parent, text='Load a level and select a spawn.', justify='left', wraplength=290)
        self.status.pack(fill='x')
        tk.Button(parent, text='Save level and points', command=save_level_and_points).pack(fill='x')
        tk.Button(parent, text='Save Level As... (script only)', command=save_level_as).pack(fill='x')

    def selected_faction(self):
        if loaded_level is not None:
            return next((s['faction'] for s in loaded_level['spawns'] if s['line'] == self.line), '')
        return ''

    def refresh_path_choices(self):
        choices = tuple(f'{path_names[i]} (ID {i})' for i in sorted(path_records) if i in path_names)
        self.path_combo.config(values=choices)

    def populate(self, selected_line=None):
        global preview_level
        self.loading = True
        if self.pending is not None:
            root.after_cancel(self.pending)
            self.pending = None
        self.line = None
        self.draft_text = None
        preview_level = None
        self.listing.delete(0, 'end')
        if loaded_level is not None:
            for index, spawn in enumerate(loaded_level['spawns']):
                label = f"{spawn['line']:4d} {spawn['faction']} {spawn['entity']} @ {spawn['placement']}"
                if spawn['command'] == 'event_add_entity_gun:':
                    label = f"{spawn['line']:4d} #{spawn['gun_order']} {'↳ ' if spawn['options'].get('attach_to') else ''}{spawn['entity']} / {spawn['gun']} [{spawn['gun_flag']}]"
                    if spawn['options'].get('attach_to'):
                        label += ' → ' + spawn['options']['attach_to']
                if spawn['options'].get('id'):
                    label += ' id=' + spawn['options']['id']
                self.listing.insert('end', label)
                if spawn['line'] == selected_line:
                    self.listing.selection_set(index)
                    self.listing.see(index)
        self.loading = False
        self.status.config(text='Select a spawn; edits preview automatically.')
        if selected_line is not None and self.listing.curselection():
            self.choose()

    def choose(self, _event=None):
        global preview_level, pick_route_center
        if self.loading or not self.listing.curselection() or loaded_level is None:
            return
        if self.pending is not None:
            root.after_cancel(self.pending)
            self.pending = None
            self.preview()
        spawn = loaded_level['spawns'][self.listing.curselection()[0]]
        if self.line is not None and self.line != spawn['line'] and self.draft_text != level_text:
            if not messagebox.askyesno('Discard preview?', 'This preview has not been applied. Discard it?'):
                previous = next(i for i, s in enumerate(loaded_level['spawns']) if s['line'] == self.line)
                self.listing.selection_clear(0, 'end')
                self.listing.selection_set(previous)
                return
        self.line = spawn['line']
        pick_route_center = False
        options = spawn['options']
        points = [p for p in entities if p['name'] == spawn['placement']]
        x = points[0]['x'] if len(points) == 1 else 900
        z = points[0]['z'] if len(points) == 1 else 0
        movement = options.get('move', 'none')
        if movement == 'ellipse' and options.get('radius_x') == options.get('radius_z'):
            movement = 'circle'
        matches = [i for i, name in path_names.items() if name.casefold() == spawn['placement'].casefold()]
        path_choice = (f"{spawn['placement']} (ID {matches[0]})" if spawn['is_aircraft_path'] and len(matches) == 1 and matches[0] in path_records else spawn['placement'])
        defaults = {'entity': spawn['entity'], 'aircraft_path': path_choice if spawn['is_aircraft_path'] else '',
                    'formation_position': spawn.get('formation', ''), 'formation_id': spawn.get('wave', ''),
                    'id': '', 'requires_alive': '', 'move': movement, 'turn_rate': '2', 'speed': '',
                    'center_x': str(round(x - 900, 2)), 'center_z': str(round(z, 2)),
                    'radius_x': '900', 'radius_z': '400', 'rotation': '0', 'direction': 'positive',
                    'gun': spawn.get('gun', ''), 'gun_flag': spawn.get('gun_flag', ''),
                    'attach_to': '', 'gun_type': ''}
        self.loading = True
        self.refresh_path_choices()
        self.path_combo.config(state='normal' if spawn['is_aircraft_path'] else 'disabled')
        self.formation_combo.config(state='readonly' if spawn['is_aircraft_path'] else 'disabled')
        self.formation_id_entry.config(state='normal' if spawn['is_aircraft_path'] else 'disabled')
        for key in self.vars:
            self.vars[key].set(defaults[key] if key in ('move', 'gun', 'gun_flag', 'entity', 'aircraft_path', 'formation_position', 'formation_id') else options.get(key, defaults[key]))
        self.loading = False
        preview_level = None
        self.draft_text = level_text
        if spawn['is_aircraft_path'] and not path_names:
            self.status.config(text='Aircraft path names/IDs could not be read from the selected game executable. Load a compatible game to select by ID.')
        elif spawn['is_aircraft_path'] and (len(matches) != 1 or matches[0] not in path_records):
            self.status.config(text='This aircraft path is not resolved in the loaded path file; load the matching paths to highlight it.')
        elif spawn['is_aircraft_path']:
            self.status.config(text=f'Aircraft path ID {matches[0]} is highlighted in red. Changes preview automatically; apply to keep them.')
        else:
            self.status.config(text='Changes preview automatically. Apply to keep them.')
        self.redraw()

    def schedule(self, *_args):
        if self.loading or self.line is None:
            return
        if self.pending is not None:
            root.after_cancel(self.pending)
        self.pending = root.after(180, self.preview)

    def has_draft(self):
        if self.pending is not None:
            root.after_cancel(self.pending)
            self.pending = None
            self.preview()
        return self.line is not None and (self.draft_text is None or self.draft_text != level_text)

    def allow_discard(self):
        return not self.has_draft() or messagebox.askyesno('Discard preview?', 'Discard the unapplied spawn preview?')

    def preview(self):
        global preview_level
        self.pending = None
        if self.line is None or loaded_level is None:
            return
        values = {key: var.get().strip() for key, var in self.vars.items()}
        try:
            spawn = next(s for s in loaded_level['spawns'] if s['line'] == self.line)
            if spawn['is_aircraft_path']:
                values['aircraft_path'] = resolve_aircraft_path(values['aircraft_path'], path_names, path_records, spawn['placement'])
            self.draft_text = edit_spawn(level_text, self.line, values['id'], values['requires_alive'], values['move'], values)
            preview_level = parse_level_text(self.draft_text)
        except ValueError as exc:
            self.draft_text = None
            preview_level = None
            self.status.config(text='Incomplete or invalid: ' + str(exc))
        else:
            self.status.config(text='Live preview only. Apply edit, then save the level.')
        self.redraw()

    def redraw(self):
        if current_map is None:
            return
        xlim, ylim = ax.get_xlim(), ax.get_ylim()
        update_plot(draw=False)
        ax.set_xlim(xlim); ax.set_ylim(ylim)
        canvas.draw_idle()

    def pick_center(self):
        global pick_route_center
        if self.line is None:
            self.status.config(text='Select a spawn first.')
            return
        pick_route_center = True
        self.status.config(text='Click the desired center on the map.')

    def set_center(self, x, z):
        self.vars['center_x'].set(f'{x:.2f}')
        self.vars['center_z'].set(f'{z:.2f}')
        if self.pending is not None:
            root.after_cancel(self.pending)
            self.pending = None
        self.preview()

    def add_gun(self):
        global level_text, loaded_level, ship_movements, level_dirty
        if self.line is None or loaded_level is None or not self.allow_discard():
            return
        selected = next(s for s in loaded_level['spawns'] if s['line'] == self.line)
        parent_line = selected.get('parent_line', self.line)
        parent = next((s for s in loaded_level['spawns'] if s['line'] == parent_line), None)
        plane = bool(parent and parent['is_aircraft_path'] and parent['faction'].lower() == 'friend')
        ship = bool(parent and parent['command'] == 'event_add_entity_gun:' and
                    parent['faction'].lower() == 'friend' and not parent['options'].get('attach_to'))
        if not (plane or ship):
            messagebox.showerror('Add gun', 'Select a friendly aircraft, a friendly gunner ship, or one of their attached guns.')
            return
        placeholder = ''
        if plane:
            # These are parser placeholders in the existing attachment patch;
            # the aircraft itself supplies the model and moving position.
            friend_file = GAME_DATA_DIR / 'friend.dat'
            try:
                definitions = friend_file.read_text(encoding='latin-1')
            except OSError as exc:
                messagebox.showerror('Cannot add gun', f'Cannot read friend.dat: {exc}')
                return
            if not re.search(r'\bname\s*=\s*"ellipse_observer"', definitions, re.IGNORECASE):
                messagebox.showerror('Cannot add gun', 'This game folder lacks the ellipse_observer placeholder used by the aircraft attachment patch.')
                return
            for candidate in ('ellipse_observer_south', 'origin'):
                if sum(p['name'] == candidate for p in entities) == 1:
                    placeholder = candidate
                    break
            if not placeholder:
                placeholder = next((p['name'] for p in entities if sum(q['name'] == p['name'] for q in entities) == 1), '')
            if not placeholder:
                messagebox.showerror('Cannot add gun', 'The loaded move.dat has no unique placeholder point.')
                return
        later_guns = sum(s['command'] == 'event_add_entity_gun:' and s['line'] > parent_line
                         for s in loaded_level['spawns'])
        if later_guns and not messagebox.askyesno('Gun order will change',
                'The new gun will be inserted after this parent. Later guns can receive different numbers, '
                'so review their ammo assignments and minimap labels. Continue?'):
            return
        if sum(s['command'] == 'event_add_entity_gun:' for s in loaded_level['spawns']) >= 20:
            if not messagebox.askyesno('Gun limit', 'The updated game supports 20 active gun slots. '
                    'This script already contains at least 20 gun spawns, although they may occur at different times. Continue?'):
                return
        identifier = parent['options'].get('id', '')
        if not identifier:
            used = {s['options'].get('id') for s in loaded_level['spawns']}
            n = 1
            prefix = 'plane' if plane else 'ship'
            while f'{prefix}_{n}' in used:
                n += 1
            identifier = simpledialog.askstring('Parent identifier', f'Give this {"plane" if plane else "ship"} a unique identifier:',
                                                 initialvalue=f'{prefix}_{n}', parent=root)
            if identifier is None:
                return
        try:
            new_text, new_line = add_attached_gun(level_text, parent_line,
                'Blg_155' if plane else parent['gun'], '0' if plane else parent['gun_flag'], identifier.strip(),
                'ellipse_observer' if plane else '', placeholder)
        except ValueError as exc:
            messagebox.showerror('Cannot add gun', str(exc))
            return
        level_text = new_text
        loaded_level = parse_level_text(level_text)
        ship_movements = loaded_level['movements']
        level_dirty = True
        refresh_level_status()
        self.populate(new_line)
        self.status.config(text=('Plane gun added with a .50-caliber override. Add ammunition separately, then save.' if plane else
                                 'Gun added. Choose its station and facing, apply, then save.'))
        self.redraw()

    def move_gun(self, direction):
        global level_text, loaded_level, ship_movements, level_dirty
        if self.line is None or loaded_level is None or not self.allow_discard():
            return
        try:
            updated, new_line = move_gun_order(level_text, self.line, direction)
            ammo_moved = True
        except GunOrderAmbiguous as exc:
            if not messagebox.askyesno('Review gun order', str(exc) + '\n\nReorder anyway?'):
                return
            updated, new_line = move_gun_order(level_text, self.line, direction, allow_ambiguous=True)
            ammo_moved = False
        except ValueError as exc:
            messagebox.showerror('Cannot reorder gun', str(exc))
            return
        level_text = updated
        loaded_level = parse_level_text(level_text)
        ship_movements = loaded_level['movements']
        level_dirty = True
        refresh_level_status()
        self.populate(new_line)
        self.status.config(text=('Gun order changed; matching ammo assignments moved with the guns.' if ammo_moved else
                                 'Gun order changed; ammo assignments were not changed. Review their targets.') +
                                ' Save the level to keep it.')
        self.redraw()

    def remove_entity(self):
        global level_text, loaded_level, ship_movements, level_dirty
        if self.line is None or loaded_level is None or not self.allow_discard():
            return
        spawn = next((s for s in loaded_level['spawns'] if s['line'] == self.line), None)
        if spawn is None:
            messagebox.showerror('Remove entity', 'Select an entity spawn first.')
            return
        identifier = spawn['options'].get('id', '')
        references = [s for s in loaded_level['spawns'] if s is not spawn and identifier and
                      s['options'].get('requires_alive') == identifier]
        waits = [c for c in loaded_level['conditions'] if identifier and c['category'] == 'id:' + identifier]
        if references or waits:
            if not messagebox.askyesno('Identifier is referenced',
                    f'{len(references)} spawn(s) and {len(waits)} wait(s) reference this ID. '
                    'Those lines will remain and may no longer work. Remove the entity?'):
                return
        if spawn['command'] == 'event_add_entity_gun:':
            if not messagebox.askyesno('Gun order may change',
                    'Removing this gun can renumber later guns. Review their ammo assignments and minimap labels. Continue?'):
                return
        try:
            updated = delete_level_spawn(level_text, self.line)
        except ValueError as exc:
            messagebox.showerror('Cannot remove entity', str(exc))
            return
        level_text = updated
        loaded_level = parse_level_text(level_text)
        ship_movements = loaded_level['movements']
        level_dirty = True
        refresh_level_status()
        self.populate()
        self.status.config(text='Entity removed from the level. The move.dat placement was not changed. Save the level to keep this change.')
        self.redraw()

    def apply(self):
        global level_text, loaded_level, ship_movements, level_dirty, preview_level
        if self.pending is not None:
            root.after_cancel(self.pending)
            self.pending = None
        self.preview()
        if self.draft_text is None:
            return
        spawn = next(s for s in loaded_level['spawns'] if s['line'] == self.line)
        values = {key: var.get().strip() for key, var in self.vars.items()}
        old_id = spawn['options'].get('id', '')
        refs = [s for s in loaded_level['spawns'] if s['options'].get('requires_alive') == old_id or s['options'].get('attach_to') == old_id] if old_id and old_id != values['id'] else []
        waits = [c for c in loaded_level['conditions'] if c['category'] == 'id:' + old_id] if old_id and old_id != values['id'] else []
        if (refs or waits) and not messagebox.askyesno('Identifier in use', f'{len(refs)} spawn(s) and {len(waits)} wait(s) reference the old ID. They will not be renamed automatically. Apply anyway?'):
            return
        requirement = values['requires_alive']
        if requirement and not any(s['options'].get('id') == requirement and s['line'] < spawn['line'] for s in loaded_level['spawns']):
            if not messagebox.askyesno('Identifier may not exist yet', 'No earlier spawn defines this ID. The guarded spawn may be skipped. Apply anyway?'):
                return
        attachment = values['attach_to']
        if attachment and not any(s['faction'].lower() == 'friend' and
                                  (s['is_aircraft_path'] or (s['command'] == 'event_add_entity_gun:' and not s['options'].get('attach_to'))) and
                                  s['options'].get('id') == attachment and s['line'] < spawn['line'] for s in loaded_level['spawns']):
            messagebox.showerror('Attachment target', 'An earlier friendly gunner ship or aircraft must define this ID before this gun can attach.')
            return
        if self.draft_text != level_text:
            level_text = self.draft_text
            loaded_level = parse_level_text(level_text)
            ship_movements = loaded_level['movements']
            level_dirty = True
        preview_level = None
        refresh_level_status()
        self.populate(spawn['line'])
        self.status.config(text='Applied to level. Use Save Level As to write it.')
        self.redraw()


def edit_level_spawns():
    if loaded_level is None:
        messagebox.showinfo('Edit level spawns', 'Load a level script first.')
        return
    notebook.select(editor_tab)


def toggle_ship_routes():
    global show_ship_routes
    show_ship_routes = not show_ship_routes
    update_plot()


def zoom_ship_routes():
    points = [point for route in ship_movements if route['kind'] == 'ellipse' for point in ellipse_points(route)]
    for route in ship_movements:
        if route['kind'] == 'turn':
            position = next((e for e in entities if e['name'] == route['placement']), None)
            if position:
                points.append((position['x'], position['z']))
    if current_map is None or not points:
        return
    xs, zs = zip(*points)
    margin = max(max(xs) - min(xs), max(zs) - min(zs), 100) * 0.15
    ax.set_xlim(min(xs) - margin, max(xs) + margin)
    ax.set_ylim(min(zs) - margin, max(zs) + margin)
    canvas.draw()


def show_iwo_jima_test():
    global show_paths, show_ship_routes
    if spawn_editor is not None and not spawn_editor.allow_discard():
        return
    if level_dirty and not messagebox.askyesno('Unsaved level edits', 'Discard unsaved level-script edits and load the example?'):
        return
    show_paths = False
    show_ship_routes = True
    warnings = apply_level_file(BASE_DIR / "examples" / "iwojima_turn_test.dat", auto_map=False)
    if warnings:
        messagebox.showwarning("Some routes were not drawn", "\n".join(warnings[:12]))
    level_var.set("12 - Iwo Jima")
    change_level("12 - Iwo Jima")


# -----------------------------
# MAIN UI
# -----------------------------
root = tk.Tk()
root.withdraw()
root.title('Pacific Gunner map viewer')

def choose_startup_game():
    """Choose a game root and verify it contains an executable and data."""
    default = BASE_DIR.parent / 'twenty-gun-position-test' / 'game'
    initial = default if default.is_dir() else BASE_DIR
    while True:
        selected = filedialog.askdirectory(title='Select the game folder containing the Pacific Gunner executable',
                                           initialdir=str(initial), parent=root, mustexist=True)
        if not selected:
            return None
        folder = Path(selected)
        data = folder / 'Resource' / 'data'
        try:
            exe_found = any(p.is_file() and p.suffix.lower() == '.exe' for p in folder.iterdir())
        except OSError:
            exe_found = False
        if exe_found and data.is_dir() and (data / 'move.dat').is_file():
            return folder, data
        messagebox.showerror('Not a game folder',
            'Choose the folder containing the game executable and Resource/data/move.dat.', parent=root)
        initial = folder if folder.is_dir() else initial

chosen_game = choose_startup_game()
if chosen_game is None:
    root.destroy()
    sys.exit(0)
GAME_DIR, GAME_DATA_DIR = chosen_game
path_names, path_mapping_conflict = game_path_names(GAME_DIR)
move_filename = GAME_DATA_DIR / 'move.dat'
root.title(f'Map Viewer - {GAME_DIR.name}')
root.deiconify()

notebook = ttk.Notebook(root)
notebook.pack(side=tk.LEFT, fill=tk.Y, padx=5, pady=5)
control_frame = tk.Frame(notebook)
editor_tab = tk.Frame(notebook)
notebook.add(control_frame, text='Map')
notebook.add(editor_tab, text='Spawn editor')

# Load map button
btn = tk.Button(control_frame, text="Load Terrain (.map)", command=load_map_file)
btn.pack()

# Level dropdown
level_var = tk.StringVar(control_frame)
level_var.set("Choose Level")
dropdown = tk.OptionMenu(control_frame, level_var, *menu_entries, command=change_level)
dropdown.pack()

# Filter move
tk.Label(control_frame, text="Filter move by name").pack()
filter_entry = tk.Entry(control_frame)
filter_entry.pack()

def filter_action():
    global selected_entity, level_filter
    selected_entity = None
    if loaded_level is not None and level_only_var.get():
        level_filter = filter_entry.get()
        update_plot()
    else:
        update_plot(filter_by=filter_entry.get())

filter_btn = tk.Button(control_frame, text="Filter", command=filter_action)
filter_btn.pack()

menubar = tk.Menu(control_frame)
mode_var = tk.StringVar(value="select")

btn_paths = tk.Button(control_frame, text="Load Paths", command=load_paths_file_dialog)
btn_paths.pack()

toggle_btn = tk.Button(control_frame, text="Toggle Paths", command=toggle_paths)
toggle_btn.pack()

path_spin = tk.Spinbox(control_frame, from_=-1, to=287,
                       command=lambda: on_path_select(int(path_spin.get())))
path_spin.pack()

tk.Label(control_frame, text="Ship movement:").pack(pady=(10, 0))
tk.Button(control_frame, text="Show Iwo Jima Test", command=show_iwo_jima_test).pack()
tk.Button(control_frame, text="Load Level Script (.dat)", command=load_ship_level).pack()
tk.Button(control_frame, text="Open 3D Preview", command=open_3d_preview).pack()
tk.Button(control_frame, text="Load Matching move.dat", command=load_move_file).pack()
tk.Button(control_frame, text="Show Level Events", command=show_level_events).pack()
tk.Button(control_frame, text="Edit Level Spawns...", command=edit_level_spawns).pack()
tk.Button(control_frame, text="Save level and points", command=save_level_and_points).pack()
tk.Button(control_frame, text="Save Level As... (script only)", command=save_level_as).pack()
tk.Button(control_frame, text="Unresolved Placements", command=show_level_unresolved).pack()
level_only_var = tk.BooleanVar(value=False)
tk.Checkbutton(control_frame, text="Level spawns only (drag to move)", variable=level_only_var,
               command=update_plot).pack()
tk.Button(control_frame, text="Toggle Ship Routes", command=toggle_ship_routes).pack()
tk.Button(control_frame, text="Zoom to Ship Routes", command=zoom_ship_routes).pack()
ship_status = tk.Label(control_frame, text="No level script loaded")
ship_status.pack()
move_status = tk.Label(control_frame, text='move.dat: move.dat')
move_status.pack()

tk.Label(control_frame, text="Editor Mode:").pack()

tk.Radiobutton(control_frame, text="Select", variable=mode_var, value="select",
               command=lambda: set_mode("select")).pack()
tk.Radiobutton(control_frame, text="Add", variable=mode_var, value="add",
               command=lambda: set_mode("add")).pack()
tk.Radiobutton(control_frame, text="Delete move point", variable=mode_var, value="delete",
               command=lambda: set_mode("delete")).pack()
tk.Button(control_frame, text="Edit Point", command=edit_selected).pack()

coord_label = tk.Label(control_frame, text="X=0 Y=0 Z=0")
coord_label.pack()

tk.Button(control_frame, text="Save move.dat As...", command=save_entities).pack()

root.config(menu=menubar)

load_entities()

# -----------------------------
# MATPLOTLIB FIGURE
# -----------------------------
fig, ax = plt.subplots()
fig.subplots_adjust(right=0.84)
cax = fig.add_axes([0.87, 0.13, 0.025, 0.74])

# Show plot in separate window
canvas = FigureCanvasTkAgg(fig, master=root)
canvas_widget = canvas.get_tk_widget()
canvas_widget.pack(fill=tk.BOTH, expand=True)
canvas.mpl_connect("button_press_event", on_press)
canvas.mpl_connect("motion_notify_event", on_motion)
canvas.mpl_connect("button_release_event", on_release)
canvas.mpl_connect("scroll_event", on_scroll)

toolbar = NavigationToolbar2Tk(canvas, root)
toolbar.update()
toolbar.pack()
spawn_editor = SpawnEditor(editor_tab)

# Run UI
def cancel_pick_on_escape(event):
    if cancel_spawn_map_pick is not None:
        cancel_spawn_map_pick()
        return 'break'

root.bind('<Escape>', cancel_pick_on_escape)
root.protocol("WM_DELETE_WINDOW", on_close)
root.mainloop()
