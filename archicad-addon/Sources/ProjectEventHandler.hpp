#pragma once

#include "CommandBase.hpp"

// Archicad keeps one project event handler per add-on: a second
// ACAPI_ProjectOperation_CatchProjectEvent call replaces the first one. So every part of the
// add-on that needs project events is served by this one handler, installed once in Initialize:
// the element states of CaptureElementState (released when the project closes) and the
// notification clients of SetElementNotificationClient (window, floor and project events).
GSErrCode InstallProjectEventHandler ();

// Opens the Tapir Palette once, when the first project is created or opened (or, for an add-on loaded while a
// project is already open, at the next window change). Called from Initialize when Tapir starts for the first time
// on this computer, so a new user sees the palette without finding it in the Tapir menu (#4469).
void ShowPaletteWhenProjectOpens ();
