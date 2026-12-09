"""Opens the first layout, goes back to the floor plan and asks CloseWindows to close the layout's window.

The Archicad API only closes the text and drawing windows an add-on opened itself, so for a
layout, like any other Archicad window, the execution result is a failure that says so; close
such a window in Archicad. Needs at least one Layout. Requires Archicad 27 or later.
"""
import aclib

layouts = aclib.RunTapirCommand ('GetDatabases', {'types': ['Layout']})['databases']
if not layouts:
    raise SystemExit ('No layout in the project.')
layoutId = layouts[0]['databaseId']

aclib.RunTapirCommand ('ChangeWindow', {'databaseId': layoutId})
aclib.RunTapirCommand ('ChangeWindow', {'windowType': 'FloorPlan'})

aclib.PrintJson (aclib.RunTapirCommand ('CloseWindows', {
    'windows': [
        {'databaseId': layoutId, 'windowType': 'Layout'}
    ]
}))
