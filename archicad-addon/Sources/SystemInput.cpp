#include "SystemInput.hpp"

#if defined (_WIN32)

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace SystemInput {

static bool IsArchicadInFront ()
{
    DWORD processId = 0;
    GetWindowThreadProcessId (GetForegroundWindow (), &processId);
    return processId == GetCurrentProcessId ();
}

// The low bit of GetAsyncKeyState tells whether the key was pressed since the previous call, the high bit whether
// it is down now; both count, so a quick tap between two steps is not missed.
static bool PressedSinceLastCall (int virtualKey)
{
    return (GetAsyncKeyState (virtualKey) & 0x8001) != 0;
}

void Reset ()
{
    GetAsyncKeyState (VK_ESCAPE);
    GetAsyncKeyState (VK_LBUTTON);
}

bool WasEscPressed ()
{
    return PressedSinceLastCall (VK_ESCAPE) && IsArchicadInFront ();
}

bool WasClickedIn (double left, double top, double right, double bottom)
{
    if (!PressedSinceLastCall (VK_LBUTTON)) {
        return false;
    }
    POINT cursor = {};
    if (!GetCursorPos (&cursor)) {
        return false;
    }
    return cursor.x >= left && cursor.x < right && cursor.y >= top && cursor.y < bottom;
}

}

#elif defined (__APPLE__)

#include <ApplicationServices/ApplicationServices.h>

namespace SystemInput {

static constexpr CGKeyCode EscapeKeyCode = 0x35;   // kVK_Escape of Carbon's Events.h

// How many times the left button went down in this login session; a change since the last call is a click.
static uint32_t leftMouseDownCount = 0;

static uint32_t LeftMouseDownCount ()
{
    return CGEventSourceCounterForEventType (kCGEventSourceStateCombinedSessionState, kCGEventLeftMouseDown);
}

void Reset ()
{
    leftMouseDownCount = LeftMouseDownCount ();
}

bool WasEscPressed ()
{
    return CGEventSourceKeyState (kCGEventSourceStateCombinedSessionState, EscapeKeyCode);
}

bool WasClickedIn (double left, double top, double right, double bottom)
{
    const uint32_t count = LeftMouseDownCount ();
    if (count == leftMouseDownCount) {
        return false;
    }
    leftMouseDownCount = count;
    CGEventRef event = CGEventCreate (nullptr);
    if (event == nullptr) {
        return false;
    }
    const CGPoint cursor = CGEventGetLocation (event);   // global coordinates, top left origin, like DG's
    CFRelease (event);
    return cursor.x >= left && cursor.x < right && cursor.y >= top && cursor.y < bottom;
}

}

#else

namespace SystemInput {

void Reset () {}
bool WasEscPressed () { return false; }
bool WasClickedIn (double, double, double, double) { return false; }

}

#endif
