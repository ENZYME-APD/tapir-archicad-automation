"""Writes the short summary that the weekly release puts in its release notes.

    python tools/release_notes.py --previous 1.8.0 --current HEAD --version 2.0.0 \
        --generated generated.md > summary.md
    python tools/release_notes.py --previous 2.1.0 --current HEAD --release-type

--release-type decides the kind of the next release by what it changes (ReleaseType), on the first
line, and why on the lines after it: "major" when it removes something people use (a JSON command, a
Grasshopper component, an input parameter or a field of an answer; BreakingChanges), "minor" when it
adds a JSON command, a Grasshopper component or a marketplace script, else "patch". The schemas of the
release being decided come from --current-docs, the generator's output for it (the reference in the
repository is regenerated only at the release). A tightened input (newly required, a value no longer
accepted) mostly fixes calls that never worked: it is listed, in the notes too ("May need your scripts
updated"), but does not make the release major. The major-release label still forces one.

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
"Release notes"), each once, cleaned of links, @mentions and HTML, grouped by what the user works
with (In Archicad, Scripts, Grasshopper, For scripts and AI assistants; Classify), each group's
heading with its count of new scripts, components or commands; the rest folded. Then "Fixed", at
most three lines from the `Release-fix:` trailers (a bug users could hit that no longer happens),
the rest folded; the new commands by name per command group (folded), one line of thanks and the
link to every change. A later commit's `Release-withdraw: <commit>` takes back the lines of that
commit, so a wrong one is replaced without rewriting history.
The full list stays one click away: the summary ends with the compare link. weekly_release.yml
adds the installer links above it and the code signing line below it. Standard library only.
"""

import argparse
import collections
import datetime
import json
import os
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
GROUPS = [                      # "What's new" by what the user works with, in this order
    ('archicad', 'In Archicad'),
    ('scripts', 'Scripts'),
    ('grasshopper', 'Grasshopper'),
    ('commands', 'For scripts and AI assistants'),
]
GROUP_WORDS = [                 # words that only notes of that group use ("window" or "update" alone are commands too)
    ('grasshopper', re.compile (r'\bGrasshopper\b', re.I)),
    ('archicad', re.compile (r'\b(palette|Script Manager|Tapir menu|menu items?|installer|Check for Updates|auto-update|'
                             r'Archicad \d\d support|supports Archicad \d\d)\b', re.I)),
    ('scripts', re.compile (r'\b(built-in scripts?|marketplace|new scripts?|scripts? page)\b', re.I)),
]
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


def Classify (note):
    """The group of GROUPS a note belongs to, from its words; a command change otherwise. A note
    can say where it belongs by starting with the group's own word ("Grasshopper: ...")."""
    for key, words in GROUP_WORDS:
        if words.search (note):
            return key
    return 'commands'


def UnderItsHeading (note, key):
    """note as shown under its group's heading: a note for the plugin starts with "Grasshopper:" so that
    Classify finds its group, which the heading already says."""
    if key == 'grasshopper':
        match = re.match (r'Grasshopper\s*:\s*(.+)$', note, re.S)
        if match:
            rest = match.group (1)
            return rest[:1].upper () + rest[1:]
    return note


TRAILER_LINE = re.compile (r'^(?P<key>[A-Za-z][A-Za-z0-9-]*):\s*(?P<value>.*)$')


def TrailersOf (message, keys):
    """[(key, value)] of the given trailer keys in a commit message, in order, a folded value unfolded
    (case-insensitive keys, given back as written in keys). Read from every paragraph after the subject
    that holds only "Key: value" lines and their indented continuations, not only from the last one, as
    git does: a blank line between a Release-note: and the Co-authored-by: lines after it hid two lines
    of the 2.2.0 notes from git. A paragraph of prose that starts like a trailer is not one."""
    wanted = {key.lower (): key for key in keys}
    found = []
    for paragraph in re.split (r'\n\s*\n', message.strip ())[1:]:
        lines = paragraph.split ('\n')
        entries = []
        for line in lines:
            match = TRAILER_LINE.match (line)
            if match:
                entries.append ([match.group ('key'), match.group ('value').strip ()])
            elif line[:1] in (' ', '\t') and entries:
                entries[-1][1] += ' ' + line.strip ()
            else:
                entries = None
                break
        for key, value in entries or []:
            if key.lower () in wanted:
                found.append ((wanted[key.lower ()], value))
    return found


WITHDRAW = re.compile (r'^[0-9a-f]{7,40}$')


def ReleaseNotesBetween (previous, current):
    """(highlights, notes, fixes): the Release-highlight:, Release-note: and Release-fix: trailers of
    the commits after previous up to current (TrailersOf), cleaned, oldest first, each once. Notes and
    fixes come from the pull request's own commits; a highlight may also be in a merge commit, as a
    maintainer may write it in the merge dialog (the repository merges with merge commits).
    A later commit's `Release-withdraw: <commit>` (its hash, at least 7 characters) takes back every
    line of that commit, so a wrong line can be replaced without rewriting a pull request's history,
    which the bots may not do: an empty commit with the withdrawal and the right line."""
    keys = ['Release-highlight', 'Release-note', 'Release-fix']
    lines = []
    withdrawn = []
    out = Git ('log', '--reverse', '--topo-order', '--format=%x01%H %P%x02%B', previous + '..' + current)
    for record in out.split ('\x01')[1:]:
        hashes, message = record.split ('\x02', 1)
        sha, *parents = hashes.split ()
        isMerge = len (parents) > 1
        for key, value in TrailersOf (message, keys + ['Release-withdraw']):
            if key == 'Release-withdraw':
                withdrawn += [word.lower () for word in value.replace (',', ' ').split () if WITHDRAW.match (word.lower ())]
                continue
            if isMerge and key != 'Release-highlight':
                continue
            note = CleanNote (value)
            if note and note.lower () not in ('none', 'n/a'):
                lines.append ((sha, key, note))
    found = {key: [] for key in keys}
    for sha, key, note in lines:
        if any (sha.startswith (prefix) for prefix in withdrawn):
            continue
        if note not in found[key]:
            found[key].append (note)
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


REGISTRATIONS = 'archicad-addon/Sources/AddOnMain.cpp'
REGISTERED = re.compile (r'^\s*err\s*\|=\s*RegisterCommand<\s*(\w+?)(?:Command)?\s*>', re.M)


def RegisteredCommandsAt (ref):
    """The commands registered at ref, by class name without "Command". Read from the sources, not
    from the generated reference, which the release regenerates only after it has decided its kind."""
    return set (REGISTERED.findall (FileAt (ref, REGISTRATIONS) or ''))


COMPONENT_GUID = re.compile (r'^(?:[^:\n]*:)?(?P<path>[^:\n]+?\.cs)[:-].*?Guid\s*\(\s*"(?P<guid>[0-9a-fA-F-]{36})"', re.M)


def ComponentGuidsAt (ref):
    """{guid: component name} of the Grasshopper components at ref. A saved definition finds a component
    by its GUID, so a component that keeps it may move or be renamed without breaking anything."""
    try:
        out = Git ('grep', '-E', '-A2', r'Guid\s+ComponentGuid', ref, '--', COMPONENTS_FOLDER)
    except subprocess.CalledProcessError:
        return {}
    return {match.group ('guid').lower (): os.path.basename (match.group ('path'))[:-len ('.cs')]
            for match in COMPONENT_GUID.finditer (out)}


def ReadJsVariableText (text):
    text = text.strip ()
    return json.loads (text[text.index ('=') + 1:].rstrip (';'))


def ExpandedSchemas (commandsText, definitionsText):
    """{command: {'input': schema, 'output': schema}} with the shared definitions expanded."""
    import expand_schemas
    definitions = ReadJsVariableText (definitionsText)
    schemas = {}
    for group in ReadJsVariableText (commandsText):
        for command in group['commands']:
            schemas[command['name']] = {part: expand_schemas.Expand (command.get (key), definitions, [], True)
                                        for part, key in (('input', 'inputScheme'), ('output', 'outputScheme'))}
    return schemas


def SchemaFacts (node, path='', facts=None):
    """{'fields': paths, 'required': paths, 'values': path=value} of a schema, through its alternatives."""
    facts = facts if facts is not None else {'fields': set (), 'required': set (), 'values': set ()}
    if not isinstance (node, dict):
        return facts
    for key in ('oneOf', 'anyOf', 'allOf'):
        for alternative in node.get (key) or []:
            SchemaFacts (alternative, path, facts)
    if 'items' in node:
        SchemaFacts (node['items'], path + '[]', facts)
    for name, sub in (node.get ('properties') or {}).items ():
        facts['fields'].add (path + '.' + name)
        SchemaFacts (sub, path + '.' + name, facts)
    for name in node.get ('required') or []:
        facts['required'].add (path + '.' + name)
    for value in node.get ('enum') or []:
        facts['values'].add (path + ' = ' + json.dumps (value))
    return facts


def Outermost (paths):
    """paths without those under another one of them: a removed object, not each of its fields."""
    return sorted (p for p in paths if not any (p != q and p.startswith (q) and p[len (q)] in '.[' for q in paths))


def BreakingChanges (previous, current, currentDocs=None):
    """(removed, tightened): what a release of current after previous takes away from scripts and
    Grasshopper definitions written for previous, and the inputs it accepts less of. Removed: a command
    (its registration), a Grasshopper component (its GUID), an input parameter or a field of an answer.
    Tightened: an input now required in an object that was there, a value no longer accepted. The
    schemas of previous are its tag's reference; those of current come from currentDocs (a folder with
    the generator's command_definitions.js and common_schema_definitions.js) or else from current."""
    removed = ['command ' + name for name in sorted (RegisteredCommandsAt (previous) - RegisteredCommandsAt (current))]
    guidsBefore, guidsAfter = ComponentGuidsAt (previous), ComponentGuidsAt (current)
    removed += ['Grasshopper component ' + guidsBefore[guid] for guid in sorted (set (guidsBefore) - set (guidsAfter),
                                                                                 key=guidsBefore.get)]
    tightened = []
    names = ('command_definitions.js', 'common_schema_definitions.js')
    textsBefore = [FileAt (previous, 'docs/archicad-addon/' + name) for name in names]
    if currentDocs:
        textsAfter = []
        for name in names:
            with open (os.path.join (currentDocs, name), encoding='utf-8') as file:
                textsAfter.append (file.read ())
    else:
        textsAfter = [FileAt (current, 'docs/archicad-addon/' + name) for name in names]
    if None in textsBefore or None in textsAfter:
        return removed, tightened
    before, after = ExpandedSchemas (*textsBefore), ExpandedSchemas (*textsAfter)
    for command in sorted (set (before) & set (after)):
        inBefore, inAfter = SchemaFacts (before[command]['input']), SchemaFacts (after[command]['input'])
        outBefore, outAfter = SchemaFacts (before[command]['output']), SchemaFacts (after[command]['output'])
        removed += ['{} input {}'.format (command, path.lstrip ('.'))
                    for path in Outermost (inBefore['fields'] - inAfter['fields'])]
        removed += ['{} answer field {}'.format (command, path.lstrip ('.'))
                    for path in Outermost (outBefore['fields'] - outAfter['fields'])]
        # Required inside an object that was there already; a new optional object's own required
        # fields take nothing from a call written before it.
        existed = {path.replace ('[]', '') for path in inBefore['fields']} | {''}
        tightened += ['{} now requires {}'.format (command, path.lstrip ('.'))
                      for path in sorted (inAfter['required'] - inBefore['required'])
                      if path.rsplit ('.', 1)[0].replace ('[]', '') in existed]
        # A value dropped from a field that is still there (a removed field is listed above).
        fields = {path.replace ('[]', '') for path in inAfter['fields']} | {''}
        tightened += ['{} no longer accepts {}'.format (command, value.lstrip ('.'))
                      for value in sorted (inBefore['values'] - inAfter['values'])
                      if value.split (' = ')[0].replace ('[]', '') in fields]
    return removed, tightened


def Listed (items, word, plural=None, quote=False):
    shown = ', '.join (('"{}"'.format (i) if quote else i) for i in items[:8]) + (', ...' if len (items) > 8 else '')
    return '{}: {}'.format (Plural (len (items), word, plural), shown)


def ReleaseType (previous, current, currentDocs=None):
    """('major', 'minor' or 'patch', [why]) for a release of current after the release previous: major
    when it removes something people use (BreakingChanges), minor when it adds a JSON command, a
    Grasshopper component or a marketplace script, patch when it only changes what was there. Added
    components count by file name, so a moved one is not new, and removed ones by GUID; a command by
    its class, so a command whose class was renamed counts as removed and new."""
    for ref in (previous, current):
        if subprocess.run (['git', 'rev-parse', '--verify', '--quiet', ref + '^{commit}'], capture_output=True).returncode != 0:
            raise SystemExit ('release_notes.py: unknown ref ' + ref)
    removed, tightened = BreakingChanges (previous, current, currentDocs)
    commands = sorted (RegisteredCommandsAt (current) - RegisteredCommandsAt (previous))
    names = lambda ref: {os.path.basename (path)[:-len ('.cs')] for path in ComponentsAt (ref)}
    components = sorted (names (current) - names (previous))
    scriptsBefore, scriptsAfter = MarketplaceAt (previous), MarketplaceAt (current)
    # Quoted: a script's name may hold a comma ("Story Level, Keep Model").
    scripts = [scriptsAfter[slug] for slug in sorted (set (scriptsAfter) - set (scriptsBefore))]
    added = []
    for items, word, quote in ((commands, 'new command', False), (components, 'new Grasshopper component', False),
                               (scripts, 'new marketplace script', True)):
        if items:
            added.append (Listed (items, word, quote=quote))
    notMajor = [Listed (tightened, 'tightened input') + ' (listed in the notes, not a major release)'] if tightened else []
    if removed:
        return 'major', [Listed (removed, 'removal')] + added + notMajor
    if added:
        return 'minor', added + notMajor
    return 'patch', ['no new command, Grasshopper component or marketplace script since ' + previous] + notMajor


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
    highlights, notes, fixes = ReleaseNotesBetween (previous, current)

    descriptions = {}
    before, after = CommandsAt (previous), CommandsAt (current, descriptions)
    added = sorted (set (after) - set (before), key=lambda name: (after[name], name))
    componentsBefore, componentsAfter = ComponentsAt (previous), ComponentsAt (current)
    newComponents = len (componentsAfter - componentsBefore)
    scriptsBefore, scriptsAfter = MarketplaceAt (previous), MarketplaceAt (current)
    newScripts = [scriptsAfter[slug] for slug in sorted (set (scriptsAfter) - set (scriptsBefore))]

    # What's new, by what the user works with; the highlights first, at most MAX_NEW lines in all.
    everything = [('**{}**'.format (note), note) for note in highlights] + [(note, note) for note in notes]
    shown, folded = everything[:MAX_NEW], everything[MAX_NEW:]
    byGroup = collections.OrderedDict ((key, []) for key, _ in GROUPS)
    for text, note in shown:
        key = Classify (note)
        byGroup[key].append (text.replace (note, UnderItsHeading (note, key)))
    count = {
        'scripts': '{} in the [script marketplace]({}/scripts/){}'.format (
            Plural (len (newScripts), 'new script'), SITE_URL,
            ': ' + ', '.join ('*{}*'.format (name) for name in newScripts) if 0 < len (newScripts) <= 4 else '') if newScripts else '',
        'grasshopper': Plural (newComponents, 'new component') if newComponents else '',
        'commands': Plural (len (added), 'new command') if added else '',
    }
    lines = ["## What's new"]
    for key, title in GROUPS:
        if not byGroup[key] and not count.get (key):
            continue
        lines += ['', '**{}**'.format (title) + (' · ' + count[key] if count.get (key) else '')]
        lines += ['- ' + text for text in byGroup[key]]
    if len (lines) == 1:
        lines = [] if fixes else ["## What's new", '', '- Fixes and smaller improvements.']
    if folded:
        lines += ['', '<details><summary>And {}</summary>'.format (Plural (len (folded), 'more change')), '']
        lines += ['- ' + text for text, _ in folded]
        lines += ['', '</details>']
    if fixes:
        # A bug users could hit that no longer happens: they need to know they can rely on it again.
        lines += ['', '## Fixed', '']
        lines += ['- ' + fix for fix in fixes[:MAX_FIXES]]
        if fixes[MAX_FIXES:]:
            lines += ['', '<details><summary>And {}</summary>'.format (Plural (len (fixes) - MAX_FIXES, 'more fix', 'more fixes')), '']
            lines += ['- ' + fix for fix in fixes[MAX_FIXES:]]
            lines += ['', '</details>']
    removed, tightened = BreakingChanges (previous, current)
    if removed or tightened:
        # What a script or definition written for the previous release may trip over: what was removed,
        # and the inputs that are now required or no longer take a value.
        lines += ['', '## May need your scripts updated', '']
        lines += ['- Removed: ' + item for item in removed[:MAX_FIXES]] + ['- ' + item for item in tightened[:MAX_FIXES]]
        rest = removed[MAX_FIXES:] + tightened[MAX_FIXES:]
        if rest:
            lines += ['', '<details><summary>And {}</summary>'.format (Plural (len (rest), 'more')), '']
            lines += ['- ' + item for item in rest]
            lines += ['', '</details>']
    if added:
        # The new commands by name, per group, folded: a busy week adds dozens, and the command
        # reference says what each does.
        lines += ['', '<details><summary>The {}</summary>'.format (Plural (len (added), 'new command')), '']
        groups = collections.OrderedDict ()
        for name in added:
            groups.setdefault (after[name], []).append (name)
        lines += ['- **{}:** {}'.format (group, ', '.join (names)) for group, names in groups.items ()]
        lines += ['', 'What each does: the [command reference]({}/archicad-addon/).'.format (SITE_URL)]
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



def NextMonday (now=None):
    """The day (YYYY-MM-DD, UTC) of the next weekly release: Mondays at 04:47 UTC (weekly_release.yml)."""
    now = now or datetime.datetime.now (datetime.timezone.utc)
    days = (7 - now.weekday ()) % 7
    if days == 0 and (now.hour, now.minute) >= (4, 47):
        days = 7
    return (now + datetime.timedelta (days=days)).strftime ('%Y-%m-%d')


def NextVersion (carried, kind):
    """The version a release of kind ships as when main carries carried, as weekly_release.yml works it
    out: a patch keeps it, a minor goes to the next minor (2.2.1 -> 2.3.0) and a major to the next major
    (2.2.1 -> 3.0.0), unless carried already has that form (2.3.0 for a minor), set by hand."""
    major, minor, patch = (int (part) for part in carried.split ('.'))
    if kind == 'minor' and patch != 0:
        return '{}.{}.0'.format (major, minor + 1)
    if kind == 'major' and (minor != 0 or patch != 0):
        return '{}.0.0'.format (major + 1)
    return carried


def NextReleaseVersion (previous, current):
    """{'version', 'kind'} of the next release by what it changes (ReleaseType), or None when that
    cannot be told. A pull request labelled major-release, which the release also counts, is not seen."""
    try:
        carried = json.loads (FileAt (current, 'tools/package_info.json') or '{}').get ('version', '')
        if not re.match (r'^\d+\.\d+\.\d+$', carried):
            return None
        kind, _ = ReleaseType (previous, current)
    except (Exception, SystemExit):
        return None
    return {'version': NextVersion (carried, kind), 'kind': kind}


def NextRelease (previous, current, now=None):
    """What the next release brings, for the website's Roadmap page (docs/roadmap/next-release.js): the
    same lines, groups and counts as Summary, as data. The page shows the lines as written (English,
    like the release notes) and translates everything around them."""
    for ref in (previous, current):
        if subprocess.run (['git', 'rev-parse', '--verify', '--quiet', ref + '^{commit}'], capture_output=True).returncode != 0:
            raise SystemExit ('release_notes.py: unknown ref ' + ref)
    highlights, notes, fixes = ReleaseNotesBetween (previous, current)
    before, after = CommandsAt (previous), CommandsAt (current)
    added = sorted (set (after) - set (before), key=lambda name: (after[name], name))
    newComponents = len (ComponentsAt (current) - ComponentsAt (previous))
    scriptsBefore, scriptsAfter = MarketplaceAt (previous), MarketplaceAt (current)
    newScripts = [scriptsAfter[slug] for slug in sorted (set (scriptsAfter) - set (scriptsBefore))]

    lines = collections.OrderedDict ((key, []) for key, _ in GROUPS)
    for note in highlights:
        key = Classify (note)
        lines[key].append ({'text': UnderItsHeading (note, key), 'highlight': True})
    for note in notes:
        key = Classify (note)
        lines[key].append ({'text': UnderItsHeading (note, key), 'highlight': False})
    counts = {'scripts': len (newScripts), 'grasshopper': newComponents, 'commands': len (added)}
    groups = [{'key': key, 'lines': lines[key], 'count': counts.get (key, 0)}
              for key, _ in GROUPS if lines[key] or counts.get (key)]
    commands = collections.OrderedDict ()
    for name in added:
        commands.setdefault (after[name], []).append (name)
    return {
        'version': 1,
        'since': previous,
        'next': NextReleaseVersion (previous, current),
        'date': NextMonday (now),
        'groups': groups,
        'fixes': fixes,
        'newScripts': newScripts,
        'newCommands': [{'group': group, 'names': names} for group, names in commands.items ()],
    }


def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n')[0])
    parser.add_argument ('--previous', required=True, help='the previous release tag')
    parser.add_argument ('--current', default='HEAD', help='the ref being released (default: HEAD)')
    parser.add_argument ('--version', help='the version being released, for the compare link (not needed with --json)')
    parser.add_argument ('--generated', help="GitHub's generated release notes (releases/generate-notes), as a file")
    parser.add_argument ('--json', action='store_true', help='write what the next release brings as JSON, for the website')
    parser.add_argument ('--release-type', action='store_true',
                         help='write "major", "minor" or "patch" for the next release, then why, one reason a line')
    parser.add_argument ('--current-docs', help='with --release-type: the folder where generate_addon_docs.py wrote the '
                         'command reference of --current (default: the one committed at --current)')
    args = parser.parse_args ()
    if args.release_type:
        kind, why = ReleaseType (args.previous, args.current, args.current_docs)
        sys.stdout.write ('\n'.join ([kind] + why) + '\n')
        return
    if args.json:
        json.dump (NextRelease (args.previous, args.current), sys.stdout, ensure_ascii=False, indent=1)
        sys.stdout.write ('\n')
        return
    if not args.version:
        parser.error ('--version is needed for the release notes')
    sys.stdout.write (Summary (args.previous, args.current, args.version, args.generated))


if __name__ == '__main__':
    main ()
