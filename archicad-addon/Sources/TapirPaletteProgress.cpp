// The Tapir Palette's spinner (#2193): shows whenever Archicad works through Tapir. In place of the script pop-up, in
// a frame like the pop-up's at rest, a text says what runs, with a spinning ring where the arrow was; a red Stop button takes the Run button's place while what
// runs can be stopped. Nothing else moves. While a command keeps Archicad's main thread, the command's
// CommandProgress::Step repaints the palette at once (DG::UserItem::Redraw with displayImmediately); between commands
// a timer turns the ring, and ends the spinner a moment after the last command.

#include "TapirPalette.hpp"
#include "ModelActivity.hpp"
#include "SystemInput.hpp"
#include "DGNativeContexts.hpp"
#include "DGUtility.hpp"
#include "ResourceIds.hpp"
#include "RS.hpp"
#ifdef ServerMainVers_2900
#include "AppearanceManager/DGAppearanceManager.hpp"
#include "AppearanceManager/DGColorCatalog.hpp"
#endif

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

// Colours of Archicad's dark mode table (the DevKit's SVG_ColorChange_Darkmode.json), light and dark, as for the
// palette's icons. The ring is the arc alone, the accent green #06A647 / #0CCA59: a grey track was too faint to see
// (1.8:1), and the arc has 3.2:1 / 4.6:1 to the frame's fill. Once stopped it is the Stop icon's red, #FF4114, on
// the light bar (3.1:1) and the orange #FD8014 on the dark one, where the red had 2.9:1.
struct ThemeColors {
    Rgb arc, stop;
};
constexpr ThemeColors LightColors { { 0x06, 0xA6, 0x47 }, { 0xFF, 0x41, 0x14 } };
#ifdef ServerMainVers_2900   // dark mode is read from Archicad 29 on (DG::IsDarkMode)
constexpr ThemeColors DarkColors { { 0x0C, 0xCA, 0x59 }, { 0xFD, 0x80, 0x14 } };
#endif

const ThemeColors& Colors ()
{
#ifdef ServerMainVers_2900
    return DG::IsDarkMode () ? DarkColors : LightColors;
#else
    return LightColors;
#endif
}

// The script pop-up's frame at rest, as Archicad draws it (measured on its screen): a 1 px border with corners of
// one pixel cut, one pixel inside the control, the bottom edge darker. Light: fill #FDFDFD, border #D0D0D0,
// bottom #BABABA. Dark: their counterparts in the dark mode table (#FAFAFA, #D0D0D0 and #BFBFBF become #424242,
// #4B4B4B and #404040).
struct FrameColors {
    Rgb fill, border, bottom;
};
constexpr FrameColors LightFrame { { 0xFD, 0xFD, 0xFD }, { 0xD0, 0xD0, 0xD0 }, { 0xBA, 0xBA, 0xBA } };
#ifdef ServerMainVers_2900
constexpr FrameColors DarkFrame { { 0x42, 0x42, 0x42 }, { 0x4B, 0x4B, 0x4B }, { 0x40, 0x40, 0x40 } };
#endif

const FrameColors& Frame ()
{
#ifdef ServerMainVers_2900
    return DG::IsDarkMode () ? DarkFrame : LightFrame;
#else
    return LightFrame;
#endif
}

GS::UniString ActivityString (Int32 index)
{
    return RSGetIndString (ID_ACTIVITY_STRINGS, index, ACAPI_GetOwnResModule ());
}

GS::UniString PaletteString (Int32 index)
{
    return RSGetIndString (ID_PALETTE_STRINGS, index, ACAPI_GetOwnResModule ());
}

// "Archicad is busy, about 12 s", from how long the command took the last time.
GS::UniString BusyText (std::chrono::milliseconds busyFor)
{
    const int seconds = static_cast<int> ((busyFor.count () + 500) / 1000);
    return seconds < 90 ?
        GS::UniString::Printf (PaletteString (ID_PALETTE_STRINGS_BUSY_SECONDS), seconds) :
        GS::UniString::Printf (PaletteString (ID_PALETTE_STRINGS_BUSY_MINUTES), (seconds + 30) / 60);
}

// The colour of Archicad's labels, which follows its dark mode.
Gfx::Color LabelTextColor ()
{
#ifdef ServerMainVers_2900
    return DG::ColorCatalog::GetColor (DG::ColorId::ControlTextColor);
#else
    return Gfx::Color (0, 0, 0);
#endif
}

// The palette's line for a phrase: with the ellipsis of something going on.
GS::UniString WithEllipsis (const GS::UniString& phrase)
{
    GS::UniString text = phrase;
    text.Append (GS::UniChar (static_cast<GS::UniChar::Layout> (0x2026)));
    return text;
}

constexpr double Pi = 3.14159265358979323846;
constexpr double TurnsPerSecond = 1.0;
constexpr float  RingRadius = 6.0f;
constexpr float  RingRight = 13.0f;            // from the ring's centre to the text item's right edge, where the arrow was
constexpr short  TextFont = DG_IS_LARGE | DG_IS_PLAIN;   // the pop-up's
constexpr short  TextLeft = 6;                 // where the pop-up's text starts

#if defined (WINDOWS)
// The ring turns this often between commands (the Windows timer; on the Mac the palette's idle event turns it).
constexpr std::chrono::milliseconds TickInterval (33);
#endif
// The spinner stays this long after a command: an AI assistant or a script mostly sends the next one within it, and
// the script pop-up coming back in between would be one more flicker.
constexpr std::chrono::milliseconds GraceTime (3000);
// The Stop button, and Esc in the text with it, show once a command has run this long: before that nobody can stop
// it, and for the many that end at once they would only flash.
constexpr std::chrono::milliseconds StopDelay (1000);
// What was done stays to be read this long after the work, unless it goes on or the user closes it.
constexpr std::chrono::seconds SummaryTime (8);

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
            // The same Stop icon as the Run button's while a script runs, in the same place, so that Stop looks the
            // same whatever runs. On the Mac the item also stands in for Run while nothing can be stopped
            // (UpdateProgressDisplay): grey Run.
            constexpr short IconSize = 24;
            const short left = static_cast<short> ((palette.progressStopItem.GetClientWidth () - IconSize) / 2);
            const short top = static_cast<short> ((palette.progressStopItem.GetClientHeight () - IconSize) / 2);
            const DG::Rect rect (left, top, left + IconSize, top + IconSize);
            const DG::Icon icon (ACAPI_GetOwnResModule (), progress.stopDisplayed ? ID_KILL_BUTTON_ICON : ID_RUN_DISABLED_BUTTON_ICON);
#ifdef ServerMainVers_3000
            DG::DrawIcon (context, rect, icon);
#else
            DG::Utils::DrawIcon (context, rect, icon);
#endif
            return;
        }
        if (ev.GetSource () != &palette.progressTextItem) {
            return;
        }
        const short width = palette.progressTextItem.GetClientWidth ();
        const short height = palette.progressTextItem.GetClientHeight ();
        // The pop-up's frame as at rest, so the row keeps its shape: only what is inside changes.
        // Pixel by pixel as the pop-up: its border one pixel inside the control, the corners cut by a pixel.
        const FrameColors& frame = Frame ();
        const auto fill = [&] (float left, float top, float right, float bottom, const Rgb& color) {
            context.FillRect (left, top, right, bottom, color.r, color.g, color.b);
        };
        const float r = width - 2.0f;    // the right border's column
        const float b = height - 2.0f;   // the bottom border's row
        fill (2.0f, 2.0f, r, b, frame.fill);
        fill (3.0f, 1.0f, r - 1.0f, 2.0f, frame.border);         // top
        fill (1.0f, 3.0f, 2.0f, b - 1.0f, frame.border);         // left
        fill (r, 3.0f, r + 1.0f, b - 1.0f, frame.border);        // right
        fill (3.0f, b, r - 1.0f, b + 1.0f, frame.bottom);        // bottom, darker
        fill (2.0f, 2.0f, 3.0f, 3.0f, frame.border);             // the corners
        fill (r - 1.0f, 2.0f, r, 3.0f, frame.border);
        fill (2.0f, b - 1.0f, 3.0f, b, frame.border);
        fill (r - 1.0f, b - 1.0f, r, b, frame.border);

        // What runs, and how to stop it when it can be stopped and the words fit; else the Stop button's tooltip
        // says it.
        const DG::Rect textRect (TextLeft, 1, width - static_cast<short> (2.0f * RingRight), height - 1);
        GS::UniString text = palette.ProgressText ();
        const bool isBusy = progress.busyFor.count () > 0 && !palette.ProgressStopped ();
        const bool stopHint = progress.stopDisplayed && !palette.ProgressStopped ();
        if (isBusy || stopHint || (progress.summaryShown && progress.summaryCanShow)) {
            GS::UniString withHint = text + " ";
            withHint.Append (GS::UniChar (static_cast<GS::UniChar::Layout> (0x00B7)));   // the middle dot
            withHint += " " + (isBusy ? BusyText (progress.busyFor) : stopHint ? PaletteString (ID_PALETTE_STRINGS_ESC_TO_STOP) : ActivityString (ID_ACTIVITY_STRINGS_CLICK_TO_SHOW));
            const double scale = palette.progressTextItem.GetResolutionFactor ();
            const DG::Rect needed = DG::Utils::GetTextDimensions (withHint, TextFont, 10000, height, scale, false);
            if (needed.GetWidth () <= textRect.GetWidth ()) {
                text = withHint;
            }
        }
        const Gfx::Color textColor = LabelTextColor ();
        DG::Utils::DrawText (context, textRect, text, TextFont, DG_IS_LEFT, true, &textColor);

        // The ring, where the pop-up's arrow was: an arc alone. Its angle comes from the time, so it turns at one
        // speed however often it is repainted.
        const float cx = width - RingRight;
        const float cy = height / 2.0f;
        if (progress.summaryShown) {
            // Nothing runs: a cross that closes the summary, in the text's colour.
            constexpr float Arm = 3.5f;
            context.SetLineCap (NewDisplay::LCT_Round);
            context.SetLineWidth (1.4f);
            context.SetForeColor (textColor);
            context.MoveTo (cx - Arm, cy - Arm);
            context.LineTo (cx + Arm, cy + Arm);
            context.MoveTo (cx - Arm, cy + Arm);
            context.LineTo (cx + Arm, cy - Arm);
            return;
        }
        const double seconds = std::chrono::duration<double> (std::chrono::steady_clock::now () - progress.spinStart).count ();
        const double turn = std::fmod (seconds * TurnsPerSecond, 1.0);
        const ThemeColors& colors = Colors ();
        const Rgb arcColor = palette.ProgressStopped () ? colors.stop : colors.arc;
        context.SetLineCap (NewDisplay::LCT_Round);
        context.SetForeColor (arcColor.r, arcColor.g, arcColor.b);
        if (isBusy) {
            // A clock: the ring would stand still, as nothing is painted until the command ends.
            context.SetLineWidth (1.6f);
            DrawArc (context, cx, cy, RingRadius, 0.0, 1.0);
            context.MoveTo (cx, cy - RingRadius * 0.55f);
            context.LineTo (cx, cy);
            context.LineTo (cx + RingRadius * 0.45f, cy + RingRadius * 0.2f);
            return;
        }
        context.SetLineWidth (2.2f);
        DrawArc (context, cx, cy, RingRadius, turn, 0.7);
    }

    // A click on the Stop button while no command that can be stopped runs stops the script (RequestScriptStop).
    // A click that waited in the queue while a command ran is not one on this button.
    virtual void UserItemMouseDown (const DG::UserItemMouseDownEvent& ev, bool* processed) override
    {
        const ProgressState& progress = palette.progress;
        if (ev.GetSource () == &palette.progressTextItem && progress.summaryShown) {
            if (processed != nullptr) {
                *processed = true;
            }
            // The cross closes the summary; a click anywhere else shows what it tells, and the summary stays.
            if (ev.GetMouseOffset ().GetX () >= palette.progressTextItem.GetClientWidth () - static_cast<short> (2.0f * RingRight)) {
                palette.EndSummary ();
            } else if (progress.summaryCanShow) {
                ModelActivity::ShowLatest ();
            }
            return;
        }
        if (ev.GetSource () != &palette.progressStopItem || progress.commandStoppable || !progress.scriptShown) {
            return;
        }
        if (processed != nullptr) {
            *processed = true;
        }
        if (palette.IsJustAfterCommandProgress ()) {
            return;
        }
        palette.RequestScriptStop ();
    }

    // On the Mac the idle event turns the ring between commands.
    virtual void PanelIdle (const DG::PanelIdleEvent&) override
    {
        if (palette.progress.displayed || ModelActivity::IsLighting ()) {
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
    if (progress.summaryShown) {
        return progress.summaryText;
    }
    // A script's text stays while its commands run.
    return progress.scriptShown ? progress.scriptText : progress.commandText;
}

GS::UniString TapirPalette::ProgressToolTip () const
{
    if (progress.summaryShown) {
        return progress.summaryText;   // whole, when the palette is too narrow for it
    }
    // A script's own text is all it says; a command's plain words get the command's name.
    return progress.scriptShown ? progress.scriptText : progress.commandName;
}

bool TapirPalette::ProgressStopped () const
{
    return progress.commandStoppable ? progress.commandStopped : (progress.scriptShown && progress.scriptStopped);
}

void TapirPalette::UpdateProgressDisplay (bool paintNow)
{
    const auto now = std::chrono::steady_clock::now ();
    const bool wasDisplayed = progress.displayed;
    const bool wasStopDisplayed = progress.stopDisplayed;
    const bool isWorking = progress.commandRunning || progress.scriptShown || now < progress.graceUntil;
    const bool wasSummaryShown = progress.summaryShown;
    if (isWorking) {
        progress.summaryShown = false;
    } else if (progress.displayed && !progress.summaryShown) {
        // The work is done: what it did takes the place of what runs.
        progress.summaryText = ModelActivity::Summary ();
        if (!progress.summaryText.IsEmpty ()) {
            progress.summaryShown = true;
            progress.summaryCanShow = ModelActivity::HasElementsToShow ();
            progress.summaryUntil = now + SummaryTime;
        }
    } else if (progress.summaryShown && now >= progress.summaryUntil) {
        progress.summaryShown = false;
    }
    const bool wantDisplay = isWorking || progress.summaryShown;
    const bool wantStop = wantDisplay &&
        (progress.scriptShown || (progress.commandStoppable && now - progress.commandBegan >= StopDelay));

    if (wantDisplay && !progress.displayed) {
        progress.displayed = true;
        progress.spinStart = now;
        progressTextItem.Show ();
        progressTextItem.Redraw (true, true);   // it comes back with the text of the last time
        scriptSelectionPopUp.Hide ();
        favouriteButton.Disable ();
        StartProgressTimer ();
    }
    if (wantStop != progress.stopDisplayed) {
        progress.stopDisplayed = wantStop;
        progressStopItem.Redraw ();
    }
#if defined (WINDOWS)
    const bool wantStopItem = wantStop;
#else
    // On the Mac an item shown at a command's first Step never appeared, while the text shown as the command began
    // did (#4101), so the Stop item takes Run's place with the text and draws Run's grey triangle until what runs
    // can be stopped.
    // While the chosen script runs, Run is its Stop button already.
    const GS::Ref<PopUpItemData> chosenScript = GetSelectedScript ();
    const bool isRunStop = chosenScript != nullptr && IsScriptRunning (chosenScript->fileLocation);
    const bool wantStopItem = wantStop || (wantDisplay && !isRunStop);
#endif
    if (wantStopItem && !progress.stopItemShown) {
        progress.stopItemShown = true;
        progressStopItem.Show ();
        runScriptButton.Hide ();
    } else if (!wantStopItem && progress.stopItemShown) {
        progress.stopItemShown = false;
        runScriptButton.Show ();
        progressStopItem.Hide ();
    }
    if (!wantDisplay && progress.displayed) {
        progress.displayed = false;
        progress.pacer.Reset ();
        if (!ModelActivity::IsLighting ()) {
            StopProgressTimer ();
        }
        scriptSelectionPopUp.Show ();
        progressTextItem.Hide ();
    }
    // Run, when it shows while nothing can be stopped, is a grey triangle and disabled (SetRunButtonIcon).
    if (progress.displayed != wasDisplayed || progress.stopDisplayed != wasStopDisplayed) {
        SetRunButtonIcon ();
    }
    if (!progress.displayed) {
        SetFavouriteButtonIcon ();
        return;
    }
    if (progress.summaryShown && wasSummaryShown && !paintNow) {
        return;   // it stands still
    }
    progress.lastPaint = now;
    progressTextItem.Redraw (true, paintNow);
    if (progress.stopItemShown && paintNow) {
        progressStopItem.Redraw (true, true);
    }
}

void TapirPalette::EndSummary ()
{
    if (progress.summaryShown) {
        progress.summaryUntil = std::chrono::steady_clock::now ();
        UpdateProgressDisplay (false);
    }
}

bool TapirPalette::ShowsModelActivity ()
{
    return HasInstance () && instance->IsVisible () && instance->paletteState.ShowsChanges ();
}

void TapirPalette::ModelActivityChanged ()
{
    if (HasInstance () && instance->progress.commandRunning) {
        instance->TakeCommandText ();   // repainted as the command ends, or with the batch's next one
    }
}

void TapirPalette::StartModelActivityTimer ()
{
    if (HasInstance ()) {
        instance->StartProgressTimer ();
    }
}

void TapirPalette::EndSpinnerWait ()
{
    progress.graceUntil = std::chrono::steady_clock::now ();
    if (progress.displayed) {
        UpdateProgressDisplay (false);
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
    ModelActivity::Tick ();
    if (!palette.progress.displayed) {
        if (!ModelActivity::IsLighting ()) {
            palette.StopProgressTimer ();
        }
        return;
    }
    ProgressState& progress = palette.progress;
    if (progress.scriptShown && !progress.commandRunning) {
        // Esc stops a script as the Stop button does; between its commands Archicad reads no key for Tapir.
        if (!progress.scriptStopped && SystemInput::WasEscPressed ()) {
            palette.RequestScriptStop ();
        }
        // A script that has not ended a second after Stop is ended by force, and the palette gives the buttons back.
        constexpr std::chrono::seconds StopGrace (1);
        if (progress.scriptStopped && std::chrono::steady_clock::now () - progress.scriptStopRequested >= StopGrace) {
            palette.ForceScriptStop ();
            return;
        }
    }
    // A text that waited for its turn is there to be read too, also after the last command.
    const auto now = std::chrono::steady_clock::now ();
    if (progress.pacer.Tick (now)) {
        progress.graceUntil = std::max (progress.graceUntil, now + CommandTextPacer::HoldTime);
        palette.TakeCommandText ();
    }
    // Between commands Archicad paints at once after this; while one runs (a timer only fires when the command
    // lets Archicad read its messages) Step repaints.
    palette.UpdateProgressDisplay (false);
}

// Stop, for a script showing its progress: the next ShowScriptProgress answers stopRequested, so a script that heeds
// it ends by itself; one that has not ended within a second is ended by force (ForceScriptStop, from the timer).
void TapirPalette::RequestScriptStop ()
{
    if (!progress.scriptShown || progress.scriptStopped) {
        return;
    }
    progress.scriptStopped = true;
    progress.scriptStopRequested = std::chrono::steady_clock::now ();
    progressStopItem.Redraw ();
    progressTextItem.Redraw ();
}

void TapirPalette::ForceScriptStop ()
{
    // The palette's script that shows the progress, when it is the only one running: a script started elsewhere
    // (an MCP server, a terminal) is not the palette's to end, and of several the palette cannot tell which.
    RunningScript* runningScript = nullptr;
    int running = 0;
    for (const std::unique_ptr<RunningScript>& script : runningScripts) {
        if (!script->ended) {
            runningScript = script.get ();
            ++running;
        }
    }
    if (running == 1) {
        KillScript (*runningScript, false);
    }
    EndScriptProgress ();
    SetRunButtonIcon ();
}

void TapirPalette::BeginCommandSpinner (const GS::UniString& commandName)
{
    if (!HasInstance () || !instance->IsVisible ()) {
        return;
    }
    TapirPalette& palette = *instance;
    ProgressState& progress = palette.progress;
    progress.commandRunning = true;
    progress.commandBegan = std::chrono::steady_clock::now ();
    progress.commandStoppable = false;
    progress.commandStopped = false;
    const bool newText = progress.pacer.Begin (commandName.ToCStr (0, MaxUSize, CC_UTF8).Get (), progress.commandBegan);
    palette.TakeCommandText ();
    progress.busyFor = progress.pacer.BusyFor ();
    if (!progress.displayed || progress.summaryShown || (newText && !progress.scriptShown) || progress.busyFor.count () > 0) {
        // A command that keeps the main thread long and never calls Step shows at least this, with the ring still. The
        // summary of the work before it goes at once: the same command again brings no new text, and it stayed until the end.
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
    const auto now = std::chrono::steady_clock::now ();
    progress.pacer.End (now);
    progress.busyFor = std::chrono::milliseconds::zero ();
    progress.commandRunning = false;
    progress.commandStoppable = false;
    progress.commandStopped = false;
    progress.graceUntil = now + GraceTime;
    if (progress.displayed) {
        palette.UpdateProgressDisplay (false);
    }
}

void TapirPalette::NameBatchCommand (const GS::UniString& commandName)
{
    if (!HasInstance () || !instance->progress.commandRunning) {
        return;
    }
    TapirPalette& palette = *instance;
    const auto now = std::chrono::steady_clock::now ();
    palette.progress.pacer.End (now);   // the command of the batch before this one
    const bool wasBusy = palette.progress.busyFor.count () > 0;
    const bool newText = palette.progress.pacer.Begin (commandName.ToCStr (0, MaxUSize, CC_UTF8).Get (), now);
    palette.progress.busyFor = palette.progress.pacer.BusyFor ();
    if (newText || wasBusy || palette.progress.busyFor.count () > 0) {
        palette.TakeCommandText ();
        palette.UpdateProgressDisplay (true);
    }
}

void TapirPalette::TakeCommandText ()
{
    progress.commandName = GS::UniString (progress.pacer.ShownName ().c_str (), CC_UTF8);
    progress.commandText = WithEllipsis (GS::UniString (progress.pacer.ShownPhrase ().c_str (), CC_UTF8));
    // How many so far, when the same command runs again and again: "Creating walls... 9 made".
    const GS::UniString tally = ModelActivity::TallyOf (progress.commandName);
    if (!tally.IsEmpty ()) {
        progress.commandText += " " + tally;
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
        progress.commandText = WithEllipsis (what);   // not a command's (none runs Step outside one so far)
        progress.commandName = what;
    } else if (progress.pacer.Tick (std::chrono::steady_clock::now ())) {
        palette.TakeCommandText ();   // it runs longer than the text before it needed to be read
    }
    const bool firstStep = !progress.commandStoppable;
    progress.commandStoppable = true;
    progress.commandStopped = stopped;
    progress.busyFor = std::chrono::milliseconds::zero ();   // each step repaints: the ring turns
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
        SystemInput::Reset ();   // only an Esc pressed from now on stops it
    }
    progress.scriptText = text;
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

bool TapirPalette::WasStopButtonClicked ()
{
    if (!HasInstance ()) {
        return false;
    }
    const ProgressState& progress = instance->progress;
    if (!progress.stopItemShown || !progress.stopDisplayed || !progress.commandStoppable || progress.commandStopped) {
        return false;
    }
    if (!SystemInput::WasLeftButtonPressed ()) {
        return false;
    }
    // The whole Stop item, where the Run button is.
    const DG::NativeRect rect = instance->progressStopItem.GetNativeRectInScreenSpace ();
    if (SystemInput::IsPointerIn (rect.GetLeft ().GetValue (), rect.GetTop ().GetValue (), rect.GetRight ().GetValue (), rect.GetBottom ().GetValue ())) {
        return true;
    }
#if defined (WINDOWS)
    return false;
#else
    // The pointer as DG gives it, in the rectangle's own coordinates: the system's differ on a Mac with a display
    // above the main one (#4101).
    DG::MousePosData mousePos;
    return mousePos.Retrieve () && rect.Contains (mousePos.GetMouseOffsetInNativeUnits ());
#endif
}

bool TapirPalette::IsJustAfterCommandProgress () const
{
    // The queued click arrives as soon as Archicad reads its input again, well within this.
    constexpr std::chrono::milliseconds QueuedClickWindow (750);
    return progress.commandProgressEnded != std::chrono::steady_clock::time_point () &&
        std::chrono::steady_clock::now () - progress.commandProgressEnded < QueuedClickWindow;
}
