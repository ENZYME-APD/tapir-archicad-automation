"""Regression checks for the structural and annotation reports used by schema refinement CI."""

import pathlib
import sys
import unittest

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1]))

import schemas  # noqa: E402


def snapshot(schema, definitions=None):
    return definitions or {}, {"Example": {"input": schema, "response": None}}


class SchemaComparison(unittest.TestCase):
    def test_extraction_reports_prose_separately(self):
        before = snapshot({"type": "number", "description": "Original"})
        after = snapshot({"$ref": "#/Height", "description": "Local"},
                         {"Height": {"type": "number", "description": "Shared"}})
        notes = []
        self.assertEqual(list(schemas.compare(before, after, annotation_changes=notes)), [])
        self.assertEqual(notes, [
            {"path": "/commands/Example/input/$ref annotations", "before": [], "after": [{"description": "Local"}]},
            {"path": "/commands/Example/input", "before": {"description": "Original"}, "after": {"description": "Shared"}},
        ])

    def test_validation_siblings_and_notes_in_one_pass(self):
        common = {"Height": {"type": "number", "minimum": 0}}
        before = snapshot({"$ref": "#/Height", "minimum": 1}, common)
        after = snapshot({"$ref": "#/Height", "minimum": 2, "description": "Local"}, common)
        notes = []
        self.assertEqual(list(schemas.compare(before, after, annotation_changes=notes)),
                         ["/commands/Example/input/$ref siblings/0/minimum: 1 -> 2"])
        self.assertEqual(len(notes), 1)

    def test_recursive_body_and_removed_name(self):
        node = {"properties": {"next": {"$ref": "#/Node"}}}
        before = snapshot(node, {"Node": node, "Old": {}})
        after = snapshot(node, {"Node": node})
        self.assertEqual(list(schemas.compare(before, after)), ["/definitions/Old: missing from merge"])

    def test_invalid_unused_references_are_rejected(self):
        for target in ("#/Missing", "#/Loop"):
            with self.subTest(target=target), self.assertRaises(ValueError):
                list(schemas.compare(snapshot({}), snapshot({}, {"Loop": {"$ref": target}})))

    def test_literal_values_are_type_sensitive(self):
        before = snapshot({"enum": [{"$ref": "#/Literal", "title": True}]})
        after = snapshot({"enum": [{"$ref": "#/Literal", "title": 1}]})
        self.assertEqual(list(schemas.compare(before, after)), ["/commands/Example/input/enum/0/title: true -> 1"])

    def test_required_only_alternatives(self):
        for keyword in ("oneOf", "anyOf"):
            before = snapshot({"type": "object", "required": [], keyword: [{"required": ["a"]}]})
            after = snapshot({keyword: [{"type": "object", "required": ["a"]}]})
            self.assertEqual(list(schemas.compare(before, after)), [])

    def test_duplicate_keys_and_commands(self):
        with self.assertRaisesRegex(ValueError, "Duplicate JSON key"):
            schemas.parse_generated('var gSchemaDefinitions = {"A": {}, "A": {}};')
        command = '{"name": "A", "inputScheme": null, "outputScheme": null}'
        with self.assertRaisesRegex(ValueError, "Duplicate command"):
            schemas.parse_snapshot('var gCommands = [{"commands": [%s, %s]}];' % (command, command),
                                   'var gSchemaDefinitions = {};')
