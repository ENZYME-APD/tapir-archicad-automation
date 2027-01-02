#pragma once

#include "UniString.hpp"
#include "Location.hpp"
#include "ScriptInfo.hpp"

#include <functional>

class PaletteState;

// Where a script of the palette's list comes from, which decides what the Script Manager offers for it.
enum class LocalScriptKind
{
    Added,         // added with Add scripts... (or dropped on the list): Remove from list
    Custom,        // in the custom-scripts folder: the user's own file, Delete moves it to removed-scripts
    LocalFolder,   // in a folder of localFolders in config.json
    Repository,    // downloaded from a repository of config.json
    BuiltIn,       // carried in the add-on (the builtin-scripts folder of the Tapir repository)
    Marketplace    // installed with the Script Manager
};

// A script of the Tapir Palette's list, as the Script Manager's Installed tab shows it.
struct LocalScript
{
    IO::Location  fileLocation;
    GS::UniString name;          // the docstring's title, or the file name when it has none
    GS::UniString fileName;
    GS::UniString source;        // its family (#4435): Built-in, Marketplace, Office, Personal (as Tapir > Settings... renamed them),
                                 // Linked folders or GitHub repositories
    GS::UniString place;         // where in its family: the office source's name, the subfolder of the custom-scripts folder,
                                 // or the folder's or repository's name; empty for the family itself
    GS::UniString webUrl;        // the script's page on GitHub for a repository's script; empty for a local file
    bool          isAdded = false;     // added with the Add script button (or dropped on the list): Remove removes it
    LocalScriptKind kind = LocalScriptKind::Custom;
    bool          isHidden = false;    // left out of the palette's dropdown (Show in the Tapir palette unticked)
    bool          isFavourite = false; // one of the palette's favourites, listed first in its dropdown
    GS::UniString marketplaceSlug;     // the slug in installed.json of a marketplace script
    GS::UniString builtInEntry;        // the file name of a built-in script, which Keep this version keeps (#3047), also of its kept copy; empty for any other
    GS::UniString repoOwner;           // the repositories entry of config.json a repository's script comes from
    GS::UniString repoName;
    GS::UniString repoFolder;          // its relativeLoc
    GS::UniString folderPath;          // the localFolders entry's path of a local folder's script
    GS::UniString arrangementKey;      // its key in palette.json's arrangement
    GS::UniString displayName;         // the name the palette shows instead of its own; empty: its own
    ScriptInfo    info;
};

// What the Script Manager asks of the Tapir Palette.
struct LocalScriptActions
{
    std::function<GS::Array<LocalScript> ()>                  getScripts;
    std::function<bool (const IO::Location&)>                 isRunning;     // the script runs now
    std::function<void (const IO::Location&)>                 run;           // starts it, as the bar's Run button does
    std::function<void (const IO::Location&)>                 stop;          // stops it with the processes it started
    std::function<void (const GS::UniString&)>                openWebpage;   // opens the URL in the browser
    std::function<GS::UniString (const IO::Location&)>        shortcutKeys;  // the keys of the script's shortcut slot, e.g. "Ctrl+Alt+H"; empty = none
    std::function<void (const IO::Location&)>                 editFile;      // opens the file in a text editor
    std::function<void (const IO::Location&)>                 showInFolder;  // opens the file's folder
    std::function<void ()>                                    openScriptsFolder;   // opens the custom-scripts folder, made when missing
    std::function<void (const IO::Location&)>                 remove;        // removes a script the user added
    std::function<void (const GS::Array<IO::Location>&)>      addScripts;    // adds the files, as the Add script button does
    std::function<void ()>                                    addScriptWithDialog;   // asks for the files, then adds them
    std::function<void (const GS::UniString&, const GS::UniString&)> setDisplayName;   // by its arrangementKey; empty: its own name
    std::function<void (const LocalScript&, bool)>            setHidden;     // takes the script out of the dropdown or puts it back
    std::function<void (bool)>                                reload;        // lists every source again; true: downloads the repositories too, as "Reload scripts..." does
    std::function<IO::Location ()>                            scriptsFolder; // the custom-scripts folder, made when missing
    std::function<void (const LocalScript&, bool)>            setFavourite;  // adds it to the favourites or takes it out, as the star does
    // palette.json: the favourites of marketplace scripts that are not installed, the followed creators and the
    // scripts of theirs the user has seen (#3480); savePaletteState writes it.
    std::function<PaletteState& ()>                           paletteState;
    std::function<void ()>                                    savePaletteState;
    // The dropdown's list as the palette shows it without an arrangement (its sections as folders),
    // in palette.json's arrangement format; and the arrangement changed, so the dropdown is built again.
    std::function<GS::Array<GS::UniString> ()>                defaultArrangement;
    std::function<void ()>                                    arrangementChanged;
};
