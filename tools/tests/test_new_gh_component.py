"""Tests of tools/new_gh_component.py, which writes a Grasshopper component from its command's schemas:
how it maps a schema to inputs and outputs and names them, the C# strings it writes, and the icon's
resource entries. None of them needs Archicad, a C# compiler or resvg_py.

    python -m unittest discover tools/tests
"""

import pathlib
import sys
import tempfile
import unittest

ROOT = pathlib.Path (__file__).resolve ().parent.parent.parent
sys.path.insert (0, str (ROOT / 'tools'))

import new_gh_component as tool  # noqa: E402


class SchemasTest (unittest.TestCase):

    def setUp (self):
        self.schemas = tool.Schemas (ROOT)

    def test_kinds (self):
        kind = self.schemas.kind
        self.assertEqual (kind ({'type': 'string'}), 'Text')
        self.assertEqual (kind ({'type': 'integer'}), 'Integer')
        self.assertEqual (kind ({'$ref': '#/ElementId'}), 'Guid')
        self.assertEqual (kind ({'$ref': '#/AttributeId'}), 'Guid')
        self.assertEqual (kind ({'$ref': '#/Coordinate2D'}), 'Point2D')
        self.assertEqual (kind ({'$ref': '#/Coordinate3D'}), 'Point3D')
        self.assertEqual (kind ({'$ref': '#/AttributeType'}), 'Text')
        self.assertEqual (kind ({'type': 'object', 'properties': {'a': {'type': 'number'}}}), 'Json')
        # An item that is a value or an error is of the value's kind.
        self.assertEqual (kind ({'oneOf': [{'$ref': '#/ElementId'}, {'$ref': '#/ErrorItem'}]}), 'Guid')

    def test_batch_inputs (self):
        schema = {
            'type': 'object',
            'properties': {
                'doors': {'type': 'array', 'items': {
                    'type': 'object',
                    'properties': {
                        'elementId': {'$ref': '#/ElementId', 'description': 'The door.'},
                        'centerOffset': {'type': 'number'},
                    },
                    'required': ['elementId'],
                }},
                'dryRun': {'$ref': '#/DryRun'},
                'fields': {'type': 'array', 'items': {'type': 'string'}},
            },
            'required': ['doors'],
        }
        batch, inputs = tool.plan_inputs (self.schemas, schema)
        self.assertEqual (batch, 'doors')
        rows = [(f, k, n, kind, optional, many) for f, k, n, kind, _, optional, many in inputs]
        self.assertEqual (rows, [
            ('Field', 'elementId', 'ElementGuids', 'Guid', False, False),
            ('Field', 'centerOffset', 'CenterOffsets', 'Number', True, False),
            ('Value', 'dryRun', 'DryRun', 'Boolean', True, False),
            ('Value', 'fields', 'Fields', 'Text', True, True),
        ])
        self.assertEqual (inputs[0][4], 'The door.')
        self.assertNotIn ('As JSON', inputs[3][4])

    def test_outputs (self):
        schema = {
            'type': 'object',
            'properties': {
                'executionResults': {'$ref': '#/ExecutionResults'},
                'results': {'type': 'array', 'items': {'oneOf': [
                    {'type': 'object', 'properties': {'elementId': {'$ref': '#/ElementId'},
                                                      'notes': {'type': 'object'}}},
                    {'$ref': '#/ErrorItem'},
                ]}},
                'error': {'$ref': '#/Error'},
                'count': {'type': 'integer'},
            },
        }
        rows = [(f, a, k, n, kind) for f, a, k, n, kind, _, _ in tool.plan_outputs (self.schemas, schema)]
        self.assertEqual (rows, [
            ('Value', None, 'executionResults', 'ErrorMessages', 'ErrorMessages'),
            ('ItemField', 'results', 'elementId', 'ElementGuids', 'Guid'),
            ('ItemField', 'results', 'notes', 'Notes_JSON', 'Json'),
            ('ItemField', 'results', 'error', 'ErrorMessages2', 'Error'),
            ('Value', None, 'error', 'Error', 'Error'),
            ('Value', None, 'count', 'Count', 'Integer'),
        ])


class NamesTest (unittest.TestCase):

    def test_param_name (self):
        self.assertEqual (tool.param_name ('elementId', 'Guid', True), 'ElementGuids')
        self.assertEqual (tool.param_name ('ownerWallId', 'Guid', False), 'OwnerWallGuid')
        self.assertEqual (tool.param_name ('isHidden', 'Boolean', True), 'IsHidden')
        self.assertEqual (tool.param_name ('category', 'Text', True), 'Categories')
        self.assertEqual (tool.param_name ('details', 'Json', True), 'Details_JSON')
        self.assertEqual (tool.param_name ('box', 'Json', True), 'Box_JSON')

    def test_cs_string (self):
        text = 'Say "hi" to C:\\Temp. ' * 20
        expression = tool.cs_string (text, 8)
        chunks = [line.strip ().rstrip (' +') for line in expression.split ('\n')]
        self.assertTrue (all (c.startswith ('"') and c.endswith ('"') for c in chunks))
        joined = ''.join (c[1:-1] for c in chunks)
        self.assertEqual (joined.replace ('\\"', '"').replace ('\\\\', '\\'), text)
        # No chunk ends in the middle of an escape.
        for c in chunks:
            body = c[1:-1]
            self.assertEqual ((len (body) - len (body.rstrip ('\\'))) % 2, 0)


class IconTest (unittest.TestCase):

    def test_register_icon_is_idempotent (self):
        with tempfile.TemporaryDirectory () as folder:
            plugin = pathlib.Path (folder)
            (plugin / 'Properties').mkdir ()
            (plugin / 'Properties' / 'Resources.resx').write_text ('<root>\n  <data name="A">\n  </data>\n</root>\n')
            designer = ('namespace N {\n    internal class Resources {\n'
                        '        internal static System.Drawing.Bitmap A\n        {\n        }\n    }\n}\n')
            (plugin / 'Properties' / 'Resources.Designer.cs').write_text (designer)
            tool.register_icon (plugin, 'NewIcon')
            tool.register_icon (plugin, 'NewIcon')
            resx = (plugin / 'Properties' / 'Resources.resx').read_text ()
            cs = (plugin / 'Properties' / 'Resources.Designer.cs').read_text ()
            self.assertEqual (resx.count ('<data name="NewIcon"'), 1)
            self.assertTrue (resx.rstrip ().endswith ('</root>'))
            self.assertEqual (cs.count ('System.Drawing.Bitmap NewIcon'), 1)
            self.assertTrue (cs.rstrip ().endswith ('    }\n}'))
            self.assertLess (cs.index ('Bitmap A'), cs.index ('Bitmap NewIcon'))

    def test_placeholder_is_marked (self):
        self.assertIn (tool.PLACEHOLDER_MARK, tool.PLACEHOLDER_SVG)


if __name__ == '__main__':
    unittest.main ()
