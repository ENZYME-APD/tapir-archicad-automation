"""Creates a temporary graphic override combination and renames it with ModifyGraphicOverrideCombinations.

The script deletes the combination and its rule again at the end. The script uses structured conditions and a rule group, so it requires Archicad 27 or later. On Archicad 25 and 26 the command itself works: give the criterion as criterionXML, without a rule group.
"""
import aclib

rule = aclib.RunTapirCommand ('CreateGraphicOverrideRules', {
    'graphicOverrideRules': [{'name': 'Tapir Example Rule', 'ruleGroupName': 'Tapir Examples', 'criterion': {'elementType': 'Wall'}, 'style': {'lineMarkerTextPen': 20}}]
})['graphicOverrideRuleIds'][0]
if 'error' in rule:
    raise SystemExit ('Could not create the rule: ' + rule['error']['message'])
combination = aclib.RunTapirCommand ('CreateGraphicOverrideCombinations', {
    'graphicOverrideCombinations': [{'name': 'Tapir Example Combination', 'graphicOverrideRuleIds': [rule]}]
})['graphicOverrideCombinationIds'][0]
if 'error' in combination:
    raise SystemExit ('Could not create the combination: ' + combination['error']['message'])

aclib.PrintJson (aclib.RunTapirCommand ('ModifyGraphicOverrideCombinations', {
    'graphicOverrideCombinations': [{
        'graphicOverrideCombinationId': combination['graphicOverrideCombinationId'],
        'name': 'Tapir Example Combination Renamed'
    }]
}))

aclib.RunTapirCommand ('DeleteGraphicOverrideCombinations', {'graphicOverrideCombinationIds': [combination]})
aclib.RunTapirCommand ('DeleteGraphicOverrideRules', {'graphicOverrideRuleIds': [rule]})
aclib.RunTapirCommand ('DeleteGraphicOverrideRuleGroups', {'ruleGroupNames': ['Tapir Examples']})
