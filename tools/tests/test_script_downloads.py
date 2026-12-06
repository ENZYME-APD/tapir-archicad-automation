"""Tests of tools/generate_script_downloads.py: jsDelivr's daily numbers merged into the counts kept on
site-data, and the totals added to catalogue.json. No network: jsDelivr's answers are made up here.

    python -m unittest discover tools/tests
"""

import json
import pathlib
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path (__file__).resolve ().parent.parent.parent
sys.path.insert (0, str (ROOT / 'tools'))

import generate_script_downloads as downloads  # noqa: E402

A = 'a' * 40
B = 'b' * 40


def catalogue ():
    def version (number, commit, slug):
        return {'version': number, 'url': f'https://cdn.jsdelivr.net/gh/o/r@{commit}/marketplace/{slug}/{slug}.py'}
    return {'version': 1, 'scripts': [
        {'slug': 'area', 'versions': [version ('1.1.0', B, 'area'), version ('1.0.0', A, 'area')]},
        {'slug': 'doors', 'versions': [version ('1.0.0', A, 'doors'), {'version': '0.9.0'}]},
    ]}


class Fetch:
    """jsDelivr's made-up answers: {commit: [files]}; remembers the addresses asked."""

    def __init__ (self, answers):
        self.answers = answers
        self.asked = []

    def __call__ (self, url):
        self.asked.append (url)
        commit = url.split ('@') [1].split ('/') [0]
        return self.answers.get (commit) if 'page=1' in url else []


def hits (name, dates):
    return {'name': name, 'hits': {'total': sum (dates.values ()), 'dates': dates}}


class ScriptDownloads (unittest.TestCase):

    def test_days_are_merged_and_old_days_kept (self):
        previous = {'version': 1, 'files': {
            f'{A}/marketplace/area/area.py': {'2026-10-01': 5, '2026-11-20': 1},
            f'{A}/marketplace/doors/doors.py': {},
            f'{B}/marketplace/area/area.py': {}}}
        fetch = Fetch ({A: [hits ('/marketplace/area/area.py', {'2026-11-20': 3, '2026-11-21': 2}),
                            hits ('/marketplace/doors/doors.py', {'2026-11-21': 4}),
                            hits ('/marketplace/area/README.md', {'2026-11-21': 9})],
                        B: [hits ('/marketplace/area/area.py', {'2026-12-01': 7})]})
        counts = downloads.update (previous, catalogue (), fetch)
        self.assertEqual (counts['files'][f'{A}/marketplace/area/area.py'], {'2026-10-01': 5, '2026-11-20': 3, '2026-11-21': 2})
        self.assertTrue (all ('period=month' in url for url in fetch.asked))
        data = downloads.add_to_catalogue (counts, catalogue ())
        self.assertEqual ({s['slug']: s['downloads'] for s in data['scripts']}, {'area': 17, 'doors': 4})

    def test_a_file_read_for_the_first_time_asks_for_the_last_month_by_day (self):
        fetch = Fetch ({A: [], B: None})
        counts = downloads.update ({'version': 1, 'files': {}}, catalogue (), fetch)
        self.assertTrue (fetch.asked and all ('period=month' in url for url in fetch.asked))
        # Nothing counted yet: no "downloads" at all, so the page keeps its category order.
        self.assertNotIn ('downloads', downloads.add_to_catalogue (counts, catalogue ()) ['scripts'] [0])
        self.assertNotIn ('downloads', downloads.add_to_catalogue ({'version': 1, 'files': {}}, catalogue ()) ['scripts'] [1])

    def test_an_unexpected_answer_stops_it (self):
        with self.assertRaises (ValueError):
            downloads.update ({'files': {}}, catalogue (), Fetch ({A: {'error': 'nope'}, B: []}))
        with self.assertRaises (ValueError):
            downloads.update ({'files': {}}, catalogue (), Fetch ({A: [{'name': '/x', 'hits': {'total': 3}}], B: []}))

    def test_the_whole_tool_runs_before_anything_was_counted (self):
        # The first runs after the change (--offline, no counts yet) must finish and leave the catalogue without counts.
        with tempfile.TemporaryDirectory () as folder:
            path = pathlib.Path (folder) / 'catalogue.json'
            path.write_text (json.dumps (catalogue ()), encoding='utf-8')
            for previous in ([], ['--previous', str (pathlib.Path (folder) / 'missing.json')]):
                done = subprocess.run ([sys.executable, str (ROOT / 'tools' / 'generate_script_downloads.py'),
                                        '--catalogue', str (path), '--offline'] + previous, capture_output=True, text=True)
                self.assertEqual (done.returncode, 0, done.stderr)
                self.assertIn ('none counted yet', done.stdout)
                self.assertNotIn ('downloads', json.loads (path.read_text (encoding='utf-8')) ['scripts'] [0])

    def test_only_addresses_on_jsdelivr_are_counted (self):
        data = catalogue ()
        data['scripts'] [1] ['versions'] [0] ['url'] = 'https://raw.githubusercontent.com/o/r/' + A + '/marketplace/doors/doors.py'
        self.assertEqual ([f[0] for f in downloads.entry_files (data)], ['area', 'area'])


if __name__ == '__main__':
    unittest.main ()
