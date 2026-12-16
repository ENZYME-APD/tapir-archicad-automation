"""Generate the field coverage of the Tapir Add-On: which element settings have a command key of their own.

The API coverage checklist (tools/generate_api_coverage.py) counts an ACAPI_*
function as used once Tapir calls it, so a command calling ACAPI_Element_Change
counts even when it leaves most of an element's settings out (#2883). This
lists every field of every element type and says how a script reaches it.

The fields are the rows of archicad-addon/Sources/ElementFieldTable.cpp, which
tools/generate_element_field_table.py generates from the DevKit headers: every
leaf field of every struct of the API_Element union (API_WallType.thickness,
API_RoofType.shellBase.topMat, ...), without padding, reserved members and
pointers. GetElementFields and SetElementFields read and write any of them by
its path, on the Archicad versions that table has (Archicad 29 and 30), so on
those versions every field is reachable. What this report adds is whether a
command also has a key of its own for it, the way CreateWalls has thickness:
that is what a script uses on every Archicad version, with validation and a
readable name.

Status of a field:

- key, written: code outside the field table writes it by name (assigns it or
  sets its change mask, also the mask of a struct type an element holds, or
  goes through a table of member pointers that names it), so a command most
  likely takes it;
- key, read: code reads it by name and none writes it, so a command most likely
  returns it; a rule of tools/field_coverage_rules/ makes it refused (proven) or
  not needed as for a generic-only field, and a refused rule makes a field that a
  command writes only to fail the item (Archicad does not keep it) refused (proven);
- generic only: no code names it; GetElementFields reads it and, unless the
  table marks it read only, SetElementFields writes it;
- refused (proven): no code writes it, and Archicad provably keeps no value written
  there: a "refused" rule of tools/field_coverage_rules/ names the field, its row of
  docs/limits/index.html (an anchor or a text of the page) and the check file and
  row that assert the refusal, and the generator stops with an error when the row,
  the file or the row of the check is missing. It is counted on its own, never as a
  key, so the share can only rise by a refusal a check proves;
- read only: no code names it, and the table marks it read only (owners and
  counts Archicad computes, and the fields that choose an element's shape);
- not needed: no code writes it, and a rule of tools/field_coverage_rules/ rules it out,
  with a reason (a field that describes one placed sub-element rather than a
  setting, for example). A field that code writes keeps its key status whatever a
  rule says, and a rule that matches no field without a write is reported, so a rule
  that a new key has made stale is found.

The headline share (and the badge) is the fields a command can set (key, written);
the share it can read or set counts key, read too. Both leave out the read only,
not needed and refused ones, which can have no key or need none.

It is a static estimate, not a test. A field counts as named when the code
reaches it or one of its members (topMat.hasValue)

- through the union (element.wall.thickness, elem->roof.shellBase.topMat),
- through a variable or parameter of an element struct, or of the type of a
  struct it holds when only a few element structs hold that type, in the same
  function (const API_ShellBaseType& base = roof.shellBase; base.topMat),
- through a parameter of a helper that a call hands the member holding it to, also
  from another helper (ApplyRailEnd (node.defHandrailEnd[i], ...) in a helper given
  the railing's defNode credits what ApplyRailEnd names to defNode.defHandrailEnd),
- or in a change mask (ACAPI_ELEMENT_MASK_SET (mask, API_WallType, thickness)).

Code that assigns or hands over a whole struct the field is in counts too
(element.beam.begC = c; a story visibility passed to a helper), unless the
struct's type is one followed through typed variables: then the helper's own
accesses are what counts (handing a stair's structure to a helper names none of
its fields). Elements of an array match an indexed access (structure[i][j]),
and an alias type (API_DoorType is API_WindowType) shares the coverage of the
type it names.

So "written" means some code writes it, not that a command takes it as input,
and "read" means some code reads it, not that GetDetailsOfElements returns it.

Standard library only. Usage:

    python tools/generate_field_coverage.py \
        --devkit 29=Build/DevKits/AC29/Support --devkit 30=Build/DevKits/AC30/Support \
        --sources archicad-addon/Sources \
        --out-dir out

--rules gives another rules folder (or one rules file) than tools/field_coverage_rules/, whose
*.json files are read sorted by file name (see its README.md).

The newest given DevKit that ElementFieldTable.cpp has a table for is used.

Writes out/field-coverage.json, out/field-coverage.md,
out/field-coverage-summary.md and out/field-coverage-badge.json (a shields.io
endpoint badge, whose share the home page of the website shows).
"""

import argparse
import collections
import datetime
import html
import json
import pathlib
import re

from generate_api_coverage import SVG_THEMES   # the README images share their colours

FIELD_TABLE = 'ElementFieldTable.cpp'
# The generic field commands use the table, not the names.
GENERIC_SOURCES = {'ElementFieldTable.cpp', 'ElementFieldTable.hpp', 'ElementFieldCommands.cpp', 'ElementFieldCommands.hpp'}
REFUSED = 'refused (proven)'
STATUS_ORDER = ['key, written', 'key, read', 'generic only', REFUSED, 'not needed', 'read only']
STATUS_MARK = {'key, written': '✏️', 'key, read': '👁️', 'generic only': '🔧', REFUSED: '⛔', 'not needed': '➖', 'read only': '🔒'}
# Left out of the share of fields with a key: they can have no key, or need none.
NOT_APPLICABLE = (REFUSED, 'not needed', 'read only')
RULES = pathlib.Path (__file__).resolve ().parent / 'field_coverage_rules'

IDENT = r'[A-Za-z_][A-Za-z0-9_]*'
CHAIN = r'((?:\s*(?:\.|->)\s*' + IDENT + r'(?:\s*\[[^\]\n]*\])*)*)'
ROW_RE = re.compile (r'\{\s*"([^"]+)",\s*TF_OFF\s*\(\s*(API_[A-Za-z0-9_]+)\s*,[^)]*\)\s*,\s*TF_SIZE\s*\([^)]*\)\s*,\s*FieldKind::(\w+)\s*,\s*(true|false)\s*,\s*(nullptr|"[^"]*")')
TABLE_RE = re.compile (r'static const FieldTable table = \{\s*"(API_[A-Za-z0-9_]+)",\s*"(' + IDENT + r')"')
STRUCT_START_RE = re.compile (r'\b(?:struct|union)\s+(API_[A-Za-z0-9_]+)\s*(?::[^{;]*)?\{')
MASK_RE = re.compile (r'\bACAPI_ELEMENT_MASK_(SET|CHECK)\s*\(\s*[^,()]+,\s*(API_[A-Za-z0-9_]+)\s*,\s*([A-Za-z0-9_.\[\]]+)\s*\)')
# #define NAME(param) ... with its continued lines: the macro's name, parameter and body.
MASK_MACRO_RE = re.compile (r'#define\s+(' + IDENT + r')\s*\(\s*(' + IDENT + r')\s*\)((?:[^\n]*\\\n)*[^\n]*)')
MAX_TYPED_OWNERS = 6
COMMON_TYPES = {'API_Coord', 'API_Coord3D', 'API_Box', 'API_Box3D', 'API_Guid', 'API_Vector', 'API_Vector3D', 'API_Tranmat',
                'API_RGBColor', 'API_Elem_Head', 'API_OverriddenAttribute', 'API_OverriddenPen', 'API_ExtendedPenType',
                'API_Polygon', 'API_ElemType', 'API_Sector', 'API_UVCoord', 'API_StoryVisibility', 'API_LinkToSettings'}
WRITE_AFTER_RE = re.compile (r'\s*(?:\[[^\]\n]*\]\s*)*(?:[-+*/|&^]?=(?!=)|\+\+|--)')


def read_text (path):
    return path.read_text (encoding='utf-8', errors='replace')


def blank_comments_and_strings (text):
    """The text with comments and string or character literals replaced by spaces, newlines kept."""
    out = []
    i, n = 0, len (text)
    while i < n:
        c = text[i]
        if text.startswith ('//', i):
            j = text.find ('\n', i)
            j = n if j < 0 else j
            out.append (' ' * (j - i))
            i = j
        elif text.startswith ('/*', i):
            j = text.find ('*/', i + 2)
            j = n if j < 0 else j + 2
            out.append (re.sub (r'[^\n]', ' ', text[i:j]))
            i = j
        elif c in '"\'':
            j = i + 1
            while j < n and text[j] != c and text[j] != '\n':
                j += 2 if text[j] == '\\' else 1
            j = min (j + 1, n)
            out.append (' ' * (j - i))
            i = j
        else:
            out.append (c)
            i += 1
    return ''.join (out)


def matching_brace (text, open_pos):
    depth = 0
    for i in range (open_pos, len (text)):
        if text[i] == '{':
            depth += 1
        elif text[i] == '}':
            depth -= 1
            if depth == 0:
                return i
    return len (text)


def read_field_table (path, version):
    """{struct: [{'path', 'kind', 'readOnly', 'variant'}]} and {struct: [union members]} of one version's table."""
    text = read_text (path)
    start = text.find (f'defined (ServerMainVers_{version}00) && !defined (ServerMainVers_{version + 1}00)')
    if start < 0:
        raise SystemExit (f'{path} has no table for Archicad {version}')
    end = min ((p for p in (text.find ('\n#elif', start), text.find ('\n#else', start)) if p >= 0), default=len (text))
    section = text[start:end]
    fields = collections.defaultdict (list)
    for m in ROW_RE.finditer (section):
        if not any (f['path'] == m.group (1) for f in fields[m.group (2)]):
            fields[m.group (2)].append ({'path': m.group (1), 'kind': m.group (3), 'readOnly': m.group (4) == 'true',
                                         'variant': None if m.group (5) == 'nullptr' else m.group (5).strip ('"')})
    members = collections.defaultdict (list)
    for m in TABLE_RE.finditer (section):
        if m.group (2) not in members[m.group (1)]:
            members[m.group (1)].append (m.group (2))
    return fields, members


def type_aliases (support):
    """{name: name}: the element struct names that are another name of one (using API_DoorType = API_WindowType;)."""
    aliases = {}
    for path in sorted ((support / 'Inc').rglob ('*.h*')):
        text = blank_comments_and_strings (read_text (path))
        for m in re.finditer (r'\busing\s+(API_[A-Za-z0-9_]+)\s*=\s*(API_[A-Za-z0-9_]+)\s*;', text):
            aliases[m.group (1)] = m.group (2)
        for m in re.finditer (r'\btypedef\s+(API_[A-Za-z0-9_]+)\s+(API_[A-Za-z0-9_]+)\s*;', text):
            aliases[m.group (2)] = m.group (1)
    return aliases


def struct_bodies (support):
    """{struct name: blanked body} of every API_ struct and union of the DevKit's Inc headers."""
    bodies = {}
    for path in sorted ((support / 'Inc').rglob ('*.h*')):
        text = blank_comments_and_strings (read_text (path))
        for m in STRUCT_START_RE.finditer (text):
            bodies.setdefault (m.group (1), text[m.end ():matching_brace (text, m.end () - 1)])
    return bodies


def struct_typed_members (body):
    """[(type, path)] of the members of a struct body whose type is an API_ struct, arrays and nested unions included."""
    found = []
    depth, start = 0, 0
    for i, c in enumerate (body):
        if c == '{':
            if depth == 0:
                block_start = i
            depth += 1
        elif c == '}':
            depth -= 1
        elif c == ';' and depth == 0:
            statement = body[start:i]
            if '{' in statement:
                # union { ... } u; or struct { ... };
                close = statement.rfind ('}')
                name = statement[close + 1:].strip ()
                prefix = name + '.' if re.fullmatch (IDENT, name) else ''
                found += [(t, prefix + n) for t, n in struct_typed_members (statement[statement.find ('{') + 1:close])]
            else:
                m = re.match (r'\s*(?:const\s+)?(API_[A-Za-z0-9_]+)\s+(' + IDENT + r')\s*(?:\[[^\]]*\]\s*)*$', statement)
                if m:
                    found.append ((m.group (1), m.group (2)))
            start = i + 1
    return found


def nested_member_types (support, structs, max_depth=5):
    """{struct type: [(element struct, path)]}: where the element structs hold a struct of that type, at any depth
    (API_ShellBaseType -> (API_RoofType, 'shellBase'), API_DimBase -> (API_AngleDimensionType, 'base.base'))."""
    bodies = struct_bodies (support)
    nested = collections.defaultdict (list)

    def walk (owner, type_name, prefix, depth):
        if depth > max_depth or type_name not in bodies:
            return
        for member_type, name in struct_typed_members (bodies[type_name]):
            if member_type.endswith (('ID', 'Index')) or member_type == type_name:
                continue
            nested[member_type].append ((owner, prefix + name))
            walk (owner, member_type, prefix + name + '.', depth + 1)

    for struct in structs:
        walk (struct, struct, '', 1)
    return nested


def chain_path (chain):
    """'.shellBase . topMat [0]' -> 'shellBase.topMat'"""
    return '.'.join (re.findall (IDENT, re.sub (r'\[[^\]]*\]', '', chain)))


def function_bodies (blank):
    """(start, end) of the bodies of the outermost functions of a source file."""
    bodies, stack = [], []
    for i, c in enumerate (blank):
        if c == '{':
            in_function = any (stack)
            before = blank[max (0, i - 300):i].rstrip ()
            is_function = (not in_function
                           and re.search (r'\)\s*(?:const\s*)?(?:noexcept\s*)?(?:override\s*)?(?:->\s*[\w:<>&* ]+)?(?::\s*[^;{}]*)?$', before) is not None
                           and not re.search (r'\b(?:if|for|while|switch|catch)\s*\([^;{}]*\)\s*$', before))
            stack.append (is_function)
            if is_function:
                bodies.append ([i + 1, None])
        elif c == '}' and stack:
            if stack.pop () and not any (stack):
                bodies[-1][1] = i
    return [(s, e) for s, e in bodies if e is not None]


def split_top_level (text):
    """The parts of a parameter or argument list, split at the commas outside brackets."""
    parts, depth, start = [], 0, 0
    for i, c in enumerate (text):
        if c in '([{':
            depth += 1
        elif c in ')]}':
            depth -= 1
        elif c == ',' and depth == 0:
            parts.append (text[start:i])
            start = i + 1
    parts.append (text[start:])
    return [part.strip () for part in parts] if text.strip () else []


HEAD_RE = re.compile (r'(' + IDENT + r')\s*\(([^()]*(?:\([^()]*\)[^()]*)*)\)\s*(?:const\s*)?(?:noexcept\s*)?(?:override\s*)?(?:->\s*[\w:<>&* ]+)?$')


def helper_parameters (blanks, union_names, member_structs, element_members, decl_re=None, typed=None):
    """Parameters of helper functions that the code hands an element struct held inside another one to
    (element_members: {(struct, member path): type}, such as the API_CWFrameType a curtain wall holds
    in cornerFrameData): [(blank, body start, body end, parameter name, owners)]. Such a type is
    followed through typed variables as the element of its own (a placed frame, cwFrame), and a
    template helper names no type at all, so the arguments of its calls say whose fields it reads
    (AddCurtainWallDefaultFrame (elem.curtainWall.cornerFrameData, ...) reads the curtain wall's).

    An argument counts when it is such a member reached through the union, or through a variable of the
    calling function whose owners are known: a parameter of another such helper, or a typed variable
    (decl_re and typed of scan_sources), also one a range-for or an initializer takes from such a
    member. So a helper that gets a railing's default node hands each rail end model it passes on to its
    own helper (ApplyRailEnd (node.defHandrailEnd[i], ...)): that helper's parameter gets
    defNode.defHandrailEnd, and only what it names through that parameter is credited there. The
    owners are followed from caller to helper until nothing changes. An argument that is not exactly
    such a member (a copy, an expression, a member pointer) hands over nothing."""
    functions = []
    for blank in blanks:
        for start, end in function_bodies (blank):
            m = HEAD_RE.search (blank, max (0, start - 2000), start - 1)
            name, names = None, []
            if m is not None and not blank[m.end ():start - 1].strip ():
                name = m.group (1)
                for parameter in split_top_level (m.group (2)):
                    parameter = parameter.split ('=')[0]
                    found = re.findall (IDENT, parameter)
                    names.append (found[-1] if len (found) > 1 else None)
            functions.append ((blank, start, end, max (0, blank.rfind ('\n\n', 0, start)), name, names))
    definitions = collections.defaultdict (list)
    for index, function in enumerate (functions):
        if function[4]:
            definitions[function[4]].append (index)
    if not definitions:
        return []
    argument_re = re.compile (r'^&?\s*' + IDENT + r'\s*(?:\.|->)\s*(' + union_names + r')\b' + CHAIN + r'\s*$')
    local_re = re.compile (r'^&?\s*(' + IDENT + r')' + CHAIN + r'\s*$')
    call_re = re.compile (r'(?<![\w.:>~])(' + '|'.join (map (re.escape, sorted (definitions, key=len, reverse=True))) + r')\s*\(')
    # A typed local a range-for or an initializer takes from a member: for (const T& x : node.member) / T& x = node.member;
    local_decl_re = re.compile (r'\b(API_[A-Za-z0-9_]+)\b\s*(?:const\s*)?[&*]*\s*(' + IDENT + r')\s*[=:]\s*(&?\s*' + IDENT + CHAIN + r')\s*[;)]')

    # What each function has that does not change: its typed declarations, local declarations from a member, calls.
    statics, derived, calls = [], [], []
    for blank, start, end, scope, name, names in functions:
        entries = collections.defaultdict (list)
        if decl_re is not None:
            for m in decl_re.finditer (blank, scope, end):
                entries[m.group (2)].append ((m.start (), frozenset (typed[m.group (1)])))
        statics.append (entries)
        derived.append ([(m.start (), m.group (1), m.group (2), m.group (3)) for m in local_decl_re.finditer (blank, start, end)])
        found = []
        for m in call_re.finditer (blank, start, end):
            close, depth = None, 0
            for i in range (m.end () - 1, min (end, m.end () + 4000)):
                if blank[i] == '(':
                    depth += 1
                elif blank[i] == ')':
                    depth -= 1
                    if depth == 0:
                        close = i
                        break
            if close is not None:
                found.append ((m.group (1), m.start (), split_top_level (blank[m.end ():close])))
        calls.append (found)

    def owners_at (entries, name, pos):
        before = [e for e in entries.get (name, []) if e[0] < pos]
        return max (before, key=lambda e: e[0])[1] if before else frozenset ()

    def resolve (entries, argument, pos):
        local = local_re.match (argument)
        if local is not None:
            owners = owners_at (entries, local.group (1), pos)
            if owners:
                path = chain_path (local.group (2))
                if not path:
                    return set (owners)
                return {(s, p + path + '.') for s, p in owners if (s, p + path) in element_members}
        a = argument_re.match (argument)
        if a is None:
            return set ()
        path = chain_path (a.group (2))
        return {(s, path + '.') for s in member_structs[a.group (1)] if (s, path) in element_members}

    parameter_owners = collections.defaultdict (set)

    def declarations (index):
        blank, start, end, scope, name, names = functions[index]
        entries = {n: list (e) for n, e in statics[index].items ()}
        for n in names:
            if n and parameter_owners.get ((index, n)):
                entries.setdefault (n, []).append ((start - 1, frozenset (owners_at (entries, n, start) | parameter_owners[(index, n)])))
        for pos, type_name, n, initializer in derived[index]:
            owners = resolve (entries, initializer.strip (), pos)
            if owners:
                entries.setdefault (n, []).append ((pos + 1, frozenset (owners | set ((typed or {}).get (type_name, ())))))
        return entries

    changed = True
    while changed:
        changed = False
        for index in range (len (functions)):
            if not calls[index]:
                continue
            entries = declarations (index)
            for callee, pos, arguments in calls[index]:
                for position, argument in enumerate (arguments):
                    owners = resolve (entries, argument, pos)
                    if not owners:
                        continue
                    for target in definitions[callee]:
                        names = functions[target][5]
                        if position < len (names) and names[position] and not owners <= parameter_owners[(target, names[position])]:
                            parameter_owners[(target, names[position])] |= owners
                            changed = True
    found = []
    for (index, name), owners in parameter_owners.items ():
        blank, start, end = functions[index][:3]
        found.append ((blank, start, end, name, sorted (owners)))
    return found


POINTER_MEMBER_RE = re.compile (r'::\s*\*\s*(' + IDENT + r')\s*$')
POINTER_ENTRY_RE = re.compile (r'^&\s*(API_[A-Za-z0-9_]+)\s*::\s*(' + IDENT + r'(?:\s*\.\s*' + IDENT + r')*)\s*$')
TABLE_STRUCT_RE = re.compile (r'\bstruct\s+(' + IDENT + r'\s*)?\{')
POINTER_USE_RE = re.compile (r'\.\*\s*(' + IDENT + r')\s*\.\s*(' + IDENT + r')')
MASK_BYTE_BEFORE_RE = re.compile (r'reinterpret_cast\s*<\s*char\s*\*\s*>\s*\(\s*&\s*\(\s*[^;()]*$')
MASK_BYTE_AFTER_RE = re.compile (r'\s*\)\s*\)\s*=(?!=)')


MEMBER_MACRO_RE = re.compile (r'^[ \t]*#define[ \t]+(' + IDENT + r')[ \t]+(' + IDENT + r')[ \t]*$', re.MULTILINE)


def expand_member_macros (blank):
    """The text with a macro that stands for a member name (#define STAIR_MONOLITH_CUT_FILL_BACKGROUND_PEN
    cutFillBackgroundPen, the AC27+ name; cutFillBackPen before) replaced by that name after a ., -> or a comma (the field of a mask macro), so
    target.STAIR_MONOLITH_CUT_FILL_BACKGROUND_PEN names the field. A macro defined twice (one name per
    Archicad version, #ifdef first) takes its first definition, the newer versions' name."""
    macros = {}
    for m in MEMBER_MACRO_RE.finditer (blank):
        macros.setdefault (m.group (1), m.group (2))
    if not macros:
        return blank
    return re.sub (r'((?:\.|->|,)\s*)(' + '|'.join (map (re.escape, macros)) + r')\b', lambda m: m.group (1) + macros[m.group (2)], blank)


def member_pointer_tables (blanks):
    """Tables of member pointers ({"name", &API_StairRulesData::riserHeightMinValue, ...}), which code
    goes through to write each field by name (rules.*field.value = ...): {'types': {struct name: {position:
    member}}, 'arrays': {blank index: [(position in the blank, array name, type key)]}, 'entries': {(type key,
    member): [(API type, field path)]}}. A named struct is its own type key; an unnamed one (const struct
    {...} lengths[] = {...}) is keyed by its array."""
    types, arrays, entries = {}, collections.defaultdict (list), collections.defaultdict (list)

    def members_of (body):
        return {i: m.group (1) for i, declaration in enumerate (d.strip () for d in body.split (';') if d.strip ())
                for m in [POINTER_MEMBER_RE.search (declaration)] if m}

    def read_entries (blank, open_pos, key, positions):
        for item in split_top_level (blank[open_pos + 1:matching_brace (blank, open_pos)]):
            item = item.strip ()
            if not (item.startswith ('{') and item.endswith ('}')):
                continue
            parts = split_top_level (item[1:-1])
            for position, member in positions.items ():
                m = POINTER_ENTRY_RE.match (parts[position]) if position < len (parts) else None
                if m:
                    entries[(key, member)].append ((m.group (1), re.sub (r'\s+', '', m.group (2))))

    unnamed = []
    for index, blank in enumerate (blanks):
        for m in TABLE_STRUCT_RE.finditer (blank):
            close = matching_brace (blank, m.end () - 1)
            body = blank[m.end ():close]
            positions = members_of (body) if '{' not in body else {}
            if not positions:
                continue
            if m.group (1):
                types[m.group (1).strip ()] = positions
            else:
                a = re.match (r'\s*(' + IDENT + r')\s*\[[^\]]*\]\s*=\s*\{', blank[close + 1:])
                if a:
                    key = ('unnamed', index, close)
                    arrays[index].append ((close, a.group (1), key))
                    unnamed.append ((index, close + 1 + a.end () - 1, key, positions))
    for index, open_pos, key, positions in unnamed:
        read_entries (blanks[index], open_pos, key, positions)
    if types:
        array_re = re.compile (r'\b(' + '|'.join (map (re.escape, types)) + r')\s*(?:<[^;{}<>]*>)?\s+(' + IDENT + r')\s*\[[^\]]*\]\s*=\s*\{')
        for index, blank in enumerate (blanks):
            for m in array_re.finditer (blank):
                arrays[index].append ((m.start (), m.group (2), m.group (1)))
                read_entries (blank, m.end () - 1, m.group (1), types[m.group (1)])
    return {'types': types, 'arrays': arrays, 'entries': entries}


def member_pointer_accesses (blank, tables, index):
    """[(API type, field path, 'read' or 'write')] of the accesses through a table's member pointers in one
    file: data.*field.attribute = ..., or its mask byte set (*reinterpret_cast<char*> (&(mask.*field.pen)) = -1),
    is a write of every field the table's entries give that member; the loop variable (const StairRuleField&
    field : StairRuleFields, const auto& length : lengths) says which table."""
    if not tables['entries']:
        return []
    found = []
    for m in POINTER_USE_RE.finditer (blank):
        variable, member = m.group (1), m.group (2)
        declaration_re = re.compile (r'(?:\b(' + IDENT + r')\s*(?:<[^<>;{}()]*>)?|\bauto)\s*(?:const\s*)?[&*]*\s*\b'
                                     + re.escape (variable) + r'\s*:\s*(' + IDENT + r')')
        declarations = [d for d in declaration_re.finditer (blank, max (0, m.start () - 6000), m.start ())]
        if not declarations:
            continue
        d = declarations[-1]
        key = d.group (1) if d.group (1) in tables['types'] else None
        if key is None:
            candidates = [a for a in tables['arrays'].get (index, []) if a[1] == d.group (2) and a[0] < d.start ()]
            if not candidates:
                continue
            key = max (candidates, key=lambda a: a[0])[2]
        kind = 'read'
        if WRITE_AFTER_RE.match (blank, m.end ()) or (MASK_BYTE_AFTER_RE.match (blank, m.end ()) and
                                                       MASK_BYTE_BEFORE_RE.search (blank, max (0, m.start () - 200), m.start ())):
            kind = 'write'
        for owner_type, path in tables['entries'].get ((key, member), []):
            found.append ((owner_type, path, kind))
    return found


def scan_sources (sources, members, nested):
    """{struct: {path: {'read', 'write'}}}: the paths the sources name, outside the generic field commands."""
    found = collections.defaultdict (lambda: collections.defaultdict (set))
    member_structs = collections.defaultdict (set)
    for struct, names in members.items ():
        for name in names:
            member_structs[name].add (struct)
    union_names = '|'.join (sorted (member_structs, key=len, reverse=True))
    union_re = re.compile (r'(?:\.|->)\s*(' + union_names + r')\b' + CHAIN)
    # A variable or parameter of an element struct, or of the type of a struct-typed member.
    typed = {struct: [(struct, '')] for struct in members}
    for type_name, owners in nested.items ():
        owners = [(struct, member) for struct, member in owners if struct in members]
        # A value type that many elements hold (API_Coord, API_Box) says nothing about which element a
        # helper handles: only a struct type held in a few places identifies the element.
        if not owners or not is_followed (type_name, nested) or type_name in typed:
            continue
        typed[type_name] = [(struct, member + '.') for struct, member in owners]
    decl_re = re.compile (r'\b(' + '|'.join (sorted (typed, key=len, reverse=True)) + r')\b\s*(?:const\s*)?[&*]*\s*(' + IDENT + r')\s*(?=[=;,)({\[])')
    auto_re = re.compile (r'\bauto\s*(?:const\s*)?[&*]*\s*(' + IDENT + r')\s*=\s*[^;{}]*?(?:\.|->)\s*(' + union_names + r')\b' + CHAIN + r'\s*;')

    def record (owners, path, kind):
        if path:
            for struct, prefix in owners:
                found[struct][prefix + path].add (kind)

    def kind_at (text, pos):
        return 'write' if WRITE_AFTER_RE.match (text, pos) else 'read'

    blanks = [blank_comments_and_strings (read_text (path)) for path in sorted (sources.rglob ('*.[ch]pp'))
              if path.name not in GENERIC_SOURCES]
    blanks = [expand_member_macros (blank) for blank in blanks]
    pointer_tables =member_pointer_tables (blanks)
    element_members ={(struct, member): type_name for type_name, owners in nested.items () if type_name in members
                       for struct, member in owners if struct in members}
    for blank, start, end, name, owners in helper_parameters (blanks, union_names, member_structs, element_members, decl_re, typed):
        for m in re.finditer (r'(?<![\w.>])' + re.escape (name) + CHAIN, blank[start:end]):
            record (owners, chain_path (m.group (1)), kind_at (blank, start + m.end ()))
    for blank_index, blank in enumerate (blanks):
        for m in union_re.finditer (blank):
            record ([(s, '') for s in member_structs[m.group (1)]], chain_path (m.group (2)), kind_at (blank, m.end ()))
        for m in MASK_RE.finditer (blank):
            # The mask of an element struct, or of a struct type an element holds (the stair's
            # API_StairLayoutData in fpdLayout and rcpdLayout), names the field the code writes.
            if m.group (2) in typed:
                record (typed[m.group (2)], chain_path ('.' + m.group (3)), 'write' if m.group (1) == 'SET' else 'read')
        for owner_type, path, kind in member_pointer_accesses (blank, pointer_tables, blank_index):
            record ([(owner_type, '')] if owner_type in members else typed.get (owner_type, []), path, kind)
        # A macro that sets a mask bit by a field path it is given (TEXT_MASK_SET (pen) in the text style
        # helper, for a Text and a Text label's u.text): each use in the file names the field it is given.
        for d in MASK_MACRO_RE.finditer (blank):
            name, param, body = d.group (1), d.group (2), d.group (3)
            for m in MASK_RE.finditer (body):
                prefix, _, last = m.group (3).rpartition ('.')
                if m.group (2) not in members or last != param:
                    continue
                for use in re.finditer (r'\b' + name + r'\s*\(\s*([A-Za-z0-9_.\[\]]+)\s*\)', blank[d.end ():]):
                    path = (prefix + '.' if prefix else '') + use.group (1)
                    record ([(m.group (2), '')], chain_path ('.' + path), 'write' if m.group (1) == 'SET' else 'read')
        for start, end in function_bodies (blank):
            head = blank.rfind ('\n\n', 0, start)
            scope = blank[max (0, head):end]
            # A name can be declared again with another type in the same function (two loops that each
            # have a `data`), so an access takes the last declaration of its name before it.
            declarations = collections.defaultdict (list)
            for m in decl_re.finditer (scope):
                declarations[m.group (2)].append ((m.start (), typed[m.group (1)]))
            for m in auto_re.finditer (scope):
                prefix = chain_path (m.group (3))
                declarations[m.group (1)].append ((m.start (), [(s, prefix + '.' if prefix else '') for s in member_structs[m.group (2)]]))
            if not declarations:
                continue
            for name in declarations:
                declarations[name].sort (key=lambda d: d[0])
            alias_re = re.compile (r'(?<![\w.>])(' + '|'.join (map (re.escape, declarations)) + r')' + CHAIN)
            for m in alias_re.finditer (scope):
                before = [owners for pos, owners in declarations[m.group (1)] if pos < m.start ()]
                if before and before[-1]:
                    record (before[-1], chain_path (m.group (2)), kind_at (scope, m.end ()))
    return found


def is_followed (type_name, nested):
    """Whether the code's accesses to a struct of this type are found through its typed variables (see scan_sources)."""
    owners = nested.get (type_name, [])
    return bool (owners) and len (owners) <= MAX_TYPED_OWNERS and type_name not in COMMON_TYPES


def named_kinds (path, named, member_type):
    """What the code does with a field: with the field itself, with one of its members (topMat.hasValue), or
    with a struct the field is in (element.beam.begC = ..., a story visibility handed to a helper).

    A struct the field is in counts only when its type is not followed through typed variables: code
    that hands a stair's structure to a helper names none of its fields, and the helper's own accesses
    are found through its parameter instead. member_type (path -> type) gives the types."""
    # The table writes the elements of an array (structure[0][2].data); the code indexes it with a variable.
    path = re.sub (r'\[[^\]]*\]', '', path)
    kinds = set ()
    for other, k in named.items ():
        if other == path or other.startswith (path + '.'):
            kinds |= k
        elif path.startswith (other + '.') and not member_type (other):
            kinds |= k
    return kinds


REPO = pathlib.Path (__file__).resolve ().parent.parent
LIMITS = pathlib.Path ('docs') / 'limits' / 'index.html'
CHECKS = pathlib.Path ('archicad-addon') / 'Test' / 'checks'


def check_row_names (node):
    """The names of every assertion row of a check (expect rows and expectAny cases)."""
    if isinstance (node, dict):
        names = {node['name']} if isinstance (node.get ('name'), str) and ('path' in node or 'expr' in node or 'cases' in node) else set ()
        return names.union (*(check_row_names (v) for v in node.values ()))
    if isinstance (node, list):
        return set ().union (*(check_row_names (v) for v in node))
    return set ()


def refusal_evidence_error (rule, repo):
    """Why a refused rule's evidence does not hold, or None: its limits row must be in docs/limits/index.html (an
    anchor '#id' or a text of the page), and its check file must exist, not be skipped and have the row it names."""
    limits, check = rule.get ('limits'), rule.get ('check') or {}
    if not isinstance (limits, str) or not limits or not check.get ('file') or not check.get ('row'):
        return 'a refused rule needs struct, paths, reason, limits and check {file, row}'
    page_path = repo / LIMITS
    if not page_path.is_file ():
        return f'{LIMITS} is missing'
    page = read_text (page_path)
    if limits.startswith ('#'):
        if not re.search (r'\bid\s*=\s*"' + re.escape (limits[1:]) + '"', page):
            return f'{LIMITS} has no anchor {limits}'
    elif ' '.join (limits.split ()) not in ' '.join (html.unescape (re.sub (r'<[^>]+>', '', page)).split ()):
        return f'{LIMITS} has no row with the text "{limits}"'
    check_path = repo / CHECKS / check['file']
    if not check_path.is_file ():
        return f'the check {CHECKS / check["file"]} is missing'
    data = json.loads (read_text (check_path))
    if data.get ('skip'):
        return f'the check {check["file"]} is skipped, so it proves nothing'
    if check['row'] not in check_row_names (data.get ('steps', [])):
        return f'the check {check["file"]} has no row named "{check["row"]}"'
    return None


def read_rules (path, repo=REPO):
    """The rules, from a rules file or from every *.json file of a rules folder (tools/field_coverage_rules/), sorted
    by file name: [{'kind', 'struct', 'paths', 'reason', 'matched': 0, ...}], the notNeeded rules first in each file,
    then the refused ones. A path is a field's path as the table writes it, or a prefix ending in '.*' for every field
    under it; array indices are ignored, so 'part.pen' matches part[0].pen and part[1].pen. Two rules for the same
    struct and path are an error, and so is a refused rule whose evidence (refusal_evidence_error) does not hold."""
    if path is None or not path.exists ():
        return []
    files = sorted (path.glob ('*.json')) if path.is_dir () else [path]
    rules, seen = [], {}
    for file in files:
        data = json.loads (read_text (file))
        for kind in ('notNeeded', 'refused'):
            for rule in data.get (kind, []):
                if not rule.get ('struct') or not rule.get ('paths') or not rule.get ('reason'):
                    raise SystemExit (f'{file}: a {kind} rule needs struct, paths and reason: {rule}')
                if kind == 'refused':
                    error = refusal_evidence_error (rule, repo)
                    if error:
                        raise SystemExit (f'{file}: {rule["struct"]} {rule["paths"]}: {error}')
                for p in rule['paths']:
                    key = (rule['struct'], re.sub (r'\[[^\]]*\]', '', p))
                    if key in seen:
                        raise SystemExit (f'{file}: {key[0]} {p} has a rule in {seen[key]} already')
                    seen[key] = file.name
                rule.update (kind=kind, matched=0)
                rules.append (rule)
    return rules


def rule_matches (pattern, path):
    plain = re.sub (r'\[[^\]]*\]', '', path)
    pattern = re.sub (r'\[[^\]]*\]', '', pattern)
    if pattern.endswith ('.*'):
        return plain.startswith (pattern[:-1])
    return plain == pattern


def matching_rule (rules, struct, path, kinds=None):
    """The rule of a field no code writes (or, with kinds, the rule of one of those kinds), counted as matched, or None."""
    for rule in rules:
        if kinds is not None and rule.get ('kind', 'notNeeded') not in kinds:
            continue
        if rule['struct'] == struct and any (rule_matches (p, path) for p in rule['paths']):
            rule['matched'] += 1
            return rule
    return None


MEASURED = pathlib.Path (__file__).resolve ().parent.parent / 'archicad-addon' / 'Test' / 'FieldAudit' / 'results' / 'field-round-trip.json'
TOOK_EFFECT = ('applied', 'conditional')
NOT_APPLIED = ('no effect', 'clamped')


def read_measured (path):
    """{(struct, path): {'typed': {...}, 'generic': result}} of a field-round-trip.json written by
    archicad-addon/Test/FieldAudit/field_round_trip_audit.py (#3227), and the Archicad it was measured on;
    ({}, None) without the file. Skipped probes measured nothing and are left out."""
    if path is None or not path.is_file ():
        return {}, None
    data = json.loads (read_text (path))
    found = collections.defaultdict (dict)
    for probe in data.get ('probes', []):
        if probe.get ('result') in (None, 'skipped'):
            continue
        if probe.get ('pass') == 'typed':
            typed = {k: probe[k] for k in ('result', 'command', 'key', 'condition') if probe.get (k) is not None}
            if probe.get ('silent'):
                typed['silent'] = True
            for field in probe.get ('fields') or [probe['path']]:
                found[(probe['struct'], field)]['typed'] = typed
        elif probe.get ('pass') == 'generic':
            found[(probe['struct'], probe['path'])]['generic'] = probe['result']
    return dict (found), data.get ('archicad') or None


def measured_counts (types):
    """How many fields were written through their own key and through SetElementFields, and how many took effect."""
    counts = collections.Counter ()
    for t in types:
        for f in t['fields']:
            m = f.get ('measured') or {}
            if 'typed' in m:
                counts['typed'] += 1
                counts['typedApplied'] += m['typed']['result'] in TOOK_EFFECT
                counts['typedSilent'] += bool (m['typed'].get ('silent'))
            if 'generic' in m:
                counts['generic'] += 1
                counts['genericApplied'] += m['generic'] in TOOK_EFFECT
    return dict (counts)


def build (support, sources, version, rules=(), measured=None):
    fields, members = read_field_table (sources / FIELD_TABLE, version)
    nested = nested_member_types (support, set (members) | {t for t in fields})
    found = scan_sources (sources, members, nested)
    # API_DoorType is API_WindowType: code that handles one handles the other.
    same = collections.defaultdict (set)
    for alias, target in type_aliases (support).items ():
        if alias in fields or target in fields:
            same[alias].add (target)
            same[target].add (alias)
    types = []
    for struct in sorted (fields):
        named = collections.defaultdict (set)
        for name in {struct} | same[struct]:
            for path, kinds in found.get (name, {}).items ():
                named[path] |= kinds
        followed = {path for type_name, owners in nested.items () if is_followed (type_name, nested)
                    for owner, path in owners if owner in {struct} | same[struct]}
        rows = []
        for field in fields[struct]:
            kinds = named_kinds (field['path'], named, lambda p: p in followed)
            if 'write' in kinds:
                status = 'key, written'
            elif kinds:
                status = 'key, read'
            elif field['readOnly']:
                status = 'read only'
            else:
                status = 'generic only'
            row = dict (field, status=status)
            # A rule also rules out a field code only reads: GetDetailsOfElements returning it is no write key.
            # A field a command writes only to fail the item, as Archicad does not keep it, is refused.
            if status in ('generic only', 'key, read', 'key, written'):
                rule = matching_rule (rules, struct, field['path'], ('refused',) if status == 'key, written' else None)
                if rule and rule.get ('kind', 'notNeeded') == 'refused':
                    row.update (status=REFUSED, reason=rule['reason'],
                                evidence={'limits': rule['limits'], 'check': rule['check']['file'], 'row': rule['check']['row']})
                elif rule:
                    row.update (status='not needed', reason=rule['reason'])
            if (struct, field['path']) in (measured or {}):
                row['measured'] = measured[(struct, field['path'])]
            rows.append (row)
        types.append ({'struct': struct, 'members': members.get (struct, []), 'fields': rows})
    return types


def percent (part, whole):
    return round (100 * part / whole) if whole else 0


def measured_text (m):
    """A field's measured results in a few words, e.g. "no effect through ModifyWalls (silent)"."""
    parts = []
    if 'typed' in m:
        typed = m['typed']
        text = f'{typed["result"]} through {typed.get ("command", "its command")}'
        if typed.get ('condition'):
            text += f' with {typed["condition"]}'
        if typed.get ('silent'):
            text += ' (silent: success without a warning)'
        parts.append (text)
    if 'generic' in m:
        parts.append (f'{m["generic"]} through SetElementFields')
    return '; '.join (parts)



def write_svg (path, types, total, version, now, theme, measured=None, measured_on=None, rows=6):
    """The summary as an image for the README, which cannot run scripts or read data, drawn like the API and
    Grasshopper coverage images: the share of fields a command can set, then the largest element types."""
    width, pad = 760, 24

    def applicable (c):
        return sum (c.values ()) - sum (c[s] for s in NOT_APPLICABLE)

    def bar (x, y, bar_width, height, c):
        whole = max (applicable (c), 1)
        shapes = [f'<clipPath id="bar{y}"><rect x="{x}" y="{y}" width="{bar_width}" height="{height}" rx="{height / 2}"/></clipPath>',
                  f'<rect x="{x}" y="{y}" width="{bar_width}" height="{height}" rx="{height / 2}" fill="{theme["track"]}"/>']
        position = x
        for status, fill in (('key, written', theme['done']), ('key, read', theme['merged'])):
            part = bar_width * c[status] / whole
            if part > 0:
                shapes.append (f'<rect x="{position:.1f}" y="{y}" width="{part:.1f}" height="{height}" fill="{fill}" clip-path="url(#bar{y})"/>')
            position += part
        return shapes

    written, whole = total['key, written'], applicable (total)
    text = f'font-family="-apple-system, BlinkMacSystemFont, \'Segoe UI\', Helvetica, Arial, sans-serif" fill="{theme["fg"]}"'
    muted = f'style="fill:{theme["muted"]}"'
    out = [
        f'<text x="{pad}" y="34" font-size="15" font-weight="600" {text}>Archicad element fields in Tapir</text>',
        f'<text x="{pad}" y="84" font-size="44" font-weight="600" {text}>{percent (written, whole)} %</text>',
        f'<text x="168" y="64" font-size="15" {text}><tspan font-weight="600">{written} of {whole}</tspan> element fields can be set by a command</text>',
        f'<text x="168" y="85" font-size="13" {text} {muted}>{total["key, read"]} more can be read but not set yet'
        + (f'; {total["generic only"]} only through SetElementFields' if total['generic only'] else '') + '</text>',
    ]
    out += bar (pad, 104, width - 2 * pad, 14, total)
    legend = [('key, written', 'can be set', theme['done']), ('key, read', 'can be read', theme['merged'])]
    if total['generic only']:
        legend.append (('generic only', 'only through SetElementFields', theme['track']))
    x = pad
    for status, label, fill in legend:
        out.append (f'<rect x="{x}" y="134" width="10" height="10" rx="2" fill="{fill}" stroke="{theme["line"]}"/>')
        out.append (f'<text x="{x + 15}" y="143" font-size="12" {text} {muted}>{html.escape (label)} '
                    f'<tspan style="fill:{theme["fg"]}">{total[status]}</tspan></text>')
        x += 15 + 7 * len (f'{label} {total[status]}') + 28
    y = 176
    largest = sorted (types, key=lambda t: (-applicable (t['counts']), t['struct']))[:rows]
    for t in largest:
        c = t['counts']
        out.append (f'<text x="{pad}" y="{y + 11}" font-size="13" {text}>{html.escape (t["struct"])}</text>')
        out += bar (240, y, 340, 12, c)
        out.append (f'<text x="{width - pad}" y="{y + 11}" font-size="13" text-anchor="end" {text}>'
                    f'<tspan font-weight="600">{percent (c["key, written"], applicable (c))} %</tspan>'
                    f'<tspan {muted}> of {applicable (c)}</tspan></text>')
        y += 28
    if measured_on and measured and measured.get ('typed'):
        out.append (f'<text x="{pad}" y="{y + 12}" font-size="12" {text} {muted}>Measured on Archicad {html.escape (str (measured_on))}: '
                    f'{measured.get ("typedApplied", 0)} of {measured["typed"]} fields written through their own key took effect.</text>')
        y += 22
    out.append (f'<text x="{pad}" y="{y + 16}" font-size="12" {text} {muted}>'
                f'{len (types) - len (largest)} more element types on the website. Archicad {html.escape (str (version))} DevKit, '
                f'read from the code. Updated {html.escape (now)}.</text>')
    height = y + 32
    path.write_text (
        f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}" viewBox="0 0 {width} {height}" '
        f'role="img" aria-label="Archicad element fields in Tapir: {written} of {whole} can be set ({percent (written, whole)} %)">\n'
        f'<rect x="0.5" y="0.5" width="{width - 1}" height="{height - 1}" rx="8" fill="{theme["bg"]}" stroke="{theme["line"]}"/>\n'
        + '\n'.join (out) + '\n</svg>\n', encoding='utf-8')


def write_outputs (types, version, out_dir, generated_at=None, measured_on=None):
    out_dir.mkdir (parents=True, exist_ok=True)
    now = generated_at or datetime.datetime.now (datetime.timezone.utc).strftime ('%Y-%m-%d %H:%M UTC')
    total = collections.Counter ()
    for t in types:
        t['counts'] = collections.Counter (f['status'] for f in t['fields'])
        total.update (t['counts'])
    measured = measured_counts (types) if measured_on else {}
    output = {'generatedAt': now, 'devkit': version, 'counts': total, 'types': types}
    if measured_on:
        output.update (measuredOn=measured_on, measured=measured)
    (out_dir / 'field-coverage.json').write_text (json.dumps (output, indent=1, ensure_ascii=False), encoding='utf-8')

    def keyed (c):
        return c['key, written'] + c['key, read']

    def written (c):
        return c['key, written']

    def all_fields (c):
        return sum (c.values ())

    def applicable (c):
        return all_fields (c) - sum (c[s] for s in NOT_APPLICABLE)

    order = sorted (types, key=lambda t: (-all_fields (t['counts']), t['struct']))
    summary = [
        f'A command can set **{written (total)} of {applicable (total)}** fields of the Archicad element types by name '
        f'({percent (written (total), applicable (total))} %); {total["key, read"]} more can be read but not set yet, '
        f'so {percent (keyed (total), applicable (total))} % can be read or set ({all_fields (total)} fields in all): '
        + ', '.join (f'{STATUS_MARK[s]} {total[s]} {s}' for s in STATUS_ORDER if total[s]) + '. '
        f'On Archicad 29 and 30, GetElementFields and SetElementFields reach every field by its path.',
        '',
    ]
    if measured_on:
        # The share of the fields that were written, not of all fields: most fields with a key have no probe yet.
        summary += [
            f'**Measured** on Archicad {measured_on} by `archicad-addon/Test/FieldAudit/field_round_trip_audit.py`: '
            f'of the {measured.get ("typed", 0)} fields written through their own key, {measured.get ("typedApplied", 0)} '
            f'took effect ({percent (measured.get ("typedApplied", 0), measured.get ("typed", 0))} %) and '
            f'{measured.get ("typedSilent", 0)} silently did not (success without a warning); through SetElementFields, '
            f'{measured.get ("genericApplied", 0)} of {measured.get ("generic", 0)} took effect '
            f'({percent (measured.get ("genericApplied", 0), measured.get ("generic", 0))} %).',
            '',
        ]
    summary += [
        '| Element type | Can set | Read or set | Fields | ' + ' | '.join (STATUS_MARK[s] for s in STATUS_ORDER) + ' |',
        '|---|---|---|---|' + '---|' * len (STATUS_ORDER),
    ]
    for t in order:
        c = t['counts']
        summary.append (f'| [`{t["struct"]}`](#{t["struct"].lower ()}) | {percent (written (c), applicable (c))} % | {percent (keyed (c), applicable (c))} % | {all_fields (c)} | '
                        + ' | '.join (str (c[s] or '') for s in STATUS_ORDER) + ' |')
    summary += ['', f'Fields of the Archicad {version} DevKit; an estimate read from the code, updated {now}.']
    (out_dir / 'field-coverage-summary.md').write_text ('\n'.join (summary) + '\n', encoding='utf-8')

    # The home page's figure and a README badge: https://img.shields.io/endpoint?url=<raw URL of this file>. The share
    # a command can set (key, written), as the field coverage page's headline: a key that only reads is not counted.
    (out_dir / 'field-coverage-badge.json').write_text (json.dumps ({
        'schemaVersion': 1, 'label': 'Field coverage',
        'message': f'{percent (written (total), applicable (total))} % ({written (total)}/{applicable (total)})', 'color': '1c5cab',
    }), encoding='utf-8')
    # The summary as an image for the README, like the API and Grasshopper coverage images.
    for name, theme in (('field-coverage.svg', 'light'), ('field-coverage-dark.svg', 'dark')):
        write_svg (out_dir / name, types, total, version, now, SVG_THEMES[theme], measured, measured_on)

    lines = [
        '# Archicad element field coverage',
        '',
        'Every field of every Archicad element type, and whether a Tapir command has a key of its own for it. '
        'Generated by `tools/generate_field_coverage.py`; do not edit by hand (#2883).',
        '',
    ] + summary + [
        '',
        '| | Status |',
        '|---|---|',
        f'| {STATUS_MARK["key, written"]} | code writes it by name: a command most likely takes it |',
        f'| {STATUS_MARK["key, read"]} | code reads it by name, none writes it: a command most likely returns it |',
        f'| {STATUS_MARK["generic only"]} | no key of its own: only GetElementFields / SetElementFields (Archicad 29 and 30) |',
        f'| {STATUS_MARK[REFUSED]} | no key of its own, and Archicad provably keeps no value written there: a rule in `tools/field_coverage_rules/` names its row of the limits page and the check that asserts the refusal, which the generator finds |',
        f'| {STATUS_MARK["not needed"]} | no key of its own, and ruled out in `tools/field_coverage_rules/`, with the reason given |',
        f'| {STATUS_MARK["read only"]} | no key of its own, and read only: Archicad computes it, or it chooses the element\'s shape |',
        '',
        'How it is read: a field counts as named when the code reaches it, a struct it is in, or one of its members, '
        'through the union (`element.wall.thickness`), through a variable or parameter of the struct\'s type in the same '
        'function, or in a change mask. "Written" does not prove a command takes it as input, and "read" does not prove '
        '`GetDetailsOfElements` returns it. The 🔧 rows are the backlog of settings a script can only reach through the '
        'generic field commands, or not at all before Archicad 29.',
        '',
    ]
    for t in order:
        c = t['counts']
        names = ', '.join (f'`{m}`' for m in t['members'])
        lines += [f'## {t["struct"]}', '', f'{names}: {keyed (c)} of {applicable (c)} fields have a key ({all_fields (c)} in all).', '']
        for f in t['fields']:
            text = f'- {STATUS_MARK[f["status"]]} `{f["path"]}`'
            if f['variant']:
                text += f' <sub>only when the element uses `{f["variant"]}`</sub>'
            if f.get ('evidence'):
                text += (f' – refused: {f["reason"]} (limits: "{f["evidence"]["limits"]}"; check `{f["evidence"]["check"]}`, '
                         f'row "{f["evidence"]["row"]}")')
            elif f.get ('reason'):
                text += f' – not needed: {f["reason"]}'
            if f.get ('measured'):
                text += f' – measured: {measured_text (f["measured"])}'
            lines.append (text)
        lines.append ('')
    (out_dir / 'field-coverage.md').write_text ('\n'.join (lines), encoding='utf-8')
    return total


def table_versions (path):
    """The Archicad versions ElementFieldTable.cpp has a table for."""
    return sorted ({int (v) for v in re.findall (r'defined \(ServerMainVers_(\d+)00\) && !defined', read_text (path))})


def main ():
    parser = argparse.ArgumentParser ()
    parser.add_argument ('--devkit', action='append', required=True, metavar='VERSION=SUPPORT_DIR',
                         help='a DevKit; the newest one that ElementFieldTable.cpp has a table for is used')
    parser.add_argument ('--sources', required=True, type=pathlib.Path)
    parser.add_argument ('--out-dir', required=True, type=pathlib.Path)
    parser.add_argument ('--rules', type=pathlib.Path, default=RULES,
                         help='the rules folder or file (default: tools/field_coverage_rules/)')
    parser.add_argument ('--measured', type=pathlib.Path, default=MEASURED,
                         help='field-round-trip.json of archicad-addon/Test/FieldAudit/field_round_trip_audit.py, the '
                              'measured results (default: archicad-addon/Test/FieldAudit/results/field-round-trip.json; '
                              'none when it is missing)')
    args = parser.parse_args ()
    devkits = {int (v): pathlib.Path (p) for v, p in (d.split ('=', 1) for d in args.devkit)}
    usable = sorted (set (devkits) & set (table_versions (args.sources / FIELD_TABLE)))
    if not usable:
        parser.error (f'{FIELD_TABLE} has a table for none of the given DevKits')
    version = usable[-1]
    rules = read_rules (args.rules)
    measured, measured_on = read_measured (args.measured)
    types = build (devkits[version], args.sources, version, rules, measured)
    total = write_outputs (types, version, args.out_dir, measured_on=measured_on)
    print (f'Archicad {version}: {len (types)} element types, {sum (total.values ())} fields: '
           + ', '.join (f'{total[s]} {s}' for s in STATUS_ORDER if total[s]))
    if measured_on:
        joined = sum (1 for t in types for f in t['fields'] if f.get ('measured'))
        print (f'Measured on Archicad {measured_on}: {joined} fields have a measured result ({args.measured}).')
    # A rule that matches nothing names a field that has a key now, or that the table no longer has.
    for rule in rules:
        if not rule['matched']:
            print (f'warning: the {rule["kind"]} rule for {rule["struct"]} {rule["paths"]} matches no field without a write')


if __name__ == '__main__':
    main ()
