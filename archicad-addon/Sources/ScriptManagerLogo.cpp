#include "ScriptManagerLogo.hpp"
#include "ACAPinc.h"
#include "ResourceIds.hpp"

#include <algorithm>

#if defined (WINDOWS)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <dwmapi.h>
#pragma comment (lib, "comctl32.lib")
#pragma comment (lib, "dwmapi.lib")
#endif

static const GS::Guid logoGuid ("{5D2E9A71-3C64-4B0F-9E58-1A7C40D6B2F3}");
static constexpr short LogoWindowSize = 52;
static constexpr short LogoSize = 40;

#if defined (WINDOWS)
static bool minimisedByMouse = false;   // the title bar's button was clicked, and where on the screen
static POINT minimiseClick = {};
static DWORD logoShownAt = 0;
#endif

#if defined (WINDOWS)
// The logo is dragged as a title bar would be. Windows moves the window until the button is let go; when it is where it
// was, the press was a click.
static LRESULT CALLBACK LogoProc (HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR data)
{
    switch (message) {
        case WM_LBUTTONDOWN:
        case WM_LBUTTONDBLCLK: {
            const HWND window = ::GetAncestor (hwnd, GA_ROOT);
            RECT before = {};
            RECT after = {};
            ::GetWindowRect (window, &before);
            ::ReleaseCapture ();
            ::SendMessageW (window, WM_NCLBUTTONDOWN, HTCAPTION, static_cast<LPARAM> (::GetMessagePos ()));   // where the press was: the drag starts there
            ::GetWindowRect (window, &after);
            if (before.left == after.left && before.top == after.top) {
                reinterpret_cast<ScriptManagerLogo*> (data)->Click ();
            }
            return 0;
        }
        case WM_LBUTTONUP:
            return 0;
        case WM_SETCURSOR:
            ::SetCursor (::LoadCursorW (nullptr, MAKEINTRESOURCEW (32649)));   // the hand
            return TRUE;
        case WM_NCDESTROY:
            ::RemoveWindowSubclass (hwnd, LogoProc, id);
            break;
        default:
            break;
    }
    return ::DefSubclassProc (hwnd, message, wParam, lParam);
}
#endif

ScriptManagerLogo::ScriptManagerLogo (const std::function<void ()>& restore)
#if defined (WINDOWS)
    : DG::Palette (DG::NativePoint (), LogoWindowSize, LogoWindowSize, logoGuid, NoGrow, NoClose, NoCaption, NoFrame)
#else
    : DG::Palette (DG::NativePoint (), LogoWindowSize, LogoWindowSize, logoGuid, NoGrow, NoClose, TopCaption, NormalFrame)
#endif
    , logo (GetReference (), DG::Rect ((LogoWindowSize - LogoSize) / 2, (LogoWindowSize - LogoSize) / 2, (LogoWindowSize + LogoSize) / 2, (LogoWindowSize + LogoSize) / 2))
    , restore (restore)
{
    logo.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_RAIL_LOGO));
    logo.Show ();
    Attach (*this);
    logo.Attach (*this);
#if defined (WINDOWS)
    const HWND window = static_cast<HWND> (GetWindow ());
    if (window != nullptr) {
        // Rounded corners and a shadow, from Windows 11 on; before, the corners are square
        const int rounded = 2;   // DWMWCP_ROUND
        ::DwmSetWindowAttribute (window, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &rounded, sizeof (rounded));
        ::SetWindowSubclass (window, LogoProc, 1, reinterpret_cast<DWORD_PTR> (this));
        for (HWND child = ::GetWindow (window, GW_CHILD); child != nullptr; child = ::GetWindow (child, GW_HWNDNEXT)) {
            ::SetWindowSubclass (child, LogoProc, 1, reinterpret_cast<DWORD_PTR> (this));
        }
    }
#endif
}

ScriptManagerLogo::~ScriptManagerLogo ()
{
    logo.Detach (*this);
    Detach (*this);
}

void ScriptManagerLogo::ShowFor (const DG::Palette& window)
{
    const DG::NativeRect frame = window.GetFrameRect ();
    SetFramePosition (DG::NativePoint (frame.GetRight () - GetFrameWidth (), frame.GetTop ()));
#if defined (WINDOWS)
    const HWND logoWindow = static_cast<HWND> (GetWindow ());
    if (logoWindow != nullptr && minimisedByMouse) {
        // Its middle under the mouse, and all of it on the screen
        RECT size = {};
        ::GetWindowRect (logoWindow, &size);
        const LONG width = size.right - size.left;
        const LONG height = size.bottom - size.top;
        LONG x = minimiseClick.x - width / 2;
        LONG y = minimiseClick.y - height / 2;
        MONITORINFO screen = {};
        screen.cbSize = sizeof (screen);
        const HMONITOR monitor = ::MonitorFromPoint (minimiseClick, MONITOR_DEFAULTTONULL);
        if (monitor != nullptr && ::GetMonitorInfoW (monitor, &screen)) {
            x = std::max (screen.rcWork.left, std::min (x, screen.rcWork.right - width));
            y = std::max (screen.rcWork.top, std::min (y, screen.rcWork.bottom - height));
        }
        ::SetWindowPos (logoWindow, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    minimisedByMouse = false;
    logoShownAt = ::GetTickCount ();
#endif
    Show ();
    BringToFront ();
}

void ScriptManagerLogo::Click ()
{
#if defined (WINDOWS)
    // The second half of a double click on the minimise button, which the logo is now under
    if (::GetTickCount () - logoShownAt < ::GetDoubleClickTime ()) {
        return;
    }
#endif
    restore ();
}

void ScriptManagerLogo::ImageClicked (const DG::ImageClickEvent&)
{
#if !defined (WINDOWS)
    Click ();
#endif
}

void ScriptManagerLogo::ItemToolTipRequested (const DG::ItemHelpEvent&, GS::UniString* toolTipText)
{
    if (toolTipText != nullptr) {
        *toolTipText = RSGetIndString (ID_SCRIPT_MANAGER_STRINGS, ID_SCRIPT_MANAGER_STRINGS_TIP_LOGO, ACAPI_GetOwnResModule ());
    }
}

#if defined (WINDOWS)
static LRESULT CALLBACK TitleBarProc (HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam, UINT_PTR id, DWORD_PTR data)
{
    if (message == WM_SYSCOMMAND && (wParam & 0xFFF0) == SC_MINIMIZE) {
        // Windows says where the mouse was; nothing (or -1) when it was done by a key
        minimisedByMouse = lParam != 0 && lParam != -1;
        minimiseClick.x = static_cast<short> (LOWORD (lParam));
        minimiseClick.y = static_cast<short> (HIWORD (lParam));
        (*reinterpret_cast<const std::function<void ()>*> (data)) ();
        return 0;
    }
    if (message == WM_NCDESTROY) {
        ::RemoveWindowSubclass (hwnd, TitleBarProc, id);
    }
    return ::DefSubclassProc (hwnd, message, wParam, lParam);
}
#endif

bool UseTitleBarMinimise (void* window, const std::function<void ()>* minimise)
{
#if defined (WINDOWS)
    const HWND hwnd = static_cast<HWND> (window);
    if (hwnd == nullptr) {
        return false;
    }
    const LONG_PTR style = ::GetWindowLongPtrW (hwnd, GWL_STYLE);
    if ((style & WS_CAPTION) != WS_CAPTION) {
        return false;
    }
    if ((style & WS_MINIMIZEBOX) == 0) {
        ::SetWindowLongPtrW (hwnd, GWL_STYLE, style | WS_MINIMIZEBOX);
        ::SetWindowPos (hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }
    return ::SetWindowSubclass (hwnd, TitleBarProc, 2, reinterpret_cast<DWORD_PTR> (minimise)) != FALSE;
#else
    (void) window;
    (void) minimise;
    return false;
#endif
}

WindowCloak::WindowCloak (void* window) : window (window)
{
#if defined (WINDOWS)
    if (window != nullptr) {
        const BOOL on = TRUE;
        ::DwmSetWindowAttribute (static_cast<HWND> (window), 3 /* DWMWA_TRANSITIONS_FORCEDISABLED */, &on, sizeof (on));
        ::DwmSetWindowAttribute (static_cast<HWND> (window), 13 /* DWMWA_CLOAK */, &on, sizeof (on));
    }
#endif
}

WindowCloak::~WindowCloak ()
{
#if defined (WINDOWS)
    if (window != nullptr) {
        const HWND hwnd = static_cast<HWND> (window);
        ::RedrawWindow (hwnd, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN | RDW_UPDATENOW);
        ::DwmFlush ();   // what was drawn is on its way to the screen before the window shows
        const BOOL off = FALSE;
        ::DwmSetWindowAttribute (hwnd, 13 /* DWMWA_CLOAK */, &off, sizeof (off));
    }
#endif
}
