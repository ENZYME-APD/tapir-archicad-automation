"""Prints the Element ID, layer and story of the walls of the project as a table, 100 rows at a time, then the
walls whose Element ID is empty."""
import aclib

columns = [{'field': 'ElementID'}, {'field': 'Layer'}, {'field': 'Story'}]
walls = {'types': ['Wall']}
offset = 0
while True:
    table = aclib.RunTapirCommand ('GetElementTable', {'columns': columns, 'filter': walls, 'offset': offset, 'limit': 100})
    if offset == 0:
        print ('{} walls'.format (table['totalRowCount']))
        print ('\t'.join (table['columns']))
    for row in table['rows']:
        print ('\t'.join (row))
    if 'nextOffset' not in table:
        break
    offset = table['nextOffset']

propertyIds = aclib.RunCommand ('API.GetPropertyIds', {'properties': [{'type': 'BuiltIn', 'nonLocalizedName': 'General_ElementID'}]})
withoutId = aclib.RunTapirCommand ('GetElementTable', {
    'columns': [{'field': 'Layer'}, {'field': 'Story'}],
    'filter': walls,
    'propertyCriteria': [{'propertyId': propertyIds['properties'][0]['propertyId'], 'operator': 'equals', 'value': ''}]
})
print ('{} walls without an Element ID'.format (withoutId['totalRowCount']))
