"""Tests of tools/generate_sponsors.py: who is asked about, what GitHub's answer means, and that a failed
call takes no link away. No network: GitHub's answers are made up here.

    python -m unittest discover tools/tests
"""

import contextlib
import io
import json
import os
import pathlib
import sys
import tempfile
import unittest
from unittest import mock

ROOT = pathlib.Path (__file__).resolve ().parent.parent.parent
sys.path.insert (0, str (ROOT / 'tools'))

import generate_sponsors as sponsors  # noqa: E402

COMMUNITY = {'topContributors': [{'name': 'janedoe', 'login': 'janedoe'}, {'name': 'No Account'},
                                 {'name': 'Zoé', 'login': 'zoe'}, {'name': 'x', 'login': 'bad login"'}]}


def catalogue ():
    return {'version': 1, 'scripts': [
        {'slug': 'a', 'author': {'name': 'Jane Doe', 'github': 'JaneDoe'}},
        {'slug': 'b', 'author': {'name': 'On Discord', 'discord': 'zoe'}},
        {'slug': 'c', 'author': {'name': 'Private', 'github': 'private'}}]}


def github (pages, errors=None):
    """GitHub, where pages is {login: whether they have a Sponsors page}; anyone else has no account."""
    def ask (query, variables):
        data = {}
        for key, login in variables.items ():
            shown = pages.get (login.lower ())
            data['p' + key[1:]] = None if shown is None else {'hasSponsorsListing': shown}
        return {'data': data, **({'errors': errors} if errors else {})}
    return ask


def fails (query, variables):
    raise OSError ('no network')


class Sponsors (unittest.TestCase):

    def run_main (self, ask, previous=None):
        """(sponsors.json or None, catalogue.json) of a run."""
        with tempfile.TemporaryDirectory () as folder:
            path = lambda name: os.path.join (folder, name)   # noqa: E731
            for name, data in (('community', COMMUNITY), ('catalogue', catalogue ()), ('previous', previous)):
                if data is not None:
                    sponsors.write_json (path (name), data)
            arguments = ['x', '--community', path ('community'), '--catalogue', path ('catalogue'),
                         '--previous', path ('previous'), '--out', path ('out')]
            with mock.patch.object (sys, 'argv', arguments), contextlib.redirect_stdout (io.StringIO ()):
                sponsors.main (ask)
            return sponsors.read_json (path ('out'), None), sponsors.read_json (path ('catalogue'), None)

    def test_only_people_with_a_page_are_listed (self):
        data, scripts = self.run_main (github ({'janedoe': True, 'zoe': False}))
        self.assertEqual ([p['login'].lower () for p in data['people']], ['janedoe'])
        self.assertEqual ([s['author'].get ('sponsors') for s in scripts['scripts']], [True, None, None])

    def test_a_real_name_wins_over_a_login (self):
        people = sponsors.credited_people (COMMUNITY, catalogue (), [])
        self.assertEqual (people['janedoe'][1], 'Jane Doe')
        self.assertEqual (sorted (people), ['janedoe', 'private', 'zoe'])

    def test_a_failed_call_keeps_the_links (self):
        previous = {'version': 1, 'people': [{'login': 'janedoe', 'name': 'Jane Doe'}, {'login': 'left', 'name': 'Left'}]}
        for ask in (fails, github ({'zoe': True}, errors=[{'type': 'RATE_LIMITED'}]), lambda q, v: {'message': 'Bad credentials'}):
            data, scripts = self.run_main (ask, previous)
            self.assertEqual ([p['login'].lower () for p in data['people']], ['janedoe'])
            self.assertTrue (scripts['scripts'][0]['author']['sponsors'])

    def test_the_query_asks_only_what_a_workflow_token_may_read (self):
        # sponsorsListing answered FORBIDDEN, "Resource not accessible by integration", on the first live run.
        asked = []
        sponsors.with_sponsors_page (['zoe'], lambda q, v: asked.append (q) or github ({}) (q, v))
        self.assertIn ('hasSponsorsListing', asked[0])
        self.assertNotIn ('sponsorsListing', asked[0])
        with self.assertRaises (ValueError):
            sponsors.with_sponsors_page (['zoe'], github ({'zoe': True}, errors=[{'type': 'FORBIDDEN'}]))

    def test_a_failed_first_run_writes_nothing (self):
        data, scripts = self.run_main (fails)
        self.assertIsNone (data)
        self.assertEqual (scripts, catalogue ())

    def test_an_account_that_is_gone_is_no_failure (self):
        found = sponsors.with_sponsors_page (['gone', 'zoe'], github ({'zoe': True}, errors=[{'type': 'NOT_FOUND'}]))
        self.assertEqual (found, {'zoe'})

    def test_everyone_is_asked_in_batches (self):
        logins = [f'person{i}' for i in range (sponsors.BATCH + 3)]
        self.assertEqual (sponsors.with_sponsors_page (logins, github ({login: True for login in logins})), set (logins))

    def test_the_about_page_is_read (self):
        people = dict (sponsors.about_people ((ROOT / 'docs' / 'about' / 'index.html').read_text (encoding='utf-8')))
        self.assertGreater (len (people), 20)
        self.assertEqual (people['kovacsv'], 'Viktor Kovács')
        self.assertEqual (people['agmurf'], 'agmurf')


if __name__ == '__main__':
    unittest.main ()
