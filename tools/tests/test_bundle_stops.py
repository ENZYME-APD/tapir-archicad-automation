"""Where Archicad stopped in a combined test build, which test_bundle.yml reads to leave out the member
whose own check stopped it (tools/bundle_stops.py).

The results are written by the runner's own comment_body, so a change to the runner's format that this
script would no longer read fails here."""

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
import bundle_stops as stops  # noqa: E402
import tapir_test_runner as runner  # noqa: E402

NOW = datetime.datetime (2026, 12, 9, 12, tzinfo=datetime.timezone.utc)
HEAD = 'a' * 40
OTHER = 'b' * 40


def Row (file, what, ok, check=None, detail='d'):
    return {'check': check or file[:-5].title (), 'step': '1', 'what': what, 'ok': ok, 'detail': detail, 'file': file}


def Result (rows, login='tester', hoursAgo=1, association='CONTRIBUTOR', build='b6926fe8e319f7b0'):
    return {'user': {'login': login}, 'author_association': association,
            'created_at': (NOW - datetime.timedelta (hours=hoursAgo)).strftime ('%Y-%m-%dT%H:%M:%SZ'),
            'body': runner.comment_body (rows, '30 GER', '2.2.1', build)}


def Crashed (file='loads.json', **kwargs):
    """As the runner reports a crash in a check: the step that got no answer, then Archicad's own rows."""
    return Result ([Row ('walls.json', 'result.ok', True),
                    Row (file, 'connection', False, detail='no answer from http://127.0.0.1:19723'),
                    Row (file, 'connection', False, check='Archicad'),
                    Row (file, 'crash', False, check='Archicad', detail='Archicad closed during the checks')], **kwargs)


def Message (members):
    lines = '\n'.join (f'#{n} {sha}' for n, sha in members.items ())
    return f'Combined test build of {len (members)} pull request(s)\n\n{lines}\n\nMade by test_bundle.yml; never merged.'


class StopsTest (unittest.TestCase):
    def test_a_crash_names_the_build_and_the_check(self):
        self.assertEqual (stops.Stops ([Crashed ()], ['tester'], NOW),
                          [{'build': 'b6926fe', 'file': 'loads.json', 'login': 'tester'}])

    def test_failures_that_did_not_stop_archicad_are_not_stops(self):
        result = Result ([Row ('walls.json', 'result.ok', False), Row ('loads.json', 'scratch project', False)])
        self.assertEqual (stops.Stops ([result], ['tester'], NOW), [])

    def test_a_stop_no_check_file_is_named_for_is_not_read(self):
        result = Result ([Row ('walls.json', 'result.ok', True),
                          {'check': 'Archicad', 'step': '-', 'what': 'crash', 'ok': False, 'detail': 'closed', 'file': None}])
        self.assertEqual (stops.Stops ([result], ['tester'], NOW), [])

    def test_only_trusted_and_recent_results_count(self):
        self.assertEqual (stops.Stops ([Crashed (login='someone')], ['tester'], NOW), [])
        self.assertEqual (len (stops.Stops ([Crashed (login='someone', association='MEMBER')], [], NOW)), 1)
        self.assertEqual (stops.Stops ([Crashed (hoursAgo=stops.HOURS + 1)], ['tester'], NOW), [])

    def test_other_comments_are_not_results(self):
        comment = {'user': {'login': 'tester'}, 'author_association': 'OWNER',
                   'created_at': '2026-12-09T11:00:00Z', 'body': 'Thanks! | x | `crash` | y |'}
        self.assertEqual (stops.Stops ([comment], [], NOW), [])


class BlameTest (unittest.TestCase):
    def test_the_members_of_the_build_at_their_heads(self):
        blamed = stops.Blame (stops.Stops ([Crashed ()], ['tester'], NOW),
                              {'b6926fe': Message ({'3834': HEAD, '3807': OTHER})})
        self.assertEqual (blamed, [{'number': 3834, 'sha': HEAD, 'file': 'loads.json', 'build': 'b6926fe'},
                                   {'number': 3807, 'sha': OTHER, 'file': 'loads.json', 'build': 'b6926fe'}])

    def test_an_older_build_without_heads_blames_nobody(self):
        old = 'Combined test build of 2 pull request(s)\n\n#3834 #3807\n\nMade by test_bundle.yml; never merged.'
        self.assertEqual (stops.Blame (stops.Stops ([Crashed ()], ['tester'], NOW), {'b6926fe': old}), [])
        self.assertEqual (stops.Blame (stops.Stops ([Crashed ()], ['tester'], NOW), {}), [])

    def test_the_cli_writes_both_steps(self):
        folder = tempfile.mkdtemp ()
        comments, messages = os.path.join (folder, 'c.json'), os.path.join (folder, 'm.json')
        with open (comments, 'w', encoding='utf-8') as file:
            json.dump ([Crashed ()], file)
        with open (messages, 'w', encoding='utf-8') as file:
            json.dump ({'b6926fe': Message ({'3834': HEAD})}, file)
        script = os.path.join (TOOLS, 'bundle_stops.py')
        found = subprocess.run ([sys.executable, '-I', script, comments, 'Tester, other', '2026-12-09T12:00:00Z'],
                                capture_output=True, text=True, check=True).stdout
        stopsFile = os.path.join (folder, 's.json')
        with open (stopsFile, 'w', encoding='utf-8') as file:
            file.write (found)
        blamed = subprocess.run ([sys.executable, '-I', script, 'blame', stopsFile, messages],
                                 capture_output=True, text=True, check=True).stdout
        self.assertEqual (json.loads (blamed), [{'number': 3834, 'sha': HEAD, 'file': 'loads.json', 'build': 'b6926fe'}])


if __name__ == '__main__':
    unittest.main ()
