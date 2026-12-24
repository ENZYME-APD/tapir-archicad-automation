"""Tests of archicad-addon/Sources/AutomaticUpdateRules.cpp: when Tapir updates itself without being asked
("Update Tapir Automatically" in the Tapir menu).

The file is standard C++ with no Archicad header: these tests compile it with the C++ compiler of the machine
(skipped when there is none) and drive it through a small program that reads one state per line.

    python -m unittest discover tools/tests
"""

import pathlib
import re
import shutil
import subprocess
import tempfile
import unittest

SOURCES = pathlib.Path (__file__).resolve ().parent.parent.parent / 'archicad-addon' / 'Sources'

FIELDS = ('isPublishedBuild', 'isTurnedOn', 'officeAllows', 'looksByItself', 'hasNewerVersion', 'hasInstaller',
    'isPending', 'canReplaceAddOn', 'earlierAttempts')

# A line holds the fields in the order of FIELDS; prints the decision and whether the menu item is ticked.
DRIVER = r'''
#include "AutomaticUpdateRules.hpp"
#include <iostream>

int main ()
{
    AutomaticUpdateState s;
    while (std::cin >> s.isPublishedBuild >> s.isTurnedOn >> s.officeAllows >> s.looksByItself >> s.hasNewerVersion
            >> s.hasInstaller >> s.isPending >> s.canReplaceAddOn >> s.earlierAttempts) {
        switch (DecideAutomaticUpdate (s)) {
            case AutomaticUpdate::Start:              std::cout << "start"; break;
            case AutomaticUpdate::No:                 std::cout << "no"; break;
            case AutomaticUpdate::NeedsAdministrator: std::cout << "administrator"; break;
            case AutomaticUpdate::GaveUp:             std::cout << "gave-up"; break;
        }
        std::cout << (IsAutomaticUpdateEffective (s.isTurnedOn, s.officeAllows, s.looksByItself) ? " ticked" : " unticked") << "\n";
    }
    return 0;
}
'''

READY = dict (isPublishedBuild = 1, isTurnedOn = 1, officeAllows = 1, looksByItself = 1, hasNewerVersion = 1,
    hasInstaller = 1, isPending = 0, canReplaceAddOn = 1, earlierAttempts = 0)


def FindCompiler ():
    for name in ('c++', 'g++', 'clang++'):
        path = shutil.which (name)
        if path:
            return path
    return None


@unittest.skipIf (FindCompiler () is None, 'no C++ compiler')
class AutomaticUpdateRulesTest (unittest.TestCase):

    @classmethod
    def setUpClass (cls):
        cls.tempDir = tempfile.TemporaryDirectory ()
        driver = pathlib.Path (cls.tempDir.name) / 'driver.cpp'
        driver.write_text (DRIVER, encoding = 'utf-8')
        cls.binary = pathlib.Path (cls.tempDir.name) / 'rules'
        subprocess.run ([FindCompiler (), '-std=c++17', '-O1', '-Wall', '-I', str (SOURCES), str (driver),
            str (SOURCES / 'AutomaticUpdateRules.cpp'), '-o', str (cls.binary)], check = True)

    @classmethod
    def tearDownClass (cls):
        cls.tempDir.cleanup ()

    def Decide (self, **changes) -> str:
        state = dict (READY, **changes)
        line = ' '.join (str (state[field]) for field in FIELDS) + '\n'
        return subprocess.run ([str (self.binary)], input = line, check = True, capture_output = True, text = True).stdout.strip ()

    def testStartsWhenANewReleaseCanBeInstalled (self):
        self.assertEqual (self.Decide (), 'start ticked')

    def testNothingToDo (self):
        for change in (dict (isPublishedBuild = 0), dict (hasNewerVersion = 0), dict (hasInstaller = 0), dict (isPending = 1)):
            with self.subTest (change):
                self.assertEqual (self.Decide (**change), 'no ticked')

    def testNotWanted (self):
        for change in (dict (isTurnedOn = 0), dict (officeAllows = 0), dict (looksByItself = 0)):
            with self.subTest (change):
                self.assertEqual (self.Decide (**change), 'no unticked')

    def testNeverPromptsForAnAdministrator (self):
        self.assertEqual (self.Decide (canReplaceAddOn = 0), 'administrator ticked')
        # Turned off, it says nothing about it either.
        self.assertEqual (self.Decide (canReplaceAddOn = 0, isTurnedOn = 0), 'no unticked')

    def testGivesUpAfterThreeAttempts (self):
        self.assertEqual ([self.Decide (earlierAttempts = attempts).split ()[0] for attempts in range (5)],
            ['start', 'start', 'start', 'gave-up', 'gave-up'])


class OptInTest (unittest.TestCase):
    # Tapir updates itself only for a user who turned it on: an update nobody asked for could replace a build they
    # rely on, or spread a bug to everyone.

    def testOffByDefault (self):
        for name in ('Config.hpp', 'Config.cpp'):
            defaults = re.findall (r'\bautoUpdateAddOn = (\w+);', (SOURCES / name).read_text (encoding = 'utf-8'))
            with self.subTest (name):
                self.assertTrue (defaults)
                self.assertEqual (set (defaults), {'false'})


if __name__ == '__main__':
    unittest.main ()
