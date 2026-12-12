import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

from scene3d import SceneAssets, entity_catalog, make_scene


class SceneAssetTests(unittest.TestCase):
    def test_route_only_preview_reuses_terrain_and_omits_assets(self):
        class Heightmap:
            shape = (2, 2)

            def ravel(self):
                return (0, 1, 2, 3)

        with tempfile.TemporaryDirectory() as directory, patch('scene3d.terrain_mesh') as terrain:
            terrain.return_value = {'vertices': 'ground', 'indices': '', 'texture': None}
            assets = SceneAssets(Path(directory), Heightmap(), (-50, 50, -50, 50), 4)
            first = assets.delta(())
            self.assertIn('ground', first['meshes'])
            self.assertIn('height', first)
            routes = [{'aircraft': True, 'path': 2, 'points': [(0, 80, 0), (40, 70, 0)]}]
            scene = make_scene('Level', assets, [], routes, 0)
            update = assets.delta(first['asset_cursor'])
            self.assertEqual(scene['routes'], routes)
            self.assertEqual(update['meshes'], {})
            self.assertEqual(update['textures'], {})
            self.assertNotIn('height', update)
            terrain.assert_called_once()

    def test_cursor_sends_new_assets_and_recovers_after_epoch_change(self):
        with tempfile.TemporaryDirectory() as directory:
            data = Path(directory)
            assets = SceneAssets(data, None, (-50, 50, -50, 50), 2)
            cursor = assets.delta(())['asset_cursor']
            assets.models.geometry['model'] = {'texture': 'model.bmp'}
            assets.models.textures['model.bmp'] = 'texture'
            update = assets.delta(cursor)
            self.assertEqual(set(update['meshes']), {'model'})
            self.assertEqual(set(update['textures']), {'model.bmp'})

            replacement = SceneAssets(data, None, (-100, 100, -100, 100), 3)
            updated = replacement.delta(update['asset_cursor'])
            self.assertEqual(set(updated['meshes']), {'sea'})
            self.assertIn('height', updated)
            self.assertIsNone(updated['height'])

    def test_entity_suggestions_use_entity_type_and_include_friendly_scenery(self):
        with tempfile.TemporaryDirectory() as directory:
            data = Path(directory)
            (data / 'friend.dat').write_text('''
struct friend = { string name = "fleet_indianapolis"; string type = "ENT_TYPE_FRIEND_SHIP"; };
struct friend = { string name = "island"; string type = "ENT_TYPE_WORLD"; };
''')
            (data / 'enemy.dat').write_text('''
struct enemy = { string name = "fleet_yamato"; string type = "ENT_TYPE_ENEMY_SHIP"; };
struct enemy = { string name = "air_p38"; string type = "ENT_TYPE_FRIEND_PLANE"; };
''')
            self.assertEqual(entity_catalog(data), {
                'friend': ['air_p38', 'fleet_indianapolis', 'island'],
                'enemy': ['fleet_yamato'],
            })
