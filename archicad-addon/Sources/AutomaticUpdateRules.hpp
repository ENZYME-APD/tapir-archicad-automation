#pragma once

// Standard C++ only, no Archicad header: tools/tests/test_automatic_update_rules.py compiles this file on its own.
//
// Whether Tapir updates itself without being asked ("Update Tapir Automatically" in the Tapir menu, the
// autoUpdateAddOn key of Documents/Tapir/config.json, off until the user turns it on). It then downloads the Tapir Installer in the
// background and lets it install the new version when Archicad closes, as "Update when Archicad closes" does, but
// without a dialog or an installer window (TapirPalette::StartAutomaticUpdate).

struct AutomaticUpdateState {
    bool isPublishedBuild = false;       // a release (ADDON_RELEASE_BUILD), or a beta on the Beta channel: a build of a pull request or a local build never replaces itself
    bool isTurnedOn = false;           // the menu item
    bool officeAllows = false;         // no office policy, or its addOn.updates is "offer"
    bool looksByItself = false;        // onlineChecks is not "onRequest": then Tapir never goes online without being asked
    bool hasNewerVersion = false;      // a newer release with an Add-On for this Archicad is known
    bool hasInstaller = false;         // ... and with the Tapir Installer of this system
    bool isPending = false;            // an update of this Add-On file is on its way or waits for Archicad to close
    bool canReplaceAddOn = false;      // without administrator rights
    int  earlierAttempts = 0;          // how often the installer was started for that release already
};

enum class AutomaticUpdate {
    Start,
    No,                   // nothing to do, or not wanted
    NeedsAdministrator,   // only an administrator can replace the Add-On: the update is offered, never prompted for
    GaveUp                // MaxAutomaticUpdateAttempts starts of the installer did not install the release
};

// An installer that ran and did not install the release (a locked or a protected file) is not tried again for ever.
constexpr int MaxAutomaticUpdateAttempts = 3;

// Whether the menu item is ticked: only while Tapir may in fact update itself.
bool IsAutomaticUpdateEffective (bool isTurnedOn, bool officeAllows, bool looksByItself);

AutomaticUpdate DecideAutomaticUpdate (const AutomaticUpdateState& state);
