#pragma once

#include "OnlineCheckRules.hpp"
#include "VersionChecker.hpp"

// When Tapir goes online by itself (the onlineChecks setting of Documents/Tapir/config.json, OnlineCheckRules.hpp),
// and what it remembers of the last time it did, in Documents/Tapir/online-checks.json:
//   { "version": 2,
//     "updateChecks": { "<Archicad main version>": { "checkedAt": <seconds since 1970>, "latestVersion": ...,
//         "channel": "stable"|"beta", "latestVersionName": ..., "latestVersionDownloadUrl": ..., "latestInstallerDownloadUrl": ...,
//         "automaticVersion": ..., "automaticAttempts": <number> }, ... },
//     "scriptDownloadedAt": <seconds since 1970> }
// The update check is kept per Archicad version, because the release it found is read for that version's add-on file:
// the Archicads of one user share the file but not their update results. The script download is shared, like the
// folder it downloads to. A missing or broken file reads as "never": Tapir then goes online at the next start unless
// the setting is onRequest.
namespace OnlineChecks {

// What Tapir does online by itself.
enum class Check {
    UpdateCheck,      // the lookup of the latest release at start (VersionChecker)
    ScriptDownload    // the download of the script repositories a user added and of the marketplace catalogue
};

OnlineChecksSetting Setting ();
// The updateChannel setting: whether betas are offered too.
bool IncludesBetas ();

// Whether Tapir goes online by itself for check now (the setting and when it last succeeded).
bool IsDue (Check check);

// When check last succeeded, in seconds since 1970 (the update check: in this Archicad version); 0: never.
double LastSucceeded (Check check);

// Records that the download succeeded now.
void RecordScriptDownload ();

// Records that the update check succeeded now, with what it found, for this Archicad version: its next starts use it
// until they look again.
void RecordUpdateCheck (const VersionChecker::Release& release);
bool LastUpdateCheck (VersionChecker::Release& release);

// How often the installer was started to install the release version automatically in this Archicad version
// (AutomaticUpdateRules.hpp).
int AutomaticUpdateAttempts (const GS::UniString& version);
void SetAutomaticUpdateAttempts (const GS::UniString& version, int attempts);

// What happened at this start: whether each check went online.
struct StartDecisions {
    bool decided = false;
    bool updateCheckOnline = false;
    bool updateCheckUsedEarlierResult = false;
    bool scriptDownloadOnline = false;
    bool scriptDownloadDecided = false;
};
StartDecisions& AtStart ();

}
