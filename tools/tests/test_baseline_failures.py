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


def Result (login, label, hoursAgo, failing=(), association='CONTRIBUTOR', build='abcdef1234567', passing=(), extra=()):
    rows = ([Row ('walls.json', 1, True)] + [Row (f, 1, True) for f in passing] + list (extra)
            + [Row (f, 2, False, 'expected 1 | got 0') for f in failing])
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
                    'body': runner.comment_body (rows, '30', '1.9.0', 'abcdef1234567')}
        self.assertNotIn ('layers.json', baseline.Parse (Cascade ('tester', 2))['failures'])
        self.assertEqual ([p['file'] for p in Plan ([Cascade ('tester', 30), Cascade ('tester', 2)])], ['closes.json'])

    def test_a_failure_only_in_german_archicad_is_a_persons_issue(self):
        # not the issue bot's: left to it, such a check was weakened or gated by language (7-9 Dec 2026);
        # a person makes the check universal or fixes the command (#4003)
        german = [Result ('tester', '30 GER', 30, ['layers.json']), Result ('tester', '30 GER', 2, ['layers.json']),
                  Result ('other', '29 GER', 3, ['layers.json'], 'MEMBER')]
        for plans in (Plan (german),
                      Plan (german + [Result ('intl', '30 INT', 2, passing=['layers.json'], association='MEMBER')])):
            self.assertEqual ([(p['file'], p['kind']) for p in plans], [('layers.json', 'language-only')])
            self.assertEqual (plans[0]['title'], 'Layers fails on main in Archicad 29 GER, Archicad 30 GER '
                                                 '(only in Archicad 29 GER, Archicad 30 GER)')
            self.assertIn ('<!-- baseline-failure: layers.json -->', plans[0]['body'])
            self.assertIn ('make it universal', plans[0]['body'])
            self.assertIn ('never by position, count or a localized name', plans[0]['body'])
            self.assertNotIn ('Fixes #<this issue>', plans[0]['body'])
        self.assertIn ('It passes in Archicad 30 INT', Plan (german + [Result ('intl', '30 INT', 2, passing=['layers.json'],
                                                                             association='MEMBER')])[0]['body'])

    def test_an_open_language_only_issue_covers_its_check(self):
        german = [Result ('tester', '30 GER', 30, ['layers.json']), Result ('tester', '30 GER', 2, ['layers.json'])]
        issue = {'number': 9, 'state': 'open', 'title': 't', 'body': Plan (german)[0]['body']}
        self.assertEqual (Plan (german, [issue]), [])

    def test_a_failure_in_international_archicad_still_opens_one(self):
        plans = Plan ([Result ('tester', '30 GER', 2, ['layers.json']), Result ('intl', '30 INT', 3, ['layers.json'], 'MEMBER')])
        self.assertEqual ([(p['file'], p['kind']) for p in plans], [('layers.json', 'test-blocker')])

    def test_a_german_failure_of_one_version_that_another_version_passes_still_opens_one(self):
        # German Archicad 29 passes what German Archicad 30 fails: the version is the cause, not the language
        plans = Plan ([Result ('tester', '30 GER', 30, ['layers.json']), Result ('tester', '30 GER', 2, ['layers.json']),
                       Result ('tester', '29 GER', 2, passing=['layers.json'])])
        self.assertEqual ([p['file'] for p in plans], ['layers.json'])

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


def Opened (file, hoursAgo, labels, number=7, state='open'):
    """An issue of this script, as Plan writes its body."""
    failing = [baseline.Parse (Result ('tester', label, hoursAgo + 1, [file])) for label in labels]
    title, body = baseline.Body (file, failing, set ())
    return {'number': number, 'state': state, 'title': title, 'body': body, 'closed_at': None,
            'created_at': (NOW - datetime.timedelta (hours=hoursAgo)).strftime ('%Y-%m-%dT%H:%M:%SZ')}


def Resolved (comments, issues):
    return [(r['number'], r['file']) for r in baseline.Resolved (comments, list (issues), ['tester'])]


class ResolvedTest (unittest.TestCase):
    def test_two_passes_after_the_issue_close_it(self):
        issue = Opened ('layers.json', 40, ['31 GER'])
        comments = [Result ('tester', '31 GER', 30, passing=['layers.json']), Result ('tester', '31 GER', 2, passing=['layers.json'])]
        self.assertEqual (Resolved (comments, [issue]), [(7, 'layers.json')])
        closing = baseline.Resolved (comments, [issue], ['tester'])[0]['comment']
        self.assertIn ('`layers.json` passes on `main` again in Archicad 31 GER', closing)
        self.assertIn ('| Archicad 31 GER | tester | abcdef1 |', closing)

    def test_one_pass_is_not_enough(self):
        issue = Opened ('layers.json', 40, ['31 GER'])
        self.assertEqual (Resolved ([Result ('tester', '31 GER', 2, passing=['layers.json'])], [issue]), [])

    def test_passes_before_the_issue_count_for_nothing(self):
        issue = Opened ('layers.json', 10, ['31 GER'])
        comments = [Result ('tester', '31 GER', 30, passing=['layers.json']), Result ('tester', '31 GER', 2, passing=['layers.json'])]
        self.assertEqual (Resolved (comments, [issue]), [])

    def test_a_later_failure_keeps_it_open(self):
        issue = Opened ('layers.json', 40, ['31 GER'])
        comments = [Result ('tester', '31 GER', 30, passing=['layers.json']), Result ('tester', '31 GER', 20, passing=['layers.json']),
                    Result ('tester', '31 GER', 2, ['layers.json'])]
        self.assertEqual (Resolved (comments, [issue]), [])

    def test_every_version_it_failed_in_must_pass(self):
        issue = Opened ('layers.json', 40, ['31 GER', '30'])
        passes31 = [Result ('tester', '31 GER', 30, passing=['layers.json']), Result ('tester', '31 GER', 2, passing=['layers.json'])]
        self.assertEqual (Resolved (passes31, [issue]), [])
        self.assertEqual (Resolved (passes31 + [Result ('tester', '30', 5, passing=['layers.json'])], [issue]), [(7, 'layers.json')])
        # Another tester's latest failure there holds it.
        self.assertEqual (Resolved (passes31 + [Result ('tester', '30', 5, passing=['layers.json']),
                                                Result ('other', '30', 3, ['layers.json'], 'MEMBER')], [issue]), [])
        # A version it did not fail in counts for nothing.
        self.assertEqual (Resolved (passes31 + [Result ('tester', '29', 5, passing=['layers.json'])], [issue]), [])
        # A failure in a version the issue does not name holds it too.
        self.assertEqual (Resolved (passes31 + [Result ('tester', '30', 5, passing=['layers.json']),
                                                Result ('tester', '29', 4, ['layers.json'])], [issue]), [])

    def test_a_check_that_never_ran_or_a_run_that_stopped_proves_nothing(self):
        issue = Opened ('layers.json', 40, ['31 GER'])
        scratch = {'check': 'Layers', 'step': '-', 'what': 'scratch project', 'ok': False, 'file': 'layers.json',
                   'detail': 'no project is open in Archicad'}
        stop = {'check': 'Closes', 'step': 'close', 'what': 'connection', 'ok': False, 'file': 'closes.json',
                'detail': 'Archicad stopped answering'}
        self.assertEqual (Resolved ([Result ('tester', '31 GER', 30, extra=[scratch]),
                                     Result ('tester', '31 GER', 2, extra=[scratch])], [issue]), [])
        # Archicad stopped before layers.json: it is in neither list, so the run tells nothing.
        self.assertEqual (Resolved ([Result ('tester', '31 GER', 30, extra=[stop]),
                                     Result ('tester', '31 GER', 2, extra=[stop])], [issue]), [])
        # In a whole run a file the failures leave out passed, also when the list of files is cut.
        self.assertEqual (Resolved ([Result ('tester', '31 GER', 30), Result ('tester', '31 GER', 2)], [issue]), [(7, 'layers.json')])

    def test_a_check_its_skip_key_took_out_is_no_pass_even_in_a_whole_run_with_a_cut_list(self):
        issue = Opened ('layers.json', 40, ['31 GER'])
        skip = {'check': 'Layers', 'step': '-', 'what': 'skip', 'ok': None, 'file': 'layers.json',
                'detail': 'skipped until issue 3650 is fixed: makes Archicad quit'}
        many = [Row (f'c{n:03}_with_a_long_name_to_fill_the_list.json', 1, True) for n in range (1500)]
        comments = [Result ('tester', '31 GER', 30, extra=many + [skip]), Result ('tester', '31 GER', 2, extra=many + [skip])]
        self.assertIn ('... and', comments[0]['body'])  # the list is cut, the skipped check still in it
        parsed = baseline.Parse (comments[1])
        self.assertTrue (parsed['whole'])
        self.assertEqual (parsed['waiting'], {'layers.json'})
        self.assertIsNone (baseline.Passes (parsed, 'layers.json'))
        self.assertEqual (Resolved (comments, [issue]), [])

    def test_the_list_of_files_shows_a_pass_the_cut_failures_hide(self):
        result = Result ('tester', '31 GER', 2, passing=['layers.json'])
        result['body'] = result['body'].replace ('\n\nThe ', '\n\n... and 40 more failures, left out to fit in one comment.\n\nThe ', 1)
        parsed = baseline.Parse (result)
        self.assertFalse (parsed['whole'])
        self.assertTrue (baseline.Passes (parsed, 'layers.json'))
        self.assertIsNone (baseline.Passes (parsed, 'roofs.json'))

    def test_only_open_issues_of_this_script(self):
        comments = [Result ('tester', '31 GER', 30, passing=['layers.json']), Result ('tester', '31 GER', 2, passing=['layers.json'])]
        self.assertEqual (Resolved (comments, [Opened ('layers.json', 40, ['31 GER'], state='closed')]), [])
        person = Opened ('layers.json', 40, ['31 GER'])
        person['body'] = person['body'].replace ('<!-- baseline-failure: layers.json -->', '')
        self.assertEqual (Resolved (comments, [person]), [])

    def test_untrusted_passes_count_for_nothing(self):
        issue = Opened ('layers.json', 40, ['31 GER'])
        comments = [Result ('stranger', '31 GER', 30, passing=['layers.json']), Result ('stranger', '31 GER', 2, passing=['layers.json'])]
        self.assertEqual (Resolved (comments, [issue]), [])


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

    def test_prints_the_issues_to_close(self):
        with tempfile.TemporaryDirectory () as folder:
            comments = os.path.join (folder, 'comments.json')
            issues = os.path.join (folder, 'issues.json')
            with open (comments, 'w', encoding='utf-8') as f:
                json.dump ([Result ('a', '31', 30, passing=['layers.json']), Result ('a', '31', 2, passing=['layers.json'])], f)
            with open (issues, 'w', encoding='utf-8') as f:
                json.dump ([Opened ('layers.json', 40, ['31'])], f)
            out = subprocess.run ([sys.executable, '-I', os.path.join (TOOLS, 'baseline_failures.py'), '--resolved', comments,
                                   issues, 'b, A'], capture_output=True, text=True, check=True).stdout
            self.assertEqual ([(c['number'], c['file']) for c in json.loads (out)], [(7, 'layers.json')])


if __name__ == '__main__':
    unittest.main ()
