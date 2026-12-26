"""Write downloads.json, the release download counts and their daily history.

GitHub keeps one running download total per release file and no history of it, no visitor and no
source: only which file was downloaded and how often. .github/workflows/site_data.yml runs this
every hour, so `releases` and `generatedAt` are at most about an hour old, and the first run of each
day (UTC) adds that day's totals to `history`, carried over from the previous downloads.json
(--previous) and never cut; the later runs of the day leave its snapshot, so each step of the
Downloads page's chart is a whole day, as they are the only record of when the
downloads happened (a previous file that cannot be read stops the run, writing nothing); the change between two days is that day's downloads. A download is not a
user: the add-on's auto-update downloads the installer and the add-on file on every update.

    {"version": 1,
     "generatedAt": "2026-12-05T03:17:00Z",
     "releases": [{"tag": "2.1.0", "published": "2026-12-03T07:35:00Z",
                   "files": {"TapirAddOn_AC29_Win": 812, "TapirInstaller_Win": 774,
                             "TapirInstaller_Win_<version>": 20, ...}}, ...],
     "history": [{"date": "2026-12-05", "total": 105230,
                  "files": {"TapirAddOn_AC29_Win": 20811, "TapirInstaller_Win": 16380, ...}}, ...]}

releases: every published release (no drafts, no beta builds, which beta_release.yml publishes as
pre-releases and deletes again), oldest first, with when it was published (to the
second, as releases published on the same day follow one another in it) and each file's downloads.
history: per day, the downloads of all releases summed, in total and per kind of file.
A file's kind is its name without the extension and with the release's version written
"<version>": the versioned installers (TapirInstaller_Win_<version>, #1646) are linked only from
the release page, so they are kept apart from TapirInstaller_Win, which the website, the README
and the add-on's auto-update download, as are the office update scripts' own copies
(TapirInstaller_Win_office, docs/downloads/office/). A total that falls (a release deleted) is a real
drop in the stored counts, not negative downloads.

    python tools/generate_download_data.py --repo ENZYME-APD/tapir-archicad-automation \
        --previous previous-downloads.json --out out/downloads.json
"""

import argparse
import collections
import json
import os
import re
import sys
import urllib.error

from generate_community_data import github_pages, now

VERSION_IN_NAME = re.compile (r'_\d+(\.\d+)+(?=\.[A-Za-z0-9]+$)')


def file_kind (name):
    """'TapirAddOn_AC29_Win.apx' -> 'TapirAddOn_AC29_Win', 'TapirInstaller_Win_2.1.0.exe' ->
    'TapirInstaller_Win_<version>', 'tapir_gh.ghpy' -> 'tapir_gh'."""
    name = VERSION_IN_NAME.sub ('_<version>', name)
    return os.path.splitext (name)[0]


def release_rows (releases):
    """The published releases, oldest first, each with its downloads per kind of file."""
    rows = []
    for release in releases:
        if release.get ('draft') or release.get ('prerelease'):
            continue
        files = collections.Counter ()
        for asset in release.get ('assets', []):
            files[file_kind (asset['name'])] += int (asset['download_count'])
        rows.append ({'tag': release['tag_name'], 'published': release.get ('published_at') or release['created_at'],
                      'files': dict (sorted (files.items ()))})
    return sorted (rows, key=lambda row: row['published'])


def snapshot (rows, today):
    files = collections.Counter ()
    for row in rows:
        files.update (row['files'])
    return {'date': today, 'total': sum (files.values ()), 'files': dict (sorted (files.items ()))}


def previous_history (path):
    """The well-formed days of the previous downloads.json; [] when there is none (the first run).
    A previous file that cannot be read raises ValueError, so that its history, the only record of
    the past downloads, is never replaced by a new one that starts today."""
    if not path or not os.path.exists (path):
        return []
    try:
        with open (path, encoding='utf-8') as file:
            days = json.load (file).get ('history')
    except (OSError, ValueError, AttributeError) as error:
        raise ValueError (f'the previous downloads.json cannot be read: {error}') from error
    if not isinstance (days, list):
        raise ValueError ('the previous downloads.json has no history')
    return [d for d in days if isinstance (d, dict) and isinstance (d.get ('date'), str)
            and isinstance (d.get ('total'), int) and isinstance (d.get ('files'), dict)]


def add_day (history, day):
    """history with today's snapshot added, oldest first, unless the day has one already: the day's
    first run sets it and the hourly runs after it leave it, so two snapshots are a whole day apart."""
    if any (d['date'] == day['date'] for d in history):
        return sorted (history, key=lambda d: d['date'])
    return sorted (history + [day], key=lambda d: d['date'])


def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n')[0])
    parser.add_argument ('--repo', required=True)
    parser.add_argument ('--previous', help='the previous downloads.json, for the history')
    parser.add_argument ('--out', required=True)
    args = parser.parse_args ()

    stamp = now ()
    try:
        history = previous_history (args.previous)
    except ValueError as error:
        print (f'{error}; nothing written, so the previous downloads.json stays.', file=sys.stderr)
        return 1
    try:
        rows = release_rows (github_pages (args.repo, 'releases?'))
    except (urllib.error.URLError, KeyError, ValueError, TypeError) as error:
        # No file is written, so the workflow keeps the previous downloads.json.
        print (f'Release downloads not read: {error}', file=sys.stderr)
        return 1
    day = snapshot (rows, stamp.date ().isoformat ())
    data = {
        'version': 1,
        'generatedAt': stamp.strftime ('%Y-%m-%dT%H:%M:%SZ'),
        'releases': rows,
        'history': add_day (history, day),
    }
    os.makedirs (os.path.dirname (args.out) or '.', exist_ok=True)
    with open (args.out, 'w', encoding='utf-8') as file:
        json.dump (data, file, indent=1, ensure_ascii=False)
        file.write ('\n')
    print (f'{len (rows)} releases, {day["total"]} downloads, {len (data["history"])} days of history')
    return 0


if __name__ == '__main__':
    sys.exit (main ())
