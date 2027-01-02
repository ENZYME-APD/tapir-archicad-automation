#include "Config.hpp"
#include "File.hpp"
#include "FileSystem.hpp"
#include "ObjectStateJSONConversion.hpp"
#include "APIEnvir.h"
#include "ACAPinc.h"
#include "UvManager.hpp"
#include "ResourceIds.hpp"

Config::Repository Config::Repository::FromOS (const GS::ObjectState& os) {
    Repository repo;
    os.Get ("displayName", repo.displayName);
    os.Get ("repoOwner", repo.repoOwner);
    os.Get ("repoName", repo.repoName);
    os.Get ("relativeLoc", repo.relativeLoc);
    os.Get ("token", repo.token);
    os.Get ("excludeFromDownloadPattern", repo.excludeFromDownloadPattern);
    os.Get ("includePattern", repo.includePattern);
    os.Get ("excludePattern", repo.excludePattern);
    os.Get ("uvProject", repo.uvProject);
    return repo;
}

GS::ObjectState Config::Repository::ToOS () const {
    return {
        "displayName", displayName,
        "repoOwner", repoOwner,
        "repoName", repoName,
        "relativeLoc", relativeLoc,
        "token", token,
        "excludeFromDownloadPattern", excludeFromDownloadPattern,
        "includePattern", includePattern,
        "excludePattern", excludePattern,
        "uvProject", uvProject
    };
}

Config::LocalFolder Config::LocalFolder::FromOS (const GS::ObjectState& os) {
    LocalFolder folder;
    os.Get ("displayName", folder.displayName);
    os.Get ("path", folder.path);
    os.Get ("includePattern", folder.includePattern);
    os.Get ("excludePattern", folder.excludePattern);
    os.Get ("uvProject", folder.uvProject);
    return folder;
}

GS::ObjectState Config::LocalFolder::ToOS () const {
    return {
        "displayName", displayName,
        "path", path,
        "includePattern", includePattern,
        "excludePattern", excludePattern,
        "uvProject", uvProject
    };
}

Config& Config::Instance ()
{
    static Config instance;
    if (IsFileNewer (*instance.configFilePtr, instance.configFileTimestamp)) {
        instance.LoadFromFile (*instance.configFilePtr);
    }
    return instance;
}

Config::Config ()
{
    const IO::Location configFileLoc = GetConfigFileLocation ();
    const bool exist = FileExist (configFileLoc);
    configFilePtr = std::make_unique<IO::File> (configFileLoc, IO::File::OnNotFound::Create);
    if (!exist) {
        GetDefaults ();
        SaveToFile (*configFilePtr);
        configFilePtr->GetModificationTime (&configFileTimestamp);
    }
}

void Config::GetDefaults ()
{
    repositories.push_back ({
        "Tapir",
        "ENZYME-APD",
        "tapir-archicad-automation",
        "builtin-scripts"
    });
    localFolders.clear ();
    askUpdatingAddOnBeforeEachExecution = false;
    askUpdatingAddOnAtStart = false;
    autoUpdateAddOn = false;
    toolbarsFitWindow = false;
    uvLocationStr = GS::EmptyUniString;
    pythonLocationStr = GS::EmptyUniString;
    onlineChecksStr = "daily";
}

void Config::LoadFromFile (IO::File& file)
{
    GS::ObjectState os;
    file.Open (IO::File::OpenMode::ReadMode);
    GSErrCode err = JSON::ConvertToObjectState (file, os);
    file.Close ();
    if (err != NoError || os.IsEmpty ()) {
        ACAPI_WriteReport (
            RSGetIndString (ID_REPORT_STRINGS, ID_REPORT_STRINGS_CONFIG_LOAD_FAILED, ACAPI_GetOwnResModule ()),
            false,
            file.GetLocation().ToDisplayText().ToPrintf()
        );
        return;
    }

    GS::Array<GS::ObjectState> repositoriesArray;
    os.Get ("repositories", repositoriesArray);

    repositories.clear ();
    for (auto& repoOS : repositoriesArray) {
        repositories.push_back (Config::Repository::FromOS (repoOS));
    }

    // Optional: config files written before this key existed simply have no local folders.
    GS::Array<GS::ObjectState> localFoldersArray;
    os.Get ("localFolders", localFoldersArray);

    localFolders.clear ();
    for (auto& folderOS : localFoldersArray) {
        localFolders.push_back (Config::LocalFolder::FromOS (folderOS));
    }

    os.Get ("askUpdatingAddOnBeforeEachExecution", askUpdatingAddOnBeforeEachExecution);
    // Optional: a config file written before this key existed does not ask at start.
    askUpdatingAddOnAtStart = false;
    os.Get ("askUpdatingAddOnAtStart", askUpdatingAddOnAtStart);
    // Optional: with a config file written before this key existed Tapir does not update itself.
    autoUpdateAddOn = false;
    os.Get ("autoUpdateAddOn", autoUpdateAddOn);
    // Optional: off without the key.
    toolbarsFitWindow = false;
    os.Get ("toolbarsFitWindow", toolbarsFitWindow);
    os.Get ("uvLocation", uvLocationStr);
    os.Get ("pythonLocation", pythonLocationStr);
    // Only read, never written: a config file without it uses the default catalogue.
    marketplaceCatalogueUrlStr = GS::EmptyUniString;
    os.Get ("marketplaceCatalogueUrl", marketplaceCatalogueUrlStr);
    // Optional: a config file written before this key existed goes online once a day.
    onlineChecksStr = GS::EmptyUniString;
    os.Get ("onlineChecks", onlineChecksStr);
    // Optional, written by Settings only when renamed (SaveToFile leaves them out, like marketplaceCatalogueUrl)
    builtInScriptsDisplayNameStr = GS::EmptyUniString;
    os.Get ("builtInScriptsDisplayName", builtInScriptsDisplayNameStr);
    builtInScriptsDisplayNameStr.Trim ();
    myScriptsDisplayNameStr = GS::EmptyUniString;
    os.Get ("myScriptsDisplayName", myScriptsDisplayNameStr);
    myScriptsDisplayNameStr.Trim ();
    // Optional, only read (SaveToFile leaves it out, like marketplaceCatalogueUrl): empty is Archicad's language
    languageStr = GS::EmptyUniString;
    os.Get ("language", languageStr);
    languageStr.Trim ();
}

void Config::Reload ()
{
    configFilePtr->GetModificationTime (&configFileTimestamp);
    LoadFromFile (*configFilePtr);
}

void Config::SaveToFile (IO::File& file) const
{
    GS::ObjectState os;
    const auto& repositoriesArray = os.AddList<GS::ObjectState> ("repositories");
    for (auto& repo : repositories) {
        repositoriesArray (repo.ToOS ());
    }

    const auto& localFoldersArray = os.AddList<GS::ObjectState> ("localFolders");
    for (auto& folder : localFolders) {
        localFoldersArray (folder.ToOS ());
    }

    os.Add ("askUpdatingAddOnBeforeEachExecution", askUpdatingAddOnBeforeEachExecution);
    os.Add ("askUpdatingAddOnAtStart", askUpdatingAddOnAtStart);
    os.Add ("autoUpdateAddOn", autoUpdateAddOn);
    os.Add ("toolbarsFitWindow", toolbarsFitWindow);
    os.Add ("uvLocation", uvLocationStr);
    os.Add ("pythonLocation", pythonLocationStr);
    os.Add ("onlineChecks", onlineChecksStr);

    constexpr bool prettyPrint = true;
    file.Open (IO::File::OpenMode::WriteEmptyMode);
    GSErrCode err = JSON::CreateFromObjectState (
        os,
        file,
        prettyPrint
    );
    file.Close ();
    if (err != NoError) {
        ACAPI_WriteReport (
            RSGetIndString (ID_REPORT_STRINGS, ID_REPORT_STRINGS_CONFIG_SAVE_FAILED, ACAPI_GetOwnResModule ()),
            false,
            file.GetLocation().ToDisplayText().ToPrintf()
        );
    }
}

bool Config::FileExist (const IO::Location& fileLocation)
{
    bool exists = false;
    return IO::fileSystem.Contains (fileLocation, &exists) == NoError && exists;
}

IO::Location Config::GetConfigFileLocation ()
{
    IO::Location docsFolderLoc;
    IO::fileSystem.GetSpecialLocation (IO::FileSystem::UserDocuments, &docsFolderLoc);
    IO::Location configFileLoc = docsFolderLoc;
    configFileLoc.AppendToLocal (IO::Name ("Tapir"));
    configFileLoc.AppendToLocal (IO::Name ("config.json"));
    return configFileLoc;
}

bool Config::IsFileNewer (const IO::File& file, GSTime& timestamp)
{
    GSTime newTimestamp = 0;
    file.GetModificationTime (&newTimestamp);
    if (newTimestamp <= timestamp) {
        return false;
    }

    timestamp = newTimestamp;
    return true;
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

bool Config::EditFile (const std::function<bool (std::string& text)>& edit)
{
    const IO::Location configLoc = GetConfigFileLocation ();
    std::string text;
    if (!ReadFileText (configLoc, text) || !edit (text) || !WriteFileText (configLoc, text)) {
        return false;
    }
    Reload ();
    return true;
}

