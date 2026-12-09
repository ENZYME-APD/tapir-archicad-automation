"""The test-blocker issues baseline_failure_issues.yml opens for the checks that fail on main itself.

The results are written by the runner's own comment_body, so a change to the runner's format that
this script would no longer read fails here."""

import datetime
import json
import os
import subprocess
import sys
import tempfile
import unittest

TOOLS = os.path.dirname (os.path.dirname (os.path.abspath (__file__)))
sys.path.insert (0, TOOLS)
sys.path.insert (0, os.path.join (TOOLS, 'community-test-runner'))
import baseline_failures as baseline  # noqa: E402
import tapir_test_runner as runner  # noqa: E402

NOW = datetime.datetime (2026, 12, 10, 12, tzinfo=datetime.timezone.utc)


def Row (file, step, ok, detail='', check=None):
    return {'check': check or file[:-5].title (), 'step': str (step), 'what': 'result.ok', 'ok': ok,
            'detail': detail, 'file': file}


def Result (login, label, hoursAgo, failing=(), association='CONTRIBUTOR', build='abcdef1234567'):
    rows = [Row ('walls.json', 1, True)] + [Row (f, 2, False, 'expected 1 | got 0') for f in failing]
    return {'user': {'login': login}, 'author_association': association,
            'created_at': (NOW - datetime.timedelta (hours=hoursAgo)).strftime ('%Y-%m-%dT%H:%M:%SZ'),
            'body': runner.comment_body (rows, label, '1.9.0', build)}


def Plan (comments, issues=(), trusted='tester', maximum=3):
    return baseline.Plan (comments, list (issues), [trusted], maximum, NOW)


class ParseTest (unittest.TestCase):
    def test_reads_the_runners_result(self):
        result = baseline.Parse (Result ('tester', '31 GER', 1, ['layers.json']))
        self.assertEqual ((result['version'], result['language'], result['verdict'], result['build']), (31, 'GER', 'FAIL', 'abcdef1'))
        self.assertEqual (result['failures']['layers.json']['rows'],
                          [{'step': '2', 'what': 'result.ok', 'detail': 'expected 1 \\| got 0'}])
        self.assertEqual (baseline.Parse (Result ('tester', '30', 1))['language'], '')

    def test_other_comments_are_not_results(self):
        self.assertIsNone (baseline.Parse ({'user': {'login': 'x'}, 'created_at': '', 'body': 'Thanks!'}))


class PlanTest (unittest.TestCase):
    def test_a_failure_in_two_runs_of_one_tester_opens_one_issue(self):
        plans = Plan ([Result ('tester', '31', 30, ['layers.json']), Result ('tester', '31', 2, ['layers.json'])])
        self.assertEqual ([p['file'] for p in plans], ['layers.json'])
        self.assertEqual (plans[0]['title'], 'Layers fails on main in Archicad 31')
        self.assertIn ('<!-- baseline-failure: layers.json -->', plans[0]['body'])
        self.assertIn ('| Archicad 31 | tester | abcdef1 | 2 | `result.ok` | expected 1 \\| got 0 |', plans[0]['body'])

    def test_a_failure_in_one_run_only_opens_nothing(self):
        self.assertEqual (Plan ([Result ('tester', '31', 30), Result ('tester', '31', 2, ['layers.json'])]), [])

    def test_two_testers_confirm_each_other(self):
        plans = Plan ([Result ('tester', '31 GER', 2, ['layers.json']), Result ('other', '31', 3, ['layers.json'], 'MEMBER')])
        self.assertEqual (plans[0]['title'], 'Layers fails on main in Archicad 31, Archicad 31 GER')

    def test_a_check_that_never_ran_opens_nothing(self):
        # close_project.json closed the runner's project, and about 120 later check files failed only at
        # 'scratch project' in two testers' results: none of them is broken.
        def Cascade (login, hoursAgo):
            rows = [Row ('closes.json', 1, False, 'want == false'),
                    {'check': 'Layers', 'step': '-', 'what': 'scratch project', 'ok': False, 'file': 'layers.json',
                     'detail': 'no project is open in Archicad (Invalid program status (no open project))'}]
            return {'user': {'login': login}, 'author_association': 'CONTRIBUTOR',
                    'created_at': (NOW - datetime.timedelta (hours=hoursAgo)).strftime ('%Y-%m-%dT%H:%M:%SZ'),
                    'body': runner.comment_body (rows, '30 GER', '1.9.0', 'abcdef1234567')}
        self.assertNotIn ('layers.json', baseline.Parse (Cascade ('tester', 2))['failures'])
        self.assertEqual ([p['file'] for p in Plan ([Cascade ('tester', 30), Cascade ('tester', 2)])], ['closes.json'])

    def test_where_it_passes_is_named(self):
        plans = Plan ([Result ('tester', '31', 30, ['layers.json']), Result ('tester', '31', 2, ['layers.json']),
                       Result ('tester', '30', 2)])
        self.assertIn ('It passes in Archicad 30,', plans[0]['body'])

    def test_untrusted_results_count_for_nothing(self):
        comments = [Result ('stranger', '31', 30, ['layers.json']), Result ('stranger', '31', 2, ['layers.json'])]
        self.assertEqual (Plan (comments), [])
        comments = [Result ('owner', '31', 30, ['layers.json'], 'OWNER'), Result ('owner', '31', 2, ['layers.json'], 'OWNER')]
        self.assertEqual (len (Plan (comments)), 1)

    def test_a_stale_result_counts_for_nothing(self):
        self.assertEqual (Plan ([Result ('tester', '31', 200, ['layers.json']), Result ('tester', '31', 100, ['layers.json'])]), [])

    def test_a_later_pass_ends_it(self):
        comments = [Result ('tester', '31', 50, ['layers.json']), Result ('tester', '31', 30, ['layers.json']),
                    Result ('tester', '31', 2)]
        self.assertEqual (Plan (comments), [])

    def test_an_open_issue_naming_the_check_covers_it(self):
        comments = [Result ('tester', '31', 30, ['layers.json']), Result ('tester', '31', 2, ['layers.json'])]
        issue = {'number': 5, 'state': 'open', 'title': 'Layers', 'body': 'Step 2 of layers.json fails in German'}
        self.assertEqual (Plan (comments, [issue]), [])

    def test_its_issue_closed_after_the_failure_covers_it_until_a_new_failure(self):
        comments = [Result ('tester', '31', 30, ['layers.json']), Result ('tester', '31', 2, ['layers.json'])]
        closed = {'number': 5, 'state': 'closed', 'title': '', 'body': '<!-- baseline-failure: layers.json -->',
                  'closed_at': (NOW - datetime.timedelta (hours=10)).strftime ('%Y-%m-%dT%H:%M:%SZ')}
        self.assertEqual (Plan (comments, [closed]), [])
        closed['closed_at'] = (NOW - datetime.timedelta (hours=40)).strftime ('%Y-%m-%dT%H:%M:%SZ')
        self.assertEqual (len (Plan (comments, [closed])), 1)

    def test_at_most_the_maximum_the_most_widespread_first(self):
        comments = [Result ('tester', '31', 30, ['a.json', 'b.json']), Result ('tester', '31', 2, ['a.json', 'b.json']),
                    Result ('other', '31 GER', 2, ['b.json'], 'MEMBER')]
        self.assertEqual ([p['file'] for p in Plan (comments, maximum=1)], ['b.json'])


class CommandLineTest (unittest.TestCase):
    def test_prints_the_plan(self):
        with tempfile.TemporaryDirectory () as folder:
            comments = os.path.join (folder, 'comments.json')
            issues = os.path.join (folder, 'issues.json')
            with open (comments, 'w', encoding='utf-8') as f:
                json.dump ([Result ('a', '31', 30, ['layers.json']), Result ('a', '31', 2, ['layers.json'])], f)
            with open (issues, 'w', encoding='utf-8') as f:
                json.dump ([], f)
            out = subprocess.run ([sys.executable, '-I', os.path.join (TOOLS, 'baseline_failures.py'), comments, issues,
                                   'b, A', '3', NOW.isoformat ()], capture_output=True, text=True, check=True).stdout
            self.assertEqual ([p['file'] for p in json.loads (out)], ['layers.json'])


if __name__ == '__main__':
    unittest.main ()
