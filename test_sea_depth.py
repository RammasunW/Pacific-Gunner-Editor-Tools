import unittest
from sea_depth import coastal_water_heights, WATER


class SeaDepthTest(unittest.TestCase):
    def test_slope_and_open_water(self):
        # A vertical shoreline; coastal water starts at -50 and smoothly
        # reaches -400 three 500-unit samples later.
        width, height = 7, 3
        grid = [10 if x == 0 else WATER for y in range(height) for x in range(width)]
        result = coastal_water_heights(grid, width, height, (0, width, 0, height), 500)
        self.assertNotIn(width, result)
        self.assertEqual(result[width+1], -50)
        self.assertGreater(result[width+2], result[width+3])
        self.assertEqual(result[width+4], -400)
        self.assertEqual(result[width+6], -400)

    def test_external_shore_and_all_water(self):
        grid = [5, WATER, WATER, WATER, WATER]
        result = coastal_water_heights(grid, 5, 1, (2, 5, 0, 1), 500)
        self.assertGreater(result[2], -400)
        self.assertEqual(result[4], -400)
        self.assertEqual(set(coastal_water_heights([WATER]*4, 2, 2, (0, 2, 0, 2), 500).values()), {-400})


if __name__ == '__main__':
    unittest.main()
