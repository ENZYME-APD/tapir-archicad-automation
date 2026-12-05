"""Tests of the script writer of the palette's recorder: builtin-scripts/utilities/recording.py, which turns
GetRecordedCommands' commands into a Python script, and the file names SaveRecordingAsScript.py saves it under.

    python -m unittest discover tools/tests
"""

import ast
import pathlib
import sys
import tempfile
import unittest

ROOT = pathlib.Path (__file__).resolve ().parent.parent.parent
BUILT_IN_SCRIPTS = ROOT / 'builtin-scripts'
sys.path.insert (0, str (BUILT_IN_SCRIPTS))

from utilities import recording  # noqa: E402

WALL_GUID = '6A1B2C3D-0000-4000-8000-00000000000A'
SLAB_GUID = '6A1B2C3D-0000-4000-8000-00000000000B'


def tapir (command, parameters, result, succeeded = True):
    item = {'command': command, 'parameters': parameters, 'succeeded': succeeded}
    item['result' if succeeded else 'error'] = result
    return item


class WriteScriptTest (unittest.TestCase):

    def test_script_is_valid_python_and_sends_every_command_in_order (self):
        commands = [
            tapir ('CreateWalls', {'wallsData': [{'begCoordinate': {'x': 0, 'y': 0}, 'endCoordinate': {'x': 5, 'y': 0}}]},
                   {'elements': [{'elementId': {'guid': WALL_GUID}}]}),
            tapir ('API.SetSelectedElements', {'elements': [{'elementId': {'guid': WALL_GUID}}]}, {}),
            tapir ('DeleteElements', {'elements': [{'elementId': {'guid': WALL_GUID}}]}, {}),
        ]
        script = recording.write_script (commands, 'Walls')
        ast.parse (script)
        create = script.index ('tapir("CreateWalls"')
        select = script.index ('archicad("SetSelectedElements"')
        delete = script.index ('tapir("DeleteElements"')
        self.assertLess (create, select)
        self.assertLess (select, delete)
        self.assertIn ('# changes = "model"', script)
        self.assertIn ('(2 Tapir and 1 official commands)', script)
        self.assertIn ('print("3 commands sent.")', script)

    def test_a_guid_an_earlier_command_answered_is_taken_from_its_answer (self):
        commands = [
            tapir ('CreateWalls', {'wallsData': [{}]}, {'elements': [{'elementId': {'guid': WALL_GUID}}]}),
            tapir ('DeleteElements', {'elements': [{'elementId': {'guid': WALL_GUID}}]}, {}),
        ]
        script = recording.write_script (commands, 'Walls')
        self.assertIn ('r1 = tapir("CreateWalls"', script)
        self.assertNotIn (WALL_GUID, script.split ('r1 = tapir("CreateWalls"') [1])

    def test_a_guid_no_command_answered_stays_as_recorded (self):
        commands = [tapir ('DeleteElements', {'elements': [{'elementId': {'guid': SLAB_GUID}}]}, {})]
        script = recording.write_script (commands, 'Delete')
        self.assertIn (SLAB_GUID, script)

    def test_a_recorded_guid_is_marked_and_noted (self):
        commands = [tapir ('DeleteElements', {'elements': [{'elementId': {'guid': SLAB_GUID}}]}, {})]
        steps, notes = recording.select_steps (commands)
        self.assertTrue (any ('by the GUIDs they had when Tapir recorded' in note for note in notes), notes)
        script = recording.write_script (commands, 'Delete')
        self.assertIn ('# Its GUIDs are the ones recorded', script)

    def test_a_guid_taken_from_an_answer_is_not_noted (self):
        commands = [
            tapir ('CreateWalls', {'wallsData': [{}]}, {'elements': [{'elementId': {'guid': WALL_GUID}}]}),
            tapir ('DeleteElements', {'elements': [{'elementId': {'guid': WALL_GUID}}]}, {}),
        ]
        script = recording.write_script (commands, 'Walls')
        self.assertNotIn ('GUIDs are the ones recorded', script)
        self.assertNotIn ('by the GUIDs they had', script)

    def test_a_recorded_guid_of_a_failed_command_is_not_noted (self):
        commands = [tapir ('DeleteElements', {'elements': [{'elementId': {'guid': SLAB_GUID}}]},
                           {'code': 1, 'message': 'Gone'}, succeeded = False)]
        self.assertEqual (recording.select_steps (commands) [1], [])

    def test_an_omitted_answer_links_nothing_and_is_noted (self):
        omitted = {'command': 'API.GetSelectedElements', 'parameters': {}, 'succeeded': True, 'resultOmitted': True}
        commands = [omitted, tapir ('DeleteElements', {'elements': [{'elementId': {'guid': SLAB_GUID}}]}, {})]
        script = recording.write_script (commands, 'Big', leave_out_unused_reads = False)
        ast.parse (script)
        self.assertIn ('answered more than 4 MB', script)
        self.assertIn ('# Its answer was larger than 4 MB', script)
        self.assertNotIn ('r1 = ', script)
        self.assertIn (SLAB_GUID, script)

    def test_the_docstring_says_the_state_is_the_one_at_run_time (self):
        script = recording.write_script ([tapir ('CreateWalls', {}, {})], 'Walls')
        self.assertIn ('as they are when the script runs', script)

    def test_unused_reads_are_left_out_only_when_asked (self):
        commands = [
            tapir ('GetAllElements', {}, {'elements': [{'elementId': {'guid': SLAB_GUID}}]}),
            tapir ('API.IsAlive', {}, {'isAlive': True}),
            tapir ('CreateWalls', {'wallsData': [{}]}, {'elements': [{'elementId': {'guid': WALL_GUID}}]}),
            tapir ('DeleteElements', {'elements': [{'elementId': {'guid': SLAB_GUID}}]}, {}),
        ]
        kept = recording.write_script (commands, 'Reads')
        # GetAllElements answered the slab a later command deletes; IsAlive's answer no command uses.
        self.assertIn ('tapir("GetAllElements"', kept)
        self.assertNotIn ('IsAlive', kept.split ('"""') [-1])
        self.assertIn ('1 commands that only read', kept)

        every = recording.write_script (commands, 'Reads', leave_out_unused_reads = False)
        self.assertIn ('archicad("IsAlive"', every)

    def test_a_command_sent_without_parameters_is_written_with_them (self):
        commands = [tapir ('API.GetSelectedElements', {}, {'elements': []}),
                    tapir ('CreateWalls', {'wallsData': [{}]}, {'elements': []})]
        script = recording.write_script (commands, 'Empty', leave_out_unused_reads = False)
        self.assertIn ('archicad("GetSelectedElements", {})', script)

    def test_a_failed_command_is_a_comment (self):
        commands = [tapir ('CreateWalls', {'wallsData': [{}]}, {'code': -2130313112, 'message': 'Bad wall'}, succeeded = False)]
        script = recording.write_script (commands, 'Failed')
        ast.parse (script)
        self.assertIn ('Bad wall', script)
        self.assertIn ('# tapir("CreateWalls"', script)
        self.assertIn ('print("0 commands sent.")', script)

    def test_script_ui_calls_are_left_out_with_a_note (self):
        commands = [
            tapir ('ShowScriptUI', {'ui': {}}, {'uiId': 'x'}),
            tapir ('GetScriptUIResult', {'uiId': 'x'}, {'values': {}}),
            tapir ('CreateWalls', {'wallsData': [{}]}, {'elements': []}),
        ]
        script = recording.write_script (commands, 'UI')
        self.assertNotIn ('tapir("ShowScriptUI"', script)
        self.assertIn ('Script UI calls', script)

    def test_only_reads_is_read_only (self):
        commands = [tapir ('GetAllElements', {}, {'elements': []})]
        script = recording.write_script (commands, 'Read', leave_out_unused_reads = False)
        self.assertIn ('# changes = "read-only"', script)

    def test_no_command (self):
        script = recording.write_script ([], 'Nothing')
        ast.parse (script)
        self.assertIn ('recorded no command', script)

    def test_the_title_cannot_break_the_docstring (self):
        script = recording.write_script ([tapir ('CreateWalls', {}, {})], 'A """quoted""" \\ title\nwith a line')
        ast.parse (script)


class SaveRecordingFileNameTest (unittest.TestCase):

    def test_safe_file_stem (self):
        self.assertEqual (recording.safe_file_stem ('Walls: 2/3 <final>?'), 'Walls_ 2_3 _final__')
        self.assertEqual (recording.safe_file_stem ('CON'), '_CON')
        self.assertEqual (recording.safe_file_stem ('  ... '), 'Recording')
        self.assertEqual (recording.safe_file_stem ('Name.'), 'Name')

    def test_free_path_never_overwrites (self):
        with tempfile.TemporaryDirectory () as folder:
            folder = pathlib.Path (folder)
            first = recording.free_path (folder, 'Recording')
            self.assertEqual (first.name, 'Recording.py')
            first.write_text ('')
            second = recording.free_path (folder, 'Recording')
            self.assertEqual (second.name, 'Recording (2).py')


if __name__ == '__main__':
    unittest.main ()
