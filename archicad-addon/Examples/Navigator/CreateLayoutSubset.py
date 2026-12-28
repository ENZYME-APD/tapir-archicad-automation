"""Creates a Layout Book subset with its own ID prefix and numbering, using CreateLayoutSubset.

The new, empty subset is deleted again at the end (from Archicad 29 on, before that it stays in the Layout Book).
"""
import aclib

subset = aclib.RunTapirCommand ('CreateLayoutSubset', {
    'subsetsData': [{
        'name': 'Tapir Example Subset',
        'addOwnPrefix': True,
        'ownPrefix': 'TX',
        'numberingStyle': '01',
        'startAt': 1
    }]
})['navigatorItems'][0]
aclib.PrintJson (subset)
aclib.RunTapirCommand ('DeleteNavigatorItems', {'navigatorItemIds': [{'navigatorItemId': subset['navigatorItemId']}]})
