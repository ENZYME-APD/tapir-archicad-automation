"""Creates a wall and places a wall end at both of its ends with CreateWallEnds.

The wall ends get the settings of the Wall End tool. libraryPartName places another wall end library
part, and parameters sets its GDL parameters. A wall end is always as high as its wall.
"""
import aclib

wall = aclib.RunTapirCommand ('CreateWalls', {'wallsData': [{
    'begCoordinate': {'x': 0.0, 'y': 0.0},
    'endCoordinate': {'x': 4.0, 'y': 0.0},
    'height': 3.0
}]})['elements'][0]

aclib.PrintJson (aclib.RunTapirCommand ('CreateWallEnds', {'wallEndsData': [
    {'ownerWallId': wall['elementId'], 'end': 'Beginning'},
    {'ownerWallId': wall['elementId'], 'end': 'End'}
]}))
