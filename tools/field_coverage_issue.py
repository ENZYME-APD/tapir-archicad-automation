"""The next issue of element fields that get a command key of their own (field_coverage_issues.yml).

The field coverage (tools/generate_field_coverage.py, https://archicad-api.com/field-coverage/)
counts the fields of every element type that no command has a key for: "generic only", reached
only through GetElementFields / SetElementFields. field_coverage_issues.yml hands them to the issue
bot one issue at a time, and this script decides which fields an issue takes and what it says.

    python3 tools/field_coverage_issue.py next COVERAGE CLOSED OPEN BATCH > body.md
        The body of the next issue, or nothing when no field is left to hand out. COVERAGE is
        field-coverage.json, CLOSED and OPEN JSON lists of the bodies of the workflow's closed
        and open issues: the fields a closed issue left without a key are skipped (a person
        looks at those), and so is every element type of a family an open issue works on
        (FAMILIES), so that two issues' pull requests never change the same commands at once.
        An item of OPEN may be {"body": ..., "waiting": true} instead of a body: an issue whose pull
        requests are all opened and only wait for a test or a person. It holds only the element
        types of its fields that are still generic only, not their families (see HeldBy).

    python3 tools/field_coverage_issue.py left COVERAGE BODY
        The fields an issue named (BODY is the file with its body) that are still generic only,
        space-separated; "?" when the body has no list (not this workflow's issue).

Which fields: the generic-only ones, except those the field round trip audit measured as refused
by SetElementFields (Archicad did not keep the value, so a key of their own would most likely
fail the same way), those an earlier issue left and the element types of the open issues. By
element type, the type with the most such fields first, a whole type at a time, at most six parts
(the issue bot's limit for a split issue).

Which parts: the issue names them, split by element type. Each element type is in one part only,
so two parts of an issue rarely change the same shared definition or apply function, and a part
merges without waiting for another; a type with more than BATCH fields (what one bot run can write)
gets several parts of about equal size, in the order of the table, and a type with more than six
parts gives its first fields, the rest getting the next issue. Small types share a part, up to BATCH
fields: 19 fields of six small types were six pull requests of three fields each (#3772), each a
whole round of the bots, a build and a test. An issue of one part is one pull request.

When to wait: an issue of fewer than BATCH // 3 fields is not opened while the open issues hold
other fields back (their families): those come free when they close, and a one-field issue (#3773)
costs as much as a full one. With nothing held back, the last few fields get their issue.

Standard library only.
"""

import json
import re
import sys

MARKER = re.compile (r'<!-- field-coverage: ([^>]*?) -->')
LEFT_MARKER = re.compile (r'<!-- field-coverage-left: ([^>]*?) -->')
MAX_PARTS = 6


def FieldId (struct, path):
    return f'{struct}:{path}'


def GenericOnly (coverage):
    """Every generic-only field: {id: (type, field)}."""
    fields = {}
    for elementType in coverage['types']:
        for field in elementType['fields']:
            if field['status'] == 'generic only':
                fields[FieldId (elementType['struct'], field['path'])] = (elementType, field)
    return fields


def LeftByEarlierIssues (closedBodies):
    left = set ()
    for body in closedBodies:
        for match in LEFT_MARKER.finditer (body or ''):
            left.update (match.group (1).split ())
    return left


def Refused (field):
    return (field.get ('measured') or {}).get ('generic') == 'refused'


# Element types whose settings are made of the same shapes, or written by the same code: the
# railing's default node and segment are a railing node and segment, a curtain wall holds the
# settings of its frames and panels, a stair those of its structures, treads and risers, a door is
# a window (API_DoorType is API_WindowType), and the section-like views share their marker and
# story settings. Two open issues never work on one family, so their pull requests never write the
# same shared schema definition or apply function at once.
FAMILIES = [
    ('API_Railing',),
    ('API_Stair',),
    ('API_CurtainWall', 'API_CW'),
    ('API_Beam',),
    ('API_Column',),
    ('API_DoorType', 'API_WindowType', 'API_SkylightType'),
    ('API_CutPlaneType', 'API_ElevationType', 'API_InteriorElevationType', 'API_SectElemType'),
    # The dimension types are no family: linear (ApplyDimensionSettings), angle, radial and level
    # dimensions each have their own commands and apply function and share only ApplyDimensionNote,
    # as the parts of one issue may. Held together, #3672's angle dimensions kept the others back
    # after their part had merged.
    ('API_ArcType', 'API_CircleType'),
]


def Family (struct):
    for prefixes in FAMILIES:
        if struct.startswith (prefixes):
            return prefixes[0]
    return struct


def TypesOfOpenIssues (openBodies, coverage=None):
    """What the open issues hold back: a set of families and element types (see HeldBy). An issue the
    bots still work on holds the families of all its element types, as its parts are still written.
    One that only waits ({"waiting": true}: every part opened, each built and waiting for a test or a
    person) holds only the element types of its fields that are still generic only: one stuck part of
    the railing issue #3669, with its other five merged, held all 337 railing fields back, and the five
    open issues together every field left, so no new issue opened for days."""
    held = set ()
    open_ = GenericOnly (coverage) if coverage is not None else None
    for item in openBodies:
        waiting = isinstance (item, dict) and bool (item.get ('waiting'))
        body = item.get ('body') if isinstance (item, dict) else item
        match = MARKER.search (body or '')
        if not match:
            continue
        for fieldId in match.group (1).split ():
            struct = fieldId.split (':', 1)[0]
            if not waiting or open_ is None:
                held.add (Family (struct))
            elif fieldId in open_:
                held.add (struct)
    return held


def HeldBy (struct, held):
    """Whether the open issues hold this element type back: its family, or the type itself."""
    return Family (struct) in held or struct in held


def PartsOf (count, batch):
    """How many parts a type of count fields needs: one per batch fields, at least one."""
    return max (1, -(-count // batch))


def Parts (chosen, batch):
    """The issue's parts, split by element type: [[(type, [fields]), ...]]. A type of more than batch
    fields has parts of its own, in about equal slices of the table's order; smaller types share a
    part (the first, in the order chosen, with room for the whole type), up to batch fields. Each
    type is in one part only."""
    parts = []
    shared = []  # the parts small types go to, with their field counts
    for elementType, fields in chosen:
        if len (fields) > batch:
            count = PartsOf (len (fields), batch)
            size, extra = divmod (len (fields), count)
            start = 0
            for k in range (count):
                end = start + size + (1 if k < extra else 0)
                parts.append ([(elementType, fields[start:end])])
                start = end
            continue
        room = next ((part for part in shared if sum (len (f) for _, f in part) + len (fields) <= batch), None)
        if room is None:
            room = []
            shared.append (room)
            parts.append (room)
        room.append ((elementType, fields))
    return parts


def MinimumFields (batch):
    """The fewest fields an issue opens with while the open issues hold others back (see the top)."""
    return max (1, batch // 3)


def Choose (coverage, skip, batch, busyTypes=frozenset ()):
    """The (type, [fields]) pairs of the next issue, in the order they are worked on: whole types,
    as many as fit in MAX_PARTS parts (see Parts)."""
    byType = []
    for elementType in coverage['types']:
        if HeldBy (elementType['struct'], busyTypes):
            continue
        fields = [field for field in elementType['fields']
                  if field['status'] == 'generic only' and not Refused (field)
                  and FieldId (elementType['struct'], field['path']) not in skip]
        if fields:
            byType.append ((elementType, fields))
    byType.sort (key=lambda item: (-len (item[1]), item[0]['struct']))
    chosen = []
    for elementType, fields in byType:
        if not chosen and PartsOf (len (fields), batch) > MAX_PARTS:
            return [(elementType, fields[:MAX_PARTS * batch])]
        if len (Parts (chosen + [(elementType, fields)], batch)) <= MAX_PARTS:
            chosen.append ((elementType, fields))
    return chosen


def Measured (field):
    result = (field.get ('measured') or {}).get ('generic')
    return 'kept by SetElementFields' if result == 'applied' else ''


def Body (coverage, chosen, batch, available):
    ids = [FieldId (elementType['struct'], field['path']) for elementType, fields in chosen for field in fields]
    count = len (ids)
    types = [elementType['struct'] for elementType, _ in chosen]
    lines = [f'<!-- field-coverage: {" ".join (ids)} -->']
    rest = '' if count == available else f'; this issue takes {count} of them, the rest get the next one'
    lines.append (f'The [field coverage](https://archicad-api.com/field-coverage/) lists {available} element fields '
                  f'that a script can reach only through `GetElementFields` / `SetElementFields`{rest}. Give each '
                  f'field below a key of its own in the commands of its element type ({", ".join (f"`{t}`" for t in types)}), '
                  'the way `CreateWalls` and `ModifyWalls` have `thickness`.')
    lines.append ('')
    parts = Parts (chosen, batch)
    lines.append ('| Part | Element type | Field | Kind | Measured |')
    lines.append ('| --- | --- | --- | --- | --- |')
    for k, part in enumerate (parts, 1):
        for elementType, fields in part:
            for field in fields:
                variant = f' ({field["variant"]})' if field.get ('variant') else ''
                lines.append (f'| {k} | `{elementType["struct"]}` | `{field["path"]}`{variant} | {field["kind"]} | {Measured (field)} |')
    lines.append ('')
    if len (parts) > 1:
        lines.append (f'Split this issue into exactly the {len (parts)} parts of the Part column, split by element type: '
                      'each element type is in one part only, a part may hold several small types, and a type with more than '
                      f'{batch} fields has several parts that continue each other in the order of the table. Your split '
                      'plan lists these parts as they are, one pull request per part. The parts need no earlier part: '
                      'start each from `main`. Every part follows the steps below for its own fields.')
    else:
        lines.append ('All in one pull request (no split):')
    lines.append ('')
    lines.append ('1. **Read and write it by name.** Find the commands of the element type: `GetDetailsOfElements` (its '
                  'details definition in `CommonSchemaDefinitions.json`) reads, the type\'s `Create...` and `Modify...` '
                  'commands write through the one apply function they share (as `ApplyWallDetails`), or '
                  '`SetDetailsOfElements`\' case for the type when it has no Modify command. Add each field as a key '
                  'there, named like the keys next to it (camelCase, what the setting is, not the C++ path), with a '
                  'description that says what it does in Archicad and its unit. Read and write it with its change mask, '
                  'like the fields next to it; never through the generic field table. A key goes into the shared '
                  'definition, so every command that uses it gets it (CLAUDE.md, *Schemas*).')
    lines.append ('2. **Every supported Archicad version.** The field table covers Archicad 29 and 30 only; the keys are '
                  'for every version in `archicad-addon/devkits.json`. Check each field in the DevKit headers of every '
                  'version under `archicad-addon/Build/DevKits/`, and guard one that an older version lacks with '
                  '`#if ServerMainVers_...` as elsewhere, saying in the description from which Archicad on it works.')
    lines.append ('3. **A check that proves it.** Add or extend `archicad-addon/Test/checks/<snake_case>.json`: create the '
                  'element in its own steps, set every new key to a value other than the default, read it back with '
                  '`GetDetailsOfElements` and expect the value written. Testers\' runners run it in Archicad before the '
                  'pull request is merged, so make each expectation prove that Archicad kept the value. A field marked '
                  '*kept by SetElementFields* in the table was measured to take effect in a live Archicad.')
    lines.append ('4. **No success when nothing happened** (CLAUDE.md, *Command design*). When Archicad does not keep a '
                  'value, the command returns an error item saying so. When the API has no way to set the field at all, '
                  'say so in the pull request and add a row to `docs/limits/index.html` instead of a key.')
    lines.append ('5. **A field that is not a setting.** One that describes a single placed sub-element, a count Archicad '
                  'computes or a link to another element needs no key: add it to `notNeeded` in '
                  'the family\'s file in `tools/field_coverage_rules/` with its reason and the DevKit comment it rests on. Never for a '
                  'setting a user makes in the dialog, and never only to raise the number.')
    lines.append ('6. The example of each command you change (`archicad-addon/Examples/`) shows one new key where it '
                  'helps; `python3 tools/check_examples.py` and `python3 tools/check_contracts.py` must pass. Each '
                  'pull request ends its commit with a `Release-note:` line naming the command and what a script can '
                  'set now.')
    lines.append ('')
    lines.append ('Opened by `.github/workflows/field_coverage_issues.yml` after the API coverage run. It closes this '
                  'issue once none of the fields above is generic only on `main`, or once its pull requests are '
                  'merged or closed: the fields still without a key are then listed for a person, and the next fields '
                  'get the next issue.')
    return '\n'.join (lines) + '\n'


def Next (coverage, closedBodies, batch, openBodies=()):
    skip = LeftByEarlierIssues (closedBodies)
    busyTypes = TypesOfOpenIssues (openBodies, coverage)
    available = len ([1 for elementType, field in GenericOnly (coverage).values ()
                      if not Refused (field) and FieldId (elementType['struct'], field['path']) not in skip
                      and not HeldBy (elementType['struct'], busyTypes)])
    chosen = Choose (coverage, skip, batch, busyTypes)
    if not chosen:
        return ''
    heldBack = any (HeldBy (elementType['struct'], busyTypes) and not Refused (field)
                    and FieldId (elementType['struct'], field['path']) not in skip
                    for elementType, field in GenericOnly (coverage).values ())
    if heldBack and sum (len (fields) for _, fields in chosen) < MinimumFields (batch):
        return ''
    return Body (coverage, chosen, batch, available)


def Left (coverage, body):
    match = MARKER.search (body or '')
    if not match:
        return ['?']
    open_ = GenericOnly (coverage)
    return [fieldId for fieldId in match.group (1).split () if fieldId in open_]


def Main (argv):
    if len (argv) == 6 and argv[1] == 'next':
        with open (argv[2], encoding='utf-8') as f:
            coverage = json.load (f)
        with open (argv[3], encoding='utf-8') as f:
            closed = json.load (f)
        with open (argv[4], encoding='utf-8') as f:
            openBodies = json.load (f)
        batch = int (argv[5]) if argv[5].isdigit () and int (argv[5]) > 0 else 15
        sys.stdout.write (Next (coverage, closed, batch, openBodies))
        return 0
    if len (argv) == 4 and argv[1] == 'left':
        with open (argv[2], encoding='utf-8') as f:
            coverage = json.load (f)
        with open (argv[3], encoding='utf-8') as f:
            body = f.read ()
        print (' '.join (Left (coverage, body)))
        return 0
    sys.stderr.write (__doc__)
    return 2


if __name__ == '__main__':
    sys.exit (Main (sys.argv))
