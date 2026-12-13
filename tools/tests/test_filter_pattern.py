"""Tests of archicad-addon/Sources/FilterPattern.cpp: the file filters of Documents/Tapir/config.json (includePattern,
excludePattern, excludeFromDownloadPattern). A pattern that is not a regular expression, such as the wildcard
"*.py", made std::regex throw while the palette listed its scripts, which left the palette unbuilt, or ended Archicad
on the repository download thread. FilterPattern takes it as not set and says why, and throws nothing.

The file is standard C++ with no Archicad header: these tests compile it with the C++ compiler of the machine
(skipped when there is none), as C++14 like the oldest Archicad version Tapir builds for, and drive it through a
small program that reads commands on its standard input.

    python -m unittest discover tools/tests
"""

import pathlib
import shutil
import subprocess
import tempfile
import unittest

SOURCES = pathlib.Path (__file__).resolve ().parent.parent.parent / 'archicad-addon' / 'Sources'

# Each input line is "<pattern>\t<text>"; the program prints "<set> <invalid> <matches>" as 0/1 digits, and
# "error" when the pattern is invalid but has no error text.
DRIVER = r'''
#include "FilterPattern.hpp"
#include <iostream>
#include <string>

int main ()
{
    std::string line;
    while (std::getline (std::cin, line)) {
        const size_t tab = line.find ('\t');
        const FilterPattern filter (line.substr (0, tab));
        const std::string text = tab == std::string::npos ? std::string () : line.substr (tab + 1);
        std::cout << (filter.IsSet () ? 1 : 0) << (filter.IsInvalid () ? 1 : 0) << (filter.Matches (text) ? 1 : 0);
        if (filter.IsInvalid () && filter.Error ().empty ()) {
            std::cout << " error";
        }
        std::cout << "\n";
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


@unittest.skipIf (FindCompiler () is None, 'no C++ compiler')
class FilterPatternTest (unittest.TestCase):

    @classmethod
    def setUpClass (cls):
        cls.tempDir = tempfile.TemporaryDirectory ()
        driver = pathlib.Path (cls.tempDir.name) / 'driver.cpp'
        driver.write_text (DRIVER, encoding = 'utf-8')
        cls.binary = pathlib.Path (cls.tempDir.name) / 'filter'
        subprocess.run ([FindCompiler (), '-std=c++14', '-O1', '-Wall', '-Wextra', '-Werror', '-I', str (SOURCES),
            str (driver), str (SOURCES / 'FilterPattern.cpp'), '-o', str (cls.binary)], check = True)

    @classmethod
    def tearDownClass (cls):
        cls.tempDir.cleanup ()

    def Run (self, pattern: str, text: str = '') -> str:
        return subprocess.run ([str (self.binary)], input = f'{pattern}\t{text}\n', check = True, capture_output = True,
            text = True).stdout.strip ()

    def test_no_pattern_is_not_set_and_matches_nothing (self):
        self.assertEqual (self.Run ('', 'a.py'), '000')

    def test_a_regular_expression_matches_the_whole_text (self):
        self.assertEqual (self.Run (r'.*\.py', 'folder/a.py'), '101')
        self.assertEqual (self.Run (r'.*[.]py', 'folder/a.py'), '101')
        self.assertEqual (self.Run (r'.*\.py', 'folder/a.pyc'), '100', 'the whole text, not a part of it')
        self.assertEqual (self.Run ('a', 'abc'), '100')

    def test_a_wildcard_is_invalid_and_ignored (self):
        for pattern in ['*.py', '*', '?.py', '(unclosed', '[a-', 'a{2,1}', '**']:
            with self.subTest (pattern):
                self.assertEqual (self.Run (pattern, 'a.py'), '010', 'not set, invalid, matches nothing, has an error text')


if __name__ == '__main__':
    unittest.main ()
