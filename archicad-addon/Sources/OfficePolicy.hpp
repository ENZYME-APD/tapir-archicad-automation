#pragma once

#include "UniString.hpp"
#include "Location.hpp"

#include <vector>

// The office policy (#3040): what an office lets Tapir offer, read from policy.json. A guardrail, not a security
// boundary: it only narrows what config.json and the Script Manager offer, and a person who can edit the file, or run
// Python, can still run what they like.
//
// Where it is read from, the first file found wins:
//   1. machine-wide (only an administrator can change it):
//      Windows: %ProgramData%\Tapir\policy.json (C:\ProgramData\Tapir\policy.json)
//      macOS:   /Library/Application Support/Tapir/policy.json
//   2. per user: Documents/Tapir/policy.json, next to config.json
//   3. none: Tapir behaves as without a policy.
// Either file may hold only {"policyPath": "<path>"}: the policy is then read from that path (a UNC path, a mounted
// volume or a file:// address), and a copy of it is kept in Documents/Tapir/policy-last-read.json. When the path cannot
// be read (a laptop off the VPN), the last copy read from it is used, and the palette says so; without one, or when a
// policy file is not valid JSON, the strictest policy applies: only the built-in scripts and the scripts of no other
// source, and no marketplace.
//
//     {"policyVersion": 1,
//      "marketplace": {"visibility": "visible" | "hidden", "catalogueUrl": "<https:// address, path or file:// address>"},
//      "execution":   {"allowBuiltIn": true, "allowUserLocalScripts": true,
//                      "allowedScripts": [{"id": "<marketplace slug or script path>", "version": "<optional pin>"}],
//                      "trustedFolders": ["<folder>", ...]},
//      "updates": "auto" | "manual"}
//
// A key left out allows what Tapir allows without a policy. Which scripts the Tapir Palette lists (IsScriptAllowed):
//   - a script in a trusted folder: always;
//   - a built-in script, also a kept copy of one (#3047): when allowBuiltIn;
//   - a marketplace script: when there is no allowedScripts, or its slug is in it (with the pinned version installed,
//     when the entry pins one);
//   - any other script (the custom-scripts folder, Add scripts, the localFolders and repositories of config.json): when
//     allowUserLocalScripts, or when its path is in allowedScripts (its path within its folder or repository, or within
//     a trusted folder, with "/" between the folders; for a script added with Add scripts, its full path).
namespace OfficePolicy {

struct AllowedScript {
    GS::UniString id;
    GS::UniString version;   // empty: any version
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

    bool          marketplaceHidden = false;
    GS::UniString catalogueUrl;  // empty: the one of config.json, else the default
    bool          allowBuiltIn = true;
    bool          allowUserLocalScripts = true;
    bool          hasAllowedScripts = false;   // the key is there: marketplace scripts are listed only by it
    std::vector<AllowedScript> allowedScripts;
    std::vector<GS::UniString> trustedFolders;
    bool          manualUpdates = false;       // "updates": "manual": the repositories are not downloaded by themselves

    bool IsSet () const { return source != Source::None; }
    const AllowedScript* FindAllowed (const GS::UniString& id) const;
    bool IsPathAllowed (const GS::UniString& path) const;
    bool IsInTrustedFolder (const IO::Location& file) const;
    // The path of file within a trusted folder, "/" between the folders; empty when it is in none.
    GS::UniString PathInTrustedFolder (const IO::Location& file) const;
};

// The policy read last; read the first time it is asked for. Only on the main thread.
const Policy& Current ();
// Reads the policy files again (the palette lists its scripts again, Reload scripts...), and reports in the Report
// window what it read. Only on the main thread.
const Policy& Reload ();

// Whether text is a path or a file:// address rather than a web address: a UNC path (\\server\share), an absolute path
// (/Volumes/..., C:\...) or file://...
bool IsLocalPath (const GS::UniString& text);
// The file a path or a file:// address names (file://server/share/x is \\server\share\x on Windows).
IO::Location LocationOf (const GS::UniString& pathOrFileUrl);
// The path of file within folder, "/" between the folders, compared without regard to case; empty when it is not in it.
GS::UniString RelativePath (const IO::Location& file, const IO::Location& folder);

}
