"""Tests of archicad-addon/Sources/SchemaCompaction.cpp, the compact schema text Archicad gets for each command.

Archicad parses the schemas of every Tapir command while the add-on registers them, at every Archicad start, so
the add-on hands it the schemas without whitespace and annotations. The file is standard C++ with no Archicad
header: these tests compile it with the C++ compiler of the machine (skipped when there is none) and check that
for every schema of the docs (docs/archicad-addon, which the weekly release regenerates from the sources; reading
the sources themselves takes the generator half a minute) and for the common definitions the compact text is the
schema with exactly the annotations left out and the references written as Archicad resolves them, so what a
command accepts is the same. A schema it cannot read still reaches Archicad, only not compact (ToArchicadSchema).

    python -m unittest discover tools/tests
"""

import json
import pathlib
import shutil
import subprocess
import sys
import tempfile
import unittest

TOOLS = pathlib.Path (__file__).resolve ().parent.parent
REPO = TOOLS.parent
SOURCES = REPO / 'archicad-addon' / 'Sources'
DOCS = REPO / 'docs' / 'archicad-addon'
COMMON_SCHEMA_FILE = SOURCES / 'RFIX' / 'Images' / 'CommonSchemaDefinitions.json'

SEPARATOR = '\x1e'
FAILED = '\x15'

DRIVER = r'''
#include "SchemaCompaction.hpp"
#include <iostream>
#include <iterator>
#include <string>

int main ()
{
    std::string input ((std::istreambuf_iterator<char> (std::cin)), std::istreambuf_iterator<char> ());
    size_t start = 0;
    while (start <= input.size ()) {
        size_t end = input.find ('\x1e', start);
        if (end == std::string::npos) {
            end = input.size ();
        }
        std::string out;
        if (CompactSchemaForArchicad (input.substr (start, end - start), out)) {
            std::cout << out;
        } else {
            std::cout << '\x15';
        }
        std::cout << '\x1e';
        start = end + 1;
    }
    return 0;
}
'''

DATA_KEYWORDS = ('const', 'enum', 'default', 'examples')


def Expected (node, data = False):
    """The schema as the compact text must read: the annotations left out, the references rewritten."""
    if isinstance (node, dict):
        result = {}
        for key, value in node.items ():
            if not data:
                if key in ('description', 'title', '$comment') and isinstance (value, str):
                    continue
                if key == 'examples' and isinstance (value, list):
                    continue
                if key == '$ref' and isinstance (value, str) and value.startswith ('#/') and not value.startswith ('#/definitions/'):
                    result[key] = '#/definitions/' + value[2:]
                    continue
            result[key] = Expected (value, data or key in DATA_KEYWORDS)
        return result
    if isinstance (node, list):
        return [Expected (value, data) for value in node]
    return node


def ReadJsVariable (path):
    text = path.read_text (encoding = 'utf-8')
    return text[text.index ('=') + 1:].strip ().rstrip (';')


def FindCompiler ():
    for name in ('c++', 'g++', 'clang++'):
        path = shutil.which (name)
        if path:
            return path
    return None


@unittest.skipIf (FindCompiler () is None, 'no C++ compiler')
class SchemaCompactionTest (unittest.TestCase):

    @classmethod
    def setUpClass (cls):
        cls.tempDir = tempfile.TemporaryDirectory ()
        driver = pathlib.Path (cls.tempDir.name) / 'driver.cpp'
        driver.write_text (DRIVER, encoding = 'utf-8')
        cls.binary = pathlib.Path (cls.tempDir.name) / 'compact'
        subprocess.run ([FindCompiler (), '-std=c++17', '-O1', '-Wall', '-Werror', '-I', str (SOURCES),
                         str (driver), str (SOURCES / 'SchemaCompaction.cpp'), '-o', str (cls.binary)], check = True)

    @classmethod
    def tearDownClass (cls):
        cls.tempDir.cleanup ()

    def compact (self, texts):
        """The compact text of each text, or None where it could not be read."""
        result = subprocess.run ([str (self.binary)], input = SEPARATOR.join (texts).encode ('utf-8'),
                                 stdout = subprocess.PIPE, check = True)
        outputs = result.stdout.decode ('utf-8').split (SEPARATOR)[:-1]
        self.assertEqual (len (outputs), len (texts))
        return [None if output == FAILED else output for output in outputs]

    def assertCompact (self, text, expected):
        [output] = self.compact ([text])
        self.assertIsNotNone (output, text)
        self.assertEqual (json.loads (output), expected)
        self.assertEqual (output, json.dumps (expected, separators = (',', ':'), ensure_ascii = False))

    def test_annotations_and_whitespace_are_left_out (self):
        self.assertCompact ('''{
            "type": "object", "title": "T", "description": "Some \\"text\\"",
            "examples": [{"a": 1}], "$comment": "c",
            "properties": {"a": {"type": "number", "description": "A"}},
            "required": ["a"]
        }''', {'type': 'object', 'properties': {'a': {'type': 'number'}}, 'required': ['a']})

    def test_properties_named_like_annotations_stay (self):
        schema = {
            'type': 'object',
            'properties': {
                'description': {'type': 'string', 'description': 'its text'},
                'title': {'type': 'string'},
                'examples': {'type': 'array'},
            },
            'required': ['description', 'title'],
        }
        self.assertCompact (json.dumps (schema, indent = 4), Expected (schema))
        self.assertIn ('description', Expected (schema)['properties'])

    def test_data_is_copied_as_it_is (self):
        schema = {
            'type': 'object',
            'properties': {
                'kind': {'enum': [{'description': 'x', '$ref': '#/Not'}, 'title']},
                'fixed': {'const': {'title': 'kept'}},
                'option': {'default': {'description': 'kept'}, 'type': 'object'},
            },
        }
        self.assertCompact (json.dumps (schema, indent = 2), schema)

    def test_references_are_written_as_archicad_resolves_them (self):
        self.assertCompact ('{"oneOf": [{"$ref": "#/Guid"}, {"$ref": "#/definitions/Done"}, {"$ref": "other.json"}]}',
                            {'oneOf': [{'$ref': '#/definitions/Guid'}, {'$ref': '#/definitions/Done'}, {'$ref': 'other.json'}]})

    def test_text_is_kept_byte_for_byte (self):
        [output] = self.compact (['{"enum": ["\\u00e9", "é", "a\\\\b", "x\\"y"], "minimum": -1.5e3, "x": true, "y": null}'])
        self.assertEqual (output, '{"enum":["\\u00e9","é","a\\\\b","x\\"y"],"minimum":-1.5e3,"x":true,"y":null}')

    def test_a_trailing_zero_byte_is_whitespace (self):
        self.assertCompact ('{"type": "string"}\n\x00', {'type': 'string'})

    def test_what_cannot_be_read_fails (self):
        for text in ('', '{', '{"a" 1}', '{"a": 1,}', '[1 2]', '{"a": "b"} x', '"open', '{"a": }'):
            with self.subTest (text = text):
                self.assertEqual (self.compact ([text]), [None])

    def test_every_schema_of_the_add_on (self):
        groups = json.loads (ReadJsVariable (DOCS / 'command_definitions.js'))
        texts = []
        for group in groups:
            for command in group['commands']:
                for key in ('inputScheme', 'outputScheme'):
                    if command[key] is not None:
                        texts.append (json.dumps (command[key], indent = 4, ensure_ascii = False))
        texts.append (COMMON_SCHEMA_FILE.read_text (encoding = 'utf-8'))
        self.assertGreater (len (texts), 1000)

        outputs = self.compact (texts)
        for text, output in zip (texts, outputs):
            self.assertIsNotNone (output, text[:200])
            self.assertEqual (json.loads (output), Expected (json.loads (text)), text[:200])

        before = sum (len (text.encode ('utf-8')) for text in texts)
        after = sum (len (output.encode ('utf-8')) for output in outputs)
        self.assertLess (after, before / 2)


if __name__ == '__main__':
    unittest.main ()
