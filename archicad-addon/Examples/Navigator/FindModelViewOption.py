"""Finds the first named model view option combination by its name with FindModelViewOption, and by its id when it has one.

Requires Archicad 27 or later. Archicad gives a combination no id of its own, so modelViewOptionId is usually missing:
find a combination by its name.
"""
import aclib

# Archicad may list a combination without a name once the view options of a window changed.
names = [modelViewOption['name'] for modelViewOption in aclib.RunTapirCommand ('GetModelViewOptions')['modelViewOptions'] if modelViewOption['name']]
if not names:
    raise SystemExit ('No model view option combination in the project.')

found = aclib.RunTapirCommand ('FindModelViewOption', {'name': names[0]})
aclib.PrintJson (found)
if 'modelViewOptionId' in found:
    aclib.PrintJson (aclib.RunTapirCommand ('FindModelViewOption', {'modelViewOptionId': found['modelViewOptionId']}))
