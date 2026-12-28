"""Creates a temporary classification system with three items and moves the last one below the first with MoveClassificationItems.

The items keep their guid, so the elements classified with them stay classified. The script deletes the temporary
system at the end.
"""
import aclib

systemId = aclib.RunTapirCommand ('CreateClassificationSystems', {
    'classificationSystemsWithItems': [{
        'classificationSystem': {'name': 'Tapir Example System', 'description': '', 'source': '', 'version': '1.0', 'date': '2026-01-01'},
        'classificationItems': []
    }]
})['classificationSystemIds'][0]
if 'error' in systemId:
    raise SystemExit ('Could not create the classification system: ' + systemId['error']['message'])
walls, floors, externalWalls = aclib.RunTapirCommand ('CreateClassificationItems', {
    'newClassificationItems': [{
        'classificationSystemId': systemId['classificationSystemId'],
        'classificationItemDetails': {'id': itemId, 'name': name, 'description': ''}
    } for itemId, name in (('10', 'Walls'), ('20', 'Floors'), ('10.1', 'External walls'))]
})['classificationItemIds']

aclib.PrintJson (aclib.RunTapirCommand ('MoveClassificationItems', {
    'classificationItemsToMove': [
        {'classificationItemId': externalWalls['classificationItemId'], 'parentClassificationItemId': walls['classificationItemId']},
        {'classificationItemId': floors['classificationItemId'], 'nextClassificationItemId': walls['classificationItemId']}
    ]
}))

aclib.RunTapirCommand ('DeleteClassificationSystems', {'classificationSystemIds': [systemId]})
