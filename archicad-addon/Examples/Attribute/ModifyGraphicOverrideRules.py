"""Creates a temporary graphic override rule, renames it and changes its pen with ModifyGraphicOverrideRules, then deletes it.

The script uses structured conditions and a rule group, so it requires Archicad 27 or later. On Archicad 25 and 26 the command itself works: give the criterion as criterionXML, without a rule group.
"""
import aclib

created = aclib.RunTapirCommand ('CreateGraphicOverrideRules', {
    'graphicOverrideRules': [{'name': 'Tapir Example Rule', 'ruleGroupName': 'Tapir Examples', 'criterion': {'elementType': 'Wall'}, 'style': {'lineMarkerTextPen': 20}}]
})['graphicOverrideRuleIds'][0]
if 'error' in created:
    raise SystemExit ('Could not create the rule: ' + created['error']['message'])

aclib.PrintJson (aclib.RunTapirCommand ('ModifyGraphicOverrideRules', {
    'graphicOverrideRules': [{
        'graphicOverrideRuleId': created['graphicOverrideRuleId'],
        'name': 'Tapir Example Rule Modified',
        'style': {'lineMarkerTextPen': 3}
    }]
}))

aclib.RunTapirCommand ('DeleteGraphicOverrideRules', {'graphicOverrideRuleIds': [created]})
aclib.RunTapirCommand ('DeleteGraphicOverrideRuleGroups', {'ruleGroupNames': ['Tapir Examples']})
