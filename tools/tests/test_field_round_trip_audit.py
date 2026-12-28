"""Tests the field round trip audit (archicad-addon/Test/FieldAudit/field_round_trip_audit.py) without Archicad.

The values, the classification and the summary are tested directly; the audit of one element type runs
against a small fake of the commands it sends, with a column whose isFlipped Archicad never applies
(#3054), whose slantAngle applies only on a slanted column, and whose height applies.

    python -m unittest tools/tests/test_field_round_trip_audit.py
"""

import importlib.util
import json
import math
import os
import tempfile
import unittest

_path = os.path.join (os.path.dirname (os.path.abspath (__file__)), '..', '..', 'archicad-addon', 'Test', 'FieldAudit',
                      'field_round_trip_audit.py')
_spec = importlib.util.spec_from_file_location ('field_round_trip_audit', _path)
audit = importlib.util.module_from_spec (_spec)
_spec.loader.exec_module (audit)


class FakeArchicad:
    """GetElementFieldDefinitions, GetElementFields, SetElementFields, GetDetailsOfElements, CreateColumns,
    ModifyColumns and DeleteElements for columns, with the rules of the docstring above."""

    DEFINITIONS = [
        {'path': 'height', 'kind': 'Real', 'readOnly': False},
        {'path': 'isFlipped', 'kind': 'Bool', 'readOnly': False},
        {'path': 'isSlanted', 'kind': 'Bool', 'readOnly': False},
        {'path': 'slantAngle', 'kind': 'Real', 'readOnly': False},
        {'path': 'nSegments', 'kind': 'UnsignedInt', 'readOnly': True, 'readOnlyReason': 'a count'},
        {'path': 'head.guid', 'kind': 'Guid', 'readOnly': False},
    ]

    def __init__ (self):
        self.elements = {}
        self.next = 1

    def _apply (self, fields, values):
        """What Archicad keeps of the given values."""
        for path, value in values.items ():
            if path == 'isFlipped':
                continue
            if path == 'slantAngle' and not values.get ('isSlanted', fields['isSlanted']):
                continue
            if path == 'slantAngle':
                value = min (value, math.pi / 2)
            fields[path] = value

    def __call__ (self, command, params):
        if command == 'GetElementFieldDefinitions':
            return {'structName': 'API_ColumnType', 'fields': self.DEFINITIONS}
        if command == 'CreateColumns':
            guid = 'G{}'.format (self.next)
            self.next += 1
            self.elements[guid] = {'height': 3.0, 'isFlipped': False, 'isSlanted': False, 'slantAngle': 1.0,
                                   'nSegments': 1, 'head.guid': guid}
            return {'elements': [{'elementId': {'guid': guid}}]}
        if command == 'DeleteElements':
            for item in params['elements']:
                self.elements.pop (item['elementId']['guid'], None)
            return {'executionResults': [{'success': True}]}
        if command == 'GetElementFields':
            fields = self.elements[params['elements'][0]['elementId']['guid']]
            wanted = params.get ('fields') or list (fields)
            return {'elementFields': [{'fields': {p: fields[p] for p in wanted if p in fields}}]}
        if command == 'GetDetailsOfElements':
            fields = self.elements[params['elements'][0]['elementId']['guid']]
            return {'detailsOfElements': [{'details': {k: fields[k] for k in ('height', 'isFlipped', 'isSlanted', 'slantAngle')}}]}
        if command == 'SetElementFields':
            item = params['elementsWithFields'][0]
            fields = self.elements[item['elementId']['guid']]
            self._apply (fields, item['fields'])
            notKept = [p for p, v in item['fields'].items () if not audit.same_value (fields[p], v)]
            if notKept:
                return {'executionResults': [{'success': False, 'error': {'code': -1, 'message': 'not kept: ' + ', '.join (notKept)}}]}
            return {'executionResults': [{'success': True}]}
        if command == 'ModifyColumns':
            item = dict (params['columnsWithDetails'][0])
            fields = self.elements[item.pop ('elementId')['guid']]
            self._apply (fields, item)
            return {'executionResults': [{'success': True}]}
        raise AssertionError ('unexpected command ' + command)


class ValueTest (unittest.TestCase):
    def test_same_value (self):
        self.assertTrue (audit.same_value (1.0, 1.0 + 1e-9))
        self.assertFalse (audit.same_value (1.0, 1.1))
        self.assertFalse (audit.same_value (True, 1))
        self.assertTrue (audit.same_value ({'hasValue': False, 'value': 3}, {'hasValue': False, 'value': 7}))
        self.assertFalse (audit.same_value ({'hasValue': True, 'value': 3}, {'hasValue': True, 'value': 7}))

    def test_different_value (self):
        for kind, value in (('Bool', True), ('Real', 0.0), ('Real', 250.0), ('SignedInt', 0), ('UnsignedInt', 255),
                            ('CString', 'ABC'), ('UString', ''), ('OverriddenPen', {'hasValue': False, 'value': 1}),
                            ('OverriddenPen', {'hasValue': True, 'value': 254}), ('OverriddenAttribute', {'hasValue': True, 'value': 2})):
            new = audit.different_value (kind, value, 4)
            self.assertIsNotNone (new, kind)
            self.assertFalse (audit.same_value (new, value), (kind, value, new))
        # A value at its maximum moves down, so it stays in range: a column's upright slantAngle is pi/2.
        self.assertLess (audit.different_value ('Real', math.pi / 2), math.pi / 2)
        self.assertLess (audit.different_key_value (math.pi / 2), math.pi / 2)
        # A fixed C string keeps room for the closing zero.
        self.assertEqual (len (audit.different_value ('CString', 'ABC', 4)), 3)
        self.assertIsNone (audit.different_value ('Guid', '0000'))

    def test_classify (self):
        self.assertEqual (audit.classify (1.0, 2.0, 2.0, False), 'applied')
        self.assertEqual (audit.classify (1.0, 2.0, 1.0, False), 'no effect')
        self.assertEqual (audit.classify (1.0, 2.0, 1.0, True), 'refused')
        self.assertEqual (audit.classify (1.0, 2.0, 1.5, False), 'clamped')
        self.assertEqual (audit.classify (1.0, 2.0, 1.5, True), 'clamped')

    def test_not_accepted (self):
        refused = "Invalid command parameters (... Validation failed on schema rule 'additionalProperties' ...)"
        self.assertTrue (audit.not_accepted ({'success': False, 'error': {'code': 4002, 'message': refused}}))
        # Out of range is a real refusal of the value, not a key the command lacks.
        self.assertFalse (audit.not_accepted ({'success': False, 'error': {'code': 4002, 'message': "... rule 'maximum' ..."}}))
        self.assertFalse (audit.not_accepted ({'success': False, 'error': {'code': -2130313112, 'message': 'additionalProperties'}}))
        self.assertFalse (audit.not_accepted ({'success': True}))


class AuditTest (unittest.TestCase):
    def setUp (self):
        self.out = tempfile.mkdtemp ()
        self.fake = FakeArchicad ()
        coverage = {'API_ColumnType': {'height': 'key, written', 'isFlipped': 'key, written', 'isSlanted': 'key, written',
                                       'slantAngle': 'key, written', 'nSegments': 'read only', 'head.guid': 'not needed'}}
        self.auditor = audit.Auditor (self.fake, coverage, self.out)
        self.struct, self.records = self.auditor.audit_type ('Column', 0, set ())
        self.coverage = coverage

    def result (self, auditPass, path):
        return next (r for r in self.records if r['pass'] == auditPass and r['path'] == path)

    def test_generic (self):
        self.assertEqual (self.result ('generic', 'height')['result'], 'applied')
        self.assertEqual (self.result ('generic', 'isFlipped')['result'], 'refused')
        self.assertEqual (self.result ('generic', 'nSegments')['result'], 'skipped')
        self.assertEqual (self.result ('generic', 'head.guid')['result'], 'skipped')

    def test_typed (self):
        self.assertEqual (self.result ('typed', 'height')['result'], 'applied')
        flipped = self.result ('typed', 'isFlipped')
        self.assertEqual (flipped['result'], 'no effect')
        self.assertTrue (flipped['silent'])
        slant = self.result ('typed', 'slantAngle')
        self.assertEqual (slant['result'], 'conditional')
        self.assertEqual (slant['condition'], 'isSlanted true')
        self.assertFalse (slant['silent'])

    def test_elements_restored_and_deleted (self):
        self.assertEqual (self.fake.elements, {})

    def test_summary (self):
        summary = audit.summarize (self.records, self.coverage)
        column = summary['types'][0]
        # applicable: the four keyed fields; applied through a key: height, isSlanted and the conditional slantAngle.
        self.assertEqual (column['counts']['applicable'], 4)
        self.assertEqual (column['counts']['keyed'], 4)
        self.assertEqual (column['counts']['typedApplied'], 3)
        self.assertEqual ([c['path'] for c in column['claimedNotApplied']], ['isFlipped'])
        self.assertEqual ([c['path'] for c in column['silent']], ['isFlipped'])
        text = audit.markdown (summary, '30 3000', 'now')
        self.assertIn ('`isFlipped`: no effect through ModifyColumns `isFlipped`', text)
        self.assertIn ('**silent**', text)

    def test_resume_records_the_crashed_probe (self):
        self.auditor.mark_current ({'pass': 'generic', 'path': 'height', 'elementType': 'Column', 'struct': 'API_ColumnType'})
        records = self.auditor.load_partial ()
        self.assertEqual (records[-1]['result'], 'crashed')
        self.assertFalse (os.path.exists (self.auditor.currentPath))


class WriteResultsTest (unittest.TestCase):

    def test_round_trips_with_one_line_per_probe (self):
        probes = [{'type': 'Wall', 'path': 'height', 'result': 'applied', 'sent': 3.1}, {'type': 'Wall', 'path': 'name', 'sent': 'é'}]
        summary = {'types': [{'elementType': 'Wall', 'counts': {'fields': 2}}]}
        with tempfile.TemporaryDirectory () as folder:
            path = os.path.join (folder, 'field-round-trip.json')
            audit.write_results (path, '2026-12-01 18:00 UTC', '30 3001', summary, probes)
            with open (path, encoding='utf-8') as file:
                text = file.read ()
        self.assertEqual (json.loads (text), {'generatedAt': '2026-12-01 18:00 UTC', 'archicad': '30 3001', 'summary': summary, 'probes': probes})
        lines = text.splitlines ()
        self.assertEqual (lines[3:3 + len (probes)], [json.dumps (p, ensure_ascii=False, separators=(',', ':')) + (',' if i + 1 < len (probes) else '') for i, p in enumerate (probes)])
        self.assertEqual (len (lines), 4 + len (probes))


if __name__ == '__main__':
    unittest.main ()
