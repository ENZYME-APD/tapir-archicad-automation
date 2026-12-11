"""The Mac versions the build check makes off main (tools/mac_build_versions.py)."""

import json
import os
import subprocess
import sys
import unittest

TOOLS = os.path.dirname (os.path.dirname (os.path.abspath (__file__)))
sys.path.insert (0, TOOLS)
import mac_build_versions as mac  # noqa: E402

MATRIX = [{'acVersion': v, 'devKitUrl': 'u{}'.format (v)} for v in (25, 26, 27, 28, 29, 30)]


def Versions (body='', inputText=''):
    return [e['acVersion'] for e in mac.Select (MATRIX, body, inputText)[0]]


class MacBuildVersionsTest (unittest.TestCase):

    def test_oldest_and_newest_by_default (self):
        self.assertEqual (Versions (), [25, 30])
        self.assertEqual (Versions ('Fixes #4012\nTest on: AC29'), [25, 30])

    def test_body_line_adds_versions (self):
        self.assertEqual (Versions ('Fixes #4012\n\nBuild on Mac: AC29\n'), [25, 29, 30])
        self.assertEqual (Versions ('build on mac: ac28, AC 29'), [25, 28, 29, 30])

    def test_body_line_is_capped (self):
        selected, notes = mac.Select (MATRIX, 'Build on Mac: AC26, AC27, AC28, AC29')
        self.assertEqual ([e['acVersion'] for e in selected], [25, 26, 27, 30])
        self.assertTrue (any ('only the first 2' in n for n in notes))

    def test_body_line_names_oldest_or_newest_only (self):
        self.assertEqual (Versions ('Build on Mac: AC25, AC30'), [25, 30])

    def test_unknown_versions_are_ignored (self):
        selected, notes = mac.Select (MATRIX, 'Build on Mac: AC31, AC99', '24')
        self.assertEqual ([e['acVersion'] for e in selected], [25, 30])
        self.assertEqual (len (notes), 3)

    def test_mention_elsewhere_in_body_is_not_a_line (self):
        self.assertEqual (Versions ('The issue was on AC29 Mac. We could Build on Mac later.'), [25, 30])

    def test_input (self):
        self.assertEqual (Versions (inputText='29'), [25, 29, 30])
        self.assertEqual (Versions (inputText='AC27, 28'), [25, 27, 28, 30])
        self.assertEqual (Versions (inputText='all'), [25, 26, 27, 28, 29, 30])
        self.assertEqual (Versions ('Build on Mac: AC29', '27'), [25, 27, 29, 30])

    def test_short_matrix (self):
        self.assertEqual (mac.Select (MATRIX[:2], 'Build on Mac: AC29', '29')[0], MATRIX[:2])

    def test_command_line (self):
        env = dict (os.environ, PR_BODY='Build on Mac: AC29', MAC_VERSIONS='')
        out = subprocess.run ([sys.executable, os.path.join (TOOLS, 'mac_build_versions.py')],
                              input=json.dumps (MATRIX), capture_output=True, text=True, env=env, check=True)
        self.assertEqual ([e['acVersion'] for e in json.loads (out.stdout)], [25, 29, 30])


if __name__ == '__main__':
    unittest.main ()
