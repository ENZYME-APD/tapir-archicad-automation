"""Lists the modal dialogs and alerts open in Archicad with GetBlockingDialogs, with their title, texts and buttons, and says which one waits for the user."""
import aclib

response = aclib.RunTapirCommand ('GetBlockingDialogs')
aclib.PrintJson (response)

for dialog in response['dialogs']:
    buttons = ', '.join (button['text'] for button in dialog['buttons'])
    print (f"Archicad waits for an answer in '{dialog['title']}': {buttons}")
