import unittest

from movement_paths import add_attached_gun, delete_level_spawn, edit_spawn, parse_level_text


class PlaneAttachmentTest(unittest.TestCase):
    def test_new_plane_id_and_attachment_preserve_script(self):
        source = ('; level\r\nevent_add_entity3: 0.25 friend air_p38 Path f0 1 ; plane\r\n'
                  'event_add_ammo: 0 0 500\r\nevent_end:\r\n')
        result, line = add_attached_gun(source, 2, 'Blg_155', '0', 'plane_1',
                                        'ellipse_observer', 'origin')
        self.assertEqual(line, 3)
        self.assertIn('f0 1 id=plane_1 ; plane\r\n', result)
        self.assertIn('friend ellipse_observer origin Blg_155 0 attach_to=plane_1 gun_type=50_cal', result)
        self.assertIn('event_add_ammo: 0 0 500\r\n', result)
        level = parse_level_text(result)
        self.assertFalse(level['warnings'])
        self.assertEqual(level['spawns'][1]['parent_line'], 2)
        with self.assertRaises(ValueError):
            delete_level_spawn(result, 2)

    def test_existing_id_and_second_gun(self):
        source = 'event_add_entity3: 0 friend air_p38 Path f0 1 id=wingman\n'
        result, _ = add_attached_gun(source, 1, 'Blg_155', '0', '', 'ellipse_observer', 'origin')
        result, _ = add_attached_gun(result, 1, 'Blg_155', '0', '', 'ellipse_observer', 'origin')
        level = parse_level_text(result)
        self.assertFalse(level['warnings'])
        self.assertEqual([s.get('parent_line') for s in level['spawns'][1:]], [1, 1])
        self.assertEqual(result.count('id=wingman'), 1)

    def test_validation_and_aircraft_id_edit(self):
        plane = 'event_add_entity3: 0 friend air_p38 Path f0 1\n'
        changed = edit_spawn(plane, 1, 'wingman', '', 'none', {})
        self.assertEqual(parse_level_text(changed)['spawns'][0]['options']['id'], 'wingman')
        with self.assertRaises(ValueError):
            add_attached_gun(plane.replace('friend', 'enemy'), 1, 'Blg_155', '0', 'x', 'ellipse_observer', 'origin')
        with self.assertRaises(ValueError):
            add_attached_gun(plane, 1, 'Blg_155', '0', 'x')
        with self.assertRaises(ValueError):
            add_attached_gun(changed + changed, 1, 'Blg_155', '0', '', 'ellipse_observer', 'origin')


if __name__ == '__main__':
    unittest.main()
