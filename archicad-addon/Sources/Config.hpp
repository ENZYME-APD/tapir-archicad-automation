#pragma once

#include "UniString.hpp"
#include "File.hpp"
#include "Location.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

class Config
{
public:
    struct Repository {
        Repository () = default;
        Repository (
            const GS::UniString& _displayName,
            const GS::UniString& _repoOwner,
            const GS::UniString& _repoName,
            const GS::UniString& _relativeLoc = GS::EmptyUniString,
            const GS::UniString& _token = GS::EmptyUniString,
            const GS::UniString& _excludeFromDownloadPattern = GS::EmptyUniString,
            const GS::UniString& _includePattern = GS::EmptyUniString,
            const GS::UniString& _excludePattern = GS::EmptyUniString)
            : displayName(_displayName)
            , repoOwner(_repoOwner)
            , repoName(_repoName)
            , relativeLoc(_relativeLoc)
            , token(_token)
            , excludeFromDownloadPattern(_excludeFromDownloadPattern)
            , includePattern(_includePattern)
            , excludePattern(_excludePattern)
        {}

        GS::UniString displayName;
        GS::UniString repoOwner;
        GS::UniString repoName;
        GS::UniString relativeLoc;
        GS::UniString token;
        GS::UniString excludeFromDownloadPattern;
        GS::UniString includePattern;
        GS::UniString excludePattern;
        // Optional: the folder of a uv project (pyproject.toml), relative to relativeLoc (only the files below it
        // are downloaded), "." for relativeLoc itself; a path ending in pyproject.toml works too. When set, the .py scripts run in that project
        // (uv run --project) instead of as standalone scripts with inline metadata (uv run --script).
        GS::UniString uvProject;

        GS::ObjectState ToOS () const;
        static Repository FromOS (const GS::ObjectState& os);
    };

    // A folder on the local machine (or a mounted network drive) that holds scripts,
    // used as an alternative to a GitHub repository. The same include/exclude pattern
    // rules apply as for repositories: without patterns only the .py files directly in
    // the folder are listed; the patterns are matched against the folder-relative path.
    struct LocalFolder {
        LocalFolder () = default;
        LocalFolder (
            const GS::UniString& _displayName,
            const GS::UniString& _path,
            const GS::UniString& _includePattern = GS::EmptyUniString,
            const GS::UniString& _excludePattern = GS::EmptyUniString)
            : displayName(_displayName)
            , path(_path)
            , includePattern(_includePattern)
            , excludePattern(_excludePattern)
        {}

        GS::UniString displayName;
        GS::UniString path;
        GS::UniString includePattern;
        GS::UniString excludePattern;
        // Optional: as Repository::uvProject, relative to the folder.
        GS::UniString uvProject;

        GS::ObjectState ToOS () const;
        static LocalFolder FromOS (const GS::ObjectState& os);
    };

public:
    static Config& Instance ();

    const std::vector<Repository>& Repositories () const { return repositories; }
    const std::vector<LocalFolder>& LocalFolders () const { return localFolders; }
    bool AskUpdatingAddOnBeforeEachExecution () const { return askUpdatingAddOnBeforeEachExecution; }
    // Offer an update that the online check of Archicad's start found, once, as soon as that check is done.
    bool AskUpdatingAddOnAtStart () const { return askUpdatingAddOnAtStart; }
    // Tapir updates itself when Archicad closes ("Update Tapir Automatically" in the Tapir menu). Only when
    // the user turned it on: an update nobody asked for could replace a build they rely on, or spread a bug to everyone.
    bool AutoUpdateAddOn () const { return autoUpdateAddOn; }
    // Lay Archicad's toolbars out again when its window changes size (ToolbarReflow.hpp).
    // Only when the user turned it on: it closes gaps they may have left between the toolbars on purpose.
    bool ToolbarsFitWindow () const { return toolbarsFitWindow; }
    const GS::UniString& uvLocation() const { return uvLocationStr; }
    const GS::UniString& pythonLocation () const { return pythonLocationStr; }
    // Optional: the address the Script Manager reads the marketplace catalogue from instead of the site-data branch
    // (empty: the default address, see ScriptManager.cpp): a web address, a path (UNC or a mounted volume) or a file://
    // address. The catalogue of an office policy's marketplace source (OfficePolicy.hpp, #3040) goes before it.
    const GS::UniString& MarketplaceCatalogueUrl () const { return marketplaceCatalogueUrlStr; }
    // When Tapir goes online by itself: "everyStart", "daily" or "onRequest" (OnlineCheckRules.hpp). Empty when
    // the file has no such key, which reads as "daily".
    const GS::UniString& OnlineChecksValue () const { return onlineChecksStr; }
    // Optional, the names shown for the built-in scripts and the user's own scripts (Tapir >
    // Settings... > Rename...); empty or missing: "Built-in" and "My scripts". Only names: nothing is found by them.
    const GS::UniString& BuiltInScriptsDisplayName () const { return builtInScriptsDisplayNameStr; }
    const GS::UniString& MyScriptsDisplayName () const { return myScriptsDisplayNameStr; }
    // Optional, the language of the add-on's texts and dialogs, an Archicad language code ("FRA", "GER", ... or "INT"
    // for English); empty or missing: Archicad's language (AddOnLanguage.hpp, #4400). Read at Archicad's start.
    const GS::UniString& Language () const { return languageStr; }

    // The file, and reading it again at once (after EditFile wrote it).
    static IO::Location GetConfigFileLocation ();
    void Reload ();

    // Changes the text of config.json with edit (SetTopLevelJsonString and SetTopLevelJsonBool of
    // OnlineCheckRules.hpp, which keep the rest of the file as it is), writes it when edit returns true and reads it
    // again. False when the file could not be read or written or edit returned false; the file is then unchanged.
    bool EditFile (const std::function<bool (std::string& text)>& edit);

private:
    Config ();
    void GetDefaults ();
    void LoadFromFile (IO::File& file);
    void SaveToFile (IO::File& file) const;
    static bool FileExist (const IO::Location& fileLocation);
    static bool IsFileNewer (const IO::File& file, GSTime& timestamp);

private:
    std::unique_ptr<IO::File> configFilePtr;
    GSTime configFileTimestamp = 0;
    std::vector<Repository> repositories;
    std::vector<LocalFolder> localFolders;
    bool askUpdatingAddOnBeforeEachExecution;
    bool askUpdatingAddOnAtStart = false;
    bool autoUpdateAddOn = false;
    bool toolbarsFitWindow = false;
    GS::UniString uvLocationStr;
    GS::UniString pythonLocationStr;
    GS::UniString marketplaceCatalogueUrlStr;
    GS::UniString onlineChecksStr;
    GS::UniString builtInScriptsDisplayNameStr;
    GS::UniString myScriptsDisplayNameStr;
    GS::UniString languageStr;
};