"""Which runs .github/scripts/cancel_pr_builds.sh cancels (#4445), against a stand-in for gh. Needs bash and jq."""

import json
import os
import pathlib
import shutil
import stat
import subprocess
import sys
import tempfile
import unittest

SCRIPT = pathlib.Path (__file__).resolve ().parents[2] / '.github' / 'scripts' / 'cancel_pr_builds.sh'
REPO = 'o/r'
GH = '''#!%s
import json, os, sys
world = json.load (open (os.environ['WORLD']))
args = sys.argv[1:]
path = next (a for a in args if a.startswith ('repos/'))
if path.endswith ('/cancel'):
    open (os.environ['WORLD'] + '.cancelled', 'a').write (path.split ('/')[-2] + ' ')
elif path.endswith ('/runs'):
    print (json.dumps ({'workflow_runs': world['runs'].get (path.split ('/')[-2], [])}))
elif path.endswith ('/pulls'):
    print (json.dumps (world['open']))
else:
    print (json.dumps (world['pull']))
''' % sys.executable


def run (number, status='queued', branch='claude/x', repo=REPO, sha='head', created='2026-12-22T10:00:00Z', event='workflow_dispatch'):
    return {'id': number, 'status': status, 'head_branch': branch, 'head_repository': {'full_name': repo},
            'head_sha': sha, 'created_at': created, 'event': event}


def pull (branch='claude/x', repo=REPO, state='closed'):
    return {'state': state, 'closed_at': '2026-12-22T11:00:00Z', 'base': {'repo': {'default_branch': 'main'}},
            'head': {'ref': branch, 'sha': 'head', 'repo': {'full_name': repo} if repo else None}}


@unittest.skipUnless (os.name == 'posix' and shutil.which ('bash') and shutil.which ('jq'), 'needs bash and jq')
class Cancelled (unittest.TestCase):
    def cancelled (self, pr, runs, others=()):
        with tempfile.TemporaryDirectory () as folder:
            gh = pathlib.Path (folder, 'gh')
            gh.write_text (GH)
            gh.chmod (gh.stat ().st_mode | stat.S_IXUSR)
            pathlib.Path (folder, 'sleep').symlink_to (shutil.which ('true'))
            world = pathlib.Path (folder, 'world.json')
            world.write_text (json.dumps ({'pull': pr, 'open': list (others), 'runs': runs}))
            subprocess.run (['bash', str (SCRIPT), '5'], check=True, capture_output=True,
                            env=dict (os.environ, PATH=f"{folder}{os.pathsep}{os.environ['PATH']}", WORLD=str (world), REPO=REPO))
            done = pathlib.Path (str (world) + '.cancelled')
            return sorted (map (int, done.read_text ().split ())) if done.exists () else []

    RUNS = {'archicad_addon_build_check.yml': [run (1), run (2, 'in_progress', event='pull_request'), run (3, 'completed')],
            'installer_build_check.yml': [run (4, 'waiting', sha='older')]}

    def test_every_unfinished_build_of_the_branch (self):
        self.assertEqual (self.cancelled (pull (), self.RUNS), [1, 2, 4])

    def test_never_another_branch_a_fork_or_a_later_push (self):
        runs = {'archicad_addon_build_check.yml': [run (1, branch='main'), run (2, repo='fork/r'),
                                                   run (3, sha='newer', created='2026-12-22T12:00:00Z'),
                                                   run (4, created='2026-12-22T11:00:05Z')]}
        self.assertEqual (self.cancelled (pull (), runs), [4])

    def test_what_keeps_the_builds (self):
        mains = {'archicad_addon_build_check.yml': [run (1, branch='main')]}
        self.assertEqual (self.cancelled (pull ('main'), mains), [])
        for repo in ('fork/r', None):
            self.assertEqual (self.cancelled (pull (repo=repo), self.RUNS), [])
        self.assertEqual (self.cancelled (pull (state='open'), self.RUNS), [])
        self.assertEqual (self.cancelled (pull (), self.RUNS, [pull (state='open')]), [])


if __name__ == '__main__':
    unittest.main ()
