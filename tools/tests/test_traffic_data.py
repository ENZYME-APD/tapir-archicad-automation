"""Tests of tools/generate_traffic_data.py: GitHub's 14 days of traffic merged into the record kept on
site-data. No network: GitHub's answers are made up here.

    python -m unittest discover tools/tests
"""

import pathlib
import sys
import unittest

ROOT = pathlib.Path (__file__).resolve ().parent.parent.parent
sys.path.insert (0, str (ROOT / 'tools'))

import generate_traffic_data as traffic  # noqa: E402

REPO = 'ENZYME-APD/tapir-archicad-automation'


def answers (views, clones=(), referrers=(), paths=()):
    def day (date, count, uniques):
        return {'timestamp': date + 'T00:00:00Z', 'count': count, 'uniques': uniques}
    table = {
        'views?per=day': {'count': 0, 'uniques': 0, 'views': [day (*v) for v in views]},
        'clones?per=day': {'count': 0, 'uniques': 0, 'clones': [day (*c) for c in clones]},
        'popular/referrers': [{'referrer': r, 'count': c, 'uniques': u} for r, c, u in referrers],
        'popular/paths': [{'path': p, 'title': p, 'count': c, 'uniques': u} for p, c, u in paths],
    }
    return lambda repo, path: table[path]


class TrafficData (unittest.TestCase):

    def test_days_are_merged_and_old_days_kept (self):
        previous = {'version': 1, 'days': {'2026-11-01': {'views': 5, 'visitors': 2, 'clones': 1, 'cloners': 1},
                                           '2026-12-06': {'views': 10, 'visitors': 4}},
                    'snapshots': [{'date': '2026-11-01', 'referrers': [], 'paths': []}]}
        data = traffic.update (previous, REPO, '2026-12-07', answers (
            [('2026-12-06', 30, 9), ('2026-12-07', 3, 2)], [('2026-12-06', 4, 3)]))
        self.assertEqual (data['days']['2026-11-01'], {'views': 5, 'visitors': 2, 'clones': 1, 'cloners': 1})
        self.assertEqual (data['days']['2026-12-06'], {'views': 30, 'visitors': 9, 'clones': 4, 'cloners': 3})
        self.assertEqual (data['days']['2026-12-07'], {'views': 3, 'visitors': 2})
        self.assertEqual (list (data['days']), sorted (data['days']))
        self.assertEqual ([s['date'] for s in data['snapshots']], ['2026-11-01', '2026-12-07'])

    def test_a_snapshot_a_day_with_paths_under_the_repository (self):
        fetch = answers ([], referrers=[('Google', 1250, 872), ('archicad-api.com', 499, 331)],
                         paths=[('/' + REPO, 3859, 2365), ('/' + REPO + '/releases', 1999, 1339)])
        first = traffic.update ({}, REPO, '2026-12-07', fetch)
        again = traffic.update (first, REPO, '2026-12-07', fetch)
        self.assertEqual (len (again['snapshots']), 1)
        snapshot = again['snapshots'][0]
        self.assertEqual (snapshot['referrers'][1], {'site': 'archicad-api.com', 'views': 499, 'visitors': 331})
        self.assertEqual ([p['path'] for p in snapshot['paths']], ['/', '/releases'])

    def test_an_unexpected_answer_stops_it (self):
        with self.assertRaises ((KeyError, TypeError)):
            traffic.update ({}, REPO, '2026-12-07', lambda repo, path: {'message': 'Must have push access'})


if __name__ == '__main__':
    unittest.main ()
