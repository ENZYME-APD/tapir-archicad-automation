"""
Live test for RenameNavigatorItem on a folder of the Project Map (Archicad 30 and later).

Archicad 30 lets users make folders in the Project Map (for sections, elevations, interior
elevations, worksheets, details and 3D documents), but the API cannot create one, so this
test is run by hand:

1. Open Archicad 30 on an empty, untitled project.
2. In the Navigator's Project Map, right-click Elevations and create a folder.
3. Optionally clone it to the View Map (or run CloneProjectMapItemToViewMap on it).
4. Run this script.

It renames the first folder it finds in the Project Map, checks the new name in a fresh read
of the tree (and in its clone folders in the View Map), sets a new ID, then gives the folder
its old name back.
"""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..'))
import aclib

def run(cmd, params=None):
    return aclib.RunTapirCommand(cmd, params or {}, debug=False)

passes = fails = 0

def check(label, expected, got):
    global passes, fails
    ok = (got == expected)
    if ok:
        passes += 1
    else:
        fails += 1
    print(f'  [{"PASS" if ok else "FAIL"}] {label}  (expected={expected!r}, got={got!r})')

def walk(item, depth=0):
    yield item, depth
    for child in item.get('children', []):
        yield from walk(child['navigatorItem'], depth + 1)

def tree(mapId):
    return run('GetNavigatorItemTree', {'navigatorMapId': mapId})['navigatorItemTree']

def find(mapId, guid):
    return next((n for n, _ in walk(tree(mapId)) if n['navigatorItemId']['guid'] == guid), None)

# Depth 0 is the hidden root of the Project Map (a FolderItem too), depth 1 the project item,
# depth 2 the groups (Elevations, Sections, ...): a user's folder is at depth 3 or deeper.
folder = next((n for n, depth in walk(tree('ProjectMap')) if depth >= 3 and n.get('type') == 'FolderItem'), None)
if folder is None:
    print('No folder in the Project Map. Create one by hand in Archicad 30 (see the docstring) and run again.')
    sys.exit(1)

guid = folder['navigatorItemId']['guid']
oldName = folder['name']
newName = oldName + ' (renamed by Tapir)'
print(f'TEST -- RenameNavigatorItem on the Project Map folder {oldName!r}')

r = run('RenameNavigatorItem', {'navigatorItemId': {'guid': guid}, 'newName': newName})
check('rename answers success', True, r.get('success'))
check('fresh read of the Project Map shows the new name', newName, (find('ProjectMap', guid) or {}).get('name'))
clones = [n for n, _ in walk(tree('PublicViewMap')) if (n.get('sourceNavigatorItemId') or {}).get('guid') == guid]
for clone in clones:
    check('a clone folder in the View Map follows', newName, clone.get('name'))
if not clones:
    print('  (no clone folder of it in the View Map, that part is skipped)')

r = run('RenameNavigatorItem', {'navigatorItemId': {'guid': guid}, 'newId': 'TAPIR-ID'})
check('new ID answers success', True, r.get('success'))

r = run('RenameNavigatorItem', {'navigatorItemId': {'guid': guid}, 'newName': oldName})
check('old name back', oldName, (find('ProjectMap', guid) or {}).get('name'))

print(f'\n{passes} passed, {fails} failed')
sys.exit(1 if fails else 0)
