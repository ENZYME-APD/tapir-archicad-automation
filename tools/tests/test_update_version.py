"""Tests of tools/update_version.py; no Archicad, and nothing outside temporary files is written.

The release bumps the version by rewriting four files from tools/package_info.json. A file whose
shape changes - a reformatted csproj, a renamed define - stops matching, and the first sign of it is
a release that stops half way. These pin the rules and the invariant they serve: every place the
version lives carries the same one.

The rules come from update_version.ReplaceRules, not from a copy here, so editing a rule in the
script means these tests check the edited one.

    python -m unittest discover tools/tests
"""

import json
import os
import pathlib
import re
import subprocess
import sys
import tempfile
import unittest

TOOLS = pathlib.Path (__file__).resolve ().parent.parent
REPO_ROOT = TOOLS.parent
sys.path.insert (0, str (TOOLS))

import update_version  # noqa: E402

# How to read the version back out of each file: an invariant of its own, not the rewrite rule, so
# it is written here on purpose. Its keys must be exactly the files the rules rewrite.
READ_BACK = {
    'archicad-addon/Sources/AddOnVersion.hpp': r'#define ADDON_VERSION "([^"]*)"',
    'grasshopper-plugin/TapirGrasshopperPlugin/TapirGrasshopperPlugin.csproj': r'<Version>([^<]*)</Version>',
    'grasshopper-plugin/TapirGrasshopperPlugin/TapirGrasshopperPluginInfo.cs': r'AssemblyVersion\s*=>\s*"([^"]*)"',
    'grasshopper-plugin/YakPackage/manifest.yml': r'version:\s*([0-9.]+)',
}


def Rules (version = '9.9.9'):
    return update_version.ReplaceRules (str (REPO_ROOT), version)


def RelativePath (rule):
    return os.path.relpath (rule['filePath'], str (REPO_ROOT)).replace (os.sep, '/')


class RepositoryVersionTest (unittest.TestCase):
    """The state the release depends on, on every checkout - not only on release day."""

    def test_the_read_back_table_covers_exactly_the_rewritten_files (self):
        # A new place the version lives has to be read back too, or it can drift unobserved.
        self.assertEqual (sorted (READ_BACK), sorted (RelativePath (rule) for rule in Rules ()))

    def test_every_file_the_release_rewrites_is_where_it_expects_it (self):
        for rule in Rules ():
            self.assertTrue (os.path.exists (rule['filePath']), RelativePath (rule))

    def test_every_rule_matches_its_file_exactly_once (self):
        # ReplaceRegexInFile refuses to write unless there is exactly one match, so a rule that
        # stops matching - or starts matching twice - fails the release, not the build.
        for rule in Rules ():
            text = pathlib.Path (rule['filePath']).read_text (encoding = 'utf-8')
            self.assertEqual (len (re.findall (rule['oldRegex'], text)), 1, RelativePath (rule))

    def test_every_rule_writes_the_new_version (self):
        # Applied to the real file, each rule leaves the new version where the read-back looks for
        # it. (A file holds other dotted numbers - an SDK version, a package version - so the check
        # is the targeted field, not every version-shaped string in the file.)
        for rule in Rules ('9.9.9'):
            text = pathlib.Path (rule['filePath']).read_text (encoding = 'utf-8')
            rewritten = re.sub (rule['oldRegex'], rule['newRegex'], text)
            readBack = READ_BACK[RelativePath (rule)]
            self.assertEqual (re.findall (readBack, rewritten), ['9.9.9'], RelativePath (rule))

    def test_all_files_carry_the_version_of_package_info (self):
        version = json.loads ((TOOLS / 'package_info.json').read_text (encoding = 'utf-8'))['version']
        for relativePath, readBack in READ_BACK.items ():
            text = (REPO_ROOT / relativePath).read_text (encoding = 'utf-8')
            self.assertEqual (re.findall (readBack, text), [version], relativePath)


class ReplaceRegexInFileTest (unittest.TestCase):

    def setUp (self):
        self.directory = tempfile.TemporaryDirectory ()
        self.path = pathlib.Path (self.directory.name) / 'file.txt'

    def tearDown (self):
        self.directory.cleanup ()

    def write (self, text):
        self.path.write_text (text, encoding = 'utf-8')
        return text

    def read (self):
        return self.path.read_text (encoding = 'utf-8')

    def test_one_match_is_replaced (self):
        self.write ('version = 1.2.3\n')
        self.assertTrue (update_version.ReplaceRegexInFile (str (self.path), r'1\.2\.3', '2.0.0'))
        self.assertEqual (self.read (), 'version = 2.0.0\n')

    def test_no_match_is_refused_and_the_file_is_untouched (self):
        original = self.write ('version = 9.9.9\n')
        self.assertFalse (update_version.ReplaceRegexInFile (str (self.path), r'1\.2\.3', '2.0.0'))
        self.assertEqual (self.read (), original)

    def test_two_matches_are_refused_and_the_file_is_untouched (self):
        # Twice would mean the rule is too loose to say which occurrence is the version.
        original = self.write ('1.2.3 and 1.2.3\n')
        self.assertFalse (update_version.ReplaceRegexInFile (str (self.path), r'1\.2\.3', '2.0.0'))
        self.assertEqual (self.read (), original)

    def test_only_the_match_changes (self):
        self.write ('before version = 1.2.3 after\nsecond line\n')
        self.assertTrue (update_version.ReplaceRegexInFile (str (self.path), r'1\.2\.3', '2.0.0'))
        self.assertEqual (self.read (), 'before version = 2.0.0 after\nsecond line\n')


def Registrations (*commands):
    """AddOnMain.cpp's registrations, as written there: (class, version) pairs."""
    return ''.join ('        err |= RegisterCommand<{}> (\n            elementCommands, "{}",\n            "Does it."\n        );\n'.format (c, v)
                    for c, v in commands)


class IntroducedVersionTest (unittest.TestCase):
    """The version a release gives the commands it is the first to contain."""

    def test_a_minor_release_renames_the_skipped_version (self):
        # main carried 2.1.1; the first release of the month ships it as 2.2.0.
        previous = Registrations (('Old', '2.1.0'))
        source = Registrations (('Old', '2.1.0'), ('New', '2.1.1'))
        result, changed = update_version.SetIntroducedVersions (source, previous, '2.2.0')
        self.assertEqual (result, Registrations (('Old', '2.1.0'), ('New', '2.2.0')))
        self.assertEqual (changed, [('New', '2.1.1')])

    def test_a_command_merged_after_a_skipped_version_gets_the_next_release (self):
        # Written while main carried 2.1.1, merged after 2.1.1 shipped as 2.2.0: the next release,
        # 2.2.1, is the first that contains it.
        previous = Registrations (('Old', '2.1.0'), ('New', '2.2.0'))
        source = Registrations (('Old', '2.1.0'), ('New', '2.2.0'), ('Late', '2.1.1'))
        result, changed = update_version.SetIntroducedVersions (source, previous, '2.2.1')
        self.assertEqual (result, Registrations (('Old', '2.1.0'), ('New', '2.2.0'), ('Late', '2.2.1')))
        self.assertEqual (changed, [('Late', '2.1.1')])

    def test_a_patch_release_with_new_commands_already_right_changes_nothing (self):
        previous = Registrations (('Old', '2.1.0'))
        source = Registrations (('Old', '2.1.0'), ('New', '2.1.1'))
        self.assertEqual (update_version.SetIntroducedVersions (source, previous, '2.1.1'), (source, []))

    def test_commands_of_earlier_releases_keep_their_version (self):
        # Even one registered with a version that never shipped: it shipped in another release, which
        # is a fact of that release (the 0.1.x commands came from the original add-on).
        previous = Registrations (('Ancient', '0.1.0'), ('Old', '1.1.9'))
        source = Registrations (('Ancient', '0.1.0'), ('Old', '1.1.9'))
        self.assertEqual (update_version.SetIntroducedVersions (source, previous, '3.0.0'), (source, []))

    def test_the_registration_forms_of_AddOnMain_are_all_read (self):
        # One registration is written without the space after |= ; all of them must be found.
        source = (REPO_ROOT / 'archicad-addon' / 'Sources' / 'AddOnMain.cpp').read_text (encoding = 'utf-8')
        self.assertEqual (len (update_version.REGISTRATION.findall (source)), source.count ('RegisterCommand<'))

    def test_every_shipped_command_says_a_release_that_exists (self):
        # The data this rule keeps right from now on: a version no release carries is shown as
        # "introduced in" a release that does not exist. Only commands the newest release already
        # contains: a command merged since may still carry a skipped version, which the next release
        # sets. Earlier than 1.0.7, the first release of this repository, are the versions of the
        # original add-on (tlorantfy/archicad-additional-json-commands).
        key = lambda v: tuple (int (part) for part in v.split ('.'))
        git = lambda *args: subprocess.run (['git', '-C', str (REPO_ROOT)] + list (args), capture_output = True,
                                            text = True, encoding = 'utf-8').stdout
        tags = [t for t in git ('tag').split ()
                if re.fullmatch (update_version.VERSION_PATTERN, t)]
        if not tags:
            self.skipTest ('no release tags in this clone')
        newest = max (tags, key = key)
        shipped = git ('show', newest + ':' + update_version.ADDON_MAIN)
        shippedClasses = {m.group (2) for m in update_version.REGISTRATION.finditer (shipped)}
        source = (REPO_ROOT / update_version.ADDON_MAIN).read_text (encoding = 'utf-8')
        unknown = sorted ({'{} {}'.format (m.group (2), m.group (3)) for m in update_version.REGISTRATION.finditer (source)
                           if m.group (2) in shippedClasses and m.group (3) not in tags and key (m.group (3)) >= (1, 0, 7)})
        self.assertEqual (unknown, [], 'shipped commands registered with a version no release carries')


class ImportTest (unittest.TestCase):

    def test_importing_the_module_does_not_run_it (self):
        # It used to end with sys.exit (Main ()), so importing it rewrote the version files.
        self.assertTrue (callable (update_version.Main))
        self.assertFalse (hasattr (update_version, 'version'), 'Main must not have run at import')


if __name__ == '__main__':
    unittest.main ()
