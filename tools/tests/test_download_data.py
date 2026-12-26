"""Tests of tools/generate_download_data.py, the daily snapshot of the release downloads.

    python -m unittest discover tools/tests
"""

import json
import pathlib
import sys
import tempfile
import unittest
from unittest import mock

TOOLS = pathlib.Path (__file__).resolve ().parent.parent
sys.path.insert (0, str (TOOLS))

import generate_download_data as downloads  # noqa: E402


def release (tag, published, assets, draft=False):
    return {'tag_name': tag, 'published_at': published + 'T07:35:00Z', 'draft': draft,
            'assets': [{'name': name, 'download_count': count} for name, count in assets.items ()]}


class FileKindTest (unittest.TestCase):

    def test_names (self):
        self.assertEqual (downloads.file_kind ('TapirAddOn_AC29_Win.apx'), 'TapirAddOn_AC29_Win')
        self.assertEqual (downloads.file_kind ('TapirAddOn_AC26_Mac.dmg'), 'TapirAddOn_AC26_Mac')
        self.assertEqual (downloads.file_kind ('TapirInstaller_Mac.zip'), 'TapirInstaller_Mac')
        self.assertEqual (downloads.file_kind ('TapirInstaller_Win_2.1.0.exe'), 'TapirInstaller_Win_<version>')
        self.assertEqual (downloads.file_kind ('TapirInstaller_Mac_1.2.5.1.zip'), 'TapirInstaller_Mac_<version>')
        self.assertEqual (downloads.file_kind ('tapir_gh.ghpy'), 'tapir_gh')


class SnapshotTest (unittest.TestCase):

    def test_releases_and_snapshot (self):
        rows = downloads.release_rows ([
            release ('2.1.0', '2026-12-03', {'TapirAddOn_AC29_Win.apx': 10, 'TapirInstaller_Win.exe': 4,
                                             'TapirInstaller_Win_2.1.0.exe': 1}),
            release ('2.2.0', '2026-12-10', {'TapirAddOn_AC29_Win.apx': 99}, draft=True),
            release ('2.0.2', '2026-11-30', {'TapirAddOn_AC29_Win.apx': 20, 'TapirInstaller_Win.exe': 6}),
            dict (release ('2.1.1-beta.10962', '2026-12-04', {'TapirAddOn_AC29_Win.apx': 7}), prerelease=True),
        ])
        self.assertEqual ([row['tag'] for row in rows], ['2.0.2', '2.1.0'])
        self.assertEqual (rows[1]['published'], '2026-12-03T07:35:00Z')
        self.assertEqual (rows[1]['files'], {'TapirAddOn_AC29_Win': 10, 'TapirInstaller_Win': 4,
                                             'TapirInstaller_Win_<version>': 1})
        day = downloads.snapshot (rows, '2026-12-05')
        self.assertEqual (day['total'], 41)
        self.assertEqual (day['files'], {'TapirAddOn_AC29_Win': 30, 'TapirInstaller_Win': 10,
                                         'TapirInstaller_Win_<version>': 1})

    def test_same_day_releases_keep_their_order (self):
        rows = downloads.release_rows ([
            {'tag_name': '1.5.7', 'published_at': '2026-07-31T15:02:11Z', 'assets': []},
            {'tag_name': '1.5.6', 'published_at': '2026-07-31T09:40:00Z', 'assets': []},
        ])
        self.assertEqual ([row['tag'] for row in rows], ['1.5.6', '1.5.7'])

    def test_history_is_carried_over_and_a_day_keeps_its_first_snapshot (self):
        with tempfile.TemporaryDirectory () as folder:
            previous = pathlib.Path (folder, 'downloads.json')
            previous.write_text (json.dumps ({'history': [
                {'date': '2026-12-03', 'total': 5, 'files': {'a': 5}},
                {'date': '2026-12-05', 'total': 7, 'files': {'a': 7}},
                {'date': '2026-12-04'},
                'nonsense',
            ]}))
            history = downloads.previous_history (str (previous))
            self.assertEqual ([d['date'] for d in history], ['2026-12-03', '2026-12-05'])
            # A later run of the same day leaves the day's snapshot; the next day's first run adds one.
            history = downloads.add_day (history, {'date': '2026-12-05', 'total': 9, 'files': {'a': 9}})
            self.assertEqual ([(d['date'], d['total']) for d in history], [('2026-12-03', 5), ('2026-12-05', 7)])
            history = downloads.add_day (history, {'date': '2026-12-06', 'total': 11, 'files': {'a': 11}})
            self.assertEqual ([(d['date'], d['total']) for d in history],
                              [('2026-12-03', 5), ('2026-12-05', 7), ('2026-12-06', 11)])
        self.assertEqual (downloads.previous_history (None), [])
        self.assertEqual (downloads.previous_history ('/no/such/file.json'), [])  # the first run

    def test_an_unreadable_previous_file_writes_nothing (self):
        with tempfile.TemporaryDirectory () as folder:
            out = pathlib.Path (folder, 'out', 'downloads.json')
            for text in ('', '{"history": [', '[]', '{"releases": []}', '{"history": "x"}'):
                previous = pathlib.Path (folder, 'previous.json')
                previous.write_text (text)
                with self.assertRaises (ValueError):
                    downloads.previous_history (str (previous))
                argv = ['generate_download_data.py', '--repo', 'o/r', '--previous', str (previous), '--out', str (out)]
                with mock.patch.object (sys, 'argv', argv), mock.patch.object (downloads, 'github_pages') as pages, \
                        mock.patch ('sys.stderr'):
                    self.assertEqual (downloads.main (), 1)
                pages.assert_not_called ()
                self.assertFalse (out.exists ())


if __name__ == '__main__':
    unittest.main ()
