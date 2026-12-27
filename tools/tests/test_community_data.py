"""Tests of tools/generate_community_data.py's incremental reading: the state of the last run and
reading only what changed since, on GitHub and on Discord (both faked here).

    python -m unittest discover tools/tests
"""

import datetime
import json
import os
import pathlib
import subprocess
import sys
import tempfile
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

    def test_the_profile_joins_every_name_of_a_person (self):
        credits = [('2025-04-02T10:00:00+02:00', 'Jane Doe'), ('2026-01-05T10:00:00+01:00', 'Jane Doe'),
                   ('2024-11-20T10:00:00+01:00', 'jdoe')]
        addresses = {'Jane Doe': {'github:janedoe'}, 'jdoe': {'github:janedoe'}}

        def found (built, asked, groups, highlights, releases, parts):
            return {'commands': {'built': built, 'asked': asked}, 'components': {'built': ['Walls'], 'asked': []},
                    'groups': groups, 'highlights': highlights, 'releases': set (releases),
                    'parts': {part: {f'{part}{n}' for n in range (number)} for part, number in parts.items ()},
                    'written': set (), 'assisted': set ()}

        counter = community.collections.Counter
        brought = {
            'Jane Doe': found (['A', 'B', 'C'], [], {'built': counter ({'Element Commands': 2, 'MEP Commands': 1}), 'asked': counter ()},
                               ['New highlight.'], ['1.0.0', '1.1.0'], {'addon': 80, 'website': 3}),
            'jdoe': found (['D'], ['E'], {'built': counter ({'MEP Commands (extended)': 2}), 'asked': counter ({'IFC Commands': 1})},
                           ['Old highlight.', 'New highlight.', 'Oldest.'], ['1.1.0', '1.2.0'], {'addon': 5, 'grasshopper': 2})}
        # What her pull requests brought, under her login: the same commits again, counted once, and the
        # pull requests themselves.
        brought['@janedoe'] = dict (found (['A'], [], {'built': counter (), 'asked': counter ()}, [], [], {'addon': 80}),
                                    merged=4, largest=[(500, 7, 'Big feature'), (90, 8, 'Small fix'), (900, 9, 'Bigger feature'),
                                                       (10, 10, 'Typo'), (0, 11, '')])
        top = community.top_contributors (credits, addresses, {}, {}, {}, brought=brought,
                                          scripts={'janedoe': ['Room Finishes Schedule']})
        self.assertEqual (top, [{
            'name': 'Jane Doe', 'login': 'janedoe', 'commits': 3, 'reports': 0, 'tests': 0,
            'since': '2024-11', 'releases': 3,
            # MEP Commands and its extended group are one area, the one with the most commands.
            'commands': {'built': {'count': 4, 'areas': ['MEP', 'elements']}, 'asked': {'count': 1, 'areas': ['IFC']}},
            'components': {'built': 1}, 'scripts': ['Room Finishes Schedule'],
            'highlights': ['New highlight.', 'Old highlight.'],
            # The website's 3 commits are fewer than a twentieth of 90, the plugin's 2 fewer than 3.
            'parts': ['addon'],
            'pulls': {'count': 4, 'largest': [{'number': 9, 'title': 'Bigger feature'}, {'number': 7, 'title': 'Big feature'},
                                             {'number': 8, 'title': 'Small fix'}]}}])

    def test_the_share_written_with_an_assistant (self):
        def found (written, assisted):
            return {'commands': {'built': [], 'asked': []}, 'components': {'built': [], 'asked': []},
                    'groups': {'built': {}, 'asked': {}}, 'highlights': [], 'releases': set (), 'parts': {},
                    'written': set (written), 'assisted': set (assisted)}
        # One commit under two names counts once: 2 of 3 commits.
        self.assertEqual (community.profile_of ([found ('abc', 'a'), found ('c', 'c')], None, None), {'assisted': 67})
        self.assertEqual (community.profile_of ([found ('abc', '')], None, None), {})
        # Too few commits to say.
        self.assertEqual (community.profile_of ([found ('ab', 'ab')], None, None), {})

    def test_a_person_without_a_profile_has_only_the_counts (self):
        top = community.top_contributors ([], {}, {}, {'reporter': 2}, {}, brought={}, scripts={})
        self.assertEqual (top, [{'name': 'reporter', 'login': 'reporter', 'commits': 0, 'reports': 2, 'tests': 0}])



class RolesTest (unittest.TestCase):

    def test_the_newest_association_counts (self):
        items = {'1': {'created': '2025-01-01T00:00:00Z', 'login': 'Jane', 'association': 'CONTRIBUTOR'},
                 '2': {'created': '2026-01-01T00:00:00Z', 'login': 'jane', 'association': 'COLLABORATOR'},
                 '3': {'created': '2026-02-01T00:00:00Z', 'login': 'bob'}}
        self.assertEqual (community.associations (items), {'jane': 'COLLABORATOR'})

    def test_maintainer_contributor_member (self):
        credits = [('2025-04-02T10:00:00+02:00', 'Jane Doe'), ('2025-05-02T10:00:00+02:00', 'Al')]
        addresses = {'Jane Doe': {'email:jane@example.com'}, 'Al': {'github:al'}}
        roles = {'janedoe': 'MEMBER', 'al': 'CONTRIBUTOR', 'tess': 'NONE'}
        merges = [('2025-02', 'github:someone'), ('2025-06', 'email:jane@example.com'), ('2025-08', 'github:janedoe')]
        top = community.top_contributors (credits, addresses, {'email:jane@example.com': 'janedoe'}, {}, {'tess': 4},
                                          roles=roles, merges=merges)
        found = {t['name']: (t.get ('role'), t.get ('maintainerSince')) for t in top}
        # Jane's first merge is under her address, before the one under her login's no-reply address.
        self.assertEqual (found, {'Jane Doe': ('maintainer', '2025-06'), 'Al': ('contributor', None),
                                  'tess': ('member', None)})

    def test_write_access_outranks_the_association (self):
        credits = [('2025-04-02T10:00:00+02:00', 'Jane'), ('2025-05-02T10:00:00+02:00', 'Al')]
        addresses = {'Jane': {'github:jane'}, 'Al': {'github:al'}}
        # The workflow's token sees Jane, a private member, as a CONTRIBUTOR; her write access says otherwise.
        roles = {'jane': 'CONTRIBUTOR', 'al': 'COLLABORATOR'}
        top = community.top_contributors (credits, addresses, {}, {}, {}, roles=roles, merges=[],
                                          writers={'jane': True, 'al': False})
        self.assertEqual ({t['name']: t['role'] for t in top}, {'Jane': 'maintainer', 'Al': 'contributor'})
        # A login whose access was not read keeps the association's answer.
        top = community.top_contributors (credits, addresses, {}, {}, {}, roles=roles, merges=[], writers={'jane': True})
        self.assertEqual ({t['name']: t['role'] for t in top}, {'Jane': 'maintainer', 'Al': 'maintainer'})

    def test_without_github_no_role (self):
        top = community.top_contributors ([('2025-04-02T10:00:00+02:00', 'Al')], {}, {}, {}, {})
        self.assertNotIn ('role', top[0])

class RepositoryTest (unittest.TestCase):
    """A small repository made here, for what the generator reads from git."""

    def git (self, *args, env=None):
        return subprocess.run (['git', *args], cwd=self.folder, check=True, capture_output=True, text=True,
                               env=dict (os.environ, **(env or {}))).stdout

    def commit (self, author, message, files, day):
        for path, text in files.items ():
            full = pathlib.Path (self.folder, path)
            if text is None:
                full.unlink ()
                continue
            full.parent.mkdir (parents=True, exist_ok=True)
            full.write_text (text, encoding='utf-8')
        self.git ('add', '-A')
        date = f'2026-0{day}-01T12:00:00+00:00'
        self.git ('commit', '-q', '-m', message, env={'GIT_AUTHOR_NAME': author, 'GIT_AUTHOR_EMAIL': author.lower () + '@example.com',
                                                         'GIT_COMMITTER_NAME': 'x', 'GIT_COMMITTER_EMAIL': 'x@example.com',
                                                         'GIT_AUTHOR_DATE': date, 'GIT_COMMITTER_DATE': date})
        return self.git ('rev-parse', 'HEAD').strip ()

    def setUp (self):
        self.temp = tempfile.TemporaryDirectory ()
        self.folder = self.temp.name
        self.git ('init', '-q')
        self.cwd = os.getcwd ()
        self.addCleanup (os.chdir, self.cwd)
        self.addCleanup (self.temp.cleanup)



class AchievementsTest (RepositoryTest):
    """What a person's commits brought."""

    def test_commands_components_scripts_and_notes (self):
        main = community.ADDON_MAIN
        component = community.COMPONENTS + '/Elements/{}Component.cs'
        guid = 'public override Guid ComponentGuid => new Guid ("1");'
        group = 'CommandGroup elementCommands ("Element Commands");\n'
        self.commit ('Ann', 'Add CreateWalls', {main: group + 'RegisterCommand<CreateWallsCommand> (group);\n',
                                                component.format ('CreateWalls'): 'class CreateWallsComponent { ' + guid + ' }'}, 1)
        self.commit ('Claude', 'Add GetWalls\n\nRelease-highlight: GetWalls is new.\n'
                               'Co-authored-by: Bob <bob@example.com>',
                     {main: group + 'RegisterCommand<CreateWallsCommand> (group);\nRegisterCommand<GetWallsCommand> (group);\n',
                      component.format ('Base'): 'public abstract class BaseComponent { ' + guid + ' }',
                      component.format ('Gone'): 'class GoneComponent { ' + guid + ' }'}, 2)
        self.git ('tag', '1.0.0')
        wrong = self.commit ('Bob', 'Fix\n\nRelease-highlight: A wrong line.', {'readme.txt': 'a'}, 3)
        self.commit ('Bob', 'Remove Gone\n\nRelease-withdraw: ' + wrong[:9], {component.format ('Gone'): None}, 4)
        listing = {'name': 'Wall Report', 'author': {'name': 'Bob', 'github': 'Bob-B'}}
        self.commit ('Bob', 'Share a script', {'marketplace/wall-report/listing.json': json.dumps (listing)}, 5)
        self.git ('tag', '1.1.0')
        # Bob moves Ann's component to another folder (git sees a rename): it stays Ann's.
        moved = community.COMPONENTS + '/Walls/CreateWallsComponent.cs'
        pathlib.Path (self.folder, moved).parent.mkdir (parents=True)
        self.git ('mv', component.format ('CreateWalls'), moved)
        self.commit ('Bob', 'Move the wall components', {}, 6)
        # Cara's work merged by Dan, with the highlight written in the merge commit.
        self.git ('checkout', '-q', '-b', 'feature')
        self.commit ('Cara', 'Add a palette button', {'builtin-scripts/button.py': 'x'}, 7)
        self.git ('checkout', '-q', '-')
        self.git ('merge', '-q', '--no-ff', 'feature', '-m', 'Merge feature\n\nRelease-highlight: A new palette button.',
                  env={'GIT_AUTHOR_NAME': 'Dan', 'GIT_AUTHOR_EMAIL': 'dan@example.com', 'GIT_COMMITTER_NAME': 'Dan',
                       'GIT_COMMITTER_EMAIL': 'dan@example.com'})
        os.chdir (self.folder)
        commits, credits, addresses, samples, credited = community.read_commits ()
        brought = community.achievements (credited, community.pull_requests (), {})
        ann, bob = brought['Ann'], brought['Bob']
        self.assertEqual (ann['commands'], {'built': ['CreateWalls'], 'asked': []})
        self.assertEqual (ann['components'], {'built': ['CreateWalls'], 'asked': []})
        self.assertEqual (ann['groups']['built'], {'Element Commands': 1})
        self.assertEqual ({part: len (commits) for part, commits in ann['parts'].items ()}, {'addon': 1, 'grasshopper': 1})
        # The bot wrote GetWalls for Bob's issue: he asked for it. An abstract base and a removed
        # component are not components.
        self.assertEqual (bob['commands'], {'built': [], 'asked': ['GetWalls']})
        self.assertEqual (bob['components'], {'built': [], 'asked': []})
        self.assertEqual (bob['groups']['asked'], {'Element Commands': 1})
        self.assertNotIn ('Claude', brought)
        # Only highlights, and not the one a later commit withdrew.
        self.assertEqual (bob['highlights'], ['GetWalls is new.'])
        self.assertEqual (ann['releases'], {'1.0.0'})
        self.assertEqual (bob['releases'], {'1.0.0', '1.1.0'})
        self.assertEqual (brought['Cara']['highlights'], ['A new palette button.'])
        self.assertNotIn ('Dan', brought)
        self.assertEqual (community.marketplace_authors (), {'bob-b': ['Wall Report']})


class PullRequestsTest (RepositoryTest):
    """What a merged pull request brought is its opener's, also when its commits name no one."""

    def test_the_opener_of_a_pull_request_gets_its_work (self):
        main = community.ADDON_MAIN
        group = 'CommandGroup elementCommands ("Element Commands");\n'
        self.commit ('Ann', 'Start', {main: group, '.gitattributes': 'docs/generated.js linguist-generated\n'}, 1)
        self.git ('checkout', '-q', '-b', 'feature')
        # An assistant wrote the commits (Claude Code): they name no person.
        self.commit ('Claude', 'Add GetWalls', {main: group + 'RegisterCommand<GetWallsCommand> (group);\n',
                                                'docs/page.html': 'a\nb\nc\n', 'docs/generated.js': 'x\n' * 50,
                                                'tools/helper.py': 'y\n' * 90}, 2)
        self.git ('checkout', '-q', '-')
        self.git ('merge', '-q', '--no-ff', 'feature', '-m', 'Merge pull request #12 from owner/feature\n\nAdd GetWalls',
                  env={'GIT_AUTHOR_NAME': 'Ann', 'GIT_AUTHOR_EMAIL': 'ann@example.com', 'GIT_COMMITTER_NAME': 'Ann',
                       'GIT_COMMITTER_EMAIL': 'ann@example.com'})
        self.commit ('Claude', 'Fix a label (#13)', {'docs/page.html': 'a\nb\nc\nd\n'}, 3)
        os.chdir (self.folder)
        pulls = community.pull_requests ()
        self.assertEqual (sorted (pulls), [12, 13])
        # Lines added to what users get: the add-on's 1 and the page's 3, not the generated file's or the tool's.
        self.assertEqual ((pulls[12]['title'], pulls[12]['lines']), ('Add GetWalls', 4))
        self.assertEqual ((pulls[13]['title'], pulls[13]['lines']), ('Fix a label', 1))
        # Ann merged #12: the merge commit is hers.
        self.assertEqual ([key for _, key in community.pull_merges ()], ['email:ann@example.com'])
        commits, credits, addresses, samples, credited = community.read_commits ()
        brought = community.achievements (credited, pulls, {12: 'Jane-Doe', 13: 'github-actions[bot]'})
        jane = brought['@jane-doe']
        self.assertEqual (jane['commands'], {'built': ['GetWalls'], 'asked': []})
        self.assertEqual ((jane['merged'], jane['largest']), (1, [(4, 12, 'Add GetWalls')]))
        self.assertEqual (set (jane['parts']), {'addon', 'website', 'automation'})
        # Both commits of hers an assistant wrote (authored by Claude), the merge left out.
        self.assertEqual ((len (jane['written']), len (jane['assisted'])), (1, 1))
        self.assertNotIn ('@github-actions[bot]', brought)

if __name__ == '__main__':
    unittest.main ()
