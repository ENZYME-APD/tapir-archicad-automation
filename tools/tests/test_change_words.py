"""Tests of archicad-addon/Sources/ChangeWords.cpp: how the Tapir Palette says what was done in the model.

The file is standard C++ with no Archicad header: these tests compile it with the C++ compiler of the machine
(skipped when there is none) and drive it through a small program that reads commands on its standard input.

    python -m unittest discover tools/tests
"""

import pathlib
import subprocess
import tempfile
import unittest

from test_command_phrase import SOURCES, FindCompiler, RegisteredCommands

# "counts Wall=2 Slab=1", "changes made Wall=2 changed Slab=1 deleted Door=1", "makes <name>", "done <name>",
# "read <name>" and "reads <thing> <thing> ..." print the words.
DRIVER = r'''
#include "ChangeWords.hpp"
#include <iostream>
#include <sstream>
#include <string>

int main ()
{
    std::string line;
    while (std::getline (std::cin, line)) {
        std::istringstream words (line);
        std::string command, word;
        words >> command;
        if (command == "counts" || command == "changes") {
            std::map<std::string, ElementCounts> counts;
            std::string part = "counts";
            while (words >> word) {
                const size_t equals = word.find ('=');
                if (equals == std::string::npos) {
                    part = word;
                } else {
                    counts[part][word.substr (0, equals)] = static_cast<size_t> (std::stoi (word.substr (equals + 1)));
                }
            }
            std::cout << (command == "counts" ? CountedElements (counts["counts"]) :
                ChangesSentence (counts["made"], counts["changed"], counts["deleted"])) << "\n";
        } else if (command == "reads") {
            std::vector<std::string> things;
            while (words >> word) {
                things.push_back (word);
            }
            std::cout << ReadSentence (things) << "\n";
        } else {
            words >> word;
            std::cout << (command == "makes" ? std::string (CommandMakesElements (word) ? "1" : "0") :
                command == "done" ? DoneWords (word) : ReadWords (word)) << "\n";
        }
    }
    return 0;
}
'''


@unittest.skipUnless (FindCompiler (), 'no C++ compiler found')
class ChangeWordsTest (unittest.TestCase):

    @classmethod
    def setUpClass (cls):
        cls.tempDir = tempfile.TemporaryDirectory ()
        driver = pathlib.Path (cls.tempDir.name) / 'driver.cpp'
        driver.write_text (DRIVER, encoding = 'utf-8')
        cls.binary = pathlib.Path (cls.tempDir.name) / 'words'
        subprocess.run ([FindCompiler (), '-std=c++14', '-I', str (SOURCES), str (driver),
            str (SOURCES / 'ChangeWords.cpp'), str (SOURCES / 'CommandPhrase.cpp'), '-o', str (cls.binary)], check = True)

    @classmethod
    def tearDownClass (cls):
        cls.tempDir.cleanup ()

    def Run (self, *lines):
        result = subprocess.run ([str (self.binary)], input = '\n'.join (lines) + '\n', capture_output = True,
            encoding = 'utf-8', check = True)
        return result.stdout.splitlines ()

    def test_elements_are_counted_in_words (self):
        for counts, text in (
                ('Wall=1', '1 wall'),
                ('CurtainWall=12', '12 curtain walls'),
                ('Slab=3 Wall=12', '12 walls and 3 slabs'),
                ('Door=1 Slab=3 Wall=12', '12 walls, 3 slabs and 1 door'),
                ('Door=2 Slab=3 Wall=12 Window=5 Zone=1', '12 walls, 5 windows and 6 other elements'),
                ('Mesh=2', '2 meshes'),
                ('Hatch=2', '2 fills'),
                ('PolyLine=2', '2 polylines'),
                ('MEPDuct=2', '2 MEP ducts'),
                ('Unknown=1', '1 element')):
            self.assertEqual (self.Run ('counts ' + counts), [text])

    def test_what_was_done_is_one_sentence (self):
        self.assertEqual (self.Run ('changes made Wall=12 changed Slab=3 deleted Door=1'),
            ['Made 12 walls, changed 3 slabs, deleted 1 door'])
        self.assertEqual (self.Run ('changes deleted Door=1'), ['Deleted 1 door'])
        self.assertEqual (self.Run ('changes'), [''])

    def test_commands_that_make_elements (self):
        self.assertEqual (self.Run ('makes CreateWalls', 'makes RotateCopyElements', 'makes SplitElements', 'makes ModifyWalls',
            'makes ChangeSelectionOfElements', 'makes GetElementsByType'), ['1', '1', '1', '0', '0', '0'])

    def test_what_a_command_without_elements_did (self):
        self.assertEqual (self.Run ('done CreateLayers', 'done CopyLibraryParts', 'done SetStories', 'done PublishPublisherSet'),
            ['Created layers', 'Copied library parts', 'Changed stories', 'Published'])
        # The view, the selection and what waits for the user are not worth telling afterwards.
        self.assertEqual (self.Run ('done FitInWindow', 'done ChangeWindow', 'done ChangeSelectionOfElements', 'done PickAttribute',
            'done HighlightElements', 'done ExecuteCommands', 'done SetDialogAutoClose', 'done GetLayers'), [''] * 8)

    def test_every_word_of_done_is_a_past_tense (self):
        names = RegisteredCommands ()
        for name, done in zip (names, self.Run (*('done ' + name for name in names))):
            with self.subTest (command = name):
                if done:
                    self.assertRegex (done, r'^([A-Z][a-z]+ed|Broke|Built|Found|Made|Ran|Read|Rebuilt|Reset|Sent|Split|Took)\b')
                    self.assertNotRegex (done, r'^[A-Z][a-z]+(ttinged|eed)\b')

    def test_what_was_read (self):
        self.assertEqual (self.Run ('read GetDetailsOfElements', 'read GetLayerCombinations', 'read GetAddOnVersion', 'read CreateWalls'),
            ['element details', 'layer combinations', '', ''])
        self.assertEqual (self.Run ('reads elements', 'reads elements layers', 'reads a b c', 'reads a b c d e'),
            ['Read elements', 'Read elements and layers', 'Read a, b and c', 'Read a, b, c and 2 more'])


if __name__ == '__main__':
    unittest.main ()
