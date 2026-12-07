"""Tests of how aclib reports the official commands a script sends to the palette's recorder (RecordArchicadCommand),
in both copies: builtin-scripts/aclib (the built-in scripts) and archicad-addon/Examples/aclib (the examples, tests
and workflows). A small HTTP server stands in for Archicad.

    python -m unittest discover tools/tests
"""

import contextlib
import http.server
import io
import importlib.util
import json
import pathlib
import sys
import threading
import unittest

ROOT = pathlib.Path (__file__).resolve ().parent.parent.parent
ACLIB_COPIES = {
    'builtin-scripts': ROOT / 'builtin-scripts' / 'aclib' / '__init__.py',
    'Examples': ROOT / 'archicad-addon' / 'Examples' / 'aclib' / '__init__.py',
}


class FakeArchicad:
    """Answers the official commands with {'echo': <command>}, and the recorder's Tapir commands as Tapir does."""

    def __init__ (self, has_recorder = True, recording = False):
        self.has_recorder = has_recorder
        self.recording = recording
        self.received = []
        self.recorded = []
        fake = self

        class Handler (http.server.BaseHTTPRequestHandler):
            def do_POST (self):
                request = json.loads (self.rfile.read (int (self.headers['Content-Length'])))
                answer = json.dumps (fake.answer (request)).encode ('utf8')
                self.send_response (200)
                self.send_header ('Content-Type', 'application/json')
                self.send_header ('Content-Length', str (len (answer)))
                self.end_headers ()
                self.wfile.write (answer)

            def log_message (self, *args):
                pass

        self.server = http.server.HTTPServer (('127.0.0.1', 0), Handler)
        self.port = self.server.server_address[1]
        threading.Thread (target = self.server.serve_forever, daemon = True).start ()

    def close (self):
        self.server.shutdown ()
        self.server.server_close ()

    def status (self):
        return {'isRecording': self.recording, 'commandCount': len (self.recorded), 'truncated': False}

    def answer (self, request):
        command = request['command']
        self.received.append (command if command != 'API.ExecuteAddOnCommand'
                              else request['parameters']['addOnCommandId']['commandName'])
        if command != 'API.ExecuteAddOnCommand':
            if command == 'API.Fails':
                return {'succeeded': False, 'error': {'code': 4001, 'message': 'It failed.'}}
            return {'succeeded': True, 'result': {'echo': command}}

        tapir = request['parameters']['addOnCommandId']['commandName']
        parameters = request['parameters']['addOnCommandParameters']
        if tapir == 'GetAddOnVersion':
            response = {'version': '2.2.1'}
        elif not self.has_recorder:
            return {'succeeded': False, 'error': {'code': 4002, 'message': 'Unknown command.'}}
        elif tapir == 'GetRecordingStatus':
            response = self.status ()
        elif tapir == 'RecordArchicadCommand':
            if self.recording:
                self.recorded.extend (parameters['commands'])
            response = self.status ()
        else:
            response = {'done': tapir}
        return {'succeeded': True, 'result': {'addOnCommandResponse': response}}


def load_aclib (name, path, port):
    """A fresh copy of the module, talking to port."""
    saved_argv, saved_excepthook = sys.argv, sys.excepthook
    sys.argv = ['script', '--port', str (port)]
    try:
        spec = importlib.util.spec_from_file_location ('aclib_under_test_' + name.replace ('-', '_'), path)
        module = importlib.util.module_from_spec (spec)
        spec.loader.exec_module (module)
    finally:
        sys.argv, sys.excepthook = saved_argv, saved_excepthook
    module.recorderCheckSeconds = 0
    return module


class AclibRecorderTest (unittest.TestCase):

    def run_with (self, test, **fake_options):
        for name, path in ACLIB_COPIES.items ():
            with self.subTest (aclib = name):
                fake = FakeArchicad (**fake_options)
                try:
                    test (load_aclib (name, path, fake.port), fake)
                finally:
                    fake.close ()

    def test_official_commands_are_reported_while_tapir_records (self):
        def test (aclib, fake):
            self.assertEqual (aclib.RunCommand ('API.GetSelectedElements', {'a': 1}), {'echo': 'API.GetSelectedElements'})
            with contextlib.redirect_stdout (io.StringIO ()):
                aclib.RunCommand ('API.Fails', {})
            self.assertEqual (fake.recorded, [
                {'command': 'API.GetSelectedElements', 'parameters': {'a': 1}, 'succeeded': True,
                 'result': {'echo': 'API.GetSelectedElements'}},
                {'command': 'API.Fails', 'parameters': {}, 'succeeded': False,
                 'error': {'code': 4001, 'message': 'It failed.'}},
            ])
        self.run_with (test, recording = True)

    def test_an_answer_tapir_would_not_keep_is_not_sent_back (self):
        def test (aclib, fake):
            aclib._recorderMaxAnswerCharacters = len ('{"echo":"API.Small"}')
            aclib.RunCommand ('API.Small', {})
            aclib.RunCommand ('API.Larger', {})
            self.assertEqual (fake.recorded, [
                {'command': 'API.Small', 'parameters': {}, 'succeeded': True, 'result': {'echo': 'API.Small'}},
                {'command': 'API.Larger', 'parameters': {}, 'succeeded': True, 'resultOmitted': True},
            ])
        self.run_with (test, recording = True)

    def test_tapir_commands_are_not_reported (self):
        def test (aclib, fake):
            self.assertEqual (aclib.RunTapirCommand ('CreateWalls', {}), {'done': 'CreateWalls'})
            self.assertEqual (fake.recorded, [])
            self.assertNotIn ('RecordArchicadCommand', fake.received)
        self.run_with (test, recording = True)

    def test_nothing_is_reported_while_tapir_does_not_record (self):
        def test (aclib, fake):
            aclib.RunCommand ('API.GetSelectedElements', {})
            self.assertEqual (fake.recorded, [])
            self.assertNotIn ('RecordArchicadCommand', fake.received)
            fake.recording = True
            aclib.RunCommand ('API.GetSelectedElements', {})
            self.assertEqual (len (fake.recorded), 1)
            fake.recording = False
            aclib.RunCommand ('API.GetSelectedElements', {})
            aclib.RunCommand ('API.GetSelectedElements', {})
            self.assertEqual (len (fake.recorded), 1)
        self.run_with (test)

    def test_the_status_is_asked_at_most_every_recorder_check_seconds (self):
        def test (aclib, fake):
            aclib.recorderCheckSeconds = 3600
            for _ in range (3):
                aclib.RunCommand ('API.GetSelectedElements', {})
            self.assertEqual (fake.received.count ('GetRecordingStatus'), 1)
        self.run_with (test)

    def test_a_tapir_without_recorder_is_asked_once (self):
        def test (aclib, fake):
            for _ in range (3):
                self.assertEqual (aclib.RunCommand ('API.GetSelectedElements', {}), {'echo': 'API.GetSelectedElements'})
            self.assertEqual (fake.received.count ('GetRecordingStatus'), 1)
        self.run_with (test, has_recorder = False)

    def test_report_to_recorder_false_reports_nothing (self):
        def test (aclib, fake):
            aclib.reportToRecorder = False
            aclib.RunCommand ('API.GetSelectedElements', {})
            self.assertEqual (fake.received, ['API.GetSelectedElements'])
        self.run_with (test, recording = True)


if __name__ == '__main__':
    unittest.main ()
