"""Stretches the Walls, Slabs and Zones of the ground floor inside a polygon by 25 cm, as the marquee and Stretch do.

First lists with dryRun which elements have points inside the polygon, then stretches them and
stretches them back. Change the polygon to the area of your facade.
"""
import aclib

polygon = [
    {'x': 4.0, 'y': -1.0},
    {'x': 6.0, 'y': -1.0},
    {'x': 6.0, 'y': 11.0},
    {'x': 4.0, 'y': 11.0}
]

aclib.PrintJson (aclib.RunTapirCommand ('StretchElements', {
    'polygon': polygon,
    'stretchVector': {'x': 0.25, 'y': 0.0},
    'floorIndices': [0],
    'dryRun': True
}))

result = aclib.RunTapirCommand ('StretchElements', {
    'polygon': polygon,
    'stretchVector': {'x': 0.25, 'y': 0.0},
    'floorIndices': [0]
})
aclib.PrintJson (result)

stretched = [item['elementId'] for item in result['stretchedElements'] if item['executionResult']['success']]
if stretched:
    movedPolygon = [{'x': point['x'] + 0.25, 'y': point['y']} for point in polygon]
    aclib.RunTapirCommand ('StretchElements', {
        'polygon': movedPolygon,
        'stretchVector': {'x': -0.25, 'y': 0.0},
        'elements': [{'elementId': elementId} for elementId in stretched]
    })
