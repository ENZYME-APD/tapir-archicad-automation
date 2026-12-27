"""A fix of a test-blocker issue that fails only in another language's Archicad is judged there, by the issue's own
check (.github/scripts/blocker_fix.py): the script, the step of archicad_test_status.yml that sets the status and
auto_merge.sh, the last two against a stand-in for gh (they need bash and jq)."""

import importlib.util
import json
import os
import pathlib
import re
import shutil
import stat
import subprocess
import sys
import tempfile
import textwrap
import unittest

ROOT = pathlib.Path (__file__).resolve ().parents[2]
spec = importlib.util.spec_from_file_location ('blocker_fix', ROOT / '.github' / 'scripts' / 'blocker_fix.py')
bf = importlib.util.module_from_spec (spec)
spec.loader.exec_module (bf)

SHA = 'af7db58b81331efda2852b428bf4586145c40808'


def issue (where='Archicad 26 GER', **changes):
    return {'number': 4338, 'state': 'open', 'user': {'login': 'github-actions[bot]'}, 'labels': [{'name': 'test-blocker'}],
            'title': 'The check fails on main in Archicad 2',
            'body': f'<!-- baseline-failure: a.json -->\nThe check **A in Archicad 30 INT** (`archicad-addon/Test/checks/a.json`) '
                    f'fails on `main` itself in {where}: the results say so.\n\nIt passes in Archicad 30 INT.\n', **changes}


def result (own='20 of 20 rows passed', first='AC26 GER FAIL 837/847', new=' new 0', file='a.json'):
    return (f'tapir-test: {first} build {SHA[:7]} tapir 3.0.1{new} (1 of 1 versions)\n\n38 checks\n\n'
            f'<details><summary>The 38 check files it ran</summary>\n\n- `b.json`: 1 of 9 rows passed\n- `{file}`: {own}\n\n</details>\n')


class Script (unittest.TestCase):
    def test_what_a_result_says_of_the_issues_check (self):
        self.assertEqual (bf.Outcome (issue (), result ()), 'fixed')
        self.assertEqual (bf.Outcome (issue (), result (first='AC26 GER PASS 9/9', new='')), 'fixed')
        self.assertEqual (bf.Outcome (issue (), result ('93 of 93 rows passed, 12 s')), 'fixed')
        self.assertEqual (bf.Outcome (issue (), result ('19 of 20 rows passed')), 'still')

    def test_a_result_that_cannot_tell (self):
        for body in (result (file='c.json'),                        # the check did not run (#4341)
                     result ('0 of 0 rows passed'), result ('skipped (needs Archicad 27)'),
                     result (new=' new 1'), result (new=''),        # something else is new, or not known
                     result (first='AC28 GER FAIL 837/847'), result (first='AC26 INT PASS 9/9'), 'a remark', ''):
            self.assertEqual (bf.Outcome (issue (), body), '', body[:60])

    def test_only_issues_that_fail_in_no_int_archicad (self):
        self.assertIsNone (bf.Blocker (issue ('Archicad 26 GER, Archicad 30 INT')))
        self.assertIsNone (bf.Blocker (issue ('Archicad 26 GER, Archicad 28')))
        self.assertEqual (bf.Blocker (issue ('Archicad 26 GER, Archicad 28 FRA'))[1], {('26', 'GER'), ('28', 'FRA')})

    def test_only_the_bots_open_test_blocker_issues (self):
        for changes in ({'state': 'closed'}, {'labels': []}, {'user': {'login': 'someone'}}, {'body': None},
                        {'pull_request': {}, 'state': 'open', 'labels': [{'name': 'language-only'}]}):
            self.assertIsNone (bf.Blocker (issue (**changes)), changes)

    def test_every_archicad_the_issue_names_must_say_so (self):
        def status (place, text='FIXED #4338 8/9 GER, tested by t, version 1 of 1, trusted tester', state='SUCCESS'):
            return {'context': f'archicad-test/{place}', 'state': state, 'description': text}
        two = issue ('Archicad 26 GER, Archicad 28 GER')
        self.assertEqual (bf.Ready (two, [status ('AC26-GER'), status ('AC28-GER')]), ['archicad-test/AC26-GER', 'archicad-test/AC28-GER'])
        self.assertEqual (bf.Ready (two, [status ('AC26-GER')]), [])
        for bad in (status ('AC26-GER', state='FAILURE'), status ('AC26-GER', 'FIXED #9 8/9 GER, tested by t, trusted tester'),
                    status ('AC26-GER', 'FIXED #4338 8/9 GER, tested by t'), status ('AC26-GER', None),
                    status ('AC26-GER', 'PASS 9/9 GER, tested by t, trusted tester')):
            self.assertEqual (bf.Ready (issue (), [bad]), [], bad)


# Answers from world.json: {path without its query: the answer}, filtered by jq as gh does; writes are logged.
GH = '''#!%s
import json, os, subprocess, sys
world = json.load (open (os.environ['WORLD']))
args = sys.argv[1:]
jq = args[args.index ('--jq') + 1] if '--jq' in args else None
fields = [a for a in args if '=' in a and a != jq and not a.startswith (('repos/', '--'))]
path = next ((a.split ('?')[0] for a in args if a.startswith ('repos/')), ' '.join (args[:2]))
if path == 'api graphql' and any (a.startswith ('number=') for a in args):
    path = 'people'
if path not in world or '-X' in args or (fields and path.startswith ('repos/')):
    open (os.environ['WORLD'] + '.log', 'a').write (json.dumps (args) + '\\n')
    sys.exit (0 if fields or '-X' in args else 1)
answer = world[path]
if isinstance (answer, str):
    print (answer)
elif jq:
    sys.exit (subprocess.run (['jq', '-r', jq], input=json.dumps (answer), text=True).returncode)
else:
    print (json.dumps (answer))
''' % sys.executable


@unittest.skipUnless (os.name == 'posix' and shutil.which ('bash') and shutil.which ('jq'), 'needs bash and jq')
class AgainstGitHub (unittest.TestCase):
    def run_with (self, world, command, **env):
        """The output of the command and the calls that wrote something."""
        with tempfile.TemporaryDirectory () as folder:
            gh = pathlib.Path (folder, 'gh')
            gh.write_text (GH)
            gh.chmod (gh.stat ().st_mode | stat.S_IXUSR)
            path = pathlib.Path (folder, 'world.json')
            path.write_text (json.dumps (world))
            self.outputs = pathlib.Path (folder, 'outputs')
            self.outputs.touch ()
            done = subprocess.run (command, cwd=ROOT, capture_output=True, text=True, env=dict (
                os.environ, PATH=f"{folder}{os.pathsep}{os.environ['PATH']}", WORLD=str (path), REPO='o/r', RUNNER_TEMP=folder,
                GITHUB_OUTPUT=str (self.outputs), TRUSTED_TESTERS='weltmaister, other', **env))
            self.assertEqual (done.returncode, 0, done.stdout + done.stderr)
            log = pathlib.Path (str (path) + '.log')
            calls = [json.loads (line) for line in log.read_text ().splitlines ()] if log.exists () else []
            self.outputs = dict (line.split ('=', 1) for line in self.outputs.read_text ().splitlines ())
            return done.stdout, calls

    def status (self, body, blocker=None, author='weltmaister', branch='claude/issue-4338-x', statuses=()):
        """What archicad_test_status.yml sets for a result comment: (context, state, description)."""
        workflow = (ROOT / '.github' / 'workflows' / 'archicad_test_status.yml').read_text (encoding='utf-8')
        step = workflow.split ('- name: Set the status from the result line', 1)[1].split ('run: |\n', 1)[1]
        step = textwrap.dedent (re.split (r'\n(?=  \S)', step, maxsplit=1)[0])
        world = {'pr view': {'state': 'OPEN', 'headRefOid': SHA, 'headRefName': branch},
                 'repos/o/r/issues/4338': issue () if blocker is None else blocker,
                 f'repos/o/r/commits/{SHA}/statuses': list (statuses)}
        _, calls = self.run_with (world, ['bash', '-c', step], PR_NUMBER='4339', AUTHOR=author, ASSOCIATION='CONTRIBUTOR',
                                  COMMENT_URL='https://x/#issuecomment-1', BODY=body)
        sets = [dict (a.split ('=', 1) for a in call if '=' in a) for call in calls if f'repos/o/r/statuses/{SHA}' in call]
        self.assertEqual (len (sets), 1, calls)
        return sets[0]['context'], sets[0]['state'], sets[0]['description']

    def test_a_fix_that_works_where_the_issue_fails (self):
        self.assertEqual (self.status (result ()), ('archicad-test/AC26-GER', 'success',
                          'FIXED #4338 837/847 GER, tested by weltmaister, version 1 of 1, trusted tester'))
        self.assertEqual ((self.outputs['trusted_pass'], self.outputs['blocker_fix']), ('true', 'true'))
        self.assertNotIn ('still_fails', self.outputs)

    def test_a_fix_that_does_not_work_is_a_failure (self):
        self.assertEqual (self.status (result ('19 of 20 rows passed')), ('archicad-test/AC26-GER', 'failure',
                          'FAIL 837/847 GER still fails #4338, tested by weltmaister, version 1 of 1, trusted tester'))
        self.assertEqual (self.outputs, {'still_fails': 'true'})

    def test_everything_else_as_before (self):
        informative = 'FAIL 837/847 GER, tested by weltmaister; informative only, main fails there too'
        for body, options in ((result (file='c.json'), {}), (result (), {'branch': 'claude/issue-4338'}),
                              (result (), {'blocker': issue ('Archicad 26 GER, Archicad 30 INT')}),
                              (result ('19 of 20 rows passed'), {'blocker': issue (state='closed')})):
            self.assertEqual (self.status (body, **options), ('archicad-test/AC26-GER', 'success', informative))
            self.assertEqual (self.outputs, {})
        self.assertEqual (self.status (result (), author='stranger')[2],
                          'FAIL 837/847 GER, tested by stranger; informative only, main fails there too')
        self.assertEqual (self.status (result (new=' new 2'))[1:], ('failure',
                          'FAIL 837/847 GER new 2, tested by weltmaister, version 1 of 1, trusted tester'))
        self.assertEqual (self.status (result (first='AC30 INT PASS 9/9', new='')), ('archicad-test/AC30', 'success',
                          'PASS 9/9 INT, tested by weltmaister, version 1 of 1, trusted tester'))

    BUILDS = {'Archicad Add-On Build Check': ['generate_docs', 'build_win (26)', 'build_mac (26)'],
              'Installer Build Check': ['build_installer'], 'Grasshopper Plugin Build Check': ['build']}

    def merge (self, description, state='SUCCESS', blocker=None, author=None, context='archicad-test/AC26-GER', labels=()):
        """auto_merge.sh's last word on a green, reviewed bot pull request with this test status (a dry run)."""
        at = '2026-12-19T03:40:00Z'
        head = {'oid': SHA, 'status': {'contexts': [
                    {'context': 'claude-review', 'state': 'SUCCESS', 'description': '', 'createdAt': at},
                    {'context': context, 'state': state, 'description': description, 'createdAt': at}]},
                'checkSuites': {'totalCount': len (self.BUILDS), 'nodes': [{'workflowRun': {'workflow': {'name': workflow}},
                    'checkRuns': {'totalCount': 1, 'nodes': [{'name': name, 'status': 'COMPLETED', 'conclusion': 'SUCCESS', 'startedAt': at}
                                                             for name in names]}} for workflow, names in self.BUILDS.items ()]}}
        pull = {'number': 4339, 'title': 'Fix', 'isDraft': False, 'mergeable': 'MERGEABLE', 'baseRefName': 'main',
                'headRefName': 'claude/issue-4338-x', 'headRefOid': SHA, 'isCrossRepository': False, 'body': 'Fixes #4338',
                'author': author or {'login': 'github-actions', '__typename': 'Bot'},
                'labels': {'nodes': [{'name': name} for name in ('needs-test', *labels)]}, 'commits': {'nodes': [{'commit': head}]}}
        world = {'api graphql': {'data': {'rateLimit': {'cost': 1, 'remaining': 4000}, 'repository': {'pullRequests': {
                    'pageInfo': {'hasNextPage': False, 'endCursor': None}, 'nodes': [pull]}}}},
                 'people': {'data': {'repository': {'pullRequest': {'reviews': {'nodes': []}, 'reviewThreads': {'totalCount': 0, 'nodes': []}}}}},
                 'pr diff': 'archicad-addon/Sources/CommandBase.cpp', 'pr view': {'mergeable': 'MERGEABLE'},
                 'repos/o/r/issues/4338': issue () if blocker is None else blocker,
                 'repos/o/r/issues/4339/comments': [], 'repos/o/r/issues/4339/events': [],
                 'repos/o/r/collaborators/person/permission': {'permission': 'write'}}
        out, calls = self.run_with (world, ['bash', '.github/scripts/auto_merge.sh'], DRY_RUN='true')
        self.assertFalse ([call for call in calls if 'merge' in call], calls)
        return re.findall (r'^(?:skip|would merge): .*', out, re.M)[-1]

    FIXED = 'FIXED #4338 837/847 GER, tested by weltmaister, version 1 of 1, trusted tester'

    def test_auto_merge_takes_the_fix_that_works (self):
        self.assertTrue (self.merge (self.FIXED).startswith ('would merge:'), self.merge (self.FIXED))
        self.assertTrue (self.merge ('PASS 9/9 INT, tested by weltmaister, version 1 of 1, trusted tester',
                                     context='archicad-test/AC30').startswith ('would merge:'))

    def test_auto_merge_waits_for_every_other_one (self):
        waits = 'skip: waiting for a trusted tester'
        self.assertIn (waits, self.merge ('FAIL 837/847 GER, tested by weltmaister; informative only, main fails there too'))
        self.assertIn (waits, self.merge ('PASS 9/9 GER, tested by weltmaister, version 1 of 1, trusted tester'))
        self.assertIn (waits, self.merge (self.FIXED, blocker=issue ('Archicad 26 GER, Archicad 28 GER')))
        self.assertIn (waits, self.merge (self.FIXED, blocker=issue (state='closed')))
        self.assertIn (waits, self.merge (self.FIXED, author={'login': 'person', '__typename': 'User'}))
        self.assertIn ('the Archicad test failed', self.merge (
            'FAIL 617/838 GER still fails #4338, tested by weltmaister, version 1 of 1, trusted tester', 'FAILURE'))
        self.assertIn ('needs-maintainer', self.merge (self.FIXED, labels=['needs-maintainer']))


if __name__ == '__main__':
    unittest.main ()
