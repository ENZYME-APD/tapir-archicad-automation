#pragma once

// What the keyboard and the mouse did, asked of the operating system directly (#2193). A Tapir command keeps
// Archicad's main thread until it returns, so a key press or a click made meanwhile waits in the message queue and
// never reaches the add-on's dialogs; CommandProgress asks here instead, after each step of the command.
//
// Kept apart from the GS and DG headers: windows.h and the macOS ApplicationServices headers define names those
// headers use too.
namespace SystemInput {

// Forgets the key presses and clicks made before now, so that only those made while a command runs count.
void Reset ();

// Whether Esc was pressed since the last Reset or call, while Archicad was the application in front (on macOS:
// whether it is down now, while Archicad is in front).
bool WasEscPressed ();

// Whether the left mouse button was pressed since the last Reset or call with the pointer inside the rectangle,
// given in screen coordinates as DG gives an item's (DG::Item::GetNativeRectInScreenSpace). On macOS only while
// Archicad is in front.
bool WasClickedIn (double left, double top, double right, double bottom);

}
