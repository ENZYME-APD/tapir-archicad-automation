#include "MarketplaceInstalls.hpp"
#include "ObjectStateJSONConversion.hpp"
#include "FileSystem.hpp"
#include "File.hpp"
#include "Sha256.hpp"

#include <string>

namespace MarketplaceInstalls {

const InstalledScript* State::Find (const GS::UniString& slug) const
{
    for (const InstalledScript& script : scripts) {
        if (script.slug == slug) {
            return &script;
        }
    }
    return nullptr;
}

InstalledScript* State::Find (const GS::UniString& slug)
{
    for (InstalledScript& script : scripts) {
        if (script.slug == slug) {
            return &script;
        }
    }
    return nullptr;
}

bool State::IsAuthorAllowed (const GS::UniString& authorKey) const
{
    for (const GS::UniString& allowed : allowedAuthors) {
        if (allowed == authorKey) {
            return true;
        }
    }
    return false;
}

IO::Location GetMarketplaceFolder ()
{
    IO::Location folder;
    IO::fileSystem.GetSpecialLocation (IO::FileSystem::UserDocuments, &folder);
    folder.AppendToLocal (IO::Name ("Tapir"));
    folder.AppendToLocal (IO::Name ("marketplace"));
    return folder;
}

IO::Location GetScriptFolder (const GS::UniString& slug)
{
    IO::Location folder = GetMarketplaceFolder ();
    folder.AppendToLocal (IO::Name (slug));
    return folder;
}

IO::Location GetVersionFolder (const GS::UniString& slug, const GS::UniString& version)
{
    IO::Location folder = GetScriptFolder (slug);
    folder.AppendToLocal (IO::Name (version));
    return folder;
}

IO::Location GetRemovedScriptsFolder ()
{
    IO::Location folder;
    IO::fileSystem.GetSpecialLocation (IO::FileSystem::UserDocuments, &folder);
    folder.AppendToLocal (IO::Name ("Tapir"));
    folder.AppendToLocal (IO::Name ("removed-scripts"));
    return folder;
}

static IO::Location GetInstalledFileLocation ()
{
    IO::Location location = GetMarketplaceFolder ();
    location.AppendToLocal (IO::Name ("installed.json"));
    return location;
}

State Load ()
{
    State state;

    const IO::Location location = GetInstalledFileLocation ();
    bool exists = false;
    if (IO::fileSystem.Contains (location, &exists) != NoError || !exists) {
        return state;
    }
    IO::File file (location);
    if (file.GetStatus () != NoError || file.Open (IO::File::ReadMode) != NoError) {
        return state;
    }
    GS::ObjectState os;
    const GSErrCode err = JSON::ConvertToObjectState (file, os);
    file.Close ();
    if (err != NoError) {
        return state;
    }

    GS::Array<GS::ObjectState> scriptsOS;
    os.Get ("scripts", scriptsOS);
    for (const GS::ObjectState& scriptOS : scriptsOS) {
        InstalledScript script;
        scriptOS.Get ("slug", script.slug);
        scriptOS.Get ("name", script.name);
        scriptOS.Get ("version", script.version);
        scriptOS.Get ("entry", script.entry);
        scriptOS.Get ("enabled", script.enabled);
        scriptOS.Get ("authorAllowed", script.authorAllowed);
        if (scriptOS.Contains ("keep")) {
            scriptOS.Get ("keep", script.keep);
        }
        if (scriptOS.Contains ("builtIn")) {
            scriptOS.Get ("builtIn", script.builtIn);
        }
        if (scriptOS.Contains ("date")) {
            scriptOS.Get ("date", script.date);
        }
        // Only what can be a path is kept: the file may have been edited by hand.
        if (!IsSafeName (script.slug) || !IsSafeName (script.version) || !IsSafeName (script.entry) || state.Find (script.slug) != nullptr) {
            continue;
        }
        if (script.name.IsEmpty ()) {
            script.name = script.slug;
        }
        state.scripts.push_back (script);
    }
    os.Get ("allowedAuthors", state.allowedAuthors);
    return state;
}

bool Save (const State& state)
{
    GS::ObjectState os;
    os.Add ("version", static_cast<Int32> (1));
    const auto& scriptsList = os.AddList<GS::ObjectState> ("scripts");
    for (const InstalledScript& script : state.scripts) {
        GS::ObjectState scriptOS (
            "slug", script.slug,
            "name", script.name,
            "version", script.version,
            "entry", script.entry,
            "enabled", script.enabled,
            "authorAllowed", script.authorAllowed);
        if (script.keep) {
            scriptOS.Add ("keep", true);
        }
        if (script.builtIn) {
            scriptOS.Add ("builtIn", true);
        }
        if (!script.date.IsEmpty ()) {
            scriptOS.Add ("date", script.date);
        }
        scriptsList (scriptOS);
    }
    os.Add ("allowedAuthors", state.allowedAuthors);

    IO::fileSystem.CreateFolderTree (GetMarketplaceFolder ());
    IO::File file (GetInstalledFileLocation (), IO::File::OnNotFound::Create);
    if (file.GetStatus () != NoError || file.Open (IO::File::WriteEmptyMode) != NoError) {
        return false;
    }
    constexpr bool prettyPrint = true;
    const GSErrCode err = JSON::CreateFromObjectState (os, file, prettyPrint);
    file.Close ();
    return err == NoError;
}

bool IsSafeName (const GS::UniString& text)
{
    if (text.IsEmpty () || text.GetLength () > 100 || text == "." || text == "..") {
        return false;
    }
    for (UIndex i = 0; i < text.GetLength (); ++i) {
        const GS::UniChar::Layout c = static_cast<GS::UniChar::Layout> (text[i]);
        const bool allowed = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ||
            c == '-' || c == '_' || c == '.';
        if (!allowed) {
            return false;
        }
    }
    return true;
}

// Touched on the main thread only, by the Script Manager and the Tapir Palette.
static GS::Array<GS::UniString> updatableSlugs;

void SetUpdatableSlugs (const GS::Array<GS::UniString>& slugs)
{
    updatableSlugs = slugs;
}

bool HasUpdate (const GS::UniString& slug)
{
    for (const GS::UniString& updatable : updatableSlugs) {
        if (updatable == slug) {
            return true;
        }
    }
    return false;
}

bool ReadFileBytes (const IO::Location& location, std::vector<char>& bytes, bool allowEmpty)
{
    bytes.clear ();
    bool exists = false;
    if (IO::fileSystem.Contains (location, &exists) != NoError || !exists) {
        return false;
    }
    IO::File file (location);
    if (file.GetStatus () != NoError || file.Open (IO::File::ReadMode) != NoError) {
        return false;
    }
    UInt64 length = 0;
    bool ok = file.GetDataLength (&length) == NoError && (length > 0 || allowEmpty) && length < 64ull * 1024 * 1024;
    if (ok && length > 0) {
        bytes.resize (static_cast<size_t> (length));
        ok = file.ReadBin (bytes.data (), static_cast<USize> (length)) == NoError;
    }
    file.Close ();
    return ok;
}

GS::UniString BuiltInVersion (const std::vector<char>& code)
{
    const std::string digest = Sha256::HexDigest (code.data (), code.size ());
    return GS::UniString (digest.substr (0, 12).c_str ());
}

IO::Location GetBuiltInScript (const GS::UniString& entry)
{
    IO::Location location;
    IO::fileSystem.GetSpecialLocation (IO::FileSystem::TemporaryFolder, &location);
    location.AppendToLocal (IO::Name ("Tapir"));
    location.AppendToLocal (IO::Name ("ENZYME-APD"));
    location.AppendToLocal (IO::Name ("tapir-archicad-automation"));
    location.AppendToLocal (IO::Name ("builtin-scripts"));
    location.AppendToLocal (IO::Name (entry));
    return location;
}

GS::UniString GetBuiltInScriptVersion (const GS::UniString& entry)
{
    std::vector<char> code;
    if (!ReadFileBytes (GetBuiltInScript (entry), code)) {
        return GS::EmptyUniString;
    }
    return BuiltInVersion (code);
}

bool HasBuiltInUpdate (const InstalledScript& script)
{
    if (!script.builtIn) {
        return false;
    }
    const GS::UniString builtInVersion = GetBuiltInScriptVersion (script.entry);
    return !builtInVersion.IsEmpty () && builtInVersion != script.version;
}

}
