#pragma once

#include "APIEnvir.h"
#include "ACAPinc.h"
#include "Location.hpp"

#include <vector>

// The marketplace scripts this person installed with the Script Manager (#2408), kept in
// Documents/Tapir/marketplace/installed.json, never in the preferences blob, so an older Tapir is never affected:
//
//     {"version": 1,
//      "scripts": [{"slug", "name", "version", "entry", "enabled", "authorAllowed", "builtIn"}, ...],
//      "allowedAuthors": ["<author key>", ...]}
//
// An installed script's files are in Documents/Tapir/marketplace/<slug>/<version>/: its entry file, and the
// copies of builtin-scripts/aclib and builtin-scripts/utilities when it imports them. The Script Manager writes the
// file; the Tapir Palette reads it.
//
// A built-in script the person chose to keep at its current version (Keep This Version on the Script Manager's Scripts
// tab, #3047) is kept the same way, with "builtIn": true (written only then), the slug "builtin-<file name without
// .py>" (never a catalogue slug, which has no capital letters), its file name as entry and BuiltInVersion of its code
// as version. The Tapir Palette then hides the built-in script of that file name and lists the kept copy in its
// Marketplace section, with "(update available)" while the built-in script downloaded from main differs from it;
// Update in the Script Manager copies that download in its place.
namespace MarketplaceInstalls {

struct InstalledScript {
    GS::UniString slug;
    GS::UniString name;
    GS::UniString version;
    GS::UniString entry;
    bool          enabled = true;          // listed in the Tapir Palette
    bool          authorAllowed = false;   // its author was allowed before it was installed
    bool          builtIn = false;         // a kept copy of the built-in script whose file name is entry (#3047)
};

struct State {
    std::vector<InstalledScript>  scripts;
    GS::Array<GS::UniString>      allowedAuthors;   // see AuthorKey in ScriptManager.cpp

    const InstalledScript* Find (const GS::UniString& slug) const;
    InstalledScript*       Find (const GS::UniString& slug);
    bool                   IsAuthorAllowed (const GS::UniString& authorKey) const;
};

// Documents/Tapir/marketplace
IO::Location GetMarketplaceFolder ();
// Documents/Tapir/marketplace/<slug>
IO::Location GetScriptFolder (const GS::UniString& slug);
// Documents/Tapir/marketplace/<slug>/<version>
IO::Location GetVersionFolder (const GS::UniString& slug, const GS::UniString& version);

// Reads installed.json; an empty state when it is missing or cannot be read.
State Load ();
// Writes installed.json; false when it could not be written.
bool Save (const State& state);

// Whether text can be used as one file or folder name of an installed script: not empty, at most 100 characters,
// only ASCII letters, digits and "-", "_", "." (so no separators), and not "." or "..". The catalogue's address can
// be pointed anywhere, so a slug, a version or an entry is checked before it becomes a path.
bool IsSafeName (const GS::UniString& text);

// The whole file; false when it is missing, empty (unless allowEmpty), 64 MB or larger, or cannot be read.
bool ReadFileBytes (const IO::Location& location, std::vector<char>& bytes, bool allowEmpty = false);

// The version a kept built-in script gets: the first 12 hexadecimal digits of the SHA-256 of its code, so any change
// of the code is a new version.
GS::UniString BuiltInVersion (const std::vector<char>& code);
// The built-in script the Tapir Palette downloaded from the Tapir repository's builtin-scripts folder (see
// TapirPalette::AddScriptsFromRepositories): <temporary folder>/Tapir/ENZYME-APD/tapir-archicad-automation/builtin-scripts/<entry>.
IO::Location GetBuiltInDownload (const GS::UniString& entry);
// The version of the built-in script's download (BuiltInVersion); empty when there is none.
GS::UniString GetBuiltInDownloadVersion (const GS::UniString& entry);
// Whether script is a kept built-in script whose download differs from the kept version. Reads only local files.
bool HasBuiltInUpdate (const InstalledScript& script);

// The installed scripts that have a newer version fitting this Archicad and Tapir, as the Script Manager found them
// in the catalogue it fetched last (only in memory: nothing is known before the first fetch). The Tapir Palette
// shows "(update available)" after their names.
void SetUpdatableSlugs (const GS::Array<GS::UniString>& slugs);
bool HasUpdate (const GS::UniString& slug);

}
