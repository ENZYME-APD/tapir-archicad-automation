"""The checks a pull request's change can break: what the community test runner runs besides its own.

A pull request's own checks (the files it adds or changes under archicad-addon/Test/checks/) prove
that its change does what it says. What it may break elsewhere is found by the checks of the commands
its change reaches: the commands whose code it changes, or whose code calls a function, class or
variable it changes, through any number of helpers, and the commands whose schemas refer to a shared
definition it changes. Running every check on every pull request tested 632 checks for a three-line
change; every check runs on main once a day instead (the test baseline, baseline_failure_issues.yml).

    python3 tools/related_checks.py BASE [--out related-checks.json]

The change is the one from the commit BASE to the working tree's commit (HEAD), which must be checked
out: the code is read from the working tree. Prints, and writes to --out, a JSON object:

    {"commands": [the Tapir commands the change reaches],
     "checks": [the check files, by file name, that call one of them, the pull request's own included],
     "own": [the check files the change adds or changes],
     "every": true when only every check can test it, with "why"}

Every check: a new Archicad version (archicad-addon/devkits.json), a change to the build
(CMakeLists.txt, *.cmake, archicad-addon/Tools/), or a file under archicad-addon/Sources/ this
cannot read (a resource, a C++ file it cannot parse). A change no command reaches (the palette, a
dialog) has no related checks: a try by hand tests it (needs-try).

A command that more than WIDE checks call (GetDetailsOfElements, CreateWalls) is reached by most
changes to the element code; only its checks named after it (get_details_of_elements_*.json), or
whose file name names an Archicad element type that a changed definition's name names (Railing in
ApplyRailingRailEndChange), are taken for it, so a change to the railing part of
GetDetailsOfElements runs the railing checks, not the wall ones.

Standard library only; reads C++ with tools/move_functions.py.
"""

import argparse
import json
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert (0, str (Path (__file__).resolve ().parent))
import move_functions as mf  # noqa: E402

CHECKS = 'archicad-addon/Test/checks/'
SOURCES = 'archicad-addon/Sources/'
SCHEMA_DEFINITIONS = 'archicad-addon/Sources/RFIX/Images/CommonSchemaDefinitions.json'
WIDE = 40
EVERY = (
    (re.compile (r'^archicad-addon/devkits\.json$'), 'a new or changed Archicad version (devkits.json)'),
    (re.compile (r'(^|/)CMakeLists\.txt$|\.cmake$|^archicad-addon/Tools/'), 'a change to how the add-on is built'),
)
IDENTIFIER = re.compile (r'[A-Za-z_]\w*')
RETURN_NAME = re.compile (r'return\s+"(\w+)"')


def Git (*args):
    return subprocess.run (['git', *args], capture_output=True, text=True, check=True).stdout


# --- the add-on's code ----------------------------------------------------------------------------

class Code:
    """The top-level definitions of every source file, which command each belongs to, and who uses whom."""

    def __init__ (self, root):
        self.root = root
        self.commandOf = {}      # command class -> command name
        self.definitions = {}    # file -> [Definition]
        self.unparsed = []
        texts = {}
        for path in mf.SourceFiles (root):
            text = path.read_text (encoding='utf-8', errors='replace')
            try:
                self.definitions[path] = mf.Parse (text)
            except ValueError:
                self.unparsed.append (str (path.relative_to (root)))
                continue
            texts[path] = text
            for d in self.definitions[path]:
                if d.name.endswith ('::GetName') and d.kind == 'function':
                    m = RETURN_NAME.search (text[d.start:d.end])
                    if m:
                        self.commandOf[d.name.split ('::')[-2]] = m.group (1)
        self.users = {}          # key -> {owner keys whose code names it}
        self.lineStarts = {}
        self.texts = texts
        for path, definitions in self.definitions.items ():
            code, _ = mf.Mask (texts[path])
            for d in definitions:
                owner = self.Owner (d.name)
                for word in set (IDENTIFIER.findall (code[d.start:d.end])):
                    if word != owner:
                        self.users.setdefault (word, set ()).add (owner)

    def Changed (self, diff):
        """The definitions, as they are now, whose lines a diff of the head (made with -U0, no context
        lines) adds, changes or removes lines in."""
        names = []
        path = None
        for line in diff.splitlines ():
            if line.startswith ('+++ '):
                target = line[4:].strip ()
                path = None if target == '/dev/null' else self.root / re.sub (r'^b/', '', target)
                continue
            m = re.match (r'@@ -\d+(?:,\d+)? \+(\d+)(?:,(\d+))? @@', line)
            if not m or path not in self.texts:
                continue  # a removed file: whoever used it changed too, or the add-on would not build
            first, count = int (m.group (1)), int (m.group (2) if m.group (2) is not None else 1)
            text = self.texts[path]
            starts = self.lineStarts.setdefault (path, [0] + [k.end () for k in re.finditer ('\n', text)])
            lines = range (first, first + count) if count else (first, first + 1)  # removed lines: around them
            for number in lines:
                pos = starts[min (max (number, 1), len (starts)) - 1]
                for d in self.definitions[path]:
                    if d.start <= pos < d.end and d.name not in names:
                        names.append (d.name)
        return names

    def Owner (self, name):
        """The key of a definition: its command class, else its class, else its own name."""
        parts = name.split ('::')
        return parts[-2] if len (parts) > 1 else parts[-1]

    def Commands (self, owners):
        """The commands the changed definitions (by owner key) reach through their users."""
        seen, todo, commands = set (owners), list (owners), set ()
        while todo:
            key = todo.pop ()
            if key in self.commandOf:
                commands.add (self.commandOf[key])
                continue  # a command's users are other commands calling it as a helper: rare, and named
            for user in self.users.get (key, ()):
                if user not in seen:
                    seen.add (user)
                    todo.append (user)
        return commands

    def ReferringTo (self, names):
        """The owner keys of the definitions whose text (schema strings included) refers to #/<name>."""
        owners = set ()
        patterns = [f'#/{n}"' for n in names] + [f'#/{n}\\"' for n in names]
        for path, definitions in self.definitions.items ():
            text = self.texts[path]
            for d in definitions:
                body = text[d.start:d.end]
                if any (p in body for p in patterns):
                    owners.add (self.Owner (d.name))
        return owners


def ChangedSchemaDefinitions (root, base):
    """The shared schema definitions the change touches, and with them those referring to them at any
    depth."""
    path = root / SCHEMA_DEFINITIONS
    if not path.exists ():
        return set (), set ()
    text = path.read_text (encoding='utf-8')
    tops = [(m.start (), m.group (1)) for m in re.finditer (r'^    "(\w+)"\s*:', text, re.M)]
    lineStarts = [0] + [m.end () for m in re.finditer ('\n', text)]
    changed = set ()
    for m in re.finditer (r'^@@ -\d+(?:,\d+)? \+(\d+)(?:,(\d+))? @@', Git ('diff', '-U0', base, 'HEAD', '--', SCHEMA_DEFINITIONS), re.M):
        first, count = int (m.group (1)), int (m.group (2) or 1)
        for line in range (max (first, 1), first + max (count, 1)):
            pos = lineStarts[min (line - 1, len (lineStarts) - 1)]
            before = [name for start, name in tops if start <= pos]
            if before:
                changed.add (before[-1])
    direct = set (changed)
    try:
        definitions = json.loads (text)
    except ValueError:
        return direct, changed
    grown = True
    while grown:
        grown = False
        for name, value in definitions.items ():
            if name not in changed and any (f'#/{c}"' in json.dumps (value) for c in changed):
                changed.add (name)
                grown = True
    return direct, changed


# --- the checks -----------------------------------------------------------------------------------

def CommandsCalled (value):
    found = set ()
    if isinstance (value, dict):
        if isinstance (value.get ('command'), str):
            found.add (value['command'])
        for item in value.values ():
            found |= CommandsCalled (item)
    elif isinstance (value, list):
        for item in value:
            found |= CommandsCalled (item)
    return found


def ReadChecks (root):
    checks = {}
    for path in sorted ((root / CHECKS).glob ('*.json')):
        try:
            checks[path.name] = CommandsCalled (json.loads (path.read_text (encoding='utf-8')))
        except ValueError:
            checks[path.name] = set ()
    return checks


def CamelWords (name):
    return [re.sub (r'(?<=[a-z]{3})s$', '', p.lower ())
            for p in re.findall (r'[A-Z]+(?![a-z])|[A-Z]?[a-z]+|\d+', name.replace ('::', ' '))]


def ElementTypes (root):
    """Archicad's element types (ElementType, MEPElementType), as their words: what tells a change to the
    railing part of a command from one to its wall part. Types whose one word is common in other names
    (Arc, Line, Text, Detail, Object, Group) are left out."""
    try:
        definitions = json.loads ((root / SCHEMA_DEFINITIONS).read_text (encoding='utf-8'))
    except (OSError, ValueError):
        return []
    types = []
    for name in ('ElementType', 'MEPElementType'):
        for value in (definitions.get (name) or {}).get ('enum', []):
            words = CamelWords (value)
            if words and words not in types and value not in AMBIGUOUS_TYPES:
                types.append (words)
    return types


AMBIGUOUS_TYPES = {'Arc', 'Line', 'Text', 'Detail', 'Object', 'Group', 'Unknown', 'SectElem', 'CamSet'}


def Named (types, names):
    """The element types (as words) that the names name: their words in a row in one of them."""
    found = []
    for name in names:
        words = CamelWords (name)
        for t in types:
            if t not in found and any (words[i:i + len (t)] == t for i in range (len (words) - len (t) + 1)):
                found.append (t)
    return found


def NamesType (fileName, words):
    return re.search ('(^|_)' + '_'.join (words) + r's?(_|\.json$)', fileName) is not None


def Snake (command):
    return re.sub (r'(?<!^)(?=[A-Z])', '_', command).lower ()


def Select (checks, commands, kinds):
    """The checks that call the commands. A wide command (more than WIDE checks call it) gives only its
    checks named after it or after an element type the change names (kinds)."""
    selected = set ()
    for command in commands:
        names = {name for name, called in checks.items () if command in called}
        if len (names) <= WIDE:
            selected |= names
        else:
            selected |= {n for n in names if n.startswith (Snake (command) + '_') or n == Snake (command) + '.json'
                         or any (NamesType (n, k) for k in kinds)}
    return selected


# --- the change -----------------------------------------------------------------------------------

def Related (root, base):
    changed = [line.split ('\t') for line in Git ('diff', '--name-status', '--no-renames', base, 'HEAD').splitlines () if line]
    files = {parts[-1]: parts[0] for parts in changed}
    own = sorted (Path (f).name for f, status in files.items ()
                  if f.startswith (CHECKS) and f.endswith ('.json') and status != 'D')
    result = {'commands': [], 'checks': own, 'own': own, 'every': False, 'why': ''}
    for f in files:
        for pattern, why in EVERY:
            if pattern.search (f):
                result.update (every=True, why=why)
                return result
    sourceFiles = [f for f in files if f.startswith (SOURCES)]
    if not sourceFiles:
        return result
    code = Code (root)
    unreadable = [f for f in sourceFiles
                  if Path (f).suffix not in mf.SOURCE_SUFFIXES and f != SCHEMA_DEFINITIONS and files[f] != 'D']
    unreadable += [f for f in code.unparsed if f in files]
    if unreadable:
        result.update (every=True, why='a change this cannot follow to its commands: ' + ', '.join (sorted (unreadable)[:5]))
        return result
    changedNames = code.Changed (Git ('diff', '-U0', base, 'HEAD', '--', SOURCES))
    owners = {code.Owner (name) for name in changedNames}
    direct, schemaNames = ChangedSchemaDefinitions (root, base) if SCHEMA_DEFINITIONS in files else (set (), set ())
    owners |= code.ReferringTo (schemaNames)
    changedNames += sorted (direct)
    commands = code.Commands (owners)
    checks = ReadChecks (root)
    result['commands'] = sorted (commands)
    result['checks'] = sorted (set (own) | Select (checks, commands, Named (ElementTypes (root), changedNames)))
    return result


def main (argv=None):
    parser = argparse.ArgumentParser (description=__doc__.split ('\n\n')[0])
    parser.add_argument ('base')
    parser.add_argument ('--out')
    args = parser.parse_args (argv)
    root = Path (Git ('rev-parse', '--show-toplevel').strip ())
    result = Related (root, args.base)
    text = json.dumps (result, indent=1) + '\n'
    if args.out:
        Path (args.out).write_text (text, encoding='utf-8')
    sys.stdout.write (text)
    return 0


if __name__ == '__main__':
    sys.exit (main ())
