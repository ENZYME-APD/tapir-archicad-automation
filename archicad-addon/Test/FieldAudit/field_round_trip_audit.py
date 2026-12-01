"""Round-trip audit of the element fields: does a written value take effect? (#3227)

The field coverage page (https://archicad-api.com/field-coverage/) is a static estimate: "key, written"
means some code of the add-on writes the field by name, not that the command applies the value. In
#3054, ModifyColumns' isFlipped and ModifyBeams' verticalCurveHeight answered success and left the value
as it was. This script measures it on a live Archicad instead.

For each element type it can create (RECIPES), it creates one element far from the origin and probes
its fields:

- generic: every writable field is written with SetElementFields, one at a time, with a value
  different from the one the element has, read back with GetElementFields and set back;
- typed: every field the coverage page marks with a key is written through the type's own command
  (Modify<Type>s, or SetDetailsOfElements for the types that have none), with the key of the same name
  in GetDetailsOfElements (or one TYPED_PROBES names), read back with GetDetailsOfElements and
  GetElementFields, and set back.

Each write is classified as

- applied: the value read back is the value sent;
- clamped: the value changed, but not to the value sent;
- no effect: the command answered success and the value did not change;
- refused: the command answered with an error item and the value did not change;
- conditional: no effect or clamped on its own, applied together with the setting CONDITIONS names
  (e.g. a beam's verticalCurveHeight with beamShape VerticallyCurved);
- skipped: the script has no different value to send (a Guid), or the field is not in the
  element's active union member.

A typed write that was not applied and that the command did not report (no error, no warning) breaks
rule 3 of "Command design" in CLAUDE.md, and is marked silent in the output.

Output (in --out-dir, default field-audit-out): field-round-trip.json with every probe, and
field-round-trip.md with, per type, the fields the page marks "key, written" whose typed write had no
effect or was clamped, and a measured coverage with the page's denominator (its read-only and
not-needed fields left out), next to the page's static number for the same types.

Run it on an empty, untitled project of Archicad 29 or later with the Tapir Add-On (2.0.1 or later,
for the field commands), from any folder:

    python archicad-addon/Test/FieldAudit/field_round_trip_audit.py
    python archicad-addon/Test/FieldAudit/field_round_trip_audit.py --types Column,Beam --skip-generic
    python archicad-addon/Test/FieldAudit/field_round_trip_audit.py --resume      # after a crash

--coverage gives the page's data (a path or a URL; by default the published field-coverage.json).
--port picks the Archicad (aclib's option). Every element it creates is deleted at the end of its type.

Standard library and aclib only. The pure functions (values, classification, summary) are tested
without Archicad by tools/tests/test_field_round_trip_audit.py.
"""

import argparse
import collections
import datetime
import json
import math
import os
import sys
import urllib.request

HERE = os.path.dirname (os.path.abspath (__file__))
COVERAGE_URL = 'https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/api-coverage/field-coverage.json'
MIN_TAPIR = '2.0.1'
TOLERANCE = 1e-6

KEYED = ('key, written', 'key, read')
NOT_APPLICABLE = ('read only', 'not needed')
NOT_APPLIED = ('no effect', 'clamped')

# Far from the origin, one slot of SLOT meters per element type, so nothing overlaps.
ORIGIN_X = 5000.0
ORIGIN_Y = 5000.0
SLOT = 40.0


# ---------------------------------------------------------------------------------------------
# What the script creates and with which command it writes the typed keys.

def _square (x, y, size):
    return [{'x': x, 'y': y}, {'x': x + size, 'y': y}, {'x': x + size, 'y': y + size}, {'x': x, 'y': y + size}]


# How many of the loaded library parts of a type are tried before the type is skipped.
PLACE_ATTEMPTS = 20

# The first object parts listed are accessories and macros that cannot be placed, so for objects the audit makes
# a small part of its own from the first one, as the checks do (objects_and_lamps_create_modify.json). A lamp
# made that way is listed as an Object and CreateLamps does not find it, so lamps use a loaded part instead.
OWN_PARTS = {
    'Object': {'name': 'Tapir Field Audit Object', 'a': 1.0, 'b': 0.5,
               'script2D': 'RECT2 0, 0, A, B', 'script3D': 'BLOCK A, B, 0.5'},
}


def _own_part (run, typeId, parts):
    """The name of the audit's own part of the type, made (or remade) from the type's first part; None for a type
    without one."""
    spec = OWN_PARTS.get (typeId)
    if not spec or not parts:
        return None
    run ('CreateLibraryParts', {'overwriteExisting': True, 'libraryParts': [dict (
        spec, parentId=parts[0]['guid'], type=typeId, path='TapirFieldAudit/{}.gsm'.format (spec['name']))]})
    return spec['name']


def _wall (run, x, y):
    return _created (run ('CreateWalls', {'wallsData': [{
        'begCoordinate': {'x': x, 'y': y}, 'endCoordinate': {'x': x + 8.0, 'y': y},
        'floorIndex': 0, 'height': 3.0, 'thickness': 0.3}]}))


def _opening (command, itemsKey):
    def create (run, x, y):
        wall = _wall (run, x, y)
        opening = _created (run (command, {itemsKey: [{'ownerWallId': wall, 'centerOffset': 4.0, 'width': 1.0, 'height': 1.5}]}))
        return opening, [opening, wall]
    return create


def _simple (command, itemsKey, item):
    def create (run, x, y):
        element = _created (run (command, {itemsKey: [item (x, y)]}))
        return element, [element]
    return create


def _libraryPlaced (command, itemsKey, typeId, z):
    """Places the audit's own part of the type, or else the first loaded library part of the type that Archicad
    places. The first parts listed can be base parts, macros or parts of other add-ons (Rhino's lights) that
    answer "Failed to create new Lamp"."""
    def create (run, x, y):
        parts = (run ('GetAvailableLibraryParts', {'filterByTypeId': typeId}) or {}).get ('libraryParts') or []
        own = _own_part (run, typeId, parts)
        names = ([own] if own else []) + [p['documentName'] for p in parts if not p['documentName'].endswith ('_m')][:PLACE_ATTEMPTS]
        for name in names:
            response = run (command, {itemsKey: [{'libraryPartName': name, 'coordinates': {'x': x, 'y': y, 'z': z}}]})
            elements = (response or {}).get ('elements') or []
            if elements and 'elementId' in elements[0]:
                return elements[0]['elementId'], [elements[0]['elementId']]
        raise AuditError ('none of the first {} {} library parts could be placed'.format (len (names), typeId))
    return create


# elementType (as GetElementFieldDefinitions takes it): create (run, x, y) -> (elementId, [elementIds to delete]),
# and the command that writes its typed keys: (command, items key), or (command, items key, settings key) when
# the command takes the keys nested in an object of the item, or None for SetDetailsOfElements.
RECIPES = collections.OrderedDict ([
    ('Wall', (_simple ('CreateWalls', 'wallsData', lambda x, y: {
        'begCoordinate': {'x': x, 'y': y}, 'endCoordinate': {'x': x + 6.0, 'y': y}, 'floorIndex': 0, 'height': 3.0, 'thickness': 0.2}),
        ('ModifyWalls', 'wallsWithDetails'))),
    ('Column', (_simple ('CreateColumns', 'columnsData', lambda x, y: {
        'coordinates': {'x': x, 'y': y, 'z': 0.0}, 'floorIndex': 0, 'height': 3.0, 'circleBased': False,
        'isWidthAndHeightLinked': False, 'width': 0.3, 'depth': 0.3}),
        ('ModifyColumns', 'columnsWithDetails'))),
    ('Beam', (_simple ('CreateBeams', 'beamsData', lambda x, y: {
        'begCoordinate': {'x': x, 'y': y}, 'endCoordinate': {'x': x + 6.0, 'y': y}, 'zCoordinate': 3.0,
        'width': 0.3, 'height': 0.5, 'isWidthAndHeightLinked': False}),
        ('ModifyBeams', 'beamsWithDetails'))),
    ('Slab', (_simple ('CreateSlabs', 'slabsData', lambda x, y: {
        'level': 0.0, 'thickness': 0.25, 'polygonCoordinates': _square (x, y, 6.0)}),
        ('ModifySlabs', 'slabsWithDetails'))),
    ('Roof', (_simple ('CreateRoofs', 'roofsData', lambda x, y: {
        'level': 3.0, 'polygonCoordinates': _square (x, y, 6.0),
        'pivotLine': {'begCoordinate': {'x': x, 'y': y}, 'endCoordinate': {'x': x + 6.0, 'y': y}}, 'angle': math.radians (15)}),
        ('ModifyRoofs', 'roofsWithDetails'))),
    ('Mesh', (_simple ('CreateMeshes', 'meshesData', lambda x, y: {
        'level': 0.0, 'polygonCoordinates': [dict (p, z=0.0) for p in _square (x, y, 6.0)]}),
        ('ModifyMeshes', 'meshesData', 'meshData'))),
    ('Morph', (_simple ('CreateMorphs', 'morphsData', lambda x, y: {
        'basePoint': {'x': x, 'y': y, 'z': 0.0}, 'size': {'x': 2.0, 'y': 2.0, 'z': 2.0}}),
        ('ModifyMorphs', 'morphsWithDetails'))),
    ('Shell', (_simple ('CreateShells', 'shellsData', lambda x, y: {
        'shellClass': 'Extruded', 'floorIndex': 0, 'thickness': 0.2,
        'basePlane': {'origin': {'x': x, 'y': y, 'z': 0.0}},
        'profile': {'coordinates': [{'x': -3.0, 'y': 0.0}, {'x': 3.0, 'y': 0.0}],
                    'arcs': [{'begIndex': 0, 'endIndex': 1, 'arcAngle': -math.pi / 2}]},
        'extrusionVector': {'x': 0.0, 'y': 8.0, 'z': 0.0}}),
        ('ModifyShells', 'shellsWithDetails'))),
    ('Zone', (_simple ('CreateZones', 'zonesData', lambda x, y: {
        'name': 'Field audit', 'numberStr': 'FA', 'geometry': {'polygonCoordinates': _square (x, y, 5.0)}}),
        ('ModifyZones', 'zonesWithDetails'))),
    ('Window', (_opening ('CreateWindows', 'windowsData'), ('ModifyWindows', 'windowsWithDetails'))),
    ('Door', (_opening ('CreateDoors', 'doorsData'), ('ModifyDoors', 'doorsWithDetails'))),
    ('Object', (_libraryPlaced ('CreateObjects', 'objectsData', 'Object', 0.0), ('ModifyObjects', 'objectsWithDetails'))),
    ('Lamp', (_libraryPlaced ('CreateLamps', 'lampsData', 'Lamp', 2.5), ('ModifyLamps', 'lampsWithDetails'))),
    ('Text', (_simple ('CreateTexts', 'textsData', lambda x, y: {
        'coordinate': {'x': x, 'y': y, 'z': 0.0}, 'text': 'Field audit', 'height': 3.0}),
        ('ModifyTexts', 'textsWithDetails'))),
    ('Hatch', (_simple ('CreateHatches', 'hatchesData', lambda x, y: {'coordinates': _square (x, y, 4.0)}),
        ('ModifyHatches', 'hatchesWithDetails'))),
    ('PolyLine', (_simple ('CreatePolylines', 'polylinesData', lambda x, y: {
        'coordinates': [{'x': x, 'y': y}, {'x': x + 3.0, 'y': y + 3.0}, {'x': x + 6.0, 'y': y}]}),
        ('ModifyPolylines', 'polylinesWithDetails'))),
    ('Line', (_simple ('CreateLineElements', 'linesData', lambda x, y: {
        'begCoordinate': {'x': x, 'y': y}, 'endCoordinate': {'x': x + 6.0, 'y': y}}), None)),
    ('Arc', (_simple ('CreateArcs', 'arcsData', lambda x, y: {
        'origin': {'x': x, 'y': y}, 'radius': 2.0, 'begAngle': 0.0, 'endAngle': math.pi}), None)),
    ('Circle', (_simple ('CreateCircles', 'circlesData', lambda x, y: {'origin': {'x': x, 'y': y}, 'radius': 2.0}), None)),
    ('Spline', (_simple ('CreateSplines', 'splinesData', lambda x, y: {
        'coordinates': [{'x': x, 'y': y}, {'x': x + 2.0, 'y': y + 3.0}, {'x': x + 4.0, 'y': y}]}), None)),
    ('Hotspot', (_simple ('CreateHotspots', 'hotspotsData', lambda x, y: {'position': {'x': x, 'y': y}}), None)),
])

# Typed probes the name match does not find: a key whose name differs from the field's path, or an
# enumeration, which GetDetailsOfElements writes as a name and the field holds as a number. Each probe
# sends {key: value, **with} and is counted for the given fields.
TYPED_PROBES = {
    'Beam': [
        {'key': 'beamShape', 'value': 'VerticallyCurved', 'with': {'verticalCurveHeight': 0.3}, 'fields': ['beamShape']},
    ],
}

# Settings a typed key takes effect only with: when a probe is no effect or clamped on its own, it is
# sent again with these keys, and applied then is "conditional" (the condition is named).
CONDITIONS = {
    ('Beam', 'verticalCurveHeight'): ('beamShape VerticallyCurved', {'beamShape': 'VerticallyCurved'}),
    ('Column', 'slantAngle'): ('isSlanted true', {'isSlanted': True}),
    ('Column', 'slantDirectionAngle'): ('isSlanted true', {'isSlanted': True}),
    ('Beam', 'slantAngle'): ('isSlanted true', {'isSlanted': True}),
}


class AuditError (Exception):
    pass


def _created (response):
    elements = (response or {}).get ('elements') or []
    if not elements or 'elementId' not in elements[0]:
        raise AuditError ('creation failed: {}'.format (json.dumps (response)[:300]))
    return elements[0]['elementId']


# ---------------------------------------------------------------------------------------------
# Values and classification (no Archicad needed).

def same_value (a, b):
    """Whether two field or key values are equal: numbers within TOLERANCE, optional pens and attributes by
    hasValue and, when it is true, value."""
    if isinstance (a, bool) or isinstance (b, bool):
        return a is b
    if isinstance (a, (int, float)) and isinstance (b, (int, float)):
        return abs (a - b) <= TOLERANCE * max (1.0, abs (a), abs (b))
    if isinstance (a, dict) and isinstance (b, dict) and 'hasValue' in a and 'hasValue' in b:
        if a['hasValue'] != b['hasValue']:
            return False
        return not a['hasValue'] or same_value (a.get ('value'), b.get ('value'))
    return a == b


def different_real (value):
    """A nearby different number. Large values shrink rather than grow, so that one at its maximum stays in range:
    a column's slantAngle is pi/2 (upright), and pi/2 + 0.1 is clamped back."""
    return value + 0.1 if abs (value) < 1.0 else value * 0.95


def different_value (kind, value, size=None):
    """A value of the field's kind (see GetElementFieldDefinitions) that differs from value, or None when the
    script has none to send. Small steps, so that the value stays in range where it can."""
    if value is None:
        return None
    if kind == 'Bool':
        return not value
    if kind == 'Real':
        return different_real (value)
    if kind in ('SignedInt', 'UnsignedInt', 'AttributeIndex'):
        return value - 1 if kind == 'UnsignedInt' and value >= 255 else value + 1
    if kind in ('CString', 'UString', 'UniStringPointer'):
        text = value + 'A'
        # A fixed C string holds size bytes, the closing zero included.
        if kind == 'CString' and size and len (text.encode ('utf-8')) >= size:
            text = value[:-1] + ('B' if value[-1:] != 'B' else 'C') if value else 'A'
        return text
    if kind == 'OverriddenPen':
        if value.get ('hasValue'):
            return {'hasValue': True, 'value': (value.get ('value', 1) % 254) + 1}
        return {'hasValue': True, 'value': 5}
    if kind == 'OverriddenAttribute':
        if value.get ('hasValue'):
            return {'hasValue': False}
        return {'hasValue': True, 'value': value.get ('value') or 1}
    return None


def different_key_value (value):
    """A different value of a typed key that GetDetailsOfElements gave: a flipped boolean or a changed number;
    None for anything else (an enumeration name, an object)."""
    if isinstance (value, bool):
        return not value
    if isinstance (value, int):
        return value + 1
    if isinstance (value, float):
        return different_real (value)
    return None


def classify (before, sent, after, failed):
    """applied, clamped, no effect or refused, from the value before, the value sent, the value read back and
    whether the command answered with an error item."""
    if same_value (after, sent):
        return 'applied'
    if same_value (after, before):
        return 'refused' if failed else 'no effect'
    return 'clamped'


def result_item (response, itemsKey='executionResults'):
    """The first execution result of a response, or a failed one built from a command-level error."""
    if not isinstance (response, dict):
        return {'success': False, 'error': {'message': 'no answer'}}
    if 'error' in response and itemsKey not in response:
        return {'success': False, 'error': response['error']}
    items = response.get (itemsKey) or []
    return items[0] if items else {'success': False, 'error': {'message': 'no result item'}}


def failed_of (item):
    return item.get ('success') is False or 'error' in item


def not_accepted (item):
    """Whether Archicad refused the request because its input schema has no such key (error 4002 on
    additionalProperties), before the command ran."""
    error = item.get ('error')
    return (isinstance (error, dict) and error.get ('code') == 4002
            and 'additionalProperties' in str (error.get ('message', '')))


def message_of (item):
    error = item.get ('error')
    if isinstance (error, dict):
        return error.get ('message')
    return error


# ---------------------------------------------------------------------------------------------
# Coverage data of the page.

def load_coverage (source):
    """{struct: {path: status}} of the page's field-coverage.json, from a path or a URL; {} when it cannot be read."""
    if not source:
        return {}
    try:
        if source.startswith (('http://', 'https://')):
            with urllib.request.urlopen (source, timeout=30) as response:
                data = json.loads (response.read ().decode ('utf-8'))
        else:
            with open (source, encoding='utf-8') as file:
                data = json.load (file)
    except (OSError, ValueError) as exception:
        print ('warning: the field coverage could not be read from {}: {}'.format (source, exception), file=sys.stderr)
        return {}
    return {t['struct']: {f['path']: f['status'] for f in t['fields']} for t in data.get ('types', [])}


# ---------------------------------------------------------------------------------------------
# The audit against Archicad.

class Auditor:
    def __init__ (self, run, coverage, outDir):
        self.run = run
        self.coverage = coverage
        self.partialPath = os.path.join (outDir, 'field-round-trip.partial.jsonl')
        self.currentPath = os.path.join (outDir, 'field-round-trip.current.json')

    # -- persistence, so that a crash of Archicad loses only the probe it crashed on

    def load_partial (self):
        records = []
        if os.path.isfile (self.partialPath):
            with open (self.partialPath, encoding='utf-8') as file:
                records = [json.loads (line) for line in file if line.strip ()]
        if os.path.isfile (self.currentPath):
            with open (self.currentPath, encoding='utf-8') as file:
                current = json.load (file)
            # The probe that was running when the last run stopped: most likely Archicad quit on it.
            crashed = dict (current, result='crashed', message='Archicad stopped answering during this probe (a previous run).')
            self.save (crashed)
            records.append (crashed)
            os.remove (self.currentPath)
        return records

    def save (self, record):
        with open (self.partialPath, 'a', encoding='utf-8') as file:
            file.write (json.dumps (record, ensure_ascii=False) + '\n')

    def mark_current (self, record):
        with open (self.currentPath, 'w', encoding='utf-8') as file:
            json.dump (record, file, ensure_ascii=False)

    def clear_current (self):
        if os.path.isfile (self.currentPath):
            os.remove (self.currentPath)

    # -- reading and writing an element

    def definitions (self, elementType):
        response = self.run ('GetElementFieldDefinitions', {'elementType': elementType})
        if not isinstance (response, dict) or 'fields' not in response:
            raise AuditError ('GetElementFieldDefinitions failed for {}: {}'.format (elementType, json.dumps (response)[:300]))
        return response['structName'], response['fields']

    def fields (self, elementId, paths=None):
        params = {'elements': [{'elementId': elementId}]}
        if paths:
            params['fields'] = list (paths)
        response = self.run ('GetElementFields', params) or {}
        items = response.get ('elementFields') or [{}]
        return items[0].get ('fields') or {}

    def details (self, elementId):
        response = self.run ('GetDetailsOfElements', {'elements': [{'elementId': elementId}]}) or {}
        items = response.get ('detailsOfElements') or [{}]
        return items[0].get ('details') or {}

    def set_fields (self, elementId, values):
        return result_item (self.run ('SetElementFields', {'elementsWithFields': [{'elementId': elementId, 'fields': values}]}))

    def set_typed (self, modify, elementId, values):
        if modify is None:
            return result_item (self.run ('SetDetailsOfElements', {
                'elementsWithDetails': [{'elementId': elementId, 'details': {'typeSpecificDetails': values}}]}))
        command, itemsKey = modify[0], modify[1]
        if len (modify) > 2:
            item = {'elementId': elementId, modify[2]: values}
        else:
            item = dict (values, elementId=elementId)
        return result_item (self.run (command, {itemsKey: [item]}))

    def restore (self, elementId, before, writable):
        """Writes back the writable fields that differ from before; False when Archicad did not take them all."""
        now = self.fields (elementId)
        changed = {p: v for p, v in before.items () if p in writable and p in now and not same_value (now[p], v)}
        if not changed:
            return True
        return not failed_of (self.set_fields (elementId, changed))

    # -- one element type

    def audit_type (self, elementType, slot, done, doGeneric=True, doTyped=True, maxFields=None):
        create, modify = RECIPES[elementType]
        struct, definitions = self.definitions (elementType)
        statuses = self.coverage.get (struct, {})
        byPath = {d['path']: d for d in definitions}
        writable = {d['path'] for d in definitions if not d.get ('readOnly') and d.get ('kind') != 'Guid'}
        x, y = ORIGIN_X + slot * SLOT, ORIGIN_Y
        state = {'element': None, 'toDelete': [], 'struct': struct}

        def fresh ():
            self.delete (state['toDelete'])
            state['element'], state['toDelete'] = create (self.run, x, y)
            state['baseline'] = self.fields (state['element'])

        def base (record):
            return dict (record, elementType=elementType, struct=struct, status=statuses.get (record['path']))

        # No try/finally: when Archicad stops answering, the probe it stopped on stays in the current file, and
        # --resume records it as crashed.
        records = []
        fresh ()
        paths = [d['path'] for d in definitions]
        if maxFields:
            paths = paths[:maxFields]
        if doGeneric:
            for path in paths:
                if ('generic', path) in done:
                    continue
                record = base ({'pass': 'generic', 'path': path, 'kind': byPath[path].get ('kind')})
                record.update (self.probe_generic (state, elementType, byPath[path], writable, fresh))
                self.save (record)
                records.append (record)
        if doTyped:
            details = self.details (state['element'])
            for probe in self.typed_probes (elementType, struct, definitions, details, statuses):
                # A hand-written probe of a field this Archicad version does not have.
                if probe['fields'][0] not in byPath:
                    continue
                if maxFields and not set (probe['fields']) & set (paths):
                    continue
                if ('typed', probe['fields'][0]) in done:
                    continue
                record = base ({'pass': 'typed', 'path': probe['fields'][0], 'fields': probe['fields'],
                                'kind': byPath[probe['fields'][0]].get ('kind'),
                                'command': modify[0] if modify else 'SetDetailsOfElements', 'key': probe['key']})
                record.update (self.probe_typed (state, elementType, modify, probe, writable, fresh))
                self.save (record)
                records.append (record)
        self.delete (state['toDelete'])
        return struct, records

    def probe_generic (self, state, elementType, definition, writable, fresh):
        path = definition['path']
        before = state['baseline'].get (path)
        if path not in state['baseline']:
            return {'result': 'skipped', 'message': 'not in the active union member of this element'}
        if path not in writable:
            return {'result': 'skipped', 'message': definition.get ('readOnlyReason') or 'read only'}
        sent = different_value (definition.get ('kind'), before, definition.get ('size'))
        if sent is None:
            return {'result': 'skipped', 'message': 'no different value of kind {}'.format (definition.get ('kind'))}
        self.mark_current ({'pass': 'generic', 'path': path, 'elementType': elementType, 'struct': state['struct'], 'sent': sent})
        item = self.set_fields (state['element'], {path: sent})
        after = self.fields (state['element'], [path]).get (path)
        self.clear_current ()
        result = {'result': classify (before, sent, after, failed_of (item)), 'before': before, 'sent': sent, 'readBack': after}
        if message_of (item):
            result['message'] = message_of (item)
        # A value that did not go back leaves the next probes a changed element: start again from a new one.
        if not same_value (after, before) and not self.restore (state['element'], state['baseline'], writable):
            fresh ()
        return result

    def typed_probes (self, elementType, struct, definitions, details, statuses):
        """The typed probes of a type: the hand-written ones, then one per keyed field whose path is a key of
        the same name in GetDetailsOfElements with a number or boolean value."""
        probes = list (TYPED_PROBES.get (elementType, []))
        covered = {f for p in probes for f in p['fields']}
        for d in definitions:
            path = d['path']
            if path in covered or d.get ('readOnly'):
                continue
            if statuses and statuses.get (path) not in KEYED:
                continue
            if path not in details:
                continue
            value = different_key_value (details[path])
            if value is None:
                continue
            probes.append ({'key': path, 'value': value, 'fields': [path]})
        return probes

    def probe_typed (self, state, elementType, modify, probe, writable, fresh):
        key = probe['key']
        elementId = state['element']
        beforeDetails = self.details (elementId)
        beforeFields = self.fields (elementId)
        self.mark_current ({'pass': 'typed', 'path': probe['fields'][0], 'fields': probe['fields'], 'elementType': elementType,
                            'struct': state['struct'], 'key': key, 'sent': probe['value']})
        result = self.write_typed (modify, elementId, key, probe['value'], probe.get ('with', {}), beforeDetails, beforeFields, probe['fields'])
        self.clear_current ()
        if result['result'] in NOT_APPLIED and (elementType, key) in CONDITIONS:
            name, extra = CONDITIONS[(elementType, key)]
            self.restore (elementId, beforeFields, writable)
            retry = self.write_typed (modify, elementId, key, probe['value'], dict (probe.get ('with', {}), **extra),
                                      beforeDetails, beforeFields, probe['fields'])
            result['withCondition'] = {'condition': name, 'result': retry['result']}
            if retry['result'] == 'applied':
                result['result'] = 'conditional'
                result['condition'] = name
        result['silent'] = result['result'] in NOT_APPLIED and not result.get ('reported')
        if not self.restore (elementId, beforeFields, writable):
            fresh ()
        return result

    def write_typed (self, modify, elementId, key, value, extra, beforeDetails, beforeFields, fieldPaths):
        item = self.set_typed (modify, elementId, dict (extra, **{key: value}))
        afterDetails = self.details (elementId)
        afterFields = self.fields (elementId)
        failed = failed_of (item)
        if key in afterDetails or key in beforeDetails:
            before = beforeDetails.get (key)
            readBack = afterDetails.get (key)
        else:
            path = fieldPaths[0]
            before = beforeFields.get (path)
            readBack = afterFields.get (path)
        outcome = classify (before, value, readBack, failed)
        if not extra and not_accepted (item):
            # GetDetailsOfElements returns keys that the type's command does not take (e.g. a wall's
            # offsetFromOutside): that measures nothing about the field, so it is not counted as refused.
            outcome = 'skipped'
        result = {'result': outcome, 'before': before, 'sent': value, 'readBack': readBack,
                  'reported': failed or bool (item.get ('warnings')),
                  'fieldsChanged': sorted (p for p in afterFields if p in beforeFields and not same_value (afterFields[p], beforeFields[p]))}
        if extra:
            result['with'] = extra
        if message_of (item):
            result['message'] = message_of (item)
        if item.get ('warnings'):
            result['warnings'] = item['warnings']
        return result

    def delete (self, elementIds):
        if elementIds:
            self.run ('DeleteElements', {'elements': [{'elementId': e} for e in elementIds]})


# ---------------------------------------------------------------------------------------------
# The summary (no Archicad needed).

def summarize (records, coverage):
    """{'types': [...], 'total': {...}} from the probe records: per type the counts of each pass, the fields
    the page claims (key, written) whose typed write had no effect or was clamped, the silent ones, and the
    measured coverage with the page's denominator."""
    byStruct = collections.OrderedDict ()
    for r in records:
        byStruct.setdefault (r['struct'], {'elementType': r['elementType'], 'generic': {}, 'typed': {}})
        entry = byStruct[r['struct']]
        if r['pass'] == 'typed':
            for path in r.get ('fields') or [r['path']]:
                entry['typed'][path] = r
        else:
            entry['generic'][r['path']] = r
    types = []
    total = collections.Counter ()
    for struct, entry in byStruct.items ():
        statuses = coverage.get (struct, {})
        paths = set (statuses) or set (entry['generic']) | set (entry['typed'])
        applicable = [p for p in paths if statuses.get (p) not in NOT_APPLICABLE]
        keyed = [p for p in applicable if statuses.get (p) in KEYED]
        typedApplied = [p for p in keyed if entry['typed'].get (p, {}).get ('result') in ('applied', 'conditional')]
        genericApplied = [p for p in applicable if entry['generic'].get (p, {}).get ('result') == 'applied']
        claimed = [p for p in sorted (paths) if statuses.get (p) == 'key, written']
        claimedNotApplied = [{'path': p, 'result': entry['typed'][p]['result'], 'silent': entry['typed'][p].get ('silent', False),
                              'key': entry['typed'][p].get ('key'), 'command': entry['typed'][p].get ('command'),
                              'sent': entry['typed'][p].get ('sent'), 'readBack': entry['typed'][p].get ('readBack'),
                              'message': '; '.join (entry['typed'][p].get ('warnings') or []) or entry['typed'][p].get ('message')}
                             for p in claimed if entry['typed'].get (p, {}).get ('result') in NOT_APPLIED]
        counts = {
            'fields': len (paths), 'applicable': len (applicable), 'keyed': len (keyed),
            'typedApplied': len (typedApplied), 'genericApplied': len (genericApplied),
            'claimed': len (claimed),
            'claimedNotProbed': len ([p for p in claimed if entry['typed'].get (p, {}).get ('result', 'skipped') == 'skipped']),
            'generic': collections.Counter (r['result'] for r in entry['generic'].values ()),
            'typed': collections.Counter (r['result'] for r in {id (r): r for r in entry['typed'].values ()}.values ()),
        }
        for k in ('fields', 'applicable', 'keyed', 'typedApplied', 'genericApplied', 'claimed', 'claimedNotProbed'):
            total[k] += counts[k]
        types.append ({'struct': struct, 'elementType': entry['elementType'], 'counts': counts,
                       'claimedNotApplied': claimedNotApplied,
                       'silent': [c for c in claimedNotApplied if c['silent']]})
    return {'types': types, 'total': dict (total), 'withCoverage': bool (coverage)}


def percent (part, whole):
    return round (100 * part / whole) if whole else 0


def markdown (summary, archicad, generatedAt):
    t = summary['total']
    lines = [
        '# Field round trip audit',
        '',
        'Measured on Archicad {} ({}) by `archicad-addon/Test/FieldAudit/field_round_trip_audit.py` (#3227).'.format (archicad, generatedAt),
        '',
    ]
    if not summary['withCoverage']:
        lines += ['The field coverage data could not be read, so no field counts as keyed and the measured coverage is not comparable.', '']
    lines += [
        '**Measured: {} of {}** fields of the audited types took a value written through their own key ({} %). '
        'The page counts {} of them as having a key ({} %, a static estimate). '
        'Through SetElementFields, {} of {} took the value ({} %).'.format (
            t.get ('typedApplied', 0), t.get ('applicable', 0), percent (t.get ('typedApplied', 0), t.get ('applicable', 0)),
            t.get ('keyed', 0), percent (t.get ('keyed', 0), t.get ('applicable', 0)),
            t.get ('genericApplied', 0), t.get ('applicable', 0), percent (t.get ('genericApplied', 0), t.get ('applicable', 0))),
        '',
        'The denominator is the page\'s: every field of the type but the read-only and not-needed ones. '
        '{} of the {} fields the page marks "key, written" had no typed key this script could match, or one their command does not take, so they are not measured.'.format (
            t.get ('claimedNotProbed', 0), t.get ('claimed', 0)),
        '',
        '| Element type | Measured (key) | Page (key) | SetElementFields | Claimed, not applied | Silent |',
        '|---|---|---|---|---|---|',
    ]
    for ty in summary['types']:
        c = ty['counts']
        lines.append ('| `{}` | {} % ({}) | {} % ({}) | {} % ({}) | {} | {} |'.format (
            ty['struct'], percent (c['typedApplied'], c['applicable']), c['typedApplied'],
            percent (c['keyed'], c['applicable']), c['keyed'],
            percent (c['genericApplied'], c['applicable']), c['genericApplied'],
            len (ty['claimedNotApplied']), len (ty['silent'])))
    lines.append ('')
    for ty in summary['types']:
        if not ty['claimedNotApplied']:
            continue
        lines += ['## {} – claimed but not applied'.format (ty['struct']), '']
        for c in ty['claimedNotApplied']:
            text = '- `{}`: {} through {} `{}` (sent {}, read back {})'.format (
                c['path'], c['result'], c['command'], c['key'], json.dumps (c['sent']), json.dumps (c['readBack']))
            if c['silent']:
                text += ' – **silent**: success without a warning (rule 3)'
            elif c['message']:
                text += ' – reported: ' + c['message']
            lines.append (text)
        lines.append ('')
    return '\n'.join (lines) + '\n'


# ---------------------------------------------------------------------------------------------

def write_results (path, generatedAt, archicad, summary, probes):
    """Writes the results as plain JSON with one line per probe, so a later run diffs probe by probe."""
    def compact (value):
        return json.dumps (value, ensure_ascii=False, separators=(',', ':'))
    with open (path, 'w', encoding='utf-8') as file:
        file.write ('{{"generatedAt":{},"archicad":{},\n"summary":{},\n"probes":[\n'.format (compact (generatedAt), compact (archicad), compact (summary)))
        file.write (',\n'.join (compact (probe) for probe in probes))
        file.write ('\n]}\n')


def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n')[0])
    parser.add_argument ('--types', help='comma separated element types (default: every type in RECIPES)')
    parser.add_argument ('--coverage', default=COVERAGE_URL, help='field-coverage.json of the page: a path or a URL')
    parser.add_argument ('--out-dir', default='field-audit-out')
    parser.add_argument ('--skip-generic', action='store_true', help='do not write through SetElementFields')
    parser.add_argument ('--skip-typed', action='store_true', help='do not write through the typed keys')
    parser.add_argument ('--max-fields', type=int, help='probe only the first N fields of each type (a quick try)')
    parser.add_argument ('--resume', action='store_true', help='keep the probes of the last run and go on after them')
    args, _ = parser.parse_known_args ()   # aclib takes --port and --host

    sys.path.insert (0, os.path.join (HERE, '..', 'Scripts'))
    import aclib
    aclib.printCommands = False
    aclib.RequireTapir (MIN_TAPIR)

    def run (command, params):
        try:
            return aclib.RunTapirCommand (command, params, debug=False, raiseOnError=True)
        except aclib.TapirCommandError as exception:
            return {'error': exception.error}

    types = [t.strip () for t in args.types.split (',')] if args.types else list (RECIPES)
    unknown = [t for t in types if t not in RECIPES]
    if unknown:
        parser.error ('no recipe for {}; known: {}'.format (', '.join (unknown), ', '.join (RECIPES)))

    os.makedirs (args.out_dir, exist_ok=True)
    coverage = load_coverage (args.coverage)
    auditor = Auditor (run, coverage, args.out_dir)
    if not args.resume:
        if os.path.isfile (auditor.partialPath):
            os.remove (auditor.partialPath)
        auditor.clear_current ()
    records = auditor.load_partial () if args.resume else []

    for slot, elementType in enumerate (types):
        done = {(r['pass'], r['path']) for r in records if r['elementType'] == elementType}
        print ('{}: auditing...'.format (elementType), flush=True)
        try:
            _, typeRecords = auditor.audit_type (elementType, slot, done, not args.skip_generic, not args.skip_typed, args.max_fields)
        except AuditError as exception:
            print ('{}: skipped, {}'.format (elementType, exception), flush=True)
            continue
        records += typeRecords
        counts = collections.Counter ('{} {}'.format (r['pass'], r['result']) for r in typeRecords)
        print ('{}: {}'.format (elementType, ', '.join ('{} {}'.format (v, k) for k, v in sorted (counts.items ()))), flush=True)

    archicad = aclib.RunCommand ('API.GetProductInfo', {}) or {}
    archicadName = '{} {}'.format (archicad.get ('version', '?'), archicad.get ('buildNumber', '')).strip ()
    generatedAt = datetime.datetime.now (datetime.timezone.utc).strftime ('%Y-%m-%d %H:%M UTC')
    summary = summarize (records, coverage)
    write_results (os.path.join (args.out_dir, 'field-round-trip.json'), generatedAt, archicadName, summary, records)
    with open (os.path.join (args.out_dir, 'field-round-trip.md'), 'w', encoding='utf-8') as file:
        file.write (markdown (summary, archicadName, generatedAt))
    print ('Written {} and {}.'.format (os.path.join (args.out_dir, 'field-round-trip.json'), os.path.join (args.out_dir, 'field-round-trip.md')))


if __name__ == '__main__':
    main ()
