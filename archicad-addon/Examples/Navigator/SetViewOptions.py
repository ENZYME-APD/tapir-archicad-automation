"""Switches the fill handles of the current plan window and copies the model view options of a stored combination,
library part settings included, into it with SetViewOptions, then restores the original options.

Run it with a floor plan, section or elevation window in front.
"""
import aclib

original = aclib.RunTapirCommand ('GetViewOptions', {'includeGDLOptions': True})
showFillHandles = original['viewOptions']['onScreenViewOptions']['showFillHandles']

# Only the given option changes, the others keep their value.
aclib.PrintJson (aclib.RunTapirCommand ('SetViewOptions', {
    'viewOptions': {'onScreenViewOptions': {'showFillHandles': not showFillHandles}}
}))
aclib.RunTapirCommand ('GetViewOptions')

# The options of a stored combination can be written as they are read, also when they come from another
# project (save them to a file there): the window then uses them as Custom options. In another project
# the attribute indices (line types, fills, surfaces) may stand for other attributes. The answer names
# every option Archicad did not keep and every library part setting the project does not have.
combinations = aclib.RunTapirCommand ('GetModelViewOptionDetails')['modelViewOptionDetails']
if combinations:
    aclib.PrintJson (aclib.RunTapirCommand ('SetViewOptions', {
        'viewOptions': {
            'modelViewOptions': combinations[0]['modelViewOptions'],
            'gdlOptions': combinations[0]['gdlOptions']
        }
    }))

# Restore the original options. Archicad may renumber the model view option combinations when a
# window is switched to one, so the original combination is looked up by its name.
if original['modelViewOptionName']:
    combination = aclib.RunTapirCommand ('FindModelViewOption', {'name': original['modelViewOptionName']})
    aclib.PrintJson (aclib.RunTapirCommand ('SetViewOptions', {
        'modelViewOptionIndex': combination['index'],
        'viewOptions': {'onScreenViewOptions': original['viewOptions']['onScreenViewOptions']}
    }))
else:
    aclib.PrintJson (aclib.RunTapirCommand ('SetViewOptions', {
        'viewOptions': original['viewOptions']
    }))
