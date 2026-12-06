"""Write user-map.json, the places on the Community page's map of where Tapir is used.

People say where they are on Discord; this reads it and places them on the map by town. Only the
town, its country, its coordinates and the number of people there are published: never a name, a
user id or the text of a message.

Which messages count, per person (by their Discord account, never written out):
  1. An answer to the location question in the welcome channel: every message posted in that
     channel after the question (the latest message there asking where people are from, found by
     QUESTION; USER_MAP_SINCE, a message id, sets it by hand) counts as it is ("Pontevedra",
     "Germany, Braunschweig", "You are the best! ... I am from Slovenia, Maribor").
  2. Elsewhere, in every text, announcement and forum channel and thread the bot can read, at any
     time, only a clear statement counts: "I'm from ...", "I live in ...", "based in ...",
     "living in ...", "hello from ...", "greetings from ...". A passing mention ("I'm in Paris for
     a conference") does not.
  0. The /where slash command (tools/discord-where/), in any channel: the app's public answer
     names the town in **bold** for the person who used it, and "Removed from the Tapir map."
     takes them off. It comes before everything else.
  A person's latest /where wins; without one, their latest answer in the welcome channel; without
  one, their latest statement elsewhere. A message that cannot be placed is left out (the run prints how many).

Placing: OpenStreetMap's Nominatim (one request per second, as its usage policy asks): a bare
country name as that country ("Italy", not Italy, Texas), anything else as a town, else a country. What it found is kept in the "geocode" section of the file and carried
over from the previous run (--previous), so a place is looked up once.

Corrections: tools/user_map_overrides.json maps a message id (Discord: right-click the message,
Copy Message ID) to the place it means ("Maribor, Slovenia"), or to null to leave it out.

Reading only what is new: user-map-state.json (--state, --state-out) keeps, per person (by a hash
of their Discord id keyed with the bot token, never the id), only the place that placed them (the
phrase it was found by, as in "geocode"), and how far each channel and thread was read, so a run
reads only the messages since the last one. Everything is read again every 28 days (an edited or
deleted message), when the state is missing, when this script, the overrides, USER_MAP_CHANNEL or
USER_MAP_SINCE changed, when the question is asked again, and with --full.

The bot needs the Message Content Intent (Discord Developer Portal > the app > Bot) to read the
text of messages; without it, every message reads as empty and the map stays as it was. The token
is DISCORD_STATS_TOKEN, else DISCORD_BOT_TOKEN, as for generate_community_data.py.

    python tools/generate_user_map.py --previous previous-map.json --state previous-map-state.json \
        --state-out out/user-map-state.json --out out/user-map.json

Writes:
    {"version": 1, "generatedAt": "2026-11-11T03:17:00Z",
     "totals": {"people": 7, "places": 7, "countries": 5},
     "places": [{"name": "Maribor", "country": "Slovenia", "countryCode": "SI",
                 "lat": 46.56, "lon": 15.65, "people": 1}, ...],
     "countries": [{"name": "Germany", "code": "DE", "people": 3}, ...],
     "geocode": {"maribor, slovenia": {...} or null, ...}}
"""

import argparse
import hashlib
import json
import os
import re
import sys
import time
import unicodedata
import urllib.error
import urllib.parse
import urllib.request

sys.path.insert (0, os.path.dirname (os.path.abspath (__file__)))
import generate_community_data as community  # noqa: E402  (the Discord helpers)

NOMINATIM = 'https://nominatim.openstreetmap.org/search'
GEOCODE_VERSION = 2  # raise when the lookup rules change, so cached lookups are made again
WELCOME_CHANNEL = os.environ.get ('USER_MAP_CHANNEL') or 'welcome-and-rules'
QUESTION = re.compile (r'where\s+(are\s+)?(you|everyone|people)\s+(are\s+)?(from|based|living)|where\s+are\s+the\s+users', re.I)
OVERRIDES = os.path.join (os.path.dirname (os.path.abspath (__file__)), 'user_map_overrides.json')

# A clear statement of where someone is, and the place after it (up to the end of the sentence).
STATEMENT = re.compile (
    r"\b(?:i\s*['’]?\s*a?m\s+(?:originally\s+)?from|i\s+come\s+from|i\s+(?:currently\s+)?live\s+in|"
    r"living\s+in|(?:i\s*['’]?\s*a?m\s+)?based\s+in|(?:hello|hi|hey|greetings|cheers|regards)\s+from|"
    r"here\s+from|writing\s+from)\s+(?P<place>[^.!?\n;()]{2,60})", re.I)
# In an answer, the place may also follow "from"/"in" without a verb ("From Espoo").
LOOSE = re.compile (r'\b(?:from|in)\s+(?P<place>[^.!?\n;()]{2,60})', re.I)
# Trailing words that are not part of the place ("Paris, France and I love Tapir").
TAIL = re.compile (r'\s+(?:and|but|where|which|who|working|since|for|at|so|currently|now|too|also)\b.*$', re.I)
NOISE = re.compile (r'<a?:\w+:\d+>|<[@#!&]*\d+>|https?://\S+|[\U0001F000-\U0001FFFF☀-➿️‍]')
# Words that are never a place, so "you can get from tapir" is not looked up.
NOT_A_PLACE = re.compile (r'\b(tapir|archicad|grasshopper|rhino|discord|github|claude|python|the website|bim|revit|scratch|home|work|office|today|now)\b', re.I)
PLACE_TYPES = {'city', 'town', 'village', 'municipality', 'hamlet', 'suburb', 'borough', 'city_district',
               'administrative', 'county', 'state', 'province', 'region', 'country', 'island'}


def clean (text):
    text = NOISE.sub (' ', text or '')
    return re.sub (r'\s+', ' ', text).strip (' ,.!-:')


def trim_place (place):
    place = TAIL.sub ('', place).strip (' ,.!-:')
    words = place.split ()
    return ' '.join (words[:6]) if 0 < len (words) <= 8 else ''


def candidates (text, answer):
    """The phrases of a message that may name a place, best first. answer: a reply to the question."""
    text = clean (text)
    found = [trim_place (m.group ('place')) for m in STATEMENT.finditer (text)]
    if answer:
        found += [trim_place (m.group ('place')) for m in LOOSE.finditer (text)]
        if len (text.split ()) <= 6:
            found.append (text)
    seen, result = set (), []
    for phrase in found:
        key = phrase.lower ()
        if phrase and key not in seen and not NOT_A_PLACE.search (phrase):
            seen.add (key)
            result.append (phrase)
    return result


# ---- placing ----

last_request = [0.0]


def nominatim (query, feature):
    wait = 1.1 - (time.time () - last_request[0])
    if wait > 0:
        time.sleep (wait)
    last_request[0] = time.time ()
    params = urllib.parse.urlencode ({'q': query, 'format': 'jsonv2', 'limit': 1, 'addressdetails': 1, 'namedetails': 1,
                                      'accept-language': 'en', 'featureType': feature})
    data, _ = community.request_json (NOMINATIM + '?' + params, {})
    return data[0] if data else None


def place_of (hit, feature):
    address = hit.get ('address') or {}
    kind = hit.get ('addresstype') or hit.get ('type') or ''
    if kind not in PLACE_TYPES:
        return None
    country = address.get ('country')
    code = (address.get ('country_code') or '').upper ()
    if not country or not code:
        return None
    if feature == 'country':
        name = country
    else:
        # The town by its own name (Braunschweig, not Brunswick); the country in English.
        # Only in Latin letters: Pune, not पुणे.
        local = (hit.get ('namedetails') or {}).get ('name') or ''
        if any (ch.isalpha () and 'LATIN' not in unicodedata.name (ch, '') for ch in local):
            local = ''
        name = (local if hit.get ('addresstype') in ('city', 'town', 'village', 'municipality', 'hamlet') else None) or (address.get ('city') or address.get ('town') or address.get ('village') or address.get ('municipality')
                or address.get ('county') or address.get ('state') or hit.get ('name') or country)
    # Two decimals (about 1 km): the town, never a street.
    return {'name': name, 'country': country, 'countryCode': code,
            'lat': round (float (hit['lat']), 2), 'lon': round (float (hit['lon']), 2), 'kind': feature}


def fold (text):
    text = unicodedata.normalize ('NFKD', text or '').lower ()
    return re.sub (r'[^a-z]', '', ''.join (c for c in text if not unicodedata.combining (c)))


def same_name (phrase, *names):
    """Whether the phrase is just one of these names ("the Netherlands", "Türkiye ")."""
    words = fold (re.sub (r'^\s*the\s+', '', phrase, flags=re.I))
    return any (words and words == fold (name) for name in names if name)


def geocode (phrase, cache):
    key = unicodedata.normalize ('NFKC', phrase).lower ()
    if key in cache:
        return cache[key]
    place = None
    try:
        # A bare country name is the country, not a town of that name ("Italy" is not Italy, Texas).
        hit = nominatim (phrase, 'country')
        country = place_of (hit, 'country') if hit else None
        # Any of the country's names counts: "Holland", "Czech Republic", "Türkiye", "España".
        names = [country['country'], hit.get ('name')] + list ((hit.get ('namedetails') or {}).values ()) if country else []
        if country and same_name (phrase, *names):
            place = country
        else:
            hit = nominatim (phrase, 'settlement')
            place = (place_of (hit, 'settlement') if hit else None) or country
    except (urllib.error.URLError, KeyError, ValueError) as error:
        print (f'Not placed now ({error}), tried again on the next run: {phrase!r}', file=sys.stderr)
        return None  # not cached: a failed request is not "no such place"
    cache[key] = place
    return place


# ---- Discord ----

def where_user (message):
    """The id of the person whose /where command a bot message answers, else None."""
    if not message['author'].get ('bot'):
        return None
    meta = message.get ('interaction_metadata') or {}
    legacy = message.get ('interaction') or {}
    if meta.get ('name') == 'where' or legacy.get ('name') == 'where':
        return (meta.get ('user') or legacy.get ('user') or {}).get ('id')
    return None


WHERE_PLACE = re.compile (r'\*\*(?P<town>[^*]{1,60})\*\*(?P<country>,\s*[^.\n<]{1,60})?')


def where_place (message):
    """'remove', the place a /where answer names ("Maribor, Slovenia"), or None."""
    content = message.get ('content') or ''
    if 'Removed from the Tapir map' in content:
        return 'remove'
    match = WHERE_PLACE.search (content)
    return (match.group ('town') + (match.group ('country') or '')).strip () if match else None


def kept (message):
    """What is read of a message: its id, channel or thread, author and text, and for the answer
    to a /where command, whose it is; nothing of a bot's other messages."""
    where = where_user (message)
    if message['author'].get ('bot') and not where:
        return None
    return {'id': message['id'], 'channel': message.get ('channel_id'), 'author': message['author']['id'],
            'where': where, 'content': message.get ('content') or ''}


def guild_of (token):
    guild = os.environ.get ('DISCORD_GUILD_ID') or ''
    if not guild:
        guilds = community.discord_get ('/users/@me/guilds', token)
        if not guilds:
            raise RuntimeError ('the bot is in no server')
        guild = guilds[0]['id']
    return guild


def welcome_of (guild, token):
    """The id of the welcome channel, where the location question is asked, or None."""
    channels = community.discord_get (f'/guilds/{guild}/channels', token)
    welcome = next ((c for c in channels if c.get ('type') in (0, 5) and c.get ('name') == WELCOME_CHANNEL), None)
    if not welcome:
        print (f'No channel named {WELCOME_CHANNEL!r}: only statements in other channels count.', file=sys.stderr)
    return welcome['id'] if welcome else None


def question_of (messages, welcome):
    """The id of the location question: USER_MAP_SINCE, else the latest message asking it in the
    welcome channel, else None."""
    since = os.environ.get ('USER_MAP_SINCE') or ''
    if since:
        return since
    asked = [m for m in messages if m['channel'] == welcome and QUESTION.search (m['content'])]
    return max (asked, key=lambda m: int (m['id']))['id'] if asked else None


# ---- what each person said ----
#
# For each person (by a hash of their Discord id, as generate_community_data.py keeps them) the
# state keeps what may place them, so a run needs to read only the messages since the last one:
#   "where": the place their latest /where answer names, or "remove";
#   "answers", "statements": per answer to the question and per statement elsewhere, newest
#   first, up to the one that places them: the phrase that placed them, [] for an answer that
#   could not be placed, None for a message an override leaves out. A new message comes with
#   all its candidate places, and settle reduces it to that.

def add_messages (people, messages, token, welcome, question, overrides):
    """Adds the messages, oldest first, to what each person said."""
    for message in sorted (messages, key=lambda m: int (m['id'])):
        if message['where']:
            place = where_place (message)
            if place:
                people.setdefault (community.author_key (token, message['where']), {})['where'] = place
            continue
        if question and int (message['id']) == int (question):
            continue
        answer = bool (question and message['channel'] == welcome and int (message['id']) > int (question))
        if message['id'] in overrides:
            phrases = [overrides[message['id']]] if overrides[message['id']] else None
        else:
            phrases = candidates (message['content'], answer) or []
            if not phrases:
                continue
        person = people.setdefault (community.author_key (token, message['author']), {})
        person.setdefault ('answers' if answer else 'statements', []).insert (0, phrases)


def settle (people, cache):
    """(the place of each person (latest /where first, then answers to the question, then
    statements elsewhere, each latest first), how many answers could not be placed, whether a
    lookup failed).

    Keeps of what each person said only what can still decide, and no more of their words than
    the place: the phrase that placed them, older messages and lower groups dropped; newer
    messages that could not be placed as [] (an answer, still counted as not placed) or dropped (a
    statement). A message whose lookup failed keeps its phrases, but then the state is not
    written (see main), so they never reach site-data."""
    chosen, unplaced, failed = {}, 0, False
    for key, person in people.items ():
        if 'where' in person:
            place = None if person['where'] == 'remove' else geocode (person['where'], cache)
            if person['where'] != 'remove' and not place:
                unplaced += 1
            chosen[key] = place
            person.pop ('answers', None)
            person.pop ('statements', None)
            continue
        for group in ('answers', 'statements'):
            kept = []
            for phrases in person.get (group) or []:
                if phrases is None:
                    chosen[key] = None  # left out on purpose
                    kept.append (None)
                    break
                found = next ((phrase for phrase in phrases if geocode (phrase, cache)), None)
                if found:
                    chosen[key] = geocode (found, cache)
                    kept.append ([found])
                    break
                if group == 'answers':
                    unplaced += 1
                pending = [phrase for phrase in phrases if unicodedata.normalize ('NFKC', phrase).lower () not in cache]
                failed = failed or bool (pending)
                if pending or group == 'answers':
                    kept.append (phrases if pending else [])
            if kept:
                person[group] = kept
            else:
                person.pop (group, None)
            if key in chosen:
                if group == 'answers':
                    person.pop ('statements', None)
                break
    return chosen, unplaced, failed


# ---- assembling ----

def assemble (chosen):
    """The places and countries with their counts."""
    people = [p for p in chosen.values () if p]
    places, countries = {}, {}
    for place in people:
        key = (place['name'], place['countryCode'])
        entry = places.setdefault (key, {k: place[k] for k in ('name', 'country', 'countryCode', 'lat', 'lon')})
        entry['people'] = entry.get ('people', 0) + 1
        if place['kind'] == 'country':
            entry['countryOnly'] = True
        country = countries.setdefault (place['countryCode'], {'name': place['country'], 'code': place['countryCode'], 'people': 0})
        country['people'] += 1
    order = lambda e: (-e['people'], e['name'])  # noqa: E731
    return {
        'totals': {'people': len (people), 'places': len (places), 'countries': len (countries)},
        'places': sorted (places.values (), key=order),
        'countries': sorted (countries.values (), key=order),
    }


def load_json (path, default):
    if path and os.path.exists (path):
        try:
            with open (path, encoding='utf-8') as file:
                return json.load (file)
        except ValueError:
            pass
    return default


def write_json (path, data):
    os.makedirs (os.path.dirname (os.path.abspath (path)), exist_ok=True)
    with open (path, 'w', encoding='utf-8') as file:
        json.dump (data, file, ensure_ascii=False, indent=1)
        file.write ('\n')


STATE_VERSION = 1


def rules_key (overrides):
    """A fingerprint of what decides how a message is read: this script, the overrides, the
    welcome channel's name and USER_MAP_SINCE. When it changes, everything is read again."""
    with open (os.path.abspath (__file__), 'rb') as file:
        source = file.read ()
    rules = json.dumps ([overrides, WELCOME_CHANNEL, os.environ.get ('USER_MAP_SINCE') or ''], sort_keys=True)
    return hashlib.sha256 (source + rules.encode ()).hexdigest ()[:16]


def read_people (token, state, stamp, overrides):
    """(people, new state part, number of messages read, whether one had text, whether everything
    was read), reading only what is new since the state's last run when it is still good, else
    everything."""
    guild = guild_of (token)
    welcome = welcome_of (guild, token)
    rules = rules_key (overrides)
    check = lambda s: (s['guild'] == guild and s['key'] == community.token_key (token) and s['rules'] == rules  # noqa: E731
                       and s['welcome'] == welcome and 'question' in s and isinstance (s['people'], dict)
                       and isinstance (s['newest'], dict))
    previous = community.part (state, 'map', stamp, check)
    while True:
        print (f'Discord: reading what is new since {community.since_of (previous)}' if previous else 'Discord: reading everything')
        messages, newest = community.read_messages (
            guild, token, previous.get ('newest'),
            community.parse_time (community.since_of (previous)) if previous else None, kept)
        if previous:
            if os.environ.get ('USER_MAP_SINCE') or not question_of (messages, welcome):
                question = previous['question']
                break
            previous = {}  # the question was asked again: the answers before it are statements now
            continue
        question = question_of (messages, welcome)
        break
    people = json.loads (json.dumps (previous.get ('people') or {}))
    add_messages (people, messages, token, welcome, question, overrides)
    values = {'guild': guild, 'key': community.token_key (token), 'rules': rules, 'welcome': welcome,
              'question': question, 'newest': newest, 'people': people}
    return (people, community.stamped (previous, stamp, values), len (messages), any (m['content'] for m in messages),
            not previous)


def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n')[0])
    parser.add_argument ('--previous', help='the previous user-map.json, for its places and lookups')
    parser.add_argument ('--state', help="the previous run's user-map-state.json: only what changed since is read")
    parser.add_argument ('--state-out', help='where to write the new user-map-state.json')
    parser.add_argument ('--full', action='store_true', help='read everything again, whatever --state holds')
    parser.add_argument ('--out', required=True)
    args = parser.parse_args ()

    previous = load_json (args.previous, {})
    cache = previous.get ('geocode') if isinstance (previous.get ('geocode'), dict) else {}
    if previous.get ('geocodeVersion') != GEOCODE_VERSION:
        cache = {}  # looked up by older rules: look them up again
    overrides = {str (k): v for k, v in load_json (OVERRIDES, {}).items () if not str (k).startswith ('_')}
    state = load_json (args.state, {}) if not args.full else {}
    state = state if isinstance (state, dict) and state.get ('version') == STATE_VERSION else {}

    token = community.discord_token ()
    if not token:
        print ('No Discord bot token: user-map.json not written.', file=sys.stderr)
        return
    stamp = community.now ()
    try:
        people, part, read, text, full = read_people (token, state, stamp, overrides)
    except (urllib.error.URLError, KeyError, ValueError, RuntimeError) as error:
        print (f'Discord not read, user-map.json not written: {error}', file=sys.stderr)
        return
    if not text and (read >= 10 if not full else read):
        # The Message Content Intent is off: every text reads as empty. Keep the previous map and
        # state. (A few new messages may all be pictures.)
        print ('Discord messages have no text: turn on the Message Content Intent of the bot. '
               'user-map.json not written.', file=sys.stderr)
        return

    chosen, unplaced, failed = settle (people, cache)
    data = assemble (chosen)
    data = dict ({'version': 1, 'generatedAt': stamp.strftime ('%Y-%m-%dT%H:%M:%SZ')}, **data,
                 geocodeVersion=GEOCODE_VERSION, geocode=dict (sorted (cache.items ())))
    write_json (args.out, data)
    if failed:
        # The state would keep the words of the messages not placed yet: leave the previous one,
        # so the next run reads them again and tries once more.
        print ('A place lookup failed: the state is not written, the next run reads those messages again.', file=sys.stderr)
    elif args.state_out:
        write_json (args.state_out, {'version': STATE_VERSION, 'map': part})
    where = sum (1 for p in people.values () if 'where' in p)
    answered = sum (1 for p in people.values () if p.get ('answers'))
    print (f"{data['totals']['people']} people in {data['totals']['places']} places and "
           f"{data['totals']['countries']} countries ({read} messages read); {where} people used /where and "
           f"{answered} answered the question, {unplaced} answers not placed (see tools/user_map_overrides.json).")


if __name__ == '__main__':
    main ()
