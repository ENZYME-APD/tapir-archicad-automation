"""Checks the input schemas for a pattern that crashes Archicad: a "$ref" as a oneOf choice.

Archicad validates a command's parameters against its input schema itself, before the add-on's
code runs (APICommand::JSON::SchemaDocument::Validate). When a oneOf, anyOf or allOf choice of a
command's input schema is a "$ref" to a shared definition, e.g.

    "items": {"oneOf": [{"$ref": "#/ElementIdArrayItem"}, {...}]}

that validation crashes Archicad (EXC_BAD_ACCESS in rapidjson's Schema::StartObject), for valid
requests as well as wrong ones:

  * #1911: GetLinkedPropertyObjectsOfElements crashed Archicad 28; fixed by writing the choice out.
  * #3210, #3202, #3223: the schema refactor of 28 November 2026 (2.0.2) turned the choices of six
    commands into bare "$ref"s again, and Archicad 26, 28 and 30 crashed on them; #3211 wrote them
    out again.

Archicad does not resolve "#/<Name>" at all (#2520): a "$ref" in an input schema points nowhere, so
it accepts any value there, and as a oneOf choice it crashes. So every choice of a oneOf, anyOf or
allOf in a command's own input schema must be written out, with no "$ref" in the choice itself
(a "$ref" further down, e.g. for a property of the choice, is fine). Choices inside the shared
definitions (CommonSchemaDefinitions.json) are not checked: Archicad never reaches them today,
because it does not follow the "$ref" that leads to them (#2520).

Reads the output of tools/generate_addon_docs.py (run it first; the add-on build check does),
which covers the newest Archicad version in devkits.json. Standard library only.

Usage: python tools/check_input_schemas.py [--docs-dir DIR]
Exits with 1 and the list of problems when the check fails.
"""

import argparse
import os
import sys

sys.path.insert (0, os.path.dirname (os.path.abspath (__file__)))
from expand_schemas import DOCS_DIR, ReadJsVariable  # noqa: E402

COMBINATORS = ('oneOf', 'anyOf', 'allOf')


def FindRefChoices (node, path = ''):
    """ Yields (path, $ref) for every oneOf/anyOf/allOf choice that has a "$ref" of its own. """
    if isinstance (node, list):
        for index, item in enumerate (node):
            yield from FindRefChoices (item, '{}/{}'.format (path, index))
        return
    if not isinstance (node, dict):
        return
    for key, value in node.items ():
        if key in COMBINATORS and isinstance (value, list):
            for index, choice in enumerate (value):
                if isinstance (choice, dict) and '$ref' in choice:
                    yield '{}/{}/{}'.format (path, key, index), choice['$ref']
        yield from FindRefChoices (value, '{}/{}'.format (path, key))


def FindProblems (groups):
    problems = []
    for group in groups:
        for command in group['commands']:
            for path, ref in FindRefChoices (command.get ('inputScheme')):
                problems.append ('{}: input schema {} is "$ref": "{}"'.format (command['name'], path, ref))
    return problems


def main ():
    parser = argparse.ArgumentParser (description=__doc__.split ('\n')[0])
    parser.add_argument ('--docs-dir', default=DOCS_DIR, help='where generate_addon_docs.py wrote its output')
    args = parser.parse_args ()

    groups = ReadJsVariable (os.path.join (args.docs_dir, 'command_definitions.js'))
    problems = FindProblems (groups)
    if not problems:
        print ('No input schema has a "$ref" as a oneOf/anyOf/allOf choice.')
        return 0
    for problem in problems:
        print (problem)
    print ('\n{} oneOf/anyOf/allOf choice(s) of input schemas are a "$ref". Archicad crashes on them (#1911, #3210):\n'
           'write each choice out in the command\'s schema instead, as #3211 did. See tools/check_input_schemas.py.'
           .format (len (problems)))
    return 1


if __name__ == '__main__':
    sys.exit (main ())
