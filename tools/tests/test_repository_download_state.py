"""Tests of archicad-addon/Sources/RepositoryDownloadState.cpp: what the palette records about a script repository it
downloaded, so that the next download asks GitHub only whether anything changed and downloads only what did.

The file is standard C++ with no Archicad header: these tests compile it with the C++ compiler of the machine
(skipped when there is none) and drive it through a small program that reads commands on its standard input.

    python -m unittest discover tools/tests
"""

import pathlib
import shutil
import subprocess
import tempfile
import unittest

SOURCES = pathlib.Path (__file__).resolve ().parent.parent.parent / 'archicad-addon' / 'Sources'

# Commands, one per line: "read" followed by the state's text up to a line "end" prints the state read back (or
# "invalid"); "forget <path>" forgets a file of the last state read and prints it; "below <path> <folder>" prints 1 or 0.
DRIVER = r'''
#include "RepositoryDownloadState.hpp"
#include <iostream>
#include <string>

int main ()
{
    RepositoryDownloadState state;
    std::string line;
    while (std::getline (std::cin, line)) {
        if (line == "read") {
            std::string text;
            while (std::getline (std::cin, line) && line != "end") {
                text += line + "\n";
            }
            if (!ReadRepositoryDownloadState (text, state)) {
                std::cout << "invalid\n" << "---\n";
                continue;
            }
            std::cout << WriteRepositoryDownloadState (state) << "---\n";
        } else if (line.compare (0, 7, "forget ") == 0) {
            ForgetDownloadedFile (state, line.substr (7));
            std::cout << WriteRepositoryDownloadState (state) << "---\n";
        } else if (line.compare (0, 6, "below ") == 0) {
            const std::string rest = line.substr (6);
            const size_t space = rest.find (' ');
            std::cout << (IsPathBelow (rest.substr (0, space), rest.substr (space + 1)) ? "1" : "0") << "\n---\n";
        }
    }
    return 0;
}
'''

STATE = '''tapir-repository-download 1
source ENZYME-APD/tapir-archicad-automation/builtin-scripts
exclude .*\\.zip
etag W/"9e1c"
folder 4b825dc642cb6eb9a060e54bf8d69288fbee4904 builtin-scripts/aclib
folder 0000000000000000000000000000000000000abc builtin-scripts/aclib/inner
file 1111111111111111111111111111111111111111 120 builtin-scripts/My Script.py
file 2222222222222222222222222222222222222222 64 builtin-scripts/aclib/inner/helper.py
'''


def FindCompiler ():
    for name in ('c++', 'g++', 'clang++'):
        path = shutil.which (name)
        if path:
            return path
    return None


@unittest.skipIf (FindCompiler () is None, 'no C++ compiler')
class RepositoryDownloadStateTest (unittest.TestCase):

    @classmethod
    def setUpClass (cls):
        cls.tempDir = tempfile.TemporaryDirectory ()
        driver = pathlib.Path (cls.tempDir.name) / 'driver.cpp'
        driver.write_text (DRIVER, encoding = 'utf-8')
        cls.binary = pathlib.Path (cls.tempDir.name) / 'state'
        subprocess.run ([FindCompiler (), '-std=c++17', '-O1', '-Wall', '-Wextra', '-Werror', '-I', str (SOURCES),
                         str (driver), str (SOURCES / 'RepositoryDownloadState.cpp'), '-o', str (cls.binary)], check = True)

    @classmethod
    def tearDownClass (cls):
        cls.tempDir.cleanup ()

    def run_driver (self, commands):
        result = subprocess.run ([str (self.binary)], input = commands.encode ('utf-8'), stdout = subprocess.PIPE, check = True)
        return result.stdout.decode ('utf-8').split ('---\n')[:-1]

    def read (self, text):
        [output] = self.run_driver ('read\n' + text + 'end\n')
        return output

    def test_a_state_reads_back_as_it_was_written (self):
        self.assertEqual (self.read (STATE), STATE)

    def test_paths_with_spaces_and_an_empty_etag_and_pattern_are_kept (self):
        text = ('tapir-repository-download 1\nsource o/r/\nexclude \netag \n'
                'file abc 0 a b/c d.py\n')
        self.assertEqual (self.read (text), text)

    def test_anything_else_is_no_state (self):
        broken = [
            '',
            'tapir-repository-download 2\nsource s\nexclude \netag \n',
            'tapir-repository-download 1\nexclude \netag \n',                       # no source
            'tapir-repository-download 1\nsource s\nexclude \n',                    # no etag
            STATE + 'file XYZ 1 a.py\n',                                              # not a sha
            STATE + 'file abc -1 a.py\n',                                             # not a size
            STATE + 'file abc 1 \n',                                                  # no path
            STATE + 'file 1111111111111111111111111111111111111111 1 builtin-scripts/My Script.py\n',  # twice
            STATE + 'folder abc\n',
            STATE + 'something else\n',
            STATE + '\n',
            STATE.replace ('\n', '\r\n'),
        ]
        for text in broken:
            with self.subTest (text = text):
                self.assertEqual (self.read (text), 'invalid\n')

    def test_a_file_no_longer_on_disk_is_forgotten_with_its_folders_and_the_etag (self):
        [_, forgotten] = self.run_driver ('read\n' + STATE + 'end\nforget builtin-scripts/aclib/inner/helper.py\n')
        self.assertEqual (forgotten, '''tapir-repository-download 1
source ENZYME-APD/tapir-archicad-automation/builtin-scripts
exclude .*\\.zip
etag 
file 1111111111111111111111111111111111111111 120 builtin-scripts/My Script.py
''')

    def test_a_file_at_the_top_keeps_the_subfolders (self):
        [_, forgotten] = self.run_driver ('read\n' + STATE + 'end\nforget builtin-scripts/My Script.py\n')
        self.assertIn ('folder 4b825dc642cb6eb9a060e54bf8d69288fbee4904 builtin-scripts/aclib\n', forgotten)
        self.assertIn ('etag \n', forgotten)
        self.assertNotIn ('My Script.py', forgotten)

    def test_below_means_inside_the_folder (self):
        cases = [('a/b/c', 'a/b', '1'), ('a/b/c', 'a', '1'), ('a/bc', 'a/b', '0'), ('a/b', 'a/b', '0'), ('a', 'a/b', '0')]
        outputs = self.run_driver (''.join (f'below {path} {folder}\n' for path, folder, _ in cases))
        self.assertEqual (outputs, [expected + '\n' for _, _, expected in cases])


if __name__ == '__main__':
    unittest.main ()
