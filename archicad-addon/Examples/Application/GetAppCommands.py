"""Lists Archicad's menu commands whose text contains 'Undo' with GetAppCommands.

Each has the appCommandId ExecuteAppCommand takes, its menu text in the language of Archicad, its category,
whether it is enabled or ticked now and whether it opens a dialog. Leave out 'text' to list every command.
"""
import aclib

result = aclib.RunTapirCommand ('GetAppCommands', {'text': 'Undo'})

for appCommand in result['appCommands']:
    print (appCommand)
