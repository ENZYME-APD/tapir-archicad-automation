"""The fixed input options the Grasshopper plugin's options lists offer."""

import os
import pathlib
import re
import sys
import unittest

HERE = os.path.dirname (os.path.abspath (__file__))
sys.path.insert (0, os.path.dirname (HERE))
import generate_gh_input_options as options  # noqa: E402

REPO = pathlib.Path (HERE).parent.parent
INPUT_OPTIONS_CS = REPO / 'grasshopper-plugin' / 'TapirGrasshopperPlugin' / 'Components' / 'InputOptions.cs'


class FakeSchemas:
    def __init__ (self, common):
        self.common = common

    def resolve (self, node, depth=0):
        if isinstance (node, dict) and '$ref' in node:
            return self.common[node['$ref'].lstrip ('#/')]
        return node if isinstance (node, dict) else {}


class TestNormalize (unittest.TestCase):
    def test_input_names_find_their_keys (self):
        for name, key in [
            ('ReferenceLineLocations', 'referenceLineLocation'),
            ('FloorIndices', 'floorIndex'),
            ('LineTypeIndexes', 'lineTypeIndex'),
            ('BuildingMaterialGuids', 'buildingMaterialId'),
            ('CategoryGuid', 'categoryId'),
            ('Categories', 'category'),
            ('ElementTypes', 'elementType'),
            ('Format', 'format'),
        ]:
            self.assertEqual (options.normalize (name), options.normalize (key), name)

    def test_a_double_s_stays (self):
        self.assertEqual (options.normalize ('Address'), 'address')

    def test_the_plugin_uses_the_same_rules (self):
        """InputOptions.Normalize checks the same endings in the same order."""
        python = re.findall (r"n\.endswith \('([a-z]+)'\)", pathlib.Path (options.__file__).read_text (encoding='utf-8'))
        source = INPUT_OPTIONS_CS.read_text (encoding='utf-8-sig')
        body = source[source.index ('public static string Normalize'):source.index ('public static IReadOnlyList<string> ElementTypes')]
        csharp = re.findall (r'n\.EndsWith\("([a-z]+)"\)', body)
        self.assertEqual (python, csharp)


class TestEnumOptions (unittest.TestCase):
    def test_fixed_words_at_any_depth (self):
        schemas = FakeSchemas ({'Location': {'type': 'string', 'enum': ['Outside', 'Center']}})
        schema = {'type': 'object', 'properties': {'walls': {'type': 'array', 'items': {
            'type': 'object', 'properties': {'referenceLineLocation': {'$ref': '#/Location'},
                                             'height': {'type': 'number'}}}}}}
        self.assertEqual (options.enum_options (schemas, schema),
                          {'referencelinelocation': ['Outside', 'Center']})

    def test_a_key_with_two_different_lists_is_left_out (self):
        schemas = FakeSchemas ({})
        schema = {'type': 'object', 'properties': {
            'a': {'type': 'object', 'properties': {'type': {'type': 'string', 'enum': ['X', 'Y']}}},
            'b': {'type': 'object', 'properties': {'type': {'type': 'string', 'enum': ['P']}}},
            'mode': {'type': 'string', 'enum': ['On', 'Off']}}}
        self.assertEqual (options.enum_options (schemas, schema), {'mode': ['On', 'Off']})

    def test_an_array_of_words_counts (self):
        schemas = FakeSchemas ({})
        schema = {'type': 'object', 'properties': {
            'propertyTypes': {'type': 'array', 'items': {'type': 'string', 'enum': ['Custom', 'Built']}}}}
        self.assertEqual (options.enum_options (schemas, schema), {'propertytype': ['Custom', 'Built']})


class TestTable (unittest.TestCase):
    def test_the_table_is_current_and_carries_the_element_types (self):
        data = options.build (REPO)
        self.assertIn ('Wall', data['lists']['ElementType'])
        for command, keys in data['commands'].items ():
            for key, values in keys.items ():
                if isinstance (values, str):
                    self.assertIn (values[1:], data['lists'], f'{command}.{key}')
        wall = data['settings']['Wall']
        self.assertEqual (wall['floorIndex'], 'Integer')
        self.assertEqual (wall['thickness'], 'Number')
        self.assertEqual (wall['buildingMaterialId'], 'Guid')
        self.assertEqual (wall['structureType'], 'Text')
        self.assertEqual (wall['flipped'], 'Boolean')
        text = (REPO / options.OUTPUT).read_text (encoding='utf-8')
        self.assertEqual (options.render (data), text,
                          'run python tools/generate_gh_input_options.py')


if __name__ == '__main__':
    unittest.main ()
