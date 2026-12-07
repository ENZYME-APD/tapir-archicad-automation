"""Tests of tools/generate_community_data.py's incremental reading: the state of the last run and
reading only what changed since, on GitHub and on Discord (both faked here).

    python -m unittest discover tools/tests
"""

import datetime
import pathlib
import sys
import unittest
from unittest import mock

TOOLS = pathlib.Path (__file__).resolve ().parent.parent
sys.path.insert (0, str (TOOLS))

import generate_community_data as community  # noqa: E402

REPO = 'ENZYME-APD/tapir-archicad-automation'


def issue (number, created, login, closed=False, pull=False, merged=None, body=''):
    item = {'number': number, 'created_at': created, 'user': {'login': login},
            'state': 'closed' if closed else 'open', 'body': body}
    if pull:
        item['pull_request'] = {'merged_at': merged}
    return item


class GitHubTest (unittest.TestCase):

    def test_items_are_updated_and_reports_counted (self):
        first = [issue (1, '2026-10-01T10:00:00Z', 'ana', closed=True),
                 issue (2, '2026-10-02T10:00:00Z', 'bob', pull=True, body='Fixes #1'),
                 issue (3, '2026-10-03T10:00:00Z', 'github-actions[bot]', closed=True)]
        with mock.patch.object (community, 'github_pages', return_value=first) as pages:
            items = community.read_items (REPO, None, None)
        self.assertNotIn ('since=', pages.call_args[0][1])
        self.assertEqual (items['1'], {'created': '2026-10-01T10:00:00Z', 'login': 'ana', 'closed': True})
        self.assertEqual (items['2'], {'created': '2026-10-02T10:00:00Z', 'login': 'bob', 'pull': True})
        self.assertEqual (community.count_reports (items), {})  # #2 is not merged yet

        # The next day: #2 was merged, and only what changed is read.
        later = [issue (2, '2026-10-02T10:00:00Z', 'bob', closed=True, pull=True, merged='2026-10-04T08:00:00Z',
                        body='Fixes #1, and see owner/other#3')]
        with mock.patch.object (community, 'github_pages', return_value=later) as pages:
            items = community.read_items (REPO, items, '2026-10-03T03:00:00Z')
        self.assertIn ('since=2026-10-03T03:00:00Z', pages.call_args[0][1])
        self.assertEqual (items['2']['fixes'], [1])
        opened, merged, pull_authors, reports = community.read_github (items)
        self.assertEqual (sorted (login for _, login in opened), ['ana', 'github-actions[bot]'])
        self.assertEqual (merged, ['2026-10-04T08:00:00Z'])
        self.assertEqual (pull_authors, [('2026-10-02T10:00:00Z', 'bob')])
        self.assertEqual (reports, {'ana': 1})

    def test_tests_add_to_the_previous_ones (self):
        comment = lambda login, number, body: {'user': {'login': login}, 'body': body,
                                               'issue_url': f'https://api.github.com/repos/{REPO}/issues/{number}'}
        new = [comment ('ana', 12, 'tapir-test: PASS'), comment ('ana', 12, 'tapir-test: PASS again'),
               comment ('bob', 13, 'Looks good'), comment ('tapir-bot[bot]', 14, 'tapir-test: FAIL')]
        with mock.patch.object (community, 'github_pages', return_value=new) as pages:
            tested = community.count_tests (REPO, {'ana': [10]}, '2026-10-03T03:00:00Z')
        self.assertIn ('since=2026-10-03T03:00:00Z', pages.call_args[0][1])
        self.assertEqual (tested, {'ana': [10, 12]})

    def test_each_address_is_looked_up_once (self):
        samples = {'github:ana': 'a1', 'email:bob@example.com': 'b1', 'email:old@example.com': 'c1'}
        known = {community.address_digest ('github:ana'): 'Ana'}
        answers = {'b1': {'author': {'login': 'bob'}}, 'c1': {'author': None}}
        with mock.patch.object (community, 'request_json', side_effect=lambda url, headers: (answers[url.rsplit ('/', 1)[-1]], {})) as get:
            logins, stored = community.commit_logins (REPO, samples, known)
        self.assertEqual (get.call_count, 2)  # ana was known
        self.assertEqual (logins, {'github:ana': 'Ana', 'email:bob@example.com': 'bob'})
        self.assertEqual (stored[community.address_digest ('email:old@example.com')], '')
        self.assertNotIn ('bob@example.com', repr (stored))


class FakeDiscord:
    """A server with channels and threads, answering the requests read_messages makes: messages
    newest first, 100 at a time, before or after an id, as Discord does."""

    def __init__ (self):
        self.next_id = 1000
        self.channels = {'10': {'id': '10', 'type': 0}, '20': {'id': '20', 'type': 15}}
        self.messages = {'10': []}  # channel or thread id -> [(id, timestamp, author, bot)]
        self.active, self.archived = [], {'10': [], '20': []}
        self.requests = []

    def post (self, place, author, timestamp, bot=False):
        self.next_id += 1
        self.messages.setdefault (place, []).append ((str (self.next_id), timestamp, author, bot))

    def thread (self, thread_id, parent, archived_at=None):
        thread = {'id': thread_id, 'parent_id': parent, 'thread_metadata': {'archive_timestamp': archived_at or ''}}
        self.messages.setdefault (thread_id, [])
        if archived_at:
            self.archived[parent].insert (0, thread)  # newest archived first
        else:
            self.active.append (thread)

    def with_last (self, place):
        last = self.messages.get (place['id'])
        return dict (place, last_message_id=last[-1][0] if last else None)

    def get (self, path, token=None):
        self.requests.append (path)
        if path.endswith ('/channels'):
            return [self.with_last (c) for c in self.channels.values ()]
        if path.endswith ('/threads/active'):
            return {'threads': [self.with_last (t) for t in self.active]}
        if '/threads/archived/public' in path:
            channel = path.split ('/')[2]
            threads = [self.with_last (t) for t in self.archived[channel]]
            if 'before=' in path:
                before = path.split ('before=')[1]
                threads = [t for t in threads if t['thread_metadata']['archive_timestamp'] < before]
            return {'threads': threads[:2], 'has_more': len (threads) > 2}
        place = path.split ('/')[2]
        rows = self.messages[place]
        if 'after=' in path:
            after = int (path.split ('after=')[1])
            rows = [r for r in rows if int (r[0]) > after][:100]
        elif 'before=' in path:
            before = int (path.split ('before=')[1])
            rows = [r for r in rows if int (r[0]) < before][-100:]
        else:
            rows = rows[-100:]
        return [{'id': i, 'timestamp': t, 'author': {'id': a, 'bot': b}} for i, t, a, b in reversed (rows)]


class DiscordTest (unittest.TestCase):

    def test_only_what_is_new_is_read (self):
        server = FakeDiscord ()
        for n in range (250):
            server.post ('10', 'u1' if n % 2 else 'u2', f'2026-10-{1 + n // 10:02d}T10:00:00+00:00')
        server.post ('10', 'bot', '2026-10-28T10:00:00+00:00', bot=True)
        server.thread ('30', '20', archived_at='2026-10-20T00:00:00+00:00')
        server.post ('30', 'u3', '2026-10-19T10:00:00+00:00')
        server.thread ('31', '10')
        server.post ('31', 'u1', '2026-10-29T10:00:00+00:00')
        with mock.patch.object (community, 'discord_get', side_effect=server.get):
            messages, newest = community.read_messages ('1', 'token')
        self.assertEqual (len (messages), 252)  # the bot's message left out
        self.assertEqual (len ({author for _, author in messages}), 3)
        self.assertNotIn ('u1', repr (messages))  # authors are keyed hashes, not ids

        # The next day: two new messages in the channel, one in a new archived thread; thread 30
        # and 31 have nothing new and are not read.
        server.post ('10', 'u4', '2026-11-01T09:00:00+00:00')
        server.post ('10', 'u1', '2026-11-01T09:30:00+00:00')
        server.thread ('32', '20', archived_at='2026-11-01T12:00:00+00:00')
        server.post ('32', 'u2', '2026-11-01T11:00:00+00:00')
        server.requests.clear ()
        since = datetime.datetime (2026, 10, 31, 3, tzinfo=datetime.timezone.utc)
        with mock.patch.object (community, 'discord_get', side_effect=server.get):
            new, newest = community.read_messages ('1', 'token', newest, since)
        self.assertEqual (sorted (t for t, _ in new), ['2026-11-01T09:00:00+00:00', '2026-11-01T09:30:00+00:00',
                                                      '2026-11-01T11:00:00+00:00'])
        read = [r for r in server.requests if '/messages' in r]
        self.assertEqual (len (read), 2)  # channel 10 after its newest, and the new thread 32
        self.assertTrue (any ('after=' in r for r in read))
        self.assertFalse (any (r.startswith ('/channels/30/') or r.startswith ('/channels/31/') for r in server.requests))

        # Nothing new: no message is read at all.
        server.requests.clear ()
        with mock.patch.object (community, 'discord_get', side_effect=server.get):
            new, _ = community.read_messages ('1', 'token', newest, since)
        self.assertEqual (new, [])
        self.assertFalse ([r for r in server.requests if '/messages' in r])

    def test_archived_threads_stop_at_the_last_run (self):
        server = FakeDiscord ()
        for day in range (1, 7):
            server.thread (f'4{day}', '10', archived_at=f'2026-10-0{day}T00:00:00+00:00')
        with mock.patch.object (community, 'discord_get', side_effect=server.get):
            every = community.archived_threads ('10', 'token')
            newer = community.archived_threads ('10', 'token', datetime.datetime (2026, 10, 4, tzinfo=datetime.timezone.utc))
        self.assertEqual (len (every), 6)
        self.assertEqual ([t['id'] for t in newer], ['46', '45', '44'])


class StateTest (unittest.TestCase):

    def test_parts_expire_and_keep_their_time_when_incomplete (self):
        stamp = datetime.datetime (2026, 12, 5, 3, 17, tzinfo=datetime.timezone.utc)
        fresh = {'readAt': '2026-12-04T03:17:00Z', 'fullAt': '2026-11-20T03:17:00Z', 'items': {}}
        old = dict (fresh, fullAt='2026-11-01T03:17:00Z')
        ok = lambda part: isinstance (part['items'], dict)
        self.assertEqual (community.part ({'github': fresh}, 'github', stamp, ok), fresh)
        self.assertEqual (community.part ({'github': old}, 'github', stamp, ok), {})  # a full read is due
        self.assertEqual (community.part ({'github': {'readAt': 'x', 'fullAt': 'y', 'items': {}}}, 'github', stamp, ok), {})
        self.assertEqual (community.since_of (fresh), '2026-12-03T03:17:00Z')

        done = community.stamped (fresh, stamp, {'items': {'1': {}}})
        self.assertEqual ((done['readAt'], done['fullAt']), ('2026-12-05T03:17:00Z', '2026-11-20T03:17:00Z'))
        failed = community.stamped (fresh, stamp, {'items': {}}, complete=False)
        self.assertEqual (failed['readAt'], '2026-12-04T03:17:00Z')
        self.assertIsNone (community.stamped ({}, stamp, {'items': {}}, complete=False))
        first = community.stamped ({}, stamp, {'items': {}})
        self.assertEqual (first['fullAt'], '2026-12-05T03:17:00Z')


class TopContributorsTest (unittest.TestCase):

    def test_two_accounts_of_one_person_are_counted_together (self):
        top = community.top_contributors ([], {}, {}, {'stef-anl': 1}, {'Ste-Fan-L': 24, 'Stef-anL': 10})
        self.assertEqual (top, [{'name': 'Ste-Fan-L', 'login': 'Ste-Fan-L', 'commits': 0, 'reports': 1, 'tests': 34}])


if __name__ == '__main__':
    unittest.main ()
