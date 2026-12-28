"""Tests the grid, the statistics and the Radiance scene of the marketplace script Daylight Factor
Heatmap (#2301), without Archicad or Radiance.

The script's geometry functions do not talk to Archicad or run Radiance; this loads the script from
marketplace/daylight-factor-heatmap/ (its window and Radiance calls only run from main () and
find_radiance ()) and checks the grid cells in rectangular, L-shaped, holed, moved and rotated
zones, the wall band, the statistics, the colour scale, the sky's normalisation and the faces,
glass panes and materials of the scene, and the GDL heatmap object: the cells written into its
string parameters and read back, its placement and label, the pens chosen for the colour bands,
and that its scripts only use its own parameters. Lengths are in metres.

Standard library only. Run: python archicad-addon/Test/test_daylight_factor_heatmap.py
"""

import importlib.util
import math
import os
import re
import unittest

TEST_DIR = os.path.dirname (os.path.abspath (__file__))
REPO_ROOT = os.path.dirname (os.path.dirname (TEST_DIR))
SCRIPT = os.path.join (REPO_ROOT, 'marketplace', 'daylight-factor-heatmap', 'DaylightFactorHeatmap.py')

spec = importlib.util.spec_from_file_location ('daylight_factor_heatmap', SCRIPT)
script = importlib.util.module_from_spec (spec)
spec.loader.exec_module (script)


def rectangle (x0, y0, x1, y1):
    return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def transform (points, angle, dx, dy):
    c, s = math.cos (angle), math.sin (angle)
    return [(x * c - y * s + dx, x * s + y * c + dy) for x, y in points]


def box_body (x0, y0, z0, x1, y1, z1, surface = None):
    """ A box as Get3DGeometryOfElements gives it: 8 vertices, 6 faces counterclockwise seen from outside. """
    vertices = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0),
                (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
    faces = [[0, 3, 2, 1], [4, 5, 6, 7], [0, 1, 5, 4], [1, 2, 6, 5], [2, 3, 7, 6], [3, 0, 4, 7]]
    polygons = []
    for ids in faces:
        polygon = {'vertexIds': ids}
        if surface:
            polygon['surfaceId'] = {'guid': surface}
        polygons.append (polygon)
    return {'vertices': [{'x': x, 'y': y, 'z': z} for x, y, z in vertices], 'polygons': polygons}


class TestGrid (unittest.TestCase):

    def test_rectangle_is_covered_by_whole_cells (self):
        cells = script.grid_cells (rectangle (0, 0, 4, 3), [], 0.5, 0.0)
        self.assertEqual (len (cells), 8 * 6)
        for cell in cells:
            self.assertTrue (0 < cell['x'] < 4 and 0 < cell['y'] < 3)
            self.assertFalse (cell['inBand'])
        self.assertAlmostEqual (min (c['x'] for c in cells), 0.25)

    def test_wall_band (self):
        cells = script.grid_cells (rectangle (0, 0, 4, 3), [], 0.5, 0.5)
        inner = [c for c in cells if not c['inBand']]
        # centres at least 0.5 from the edge: x in 0.75..3.25 (6), y in 0.75..2.25 (4)
        self.assertEqual (len (inner), 6 * 4)
        for cell in inner:
            self.assertTrue (0.5 <= cell['x'] <= 3.5 and 0.5 <= cell['y'] <= 2.5)

    def test_l_shaped_zone (self):
        outline = [(0, 0), (4, 0), (4, 2), (2, 2), (2, 4), (0, 4)]
        cells = script.grid_cells (outline, [], 1.0, 0.0)
        self.assertEqual (len (cells), 12)
        self.assertFalse (any (c['x'] > 2 and c['y'] > 2 for c in cells))

    def test_hole_has_no_cells (self):
        cells = script.grid_cells (rectangle (0, 0, 4, 4), [rectangle (1, 1, 3, 3)], 1.0, 0.0)
        self.assertEqual (len (cells), 12)
        self.assertFalse (any (1 < c['x'] < 3 and 1 < c['y'] < 3 for c in cells))

    def test_clockwise_outline_gives_the_same_cells (self):
        cells = script.grid_cells (list (reversed (rectangle (0, 0, 4, 3))), [], 0.5, 0.5)
        self.assertEqual (len (cells), 48)
        self.assertEqual (sum (1 for c in cells if not c['inBand']), 24)

    def test_moved_and_rotated_zone_gets_the_same_cells (self):
        outline = [(0, 0), (5, 0), (5, 2), (3, 2), (3, 3.7), (0, 3.7)]
        reference = script.grid_cells (outline, [], 0.5, 0.5)
        angle, dx, dy = math.radians (33), 120.0, -45.5
        moved = script.grid_cells (transform (outline, angle, dx, dy), [], 0.5, 0.5)
        self.assertEqual (len (moved), len (reference))
        back = {(c['i'], c['j']): c for c in moved}
        for cell in reference:
            other = back[(cell['i'], cell['j'])]
            x, y = transform ([(cell['x'], cell['y'])], angle, dx, dy)[0]
            self.assertAlmostEqual (other['x'], x, places = 6)
            self.assertAlmostEqual (other['y'], y, places = 6)
            self.assertEqual (other['inBand'], cell['inBand'])

    def test_closing_point_is_dropped (self):
        ring = script.read_ring ([{'x': 0, 'y': 0}, {'x': 1, 'y': 0}, {'x': 1, 'y': 1}, {'x': 0, 'y': 0}])
        self.assertEqual (ring, [(0.0, 0.0), (1.0, 0.0), (1.0, 1.0)])


class TestStatistics (unittest.TestCase):

    def test_average_median_share (self):
        stats = script.zone_statistics ([1.0, 2.0, 3.0, 6.0], [False] * 4, 2.0, True)
        self.assertAlmostEqual (stats['average'], 3.0)
        self.assertAlmostEqual (stats['median'], 2.5)
        self.assertAlmostEqual (stats['share'], 0.75)
        self.assertTrue (script.passes (stats, 0.5))
        self.assertFalse (script.passes (stats, 0.8))

    def test_band_cells_are_left_out (self):
        stats = script.zone_statistics ([10.0, 1.0, 1.0], [True, False, False], 2.0, True)
        self.assertEqual (stats['cells'], 2)
        self.assertAlmostEqual (stats['share'], 0.0)
        stats = script.zone_statistics ([10.0, 1.0, 1.0], [True, False, False], 2.0, False)
        self.assertEqual (stats['cells'], 3)

    def test_zone_smaller_than_the_band (self):
        stats = script.zone_statistics ([1.0, 3.0], [True, True], 2.0, True)
        self.assertTrue (stats['bandIgnored'])
        self.assertEqual (stats['cells'], 2)

    def test_no_cells (self):
        self.assertIsNone (script.zone_statistics ([], [], 2.0, True))
        self.assertFalse (script.passes (None, 0.5))

    def test_scale_is_sequential_and_lighter_upwards (self):
        def lightness (rgb):
            return 0.2126 * rgb[0] + 0.7152 * rgb[1] + 0.0722 * rgb[2]
        values = [script.scale_color (v / 10, 5.0) for v in range (0, 61)]
        for a, b in zip (values, values[1:]):
            self.assertLessEqual (lightness (a), lightness (b) + 1e-9)
        self.assertEqual (script.scale_color (9.0, 5.0), script.scale_color (5.0, 5.0))


class TestRadianceInputs (unittest.TestCase):

    def test_sky_gives_the_horizontal_illuminance (self):
        # integrate the sky's brightness function over the upper hemisphere on a horizontal plane
        horizontal = script.SKY_HORIZONTAL_LUX / script.LUMINOUS_EFFICACY
        zenith = horizontal * 9 / (7 * math.pi)
        steps, total = 2000, 0.0
        for k in range (steps):
            altitude = (k + 0.5) / steps * math.pi / 2
            s = math.sin (altitude)
            total += zenith * (1 + 2 * s) / 3 * s * 2 * math.pi * math.cos (altitude) * (math.pi / 2 / steps)
        self.assertAlmostEqual (total, horizontal, places = 6)
        self.assertIn (f'{zenith:.6f}', script.sky_text (0.2))
        lux = total * script.LUMINOUS_EFFICACY
        self.assertAlmostEqual (script.illuminance_to_df (total, total, total), 100.0 * lux / script.SKY_HORIZONTAL_LUX)
        # This sum is not exactly the integral: the midpoint rule with step h misses it by h² / 24 times the
        # change of the integrand's slope, here a relative h² / 7 (8.8e-8). Only that much is allowed, plus 1 %.
        midpoint_error = 100.0 * (math.pi / 2 / steps) ** 2 / 7
        self.assertAlmostEqual (script.illuminance_to_df (total, total, total), 100.0, delta = 1.01 * midpoint_error)

    def test_glass_transmissivity (self):
        self.assertAlmostEqual (script.glass_transmissivity (0.7), 0.7 * 1.0895, places = 3)
        self.assertEqual (script.glass_transmissivity (0.0), 0.0)

    def test_face_with_hole_is_one_loop_with_a_seam (self):
        outer = [(0, 0, 0), (4, 0, 0), (4, 4, 0), (0, 4, 0)]
        hole = [(1, 1, 0), (3, 1, 0), (3, 3, 0), (1, 3, 0)]   # same orientation: must be reversed
        loop = script.face_loop (outer, [hole])
        self.assertEqual (len (loop), 4 + 4 + 2)
        area = math.sqrt (script.dot (script.newell (loop), script.newell (loop))) / 2
        self.assertAlmostEqual (area, 16 - 4)

    def test_body_faces (self):
        faces = script.body_faces (box_body (0, 0, 0, 2, 3, 4))
        self.assertEqual (len (faces), 6)
        up = [f for f in faces if f['normal'][2] > 0.9]
        self.assertEqual (len (up), 1)
        self.assertAlmostEqual (up[0]['area'], 6.0)

    def test_one_pane_keeps_one_side (self):
        faces = script.body_faces (box_body (0, 0, 0, 1.2, 0.006, 1.5, 'g'))
        counts = script.pane_counts (faces)
        large = [k for k, f in enumerate (faces) if f['area'] > 1.0]
        self.assertEqual (sorted (counts[k] for k in large), [0, 1])

    def test_double_glazing_counts_two_panes (self):
        faces = (script.body_faces (box_body (0, 0, 0, 1.2, 0.004, 1.5, 'g'))
                 + script.body_faces (box_body (0, 0.020, 0, 1.2, 0.024, 1.5, 'g')))
        counts = script.pane_counts (faces)
        large = [counts[k] for k, f in enumerate (faces) if f['area'] > 1.0]
        self.assertEqual (sorted (large), [0, 0, 2, 2])

    def large_counts (self, *panes, turn = 0.0):
        """ pane_counts of the large faces of glass boxes (x0, x1, y0, y1), 1.5 m high, turned about the
        origin, as sorted lists per box. """
        counts = []
        faces = []
        for x0, x1, y0, y1 in panes:
            body = box_body (x0, y0, 0.0, x1, y1, 1.5, 'g')
            for v in body['vertices']:
                v['x'], v['y'] = transform ([(v['x'], v['y'])], turn, 3.0, -2.0)[0]
            faces += script.body_faces (body)
        result = script.pane_counts (faces)
        for k in range (len (panes)):
            counts.append (sorted (result[6 * k + n] for n in range (6) if faces[6 * k + n]['area'] > 0.5))
        return counts

    def test_sliding_sashes_are_not_double_glazing (self):
        for turn in (0.0, 0.6):
            with self.subTest (turn = turn):
                # two sashes on tracks 5 cm apart, meeting in the middle, also with the glass 3 cm past each other
                self.assertEqual (self.large_counts ((0, 1, 0, 0.006), (1, 2, 0.05, 0.056), turn = turn), [[0, 1], [0, 1]])
                self.assertEqual (self.large_counts ((0, 1.03, 0, 0.006), (1, 2, 0.05, 0.056), turn = turn), [[0, 1], [0, 1]])
                # three sashes on three tracks
                self.assertEqual (self.large_counts ((0, 1, 0, 0.006), (1, 2, 0.04, 0.046), (2, 3, 0.08, 0.086), turn = turn),
                                  [[0, 1], [0, 1], [0, 1]])

    def test_double_glazed_sliding_sashes_have_two_panes_each (self):
        for turn in (0.0, 0.6):
            with self.subTest (turn = turn):
                self.assertEqual (self.large_counts ((0, 1, 0, 0.004), (0, 1, 0.02, 0.024),
                                                     (1, 2, 0.05, 0.054), (1, 2, 0.07, 0.074), turn = turn), [[0, 2]] * 4)

    def test_double_glazing_with_one_side_divided (self):
        # one large pane outside, two halves behind it: two panes wherever the light passes
        self.assertEqual (self.large_counts ((0, 2, 0, 0.004), (0, 0.98, 0.02, 0.024), (1.02, 2, 0.02, 0.024)), [[0, 2]] * 3)

    def test_panes_far_apart_are_not_joined_by_a_sash_between_them (self):
        self.assertEqual (self.large_counts ((0, 1, 0, 0.004), (1, 2, 0.08, 0.084), (0, 1, 0.16, 0.164)), [[0, 1]] * 3)

    def test_scene_materials (self):
        zone = {'outline': rectangle (0, 0, 4, 4), 'holes': [], 'z': 0.0, 'height': 2.7}
        elements = [
            {'type': 'Slab', 'guid': 'floor', 'box': {'xMin': 0, 'xMax': 4, 'yMin': 0, 'yMax': 4, 'zMin': -0.3, 'zMax': 0},
             'bodies': [box_body (0, 0, -0.3, 4, 4, 0)]},
            {'type': 'Window', 'guid': 'win', 'box': {'xMin': 1, 'xMax': 2, 'yMin': 0, 'yMax': 0.01, 'zMin': 1, 'zMax': 2},
             'bodies': [box_body (1, 0, 1, 2, 0.006, 2, 'GLASSGUID')]},
            {'type': 'Window', 'guid': 'blind', 'box': {'xMin': 3, 'xMax': 3.5, 'yMin': 0, 'yMax': 0.01, 'zMin': 1, 'zMax': 2},
             'bodies': [box_body (3, 0, 1, 3.5, 0.006, 2, 'woodguid')]},
            {'type': 'Wall', 'guid': 'far', 'box': {'xMin': 30, 'xMax': 31, 'yMin': 0, 'yMax': 5, 'zMin': 0, 'zMax': 9},
             'bodies': [box_body (30, 0, 0, 31, 5, 9)]},
        ]
        text, report = script.build_scene (elements, [zone], {'glassguid': 'Glass - Clear', 'woodguid': 'Wood'},
                                           ['glass'])
        self.assertIn ('df_floor polygon', text)
        self.assertIn ('df_ceiling polygon', text)
        self.assertIn ('df_glass_1 polygon', text)
        self.assertIn ('df_outside polygon', text)
        self.assertEqual (report['openingsWithoutGlass'], ['blind'])
        self.assertEqual (report['panes'], {1})
        materials = script.materials_text ({'wallReflectance': 0.5, 'floorReflectance': 0.2, 'ceilingReflectance': 0.7,
                                            'outsideReflectance': 0.2, 'glassTransmittance': 0.7}, report['panes'])
        for name in ('df_wall', 'df_floor', 'df_ceiling', 'df_outside', 'df_glass_1'):
            self.assertIn (name, materials)

    def test_rtrace_output (self):
        values = script.parse_rtrace_output ('0.1\t0.1\t0.1\n\n0\t0\t0\n')
        self.assertEqual (len (values), 2)
        self.assertAlmostEqual (values[0], 100.0 * 179 * 0.1 / script.SKY_HORIZONTAL_LUX)
        self.assertEqual (values[1], 0.0)

    def test_radiance_options (self):
        self.assertEqual (script.check_radiance_parameters ('-ab 5 -aa 0.1'), ['-ab', '5', '-aa', '0.1'])
        for wrong in ('-ab 5 -I+', '-h', '-ab five', '-oov'):
            with self.assertRaises (ValueError):
                script.check_radiance_parameters (wrong)


class TestHeatmapObject (unittest.TestCase):

    def l_zone (self):
        outline = [(0, 0), (6, 0), (6, 2), (2, 2), (2, 5), (0, 5)]
        return {'guid': 'ABC-1', 'number': '1', 'name': 'Living', 'outline': outline, 'holes': [], 'z': 0.0}

    def test_cells_survive_the_encoding (self):
        zone = self.l_zone ()
        cells = script.grid_cells (zone['outline'], [], 0.5, 0.0)
        values = [0.03 * k for k in range (len (cells))]
        encoded = script.encode_cells (cells, values)
        self.assertEqual (len (encoded['chunks']), script.CHUNK_COUNT)
        self.assertTrue (all (len (chunk) <= script.CHUNK_LENGTH and len (chunk) % 2 == 0 for chunk in encoded['chunks']))
        decoded = script.decode_cells (encoded)
        self.assertEqual (set (decoded), {(c['i'], c['j']) for c in cells})
        for cell, value in zip (cells, values):
            self.assertAlmostEqual (decoded[(cell['i'], cell['j'])], value, delta = script.CELL_STEP / 2 + 1e-9)

    def test_negative_columns_and_rows (self):
        cells = [{'i': -3, 'j': -1}, {'i': -2, 'j': 0}]
        encoded = script.encode_cells (cells, [1.0, 2.5])
        self.assertEqual ((encoded['i0'], encoded['j0'], encoded['nI'], encoded['nJ']), (-3, -1, 2, 2))
        decoded = script.decode_cells (encoded)
        self.assertEqual (set (decoded), {(-3, -1), (-2, 0)})
        self.assertAlmostEqual (decoded[(-3, -1)], 1.0)
        self.assertAlmostEqual (decoded[(-2, 0)], 2.5)

    def test_values_are_clamped (self):
        self.assertEqual (script.encode_value (-1), '00')
        self.assertEqual (script.encode_value (1000), 'ZZ')

    def test_too_large_zone (self):
        cells = [{'i': 0, 'j': 0}, {'i': script.MAX_SLOTS, 'j': 0}]
        self.assertIsNone (script.encode_cells (cells, [1.0, 1.0]))
        self.assertIsNone (script.encode_cells ([], []))

    def test_bands (self):
        self.assertEqual (script.band_of (0, 5), 0)
        self.assertEqual (script.band_of (4.99, 5), script.HEATMAP_BANDS - 1)
        self.assertEqual (script.band_of (50, 5), script.HEATMAP_BANDS - 1)
        self.assertEqual (script.band_of (2.5, 5), script.HEATMAP_BANDS // 2)
        colors = script.band_colors ()
        self.assertEqual (len (colors), script.HEATMAP_BANDS)
        # sequential: each band is lighter than the one before
        lightness = [0.299 * r + 0.587 * g + 0.114 * b for r, g, b in colors]
        self.assertEqual (lightness, sorted (lightness))

    @staticmethod
    def pen_list (*colors):
        return [{'index': i, 'color': dict (zip (('red', 'green', 'blue'), (v / 255 for v in rgb)))}
                for i, rgb in enumerate (colors, 1)]

    def test_nearest_pen (self):
        pens = self.pen_list ((0, 0, 0), (255, 255, 0), (76, 0, 89), (255, 255, 255)) + [{'error': {'code': 1, 'message': 'x'}}]
        self.assertEqual ([script.nearest_pen (c, pens) for c in ((255, 240, 30), (68, 1, 84), (5, 5, 5), (250, 250, 250))], [2, 3, 1, 4])
        self.assertIsNone (script.nearest_pen ((0, 0, 0), []))
        # a dark blue takes a blue pen, not the brown one of Archicad's pen table
        self.assertEqual (script.nearest_pen ((59, 82, 139), self.pen_list ((88, 57, 54), (0, 64, 128))), 2)

    def test_scale_pens (self):
        """ Every band has a pen of its own look: with shared ones the steps of the legend looked unequal. """
        colors = script.band_colors ()
        # pens of Archicad 30's pen table near the scale, some of them twice, and a grey
        archicad = self.pen_list ((128, 0, 128), (0, 64, 128), (0, 64, 128), (84, 104, 158), (0, 119, 176), (127, 127, 127),
                                  (0, 128, 128), (61, 173, 153), (104, 179, 83), (104, 179, 83), (65, 195, 65), (0, 187, 94),
                                  (150, 225, 150), (236, 226, 0), (220, 210, 20), (0, 0, 0), (255, 255, 255))
        looks = {p['index']: tuple (p['color'].values ()) for p in archicad}
        chosen = script.scale_pens (colors, archicad)
        self.assertEqual (len (chosen), script.HEATMAP_BANDS)
        self.assertEqual (len ({looks[i] for i in chosen}), script.HEATMAP_BANDS)
        self.assertNotIn (6, chosen)
        # a table that has the exact colours gives them; one with a single pen still gives a pen per band
        self.assertEqual (script.scale_pens (colors, self.pen_list (*reversed (colors))), list (range (script.HEATMAP_BANDS, 0, -1)))
        self.assertEqual (script.scale_pens (colors, self.pen_list ((0, 0, 0))), [1] * script.HEATMAP_BANDS)
        self.assertEqual (script.scale_pens (colors, []), [])

    def test_placement_follows_the_grid (self):
        zone = self.l_zone ()
        zone['outline'] = transform (zone['outline'], 0.7, 10, -4)
        x, y, angle = script.heatmap_placement (zone)
        (ox, oy), (ux, uy) = script.grid_frame (zone['outline'])
        self.assertAlmostEqual (x, ox)
        self.assertAlmostEqual (y, oy)
        self.assertAlmostEqual (math.cos (angle), ux)
        self.assertAlmostEqual (math.sin (angle), uy)
        # the object draws cell (i, j) at ((i + 0.5) size, (j + 0.5) size) in its own coordinates
        cells = script.grid_cells (zone['outline'], [], 0.5, 0.0)
        for cell in cells[:5]:
            lx, ly = (cell['i'] + 0.5) * 0.5, (cell['j'] + 0.5) * 0.5
            self.assertAlmostEqual (x + lx * math.cos (angle) - ly * math.sin (angle), cell['x'])
            self.assertAlmostEqual (y + lx * math.sin (angle) + ly * math.cos (angle), cell['y'])

    def test_label_inside_an_l_shaped_zone (self):
        zone = self.l_zone ()
        cells = script.grid_cells (zone['outline'], [], 0.5, 0.0)
        lx, ly = script.label_point (zone, cells, 0.5)
        self.assertIn ((round (lx / 0.5 - 0.5), round (ly / 0.5 - 0.5)), {(c['i'], c['j']) for c in cells})

    def test_library_part_and_values_agree (self):
        definitions = script.heatmap_part_parameters ()
        names = [d['name'] for d in definitions]
        self.assertEqual (len (names), len ({n.lower () for n in names}))
        self.assertTrue (all (len (n) <= 31 for n in names))
        for d in definitions:
            self.assertIn (d['type'], ('Integer', 'Length', 'RealNumber', 'String', 'PenColor', 'FillPattern'))
        zone = self.l_zone ()
        cells = script.grid_cells (zone['outline'], [], 0.5, 0.0)
        values = [1.0] * len (cells)
        stats = script.zone_statistics (values, [False] * len (cells), 2.0, False)
        result = {'zone': zone, 'cells': cells, 'values': values, 'stats': stats}
        settings = {'gridSize': 0.5, 'workPlane': 0.85, 'scaleMax': 5.0, 'targetDf': 2.0, 'targetShare': 0.5}
        pens = list (range (1, script.HEATMAP_BANDS + 1))
        written = script.heatmap_values (result, settings, script.encode_cells (cells, values), pens, 7,
                                         {'showLegend': True, 'show3D': False, 'markBelow': True}, 19)
        # whether the label shows, its pen and its text size stay as the user set them in the object
        self.assertEqual (set (names) - {w['name'] for w in written}, {'dfhShowLabel', 'dfhTextPen', 'dfhTextSize'})
        self.assertEqual (next (d['value'] for d in definitions if d['name'] == 'dfhShowLabel'), 1)
        self.assertLessEqual ({w['name'] for w in written}, set (names))
        by_name = {w['name']: w['value'] for w in written}
        self.assertEqual (by_name['dfhZoneGuid'], 'abc-1')
        self.assertEqual (by_name['dfhPasses'], 0)
        self.assertTrue (all (len (by_name[f'dfhC{k + 1}']) <= script.CHUNK_LENGTH for k in range (script.CHUNK_COUNT)))

    def test_materials_have_the_values_of_their_type (self):
        import re
        lines = re.findall (r'^DEFINE MATERIAL "[^"]+" (.+)$', script.heatmap_script_3d (), re.M)
        self.assertEqual (len (lines), script.HEATMAP_BANDS)
        for line in lines:
            kind, *values = [float (v) for v in line.split (',')[0].split () + line.split (',')[1:]]
            self.assertEqual (kind, 2)              # matte: the colour alone
            self.assertEqual (len (values), 3)
            self.assertTrue (all (0 <= v <= 1 for v in values))

    def test_heatmaps_are_not_obstructions (self):
        class Refused (Exception):
            pass

        def item (guid, element_type = 'Object'):
            return {'elementId': {'guid': guid}, 'type': element_type, 'box': {}}

        def run (command, parameters):
            guids = [e['elementId']['guid'] for e in parameters['elements']]
            self.assertTrue (all (set (e) == {'elementId'} for e in parameters['elements']))
            if command == 'GetDetailsOfElements':
                if not knows_the_part:
                    raise Refused ()
                return {'detailsOfElements': [{'type': 'Object', 'libraryPartUnId': '{AAAA-1}-{2}' if g == 'map' else '{BBBB}-{3}'}
                                              for g in guids]}
            return {'gdlParametersOfElements': [
                {'parameters': [{'name': 'dfhZoneGuid', 'value': 'ZONE-1'}] if g == 'map' else [{'name': 'A', 'value': 1.0}]}
                for g in guids]}

        elements = [item ('wall', 'Wall'), item ('chair'), item ('map'), item ('table')]
        for knows_the_part in (True, False):
            with self.subTest (knows_the_part = knows_the_part):
                kept = script.without_heatmaps (elements, {'guid': '{aaaa-1}'}, run, Refused)
                self.assertEqual ([e['elementId']['guid'] for e in kept], ['wall', 'chair', 'table'])
        self.assertEqual (script.heatmap_zones ([{'elementId': {'guid': 'map'}}], run), [({'elementId': {'guid': 'map'}}, 'zone-1')])

    def test_str_lengths_hold_the_decimals (self):
        """ Archicad draws nothing at all of a script with STR (x, 1, 2): the length must hold the decimals. """
        calls = re.findall (r'\bSTR \([^,()]+, (\d+), (\d+)\)', script.heatmap_script_2d () + script.heatmap_script_3d ())
        self.assertGreater (len (calls), 5)
        for length, decimals in calls:
            self.assertGreaterEqual (int (length), int (decimals) + 2 if int (decimals) else 1)

    def test_scripts_use_only_the_parameters (self):
        import re
        names = {d['name'].lower () for d in script.heatmap_part_parameters ()}
        part = script.heatmap_library_part ({'parentName': 'General GDL Object'})
        for key in ('script2D', 'script3D', 'parameterScript'):
            used = {n.lower () for n in re.findall (r'\bdfh[A-Za-z0-9]+\b', part[key])}
            used -= {'dfhlabelstyle', 'dfhtickstyle'}
            self.assertLessEqual (used, names, key)
            self.assertTrue (part[key].isascii (), key)
        for key in ('script2D', 'script3D'):
            text = part[key]
            self.assertEqual (len (re.findall (r'^\s*FOR\b', text, re.M)), len (re.findall (r'^\s*NEXT\b', text, re.M)), key)
            block_ifs = [l for l in text.splitlines () if re.match (r'\s*IF\b.*\bTHEN\s*$', l)]
            self.assertEqual (len (block_ifs), len (re.findall (r'^\s*ENDIF\b', text, re.M)), key)


if __name__ == '__main__':
    unittest.main ()
