"""Which passes in another language's Archicad .github/scripts/auto_merge.sh merges a test-blocker fix on: the whole
script as a dry run, against a stand-in for gh. Needs bash and jq."""

import json
import os
import pathlib
import shutil
import stat
import subprocess
import sys
import tempfile
import unittest

SCRIPT = pathlib.Path (__file__).resolve ().parents[2] / '.github' / 'scripts' / 'auto_merge.sh'
GH = '''#!%s
import json, os, subprocess, sys
world = json.load (open (os.environ['WORLD']))
args = sys.argv[1:]
if args[:2] == ['pr', 'diff']:
    print ('archicad-addon/Sources/ElementCommands.cpp')
    sys.exit ()
if args[0] != 'api':
    sys.exit (1)
if args[1] == 'graphql':
    answer = world['people'] if any ('reviewThreads' in a for a in args) else world['pulls']
elif '/issues/' in args[1]:
    answer = world['issue']
else:
    sys.exit (1)
if '--jq' in args:
    sys.exit (subprocess.run (['jq', '-r', args[args.index ('--jq') + 1]], input=json.dumps (answer), text=True).returncode)
print (json.dumps (answer))
''' % sys.executable
BUILDS = ('generate_docs', 'build_win', 'build_mac', 'build_installer', 'build')
GER = 'PASS 9/9 GER, tested by x, version 1 of 1, trusted tester'


@unittest.skipUnless (os.name == 'posix' and shutil.which ('bash') and shutil.which ('jq'), 'needs bash and jq')
class LanguagePass (unittest.TestCase):
    def outcome (self, tests, title='A check fails on main in Archicad 26 GER', body='', labels=('test-blocker',), state='open',
                 branch='claude/issue-7-x'):
        """The last word of the script on the one open pull request, whose head has these archicad-test statuses."""
        done = '2026-12-19T03:34:19Z'
        contexts = [{'context': 'claude-review', 'state': 'SUCCESS', 'description': '', 'createdAt': done}]
        contexts += [{'context': 'archicad-test/' + where, 'state': 'FAILURE' if ' new ' in text else 'SUCCESS',
                      'description': text, 'createdAt': done} for where, text in tests.items ()]
        runs = [{'name': name, 'status': 'COMPLETED', 'conclusion': 'SUCCESS', 'startedAt': done} for name in BUILDS]
        commit = {'oid': 'abc', 'status': {'contexts': contexts},
                  'checkSuites': {'totalCount': 1, 'nodes': [{'workflowRun': {'workflow': {'name': 'Build'}},
                                                              'checkRuns': {'totalCount': len (runs), 'nodes': runs}}]}}
        pull = {'number': 5, 'title': 'Fix', 'isDraft': False, 'mergeable': 'MERGEABLE', 'baseRefName': 'main',
                'headRefName': branch, 'headRefOid': 'abc', 'isCrossRepository': False, 'body': 'Fixes #7',
                'author': {'login': 'github-actions', '__typename': 'Bot'},
                'labels': {'nodes': [{'name': 'needs-test'}]}, 'commits': {'nodes': [{'commit': commit}]}}
        world = {'pulls': {'data': {'rateLimit': {'cost': 1, 'remaining': 9}, 'repository': {'pullRequests': {
                     'pageInfo': {'hasNextPage': False, 'endCursor': None}, 'nodes': [pull]}}}},
                 'people': {'data': {'repository': {'pullRequest': {'reviewThreads': {'nodes': []}, 'reviews': {'nodes': []}}}}},
                 'issue': {'number': 7, 'state': state, 'title': title, 'body': body, 'labels': [{'name': n} for n in labels]}}
        with tempfile.TemporaryDirectory () as folder:
            gh = pathlib.Path (folder, 'gh')
            gh.write_text (GH)
            gh.chmod (gh.stat ().st_mode | stat.S_IXUSR)
            file = pathlib.Path (folder, 'world.json')
            file.write_text (json.dumps (world))
            env = dict (os.environ, PATH=f"{folder}{os.pathsep}{os.environ['PATH']}", WORLD=str (file), REPO='o/r', DRY_RUN='true')
            for name in ('PR_SMASHER', 'EXCLUDE', 'PR_LIST', 'BOT_AUTO_MERGE'):
                env.pop (name, None)
            ran = subprocess.run (['bash', str (SCRIPT)], capture_output=True, text=True, env=env)
        self.assertEqual (ran.returncode, 0, ran.stderr)
        return [line for line in ran.stdout.splitlines () if line.startswith (('skip:', 'would merge:'))][-1]

    def merges (self, *args, **more):
        self.assertIn ('would merge:', self.outcome (*args, **more))

    def waits (self, *args, **more):
        self.assertIn ("waiting for a trusted tester's community test", self.outcome (*args, **more))

    def test_a_trusted_pass_where_the_blocker_fails_merges (self):
        line = self.outcome ({'AC26-GER': GER})
        self.assertIn ('would merge:', line)
        self.assertIn ('archicad-test/AC26-GER), fixes test-blocker #7', line)
        # one of the Archicads it names is enough, as for an INT pass
        self.merges ({'AC28-GER': GER.replace ('1 of 1', '1 of 2')}, title='x fails on main in Archicad 26 GER, Archicad 28 GER')

    def test_an_int_pass_still_merges (self):
        self.merges ({'AC30': GER.replace ('GER', 'INT')}, title='x fails on main in Archicad 30 GER, Archicad 30 INT')

    def test_another_archicad_or_an_untrusted_pass_does_not (self):
        self.waits ({'AC28-GER': GER})
        self.waits ({'AC26-FRA': GER.replace ('GER', 'FRA')})
        self.waits ({'AC26-GER': GER.replace (', trusted tester', '')})
        self.waits ({})

    def test_a_failure_main_has_too_is_no_pass (self):
        informative = 'FAIL 8/9 GER, tested by x; informative only, main fails there too'
        self.waits ({'AC26-GER': informative})
        self.waits ({'AC26-GER': informative, 'AC28-GER': GER}, title='x fails on main in Archicad 26 GER, Archicad 28 GER')
        # elsewhere it says nothing about the fix
        self.merges ({'AC26-GER': GER, 'AC30-GER': informative})

    def test_a_failure_the_change_brought_blocks (self):
        self.assertIn ('the Archicad test failed', self.outcome (
            {'AC26-GER': GER, 'AC28-GER': 'FAIL 8/9 GER new 1, tested by x, trusted tester'}))

    def test_a_blocker_that_fails_in_int_needs_int (self):
        self.waits ({'AC30-GER': GER}, title='x fails on main in Archicad 30 GER, Archicad 30 INT')
        # a cut title does not hide it (#4163)
        self.waits ({'AC30-GER': GER}, title='x fails on main in Archicad 28 GER, Archicad 30 GER, Archicad 30',
                    body='<!-- baseline-failure: a.json -->\n\nx fails on `main` itself in Archicad 28 GER, Archicad 30 GER, Archicad 30 INT: y')
        self.waits ({'AC30-GER': GER}, title='x fails in AC30')
        self.waits ({'AC30-GER': GER}, title='x fails on main')

    def test_a_cut_title_leaves_it_to_the_body (self):
        self.merges ({'AC26-GER': GER}, title='A long check name fails on main in Ar', body='x fails on `main` itself in Archicad 26 GER: y')

    def test_only_the_open_test_blocker_its_branch_names (self):
        self.waits ({'AC26-GER': GER}, labels=())
        self.waits ({'AC26-GER': GER}, state='closed')
        self.waits ({'AC26-GER': GER}, branch='claude/other')


if __name__ == '__main__':
    unittest.main ()
