#include "OfficePolicy.hpp"
#include "AddOnLanguage.hpp"
#include "MarketplaceInstalls.hpp"
#include "ResourceIds.hpp"
#include "APIEnvir.h"
#include "ACAPinc.h"
#include "ObjectStateJSONConversion.hpp"
#include "MigrationHelper.hpp"
#include "FileSystem.hpp"
#include "File.hpp"

#include <cstdlib>
#include <initializer_list>
#include <string>
#include <vector>

namespace OfficePolicy {

static GS::UniString PolicyText (Int32 index)
{
    return GetLocalizedString (ID_OFFICE_POLICY_STRINGS, index);
}

GS::UniString TurnedOffText ()
{
    return PolicyText (ID_OFFICE_POLICY_STRINGS_TURNED_OFF);
}

static GS::UniString LowerCased (const GS::UniString& text)
{
    GS::UniString lower = text;
    lower.SetToLowerCase ();
    return lower;
}

static bool BeginsWithIgnoringCase (const GS::UniString& text, const char* prefix)
{
    return LowerCased (text).BeginsWith (GS::UniString (prefix));
}

// "/" between the folders, no "/" at the end.
static GS::UniString WithForwardSlashes (const GS::UniString& path)
{
    GS::UniString result = path;
    result.ReplaceAll ('\\', '/');
    while (result.GetLength () > 1 && result[result.GetLength () - 1] == GS::UniChar ('/')) {
        result = GS::UniString (result.GetPrefix (result.GetLength () - 1));
    }
    return result;
}

static int HexValue (char c)
{
    if (c >= '0' && c <= '9') {
        return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
        return c - 'a' + 10;
    }
    if (c >= 'A' && c <= 'F') {
        return c - 'A' + 10;
    }
    return -1;
}

// file:///Volumes/My%20Share/x: "%20" is a space.
static GS::UniString PercentDecoded (const GS::UniString& text)
{
    const std::string encoded = text.ToCStr (CC_UTF8).Get ();
    std::string decoded;
    for (size_t i = 0; i < encoded.size (); ++i) {
        if (encoded[i] == '%' && i + 2 < encoded.size () && HexValue (encoded[i + 1]) >= 0 && HexValue (encoded[i + 2]) >= 0) {
            decoded.push_back (static_cast<char> (HexValue (encoded[i + 1]) * 16 + HexValue (encoded[i + 2])));
            i += 2;
        } else {
            decoded.push_back (encoded[i]);
        }
    }
    return GS::UniString (decoded.c_str (), CC_UTF8);
}

bool IsLocalPath (const GS::UniString& text)
{
    if (BeginsWithIgnoringCase (text, "file://") || text.BeginsWith (GS::UniString ("\\\\")) || text.BeginsWith ('/')) {
        return true;
    }
    // C:\... or C:/...
    const std::string start = GS::UniString (text.GetPrefix (text.GetLength () < 3 ? text.GetLength () : 3)).ToCStr (CC_UTF8).Get ();
    return start.size () == 3 && start[1] == ':' && (start[2] == '\\' || start[2] == '/') &&
        ((start[0] >= 'A' && start[0] <= 'Z') || (start[0] >= 'a' && start[0] <= 'z'));
}

IO::Location LocationOf (const GS::UniString& pathOrFileUrl)
{
    GS::UniString path = pathOrFileUrl;
    if (BeginsWithIgnoringCase (path, "file://")) {
        GS::UniString rest = PercentDecoded (GS::UniString (path.GetSubstring (7, path.GetLength () - 7)));
        if (rest.BeginsWith ('/')) {
            // file:///C:/x is C:/x; file:///Volumes/x is /Volumes/x.
            if (rest.GetLength () >= 3 && rest[2] == GS::UniChar (':')) {
                rest = GS::UniString (rest.GetSubstring (1, rest.GetLength () - 1));
            }
            path = rest;
        } else {
            // file://server/share/x: a file of a server, \\server\share\x.
            path = GS::UniString ("//") + rest;
        }
    }
#if defined (WINDOWS)
    path.ReplaceAll ('/', '\\');
#endif
    return IO::Location (path);
}

GS::UniString RelativePath (const IO::Location& file, const IO::Location& folder)
{
    GS::UniString filePath;
    GS::UniString folderPath;
    if (file.ToPath (&filePath) != NoError || folder.ToPath (&folderPath) != NoError) {
        return GS::EmptyUniString;
    }
    filePath = WithForwardSlashes (filePath);
    folderPath = WithForwardSlashes (folderPath);
    if (folderPath.IsEmpty () || filePath.GetLength () <= folderPath.GetLength () + 1) {
        return GS::EmptyUniString;
    }
    // The folder names are compared without regard to case, as Windows and macOS do by default.
    if (!LowerCased (filePath).BeginsWith (GS::UniString (LowerCased (folderPath) + "/"))) {
        return GS::EmptyUniString;
    }
    return GS::UniString (filePath.GetSubstring (folderPath.GetLength () + 1, filePath.GetLength () - folderPath.GetLength () - 1));
}

const AllowedScript* Policy::FindAllowed (const GS::UniString& id) const
{
    if (id.IsEmpty ()) {
        return nullptr;
    }
    for (const AllowedScript& allowed : allowedScripts) {
        if (allowed.id == id) {
            return &allowed;
        }
    }
    return nullptr;
}

GS::UniString Policy::PinnedVersion (const GS::UniString& slug) const
{
    const AllowedScript* allowed = hasAllowedScripts ? FindAllowed (slug) : nullptr;
    return allowed != nullptr ? allowed->version : GS::EmptyUniString;
}

const FolderSource* Policy::FindFolder (const IO::Location& file) const
{
    for (const FolderSource& folder : folders) {
        if (!folder.path.IsEmpty () && !RelativePath (file, IO::Location (folder.path)).IsEmpty ()) {
            return &folder;
        }
    }
    return nullptr;
}

bool Policy::IsInPolicyFolder (const IO::Location& file) const
{
    return FindFolder (file) != nullptr;
}

const NamedSource* Policy::FindSource (const GS::UniString& name) const
{
    for (const NamedSource& named : namedSources) {
        if (!name.IsEmpty () && named.name.Compare (name, CaseInsensitive) == GS::UniString::Equal) {
            return &named;
        }
    }
    return nullptr;
}

const ShortcutSetting* Policy::FindShortcut (short slot) const
{
    for (const ShortcutSetting& shortcut : shortcuts) {
        if (shortcut.slot == slot) {
            return &shortcut;
        }
    }
    return nullptr;
}

static IO::Location TapirDocumentsFolder ()
{
    IO::Location folder;
    IO::fileSystem.GetSpecialLocation (IO::FileSystem::UserDocuments, &folder);
    folder.AppendToLocal (IO::Name ("Tapir"));
    return folder;
}

static IO::Location MachineWidePolicyLocation ()
{
#if defined (WINDOWS)
    GS::UniString programData;
    const DWORD size = GetEnvironmentVariableW (L"ProgramData", nullptr, 0);
    if (size > 0) {
        std::vector<wchar_t> value (size + 1, L'\0');
        if (GetEnvironmentVariableW (L"ProgramData", value.data (), size) < size) {
            programData = GS::UniString (reinterpret_cast<const GS::UniChar::Layout*> (value.data ()));
        }
    }
    if (programData.IsEmpty ()) {
        programData = "C:\\ProgramData";
    }
    IO::Location location (programData);
#else
    IO::Location location (GS::UniString ("/Library/Application Support"));
#endif
    location.AppendToLocal (IO::Name ("Tapir"));
    location.AppendToLocal (IO::Name ("policy.json"));
    return location;
}

static IO::Location UserPolicyLocation ()
{
    IO::Location location = TapirDocumentsFolder ();
    location.AppendToLocal (IO::Name ("policy.json"));
    return location;
}

static IO::Location LastCopyLocation ()
{
    IO::Location location = TapirDocumentsFolder ();
    location.AppendToLocal (IO::Name ("policy-last-read.json"));
    return location;
}

static bool FileExists (const IO::Location& location)
{
    bool exists = false;
    return IO::fileSystem.Contains (location, &exists) == NoError && exists;
}

static GS::UniString PathText (const IO::Location& location)
{
    GS::UniString path;
    location.ToPath (&path);
    return path;
}

// A JSON object from the file, also an empty one ({}); false when it cannot be read or is not one. A UTF-8 byte order
// mark, as Notepad writes it, is skipped.
static bool ReadJsonFile (const IO::Location& location, GS::ObjectState& os)
{
    std::vector<char> bytes;
    if (!MarketplaceInstalls::ReadFileBytes (location, bytes)) {
        return false;
    }
    size_t start = 0;
    if (bytes.size () >= 3 && static_cast<unsigned char> (bytes[0]) == 0xEF && static_cast<unsigned char> (bytes[1]) == 0xBB && static_cast<unsigned char> (bytes[2]) == 0xBF) {
        start = 3;
    }
    if (start >= bytes.size ()) {
        return false;
    }
    const GS::UniString text (bytes.data () + start, static_cast<GS::USize> (bytes.size () - start), CC_UTF8);
    os = GS::ObjectState ();
    // Only text that is a JSON object: ConvertToObjectState also reads other JSON values, which leave os empty.
    GS::UniString trimmed = text;
    trimmed.Trim ();
    return trimmed.BeginsWith ('{') && JSON::ConvertToObjectState (text, os) == NoError;
}

// {"source": <policyPath>, "policy": <the policy read from it>}
static void WriteLastCopy (const GS::UniString& source, const GS::ObjectState& policyOS)
{
    IO::fileSystem.CreateFolderTree (TapirDocumentsFolder ());
    GS::ObjectState os;
    os.Add ("source", source);
    os.Add ("policy", policyOS);
    IO::File file (LastCopyLocation (), IO::File::OnNotFound::Create);
    if (file.GetStatus () != NoError || file.Open (IO::File::OpenMode::WriteEmptyMode) != NoError) {
        return;
    }
    constexpr bool prettyPrint = true;
    JSON::CreateFromObjectState (os, file, prettyPrint);
    file.Close ();
}

static bool ReadLastCopy (const GS::UniString& source, GS::ObjectState& policyOS)
{
    GS::ObjectState os;
    GS::UniString copySource;
    return ReadJsonFile (LastCopyLocation (), os) &&
        os.Get ("source", copySource) && copySource == source &&
        os.Contains ("policy") && os.Get ("policy", policyOS);
}

// The Report window names each key of the policy this Tapir does not know, as it does nothing.
static void ReportUnknownKeys (const GS::ObjectState& os, const GS::UniString& path)
{
    static const char* const knownKeys[] = { "sources", "personalScripts", "updates", "addOn", "authoring", "shortcuts", "policyPath", "policyVersion" };
    os.EnumerateFields ([&] (const GS::String& key) {
        for (const char* knownKey : knownKeys) {
            if (key == knownKey) {
                return;
            }
        }
        ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_UNKNOWN_KEY), false, GS::UniString (key.ToCStr ()).ToPrintf (), path.ToPrintf ());
    });
}

static void ApplySources (const GS::Array<GS::ObjectState>& sourcesOS, Policy& policy)
{
    policy.hasSources = true;
    policy.allowBuiltIn = false;
    policy.marketplaceHidden = true;
    for (const GS::ObjectState& sourceOS : sourcesOS) {
        NamedSource named;
        sourceOS.Get ("name", named.name);
        named.name.Trim ();
        if (sourceOS.Contains ("folder")) {
            FolderSource folder;
            GS::UniString folderText;
            sourceOS.Get ("folder", folderText);
            sourceOS.Get ("name", folder.name);
            if (!folderText.IsEmpty () && LocationOf (folderText).ToPath (&folder.path) == NoError && !folder.path.IsEmpty ()) {
                policy.folders.push_back (folder);
            }
            named.kind = NamedSource::Kind::Folder;
            named.folderPath = folder.path;
        } else if (sourceOS.Contains ("builtIn")) {
            bool builtIn = false;
            sourceOS.Get ("builtIn", builtIn);
            policy.allowBuiltIn = policy.allowBuiltIn || builtIn;
            if (!builtIn) {
                continue;   // offers nothing, so no shortcut can name it
            }
            named.kind = NamedSource::Kind::BuiltIn;
        } else {
            named.kind = NamedSource::Kind::Marketplace;
            // The marketplace. Two of them add up: the last catalogue named, and the scripts of both.
            policy.marketplaceHidden = false;
            GS::UniString catalogue;
            sourceOS.Get ("catalogue", catalogue);
            if (!catalogue.IsEmpty ()) {
                policy.catalogueUrl = catalogue;
            }
            if (sourceOS.Contains ("scripts")) {
                policy.hasAllowedScripts = true;
                GS::Array<GS::ObjectState> scriptsOS;
                sourceOS.Get ("scripts", scriptsOS);
                for (const GS::ObjectState& entryOS : scriptsOS) {
                    AllowedScript allowed;
                    entryOS.Get ("id", allowed.id);
                    entryOS.Get ("version", allowed.version);
                    if (!allowed.id.IsEmpty ()) {
                        policy.allowedScripts.push_back (allowed);
                    }
                }
            }
        }
        if (!named.name.IsEmpty ()) {
            policy.namedSources.push_back (named);
        }
    }
}

// The "shortcuts" key (#4422): the scripts the office puts on the shortcut slots. An entry that names no slot from 1 to
// 6, no source or no script, and a second entry for a slot, are ignored, and the Report window says so.
static void ApplyShortcuts (const GS::ObjectState& os, const GS::UniString& path, Policy& policy)
{
    if (!os.Contains ("shortcuts")) {
        return;
    }
    GS::Array<GS::ObjectState> shortcutsOS;
    os.Get ("shortcuts", shortcutsOS);
    for (const GS::ObjectState& entryOS : shortcutsOS) {
        ShortcutSetting shortcut;
        double slotNumber = 0;
        const bool hasSlot = entryOS.Contains ("slot") && entryOS.Get ("slot", slotNumber);
        entryOS.Get ("source", shortcut.source);
        entryOS.Get ("script", shortcut.script);
        entryOS.Get ("name", shortcut.name);
        shortcut.source.Trim ();
        shortcut.script.Trim ();
        shortcut.name.Trim ();
        const bool wholeSlot = hasSlot && slotNumber >= 1 && slotNumber <= 6 && slotNumber == static_cast<double> (static_cast<int> (slotNumber));
        if (!wholeSlot || shortcut.source.IsEmpty () || shortcut.script.IsEmpty ()) {
            ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_SHORTCUT_INVALID), false, path.ToPrintf ());
            continue;
        }
        shortcut.slot = static_cast<short> (static_cast<int> (slotNumber) - 1);
        if (policy.FindShortcut (shortcut.slot) != nullptr) {
            ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_SHORTCUT_TWICE), false, static_cast<int> (shortcut.slot + 1), path.ToPrintf ());
            continue;
        }
        // A path within the folder: "/" between its folders, and none at its start ("./Numbering.py" is Numbering.py)
        shortcut.script.ReplaceAll ('\\', '/');
        while (shortcut.script.BeginsWith ('/') || shortcut.script.BeginsWith (GS::UniString ("./"))) {
            shortcut.script = GS::UniString (shortcut.script.GetSubstring (shortcut.script.BeginsWith ('/') ? 1 : 2, shortcut.script.GetLength () - (shortcut.script.BeginsWith ('/') ? 1 : 2)));
        }
        if (shortcut.script.IsEmpty ()) {
            ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_SHORTCUT_INVALID), false, path.ToPrintf ());
            continue;
        }
        policy.shortcuts.push_back (shortcut);
    }
}

// The "addOn" key (#4398): what Tapir does about its own updates.
static void ApplyAddOn (const GS::ObjectState& os, Policy& policy)
{
    if (!os.Contains ("addOn")) {
        return;
    }
    const GS::ObjectState* addOnOS = os.Get ("addOn");
    if (addOnOS == nullptr) {
        return;
    }

    GS::UniString updates;
    addOnOS->Get ("updates", updates);
    updates.Trim ();
    const GS::UniString lowerUpdates = LowerCased (updates);
    if (updates.IsEmpty () || lowerUpdates == "offer") {
        policy.addOnUpdates = AddOnUpdates::Offer;
    } else if (lowerUpdates == "onrequest") {
        policy.addOnUpdates = AddOnUpdates::OnRequest;
    } else if (lowerUpdates == "office") {
        policy.addOnUpdates = AddOnUpdates::Office;
        ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_ADDON_OFFICE), false);
    } else {
        // A value this Tapir does not know narrows rather than widens.
        policy.addOnUpdates = AddOnUpdates::OnRequest;
        ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_ADDON_UPDATES_UNKNOWN), false, updates.ToPrintf ());
    }
}

// The "authoring" keys (#4420), each true when left out. A value that is not true or false narrows rather than widens.
struct AuthoringKey {
    const char* key;
    bool Policy::* field;
};

static const AuthoringKey authoringKeys[] = {
    { "allowEdit", &Policy::allowEdit },
    { "allowMakeOwnCopy", &Policy::allowMakeOwnCopy },
    { "allowNewScript", &Policy::allowNewScript },
    { "allowAddScripts", &Policy::allowAddScripts },
    { "allowShare", &Policy::allowShare }
};

static void TurnOffAuthoring (Policy& policy)
{
    for (const AuthoringKey& key : authoringKeys) {
        policy.*key.field = false;
    }
}

static void ApplyAuthoring (const GS::ObjectState& os, const GS::UniString& path, Policy& policy)
{
    if (!os.Contains ("authoring")) {
        return;
    }
    const GS::ObjectState* authoringOS = os.Get ("authoring");
    if (authoringOS == nullptr) {
        // Not an object: all five off, as for a value that is not true or false.
        TurnOffAuthoring (policy);
        return;
    }
    authoringOS->EnumerateFields ([&] (const GS::String& name) {
        for (const AuthoringKey& key : authoringKeys) {
            if (name == key.key) {
                return;
            }
        }
        const GS::UniString fullName = GS::UniString ("authoring.") + GS::UniString (name.ToCStr ());
        ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_UNKNOWN_KEY), false, fullName.ToPrintf (), path.ToPrintf ());
    });
    for (const AuthoringKey& key : authoringKeys) {
        if (authoringOS->Contains (key.key)) {
            bool value = false;
            policy.*key.field = authoringOS->Get (key.key, value) && value;
        }
    }
}

// The Report window names the "authoring" keys that turn something off.
static void ReportAuthoring (const Policy& policy)
{
    GS::UniString off;
    for (const AuthoringKey& key : authoringKeys) {
        if (!(policy.*key.field)) {
            if (!off.IsEmpty ()) {
                off += GS::UniString (", ");
            }
            off += GS::UniString (key.key);
        }
    }
    if (!off.IsEmpty ()) {
        ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_AUTHORING_OFF), false, off.ToPrintf ());
    }
}

static void ApplyKeys (const GS::ObjectState& os, const GS::UniString& path, Policy& policy)
{
    ReportUnknownKeys (os, path);

    if (os.Contains ("sources")) {
        GS::Array<GS::ObjectState> sourcesOS;
        os.Get ("sources", sourcesOS);
        ApplySources (sourcesOS, policy);
        if (policy.marketplaceHidden) {
            ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_MARKETPLACE_OFF), false, path.ToPrintf ());
        }
    }
    if (os.Contains ("personalScripts")) {
        os.Get ("personalScripts", policy.personalScripts);
    }

    GS::UniString updates;
    os.Get ("updates", updates);
    // A value other than "auto" narrows rather than widens.
    policy.manualUpdates = !updates.IsEmpty () && LowerCased (updates) != "auto";

    ApplyAddOn (os, policy);
    ApplyAuthoring (os, path, policy);
    ApplyShortcuts (os, path, policy);
}

// The policy that applies when there is one but it cannot be read: {"sources": [{"builtIn": true}],
// "personalScripts": false}, the built-in scripts only and no marketplace, and every "authoring" key false.
static void ApplyStrictest (Policy& policy)
{
    policy.source = Source::Unreadable;
    policy.hasSources = true;
    policy.folders.clear ();
    policy.allowBuiltIn = true;
    policy.marketplaceHidden = true;
    policy.catalogueUrl.Clear ();
    policy.hasAllowedScripts = false;
    policy.allowedScripts.clear ();
    policy.personalScripts = false;
    policy.manualUpdates = true;
    TurnOffAuthoring (policy);
    // No policy was read, so it sets no slot: the person's slots run only what this policy offers, the built-in scripts.
    policy.namedSources.clear ();
    policy.shortcuts.clear ();
}

static Policy ReadFiles ()
{
    Policy policy;
    IO::Location found;
    for (const IO::Location& location : { MachineWidePolicyLocation (), UserPolicyLocation () }) {
        if (FileExists (location)) {
            found = location;
            break;
        }
    }
    if (found.IsEmpty ()) {
        return policy;
    }
    policy.filePath = PathText (found);

    GS::ObjectState os;
    if (!ReadJsonFile (found, os)) {
        ApplyStrictest (policy);
        ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_NO_COPY), false, policy.filePath.ToPrintf ());
        return policy;
    }

    os.Get ("policyPath", policy.sharedPath);
    if (policy.sharedPath.IsEmpty ()) {
        ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_READ), false, policy.filePath.ToPrintf ());
        ApplyKeys (os, policy.filePath, policy);
        policy.source = Source::File;
        return policy;
    }
    // The file holds either the whole policy or only policyPath: the keys next to it do nothing, which it says.
    if (os.GetFieldCount () > 1) {
        ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_KEYS_IGNORED), false, policy.filePath.ToPrintf (), policy.sharedPath.ToPrintf ());
    }

    GS::ObjectState sharedOS;
    if (ReadJsonFile (LocationOf (policy.sharedPath), sharedOS)) {
        WriteLastCopy (policy.sharedPath, sharedOS);
        ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_READ), false, policy.sharedPath.ToPrintf ());
        ApplyKeys (sharedOS, policy.sharedPath, policy);
        policy.source = Source::File;
    } else if (ReadLastCopy (policy.sharedPath, sharedOS)) {
        ApplyKeys (sharedOS, policy.sharedPath, policy);
        policy.source = Source::LastCopy;
        ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_LAST_COPY), false, policy.sharedPath.ToPrintf ());
    } else {
        ApplyStrictest (policy);
        ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_NO_COPY), false, policy.sharedPath.ToPrintf ());
    }
    return policy;
}

static Policy Read ()
{
    Policy policy = ReadFiles ();
    ReportAuthoring (policy);
    return policy;
}

static Policy currentPolicy;
static bool   policyRead = false;

const Policy& Current ()
{
    if (!policyRead) {
        return Reload ();
    }
    return currentPolicy;
}

const Policy& Reload ()
{
    currentPolicy = Read ();
    policyRead = true;
    return currentPolicy;
}

}
