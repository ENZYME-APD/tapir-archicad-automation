"""Makes the custom profile of a wall, beam or column 5 cm wider with SetProfileValuesOfElements, reads it back, then restores it.

Only that element (for a beam or column, that segment) changes, not the profile in the Profile
Manager. Needs a wall, beam or column whose profile has a horizontal stretch zone.
"""
import aclib

elements = []
for elementType in ['Wall', 'Beam', 'Column']:
    elements += aclib.RunTapirCommand ('GetElementsByType', {'elementType': elementType, 'filters': ['IsEditable']})['elements']

def GetProfileValues (elements):
    return aclib.RunTapirCommand ('GetProfileValuesOfElements', {'elements': elements})['profileValuesOfElements']

def SetWidth (element, profile, width):
    item = {'elementId': element['elementId'], 'width': width}
    if 'segmentIndex' in profile:
        item['segmentIndex'] = profile['segmentIndex']
    aclib.PrintJson (aclib.RunTapirCommand ('SetProfileValuesOfElements', {'elementsWithProfileValues': [item]}))

found = [(value, profile) for value in GetProfileValues (elements) for profile in value.get ('profiles', []) if 'widthStretch' in profile]
if not found:
    raise SystemExit ('No editable wall, beam or column with a profile that stretches horizontally.')
element, profile = found[0]

SetWidth (element, profile, profile['width'] + 0.05)
aclib.PrintJson (GetProfileValues ([{'elementId': element['elementId']}]))
SetWidth (element, profile, profile['width'])
