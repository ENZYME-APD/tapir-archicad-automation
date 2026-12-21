#include "OfficePolicy.hpp"
#include "MarketplaceInstalls.hpp"
#include "ResourceIds.hpp"
#include "APIEnvir.h"
#include "ACAPinc.h"
#include "ObjectStateJSONConversion.hpp"
#include "FileSystem.hpp"
#include "File.hpp"

#include <cstdlib>
#include <initializer_list>
#include <string>
#include <vector>

namespace OfficePolicy {

static GS::UniString PolicyText (Int32 index)
{
    return RSGetIndString (ID_OFFICE_POLICY_STRINGS, index, ACAPI_GetOwnResModule ());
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

bool Policy::IsPathAllowed (const GS::UniString& path) const
{
    if (path.IsEmpty ()) {
        return false;
    }
    const GS::UniString wanted = LowerCased (WithForwardSlashes (path));
    for (const AllowedScript& allowed : allowedScripts) {
        if (LowerCased (WithForwardSlashes (allowed.id)) == wanted) {
            return true;
        }
    }
    return false;
}

GS::UniString Policy::PathInTrustedFolder (const IO::Location& file) const
{
    for (const GS::UniString& folder : trustedFolders) {
        if (folder.IsEmpty ()) {
            continue;
        }
        const GS::UniString relative = RelativePath (file, LocationOf (folder));
        if (!relative.IsEmpty ()) {
            return relative;
        }
    }
    return GS::EmptyUniString;
}

bool Policy::IsInTrustedFolder (const IO::Location& file) const
{
    return !PathInTrustedFolder (file).IsEmpty ();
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

// A JSON object from the file; false when it cannot be read or is not one. A UTF-8 byte order mark, as Notepad
// writes it, is skipped.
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
    return JSON::ConvertToObjectState (text, os) == NoError && !os.IsEmpty ();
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
        os.Get ("policy", policyOS) && !policyOS.IsEmpty ();
}

static void ApplyKeys (const GS::ObjectState& os, Policy& policy)
{
    GS::ObjectState marketplaceOS;
    if (os.Get ("marketplace", marketplaceOS)) {
        GS::UniString visibility;
        marketplaceOS.Get ("visibility", visibility);
        // Only "visible" shows it: a value this Tapir does not know ("readOnly") narrows rather than widens.
        policy.marketplaceHidden = !visibility.IsEmpty () && LowerCased (visibility) != "visible";
        marketplaceOS.Get ("catalogueUrl", policy.catalogueUrl);
    }

    GS::ObjectState executionOS;
    if (os.Get ("execution", executionOS)) {
        if (executionOS.Contains ("allowBuiltIn")) {
            executionOS.Get ("allowBuiltIn", policy.allowBuiltIn);
        }
        if (executionOS.Contains ("allowUserLocalScripts")) {
            executionOS.Get ("allowUserLocalScripts", policy.allowUserLocalScripts);
        }
        GS::Array<GS::UniString> trustedFolders;
        executionOS.Get ("trustedFolders", trustedFolders);
        for (const GS::UniString& folder : trustedFolders) {
            if (!folder.IsEmpty ()) {
                policy.trustedFolders.push_back (folder);
            }
        }
        if (executionOS.Contains ("allowedScripts")) {
            policy.hasAllowedScripts = true;
            GS::Array<GS::ObjectState> allowedOS;
            executionOS.Get ("allowedScripts", allowedOS);
            for (const GS::ObjectState& entryOS : allowedOS) {
                AllowedScript allowed;
                entryOS.Get ("id", allowed.id);
                entryOS.Get ("version", allowed.version);
                if (!allowed.id.IsEmpty ()) {
                    policy.allowedScripts.push_back (allowed);
                }
            }
        }
    }

    GS::UniString updates;
    os.Get ("updates", updates);
    // As for the visibility: a value other than "auto" narrows.
    policy.manualUpdates = !updates.IsEmpty () && LowerCased (updates) != "auto";
}

// The policy that applies when there is one but it cannot be read: the built-in scripts only, no marketplace.
static void ApplyStrictest (Policy& policy)
{
    policy.source = Source::Unreadable;
    policy.marketplaceHidden = true;
    policy.allowBuiltIn = true;
    policy.allowUserLocalScripts = false;
    policy.hasAllowedScripts = true;
    policy.allowedScripts.clear ();
    policy.trustedFolders.clear ();
    policy.manualUpdates = true;
}

static Policy Read ()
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
        ApplyKeys (os, policy);
        policy.source = Source::File;
        ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_READ), false, policy.filePath.ToPrintf ());
        return policy;
    }

    GS::ObjectState sharedOS;
    if (ReadJsonFile (LocationOf (policy.sharedPath), sharedOS)) {
        WriteLastCopy (policy.sharedPath, sharedOS);
        ApplyKeys (sharedOS, policy);
        policy.source = Source::File;
        ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_READ), false, policy.sharedPath.ToPrintf ());
    } else if (ReadLastCopy (policy.sharedPath, sharedOS)) {
        ApplyKeys (sharedOS, policy);
        policy.source = Source::LastCopy;
        ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_LAST_COPY), false, policy.sharedPath.ToPrintf ());
    } else {
        ApplyStrictest (policy);
        ACAPI_WriteReport (PolicyText (ID_OFFICE_POLICY_STRINGS_REPORT_NO_COPY), false, policy.sharedPath.ToPrintf ());
    }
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
