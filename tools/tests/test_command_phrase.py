"""Tests of archicad-addon/Sources/CommandPhrase.cpp: what the Tapir Palette says while a command runs (plain words
for every registered command), and how long a text stays so that a person can read it.

The file is standard C++ with no Archicad header: these tests compile it with the C++ compiler of the machine
(skipped when there is none) and drive it through a small program that reads commands on its standard input.

    python -m unittest discover tools/tests
"""

import pathlib
import re
import shutil
import subprocess
import tempfile
import unittest

SOURCES = pathlib.Path (__file__).resolve ().parent.parent.parent / 'archicad-addon' / 'Sources'

# "phrase <name>" prints the words; "changes <name>" 1 or 0; "begin <ms> <name>", "end <ms>", "tick <ms>" and "reset 0"
# drive one pacer and print what it shows then.
DRIVER = r'''
#include "CommandPhrase.hpp"
#include <iostream>
#include <sstream>
#include <string>

int main ()
{
    CommandTextPacer pacer;
    std::string line;
    while (std::getline (std::cin, line)) {
        std::istringstream words (line);
        std::string command, name;
        long long ms = 0;
        words >> command;
        if (command == "phrase") {
            words >> name;
            std::cout << CommandPhrase (name) << "\n";
            continue;
        }
        if (command == "changes") {
            words >> name;
            std::cout << (CommandChangesSomething (name) ? "1" : "0") << "\n";
            continue;
        }
        words >> ms >> name;
        const CommandTextPacer::TimePoint now = CommandTextPacer::TimePoint () + std::chrono::hours (1) + std::chrono::milliseconds (ms);
        if (command == "begin") {
            pacer.Begin (name, now);
        } else if (command == "end") {
            pacer.End (now);
        } else if (command == "tick") {
            pacer.Tick (now);
        } else if (command == "reset") {
            pacer.Reset ();
        }
        if (command == "busy") {
            std::cout << pacer.BusyFor ().count () << "\n";
            continue;
        }
        std::cout << pacer.ShownPhrase () << "\n";
    }
    return 0;
}
'''


def FindCompiler ():
    for name in ('c++', 'g++', 'clang++'):
        path = shutil.which (name)
        if path:
            return path
    return None


def RegisteredCommands ():
    """The command names, from the classes AddOnMain.cpp registers (CreateWallsCommand is CreateWalls)."""
    text = (SOURCES / 'AddOnMain.cpp').read_text (encoding = 'utf-8')
    return sorted (set (re.findall (r'RegisterCommand<(?:\w+::)*(\w+)Command>', text)))


@unittest.skipUnless (FindCompiler (), 'no C++ compiler found')
class CommandPhraseTest (unittest.TestCase):

    @classmethod
    def setUpClass (cls):
        cls.tempDir = tempfile.TemporaryDirectory ()
        driver = pathlib.Path (cls.tempDir.name) / 'driver.cpp'
        driver.write_text (DRIVER, encoding = 'utf-8')
        cls.binary = pathlib.Path (cls.tempDir.name) / 'phrases'
        subprocess.run ([FindCompiler (), '-std=c++14', '-I', str (SOURCES), str (driver),
            str (SOURCES / 'CommandPhrase.cpp'), '-o', str (cls.binary)], check = True)

    @classmethod
    def tearDownClass (cls):
        cls.tempDir.cleanup ()

    def Run (self, *lines):
        result = subprocess.run ([str (self.binary)], input = '\n'.join (lines) + '\n', capture_output = True,
            encoding = 'utf-8', check = True)
        return result.stdout.splitlines ()

    def Shown (self, *lines):
        return self.Run (*lines)[-1]

    def test_words_from_the_name (self):
        for name, phrase in (
                ('GetLayerCombinations', 'Reading layer combinations'),
                ('CreateWalls', 'Creating walls'),
                ('ModifyCurtainWallPanels', 'Changing curtain wall panels'),
                ('Get3DCutPlanes', 'Reading 3D cut planes'),
                ('GetIFCIdsOfElements', 'Reading IFC IDs'),
                ('SetGDLParametersOfElements', 'Changing GDL parameters'),
                ('CreateMEPRoutingElements', 'Creating MEP routing elements'),
                ('GetAddOnViewpoints', 'Reading add-on viewpoints'),
                ('UploadLibrariesToBIMcloud', 'Uploading libraries to BIMcloud'),
                ('GetElementsOfGroups', 'Reading elements of groups')):
            self.assertEqual (self.Run ('phrase ' + name), [phrase])

    def test_a_verb_it_does_not_know_still_says_what_runs (self):
        self.assertEqual (self.Run ('phrase WobbleWalls'), ['Running wobble walls'])

    def test_every_command_has_words_of_its_own (self):
        names = RegisteredCommands ()
        self.assertGreater (len (names), 800)
        phrases = self.Run (*('phrase ' + name for name in names))
        for name, phrase in zip (names, phrases):
            with self.subTest (command = name):
                self.assertFalse (phrase.startswith ('Running ') and name not in KNOWN_RUNNING,
                    'give its verb a word in Verbs, or the command a phrase in Phrases (CommandPhrase.cpp)')
                self.assertRegex (phrase, r'^[A-Z][A-Za-z0-9 -]+$')

    def test_reading_and_changing (self):
        self.assertEqual (self.Run ('changes GetLayers', 'changes CheckLibraries', 'changes CreateWalls',
            'changes SetZoom', 'changes WobbleWalls'), ['0', '0', '1', '1', '1'])

    def test_a_burst_of_quick_readings_keeps_one_text (self):
        shown = self.Run ('begin 0 GetLayers', 'end 5', 'begin 10 GetStories', 'end 15', 'begin 20 GetFills', 'end 25',
            'tick 1400')
        self.assertEqual (set (shown), {'Reading layers'})

    def test_what_waited_shows_when_the_text_was_read (self):
        self.assertEqual (self.Shown ('begin 0 GetLayers', 'end 5', 'begin 10 GetStories', 'end 15', 'tick 1500'),
            'Reading stories')

    def test_a_change_is_named_at_once_over_a_reading (self):
        self.assertEqual (self.Shown ('begin 0 GetLayers', 'end 5', 'begin 10 CreateWalls'), 'Creating walls')

    def test_quick_changes_take_turns (self):
        warm = ('begin 0 CreateWalls', 'end 10', 'begin 5000 CreateSlabs', 'end 5010')
        self.assertEqual (self.Shown (*warm, 'begin 5100 CreateWalls'), 'Creating slabs')
        self.assertEqual (self.Shown (*warm, 'begin 5100 CreateWalls', 'end 5110', 'tick 6500'), 'Creating walls')

    def test_a_change_waits_before_a_reading (self):
        self.assertEqual (self.Shown ('begin 0 CreateWalls', 'end 10', 'begin 5000 GetLayers', 'end 5005',
            'begin 5010 CreateWalls', 'end 5020', 'begin 5030 GetStories', 'end 5035', 'tick 6500'), 'Creating walls')

    def test_a_command_that_took_long_is_named_at_once (self):
        self.assertEqual (self.Shown ('begin 0 GetCollisions', 'end 4000', 'begin 9000 GetLayers', 'end 9005',
            'begin 9010 GetCollisions'), 'Reading collisions')

    def test_what_ran_before_the_shown_command_is_not_shown_after_it (self):
        self.assertEqual (self.Shown ('begin 0 GetStories', 'end 5', 'begin 10 GetLibraries', 'end 15',
            'begin 20 CreateWalls', 'end 3000', 'tick 3010'), 'Creating walls')

    def test_the_running_command_is_named_once_the_text_was_read (self):
        self.assertEqual (self.Shown ('begin 0 GetLayers', 'end 5', 'begin 10 GetAllElements', 'tick 1500'),
            'Reading all elements')

    def test_a_batch_is_named_after_the_command_it_runs (self):
        self.assertEqual (self.Run ('begin 0 ExecuteCommands', 'begin 2 GetLayers'),
            ['Running several commands', 'Reading layers'])

    def test_after_a_rest_the_next_command_is_named_at_once (self):
        self.assertEqual (self.Shown ('begin 0 GetLayers', 'end 5', 'reset 0', 'begin 100 GetStories'), 'Reading stories')

    def test_a_command_that_kept_archicad_busy_says_so_the_next_time (self):
        # The first time nobody knows; from then on the time of its last run counts.
        self.assertEqual (self.Shown ('begin 0 CreateLibraryParts', 'busy 0'), '0')
        self.assertEqual (self.Shown ('begin 0 CreateLibraryParts', 'end 12000', 'begin 13000 CreateLibraryParts', 'busy 0'), '12000')
        self.assertEqual (self.Shown ('begin 0 CreateLibraryParts', 'end 12000', 'busy 0'), '0')
        self.assertEqual (self.Shown ('begin 0 CreateLibraryParts', 'end 12000', 'begin 13000 GetLayers', 'busy 0'), '0')
        self.assertEqual (self.Shown ('begin 0 CreateLibraryParts', 'end 2000', 'begin 13000 CreateLibraryParts', 'busy 0'), '0')


KNOWN_RUNNING = {'ExecuteAppCommand', 'ExecuteCommands', 'InterpretGDLScript3D', 'RunActionCenterChecks'}


if __name__ == '__main__':
    unittest.main ()
