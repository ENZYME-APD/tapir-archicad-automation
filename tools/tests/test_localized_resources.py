"""Tests of the add-on's languages (#4400): every archicad-addon/Sources/R<code>/AddOn.grc but RINT is a translation of
RINT/AddOn.grc, compiled into a resource module of its own (Tools/CompileResources.py, CompileLanguageModules). The
code reads a text by its resource ID and its position in the list, and Printf fills the placeholders in their order,
so a translation has the same resources, in each 'STR#' the same number of entries, each with the placeholders of the
English one in the same order, and in each dialog ('GDLG', 'DLGH') the same items, each dialog item of the same type
(Button, PopupControl, ...): a change to RINT's layout that a translation does not copy fails here.

    python -m unittest discover tools/tests
"""

import pathlib
import re
import unittest

ROOT = pathlib.Path (__file__).resolve ().parent.parent.parent
SOURCES = ROOT / 'archicad-addon' / 'Sources'
LANGUAGE_FOLDER = re.compile (r'^R([A-Z]{3})$')
HEADER = re.compile (r"^'(STR#|GDLG|DLGH)'\s+(\w+)")
ENTRY = re.compile (r'^\s*(?:/\*\s*\[\s*\d+\]\s*\*/\s*)?"((?:[^"\\]|\\.)*)"')
DIALOG_ITEM = re.compile (r'^\s*/\*\s*\[\s*\d+\]\s*\*/\s*(\w+)')
HELP_ITEM = re.compile (r'^\s*\d+\s+"')
PLACEHOLDER = re.compile (r'%%|%[-+ #0]*\d*(?:\.\d+)?(?:l|ll|h)?[sdTuxXfgcp]')


def ReadResources (grcPath: pathlib.Path) -> dict:
    """{(type, id): what is compared}: a 'STR#' its entries' placeholders, a 'GDLG' its items' types, a 'DLGH' its
    items."""
    resources = {}
    current = None
    for line in grcPath.read_text (encoding = 'utf-8').splitlines ():
        header = HEADER.match (line)
        if header:
            current = (header.group (1), header.group (2))
            assert current not in resources, f'{grcPath}: {current} twice'
            resources[current] = []
            continue
        if current is None:
            continue
        if line.startswith ('}'):
            current = None
            continue
        kind = current[0]
        if kind == 'STR#':
            entry = ENTRY.match (line)
            if entry:
                resources[current].append (tuple (PLACEHOLDER.findall (entry.group (1))))
        elif kind == 'GDLG' and DIALOG_ITEM.match (line):
            resources[current].append (DIALOG_ITEM.match (line).group (1))
        elif kind == 'DLGH' and HELP_ITEM.match (line):
            resources[current].append ('item')
    return resources


def LanguageFolders ():
    return [folder for folder in sorted (SOURCES.iterdir ())
            if folder.is_dir () and LANGUAGE_FOLDER.match (folder.name) and folder.name not in ('RINT', 'RFIX')
            and (folder / 'AddOn.grc').exists ()]


class LocalizedResourcesTest (unittest.TestCase):

    def test_english_resources_are_read (self):
        english = ReadResources (SOURCES / 'RINT' / 'AddOn.grc')
        self.assertTrue (any (kind == 'STR#' and entries for (kind, _), entries in english.items ()))
        self.assertTrue (any (kind == 'GDLG' and entries for (kind, _), entries in english.items ()))

    def test_every_language_matches_english (self):
        english = ReadResources (SOURCES / 'RINT' / 'AddOn.grc')
        for folder in LanguageFolders ():
            with self.subTest (language = folder.name):
                translated = ReadResources (folder / 'AddOn.grc')
                self.assertEqual (sorted (translated), sorted (english), 'not the resources of RINT/AddOn.grc')
                for key, entries in english.items ():
                    other = translated[key]
                    self.assertEqual (len (other), len (entries), f'{key}: not the number of entries of RINT')
                    if key[0] == 'STR#':
                        for index, (want, got) in enumerate (zip (entries, other), start = 1):
                            self.assertEqual (got, want, f'{key} [{index}]: not the placeholders of RINT')
                    elif key[0] == 'GDLG':
                        for index, (want, got) in enumerate (zip (entries, other), start = 1):
                            self.assertEqual (got, want, f'{key} [{index}]: not the item type of RINT')

    def test_parser_finds_a_changed_placeholder (self):
        import tempfile
        with tempfile.TemporaryDirectory () as folder:
            path = pathlib.Path (folder) / 'AddOn.grc'
            path.write_text ("'STR#' ID_X \"x\" {\n/* [  1] */ \"%d of %T\"\n}\n", encoding = 'utf-8')
            self.assertEqual (ReadResources (path), {('STR#', 'ID_X'): [('%d', '%T')]})

    def test_parser_reads_dialog_item_types (self):
        import tempfile
        with tempfile.TemporaryDirectory () as folder:
            path = pathlib.Path (folder) / 'AddOn.grc'
            path.write_text ("'GDLG' ID_D Modal 0 0 10 10 \"d\" {\n/* [  1] */ Button 1 1 2 2 LargePlain \"OK\"\n"
                             "/* [  2] */ PopupControl 1 1 2 2 80 3\n}\n", encoding = 'utf-8')
            self.assertEqual (ReadResources (path), {('GDLG', 'ID_D'): ['Button', 'PopupControl']})


if __name__ == '__main__':
    unittest.main ()
