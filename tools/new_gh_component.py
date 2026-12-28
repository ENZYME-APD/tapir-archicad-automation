"""Write the Grasshopper component of a Tapir command from its schemas, and its icon's plumbing.

The mechanical part of a new component, which used to be written by hand for each
command: the class in the folder and Grasshopper group of the command's group, its
inputs and outputs from the command's input and response schemas, a new ComponentGuid,
the icon (a 24x24 SVG in IconSource/, rendered to Resources/<Name>.png) and its entries
in Properties/Resources.resx and Resources.Designer.cs.

The class declares its inputs and outputs and leaves the work to SchemaCommand
(Components/SchemaCommand.cs): a top-level value of the input schema becomes an input
(a point for {x, y(, z)}, an identifier for {guid}, JSON text for any other object),
and the one array of objects a command takes for a batch (e.g. "doors" of
RecreateDoors) one list input per field of those objects. The response gives the
outputs the same way: executionResults become ErrorMessages, and an array of objects
one list output per field. Get... commands become accessor components (they run by
themselves), every other command an executor (it runs on the Execute button).

What is left to a person or the issue bot: the icon, which starts as a placeholder
that `check` refuses (draw it in the style of IconSource/, then run `icon`), and better
inputs where a plain mapping is poor (a curve instead of a JSON polygon, a tree for
nested lists, a value list for an enum).

Commands:

    python tools/new_gh_component.py missing [--json]
        The commands without a component (as the Grasshopper coverage counts them).
    python tools/new_gh_component.py add <Command> [<Command> ...]
        Writes the component of each command, a placeholder icon and its resources.
    python tools/new_gh_component.py icon <Name> [<Name> ...]
        Renders IconSource/<Name>.svg to Resources/<Name>.png (needs resvg_py:
        pip install resvg_py, or tools/requirements-icons.txt, the version the bots use)
        and adds the icon's resource entries if missing.
    python tools/new_gh_component.py check
        Fails when an icon is still the placeholder, or a component's icon has no
        PNG or resource entry. The Grasshopper build check runs it.

Run from the repository root (or give --repo). Standard library only, except resvg_py
for `icon` and `add`, which renders the placeholder (without it, `add` writes no PNG
and says so).
"""

import argparse
import base64
import collections
import json
import pathlib
import re
import struct
import sys
import uuid

# The script's own folder, also when it runs from a copy with python3 -I (which leaves it off sys.path).
sys.path.insert (0, str (pathlib.Path (__file__).resolve ().parent))

import generate_addon_docs  # noqa: E402
import generate_gh_coverage  # noqa: E402

PLUGIN = pathlib.Path ('grasshopper-plugin/TapirGrasshopperPlugin')
COMMON_SCHEMAS = pathlib.Path ('archicad-addon/Sources/RFIX/Images/CommonSchemaDefinitions.json')
RULES = pathlib.Path ('tools/gh_coverage_rules.json')
PLACEHOLDER_MARK = 'data-placeholder="new_gh_component.py"'
PLACEHOLDER_SVG = (
    '<svg width="24" height="24" viewBox="0 0 24 24" fill="none" xmlns="http://www.w3.org/2000/svg" '
    + PLACEHOLDER_MARK + '>'
    '<rect x="2.5" y="2.5" width="19" height="19" rx="1.5" fill="white" stroke="#28292C" stroke-dasharray="2 2"/>'
    '<path d="M9.5 9.5a2.5 2.5 0 1 1 3.5 2.3c-.6.3-1 .8-1 1.5v.7" stroke="#28292C" stroke-linecap="round"/>'
    '<circle cx="12" cy="17" r=".75" fill="#28292C"/></svg>\n')
RESX_ENTRY = (
    '  <data name="{name}" type="System.Resources.ResXFileRef, System.Windows.Forms">\n'
    '    <value>..\\Resources\\{name}.png;System.Drawing.Bitmap, System.Drawing, Version=4.0.0.0, '
    'Culture=neutral, PublicKeyToken=b03f5f7f11d50a3a</value>\n'
    '  </data>\n')
DESIGNER_ENTRY = (
    '\n'
    '        internal static System.Drawing.Bitmap {name}\n'
    '        {{\n'
    '            get {{\n'
    '                object obj = ResourceManager.GetObject ("{name}", resourceCulture);\n'
    '                return ((System.Drawing.Bitmap) (obj));\n'
    '            }}\n'
    '        }}\n')
ICON_USE_RE = re.compile (r'Properties\.Resources\.([A-Za-z_][A-Za-z0-9_]*)')
GROUP_USE_RE = re.compile (r'\bGroupNames\.([A-Za-z_][A-Za-z0-9_]*)')
VERB_RE = re.compile (r'^[A-Z][a-z]+')
NAME_RE = re.compile (r'^[A-Za-z_][A-Za-z0-9_]*$')
# Longer enums are left to the command reference.
MAX_ENUM_LISTED = 12


class ToolError (Exception):
    pass


# ------------------------------------------------------------- the Add-On --

def read_commands (repo):
    """name -> {group, description, input, output} of every registered command."""
    root = str (repo.resolve ())
    # generate_addon_docs finds the sources next to itself; the bots run a copy of it.
    generate_addon_docs.REPO_ROOT = root
    generate_addon_docs.SOURCES_DIR = str (repo.resolve () / 'archicad-addon' / 'Sources')
    generate_addon_docs.COMMON_SCHEMA_FILE = str (repo.resolve () / COMMON_SCHEMAS)
    generate_addon_docs.DEVKITS_JSON = str (repo.resolve () / 'archicad-addon' / 'devkits.json')
    sources = generate_addon_docs.Sources (generate_addon_docs.GetDocsArchicadVersion ())
    interpreter = generate_addon_docs.Interpreter (sources)
    commands = {}
    for group, items in generate_addon_docs.CollectCommandGroups (sources, interpreter):
        for item in items:
            commands[item['name']] = {
                'group': group,
                'description': item['description'],
                'input': json.loads (item['inputScheme']) if item['inputScheme'] else None,
                'output': json.loads (item['outputScheme']) if item['outputScheme'] else None,
            }
    return commands


def missing_commands (repo, commands, classes):
    """The commands no component sends, without those the coverage rules rule out."""
    used = generate_gh_coverage.used_commands (classes, commands)
    rules = json.loads ((repo / RULES).read_text (encoding='utf-8')) if (repo / RULES).exists () else {}

    def ruled_out (name, group):
        for section in ('skip', 'notApplicable'):
            data = rules.get (section, {})
            if data.get ('items', {}).get (name) or data.get ('groups', {}).get (group):
                return True
            if any (re.search (p, name) for p in data.get ('patterns', {})):
                return True
        return False

    return [name for name, command in commands.items ()
            if name not in used and not ruled_out (name, command['group'])]


# ---------------------------------------------------------------- schemas --

class Schemas:
    def __init__ (self, repo):
        self.common = json.loads ((repo / COMMON_SCHEMAS).read_text (encoding='utf-8-sig'))

    def resolve (self, node, depth=0):
        """The node with its $ref replaced by the definition (its own description wins)."""
        if not isinstance (node, dict):
            return {}
        if '$ref' in node and depth < 20:
            target = self.common.get (node['$ref'].lstrip ('#/'), {})
            merged = dict (self.resolve (target, depth + 1))
            merged.update ({k: v for k, v in node.items () if k != '$ref'})
            return merged
        return node

    def alternatives (self, node):
        """The resolved alternatives of a oneOf/anyOf node, or the node itself."""
        node = self.resolve (node)
        subs = node.get ('oneOf') or node.get ('anyOf')
        if subs:
            result = []
            for sub in subs:
                result += self.alternatives (sub)
            return result
        return [node]

    def is_error_item (self, node):
        node = self.resolve (node)
        return node.get ('type', 'object') == 'object' and set ((node.get ('properties') or {}).keys ()) == {'error'}

    def kind (self, node):
        """The SchemaKind of a value."""
        alternatives = [a for a in self.alternatives (node) if not self.is_error_item (a)]
        kinds = {self._kind (a) for a in alternatives}
        return kinds.pop () if len (kinds) == 1 else 'Json'

    def _kind (self, node):
        t = node.get ('type')
        if t == 'string':
            return 'Text'
        if t == 'number':
            return 'Number'
        if t == 'integer':
            return 'Integer'
        if t == 'boolean':
            return 'Boolean'
        if t == 'object':
            props = node.get ('properties') or {}
            keys = set (props)
            if keys == {'guid'}:
                return 'Guid'
            if {'x', 'y'} <= keys <= {'x', 'y', 'z'} and all (self.resolve (props[k]).get ('type') == 'number' for k in keys):
                return 'Point3D' if 'z' in keys else 'Point2D'
        return 'Json'

    def object_fields (self, node):
        """The properties of an array's item objects (all alternatives but the error item), in order,
        and whether an item can be an error; None when the items are not objects."""
        node = self.resolve (node)
        if node.get ('type') != 'array':
            return None
        fields, required, can_fail = {}, set (), False
        for alternative in self.alternatives (node.get ('items') or {}):
            if self.is_error_item (alternative):
                can_fail = True
                continue
            if alternative.get ('type', 'object') != 'object' or not alternative.get ('properties'):
                return None
            for key, value in alternative['properties'].items ():
                fields.setdefault (key, value)
            required |= set (alternative.get ('required') or [])
        if not fields:
            return None
        return fields, required, can_fail

    def description (self, node, fallback, as_json=False):
        node = self.resolve (node)
        text = (node.get ('description') or '').strip ()
        alternatives = self.alternatives (node)
        enum = next ((a.get ('enum') for a in alternatives if a.get ('enum')), None)
        if enum and len (enum) <= MAX_ENUM_LISTED and not any (isinstance (v, bool) for v in enum):
            text = (text + ' ' if text else '') + 'One of: ' + ', '.join (str (v) for v in enum) + '.'
        if as_json:
            text = (text + ' ' if text else '') + 'As JSON.'
        return text or fallback


# ------------------------------------------------------------------ names --

def pascal (key):
    return key[:1].upper () + key[1:]


def plural (word):
    if word.endswith ('s'):
        return word
    if word.endswith (('x', 'ch', 'sh')):
        return word + 'es'
    if word.endswith ('y') and word[-2:-1] not in 'aeiou':
        return word[:-1] + 'ies'
    return word + 's'


def param_name (key, kind, many):
    """The Grasshopper name of a JSON key: elementId -> ElementGuid(s), height -> Height(s)."""
    name = pascal (key)
    if kind == 'Guid' and name.endswith ('Id'):
        name = name[:-2] + 'Guid'
    if many and kind not in ('Boolean', 'Json'):
        name = plural (name)
    if kind == 'Json':
        name += '_JSON'
    return name


def unique (names, name):
    result, n = name, 2
    while result in names:
        result, n = f'{name}{n}', n + 1
    names.add (result)
    return result


# ----------------------------------------------------- inputs and outputs --

def plan_inputs (schemas, schema):
    """(batch key or None, [(factory, key, name, kind, description, optional, list)])."""
    schema = schemas.resolve (schema) if schema else {}
    props = schema.get ('properties') or {}
    required = set (schema.get ('required') or [])
    batch = None
    batch_candidates = [k for k, v in props.items () if schemas.object_fields (v)]
    if batch_candidates:
        batch = next ((k for k in batch_candidates if k in required), batch_candidates[0])
    names, inputs = set (), []
    for key, value in props.items ():
        if key == batch:
            fields, field_required, _ = schemas.object_fields (value)
            for field_key, field_value in fields.items ():
                kind = schemas.kind (field_value)
                inputs.append (('Field', field_key, unique (names, param_name (field_key, kind, True)), kind,
                                schemas.description (field_value, pascal (field_key) + ' of each item.', kind == 'Json'),
                                field_key not in field_required, False))
            continue
        resolved = schemas.resolve (value)
        if resolved.get ('type') == 'array' and schemas.kind (resolved.get ('items') or {}) != 'Json':
            kind = schemas.kind (resolved['items'])
            inputs.append (('Value', key, unique (names, param_name (key, kind, False)), kind,
                            schemas.description (value, pascal (key) + '.', kind == 'Json'), key not in required, True))
            continue
        kind = schemas.kind (value)
        inputs.append (('Value', key, unique (names, param_name (key, kind, False)), kind,
                        schemas.description (value, pascal (key) + '.', kind == 'Json'), key not in required, False))
    return batch, inputs


def plan_outputs (schemas, schema):
    """[(factory, arrayKey, key, name, kind, description, list)]."""
    schema = schemas.resolve (schema) if schema else {}
    props = schema.get ('properties') or {}
    names, outputs = set (), []
    for key, value in props.items ():
        resolved = schemas.resolve (value)
        if key == 'executionResults':
            outputs.append (('Value', None, key, unique (names, 'ErrorMessages'), 'ErrorMessages',
                             'Error message of each item (empty when the operation succeeded on it).', False))
            continue
        if key == 'error' and schemas.kind (value) == 'Json' and 'message' in (resolved.get ('properties') or {}):
            outputs.append (('Value', None, key, unique (names, 'Error'), 'Error',
                             'The error message, when the command failed.', False))
            continue
        fields = schemas.object_fields (value)
        if fields:
            item_fields, _, can_fail = fields
            for field_key, field_value in item_fields.items ():
                kind = schemas.kind (field_value)
                outputs.append (('ItemField', key, field_key, unique (names, param_name (field_key, kind, True)), kind,
                                 schemas.description (field_value, pascal (field_key) + ' of each item.', kind == 'Json'), False))
            if can_fail:
                outputs.append (('ItemField', key, 'error', unique (names, 'ErrorMessages'), 'Error',
                                 'Error message of each item (empty when it succeeded).', False))
            continue
        if resolved.get ('type') == 'array' and schemas.kind (resolved.get ('items') or {}) != 'Json':
            kind = schemas.kind (resolved['items'])
            outputs.append (('Value', None, key, unique (names, param_name (key, kind, False)), kind,
                             schemas.description (value, pascal (key) + '.', kind == 'Json'), True))
            continue
        kind = schemas.kind (value)
        outputs.append (('Value', None, key, unique (names, param_name (key, kind, False)), kind,
                         schemas.description (value, pascal (key) + '.', kind == 'Json'), False))
    return outputs


# -------------------------------------------------------------- the class --

def cs_string (text, indent, width=96):
    """A C# string expression: text in chunks of about width characters joined by +."""
    escaped = text.replace ('\\', '\\\\').replace ('"', '\\"').replace ('\r', '').replace ('\n', '\\n')
    chunks, rest = [], escaped
    while len (rest) > width:
        cut = rest.rfind (' ', 0, width) + 1
        if cut <= 0:
            cut = width
        while cut > 1 and (len (rest[:cut]) - len (rest[:cut].rstrip ('\\'))) % 2:
            cut -= 1
        chunks.append (rest[:cut])
        rest = rest[cut:]
    chunks.append (rest)
    return (' +\n' + ' ' * indent).join (f'"{c}"' for c in chunks)


def placement (classes, commands, command):
    """(folder, GroupNames member) for a command: those of the components of the commands of its group
    that start with the same verb, else those of its group, else General."""
    used = generate_gh_coverage.used_commands (classes, commands)
    group = commands[command]['group']
    verb = VERB_RE.match (command)
    verb = verb.group (0) if verb else ''
    same_verb, same_group = collections.Counter (), collections.Counter ()
    for name, owners in used.items ():
        if commands.get (name, {}).get ('group') != group:
            continue
        for owner in generate_gh_coverage.components_of (classes, owners):
            info = classes[owner]
            parts = pathlib.PurePosixPath (info['path']).parts
            if len (parts) < 3 or parts[0] != 'Components':
                continue
            group_name = GROUP_USE_RE.search (info['text'])
            if not group_name:
                continue
            key = (parts[1], group_name.group (1))
            same_group[key] += 1
            if name.startswith (verb):
                same_verb[key] += 1
    for counter in (same_verb, same_group):
        if counter:
            return counter.most_common (1)[0][0]
    return 'GeneralComponents', 'General'


def class_text (command, info, folder, group_name, batch, inputs, outputs):
    accessor = command.startswith ('Get')
    base = 'ArchicadAccessorComponent' if accessor else 'ArchicadExecutorComponent'
    lines = [
        'using Grasshopper.Kernel;',
        'using System;',
        '',
        f'namespace TapirGrasshopperPlugin.Components.{folder}',
        '{',
        '    // Written by tools/new_gh_component.py from the schemas of ' + command + '.',
        f'    public class {command}Component : {base}',
        '    {',
        f'        public override string CommandName => "{command}";',
        '',
        '        private static readonly SchemaCommand Command = new SchemaCommand(',
        f'            {json.dumps (batch) if batch else "null"},',
    ]

    def declarations (items):
        if not items:
            return ['            null']
        result = ['            new[]', '            {']
        for n, item in enumerate (items):
            result.append (item + (',' if n < len (items) - 1 else ''))
        result.append ('            }')
        return result

    input_items = []
    for factory, key, name, kind, description, optional, many in inputs:
        args = [json.dumps (key), json.dumps (name), f'SchemaKind.{kind}', cs_string (description, 24)]
        if optional:
            args.append ('optional: true')
        if many:
            args.append ('list: true')
        input_items.append (f'                SchemaParameter.{factory}(\n                    ' +
                            ',\n                    '.join (args) + ')')
    output_items = []
    for factory, array_key, key, name, kind, description, many in outputs:
        args = ([json.dumps (array_key)] if factory == 'ItemField' else []) + \
               [json.dumps (key), json.dumps (name), f'SchemaKind.{kind}', cs_string (description, 24)]
        if many:
            args.append ('list: true')
        output_items.append (f'                SchemaParameter.{factory}(\n                    ' +
                             ',\n                    '.join (args) + ')')
    lines += [line + ',' if i == len (declarations (input_items)) - 1 else line
              for i, line in enumerate (declarations (input_items))]
    lines += declarations (output_items)
    lines[-1] += ');'
    lines += [
        '',
        f'        public {command}Component()',
        '            : base(',
        f'                "{command}",',
        '                ' + cs_string (info['description'], 16) + ',',
        f'                GroupNames.{group_name})',
        '        {',
        '        }',
        '',
        '        protected override void AddInputs() => Command.AddInputs(this);',
        '',
        '        protected override void AddOutputs() => Command.AddOutputs(this);',
        '',
        '        protected override void Solve(',
        '            IGH_DataAccess da) =>',
        '            Command.Solve(',
        '                this,',
        '                da,',
        '                parameters => TryGetCadResponse(CommandName, parameters, ToAddOn, out var response)',
        '                    ? response',
        '                    : null);',
        '',
        '        protected override System.Drawing.Bitmap Icon =>',
        f'            Properties.Resources.{command};',
        '',
        '        public override Guid ComponentGuid =>',
        f'            new Guid("{uuid.uuid4 ()}");',
        '    }',
        '}',
        '',
    ]
    return '\n'.join (lines)


# -------------------------------------------------------------- the icons --

def png_size (data):
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise ToolError ('the renderer did not return a PNG')
    return struct.unpack ('>II', data[16:24])


def render_png (svg_text):
    try:
        import resvg_py
    except ImportError:
        raise ToolError ('resvg_py is not installed (pip install resvg_py); it renders the icons')
    if hasattr (resvg_py, 'svg_to_bytes'):
        data = resvg_py.svg_to_bytes (svg_string=svg_text, width=24, height=24)
    else:
        data = resvg_py.svg_to_base64 (svg_string=svg_text, width=24, height=24)
    data = base64.b64decode (data) if isinstance (data, str) else bytes (data)
    if png_size (data) != (24, 24):
        raise ToolError ('the icon did not render at 24x24: %dx%d' % png_size (data))
    return data


def register_icon (plugin, name):
    """Adds the icon's entries to Resources.resx and Resources.Designer.cs, when missing."""
    if not NAME_RE.match (name):
        raise ToolError (f'{name!r} is not an icon name (letters, digits and _)')
    resx = plugin / 'Properties' / 'Resources.resx'
    designer = plugin / 'Properties' / 'Resources.Designer.cs'
    text = resx.read_text (encoding='utf-8')
    if f'<data name="{name}"' not in text:
        end = text.rindex ('</root>')
        resx.write_text (text[:end] + RESX_ENTRY.format (name=name) + text[end:], encoding='utf-8', newline='\n')
    text = designer.read_text (encoding='utf-8')
    if not re.search (r'\bSystem\.Drawing\.Bitmap ' + re.escape (name) + r'\b', text):
        end = text.rindex ('}', 0, text.rindex ('}'))  # the class's closing brace, before the namespace's
        end = text.rindex ('\n', 0, end) + 1
        designer.write_text (text[:end].rstrip ('\n') + '\n' + DESIGNER_ENTRY.format (name=name) + text[end:],
                             encoding='utf-8', newline='\n')


def write_icon (plugin, name, required=True):
    """Renders IconSource/<name>.svg to Resources/<name>.png; False when resvg_py is missing and not required."""
    if not NAME_RE.match (name):
        raise ToolError (f'{name!r} is not an icon name (letters, digits and _)')
    svg = plugin / 'IconSource' / f'{name}.svg'
    if not svg.exists ():
        raise ToolError (f'{svg} does not exist')
    try:
        data = render_png (svg.read_text (encoding='utf-8'))
    except ToolError:
        if required:
            raise
        return False
    (plugin / 'Resources' / f'{name}.png').write_bytes (data)
    return True


# --------------------------------------------------------------- commands --

def cmd_missing (repo, args):
    commands = read_commands (repo)
    classes = generate_gh_coverage.read_plugin (repo / PLUGIN)
    missing = missing_commands (repo, commands, classes)
    if args.json:
        print (json.dumps ([{'name': n, 'group': commands[n]['group']} for n in missing], indent=2))
    else:
        for name in missing:
            print (f'{name}\t{commands[name]["group"]}')
    return 0


def cmd_add (repo, args):
    commands = read_commands (repo)
    plugin = repo / PLUGIN
    classes = generate_gh_coverage.read_plugin (plugin)
    schemas = Schemas (repo)
    used = generate_gh_coverage.used_commands (classes, commands)
    status = 0
    for command in args.commands:
        if command not in commands:
            print (f'{command}: no such command in AddOnMain.cpp', file=sys.stderr)
            status = 1
            continue
        if command in used and not args.force:
            print (f'{command}: already sent by {", ".join (used[command])} (--force writes another)', file=sys.stderr)
            status = 1
            continue
        folder, group_name = placement (classes, commands, command)
        path = plugin / 'Components' / folder / f'{command}Component.cs'
        if path.exists ():
            print (f'{command}: {path} exists', file=sys.stderr)
            status = 1
            continue
        batch, inputs = plan_inputs (schemas, commands[command]['input'])
        outputs = plan_outputs (schemas, commands[command]['output'])
        path.parent.mkdir (parents=True, exist_ok=True)
        path.write_text (class_text (command, commands[command], folder, group_name, batch, inputs, outputs),
                         encoding='utf-8', newline='\n')
        svg = plugin / 'IconSource' / f'{command}.svg'
        if not svg.exists ():
            svg.write_text (PLACEHOLDER_SVG, encoding='utf-8', newline='\n')
        rendered = write_icon (plugin, command, required=False)
        register_icon (plugin, command)
        print (f'{command}: {path.relative_to (repo)} ({len (inputs)} inputs, {len (outputs)} outputs, '
               f'GroupNames.{group_name})')
        if not rendered:
            print (f'{command}: no PNG written, resvg_py is not installed; run `icon {command}` where it is',
                   file=sys.stderr)
    return status


def cmd_icon (repo, args):
    plugin = repo / PLUGIN
    for name in args.names:
        write_icon (plugin, name)
        register_icon (plugin, name)
        print (f'{name}: Resources/{name}.png')
    return 0


def cmd_check (repo, args):
    plugin = repo / PLUGIN
    resx = (plugin / 'Properties' / 'Resources.resx').read_text (encoding='utf-8')
    designer = (plugin / 'Properties' / 'Resources.Designer.cs').read_text (encoding='utf-8')
    problems = []
    for svg in sorted ((plugin / 'IconSource').glob ('*.svg')):
        if PLACEHOLDER_MARK in svg.read_text (encoding='utf-8'):
            problems.append (f'IconSource/{svg.name} is still the placeholder: draw the icon in the style of '
                             f'the others, then run `python tools/new_gh_component.py icon {svg.stem}`')
    for path in sorted ((plugin / 'Components').rglob ('*.cs')):
        text = path.read_text (encoding='utf-8-sig')
        for name in sorted (set (ICON_USE_RE.findall (text))):
            if f'<data name="{name}"' not in resx:
                problems.append (f'{path.relative_to (plugin)}: icon {name} has no entry in Resources.resx')
            elif f'..\\Resources\\{name}.png' in resx and not (plugin / 'Resources' / f'{name}.png').exists ():
                problems.append (f'{path.relative_to (plugin)}: Resources/{name}.png is missing')
            if not re.search (r'\bSystem\.Drawing\.Bitmap ' + re.escape (name) + r'\b', designer):
                problems.append (f'{path.relative_to (plugin)}: icon {name} has no property in Resources.Designer.cs')
    for problem in problems:
        print (problem, file=sys.stderr)
    if not problems:
        print ('The components\' icons are complete.')
    return 1 if problems else 0


def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n\n')[0])
    parser.add_argument ('--repo', type=pathlib.Path, default=pathlib.Path ('.'), help='the repository root')
    sub = parser.add_subparsers (dest='command', required=True)
    p = sub.add_parser ('missing', help='the commands without a component')
    p.add_argument ('--json', action='store_true')
    p.set_defaults (run=cmd_missing)
    p = sub.add_parser ('add', help='write the components of the commands')
    p.add_argument ('commands', nargs='+')
    p.add_argument ('--force', action='store_true', help='also for a command a component already sends')
    p.set_defaults (run=cmd_add)
    p = sub.add_parser ('icon', help='render IconSource/<Name>.svg and register it')
    p.add_argument ('names', nargs='+')
    p.set_defaults (run=cmd_icon)
    p = sub.add_parser ('check', help='fail on placeholder icons and missing icon resources')
    p.set_defaults (run=cmd_check)
    args = parser.parse_args ()
    if not (args.repo / PLUGIN).is_dir ():
        parser.error (f'{args.repo / PLUGIN} not found: run from the repository root or give --repo')
    try:
        return args.run (args.repo, args)
    except (ToolError, generate_addon_docs.GeneratorError) as e:
        print (f'Error: {e}', file=sys.stderr)
        return 1


if __name__ == '__main__':
    sys.exit (main ())
