"""Tests of tools/release_notes.py: the "What's new" and "Fixed" lines it collects from the
Release-highlight:, Release-note: and Release-fix: trailers of the commits between two releases (from every paragraph of trailers), and the first sentence of a new command.

    python -m unittest discover tools/tests
"""

import json
import os
import pathlib
import subprocess
import sys
import tempfile
import unittest

ROOT = pathlib.Path (__file__).resolve ().parent.parent.parent
sys.path.insert (0, str (ROOT / 'tools'))

import release_notes  # noqa: E402


def git (*args, cwd):
    subprocess.run (['git', '-c', 'user.name=t', '-c', 'user.email=t@t'] + list (args), cwd=cwd, check=True,
                    capture_output=True, text=True)


class ReleaseNoteTrailers (unittest.TestCase):

    def setUp (self):
        self.folder = tempfile.TemporaryDirectory ()
        self.addCleanup (self.folder.cleanup)
        self.cwd = os.getcwd ()
        self.addCleanup (os.chdir, self.cwd)
        root = self.folder.name
        git ('init', '-q', '-b', 'main', cwd=root)
        git ('commit', '-q', '--allow-empty', '-m', 'Start', cwd=root)
        git ('tag', 'v1', cwd=root)

        def commit (message):
            git ('commit', '-q', '--allow-empty', '-m', message, cwd=root)

        commit ('CI: faster builds\n\nCo-Authored-By: Someone <s@example.com>')
        commit ('Palette: a Script Manager\n\nRelease-note: The palette has a Script Manager: add, update and remove\n'
                '  scripts from one window.\nCo-Authored-By: Someone <s@example.com>')
        git ('checkout', '-q', '-b', 'side', cwd=root)
        commit ('Website: a page\n\nRelease-note: none')
        commit ('GetModelSummary\n\nRelease-note: GetModelSummary counts the elements of a project in one small answer.')
        git ('checkout', '-q', 'main', cwd=root)
        git ('merge', '-q', '--no-ff', '-m', 'Merge pull request #2 from side\n\nRelease-note: from the merge commit', 'side', cwd=root)
        commit ('Again\n\nRelease-note: GetModelSummary counts the elements of a project in one small answer.')
        os.chdir (root)

    def test_notes_are_collected_oldest_first_once_without_none (self):
        self.assertEqual (release_notes.ReleaseNotesBetween ('v1', 'HEAD'), ([], [
            'The palette has a Script Manager: add, update and remove scripts from one window.',
            'GetModelSummary counts the elements of a project in one small answer.',
        ], []))

    def test_a_highlight_in_a_merge_commit_is_read (self):
        root = self.folder.name
        git ('checkout', '-q', '-b', 'other', cwd=root)
        git ('commit', '-q', '--allow-empty', '-m', 'Work', cwd=root)
        git ('checkout', '-q', 'main', cwd=root)
        git ('merge', '-q', '--no-ff', '-m', 'Merge pull request #3 from other\n\nScript Manager\n\n'
             'Release-highlight: Install scripts from the new Script Manager.\nRelease-note: not from a merge', 'other', cwd=root)
        highlights, notes, _ = release_notes.ReleaseNotesBetween ('v1', 'HEAD')
        self.assertEqual (highlights, ['Install scripts from the new Script Manager.'])
        self.assertNotIn ('not from a merge', notes)

    def test_the_next_release_as_data (self):
        root = self.folder.name
        git ('commit', '-q', '--allow-empty', '-m', 'Big\n\nRelease-highlight: Run scripts from the new Script Manager.', cwd=root)
        git ('commit', '-q', '--allow-empty', '-m', 'GH\n\nRelease-note: Grasshopper: a Slabs component.', cwd=root)
        git ('commit', '-q', '--allow-empty', '-m', 'Fix\n\nRelease-fix: CreateSlabs keeps its holes.', cwd=root)
        data = release_notes.NextRelease ('v1', 'HEAD')
        self.assertEqual (data['since'], 'v1')
        self.assertEqual ([g['key'] for g in data['groups']], ['archicad', 'grasshopper', 'commands'])
        self.assertEqual (data['groups'][0]['lines'][0], {'text': 'Run scripts from the new Script Manager.', 'highlight': True})
        self.assertEqual (data['fixes'], ['CreateSlabs keeps its holes.'])
        # Under the Grasshopper heading its lines say no "Grasshopper:" of their own.
        self.assertEqual (data['groups'][1]['lines'], [{'text': 'A Slabs component.', 'highlight': False}])
        self.assertIn ('**Grasshopper**\n- A Slabs component.', release_notes.Summary ('v1', 'HEAD', '9.9.9', None))
        self.assertRegex (data['date'], r'^\d{4}-\d{2}-\d{2}$')

    def test_the_next_release_names_its_version (self):
        root = self.folder.name
        self.assertIsNone (release_notes.NextRelease ('v1', 'HEAD')['next'])  # no tools/package_info.json
        os.makedirs (os.path.join (root, 'tools'), exist_ok=True)
        with open (os.path.join (root, 'tools', 'package_info.json'), 'w') as file:
            file.write ('{"version" : "2.2.1"}')
        git ('add', '-A', cwd=root)
        git ('commit', '-q', '-m', 'Version\n\nRelease-fix: CreateSlabs keeps its holes.', cwd=root)
        self.assertEqual (release_notes.NextRelease ('v1', 'HEAD')['next'], {'version': '2.2.1', 'kind': 'patch'})

    def test_a_later_commit_withdraws_a_wrong_line (self):
        root = self.folder.name
        git ('commit', '-q', '--allow-empty', '-m', 'Fix\n\nRelease-fix: CreateLabels makes labels on a hidden layer.\n'
             'Release-note: A wrong second line.', cwd=root)
        wrong = subprocess.run (['git', 'rev-parse', 'HEAD'], cwd=root, check=True, capture_output=True, text=True).stdout.strip ()
        git ('commit', '-q', '--allow-empty', '-m', 'Release note\n\nRelease-withdraw: ' + wrong[:9].upper () + '\n'
             'Release-fix: CreateLabels no longer fails when the label tool sits on a deleted layer.', cwd=root)
        highlights, notes, fixes = release_notes.ReleaseNotesBetween ('v1', 'HEAD')
        self.assertEqual (fixes, ['CreateLabels no longer fails when the label tool sits on a deleted layer.'])
        self.assertNotIn ('A wrong second line.', notes)
        self.assertIn ('GetModelSummary counts the elements of a project in one small answer.', notes)

    def test_a_withdrawal_that_is_not_a_commit_hash_takes_nothing_back (self):
        root = self.folder.name
        git ('commit', '-q', '--allow-empty', '-m', 'Oops\n\nRelease-withdraw: the line above\nRelease-withdraw: abc', cwd=root)
        self.assertEqual (len (release_notes.ReleaseNotesBetween ('v1', 'HEAD')[1]), 2)

    def test_no_notes_between_the_same_refs (self):
        self.assertEqual (release_notes.ReleaseNotesBetween ('HEAD', 'HEAD'), ([], [], []))

    def test_highlights_come_first_and_at_most_ten_lines_are_shown (self):
        root = self.folder.name
        git ('commit', '-q', '--allow-empty', '-m', 'Big\n\nRelease-highlight: Run scripts from the new Script Manager.', cwd=root)
        for n in range (11):
            git ('commit', '-q', '--allow-empty', '-m', 'Small {0}\n\nRelease-note: Small fix {0}.'.format (n), cwd=root)
        notes = release_notes.Summary ('v1', 'HEAD', '9.9.9', None)
        shown = [line for line in notes.split ('<details>')[0].splitlines () if line.startswith ('- ')]
        self.assertEqual (len (shown), 10)
        self.assertIn ('**In Archicad**\n- **Run scripts from the new Script Manager.**', notes)
        self.assertIn ('<details><summary>And 4 more changes</summary>', notes)
        self.assertIn ('[Every change since v1](', notes)

    def test_notes_are_grouped_by_what_the_user_works_with (self):
        self.assertEqual (release_notes.Classify ('Grasshopper: new Walls component.'), 'grasshopper')
        self.assertEqual (release_notes.Classify ('The palette runs several scripts at once.'), 'archicad')
        self.assertEqual (release_notes.Classify ('21 new built-in scripts, such as Room Finishes.'), 'scripts')
        self.assertEqual (release_notes.Classify ('GetModelSummary counts the elements of a project.'), 'commands')
        self.assertEqual (release_notes.Classify ('CreateWindows places a window in a wall.'), 'commands')
        self.assertEqual (release_notes.Classify ('GetComponentsOfElements returns the components of a composite.'), 'commands')
        self.assertEqual (release_notes.Classify ('OpenSettingsDialog opens the settings dialog of a tool.'), 'commands')
        self.assertEqual (release_notes.Classify ('Tapir menu: choose how often Tapir checks for updates.'), 'archicad')
        root = self.folder.name
        git ('commit', '-q', '--allow-empty', '-m', 'GH\n\nRelease-note: Grasshopper: a Slabs component.', cwd=root)
        notes = release_notes.Summary ('v1', 'HEAD', '9.9.9', None)
        self.assertLess (notes.index ('**In Archicad**'), notes.index ('**Grasshopper**'))
        self.assertLess (notes.index ('**Grasshopper**'), notes.index ('**For scripts and AI assistants**'))

    def test_fixes_get_their_own_section_of_at_most_three_lines (self):
        root = self.folder.name
        for n in range (5):
            git ('commit', '-q', '--allow-empty', '-m', 'Fix {0}\n\nRelease-fix: CreateSlabs works again {0}.'.format (n), cwd=root)
        self.assertEqual (len (release_notes.ReleaseNotesBetween ('v1', 'HEAD')[2]), 5)
        notes = release_notes.Summary ('v1', 'HEAD', '9.9.9', None)
        fixed = notes.split ('## Fixed\n\n')[1].split ('\n\n')[0].splitlines ()
        self.assertEqual (fixed, ['- CreateSlabs works again {}.'.format (n) for n in range (3)])
        self.assertIn ('<details><summary>And 2 more fixes</summary>', notes)
        self.assertLess (notes.index ("## What's new"), notes.index ('## Fixed'))


class NextRelease (unittest.TestCase):

    def test_the_next_version_by_kind (self):
        self.assertEqual (release_notes.NextVersion ('2.2.1', 'patch'), '2.2.1')
        self.assertEqual (release_notes.NextVersion ('2.2.1', 'minor'), '2.3.0')
        self.assertEqual (release_notes.NextVersion ('2.2.1', 'major'), '3.0.0')
        self.assertEqual (release_notes.NextVersion ('2.3.0', 'minor'), '2.3.0')  # set by hand
        self.assertEqual (release_notes.NextVersion ('3.0.0', 'major'), '3.0.0')

    def test_the_next_monday (self):
        import datetime
        utc = datetime.timezone.utc
        self.assertEqual (release_notes.NextMonday (datetime.datetime (2026, 12, 6, 12, tzinfo=utc)), '2026-12-07')  # Sunday
        self.assertEqual (release_notes.NextMonday (datetime.datetime (2026, 12, 7, 3, tzinfo=utc)), '2026-12-07')   # Monday morning
        self.assertEqual (release_notes.NextMonday (datetime.datetime (2026, 12, 7, 4, 46, tzinfo=utc)), '2026-12-07')  # just before it
        self.assertEqual (release_notes.NextMonday (datetime.datetime (2026, 12, 7, 4, 47, tzinfo=utc)), '2026-12-14')  # its scheduled time
        self.assertEqual (release_notes.NextMonday (datetime.datetime (2026, 12, 7, 7, tzinfo=utc)), '2026-12-14')   # after the release


class CleanNote (unittest.TestCase):

    def test_no_links_mentions_or_html_reach_the_public_notes (self):
        self.assertEqual (release_notes.CleanNote ('Thanks @someone, see [the docs](https://x.example/a) or https://evil.example <img src=x>'),
                          'Thanks someone, see the docs or img src=x')

    def test_a_long_note_keeps_its_first_sentence (self):
        note = 'GetModelSummary counts elements in one answer. ' + 'More detail. ' * 30
        self.assertEqual (release_notes.CleanNote (note), 'GetModelSummary counts elements in one answer.')


class FirstSentence (unittest.TestCase):

    def test_the_first_sentence_on_one_line (self):
        self.assertEqual (release_notes.FirstSentence ('Returns the\n  rows. Each row is a list.'), 'Returns the rows.')
        self.assertEqual (release_notes.FirstSentence ('No full stop'), 'No full stop')
        self.assertEqual (release_notes.FirstSentence ('Uses e.g. a value. Then more.'), 'Uses e.g.')


class ReleaseType (unittest.TestCase):
    """minor when a release adds a command, a Grasshopper component or a marketplace script."""

    def setUp (self):
        self.folder = tempfile.TemporaryDirectory ()
        self.addCleanup (self.folder.cleanup)
        self.addCleanup (os.chdir, os.getcwd ())
        self.root = pathlib.Path (self.folder.name)
        git ('init', '-q', '-b', 'main', cwd=self.root)
        self.write (release_notes.REGISTRATIONS, '        err |= RegisterCommand<GetAddOnVersionCommand> (\n')
        self.write (release_notes.COMPONENTS_FOLDER + '/Project/GetAddOnVersionComponent.cs', '')
        self.write ('marketplace/old-script/listing.json', '{"name": "Old script"}')
        self.write (release_notes.COMPONENTS_FOLDER + '/Project/GetProjectInfoComponent.cs',
                    '    public override Guid ComponentGuid =>\n        new Guid("11111111-2222-3333-4444-555555555555");\n')
        self.writeDocs ({'type': 'object', 'properties': {'name': {'type': 'string'}, 'scope': {
            'type': 'object', 'properties': {'story': {'type': 'integer'}}}}, 'additionalProperties': False},
            {'type': 'object', 'properties': {'version': {'type': 'string'}, 'build': {'type': 'integer'}}})
        self.commit ('Release 1')
        git ('tag', 'v1', cwd=self.root)
        os.chdir (self.root)

    def writeDocs (self, inputSchema, outputSchema, folder='docs/archicad-addon'):
        commands = [{'name': 'Application Commands', 'commands': [
            {'name': 'GetAddOnVersion', 'inputScheme': inputSchema, 'outputScheme': outputSchema}]}]
        self.write (folder + '/command_definitions.js', 'var gCommands = ' + json.dumps (commands) + ';')
        self.write (folder + '/common_schema_definitions.js', 'var gSchemaDefinitions = {};')

    def write (self, path, text):
        file = self.root / path
        file.parent.mkdir (parents=True, exist_ok=True)
        file.write_text (text)

    def commit (self, message):
        git ('add', '-A', cwd=self.root)
        git ('commit', '-q', '--allow-empty', '-m', message, cwd=self.root)

    def test_removing_real_title_or_description_fields_is_major (self):
        self.writeDocs ({'properties': {'title': {'type': 'string'}}}, {'$ref': '#/Result'})
        self.write ('docs/archicad-addon/common_schema_definitions.js',
                    'var gSchemaDefinitions = {"Result":{"properties":{"description":{"type":"string"}}}};')
        self.commit ('Add fields')
        self.writeDocs ({}, {})
        self.commit ('Remove fields')
        self.assertEqual (release_notes.BreakingChanges ('HEAD~1', 'HEAD'), (
            ['GetAddOnVersion input title', 'GetAddOnVersion answer field description'], []))
        self.assertEqual (release_notes.ReleaseType ('HEAD~1', 'HEAD')[0], 'major')

    def test_fixes_only_is_a_patch (self):
        self.write (release_notes.REGISTRATIONS, '        err |= RegisterCommand<GetAddOnVersionCommand> (\n// fixed\n')
        self.commit ('A fix')
        self.assertEqual (release_notes.ReleaseType ('v1', 'HEAD')[0], 'patch')

    def test_a_moved_component_is_not_new (self):
        git ('mv', release_notes.COMPONENTS_FOLDER + '/Project', release_notes.COMPONENTS_FOLDER + '/Application', cwd=self.root)
        self.commit ('Move a component')
        self.assertEqual (release_notes.ReleaseType ('v1', 'HEAD')[0], 'patch')

    def test_a_new_command_makes_it_minor (self):
        self.write (release_notes.REGISTRATIONS, '        err |= RegisterCommand<GetAddOnVersionCommand> (\n'
                                                 '        err |=  RegisterCommand< GetModelSummaryCommand > (\n'
                                                 '// a comment naming RegisterCommand<NotACommand> is no registration\n')
        self.commit ('GetModelSummary')
        self.assertEqual (release_notes.ReleaseType ('v1', 'HEAD'), ('minor', ['1 new command: GetModelSummary']))

    def test_a_new_component_or_script_makes_it_minor (self):
        self.write (release_notes.COMPONENTS_FOLDER + '/Project/GetModelSummaryComponent.cs', '')
        self.write ('marketplace/new-script/listing.json', '{"name": "New script"}')
        self.commit ('A component and a script')
        self.assertEqual (release_notes.ReleaseType ('v1', 'HEAD'), ('minor', [
            '1 new Grasshopper component: GetModelSummaryComponent', '1 new marketplace script: "New script"']))

    def test_a_removed_command_makes_it_major (self):
        self.write (release_notes.REGISTRATIONS, '')
        self.commit ('Remove GetAddOnVersion')
        kind, why = release_notes.ReleaseType ('v1', 'HEAD')
        self.assertEqual ((kind, why[0]), ('major', '1 removal: command GetAddOnVersion'))

    def test_a_component_counts_as_removed_by_its_guid (self):
        folder = release_notes.COMPONENTS_FOLDER
        git ('mv', folder + '/Project/GetProjectInfoComponent.cs', folder + '/Project/ProjectInfoComponent.cs', cwd=self.root)
        self.commit ('Rename a component, keeping its GUID')
        self.assertEqual (release_notes.ReleaseType ('v1', 'HEAD')[0], 'minor')
        self.write (folder + '/Project/ProjectInfoComponent.cs', '')
        self.commit ('Remove it')
        self.assertEqual (release_notes.ReleaseType ('v1', 'HEAD')[:2][0], 'major')
        self.assertIn ('Grasshopper component GetProjectInfoComponent', release_notes.BreakingChanges ('v1', 'HEAD')[0])

    def test_a_removed_parameter_or_answer_field_makes_it_major_from_the_generated_reference (self):
        self.write (release_notes.REGISTRATIONS, '        err |= RegisterCommand<GetAddOnVersionCommand> (\n// fixed\n')
        self.commit ('A fix')
        current = self.root / 'generated'
        self.writeDocs ({'type': 'object', 'properties': {'name': {'type': 'string'}}, 'additionalProperties': False},
                        {'type': 'object', 'properties': {'version': {'type': 'string'}}}, folder='generated')
        kind, why = release_notes.ReleaseType ('v1', 'HEAD', str (current))
        self.assertEqual (kind, 'major')
        self.assertEqual (release_notes.BreakingChanges ('v1', 'HEAD', str (current)),
                          (['GetAddOnVersion input scope', 'GetAddOnVersion answer field build'], []))
        # Without the generated reference the committed one of HEAD is read, which has not changed.
        self.assertEqual (release_notes.ReleaseType ('v1', 'HEAD')[0], 'patch')

    def test_a_newly_required_input_is_listed_but_not_major (self):
        self.write (release_notes.REGISTRATIONS, '        err |= RegisterCommand<GetAddOnVersionCommand> (\n// fixed\n')
        self.writeDocs ({'type': 'object', 'properties': {'name': {'type': 'string'}, 'scope': {
            'type': 'object', 'properties': {'story': {'type': 'integer'}}}, 'extra': {
            'type': 'object', 'properties': {'a': {'type': 'string'}}, 'required': ['a']}},
            'required': ['name'], 'additionalProperties': False},
            {'type': 'object', 'properties': {'version': {'type': 'string'}, 'build': {'type': 'integer'}}})
        self.commit ('name is required now; a new optional object with a required field of its own')
        self.assertEqual (release_notes.BreakingChanges ('v1', 'HEAD'), ([], ['GetAddOnVersion now requires name']))
        kind, why = release_notes.ReleaseType ('v1', 'HEAD')
        self.assertEqual (kind, 'patch')
        self.assertIn ('1 tightened input: GetAddOnVersion now requires name (listed in the notes, not a major release)', why)


class TrailersOf (unittest.TestCase):
    """Release trailers are read from every paragraph of trailers, not only from the last one."""

    KEYS = ['Release-highlight', 'Release-note', 'Release-fix']

    def test_a_trailer_set_apart_from_co_authored_by_is_read (self):
        message = ('CreateAnalyticalLoads: no crash\n\nWhat changed.\n\n'
                   'Release-fix: CreateAnalyticalLoads no longer makes Archicad quit.\n\n'
                   'Co-authored-by: Someone <s@example.com>\n')
        self.assertEqual (release_notes.TrailersOf (message, self.KEYS),
                          [('Release-fix', 'CreateAnalyticalLoads no longer makes Archicad quit.')])

    def test_a_folded_value_is_unfolded_and_keys_ignore_case (self):
        message = 'Subject\n\nrelease-note: The palette has\n  a Script Manager.\nCo-authored-by: S <s@example.com>\n'
        self.assertEqual (release_notes.TrailersOf (message, self.KEYS), [('Release-note', 'The palette has a Script Manager.')])

    def test_prose_that_starts_like_a_trailer_and_the_subject_are_not_trailers (self):
        message = ('Release-fix: a subject that looks like one\n\n'
                   'The notes lead with what users can do now: a person\'s\n'
                   'Release-highlight: lines first in bold, then the other notes,\n'
                   'five in all.\n')
        self.assertEqual (release_notes.TrailersOf (message, self.KEYS), [])


if __name__ == '__main__':
    unittest.main ()
