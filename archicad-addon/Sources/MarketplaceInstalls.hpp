#pragma once

#include "APIEnvir.h"
#include "ACAPinc.h"
#include "Location.hpp"

#include <vector>

// The marketplace scripts this person installed with the Script Manager (#2408), kept in
// Documents/Tapir/marketplace/installed.json, never in the preferences blob, so an older Tapir is never affected:
//
//     {"version": 1,
//      "scripts": [{"slug", "name", "version", "entry", "enabled", "authorAllowed", "keep", "builtIn"}, ...],
//      "allowedAuthors": ["<author key>", ...]}
//
// "keep" (Keep this version in the Script Manager) and "builtIn" are written only when true. A kept script gets no
// update offered: it stays at its version until the person updates it or picks another version. A built-in script
// kept at its version (#3047) is installed the same way, with "builtIn": true, the slug "builtin-<file name without
// .py>" (never a catalogue slug, which has no capital letters), its file name as entry and BuiltInVersion of its code
// as version. The Tapir Palette then lists the kept copy in place of the built-in script of that file name, with
// "(update available)" while the built-in script this Tapir carries differs from it; Update in the Script Manager
// copies that one in its place. An older Tapir ignores both keys.
//
// An installed script's files are in Documents/Tapir/marketplace/<slug>/<version>/: its entry file, and the
// copies of builtin-scripts/aclib and builtin-scripts/utilities when it imports them. The Script Manager writes the
// file; the Tapir Palette reads it.
namespace MarketplaceInstalls {

struct InstalledScript {
    GS::UniString slug;
    GS::UniString name;
    GS::UniString version;
    GS::UniString entry;
    bool          enabled = true;          // listed in the Tapir Palette
    bool          authorAllowed = false;   // its author was allowed before it was installed
    bool          keep = false;            // Keep this version: no update is offered for it
    bool          builtIn = false;         // a kept copy of the built-in script whose file name is entry (#3047)
    GS::UniString date;                    // the day the installed version came out (YYYY-MM-DD), saved with the install,
                                           // so Installed shows it without the catalogue; empty: not known yet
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
// Documents/Tapir/removed-scripts: where Uninstall and Delete in the Script Manager move a script, so that Undo can
// bring it back. The Script Manager empties it the first time it opens after Archicad started.
IO::Location GetRemovedScriptsFolder ();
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

// The installed scripts that have a newer version fitting this Archicad and Tapir, as the Script Manager found them
// in the catalogue it fetched last (only in memory: nothing is known before the first fetch). The Tapir Palette
// shows "(update available)" after their names.
void SetUpdatableSlugs (const GS::Array<GS::UniString>& slugs);
bool HasUpdate (const GS::UniString& slug);

// The whole file; false when it is missing, empty (unless allowEmpty), 64 MB or larger, or cannot be read.
bool ReadFileBytes (const IO::Location& location, std::vector<char>& bytes, bool allowEmpty = false);

// The version a kept built-in script gets: the first 12 hexadecimal digits of the SHA-256 of its code, so any change
// of the code is a new version.
GS::UniString BuiltInVersion (const std::vector<char>& code);
// The built-in script of this Tapir, where the Tapir Palette writes the built-in scripts out (see
// TapirPalette::AddScriptsFromRepositories): <temporary folder>/Tapir/ENZYME-APD/tapir-archicad-automation/builtin-scripts/<entry>.
IO::Location GetBuiltInScript (const GS::UniString& entry);
// The version of that built-in script (BuiltInVersion); empty when there is none.
GS::UniString GetBuiltInScriptVersion (const GS::UniString& entry);
// Whether script is a kept built-in script that differs from the built-in script of this Tapir. Reads only local files.
bool HasBuiltInUpdate (const InstalledScript& script);

}
