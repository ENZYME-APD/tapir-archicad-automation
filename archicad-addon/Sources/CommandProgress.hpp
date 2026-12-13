#pragma once

#include "UniString.hpp"

#include <chrono>

// A running command's progress in the Tapir Palette, and the user's way to stop it (#2193). While it lives, the
// palette's Run button shows a ring with the percentage inside (or a spinning ring when total is 0), the script
// pop-up shows what runs, and the Favourite star is a red Stop button.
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
    // what: shown in the pop-up with the count, e.g. "Properties: 120 of 3,240". total 0: a single call Tapir
    // cannot count in, the ring spins. show false: nothing is shown and nothing stops the command.
    CommandProgress (const GS::UniString& what, UInt32 total, bool show = true);
    ~CommandProgress ();

    CommandProgress (const CommandProgress&) = delete;
    CommandProgress& operator= (const CommandProgress&) = delete;

    // Reports that done of total are done (any value when total is 0). Repaints and checks Esc and the Stop button
    // at most every 80 ms. Returns false once the user stopped the command; the command then stops at once and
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
