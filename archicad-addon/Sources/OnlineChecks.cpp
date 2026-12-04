#include "OnlineChecks.hpp"
#include "Config.hpp"
#include "ResourceIds.hpp"
#include "APIEnvir.h"
#include "ACAPinc.h"
#include "MigrationHelper.hpp"
#include "File.hpp"
#include "FileSystem.hpp"
#include "ObjectState.hpp"
#include "ObjectStateJSONConversion.hpp"

#include <ctime>
#include <string>

namespace OnlineChecks {

static constexpr Int32 StateFileVersion = 1;
static const char* const UpdateCheckedAtKey = "updateCheckedAt";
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

static double GetSeconds (const GS::ObjectState& os, const char* key)
{
    double seconds = 0;
    try {
        if (os.Contains (key)) {
            os.Get (key, seconds);
        }
    } catch (...) {
        seconds = 0;
    }
    return seconds;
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

// Writes the state file with what it holds now and the changes; a file that cannot be written is left as it is
// (Tapir then goes online again at the next start).
struct State {
    double                   updateCheckedAt = 0;
    VersionChecker::Release  release;
    double                   scriptDownloadedAt = 0;
};

static State ReadState ()
{
    const GS::ObjectState os = LoadState ();
    State state;
    state.updateCheckedAt = GetSeconds (os, UpdateCheckedAtKey);
    state.release.latestVersion = GetString (os, "latestVersion");
    state.release.latestVersionName = GetString (os, "latestVersionName");
    state.release.latestVersionDownloadUrl = GetString (os, "latestVersionDownloadUrl");
    state.release.latestInstallerDownloadUrl = GetString (os, "latestInstallerDownloadUrl");
    state.scriptDownloadedAt = GetSeconds (os, ScriptDownloadedAtKey);
    return state;
}

static void WriteState (const State& state)
{
    try {
        GS::ObjectState os;
        os.Add ("version", StateFileVersion);
        os.Add (UpdateCheckedAtKey, state.updateCheckedAt);
        os.Add ("latestVersion", state.release.latestVersion);
        os.Add ("latestVersionName", state.release.latestVersionName);
        os.Add ("latestVersionDownloadUrl", state.release.latestVersionDownloadUrl);
        os.Add ("latestInstallerDownloadUrl", state.release.latestInstallerDownloadUrl);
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

static bool ReadFileText (const IO::Location& fileLoc, std::string& text)
{
    IO::File file (fileLoc, IO::File::OnNotFound::Fail);
    UInt64 length = 0;
    if (file.GetStatus () != NoError || file.Open (IO::File::ReadMode) != NoError ||
        file.GetDataLength (&length) != NoError || length > 16ull * 1024 * 1024) {
        return false;
    }
    text.assign (static_cast<size_t> (length), '\0');
    USize read = 0;
    if (length > 0 && (file.ReadBin (&text[0], static_cast<USize> (length), &read) != NoError || read != length)) {
        return false;
    }
    return file.Close () == NoError;
}

static bool WriteFileText (const IO::Location& fileLoc, const std::string& text)
{
    IO::File file (fileLoc, IO::File::OnNotFound::Create);
    if (file.GetStatus () != NoError || file.Open (IO::File::WriteEmptyMode) != NoError) {
        return false;
    }
    if (!text.empty () && file.WriteBin (text.data (), static_cast<USize> (text.size ())) != NoError) {
        return false;
    }
    return file.Close () == NoError;
}

bool SetSetting (OnlineChecksSetting setting)
{
    Config& config = Config::Instance ();   // writes config.json with the defaults when there is none yet
    const IO::Location configLoc = Config::GetConfigFileLocation ();
    std::string text;
    std::string changed;
    if (!ReadFileText (configLoc, text) ||
        !SetTopLevelJsonString (text, "onlineChecks", OnlineChecksSettingName (setting), changed) ||
        !WriteFileText (configLoc, changed)) {
        ApplyMenuItemStates ();
        return false;
    }
    config.Reload ();
    ApplyMenuItemStates ();
    return true;
}

double LastSucceeded (Check check)
{
    const State state = ReadState ();
    return check == Check::UpdateCheck ? state.updateCheckedAt : state.scriptDownloadedAt;
}

bool IsDue (Check check)
{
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
    state.updateCheckedAt = NowSeconds ();
    state.release = release;
    WriteState (state);
}

bool LastUpdateCheck (VersionChecker::Release& release)
{
    const State state = ReadState ();
    if (state.updateCheckedAt <= 0 || state.release.latestVersion.IsEmpty ()) {
        return false;
    }
    release = state.release;
    return true;
}

void ApplyMenuItemStates ()
{
    const OnlineChecksSetting setting = Setting ();
    const struct { short itemIndex; OnlineChecksSetting setting; } items[] = {
        { ID_ADDON_MENU_ONLINE_EVERY_START, OnlineChecksSetting::EveryStart },
        { ID_ADDON_MENU_ONLINE_DAILY,       OnlineChecksSetting::Daily },
        { ID_ADDON_MENU_ONLINE_ON_REQUEST,  OnlineChecksSetting::OnRequest }
    };
    for (const auto& item : items) {
        API_MenuItemRef itemRef = {};
        itemRef.menuResID = ID_ADDON_MENU_FOR_ONLINE_CHECKS;
        itemRef.itemIndex = item.itemIndex;
        GSFlags itemFlags = {};
        ACAPI_MenuItem_GetMenuItemFlags (&itemRef, &itemFlags);
        if (item.setting == setting) {
            itemFlags |= API_MenuItemChecked;
        } else {
            itemFlags &= ~API_MenuItemChecked;
        }
        ACAPI_MenuItem_SetMenuItemFlags (&itemRef, &itemFlags);
    }
}

StartDecisions& AtStart ()
{
    static StartDecisions decisions;
    return decisions;
}

}
