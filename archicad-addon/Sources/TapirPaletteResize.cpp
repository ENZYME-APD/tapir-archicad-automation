// The Tapir Palette's width: a grip at its right end, dragged to make it wider or narrower, docked or not; a double
// click gives it back the width it is made with. The width is kept in palette.json (PaletteState).
//
// The palette has no grow flag on purpose: with it Archicad undocks the palette and blanks the script list.

#include "TapirPalette.hpp"
#include "DGNativeContexts.hpp"
#include "ResourceIds.hpp"

#include <algorithm>
#include <cmath>

#if defined (WINDOWS)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {

constexpr short DefaultWidth = 418;   // ID_PALETTE's in the resources
constexpr short MinWidth = 248;       // the script list still shows a short name
constexpr short MaxWidth = 1000;

#if defined (WINDOWS)
constexpr double EndMargin = 4.0;     // what stays free after the grip while docked

// Where the grip is in the docked palette, from the windows themselves: Archicad docks the palette in a window of its
// own, and DG::Palette::IsDocked does not tell.
struct DockedGrip {
    bool   isDocked = false;
    LONG   gripEnd = 0;         // the right ends, on the screen
    LONG   paletteEnd = 0;
    LONG   archicadsEnd = 0;
    double scale = 1.0;         // pixels of the screen for one of DG's

    DockedGrip (short paletteId, const DG::UserItem& grip)
    {
        const HWND paletteWindow = static_cast<HWND> (DGGetDialogWindow (paletteId));
        const HWND topWindow = paletteWindow != nullptr ? ::GetAncestor (paletteWindow, GA_ROOT) : nullptr;
        RECT palette = {};
        RECT client = {};
        if (topWindow == nullptr || topWindow == paletteWindow || !::GetWindowRect (paletteWindow, &palette) || !::GetClientRect (topWindow, &client)) {
            return;   // a palette that floats is a window of its own
        }
        POINT topEnd = { client.right, 0 };
        if (!::ClientToScreen (topWindow, &topEnd)) {
            return;
        }
        gripEnd = static_cast<LONG> (grip.GetNativeRectInScreenSpace ().GetRight ().GetValue ());
        paletteEnd = palette.right;
        archicadsEnd = topEnd.x;
        scale = grip.GetResolutionFactor () > 0.0 ? grip.GetResolutionFactor () : 1.0;
        isDocked = true;
    }

    double ToArchicadsEnd () const { return (archicadsEnd - gripEnd) / scale - EndMargin; }
    double MissingMargin () const { return EndMargin - (paletteEnd - gripEnd) / scale; }
};
#endif

}

class TapirPalette::ResizeHandle : public DG::UserItemObserver
{
public:
    explicit ResizeHandle (TapirPalette& palette) : palette (palette) {}

protected:
    virtual void UserItemUpdate (const DG::UserItemUpdateEvent& ev) override
    {
        // Two short lines, in a grey that shows on Archicad's light and dark bars alike.
        NewDisplay::UserItemUpdateNativeContext context (ev);
        const float middle = palette.resizeHandleItem.GetClientHeight () / 2.0f;
        for (const float x : { 2.0f, 5.0f }) {
            context.FillRect (x, middle - 7.0f, x + 1.0f, middle + 7.0f, 0x96, 0x96, 0x96);
        }
    }

    virtual void UserItemMouseDown (const DG::UserItemMouseDownEvent& ev, bool* processed) override
    {
        dragging = true;
        grabbedAt = ev.GetMouseOffset ().GetX ();
        if (processed != nullptr) {
            *processed = true;
        }
    }

    virtual void UserItemMouseMoved (const DG::UserItemMouseMoveEvent& ev, bool* noDefaultCursor) override
    {
#if defined (WINDOWS)
        ::SetCursor (::LoadCursor (nullptr, IDC_SIZEWE));
        if (noDefaultCursor != nullptr) {
            *noDefaultCursor = true;
        }
        // The button was let go where the grip was not told (another window took the mouse): the drag is over.
        if (dragging && ::GetKeyState (VK_LBUTTON) >= 0) {
            dragging = false;
            Keep ();
        }
#else
        (void) noDefaultCursor;
#endif
        if (dragging) {
            // The grip moves with the palette's end, so this is how far the end is behind the pointer.
            palette.SetPaletteWidth (static_cast<short> (palette.GetPaletteWidth () + ev.GetMouseOffset ().GetX () - grabbedAt));
        }
    }

    virtual void UserItemMouseUp (const DG::UserItemMouseUpEvent&, bool* processed) override
    {
        if (!dragging) {
            return;
        }
        dragging = false;
        if (processed != nullptr) {
            *processed = true;
        }
        Keep ();
    }

    virtual void UserItemDoubleClicked (const DG::UserItemDoubleClickEvent&) override
    {
        dragging = false;
        palette.SetPaletteWidth (DefaultWidth);
        Keep ();
    }

private:
    void Keep ()
    {
        const short width = palette.GetPaletteWidth ();
        palette.paletteState.SetWidth (width == DefaultWidth ? 0 : width);
        palette.paletteState.Save ();
    }

    TapirPalette& palette;
    bool  dragging = false;
    short grabbedAt = 0;
};

void TapirPalette::AttachResizeHandle ()
{
    resizeHandle = new ResizeHandle (*this);
    resizeHandleItem.Attach (*resizeHandle);
    resizeHandleItem.EnableMouseMoveEvent ();
    resizeHandleItem.EnableCapture ();
    EnableIdleEvent ();   // for FitPaletteToItemsForAWhile; the Mac's progress ring has it on already
}

void TapirPalette::DetachResizeHandle ()
{
    if (resizeHandle != nullptr) {
        resizeHandleItem.Detach (*resizeHandle);
        delete resizeHandle;
        resizeHandle = nullptr;
    }
}

// The width of what is in the palette, which ends with the grip. Not GetClientWidth: while the palette is docked,
// Archicad adds a margin of its own to that.
short TapirPalette::GetPaletteWidth () const
{
    return resizeHandleItem.GetRect ().GetRight ();
}

// While docked the palette ends within Archicad's window, or the grip could not be reached any more.
short TapirPalette::GetWidestPalette () const
{
#if defined (WINDOWS)
    const DockedGrip docked (GetId (), resizeHandleItem);
    if (docked.isDocked) {
        const double widest = GetPaletteWidth () + docked.ToArchicadsEnd ();
        return static_cast<short> (std::max<double> (MinWidth, std::min<double> (MaxWidth, widest)));
    }
#endif
    return MaxWidth;
}

// Archicad gives a palette back the size it last had, also one an older Tapir made narrower (382 in 2.1.0, #4417):
// the items are where this one's resources put them, so the last buttons and the grip were outside the window.
// The window is widened to end at the grip again; the items stay where they are.
// Archicad gives that size only after PanelOpened (on the Mac the window still measured 418 there while it showed 382),
// so this runs again on the resize Archicad makes, when the palette is shown again and on the idle events of the next
// seconds (FitPaletteToItemsForAWhile).
void TapirPalette::FitPaletteToItems ()
{
    if (changingWidth) {
        return;
    }
    const short missing = static_cast<short> (GetPaletteWidth () - GetClientWidth ());
    if (missing > 0) {
        changingWidth = true;
        Resize (missing, 0);
        changingWidth = false;
    }
}

void TapirPalette::FitPaletteToItemsForAWhile ()
{
    fitUntil = std::chrono::steady_clock::now () + std::chrono::seconds (3);
    FitPaletteToItems ();
}

void TapirPalette::PanelResized (const DG::PanelResizeEvent&)
{
    FitPaletteToItems ();
}

void TapirPalette::PanelIdle (const DG::PanelIdleEvent&)
{
    if (std::chrono::steady_clock::now () < fitUntil) {
        FitPaletteToItems ();
    }
}

void TapirPalette::SetPaletteWidth (short width)
{
    const short wanted = std::max (MinWidth, std::min (GetWidestPalette (), width));
    const short gained = static_cast<short> (wanted - GetPaletteWidth ());
    if (gained == 0) {
        return;
    }
    // The window and the items move apart for a moment: no fit in between.
    changingWidth = true;
    Resize (gained, 0);
    BeginMoveResizeItems ();
    for (DG::Item* item : { static_cast<DG::Item*> (&scriptSelectionPopUp), static_cast<DG::Item*> (&progressTextItem) }) {
        item->SetWidth (static_cast<short> (item->GetWidth () + gained));
    }
    DG::Item* const moved[] = { &runScriptButton, &progressStopItem, &favouriteButton, &editButton, &scriptManagerButton, &resizeHandleItem };
    for (DG::Item* item : moved) {
        item->Move (gained, 0);
    }
    EndMoveResizeItems ();
    for (DG::Item* item : moved) {
        item->Redraw ();   // or they leave pieces of themselves where they were
    }
#if defined (WINDOWS)
    // A docked palette has a margin from Archicad, which its first Resize takes away: the grip would be cut off.
    const DockedGrip docked (GetId (), resizeHandleItem);
    if (docked.isDocked && docked.MissingMargin () > 0.0) {
        Resize (static_cast<short> (std::ceil (docked.MissingMargin ())), 0);
    }
#endif
    changingWidth = false;
}
