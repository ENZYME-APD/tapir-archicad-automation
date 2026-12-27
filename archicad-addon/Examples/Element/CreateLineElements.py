"""Creates a 6 m long cut line with a filled arrowhead at its end with CreateLineElements.

The pen, line type, Line Category, layer and arrowheads come from the Line tool defaults
unless given. The lineCategory is Drafting, Cut or SkinSeparator, as in the Line tool's
settings. An arrowhead given is shown unless its 'visible' is False; its size is in mm.
Before Archicad 29 both ends share one arrowhead type, size and pen.
"""
import aclib

aclib.PrintJson (aclib.RunTapirCommand ('CreateLineElements', {'linesData': [{
    'begCoordinate': {'x': 0.0, 'y': 0.0},
    'endCoordinate': {'x': 6.0, 'y': 0.0},
    'lineCategory': 'Cut',
    'startArrow': {'visible': False},
    'endArrow': {'type': 'FullArrow30', 'size': 3.0}
}]}))
