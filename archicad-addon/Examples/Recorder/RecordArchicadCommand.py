"""Reports an official command to the Tapir palette's recorder with RecordArchicadCommand.

Archicad tells Tapir nothing of the official commands (API.*) a program sends, so the program
reports each one with its answer. aclib does that by itself while Tapir records; this example turns
that off and reports the command by hand. Does nothing when Tapir already records.
"""
import aclib

if aclib.RunTapirCommand ('GetRecordingStatus')['isRecording']:
    print ('Tapir already records; this example leaves that recording alone.')
else:
    aclib.reportToRecorder = False
    aclib.RunTapirCommand ('StartRecording')

    parameters = {}
    result = aclib.RunCommand ('API.GetSelectedElements', parameters)
    aclib.PrintJson (aclib.RunTapirCommand ('RecordArchicadCommand', {
        'commands': [{
            'command': 'API.GetSelectedElements',
            'parameters': parameters,
            'succeeded': result is not None,
            'result': result or {}
        }]
    }))

    aclib.RunTapirCommand ('StopRecording')
