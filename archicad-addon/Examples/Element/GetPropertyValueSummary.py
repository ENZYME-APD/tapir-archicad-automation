"""Lists the Element IDs used by more than one element (duplicates), with a few of the elements that share each,
and how many elements have no ID at all."""
import aclib

propertyIds = aclib.RunCommand ('API.GetPropertyIds', {'properties': [{'type': 'BuiltIn', 'nonLocalizedName': 'General_ElementID'}]})
elementIdProperty = propertyIds['properties'][0]['propertyId']

summary = aclib.RunTapirCommand ('GetPropertyValueSummary', {
    'properties': [{'propertyId': elementIdProperty}],
    'minCount': 2,
    'samplesPerValue': 3
})['propertyValueSummaries'][0]

print ('{} elements, {} without an Element ID.'.format (summary['elementCount'], summary['blank']['count']))
for value in summary['values']:
    print ('  "{}" is used by {} elements'.format (value['value'], value['count']))
