"""Manual test: a Drawing placed on a layout that was never opened, then the layout deleted, 10 times.

Run it in a new, empty, untitled Archicad project (it refuses any other), with its port:

    python test_layout_drawing_delete_cycles.py --port 19724 [--cycles 10]

Each cycle makes two layouts, places Drawings on both with one CreateDrawings call through
layoutDatabaseId without opening them, and checks that each layout holds only its own Drawings,
that the front window and the current database are still the ones from before, and that the layout
made at the start still holds only its own Drawing. Then it deletes one layout unopened and the
other while it is in the front window. The cycles start from the floor plan and from the open
first layout in turn, with and without an anchorPoint (which takes a second undo step).

Before the fix CreateDrawings switched windows inside its undoable command and put back only the
current database, not the window. Exit code 0 when every check passed and Archicad still answers.
"""
import os
import sys

sys.path.insert (0, os.path.join (os.path.dirname (__file__), '..'))
import aclib  # noqa: E402

aclib.printCommands = False
aclib.raiseOnError = True
aclib.timeout = 120
Run = aclib.RunTapirCommand

if '--port' not in ' '.join (sys.argv):
    raise SystemExit ('Give the port of the empty test project with --port.')
if not Run ('GetProjectInfo')['isUntitled']:
    raise SystemExit ('This test deletes layouts: run it in a new, untitled project only.')
cycles = int (sys.argv[sys.argv.index ('--cycles') + 1]) if '--cycles' in sys.argv else 10

failures = []
passed = 0

def Check (name, value, expected):
    global passed
    if value == expected:
        passed += 1
    else:
        failures.append (name)
        print ('FAILED {}\n    got      {}\n    expected {}'.format (name, value, expected), flush = True)

def Guid (item, key):
    return item[key]['guid']

def Elements (databaseGuid = None):
    params = {} if databaseGuid is None else {'databases': [{'databaseId': {'guid': databaseGuid}}]}
    return sorted (Guid (e, 'elementId') for e in Run ('GetAllElements', params)['elements'])

def FrontDatabase ():
    return Guid (Run ('GetCurrentWindowType'), 'databaseId')

def OpenDatabase (guid):
    Check ('open ' + guid, Run ('ChangeWindow', {'databaseId': {'guid': guid}}).get ('success'), True)

def NavigatorItems (tree):
    for child in tree.get ('children', []):
        yield child['navigatorItem']
        yield from NavigatorItems (child['navigatorItem'])

def NavigatorItemsOf (mapId):
    return list (NavigatorItems (Run ('GetNavigatorItemTree', {'navigatorMapId': mapId})['navigatorItemTree']))

def CreateLayouts (names):
    result = Run ('CreateLayout', {'layoutsData': [
        {'layoutName': name, 'masterLayoutName': 'Tapir cycle master', 'paperWidth': 420, 'paperHeight': 297} for name in names]})
    return [Guid (d, 'databaseId') for d in result['databases']]

def Drawing (source, layout, x, anchor):
    item = {'navigatorItemId': source, 'layoutDatabaseId': {'guid': layout}, 'position': {'x': x, 'y': 0.1}}
    if anchor:
        item['anchorPoint'] = 'Center'
    return item

def CreateDrawings (items):
    return [Guid (e, 'elementId') if 'elementId' in e else e for e in Run ('CreateDrawings', {'drawingsData': items})['elements']]

worksheet = Run ('CreateWorksheets', {'worksheetsData': [{'name': 'Tapir cycle source', 'referenceId': 'TCY'}]})['databases'][0]
Run ('CreatePolylines', {'databaseId': worksheet['databaseId'], 'polylinesData': [
    {'coordinates': [{'x': 0, 'y': 0}, {'x': 4, 'y': 0}, {'x': 4, 'y': 3}]}]})
source = worksheet['navigatorItemId']

Run ('ChangeWindow', {'windowType': 'FloorPlan'})
floorPlan = FrontDatabase ()
floorPlanElements = Elements (floorPlan)

[first] = CreateLayouts (['Tapir cycle first'])
firstDrawing = CreateDrawings ([Drawing (source, first, 0.05, False)])
Check ('first layout: only its own Drawing', Elements (first), firstDrawing)

for cycle in range (1, cycles + 1):
    at = 'cycle {}: '.format (cycle)
    start, startElements = (floorPlan, floorPlanElements) if cycle % 2 else (first, firstDrawing)
    OpenDatabase (start)
    anchor = cycle % 4 in (0, 3)

    names = ['Tapir cycle {} {}'.format (cycle, c) for c in 'AB']
    a, b = CreateLayouts (names)
    # The items of the two layouts are mixed on purpose: the answer keeps their order.
    drawings = CreateDrawings ([Drawing (source, a, 0.05, anchor), Drawing (source, b, 0.05, anchor), Drawing (source, a, 0.2, False)])

    Check (at + 'the front window is the one from before', FrontDatabase (), start)
    Check (at + 'the current database is the one from before', Elements (), startElements)
    Check (at + 'layout A: only its own Drawings', Elements (a), sorted ([drawings[0], drawings[2]], key = str))
    Check (at + 'layout B: only its own Drawing', Elements (b), [drawings[1]])
    Check (at + 'first layout: only its own Drawing', Elements (first), firstDrawing)

    ids = {i['name']: i['navigatorItemId'] for i in NavigatorItemsOf ('LayoutBook')}
    deleted = Run ('DeleteNavigatorItems', {'navigatorItemIds': [{'navigatorItemId': ids[names[0]]}]})['executionResults']
    Check (at + 'delete layout A, not open', [r.get ('success') for r in deleted], [True])

    OpenDatabase (b)
    Check (at + 'open layout B: only its own Drawing', Elements (), [drawings[1]])
    deleted = Run ('DeleteNavigatorItems', {'navigatorItemIds': [{'navigatorItemId': ids[names[1]]}]})['executionResults']
    Check (at + 'delete layout B, in the front window', [r.get ('success') for r in deleted], [True])
    Check (at + 'the floor plan is in front after deleting the open layout', FrontDatabase (), floorPlan)
    Check (at + 'the floor plan is the current database', Elements (), floorPlanElements)

    left = [i['name'] for i in NavigatorItemsOf ('LayoutBook') if i['name'] in names]
    Check (at + 'both layouts are gone', left, [])
    OpenDatabase (first)
    Check (at + 'first layout after the deletions', Elements (), firstDrawing)
    print ('cycle {} of {} done'.format (cycle, cycles), flush = True)

OpenDatabase (floorPlan)
Run ('GetAddOnVersion')
print ('{} checks passed, {} failed, {} cycles, Archicad still answers.'.format (passed, len (failures), cycles))
sys.exit (1 if failures else 0)
