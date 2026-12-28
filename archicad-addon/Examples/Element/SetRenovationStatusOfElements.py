"""Sets the renovation status of a wall to New with SetRenovationStatusOfElements, reads it back, then restores it.

The command writes the element header, so it also works for the element types the built-in
Renovation Status property refuses, such as morphs and dimensions, and takes the status by name
instead of a category value guid. Needs at least one editable Wall.
"""
import aclib

walls = aclib.RunTapirCommand ('GetElementsByType', {'elementType': 'Wall', 'filters': ['IsEditable']})['elements'][:1]
if not walls:
    raise SystemExit ('No editable wall in the project.')
wallId = walls[0]['elementId']

def GetRenovationStatus ():
    return aclib.RunTapirCommand ('GetRenovationStatusOfElements', {'elements': walls})['renovationStatuses'][0]['renovationStatus']

original = GetRenovationStatus ()
newStatus = 'New' if original != 'New' else 'Existing'

aclib.PrintJson (aclib.RunTapirCommand ('SetRenovationStatusOfElements', {
    'elementsWithRenovationStatus': [{'elementId': wallId, 'renovationStatus': newStatus}]
}))
print ('Renovation status: {} -> {}'.format (original, GetRenovationStatus ()))

aclib.RunTapirCommand ('SetRenovationStatusOfElements', {
    'elementsWithRenovationStatus': [{'elementId': wallId, 'renovationStatus': original}]
})
