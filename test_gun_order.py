import unittest

from movement_paths import move_gun_order, GunOrderAmbiguous, parse_level_text


def gun(name, time='0', options=''):
    return f'event_add_entity_gun: {time} friend {name} P Blg_155 1{options}\n'


class GunOrderTests(unittest.TestCase):
    def test_twenty_positions_and_warning(self):
        level = parse_level_text(''.join(gun(f'g{i}') for i in range(20)))
        self.assertEqual([s['gun_order'] for s in level['spawns']], list(range(1, 21)))
        self.assertFalse(any('active slots' in w for w in level['warnings']))
        self.assertTrue(any('20 active slots' in w for w in parse_level_text(''.join(gun(f'g{i}') for i in range(21)))['warnings']))

    def test_swap_across_pages_and_remap_ammo(self):
        text = ''.join(gun(f'g{i}') for i in range(20))
        text += 'event_add_ammo: 0 9 50 ; first\n event_add_ammo: 0 10 80 # second\n'
        changed, selected = move_gun_order(text, 10, 1)
        spawns = parse_level_text(changed)['spawns']
        self.assertEqual(selected, 11)
        self.assertEqual((spawns[9]['entity'], spawns[10]['entity']), ('g10', 'g9'))
        self.assertIn('event_add_ammo: 0 10 50 ; first', changed)
        self.assertIn('event_add_ammo: 0 9 80 # second', changed)

    def test_reject_barrier_different_timing_or_conditional(self):
        for text in (gun('a')+'event_wait: 5\n'+gun('b'),
                     gun('a')+gun('b','1'),
                     gun('a',options=' requires_alive=guard')+gun('b')):
            with self.subTest(text=text), self.assertRaises(ValueError):
                move_gun_order(text, 1, 1)

    def test_reject_parent_after_child_and_early_ammo(self):
        text = gun('ship',options=' id=ship')+gun('turret',options=' attach_to=ship')
        with self.assertRaises(ValueError):
            move_gun_order(text, 1, 1)
        text = 'event_add_ammo: 0 0 30\n'+gun('a')+gun('b')
        with self.assertRaises(ValueError):
            move_gun_order(text, 2, 1)

    def test_ambiguous_reorder_keeps_ammo_unchanged(self):
        text = gun('a')+'event_wait: 5\n'+gun('b','5')+'event_add_ammo: 0 0 30\n'
        with self.assertRaises(GunOrderAmbiguous):
            move_gun_order(text, 1, 1)
        changed, selected = move_gun_order(text, 1, 1, allow_ambiguous=True)
        self.assertEqual(selected, 3)
        self.assertEqual([s['entity'] for s in parse_level_text(changed)['spawns']], ['b', 'a'])
        self.assertIn('event_add_ammo: 0 0 30', changed)
        with self.assertRaises(ValueError):
            move_gun_order(gun('ship', options=' id=ship') + gun('turret', options=' attach_to=ship'), 1, 1, allow_ambiguous=True)

    def test_preserves_mixed_line_endings_and_final_newline(self):
        text = gun('a').replace('\n', '\r\n')+gun('b').rstrip('\n')
        changed, selected = move_gun_order(text, 1, 1)
        self.assertEqual(selected, 2)
        self.assertTrue(changed.startswith(gun('b').replace('\n', '\r\n')))
        self.assertTrue(changed.endswith('Blg_155 1'))
        self.assertEqual(len(parse_level_text(changed)['spawns']), 2)


if __name__ == '__main__':
    unittest.main()
