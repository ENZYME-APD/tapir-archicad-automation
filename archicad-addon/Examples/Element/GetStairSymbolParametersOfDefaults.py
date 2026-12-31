"""Lists the symbols of the Stair tool defaults and their library parts with GetStairSymbolParametersOfDefaults."""
import aclib

for symbol in aclib.RunTapirCommand ('GetStairSymbolParametersOfDefaults', {})['symbols']:
    print (symbol['view'], symbol['symbol'], symbol.get ('libPart', {}).get ('name'), len (symbol['parameters']), 'parameters')
