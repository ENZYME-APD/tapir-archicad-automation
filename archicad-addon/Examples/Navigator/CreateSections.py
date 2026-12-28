"""Creates a 10 m long Section and a staggered one on the floor plan with CreateSections, then deletes them again.

A section looks to the left of its first segment, here to the north. The staggered section gives
mainCoordinates instead of startCoordinate and endCoordinate: its line breaks 2 m to the north
halfway, at right angles.
"""
import aclib

sections = aclib.RunTapirCommand ('CreateSections', {
    'sectionsData': [{
        'startCoordinate': {'x': 0.0, 'y': -2.0},
        'endCoordinate': {'x': 10.0, 'y': -2.0},
        'depth': 5.0,
        'name': 'Tapir Example Section',
        'id': 'TX-1'
    }, {
        'mainCoordinates': [
            {'x': 0.0, 'y': -12.0},
            {'x': 5.0, 'y': -12.0},
            {'x': 5.0, 'y': -10.0},
            {'x': 10.0, 'y': -10.0}
        ],
        'depth': 5.0,
        'name': 'Tapir Example Staggered Section',
        'id': 'TX-2'
    }]
})['elements']
aclib.PrintJson (sections)

aclib.RunTapirCommand ('DeleteElements', {'elements': [s for s in sections if 'elementId' in s]})
