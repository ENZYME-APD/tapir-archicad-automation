"""Creates an A3 landscape master layout without a layout on it with CreateMasterLayouts, draws a title block frame on it, then deletes it again.

The databaseId it returns is what the 2D creation commands take to draw on the master layout.
"""
import aclib

created = aclib.RunTapirCommand ('CreateMasterLayouts', {
    'masterLayoutsData': [{
        'name': 'Tapir Example Master A3',
        'paperWidth': 420.0,
        'paperHeight': 297.0,
        'leftMargin': 10.0,
        'topMargin': 10.0,
        'rightMargin': 10.0,
        'bottomMargin': 10.0
    }]
})
aclib.PrintJson (created)

master = created['databases'][0]
if 'databaseId' in master:
    # Layout coordinates are in meters on the paper: a 400 x 277 mm frame.
    aclib.PrintJson (aclib.RunTapirCommand ('CreatePolylines', {
        'databaseId': master['databaseId'],
        'polylinesData': [{
            'coordinates': [
                {'x': 0.0, 'y': 0.0}, {'x': 0.40, 'y': 0.0},
                {'x': 0.40, 'y': 0.277}, {'x': 0.0, 'y': 0.277}, {'x': 0.0, 'y': 0.0}
            ]
        }]
    }))

    # Clean up.
    if 'navigatorItemId' in master:
        aclib.RunTapirCommand ('DeleteNavigatorItems', {
            'navigatorItemIds': [{'navigatorItemId': master['navigatorItemId']}]
        })
