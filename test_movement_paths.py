import math
import tempfile
import unittest
from pathlib import Path

from movement_paths import (read_ship_movements, read_level_script, parse_level_text, edit_spawn,
                            insert_spawn, ellipse_points, add_attached_gun, delete_gun_spawn)
from move_edit import save_move_text


class MovementPathsTest(unittest.TestCase):
    def test_ship_speed_round_trip_and_validation(self):
        text = 'event_add_entity: 0 enemy cruiser P move=turn turn_rate=2 speed=3 ; keep\n'
        self.assertEqual(parse_level_text(text)['warnings'], [])
        self.assertEqual(parse_level_text(text)['spawns'][0]['options']['speed'], '3')
        edited = edit_spawn(text, 1, '', '', 'turn', {'turn_rate': '2', 'speed': '20'})
        self.assertIn('speed=20', edited)
        self.assertTrue(edited.endswith('; keep\n'))
        self.assertNotIn('speed=', edit_spawn(edited, 1, '', '', 'turn', {'turn_rate': '2', 'speed': ''}))
        for bad in ('-1', '101', 'nan', '1e2'):
            with self.assertRaises(ValueError):
                edit_spawn(text, 1, '', '', 'turn', {'turn_rate': '2', 'speed': bad})
        gun = 'event_add_entity_gun: 0 friend a_cruiser P Cru_50 0\n'
        self.assertIn('speed=0.5', edit_spawn(gun, 1, '', '', 'none', {'speed': '0.5'}))
        plane = 'event_add_entity3: 0 friend air_p38 Path f0 1\n'
        with self.assertRaises(ValueError):
            edit_spawn(plane, 1, '', '', 'none', {'speed': '2'})

    def test_multi_gun_edit_and_route_preserve_level(self):
        original = ('; original\r\n'
                    'event_add_entity_gun: 0 friend a_escort P Esc_30 0 move=turn turn_rate=2 ; ship\r\n'
                    'event_wait: 2\r\n')
        changed, line = add_attached_gun(original, 2, 'Esc_20b', '1', 'escort_1')
        self.assertEqual(line, 3)
        level = parse_level_text(changed)
        self.assertEqual(level['warnings'], [])
        self.assertEqual(level['spawns'][1]['parent_line'], 2)
        self.assertEqual(level['movements'][0]['id'], 'escort_1')
        fields = dict(gun='Esc_20b', gun_flag='1', attach_to='escort_1', gun_type='3_inch')
        changed = edit_spawn(changed, 3, '', '', 'none', fields)
        self.assertIn('Esc_20b 1 attach_to=escort_1 gun_type=3_inch', changed)
        self.assertIn('turn_rate=2 id=escort_1 ; ship', changed)
        self.assertEqual(parse_level_text(changed)['warnings'], [])
        with self.assertRaises(ValueError):
            delete_gun_spawn(changed, 2)
        changed = delete_gun_spawn(changed, 3)
        self.assertIn('event_wait: 2\r\n', changed)
        self.assertEqual(len(parse_level_text(changed)['spawns']), 1)

    def test_gun_validation_and_movement(self):
        text = ('event_add_entity_gun: 0 friend s P Esc_30 0 id=ship move=turn turn_rate=2 gun_type=3_inch\n'
                'event_add_entity_gun: 0 friend s P Esc_20b 1 attach_to=ship\n')
        result = parse_level_text(text)
        self.assertEqual(result['warnings'], [])
        self.assertEqual(result['movements'][0]['id'], 'ship')
        with self.assertRaises(ValueError):
            edit_spawn(text, 2, '', '', 'turn', dict(turn_rate='2', attach_to='ship'))
        self.assertTrue(any('missing or later' in w for w in parse_level_text(text.replace('attach_to=ship', 'attach_to=missing'))['warnings']))

    def test_insert_spawn_before_and_after_any_event(self):
        text = '; comment\r\nevent_start_level: 0 1\r\nevent_wait: 30\r\nevent_end:\r\n'
        changed, line = insert_spawn(text, 3, 'after', 'event_add_entity:', '0.25', 'enemy', 'j_cruiser', 'P')
        self.assertEqual(line, 4)
        self.assertIn('event_wait: 30\r\nevent_add_entity: 0.25 enemy j_cruiser P\r\nevent_end:', changed)
        changed, line = insert_spawn(changed, 5, 'before', 'event_add_entity3:', '0', 'enemy', 'zero', 'FrPa01a', 'f0', '1')
        self.assertEqual(line, 5)
        self.assertEqual(len(parse_level_text(changed)['spawns']), 2)
        with self.assertRaises(ValueError):
            insert_spawn(text, 2, 'after', 'event_add_entity_gun:', '0', 'friend', 'cruiser', 'P')

    def test_save_move_points_preserves_paths_and_other_data(self):
        original = ('; header\r\nstruct move =\r\n{\r\n string name = "route";\r\n string type = "path";\r\n string file = "abc.pth";\r\n};\r\n'
                    'struct move =\r\n{\r\n string name = "L01_ship";\r\n string type = "float";\r\n vec3 pos = (1, 0, 2);\r\n vec3 ang = (0, 30, 0);\r\n};\r\n')
        source_line = next(i for i, line in enumerate(original.splitlines(), 1) if 'L01_ship' in line)
        point = dict(name='L01_ship', type='float', x=1., y=0., z=2., angle_x=0., angle_y=30., angle_z=0., _source_line=source_line)
        point['_original'] = tuple(point[k] for k in ('name', 'x', 'y', 'z', 'angle_x', 'angle_y', 'angle_z'))
        self.assertEqual(save_move_text(original, [point], {source_line}), original)
        point['x'] = 99
        changed = save_move_text(original, [point], {source_line})
        self.assertIn('string file = "abc.pth";', changed)
        self.assertIn('vec3 pos = (99, 0, 2);', changed)
        self.assertIn('vec3 ang = (0, 30, 0);', changed)
        deleted = save_move_text(original, [], {source_line})
        self.assertIn('string file = "abc.pth";', deleted)
        self.assertNotIn('L01_ship', deleted)
        new = dict(name='L01_new', type='point', x=0, y=4, z=6, angle_x=0, angle_y=0, angle_z=0)
        self.assertIn('L01_new', save_move_text(original, [point, new], {source_line}))

    def test_rotated_route_matches_angle_and_legacy_default(self):
        text = 'event_add_entity: 0 enemy cruiser P move=ellipse center_x=10 center_z=20 radius_x=900 radius_z=400 direction=positive\n'
        route = parse_level_text(text)['movements'][0]
        self.assertEqual(route['rotation'], 0)
        self.assertAlmostEqual(ellipse_points(route)[0][0], 910)
        edited = edit_spawn(text, 1, '', '', 'ellipse', dict(center_x='10', center_z='20', radius_x='900', radius_z='400', rotation='90', direction='positive'))
        rotated = parse_level_text(edited)['movements'][0]
        self.assertEqual(rotated['rotation'], 90)
        self.assertAlmostEqual(ellipse_points(rotated)[0][0], 10)
        self.assertAlmostEqual(ellipse_points(rotated)[0][1], 920)
        self.assertLess(ellipse_points(rotated)[1][0], 10)
        self.assertIn('rotation=90', edited)
        self.assertFalse(parse_level_text(edited)['warnings'])

    def test_edit_circle_and_guard_preserves_other_lines_and_comments(self):
        original = ('; header\r\n'
                    'event_add_entity: 0 enemy j_cruiser P id=old move=turn turn_rate=2 ; comment\r\n'
                    'event_add_entity3: 0 enemy zero FrPa01a f0 1\r\n')
        fields = dict(center_x='100', center_z='200', radius_x='500', radius_z='300', direction='negative')
        changed = edit_spawn(original, 2, 'carrier', '', 'circle', fields)
        changed = edit_spawn(changed, 3, '', 'carrier', 'none', {})
        self.assertTrue(changed.startswith('; header\r\n'))
        self.assertIn('radius_x=500 radius_z=500 direction=negative ; comment\r\n', changed)
        level = parse_level_text(changed)
        self.assertEqual(level['movements'][0]['id'], 'carrier')
        self.assertEqual(level['movements'][0]['radius_z'], 500)
        self.assertEqual(level['spawns'][1]['options']['requires_alive'], 'carrier')
        self.assertFalse(level['warnings'])

    def test_edit_validation_and_targeting(self):
        original = ('event_add_entity: 0 enemy cruiser p id=first\n'
                    'event_add_entity: 0 enemy cruiser p\n'
                    'event_add_entity3: 0 enemy zero FrPa01a f0 1\n')
        with self.assertRaises(ValueError):
            edit_spawn(original, 2, 'first', '', 'none', {})
        self.assertEqual(parse_level_text(edit_spawn(original, 3, 'plane', '', 'none', {}))['spawns'][2]['options']['id'], 'plane')
        with self.assertRaises(ValueError):
            edit_spawn(original, 2, '', '', 'ellipse', dict(center_x='0', center_z='0', radius_x='99', radius_z='200', direction='positive'))
        changed = edit_spawn(original, 2, 'second', 'first', 'turn', {'turn_rate': '-2'})
        spawns = parse_level_text(changed)['spawns']
        self.assertEqual(spawns[0]['options'], {'id': 'first'})
        self.assertEqual(spawns[1]['options']['turn_rate'], '-2')

    def test_level_from_game_and_direction(self):
        path = Path(__file__).resolve().parent / "examples/ellipse_test.dat"
        routes, warnings = read_ship_movements(path)
        self.assertEqual(warnings, [])
        self.assertEqual(len(routes), 1)
        route = routes[0]
        self.assertEqual((route["entity"], route["placement"]), ("j_cruiser", "ellipse_ship_start"))
        self.assertEqual((route["radius_x"], route["radius_z"]), (900, 400))
        points = ellipse_points(route)
        self.assertAlmostEqual(points[0][0], 900)
        self.assertGreater(points[1][1], 0)
        route["direction"] = "negative"
        self.assertLess(ellipse_points(route)[1][1], 0)

    def test_iwo_jima_turns(self):
        path = Path(__file__).resolve().parent / "examples/iwojima_turn_test.dat"
        routes, warnings = read_ship_movements(path)
        self.assertEqual(warnings, [])
        self.assertEqual(len(routes), 3)
        self.assertEqual([(r['faction'], r['placement'], r['turn_rate']) for r in routes], [
            ('enemy', 'L12_Lst_02', 2), ('friend', 'L12_Lst_01', 2),
            ('friend', 'L12_Cruiser_01', -2)])

    def test_invalid_options(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / "input.dat"
            path.write_text("event_add_entity: 0 friend cruiser P move=turn turn_rate=nan\n"
                            "event_add_entity: 0 friend cruiser P move=ellipse center_x=0 center_z=0 radius_x=0 radius_z=400 direction=positive\n")
            routes, warnings = read_ship_movements(path)
            self.assertEqual(routes, [])
            self.assertEqual(len(warnings), 2)

    def test_bonin_vanilla_spawns_and_aircraft_paths(self):
        import os
        game = os.environ.get('PG_GAME_DIR')
        if not game:
            self.skipTest('Set PG_GAME_DIR to test with the stock Bonin script.')
        path = Path(game) / 'Resource/data/area_bonin.dat'
        level = read_level_script(path)
        self.assertEqual(len(level['events']), 111)
        self.assertEqual(len(level['spawns']), 67)
        self.assertEqual(sum(s['is_aircraft_path'] for s in level['spawns']), 22)
        self.assertFalse(level['warnings'])
        self.assertTrue(any(s['entity'] == 'j_bunker_big' and s['placement'] == 'L03_j_P_bnkrBg'
                            for s in level['spawns']))

    def test_id_turn_carrier_condition_and_waits(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / 'area_test.dat'
            path.write_text('event_add_entity: 0 enemy j_cruiser pos id=east move=turn turn_rate=2\n'
                            'event_add_entity3: 0.25 enemy zero FrPa01a f0 1 requires_alive=east\n'
                            'event_clear_entity: 0 id:east 0\n'
                            'event_clear_entity: 0 enemy_ship 1\n')
            level = read_level_script(path)
            self.assertFalse(level['warnings'])
            self.assertEqual(len(level['spawns']), 2)
            self.assertEqual(level['movements'][0]['id'], 'east')
            self.assertEqual(level['movements'][0]['turn_rate'], 2)
            self.assertEqual(level['spawns'][1]['options']['requires_alive'], 'east')
            self.assertTrue(level['spawns'][1]['is_aircraft_path'])
            self.assertEqual([c['category'] for c in level['conditions']], ['id:east', 'enemy_ship'])

    def test_ellipse_id_and_guard_and_aircraft_id(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp) / 'area_test.dat'
            path.write_text('event_add_entity_gun: 0 friend ship P Cru_50 1 id=patrol requires_alive=carrier '
                            'move=ellipse center_x=0 center_z=0 radius_x=900 radius_z=400 direction=negative\n'
                            'event_add_entity3: 0.25 enemy zero FrPa01a f0 1 id=plane\n')
            level = read_level_script(path)
            self.assertEqual(len(level['movements']), 1)
            self.assertEqual(level['movements'][0]['id'], 'patrol')
            self.assertEqual(level['movements'][0]['requires_alive'], 'carrier')
            self.assertEqual(level['movements'][0]['direction'], 'negative')
            self.assertEqual(level['warnings'], [])
            self.assertEqual(level['spawns'][1]['options']['id'], 'plane')


if __name__ == "__main__":
    unittest.main()
