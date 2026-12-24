#include "OnlineChecks.hpp"
#include "Config.hpp"
#include "OfficePolicy.hpp"
#include "ResourceIds.hpp"
#include "APIEnvir.h"
#include "ACAPinc.h"
#include "MigrationHelper.hpp"
#include "File.hpp"
#include "FileSystem.hpp"
#include "ObjectState.hpp"
#include "ObjectStateJSONConversion.hpp"

#include <cstdlib>
#include <ctime>
#include <map>
#include <string>

namespace OnlineChecks {

// Version 2 keeps the update check per Archicad version: the release it found has an add-on file of that version
// (or none), so one Archicad's result does not stand for another's. Version 1 kept one for all; its update check is
// ignored, so each Archicad version looks once more.
static constexpr Int32 StateFileVersion = 2;
static const char* const UpdateChecksKey = "updateChecks";
static const char* const CheckedAtKey = "checkedAt";
static const char* const ChannelKey = "channel";
static const char* const ScriptDownloadedAtKey = "scriptDownloadedAt";

static IO::Location StateFileLocation ()
{
    IO::Location fileLoc;
    IO::fileSystem.GetSpecialLocation (IO::FileSystem::UserDocuments, &fileLoc);
    fileLoc.AppendToLocal (IO::Name ("Tapir"));
    fileLoc.AppendToLocal (IO::Name ("online-checks.json"));
    return fileLoc;
}

static double NowSeconds ()
{
    return static_cast<double> (std::time (nullptr));
}

// The state file; empty when it is missing or broken.
static GS::ObjectState LoadState ()
{
    GS::ObjectState os;
    try {
        const IO::Location fileLoc = StateFileLocation ();
        bool exists = false;
        if (IO::fileSystem.Contains (fileLoc, &exists) != NoError || !exists) {
            return {};
        }
        IO::File file (fileLoc);
        if (file.GetStatus () != NoError || file.Open (IO::File::ReadMode) != NoError) {
            return {};
        }
        const GSErrCode err = JSON::ConvertToObjectState (file, os);
        file.Close ();
        if (err != NoError) {
            return {};
        }
    } catch (...) {
        return {};
    }
    return os;
}

static double GetNumber (const GS::ObjectState& os, const char* key)
{
    double number = 0;
    try {
        if (os.Contains (key)) {
            os.Get (key, number);
        }
    } catch (...) {
        number = 0;
    }
    return number;
}

static GS::UniString GetString (const GS::ObjectState& os, const char* key)
{
    GS::UniString value;
    try {
        if (os.Contains (key)) {
            os.Get (key, value);
        }
    } catch (...) {
        value.Clear ();
    }
    return value;
}

// What the state file holds. The update check is kept per Archicad main version.
struct UpdateCheck {
    double                   checkedAt = 0;
    VersionChecker::Release  release;
    GS::UniString            automaticVersion;        // the release the installer was last started for automatically
    Int32                    automaticAttempts = 0;   // ... and how often
};

struct State {
    std::map<GS::UInt16, UpdateCheck> updateChecks;
    double                            scriptDownloadedAt = 0;
};

static GS::UInt16 ThisArchicadVersion ()
{
    return VersionChecker::ArchicadMainVersion ();
}

static UpdateCheck ReadUpdateCheck (const GS::ObjectState& os)
{
    UpdateCheck check;
    check.checkedAt = GetNumber (os, CheckedAtKey);
    check.release.includesBetas = IsBetaUpdateChannel (GetString (os, ChannelKey).ToCStr (CC_UTF8).Get ());
    check.release.latestVersion = GetString (os, "latestVersion");
    check.release.latestVersionName = GetString (os, "latestVersionName");
    check.release.latestVersionDownloadUrl = GetString (os, "latestVersionDownloadUrl");
    check.release.latestInstallerDownloadUrl = GetString (os, "latestInstallerDownloadUrl");
    check.automaticVersion = GetString (os, "automaticVersion");
    check.automaticAttempts = static_cast<Int32> (GetNumber (os, "automaticAttempts"));
    return check;
}

static State ReadState ()
{
    const GS::ObjectState os = LoadState ();
    State state;
    state.scriptDownloadedAt = GetNumber (os, ScriptDownloadedAtKey);
    try {
        const GS::ObjectState* updateChecksOs = os.Get (UpdateChecksKey);
        if (updateChecksOs != nullptr) {
            updateChecksOs->EnumerateFields ([&] (const GS::String& key) {
                const int version = std::atoi (key.ToCStr ());
                const GS::ObjectState* checkOs = updateChecksOs->Get (key.ToCStr ());
                if (version > 0 && version < 1000 && checkOs != nullptr) {
                    state.updateChecks[static_cast<GS::UInt16> (version)] = ReadUpdateCheck (*checkOs);
                }
            });
        }
    } catch (...) {
        state.updateChecks.clear ();
    }
    return state;
}

// Writes the whole file; one that cannot be written is left as it is (Tapir then goes online again at the next start).
static void WriteState (const State& state)
{
    try {
        GS::ObjectState updateChecksOs;
        for (const auto& entry : state.updateChecks) {
            const UpdateCheck& check = entry.second;
            GS::ObjectState checkOs;
            checkOs.Add (CheckedAtKey, check.checkedAt);
            checkOs.Add (ChannelKey, GS::UniString (UpdateChannelName (check.release.includesBetas)));
            checkOs.Add ("latestVersion", check.release.latestVersion);
            checkOs.Add ("latestVersionName", check.release.latestVersionName);
            checkOs.Add ("latestVersionDownloadUrl", check.release.latestVersionDownloadUrl);
            checkOs.Add ("latestInstallerDownloadUrl", check.release.latestInstallerDownloadUrl);
            checkOs.Add ("automaticVersion", check.automaticVersion);
            checkOs.Add ("automaticAttempts", static_cast<double> (check.automaticAttempts));
            updateChecksOs.Add (std::to_string (static_cast<unsigned> (entry.first)).c_str (), checkOs);
        }
        GS::ObjectState os;
        os.Add ("version", StateFileVersion);
        os.Add (UpdateChecksKey, updateChecksOs);
        os.Add (ScriptDownloadedAtKey, state.scriptDownloadedAt);

        const IO::Location fileLoc = StateFileLocation ();
        IO::Location folderLoc = fileLoc;
        folderLoc.DeleteLastLocalName ();
        IO::fileSystem.CreateFolderTree (folderLoc);
        IO::File file (fileLoc, IO::File::OnNotFound::Create);
        if (file.GetStatus () != NoError || file.Open (IO::File::WriteEmptyMode) != NoError) {
            return;
        }
        constexpr bool prettyPrint = true;
        JSON::CreateFromObjectState (os, file, prettyPrint);
        file.Close ();
    } catch (...) {
    }
}

OnlineChecksSetting Setting ()
{
    return ReadOnlineChecksSetting (Config::Instance ().OnlineChecksValue ().ToCStr (CC_UTF8).Get ());
}

bool IncludesBetas ()
{
    return IsBetaUpdateChannel (Config::Instance ().UpdateChannelValue ().ToCStr (CC_UTF8).Get ());
}

// This Archicad version's saved update check, null when there is none of the current update channel.
static const UpdateCheck* FindUpdateCheck (const State& state)
{
    const auto found = state.updateChecks.find (ThisArchicadVersion ());
    return found != state.updateChecks.end () && found->second.release.includesBetas == IncludesBetas () ? &found->second : nullptr;
}

double LastSucceeded (Check check)
{
    const State state = ReadState ();
    if (check == Check::ScriptDownload) {
        return state.scriptDownloadedAt;
    }
    const UpdateCheck* updateCheck = FindUpdateCheck (state);
    return updateCheck == nullptr ? 0 : updateCheck->checkedAt;
}

bool IsDue (Check check)
{
    // The office policy only narrows the setting: with another addOn.updates than "offer" Tapir does not look for a
    // new Tapir by itself (OfficePolicy.hpp, #4398).
    if (check == Check::UpdateCheck && !OfficePolicy::Current ().LooksForAddOnUpdateByItself ()) {
        return false;
    }
    return IsAutomaticOnlineCheckDue (Setting (), LastSucceeded (check), NowSeconds ());
}

void RecordScriptDownload ()
{
    State state = ReadState ();
    state.scriptDownloadedAt = NowSeconds ();
    WriteState (state);
}

void RecordUpdateCheck (const VersionChecker::Release& release)
{
    State state = ReadState ();
    UpdateCheck& check = state.updateChecks[ThisArchicadVersion ()];
    check.checkedAt = NowSeconds ();
    check.release = release;
    WriteState (state);
}

bool LastUpdateCheck (VersionChecker::Release& release)
{
    const State state = ReadState ();
    const UpdateCheck* updateCheck = FindUpdateCheck (state);
    if (updateCheck == nullptr || updateCheck->checkedAt <= 0 || updateCheck->release.latestVersion.IsEmpty ()) {
        return false;
    }
    release = updateCheck->release;
    return true;
}

int AutomaticUpdateAttempts (const GS::UniString& version)
{
    const State state = ReadState ();
    const auto found = state.updateChecks.find (ThisArchicadVersion ());
    return found != state.updateChecks.end () && found->second.automaticVersion == version ? found->second.automaticAttempts : 0;
}

void SetAutomaticUpdateAttempts (const GS::UniString& version, int attempts)
{
    State state = ReadState ();
    UpdateCheck& check = state.updateChecks[ThisArchicadVersion ()];
    check.automaticVersion = version;
    check.automaticAttempts = attempts;
    WriteState (state);
}

StartDecisions& AtStart ()
{
    static StartDecisions decisions;
    return decisions;
}

}
