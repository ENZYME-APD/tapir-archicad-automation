"""Tests of tools/generate_user_map.py's reading of Discord: a run that reads only what is new since
the last one places everyone as a run that reads everything does (Discord and the place lookups
faked here).

    python -m unittest discover tools/tests
"""

import datetime
import json
import pathlib
import sys
import tempfile
import unittest
from unittest import mock

TOOLS = pathlib.Path (__file__).resolve ().parent.parent
sys.path.insert (0, str (TOOLS))

import generate_community_data as community  # noqa: E402
import generate_user_map as user_map  # noqa: E402

WELCOME, GENERAL, FORUM = '10', '11', '20'
PLACES = {  # what the fake Nominatim knows: name -> (country, code, kind)
    'slovenia': ('Slovenia', 'SI', 'country'), 'germany': ('Germany', 'DE', 'country'),
    'maribor': ('Slovenia', 'SI', 'city'), 'braunschweig': ('Germany', 'DE', 'city'),
    'espoo': ('Finland', 'FI', 'city'), 'pune': ('India', 'IN', 'city'), 'lyon': ('France', 'FR', 'city'),
    'porto': ('Portugal', 'PT', 'city'), 'oslo': ('Norway', 'NO', 'city'),
}


def nominatim (query, feature):
    """The first known name in the query, as Nominatim answers it."""
    for word in (w.strip (',.').lower () for w in query.split ()):
        if word in PLACES:
            country, code, kind = PLACES[word]
            if (kind == 'country') != (feature == 'country'):
                continue
            return {'addresstype': kind, 'name': word.title (), 'namedetails': {'name': word.title ()},
                    'address': {'country': country, 'country_code': code.lower ()}, 'lat': '1.0', 'lon': '2.0'}
    return None


class FakeDiscord:
    """A server answering the requests the map makes: channels, threads and messages, newest first,
    100 at a time, before or after an id, as Discord does."""

    def __init__ (self):
        self.next_id = 1000
        self.channels = {WELCOME: {'id': WELCOME, 'type': 0, 'name': 'welcome-and-rules'},
                         GENERAL: {'id': GENERAL, 'type': 0, 'name': 'general'},
                         FORUM: {'id': FORUM, 'type': 15, 'name': 'help'}}
        self.messages = {WELCOME: [], GENERAL: []}
        self.active, self.archived = [], {WELCOME: [], GENERAL: [], FORUM: []}
        self.requests = []

    def post (self, place, author, content, where=None):
        self.next_id += 1
        message = {'id': str (self.next_id), 'channel_id': place, 'timestamp': '2026-11-01T10:00:00+00:00',
                   'content': content, 'author': {'id': author, 'bot': bool (where)}}
        if where:
            message['interaction_metadata'] = {'name': 'where', 'user': {'id': where}}
        self.messages.setdefault (place, []).append (message)

    def thread (self, thread_id, parent):
        self.messages.setdefault (thread_id, [])
        self.active.append ({'id': thread_id, 'parent_id': parent, 'thread_metadata': {'archive_timestamp': ''}})

    def with_last (self, place):
        last = self.messages.get (place['id'])
        return dict (place, last_message_id=last[-1]['id'] if last else None)

    def get (self, path, token=None):
        self.requests.append (path)
        if path == '/users/@me/guilds':
            return [{'id': '1'}]
        if path.endswith ('/channels'):
            return [self.with_last (c) for c in self.channels.values ()]
        if path.endswith ('/threads/active'):
            return {'threads': [self.with_last (t) for t in self.active]}
        if '/threads/archived/public' in path:
            return {'threads': [], 'has_more': False}
        rows = self.messages[path.split ('/')[2]]
        if 'after=' in path:
            after = int (path.split ('after=')[1].split ('&')[0])
            rows = [r for r in rows if int (r['id']) > after][:100]
        elif 'before=' in path:
            before = int (path.split ('before=')[1].split ('&')[0])
            rows = [r for r in rows if int (r['id']) < before][-100:]
        else:
            rows = rows[-100:]
        return list (reversed (rows))


def run (server, state=None, overrides=None, now='2026-12-05T03:17:00Z', lookup=None):
    """One run: (user-map.json, user-map-state.json, the requests made)."""
    server.requests.clear ()
    with tempfile.TemporaryDirectory () as folder:
        folder = pathlib.Path (folder)
        argv = ['generate_user_map.py', '--out', str (folder / 'map.json'), '--state-out', str (folder / 'state.json')]
        if state:
            (folder / 'old-state.json').write_text (json.dumps (state))
            argv += ['--state', str (folder / 'old-state.json')]
        stamp = datetime.datetime.fromisoformat (now.replace ('Z', '+00:00'))
        with mock.patch.object (sys, 'argv', argv), \
                mock.patch.object (community, 'discord_get', side_effect=server.get), \
                mock.patch.object (community, 'discord_token', return_value='token'), \
                mock.patch.object (community, 'now', return_value=stamp), \
                mock.patch.object (user_map, 'nominatim', side_effect=lookup or nominatim), \
                mock.patch.object (user_map, 'load_json', side_effect=lambda path, default: (
                    overrides or {}) if path == user_map.OVERRIDES else json.loads (pathlib.Path (path).read_text ())
                    if path and pathlib.Path (path).exists () else default):
            user_map.main ()
        written = folder / 'state.json'
        return (json.loads ((folder / 'map.json').read_text ()),
                json.loads (written.read_text ()) if written.exists () else None, list (server.requests))


def places (data):
    return {(p['name'], p['people']) for p in data['places']}


class MapTest (unittest.TestCase):

    def setUp (self):
        server = self.server = FakeDiscord ()
        server.post (WELCOME, 'u1', "Hi all, I'm from Oslo")  # before the question: a statement
        server.post (WELCOME, 'admin', 'Where are you from? Tell us!')
        server.post (WELCOME, 'u2', 'Germany, Braunschweig')
        server.post (WELCOME, 'u3', 'You are the best! I am from Slovenia, Maribor')
        server.post (WELCOME, 'u4', 'Somewhere nice')  # an answer that cannot be placed
        for n in range (150):
            server.post (GENERAL, f'x{n % 7}', 'nothing about places here')
        server.post (GENERAL, 'u5', 'Hello from Pune.')
        server.thread ('30', FORUM)
        server.post ('30', 'u6', 'I live in Espoo and I love it')
        server.post (GENERAL, 'u7', "I'm in Paris for a conference")  # a passing mention: not counted

    def test_a_run_reads_only_what_is_new_and_places_as_a_full_read (self):
        server = self.server
        first, state, _ = run (server)
        self.assertEqual (places (first), {('Oslo', 1), ('Braunschweig', 1), ('Maribor', 1), ('Pune', 1), ('Espoo', 1)})
        self.assertNotIn ('u1', json.dumps (state))  # people are kept as keyed hashes, not ids
        self.assertNotIn ('Hi all', json.dumps (state))  # nor are the texts of their messages,
        self.assertNotIn ('Somewhere', json.dumps (state))  # nor what could not be placed
        self.assertIn ('Germany, Braunschweig', json.dumps (state))  # only the place that placed them

        # The next day: u1 answers the question, u2 moves (only their latest says where they are),
        # u5 uses /where, u6 removes themselves, and u8 says where they are in the forum thread.
        server.post (WELCOME, 'u1', 'Lyon')
        server.post (GENERAL, 'u2', 'Greetings from Porto')  # an answer outranks a statement: still Braunschweig
        server.post (WELCOME, 'u3', 'Now I live in Lyon, France')
        server.post (GENERAL, 'bot', '📍 Added **Oslo**, Norway to the Tapir map.', where='u5')
        server.post (GENERAL, 'bot', 'Removed from the Tapir map.', where='u6')
        server.post ('30', 'u8', 'Hello from Espoo too')
        second, state, requests = run (server, state, now='2026-12-06T03:17:00Z')
        full, _, _ = run (server, now='2026-12-06T03:17:00Z')
        self.assertEqual (places (second), places (full))
        self.assertEqual (places (second), {('Lyon', 2), ('Braunschweig', 1), ('Oslo', 1), ('Espoo', 1)})
        reads = [r for r in requests if '/messages' in r]
        self.assertEqual (len (reads), 3)  # each place with something new, once, from its last message
        self.assertTrue (all ('after=' in r for r in reads))

        # Nothing new: no message is read, and the map stays the same.
        third, state, requests = run (server, state, now='2026-12-07T03:17:00Z')
        self.assertEqual (places (third), places (full))
        self.assertFalse ([r for r in requests if '/messages' in r])

    def test_everything_is_read_again_when_the_rules_change_or_a_question_is_asked (self):
        server = self.server
        _, state, _ = run (server)
        # An override changes how a message is read: everything is read again.
        u4 = next (m['id'] for m in server.messages[WELCOME] if m['author']['id'] == 'u4')
        data, state, requests = run (server, state, overrides={u4: 'Porto, Portugal'}, now='2026-12-06T03:17:00Z')
        self.assertIn (('Porto', 1), places (data))
        self.assertTrue (any (r.endswith ('/messages?limit=100') for r in requests))  # from the start
        self.assertEqual (state['map']['fullAt'], '2026-12-06T03:17:00Z')

        # The question is asked again: the answers before it count as statements now.
        server.post (WELCOME, 'admin', 'Newcomers: where are you from?')
        server.post (WELCOME, 'u9', 'Pune')
        data, state, _ = run (server, state, overrides={u4: 'Porto, Portugal'}, now='2026-12-07T03:17:00Z')
        full, _, _ = run (server, overrides={u4: 'Porto, Portugal'}, now='2026-12-07T03:17:00Z')
        self.assertEqual (places (data), places (full))
        self.assertEqual (state['map']['fullAt'], '2026-12-07T03:17:00Z')
        self.assertNotIn (('Braunschweig', 1), places (data))  # "Germany, Braunschweig" is no statement

    def test_a_failed_lookup_is_tried_again_on_the_next_run (self):
        server = self.server
        def down (query, feature):
            if 'espoo' in query.lower ():
                raise user_map.urllib.error.URLError ('down')
            return nominatim (query, feature)
        _, state, _ = run (server)
        server.post (GENERAL, 'u10', 'Greetings from Espoo, Finland')
        with mock.patch ('sys.stderr'):
            data, unwritten, _ = run (server, state, now='2026-12-06T03:17:00Z', lookup=down)
        self.assertNotIn (('Espoo', 2), places (data))
        self.assertIsNone (unwritten)  # it would keep the words of u10's message
        data, _, requests = run (server, state, now='2026-12-07T03:17:00Z')
        self.assertIn (('Espoo', 2), places (data))
        self.assertEqual (len ([r for r in requests if '/messages' in r]), 1)  # read again from the previous state


if __name__ == '__main__':
    unittest.main ()
