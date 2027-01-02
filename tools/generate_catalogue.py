"""Write catalogue.json, the list of marketplace scripts the website's Scripts page shows.

docs/scripts/scripts.js reads it from the site-data branch (written there by
.github/workflows/site_data.yml, never on main); its format is described at the top of that file:

    {"version": 1,
     "scripts": [{"slug", "name", "summary", "category", "tags", "author", "license", "entry",
                  "changes", "screenshots", "translations", "readmeLanguages",
                  "versions": [{"version", "archicadVersions", "minTapirVersion", "changelog",
                                "commit", "url", "sha256", "date", "time"}, ...]}, ...]}

Each script is a marketplace/<slug>/ folder of the checked-out commit (see marketplace/README.md):
  - the listing fields are those of its listing.json;
  - changes: the "changes" of the entry file's # /// tapir header ("model", "files", "read-only");
  - screenshots: the PNG and JPG files in its screenshots/ folder, by name, at most 5;
  - translations: the listing's optional "translations", as they are (#4694); readmeLanguages: the
    language codes of its README.<CODE>.md files, sorted, when it has any;
  - per version, commit: the newest commit of the folder at which that version was the newest one
    in listing.json, so the page reads the README, screenshots and code at it; url: the entry file
    on jsDelivr's CDN at that commit (cdn.jsdelivr.net/gh/<repo>@<commit>/...), where the add-on's
    Script Manager downloads it, so jsDelivr's public per-file statistics count the installs
    (tools/generate_script_downloads.py adds them as each script's "downloads", and
    tools/generate_sponsors.py "sponsors": true to an author with a GitHub Sponsors page); sha256: the SHA-256 of the entry file there, which
    the page checks before it shows the code. A version that was never the newest in a commit (it
    was added below a newer one) gets no commit, url or sha256; date: the day (UTC, YYYY-MM-DD) of the
    oldest commit at which that version was the newest, so when it came out, not when its README last
    changed; time: the moment of that commit (UTC, YYYY-MM-DDTHH:MM:SSZ), which orders the versions
    that came out on the same day (the Scripts page's "recently updated" order).
A folder that tools/check_marketplace.py refuses, or that has no commit yet, is left out with a
warning, so one wrong listing never takes the others off the site. Scripts are sorted by slug, and
the file holds no date of its own run (only the versions' commit dates), so it only changes when a
listing does. It needs the full history of
the checkout (git log of each folder) and only the standard library.

    python tools/generate_catalogue.py --repo ENZYME-APD/tapir-archicad-automation --out out/catalogue.json
    python tools/generate_catalogue.py --self-test    # builds a sample repository and checks the output
"""

import argparse
import datetime
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile

sys.path.insert (0, os.path.dirname (os.path.abspath (__file__)))
import check_marketplace  # noqa: E402

ROOT = os.path.dirname (os.path.dirname (os.path.abspath (__file__)))
DEFAULT_REPO = 'ENZYME-APD/tapir-archicad-automation'
SCREENSHOT_EXTENSIONS = ('.png', '.jpg', '.jpeg')


def warn (text):
    print (f'warning: {text}', file=sys.stderr)


def git (root, *args, binary=False):
    """The output of a git command in root; None when it fails (a file missing at a commit)."""
    result = subprocess.run (['git', '-C', root, *args], capture_output=True)
    if result.returncode != 0:
        return None
    return result.stdout if binary else result.stdout.decode ('utf-8')


def listing_at (root, commit, folder):
    text = git (root, 'show', f'{commit}:{folder}/listing.json')
    if text is None:
        return None
    try:
        listing = json.loads (text)
    except ValueError:
        return None
    return listing if isinstance (listing, dict) else None


def newest_version (listing):
    versions = listing.get ('versions') if isinstance (listing, dict) else None
    if not isinstance (versions, list) or not versions or not isinstance (versions[0], dict):
        return None
    version = versions[0].get ('version')
    return version if isinstance (version, str) else None


def version_commits (root, folder):
    """{version: (commit, entry, date, time)}: the newest commit of the folder at which each version was
    the newest, and the day (UTC) and moment (UTC) of the oldest such commit, when that version came out."""
    log = git (root, 'log', '--format=%H %ct', '--', folder)
    found = {}
    first_moment = {}
    for line in (log or '').splitlines ():
        commit, _, timestamp = line.partition (' ')
        listing = listing_at (root, commit, folder)
        version = newest_version (listing)
        if version is None or not isinstance (listing.get ('entry'), str):
            continue
        if version not in found:
            found[version] = (commit, listing['entry'])
        # The log is newest first, so the last moment seen is the oldest commit's.
        first_moment[version] = datetime.datetime.fromtimestamp (int (timestamp), datetime.timezone.utc)
    return {version: (commit, entry, first_moment[version].strftime ('%Y-%m-%d'),
                      first_moment[version].strftime ('%Y-%m-%dT%H:%M:%SZ'))
            for version, (commit, entry) in found.items ()}


def catalogue_entry (root, path, repo):
    """The catalogue entry of one marketplace/<slug>/ folder, or None when it is left out."""
    slug = os.path.basename (path)
    folder = f'marketplace/{slug}'
    errors = check_marketplace.check_folder (path)
    if errors:
        warn (f'{folder} is left out, it does not follow marketplace/README.md: {"; ".join (errors)}')
        return None
    with open (os.path.join (path, 'listing.json'), encoding='utf-8') as file:
        listing = json.load (file)
    commits = version_commits (root, folder)
    if newest_version (listing) not in commits:
        warn (f'{folder} is left out, its newest version has no commit yet')
        return None

    versions = []
    for version in listing['versions']:
        entry = dict (version)
        if version['version'] in commits:
            commit, entry_file, date, moment = commits[version['version']]
            code = git (root, 'show', f'{commit}:{folder}/{entry_file}', binary=True)
            if code is not None:
                entry['commit'] = commit
                entry['url'] = f'https://cdn.jsdelivr.net/gh/{repo}@{commit}/{folder}/{entry_file}'
                entry['sha256'] = hashlib.sha256 (code).hexdigest ()
                entry['date'] = date
                entry['time'] = moment
        versions.append (entry)

    with open (os.path.join (path, listing['entry']), encoding='utf-8') as file:
        header, _ = check_marketplace.read_tapir_header (file.read ())
    shots_dir = os.path.join (path, 'screenshots')
    screenshots = sorted (name for name in os.listdir (shots_dir)
                          if name.lower ().endswith (SCREENSHOT_EXTENSIONS)) if os.path.isdir (shots_dir) else []

    script = {key: listing[key] for key in ('slug', 'name', 'summary', 'category', 'tags', 'author', 'license', 'entry')}
    script['changes'] = header['changes']
    if screenshots:
        script['screenshots'] = screenshots[:check_marketplace.MAX_SCREENSHOTS]
    if listing.get ('translations'):
        script['translations'] = listing['translations']
    readme_languages = sorted (match.group (1) for match in map (check_marketplace.README_PATTERN.match, os.listdir (path))
                               if match and match.group (1) in check_marketplace.LANGUAGES)
    if readme_languages:
        script['readmeLanguages'] = readme_languages
    script['versions'] = versions
    return script


def build_catalogue (root, repo):
    scripts = []
    for path in check_marketplace.script_folders (root):
        script = catalogue_entry (root, path, repo)
        if script is not None:
            scripts.append (script)
    return {'version': 1, 'scripts': scripts}


def write_json (path, data):
    directory = os.path.dirname (path)
    if directory:
        os.makedirs (directory, exist_ok=True)
    with open (path, 'w', encoding='utf-8', newline='\n') as file:
        json.dump (data, file, ensure_ascii=False, indent=2)
        file.write ('\n')


SAMPLE_SCRIPT = '''# /// script
# requires-python = ">=3.11"
# dependencies = []
# ///

# /// tapir
# category = "zones-areas"
# archicad-versions = [28, 29]
# min-tapir-version = "{tapir}"
# changes = "read-only"
# ///

print ("{text}")
'''


def self_test ():
    """Builds a sample repository with a good, a wrong and an uncommitted listing, and checks the catalogue."""
    work = tempfile.mkdtemp (prefix='tapir-catalogue-')
    try:
        def run (*args):
            subprocess.run (['git', '-C', work, *args], check=True, capture_output=True)

        def write (relative, text):
            path = os.path.join (work, relative)
            os.makedirs (os.path.dirname (path), exist_ok=True)
            with open (path, 'w', encoding='utf-8', newline='\n') as file:
                file.write (text)

        def listing (slug, versions, entry='area_check.py'):
            return json.dumps ({'slug': slug, 'name': 'Area check', 'summary': 'Checks the zone areas.',
                                'category': 'zones-areas', 'tags': ['zones'], 'author': {'name': 'Jane'},
                                'license': 'MIT', 'entry': entry, 'versions': versions}, indent=4)

        def version (number, tapir='1.8.0'):
            return {'version': number, 'archicadVersions': [28, 29], 'minTapirVersion': tapir, 'changelog': f'Version {number}.'}

        run ('init', '-q')
        run ('config', 'user.email', 'test@example.com')
        run ('config', 'user.name', 'Test')
        write ('marketplace/area-check/listing.json', listing ('area-check', [version ('1.0.0')]))
        write ('marketplace/area-check/area_check.py', SAMPLE_SCRIPT.format (tapir='1.8.0', text='one'))
        write ('marketplace/area-check/README.md', 'Checks the zone areas.\n')
        write ('marketplace/area-check/screenshots/window.png', 'png')
        write ('marketplace/wrong-slug/listing.json', listing ('another-slug', [version ('1.0.0')]))
        write ('marketplace/wrong-slug/area_check.py', SAMPLE_SCRIPT.format (tapir='1.8.0', text='x'))
        write ('marketplace/wrong-slug/README.md', 'x\n')
        run ('add', '-A')
        run ('commit', '-q', '-m', 'First version')
        first = git (work, 'rev-parse', 'HEAD').strip ()

        translated = json.loads (listing ('area-check', [version ('1.1.0', '1.8.1'), version ('1.0.0')]))
        translated['translations'] = {'FRA': {'name': 'Contrôle des surfaces', 'changelog': {'1.1.0': 'Version 1.1.0.'}}}
        write ('marketplace/area-check/listing.json', json.dumps (translated, indent=4, ensure_ascii=False))
        write ('marketplace/area-check/README.FRA.md', 'Contrôle les surfaces des zones.\n')
        write ('marketplace/area-check/area_check.py', SAMPLE_SCRIPT.format (tapir='1.8.1', text='two'))
        run ('add', '-A')
        run ('commit', '-q', '-m', 'Second version')
        second = git (work, 'rev-parse', 'HEAD').strip ()
        write ('marketplace/area-check/README.md', 'Checks the zone areas, in more words.\n')
        run ('add', '-A')
        run ('commit', '-q', '-m', 'README only')
        third = git (work, 'rev-parse', 'HEAD').strip ()

        write ('marketplace/not-committed/listing.json', listing ('not-committed', [version ('1.0.0')]))
        write ('marketplace/not-committed/area_check.py', SAMPLE_SCRIPT.format (tapir='1.8.0', text='y'))
        write ('marketplace/not-committed/README.md', 'y\n')

        catalogue = build_catalogue (work, 'owner/repo')
        assert catalogue['version'] == 1, catalogue
        assert [script['slug'] for script in catalogue['scripts']] == ['area-check'], catalogue
        script = catalogue['scripts'][0]
        assert script['changes'] == 'read-only', script
        assert script['screenshots'] == ['window.png'], script
        assert script['translations'] == {'FRA': {'name': 'Contrôle des surfaces', 'changelog': {'1.1.0': 'Version 1.1.0.'}}}, script
        assert script['readmeLanguages'] == ['FRA'], script
        newest, oldest = script['versions']
        assert newest['version'] == '1.1.0' and newest['commit'] == third, newest
        assert oldest['version'] == '1.0.0' and oldest['commit'] == first, oldest
        code = git (work, 'show', f'{second}:marketplace/area-check/area_check.py', binary=True)
        assert newest['sha256'] == hashlib.sha256 (code).hexdigest (), newest
        assert newest['url'] == f'https://cdn.jsdelivr.net/gh/owner/repo@{third}/marketplace/area-check/area_check.py', newest
        # The day 1.1.0 came out (the second commit), not the README-only third one.
        def day (commit):
            return datetime.datetime.fromtimestamp (int (git (work, 'log', '-1', '--format=%ct', commit).strip ()),
                                                    datetime.timezone.utc).strftime ('%Y-%m-%d')
        assert newest['date'] == day (second) and oldest['date'] == day (first), (newest, oldest)
        # And the moment of that commit, which orders versions of the same day.
        def moment (commit):
            return datetime.datetime.fromtimestamp (int (git (work, 'log', '-1', '--format=%ct', commit).strip ()),
                                                    datetime.timezone.utc).strftime ('%Y-%m-%dT%H:%M:%SZ')
        assert newest['time'] == moment (second) and oldest['time'] == moment (first), (newest, oldest)
        assert newest['time'].startswith (newest['date']), newest
        assert check_marketplace.check_folder (os.path.join (work, 'marketplace', 'wrong-slug')), 'the wrong slug passed'
        assert not check_marketplace.check_folder (os.path.join (work, 'marketplace', 'area-check')), \
            check_marketplace.check_folder (os.path.join (work, 'marketplace', 'area-check'))
        bad = dict (translated, translations={'XYZ': {'name': 'x'}, 'FRA': {'changelog': {'9.9.9': 'x'}}})
        assert len (check_marketplace.check_listing (bad)) == 2, check_marketplace.check_listing (bad)
    finally:
        shutil.rmtree (work, ignore_errors=True)
    print ('The catalogue self-test passed.')
    return 0


def main ():
    parser = argparse.ArgumentParser (description='Write catalogue.json from the marketplace/<slug>/ folders.')
    parser.add_argument ('--root', default=ROOT, help='the repository checkout (default: this one)')
    parser.add_argument ('--repo', default=DEFAULT_REPO, help=f'owner/name for the jsDelivr addresses (default: {DEFAULT_REPO})')
    parser.add_argument ('--out', default='catalogue.json', help='where to write it (default: catalogue.json)')
    parser.add_argument ('--self-test', action='store_true', help='build a sample repository and check the output')
    args = parser.parse_args ()
    if args.self_test:
        return self_test ()
    catalogue = build_catalogue (args.root, args.repo)
    write_json (args.out, catalogue)
    print (f'{args.out}: {len (catalogue["scripts"])} scripts')
    return 0


if __name__ == '__main__':
    sys.exit (main ())
