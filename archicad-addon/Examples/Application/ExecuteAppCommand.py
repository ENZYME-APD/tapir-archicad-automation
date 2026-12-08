"""Undoes the last step with ExecuteAppCommand, as Edit > Undo would, when there is one to undo.

Edit > Undo is command 769 in every language (Window > Close Tab is 2582, Edit > Redo 770); its menu text changes
with the step, e.g. 'Undo Create Morphs / Ground Floor'. Archicad runs the command after answering, so the next call sees its result. A command that is
not enabled, or that opens a dialog, is refused.
"""
import aclib

undo = next ((c for c in aclib.RunTapirCommand ('GetAppCommands', {'text': 'Undo'})['appCommands']
              if c['appCommandId'] == {'commandId': 769, 'developerId': 0, 'productId': 0}), None)

if undo is None or not undo['isEnabled']:
    print ('Nothing to undo.')
else:
    # With the text, the Undo runs only if nobody has made another step since GetAppCommands.
    aclib.PrintJson (aclib.RunTapirCommand ('ExecuteAppCommand', {'appCommandId': undo['appCommandId'], 'text': undo['text']}))
