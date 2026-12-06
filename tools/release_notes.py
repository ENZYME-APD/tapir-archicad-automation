"""Writes the short summary that the weekly release puts in its release notes.

    python tools/release_notes.py --previous 1.8.0 --current HEAD --version 2.0.0 \
        --generated generated.md > summary.md

GitHub's generated notes list every merged pull request, which runs to hundreds of lines for
a busy week. This writes a summary instead, from what changed between the two refs:
  - the new JSON commands, each with what it does, from docs/archicad-addon/command_definitions.js
    (the release regenerates it before tagging, so it is exact at every tag);
  - the new Grasshopper components (files named *Component.cs under Components/);
  - the new marketplace scripts (marketplace/<slug>/listing.json), by name;
  - the merged pull requests and the people who made them, and the "New Contributors"
    section, read from GitHub's generated notes (--generated).
The notes are short, as they are what users read: "What's new" first, at most ten lines in plain
words, from the `Release-highlight:` trailers (a person's headline of the week, shown first, in
bold) and then the `Release-note:` trailers of the commits between the two refs (CLAUDE.md,
"Release notes"), each once, cleaned of links, @mentions and HTML; the rest of them folded. Then one
line of counts; "Fixed", at most three lines from the `Release-fix:` trailers (a bug users could
hit that no longer happens), the rest folded; the new commands each with the first sentence of its
description (folded), one line of thanks and the link to every change.
The full list stays one click away: the summary ends with the compare link. weekly_release.yml
adds the installer links above it and the code signing line below it. Standard library only.
"""

import argparse
import collections
import json
import re
import subprocess
import sys

REPO_URL = 'https://github.com/ENZYME-APD/tapir-archicad-automation'
SITE_URL = 'https://archicad-api.com'
COMMAND_DEFINITIONS = 'docs/archicad-addon/command_definitions.js'
COMPONENTS_FOLDER = 'grasshopper-plugin/TapirGrasshopperPlugin/Components'
BOT_LOGIN = re.compile (r'(\[bot\]$|^claude$|^github-actions$|^dependabot)', re.I)
PULL_LINE = re.compile (r'^\* (?P<title>.+) by @(?P<login>\S+) in (?P<url>\S+)\s*$')


def Git (*args):
    return subprocess.run (['git'] + list (args), capture_output=True, text=True, check=True).stdout


def FileAt (ref, path):
    try:
        return Git ('show', ref + ':' + path)
    except subprocess.CalledProcessError:
        return None


def CommandsAt (ref, descriptions=None):
    """{command name: group name} of the documented commands at ref; fills descriptions, when
    given, with {command name: description}."""
    text = FileAt (ref, COMMAND_DEFINITIONS)
    if text is None:
        return {}
    text = text.strip ()
    groups = json.loads (text[text.index ('=') + 1:].rstrip (';'))
    commands = {}
    for group in groups:
        name = re.sub (r'\s*Commands\b', '', group['name']).strip () or group['name']
        name = re.sub (r'\s*\(extended\)$', '', name)
        for command in group['commands']:
            commands[command['name']] = name
            if descriptions is not None:
                descriptions[command['name']] = command.get ('description') or ''
    return commands


def FirstSentence (text):
    """The first sentence of a command's description, on one line."""
    text = ' '.join (text.split ())
    match = re.match (r'(.+?[.!?])(\s|$)', text)
    return match.group (1) if match else text


MAX_NEW = 10                    # the lines of "What's new" shown; the rest are folded
MAX_FIXES = 3                   # the lines of "Fixed" shown; the rest are folded
URL = re.compile (r'https?://\S+|www\.\S+')
MARKDOWN_LINK = re.compile (r'\[([^\]]*)\]\([^)]*\)')


def CleanNote (text):
    """A trailer as one safe line of the public notes: no link, no @mention (which would notify
    someone), no HTML, and only its first sentence when it runs on. Bot-written notes can be
    merged without a person reading them, and their text may come from an issue."""
    text = MARKDOWN_LINK.sub (r'\1', ' '.join (text.split ()))
    text = URL.sub ('', text)
    text = re.sub (r'@(?=\w)', '', text)
    text = re.sub (r'[<>]', '', text)
    text = ' '.join (text.split ()).strip (' -')
    if len (text) > 200:
        text = FirstSentence (text)
    return text


def ReleaseNotesBetween (previous, current):
    """(highlights, notes, fixes): the Release-highlight:, Release-note: and Release-fix: trailers of
    the commits after previous up to current, cleaned, oldest first, each once. Notes and fixes come
    from the pull request's own commits; a highlight may also be in a merge commit, as a maintainer
    may write it in the merge dialog (the repository merges with merge commits)."""
    found = {'Release-highlight': [], 'Release-note': [], 'Release-fix': []}
    for key, notes in found.items ():
        merges = [] if key == 'Release-highlight' else ['--no-merges']
        out = Git ('log', '--reverse', '--topo-order', *merges,
                   '--format=%(trailers:key={},valueonly,unfold)'.format (key), previous + '..' + current)
        for line in out.splitlines ():
            note = CleanNote (line)
            if note and note.lower () not in ('none', 'n/a') and note not in notes:
                notes.append (note)
    highlights = found['Release-highlight']
    notes = [note for note in found['Release-note'] if note not in highlights]
    return highlights, notes, [fix for fix in found['Release-fix'] if fix not in highlights and fix not in notes]


def ComponentsAt (ref):
    try:
        files = Git ('ls-tree', '-r', '--name-only', ref, COMPONENTS_FOLDER).split ()
    except subprocess.CalledProcessError:
        return set ()
    return {f for f in files if f.endswith ('Component.cs')}


def MarketplaceAt (ref):
    """{slug: listing name} of the marketplace scripts at ref."""
    try:
        files = Git ('ls-tree', '-r', '--name-only', ref, 'marketplace').split ()
    except subprocess.CalledProcessError:
        return {}
    scripts = {}
    for path in files:
        parts = path.split ('/')
        if len (parts) == 3 and parts[2] == 'listing.json':
            try:
                listing = json.loads (FileAt (ref, path) or '{}')
            except ValueError:
                listing = {}
            scripts[parts[1]] = listing.get ('name') or parts[1]
    return scripts


def ReadGenerated (path):
    """(pull requests as (title, login), the New Contributors section or '') of GitHub's notes."""
    if not path:
        return [], ''
    with open (path, encoding='utf-8') as file:
        text = file.read ()
    pulls = [(m.group ('title'), m.group ('login')) for m in map (PULL_LINE.match, text.splitlines ()) if m]
    newContributors = ''
    match = re.search (r'^## New Contributors\s*\n(.*?)(?=^## |^\*\*Full Changelog|\Z)', text, re.M | re.S)
    if match:
        newContributors = match.group (1).strip ()
    return pulls, newContributors


def Plural (count, word, plural=None):
    return '{} {}'.format (count, word if count == 1 else (plural or word + 's'))


def Summary (previous, current, version, generatedPath):
    """The notes, short: what's new first, at most MAX_NEW lines (the highlights, then the other
    notes), the rest folded; then one line of counts; what is fixed, at most MAX_FIXES lines, the
    rest folded; the new commands folded, one line of thanks and the compare link."""
    for ref in (previous, current):
        # A ref that is not there would count everything as new: fail, and the
        # workflow falls back to GitHub's list.
        if subprocess.run (['git', 'rev-parse', '--verify', '--quiet', ref + '^{commit}'], capture_output=True).returncode != 0:
            raise SystemExit ('release_notes.py: unknown ref ' + ref)
    lines = ["## What's new", '']

    highlights, notes, fixes = ReleaseNotesBetween (previous, current)
    everything = ['**{}**'.format (note) for note in highlights] + notes
    shown, folded = everything[:MAX_NEW], everything[MAX_NEW:]
    lines += ['- ' + note for note in shown]

    descriptions = {}
    before, after = CommandsAt (previous), CommandsAt (current, descriptions)
    added = sorted (set (after) - set (before), key=lambda name: (after[name], name))
    componentsBefore, componentsAfter = ComponentsAt (previous), ComponentsAt (current)
    newComponents = len (componentsAfter - componentsBefore)
    scriptsBefore, scriptsAfter = MarketplaceAt (previous), MarketplaceAt (current)
    newScripts = [scriptsAfter[slug] for slug in sorted (set (scriptsAfter) - set (scriptsBefore))]

    counts = []
    if added:
        counts.append ('**{}** (what each does is listed below)'.format (Plural (len (added), 'new command')))
    if newComponents:
        counts.append ('**{}**'.format (Plural (newComponents, 'new Grasshopper component')))
    if newScripts:
        named = ': ' + ', '.join (newScripts) if len (newScripts) <= 4 else ''
        counts.append ('**{}** in the [script marketplace]({}/scripts/){}'.format (Plural (len (newScripts), 'new script'), SITE_URL, named))
    if not shown and not counts:
        lines.append ('- Fixes and smaller improvements.' if not fixes else '- Fixes, listed below.')
    if counts:
        lines += ['', ('Also: ' if shown else '') + ', '.join (counts) + '.']

    if folded:
        lines += ['', '<details><summary>And {}</summary>'.format (Plural (len (folded), 'more change')), '']
        lines += ['- ' + note for note in folded]
        lines += ['', '</details>']
    if fixes:
        # A bug users could hit that no longer happens: they need to know they can rely on it again.
        lines += ['', '## Fixed', '']
        lines += ['- ' + fix for fix in fixes[:MAX_FIXES]]
        if fixes[MAX_FIXES:]:
            lines += ['', '<details><summary>And {}</summary>'.format (Plural (len (fixes) - MAX_FIXES, 'more fix', 'more fixes')), '']
            lines += ['- ' + fix for fix in fixes[MAX_FIXES:]]
            lines += ['', '</details>']
    if added:
        # Each new command with what it does, folded: a busy week adds dozens.
        lines += ['', '<details><summary>The {} and what each does</summary>'.format (
            Plural (len (added), 'new command')), '']
        lines += ['- [`{0}`]({1}/archicad-addon/#{0}): {2}'.format (name, SITE_URL, FirstSentence (descriptions.get (name, '')))
                  for name in added]
        lines += ['', '</details>']

    pulls, newContributors = ReadGenerated (generatedPath)
    thanks = []
    if pulls:
        people = collections.Counter (login for _, login in pulls if not BOT_LOGIN.search (login))
        if people:
            thanks.append ('Thanks to ' + ', '.join ('@' + login for login, _ in people.most_common ()) +
                           ' for the {} of this release.'.format (Plural (len (pulls), 'pull request')))
    newcomers = re.findall (r'@([A-Za-z0-9-]+) made their first contribution', newContributors)
    if newcomers:
        thanks.append ('Welcome to our new contributor{} ' .format ('s' if len (newcomers) > 1 else '') +
                       ', '.join ('@' + login for login in newcomers) + '!')
    if thanks:
        lines += ['', ' '.join (thanks)]

    lines += ['', '[Every change since {}]({}/compare/{}...{})'.format (previous, REPO_URL, previous, version)]
    return '\n'.join (lines) + '\n'



def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n')[0])
    parser.add_argument ('--previous', required=True, help='the previous release tag')
    parser.add_argument ('--current', default='HEAD', help='the ref being released (default: HEAD)')
    parser.add_argument ('--version', required=True, help='the version being released, for the compare link')
    parser.add_argument ('--generated', help="GitHub's generated release notes (releases/generate-notes), as a file")
    args = parser.parse_args ()
    sys.stdout.write (Summary (args.previous, args.current, args.version, args.generated))


if __name__ == '__main__':
    main ()
