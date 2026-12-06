"""Tests of tools/expand_schemas.py; no Archicad needed.

The optional Node.js parity test reads the repository browser renderer.

Its output is what a schema refactor is compared against ("the expanded output before and after must
be the same"), so a mistake here shows up as a refactor that looks clean when it changed a schema.

    python -m unittest discover tools/tests
"""

import contextlib
import copy
import io
import json
import os
import pathlib
import shutil
import subprocess
import sys
import tempfile
import unittest

TOOLS = pathlib.Path (__file__).resolve ().parent.parent
sys.path.insert (0, str (TOOLS))

import expand_schemas  # noqa: E402

DEFINITIONS = {
    'Guid': {'type': 'string'},
    'Coordinate': {
        'type': 'object',
        'properties': {'x': {'type': 'number'}, 'y': {'type': 'number'}},
        'required': ['x', 'y'],
    },
    'Node': {
        'type': 'object',
        'properties': {'at': {'$ref': '#/Coordinate'}, 'next': {'$ref': '#/Node'}},
    },
}


class ExpandTest (unittest.TestCase):

    def expand (self, node, ignoreDescriptions = False):
        return expand_schemas.Expand (node, DEFINITIONS, [], ignoreDescriptions)

    def test_a_ref_is_replaced_by_its_definition (self):
        self.assertEqual (self.expand ({'$ref': '#/Coordinate'}),
                          {'type': 'object', 'properties': {'x': {'type': 'number'}, 'y': {'type': 'number'}},
                           'required': ['x', 'y']})

    def test_a_key_next_to_a_ref_is_applied_on_top (self):
        expanded = self.expand ({'$ref': '#/Coordinate', 'description': 'where it is'})
        self.assertEqual (expanded['description'], 'where it is')
        self.assertIn ('x', expanded['properties'])

    def test_a_recursive_definition_keeps_a_marker (self):
        # Stop expanding, the way the renderer does, instead of recursing until the stack ends.
        expanded = self.expand ({'$ref': '#/Node'})
        self.assertEqual (expanded['properties']['next'], {'$recursive': 'Node'})
        self.assertIn ('at', expanded['properties'])

    def test_the_same_definition_twice_is_expanded_twice (self):
        # The stack is carried per branch, not per walk: a sibling ref is not a recursion.
        expanded = self.expand ([{'$ref': '#/Coordinate'}, {'$ref': '#/Coordinate'}])
        self.assertEqual (expanded[0], expanded[1])
        self.assertIn ('x', expanded[1]['properties'])

    def test_an_unresolved_ref_raises (self):
        with self.assertRaises (KeyError):
            self.expand ({'$ref': '#/NotThere'})

    def test_descriptions_can_be_left_out (self):
        node = {'type': 'object', 'description': 'd', 'properties': {'a': {'title': 't', 'type': 'string'}}}
        self.assertEqual (self.expand (node, ignoreDescriptions = True),
                          {'type': 'object', 'properties': {'a': {'type': 'string'}}})

    def test_none_stays_none (self):
        self.assertIsNone (self.expand (None))


class ReferenceDescriptionTest (unittest.TestCase):

    def test_definition_meaning_and_reference_context_are_combined (self):
        definitions = {'Value': {'type': 'number', 'description': 'Meaning.'}}
        result = expand_schemas.Expand ({'$ref': '#/Value', 'description': 'Caller context.'}, definitions, [], False)
        self.assertEqual (result['description'], 'Meaning.\n\nCaller context.')

    def test_identical_and_empty_descriptions_are_not_repeated (self):
        definitions = {'Value': {'type': 'number', 'description': 'Meaning.'}}
        for context in ('Meaning.', ''):
            with self.subTest (context = context):
                result = expand_schemas.Expand ({'$ref': '#/Value', 'description': context}, definitions, [], False)
                self.assertEqual (result['description'], 'Meaning.')

    def test_chained_reference_context_is_preserved_in_order (self):
        definitions = {'Value': {'type': 'number', 'description': 'Meaning.'},
                       'Alias': {'$ref': '#/Value', 'description': 'Intermediate context.'}}
        result = expand_schemas.Expand ({'$ref': '#/Alias', 'description': 'Caller context.'}, definitions, [], False)
        self.assertEqual (result['description'], 'Meaning.\n\nIntermediate context.\n\nCaller context.')

    def test_ignoring_descriptions_also_omits_reference_siblings (self):
        definitions = {'Value': {'type': 'array', 'items': {'type': 'number'},
                                 'description': 'Meaning.', 'title': 'Definition title'}}
        node = {'$ref': '#/Value', 'description': 'Caller context.', 'title': 'Caller title', 'minItems': 2}
        self.assertEqual (expand_schemas.Expand (node, definitions, [], True),
                          {'type': 'array', 'items': {'type': 'number'}, 'minItems': 2})

    def test_constraint_siblings_still_override_without_mutating_the_definition (self):
        definitions = {'Value': {'type': 'array', 'items': {'type': 'number'},
                                 'minItems': 1, 'description': 'Meaning.'}}
        original = copy.deepcopy (definitions)
        first = expand_schemas.Expand ({'$ref': '#/Value', 'description': 'First.', 'minItems': 2}, definitions, [], False)
        second = expand_schemas.Expand ({'$ref': '#/Value', 'description': 'Second.'}, definitions, [], False)
        self.assertEqual (first['minItems'], 2)
        self.assertEqual (second['minItems'], 1)
        self.assertEqual (second['description'], 'Meaning.\n\nSecond.')
        self.assertEqual (definitions, original)

    def test_recursive_markers_keep_both_descriptions (self):
        definitions = {'Node': {'type': 'object', 'description': 'Node meaning.',
                                'properties': {'next': {'$ref': '#/Node', 'description': 'Next node.'}}}}
        node = {'$ref': '#/Node', 'description': 'Root node.'}
        result = expand_schemas.Expand (node, definitions, [], False)
        self.assertEqual (result['description'], 'Node meaning.\n\nRoot node.')
        self.assertEqual (result['properties']['next'],
                          {'$recursive': 'Node', 'description': 'Node meaning.\n\nNext node.'})
        structural = expand_schemas.Expand (node, definitions, [], True)
        self.assertEqual (structural['properties']['next'], {'$recursive': 'Node'})
        self.assertNotIn ('description', structural)

    def test_boolean_reference_contracts_stay_boolean (self):
        for value in (False, True):
            for ignoreDescriptions in (False, True):
                with self.subTest (value = value, ignoreDescriptions = ignoreDescriptions):
                    result = expand_schemas.Expand ({'$ref': '#/Value'}, {'Value': value}, [], ignoreDescriptions)
                    self.assertIs (result, value)

    @unittest.skipUnless (shutil.which ('node'), 'Node.js is needed for browser-renderer parity')
    def test_description_merging_matches_the_actual_browser_renderer (self):
        definitions = {'Value': {'type': 'number', 'description': 'Meaning.'},
                       'Alias': {'$ref': '#/Value', 'description': 'Intermediate.'},
                       'Node': {'type': 'object', 'description': 'Node meaning.',
                                'properties': {'next': {'$ref': '#/Node', 'description': 'Next node.'}}}}
        nodes = [{'$ref': '#/Value', 'description': 'Caller.'},
                 {'$ref': '#/Value', 'description': 'Meaning.'},
                 {'$ref': '#/Alias', 'description': 'Caller.'},
                 {'$ref': '#/Value', 'description': ''},
                 {'$ref': '#/Node', 'description': 'Root.'}]
        script = '''
const fs = require('node:fs'), vm = require('node:vm');
const context = {}; vm.createContext(context);
vm.runInContext(fs.readFileSync(process.argv[1], 'utf8'), context);
const {definitions, nodes} = JSON.parse(fs.readFileSync(0, 'utf8'));
const result = nodes.map(node => {
    const holder = {schema: node};
    context.ResolveReferences(definitions, holder, 'schema', new Set());
    return [holder.schema.description ?? null, holder.schema.properties?.next?.description ?? null];
});
process.stdout.write(JSON.stringify(result));
'''
        renderer = TOOLS.parent / 'docs' / 'archicad-addon' / 'renderer.js'
        run = subprocess.run ([shutil.which ('node'), '-e', script, str (renderer)],
                              input = json.dumps ({'definitions': definitions, 'nodes': nodes}),
                              capture_output = True, text = True, check = True)
        expanded = [expand_schemas.Expand (node, definitions, [], False) for node in nodes]
        descriptions = [[node.get ('description'), node.get ('properties', {}).get ('next', {}).get ('description')]
                         for node in expanded]
        self.assertEqual (descriptions, json.loads (run.stdout))


class CompareTest (unittest.TestCase):

    def compare (self, beforeValue, afterValue):
        """Compare two written files and return (exit code, what it printed)."""
        before = self.write ('a.json', beforeValue)
        after = self.write ('b.json', afterValue)
        out = io.StringIO ()
        with contextlib.redirect_stdout (out):
            code = expand_schemas.Compare (before, after)
        return code, out.getvalue ()

    def setUp (self):
        self.directory = tempfile.TemporaryDirectory ()
        self.path = pathlib.Path (self.directory.name)

    def tearDown (self):
        self.directory.cleanup ()

    def write (self, name, value):
        path = self.path / name
        path.write_text (json.dumps (value), encoding = 'utf-8')
        return str (path)

    def test_the_same_schemas_compare_equal (self):
        value = {'CreateWalls': {'input': {'a': 1}, 'output': {'b': 2}}}
        code, out = self.compare (value, value)
        self.assertEqual (code, 0)
        self.assertIn ('All expanded schemas are the same.', out)

    def test_a_changed_schema_is_reported (self):
        code, out = self.compare ({'CreateWalls': {'input': {'a': 1}, 'output': {}}},
                                  {'CreateWalls': {'input': {'a': 2}, 'output': {}}})
        self.assertEqual (code, 1)
        self.assertIn ('CreateWalls: input schema differs', out)

    def test_an_unchanged_output_is_not_reported (self):
        code, out = self.compare ({'CreateWalls': {'input': {'a': 1}, 'output': {}}},
                                  {'CreateWalls': {'input': {'a': 1}, 'output': {}}})
        self.assertEqual (code, 0)
        self.assertNotIn ('differs', out)

    def test_a_new_and_a_removed_command_are_reported (self):
        code, out = self.compare ({'Old': {'input': {}, 'output': {}}}, {'New': {'input': {}, 'output': {}}})
        self.assertEqual (code, 1)
        self.assertIn ('New: new command', out)
        self.assertIn ('Old: removed', out)


class ReadJsVariableTest (unittest.TestCase):

    def test_it_reads_the_json_of_a_generated_file (self):
        # generate_addon_docs.py writes 'var gCommands = <JSON>;'.
        with tempfile.TemporaryDirectory () as directory:
            path = pathlib.Path (directory) / 'definitions.js'
            path.write_text ('var gSchemaDefinitions = {"A": {"type": "string"}};', encoding = 'utf-8')
            self.assertEqual (expand_schemas.ReadJsVariable (str (path)), {'A': {'type': 'string'}})


if __name__ == '__main__':
    unittest.main ()
