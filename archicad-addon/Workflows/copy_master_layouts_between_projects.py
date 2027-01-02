"""Copies master layouts, with their lines, polylines, arcs, circles, hatches and texts, from one open Archicad project to another.

The Archicad API cannot copy a master layout between projects the way the Organizer does: no
DevKit from 25 to 30 has a function that imports or merges anything from another project file
(see the limits page). So each master is rebuilt in the target, element by element (#4685):

1. In the source Archicad, GetDatabases finds the master layouts, GetLayoutSettings reads their
   paper size and margins, GetElementsInCreationOrder lists their elements and GetDetailsOfElements
   (readFromOtherDatabases) reads them.
2. In the target Archicad, CreateMasterLayouts makes each master, with no layout on it, and
   CreateLineElements, CreatePolylines, CreateArcs, CreateCircles, CreateHatches and CreateTexts draw
   the elements on it by its databaseId, in the order they were made in the source, so the ones of
   the same Display Order level stack the same way.

Kept: the geometry, pens (by index), Display Order, line categories and arrowheads, the text style
(the font by its name) and the text content. A text with an autotext keeps the autotext key
(`<PROJECTNAME>`, ...), so it shows the target project's value; such a text gets the style of the
whole text, not that of each run. Layers, line types, fills and building materials are matched by
name: an element whose attribute the target project has no attribute of that name for is not
copied. Not copied at all: drawings (a drawing shows a view of its own project), pictures,
figures, labels, dimensions, objects, splines and every other element type, an elliptical circle,
and the contour line weight override of a hatch, which Archicad does not keep. Everything that was
not copied is listed in the answer, with the reason.

A master layout of the same name in the target is left alone (--onConflict skip, the default), or
the copy gets a new name ("Title block (2)", --onConflict rename).

Each Archicad's Tapir add-on listens on its own port (19723, 19724, ...); the Tapir palette shows it.

    # Every master layout of the Archicad on port 19723 into the one on port 19724:
    python copy_master_layouts_between_projects.py --sourcePort 19723 --targetPort 19724

    # Only two of them, renaming them when the target has masters of the same name:
    python copy_master_layouts_between_projects.py --sourcePort 19723 --targetPort 19724 --masterLayout "A1 Title" "A3 Title" --onConflict rename

Version: needs Tapir 3.2.1 or later in the target (CreateMasterLayouts).
"""
import argparse
import sys
import aclib


ZERO_GUID = '00000000-0000-0000-0000-000000000000'

# Element type: the command that creates it and the name of its list parameter.
CREATE_COMMANDS = {
    'Line': ('CreateLineElements', 'linesData'),
    'PolyLine': ('CreatePolylines', 'polylinesData'),
    'Arc': ('CreateArcs', 'arcsData'),
    'Circle': ('CreateCircles', 'circlesData'),
    'Hatch': ('CreateHatches', 'hatchesData'),
    'Text': ('CreateTexts', 'textsData'),
}

# The details each creation command takes back with the same key.
LINE_KEYS = ['roomSeparator', 'linePenIndex', 'lineCategory', 'startArrow', 'endArrow', 'linkedArrowAttributes']
COPIED_KEYS = {
    'Line': ['begCoordinate', 'endCoordinate'] + LINE_KEYS,
    'PolyLine': ['coordinates', 'arcs', 'drawSegmentMode'] + LINE_KEYS,
    'Arc': ['origin', 'radius', 'begAngle', 'endAngle', 'angle', 'ratio', 'reflected'] + LINE_KEYS,
    'Circle': ['origin', 'radius', 'roomSeparator', 'linePenIndex', 'lineCategory'],
    'Hatch': ['coordinates', 'arcs', 'holes', 'contourPenIndex', 'fillPenIndex', 'fillBackgroundPenIndex',
              'foregroundColor', 'backgroundColor', 'roomSpecial', 'showArea', 'areaTextPen', 'areaTextSize',
              'areaTextLeaderLine', 'fillOrientation', 'fillCategory'],
}

# Attribute ids of the details, matched by name: key: attribute type.
ATTRIBUTE_KEYS = {
    'lineTypeId': 'Line',
    'contourLineTypeId': 'Line',
    'fillId': 'Fill',
    'buildingMaterialId': 'BuildingMaterial',
}

# Read-only style fields of a text, which CreateTexts does not take.
TEXT_STYLE_READ_ONLY = ['lineCount', 'boxWidth', 'boxHeight', 'nonBreaking']


def RunOn (port, command, parameters = None):
    aclib.port = port
    return aclib.RunTapirCommand (command, parameters, debug = False)


def Fail (message):
    sys.exit ('Error: ' + message)


def MasterLayouts (port):
    """Name: databaseId of every master layout of the Archicad on port."""
    result = RunOn (port, 'GetDatabases', {'types': ['MasterLayout']})
    if result is None or 'databases' not in result:
        Fail ('cannot list the master layouts of the Archicad on port {}.'.format (port))
    return {database['name']: database['databaseId'] for database in result['databases'] if 'name' in database}


class Attributes:
    """The attributes of one project, by id (guid), by index and by name."""

    def __init__ (self, port):
        self.byGuid = {}
        self.byName = {}
        self.layerNameByIndex = {}
        self.layerIndexByName = {}
        for attributeType in ('Layer', 'Line', 'Fill', 'BuildingMaterial'):
            result = RunOn (port, 'GetAttributesByType', {'attributeType': attributeType})
            if result is None or 'attributes' not in result:
                Fail ('cannot read the {} attributes of the Archicad on port {}.'.format (attributeType, port))
            for attribute in result['attributes']:
                guid = attribute['attributeId']['guid']
                self.byGuid[(attributeType, guid)] = attribute['name']
                self.byName.setdefault ((attributeType, attribute['name']), guid)
                if attributeType == 'Layer':
                    self.layerNameByIndex[int (attribute['index'])] = attribute['name']
                    self.layerIndexByName.setdefault (attribute['name'], int (attribute['index']))


def MapAttribute (attributeType, guid, source, target):
    """The guid of the target's attribute with the name of the source's, or (None, reason)."""
    if guid == ZERO_GUID:
        return guid, None
    name = source.byGuid.get ((attributeType, guid))
    if name is None:
        return None, 'its {} attribute {} is not in the source project'.format (attributeType, guid)
    targetGuid = target.byName.get ((attributeType, name))
    if targetGuid is None:
        return None, 'the target project has no {} attribute named "{}"'.format (attributeType, name)
    return targetGuid, None


def TextData (details):
    data = {}
    style = {key: value for key, value in details.get ('style', {}).items () if key not in TEXT_STYLE_READ_ONLY}
    # A font index is the project's own; the name finds the same font in the target.
    if 'fontName' in style:
        style.pop ('fontIndex', None)
    data['style'] = style
    rawText = details.get ('rawText')
    if rawText is not None and rawText != details['text']:
        # The text holds an autotext: its key is written, so the target shows its own value.
        data['text'] = rawText
    elif details.get ('runs'):
        runs = []
        for run in details['runs']:
            run = dict (run)
            if 'fontName' in run:
                run.pop ('fontIndex', None)
            runs.append (run)
        data['runs'] = runs
    else:
        data['text'] = details['text']
    if details.get ('style', {}).get ('nonBreaking') is False and details.get ('width', 0) > 0:
        data['width'] = details['width']
    data['coordinate'] = {'x': details['position']['x'], 'y': details['position']['y'], 'z': 0.0}
    return data


def CreationData (element, source, target):
    """The creation data of one element read by GetDetailsOfElements, or (None, reason)."""
    elementType = element.get ('type')
    if elementType not in CREATE_COMMANDS:
        return None, '{} elements are not copied'.format (elementType)
    details = element['details']

    if elementType == 'Circle' and abs (details.get ('ratio', 1.0) - 1.0) > 1e-9:
        return None, 'an elliptical circle: CreateCircles makes only circles'

    if elementType == 'Text':
        data = TextData (details)
        data['floorIndex'] = int (element.get ('floorIndex', 0))
    else:
        data = {key: details[key] for key in COPIED_KEYS[elementType] if key in details}
        data['floorInd'] = element.get ('floorIndex', 0)
        attributeKeys = dict (ATTRIBUTE_KEYS)
        if elementType == 'Hatch':
            # CreateHatches makes a fill hatch from fillId alone and a building material hatch from
            # buildingMaterialId alone; given both, the new hatch would keep the tool's type.
            buildingMaterial = details.get ('buildingMaterialId', {}).get ('guid', ZERO_GUID)
            attributeKeys.pop ('fillId' if buildingMaterial != ZERO_GUID else 'buildingMaterialId')
        for key, attributeType in attributeKeys.items ():
            if key in details:
                guid, reason = MapAttribute (attributeType, details[key]['guid'], source, target)
                if guid is None:
                    return None, reason
                data[key] = {'guid': guid}

    layerName = source.layerNameByIndex.get (int (element['layerIndex']))
    if layerName is None:
        return None, 'its layer {} is not in the source project'.format (int (element['layerIndex']))
    layerIndex = target.layerIndexByName.get (layerName)
    if layerIndex is None:
        return None, 'the target project has no layer named "{}"'.format (layerName)
    data['layerIndex'] = layerIndex
    if 'drawIndex' in element:
        data['drawIndex'] = int (element['drawIndex'])
    return data, None


def ReadElements (sourcePort, databaseId):
    listed = RunOn (sourcePort, 'GetElementsInCreationOrder', {'databases': [{'databaseId': databaseId}]})
    if listed is None or 'elements' not in listed:
        return None
    elements = listed['elements']
    if not elements:
        return []
    read = RunOn (sourcePort, 'GetDetailsOfElements', {'elements': elements, 'readFromOtherDatabases': True})
    if read is None or 'detailsOfElements' not in read:
        return None
    return list (zip (elements, read['detailsOfElements']))


def CopyElements (targetPort, databaseId, elements, source, target, report):
    """Creates the elements in runs of the same type, keeping their order."""
    runs = []
    for elementId, element in elements:
        if 'error' in element or element.get ('fromOtherDatabase'):
            message = element.get ('error', {}).get ('message', 'it could not be read from the master layout')
            report['notCopied'].append ({'elementId': elementId['elementId'], 'type': element.get ('type'), 'reason': message})
            continue
        data, reason = CreationData (element, source, target)
        if data is None:
            report['notCopied'].append ({'elementId': elementId['elementId'], 'type': element.get ('type'), 'reason': reason})
            continue
        if runs and runs[-1][0] == element['type']:
            runs[-1][1].append ((elementId, data))
        else:
            runs.append ((element['type'], [(elementId, data)]))

    for elementType, items in runs:
        command, listName = CREATE_COMMANDS[elementType]
        result = RunOn (targetPort, command, {'databaseId': databaseId, listName: [data for _, data in items]})
        created = result.get ('elements') if result else None
        if created is None:
            message = (result or {}).get ('error', {}).get ('message', 'no answer')
            for elementId, _ in items:
                report['notCopied'].append ({'elementId': elementId['elementId'], 'type': elementType, 'reason': command + ' failed: ' + message})
            continue
        for (elementId, _), answer in zip (items, created):
            if 'elementId' in answer:
                report['copied'][elementType] = report['copied'].get (elementType, 0) + 1
            else:
                message = answer.get ('error', {}).get ('message', 'not created')
                report['notCopied'].append ({'elementId': elementId['elementId'], 'type': elementType, 'reason': command + ': ' + message})


def FreeName (name, taken):
    number = 2
    while '{} ({})'.format (name, number) in taken:
        number += 1
    return '{} ({})'.format (name, number)


def CopyMaster (args, name, sourceDatabaseId, targetMasters, source, target):
    report = {'sourceName': name, 'copied': {}, 'notCopied': []}

    targetName = name
    if name in targetMasters:
        if args.onConflict == 'skip':
            report['skipped'] = 'the target project already has a master layout named "{}"'.format (name)
            return report
        targetName = FreeName (name, targetMasters)
    report['targetName'] = targetName

    settings = RunOn (args.sourcePort, 'GetLayoutSettings', {'layoutDatabaseIds': [{'databaseId': sourceDatabaseId}]})
    setting = settings['layoutSettings'][0] if settings and settings.get ('layoutSettings') else {}
    if 'error' in setting or 'horizontalSize' not in setting:
        report['skipped'] = 'its paper size and margins could not be read'
        return report

    elements = ReadElements (args.sourcePort, sourceDatabaseId)
    if elements is None:
        report['skipped'] = 'its elements could not be read'
        return report

    created = RunOn (args.targetPort, 'CreateMasterLayouts', {'masterLayoutsData': [{
        'name': targetName,
        'paperWidth': setting['horizontalSize'],
        'paperHeight': setting['verticalSize'],
        'leftMargin': setting['leftMargin'],
        'topMargin': setting['topMargin'],
        'rightMargin': setting['rightMargin'],
        'bottomMargin': setting['bottomMargin']
    }]})
    master = created['databases'][0] if created and created.get ('databases') else {}
    if 'databaseId' not in master:
        report['skipped'] = 'CreateMasterLayouts failed: ' + master.get ('error', {}).get ('message', 'no answer')
        return report
    report['targetDatabaseId'] = master['databaseId']
    targetMasters[targetName] = master['databaseId']

    CopyElements (args.targetPort, master['databaseId'], elements, source, target, report)
    return report


def Main ():
    parser = argparse.ArgumentParser (description = 'Copies master layouts with their 2D elements between two open Archicad projects.')
    parser.add_argument ('--sourcePort', type = int, required = True, help = 'Port of the Archicad to copy from.')
    parser.add_argument ('--targetPort', type = int, required = True, help = 'Port of the Archicad to copy into.')
    parser.add_argument ('--masterLayout', nargs = '+', help = 'The names of the master layouts to copy. Default: every one.')
    parser.add_argument ('--onConflict', choices = ['skip', 'rename'], default = 'skip',
                         help = 'When the target has a master layout of the same name: leave it and copy nothing (skip, the default), or give the copy a new name (rename).')
    args, _ = parser.parse_known_args ()

    if args.sourcePort == args.targetPort:
        Fail ('the source and the target are the same Archicad.')

    aclib.port = args.targetPort
    aclib.RequireTapir ('3.2.1')

    sourceMasters = MasterLayouts (args.sourcePort)
    names = args.masterLayout if args.masterLayout else sorted (sourceMasters)
    missing = [name for name in names if name not in sourceMasters]
    if missing:
        Fail ('the source project has no master layout named {}.'.format (', '.join ('"{}"'.format (name) for name in missing)))

    targetMasters = MasterLayouts (args.targetPort)
    source = Attributes (args.sourcePort)
    target = Attributes (args.targetPort)

    reports = [CopyMaster (args, name, sourceMasters[name], targetMasters, source, target) for name in names]
    aclib.PrintJson ({'masterLayouts': reports})


if __name__ == '__main__':
    Main ()
