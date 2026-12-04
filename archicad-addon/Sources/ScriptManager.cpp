#include "ScriptManager.hpp"
#include "ResourceIds.hpp"
#include "AddOnVersion.hpp"
#include "Config.hpp"
#include "VersionChecker.hpp"
#include "ScriptRequirements.hpp"
#include "Sha256.hpp"
#include "TapirPalette.hpp"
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

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>

const GS::Guid          ScriptManager::paletteGuid ("{8C1F4E27-5B3A-4D96-A0E2-7F64B19C3D58}");
GS::Ref<ScriptManager>  ScriptManager::instance;

// The catalogue tools/generate_catalogue.py writes, read from the site-data branch on raw.githubusercontent.com,
// never through GitHub's API. Documents/Tapir/config.json's marketplaceCatalogueUrl overrides it for testing.
static const char* const DefaultCatalogueUrl = "https://raw.githubusercontent.com/ENZYME-APD/tapir-archicad-automation/site-data/catalogue.json";
static const char* const ScriptsPageUrl = "https://archicad-api.com/scripts/";
static const char* const ShareScriptPageUrl = "https://archicad-api.com/scripts/share/";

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
static constexpr short AllCategoriesItem = 1;   // the Categories list's first item; the categories follow it

// The columns of the lists
static constexpr short CategoryNameTab = 1;
static constexpr short CategoryCountTab = 2;
// Below this client width the window has one column instead of three; it cannot be made smaller than the minimum.
static constexpr short NarrowWidth = 780;
static constexpr short MinWidth = 360;
static constexpr short MinHeight = 560;
// The tick box column's characters, in UTF-8: U+2610 BALLOT BOX and U+2611 BALLOT BOX WITH CHECK.
static const char* const BallotBox = "\xE2\x98\x90";
static const char* const BallotBoxChecked = "\xE2\x98\x91";
// The favourite column's characters: U+2606 WHITE STAR and U+2605 BLACK STAR.
static const char* const StarEmpty = "\xE2\x98\x86";
static const char* const StarFilled = "\xE2\x98\x85";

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

static GS::UniString ToLowerCased (const GS::UniString& text)
{
#ifdef ServerMainVers_3000
    return text.GetLowerCased ();
#else
    return text.ToLowerCase ();
#endif
}


// The commands of the list's right-click menu. Each is a DG::Command of Tapir's 'MDID' (RFIX/AddOnFix.grc), so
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
    RemoveCommand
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

// Downloads the body of url (FetchUrl). error: why it failed. An empty body is an error unless allowEmpty: a helper
// file may be empty (utilities/__init__.py is, #3045).
static bool DownloadBytes (const GS::UniString& url, std::vector<char>& body, GS::UniString& error, bool allowEmpty = false)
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

static bool ReadFileBytes (const IO::Location& location, std::vector<char>& bytes)
{
    bool exists = false;
    if (IO::fileSystem.Contains (location, &exists) != NoError || !exists) {
        return false;
    }
    IO::File file (location);
    if (file.GetStatus () != NoError || file.Open (IO::File::ReadMode) != NoError) {
        return false;
    }
    UInt64 length = 0;
    bool ok = file.GetDataLength (&length) == NoError && length > 0 && length < 64ull * 1024 * 1024;
    if (ok) {
        bytes.resize (static_cast<size_t> (length));
        ok = file.ReadBin (bytes.data (), static_cast<USize> (length)) == NoError;
    }
    file.Close ();
    return ok;
}

// The last good catalogue, kept as {"fetchedAt": <seconds since 1970>, "catalogue": <the catalogue as fetched>}.
static void WriteCatalogueCache (const std::vector<char>& catalogue, std::time_t fetchedAt)
{
    IO::Location folder = MarketplaceInstalls::GetMarketplaceFolder ();
    IO::fileSystem.CreateFolderTree (folder);

    IO::File file (GetCatalogueCacheLocation (), IO::File::OnNotFound::Create);
    if (file.GetStatus () != NoError || file.Open (IO::File::WriteEmptyMode) != NoError) {
        return;
    }
    const std::string prefix = "{\"fetchedAt\": " + std::to_string (static_cast<long long> (fetchedAt)) + ", \"catalogue\": ";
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
        result.push_back (script);
    }
    return true;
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

// "28, 29, 30": the catalogue's versions (std::vector<int>) or a header's (GS::Array<Int32>).
template <typename Versions>
static GS::UniString JoinArchicadVersions (const Versions& versions)
{
    GS::UniString text;
    for (const auto version : versions) {
        if (!text.IsEmpty ()) {
            text += ", ";
        }
        text += GS::UniString::Printf ("%d", static_cast<int> (version));
    }
    return text;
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

// The Tapir Palette's shortcut slots that point at a file in folder are set to newLocation, or cleared when it is
// empty: on Update they follow the script to its new version's folder, on Remove they are cleared.
static void ReplaceShortcutSlotsIn (const IO::Location& folder, const IO::Location& newLocation)
{
    if (!TapirPalette::HasInstance ()) {
        return;
    }
    TapirPalette& palette = TapirPalette::Instance ();
    for (short slot = 0; slot < TapirPalette::ScriptShortcutSlotCount; ++slot) {
        const IO::Location assigned = palette.GetShortcutSlot (slot);
        if (!assigned.IsEmpty () && IsInFolder (assigned, folder)) {
            palette.SetShortcutSlot (slot, newLocation);
        }
    }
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
// writes as https://raw.githubusercontent.com/<repo>/<commit>/marketplace/<slug>/<entry>. The README.md and the
// screenshots/ of the script are in the same folder at the same commit. Empty when the url is not https.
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

// The page of the README browser: the README as plain text, then the screenshots. The page fetches them itself, so
// the window never waits for them. Every text from the catalogue reaches the page as an escaped string and is
// shown with textContent or as an image address, never as HTML.
static GS::UniString BuildReadmePage (const GS::UniString& folder, const GS::Array<GS::UniString>& screenshots)
{
    std::string shots = "[";
    for (UIndex i = 0; i < screenshots.GetSize (); ++i) {
        if (i > 0) {
            shots += ",";
        }
        shots += ToJavaScriptString (screenshots[i]);
    }
    shots += "]";

    std::string page =
        "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><style>"
        "html,body{margin:0;padding:0;background:#fff;color:#263238;}"
        "body{font:12px -apple-system,'Segoe UI',Helvetica,Arial,sans-serif;padding:6px;}"
        "pre{white-space:pre-wrap;word-wrap:break-word;font:12px -apple-system,'Segoe UI',Helvetica,Arial,sans-serif;margin:0 0 8px 0;}"
        "h4{margin:8px 0 4px 0;font-size:12px;}"
        "img{display:block;max-width:100%;height:auto;margin:0 0 8px 0;border:1px solid #cfd8dc;}"
        "</style></head><body><pre id=\"readme\"></pre><div id=\"shots\"></div><script>(function () {"
        "var folder = " + ToJavaScriptString (folder) + ";"
        "var screenshots = " + shots + ";"
        "var readme = document.getElementById ('readme');"
        "readme.textContent = " + ToJavaScriptString (ManagerText (ID_SCRIPT_MANAGER_STRINGS_README_LOADING)) + ";"
        "var failed = " + ToJavaScriptString (ManagerText (ID_SCRIPT_MANAGER_STRINGS_README_FAILED)) + ";"
        "var request = new XMLHttpRequest ();"
        "request.onload = function () { readme.textContent = (request.status === 200) ? request.responseText : failed; };"
        "request.onerror = function () { readme.textContent = failed; };"
        "request.open ('GET', folder + '/README.md');"
        "request.send ();"
        "var shotsElement = document.getElementById ('shots');"
        "if (screenshots.length > 0) {"
        "  var heading = document.createElement ('h4');"
        "  heading.textContent = " + ToJavaScriptString (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SCREENSHOTS)) + ";"
        "  shotsElement.appendChild (heading);"
        "}"
        "for (var i = 0; i < screenshots.length; ++i) {"
        "  var image = document.createElement ('img');"
        "  image.alt = screenshots[i];"
        "  image.src = folder + '/screenshots/' + encodeURIComponent (screenshots[i]);"
        "  shotsElement.appendChild (image);"
        "}"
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

ScriptManager::ScriptManager ()
    : DG::Palette (ACAPI_GetOwnResModule (), ID_SCRIPT_MANAGER, ACAPI_GetOwnResModule (), paletteGuid)
    , searchEdit (GetReference (), ID_SCRIPT_MANAGER_SEARCH)
    , builtInTab (GetReference (), ID_SCRIPT_MANAGER_BUILT_IN_TAB)
    , installedTab (GetReference (), ID_SCRIPT_MANAGER_INSTALLED_TAB)
    , updatesTab (GetReference (), ID_SCRIPT_MANAGER_UPDATES_TAB)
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
    , applyButton (GetReference (), ID_SCRIPT_MANAGER_APPLY)
    , discardButton (GetReference (), ID_SCRIPT_MANAGER_DISCARD)
    , updateButton (GetReference (), ID_SCRIPT_MANAGER_UPDATE)
    , updateAllButton (GetReference (), ID_SCRIPT_MANAGER_UPDATE_ALL)
    , readmeBrowser (GetReference (), ID_SCRIPT_MANAGER_README)
    , allTab (GetReference (), ID_SCRIPT_MANAGER_ALL_TAB)
    , resultText (GetReference (), ID_SCRIPT_MANAGER_RESULT)
    , runButton (GetReference (), ID_SCRIPT_MANAGER_RUN)
    , stopButton (GetReference (), ID_SCRIPT_MANAGER_STOP)
    , outputButton (GetReference (), ID_SCRIPT_MANAGER_OUTPUT)
    , fixButton (GetReference (), ID_SCRIPT_MANAGER_FIX)
    , addScriptButton (GetReference (), ID_SCRIPT_MANAGER_ADD_SCRIPT)
    , categoryPopUp (GetReference (), ID_SCRIPT_MANAGER_CATEGORY_POPUP)
    , scriptsFolderButton (GetReference (), ID_SCRIPT_MANAGER_SCRIPTS_FOLDER)
    , openFolderButton (GetReference (), ID_SCRIPT_MANAGER_OPEN_FOLDER)
    , myScriptsTab (GetReference (), ID_SCRIPT_MANAGER_MY_SCRIPTS_TAB)
    , favouritesTab (GetReference (), ID_SCRIPT_MANAGER_FAVOURITES_TAB)
    , followCheckBox (GetReference (), ID_SCRIPT_MANAGER_FOLLOW)
    , creatorList (GetReference (), ID_SCRIPT_MANAGER_CREATORS)
    , creatorPopUp (GetReference (), ID_SCRIPT_MANAGER_CREATOR_POPUP)
{
    SetGrowType (DG::Dialog::HVGrow);
    SetMinClientSize (MinWidth, MinHeight);

    allTab.Select ();
    // A tooltip for each row: the whole summary, which the Summary column may cut off.
    scriptList.SetHelpStyle (DG::ListBox::HSForItem);
    fitsCheckBox.Check ();
    licenceLabelText = licenceLabel.GetText ();
    scriptsPageButton.Hide ();

    // The categories: "All categories", then the 12 categories, each with the number of scripts beside it.
    const short categoryListWidth = categoryList.GetItemWidth ();
    const short countStart = static_cast<short> (categoryListWidth - 36);
    categoryList.SetTabFieldCount (2);
    categoryList.SetTabFieldProperties (CategoryNameTab, 0, countStart, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
    categoryList.SetTabFieldProperties (CategoryCountTab, countStart, categoryListWidth, DG::ListBox::Right, DG::ListBox::NoTruncate, false);
    for (short category = 0; category <= CategoryCount; ++category) {
        categoryList.AppendItem ();
        categoryList.SetTabItemText (static_cast<short> (AllCategoriesItem + category), CategoryNameTab,
            ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES + category));
    }
    categoryList.SetTabItemFontStyle (AllCategoriesItem, CategoryNameTab, DG::Font::Bold);
    categoryList.SetTabItemFontStyle (AllCategoriesItem, CategoryCountTab, DG::Font::Bold);
    categoryList.SelectItem (AllCategoriesItem);
    for (short category = 0; category <= CategoryCount; ++category) {
        categoryPopUp.AppendItem ();   // RefreshCategoryList gives the items their texts and counts
    }

    SetupScriptListColumns ();
    // The scripts of the Tapir Palette are listed at once, and the installed ones even when no catalogue can be loaded.
    localActions = TapirPalette::Instance ().GetLocalScriptActions ();
    LoadLocalScripts ();
    LoadInstalls ();
    LayoutItems ();
    RefreshAll ();

    // Attached once the controls are set up, so that setting them up sends no change events here.
    Attach (*this);
    enabledCheckBox.Attach (*this);
    applyButton.Attach (*this);
    discardButton.Attach (*this);
    updateButton.Attach (*this);
    updateAllButton.Attach (*this);
    searchEdit.Attach (*this);
    allTab.Attach (*this);
    builtInTab.Attach (*this);
    myScriptsTab.Attach (*this);
    favouritesTab.Attach (*this);
    followCheckBox.Attach (*this);
    creatorList.Attach (*this);
    creatorPopUp.Attach (*this);
    installedTab.Attach (*this);
    updatesTab.Attach (*this);
    refreshButton.Attach (*this);
    runButton.Attach (*this);
    stopButton.Attach (*this);
    outputButton.Attach (*this);
    fixButton.Attach (*this);
    addScriptButton.Attach (*this);
    scriptsFolderButton.Attach (*this);
    categoryPopUp.Attach (*this);
    openFolderButton.Attach (*this);
    categoryList.Attach (*this);
    fitsCheckBox.Attach (*this);
    scriptList.Attach (*this);
    shareButton.Attach (*this);
    scriptsPageButton.Attach (*this);
    closeButton.Attach (*this);

    // A script that was started from the bar, a shortcut or this window changes the result line shown here.
    ScriptRunResults::Instance ().SetChangedHandler ([this] () { ShowRunResult (); });

    // Without this DG sends no drag and drop events, and a .py file dropped on the list does nothing
    EnableDragAndDropEvent ();

    BeginEventProcessing ();
}

ScriptManager::~ScriptManager ()
{
    ScriptRunResults::Instance ().SetChangedHandler (nullptr);
    searchEdit.Detach (*this);
    allTab.Detach (*this);
    builtInTab.Detach (*this);
    myScriptsTab.Detach (*this);
    favouritesTab.Detach (*this);
    followCheckBox.Detach (*this);
    creatorList.Detach (*this);
    creatorPopUp.Detach (*this);
    runButton.Detach (*this);
    stopButton.Detach (*this);
    outputButton.Detach (*this);
    fixButton.Detach (*this);
    addScriptButton.Detach (*this);
    scriptsFolderButton.Detach (*this);
    categoryPopUp.Detach (*this);
    openFolderButton.Detach (*this);
    installedTab.Detach (*this);
    updatesTab.Detach (*this);
    refreshButton.Detach (*this);
    categoryList.Detach (*this);
    fitsCheckBox.Detach (*this);
    scriptList.Detach (*this);
    shareButton.Detach (*this);
    scriptsPageButton.Detach (*this);
    closeButton.Detach (*this);
    enabledCheckBox.Detach (*this);
    applyButton.Detach (*this);
    discardButton.Detach (*this);
    updateButton.Detach (*this);
    updateAllButton.Detach (*this);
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
    const GS::UniString& configuredUrl = Config::Instance ().MarketplaceCatalogueUrl ();
    return configuredUrl.IsEmpty () ? GS::UniString (DefaultCatalogueUrl) : configuredUrl;
}

bool ScriptManager::FetchCatalogue (const GS::UniString& url, std::vector<char>& catalogue)
{
    int statusCode = 0;
    GS::UniString exceptionText;
    return FetchUrl (url, catalogue, statusCode, exceptionText) == FetchResult::Answered && statusCode == 200 && !catalogue.empty ();
}

void ScriptManager::ApplyFetchedCatalogue (const std::vector<char>& catalogue)
{
    GS::ObjectState catalogueOS;
    std::vector<Script> fetchedScripts;
    if (!BytesToObjectState (catalogue, catalogueOS) || !ParseCatalogue (catalogueOS, fetchedScripts)) {
        return;
    }
    WriteCatalogueCache (catalogue, std::time (nullptr));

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
    const GS::UniString url = CatalogueUrl ();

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
        rows.clear ();   // the rows point into the old list
        scripts = std::move (fetchedScripts);
        hasCatalogue = true;
        catalogueTime = std::time (nullptr);
        WriteCatalogueCache (body, catalogueTime);
    } else {
        ACAPI_WriteReport (ManagerText (ID_SCRIPT_MANAGER_STRINGS_FETCH_FAILED_REPORT), false, url.ToPrintf (), fetchError.ToPrintf ());

        // The cached copy, with the time it was fetched. Without one, the window keeps what it shows already.
        std::vector<char> cached;
        GS::ObjectState cacheOS;
        GS::ObjectState cachedCatalogueOS;
        std::vector<Script> cachedScripts;
        if (ReadFileBytes (GetCatalogueCacheLocation (), cached) &&
            BytesToObjectState (cached, cacheOS) &&
            cacheOS.Get ("catalogue", cachedCatalogueOS) &&
            ParseCatalogue (cachedCatalogueOS, cachedScripts))
        {
            double fetchedAt = 0.0;
            cacheOS.Get ("fetchedAt", fetchedAt);
            rows.clear ();
            scripts = std::move (cachedScripts);
            hasCatalogue = true;
            catalogueTime = static_cast<std::time_t> (fetchedAt);
        }
    }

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
    rows.clear ();   // the rows point into the list changed here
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

const ScriptManager::ScriptVersion* ScriptManager::GetUpdate (const Script& script) const
{
    return FindUpdate (script, GetInstalled (script));
}

const ScriptManager::ScriptVersion* ScriptManager::FindUpdate (const Script& script, const MarketplaceInstalls::InstalledScript* installed)
{
    if (installed == nullptr || !script.inCatalogue) {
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

// ---- The tick boxes ----

bool ScriptManager::IsTicked (const Script& script) const
{
    for (const auto& change : pendingChanges) {
        if (change.first == script.slug) {
            return change.second;
        }
    }
    return GetInstalled (script) != nullptr;
}

// An installed script can always be unticked; one that is not installed only when its newest version can be
// downloaded and fits this Archicad and Tapir.
bool ScriptManager::CanTick (const Script& script) const
{
    if (GetInstalled (script) != nullptr) {
        return true;
    }
    if (!script.inCatalogue || script.versions.empty ()) {
        return false;
    }
    const ScriptVersion& newest = script.versions.front ();
    GS::UniString reason;
    return !newest.url.IsEmpty () && !newest.sha256.IsEmpty () && FitsThisArchicad (newest, reason);
}

void ScriptManager::ToggleTick (const Script& script)
{
    if (!CanTick (script)) {
        return;
    }
    const bool installed = GetInstalled (script) != nullptr;
    const bool ticked = !IsTicked (script);
    std::vector<std::pair<GS::UniString, bool>> kept;
    for (const auto& change : pendingChanges) {
        if (change.first != script.slug) {
            kept.push_back (change);
        }
    }
    // Ticked back to what is installed: nothing to apply for it any more.
    if (ticked != installed) {
        kept.emplace_back (script.slug, ticked);
    }
    pendingChanges = std::move (kept);
}

// Asks once, listing the scripts, then installs the newly ticked scripts and removes the unticked ones. A script that
// cannot be installed (the reason was shown) keeps its box as it was, unticked.
void ScriptManager::ApplyPendingChanges ()
{
    std::vector<Script> toInstall;
    std::vector<Script> toRemove;
    for (const auto& change : pendingChanges) {
        for (const Script& script : scripts) {
            if (script.slug != change.first) {
                continue;
            }
            const bool installed = GetInstalled (script) != nullptr;
            if (change.second && !installed && CanTick (script)) {
                toInstall.push_back (script);
            } else if (!change.second && installed) {
                toRemove.push_back (script);
            }
            break;
        }
    }
    if (toInstall.empty () && toRemove.empty ()) {
        pendingChanges.clear ();
        RefreshAll ();
        return;
    }

    GS::UniString details;
    for (const Script& script : toInstall) {
        details += GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_APPLY_INSTALL_LINE), script.name.ToPrintf ()) + "\n";
    }
    for (const Script& script : toRemove) {
        details += GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_APPLY_REMOVE_LINE), script.name.ToPrintf ()) + "\n";
    }
    const short response = DGAlert (DG_WARNING, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALERT_TITLE),
        GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_APPLY_QUESTION), static_cast<int> (toInstall.size ()), static_cast<int> (toRemove.size ())),
        details,
        ManagerText (ID_SCRIPT_MANAGER_STRINGS_APPLY),
        ManagerText (ID_SCRIPT_MANAGER_STRINGS_CANCEL));
    if (response != DG_OK) {
        return;
    }

    bool changed = false;
    for (const Script& script : toRemove) {
        if (Remove (script, false)) {
            changed = true;
            LoadInstalls ();
        }
    }
    for (const Script& script : toInstall) {
        if (Install (script, script.versions.front ())) {
            changed = true;
            LoadInstalls ();
        }
    }
    pendingChanges.clear ();
    if (changed) {
        LoadInstalls ();
        NotifyPalette ();
    }
    RefreshAll ();
}

// ---- Favourites and creators ----

PaletteState* ScriptManager::GetPaletteState () const
{
    return TapirPalette::HasInstance () ? &TapirPalette::Instance ().GetPaletteState () : nullptr;
}

GS::UniString ScriptManager::GetFavouriteKey (const Row& row) const
{
    if (row.isCatalogue) {
        return row.index < scripts.size () ? PaletteState::FavouriteKeyOfSlug (scripts[row.index].slug) : GS::UniString ();
    }
    if (row.index >= localScripts.GetSize ()) {
        return GS::UniString ();
    }
    GS::UniString path;
    localScripts[static_cast<UIndex> (row.index)].fileLocation.ToPath (&path);
    return path;
}

// A marketplace script starred in the Tapir Palette before by its path counts too.
bool ScriptManager::IsFavouriteRow (const Row& row) const
{
    const PaletteState* state = GetPaletteState ();
    if (state == nullptr) {
        return false;
    }
    if (state->IsFavourite (GetFavouriteKey (row))) {
        return true;
    }
    const Int32 localIndex = row.isCatalogue ? FindLocalCopy (scripts[row.index]) : -1;
    if (localIndex >= 0) {
        GS::UniString path;
        localScripts[static_cast<UIndex> (localIndex)].fileLocation.ToPath (&path);
        return state->IsFavourite (path);
    }
    return false;
}

void ScriptManager::ToggleFavourite (const Row& row)
{
    if (!TapirPalette::HasInstance ()) {
        return;
    }
    TapirPalette& palette = TapirPalette::Instance ();
    const bool isFavourite = !IsFavouriteRow (row);
    if (!isFavourite && row.isCatalogue) {
        // also the path a palette star used for it
        const Int32 localIndex = FindLocalCopy (scripts[row.index]);
        if (localIndex >= 0) {
            GS::UniString path;
            localScripts[static_cast<UIndex> (localIndex)].fileLocation.ToPath (&path);
            palette.GetPaletteState ().SetFavourite (path, false);
        }
    }
    palette.SetFavourite (GetFavouriteKey (row), isFavourite);
}

GS::UniString ScriptManager::GetCreatorKey (const Row& row) const
{
    if (row.isCatalogue) {
        if (row.index >= scripts.size ()) {
            return GS::UniString ();
        }
        const Script& script = scripts[row.index];
        if (!script.authorGithub.IsEmpty ()) {
            return "github:" + ToLowerCased (script.authorGithub);
        }
        return script.authorName.IsEmpty () ? GS::UniString () : "name:" + ToLowerCased (script.authorName);
    }
    if (row.index >= localScripts.GetSize ()) {
        return GS::UniString ();
    }
    const GS::UniString& author = localScripts[static_cast<UIndex> (row.index)].info.author;
    return author.IsEmpty () ? GS::UniString () : "name:" + ToLowerCased (author);
}

GS::UniString ScriptManager::GetCreatorName (const Row& row) const
{
    if (row.isCatalogue) {
        if (row.index >= scripts.size ()) {
            return GS::UniString ();
        }
        const Script& script = scripts[row.index];
        return script.authorName.IsEmpty () ? script.authorGithub : script.authorName;
    }
    return row.index < localScripts.GetSize () ? localScripts[static_cast<UIndex> (row.index)].info.author : GS::UniString ();
}

bool ScriptManager::IsFollowing (const GS::UniString& creatorKey) const
{
    const PaletteState* state = GetPaletteState ();
    return state != nullptr && state->IsFollowing (creatorKey);
}

// Following a creator marks the catalogue scripts of theirs listed now as known: only the ones they publish later
// show as new.
void ScriptManager::SetFollowing (const GS::UniString& creatorKey, bool isFollowing)
{
    PaletteState* state = GetPaletteState ();
    if (state == nullptr || creatorKey.IsEmpty ()) {
        return;
    }
    state->SetFollowing (creatorKey, isFollowing);
    if (isFollowing) {
        for (size_t i = 0; i < scripts.size (); ++i) {
            Row row;
            row.index = i;
            if (scripts[i].inCatalogue && GetCreatorKey (row) == creatorKey) {
                state->AddKnownScript (scripts[i].slug);
            }
        }
    }
    TapirPalette::Instance ().SavePaletteState ();
}

bool ScriptManager::IsNewScript (const Script& script) const
{
    const PaletteState* state = GetPaletteState ();
    if (state == nullptr || !script.inCatalogue || GetInstalled (script) != nullptr || state->IsKnownScript (script.slug)) {
        return false;
    }
    for (size_t i = 0; i < scripts.size (); ++i) {
        if (&scripts[i] == &script) {
            Row row;
            row.index = i;
            return state->IsFollowing (GetCreatorKey (row));
        }
    }
    return false;
}

// "All creators" in bold, then the creators of the tab's scripts (search and category applied), the followed ones
// first and starred, each with its number of scripts. The selected creator stays selected while listed.
void ScriptManager::RefreshCreatorList ()
{
    const GS::UniString category = GetSelectedCategory ();
    struct Creator {
        GS::UniString key;
        GS::UniString name;
        bool          followed = false;
        int           count = 0;
    };
    std::vector<Creator> creators;
    int allCount = 0;
    for (const Row& row : GetRowsOfTabAndSearch ()) {
        if (!category.IsEmpty () && GetRowCategory (row) != category) {
            continue;
        }
        ++allCount;
        const GS::UniString key = GetCreatorKey (row);
        if (key.IsEmpty ()) {
            continue;
        }
        bool found = false;
        for (Creator& creator : creators) {
            if (creator.key == key) {
                ++creator.count;
                found = true;
                break;
            }
        }
        if (!found) {
            Creator creator;
            creator.key = key;
            creator.name = GetCreatorName (row);
            creator.followed = IsFollowing (key);
            creator.count = 1;
            creators.push_back (creator);
        }
    }
    // A selected creator with no script left here is unselected.
    if (!selectedCreator.IsEmpty ()) {
        bool listed = false;
        for (const Creator& creator : creators) {
            listed = listed || creator.key == selectedCreator;
        }
        if (!listed) {
            selectedCreator = GS::UniString ();
        }
    }
    std::stable_sort (creators.begin (), creators.end (), [] (const Creator& a, const Creator& b) {
        if (a.followed != b.followed) {
            return a.followed;
        }
        return ToLowerCased (a.name) < ToLowerCased (b.name);
    });

    creatorKeys.clear ();
    creatorList.DisableDraw ();
    if (creatorList.GetItemCount () > 0) {
        creatorList.DeleteItem (DG::ListBox::AllItems);
    }
    if (creatorPopUp.GetItemCount () > 0) {
        creatorPopUp.DeleteItem (DG::PopUp::AllItems);
    }
    const short listWidth = creatorList.GetItemWidth ();
    creatorList.SetTabFieldCount (2);
    creatorList.SetTabFieldProperties (CategoryNameTab, 0, static_cast<short> (listWidth - 36), DG::ListBox::Left, DG::ListBox::EndTruncate, false);
    creatorList.SetTabFieldProperties (CategoryCountTab, static_cast<short> (listWidth - 36), listWidth, DG::ListBox::Right, DG::ListBox::NoTruncate, false);
    creatorList.AppendItem ();
    creatorList.SetTabItemText (1, CategoryNameTab, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CREATORS));
    creatorList.SetTabItemText (1, CategoryCountTab, GS::UniString::Printf ("%d", allCount));
    creatorList.SetTabItemFontStyle (1, CategoryNameTab, DG::Font::Bold);
    creatorList.SetTabItemFontStyle (1, CategoryCountTab, DG::Font::Bold);
    creatorPopUp.AppendItem ();
    creatorPopUp.SetItemText (1, GS::UniString::Printf ("%T (%d)", ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CREATORS).ToPrintf (), allCount));
    short itemToSelect = 1;
    for (const Creator& creator : creators) {
        const GS::UniString label = creator.followed ? GS::UniString (StarFilled, CC_UTF8) + " " + creator.name : creator.name;
        creatorList.AppendItem ();
        const short item = creatorList.GetItemCount ();
        creatorList.SetTabItemText (item, CategoryNameTab, label);
        creatorList.SetTabItemText (item, CategoryCountTab, GS::UniString::Printf ("%d", creator.count));
        creatorPopUp.AppendItem ();
        creatorPopUp.SetItemText (creatorPopUp.GetItemCount (), GS::UniString::Printf ("%T (%d)", label.ToPrintf (), creator.count));
        creatorKeys.push_back (creator.key);
        if (creator.key == selectedCreator) {
            itemToSelect = item;
        }
    }
    creatorList.SelectItem (itemToSelect);
    creatorPopUp.SelectItem (itemToSelect);
    creatorList.EnableDraw ();
    creatorList.Redraw ();
}

ScriptManager::Tab ScriptManager::GetCurrentTab () const
{
    if (installedTab.IsSelected ()) {
        return Tab::Installed;
    }
    if (builtInTab.IsSelected ()) {
        return Tab::BuiltIn;
    }
    if (myScriptsTab.IsSelected ()) {
        return Tab::MyScripts;
    }
    if (favouritesTab.IsSelected ()) {
        return Tab::Favourites;
    }
    if (updatesTab.IsSelected ()) {
        return Tab::Updates;
    }
    return Tab::All;
}

GS::UniString ScriptManager::GetSelectedCategory () const
{
    const short item = categoryList.GetSelectedItem ();
    if (item <= AllCategoriesItem || item > AllCategoriesItem + CategoryCount) {
        return GS::EmptyUniString;
    }
    return GS::UniString (CategoryKeys[item - AllCategoriesItem - 1]);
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
    if (ToLowerCased (script.name).Contains (lowerCasedSearch) || ToLowerCased (script.authorName).Contains (lowerCasedSearch) ||
        ToLowerCased (script.authorGithub).Contains (lowerCasedSearch))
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

// The search of a palette script: the name, the file name, what the script does and where it comes from.
static bool MatchesLocalSearch (const LocalScript& script, const GS::UniString& lowerCasedSearch)
{
    return lowerCasedSearch.IsEmpty () || ToLowerCased (script.name).Contains (lowerCasedSearch) ||
        ToLowerCased (script.fileName).Contains (lowerCasedSearch) || ToLowerCased (script.info.summary).Contains (lowerCasedSearch) ||
        ToLowerCased (script.source).Contains (lowerCasedSearch);
}

bool ScriptManager::IsBuiltIn (const LocalScript& script) const
{
    return script.source == LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_BUILT_IN);
}

// The palette lists the enabled installed marketplace scripts too; the list shows them as their catalogue script.
bool ScriptManager::IsMarketplaceCopy (const LocalScript& script) const
{
    return script.source == LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_MARKETPLACE);
}

Int32 ScriptManager::FindLocalCopy (const Script& script) const
{
    const MarketplaceInstalls::InstalledScript* installed = GetInstalled (script);
    if (installed == nullptr) {
        return -1;
    }
    IO::Location entryLocation = MarketplaceInstalls::GetVersionFolder (script.slug, installed->version);
    entryLocation.AppendToLocal (IO::Name (installed->entry));
    for (UIndex i = 0; i < localScripts.GetSize (); ++i) {
        if (IsMarketplaceCopy (localScripts[i]) && localScripts[i].fileLocation == entryLocation) {
            return static_cast<Int32> (i);
        }
    }
    return -1;
}

// The rows of the current tab and search, before the category filter: on All, the catalogue's scripts (those that fit,
// unless Fits this Archicad is off, and every installed one) and the palette's own; on Installed and Updates the
// installed catalogue scripts; on Built-in and Custom the palette's own of that kind.
std::vector<ScriptManager::Row> ScriptManager::GetRowsOfTabAndSearch () const
{
    std::vector<Row> result;
    const Tab tab = GetCurrentTab ();
    const GS::UniString search = ToLowerCased (searchEdit.GetText ());
    const bool onlyFitting = fitsCheckBox.IsChecked ();
    if (tab == Tab::All || tab == Tab::Installed || tab == Tab::Updates || tab == Tab::Favourites) {
        for (size_t i = 0; i < scripts.size (); ++i) {
            const Script& script = scripts[i];
            if (!MatchesSearch (script, search)) {
                continue;
            }
            const bool installed = GetInstalled (script) != nullptr;
            if (tab == Tab::Installed && !installed) {
                continue;
            }
            if (tab == Tab::Updates && GetUpdate (script) == nullptr) {
                continue;
            }
            if (tab == Tab::Favourites) {
                Row candidate;
                candidate.index = i;
                if (!IsFavouriteRow (candidate) && !IsNewScript (script)) {
                    continue;
                }
            }
            if (tab == Tab::All && !installed) {
                GS::UniString reason;
                if (!script.inCatalogue || (onlyFitting && !FitsThisArchicad (script, reason))) {
                    continue;
                }
            }
            Row row;
            row.isCatalogue = true;
            row.index = i;
            row.localIndex = FindLocalCopy (script);
            result.push_back (row);
        }
    }
    if (tab == Tab::All || tab == Tab::BuiltIn || tab == Tab::MyScripts || tab == Tab::Favourites) {
        for (UIndex i = 0; i < localScripts.GetSize (); ++i) {
            const LocalScript& script = localScripts[i];
            if (IsMarketplaceCopy (script) || !MatchesLocalSearch (script, search)) {
                continue;
            }
            if ((tab == Tab::BuiltIn && !IsBuiltIn (script)) || (tab == Tab::MyScripts && IsBuiltIn (script))) {
                continue;
            }
            Row row;
            row.isCatalogue = false;
            row.index = i;
            row.localIndex = static_cast<Int32> (i);
            if (tab == Tab::Favourites && !IsFavouriteRow (row)) {
                continue;
            }
            result.push_back (row);
        }
    }
    return result;
}

GS::UniString ScriptManager::GetRowCategory (const Row& row) const
{
    if (row.isCatalogue ? row.index >= scripts.size () : row.index >= localScripts.GetSize ()) {
        return GS::EmptyUniString;
    }
    return row.isCatalogue ? scripts[row.index].category : localScripts[static_cast<UIndex> (row.index)].info.category;
}

// Status: a palette script's source; a catalogue script's state, with the change its tick box stages.
GS::UniString ScriptManager::GetRowText (const Row& row, short column) const
{
    if (row.isCatalogue ? row.index >= scripts.size () : row.index >= localScripts.GetSize ()) {
        return GS::EmptyUniString;
    }
    if (!row.isCatalogue) {
        const LocalScript& script = localScripts[static_cast<UIndex> (row.index)];
        switch (column) {
            case NameColumn:    return script.name;
            case StatusColumn:  return script.source;
            case SummaryColumn: return script.info.summary;
            case VersionColumn: return script.info.version;
            default:            return GS::EmptyUniString;
        }
    }
    const Script& script = scripts[row.index];
    const MarketplaceInstalls::InstalledScript* installed = GetInstalled (script);
    switch (column) {
        case NameColumn:
            return script.name;
        case StatusColumn: {
            const bool ticked = IsTicked (script);
            if (ticked && installed == nullptr) {
                return ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_TO_INSTALL);
            }
            if (!ticked && installed != nullptr) {
                return ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_TO_REMOVE);
            }
            if (installed == nullptr && IsNewScript (script)) {
                return ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_NEW);
            }
            if (installed == nullptr) {
                GS::UniString reason;
                return ManagerText (FitsThisArchicad (script, reason) ? ID_SCRIPT_MANAGER_STRINGS_STATUS_NOT_INSTALLED : ID_SCRIPT_MANAGER_STRINGS_STATUS_NOT_COMPATIBLE);
            }
            const ScriptVersion* update = GetUpdate (script);
            return update != nullptr ? GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_UPDATE), update->version.ToPrintf ())
                                     : ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_INSTALLED);
        }
        case SummaryColumn:
            return script.summary;
        case VersionColumn:
            return installed != nullptr ? installed->version : script.versions.front ().version;
        default:
            return GS::EmptyUniString;
    }
}

// By the clicked column, case ignored; the name decides between equal values. The tick box column sorts the ticked first.
void ScriptManager::SortRows ()
{
    const auto key = [this] (const Row& row, short column) -> GS::UniString {
        if (column == CheckColumn) {
            return (row.isCatalogue && IsTicked (scripts[row.index])) ? GS::UniString ("0") : GS::UniString ("1");
        }
        if (column == StarColumn) {
            return IsFavouriteRow (row) ? GS::UniString ("0") : GS::UniString ("1");
        }
        return ToLowerCased (GetRowText (row, column));
    };
    const short column = sortColumn;
    const bool ascending = sortAscending;
    std::stable_sort (rows.begin (), rows.end (), [&] (const Row& a, const Row& b) {
        const GS::UniString keyA = key (a, column);
        const GS::UniString keyB = key (b, column);
        if (keyA != keyB) {
            return ascending ? keyA < keyB : keyB < keyA;
        }
        return key (a, NameColumn) < key (b, NameColumn);
    });
}

void ScriptManager::RefreshAll ()
{
    RefreshTabTexts ();
    RefreshCreatorList ();
    RefreshCategoryList ();
    RefreshScriptList ();
}

void ScriptManager::RefreshTabTexts ()
{
    // The counts follow the search, as the list does; on All, the Fits this Archicad filter too.
    const GS::UniString search = ToLowerCased (searchEdit.GetText ());
    const bool onlyFitting = fitsCheckBox.IsChecked ();
    int allCount = 0;
    int installedCount = 0;
    int updatesCount = 0;
    for (const Script& script : scripts) {
        if (!MatchesSearch (script, search)) {
            continue;
        }
        const bool installed = GetInstalled (script) != nullptr;
        GS::UniString reason;
        if (installed || (script.inCatalogue && (!onlyFitting || FitsThisArchicad (script, reason)))) {
            ++allCount;
        }
        if (installed) {
            ++installedCount;
        }
        if (GetUpdate (script) != nullptr) {
            ++updatesCount;
        }
    }
    int builtInCount = 0;
    int customCount = 0;
    int favouritesCount = 0;
    for (size_t i = 0; i < scripts.size (); ++i) {
        Row row;
        row.index = i;
        if (MatchesSearch (scripts[i], search) && (IsFavouriteRow (row) || IsNewScript (scripts[i]))) {
            ++favouritesCount;
        }
    }
    for (const LocalScript& script : localScripts) {
        if (IsMarketplaceCopy (script) || !MatchesLocalSearch (script, search)) {
            continue;
        }
        ++allCount;
        Row row;
        row.isCatalogue = false;
        row.index = static_cast<size_t> (&script - &localScripts[0]);
        if (IsFavouriteRow (row)) {
            ++favouritesCount;
        }
        if (IsBuiltIn (script)) {
            ++builtInCount;
        } else {
            ++customCount;
        }
    }
    allTab.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_TAB), allCount));
    installedTab.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_INSTALLED_TAB), installedCount));
    builtInTab.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BUILT_IN_TAB), builtInCount));
    myScriptsTab.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_MY_SCRIPTS_TAB), customCount));
    favouritesTab.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_FAVOURITES_TAB), favouritesCount));
    updatesTab.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_UPDATES_TAB), updatesCount));
    // Updates is shown only when there is one; with none left, its tab goes and All is selected again.
    updatesTab.SetVisibility (updatesCount > 0 || updatesTab.IsSelected ());
    if (updatesCount == 0 && updatesTab.IsSelected ()) {
        allTab.Select ();
        updatesTab.SetVisibility (false);
    }
    fitsCheckBox.SetVisibility (GetCurrentTab () == Tab::All);
    catalogueTimeText.SetVisibility (!isNarrow);
}

void ScriptManager::RefreshCategoryList ()
{
    std::vector<Row> tabRows;
    for (const Row& row : GetRowsOfTabAndSearch ()) {
        if (selectedCreator.IsEmpty () || GetCreatorKey (row) == selectedCreator) {
            tabRows.push_back (row);
        }
    }
    const int allCount = static_cast<int> (tabRows.size ());
    categoryList.SetTabItemText (AllCategoriesItem, CategoryCountTab, GS::UniString::Printf ("%d", allCount));
    categoryPopUp.SetItemText (AllCategoriesItem, GS::UniString::Printf ("%T (%d)", ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES).ToPrintf (), allCount));
    for (short category = 0; category < CategoryCount; ++category) {
        int count = 0;
        for (const Row& row : tabRows) {
            if (GetRowCategory (row) == CategoryKeys[category]) {
                ++count;
            }
        }
        const short item = static_cast<short> (AllCategoriesItem + 1 + category);
        categoryList.SetTabItemText (item, CategoryCountTab, GS::UniString::Printf ("%d", count));
        categoryPopUp.SetItemText (item, GS::UniString::Printf ("%T (%d)", ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES + 1 + category).ToPrintf (), count));
    }
    categoryPopUp.SelectItem (categoryList.GetSelectedItem () > 0 ? categoryList.GetSelectedItem () : AllCategoriesItem);
}

void ScriptManager::SetupScriptListColumns ()
{
    scriptList.SetTabFieldCount (ColumnCount);
    scriptList.SetHeaderSynchronState (false);
    scriptList.SetHeaderItemCount (ColumnCount);
    LayoutScriptListColumns ();
}

// The tick box, Name, Status, Summary and Version. Name is wide enough for the longest name listed (about 7 pixels a
// character), at least 140 pixels and at most 40 % of the list; Summary takes what the others leave. The sorted
// column's header has an arrow.
void ScriptManager::LayoutScriptListColumns ()
{
    scriptList.SetHeaderItemText (CheckColumn, GS::EmptyUniString);
    scriptList.SetHeaderItemText (StarColumn, GS::EmptyUniString);
    scriptList.SetHeaderItemText (NameColumn, ManagerText (ID_SCRIPT_MANAGER_STRINGS_NAME_COLUMN));
    scriptList.SetHeaderItemText (StatusColumn, ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_COLUMN));
    scriptList.SetHeaderItemText (SummaryColumn, ManagerText (ID_SCRIPT_MANAGER_STRINGS_SUMMARY_COLUMN));
    scriptList.SetHeaderItemText (VersionColumn, ManagerText (ID_SCRIPT_MANAGER_STRINGS_VERSION_COLUMN));

    const short width = scriptList.GetItemWidth ();
    constexpr short checkWidth = 24;
    constexpr short starWidth = 22;
    constexpr short statusWidth = 120;
    constexpr short versionWidth = 58;
    UIndex longestName = 0;
    for (const Row& row : rows) {
        const UIndex length = GetRowText (row, NameColumn).GetLength ();
        longestName = length > longestName ? length : longestName;
    }
    const Int32 wanted = static_cast<Int32> (longestName) * 7 + 16;
    Int32 maxWidth = static_cast<Int32> (width) * 40 / 100;
    if (maxWidth < 140) {
        maxWidth = 140;
    }
    const short nameWidth = static_cast<short> (wanted < 140 ? 140 : (wanted > maxWidth ? maxWidth : wanted));

    const short nameStart = checkWidth + starWidth;
    const short statusStart = static_cast<short> (nameStart + nameWidth);
    const short summaryStart = static_cast<short> (statusStart + statusWidth);
    short versionStart = static_cast<short> (width - versionWidth);
    if (versionStart < summaryStart) {
        versionStart = summaryStart;
    }
    scriptList.SetTabFieldProperties (CheckColumn, 0, checkWidth, DG::ListBox::Center, DG::ListBox::NoTruncate, false);
    scriptList.SetTabFieldProperties (StarColumn, checkWidth, nameStart, DG::ListBox::Center, DG::ListBox::NoTruncate, false);
    scriptList.SetTabFieldProperties (NameColumn, nameStart, statusStart, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
    scriptList.SetTabFieldProperties (StatusColumn, statusStart, summaryStart, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
    scriptList.SetTabFieldProperties (SummaryColumn, summaryStart, versionStart, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
    scriptList.SetTabFieldProperties (VersionColumn, versionStart, width, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
    scriptList.SetHeaderItemSize (CheckColumn, checkWidth);
    scriptList.SetHeaderItemSize (StarColumn, starWidth);
    scriptList.SetHeaderItemSize (NameColumn, nameWidth);
    scriptList.SetHeaderItemSize (StatusColumn, statusWidth);
    scriptList.SetHeaderItemSize (SummaryColumn, static_cast<short> (versionStart - summaryStart));
    scriptList.SetHeaderItemSize (VersionColumn, static_cast<short> (width - versionStart));
    for (short column = CheckColumn; column <= ColumnCount; ++column) {
        scriptList.SetHeaderItemArrowType (column, column != sortColumn ? DG::ListBox::NoArrow : (sortAscending ? DG::ListBox::Up : DG::ListBox::Down));
    }
}

// The rows of the tab, search and category, sorted. The selected script stays selected when it is still listed
// (selectedSlug or selectedLocalLocation, as the rows may point into lists that were replaced since).
void ScriptManager::RefreshScriptList ()
{
    const GS::UniString category = GetSelectedCategory ();
    rows.clear ();
    for (const Row& row : GetRowsOfTabAndSearch ()) {
        if ((category.IsEmpty () || GetRowCategory (row) == category) && (selectedCreator.IsEmpty () || GetCreatorKey (row) == selectedCreator)) {
            rows.push_back (row);
        }
    }
    SortRows ();
    LayoutScriptListColumns ();

    const Gfx::Color grey (128, 128, 128);
    short itemToSelect = 0;
    scriptList.DisableDraw ();
    if (scriptList.GetItemCount () > 0) {
        scriptList.DeleteItem (DG::ListBox::AllItems);
    }
    for (size_t index = 0; index < rows.size (); ++index) {
        const Row& row = rows[index];
        const short item = static_cast<short> (index + 1);
        scriptList.AppendItem ();
        for (short column = NameColumn; column <= ColumnCount; ++column) {
            scriptList.SetTabItemText (item, column, GetRowText (row, column));
        }
        scriptList.SetTabItemText (item, StarColumn, GS::UniString (IsFavouriteRow (row) ? StarFilled : StarEmpty, CC_UTF8));
        if (row.isCatalogue) {
            const Script& script = scripts[row.index];
            const bool canTick = CanTick (script);
            const bool ticked = IsTicked (script);
            // The tick box as a ballot box character: DG's own list check icons do not show in this list.
            scriptList.SetTabItemText (item, CheckColumn, GS::UniString (ticked ? BallotBoxChecked : BallotBox, CC_UTF8));
            // A staged change in bold; a script that cannot be installed here greyed out.
            if (ticked != (GetInstalled (script) != nullptr)) {
                scriptList.SetTabItemFontStyle (item, StatusColumn, DG::Font::Bold);
            }
            if (!canTick) {
                for (short column = CheckColumn; column <= ColumnCount; ++column) {
                    scriptList.SetTabItemColor (item, column, grey);
                }
            }
            if (script.slug == selectedSlug) {
                itemToSelect = item;
            }
        } else if (!selectedLocalLocation.IsEmpty () && localScripts[static_cast<UIndex> (row.index)].fileLocation == selectedLocalLocation) {
            itemToSelect = item;
        }
    }
    if (itemToSelect == 0 && !rows.empty ()) {
        itemToSelect = 1;
    }
    if (itemToSelect > 0) {
        scriptList.SelectItem (itemToSelect);
    }
    scriptList.EnableDraw ();
    scriptList.Redraw ();

    RefreshDetails ();
}

const ScriptManager::Row* ScriptManager::GetSelectedRow () const
{
    const short item = scriptList.GetSelectedItem ();
    if (item < 1 || static_cast<size_t> (item) > rows.size ()) {
        return nullptr;
    }
    const Row& row = rows[static_cast<size_t> (item - 1)];
    if (row.isCatalogue ? row.index >= scripts.size () : row.index >= localScripts.GetSize ()) {
        return nullptr;
    }
    return &row;
}

const ScriptManager::Script* ScriptManager::GetSelectedScript () const
{
    const Row* row = GetSelectedRow ();
    return (row != nullptr && row->isCatalogue) ? &scripts[row->index] : nullptr;
}

const LocalScript* ScriptManager::GetLocalScriptOfRow (short item) const
{
    if (item < 1 || static_cast<size_t> (item) > rows.size ()) {
        return nullptr;
    }
    const Row& row = rows[static_cast<size_t> (item - 1)];
    if (row.localIndex < 0 || static_cast<UIndex> (row.localIndex) >= localScripts.GetSize ()) {
        return nullptr;
    }
    return &localScripts[static_cast<UIndex> (row.localIndex)];
}

const LocalScript* ScriptManager::GetSelectedLocalScript () const
{
    return GetLocalScriptOfRow (scriptList.GetSelectedItem ());
}

void ScriptManager::RefreshDetails ()
{
    const Row* row = GetSelectedRow ();
    // Follow, for a script whose creator is known.
    const GS::UniString creatorKey = row != nullptr ? GetCreatorKey (*row) : GS::UniString ();
    followCheckBox.SetVisibility (!creatorKey.IsEmpty ());
    followCheckBox.SetState (IsFollowing (creatorKey));
    DG::Item* const detailItems[] = {
        &nameText, &bylineText, &summaryText, &changesLabel, &changesValue, &archicadLabel, &archicadValue,
        &tapirLabel, &tapirValue, &licenceLabel, &licenceValue, &whatIsNewTitle, &changelogText, &enabledCheckBox
    };
    if (row == nullptr) {
        for (DG::Item* item : detailItems) {
            item->SetVisibility (false);
        }
        readmeBrowser.SetVisibility (false);
        shownReadmeFolder = GS::EmptyUniString;
    } else if (row->isCatalogue) {
        RefreshCatalogueDetails (scripts[row->index]);
    } else {
        RefreshLocalDetails (localScripts[static_cast<UIndex> (row->index)]);
    }
    RefreshActions ();
    LayoutDetailsColumn ();
    ApplyNarrowVisibility ();
}

void ScriptManager::ApplyNarrowVisibility ()
{
    if (!isNarrow) {
        return;
    }
    for (DG::Item* item : { static_cast<DG::Item*> (&archicadLabel), static_cast<DG::Item*> (&archicadValue), static_cast<DG::Item*> (&tapirLabel),
                            static_cast<DG::Item*> (&tapirValue), static_cast<DG::Item*> (&licenceLabel), static_cast<DG::Item*> (&licenceValue),
                            static_cast<DG::Item*> (&whatIsNewTitle), static_cast<DG::Item*> (&changelogText), static_cast<DG::Item*> (&catalogueTimeText) }) {
        item->SetVisibility (false);
    }
}

void ScriptManager::RefreshCatalogueDetails (const Script& script)
{
    for (DG::Item* item : { static_cast<DG::Item*> (&nameText), static_cast<DG::Item*> (&bylineText), static_cast<DG::Item*> (&summaryText),
                            static_cast<DG::Item*> (&archicadLabel), static_cast<DG::Item*> (&archicadValue), static_cast<DG::Item*> (&tapirLabel),
                            static_cast<DG::Item*> (&tapirValue), static_cast<DG::Item*> (&licenceLabel), static_cast<DG::Item*> (&licenceValue),
                            static_cast<DG::Item*> (&whatIsNewTitle), static_cast<DG::Item*> (&changelogText) }) {
        item->SetVisibility (true);
    }
    licenceLabel.SetText (licenceLabelText);
    RefreshReadme (&script);
    selectedSlug = script.slug;
    // Shown once: a followed creator's new script is not new any more after it has been selected.
    if (IsNewScript (script) && GetPaletteState () != nullptr) {
        GetPaletteState ()->AddKnownScript (script.slug);
        TapirPalette::Instance ().SavePaletteState ();
    }
    selectedLocalLocation = IO::Location ();

    const MarketplaceInstalls::InstalledScript* installed = GetInstalled (script);
    const ScriptVersion& newest = script.versions.front ();
    nameText.SetText (script.name);
    if (!script.inCatalogue) {
        bylineText.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BYLINE_NOT_IN_CATALOGUE),
            installed != nullptr ? installed->version.ToPrintf () : newest.version.ToPrintf ()));
    } else if (installed != nullptr && installed->version == newest.version) {
        // "by <author> - 1.1.0 installed (latest)" rather than the same version twice.
        bylineText.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BYLINE_LATEST),
            script.authorName.ToPrintf (), installed->version.ToPrintf ()));
    } else if (installed != nullptr) {
        bylineText.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BYLINE_INSTALLED),
            script.authorName.ToPrintf (), installed->version.ToPrintf (), newest.version.ToPrintf ()));
    } else {
        bylineText.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BYLINE),
            script.authorName.ToPrintf (), newest.version.ToPrintf ()));
    }
    summaryText.SetText (script.summary);

    // Enabled, for an installed script.
    enabledCheckBox.SetVisibility (installed != nullptr);
    if (installed != nullptr) {
        enabledCheckBox.SetState (installed->enabled);
    }

    // What it changes: the badge of the entry script's header; the row is left out when the header has none.
    const GS::UniString badge = GetChangesBadge (script.changes);
    changesLabel.SetVisibility (!badge.IsEmpty ());
    changesValue.SetVisibility (!badge.IsEmpty ());
    changesValue.SetText (badge);

    archicadValue.SetText (JoinArchicadVersions (newest.archicadVersions));
    tapirValue.SetText (newest.minTapirVersion.IsEmpty () ? GS::EmptyUniString :
        GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_OR_NEWER), newest.minTapirVersion.ToPrintf ()));
    licenceValue.SetText (script.license);

    // For a script not installed, what is new in the newest version. For an installed one, the change log of each
    // version newer than the installed one, newest first (the catalogue lists the versions newest first), or the
    // installed version's own when there is none newer.
    GS::UniString changelog = newest.changelog;
    if (installed != nullptr) {
        size_t installedIndex = script.versions.size ();
        for (size_t i = 0; i < script.versions.size (); ++i) {
            if (script.versions[i].version == installed->version) {
                installedIndex = i;
                break;
            }
        }
        if (installedIndex > 0 && installedIndex < script.versions.size ()) {
            changelog = GS::EmptyUniString;
            for (size_t i = 0; i < installedIndex; ++i) {
                if (!changelog.IsEmpty ()) {
                    changelog += "\n";
                }
                changelog += GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_CHANGELOG_LINE),
                    script.versions[i].version.ToPrintf (), script.versions[i].changelog.ToPrintf ());
            }
        }
    }
    whatIsNewTitle.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_WHAT_IS_NEW), newest.version.ToPrintf ()));
    changelogText.SetText (changelog);
}

// The action bar, for the selected row: Apply and Discard when tick boxes changed; Run, Stop, Details and the fix
// button for a script the palette lists; Open folder for a script on this computer or on GitHub; Update for an
// installed script with an update, Update all when any has one.
void ScriptManager::RefreshActions ()
{
    const Row* row = GetSelectedRow ();
    const Script* script = GetSelectedScript ();

    applyButton.SetText (pendingChanges.empty () ? ManagerText (ID_SCRIPT_MANAGER_STRINGS_APPLY_BUTTON)
                                                 : GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_APPLY_COUNT), static_cast<int> (pendingChanges.size ())));
    applyButton.SetStatus (!pendingChanges.empty ());
    discardButton.SetStatus (!pendingChanges.empty ());

    bool canOpenFolder = false;
    if (row != nullptr) {
        canOpenFolder = !row->isCatalogue || GetInstalled (*script) != nullptr;
    }
    openFolderButton.SetStatus (canOpenFolder);

    updateButton.SetStatus (script != nullptr && GetUpdate (*script) != nullptr);
    bool anyUpdate = false;
    for (const Script& other : scripts) {
        if (GetUpdate (other) != nullptr) {
            anyUpdate = true;
            break;
        }
    }
    updateAllButton.SetStatus (anyUpdate);

    for (DG::Item* item : { static_cast<DG::Item*> (&applyButton), static_cast<DG::Item*> (&discardButton), static_cast<DG::Item*> (&runButton),
                            static_cast<DG::Item*> (&stopButton), static_cast<DG::Item*> (&openFolderButton), static_cast<DG::Item*> (&updateButton),
                            static_cast<DG::Item*> (&updateAllButton), static_cast<DG::Item*> (&addScriptButton), static_cast<DG::Item*> (&scriptsFolderButton) }) {
        item->SetVisibility (true);
    }
    ShowRunResult ();
}

void ScriptManager::RefreshReadme (const Script* script)
{
    // The README and the screenshots at the commit of the newest version: the catalogue's screenshots are the ones
    // of that commit, the newest of the script's folder (see tools/generate_catalogue.py).
    const GS::UniString folder = (script != nullptr && script->inCatalogue) ? GetVersionWebFolder (script->versions.front ()) : GS::EmptyUniString;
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

    if (version.url.IsEmpty () || version.sha256.IsEmpty ()) {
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

    // Asked once per author, before their first script is installed.
    const GS::UniString authorKey = AuthorKey (script);
    if (!installs.IsAuthorAllowed (authorKey)) {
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

    // Everything is downloaded and checked before anything is written.
    std::vector<char> code;
    GS::UniString error;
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

    // The helpers of the built-in scripts, from main, when the script imports them.
    std::vector<std::pair<IO::RelativeLocation, std::vector<char>>> helpers;
    if (ImportsHelpers (code)) {
        for (const auto& helper : HelperFiles) {
            const GS::UniString relativePath = GS::UniString (helper[0]) + "/" + helper[1];
            std::vector<char> content;
            if (!DownloadBytes (GS::UniString (HelpersBaseUrl) + relativePath, content, error, true)) {
                ShowInstallError (script, isUpdate, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_DOWNLOAD_FAILED), relativePath.ToPrintf (), error.ToPrintf ()));
                return false;
            }
            IO::RelativeLocation relativeLocation;
            relativeLocation.Append (IO::Name (helper[0]));
            relativeLocation.Append (IO::Name (helper[1]));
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
    if (existing != nullptr) {
        *existing = installed;
    } else {
        installs.scripts.push_back (installed);
    }
    if (!installs.IsAuthorAllowed (authorKey)) {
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

    // An update: the old version's folder goes only now that the new one is written and listed, and a shortcut slot
    // that pointed at the old version points at the new one (Enabled was kept above).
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

bool ScriptManager::UpdateAll ()
{
    // Every installed script with an update. Copies: each update re-reads installed.json and rebuilds the list the
    // rows point into.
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

bool ScriptManager::Remove (const Script& script, bool ask)
{
    const MarketplaceInstalls::InstalledScript* installed = GetInstalled (script);
    if (installed == nullptr) {
        return false;
    }
    const IO::Location scriptFolder = MarketplaceInstalls::GetScriptFolder (script.slug);
    const short response = !ask ? DG_OK : DGAlert (DG_WARNING, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALERT_TITLE),
        GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REMOVE_QUESTION), script.name.ToPrintf ()),
        GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REMOVE_DETAILS), LocationText (scriptFolder).ToPrintf ()),
        ManagerText (ID_SCRIPT_MANAGER_STRINGS_REMOVE),
        ManagerText (ID_SCRIPT_MANAGER_STRINGS_CANCEL));
    if (response != DG_OK) {
        return false;
    }

    // The script leaves installed.json first, so it is never listed without its files.
    installs = MarketplaceInstalls::Load ();
    std::vector<MarketplaceInstalls::InstalledScript> kept;
    for (const MarketplaceInstalls::InstalledScript& other : installs.scripts) {
        if (other.slug != script.slug) {
            kept.push_back (other);
        }
    }
    installs.scripts = std::move (kept);
    if (!MarketplaceInstalls::Save (installs)) {
        DGAlert (DG_ERROR, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALERT_TITLE),
            GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REMOVE_FAILED), script.name.ToPrintf ()),
            GS::EmptyUniString, ManagerText (ID_SCRIPT_MANAGER_STRINGS_OK));
        LoadInstalls ();
        return false;
    }
    // A shortcut slot pointing at the script would run nothing any more.
    ReplaceShortcutSlotsIn (scriptFolder, IO::Location ());
    IO::fileSystem.Delete (scriptFolder);
    ACAPI_WriteReport (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REMOVED_REPORT), false, script.name.ToPrintf ());
    return true;
}

// ---- The scripts of the Tapir Palette ----

void ScriptManager::LoadLocalScripts ()
{
    localScripts = localActions.getScripts ();
}

void ScriptManager::LocalScriptsChanged ()
{
    if (!IsVisible ()) {
        return;   // Show loads them again
    }
    LoadLocalScripts ();
    RefreshAll ();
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

// What a palette script does, in the browser control that shows a marketplace script's README.
void ScriptManager::RefreshLocalDetails (const LocalScript& script)
{
    summaryText.SetVisibility (false);
    enabledCheckBox.SetVisibility (false);
    for (DG::Item* item : { static_cast<DG::Item*> (&nameText), static_cast<DG::Item*> (&bylineText), static_cast<DG::Item*> (&licenceLabel),
                            static_cast<DG::Item*> (&licenceValue), static_cast<DG::Item*> (&whatIsNewTitle), static_cast<DG::Item*> (&changelogText) }) {
        item->SetVisibility (true);
    }
    selectedLocalLocation = script.fileLocation;
    selectedSlug = GS::EmptyUniString;

    nameText.SetText (script.name);
    GS::UniString byline;
    if (!script.info.author.IsEmpty ()) {
        byline = GS::UniString::Printf (LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_BY_AUTHOR), script.info.author.ToPrintf ());
    }
    if (!script.info.version.IsEmpty ()) {
        if (!byline.IsEmpty ()) {
            byline += ", ";
        }
        byline += GS::UniString::Printf (LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_VERSION), script.info.version.ToPrintf ());
    }
    bylineText.SetText (byline);

    // What it changes, and the Archicad and Tapir versions it names; a row without a value is left out.
    const GS::UniString badge = GetChangesBadge (script.info.changes);
    changesLabel.SetVisibility (!badge.IsEmpty ());
    changesValue.SetVisibility (!badge.IsEmpty ());
    changesValue.SetText (badge);
    const bool hasArchicad = !script.info.archicadVersions.IsEmpty ();
    archicadLabel.SetVisibility (hasArchicad);
    archicadValue.SetVisibility (hasArchicad);
    archicadValue.SetText (JoinArchicadVersions (script.info.archicadVersions));
    const bool hasTapir = !script.info.minTapirVersion.IsEmpty ();
    tapirLabel.SetVisibility (hasTapir);
    tapirValue.SetVisibility (hasTapir);
    tapirValue.SetText (hasTapir ? GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_OR_NEWER), script.info.minTapirVersion.ToPrintf ()) : GS::EmptyUniString);

    // Where it comes from, and its file.
    licenceLabel.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SOURCE_LABEL));
    licenceValue.SetText (script.source);
    whatIsNewTitle.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILE_LABEL));
    changelogText.SetText (script.fileName);

    // The description, whole.
    GS::UniString filePath;
    script.fileLocation.ToPath (&filePath);
    const GS::UniString pageKey = "local:" + filePath;
    readmeBrowser.SetVisibility (!script.info.summary.IsEmpty ());
    if (pageKey != shownReadmeFolder) {
        shownReadmeFolder = pageKey;
        readmeBrowser.LoadHTML (GS::UniString (
            "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><style>"
            "html,body{margin:0;padding:0;background:#fff;color:#263238;}"
            "body{font:12px -apple-system,'Segoe UI',Helvetica,Arial,sans-serif;padding:6px;}"
            "p{margin:0;white-space:pre-wrap;word-wrap:break-word;}"
            "</style></head><body><p>") + HtmlEscaped (script.info.summary) + GS::UniString ("</p></body></html>"));
    }
}

// The Run and Stop buttons and the result of the selected script's last run, wherever it was started. Run works for
// every script the Tapir Palette lists: the palette's own and the enabled installed marketplace scripts.
void ScriptManager::ShowRunResult ()
{
    const LocalScript* script = GetSelectedLocalScript ();
    const bool isRunning = script != nullptr && localActions.isRunning (script->fileLocation);

    runButton.SetStatus (script != nullptr && !isRunning);
    stopButton.SetStatus (isRunning);

    ScriptRunResults::Display display;
    if (script != nullptr) {
        display = ScriptRunResults::Instance ().Describe (script->fileLocation, isRunning);
    }
    resultText.SetVisibility (script != nullptr);
    resultText.SetText (display.text);
    if (display.fixTextIndex != 0) {
        fixButton.SetText (LocalScriptText (display.fixTextIndex));
    }
    outputButton.SetVisibility (true);
    outputButton.SetStatus (display.showOutputButton);
    fixButton.SetVisibility (display.fixTextIndex != 0);
}

// Run, Stop, Details, the fix button, Add script and Scripts folder. True when the button was one of them.
bool ScriptManager::HandleLocalButton (const DG::ButtonClickEvent& ev)
{
    if (ev.GetSource () == &addScriptButton) {
        localActions.addScriptWithDialog ();   // refills the palette's list, and with it this one
        return true;
    }
    if (ev.GetSource () == &scriptsFolderButton) {
        localActions.openScriptsFolder ();
        return true;
    }
    const bool isRunButton = ev.GetSource () == &runButton;
    const bool isStopButton = ev.GetSource () == &stopButton;
    const bool isOutputButton = ev.GetSource () == &outputButton;
    const bool isFixButton = ev.GetSource () == &fixButton;
    if (!isRunButton && !isStopButton && !isOutputButton && !isFixButton) {
        return false;
    }

    const LocalScript* script = GetSelectedLocalScript ();
    if (script == nullptr) {
        return true;
    }
    // A copy: running or stopping the script changes the results.
    // run and stop do nothing when the script already runs or does not run.
    const IO::Location fileLocation = script->fileLocation;

    if (isRunButton) {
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

// Open folder: the folder of a script on this computer, or its page on GitHub for a repository's script.
void ScriptManager::OpenSelectedFolder ()
{
    const Row* row = GetSelectedRow ();
    if (row == nullptr) {
        return;
    }
    if (!row->isCatalogue) {
        const LocalScript& script = localScripts[static_cast<UIndex> (row->index)];
        if (script.webUrl.IsEmpty ()) {
            localActions.showInFolder (script.fileLocation);
        } else {
            localActions.openWebpage (script.webUrl);
        }
        return;
    }
    const Script& script = scripts[row->index];
    const MarketplaceInstalls::InstalledScript* installed = GetInstalled (script);
    if (installed == nullptr) {
        return;
    }
    IO::Location entryLocation = MarketplaceInstalls::GetVersionFolder (script.slug, installed->version);
    entryLocation.AppendToLocal (IO::Name (installed->entry));
    localActions.showInFolder (entryLocation);
}

void ScriptManager::ListBoxContextMenuRequested (const DG::ListBoxContextMenuEvent& ev, bool* processed)
{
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
    scriptList.SelectItem (row);
    RefreshDetails ();

    // A copy: a command may refill the list (Remove) and with it the scripts.
    const LocalScript clickedScript = *script;
    ShowLocalContextMenu (clickedScript);
    if (processed != nullptr) {
        *processed = true;
    }
}

// Run (Stop while it runs), Assign Shortcut, Edit and Show in Folder for a local file or Open on GitHub for a
// repository's script, and Remove for a script the user added.
void ScriptManager::ShowLocalContextMenu (const LocalScript& script)
{
    const bool isRunning = localActions.isRunning (script.fileLocation);
    const bool isLocalFile = script.webUrl.IsEmpty ();

    DG::Menu menu ("-");
    DG::CommandTable commandTable;
    const auto addCommandWithText = [&menu, &commandTable] (ULong commandId, const GS::UniString& text) {
        const DG::Command command (commandId, TapirDeveloperId, TapirLocalId);
        commandTable.Add (command, new DG::CommandDescriptor (command, text));
        menu.AddMenuItem (DG::MenuSimpleItem (command));
    };
    const auto addCommand = [&addCommandWithText] (ULong commandId, Int32 textIndex) {
        addCommandWithText (commandId, LocalScriptText (textIndex));
    };
    if (isRunning) {
        addCommand (StopCommand, ID_LOCAL_SCRIPT_STRINGS_MENU_STOP);
    } else {
        addCommand (RunCommand, ID_LOCAL_SCRIPT_STRINGS_MENU_RUN);
    }
    // The key the script's shortcut slot has in Work Environment (Archicad 29 and later), e.g. "Assign Shortcut... (Ctrl+Alt+H)".
    const GS::UniString shortcutKeys = localActions.shortcutKeys ? localActions.shortcutKeys (script.fileLocation) : GS::UniString ();
    if (shortcutKeys.IsEmpty ()) {
        addCommand (AssignShortcutCommand, ID_LOCAL_SCRIPT_STRINGS_MENU_ASSIGN_SHORTCUT);
    } else {
        addCommandWithText (AssignShortcutCommand, GS::UniString::Printf (LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_MENU_ASSIGN_SHORTCUT_KEY), shortcutKeys.ToPrintf ()));
    }
    menu.AddMenuItem (DG::MenuSeparatorItem ());
    if (isLocalFile) {
        addCommand (EditCommand, ID_LOCAL_SCRIPT_STRINGS_MENU_EDIT);
        addCommand (ShowInFolderCommand, ID_LOCAL_SCRIPT_STRINGS_MENU_SHOW_IN_FOLDER);
    } else {
        addCommand (OpenOnGitHubCommand, ID_LOCAL_SCRIPT_STRINGS_MENU_OPEN_ON_GITHUB);
    }
    if (script.isAdded) {
        menu.AddMenuItem (DG::MenuSeparatorItem ());
        addCommand (RemoveCommand, ID_LOCAL_SCRIPT_STRINGS_MENU_REMOVE);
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

    switch (chosenCommand) {
        case RunCommand:
            localActions.run (script.fileLocation);
            break;
        case StopCommand:
            localActions.stop (script.fileLocation);
            break;
        case AssignShortcutCommand:
            localActions.openShortcuts ();
            break;
        case EditCommand:
            localActions.editFile (script.fileLocation);
            break;
        case ShowInFolderCommand:
            localActions.showInFolder (script.fileLocation);
            break;
        case OpenOnGitHubCommand:
            localActions.openWebpage (script.webUrl);
            break;
        case RemoveCommand:
            localActions.remove (script.fileLocation);   // refills the palette's list, and with it this one
            break;
        default:
            break;
    }
    ShowRunResult ();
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

// Copy when .py files are dragged over the list, else Reject.
DG::DragDrop::Effect ScriptManager::GetDropEffect (const DG::ListBoxDropTargetEvent& ev) const
{
    return !GetDroppedScripts (ev).IsEmpty () ? DG::DragDrop::Effect::Copy : DG::DragDrop::Effect::Reject;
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
    const bool accepted = !files.IsEmpty ();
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

// Wide: the categories on the left, the list in the middle and the details on the right, the action bar under them
// and the window's own buttons at the bottom; the list and the README follow the window's size. Narrow: one column, so
// that the window can be docked in a side panel: the search and the tabs on top, the categories as a dropdown, the
// list, the details, then the action bar and the buttons in rows under them.
void ScriptManager::LayoutItems ()
{
    const short width = GetClientWidth ();
    const short height = GetClientHeight ();
    const bool wasNarrow = isNarrow;
    isNarrow = width < NarrowWidth;

    const auto place = [] (DG::Item& item, short x, short y, short w, short h) {
        item.SetPosition (x, y);
        item.SetSize (w, h);
    };

    // Not between BeginMoveResizeItems and EndMoveResizeItems: moves there are applied twice
    if (!isNarrow) {
        place (searchEdit, 10, 10, 220, 22);
        place (allTab, 240, 12, 82, 18);
        place (installedTab, 324, 12, 108, 18);
        place (builtInTab, 434, 12, 98, 18);
        place (myScriptsTab, 534, 12, 112, 18);
        place (favouritesTab, 648, 12, 112, 18);
        place (updatesTab, 762, 12, 100, 18);
        {
            // "Catalogue checked today 12:34 (offline)": right of the Updates tab, up to Refresh.
            constexpr short tabsEnd = 872;
            const short timeEnd = static_cast<short> (width - 116);
            const short timeWidth = static_cast<short> (timeEnd - tabsEnd < 240 ? timeEnd - tabsEnd : 240);
            place (catalogueTimeText, static_cast<short> (timeEnd - timeWidth), 12, timeWidth > 0 ? timeWidth : 0, 18);
        }
        place (refreshButton, static_cast<short> (width - 110), 9, 100, 24);

        // The action bar and the bottom row.
        const short actionY = static_cast<short> (height - 74);
        const short bottomY = static_cast<short> (height - 40);
        place (applyButton, 10, actionY, 140, 24);
        place (discardButton, 154, actionY, 80, 24);
        place (runButton, 250, actionY, 64, 24);
        place (stopButton, 318, actionY, 64, 24);
        place (outputButton, 386, actionY, 70, 24);
        place (openFolderButton, 460, actionY, 100, 24);
        place (updateButton, 576, actionY, 90, 24);
        place (updateAllButton, 670, actionY, 100, 24);
        place (shareButton, 10, bottomY, 140, 24);
        place (scriptsPageButton, 160, bottomY, 200, 24);
        place (addScriptButton, static_cast<short> (width - 368), bottomY, 120, 24);
        place (scriptsFolderButton, static_cast<short> (width - 244), bottomY, 130, 24);
        place (closeButton, static_cast<short> (width - 110), bottomY, 100, 24);

        // The details take 45 % of what the categories leave (290 to 460 pixels), the list the rest, so that the
        // summary and what is new are not cut off.
        short detailsWidth = static_cast<short> ((width - 230) * 45 / 100);
        if (detailsWidth < 290) {
            detailsWidth = 290;
        } else if (detailsWidth > 460) {
            detailsWidth = 460;
        }
        const short x = static_cast<short> (width - 10 - detailsWidth);
        const short valueX = static_cast<short> (x + 105);
        const short valueWidth = static_cast<short> (detailsWidth - 105);
        const short contentBottom = static_cast<short> (actionY - 10);
        place (fitsCheckBox, 220, 44, static_cast<short> (x - 230), 18);
        place (scriptList, 220, 66, static_cast<short> (x - 230), static_cast<short> (contentBottom - 66));
        place (nameText, x, 44, detailsWidth, 20);
        place (bylineText, x, 66, static_cast<short> (detailsWidth - 84), 32);
        place (followCheckBox, static_cast<short> (x + detailsWidth - 80), 66, 80, 18);
        place (summaryText, x, 100, detailsWidth, 48);
        place (changesLabel, x, 152, 100, 18);
        place (changesValue, valueX, 152, valueWidth, 18);
        place (archicadLabel, x, 172, 100, 18);
        place (archicadValue, valueX, 172, valueWidth, 18);
        place (tapirLabel, x, 192, 100, 18);
        place (tapirValue, valueX, 192, valueWidth, 18);
        place (licenceLabel, x, 212, 100, 18);
        place (licenceValue, valueX, 212, valueWidth, 18);
        place (whatIsNewTitle, x, 238, detailsWidth, 18);
        // What is new and the README are placed by LayoutDetailsColumn, as what is new takes the lines its text needs;
        // the README reaches down to the bottom of the categories. Enabled, how the last run ended and the button that
        // fixes it go in the action bar, right of Update all, under the details when there is room.
        detailsX = x;
        detailsWidthNow = detailsWidth;
        readmeBottom = contentBottom;
        LayoutDetailsColumn ();
        const short barRight = static_cast<short> (x > 790 ? x : 790);
        place (enabledCheckBox, barRight, static_cast<short> (actionY + 3), 180, 18);
        short resultWidth = static_cast<short> (width - 10 - 140 - (barRight + 186));
        if (resultWidth < 0) {
            resultWidth = 0;
        }
        place (resultText, static_cast<short> (barRight + 186), static_cast<short> (actionY + 2), resultWidth, 20);
        place (fixButton, static_cast<short> (width - 10 - 134), actionY, 134, 24);
    } else {
        constexpr short margin = 8;
        const short contentWidth = static_cast<short> (width - 2 * margin);
        place (searchEdit, margin, margin, contentWidth, 22);
        // The tabs in two rows of three
        const short tabWidth = static_cast<short> (contentWidth / 3);
        place (allTab, margin, 34, tabWidth, 18);
        place (installedTab, static_cast<short> (margin + tabWidth), 34, tabWidth, 18);
        place (builtInTab, static_cast<short> (margin + 2 * tabWidth), 34, tabWidth, 18);
        place (myScriptsTab, margin, 54, tabWidth, 18);
        place (favouritesTab, static_cast<short> (margin + tabWidth), 54, tabWidth, 18);
        place (updatesTab, static_cast<short> (margin + 2 * tabWidth), 54, tabWidth, 18);
        // Refresh beside the categories, the creators under them (see LayoutFilters)
        place (refreshButton, static_cast<short> (width - margin - 110), 77, 110, 24);

        // From the bottom: Share and Close; Add script, Scripts folder and Open folder; Apply, Discard, Run, Stop and
        // Details; Update and Update all; how the last run ended; Enabled; Fits this Archicad.
        const short rowClose = static_cast<short> (height - 34);
        const short rowFiles = static_cast<short> (height - 62);
        const short rowActions = static_cast<short> (height - 90);
        const short rowUpdates = static_cast<short> (height - 118);
        const short rowResult = static_cast<short> (height - 144);
        const short rowCheck = static_cast<short> (height - 166);
        const short rowFits = static_cast<short> (height - 188);
        const short bottomTop = static_cast<short> (rowFits - 4);
        constexpr short listTop = 132;
        constexpr short detailsHeader = 94;   // name, author line, summary and what it changes
        short listHeight = static_cast<short> ((bottomTop - listTop - detailsHeader - 6) * 55 / 100);
        if (listHeight < 70) {
            listHeight = 70;
        }
        place (scriptList, margin, listTop, contentWidth, listHeight);
        const short detailsTop = static_cast<short> (listTop + listHeight + 6);
        place (nameText, margin, detailsTop, contentWidth, 20);
        place (bylineText, margin, static_cast<short> (detailsTop + 20), static_cast<short> (contentWidth - 84), 16);
        place (followCheckBox, static_cast<short> (width - margin - 80), static_cast<short> (detailsTop + 20), 80, 18);
        place (summaryText, margin, static_cast<short> (detailsTop + 38), contentWidth, 32);
        place (changesLabel, margin, static_cast<short> (detailsTop + 72), 100, 18);
        place (changesValue, static_cast<short> (margin + 105), static_cast<short> (detailsTop + 72), static_cast<short> (contentWidth - 105), 18);
        const short browserTop = static_cast<short> (detailsTop + detailsHeader);
        short browserHeight = static_cast<short> (bottomTop - browserTop);
        if (browserHeight < 40) {
            browserHeight = 40;
        }
        place (readmeBrowser, margin, browserTop, contentWidth, browserHeight);

        place (enabledCheckBox, margin, rowCheck, contentWidth, 18);
        place (fitsCheckBox, margin, rowFits, contentWidth, 18);
        place (resultText, margin, rowResult, static_cast<short> (contentWidth - 138), 20);
        place (fixButton, static_cast<short> (width - margin - 130), static_cast<short> (rowResult - 2), 130, 24);
        place (updateButton, margin, rowUpdates, 90, 24);
        place (updateAllButton, static_cast<short> (margin + 94), rowUpdates, 100, 24);
        place (applyButton, margin, rowActions, 110, 24);
        place (discardButton, static_cast<short> (margin + 114), rowActions, 64, 24);
        place (runButton, static_cast<short> (margin + 182), rowActions, 48, 24);
        place (stopButton, static_cast<short> (margin + 234), rowActions, 48, 24);
        place (outputButton, static_cast<short> (margin + 286), rowActions, 58, 24);
        place (addScriptButton, margin, rowFiles, 110, 24);
        place (scriptsFolderButton, static_cast<short> (margin + 114), rowFiles, 110, 24);
        place (openFolderButton, static_cast<short> (margin + 228), rowFiles, 100, 24);
        place (shareButton, margin, rowClose, 150, 24);
        place (scriptsPageButton, margin, rowClose, 150, 24);
        place (closeButton, static_cast<short> (width - margin - 80), rowClose, 80, 24);
    }
    LayoutFilters ();
    if (wasNarrow != isNarrow) {
        // The rows and the header that only one of the layouts has.
        RefreshTabTexts ();
        RefreshDetails ();
    }
    ApplyNarrowVisibility ();
    LayoutScriptListColumns ();

    // DG does not repaint the items that were moved or resized by itself: without this part of the window keeps what
    // the other layout drew.
    DG::Item* const allItems[] = {
        &searchEdit, &allTab, &installedTab, &builtInTab, &myScriptsTab, &favouritesTab, &updatesTab, &followCheckBox, &creatorList, &creatorPopUp, &catalogueTimeText, &refreshButton, &categoryList,
        &categoryPopUp, &fitsCheckBox, &scriptList, &nameText, &bylineText, &summaryText, &changesLabel, &changesValue,
        &archicadLabel, &archicadValue, &tapirLabel, &tapirValue, &licenceLabel, &licenceValue, &whatIsNewTitle, &changelogText,
        &shareButton, &scriptsPageButton, &closeButton, &enabledCheckBox, &applyButton, &discardButton, &updateButton,
        &updateAllButton, &readmeBrowser, &resultText, &runButton, &stopButton, &outputButton, &fixButton, &addScriptButton,
        &scriptsFolderButton, &openFolderButton
    };
    for (DG::Item* item : allItems) {
        item->Invalidate ();
    }
}

// Wide: the categories as a list on the left, ending above the action bar. Narrow: as a dropdown beside Refresh.
void ScriptManager::LayoutFilters ()
{
    const short height = GetClientHeight ();
    if (!isNarrow) {
        // The categories (All categories and the 12) at their own height, the creators under them to the bottom
        // of the README.
        constexpr short categoriesHeight = 13 * 18 + 6;
        const short bottom = static_cast<short> (height - 74 - 10);
        categoryList.SetPosition (10, 44);
        categoryList.SetSize (200, categoriesHeight);
        const short creatorsTop = static_cast<short> (44 + categoriesHeight + 8);
        creatorList.SetPosition (10, creatorsTop);
        creatorList.SetSize (200, static_cast<short> (bottom - creatorsTop > 40 ? bottom - creatorsTop : 40));
    } else {
        constexpr short margin = 8;
        categoryPopUp.SetPosition (margin, 78);
        categoryPopUp.SetSize (static_cast<short> (GetClientWidth () - 2 * margin - 118), 22);
        creatorPopUp.SetPosition (margin, 104);
        creatorPopUp.SetSize (static_cast<short> (GetClientWidth () - 2 * margin), 22);
    }
    categoryList.SetVisibility (!isNarrow);
    creatorList.SetVisibility (!isNarrow);
    categoryPopUp.SetVisibility (isNarrow);
    creatorPopUp.SetVisibility (isNarrow);
    categoryList.Invalidate ();
    creatorList.Invalidate ();
    categoryPopUp.Invalidate ();
    creatorPopUp.Invalidate ();
}

// Wide only: what is new takes the lines its text needs (about 6 pixels a character, at most 8 lines), and the README
// the rest of the column down to Enabled.
void ScriptManager::LayoutDetailsColumn ()
{
    if (isNarrow || detailsWidthNow <= 0) {
        return;
    }
    const GS::UniString text = changelogText.GetText ();
    const Int32 charsPerLine = detailsWidthNow / 6 > 10 ? detailsWidthNow / 6 : 10;
    Int32 lines = 0;
    Int32 lineLength = 0;
    for (UIndex i = 0; i <= text.GetLength (); ++i) {
        if (i == text.GetLength () || text[i] == '\n') {
            lines += lineLength == 0 ? 1 : (lineLength + charsPerLine - 1) / charsPerLine;
            lineLength = 0;
        } else {
            ++lineLength;
        }
    }
    if (lines > 8) {
        lines = 8;
    }
    const short changelogHeight = static_cast<short> (lines * 15 + 4);
    changelogText.SetPosition (detailsX, 258);
    changelogText.SetSize (detailsWidthNow, changelogHeight);
    const short readmeTop = static_cast<short> (258 + changelogHeight + 8);
    short readmeHeight = static_cast<short> (readmeBottom - readmeTop);
    if (readmeHeight < 40) {
        readmeHeight = 40;
    }
    readmeBrowser.SetPosition (detailsX, readmeTop);
    readmeBrowser.SetSize (detailsWidthNow, readmeHeight);
    changelogText.Invalidate ();
    readmeBrowser.Invalidate ();
}

void ScriptManager::ButtonClicked (const DG::ButtonClickEvent& ev)
{
    if (HandleLocalButton (ev)) {
        return;
    }
    if (ev.GetSource () == &refreshButton) {
        LoadCatalogue ();
    } else if (ev.GetSource () == &shareButton) {
        // The Share a script issue wires this button to its own dialog later.
        OpenWebpage (ShareScriptPageUrl);
    } else if (ev.GetSource () == &scriptsPageButton) {
        OpenWebpage (ScriptsPageUrl);
    } else if (ev.GetSource () == &closeButton) {
        Hide ();
    } else if (ev.GetSource () == &openFolderButton) {
        OpenSelectedFolder ();
    } else if (ev.GetSource () == &applyButton) {
        ApplyPendingChanges ();
    } else if (ev.GetSource () == &discardButton) {
        pendingChanges.clear ();
        RefreshAll ();
    } else if (ev.GetSource () == &updateAllButton) {
        if (UpdateAll ()) {
            LoadInstalls ();
            NotifyPalette ();
        }
        RefreshAll ();
    } else if (ev.GetSource () == &updateButton) {
        const Script* selected = GetSelectedScript ();
        const ScriptVersion* update = selected != nullptr ? GetUpdate (*selected) : nullptr;
        if (update == nullptr) {
            return;
        }
        // Copies: updating rebuilds the list the selection points into.
        const Script script = *selected;
        const ScriptVersion version = *update;
        if (Install (script, version)) {
            LoadInstalls ();
            NotifyPalette ();
        }
        RefreshAll ();
    }
}

void ScriptManager::ListBoxSelectionChanged (const DG::ListBoxSelectionEvent& ev)
{
    if (ev.GetSource () == &creatorList) {
        const short item = creatorList.GetSelectedItem ();
        selectedCreator = (item >= 2 && static_cast<size_t> (item - 2) < creatorKeys.size ()) ? creatorKeys[static_cast<size_t> (item - 2)] : GS::UniString ();
        creatorPopUp.SelectItem (item > 0 ? item : 1);
        RefreshCategoryList ();
        RefreshScriptList ();
    } else if (ev.GetSource () == &categoryList) {
        RefreshCreatorList ();
        RefreshScriptList ();
    } else if (ev.GetSource () == &scriptList) {
        RefreshDetails ();
    }
}

// A click on a row's tick box ticks or unticks it; nothing is installed or removed before Apply.
void ScriptManager::ListBoxClicked (const DG::ListBoxClickEvent& ev)
{
    if (ev.GetSource () == &creatorList) {
        return;
    }
    if (ev.GetSource () != &scriptList || (ev.GetTabFieldIndex () != CheckColumn && ev.GetTabFieldIndex () != StarColumn)) {
        return;
    }
    const short item = ev.GetListItem ();
    if (ev.GetTabFieldIndex () == StarColumn) {
        if (item >= 1 && static_cast<size_t> (item) <= rows.size ()) {
            const Row row = rows[static_cast<size_t> (item - 1)];
            ToggleFavourite (row);
            RefreshAll ();
        }
        return;
    }
    if (item < 1 || static_cast<size_t> (item) > rows.size () || !rows[static_cast<size_t> (item - 1)].isCatalogue) {
        return;
    }
    const size_t index = rows[static_cast<size_t> (item - 1)].index;
    if (index >= scripts.size ()) {
        return;
    }
    selectedSlug = scripts[index].slug;
    ToggleTick (scripts[index]);
    RefreshScriptList ();
}

// A click on a column's header sorts by it; a second click on the same header reverses the order.
void ScriptManager::ListBoxHeaderItemClicked (const DG::ListBoxHeaderItemClickEvent& ev)
{
    if (ev.GetSource () != &scriptList) {
        return;
    }
    const short column = ev.GetHeaderItem ();
    if (column < CheckColumn || column > ColumnCount) {
        return;
    }
    if (column == sortColumn) {
        sortAscending = !sortAscending;
    } else {
        sortColumn = column;
        sortAscending = true;
    }
    RefreshScriptList ();
}

// The whole summary of the row under the mouse: the Summary column may cut it off.
void ScriptManager::ItemToolTipRequested (const DG::ItemHelpEvent& ev, GS::UniString* toolTipText)
{
    if (toolTipText == nullptr) {
        return;
    }
    if (ev.GetSource () == &fitsCheckBox) {
        *toolTipText = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_COMPATIBLE),
            static_cast<int> (VersionChecker::ArchicadMainVersion ()), ADDON_VERSION);
        return;
    }
    if (ev.GetSource () != &scriptList) {
        *toolTipText = GetDisabledButtonTip (ev.GetSource ());   // empty: the button's own help text
        return;
    }
    const short item = ev.GetSubItem ();
    if (item < 1 || static_cast<size_t> (item) > rows.size ()) {
        return;
    }
    const Row& row = rows[static_cast<size_t> (item - 1)];
    *toolTipText = GetRowText (row, SummaryColumn);
}

// Why a button of the action bar is greyed out; empty when it is not, or is not one of them.
GS::UniString ScriptManager::GetDisabledButtonTip (const DG::Item* item) const
{
    if (item == nullptr || item->IsEnabled ()) {
        return GS::UniString ();
    }
    const Row* row = GetSelectedRow ();
    const Script* script = GetSelectedScript ();
    const bool installed = script != nullptr && GetInstalled (*script) != nullptr;
    if (item == &applyButton || item == &discardButton) {
        return ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_APPLY);
    }
    if (item == &updateAllButton) {
        return ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_NO_UPDATES);
    }
    if (row == nullptr && (item == &runButton || item == &stopButton || item == &outputButton || item == &openFolderButton || item == &updateButton)) {
        return ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_SELECT_SCRIPT);
    }
    if (item == &runButton) {
        if (script != nullptr && !installed) {
            return ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_INSTALL_TO_RUN);
        }
        if (script != nullptr && GetSelectedLocalScript () == nullptr) {
            return ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_ENABLE_TO_RUN);
        }
        return GS::UniString ();
    }
    if (item == &stopButton) {
        return ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_NOT_RUNNING);
    }
    if (item == &outputButton) {
        return ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_NO_OUTPUT);
    }
    if (item == &openFolderButton) {
        return ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_INSTALL_TO_OPEN);
    }
    if (item == &updateButton) {
        return ManagerText (script != nullptr && !installed ? ID_SCRIPT_MANAGER_STRINGS_TIP_INSTALL_TO_RUN : ID_SCRIPT_MANAGER_STRINGS_TIP_NO_UPDATE);
    }
    return GS::UniString ();
}

void ScriptManager::TextEditChanged (const DG::TextEditChangeEvent&)
{
    RefreshAll ();
}

void ScriptManager::CheckItemChanged (const DG::CheckItemChangeEvent& ev)
{
    if (ev.GetSource () == &followCheckBox) {
        const Row* row = GetSelectedRow ();
        if (row != nullptr) {
            SetFollowing (GetCreatorKey (*row), followCheckBox.IsChecked ());
        }
        RefreshAll ();
        return;
    }
    if (ev.GetSource () != &enabledCheckBox) {
        RefreshAll ();
        return;
    }

    // Enabled in the Tapir Palette: unticked, the script stays installed but leaves the palette's list.
    const Script* selected = GetSelectedScript ();
    if (selected == nullptr) {
        return;
    }
    const GS::UniString slug = selected->slug;
    installs = MarketplaceInstalls::Load ();
    MarketplaceInstalls::InstalledScript* installed = installs.Find (slug);
    if (installed != nullptr) {
        installed->enabled = enabledCheckBox.IsChecked ();
        MarketplaceInstalls::Save (installs);
    }
    MergeInstalledScripts ();
    RefreshAll ();
    NotifyPalette ();
}

void ScriptManager::RadioItemChanged (const DG::RadioItemChangeEvent&)
{
    RefreshAll ();
}

void ScriptManager::PopUpChanged (const DG::PopUpChangeEvent& ev)
{
    if (ev.GetSource () == &creatorPopUp) {
        const short item = creatorPopUp.GetSelectedItem ();
        selectedCreator = (item >= 2 && static_cast<size_t> (item - 2) < creatorKeys.size ()) ? creatorKeys[static_cast<size_t> (item - 2)] : GS::UniString ();
        creatorList.SelectItem (item);
        RefreshCategoryList ();
        RefreshScriptList ();
        return;
    }
    if (ev.GetSource () != &categoryPopUp) {
        return;
    }
    categoryList.SelectItem (categoryPopUp.GetSelectedItem ());
    RefreshCreatorList ();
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
