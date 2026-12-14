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
#include <unistd.h>

namespace SystemInput {

// Asks the Process Manager, not NSWorkspace's frontmostApplication or NSRunningApplication's isActive: those only
// change when the main run loop turns, and a running command keeps it from turning, so they would still name the
// application that was in front when the command started. GetFrontProcess is deprecated but still answers the
// window server's current front application. If it fails, Esc and the Stop button keep working as before.
static bool IsArchicadInFront ()
{
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    ProcessSerialNumber front = {};
    pid_t frontPid = 0;
    if (GetFrontProcess (&front) != noErr || GetProcessPID (&front, &frontPid) != noErr) {
        return true;
    }
#pragma clang diagnostic pop
    return frontPid == getpid ();
}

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
    return CGEventSourceKeyState (kCGEventSourceStateCombinedSessionState, EscapeKeyCode) && IsArchicadInFront ();
}

bool WasClickedIn (double left, double top, double right, double bottom)
{
    const uint32_t count = LeftMouseDownCount ();
    if (count == leftMouseDownCount) {
        return false;
    }
    leftMouseDownCount = count;
    // The counter and the pointer are the whole session's: a click in another application's window that covers the
    // palette's place is no Stop.
    if (!IsArchicadInFront ()) {
        return false;
    }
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
