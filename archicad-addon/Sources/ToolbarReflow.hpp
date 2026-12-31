#pragma once

#include "GSRoot.hpp"

// Archicad's toolbars along the top of its window, laid out again when the window changes size, as the lines of a text
// are: in the user's order, each row filled before the next one starts.
//
// Archicad moves the toolbars that no longer fit a narrower window down to new rows, and leaves them there when the
// window is wide again, so every resize left more, half empty rows. Windows only, as on the Mac the
// toolbars are not docked in one window, and from Archicad 30 on: the API of older versions does not list the docked bars.
// Only a new width moves a bar, so rows the user changes by hand stay until then.
//
// "Fit Toolbars to the Window" in the palette's More menu turns it off (toolbarsFitWindow of config.json,
// Config::ToolbarsFitWindow).
namespace ToolbarReflow {

// Follows the size of Archicad's window from now on.
void Start ();

// Whether this Archicad lets Tapir arrange its toolbars.
bool IsAvailable ();

// Arranges them now, when the user turned it on: not only at the next resize.
void ArrangeNow ();

// Saves the order of the toolbars for the next start, as the user may have moved some since the last resize.
void KeepOrder ();

// Must run before the add-on is unloaded: Archicad's window calls into it.
void Stop ();

}
