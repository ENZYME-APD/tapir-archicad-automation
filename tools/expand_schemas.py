"""Prints every command's input and response schema with the shared definitions expanded.

The docs generator (tools/generate_addon_docs.py) writes the schemas as they are, with
{"$ref": "#/<Name>"} pointing into the shared definitions. Compare the expanded trees
for inspection, including documentation by default. For validation-rule comparison
and separate annotation reporting, see check_schema_refinement.py.

    python tools/generate_addon_docs.py
    python tools/expand_schemas.py --out before.json        # on main
    ... make the change, run generate_addon_docs.py again ...
    python tools/expand_schemas.py --out after.json
    python tools/expand_schemas.py --compare before.json after.json

It reads docs/archicad-addon/command_definitions.js and common_schema_definitions.js (the
generator's output). Standard library only.
"""

import argparse
import json
import os
import sys

import schemas

DOCS_DIR = os.path.join (os.path.dirname (os.path.abspath (__file__)), '..', 'docs', 'archicad-addon')


def ReadJsVariable (path):
    """ The generated files are 'var gName = <JSON>;'. """
    with open (path, encoding='utf-8') as file:
        return schemas.parse_generated (file.read ())


def Expand (node, definitions, stack, ignoreDescriptions):
    return schemas.expand (node, definitions, stack, ignoreDescriptions)


def ExpandAll (docsDir, ignoreDescriptions):
    return schemas.expand_commands (schemas.load_snapshot (docsDir), ignoreDescriptions)


def Compare (beforePath, afterPath):
    with open (beforePath, encoding='utf-8') as file:
        before = json.load (file)
    with open (afterPath, encoding='utf-8') as file:
        after = json.load (file)
    changed = []
    for name in sorted (set (before) | set (after)):
        if name not in before:
            changed.append (name + ': new command')
        elif name not in after:
            changed.append (name + ': removed')
        else:
            for part in ('input', 'output'):
                if before[name][part] != after[name][part]:
                    changed.append (name + ': ' + part + ' schema differs')
    for line in changed:
        print (line)
    print ('{} command(s) differ.'.format (len (changed)) if changed else 'All expanded schemas are the same.')
    return 1 if changed else 0


def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n')[0])
    parser.add_argument ('--docs-dir', default=DOCS_DIR, help='where generate_addon_docs.py wrote its output')
    parser.add_argument ('--out', help='write the expanded schemas to this file (default: stdout)')
    parser.add_argument ('--ignore-descriptions', action='store_true',
                         help='leave out schema annotations, to compare only the structure')
    parser.add_argument ('--compare', nargs=2, metavar=('BEFORE', 'AFTER'),
                         help='compare two outputs; lists the commands whose expanded schemas differ')
    args = parser.parse_args ()

    if args.compare:
        return Compare (*args.compare)
    expanded = ExpandAll (args.docs_dir, args.ignore_descriptions)
    text = json.dumps (expanded, indent=1, sort_keys=True, ensure_ascii=False)
    if args.out:
        with open (args.out, 'w', encoding='utf-8') as file:
            file.write (text + '\n')
        print ('{} commands written to {}'.format (len (expanded), args.out))
    else:
        print (text)
    return 0


if __name__ == '__main__':
    sys.exit (main ())
