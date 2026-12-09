"""Creates a temporary graphic override rule and deletes it again with DeleteGraphicOverrideRules.

The script uses structured conditions and a rule group, so it requires Archicad 27 or later. On Archicad 25 and 26 the command itself works: give the criterion as criterionXML, without a rule group.
"""
import aclib

created = aclib.RunTapirCommand ('CreateGraphicOverrideRules', {
    'graphicOverrideRules': [{'name': 'Tapir Example Rule To Delete', 'ruleGroupName': 'Tapir Examples', 'criterion': {'elementType': 'Wall'}, 'style': {'lineMarkerTextPen': 20}}]
})['graphicOverrideRuleIds']

aclib.PrintJson (aclib.RunTapirCommand ('DeleteGraphicOverrideRules', {
    'graphicOverrideRuleIds': [rule for rule in created if 'graphicOverrideRuleId' in rule]
}))

aclib.RunTapirCommand ('DeleteGraphicOverrideRuleGroups', {'ruleGroupNames': ['Tapir Examples']})
