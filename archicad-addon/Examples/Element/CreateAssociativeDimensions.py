"""Creates a wall and a slab and dimensions them with CreateAssociativeDimensions.

The wall dimension follows the wall: inIndex 1 and 2 are the end points of the wall's reference line. A
witness point given only by a coordinate is static. direction is the direction of the dimension line.

The slab dimension refers to the slab's vertices by vertexIndex, their 0-based position in the slab's
polygonOutline: the command looks up the inIndex and vertex ID Archicad needs. With line true,
vertexIndex is the edge that starts at that vertex.
"""
import aclib

wall = aclib.RunTapirCommand ('CreateWalls', {'wallsData': [{
    'begCoordinate': {'x': 0.0, 'y': 0.0},
    'endCoordinate': {'x': 6.0, 'y': 0.0},
    'height': 3.0
}]})['elements'][0]

slab = aclib.RunTapirCommand ('CreateSlabs', {'slabsData': [{
    'level': 0.0,
    'thickness': 0.2,
    'polygonCoordinates': [
        {'x': 0.0, 'y': 2.0},
        {'x': 4.0, 'y': 2.0},
        {'x': 4.0, 'y': 5.0},
        {'x': 0.0, 'y': 5.0}
    ]
}]})['elements'][0]

aclib.PrintJson (aclib.RunTapirCommand ('CreateAssociativeDimensions', {'dimensionsData': [
    {
        'referencePoint': {'x': 0.0, 'y': -1.0},
        'direction': {'x': 1.0, 'y': 0.0},
        'witnessPoints': [
            {'elementId': wall['elementId'], 'inIndex': 1},
            {'elementId': wall['elementId'], 'inIndex': 2},
            {'coordinate': {'x': 8.0, 'y': 0.0}}
        ]
    },
    {
        'referencePoint': {'x': 0.0, 'y': 6.0},
        'direction': {'x': 1.0, 'y': 0.0},
        'witnessPoints': [
            {'elementId': slab['elementId'], 'vertexIndex': 3},
            {'elementId': slab['elementId'], 'vertexIndex': 2}
        ]
    }
]}))
