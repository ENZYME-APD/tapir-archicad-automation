"""How much C++ the add-on needs per command, at one or two git revisions (#3214).

    python tools/code_size.py                 # the working tree
    python tools/code_size.py origin/main HEAD  # a pull request against its base

Counts the lines of archicad-addon/Sources/**/*.cpp and *.hpp and the commands registered in
AddOnMain.cpp (RegisterCommand<...>). With two revisions it prints both and the change, as a
Markdown table, for the build check's job summary. Standard library only.
"""

import re
import subprocess
import sys
from pathlib import Path

SOURCES = 'archicad-addon/Sources'


def Measure (revision=None):
    """(C++ lines, commands, largest file and its lines) of a revision, or of the working tree."""
    files = {}
    if revision is None:
        for path in Path (SOURCES).rglob ('*'):
            if path.suffix in ('.cpp', '.hpp'):
                files[str (path)] = path.read_text (encoding='utf-8', errors='replace')
    else:
        names = subprocess.run (['git', 'ls-tree', '-r', '--name-only', revision, SOURCES],
                                capture_output=True, text=True, check=True).stdout.split ()
        for name in names:
            if name.endswith (('.cpp', '.hpp')):
                files[name] = subprocess.run (['git', 'show', f'{revision}:{name}'], capture_output=True,
                                              check=True).stdout.decode ('utf-8', errors='replace')
    lines = {name: text.count ('\n') for name, text in files.items ()}
    main = next ((text for name, text in files.items () if name.endswith ('/AddOnMain.cpp')), '')
    commands = len (re.findall (r'RegisterCommand\s*<', main))
    largest = max (lines, key=lines.get) if lines else ''
    return sum (lines.values ()), commands, largest, lines.get (largest, 0)


def main (argv):
    revisions = argv[:2] or [None]
    rows = [(r or 'working tree', *Measure (r)) for r in revisions]
    print ('| | C++ lines | Commands | Lines per command | Largest file |')
    print ('|---|---|---|---|---|')
    for name, total, commands, largest, largestLines in rows:
        per = f'{total / commands:.0f}' if commands else '-'
        print (f'| {name} | {total:,} | {commands} | {per} | {Path (largest).name} ({largestLines:,}) |')
    if len (rows) == 2:
        (_, t0, c0, _, _), (_, t1, c1, _, _) = rows
        print (f'\nChange: {t1 - t0:+,} lines, {c1 - c0:+} commands.')
    return 0


if __name__ == '__main__':
    sys.exit (main (sys.argv[1:]))
