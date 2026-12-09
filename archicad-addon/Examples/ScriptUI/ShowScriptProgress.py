"""Shows the progress of a script's own loop in the Tapir Palette: a ring over the Run button that fills as the
walls are read, and a red Stop button that ends the loop early."""
import aclib

walls = aclib.RunTapirCommand ('GetElementsByType', {'elementType': 'Wall'})['elements']
for i, wall in enumerate (walls):
    progress = aclib.RunTapirCommand ('ShowScriptProgress', {'text': 'Reading walls', 'done': i, 'total': len (walls)})
    if progress['stopRequested']:
        print ('Stopped after {} of {} walls.'.format (i, len (walls)))
        break
    aclib.RunTapirCommand ('GetDetailsOfElements', {'elements': [wall]})
aclib.RunTapirCommand ('ShowScriptProgress', {'end': True})
