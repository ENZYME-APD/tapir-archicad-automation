"""Count how often each marketplace script was downloaded, from jsDelivr's public statistics.

The Script Manager of the add-on installs a marketplace script from the address catalogue.json
gives for its version: the entry file on jsDelivr's CDN at the version's commit
(https://cdn.jsdelivr.net/gh/<repo>@<commit>/marketplace/<slug>/<entry>, tools/generate_catalogue.py).
jsDelivr publishes how many times each file of a package version was requested, per day; this
reads those public numbers and nothing else. Tapir never sees who downloaded a script: no address,
no identifier, nothing is sent from Archicad for it.

    python tools/generate_script_downloads.py --catalogue out/catalogue.json \
        --previous previous-script-downloads.json --out out/script-downloads.json [--offline]

It writes script-downloads.json, the daily counts of every entry file it has ever read:

    {"version": 1, "files": {"<commit>/<path>": {"YYYY-MM-DD": hits, ...}, ...}}

jsDelivr keeps a rolling window (and its numbers trail by about two days), so each run asks for the
last month and merges it day by day into the previous file: a day's number is replaced by the newer
one, and days that left jsDelivr's window are kept, so the counts never shrink. A file read for the
first time is asked for the same month: the scripts were installed from jsDelivr only since the
catalogue gave its addresses, and a longer period may come by month rather than by day. Then it adds "downloads" to each script of catalogue.json (in
place): the sum of every day of every version's entry file, once any script has been downloaded. With --offline it asks jsDelivr nothing
and only adds the previous counts to the catalogue (the hourly and push runs of site_data.yml).

An answer of jsDelivr that is not the expected list of files stops it with an error rather than
writing a wrong count; site_data.yml then keeps the previous file. Standard library only.
"""

import argparse
import json
import re
import sys
import urllib.error
import urllib.request

STATS_URL = 'https://data.jsdelivr.com/v1/stats/packages/gh/{repo}@{commit}/files?period={period}&limit=100&page={page}'
CDN_URL = re.compile (r'^https://cdn\.jsdelivr\.net/gh/(?P<repo>[^/@]+/[^/@]+)@(?P<commit>[0-9a-f]{7,40})/(?P<path>\S+)$')
DATE = re.compile (r'^\d{4}-\d{2}-\d{2}$')
MAX_PAGES = 20


def read_json (path, default):
    try:
        with open (path, encoding='utf-8') as file:
            return json.load (file)
    except FileNotFoundError:
        return default


def fetch_json (url):
    """jsDelivr's answer, or None when it has no statistics for that version (404)."""
    request = urllib.request.Request (url, headers={'User-Agent': 'Tapir site data (github.com/ENZYME-APD/tapir-archicad-automation)'})
    try:
        with urllib.request.urlopen (request, timeout=30) as response:
            return json.load (response)
    except urllib.error.HTTPError as error:
        if error.code == 404:
            return None
        raise


def files_of_commit (repo, commit, period, fetch=fetch_json):
    """{'/path': {date: hits}} of every file of the commit jsDelivr has numbers for."""
    found = {}
    for page in range (1, MAX_PAGES + 1):
        answer = fetch (STATS_URL.format (repo=repo, commit=commit, period=period, page=page))
        if answer is None:
            break
        if not isinstance (answer, list):
            raise ValueError (f'jsDelivr answered {commit} with {type (answer).__name__}, not a list of files')
        for item in answer:
            name = item.get ('name') if isinstance (item, dict) else None
            hits = item.get ('hits') if isinstance (item, dict) else None
            dates = hits.get ('dates') if isinstance (hits, dict) else None
            if not isinstance (name, str) or not isinstance (dates, dict) or \
                    not all (DATE.match (day) and isinstance (count, int) and count >= 0 for day, count in dates.items ()):
                raise ValueError (f'jsDelivr answered {commit} with a file that has no name or daily hits: {str (item)[:200]}')
            found[name] = dates
        if len (answer) < 100:
            break
    return found


def entry_files (catalogue):
    """[(slug, repo, commit, path)] of every version whose address is on jsDelivr's CDN."""
    files = []
    for script in catalogue.get ('scripts', []):
        for version in script.get ('versions', []):
            match = CDN_URL.match (version.get ('url', ''))
            if match:
                files.append ((script['slug'], match['repo'], match['commit'], match['path']))
    return files


def update (counts, catalogue, fetch=fetch_json):
    """counts with the numbers jsDelivr has now merged in."""
    files = counts.setdefault ('files', {})
    commits = {}
    for _, repo, commit, path in entry_files (catalogue):
        commits.setdefault ((repo, commit), []).append (path)
    for (repo, commit), paths in sorted (commits.items ()):
        answer = files_of_commit (repo, commit, 'month', fetch)
        for path in paths:
            days = files.setdefault (f'{commit}/{path}', {})
            days.update (answer.get ('/' + path, {}))
    return counts


def add_to_catalogue (counts, catalogue):
    """Adds "downloads" to every script of catalogue: the hits of all its versions' entry files."""
    totals = {}
    for slug, _, commit, path in entry_files (catalogue):
        totals[slug] = totals.get (slug, 0) + sum (counts.get ('files', {}).get (f'{commit}/{path}', {}).values ())
    # Until anything has been counted the totals say nothing: the catalogue goes out without them,
    # and the Scripts page stays sorted by category instead of showing "0 downloads" everywhere.
    if not any (totals.values ()):
        return catalogue
    for script in catalogue.get ('scripts', []):
        script['downloads'] = totals.get (script['slug'], 0)
    return catalogue


def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n') [0])
    parser.add_argument ('--catalogue', required=True, help='catalogue.json, to which "downloads" is added in place')
    parser.add_argument ('--previous', help='the previous script-downloads.json, when there is one')
    parser.add_argument ('--out', help='where to write script-downloads.json (not written with --offline)')
    parser.add_argument ('--offline', action='store_true', help='ask jsDelivr nothing; only add the previous counts')
    args = parser.parse_args ()

    catalogue = read_json (args.catalogue, None)
    if catalogue is None:
        sys.exit (f'{args.catalogue} is missing')
    counts = read_json (args.previous, {'version': 1, 'files': {}}) if args.previous else {'version': 1, 'files': {}}
    if not args.offline:
        counts = update (counts, catalogue)
        if args.out:
            with open (args.out, 'w', encoding='utf-8', newline='\n') as file:
                json.dump (counts, file, indent=1, sort_keys=True)
                file.write ('\n')
    add_to_catalogue (counts, catalogue)
    with open (args.catalogue, 'w', encoding='utf-8', newline='\n') as file:
        json.dump (catalogue, file, ensure_ascii=False, indent=2)
        file.write ('\n')
    counted = [s for s in catalogue.get ('scripts', []) if 'downloads' in s]
    print ('Downloads: ' + (', '.join (f'{s["slug"]} {s["downloads"]}' for s in counted) if counted else 'none counted yet'))


if __name__ == '__main__':
    main ()
