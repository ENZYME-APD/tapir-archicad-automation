#pragma once

#include "UniString.hpp"
#include "Location.hpp"

#include <vector>

// The office policy (#3040): what an office lets Tapir offer, read from policy.json. A guardrail, not a security
// boundary: it only narrows what Tapir offers, and a person who can edit the file, or run Python, can still run what
// they like.
//
// Where it is read from, the first file found wins:
//   1. machine-wide (only an administrator can change it):
//      Windows: %ProgramData%\Tapir\policy.json (C:\ProgramData\Tapir\policy.json)
//      macOS:   /Library/Application Support/Tapir/policy.json
//   2. per user: Documents/Tapir/policy.json, next to config.json
//   3. none: Tapir behaves as without a policy.
// A file holds either the whole policy or only {"policyPath": "<path>"}: the policy is then read from that path (a UNC
// path, a mounted volume or a file:// address), any other key of the file is ignored (the Report window says so), and
// a copy of it is kept in Documents/Tapir/policy-last-read.json. When the path cannot be read (a laptop off the VPN),
// the last copy read from it is used, and the palette says so; without one, or when a policy file is not a JSON object,
// the strictest policy applies: {"sources": [{"builtIn": true}], "personalScripts": false} (the built-in scripts only,
// no marketplace), and the repositories are not downloaded by themselves. An empty policy, {}, restricts nothing.
//
//     {"sources": [{"name": "Office", "folder": "<a path, UNC path or file:// address>"},
//                  {"name": "Tapir", "builtIn": true},
//                  {"name": "Marketplace", "catalogue": "<optional: https:// address, path or file:// address>",
//                   "scripts": [{"id": "<marketplace slug>", "version": "<optional pin>"}]}],
//      "personalScripts": true | false,
//      "updates": "auto" | "manual",
//      "addOn": {"updates": "offer" | "onRequest" | "office"}}
//
// The sources are where the office's scripts come from; what no source lists is not offered. A source with "folder" is
// a folder, listed in the palette as config.json's localFolders are (no config.json needs it) under the source's name,
// and every script in it is offered but not edited in place (the office's file); one with "builtIn": true is the
// built-in scripts (and the kept copies of them, #3047); any other source is the marketplace: its "catalogue" replaces
// the official catalogue (left out: the official one), and an installed script it does not list is held back (all of
// them while it has not been read); its "scripts" offers only the slugs it names (left out: all of them), of a pinned
// one only that version. Without a marketplace source the marketplace is hidden and the installed marketplace scripts
// are held back. Without a "sources" key, where scripts come from is not limited. "personalScripts" (default true)
// offers the person's own scripts too: the custom-scripts folder, Add scripts, and the localFolders and repositories of
// config.json; false also turns off what makes them (New script..., Add scripts..., Make my own copy).
//
// "addOn" (#4398) decides what Tapir does about its own updates, apart from "updates", which is for the scripts. It only
// narrows config.json's onlineChecks, never widens it. "updates": "offer" (default) is as without a policy; "onRequest"
// looks for a new release only with Check for Updates; "office" never looks and offers nothing (the office installs
// Tapir itself).
//
// "authoring" (#4420) turns off, one by one, the ways Tapir offers to write, add or share a script; each key defaults to
// true, and a value that is not true or false counts as false:
//     {"authoring": {"allowEdit": false,          the palette's </> button, Edit in the Script Manager (also opening a
//                                                  new script or a new copy in the editor)
//                    "allowMakeOwnCopy": false,   Make my own copy
//                    "allowNewScript": false,     New script...
//                    "allowAddScripts": false,    Add scripts... (a script file added to the list)
//                    "allowShare": false}}        Tapir > Share a Script... and Share in the Script Manager; My Shared
//                                                  Scripts... stays
// The controls stay where they are, greyed out, their tooltip saying the office policy turned them off. The strictest
// policy turns all five off. Like the rest of the policy it is a guardrail: a text editor still opens a .py file.
namespace OfficePolicy {

// What Tapir does about its own updates (the "addOn.updates" key).
enum class AddOnUpdates {
    Offer,       // as without a policy: looks as onlineChecks says, and installs (autoUpdateAddOn) or offers what it finds
    OnRequest,   // looks only when the person chooses Check for Updates
    Office       // never looks, never offers: the office installs it
};

struct AllowedScript {
    GS::UniString id;
    GS::UniString version;   // empty: any version
};

struct FolderSource {
    GS::UniString name;
    GS::UniString path;      // a plain path, also when the policy gave a file:// address
};

enum class Source {
    None,        // no policy file: nothing changes
    File,        // read from the policy file, or from the file its policyPath names
    LastCopy,    // policyPath could not be read: the copy read from it last time
    Unreadable   // the policy could not be read and there is no earlier copy: the strictest policy
};

struct Policy {
    Source        source = Source::None;
    GS::UniString filePath;      // the policy.json found
    GS::UniString sharedPath;    // its policyPath; empty when it has none

    bool          hasSources = false;          // the "sources" key is there: only what it lists is offered
    std::vector<FolderSource> folders;         // its folder sources
    bool          allowBuiltIn = true;         // no "sources", or a built-in source
    bool          marketplaceHidden = false;   // "sources" without a marketplace source
    GS::UniString catalogueUrl;                // the marketplace source's catalogue; empty: config.json's, else the official one
    bool          hasAllowedScripts = false;   // the marketplace source has "scripts": only the slugs it names
    std::vector<AllowedScript> allowedScripts;
    bool          personalScripts = true;
    bool          manualUpdates = false;       // "updates": "manual": the repositories are not downloaded by themselves

    AddOnUpdates  addOnUpdates = AddOnUpdates::Offer;

    // The "authoring" keys (#4420).
    bool          allowEdit = true;
    bool          allowMakeOwnCopy = true;
    bool          allowNewScript = true;
    bool          allowAddScripts = true;
    bool          allowShare = true;

    // What Tapir offers to make a script with: "personalScripts": false turns off all three, as what they make would
    // be held back at once.
    bool AllowsMakeOwnCopy () const { return personalScripts && allowMakeOwnCopy; }
    bool AllowsNewScript () const { return personalScripts && allowNewScript; }
    bool AllowsAddScripts () const { return personalScripts && allowAddScripts; }

    // Tapir looks for a new release by itself at start (and then only as onlineChecks says).
    bool LooksForAddOnUpdateByItself () const { return addOnUpdates == AddOnUpdates::Offer; }

    bool IsSet () const { return source != Source::None; }
    const AllowedScript* FindAllowed (const GS::UniString& id) const;
    // The version of a marketplace script the policy pins; empty when it pins none.
    GS::UniString PinnedVersion (const GS::UniString& slug) const;
    // The folder source a file is in; nullptr when it is in none.
    const FolderSource* FindFolder (const IO::Location& file) const;
    bool IsInPolicyFolder (const IO::Location& file) const;
};

// The policy read last; read the first time it is asked for. Only on the main thread.
const Policy& Current ();
// Reads the policy files again (the palette lists its scripts again, Reload scripts...), and reports in the Report
// window what it read. Only on the main thread.
const Policy& Reload ();

// "Turned off by your office policy": the tooltip of a control an "authoring" key turned off.
GS::UniString TurnedOffText ();

// Whether text is a path or a file:// address rather than a web address: a UNC path (\\server\share), an absolute path
// (/Volumes/..., C:\...) or file://...
bool IsLocalPath (const GS::UniString& text);
// The file a path or a file:// address names (file://server/share/x is \\server\share\x on Windows).
IO::Location LocationOf (const GS::UniString& pathOrFileUrl);
// The path of file within folder, "/" between the folders, compared without regard to case; empty when it is not in it.
GS::UniString RelativePath (const IO::Location& file, const IO::Location& folder);

}
