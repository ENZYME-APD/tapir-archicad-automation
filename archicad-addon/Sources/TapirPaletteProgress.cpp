// The Tapir Palette's spinner (#2193): shows whenever Archicad works through Tapir. The text over the script pop-up
// says what runs and has a spinning ring at its right end; a red Stop button takes the Run button's place while what
// runs can be stopped. Nothing else moves. While a command keeps Archicad's main thread, the command's
// CommandProgress::Step repaints the palette at once (DG::UserItem::Redraw with displayImmediately); between commands
// a timer turns the ring, and ends the spinner a moment after the last command.

#include "TapirPalette.hpp"
#include "DGNativeContexts.hpp"
#include "Font.hpp"
#include "IParagraph.hpp"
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
// palette's icons: the track #BFBFBF / #404040, the arc the accent green #06A647 / #0CCA59, the Stop button
// #FF4114 and, once clicked, #A2A7AA in both.
struct ThemeColors {
    Rgb track, arc, stop, stopped;
};
constexpr ThemeColors LightColors { { 0xBF, 0xBF, 0xBF }, { 0x06, 0xA6, 0x47 }, { 0xFF, 0x41, 0x14 }, { 0xA2, 0xA7, 0xAA } };
constexpr ThemeColors DarkColors { { 0x40, 0x40, 0x40 }, { 0x0C, 0xCA, 0x59 }, { 0xFF, 0x41, 0x14 }, { 0xA2, 0xA7, 0xAA } };

const ThemeColors& Colors ()
{
#ifdef ServerMainVers_2900
    return DG::IsDarkMode () ? DarkColors : LightColors;
#else
    return LightColors;
#endif
}

// The colour of Archicad's labels, which follows its dark mode.
Rgb LabelTextColor ()
{
#ifdef ServerMainVers_2900
    const Gfx::Color color = DG::ColorCatalog::GetColor (DG::ColorId::ControlTextColor);
    return { color.GetRed (), color.GetGreen (), color.GetBlue () };
#else
    return { 0, 0, 0 };
#endif
}

// What the most used commands do, in plain words; any other command is "Working...". The command's name is in the
// text's tooltip.
GS::UniString CommandPhrase (const GS::UniString& commandName)
{
    GS::UniString Ellipsis;
    Ellipsis.Append (GS::UniChar (static_cast<GS::UniChar::Layout> (0x2026)));   // the ellipsis
    static const struct { const char* name; const char* phrase; } Phrases[] = {
        { "GetAllElements", "Reading the elements" },
        { "GetElementsByType", "Reading the elements" },
        { "GetSelectedElements", "Reading the selection" },
        { "GetDetailsOfElements", "Reading element details" },
        { "SetDetailsOfElements", "Changing elements" },
        { "GetPropertyValuesOfElements", "Reading property values" },
        { "GetTypedPropertyValuesOfElements", "Reading property values" },
        { "SetPropertyValuesOfElements", "Setting property values" },
        { "GetAllProperties", "Reading the properties" },
        { "GetClassificationsOfElements", "Reading classifications" },
        { "SetClassificationsOfElements", "Setting classifications" },
        { "GetQuantitiesOfElements", "Reading quantities" },
        { "GetModelSummary", "Summing up the model" },
        { "GetElementTable", "Reading the elements" },
        { "GetLayers", "Reading the layers" },
        { "GetStories", "Reading the stories" },
        { "CreateWalls", "Creating walls" },
        { "CreateSlabs", "Creating slabs" },
        { "CreateColumns", "Creating columns" },
        { "CreateBeams", "Creating beams" },
        { "CreateZones", "Creating zones" },
        { "CreateObjects", "Creating objects" },
        { "CreateDoors", "Placing doors" },
        { "CreateWindows", "Placing windows" },
        { "MoveElements", "Moving elements" },
        { "DeleteElements", "Deleting elements" },
        { "HighlightElements", "Highlighting elements" },
        { "ChangeSelectionOfElements", "Selecting elements" },
        { "ExecuteCommands", "Working through a batch" },
    };
    for (const auto& phrase : Phrases) {
        if (commandName == phrase.name) {
            return GS::UniString (phrase.phrase) + Ellipsis;
        }
    }
    return GS::UniString ("Working") + Ellipsis;
}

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
            const Rgb color = palette.ProgressStopped () ? Colors ().stopped : Colors ().stop;
            context.FillRect (cx - 5.0f, cy - 5.0f, cx + 5.0f, cy + 5.0f, color.r, color.g, color.b);
            return;
        }
        if (ev.GetSource () != &palette.progressTextItem) {
            return;
        }
        const float width = palette.progressTextItem.GetClientWidth ();
        const float height = palette.progressTextItem.GetClientHeight ();
        const Rgb textColor = LabelTextColor ();
        context.SetForeColor (textColor.r, textColor.g, textColor.b);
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
        const ThemeColors& colors = Colors ();
        context.SetForeColor (colors.track.r, colors.track.g, colors.track.b);
        DrawArc (context, cx, cy, RingRadius, 0.0, 1.0);
        const Rgb arcColor = palette.ProgressStopped () ? colors.stop : colors.arc;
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

GS::UniString TapirPalette::ProgressToolTip () const
{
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
    const bool wantDisplay = progress.commandRunning || progress.scriptShown || now < progress.graceUntil;
    const bool wantStop = wantDisplay && (progress.commandStoppable || progress.scriptShown);
    const bool runWasDisabled = progress.displayed && !progress.stopDisplayed;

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
    if (!wantDisplay && progress.displayed) {
        progress.displayed = false;
        StopProgressTimer ();
        scriptSelectionPopUp.Show ();
        progressTextItem.Hide ();
    }
    // Run, when it shows while nothing can be stopped, is a grey triangle and disabled.
    const bool runDisabled = progress.displayed && !progress.stopDisplayed;
    if (runDisabled != runWasDisabled) {
        SetRunButtonIcon ();
        if (runDisabled) {
            runScriptButton.Disable ();
        } else {
            runScriptButton.Enable ();
        }
    }
    if (!progress.displayed) {
        SetFavouriteButtonIcon ();
        return;
    }
    progress.lastPaint = now;
    progressTextItem.Redraw (true, paintNow);
    if (progress.stopDisplayed && paintNow) {
        progressStopItem.Redraw (true, true);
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
    const GS::UniString text = CommandPhrase (commandName);
    progress.commandName = commandName;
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
        progress.commandText = CommandPhrase (GS::EmptyUniString);   // not a command's (none runs Step outside one so far)
        progress.commandName = what;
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
