#include "ScriptManager.hpp"
#include "ResourceIds.hpp"
#include "AddOnVersion.hpp"
#include "Config.hpp"
#include "OfficePolicy.hpp"
#include "VersionChecker.hpp"
#include "ScriptRequirements.hpp"
#include "Sha256.hpp"
#include "TapirPalette.hpp"
#include "PaletteState.hpp"
#include "ShareDialog.hpp"
#include "WebLinks.hpp"
#include "JSON/Value.hpp"
#include "HTTP/Client/ClientConnection.hpp"
#include "HTTP/Client/Request.hpp"
#include "HTTP/Client/Response.hpp"
#include "IBinaryChannelUtilities.hpp"
#include "ObjectStateJSONConversion.hpp"
#include "FileSystem.hpp"
#include "File.hpp"
#include "DGMenu.hpp"
#include "DGMenuItem.hpp"
#include "DGCommandDescriptor.hpp"
#include "DGCommandEvent.hpp"
#include "MigrationHelper.hpp"
#include "Base64Converter.hpp"
#ifdef ServerMainVers_2900
#include "AppearanceManager/DGAppearanceManager.hpp"
#include "AppearanceManager/DGColorCatalog.hpp"
#endif

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

const GS::Guid          ScriptManager::paletteGuid ("{8C1F4E27-5B3A-4D96-A0E2-7F64B19C3D58}");
GS::Ref<ScriptManager>  ScriptManager::instance;

// The catalogue tools/generate_catalogue.py writes, read from the site-data branch on raw.githubusercontent.com,
// never through GitHub's API. The catalogue of the office policy's marketplace source overrides it (#3040), else
// Documents/Tapir/config.json's marketplaceCatalogueUrl; either may be a web address, a path or a file:// address.
static const char* const DefaultCatalogueUrl = "https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/site-data/catalogue.json";
static const char* const ScriptsPageUrl = "https://archicad-api.com/scripts/";

// A marketplace script may import the helpers of the built-in scripts (marketplace/README.md, "The helpers
// utilities and aclib"): installing one that does puts copies of both folders, from main, next to it. These are
// their files; a file added to either folder on main must be added here too.
static const char* const HelpersBaseUrl = "https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/main/builtin-scripts/";
static const char* const HelperFiles[][2] = {
    { "aclib", "__init__.py" },
    { "utilities", "__init__.py" },
    { "utilities", "archicad.py" },
    { "utilities", "export.py" },
    { "utilities", "navigator_utils.py" },
    { "utilities", "ui.py" }
};

// The catalogue is fetched on the main thread when the window opens and on Refresh, so a server that accepts the
// connection but never answers must not keep Archicad waiting for long.
static constexpr int CatalogueRequestTimeoutMs = 15 * 1000;

// The category keys of marketplace/listing.schema.json, in the order of the Categories list. Their display names
// are ID_SCRIPT_MANAGER_STRINGS_CATEGORY_FIRST and the entries after it, in the same order.
static const char* const CategoryKeys[] = {
    "documentation-layouts",
    "element-data-properties",
    "modeling-geometry",
    "zones-areas",
    "import-export",
    "quality-assurance",
    "quantities-scheduling",
    "libraries-objects",
    "navigator-views",
    "classification-attributes",
    "batch-automation",
    "utilities"
};
static constexpr short CategoryCount = static_cast<short> (sizeof (CategoryKeys) / sizeof (CategoryKeys[0]));

// The columns of the lists. The scripts list has the eye on My scripts (#4412; no width on Marketplace, which acts on
// the selected scripts instead), the favourite star, the name, a second column, the status and the shortcut slot (My
// scripts only, #4416) (see LayoutScriptListColumns).
static constexpr short CategoryNameTab = 1;
static constexpr short CategoryCountTab = 2;
static constexpr short ScriptEyeTab = 1;
static constexpr short ScriptStarTab = 2;
static constexpr short ScriptNameTab = 3;
static constexpr short ScriptSecondTab = 4;
static constexpr short ScriptThirdTab = 5;
static constexpr short ScriptShortcutTab = 6;
static constexpr short ScriptColumnCount = 6;
static constexpr short StarColumnWidth = 22;
static constexpr short EyeColumnWidth = 24;
// Below this client width the window has one column instead of three; it cannot be made smaller than the minimum.
static constexpr short NarrowWidth = 780;
static constexpr short MinWidth = 360;
static constexpr short MinHeight = 520;

// What a dragged width keeps (#4399): the details column and the script list at least, and the list's name column and
// its other columns.
static constexpr short MinDetailsWidth = 220;
static constexpr short MinListWidth = 200;
static constexpr short MinNameColumnWidth = 80;
static constexpr short MinColumnWidth = 40;

// The details column of the wide layout: 45 % of what the filters leave, at least 290 and at most 460 pixels (#3480).
static short GetAutoDetailsWidth (short clientWidth)
{
    const short width = static_cast<short> ((clientWidth - 230) * 45 / 100);
    return width < 290 ? static_cast<short> (290) : width > 460 ? static_cast<short> (460) : width;
}

// A dragged details width, kept between MinDetailsWidth and what leaves the list MinListWidth (the filters take 240).
static short ClampDetailsWidth (short width, short clientWidth)
{
    const short most = static_cast<short> (clientWidth - 240 - MinListWidth);
    if (width > most) {
        width = most;
    }
    return width < MinDetailsWidth ? MinDetailsWidth : width;
}

// The height What is new takes: the lines its text needs at about 6 pixels a character, at most 8, 15 pixels each.
static short GetChangelogHeight (const GS::UniString& text, short width)
{
    const Int32 charsPerLine = width / 6 > 1 ? width / 6 : 1;
    const std::string bytes (text.ToCStr (CC_UTF8).Get ());   // a character outside ASCII counts as more than one
    Int32 lines = 0;
    Int32 lineLength = 0;
    for (size_t i = 0; i <= bytes.size (); ++i) {
        if (i == bytes.size () || bytes[i] == '\n') {
            lines += lineLength == 0 ? 1 : (lineLength + charsPerLine - 1) / charsPerLine;
            lineLength = 0;
        } else {
            ++lineLength;
        }
    }
    return static_cast<short> ((lines < 8 ? lines : 8) * 15 + 3);
}

// The texts of the user interface, from the localized resources (RINT/AddOn.grc, see LOCALIZATION.md)
static GS::UniString ManagerText (Int32 index)
{
    return RSGetIndString (ID_SCRIPT_MANAGER_STRINGS, index, ACAPI_GetOwnResModule ());
}

static GS::UniString PaletteText (Int32 index)
{
    return RSGetIndString (ID_PALETTE_STRINGS, index, ACAPI_GetOwnResModule ());
}

static GS::UniString UpdateText (Int32 index)
{
    return RSGetIndString (ID_AUTOUPDATE_STRINGS, index, ACAPI_GetOwnResModule ());
}

// The star of a favourite (#3480), filled or empty, as the Tapir palette's star button shows it.
static GS::UniString StarText (bool isFavourite)
{
    return GS::UniString (isFavourite ? "\xE2\x98\x85" : "\xE2\x98\x86", CC_UTF8);
}

static GS::UniString ToLowerCased (const GS::UniString& text)
{
#ifdef ServerMainVers_3000
    return text.GetLowerCased ();
#else
    return text.ToLowerCase ();
#endif
}

// The order of the scripts lists: by name, ignoring case, as the Scripts page orders them by name; the same name by
// the category's place in CategoryKeys, then by the order they came in. Not by category first, as the page's default
// order is: the list shows no category, and grouped by it the names would look unsorted.
static short CategoryOrder (const GS::UniString& category)
{
    for (short i = 0; i < CategoryCount; ++i) {
        if (category == CategoryKeys[i]) {
            return i;
        }
    }
    return CategoryCount;
}

template <typename NameOf, typename CategoryOf>
static void SortByName (std::vector<size_t>& indexes, NameOf nameOf, CategoryOf categoryOf)
{
    std::vector<std::tuple<std::string, short, size_t>> keys;
    keys.reserve (indexes.size ());
    for (size_t index : indexes) {
        keys.emplace_back (std::string (ToLowerCased (nameOf (index)).ToCStr (CC_UTF8).Get ()), CategoryOrder (categoryOf (index)), index);
    }
    std::sort (keys.begin (), keys.end ());
    for (size_t i = 0; i < keys.size (); ++i) {
        indexes[i] = std::get<2> (keys[i]);
    }
}


// The commands of the Scripts tab's right-click menu. Each is a DG::Command of Tapir's 'MDID' (RFIX/AddOnFix.grc), so
// that it is never taken for a command of Archicad or another add-on.
static constexpr ULong TapirDeveloperId = 826567491;
static constexpr ULong TapirLocalId = 368333322;
enum LocalMenuCommand : ULong {
    RunCommand = 1,
    StopCommand,
    AssignShortcutCommand,
    EditCommand,
    ShowInFolderCommand,
    OpenOnGitHubCommand,
    RemoveCommand,
    CopyCommand,
    ShowInPaletteCommand,
    HideInPaletteCommand,
    ReportCommand,
    RemoveSourceCommand,
    AddFileCommand,
    AddFolderCommand,
    AddRepositoryCommand,
    OpenScriptsFolderCommand,
    ResetColumnsCommand   // the list's right-click menu on either tab (#4399)
};

static void OpenWebpage (const GS::UniString& webpage)
{
    const GS::UniString command = GS::UniString::Printf (
        "%s %T",
#ifdef WINDOWS
        "start",
#else
        "open",
#endif
        webpage.ToPrintf ());
    system (command.ToCStr ().Get ());
}

// For Tapir > Settings...: the page of a repository source.
void OpenTapirWebpage (const GS::UniString& webpage)
{
    OpenWebpage (webpage);
}

static IO::Location GetCatalogueCacheLocation ()
{
    IO::Location location = MarketplaceInstalls::GetMarketplaceFolder ();
    location.AppendToLocal (IO::Name ("catalogue.json"));
    return location;
}

// Well-formed UTF-8 as in Table 3-7 of the Unicode Standard. Text that is not must never reach GS::UniString's
// UTF-8 conversion, whose assert can take Archicad down (see SafeUTF8String in TapirPalette.cpp); a catalogue
// address in the config may point at anything.
static bool IsValidUTF8 (const std::vector<char>& bytes)
{
    size_t i = 0;
    while (i < bytes.size ()) {
        const unsigned char c = static_cast<unsigned char> (bytes[i]);
        size_t length = 0;
        unsigned char secondMin = 0x80;
        unsigned char secondMax = 0xBF;
        if (c < 0x80) {
            length = 1;
        } else if (c >= 0xC2 && c <= 0xDF) {
            length = 2;
        } else if (c >= 0xE0 && c <= 0xEF) {
            length = 3;
            if (c == 0xE0) {
                secondMin = 0xA0;
            } else if (c == 0xED) {
                secondMax = 0x9F;
            }
        } else if (c >= 0xF0 && c <= 0xF4) {
            length = 4;
            if (c == 0xF0) {
                secondMin = 0x90;
            } else if (c == 0xF4) {
                secondMax = 0x8F;
            }
        } else {
            return false;
        }
        if (i + length > bytes.size ()) {
            return false;
        }
        for (size_t j = 1; j < length; ++j) {
            const unsigned char next = static_cast<unsigned char> (bytes[i + j]);
            const bool valid = (j == 1) ? (next >= secondMin && next <= secondMax) : ((next & 0xC0) == 0x80);
            if (!valid) {
                return false;
            }
        }
        i += length;
    }
    return true;
}

static bool BytesToObjectState (const std::vector<char>& bytes, GS::ObjectState& os)
{
    if (bytes.empty () || !IsValidUTF8 (bytes)) {
        return false;
    }
    const GS::UniString text (bytes.data (), static_cast<GS::USize> (bytes.size ()), CC_UTF8);
    return JSON::ConvertToObjectState (text, os) == NoError && !os.IsEmpty ();
}

static std::vector<char> ReadAllBytes (GS::IBinaryChannel& channel)
{
    constexpr GS::USize BufferSize = 16 * 1024;
    std::vector<char> bytes;
    char buffer[BufferSize];

    try {
        while (true) {
            const GS::USize bytesRead = channel.Read (buffer, BufferSize);
            if (bytesRead == 0) {
                break;
            }
            bytes.insert (bytes.end (), buffer, buffer + bytesRead);
        }
    } catch (const GS::Exception&) {
        // End of input: the channel signalled it with an exception instead of returning 0.
    }

    return bytes;
}

// Splits "https://host/path?query" into "https://host" and "/path?query".
static bool SplitUrl (const GS::UniString& url, GS::UniString& origin, GS::UniString& pathAndQuery)
{
    const UIndex schemeEnd = url.FindFirst (GS::UniString ("://"));
    if (schemeEnd == MaxUIndex) {
        return false;
    }

    const UIndex pathStart = url.FindFirst (GS::UniChar ('/'), schemeEnd + 3);
    if (pathStart == MaxUIndex) {
        origin = url;
        pathAndQuery = "/";
        return true;
    }

    origin = GS::UniString (url.GetSubstring (0, pathStart));
    pathAndQuery = GS::UniString (url.GetSubstring (pathStart, url.GetLength () - pathStart));
    return true;
}

static const char* const JsDelivrGitHubPrefix = "https://cdn.jsdelivr.net/gh/";
static const char* const RawGitHubPrefix = "https://raw.githubusercontent.com/";

// The same file of a GitHub repository on the other of the two hosts that serve it, for when one of them cannot be
// reached (#4054: a network that blocks cdn.jsdelivr.net; others reach raw.githubusercontent.com only slowly or not
// at all): https://cdn.jsdelivr.net/gh/<owner>/<repo>@<ref>/<path> is https://raw.githubusercontent.com/<owner>/<repo>/<ref>/<path>,
// and the other way round. Empty for any other address. Both serve the file of that commit or branch as it is, and a
// script's code is checked against its SHA-256 from the catalogue whichever host it came from.
static GS::UniString MirrorUrl (const GS::UniString& url)
{
    const std::string text = url.ToCStr (CC_UTF8).Get ();
    const std::string jsDelivr = JsDelivrGitHubPrefix;
    const std::string raw = RawGitHubPrefix;
    if (text.compare (0, jsDelivr.size (), jsDelivr) == 0) {
        // <owner>/<repo>@<ref>/<path>
        const std::string rest = text.substr (jsDelivr.size ());
        const size_t ownerEnd = rest.find ('/');
        const size_t at = rest.find ('@');
        if (ownerEnd == std::string::npos || at == std::string::npos || at < ownerEnd + 2) {
            return GS::EmptyUniString;
        }
        const size_t refEnd = rest.find ('/', at);
        if (refEnd == std::string::npos || refEnd == at + 1 || refEnd + 1 >= rest.size () || rest.find ('/', ownerEnd + 1) < at) {
            return GS::EmptyUniString;
        }
        return GS::UniString ((raw + rest.substr (0, at) + "/" + rest.substr (at + 1)).c_str (), CC_UTF8);
    }
    if (text.compare (0, raw.size (), raw) == 0) {
        // <owner>/<repo>/<ref>/<path>
        const std::string rest = text.substr (raw.size ());
        const size_t ownerEnd = rest.find ('/');
        if (ownerEnd == std::string::npos || ownerEnd == 0) {
            return GS::EmptyUniString;
        }
        const size_t repoEnd = rest.find ('/', ownerEnd + 1);
        if (repoEnd == std::string::npos || repoEnd == ownerEnd + 1 || rest.find ('@') != std::string::npos) {
            return GS::EmptyUniString;
        }
        const size_t refEnd = rest.find ('/', repoEnd + 1);
        if (refEnd == std::string::npos || refEnd == repoEnd + 1 || refEnd + 1 >= rest.size ()) {
            return GS::EmptyUniString;
        }
        return GS::UniString ((jsDelivr + rest.substr (0, repoEnd) + "@" + rest.substr (repoEnd + 1)).c_str (), CC_UTF8);
    }
    return GS::EmptyUniString;
}

enum class FetchResult {
    Answered,             // statusCode and body are the answer's
    InvalidUrl,
    Failed,               // exceptionText: why
    FailedUnexpectedly
};

// Sends a GET request to url with the DevKit's HTTP client, as VersionChecker does, and reads the answer. It uses
// no Archicad API function and no resource, so a background thread can call it (ScriptManager::FetchCatalogue).
static FetchResult FetchUrl (const GS::UniString& url, std::vector<char>& body, int& statusCode, GS::UniString& exceptionText)
{
    body.clear ();
    statusCode = 0;
    // An office catalogue, and the scripts it lists, may be on a file server (#3040): a UNC path, a mounted volume or
    // a file:// address is read from disk, and answers as a web server would (200, or 404 when it cannot be read).
    if (OfficePolicy::IsLocalPath (url)) {
        const IO::Location location = OfficePolicy::LocationOf (url);
        if (MarketplaceInstalls::ReadFileBytes (location, body, true)) {
            statusCode = 200;
            return FetchResult::Answered;
        }
        body.clear ();
        GS::UniString path;
        location.ToPath (&path);
        exceptionText = path;
        return FetchResult::Failed;
    }
    GS::UniString origin;
    GS::UniString pathAndQuery;
    if (!SplitUrl (url, origin, pathAndQuery)) {
        return FetchResult::InvalidUrl;
    }

    try {
        const IO::URI::URI connectionUrl (origin);
        HTTP::Client::ClientConnection clientConnection (connectionUrl);
        clientConnection.SetTimeout (CatalogueRequestTimeoutMs);
        clientConnection.Connect ();

        HTTP::Client::Request request (HTTP::MessageHeader::Method::Get, pathAndQuery);
        request.GetRequestHeaderFieldCollection ().Add (HTTP::MessageHeader::HeaderFieldName::UserAgent, "Tapir-Archicad-AddOn/" ADDON_VERSION);
        clientConnection.Send (request);

        HTTP::Client::Response response;
        body = ReadAllBytes (clientConnection.BeginReceive (response));
        statusCode = static_cast<int> (response.GetStatusCode ());
        clientConnection.FinishReceive ();
        clientConnection.Close (false);
        return FetchResult::Answered;
    } catch (const GS::Exception& e) {
        exceptionText = e.GetMessage ().IsEmpty () ? GS::UniString (e.GetName ()) : e.GetMessage ();
        return FetchResult::Failed;
    } catch (...) {
        return FetchResult::FailedUnexpectedly;
    }
}

// Downloads the body of url (FetchUrl) from that address only. error: why it failed. An empty body is an error
// unless allowEmpty: a helper file may be empty (utilities/__init__.py is, #3045).
static bool DownloadBytesFrom (const GS::UniString& url, std::vector<char>& body, GS::UniString& error, bool allowEmpty)
{
    int statusCode = 0;
    GS::UniString exceptionText;
    switch (FetchUrl (url, body, statusCode, exceptionText)) {
        case FetchResult::InvalidUrl:
            error = GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_ERROR_INVALID_URL), url.ToPrintf ());
            return false;
        case FetchResult::Failed:
            error = exceptionText;
            return false;
        case FetchResult::FailedUnexpectedly:
            error = UpdateText (ID_AUTOUPDATE_ERROR_UNEXPECTED);
            return false;
        case FetchResult::Answered:
            break;
    }
    if (statusCode != 200) {
        GS::UniString origin;
        GS::UniString pathAndQuery;
        SplitUrl (url, origin, pathAndQuery);
        error = GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_ERROR_HTTP_STATUS), statusCode, origin.ToPrintf ());
        return false;
    }
    if (body.empty () && !allowEmpty) {
        error = UpdateText (ID_AUTOUPDATE_ERROR_EMPTY);
        return false;
    }
    return true;
}

// Downloads the body of url (DownloadBytesFrom), and when that fails, the same file from the other host that serves
// it (MirrorUrl), so a network that blocks jsDelivr or GitHub's raw files still installs scripts (#4054). error: why
// it failed, from both hosts when both were tried.
static bool DownloadBytes (const GS::UniString& url, std::vector<char>& body, GS::UniString& error, bool allowEmpty = false)
{
    if (DownloadBytesFrom (url, body, error, allowEmpty)) {
        return true;
    }
    const GS::UniString mirror = MirrorUrl (url);
    if (mirror.IsEmpty ()) {
        return false;
    }
    GS::UniString mirrorError;
    if (DownloadBytesFrom (mirror, body, mirrorError, allowEmpty)) {
        error = GS::EmptyUniString;
        return true;
    }
    error = error + GS::UniString ("; ") + mirrorError;
    return false;
}

// The last good catalogue, kept as {"fetchedAt": <seconds since 1970>, "catalogue": <the catalogue as fetched>}.
// Which address the cached catalogue was read from: the SHA-256 of the address, so no text needs escaping.
static std::string CatalogueUrlKey (const GS::UniString& url)
{
    const std::string bytes (url.ToCStr (CC_UTF8).Get ());
    return Sha256::HexDigest (bytes.data (), bytes.size ());
}

static void WriteCatalogueCache (const std::vector<char>& catalogue, std::time_t fetchedAt, const GS::UniString& url)
{
    IO::Location folder = MarketplaceInstalls::GetMarketplaceFolder ();
    IO::fileSystem.CreateFolderTree (folder);

    IO::File file (GetCatalogueCacheLocation (), IO::File::OnNotFound::Create);
    if (file.GetStatus () != NoError || file.Open (IO::File::WriteEmptyMode) != NoError) {
        return;
    }
    const std::string prefix = "{\"fetchedAt\": " + std::to_string (static_cast<long long> (fetchedAt)) +
        ", \"from\": \"" + CatalogueUrlKey (url) + "\", \"catalogue\": ";
    const std::string suffix = "}\n";
    file.WriteBin (prefix.data (), static_cast<USize> (prefix.size ()));
    file.WriteBin (catalogue.data (), static_cast<USize> (catalogue.size ()));
    file.WriteBin (suffix.data (), static_cast<USize> (suffix.size ()));
    file.Close ();
}

// The catalogue's format is described at the top of tools/generate_catalogue.py. Keys not known here are ignored,
// and a script without a slug or a version is left out.
static bool ParseCatalogue (const GS::ObjectState& os, std::vector<ScriptManager::Script>& result)
{
    GS::Array<GS::ObjectState> scriptsOS;
    if (!os.Get ("scripts", scriptsOS)) {
        return false;
    }

    result.clear ();
    for (const GS::ObjectState& scriptOS : scriptsOS) {
        ScriptManager::Script script;
        scriptOS.Get ("slug", script.slug);
        scriptOS.Get ("name", script.name);
        scriptOS.Get ("summary", script.summary);
        scriptOS.Get ("category", script.category);
        scriptOS.Get ("tags", script.tags);
        GS::ObjectState authorOS;
        if (scriptOS.Get ("author", authorOS)) {
            authorOS.Get ("name", script.authorName);
            authorOS.Get ("github", script.authorGithub);
        }
        scriptOS.Get ("license", script.license);
        scriptOS.Get ("entry", script.entry);
        scriptOS.Get ("changes", script.changes);
        scriptOS.Get ("screenshots", script.screenshots);

        GS::Array<GS::ObjectState> versionsOS;
        scriptOS.Get ("versions", versionsOS);
        for (const GS::ObjectState& versionOS : versionsOS) {
            ScriptManager::ScriptVersion version;
            versionOS.Get ("version", version.version);
            GS::Array<Int32> archicadVersions;
            versionOS.Get ("archicadVersions", archicadVersions);
            for (Int32 archicadVersion : archicadVersions) {
                version.archicadVersions.push_back (static_cast<int> (archicadVersion));
            }
            versionOS.Get ("minTapirVersion", version.minTapirVersion);
            versionOS.Get ("changelog", version.changelog);
            versionOS.Get ("commit", version.commit);
            versionOS.Get ("url", version.url);
            versionOS.Get ("sha256", version.sha256);
            versionOS.Get ("date", version.date);
            versionOS.Get ("time", version.time);
            if (!version.version.IsEmpty ()) {
                script.versions.push_back (version);
            }
        }

        if (script.slug.IsEmpty () || script.versions.empty ()) {
            continue;
        }
        if (script.name.IsEmpty ()) {
            script.name = script.slug;
        }
        // The "scripts" of the office policy's marketplace source (#3040): only the scripts it names are offered, and of a pinned one only
        // that version, so it is the one installed and the one an update leads to (FindUpdate).
        const OfficePolicy::Policy& policy = OfficePolicy::Current ();
        if (policy.hasAllowedScripts) {
            const OfficePolicy::AllowedScript* allowed = policy.FindAllowed (script.slug);
            if (allowed == nullptr) {
                continue;
            }
            if (!allowed->version.IsEmpty ()) {
                std::vector<ScriptManager::ScriptVersion> pinned;
                for (const ScriptManager::ScriptVersion& version : script.versions) {
                    if (version.version == allowed->version) {
                        pinned.push_back (version);
                    }
                }
                if (pinned.empty ()) {
                    continue;
                }
                script.versions = pinned;
            }
        }
        result.push_back (script);
    }
    return true;
}

// The slugs of the catalogue the main thread read last, with its address (#3040): the palette holds back the
// installed marketplace scripts an office catalogue does not list (ScriptManager::KnownCatalogueSlugs).
static GS::UniString            lastCatalogueUrl;
static std::vector<GS::UniString> lastCatalogueSlugs;
static bool                     hasLastCatalogue = false;

static void RememberCatalogue (const GS::UniString& url, const std::vector<ScriptManager::Script>& scripts)
{
    lastCatalogueUrl = url;
    lastCatalogueSlugs.clear ();
    for (const ScriptManager::Script& script : scripts) {
        lastCatalogueSlugs.push_back (script.slug);
    }
    hasLastCatalogue = true;
}

// The cached catalogue. With anyAddress false only when it was read from url (a cache of an older Tapir names no
// address): an office policy's catalogue (#3040) never falls back to another one, which may list other scripts.
static bool ReadCachedCatalogue (const GS::UniString& url, bool anyAddress, std::vector<ScriptManager::Script>& result, double& fetchedAt)
{
    std::vector<char> cached;
    GS::ObjectState cacheOS;
    GS::ObjectState cachedCatalogueOS;
    GS::UniString from;
    if (!MarketplaceInstalls::ReadFileBytes (GetCatalogueCacheLocation (), cached) ||
        !BytesToObjectState (cached, cacheOS) ||
        !cacheOS.Get ("catalogue", cachedCatalogueOS))
    {
        return false;
    }
    if (!anyAddress && (!cacheOS.Get ("from", from) || from != GS::UniString (CatalogueUrlKey (url).c_str ()))) {
        return false;
    }
    fetchedAt = 0.0;
    cacheOS.Get ("fetchedAt", fetchedAt);
    return ParseCatalogue (cachedCatalogueOS, result);
}

// "today 10:42", or the date and time for an earlier day.
static GS::UniString FormatCatalogueTime (std::time_t time)
{
    const std::tm* timeTm = std::localtime (&time);
    if (timeTm == nullptr) {
        return GS::EmptyUniString;
    }
    const std::tm timeParts = *timeTm;   // localtime returns the same buffer each time

    const std::time_t now = std::time (nullptr);
    const std::tm* nowTm = std::localtime (&now);
    char buffer[32] = {};
    if (nowTm != nullptr && nowTm->tm_year == timeParts.tm_year && nowTm->tm_yday == timeParts.tm_yday) {
        std::strftime (buffer, sizeof (buffer), "%H:%M", &timeParts);
        return GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TODAY), GS::UniString (buffer).ToPrintf ());
    }
    std::strftime (buffer, sizeof (buffer), "%Y-%m-%d %H:%M", &timeParts);
    return GS::UniString (buffer);
}

// "26–30" for consecutive versions, "25, 27–30" otherwise (#4426): the catalogue's versions (std::vector<int>) or a
// header's (GS::Array<Int32>).
template <typename Versions>
static GS::UniString JoinArchicadVersions (const Versions& versions)
{
    std::vector<int> sorted;
    for (const auto version : versions) {
        sorted.push_back (static_cast<int> (version));
    }
    std::sort (sorted.begin (), sorted.end ());
    sorted.erase (std::unique (sorted.begin (), sorted.end ()), sorted.end ());
    const GS::UniString enDash ("\xE2\x80\x93", CC_UTF8);
    GS::UniString text;
    for (size_t first = 0; first < sorted.size ();) {
        size_t last = first;
        while (last + 1 < sorted.size () && sorted[last + 1] == sorted[last] + 1) {
            ++last;
        }
        if (!text.IsEmpty ()) {
            text += ", ";
        }
        text += GS::UniString::Printf ("%d", sorted[first]);
        if (last > first) {
            text += enDash + GS::UniString::Printf ("%d", sorted[last]);
        }
        first = last + 1;
    }
    return text;
}

// The colours of the details (#4426): a link in Archicad's link colour, a requirement this machine does not meet in a
// warning colour, each readable in Archicad's dark mode too.
static Gfx::Color LinkTextColor ()
{
#ifdef ServerMainVers_2900
    return DG::ColorCatalog::GetColor (DG::ColorId::LinkColor);
#else
    return Gfx::Color (0, 102, 204);
#endif
}

static Gfx::Color WarningTextColor ()
{
#ifdef ServerMainVers_2900
    if (DG::IsDarkMode ()) {
        return Gfx::Color (255, 120, 80);
    }
#endif
    return Gfx::Color (200, 50, 0);
}

static void SetLinkStyle (DG::LeftText& text, bool isLink)
{
    if (isLink) {
        text.SetTextColor (LinkTextColor ());
        text.SetFontStyle (DG::Font::Underline);
    } else {
        text.ResetDefaultTextColor ();
        text.SetFontStyle (DG::Font::Plain);
    }
}

static void SetWarningStyle (DG::LeftText& text, bool isWarning)
{
    if (isWarning) {
        text.SetTextColor (WarningTextColor ());
    } else {
        text.ResetDefaultTextColor ();
    }
}

// The page of a licence: opensource.org's for an SPDX identifier (MIT: https://opensource.org/license/mit, Apache-2.0:
// .../apache-2-0); empty for any other licence text, which gets no link.
static GS::UniString GetLicenceUrl (const GS::UniString& license)
{
    const std::string id (license.ToCStr (CC_UTF8).Get ());
    if (id.empty () || id.size () > 64 || id.compare (0, 11, "LicenseRef-") == 0) {
        return GS::EmptyUniString;
    }
    std::string page;
    for (char c : id) {
        if (std::isalnum (static_cast<unsigned char> (c))) {
            page += static_cast<char> (std::tolower (static_cast<unsigned char> (c)));
        } else if (c == '.' || c == '-') {
            page += '-';
        } else {
            return GS::EmptyUniString;
        }
    }
    return GS::UniString (("https://opensource.org/license/" + page).c_str (), CC_UTF8);
}

// The badge of the catalogue's changes key, as the palette shows it; empty when the header has none.
static GS::UniString GetChangesBadge (const GS::UniString& changes)
{
    if (changes == "model") {
        return PaletteText (ID_PALETTE_STRINGS_BADGE_CHANGES_MODEL);
    }
    if (changes == "files") {
        return PaletteText (ID_PALETTE_STRINGS_BADGE_WRITES_FILES);
    }
    if (changes == "read-only") {
        return PaletteText (ID_PALETTE_STRINGS_BADGE_READ_ONLY);
    }
    return GS::EmptyUniString;
}

static bool WriteFileBytes (const IO::Location& location, const std::vector<char>& bytes)
{
    IO::File file (location, IO::File::OnNotFound::Create);
    if (file.GetStatus () != NoError || file.Open (IO::File::WriteEmptyMode) != NoError) {
        return false;
    }
    const bool ok = bytes.empty () || file.WriteBin (bytes.data (), static_cast<USize> (bytes.size ())) == NoError;
    return file.Close () == NoError && ok;
}

static GS::UniString LocationText (const IO::Location& location)
{
    return location.ToDisplayText ();
}

// Whether the script imports the helpers of the built-in scripts (see HelperFiles).
static bool ImportsHelpers (const std::vector<char>& code)
{
    const std::string text (code.begin (), code.end ());
    const char* const imports[] = { "import aclib", "from aclib", "import utilities", "from utilities" };
    for (const char* import : imports) {
        if (text.find (import) != std::string::npos) {
            return true;
        }
    }
    return false;
}

// Whether candidate is a newer version than installed, both written as N.N.N; false when either is not.
static bool IsNewerVersion (const GS::UniString& candidate, const GS::UniString& installed)
{
    std::vector<std::uint32_t> candidateParts;
    std::vector<std::uint32_t> installedParts;
    if (!ScriptRequirements::ParseVersion (candidate.ToCStr (CC_UTF8).Get (), candidateParts) ||
        !ScriptRequirements::ParseVersion (installed.ToCStr (CC_UTF8).Get (), installedParts))
    {
        return false;
    }
    return candidateParts > installedParts;
}

// Whether location is folder or anything inside it.
static bool IsInFolder (const IO::Location& location, const IO::Location& folder)
{
    IO::Location current = location;
    for (int depth = 0; depth < 256 && !current.IsEmpty (); ++depth) {
        if (current == folder) {
            return true;
        }
        if (current.DeleteLastLocalName () != NoError) {
            break;
        }
    }
    return false;
}

// The Tapir Palette's shortcut slots that point at target (inFolder: at a file in the folder target) are set to
// newLocation, or cleared when it is empty: on Update they follow the script to its new version's folder, on Uninstall
// and Delete they are cleared. Returns the slots changed with what they pointed at, for Undo.
static std::vector<std::pair<short, IO::Location>> ReplaceShortcutSlots (const IO::Location& target, bool inFolder, const IO::Location& newLocation)
{
    std::vector<std::pair<short, IO::Location>> changed;
    if (!TapirPalette::HasInstance ()) {
        return changed;
    }
    TapirPalette& palette = TapirPalette::Instance ();
    for (short slot = 0; slot < TapirPalette::ScriptShortcutSlotCount; ++slot) {
        const IO::Location assigned = palette.GetShortcutSlot (slot);
        if (!assigned.IsEmpty () && (inFolder ? IsInFolder (assigned, target) : assigned == target)) {
            changed.emplace_back (slot, assigned);
            palette.SetShortcutSlot (slot, newLocation);
        }
    }
    return changed;
}

static void ReplaceShortcutSlotsIn (const IO::Location& folder, const IO::Location& newLocation)
{
    ReplaceShortcutSlots (folder, true, newLocation);
}

// text as a JavaScript string literal that is safe inside an HTML <script> element: besides the quote, the backslash
// and the control characters, <, > and & are escaped (so the text can never close the element) and so are U+2028
// and U+2029 (line terminators in older JavaScript).
static std::string ToJavaScriptString (const GS::UniString& text)
{
    const std::string utf8 = text.ToCStr (CC_UTF8).Get ();
    std::string result = "\"";
    for (size_t i = 0; i < utf8.size (); ++i) {
        const unsigned char c = static_cast<unsigned char> (utf8[i]);
        if (c == 0xE2 && i + 2 < utf8.size () && static_cast<unsigned char> (utf8[i + 1]) == 0x80 &&
            (static_cast<unsigned char> (utf8[i + 2]) == 0xA8 || static_cast<unsigned char> (utf8[i + 2]) == 0xA9))
        {
            result += (static_cast<unsigned char> (utf8[i + 2]) == 0xA8) ? "\\u2028" : "\\u2029";
            i += 2;
        } else if (c == '"' || c == '\\') {
            result += '\\';
            result += static_cast<char> (c);
        } else if (c < 0x20 || c == '<' || c == '>' || c == '&') {
            char escaped[8] = {};
            std::snprintf (escaped, sizeof (escaped), "\\u%04x", static_cast<unsigned int> (c));
            result += escaped;
        } else {
            result += static_cast<char> (c);
        }
    }
    result += "\"";
    return result;
}

// The folder of a version's entry file on the web: its url up to the last slash, which tools/generate_catalogue.py
// writes as https://cdn.jsdelivr.net/gh/<repo>@<commit>/marketplace/<slug>/<entry> (on raw.githubusercontent.com
// before). The README.md and the screenshots/ of the script are in the same folder at the same commit (and on the
// other host, MirrorUrl). Empty when the url is not https.
static GS::UniString GetVersionWebFolder (const ScriptManager::ScriptVersion& version)
{
    if (!version.url.BeginsWith (GS::UniString ("https://"))) {
        return GS::EmptyUniString;
    }
    const UIndex lastSlash = version.url.FindLast (GS::UniChar ('/'));
    if (lastSlash == MaxUIndex || lastSlash < 8) {
        return GS::EmptyUniString;
    }
    return GS::UniString (version.url.GetSubstring (0, lastSlash));
}

// The page of the README browser: the README, formatted, then the screenshots. The page fetches them itself, so the
// window never waits for them. The README is not shown as it is written (a heading's #, the lines broken where the
// file breaks them, the | of a table): ReadmeRenderer turns its headings, paragraphs, lists, tables and code into
// elements, and leaves out its first heading, the name the window already shows above it, and its images, as the
// screenshots follow it. Every text from the catalogue and the README reaches the page as an escaped string and is
// shown with textContent or as an image address, never as HTML; a link shows its text only.
// A script on disk's README (#4424) shows its own images where they are written: readmeImages holds them, read from
// disk by the add-on as data: addresses, keyed by the text between the parentheses of ![...](...). It is null for a
// marketplace README, whose images are left out.
static const char* const ReadmeRenderer = R"JS(
var readmeImages = null;
function imageSource (token) {
  if (readmeImages === null) {
    return null;
  }
  var key = token.substring (token.indexOf ('](') + 2, token.length - 1);
  return Object.prototype.hasOwnProperty.call (readmeImages, key) ? readmeImages[key] : null;
}
function addImage (parent, token) {
  var source = imageSource (token);
  if (source === null) {
    return;
  }
  var image = document.createElement ('img');
  image.alt = token.substring (2, token.indexOf (']('));
  image.src = source;
  parent.appendChild (image);
}
function addInline (parent, text) {
  var pattern = readmeImages !== null ?
    /!\[[^\]]*\]\([^)]*\)|\*\*[^*]+\*\*|\*[^*\s][^*]*\*|`[^`]+`|\[[^\]]+\]\([^)]*\)/g :
    /\*\*[^*]+\*\*|\*[^*\s][^*]*\*|`[^`]+`|\[[^\]]+\]\([^)]*\)/g;
  var last = 0;
  var match;
  while ((match = pattern.exec (text)) !== null) {
    if (match.index > last) {
      parent.appendChild (document.createTextNode (text.substring (last, match.index)));
    }
    var token = match[0];
    var element;
    if (token.charAt (0) === '!') {
      addImage (parent, token);
      last = pattern.lastIndex;
      continue;
    } else if (token.charAt (0) === '[') {
      element = document.createElement ('span');
      addInline (element, token.substring (1, token.indexOf ('](')));
    } else if (token.charAt (0) === '`') {
      element = document.createElement ('code');
      element.textContent = token.substring (1, token.length - 1);
    } else if (token.charAt (1) === '*') {
      element = document.createElement ('strong');
      addInline (element, token.substring (2, token.length - 2));
    } else {
      element = document.createElement ('em');
      addInline (element, token.substring (1, token.length - 1));
    }
    parent.appendChild (element);
    last = pattern.lastIndex;
  }
  if (last < text.length) {
    parent.appendChild (document.createTextNode (text.substring (last)));
  }
}
function setText (block, line) {
  block.text = block.text === '' ? line : block.text + ' ' + line;
  while (block.element.firstChild !== null) {
    block.element.removeChild (block.element.firstChild);
  }
  addInline (block.element, block.text);
}
function tableCells (line) {
  var cells = line.trim ().replace (/^\|/, '').replace (/\|$/, '').split ('|');
  for (var i = 0; i < cells.length; ++i) {
    cells[i] = cells[i].trim ();
  }
  return cells;
}
function renderReadme (target, markdown) {
  var lines = markdown.replace (/\r\n?/g, '\n').split ('\n');
  var paragraph = null;
  var lists = [];
  var table = null;
  var code = null;
  var closeBlocks = function () { paragraph = null; lists = []; table = null; };
  for (var i = 0; i < lines.length; ++i) {
    var line = lines[i];
    if (code !== null) {
      if (/^\s*```/.test (line)) {
        code = null;
      } else {
        code.textContent += line + '\n';
      }
      continue;
    }
    if (/^\s*```/.test (line)) {
      closeBlocks ();
      code = document.createElement ('pre');
      target.appendChild (code);
      continue;
    }
    if (/^\s*$/.test (line)) {
      closeBlocks ();
      continue;
    }
    var heading = /^\s*(#{1,6})\s+(.*?)\s*#*\s*$/.exec (line);
    if (heading !== null) {
      closeBlocks ();
      if (heading[1].length === 1 && target.childNodes.length === 0) {
        continue;
      }
      var headingElement = document.createElement (heading[1].length <= 2 ? 'h3' : 'h4');
      addInline (headingElement, heading[2]);
      target.appendChild (headingElement);
      continue;
    }
    if (/^\s*(!\[[^\]]*\]\([^)]*\)\s*)+$/.test (line)) {
      if (readmeImages !== null) {
        closeBlocks ();
        var images = line.match (/!\[[^\]]*\]\([^)]*\)/g);
        for (var m = 0; m < images.length; ++m) {
          addImage (target, images[m]);
        }
      }
      continue;
    }
    if (/^\s*\|/.test (line)) {
      paragraph = null;
      lists = [];
      if (/^\s*\|[\s:|-]+\|?\s*$/.test (line)) {
        continue;
      }
      var cells = tableCells (line);
      var row = document.createElement ('tr');
      for (var c = 0; c < cells.length; ++c) {
        var cell = document.createElement (table === null ? 'th' : 'td');
        addInline (cell, cells[c]);
        row.appendChild (cell);
      }
      if (table === null) {
        table = document.createElement ('table');
        target.appendChild (table);
      }
      table.appendChild (row);
      continue;
    }
    var item = /^(\s*)([-*+]|\d+[.)])\s+(.*)$/.exec (line);
    if (item !== null) {
      paragraph = null;
      table = null;
      var indent = item[1].length;
      var ordered = /\d/.test (item[2]);
      while (lists.length > 0 && indent < lists[lists.length - 1].indent) {
        lists.pop ();
      }
      var top = lists.length > 0 ? lists[lists.length - 1] : null;
      if (top === null || indent > top.indent || top.ordered !== ordered) {
        if (top !== null && indent === top.indent) {
          lists.pop ();
        }
        var list = document.createElement (ordered ? 'ol' : 'ul');
        var parent = (top !== null && indent > top.indent && top.last !== null) ? top.last : target;
        parent.appendChild (list);
        top = { element: list, indent: indent, ordered: ordered, last: null };
        lists.push (top);
      }
      var listItem = document.createElement ('li');
      top.element.appendChild (listItem);
      top.last = listItem;
      top.lastText = { element: listItem, text: '' };
      setText (top.lastText, item[3]);
      continue;
    }
    if (lists.length > 0 && lists[lists.length - 1].last !== null) {
      setText (lists[lists.length - 1].lastText, line.trim ());
      continue;
    }
    table = null;
    if (paragraph === null) {
      paragraph = { element: document.createElement (/^\s*>/.test (line) ? 'blockquote' : 'p'), text: '' };
      target.appendChild (paragraph.element);
    }
    setText (paragraph, line.replace (/^\s*>\s?/, '').trim ());
  }
}
)JS";

// The start of a README page, up to its body: the styles of the formatted README. Images are scaled to the details'
// width, so a large one never makes the page scroll sideways.
static const char* const ReadmePageHead =
    "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><style>"
    "html,body{margin:0;padding:0;background:#fff;color:#263238;}"
    "body{font:12px/1.45 -apple-system,'Segoe UI',Helvetica,Arial,sans-serif;padding:6px 8px;}"
    "p,blockquote{margin:0 0 8px 0;}"
    "blockquote{padding-left:8px;border-left:3px solid #cfd8dc;color:#546e7a;}"
    "h3{margin:12px 0 4px 0;font-size:13px;}"
    "h4{margin:10px 0 4px 0;font-size:12px;}"
    "ul,ol{margin:0 0 8px 0;padding-left:18px;}"
    "li ul,li ol{margin:2px 0 0 0;}"
    "li{margin:0 0 2px 0;}"
    "code{font:11px Consolas,Menlo,monospace;background:#eceff1;padding:0 2px;border-radius:2px;}"
    "pre{white-space:pre-wrap;word-wrap:break-word;font:11px Consolas,Menlo,monospace;background:#eceff1;padding:6px;margin:0 0 8px 0;}"
    "table{border-collapse:collapse;margin:0 0 8px 0;}"
    "th,td{border:1px solid #cfd8dc;padding:2px 4px;text-align:left;vertical-align:top;}"
    "th{background:#eceff1;}"
    "#readme{word-wrap:break-word;}"
    "img{display:block;max-width:100%;height:auto;margin:0 0 8px 0;border:1px solid #cfd8dc;}"
    "</style></head>";

static GS::UniString BuildReadmePage (const GS::UniString& folder, const GS::Array<GS::UniString>& screenshots)
{
    // The same folder on the other host (MirrorUrl, which needs a file's address), where the page reads the README and
    // each screenshot from when the first host fails (#4054). Empty when there is none.
    const GS::UniString readmeName ("/README.md");
    const GS::UniString mirrorReadme = MirrorUrl (folder + readmeName);
    const GS::UniString mirrorFolder = mirrorReadme.IsEmpty () ? GS::EmptyUniString :
        GS::UniString (mirrorReadme.GetSubstring (0, mirrorReadme.GetLength () - readmeName.GetLength ()));

    std::string shots = "[";
    for (UIndex i = 0; i < screenshots.GetSize (); ++i) {
        if (i > 0) {
            shots += ",";
        }
        shots += ToJavaScriptString (screenshots[i]);
    }
    shots += "]";

    std::string page =
        std::string (ReadmePageHead) +
        "<body><div id=\"readme\"></div><div id=\"shots\"></div><script>"
        + std::string (ReadmeRenderer) +
        "(function () {"
        "var folder = " + ToJavaScriptString (folder) + ";"
        "var mirror = " + ToJavaScriptString (mirrorFolder) + ";"
        "var screenshots = " + shots + ";"
        "var readme = document.getElementById ('readme');"
        "readme.textContent = " + ToJavaScriptString (ManagerText (ID_SCRIPT_MANAGER_STRINGS_README_LOADING)) + ";"
        "var failed = " + ToJavaScriptString (ManagerText (ID_SCRIPT_MANAGER_STRINGS_README_FAILED)) + ";"
        "var load = function (base, next) {"
        "  var request = new XMLHttpRequest ();"
        "  var fail = function () { if (next !== '') { load (next, ''); } else { readme.textContent = failed; } };"
        "  request.onload = function () {"
        "    if (request.status !== 200) { fail (); return; }"
        "    readme.textContent = '';"
        "    try { renderReadme (readme, request.responseText); } catch (error) { readme.textContent = request.responseText; }"
        "  };"
        "  request.onerror = fail;"
        "  request.open ('GET', base + '/README.md');"
        "  request.send ();"
        "};"
        "load (folder, mirror);"
        "var shotsElement = document.getElementById ('shots');"
        "if (screenshots.length > 0) {"
        "  var heading = document.createElement ('h4');"
        "  heading.textContent = " + ToJavaScriptString (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SCREENSHOTS)) + ";"
        "  shotsElement.appendChild (heading);"
        "}"
        "for (var i = 0; i < screenshots.length; ++i) {"
        "  var image = document.createElement ('img');"
        "  image.alt = screenshots[i];"
        "  image.onerror = function () {"
        "    var fallback = this.getAttribute ('data-mirror');"
        "    if (fallback !== null && fallback !== '') { this.setAttribute ('data-mirror', ''); this.src = fallback; }"
        "  };"
        "  if (mirror !== '') { image.setAttribute ('data-mirror', mirror + '/screenshots/' + encodeURIComponent (screenshots[i])); }"
        "  image.src = folder + '/screenshots/' + encodeURIComponent (screenshots[i]);"
        "  shotsElement.appendChild (image);"
        "}"
        "}) ();</script></body></html>";
    return GS::UniString (page.c_str (), CC_UTF8);
}

// The image file that a README's ![...](<path>) names, relative to the README's folder (#4424): the path up to a
// title, without <>, with %XX decoded, and its type from its extension. False for an address (http:, data:, a drive
// letter), an absolute path or a file that is not an image.
static bool ResolveReadmeImage (const IO::Location& readmeFolder, const std::string& raw, IO::Location& image, std::string& mimeType)
{
    std::string path = raw;
    const size_t first = path.find_first_not_of (" \t");
    if (first == std::string::npos) {
        return false;
    }
    path.erase (0, first);
    if (path[0] == '<') {
        const size_t close = path.find ('>');
        if (close == std::string::npos) {
            return false;
        }
        path = path.substr (1, close - 1);
    } else {
        const size_t space = path.find_first_of (" \t");
        if (space != std::string::npos) {
            path.erase (space);
        }
    }
    if (path.empty () || path.find (':') != std::string::npos || path[0] == '/' || path[0] == '\\') {
        return false;
    }
    std::string decoded;
    for (size_t i = 0; i < path.size (); ++i) {
        if (path[i] == '%' && i + 2 < path.size () && std::isxdigit (static_cast<unsigned char> (path[i + 1])) &&
            std::isxdigit (static_cast<unsigned char> (path[i + 2])))
        {
            decoded += static_cast<char> (std::strtol (path.substr (i + 1, 2).c_str (), nullptr, 16));
            i += 2;
        } else {
            decoded += path[i];
        }
    }

    const size_t dot = decoded.find_last_of ('.');
    std::string extension = dot == std::string::npos ? std::string () : decoded.substr (dot + 1);
    std::transform (extension.begin (), extension.end (), extension.begin (), [] (unsigned char c) { return static_cast<char> (std::tolower (c)); });
    static const std::pair<const char*, const char*> ImageTypes[] = {
        { "png", "image/png" }, { "jpg", "image/jpeg" }, { "jpeg", "image/jpeg" }, { "gif", "image/gif" },
        { "webp", "image/webp" }, { "bmp", "image/bmp" }, { "svg", "image/svg+xml" }
    };
    mimeType.clear ();
    for (const auto& imageType : ImageTypes) {
        if (extension == imageType.first) {
            mimeType = imageType.second;
        }
    }
    if (mimeType.empty ()) {
        return false;
    }

    image = readmeFolder;
    size_t start = 0;
    while (start <= decoded.size ()) {
        size_t end = decoded.find_first_of ("/\\", start);
        if (end == std::string::npos) {
            end = decoded.size ();
        }
        const std::string part = decoded.substr (start, end - start);
        start = end + 1;
        if (part.empty () || part == ".") {
            continue;
        }
        if (part == "..") {
            if (image.DeleteLastLocalName () != NoError) {
                return false;
            }
            continue;
        }
        if (image.AppendToLocal (IO::Name (GS::UniString (part.c_str (), CC_UTF8))) != NoError) {
            return false;
        }
    }
    return true;
}

// The page of the README of a script on disk (#4424): <script name>.md next to the script, formatted by the same
// ReadmeRenderer as a marketplace README, with its own images where they are written. The images are read from disk
// here, each once, and handed to the page as data: addresses, so the page reads nothing itself; an image that is
// missing or cannot be read is left out. There is no limit on their number or size, as nothing is downloaded.
static GS::UniString BuildLocalReadmePage (const IO::Location& readmeLocation, const std::vector<char>& markdownBytes)
{
    size_t skip = 0;
    if (markdownBytes.size () >= 3 && static_cast<unsigned char> (markdownBytes[0]) == 0xEF &&
        static_cast<unsigned char> (markdownBytes[1]) == 0xBB && static_cast<unsigned char> (markdownBytes[2]) == 0xBF)
    {
        skip = 3;   // the byte order mark some editors write
    }
    const std::string markdown (markdownBytes.begin () + skip, markdownBytes.end ());
    IO::Location readmeFolder = readmeLocation;
    readmeFolder.DeleteLastLocalName ();

    // Every ![...](...) of the text, as ReadmeRenderer finds them: the key is the text between the parentheses.
    std::vector<std::string> keys;
    std::string images = "[";
    size_t position = 0;
    while ((position = markdown.find ("![", position)) != std::string::npos) {
        const size_t altEnd = markdown.find (']', position + 2);
        if (altEnd == std::string::npos) {
            break;
        }
        if (altEnd + 1 >= markdown.size () || markdown[altEnd + 1] != '(' || markdown.find ('\n', position) < altEnd) {
            position += 2;
            continue;
        }
        const size_t close = markdown.find (')', altEnd + 2);
        if (close == std::string::npos) {
            break;
        }
        const std::string key = markdown.substr (altEnd + 2, close - altEnd - 2);
        position = close + 1;
        if (std::find (keys.begin (), keys.end (), key) != keys.end ()) {
            continue;
        }
        keys.push_back (key);
        IO::Location imageLocation;
        std::string mimeType;
        std::vector<char> imageBytes;
        if (!ResolveReadmeImage (readmeFolder, key, imageLocation, mimeType) || !MarketplaceInstalls::ReadFileBytes (imageLocation, imageBytes)) {
            continue;
        }
        // Encode breaks its text into lines; a line break inside the quoted JS string would stop the whole page script.
        std::string base64 (Base64Converter::Encode (imageBytes.data (), static_cast<GS::USize> (imageBytes.size ())).ToCStr (CC_UTF8).Get ());
        base64.erase (std::remove_if (base64.begin (), base64.end (), [] (char c) {
            return c == '\n' || c == '\r' || c == ' ' || c == '\t';
        }), base64.end ());
        if (images.size () > 1) {
            images += ",";
        }
        images += "[" + ToJavaScriptString (GS::UniString (key.c_str (), CC_UTF8)) + ",\"data:" + mimeType + ";base64," +
            base64 + "\"]";
    }
    images += "]";

    std::string page =
        std::string (ReadmePageHead) +
        "<body><div id=\"readme\"></div><script>"
        + std::string (ReadmeRenderer) +
        "(function () {"
        "var pairs = " + images + ";"
        "readmeImages = Object.create (null);"
        "for (var i = 0; i < pairs.length; ++i) { readmeImages[pairs[i][0]] = pairs[i][1]; }"
        "var markdown = " + ToJavaScriptString (GS::UniString (markdown.c_str (), CC_UTF8)) + ";"
        "var readme = document.getElementById ('readme');"
        "try { renderReadme (readme, markdown); } catch (error) { readme.textContent = markdown; }"
        "}) ();</script></body></html>";
    return GS::UniString (page.c_str (), CC_UTF8);
}

// Who is allowed once for all their scripts: the GitHub login when the listing has one, else the name.
static GS::UniString AuthorKey (const ScriptManager::Script& script)
{
    if (!script.authorGithub.IsEmpty ()) {
        return "github:" + ToLowerCased (script.authorGithub);
    }
    return "name:" + script.authorName;
}

// The codes of the filters, the items of the filter list and its pop-up. The sources of Installed and the categories
// of both tabs are numbered from their first code. Each group of filters starts with its own All row (#4429): All
// sources, All categories and All statuses, which clears the filters of its group.
static constexpr DGUserData FilterUpdates = 2;
static constexpr DGUserData FilterHidden = 3;
static constexpr DGUserData FilterNew = 4;
static constexpr DGUserData FilterNotInstalled = 5;
static constexpr DGUserData FilterFavourites = 6;
static constexpr DGUserData FilterWasBuiltIn = 7;
static constexpr DGUserData FilterAllSources = 8;
static constexpr DGUserData FilterAllCategories = 9;
static constexpr DGUserData FilterAllStatuses = 10;
static constexpr DGUserData FilterSourceFirst = 100;
static constexpr DGUserData FilterCategoryFirst = 1000;

// The marketplace scripts that every palette listed as built-in scripts until Tapir 2.1.0: builtin-scripts/ held them
// from 5 November to 3 December 2026, when it went back to the hand-picked ones and these stayed in marketplace/ only.
// Who updates from 2.1.0 or older finds them with Marketplace's filter of this name and installs the ones they used
// (#4157: they were taken for lost). The list is closed; the filter can go once nobody updates from such a version.
static const char* const WasBuiltInSlugs[] = {
    "building-material-property-audit",
    "bulk-view-renamer",
    "classification-overview",
    "copy-settings-to-selection",
    "distribution-board-schedule",
    "door-window-numbering-by-zone",
    "drawing-status-report",
    "electrical-plumbing-check",
    "material-take-off",
    "missing-library-parts",
    "object-counter",
    "place-symbols-in-rooms",
    "property-value-exporter",
    "room-finishes-schedule",
    "run-lengths",
    "sheet-index-export",
    "story-setup",
    "text-find-replace",
    "wall-clearance",
    "zone-area-check"
};

static bool WasBuiltIn (const GS::UniString& slug)
{
    for (const char* wasBuiltIn : WasBuiltInSlugs) {
        if (slug == wasBuiltIn) {
            return true;
        }
    }
    return false;
}

// A script that came out in the last days is New on Marketplace.
static constexpr int NewScriptDays = 30;

// The file name without ".py".
static GS::UniString StemOf (const GS::UniString& fileName)
{
    if (ToLowerCased (fileName).EndsWith (GS::UniString (".py"))) {
        return GS::UniString (fileName.GetSubstring (0, fileName.GetLength () - 3));
    }
    return fileName;
}

// A location in folder that nothing has yet: stem + extension, else stem_2 + extension, stem_3 + extension, ...
static IO::Location UniqueLocation (const IO::Location& folder, const GS::UniString& stem, const GS::UniString& extension)
{
    for (int number = 1; number < 1000; ++number) {
        const GS::UniString name = (number == 1) ? stem + extension : GS::UniString::Printf ("%T_%d", stem.ToPrintf (), number) + extension;
        const IO::Location location (folder, IO::Name (name));
        bool exists = false;
        if (IO::fileSystem.Contains (location, &exists) != NoError || !exists) {
            return location;
        }
    }
    return IO::Location (folder, IO::Name (stem + extension));
}

// The file name of a new script: the letters and digits of its name, each word starting with a capital, as the
// tutorial's CountWalls.py.
static GS::UniString ScriptFileName (const GS::UniString& name)
{
    const std::string text (name.ToCStr (CC_UTF8).Get ());
    std::string result;
    bool startsWord = true;
    for (const char c : text) {
        const unsigned char u = static_cast<unsigned char> (c);
        if (u < 0x80 && std::isalnum (u)) {
            result += startsWord ? static_cast<char> (std::toupper (u)) : c;
            startsWord = false;
        } else {
            startsWord = true;
        }
    }
    if (result.empty ()) {
        result = "NewScript";
    } else if (std::isdigit (static_cast<unsigned char> (result[0]))) {
        result = "Script" + result;
    }
    result += ".py";
    return GS::UniString (result.c_str (), CC_UTF8);
}

// The script New script writes: the Count Walls script of the website's first tutorial (docs/tutorials/first-python-
// script/), a multiconn_archicad script, with the name given as its title.
static std::string NewScriptText (const GS::UniString& title)
{
    std::string name (title.ToCStr (CC_UTF8).Get ());
    name.erase (std::remove_if (name.begin (), name.end (), [] (char c) { return c == '"' || c == '\\' || c == '\r' || c == '\n'; }), name.end ());
    return
        "# For uv, which runs the script: the Python version and the package it needs.\n"
        "# /// script\n"
        "# requires-python = \">=3.12,<3.15\"\n"
        "# dependencies = [\"multiconn_archicad\"]\n"
        "# ///\n"
        "\n"
        "# For the Tapir palette: this script only reads the project, it changes nothing.\n"
        "# /// tapir\n"
        "# changes = \"read-only\"\n"
        "# ///\n"
        "\n"
        "# The script's name and what it does, which Tapir shows for it.\n"
        "\"\"\"\n" + name + "\n"
        "\n"
        "Prints how many walls the project has.\n"
        "\"\"\"\n"
        "\n"
        "# Load the two parts of multiconn_archicad this script uses.\n"
        "from multiconn_archicad import UnifiedApi\n"
        "from multiconn_archicad.models.official.types import ElementType\n"
        "\n"
        "# Connect to Archicad: the one whose Tapir palette started the script.\n"
        "api = UnifiedApi()\n"
        "\n"
        "# Ask Archicad for every wall. The answer is a list with one item per wall.\n"
        "walls = api.official.element_listing.get_elements_by_type(ElementType.WALL)\n"
        "\n"
        "# Count the items in the list and print the number, for Archicad to show.\n"
        "print(f\"{len(walls)} walls in the project.\")\n";
}

// owner, name and the folder in it of a GitHub repository's address: https://github.com/<owner>/<name>, optionally
// followed by /tree/<branch>/<folder> (the branch is not kept: the palette reads main), or just <owner>/<name>.
bool ParseRepositoryAddress (const GS::UniString& address, GS::UniString& owner, GS::UniString& name, GS::UniString& folder)
{
    std::string text (address.ToCStr (CC_UTF8).Get ());
    for (const char* prefix : { "https://", "http://", "www.", "github.com/" }) {
        if (text.compare (0, std::strlen (prefix), prefix) == 0) {
            text.erase (0, std::strlen (prefix));
        }
    }
    const size_t end = text.find_first_of ("?#");
    if (end != std::string::npos) {
        text.erase (end);
    }
    std::vector<std::string> parts;
    size_t start = 0;
    while (start <= text.size ()) {
        const size_t slash = text.find ('/', start);
        const std::string part = text.substr (start, slash == std::string::npos ? std::string::npos : slash - start);
        if (!part.empty ()) {
            parts.push_back (part);
        }
        if (slash == std::string::npos) {
            break;
        }
        start = slash + 1;
    }
    if (parts.size () < 2) {
        return false;
    }
    if (parts[1].size () > 4 && parts[1].compare (parts[1].size () - 4, 4, ".git") == 0) {
        parts[1].erase (parts[1].size () - 4);
    }
    for (size_t i = 0; i < 2; ++i) {
        if (parts[i].empty ()) {
            return false;
        }
        for (const char c : parts[i]) {
            const unsigned char u = static_cast<unsigned char> (c);
            if (u >= 0x80 || !(std::isalnum (u) || c == '-' || c == '_' || c == '.')) {
                return false;
            }
        }
    }
    std::string folderText;
    if (parts.size () >= 4 && (parts[2] == "tree" || parts[2] == "blob")) {
        for (size_t i = 4; i < parts.size (); ++i) {
            folderText += (folderText.empty () ? "" : "/") + parts[i];
        }
    } else if (parts.size () > 2) {
        return false;
    }
    owner = GS::UniString (parts[0].c_str (), CC_UTF8);
    name = GS::UniString (parts[1].c_str (), CC_UTF8);
    folder = GS::UniString (folderText.c_str (), CC_UTF8);
    return true;
}

// The list of config.json under key, added when it has none.
static JSON::ArrayValueRef GetConfigList (JSON::ObjectValue& config, const char* key)
{
    JSON::ArrayValueRef list;
    if (!config.GetOptionalMember (key, list) || list == nullptr) {
        config.Remove (key);
        list = JSON::ArrayValueRef (new JSON::ArrayValue ());
        config.AddValue (key, list);
    }
    return list;
}

// Shows a menu at the mouse and returns the command chosen, 0 when none was. An item with the command 0 is a separator.
static ULong ShowMenuAtMouse (const std::vector<std::pair<ULong, GS::UniString>>& items)
{
    DG::Menu menu ("-");
    DG::CommandTable commandTable;
    for (const auto& item : items) {
        if (item.first == 0) {
            menu.AddMenuItem (DG::MenuSeparatorItem ());
            continue;
        }
        const DG::Command command (item.first, TapirDeveloperId, TapirLocalId);
        commandTable.Add (command, new DG::CommandDescriptor (command, item.second));
        menu.AddMenuItem (DG::MenuSimpleItem (command));
    }

    ULong chosenCommand = 0;
    {
        DG::ContextMenu contextMenu ("-", &menu);
        contextMenu.SetEnabledCommands (commandTable);
        DG::MousePosData mousePos;
        mousePos.Retrieve ();
        DG::CommandEvent* commandEvent = contextMenu.Display (mousePos.GetMouseOffsetInNativeUnits ());
        if (commandEvent != nullptr) {
            chosenCommand = commandEvent->GetCommand ().GetCommandId ();
            delete commandEvent;
        }
    }
    for (auto it = commandTable.EnumerateValues (); it != nullptr; ++it) {
        delete *it;
    }
    return chosenCommand;
}

// The Script Manager's question for a text: the name of a new script, the address of a repository.
class ScriptManagerInputDialog final : public DG::ModalDialog,
    public DG::ButtonItemObserver,
    public DG::TextEditBaseObserver
{
public:
    ScriptManagerInputDialog (const GS::UniString& title, const GS::UniString& prompt, const GS::UniString& initial = GS::EmptyUniString,
                              bool emptyAllowed = false)
        : DG::ModalDialog (ACAPI_GetOwnResModule (), ID_SCRIPT_MANAGER_INPUT_DIALOG, ACAPI_GetOwnResModule ())
        , allowsEmpty (emptyAllowed)
        , okButton (GetReference (), ID_SCRIPT_MANAGER_INPUT_OK)
        , cancelButton (GetReference (), ID_SCRIPT_MANAGER_INPUT_CANCEL)
        , promptText (GetReference (), ID_SCRIPT_MANAGER_INPUT_PROMPT)
        , inputEdit (GetReference (), ID_SCRIPT_MANAGER_INPUT_EDIT)
    {
        SetTitle (title);
        promptText.SetText (prompt);
        inputEdit.SetText (initial);
        inputEdit.SetSelection (DG::CharRange (0, static_cast<Int32> (initial.GetLength ())));   // all of it (SelectAll is AC26+)
        okButton.SetStatus (allowsEmpty || !GetInput ().IsEmpty ());
        okButton.Attach (*this);
        cancelButton.Attach (*this);
        inputEdit.Attach (*this);
    }

    virtual ~ScriptManagerInputDialog ()
    {
        okButton.Detach (*this);
        cancelButton.Detach (*this);
        inputEdit.Detach (*this);
    }

    GS::UniString GetInput () const
    {
        GS::UniString text = inputEdit.GetText ();
        text.Trim ();
        return text;
    }

private:
    virtual void ButtonClicked (const DG::ButtonClickEvent& ev) override
    {
        if (ev.GetSource () == &okButton) {
            PostCloseRequest (DG::ModalDialog::Accept);
        } else if (ev.GetSource () == &cancelButton) {
            PostCloseRequest (DG::ModalDialog::Cancel);
        }
    }

    virtual void TextEditChanged (const DG::TextEditChangeEvent&) override
    {
        okButton.SetStatus (allowsEmpty || !GetInput ().IsEmpty ());
    }

    bool         allowsEmpty = false;
    DG::Button   okButton;
    DG::Button   cancelButton;
    DG::LeftText promptText;
    DG::TextEdit inputEdit;
};

bool AskForText (const GS::UniString& title, const GS::UniString& prompt, GS::UniString& text)
{
    ScriptManagerInputDialog dialog (title, prompt);
    if (!dialog.Invoke ()) {
        return false;
    }
    text = dialog.GetInput ();
    return !text.IsEmpty ();
}

// A name to change, shown selected (Tapir > Settings... > Rename...); OK with an empty field gives the default name back
bool AskForName (const GS::UniString& title, const GS::UniString& prompt, const GS::UniString& initial, GS::UniString& name)
{
    ScriptManagerInputDialog dialog (title, prompt, initial, true);
    if (!dialog.Invoke ()) {
        return false;
    }
    name = dialog.GetInput ();   // trimmed
    return true;
}

ScriptManager::ScriptManager ()
    : DG::Palette (ACAPI_GetOwnResModule (), ID_SCRIPT_MANAGER, ACAPI_GetOwnResModule (), paletteGuid)
    , searchEdit (GetReference (), ID_SCRIPT_MANAGER_SEARCH)
    , searchLabel (GetReference (), ID_SCRIPT_MANAGER_SEARCH_LABEL)
    , availableTab (GetReference (), ID_SCRIPT_MANAGER_AVAILABLE_TAB)
    , copyButton (GetReference (), ID_SCRIPT_MANAGER_COPY)
    , keepCheckBox (GetReference (), ID_SCRIPT_MANAGER_KEEP)
    , catalogueTimeText (GetReference (), ID_SCRIPT_MANAGER_CATALOGUE_TIME)
    , refreshButton (GetReference (), ID_SCRIPT_MANAGER_REFRESH)
    , categoryList (GetReference (), ID_SCRIPT_MANAGER_CATEGORIES)
    , fitsCheckBox (GetReference (), ID_SCRIPT_MANAGER_FITS)
    , scriptList (GetReference (), ID_SCRIPT_MANAGER_SCRIPTS)
    , nameText (GetReference (), ID_SCRIPT_MANAGER_NAME)
    , bylineText (GetReference (), ID_SCRIPT_MANAGER_BYLINE)
    , summaryText (GetReference (), ID_SCRIPT_MANAGER_SUMMARY)
    , changesLabel (GetReference (), ID_SCRIPT_MANAGER_CHANGES_LABEL)
    , changesValue (GetReference (), ID_SCRIPT_MANAGER_CHANGES_VALUE)
    , archicadLabel (GetReference (), ID_SCRIPT_MANAGER_ARCHICAD_LABEL)
    , archicadValue (GetReference (), ID_SCRIPT_MANAGER_ARCHICAD_VALUE)
    , tapirLabel (GetReference (), ID_SCRIPT_MANAGER_TAPIR_LABEL)
    , tapirValue (GetReference (), ID_SCRIPT_MANAGER_TAPIR_VALUE)
    , licenceLabel (GetReference (), ID_SCRIPT_MANAGER_LICENCE_LABEL)
    , licenceValue (GetReference (), ID_SCRIPT_MANAGER_LICENCE_VALUE)
    , whatIsNewTitle (GetReference (), ID_SCRIPT_MANAGER_WHAT_IS_NEW)
    , changelogText (GetReference (), ID_SCRIPT_MANAGER_CHANGELOG)
    , shareButton (GetReference (), ID_SCRIPT_MANAGER_SHARE)
    , scriptsPageButton (GetReference (), ID_SCRIPT_MANAGER_SCRIPTS_PAGE)
    , closeButton (GetReference (), ID_SCRIPT_MANAGER_CLOSE)
    , enabledCheckBox (GetReference (), ID_SCRIPT_MANAGER_ENABLED)
    , installButton (GetReference (), ID_SCRIPT_MANAGER_INSTALL)
    , removeButton (GetReference (), ID_SCRIPT_MANAGER_REMOVE)
    , updateButton (GetReference (), ID_SCRIPT_MANAGER_UPDATE)
    , updateAllButton (GetReference (), ID_SCRIPT_MANAGER_UPDATE_ALL)
    , readmeBrowser (GetReference (), ID_SCRIPT_MANAGER_README)
    , scriptsTab (GetReference (), ID_SCRIPT_MANAGER_SCRIPTS_TAB)
    , resultText (GetReference (), ID_SCRIPT_MANAGER_RESULT)
    , runButton (GetReference (), ID_SCRIPT_MANAGER_RUN)
    , stopButton (GetReference (), ID_SCRIPT_MANAGER_STOP)
    , outputButton (GetReference (), ID_SCRIPT_MANAGER_OUTPUT)
    , fixButton (GetReference (), ID_SCRIPT_MANAGER_FIX)
    , addScriptButton (GetReference (), ID_SCRIPT_MANAGER_ADD_SCRIPT)
    , categoryPopUp (GetReference (), ID_SCRIPT_MANAGER_CATEGORY_POPUP)
    , newScriptButton (GetReference (), ID_SCRIPT_MANAGER_NEW_SCRIPT)
    , versionPopUp (GetReference (), ID_SCRIPT_MANAGER_VERSION_POPUP)
    , sortPopUp (GetReference (), ID_SCRIPT_MANAGER_SORT_POPUP)
    , versionLabel (GetReference (), ID_SCRIPT_MANAGER_VERSION_LABEL)
    , folderButton (GetReference (), ID_SCRIPT_MANAGER_FOLDER)
    , reportButton (GetReference (), ID_SCRIPT_MANAGER_REPORT)
    , undoText (GetReference (), ID_SCRIPT_MANAGER_UNDO_TEXT)
    , undoButton (GetReference (), ID_SCRIPT_MANAGER_UNDO)
    , creatorList (GetReference (), ID_SCRIPT_MANAGER_CREATORS)
    , creatorPopUp (GetReference (), ID_SCRIPT_MANAGER_CREATOR_POPUP)
    , followCheckBox (GetReference (), ID_SCRIPT_MANAGER_FOLLOW)
    , applyButton (GetReference (), ID_SCRIPT_MANAGER_APPLY)
    , discardButton (GetReference (), ID_SCRIPT_MANAGER_DISCARD)
    , categoryLabel (GetReference (), ID_SCRIPT_MANAGER_CATEGORY_LABEL)
    , categoryValue (GetReference (), ID_SCRIPT_MANAGER_CATEGORY_VALUE)
    , versionStateText (GetReference (), ID_SCRIPT_MANAGER_VERSION_STATE)
    , shortcutLabel (GetReference (), ID_SCRIPT_MANAGER_SHORTCUT_LABEL)
    , shortcutPopUp (GetReference (), ID_SCRIPT_MANAGER_SHORTCUT_POPUP)
    , menuNameLabel (GetReference (), ID_SCRIPT_MANAGER_MENU_NAME_LABEL)
    , menuNameEdit (GetReference (), ID_SCRIPT_MANAGER_MENU_NAME_EDIT)
    , detailsSplitter (GetReference (), DG::Rect (0, 0, 6, 100), DG::Splitter::Vertical)   // LayoutItems places it
{
    SetGrowType (DG::Dialog::HVGrow);
    SetMinClientSize (MinWidth, MinHeight);

    // What was uninstalled or deleted in an earlier session cannot be undone any more (see UndoAction). This runs once
    // per Archicad session: the add-on is preloaded (APIAddon_Preload) and stays loaded, closing the window only hides
    // it, and Release, the only place that drops the instance, runs from FreeData when Archicad quits.
    IO::fileSystem.Delete (MarketplaceInstalls::GetRemovedScriptsFolder ());

    scriptsTab.Select ();
    fitsCheckBox.Check ();
    licenceLabelText = licenceLabel.GetText ();
    installLabelText = installButton.GetText ();
    keepLabelText = keepCheckBox.GetText ();
    scriptsPageButton.Hide ();
    undoText.Hide ();
    undoButton.Hide ();

    // The filters: the sources or the categories, each with their number beside it (RefreshFilterList fills them).
    const short categoryListWidth = categoryList.GetItemWidth ();
    const short countStart = static_cast<short> (categoryListWidth - 36);
    categoryList.SetTabFieldCount (2);
    categoryList.SetTabFieldProperties (CategoryNameTab, 0, countStart, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
    categoryList.SetTabFieldProperties (CategoryCountTab, countStart, categoryListWidth, DG::ListBox::Right, DG::ListBox::NoTruncate, false);
    creatorList.SetTabFieldCount (2);
    creatorList.SetTabFieldProperties (CategoryNameTab, 0, countStart, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
    creatorList.SetTabFieldProperties (CategoryCountTab, countStart, categoryListWidth, DG::ListBox::Right, DG::ListBox::NoTruncate, false);

    for (Int32 order = 0; order < 4; ++order) {
        sortPopUp.AppendItem ();
        sortPopUp.SetItemText (static_cast<short> (order + 1), ManagerText (ID_SCRIPT_MANAGER_STRINGS_SORT_FIRST + order));
    }
    sortPopUp.AppendItem ();
    sortPopUp.SetItemText (5, ManagerText (ID_SCRIPT_MANAGER_STRINGS_SORT_STATUS));
    sortPopUp.SelectItem (1);

    // None, then one item per shortcut slot; RefreshShortcutDetails names the script on each.
    for (short item = 0; item <= TapirPalette::ScriptShortcutSlotCount; ++item) {
        shortcutPopUp.AppendItem ();
    }
    shortcutPopUp.SetItemText (1, ManagerText (ID_SCRIPT_MANAGER_STRINGS_SHORTCUT_NONE));

    SetupScriptListColumns ();
    scriptList.SetHelpStyle (DG::ListBox::HSForItem);   // a tooltip for each row: its summary
    // The scripts of the Tapir Palette are listed first, and the installed ones even when no catalogue can be loaded.
    localActions = TapirPalette::Instance ().GetLocalScriptActions ();
    // The widths the user dragged in an earlier session (#4399).
    if (localActions.paletteState != nullptr) {
        const PaletteState& state = localActions.paletteState ();
        savedDetailsWidth = state.ManagerDetailsWidth ();
        savedSecondWidth = state.ManagerSecondWidth ();
        savedStatusWidth = state.ManagerStatusWidth ();
        savedShortcutWidth = state.ManagerShortcutWidth ();
    }
    LoadLocalScripts ();
    LoadInstalls ();
    LayoutItems ();
    RefreshAll ();

    // Attached once the controls are set up, so that setting them up sends no change events here.
    Attach (*this);
    searchEdit.Attach (*this);
    availableTab.Attach (*this);
    scriptsTab.Attach (*this);
    copyButton.Attach (*this);
    keepCheckBox.Attach (*this);
    refreshButton.Attach (*this);
    categoryList.Attach (*this);
    fitsCheckBox.Attach (*this);
    scriptList.Attach (*this);
    shareButton.Attach (*this);
    scriptsPageButton.Attach (*this);
    closeButton.Attach (*this);
    enabledCheckBox.Hide ();   // the eye in My scripts' list shows and hides a script (#4412)
    installButton.Attach (*this);
    removeButton.Attach (*this);
    updateButton.Attach (*this);
    updateAllButton.Attach (*this);
    runButton.Attach (*this);
    stopButton.Attach (*this);
    outputButton.Attach (*this);
    fixButton.Attach (*this);
    addScriptButton.Attach (*this);
    categoryPopUp.Attach (*this);
    newScriptButton.Attach (*this);
    versionPopUp.Attach (*this);
    sortPopUp.Attach (*this);
    folderButton.Attach (*this);
    reportButton.Attach (*this);
    undoButton.Attach (*this);
    creatorList.Attach (*this);
    creatorPopUp.Attach (*this);
    followCheckBox.Attach (*this);
    applyButton.Attach (*this);
    discardButton.Attach (*this);
    shortcutPopUp.Attach (*this);
    menuNameEdit.Attach (*this);
    // The links of the details (#4426)
    bylineText.Attach (*this);
    categoryValue.Attach (*this);
    licenceValue.Attach (*this);
    detailsSplitter.Attach (*this);

    // A script that was started from the bar, a shortcut or this window changes the result line shown here.
    ScriptRunResults::Instance ().SetChangedHandler ([this] () { ShowRunResult (); });

    // Without this DG sends no drag and drop events, and a .py file dropped on the Installed tab's list does nothing
    EnableDragAndDropEvent ();

    BeginEventProcessing ();
}

ScriptManager::~ScriptManager ()
{
    ScriptRunResults::Instance ().SetChangedHandler (nullptr);
    searchEdit.Detach (*this);
    availableTab.Detach (*this);
    scriptsTab.Detach (*this);
    copyButton.Detach (*this);
    keepCheckBox.Detach (*this);
    refreshButton.Detach (*this);
    categoryList.Detach (*this);
    fitsCheckBox.Detach (*this);
    scriptList.Detach (*this);
    shareButton.Detach (*this);
    scriptsPageButton.Detach (*this);
    closeButton.Detach (*this);
    installButton.Detach (*this);
    removeButton.Detach (*this);
    updateButton.Detach (*this);
    updateAllButton.Detach (*this);
    runButton.Detach (*this);
    stopButton.Detach (*this);
    outputButton.Detach (*this);
    fixButton.Detach (*this);
    addScriptButton.Detach (*this);
    categoryPopUp.Detach (*this);
    newScriptButton.Detach (*this);
    versionPopUp.Detach (*this);
    sortPopUp.Detach (*this);
    folderButton.Detach (*this);
    reportButton.Detach (*this);
    undoButton.Detach (*this);
    creatorList.Detach (*this);
    creatorPopUp.Detach (*this);
    followCheckBox.Detach (*this);
    applyButton.Detach (*this);
    discardButton.Detach (*this);
    shortcutPopUp.Detach (*this);
    menuNameEdit.Detach (*this);
    bylineText.Detach (*this);
    categoryValue.Detach (*this);
    licenceValue.Detach (*this);
    detailsSplitter.Detach (*this);
    EndEventProcessing ();
}

bool ScriptManager::HasInstance ()
{
    return instance != nullptr;
}

void ScriptManager::Release ()
{
    instance = nullptr;
}

ScriptManager& ScriptManager::Instance ()
{
    if (!HasInstance ()) {
        instance = new ScriptManager ();
    }
    return *instance;
}

void ScriptManager::Show ()
{
    hiddenByArchicad = false;
    if (IsVisible ()) {
        BringToFront ();
        if (!catalogueTried) {
            LoadCatalogue ();   // a window shown another way than this one still reads the catalogue once
        }
        return;
    }
    DG::Palette::Show ();
    // Archicad gives the window the size it had when it was last closed, which sends no resize event
    LayoutItems ();
    LocalScriptsChanged ();
    LoadCatalogue ();
}

void ScriptManager::Hide ()
{
    hiddenByArchicad = false;
    DG::Palette::Hide ();
}

GS::UniString ScriptManager::CatalogueUrl ()
{
    const GS::UniString& officeUrl = OfficePolicy::Current ().catalogueUrl;
    if (!officeUrl.IsEmpty ()) {
        return officeUrl;
    }
    const GS::UniString& configuredUrl = Config::Instance ().MarketplaceCatalogueUrl ();
    return configuredUrl.IsEmpty () ? GS::UniString (DefaultCatalogueUrl) : configuredUrl;
}

bool ScriptManager::KnownCatalogueSlugs (const GS::UniString& url, bool readAgain, std::vector<GS::UniString>& slugs)
{
    if (readAgain || !hasLastCatalogue || lastCatalogueUrl != url) {
        std::vector<Script> catalogueScripts;
        bool read = false;
        // An office catalogue on a file server is read as it is now; any other from the last copy kept of it.
        if (OfficePolicy::IsLocalPath (url)) {
            std::vector<char> body;
            GS::ObjectState catalogueOS;
            read = MarketplaceInstalls::ReadFileBytes (OfficePolicy::LocationOf (url), body, true) &&
                BytesToObjectState (body, catalogueOS) && ParseCatalogue (catalogueOS, catalogueScripts);
        }
        if (!read) {
            double fetchedAt = 0.0;
            catalogueScripts.clear ();
            read = ReadCachedCatalogue (url, false, catalogueScripts, fetchedAt);
        }
        if (read) {
            RememberCatalogue (url, catalogueScripts);
        } else if (!hasLastCatalogue || lastCatalogueUrl != url) {
            return false;
        }
    }
    slugs = lastCatalogueSlugs;
    return true;
}

bool ScriptManager::FetchCatalogue (const GS::UniString& url, std::vector<char>& catalogue)
{
    // Not DownloadBytes, whose error texts are resources: from the other host when the first fails (#4054).
    const GS::UniString urls[] = { url, MirrorUrl (url) };
    for (const GS::UniString& from : urls) {
        int statusCode = 0;
        GS::UniString exceptionText;
        if (!from.IsEmpty () && FetchUrl (from, catalogue, statusCode, exceptionText) == FetchResult::Answered && statusCode == 200 && !catalogue.empty ()) {
            return true;
        }
    }
    return false;
}

void ScriptManager::ApplyFetchedCatalogue (const std::vector<char>& catalogue, const GS::UniString& url)
{
    GS::ObjectState catalogueOS;
    std::vector<Script> fetchedScripts;
    if (!BytesToObjectState (catalogue, catalogueOS) || !ParseCatalogue (catalogueOS, fetchedScripts)) {
        return;
    }
    WriteCatalogueCache (catalogue, std::time (nullptr), url);
    RememberCatalogue (url, fetchedScripts);

    const MarketplaceInstalls::State state = MarketplaceInstalls::Load ();
    GS::Array<GS::UniString> updatableSlugs;
    for (const Script& script : fetchedScripts) {
        if (FindUpdate (script, state.Find (script.slug)) != nullptr) {
            updatableSlugs.Push (script.slug);
        }
    }
    MarketplaceInstalls::SetUpdatableSlugs (updatableSlugs);
}

void ScriptManager::LoadCatalogue ()
{
    // The office policy turns the marketplace off (#3040): nothing is fetched, there is no Marketplace tab and one line
    // says why (LayoutTabs). The installed scripts stay listed under Installed, as far as the policy allows them.
    if (OfficePolicy::Current ().marketplaceHidden) {
        shownScripts.clear ();   // the rows point into the old list
        scripts.clear ();
        hasCatalogue = false;
        scriptsPageButton.Hide ();
        LoadInstalls ();
        RefreshAll ();
        NotifyPalette ();
        return;
    }

    const GS::UniString url = CatalogueUrl ();

    // While it is read (the window waits for it), an empty list says so and Refresh is greyed out
    catalogueTried = true;
    catalogueLoading = true;
    if (GetCurrentTab () == Tab::Get && scripts.empty ()) {
        RefreshScriptList ();
        scriptList.Redraw ();
    }
    const bool refreshWasEnabled = refreshButton.IsEnabled ();
    refreshButton.Disable ();

    std::vector<char> body;
    GS::UniString fetchError;
    std::vector<Script> fetchedScripts;
    bool fetched = false;
    if (DownloadBytes (url, body, fetchError)) {
        GS::ObjectState catalogueOS;
        if (BytesToObjectState (body, catalogueOS) && ParseCatalogue (catalogueOS, fetchedScripts)) {
            fetched = true;
        } else {
            fetchError = ManagerText (ID_SCRIPT_MANAGER_STRINGS_NOT_A_CATALOGUE);
        }
    }

    if (fetched) {
        RememberCatalogue (url, fetchedScripts);
        shownScripts.clear ();   // the rows point into the old list
        scripts = std::move (fetchedScripts);
        hasCatalogue = true;
        catalogueTime = std::time (nullptr);
        WriteCatalogueCache (body, catalogueTime, url);
    } else {
        ACAPI_WriteReport (ManagerText (ID_SCRIPT_MANAGER_STRINGS_FETCH_FAILED_REPORT), false, url.ToPrintf (), fetchError.ToPrintf ());

        // The cached copy, with the time it was fetched. Without one, the window keeps what it shows already, and
        // with an office policy's catalogue (#3040) only a copy of that one.
        const bool officeCatalogue = !OfficePolicy::Current ().catalogueUrl.IsEmpty ();
        std::vector<Script> cachedScripts;
        double fetchedAt = 0.0;
        if (ReadCachedCatalogue (url, !officeCatalogue, cachedScripts, fetchedAt)) {
            if (officeCatalogue) {
                RememberCatalogue (url, cachedScripts);
            }
            shownScripts.clear ();
            scripts = std::move (cachedScripts);
            hasCatalogue = true;
            catalogueTime = static_cast<std::time_t> (fetchedAt);
        } else if (officeCatalogue) {
            shownScripts.clear ();
            scripts.clear ();
            hasCatalogue = false;
        }
    }

    catalogueLoading = false;
    if (refreshWasEnabled) {
        refreshButton.Enable ();
    }
    catalogueError = hasCatalogue ? GS::EmptyUniString : fetchError;
    catalogueErrorUrl = hasCatalogue ? GS::EmptyUniString : url;
    if (!hasCatalogue) {
        catalogueTimeText.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_NOT_LOADED));
        scriptsPageButton.Show ();
    } else {
        catalogueTimeText.SetText (GS::UniString::Printf (
            ManagerText (fetched ? ID_SCRIPT_MANAGER_STRINGS_CHECKED : ID_SCRIPT_MANAGER_STRINGS_CHECKED_OFFLINE),
            FormatCatalogueTime (catalogueTime).ToPrintf ()));
        scriptsPageButton.Hide ();
    }

    LoadInstalls ();
    RefreshAll ();
    NotifyPalette ();
}

void ScriptManager::LoadInstalls ()
{
    installs = MarketplaceInstalls::Load ();
    MergeInstalledScripts ();
}

void ScriptManager::MergeInstalledScripts ()
{
    shownScripts.clear ();   // the rows point into the list changed here
    std::vector<Script> merged;
    for (Script& script : scripts) {
        if (script.inCatalogue) {
            merged.push_back (std::move (script));
        }
    }
    scripts = std::move (merged);

    for (const MarketplaceInstalls::InstalledScript& installed : installs.scripts) {
        bool listed = false;
        for (const Script& script : scripts) {
            if (script.slug == installed.slug) {
                listed = true;
                break;
            }
        }
        if (listed) {
            continue;
        }
        Script script;
        script.slug = installed.slug;
        script.name = installed.name;
        script.entry = installed.entry;
        script.inCatalogue = false;
        script.builtIn = installed.builtIn;
        ScriptVersion version;
        version.version = installed.version;
        script.versions.push_back (version);
        scripts.push_back (script);
    }
}

const MarketplaceInstalls::InstalledScript* ScriptManager::GetInstalled (const Script& script) const
{
    return installs.Find (script.slug);
}

const ScriptManager::Script* ScriptManager::FindScript (const GS::UniString& slug) const
{
    for (const Script& script : scripts) {
        if (script.slug == slug) {
            return &script;
        }
    }
    return nullptr;
}

const ScriptManager::ScriptVersion* ScriptManager::GetUpdate (const Script& script) const
{
    return FindUpdate (script, GetInstalled (script));
}

const ScriptManager::ScriptVersion* ScriptManager::FindUpdate (const Script& script, const MarketplaceInstalls::InstalledScript* installed)
{
    if (installed == nullptr || installed->builtIn || !script.inCatalogue) {
        return nullptr;
    }
    // A version the office policy pins (#3040) is the only one offered, also in place of a newer or a kept one, so a
    // new pin moves everyone to it with Update.
    const OfficePolicy::Policy& policy = OfficePolicy::Current ();
    const OfficePolicy::AllowedScript* allowed = policy.hasAllowedScripts ? policy.FindAllowed (script.slug) : nullptr;
    if (allowed != nullptr && !allowed->version.IsEmpty ()) {
        if (installed->version == allowed->version) {
            return nullptr;
        }
        for (const ScriptVersion& version : script.versions) {
            GS::UniString reason;
            if (version.version == allowed->version && !version.url.IsEmpty () && !version.sha256.IsEmpty () && FitsThisArchicad (version, reason)) {
                return &version;
            }
        }
        return nullptr;
    }
    // A script kept at its version, and a kept built-in script, are never offered an update.
    if (installed->keep) {
        return nullptr;
    }
    // The catalogue lists the versions newest first, so the ones before the installed version are newer. When the
    // catalogue no longer lists the installed version, the version numbers are compared.
    bool installedListed = false;
    for (const ScriptVersion& version : script.versions) {
        if (version.version == installed->version) {
            installedListed = true;
            break;
        }
    }
    for (const ScriptVersion& version : script.versions) {
        if (version.version == installed->version) {
            break;
        }
        if (!installedListed && !IsNewerVersion (version.version, installed->version)) {
            continue;
        }
        GS::UniString reason;
        if (!version.url.IsEmpty () && !version.sha256.IsEmpty () && FitsThisArchicad (version, reason)) {
            return &version;
        }
    }
    return nullptr;
}

void ScriptManager::NotifyPalette () const
{
    GS::Array<GS::UniString> updatableSlugs;
    for (const Script& script : scripts) {
        if (GetUpdate (script) != nullptr) {
            updatableSlugs.Push (script.slug);
        }
    }
    MarketplaceInstalls::SetUpdatableSlugs (updatableSlugs);
    if (TapirPalette::HasInstance ()) {
        TapirPalette::Instance ().ReloadMarketplaceScripts ();
    }
}

ScriptManager::Tab ScriptManager::GetCurrentTab () const
{
    return scriptsTab.IsSelected () ? Tab::Mine : Tab::Get;
}

bool ScriptManager::FitsThisArchicad (const Script& script, GS::UniString& reason)
{
    return FitsThisArchicad (script.versions.front (), reason);
}

bool ScriptManager::FitsThisArchicad (const ScriptVersion& version, GS::UniString& reason)
{
    reason = GS::EmptyUniString;
    if (ScriptRequirements::CheckMinTapirVersion (version.minTapirVersion.ToCStr (CC_UTF8).Get (), ADDON_VERSION) ==
        ScriptRequirements::MinTapirVersionResult::TooOld)
    {
        reason = GS::UniString::Printf (PaletteText (ID_PALETTE_STRINGS_NEEDS_TAPIR_NOT_MET), version.minTapirVersion.ToPrintf (), ADDON_VERSION);
        return false;
    }
    const int archicadVersion = static_cast<int> (VersionChecker::ArchicadMainVersion ());
    if (!ScriptRequirements::IsArchicadVersionListed (version.archicadVersions, archicadVersion)) {
        reason = GS::UniString::Printf (PaletteText (ID_PALETTE_STRINGS_TESTED_ON_AC_NOT_MET),
            JoinArchicadVersions (version.archicadVersions).ToPrintf (), archicadVersion);
        return false;
    }
    return true;
}

bool ScriptManager::MatchesSearch (const Script& script, const GS::UniString& lowerCasedSearch) const
{
    if (lowerCasedSearch.IsEmpty ()) {
        return true;
    }
    if (ToLowerCased (script.name).Contains (lowerCasedSearch) || ToLowerCased (script.summary).Contains (lowerCasedSearch) ||
        ToLowerCased (script.authorName).Contains (lowerCasedSearch) || ToLowerCased (script.authorGithub).Contains (lowerCasedSearch))
    {
        return true;
    }
    for (const GS::UniString& tag : script.tags) {
        if (ToLowerCased (tag).Contains (lowerCasedSearch)) {
            return true;
        }
    }
    return false;
}

// New: its first version came out in the last NewScriptDays days.
bool ScriptManager::IsNew (const Script& script) const
{
    if (IsNewOfFollowed (script)) {
        return true;
    }
    if (!script.inCatalogue || script.versions.back ().date.IsEmpty ()) {
        return false;
    }
    const std::time_t since = std::time (nullptr) - static_cast<std::time_t> (NewScriptDays) * 24 * 60 * 60;
    const std::tm* sinceTm = std::localtime (&since);
    if (sinceTm == nullptr) {
        return false;
    }
    char buffer[16] = {};
    std::strftime (buffer, sizeof (buffer), "%Y-%m-%d", sinceTm);
    return std::string (script.versions.back ().date.ToCStr (CC_UTF8).Get ()) >= std::string (buffer);
}

// Followed creators (#3480), in palette.json by AuthorKey, the key the Allow question goes by.
bool ScriptManager::IsFollowing (const Script& script) const
{
    return localActions.paletteState != nullptr && localActions.paletteState ().IsFollowing (AuthorKey (script));
}

bool ScriptManager::IsNewOfFollowed (const Script& script) const
{
    return script.inCatalogue && GetInstalled (script) == nullptr && IsFollowing (script) &&
        !localActions.paletteState ().IsKnownScript (script.slug);
}

void ScriptManager::SetFollowing (const Script& script, bool follow)
{
    if (localActions.paletteState == nullptr || localActions.savePaletteState == nullptr) {
        return;
    }
    PaletteState& state = localActions.paletteState ();
    const GS::UniString creator = AuthorKey (script);
    state.SetFollowing (creator, follow);
    if (follow) {
        // What they published so far is known: only a script they publish later is New.
        for (const Script& other : scripts) {
            if (other.inCatalogue && AuthorKey (other) == creator) {
                state.AddKnownScript (other.slug);
            }
        }
    }
    localActions.savePaletteState ();
}

// The row stays as it is until the list is built again, so that it does not leave the New filter while it is selected;
// only its status and the counts change.
void ScriptManager::MarkSeen (const Script& script)
{
    if (!IsNewOfFollowed (script) || localActions.savePaletteState == nullptr) {
        return;
    }
    localActions.paletteState ().AddKnownScript (script.slug);
    localActions.savePaletteState ();
    const short item = scriptList.GetSelectedItem ();
    if (item > 0 && !IsNew (script)) {
        scriptList.SetTabItemText (item, ScriptThirdTab, GS::EmptyUniString);
    }
    RefreshFilterList ();
}

// The Installed tab's search: the name, the file name, what the script does and where it comes from.
static bool MatchesLocalSearch (const LocalScript& script, const GS::UniString& lowerCasedSearch)
{
    return lowerCasedSearch.IsEmpty () || ToLowerCased (script.name).Contains (lowerCasedSearch) ||
        ToLowerCased (script.fileName).Contains (lowerCasedSearch) || ToLowerCased (script.info.summary).Contains (lowerCasedSearch) ||
        ToLowerCased (script.source).Contains (lowerCasedSearch);
}

std::vector<size_t> ScriptManager::GetScriptsOfTabAndSearch (bool withCreator) const
{
    std::vector<size_t> result;
    const GS::UniString search = ToLowerCased (searchEdit.GetText ());
    if (GetCurrentTab () == Tab::Mine) {
        for (UIndex i = 0; i < localScripts.GetSize (); ++i) {
            if (MatchesLocalSearch (localScripts[i], search)) {
                result.push_back (i);
            }
        }
        return result;
    }
    const bool onlyFitting = fitsCheckBox.IsChecked ();
    for (size_t i = 0; i < scripts.size (); ++i) {
        GS::UniString reason;
        if (scripts[i].inCatalogue && MatchesSearch (scripts[i], search) && (!onlyFitting || FitsThisArchicad (scripts[i], reason)) &&
            (!withCreator || MatchesCreators (scripts[i]))) {
            result.push_back (i);
        }
    }
    return result;
}

bool ScriptManager::MatchesFilter (size_t index, DGUserData filter) const
{
    if (GetCurrentTab () == Tab::Mine) {
        const LocalScript& script = localScripts[static_cast<UIndex> (index)];
        if (filter == FilterFavourites) {
            return script.isFavourite;
        }
        if (filter == FilterHidden) {
            return script.isHidden;
        }
        if (filter == FilterUpdates) {
            const Script* marketplaceScript = GetMarketplaceScript (script);
            return marketplaceScript != nullptr && GetUpdate (*marketplaceScript) != nullptr;
        }
        if (filter >= FilterSourceFirst && filter < FilterCategoryFirst) {
            const UIndex source = static_cast<UIndex> (filter - FilterSourceFirst);
            return source < localSources.GetSize () && script.source == localSources[source];
        }
        // The category of the script's own # /// tapir header, as on Marketplace; a script without one is in none.
        if (filter >= FilterCategoryFirst && filter < FilterCategoryFirst + CategoryCount) {
            return script.info.category == CategoryKeys[filter - FilterCategoryFirst];
        }
        return false;
    }
    const Script& script = scripts[index];
    if (filter == FilterFavourites) {
        return IsFavourite (script);
    }
    if (filter == FilterNew) {
        return IsNew (script);
    }
    if (filter == FilterNotInstalled) {
        return GetInstalled (script) == nullptr;
    }
    if (filter == FilterWasBuiltIn) {
        return WasBuiltIn (script.slug);
    }
    if (filter >= FilterCategoryFirst && filter < FilterCategoryFirst + CategoryCount) {
        return script.category == CategoryKeys[filter - FilterCategoryFirst];
    }
    return false;
}

// The group of a filter, whose filters are combined with OR (#4429): the sources, the categories and the others
// (Favourites, Updates, Hidden, New, Not installed, Built-in before Tapir 2.2). -1 for the All rows.
static int FilterGroup (DGUserData filter)
{
    if (filter >= FilterCategoryFirst) {
        return 1;
    }
    if (filter >= FilterSourceFirst) {
        return 0;
    }
    if (filter >= FilterUpdates && filter <= FilterWasBuiltIn) {
        return 2;
    }
    return -1;
}

// The group whose All row this is, -1 for a filter.
static int HeadGroup (DGUserData filter)
{
    if (filter >= FilterAllSources && filter <= FilterAllStatuses) {
        return static_cast<int> (filter - FilterAllSources);
    }
    return -1;
}

bool ScriptManager::MatchesFilters (size_t index, const std::vector<DGUserData>& filters) const
{
    for (int group = 0; group <= 2; ++group) {
        bool inGroup = false;
        bool matches = false;
        for (DGUserData filter : filters) {
            if (FilterGroup (filter) == group) {
                inGroup = true;
                if (MatchesFilter (index, filter)) {
                    matches = true;
                    break;
                }
            }
        }
        if (inGroup && !matches) {
            return false;
        }
    }
    return true;
}

bool ScriptManager::MatchesCreators (const Script& script) const
{
    return selectedCreators.empty () || std::find (selectedCreators.begin (), selectedCreators.end (), AuthorKey (script)) != selectedCreators.end ();
}

// The codes of the selected filters, in the order of the list; a source no longer listed is left out.
std::vector<DGUserData> ScriptManager::GetSelectedFilters () const
{
    const bool onMine = GetCurrentTab () == Tab::Mine;
    const FilterSelection& selection = onMine ? mineSelection : getSelection;
    std::vector<DGUserData> filters;
    if (onMine) {
        for (UIndex i = 0; i < localSources.GetSize (); ++i) {
            if (std::find (selection.sources.begin (), selection.sources.end (), localSources[i]) != selection.sources.end ()) {
                filters.push_back (FilterSourceFirst + static_cast<DGUserData> (i));
            }
        }
    }
    for (short category = 0; category < CategoryCount; ++category) {
        if (std::find (selection.categories.begin (), selection.categories.end (), category) != selection.categories.end ()) {
            filters.push_back (FilterCategoryFirst + category);
        }
    }
    for (DGUserData code : selection.codes) {
        filters.push_back (code);
    }
    return filters;
}

void ScriptManager::SetSelectedFilters (const std::vector<DGUserData>& filters)
{
    const bool onMine = GetCurrentTab () == Tab::Mine;
    FilterSelection selection;
    for (DGUserData filter : filters) {
        const int group = FilterGroup (filter);
        if (group == 0) {
            const UIndex source = static_cast<UIndex> (filter - FilterSourceFirst);
            if (onMine && source < localSources.GetSize ()) {
                selection.sources.push_back (localSources[source]);
            }
        } else if (group == 1) {
            if (filter < FilterCategoryFirst + CategoryCount) {
                selection.categories.push_back (static_cast<short> (filter - FilterCategoryFirst));
            }
        } else if (group == 2) {
            if (std::find (selection.codes.begin (), selection.codes.end (), filter) == selection.codes.end ()) {
                selection.codes.push_back (filter);
            }
        }
    }
    (onMine ? mineSelection : getSelection) = selection;
}

void ScriptManager::SelectFilter (DGUserData filter)
{
    SetSelectedFilters (HeadGroup (filter) >= 0 ? std::vector<DGUserData> () : std::vector<DGUserData> { filter });
}

void ScriptManager::RefreshAll ()
{
    RefreshTabTexts ();
    RefreshFilterList ();
    RefreshScriptList ();
}

void ScriptManager::RefreshTabTexts ()
{
    // The office policy turns the marketplace off (#3040): there is no Marketplace tab, so the window shows Installed
    // (LayoutTabs hides both tabs). A policy read again with Reload scripts... brings them back.
    if (OfficePolicy::Current ().marketplaceHidden && GetCurrentTab () != Tab::Mine) {
        scriptsTab.Select ();
        LayoutItems ();
    }
    // "personalScripts": false: nothing that makes a script of the user's own (CanMakeOwnScripts).
    const bool canMakeOwnScripts = OfficePolicy::Current ().personalScripts;
    newScriptButton.SetStatus (canMakeOwnScripts);
    addScriptButton.SetStatus (canMakeOwnScripts);
    const GS::UniString search = ToLowerCased (searchEdit.GetText ());
    const bool onlyFitting = fitsCheckBox.IsChecked ();
    int getCount = 0;
    int updateCount = 0;
    for (const Script& script : scripts) {
        GS::UniString reason;
        if (script.inCatalogue && MatchesSearch (script, search) && (!onlyFitting || FitsThisArchicad (script, reason))) {
            ++getCount;
        }
        if (GetUpdate (script) != nullptr) {
            ++updateCount;
        }
    }
    int mineCount = 0;
    for (const LocalScript& script : localScripts) {
        if (MatchesLocalSearch (script, search)) {
            ++mineCount;
        }
    }
    scriptsTab.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SCRIPTS_TAB), mineCount));
    availableTab.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_AVAILABLE_TAB), getCount));

    const Tab tab = GetCurrentTab ();
    fitsCheckBox.SetVisibility (tab == Tab::Get);
    sortPopUp.SetVisibility (tab == Tab::Get);
    creatorList.SetVisibility (tab == Tab::Get && !isNarrow);
    creatorPopUp.SetVisibility (tab == Tab::Get && isNarrow);
    applyButton.SetVisibility (tab == Tab::Get);
    discardButton.SetVisibility (tab == Tab::Get);
    updateAllButton.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_UPDATE_ALL_COUNT), updateCount));
    updateAllButton.SetVisibility (tab == Tab::Mine && updateCount > 0);
    undoText.SetVisibility (tab == Tab::Mine && hasUndo);
    undoButton.SetVisibility (tab == Tab::Mine && hasUndo);
    LayoutTabs ();
    ApplyNarrowVisibility ();
}

// The filter list and its pop-up, in groups, each under its own All row in bold with its filters indented (#4429).
// Installed: All sources and each source, All categories and each category (which the Scripts tab had until 2.1.0
// and Installed lost, #4157), All statuses with Favourites, Updates available and Hidden. Marketplace: All
// categories and each category, All statuses with Favourites, New, Not installed and Built-in before Tapir 2.2
// (WasBuiltInSlugs). A filter without scripts on this tab with this search is left out, except a selected one, so
// that it does not vanish while it is shown, and a group without a filter to show is left out with its All row
// (but for the first). Several filters can be selected: each filter's count is of the scripts it would show with the
// filters of the other groups and the creators selected, and a filter that would show none is greyed out rather
// than left out, so that the list does not jump while filters are picked. An All row is the heading of its group,
// never shown selected (a group with nothing selected is all of it), and counts the scripts of the other groups'
// filters. Both are filled again only when the filters they list change; otherwise only their counts change.
void ScriptManager::RefreshFilterList ()
{
    struct Filter {
        DGUserData    code;
        GS::UniString text;
        int           count;
    };
    const Tab tab = GetCurrentTab ();
    const std::vector<size_t> tabScripts = GetScriptsOfTabAndSearch ();
    const std::vector<size_t> allCreatorsScripts = GetScriptsOfTabAndSearch (false);
    const std::vector<DGUserData> selected = GetSelectedFilters ();
    // Only the filters picked are shown selected; an All row is a heading, never selected (#4429).
    const auto isSelected = [&] (DGUserData code) {
        return HeadGroup (code) < 0 && std::find (selected.begin (), selected.end (), code) != selected.end ();
    };
    std::vector<Filter> filters;
    // The count of a filter, or of an All row: the scripts of the selection with this filter in place of the others of
    // its group, or with none of its group.
    const auto countOf = [&] (DGUserData code) {
        const int headGroup = HeadGroup (code);
        const int group = headGroup >= 0 ? headGroup : FilterGroup (code);
        std::vector<DGUserData> combination;
        for (DGUserData other : selected) {
            if (FilterGroup (other) != group) {
                combination.push_back (other);
            }
        }
        if (headGroup < 0) {
            combination.push_back (code);
        }
        int count = 0;
        for (size_t index : tabScripts) {
            if (MatchesFilters (index, combination)) {
                ++count;
            }
        }
        return count;
    };
    // A group: its All row, then its filters, indented; the group is left out when none of its filters is (but for the
    // first group, so that the list is never empty).
    const auto addGroup = [&] (DGUserData head, const GS::UniString& headText, const std::vector<std::pair<DGUserData, GS::UniString>>& members, bool always) {
        std::vector<Filter> listed;
        for (const auto& member : members) {
            bool shown = isSelected (member.first);
            for (size_t i = 0; !shown && i < allCreatorsScripts.size (); ++i) {
                shown = MatchesFilter (allCreatorsScripts[i], member.first);
            }
            if (shown) {
                listed.push_back (Filter { member.first, GS::UniString ("    ") + member.second, countOf (member.first) });
            }
        }
        if (listed.empty () && !always) {
            return;
        }
        filters.push_back (Filter { head, headText, countOf (head) });
        filters.insert (filters.end (), listed.begin (), listed.end ());
    };
    std::vector<std::pair<DGUserData, GS::UniString>> categories;
    for (short category = 0; category < CategoryCount; ++category) {
        categories.push_back ({ FilterCategoryFirst + category, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES + 1 + category) });
    }
    const GS::UniString favouritesText = StarText (true) + " " + ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_FAVOURITES);
    if (tab == Tab::Mine) {
        std::vector<std::pair<DGUserData, GS::UniString>> sources;
        for (UIndex i = 0; i < localSources.GetSize (); ++i) {
            sources.push_back ({ FilterSourceFirst + static_cast<DGUserData> (i), localSources[i] });
        }
        addGroup (FilterAllSources, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_SOURCES), sources, true);
        addGroup (FilterAllCategories, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES), categories, false);
        addGroup (FilterAllStatuses, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_STATUSES), {
            { FilterFavourites, favouritesText },
            { FilterUpdates, ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_UPDATES) },
            { FilterHidden, ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_HIDDEN) } }, false);
    } else {
        addGroup (FilterAllCategories, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES), categories, true);
        addGroup (FilterAllStatuses, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_STATUSES), {
            { FilterFavourites, favouritesText },
            { FilterNew, ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_NEW) },
            { FilterNotInstalled, ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_NOT_INSTALLED) },
            { FilterWasBuiltIn, ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_WAS_BUILT_IN) } }, false);
    }

    std::vector<DGUserData> codes;
    for (const Filter& filter : filters) {
        codes.push_back (filter.code);
    }
    isFillingCategories = true;
    if (codes != shownFilters || categoryList.GetItemCount () != static_cast<short> (codes.size ())) {
        shownFilters = codes;
        categoryList.DisableDraw ();
        if (categoryList.GetItemCount () > 0) {
            categoryList.DeleteItem (DG::ListBox::AllItems);
        }
        while (categoryPopUp.GetItemCount () > 0) {
            categoryPopUp.DeleteItem (DG::PopUp::BottomItem);
        }
        for (const Filter& filter : filters) {
            categoryList.AppendItem ();
            const short item = categoryList.GetItemCount ();
            categoryList.SetItemValue (item, filter.code);
            if (HeadGroup (filter.code) >= 0) {
                categoryList.SetItemFontStyle (item, DG::Font::Bold);
            }
            categoryPopUp.AppendItem ();
            categoryPopUp.SetItemValue (categoryPopUp.GetItemCount (), filter.code);
        }
        categoryList.EnableDraw ();
    }
    // The pop-up of the narrow layout keeps one filter: the first filter selected, else the first All row.
    short popUpItem = 0;
    for (size_t i = 0; i < filters.size (); ++i) {
        const Filter& filter = filters[i];
        const short item = static_cast<short> (i + 1);
        const bool isHead = HeadGroup (filter.code) >= 0;
        categoryList.SetTabItemText (item, CategoryNameTab, filter.text);
        categoryList.SetTabItemText (item, CategoryCountTab, GS::UniString::Printf ("%d", filter.count));
        categoryPopUp.SetItemText (item, GS::UniString::Printf ("%T (%d)", filter.text.ToPrintf (), filter.count));
        const bool itemSelected = isSelected (filter.code);
        if (filter.count > 0 || itemSelected || isHead) {
            categoryList.EnableItem (item);
        } else {
            categoryList.DisableItem (item);
        }
        if (itemSelected) {
            categoryList.SelectItem (item);
            if (popUpItem == 0 && !isHead) {
                popUpItem = item;
            }
        } else {
            categoryList.DeselectItem (item);
        }
    }
    categoryPopUp.SelectItem (popUpItem > 0 ? popUpItem : 1);
    // Marketplace without a catalogue: the filters greyed out and none shown selected (the chosen ones are kept and
    // shown again with the catalogue)
    const bool noCatalogue = tab == Tab::Get && !hasCatalogue;
    if (noCatalogue) {
        for (short item = 1; item <= categoryList.GetItemCount (); ++item) {
            categoryList.DeselectItem (item);
        }
    }
    categoryList.SetStatus (!noCatalogue);
    categoryList.Redraw ();
    isFillingCategories = false;
    RefreshCreatorList ();
}

// Clear filters, of the row No scripts match these filters: the search and Marketplace's filters and creators, back to
// how the window opens (Compatible scripts only)
void ScriptManager::ClearFilters ()
{
    searchEdit.SetText (GS::EmptyUniString);
    getSelection = FilterSelection ();
    selectedCreators.clear ();
    fitsCheckBox.Check ();
    RefreshFilterList ();
    RefreshScriptList ();
}

// Marketplace's creators, with the search and the filters: All creators, the followed creators with a star, then the
// others, each by name. Several can be selected (#4429); a selected creator stays listed when the filters leave them
// no script, and a creator without scripts with these filters is greyed out.
void ScriptManager::RefreshCreatorList ()
{
    struct Creator {
        GS::UniString key;
        GS::UniString name;
        std::string   sortName;
        bool          followed = false;
        int           count = 0;
    };
    std::vector<Creator> creators;
    int total = 0;
    if (GetCurrentTab () == Tab::Get) {
        const std::vector<DGUserData> filters = GetSelectedFilters ();
        const auto findCreator = [&] (const Script& script) -> Creator& {
            const GS::UniString key = AuthorKey (script);
            for (Creator& creator : creators) {
                if (creator.key == key) {
                    return creator;
                }
            }
            creators.push_back (Creator { key, script.authorName, std::string (ToLowerCased (script.authorName).ToCStr (CC_UTF8).Get ()), IsFollowing (script), 0 });
            return creators.back ();
        };
        for (size_t index : GetScriptsOfTabAndSearch (false)) {
            if (MatchesFilters (index, filters)) {
                ++findCreator (scripts[index]).count;
                ++total;
            }
        }
        for (const GS::UniString& selectedCreator : selectedCreators) {
            for (const Script& script : scripts) {
                if (script.inCatalogue && AuthorKey (script) == selectedCreator) {
                    findCreator (script);
                    break;
                }
            }
        }
        // Stable: creators of the same name keep the order of the catalogue.
        std::stable_sort (creators.begin (), creators.end (), [] (const Creator& a, const Creator& b) {
            if (a.followed != b.followed) {
                return a.followed;
            }
            return a.sortName < b.sortName;
        });
    }

    isFillingCreators = true;
    creatorList.DisableDraw ();
    if (creatorList.GetItemCount () > 0) {
        creatorList.DeleteItem (DG::ListBox::AllItems);
    }
    while (creatorPopUp.GetItemCount () > 0) {
        creatorPopUp.DeleteItem (DG::PopUp::BottomItem);
    }
    shownCreators.clear ();
    const auto addCreator = [&] (const GS::UniString& key, const GS::UniString& text, int count) {
        shownCreators.push_back (key);
        creatorList.AppendItem ();
        const short item = creatorList.GetItemCount ();
        creatorList.SetTabItemText (item, CategoryNameTab, text);
        creatorList.SetTabItemText (item, CategoryCountTab, GS::UniString::Printf ("%d", count));
        creatorPopUp.AppendItem ();
        creatorPopUp.SetItemText (creatorPopUp.GetItemCount (), GS::UniString::Printf ("%T (%d)", text.ToPrintf (), count));
    };
    addCreator (GS::EmptyUniString, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CREATORS), total);
    creatorList.SetItemFontStyle (1, DG::Font::Bold);
    std::vector<short> selectedItems;
    std::vector<GS::UniString> listedCreators;
    for (const Creator& creator : creators) {
        // Indented under All creators, as the filters under their All row (#4429).
        addCreator (creator.key, GS::UniString ("    ") + (creator.followed ? StarText (true) + " " + creator.name : creator.name), creator.count);
        const short item = static_cast<short> (shownCreators.size ());
        if (std::find (selectedCreators.begin (), selectedCreators.end (), creator.key) != selectedCreators.end ()) {
            selectedItems.push_back (item);
            listedCreators.push_back (creator.key);
        } else if (creator.count == 0) {
            creatorList.DisableItem (item);
        }
    }
    if (GetCurrentTab () == Tab::Get) {
        selectedCreators = listedCreators;   // a creator no longer in the catalogue is left out
    }
    // Only the creators picked are shown selected; All creators is the heading, never selected (#4429). The pop-up
    // shows All creators when none is picked.
    for (short item : selectedItems) {
        creatorList.SelectItem (item);
    }
    creatorPopUp.SelectItem (selectedItems.empty () ? 1 : selectedItems.front ());
    creatorList.EnableDraw ();
    creatorList.Redraw ();
    isFillingCreators = false;
}

// The orders of the Scripts page (docs/scripts/scripts.js): by name, ignoring case; by category, then name; by author,
// then name; by the newest version's day, the newest first, then name, the scripts without a day last. Ties go by the
// category's order, then by the catalogue's order, so the order is always the same.
void ScriptManager::SortShownScripts ()
{
    struct Key {
        std::string name;
        std::string author;
        std::string date;
        short       category;
        int         status;
        int         favourite;   // 0 for a favourite, so the favourites come first
        size_t      index;
    };
    std::vector<Key> keys;
    keys.reserve (shownScripts.size ());
    for (size_t index : shownScripts) {
        const Script& script = scripts[index];
        // Updated orders by the moment the newest version came out, so the scripts of one day are newest first too;
        // by its day when the catalogue has no time (one from before it had times, or a cached one).
        const ScriptVersion& newest = script.versions.front ();
        const GS::UniString& when = newest.time.IsEmpty () ? newest.date : newest.time;
        keys.push_back (Key { std::string (ToLowerCased (script.name).ToCStr (CC_UTF8).Get ()),
            std::string (ToLowerCased (script.authorName).ToCStr (CC_UTF8).Get ()),
            std::string (when.ToCStr (CC_UTF8).Get ()), CategoryOrder (script.category), GetStatusRank (script), IsFavourite (script) ? 0 : 1, index });
    }
    const SortOrder order = sortOrder;
    std::sort (keys.begin (), keys.end (), [order] (const Key& a, const Key& b) {
        switch (order) {
            case SortOrder::Category:
                return std::tie (a.category, a.name, a.index) < std::tie (b.category, b.name, b.index);
            case SortOrder::Author:
                return std::tie (a.author, a.name, a.category, a.index) < std::tie (b.author, b.name, b.category, b.index);
            case SortOrder::Status:
                return std::tie (a.status, a.name, a.category, a.index) < std::tie (b.status, b.name, b.category, b.index);
            case SortOrder::Favourite:
                return std::tie (a.favourite, a.name, a.category, a.index) < std::tie (b.favourite, b.name, b.category, b.index);
            case SortOrder::Updated:
                if (a.date.empty () != b.date.empty ()) {
                    return b.date.empty ();
                }
                if (a.date != b.date) {
                    return a.date > b.date;
                }
                return std::tie (a.name, a.category, a.index) < std::tie (b.name, b.category, b.index);
            default:
                return std::tie (a.name, a.category, a.index) < std::tie (b.name, b.category, b.index);
        }
    });
    if (sortReversed) {
        std::reverse (keys.begin (), keys.end ());
    }
    for (size_t i = 0; i < keys.size (); ++i) {
        shownScripts[i] = keys[i].index;
    }
}

int ScriptManager::GetStatusRank (const Script& script) const
{
    const MarketplaceInstalls::InstalledScript* installed = GetInstalled (script);
    if (GetUpdate (script) != nullptr) {
        return 0;
    }
    if (installed == nullptr) {
        return IsNew (script) ? 1 : 4;
    }
    return installed->keep ? 2 : 3;
}

void ScriptManager::SetupScriptListColumns ()
{
    scriptList.SetTabFieldCount (ScriptColumnCount);
    scriptList.SetHeaderSynchronState (false);
    scriptList.SetHeaderItemCount (ScriptColumnCount);
    scriptList.SetHeaderPushableButtons (true);   // a click on a column's header sorts by it (#3480)
    // The name, second and status columns' borders can be dragged in the header (#4399), and on My scripts the
    // shortcut's (LayoutScriptListColumns, #4416); the eye and the star keep their width.
    scriptList.SetHeaderItemSizeableFlag (ScriptEyeTab, false);
    scriptList.SetHeaderItemSizeableFlag (ScriptStarTab, false);
    scriptList.SetHeaderItemSizeableFlag (ScriptNameTab, true);
    scriptList.SetHeaderItemSizeableFlag (ScriptSecondTab, true);
    scriptList.SetHeaderItemSizeableFlag (ScriptThirdTab, true);
    scriptList.SetHeaderItemSizeableFlag (ScriptShortcutTab, false);
    scriptList.SetHeaderItemMinSize (ScriptNameTab, MinNameColumnWidth);
    scriptList.SetHeaderItemMinSize (ScriptSecondTab, MinColumnWidth);
    scriptList.SetHeaderItemMinSize (ScriptThirdTab, MinColumnWidth);
    LayoutScriptListColumns ();
}

// The eye of Installed (#4412; no width on Marketplace), the favourite star (click it to star the script or take
// the star away), the name, then on Installed the source
// and on Marketplace what the list is ordered by (the category when it is the name), then the status: an update,
// Kept, Installed or New; on Installed last the shortcut slot and its keys (#4416). The name takes what the
// others leave. The second, status and shortcut columns have the widths the user dragged (#4399, #4416), made smaller
// together when the list leaves the name less than its least.
void ScriptManager::LayoutScriptListColumns ()
{
    const bool onMine = GetCurrentTab () == Tab::Mine;
    const short eyeWidth = !onMine ? static_cast<short> (0) : EyeColumnWidth;
    const short starStart = eyeWidth;
    const short width = static_cast<short> (scriptList.GetItemWidth () - eyeWidth - StarColumnWidth);
    short secondWidth = 150;
    short statusWidth = 110;
    // Marketplace has no shortcut column; on My scripts it is 110 wide, a fifth of the list at most, until it is dragged.
    short shortcutWidth = 0;
    if (onMine) {
        shortcutWidth = savedShortcutWidth > 0 ? savedShortcutWidth : static_cast<short> (110);
        if (savedShortcutWidth <= 0 && shortcutWidth > width / 5) {
            shortcutWidth = static_cast<short> (width / 5);
        }
    }
    Int32 secondText = ID_SCRIPT_MANAGER_STRINGS_SOURCE_COLUMN;
    if (!onMine) {
        switch (sortOrder) {
            case SortOrder::Author:  secondText = ID_SCRIPT_MANAGER_STRINGS_AUTHOR_COLUMN;   secondWidth = 150; break;
            case SortOrder::Updated: secondText = ID_SCRIPT_MANAGER_STRINGS_UPDATED_COLUMN;  secondWidth = 90;  break;
            default:                 secondText = ID_SCRIPT_MANAGER_STRINGS_CATEGORY_COLUMN; secondWidth = 170; break;
        }
    }
    // The dragged widths, all made smaller in proportion when the name would get less than its least.
    const short mostForOthers = static_cast<short> (width - MinNameColumnWidth);
    const short othersLeast = static_cast<short> ((onMine ? 3 : 2) * MinColumnWidth);
    if (savedSecondWidth > 0 && savedStatusWidth > 0 && mostForOthers >= othersLeast) {
        secondWidth = savedSecondWidth;
        statusWidth = savedStatusWidth;
        const Int32 othersWidth = static_cast<Int32> (secondWidth) + statusWidth + shortcutWidth;
        if (othersWidth > mostForOthers) {
            secondWidth = static_cast<short> (static_cast<Int32> (mostForOthers) * secondWidth / othersWidth);
            shortcutWidth = static_cast<short> (static_cast<Int32> (mostForOthers) * shortcutWidth / othersWidth);
            statusWidth = static_cast<short> (mostForOthers - secondWidth - shortcutWidth);
        }
    } else {
        // The automatic layout: the shortcut column a fifth of the list at most, the others share what it leaves.
        if (shortcutWidth > width / 5) {
            shortcutWidth = static_cast<short> (width / 5);
        }
        const short restWidth = static_cast<short> (width - shortcutWidth);
        if (secondWidth + statusWidth > restWidth * 2 / 3) {
            secondWidth = static_cast<short> (restWidth / 3);
            statusWidth = static_cast<short> (restWidth / 4);
        }
    }
    const short nameWidth = static_cast<short> (width - shortcutWidth - secondWidth - statusWidth);
    shownNameWidth = nameWidth;
    shownSecondWidth = secondWidth;
    shownStatusWidth = statusWidth;
    shownShortcutWidth = shortcutWidth;
    const short nameStart = static_cast<short> (starStart + StarColumnWidth);
    const short secondStart = static_cast<short> (nameStart + nameWidth);
    const short statusStart = static_cast<short> (secondStart + secondWidth);
    const short shortcutStart = static_cast<short> (statusStart + statusWidth);
    scriptList.SetHeaderItemText (ScriptEyeTab, GS::EmptyUniString);
    scriptList.SetTabFieldProperties (ScriptEyeTab, 0, eyeWidth, DG::ListBox::Center, DG::ListBox::NoTruncate, false);
    scriptList.SetHeaderItemSize (ScriptEyeTab, eyeWidth);
    scriptList.SetHeaderItemText (ScriptStarTab, StarText (true));
    scriptList.SetTabFieldProperties (ScriptStarTab, starStart, nameStart, DG::ListBox::Center, DG::ListBox::NoTruncate, false);
    scriptList.SetHeaderItemSize (ScriptStarTab, StarColumnWidth);
    scriptList.SetHeaderItemText (ScriptNameTab, ManagerText (ID_SCRIPT_MANAGER_STRINGS_NAME_COLUMN));
    scriptList.SetTabFieldProperties (ScriptNameTab, nameStart, secondStart, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
    scriptList.SetHeaderItemSize (ScriptNameTab, nameWidth);
    scriptList.SetHeaderItemText (ScriptSecondTab, ManagerText (secondText));
    scriptList.SetTabFieldProperties (ScriptSecondTab, secondStart, statusStart, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
    scriptList.SetHeaderItemSize (ScriptSecondTab, secondWidth);
    scriptList.SetHeaderItemText (ScriptThirdTab, ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_COLUMN));
    scriptList.SetTabFieldProperties (ScriptThirdTab, statusStart, shortcutStart, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
    scriptList.SetHeaderItemSize (ScriptThirdTab, statusWidth);
    scriptList.SetHeaderItemText (ScriptShortcutTab, onMine ? ManagerText (ID_SCRIPT_MANAGER_STRINGS_SHORTCUT_COLUMN) : GS::EmptyUniString);
    scriptList.SetTabFieldProperties (ScriptShortcutTab, shortcutStart, static_cast<short> (nameStart + width), DG::ListBox::Left, DG::ListBox::EndTruncate, false);
    scriptList.SetHeaderItemSize (ScriptShortcutTab, shortcutWidth);
    // Its border can be dragged on My scripts only (#4416).
    scriptList.SetHeaderItemSizeableFlag (ScriptShortcutTab, onMine);
    scriptList.SetHeaderItemMinSize (ScriptShortcutTab, onMine ? MinColumnWidth : static_cast<short> (0));

    // The arrow on the column the list is ordered by: up from A to Z (and for Recently updated, which starts with the
    // newest), down when reversed. The eye and the star columns are too narrow for an arrow next to their header, so
    // none shows when the list is ordered by one of them (#4412).
    short sortColumn = ScriptNameTab;
    bool reversed = mineSortReversed;
    if (onMine) {
        switch (mineSortOrder) {
            case MineSortOrder::Source:    sortColumn = ScriptSecondTab;   break;
            case MineSortOrder::Status:    sortColumn = ScriptThirdTab;    break;
            case MineSortOrder::Shortcut:  sortColumn = ScriptShortcutTab; break;
            case MineSortOrder::Shown:
            case MineSortOrder::Favourite: sortColumn = 0;                 break;
            default:                       sortColumn = ScriptNameTab;     break;
        }
    } else {
        sortColumn = sortOrder == SortOrder::Name ? ScriptNameTab : sortOrder == SortOrder::Status ? ScriptThirdTab :
            sortOrder == SortOrder::Favourite ? 0 : ScriptSecondTab;
        reversed = sortReversed;
    }
    for (short column = ScriptEyeTab; column <= ScriptShortcutTab; ++column) {
        scriptList.SetHeaderItemArrowType (column, column != sortColumn ? DG::ListBox::NoArrow : (reversed ? DG::ListBox::Down : DG::ListBox::Up));
    }
}

void ScriptManager::RefreshScriptList ()
{
    if (GetCurrentTab () == Tab::Mine) {
        RefreshLocalScriptList ();
        return;
    }
    // The selected script stays selected when it is still listed (selectedSlug, as the rows may point into a list
    // that was replaced since).
    const std::vector<DGUserData> filters = GetSelectedFilters ();
    shownScripts.clear ();
    for (size_t index : GetScriptsOfTabAndSearch ()) {
        if (MatchesFilters (index, filters)) {
            shownScripts.push_back (index);
        }
    }
    SortShownScripts ();

    const Gfx::Color grey (128, 128, 128);
    short itemToSelect = 0;
    // The scripts selected with selectedSlug stay selected with it (#4412)
    const bool keepsSeveral = selectedSlugs.Contains (selectedSlug);
    GS::Array<short> itemsToSelect;
    scriptList.DisableDraw ();
    if (scriptList.GetItemCount () > 0) {
        scriptList.DeleteItem (DG::ListBox::AllItems);
    }
    LayoutScriptListColumns ();   // each tab has its own columns
    for (size_t row = 0; row < shownScripts.size (); ++row) {
        const Script& script = scripts[shownScripts[row]];
        const short item = static_cast<short> (row + 1);
        scriptList.AppendItem ();
        scriptList.SetTabItemText (item, ScriptStarTab, StarText (IsFavourite (script)));
        scriptList.SetTabItemText (item, ScriptNameTab, script.name);

        // What the list is ordered by
        GS::UniString key;
        if (sortOrder == SortOrder::Author) {
            key = script.authorName;
        } else if (sortOrder == SortOrder::Updated) {
            key = script.versions.front ().date;
        } else {
            const short category = CategoryOrder (script.category);
            key = category < CategoryCount ? ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES + 1 + category) : script.category;
        }
        scriptList.SetTabItemText (item, ScriptSecondTab, key);

        const MarketplaceInstalls::InstalledScript* installed = GetInstalled (script);
        const ScriptVersion* update = GetUpdate (script);
        if (update != nullptr) {
            scriptList.SetTabItemText (item, ScriptThirdTab, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_UPDATE), update->version.ToPrintf ()));
            scriptList.SetTabItemFontStyle (item, ScriptThirdTab, DG::Font::Bold);
        } else if (installed != nullptr && installed->keep) {
            scriptList.SetTabItemText (item, ScriptThirdTab, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_KEPT), installed->version.ToPrintf ()));
        } else if (installed != nullptr) {
            scriptList.SetTabItemText (item, ScriptThirdTab, ManagerText (ID_SCRIPT_MANAGER_STRINGS_INSTALLED_COLUMN));
        } else if (IsNew (script)) {
            scriptList.SetTabItemText (item, ScriptThirdTab, ManagerText (ID_SCRIPT_MANAGER_STRINGS_NEW_COLUMN));
            scriptList.SetTabItemFontStyle (item, ScriptThirdTab, DG::Font::Bold);
        }
        // A script that does not fit is only listed with Compatible scripts only off: greyed out, the reason in its details.
        GS::UniString reason;
        if (!FitsThisArchicad (script, reason)) {
            for (short column = ScriptEyeTab; column <= ScriptThirdTab; ++column) {
                scriptList.SetTabItemColor (item, column, grey);
            }
        }
        if (script.slug == selectedSlug) {
            itemToSelect = item;
        } else if (keepsSeveral && selectedSlugs.Contains (script.slug)) {
            itemsToSelect.Push (item);
        }
    }
    if (itemToSelect == 0 && !shownScripts.empty ()) {
        itemToSelect = 1;
        itemsToSelect.Clear ();   // the script selected last is not listed: the first one alone
    }
    // The empty list says why: the catalogue is being read; it could not be read and no copy was kept (why, from where,
    // and Try again); else the search and the filters leave no script (Clear filters). These rows are never selected,
    // and GetSelectedScript reads only the rows of shownScripts.
    tryAgainRow = 0;
    noMatchRowShown = false;
    if (shownScripts.empty ()) {
        const Gfx::Color blue (0x00, 0x66, 0xCC);
        const auto addRow = [&] (const GS::UniString& text, const Gfx::Color& color) {
            scriptList.AppendItem ();
            const short row = static_cast<short> (scriptList.GetItemCount ());
            scriptList.SetTabItemText (row, ScriptNameTab, text);
            scriptList.SetTabItemColor (row, ScriptNameTab, color);
            return row;
        };
        if (catalogueLoading) {
            addRow (ManagerText (ID_SCRIPT_MANAGER_STRINGS_LOADING_CATALOGUE), grey);
        } else if (!hasCatalogue) {
            addRow (ManagerText (ID_SCRIPT_MANAGER_STRINGS_NOT_LOADED), Gfx::Color (0x00, 0x00, 0x00));
            if (!catalogueError.IsEmpty ()) {
                addRow (catalogueError, grey);
            }
            const GS::UniString url = catalogueErrorUrl.IsEmpty () ? CatalogueUrl () : catalogueErrorUrl;
            const short origin = !OfficePolicy::Current ().catalogueUrl.IsEmpty () ? ID_SCRIPT_MANAGER_STRINGS_URL_FROM_POLICY :
                !Config::Instance ().MarketplaceCatalogueUrl ().IsEmpty () ? ID_SCRIPT_MANAGER_STRINGS_URL_FROM_CONFIG :
                ID_SCRIPT_MANAGER_STRINGS_URL_DEFAULT;
            addRow (GS::UniString::Printf (ManagerText (origin), url.ToPrintf ()), grey);
            tryAgainRow = addRow (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TRY_AGAIN), blue);
        } else {
            noMatchRowShown = true;
            const short row = addRow (ManagerText (ID_SCRIPT_MANAGER_STRINGS_NO_MATCH), grey);
            scriptList.SetTabItemText (row, ScriptSecondTab, ManagerText (ID_SCRIPT_MANAGER_STRINGS_CLEAR_FILTERS));
            scriptList.SetTabItemColor (row, ScriptSecondTab, blue);
        }
    }
    if (itemToSelect > 0) {
        scriptList.SelectItem (itemToSelect);
        for (short item : itemsToSelect) {
            scriptList.SelectItem (item);
        }
    }
    scriptList.EnableDraw ();
    scriptList.Redraw ();

    RefreshBatchButtons ();
    RefreshDetails ();
}

const ScriptManager::Script* ScriptManager::GetSelectedScript () const
{
    if (GetCurrentTab () != Tab::Get) {
        return nullptr;
    }
    const short item = scriptList.GetSelectedItem ();
    if (item < 1 || static_cast<size_t> (item) > shownScripts.size () || shownScripts[static_cast<size_t> (item - 1)] >= scripts.size ()) {
        return nullptr;
    }
    return &scripts[shownScripts[static_cast<size_t> (item - 1)]];
}

// The catalogue's script the details show: the selected one on Marketplace, the selected marketplace script on My
// scripts.
const ScriptManager::Script* ScriptManager::GetDetailsScript () const
{
    if (GetCurrentTab () == Tab::Get) {
        return GetSelectedScript ();
    }
    const LocalScript* localScript = GetSelectedLocalScript ();
    return localScript != nullptr ? GetMarketplaceScript (*localScript) : nullptr;
}

void ScriptManager::RefreshDetails ()
{
    if (GetCurrentTab () == Tab::Mine) {
        RefreshLocalDetails ();
    } else {
        RefreshGetDetails ();
    }
    ApplyNarrowVisibility ();
    LayoutDetails ();
}

void ScriptManager::ApplyNarrowVisibility ()
{
    if (!isNarrow) {
        return;
    }
    DG::Item* const wideOnlyItems[] = {
        &archicadLabel, &archicadValue, &tapirLabel, &tapirValue, &licenceLabel, &licenceValue, &whatIsNewTitle,
        &changelogText, &catalogueTimeText, &versionLabel, &versionPopUp, &keepCheckBox, &copyButton, &removeButton,
        &folderButton, &reportButton, &undoText, &undoButton, &updateAllButton, &shareButton,
        &scriptsPageButton, &creatorList, &categoryLabel, &categoryValue, &versionStateText, &shortcutLabel,
        &shortcutPopUp, &menuNameLabel, &menuNameEdit
    };
    for (DG::Item* item : wideOnlyItems) {
        item->SetVisibility (false);
    }
}

// The Version pop-up: the versions that can be downloaded, and the installed one, newest first, with their day. The
// one chosen at first is the update, else the installed version, else the newest that fits.
void ScriptManager::RefreshVersions (const Script* script)
{
    isFillingVersions = true;
    while (versionPopUp.GetItemCount () > 0) {
        versionPopUp.DeleteItem (DG::PopUp::BottomItem);
    }
    if (script != nullptr && script->inCatalogue) {
        const MarketplaceInstalls::InstalledScript* installed = GetInstalled (*script);
        const ScriptVersion* update = GetUpdate (*script);
        short updateItem = 0;
        short installedItem = 0;
        short newestFittingItem = 0;
        const GS::UniString pinnedVersion = OfficePolicy::Current ().PinnedVersion (script->slug);
        for (size_t i = 0; i < script->versions.size (); ++i) {
            const ScriptVersion& version = script->versions[i];
            const bool isInstalled = installed != nullptr && installed->version == version.version;
            if (!isInstalled && (version.url.IsEmpty () || version.sha256.IsEmpty ())) {
                continue;
            }
            GS::UniString text = version.date.IsEmpty () ? version.version :
                GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_VERSION_ITEM), version.version.ToPrintf (), version.date.ToPrintf ());
            const bool isPinned = !pinnedVersion.IsEmpty () && version.version == pinnedVersion;
            if (isInstalled && isPinned) {
                text = GS::UniString::Printf (RSGetIndString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_VERSION_INSTALLED_PINNED, ACAPI_GetOwnResModule ()), text.ToPrintf ());
            } else if (isInstalled) {
                text = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_VERSION_INSTALLED), text.ToPrintf ());
            } else if (isPinned) {
                // The only version offered, as the office policy pins it (#3040): not the newest one.
                text = GS::UniString::Printf (RSGetIndString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_VERSION_PINNED, ACAPI_GetOwnResModule ()), text.ToPrintf ());
            } else if (i == 0) {
                text = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_VERSION_NEWEST), text.ToPrintf ());
            }
            GS::UniString reason;
            const bool fits = FitsThisArchicad (version, reason);
            if (!fits) {
                text = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_VERSION_NOT_FITTING), text.ToPrintf ());
            }
            versionPopUp.AppendItem ();
            const short item = versionPopUp.GetItemCount ();
            versionPopUp.SetItemText (item, text);
            versionPopUp.SetItemValue (item, static_cast<DGUserData> (i + 1));
            if (&version == update) {
                updateItem = item;
            }
            if (isInstalled) {
                installedItem = item;
            }
            if (fits && newestFittingItem == 0) {
                newestFittingItem = item;
            }
        }
        short itemToSelect = updateItem != 0 ? updateItem : installedItem != 0 ? installedItem : newestFittingItem != 0 ? newestFittingItem : static_cast<short> (1);
        if (versionPopUp.GetItemCount () > 0) {
            versionPopUp.SelectItem (itemToSelect);
        }
    }
    const bool hasVersions = versionPopUp.GetItemCount () > 0;
    versionLabel.SetVisibility (hasVersions);
    versionPopUp.SetVisibility (hasVersions);
    isFillingVersions = false;
}

const ScriptManager::ScriptVersion* ScriptManager::GetChosenVersion (const Script& script) const
{
    const short item = versionPopUp.GetSelectedItem ();
    if (item < 1 || item > versionPopUp.GetItemCount ()) {
        return nullptr;
    }
    const DGUserData value = versionPopUp.GetItemValue (item);
    if (value < 1 || static_cast<size_t> (value) > script.versions.size ()) {
        return nullptr;
    }
    return &script.versions[static_cast<size_t> (value - 1)];
}

static bool NeedsNewerTapir (const ScriptManager::ScriptVersion& version)
{
    return ScriptRequirements::CheckMinTapirVersion (version.minTapirVersion.ToCStr (CC_UTF8).Get (), ADDON_VERSION) ==
        ScriptRequirements::MinTapirVersionResult::TooOld;
}

// Install on Marketplace, the Update button on Installed: Install, Install <version>, Update to <version> or Go back
// to <version>, for the version chosen in the Version pop-up. Installed leaves it out while the installed version
// is chosen.
void ScriptManager::RefreshVersionButton (const Script* script)
{
    const bool onGet = GetCurrentTab () == Tab::Get;
    DG::Button& button = onGet ? installButton : updateButton;
    const ScriptVersion* chosen = script != nullptr ? GetChosenVersion (*script) : nullptr;
    const MarketplaceInstalls::InstalledScript* installed = script != nullptr ? GetInstalled (*script) : nullptr;
    if (chosen == nullptr) {
        button.SetText (installLabelText);
        button.SetVisibility (false);
        button.Disable ();
        return;
    }
    // A version that needs a newer Tapir does not run here, so it is not installed (#4426): the button updates Tapir
    // when a Tapir that is enough is known, looks for the latest Tapir when it is not known, else it is disabled and
    // the Tapir row and the tooltip say why. One not made for this Archicad can be installed: that list only says
    // where its author tested it.
    const bool installedChosen = installed != nullptr && installed->version == chosen->version;
    if (!installedChosen && NeedsNewerTapir (*chosen)) {
        GS::UniString version;
        const TapirPalette::ScriptUpdateOffer offer = TapirPalette::GetScriptUpdateOffer (chosen->minTapirVersion, version);
        if (offer == TapirPalette::ScriptUpdateOffer::Update || offer == TapirPalette::ScriptUpdateOffer::Unknown) {
            button.SetText (offer == TapirPalette::ScriptUpdateOffer::Update ?
                GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_UPDATE_TAPIR_TO), version.ToPrintf ()) :
                ManagerText (ID_SCRIPT_MANAGER_STRINGS_CHECK_TAPIR_UPDATES));
            button.Enable ();
            button.SetVisibility (true);
            return;
        }
    }
    GS::UniString text;
    bool enabled = !chosen->url.IsEmpty () && !chosen->sha256.IsEmpty () && !NeedsNewerTapir (*chosen);
    if (installed == nullptr) {
        text = (chosen == &script->versions.front ()) ? installLabelText :
            GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_INSTALL_VERSION), chosen->version.ToPrintf ());
    } else if (installed->version == chosen->version) {
        text = ManagerText (ID_SCRIPT_MANAGER_STRINGS_INSTALLED_COLUMN);
        enabled = false;
    } else {
        // Newer when it comes before the installed version (newest first), or by its number when that is not listed
        bool isNewer = false;
        bool installedListed = false;
        for (const ScriptVersion& version : script->versions) {
            if (version.version == installed->version) {
                installedListed = true;
                break;
            }
            if (&version == chosen) {
                isNewer = true;
            }
        }
        if (!installedListed) {
            isNewer = IsNewerVersion (chosen->version, installed->version);
        }
        text = GS::UniString::Printf (ManagerText (isNewer ? ID_SCRIPT_MANAGER_STRINGS_UPDATE_TO : ID_SCRIPT_MANAGER_STRINGS_GO_BACK_TO), chosen->version.ToPrintf ());
    }
    button.SetText (text);
    button.SetStatus (enabled);
    if (onGet) {
        // Marketplace's Install / Update under the list installs the newest version and updates to the update (#4412),
        // so the details' button is only there for another version: "Install 1.0.0", "Go back to 1.0.0".
        const ScriptVersion* listVersion = installed != nullptr ? GetUpdate (*script) :
            CanInstall (*script) ? &script->versions.front () : nullptr;
        button.SetVisibility (chosen != listVersion && (installed == nullptr || installed->version != chosen->version));
    } else {
        button.SetVisibility (installed == nullptr || installed->version != chosen->version);
    }
}

void ScriptManager::RefreshGetDetails ()
{
    // The controls of Installed
    DG::Item* const mineItems[] = {
        &resultText, &runButton, &stopButton, &outputButton, &fixButton, &copyButton, &removeButton, &updateButton,
        &folderButton, &keepCheckBox, &whatIsNewTitle, &changelogText, &shortcutLabel, &shortcutPopUp,
        &menuNameLabel, &menuNameEdit
    };
    for (DG::Item* item : mineItems) {
        item->SetVisibility (false);
    }
    licenceLabel.SetText (licenceLabelText);
    ClearLinks ();
    const Script* script = GetSelectedScript ();
    DG::Item* const detailItems[] = {
        &nameText, &bylineText, &versionStateText, &summaryText, &changesLabel, &changesValue, &archicadLabel,
        &archicadValue, &tapirLabel, &tapirValue, &licenceLabel, &licenceValue, &installButton, &reportButton
    };
    for (DG::Item* item : detailItems) {
        item->SetVisibility (script != nullptr);
    }
    if (script == nullptr) {
        categoryLabel.SetVisibility (false);
        categoryValue.SetVisibility (false);
    }
    followCheckBox.SetVisibility (script != nullptr && !script->authorName.IsEmpty ());
    RefreshReadme (script);
    RefreshVersions (script);
    RefreshVersionButton (script);
    if (script == nullptr) {
        return;
    }
    selectedSlug = script->slug;
    followCheckBox.SetState (IsFollowing (*script));

    // The name as the title, the author as a link, then the versions under it (#4426)
    nameText.SetText (script->name);
    ShowAuthorLink (*script);
    ShowVersionState (*script);
    // What it does; for a script that does not fit (listed greyed out with Compatible scripts only off), why first.
    GS::UniString reason;
    if (!FitsThisArchicad (*script, reason)) {
        summaryText.SetText (reason + " - " + script->summary);
    } else {
        summaryText.SetText (script->summary);
    }

    // What it changes: the badge of the entry script's header; the row is left out when the header has none.
    const GS::UniString badge = GetChangesBadge (script->changes);
    changesLabel.SetVisibility (!badge.IsEmpty ());
    changesValue.SetVisibility (!badge.IsEmpty ());
    changesValue.SetText (badge);
    ShowCategory (script->category, false);

    // The requirements of the version chosen in the Version pop-up, checked against this Archicad and Tapir.
    const ScriptVersion* chosen = GetChosenVersion (*script);
    const ScriptVersion& shown = chosen != nullptr ? *chosen : script->versions.front ();
    ShowRequirements (shown.archicadVersions, shown.minTapirVersion);
    ShowLicence (script->license);
}

void ScriptManager::ClearLinks ()
{
    linkedCreator = GS::EmptyUniString;
    linkedCategory = -1;
    linkedLicenceUrl = GS::EmptyUniString;
    SetLinkStyle (bylineText, false);
    SetLinkStyle (categoryValue, false);
    SetLinkStyle (licenceValue, false);
    SetWarningStyle (archicadValue, false);
    SetWarningStyle (tapirValue, false);
}

// "by Parikshit Wadhwa (3 scripts)": the scripts of the catalogue shown that have the same creator; a click shows only
// them on Marketplace.
void ScriptManager::ShowAuthorLink (const Script& script)
{
    const GS::UniString key = AuthorKey (script);
    int count = 0;
    for (const Script& other : scripts) {
        if (other.inCatalogue && AuthorKey (other) == key) {
            ++count;
        }
    }
    const GS::UniString author = script.authorName.IsEmpty () ? script.authorGithub : script.authorName;
    bylineText.SetText (count == 1 ? GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BY_AUTHOR_ONE), author.ToPrintf ()) :
        GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BY_AUTHOR), author.ToPrintf (), count));
    linkedCreator = script.inCatalogue && count > 0 ? key : GS::EmptyUniString;
    SetLinkStyle (bylineText, !linkedCreator.IsEmpty ());
}

// "1.2.0 available", "1.0.0 installed - 1.2.0 available" or "1.2.0 installed (latest)"
void ScriptManager::ShowVersionState (const Script& script)
{
    const MarketplaceInstalls::InstalledScript* installed = GetInstalled (script);
    const ScriptVersion& newest = script.versions.front ();
    const GS::UniString pinnedVersion = OfficePolicy::Current ().PinnedVersion (script.slug);
    if (installed != nullptr && !pinnedVersion.IsEmpty () && installed->version == pinnedVersion) {
        // The version the office policy pins (#3040), not necessarily the latest one, as the Version pop-up says.
        versionStateText.SetText (GS::UniString::Printf (RSGetIndString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_STATE_PINNED, ACAPI_GetOwnResModule ()),
            installed->version.ToPrintf ()));
    } else if (installed != nullptr && installed->version == newest.version) {
        versionStateText.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATE_LATEST), installed->version.ToPrintf ()));
    } else if (installed != nullptr) {
        versionStateText.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATE_INSTALLED),
            installed->version.ToPrintf (), newest.version.ToPrintf ()));
    } else {
        versionStateText.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATE_AVAILABLE), newest.version.ToPrintf ()));
    }
    versionStateText.SetVisibility (true);
}

// "Category: Documentation / layouts (5 scripts)": on Marketplace the catalogue's scripts of the category, on My
// scripts the scripts of the palette with it, so the number is what a click on it lists. A category the add-on does not
// know is shown as it is, without a link; none leaves the row out.
void ScriptManager::ShowCategory (const GS::UniString& category, bool onMine)
{
    const short order = category.IsEmpty () ? CategoryCount : CategoryOrder (category);
    categoryLabel.SetVisibility (!category.IsEmpty ());
    categoryValue.SetVisibility (!category.IsEmpty ());
    if (category.IsEmpty ()) {
        return;
    }
    if (order >= CategoryCount) {
        categoryValue.SetText (category);
        SetLinkStyle (categoryValue, false);
        return;
    }
    int count = 0;
    if (onMine) {
        for (const LocalScript& local : localScripts) {
            if (local.info.category == category) {
                ++count;
            }
        }
    } else {
        for (const Script& other : scripts) {
            if (other.inCatalogue && other.category == category) {
                ++count;
            }
        }
    }
    const GS::UniString name = ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES + 1 + order);
    categoryValue.SetText (count == 1 ? GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_CATEGORY_COUNT_ONE), name.ToPrintf ()) :
        GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_CATEGORY_COUNT), name.ToPrintf (), count));
    linkedCategory = count > 0 ? order : static_cast<short> (-1);
    SetLinkStyle (categoryValue, linkedCategory >= 0);
}

// "26–30 ✓ (this is Archicad 27)" and "1.8.0 or newer ✗ (this is 1.7.2): Tapir 3.2.0 has it" (or why no update can
// help, TapirPalette::GetScriptUpdateOffer), in the warning colour when this machine does not meet it; a row without a
// value is left out.
void ScriptManager::ShowRequirements (const std::vector<int>& archicadVersions, const GS::UniString& minTapirVersion)
{
    const GS::UniString met ("\xE2\x9C\x93", CC_UTF8);
    const GS::UniString notMet ("\xE2\x9C\x97", CC_UTF8);

    const int archicadVersion = static_cast<int> (VersionChecker::ArchicadMainVersion ());
    const bool hasArchicad = !archicadVersions.empty ();
    archicadLabel.SetVisibility (hasArchicad);
    archicadValue.SetVisibility (hasArchicad);
    if (hasArchicad) {
        const bool listed = ScriptRequirements::IsArchicadVersionListed (archicadVersions, archicadVersion);
        archicadValue.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_ARCHICAD_CHECK),
            JoinArchicadVersions (archicadVersions).ToPrintf (), (listed ? met : notMet).ToPrintf (), archicadVersion));
        SetWarningStyle (archicadValue, !listed);
    }

    const bool hasTapir = !minTapirVersion.IsEmpty ();
    tapirLabel.SetVisibility (hasTapir);
    tapirValue.SetVisibility (hasTapir);
    if (hasTapir) {
        const bool tooOld = ScriptRequirements::CheckMinTapirVersion (minTapirVersion.ToCStr (CC_UTF8).Get (), ADDON_VERSION) ==
            ScriptRequirements::MinTapirVersionResult::TooOld;
        const GS::UniString needed = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_OR_NEWER), minTapirVersion.ToPrintf ());
        const GS::UniString installed (ADDON_VERSION);
        if (!tooOld) {
            tapirValue.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TAPIR_CHECK),
                needed.ToPrintf (), met.ToPrintf (), installed.ToPrintf ()));
        } else {
            // What the update offers for it (#4426): the Install or Update button does it.
            GS::UniString version;
            switch (TapirPalette::GetScriptUpdateOffer (minTapirVersion, version)) {
                case TapirPalette::ScriptUpdateOffer::Update:
                    tapirValue.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TAPIR_UPDATE_AVAILABLE),
                        needed.ToPrintf (), notMet.ToPrintf (), installed.ToPrintf (), version.ToPrintf ()));
                    break;
                case TapirPalette::ScriptUpdateOffer::NotEnough:
                    tapirValue.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TAPIR_NOT_ENOUGH),
                        needed.ToPrintf (), notMet.ToPrintf (), installed.ToPrintf (), version.ToPrintf ()));
                    break;
                case TapirPalette::ScriptUpdateOffer::NotForThisArchicad:
                    tapirValue.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TAPIR_NOT_FOR_AC),
                        needed.ToPrintf (), notMet.ToPrintf (), installed.ToPrintf (), version.ToPrintf (), archicadVersion));
                    break;
                case TapirPalette::ScriptUpdateOffer::Pending:
                    tapirValue.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TAPIR_PENDING),
                        needed.ToPrintf (), notMet.ToPrintf (), installed.ToPrintf (), version.ToPrintf ()));
                    break;
                case TapirPalette::ScriptUpdateOffer::Unknown:
                default:
                    tapirValue.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TAPIR_CHECK_UPDATE),
                        needed.ToPrintf (), notMet.ToPrintf (), installed.ToPrintf ()));
                    break;
            }
        }
        SetWarningStyle (tapirValue, tooOld);
    }
}

// The licence, a link to its text on opensource.org for an SPDX identifier.
void ScriptManager::ShowLicence (const GS::UniString& license)
{
    licenceLabel.SetText (licenceLabelText);
    licenceValue.SetText (license);
    linkedLicenceUrl = GetLicenceUrl (license);
    SetLinkStyle (licenceValue, !linkedLicenceUrl.IsEmpty ());
}

void ScriptManager::RefreshReadme (const Script* script)
{
    // The README and the screenshots at the commit of the newest version: the catalogue's screenshots are the ones
    // of that commit, the newest of the script's folder (see tools/generate_catalogue.py).
    const GS::UniString folder = (script != nullptr && script->inCatalogue) ? GetVersionWebFolder (script->versions.front ()) : GS::EmptyUniString;
    // A catalogue on this computer (a file:// address, an office's or a test's): the README next to the script's file,
    // read from disk with its pictures, as for a script of one's own (#4424)
    if (folder.IsEmpty () && script != nullptr && script->inCatalogue && script->versions.front ().url.BeginsWith (GS::UniString ("file://"))) {
        IO::Location readmeLocation = OfficePolicy::LocationOf (script->versions.front ().url);
        readmeLocation.DeleteLastLocalName ();
        readmeLocation.AppendToLocal (IO::Name ("README.md"));
        std::vector<char> markdown;
        const bool hasReadme = MarketplaceInstalls::ReadFileBytes (readmeLocation, markdown) && !markdown.empty ();
        readmeBrowser.SetVisibility (hasReadme);
        const GS::UniString key = hasReadme ? GS::UniString ("file:") + LocationText (readmeLocation) : GS::EmptyUniString;
        if (key != shownReadmeFolder) {
            shownReadmeFolder = key;
            readmeBrowser.LoadHTML (hasReadme ? BuildLocalReadmePage (readmeLocation, markdown) : GS::UniString ("<!DOCTYPE html><html><body></body></html>"));
        }
        return;
    }
    readmeBrowser.SetVisibility (!folder.IsEmpty ());
    // The page is only loaded again for another script: the details are refreshed on every key typed in the search.
    if (folder == shownReadmeFolder) {
        return;
    }
    shownReadmeFolder = folder;
    readmeBrowser.LoadHTML (folder.IsEmpty () ? GS::UniString ("<!DOCTYPE html><html><body></body></html>") : BuildReadmePage (folder, script->screenshots));
}

void ScriptManager::ShowInstallError (const Script& script, bool isUpdate, const GS::UniString& reason) const
{
    DGAlert (DG_ERROR, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALERT_TITLE),
        GS::UniString::Printf (ManagerText (isUpdate ? ID_SCRIPT_MANAGER_STRINGS_UPDATE_FAILED : ID_SCRIPT_MANAGER_STRINGS_INSTALL_FAILED), script.name.ToPrintf ()),
        reason, ManagerText (ID_SCRIPT_MANAGER_STRINGS_OK));
}

void ScriptManager::ShowError (const GS::UniString& text, const GS::UniString& details) const
{
    DGAlert (DG_ERROR, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALERT_TITLE), text, details, ManagerText (ID_SCRIPT_MANAGER_STRINGS_OK));
}

bool ScriptManager::Install (const Script& script, const ScriptVersion& version)
{
    // An update when another version of the script is installed: that version's folder is removed afterwards.
    GS::UniString oldVersion;
    if (const MarketplaceInstalls::InstalledScript* current = GetInstalled (script)) {
        if (current->version != version.version) {
            oldVersion = current->version;
        }
    }
    const bool isUpdate = !oldVersion.IsEmpty ();
    // A kept built-in script (#3047) is copied from the built-in script's file, not downloaded.
    const bool isLocalCopy = !version.localFile.IsEmpty ();

    if (!isLocalCopy && (version.url.IsEmpty () || version.sha256.IsEmpty ())) {
        ShowInstallError (script, isUpdate, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_NO_DOWNLOAD), version.version.ToPrintf ()));
        return false;
    }
    // They become the path Documents/Tapir/marketplace/<slug>/<version>/<entry>.
    const GS::UniString* const names[] = { &script.slug, &version.version, &script.entry };
    for (const GS::UniString* name : names) {
        if (!MarketplaceInstalls::IsSafeName (*name)) {
            ShowInstallError (script, isUpdate, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_UNSAFE_NAME), name->ToPrintf ()));
            return false;
        }
    }

    // Asked once per author, before their first script is installed; Tapir's own built-in scripts need no question.
    const GS::UniString authorKey = AuthorKey (script);
    if (!script.builtIn && !installs.IsAuthorAllowed (authorKey)) {
        const GS::UniString author = script.authorName.IsEmpty () ? script.authorGithub : script.authorName;
        const short response = DGAlert (DG_WARNING, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALERT_TITLE),
            GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALLOW_AUTHOR), author.ToPrintf (), author.ToPrintf ()),
            GS::EmptyUniString,
            ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALLOW),
            ManagerText (ID_SCRIPT_MANAGER_STRINGS_CANCEL));
        if (response != DG_OK) {
            return false;
        }
    }

    // Everything is downloaded (or read) and checked before anything is written.
    std::vector<char> code;
    GS::UniString error;
    if (isLocalCopy) {
        // The version is the hash of the code, so a file that changed since it was listed is not copied under it.
        if (!MarketplaceInstalls::ReadFileBytes (version.localFile, code) || MarketplaceInstalls::BuiltInVersion (code) != version.version) {
            ShowInstallError (script, isUpdate, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_READ_FAILED), LocationText (version.localFile).ToPrintf ()));
            return false;
        }
    } else {
        if (!DownloadBytes (version.url, code, error)) {
            ShowInstallError (script, isUpdate, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_DOWNLOAD_FAILED), script.entry.ToPrintf (), error.ToPrintf ()));
            return false;
        }
        const GS::UniString actualHash (Sha256::HexDigest (code.data (), code.size ()).c_str ());
        const GS::UniString expectedHash = ToLowerCased (version.sha256);
        if (actualHash != expectedHash) {
            ShowInstallError (script, isUpdate, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_HASH_MISMATCH),
                script.entry.ToPrintf (), actualHash.ToPrintf (), expectedHash.ToPrintf ()));
            return false;
        }
    }

    // The helpers of the built-in scripts when the script imports them: from main, or for a kept built-in script the
    // ones next to it, which are the ones it ran with (from main when one is missing).
    std::vector<std::pair<IO::RelativeLocation, std::vector<char>>> helpers;
    if (ImportsHelpers (code)) {
        for (const auto& helper : HelperFiles) {
            const GS::UniString relativePath = GS::UniString (helper[0]) + "/" + helper[1];
            IO::RelativeLocation relativeLocation;
            relativeLocation.Append (IO::Name (helper[0]));
            relativeLocation.Append (IO::Name (helper[1]));
            std::vector<char> content;
            if (isLocalCopy) {
                IO::Location localHelper = version.localFile;
                localHelper.DeleteLastLocalName ();
                localHelper.AppendToLocal (relativeLocation);
                if (MarketplaceInstalls::ReadFileBytes (localHelper, content, true)) {
                    helpers.emplace_back (relativeLocation, std::move (content));
                    continue;
                }
            }
            if (!DownloadBytes (GS::UniString (HelpersBaseUrl) + relativePath, content, error, true)) {
                ShowInstallError (script, isUpdate, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_DOWNLOAD_FAILED), relativePath.ToPrintf (), error.ToPrintf ()));
                return false;
            }
            helpers.emplace_back (relativeLocation, std::move (content));
        }
    }

    // Documents/Tapir/marketplace/<slug>/<version>/, written from scratch; removed again when a file fails.
    const IO::Location versionFolder = MarketplaceInstalls::GetVersionFolder (script.slug, version.version);
    IO::fileSystem.Delete (versionFolder);
    IO::Location failedFile;
    bool written = IO::fileSystem.CreateFolderTree (versionFolder) == NoError;
    if (!written) {
        failedFile = versionFolder;
    }
    if (written) {
        IO::Location entryLocation = versionFolder;
        entryLocation.AppendToLocal (IO::Name (script.entry));
        if (!WriteFileBytes (entryLocation, code)) {
            written = false;
            failedFile = entryLocation;
        }
    }
    for (const auto& helper : helpers) {
        if (!written) {
            break;
        }
        IO::Location helperLocation = versionFolder;
        helperLocation.AppendToLocal (helper.first);
        IO::Location helperFolder = helperLocation;
        helperFolder.DeleteLastLocalName ();
        if (IO::fileSystem.CreateFolderTree (helperFolder) != NoError || !WriteFileBytes (helperLocation, helper.second)) {
            written = false;
            failedFile = helperLocation;
        }
    }
    if (!written) {
        IO::fileSystem.Delete (versionFolder);
        ShowInstallError (script, isUpdate, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_WRITE_FAILED), LocationText (failedFile).ToPrintf ()));
        return false;
    }

    // Kept at this version when a newer version that fits and can be downloaded exists: the user chose this one,
    // so no update is offered for it (Keep this version unticks it). A kept built-in script is never updated anyway.
    bool keep = false;
    if (!script.builtIn) {
        for (const ScriptVersion& other : script.versions) {
            if (other.version == version.version) {
                break;
            }
            GS::UniString reason;
            if (!other.url.IsEmpty () && !other.sha256.IsEmpty () && FitsThisArchicad (other, reason)) {
                keep = true;
                break;
            }
        }
    }

    // installed.json, read again first so that nothing written since the window loaded it is lost.
    installs = MarketplaceInstalls::Load ();
    MarketplaceInstalls::InstalledScript* existing = installs.Find (script.slug);
    MarketplaceInstalls::InstalledScript previous;
    if (existing != nullptr) {
        previous = *existing;
    }
    MarketplaceInstalls::InstalledScript installed;
    installed.slug = script.slug;
    installed.name = script.name;
    installed.version = version.version;
    installed.entry = script.entry;
    installed.enabled = existing != nullptr ? existing->enabled : true;
    installed.authorAllowed = true;
    installed.keep = (existing != nullptr && existing->version == version.version) ? existing->keep : keep;
    installed.builtIn = script.builtIn;
    if (existing != nullptr) {
        *existing = installed;
    } else {
        installs.scripts.push_back (installed);
    }
    if (!script.builtIn && !installs.IsAuthorAllowed (authorKey)) {
        installs.allowedAuthors.Push (authorKey);
    }
    if (!MarketplaceInstalls::Save (installs)) {
        IO::Location installedFile = MarketplaceInstalls::GetMarketplaceFolder ();
        installedFile.AppendToLocal (IO::Name ("installed.json"));
        ShowInstallError (script, isUpdate, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_WRITE_FAILED), LocationText (installedFile).ToPrintf ()));
        IO::fileSystem.Delete (versionFolder);
        LoadInstalls ();
        return false;
    }

    // Another version: the old version's folder goes only now that the new one is written and listed, and a shortcut
    // slot that pointed at the old version points at the new one (shown or hidden was kept above).
    if (!previous.version.IsEmpty () && previous.version != version.version) {
        const IO::Location oldVersionFolder = MarketplaceInstalls::GetVersionFolder (script.slug, previous.version);
        IO::Location newEntryLocation = versionFolder;
        newEntryLocation.AppendToLocal (IO::Name (script.entry));
        ReplaceShortcutSlotsIn (oldVersionFolder, newEntryLocation);
        IO::fileSystem.Delete (oldVersionFolder);
        ACAPI_WriteReport (ManagerText (ID_SCRIPT_MANAGER_STRINGS_UPDATED_REPORT), false,
            script.name.ToPrintf (), previous.version.ToPrintf (), version.version.ToPrintf (), LocationText (versionFolder).ToPrintf ());
        return true;
    }

    ACAPI_WriteReport (ManagerText (ID_SCRIPT_MANAGER_STRINGS_INSTALLED_REPORT), false,
        script.name.ToPrintf (), version.version.ToPrintf (), LocationText (versionFolder).ToPrintf ());
    return true;
}

// Moves the script's folder to removed-scripts, takes it out of installed.json and clears its shortcut slots (a kept
// built-in script's slots run the built-in script again), remembering all of it for Undo.
bool ScriptManager::Uninstall (const Script& script)
{
    installs = MarketplaceInstalls::Load ();
    const MarketplaceInstalls::InstalledScript* found = installs.Find (script.slug);
    if (found == nullptr) {
        return false;
    }
    const MarketplaceInstalls::InstalledScript installed = *found;
    const IO::Location scriptFolder = MarketplaceInstalls::GetScriptFolder (script.slug);
    const IO::Location removedFolder = MarketplaceInstalls::GetRemovedScriptsFolder ();
    const IO::Location movedTo = UniqueLocation (removedFolder, script.slug, GS::EmptyUniString);
    if (IO::fileSystem.CreateFolderTree (removedFolder) != NoError || IO::fileSystem.Move (scriptFolder, movedTo) != NoError) {
        ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_MOVE_FAILED), LocationText (scriptFolder).ToPrintf (), LocationText (removedFolder).ToPrintf ()));
        return false;
    }

    std::vector<MarketplaceInstalls::InstalledScript> kept;
    for (const MarketplaceInstalls::InstalledScript& other : installs.scripts) {
        if (other.slug != script.slug) {
            kept.push_back (other);
        }
    }
    installs.scripts = std::move (kept);
    if (!MarketplaceInstalls::Save (installs)) {
        IO::fileSystem.Move (movedTo, scriptFolder);
        ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REMOVE_FAILED), script.name.ToPrintf ()));
        LoadInstalls ();
        return false;
    }

    undo = UndoAction ();
    undo.name = script.name;
    undo.movedTo = movedTo;
    undo.movedFrom = scriptFolder;
    undo.hasInstalled = true;
    undo.installed = installed;
    const IO::Location slotTarget = installed.builtIn ? MarketplaceInstalls::GetBuiltInScript (installed.entry) : IO::Location ();
    undo.slots = ReplaceShortcutSlots (scriptFolder, true, slotTarget);
    ACAPI_WriteReport (ManagerText (ID_SCRIPT_MANAGER_STRINGS_MOVED_REPORT), false, script.name.ToPrintf (), LocationText (movedTo).ToPrintf ());
    ShowUndo (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_UNINSTALLED), script.name.ToPrintf ()));
    return true;
}

// Keep this version of a built-in script (#3047, taken over from #3340): a copy of it is installed like a marketplace
// script, under the slug builtin-<file name>, and the Tapir Palette lists the copy in its place, also after Tapir is
// updated. "Use Tapir's version" (Uninstall) goes back to the built-in script.
void ScriptManager::KeepBuiltIn (const LocalScript& localScript)
{
    const GS::UniString& entry = localScript.builtInEntry;
    Script script;
    script.slug = "builtin-" + StemOf (entry);
    script.name = localScript.name;
    script.entry = entry;
    script.inCatalogue = false;
    script.builtIn = true;

    std::vector<char> code;
    if (!MarketplaceInstalls::ReadFileBytes (localScript.fileLocation, code)) {
        ShowInstallError (script, false, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_READ_FAILED), LocationText (localScript.fileLocation).ToPrintf ()));
        return;
    }
    ScriptVersion version;
    version.version = MarketplaceInstalls::BuiltInVersion (code);
    version.localFile = localScript.fileLocation;
    script.versions.push_back (version);
    if (!Install (script, version)) {
        return;
    }

    // A shortcut slot of the built-in script runs the kept copy from now on, as the built-in script is no longer listed.
    IO::Location keptEntry = MarketplaceInstalls::GetVersionFolder (script.slug, version.version);
    keptEntry.AppendToLocal (IO::Name (entry));
    ReplaceShortcutSlots (localScript.fileLocation, false, keptEntry);
    selectedLocalLocation = keptEntry;
    LoadInstalls ();
    NotifyPalette ();   // the palette lists the kept copy in place of the built-in script, and refills Installed
    RefreshAll ();
}

void ScriptManager::SetKept (const Script& script, bool keep)
{
    installs = MarketplaceInstalls::Load ();
    MarketplaceInstalls::InstalledScript* installed = installs.Find (script.slug);
    if (installed == nullptr) {
        return;
    }
    installed->keep = keep;
    if (!MarketplaceInstalls::Save (installs)) {
        ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_WRITE_FAILED), script.name.ToPrintf ()));
    }
    LoadInstalls ();
    NotifyPalette ();
    RefreshAll ();
}

bool ScriptManager::UpdateAll ()
{
    // Copies: each update re-reads installed.json and rebuilds the list.
    std::vector<std::pair<Script, ScriptVersion>> updates;
    for (const Script& script : scripts) {
        const ScriptVersion* update = GetUpdate (script);
        if (update != nullptr) {
            updates.emplace_back (script, *update);
        }
    }
    bool anyUpdated = false;
    for (const auto& update : updates) {
        if (Install (update.first, update.second)) {
            anyUpdated = true;
            LoadInstalls ();
        }
    }
    return anyUpdated;
}

// ---- Installed ----

void ScriptManager::LoadLocalScripts ()
{
    localScripts = localActions.getScripts ();
    CollectLocalSources ();
}

void ScriptManager::CollectLocalSources ()
{
    localSources.Clear ();
    const Int32 firstSources[] = { ID_LOCAL_SCRIPT_STRINGS_BUILT_IN, ID_LOCAL_SCRIPT_STRINGS_MARKETPLACE, ID_LOCAL_SCRIPT_STRINGS_MY_SCRIPTS };
    for (Int32 index : firstSources) {
        const GS::UniString source = FixedSourceName (index);   // as Tapir > Settings... renamed it
        for (const LocalScript& script : localScripts) {
            if (script.source == source) {
                localSources.Push (source);
                break;
            }
        }
    }
    for (const LocalScript& script : localScripts) {
        if (!script.source.IsEmpty () && !localSources.Contains (script.source)) {
            localSources.Push (script.source);
        }
    }
    // A selected source whose scripts are all gone (a folder or repository removed) is no longer selected; when it was
    // the only one, All sources again
    std::vector<GS::UniString>& sources = mineSelection.sources;
    sources.erase (std::remove_if (sources.begin (), sources.end (), [this] (const GS::UniString& source) {
        return !localSources.Contains (source);
    }), sources.end ());
}

void ScriptManager::LocalScriptsChanged ()
{
    if (!IsVisible ()) {
        return;   // Show loads them again
    }
    LoadLocalScripts ();
    RefreshAll ();
}

void ScriptManager::TapirUpdateStateChanged ()
{
    if (!IsVisible ()) {
        return;   // Show fills the details again
    }
    // As a change of the Version pop-up: the chosen version stays chosen.
    const Script* script = GetDetailsScript ();
    const ScriptVersion* chosen = script != nullptr ? GetChosenVersion (*script) : nullptr;
    if (chosen != nullptr) {
        RefreshVersionButton (script);
        ShowRequirements (chosen->archicadVersions, chosen->minTapirVersion);
        ApplyNarrowVisibility ();
        LayoutDetails ();
    } else {
        RefreshDetails ();
    }
}

const LocalScript* ScriptManager::GetLocalScriptOfRow (short row) const
{
    if (row <= 0 || row > scriptList.GetItemCount ()) {
        return nullptr;
    }
    const DGUserData value = scriptList.GetItemValue (row);
    if (value <= 0 || static_cast<UIndex> (value) > localScripts.GetSize ()) {
        return nullptr;
    }
    return &localScripts[static_cast<UIndex> (value - 1)];
}

const LocalScript* ScriptManager::GetSelectedLocalScript () const
{
    if (GetCurrentTab () != Tab::Mine) {
        return nullptr;
    }
    return GetLocalScriptOfRow (scriptList.GetSelectedItem ());
}

// The catalogue's (or installed.json's) script of a marketplace script and of a kept built-in script.
const ScriptManager::Script* ScriptManager::GetMarketplaceScript (const LocalScript& script) const
{
    if (script.kind != LocalScriptKind::Marketplace || script.marketplaceSlug.IsEmpty ()) {
        return nullptr;
    }
    return FindScript (script.marketplaceSlug);
}

// The Installed tab's list, by the filter and the search, by name; the row's value is the script's index + 1. The columns:
// the name, where it comes from (with the installed version of a marketplace script) and its status.
void ScriptManager::RefreshLocalScriptList ()
{
    const std::vector<DGUserData> filters = GetSelectedFilters ();
    std::vector<size_t> rows;
    for (size_t index : GetScriptsOfTabAndSearch ()) {
        if (MatchesFilters (index, filters)) {
            rows.push_back (index);
        }
    }
    SortByName (rows,
        [this] (size_t index) -> const GS::UniString& { return localScripts[static_cast<UIndex> (index)].name; },
        [this] (size_t index) -> const GS::UniString& { return localScripts[static_cast<UIndex> (index)].info.category; });
    // The shortcut slot of each script (#4416), and the keys each slot has in Work Environment (Archicad 29 and later).
    const TapirPalette& palette = TapirPalette::Instance ();
    GS::UniString slotKeys[TapirPalette::ScriptShortcutSlotCount];
    for (short slot = 0; slot < TapirPalette::ScriptShortcutSlotCount; ++slot) {
        slotKeys[slot] = palette.GetShortcutKeys (slot);
    }
    // By the source, the status, the shortcut slot, the eye or the star, the scripts of the same one by name; stable,
    // so that they keep the order by name.
    if (mineSortOrder != MineSortOrder::Name) {
        const auto keyOf = [this, &palette] (size_t index) {
            const LocalScript& script = localScripts[static_cast<UIndex> (index)];
            if (mineSortOrder == MineSortOrder::Source) {
                return std::string (ToLowerCased (script.source).ToCStr (CC_UTF8).Get ());
            }
            if (mineSortOrder == MineSortOrder::Shortcut) {
                // Slot 1 to 6, then the scripts on no slot.
                const short slot = palette.FindShortcutSlot (script.fileLocation);
                return std::string (1, static_cast<char> ('0' + (slot >= 0 ? slot : TapirPalette::ScriptShortcutSlotCount)));
            }
            if (mineSortOrder == MineSortOrder::Shown) {
                return std::string (script.isHidden ? "1" : "0");
            }
            if (mineSortOrder == MineSortOrder::Favourite) {
                return std::string (script.isFavourite ? "0" : "1");
            }
            // An update, kept, then the others, as the Status column shows them.
            const Script* marketplaceScript = GetMarketplaceScript (script);
            const MarketplaceInstalls::InstalledScript* installed = marketplaceScript != nullptr ? GetInstalled (*marketplaceScript) : nullptr;
            if (marketplaceScript != nullptr && GetUpdate (*marketplaceScript) != nullptr) {
                return std::string ("0");
            }
            if (installed != nullptr && (installed->builtIn || installed->keep)) {
                return std::string ("1");
            }
            return std::string ("2");
        };
        std::stable_sort (rows.begin (), rows.end (), [&keyOf] (size_t a, size_t b) { return keyOf (a) < keyOf (b); });
    }
    if (mineSortReversed) {
        std::reverse (rows.begin (), rows.end ());
    }

    const Gfx::Color grey (128, 128, 128);
    scriptList.DisableDraw ();
    if (scriptList.GetItemCount () > 0) {
        scriptList.DeleteItem (DG::ListBox::AllItems);
    }
    LayoutScriptListColumns ();   // each tab has its own columns
    selectionBeforeClick.Clear ();   // the rows are new
    clickedRow = 0;
    const bool keepsSeveral = selectedLocalLocations.Contains (selectedLocalLocation);
    GS::Array<short> itemsToSelect;
    for (size_t index : rows) {
        const LocalScript& script = localScripts[static_cast<UIndex> (index)];
        scriptList.AppendItem ();
        const short item = scriptList.GetItemCount ();
        scriptList.SetItemValue (item, static_cast<DGUserData> (index + 1));
        // The eye: open when the script is in the Tapir palette's dropdown, crossed out when it is hidden (#4412)
        scriptList.SetTabItemIcon (item, ScriptEyeTab, DG::Icon (ACAPI_GetOwnResModule (), script.isHidden ? ID_SCRIPTMANAGER_EYE_HIDDEN_ICON : ID_SCRIPTMANAGER_EYE_ICON));
        scriptList.SetTabItemText (item, ScriptStarTab, StarText (script.isFavourite));
        scriptList.SetTabItemText (item, ScriptNameTab, script.name);

        const Script* marketplaceScript = GetMarketplaceScript (script);
        const MarketplaceInstalls::InstalledScript* installed = marketplaceScript != nullptr ? GetInstalled (*marketplaceScript) : nullptr;
        GS::UniString source = script.source;
        if (installed != nullptr && !installed->builtIn) {
            source = GS::UniString::Printf ("%T %T", source.ToPrintf (), installed->version.ToPrintf ());
        }
        scriptList.SetTabItemText (item, ScriptSecondTab, source);

        const ScriptVersion* update = marketplaceScript != nullptr ? GetUpdate (*marketplaceScript) : nullptr;
        if (update != nullptr) {
            scriptList.SetTabItemText (item, ScriptThirdTab, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_UPDATE), update->version.ToPrintf ()));
            scriptList.SetTabItemFontStyle (item, ScriptThirdTab, DG::Font::Bold);
        } else if (installed != nullptr && installed->builtIn) {
            scriptList.SetTabItemText (item, ScriptThirdTab, ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_KEPT_BUILT_IN));
        } else if (installed != nullptr && installed->keep) {
            scriptList.SetTabItemText (item, ScriptThirdTab, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_KEPT), installed->version.ToPrintf ()));
        }
        // Hidden is not written in the Status column: the crossed-out eye and the grey row show it.
        // The slot and its keys, e.g. "1 - Ctrl+Alt+H"; empty for a script on no slot.
        const short slot = palette.FindShortcutSlot (script.fileLocation);
        if (slot >= 0) {
            scriptList.SetTabItemText (item, ScriptShortcutTab, slotKeys[slot].IsEmpty () ? GS::UniString::Printf ("%d", static_cast<int> (slot + 1)) :
                GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SHORTCUT_KEYS), static_cast<int> (slot + 1), slotKeys[slot].ToPrintf ()));
        }
        // A hidden script is listed greyed out: it is not in the palette's dropdown.
        if (script.isHidden) {
            for (short column = ScriptStarTab; column <= ScriptShortcutTab; ++column) {
                scriptList.SetTabItemColor (item, column, grey);
            }
        }
        // The selected script, and the others selected with it.
        if (!selectedLocalLocation.IsEmpty () && script.fileLocation == selectedLocalLocation) {
            itemsToSelect.Push (item);
        } else if (keepsSeveral && selectedLocalLocations.Contains (script.fileLocation)) {
            itemsToSelect.Push (item);
        }
    }
    // The first script only when none was selected before: a script that is no longer listed (moved, renamed, removed,
    // or left out by the filter or the search) leaves nothing selected, so Run never starts another script (#4437).
    if (itemsToSelect.IsEmpty () && selectedLocalLocation.IsEmpty () && scriptList.GetItemCount () > 0) {
        itemsToSelect.Push (1);
    }
    for (short item : itemsToSelect) {
        scriptList.SelectItem (item);
    }
    scriptList.EnableDraw ();
    scriptList.Redraw ();

    RefreshDetails ();
}

static GS::UniString HtmlEscaped (const GS::UniString& text)
{
    const std::string bytes (text.ToCStr (CC_UTF8).Get ());
    std::string escaped;
    for (const char c : bytes) {
        switch (c) {
            case '&': escaped += "&amp;"; break;
            case '<': escaped += "&lt;"; break;
            case '>': escaped += "&gt;"; break;
            default: escaped += c; break;
        }
    }
    return GS::UniString (escaped.c_str (), CC_UTF8);
}

// A problem with a script can be reported where it comes from: Tapir's repository for a built-in or marketplace
// script, the script's own repository for one of an added repository. Not for the user's own files.
static bool CanReport (const LocalScript& script)
{
    return script.kind == LocalScriptKind::Marketplace || script.kind == LocalScriptKind::BuiltIn || script.kind == LocalScriptKind::Repository;
}

// A script the user edits in place (Edit, Share): the same scripts the palette's Edit button opens, all but those of a
// repository, the marketplace and Tapir, which an update replaces.
static bool IsOwnFile (const LocalScript& script)
{
    return script.kind == LocalScriptKind::Added || script.kind == LocalScriptKind::Custom || script.kind == LocalScriptKind::LocalFolder;
}

// The office policy (#3040). Edit: not a script of one of its folder sources, which is the office's file on a shared
// folder, so one person's edit would change it for everyone (Show in folder stays). Make my own copy, New script... and
// Add scripts...: not with "personalScripts": false, which holds back at once what they make.
static bool CanEditInPlace (const LocalScript& script)
{
    return IsOwnFile (script) && !OfficePolicy::Current ().IsInPolicyFolder (script.fileLocation);
}

static bool CanMakeOwnScripts ()
{
    return OfficePolicy::Current ().personalScripts;
}

// The details of the selected script of Installed: what it is, its versions for a marketplace script, and what can be
// done with it.
void ScriptManager::RefreshLocalDetails ()
{
    const LocalScript* script = GetSelectedLocalScript ();

    // The controls of Marketplace
    installButton.SetVisibility (false);
    followCheckBox.SetVisibility (false);
    ClearLinks ();

    DG::Item* const detailItems[] = {
        &nameText, &bylineText, &licenceLabel, &licenceValue, &whatIsNewTitle, &changelogText, &copyButton, &folderButton,
        &shortcutLabel, &shortcutPopUp, &menuNameLabel, &menuNameEdit
    };
    for (DG::Item* item : detailItems) {
        item->SetVisibility (script != nullptr);
    }
    if (script == nullptr) {
        DG::Item* const optionalItems[] = {
            &summaryText, &changesLabel, &changesValue, &archicadLabel, &archicadValue, &tapirLabel, &tapirValue,
            &keepCheckBox, &removeButton, &updateButton, &reportButton, &versionLabel, &versionPopUp, &readmeBrowser,
            &categoryLabel, &categoryValue, &versionStateText
        };
        for (DG::Item* item : optionalItems) {
            item->SetVisibility (false);
        }
        shownReadmeFolder = GS::EmptyUniString;
        ShowRunResult ();
        return;
    }
    selectedLocalLocation = script->fileLocation;
    const Script* marketplaceScript = GetMarketplaceScript (*script);
    const MarketplaceInstalls::InstalledScript* installed = marketplaceScript != nullptr ? GetInstalled (*marketplaceScript) : nullptr;
    const bool isKeptBuiltIn = installed != nullptr && installed->builtIn;
    const bool hasCatalogueEntry = marketplaceScript != nullptr && marketplaceScript->inCatalogue && !isKeptBuiltIn;

    nameText.SetText (script->name);
    GS::UniString byline;
    if (isKeptBuiltIn) {
        byline = ManagerText (ID_SCRIPT_MANAGER_STRINGS_BYLINE_KEPT_BUILT_IN);
    } else if (hasCatalogueEntry) {
        byline = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BYLINE_MINE), marketplaceScript->authorName.ToPrintf ());
    } else if (installed != nullptr) {
        byline = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BYLINE_NOT_IN_CATALOGUE), installed->version.ToPrintf ());
    } else {
        if (!script->info.author.IsEmpty ()) {
            byline = GS::UniString::Printf (LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_BY_AUTHOR), script->info.author.ToPrintf ());
        }
        if (!script->info.version.IsEmpty ()) {
            if (!byline.IsEmpty ()) {
                byline += ", ";
            }
            byline += GS::UniString::Printf (LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_VERSION), script->info.version.ToPrintf ());
        }
    }
    // A marketplace script has the details of Marketplace (#4426): the author as a link and the versions under it.
    versionStateText.SetVisibility (false);
    if (hasCatalogueEntry) {
        ShowAuthorLink (*marketplaceScript);
        ShowVersionState (*marketplaceScript);
    } else {
        bylineText.SetText (byline);
    }

    // What it changes and its category; a row without a value is left out. The category of the script's own header,
    // which the Installed tab's filters go by, else the catalogue's.
    const GS::UniString badge = GetChangesBadge (script->info.changes);
    changesLabel.SetVisibility (!badge.IsEmpty ());
    changesValue.SetVisibility (!badge.IsEmpty ());
    changesValue.SetText (badge);
    ShowCategory (!script->info.category.IsEmpty () ? script->info.category :
        hasCatalogueEntry ? marketplaceScript->category : GS::EmptyUniString, true);

    // A marketplace script's licence; any other's source. Then what is new in its update, or its file.
    if (hasCatalogueEntry) {
        ShowLicence (marketplaceScript->license);
    } else {
        licenceLabel.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SOURCE_LABEL));
        licenceValue.SetText (script->source);
    }
    const ScriptVersion* update = marketplaceScript != nullptr ? GetUpdate (*marketplaceScript) : nullptr;
    if (update != nullptr) {
        GS::UniString changelog;
        for (const ScriptVersion& version : marketplaceScript->versions) {
            if (version.version == installed->version) {
                break;
            }
            if (!changelog.IsEmpty ()) {
                changelog += "\n";
            }
            changelog += GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_CHANGELOG_LINE), version.version.ToPrintf (), version.changelog.ToPrintf ());
        }
        whatIsNewTitle.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_WHAT_IS_NEW), update->version.ToPrintf ()));
        changelogText.SetText (changelog);
    } else {
        whatIsNewTitle.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILE_LABEL));
        changelogText.SetText (script->fileName);
    }

    // A marketplace script: what the catalogue says it does, its README and its versions. Any other: its docstring.
    summaryText.SetVisibility (hasCatalogueEntry);
    if (hasCatalogueEntry) {
        summaryText.SetText (marketplaceScript->summary);
        RefreshReadme (marketplaceScript);
        RefreshVersions (marketplaceScript);
    } else {
        RefreshVersions (nullptr);
        GS::UniString filePath;
        script->fileLocation.ToPath (&filePath);
        const GS::UniString pageKey = "local:" + filePath;
        // The page is only made again for another script (the details are refreshed on every key typed in the
        // search), so the README is read from disk when the script is selected: one edited on a share shows the next
        // time it is selected, without Reload scripts.
        if (pageKey != shownReadmeFolder) {
            shownReadmeFolder = pageKey;
            // Its README (#4424): <script name>.md next to the script. Without one, its docstring as before; when the
            // README is there but cannot be read (a share that cannot be reached), the details say so first.
            IO::Location readmeLocation = script->fileLocation;
            const GS::UniString readmeName = StemOf (script->fileName) + ".md";
            readmeLocation.SetLastLocalName (IO::Name (readmeName));
            bool readmeExists = false;
            const bool canTell = IO::fileSystem.Contains (readmeLocation, &readmeExists) == NoError;
            std::vector<char> markdown;
            if (canTell && readmeExists && MarketplaceInstalls::ReadFileBytes (readmeLocation, markdown, true)) {
                shownLocalPageHasText = true;
                readmeBrowser.LoadHTML (BuildLocalReadmePage (readmeLocation, markdown));
            } else {
                const bool readFailed = !canTell || readmeExists;
                shownLocalPageHasText = readFailed || !script->info.summary.IsEmpty ();
                GS::UniString note;
                if (readFailed) {
                    note = "<p class=\"note\">" + HtmlEscaped (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_READ_FAILED), readmeName.ToPrintf ())) + "</p>";
                }
                readmeBrowser.LoadHTML (GS::UniString (
                    "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><style>"
                    "html,body{margin:0;padding:0;background:#fff;color:#263238;}"
                    "body{font:12px -apple-system,'Segoe UI',Helvetica,Arial,sans-serif;padding:6px;}"
                    "p{margin:0;white-space:pre-wrap;word-wrap:break-word;}"
                    ".note{margin:0 0 8px 0;color:#546e7a;font-style:italic;}"
                    "</style></head><body>") + note + "<p>" + HtmlEscaped (script->info.summary) + GS::UniString ("</p></body></html>"));
            }
        }
        readmeBrowser.SetVisibility (shownLocalPageHasText);
    }
    RefreshVersionButton (hasCatalogueEntry ? marketplaceScript : nullptr);
    if (!hasCatalogueEntry) {
        updateButton.SetVisibility (false);
    }

    // The Archicad and Tapir versions it needs, checked against this Archicad and Tapir: of the version chosen in the
    // Version pop-up for a marketplace script, else of its header.
    const ScriptVersion* chosen = hasCatalogueEntry ? GetChosenVersion (*marketplaceScript) : nullptr;
    if (chosen != nullptr) {
        ShowRequirements (chosen->archicadVersions, chosen->minTapirVersion);
    } else {
        std::vector<int> archicadVersions;
        for (const Int32 version : script->info.archicadVersions) {
            archicadVersions.push_back (static_cast<int> (version));
        }
        ShowRequirements (archicadVersions, script->info.minTapirVersion);
    }

    // Keep this version: a marketplace script, a built-in script (a copy is kept) and a kept copy of one.
    const bool canKeepBuiltIn = script->kind == LocalScriptKind::BuiltIn && !script->builtInEntry.IsEmpty ();
    keepCheckBox.SetVisibility (hasCatalogueEntry || canKeepBuiltIn || isKeptBuiltIn);
    keepCheckBox.SetText (hasCatalogueEntry ? keepLabelText : ManagerText (ID_SCRIPT_MANAGER_STRINGS_KEEP_BUILT_IN));
    keepCheckBox.SetState (isKeptBuiltIn || (installed != nullptr && installed->keep));

    // Edit for the user's own file, else Make my own copy.
    copyButton.SetText (ManagerText (IsOwnFile (*script) ? ID_SCRIPT_MANAGER_STRINGS_EDIT : ID_SCRIPT_MANAGER_STRINGS_MAKE_COPY));
    copyButton.SetStatus (IsOwnFile (*script) ? CanEditInPlace (*script) : CanMakeOwnScripts ());
    // Uninstall (Use Tapir's version for a kept built-in script), Delete or Remove from list. A script of a folder or
    // repository leaves with its source (the right-click menus), a built-in script cannot be removed.
    Int32 removeText = 0;
    if (isKeptBuiltIn) {
        removeText = ID_SCRIPT_MANAGER_STRINGS_USE_TAPIRS_VERSION;
    } else if (script->kind == LocalScriptKind::Marketplace) {
        removeText = ID_SCRIPT_MANAGER_STRINGS_UNINSTALL;
    } else if (script->kind == LocalScriptKind::Custom) {
        removeText = ID_SCRIPT_MANAGER_STRINGS_DELETE;
    } else if (script->kind == LocalScriptKind::Added) {
        removeText = ID_SCRIPT_MANAGER_STRINGS_REMOVE_FROM_LIST;
    }
    removeButton.SetVisibility (removeText != 0);
    if (removeText != 0) {
        removeButton.SetText (ManagerText (removeText));
    }
    folderButton.SetText (ManagerText (script->webUrl.IsEmpty () ? ID_SCRIPT_MANAGER_STRINGS_SHOW_IN_FOLDER : ID_SCRIPT_MANAGER_STRINGS_OPEN_ON_GITHUB));
    RefreshShortcutDetails (*script);
    ShowRunResult ();
}

// The Shortcut pop-up: None, then each slot with the name of the script on it now, the selected script's slot chosen;
// and the Menu name of that slot, empty for the default "Run Script Shortcut N" and greyed out for None (#4416).
void ScriptManager::RefreshShortcutDetails (const LocalScript& script)
{
    const TapirPalette& palette = TapirPalette::Instance ();
    isFillingShortcut = true;
    for (short slot = 0; slot < TapirPalette::ScriptShortcutSlotCount; ++slot) {
        const IO::Location assigned = palette.GetShortcutSlot (slot);
        GS::UniString name;
        if (!assigned.IsEmpty ()) {
            for (const LocalScript& local : localScripts) {
                if (local.fileLocation == assigned) {
                    name = local.name;
                    break;
                }
            }
            IO::Name fileName;
            if (name.IsEmpty () && assigned.GetLastLocalName (&fileName) == NoError) {
                fileName.DeleteExtension ();   // a script the palette does not list now
                name = fileName.ToString ();
            }
        }
        shortcutPopUp.SetItemText (static_cast<short> (slot + 2), name.IsEmpty () ? GS::UniString::Printf ("%d", static_cast<int> (slot + 1)) :
            GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SHORTCUT_ITEM), static_cast<int> (slot + 1), name.ToPrintf ()));
    }
    const short slot = palette.FindShortcutSlot (script.fileLocation);
    shortcutPopUp.SelectItem (static_cast<short> (slot + 2));   // None is item 1
    const GS::UniString menuName = slot >= 0 ? palette.GetShortcutLabel (slot) : GS::EmptyUniString;
    if (menuNameEdit.GetText () != menuName) {
        menuNameEdit.SetText (menuName);
    }
    menuNameEdit.SetStatus (slot >= 0);
    menuNameLabel.SetStatus (slot >= 0);
    isFillingShortcut = false;
}

void ScriptManager::SetShortcutSlot (const LocalScript& script, short slot)
{
    TapirPalette& palette = TapirPalette::Instance ();
    if (slot >= 0) {
        palette.SetShortcutSlot (slot, script.fileLocation);   // takes it off its other slot too
    } else {
        const short oldSlot = palette.FindShortcutSlot (script.fileLocation);
        if (oldSlot >= 0) {
            palette.SetShortcutSlot (oldSlot, IO::Location ());
        }
    }
    RefreshScriptList ();   // the Shortcut column, and the details of the script, which stays selected
}

void ScriptManager::ShortcutsChanged ()
{
    if (IsVisible () && GetCurrentTab () == Tab::Mine) {
        RefreshScriptList ();
    }
}

// The Run and Stop buttons and the result of the selected script's last run, wherever it was started. Report a
// problem gives way to the fix button, which reports the failed run.
void ScriptManager::ShowRunResult ()
{
    const bool onMine = GetCurrentTab () == Tab::Mine;
    const LocalScript* script = GetSelectedLocalScript ();
    const bool hasScript = onMine && script != nullptr;
    const bool isRunning = hasScript && localActions.isRunning (script->fileLocation);

    runButton.SetVisibility (hasScript);
    stopButton.SetVisibility (hasScript);
    resultText.SetVisibility (hasScript);
    runButton.SetStatus (hasScript && !isRunning);
    stopButton.SetStatus (isRunning);

    ScriptRunResults::Display display;
    if (hasScript) {
        display = ScriptRunResults::Instance ().Describe (script->fileLocation, isRunning);
    }
    resultText.SetText (display.text);
    if (display.fixTextIndex != 0) {
        fixButton.SetText (LocalScriptText (display.fixTextIndex));
    }
    outputButton.SetVisibility (hasScript && display.showOutputButton);
    fixButton.SetVisibility (hasScript && display.fixTextIndex != 0);
    if (onMine) {
        reportButton.SetVisibility (hasScript && display.fixTextIndex == 0 && CanReport (*script));
    } else {
        reportButton.SetVisibility (GetSelectedScript () != nullptr);
    }
    ApplyNarrowVisibility ();
}

// Run, Stop, Details, the fix button and the buttons of the Installed tab's details. True when the button was one of them.
bool ScriptManager::HandleLocalButton (const DG::ButtonClickEvent& ev)
{
    const bool isRunButton = ev.GetSource () == &runButton;
    const bool isStopButton = ev.GetSource () == &stopButton;
    const bool isOutputButton = ev.GetSource () == &outputButton;
    const bool isFixButton = ev.GetSource () == &fixButton;
    const bool isDetailButton = ev.GetSource () == &copyButton || ev.GetSource () == &removeButton || ev.GetSource () == &folderButton ||
        (ev.GetSource () == &reportButton && GetCurrentTab () == Tab::Mine);
    if (!isRunButton && !isStopButton && !isOutputButton && !isFixButton && !isDetailButton) {
        return false;
    }

    const LocalScript* selected = GetSelectedLocalScript ();
    if (selected == nullptr) {
        return true;
    }
    // A copy: running, removing or copying the script changes the list.
    const LocalScript script = *selected;
    const IO::Location fileLocation = script.fileLocation;

    if (ev.GetSource () == &copyButton) {
        if (IsOwnFile (script)) {
            if (CanEditInPlace (script)) {
                localActions.editFile (fileLocation);
            }
        } else if (CanMakeOwnScripts ()) {
            MakeOwnCopy (script);
        }
    } else if (ev.GetSource () == &removeButton) {
        RemoveLocalScript (script);
        return true;
    } else if (ev.GetSource () == &folderButton) {
        if (script.webUrl.IsEmpty ()) {
            localActions.showInFolder (fileLocation);
        } else {
            localActions.openWebpage (script.webUrl);
        }
    } else if (ev.GetSource () == &reportButton) {
        ReportProblem (&script, GetMarketplaceScript (script));
    } else if (isRunButton) {
        localActions.run (fileLocation);
    } else if (isStopButton) {
        localActions.stop (fileLocation);
    } else {
        const ScriptRunResults::RunResult* result = ScriptRunResults::Instance ().Find (fileLocation);
        if (result == nullptr) {
            return true;
        }
        if (isOutputButton) {
            ScriptRunResults::Instance ().ShowOutputDetails (*result);
        } else {
            switch (result->failure) {
                case ScriptRunResults::Failure::UvMissing:
                    localActions.openWebpage ("https://docs.astral.sh/uv/getting-started/installation/");
                    break;
                case ScriptRunResults::Failure::ConnectionBusy:
                    localActions.run (fileLocation);
                    break;
                case ScriptRunResults::Failure::NotStarted:
                case ScriptRunResults::Failure::ScriptError:
                    ScriptRunResults::Instance ().ReportProblem (*result, localActions.openWebpage);
                    break;
                case ScriptRunResults::Failure::None:
                    break;
            }
        }
    }
    ShowRunResult ();
    return true;
}

// Right-click on the Installed tab's list: the menu of the script under the mouse. On the filter list: Remove from the list
// for an added folder or repository. On Marketplace's list, or below the Installed tab's rows: Reset columns (#4399).
void ScriptManager::ListBoxContextMenuRequested (const DG::ListBoxContextMenuEvent& ev, bool* processed)
{
    if (ev.GetSource () == &scriptList && (GetCurrentTab () == Tab::Get || GetLocalScriptOfRow (ev.GetItem ()) == nullptr)) {
        const std::vector<std::pair<ULong, GS::UniString>> items = {
            { ResetColumnsCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_RESET_COLUMNS) }
        };
        if (ShowMenuAtMouse (items) == ResetColumnsCommand) {
            ResetColumns ();
        }
        if (processed != nullptr) {
            *processed = true;
        }
        return;
    }
    if (GetCurrentTab () != Tab::Mine) {
        return;
    }
    if (ev.GetSource () == &categoryList) {
        const short row = ev.GetItem ();
        if (row < 1 || row > categoryList.GetItemCount ()) {
            return;
        }
        const DGUserData code = categoryList.GetItemValue (row);
        if (code < FilterSourceFirst || code >= FilterCategoryFirst || static_cast<UIndex> (code - FilterSourceFirst) >= localSources.GetSize ()) {
            return;
        }
        const GS::UniString source = localSources[static_cast<UIndex> (code - FilterSourceFirst)];
        for (const LocalScript& script : localScripts) {
            if (script.source == source && (script.kind == LocalScriptKind::LocalFolder || script.kind == LocalScriptKind::Repository)) {
                const LocalScript sourceScript = script;
                const std::vector<std::pair<ULong, GS::UniString>> items = {
                    { RemoveSourceCommand, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REMOVE_SOURCE), source.ToPrintf ()) }
                };
                if (ShowMenuAtMouse (items) == RemoveSourceCommand) {
                    RemoveSource (sourceScript);
                }
                if (processed != nullptr) {
                    *processed = true;
                }
                return;
            }
        }
        return;
    }
    if (ev.GetSource () != &scriptList) {
        return;
    }
    // The script under the mouse becomes the selected one, so the details show what the menu acts on.
    const short row = ev.GetItem ();
    const LocalScript* script = GetLocalScriptOfRow (row);
    if (script == nullptr) {
        return;
    }
    selectedLocalLocation = script->fileLocation;
    selectedLocalLocations.Clear ();
    scriptList.DeselectItem (DG::ListBox::AllItems);
    scriptList.SelectItem (row);
    RefreshDetails ();

    // A copy: a command may refill the list and with it the scripts.
    const LocalScript clickedScript = *script;
    ShowLocalContextMenu (clickedScript);
    if (processed != nullptr) {
        *processed = true;
    }
}

// Run (Stop while it runs) and Assign Shortcut; Edit or Make my own copy, Show in folder or Open on GitHub; Show or
// Hide in the Tapir palette; Report a problem; then Uninstall, Delete, Remove from list, or Remove its folder or
// repository from the list. The narrow layout has only this menu for most of them.
void ScriptManager::ShowLocalContextMenu (const LocalScript& script)
{
    std::vector<std::pair<ULong, GS::UniString>> items;
    if (localActions.isRunning (script.fileLocation)) {
        items.emplace_back (StopCommand, LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_MENU_STOP));
    } else {
        items.emplace_back (RunCommand, LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_MENU_RUN));
    }
    // The key the script's shortcut slot has in Work Environment (Archicad 29 and later), e.g. "Assign Shortcut... (Ctrl+Alt+H)".
    const GS::UniString shortcutKeys = localActions.shortcutKeys ? localActions.shortcutKeys (script.fileLocation) : GS::UniString ();
    items.emplace_back (AssignShortcutCommand, shortcutKeys.IsEmpty () ? LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_MENU_ASSIGN_SHORTCUT) :
        GS::UniString::Printf (LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_MENU_ASSIGN_SHORTCUT_KEY), shortcutKeys.ToPrintf ()));
    items.emplace_back (0, GS::EmptyUniString);
    if (IsOwnFile (script)) {
        if (CanEditInPlace (script)) {
            items.emplace_back (EditCommand, LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_MENU_EDIT));
        }
    } else if (CanMakeOwnScripts ()) {
        items.emplace_back (CopyCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_MAKE_COPY));
    }
    if (script.webUrl.IsEmpty ()) {
        items.emplace_back (ShowInFolderCommand, LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_MENU_SHOW_IN_FOLDER));
    } else {
        items.emplace_back (OpenOnGitHubCommand, LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_MENU_OPEN_ON_GITHUB));
    }
    if (script.isHidden) {
        items.emplace_back (ShowInPaletteCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_MENU_SHOW_IN_PALETTE));
    } else {
        items.emplace_back (HideInPaletteCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_MENU_HIDE_IN_PALETTE));
    }
    if (CanReport (script)) {
        items.emplace_back (ReportCommand, LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_REPORT_PROBLEM));
    }
    const Script* marketplaceScript = GetMarketplaceScript (script);
    const MarketplaceInstalls::InstalledScript* installed = marketplaceScript != nullptr ? GetInstalled (*marketplaceScript) : nullptr;
    Int32 removeText = 0;
    if (installed != nullptr && installed->builtIn) {
        removeText = ID_SCRIPT_MANAGER_STRINGS_USE_TAPIRS_VERSION;
    } else if (script.kind == LocalScriptKind::Marketplace) {
        removeText = ID_SCRIPT_MANAGER_STRINGS_UNINSTALL;
    } else if (script.kind == LocalScriptKind::Custom) {
        removeText = ID_SCRIPT_MANAGER_STRINGS_DELETE;
    } else if (script.kind == LocalScriptKind::Added) {
        removeText = ID_SCRIPT_MANAGER_STRINGS_REMOVE_FROM_LIST;
    }
    if (removeText != 0) {
        items.emplace_back (0, GS::EmptyUniString);
        items.emplace_back (RemoveCommand, ManagerText (removeText));
    } else if (script.kind == LocalScriptKind::LocalFolder || script.kind == LocalScriptKind::Repository) {
        items.emplace_back (0, GS::EmptyUniString);
        items.emplace_back (RemoveSourceCommand, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REMOVE_SOURCE), script.source.ToPrintf ()));
    }
    items.emplace_back (0, GS::EmptyUniString);
    items.emplace_back (ResetColumnsCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_RESET_COLUMNS));

    switch (ShowMenuAtMouse (items)) {
        case RunCommand:            localActions.run (script.fileLocation); break;
        case StopCommand:           localActions.stop (script.fileLocation); break;
        case AssignShortcutCommand: localActions.openShortcuts (); break;
        case EditCommand:           localActions.editFile (script.fileLocation); break;
        case CopyCommand:           MakeOwnCopy (script); return;
        case ShowInFolderCommand:   localActions.showInFolder (script.fileLocation); break;
        case OpenOnGitHubCommand:   localActions.openWebpage (script.webUrl); break;
        case ShowInPaletteCommand:  ShowInPalette (script, true); return;
        case HideInPaletteCommand:  ShowInPalette (script, false); return;
        case ReportCommand:         ReportProblem (&script, marketplaceScript); break;
        case RemoveCommand:         RemoveLocalScript (script); return;
        case RemoveSourceCommand:   RemoveSource (script); return;
        case ResetColumnsCommand:   ResetColumns (); return;
        default:                    break;
    }
    ShowRunResult ();
}

// Add scripts...: a file, a folder, a GitHub repository, or the folder the user's own scripts are in.
void ScriptManager::ShowAddMenu ()
{
    const std::vector<std::pair<ULong, GS::UniString>> items = {
        { AddFileCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ADD_FILE) },
        { AddFolderCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ADD_FOLDER) },
        { AddRepositoryCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ADD_REPOSITORY) },
        { 0, GS::EmptyUniString },
        { OpenScriptsFolderCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_OPEN_SCRIPTS_FOLDER) }
    };
    switch (ShowMenuAtMouse (items)) {
        case AddFileCommand:           localActions.addScriptWithDialog (); break;   // refills the palette's list, and with it this one
        case AddFolderCommand:         AddFolder (); break;
        case AddRepositoryCommand:     AddRepository (); break;
        case OpenScriptsFolderCommand: localActions.openScriptsFolder (); break;
        default:                       break;
    }
}

void ScriptManager::ShowUndo (const GS::UniString& text)
{
    hasUndo = true;
    undoText.SetText (text);
    RefreshTabTexts ();
}

// Puts back what was uninstalled or deleted last: its files, its entry in installed.json and its shortcut slots.
void ScriptManager::Undo ()
{
    if (!hasUndo) {
        return;
    }
    const UndoAction action = undo;
    hasUndo = false;
    undo = UndoAction ();
    RefreshTabTexts ();

    bool exists = false;
    if (IO::fileSystem.Contains (action.movedFrom, &exists) != NoError || exists ||
        IO::fileSystem.Move (action.movedTo, action.movedFrom) != NoError)
    {
        ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_MOVE_FAILED), LocationText (action.movedTo).ToPrintf (), LocationText (action.movedFrom).ToPrintf ()));
        return;
    }
    if (action.hasInstalled) {
        installs = MarketplaceInstalls::Load ();
        if (installs.Find (action.installed.slug) == nullptr) {
            installs.scripts.push_back (action.installed);
        }
        if (!MarketplaceInstalls::Save (installs)) {
            ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_WRITE_FAILED), action.name.ToPrintf ()));
        }
    }
    if (TapirPalette::HasInstance ()) {
        for (const auto& slot : action.slots) {
            TapirPalette::Instance ().SetShortcutSlot (slot.first, slot.second);
        }
    }
    if (action.hasInstalled) {
        LoadInstalls ();
        NotifyPalette ();   // refills Installed
        RefreshAll ();
    } else {
        localActions.reload (false);
    }
}

void ScriptManager::ShowInPalette (const LocalScript& script, bool show)
{
    localActions.setHidden (script, !show);   // refills the palette's list, and with it this one
    if (script.kind == LocalScriptKind::Marketplace) {
        LoadInstalls ();
    }
    LoadLocalScripts ();
    RefreshAll ();
}

// A copy of the script in the custom-scripts folder, <name>_copy.py, opened in the editor: the user's own to change.
void ScriptManager::MakeOwnCopy (const LocalScript& script)
{
    const IO::Location folder = localActions.scriptsFolder ();
    const IO::Location copy = UniqueLocation (folder, StemOf (script.fileName) + "_copy", ".py");
    if (IO::fileSystem.Copy (script.fileLocation, copy) != NoError) {
        ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_COPY_FAILED), LocationText (script.fileLocation).ToPrintf (), LocationText (folder).ToPrintf ()));
        return;
    }
    ACAPI_WriteReport (ManagerText (ID_SCRIPT_MANAGER_STRINGS_COPIED_REPORT), false, script.name.ToPrintf (), LocationText (copy).ToPrintf ());
    selectedLocalLocation = copy;
    mineSelection = FilterSelection ();
    localActions.reload (false);   // refills the palette's list, and with it this one
    localActions.editFile (copy);
}

// Uninstall a marketplace script (or a kept copy of a built-in one), Delete a file of the custom-scripts folder, Remove
// an added script from the list.
void ScriptManager::RemoveLocalScript (const LocalScript& script)
{
    if (script.kind == LocalScriptKind::Marketplace) {
        const Script* marketplaceScript = GetMarketplaceScript (script);
        if (marketplaceScript == nullptr) {
            return;
        }
        const Script copy = *marketplaceScript;
        if (Uninstall (copy)) {
            LoadInstalls ();
            NotifyPalette ();   // refills Installed
            RefreshAll ();
        }
    } else if (script.kind == LocalScriptKind::Custom) {
        DeleteOwnFile (script);
    } else if (script.kind == LocalScriptKind::Added) {
        localActions.remove (script.fileLocation);   // refills the palette's list, and with it this one
    }
}

// Moves the user's own file to removed-scripts, where Undo takes it back from until Archicad quits.
bool ScriptManager::DeleteOwnFile (const LocalScript& script)
{
    const IO::Location removedFolder = MarketplaceInstalls::GetRemovedScriptsFolder ();
    const IO::Location movedTo = UniqueLocation (removedFolder, StemOf (script.fileName), ".py");
    if (IO::fileSystem.CreateFolderTree (removedFolder) != NoError || IO::fileSystem.Move (script.fileLocation, movedTo) != NoError) {
        ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_MOVE_FAILED), LocationText (script.fileLocation).ToPrintf (), LocationText (removedFolder).ToPrintf ()));
        return false;
    }
    undo = UndoAction ();
    undo.name = script.name;
    undo.movedTo = movedTo;
    undo.movedFrom = script.fileLocation;
    undo.slots = ReplaceShortcutSlots (script.fileLocation, false, IO::Location ());
    ACAPI_WriteReport (ManagerText (ID_SCRIPT_MANAGER_STRINGS_MOVED_REPORT), false, script.name.ToPrintf (), LocationText (movedTo).ToPrintf ());
    ShowUndo (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_DELETED), script.name.ToPrintf ()));
    localActions.reload (false);   // refills the palette's list, and with it this one
    return true;
}

// New script...: asks for a name, writes the website's first tutorial script under it to the custom-scripts folder,
// lists it and opens it in the editor.
void ScriptManager::NewScript ()
{
    GS::UniString name;
    if (!AskForText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_NEW_SCRIPT_TITLE), ManagerText (ID_SCRIPT_MANAGER_STRINGS_NEW_SCRIPT_PROMPT), name)) {
        return;
    }
    const IO::Location folder = localActions.scriptsFolder ();
    const GS::UniString fileName = ScriptFileName (name);
    const IO::Location location (folder, IO::Name (fileName));
    bool exists = false;
    if (IO::fileSystem.Contains (location, &exists) != NoError || exists) {
        ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_NEW_SCRIPT_EXISTS), fileName.ToPrintf ()));
        return;
    }
    const std::string text = NewScriptText (name);
    if (!WriteFileBytes (location, std::vector<char> (text.begin (), text.end ()))) {
        ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_WRITE_FAILED), LocationText (location).ToPrintf ()));
        return;
    }
    if (GetCurrentTab () != Tab::Mine) {
        scriptsTab.Select ();
        LayoutItems ();
    }
    selectedLocalLocation = location;
    mineSelection = FilterSelection ();
    searchEdit.SetText (GS::EmptyUniString);
    localActions.reload (false);   // refills the palette's list, and with it this one
    localActions.editFile (location);
}

// Add a folder of scripts: a localFolders entry of config.json, listed in the palette under the folder's name.
void ScriptManager::AddFolder ()
{
    DG::FileDialog dialog (DG::FileDialog::OpenFolder);
    dialog.SetHeader (ManagerText (ID_SCRIPT_MANAGER_STRINGS_FOLDER_TITLE));
    if (!dialog.Invoke ()) {
        return;
    }
    const IO::Location folder = dialog.GetSelectedFolder ();
    GS::UniString path;
    folder.ToPath (&path);
    IO::Name folderName;
    folder.GetLastLocalName (&folderName);
    for (const Config::LocalFolder& listed : Config::Instance ().LocalFolders ()) {
        if (IO::Location (listed.path) == folder) {
            ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALREADY_LISTED), path.ToPrintf ()));
            return;
        }
    }
    const bool saved = UpdateConfigFile ([&] (JSON::ObjectValue& config) {
        JSON::ObjectValueRef entry (new JSON::ObjectValue ());
        entry->Add ("displayName", folderName.ToString ());
        entry->Add ("path", path);
        entry->Add ("includePattern", GS::EmptyUniString);
        entry->Add ("excludePattern", GS::EmptyUniString);
        entry->Add ("uvProject", GS::EmptyUniString);
        GetConfigList (config, "localFolders")->AddValue (entry);
    });
    if (!saved) {
        ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_CONFIG_FAILED), LocationText (Config::GetConfigFileLocation ()).ToPrintf ()));
        return;
    }
    Config::Instance ().Reload ();
    mineSelection = FilterSelection ();
    mineSelection.sources.push_back (folderName.ToString ());
    localActions.reload (false);   // refills the palette's list, and with it this one
}

// Add a GitHub repository: a repositories entry of config.json, downloaded at once as "Reload scripts..." does.
void ScriptManager::AddRepository ()
{
    GS::UniString address;
    if (!AskForText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REPOSITORY_TITLE), ManagerText (ID_SCRIPT_MANAGER_STRINGS_REPOSITORY_PROMPT), address)) {
        return;
    }
    GS::UniString owner;
    GS::UniString name;
    GS::UniString folder;
    if (!ParseRepositoryAddress (address, owner, name, folder)) {
        ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REPOSITORY_INVALID), address.ToPrintf ()));
        return;
    }
    for (const Config::Repository& listed : Config::Instance ().Repositories ()) {
        if (listed.repoOwner.Compare (owner, CaseInsensitive) == GS::UniString::Equal &&
            listed.repoName.Compare (name, CaseInsensitive) == GS::UniString::Equal && listed.relativeLoc == folder)
        {
            ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALREADY_LISTED), address.ToPrintf ()));
            return;
        }
    }
    const bool saved = UpdateConfigFile ([&] (JSON::ObjectValue& config) {
        JSON::ObjectValueRef entry (new JSON::ObjectValue ());
        entry->Add ("displayName", name);
        entry->Add ("repoOwner", owner);
        entry->Add ("repoName", name);
        entry->Add ("relativeLoc", folder);
        entry->Add ("token", GS::EmptyUniString);
        entry->Add ("excludeFromDownloadPattern", GS::EmptyUniString);
        entry->Add ("includePattern", GS::EmptyUniString);
        entry->Add ("excludePattern", GS::EmptyUniString);
        entry->Add ("uvProject", GS::EmptyUniString);
        GetConfigList (config, "repositories")->AddValue (entry);
    });
    if (!saved) {
        ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_CONFIG_FAILED), LocationText (Config::GetConfigFileLocation ()).ToPrintf ()));
        return;
    }
    Config::Instance ().Reload ();
    localActions.reload (true);   // downloads it; the palette's list, and with it this one, is filled again when it is done
}

// Takes the folder or repository the script comes from out of config.json. Nothing is deleted: only its entry goes.
void ScriptManager::RemoveSource (const LocalScript& script)
{
    const short response = DGAlert (DG_WARNING, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALERT_TITLE),
        GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REMOVE_SOURCE_QUESTION), script.source.ToPrintf ()),
        GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REMOVE_SOURCE_DETAILS), LocationText (Config::GetConfigFileLocation ()).ToPrintf ()),
        ManagerText (ID_SCRIPT_MANAGER_STRINGS_REMOVE),
        ManagerText (ID_SCRIPT_MANAGER_STRINGS_CANCEL));
    if (response != DG_OK) {
        return;
    }
    const bool isFolder = script.kind == LocalScriptKind::LocalFolder;
    const bool saved = UpdateConfigFile ([&] (JSON::ObjectValue& config) {
        JSON::ArrayValueRef list;
        if (!config.GetOptionalMember (isFolder ? "localFolders" : "repositories", list) || list == nullptr) {
            return;
        }
        for (UIndex i = list->GetSize (); i > 0; --i) {
            const JSON::ObjectValueRef entry = JSON::ObjectValue::Cast (list->Get (i - 1));
            if (entry == nullptr) {
                continue;
            }
            bool matches = false;
            if (isFolder) {
                GS::UniString path;
                matches = entry->GetOptionalMember ("path", path) && path == script.folderPath;
            } else {
                GS::UniString owner;
                GS::UniString name;
                GS::UniString folder;
                entry->GetOptionalMember ("relativeLoc", folder);
                matches = entry->GetOptionalMember ("repoOwner", owner) && entry->GetOptionalMember ("repoName", name) &&
                    owner.Compare (script.repoOwner, CaseInsensitive) == GS::UniString::Equal &&
                    name.Compare (script.repoName, CaseInsensitive) == GS::UniString::Equal && folder == script.repoFolder;
            }
            if (matches) {
                list->Remove (i - 1);
            }
        }
    });
    if (!saved) {
        ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_CONFIG_FAILED), LocationText (Config::GetConfigFileLocation ()).ToPrintf ()));
        return;
    }
    Config::Instance ().Reload ();
    mineSelection = FilterSelection ();
    localActions.reload (false);   // refills the palette's list, and with it this one
}

// Report a problem: a new issue with the script's name, version, Tapir's and Archicad's versions, in Tapir's
// repository, or in the script's own repository for one of an added repository.
void ScriptManager::ReportProblem (const LocalScript* localScript, const Script* script) const
{
    GS::UniString name = script != nullptr ? script->name : localScript != nullptr ? localScript->name : GS::EmptyUniString;
    GS::UniString version;
    if (script != nullptr) {
        const MarketplaceInstalls::InstalledScript* installed = GetInstalled (*script);
        version = installed != nullptr ? installed->version : script->versions.front ().version;
    } else if (localScript != nullptr) {
        version = localScript->info.version;
    }
    GS::UniString repository ("ENZYME-APD/tapir-archicad-automation");
    if (localScript != nullptr && localScript->kind == LocalScriptKind::Repository) {
        repository = localScript->repoOwner + "/" + localScript->repoName;
    }
    const GS::UniString title = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_ISSUE_TITLE), name.ToPrintf (), version.ToPrintf ());
    const GS::UniString tapirVersion (ADDON_VERSION);
    const GS::UniString body = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_ISSUE_BODY), name.ToPrintf (), version.ToPrintf (),
        tapirVersion.ToPrintf (), static_cast<int> (VersionChecker::ArchicadMainVersion ()));
    OpenWebpage ("https://github.com/" + repository + "/issues/new?title=" + EncodeUrlComponent (title) + "&body=" + EncodeUrlComponent (body));
}

GS::Array<IO::Location> ScriptManager::GetDroppedScripts (const DG::ListBoxDropTargetEvent& ev)
{
    GS::Array<IO::Location> files;
    const ULong count = ev.GetLocationCount ();
    for (ULong i = 0; i < count; ++i) {
        IO::Location location;
        IO::Name name;
        if (!ev.GetLocation (i, location) || location.GetLastLocalName (&name) != NoError) {
            continue;
        }
        if (ToLowerCased (name.ToString ()).EndsWith (GS::UniString (".py"))) {
            files.Push (location);
        }
    }
    return files;
}

// Copy when .py files are dragged over the Installed tab's list, else Reject.
DG::DragDrop::Effect ScriptManager::GetDropEffect (const DG::ListBoxDropTargetEvent& ev) const
{
    return (GetCurrentTab () == Tab::Mine && !GetDroppedScripts (ev).IsEmpty ()) ? DG::DragDrop::Effect::Copy : DG::DragDrop::Effect::Reject;
}

void ScriptManager::ListBoxDragEntered (const DG::ListBoxDropTargetEvent& ev, DG::DragDrop::Effect* effect, bool*)
{
    if (ev.GetSource () == &scriptList && effect != nullptr) {
        *effect = GetDropEffect (ev);
    }
}

void ScriptManager::ListBoxDragEntered (const DG::ListBoxDropTargetEvent& ev, DG::DragDrop::Effect* effect, bool* defBehaviour, bool*)
{
    ListBoxDragEntered (ev, effect, defBehaviour);
}

void ScriptManager::ListBoxDragMoved (const DG::ListBoxDropTargetEvent& ev, DG::DragDrop::Effect* effect, DG::DragDrop::Feedback* denyFeedback)
{
    if (ev.GetSource () != &scriptList) {
        return;
    }
    // A file is dropped on the list, not between its rows: no insertion mark.
    if (denyFeedback != nullptr) {
        *denyFeedback = DG::DragDrop::RejectSelAndIns;
    }
    if (effect != nullptr) {
        *effect = GetDropEffect (ev);
    }
}

void ScriptManager::ListBoxDropped (const DG::ListBoxDropTargetEvent& ev, DG::DragDrop::Effect* effect)
{
    if (ev.GetSource () != &scriptList) {
        return;
    }
    const GS::Array<IO::Location> files = GetDroppedScripts (ev);
    const bool accepted = GetCurrentTab () == Tab::Mine && !files.IsEmpty () && CanMakeOwnScripts ();
    if (effect != nullptr) {
        *effect = accepted ? DG::DragDrop::Effect::Copy : DG::DragDrop::Effect::Reject;
    }
    if (accepted) {
        localActions.addScripts (files);   // refills the palette's list, and with it this one
    }
}

void ScriptManager::PanelCloseRequested (const DG::PanelCloseRequestEvent&, bool* accepted)
{
    Hide ();
    *accepted = true;
}

void ScriptManager::PanelResized (const DG::PanelResizeEvent&)
{
    LayoutItems ();
}

static void PlaceItem (DG::Item& item, short x, short y, short w, short h)
{
    item.SetPosition (x, y);
    item.SetSize (w, h > 0 ? h : static_cast<short> (1));
}

// Wide: the filters on the left, the list in the middle and the details on the right; the list and the README follow
// the window's size, the buttons stay at its right and bottom edges. Narrow: one column, so that the window can be
// docked in a side panel: the search and the tabs on top, the filters as a dropdown, the list, then the details and
// the buttons under it; the right-click menu has what the narrow layout leaves out.
void ScriptManager::LayoutItems ()
{
    const short width = GetClientWidth ();
    const short height = GetClientHeight ();
    const bool wasNarrow = isNarrow;
    isNarrow = width < NarrowWidth;
    const bool onMine = GetCurrentTab () == Tab::Mine;

    // Not between BeginMoveResizeItems and EndMoveResizeItems: moves there are applied twice
    if (!isNarrow) {
        PlaceItem (searchLabel, 10, 12, 46, 18);
        PlaceItem (searchEdit, 58, 10, 172, 22);
        PlaceItem (refreshButton, static_cast<short> (width - 110), 9, 100, 24);
        // On Marketplace the creators take the lower part of the filters' column.
        const short filtersHeight = static_cast<short> (height - 94);
        const short categoriesHeight = onMine ? filtersHeight : static_cast<short> ((filtersHeight - 8) * 62 / 100);
        PlaceItem (categoryList, 10, 44, 200, categoriesHeight);
        PlaceItem (creatorList, 10, static_cast<short> (44 + categoriesHeight + 8), 200, static_cast<short> (filtersHeight - categoriesHeight - 8));
        const short detailsWidth = GetDetailsWidth ();
        const short listWidth = static_cast<short> (width - 240 - detailsWidth);
        // On Marketplace Install / Update and Uninstall act on the list's selection, so they sit in a row under it (#4412).
        PlaceItem (scriptList, 220, 68, listWidth, static_cast<short> (onMine ? height - 118 : height - 148));
        const short uninstallWidth = 96;
        short batchInstallWidth = static_cast<short> (listWidth - uninstallWidth - 4 < 170 ? listWidth - uninstallWidth - 4 : 170);
        if (batchInstallWidth < 60) {
            batchInstallWidth = 60;
        }
        PlaceItem (applyButton, static_cast<short> (220 + listWidth - batchInstallWidth), static_cast<short> (height - 74), batchInstallWidth, 24);
        PlaceItem (discardButton, static_cast<short> (220 + listWidth - batchInstallWidth - 4 - uninstallWidth), static_cast<short> (height - 74), uninstallWidth, 24);
        // In the gap between the list and the details, from the top of the details to their bottom row (#4399).
        PlaceItem (detailsSplitter, static_cast<short> (width - 18 - detailsWidth), 44, 6, static_cast<short> (height - 94));
        detailsSplitter.SetVisibility (true);
        // Above the list: Compatible scripts only and the order on Marketplace; Undo and Update all on Installed.
        short sortWidth = static_cast<short> (listWidth - 150 < 190 ? listWidth - 150 : 190);
        if (sortWidth < 90) {
            sortWidth = 90;
        }
        PlaceItem (sortPopUp, static_cast<short> (220 + listWidth - sortWidth), 42, sortWidth, 22);
        PlaceItem (fitsCheckBox, 220, 44, static_cast<short> (listWidth - sortWidth - 10 > 60 ? listWidth - sortWidth - 10 : 60), 18);
        short undoTextWidth = static_cast<short> (listWidth - 130 - 84 - 10);
        if (undoTextWidth < 60) {
            undoTextWidth = 60;
        }
        PlaceItem (undoText, 220, 46, undoTextWidth, 18);
        PlaceItem (undoButton, static_cast<short> (220 + undoTextWidth + 4), 42, 80, 22);
        PlaceItem (updateAllButton, static_cast<short> (220 + listWidth - 130), 42, 130, 22);

        // The details' bottom rows; LayoutDetails places the rows above them. The buttons are two to a row.
        const short x = static_cast<short> (width - 10 - detailsWidth);
        const short half = static_cast<short> ((detailsWidth - 4) / 2);
        const short secondX = static_cast<short> (x + half + 4);
        const short secondWidth = static_cast<short> (detailsWidth - half - 4);
        // My scripts: the shortcut slot and its menu name above the run result (#4416).
        const short valueX = static_cast<short> (x + 105);
        const short valueWidth = static_cast<short> (detailsWidth - 105);
        PlaceItem (shortcutLabel, x, static_cast<short> (height - 208), 100, 18);
        PlaceItem (shortcutPopUp, valueX, static_cast<short> (height - 210), valueWidth, 22);
        PlaceItem (menuNameLabel, x, static_cast<short> (height - 182), 100, 18);
        PlaceItem (menuNameEdit, valueX, static_cast<short> (height - 184), valueWidth, 22);
        PlaceItem (resultText, x, static_cast<short> (height - 158), static_cast<short> (detailsWidth - 76), 18);
        PlaceItem (outputButton, static_cast<short> (x + detailsWidth - 70), static_cast<short> (height - 160), 70, 24);
        PlaceItem (runButton, x, static_cast<short> (height - 130), 70, 24);
        PlaceItem (stopButton, static_cast<short> (x + 74), static_cast<short> (height - 130), static_cast<short> (half - 74), 24);
        PlaceItem (updateButton, secondX, static_cast<short> (height - 130), secondWidth, 24);
        PlaceItem (copyButton, x, static_cast<short> (height - 102), half, 24);
        PlaceItem (removeButton, secondX, static_cast<short> (height - 102), secondWidth, 24);
        PlaceItem (folderButton, x, static_cast<short> (height - 74), half, 24);
        PlaceItem (reportButton, secondX, static_cast<short> (height - 74), secondWidth, 24);
        PlaceItem (fixButton, secondX, static_cast<short> (height - 74), secondWidth, 24);
        PlaceItem (installButton, x, static_cast<short> (height - 74), half, 24);

        // The bottom bar
        PlaceItem (newScriptButton, 10, static_cast<short> (height - 40), 110, 24);
        PlaceItem (addScriptButton, 124, static_cast<short> (height - 40), 120, 24);
        PlaceItem (shareButton, 248, static_cast<short> (height - 40), 130, 24);
        PlaceItem (scriptsPageButton, 382, static_cast<short> (height - 40), 180, 24);
        PlaceItem (closeButton, static_cast<short> (width - 110), static_cast<short> (height - 40), 100, 24);
        categoryList.SetVisibility (true);
        categoryPopUp.SetVisibility (false);
        creatorList.SetVisibility (!onMine);
        creatorPopUp.SetVisibility (false);
        sortPopUp.SetVisibility (!onMine);
        fitsCheckBox.SetVisibility (!onMine);
    } else {
        constexpr short margin = 8;
        const short contentWidth = static_cast<short> (width - 2 * margin);
        PlaceItem (searchLabel, margin, static_cast<short> (margin + 2), 46, 18);
        PlaceItem (searchEdit, static_cast<short> (margin + 48), margin, static_cast<short> (contentWidth - 48), 22);
        // The filters and, on Marketplace, the order beside them, then Refresh
        const short filtersWidth = static_cast<short> (contentWidth - 118);
        const short filterWidth = onMine ? filtersWidth : static_cast<short> ((filtersWidth - 4) / 2);
        PlaceItem (categoryPopUp, margin, 62, filterWidth, 22);
        PlaceItem (sortPopUp, static_cast<short> (margin + filterWidth + 4), 62, static_cast<short> (filtersWidth - filterWidth - 4), 22);
        PlaceItem (refreshButton, static_cast<short> (width - margin - 110), 61, 110, 24);
        categoryList.SetVisibility (false);
        categoryPopUp.SetVisibility (true);
        creatorList.SetVisibility (false);
        detailsSplitter.SetVisibility (false);   // the details are under the list
        sortPopUp.SetVisibility (!onMine);

        // The bottom rows: how the last run ended or Compatible scripts only, Run or Install, and the window's buttons.
        const short rowC = static_cast<short> (height - 34);
        const short rowB = static_cast<short> (height - 62);
        const short rowA = static_cast<short> (height - 86);
        const short bottomTop = static_cast<short> (rowA - 4);
        constexpr short listTop = 90;
        constexpr short detailsHeader = 110;   // name, author line, summary and what it changes
        short listHeight = static_cast<short> ((bottomTop - listTop - detailsHeader - 6) * 55 / 100);
        if (listHeight < 70) {
            listHeight = 70;
        }
        PlaceItem (scriptList, margin, listTop, contentWidth, listHeight);
        const short detailsTop = static_cast<short> (listTop + listHeight + 6);
        PlaceItem (nameText, margin, detailsTop, contentWidth, 20);
        const short bylineWidth = static_cast<short> (onMine ? contentWidth : contentWidth - 80);   // Follow beside it
        PlaceItem (bylineText, margin, static_cast<short> (detailsTop + 20), bylineWidth, 16);
        PlaceItem (followCheckBox, static_cast<short> (width - margin - 76), static_cast<short> (detailsTop + 19), 76, 18);
        PlaceItem (summaryText, margin, static_cast<short> (detailsTop + 38), contentWidth, 48);
        PlaceItem (changesLabel, margin, static_cast<short> (detailsTop + 88), 100, 18);
        PlaceItem (changesValue, static_cast<short> (margin + 105), static_cast<short> (detailsTop + 88), static_cast<short> (contentWidth - 105), 18);
        const short browserTop = static_cast<short> (detailsTop + detailsHeader);
        short browserHeight = static_cast<short> (bottomTop - browserTop);
        if (browserHeight < 40) {
            browserHeight = 40;
        }
        PlaceItem (readmeBrowser, margin, browserTop, contentWidth, browserHeight);

        PlaceItem (resultText, margin, rowA, static_cast<short> (contentWidth - 138), 20);
        PlaceItem (fixButton, static_cast<short> (width - margin - 130), static_cast<short> (rowA - 2), 130, 24);
        // Marketplace: Compatible scripts only, and the creators beside it.
        const short fitsWidth = static_cast<short> (contentWidth / 2 < 190 ? contentWidth / 2 : 190);
        PlaceItem (fitsCheckBox, margin, rowA, fitsWidth, 18);
        PlaceItem (creatorPopUp, static_cast<short> (margin + fitsWidth + 4), static_cast<short> (rowA - 2), static_cast<short> (contentWidth - fitsWidth - 4), 22);
        fitsCheckBox.SetVisibility (!onMine);
        creatorPopUp.SetVisibility (!onMine);
        PlaceItem (runButton, margin, rowB, 64, 24);
        PlaceItem (stopButton, static_cast<short> (margin + 68), rowB, 64, 24);
        PlaceItem (outputButton, static_cast<short> (margin + 136), rowB, 70, 24);
        PlaceItem (updateButton, static_cast<short> (width - margin - 140), rowB, 140, 24);
        PlaceItem (applyButton, margin, rowB, 120, 24);   // Marketplace, where Run, Stop and Details are not
        PlaceItem (discardButton, static_cast<short> (margin + 124), rowB, 80, 24);
        PlaceItem (installButton, static_cast<short> (width - margin - 140), rowB, 140, 24);
        PlaceItem (newScriptButton, margin, rowC, 110, 24);
        PlaceItem (addScriptButton, static_cast<short> (margin + 114), rowC, 120, 24);
        PlaceItem (closeButton, static_cast<short> (width - margin - 80), rowC, 80, 24);
    }
    LayoutTabs ();
    if (wasNarrow != isNarrow) {
        // The rows and the header that only one of the layouts has.
        RefreshTabTexts ();
        RefreshDetails ();
    } else {
        LayoutDetails ();
    }
    ApplyNarrowVisibility ();
    LayoutScriptListColumns ();

    // DG does not repaint the items that were moved or resized by itself: without this part of the window keeps what
    // the other layout drew.
    DG::Item* const allItems[] = {
        &searchLabel, &searchEdit, &scriptsTab, &availableTab, &catalogueTimeText, &refreshButton, &categoryList,
        &categoryPopUp, &fitsCheckBox, &scriptList, &nameText, &bylineText, &summaryText, &changesLabel, &changesValue,
        &archicadLabel, &archicadValue, &tapirLabel, &tapirValue, &licenceLabel, &licenceValue, &whatIsNewTitle, &changelogText,
        &shareButton, &scriptsPageButton, &closeButton, &installButton, &removeButton, &updateButton,
        &updateAllButton, &readmeBrowser, &resultText, &runButton, &stopButton, &outputButton, &fixButton, &addScriptButton,
        &newScriptButton, &versionPopUp, &sortPopUp, &versionLabel, &copyButton, &keepCheckBox, &folderButton, &reportButton,
        &undoText, &undoButton, &creatorList, &creatorPopUp, &followCheckBox, &applyButton, &discardButton, &categoryLabel,
        &categoryValue, &versionStateText, &shortcutLabel, &shortcutPopUp, &menuNameLabel, &menuNameEdit, &detailsSplitter
    };
    for (DG::Item* item : allItems) {
        item->Invalidate ();
    }
}

// The two tabs side by side. Wide: after the search, then the catalogue's time on Marketplace (when there is room for
// it), up to Refresh. Narrow: a row of their own under the search, sharing its width. When the office policy turns the
// marketplace off (#3040), neither tab is shown, as one tab has nothing to switch to, and the line that says why takes
// their place.
void ScriptManager::LayoutTabs ()
{
    DG::RadioButton* const tabs[] = { &scriptsTab, &availableTab };
    const short width = GetClientWidth ();
    constexpr short margin = 8;
    const bool marketplaceOff = OfficePolicy::Current ().marketplaceHidden;
    for (DG::RadioButton* tab : tabs) {
        tab->SetVisibility (!marketplaceOff);
    }
    if (marketplaceOff) {
        if (isNarrow) {
            PlaceItem (catalogueTimeText, margin, 36, static_cast<short> (width - 2 * margin), 18);
        } else {
            const short noteWidth = static_cast<short> (width - 120 - 240);
            PlaceItem (catalogueTimeText, 240, 12, static_cast<short> (noteWidth > 1 ? noteWidth : 1), 18);
        }
        catalogueTimeText.SetText (RSGetIndString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_MARKETPLACE_HIDDEN, ACAPI_GetOwnResModule ()));
        catalogueTimeText.SetVisibility (true);
        catalogueTimeText.Invalidate ();
        return;
    }
    const short tabWidth = static_cast<short> (isNarrow ? (width - 2 * margin) / 2 : 140);
    short x = static_cast<short> (isNarrow ? margin : 240);
    for (DG::RadioButton* tab : tabs) {
        tab->SetPosition (x, static_cast<short> (isNarrow ? 36 : 12));
        tab->SetSize (tabWidth, 18);
        tab->Invalidate ();
        x = static_cast<short> (x + tabWidth + (isNarrow ? 0 : 2));
    }
    if (isNarrow) {
        catalogueTimeText.SetVisibility (false);
        return;
    }
    const short timeX = static_cast<short> (x + 8);
    const short timeWidth = static_cast<short> (width - 120 - timeX);
    catalogueTimeText.SetPosition (timeX, 12);
    catalogueTimeText.SetSize (static_cast<short> (timeWidth > 0 ? timeWidth : 1), 18);
    catalogueTimeText.SetVisibility (GetCurrentTab () == Tab::Get && timeWidth >= 120);
    catalogueTimeText.Invalidate ();
}

// The details' rows, one under the other from the top, leaving out the hidden ones; the README fills what is left
// above the bottom rows (wide layout only).
void ScriptManager::LayoutDetails ()
{
    if (isNarrow) {
        return;
    }
    const short height = GetClientHeight ();
    const short w = GetDetailsWidth ();
    const short x = static_cast<short> (GetClientWidth () - 10 - w);
    const short valueX = static_cast<short> (x + 105);
    const short valueWidth = static_cast<short> (w - 105);
    // The name as the title, the author line with Follow beside it, the version line (#4426)
    short y = 44;
    PlaceItem (nameText, x, y, w, 22);
    y = static_cast<short> (y + 24);
    PlaceItem (bylineText, x, y, static_cast<short> (followCheckBox.IsVisible () ? w - 80 : w), 18);
    PlaceItem (followCheckBox, static_cast<short> (x + w - 76), y, 76, 18);
    y = static_cast<short> (y + 20);
    if (versionStateText.IsVisible ()) {
        PlaceItem (versionStateText, x, y, w, 16);
        y = static_cast<short> (y + 18);
    } else if (!bylineText.GetText ().IsEmpty () && GetChangelogHeight (bylineText.GetText (), w) > 18) {
        // A script on disk's author line that needs two lines
        PlaceItem (bylineText, x, static_cast<short> (y - 20), w, 32);
        y = static_cast<short> (y + 14);
    }
    y = static_cast<short> (y + 2);
    if (summaryText.IsVisible ()) {
        PlaceItem (summaryText, x, y, w, 48);
        y = static_cast<short> (y + 50);
    }
    if (versionPopUp.IsVisible ()) {
        PlaceItem (versionLabel, x, static_cast<short> (y + 2), 100, 18);
        PlaceItem (versionPopUp, valueX, y, valueWidth, 22);
        y = static_cast<short> (y + 26);
    }
    if (keepCheckBox.IsVisible ()) {
        PlaceItem (keepCheckBox, x, y, w, 18);
        y = static_cast<short> (y + 22);
    }
    const std::pair<DG::Item*, DG::Item*> rows[] = {
        { &changesLabel, &changesValue }, { &categoryLabel, &categoryValue }, { &archicadLabel, &archicadValue },
        { &tapirLabel, &tapirValue }, { &licenceLabel, &licenceValue }
    };
    for (const auto& row : rows) {
        if (row.first->IsVisible ()) {
            // A requirement that is not met says what to do, on two lines when one is too short for it.
            const GS::UniString text = row.second == &tapirValue ? tapirValue.GetText () : row.second == &archicadValue ? archicadValue.GetText () : GS::EmptyUniString;
            const short textHeight = text.IsEmpty () ? 18 : GetChangelogHeight (text, valueWidth);
            const short rowHeight = textHeight > 33 ? 46 : textHeight > 18 ? 32 : 18;
            PlaceItem (*row.first, x, y, 100, 18);
            PlaceItem (*row.second, valueX, y, valueWidth, rowHeight);
            y = static_cast<short> (y + rowHeight + 2);
        }
    }
    if (whatIsNewTitle.IsVisible ()) {
        y = static_cast<short> (y + 4);
        PlaceItem (whatIsNewTitle, x, y, w, 18);
        const short changelogHeight = GetChangelogHeight (changelogText.GetText (), w);   // the lines it needs (#3480)
        PlaceItem (changelogText, x, static_cast<short> (y + 20), w, changelogHeight);
        y = static_cast<short> (y + 24 + changelogHeight);
    }
    // On My scripts the Shortcut and Menu name rows and the run result are under it (LayoutItems).
    const short readmeBottom = static_cast<short> (GetCurrentTab () == Tab::Mine ? (shortcutPopUp.IsVisible () ? height - 216 : height - 164) : height - 80);
    PlaceItem (readmeBrowser, x, y, w, static_cast<short> (readmeBottom - y > 20 ? readmeBottom - y : 20));
}

void ScriptManager::ButtonClicked (const DG::ButtonClickEvent& ev)
{
    if (HandleLocalButton (ev)) {
        return;
    }
    if (ev.GetSource () == &refreshButton) {
        LoadCatalogue ();
        // The files added to the custom-scripts folder or moved within it, and those of the added folders, are read
        // again too (#4380); the repositories are not downloaded, as "Reload scripts..." does.
        localActions.reload (false);   // refills the palette's list, and with it this one
    } else if (ev.GetSource () == &shareButton) {
        // The selected script of the user's own, else asked for
        const LocalScript* local = GetSelectedLocalScript ();
        if (local != nullptr && IsOwnFile (*local)) {
            ShareDialog::Open (local->fileLocation);
        } else {
            ShareDialog::OpenWithFileDialog ();
        }
    } else if (ev.GetSource () == &scriptsPageButton) {
        OpenWebpage (ScriptsPageUrl);
    } else if (ev.GetSource () == &closeButton) {
        Hide ();
    } else if (ev.GetSource () == &newScriptButton) {
        if (CanMakeOwnScripts ()) {
            NewScript ();
        }
    } else if (ev.GetSource () == &addScriptButton) {
        if (CanMakeOwnScripts ()) {
            ShowAddMenu ();
        }
    } else if (ev.GetSource () == &undoButton) {
        Undo ();
    } else if (ev.GetSource () == &reportButton) {
        ReportProblem (nullptr, GetSelectedScript ());
    } else if (ev.GetSource () == &applyButton) {
        InstallSelected ();
    } else if (ev.GetSource () == &discardButton) {
        UninstallSelected ();
    } else if (ev.GetSource () == &updateAllButton) {
        if (UpdateAll ()) {
            LoadInstalls ();
            NotifyPalette ();
        }
        RefreshAll ();
    } else if (ev.GetSource () == &installButton || ev.GetSource () == &updateButton) {
        const Script* selected = GetDetailsScript ();
        if (selected == nullptr) {
            return;
        }
        // Copies: installing rebuilds the list the selection points into.
        const Script script = *selected;
        const ScriptVersion* chosen = GetChosenVersion (script);
        if (chosen == nullptr) {
            return;
        }
        const ScriptVersion version = *chosen;
        // A version that needs a newer Tapir: the button updates Tapir, as Check for Updates... does, or looks for the
        // latest Tapir first (#4426).
        const MarketplaceInstalls::InstalledScript* installed = GetInstalled (script);
        if ((installed == nullptr || installed->version != version.version) && NeedsNewerTapir (version)) {
            if (!TapirPalette::HasInstance ()) {
                return;
            }
            GS::UniString latest;
            if (TapirPalette::GetScriptUpdateOffer (version.minTapirVersion, latest) == TapirPalette::ScriptUpdateOffer::Unknown) {
                TapirPalette::Instance ().CheckForUpdates ();
            } else {
                TapirPalette::Instance ().OfferUpdateForScript (version.minTapirVersion,
                    GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_UPDATE_TAPIR), version.minTapirVersion.ToPrintf ()));
            }
            TapirUpdateStateChanged ();
            return;
        }
        if (Install (script, version)) {
            LoadInstalls ();
            NotifyPalette ();
        }
        RefreshAll ();
    }
}

void ScriptManager::ListBoxSelectionChanged (const DG::ListBoxSelectionEvent& ev)
{
    if (ev.GetSource () == &categoryList) {
        if (!isFillingCategories) {
            FilterListSelectionChanged ();
        }
    } else if (ev.GetSource () == &creatorList) {
        if (!isFillingCreators) {
            CreatorListSelectionChanged ();
        }
    } else if (ev.GetSource () == &scriptList) {
        if (GetCurrentTab () == Tab::Mine) {
            RememberLocalSelection ();
        } else {
            // The rows of an empty list (the catalogue being read or not read, No scripts match these filters) are
            // never selected
            for (short row : scriptList.GetSelectedItems ()) {
                if (static_cast<size_t> (row) > shownScripts.size ()) {
                    scriptList.DeselectItem (row);
                }
            }
            // Marketplace's selected scripts, selected again when the list is rebuilt (#4412)
            selectedSlugs.Clear ();
            for (const Script& selected : GetSelectedScripts ()) {
                selectedSlugs.Push (selected.slug);
            }
            RefreshBatchButtons ();
        }
        RefreshDetails ();
        const Script* script = GetSelectedScript ();
        if (script != nullptr) {
            MarkSeen (*script);
        }
    }
}

// The selection a click finds, before the click changes it: see ClickEye.
bool ScriptManager::ListBoxSelectionChangeRequested (const DG::ListBoxMouseDownEvent& ev)
{
    if (ev.GetSource () == &scriptList) {
        selectionBeforeClick = scriptList.GetSelectedItems ();
        clickedRow = ev.GetListItem ();
    }
    return DG::ListBoxObserver::ListBoxSelectionChangeRequested (ev);
}

// My scripts' selected scripts, selected again when the list is rebuilt.
void ScriptManager::RememberLocalSelection ()
{
    selectedLocalLocations.Clear ();
    for (short item : scriptList.GetSelectedItems ()) {
        const LocalScript* script = GetLocalScriptOfRow (item);
        if (script != nullptr) {
            selectedLocalLocations.Push (script->fileLocation);
        }
    }
}

// The eye of a row of My scripts (#4412). A click on it with no other selected script, or on a script outside the
// selection (the click has made it the only selected one), shows or hides that script. A click on the eye of one of
// several selected scripts switches that script, and every selected script takes its new state: with two shown and one
// hidden script selected, the eye of a shown one hides all three, the eye of the hidden one shows all three.
void ScriptManager::ClickEye (short row)
{
    const LocalScript* script = GetLocalScriptOfRow (row);
    if (script == nullptr || localActions.setHidden == nullptr) {
        return;
    }
    // The selection before the click, when it was recorded for this row; else the click left the selection as it was.
    const GS::Array<short> selection = clickedRow == row ? selectionBeforeClick : scriptList.GetSelectedItems ();
    selectionBeforeClick.Clear ();
    clickedRow = 0;

    const bool show = script->isHidden;
    std::vector<LocalScript> targets;   // copies: each change refills the palette's list, and with it this one
    GS::Array<IO::Location> locations;
    if (selection.GetSize () > 1 && selection.Contains (row)) {
        for (short item : selection) {
            const LocalScript* selected = GetLocalScriptOfRow (item);
            if (selected != nullptr) {
                targets.push_back (*selected);
                locations.Push (selected->fileLocation);
            }
        }
    } else {
        targets.push_back (*script);
        locations.Push (script->fileLocation);
    }
    selectedLocalLocation = script->fileLocation;
    selectedLocalLocations = locations;   // the scripts stay selected

    bool hasMarketplace = false;
    for (const LocalScript& target : targets) {
        if (target.isHidden != show) {
            continue;   // already in the new state
        }
        localActions.setHidden (target, !show);
        hasMarketplace = hasMarketplace || target.kind == LocalScriptKind::Marketplace;
    }
    if (hasMarketplace) {
        LoadInstalls ();
    }
    LoadLocalScripts ();
    RefreshAll ();
}

// The list selects as lists do (#4429): a click selects that one filter, Ctrl-click (Cmd-click on a Mac) adds or removes
// one, Shift-click a range. Here: a click on a group's All row (with Ctrl or not) clears the filters of that group only
// and keeps the others, and is never left selected (it is the group's heading); a Shift range keeps only the filters of the clicked one's group, in place of the filters of that group
// selected before.
void ScriptManager::FilterListSelectionChanged ()
{
    const std::vector<DGUserData> before = GetSelectedFilters ();
    const short clickItem = filterClickItem;
    const bool clickShift = filterClickShift;
    filterClickItem = 0;
    filterClickShift = false;
    const auto withoutGroup = [&] (int group) {
        std::vector<DGUserData> kept;
        for (DGUserData code : before) {
            if (FilterGroup (code) != group) {
                kept.push_back (code);
            }
        }
        return kept;
    };
    int clickGroup = -1;
    bool clickedHead = false;
    if (clickItem >= 1 && clickItem <= categoryList.GetItemCount ()) {
        const DGUserData code = categoryList.GetItemValue (clickItem);
        clickedHead = HeadGroup (code) >= 0;
        clickGroup = clickedHead ? HeadGroup (code) : FilterGroup (code);
    }
    std::vector<DGUserData> filters;
    if (clickGroup >= 0 && clickShift) {
        filters = withoutGroup (clickGroup);
        for (short item : categoryList.GetSelectedItems ()) {
            const DGUserData code = categoryList.GetItemValue (item);
            if (FilterGroup (code) == clickGroup) {
                filters.push_back (code);
            }
        }
    } else if (clickedHead) {
        filters = withoutGroup (clickGroup);   // an All row clears its own group
    } else {
        // A click on a filter, or a key: what the list selects. An All row, never shown selected, reached with a key
        // clears its group.
        int headGroup = -1;
        for (short item : categoryList.GetSelectedItems ()) {
            const DGUserData code = categoryList.GetItemValue (item);
            const int group = HeadGroup (code);
            if (group >= 0) {
                headGroup = group;
            } else if (FilterGroup (code) >= 0) {
                filters.push_back (code);
            }
        }
        if (headGroup >= 0) {
            filters = withoutGroup (headGroup);
        }
    }
    SetSelectedFilters (filters);
    RefreshFilterList ();
    RefreshScriptList ();
}

// All creators: as an All row in the filter list, it clears the creators and is never left selected.
void ScriptManager::CreatorListSelectionChanged ()
{
    std::vector<GS::UniString> creators;
    bool hasAll = false;
    for (short item : creatorList.GetSelectedItems ()) {
        if (item < 1 || static_cast<size_t> (item) > shownCreators.size ()) {
            continue;
        }
        const GS::UniString& key = shownCreators[static_cast<size_t> (item - 1)];
        if (key.IsEmpty ()) {
            hasAll = true;
        } else {
            creators.push_back (key);
        }
    }
    if (hasAll) {
        creators.clear ();   // All creators was clicked
    }
    selectedCreators = creators;
    RefreshFilterList ();   // the filters' counts are of these creators' scripts; it fills the creators list too
    RefreshScriptList ();
}

// Remembers the item of a click on the filter list, and whether Shift was down, for the selection change that follows
// it; the list still selects.
void ScriptManager::ListBoxMouseDown (const DG::ListBoxMouseDownEvent& ev, bool* /*processed*/)
{
    if (ev.GetSource () == &categoryList) {
        filterClickItem = ev.GetListItem ();
        filterClickShift = ev.IsShiftPressed ();
    }
}

// A click on a row's star adds the script to the Tapir palette's favourites or takes it out (#3480); on the eye of My
// scripts it shows or hides the script, or the selected scripts, in the Tapir palette (#4412).
void ScriptManager::ListBoxClicked (const DG::ListBoxClickEvent& ev)
{
    if (ev.GetSource () != &scriptList) {
        return;
    }
    if (GetCurrentTab () == Tab::Get && static_cast<size_t> (ev.GetListItem ()) > shownScripts.size ()) {
        // A row of the empty list: Try again reads the catalogue again, No scripts match these filters clears them
        if (ev.GetListItem () == tryAgainRow) {
            LoadCatalogue ();
        } else if (noMatchRowShown) {
            ClearFilters ();
        }
        return;
    }
    if (ev.GetTabFieldIndex () == ScriptEyeTab && GetCurrentTab () == Tab::Mine) {
        // Shift and Ctrl (Cmd) clicks select, as anywhere else on the row.
        if (!ev.IsShiftPressed () && !ev.IsCommandPressed ()) {
            ClickEye (ev.GetListItem ());
        }
        return;
    }
    if (ev.GetTabFieldIndex () == ScriptStarTab) {
        ToggleFavourite (ev.GetListItem ());
    }
}

// A script that is not installed can be installed when its newest version can be downloaded and fits.
bool ScriptManager::CanInstall (const Script& script) const
{
    if (GetInstalled (script) != nullptr || !script.inCatalogue || script.versions.empty ()) {
        return false;
    }
    const ScriptVersion& newest = script.versions.front ();
    GS::UniString reason;
    return !newest.url.IsEmpty () && !newest.sha256.IsEmpty () && FitsThisArchicad (newest, reason);
}

// Marketplace's selected scripts, in the list's order.
std::vector<ScriptManager::Script> ScriptManager::GetSelectedScripts () const
{
    std::vector<Script> selected;
    if (GetCurrentTab () != Tab::Get) {
        return selected;
    }
    for (short item : scriptList.GetSelectedItems ()) {
        if (item >= 1 && static_cast<size_t> (item) <= shownScripts.size () && shownScripts[static_cast<size_t> (item - 1)] < scripts.size ()) {
            selected.push_back (scripts[shownScripts[static_cast<size_t> (item - 1)]]);
        }
    }
    return selected;
}

// Install / Update (#4412): the newest version of each selected script that is not installed, and the update of each
// installed one that has an update. Install asks about each author it does not know yet, as the Install button does.
void ScriptManager::InstallSelected ()
{
    bool changed = false;
    for (const Script& script : GetSelectedScripts ()) {
        const ScriptVersion* update = GetUpdate (script);
        if (update != nullptr) {
            const ScriptVersion version = *update;   // a copy: installing reads the installs again
            changed = Install (script, version) || changed;
        } else if (CanInstall (script)) {
            changed = Install (script, script.versions.front ()) || changed;
        } else {
            continue;
        }
        LoadInstalls ();
    }
    if (changed) {
        NotifyPalette ();
    }
    RefreshAll ();
}

// Uninstall (#4412): asks once, listing them, then uninstalls the selected scripts that are installed, as the
// Uninstall button of My scripts does: moved to removed-scripts, Undo puts back the last one.
void ScriptManager::UninstallSelected ()
{
    std::vector<Script> toRemove;
    for (const Script& script : GetSelectedScripts ()) {
        if (GetInstalled (script) != nullptr) {
            toRemove.push_back (script);
        }
    }
    if (toRemove.empty ()) {
        return;
    }

    GS::UniString details;
    for (const Script& script : toRemove) {
        details += GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BATCH_UNINSTALL_LINE), script.name.ToPrintf ()) + "\n";
    }
    const short response = DGAlert (DG_WARNING, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALERT_TITLE),
        GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BATCH_UNINSTALL_QUESTION), static_cast<int> (toRemove.size ())),
        details,
        ManagerText (ID_SCRIPT_MANAGER_STRINGS_UNINSTALL),
        ManagerText (ID_SCRIPT_MANAGER_STRINGS_CANCEL));
    if (response != DG_OK) {
        return;
    }

    bool changed = false;
    for (const Script& script : toRemove) {
        if (Uninstall (script)) {
            changed = true;
            LoadInstalls ();
        }
    }
    if (changed) {
        NotifyPalette ();
    }
    RefreshAll ();
}

// Install / Update says how many it installs and updates ("Install 2 and update 1"), Uninstall how many it uninstalls;
// a button that applies to none of the selected scripts is disabled.
void ScriptManager::RefreshBatchButtons ()
{
    int installCount = 0;
    int updateCount = 0;
    int uninstallCount = 0;
    for (const Script& script : GetSelectedScripts ()) {
        if (GetInstalled (script) != nullptr) {
            ++uninstallCount;
            if (GetUpdate (script) != nullptr) {
                ++updateCount;
            }
        } else if (CanInstall (script)) {
            ++installCount;
        }
    }
    GS::UniString installText;
    if (installCount > 0 && updateCount > 0) {
        installText = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BATCH_INSTALL_AND_UPDATE), installCount, updateCount);
    } else if (installCount > 0) {
        installText = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BATCH_INSTALL), installCount);
    } else if (updateCount > 0) {
        installText = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BATCH_UPDATE), updateCount);
    } else {
        installText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_BATCH_INSTALL_BUTTON);
    }
    applyButton.SetText (installText);
    applyButton.SetStatus (installCount + updateCount > 0);
    discardButton.SetText (uninstallCount > 0 ? GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BATCH_UNINSTALL), uninstallCount) :
        ManagerText (ID_SCRIPT_MANAGER_STRINGS_UNINSTALL));
    discardButton.SetStatus (uninstallCount > 0);
}

// A click on a column's header orders the list by it, a second click on the same header reverses the order (#3480).
// On Marketplace the second column is what the list is ordered by, the category when it is the name, and the Sort
// pop-up follows.
void ScriptManager::ListBoxHeaderItemClicked (const DG::ListBoxHeaderItemClickEvent& ev)
{
    if (ev.GetSource () != &scriptList) {
        return;
    }
    const short column = ev.GetHeaderItem ();
    const bool onMine = GetCurrentTab () == Tab::Mine;
    if (onMine && (column == ScriptEyeTab || column == ScriptStarTab)) {
        // The eye: shown scripts first; the star: favourites first (#4412)
        const MineSortOrder order = column == ScriptEyeTab ? MineSortOrder::Shown : MineSortOrder::Favourite;
        mineSortReversed = order == mineSortOrder && !mineSortReversed;
        mineSortOrder = order;
        RefreshScriptList ();
        return;
    }
    if (GetCurrentTab () == Tab::Get && column == ScriptStarTab) {
        // The star: favourites first, as on My scripts; the Sort pop-up has no such item and keeps its own (#4412).
        sortReversed = sortOrder == SortOrder::Favourite && !sortReversed;
        sortOrder = SortOrder::Favourite;
        RefreshScriptList ();
        return;
    }
    if (column != ScriptNameTab && column != ScriptSecondTab && column != ScriptThirdTab && !(onMine && column == ScriptShortcutTab)) {
        return;
    }
    if (onMine) {
        const MineSortOrder order = column == ScriptSecondTab ? MineSortOrder::Source : column == ScriptThirdTab ? MineSortOrder::Status :
            column == ScriptShortcutTab ? MineSortOrder::Shortcut : MineSortOrder::Name;
        mineSortReversed = order == mineSortOrder && !mineSortReversed;
        mineSortOrder = order;
        RefreshScriptList ();
        return;
    }
    SortOrder order = SortOrder::Name;
    if (column == ScriptThirdTab) {
        order = SortOrder::Status;
    } else if (column == ScriptSecondTab) {
        order = (sortOrder == SortOrder::Author || sortOrder == SortOrder::Updated) ? sortOrder : SortOrder::Category;
    }
    sortReversed = order == sortOrder && !sortReversed;
    sortOrder = order;
    const short item = order == SortOrder::Category ? 2 : order == SortOrder::Author ? 3 : order == SortOrder::Updated ? 4 : order == SortOrder::Status ? 5 : 1;
    sortPopUp.SelectItem (item);
    RefreshScriptList ();
}

short ScriptManager::GetDetailsWidth () const
{
    const short clientWidth = GetClientWidth ();
    return savedDetailsWidth > 0 ? ClampDetailsWidth (savedDetailsWidth, clientWidth) : GetAutoDetailsWidth (clientWidth);
}

void ScriptManager::SaveWidths ()
{
    if (localActions.paletteState == nullptr || localActions.savePaletteState == nullptr) {
        return;
    }
    PaletteState& state = localActions.paletteState ();
    state.SetManagerDetailsWidth (savedDetailsWidth);
    state.SetManagerColumnWidths (savedSecondWidth, savedStatusWidth, savedShortcutWidth);
    localActions.savePaletteState ();
}

void ScriptManager::ResetColumns ()
{
    savedDetailsWidth = 0;
    savedSecondWidth = 0;
    savedStatusWidth = 0;
    savedShortcutWidth = 0;
    SaveWidths ();
    LayoutItems ();
}

// The border dragged is the right one of the column: the name's moves the border between the name and the second
// column, the second's the border between the second and the status, the status' the border between the status and the
// shortcut on My scripts (#4416) and the list's end on Marketplace, and the shortcut's the list's end, so the name takes
// the difference. The header gives the column's new width; when it does not, the change the event reports.
short ScriptManager::ListBoxHeaderItemResizeExited (const DG::ListBoxHeaderItemResizeEvent& ev)
{
    if (ev.GetSource () != &scriptList) {
        return 0;
    }
    const bool onMine = GetCurrentTab () == Tab::Mine;
    const short column = ev.GetHeaderItem ();
    if (column != ScriptNameTab && column != ScriptSecondTab && column != ScriptThirdTab &&
        !(onMine && column == ScriptShortcutTab)) {
        return 0;
    }
    const short oldWidth = column == ScriptNameTab ? shownNameWidth : column == ScriptSecondTab ? shownSecondWidth :
                           column == ScriptThirdTab ? shownStatusWidth : shownShortcutWidth;
    short newWidth = scriptList.GetHeaderItemSize (column);
    if (newWidth == oldWidth) {
        newWidth = static_cast<short> (oldWidth + ev.GetChange ());
    }
    const short change = static_cast<short> (newWidth - oldWidth);
    if (change == 0) {
        return 0;
    }
    short second = shownSecondWidth;
    short status = shownStatusWidth;
    short shortcut = shownShortcutWidth;
    if (column == ScriptNameTab) {
        second = static_cast<short> (second - change);
    } else if (column == ScriptSecondTab) {
        second = static_cast<short> (second + change);
        status = static_cast<short> (status - change);
    } else if (column == ScriptThirdTab) {
        status = static_cast<short> (status + change);
        if (onMine) {
            shortcut = static_cast<short> (shortcut - change);
        }
    } else {
        shortcut = static_cast<short> (shortcut + change);
    }
    savedSecondWidth = second < MinColumnWidth ? MinColumnWidth : second;
    savedStatusWidth = status < MinColumnWidth ? MinColumnWidth : status;
    if (onMine) {   // Marketplace has no shortcut column and keeps My scripts' width
        savedShortcutWidth = shortcut < MinColumnWidth ? MinColumnWidth : shortcut;
    }
    SaveWidths ();
    LayoutScriptListColumns ();
    scriptList.Invalidate ();
    return 0;
}

// The splitter between the list and the details was let go: the details take from there to the window's right margin.
void ScriptManager::SplitterDragExited (const DG::SplitterDragEvent& ev)
{
    if (ev.GetSource () != &detailsSplitter || isNarrow) {
        return;
    }
    const short clientWidth = GetClientWidth ();
    savedDetailsWidth = ClampDetailsWidth (static_cast<short> (clientWidth - 15 - ev.GetPosition ()), clientWidth);
    SaveWidths ();
    LayoutItems ();
}

// A double-click on the splitter gives the details their automatic width again; the list's columns stay.
void ScriptManager::SplitterDoubleClicked (const DG::SplitterDoubleClickEvent& ev)
{
    if (ev.GetSource () != &detailsSplitter || savedDetailsWidth == 0) {
        return;
    }
    savedDetailsWidth = 0;
    SaveWidths ();
    LayoutItems ();
}

// A marketplace script is a favourite of the palette by its slug, installed or not; an installed one also by its path,
// as it was named before #3480, which its LocalScript says.
bool ScriptManager::IsFavourite (const Script& script) const
{
    for (const LocalScript& local : localScripts) {
        if (local.kind == LocalScriptKind::Marketplace && local.marketplaceSlug == script.slug) {
            return local.isFavourite;
        }
    }
    return localActions.paletteState != nullptr && localActions.paletteState ().IsFavourite (PaletteState::MarketplaceKey (script.slug));
}

// The palette lists its dropdown again when an installed script's star changes, which lists Installed again here
// (LocalScriptsChanged); a script that is not installed only changes palette.json.
void ScriptManager::ToggleFavourite (short row)
{
    const LocalScript* rowScript = nullptr;
    if (GetCurrentTab () == Tab::Mine) {
        rowScript = GetLocalScriptOfRow (row);
    } else {
        if (row < 1 || static_cast<size_t> (row) > shownScripts.size () || shownScripts[static_cast<size_t> (row - 1)] >= scripts.size ()) {
            return;
        }
        const Script& script = scripts[shownScripts[static_cast<size_t> (row - 1)]];
        for (const LocalScript& local : localScripts) {
            if (local.kind == LocalScriptKind::Marketplace && local.marketplaceSlug == script.slug) {
                rowScript = &local;
            }
        }
        if (rowScript == nullptr) {
            if (localActions.paletteState == nullptr || localActions.savePaletteState == nullptr) {
                return;
            }
            const GS::UniString key = PaletteState::MarketplaceKey (script.slug);
            PaletteState& state = localActions.paletteState ();
            state.SetFavourite (key, !state.IsFavourite (key));
            localActions.savePaletteState ();
            RefreshAll ();
            return;
        }
    }
    if (rowScript == nullptr || localActions.setFavourite == nullptr) {
        return;
    }
    const LocalScript copy = *rowScript;   // the palette's change lists Installed again
    localActions.setFavourite (copy, !copy.isFavourite);
}

void ScriptManager::TextEditChanged (const DG::TextEditChangeEvent& ev)
{
    if (ev.GetSource () == &menuNameEdit) {
        // The slot's menu name, at once, as Manage Script Shortcuts... sets it; empty: "Run Script Shortcut N".
        const LocalScript* local = GetSelectedLocalScript ();
        if (isFillingShortcut || local == nullptr) {
            return;
        }
        const short slot = TapirPalette::Instance ().FindShortcutSlot (local->fileLocation);
        if (slot >= 0) {
            TapirPalette::Instance ().SetShortcutLabel (slot, menuNameEdit.GetText ());
        }
        return;
    }
    RefreshAll ();   // the search
}

void ScriptManager::CheckItemChanged (const DG::CheckItemChangeEvent& ev)
{
    if (ev.GetSource () == &followCheckBox) {
        const Script* script = GetSelectedScript ();
        if (script != nullptr) {
            SetFollowing (*script, followCheckBox.IsChecked ());
        }
        RefreshAll ();
        return;
    }
    if (ev.GetSource () == &keepCheckBox) {
        const LocalScript* local = GetSelectedLocalScript ();
        if (local == nullptr) {
            return;
        }
        const LocalScript copy = *local;
        const Script* marketplaceScript = GetMarketplaceScript (copy);
        const MarketplaceInstalls::InstalledScript* installed = marketplaceScript != nullptr ? GetInstalled (*marketplaceScript) : nullptr;
        if (installed != nullptr && installed->builtIn) {
            if (!keepCheckBox.IsChecked ()) {
                RemoveLocalScript (copy);   // Use Tapir's version
            }
        } else if (marketplaceScript != nullptr) {
            const Script script = *marketplaceScript;
            SetKept (script, keepCheckBox.IsChecked ());
        } else if (copy.kind == LocalScriptKind::BuiltIn && keepCheckBox.IsChecked ()) {
            KeepBuiltIn (copy);
        }
        RefreshDetails ();
        return;
    }
    RefreshAll ();   // Compatible scripts only
}

void ScriptManager::RadioItemChanged (const DG::RadioItemChangeEvent&)
{
    shownFilters.clear ();   // each tab has its own filters
    LayoutItems ();
    RefreshAll ();
}

void ScriptManager::PopUpChanged (const DG::PopUpChangeEvent& ev)
{
    if (ev.GetSource () == &sortPopUp) {
        const short item = sortPopUp.GetSelectedItem ();
        // The header click selects the item too: only another order starts from A to Z again.
        const SortOrder order = item == 2 ? SortOrder::Category : item == 3 ? SortOrder::Author : item == 4 ? SortOrder::Updated : item == 5 ? SortOrder::Status : SortOrder::Name;
        if (order != sortOrder) {
            sortOrder = order;
            sortReversed = false;
        }
        RefreshScriptList ();
        return;
    }
    if (ev.GetSource () == &shortcutPopUp) {
        const LocalScript* local = GetSelectedLocalScript ();
        if (isFillingShortcut || local == nullptr) {
            return;
        }
        const LocalScript copy = *local;
        SetShortcutSlot (copy, static_cast<short> (shortcutPopUp.GetSelectedItem () - 2));   // None is item 1: -1
        return;
    }
    if (ev.GetSource () == &versionPopUp) {
        if (!isFillingVersions) {
            const Script* script = GetDetailsScript ();
            RefreshVersionButton (script);
            // The Archicad and Tapir rows follow the chosen version (#4426).
            const ScriptVersion* chosen = script != nullptr ? GetChosenVersion (*script) : nullptr;
            if (chosen != nullptr) {
                ShowRequirements (chosen->archicadVersions, chosen->minTapirVersion);
                ApplyNarrowVisibility ();
                LayoutDetails ();
            }
        }
        return;
    }
    if (ev.GetSource () == &creatorPopUp) {
        const short item = creatorPopUp.GetSelectedItem ();
        if (isFillingCreators || item < 1 || static_cast<size_t> (item) > shownCreators.size ()) {
            return;
        }
        // The pop-up keeps one creator at a time.
        const GS::UniString& key = shownCreators[static_cast<size_t> (item - 1)];
        selectedCreators = key.IsEmpty () ? std::vector<GS::UniString> () : std::vector<GS::UniString> { key };
        RefreshFilterList ();
        RefreshScriptList ();
        return;
    }
    if (ev.GetSource () != &categoryPopUp || isFillingCategories) {
        return;
    }
    const short item = categoryPopUp.GetSelectedItem ();
    if (item < 1) {
        return;
    }
    SelectFilter (categoryPopUp.GetItemValue (item));
    RefreshFilterList ();
    RefreshScriptList ();
}

void ScriptManager::ItemToolTipRequested (const DG::ItemHelpEvent& ev, GS::UniString* toolTipText)
{
    if (toolTipText == nullptr) {
        return;
    }
    if (ev.GetSource () == &scriptList) {
        const short row = ev.GetSubItem ();
        if (GetCurrentTab () == Tab::Mine) {
            const LocalScript* script = GetLocalScriptOfRow (row);
            if (script != nullptr && !script->info.summary.IsEmpty ()) {
                *toolTipText = script->info.summary;
            }
        } else if (row >= 1 && static_cast<size_t> (row) <= shownScripts.size () && shownScripts[static_cast<size_t> (row - 1)] < scripts.size ()) {
            *toolTipText = scripts[shownScripts[static_cast<size_t> (row - 1)]].summary;
        }
        return;
    }
    if (ev.GetSource () == &fitsCheckBox) {
        *toolTipText = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_COMPATIBLE),
            static_cast<int> (VersionChecker::ArchicadMainVersion ()), GS::UniString (ADDON_VERSION).ToPrintf ());
        return;
    }
    // A greyed out button says why; an enabled one keeps its own help text.
    if (ev.GetSource () == &applyButton && !applyButton.IsEnabled ()) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_BATCH_INSTALL);
    } else if (ev.GetSource () == &discardButton && !discardButton.IsEnabled ()) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_BATCH_UNINSTALL);
    } else if (ev.GetSource () == &stopButton && !stopButton.IsEnabled ()) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_NOT_RUNNING);
    } else if (ev.GetSource () == &runButton && !runButton.IsEnabled ()) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_RUNNING);
    } else if ((ev.GetSource () == &installButton && !installButton.IsEnabled ()) || (ev.GetSource () == &updateButton && !updateButton.IsEnabled ())) {
        const Script* script = GetDetailsScript ();
        const ScriptVersion* chosen = script != nullptr ? GetChosenVersion (*script) : nullptr;
        const MarketplaceInstalls::InstalledScript* installed = script != nullptr ? GetInstalled (*script) : nullptr;
        GS::UniString reason;
        if (chosen != nullptr && installed != nullptr && installed->version == chosen->version) {
            *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_INSTALLED);
        } else if (chosen != nullptr && NeedsNewerTapir (*chosen) && !FitsThisArchicad (*chosen, reason)) {
            *toolTipText = reason;   // "needs Tapir 1.8.0, this is 1.7.2" (#4426)
        } else if (chosen != nullptr) {
            *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_NO_DOWNLOAD);
        }
        return;
    }
    // The links of the details (#4426)
    if (ev.GetSource () == &bylineText && !linkedCreator.IsEmpty ()) {
        const Script* script = GetDetailsScript ();
        if (script != nullptr) {
            const GS::UniString author = script->authorName.IsEmpty () ? script->authorGithub : script->authorName;
            *toolTipText = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_AUTHOR), author.ToPrintf ());
        }
    } else if (ev.GetSource () == &categoryValue && linkedCategory >= 0) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_CATEGORY);
    } else if (ev.GetSource () == &licenceValue && !linkedLicenceUrl.IsEmpty ()) {
        *toolTipText = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_LICENCE), licenceValue.GetText ().ToPrintf (),
            linkedLicenceUrl.ToPrintf ());
    }
}

void ScriptManager::StaticTextClicked (const DG::StaticTextClickEvent& ev)
{
    if (ev.GetSource () == &bylineText && !linkedCreator.IsEmpty ()) {
        const Script* script = GetDetailsScript ();
        ShowScriptsOfCreator (linkedCreator, script != nullptr ? script->slug : GS::EmptyUniString);
    } else if (ev.GetSource () == &categoryValue && linkedCategory >= 0) {
        ShowScriptsOfCategory (linkedCategory);
    } else if (ev.GetSource () == &licenceValue && !linkedLicenceUrl.IsEmpty ()) {
        OpenUrl (linkedLicenceUrl);
    }
}

// Only the creator's scripts on Marketplace, every category; from Installed the window goes to Marketplace, with the
// script selected there.
void ScriptManager::ShowScriptsOfCreator (const GS::UniString& creator, const GS::UniString& slug)
{
    // Copies: the links are cleared when the details are shown again.
    const GS::UniString key = creator;
    const GS::UniString scriptSlug = slug;
    if (GetCurrentTab () == Tab::Mine) {
        availableTab.Select ();
        shownFilters.clear ();   // each tab has its own filters
        LayoutItems ();
    }
    if (!scriptSlug.IsEmpty ()) {
        selectedSlug = scriptSlug;
    }
    selectedCreators = { key };
    SetSelectedFilters ({});   // every category and status
    RefreshAll ();
}

// Only the category's scripts on this tab; on Marketplace of every creator.
void ScriptManager::ShowScriptsOfCategory (short category)
{
    if (GetCurrentTab () == Tab::Get) {
        selectedCreators.clear ();
    }
    SelectFilter (FilterCategoryFirst + category);
    RefreshFilterList ();
    RefreshScriptList ();
}

GSErrCode ScriptManager::PaletteControlCallBack (Int32, API_PaletteMessageID messageID, GS::IntPtr param)
{
    switch (messageID) {
        case APIPalMsg_OpenPalette:
            Instance ().Show ();
            break;

        case APIPalMsg_ClosePalette:
            if (HasInstance ()) {
                Instance ().Hide ();
            }
            break;

        // Archicad hides the palettes for a while (e.g. on a tab switch); only a window that was open comes back.
        case APIPalMsg_HidePalette_Begin:
            if (HasInstance () && Instance ().IsVisible ()) {
                Instance ().DG::Palette::Hide ();
                Instance ().hiddenByArchicad = true;
            }
            break;

        case APIPalMsg_HidePalette_End:
            if (HasInstance () && Instance ().hiddenByArchicad) {
                Instance ().hiddenByArchicad = false;
                if (!Instance ().IsVisible ()) {
                    Instance ().DG::Palette::Show ();
                }
            }
            break;

        case APIPalMsg_IsPaletteVisible:
            *(reinterpret_cast<bool*> (param)) = HasInstance () && Instance ().IsVisible ();
            break;

        default:
            break;
    }

    return NoError;
}

GSErrCode ScriptManager::RegisterPaletteControlCallBack ()
{
    return ACAPI_RegisterModelessWindow (
                    GS::CalculateHashValue (paletteGuid),
                    PaletteControlCallBack,
                    API_PalEnabled_FloorPlan + API_PalEnabled_Section + API_PalEnabled_Elevation +
                    API_PalEnabled_InteriorElevation + API_PalEnabled_3D + API_PalEnabled_Detail +
                    API_PalEnabled_Worksheet + API_PalEnabled_Layout + API_PalEnabled_DocumentFrom3D,
                    GSGuid2APIGuid (paletteGuid));
}
