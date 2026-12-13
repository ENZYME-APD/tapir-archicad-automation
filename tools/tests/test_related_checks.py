"""The checks a pull request's change can break (tools/related_checks.py): the community test runner runs
them besides the pull request's own, instead of every check."""

import json
import os
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

TOOLS = Path (__file__).resolve ().parents[1]
sys.path.insert (0, str (TOOLS))
import related_checks as rc  # noqa: E402

COMMANDS = '''namespace TapirCommand {

static GS::UniString RailingWord ()
{
    return "railing";
}

static void ApplyRailingDefaultNode (int x)
{
    RailingWord ();
}

static void SharedHelper ()
{
}

GS::String ModifyRailingsCommand::GetName () const
{
    return "ModifyRailings";
}

GS::ObjectState ModifyRailingsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl&) const
{
    ApplyRailingDefaultNode (1);
    SharedHelper ();
    return {};
}

GS::String GetDetailsOfElementsCommand::GetName () const
{
    return "GetDetailsOfElements";
}

GS::Optional<GS::UniString> GetDetailsOfElementsCommand::GetResponseSchema () const
{
    return R"({ "$ref": "#/RailingDetails" })";
}

GS::ObjectState GetDetailsOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl&) const
{
    SharedHelper ();
    return {};
}

GS::String CreateWallsCommand::GetName () const
{
    return "CreateWalls";
}

GS::ObjectState CreateWallsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl&) const
{
    return {};
}

}
'''

DEFINITIONS = {
    'ElementType': {'type': 'string', 'enum': ['Wall', 'Railing', 'Line']},
    'RailingDefaultNode': {'type': 'object', 'properties': {'visible': {'type': 'boolean'}}},
    'RailingDetails': {'type': 'object', 'properties': {'defaultNode': {'$ref': '#/RailingDefaultNode'}}},
    'WallDetails': {'type': 'object'},
}


def Check (*commands):
    return {'title': 't', 'steps': [{'id': c, 'command': c, 'params': {}} for c in commands]}


class RelatedTest (unittest.TestCase):
    def setUp (self):
        self.tmp = tempfile.TemporaryDirectory ()
        self.root = Path (self.tmp.name)
        self.git ('init', '-q', '-b', 'main')
        self.git ('config', 'user.email', 'test@example.com')
        self.git ('config', 'user.name', 'test')
        self.write ('archicad-addon/Sources/ElementCommands.cpp', COMMANDS)
        self.write ('archicad-addon/Sources/RFIX/Images/CommonSchemaDefinitions.json', json.dumps (DEFINITIONS, indent=4))
        checks = {
            'modify_railings.json': Check ('CreateRailings', 'ModifyRailings'),
            'create_walls.json': Check ('CreateWalls'),
        }
        # GetDetailsOfElements is wide: more checks call it than rc.WIDE
        for i in range (rc.WIDE + 1):
            checks[f'get_details_of_walls_{i}.json'] = Check ('CreateWalls', 'GetDetailsOfElements')
        checks['get_details_of_railings.json'] = Check ('CreateRailings', 'GetDetailsOfElements')
        checks['get_details_of_elements_basic.json'] = Check ('GetDetailsOfElements')
        for name, check in checks.items ():
            self.write ('archicad-addon/Test/checks/' + name, json.dumps (check))
        self.git ('add', '-A')
        self.git ('commit', '-q', '-m', 'base')
        self.base = self.git ('rev-parse', 'HEAD').strip ()

    def tearDown (self):
        self.tmp.cleanup ()

    def git (self, *args):
        return subprocess.run (['git', *args], cwd=self.root, capture_output=True, text=True, check=True).stdout

    def write (self, path, text):
        target = self.root / path
        target.parent.mkdir (parents=True, exist_ok=True)
        target.write_text (text, encoding='utf-8')

    def change (self, path, old, new):
        target = self.root / path
        text = target.read_text (encoding='utf-8')
        self.assertIn (old, text)
        target.write_text (text.replace (old, new, 1), encoding='utf-8')

    def related (self):
        self.git ('add', '-A')
        self.git ('commit', '-q', '-m', 'change')
        cwd = os.getcwd ()
        os.chdir (self.root)
        try:
            return rc.Related (self.root, self.base)
        finally:
            os.chdir (cwd)

    def test_a_helper_reaches_the_commands_calling_it_through_other_helpers(self):
        self.change ('archicad-addon/Sources/ElementCommands.cpp', 'return "railing";', 'return "Railing";')
        result = self.related ()
        self.assertEqual (result['commands'], ['ModifyRailings'])
        self.assertEqual (result['checks'], ['modify_railings.json'])
        self.assertFalse (result['every'])

    def test_a_wide_command_gives_its_own_checks_and_those_of_the_element_type_named(self):
        self.change ('archicad-addon/Sources/ElementCommands.cpp', 'static void ApplyRailingDefaultNode (int x)\n{\n',
                     'static void ApplyRailingDefaultNode (int x)\n{\n    x += 1;\n')
        self.change ('archicad-addon/Sources/ElementCommands.cpp', 'static void SharedHelper ()\n{\n',
                     'static void SharedHelper ()\n{\n    int y = 0;\n')
        result = self.related ()
        self.assertEqual (result['commands'], ['GetDetailsOfElements', 'ModifyRailings'])
        # not the wall checks of GetDetailsOfElements, which the railing change does not name
        self.assertEqual (result['checks'], ['get_details_of_elements_basic.json', 'get_details_of_railings.json',
                                             'modify_railings.json'])

    def test_a_shared_schema_definition_reaches_the_commands_referring_to_it_at_any_depth(self):
        self.change ('archicad-addon/Sources/RFIX/Images/CommonSchemaDefinitions.json',
                     '"visible": {\n                "type": "boolean"',
                     '"visible": {\n                "type": "boolean", "description": "Shown."')
        result = self.related ()
        self.assertEqual (result['commands'], ['GetDetailsOfElements'])
        self.assertIn ('get_details_of_railings.json', result['checks'])
        self.assertNotIn ('get_details_of_walls_0.json', result['checks'])

    def test_its_own_checks_are_named(self):
        self.write ('archicad-addon/Test/checks/new_check.json', json.dumps (Check ('CreateWalls')))
        result = self.related ()
        self.assertEqual ((result['own'], result['checks'], result['commands']), (['new_check.json'], ['new_check.json'], []))

    def test_a_new_archicad_version_or_an_unreadable_change_runs_every_check(self):
        self.write ('archicad-addon/devkits.json', '{}')
        result = self.related ()
        self.assertTrue (result['every'])
        self.assertIn ('devkits.json', result['why'])

    def test_a_resource_it_cannot_follow_runs_every_check(self):
        self.write ('archicad-addon/Sources/RFIX/Strings.grc', 'x')
        result = self.related ()
        self.assertTrue (result['every'])
        self.assertIn ('Strings.grc', result['why'])

    def test_a_change_outside_the_add_on_has_no_related_checks(self):
        self.write ('docs/page.md', 'x')
        self.assertEqual (self.related (), {'commands': [], 'checks': [], 'own': [], 'every': False, 'why': ''})


class SelectTest (unittest.TestCase):
    def test_element_types_are_found_as_words_in_a_row(self):
        types = [['curtain', 'wall'], ['railing'], ['wall']]
        self.assertEqual (rc.Named (types, ['ApplyCurtainWallFrame']), [['curtain', 'wall'], ['wall']])
        self.assertEqual (rc.Named (types, ['WallsCommand::Execute', 'RailEndArcAngle']), [['wall']])
        self.assertTrue (rc.NamesType ('modify_curtain_walls_frames.json', ['curtain', 'wall']))
        self.assertFalse (rc.NamesType ('drywall.json', ['wall']))


if __name__ == '__main__':
    unittest.main ()
