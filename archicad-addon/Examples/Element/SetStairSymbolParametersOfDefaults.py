"""Gives the walking line of the Stair tool defaults another pen on the floor plan with SetStairSymbolParametersOfDefaults, then restores it."""
import aclib

def GetPen ():
    symbols = aclib.RunTapirCommand ('GetStairSymbolParametersOfDefaults', {})['symbols']
    for symbol in symbols:
        if symbol['view'] == 'FloorPlan' and symbol['symbol'] == 'WalkingLine':
            for parameter in symbol['parameters']:
                if parameter['name'] == 'walkingLinePenVisible':
                    return parameter['value']
    raise SystemExit ('The walking line of the Stair tool defaults has no walkingLinePenVisible parameter.')

def SetPen (pen):
    return aclib.RunTapirCommand ('SetStairSymbolParametersOfDefaults', {
        'symbols': [{'view': 'FloorPlan', 'symbol': 'WalkingLine', 'parameters': [{'name': 'walkingLinePenVisible', 'value': pen}]}]
    })

originalPen = GetPen ()
aclib.PrintJson (SetPen (originalPen % 255 + 1))
print ('Pen: {} -> {}'.format (originalPen, GetPen ()))
SetPen (originalPen)
