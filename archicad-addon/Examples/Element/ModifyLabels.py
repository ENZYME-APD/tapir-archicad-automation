"""Creates a wall with a text label, then changes the label's text, frame and arrow with ModifyLabels, and moves it.

Only the given fields change. A label is moved by giving its begCoordinate, midCoordinate and
endCoordinate moved by the same offset; begCoordinate alone re-points the leader line, endCoordinate
alone moves the text, and midCoordinate alone moves only the leader line's break point.
"""
import aclib

wall = aclib.RunTapirCommand ('CreateWalls', {'wallsData': [{
    'begCoordinate': {'x': 0.0, 'y': 0.0},
    'endCoordinate': {'x': 6.0, 'y': 0.0},
    'height': 3.0
}]})['elements'][0]

label = aclib.RunTapirCommand ('CreateLabels', {'labelsData': [{
    'parentElementId': wall['elementId'],
    'labelClass': 'Text',
    'text': 'Wall'
}]})['elements'][0]

details = aclib.RunTapirCommand ('GetDetailsOfElements', {'elements': [label]})['detailsOfElements'][0]['details']

def Moved (coordinate):
    return {'x': coordinate['x'] + 1.0, 'y': coordinate['y'] + 1.5}

aclib.PrintJson (aclib.RunTapirCommand ('ModifyLabels', {'labelsWithDetails': [{
    'elementId': label['elementId'],
    'text': 'Exterior wall',
    'leaderLine': {'framed': True, 'arrowType': 'FullCircle', 'arrowVisible': True},
    'begCoordinate': Moved (details['begCoordinate']),
    'midCoordinate': Moved (details['midCoordinate']),
    'endCoordinate': Moved (details['endCoordinate'])
}]}))
