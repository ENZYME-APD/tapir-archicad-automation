import json
import os
import time
import urllib.request
import argparse

parser = argparse.ArgumentParser()
parser.add_argument('--host', dest='host', type=str, default='http://127.0.0.1')
parser.add_argument('--port', dest='port', type=int, default=19723)
args, unknownArgs = parser.parse_known_args()
host = 'http://127.0.0.1' if 'host' not in args else args.host
port = 19723 if 'port' not in args else args.port

# The palette's recorder (its Record button) records every Tapir command itself, but Archicad tells it nothing of
# the official commands (API.*) a script sends. So while Tapir records, RunCommand reports each one it sent, with its
# answer, with the Tapir command RecordArchicadCommand, and a script saved from the recording sends them too.
# Whether Tapir records is asked at most every recorderCheckSeconds while it does not; RecordArchicadCommand's own
# answer says it while it does. Reporting never changes what RunCommand returns or raises: a failed report is
# ignored, and a Tapir without the recorder is asked only once. Set reportToRecorder = False to report nothing.
reportToRecorder = True
recorderCheckSeconds = 2.0
_recorderState = {'available': True, 'recording': False, 'checkedAt': None}
# Tapir does not keep an answer larger than 4 MB, which it holds as UTF-16 text: 2 Mi characters of compact JSON.
# Such an answer is not sent back to it; the report says resultOmitted instead.
_recorderMaxAnswerCharacters = 2 * 1024 * 1024


def _RecorderCommand (command, parameters, toPort):
    """The answer of a recorder command; None when Archicad did not answer it or it failed. Never raises."""
    try:
        request = urllib.request.Request ('{}:{}'.format (host, toPort))
        request.add_header ('Content-Type', 'application/json')
        requestData = json.dumps ({'command': 'API.ExecuteAddOnCommand', 'parameters': {
            'addOnCommandId': {'commandNamespace': 'TapirCommand', 'commandName': command},
            'addOnCommandParameters': parameters}}).encode ('utf8')
        with urllib.request.urlopen (request, requestData, timeout = 10) as response:
            answer = json.loads (response.read ())
        addOnResponse = answer['result']['addOnCommandResponse'] if answer.get ('succeeded') else None
    except Exception:
        return None
    if not isinstance (addOnResponse, dict) or 'error' in addOnResponse:
        return None
    return addOnResponse


def _TapirRecords (toPort):
    if not reportToRecorder or not _recorderState['available']:
        return False
    # While Tapir records, each report's answer says whether it still does.
    checkedAt = _recorderState['checkedAt']
    if not _recorderState['recording'] and (checkedAt is None or time.monotonic () - checkedAt >= recorderCheckSeconds):
        status = _RecorderCommand ('GetRecordingStatus', {}, toPort)
        if status is None and _RecorderCommand ('GetAddOnVersion', {}, toPort) is not None:
            # Tapir answers, but has no recorder (older than 2.1.1): there is nothing to report to.
            _recorderState['available'] = False
        _recorderState['recording'] = bool (status and status.get ('isRecording'))
        _recorderState['checkedAt'] = time.monotonic ()
    return _recorderState['recording']


def _ReportToRecorder (command, parameters, response_json, toPort):
    """Reports an official command and Archicad's answer to the palette's recorder while it records."""
    try:
        if command == 'API.ExecuteAddOnCommand' or not isinstance (parameters, dict) or not isinstance (response_json, dict):
            return
        if not _TapirRecords (toPort):
            return
        recorded = {'command': command, 'parameters': parameters, 'succeeded': bool (response_json.get ('succeeded'))}
        if recorded['succeeded']:
            result = response_json.get ('result')
            result = result if isinstance (result, dict) else {}
            if len (json.dumps (result, separators = (',', ':'), ensure_ascii = False)) > _recorderMaxAnswerCharacters:
                recorded['resultOmitted'] = True
            else:
                recorded['result'] = result
        elif isinstance (response_json.get ('error'), dict):
            recorded['error'] = response_json['error']
        status = _RecorderCommand ('RecordArchicadCommand', {'commands': [recorded]}, toPort)
        # No answer: ask again at the next check whether Tapir still records.
        _recorderState['recording'] = bool (status and status.get ('isRecording'))
        _recorderState['checkedAt'] = time.monotonic ()
    except Exception:
        pass

def RunCommand (command, parameters = None, debug = False):
    if parameters is None:
        parameters = {}
    if not isinstance(parameters, dict):
        print ('Error:\nCommand parameters must be a dictionary. The given parameters:\n{}'.format (JsonDumpDictionary (parameters)))

    if debug:
        print ('Command: ' + command)
        print ('Parameters:\n' + JsonDumpDictionary (parameters))

    connection_object = urllib.request.Request ('{}:{}'.format (host, port))
    connection_object.add_header ('Content-Type', 'application/json')

    request_data = {
        'command' : command,
        'parameters': parameters
    }
    request_string = json.dumps (request_data).encode ('utf8')

    response_data = urllib.request.urlopen (connection_object, request_string)
    response_json = json.loads (response_data.read())
    _ReportToRecorder (command, parameters, response_json, port)

    if 'error' in response_json:
        print ('Error:\n{}'.format (JsonDumpDictionary (response_json['error'])))

    if 'succeeded' not in response_json or 'result' not in response_json:
        return None

    result = response_json['result'] if response_json['succeeded'] else None
    if debug:
        print ('Response:\n' + JsonDumpDictionary (result))

    return result

# The commands that address a Script UI window. A script started from the Tapir palette has its
# own id in the TAPIR_SCRIPT_ID environment variable; RunTapirCommand passes it to these commands
# as scriptId, unless the call gives uiId or scriptId, so that the script uses its own window.
_scriptUICommands = ('ShowScriptUI', 'GetScriptUIResult')

def _WithScriptId (command, parameters):
    scriptId = os.environ.get ('TAPIR_SCRIPT_ID')
    if not scriptId or command not in _scriptUICommands or not isinstance (parameters, dict):
        return parameters
    if 'uiId' in parameters or 'scriptId' in parameters:
        return parameters
    return dict (parameters, scriptId = scriptId)

def RunTapirCommand (command, parameters = None, debug = False):
    if parameters is None:
        parameters = {}
    parameters = _WithScriptId (command, parameters)

    if debug:
        print ('Command: ' + command)
        print ('Parameters:\n' + JsonDumpDictionary (parameters))

    commandResult = RunCommand ('API.ExecuteAddOnCommand', {
        'addOnCommandId': {
            'commandNamespace': 'TapirCommand',
            'commandName': command
        },
        'addOnCommandParameters': parameters
    }, debug = False)

    result = None if commandResult == None else commandResult['addOnCommandResponse']
    if debug:
        print ('Response:\n' + JsonDumpDictionary (result))

    if result and 'error' in result:
        print ('Error:\n{}'.format (JsonDumpDictionary (result['error'])))

    return result

def JsonDumpDictionary (d):
    return json.dumps (d, indent = 4)
