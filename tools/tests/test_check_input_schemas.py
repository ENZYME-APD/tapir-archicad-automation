"""Tests of tools/check_input_schemas.py; no Archicad and no repository files needed.

A miss here lets a schema through that crashes Archicad (#1911, #3210).

    python -m unittest discover tools/tests
"""

import pathlib
import sys
import unittest

TOOLS = pathlib.Path (__file__).resolve ().parent.parent
sys.path.insert (0, str (TOOLS))

import check_input_schemas  # noqa: E402


def Groups (inputScheme, outputScheme = None):
    return [{'name': 'Group', 'commands': [{'name': 'Command', 'inputScheme': inputScheme, 'outputScheme': outputScheme}]}]


class CheckInputSchemasTest (unittest.TestCase):

    def test_a_bare_ref_choice_is_found (self):
        # GetLibraryPartScripts in 2.0.2 (#3210).
        schema = {'type': 'object', 'properties': {'libraryParts': {'type': 'array', 'items': {
            'type': 'object', 'oneOf': [{'$ref': '#/LibraryPartScriptQueryByName'}, {'$ref': '#/LibraryPartScriptQueryByElement'}]}}}}
        self.assertEqual (check_input_schemas.FindProblems (Groups (schema)), [
            'Command: input schema /properties/libraryParts/items/oneOf/0 is "$ref": "#/LibraryPartScriptQueryByName"',
            'Command: input schema /properties/libraryParts/items/oneOf/1 is "$ref": "#/LibraryPartScriptQueryByElement"',
        ])

    def test_a_ref_choice_with_a_description_is_found (self):
        schema = {'anyOf': [{'$ref': '#/A', 'description': 'still a $ref'}, {'type': 'string'}]}
        self.assertEqual (len (check_input_schemas.FindProblems (Groups (schema))), 1)

    def test_every_combinator_is_checked (self):
        for combinator in ('oneOf', 'anyOf', 'allOf'):
            with self.subTest (combinator = combinator):
                schema = {'type': 'object', 'properties': {'x': {combinator: [{'$ref': '#/A'}]}}}
                self.assertEqual (len (check_input_schemas.FindProblems (Groups (schema))), 1)

    def test_a_choice_written_out_with_a_ref_inside_passes (self):
        # GetLibraryPartScripts after #3211.
        schema = {'oneOf': [
            {'type': 'object', 'properties': {'elementId': {'$ref': '#/ElementId'}}, 'required': ['elementId']},
            {'type': 'object', 'properties': {'libraryPartName': {'type': 'string'}}, 'required': ['libraryPartName']},
        ]}
        self.assertEqual (check_input_schemas.FindProblems (Groups (schema)), [])

    def test_a_ref_outside_a_combinator_passes (self):
        schema = {'type': 'object', 'properties': {'elements': {'type': 'array', 'items': {'$ref': '#/ElementIdArrayItem'}}}}
        self.assertEqual (check_input_schemas.FindProblems (Groups (schema)), [])

    def test_response_schemas_and_missing_schemas_are_not_checked (self):
        # Tapir does not hand its response schemas to Archicad's validator.
        self.assertEqual (check_input_schemas.FindProblems (Groups (None, {'oneOf': [{'$ref': '#/A'}]})), [])

    def test_a_property_named_like_a_combinator_is_not_a_combinator (self):
        schema = {'type': 'object', 'properties': {'oneOf': {'type': 'string'}}}
        self.assertEqual (check_input_schemas.FindProblems (Groups (schema)), [])


if __name__ == '__main__':
    unittest.main ()
