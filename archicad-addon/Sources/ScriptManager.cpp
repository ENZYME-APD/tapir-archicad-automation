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
#include <tuple>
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
static constexpr short AllCategoriesItem = 1;   // the Categories list's first item; the categories with scripts follow it

// The columns of the lists. The scripts list has the name, then on Installed the installed version, on Updates the
// installed and the new version, and on the Scripts tab the source; Available lists the names only, what a script
// does is in the details beside it (see LayoutScriptListColumns).
static constexpr short CategoryNameTab = 1;
static constexpr short CategoryCountTab = 2;
static constexpr short ScriptNameTab = 1;
static constexpr short ScriptSecondTab = 2;
static constexpr short ScriptThirdTab = 3;
// Below this client width the window has one column instead of three; it cannot be made smaller than the minimum.
static constexpr short NarrowWidth = 780;
static constexpr short MinWidth = 360;
static constexpr short MinHeight = 520;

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
            versionOS.Get ("date", version.date);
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

// The page of the README browser: the README, formatted, then the screenshots. The page fetches them itself, so the
// window never waits for them. The README is not shown as it is written (a heading's #, the lines broken where the
// file breaks them, the | of a table): ReadmeRenderer turns its headings, paragraphs, lists, tables and code into
// elements, and leaves out its first heading, the name the window already shows above it, and its images, as the
// screenshots follow it. Every text from the catalogue and the README reaches the page as an escaped string and is
// shown with textContent or as an image address, never as HTML; a link shows its text only.
static const char* const ReadmeRenderer = R"JS(
function addInline (parent, text) {
  var pattern = /\*\*[^*]+\*\*|\*[^*\s][^*]*\*|`[^`]+`|\[[^\]]+\]\([^)]*\)/g;
  var last = 0;
  var match;
  while ((match = pattern.exec (text)) !== null) {
    if (match.index > last) {
      parent.appendChild (document.createTextNode (text.substring (last, match.index)));
    }
    var token = match[0];
    var element;
    if (token.charAt (0) === '[') {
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
    if (/^\s*!\[[^\]]*\]\([^)]*\)\s*$/.test (line)) {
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
        "</style></head><body><div id=\"readme\"></div><div id=\"shots\"></div><script>"
        + std::string (ReadmeRenderer) +
        "(function () {"
        "var folder = " + ToJavaScriptString (folder) + ";"
        "var screenshots = " + shots + ";"
        "var readme = document.getElementById ('readme');"
        "readme.textContent = " + ToJavaScriptString (ManagerText (ID_SCRIPT_MANAGER_STRINGS_README_LOADING)) + ";"
        "var failed = " + ToJavaScriptString (ManagerText (ID_SCRIPT_MANAGER_STRINGS_README_FAILED)) + ";"
        "var request = new XMLHttpRequest ();"
        "request.onload = function () {"
        "  if (request.status !== 200) { readme.textContent = failed; return; }"
        "  readme.textContent = '';"
        "  try { renderReadme (readme, request.responseText); } catch (error) { readme.textContent = request.responseText; }"
        "};"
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
    , searchLabel (GetReference (), ID_SCRIPT_MANAGER_SEARCH_LABEL)
    , availableTab (GetReference (), ID_SCRIPT_MANAGER_AVAILABLE_TAB)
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
    , scriptsFolderButton (GetReference (), ID_SCRIPT_MANAGER_SCRIPTS_FOLDER)
    , sourcePopUp (GetReference (), ID_SCRIPT_MANAGER_SOURCE_POPUP)
    , sortPopUp (GetReference (), ID_SCRIPT_MANAGER_SORT_POPUP)
{
    SetGrowType (DG::Dialog::HVGrow);
    SetMinClientSize (MinWidth, MinHeight);

    scriptsTab.Select ();
    fitsCheckBox.Check ();
    licenceLabelText = licenceLabel.GetText ();
    scriptsPageButton.Hide ();

    // The categories: "All categories", then the categories that have scripts, each with their number beside it
    // (RefreshCategoryList fills them).
    const short categoryListWidth = categoryList.GetItemWidth ();
    const short countStart = static_cast<short> (categoryListWidth - 36);
    categoryList.SetTabFieldCount (2);
    categoryList.SetTabFieldProperties (CategoryNameTab, 0, countStart, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
    categoryList.SetTabFieldProperties (CategoryCountTab, countStart, categoryListWidth, DG::ListBox::Right, DG::ListBox::NoTruncate, false);

    for (Int32 order = 0; order < 4; ++order) {
        sortPopUp.AppendItem ();
        sortPopUp.SetItemText (static_cast<short> (order + 1), ManagerText (ID_SCRIPT_MANAGER_STRINGS_SORT_FIRST + order));
    }
    sortPopUp.SelectItem (1);

    SetupScriptListColumns ();
    // The scripts of the Tapir Palette are listed first, and the installed ones even when no catalogue can be loaded.
    localActions = TapirPalette::Instance ().GetLocalScriptActions ();
    LoadLocalScripts ();
    LoadInstalls ();
    LayoutItems ();
    RefreshAll ();

    // Attached once the controls are set up, so that setting them up sends no change events here.
    Attach (*this);
    enabledCheckBox.Attach (*this);
    installButton.Attach (*this);
    removeButton.Attach (*this);
    updateButton.Attach (*this);
    updateAllButton.Attach (*this);
    searchEdit.Attach (*this);
    scriptsTab.Attach (*this);
    availableTab.Attach (*this);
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
    sourcePopUp.Attach (*this);
    sortPopUp.Attach (*this);
    categoryList.Attach (*this);
    fitsCheckBox.Attach (*this);
    scriptList.Attach (*this);
    shareButton.Attach (*this);
    scriptsPageButton.Attach (*this);
    closeButton.Attach (*this);

    // A script that was started from the bar, a shortcut or this window changes the result line shown here.
    ScriptRunResults::Instance ().SetChangedHandler ([this] () { ShowRunResult (); });

    // Without this DG sends no drag and drop events, and a .py file dropped on the Scripts tab's list does nothing
    EnableDragAndDropEvent ();

    BeginEventProcessing ();
}

ScriptManager::~ScriptManager ()
{
    ScriptRunResults::Instance ().SetChangedHandler (nullptr);
    searchEdit.Detach (*this);
    scriptsTab.Detach (*this);
    runButton.Detach (*this);
    stopButton.Detach (*this);
    outputButton.Detach (*this);
    fixButton.Detach (*this);
    addScriptButton.Detach (*this);
    scriptsFolderButton.Detach (*this);
    categoryPopUp.Detach (*this);
    sourcePopUp.Detach (*this);
    sortPopUp.Detach (*this);
    availableTab.Detach (*this);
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
    installButton.Detach (*this);
    removeButton.Detach (*this);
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
        shownScripts.clear ();   // the rows point into the old list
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
            shownScripts.clear ();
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

ScriptManager::Tab ScriptManager::GetCurrentTab () const
{
    if (scriptsTab.IsSelected ()) {
        return Tab::Scripts;
    }
    if (installedTab.IsSelected ()) {
        return Tab::Installed;
    }
    if (updatesTab.IsSelected ()) {
        return Tab::Updates;
    }
    return Tab::Available;
}

GS::UniString ScriptManager::GetSelectedCategory () const
{
    return selectedCategory < 0 ? GS::EmptyUniString : GS::UniString (CategoryKeys[selectedCategory]);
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

// The Scripts tab's search: the name, the file name, what the script does and where it comes from.
static bool MatchesLocalSearch (const LocalScript& script, const GS::UniString& lowerCasedSearch)
{
    return lowerCasedSearch.IsEmpty () || ToLowerCased (script.name).Contains (lowerCasedSearch) ||
        ToLowerCased (script.fileName).Contains (lowerCasedSearch) || ToLowerCased (script.info.summary).Contains (lowerCasedSearch) ||
        ToLowerCased (script.source).Contains (lowerCasedSearch);
}

// The scripts of the current tab and search: indexes into localScripts on the Scripts tab, into scripts on the others.
std::vector<size_t> ScriptManager::GetScriptsOfTabAndSearch () const
{
    std::vector<size_t> result;
    const Tab tab = GetCurrentTab ();
    const GS::UniString search = ToLowerCased (searchEdit.GetText ());
    if (tab == Tab::Scripts) {
        for (UIndex i = 0; i < localScripts.GetSize (); ++i) {
            const LocalScript& script = localScripts[i];
            if (MatchesLocalSearch (script, search) && (selectedSource.IsEmpty () || script.source == selectedSource)) {
                result.push_back (i);
            }
        }
        return result;
    }
    const bool onlyFitting = fitsCheckBox.IsChecked ();
    for (size_t i = 0; i < scripts.size (); ++i) {
        if (!MatchesSearch (scripts[i], search)) {
            continue;
        }
        if (tab == Tab::Installed) {
            if (GetInstalled (scripts[i]) == nullptr) {
                continue;
            }
        } else if (tab == Tab::Updates) {
            // The installed scripts with a newer fitting version.
            if (GetUpdate (scripts[i]) == nullptr) {
                continue;
            }
        } else {
            GS::UniString reason;
            if (!scripts[i].inCatalogue || (onlyFitting && !FitsThisArchicad (scripts[i], reason))) {
                continue;
            }
        }
        result.push_back (i);
    }
    return result;
}

void ScriptManager::RefreshAll ()
{
    RefreshTabTexts ();
    RefreshCategoryList ();
    RefreshScriptList ();
}

void ScriptManager::RefreshTabTexts ()
{
    int availableCount = 0;
    int installedCount = 0;
    int updatesCount = 0;
    const GS::UniString search = ToLowerCased (searchEdit.GetText ());
    const bool onlyFitting = fitsCheckBox.IsChecked ();
    for (const Script& script : scripts) {
        if (!MatchesSearch (script, search)) {
            continue;
        }
        GS::UniString reason;
        if (script.inCatalogue && (!onlyFitting || FitsThisArchicad (script, reason))) {
            ++availableCount;
        }
        if (GetInstalled (script) != nullptr) {
            ++installedCount;
        }
        if (GetUpdate (script) != nullptr) {
            ++updatesCount;
        }
    }
    int scriptsCount = 0;
    for (const LocalScript& script : localScripts) {
        if (MatchesLocalSearch (script, search)) {
            ++scriptsCount;
        }
    }
    scriptsTab.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SCRIPTS_TAB), scriptsCount));
    availableTab.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_AVAILABLE_TAB), availableCount));
    installedTab.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_INSTALLED_TAB), installedCount));
    updatesTab.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_UPDATES_TAB), updatesCount));
    const Tab tab = GetCurrentTab ();
    fitsCheckBox.SetVisibility (tab == Tab::Available);
    // The catalogue is the marketplace's: its time and Refresh do not belong to the Scripts tab (LayoutTabs shows
    // the time).
    refreshButton.SetVisibility (tab != Tab::Scripts);
    scriptsFolderButton.SetVisibility (tab == Tab::Scripts);   // in Refresh's place

    // Installed and Updates only once they can list something, whatever the search: someone starting out sees the
    // scripts in their palette and the ones to get.
    bool anyInstalled = false;
    bool anyUpdate = false;
    for (const Script& script : scripts) {
        anyInstalled = anyInstalled || GetInstalled (script) != nullptr;
        anyUpdate = anyUpdate || GetUpdate (script) != nullptr;
    }
    showsInstalledTab = anyInstalled || tab == Tab::Installed;
    showsUpdatesTab = anyUpdate || tab == Tab::Updates;
    LayoutTabs ();
}

// The Categories list and its pop-up: All categories, then each category that has scripts on this tab with this
// search, and the selected one even when it has none, so that it does not vanish while it is shown. Both are filled
// again only when the categories they list change; otherwise only their counts change.
void ScriptManager::RefreshCategoryList ()
{
    RefreshSourcePopUp ();
    const std::vector<size_t> tabScripts = GetScriptsOfTabAndSearch ();
    const bool onScriptsTab = GetCurrentTab () == Tab::Scripts;
    std::vector<int> counts (CategoryCount, 0);
    for (size_t index : tabScripts) {
        const GS::UniString& scriptCategory = onScriptsTab ? localScripts[static_cast<UIndex> (index)].info.category : scripts[index].category;
        for (short category = 0; category < CategoryCount; ++category) {
            if (scriptCategory == CategoryKeys[category]) {
                ++counts[category];
                break;
            }
        }
    }
    std::vector<short> categories;
    for (short category = 0; category < CategoryCount; ++category) {
        if (counts[category] > 0 || category == selectedCategory) {
            categories.push_back (category);
        }
    }

    isFillingCategories = true;
    if (categories != shownCategories || categoryList.GetItemCount () != static_cast<short> (categories.size () + 1)) {
        shownCategories = categories;
        categoryList.DisableDraw ();
        if (categoryList.GetItemCount () > 0) {
            categoryList.DeleteItem (DG::ListBox::AllItems);
        }
        while (categoryPopUp.GetItemCount () > 0) {
            categoryPopUp.DeleteItem (DG::PopUp::BottomItem);
        }
        for (size_t i = 0; i <= shownCategories.size (); ++i) {
            categoryList.AppendItem ();
            categoryPopUp.AppendItem ();
            const short item = static_cast<short> (AllCategoriesItem + i);
            const Int32 text = (i == 0) ? ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES : ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES + 1 + shownCategories[i - 1];
            categoryList.SetTabItemText (item, CategoryNameTab, ManagerText (text));
        }
        categoryList.EnableDraw ();
    }
    short selectedItem = AllCategoriesItem;
    const int allCount = static_cast<int> (tabScripts.size ());
    categoryList.SetTabItemText (AllCategoriesItem, CategoryCountTab, GS::UniString::Printf ("%d", allCount));
    categoryPopUp.SetItemText (AllCategoriesItem, GS::UniString::Printf ("%T (%d)", ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES).ToPrintf (), allCount));
    for (size_t i = 0; i < shownCategories.size (); ++i) {
        const short category = shownCategories[i];
        const short item = static_cast<short> (AllCategoriesItem + 1 + i);
        categoryList.SetTabItemText (item, CategoryCountTab, GS::UniString::Printf ("%d", counts[category]));
        categoryPopUp.SetItemText (item, GS::UniString::Printf ("%T (%d)", ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES + 1 + category).ToPrintf (), counts[category]));
        if (category == selectedCategory) {
            selectedItem = item;
        }
    }
    categoryList.SelectItem (selectedItem);
    categoryPopUp.SelectItem (selectedItem);
    categoryList.Redraw ();
    isFillingCategories = false;
}

// The category of the given item of the Categories list or its pop-up (they list the same): -1 for All categories.
short ScriptManager::GetCategoryOfItem (short item) const
{
    if (item <= AllCategoriesItem || static_cast<size_t> (item - AllCategoriesItem) > shownCategories.size ()) {
        return -1;
    }
    return shownCategories[static_cast<size_t> (item - AllCategoriesItem - 1)];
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
        size_t      index;
    };
    std::vector<Key> keys;
    keys.reserve (shownScripts.size ());
    for (size_t index : shownScripts) {
        const Script& script = scripts[index];
        keys.push_back (Key { std::string (ToLowerCased (script.name).ToCStr (CC_UTF8).Get ()),
            std::string (ToLowerCased (script.authorName).ToCStr (CC_UTF8).Get ()),
            std::string (script.versions.front ().date.ToCStr (CC_UTF8).Get ()), CategoryOrder (script.category), index });
    }
    const SortOrder order = GetCurrentTab () == Tab::Available ? sortOrder : SortOrder::Name;
    std::sort (keys.begin (), keys.end (), [order] (const Key& a, const Key& b) {
        switch (order) {
            case SortOrder::Category:
                return std::tie (a.category, a.name, a.index) < std::tie (b.category, b.name, b.index);
            case SortOrder::Author:
                return std::tie (a.author, a.name, a.category, a.index) < std::tie (b.author, b.name, b.category, b.index);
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
    for (size_t i = 0; i < keys.size (); ++i) {
        shownScripts[i] = keys[i].index;
    }
}

void ScriptManager::SetupScriptListColumns ()
{
    scriptList.SetTabFieldCount (GetScriptListColumnCount ());
    scriptList.SetHeaderSynchronState (false);
    scriptList.SetHeaderItemCount (GetScriptListColumnCount ());
    LayoutScriptListColumns ();
}

// Available: the names only, over the whole width. Installed: Name and Version. Updates: Name, Installed and New.
// The Scripts tab: Name and Source. The name takes what the other columns leave. A list whose number of columns
// changes is emptied first: the callers fill it again.
short ScriptManager::GetScriptListColumnCount () const
{
    switch (GetCurrentTab ()) {
        case Tab::Available: return sortOrder == SortOrder::Name ? 1 : 2;
        case Tab::Updates:   return 3;
        default:             return 2;
    }
}

void ScriptManager::LayoutScriptListColumns ()
{
    const Tab tab = GetCurrentTab ();
    const short columnCount = GetScriptListColumnCount ();
    if (scriptList.GetTabFieldCount () != columnCount) {
        if (scriptList.GetItemCount () > 0) {
            scriptList.DeleteItem (DG::ListBox::AllItems);
        }
        scriptList.SetTabFieldCount (columnCount);
        scriptList.SetHeaderItemCount (columnCount);
    }

    const short width = scriptList.GetItemWidth ();
    short columnWidth = static_cast<short> (tab == Tab::Scripts ? 92 : 58);
    Int32 secondText = ID_SCRIPT_MANAGER_STRINGS_VERSION_COLUMN;
    if (tab == Tab::Updates) {
        secondText = ID_SCRIPT_MANAGER_STRINGS_INSTALLED_COLUMN;
    } else if (tab == Tab::Scripts) {
        secondText = ID_SCRIPT_MANAGER_STRINGS_SOURCE_COLUMN;
    } else if (tab == Tab::Available) {
        // What the list is ordered by, when it is not the name
        switch (sortOrder) {
            case SortOrder::Category: secondText = ID_SCRIPT_MANAGER_STRINGS_CATEGORY_COLUMN; columnWidth = 170; break;
            case SortOrder::Author:   secondText = ID_SCRIPT_MANAGER_STRINGS_AUTHOR_COLUMN;   columnWidth = 150; break;
            default:                  secondText = ID_SCRIPT_MANAGER_STRINGS_UPDATED_COLUMN;  columnWidth = 90;  break;
        }
    }
    if (columnWidth > width / 2) {
        columnWidth = static_cast<short> (width / 2);
    }
    const short nameWidth = static_cast<short> (width - (columnCount - 1) * columnWidth);
    scriptList.SetHeaderItemText (ScriptNameTab, ManagerText (ID_SCRIPT_MANAGER_STRINGS_NAME_COLUMN));
    scriptList.SetTabFieldProperties (ScriptNameTab, 0, nameWidth, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
    scriptList.SetHeaderItemSize (ScriptNameTab, nameWidth);
    if (columnCount >= 2) {
        const short secondEnd = static_cast<short> (nameWidth + columnWidth);
        scriptList.SetHeaderItemText (ScriptSecondTab, ManagerText (secondText));
        scriptList.SetTabFieldProperties (ScriptSecondTab, nameWidth, secondEnd, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
        scriptList.SetHeaderItemSize (ScriptSecondTab, columnWidth);
    }
    if (columnCount >= 3) {
        scriptList.SetHeaderItemText (ScriptThirdTab, ManagerText (ID_SCRIPT_MANAGER_STRINGS_NEW_COLUMN));
        scriptList.SetTabFieldProperties (ScriptThirdTab, static_cast<short> (width - columnWidth), width, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
        scriptList.SetHeaderItemSize (ScriptThirdTab, columnWidth);
    }
}

void ScriptManager::RefreshScriptList ()
{
    if (GetCurrentTab () == Tab::Scripts) {
        RefreshLocalScriptList ();
        return;
    }
    // The selected script stays selected when it is still listed (selectedSlug, as the rows may point into a list
    // that was replaced since).
    const Tab currentTab = GetCurrentTab ();
    const bool listsInstalled = currentTab != Tab::Available;
    const GS::UniString category = GetSelectedCategory ();
    shownScripts.clear ();
    for (size_t index : GetScriptsOfTabAndSearch ()) {
        if (category.IsEmpty () || scripts[index].category == category) {
            shownScripts.push_back (index);
        }
    }
    SortShownScripts ();

    const Gfx::Color grey (128, 128, 128);
    short itemToSelect = 0;
    scriptList.DisableDraw ();
    if (scriptList.GetItemCount () > 0) {
        scriptList.DeleteItem (DG::ListBox::AllItems);
    }
    LayoutScriptListColumns ();   // each tab has its own columns
    const short columnCount = GetScriptListColumnCount ();
    for (size_t row = 0; row < shownScripts.size (); ++row) {
        const Script& script = scripts[shownScripts[row]];
        const short item = static_cast<short> (row + 1);
        scriptList.AppendItem ();
        GS::UniString reason;
        // On Installed, the installed version, and nothing greyed out: an installed script is listed in any case.
        const MarketplaceInstalls::InstalledScript* installed = GetInstalled (script);
        // A script that does not fit is only listed with Fits this Archicad off: greyed out, the reason in its details.
        const bool fits = listsInstalled || FitsThisArchicad (script, reason);
        scriptList.SetTabItemText (item, ScriptNameTab, script.name);
        const ScriptVersion* update = (currentTab == Tab::Updates) ? GetUpdate (script) : nullptr;
        if (update != nullptr && installed != nullptr) {
            // Updates: the installed version, and the new one in bold.
            scriptList.SetTabItemText (item, ScriptSecondTab, installed->version);
            scriptList.SetTabItemText (item, ScriptThirdTab, update->version);
            scriptList.SetTabItemFontStyle (item, ScriptThirdTab, DG::Font::Bold);
        } else if (columnCount >= 2 && currentTab == Tab::Available) {
            // What the list is ordered by
            GS::UniString key;
            if (sortOrder == SortOrder::Category) {
                const short category = CategoryOrder (script.category);
                key = category < CategoryCount ? ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES + 1 + category) : script.category;
            } else if (sortOrder == SortOrder::Author) {
                key = script.authorName;
            } else {
                key = script.versions.front ().date;
            }
            scriptList.SetTabItemText (item, ScriptSecondTab, key);
        } else if (columnCount >= 2) {
            scriptList.SetTabItemText (item, ScriptSecondTab, installed != nullptr ? installed->version : script.versions.front ().version);
        }
        if (!fits) {
            for (short tab = 1; tab <= columnCount; ++tab) {
                scriptList.SetTabItemColor (item, tab, grey);
            }
        }
        if (script.slug == selectedSlug) {
            itemToSelect = item;
        }
    }
    if (itemToSelect == 0 && !shownScripts.empty ()) {
        itemToSelect = 1;
    }
    if (itemToSelect > 0) {
        scriptList.SelectItem (itemToSelect);
    }
    scriptList.EnableDraw ();
    scriptList.Redraw ();

    RefreshDetails ();
}

const ScriptManager::Script* ScriptManager::GetSelectedScript () const
{
    const short item = scriptList.GetSelectedItem ();
    if (item < 1 || static_cast<size_t> (item) > shownScripts.size () || shownScripts[static_cast<size_t> (item - 1)] >= scripts.size ()) {
        return nullptr;
    }
    return &scripts[shownScripts[static_cast<size_t> (item - 1)]];
}

void ScriptManager::RefreshDetails ()
{
    RefreshDetailsOfTab ();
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

void ScriptManager::RefreshDetailsOfTab ()
{
    if (GetCurrentTab () == Tab::Scripts) {
        RefreshLocalDetails ();
        return;
    }
    // The controls of the Scripts tab, and the label it renamed, are the marketplace's again.
    for (DG::Item* item : { static_cast<DG::Item*> (&resultText), static_cast<DG::Item*> (&runButton), static_cast<DG::Item*> (&stopButton),
                            static_cast<DG::Item*> (&outputButton), static_cast<DG::Item*> (&fixButton), static_cast<DG::Item*> (&addScriptButton) }) {
        item->SetVisibility (false);
    }
    licenceLabel.SetText (licenceLabelText);
    summaryText.SetVisibility (true);
    const Script* script = GetSelectedScript ();
    DG::Item* const detailItems[] = {
        &nameText, &bylineText, &summaryText, &changesLabel, &changesValue, &archicadLabel, &archicadValue,
        &tapirLabel, &tapirValue, &licenceLabel, &licenceValue, &whatIsNewTitle, &changelogText,
        &enabledCheckBox, &installButton, &removeButton, &updateButton
    };
    for (DG::Item* item : detailItems) {
        item->SetVisibility (script != nullptr);
    }
    RefreshReadme (script);
    // Update all, under the list of the Updates tab.
    updateAllButton.SetVisibility (GetCurrentTab () == Tab::Updates);
    updateAllButton.SetStatus (!shownScripts.empty ());
    if (script == nullptr) {
        return;
    }
    selectedSlug = script->slug;

    const Tab tab = GetCurrentTab ();
    const MarketplaceInstalls::InstalledScript* installed = GetInstalled (*script);
    const ScriptVersion& newest = script->versions.front ();
    nameText.SetText (script->name);
    if (!script->inCatalogue) {
        bylineText.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BYLINE_NOT_IN_CATALOGUE),
            installed != nullptr ? installed->version.ToPrintf () : newest.version.ToPrintf ()));
    } else if (installed != nullptr) {
        bylineText.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BYLINE_INSTALLED),
            script->authorName.ToPrintf (), installed->version.ToPrintf (), newest.version.ToPrintf ()));
    } else {
        bylineText.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BYLINE),
            script->authorName.ToPrintf (), newest.version.ToPrintf ()));
    }
    // What it does; for a script that does not fit (listed greyed out with Fits this Archicad off), why first.
    GS::UniString reason;
    if (tab == Tab::Available && !FitsThisArchicad (*script, reason)) {
        summaryText.SetText (reason + " - " + script->summary);
    } else {
        summaryText.SetText (script->summary);
    }

    // Enabled, for an installed script; Install on Available, for a script not installed yet; Remove on Installed
    // and Updates, with Update beside it when a newer fitting version exists.
    enabledCheckBox.SetVisibility (installed != nullptr);
    if (installed != nullptr) {
        enabledCheckBox.SetState (installed->enabled);
    }
    installButton.SetVisibility (tab == Tab::Available);
    installButton.SetStatus (installed == nullptr && script->inCatalogue && !newest.url.IsEmpty () && !newest.sha256.IsEmpty ());
    removeButton.SetVisibility (tab != Tab::Available && installed != nullptr);
    const ScriptVersion* update = GetUpdate (*script);
    updateButton.SetVisibility (tab != Tab::Available && update != nullptr);

    // What it changes: the badge of the entry script's header; the row is left out when the header has none.
    const GS::UniString badge = GetChangesBadge (script->changes);
    changesLabel.SetVisibility (!badge.IsEmpty ());
    changesValue.SetVisibility (!badge.IsEmpty ());
    changesValue.SetText (badge);

    archicadValue.SetText (JoinArchicadVersions (newest.archicadVersions));
    tapirValue.SetText (newest.minTapirVersion.IsEmpty () ? GS::EmptyUniString :
        GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_OR_NEWER), newest.minTapirVersion.ToPrintf ()));
    licenceValue.SetText (script->license);

    // On Available, what is new in the newest version. On Installed, the change log of each version newer than the
    // installed one, newest first (the catalogue lists the versions newest first), or the installed version's own
    // when there is none newer.
    GS::UniString changelog = newest.changelog;
    if (tab != Tab::Available && installed != nullptr) {
        size_t installedIndex = script->versions.size ();
        for (size_t i = 0; i < script->versions.size (); ++i) {
            if (script->versions[i].version == installed->version) {
                installedIndex = i;
                break;
            }
        }
        if (installedIndex > 0 && installedIndex < script->versions.size ()) {
            changelog = GS::EmptyUniString;
            for (size_t i = 0; i < installedIndex; ++i) {
                if (!changelog.IsEmpty ()) {
                    changelog += "\n";
                }
                changelog += GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_CHANGELOG_LINE),
                    script->versions[i].version.ToPrintf (), script->versions[i].changelog.ToPrintf ());
            }
        }
    }
    whatIsNewTitle.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_WHAT_IS_NEW), newest.version.ToPrintf ()));
    changelogText.SetText (changelog);
    // What is new only matters to someone who has the script: on Available the README takes its place (see
    // LayoutItems).
    whatIsNewTitle.SetVisibility (tab != Tab::Available);
    changelogText.SetVisibility (tab != Tab::Available);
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
    // What the Updates tab lists, with its search and category. Copies: each update re-reads installed.json and
    // rebuilds the list the rows point into.
    std::vector<std::pair<Script, ScriptVersion>> updates;
    for (size_t index : shownScripts) {
        const ScriptVersion* update = index < scripts.size () ? GetUpdate (scripts[index]) : nullptr;
        if (update != nullptr) {
            updates.emplace_back (scripts[index], *update);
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

bool ScriptManager::Remove (const Script& script)
{
    const MarketplaceInstalls::InstalledScript* installed = GetInstalled (script);
    if (installed == nullptr) {
        return false;
    }
    const IO::Location scriptFolder = MarketplaceInstalls::GetScriptFolder (script.slug);
    const short response = DGAlert (DG_WARNING, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALERT_TITLE),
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

// ---- The Scripts tab ----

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
        const GS::UniString source = LocalScriptText (index);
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
    // A source whose scripts are all gone (a folder or repository removed): All sources again
    if (!selectedSource.IsEmpty () && !localSources.Contains (selectedSource)) {
        selectedSource = GS::EmptyUniString;
    }
}

void ScriptManager::RefreshSourcePopUp ()
{
    const GS::UniString search = ToLowerCased (searchEdit.GetText ());
    int allCount = 0;
    std::vector<int> counts (localSources.GetSize (), 0);
    for (const LocalScript& script : localScripts) {
        if (!MatchesLocalSearch (script, search)) {
            continue;
        }
        ++allCount;
        const UIndex sourceIndex = localSources.FindFirst (script.source);
        if (sourceIndex < localSources.GetSize ()) {
            ++counts[sourceIndex];
        }
    }

    // Filling it sends no change of the selection here (see PopUpChanged)
    isFillingSourcePopUp = true;
    const short itemCount = static_cast<short> (localSources.GetSize () + 1);
    while (sourcePopUp.GetItemCount () > itemCount) {
        sourcePopUp.DeleteItem (DG::PopUp::BottomItem);
    }
    while (sourcePopUp.GetItemCount () < itemCount) {
        sourcePopUp.AppendItem ();
    }
    short itemToSelect = 1;
    sourcePopUp.SetItemText (1, GS::UniString::Printf ("%T (%d)", ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_SOURCES).ToPrintf (), allCount));
    for (UIndex i = 0; i < localSources.GetSize (); ++i) {
        const short item = static_cast<short> (i + 2);
        sourcePopUp.SetItemText (item, GS::UniString::Printf ("%T (%d)", localSources[i].ToPrintf (), counts[i]));
        if (localSources[i] == selectedSource) {
            itemToSelect = item;
        }
    }
    sourcePopUp.SelectItem (itemToSelect);
    isFillingSourcePopUp = false;
}

void ScriptManager::LocalScriptsChanged ()
{
    if (!IsVisible ()) {
        return;   // Show loads them again
    }
    LoadLocalScripts ();
    RefreshAll ();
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
    if (GetCurrentTab () != Tab::Scripts) {
        return nullptr;
    }
    return GetLocalScriptOfRow (scriptList.GetSelectedItem ());
}

// The scripts of the Tapir Palette's list, by category and search; the row's value is the script's index + 1.
void ScriptManager::RefreshLocalScriptList ()
{
    const GS::UniString category = GetSelectedCategory ();
    scriptList.DisableDraw ();
    if (scriptList.GetItemCount () > 0) {
        scriptList.DeleteItem (DG::ListBox::AllItems);
    }
    LayoutScriptListColumns ();   // the columns of the other tabs differ
    short itemToSelect = 0;
    std::vector<size_t> rows;
    for (size_t index : GetScriptsOfTabAndSearch ()) {
        if (category.IsEmpty () || localScripts[static_cast<UIndex> (index)].info.category == category) {
            rows.push_back (index);
        }
    }
    SortByName (rows,
        [this] (size_t index) -> const GS::UniString& { return localScripts[static_cast<UIndex> (index)].name; },
        [this] (size_t index) -> const GS::UniString& { return localScripts[static_cast<UIndex> (index)].info.category; });
    for (size_t index : rows) {
        const LocalScript& script = localScripts[static_cast<UIndex> (index)];
        scriptList.AppendItem ();
        const short item = scriptList.GetItemCount ();
        scriptList.SetTabItemText (item, ScriptNameTab, script.name);
        scriptList.SetTabItemText (item, ScriptSecondTab, script.source);
        scriptList.SetItemValue (item, static_cast<DGUserData> (index + 1));
        if (!selectedLocalLocation.IsEmpty () && script.fileLocation == selectedLocalLocation) {
            itemToSelect = item;
        }
    }
    if (itemToSelect == 0 && scriptList.GetItemCount () > 0) {
        itemToSelect = 1;
    }
    if (itemToSelect > 0) {
        scriptList.SelectItem (itemToSelect);
    }
    scriptList.EnableDraw ();
    scriptList.Redraw ();

    RefreshLocalDetails ();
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

// What the selected script does, in the browser control that shows a marketplace script's README.
void ScriptManager::RefreshLocalDetails ()
{
    const LocalScript* script = GetSelectedLocalScript ();

    // The details of a marketplace script that the Scripts tab does not use.
    for (DG::Item* item : { static_cast<DG::Item*> (&summaryText), static_cast<DG::Item*> (&enabledCheckBox), static_cast<DG::Item*> (&installButton),
                            static_cast<DG::Item*> (&removeButton), static_cast<DG::Item*> (&updateButton), static_cast<DG::Item*> (&updateAllButton) }) {
        item->SetVisibility (false);
    }
    addScriptButton.SetVisibility (true);
    for (DG::Item* item : { static_cast<DG::Item*> (&nameText), static_cast<DG::Item*> (&bylineText), static_cast<DG::Item*> (&licenceLabel),
                            static_cast<DG::Item*> (&licenceValue), static_cast<DG::Item*> (&whatIsNewTitle), static_cast<DG::Item*> (&changelogText) }) {
        item->SetVisibility (script != nullptr);
    }
    if (script == nullptr) {
        for (DG::Item* item : { static_cast<DG::Item*> (&changesLabel), static_cast<DG::Item*> (&changesValue), static_cast<DG::Item*> (&archicadLabel),
                                static_cast<DG::Item*> (&archicadValue), static_cast<DG::Item*> (&tapirLabel), static_cast<DG::Item*> (&tapirValue) }) {
            item->SetVisibility (false);
        }
        readmeBrowser.SetVisibility (false);
        shownReadmeFolder = GS::EmptyUniString;
        ShowRunResult ();
        return;
    }
    selectedLocalLocation = script->fileLocation;

    nameText.SetText (script->name);
    GS::UniString byline;
    if (!script->info.author.IsEmpty ()) {
        byline = GS::UniString::Printf (LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_BY_AUTHOR), script->info.author.ToPrintf ());
    }
    if (!script->info.version.IsEmpty ()) {
        if (!byline.IsEmpty ()) {
            byline += ", ";
        }
        byline += GS::UniString::Printf (LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_VERSION), script->info.version.ToPrintf ());
    }
    bylineText.SetText (byline);

    // What it changes, and the Archicad and Tapir versions it names; a row without a value is left out.
    const GS::UniString badge = GetChangesBadge (script->info.changes);
    changesLabel.SetVisibility (!badge.IsEmpty ());
    changesValue.SetVisibility (!badge.IsEmpty ());
    changesValue.SetText (badge);
    const bool hasArchicad = !script->info.archicadVersions.IsEmpty ();
    archicadLabel.SetVisibility (hasArchicad);
    archicadValue.SetVisibility (hasArchicad);
    archicadValue.SetText (JoinArchicadVersions (script->info.archicadVersions));
    const bool hasTapir = !script->info.minTapirVersion.IsEmpty ();
    tapirLabel.SetVisibility (hasTapir);
    tapirValue.SetVisibility (hasTapir);
    tapirValue.SetText (hasTapir ? GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_OR_NEWER), script->info.minTapirVersion.ToPrintf ()) : GS::EmptyUniString);

    // Where it comes from, and its file.
    licenceLabel.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SOURCE_LABEL));
    licenceValue.SetText (script->source);
    whatIsNewTitle.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILE_LABEL));
    changelogText.SetText (script->fileName);

    // The description, whole.
    GS::UniString filePath;
    script->fileLocation.ToPath (&filePath);
    const GS::UniString pageKey = "local:" + filePath;
    readmeBrowser.SetVisibility (!script->info.summary.IsEmpty ());
    if (pageKey != shownReadmeFolder) {
        shownReadmeFolder = pageKey;
        readmeBrowser.LoadHTML (GS::UniString (
            "<!DOCTYPE html><html><head><meta charset=\"utf-8\"><style>"
            "html,body{margin:0;padding:0;background:#fff;color:#263238;}"
            "body{font:12px -apple-system,'Segoe UI',Helvetica,Arial,sans-serif;padding:6px;}"
            "p{margin:0;white-space:pre-wrap;word-wrap:break-word;}"
            "</style></head><body><p>") + HtmlEscaped (script->info.summary) + GS::UniString ("</p></body></html>"));
    }
    ShowRunResult ();
}

// The Run and Stop buttons and the result of the selected script's last run, wherever it was started.
void ScriptManager::ShowRunResult ()
{
    const bool onScriptsTab = GetCurrentTab () == Tab::Scripts;
    const LocalScript* script = GetSelectedLocalScript ();
    const bool hasScript = onScriptsTab && script != nullptr;
    const bool isRunning = hasScript && localActions.isRunning (script->fileLocation);

    runButton.SetVisibility (onScriptsTab);
    stopButton.SetVisibility (onScriptsTab);
    resultText.SetVisibility (onScriptsTab);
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
    outputButton.SetVisibility (onScriptsTab && display.showOutputButton);
    fixButton.SetVisibility (onScriptsTab && display.fixTextIndex != 0);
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

void ScriptManager::ListBoxContextMenuRequested (const DG::ListBoxContextMenuEvent& ev, bool* processed)
{
    if (ev.GetSource () != &scriptList || GetCurrentTab () != Tab::Scripts) {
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

// Copy when .py files are dragged over the Scripts tab's list, else Reject.
DG::DragDrop::Effect ScriptManager::GetDropEffect (const DG::ListBoxDropTargetEvent& ev) const
{
    return (GetCurrentTab () == Tab::Scripts && !GetDroppedScripts (ev).IsEmpty ()) ? DG::DragDrop::Effect::Copy : DG::DragDrop::Effect::Reject;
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
    const bool accepted = GetCurrentTab () == Tab::Scripts && !files.IsEmpty ();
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

// Wide: the categories on the left, the list in the middle and the details on the right; the list and the README follow
// the window's size, the buttons stay at its right and bottom edges. Narrow: one column, so that the window can be
// docked in a side panel: the search and the tabs on top, the categories as a dropdown, the list, then the details and
// the buttons under it.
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
        place (searchLabel, 10, 12, 46, 18);
        place (searchEdit, 58, 10, 172, 22);
        place (refreshButton, static_cast<short> (width - 110), 9, 100, 24);
        place (fitsCheckBox, 220, 44, 410, 18);
        place (scriptList, 220, 66, static_cast<short> (width - 530), static_cast<short> (height - 116));
        const short x = static_cast<short> (width - 300);
        const short valueX = static_cast<short> (x + 105);
        place (nameText, x, 44, 290, 20);
        place (bylineText, x, 66, 290, 32);
        place (summaryText, x, 100, 290, 64);
        place (changesLabel, x, 168, 100, 18);
        place (changesValue, valueX, 168, 185, 18);
        place (archicadLabel, x, 188, 100, 18);
        place (archicadValue, valueX, 188, 185, 18);
        place (tapirLabel, x, 208, 100, 18);
        place (tapirValue, valueX, 208, 185, 18);
        place (licenceLabel, x, 228, 100, 18);
        place (licenceValue, valueX, 228, 185, 18);
        place (whatIsNewTitle, x, 254, 290, 18);
        place (changelogText, x, 274, 290, 48);
        // On Available, What is new is hidden (see RefreshDetailsOfTab) and the README starts in its place.
        const short readmeTop = static_cast<short> (GetCurrentTab () == Tab::Available ? 254 : 328);
        place (readmeBrowser, x, readmeTop, 290, static_cast<short> (height - 102 - readmeTop));
        place (shareButton, 10, static_cast<short> (height - 40), 140, 24);
        place (scriptsPageButton, 160, static_cast<short> (height - 40), 200, 24);
        place (closeButton, static_cast<short> (width - 110), static_cast<short> (height - 40), 100, 24);
        place (enabledCheckBox, x, static_cast<short> (height - 96), 290, 18);
        place (resultText, x, static_cast<short> (height - 96), 290, 18);
        place (installButton, static_cast<short> (width - 110), static_cast<short> (height - 74), 100, 24);
        place (removeButton, static_cast<short> (width - 110), static_cast<short> (height - 74), 100, 24);
        place (updateButton, static_cast<short> (width - 220), static_cast<short> (height - 74), 100, 24);
        place (updateAllButton, static_cast<short> (width - 430), static_cast<short> (height - 40), 120, 24);
        place (runButton, x, static_cast<short> (height - 74), 64, 24);
        place (stopButton, static_cast<short> (x + 68), static_cast<short> (height - 74), 64, 24);
        place (outputButton, static_cast<short> (x + 136), static_cast<short> (height - 74), 70, 24);
        place (fixButton, x, static_cast<short> (height - 40), 170, 24);
        place (addScriptButton, static_cast<short> (width - 430), static_cast<short> (height - 40), 120, 24);
    } else {
        constexpr short margin = 8;
        const short contentWidth = static_cast<short> (width - 2 * margin);
        place (searchLabel, margin, static_cast<short> (margin + 2), 46, 18);
        place (searchEdit, static_cast<short> (margin + 48), margin, static_cast<short> (contentWidth - 48), 22);
        // Refresh and, on the Scripts tab, Scripts folder in its place, beside the categories (see LayoutFilters)
        place (refreshButton, static_cast<short> (width - margin - 110), 61, 110, 24);
        place (scriptsFolderButton, static_cast<short> (width - margin - 110), 61, 110, 24);

        // The bottom rows: what the selected script's tab offers, the buttons, and Share, Update all and Close.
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
        place (scriptList, margin, listTop, contentWidth, listHeight);
        const short detailsTop = static_cast<short> (listTop + listHeight + 6);
        place (nameText, margin, detailsTop, contentWidth, 20);
        place (bylineText, margin, static_cast<short> (detailsTop + 20), contentWidth, 16);
        place (summaryText, margin, static_cast<short> (detailsTop + 38), contentWidth, 48);
        place (changesLabel, margin, static_cast<short> (detailsTop + 88), 100, 18);
        place (changesValue, static_cast<short> (margin + 105), static_cast<short> (detailsTop + 88), static_cast<short> (contentWidth - 105), 18);
        const short browserTop = static_cast<short> (detailsTop + detailsHeader);
        short browserHeight = static_cast<short> (bottomTop - browserTop);
        if (browserHeight < 40) {
            browserHeight = 40;
        }
        place (readmeBrowser, margin, browserTop, contentWidth, browserHeight);

        place (resultText, margin, rowA, static_cast<short> (contentWidth - 138), 20);
        place (fixButton, static_cast<short> (width - margin - 130), static_cast<short> (rowA - 2), 130, 24);
        place (enabledCheckBox, margin, rowA, contentWidth, 18);
        place (fitsCheckBox, margin, rowA, contentWidth, 18);
        place (runButton, margin, rowB, 64, 24);
        place (stopButton, static_cast<short> (margin + 68), rowB, 64, 24);
        place (outputButton, static_cast<short> (margin + 136), rowB, 70, 24);
        place (addScriptButton, static_cast<short> (width - margin - 120), rowB, 120, 24);
        place (installButton, static_cast<short> (width - margin - 100), rowB, 100, 24);
        place (removeButton, static_cast<short> (width - margin - 100), rowB, 100, 24);
        place (updateButton, static_cast<short> (width - margin - 208), rowB, 100, 24);
        place (shareButton, margin, rowC, 150, 24);
        place (scriptsPageButton, margin, rowC, 150, 24);
        place (updateAllButton, static_cast<short> (width - margin - 80 - 4 - 110), rowC, 110, 24);
        place (closeButton, static_cast<short> (width - margin - 80), rowC, 80, 24);
    }
    LayoutTabs ();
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
        &searchLabel, &searchEdit, &scriptsTab, &availableTab, &installedTab, &updatesTab, &catalogueTimeText, &refreshButton, &categoryList,
        &categoryPopUp, &fitsCheckBox, &scriptList, &nameText, &bylineText, &summaryText, &changesLabel, &changesValue,
        &archicadLabel, &archicadValue, &tapirLabel, &tapirValue, &licenceLabel, &licenceValue, &whatIsNewTitle, &changelogText,
        &shareButton, &scriptsPageButton, &closeButton, &enabledCheckBox, &installButton, &removeButton, &updateButton,
        &updateAllButton, &readmeBrowser, &resultText, &runButton, &stopButton, &outputButton, &fixButton, &addScriptButton,
        &scriptsFolderButton, &sourcePopUp, &sortPopUp
    };
    for (DG::Item* item : allItems) {
        item->Invalidate ();
    }
}

// The tabs, side by side, of those shown: Installed only once a script is installed and Updates only when there are
// updates, or while they are selected (see RefreshTabTexts). Wide: after the search, then the catalogue's time (not
// on the Scripts tab, and only when there is room for it) or Scripts folder in its place, up to Refresh. Narrow: a
// row of their own under the search, sharing its width.
void ScriptManager::LayoutTabs ()
{
    DG::RadioButton* const tabs[] = { &scriptsTab, &availableTab, &installedTab, &updatesTab };
    const bool shown[] = { true, true, showsInstalledTab, showsUpdatesTab };
    const short wideWidths[] = { 140, 112, 108, 100 };
    short shownCount = 0;
    for (bool tabShown : shown) {
        shownCount = static_cast<short> (shownCount + (tabShown ? 1 : 0));
    }
    const short width = GetClientWidth ();
    constexpr short margin = 8;
    const short narrowWidth = static_cast<short> ((width - 2 * margin) / shownCount);
    short x = static_cast<short> (isNarrow ? margin : 240);
    for (size_t i = 0; i < 4; ++i) {
        tabs[i]->SetVisibility (shown[i]);
        if (!shown[i]) {
            continue;
        }
        const short tabWidth = isNarrow ? narrowWidth : wideWidths[i];
        tabs[i]->SetPosition (x, static_cast<short> (isNarrow ? 36 : 12));
        tabs[i]->SetSize (tabWidth, 18);
        tabs[i]->Invalidate ();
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
    catalogueTimeText.SetVisibility (GetCurrentTab () != Tab::Scripts && timeWidth >= 120);
    catalogueTimeText.Invalidate ();
    const short folderX = static_cast<short> (width - 140 > timeX ? width - 140 : timeX);
    const short folderWidth = static_cast<short> (width - 10 - folderX < 130 ? width - 10 - folderX : 130);
    scriptsFolderButton.SetPosition (folderX, 9);
    scriptsFolderButton.SetSize (static_cast<short> (folderWidth > 40 ? folderWidth : 40), 24);
    scriptsFolderButton.Invalidate ();
}

// The Scripts tab has the Source pop-up too (#3203), and Available the Sort pop-up. Wide: Source above the
// categories, which start under it; Sort at the right end of Fits this Archicad's row, above the list. Narrow: the
// categories share the row beside Refresh / Scripts folder with the sources or with Sort.
void ScriptManager::LayoutFilters ()
{
    const bool showsSources = GetCurrentTab () == Tab::Scripts;
    const bool showsSort = GetCurrentTab () == Tab::Available;
    const short height = GetClientHeight ();
    if (!isNarrow) {
        categoryList.SetPosition (10, showsSources ? 72 : 44);
        categoryList.SetSize (200, static_cast<short> (height - (showsSources ? 122 : 94)));
        sourcePopUp.SetPosition (10, 44);
        sourcePopUp.SetSize (200, 22);
        const short listWidth = static_cast<short> (GetClientWidth () - 530);
        short sortWidth = static_cast<short> (listWidth - 150 < 190 ? listWidth - 150 : 190);
        if (sortWidth < 90) {
            sortWidth = 90;
        }
        sortPopUp.SetPosition (static_cast<short> (220 + listWidth - sortWidth), 42);
        sortPopUp.SetSize (sortWidth, 22);
        fitsCheckBox.SetSize (static_cast<short> (listWidth - sortWidth - 10 > 60 ? listWidth - sortWidth - 10 : 60), 18);
    } else {
        constexpr short margin = 8;
        const short filtersWidth = static_cast<short> (GetClientWidth () - 2 * margin - 118);
        const short categoryWidth = (showsSources || showsSort) ? static_cast<short> ((filtersWidth - 4) / 2) : filtersWidth;
        categoryPopUp.SetPosition (margin, 62);
        categoryPopUp.SetSize (categoryWidth, 22);
        for (DG::PopUp* second : { &sourcePopUp, &sortPopUp }) {
            second->SetPosition (static_cast<short> (margin + categoryWidth + 4), 62);
            second->SetSize (static_cast<short> (filtersWidth - categoryWidth - 4), 22);
        }
    }
    categoryList.SetVisibility (!isNarrow);
    categoryPopUp.SetVisibility (isNarrow);
    sourcePopUp.SetVisibility (showsSources);
    sortPopUp.SetVisibility (showsSort);
    categoryList.Invalidate ();
    categoryPopUp.Invalidate ();
    sourcePopUp.Invalidate ();
    sortPopUp.Invalidate ();
    fitsCheckBox.Invalidate ();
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
    } else if (ev.GetSource () == &updateAllButton) {
        if (UpdateAll ()) {
            LoadInstalls ();
            NotifyPalette ();
        }
        RefreshAll ();
    } else if (ev.GetSource () == &installButton || ev.GetSource () == &removeButton || ev.GetSource () == &updateButton) {
        const Script* selected = GetSelectedScript ();
        if (selected == nullptr) {
            return;
        }
        // Copies: installing, updating or removing rebuilds the list the selection points into.
        const Script script = *selected;
        bool changed = false;
        if (ev.GetSource () == &removeButton) {
            changed = Remove (script);
        } else if (ev.GetSource () == &installButton) {
            changed = Install (script, script.versions.front ());
        } else {
            const ScriptVersion* update = GetUpdate (script);
            if (update != nullptr) {
                const ScriptVersion version = *update;
                changed = Install (script, version);
            }
        }
        if (changed) {
            LoadInstalls ();
            NotifyPalette ();
        }
        RefreshAll ();
    }
}

void ScriptManager::ListBoxSelectionChanged (const DG::ListBoxSelectionEvent& ev)
{
    if (ev.GetSource () == &categoryList) {
        if (isFillingCategories) {
            return;
        }
        selectedCategory = GetCategoryOfItem (categoryList.GetSelectedItem ());
        RefreshScriptList ();
    } else if (ev.GetSource () == &scriptList) {
        RefreshDetails ();
    }
}

void ScriptManager::TextEditChanged (const DG::TextEditChangeEvent&)
{
    RefreshAll ();
}

void ScriptManager::CheckItemChanged (const DG::CheckItemChangeEvent& ev)
{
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
    LayoutItems ();   // the Source pop-up is on the Scripts tab only, and the README starts higher on Available
    RefreshAll ();
}

void ScriptManager::PopUpChanged (const DG::PopUpChangeEvent& ev)
{
    if (ev.GetSource () == &sourcePopUp) {
        if (isFillingSourcePopUp) {
            return;
        }
        const short item = sourcePopUp.GetSelectedItem ();
        selectedSource = item >= 2 && static_cast<UIndex> (item - 2) < localSources.GetSize ()
            ? localSources[static_cast<UIndex> (item - 2)]
            : GS::EmptyUniString;
        // The categories count only the scripts of the selected source
        RefreshCategoryList ();
        RefreshScriptList ();
        return;
    }
    if (ev.GetSource () == &sortPopUp) {
        const short item = sortPopUp.GetSelectedItem ();
        sortOrder = item == 2 ? SortOrder::Category : item == 3 ? SortOrder::Author : item == 4 ? SortOrder::Updated : SortOrder::Name;
        RefreshScriptList ();
        return;
    }
    if (ev.GetSource () != &categoryPopUp || isFillingCategories) {
        return;
    }
    selectedCategory = GetCategoryOfItem (categoryPopUp.GetSelectedItem ());
    isFillingCategories = true;
    categoryList.SelectItem (categoryPopUp.GetSelectedItem ());
    isFillingCategories = false;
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
