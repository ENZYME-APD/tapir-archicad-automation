"""Write traffic.json, the repository's GitHub traffic kept day by day.

GitHub's Insights > Traffic shows, for the repository's pages on github.com (not the website, which
GitHub Pages serves without any statistics), the views and unique visitors per day, the clones per
day, and the top ten referring sites and pages of the last 14 days, and forgets everything older.
This reads those same numbers through GitHub's traffic API and keeps them: GitHub's totals only,
never anything about a visitor. .github/workflows/site_data.yml runs it daily and by hand.

    {"version": 1,
     "generatedAt": "2026-12-07T03:17:00Z",
     "days": {"2026-12-06": {"views": 412, "visitors": 160, "clones": 38, "cloners": 21}, ...},
     "snapshots": [{"date": "2026-12-07",
                    "referrers": [{"site": "Google", "views": 1250, "visitors": 872}, ...],
                    "paths": [{"path": "/releases", "title": "Releases ...", "views": 1999, "visitors": 1339}, ...]},
                   ...]}

days: per day (UTC), GitHub's views, unique visitors, clones and unique cloners; each run replaces
the days GitHub still has (the newest one is still counting) and keeps the older ones, so the
record never shrinks. snapshots: one per day, the top referring sites and pages of the 14 days
before it, as GitHub lists them (a later run of the same day replaces that day's). A path is
given under the repository, "/releases" for github.com/<repo>/releases.

Reading traffic needs a token with administration read access to the repository (a fine-grained
token with "Administration: Read-only"), which the workflow's own token cannot have: the workflow
passes the TRAFFIC_TOKEN secret as GITHUB_TOKEN. A previous file that cannot be read stops the
run, writing nothing, so the record is never replaced by one that starts today.

    python tools/generate_traffic_data.py --repo ENZYME-APD/tapir-archicad-automation \
        --previous previous-traffic.json --out out/traffic.json
"""

import argparse
import json
import os
import sys

from generate_community_data import GITHUB_API, now, request_json


def github_traffic (repo, path):
    headers = {'Accept': 'application/vnd.github+json', 'X-GitHub-Api-Version': '2022-11-28',
               'Authorization': 'Bearer ' + os.environ['GITHUB_TOKEN']}
    answer, _ = request_json (f'{GITHUB_API}/repos/{repo}/traffic/{path}', headers)
    return answer


def update (previous, repo, today, fetch=github_traffic):
    """previous with GitHub's current numbers merged in."""
    days = dict (previous.get ('days', {}))
    for path, count, unique in (('views?per=day', 'views', 'visitors'), ('clones?per=day', 'clones', 'cloners')):
        key = path.split ('?') [0]
        for item in fetch (repo, path) [key]:
            day = days.setdefault (item['timestamp'] [:10], {})
            day[count] = item['count']
            day[unique] = item['uniques']
    prefix = '/' + repo
    referrers = [{'site': item['referrer'], 'views': item['count'], 'visitors': item['uniques']}
                 for item in fetch (repo, 'popular/referrers')]
    paths = []
    for item in fetch (repo, 'popular/paths'):
        path = item['path']
        if path.lower ().startswith (prefix.lower ()):
            path = path[len (prefix):] or '/'
        paths.append ({'path': path, 'title': item.get ('title', ''), 'views': item['count'], 'visitors': item['uniques']})
    snapshots = [s for s in previous.get ('snapshots', []) if s.get ('date') != today]
    snapshots.append ({'date': today, 'referrers': referrers, 'paths': paths})
    snapshots.sort (key=lambda s: s['date'])
    return {'version': 1, 'days': {d: days[d] for d in sorted (days)}, 'snapshots': snapshots}


def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n') [0])
    parser.add_argument ('--repo', required=True)
    parser.add_argument ('--previous', help='the previous traffic.json, when there is one')
    parser.add_argument ('--out', required=True)
    args = parser.parse_args ()
    if not os.environ.get ('GITHUB_TOKEN'):
        sys.exit ('GITHUB_TOKEN is not set: reading traffic needs a token with administration read access')
    previous = {}
    if args.previous and os.path.exists (args.previous):
        with open (args.previous, encoding='utf-8') as file:
            previous = json.load (file)
    started = now ()
    data = update (previous, args.repo, started.strftime ('%Y-%m-%d'))
    data['generatedAt'] = started.strftime ('%Y-%m-%dT%H:%M:%SZ')
    os.makedirs (os.path.dirname (os.path.abspath (args.out)), exist_ok=True)
    with open (args.out, 'w', encoding='utf-8', newline='\n') as file:
        json.dump (data, file, ensure_ascii=False, indent=1)
        file.write ('\n')
    latest = data['snapshots'] [-1]
    print (f'{len (data["days"])} days kept; top referrer: '
           + (f'{latest["referrers"][0]["site"]} {latest["referrers"][0]["views"]}' if latest['referrers'] else 'none'))


if __name__ == '__main__':
    main ()
