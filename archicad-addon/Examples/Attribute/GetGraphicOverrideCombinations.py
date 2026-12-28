"""Lists every graphic override combination of the project with the rules it contains with GetGraphicOverrideCombinations.
"""
import aclib

aclib.PrintJson (aclib.RunTapirCommand ('GetGraphicOverrideCombinations'))
