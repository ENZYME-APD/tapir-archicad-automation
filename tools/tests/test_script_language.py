"""builtin-scripts/utilities/language.py: a script's texts in the language Tapir gives it (#4694)."""

import importlib.util
import os
import unittest
from unittest import mock

ROOT = os.path.dirname (os.path.dirname (os.path.dirname (os.path.abspath (__file__))))
PATH = os.path.join (ROOT, 'builtin-scripts', 'utilities', 'language.py')


def load ():
    """A fresh copy of the module, so the translations of one test do not reach the next."""
    spec = importlib.util.spec_from_file_location ('tapir_script_language', PATH)
    module = importlib.util.module_from_spec (spec)
    spec.loader.exec_module (module)
    return module


class ScriptLanguageTest (unittest.TestCase):
    def test_english_without_tapir (self):
        with mock.patch.dict (os.environ, {}, clear=True):
            language = load ()
            language.add_translations ('FRA', {'Rename': 'Renommer'})
            self.assertEqual (language.tapir_language (), '')
            self.assertEqual (language.language (), 'INT')
            self.assertEqual (language._ ('Rename'), 'Rename')

    def test_language_of_tapir (self):
        with mock.patch.dict (os.environ, {'TAPIR_LANGUAGE': 'fra'}):
            language = load ()
            language.add_translations ('FRA', {'Rename': 'Renommer', '{count} views': '{count} vues'})
            self.assertEqual (language.language (), 'FRA')
            self.assertEqual (language._ ('Rename'), 'Renommer')
            self.assertEqual (language._ ('{count} views', count=3), '3 vues')
            self.assertEqual (language._ ('Not translated'), 'Not translated')

    def test_english_code_of_tapir (self):
        with mock.patch.dict (os.environ, {'TAPIR_LANGUAGE': 'INT'}):
            language = load ()
            language.add_translations ('FRA', {'Rename': 'Renommer'})
            self.assertEqual (language._ ('Rename'), 'Rename')

    def test_set_language_and_alias (self):
        with mock.patch.dict (os.environ, {'TAPIR_LANGUAGE': 'FRA'}):
            language = load ()
            language.add_translations ('GER', {'Rename': 'Umbenennen'})
            language.set_language ('AUT')
            self.assertEqual (language.language (), 'GER')
            self.assertEqual (language._ ('Rename'), 'Umbenennen')
            language.set_language (None)
            self.assertEqual (language.language (), 'FRA')
            language.set_language ('not a code')
            self.assertEqual (language.language (), 'INT')

    def test_wrong_placeholders_fall_back_to_english (self):
        with mock.patch.dict (os.environ, {'TAPIR_LANGUAGE': 'FRA'}):
            language = load ()
            language.add_translations ('FRA', {'{count} views': '{nombre} vues', '{a} and {b}': '{a} et {b} {{x}}'})
            self.assertEqual (language._ ('{count} views', count=2), '2 views')
            self.assertEqual (language._ ('{a} and {b}', a=1, b=2), '1 et 2 {x}')
            self.assertEqual (language.check_translations (), ['FRA: {count} views'])


if __name__ == '__main__':
    unittest.main ()
