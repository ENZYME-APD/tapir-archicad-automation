"""Find which of the people Tapir credits have a public GitHub Sponsors page, so the website and the
Script Manager can link to it.

    python tools/generate_sponsors.py --community community.json --catalogue out/catalogue.json \
        --previous previous-sponsors.json --out out/sponsors.json

The people: the top contributors of community.json (generate_community_data.py), the authors of the
marketplace scripts in catalogue.json (generate_catalogue.py) and the people the About page lists
(docs/about/index.html), each by their GitHub login. GitHub's GraphQL API says for each whether they have
a Sponsors page anyone can see; a person who set none up, or has not published it, is not listed. So
nobody is asked for a link and nobody keeps a list: who opens a page shows up with the next run, and who
closes it is gone.

It writes sponsors.json, read by docs/community/community.js, by name:

    {"version": 1, "people": [{"login": "janedoe", "name": "Jane Doe"}, ...]}

and adds "sponsors": true to the "author" of each script in catalogue.json (in place) whose author is one of
them, which docs/scripts/scripts.js and the add-on's Script Manager turn into a link. The page's address
is always https://github.com/sponsors/<login>. How much anyone gets, and from whom, is never read.

When GitHub cannot be read, the people of the previous sponsors.json are kept, so a failed call takes no
link away. It needs GITHUB_TOKEN (GraphQL answers nobody without one) and only the standard library.
"""

import argparse
import html
import json
import os
import pathlib
import re
import sys
import unicodedata
import urllib.error
import urllib.request

ROOT = pathlib.Path (__file__).resolve ().parent.parent
GRAPHQL_URL = 'https://api.github.com/graphql'
LOGIN = re.compile (r'^[A-Za-z0-9](?:[A-Za-z0-9-]{0,38})$')
ABOUT_PERSON = re.compile (r'<li><a href="https://github\.com/([A-Za-z0-9-]+)">(.*?)</a></li>')
BATCH = 50   # people per query


def read_json (path, default):
    if not path:
        return default
    try:
        with open (path, encoding='utf-8') as file:
            return json.load (file)
    except FileNotFoundError:
        return default


def about_people (page):
    """[(login, name)] of the people the About page lists with their GitHub account."""
    found = []
    for login, text in ABOUT_PERSON.findall (page):
        name = html.unescape (re.sub (r'<span>.*?</span>|<[^>]+>', '', text)).strip ()
        found.append ((login, name.lstrip ('@') or login))
    return found


def credited_people (community, catalogue, about):
    """{login, lowercase: (login, name)} of everyone credited. A real name wins over a login used as one."""
    people = {}
    entries = [(p.get ('login'), p.get ('name')) for p in community.get ('topContributors', [])]
    entries += [(s.get ('author', {}).get ('github'), s.get ('author', {}).get ('name')) for s in catalogue.get ('scripts', [])]
    for login, name in about + entries:
        if not isinstance (login, str) or not LOGIN.match (login):
            continue
        known = people.get (login.lower ())
        if known is None or known[1].lower () == login.lower ():
            people[login.lower ()] = (login, name if isinstance (name, str) and name.strip () else login)
    return people


def ask_github (query, variables):
    request = urllib.request.Request (GRAPHQL_URL, data=json.dumps ({'query': query, 'variables': variables}).encode (), headers={
        'Authorization': 'Bearer ' + os.environ.get ('GITHUB_TOKEN', ''), 'Content-Type': 'application/json',
        'User-Agent': 'Tapir site data (github.com/ENZYME-APD/tapir-archicad-automation)'})
    with urllib.request.urlopen (request, timeout=30) as response:
        return json.load (response)


def with_sponsors_page (logins, ask=ask_github):
    """The logins, lowercase, that have a public GitHub Sponsors page. An answer that is not complete is an
    error: a person would otherwise lose their link because GitHub could not say."""
    found = set ()
    logins = sorted (logins)
    for start in range (0, len (logins), BATCH):
        batch = logins[start:start + BATCH]
        parameters = ', '.join (f'$l{i}: String!' for i in range (len (batch)))
        fields = ' '.join (f'p{i}: repositoryOwner(login: $l{i}) {{ ... on Sponsorable {{ sponsorsListing {{ isPublic }} }} }}'
                           for i in range (len (batch)))
        answer = ask (f'query({parameters}) {{ {fields} }}', {f'l{i}': login for i, login in enumerate (batch)})
        # A login that is gone (a renamed or deleted account) is no failure; anything else is.
        errors = [e for e in answer.get ('errors') or [] if e.get ('type') != 'NOT_FOUND']
        data = answer.get ('data')
        if errors or not isinstance (data, dict) or any (f'p{i}' not in data for i in range (len (batch))):
            raise ValueError (f'GitHub did not say who has a Sponsors page: {str (errors or answer)[:300]}')
        for i, login in enumerate (batch):
            if (((data[f'p{i}'] or {}).get ('sponsorsListing')) or {}).get ('isPublic') is True:
                found.add (login.lower ())
    return found


def sort_key (person):
    plain = unicodedata.normalize ('NFKD', person['name'])
    return (''.join (c for c in plain if not unicodedata.combining (c)).lower (), person['login'].lower ())


def sponsors_data (people, sponsored):
    listed = [{'login': login, 'name': name} for key, (login, name) in people.items () if key in sponsored]
    return {'version': 1, 'people': sorted (listed, key=sort_key)}


def add_to_catalogue (sponsored, catalogue):
    """Adds "sponsors": true to the author of every script whose author has a public Sponsors page."""
    for script in catalogue.get ('scripts', []):
        author = script.get ('author', {})
        author.pop ('sponsors', None)
        if isinstance (author.get ('github'), str) and author['github'].lower () in sponsored:
            author['sponsors'] = True
    return catalogue


def write_json (path, data):
    with open (path, 'w', encoding='utf-8', newline='\n') as file:
        json.dump (data, file, ensure_ascii=False, indent=2)
        file.write ('\n')


def main (ask=ask_github):
    parser = argparse.ArgumentParser (description=__doc__.split ('\n\n') [0])
    parser.add_argument ('--community', help='community.json, for the top contributors')
    parser.add_argument ('--catalogue', required=True, help='catalogue.json, to whose authors "sponsors" is added in place')
    parser.add_argument ('--previous', help='the previous sponsors.json, kept when GitHub cannot be read')
    parser.add_argument ('--out', required=True, help='where to write sponsors.json')
    args = parser.parse_args ()

    catalogue = read_json (args.catalogue, None)
    if catalogue is None:
        sys.exit (f'{args.catalogue} is missing')
    about = about_people ((ROOT / 'docs' / 'about' / 'index.html').read_text (encoding='utf-8'))
    people = credited_people (read_json (args.community, {}), catalogue, about)
    try:
        sponsored = with_sponsors_page (people, ask)
    except (OSError, ValueError) as error:   # OSError: urllib's errors and a timeout
        previous = read_json (args.previous, None)
        print (f'::warning::Who has a GitHub Sponsors page was not read, so the links stay as they were: {error}')
        if previous is None:
            return
        sponsored = {person['login'].lower () for person in previous.get ('people', [])}
    data = sponsors_data (people, sponsored)
    write_json (args.out, data)
    write_json (args.catalogue, add_to_catalogue (sponsored, catalogue))
    print (f'{len (data["people"])} of {len (people)} people have a GitHub Sponsors page: ' +
           (', '.join (person['login'] for person in data['people']) or '-'))


if __name__ == '__main__':
    main ()
