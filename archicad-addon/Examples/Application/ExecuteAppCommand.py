"""Undoes the last step with ExecuteAppCommand, as Edit > Undo would, when there is one to undo.

GetAppCommands finds the command by its menu text (in the language of Archicad); its appCommandId does not depend
on the language. Archicad runs the command after answering, so the next call sees its result. A command that is
not enabled, or that opens a dialog, is refused.
"""
import aclib

undo = next ((c for c in aclib.RunTapirCommand ('GetAppCommands', {'text': 'Undo'})['appCommands']
              if c['category'] == 'Edit' and not c['opensDialog']), None)

if undo is None or not undo['isEnabled']:
    print ('Nothing to undo.')
else:
    # With the text, the Undo runs only if nobody has made another step since GetAppCommands.
    aclib.PrintJson (aclib.RunTapirCommand ('ExecuteAppCommand', {'appCommandId': undo['appCommandId'], 'text': undo['text']}))
