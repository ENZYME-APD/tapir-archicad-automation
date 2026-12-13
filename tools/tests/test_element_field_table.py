"""The element field table has a table for every Archicad version it should (#3227): the newest
version in archicad-addon/devkits.json always, so a new Archicad never gets an add-on whose
GetElementFields, SetElementFields and GetElementFieldDefinitions answer that they are not available."""

import os
import sys
import unittest

TOOLS = os.path.dirname (os.path.dirname (os.path.abspath (__file__)))
sys.path.insert (0, TOOLS)
import devkits  # noqa: E402
import generate_element_field_table as table  # noqa: E402

TABLE = os.path.join (os.path.dirname (TOOLS), 'archicad-addon', 'Sources', 'ElementFieldTable.cpp')

SAMPLE = '''#if defined (__clang__)
#endif
#if defined (ServerMainVers_2900) && !defined (ServerMainVers_3000)
// Archicad 29, from AC29
#elif defined (ServerMainVers_3000) && !defined (ServerMainVers_3100)
// Archicad 30, from AC30
#else
#endif
'''


class TableVersionsTest (unittest.TestCase):
    def test_reads_the_versions_of_a_generated_table(self):
        self.assertEqual (table.TableVersions (SAMPLE), [29, 30])
        self.assertEqual (table.TableVersions ('#if defined (__clang__)\n'), [])

    def test_update_adds_the_newest_supported_version(self):
        self.assertEqual (table.VersionsToUpdate ([29, 30], [25, 26, 27, 28, 29, 30, 31]), [29, 30, 31])

    def test_update_keeps_a_table_that_has_the_newest_version(self):
        self.assertEqual (table.VersionsToUpdate ([29, 30], [25, 26, 27, 28, 29, 30]), [29, 30])

    def test_update_drops_a_version_no_longer_supported(self):
        self.assertEqual (table.VersionsToUpdate ([29, 30], [30, 31]), [30, 31])

    def test_update_of_no_table_makes_the_newest(self):
        self.assertEqual (table.VersionsToUpdate ([], [29, 30]), [30])


class RepositoryTest (unittest.TestCase):
    def test_the_table_has_the_newest_archicad_version(self):
        with open (TABLE, encoding='utf-8') as f:
            versions = table.TableVersions (f.read ())
        newest = devkits.load ()[-1]['archicad']
        self.assertIn (newest, versions,
                       f'archicad-addon/Sources/ElementFieldTable.cpp has no table for Archicad {newest}, the newest '
                       'version in archicad-addon/devkits.json, so GetElementFields and SetElementFields would not be '
                       'available there. With the DevKit headers in archicad-addon/Build/DevKits, run: python3 '
                       'tools/generate_element_field_table.py --update archicad-addon/Build/DevKits '
                       'archicad-addon/Sources/ElementFieldTable.cpp')


if __name__ == '__main__':
    unittest.main ()
