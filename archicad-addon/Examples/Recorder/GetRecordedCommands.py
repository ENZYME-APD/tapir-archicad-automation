"""Records a Tapir and an official command, then lists them with GetRecordedCommands.

aclib reports the official command to the recorder by itself. Does nothing when Tapir already
records, so a recording you started with the palette's Record button is left alone.
"""
import aclib

if aclib.RunTapirCommand ('GetRecordingStatus')['isRecording']:
    print ('Tapir already records; this example leaves that recording alone.')
else:
    aclib.RunTapirCommand ('StartRecording')
    aclib.RunTapirCommand ('GetProjectInfo')
    aclib.RunCommand ('API.GetSelectedElements')
    aclib.RunTapirCommand ('StopRecording')

    recording = aclib.RunTapirCommand ('GetRecordedCommands')
    for command in recording['commands']:
        print (command['command'], 'succeeded' if command['succeeded'] else 'failed')
