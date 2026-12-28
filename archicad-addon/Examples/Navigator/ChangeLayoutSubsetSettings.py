"""Changes the ID prefix and numbering of a Layout Book subset with ChangeLayoutSubsetSettings.

Creates a subset with one layout first. The command moves the layout into a new subset with the new
settings and leaves the old subset empty; at the end the two subsets, the layout and its master are
deleted (from Archicad 29 on, before that they stay in the Layout Book).
"""
import aclib

subset = aclib.RunTapirCommand ('CreateLayoutSubset', {
    'subsetsData': [{'name': 'Tapir Example Subset', 'addOwnPrefix': True, 'ownPrefix': 'TA', 'numberingStyle': '001', 'startAt': 1}]
})['navigatorItems'][0]
layout = aclib.RunTapirCommand ('CreateLayout', {
    'layoutsData': [{'layoutName': 'Tapir Example Layout', 'masterLayoutName': 'Tapir Example Master', 'parentNavigatorItemId': subset['navigatorItemId']}]
})['databases'][0]

changed = aclib.RunTapirCommand ('ChangeLayoutSubsetSettings', {
    'subsets': [{'navigatorItemId': subset['navigatorItemId'], 'settings': {'ownPrefix': 'TB', 'numberingStyle': '01', 'startAt': 10}}]
})['subsets'][0]
aclib.PrintJson (changed)
aclib.PrintJson (aclib.RunTapirCommand ('GetLayoutSubsetSettings', {'navigatorItemIds': [{'navigatorItemId': changed['navigatorItemId']}]}))

# The two subsets, the layout and its master, created above, are deleted again.
master = aclib.RunTapirCommand ('GetLayoutSettings', {'layoutDatabaseIds': [{'databaseId': layout['databaseId']}]})['layoutSettings'][0]['masterNavigatorItemId']
aclib.RunTapirCommand ('DeleteNavigatorItems', {
    'navigatorItemIds': [{'navigatorItemId': changed['navigatorItemId']}, {'navigatorItemId': changed['oldNavigatorItemId']}, {'navigatorItemId': master}],
    'deleteSubsetContents': True
})
