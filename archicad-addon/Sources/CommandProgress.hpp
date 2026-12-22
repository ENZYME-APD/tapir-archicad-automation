#pragma once

#include "UniString.hpp"

#include <chrono>

// The user's way to stop a running command (#2193). Every command shows the palette's spinner (BeginCommandSpinner
// in ArchicadSchemaCommand::Execute); while a CommandProgress lives, Step keeps it turning, and once the command
// has run for a second a red Stop button takes the Run button's place. Esc stops it from the start.
//
// A command keeps Archicad's main thread until it returns, so nothing reaches the palette by itself meanwhile:
// Step repaints it at once (DG::UserItem::Redraw with displayImmediately) and asks the operating system whether Esc
// was pressed or the Stop button clicked since the last step (SystemInput). When Archicad does not repaint the
// palette, Esc still stops the command.
//
// Use it in a loop the command runs itself:
//     CommandProgress progress ("Properties", elements.GetSize (), showProgress);
//     for (...) { ...; if (!progress.Step (i + 1)) break; }
//     if (progress.IsCancelled ()) response.Add ("cancelled", true);
class CommandProgress
{
public:
    // what: shown when no command began the spinner. total: the number of steps (0: a single call Tapir cannot
    // count in); the palette shows no count. show false: no Stop button and nothing stops the command.
    CommandProgress (const GS::UniString& what, UInt32 total, bool show = true);
    ~CommandProgress ();

    CommandProgress (const CommandProgress&) = delete;
    CommandProgress& operator= (const CommandProgress&) = delete;

    // Reports that done of total are done (any value when total is 0). Repaints and checks Esc and the Stop button
    // at most every 33 ms. Returns false once the user stopped the command; the command then stops at once and
    // returns what it has, with cancelled true (a changing command's undo step is rolled back by returning an error).
    bool Step (UInt32 done);

    bool IsCancelled () const { return cancelled; }
    // "Esc" or "StopButton" when IsCancelled, else empty.
    const GS::UniString& CancelledBy () const { return cancelledBy; }
    // Whether the palette was open to show it.
    bool IsShown () const { return shown; }

    // True while a CommandProgress lives (a command inside ExecuteCommands does not open a second one).
    static bool IsActive ();

private:
    GS::UniString what;
    UInt32        total;
    bool          show;
    bool          shown = false;
    bool          cancelled = false;
    GS::UniString cancelledBy;
    bool          nested = false;
    std::chrono::steady_clock::time_point lastUpdate;

    void Update (UInt32 done);
};
