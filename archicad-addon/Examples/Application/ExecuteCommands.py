"""Runs commands as one undo step with ExecuteCommands: first as a dry run that shows what the batch would do and
changes nothing, then for real: creates two polylines in one batch, then moves the first one in a second batch.

Each batch is one Undo in Archicad. When a command of a batch fails, Archicad rolls back everything the batch did, and the answer says which command failed in "failure".
With "dryRun": true every command runs and answers, and then the whole batch is rolled back.
"""
import aclib

createPolylines = {
    'command': 'CreatePolylines',
    'parameters': {
        'polylinesData': [
            {'coordinates': [{'x': 0.0, 'y': 0.0}, {'x': 3.0, 'y': 0.0}, {'x': 3.0, 'y': 2.0}]},
            {'coordinates': [{'x': 0.0, 'y': 5.0}, {'x': 3.0, 'y': 5.0}]}
        ]
    }
}

# What the batch would do, with nothing changed.
preview = aclib.RunTapirCommand ('ExecuteCommands', {'dryRun': True, 'commands': [createPolylines]})
aclib.PrintJson (preview)

response = aclib.RunTapirCommand ('ExecuteCommands', {
    'undoName': 'Polylines from a script',
    'commands': [createPolylines]
})
aclib.PrintJson (response)

if response and response['success']:
    polylines = [{'elementId': item['elementId']} for item in response['results'][0]['response']['elements']]
    aclib.PrintJson (aclib.RunTapirCommand ('ExecuteCommands', {
        'commands': [
            {
                'command': 'MoveElements',
                'parameters': {
                    'elementsWithMoveVectors': [{'elementId': polylines[0]['elementId'], 'moveVector': {'x': 1.0, 'y': 1.0, 'z': 0.0}}]
                }
            }
        ]
    }))

    # Deletes the polylines the script created.
    aclib.RunTapirCommand ('DeleteElements', {'elements': polylines})
