"""Checks which values the Property Value Importer (marketplace/property-value-importer)
takes as already the same, without Archicad.

Standard library only (tkinter must be installed, as for the script). Run:
python archicad-addon/Test/test_property_value_importer.py
"""

import importlib.util
import os
import sys
import unittest

REPO_ROOT = os.path.dirname (os.path.dirname (os.path.dirname (os.path.abspath (__file__))))
sys.path.insert (0, os.path.join (REPO_ROOT, 'builtin-scripts'))

_spec = importlib.util.spec_from_file_location (
    'property_value_importer', os.path.join (REPO_ROOT, 'marketplace', 'property-value-importer', 'PropertyValueImporter.py'))
importer = importlib.util.module_from_spec (_spec)
_spec.loader.exec_module (importer)


class TestSameValue (unittest.TestCase):

    def test_text_compares_as_text (self):
        for current, new in (('007', '7'), ('1.0', '1'), ('+5', '5'), ('2,50', '2.5')):
            for value_type in ('String', None):
                with self.subTest (current = current, new = new, value_type = value_type):
                    self.assertFalse (importer.same_value (current, new, value_type))
        self.assertTrue (importer.same_value ('007', ' 007 ', 'String'))

    def test_numbers_compare_as_numbers (self):
        for value_type in ('Real', 'Integer'):
            self.assertTrue (importer.same_value ('2,50', '2.5', value_type))
            self.assertTrue (importer.same_value ('3.0', '3', value_type))
            self.assertFalse (importer.same_value ('2.5', '2.6', value_type))


if __name__ == '__main__':
    unittest.main ()
