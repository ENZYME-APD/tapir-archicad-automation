#!/usr/bin/env python3
"""Write the fixed options of the commands' inputs for the Grasshopper plugin.

An input of a command that takes one of a few fixed words (an element type, a
reference line location, a text justification) has them as an `enum` in its
schema. This writes them, per command and input key, to
grasshopper-plugin/TapirGrasshopperPlugin/Resources/InputOptions.json, which the
plugin carries: a component's "Add options list" menu reads it to offer a
drop-down for such an input instead of making the user type the word.

The keys are normalized as the plugin normalizes the names of its inputs
(`normalize` here and `InputOptions.Normalize` in the plugin must stay the same),
so "ReferenceLineLocations" finds "referenceLineLocation". A key that has
different options in different places of one command's schema is left out, as
the plugin could not tell which one an input means. A long list a shared schema
definition holds (the element types, ...) is written once under "lists", and a
command's input refers to it as "#<definition>". Under "settings" it also writes,
for each tool of the ToolSettings tables, the kind of value each setting takes
(Number, Integer, Boolean, Text, Guid or Json), which the Settings components
convert their inputs and outputs to.

    python tools/generate_gh_input_options.py            # write the file
    python tools/generate_gh_input_options.py --check    # fail when it is stale
    python tools/generate_gh_input_options.py --report   # inputs of components it covers
"""

import argparse
import json
import pathlib
import re
import sys

sys.path.insert (0, str (pathlib.Path (__file__).resolve ().parent))

import new_gh_component  # noqa: E402

OUTPUT = pathlib.Path ('grasshopper-plugin/TapirGrasshopperPlugin/Resources/InputOptions.json')
SHARED_MIN = 8
TOOL_SETTINGS = pathlib.Path ('grasshopper-plugin/TapirGrasshopperPlugin/ToolSettings')
COMPONENTS = pathlib.Path ('grasshopper-plugin/TapirGrasshopperPlugin/Components')


def normalize (name):
    """The name of an input or a key, lower case, singular, Guid as Id.

    The same rules as InputOptions.Normalize in the plugin."""
    n = re.sub (r'[^a-z0-9]', '', name.lower ())
    if n.endswith ('indices'):
        return n[:-7] + 'index'
    if n.endswith ('indexes'):
        return n[:-2]
    if n.endswith ('guids'):
        return n[:-5] + 'id'
    if n.endswith ('guid'):
        return n[:-4] + 'id'
    if n.endswith ('ies'):
        return n[:-3] + 'y'
    if n.endswith ('s') and not n.endswith ('ss'):
        return n[:-1]
    return n


def enum_options (schemas, schema):
    """normalized key -> options, of every enum input at any depth of the schema."""
    found = {}

    def add (key, values):
        found.setdefault (normalize (key), set ()).add (tuple (values))

    def walk (node, key, depth):
        if depth > 25:
            return
        node = schemas.resolve (node)
        values = [v for v in node.get ('enum') or [] if isinstance (v, str)]
        if key and values:
            add (key, values)
        for sub in (node.get ('oneOf') or []) + (node.get ('anyOf') or []) + (node.get ('allOf') or []):
            walk (sub, key, depth + 1)
        if isinstance (node.get ('items'), dict):
            walk (node['items'], key, depth + 1)
        for name, child in (node.get ('properties') or {}).items ():
            walk (child, name, depth + 1)

    walk (schema or {}, None, 0)
    return {k: list (v.pop ()) for k, v in found.items () if len (v) == 1}


def object_properties (schemas, node, depth=0):
    """The properties of an object schema, merged over its oneOf/anyOf/allOf alternatives."""
    node = schemas.resolve (node)
    props = dict (node.get ('properties') or {})
    if depth < 6:
        for key in ('oneOf', 'anyOf', 'allOf'):
            for sub in node.get (key) or []:
                for name, value in object_properties (schemas, sub, depth + 1).items ():
                    props.setdefault (name, value)
    return props


def batch_item_properties (schemas, schema):
    """The properties of the items of a command's one array of objects (its batch), e.g. wallsData."""
    for value in object_properties (schemas, schema).values ():
        value = schemas.resolve (value)
        if value.get ('type') == 'array':
            props = object_properties (schemas, value.get ('items') or {})
            if props:
                return props
    return {}


def setting_kinds (repo, schemas, commands):
    """tool -> {key: kind} of every setting in the ToolSettings tables: what the Settings
    components convert a value to (Number, Integer, Boolean, Text, Guid or Json). A key the
    tool's Create command takes has the kind of its parameter, any other the kind its
    GetDetailsOfElements schema reads."""
    result = {}
    for path in sorted ((repo / TOOL_SETTINGS).glob ('*.json')):
        table = json.loads (path.read_text (encoding='utf-8-sig'))
        names = table.get ('commands') or {}
        create = (names.get ('create') or '').removesuffix ('Command')
        written = batch_item_properties (schemas, (commands.get (create) or {}).get ('input'))
        read = object_properties (schemas, {'$ref': '#/' + names['getSchema']}) if names.get ('getSchema') else {}
        kinds = {}
        for field in table.get ('fields') or []:
            for key, props in ((field.get ('set'), written), (field.get ('get'), read)):
                if isinstance (key, str) and key not in kinds and key in props:
                    kind = schemas.kind (props[key])
                    kinds[key] = 'Json' if kind.startswith ('Point') else kind
        result[table['tool']] = dict (sorted (kinds.items ()))
    return result


def build (repo, *, commands=None):
    schemas = new_gh_component.Schemas (repo)
    if commands is None:
        commands = new_gh_component.read_commands (repo)
    result = {}
    for name in sorted (commands):
        options = enum_options (schemas, commands[name]['input'])
        if options:
            result[name] = dict (sorted (options.items ()))
    # A long list that a shared definition holds (the element types, ...) is
    # written once under its name, and the commands refer to it as "#Name".
    named = {}
    for def_name, node in sorted (schemas.common.items ()):
        values = node.get ('enum') if isinstance (node, dict) else None
        if values and len (values) >= SHARED_MIN and all (isinstance (v, str) for v in values):
            named.setdefault (tuple (values), def_name)
    lists = {}
    for options in result.values ():
        for key, values in options.items ():
            def_name = named.get (tuple (values))
            if def_name:
                lists[def_name] = values
                options[key] = '#' + def_name
    # The plugin lists the favorites of each element type.
    lists['ElementType'] = schemas.resolve ({'$ref': '#/ElementType'}).get ('enum', [])
    return {'lists': dict (sorted (lists.items ())), 'commands': result,
            'settings': setting_kinds (repo, schemas, commands)}


def render (data):
    """One command per line, so a change reads well in a diff."""
    lines = ['{', '  "lists": {']
    lists = list (data['lists'].items ())
    for i, (name, values) in enumerate (lists):
        comma = ',' if i < len (lists) - 1 else ''
        lines.append ('    ' + json.dumps (name) + ': ' + json.dumps (values, ensure_ascii=False) + comma)
    lines += ['  },', '  "commands": {']
    items = list (data['commands'].items ())
    for i, (name, options) in enumerate (items):
        comma = ',' if i < len (items) - 1 else ''
        lines.append ('    ' + json.dumps (name) + ': ' + json.dumps (options, ensure_ascii=False) + comma)
    lines += ['  },', '  "settings": {']
    tools = list (data['settings'].items ())
    for i, (name, kinds) in enumerate (tools):
        comma = ',' if i < len (tools) - 1 else ''
        lines.append ('    ' + json.dumps (name) + ': ' + json.dumps (kinds, ensure_ascii=False) + comma)
    lines += ['  }', '}', '']
    return '\n'.join (lines)


# ----------------------------------------------------------------- report --

COMMAND_RE = re.compile (r'CommandName\s*=>\s*"([A-Za-z0-9]+)"')
INPUT_RE = re.compile (r'\b(?:In[A-Z][A-Za-z]*|Field|SchemaParameter\.(?:Field|Value)|new Field)\s*\(\s*"([A-Za-z0-9]+)"')


def report (repo, data):
    """How many inputs of today's components the table gives options to."""
    covered = []
    for path in sorted ((repo / COMPONENTS).rglob ('*.cs')):
        text = path.read_text (encoding='utf-8-sig')
        match = COMMAND_RE.search (text)
        if not match:
            continue
        options = data['commands'].get (match.group (1), {})
        for name in INPUT_RE.findall (text):
            values = options.get (normalize (name))
            if isinstance (values, str):
                values = data['lists'][values[1:]]
            if values:
                covered.append ((path.stem, name, values))
    for component, name, values in covered:
        print (f'{component}.{name}: {", ".join (values[:6])}{" ..." if len (values) > 6 else ""}')
    print (f'{len (covered)} inputs of {len ({c for c, _, _ in covered})} components get fixed options.')


def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n\n')[0])
    parser.add_argument ('--repo', type=pathlib.Path, default=pathlib.Path ('.'))
    parser.add_argument ('--check', action='store_true', help='fail when the file is not current')
    parser.add_argument ('--report', action='store_true', help='list the inputs of components it covers')
    args = parser.parse_args ()
    data = build (args.repo)
    if args.report:
        report (args.repo, data)
        return 0
    text = render (data)
    path = args.repo / OUTPUT
    if args.check:
        current = path.read_text (encoding='utf-8') if path.exists () else ''
        if current != text:
            print (f'{OUTPUT} is not current: run python tools/generate_gh_input_options.py', file=sys.stderr)
            return 1
        print (f'{OUTPUT} is current.')
        return 0
    path.write_text (text, encoding='utf-8', newline='\n')
    print (f'Wrote {OUTPUT}: {len (data["commands"])} commands.')
    return 0


if __name__ == '__main__':
    sys.exit (main ())
