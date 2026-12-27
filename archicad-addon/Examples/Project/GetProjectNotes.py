"""Prints the project notes fields of the Project Info (client, company, address, architect, status, notes...) with GetProjectNotes.

notes is the Notes field of File > Info > Project Info, not the text of the Project Notes palette, which the Archicad API cannot read.
"""
import aclib

aclib.PrintJson (aclib.RunTapirCommand ('GetProjectNotes'))
