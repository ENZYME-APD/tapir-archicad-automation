#include "CommandProgress.hpp"
#include "SystemInput.hpp"
#include "TapirPalette.hpp"

#include <algorithm>

namespace {

// The CommandProgress that shows in the palette now; a command a batch runs (ExecuteCommands) gets none of its own.
const CommandProgress* activeProgress = nullptr;

// Often enough for the ring to turn smoothly (its angle comes from the time, not from the steps), and the check of
// Esc and the Stop button costs microseconds.
constexpr std::chrono::milliseconds UpdateInterval (33);

}

CommandProgress::CommandProgress (const GS::UniString& what, UInt32 total, bool show)
    : what (what)
    , total (total)
    , show (show)
    , nested (activeProgress != nullptr)
    , lastUpdate (std::chrono::steady_clock::now () - UpdateInterval)
{
    if (!show || nested) {
        return;
    }
    activeProgress = this;
    SystemInput::Reset ();
    Update (0);
}

CommandProgress::~CommandProgress ()
{
    if (activeProgress == this) {
        activeProgress = nullptr;
        TapirPalette::EndCommandProgress ();
    }
}

bool CommandProgress::IsActive ()
{
    return activeProgress != nullptr;
}

bool CommandProgress::Step (UInt32 done)
{
    if (cancelled) {
        return false;
    }
    if (!show || nested) {
        return true;
    }
    const auto now = std::chrono::steady_clock::now ();
    if (now - lastUpdate < UpdateInterval && done < total) {
        return true;
    }
    lastUpdate = now;

    double left = 0, top = 0, right = 0, bottom = 0;
    if (SystemInput::WasEscPressed ()) {
        cancelled = true;
        cancelledBy = "Esc";
    } else if (TapirPalette::GetStopButtonScreenRect (left, top, right, bottom) && SystemInput::WasClickedIn (left, top, right, bottom)) {
        cancelled = true;
        cancelledBy = "StopButton";
    }
    Update (done);
    return !cancelled;
}

void CommandProgress::Update (UInt32 /*done*/)
{
    // No count and no percentage: the palette shows a spinner and what runs, and the Stop button.
    shown = TapirPalette::ShowCommandProgress (what, cancelled) || shown;
}
