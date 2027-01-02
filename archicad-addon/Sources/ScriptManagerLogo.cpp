#include "ScriptManagerLogo.hpp"
#include "AddOnLanguage.hpp"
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
#include <objidl.h>
namespace Gdiplus {   // its headers use the min and max that NOMINMAX leaves out
using std::max;
using std::min;
}
#include <gdiplus.h>
#pragma comment (lib, "comctl32.lib")
#pragma comment (lib, "dwmapi.lib")
#pragma comment (lib, "gdiplus.lib")
#endif

static const GS::Guid logoGuid ("{5D2E9A71-3C64-4B0F-9E58-1A7C40D6B2F3}");
static constexpr short LogoWindowSize = 48;
#if defined (WINDOWS)
static constexpr short LogoSize = LogoWindowSize;   // for its clicks and its tooltip; DrawLogo draws it
#else
static constexpr short LogoSize = 40;
#endif

#if defined (WINDOWS)
static bool minimisedByMouse = false;   // the title bar's button was clicked, and where on the screen
static POINT minimiseClick = {};
static DWORD logoShownAt = 0;
static bool logoUnderMouse = false;

// Tapir's logo (TapirLogoRail_40x40.svg), 128 x 128: the round mark with the tapir left out of it, and the eye
static const Gdiplus::PointF LogoShape[] = {
    { 64.0f, 0.0f }, { 36.0f, 0.0f }, { 12.4f, 18.0f }, { 3.6f, 42.8f }, { 6.4f, 42.8f }, { 8.4f, 42.4f },
    { 9.6f, 42.0f }, { 14.4f, 40.0f }, { 19.6f, 38.8f }, { 25.2f, 38.0f }, { 26.4f, 34.0f }, { 28.4f, 30.8f },
    { 32.4f, 30.8f }, { 36.4f, 31.2f }, { 36.4f, 33.6f }, { 35.2f, 37.2f }, { 64.8f, 36.4f }, { 100.4f, 50.0f },
    { 113.6f, 79.6f }, { 114.4f, 81.6f }, { 110.0f, 82.8f }, { 108.0f, 84.4f }, { 106.0f, 86.0f }, { 94.0f, 74.8f },
    { 93.2f, 75.6f }, { 92.4f, 76.8f }, { 64.4f, 89.6f }, { 38.4f, 90.4f }, { 25.2f, 90.8f }, { 18.0f, 96.0f },
    { 12.4f, 102.0f }, { 24.0f, 117.6f }, { 42.8f, 128.0f }, { 64.0f, 128.0f }, { 99.2f, 128.0f }, { 128.0f, 99.2f },
    { 128.0f, 64.0f }, { 128.0f, 28.8f }, { 99.2f, 0.0f }, { 64.0f, 0.0f }
};

// The window is only the round mark, with smooth edges and nothing around it: a light disc whose rim shows around the
// dark mark, so that it can be seen on a white drawing and on a dark one. Green while the mouse is on it.
static void DrawLogo (HWND window)
{
    static ULONG_PTR drawing = 0;
    if (drawing == 0) {
        Gdiplus::GdiplusStartupInput input;
        if (Gdiplus::GdiplusStartup (&drawing, &input, nullptr) != Gdiplus::Ok) {
            return;
        }
    }
    RECT rect = {};
    ::GetWindowRect (window, &rect);
    SIZE size = { rect.right - rect.left, rect.bottom - rect.top };
    if (size.cx <= 0 || size.cy <= 0) {
        return;
    }
    BITMAPINFO info = {};
    info.bmiHeader.biSize = sizeof (info.bmiHeader);
    info.bmiHeader.biWidth = size.cx;
    info.bmiHeader.biHeight = -size.cy;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    const HDC screen = ::GetDC (nullptr);
    const HDC memory = ::CreateCompatibleDC (screen);
    const HBITMAP bitmap = ::CreateDIBSection (screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (bitmap != nullptr) {
        const HGDIOBJ before = ::SelectObject (memory, bitmap);
        {
            Gdiplus::Bitmap picture (size.cx, size.cy, 4 * size.cx, PixelFormat32bppPARGB, static_cast<BYTE*> (bits));
            Gdiplus::Graphics graphics (&picture);
            graphics.SetSmoothingMode (Gdiplus::SmoothingModeAntiAlias);
            graphics.SetPixelOffsetMode (Gdiplus::PixelOffsetModeHighQuality);
            const Gdiplus::REAL side = static_cast<Gdiplus::REAL> (std::min (size.cx, size.cy));
            const Gdiplus::REAL rim = side / 24.0f;
            const Gdiplus::SolidBrush light (Gdiplus::Color (255, 0xF4, 0xF6, 0xF6));
            const Gdiplus::SolidBrush mark (logoUnderMouse ? Gdiplus::Color (255, 0x06, 0xA6, 0x47) : Gdiplus::Color (255, 0x26, 0x32, 0x38));
            graphics.FillEllipse (&light, 0.5f, 0.5f, side - 1.0f, side - 1.0f);
            graphics.TranslateTransform (rim, rim);
            graphics.ScaleTransform ((side - 2.0f * rim) / 128.0f, (side - 2.0f * rim) / 128.0f);
            Gdiplus::GraphicsPath shape;
            shape.AddBeziers (LogoShape, static_cast<INT> (sizeof (LogoShape) / sizeof (LogoShape[0])));
            shape.CloseFigure ();
            graphics.FillPath (&mark, &shape);
            graphics.FillEllipse (&mark, 55.2f, 55.2f, 8.8f, 8.8f);
        }
        POINT origin = {};
        BLENDFUNCTION blend = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
        ::UpdateLayeredWindow (window, screen, nullptr, &size, memory, &origin, 0, &blend, ULW_ALPHA);
        ::SelectObject (memory, before);
        ::DeleteObject (bitmap);
    }
    ::DeleteDC (memory);
    ::ReleaseDC (nullptr, screen);
}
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
        case WM_MOUSEMOVE:
            if (!logoUnderMouse) {
                logoUnderMouse = true;
                DrawLogo (::GetAncestor (hwnd, GA_ROOT));
                TRACKMOUSEEVENT leave = { sizeof (leave), TME_LEAVE, hwnd, 0 };
                ::TrackMouseEvent (&leave);
            }
            break;
        case WM_MOUSELEAVE:
            logoUnderMouse = false;
            DrawLogo (::GetAncestor (hwnd, GA_ROOT));
            break;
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
        // No frame, corners or shadow of Windows': the window has the shape of what DrawLogo draws
        const int square = 1;      // DWMWCP_DONOTROUND
        const int noFrame = 1;     // DWMNCRP_DISABLED
        ::DwmSetWindowAttribute (window, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &square, sizeof (square));
        ::DwmSetWindowAttribute (window, 2 /* DWMWA_NCRENDERING_POLICY */, &noFrame, sizeof (noFrame));
        const LONG_PTR style = ::GetWindowLongPtrW (window, GWL_EXSTYLE);
        ::SetWindowLongPtrW (window, GWL_EXSTYLE, style & ~static_cast<LONG_PTR> (WS_EX_LAYERED));   // one that DG made see-through is drawn otherwise
        ::SetWindowLongPtrW (window, GWL_EXSTYLE, (style | WS_EX_LAYERED) & ~static_cast<LONG_PTR> (WS_EX_WINDOWEDGE | WS_EX_DLGMODALFRAME));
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
    logoUnderMouse = false;
    if (logoWindow != nullptr) {
        DrawLogo (logoWindow);
    }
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
        *toolTipText = GetLocalizedString (ID_SCRIPT_MANAGER_STRINGS, ID_SCRIPT_MANAGER_STRINGS_TIP_LOGO);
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
    constexpr LONG_PTR buttons = WS_MINIMIZEBOX | WS_MAXIMIZEBOX;
    if ((style & buttons) != buttons) {
        ::SetWindowLongPtrW (hwnd, GWL_STYLE, style | buttons);
        ::SetWindowPos (hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }
    return ::SetWindowSubclass (hwnd, TitleBarProc, 2, reinterpret_cast<DWORD_PTR> (minimise)) != FALSE;
#else
    (void) window;
    (void) minimise;
    return false;
#endif
}

bool IsWindowMaximised (void* window)
{
#if defined (WINDOWS)
    return window != nullptr && ::IsZoomed (static_cast<HWND> (window)) != FALSE;
#else
    (void) window;
    return false;
#endif
}

void RestoreMaximisedWindow (void* window)
{
#if defined (WINDOWS)
    if (IsWindowMaximised (window)) {
        ::ShowWindow (static_cast<HWND> (window), SW_SHOWNOACTIVATE);   // its own size again
    }
#else
    (void) window;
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
