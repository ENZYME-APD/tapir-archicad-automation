"""Asks the user to choose one of a few options with ShowQuickPick and waits for the answer.

Tapir shows a search field over the list: typing filters it (by the label and the detail), Up and Down move,
Enter chooses and Esc cancels. The response is the id of the item chosen, or cancelled. With 'multiSelect': True
it gives the ids of several items, and with 'allowCustomText': True the text typed when no item is chosen.
"""
import aclib

result = aclib.RunTapirCommand ('ShowQuickPick', {
    'title': 'Go to view',
    'placeholder': 'Which view?',
    'items': [
        {'id': 'plan', 'label': 'Ground Floor Plan', 'detail': 'Story'},
        {'id': 'section', 'label': 'Section A-A', 'detail': 'Section'},
        {'id': '3d', 'label': 'Generic Perspective', 'detail': '3D'}
    ]
})
if result is not None:
    if result['cancelled']:
        print ('Cancelled.')
    else:
        print ('Chosen: {}'.format (result['id']))
