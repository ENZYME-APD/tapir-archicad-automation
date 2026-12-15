"""The comment marketplace_thanks.yml posts once a merged marketplace script is listed."""

import os
import sys
import unittest

TOOLS = os.path.dirname (os.path.dirname (os.path.abspath (__file__)))
sys.path.insert (0, TOOLS)
import marketplace_thanks as thanks  # noqa: E402

REPO = 'ENZYME-APD/tapir-archicad-automation'
MERGE = 'a' * 40
OTHER = 'b' * 40
LOG = f'commit {MERGE}\n\nmarketplace/wall-cladding/listing.json\n'


def Script (slug='wall-cladding', name='Wall Cladding', github='author-login'):
    author = {'name': 'An Author'}
    if github:
        author['github'] = github
    return {'slug': slug, 'name': name, 'author': author}


def Pull (number=10, login='author-login', kind='User', ref='marketplace/wall-cladding', repo='someone/fork', merge=MERGE):
    return {'number': number, 'merged_at': '2026-12-15T11:16:38Z', 'merge_commit_sha': merge,
            'user': {'login': login, 'type': kind}, 'head': {'ref': ref, 'repo': {'full_name': repo}}}


class Api:
    """GitHub, as far as run () asks: the pulls of a commit, issues, their comments, and the posts."""

    def __init__ (self, pulls=None, issues=None, comments=None, fail=()):
        self.pulls = pulls or {}
        self.issues = issues or {}
        self.comments = comments or {}
        self.fail = fail
        self.posted = []

    def __call__ (self, path, method='GET', body=None):
        if any (part in path for part in self.fail):
            raise RuntimeError (f'{method} {path}: HTTP 502')
        rest = path[len (f'repos/{REPO}/'):]
        if method == 'POST':
            self.posted.append ((int (rest.split ('/')[1]), body))
            return {}
        if rest.startswith ('commits/'):
            return self.pulls.get (rest.split ('/')[1], [])
        number = int (rest.split ('/')[1].split ('?')[0])
        if '/comments' in rest:
            return self.comments.get (number, [])
        return self.issues[number]


def Run (api, log=LOG, scripts=None, **options):
    lines = []
    result = thanks.run (REPO, log, {'version': 1, 'scripts': scripts if scripts is not None else [Script ()]},
                         api, out=lines.append, **options)
    return result, lines


class AddedListingsTest (unittest.TestCase):
    def test_reads_the_commits_that_added_a_listing (self):
        log = (f'commit {MERGE}\n\nmarketplace/one/listing.json\nmarketplace/two/listing.json\n\n'
               f'commit {OTHER}\nmarketplace/three/listing.json\n')
        self.assertEqual (thanks.added_listings (log), [(MERGE, ['one', 'two']), (OTHER, ['three'])])

    def test_leaves_out_what_is_no_listing_of_a_script_folder (self):
        log = (f'commit {MERGE}\nmarketplace/listing.json\nmarketplace/a/b/listing.json\n'
               'marketplace/Not_A_Slug/listing.json\nmarketplace/one/README.md\n')
        self.assertEqual (thanks.added_listings (log), [])

    def test_a_path_before_any_commit_is_ignored (self):
        self.assertEqual (thanks.added_listings ('marketplace/one/listing.json\n'), [])


class CommentTest (unittest.TestCase):
    def test_a_persons_pull_request_is_thanked_on_it_with_every_link (self):
        api = Api (pulls={MERGE: [Pull ()]})
        (posted, failed), _ = Run (api)
        self.assertEqual ((posted, failed), (1, 0))
        number, body = api.posted[0]
        self.assertEqual (number, 10)
        self.assertTrue (body.startswith (thanks.MARKER + '\n@author-login: thank you for sharing **Wall Cladding**.'))
        self.assertIn ('https://archicad-api.com/scripts/?s=wall-cladding', body)
        self.assertIn (f'https://github.com/{REPO}/tree/main/marketplace/wall-cladding', body)
        self.assertIn ('*Tapir > Script Manager...*', body)

    def test_the_listings_author_and_the_opener_are_both_mentioned_once (self):
        api = Api (pulls={MERGE: [Pull (login='Opener')]})
        Run (api)
        self.assertIn ('@author-login @Opener: thank you', api.posted[0][1])
        api = Api (pulls={MERGE: [Pull (login='Author-Login')]})
        Run (api)
        self.assertIn ('\n@author-login: thank you', api.posted[0][1])

    def test_a_shared_script_of_the_issue_bot_is_thanked_on_its_issue (self):
        pull = Pull (login=thanks.BOT, kind='Bot', ref='claude/issue-7-wall-cladding', repo=REPO)
        issue = {'number': 7, 'user': {'login': 'sharer', 'type': 'User'}, 'labels': [{'name': 'script-share'}]}
        api = Api (pulls={MERGE: [pull]}, issues={7: issue})
        Run (api, scripts=[Script (github='sharer')])
        number, body = api.posted[0]
        self.assertEqual (number, 7)
        self.assertIn ('@sharer: thank you for sharing **Wall Cladding**.', body)

    def test_a_requested_script_says_it_is_ready_on_the_issue (self):
        pull = Pull (login=thanks.BOT, kind='Bot', ref='claude/issue-7-wall-cladding', repo=REPO)
        issue = {'number': 7, 'user': {'login': 'asker', 'type': 'User'}, 'labels': [{'name': 'enhancement'}]}
        api = Api (pulls={MERGE: [pull]}, issues={7: issue})
        Run (api, scripts=[Script (github='asker')])
        number, body = api.posted[0]
        self.assertEqual (number, 7)
        self.assertIn ('@asker: **Wall Cladding**, the script this issue asked for, is ready. It is merged', body)
        self.assertNotIn ('thank you for sharing', body)

    def test_an_issue_a_bot_opened_mentions_nobody (self):
        pull = Pull (login=thanks.BOT, kind='Bot', ref='claude/issue-7-wall-cladding', repo=REPO)
        issue = {'number': 7, 'user': {'login': thanks.BOT, 'type': 'Bot'}, 'labels': [{'name': 'script-share'}]}
        api = Api (pulls={MERGE: [pull]}, issues={7: issue})
        Run (api, scripts=[Script (github=None)])
        body = api.posted[0][1]
        self.assertIn ('\nThank you for sharing **Wall Cladding**.', body)
        self.assertNotIn ('@', body)

    def test_a_claude_branch_of_a_fork_or_of_a_person_is_no_bot_pull_request (self):
        for pull in (Pull (login=thanks.BOT, kind='Bot', ref='claude/issue-7-x', repo='someone/fork'),
                     Pull (login='person', ref='claude/issue-7-x', repo=REPO)):
            api = Api (pulls={MERGE: [pull]}, issues={7: {'number': 7, 'user': {'login': 'x', 'type': 'User'}, 'labels': []}})
            Run (api)
            self.assertEqual (api.posted[0][0], 10)

    def test_several_scripts_of_one_pull_request_get_one_comment (self):
        log = f'commit {MERGE}\nmarketplace/one/listing.json\nmarketplace/two/listing.json\n'
        api = Api (pulls={MERGE: [Pull ()]})
        Run (api, log=log, scripts=[Script ('one', 'One'), Script ('two', 'Two', github='second')])
        self.assertEqual (len (api.posted), 1)
        body = api.posted[0][1]
        self.assertIn ('@author-login @second: thank you for sharing **One**, **Two**. They are merged', body)
        self.assertIn ('scripts/?s=one', body)
        self.assertIn ('scripts/?s=two', body)

    def test_what_is_no_login_is_not_mentioned_and_a_name_cannot_mention_or_format (self):
        api = Api (pulls={MERGE: [Pull (login='ok-login')]})
        Run (api, scripts=[Script (name='Wall @everyone [x](http://e) **`Cladding`**', github='not a login @x')])
        body = api.posted[0][1]
        self.assertIn ('\n@ok-login: thank you for sharing **Wall everyone xhttp://e Cladding**.', body)
        self.assertNotIn ('@everyone', body)
        self.assertNotIn ('not a login', body)


class WhenTest (unittest.TestCase):
    def test_once_per_pull_request (self):
        said = [{'user': {'login': thanks.BOT}, 'body': thanks.MARKER + '\nthank you'}]
        api = Api (pulls={MERGE: [Pull ()]}, comments={10: said})
        (posted, failed), lines = Run (api)
        self.assertEqual ((posted, failed, api.posted), (0, 0, []))
        self.assertIn ('already said', lines[0])

    def test_someone_elses_comment_with_the_marker_does_not_count (self):
        said = [{'user': {'login': 'someone'}, 'body': thanks.MARKER}]
        api = Api (pulls={MERGE: [Pull ()]}, comments={10: said})
        Run (api)
        self.assertEqual (len (api.posted), 1)

    def test_a_script_the_catalogue_does_not_list_waits (self):
        api = Api (pulls={MERGE: [Pull ()]})
        (posted, failed), lines = Run (api, scripts=[])
        self.assertEqual ((posted, failed, api.posted), (0, 0, []))
        self.assertIn ('not in the catalogue yet', lines[0])

    def test_a_commit_without_a_merged_pull_request_gets_nothing (self):
        closed = dict (Pull (), merged_at=None)
        api = Api (pulls={MERGE: [closed]})
        (posted, failed), _ = Run (api)
        self.assertEqual ((posted, failed, api.posted), (0, 0, []))

    def test_the_pull_request_whose_merge_the_commit_is_wins (self):
        api = Api (pulls={MERGE: [Pull (number=3, merge=OTHER), Pull (number=4)]})
        Run (api)
        self.assertEqual (api.posted[0][0], 4)

    def test_a_dry_run_posts_nothing (self):
        api = Api (pulls={MERGE: [Pull ()]})
        (posted, _), lines = Run (api, dry_run=True)
        self.assertEqual ((posted, api.posted), (1, []))
        self.assertIn ('#10 would get:', lines[0])

    def test_a_failed_call_skips_that_pull_request_only (self):
        log = f'commit {MERGE}\nmarketplace/one/listing.json\ncommit {OTHER}\nmarketplace/two/listing.json\n'
        api = Api (pulls={MERGE: [Pull ()], OTHER: [Pull (number=11, merge=OTHER)]}, fail=(f'commits/{MERGE}',))
        (posted, failed), lines = Run (api, log=log, scripts=[Script ('one'), Script ('two')])
        self.assertEqual ((posted, failed), (1, 1))
        self.assertEqual (api.posted[0][0], 11)
        self.assertTrue (lines[0].startswith ('::warning::'))

    def test_at_most_the_given_number_of_comments_a_run (self):
        log = f'commit {MERGE}\nmarketplace/one/listing.json\ncommit {OTHER}\nmarketplace/two/listing.json\n'
        api = Api (pulls={MERGE: [Pull ()], OTHER: [Pull (number=11, merge=OTHER)]})
        (posted, _), _ = Run (api, log=log, scripts=[Script ('one'), Script ('two')], maximum=1)
        self.assertEqual ((posted, len (api.posted)), (1, 1))


if __name__ == '__main__':
    unittest.main ()
