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
// Archicad 26's DGWin.h defines again the DPI awareness macros windows.h has
#pragma warning (push)
#pragma warning (disable: 4005)
#include "DGWin.h"
#pragma warning (pop)
#endif

namespace {

constexpr short DefaultWidth = 446;   // ID_PALETTE's in the resources
constexpr short MinWidth = 276;       // the script list still shows a short name
constexpr short MaxWidth = 1000;

#if defined (WINDOWS)
constexpr double EndMargin = 4.0;     // what stays free after the grip while docked
constexpr double ArchicadsMargin = 18.0;   // what Archicad itself leaves there when it docks a palette

// Where the grip is in the docked palette, from the windows themselves: Archicad docks the palette in a window of its
// own, and DG::Palette::IsDocked does not tell.
struct DockedGrip {
    bool   isDocked = false;
    LONG   gripEnd = 0;         // the right ends, on the screen
    LONG   paletteEnd = 0;
    LONG   archicadsEnd = 0;
    double scale = 1.0;         // pixels of the screen for one of DG's

    DockedGrip () = default;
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

    // Between the grip and the end of the palette's frame; less than nothing when the frame cuts the grip off.
    double Spare () const { return (paletteEnd - gripEnd) / scale; }
    double ToArchicadsEnd () const { return (archicadsEnd - gripEnd) / scale - EndMargin; }
    double MissingMargin () const { return EndMargin - Spare (); }
    bool   HasSameEnds (const DockedGrip& other) const
    {
        return isDocked == other.isDocked && gripEnd == other.gripEnd && paletteEnd == other.paletteEnd && archicadsEnd == other.archicadsEnd;
    }
};

// Archicad changes the frame in several steps, and while the user still holds the palette: looked at once it rests.
constexpr UINT FrameRest = 250;   // milliseconds
UINT_PTR frameTimer = 0;

VOID CALLBACK FrameTimerProc (HWND, UINT, UINT_PTR, DWORD)
{
    if (::GetAsyncKeyState (::GetSystemMetrics (SM_SWAPBUTTON) != 0 ? VK_RBUTTON : VK_LBUTTON) < 0) {
        return;   // still held: at the next tick
    }
    ::KillTimer (nullptr, frameTimer);
    frameTimer = 0;
    TapirPalette::FitToFrame ();
}

void StopFrameTimer ()
{
    if (frameTimer != 0) {
        ::KillTimer (nullptr, frameTimer);
        frameTimer = 0;
    }
}

void FitWhenTheFrameRests ()
{
    StopFrameTimer ();
    frameTimer = ::SetTimer (nullptr, 0, FrameRest, FrameTimerProc);
}

DockedGrip lastSeen;   // where the ends were at the last idle event (PanelIdle)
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
#if defined (WINDOWS)
    StopFrameTimer ();
#endif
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
    short missing = static_cast<short> (GetPaletteWidth () - GetClientWidth ());
#if defined (WINDOWS)
    // Docked, the client width has Archicad's margin in it and looked wide enough while the grip was cut off: there the
    // frame itself is measured.
    const DockedGrip docked (GetId (), resizeHandleItem);
    if (docked.isDocked) {
        missing = docked.MissingMargin () > 0.0 ? static_cast<short> (std::ceil (docked.MissingMargin ())) : 0;
    }
#endif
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
#if defined (WINDOWS)
    if (!changingWidth) {
        FitWhenTheFrameRests ();
    }
#else
    FitPaletteToItems ();
#endif
}

void TapirPalette::PanelMoved (const DG::PanelMoveEvent&)
{
#if defined (WINDOWS)
    FitWhenTheFrameRests ();
#endif
}

// Archicad docks a palette again, or lets it float, in the size its resource has, whatever Resize gave it: a palette
// the user had made wider then lost its right half, the Run button and the grip with it, until Archicad was started
// again. A narrower one got an empty end. The width the user chose stays saved, also where it does not fit.
bool TapirPalette::FitToFrame ()
{
    if (!HasInstance () || !instance->IsVisible () || instance->changingWidth) {
        return true;
    }
    TapirPalette& palette = *instance;
    // The width the user chose, or what fits in Archicad's window where the palette is now.
    palette.SetPaletteWidth (palette.paletteState.Width () > 0 ? palette.paletteState.Width () : DefaultWidth);
    palette.FitPaletteToItems ();

    // An empty end is taken away.
    short spare = static_cast<short> (palette.GetClientWidth () - palette.GetPaletteWidth ());
#if defined (WINDOWS)
    const DockedGrip docked (palette.GetId (), palette.resizeHandleItem);
    if (docked.isDocked) {
        spare = docked.Spare () > 2.0 * ArchicadsMargin ? static_cast<short> (std::lround (docked.Spare () - ArchicadsMargin)) : 0;
    }
#endif
    if (spare > 0) {
        palette.changingWidth = true;
        palette.Resize (static_cast<short> (-spare), 0);
        palette.changingWidth = false;
    }
#if defined (WINDOWS)
    const DockedGrip fitted (palette.GetId (), palette.resizeHandleItem);
    return !fitted.isDocked || fitted.MissingMargin () <= 0.0;
#else
    return true;
#endif
}

void TapirPalette::PanelIdle (const DG::PanelIdleEvent&)
{
    if (std::chrono::steady_clock::now () < fitUntil) {
        FitPaletteToItems ();
    }
#if defined (WINDOWS)
    // Nothing tells the palette that Archicad's window became narrower or wider, or that it was docked only after it
    // was opened: the saved width then ended past Archicad's window, the Run button and the grip with it. Only a
    // change is looked at, so a size Archicad does not give is asked for once and not again and again.
    const DockedGrip docked (GetId (), resizeHandleItem);
    if (!docked.HasSameEnds (lastSeen)) {
        lastSeen = docked;
        FitWhenTheFrameRests ();
    }
#endif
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
    DG::Item* const moved[] = { &runScriptButton, &progressStopItem, &favouriteButton, &editButton, &scriptManagerButton, &moreButton, &resizeHandleItem };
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

// An item laid over another (the Script Manager's folder name edited in its row) gets the clicks
// only when it is above it among the dialog's windows; DG has no call for that.
void BringDialogItemToFront (short dialId, short itemId)
{
#if defined (WINDOWS)
    const HWND itemWindow = DGGetDialogItemWindow (dialId, itemId);
    if (itemWindow != nullptr) {
        ::SetWindowPos (itemWindow, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
#else
    (void) dialId;
    (void) itemId;
#endif
}

// The colour of the dialogs' background, for items that must look like it (the Script
// Manager's active tab): the system's on Windows, Archicad's light grey elsewhere.
void GetDialogBackgroundColor (unsigned char& red, unsigned char& green, unsigned char& blue)
{
#if defined (WINDOWS)
    const DWORD color = ::GetSysColor (COLOR_BTNFACE);
    red = GetRValue (color);
    green = GetGValue (color);
    blue = GetBValue (color);
#else
    red = 236;
    green = 236;
    blue = 236;
#endif
}

// Erases and draws a window and all its items again before returning, so no moment shows the window erased and its
// items not yet drawn. Only on Windows: elsewhere false, and the caller redraws the window its own way.
bool RepaintWindowNow (void* window)
{
#if defined (WINDOWS)
    if (window != nullptr) {
        const HWND hwnd = static_cast<HWND> (window);
        if (::RedrawWindow (hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_UPDATENOW) == FALSE) {
            return false;
        }
        return true;
    }
#else
    (void) window;
#endif
    return false;
}

// Draws the window and everything in it once more, over what is there, before it returns. For a moment later: a list's
// header takes its new columns only after the drawing above. Left to Windows (without RDW_UPDATENOW), the window drew its
// background at once and its items whenever there was time, so the tabs and buttons were missing until then.
bool RepaintWindowAgain (void* window)
{
#if defined (WINDOWS)
    return window != nullptr &&
        ::RedrawWindow (static_cast<HWND> (window), nullptr, nullptr, RDW_INVALIDATE | RDW_NOERASE | RDW_ALLCHILDREN | RDW_UPDATENOW) != FALSE;
#else
    (void) window;
    return false;
#endif
}

// Moves a window that grew past its screen's edge back, and makes it no wider than the screen. Elsewhere than on Windows
// it does nothing.
bool KeepWindowOnScreen (void* window)
{
#if defined (WINDOWS)
    const HWND hwnd = static_cast<HWND> (window);
    RECT rect = {};
    MONITORINFO screen = {};
    screen.cbSize = sizeof (screen);
    const HMONITOR monitor = hwnd == nullptr ? nullptr : ::MonitorFromWindow (hwnd, MONITOR_DEFAULTTONULL);
    if (monitor == nullptr || !::GetWindowRect (hwnd, &rect) || !::GetMonitorInfoW (monitor, &screen)) {
        return false;
    }
    const LONG width = std::min (rect.right - rect.left, screen.rcWork.right - screen.rcWork.left);
    const LONG left = std::max (screen.rcWork.left, std::min (rect.left, screen.rcWork.right - width));
    if (rect.right <= screen.rcWork.right || (left == rect.left && width == rect.right - rect.left)) {
        return false;
    }
    return ::SetWindowPos (hwnd, nullptr, left, rect.top, width, rect.bottom - rect.top, SWP_NOZORDER | SWP_NOACTIVATE) != FALSE;
#else
    (void) window;
    return false;
#endif
}

// Where the mouse is from the left of a dialog item, in the dialog's units
bool GetMouseXInItem (short dialId, short itemId, double resolutionFactor, short& x)
{
#if defined (WINDOWS)
    const HWND item = static_cast<HWND> (DGGetDialogItemWindow (dialId, itemId));
    POINT point = {};
    if (item == nullptr || !::GetCursorPos (&point) || !::ScreenToClient (item, &point)) {
        return false;
    }
    x = static_cast<short> (point.x / (resolutionFactor > 0.0 ? resolutionFactor : 1.0));
    return true;
#else
    (void) resolutionFactor;
    DGMousePosData mouse;
    DGGetMousePosition (dialId, &mouse);
    if (mouse.itemId != itemId) {
        return false;
    }
    x = mouse.xPos;
    return true;
#endif
}

// Draws a dialog item and its parts (a list's header) again, over what is there, once the pending messages are handled.
// Only on Windows: elsewhere the item's own redraw is enough.
void InvalidateItemWindow (short dialId, short itemId)
{
#if defined (WINDOWS)
    const HWND itemWindow = DGGetDialogItemWindow (dialId, itemId);
    if (itemWindow != nullptr) {
        ::RedrawWindow (itemWindow, nullptr, nullptr, RDW_INVALIDATE | RDW_NOERASE | RDW_ALLCHILDREN | RDW_FRAME);
    }
#else
    (void) dialId;
    (void) itemId;
#endif
}

// The width of a text in a dialog item's font, in DG's units (the screen's pixels divided by
// the item's resolution factor). The DevKit has no text measure: on Windows the item's own font (else the system's
// message font) measures it; elsewhere about 6.2 units a character, the width of the dialog font's average character.
short MeasureDialogItemText (short dialId, short itemId, double resolutionFactor, const GS::UniString& text, bool bold)
{
    if (text.IsEmpty ()) {
        return 0;
    }
#if defined (WINDOWS)
    const double factor = resolutionFactor > 0.0 ? resolutionFactor : 1.0;
    const HWND itemWindow = DGGetDialogItemWindow (dialId, itemId);
    HDC dc = ::GetDC (itemWindow);
    if (dc != nullptr) {
        LOGFONTW logFont = {};
        HFONT itemFont = itemWindow != nullptr ? reinterpret_cast<HFONT> (::SendMessageW (itemWindow, WM_GETFONT, 0, 0)) : nullptr;
        if (itemFont == nullptr || ::GetObjectW (itemFont, sizeof (logFont), &logFont) == 0) {
            NONCLIENTMETRICSW metrics = {};
            metrics.cbSize = sizeof (metrics);
            ::SystemParametersInfoW (SPI_GETNONCLIENTMETRICS, sizeof (metrics), &metrics, 0);
            logFont = metrics.lfMessageFont;   // already in the screen's pixels
        }
        if (bold) {
            logFont.lfWeight = FW_BOLD;
        }
        const HFONT font = ::CreateFontIndirectW (&logFont);
        const HGDIOBJ previous = ::SelectObject (dc, font);
        SIZE size = {};
        const auto chars = text.ToUStr ();
        ::GetTextExtentPoint32W (dc, reinterpret_cast<LPCWSTR> (chars.Get ()), static_cast<int> (text.GetLength ()), &size);
        ::SelectObject (dc, previous);
        ::DeleteObject (font);
        ::ReleaseDC (itemWindow, dc);
        if (size.cx > 0) {
            return static_cast<short> (std::lround (size.cx / factor));
        }
    }
#else
    (void) dialId;
    (void) itemId;
    (void) resolutionFactor;
#endif
    return static_cast<short> (std::lround (text.GetLength () * (bold ? 6.8 : 6.2)));
}
