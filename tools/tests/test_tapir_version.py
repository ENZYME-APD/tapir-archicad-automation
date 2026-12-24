"""Tests of archicad-addon/Sources/TapirVersion.cpp and OwnVersion.cpp: how the Add-On compares releases and betas, and
the version a build has. The Tapir Installer must order versions the same way, so both are checked with the same list.

The files are standard C++ with no Archicad header: these tests compile them with the C++ compiler of the machine
(skipped when there is none).

    python -m unittest discover tools/tests
"""

import pathlib
import shutil
import subprocess
import sys
import tempfile
import unittest

ADDON = pathlib.Path (__file__).resolve ().parent.parent.parent / 'archicad-addon'
SOURCES = ADDON / 'Sources'
sys.path.insert (0, str (ADDON / 'Installer'))

import tapir_installer

# Every version is newer than those before it.
ASCENDING = ['1.5.9', '1.5.10-beta.9', '1.5.10-beta.10', '1.5.10', '1.6.0-beta.8', '1.6.0', '1.10.0', '2.0.0-beta.11000', '2.0.0']

DRIVER = r'''
#include "TapirVersion.hpp"
#include <iostream>

int main ()
{
    std::string version, reference;
    while (std::cin >> version >> reference) {
        std::cout << IsNewerTapirVersion (version, reference == "-" ? "" : reference) << IsBetaTapirVersion (version) << "\n";
    }
    return 0;
}
'''

OWN_VERSION_DRIVER = '#include "OwnVersion.hpp"\n#include <iostream>\nint main () { std::cout << OwnTapirVersion (); }\n'


def FindCompiler ():
    for name in ('c++', 'g++', 'clang++'):
        path = shutil.which (name)
        if path:
            return path
    return None


def Build (folder: pathlib.Path, driver: str, source: str) -> pathlib.Path:
    (folder / 'driver.cpp').write_text (driver, encoding = 'utf-8')
    binary = folder / 'driver'
    subprocess.run ([FindCompiler (), '-std=c++17', '-Wall', '-I', str (folder), '-I', str (SOURCES), str (folder / 'driver.cpp'),
        str (SOURCES / source), '-o', str (binary)], check = True)
    return binary


@unittest.skipIf (FindCompiler () is None, 'no C++ compiler')
class TapirVersionTest (unittest.TestCase):

    def setUp (self):
        temporaryFolder = tempfile.TemporaryDirectory ()
        self.addCleanup (temporaryFolder.cleanup)
        self.folder = pathlib.Path (temporaryFolder.name)

    def Compare (self, pairs):
        # (is the first newer than the second, is the first a beta) of each pair
        lines = ''.join ('{0} {1}\n'.format (*pair) for pair in pairs)
        output = subprocess.run ([str (Build (self.folder, DRIVER, 'TapirVersion.cpp'))], input = lines, check = True,
            capture_output = True, text = True).stdout.split ()
        return [(line[0] == '1', line[1] == '1') for line in output]

    def testOrderIsTheInstallersToo (self):
        pairs = [(version, reference) for version in ASCENDING for reference in ASCENDING]
        for (version, reference), (isNewer, isBeta) in zip (pairs, self.Compare (pairs)):
            with self.subTest (version = version, reference = reference):
                self.assertEqual (isNewer, ASCENDING.index (version) > ASCENDING.index (reference))
                self.assertEqual (tapir_installer.IsUpdateAvailable (reference, version), isNewer)
                self.assertEqual (isBeta, 'beta' in version)

    def testUnusualVersions (self):
        self.assertEqual (self.Compare ([('v1.7.0', '1.6.0'), ('v1.7.0-beta.3', '1.7.0-beta.2'), ('latest', '1.0.0'),
            ('latest', '-'), ('1.0.0', '-'), ('1.7.0-beta.', '1.7.0')]),
            [(True, False), (True, True), (False, False), (False, False), (True, False), (False, False)])

    def testOwnVersion (self):
        (self.folder / 'AddOnVersion.hpp').write_text ('#define ADDON_VERSION "3.1.1"\n')
        # The quoted includes of OwnVersion.cpp look in its own folder first, so it is compiled from a copy.
        for name in ('OwnVersion.cpp', 'OwnVersion.hpp'):
            shutil.copy (SOURCES / name, self.folder / name)
        for betaBuild, expected in (('', '3.1.1'), ('10962', '3.1.1-beta.10962')):
            with self.subTest (betaBuild):
                (self.folder / 'AddOnBuildCommit.hpp').write_text ('#define ADDON_BETA_BUILD "{0}"\n'.format (betaBuild))
                binary = Build (self.folder, OWN_VERSION_DRIVER, self.folder / 'OwnVersion.cpp')
                self.assertEqual (subprocess.run ([str (binary)], check = True, capture_output = True, text = True).stdout, expected)


if __name__ == '__main__':
    unittest.main ()
