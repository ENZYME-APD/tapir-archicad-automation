#include "CommandProgress.hpp"
#include "SystemInput.hpp"
#include "TapirPalette.hpp"

#include <algorithm>

namespace {

// The CommandProgress that shows in the palette now; a command a batch runs (ExecuteCommands) gets none of its own.
const CommandProgress* activeProgress = nullptr;

constexpr std::chrono::milliseconds UpdateInterval (80);

GS::UniString FormatCount (UInt32 value)
{
    // 3240 -> "3,240", as the palette's other numbers.
    GS::UniString digits = GS::UniString::Printf ("%u", static_cast<unsigned> (value));
    GS::UniString result;
    const UInt32 length = digits.GetLength ();
    for (UInt32 i = 0; i < length; ++i) {
        if (i > 0 && (length - i) % 3 == 0) {
            result += ",";
        }
        result += digits.GetSubstring (i, 1);
    }
    return result;
}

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

void CommandProgress::Update (UInt32 done)
{
    GS::UniString text = what;
    if (total > 0) {
        text += ": " + FormatCount (std::min (done, total)) + " of " + FormatCount (total);
    }
    text += cancelled ? GS::UniString (" - stopped") : GS::UniString (" - Esc stops");
    const double fraction = total > 0 ? static_cast<double> (std::min (done, total)) / total : -1.0;
    shown = TapirPalette::ShowCommandProgress (text, fraction, cancelled) || shown;
}
