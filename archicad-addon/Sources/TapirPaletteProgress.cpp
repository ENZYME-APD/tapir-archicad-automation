// The Tapir Palette's display of a running command's progress (CommandProgress, #2193): a ring with the percentage
// over the Run button, what runs over the script pop-up, and a red Stop button over the star. A command keeps
// Archicad's main thread, so every change is repainted at once (DG::UserItem::Redraw with displayImmediately).

#include "TapirPalette.hpp"
#include "DGNativeContexts.hpp"
#include "Font.hpp"
#include "IParagraph.hpp"

#include <algorithm>
#include <cmath>

namespace {

struct Rgb {
    unsigned char r, g, b;
};

constexpr Rgb RingTrackColor { 196, 214, 202 };
constexpr Rgb RingColor { 31, 157, 85 };       // Tapir green
constexpr Rgb StopColor { 211, 59, 47 };
constexpr Rgb TextColor { 120, 124, 130 };     // readable on the light and the dark palette

constexpr double Pi = 3.14159265358979323846;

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

}

class TapirPalette::ProgressDrawer : public DG::UserItemObserver
{
public:
    explicit ProgressDrawer (TapirPalette& palette) : palette (palette) {}

protected:
    virtual void UserItemUpdate (const DG::UserItemUpdateEvent& ev) override
    {
        // A running command's progress covers the script's while the command runs.
        const CommandProgressState& state = palette.commandProgress.shown ? palette.commandProgress : palette.scriptProgress;
        NewDisplay::UserItemUpdateNativeContext context (ev);
        if (ev.GetSource () == &palette.progressTextItem) {
            const float width = palette.progressTextItem.GetClientWidth ();
            const float height = palette.progressTextItem.GetClientHeight ();
            context.SetForeColor (TextColor.r, TextColor.g, TextColor.b);
            context.DrawUIText (state.text, PaletteFont (11.0, TE::IFont::normal), TE::IParagraph::JustLeft,
                6.0, 0.0, width - 2.0, height, true);
            return;
        }
        if (ev.GetSource () != &palette.progressRingItem) {
            return;
        }

        // The left half covers the Run button: the ring, 24 across, and the percentage in it.
        const float half = palette.progressRingItem.GetClientWidth () / 2.0f;
        const float height = palette.progressRingItem.GetClientHeight ();
        const float cx = half / 2.0f;
        const float cy = height / 2.0f;
        const float radius = 10.5f;
        context.SetLineCap (NewDisplay::LCT_Round);
        context.SetLineWidth (2.4f);
        context.SetForeColor (RingTrackColor.r, RingTrackColor.g, RingTrackColor.b);
        DrawArc (context, cx, cy, radius, 0.0, 1.0);

        const Rgb arcColor = state.stopped ? StopColor : RingColor;
        context.SetForeColor (arcColor.r, arcColor.g, arcColor.b);
        if (state.fraction < 0) {
            DrawArc (context, cx, cy, radius, (state.spinStep % 12) / 12.0, 0.3);
        } else if (state.fraction > 0) {
            DrawArc (context, cx, cy, radius, 0.0, std::min (state.fraction, 1.0));
        }
        if (state.fraction >= 0) {
            // At most 99: "100%" does not fit the ring at a readable size, and the ring is gone when it ends.
            const int percent = std::min (99, static_cast<int> (state.fraction * 100));
            context.SetForeColor (arcColor.r, arcColor.g, arcColor.b);
            context.DrawUIText (GS::UniString::Printf ("%d%%", percent), PaletteFont (8.0, TE::IFont::bold), TE::IParagraph::JustCenter,
                cx - radius, cy - 6.0, cx + radius, cy + 6.0, true);
        }

        // The right half covers the star: the Stop button, a red square.
        if (!state.stopped) {
            const float sx = half + half / 2.0f;
            context.FillRect (sx - 5.0f, cy - 5.0f, sx + 5.0f, cy + 5.0f, StopColor.r, StopColor.g, StopColor.b);
        }
    }

    // A click while no command runs: on the Stop button of a script's progress it asks the script to stop (the next
    // ShowScriptProgress answers stopRequested), however long the script takes until that call. A second click on a
    // progress already stopped that no script updated for a minute takes it away: it is left over from a script that
    // ended without saying so.
    virtual void UserItemMouseDown (const DG::UserItemMouseDownEvent& ev, bool* processed) override
    {
        if (ev.GetSource () != &palette.progressRingItem || palette.commandProgress.shown || !palette.scriptProgress.shown) {
            return;
        }
        if (ev.GetMouseOffset ().GetX () < palette.progressRingItem.GetClientWidth () / 2) {
            return;   // the ring, not the Stop button
        }
        if (processed != nullptr) {
            *processed = true;
        }
        constexpr std::chrono::seconds LeftOver (60);
        if (palette.scriptProgress.stopped && std::chrono::steady_clock::now () - palette.scriptProgressUpdated > LeftOver) {
            EndScriptProgress ();
            return;
        }
        palette.scriptProgress.stopped = true;
        palette.progressRingItem.Redraw ();
    }

private:
    TapirPalette& palette;
};

void TapirPalette::AttachProgressDrawer ()
{
    progressDrawer = new ProgressDrawer (*this);
    progressTextItem.Attach (*progressDrawer);
    progressRingItem.Attach (*progressDrawer);
    progressTextItem.Hide ();
    progressRingItem.Hide ();
}

void TapirPalette::DetachProgressDrawer ()
{
    if (progressDrawer != nullptr) {
        progressTextItem.Detach (*progressDrawer);
        progressRingItem.Detach (*progressDrawer);
        delete progressDrawer;
        progressDrawer = nullptr;
    }
}

bool TapirPalette::ShowCommandProgress (const GS::UniString& text, double fraction, bool stopped)
{
    if (!HasInstance () || !instance->IsVisible ()) {
        return false;
    }
    TapirPalette& palette = *instance;
    CommandProgressState& state = palette.commandProgress;
    state.text = text;
    state.fraction = fraction;
    state.stopped = stopped;
    ++state.spinStep;
    if (!state.shown) {
        state.shown = true;
        palette.ShowProgressItems ();
    }
    palette.progressTextItem.Redraw (true, true);
    palette.progressRingItem.Redraw (true, true);
    return true;
}

void TapirPalette::EndCommandProgress ()
{
    if (!HasInstance ()) {
        return;
    }
    TapirPalette& palette = *instance;
    CommandProgressState& state = palette.commandProgress;
    if (!state.shown) {
        return;
    }
    state = CommandProgressState ();
    palette.commandProgressEnded = std::chrono::steady_clock::now ();
    if (palette.scriptProgress.shown) {
        // Back to the script's progress, which the command covered.
        palette.progressTextItem.Redraw ();
        palette.progressRingItem.Redraw ();
    } else {
        palette.RestoreProgressItems ();
    }
}

void TapirPalette::ShowProgressItems ()
{
    scriptSelectionPopUp.Hide ();
    runScriptButton.Hide ();
    favouriteButton.Hide ();
    progressTextItem.Show ();
    progressRingItem.Show ();
}

void TapirPalette::RestoreProgressItems ()
{
    progressTextItem.Hide ();
    progressRingItem.Hide ();
    scriptSelectionPopUp.Show ();
    runScriptButton.Show ();
    favouriteButton.Show ();
}

bool TapirPalette::ShowScriptProgress (const GS::UniString& text, double fraction, bool& stopRequested)
{
    stopRequested = false;
    if (!HasInstance () || !instance->IsVisible ()) {
        return false;
    }
    TapirPalette& palette = *instance;
    CommandProgressState& state = palette.scriptProgress;
    stopRequested = state.shown && state.stopped;
    state.text = text;
    state.fraction = fraction;
    ++state.spinStep;
    palette.scriptProgressUpdated = std::chrono::steady_clock::now ();
    if (!state.shown) {
        state.shown = true;
        state.stopped = false;
        if (!palette.commandProgress.shown) {
            palette.ShowProgressItems ();
        }
    }
    // No command keeps the main thread between a script's commands, so a normal repaint follows at once.
    palette.progressTextItem.Redraw ();
    palette.progressRingItem.Redraw ();
    return true;
}

void TapirPalette::EndScriptProgress ()
{
    if (!HasInstance () || !instance->scriptProgress.shown) {
        return;
    }
    TapirPalette& palette = *instance;
    palette.scriptProgress = CommandProgressState ();
    if (!palette.commandProgress.shown) {
        palette.RestoreProgressItems ();
    }
}

bool TapirPalette::GetStopButtonScreenRect (double& left, double& top, double& right, double& bottom)
{
    if (!HasInstance () || !instance->commandProgress.shown || instance->commandProgress.stopped) {
        return false;
    }
    const DG::NativeRect rect = instance->progressRingItem.GetNativeRectInScreenSpace ();
    const double ringLeft = rect.GetLeft ().GetValue ();
    const double ringRight = rect.GetRight ().GetValue ();
    left = (ringLeft + ringRight) / 2.0;   // the right half
    right = ringRight;
    top = rect.GetTop ().GetValue ();
    bottom = rect.GetBottom ().GetValue ();
    return true;
}

bool TapirPalette::IsJustAfterCommandProgress () const
{
    // The queued click arrives as soon as Archicad reads its input again, well within this.
    constexpr std::chrono::milliseconds QueuedClickWindow (750);
    return commandProgressEnded != std::chrono::steady_clock::time_point () &&
        std::chrono::steady_clock::now () - commandProgressEnded < QueuedClickWindow;
}
