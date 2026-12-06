"""Shows what the project holds: the number of elements per type, story, layer and renovation status, then the
classifications of the elements visible in 3D."""
import aclib

summary = aclib.RunTapirCommand ('GetModelSummary', {})
print ('{} elements in the project.'.format (summary['elementCount']))
for typeCount in summary['byType']:
    print ('  {}: {}'.format (typeCount['elementType'], typeCount['count']))

aclib.PrintJson (aclib.RunTapirCommand ('GetModelSummary', {'filters': ['IsVisibleIn3D'], 'includeClassifications': True}))
