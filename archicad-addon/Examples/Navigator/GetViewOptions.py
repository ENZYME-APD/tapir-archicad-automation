"""Prints the model view options and on-screen view options of the current plan window with GetViewOptions."""
import aclib

viewOptions = aclib.RunTapirCommand ('GetViewOptions')
print ('Model view option combination index:', viewOptions['modelViewOptionIndex'])

# With includeGDLOptions the library part settings come along too, a long list.
gdlOptions = aclib.RunTapirCommand ('GetViewOptions', {'includeGDLOptions': True})['viewOptions']['gdlOptions']
for optionSet in gdlOptions:
    print ('Library part settings:', optionSet['name'], len (optionSet['parameters']), 'parameters')
