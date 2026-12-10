// The Tapir Palette's spinner (#2193): shows whenever Archicad works through Tapir. The text over the script pop-up
// says what runs and has a spinning ring at its right end; a red Stop button takes the Run button's place while what
// runs can be stopped. Nothing else moves. While a command keeps Archicad's main thread, the command's
// CommandProgress::Step repaints the palette at once (DG::UserItem::Redraw with displayImmediately); between commands
// a timer turns the ring, and ends the spinner a moment after the last command.

#include "TapirPalette.hpp"
#include "DGNativeContexts.hpp"
#include "Font.hpp"
#include "IParagraph.hpp"

#include <algorithm>
#include <cmath>

#if defined (WINDOWS)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

struct Rgb {
    unsigned char r, g, b;
};

constexpr Rgb RingTrackColor { 196, 214, 202 };
constexpr Rgb RingColor { 31, 157, 85 };       // Tapir green
constexpr Rgb StopColor { 211, 59, 47 };
constexpr Rgb StoppedColor { 160, 164, 170 };  // the Stop button once clicked
constexpr Rgb TextColor { 120, 124, 130 };     // readable on the light and the dark palette

constexpr double Pi = 3.14159265358979323846;
constexpr double TurnsPerSecond = 1.0;
constexpr float  RingRadius = 6.5f;
constexpr float  RingRight = 12.0f;            // from the ring's centre to the text item's right edge

// The ring turns this often between commands, and Step repaints at most this often (CommandProgress).
constexpr std::chrono::milliseconds TickInterval (33);
// The spinner stays this long after a command, so the next command of a chain finds it still there.
constexpr std::chrono::milliseconds GraceTime (1200);

void DrawArc (NewDisplay::NativeContext& context, float cx, float cy, float radius, double startTurn, double turns)
{
    const int segments = std::max (2, static_cast<int> (std::ceil (std::fabs (turns) * 72)));
    for (int i = 0; i <= segments; ++i) {
        const double angle = 2 * Pi * (startTurn + turns * i / segments) - Pi / 2;   // 0 is at the top, clockwise
        const float x = cx + radius * static_cast<float> (std::cos (angle));
        const float y = cy + radius * static_cast<float> (std::sin (angle));
        if (i == 0) {
            context.MoveTo (x, y);
        } else {
            context.LineTo (x, y);
        }
    }
}

TE::Font PaletteFont (double size, Int32 style)
{
    TE::Font font;
#if defined (WINDOWS)
    font.Set (size, style, "Segoe UI");
#else
    font.Set (size, style, "Helvetica Neue");
#endif
    return font;
}

#if defined (WINDOWS)
UINT_PTR progressTimer = 0;

VOID CALLBACK ProgressTimerProc (HWND, UINT, UINT_PTR, DWORD)
{
    TapirPalette::TickProgress ();
}
#endif

}

class TapirPalette::ProgressDrawer : public DG::UserItemObserver,
    public DG::PanelObserver
{
public:
    explicit ProgressDrawer (TapirPalette& palette) : palette (palette) {}

protected:
    virtual void UserItemUpdate (const DG::UserItemUpdateEvent& ev) override
    {
        NewDisplay::UserItemUpdateNativeContext context (ev);
        const ProgressState& progress = palette.progress;
        if (ev.GetSource () == &palette.progressStopItem) {
            // The Stop button, a square where the Run button's triangle is.
            const float cx = palette.progressStopItem.GetClientWidth () / 2.0f;
            const float cy = palette.progressStopItem.GetClientHeight () / 2.0f;
            const Rgb color = palette.ProgressStopped () ? StoppedColor : StopColor;
            context.FillRect (cx - 5.0f, cy - 5.0f, cx + 5.0f, cy + 5.0f, color.r, color.g, color.b);
            return;
        }
        if (ev.GetSource () != &palette.progressTextItem) {
            return;
        }
        const float width = palette.progressTextItem.GetClientWidth ();
        const float height = palette.progressTextItem.GetClientHeight ();
        context.SetForeColor (TextColor.r, TextColor.g, TextColor.b);
        context.DrawUIText (palette.ProgressText (), PaletteFont (11.0, TE::IFont::normal), TE::IParagraph::JustLeft,
            6.0, 0.0, width - 2.0f * RingRight - 2.0f, height, true);

        // The ring, where the pop-up's arrow is. Its angle comes from the time, so it turns at one speed however
        // often it is repainted.
        const float cx = width - RingRight;
        const float cy = height / 2.0f;
        const double seconds = std::chrono::duration<double> (std::chrono::steady_clock::now () - progress.spinStart).count ();
        const double turn = std::fmod (seconds * TurnsPerSecond, 1.0);
        context.SetLineCap (NewDisplay::LCT_Round);
        context.SetLineWidth (2.0f);
        context.SetForeColor (RingTrackColor.r, RingTrackColor.g, RingTrackColor.b);
        DrawArc (context, cx, cy, RingRadius, 0.0, 1.0);
        const Rgb arcColor = palette.ProgressStopped () ? StopColor : RingColor;
        context.SetForeColor (arcColor.r, arcColor.g, arcColor.b);
        DrawArc (context, cx, cy, RingRadius, turn, 0.3);
    }

    // A click on the Stop button while no command that can be stopped runs: it asks the script to stop (the next
    // ShowScriptProgress answers stopRequested), however long the script takes until that call. A second click on a
    // progress already stopped that no script updated for a minute takes it away: it is left over from a script that
    // ended without saying so. A click that waited in the queue while a command ran is not one on this button.
    virtual void UserItemMouseDown (const DG::UserItemMouseDownEvent& ev, bool* processed) override
    {
        ProgressState& progress = palette.progress;
        if (ev.GetSource () != &palette.progressStopItem || progress.commandStoppable || !progress.scriptShown) {
            return;
        }
        if (processed != nullptr) {
            *processed = true;
        }
        if (palette.IsJustAfterCommandProgress ()) {
            return;
        }
        constexpr std::chrono::seconds LeftOver (60);
        if (progress.scriptStopped && std::chrono::steady_clock::now () - progress.scriptUpdated > LeftOver) {
            EndScriptProgress ();
            return;
        }
        progress.scriptStopped = true;
        palette.progressStopItem.Redraw ();
        palette.progressTextItem.Redraw ();
    }

    // On the Mac the idle event turns the ring between commands.
    virtual void PanelIdle (const DG::PanelIdleEvent&) override
    {
        if (palette.progress.displayed) {
            TickProgress ();
        }
    }

private:
    TapirPalette& palette;
};

void TapirPalette::AttachProgressDrawer ()
{
    progressDrawer = new ProgressDrawer (*this);
    progressTextItem.Attach (*progressDrawer);
    progressStopItem.Attach (*progressDrawer);
    progressTextItem.Hide ();
    progressStopItem.Hide ();
#if !defined (WINDOWS)
    Attach (static_cast<DG::PanelObserver&> (*progressDrawer));
    EnableIdleEvent ();
#endif
}

void TapirPalette::DetachProgressDrawer ()
{
    StopProgressTimer ();
    if (progressDrawer != nullptr) {
        progressTextItem.Detach (*progressDrawer);
        progressStopItem.Detach (*progressDrawer);
#if !defined (WINDOWS)
        Detach (static_cast<DG::PanelObserver&> (*progressDrawer));
#endif
        delete progressDrawer;
        progressDrawer = nullptr;
    }
}

const GS::UniString& TapirPalette::ProgressText () const
{
    // A script's text stays while its commands run.
    return progress.scriptShown ? progress.scriptText : progress.commandText;
}

bool TapirPalette::ProgressStopped () const
{
    return progress.commandStoppable ? progress.commandStopped : (progress.scriptShown && progress.scriptStopped);
}

void TapirPalette::UpdateProgressDisplay (bool paintNow)
{
    const auto now = std::chrono::steady_clock::now ();
    const bool wantDisplay = progress.commandRunning || progress.scriptShown || now < progress.graceUntil;
    const bool wantStop = wantDisplay && (progress.commandStoppable || progress.scriptShown);

    if (wantDisplay && !progress.displayed) {
        progress.displayed = true;
        progress.spinStart = now;
        progressTextItem.Show ();
        scriptSelectionPopUp.Hide ();
        favouriteButton.Disable ();
        StartProgressTimer ();
    }
    if (wantStop && !progress.stopDisplayed) {
        progress.stopDisplayed = true;
        progressStopItem.Show ();
        runScriptButton.Hide ();
    } else if (!wantStop && progress.stopDisplayed) {
        progress.stopDisplayed = false;
        runScriptButton.Show ();
        progressStopItem.Hide ();
    }
    if (progress.displayed && !progress.stopDisplayed) {
        runScriptButton.Disable ();
    }
    if (!wantDisplay && progress.displayed) {
        progress.displayed = false;
        StopProgressTimer ();
        scriptSelectionPopUp.Show ();
        progressTextItem.Hide ();
        runScriptButton.Enable ();
        SetFavouriteButtonIcon ();
        return;
    }
    if (progress.displayed) {
        progress.lastPaint = now;
        progressTextItem.Redraw (true, paintNow);
        if (progress.stopDisplayed && paintNow) {
            progressStopItem.Redraw (true, true);
        }
    }
}

void TapirPalette::StartProgressTimer ()
{
#if defined (WINDOWS)
    if (progressTimer == 0) {
        progressTimer = SetTimer (nullptr, 0, static_cast<UINT> (TickInterval.count ()), ProgressTimerProc);
    }
#endif
}

void TapirPalette::StopProgressTimer ()
{
#if defined (WINDOWS)
    if (progressTimer != 0) {
        KillTimer (nullptr, progressTimer);
        progressTimer = 0;
    }
#endif
}

void TapirPalette::TickProgress ()
{
    if (!HasInstance ()) {
        return;
    }
    TapirPalette& palette = *instance;
    if (!palette.progress.displayed) {
        palette.StopProgressTimer ();
        return;
    }
    // Between commands Archicad paints at once after this; while one runs (a timer only fires when the command
    // lets Archicad read its messages) Step repaints.
    palette.UpdateProgressDisplay (false);
}

void TapirPalette::BeginCommandSpinner (const GS::UniString& commandName)
{
    if (!HasInstance () || !instance->IsVisible ()) {
        return;
    }
    TapirPalette& palette = *instance;
    ProgressState& progress = palette.progress;
    const GS::UniString text = "Working: " + commandName;
    const bool changed = !progress.displayed || (!progress.scriptShown && text != progress.commandText);
    progress.commandRunning = true;
    progress.commandText = text;
    progress.commandStoppable = false;
    progress.commandStopped = false;
    if (changed) {
        // A command that keeps the main thread long and never calls Step shows at least this, with the ring still.
        palette.UpdateProgressDisplay (true);
    }
}

void TapirPalette::EndCommandSpinner ()
{
    if (!HasInstance ()) {
        return;
    }
    TapirPalette& palette = *instance;
    ProgressState& progress = palette.progress;
    if (!progress.commandRunning) {
        return;
    }
    progress.commandRunning = false;
    progress.commandStoppable = false;
    progress.commandStopped = false;
    progress.graceUntil = std::chrono::steady_clock::now () + GraceTime;
    if (progress.displayed) {
        palette.UpdateProgressDisplay (false);
    }
}

bool TapirPalette::ShowCommandProgress (const GS::UniString& what, bool stopped)
{
    if (!HasInstance () || !instance->IsVisible ()) {
        return false;
    }
    TapirPalette& palette = *instance;
    ProgressState& progress = palette.progress;
    if (!progress.commandRunning) {
        progress.commandText = "Working: " + what;   // not a command's (none runs Step outside one so far)
    }
    const bool firstStep = !progress.commandStoppable;
    progress.commandStoppable = true;
    progress.commandStopped = stopped;
    if (firstStep) {
        palette.progressStopItem.Redraw ();   // shown below, or already shown for a script
    }
    palette.UpdateProgressDisplay (true);
    return true;
}

void TapirPalette::EndCommandProgress ()
{
    if (!HasInstance ()) {
        return;
    }
    TapirPalette& palette = *instance;
    ProgressState& progress = palette.progress;
    if (!progress.commandStoppable) {
        return;
    }
    progress.commandStoppable = false;
    progress.commandStopped = false;
    progress.commandProgressEnded = std::chrono::steady_clock::now ();
    if (!progress.commandRunning) {
        progress.graceUntil = progress.commandProgressEnded + GraceTime;
    }
    palette.progressStopItem.Redraw ();
    palette.UpdateProgressDisplay (false);
}

bool TapirPalette::ShowScriptProgress (const GS::UniString& text, bool& stopRequested)
{
    stopRequested = false;
    if (!HasInstance () || !instance->IsVisible ()) {
        return false;
    }
    TapirPalette& palette = *instance;
    ProgressState& progress = palette.progress;
    stopRequested = progress.scriptShown && progress.scriptStopped;
    if (!progress.scriptShown) {
        progress.scriptShown = true;
        progress.scriptStopped = false;
    }
    progress.scriptText = text;
    progress.scriptUpdated = std::chrono::steady_clock::now ();
    // No command keeps the main thread between a script's commands, so a normal repaint follows at once.
    palette.UpdateProgressDisplay (false);
    return true;
}

void TapirPalette::EndScriptProgress ()
{
    if (!HasInstance () || !instance->progress.scriptShown) {
        return;
    }
    TapirPalette& palette = *instance;
    ProgressState& progress = palette.progress;
    progress.scriptShown = false;
    progress.scriptStopped = false;
    progress.scriptText.Clear ();
    progress.graceUntil = std::chrono::steady_clock::now ();   // ends now, unless a command runs
    palette.UpdateProgressDisplay (false);
}

bool TapirPalette::GetStopButtonScreenRect (double& left, double& top, double& right, double& bottom)
{
    if (!HasInstance ()) {
        return false;
    }
    const ProgressState& progress = instance->progress;
    if (!progress.stopDisplayed || !progress.commandStoppable || progress.commandStopped) {
        return false;
    }
    // The whole Stop item, where the Run button is.
    const DG::NativeRect rect = instance->progressStopItem.GetNativeRectInScreenSpace ();
    left = rect.GetLeft ().GetValue ();
    right = rect.GetRight ().GetValue ();
    top = rect.GetTop ().GetValue ();
    bottom = rect.GetBottom ().GetValue ();
    return true;
}

bool TapirPalette::IsJustAfterCommandProgress () const
{
    // The queued click arrives as soon as Archicad reads its input again, well within this.
    constexpr std::chrono::milliseconds QueuedClickWindow (750);
    return progress.commandProgressEnded != std::chrono::steady_clock::time_point () &&
        std::chrono::steady_clock::now () - progress.commandProgressEnded < QueuedClickWindow;
}
