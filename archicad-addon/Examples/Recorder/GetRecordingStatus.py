"""Prints with GetRecordingStatus whether the Tapir palette's recorder records, and how many commands it holds."""
import aclib

aclib.PrintJson (aclib.RunTapirCommand ('GetRecordingStatus'))
