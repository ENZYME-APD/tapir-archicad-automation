#pragma once

#include "CommandBase.hpp"
#include "CommandProgress.hpp"

// What a long command answers when the user stopped it with Esc or the Stop button of the Tapir Palette
// while its CommandProgress ran.
//
// A reading command stops and returns what it has read, with "cancelled": true (#/CancelledFlag) added by
// AddCancelledField; a response the user did not stop is left as it was.
//
// A changing command returns APIERR_CANCEL from the body of its undoable command, so Archicad rolls its undo
// step back, and then answers CreateCancelledErrorResponse: an error that names the stop, never an execution
// result. A dry run, which changes nothing, answers the same.

inline void AddCancelledField (GS::ObjectState& response, const CommandProgress& progress)
{
    if (progress.IsCancelled ()) {
        response.Add ("cancelled", true);
    }
}

inline GS::ObjectState CreateCancelledErrorResponse (const CommandProgress& progress)
{
    const GS::UniString by = progress.CancelledBy () == "StopButton"
        ? GS::UniString ("the Stop button of the Tapir Palette")
        : GS::UniString ("Esc");
    return CreateErrorResponse (APIERR_CANCEL, "The command was stopped with " + by + " before it finished; nothing was changed.");
}
