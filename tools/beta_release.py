"""Publish a green build of main as a beta: a GitHub pre-release with the add-on for every Archicad version.

.github/workflows/beta_release.yml runs this for each add-on build check of main whose builds passed
(archicad_addon_build_check.yml starts it). The build check already built the add-ons, so nothing is
compiled here: the run's files, the Mac ones signed and notarized by that workflow first, are attached to a pre-release tagged `<version>-beta.<number>`,
<version> what main carries and <number> the build check's run number, which the add-on's About
dialog shows too (ADDON_BETA_BUILD). The highest number is the newest beta.

Users of the releases never see one: the add-on, the installer, the office scripts and the README's
links read GitHub's latest release, which is never a pre-release. The weekly release finds the last
release by a tag without a "-", and the download counts leave pre-releases out.

Not published: a run that is not a build of main or in which a job failed; a commit or a number not newer
than the newest beta's (a build of main run again); a version that is released already; and a run
without the add-on of every version in devkits.json. A build that a newer merge cancelled has no beta;
the next green one holds its change. Afterwards only the newest --keep betas stay; older ones are
deleted with their tags. A release or tag that is not named like a beta is never touched.

    python tools/beta_release.py --repo ENZYME-APD/tapir-archicad-automation --run 51464908468 --dry-run
    python tools/beta_release.py --repo ... --run ... --mac-files <folder of the signed TapirAddOn_AC<version>_Mac.zip>

--dry-run also tells the workflow whether there is a beta to publish (`publish` in GITHUB_OUTPUT), before a
Mac runner signs anything.

Needs the GitHub CLI (gh) with a token that may read Actions and, without --dry-run, write contents.
"""

import argparse
import json
import os
import pathlib
import re
import subprocess
import sys
import tempfile

BUILD_WORKFLOW = '.github/workflows/archicad_addon_build_check.yml'
VERSION = re.compile (r'(\d+)\.(\d+)\.(\d+)')
BETA_TAG = re.compile (r'(\d+\.\d+\.\d+)-beta\.(\d+)')


class NotPublished (Exception):
    """This build gets no beta, and why: nothing went wrong."""


def gh (*args):
    return subprocess.run (['gh', *args], check=True, stdout=subprocess.PIPE, encoding='utf-8').stdout


def gh_json (path):
    return json.loads (gh ('api', path))


def version_key (version):
    match = VERSION.fullmatch (version)
    return tuple (int (part) for part in match.groups ()) if match else None


def beta_number (release):
    """The build number of a beta, or None for any other release."""
    match = BETA_TAG.fullmatch (release['tag_name'])
    return int (match.group (2)) if match and release['prerelease'] else None


def betas (releases):
    """The betas among the releases, drafts included, newest first."""
    return sorted ((r for r in releases if beta_number (r) is not None), key=beta_number, reverse=True)


def published_betas (releases):
    return [r for r in betas (releases) if not r['draft']]


def check_run (run, jobs):
    """Raises NotPublished unless the run is a build of main in which nothing failed. The run itself may still
    be going: the job that starts this is one of its last."""
    if run['path'].split ('@')[0] != BUILD_WORKFLOW:
        raise NotPublished (f'run {run["id"]} is not an add-on build check')
    if run['head_branch'] != 'main' or run['event'] not in ('push', 'workflow_dispatch'):
        raise NotPublished (f'run {run["id"]} is not a build of main')
    bad = sorted (job['name'] for job in jobs if job['conclusion'] not in (None, 'success', 'skipped', 'neutral'))
    if run['conclusion'] not in (None, 'success') or bad:
        raise NotPublished (f'run {run["id"]} is not green: {", ".join (bad) or run["conclusion"]}')


def check_newer (run, version, releases):
    """Raises NotPublished unless the build is newer than every beta and its version is not released yet."""
    released = max ((key for r in releases if not r['draft'] and not r['prerelease']
                     for key in [version_key (r['tag_name'])] if key), default=(0, 0, 0))
    if version_key (version) <= released:
        raise NotPublished (f'main still carries {version}, and {".".join (map (str, released))} is released')
    newest = next (iter (published_betas (releases)), None)
    if newest is None:
        return
    if run['run_number'] <= beta_number (newest):
        raise NotPublished (f'build {run["run_number"]} is not newer than {newest["tag_name"]}')
    if run['head_sha'] == newest['target_commitish']:
        raise NotPublished (f'{newest["tag_name"]} is a build of the same commit')


def expected_files (devkits):
    """The add-on file of each build artifact, for every Archicad version on Windows and Mac."""
    return {f'Tapir Add-On AC{d["archicad"]} {system}': f'TapirAddOn_AC{d["archicad"]}_{system}.{extension}'
            for d in devkits['devkits'] for system, extension in (('Win', 'apx'), ('Mac', 'zip'))}


def check_artifacts (artifacts, expected):
    """Raises NotPublished unless the run has every version's add-on: a merge that changes nothing the add-on is
    built from builds none, or only the Windows ones for the test runner."""
    there = {a['name'] for a in artifacts if not a['expired']}
    missing = [name for name in expected if name not in there]
    if missing:
        raise NotPublished ('the run has no ' + ', '.join (missing))


def find_files (folder, mac_files, expected):
    """The add-on files: the Windows ones as downloaded, one folder per artifact, the Mac ones signed. One that is
    missing or empty is an error: its artifact was there."""
    files = [pathlib.Path (mac_files, name) if name.endswith ('_Mac.zip') else pathlib.Path (folder, artifact, name)
             for artifact, name in expected.items ()]
    for path in files:
        if not path.is_file () or path.stat ().st_size == 0:
            raise FileNotFoundError (f'{path} is missing or empty')
    return files


def notes (repo, run, version, releases):
    """The pre-release's text: what it is, how to install it and how to get back."""
    url = f'https://github.com/{repo}'
    sha = run['head_sha']
    lines = [
        f'Automatic build {run["run_number"]} of `main` at commit [{sha[:7]}]({url}/commit/{sha}), '
        f'before the release of {version}.',
        '',
        '**For trying out what is new, not for project work.** It compiled for every Archicad version below, '
        'but this build has not been tested in Archicad as a whole. '
        f'The [latest release]({url}/releases/latest) is the one to work with.',
        '',
        f'- **Install:** download the file for your Archicad and system and follow [Manual installation]({url}#manual-installation). '
        'The Tapir Installer and *Check for Updates* install releases only.',
        '- **Which build is running:** *Tapir > About Tapir...* shows '
        f'`{version} beta {run["run_number"]} ({sha[:7]})`.',
        f'- **Back to the release:** put its add-on file in place of this one. Do that also once {version} is released: '
        'Tapir compares version numbers only, so it does not offer you a release with the number of your beta.',
    ]
    previous = next ((r for r in published_betas (releases)
                      if re.fullmatch (r'[0-9a-f]{40}', r['target_commitish'])), None)
    if previous:
        lines += ['', f'[Changes since {previous["tag_name"]}]({url}/compare/{previous["target_commitish"]}...{sha})']
    return '\n'.join (lines) + '\n'


def outdated (releases, keep):
    """The published betas beyond the newest `keep`."""
    return published_betas (releases)[keep:]


def all_releases (repo):
    releases = []
    for page in range (1, 101):
        rows = gh_json (f'repos/{repo}/releases?per_page=100&page={page}')
        releases += rows
        if len (rows) < 100:
            break
    return releases


def file_at (repo, path, sha):
    return json.loads (gh ('api', '-H', 'Accept: application/vnd.github.raw+json', f'repos/{repo}/contents/{path}?ref={sha}'))


def delete (repo, release):
    """Deletes a beta and, when it was published, its tag."""
    if beta_number (release) is None:
        raise ValueError (f'{release["tag_name"]} is not a beta')
    gh ('api', '-X', 'DELETE', f'repos/{repo}/releases/{release["id"]}')
    if not release['draft']:
        gh ('api', '-X', 'DELETE', f'repos/{repo}/git/refs/tags/{release["tag_name"]}')


def publish (repo, run_id, mac_files, dry_run):
    run = gh_json (f'repos/{repo}/actions/runs/{run_id}')
    check_run (run, gh_json (f'repos/{repo}/actions/runs/{run_id}/jobs?filter=latest&per_page=100')['jobs'])
    sha = run['head_sha']
    version = file_at (repo, 'tools/package_info.json', sha)['version']
    releases = all_releases (repo)
    check_newer (run, version, releases)
    expected = expected_files (file_at (repo, 'archicad-addon/devkits.json', sha))
    tag = f'{version}-beta.{run["run_number"]}'
    check_artifacts (gh_json (f'repos/{repo}/actions/runs/{run_id}/artifacts?per_page=100')['artifacts'], expected)
    text = notes (repo, run, version, releases)
    if dry_run:
        print (f'Would publish {tag} with {len (expected)} files:\n\n{text}')
        return
    with tempfile.TemporaryDirectory () as folder:
        gh ('run', 'download', str (run_id), '--repo', repo, '--pattern', 'Tapir Add-On AC* Win', '--dir', folder)
        files = find_files (folder, mac_files, expected)
        # A draft of a beta is what a run that stopped half way left: only one runs at a time.
        for draft in betas (releases):
            if draft['draft']:
                delete (repo, draft)
        notes_file = pathlib.Path (folder, 'notes.md')
        notes_file.write_text (text, encoding='utf-8')
        # Published only once every file is attached, so nobody finds a beta without theirs.
        gh ('release', 'create', tag, *map (str, files), '--repo', repo, '--target', sha, '--draft', '--prerelease',
            '--title', f'{version} beta {run["run_number"]} ({sha[:7]})', '--notes-file', str (notes_file))
        gh ('release', 'edit', tag, '--repo', repo, '--draft=false', '--prerelease', '--latest=false')
    print (f'Published [{tag}](https://github.com/{repo}/releases/tag/{tag}) with {len (files)} files.')


def prune (repo, keep, dry_run):
    for release in outdated (all_releases (repo), keep):
        if not dry_run:
            delete (repo, release)
        print (f'{"Would delete" if dry_run else "Deleted"} {release["tag_name"]}.')


def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n')[0])
    parser.add_argument ('--repo', required=True)
    parser.add_argument ('--run', required=True, type=int, help='the id of the add-on build check\'s run on main')
    parser.add_argument ('--keep', type=int, default=20, help='how many betas stay (default 20)')
    parser.add_argument ('--mac-files', help='the folder of the signed and notarized Mac add-ons (needed without --dry-run)')
    parser.add_argument ('--dry-run', action='store_true', help='only say what would be published and deleted')
    args = parser.parse_args ()
    if args.keep < 1:
        parser.error ('--keep must be at least 1')
    if not args.dry_run and not args.mac_files:
        parser.error ('--mac-files is needed to publish')
    try:
        publish (args.repo, args.run, args.mac_files, args.dry_run)
    except NotPublished as reason:
        print (f'No beta: {reason}.')
        return 0
    prune (args.repo, args.keep, args.dry_run)
    if args.dry_run and os.environ.get ('GITHUB_OUTPUT'):
        with open (os.environ['GITHUB_OUTPUT'], 'a', encoding='utf-8') as output:
            output.write ('publish=true\n')
    return 0


if __name__ == '__main__':
    sys.exit (main ())
