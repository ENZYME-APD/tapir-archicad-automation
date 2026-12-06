"""Shows what the project holds: the number of elements per type, story, layer and renovation status, then the
classifications of the elements visible in 3D, and how many distinct Element IDs there are."""
import aclib

summary = aclib.RunTapirCommand ('GetModelSummary', {})
print ('{} elements in the project.'.format (summary['elementCount']))
for typeCount in summary['byType']:
    print ('  {}: {}'.format (typeCount['elementType'], typeCount['count']))

aclib.PrintJson (aclib.RunTapirCommand ('GetModelSummary', {'filters': ['IsVisibleIn3D'], 'includeClassifications': True}))

propertyIds = aclib.RunCommand ('API.GetPropertyIds', {'properties': [{'type': 'BuiltIn', 'nonLocalizedName': 'General_ElementID'}]})
byElementId = aclib.RunTapirCommand ('GetModelSummary', {'groupByProperties': [{'propertyId': propertyIds['properties'][0]['propertyId']}]})['byProperty'][0]
print ('{} distinct Element IDs, {} elements without one.'.format (byElementId['distinctValueCount'], byElementId['blank']['count']))
