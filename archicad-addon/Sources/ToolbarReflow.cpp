#include "ToolbarReflow.hpp"

#include "APIEnvir.h"
#include "ACAPinc.h"

#if defined (WINDOWS) && defined (ServerMainVers_3000)

#include "Config.hpp"
#include "TapirPalette.hpp"

#include "DGDialogLayoutScheme.hpp"
#include "File.hpp"
#include "FileSystem.hpp"
#include "ObjectState.hpp"
#include "ObjectStateJSONConversion.hpp"

#include <algorithm>
#include <memory>
#include <tuple>
#include <vector>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#pragma comment (lib, "comctl32.lib")

namespace {

constexpr UINT_PTR SubclassId = 0x54415052;   // 'TAPR'
constexpr int StartRest = 6;                  // looks at the toolbars, SizeRest apart
constexpr int StartLimit = 600;               // looks: then there are no toolbars to wait for
constexpr UINT SizeRest = 300;                // milliseconds: the window is resized in many steps, looked at once it rests

HWND mainWindow = nullptr;
UINT_PTR restTimer = 0;
LONG widthLaidOut = 0;                        // the window's, at the last reflow
bool startDone = false;                       // the rows the last session left were looked at
int ticksOfStart = 0;
int ticksUnchanged = 0;
size_t barsSeen = 0;                          // while Archicad opens them at its start
std::unique_ptr<DG::DialogLayoutScheme> layoutBefore;   // before the first step of the resize: the user's order

struct Bar {
    GS::Guid guid;
    GSIndex  row = 0;
    Int32    position = 0;    // from the left end of the row, in pixels
    HWND     window = nullptr;
    short    dialogId = 0;    // negative: a toolbar, positive: a palette
};

// The toolbars and palettes docked along the top that are on the screen, row by row, each from the left. Archicad's
// list also names toolbars that are not open (shown, but without a dialog): these keep the place it has for them.
std::vector<Bar> TopBars (DG::DialogLayoutScheme& scheme)
{
    std::vector<Bar> bars;
    for (const auto& item : scheme.GetDockedPalettes ()) {
        const GS::Guid guid = item.key;
        const short dialogId = item.value ? DG::dialogLayoutSchemeManager.GetDialogId (guid) : 0;
        if (dialogId == 0 || scheme.GetDockType (guid) != DG::Dock::Fix) {
            continue;
        }
        const DG::FixedSizedDockData& data = scheme.GetFixedSizeDockData (guid);
        if (data.GetDockState () != DG::DockTop) {
            continue;
        }
        Bar bar;
        bar.guid = guid;
        bar.dialogId = dialogId;
        bar.row = data.GetDockRow ();
        bar.position = data.GetPosition ();
        bar.window = static_cast<HWND> (DGGetDialogWindow (dialogId));
        if (bar.window != nullptr && ::IsWindowVisible (bar.window)) {
            bars.push_back (bar);
        }
    }
    std::sort (bars.begin (), bars.end (), [] (const Bar& a, const Bar& b) {
        return a.row != b.row ? a.row < b.row : a.position < b.position;
    });
    return bars;
}

LONG WidthOf (const Bar& bar)
{
    RECT rect = {};
    ::GetWindowRect (bar.window, &rect);
    return rect.right - rect.left;
}

// A picture of the window as it is, laid over it while the bars move: without it each step shows, as Archicad draws the
// whole window again for each. It is gone once the bars are in place and drawn.
class StillPicture {
public:
    explicit StillPicture (HWND window)
    {
        RECT client = {};
        POINT origin = {};
        ::GetClientRect (window, &client);
        ::ClientToScreen (window, &origin);
        const SIZE size = { client.right, client.bottom };
        const HDC screen = ::GetDC (nullptr);
        const HDC memory = ::CreateCompatibleDC (screen);
        const HBITMAP bitmap = ::CreateCompatibleBitmap (screen, size.cx, size.cy);
        if (memory != nullptr && bitmap != nullptr) {
            const HGDIOBJ old = ::SelectObject (memory, bitmap);
            if (::BitBlt (memory, 0, 0, size.cx, size.cy, screen, origin.x, origin.y, SRCCOPY)) {
                // Owned by Archicad's window: above it, below what covers it. Clicks go through to the window.
                picture = ::CreateWindowExW (WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, L"STATIC", nullptr,
                    WS_POPUP, origin.x, origin.y, size.cx, size.cy, window, nullptr, nullptr, nullptr);
                POINT source = {};
                BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, 0 };
                if (picture != nullptr && ::UpdateLayeredWindow (picture, screen, &origin, const_cast<SIZE*> (&size), memory, &source, 0, &blend, ULW_OPAQUE)) {
                    ::ShowWindow (picture, SW_SHOWNOACTIVATE);
                }
            }
            ::SelectObject (memory, old);
        }
        ::DeleteObject (bitmap);
        ::DeleteDC (memory);
        ::ReleaseDC (nullptr, screen);
    }

    ~StillPicture ()
    {
        if (picture != nullptr) {
            ::RedrawWindow (mainWindow, nullptr, nullptr, RDW_UPDATENOW | RDW_ALLCHILDREN);
            ::DestroyWindow (picture);
        }
    }

    StillPicture (const StillPicture&) = delete;
    StillPicture& operator= (const StillPicture&) = delete;

private:
    HWND picture = nullptr;
};

// Gives Archicad the new layout. It hides the bars for it and expects each to be shown again; shown one after the other
// they push each other to other rows, unless all of them were hidden before.
void Apply (DG::DialogLayoutScheme& layout)
{
    struct Shown {
        short         dialogId;
        DG::DockState side;
        GSIndex       row;
        Int32         position;
    };
    std::vector<Shown> shown;   // on every side, and the ones that float: Archicad hides them all
    for (const auto& item : layout.GetDockedPalettes ()) {
        const GS::Guid guid = item.key;
        const short dialogId = DG::dialogLayoutSchemeManager.GetDialogId (guid);
        if (dialogId != 0 && layout.GetDockType (guid) == DG::Dock::Fix && DGIsModelessDialogVisible (dialogId)) {
            const DG::FixedSizedDockData& data = layout.GetFixedSizeDockData (guid);
            shown.push_back ({ dialogId, data.GetDockState (), data.GetDockRow (), data.GetPosition () });
        }
    }
    std::sort (shown.begin (), shown.end (), [] (const Shown& a, const Shown& b) {
        return std::tie (a.side, a.row, a.position) < std::tie (b.side, b.row, b.position);
    });

    const StillPicture still (mainWindow);
    auto& manager = DG::dialogLayoutSchemeManager;
    manager.BeginLayout ();     // one step: Archicad draws its window again once, not after each bar
    for (const Shown& bar : shown) {
        DGHideModelessDialog (bar.dialogId);
    }
    manager.EndLayout ();
    manager.BeginLayout (&layout);
    for (const Shown& bar : shown) {
        DGShowModelessDialog (bar.dialogId, DG_DF_FIRST);
    }
    manager.EndLayout ();
    // Docked again too, in a frame that cuts its end off, and the first fit does not always get all it asks for.
    for (int i = 0; i < 3 && !TapirPalette::FitToFrame (); ++i) {}
}

// The user's order, kept in Documents/Tapir/toolbars.json for the next start: Archicad opens its window small, moves the
// bars to other rows in it, and only then makes it as large as it was.
IO::Location OrderFile ()
{
    IO::Location location;
    IO::fileSystem.GetSpecialLocation (IO::FileSystem::UserDocuments, &location);
    location.AppendToLocal (IO::Name ("Tapir"));
    location.AppendToLocal (IO::Name ("toolbars.json"));
    return location;
}

GS::Array<GS::UniString> savedOrder;

void LoadOrder ()
{
    savedOrder.Clear ();
    try {
        IO::File file (OrderFile ());
        GS::ObjectState os;
        if (file.GetStatus () == NoError && file.Open (IO::File::ReadMode) == NoError && JSON::ConvertToObjectState (file, os) == NoError && os.Contains ("order")) {
            os.Get ("order", savedOrder);
        }
    } catch (...) {
        savedOrder.Clear ();   // not a file of ours: Archicad's order is taken
    }
}

void SaveOrder (const std::vector<Bar>& bars)
{
    GS::Array<GS::UniString> order;
    for (const Bar& bar : bars) {
        order.Push (bar.guid.ToUniString ());
    }
    if (order.IsEmpty () || order == savedOrder) {
        return;
    }
    savedOrder = order;
    try {
        GS::ObjectState os;
        const auto& orderList = os.AddList<GS::UniString> ("order");
        for (const GS::UniString& guid : order) {
            orderList (guid);
        }
        IO::File file (OrderFile (), IO::File::OnNotFound::Create);
        if (file.GetStatus () == NoError && file.Open (IO::File::WriteEmptyMode) == NoError) {
            constexpr bool prettyPrint = true;
            JSON::CreateFromObjectState (os, file, prettyPrint);
        }
    } catch (...) {
        // The next start then takes Archicad's order
    }
}

// Each row filled before the next one starts, in the order of the bars.
void FillRows (std::vector<Bar>& bars, LONG rowWidth)
{
    GSIndex row = 0;
    LONG position = 0;
    for (Bar& bar : bars) {
        const LONG width = WidthOf (bar);
        if (position > 0 && position + width > rowWidth) {
            ++row;
            position = 0;
        }
        bar.row = row;
        bar.position = static_cast<Int32> (position);
        position += width;
    }
}

void Reflow ()
{
    DG::DialogLayoutScheme layout;
    DG::dialogLayoutSchemeManager.SaveLayout (&layout);
    const std::vector<Bar> now = TopBars (layout);

    // The bars as they were before the resize, since Archicad may have moved them to other rows; one opened meanwhile last.
    std::vector<Bar> bars;
    if (widthLaidOut == 0) {
        for (const GS::UniString& guid : savedOrder) {
            const auto found = std::find_if (now.begin (), now.end (), [&] (const Bar& bar) { return bar.guid.ToUniString () == guid; });
            if (found != now.end ()) {
                bars.push_back (*found);
            }
        }
    } else if (layoutBefore != nullptr) {
        for (const Bar& before : TopBars (*layoutBefore)) {
            if (std::any_of (now.begin (), now.end (), [&] (const Bar& bar) { return bar.guid == before.guid; })) {
                bars.push_back (before);
            }
        }
    }
    for (const Bar& bar : now) {
        if (std::none_of (bars.begin (), bars.end (), [&] (const Bar& other) { return other.guid == bar.guid; })) {
            bars.push_back (bar);
        }
    }

    // With the width it had (back from the taskbar, or only higher) the bars go back to the rows the user has them in.
    RECT client = {};
    ::GetClientRect (mainWindow, &client);
    if (client.right != widthLaidOut) {
        FillRows (bars, client.right);
        widthLaidOut = client.right;
    }

    bool changed = false;
    for (const Bar& bar : bars) {
        DG::FixedSizedDockData& data = layout.GetFixedSizeDockData (bar.guid);
        if (data.GetDockRow () != bar.row || data.GetPosition () != bar.position) {
            data.SetDockRow (bar.row);
            data.SetPosition (bar.position);
            changed = true;
        }
    }
    if (changed) {
        Apply (layout);
    }
    SaveOrder (bars);
}

// Archicad opens its toolbars one after the other when it starts, and a new layout given meanwhile loses those that are
// not open yet: only once none came for a while.
bool AllBarsAreOpen ()
{
    DG::DialogLayoutScheme layout;
    DG::dialogLayoutSchemeManager.SaveLayout (&layout);
    const std::vector<Bar> bars = TopBars (layout);
    const bool hasToolbar = std::any_of (bars.begin (), bars.end (), [] (const Bar& bar) { return bar.dialogId < 0; });
    ticksUnchanged = hasToolbar && bars.size () == barsSeen ? ticksUnchanged + 1 : 0;
    barsSeen = bars.size ();
    return ticksUnchanged >= StartRest || ++ticksOfStart >= StartLimit;
}

VOID CALLBACK RestTimerProc (HWND, UINT, UINT_PTR, DWORD)
{
    const int button = ::GetSystemMetrics (SM_SWAPBUTTON) != 0 ? VK_RBUTTON : VK_LBUTTON;
    if (::GetAsyncKeyState (button) < 0 || !::IsWindowEnabled (mainWindow) || ::IsIconic (mainWindow)) {
        return;   // still dragged, or a dialog is open: at the next tick
    }
    if (!DG::dialogLayoutSchemeManager.IsProcessingEnabled ()) {
        return;   // Archicad is laying out its palettes itself
    }
    if (!startDone && !AllBarsAreOpen ()) {
        return;
    }
    startDone = true;
    if (Config::Instance ().ToolbarsFitWindow ()) {
        Reflow ();
    }
    ::KillTimer (nullptr, restTimer);
    restTimer = 0;
    layoutBefore.reset ();
}

void ReflowWhenTheSizeRests ()
{
    if (restTimer != 0) {
        ::KillTimer (nullptr, restTimer);
    }
    restTimer = ::SetTimer (nullptr, 0, SizeRest, RestTimerProc);
}

LRESULT CALLBACK MainWindowProc (HWND window, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR)
{
    if (message == WM_SIZE) {
        if (layoutBefore == nullptr) {   // Archicad has not moved a bar yet; it also does when the window is minimised
            layoutBefore = std::make_unique<DG::DialogLayoutScheme> ();
            DG::dialogLayoutSchemeManager.SaveLayout (layoutBefore.get ());
        }
        if (wParam != SIZE_MINIMIZED) {
            ReflowWhenTheSizeRests ();
        }
    }
    return ::DefSubclassProc (window, message, wParam, lParam);
}

}

void ToolbarReflow::Start ()
{
    mainWindow = ACAPI_GetMainWindow ();
    if (mainWindow != nullptr && ::SetWindowSubclass (mainWindow, MainWindowProc, SubclassId, 0)) {
        LoadOrder ();
        ReflowWhenTheSizeRests ();   // the rows the last session left
    }
}

bool ToolbarReflow::IsAvailable ()
{
    return mainWindow != nullptr;
}

void ToolbarReflow::ArrangeNow ()
{
    if (mainWindow != nullptr && startDone) {
        widthLaidOut = -1;   // no width the window can have: laid out again, in the order they are in now
        ReflowWhenTheSizeRests ();
    }
}

void ToolbarReflow::KeepOrder ()
{
    // Not while the window is resized or minimised: Archicad's own rows then, not the user's.
    if (widthLaidOut == 0 || layoutBefore != nullptr || !Config::Instance ().ToolbarsFitWindow ()) {
        return;
    }
    DG::DialogLayoutScheme layout;
    DG::dialogLayoutSchemeManager.SaveLayout (&layout);
    SaveOrder (TopBars (layout));
}

void ToolbarReflow::Stop ()
{
    if (restTimer != 0) {
        ::KillTimer (nullptr, restTimer);
        restTimer = 0;
    }
    if (mainWindow != nullptr) {
        ::RemoveWindowSubclass (mainWindow, MainWindowProc, SubclassId);
        mainWindow = nullptr;
    }
    layoutBefore.reset ();
}

#else

void ToolbarReflow::Start () {}
bool ToolbarReflow::IsAvailable () { return false; }
void ToolbarReflow::ArrangeNow () {}
void ToolbarReflow::KeepOrder () {}
void ToolbarReflow::Stop () {}

#endif
