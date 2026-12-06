"""Records one command and stops the Tapir palette's recorder with StopRecording.

What it recorded is kept until the next start: GetRecordedCommands returns it. Does nothing when
Tapir already records, so a recording you started with the palette's Record button is left alone.
"""
import aclib

if aclib.RunTapirCommand ('GetRecordingStatus')['isRecording']:
    print ('Tapir already records; this example leaves that recording alone.')
else:
    aclib.RunTapirCommand ('StartRecording')
    aclib.RunTapirCommand ('GetProjectInfo')
    aclib.PrintJson (aclib.RunTapirCommand ('StopRecording'))
