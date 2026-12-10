#!/usr/bin/env python3
"""Inventory of the Grasshopper plugin's components, for the cleanup of the plugin.

    python tools/gh_inventory.py inventory [--out FILE.csv]   every component, one row each
    python tools/gh_inventory.py parity [--out FILE.md]       old Create/Modify components a
                                                             tool component replaces, key by key

The inventory lists, per component class: its file, class, display name, ribbon panel
(GroupNames), exposure, GUID, the Tapir commands it names, who first added its file and when
(from git), and the tool component that replaces it, if one does.

The parity report reads, for each old component that sends a Create or Modify command a tool
component (Components/DesignToolsComponents, DocumentToolsComponents) also sends, the command
keys its inputs write (its Field entries), and says for each whether the tool component can
write that key: through a field of its ToolSettings table in one of its JSON panels, one of its
geometry inputs, or one of its plain inputs (ElementID, LayerIndex, DrawOrder, FavoriteName). An
old component whose every key the tool component reaches can be hidden; one with gaps needs the
tool component extended first, or stays. It is a static reading of the code, so a person checks
each verdict before a component is hidden.

Standard library only; run from anywhere in the repository.
"""

import argparse
import csv
import io
import json
import os
import re
import subprocess
import sys

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), os.pardir))
PLUGIN = os.path.join(ROOT, 'grasshopper-plugin', 'TapirGrasshopperPlugin')
COMPONENTS = os.path.join(PLUGIN, 'Components')
TOOL_DIRS = ('DesignToolsComponents', 'DocumentToolsComponents')
TOOL_SETTINGS = os.path.join(PLUGIN, 'ToolSettings')

# The plain inputs every tool component has, and the command keys they write.
PLAIN_KEYS = {'id', 'elementId', 'layerIndex', 'drawIndex', 'favoriteName'}

BOT_AUTHORS = ('Claude', 'claude[bot]', 'github-actions[bot]')

CLASS_RE = re.compile(r'\bclass\s+(\w+)\s*(?::\s*([\w.<>, ]+?))?\s*\{', re.S)
GUID_RE = re.compile(r'ComponentGuid\s*=>\s*new\s+Guid\s*\(\s*"([0-9a-fA-F-]{36})"')
BASE_NAME_RE = re.compile(r':\s*base\s*\(\s*"([^"]+)"')
GROUP_RE = re.compile(r'GroupNames\.(\w+)')
EXPOSURE_RE = re.compile(r'GH_Exposure\.(\w+)')
STRING_RE = re.compile(r'"([A-Za-z][A-Za-z0-9]*)"')
FIELD_RE = re.compile(r'new\s+Field\s*\(\s*(?:"([^"]+)"|\w+\s*\([^)]*\))\s*,\s*"([^"]+)"\s*,\s*FieldKind\.(\w+)')
# Keys a hand-written component writes that are only parts of a point or a guid, or the
# array its items go in.
NOT_SETTINGS = {'x', 'y', 'z', 'guid'}
ARRAY_KEY_RE = re.compile(r'new\s+JObject\s*\{\s*\["(\w+)"\]\s*=\s*\w+\s*\}')
COMMAND_PROP_RE = re.compile(r'(Create|Modify)Command\s*=>\s*"(\w+)"')
ARRAY_PROP_RE = re.compile(r'(Create|Modify)Keys\s*=>\s*(\w+)\s*;')
SET_DECL_RE = re.compile(
    r'(?:\bstring\[\]\s+(\w+)\s*=\s*(\{.*?\})\s*;|(\w+)\s*=\s*new\s+(?:HashSet<string>|string\[\])\s*(.*?);)', re.S)
# Keys a tool component writes under another name (PrepareCreateItem): the Create commands of
# 2D elements name the story floorInd.
ALIASES = {'floorInd': 'floorIndex', 'floorIndex': 'floorInd'}
TOOL_NAME_RE = re.compile(r'ToolName\s*=>\s*"(\w+)"')
JSON_GROUPS_RE = re.compile(r'JsonGroups\s*\{\s*get;\s*\}\s*=\s*new\[\]\s*\{(.*?)\}', re.S)
INDEX_KEY_RE = re.compile(r'\["([a-z][A-Za-z0-9]*)"\]')
RENAME_RE = re.compile(r'Rename\s*\(\s*\w+\s*,\s*"(\w+)"\s*,\s*"(\w+)"\s*\)')
COPY_RE = re.compile(r'item\["(\w+)"\]\s*=\s*\w+\s*;')


def read(path):
    with open(path, encoding='utf-8-sig', errors='replace') as f:
        return f.read()


def rel(path):
    return os.path.relpath(path, ROOT).replace(os.sep, '/')


def known_commands():
    """The Tapir commands, from the generated command reference."""
    names = set()
    path = os.path.join(ROOT, 'docs', 'commands.json')
    if os.path.exists(path):
        def walk(node):
            if isinstance(node, dict):
                name = node.get('name')
                if isinstance(name, str) and name[:1].isupper():
                    names.add(name)
                for value in node.values():
                    walk(value)
            elif isinstance(node, list):
                for value in node:
                    walk(value)
        walk(json.loads(read(path)))
    if not names:
        source = read(os.path.join(ROOT, 'archicad-addon', 'Sources', 'AddOnMain.cpp'))
        names = {m.group(1) for m in re.finditer(r'RegisterCommand<\s*(\w+?)(?:Command)?\s*>', source)}
    return names


def first_adds():
    """Path -> (author, date) of the commit that first added it (renames not followed)."""
    try:
        out = subprocess.run(
            ['git', '-C', ROOT, 'log', '--reverse', '--diff-filter=A', '--name-only',
             '--format=@%an\t%ad', '--date=short', '--',
             'grasshopper-plugin/TapirGrasshopperPlugin/Components'],
            capture_output=True, text=True, check=True).stdout
    except (OSError, subprocess.CalledProcessError):
        return {}
    adds, author, date = {}, '', ''
    for line in out.splitlines():
        if line.startswith('@'):
            author, date = line[1:].split('\t', 1)
        elif line.strip() and line not in adds:
            adds[line] = (author, date)
    return adds


def class_segments(text):
    """(class name, base, text of the class up to the next class) for each class in a file."""
    matches = list(CLASS_RE.finditer(text))
    for i, match in enumerate(matches):
        end = matches[i + 1].start() if i + 1 < len(matches) else len(text)
        yield match.group(1), (match.group(2) or '').strip(), text[match.start():end]


def component_files():
    for folder, _, files in os.walk(COMPONENTS):
        for name in sorted(files):
            if name.endswith('.cs'):
                yield os.path.join(folder, name)


def is_tool_file(path):
    return os.path.basename(os.path.dirname(path)) in TOOL_DIRS


def string_sets(text):
    """Name -> strings of each string set or array declared in a file, with the strings of the
    other sets or arrays its initializer names (new HashSet<string>(DetailKeys.Concat(...)))."""
    raw = {(m.group(1) or m.group(3)): (m.group(2) or m.group(4)) for m in SET_DECL_RE.finditer(text)}
    sets = {}
    for name, init in raw.items():
        values = set(re.findall(r'"([^"]+)"', init))
        for other in re.findall(r'\b([A-Z]\w*)\b', init):
            if other in raw and other != name:
                values |= set(re.findall(r'"([^"]+)"', raw[other]))
        sets[name] = values
    return sets


def load_tools():
    """Each tool component: its commands, the keys each takes and the keys it can write."""
    tools = []
    for path in component_files():
        if not is_tool_file(path):
            continue
        text = read(path)
        commands = dict(COMMAND_PROP_RE.findall(text))
        if not commands:
            continue
        # A tool component may take its key sets from its base class (Doors and Windows
        # from OpeningToolComponent): read the base's file too.
        base = re.search(r'\bclass\s+\w+\s*:\s*(\w+)', text)
        base_path = os.path.join(os.path.dirname(path), base.group(1) + '.cs') if base else ''
        if base_path and base.group(1) != 'ElementToolComponent' and os.path.exists(base_path):
            text = read(base_path) + '\n' + text
        sets = string_sets(text)
        keys = {kind: sets.get(var, set()) for kind, var in ARRAY_PROP_RE.findall(text)}
        tool_name = TOOL_NAME_RE.search(text)
        groups_match = JSON_GROUPS_RE.search(text)
        groups = set(re.findall(r'"([^"]+)"', groups_match.group(1))) if groups_match else set()
        # Any JSON input takes any field of the table, by label or API name
        # (ToolSettingsTable.Find); only the fields of a JSON panel are read back by Refresh.
        table_keys, table_hidden = set(), set()
        if tool_name:
            table_path = os.path.join(TOOL_SETTINGS, tool_name.group(1) + '.json')
            if os.path.exists(table_path):
                for field in json.loads(read(table_path)).get('fields', []):
                    if field.get('set'):
                        table_keys.add(field['set'])
                        if field.get('group') not in groups:
                            table_hidden.add(field['set'])
        # Geometry inputs and the keys PrepareCreateItem writes: every key this file
        # writes into a JObject by name, and the targets of its renames.
        geometry = set(INDEX_KEY_RE.findall(text))
        renames = RENAME_RE.findall(text)
        reachable = table_keys | geometry | PLAIN_KEYS
        for source, target in renames:
            if source in reachable:
                reachable.add(target)
            if source in geometry:
                geometry.add(target)
        tools.append({
            'file': rel(path),
            'class': os.path.splitext(os.path.basename(path))[0],
            'create': commands.get('Create'),
            'modify': commands.get('Modify'),
            'createKeys': keys.get('Create', set()),
            'modifyKeys': keys.get('Modify', set()),
            'reachable': reachable,
            'notInPanels': table_hidden - geometry - PLAIN_KEYS,
        })
    return tools


def fields_of(segment):
    """(input label, command key, kind) for each input of an old component. A component that
    declares no Field builds its items by hand: its keys are read from the code that builds them,
    labelled '(code)'."""
    fields = [(m.group(1) or m.group(2), m.group(2), m.group(3)) for m in FIELD_RE.finditer(segment)]
    if fields:
        return fields
    array_keys = set(ARRAY_KEY_RE.findall(segment))
    keys = []
    for key in INDEX_KEY_RE.findall(segment):
        if key not in NOT_SETTINGS and key not in array_keys and key not in keys:
            keys.append(key)
    free = 'AdditionalSettings' in segment
    return [('(code)', key, 'Code') for key in keys] + ([('AdditionalSettings', '', 'AdditionalSettings')] if free else [])


def load_components(commands, adds, tools):
    by_command = {}
    for tool in tools:
        for kind in ('create', 'modify'):
            if tool[kind]:
                by_command[tool[kind]] = (tool, kind)
    rows = []
    for path in component_files():
        text = read(path)
        for name, base, segment in class_segments(text):
            guid = GUID_RE.search(segment)
            if not guid:
                continue
            display = BASE_NAME_RE.search(segment)
            group = GROUP_RE.search(segment)
            exposure = EXPOSURE_RE.search(segment)
            panel = group.group(1) if group else ('DesignTools' if is_tool_file(path) else '')
            names = sorted(set(STRING_RE.findall(segment)) & commands)
            author, date = adds.get(rel(path), ('', ''))
            replaced = ''
            if not is_tool_file(path):
                hits = [by_command[c] for c in names if c in by_command]
                if hits:
                    replaced = hits[0][0]['class']
            rows.append({
                'file': rel(path),
                'class': name,
                'name': display.group(1) if display else name,
                'panel': panel,
                'exposure': exposure.group(1) if exposure else 'primary',
                'guid': guid.group(1).lower(),
                'commands': ' '.join(names),
                'toolComponent': 'yes' if is_tool_file(path) else '',
                'replacedBy': replaced,
                'firstAuthor': author,
                'byBot': 'yes' if author in BOT_AUTHORS else '',
                'firstAdded': date,
                'fields': fields_of(segment),
                'base': base,
            })
    return rows, by_command


def parity(rows, by_command):
    """One entry per old component a tool component replaces."""
    results = []
    for row in rows:
        if not row['replacedBy']:
            continue
        hits = [by_command[c] for c in row['commands'].split() if c in by_command]
        tool, kind = hits[0]
        accepted = tool['createKeys'] | tool['modifyKeys'] if kind == 'create' else tool['modifyKeys']
        keys, gaps, unread, free = [], [], [], False
        for label, key, field_kind in row['fields']:
            if field_kind == 'AdditionalSettings':
                free = True
                continue
            top = key.split('.')[0]  # style.height is written with the whole style object
            names = {top, ALIASES.get(top, top)}
            # A key read from hand-written code may sit inside another (geometry.referencePosition),
            # so only whether the tool component writes it by name is known.
            ok = bool(names & tool['reachable']) and (
                field_kind == 'Code' or bool(names & (accepted | PLAIN_KEYS)) or not accepted)
            keys.append((label, key, ok))
            if not ok:
                gaps.append((label, key))
            elif top in tool['notInPanels']:
                unread.append((label, key))
        if not keys:
            verdict = 'check by hand'
        elif gaps:
            verdict = 'gaps'
        else:
            verdict = 'ready to hide'
        results.append({'row': row, 'tool': tool, 'kind': kind, 'keys': keys, 'gaps': gaps,
                        'unread': unread, 'freeJson': free, 'verdict': verdict})
    return results


def write_inventory(rows, out):
    columns = ['file', 'class', 'name', 'panel', 'exposure', 'guid', 'commands', 'toolComponent',
               'replacedBy', 'firstAuthor', 'byBot', 'firstAdded']
    buffer = io.StringIO()
    writer = csv.DictWriter(buffer, fieldnames=columns, extrasaction='ignore', lineterminator='\n')
    writer.writeheader()
    for row in sorted(rows, key=lambda r: (r['panel'], r['name'].lower())):
        writer.writerow(row)
    emit(buffer.getvalue(), out)


def write_parity(results, out):
    order = {'ready to hide': 0, 'gaps': 1, 'check by hand': 2}
    results = sorted(results, key=lambda r: (order[r['verdict']], r['tool']['class'], r['row']['name']))
    lines = ['# Old components a tool component replaces', '',
             'Generated by `tools/gh_inventory.py parity`: a static reading of the code. '
             'A key counts as reached when the tool component can write it through a field of its '
             'ToolSettings table in one of its JSON panels, a geometry input or a plain input, and its '
             'command takes it. Check each verdict before hiding a component.', '']
    counts = {}
    for r in results:
        counts[r['verdict']] = counts.get(r['verdict'], 0) + 1
    lines.append('| Verdict | Components |')
    lines.append('| --- | --- |')
    for verdict in sorted(counts, key=order.get):
        lines.append(f'| {verdict} | {counts[verdict]} |')
    lines.append('')
    lines.append('| Old component | Exposure | Tool component | Verdict | Keys the tool component does not reach '
                 '| Reached only by API name, not in a JSON panel |')
    lines.append('| --- | --- | --- | --- | --- | --- |')
    for r in results:
        row = r['row']
        gaps = ', '.join(f'{label} (`{key}`)' for label, key in r['gaps']) or '-'
        if r['freeJson']:
            gaps += '; also has a free JSON input (AdditionalSettings)'
        unread = ', '.join(f'`{key}`' for _, key in r['unread']) or '-'
        lines.append(f"| {row['name']} | {row['exposure']} | {r['tool']['class'].replace('Component', '')} "
                     f"| {r['verdict']} | {gaps} | {unread} |")
    lines.append('')
    emit('\n'.join(lines), out)


def emit(text, out):
    if out:
        with open(out, 'w', encoding='utf-8', newline='\n') as f:
            f.write(text)
        print(f'wrote {out}', file=sys.stderr)
    else:
        sys.stdout.write(text)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    parser.add_argument('mode', choices=['inventory', 'parity'])
    parser.add_argument('--out', help='file to write (default: standard output)')
    args = parser.parse_args(argv)
    tools = load_tools()
    rows, by_command = load_components(known_commands(), first_adds(), tools)
    if args.mode == 'inventory':
        write_inventory(rows, args.out)
    else:
        write_parity(parity(rows, by_command), args.out)
    return 0


if __name__ == '__main__':
    sys.exit(main())
