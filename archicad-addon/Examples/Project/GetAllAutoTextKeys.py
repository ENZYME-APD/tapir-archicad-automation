"""Prints the first autotext keys Archicad resolves without a context, each with its current value, with GetAllAutoTextKeys.

Property based keys and the ones that need a layout, drawing or revision context are not listed;
GetAutoTextKeys lists every key. The keys and values depend on the project, the Archicad version
and the UI language.
"""
import aclib

autoTexts = aclib.RunTapirCommand ('GetAllAutoTextKeys', {})['autoTexts']
print (f'{len (autoTexts)} autotext keys, the first ones:')
aclib.PrintJson (autoTexts[:10])
