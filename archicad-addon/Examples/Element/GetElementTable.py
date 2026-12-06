"""Prints the Element ID, type, layer and story of the elements of the project as a table, 100 rows at a
time."""
import aclib

columns = [{'field': 'ElementID'}, {'field': 'ElementType'}, {'field': 'Layer'}, {'field': 'Story'}]
offset = 0
while True:
    table = aclib.RunTapirCommand ('GetElementTable', {'columns': columns, 'offset': offset, 'limit': 100})
    if offset == 0:
        print ('{} elements'.format (table['totalRowCount']))
        print ('\t'.join (table['columns']))
    for row in table['rows']:
        print ('\t'.join (row))
    if 'nextOffset' not in table:
        break
    offset = table['nextOffset']
