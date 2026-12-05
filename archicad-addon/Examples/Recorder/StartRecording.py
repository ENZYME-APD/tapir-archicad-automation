"""Starts the Tapir palette's recorder with StartRecording, sends one command, and stops it again.

Starting forgets what the last recording held. Does nothing when Tapir already records, so a
recording you started with the palette's Record button is left alone.
"""
import aclib

if aclib.RunTapirCommand ('GetRecordingStatus')['isRecording']:
    print ('Tapir already records; this example leaves that recording alone.')
else:
    aclib.PrintJson (aclib.RunTapirCommand ('StartRecording'))
    aclib.RunTapirCommand ('GetProjectInfo')
    aclib.RunTapirCommand ('StopRecording')
