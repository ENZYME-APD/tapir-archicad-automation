"""Checks the one-way (dead end) distance of Escape Travel Distances
(marketplace/escape-travel-distances) without Archicad.

Needs shapely and numpy (the script's own packages) and tkinter. Run:
python archicad-addon/Test/test_escape_travel_distances.py
"""

import importlib.util
import math
import os
import sys
import unittest

REPO_ROOT = os.path.dirname (os.path.dirname (os.path.dirname (os.path.abspath (__file__))))
sys.path.insert (0, os.path.join (REPO_ROOT, 'builtin-scripts'))

try:
    from shapely.geometry import box
except ImportError:
    raise unittest.SkipTest ('shapely is not installed')

_spec = importlib.util.spec_from_file_location (
    'escape_travel_distances', os.path.join (REPO_ROOT, 'marketplace', 'escape-travel-distances', 'EscapeTravelDistances.py'))
escape = importlib.util.module_from_spec (_spec)
_spec.loader.exec_module (escape)

CORRIDOR = box (-15, 0, 15, 2)
BOTH_ENDS = [('A', box (-15, 0, -14.9, 2)), ('B', box (14.9, 0, 15, 2))]


def one_way (free, exits, point):
    router = escape.Router (free, exits)
    best = router.route (point)
    return router.one_way (point, best), best[0]


class TestOneWayDistance (unittest.TestCase):

    def test_dead_end_off_a_corridor_with_an_exit_at_each_end (self):
        for width in (1.2, 1.5, 2.0):
            for depth in (5, 10, 20):
                free = CORRIDOR.union (box (-width / 2, 2, width / 2, 2 + depth))
                for x in (0.0, width / 2 - 0.1):
                    with self.subTest (width = width, depth = depth, x = x):
                        distance, _ = one_way (free, BOTH_ENDS, (x, 1.9 + depth))
                        self.assertGreaterEqual (distance, depth - 0.1 - 1e-6)
                        self.assertLess (distance, depth + 0.4)

    def test_dead_end_with_a_bend (self):
        # 10 m along the top, then 8 m down to the corridor
        free = CORRIDOR.union (box (-0.75, 2, 0.75, 11.5)).union (box (-0.75, 10, 10, 11.5))
        distance, _ = one_way (free, BOTH_ENDS, (9.9, 10.75))
        self.assertGreater (distance, 17.0)
        self.assertLess (distance, 19.0)

    def test_room_with_one_door (self):
        free = CORRIDOR.union (box (-2, 2.2, 2, 8)).union (box (-0.45, 2, 0.45, 2.2))
        distance, _ = one_way (free, BOTH_ENDS, (-1.9, 7.9))
        self.assertGreater (distance, 5.8)
        self.assertLess (distance, 6.3)

    def test_choice_from_the_start (self):
        self.assertEqual (one_way (CORRIDOR, BOTH_ENDS, (1.0, 1.0))[0], 0.0)

    def test_one_exit_is_the_whole_route (self):
        distance, length = one_way (CORRIDOR, BOTH_ENDS[:1], (1.0, 1.0))
        self.assertAlmostEqual (distance, length)

    def test_exits_the_same_way (self):
        exits = [('A', box (14.9, 0, 15, 0.9)), ('B', box (14.9, 1.1, 15, 2))]
        distance, length = one_way (CORRIDOR, exits, (-14.0, 1.0))
        self.assertAlmostEqual (distance, length, places = 2)

    def test_a_wall_between_the_routes_parts_them (self):
        # two corridors side by side: the routes keep the same direction but not each other
        free = box (0, 0, 2, 4).union (box (2, 0, 20, 1.9)).union (box (2, 2.1, 20, 4))
        exits = [('A', box (19.9, 0, 20, 1.9)), ('B', box (19.9, 2.1, 20, 4))]
        distance, _ = one_way (free, exits, (0.1, 2.0))
        self.assertLess (distance, 3.0)

    def test_routes_that_meet_again_are_together_up_to_there (self):
        first = [(0, 0), (-3, 4), (0, 8), (-5, 8)]
        second = [(0, 0), (3, 4), (0, 8), (5, 8)]
        self.assertAlmostEqual (escape.parting_distance (first, second, lambda a, b: True), 10.0)

    def test_parting_angle (self):
        def route (degrees):
            return [(0, 0), (10 * math.cos (math.radians (degrees)), 10 * math.sin (math.radians (degrees)))]
        self.assertAlmostEqual (escape.parting_distance (route (0), route (44), lambda a, b: True), 10.0)
        self.assertEqual (escape.parting_distance (route (0), route (45), lambda a, b: True), 0.0)


if __name__ == '__main__':
    unittest.main ()
