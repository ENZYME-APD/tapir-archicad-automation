"""Checks which of the selected elements have bodies in the current 3D model, with Get3DModelBodiesOfElements.

Reads the model the 3D window holds as it is, without rebuilding it. Open the 3D window first.
"""
import aclib

selected = aclib.RunTapirCommand ('GetSelectedElements', {})['elements']
response = aclib.RunTapirCommand ('Get3DModelBodiesOfElements', {'elements': selected, 'includeSurfaces': True})

for item in response['elements']:
    if 'error' in item:
        print ('error: {}'.format (item['error'].get ('message')))
    elif item['status'] == 'present':
        print ('{}: {} bodies, {} faces, {} surfaces'.format (
            item['elementId']['guid'], item['bodyCount'], item['polygonCount'], len (item.get ('surfaces', []))))
    else:
        print ('{}: absent ({})'.format (item['elementId']['guid'], ', '.join (item['absenceReasons'])))

print ('{} bodies in the model, {} of no element'.format (response['bodyCount'], response['unassignedBodyCount']))
