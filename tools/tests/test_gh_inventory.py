"""Tests of tools/gh_inventory.py, the inventory and parity report of the Grasshopper cleanup."""

import os
import sys
import unittest

sys.path.insert(0, os.path.join(os.path.dirname(__file__), os.pardir))

import gh_inventory  # noqa: E402


class StringSetsTest(unittest.TestCase):
    def test_literal_set(self):
        text = 'static readonly ISet<string> Keys = new HashSet<string>\n{\n "a", "b"\n};'
        self.assertEqual(gh_inventory.string_sets(text)['Keys'], {'a', 'b'})

    def test_set_built_from_an_array(self):
        text = ('private static readonly string[] DetailKeys =\n{\n "angle", "pen"\n};\n'
                'private static readonly ISet<string> CreateKeys = new HashSet<string>(\n'
                '    DetailKeys.Concat(new[] { "libraryPartName" }));')
        self.assertEqual(gh_inventory.string_sets(text)['CreateKeys'], {'angle', 'pen', 'libraryPartName'})


class FieldsTest(unittest.TestCase):
    def test_declared_fields(self):
        segment = ('new Field("Levels", "level", FieldKind.Number, "x"),\n'
                   'new Field(ZoneLabel("name", "Name"), "name", FieldKind.Text, "y"),')
        self.assertEqual(gh_inventory.fields_of(segment),
                         [('Levels', 'level', 'Number'), ('name', 'name', 'Text')])

    def test_hand_built_items(self):
        segment = ('var item = new JObject { ["name"] = n, ["geometry"] = new JObject { ["x"] = 1 } };\n'
                   'var parameters = new JObject { ["zonesData"] = items };\nAdditionalSettings')
        self.assertEqual(gh_inventory.fields_of(segment),
                         [('(code)', 'name', 'Code'), ('(code)', 'geometry', 'Code'),
                          ('AdditionalSettings', '', 'AdditionalSettings')])


class RepositoryTest(unittest.TestCase):
    """The report runs on the plugin as it is and finds every tool component's commands."""

    def test_every_tool_component_is_read(self):
        tools = gh_inventory.load_tools()
        self.assertGreaterEqual(len(tools), 20)
        for tool in tools:
            self.assertTrue(tool['create'], tool['file'])
            self.assertTrue(tool['createKeys'], tool['file'])

    def test_parity_names_a_verdict_for_each_replaced_component(self):
        tools = gh_inventory.load_tools()
        rows, by_command = gh_inventory.load_components(gh_inventory.known_commands(), {}, tools)
        results = gh_inventory.parity(rows, by_command)
        self.assertTrue(results)
        for result in results:
            self.assertIn(result['verdict'], ('ready to hide', 'gaps', 'check by hand'))


if __name__ == '__main__':
    unittest.main()
