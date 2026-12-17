"""Prints the renovation status (Existing, New or Demolished) of the first five editable walls with GetRenovationStatusOfElements.

Needs at least one editable Wall.
"""
import aclib

walls = aclib.RunTapirCommand ('GetElementsByType', {'elementType': 'Wall', 'filters': ['IsEditable']})['elements'][:5]
if not walls:
    raise SystemExit ('No editable wall in the project.')

aclib.PrintJson (aclib.RunTapirCommand ('GetRenovationStatusOfElements', {'elements': walls}))
