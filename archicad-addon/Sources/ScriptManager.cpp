#include <chrono>
#include <fstream>
#include <cstdlib>
#include "ScriptManager.hpp"
#include "AddOnLanguage.hpp"
#include "AddOnIds.hpp"
#include "SettingsDialog.hpp"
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
#include "DGFileDialog.hpp"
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
    { "utilities", "language.py" },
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
static constexpr short ScriptAuthorTab = 7;    // the author and the date of the newest version, on both tabs
static constexpr short ScriptUpdatedTab = 8;
static constexpr short ScriptCreatedTab = 9;   // the day of the first version
static constexpr short ScriptPlusTab = 10;     // the + at the end of the header: the columns to add
static constexpr short ScriptColumnCount = 10;
static constexpr short PlusColumnWidth = 24;
static constexpr short AuthorColumnWidth = 120;
static constexpr short UpdatedColumnWidth = 85;
// The widths of the author, updated and created columns, as dragged (0: the default). Not saved yet.
static short draggedAuthorWidth = 0;
static short draggedUpdatedWidth = 0;
static short draggedCreatedWidth = 0;
// The columns shown, by their index; the eye, the star and the name always are. Not saved yet.
// At first only what matters most: Marketplace the status, Installed the source. The others are behind the + of the header
// (and the filters and the details have them).
static bool IsColumnShownAtFirst (bool onMine, short column)
{
    return column < ScriptSecondTab || column == ScriptPlusTab || column == (onMine ? ScriptSecondTab : ScriptThirdTab);
}
static bool scriptColumnShown[ScriptColumnCount + 1] = { true, true, true, true, false, true, false, false, false, false, true };
static bool mineColumnShown[ScriptColumnCount + 1] = { true, true, true, true, true, false, false, false, false, false, true };
static bool* ShownColumnsOf (bool onMine)
{
    return onMine ? mineColumnShown : scriptColumnShown;
}
// The columns shown as palette.json keeps them, a bit for each; the last bit says that they were set
static Int32 ColumnsToBits (bool onMine)
{
    Int32 bits = 1 << 30;
    for (short column = ScriptSecondTab; column <= ScriptCreatedTab; ++column) {
        bits |= ShownColumnsOf (onMine)[column] ? 1 << column : 0;
    }
    return bits;
}
static void ColumnsFromBits (bool onMine, Int32 bits)
{
    if ((bits & (1 << 30)) == 0) {
        return;
    }
    for (short column = ScriptSecondTab; column <= ScriptCreatedTab; ++column) {
        ShownColumnsOf (onMine)[column] = (bits & (1 << column)) != 0;
    }
}
static constexpr short StarColumnWidth = 22;
static constexpr short EyeColumnWidth = 24;
// The window cannot be made smaller than this, nor narrower than its open side bars and the list need (LeastClientWidth).
static constexpr short MinHeight = 560;

// What a dragged width keeps (#4399): the details column and the script list at least, and the list's name column and
// its other columns.
static constexpr short MinDetailsWidth = 220;
static constexpr short MinListWidth = 350;   // the Palette's bar, its buttons never cut
static constexpr short MinNameColumnWidth = 80;
static constexpr short MinColumnWidth = 40;

static constexpr short DefaultDetailsWidth = 300;

// The filters' column, which the splitter on its right changes: 200 at first.
static constexpr short DefaultFiltersWidth = 200;
static constexpr short MinFiltersWidth = 150;

// What a side bar keeps when the window gets narrower: its own width, or the dragged one when that is less
static short LeastBarWidth (short saved, short own, short least)
{
    return std::max (least, saved > 0 && saved < own ? saved : own);
}

bool KeepWindowOnScreen (void* window);   // TapirPaletteResize.cpp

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
    return GetLocalizedString (ID_SCRIPT_MANAGER_STRINGS, index);   // the add-on's language, else English (#4400)
}

static GS::UniString PaletteText (Int32 index)
{
    return GetLocalizedString (ID_PALETTE_STRINGS, index);
}

static GS::UniString UpdateText (Int32 index)
{
    return GetLocalizedString (ID_AUTOUPDATE_STRINGS, index);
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
enum LocalMenuCommand : ULong {
    RunCommand = 1,
    StopCommand,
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
    NewScriptMenuCommand,   // the + button's New script
    AddRepositoryCommand,
    OpenScriptsFolderCommand,
    OpenFolderCommand,     // Open this folder, in the Add script menu of a folder's tab
    NewFolderTabCommand,
    AddFolderTabCommand,
    ResetColumnsCommand,   // the list's right-click menu on either tab (#4399)
    UpdateSelectedCommand,   // the menu of several selected scripts (#4431)
    FavouriteCommand,
    UnfavouriteCommand,
    ToggleColumnFirstCommand   // + the column's index shows or hides it
};

static void OpenWebpage (const GS::UniString& webpage);

// The help under the filters: what a look at the page does not tell
GS::UniString ScriptManager::PageHintText () const
{
#ifdef WINDOWS
    const GS::UniString click = ManagerText (ID_SCRIPT_MANAGER_STRINGS_CTRL_CLICK);
#else
    const GS::UniString click = ManagerText (ID_SCRIPT_MANAGER_STRINGS_CMD_CLICK);
#endif
    if (isOnPaletteTab) {
        return ManagerText (ID_SCRIPT_MANAGER_STRINGS_HINT_PALETTE_MOVE) + "\n" + ManagerText (ID_SCRIPT_MANAGER_STRINGS_HINT_PALETTE_RENAME);
    }
    if (!folderTab.IsEmpty ()) {
        return ManagerText (ID_SCRIPT_MANAGER_STRINGS_HINT_FOLDER);
    }
    if (GetCurrentTab () == Tab::Mine) {
        return ManagerText (ID_SCRIPT_MANAGER_STRINGS_HINT_INSTALLED_EYE) + "\n" + ManagerText (ID_SCRIPT_MANAGER_STRINGS_HINT_INSTALLED_MENU);
    }
    return GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_HINT_MARKETPLACE_SEVERAL), click.ToPrintf ()) + "\n" + GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_HINT_MARKETPLACE_FILTERS), click.ToPrintf ());
}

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
            authorOS.Get ("sponsors", script.authorSponsors);
        }
        scriptOS.Get ("license", script.license);
        scriptOS.Get ("entry", script.entry);
        scriptOS.Get ("changes", script.changes);
        scriptOS.Get ("screenshots", script.screenshots);
        scriptOS.Get ("readmeLanguages", script.readmeLanguages);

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
        // The listing's texts in the language of Tapir > Settings > Language (#4694), where it has them:
        // "translations": {"FRA": {"name", "summary", "changelog": {"<version>": "..."}}}. The English ones otherwise.
        const GS::UniString& languageCode = GetAddOnLanguageCode ();
        GS::ObjectState translationsOS;
        GS::ObjectState translationOS;
        if (!languageCode.IsEmpty () && scriptOS.Get ("translations", translationsOS) &&
            translationsOS.Get (languageCode.ToCStr (CC_UTF8).Get (), translationOS)) {
            GS::UniString text;
            if (translationOS.Get ("name", text) && !text.IsEmpty ()) {
                script.name = text;
            }
            if (translationOS.Get ("summary", text) && !text.IsEmpty ()) {
                script.summary = text;
            }
            GS::ObjectState changelogOS;
            if (translationOS.Get ("changelog", changelogOS)) {
                for (ScriptManager::ScriptVersion& version : script.versions) {
                    if (changelogOS.Get (version.version.ToCStr (CC_UTF8).Get (), text) && !text.IsEmpty ()) {
                        version.changelog = text;
                    }
                }
            }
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

// The tab fields of the Palette tab's list
static constexpr short PaletteDragTab = 1;   // the handle that drags the row
static constexpr short PaletteFoldTab = 2;   // a folder's triangle: a click folds or unfolds it
static constexpr short PaletteNameTab = 3;
static constexpr short PaletteSourceTab = 4;   // Original name, when the script was renamed
static constexpr short PaletteShortcutTab = 5;   // its shortcut's green badge, as on Installed
static constexpr short PaletteCategoryTab = 6;
static constexpr short PalettePlusTab = 7;   // once a folder's +; now only the room at the end (New folder is a button)
static constexpr short PaletteTabCount = 7;
static constexpr short PaletteShortcutWidth = 72;
static constexpr short PaletteDragWidth = 22;
static constexpr short PaletteFoldWidth = 16;
static constexpr short PaletteNameLeft = PaletteDragWidth + PaletteFoldWidth;
static constexpr short PalettePlusWidth = 4;
// The wide layout's spacing, the same everywhere: the window's margins, the gaps between its
// three parts, between the search and the filters and above the bottom row; the rows of the details and the buttons
// side by side have smaller gaps of their own
static constexpr short Spacing = 20;
static constexpr short RowGap = 6;
static constexpr short ButtonGap = 8;
static constexpr short TopBarHeight = 48;      // the logo, the tabs, the search and Add script...
static constexpr short BottomLineHeight = 40;  // the count, the updates, Undo, Refresh and Settings
static constexpr short PaneTop = TopBarHeight + 14;   // the top of the three parts
static constexpr short SideBarFiltersTop = PaneTop + 24 + RowGap + 24 + ButtonGap;   // under the search and Add script...
static constexpr short StripButtonSize = 32;   // a folded side bar is a strip of icon buttons, and the button that folds one is as large

static short PaneBottom (short height)      // the bottom of the three parts, above the line along the window's bottom
{
    return static_cast<short> (height - BottomLineHeight - 12);
}

static short DetailsBottom (short height)
{
    return static_cast<short> (PaneBottom (height) - StripButtonSize - ButtonGap);
}
static constexpr short MarketButtonWidth = 120;   // Install / Update, then Uninstall (96), at the top of Marketplace's list
static short BottomRowY (short height)      // the 24 pixels of the line along the window's bottom
{
    return static_cast<short> (height - BottomLineHeight + 8);
}
static constexpr short PaletteHeaderHeight = 20;

// A button's icon goes while the button cannot be used: with an icon DG draws it as if it could
static void SetIconWhenEnabled (DG::Button& button, short iconId)
{
    button.SetIcon (button.IsEnabled () ? DG::Icon (ACAPI_GetOwnResModule (), iconId) : DG::Icon ());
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
        if (palette.IsShortcutSetByPolicy (slot)) {
            continue;   // the office policy's slot follows the policy, read again with the scripts (#4422)
        }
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

// The README of the add-on's language (#4694), README.<CODE>.md, when the listing has one; else README.md.
static GS::UniString ReadmeFileName (const GS::Array<GS::UniString>& readmeLanguages)
{
    const GS::UniString& languageCode = GetAddOnLanguageCode ();
    if (!languageCode.IsEmpty () && readmeLanguages.Contains (languageCode)) {
        return GS::UniString ("README.") + languageCode + ".md";
    }
    return GS::UniString ("README.md");
}

static GS::UniString BuildReadmePage (const GS::UniString& folder, const GS::UniString& readmeFile, const GS::Array<GS::UniString>& screenshots)
{
    // The same folder on the other host (MirrorUrl, which needs a file's address), where the page reads the README and
    // each screenshot from when the first host fails (#4054). Empty when there is none.
    const GS::UniString readmeName = GS::UniString ("/") + readmeFile;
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
        "var readmeFile = " + ToJavaScriptString (readmeFile) + ";"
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
        "  request.open ('GET', base + '/' + readmeFile);"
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

// The day the script came out: its first version's, else the oldest day a version has.
static GS::UniString CreatedDay (const ScriptManager::Script& script)
{
    for (auto it = script.versions.rbegin (); it != script.versions.rend (); ++it) {
        if (!it->date.IsEmpty ()) {
            return it->date;
        }
    }
    return GS::EmptyUniString;
}

// A day of the catalogue (YYYY-MM-DD) as how long ago: today, yesterday, days up to 13,
// weeks up to two months, then months and years. The list's tooltip gives the day itself; the sort uses the day.
static GS::UniString RelativeDay (const GS::UniString& day)
{
    int year = 0;
    int month = 0;
    int dayOfMonth = 0;
    if (day.IsEmpty () || std::sscanf (day.ToCStr (CC_UTF8).Get (), "%d-%d-%d", &year, &month, &dayOfMonth) != 3) {
        return day;
    }
    std::tm then {};
    then.tm_year = year - 1900;
    then.tm_mon = month - 1;
    then.tm_mday = dayOfMonth;
    then.tm_hour = 12;
    const std::time_t thenTime = std::mktime (&then);
    std::time_t now = std::time (nullptr);
    std::tm today = *std::localtime (&now);
    today.tm_hour = 12;
    today.tm_min = 0;
    today.tm_sec = 0;
    now = std::mktime (&today);
    if (thenTime == static_cast<std::time_t> (-1)) {
        return day;
    }
    const long days = static_cast<long> (std::difftime (now, thenTime) / 86400.0 + 0.5);
    if (days < 0) {
        return day;
    }
    if (days == 0) {
        return ManagerText (ID_SCRIPT_MANAGER_STRINGS_DAY_TODAY);
    }
    if (days == 1) {
        return ManagerText (ID_SCRIPT_MANAGER_STRINGS_DAY_YESTERDAY);
    }
    if (days <= 13) {
        return GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_DAYS_AGO), static_cast<int> (days));
    }
    if (days < 61) {
        return GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_WEEKS_AGO), static_cast<int> (days / 7));
    }
    if (days < 730) {
        const int months = static_cast<int> (days / 30);
        return GS::UniString::Printf (ManagerText (months == 1 ? ID_SCRIPT_MANAGER_STRINGS_MONTH_AGO : ID_SCRIPT_MANAGER_STRINGS_MONTHS_AGO), months);
    }
    return GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_YEARS_AGO), static_cast<int> (days / 365));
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
static constexpr DGUserData FilterCompatible = 11;   // Marketplace's availability group
static constexpr DGUserData FilterVisible = 13;   // Installed's scripts shown in the palette
static constexpr DGUserData FilterIncompatible = 14;   // not made for this Archicad or Tapir
static constexpr DGUserData FilterAllAvailability = 15;
static constexpr DGUserData FilterInstalled = 16;   // Marketplace's installed scripts
static constexpr DGUserData FilterAllCreators = 17;   // Marketplace's creators, a group of the filter list (wide)
static constexpr DGUserData FilterSpacer = 18;   // the empty row between two groups (wide)
// The Palette tab's filters: its folders and two statuses
static constexpr DGUserData PaletteFilterAllFolders = 9000;
static constexpr DGUserData PaletteFilterAllStatuses = 9001;
static constexpr DGUserData PaletteFilterRenamed = 9002;
static constexpr DGUserData PaletteFilterShortcut = 9003;
static constexpr DGUserData PaletteFilterFolderFirst = 9100;
static constexpr DGUserData PaletteFilterAllCategories = 9004;
static constexpr DGUserData PaletteFilterCategoryFirst = 9200;
static constexpr DGUserData FilterCreatorFirst = 3000;   // the creators of filterCreators   // the All row of Compatible and Incompatible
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

ULong ShowMenuAtMouse (const std::vector<std::pair<ULong, GS::UniString>>& items, const std::vector<ULong>& checked, const std::vector<ULong>& disabled)
{
    DG::Menu menu ("-");
    DG::CommandTable commandTable;
    for (const auto& item : items) {
        if (item.first == 0) {
            menu.AddMenuItem (DG::MenuSeparatorItem ());
            continue;
        }
        const DG::Command command (item.first, TapirDeveloperId, TapirLocalId);
        DG::CommandDescriptor* const descriptor = new DG::CommandDescriptor (command, item.second);
        if (std::find (checked.begin (), checked.end (), item.first) != checked.end ()) {
            descriptor->Check ();
        }
        if (std::find (disabled.begin (), disabled.end (), item.first) != disabled.end ()) {
            descriptor->Disable ();
        }
        commandTable.Add (command, descriptor);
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
        : DG::ModalDialog (GetLocalizedResModule (), ID_SCRIPT_MANAGER_INPUT_DIALOG, ACAPI_GetOwnResModule ())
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
    : DG::Palette (GetLocalizedResModule (), ID_SCRIPT_MANAGER, ACAPI_GetOwnResModule (), paletteGuid)   // its language's dialog (#4400)
    , searchEdit (GetReference (), ID_SCRIPT_MANAGER_SEARCH)
    , searchLabel (GetReference (), ID_SCRIPT_MANAGER_SEARCH_LABEL)
#ifdef ServerMainVers_2700
    , searchBox (GetReference (), DG::Rect (10, 10, 230, 32), ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEARCH_HINT))
#else
    , searchBox (searchEdit)
#endif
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
    // Transparent, so the gaps between the parts stay empty; they are still dragged
    , detailsSplitter (GetReference (), DG::Rect (0, 0, 6, 100), DG::Splitter::Vertical, DG::Splitter::Transparent)   // LayoutItems places it
    , filtersSplitter (GetReference (), DG::Rect (0, 0, 6, 100), DG::Splitter::Vertical, DG::Splitter::Transparent)
    // The Palette tab's items, in the radio group of the two tabs; LayoutTabs and LayoutPaletteTab place them
    , paletteTab (GetReference (), DG::Rect (0, 0, 140, 18), 1)
    , paletteList (GetReference (), DG::Rect (0, 0, 200, 200), DG::ListBox::VScroll, DG::ListBox::PartialItems, DG::ListBox::Header, 20, DG::ListBox::NoFrame)   // no frame, as the other lists
    , paletteFolderLabel (GetReference (), DG::Rect (0, 0, 160, 18))
    , paletteFolderEdit (GetReference (), DG::Rect (0, 0, 160, 22), 128)
    , paletteNewFolderButton (GetReference (), DG::Rect (0, 0, 160, 24))
    , paletteRenameButton (GetReference (), DG::Rect (0, 0, 160, 24))
    , paletteDeleteFolderButton (GetReference (), DG::Rect (0, 0, 160, 24))
    , paletteUpButton (GetReference (), DG::Rect (0, 0, 160, 24))
    , paletteDownButton (GetReference (), DG::Rect (0, 0, 160, 24))
    , paletteMoveLabel (GetReference (), DG::Rect (0, 0, 160, 18))
    , paletteMovePopUp (GetReference (), DG::Rect (0, 0, 160, 22), 80, 3)
    , paletteResetButton (GetReference (), DG::Rect (0, 0, 160, 24))
    , paletteHintText (GetReference (), DG::Rect (0, 0, 400, 32))
    , paletteInlineEdit (GetReference (), DG::Rect (0, 0, 160, 20), 128)
    , paletteNameLabel (GetReference (), DG::Rect (0, 0, 100, 18))
    , paletteNameEdit (GetReference (), DG::Rect (0, 0, 160, 22), 128)
    , railBackground (GetReference (), DG::Rect (0, 0, 64, 100))
    , railMarketplaceCell (GetReference (), DG::Rect (0, 0, 64, 24), DG::StaticText::NoFrame, DG::StaticText::VCenter)
    , railInstalledCell (GetReference (), DG::Rect (0, 0, 64, 24), DG::StaticText::NoFrame, DG::StaticText::VCenter)
    , railPaletteCell (GetReference (), DG::Rect (0, 0, 64, 24), DG::StaticText::NoFrame, DG::StaticText::VCenter)
    , railSettingsCell (GetReference (), DG::Rect (0, 0, 64, 24), DG::StaticText::NoFrame, DG::StaticText::VCenter)
    , railAddCell (GetReference (), DG::Rect (0, 0, 64, 24), DG::StaticText::NoFrame, DG::StaticText::VCenter)
    , railRefreshCell (GetReference (), DG::Rect (0, 0, 64, 24), DG::StaticText::NoFrame, DG::StaticText::VCenter)
    , railAccent (GetReference (), DG::Rect (0, 0, 2, 54))
    , railContourTop (GetReference (), DG::Rect (0, 0, 10, 2))
    , railContourBottom (GetReference (), DG::Rect (0, 0, 10, 2))
    , railLineTop (GetReference (), DG::Rect (0, 0, 2, 10))
    , railLineBottom (GetReference (), DG::Rect (0, 0, 2, 10))
    , railMarketplaceIcon (GetReference (), DG::Rect (0, 0, 24, 24))
    , railInstalledIcon (GetReference (), DG::Rect (0, 0, 24, 24))
    , railPaletteIcon (GetReference (), DG::Rect (0, 0, 24, 24))
    , railSettingsIcon (GetReference (), DG::Rect (0, 0, 24, 24))
    , railAddIcon (GetReference (), DG::Rect (0, 0, 24, 24))
    , railRefreshIcon (GetReference (), DG::Rect (0, 0, 24, 24))
    , railLogo (GetReference (), DG::Rect (0, 0, 40, 40))
    , plusButton (GetReference (), DG::Rect (0, 0, 28, 24))
    , reportLink (GetReference (), DG::Rect (0, 0, 130, 18), DG::StaticText::NoFrame, DG::StaticText::VCenter)
    , tabLine (GetReference (), DG::Rect (0, 0, 48, 3))
    , folderIcon (GetReference (), DG::Rect (0, 0, 16, 16))
    , reportIcon (GetReference (), DG::Rect (0, 0, 16, 16))
    , shareOwnButton (GetReference (), DG::Rect (0, 0, 90, 24))
    , folderTabCross (GetReference (), DG::Rect (0, 0, 18, 18), DG::StaticText::NoFrame, DG::StaticText::VCenter)
    , folderTabPlus (GetReference (), DG::Rect (0, 0, 24, 24))
    , searchStripButton (GetReference (), DG::Rect (0, 0, 32, 32))
    , filtersFoldButton (GetReference (), DG::Rect (0, 0, 24, 24))
    , detailsFoldButton (GetReference (), DG::Rect (0, 0, 24, 24))
    , maximiseButton (GetReference (), DG::Rect (0, 0, 24, 24))
    , minimiseButton (GetReference (), DG::Rect (0, 0, 24, 24))
    , folderLink (GetReference (), DG::Rect (0, 0, 130, 18), DG::StaticText::NoFrame, DG::StaticText::VCenter)
    , addButton (GetReference (), DG::Rect (0, 0, 110, 24))
    , severalHideButton (GetReference (), DG::Rect (0, 0, 120, 24))
    , severalFavouriteButton (GetReference (), DG::Rect (0, 0, 120, 24))
    , sponsorLink (GetReference (), DG::Rect (0, 0, 180, 18), DG::StaticText::NoFrame, DG::StaticText::VCenter)
    , shortcutInfoText (GetReference (), DG::Rect (0, 0, 200, 32), DG::StaticText::NoFrame, DG::StaticText::VTop)
    , recapText (GetReference (), DG::Rect (0, 0, 200, 18), DG::StaticText::NoFrame, DG::StaticText::VCenter)
    , activeFiltersText (GetReference (), DG::Rect (0, 0, 200, 18), DG::StaticText::NoFrame, DG::StaticText::VCenter, DG::StaticText::EndTruncate)
    , clearFiltersCross (GetReference (), DG::Rect (0, 0, 20, 20), DG::StaticText::NoFrame, DG::StaticText::VCenter)
{
    SetGrowType (DG::Dialog::HVGrow);
    SetMinClientSize (LeastClientWidth (), MinHeight);
    // The shortcut slots as six boxes, in place of the Shortcut pop-up (wide). First: the layout and the details below use them
    for (short slot = 0; slot < ShortcutBoxCount; ++slot) {
        shortcutBoxes[slot].reset (new DG::IconButton (GetReference (), DG::Rect (0, 0, 24, 24),
#ifdef ServerMainVers_2900
            DG::IconButton::SquaredEdge,
#else
            DG::IconButton::BevelEdge,   // SquaredEdge is Archicad 29's
#endif
            DG::IconButton::NoFrame));
        shortcutBoxes[slot]->SetIcon (DG::Icon (ACAPI_GetOwnResModule (), static_cast<short> (ID_SCRIPTMANAGER_SHORTCUT_FREE1_ICON + slot)));
        shortcutBoxes[slot]->Hide ();
        shortcutBoxes[slot]->Attach (*this);
    }
    paletteNameClear.reset (new DG::IconButton (GetReference (), DG::Rect (0, 0, 22, 22),
#ifdef ServerMainVers_2900
        DG::IconButton::SquaredEdge,
#else
        DG::IconButton::BevelEdge,   // SquaredEdge is Archicad 29's
#endif
        DG::IconButton::NoFrame));
    paletteNameClear->SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_CLEAR_ICON));
    paletteNameClear->Hide ();
    paletteNameClear->Attach (*this);
    // The folders' tabs: before the first layout too
    for (FolderTabItems& tab : folderTabs) {
        tab.cell.reset (new DG::CenterText (GetReference (), DG::Rect (0, 0, 64, 24), DG::StaticText::NoFrame, DG::StaticText::VCenter, DG::StaticText::EndTruncate));
        tab.icon.reset (new DG::IconItem (GetReference (), DG::Rect (0, 0, 24, 24)));
        tab.cell->SetFontSize (DG::Font::Large);
        tab.cell->Attach (*this);
        tab.icon->Attach (*this);
        tab.cell->Hide ();
        tab.icon->Hide ();
    }

    // What was uninstalled or deleted in an earlier session cannot be undone any more (see UndoAction). This runs once
    // per Archicad session: the add-on is preloaded (APIAddon_Preload) and stays loaded, closing the window only hides
    // it, and Release, the only place that drops the instance, runs from FreeData when Archicad quits.
    IO::fileSystem.Delete (MarketplaceInstalls::GetRemovedScriptsFolder ());

    scriptsTab.Select ();
    fitsCheckBox.Uncheck ();   // Compatible is a filter of its own group, selected at start
    getSelection.codes.push_back (FilterCompatible);

    // The Palette tab's items, hidden until it is chosen.
    {
        DG::Item* const paletteItems[] = {
            &paletteList, &paletteFolderLabel, &paletteFolderEdit, &paletteNewFolderButton, &paletteRenameButton,
            &paletteDeleteFolderButton, &paletteUpButton, &paletteDownButton, &paletteMoveLabel, &paletteMovePopUp,
            &paletteResetButton, &paletteHintText, &paletteInlineEdit
        };
        for (DG::Item* item : paletteItems) {
            item->Hide ();
        }
        DG::ItemFontProperty* const fontItems[] = {
            &paletteTab, &paletteList, &paletteFolderLabel, &paletteFolderEdit, &paletteNewFolderButton, &paletteRenameButton,
            &paletteDeleteFolderButton, &paletteUpButton, &paletteDownButton, &paletteMoveLabel, &paletteMovePopUp,
            &paletteResetButton, &paletteHintText, &paletteInlineEdit
        };
        for (DG::ItemFontProperty* item : fontItems) {
            item->SetFontSize (DG::Font::Large);
            item->SetFontStyle (DG::Font::Plain);
        }
        paletteTab.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_PAGE_PALETTE));
        railMarketplaceIcon.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_TAB_MARKETPLACE_ICON));
        railPaletteIcon.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_TAB_PALETTE_ICON));
        railSettingsIcon.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_SMALL_SETTINGS_ICON));
        railAddIcon.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_ADD_SCRIPT_ICON));
        railRefreshIcon.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_SMALL_REFRESH_ICON));
        railLogo.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_RAIL_LOGO));
        plusButton.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_PLUS_ICON));
        // The rows of the scripts' tables a little apart
        scriptList.SetItemHeight (22);
        paletteList.SetItemHeight (22);
        railMarketplaceCell.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_PAGE_MARKETPLACE));
        railInstalledCell.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_PAGE_INSTALLED));
        railPaletteCell.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_PAGE_PALETTE));
        railSettingsCell.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SETTINGS_LINK));
        addButton.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_ADD_SCRIPT_BUTTON));
        railAddCell.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_ADD_SCRIPTS));
        railRefreshCell.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REFRESH));
        DG::CenterText* const railCells[] = { &railMarketplaceCell, &railInstalledCell, &railPaletteCell, &railSettingsCell, &railAddCell, &railRefreshCell };
        for (DG::CenterText* cell : railCells) {
            cell->SetFontSize (cell == &railSettingsCell || cell == &railRefreshCell ? DG::Font::Small : DG::Font::Large);
        }
        railSettingsCell.SetTextColor (LinkTextColor ());
        railRefreshCell.SetTextColor (LinkTextColor ());
        tabLine.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_TAB_LINE));
        folderIcon.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_SMALL_FOLDER_ICON));
        reportIcon.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_SMALL_REPORT_ICON));
        addButton.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_SMALL_ADD_ICON));
        paletteFolderLabel.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_FOLDER_NAME));
        paletteNewFolderButton.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_NEW_FOLDER));
        paletteRenameButton.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_RENAME_FOLDER));
        paletteDeleteFolderButton.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_DELETE_FOLDER));
        paletteUpButton.SetText (GS::UniString ("\xE2\x86\x91 ", CC_UTF8) + ManagerText (ID_SCRIPT_MANAGER_STRINGS_MOVE_UP));
        paletteDownButton.SetText (GS::UniString ("\xE2\x86\x93 ", CC_UTF8) + ManagerText (ID_SCRIPT_MANAGER_STRINGS_MOVE_DOWN));
        paletteMoveLabel.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_MOVE_TO));
        paletteResetButton.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_RESET_ORDER));
        // Two short lines under the filters; the rest in their tooltip
        paletteHintText.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_HINT_PALETTE_MOVE) + "\n" + ManagerText (ID_SCRIPT_MANAGER_STRINGS_HINT_PALETTE_RENAME));
        EnableIdleEvent ();   // the list is made again after a drag
        // The name the palette shows for the selected script, in its details
        paletteNameLabel.SetFontSize (DG::Font::Large);
        paletteNameLabel.SetFontStyle (DG::Font::Plain);
        paletteNameEdit.SetFontSize (DG::Font::Large);
        paletteNameEdit.SetFontStyle (DG::Font::Plain);
        paletteNameLabel.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_DISPLAY_NAME));
        paletteNameLabel.Hide ();
        paletteNameEdit.Hide ();
        paletteList.SetTabFieldCount (PaletteTabCount);
        paletteList.SetHeaderSynchronState (false);
        paletteList.SetHeaderItemCount (PaletteTabCount);
        paletteList.EnableMouseMoveEvent ();   // so the handle shows the drag cursor
        paletteList.SetTabFieldProperties (PaletteDragTab, 0, 22, DG::ListBox::Center, DG::ListBox::NoTruncate, false);
        paletteList.SetTabFieldProperties (PaletteFoldTab, 22, 38, DG::ListBox::Center, DG::ListBox::NoTruncate, false);
        paletteList.SetTabFieldProperties (PaletteNameTab, 38, 120, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
        paletteList.SetTabFieldProperties (PaletteSourceTab, 120, 160, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
        paletteList.SetTabFieldProperties (PaletteShortcutTab, 160, 232, DG::ListBox::Left, DG::ListBox::NoTruncate, false);
        paletteList.SetTabFieldProperties (PaletteCategoryTab, 232, 272, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
        paletteList.SetTabFieldProperties (PalettePlusTab, 272, 276, DG::ListBox::Center, DG::ListBox::NoTruncate, false);
        paletteHintText.SetFontSize (DG::Font::Small);
        paletteHintText.SetTextColor (Gfx::Color (0x80, 0x80, 0x80));
    }

    licenceLabelText = licenceLabel.GetText ();
    installLabelText = installButton.GetText ();
    keepLabelText = keepCheckBox.GetText ();
    scriptsPageButton.Hide ();
    undoText.Hide ();
    undoButton.Hide ();

    // The filters: the sources or the categories, each with their number beside it (RefreshFilterList fills them).
    categoryList.SetTabFieldCount (2);
    creatorList.SetTabFieldCount (2);
    LayoutFilterColumns ();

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
    paletteList.SetHelpStyle (DG::ListBox::HSForItem);  // a name cut short, in full
    // The scripts of the Tapir Palette are listed first, and the installed ones even when no catalogue can be loaded.
    localActions = TapirPalette::Instance ().GetLocalScriptActions ();
    // The widths the user dragged in an earlier session (#4399).
    if (localActions.paletteState != nullptr) {
        const PaletteState& state = localActions.paletteState ();
        savedDetailsWidth = state.ManagerDetailsWidth ();
        savedFiltersWidth = state.ManagerFiltersWidth ();
        filtersFolded = state.IsManagerFiltersFolded ();
        detailsFolded = state.IsManagerDetailsFolded ();
        ColumnsFromBits (true, state.ManagerColumns (true));
        ColumnsFromBits (false, state.ManagerColumns (false));
        savedPaletteSourceWidth = state.ManagerPaletteSourceWidth ();
        savedPaletteCategoryWidth = state.ManagerPaletteCategoryWidth ();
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
#ifdef ServerMainVers_2700
    searchBox.Attach (*this);
#endif
    searchEdit.Hide ();
    searchLabel.Hide ();
    searchBox.SetVisibility (!filtersFolded);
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
    plusButton.Attach (*this);
    reportLink.Attach (*this);
    folderLink.Attach (*this);
    minimiseButton.Attach (*this);
    maximiseButton.Attach (*this);
    filtersFoldButton.Attach (*this);
    searchStripButton.Attach (*this);
    searchStripButton.Hide ();
    folderTabCross.SetText (GS::UniString ("\xC3\x97", CC_UTF8));
    folderTabCross.SetFontSize (DG::Font::Large);
    folderTabCross.Attach (*this);
    folderTabCross.Hide ();
    folderTabPlus.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_SMALL_ADD_ICON));
    folderTabPlus.Attach (*this);
    folderTabPlus.Hide ();
    shareOwnButton.Attach (*this);
    shareOwnButton.Hide ();
    detailsFoldButton.Attach (*this);
    filtersFoldButton.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_SMALL_PANEL_LEFT_ICON));
    detailsFoldButton.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_SMALL_PANEL_RIGHT_ICON));
    minimiseButton.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_SMALL_MINIMISE_ICON));
    folderIcon.Attach (*this);
    reportIcon.Attach (*this);
    folderIcon.Hide ();
    reportIcon.Hide ();
    SetLinkStyle (folderLink, true);
    folderLink.Hide ();
    addButton.Attach (*this);
    severalHideButton.Attach (*this);
    severalFavouriteButton.Attach (*this);
    severalHideButton.Hide ();
    severalFavouriteButton.Hide ();
    reportLink.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REPORT_LINK));
    SetLinkStyle (reportLink, true);
    reportLink.Hide ();
    sponsorLink.Attach (*this);
    sponsorLink.SetText (LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_SPONSOR_LINK));
    SetLinkStyle (sponsorLink, true);
    sponsorLink.Hide ();
    shortcutInfoText.SetTextColor (Gfx::Color (0x80, 0x80, 0x80));
    shortcutInfoText.Hide ();
    recapText.SetFontSize (DG::Font::Small);
    recapText.SetTextColor (Gfx::Color (0x80, 0x80, 0x80));
    recapText.Hide ();
    // The filters' button, title, Clear filters and the chosen filters in the bar
    activeFiltersText.Attach (*this);
    activeFiltersText.SetFontSize (DG::Font::Small);
    activeFiltersText.SetTextColor (Gfx::Color (0x80, 0x80, 0x80));
    activeFiltersText.Hide ();
    clearFiltersCross.Attach (*this);
    clearFiltersCross.SetText (GS::UniString ("\xC3\x97", CC_UTF8));   // x
    clearFiltersCross.SetFontSize (DG::Font::Large);
    clearFiltersCross.SetFontStyle (DG::Font::Bold);
    clearFiltersCross.SetTextColor (Gfx::Color (0x00, 0x00, 0x00));
    clearFiltersCross.Hide ();
    categoryList.SetHelpStyle (DG::ListBox::HSForItem);   // a source's whole address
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
    filtersSplitter.Attach (*this);
    // The Palette tab
    paletteTab.Attach (*this);
    railMarketplaceCell.Attach (*this);
    railInstalledCell.Attach (*this);
    railPaletteCell.Attach (*this);
    railSettingsCell.Attach (*this);
    railAddCell.Attach (*this);
    railRefreshCell.Attach (*this);
    railMarketplaceIcon.Attach (*this);
    railInstalledIcon.Attach (*this);
    railPaletteIcon.Attach (*this);
    railSettingsIcon.Attach (*this);
    railAddIcon.Attach (*this);
    railRefreshIcon.Attach (*this);
    paletteList.Attach (*this);
    paletteInlineEdit.Attach (*this);
    paletteNameEdit.Attach (*this);
    paletteNewFolderButton.Attach (*this);
    paletteRenameButton.Attach (*this);
    paletteDeleteFolderButton.Attach (*this);
    paletteUpButton.Attach (*this);
    paletteDownButton.Attach (*this);
    paletteMovePopUp.Attach (*this);
    paletteResetButton.Attach (*this);

    // A script that was started from the bar, a shortcut or this window changes the result line shown here.
    ScriptRunResults::Instance ().SetChangedHandler ([this] () { ShowRunResult (); });

    // Without this DG sends no drag and drop events, and a .py file dropped on the Installed tab's list does nothing
    EnableDragAndDropEvent ();

    BeginEventProcessing ();
}

ScriptManager::~ScriptManager ()
{
    ScriptRunResults::Instance ().SetChangedHandler (nullptr);
    paletteTab.Detach (*this);
    railMarketplaceCell.Detach (*this);
    railInstalledCell.Detach (*this);
    railPaletteCell.Detach (*this);
    railSettingsCell.Detach (*this);
    railAddCell.Detach (*this);
    railRefreshCell.Detach (*this);
    railMarketplaceIcon.Detach (*this);
    railInstalledIcon.Detach (*this);
    railPaletteIcon.Detach (*this);
    railSettingsIcon.Detach (*this);
    railAddIcon.Detach (*this);
    railRefreshIcon.Detach (*this);
    paletteList.Detach (*this);
    paletteInlineEdit.Detach (*this);
    paletteNameEdit.Detach (*this);
    paletteNewFolderButton.Detach (*this);
    paletteRenameButton.Detach (*this);
    paletteDeleteFolderButton.Detach (*this);
    paletteUpButton.Detach (*this);
    paletteDownButton.Detach (*this);
    paletteMovePopUp.Detach (*this);
    paletteResetButton.Detach (*this);
    searchEdit.Detach (*this);
#ifdef ServerMainVers_2700
    searchBox.Detach (*this);
#endif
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
    plusButton.Detach (*this);
    reportLink.Detach (*this);
    folderLink.Detach (*this);
    minimiseButton.Detach (*this);
    maximiseButton.Detach (*this);
    filtersFoldButton.Detach (*this);
    searchStripButton.Detach (*this);
    for (FolderTabItems& tab : folderTabs) {
        tab.cell->Detach (*this);
        tab.icon->Detach (*this);
    }
    folderTabCross.Detach (*this);
    folderTabPlus.Detach (*this);
    shareOwnButton.Detach (*this);
    detailsFoldButton.Detach (*this);
    folderIcon.Detach (*this);
    reportIcon.Detach (*this);
    addButton.Detach (*this);
    severalHideButton.Detach (*this);
    severalFavouriteButton.Detach (*this);
    sponsorLink.Detach (*this);
    activeFiltersText.Detach (*this);
    clearFiltersCross.Detach (*this);
    for (short slot = 0; slot < ShortcutBoxCount; ++slot) {
        shortcutBoxes[slot]->Detach (*this);
    }
    paletteNameClear->Detach (*this);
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
    filtersSplitter.Detach (*this);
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
    logoHiddenByArchicad = false;
    if (minimisedLogo != nullptr && minimisedLogo->IsVisible ()) {
        Restore ();   // from the menu or by a click on the logo
        return;
    }
    if (IsVisible ()) {
        BringToFront ();
        if (!catalogueTried) {
            LoadCatalogue ();   // a window shown another way than this one still reads the catalogue once
        }
        return;
    }
    {
        // Laid out and filled before it is seen; the catalogue, which may take a moment, is read after that
        const WindowCloak cloak (GetWindow ());
        DG::Palette::Show ();
        minimiseInTitleBar = UseTitleBarMinimise (GetWindow (), &minimise);
        // Archicad gives the window the size it had when it was last closed, which sends no resize event
        KeepLeastWidth ();
        LayoutItems ();
        LocalScriptsChanged ();
    }
    LoadCatalogue ();
}

void ScriptManager::ShowPaletteTab ()
{
    Show ();
    if (!paletteTab.IsSelected ()) {
        paletteTab.Select ();
        TabChanged ();
    }
}

void ScriptManager::Hide ()
{
    hiddenByArchicad = false;
    logoHiddenByArchicad = false;
    if (minimisedLogo != nullptr && minimisedLogo->IsVisible ()) {
        minimisedLogo->Hide ();
    }
    if (maximised) {
        ToggleMaximised ();   // Archicad remembers the size it is closed with
    }
    if (IsWindowMaximised (GetWindow ())) {
        // Archicad remembers the size it is closed with: its own, not the whole screen
        const WindowCloak cloak (GetWindow ());
        RestoreMaximisedWindow (GetWindow ());
        DG::Palette::Hide ();
        return;
    }
    DG::Palette::Hide ();
}

// The window gives its place to Tapir's logo; a click on the logo, or the menu, brings it back as it was. A script keeps
// running meanwhile.
void ScriptManager::Minimise ()
{
    if (minimisedLogo == nullptr) {
        minimisedLogo.reset (new ScriptManagerLogo ([this] () { Show (); }));
    }
    minimisedWidth = GetClientWidth ();
    minimisedHeight = GetClientHeight ();
    minimisedLogo->ShowFor (*this);
    hiddenByArchicad = false;
    DG::Palette::Hide ();
}

void ScriptManager::Restore ()
{
    {
        const WindowCloak cloak (GetWindow ());
        DG::Palette::Show ();
        minimiseInTitleBar = UseTitleBarMinimise (GetWindow (), &minimise);
        if (GetClientWidth () != minimisedWidth || GetClientHeight () != minimisedHeight) {
            LayoutItems ();
        }
        if (changedWhileHidden) {
            changedWhileHidden = false;
            LocalScriptsChanged ();
        }
    }
    BringToFront ();
    minimisedLogo->Hide ();   // last, so there is always one of the two on the screen
}

// A source as the filters show it: the last part of a folder's or a file's address
// (file:///D:/office/scripts: scripts), the whole address in the tooltip
static GS::UniString ShortSourceName (const GS::UniString& source)
{
    GS::UniString name = source;
    while (name.GetLength () > 1 && (name.EndsWith ("/") || name.EndsWith ("\\"))) {
        name = name.GetPrefix (name.GetLength () - 1);
    }
    const UIndex slash = name.FindLast (GS::UniChar ('/'));
    const UIndex backslash = name.FindLast (GS::UniChar ('\\'));
    UIndex cut = slash == MaxUIndex ? backslash : backslash == MaxUIndex ? slash : (slash > backslash ? slash : backslash);
    return cut == MaxUIndex || cut + 1 >= name.GetLength () ? source : name.GetSuffix (name.GetLength () - cut - 1);
}

// The Installed tab's source filters are the four families and, indented under a family of more than one place, its
// places (#4435). A family's key is its name, a place's the family's name, a line break and the place.
static GS::UniString SourceKey (const GS::UniString& family, const GS::UniString& place)
{
    return place.IsEmpty () ? family : family + "\n" + place;
}

static bool IsPlaceKey (const GS::UniString& key)
{
    return key.Contains ("\n");
}

// The place of a place's key; the family of a family's key
static GS::UniString KeyPlace (const GS::UniString& key)
{
    const UIndex separator = key.FindFirst (GS::UniChar ('\n'));
    return separator == MaxUIndex ? key : key.GetSuffix (key.GetLength () - separator - 1);
}

static bool MatchesSourceKey (const LocalScript& script, const GS::UniString& key)
{
    return IsPlaceKey (key) ? key == SourceKey (script.source, script.place) : key == script.source;
}

// The Source column: the family, an office script by its source's name (Office when it has none, #4435)
static GS::UniString SourceColumnText (const LocalScript& script)
{
    if (script.kind == LocalScriptKind::LocalFolder && !script.place.IsEmpty () && script.source == LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_OFFICE)) {
        return script.place;
    }
    return script.source;
}

// Where exactly a script is, for its details: the folder or repository it comes from, the subfolder of the
// custom-scripts folder, or the file's folder for a script added with Add scripts... (#4435)
static GS::UniString SourceDetailText (const LocalScript& script)
{
    GS::UniString where;
    if (script.kind == LocalScriptKind::Repository) {
        where = script.repoOwner + "/" + script.repoName;
        GS::UniString folder = script.repoFolder;
        folder.Trim ();
        while (folder.BeginsWith (GS::UniChar ('/'))) {
            folder = GS::UniString (folder.GetSubstring (1, folder.GetLength () - 1));
        }
        if (!folder.IsEmpty ()) {
            where += "/" + folder;
        }
    } else if (script.kind == LocalScriptKind::LocalFolder) {
        where = !script.folderPath.IsEmpty () ? script.folderPath : script.place;
    } else if (script.kind == LocalScriptKind::Custom) {
        where = script.place;
    } else if (script.kind == LocalScriptKind::Added) {
        IO::Location folder = script.fileLocation;
        folder.DeleteLastLocalName ();
        folder.ToPath (&where);
    }
    const GS::UniString family = SourceColumnText (script);
    if (where.IsEmpty () || where == family) {
        return family;
    }
    return GS::UniString::Printf (LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_FAMILY_AND_PLACE), family.ToPrintf (), where.ToPrintf ());
}

// Marketplace's one source, for its filters: Tapir's catalogue on GitHub, else the address
// config.json gives
static GS::UniString MarketplaceSourceName ()
{
    const GS::UniString& configuredUrl = Config::Instance ().MarketplaceCatalogueUrl ();
    return configuredUrl.IsEmpty () || configuredUrl == GS::UniString (DefaultCatalogueUrl) ? ManagerText (ID_SCRIPT_MANAGER_STRINGS_TAPIR_GITHUB) : configuredUrl;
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

    // While it is read (synchronously), an empty list says so and Refresh is greyed out
    catalogueTried = true;
    catalogueLoading = true;
    if (!isOnPaletteTab && GetCurrentTab () == Tab::Get && scripts.empty ()) {
        RefreshScriptList ();
        scriptList.Redraw ();
    }
    railRefreshIcon.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_SMALL_REFRESH_ICON));
    railRefreshIcon.Redraw ();
    const bool refreshWasEnabled = railRefreshCell.IsEnabled ();
    railRefreshCell.Disable ();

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
    railRefreshIcon.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_SMALL_REFRESH_ICON));
    if (refreshWasEnabled) {
        railRefreshCell.Enable ();
    }
    catalogueError = hasCatalogue ? GS::EmptyUniString : fetchError;
    catalogueErrorUrl = hasCatalogue ? GS::EmptyUniString : url;
    if (!hasCatalogue) {
        catalogueTimeText.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_NOT_LOADED));   // why, in the list
        scriptsPageButton.Show ();
    } else {
        catalogueTimeText.SetText (GS::UniString::Printf (
            ManagerText (fetched ? ID_SCRIPT_MANAGER_STRINGS_CHECKED : ID_SCRIPT_MANAGER_STRINGS_CHECKED_OFFLINE),
            FormatCatalogueTime (catalogueTime).ToPrintf ()));
        scriptsPageButton.Hide ();
    }

    LoadInstalls ();
    BackfillInstallDates ();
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
    return scriptsTab.IsSelected () || paletteTab.IsSelected () ? Tab::Mine : Tab::Get;   // the Palette tab shows the installed scripts' details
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
        ToLowerCased (script.source).Contains (lowerCasedSearch) || ToLowerCased (script.place).Contains (lowerCasedSearch);
}

std::vector<size_t> ScriptManager::GetScriptsOfTabAndSearch (bool withCreator) const
{
    std::vector<size_t> result;
    const GS::UniString search = ToLowerCased (searchBox.GetText ());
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
        if (filter == FilterVisible) {
            return !script.isHidden;
        }
        if (filter == FilterUpdates) {
            const Script* marketplaceScript = GetMarketplaceScript (script);
            return marketplaceScript != nullptr && GetUpdate (*marketplaceScript) != nullptr;
        }
        if (filter >= FilterSourceFirst && filter < FilterCategoryFirst) {
            const UIndex source = static_cast<UIndex> (filter - FilterSourceFirst);
            return source < localSources.GetSize () && MatchesSourceKey (script, localSources[source]);
        }
        // The category of the script's own # /// tapir header, as on Marketplace; a script without one is in none.
        // None, the scripts without one of the categories
        if (filter == FilterCategoryFirst + CategoryCount) {
            return CategoryOrder (script.info.category) == CategoryCount;
        }
        if (filter >= FilterCategoryFirst && filter < FilterCategoryFirst + CategoryCount) {
            return script.info.category == CategoryKeys[filter - FilterCategoryFirst];
        }
        if (filter >= FilterCreatorFirst) {   // its author
            const size_t creator = static_cast<size_t> (filter - FilterCreatorFirst);
            return creator < filterCreators.size () && ToLowerCased (LocalAuthorName (script)) == filterCreators[creator];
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
    if (filter == FilterInstalled) {
        return GetInstalled (script) != nullptr;
    }
    if (filter == FilterUpdates) {
        return GetUpdate (script) != nullptr;
    }
    if (filter == FilterWasBuiltIn) {
        return WasBuiltIn (script.slug);
    }
    if (filter == FilterSourceFirst) {   // the catalogue read, every script's source
        return script.inCatalogue;
    }
    if (filter >= FilterCreatorFirst) {
        const size_t creator = static_cast<size_t> (filter - FilterCreatorFirst);
        return creator < filterCreators.size () && AuthorKey (script) == filterCreators[creator];
    }
    if (filter == FilterCompatible || filter == FilterIncompatible) {
        GS::UniString reason;
        return FitsThisArchicad (script, reason) == (filter == FilterCompatible);
    }
    if (filter == FilterCategoryFirst + CategoryCount) {
        return CategoryOrder (script.category) == CategoryCount;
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
    if (filter >= FilterCreatorFirst) {
        return 4;   // creators
    }
    if (filter >= FilterCategoryFirst) {
        return 1;
    }
    if (filter >= FilterSourceFirst) {
        return 0;
    }
    if (filter == FilterCompatible || filter == FilterIncompatible) {
        return 3;   // availability
    }
    if (filter == FilterVisible || filter == FilterInstalled || (filter >= FilterUpdates && filter <= FilterWasBuiltIn)) {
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
    if (filter == FilterAllAvailability) {
        return 3;
    }
    if (filter == FilterAllCreators) {
        return 4;
    }
    return -1;
}

bool ScriptManager::MatchesFilters (size_t index, const std::vector<DGUserData>& filters) const
{
    // Marketplace's creators are applied apart (MatchesCreators); Installed's authors are a group here
    const int lastGroup = GetCurrentTab () == Tab::Mine ? 4 : 3;
    for (int group = 0; group <= lastGroup; ++group) {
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

// The author of an Installed script, as its row shows it, and its key for the authors' filter
GS::UniString ScriptManager::LocalAuthorName (const LocalScript& script) const
{
    const Script* fromMarketplace = GetMarketplaceScript (script);
    return fromMarketplace != nullptr && !fromMarketplace->authorName.IsEmpty () ? fromMarketplace->authorName : script.info.author;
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
    } else if (std::find (selection.sources.begin (), selection.sources.end (), MarketplaceSourceName ()) != selection.sources.end ()) {
        filters.push_back (FilterSourceFirst);   // Marketplace's one source
    }
    for (short category = 0; category <= CategoryCount; ++category) {   // CategoryCount: None
        if (std::find (selection.categories.begin (), selection.categories.end (), category) != selection.categories.end ()) {
            filters.push_back (FilterCategoryFirst + category);
        }
    }
    for (DGUserData code : selection.codes) {
        filters.push_back (code);
    }
    // The creators picked, as filters of the creators group (applied through selectedCreators on
    // Marketplace; Installed's authors through MatchesFilters)
    const std::vector<GS::UniString>& creatorsPicked = onMine ? mineSelectedCreators : selectedCreators;
    for (size_t i = 0; i < filterCreators.size (); ++i) {
        if (std::find (creatorsPicked.begin (), creatorsPicked.end (), filterCreators[i]) != creatorsPicked.end ()) {
            filters.push_back (FilterCreatorFirst + static_cast<DGUserData> (i));
        }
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
            } else if (!onMine && source == 0) {
                selection.sources.push_back (MarketplaceSourceName ());
            }
        } else if (group == 1) {
            if (filter <= FilterCategoryFirst + CategoryCount) {
                selection.categories.push_back (static_cast<short> (filter - FilterCategoryFirst));
            }
        } else if (group == 2 || group == 3) {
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
    EnforcePaletteTab ();
    if (isOnPaletteTab && !isSavingPalette) {   // the search and the filters of the Palette tab
        RefreshPaletteList (false, false, GS::EmptyUniString);
    }
}

void ScriptManager::RefreshTabTexts ()
{
    // The office policy turns the marketplace off (#3040): there is no Marketplace tab, so the window shows Installed
    // (LayoutTabs hides both tabs). A policy read again with Reload scripts... brings them back.
    if (OfficePolicy::Current ().marketplaceHidden && GetCurrentTab () != Tab::Mine && !isOnPaletteTab) {
        scriptsTab.Select ();
        LayoutItems ();
    }
    // "personalScripts": false: nothing that makes a script of the user's own; the "authoring" keys turn off New
    // script... and Add scripts... one by one (#4420), greyed out in the menu that Add scripts and the + button open
    // (ShowAddMenu), which also holds Share.
    const OfficePolicy::Policy& officePolicy = OfficePolicy::Current ();
    newScriptButton.SetStatus (officePolicy.AllowsNewScript ());
    addScriptButton.SetStatus (officePolicy.personalScripts);
    plusButton.SetStatus (officePolicy.personalScripts);
    addButton.SetStatus (officePolicy.personalScripts);
    SetIconWhenEnabled (addButton, ID_SCRIPTMANAGER_SMALL_ADD_ICON);
    shareButton.SetStatus (officePolicy.allowShare);
    const GS::UniString search = ToLowerCased (searchBox.GetText ());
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
    fitsCheckBox.SetVisibility (false);   // Compatible is a filter
    sortPopUp.SetVisibility (false);   // the headers sort
    creatorList.SetVisibility (false);   // wide, the creators are a group of the filter list
    creatorPopUp.SetVisibility (false);   // the creators are a group of the filters
    applyButton.SetVisibility (tab == Tab::Get);
    discardButton.SetVisibility (tab == Tab::Get);
    // Making or adding a script of one's own is Installed's, not the marketplace's: one +
    // button for both (New script, Add scripts); folders and repositories are sources, in Settings
    newScriptButton.SetVisibility (false);
    addScriptButton.SetVisibility (false);
    // Always there on Installed, greyed out without an update (a kept version has none)
    updateAllButton.SetText (updateCount > 0 ? GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_UPDATE_ALL_COUNT), updateCount) : ManagerText (ID_SCRIPT_MANAGER_STRINGS_UPDATE_ALL));
    updateAllButton.SetVisibility (tab == Tab::Mine && updateCount > 0);   // in the bottom line, beside the count
    updateAllButton.SetStatus (updateCount > 0);
    SetIconWhenEnabled (updateAllButton, ID_SCRIPTMANAGER_SMALL_UPDATE_ICON);
    shownUpdateCount = updateCount;
    undoText.SetVisibility (tab == Tab::Mine && hasUndo);
    undoButton.SetVisibility (tab == Tab::Mine && hasUndo);
    LayoutTabs ();
    ApplyNarrowVisibility ();
    EnforcePaletteTab ();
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
    if (isOnPaletteTab) {   // the Palette tab's folders and statuses
        RefreshPaletteFilterList ();
        return;
    }
    struct Filter {
        DGUserData    code;
        GS::UniString text;
        int           count;
    };
    const Tab tab = GetCurrentTab ();
    const std::vector<size_t> tabScripts = GetScriptsOfTabAndSearch ();
    const std::vector<size_t> allCreatorsScripts = GetScriptsOfTabAndSearch (false);
    // Marketplace's creators for the creators group of the wide layout: the followed ones
    // first, with a star, then by name; the narrow layout keeps their pop-up
    filterCreators.clear ();
    std::vector<GS::UniString> creatorTexts;
    if (tab == Tab::Get) {
        struct Creator {
            GS::UniString key;
            GS::UniString name;
            std::string   sortName;
            bool          followed = false;
        };
        std::vector<Creator> creators;
        const auto addCreator = [&] (const Script& script) {
            const GS::UniString key = AuthorKey (script);
            for (const Creator& creator : creators) {
                if (creator.key == key) {
                    return;
                }
            }
            creators.push_back (Creator { key, script.authorName, std::string (ToLowerCased (script.authorName).ToCStr (CC_UTF8).Get ()), IsFollowing (script) });
        };
        for (size_t index : allCreatorsScripts) {
            addCreator (scripts[index]);
        }
        for (const Script& script : scripts) {
            if (script.inCatalogue && std::find (selectedCreators.begin (), selectedCreators.end (), AuthorKey (script)) != selectedCreators.end ()) {
                addCreator (script);
            }
        }
        std::stable_sort (creators.begin (), creators.end (), [] (const Creator& a, const Creator& b) {
            return a.followed != b.followed ? a.followed : a.sortName < b.sortName;
        });
        for (const Creator& creator : creators) {
            filterCreators.push_back (creator.key);
            creatorTexts.push_back (creator.followed ? StarText (true) + " " + creator.name : creator.name);
        }
    } else if (tab == Tab::Mine) {
        // Installed's authors, by name; a script without one is in none
        std::vector<std::pair<std::string, GS::UniString>> authors;
        const auto addAuthor = [&] (const GS::UniString& name) {
            if (name.IsEmpty ()) {
                return;
            }
            const std::string sortName (ToLowerCased (name).ToCStr (CC_UTF8).Get ());
            for (const auto& author : authors) {
                if (author.first == sortName) {
                    return;
                }
            }
            authors.push_back ({ sortName, name });
        };
        for (size_t index : allCreatorsScripts) {
            addAuthor (LocalAuthorName (localScripts[static_cast<UIndex> (index)]));
        }
        std::sort (authors.begin (), authors.end (), [] (const auto& a, const auto& b) { return a.first < b.first; });
        for (const auto& author : authors) {
            filterCreators.push_back (ToLowerCased (author.second));
            creatorTexts.push_back (author.second);
        }
    }
    const std::vector<DGUserData> selected = GetSelectedFilters ();
    // Only the filters picked are shown selected; an All row is a heading, never selected (#4429).
    const auto isSelected = [&] (DGUserData code) {
        return HeadGroup (code) < 0 && std::find (selected.begin (), selected.end (), code) != selected.end ();
    };
    std::vector<Filter> filters;
    // The count of a filter, or of an All row: the scripts of the selection with this filter in place of the others of
    // its group, or with none of its group.
    const auto countOf = [&] (DGUserData code) {
        // The creators: the scripts of the other filters, of every creator or of this one
        if (code == FilterAllCreators || code >= FilterCreatorFirst) {
            // The other groups' filters (on Installed the authors are a group of MatchesFilters too)
            std::vector<DGUserData> others;
            for (DGUserData other : selected) {
                if (FilterGroup (other) != 4) {
                    others.push_back (other);
                }
            }
            int count = 0;
            for (size_t index : allCreatorsScripts) {
                if (MatchesFilters (index, others) && (code == FilterAllCreators || MatchesFilter (index, code))) {
                    ++count;
                }
            }
            return count;
        }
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
        if (!filters.empty ()) {
            filters.push_back (Filter { FilterSpacer, GS::EmptyUniString, 0 });   // air between the groups
        }
        filters.push_back (Filter { head, headText, countOf (head) });
        filters.insert (filters.end (), listed.begin (), listed.end ());
    };
    std::vector<std::pair<DGUserData, GS::UniString>> categories;
    for (short category = 0; category < CategoryCount; ++category) {
        categories.push_back ({ FilterCategoryFirst + category, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES + 1 + category) });
    }
    categories.push_back ({ FilterCategoryFirst + CategoryCount, ManagerText (ID_SCRIPT_MANAGER_STRINGS_NO_CATEGORY) });   // 
    const GS::UniString favouritesText = StarText (true) + " " + ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_FAVOURITES);
    if (tab == Tab::Mine) {
        std::vector<std::pair<DGUserData, GS::UniString>> sources;
        for (UIndex i = 0; i < localSources.GetSize (); ++i) {
            // A place indented under its family (#4435)
            const GS::UniString& key = localSources[i];
            sources.push_back ({ FilterSourceFirst + static_cast<DGUserData> (i),
                IsPlaceKey (key) ? GS::UniString ("    ") + ShortSourceName (KeyPlace (key)) : key });
        }
        addGroup (FilterAllSources, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_SOURCES), sources, true);
        addGroup (FilterAllCategories, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES), categories, false);
        addGroup (FilterAllStatuses, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_STATUSES), {
            { FilterFavourites, favouritesText },
            { FilterUpdates, ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_UPDATES) },
            { FilterVisible, ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_VISIBLE) },
            { FilterHidden, ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_HIDDEN) } }, false);
        // The authors, as Marketplace's creators (wide)
        {
            std::vector<std::pair<DGUserData, GS::UniString>> authorFilters;
            for (size_t i = 0; i < filterCreators.size (); ++i) {
                authorFilters.push_back ({ FilterCreatorFirst + static_cast<DGUserData> (i), creatorTexts[i] });
            }
            addGroup (FilterAllCreators, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_AUTHORS), authorFilters, false);
        }
    } else {
        // The statuses, then the categories. No sources group: Marketplace reads one catalogue
        // (MarketplaceSourceName), and a group of one says nothing
        addGroup (FilterAllStatuses, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_STATUSES), {
            { FilterFavourites, favouritesText },
            { FilterNew, ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_NEW) },
            { FilterInstalled, ManagerText (ID_SCRIPT_MANAGER_STRINGS_INSTALLED_COLUMN) },
            { FilterUpdates, ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_UPDATES) },
            { FilterNotInstalled, ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_NOT_INSTALLED) },
            { FilterWasBuiltIn, ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_WAS_BUILT_IN) } }, true);
        addGroup (FilterAllCategories, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES), categories, true);
        // A group of its own, apart from the statuses. Only the catalogue says for which
        // Archicad and Tapir a script is made, so the group is Marketplace's only.
        addGroup (FilterAllAvailability, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_AVAILABILITY), {
            { FilterCompatible, ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_COMPATIBLE) },
            { FilterIncompatible, ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_INCOMPATIBLE) } }, false);
        // The creators are a group of this list, under the others (filterCreators is
        // made before the selection is read, so the creators' codes are those of this list)
        {
            std::vector<std::pair<DGUserData, GS::UniString>> creatorFilters;
            for (size_t i = 0; i < filterCreators.size (); ++i) {
                creatorFilters.push_back ({ FilterCreatorFirst + static_cast<DGUserData> (i), creatorTexts[i] });
            }
            addGroup (FilterAllCreators, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CREATORS), creatorFilters, false);
        }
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
        for (const Filter& filter : filters) {
            categoryList.AppendItem ();
            const short item = categoryList.GetItemCount ();
            categoryList.SetItemValue (item, filter.code);
            if (HeadGroup (filter.code) >= 0) {
                categoryList.SetItemFontStyle (item, DG::Font::Bold);
            }
        }
        categoryList.EnableDraw ();
    }
    for (size_t i = 0; i < filters.size (); ++i) {
        const Filter& filter = filters[i];
        const short item = static_cast<short> (i + 1);
        const bool isHead = HeadGroup (filter.code) >= 0;
        categoryList.SetTabItemText (item, CategoryNameTab, filter.text);
        categoryList.SetTabItemText (item, CategoryCountTab, filter.code == FilterSpacer ? GS::EmptyUniString : GS::UniString::Printf ("%d", filter.count));
        const bool itemSelected = isSelected (filter.code);
        if (filter.code == FilterSpacer) {
            categoryList.DisableItem (item);
        } else if (filter.count > 0 || itemSelected || isHead) {
            categoryList.EnableItem (item);
        } else {
            categoryList.DisableItem (item);
        }
        if (itemSelected) {
            categoryList.SelectItem (item);
        } else {
            categoryList.DeselectItem (item);
        }
    }
    // Marketplace without a catalogue: the filters greyed out and none shown selected (the
    // chosen ones, Compatible, are kept and shown again with the catalogue)
    const bool noCatalogue = !isOnPaletteTab && GetCurrentTab () == Tab::Get && !hasCatalogue;
    if (noCatalogue) {
        for (short item = 1; item <= categoryList.GetItemCount (); ++item) {
            categoryList.DeselectItem (item);
        }
    }
    categoryList.SetStatus (!noCatalogue);
    categoryList.Redraw ();
    isFillingCategories = false;
    RefreshFiltersToggle ();
    RefreshCreatorList ();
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
        std::string created;   // the first version's day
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
        // By the day the list shows (the time would order two scripts of the same day apart from their names).
        const GS::UniString& when = newest.date;
        keys.push_back (Key { std::string (ToLowerCased (script.name).ToCStr (CC_UTF8).Get ()),
            std::string (ToLowerCased (script.authorName).ToCStr (CC_UTF8).Get ()),
            std::string (when.ToCStr (CC_UTF8).Get ()), std::string (CreatedDay (script).ToCStr (CC_UTF8).Get ()), CategoryOrder (script.category), GetStatusRank (script), IsFavourite (script) ? 0 : 1, index });
    }
    const SortOrder order = sortOrder;
    // By a date: the newest first, the oldest first when reversed, and the scripts without one always last, by name.
    const bool byDate = order == SortOrder::Updated || order == SortOrder::Created;
    const bool reversed = sortReversed;
    std::sort (keys.begin (), keys.end (), [order, reversed] (const Key& a, const Key& b) {
        switch (order) {
            case SortOrder::Category:
                return std::tie (a.category, a.name, a.index) < std::tie (b.category, b.name, b.index);
            case SortOrder::Author:
                return std::tie (a.author, a.name, a.category, a.index) < std::tie (b.author, b.name, b.category, b.index);
            case SortOrder::Status:
                return std::tie (a.status, a.name, a.category, a.index) < std::tie (b.status, b.name, b.category, b.index);
            case SortOrder::Favourite:
                return std::tie (a.favourite, a.name, a.category, a.index) < std::tie (b.favourite, b.name, b.category, b.index);
            case SortOrder::Created:
                if (a.created.empty () != b.created.empty ()) {
                    return b.created.empty ();
                }
                if (a.created != b.created) {
                    return reversed ? a.created < b.created : a.created > b.created;
                }
                return std::tie (a.name, a.category, a.index) < std::tie (b.name, b.category, b.index);
            case SortOrder::Updated:
                if (a.date.empty () != b.date.empty ()) {
                    return b.date.empty ();
                }
                if (a.date != b.date) {
                    return reversed ? a.date < b.date : a.date > b.date;
                }
                return std::tie (a.name, a.category, a.index) < std::tie (b.name, b.category, b.index);
            default:
                return std::tie (a.name, a.category, a.index) < std::tie (b.name, b.category, b.index);
        }
    });
    if (sortReversed && !byDate) {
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

// The columns of the script list, one rule for each.
bool ScriptManager::IsScriptColumnVisible (short column) const
{
    if (column == ScriptShortcutTab && GetCurrentTab () != Tab::Mine) {
        return false;   // Marketplace has no shortcut
    }
    return column <= ScriptNameTab || ShownColumnsOf (GetCurrentTab () == Tab::Mine)[column];
}

short ScriptManager::GetStoredColumnWidth (short column) const
{
    switch (column) {
        case ScriptSecondTab:   return savedSecondWidth;
        case ScriptThirdTab:    return savedStatusWidth;
        case ScriptShortcutTab: return savedShortcutWidth;
        case ScriptAuthorTab:   return draggedAuthorWidth;
        case ScriptUpdatedTab:  return draggedUpdatedWidth;
        case ScriptCreatedTab:  return draggedCreatedWidth;
        default:                return 0;
    }
}

void ScriptManager::SetStoredColumnWidth (short column, short width)
{
    if (width < MinColumnWidth) {
        width = MinColumnWidth;
    }
    switch (column) {
        case ScriptSecondTab:   savedSecondWidth = width;   break;
        case ScriptThirdTab:    savedStatusWidth = width;   break;
        case ScriptShortcutTab: savedShortcutWidth = width; break;
        case ScriptAuthorTab:   draggedAuthorWidth = width;  break;
        case ScriptUpdatedTab:  draggedUpdatedWidth = width; break;
        case ScriptCreatedTab:  draggedCreatedWidth = width; break;
        default: break;
    }
}

short ScriptManager::GetDefaultColumnWidth (short column) const
{
    switch (column) {
        case ScriptSecondTab:   return GetCurrentTab () == Tab::Mine ? static_cast<short> (150) : static_cast<short> (170);
        case ScriptThirdTab:    return 110;
        case ScriptShortcutTab: return 72;   // a badge
        case ScriptAuthorTab:   return AuthorColumnWidth;
        default:                return UpdatedColumnWidth;
    }
}

GS::UniString ScriptManager::GetColumnTitle (short column) const
{
    switch (column) {
        case ScriptNameTab:     return ManagerText (ID_SCRIPT_MANAGER_STRINGS_NAME_COLUMN);
        case ScriptSecondTab:   return ManagerText (GetCurrentTab () == Tab::Mine ? ID_SCRIPT_MANAGER_STRINGS_SOURCE_COLUMN : ID_SCRIPT_MANAGER_STRINGS_CATEGORY_COLUMN);
        case ScriptThirdTab:    return ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_COLUMN);
        case ScriptShortcutTab: return ManagerText (ID_SCRIPT_MANAGER_STRINGS_SHORTCUT_COLUMN);
        case ScriptAuthorTab:   return ManagerText (ID_SCRIPT_MANAGER_STRINGS_AUTHOR_COLUMN);
        case ScriptUpdatedTab:  return ManagerText (ID_SCRIPT_MANAGER_STRINGS_UPDATED_COLUMN);
        case ScriptCreatedTab:  return ManagerText (ID_SCRIPT_MANAGER_STRINGS_CREATED_COLUMN);
        default:                return GS::EmptyUniString;
    }
}

// The title in the header: with a cross that hides the column (the name always shows)
static GS::UniString ColumnCross ()
{
    return GS::UniString ("\xC3\x97", CC_UTF8);
}
static const char* const ColumnCrossGap = "  ";

// The widths of the columns shown last, by their index, for the header's drags.
static short shownColumnWidth[ScriptColumnCount + 1] = {};

// Counts the layouts under way, during which the header's resize events are DG's own
struct LayoutGuard {
    short& depth;
    explicit LayoutGuard (short& d) : depth (d) { ++depth; }
    ~LayoutGuard () { --depth; }
};

short MeasureDialogItemText (short dialId, short itemId, double resolutionFactor, const GS::UniString& text, bool bold);   // TapirPaletteResize.cpp
void InvalidateItemWindow (short dialId, short itemId);   // TapirPaletteResize.cpp

// The columns take the width their values need. The width that shows a column: its widest
// value that is not much wider than the others (at most 1.5 times their median, so one long value is cut with "..."
// rather than widening the column for all), with the cell's margins, and at least the header's title and its sort arrow.
static constexpr short CellMargin = 12;
static constexpr short TitleMargin = 22;
static short FitColumnWidth (std::vector<short> widths, short titleWidth)
{
    short fitted = 0;
    if (!widths.empty ()) {
        std::sort (widths.begin (), widths.end ());
        const Int32 limit = widths[widths.size () / 2] * 3 / 2;
        for (short width : widths) {
            if (width <= limit && width > fitted) {
                fitted = width;
            }
        }
        fitted = static_cast<short> (fitted + CellMargin);
    }
    return std::max<short> (fitted, static_cast<short> (titleWidth + TitleMargin));
}

// A column made too narrow to read its values (less than half the width it needs, or less than 30) shows none: an empty
// column reads better than "B..." on every row. The name always shows.
static bool IsColumnTooNarrow (short width, short fitted)
{
    return fitted > 0 && (width * 2 < fitted || width < 30);
}

// Each column's values while they are hidden, to show them again when the column is wide enough
static short fittedColumnWidth[ScriptColumnCount + 1] = {};
static bool columnValuesHidden[ScriptColumnCount + 1] = {};
static std::vector<GS::UniString> hiddenColumnValues[ScriptColumnCount + 1];

void ScriptManager::ForgetHiddenColumnValues ()
{
    for (short column = 0; column <= ScriptColumnCount; ++column) {
        columnValuesHidden[column] = false;
        hiddenColumnValues[column].clear ();
    }
}

// The values of each column are measured once the list is filled, and the columns laid out again with them.
void ScriptManager::FitScriptListColumns ()
{
    const short count = static_cast<short> (scriptList.GetItemCount ());
    for (short column = ScriptSecondTab; column <= ScriptCreatedTab; ++column) {
        std::vector<short> widths;
        for (short row = 1; row <= count; ++row) {
            const GS::UniString text = scriptList.GetTabItemText (row, column);
            if (!text.IsEmpty ()) {
                widths.push_back (MeasureDialogItemText (GetId (), scriptList.GetId (), scriptList.GetResolutionFactor (), text, false));
            }
        }
        fittedColumnWidth[column] = count == 0 ? static_cast<short> (0) :
            FitColumnWidth (widths, MeasureDialogItemText (GetId (), scriptList.GetId (), scriptList.GetResolutionFactor (), ColumnCross () + ColumnCrossGap + GetColumnTitle (column), false));
    }
    LayoutScriptListColumns ();
}

// Empties the values of a column too narrow for them, or puts them back once it is wide enough again.
void ScriptManager::ShowOrHideColumnValues (DG::ListBox& list, short column, bool hide, bool* hidden, std::vector<GS::UniString>* values)
{
    if (hide == *hidden) {
        return;
    }
    const short count = static_cast<short> (list.GetItemCount ());
    if (hide) {
        values->clear ();
        for (short row = 1; row <= count; ++row) {
            values->push_back (list.GetTabItemText (row, column));
            list.SetTabItemText (row, column, GS::EmptyUniString);
        }
    } else {
        for (short row = 1; row <= count && static_cast<size_t> (row) <= values->size (); ++row) {
            list.SetTabItemText (row, column, (*values)[row - 1]);
        }
        values->clear ();
    }
    *hidden = hide;
}

void ScriptManager::LayoutScriptListColumns ()
{
    const LayoutGuard layoutGuard (layoutDepth);   // the header's resize events of this layout are not the user's
    // One rule for every column. The eye and the star keep their width, each other column has the
    // width it was dragged to (else its default), the name takes what they leave; when they leave the name less than
    // its least, they are all made smaller in proportion. A hidden column has no width.
    const bool onMine = GetCurrentTab () == Tab::Mine;
    const short eyeWidth = !onMine ? static_cast<short> (0) : EyeColumnWidth;
    const short starStart = eyeWidth;
    const short total = static_cast<short> (scriptList.GetItemWidth () - eyeWidth - StarColumnWidth - PlusColumnWidth);
    Int32 widths[ScriptColumnCount + 1] = {};
    Int32 othersWidth = 0;
    bool anyDragged = false;
    for (short column = ScriptSecondTab; column <= ScriptCreatedTab; ++column) {
        if (IsScriptColumnVisible (column)) {
            // As dragged, else what its values need (once the list is filled), else its default
            const short stored = GetStoredColumnWidth (column);
            anyDragged = anyDragged || stored > 0;
            widths[column] = stored > 0 ? stored : fittedColumnWidth[column] > 0 ? fittedColumnWidth[column] : GetDefaultColumnWidth (column);
            othersWidth += widths[column];
        }
    }
    // The name keeps at least 200 pixels (beside dragged columns its least): the others go, one after the other, in this
    // order. Installed keeps Source, Marketplace Status.
    {
        const Int32 leastName = anyDragged ? static_cast<Int32> (MinNameColumnWidth) : 200;
        std::vector<short> order;
        if (onMine) {
            order = { ScriptAuthorTab, ScriptCreatedTab, ScriptUpdatedTab, ScriptShortcutTab, ScriptThirdTab };
        } else {
            order = { ScriptAuthorTab, ScriptCreatedTab, ScriptUpdatedTab, ScriptSecondTab };
        }
        for (short column : order) {
            if (total - othersWidth >= leastName) {
                break;
            }
            othersWidth -= widths[column];
            widths[column] = 0;
        }
    }
    const Int32 mostForOthers = total - MinNameColumnWidth;
    if (othersWidth > mostForOthers && othersWidth > 0 && mostForOthers > 0) {
        Int32 scaled = 0;
        for (short column = ScriptSecondTab; column <= ScriptCreatedTab; ++column) {
            widths[column] = widths[column] * mostForOthers / othersWidth;
            scaled += widths[column];
        }
        othersWidth = scaled;
    }
    widths[ScriptNameTab] = total - othersWidth;
    for (short column = ScriptNameTab; column <= ScriptCreatedTab; ++column) {
        shownColumnWidth[column] = static_cast<short> (widths[column]);
    }
    shownNameWidth = shownColumnWidth[ScriptNameTab];
    shownSecondWidth = shownColumnWidth[ScriptSecondTab];
    shownStatusWidth = shownColumnWidth[ScriptThirdTab];
    shownShortcutWidth = shownColumnWidth[ScriptShortcutTab];

    scriptList.SetHeaderItemText (ScriptEyeTab, GS::EmptyUniString);
    scriptList.SetTabFieldProperties (ScriptEyeTab, 0, eyeWidth, DG::ListBox::Center, DG::ListBox::NoTruncate, false);
    scriptList.SetHeaderItemSize (ScriptEyeTab, eyeWidth);
    const short nameStart = static_cast<short> (starStart + StarColumnWidth);
    scriptList.SetHeaderItemText (ScriptStarTab, StarText (true));
    scriptList.SetTabFieldProperties (ScriptStarTab, starStart, nameStart, DG::ListBox::Center, DG::ListBox::NoTruncate, false);
    scriptList.SetHeaderItemSize (ScriptStarTab, StarColumnWidth);
    short start = nameStart;
    // The header keeps an item at its old least size, and the items after it where they were, so the header ended in the
    // middle of the list: every item can go to 0 first
    for (short column = ScriptNameTab; column <= ScriptCreatedTab; ++column) {
        scriptList.SetHeaderItemMinSize (column, 0);
    }
    for (short column = ScriptNameTab; column <= ScriptCreatedTab; ++column) {
        const short columnWidth = shownColumnWidth[column];
        scriptList.SetHeaderItemText (column, columnWidth <= 0 ? GS::EmptyUniString : column == ScriptNameTab ? GetColumnTitle (column) : ColumnCross () + ColumnCrossGap + GetColumnTitle (column));
        scriptList.SetTabFieldProperties (column, start, static_cast<short> (start + columnWidth), DG::ListBox::Left, DG::ListBox::EndTruncate, false);
        scriptList.SetHeaderItemSize (column, columnWidth);
        scriptList.SetHeaderItemSizeableFlag (column, columnWidth > 0);
        scriptList.SetHeaderItemMinSize (column, columnWidth <= 0 ? static_cast<short> (0) : column == ScriptNameTab ? MinNameColumnWidth : MinColumnWidth);
        start = static_cast<short> (start + columnWidth);
        if (column != ScriptNameTab) {
            ShowOrHideColumnValues (scriptList, column, columnWidth > 0 && IsColumnTooNarrow (columnWidth, fittedColumnWidth[column]),
                &columnValuesHidden[column], &hiddenColumnValues[column]);
        }
    }

    scriptList.SetHeaderItemText (ScriptPlusTab, GS::UniString ("+"));
    scriptList.SetTabFieldProperties (ScriptPlusTab, start, static_cast<short> (start + PlusColumnWidth), DG::ListBox::Center, DG::ListBox::NoTruncate, false);
    scriptList.SetHeaderItemSize (ScriptPlusTab, PlusColumnWidth);
    scriptList.SetHeaderItemSizeableFlag (ScriptPlusTab, false);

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
            case MineSortOrder::Author:    sortColumn = ScriptAuthorTab;   break;
            case MineSortOrder::Updated:   sortColumn = ScriptUpdatedTab;  break;
            case MineSortOrder::Created:   sortColumn = ScriptCreatedTab;  break;
            case MineSortOrder::Shown:
            case MineSortOrder::Favourite: sortColumn = 0;                 break;
            default:                       sortColumn = ScriptNameTab;     break;
        }
    } else {
        sortColumn = sortOrder == SortOrder::Name ? ScriptNameTab : sortOrder == SortOrder::Status ? ScriptThirdTab :
            sortOrder == SortOrder::Favourite ? 0 : sortOrder == SortOrder::Author ? ScriptAuthorTab :
            sortOrder == SortOrder::Updated ? ScriptUpdatedTab : sortOrder == SortOrder::Created ? ScriptCreatedTab : ScriptSecondTab;
        reversed = sortReversed;
    }
    for (short column = ScriptEyeTab; column <= ScriptCreatedTab; ++column) {
        scriptList.SetHeaderItemArrowType (column, column != sortColumn ? DG::ListBox::NoArrow : (reversed ? DG::ListBox::Down : DG::ListBox::Up));
    }
    // The header draws its new columns only where they changed: the rest of it stayed blank (on opening, after a
    // splitter) until something else covered it
    InvalidateItemWindow (GetId (), scriptList.GetId ());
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
    ForgetHiddenColumnValues ();   // the rows are new
    LayoutScriptListColumns ();   // each tab has its own columns
    for (size_t row = 0; row < shownScripts.size (); ++row) {
        const Script& script = scripts[shownScripts[row]];
        const short item = static_cast<short> (row + 1);
        scriptList.AppendItem ();
        scriptList.SetTabItemText (item, ScriptStarTab, StarText (IsFavourite (script)));
        scriptList.SetTabItemText (item, ScriptNameTab, script.name);

        // The category (the author and the date in their own columns)
        const short category = CategoryOrder (script.category);
        scriptList.SetTabItemText (item, ScriptSecondTab, category < CategoryCount ? ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES + 1 + category) : script.category);
        scriptList.SetTabItemText (item, ScriptAuthorTab, script.authorName);
        scriptList.SetTabItemText (item, ScriptUpdatedTab, RelativeDay (script.versions.front ().date));
        scriptList.SetTabItemText (item, ScriptCreatedTab, RelativeDay (CreatedDay (script)));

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
            for (short column = ScriptEyeTab; column <= ScriptCreatedTab; ++column) {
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
        } else if (OfficePolicy::Current ().marketplaceHidden) {
            addRow (catalogueTimeText.GetText (), grey);   // the policy's line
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
    FitScriptListColumns ();   // the columns' widths by what they show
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

// A layout (a resize, another page or layout, the filters opened) draws nothing until it is
// done, then the whole window is drawn again: DG repaints a moved item where it goes, never where it was, so the other
// layout's text and frames stayed on screen ("a", "Pa" in the rail, a pop-up's frame behind the buttons)
bool RepaintWindowNow (void* window);   // TapirPaletteResize.cpp

// A list's header takes its new columns a moment after the drawing: the window is drawn once more, over what is there,
// when Archicad is next idle (PanelIdle)
bool RepaintWindowAgain (void* window);   // TapirPaletteResize.cpp
static bool drawAgainWhenIdle = false;

class DrawFreeze {
public:
    // Only a window on screen: on Windows, drawing enabled again (WM_SETREDRAW) also makes a hidden window visible, so
    // the window built hidden showed itself, and Show, which found it open, never read the catalogue (v60 to v62)
    DrawFreeze (DG::Palette& dialog, short& depth) : dialog (dialog), depth (depth)
    {
        if (depth++ == 0 && dialog.IsVisible ()) {
            frozen = true;
            dialog.DisableDraw ();
        }
    }
    ~DrawFreeze ()
    {
        --depth;
        if (frozen) {
            dialog.EnableDraw ();
            // Erased and drawn again at once: Redraw only invalidates the window, which is erased first and its items
            // drawn a moment later, so they vanished and came back each time a splitter or the window's edge moved
            if (!RepaintWindowNow (dialog.GetWindow ())) {
                dialog.Redraw ();
            }
            drawAgainWhenIdle = true;
        }
    }
    DrawFreeze (const DrawFreeze&) = delete;
    DrawFreeze& operator= (const DrawFreeze&) = delete;
private:
    DG::Palette& dialog;
    short& depth;
    bool frozen = false;
};

void ScriptManager::RefreshDetails ()
{
    // Another script shows and hides many rows: the whole window is drawn once at the end, else the parts beside the
    // details (the top bar, the links, the shortcut boxes) were erased and not drawn again
    const DrawFreeze drawFreeze (*this, drawFreezeDepth);
    fineRowsLeftOut = 0;   // the refresh shows the rows its script has; LayoutDetails leaves out those with no room
    readmeWanted = false;  // the refresh says whether there is a page to show
    if (GetCurrentTab () == Tab::Mine) {
        RefreshLocalDetails ();
    } else {
        RefreshGetDetails ();
    }
    ApplyNarrowVisibility ();
    if (GetCurrentTab () != Tab::Mine) {
        SyncReportLink ();   // Installed: ShowRunResult did, in RefreshLocalDetails
    }
    LayoutDetails ();
    EnforcePaletteTab ();
}

// Report a problem is a link at the bottom of the details, in place of its button,
// shown when the refresh just showed the button
void ScriptManager::SyncReportLink ()
{
    const bool wanted = reportButton.IsVisible ();
    reportButton.Hide ();
    reportLink.Invalidate ();
    reportLink.SetVisibility (wanted);
    reportLink.Invalidate ();
}

void ScriptManager::ApplyNarrowVisibility ()
{
    // Folded, a refresh shows them and this hides them again
    if (detailsFolded) {
        DG::Item* const detailItems[] = {
            &nameText, &bylineText, &followCheckBox, &sponsorLink, &summaryText, &versionLabel, &versionPopUp, &versionStateText, &keepCheckBox,
            &changesLabel, &changesValue, &categoryLabel, &categoryValue, &archicadLabel, &archicadValue, &tapirLabel, &tapirValue,
            &licenceLabel, &licenceValue, &whatIsNewTitle, &changelogText, &readmeBrowser, &reportLink, &folderLink, &reportButton, &folderButton,
            &severalHideButton, &severalFavouriteButton, &shareOwnButton, &paletteNameLabel, &paletteNameEdit, &shortcutLabel, &shortcutPopUp, &shortcutInfoText, &menuNameLabel, &menuNameEdit,
            &runButton, &stopButton, &copyButton, &removeButton, &updateButton, &fixButton, &resultText, &outputButton, &installButton,
            &railLineBottom
        };
        const std::vector<DG::Button*> strip = HasDetailsStrip () ? StripButtons () : std::vector<DG::Button*> ();
        for (DG::Item* item : detailItems) {
            if (std::find (strip.begin (), strip.end (), item) == strip.end () && item->IsVisible ()) {
                item->Hide ();
            }
        }
        paletteNameClear->Hide ();
        for (short slot = 0; slot < ShortcutBoxCount; ++slot) {
            shortcutBoxes[slot]->Hide ();
        }
    }
    // The rows LayoutDetails left out for the window's height
    DG::Item* const rows[][2] = { { &licenceLabel, &licenceValue }, { &tapirLabel, &tapirValue }, { &archicadLabel, &archicadValue },
        { &whatIsNewTitle, &changelogText }, { &changesLabel, &changesValue } };
    for (unsigned row = 0; row < 5; ++row) {
        if ((fineRowsLeftOut & (1u << row)) != 0) {
            rows[row][0]->Hide ();
            rows[row][1]->Hide ();
        }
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
                text = GS::UniString::Printf (GetLocalizedString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_VERSION_INSTALLED_PINNED), text.ToPrintf ());
            } else if (isInstalled) {
                text = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_VERSION_INSTALLED), text.ToPrintf ());
            } else if (isPinned) {
                // The only version offered, as the office policy pins it (#3040): not the newest one.
                text = GS::UniString::Printf (GetLocalizedString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_VERSION_PINNED), text.ToPrintf ());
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
    severalShown = false;
    severalHideButton.Hide ();
    severalFavouriteButton.Hide ();
    shareOwnButton.Hide ();
    folderLink.Hide ();
    // The controls of Installed
    DG::Item* const mineItems[] = {
        &resultText, &runButton, &stopButton, &outputButton, &fixButton, &copyButton, &removeButton, &updateButton,
        &folderButton, &keepCheckBox, &whatIsNewTitle, &changelogText, &shortcutLabel, &shortcutPopUp,
        &menuNameLabel, &menuNameEdit, &paletteNameLabel, &paletteNameEdit
    };
    paletteNameClear->Hide ();
    for (DG::Item* item : mineItems) {
        item->SetVisibility (false);
    }
    ShowShortcutBoxes (false);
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
    linkedSponsorUrl = GS::EmptyUniString;
    sponsorLink.Hide ();
    SetLinkStyle (bylineText, false);
    SetLinkStyle (categoryValue, false);
    SetLinkStyle (licenceValue, false);
    SetWarningStyle (archicadValue, false);
    SetWarningStyle (tapirValue, false);
}

// The numbers of the details counted as the filters count them: with Compatible (or
// Incompatible) alone selected, only those scripts
bool ScriptManager::CountsInAvailability (const Script& script) const
{
    const std::vector<DGUserData>& codes = getSelection.codes;
    const bool compatible = std::find (codes.begin (), codes.end (), FilterCompatible) != codes.end ();
    const bool incompatible = std::find (codes.begin (), codes.end (), FilterIncompatible) != codes.end ();
    if (compatible == incompatible) {
        return true;
    }
    GS::UniString reason;
    return FitsThisArchicad (script, reason) == compatible;
}

// "by Parikshit Wadhwa (3 scripts)": the scripts of the catalogue shown that have the same creator; a click shows only
// them on Marketplace. Under it the link to their GitHub Sponsors page, when the catalogue says they have one
// (tools/generate_sponsors.py).
void ScriptManager::ShowAuthorLink (const Script& script)
{
    const GS::UniString key = AuthorKey (script);
    int count = 0;
    for (const Script& other : scripts) {
        if (other.inCatalogue && AuthorKey (other) == key && CountsInAvailability (other)) {
            ++count;
        }
    }
    const GS::UniString author = script.authorName.IsEmpty () ? script.authorGithub : script.authorName;
    bylineText.SetText (count == 1 ? GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BY_AUTHOR_ONE), author.ToPrintf ()) :
        GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_BY_AUTHOR), author.ToPrintf (), count));
    linkedCreator = script.inCatalogue && count > 0 ? key : GS::EmptyUniString;
    SetLinkStyle (bylineText, !linkedCreator.IsEmpty ());
    linkedSponsorUrl = GS::EmptyUniString;
    if (script.authorSponsors && !script.authorGithub.IsEmpty ()) {
        linkedSponsorUrl = "https://github.com/sponsors/" + EncodeUrlComponent (script.authorGithub);
    }
    sponsorLink.SetVisibility (!linkedSponsorUrl.IsEmpty ());
}

// "1.2.0 available", "1.0.0 installed - 1.2.0 available" or "1.2.0 installed (latest)"
void ScriptManager::ShowVersionState (const Script& script)
{
    const MarketplaceInstalls::InstalledScript* installed = GetInstalled (script);
    const ScriptVersion& newest = script.versions.front ();
    const GS::UniString pinnedVersion = OfficePolicy::Current ().PinnedVersion (script.slug);
    // The line only adds to the Version pop-up for an update or a pinned version
    versionStateAddsInfo = installed != nullptr && installed->version != newest.version;
    if (installed != nullptr && !pinnedVersion.IsEmpty () && installed->version == pinnedVersion) {
        // The version the office policy pins (#3040), not necessarily the latest one, as the Version pop-up says.
        versionStateText.SetText (GS::UniString::Printf (GetLocalizedString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_STATE_PINNED),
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
            if (other.inCatalogue && other.category == category && CountsInAvailability (other)) {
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
    fineRowsLeftOut &= 1u;   // the Archicad and Tapir rows are shown again here (LayoutDetails)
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
        IO::Location folderLocation = readmeLocation;
        readmeLocation.AppendToLocal (IO::Name (ReadmeFileName (script->readmeLanguages)));
        std::vector<char> markdown;
        bool hasReadme = MarketplaceInstalls::ReadFileBytes (readmeLocation, markdown) && !markdown.empty ();
        if (!hasReadme) {
            readmeLocation = folderLocation;
            readmeLocation.AppendToLocal (IO::Name ("README.md"));
            hasReadme = MarketplaceInstalls::ReadFileBytes (readmeLocation, markdown) && !markdown.empty ();
        }
        readmeBrowser.SetVisibility (hasReadme);
        readmeWanted = hasReadme;
        const GS::UniString key = hasReadme ? GS::UniString ("file:") + LocationText (readmeLocation) : GS::EmptyUniString;
        if (key != shownReadmeFolder) {
            shownReadmeFolder = key;
            readmeBrowser.LoadHTML (hasReadme ? BuildLocalReadmePage (readmeLocation, markdown) : GS::UniString ("<!DOCTYPE html><html><body></body></html>"));
        }
        return;
    }
    readmeBrowser.SetVisibility (!folder.IsEmpty ());
    readmeWanted = !folder.IsEmpty ();
    // The page is only loaded again for another script: the details are refreshed on every key typed in the search.
    const GS::UniString readmeFile = script != nullptr ? ReadmeFileName (script->readmeLanguages) : GS::UniString ("README.md");
    if (folder + "/" + readmeFile == shownReadmeFolder) {
        return;
    }
    shownReadmeFolder = folder + "/" + readmeFile;
    readmeBrowser.LoadHTML (folder.IsEmpty () ? GS::UniString ("<!DOCTYPE html><html><body></body></html>") : BuildReadmePage (folder, readmeFile, script->screenshots));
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
        // A catalogue on disk (an office file server, or a marketplace simulated offline) has the helpers in
        // builtin-scripts/ next to its catalogue.json, so nothing is downloaded
        GS::UniString helpersBase (HelpersBaseUrl);
        const GS::UniString catalogueUrl = CatalogueUrl ();
        if (OfficePolicy::IsLocalPath (catalogueUrl)) {
            const UIndex slash = catalogueUrl.FindLast ('/');
            const UIndex backslash = catalogueUrl.FindLast ('\\');
            UIndex cut = MaxUIndex;
            if (slash != MaxUIndex && (backslash == MaxUIndex || slash > backslash)) {
                cut = slash;
            } else if (backslash != MaxUIndex) {
                cut = backslash;
            }
            if (cut != MaxUIndex) {
                helpersBase = catalogueUrl.GetSubstring (0, cut + 1) + "builtin-scripts/";
            }
        }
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
            if (!DownloadBytes (helpersBase + relativePath, content, error, true)) {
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
    installed.date = version.date;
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

    UndoAction action;
    action.name = script.name;
    action.movedTo = movedTo;
    action.movedFrom = scriptFolder;
    action.hasInstalled = true;
    action.installed = installed;
    const IO::Location slotTarget = installed.builtIn ? MarketplaceInstalls::GetBuiltInScript (installed.entry) : IO::Location ();
    action.slots = ReplaceShortcutSlots (scriptFolder, true, slotTarget);
    ACAPI_WriteReport (ManagerText (ID_SCRIPT_MANAGER_STRINGS_MOVED_REPORT), false, script.name.ToPrintf (), LocationText (movedTo).ToPrintf ());
    AddUndo (action, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_UNINSTALLED), script.name.ToPrintf ()));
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
    allLocalScripts = localActions.getScripts ();
    KeepScriptsOfFolderTab ();
}

void ScriptManager::CollectLocalSources ()
{
    localSources.Clear ();
    // The four families (#4435), each followed by its places when it has more than one (its scripts of no place, such
    // as those directly in the custom-scripts folder, are one of them, though not a filter of its own)
    GS::Array<GS::UniString> families;
    const Int32 firstSources[] = { ID_LOCAL_SCRIPT_STRINGS_BUILT_IN, ID_LOCAL_SCRIPT_STRINGS_MARKETPLACE, ID_LOCAL_SCRIPT_STRINGS_OFFICE, ID_LOCAL_SCRIPT_STRINGS_MY_SCRIPTS };
    for (Int32 index : firstSources) {
        families.Push (FixedSourceName (index));   // as Tapir > Settings... renamed it
    }
    for (const LocalScript& script : localScripts) {
        if (!script.source.IsEmpty () && !families.Contains (script.source)) {
            families.Push (script.source);
        }
    }
    for (const GS::UniString& family : families) {
        bool hasScript = false;
        bool hasNoPlace = false;
        GS::Array<GS::UniString> places;
        for (const LocalScript& script : localScripts) {
            if (script.source != family) {
                continue;
            }
            hasScript = true;
            if (script.place.IsEmpty ()) {
                hasNoPlace = true;
            } else if (!places.Contains (script.place)) {
                places.Push (script.place);
            }
        }
        if (!hasScript) {
            continue;
        }
        localSources.Push (family);
        if (places.GetSize () + (hasNoPlace ? 1 : 0) > 1) {
            for (const GS::UniString& place : places) {
                localSources.Push (SourceKey (family, place));
            }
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
        changedWhileHidden = true;   // read when the window comes back from the logo
        return;   // Show loads them again
    }
    const GS::UniString openFolder = folderTab;
    LoadLocalScripts ();
    if (folderTab != openFolder) {
        LayoutItems ();   // its folder was removed: Installed again, with its own help under the filters
    } else {
        LayoutRail ();    // a folder added, renamed or removed in Tapir > Settings...
    }
    RefreshAll ();
    if (isOnPaletteTab && !isSavingPalette) {   // a script added, removed, shown or hidden
        LoadPaletteArrangement ();
        RefreshPaletteList (false, false, GS::EmptyUniString);
    }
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
    EnforcePaletteTab ();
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
    if (isOnPaletteTab) {   // the script selected in the Palette tab's list
        // Between a drag and the list made again, the rows do not match the nodes any more
        const short row = paletteList.GetSelectedItem ();
        if (pendingPaletteRefresh || paletteList.GetSelectedCount () != 1 || row < 1 || static_cast<size_t> (row) > paletteRows.size ()) {
            return nullptr;
        }
        const PaletteRow& paletteRow = paletteRows[row - 1];
        if (paletteRow.node >= paletteNodes.size ()) {
            return nullptr;
        }
        const PaletteNode& node = paletteNodes[paletteRow.node];
        if ((paletteRow.child < 0 && node.isFolder) || (paletteRow.child >= 0 && static_cast<size_t> (paletteRow.child) >= node.children.size ())) {
            return nullptr;
        }
        return FindVisibleLocalScript (paletteRow.child < 0 ? node.key : node.children[paletteRow.child]);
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
    // Every script is listed; the search and the filters grey out (light grey, italic) the
    // ones they leave out, as on the Palette tab, and the count above the list says how many they keep
    std::vector<size_t> rows;
    std::vector<bool> keptByFilters (static_cast<size_t> (localScripts.GetSize ()), false);
    for (size_t index : GetScriptsOfTabAndSearch ()) {
        if (MatchesFilters (index, filters)) {
            keptByFilters[index] = true;
        }
    }
    for (UIndex i = 0; i < localScripts.GetSize (); ++i) {
        rows.push_back (static_cast<size_t> (i));
    }
    mineRowsKept = keptByFilters;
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
                return std::string (ToLowerCased (SourceColumnText (script)).ToCStr (CC_UTF8).Get ());
            }
            if (mineSortOrder == MineSortOrder::Shown) {
                return std::string (script.isHidden ? "1" : "0");
            }
            if (mineSortOrder == MineSortOrder::Favourite) {
                return std::string (script.isFavourite ? "0" : "1");
            }
            // By the author; by the date of the newest version, newest first, the scripts without one last.
            if (mineSortOrder == MineSortOrder::Author || mineSortOrder == MineSortOrder::Updated || mineSortOrder == MineSortOrder::Created) {
                const Script* fromMarketplace = GetMarketplaceScript (script);
                if (mineSortOrder == MineSortOrder::Author) {
                    const GS::UniString author = fromMarketplace != nullptr ? fromMarketplace->authorName : script.info.author;
                    return std::string (author.IsEmpty () ? "\x7f" : ToLowerCased (author).ToCStr (CC_UTF8).Get ());
                }
                if (fromMarketplace == nullptr) {
                    return std::string ("\x7f");
                }
                // Each digit turned around (9 - d), so that the newest date comes first; as it is when reversed, the oldest
                // first. Either way the scripts without a date stay last, by name.
                const GS::UniString day = mineSortOrder == MineSortOrder::Created ? CreatedDay (*fromMarketplace) : fromMarketplace->versions.front ().date;
                if (day.IsEmpty ()) {
                    return std::string ("\x7f");
                }
                std::string date (day.ToCStr (CC_UTF8).Get ());
                for (char& c : date) {
                    if (mineSortReversed) {
                        break;
                    }
                    if (c >= '0' && c <= '9') {
                        c = static_cast<char> ('9' - (c - '0'));
                    }
                }
                return date;
            }
            // An update, kept, then the others, as the Status column shows them.
            if (mineSortOrder == MineSortOrder::Shortcut) {
                // Slot 1 to 6, then the scripts on no slot.
                const short slot = palette.FindShortcutSlot (script.fileLocation);
                return std::string (1, static_cast<char> ('0' + (slot >= 0 ? slot : TapirPalette::ScriptShortcutSlotCount)));
            }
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
    if (mineSortReversed && mineSortOrder != MineSortOrder::Updated && mineSortOrder != MineSortOrder::Created) {
        std::reverse (rows.begin (), rows.end ());
    }
    // "11 scripts, all up to date", "11 scripts, 1 update available", "4 of 11 scripts"
    {
        const int total = static_cast<int> (localScripts.GetSize ());
        const int shown = static_cast<int> (std::count (keptByFilters.begin (), keptByFilters.end (), true));
        GS::UniString recap;
        if (shown != total) {
            recap = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_RECAP_SHOWN), shown, total);
        } else {
            recap = GS::UniString::Printf (ManagerText (total == 1 ? ID_SCRIPT_MANAGER_STRINGS_RECAP_ONE : ID_SCRIPT_MANAGER_STRINGS_RECAP_MANY), total);
            // Without a catalogue nothing was checked: says so (the reason in the tooltip)
            recap += ", " + (!hasCatalogue ? ManagerText (ID_SCRIPT_MANAGER_STRINGS_RECAP_NOT_CHECKED) : shownUpdateCount == 0 ? ManagerText (ID_SCRIPT_MANAGER_STRINGS_RECAP_UP_TO_DATE) :
                GS::UniString::Printf (ManagerText (shownUpdateCount == 1 ? ID_SCRIPT_MANAGER_STRINGS_RECAP_ONE_UPDATE : ID_SCRIPT_MANAGER_STRINGS_RECAP_UPDATES), shownUpdateCount));
        }
        recapText.SetText (recap);
    }
    LayoutBottomLine ();   // the count's width

    const Gfx::Color grey (128, 128, 128);
    scriptList.DisableDraw ();
    if (scriptList.GetItemCount () > 0) {
        scriptList.DeleteItem (DG::ListBox::AllItems);
    }
    ForgetHiddenColumnValues ();   // the rows are new
    LayoutScriptListColumns ();   // each tab has its own columns
    selectionBeforeClick.Clear ();   // the rows are new
    clickedRow = 0;
    const bool keepsSeveral = selectedLocalLocations.Contains (selectedLocalLocation);
    GS::Array<short> itemsToSelect;
    short firstKeptItem = 0;
    bool selectedLeftOut = false;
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
        GS::UniString source = SourceColumnText (script);   // the family; the exact place is in the details (#4435)
        if (installed != nullptr && !installed->builtIn) {
            source = GS::UniString::Printf ("%T %T", source.ToPrintf (), installed->version.ToPrintf ());
        }
        scriptList.SetTabItemText (item, ScriptSecondTab, source);
        scriptList.SetTabItemText (item, ScriptAuthorTab, marketplaceScript != nullptr ? marketplaceScript->authorName : script.info.author);
        // The day the installed version came out, saved with the install (shown without the
        // catalogue), else the catalogue's date of that version, else (no install record) its newest
        {
            GS::UniString day;
            const MarketplaceInstalls::InstalledScript* record = !script.marketplaceSlug.IsEmpty () ? installs.Find (script.marketplaceSlug) : nullptr;
            if (record != nullptr && !record->date.IsEmpty ()) {
                day = record->date;
            } else if (marketplaceScript != nullptr && !marketplaceScript->versions.empty ()) {
                day = marketplaceScript->versions.front ().date;
                if (record != nullptr) {
                    for (const ScriptVersion& version : marketplaceScript->versions) {
                        if (version.version == record->version && !version.date.IsEmpty ()) {
                            day = version.date;
                            break;
                        }
                    }
                }
            }
            scriptList.SetTabItemText (item, ScriptUpdatedTab, RelativeDay (day));
        }
        scriptList.SetTabItemText (item, ScriptCreatedTab, marketplaceScript != nullptr ? RelativeDay (CreatedDay (*marketplaceScript)) : GS::EmptyUniString);

        const ScriptVersion* update = marketplaceScript != nullptr ? GetUpdate (*marketplaceScript) : nullptr;
        if (update != nullptr) {
            // "Update" in bold; the version is in the details
            scriptList.SetTabItemText (item, ScriptThirdTab, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_UPDATE_TO), update->version.ToPrintf ()));
            scriptList.SetTabItemFontStyle (item, ScriptThirdTab, DG::Font::Bold);
        } else if (installed != nullptr && installed->builtIn) {
            scriptList.SetTabItemText (item, ScriptThirdTab, ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_KEPT_BUILT_IN));
        } else if (installed != nullptr && installed->keep) {
            scriptList.SetTabItemText (item, ScriptThirdTab, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_KEPT), installed->version.ToPrintf ()));
        } else if (installed != nullptr && hasCatalogue) {
            scriptList.SetTabItemText (item, ScriptThirdTab, ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_UP_TO_DATE));
        }
        // Hidden is not written in the Status column: the crossed-out eye and the grey row show it.
        const short slot = palette.FindShortcutSlot (script.fileLocation);
        if (slot >= 0 && slot < 6) {
            // A green badge with the number, the keys in the details
            // grey on a row the search or the filters leave out
            const short badgeBase = keptByFilters[index] ? ID_SCRIPTMANAGER_SHORTCUT_BADGE1_ICON : ID_SCRIPTMANAGER_SHORTCUT_BADGE_GREY1_ICON;
            scriptList.SetTabItemIcon (item, ScriptShortcutTab, DG::Icon (ACAPI_GetOwnResModule (), static_cast<short> (badgeBase + slot)));
            (void) slotKeys;
        }
        // A hidden script is listed greyed out: it is not in the palette's dropdown.
        if (script.isHidden) {
            for (short column = ScriptStarTab; column <= ScriptCreatedTab; ++column) {
                scriptList.SetTabItemColor (item, column, grey);
            }
        }
        // One the search or the filters leave out, lighter and in italic
        if (!keptByFilters[index]) {
            for (short column = ScriptStarTab; column <= ScriptCreatedTab; ++column) {
                scriptList.SetTabItemColor (item, column, Gfx::Color (0xB8, 0xB8, 0xB8));
                scriptList.SetTabItemFontStyle (item, column, DG::Font::Italic);
            }
        }
        // The selected script, and the others selected with it, when the search and the filters keep them
        // (a greyed-out row cannot be selected)
        if (firstKeptItem == 0 && keptByFilters[index]) {
            firstKeptItem = item;
        }
        if (!selectedLocalLocation.IsEmpty () && script.fileLocation == selectedLocalLocation) {
            if (keptByFilters[index]) {
                itemsToSelect.Push (item);
            } else {
                selectedLeftOut = true;
            }
        } else if (keepsSeveral && selectedLocalLocations.Contains (script.fileLocation) && keptByFilters[index]) {
            itemsToSelect.Push (item);
        }
    }
    // The first script only when none was selected before: a script that is no longer listed (moved, renamed, removed)
    // leaves nothing selected, so Run never starts another script (#4437). One the search or
    // the filters left out gives its place to the first result, and nothing is selected when there is none.
    if (itemsToSelect.IsEmpty () && (selectedLocalLocation.IsEmpty () || selectedLeftOut) && firstKeptItem > 0) {
        itemsToSelect.Push (firstKeptItem);
    }
    for (short item : itemsToSelect) {
        scriptList.SelectItem (item);
    }
    FitScriptListColumns ();   // the columns' widths by what they show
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
// Add scripts...: not with "personalScripts": false, which holds back at once what they make. Each of them, and Share,
// can also be turned off on its own by the policy's "authoring" keys (#4420); the control is then greyed out and its
// tooltip says why.
static bool CanEditInPlace (const LocalScript& script)
{
    return IsOwnFile (script) && OfficePolicy::Current ().allowEdit && !OfficePolicy::Current ().IsInPolicyFolder (script.fileLocation);
}

static bool CanMakeOwnCopy ()
{
    return OfficePolicy::Current ().AllowsMakeOwnCopy ();
}

static bool CanMakeNewScript ()
{
    return OfficePolicy::Current ().AllowsNewScript ();
}

static bool CanAddScripts ()
{
    return OfficePolicy::Current ().AllowsAddScripts ();
}

static bool CanShare ()
{
    return OfficePolicy::Current ().allowShare;
}

// The + button and Add scripts of the rail, whose menu holds New script..., Add scripts... and Share: there unless
// "personalScripts": false, as before; an "authoring" key only greys out its own item of the menu.
static bool HasAddMenu ()
{
    return OfficePolicy::Current ().personalScripts;
}

// The details of the selected script of Installed: what it is, its versions for a marketplace script, and what can be
// done with it.
void ScriptManager::RefreshLocalDetails ()
{
    const LocalScript* script = GetSelectedLocalScript ();
    severalShown = false;
    severalHideButton.Hide ();
    severalFavouriteButton.Hide ();
    shareOwnButton.Hide ();
    folderLink.Hide ();

    // The controls of Marketplace
    installButton.SetVisibility (false);
    followCheckBox.SetVisibility (false);
    ClearLinks ();

    DG::Item* const detailItems[] = {
        &nameText, &bylineText, &licenceLabel, &licenceValue, &whatIsNewTitle, &changelogText, &copyButton, &folderButton,
        &shortcutLabel, &shortcutPopUp, &menuNameLabel, &menuNameEdit, &paletteNameLabel, &paletteNameEdit
    };
    for (DG::Item* item : detailItems) {
        item->SetVisibility (script != nullptr);
    }
    // Six boxes in place of the pop-up
    {
        shortcutPopUp.SetVisibility (false);
    }
    ShowShortcutBoxes (script != nullptr);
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
        if (isOnPaletteTab && paletteFiltering) {
            // A search or a filter without a result: Run, Edit and the bin stay, greyed out
            runButton.Show ();
            runButton.Disable ();
            runButton.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_RUN_SMALL_OFF_ICON));
            copyButton.Show ();
            copyButton.Disable ();
            removeButton.Show ();
            removeButton.Disable ();
            LayoutDetails ();
        }
        return;
    }
    removeButton.Enable ();   // greyed out only while a palette filter has no result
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
        licenceValue.SetText (SourceDetailText (*script));   // the family and where in it (#4435)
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
        fileRowName = script->fileName;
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
            shownLocalSummaryOnly = false;
            if (canTell && readmeExists && MarketplaceInstalls::ReadFileBytes (readmeLocation, markdown, true)) {
                shownLocalPageHasText = true;
                readmeBrowser.LoadHTML (BuildLocalReadmePage (readmeLocation, markdown));
            } else {
                const bool readFailed = !canTell || readmeExists;
                // A short docstring under the title, as on Marketplace; the page only for a long one
                shownLocalSummaryOnly = !readFailed && !script->info.summary.IsEmpty () && GetChangelogHeight (script->info.summary, GetDetailsWidth ()) <= 78;
                shownLocalPageHasText = readFailed || (!script->info.summary.IsEmpty () && !shownLocalSummaryOnly);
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
        readmeWanted = shownLocalPageHasText;
        if (shownLocalSummaryOnly) {
            summaryText.SetText (script->info.summary);
            summaryText.Show ();
        }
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
    copyButton.SetStatus (IsOwnFile (*script) ? CanEditInPlace (*script) : CanMakeOwnCopy ());
    // Uninstall (Use Tapir's version for a kept built-in script), Delete or Remove from list. A script of a folder or
    // repository leaves with its source (the right-click menus), a built-in script cannot be removed.
    shareOwnButton.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SHARE_BUTTON));
    shareOwnButton.SetStatus (CanShare ());
    shareOwnButton.SetVisibility (IsOwnFile (*script) && !HasSeveralLocalSelected ());
    const Int32 removeText = GetRemoveText (*script);
    removeButton.SetVisibility (removeText != 0);
    if (removeText != 0) {
        removeButton.SetText (ManagerText (removeText));
    }
    folderButton.SetText (ManagerText (script->webUrl.IsEmpty () ? ID_SCRIPT_MANAGER_STRINGS_SHOW_IN_FOLDER : ID_SCRIPT_MANAGER_STRINGS_OPEN_ON_GITHUB));
    // Compact details, wide: Delete (Uninstall, Remove from list) a bin at the end of the Run
    // row and Show in folder (Open on GitHub) a folder beside the file, their texts as tooltips. Use Tapir's version
    // keeps its words.
    removeTipText = removeText != 0 ? ManagerText (removeText) : GS::EmptyUniString;
    folderTipText = folderButton.GetText ();
    // Several selected (#4431): Update updates every selected script that has an update, the bin removes every one
    // that can be removed, each saying how many; Update is greyed out when none has one, the bin hidden when none can
    // be removed. The Version pop-up and Keep this version, of the script shown only, are left out.
    batchUpdateShown = false;
    if (HasSeveralLocalSelected ()) {
        int updateCount = 0;
        int removeCount = 0;
        bool anyMarketplace = false;
        for (const LocalScript& selected : GetSelectedLocalScripts ()) {
            updateCount += GetLocalUpdate (selected) != nullptr ? 1 : 0;
            removeCount += GetRemoveText (selected) != 0 ? 1 : 0;
            anyMarketplace = anyMarketplace || GetMarketplaceScript (selected) != nullptr;
        }
        batchUpdateShown = anyMarketplace;
        updateButton.SetVisibility (anyMarketplace);
        updateButton.SetText (updateCount > 0 ? GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_UPDATE), updateCount) :
            ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_UPDATE_SHORT));
        updateButton.SetStatus (updateCount > 0);
        versionLabel.SetVisibility (false);
        versionPopUp.SetVisibility (false);
        keepCheckBox.SetVisibility (false);
        removeButton.SetVisibility (removeCount > 0);
        removeTipText = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_REMOVE), removeCount);
        removeButton.SetText (removeTipText);
    }
    folderLink.SetText (folderTipText);
    folderLink.Show ();
    folderButton.Hide ();   // a link
    severalShown = HasSeveralLocalSelected ();
    severalHideButton.SetVisibility (severalShown);
    severalFavouriteButton.SetVisibility (severalShown);
    if (severalShown) {
        RefreshSeveralDetails ();
        return;
    }
    RefreshShortcutDetails (*script);
    ShowRunResult ();
}

// Several scripts selected: how many and which, with the version of each update, and buttons that act on all of them.
// Nothing of a single script shows. Update and Remove are set by RefreshLocalDetails.
void ScriptManager::RefreshSeveralDetails ()
{
    const std::vector<LocalScript> selected = GetSelectedLocalScripts ();
    DG::Item* const ofOneScript[] = {
        &followCheckBox, &sponsorLink, &summaryText, &versionLabel, &versionPopUp, &versionStateText, &keepCheckBox, &changesLabel, &changesValue,
        &categoryLabel, &categoryValue, &archicadLabel, &archicadValue, &tapirLabel, &tapirValue, &licenceLabel, &licenceValue, &readmeBrowser,
        &reportButton, &reportLink, &folderButton, &folderLink, &paletteNameLabel, &paletteNameEdit, &shortcutLabel, &shortcutPopUp, &shortcutInfoText,
        &menuNameLabel, &menuNameEdit, &runButton, &stopButton, &copyButton, &fixButton, &resultText, &outputButton
    };
    for (DG::Item* item : ofOneScript) {
        item->Hide ();
    }
    paletteNameClear->Hide ();
    ShowShortcutBoxes (false);
    ClearLinks ();
    SetLinkStyle (bylineText, false);
    readmeWanted = false;

    int hiddenCount = 0;
    int favouriteCount = 0;
    GS::UniString names;
    constexpr int mostNames = 16;
    int listed = 0;
    for (const LocalScript& script : selected) {
        hiddenCount += script.isHidden ? 1 : 0;
        favouriteCount += script.isFavourite ? 1 : 0;
        if (listed < mostNames) {
            const ScriptVersion* update = GetLocalUpdate (script);
            names += (listed > 0 ? GS::UniString ("\n") : GS::EmptyUniString) + script.name +
                (update != nullptr ? "  (" + GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_STATUS_UPDATE_TO), update->version.ToPrintf ()) + ")" : GS::EmptyUniString);
            ++listed;
        }
    }
    const int count = static_cast<int> (selected.size ());
    if (count > listed) {
        names += "\n" + GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_MORE), count - listed);
    }
    nameText.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_SELECTED), count));
    bylineText.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_APPLIES));
    whatIsNewTitle.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_LIST_TITLE));
    changelogText.SetText (names);
    DG::Item* const shown[] = { &nameText, &bylineText, &whatIsNewTitle, &changelogText };
    for (DG::Item* item : shown) {
        item->Show ();
    }
    severalHides = hiddenCount < count;
    severalStars = favouriteCount < count;
    severalHideButton.SetText (ManagerText (severalHides ? ID_SCRIPT_MANAGER_STRINGS_SEVERAL_HIDE_BUTTON : ID_SCRIPT_MANAGER_STRINGS_SEVERAL_SHOW_BUTTON));
    severalFavouriteButton.SetText (ManagerText (severalStars ? ID_SCRIPT_MANAGER_STRINGS_SEVERAL_STAR_BUTTON : ID_SCRIPT_MANAGER_STRINGS_SEVERAL_UNSTAR_BUTTON));
    severalHideButton.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), severalHides ? ID_SCRIPTMANAGER_SMALL_EYE_HIDDEN_ICON : ID_SCRIPTMANAGER_SMALL_EYE_ICON));
    severalFavouriteButton.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_SMALL_STAR_ICON));
    severalHideButton.SetStatus (localActions.setHidden != nullptr);
    severalFavouriteButton.SetStatus (localActions.setFavourite != nullptr);
}

// The Shortcut pop-up: None, then each slot with the name of the script on it now, the selected script's slot chosen;
// and the Menu name of that slot, empty for the default "Run Script Shortcut N" and greyed out for None (#4416).
static GS::UniString PaletteRowName (const LocalScript& script);     // below, with the Palette tab
static GS::UniString PaletteShownName (const LocalScript& script);

void ScriptManager::RefreshShortcutDetails (const LocalScript& script)
{
    // The name the palette shows for it, kept when the field leaves the focus
    if (paletteNameKey != script.arrangementKey || !paletteNameEdit.IsFocused ()) {
        paletteNameKey = script.arrangementKey;
        const GS::UniString shown = PaletteShownName (script);
        if (paletteNameEdit.GetText () != shown) {
            paletteNameEdit.SetText (shown);
        }
    }
    paletteNameRenamed = PaletteShownName (script) != PaletteRowName (script);
    if (paletteNameWidth > 0) {
        PlacePaletteName (paletteNameX, paletteNameY, paletteNameWidth);
    }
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
        GS::UniString itemText = name.IsEmpty () ? GS::UniString::Printf ("%d", static_cast<int> (slot + 1)) :
            GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SHORTCUT_ITEM), static_cast<int> (slot + 1), name.ToPrintf ());
        if (palette.IsShortcutSetByPolicy (slot)) {
            // The office policy's slot (#4422): no other script can take it
            itemText = GS::UniString::Printf (GetLocalizedString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_VERSION_PINNED), itemText.ToPrintf ());
        }
        shortcutPopUp.SetItemText (static_cast<short> (slot + 2), itemText);
    }
    const short slot = palette.FindShortcutSlot (script.fileLocation);
    shortcutPopUp.SelectItem (static_cast<short> (slot + 2));   // None is item 1
    // A script on a slot the office policy sets keeps it: its pop-up and boxes do nothing; any other script cannot take
    // such a slot
    const bool slotSetByPolicy = palette.IsShortcutSetByPolicy (slot);
    for (short item = 0; item < TapirPalette::ScriptShortcutSlotCount; ++item) {
        if (palette.IsShortcutSetByPolicy (item) && item != slot) {
            shortcutPopUp.DisableItem (static_cast<short> (item + 2));
        } else {
            shortcutPopUp.EnableItem (static_cast<short> (item + 2));
        }
    }
    shortcutPopUp.SetStatus (!slotSetByPolicy);
    // The boxes: this script's in green, another script's in grey, a free one white
    shortcutOwnSlot = slot;
    for (short box = 0; box < ShortcutBoxCount && box < TapirPalette::ScriptShortcutSlotCount; ++box) {
        const IO::Location assigned = palette.GetShortcutSlot (box);
        GS::UniString name;
        for (const LocalScript& local : localScripts) {
            if (!assigned.IsEmpty () && local.fileLocation == assigned) {
                name = PaletteShownName (local);
                break;
            }
        }
        if (name.IsEmpty () && !assigned.IsEmpty ()) {
            IO::Name fileName;
            if (assigned.GetLastLocalName (&fileName) == NoError) {
                fileName.DeleteExtension ();
                name = fileName.ToString ();
            }
        }
        shortcutSlotNames[box] = name;
        const short iconBase = box == slot ? ID_SCRIPTMANAGER_SHORTCUT_MINE1_ICON : assigned.IsEmpty () && !palette.IsShortcutSetByPolicy (box) ?
            ID_SCRIPTMANAGER_SHORTCUT_FREE1_ICON : ID_SCRIPTMANAGER_SHORTCUT_TAKEN1_ICON;
        shortcutBoxes[box]->SetIcon (DG::Icon (ACAPI_GetOwnResModule (), static_cast<short> (iconBase + box)));
        shortcutBoxes[box]->SetStatus (!slotSetByPolicy && !palette.IsShortcutSetByPolicy (box));
        shortcutBoxes[box]->Invalidate ();
    }
    // No Menu name: the menu item of the script's slot carries its display name, and
    // two grey lines under the boxes say what the menu shows and where its key is given
    {
        menuNameLabel.SetVisibility (false);
        menuNameEdit.SetVisibility (false);
        if (slot >= 0) {
            GS::UniString menuText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_SHORTCUT_MENU_TEXT) + PaletteShownName (script);   // "Tapir: " and its name
            if (slotSetByPolicy) {
                menuText = palette.GetShortcutLabel (slot);   // the office policy's menu name
            } else if (palette.GetShortcutLabel (slot) != menuText) {
                TapirPalette::Instance ().SetShortcutLabel (slot, menuText);
            }
            // The key the slot has in Work Environment (Archicad 29 and later), as the right-click menu showed it before
            const GS::UniString keys = localActions.shortcutKeys ? localActions.shortcutKeys (script.fileLocation) : GS::UniString ();
            const GS::UniString keyLine = keys.IsEmpty () ? ManagerText (ID_SCRIPT_MANAGER_STRINGS_SHORTCUT_SET_KEY) :
                GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SHORTCUT_KEY), keys.ToPrintf ());
            GS::UniString infoText = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SHORTCUT_IN_MENU), menuText.ToPrintf ()) + "\n" + keyLine;
            if (slotSetByPolicy) {
                infoText = GetLocalizedString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_SET_BY_POLICY) + ". " + infoText;
            }
            shortcutInfoText.SetText (infoText);
        } else {
            // The same place without a shortcut, so the boxes do not move under the mouse when one is picked
            shortcutInfoText.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SHORTCUT_PICK));
        }
        shortcutInfoText.Invalidate ();
        shortcutInfoText.SetVisibility (shortcutRowShown);
        shortcutInfoText.Invalidate ();
    }
    const GS::UniString menuName = slot >= 0 ? palette.GetShortcutLabel (slot) : GS::EmptyUniString;
    if (menuNameEdit.GetText () != menuName) {
        menuNameEdit.SetText (menuName);
    }
    menuNameEdit.SetStatus (slot >= 0 && !slotSetByPolicy);
    menuNameLabel.SetStatus (slot >= 0 && !slotSetByPolicy);
    isFillingShortcut = false;
}

void ScriptManager::SetShortcutSlot (const LocalScript& script, short slot)
{
    TapirPalette& palette = TapirPalette::Instance ();
    // The slot it leaves gets back its default menu text (the menu text follows the display name)
    const short oldSlot = palette.FindShortcutSlot (script.fileLocation);
    if (palette.IsShortcutSetByPolicy (oldSlot) || palette.IsShortcutSetByPolicy (slot)) {
        // The office policy sets the slot (#4422): the person cannot change it, and the controls show it again
        RefreshScriptList ();
        return;
    }
    if (oldSlot >= 0 && oldSlot != slot) {
        palette.SetShortcutLabel (oldSlot, GS::EmptyUniString);
    }
    if (slot >= 0) {
        palette.SetShortcutSlot (slot, script.fileLocation);   // takes it off its other slot too
    } else if (oldSlot >= 0) {
        palette.SetShortcutSlot (oldSlot, IO::Location ());
    }
    RefreshScriptList ();   // the Shortcut column, and the details of the script, which stays selected
    if (isOnPaletteTab && !isSavingPalette) {   // the Palette tab's Shortcut column too: else it showed only later
        RefreshPaletteList (false, false, GS::EmptyUniString);
    }
}

// Tapir > Manage Script Shortcuts... opened a dialog of its own until the details' boxes 1 to 6 did the same: the menu
// item now opens this window on Installed, sorted by the Shortcut column, so the scripts with a shortcut come first.
void ScriptManager::ShowShortcuts ()
{
    Show ();
    OpenFolderTab (GS::EmptyUniString);
    mineSortOrder = MineSortOrder::Shortcut;
    mineSortReversed = false;
    RefreshScriptList ();
}

// The Run and Stop buttons and the result of the selected script's last run, wherever it was started. Report a
// problem gives way to the fix button, which reports the failed run.
// The stacked rows of the details follow the result and the fix button
void ScriptManager::ShowRunResult ()
{
    ShowRunResultRows ();
    SyncReportLink ();
    if (GetCurrentTab () == Tab::Mine) {
        LayoutDetails ();
    }
}

void ScriptManager::ShowRunResultRows ()
{
    if (severalShown && GetCurrentTab () == Tab::Mine && !isOnPaletteTab) {
        return;   // the details show several scripts: nothing to run
    }
    const bool onMine = GetCurrentTab () == Tab::Mine;
    const LocalScript* script = GetSelectedLocalScript ();
    const bool hasScript = onMine && script != nullptr;
    const bool isRunning = hasScript && localActions.isRunning (script->fileLocation);

    runButton.SetVisibility (hasScript);
    stopButton.SetVisibility (hasScript);
    resultText.SetVisibility (hasScript);
    runButton.SetStatus (hasScript && !isRunning);
    // An icon with the text, grey while the button cannot be used
    runButton.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), hasScript && !isRunning ? ID_SCRIPTMANAGER_RUN_SMALL_ICON : ID_SCRIPTMANAGER_RUN_SMALL_OFF_ICON));
    stopButton.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), isRunning ? ID_SCRIPTMANAGER_STOP_SMALL_ICON : ID_SCRIPTMANAGER_STOP_SMALL_OFF_ICON));
    stopButton.SetStatus (isRunning);
    if (isRunning) {   // one button: Run, or Stop while it runs
        runButton.Hide ();
    } else {
        stopButton.Hide ();
    }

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
    EnforcePaletteTab ();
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
        } else if (CanMakeOwnCopy ()) {
            MakeOwnCopy (script);
        }
    } else if (ev.GetSource () == &removeButton) {
        if (HasSeveralLocalSelected ()) {
            RemoveSelectedLocal ();   // every selected script that can be removed (#4431)
        } else {
            RemoveLocalScript (script);
        }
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
        ShowColumnMenu ();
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
        // A folder or repository of config.json, a place of Personal (#4435): the office's are the policy's
        GS::UniString key = localSources[static_cast<UIndex> (code - FilterSourceFirst)];
        if (!IsPlaceKey (key)) {
            // Personal of a single place lists no place of its own, so its row stands for that place
            if (key != FixedSourceName (ID_LOCAL_SCRIPT_STRINGS_MY_SCRIPTS)) {
                return;
            }
            GS::UniString onlyPlace;
            for (const LocalScript& script : localScripts) {
                if (script.source != key) {
                    continue;
                }
                if (script.place.IsEmpty () || (!onlyPlace.IsEmpty () && onlyPlace != script.place)) {
                    return;
                }
                onlyPlace = script.place;
            }
            if (onlyPlace.IsEmpty ()) {
                return;
            }
            key = SourceKey (key, onlyPlace);
        }
        const GS::UniString source = KeyPlace (key);
        for (const LocalScript& script : localScripts) {
            if (MatchesSourceKey (script, key) && script.source == FixedSourceName (ID_LOCAL_SCRIPT_STRINGS_MY_SCRIPTS) &&
                (script.kind == LocalScriptKind::LocalFolder || script.kind == LocalScriptKind::Repository)) {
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
    const short row = ev.GetItem ();
    const LocalScript* script = GetLocalScriptOfRow (row);
    if (script == nullptr) {
        return;
    }
    // A right-click on one of several selected scripts keeps the selection: the menu acts on all of them (#4431).
    if (scriptList.GetSelectedItems ().Contains (row) && HasSeveralLocalSelected ()) {
        ShowSeveralContextMenu ();
        if (processed != nullptr) {
            *processed = true;
        }
        return;
    }
    // Else the script under the mouse becomes the selected one, so the details show what the menu acts on.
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
    items.emplace_back (0, GS::EmptyUniString);
    // Greyed out, not left out, when an "authoring" key of the office policy turns it off (#4420)
    std::vector<ULong> disabled;
    if (IsOwnFile (script)) {
        if (CanEditInPlace (script) || !OfficePolicy::Current ().allowEdit) {
            items.emplace_back (EditCommand, LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_MENU_EDIT));
            if (!CanEditInPlace (script)) {
                disabled.push_back (EditCommand);
            }
        }
    } else if (OfficePolicy::Current ().personalScripts) {
        items.emplace_back (CopyCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_MAKE_COPY));
        if (!CanMakeOwnCopy ()) {
            disabled.push_back (CopyCommand);
        }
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
    const Int32 removeText = GetRemoveText (script);
    if (removeText != 0) {
        items.emplace_back (0, GS::EmptyUniString);
        items.emplace_back (RemoveCommand, ManagerText (removeText));
    } else if ((script.kind == LocalScriptKind::LocalFolder || script.kind == LocalScriptKind::Repository) && !script.place.IsEmpty () &&
        script.source == FixedSourceName (ID_LOCAL_SCRIPT_STRINGS_MY_SCRIPTS)) {
        // A folder or repository of config.json; the office's come from its policy (#4435)
        items.emplace_back (0, GS::EmptyUniString);
        items.emplace_back (RemoveSourceCommand, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REMOVE_SOURCE), script.place.ToPrintf ()));
    }
    items.emplace_back (0, GS::EmptyUniString);
    items.emplace_back (ResetColumnsCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_RESET_COLUMNS));

    switch (ShowMenuAtMouse (items, {}, disabled)) {
        case RunCommand:            localActions.run (script.fileLocation); break;
        case StopCommand:           localActions.stop (script.fileLocation); break;
        case EditCommand:           if (CanEditInPlace (script)) { localActions.editFile (script.fileLocation); } break;
        case CopyCommand:           if (CanMakeOwnCopy ()) { MakeOwnCopy (script); } return;
        case ShowInFolderCommand:   localActions.showInFolder (script.fileLocation); break;
        case OpenOnGitHubCommand:   localActions.openWebpage (script.webUrl); break;
        case ShowInPaletteCommand:  ShowInPalette ({ script }, true); return;
        case HideInPaletteCommand:  ShowInPalette ({ script }, false); return;
        case ReportCommand:         ReportProblem (&script, marketplaceScript); break;
        case RemoveCommand:         RemoveLocalScript (script); return;
        case RemoveSourceCommand:   RemoveSource (script); return;
        case ResetColumnsCommand:   ResetColumns (); return;
        default:                    break;
    }
    ShowRunResult ();
}

// The + button: a new script, or a script file added to the list. The folders and GitHub
// repositories the palette lists scripts from are sources, set in Tapir > Settings... (SettingsDialog).
void ScriptManager::ShowAddMenu ()
{
    std::vector<std::pair<ULong, GS::UniString>> items = {
        { NewScriptMenuCommand, newScriptButton.GetText () },
        { AddFileCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ADD_FILE) }
    };
    if (!folderTab.IsEmpty ()) {
        items.push_back ({ 0, GS::EmptyUniString });
        items.push_back ({ OpenFolderCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_TAB_OPEN_FOLDER) });
    }
    // Greyed out by the office policy's "authoring" keys (#4420)
    std::vector<ULong> disabled;
    if (!CanMakeNewScript ()) {
        disabled.push_back (NewScriptMenuCommand);
    }
    if (!CanAddScripts ()) {
        disabled.push_back (AddFileCommand);
    }
    const ULong chosen = ShowMenuAtMouse (items, {}, disabled);
    if (std::find (disabled.begin (), disabled.end (), chosen) != disabled.end ()) {
        return;
    }
    switch (chosen) {
        case NewScriptMenuCommand: NewScript (); break;
        case AddFileCommand:
            if (folderTab.IsEmpty ()) {
                localActions.addScriptWithDialog ();   // refills the palette's list, and with it this one
            } else {
                AddFilesToFolderTab ();
            }
            break;
        case OpenFolderCommand:    localActions.showInFolder (IO::Location (IO::Location (folderTab), IO::Name ("scripts"))); break;
        default:                   break;
    }
}

void ScriptManager::ShowUndo (const GS::UniString& text)
{
    hasUndo = true;
    undoText.SetText (text);
    RefreshTabTexts ();
}

// A script was uninstalled or deleted: Undo puts it back. Alone, it replaces what Undo held, and the text says what
// happened; in an action on several scripts it is added to them, and the action offers Undo once at the end (#4431).
void ScriptManager::AddUndo (const UndoAction& action, const GS::UniString& text)
{
    if (!isBatchRemoving) {
        undo.clear ();
    }
    undo.push_back (action);
    if (!isBatchRemoving) {
        ShowUndo (text);
    }
}

// Puts back what was uninstalled or deleted last, after an action on several scripts all of it: the files, their
// entries in installed.json and their shortcut slots.
void ScriptManager::Undo ()
{
    if (!hasUndo) {
        return;
    }
    const std::vector<UndoAction> actions = undo;
    hasUndo = false;
    undo.clear ();
    RefreshTabTexts ();

    bool anyInstalled = false;
    bool anyFile = false;
    installs = MarketplaceInstalls::Load ();
    // The last removed first, so each slot gets back the script it had before the action
    for (auto it = actions.rbegin (); it != actions.rend (); ++it) {
        const UndoAction& action = *it;
        bool exists = false;
        if (IO::fileSystem.Contains (action.movedFrom, &exists) != NoError || exists ||
            IO::fileSystem.Move (action.movedTo, action.movedFrom) != NoError)
        {
            ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_MOVE_FAILED), LocationText (action.movedTo).ToPrintf (), LocationText (action.movedFrom).ToPrintf ()));
            continue;
        }
        if (action.hasInstalled) {
            anyInstalled = true;
            if (installs.Find (action.installed.slug) == nullptr) {
                installs.scripts.push_back (action.installed);
            }
            if (!MarketplaceInstalls::Save (installs)) {
                ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_WRITE_FAILED), action.name.ToPrintf ()));
            }
        } else {
            anyFile = true;
        }
        if (TapirPalette::HasInstance ()) {
            for (const auto& slot : action.slots) {
                TapirPalette::Instance ().SetShortcutSlot (slot.first, slot.second);
            }
        }
    }
    if (anyInstalled) {
        LoadInstalls ();
        NotifyPalette ();   // refills Installed
        RefreshAll ();
    }
    if (anyFile || !anyInstalled) {
        localActions.reload (false);   // the files put back are listed again
    }
}

// Shows or hides the scripts in the Tapir palette's dropdown; one already shown or hidden is left as it is.
void ScriptManager::ShowInPalette (const std::vector<LocalScript>& targets, bool show)
{
    if (localActions.setHidden == nullptr) {
        return;
    }
    bool hasMarketplace = false;
    for (const LocalScript& target : targets) {
        if (target.isHidden != show) {
            continue;   // already in the new state
        }
        localActions.setHidden (target, !show);   // refills the palette's list, and with it this one
        hasMarketplace = hasMarketplace || target.kind == LocalScriptKind::Marketplace;
    }
    if (hasMarketplace) {
        LoadInstalls ();
    }
    LoadLocalScripts ();
    RefreshAll ();
}

// A copy of the script in the custom-scripts folder, <name>_copy.py, opened in the editor: the user's own to change.
void ScriptManager::MakeOwnCopy (const LocalScript& script)
{
    if (!CanMakeOwnCopy ()) {
        return;
    }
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
        // Asked first, as the bin is a small button
        if (DGAlert (DG_WARNING, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALERT_TITLE),
                GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_DELETE_SCRIPT), script.name.ToPrintf ()),
                ManagerText (ID_SCRIPT_MANAGER_STRINGS_DELETE_SCRIPT_DETAILS),
                ManagerText (ID_SCRIPT_MANAGER_STRINGS_DELETE), ManagerText (ID_SCRIPT_MANAGER_STRINGS_CANCEL)) != DG_OK) {
            return;
        }
        DeleteOwnFile (script);
    } else if (script.kind == LocalScriptKind::Added) {
        localActions.remove (script.fileLocation);   // refills the palette's list, and with it this one
    }
}

// Moves the user's own file to removed-scripts, where Undo takes it back from until Archicad quits.
bool ScriptManager::DeleteOwnFile (const LocalScript& script, bool reload)
{
    const IO::Location removedFolder = MarketplaceInstalls::GetRemovedScriptsFolder ();
    const IO::Location movedTo = UniqueLocation (removedFolder, StemOf (script.fileName), ".py");
    if (IO::fileSystem.CreateFolderTree (removedFolder) != NoError || IO::fileSystem.Move (script.fileLocation, movedTo) != NoError) {
        ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_MOVE_FAILED), LocationText (script.fileLocation).ToPrintf (), LocationText (removedFolder).ToPrintf ()));
        return false;
    }
    UndoAction action;
    action.name = script.name;
    action.movedTo = movedTo;
    action.movedFrom = script.fileLocation;
    action.slots = ReplaceShortcutSlots (script.fileLocation, false, IO::Location ());
    ACAPI_WriteReport (ManagerText (ID_SCRIPT_MANAGER_STRINGS_MOVED_REPORT), false, script.name.ToPrintf (), LocationText (movedTo).ToPrintf ());
    AddUndo (action, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_DELETED), script.name.ToPrintf ()));
    if (reload) {
        localActions.reload (false);   // refills the palette's list, and with it this one
    }
    return true;
}

// New script...: asks for a name, writes the website's first tutorial script under it to the custom-scripts folder,
// lists it and opens it in the editor.
void ScriptManager::NewScript ()
{
    if (!CanMakeNewScript ()) {
        return;
    }
    GS::UniString name;
    if (!AskForText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_NEW_SCRIPT_TITLE), ManagerText (ID_SCRIPT_MANAGER_STRINGS_NEW_SCRIPT_PROMPT), name)) {
        return;
    }
    const IO::Location folder = folderTab.IsEmpty () ? localActions.scriptsFolder () : IO::Location (folderTab);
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
    searchBox.SetText (GS::EmptyUniString);
    localActions.reload (false);   // refills the palette's list, and with it this one
    localActions.editFile (location);
}

// Takes the folder or repository the script comes from out of config.json. Nothing is deleted: only its entry goes.
void ScriptManager::RemoveSource (const LocalScript& script)
{
    const short response = DGAlert (DG_WARNING, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALERT_TITLE),
        GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REMOVE_SOURCE_QUESTION), (script.place.IsEmpty () ? script.source : script.place).ToPrintf ()),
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
    const bool accepted = GetCurrentTab () == Tab::Mine && !files.IsEmpty () && CanAddScripts ();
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
    if (settingWidth) {
        return;
    }
    if (maximised) {
        maximised = false;   // its edge was dragged: this is its own size now
    }
    if (GetClientWidth () < LeastClientWidth () && !IsMaximised ()) {
        KeepLeastWidth ();   // from the whole screen back to its own size, with a side bar opened meanwhile
    }
    LayoutItems ();
}

static void PlaceItem (DG::Item& item, short x, short y, short w, short h)
{
    item.SetPosition (x, y);
    item.SetSize (w, h > 0 ? h : static_cast<short> (1));
}

// The filters (the search and Add script... over them) on the left, the list, the details on the right. Each side bar
// folds to a strip of icon buttons, and the window then is narrower by as much: the list keeps its width.
void ScriptManager::LayoutItems ()
{
    const LayoutGuard layoutGuard (layoutDepth);   // the header's resize events of this layout are not the user's
    const DrawFreeze drawFreeze (*this, drawFreezeDepth);
    const short height = GetClientHeight ();
    const bool onMine = GetCurrentTab () == Tab::Mine;

    // Not between BeginMoveResizeItems and EndMoveResizeItems: moves there are applied twice
    const short paneBottom = PaneBottom (height);
    const short listLeft = ListLeft ();
    const short listTop = ListTop ();
    const short barTop = BarTop ();
    const short listWidth = static_cast<short> (ListRight () - listLeft);
    const short detailsWidth = GetDetailsWidth ();
    const short x = DetailsLeft ();   // the details' left
    // No Close (the window's own close box), no Refresh nor + (the rail has them), no Share (in Add scripts)
    closeButton.SetVisibility (false);
    refreshButton.SetVisibility (false);
    shareButton.SetVisibility (false);
    if (!filtersFolded) {
        const short filtersWidth = GetFiltersWidth ();
        const short filtersLeft = Spacing;
        const short filtersTop = SideBarFiltersTop;
        const short filtersHeight = static_cast<short> (paneBottom - filtersTop);
        // Under the filters, on every page: the button that folds them, and two lines of help beside it
        const short categoriesHeight = static_cast<short> (filtersHeight - StripButtonSize - ButtonGap);   // the creators are a group of this list
        paletteHintText.SetText (PageHintText ());
        paletteHintText.Invalidate ();
        PlaceItem (paletteHintText, static_cast<short> (filtersLeft + StripButtonSize + ButtonGap), static_cast<short> (paneBottom - StripButtonSize + 1), static_cast<short> (filtersWidth - StripButtonSize - ButtonGap), 30);
        paletteHintText.Show ();
        paletteHintText.Invalidate ();
        PlaceItem (categoryList, filtersLeft, filtersTop, filtersWidth, categoriesHeight);
        PlaceItem (creatorList, filtersLeft, static_cast<short> (filtersTop + categoriesHeight + Spacing), filtersWidth, static_cast<short> (filtersHeight - categoriesHeight - Spacing));
        PlaceItem (filtersSplitter, static_cast<short> (listLeft - Spacing / 2 - 3), PaneTop, 6, static_cast<short> (paneBottom - PaneTop));
        categoryList.SetVisibility (true);
        filtersSplitter.SetVisibility (true);
    } else {
        categoryList.SetVisibility (false);
        paletteHintText.Hide ();
        filtersSplitter.SetVisibility (false);
    }
    categoryPopUp.SetVisibility (false);
    creatorList.SetVisibility (false);   // the creators are a group of the filters
    creatorPopUp.SetVisibility (false);
    sortPopUp.SetVisibility (false);     // the headers sort
    fitsCheckBox.SetVisibility (false);  // Compatible is a filter
    // Down to the window's bottom margin
    PlaceItem (scriptList, listLeft, listTop, listWidth, static_cast<short> (paneBottom - listTop));
    // The list's buttons in the row above it: Install / Update and Uninstall, Update all (the Palette tab its own)
    {
        // At least their English widths, wider for a longer text (a translation, the counts): the icon, the text, margins
        const short applyWidth = std::max (MarketButtonWidth, TextButtonWidth (applyButton, applyButton.GetText (), 34));
        const short discardWidth = std::max (static_cast<short> (96), TextButtonWidth (discardButton, discardButton.GetText (), 34));
        PlaceItem (applyButton, listLeft, barTop, applyWidth, 24);
        PlaceItem (discardButton, static_cast<short> (listLeft + applyWidth + ButtonGap), barTop, discardWidth, 24);
    }
    // In the gap between the list and the details, from their top to their bottom (#4399)
    PlaceItem (detailsSplitter, static_cast<short> (x - Spacing / 2 - 3), PaneTop, 6, static_cast<short> (paneBottom - PaneTop));
    detailsSplitter.SetVisibility (!detailsFolded);
    PlaceItem (sortPopUp, static_cast<short> (listLeft + listWidth - 190), PaneTop, 190, 22);
    PlaceItem (fitsCheckBox, listLeft, PaneTop, 60, 18);

    LayoutBottomLine ();

    // The details' bottom rows, ending on the parts' bottom; LayoutDetails places the rows above them and, on Installed,
    // these again. The buttons are two to a row.
    const short half = static_cast<short> ((detailsWidth - ButtonGap) / 2);
    const short secondX = static_cast<short> (x + half + ButtonGap);
    const short secondWidth = static_cast<short> (detailsWidth - half - ButtonGap);
    const short rowStep = static_cast<short> (24 + RowGap);
    const short row1 = static_cast<short> (DetailsBottom (height) - 24);   // Show in folder / Report a problem, Install
    const short row2 = static_cast<short> (row1 - rowStep);    // Make my own copy / Remove
    const short row3 = static_cast<short> (row2 - rowStep);    // Run, Stop / Update
    const short row4 = static_cast<short> ((onMine ? row2 : row3) - rowStep);    // the run result and Details
    const short row5 = static_cast<short> (row4 - rowStep);    // Menu name
    const short row6 = static_cast<short> (row5 - rowStep);    // Shortcut
    const short row7 = static_cast<short> (row6 - rowStep);    // Palette name
    const short valueX = static_cast<short> (x + 105);
    const short valueWidth = static_cast<short> (detailsWidth - 105);
    PlaceItem (paletteNameLabel, x, static_cast<short> (row7 + 3), 100, 18);
    PlacePaletteName (valueX, static_cast<short> (row7 + 1), valueWidth);
    PlaceItem (shortcutLabel, x, static_cast<short> (row6 + 3), 100, 18);
    PlaceItem (shortcutPopUp, valueX, static_cast<short> (row6 + 1), valueWidth, 22);
    PlaceItem (menuNameLabel, x, static_cast<short> (row5 + 3), 100, 18);
    PlaceItem (menuNameEdit, valueX, static_cast<short> (row5 + 1), valueWidth, 22);
    PlaceItem (resultText, x, static_cast<short> (row4 + 3), static_cast<short> (detailsWidth - 70 - ButtonGap), 18);
    PlaceItem (outputButton, static_cast<short> (x + detailsWidth - 70), row4, 70, 24);
    if (onMine) {
        PlaceItem (updateButton, x, row2, half, 24);
        PlaceItem (reportButton, secondX, row2, secondWidth, 24);
        PlaceItem (fixButton, secondX, row2, secondWidth, 24);
        // The bin (PlaceCompactRemoveButton) and the folder beside the file (LayoutDetails)
        PlaceItem (folderButton, static_cast<short> (x + detailsWidth - 32), PaneTop, 32, 24);
    } else {
        const short runWidth = static_cast<short> ((half - ButtonGap) / 2);
        PlaceItem (runButton, x, row3, runWidth, 24);
        PlaceItem (stopButton, static_cast<short> (x + runWidth + ButtonGap), row3, static_cast<short> (half - runWidth - ButtonGap), 24);
        PlaceItem (updateButton, secondX, row3, secondWidth, 24);
        PlaceItem (copyButton, x, row2, half, 24);
        PlaceItem (removeButton, secondX, row2, secondWidth, 24);
        PlaceItem (folderButton, x, row1, half, 24);
        PlaceItem (reportButton, secondX, row1, secondWidth, 24);
        PlaceItem (fixButton, secondX, row1, secondWidth, 24);
    }
    PlaceItem (installButton, x, row1, half, 24);

    LayoutTabs ();
    LayoutDetails ();
    ApplyNarrowVisibility ();
    LayoutScriptListColumns ();
    LayoutFilterColumns ();

    // DG does not repaint the items that were moved or resized by itself: without this part of the window keeps what
    // the other layout drew.
    DG::Item* const allItems[] = {
        &searchBox, &scriptsTab, &availableTab, &catalogueTimeText, &refreshButton, &categoryList,
        &categoryPopUp, &fitsCheckBox, &scriptList, &nameText, &bylineText, &summaryText, &changesLabel, &changesValue,
        &archicadLabel, &archicadValue, &tapirLabel, &tapirValue, &licenceLabel, &licenceValue, &whatIsNewTitle, &changelogText,
        &shareButton, &scriptsPageButton, &closeButton, &installButton, &removeButton, &updateButton,
        &updateAllButton, &readmeBrowser, &resultText, &runButton, &stopButton, &outputButton, &fixButton, &addScriptButton,
        &newScriptButton, &plusButton, &versionPopUp, &sortPopUp, &versionLabel, &copyButton, &keepCheckBox, &folderButton, &reportButton,
        &undoText, &undoButton, &creatorList, &creatorPopUp, &followCheckBox, &applyButton, &discardButton, &categoryLabel,
        &categoryValue, &versionStateText, &shortcutLabel, &shortcutPopUp, &menuNameLabel, &menuNameEdit, &paletteNameLabel, &paletteNameEdit,
        &detailsSplitter, &filtersSplitter, &recapText, &paletteHintText, &reportLink, &sponsorLink, &shortcutInfoText, &railLineBottom,
        &activeFiltersText, &clearFiltersCross,
        &folderLink, &addButton, &severalHideButton, &severalFavouriteButton
    };
    for (DG::Item* item : allItems) {
        item->Invalidate ();
    }
    if (isOnPaletteTab) {   // 
        LayoutPaletteTab ();
        EnforcePaletteTab ();
    }
    EnforceStateVisibility ();
}

// After every layout, page change or opening of the filters, one pass hides what the page,
// the layout and the filters' state do not show, whatever an earlier state left visible (EnterPaletteTab showed the
// filters' old pop-up, LeavePaletteTab puts back the visibility the other page had before it). The details' items
// shown or not by the selected script stay RefreshDetails' and ApplyNarrowVisibility's.
// Installs made before the date was saved get it from the catalogue, once it is read
void ScriptManager::BackfillInstallDates ()
{
    if (!hasCatalogue) {
        return;
    }
    bool changed = false;
    for (MarketplaceInstalls::InstalledScript& installed : installs.scripts) {
        if (!installed.date.IsEmpty ()) {
            continue;
        }
        for (const Script& script : scripts) {
            if (script.slug != installed.slug) {
                continue;
            }
            for (const ScriptVersion& version : script.versions) {
                if (version.version == installed.version && !version.date.IsEmpty ()) {
                    installed.date = version.date;
                    changed = true;
                    break;
                }
            }
            break;
        }
    }
    if (changed) {
        // installed.json read again first, as Install does, so nothing written since is lost
        MarketplaceInstalls::State onDisk = MarketplaceInstalls::Load ();
        for (MarketplaceInstalls::InstalledScript& entry : onDisk.scripts) {
            const MarketplaceInstalls::InstalledScript* known = installs.Find (entry.slug);
            if (entry.date.IsEmpty () && known != nullptr && known->version == entry.version) {
                entry.date = known->date;
            }
        }
        MarketplaceInstalls::Save (onDisk);
    }
}

bool ScriptManager::IsPaletteRowOut (short row) const
{
    return row >= 1 && static_cast<size_t> (row) <= paletteRowsOut.size () && paletteRowsOut[static_cast<size_t> (row - 1)];
}

void ScriptManager::EnforceStateVisibility ()
{
    const auto hide = [] (DG::Item& item) {
        if (item.IsVisible ()) {
            item.Hide ();
        }
    };
    // Never shown in this layout of the window: the filters are a list, the headers sort, the rail refreshes and shares
    DG::Item* const neverShown[] = {
        &categoryPopUp, &creatorPopUp, &creatorList, &sortPopUp, &fitsCheckBox, &shareButton, &closeButton, &refreshButton
    };
    for (DG::Item* item : neverShown) {
        hide (*item);
    }
    if (categoryList.IsVisible () == filtersFolded) {
        categoryList.SetVisibility (!filtersFolded);
    }
    if (!filtersFolded) {
        hide (activeFiltersText);
        hide (clearFiltersCross);
    }
    DG::Item* const paletteOnly[] = {
        &paletteList, &paletteNewFolderButton, &paletteDeleteFolderButton, &paletteMovePopUp   // the hint is every page's
    };
    DG::Item* const paletteNever[] = {
        &paletteFolderLabel, &paletteFolderEdit, &paletteRenameButton, &paletteUpButton, &paletteDownButton, &paletteMoveLabel,
        &paletteResetButton
    };
    for (DG::Item* item : paletteNever) {
        hide (*item);
    }
    if (isOnPaletteTab) {
        for (DG::Item* item : GetPaletteHiddenItems ()) {
            hide (*item);
        }
    } else {
        for (DG::Item* item : paletteOnly) {
            hide (*item);
        }
    }
}

short ScriptManager::ListLeft () const
{
    return static_cast<short> (Spacing + (filtersFolded ? StripButtonSize + ButtonGap : GetFiltersWidth () + Spacing));
}

short ScriptManager::ListRight () const
{
    return detailsFolded ? static_cast<short> (GetClientWidth () - Spacing - StripButtonSize - ButtonGap) :
        static_cast<short> (DetailsLeft () - Spacing);
}

// Level with the filters and the details, and under the buttons of Marketplace and Palette
short ScriptManager::ListTop () const
{
    return static_cast<short> (BarTop () + (HasListBar () ? 34 : 0));
}

short ScriptManager::BarTop () const
{
    return PaneTop;
}

short ScriptManager::DetailsLeft () const
{
    return static_cast<short> (GetClientWidth () - Spacing - GetDetailsWidth ());
}

// The two tabs side by side. Wide: after the search, then the catalogue's time on Marketplace (when there is room for
// it), up to Refresh. Narrow: a row of their own under the search, sharing its width. When the office policy turns the
// marketplace off (#3040), neither tab is shown, as one tab has nothing to switch to, and the line that says why takes
// their place.
// The filters' numbers at the right edge of their lists, whatever their width now
void ScriptManager::LayoutFilterColumns ()
{
    DG::ListBox* const lists[] = { &categoryList, &creatorList };
    for (DG::ListBox* list : lists) {
        const short listWidth = list->GetItemWidth ();
        const short countEnd = static_cast<short> (listWidth - 10 > 60 ? listWidth - 10 : listWidth);
        const short countStart = static_cast<short> (countEnd - 36 > 20 ? countEnd - 36 : 20);
        list->SetTabFieldProperties (CategoryNameTab, 0, countStart, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
        list->SetTabFieldProperties (CategoryCountTab, countStart, countEnd, DG::ListBox::Right, DG::ListBox::NoTruncate, false);
    }
}

void ScriptManager::ShowShortcutBoxes (bool show)
{
    shortcutRowShown = show;
    if (!show) {
        shortcutInfoText.Hide ();
    }
    for (short slot = 0; slot < ShortcutBoxCount; ++slot) {
        shortcutBoxes[slot]->SetVisibility (show);
    }
}

// A box: this script's frees it, another's or a free one gives it to this script (taken off the other)
bool ScriptManager::HandleShortcutBox (const DG::ButtonClickEvent& ev)
{
    for (short slot = 0; slot < ShortcutBoxCount; ++slot) {
        if (ev.GetSource () != shortcutBoxes[slot].get ()) {
            continue;
        }
        const LocalScript* local = GetSelectedLocalScript ();
        if (local != nullptr) {
            const LocalScript copy = *local;
            SetShortcutSlot (copy, slot == shortcutOwnSlot ? static_cast<short> (-1) : slot);
        }
        return true;
    }
    return false;
}

// The list down to the window's bottom margin, like the filters and the details, unless the
// row under it has something: Install and Uninstall, Update all, Undo, the catalogue's time or the office policy's note
void ScriptManager::LayoutListBottom ()
{
    if (isOnPaletteTab) {
        return;
    }
    const short top = ListTop ();
    const short bottom = PaneBottom (GetClientHeight ());   // what is under the list is the bottom line
    const short listHeight = static_cast<short> (bottom - top);
    const DG::Rect listRect = scriptList.GetRect ();
    if (scriptList.GetHeight () != listHeight || listRect.GetTop () != top) {
        scriptList.Invalidate ();
        scriptList.SetPosition (static_cast<short> (listRect.GetLeft ()), top);
        scriptList.SetHeight (listHeight);
        scriptList.Invalidate ();
    }
}

void ScriptManager::LayoutTabs ()
{
    // The pages are the rail's icons, Marketplace | Installed | Palette; the radio buttons stay hidden
    DG::RadioButton* const tabs[] = { &availableTab, &scriptsTab, &paletteTab };
    for (DG::RadioButton* tab : tabs) {
        tab->SetVisibility (false);
    }
    LayoutRail ();
    PlaceTopBar ();
    LayoutListBottom ();
}

// The list's buttons above it on Marketplace (LayoutItems places them) and Palette (LayoutPaletteTab); what the window says
// about the list is in the bottom line.
void ScriptManager::PlaceTopBar ()
{
    LayoutBottomLine ();
}

bool ScriptManager::HasListBar () const
{
    return isOnPaletteTab || GetCurrentTab () == Tab::Get;
}

// The line along the window's bottom, the same on every page: the chosen filters (when the filters are behind their
// button) or the count, Update all, Undo; at the right when the catalogue was read, Refresh and Settings. With less room
// the time goes first, then the undo's text.
// The width a button, link or pop-up needs for its text in its own font: the text and the room given for the icon and margins
short ScriptManager::TextButtonWidth (const DG::Item& item, const GS::UniString& text, short room) const
{
    return static_cast<short> (MeasureDialogItemText (GetId (), item.GetId (), scriptList.GetResolutionFactor (), text, false) + room);
}

void ScriptManager::LayoutBottomLine ()
{
    const short width = GetClientWidth ();
    const short y = BottomRowY (GetClientHeight ());
    const short margin = Spacing;
    const double factor = scriptList.GetResolutionFactor ();
    const auto widthOf = [&] (const DG::Item& item, const GS::UniString& text) {
        return static_cast<short> (MeasureDialogItemText (GetId (), item.GetId (), factor, text, false) + 10);
    };
    railContourBottom.Invalidate ();
    PlaceItem (railContourBottom, 0, static_cast<short> (y - 9), width, 2);
    railContourBottom.Show ();

    short right = static_cast<short> (width - margin);
    const std::pair<DG::CenterText*, DG::IconItem*> actions[] = { { &railSettingsCell, &railSettingsIcon }, { &railRefreshCell, &railRefreshIcon } };
    for (const auto& action : actions) {
        const short actionWidth = static_cast<short> (widthOf (*action.first, action.first->GetText ()) + 4);
        action.first->Invalidate ();
        action.second->Invalidate ();
        PlaceItem (*action.first, static_cast<short> (right - actionWidth), static_cast<short> (y + 3), actionWidth, 18);
        PlaceItem (*action.second, static_cast<short> (right - actionWidth - 16), static_cast<short> (y + 4), 16, 16);
        action.first->Show ();
        action.second->Show ();
        action.first->Invalidate ();
        action.second->Invalidate ();
        right = static_cast<short> (right - actionWidth - 16 - ButtonGap);
    }

    // The buttons always have their place (#4449): the texts share what they leave
    struct LineButton {
        DG::Button* button;
        short       width;
    };
    const LineButton buttons[] = { { &updateAllButton, 104 }, { &undoButton, 64 }, { &scriptsPageButton, 130 } };
    short buttonsWidth = 0;
    for (const LineButton& lineButton : buttons) {
        if (lineButton.button->IsVisible ()) {
            buttonsWidth = static_cast<short> (buttonsWidth + lineButton.width + ButtonGap);
        }
    }
    short left = margin;
    const short textTop = static_cast<short> (y + 3);
    const bool marketplaceOff = OfficePolicy::Current ().marketplaceHidden;
    const bool onGet = GetCurrentTab () == Tab::Get && !isOnPaletteTab;
    const short textRoom = static_cast<short> (right - left - buttonsWidth);
    recapText.Invalidate ();
    const short filtersRight = static_cast<short> (left + std::min<short> (textRoom, 260));
    if (PlaceActiveFilters (left, filtersRight, textTop)) {
        recapText.Hide ();
        left = static_cast<short> (filtersRight + ButtonGap);
    } else {
        const short recapWidth = onGet || recapText.GetText ().IsEmpty () ? static_cast<short> (0) : widthOf (recapText, recapText.GetText ());
        const bool fits = recapWidth > 0 && recapWidth + ButtonGap <= textRoom;
        if (fits) {
            PlaceItem (recapText, left, textTop, recapWidth, 18);
            left = static_cast<short> (left + recapWidth + ButtonGap);
        }
        recapText.SetVisibility (fits);
    }
    recapText.Invalidate ();
    // What was removed, before Undo, when it fits
    const short undoRoom = static_cast<short> (right - left - buttonsWidth - ButtonGap);
    for (const LineButton& lineButton : buttons) {
        if (!lineButton.button->IsVisible ()) {
            continue;
        }
        if (lineButton.button == &undoButton) {
            const short undoWidth = std::min<short> (widthOf (undoText, undoText.GetText ()), undoRoom);
            undoText.Invalidate ();
            undoText.SetVisibility (undoWidth >= 60);
            if (undoWidth >= 60) {
                PlaceItem (undoText, left, textTop, undoWidth, 18);
                left = static_cast<short> (left + undoWidth + ButtonGap);
            }
            undoText.Invalidate ();
        }
        lineButton.button->Invalidate ();
        PlaceItem (*lineButton.button, left, y, lineButton.width, 24);
        lineButton.button->Invalidate ();
        left = static_cast<short> (left + lineButton.width + ButtonGap);
    }
    // When the catalogue was read, or why there is no marketplace (#3040)
    if (marketplaceOff) {
        catalogueTimeText.SetText (GetLocalizedString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_MARKETPLACE_HIDDEN));
    }
    catalogueTimeText.SetTextColor (Gfx::Color (0x80, 0x80, 0x80));
    const short timeWidth = widthOf (catalogueTimeText, catalogueTimeText.GetText ());
    const bool timeFits = !catalogueTimeText.GetText ().IsEmpty () && left + timeWidth <= right;
    catalogueTimeText.Invalidate ();
    if (timeFits) {
        PlaceItem (catalogueTimeText, static_cast<short> (right - timeWidth), textTop, timeWidth, 18);
    }
    catalogueTimeText.SetVisibility (timeFits);
    catalogueTimeText.Invalidate ();
}

bool ScriptManager::HasDetailsStrip () const
{
    return detailsFolded && GetCurrentTab () == Tab::Mine;   // Marketplace has Install and Uninstall above its list
}

std::vector<DG::Button*> ScriptManager::StripButtons ()
{
    return { &runButton, &stopButton, &copyButton, &shareOwnButton, &updateButton, &severalHideButton, &severalFavouriteButton, &removeButton };
}

// Run (or Stop), Edit, Update and Remove one under the other, their words as tooltips; several scripts selected: what acts
// on all of them.
void ScriptManager::LayoutDetailsStrip ()
{
    if (!HasDetailsStrip ()) {
        return;
    }
    SetIconWhenEnabled (updateButton, ID_SCRIPTMANAGER_SMALL_UPDATE_ICON);
    SetIconWhenEnabled (copyButton, ID_SCRIPTMANAGER_SMALL_EDIT_ICON);
    SetIconWhenEnabled (shareOwnButton, ID_SCRIPTMANAGER_SMALL_SHARE_ICON);
    SetIconWhenEnabled (removeButton, ID_SCRIPTMANAGER_TRASH_ICON);
    const short x = static_cast<short> (GetClientWidth () - Spacing - StripButtonSize);
    short y = BarTop ();
    for (DG::Button* button : StripButtons ()) {
        if (!button->IsVisible ()) {
            continue;
        }
        if (!button->IsEnabled () && button != &runButton) {
            button->Hide ();   // without its words a greyed out button says nothing
            continue;
        }
        if (!button->GetText ().IsEmpty ()) {
            stripTexts[button] = button->GetText ();
            button->SetText (GS::EmptyUniString);
        }
        button->Invalidate ();
        PlaceItem (*button, x, y, StripButtonSize, StripButtonSize);
        button->Invalidate ();
        y = static_cast<short> (y + StripButtonSize + RowGap);
    }
}

void ScriptManager::RestoreStripTexts ()
{
    for (DG::Button* button : StripButtons ()) {
        const auto text = stripTexts.find (button);
        if (text != stripTexts.end () && button->GetText ().IsEmpty ()) {
            button->SetText (text->second);
        }
    }
    stripTexts.clear ();
}

// A side bar folds away or comes back, and the list takes or gives the room; kept in palette.json.
void ScriptManager::FoldSideBar (bool filters)
{
    const short listWidth = static_cast<short> (ListRight () - ListLeft ());
    const short filtersWidth = filters && filtersFolded && savedFiltersWidth > 0 ? savedFiltersWidth : GetFiltersWidth ();
    const short detailsWidth = !filters && detailsFolded && savedDetailsWidth > 0 ? savedDetailsWidth : GetDetailsWidth ();
    bool& folded = filters ? filtersFolded : detailsFolded;
    folded = !folded;
    SaveWidths ();
    const short strip = static_cast<short> (Spacing + StripButtonSize + ButtonGap);
    const short wanted = static_cast<short> (listWidth + (filtersFolded ? strip : static_cast<short> (filtersWidth + 2 * Spacing)) +
        (detailsFolded ? strip : static_cast<short> (detailsWidth + 2 * Spacing)));
    // Not while the window's drawing is off: Windows then leaves its title bar and its edge at the old width
    SetWindowWidth (std::max (wanted, LeastClientWidth ()));
    const DrawFreeze drawFreeze (*this, drawFreezeDepth);
    LayoutItems ();
    RefreshDetails ();   // shows the details' rows again, or hides them
    RefreshFiltersToggle ();
    EnforceStateVisibility ();
}

// The side bars that are open at their own width, or as dragged when that is narrower, and the list's least
short ScriptManager::LeastClientWidth () const
{
    const short strip = static_cast<short> (Spacing + StripButtonSize + ButtonGap);
    return static_cast<short> (MinListWidth + (filtersFolded ? strip : static_cast<short> (LeastBarWidth (savedFiltersWidth, DefaultFiltersWidth, MinFiltersWidth) + 2 * Spacing)) +
        (detailsFolded ? strip : static_cast<short> (LeastBarWidth (savedDetailsWidth, DefaultDetailsWidth, MinDetailsWidth) + 2 * Spacing)));
}

// A window kept from before may be narrower than that
void ScriptManager::KeepLeastWidth ()
{
    SetWindowWidth (std::max (GetClientWidth (), LeastClientWidth ()));
}

void ScriptManager::SetWindowWidth (short width)
{
    settingWidth = true;
    SetMinClientSize (LeastClientWidth (), MinHeight);
    if (GetClientWidth () != width && !IsMaximised ()) {   // one that fills the screen still does: the list takes the room
        SetClientSize (width, GetClientHeight ());
#if defined (WINDOWS)
        KeepWindowOnScreen (GetWindow ());
#else
        KeepInScreen ();
#endif
    }
    settingWidth = false;
}

bool ScriptManager::IsMaximised () const
{
    return maximised || IsWindowMaximised (GetWindow ());
}

// The screen the middle of the window is on, without the menu bar and the Dock (the taskbar)
DG::NativeRect ScriptManager::UsableScreen () const
{
    const DG::NativeRect frame = GetFrameRect ();
    const auto x = (frame.GetLeft () + frame.GetRight ()) / 2;
    const auto y = (frame.GetTop () + frame.GetBottom ()) / 2;
    GS::Array<DG::NativeRect> screens;
    DG::GetMonitorRects (screens, true);
    for (const DG::NativeRect& screen : screens) {
        if (x >= screen.GetLeft () && x < screen.GetRight () && y >= screen.GetTop () && y < screen.GetBottom ()) {
            return screen;
        }
    }
    return screens.IsEmpty () ? frame : screens[0];
}

void ScriptManager::ToggleMaximised ()
{
    settingWidth = true;
    if (maximised) {
        maximised = false;
        SetClientSize (std::max (ownWidth, LeastClientWidth ()), ownHeight);
        SetFramePosition (ownPosition);
    } else {
        const DG::NativeRect screen = UsableScreen ();
        const DG::NativeRect frame = GetFrameRect ();
        ownPosition = DG::NativePoint (frame.GetLeft (), frame.GetTop ());
        ownWidth = GetClientWidth ();
        ownHeight = GetClientHeight ();
        // The screen's units in the window's own: by how much its frame grows with 100 more
        SetClientSize (static_cast<short> (ownWidth + 100), ownHeight);
        const DG::NativeRect wider = GetFrameRect ();
        const double frameWidth = (frame.GetRight () - frame.GetLeft ()).GetValue ();
        const double frameHeight = (frame.GetBottom () - frame.GetTop ()).GetValue ();
        const double grown = ((wider.GetRight () - wider.GetLeft ()).GetValue () - frameWidth) / 100.0;
        const double scale = grown > 0.5 ? grown : 1.0;
        const double width = ((screen.GetRight () - screen.GetLeft ()).GetValue () - frameWidth) / scale + ownWidth;
        const double height = ((screen.GetBottom () - screen.GetTop ()).GetValue () - frameHeight) / scale + ownHeight;
        maximised = true;
        SetFramePosition (DG::NativePoint (screen.GetLeft (), screen.GetTop ()));
        SetClientSize (std::max (static_cast<short> (width), LeastClientWidth ()), std::max (static_cast<short> (height), MinHeight));
    }
    settingWidth = false;
    LayoutItems ();
}

// The details' rows, one under the other from the top, leaving out the hidden ones; the README fills what is left
// above the bottom rows (wide layout only).
void ScriptManager::LayoutDetails ()
{
    short topEnd = 0;
    short bottomStart = 0;
    if (detailsFolded) {
        // Folded: ApplyNarrowVisibility hides them, the list has their place
        folderIcon.Hide ();
        reportIcon.Hide ();
        LayoutDetailsStrip ();
        return;
    }
    // What only informs goes when there is no room for it: Licence, Tapir needed, Archicad, then the file's name and What
    // it changes. Everything that does something stays (#4449)
    DG::Item* const rows[][2] = { { &licenceLabel, &licenceValue }, { &tapirLabel, &tapirValue }, { &archicadLabel, &archicadValue },
        { &whatIsNewTitle, &changelogText }, { &changesLabel, &changesValue } };
    for (unsigned row = 0; row < 5; ++row) {
        if ((fineRowsLeftOut & (1u << row)) != 0) {
            rows[row][0]->Show ();
            rows[row][1]->Show ();
        }
    }
    fineRowsLeftOut = 0;
    railLineBottom.Hide ();
    for (unsigned row = 0; ; ++row) {
        PlaceDetails (PaneTop, topEnd, bottomStart);
        if (severalShown || topEnd <= bottomStart || row >= 5) {
            break;
        }
        if (rows[row][0]->IsVisible ()) {
            rows[row][0]->Hide ();
            rows[row][1]->Hide ();
            fineRowsLeftOut |= 1u << row;
        }
    }
}

// The details' rows from top down, one under the other, leaving out the hidden ones; on Installed the rows under them
// from the bottom up; the README fills what is left between them. Gives where the rows above and below end.
void ScriptManager::PlaceDetails (short firstTop, short& topEnd, short& bottomStart)
{
    if (!stripTexts.empty ()) {
        RestoreStripTexts ();
    }
    folderIcon.SetVisibility (folderLink.IsVisible ());
    reportIcon.SetVisibility (reportLink.IsVisible ());
    SetIconWhenEnabled (updateButton, ID_SCRIPTMANAGER_SMALL_UPDATE_ICON);
    SetIconWhenEnabled (copyButton, ID_SCRIPTMANAGER_SMALL_EDIT_ICON);
    SetIconWhenEnabled (shareOwnButton, ID_SCRIPTMANAGER_SMALL_SHARE_ICON);
    SetIconWhenEnabled (removeButton, ID_SCRIPTMANAGER_TRASH_ICON);
    const short height = GetClientHeight ();
    // DG does not repaint what a moved item leaves behind (the details drew over themselves until the window
    // was resized): the old places are invalidated before the moves and the new ones after
    DG::Item* const detailItems[] = {
        &nameText, &bylineText, &followCheckBox, &sponsorLink, &summaryText, &versionLabel, &versionPopUp, &versionStateText, &keepCheckBox,
        &changesLabel, &changesValue, &categoryLabel, &categoryValue, &archicadLabel, &archicadValue, &tapirLabel, &tapirValue,
        &licenceLabel, &licenceValue, &whatIsNewTitle, &changelogText, &readmeBrowser
    };
    for (DG::Item* item : detailItems) {
        item->Invalidate ();
    }
    struct InvalidateAfter {
        DG::Item* const* items;
        size_t count;
        ~InvalidateAfter () { for (size_t i = 0; i < count; ++i) { items[i]->Invalidate (); } }
    } invalidateAfter { detailItems, sizeof (detailItems) / sizeof (detailItems[0]) };
    // The whole details column, aligned with its buttons, a spacing from the list
    const short w = GetDetailsWidth ();
    const short x = DetailsLeft ();
    const short valueX = static_cast<short> (x + 105);
    const short valueWidth = static_cast<short> (w - 105);
    // The name as the title, the author line with Follow beside it, the version line (#4426)
    short y = firstTop;
    const short nameWidth = w;
    // A long name on two lines, the first where it always is
    const short nameHeight = GetChangelogHeight (nameText.GetText (), nameWidth) > 22 ? 40 : 22;
    PlaceItem (nameText, x, y, nameWidth, nameHeight);
    y = static_cast<short> (y + nameHeight + RowGap);
    // No room kept for a missing author line: the rows under it move up
    if (bylineText.IsVisible () && !bylineText.GetText ().IsEmpty ()) {
        PlaceItem (bylineText, x, y, static_cast<short> (followCheckBox.IsVisible () ? w - 80 : w), 18);
        PlaceItem (followCheckBox, static_cast<short> (x + w - 76), y, 76, 18);
        y = static_cast<short> (y + 20);
        // The version once, in the Version row (below), not under the author
        if (GetChangelogHeight (bylineText.GetText (), w) > 18) {
            // A script on disk's author line that needs two lines
            PlaceItem (bylineText, x, static_cast<short> (y - 20), w, 32);
            y = static_cast<short> (y + 14);
        }
        y = static_cast<short> (y + RowGap);
    } else {
        // An empty author line stayed where the script before had it, over the name in the small window
        bylineText.Hide ();
        PlaceItem (followCheckBox, static_cast<short> (x + w - 76), y, 76, 18);
    }
    if (sponsorLink.IsVisible ()) {
        PlaceItem (sponsorLink, x, y, w, 18);
        y = static_cast<short> (y + 18 + RowGap);
    }
    if (summaryText.IsVisible ()) {
        // The description under the title, as many lines as it needs (a long one is the page's)
        short summaryHeight = GetChangelogHeight (summaryText.GetText (), w);
        summaryHeight = summaryHeight < 18 ? static_cast<short> (18) : summaryHeight > 78 ? static_cast<short> (78) : summaryHeight;
        PlaceItem (summaryText, x, y, w, summaryHeight);
        y = static_cast<short> (y + summaryHeight + Spacing);
    }
    // The Version pop-up at most 195 pixels wide, Keep this version at its right when there is
    // room for it, else under it
    const short versionWidth = valueWidth > 195 ? static_cast<short> (195) : valueWidth;
    const short keepBesideWidth = static_cast<short> (valueWidth - versionWidth - ButtonGap);
    const bool keepBeside = versionPopUp.IsVisible () && keepCheckBox.IsVisible () && keepBesideWidth >= 120;
    if (versionPopUp.IsVisible ()) {
        PlaceItem (versionLabel, x, static_cast<short> (y + 2), 100, 18);
        PlaceItem (versionPopUp, valueX, y, versionWidth, 22);
        if (keepBeside) {
            keepCheckBox.Invalidate ();
            PlaceItem (keepCheckBox, static_cast<short> (valueX + versionWidth + ButtonGap), static_cast<short> (y + 2), keepBesideWidth, 18);
            keepCheckBox.Invalidate ();
        }
        y = static_cast<short> (y + 22 + RowGap);
        // An update available or a pinned version, which the pop-up's items do not say, under it
        if (versionStateText.IsVisible () && versionStateAddsInfo) {
            PlaceItem (versionStateText, valueX, y, valueWidth, 16);
            y = static_cast<short> (y + 18);
        } else {
            versionStateText.SetVisibility (false);
        }
    } else if (versionStateText.IsVisible ()) {
        // No versions to choose: a plain Version row
        versionLabel.SetVisibility (true);
        PlaceItem (versionLabel, x, y, 100, 18);
        PlaceItem (versionStateText, valueX, static_cast<short> (y + 1), valueWidth, 16);
        y = static_cast<short> (y + 20);
    }
    if (keepCheckBox.IsVisible () && !keepBeside) {
        // Under the version, in the values' column
        PlaceItem (keepCheckBox, valueX, y, valueWidth, 18);
        y = static_cast<short> (y + 18 + RowGap);
    }
    const std::pair<DG::Item*, DG::Item*> rows[] = {
        { &changesLabel, &changesValue }, { &categoryLabel, &categoryValue }, { &archicadLabel, &archicadValue },
        { &tapirLabel, &tapirValue }, { &licenceLabel, &licenceValue }
    };
    for (const auto& row : rows) {
        if (row.first->IsVisible ()) {
            // A requirement that is not met says what to do, on two lines when one is too short for it.
            const GS::UniString text = row.second == &tapirValue ? tapirValue.GetText () : row.second == &archicadValue ? archicadValue.GetText () : GS::EmptyUniString;
            // One line keeps the row's 18 pixels, so the value (centred in its rectangle) stays level with its label: the
            // characters counted as such (a ✓ or a dash is one, not its three bytes), about 5.5 pixels each
            Int32 characters = 0;
            const std::string bytes (text.ToCStr (CC_UTF8).Get ());
            for (char c : bytes) {
                if ((static_cast<unsigned char> (c) & 0xC0) != 0x80) {
                    ++characters;
                }
            }
            const Int32 perLine = valueWidth * 2 / 11 > 1 ? valueWidth * 2 / 11 : 1;
            const Int32 lines = text.IsEmpty () ? 1 : (characters + perLine - 1) / perLine;
            const short rowHeight = lines >= 3 ? 46 : lines == 2 ? 32 : 18;
            PlaceItem (*row.first, x, y, 100, 18);
            PlaceItem (*row.second, valueX, y, valueWidth, rowHeight);
            y = static_cast<short> (y + rowHeight + RowGap);
        }
    }
    // Installed with no update: File as a row like Licence, the name on one line and the folder at its end
    const bool fileRow = whatIsNewTitle.IsVisible () && GetCurrentTab () == Tab::Mine &&
        whatIsNewTitle.GetText () == ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILE_LABEL);
    whatIsNewTitle.SetFontSize (fileRow ? DG::Font::Small : DG::Font::Large);
    whatIsNewTitle.SetFontStyle (fileRow ? DG::Font::Plain : DG::Font::Bold);
    if (fileRow) {
        const bool folderShown = folderButton.IsVisible ();
        const short textWidth = static_cast<short> (folderShown ? valueWidth - 28 - ButtonGap : valueWidth);
        // One line: a name too long for it ends with "..."
        const Int32 fits = textWidth * 2 / 11 > 4 ? textWidth * 2 / 11 : 4;
        GS::UniString shownName = fileRowName;
        if (static_cast<Int32> (shownName.GetLength ()) > fits) {
            shownName = shownName.GetPrefix (static_cast<USize> (fits - 3)) + "...";
        }
        if (changelogText.GetText () != shownName) {
            changelogText.SetText (shownName);
        }
        PlaceItem (whatIsNewTitle, x, y, 100, 18);
        PlaceItem (changelogText, valueX, static_cast<short> (y + 2), textWidth > 20 ? textWidth : static_cast<short> (20), 18);   // level with its label
        if (folderShown) {
            folderButton.Invalidate ();
            PlaceItem (folderButton, static_cast<short> (x + w - 28), static_cast<short> (y - 3), 28, 24);
            folderButton.Invalidate ();
        }
        y = static_cast<short> (y + 18 + RowGap);
    }
    short changelogTop = 0;   // the changelog's top and height when it is under its title, for the rows stacked below
    short changelogHeight = 0;
    if (!fileRow && whatIsNewTitle.IsVisible ()) {
        y = static_cast<short> (y + Spacing - RowGap);
        PlaceItem (whatIsNewTitle, x, y, w, 18);
        // On Installed, the folder button beside the file's name
        const bool folderBeside = GetCurrentTab () == Tab::Mine && folderButton.IsVisible ();
        const short textWidth = static_cast<short> (folderBeside ? w - 32 - ButtonGap : w);
        changelogHeight = GetChangelogHeight (changelogText.GetText (), textWidth);   // the lines it needs (#3480)
        changelogTop = static_cast<short> (y + 18 + RowGap);
        PlaceItem (changelogText, x, changelogTop, textWidth, changelogHeight);
        if (folderBeside) {
            folderButton.Invalidate ();
            PlaceItem (folderButton, static_cast<short> (x + w - 32), static_cast<short> (y + 18 + RowGap - 4), 32, 24);
            folderButton.Invalidate ();
        }
        y = static_cast<short> (y + 18 + RowGap + changelogHeight);
    }
    y = static_cast<short> (y + Spacing - RowGap);
    // On Marketplace the README fills the column; on Installed the rows under it are stacked
    // from the bottom, only those that show: Run, Stop, Edit and the bin; Update and the fix; the run result; Menu
    // name (with a shortcut); the shortcut boxes; Palette name; Report a problem
    short bottomTop = static_cast<short> (DetailsBottom (height) + Spacing);
    if (GetCurrentTab () == Tab::Mine) {
        const short half = static_cast<short> ((w - ButtonGap) / 2);
        short top = static_cast<short> (DetailsBottom (height) + RowGap);
        auto nextRow = [&] (short rowHeight) {
            top = static_cast<short> (top - RowGap - rowHeight);
            return top;
        };
        // The last row shares its width among what the script has: Update, Edit (a copy), Remove
        const auto shareRow = [&] (std::initializer_list<DG::Item*> items) {
            short count = 0;
            for (DG::Item* item : items) {
                count = static_cast<short> (count + (item->IsVisible () ? 1 : 0));
            }
            if (count == 0) {
                return;
            }
            const short r = nextRow (24);
            const short each = static_cast<short> ((w - (count - 1) * ButtonGap) / count);
            short left = x;
            for (DG::Item* item : items) {
                if (item->IsVisible ()) {
                    item->Invalidate ();
                    PlaceItem (*item, left, r, each, 24);
                    item->Invalidate ();
                    left = static_cast<short> (left + each + ButtonGap);
                }
            }
        };
        if (severalShown) {
            shareRow ({ &removeButton });
            shareRow ({ &severalHideButton, &severalFavouriteButton });
            shareRow ({ &updateButton });
        } else {
            shareRow ({ &updateButton, &copyButton, &shareOwnButton, &removeButton });
            shareRow ({ &fixButton });
            shareRow ({ &runButton, &stopButton });   // Run, or Stop while it runs (ShowRunResultRows)
        }
        if (resultText.GetText ().IsEmpty ()) {
            resultText.Hide ();
        }
        if (resultText.IsVisible () || outputButton.IsVisible ()) {
            const short r = nextRow (24);
            PlaceItem (resultText, x, static_cast<short> (r + 3), static_cast<short> (w - 70 - ButtonGap), 18);
            PlaceItem (outputButton, static_cast<short> (x + w - 70), r, 70, 24);
        }
        if (shortcutInfoText.IsVisible ()) {
            const short infoHeight = std::min<short> (46, std::max<short> (18, GetChangelogHeight (shortcutInfoText.GetText (), w)));
            const short r = nextRow (infoHeight);
            shortcutInfoText.Invalidate ();
            PlaceItem (shortcutInfoText, x, r, w, infoHeight);
            shortcutInfoText.Invalidate ();
        }
        if (shortcutRowShown || shortcutPopUp.IsVisible ()) {
            const short r = nextRow (24);
            PlaceItem (shortcutLabel, x, static_cast<short> (r + 3), 100, 18);
            PlaceItem (shortcutPopUp, valueX, static_cast<short> (r + 1), valueWidth, 22);
            for (short slot = 0; slot < ShortcutBoxCount; ++slot) {
                shortcutBoxes[slot]->Invalidate ();
                PlaceItem (*shortcutBoxes[slot], static_cast<short> (valueX + slot * (24 + 6)), r, 24, 24);
                shortcutBoxes[slot]->Invalidate ();
            }
        }
        if (paletteNameEdit.IsVisible ()) {
            const short r = nextRow (24);
            PlaceItem (paletteNameLabel, x, static_cast<short> (r + 3), 100, 18);
            PlacePaletteName (valueX, static_cast<short> (r + 1), valueWidth);
        }
        railLineBottom.Hide ();
        if (reportLink.IsVisible () || folderLink.IsVisible ()) {
            // Beside the button that folds the details; in a narrow column in a row of their own
            const short besideHalf = static_cast<short> ((w - StripButtonSize - 2 * ButtonGap) / 2);
            const short linkNeed = std::max (TextButtonWidth (reportLink, reportLink.GetText (), 6), TextButtonWidth (folderLink, folderLink.GetText (), 6));
            const bool beside = besideHalf >= 22 + std::max (static_cast<short> (94), linkNeed);
            const short r = beside ? static_cast<short> (PaneBottom (height) - StripButtonSize + 7) : nextRow (18);
            const short linkHalf = beside ? besideHalf : half;
            const short reportLeft = static_cast<short> (x + linkHalf + ButtonGap);
            reportLink.Invalidate ();
            folderLink.Invalidate ();
            folderIcon.Invalidate ();
            reportIcon.Invalidate ();
            PlaceItem (folderIcon, x, static_cast<short> (r + 1), 16, 16);
            PlaceItem (folderLink, static_cast<short> (x + 22), r, static_cast<short> (linkHalf - 22), 18);
            PlaceItem (reportIcon, reportLeft, static_cast<short> (r + 1), 16, 16);
            PlaceItem (reportLink, static_cast<short> (reportLeft + 22), r, static_cast<short> (linkHalf - 22), 18);
            folderIcon.Invalidate ();
            reportIcon.Invalidate ();
            reportLink.Invalidate ();
            folderLink.Invalidate ();
        }
        bottomTop = top;
        DG::Item* const stacked[] = { &runButton, &stopButton, &copyButton, &updateButton, &fixButton, &resultText, &outputButton,
            &menuNameLabel, &menuNameEdit, &shortcutLabel, &paletteNameLabel, &paletteNameEdit, &reportButton, &removeButton };
        for (DG::Item* item : stacked) {
            item->Invalidate ();
        }
    }
    if (GetCurrentTab () != Tab::Mine) {
        railLineBottom.Invalidate ();   // the line above Display name is Installed's and the Palette's only
        railLineBottom.Hide ();
    }
    if (GetCurrentTab () != Tab::Mine && reportLink.IsVisible ()) {
        // Marketplace: the link under the README, beside the button that folds the details
        reportLink.Invalidate ();
        const short reportWidth = std::max (static_cast<short> (96), TextButtonWidth (reportLink, reportLink.GetText (), 6));
        PlaceItem (reportLink, static_cast<short> (x + 22), static_cast<short> (PaneBottom (height) - StripButtonSize + 7),
            std::min (reportWidth, static_cast<short> (std::max (w - 22, 40))), 18);
        PlaceItem (reportIcon, x, static_cast<short> (PaneBottom (height) - StripButtonSize + 8), 16, 16);
        reportLink.Invalidate ();
    }
    // The changelog ends above the rows stacked under it: in a low window it ran under Display name and the shortcut
    if (changelogHeight > 0 && changelogTop + changelogHeight > bottomTop - Spacing) {
        changelogText.Invalidate ();
        const short changelogRoom = static_cast<short> (bottomTop - Spacing - changelogTop);
        changelogText.SetHeight (static_cast<short> (std::max (changelogRoom, static_cast<short> (1))));
        changelogText.Invalidate ();
        // Not one line of it: no title over nothing, and the folder button on the title's row, above the stacked rows
        if (changelogRoom < 18) {
            const short titleTop = static_cast<short> (changelogTop - 18 - RowGap);
            whatIsNewTitle.Invalidate ();
            whatIsNewTitle.SetHeight (1);
            if (GetCurrentTab () == Tab::Mine && folderButton.IsVisible ()) {
                folderButton.Invalidate ();
                PlaceItem (folderButton, static_cast<short> (x + w - 32), static_cast<short> (titleTop - 4), 32, 24);
                folderButton.Invalidate ();
            }
        }
    }
    // The README only with room for a few lines of it: squeezed, it covered the rows stacked under it (the summary
    // above says what the script does). It shows again when the window grows.
    const short readmeBottom = static_cast<short> (bottomTop - Spacing);
    constexpr short leastReadmeHeight = 60;
    const bool readmeFits = readmeBottom - y >= leastReadmeHeight;
    if (!readmeFits) {
        readmeBrowser.Hide ();
    } else {
        readmeBrowser.SetVisibility (readmeWanted);
    }
    PlaceItem (readmeBrowser, x, y, w, static_cast<short> (readmeFits ? readmeBottom - y : leastReadmeHeight));
    topEnd = y;
    bottomStart = bottomTop;
}

void ScriptManager::ButtonClicked (const DG::ButtonClickEvent& ev)
{
    if (ev.GetSource () == paletteNameClear.get ()) {   // the script's own name again
        paletteNameEdit.SetText (GS::EmptyUniString);
        CommitPaletteNameField ();
        return;
    }
    if (HandlePaletteButton (ev)) {   // 
        return;
    }
    if (HandleLocalButton (ev)) {
        return;
    }
    if (HandleShortcutBox (ev)) {
        return;
    }
    if (ev.GetSource () == &refreshButton) {
        RefreshEverything ();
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
        if (CanMakeNewScript ()) {
            NewScript ();
        }
    } else if (ev.GetSource () == &shareOwnButton) {
        const LocalScript* local = GetSelectedLocalScript ();
        if (local != nullptr && IsOwnFile (*local)) {
            ShareDialog::Open (local->fileLocation);
        }
    } else if (ev.GetSource () == &folderTabPlus) {
        ShowFolderMenu ();
    } else if (ev.GetSource () == &searchStripButton) {
        FoldSideBar (true);
        searchBox.SetFocus ();
    } else if (ev.GetSource () == &filtersFoldButton || ev.GetSource () == &detailsFoldButton) {
        FoldSideBar (ev.GetSource () == &filtersFoldButton);
    } else if (ev.GetSource () == &maximiseButton) {
        ToggleMaximised ();
    } else if (ev.GetSource () == &minimiseButton) {
        Minimise ();
    } else if (ev.GetSource () == &severalHideButton) {
        ShowInPalette (GetSelectedLocalScripts (), !severalHides);
    } else if (ev.GetSource () == &severalFavouriteButton) {
        SetFavourite (GetSelectedLocalScripts (), severalStars);
    } else if (ev.GetSource () == &addScriptButton || ev.GetSource () == &plusButton || ev.GetSource () == &addButton) {
        if (HasAddMenu ()) {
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
    } else if (ev.GetSource () == &updateButton && batchUpdateShown && HasSeveralLocalSelected ()) {
        UpdateSelectedLocal ();   // every selected script that has an update (#4431)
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
    if (ev.GetSource () == &paletteList) {
        if (!isFillingPalette) {
            // A row the search or the filters grey out cannot be selected
            for (short row : paletteList.GetSelectedItems ()) {
                if (IsPaletteRowOut (row)) {
                    paletteList.DeselectItem (row);
                }
            }
            RefreshPaletteButtons ();
        }
        return;
    }
    if (ev.GetSource () == &categoryList) {
        if (!isFillingCategories) {
            const DrawFreeze drawFreeze (*this, drawFreezeDepth);   // the details never show half filled
            FilterListSelectionChanged ();
        }
    } else if (ev.GetSource () == &creatorList) {
        if (!isFillingCreators) {
            CreatorListSelectionChanged ();
        }
    } else if (ev.GetSource () == &scriptList) {
        // A row the search or the filters grey out, or the row "No scripts match these
        // filters", cannot be selected
        for (short row : scriptList.GetSelectedItems ()) {
            bool out = false;
            if (GetCurrentTab () == Tab::Mine) {
                const DGUserData value = scriptList.GetItemValue (row);
                out = value >= 1 && static_cast<size_t> (value) <= mineRowsKept.size () && !mineRowsKept[static_cast<size_t> (value - 1)];
            } else {
                out = (noMatchRowShown && row == 1) || static_cast<size_t> (row) > shownScripts.size ();
            }
            if (out) {
                scriptList.DeselectItem (row);
            }
        }
        if (GetCurrentTab () == Tab::Mine) {
            RememberLocalSelection ();
        } else {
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
    // The handle of a row of a multiple selection keeps the selection, so the rows are dragged together
    if (ev.GetSource () == &paletteList && ev.GetTabFieldIndex () == PaletteDragTab && paletteList.GetSelectedCount () > 1 &&
        !ev.IsShiftPressed () && !ev.IsCommandPressed ()) {
        const GS::Array<short> selected = paletteList.GetSelectedItems ();
        if (selected.Contains (ev.GetListItem ())) {
            return false;
        }
    }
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
    if (script == nullptr) {
        return;
    }
    const bool show = script->isHidden;
    ShowInPalette (GetClickedScripts (row), show);
}

std::vector<LocalScript> ScriptManager::GetClickedScripts (short row)
{
    std::vector<LocalScript> targets;   // copies: each change refills the palette's list, and with it this one
    const LocalScript* script = GetLocalScriptOfRow (row);
    if (script == nullptr) {
        return targets;
    }
    // The selection before the click, when it was recorded for this row; else the click left the selection as it was.
    const GS::Array<short> selection = clickedRow == row ? selectionBeforeClick : scriptList.GetSelectedItems ();
    selectionBeforeClick.Clear ();
    clickedRow = 0;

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
    return targets;
}

// ---- Installed: several selected scripts (#4431) ----

std::vector<LocalScript> ScriptManager::GetSelectedLocalScripts () const
{
    std::vector<LocalScript> selected;
    if (GetCurrentTab () != Tab::Mine || isOnPaletteTab) {
        return selected;
    }
    for (short item : scriptList.GetSelectedItems ()) {
        const LocalScript* script = GetLocalScriptOfRow (item);
        if (script != nullptr) {
            selected.push_back (*script);
        }
    }
    return selected;
}

bool ScriptManager::HasSeveralLocalSelected () const
{
    if (GetCurrentTab () != Tab::Mine || isOnPaletteTab || scriptList.GetSelectedItems ().GetSize () < 2) {
        return false;
    }
    return GetSelectedLocalScripts ().size () > 1;
}

Int32 ScriptManager::GetRemoveText (const LocalScript& script) const
{
    const Script* marketplaceScript = GetMarketplaceScript (script);
    const MarketplaceInstalls::InstalledScript* installed = marketplaceScript != nullptr ? GetInstalled (*marketplaceScript) : nullptr;
    if (installed != nullptr && installed->builtIn) {
        return ID_SCRIPT_MANAGER_STRINGS_USE_TAPIRS_VERSION;
    } else if (script.kind == LocalScriptKind::Marketplace) {
        return ID_SCRIPT_MANAGER_STRINGS_UNINSTALL;
    } else if (script.kind == LocalScriptKind::Custom) {
        return ID_SCRIPT_MANAGER_STRINGS_DELETE;
    } else if (script.kind == LocalScriptKind::Added) {
        return ID_SCRIPT_MANAGER_STRINGS_REMOVE_FROM_LIST;
    }
    return 0;
}

const ScriptManager::ScriptVersion* ScriptManager::GetLocalUpdate (const LocalScript& script) const
{
    const Script* marketplaceScript = GetMarketplaceScript (script);
    return marketplaceScript != nullptr ? GetUpdate (*marketplaceScript) : nullptr;
}

void ScriptManager::SelectLocalScriptsAgain (const std::vector<LocalScript>& before)
{
    selectedLocalLocation = IO::Location ();
    selectedLocalLocations.Clear ();
    for (const LocalScript& old : before) {
        for (const LocalScript& now : localScripts) {
            const bool same = now.fileLocation == old.fileLocation || (!old.marketplaceSlug.IsEmpty () &&
                now.kind == LocalScriptKind::Marketplace && now.marketplaceSlug == old.marketplaceSlug);
            if (same) {
                if (selectedLocalLocation.IsEmpty ()) {
                    selectedLocalLocation = now.fileLocation;
                }
                selectedLocalLocations.Push (now.fileLocation);
                break;
            }
        }
    }
}

// Each update installs the newest version that fits, as Update all does, in a new folder: the scripts are selected
// again by their slugs.
void ScriptManager::UpdateSelectedLocal ()
{
    const std::vector<LocalScript> selected = GetSelectedLocalScripts ();
    std::vector<std::pair<Script, ScriptVersion>> updates;   // copies: each update re-reads installed.json
    for (const LocalScript& local : selected) {
        const Script* script = GetMarketplaceScript (local);
        const ScriptVersion* update = script != nullptr ? GetUpdate (*script) : nullptr;
        if (update != nullptr) {
            updates.emplace_back (*script, *update);
        }
    }
    bool changed = false;
    for (const auto& update : updates) {
        if (Install (update.first, update.second)) {
            changed = true;
            LoadInstalls ();
        }
    }
    if (changed) {
        NotifyPalette ();   // refills Installed
    }
    SelectLocalScriptsAgain (selected);
    RefreshAll ();
}

// Uninstall, Delete and Remove from list in one, asked once with the list of what happens to each script. The scripts
// uninstalled and deleted go to removed-scripts, and one Undo puts them all back; an added script only leaves the
// list, as Remove from list does for one.
void ScriptManager::RemoveSelectedLocal ()
{
    std::vector<std::pair<LocalScript, Int32>> toRemove;
    for (const LocalScript& script : GetSelectedLocalScripts ()) {
        const Int32 removeText = GetRemoveText (script);
        if (removeText != 0) {
            toRemove.emplace_back (script, removeText);
        }
    }
    if (toRemove.empty ()) {
        return;
    }
    GS::UniString details;
    for (const auto& entry : toRemove) {
        details += GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_REMOVE_LINE), entry.first.name.ToPrintf (),
            ManagerText (entry.second).ToPrintf ()) + "\n";
    }
    details += "\n" + ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_REMOVE_DETAILS);
    if (DGAlert (DG_WARNING, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALERT_TITLE),
            GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_REMOVE_QUESTION), static_cast<int> (toRemove.size ())),
            details, ManagerText (ID_SCRIPT_MANAGER_STRINGS_REMOVE), ManagerText (ID_SCRIPT_MANAGER_STRINGS_CANCEL)) != DG_OK) {
        return;
    }

    const std::vector<UndoAction> undoBefore = undo;   // kept when nothing could be put in removed-scripts
    undo.clear ();
    isBatchRemoving = true;
    bool anyUninstalled = false;
    bool anyDeleted = false;
    Int32 lastText = 0;
    std::vector<IO::Location> added;
    for (const auto& entry : toRemove) {
        const LocalScript& script = entry.first;
        if (script.kind == LocalScriptKind::Marketplace) {
            const Script* marketplaceScript = GetMarketplaceScript (script);
            if (marketplaceScript == nullptr) {
                continue;
            }
            const Script copy = *marketplaceScript;
            if (Uninstall (copy)) {
                anyUninstalled = true;
                lastText = ID_SCRIPT_MANAGER_STRINGS_UNINSTALLED;
                LoadInstalls ();
            }
        } else if (script.kind == LocalScriptKind::Custom) {
            if (DeleteOwnFile (script, false)) {
                anyDeleted = true;
                lastText = ID_SCRIPT_MANAGER_STRINGS_DELETED;
            }
        } else if (script.kind == LocalScriptKind::Added) {
            added.push_back (script.fileLocation);
        }
    }
    isBatchRemoving = false;
    if (undo.size () == 1) {
        ShowUndo (GS::UniString::Printf (ManagerText (lastText), undo.front ().name.ToPrintf ()));
    } else if (undo.size () > 1) {
        ShowUndo (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_REMOVED), static_cast<int> (undo.size ())));
    } else {
        undo = undoBefore;
    }

    if (anyUninstalled) {
        LoadInstalls ();
        NotifyPalette ();   // refills Installed
    }
    for (const IO::Location& location : added) {
        localActions.remove (location);   // refills the palette's list, and with it this one
    }
    if (anyDeleted) {
        localActions.reload (false);
    }
    RefreshAll ();
}

// The palette lists its dropdown again on each star's change, which lists Installed again here.
void ScriptManager::SetFavourite (const std::vector<LocalScript>& targets, bool favourite)
{
    if (localActions.setFavourite == nullptr) {
        return;
    }
    for (const LocalScript& target : targets) {
        if (target.isFavourite != favourite) {
            localActions.setFavourite (target, favourite);
        }
    }
    LoadLocalScripts ();
    RefreshAll ();
}

void ScriptManager::ShowSeveralContextMenu ()
{
    const std::vector<LocalScript> selected = GetSelectedLocalScripts ();
    const int count = static_cast<int> (selected.size ());
    int updateCount = 0;
    int removeCount = 0;
    int hiddenCount = 0;
    int favouriteCount = 0;
    for (const LocalScript& script : selected) {
        updateCount += GetLocalUpdate (script) != nullptr ? 1 : 0;
        removeCount += GetRemoveText (script) != 0 ? 1 : 0;
        hiddenCount += script.isHidden ? 1 : 0;
        favouriteCount += script.isFavourite ? 1 : 0;
    }
    std::vector<std::pair<ULong, GS::UniString>> items;
    if (updateCount > 0) {
        items.emplace_back (UpdateSelectedCommand, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_UPDATE), updateCount));
    }
    if (localActions.setHidden != nullptr) {
        if (hiddenCount > 0) {
            items.emplace_back (ShowInPaletteCommand, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_SHOW), hiddenCount));
        }
        if (hiddenCount < count) {
            items.emplace_back (HideInPaletteCommand, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_HIDE), count - hiddenCount));
        }
    }
    if (localActions.setFavourite != nullptr) {
        if (favouriteCount < count) {
            items.emplace_back (FavouriteCommand, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_FAVOURITE), count - favouriteCount));
        }
        if (favouriteCount > 0) {
            items.emplace_back (UnfavouriteCommand, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_UNFAVOURITE), favouriteCount));
        }
    }
    if (removeCount > 0) {
        items.emplace_back (0, GS::EmptyUniString);
        items.emplace_back (RemoveCommand, GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_REMOVE), removeCount));
    }
    items.emplace_back (0, GS::EmptyUniString);
    items.emplace_back (ResetColumnsCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_RESET_COLUMNS));

    switch (ShowMenuAtMouse (items)) {
        case UpdateSelectedCommand: UpdateSelectedLocal (); break;
        case ShowInPaletteCommand:  ShowInPalette (selected, true); break;
        case HideInPaletteCommand:  ShowInPalette (selected, false); break;
        case FavouriteCommand:      SetFavourite (selected, true); break;
        case UnfavouriteCommand:    SetFavourite (selected, false); break;
        case RemoveCommand:         RemoveSelectedLocal (); break;
        case ResetColumnsCommand:   ResetColumns (); break;
        default:                    break;
    }
}

// The list selects as lists do (#4429): a click selects that one filter, Ctrl-click (Cmd-click on a Mac) adds or removes
// one, Shift-click a range. Here: a click on a group's All row (with Ctrl or not) clears the filters of that group only
// and keeps the others, and is never left selected (it is the group's heading); a Shift range keeps only the filters of the clicked one's group, in place of the filters of that group
// selected before.
void ScriptManager::FilterListSelectionChanged ()
{
    if (isOnPaletteTab) {
        PaletteFilterSelectionChanged ();
        return;
    }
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
    } else if (clickGroup >= 0 && !filterClickCommand) {
        // A plain click chooses that filter in its group and keeps the other groups' (Ctrl-click,
        // Cmd-click on a Mac, adds one in the group: what the list selects, below)
        filters = withoutGroup (clickGroup);
        filters.push_back (categoryList.GetItemValue (clickItem));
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
    // The creators group of the list sets the creators (wide; the narrow layout has the creators' pop-up);
    // on Installed its authors
    {
        std::vector<GS::UniString> creators;
        for (DGUserData code : filters) {
            const size_t creator = static_cast<size_t> (code >= FilterCreatorFirst ? code - FilterCreatorFirst : filterCreators.size ());
            if (creator < filterCreators.size ()) {
                creators.push_back (filterCreators[creator]);
            }
        }
        (GetCurrentTab () == Tab::Get ? selectedCreators : mineSelectedCreators) = creators;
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
void ScriptManager::ListBoxMouseDown (const DG::ListBoxMouseDownEvent& ev, bool* processed)
{
    if (ev.GetSource () == &categoryList) {
        filterClickItem = ev.GetListItem ();
        filterClickShift = ev.IsShiftPressed ();
        filterClickCommand = ev.IsCommandPressed ();
    }
    (void) processed;
}

// A click on a row's star adds the script to the Tapir palette's favourites or takes it out (#3480); on the eye of My
// scripts it shows or hides the script, or the selected scripts, in the Tapir palette (#4412).
void ScriptManager::ListBoxClicked (const DG::ListBoxClickEvent& ev)
{
    if (ev.GetSource () == &paletteList) {   // a folder's triangle (New folder is a button now)
        if (ev.GetTabFieldIndex () == PaletteFoldTab) {
            TogglePaletteFolder (ev.GetListItem ());
        }
        return;
    }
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
// Uninstall button of My scripts does: moved to removed-scripts, one Undo puts them all back (#4431).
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
    int uninstalled = 0;
    GS::UniString lastName;
    const std::vector<UndoAction> undoBefore = undo;   // kept when nothing could be uninstalled
    undo.clear ();
    isBatchRemoving = true;
    for (const Script& script : toRemove) {
        if (Uninstall (script)) {
            changed = true;
            ++uninstalled;
            lastName = script.name;
            LoadInstalls ();
        }
    }
    isBatchRemoving = false;
    if (uninstalled > 0) {
        // One Undo puts them all back (#4431)
        ShowUndo (uninstalled == 1 ? GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_UNINSTALLED), lastName.ToPrintf ()) :
            GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_SEVERAL_REMOVED), uninstalled));
    } else {
        undo = undoBefore;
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
    SetIconWhenEnabled (applyButton, installCount == 0 && updateCount > 0 ? ID_SCRIPTMANAGER_SMALL_UPDATE_ICON : ID_SCRIPTMANAGER_SMALL_INSTALL_ICON);
    SetIconWhenEnabled (discardButton, ID_SCRIPTMANAGER_TRASH_ICON);
    if (applyButton.IsVisible ()) {
        // The counts change the texts between two layouts: the buttons follow them, as the layout places them
        const DG::Rect applyRect = applyButton.GetRect ();
        const short applyWidth = std::max (MarketButtonWidth, TextButtonWidth (applyButton, installText, 34));
        const short discardWidth = std::max (static_cast<short> (96), TextButtonWidth (discardButton, discardButton.GetText (), 34));
        applyButton.Invalidate ();
        discardButton.Invalidate ();
        PlaceItem (applyButton, static_cast<short> (applyRect.GetLeft ()), static_cast<short> (applyRect.GetTop ()), applyWidth, 24);
        PlaceItem (discardButton, static_cast<short> (applyRect.GetLeft () + applyWidth + ButtonGap), static_cast<short> (applyRect.GetTop ()), discardWidth, 24);
        applyButton.Invalidate ();
        discardButton.Invalidate ();
    }
}

// By the + at the end of the header, or a right-click beside the rows.
void ScriptManager::ShowColumnMenu ()
{
    // Show or hide each column but the eye, the star and the name, then Reset columns.
    const bool onMine = GetCurrentTab () == Tab::Mine;
    std::vector<std::pair<short, Int32>> columns = {
        { ScriptSecondTab, onMine ? ID_SCRIPT_MANAGER_STRINGS_SOURCE_COLUMN : ID_SCRIPT_MANAGER_STRINGS_CATEGORY_COLUMN },
        { ScriptThirdTab, ID_SCRIPT_MANAGER_STRINGS_STATUS_COLUMN }
    };
    // In the order of the list's columns
    if (onMine) {
        columns.push_back ({ ScriptShortcutTab, ID_SCRIPT_MANAGER_STRINGS_SHORTCUT_COLUMN });
    }
    columns.push_back ({ ScriptAuthorTab, ID_SCRIPT_MANAGER_STRINGS_AUTHOR_COLUMN });
    columns.push_back ({ ScriptUpdatedTab, ID_SCRIPT_MANAGER_STRINGS_UPDATED_COLUMN });
    columns.push_back ({ ScriptCreatedTab, 0 });
    std::vector<std::pair<ULong, GS::UniString>> items;
    for (const auto& column : columns) {
        items.push_back ({ ToggleColumnFirstCommand + column.first,
            (ShownColumnsOf (onMine)[column.first] ? GS::UniString ("\xE2\x9C\x93  ", CC_UTF8) : GS::UniString ("     ")) + ManagerText (column.second == 0 ? ID_SCRIPT_MANAGER_STRINGS_CREATED_COLUMN : column.second) });
    }
    items.push_back ({ 0, GS::EmptyUniString });
    items.push_back ({ ResetColumnsCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_RESET_COLUMNS) });
    const ULong chosen = ShowMenuAtMouse (items);
    if (chosen == ResetColumnsCommand) {
        ResetColumns ();
    } else if (chosen > ToggleColumnFirstCommand && chosen <= ToggleColumnFirstCommand + ScriptColumnCount) {
        const short column = static_cast<short> (chosen - ToggleColumnFirstCommand);
        ToggleColumn (column);
    }
}

void ScriptManager::ToggleColumn (short column)
{
    bool* const shown = ShownColumnsOf (GetCurrentTab () == Tab::Mine);
    shown[column] = !shown[column];
    SaveWidths ();
    // The header keeps its old borders until the window is laid out again, so a click on a header after hiding a column
    // hit the column that was there before: lay the window out as Reset columns does.
    LayoutItems ();
    RefreshScriptList ();
    scriptList.Invalidate ();
    scriptList.Redraw ();
}

bool GetMouseXInItem (short dialId, short itemId, double resolutionFactor, short& x);   // TapirPaletteResize.cpp

// Whether the mouse is on the cross before the column's title. The header says only which of its items was clicked.
bool ScriptManager::IsMouseOnColumnCross (short column)
{
    if (column < ScriptSecondTab || column > ScriptCreatedTab) {
        return false;
    }
    const double factor = scriptList.GetResolutionFactor ();
    short mouseX = 0;
    if (!GetMouseXInItem (GetId (), scriptList.GetId (), factor, mouseX)) {
        return false;
    }
    short left = 0;
    for (short before = ScriptEyeTab; before < column; ++before) {
        left = static_cast<short> (left + scriptList.GetHeaderItemSize (before));
    }
    const short cross = MeasureDialogItemText (GetId (), scriptList.GetId (), factor, ColumnCross (), false);
    return mouseX >= left && mouseX <= left + cross + 10;   // the header's own margin and a few pixels beside the cross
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
    if (GetCurrentTab () == Tab::Mine && (column == ScriptEyeTab || column == ScriptStarTab)) {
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
    if (ev.GetSource () == &scriptList && column == ScriptPlusTab) {
        ShowColumnMenu ();
        return;
    }
    if (ev.GetSource () == &scriptList && IsMouseOnColumnCross (column)) {
        ToggleColumn (column);
        return;
    }
    if (column != ScriptNameTab && column != ScriptSecondTab && column != ScriptThirdTab && !(onMine && column == ScriptShortcutTab) &&
        column != ScriptAuthorTab && column != ScriptUpdatedTab && column != ScriptCreatedTab) {
        return;
    }
    if (onMine) {
        const MineSortOrder order = column == ScriptSecondTab ? MineSortOrder::Source : column == ScriptThirdTab ? MineSortOrder::Status :
            column == ScriptShortcutTab ? MineSortOrder::Shortcut : column == ScriptAuthorTab ? MineSortOrder::Author :
            column == ScriptUpdatedTab ? MineSortOrder::Updated : column == ScriptCreatedTab ? MineSortOrder::Created : MineSortOrder::Name;
        mineSortReversed = order == mineSortOrder && !mineSortReversed;
        mineSortOrder = order;
        RefreshScriptList ();
        return;
    }
    SortOrder order = SortOrder::Name;
    if (column == ScriptThirdTab) {
        order = SortOrder::Status;
    } else if (column == ScriptSecondTab) {
        order = SortOrder::Category;
    } else if (column == ScriptAuthorTab) {
        order = SortOrder::Author;
    } else if (column == ScriptUpdatedTab) {
        order = SortOrder::Updated;
    } else if (column == ScriptCreatedTab) {
        order = SortOrder::Created;
    }
    sortReversed = order == sortOrder && !sortReversed;
    sortOrder = order;
    RefreshScriptList ();
}

void GetDialogBackgroundColor (unsigned char& red, unsigned char& green, unsigned char& blue);   // TapirPaletteResize.cpp
void BringDialogItemToFront (short dialId, short itemId);   // TapirPaletteResize.cpp

// The top bar: Tapir's logo, the pages as tabs (the chosen one bold, with a green line under it), then at the right the
// search, Filters (when the filters are behind a button) and Add script... .
static constexpr short TabIconRoom = 30;   // a tab's icon (24) before its name

short ScriptManager::TopTabWidth (const DG::CenterText& tab) const
{
    return static_cast<short> (MeasureDialogItemText (GetId (), tab.GetId (), scriptList.GetResolutionFactor (), tab.GetText (), true) + 14 + TabIconRoom);
}

static constexpr short TopLogoSize = 28;

// A tab of the top bar: its icon, then its name, and the green line under the one that is open
void ScriptManager::LayoutTopTab (DG::CenterText& cell, DG::IconItem& icon, short iconId, short offIconId, bool active, short x, short tabWidth)
{
    cell.Invalidate ();
    cell.SetFontStyle (active ? DG::Font::Bold : DG::Font::Plain);
    if (active) {
        cell.ResetDefaultTextColor ();
        PlaceItem (tabLine, static_cast<short> (x + 7), static_cast<short> (TopBarHeight - 3), static_cast<short> (tabWidth - 14), 3);   // from the icon to the end of the name
    } else {
        cell.SetTextColor (Gfx::Color (0x8C, 0x94, 0x97));
    }
    // The icon, then the name: both open the page
    icon.Invalidate ();
    icon.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), active ? iconId : offIconId));
    PlaceItem (icon, static_cast<short> (x + 7), static_cast<short> ((TopBarHeight - 24) / 2), 24, 24);
    icon.Invalidate ();
    PlaceItem (cell, static_cast<short> (x + TabIconRoom + 2), static_cast<short> ((TopBarHeight - 24) / 2), static_cast<short> (tabWidth - TabIconRoom - 4), 24);
    cell.Invalidate ();
}

// The folders' tabs after the others, and the + after them. Those with no room are in its menu, never the open one.
short ScriptManager::LayoutFolderTabs (short x, short right)
{
    constexpr short widestTab = 180;
    constexpr short crossRoom = 18;
    constexpr short plusRoom = 24 + 6;
    const bool canAdd = OfficePolicy::Current ().personalScripts;
    const double factor = scriptList.GetResolutionFactor ();
    std::vector<ScriptFolder> folders = ScriptFolders ();
    const auto widthOf = [&] (const ScriptFolder& folder) {
        const short own = static_cast<short> (MeasureDialogItemText (GetId (), folderTabs[0].cell->GetId (), factor, folder.name, true) + 14 + TabIconRoom);
        return static_cast<short> (std::min (own, widestTab) + (folder.path == folderTab ? crossRoom : 0));
    };
    // The open one keeps its place while it fits there, else it comes first
    Int32 end = x;
    for (size_t i = 0; i < folders.size (); ++i) {
        end += widthOf (folders[i]);
        if (folders[i].path == folderTab) {
            if (end + plusRoom > right || i >= static_cast<size_t> (FolderTabCount)) {
                std::rotate (folders.begin (), folders.begin () + static_cast<std::ptrdiff_t> (i), folders.begin () + static_cast<std::ptrdiff_t> (i) + 1);
            }
            break;
        }
    }
    foldersWithoutTab.clear ();
    folderTabCross.Invalidate ();
    bool crossShown = false;
    size_t shown = 0;
    for (const ScriptFolder& folder : folders) {
        const bool active = folder.path == folderTab;
        const short tabWidth = widthOf (folder);
        if (!foldersWithoutTab.empty () || shown >= static_cast<size_t> (FolderTabCount) || (x + tabWidth + plusRoom > right && !active)) {
            foldersWithoutTab.push_back (folder);
            continue;
        }
        FolderTabItems& tab = folderTabs[shown++];
        tab.path = folder.path;
        if (tab.cell->GetText () != folder.name) {
            tab.cell->SetText (folder.name);
        }
        LayoutTopTab (*tab.cell, *tab.icon, ID_SCRIPTMANAGER_TAB_FOLDER_ICON, ID_SCRIPTMANAGER_TAB_FOLDER_OFF_ICON, active, x, static_cast<short> (tabWidth - (active ? crossRoom : 0)));
        tab.cell->Show ();
        tab.icon->Show ();
        x = static_cast<short> (x + tabWidth);
        if (active) {
            PlaceItem (folderTabCross, static_cast<short> (x - crossRoom), static_cast<short> ((TopBarHeight - 18) / 2), 18, 18);
            crossShown = true;
        }
    }
    for (size_t i = shown; i < static_cast<size_t> (FolderTabCount); ++i) {
        folderTabs[i].path.Clear ();
        folderTabs[i].cell->Hide ();
        folderTabs[i].icon->Hide ();
    }
    folderTabCross.SetVisibility (crossShown && canAdd);
    folderTabCross.Invalidate ();
    folderTabPlus.Invalidate ();
    PlaceItem (folderTabPlus, static_cast<short> (x + 6), static_cast<short> ((TopBarHeight - 24) / 2), 24, 24);
    folderTabPlus.SetVisibility (canAdd || !foldersWithoutTab.empty ());
    folderTabPlus.Invalidate ();
    return static_cast<short> (x + 6 + 24);
}

void ScriptManager::LayoutRail ()
{
    DG::Item* const unused[] = {
        &railAddCell, &railAddIcon, &railBackground, &railAccent, &railLineTop
    };
    for (DG::Item* item : unused) {
        item->Hide ();
    }
    const short width = GetClientWidth ();
    const short logoLeft = Spacing;
    railLogo.Invalidate ();
    PlaceItem (railLogo, logoLeft, static_cast<short> ((TopBarHeight - TopLogoSize) / 2), TopLogoSize, TopLogoSize);
    railLogo.Show ();
    railLogo.Invalidate ();

    struct TopTab {
        DG::CenterText* cell;
        DG::IconItem*   icon;
        short           iconId;
        short           offIconId;
        bool            shown;
        bool            active;
    };
    const TopTab tabs[] = {
        { &railInstalledCell, &railInstalledIcon, ID_SCRIPTMANAGER_TAB_INSTALLED_ICON, ID_SCRIPTMANAGER_TAB_INSTALLED_OFF_ICON, true, !isOnPaletteTab && scriptsTab.IsSelected () && folderTab.IsEmpty () },
        { &railMarketplaceCell, &railMarketplaceIcon, ID_SCRIPTMANAGER_TAB_MARKETPLACE_ICON, ID_SCRIPTMANAGER_TAB_MARKETPLACE_OFF_ICON, !OfficePolicy::Current ().marketplaceHidden, !isOnPaletteTab && availableTab.IsSelected () },
        { &railPaletteCell, &railPaletteIcon, ID_SCRIPTMANAGER_TAB_PALETTE_ICON, ID_SCRIPTMANAGER_TAB_PALETTE_OFF_ICON, true, isOnPaletteTab }
    };
    short x = static_cast<short> (logoLeft + TopLogoSize + 12);
    tabLine.Invalidate ();
    for (const TopTab& tab : tabs) {
        tab.cell->SetVisibility (tab.shown);
        tab.icon->SetVisibility (tab.shown);
        if (!tab.shown) {
            continue;
        }
        const short tabWidth = TopTabWidth (*tab.cell);
        LayoutTopTab (*tab.cell, *tab.icon, tab.iconId, tab.offIconId, tab.active, x, tabWidth);
        x = static_cast<short> (x + tabWidth);
    }
    x = LayoutFolderTabs (x, static_cast<short> (width - Spacing - (minimiseInTitleBar ? 0 : 2 * (24 + ButtonGap))));
    tabLine.Show ();
    tabLine.Invalidate ();
    railContourTop.Invalidate ();
    PlaceItem (railContourTop, 0, TopBarHeight, width, 2);
    railContourTop.Show ();
    railContourTop.Invalidate ();

    if (!minimiseInTitleBar) {
        const short buttonTop = static_cast<short> ((TopBarHeight - 24) / 2);
        minimiseButton.Invalidate ();
        maximiseButton.Invalidate ();
        maximiseButton.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), maximised ? ID_SCRIPTMANAGER_SMALL_OWN_SIZE_ICON : ID_SCRIPTMANAGER_SMALL_MAXIMISE_ICON));
        PlaceItem (maximiseButton, static_cast<short> (width - Spacing - 24), buttonTop, 24, 24);
        PlaceItem (minimiseButton, static_cast<short> (width - Spacing - 24 - ButtonGap - 24), buttonTop, 24, 24);
        minimiseButton.Invalidate ();
        maximiseButton.Invalidate ();
    }
    minimiseButton.SetVisibility (!minimiseInTitleBar);
    maximiseButton.SetVisibility (!minimiseInTitleBar);

    // The search and Add script... above the filters, else in the strip that stays when they are folded. Each side bar's
    // fold button is at its bottom, in the same place when it is folded
    const short sideWidth = GetFiltersWidth ();
    const short foldTop = static_cast<short> (PaneBottom (GetClientHeight ()) - StripButtonSize);
    DG::Item* const sideItems[] = { &searchBox, &addButton, &searchStripButton, &plusButton, &filtersFoldButton, &detailsFoldButton };
    for (DG::Item* item : sideItems) {
        item->Invalidate ();
    }
    searchStripButton.SetVisibility (filtersFolded);
    searchBox.SetVisibility (!filtersFolded);
    addButton.SetVisibility (!filtersFolded && HasAddMenu ());
    plusButton.SetVisibility (filtersFolded && HasAddMenu ());
    if (filtersFolded) {
        RefreshSearchStripButton ();
        PlaceItem (searchStripButton, Spacing, PaneTop, StripButtonSize, StripButtonSize);
        PlaceItem (plusButton, Spacing, static_cast<short> (PaneTop + StripButtonSize + RowGap), StripButtonSize, StripButtonSize);
    } else {
        PlaceItem (searchBox, Spacing, static_cast<short> (PaneTop + 1), sideWidth, 22);
        PlaceItem (addButton, Spacing, static_cast<short> (PaneTop + 24 + RowGap), sideWidth, 24);
    }
    PlaceItem (filtersFoldButton, Spacing, foldTop, StripButtonSize, StripButtonSize);
    PlaceItem (detailsFoldButton, static_cast<short> (width - Spacing - StripButtonSize), foldTop, StripButtonSize, StripButtonSize);
    filtersFoldButton.Show ();
    detailsFoldButton.Show ();
    for (DG::Item* item : sideItems) {
        item->Invalidate ();
    }
}

short ScriptManager::GetDetailsWidth () const
{
    const short room = static_cast<short> (GetClientWidth () - ListLeft () - MinListWidth - 2 * Spacing);
    const short width = savedDetailsWidth > 0 ? savedDetailsWidth : DefaultDetailsWidth;
    return std::max (LeastBarWidth (savedDetailsWidth, DefaultDetailsWidth, MinDetailsWidth), std::min (width, room));
}

// The filters' column: as dragged, between MinFiltersWidth and what leaves the list MinListWidth beside the details at
// their least.
short ScriptManager::GetFiltersWidth () const
{
    const short leastDetails = detailsFolded ? static_cast<short> (StripButtonSize + ButtonGap - Spacing) : LeastBarWidth (savedDetailsWidth, DefaultDetailsWidth, MinDetailsWidth);
    const short room = static_cast<short> (GetClientWidth () - 4 * Spacing - MinListWidth - leastDetails);
    const short width = savedFiltersWidth > 0 ? savedFiltersWidth : DefaultFiltersWidth;
    return std::max (LeastBarWidth (savedFiltersWidth, DefaultFiltersWidth, MinFiltersWidth), std::min (width, room));
}

void ScriptManager::SaveWidths ()
{
    if (localActions.paletteState == nullptr || localActions.savePaletteState == nullptr) {
        return;
    }
    PaletteState& state = localActions.paletteState ();
    state.SetManagerDetailsWidth (savedDetailsWidth);
    state.SetManagerFiltersWidth (savedFiltersWidth);
    state.SetManagerFolded (filtersFolded, detailsFolded);
    state.SetManagerColumns (ColumnsToBits (true), ColumnsToBits (false));
    state.SetManagerPaletteColumnWidths (savedPaletteSourceWidth, savedPaletteCategoryWidth);
    state.SetManagerColumnWidths (savedSecondWidth, savedStatusWidth, savedShortcutWidth);
    localActions.savePaletteState ();
}

void ScriptManager::ResetColumns ()
{
    savedDetailsWidth = 0;
    savedFiltersWidth = 0;
    savedPaletteSourceWidth = 0;
    savedPaletteCategoryWidth = 0;
    savedSecondWidth = 0;
    savedStatusWidth = 0;
    savedShortcutWidth = 0;
    for (short column = 0; column <= ScriptColumnCount; ++column) {
        scriptColumnShown[column] = IsColumnShownAtFirst (false, column);
        mineColumnShown[column] = IsColumnShownAtFirst (true, column);
    }
    draggedAuthorWidth = 0;
    draggedUpdatedWidth = 0;
    draggedCreatedWidth = 0;
    SaveWidths ();
    KeepLeastWidth ();
    LayoutItems ();
}

// The border dragged is the right one of the column: the name's moves the border between the name and the second
// column, the second's the border between the second and the status, the status' the border between the status and the
// shortcut on My scripts (#4416) and the list's end on Marketplace, and the shortcut's the list's end, so the name takes
// the difference. The header gives the column's new width; when it does not, the change the event reports.
short ScriptManager::ListBoxHeaderItemResizeExited (const DG::ListBoxHeaderItemResizeEvent& ev)
{
    // DG sends this too when a layout sets the header's sizes (a window resized): only a drag of the user is kept
    if (layoutDepth > 0) {
        return 0;
    }
    // One rule for every border. The border dragged is the column's right one: the column gets the
    // change and the next column shown gives it, so no other column moves; the last column's border takes it from the
    // name. The columns keep the widths they had, so nothing is made smaller in proportion afterwards.
    if (ev.GetSource () == &paletteList) {
        // The border after the name moves between the name and the source, the one after the source
        // between the source and the category; the + stays at the end
        const short column = ev.GetHeaderItem ();
        const short oldWidth = column == PaletteNameTab ? shownPaletteNameWidth : column == PaletteSourceTab ? shownPaletteSourceWidth : static_cast<short> (0);
        if (oldWidth <= 0) {
            LayoutPaletteTab ();   // the category's border: the columns as they were
            return 0;
        }
        short newWidth = paletteList.GetHeaderItemSize (column);
        if (newWidth == oldWidth) {
            newWidth = static_cast<short> (oldWidth + ev.GetChange ());
        }
        short change = static_cast<short> (newWidth - oldWidth);
        short source = shownPaletteSourceWidth;
        short category = shownPaletteCategoryWidth;
        if (column == PaletteNameTab) {
            change = (std::min<short>) (change, static_cast<short> (source - MinColumnWidth));
            change = (std::max<short>) (change, static_cast<short> (MinNameColumnWidth - shownPaletteNameWidth));
            source = static_cast<short> (source - change);
        } else {
            change = (std::min<short>) (change, static_cast<short> (category - MinColumnWidth));
            change = (std::max<short>) (change, static_cast<short> (MinColumnWidth - source));
            source = static_cast<short> (source + change);
            category = static_cast<short> (category - change);
        }
        savedPaletteSourceWidth = source;
        savedPaletteCategoryWidth = category;
        SaveWidths ();
        LayoutPaletteTab ();
        paletteList.Invalidate ();
        return 0;
    }
    if (ev.GetSource () != &scriptList) {
        return 0;
    }
    const short column = ev.GetHeaderItem ();
    if (column < ScriptNameTab || column > ScriptCreatedTab) {
        return 0;
    }
    const short oldWidth = shownColumnWidth[column];
    short newWidth = scriptList.GetHeaderItemSize (column);
    if (newWidth == oldWidth) {
        newWidth = static_cast<short> (oldWidth + ev.GetChange ());
    }
    const short change = static_cast<short> (newWidth - oldWidth);
    if (change == 0) {
        return 0;
    }
    for (short other = ScriptSecondTab; other <= ScriptCreatedTab; ++other) {
        if (IsScriptColumnVisible (other)) {
            SetStoredColumnWidth (other, shownColumnWidth[other]);
        }
    }
    short next = 0;
    for (short other = static_cast<short> (column + 1); other <= ScriptCreatedTab; ++other) {
        if (IsScriptColumnVisible (other)) {
            next = other;
            break;
        }
    }
    if (column != ScriptNameTab) {
        SetStoredColumnWidth (column, static_cast<short> (oldWidth + change));
    }
    if (next > 0) {
        SetStoredColumnWidth (next, static_cast<short> (shownColumnWidth[next] - change));
    }
    SaveWidths ();
    LayoutScriptListColumns ();
    scriptList.Invalidate ();
    return 0;
}

// The splitter between the list and the details was let go: the details take from there to the window's right margin.
void ScriptManager::SplitterDragExited (const DG::SplitterDragEvent& ev)
{
    // The list keeps its least width; the window can then be made as narrow as the new widths allow
    if (ev.GetSource () == &filtersSplitter) {   // the filters' column ends where the splitter was let go
        const short most = static_cast<short> (ListRight () - MinListWidth - 2 * Spacing);
        savedFiltersWidth = std::max (MinFiltersWidth, std::min (static_cast<short> (ev.GetPosition () - Spacing - Spacing / 2), most));
    } else if (ev.GetSource () == &detailsSplitter) {
        const short most = static_cast<short> (GetClientWidth () - ListLeft () - MinListWidth - 2 * Spacing);
        savedDetailsWidth = std::max (MinDetailsWidth, std::min (static_cast<short> (GetClientWidth () - Spacing - Spacing / 2 - ev.GetPosition ()), most));
    } else {
        return;
    }
    SaveWidths ();
    KeepLeastWidth ();
    LayoutItems ();
}

// A double-click on the splitter gives the details their automatic width again; the list's columns stay.
void ScriptManager::SplitterDoubleClicked (const DG::SplitterDoubleClickEvent& ev)
{
    if (ev.GetSource () == &filtersSplitter && savedFiltersWidth != 0) {
        savedFiltersWidth = 0;
        SaveWidths ();
        KeepLeastWidth ();
        LayoutItems ();
        return;
    }
    if (ev.GetSource () != &detailsSplitter || savedDetailsWidth == 0) {
        return;
    }
    savedDetailsWidth = 0;
    SaveWidths ();
    KeepLeastWidth ();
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
// (LocalScriptsChanged); a script that is not installed only changes palette.json. On Installed, the star of one of
// several selected scripts gives every selected script its new state, as the eye does (#4431).
void ScriptManager::ToggleFavourite (short row)
{
    const LocalScript* rowScript = nullptr;
    if (GetCurrentTab () == Tab::Mine) {
        rowScript = GetLocalScriptOfRow (row);
        if (rowScript == nullptr) {
            return;
        }
        const bool favourite = !rowScript->isFavourite;
        SetFavourite (GetClickedScripts (row), favourite);
        return;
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
    if (ev.GetSource () == &paletteNameEdit || ev.GetSource () == &paletteInlineEdit) {
        return;   // kept when they leave the focus (or on Enter), not on each key
    }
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

// The native search field. Its clear button ends the search without a text change event on macOS, so the
// end of a search refreshes too, when the text is not the one the list was last refreshed with.
static GS::UniString lastSearchText;

#ifdef ServerMainVers_2700
void ScriptManager::SearchTextChanged (const DG::SearchEditChangeEvent&)
{
    lastSearchText = searchBox.GetText ();
    RefreshAll ();
}

void ScriptManager::SearchEnded (const DG::SearchEditChangeEvent&)
{
    if (searchBox.GetText () != lastSearchText) {
        lastSearchText = searchBox.GetText ();
        RefreshAll ();
    }
}
#endif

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
    TabChanged ();
}

// A click on the rail: a tab selects its radio button and the tab changes as from it;
// Settings opens Tapir's settings
// Refresh (the rail's, and the narrow window's button): the catalogue, and the files added to the custom-scripts folder
// or moved within it, and those of the added folders, are read again too (#4380); the repositories are not downloaded,
// as "Reload scripts..." does.
void ScriptManager::RefreshEverything ()
{
    // The rail says it works, then that it is done, for a few seconds (PanelIdle)
    railRefreshCell.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REFRESHING));
    railRefreshCell.SetTextColor (Gfx::Color (0x80, 0x80, 0x80));
    railRefreshIcon.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_SMALL_REFRESH_ICON));
    railRefreshCell.Redraw ();
    railRefreshIcon.Redraw ();
    LoadCatalogue ();
    localActions.reload (false);   // refills the palette's list, and with it this one
    railRefreshCell.SetTextColor (LinkTextColor ());
    railRefreshIcon.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_SMALL_REFRESH_ICON));
    railRefreshCell.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REFRESHED) + GS::UniString (" \xE2\x9C\x93", CC_UTF8));
    railRefreshCell.Redraw ();
    refreshDoneAt = std::chrono::steady_clock::now ();
    refreshFeedbackShown = true;
}

// The user's own folders; the office's folders are only in the list. The name is the one the palette gives their scripts.
std::vector<ScriptManager::ScriptFolder> ScriptManager::ScriptFolders () const
{
    std::vector<ScriptFolder> folders;
    if (!OfficePolicy::Current ().personalScripts) {
        return folders;
    }
    const std::vector<Config::LocalFolder> localFolders = Config::Instance ().LocalFolders ();
    for (const Config::LocalFolder& folder : localFolders) {
        if (folder.path.IsEmpty ()) {
            continue;
        }
        GS::UniString name = folder.displayName;
        if (name.IsEmpty ()) {
            IO::Name folderName;
            name = IO::Location (folder.path).GetLastLocalName (&folderName) == NoError ? folderName.ToString () : folder.path;
        }
        folders.push_back ({ folder.path, name });
    }
    return folders;
}

void ScriptManager::KeepScriptsOfFolderTab ()
{
    if (!folderTab.IsEmpty ()) {
        const std::vector<ScriptFolder> folders = ScriptFolders ();
        if (std::none_of (folders.begin (), folders.end (), [this] (const ScriptFolder& folder) { return folder.path == folderTab; })) {
            folderTab.Clear ();   // removed: Installed again
        }
    }
    if (folderTab.IsEmpty ()) {
        localScripts = allLocalScripts;
    } else {
        localScripts.Clear ();
        for (const LocalScript& script : allLocalScripts) {
            if (script.kind == LocalScriptKind::LocalFolder && script.folderPath == folderTab) {
                localScripts.Push (script);
            }
        }
    }
    CollectLocalSources ();
}

// Empty: Installed, with every script
void ScriptManager::OpenFolderTab (const GS::UniString& path)
{
    if (scriptsTab.IsSelected () && folderTab == path) {
        return;
    }
    folderTab = path;
    mineSelection = FilterSelection ();
    scriptsTab.Select ();
    KeepScriptsOfFolderTab ();
    TabChanged ();
}

void ScriptManager::ShowFolderMenu ()
{
    constexpr ULong FirstFolderCommand = 1000;
    const std::vector<ScriptFolder> others = foldersWithoutTab;
    std::vector<std::pair<ULong, GS::UniString>> items;
    for (size_t i = 0; i < others.size (); ++i) {
        items.push_back ({ FirstFolderCommand + static_cast<ULong> (i), others[i].name });
    }
    if (OfficePolicy::Current ().personalScripts) {
        if (!items.empty ()) {
            items.push_back ({ 0, GS::EmptyUniString });
        }
        items.push_back ({ NewFolderTabCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_TAB_NEW_FOLDER) });
        items.push_back ({ AddFolderTabCommand, ManagerText (ID_SCRIPT_MANAGER_STRINGS_TAB_ADD_FOLDER) });
    }
    const ULong chosen = ShowMenuAtMouse (items);
    if (chosen >= FirstFolderCommand && chosen < FirstFolderCommand + others.size ()) {
        OpenFolderTab (others[static_cast<size_t> (chosen - FirstFolderCommand)].path);
    } else if (chosen == NewFolderTabCommand) {
        GS::UniString name;
        if (AskForText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TAB_NEW_FOLDER_TITLE), ManagerText (ID_SCRIPT_MANAGER_STRINGS_TAB_NEW_FOLDER_PROMPT), name)) {
            NewFolderTab (name);
        }
    } else if (chosen == AddFolderTabCommand) {
        DG::FileDialog dialog (DG::FileDialog::OpenFolder);
        dialog.SetHeader (ManagerText (ID_SCRIPT_MANAGER_STRINGS_FOLDER_TITLE));
        if (dialog.Invoke ()) {
            AddFolderTab (dialog.GetSelectedFolder ());
        }
    }
}

// In Documents/Tapir/folders; one that is there already is only shown
void ScriptManager::NewFolderTab (const GS::UniString& name)
{
    std::string folderName;
    for (const char c : std::string (name.ToCStr (CC_UTF8).Get ())) {
        folderName += static_cast<unsigned char> (c) < 0x20 || std::strchr ("<>:\"/\\|?*", c) != nullptr ? ' ' : c;
    }
    while (!folderName.empty () && (folderName.back () == ' ' || folderName.back () == '.')) {
        folderName.pop_back ();   // Windows leaves them out
    }
    folderName.erase (0, folderName.find_first_not_of (' '));
    if (folderName.empty ()) {
        return;
    }
    IO::Location folder = localActions.scriptsFolder ();
    folder.DeleteLastLocalName ();
    folder.AppendToLocal (IO::Name ("folders"));
    folder.AppendToLocal (IO::Name (GS::UniString (folderName.c_str (), CC_UTF8)));
    bool exists = false;
    if (IO::fileSystem.Contains (folder, &exists) != NoError || (!exists && IO::fileSystem.CreateFolderTree (folder) != NoError)) {
        ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TAB_NEW_FOLDER_FAILED), LocationText (folder).ToPrintf ()));
        return;
    }
    AddFolderTab (folder);
}

// As Add folder in Tapir > Settings...: a localFolders entry of config.json. One that is listed is only shown.
void ScriptManager::AddFolderTab (const IO::Location& folder)
{
    for (const ScriptFolder& listed : ScriptFolders ()) {
        if (IO::Location (listed.path) == folder) {
            OpenFolderTab (listed.path);
            return;
        }
    }
    GS::UniString path;
    folder.ToPath (&path);
    const bool saved = UpdateConfigFile ([&] (JSON::ObjectValue& config) {
        JSON::ArrayValueRef list;
        if (!config.GetOptionalMember ("localFolders", list) || list == nullptr) {
            list = JSON::ArrayValueRef (new JSON::ArrayValue ());
            config.Remove ("localFolders");
            config.AddValue ("localFolders", list);
        }
        JSON::ObjectValueRef entry (new JSON::ObjectValue ());
        entry->Add ("path", path);
        entry->Add ("includePattern", GS::EmptyUniString);
        entry->Add ("excludePattern", GS::EmptyUniString);
        entry->Add ("uvProject", GS::EmptyUniString);
        list->AddValue (entry);
    });
    if (!saved) {
        ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_CONFIG_FAILED), LocationText (Config::GetConfigFileLocation ()).ToPrintf ()));
        return;
    }
    Config::Instance ().Reload ();
    localActions.reload (false);   // refills the palette's list, and with it this one
    OpenFolderTab (path);
}

// Asks first; the folder and its files stay where they are
void ScriptManager::RemoveFolderTab ()
{
    for (const ScriptFolder& folder : ScriptFolders ()) {
        if (folder.path == folderTab) {
            LocalScript source;
            source.kind = LocalScriptKind::LocalFolder;
            source.folderPath = folder.path;
            source.place = folder.name;
            RemoveSource (source);
            return;
        }
    }
}

// Copies of the chosen files, in the folder of the open tab
void ScriptManager::AddFilesToFolderTab ()
{
    const std::string pythonTypeName = GetPythonFileTypeName ();
    FTM::FileTypeManager types ("Python Script");
    const FTM::GroupID group = types.AddGroup (pythonTypeName.c_str ());
    types.AddType (FTM::FileType (pythonTypeName.c_str (), "py", '    ', '    ', 0), group);
    DG::FileDialog dialog (DG::FileDialog::OpenMultiFile);
    dialog.AddFilter (group);
    dialog.SetHeader (ManagerText (ID_SCRIPT_MANAGER_STRINGS_ADD_FILE));
    if (!dialog.Invoke ()) {
        return;
    }
    const IO::Location folder (folderTab);
    for (UIndex i = 0; i < dialog.GetSelectionCount (); ++i) {
        const IO::Location file = dialog.GetSelectedFile (i);
        IO::Name fileName;
        file.GetLastLocalName (&fileName);
        const IO::Location copy (folder, fileName);
        if (copy == file) {
            continue;
        }
        bool exists = false;
        if (IO::fileSystem.Contains (copy, &exists) != NoError || exists) {
            ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_NEW_SCRIPT_EXISTS), fileName.ToString ().ToPrintf ()));
        } else if (IO::fileSystem.Copy (file, copy) != NoError) {
            ShowError (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_WRITE_FAILED), LocationText (copy).ToPrintf ()));
        } else {
            selectedLocalLocation = copy;
        }
    }
    localActions.reload (false);   // refills the palette's list, and with it this one
}

void ScriptManager::ClickRail (const DG::Item* source)
{
    if (source == &railSettingsCell || source == &railSettingsIcon) {
        SettingsDialog::Open ();
        return;
    }
    if (source == &railAddCell || source == &railAddIcon) {
        if (HasAddMenu ()) {
            ShowAddMenu ();
        }
        return;
    }
    if (source == &railRefreshCell || source == &railRefreshIcon) {
        RefreshEverything ();
        return;
    }
    for (const FolderTabItems& tab : folderTabs) {
        if (source == tab.cell.get () || source == tab.icon.get ()) {
            OpenFolderTab (GS::UniString (tab.path));   // a copy: the tabs are laid out again
            return;
        }
    }
    if ((source == &railInstalledCell || source == &railInstalledIcon) && !folderTab.IsEmpty ()) {
        OpenFolderTab (GS::EmptyUniString);
        return;
    }
    DG::RadioButton* radio = nullptr;
    if (source == &railMarketplaceCell || source == &railMarketplaceIcon) {
        radio = &availableTab;
    } else if (source == &railInstalledCell || source == &railInstalledIcon) {
        radio = &scriptsTab;
    } else if (source == &railPaletteCell || source == &railPaletteIcon) {
        radio = &paletteTab;
    }
    if (radio == nullptr || radio->IsSelected ()) {
        return;
    }
    radio->Select ();
    TabChanged ();
}

void ScriptManager::ImageClicked (const DG::ImageClickEvent& ev)
{
    if (ev.GetSource () == &folderIcon || ev.GetSource () == &reportIcon) {
        ClickDetailsLink (ev.GetSource () == &folderIcon);
        return;
    }
    ClickRail (ev.GetSource ());
}

void ScriptManager::TabChanged ()
{
    const DrawFreeze drawFreeze (*this, drawFreezeDepth);
    if (!scriptsTab.IsSelected () && !folderTab.IsEmpty ()) {   // from a folder's tab to Marketplace or Palette
        folderTab.Clear ();
        mineSelection = FilterSelection ();
        KeepScriptsOfFolderTab ();
    }
    // The Palette tab
    if (paletteTab.IsSelected ()) {
        if (!isOnPaletteTab) {
            EnterPaletteTab ();
        }
        LayoutRail ();   // the rail shows the Palette tab chosen (the tab changes without LayoutItems)
        RefreshFiltersToggle ();
        EnforceStateVisibility ();
        return;
    }
    if (isOnPaletteTab) {
        LeavePaletteTab ();
    }
    shownFilters.clear ();   // each tab has its own filters
    LayoutItems ();
    RefreshAll ();
}

void ScriptManager::PopUpChanged (const DG::PopUpChangeEvent& ev)
{
    if (ev.GetSource () == &paletteMovePopUp) {   // 
        if (!isFillingPalette) {
            const short item = paletteMovePopUp.GetSelectedItem ();
            // 1: Choose..., then the folders (no top level: a script out of every folder goes into the default one)
            if (item >= 2) {
                Int32 folderNode = -1;
                Int32 folderNumber = 0;
                for (size_t node = 0; node < paletteNodes.size (); ++node) {
                    if (paletteNodes[node].isFolder && ++folderNumber == item - 1) {
                        folderNode = static_cast<Int32> (node);
                        break;
                    }
                }
                if (folderNode >= 0) {
                    MovePaletteSelectionTo (folderNode);
                }
            }
        }
        return;
    }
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
}

// The group of a row of the filter list, on every page: 0 sources or folders, 1 categories, 2
// statuses, 3 availability, 4 creators; its All row's too
int ScriptManager::FilterRowGroup (DGUserData code) const
{
    if (isOnPaletteTab) {
        if (code == PaletteFilterAllFolders || (code >= PaletteFilterFolderFirst && code < PaletteFilterCategoryFirst)) {
            return 0;
        }
        if (code == PaletteFilterAllCategories || code >= PaletteFilterCategoryFirst) {
            return 1;
        }
        return code == PaletteFilterAllStatuses || code == PaletteFilterRenamed || code == PaletteFilterShortcut ? 2 : -1;
    }
    return HeadGroup (code) >= 0 ? HeadGroup (code) : FilterGroup (code);
}

// The filters each page starts with: Compatible on Marketplace, none on Installed and the
// Palette tab. Clear filters and the bar's x bring them back.
bool ScriptManager::IsDefaultFilters () const
{
    if (isOnPaletteTab) {
        return paletteFilterFolders.empty () && paletteFilterCategories.empty () && !paletteFilterRenamed && !paletteFilterShortcut;
    }
    if (GetCurrentTab () == Tab::Mine) {
        return mineSelection.codes.empty () && mineSelection.sources.empty () && mineSelection.categories.empty () && mineSelectedCreators.empty ();
    }
    return getSelection.sources.empty () && getSelection.categories.empty () && selectedCreators.empty () &&
        getSelection.codes.size () == 1 && getSelection.codes.front () == FilterCompatible;
}

void ScriptManager::ClearFilters ()
{
    searchBox.SetText (GS::EmptyUniString);   // the search too, which may be what leaves no script
    lastSearchText = GS::EmptyUniString;
    if (isOnPaletteTab) {
        paletteFilterFolders.clear ();
        paletteFilterCategories.clear ();
        paletteFilterRenamed = false;
        paletteFilterShortcut = false;
        RefreshPaletteFilterList ();
        RefreshPaletteList (false, false, GS::EmptyUniString);
        return;
    }
    if (GetCurrentTab () == Tab::Mine) {
        mineSelection = FilterSelection ();
        mineSelectedCreators.clear ();
    } else {
        getSelection = FilterSelection ();
        getSelection.codes.push_back (FilterCompatible);
        selectedCreators.clear ();
    }
    RefreshFilterList ();
    RefreshScriptList ();
}

// The names of the filters chosen, as the filter list shows them, in its order
GS::UniString ScriptManager::ActiveFilterNames () const
{
    GS::UniString names;
    for (short row : categoryList.GetSelectedItems ()) {
        GS::UniString name = categoryList.GetTabItemText (row, CategoryNameTab);
        name.Trim ();
        names += (names.IsEmpty () ? GS::EmptyUniString : GS::UniString (", ")) + name;
    }
    return names;
}

// Green while a search is filled in, which shortens the list though its words cannot be seen
void ScriptManager::RefreshSearchStripButton ()
{
    searchStripButton.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), searchBox.GetText ().IsEmpty () ? ID_SCRIPTMANAGER_SMALL_SEARCH_ICON : ID_SCRIPTMANAGER_SMALL_SEARCH_ON_ICON));
}

// What the folded filters do not show: the chosen ones in the bottom line, and a filled in search
void ScriptManager::RefreshFiltersToggle ()
{
    activeFiltersText.SetText (ActiveFilterNames ());
    RefreshSearchStripButton ();
    if (filtersFolded) {
        if (isOnPaletteTab) {
            LayoutPaletteTab ();
        } else {
            PlaceTopBar ();
        }
    }
}

// The chosen filters' names in grey, from left to right in the bar, with the x that brings the page's own back, in
// place of the bar's text (when the catalogue was read, the count) while they are not the page's own. Names that do not
// fit end with "..." (all of them in the tooltip); with less room only the x stays, the button has the count.
bool ScriptManager::PlaceActiveFilters (short left, short right, short textTop)
{
    activeFiltersText.Invalidate ();
    clearFiltersCross.Invalidate ();
    const bool shown = filtersFolded && !IsDefaultFilters ();
    if (!shown || right - left < 20) {
        activeFiltersText.Hide ();
        clearFiltersCross.Hide ();
        return false;
    }
    // A black x of 20 x 20 pixels at the right, the names right-aligned just before it
    PlaceItem (clearFiltersCross, static_cast<short> (right - 20), static_cast<short> (textTop - 1), 20, 20);
    clearFiltersCross.Show ();
    const short namesWidth = static_cast<short> (right - 20 - 2 - left);
    if (namesWidth >= 60) {
        PlaceItem (activeFiltersText, left, textTop, namesWidth, 18);
        activeFiltersText.Show ();
    } else {
        activeFiltersText.Hide ();
    }
    activeFiltersText.Invalidate ();
    clearFiltersCross.Invalidate ();
    return true;
}

void ScriptManager::ItemToolTipRequested (const DG::ItemHelpEvent& ev, GS::UniString* toolTipText)
{
    if (toolTipText == nullptr) {
        return;
    }
    if (ev.GetSource () == &paletteHintText && isOnPaletteTab) {   // the rest of the Palette tab's help
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_PALETTE_LIST);
        return;
    }
    if (ev.GetSource () == &shareOwnButton && shareOwnButton.IsEnabled ()) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_SHARE);
        return;
    }
    if (HasDetailsStrip ()) {
        for (const auto& stripText : stripTexts) {
            if (ev.GetSource () == stripText.first) {
                *toolTipText = stripText.second;
                return;
            }
        }
    }
    if (ev.GetSource () == &folderTabPlus) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_ADD_FOLDER_TAB);
        return;
    }
    if (ev.GetSource () == &folderTabCross) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_CLOSE_FOLDER_TAB);
        return;
    }
    for (const FolderTabItems& tab : folderTabs) {
        if (ev.GetSource () == tab.cell.get () || ev.GetSource () == tab.icon.get ()) {
            *toolTipText = tab.path;
            return;
        }
    }
    if (ev.GetSource () == &searchStripButton) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_SEARCH);
        return;
    }
    if (ev.GetSource () == &filtersFoldButton) {
        *toolTipText = ManagerText (filtersFolded ? ID_SCRIPT_MANAGER_STRINGS_TIP_SHOW_FILTERS : ID_SCRIPT_MANAGER_STRINGS_TIP_HIDE_FILTERS);
        return;
    }
    if (ev.GetSource () == &detailsFoldButton) {
        *toolTipText = ManagerText (detailsFolded ? ID_SCRIPT_MANAGER_STRINGS_TIP_SHOW_DETAILS : ID_SCRIPT_MANAGER_STRINGS_TIP_HIDE_DETAILS);
        return;
    }
    if (ev.GetSource () == &maximiseButton) {
        *toolTipText = ManagerText (maximised ? ID_SCRIPT_MANAGER_STRINGS_TIP_OWN_SIZE : ID_SCRIPT_MANAGER_STRINGS_TIP_MAXIMISE);
        return;
    }
    if (ev.GetSource () == &minimiseButton) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_MINIMISE);
        return;
    }
    // The rail's tabs say their name and count, as the radio buttons do; with the
    // filters folded, the shown page's also says the help their column has
    const auto withHint = [&] (const GS::UniString& name, bool shown) {
        return filtersFolded && shown ? name + "\n\n" + PageHintText () : name;
    };
    if (ev.GetSource () == &railMarketplaceCell || ev.GetSource () == &railMarketplaceIcon) {
        *toolTipText = withHint (availableTab.GetText (), !isOnPaletteTab && GetCurrentTab () == Tab::Get);
        return;
    }
    if (ev.GetSource () == &railInstalledCell || ev.GetSource () == &railInstalledIcon) {
        *toolTipText = withHint (scriptsTab.GetText (), !isOnPaletteTab && GetCurrentTab () == Tab::Mine);
        return;
    }
    if (ev.GetSource () == &railPaletteCell || ev.GetSource () == &railPaletteIcon) {
        *toolTipText = withHint (ManagerText (ID_SCRIPT_MANAGER_STRINGS_PAGE_PALETTE), isOnPaletteTab);
        return;
    }
    if (ev.GetSource () == &railSettingsCell || ev.GetSource () == &railSettingsIcon) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_PAGE_SETTINGS);
        return;
    }
    // The filters chosen, in full, and a source's whole address
    if (ev.GetSource () == &recapText && !isOnPaletteTab && GetCurrentTab () == Tab::Mine && !hasCatalogue) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_NOT_CHECKED) + "\n" + catalogueTimeText.GetText ();
        return;
    }
    if (ev.GetSource () == &activeFiltersText) {
        *toolTipText = ActiveFilterNames ();
        return;
    }
    if (ev.GetSource () == &clearFiltersCross) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_CLEAR_FILTERS);
        return;
    }
    if (ev.GetSource () == &categoryList) {
        const short row = ev.GetSubItem ();
        if (!isOnPaletteTab && GetCurrentTab () == Tab::Mine && row >= 1 && row <= categoryList.GetItemCount ()) {
            const DGUserData code = categoryList.GetItemValue (row);
            if (code >= FilterSourceFirst && code < FilterCategoryFirst && static_cast<UIndex> (code - FilterSourceFirst) < localSources.GetSize ()) {
                *toolTipText = KeyPlace (localSources[static_cast<UIndex> (code - FilterSourceFirst)]);
            }
        }
        return;
    }
    // A name the list cuts ("...") in full
    if (ev.GetSource () == &paletteList) {
        const short row = ev.GetSubItem ();
        if (row >= 1 && row <= paletteList.GetItemCount ()) {
            const GS::UniString name = paletteList.GetTabItemText (row, PaletteNameTab);
            if (MeasureDialogItemText (GetId (), paletteList.GetId (), paletteList.GetResolutionFactor (), name, false) + 6 > shownPaletteNameWidth) {
                *toolTipText = name;
            }
        }
        return;
    }
    if (ev.GetSource () == paletteNameClear.get ()) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_USE_OWN_NAME);
        return;
    }
    for (short slot = 0; slot < ShortcutBoxCount; ++slot) {
        if (ev.GetSource () == shortcutBoxes[slot].get ()) {
            if (slot == shortcutOwnSlot) {
                *toolTipText = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_SHORTCUT_OWN), static_cast<int> (slot + 1));
            } else if (!shortcutSlotNames[slot].IsEmpty ()) {
                *toolTipText = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_SHORTCUT_USED), static_cast<int> (slot + 1), shortcutSlotNames[slot].ToPrintf ());
            } else {
                *toolTipText = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_SHORTCUT_FREE), static_cast<int> (slot + 1));
            }
            return;
        }
    }
    if (ev.GetSource () == &keepCheckBox && keepCheckBox.GetText () == ManagerText (ID_SCRIPT_MANAGER_STRINGS_KEEP_BUILT_IN)) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_KEEP_BUILT_IN);
        return;
    }
    if (ev.GetSource () == &folderButton && GetCurrentTab () == Tab::Mine) {
        *toolTipText = folderTipText;
        return;
    }
    if (ev.GetSource () == &railRefreshCell || ev.GetSource () == &railRefreshIcon) {
        *toolTipText = catalogueTimeText.GetText ();   // when the catalogue was read
        return;
    }
    if (ev.GetSource () == &railAddCell || ev.GetSource () == &railAddIcon || ev.GetSource () == &plusButton) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_ADD);
        return;
    }
    if (ev.GetSource () == &scriptList) {
        const short row = ev.GetSubItem ();
        GS::UniString cutName;
        if (row >= 1 && row <= scriptList.GetItemCount ()) {
            const GS::UniString name = scriptList.GetTabItemText (row, ScriptNameTab);
            if (MeasureDialogItemText (GetId (), scriptList.GetId (), scriptList.GetResolutionFactor (), name, false) + 6 > shownNameWidth) {
                cutName = name;
            }
        }
        struct PrependName {
            GS::UniString* text;
            const GS::UniString& name;
            ~PrependName () { if (!name.IsEmpty ()) { *text = text->IsEmpty () ? name : name + "\n\n" + *text; } }
        } prependName { toolTipText, cutName };
        // The days themselves after the summary, as the list says how long ago
        const Script* dated = nullptr;
        if (GetCurrentTab () == Tab::Mine) {
            const LocalScript* script = GetLocalScriptOfRow (row);
            if (script != nullptr && !script->info.summary.IsEmpty ()) {
                *toolTipText = script->info.summary;
            }
            dated = script != nullptr ? GetMarketplaceScript (*script) : nullptr;
        } else if (row >= 1 && static_cast<size_t> (row) <= shownScripts.size () && shownScripts[static_cast<size_t> (row - 1)] < scripts.size ()) {
            dated = &scripts[shownScripts[static_cast<size_t> (row - 1)]];
            *toolTipText = dated->summary;
        }
        if (dated != nullptr && !dated->versions.empty () && !dated->versions.front ().date.IsEmpty ()) {
            *toolTipText += (toolTipText->IsEmpty () ? GS::EmptyUniString : GS::UniString ("\n\n")) + GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_DATES),
                dated->versions.front ().date.ToPrintf (), CreatedDay (*dated).ToPrintf ());
        }
        return;
    }
    if (ev.GetSource () == &fitsCheckBox) {
        *toolTipText = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_COMPATIBLE),
            static_cast<int> (VersionChecker::ArchicadMainVersion ()), GS::UniString (ADDON_VERSION).ToPrintf ());
        return;
    }
    // A greyed out button says why; an enabled one keeps its own help text.
    if (ev.GetSource () == &copyButton && !copyButton.IsEnabled ()) {
        // Edit or Make my own copy turned off by the office policy's "authoring" keys (#4420)
        const LocalScript* script = GetSelectedLocalScript ();
        const OfficePolicy::Policy& officePolicy = OfficePolicy::Current ();
        if (script != nullptr && (IsOwnFile (*script) ? !officePolicy.allowEdit : (officePolicy.personalScripts && !officePolicy.allowMakeOwnCopy))) {
            *toolTipText = OfficePolicy::TurnedOffText ();
        }
        return;
    }
    if (ev.GetSource () == &applyButton && !applyButton.IsEnabled ()) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_BATCH_INSTALL);
    } else if (ev.GetSource () == &discardButton && !discardButton.IsEnabled ()) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_BATCH_UNINSTALL);
    } else if (ev.GetSource () == &stopButton && !stopButton.IsEnabled ()) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_NOT_RUNNING);
    } else if (ev.GetSource () == &runButton && !runButton.IsEnabled ()) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_RUNNING);
    } else if (ev.GetSource () == &updateButton && !updateButton.IsEnabled () && batchUpdateShown && HasSeveralLocalSelected ()) {
        *toolTipText = ManagerText (ID_SCRIPT_MANAGER_STRINGS_TIP_SEVERAL_NO_UPDATE);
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
    } else if (ev.GetSource () == &sponsorLink && !linkedSponsorUrl.IsEmpty ()) {
        const Script* script = GetDetailsScript ();
        if (script != nullptr) {
            const GS::UniString author = script->authorName.IsEmpty () ? script->authorGithub : script->authorName;
            *toolTipText = GS::UniString::Printf (LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_TIP_SPONSOR), author.ToPrintf ());
        }
    }
}

void ScriptManager::StaticTextClicked (const DG::StaticTextClickEvent& ev)
{
    if (ev.GetSource () == &railMarketplaceCell || ev.GetSource () == &railInstalledCell || ev.GetSource () == &railPaletteCell ||
        ev.GetSource () == &railSettingsCell || ev.GetSource () == &railAddCell || ev.GetSource () == &railRefreshCell) {
        ClickRail (ev.GetSource ());
        return;
    }
    if (ev.GetSource () == &folderTabCross) {
        RemoveFolderTab ();
        return;
    }
    for (const FolderTabItems& tab : folderTabs) {
        if (ev.GetSource () == tab.cell.get ()) {
            ClickRail (ev.GetSource ());
            return;
        }
    }
    if (ev.GetSource () == &clearFiltersCross) {   // 
        ClearFilters ();
        return;
    }
    if (ev.GetSource () == &bylineText && !linkedCreator.IsEmpty ()) {
        const Script* script = GetDetailsScript ();
        ShowScriptsOfCreator (linkedCreator, script != nullptr ? script->slug : GS::EmptyUniString);
    } else if (ev.GetSource () == &categoryValue && linkedCategory >= 0) {
        ShowScriptsOfCategory (linkedCategory);
    } else if (ev.GetSource () == &licenceValue && !linkedLicenceUrl.IsEmpty ()) {
        OpenUrl (linkedLicenceUrl);
    } else if (ev.GetSource () == &sponsorLink && !linkedSponsorUrl.IsEmpty ()) {
        OpenUrl (linkedSponsorUrl);
    } else if (ev.GetSource () == &folderLink || ev.GetSource () == &reportLink) {
        ClickDetailsLink (ev.GetSource () == &folderLink);
    }
}

// Show in folder (Open on GitHub) or Report a problem, by the words or by the icon beside them
void ScriptManager::ClickDetailsLink (bool isFolder)
{
    if (isFolder) {
        const LocalScript* local = GetSelectedLocalScript ();
        if (local != nullptr) {
            if (local->webUrl.IsEmpty ()) {
                localActions.showInFolder (local->fileLocation);
            } else {
                localActions.openWebpage (local->webUrl);
            }
        }
    } else {
        if (GetCurrentTab () == Tab::Mine) {
            const LocalScript* local = GetSelectedLocalScript ();
            if (local != nullptr) {
                ReportProblem (local, GetMarketplaceScript (*local));
            }
        } else {
            ReportProblem (nullptr, GetSelectedScript ());
        }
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
    selectedCreators = { key };   // in place of the creators chosen; the other filters stay
    RefreshAll ();
}

// Only the category's scripts on this tab; on Marketplace of every creator.
void ScriptManager::ShowScriptsOfCategory (short category)
{
    // In place of the categories chosen; the other filters stay (Compatible too, so the
    // scripts not made for this Archicad do not come back)
    std::vector<DGUserData> filters;
    for (DGUserData code : GetSelectedFilters ()) {
        if (FilterGroup (code) != 1 && FilterGroup (code) != 4) {
            filters.push_back (code);
        }
    }
    filters.push_back (FilterCategoryFirst + category);
    SetSelectedFilters (filters);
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
            if (HasInstance () && Instance ().minimisedLogo != nullptr && Instance ().minimisedLogo->IsVisible ()) {
                Instance ().minimisedLogo->Hide ();
                Instance ().logoHiddenByArchicad = true;
            }
            break;

        case APIPalMsg_HidePalette_End:
            if (HasInstance () && Instance ().logoHiddenByArchicad) {
                Instance ().logoHiddenByArchicad = false;
                Instance ().minimisedLogo->Show ();   // where it was
            }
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


// ---- The Palette tab (#4434) -----------------------------------------------------------------------------------------

void BringDialogItemToFront (short dialId, short itemId);   // TapirPaletteResize.cpp

static Gfx::Color PaletteFolderBandColor ()
{
#ifdef ServerMainVers_2900
    if (DG::IsDarkMode ()) {
        return Gfx::Color (72, 72, 72);
    }
#endif
    return Gfx::Color (226, 226, 226);
}


std::vector<DG::Item*> ScriptManager::GetStandardItems ()
{
    // Every item of the two other tabs, but the tabs themselves and Close
    return {
        &searchBox, &catalogueTimeText, &refreshButton, &categoryList,
        &categoryPopUp, &fitsCheckBox, &scriptList, &nameText, &bylineText, &summaryText, &changesLabel, &changesValue,
        &archicadLabel, &archicadValue, &tapirLabel, &tapirValue, &licenceLabel, &licenceValue, &whatIsNewTitle, &changelogText,
        &shareButton, &scriptsPageButton, &installButton, &removeButton, &updateButton,
        &updateAllButton, &readmeBrowser, &resultText, &runButton, &stopButton, &outputButton, &fixButton, &addScriptButton,
        &newScriptButton, &plusButton, &versionPopUp, &sortPopUp, &versionLabel, &copyButton, &keepCheckBox, &folderButton, &reportButton,
        &undoText, &undoButton, &creatorList, &creatorPopUp, &followCheckBox, &applyButton, &discardButton, &categoryLabel,
        &categoryValue, &versionStateText, &shortcutLabel, &shortcutPopUp, &menuNameLabel, &menuNameEdit, &paletteNameLabel, &paletteNameEdit, &detailsSplitter
    };
}

// The other tabs' list, filters and list buttons; the details column stays, for the script selected in the Palette tab.
std::vector<DG::Item*> ScriptManager::GetPaletteHiddenItems ()
{
    return {
        &refreshButton, &fitsCheckBox, &scriptList,
        &addScriptButton, &newScriptButton, &sortPopUp, &creatorList, &creatorPopUp, &scriptsPageButton, &updateAllButton,
        &undoText, &undoButton, &applyButton, &discardButton, &installButton, &followCheckBox
    };
}

void ScriptManager::EnterPaletteTab ()
{
    isOnPaletteTab = true;
    visibilityBeforePalette.clear ();
    for (DG::Item* item : GetStandardItems ()) {
        visibilityBeforePalette.emplace_back (item, item->IsVisible ());
    }
    for (DG::Item* item : GetPaletteHiddenItems ()) {
        item->Hide ();
    }
    DG::Item* const paletteItems[] = {
        &paletteList, &paletteFolderLabel, &paletteFolderEdit, &paletteNewFolderButton, &paletteRenameButton,
        &paletteDeleteFolderButton, &paletteUpButton, &paletteDownButton, &paletteMoveLabel, &paletteMovePopUp,
        &paletteResetButton, &paletteHintText
    };
    for (DG::Item* item : paletteItems) {
        item->Show ();
    }
    // The same search and filter list as the other pages, the folders' and the statuses'
    searchBox.SetVisibility (!filtersFolded);
    categoryList.SetVisibility (!filtersFolded);
    recapText.Show ();
    paletteMoveLabel.Hide ();
    LoadPaletteArrangement ();
    LayoutPaletteTab ();
    RefreshPaletteFilterList ();
    RefreshPaletteList (false, false, GS::EmptyUniString);
}

void ScriptManager::LeavePaletteTab ()
{
    EndPaletteInlineRename (false);
    isOnPaletteTab = false;
    DG::Item* const paletteItems[] = {
        &paletteList, &paletteFolderLabel, &paletteFolderEdit, &paletteNewFolderButton, &paletteRenameButton,
        &paletteDeleteFolderButton, &paletteUpButton, &paletteDownButton, &paletteMoveLabel, &paletteMovePopUp,
        &paletteResetButton, &paletteHintText
    };
    for (DG::Item* item : paletteItems) {
        item->Hide ();
    }
    for (const std::pair<DG::Item*, bool>& entry : visibilityBeforePalette) {
        entry.first->SetVisibility (entry.second);
    }
    visibilityBeforePalette.clear ();
    shownFilters.clear ();   // the filter list is the other page's again
}

void ScriptManager::EnforcePaletteTab ()
{
    if (!isOnPaletteTab) {
        return;
    }
    for (DG::Item* item : GetPaletteHiddenItems ()) {
        if (item->IsVisible ()) {
            item->Hide ();
        }
    }
}

// The list takes the rectangle of the other tabs' list (#4434 remark), the folder controls the details' column, the
// note the filters' column. The handle in front of each row drags it, as in Archicad's Property Manager.
void ScriptManager::LayoutPaletteTab ()
{
    const LayoutGuard layoutGuard (layoutDepth);   // the header's resize events of this layout are not the user's
    const short height = GetClientHeight ();
    // Always under the bar of its buttons (#4434 remark: at 1056 pixels the list started at the bar's top),
    // down to the window's bottom margin
    const short listLeft = ListLeft ();
    const short listTop = ListTop ();
    const short listWidth = static_cast<short> (ListRight () - listLeft);
    const short listHeight = static_cast<short> (PaneBottom (height) - listTop);
    paletteList.Invalidate ();
    PlaceItem (paletteList, listLeft, listTop, listWidth, listHeight);
    paletteList.Invalidate ();
    // The columns of Archicad's Property Manager: the handle, a folder's triangle, the name, then what the script is,
    // left of the scroll bar and the frame (Original name, Shortcut and Category)
    const short plusLeft = static_cast<short> (listWidth - 22 - PalettePlusWidth);
    // Original name and Category as dragged (else what their values need, else 22% and 28% of what the three share),
    // the name what they leave; Shortcut keeps its width and always shows. A width dragged in
    // the wide layout is not used in the others, and with no dragged width the name keeps at least 200 pixels: Original
    // name goes first, then Category; a dragged width makes them smaller together, as before
    const Int32 columnsWidth = plusLeft - PaletteNameLeft - PaletteShortcutWidth;
    const bool useDragged = savedPaletteSourceWidth > 0 || savedPaletteCategoryWidth > 0;
    Int32 sourceWidth = useDragged && savedPaletteSourceWidth > 0 ? savedPaletteSourceWidth : fittedPaletteSourceWidth > 0 ? fittedPaletteSourceWidth : columnsWidth * 22 / 100;
    Int32 categoryWidth = useDragged && savedPaletteCategoryWidth > 0 ? savedPaletteCategoryWidth : fittedPaletteCategoryWidth > 0 ? fittedPaletteCategoryWidth : columnsWidth * 28 / 100;
    constexpr Int32 leastName = 200;
    if (!useDragged && columnsWidth - sourceWidth - categoryWidth < leastName) {
        sourceWidth = 0;
    }
    if (!useDragged && columnsWidth - sourceWidth - categoryWidth < leastName) {
        categoryWidth = 0;
    }
    const Int32 mostForOthers = columnsWidth - MinNameColumnWidth;
    if (sourceWidth + categoryWidth > mostForOthers && mostForOthers > 0) {
        const Int32 others = sourceWidth + categoryWidth;
        sourceWidth = sourceWidth * mostForOthers / others;
        categoryWidth = categoryWidth * mostForOthers / others;
    }
    shownPaletteSourceWidth = static_cast<short> (sourceWidth);
    shownPaletteCategoryWidth = static_cast<short> (categoryWidth);
    shownPaletteNameWidth = static_cast<short> (columnsWidth - sourceWidth - categoryWidth);
    const short sourceLeft = static_cast<short> (PaletteNameLeft + shownPaletteNameWidth);
    const short shortcutLeft = static_cast<short> (sourceLeft + shownPaletteSourceWidth);
    const short categoryLeft = static_cast<short> (shortcutLeft + PaletteShortcutWidth);
    const short tabBegins[PaletteTabCount + 1] = { 0, PaletteDragWidth, PaletteNameLeft, sourceLeft, shortcutLeft, categoryLeft, plusLeft,
                                                   static_cast<short> (plusLeft + PalettePlusWidth) };
    const GS::UniString headerTexts[PaletteTabCount] = { GS::EmptyUniString, GS::EmptyUniString, ManagerText (ID_SCRIPT_MANAGER_STRINGS_NAME_COLUMN), ManagerText (ID_SCRIPT_MANAGER_STRINGS_ORIGINAL_NAME),
        ManagerText (ID_SCRIPT_MANAGER_STRINGS_SHORTCUT_COLUMN), ManagerText (ID_SCRIPT_MANAGER_STRINGS_CATEGORY_COLUMN), GS::EmptyUniString };
    for (short tab = 1; tab <= PaletteTabCount; ++tab) {
        const bool centred = tab == PaletteDragTab || tab == PaletteFoldTab || tab == PalettePlusTab;
        paletteList.SetTabFieldProperties (tab, tabBegins[tab - 1], tabBegins[tab], centred ? DG::ListBox::Center : DG::ListBox::Left,
            centred ? DG::ListBox::NoTruncate : DG::ListBox::EndTruncate, false);
        const short tabWidth = static_cast<short> (tabBegins[tab] - tabBegins[tab - 1]);
        paletteList.SetHeaderItemText (tab, tabWidth > 0 ? headerTexts[tab - 1] : GS::EmptyUniString);
        paletteList.SetHeaderItemSize (tab, static_cast<short> (tabBegins[tab] - tabBegins[tab - 1]));
        // The borders after the name and after the source are dragged, each taken from the column on its right (DG moves
        // a border only when a sizeable column follows); the category's is the +'s, which is not sizeable and stays
        const bool sizeable = tab == PaletteNameTab || tab == PaletteSourceTab || tab == PaletteCategoryTab;
        paletteList.SetHeaderItemSizeableFlag (tab, sizeable);
        paletteList.SetHeaderItemMinSize (tab, tab == PaletteNameTab ? MinNameColumnWidth : sizeable ? MinColumnWidth : static_cast<short> (0));
    }
    ShowOrHideColumnValues (paletteList, PaletteSourceTab, IsColumnTooNarrow (shownPaletteSourceWidth, fittedPaletteSourceWidth),
        &paletteSourceHidden, &paletteSourceValues);
    ShowOrHideColumnValues (paletteList, PaletteCategoryTab, IsColumnTooNarrow (shownPaletteCategoryWidth, fittedPaletteCategoryWidth),
        &paletteCategoryHidden, &paletteCategoryValues);
    // New folder, Delete folder, Move to folder... and Reset order... in a bar above the list,
    // the count in grey at its right end; the left column has the search, the folders' and statuses' filters and two
    // lines of help. A folder is renamed in its row: no name field nor Rename button
    paletteFolderLabel.Hide ();
    paletteFolderEdit.Hide ();
    paletteRenameButton.Hide ();
    paletteMoveLabel.Hide ();
    paletteResetButton.Hide ();   // no Reset order
    paletteNewFolderButton.Show ();
    {
        // The bar above the list, in every layout: the buttons at their own width (Move to folder... at least 140), the
        // count in grey at the right end on the white's edge, left out first when the bar is too short (#4434 remark)
        const short barY = BarTop ();
        const short newWidth = std::max (static_cast<short> (90), TextButtonWidth (paletteNewFolderButton, paletteNewFolderButton.GetText (), 16));
        const short deleteWidth = std::max (static_cast<short> (96), TextButtonWidth (paletteDeleteFolderButton, paletteDeleteFolderButton.GetText (), 16));
        const short moveNeed = std::max (static_cast<short> (140),
            TextButtonWidth (paletteMovePopUp, ManagerText (ID_SCRIPT_MANAGER_STRINGS_MOVE_TO_FOLDER), 30));
        const short fixedWidth = static_cast<short> (newWidth + deleteWidth + 2 * ButtonGap);
        short moveWidth = static_cast<short> (listWidth - 16 - fixedWidth - ButtonGap - 130);
        const short moveMost = std::max (static_cast<short> (160), moveNeed);
        moveWidth = moveWidth > moveMost ? moveMost : moveWidth < moveNeed ? moveNeed : moveWidth;
        moveWidth = std::min (moveWidth, static_cast<short> (listWidth - fixedWidth));   // a side bar open in a small window
        paletteMovePopUp.SetVisibility (moveWidth >= 60);
        moveWidth = std::max (moveWidth, static_cast<short> (60));
        short bx = listLeft;
        paletteNewFolderButton.Invalidate ();
        paletteDeleteFolderButton.Invalidate ();
        paletteMovePopUp.Invalidate ();
        PlaceItem (paletteNewFolderButton, bx, barY, newWidth, 24);
        bx = static_cast<short> (bx + newWidth + ButtonGap);
        PlaceItem (paletteDeleteFolderButton, bx, barY, deleteWidth, 24);
        bx = static_cast<short> (bx + deleteWidth + ButtonGap);
        PlaceItem (paletteMovePopUp, bx, static_cast<short> (barY + 1), moveWidth, 22);
        bx = static_cast<short> (bx + moveWidth + ButtonGap);
        paletteNewFolderButton.Invalidate ();
        paletteDeleteFolderButton.Invalidate ();
        paletteMovePopUp.Invalidate ();
        LayoutBottomLine ();   // the count
    }
    if (!filtersFolded) {
        // The filters down to the button that folds them and the two lines of help beside it
        const short filtersLeft = Spacing;
        const short filtersWidth = GetFiltersWidth ();
        const short filtersTop = SideBarFiltersTop;
        categoryList.Invalidate ();
        PlaceItem (categoryList, filtersLeft, filtersTop, filtersWidth, static_cast<short> (PaneBottom (height) - StripButtonSize - ButtonGap - filtersTop));
        categoryList.Invalidate ();
        paletteHintText.SetText (PageHintText ());
        PlaceItem (paletteHintText, static_cast<short> (filtersLeft + StripButtonSize + ButtonGap), static_cast<short> (PaneBottom (height) - StripButtonSize + 1), static_cast<short> (filtersWidth - StripButtonSize - ButtonGap), 30);
        paletteHintText.Show ();
    } else {
        paletteHintText.Hide ();   // in the rail's tooltips
    }
    // Moving is done by dragging; the two buttons stay hidden
    paletteUpButton.Hide ();
    paletteDownButton.Hide ();
    DG::Item* const paletteItems[] = {
        &paletteTab, &paletteList, &paletteFolderLabel, &paletteFolderEdit, &paletteNewFolderButton, &paletteRenameButton,
        &paletteDeleteFolderButton, &paletteUpButton, &paletteDownButton, &paletteMoveLabel, &paletteMovePopUp,
        &paletteResetButton, &paletteHintText, &searchBox
    };
    for (DG::Item* item : paletteItems) {
        item->Invalidate ();
    }
}

const LocalScript* ScriptManager::FindVisibleLocalScript (const GS::UniString& key) const
{
    for (const LocalScript& script : localScripts) {
        if (!script.isHidden && script.arrangementKey == key) {
            return &script;
        }
    }
    return nullptr;
}

// palette.json's arrangement, else the palette's sections as folders; then every shown script it does not name, at the
// end. The scripts it names that are hidden or gone stay in it, so a script shown again comes back where it was.
// The name, or the name with " (2)", " (3)", ... when another folder than the one at except has it
// (case ignored): the palette's pop-up and the Move to list tell the folders apart by their names.
GS::UniString ScriptManager::UniquePaletteFolderName (const GS::UniString& name, size_t except) const
{
    const auto isTaken = [&] (const GS::UniString& candidate) {
        const GS::UniString lower = ToLowerCased (candidate);
        for (size_t i = 0; i < paletteNodes.size (); ++i) {
            if (i != except && paletteNodes[i].isFolder && ToLowerCased (paletteNodes[i].key) == lower) {
                return true;
            }
        }
        return false;
    };
    GS::UniString result = name;
    for (int i = 2; isTaken (result); ++i) {
        result = GS::UniString::Printf ("%T (%d)", name.ToPrintf (), i);
    }
    return result;
}

void ScriptManager::LoadPaletteArrangement ()
{
    paletteNodes.clear ();
    GS::Array<GS::UniString> arrangement;
    if (localActions.paletteState != nullptr) {
        arrangement = localActions.paletteState ().Arrangement ();
    }
    if (arrangement.IsEmpty () && localActions.defaultArrangement != nullptr) {
        arrangement = localActions.defaultArrangement ();
    }
    std::vector<GS::UniString> named;
    const auto isNamed = [&] (const GS::UniString& key) { return std::find (named.begin (), named.end (), key) != named.end (); };
    const GS::UniString folderPrefix ("folder:");
    const GS::UniString folderEnd ("/");
    for (UIndex i = 0; i < arrangement.GetSize (); ++i) {
        const GS::UniString& entry = arrangement[i];
        if (entry.BeginsWith (folderPrefix)) {
            PaletteNode folder;
            folder.isFolder = true;
            folder.key = entry.GetSubstring (folderPrefix.GetLength (), entry.GetLength () - folderPrefix.GetLength ());
            for (++i; i < arrangement.GetSize () && arrangement[i] != folderEnd; ++i) {
                if (!isNamed (arrangement[i])) {
                    named.push_back (arrangement[i]);
                    folder.children.push_back (arrangement[i]);
                }
            }
            folder.key = UniquePaletteFolderName (folder.key, paletteNodes.size ());   // two of one name: the second is renamed
            paletteNodes.push_back (folder);
        } else if (entry != folderEnd && !entry.IsEmpty () && !isNamed (entry)) {
            named.push_back (entry);
            PaletteNode script;
            script.key = entry;
            paletteNodes.push_back (script);
        }
    }
    for (const LocalScript& script : localScripts) {
        if (!script.isHidden && !script.arrangementKey.IsEmpty () && !isNamed (script.arrangementKey)) {
            named.push_back (script.arrangementKey);
            PaletteNode node;
            node.key = script.arrangementKey;
            paletteNodes.push_back (node);
        }
    }
    PlaceLooseScriptsInDefaultFolder ();
}

// No script stays out of a folder. The scripts of the top level (installed or added since,
// out of a deleted folder, dropped above the first folder) go to the end of the folder named "Scripts", made at the
// end when a shown script needs it. Deleted, it comes back when needed; renamed, it is an ordinary folder and the
// next script out of every folder makes a new "Scripts".
void ScriptManager::PlaceLooseScriptsInDefaultFolder ()
{
    std::vector<PaletteNode> nodes;
    std::vector<GS::UniString> loose;
    bool needed = false;
    for (const PaletteNode& node : paletteNodes) {
        if (node.isFolder) {
            nodes.push_back (node);
        } else {
            loose.push_back (node.key);
            needed = needed || FindVisibleLocalScript (node.key) != nullptr;
        }
    }
    if (loose.empty ()) {
        return;
    }
    const GS::UniString defaultName (TapirPalette::DefaultScriptFolderName);
    auto folder = std::find_if (nodes.begin (), nodes.end (), [&] (const PaletteNode& node) { return node.key == defaultName; });
    if (folder == nodes.end ()) {
        if (!needed) {
            return;   // only hidden scripts: they wait at the top level, where nothing shows them
        }
        PaletteNode created;
        created.isFolder = true;
        created.key = defaultName;
        nodes.push_back (created);
        folder = nodes.end () - 1;
    }
    for (const GS::UniString& key : loose) {
        folder->children.push_back (key);
    }
    paletteNodes = nodes;
}

void ScriptManager::SavePaletteArrangement ()
{
    if (localActions.paletteState == nullptr) {
        return;
    }
    PlaceLooseScriptsInDefaultFolder ();
    GS::Array<GS::UniString> arrangement;
    for (const PaletteNode& node : paletteNodes) {
        if (node.isFolder) {
            arrangement.Push (GS::UniString ("folder:") + node.key);
            for (const GS::UniString& child : node.children) {
                arrangement.Push (child);
            }
            arrangement.Push (GS::UniString ("/"));
        } else {
            arrangement.Push (node.key);
        }
    }
    localActions.paletteState ().SetArrangement (arrangement);
    if (localActions.arrangementChanged != nullptr) {
        // Saves palette.json and builds the dropdown again, which calls LocalScriptsChanged: the tab's nodes are not
        // read again there, the caller lists them.
        isSavingPalette = true;
        localActions.arrangementChanged ();
        isSavingPalette = false;
    }
}

// The Source and Category columns take the width their values need (FitColumnWidth), measured once the list is made.
void ScriptManager::FitPaletteColumns ()
{
    const short count = static_cast<short> (paletteList.GetItemCount ());
    const auto fit = [&] (short tab, const GS::UniString& title) -> short {
        if (count == 0) {
            return 0;
        }
        std::vector<short> widths;
        for (short row = 1; row <= count; ++row) {
            const GS::UniString text = paletteList.GetTabItemText (row, tab);
            if (!text.IsEmpty ()) {
                widths.push_back (MeasureDialogItemText (GetId (), paletteList.GetId (), paletteList.GetResolutionFactor (), text, false));
            }
        }
        return FitColumnWidth (widths, MeasureDialogItemText (GetId (), paletteList.GetId (), paletteList.GetResolutionFactor (), title, false));
    };
    fittedPaletteSourceWidth = fit (PaletteSourceTab, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ORIGINAL_NAME));
    fittedPaletteCategoryWidth = fit (PaletteCategoryTab, ManagerText (ID_SCRIPT_MANAGER_STRINGS_CATEGORY_COLUMN));
    if (isOnPaletteTab) {
        LayoutPaletteTab ();
    }
}

// The name the palette's dropdown shows: a marketplace script's name, else its file name without the extension.
static GS::UniString PaletteRowName (const LocalScript& script)
{
    // The title in the language of Tapir > Settings > Language (#4694), a marketplace script's too
    if (!script.info.localizedTitle.IsEmpty ()) {
        return script.info.localizedTitle;
    }
    if (script.kind == LocalScriptKind::Marketplace) {
        return script.name;
    }
    if (!script.info.title.IsEmpty ()) {
        return script.info.title;   // its title, with its spaces, as the palette shows it
    }
    GS::UniString text = script.fileName;
    const UIndex dot = text.FindLast ('.');
    if (dot != MaxUIndex && dot > 0) {
        text = text.GetPrefix (dot);
    }
    return text;
}

// The name the palette shows: the one the user gave it, else its own
static GS::UniString PaletteShownName (const LocalScript& script)
{
    return script.displayName.IsEmpty () ? PaletteRowName (script) : script.displayName;
}

// The palette shows another name than its own
static bool PaletteIsRenamed (const LocalScript& script)
{
    return !script.displayName.IsEmpty () && script.displayName != PaletteRowName (script);
}

// A script of the folder (empty: none) that the search keeps, and the filters of every group
// but the one left out (0 folders, 1 categories, 2 statuses; -1 none)
bool ScriptManager::PaletteScriptMatches (const LocalScript& script, const GS::UniString& folder, int groupLeftOut)
{
    const bool withFolders = groupLeftOut != 0;
    const bool withStatuses = groupLeftOut != 2;
    if (groupLeftOut != 1 && !paletteFilterCategories.empty ()) {
        const short order = script.info.category.IsEmpty () ? CategoryCount : CategoryOrder (script.info.category);
        if (std::find (paletteFilterCategories.begin (), paletteFilterCategories.end (), order) == paletteFilterCategories.end ()) {
            return false;
        }
    }
    const GS::UniString search = ToLowerCased (searchBox.GetText ());
    if (!search.IsEmpty () && !ToLowerCased (PaletteShownName (script)).Contains (search) && !ToLowerCased (PaletteRowName (script)).Contains (search) &&
        !ToLowerCased (script.info.category).Contains (search)) {
        return false;
    }
    if (withFolders && !paletteFilterFolders.empty () &&
        std::find (paletteFilterFolders.begin (), paletteFilterFolders.end (), folder) == paletteFilterFolders.end ()) {
        return false;
    }
    if (withStatuses && (paletteFilterRenamed || paletteFilterShortcut)) {
        const bool renamed = PaletteIsRenamed (script);
        const bool hasShortcut = TapirPalette::Instance ().FindShortcutSlot (script.fileLocation) >= 0;
        if (!((paletteFilterRenamed && renamed) || (paletteFilterShortcut && hasShortcut))) {
            return false;
        }
    }
    return true;
}

// A row the search or the filters leave out: light grey and italic, still listed and dragged
void ScriptManager::MarkPaletteRowOut (short row)
{
    if (row >= 1) {
        if (paletteRowsOut.size () < static_cast<size_t> (row)) {
            paletteRowsOut.resize (static_cast<size_t> (row), false);
        }
        paletteRowsOut[static_cast<size_t> (row - 1)] = true;
    }
    for (short tab = PaletteNameTab; tab <= PaletteCategoryTab; ++tab) {
        paletteList.SetTabItemColor (row, tab, Gfx::Color (0xB8, 0xB8, 0xB8));
        paletteList.SetTabItemFontStyle (row, tab, DG::Font::Italic);
    }
}

// The filter list of the Palette tab: All folders and each folder, All statuses, Renamed and
// With a shortcut, each with the scripts it keeps with the search and the other group
void ScriptManager::RefreshPaletteFilterList ()
{
    struct Filter {
        DGUserData    code;
        GS::UniString text;
        int           count;
        bool          selected;
    };
    std::vector<Filter> filters;
    paletteFilterFolderNames.clear ();
    int allFolders = 0;
    int allCategories = 0;
    int allStatuses = 0;
    int renamed = 0;
    int withShortcut = 0;
    std::vector<int> folderCounts;
    int categoryCounts[CategoryCount + 1] = {};   // CategoryCount: None
    bool categoryUsed[CategoryCount + 1] = {};
    const auto visit = [&] (const LocalScript& script, const GS::UniString& folder) {
        const short order = script.info.category.IsEmpty () ? CategoryCount : CategoryOrder (script.info.category);
        categoryUsed[order] = true;
        if (PaletteScriptMatches (script, folder, 1)) {
            ++allCategories;
            ++categoryCounts[order];
        }
        if (PaletteScriptMatches (script, folder, 0)) {
            ++allFolders;
            if (!folder.IsEmpty ()) {
                for (size_t i = 0; i < paletteFilterFolderNames.size (); ++i) {
                    if (paletteFilterFolderNames[i] == folder) {
                        ++folderCounts[i];
                    }
                }
            }
        }
        if (PaletteScriptMatches (script, folder, 2)) {
            ++allStatuses;
            renamed += PaletteIsRenamed (script) ? 1 : 0;
            withShortcut += TapirPalette::Instance ().FindShortcutSlot (script.fileLocation) >= 0 ? 1 : 0;
        }
    };
    for (const PaletteNode& node : paletteNodes) {
        if (node.isFolder) {
            paletteFilterFolderNames.push_back (node.key);
            folderCounts.push_back (0);
            for (const GS::UniString& child : node.children) {
                const LocalScript* script = FindVisibleLocalScript (child);
                if (script != nullptr) {
                    visit (*script, node.key);
                }
            }
        } else {
            const LocalScript* script = FindVisibleLocalScript (node.key);
            if (script != nullptr) {
                visit (*script, GS::EmptyUniString);
            }
        }
    }
    // A folder chosen that is gone is no longer chosen
    paletteFilterFolders.erase (std::remove_if (paletteFilterFolders.begin (), paletteFilterFolders.end (), [&] (const GS::UniString& name) {
        return std::find (paletteFilterFolderNames.begin (), paletteFilterFolderNames.end (), name) == paletteFilterFolderNames.end ();
    }), paletteFilterFolders.end ());
    filters.push_back (Filter { PaletteFilterAllFolders, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_FOLDERS), allFolders, false });
    for (size_t i = 0; i < paletteFilterFolderNames.size (); ++i) {
        const bool chosen = std::find (paletteFilterFolders.begin (), paletteFilterFolders.end (), paletteFilterFolderNames[i]) != paletteFilterFolders.end ();
        filters.push_back (Filter { PaletteFilterFolderFirst + static_cast<DGUserData> (i), GS::UniString ("    ") + paletteFilterFolderNames[i], folderCounts[i], chosen });
    }
    filters.push_back (Filter { FilterSpacer, GS::EmptyUniString, 0, false });
    // The categories its scripts have, as on the other pages
    filters.push_back (Filter { PaletteFilterAllCategories, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES), allCategories, false });
    for (short category = 0; category <= CategoryCount; ++category) {
        const bool chosen = std::find (paletteFilterCategories.begin (), paletteFilterCategories.end (), category) != paletteFilterCategories.end ();
        if (categoryUsed[category] || chosen) {
            const GS::UniString name = category == CategoryCount ? ManagerText (ID_SCRIPT_MANAGER_STRINGS_NO_CATEGORY) : ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES + 1 + category);
            filters.push_back (Filter { PaletteFilterCategoryFirst + category, GS::UniString ("    ") + name, categoryCounts[category], chosen });
        }
    }
    filters.push_back (Filter { FilterSpacer, GS::EmptyUniString, 0, false });
    filters.push_back (Filter { PaletteFilterAllStatuses, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_STATUSES), allStatuses, false });
    filters.push_back (Filter { PaletteFilterRenamed, GS::UniString ("    ") + ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_RENAMED), renamed, paletteFilterRenamed });
    filters.push_back (Filter { PaletteFilterShortcut, GS::UniString ("    ") + ManagerText (ID_SCRIPT_MANAGER_STRINGS_FILTER_WITH_SHORTCUT), withShortcut, paletteFilterShortcut });

    isFillingCategories = true;
    categoryList.DisableDraw ();
    if (categoryList.GetItemCount () > 0) {
        categoryList.DeleteItem (DG::ListBox::AllItems);
    }
    shownFilters.clear ();
    for (const Filter& filter : filters) {
        categoryList.AppendItem ();
        const short item = categoryList.GetItemCount ();
        shownFilters.push_back (filter.code);
        categoryList.SetItemValue (item, filter.code);
        const bool isHead = filter.code == PaletteFilterAllFolders || filter.code == PaletteFilterAllCategories || filter.code == PaletteFilterAllStatuses;
        if (isHead) {
            categoryList.SetItemFontStyle (item, DG::Font::Bold);
        }
        categoryList.SetTabItemText (item, CategoryNameTab, filter.text);
        categoryList.SetTabItemText (item, CategoryCountTab, filter.code == FilterSpacer ? GS::EmptyUniString : GS::UniString::Printf ("%d", filter.count));
        if (filter.code == FilterSpacer || (!isHead && filter.count == 0 && !filter.selected)) {
            categoryList.DisableItem (item);
        }
        if (filter.selected) {
            categoryList.SelectItem (item);
        }
    }
    categoryList.EnableDraw ();
    categoryList.Redraw ();
    isFillingCategories = false;
    RefreshFiltersToggle ();
}

// A click on an All row clears its group; otherwise the rows the list selects are the filters
void ScriptManager::PaletteFilterSelectionChanged ()
{
    const short clickItem = filterClickItem;
    const bool clickCommand = filterClickCommand || filterClickShift;
    filterClickItem = 0;
    filterClickShift = false;
    filterClickCommand = false;
    const DGUserData clicked = clickItem >= 1 && clickItem <= categoryList.GetItemCount () ? categoryList.GetItemValue (clickItem) : 0;
    const int clickedGroup = clicked != 0 ? FilterRowGroup (clicked) : -1;
    const bool clickedFilter = clicked != 0 && clicked != PaletteFilterAllFolders && clicked != PaletteFilterAllCategories &&
        clicked != PaletteFilterAllStatuses && clicked != FilterSpacer;
    if (clickedFilter && !clickCommand && clickedGroup >= 0) {
        // A plain click chooses that filter in its group and keeps the other groups'
        if (clickedGroup == 0) {
            paletteFilterFolders.clear ();
            if (clicked >= PaletteFilterFolderFirst && static_cast<size_t> (clicked - PaletteFilterFolderFirst) < paletteFilterFolderNames.size ()) {
                paletteFilterFolders.push_back (paletteFilterFolderNames[static_cast<size_t> (clicked - PaletteFilterFolderFirst)]);
            }
        } else if (clickedGroup == 1) {
            paletteFilterCategories.assign (1, static_cast<short> (clicked - PaletteFilterCategoryFirst));
        } else {
            paletteFilterRenamed = clicked == PaletteFilterRenamed;
            paletteFilterShortcut = clicked == PaletteFilterShortcut;
        }
    } else if (clicked == PaletteFilterAllFolders) {
        paletteFilterFolders.clear ();
    } else if (clicked == PaletteFilterAllCategories) {
        paletteFilterCategories.clear ();
    } else if (clicked == PaletteFilterAllStatuses) {
        paletteFilterRenamed = false;
        paletteFilterShortcut = false;
    } else {
        paletteFilterFolders.clear ();
        paletteFilterCategories.clear ();
        paletteFilterRenamed = false;
        paletteFilterShortcut = false;
        for (short item : categoryList.GetSelectedItems ()) {
            const DGUserData code = categoryList.GetItemValue (item);
            if (code >= PaletteFilterFolderFirst && static_cast<size_t> (code - PaletteFilterFolderFirst) < paletteFilterFolderNames.size ()) {
                paletteFilterFolders.push_back (paletteFilterFolderNames[static_cast<size_t> (code - PaletteFilterFolderFirst)]);
            } else if (code >= PaletteFilterCategoryFirst && code <= PaletteFilterCategoryFirst + CategoryCount) {
                paletteFilterCategories.push_back (static_cast<short> (code - PaletteFilterCategoryFirst));
            } else if (code == PaletteFilterRenamed) {
                paletteFilterRenamed = true;
            } else if (code == PaletteFilterShortcut) {
                paletteFilterShortcut = true;
            }
        }
    }
    RefreshPaletteFilterList ();
    RefreshPaletteList (false, false, GS::EmptyUniString);
}

void ScriptManager::RefreshPaletteList (bool selectByKey, bool selectedIsFolder, const GS::UniString& selectedKey)
{
    bool wantFolder = selectedIsFolder;
    GS::UniString wantKey = selectedKey;
    if (!selectByKey) {
        const short row = paletteList.GetSelectedItem ();
        // The rows may be of nodes read before: only a row that still fits them names the selection.
        if (row >= 1 && static_cast<size_t> (row) <= paletteRows.size () && paletteRows[row - 1].node < paletteNodes.size ()) {
            const PaletteRow& selected = paletteRows[row - 1];
            const PaletteNode& node = paletteNodes[selected.node];
            if (selected.child < 0 || static_cast<size_t> (selected.child) < node.children.size ()) {
                wantFolder = selected.child < 0 && node.isFolder;
                wantKey = selected.child < 0 ? node.key : node.children[selected.child];
            }
        }
    }

    if (isEditingInline) {
        EndPaletteInlineRename (false);
    }
    isFillingPalette = true;
    paletteList.DisableDraw ();
    paletteList.DeleteItem (DG::ListBox::AllItems);
    paletteRows.clear ();
    paletteRowsOut.clear ();
    paletteSourceHidden = false;   // the rows are new
    paletteCategoryHidden = false;
    paletteSourceValues.clear ();
    paletteCategoryValues.clear ();
    short rowToSelect = 0;
    const auto appendRow = [&] (const GS::UniString& text, bool bold, size_t node, Int32 child, bool isFolder, const GS::UniString& key,
                                const LocalScript* script) {
        paletteList.AppendItem ();
        const short row = paletteList.GetItemCount ();
        if (paletteFiltering) {
            // With a search or a filter the rows stay in their order but do not move: a grey
            // handle, and no drag (ListBoxMouseMoved)
            paletteList.SetTabItemText (row, PaletteDragTab, GS::UniString ("\xE2\x86\x95", CC_UTF8));
            paletteList.SetTabItemColor (row, PaletteDragTab, Gfx::Color (0xB0, 0xB0, 0xB0));
        } else {
            paletteList.SetTabItemIcon (row, PaletteDragTab, DG::Icon (SysResModule, DG::ListBox::DragIcon));
        }
        paletteList.SetTabItemText (row, PaletteNameTab, text);
        if (script != nullptr) {
            // Its own name in grey when the palette shows another, and its shortcut's badge
            if (PaletteIsRenamed (*script)) {
                paletteList.SetTabItemText (row, PaletteSourceTab, PaletteRowName (*script));
                paletteList.SetTabItemColor (row, PaletteSourceTab, Gfx::Color (0x80, 0x80, 0x80));
            }
            const short slot = TapirPalette::Instance ().FindShortcutSlot (script->fileLocation);
            if (slot >= 0 && slot < 6) {
                // grey on a row the search or the filters leave out (MarkPaletteRowOut)
                const bool kept = !paletteFiltering || PaletteScriptMatches (*script, child >= 0 ? paletteNodes[node].key : GS::EmptyUniString, -1);
                const short badgeBase = kept ? ID_SCRIPTMANAGER_SHORTCUT_BADGE1_ICON : ID_SCRIPTMANAGER_SHORTCUT_BADGE_GREY1_ICON;
                paletteList.SetTabItemIcon (row, PaletteShortcutTab, DG::Icon (ACAPI_GetOwnResModule (), static_cast<short> (badgeBase + slot)));
            }
            const GS::UniString& category = script->info.category;
            const short order = category.IsEmpty () ? CategoryCount : CategoryOrder (category);
            paletteList.SetTabItemText (row, PaletteCategoryTab,
                order < CategoryCount ? ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALL_CATEGORIES + 1 + order) : category);
        }
        if (bold) {
            // A folder: a grey band, as the groups of Archicad's Property Manager (New folder is a button above the list)
            paletteList.SetItemFontStyle (row, DG::Font::Bold);
            for (short tab = PaletteDragTab; tab <= PalettePlusTab; ++tab) {
                paletteList.SetTabItemBackgroundColor (row, tab, PaletteFolderBandColor ());
            }
        }
        paletteRows.push_back ({ node, child });
        if (!wantKey.IsEmpty () && isFolder == wantFolder && key == wantKey) {
            rowToSelect = row;
        }
    };
    const GS::UniString star (" \xE2\x98\x85", CC_UTF8);
    // A search or a filter lists every row still (the arrangement stays whole, so dragging
    // keeps its meaning) but the scripts it leaves out in light grey italic, and a folder without one it keeps too; the
    // count above the list says how many it keeps
    paletteFiltering = !searchBox.GetText ().IsEmpty () || !paletteFilterFolders.empty () || !paletteFilterCategories.empty () ||
        paletteFilterRenamed || paletteFilterShortcut;
    int totalScripts = 0;
    int shownScripts = 0;
    int folderCount = 0;
    for (const PaletteNode& paletteNode : paletteNodes) {
        if (paletteNode.isFolder) {
            ++folderCount;
            for (const GS::UniString& child : paletteNode.children) {
                const LocalScript* script = FindVisibleLocalScript (child);
                if (script != nullptr) {
                    ++totalScripts;
                    shownScripts += PaletteScriptMatches (*script, paletteNode.key, -1) ? 1 : 0;
                }
            }
        } else {
            const LocalScript* script = FindVisibleLocalScript (paletteNode.key);
            if (script != nullptr) {
                ++totalScripts;
                shownScripts += PaletteScriptMatches (*script, GS::EmptyUniString, -1) ? 1 : 0;
            }
        }
    }
    if (paletteFiltering) {
        recapText.SetText (GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_RECAP_SHOWN), shownScripts, totalScripts));
    } else {
        recapText.SetText (GS::UniString::Printf (ManagerText (totalScripts == 1 ? ID_SCRIPT_MANAGER_STRINGS_RECAP_ONE : ID_SCRIPT_MANAGER_STRINGS_RECAP_MANY), totalScripts) + " " +
            GS::UniString::Printf (ManagerText (folderCount == 1 ? ID_SCRIPT_MANAGER_STRINGS_RECAP_ONE_FOLDER : ID_SCRIPT_MANAGER_STRINGS_RECAP_FOLDERS), folderCount));
    }
    for (size_t node = 0; node < paletteNodes.size (); ++node) {
        const PaletteNode& paletteNode = paletteNodes[node];
        if (paletteNode.isFolder) {
            // Its triangle in a column of its own, pointing right when folded, with the number of scripts it hides
            USize shown = 0;
            USize kept = 0;
            for (const GS::UniString& child : paletteNode.children) {
                const LocalScript* script = FindVisibleLocalScript (child);
                if (script != nullptr) {
                    ++shown;
                    kept += PaletteScriptMatches (*script, paletteNode.key, -1) ? 1 : 0;
                }
            }
            // With a search or a filter a folder without a result stays as it is, in light grey with its scripts: it is
            // not folded, which hid the scripts it leaves out instead of showing them in grey like the others
            const bool folded = collapsedPaletteFolders.find (paletteNode.key) != collapsedPaletteFolders.end ();
            appendRow (folded ? paletteNode.key + GS::UniString::Printf (" (%u)", (unsigned) shown) : paletteNode.key,
                true, node, -1, true, paletteNode.key, nullptr);
            if (paletteFiltering && kept == 0) {
                MarkPaletteRowOut (paletteList.GetItemCount ());
            }
            paletteList.SetTabItemText (paletteList.GetItemCount (), PaletteFoldTab,
                GS::UniString (folded ? "\xE2\x96\xB8" : "\xE2\x96\xBE", CC_UTF8));
            if (folded) {
                continue;
            }
            for (size_t child = 0; child < paletteNode.children.size (); ++child) {
                const LocalScript* script = FindVisibleLocalScript (paletteNode.children[child]);
                if (script != nullptr) {
                    // Under the folder's name, past its triangle
                    appendRow (PaletteShownName (*script) + (script->isFavourite ? star : GS::UniString ()),
                        false, node, static_cast<Int32> (child), false, paletteNode.children[child], script);
                    if (paletteFiltering && !PaletteScriptMatches (*script, paletteNode.key, -1)) {
                        MarkPaletteRowOut (paletteList.GetItemCount ());
                    }
                }
            }
        } else {
            const LocalScript* script = FindVisibleLocalScript (paletteNode.key);
            if (script != nullptr) {
                appendRow (PaletteShownName (*script) + (script->isFavourite ? star : GS::UniString ()), false, node, -1, false, paletteNode.key, script);
                if (paletteFiltering && !PaletteScriptMatches (*script, GS::EmptyUniString, -1)) {
                    MarkPaletteRowOut (paletteList.GetItemCount ());
                }
            }
        }
    }
    // With a search or a filter the selection stays on a result: the script selected if the
    // filter keeps it, else the first script it keeps, else nothing; the list scrolls to the first result
    short firstResult = 0;
    if (paletteFiltering) {
        for (short row = 1; row <= paletteList.GetItemCount () && static_cast<size_t> (row) <= paletteRows.size (); ++row) {
            const PaletteRow& paletteRow = paletteRows[static_cast<size_t> (row - 1)];
            const bool isScript = paletteRow.child >= 0 || !paletteNodes[paletteRow.node].isFolder;
            if (isScript && !IsPaletteRowOut (row)) {
                firstResult = row;
                break;
            }
        }
        if (rowToSelect == 0 || IsPaletteRowOut (rowToSelect)) {
            rowToSelect = firstResult;
        }
    }
    if (rowToSelect > 0) {
        paletteList.SelectItem (rowToSelect);
    }
    if (firstResult > 0) {
        paletteList.SetScrollPosition (firstResult);
    }
    FitPaletteColumns ();
    paletteList.EnableDraw ();
    paletteList.Invalidate ();
    isFillingPalette = false;
    RefreshPaletteButtons ();
}

void ScriptManager::RefreshPaletteButtons ()
{
    if (pendingPaletteRefresh) {   // the rows do not match the nodes until the list is made again
        return;
    }
    const short row = paletteList.GetSelectedItem ();
    bool selectionHasFolder = false;
    const size_t selectedCount = GetSelectedPaletteRows (&selectionHasFolder).size ();
    const bool hasRow = selectedCount >= 1 && row >= 1 && static_cast<size_t> (row) <= paletteRows.size ();
    const bool isFolder = selectedCount == 1 && hasRow && paletteRows[row - 1].child < 0 && paletteNodes[paletteRows[row - 1].node].isFolder;
    const bool isScript = hasRow && !selectionHasFolder;   // one or several scripts
    paletteUpButton.SetStatus (hasRow);
    paletteDownButton.SetStatus (hasRow);
    paletteRenameButton.SetStatus (isFolder);
    paletteDeleteFolderButton.SetStatus (isFolder);
    if (isFolder) {
        paletteFolderEdit.SetText (paletteNodes[paletteRows[row - 1].node].key);
    }

    isFillingPalette = true;
    while (paletteMovePopUp.GetItemCount () > 0) {
        paletteMovePopUp.DeleteItem (DG::PopUp::BottomItem);
    }
    paletteMovePopUp.AppendItem ();
    paletteMovePopUp.SetItemText (1, ManagerText (ID_SCRIPT_MANAGER_STRINGS_MOVE_TO_FOLDER));
    for (const PaletteNode& node : paletteNodes) {
        if (node.isFolder) {
            paletteMovePopUp.AppendItem ();
            paletteMovePopUp.SetItemText (paletteMovePopUp.GetItemCount (), node.key);
        }
    }
    paletteMovePopUp.SelectItem (1);
    paletteMovePopUp.SetStatus (isScript);
    isFillingPalette = false;
    if (isOnPaletteTab) {
        RefreshDetails ();   // the selected script's details, on the right, as on Installed
    }
}

// Up and down among the rows the list shows. A script goes into the folder it meets (at its end going up, at its start
// going down) and out of its folder past the folder's first or last script; a folder moves past the item next to it.
void ScriptManager::MovePaletteSelection (bool up)
{
    const short row = paletteList.GetSelectedItem ();
    if (row < 1 || static_cast<size_t> (row) > paletteRows.size ()) {
        return;
    }
    const PaletteRow selected = paletteRows[row - 1];
    const bool isFolder = selected.child < 0 && paletteNodes[selected.node].isFolder;
    const GS::UniString key = selected.child < 0 ? paletteNodes[selected.node].key : paletteNodes[selected.node].children[selected.child];
    const auto isShownNode = [&] (size_t node) { return paletteNodes[node].isFolder || FindVisibleLocalScript (paletteNodes[node].key) != nullptr; };

    if (selected.child >= 0) {
        std::vector<GS::UniString>& children = paletteNodes[selected.node].children;
        Int32 neighbour = -1;
        if (up) {
            for (Int32 j = selected.child - 1; j >= 0; --j) {
                if (FindVisibleLocalScript (children[j]) != nullptr) {
                    neighbour = j;
                    break;
                }
            }
        } else {
            for (Int32 j = selected.child + 1; j < static_cast<Int32> (children.size ()); ++j) {
                if (FindVisibleLocalScript (children[j]) != nullptr) {
                    neighbour = j;
                    break;
                }
            }
        }
        if (neighbour >= 0) {
            children.erase (children.begin () + selected.child);
            children.insert (children.begin () + neighbour, key);
        } else {
            // Out of the folder, just above or below it
            children.erase (children.begin () + selected.child);
            PaletteNode script;
            script.key = key;
            paletteNodes.insert (paletteNodes.begin () + (up ? selected.node : selected.node + 1), script);
        }
    } else {
        Int32 neighbour = -1;
        if (up) {
            for (Int32 m = static_cast<Int32> (selected.node) - 1; m >= 0; --m) {
                if (isShownNode (m)) {
                    neighbour = m;
                    break;
                }
            }
        } else {
            for (Int32 m = static_cast<Int32> (selected.node) + 1; m < static_cast<Int32> (paletteNodes.size ()); ++m) {
                if (isShownNode (m)) {
                    neighbour = m;
                    break;
                }
            }
        }
        if (neighbour < 0) {
            return;
        }
        if (!isFolder && paletteNodes[neighbour].isFolder) {
            // Into the folder it meets
            std::vector<GS::UniString>& children = paletteNodes[neighbour].children;
            if (up) {
                children.push_back (key);
            } else {
                children.insert (children.begin (), key);
            }
            paletteNodes.erase (paletteNodes.begin () + selected.node);
        } else {
            const PaletteNode node = paletteNodes[selected.node];
            paletteNodes.erase (paletteNodes.begin () + selected.node);
            paletteNodes.insert (paletteNodes.begin () + neighbour, node);
        }
    }
    SavePaletteArrangement ();
    RefreshPaletteList (true, isFolder, key);
}

// The selected rows, from the first; hasFolder says whether one of them is a folder.
std::vector<short> ScriptManager::GetSelectedPaletteRows (bool* hasFolder, const GS::Array<short>* from)
{
    std::vector<short> rows;
    *hasFolder = false;
    // Not a conditional expression: before Archicad 29 GS::Array cannot be copied from the const temporary it makes
    GS::Array<short> selected;
    if (from != nullptr) {
        selected = *from;
    } else {
        selected = paletteList.GetSelectedItems ();
    }
    for (short row : selected) {
        if (row < 1 || static_cast<size_t> (row) > paletteRows.size ()) {
            continue;
        }
        const PaletteRow& paletteRow = paletteRows[row - 1];
        if (paletteRow.node >= paletteNodes.size ()) {
            continue;
        }
        if (paletteRow.child < 0 && paletteNodes[paletteRow.node].isFolder) {
            *hasFolder = true;
        }
        rows.push_back (row);
    }
    std::sort (rows.begin (), rows.end ());
    return rows;
}

// Move to: every selected script into the folder (at its end), or to the end of the top level; not with a folder selected.
void ScriptManager::MovePaletteSelectionTo (Int32 folderNode)
{
    bool hasFolder = false;
    const std::vector<short> selectedRows = GetSelectedPaletteRows (&hasFolder);
    if (selectedRows.empty () || hasFolder) {
        return;
    }
    const GS::UniString targetKey = folderNode >= 0 ? paletteNodes[folderNode].key : GS::UniString ();
    std::vector<GS::UniString> keys;
    for (short row : selectedRows) {
        const PaletteRow& paletteRow = paletteRows[row - 1];
        keys.push_back (paletteRow.child < 0 ? paletteNodes[paletteRow.node].key : paletteNodes[paletteRow.node].children[paletteRow.child]);
    }
    const auto isMoved = [&] (const GS::UniString& key) { return std::find (keys.begin (), keys.end (), key) != keys.end (); };
    std::vector<PaletteNode> nodes;
    for (PaletteNode& node : paletteNodes) {
        if (node.isFolder) {
            node.children.erase (std::remove_if (node.children.begin (), node.children.end (), isMoved), node.children.end ());
            nodes.push_back (node);
        } else if (!isMoved (node.key)) {
            nodes.push_back (node);
        }
    }
    bool placed = false;
    if (folderNode >= 0) {
        for (PaletteNode& node : nodes) {
            if (node.isFolder && node.key == targetKey) {
                node.children.insert (node.children.end (), keys.begin (), keys.end ());
                placed = true;
                break;
            }
        }
    }
    if (!placed) {
        for (const GS::UniString& key : keys) {
            PaletteNode script;
            script.key = key;
            nodes.push_back (script);
        }
    }
    paletteNodes = nodes;
    SavePaletteArrangement ();
    RefreshPaletteList (true, false, keys.front ());
}

bool ScriptManager::HandlePaletteButton (const DG::ButtonClickEvent& ev)
{
    if (pendingPaletteRefresh && isOnPaletteTab) {
        pendingPaletteRefresh = false;
        RefreshPaletteList (!pendingPaletteKey.IsEmpty (), pendingPaletteSelectFolder, pendingPaletteKey);
    }
    const short row = paletteList.GetSelectedItem ();
    const bool hasRow = row >= 1 && static_cast<size_t> (row) <= paletteRows.size ();
    const bool isFolder = hasRow && paletteRows[row - 1].child < 0 && paletteNodes[paletteRows[row - 1].node].isFolder;
    GS::UniString name = paletteFolderEdit.GetText ();
    name.Trim ();

    if (ev.GetSource () == &paletteUpButton || ev.GetSource () == &paletteDownButton) {
        MovePaletteSelection (ev.GetSource () == &paletteUpButton);
        return true;
    }
    if (ev.GetSource () == &paletteNewFolderButton) {
        // "New folder" (or "New folder 2", ...), after the item the selection is in, else at
        // the end; its name is edited in its row at once
        GS::UniString folderName = ManagerText (ID_SCRIPT_MANAGER_STRINGS_NEW_FOLDER);
        for (int i = 2; std::any_of (paletteNodes.begin (), paletteNodes.end (), [&] (const PaletteNode& node) { return node.isFolder && node.key == folderName; }); ++i) {
            folderName = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_NEW_FOLDER_N), i);
        }
        PaletteNode folder;
        folder.isFolder = true;
        folder.key = folderName;
        const size_t at = hasRow ? paletteRows[row - 1].node + 1 : paletteNodes.size ();
        paletteNodes.insert (paletteNodes.begin () + at, folder);
        SavePaletteArrangement ();
        RefreshPaletteFilterList ();
        RefreshPaletteList (true, true, folder.key);
        pendingInlineRename = true;
        return true;
    }
    if (ev.GetSource () == &paletteRenameButton) {
        if (isFolder && !name.IsEmpty ()) {
            paletteNodes[paletteRows[row - 1].node].key = name;
            SavePaletteArrangement ();
            RefreshPaletteList (true, true, name);
        }
        return true;
    }
    if (ev.GetSource () == &paletteDeleteFolderButton) {
        if (isFolder) {
            // Its scripts go back to the top level, where the folder was
            const size_t at = paletteRows[row - 1].node;
            const std::vector<GS::UniString> children = paletteNodes[at].children;
            paletteNodes.erase (paletteNodes.begin () + at);
            for (size_t i = 0; i < children.size (); ++i) {
                PaletteNode script;
                script.key = children[i];
                paletteNodes.insert (paletteNodes.begin () + at + i, script);
            }
            SavePaletteArrangement ();
            RefreshPaletteList (true, false, children.empty () ? GS::UniString () : children.front ());
        }
        return true;
    }
    if (ev.GetSource () == &paletteResetButton) {
        // Back to the palette's own sections, asked first; display names and shortcuts stay
        const short response = DGAlert (DG_WARNING, ManagerText (ID_SCRIPT_MANAGER_STRINGS_ALERT_TITLE),
            ManagerText (ID_SCRIPT_MANAGER_STRINGS_RESET_PALETTE_TITLE),
            ManagerText (ID_SCRIPT_MANAGER_STRINGS_RESET_PALETTE_DETAILS),
            ManagerText (ID_SCRIPT_MANAGER_STRINGS_RESET), ManagerText (ID_SCRIPT_MANAGER_STRINGS_CANCEL));
        if (response != DG_OK) {
            return true;
        }
        if (localActions.paletteState != nullptr) {
            localActions.paletteState ().SetArrangement (GS::Array<GS::UniString> ());
            if (localActions.arrangementChanged != nullptr) {
                isSavingPalette = true;
                localActions.arrangementChanged ();
                isSavingPalette = false;
            }
        }
        LoadPaletteArrangement ();
        RefreshPaletteFilterList ();
        RefreshPaletteList (false, false, GS::EmptyUniString);
        return true;
    }
    return false;
}

// The list moved the row itself (its handle, as in the Property Manager); the arrangement follows. A script belongs to
// the folder whose heading is above it (before the first heading: the top level). A folder takes its scripts along: it
// goes before the item it was dropped on, or after the folder whose script it was dropped among. Hidden scripts stay in
// their folder.
void ScriptManager::ListBoxMouseMoved (const DG::ListBoxMouseMoveEvent& ev, short* inArea)
{
    // Over the handle the list shows the drag cursor, and dragging there moves the row
    if (ev.GetSource () == &paletteList && ev.GetTabFieldIndex () == PaletteDragTab && !paletteFiltering) {
        *inArea = DG::ListBox::DragArea;
        if (!pendingPaletteRefresh) {
            paletteSelectionAtHandle = paletteList.GetSelectedItems ();   // a drag keeps only the dragged row selected
        }
    }
}

void ScriptManager::ListBoxItemDragged (const DG::ListBoxDragEvent& ev)
{
    if (ev.GetSource () != &paletteList) {
        return;
    }
    const short previous = ev.GetPreviousIndex ();
    const short next = ev.GetNewIndex ();
    if (previous < 1 || next < 1 || static_cast<size_t> (previous) > paletteRows.size () || static_cast<size_t> (next) > paletteRows.size () || previous == next) {
        pendingPaletteRefresh = true;
        pendingPaletteSelectFolder = false;
        pendingPaletteKey = GS::EmptyUniString;
        return;
    }
    std::vector<PaletteRow> rows = paletteRows;
    const PaletteRow moved = rows[previous - 1];
    rows.erase (rows.begin () + (previous - 1));
    rows.insert (rows.begin () + (next - 1), moved);

    // Several rows selected, the dragged one among them: nothing moves when a folder is among them; else the selected
    // scripts move together, side by side in their order, where the dragged one was dropped.
    bool selectionHasFolder = false;
    // The selection before the drag (DG keeps only the dragged row selected), when the dragged row was in it
    const bool useHandleSelection = paletteSelectionAtHandle.GetSize () > 1 && paletteSelectionAtHandle.Contains (previous);
    const std::vector<short> selectedRows = GetSelectedPaletteRows (&selectionHasFolder, useHandleSelection ? &paletteSelectionAtHandle : nullptr);
    paletteSelectionAtHandle.Clear ();
    if (selectedRows.size () > 1 && std::find (selectedRows.begin (), selectedRows.end (), previous) != selectedRows.end ()) {
        if (selectionHasFolder) {
            pendingPaletteRefresh = true;   // DG has moved the row: put it back
            pendingPaletteSelectFolder = false;
            pendingPaletteKey = GS::EmptyUniString;
            return;
        }
        // The rows in their old indices, DG's order, then the selected ones taken out and put back after the last
        // row before the drop that is not selected
        std::vector<size_t> order;
        for (size_t i = 0; i < paletteRows.size (); ++i) {
            if (i != static_cast<size_t> (previous - 1)) {
                order.push_back (i);
            }
        }
        order.insert (order.begin () + (next - 1), static_cast<size_t> (previous - 1));
        const auto isSelected = [&] (size_t index) {
            return std::find (selectedRows.begin (), selectedRows.end (), static_cast<short> (index + 1)) != selectedRows.end ();
        };
        Int32 anchor = -1;   // the old index of the row the block goes after
        for (size_t i = 0; i < static_cast<size_t> (next - 1); ++i) {
            if (!isSelected (order[i])) {
                anchor = static_cast<Int32> (order[i]);
            }
        }
        std::vector<size_t> newOrder;
        if (anchor < 0) {
            for (short row : selectedRows) {
                newOrder.push_back (static_cast<size_t> (row - 1));
            }
        }
        for (size_t index : order) {
            if (isSelected (index)) {
                continue;
            }
            newOrder.push_back (index);
            if (static_cast<Int32> (index) == anchor) {
                for (short row : selectedRows) {
                    newOrder.push_back (static_cast<size_t> (row - 1));
                }
            }
        }
        rows.clear ();
        for (size_t index : newOrder) {
            rows.push_back (paletteRows[index]);
        }
    }
    const bool movedIsFolder = moved.child < 0 && paletteNodes[moved.node].isFolder;
    const GS::UniString movedKey = moved.child < 0 ? paletteNodes[moved.node].key : paletteNodes[moved.node].children[moved.child];

    if (movedIsFolder) {
        // A folder lands only before or after another item of the top level, never among a folder's scripts (as in
        // Archicad's Property Manager): dropped among them, it goes before or after that folder, whichever is nearer.
        const size_t drop = static_cast<size_t> (next - 1);
        Int32 target = -1;
        for (size_t i = drop + 1; i < rows.size (); ++i) {
            if (rows[i].node != moved.node) {
                target = static_cast<Int32> (i);
                break;
            }
        }
        const PaletteNode folder = paletteNodes[moved.node];
        size_t insertBefore = paletteNodes.size ();   // the node index, before the folder is taken out
        if (target >= 0) {
            const PaletteRow& row = rows[target];
            if (row.child < 0) {
                insertBefore = row.node;   // before a folder or a script of the top level
            } else {
                // Among the scripts of folder row.node: the distance to its heading and to its last script
                size_t heading = 0;
                size_t last = 0;
                for (size_t i = 0; i < rows.size (); ++i) {
                    if (i == drop || rows[i].node != row.node) {
                        continue;
                    }
                    if (rows[i].child < 0) {
                        heading = i;
                    }
                    last = i;
                }
                insertBefore = drop - heading <= last - drop + 1 ? row.node : row.node + 1;
            }
        }
        paletteNodes.erase (paletteNodes.begin () + moved.node);
        if (insertBefore > moved.node) {
            --insertBefore;
        }
        paletteNodes.insert (paletteNodes.begin () + insertBefore, folder);
    } else {
        // Every row in its new order, grouped under the headings above them
        std::vector<PaletteNode> nodes;
        std::vector<size_t> newIndexOfFolder (paletteNodes.size (), static_cast<size_t> (-1));
        Int32 currentFolder = -1;
        for (const PaletteRow& row : rows) {
            const PaletteNode& node = paletteNodes[row.node];
            if (row.child < 0 && node.isFolder) {
                PaletteNode folder;
                folder.isFolder = true;
                folder.key = node.key;
                if (IsPaletteFolderCollapsed (node.key)) {
                    folder.children = node.children;   // folded: its scripts have no rows, they stay as they were, first
                }
                nodes.push_back (folder);
                currentFolder = static_cast<Int32> (nodes.size () - 1);
                newIndexOfFolder[row.node] = nodes.size () - 1;
                continue;
            }
            const GS::UniString key = row.child < 0 ? node.key : node.children[row.child];
            if (currentFolder < 0) {
                PaletteNode script;
                script.key = key;
                nodes.push_back (script);
            } else {
                nodes[currentFolder].children.push_back (key);
            }
        }
        // The hidden scripts: in their folder, at its end; those of the top level first
        std::vector<PaletteNode> hiddenTopLevel;
        for (size_t node = 0; node < paletteNodes.size (); ++node) {
            if (paletteNodes[node].isFolder) {
                if (IsPaletteFolderCollapsed (paletteNodes[node].key)) {
                    continue;   // its scripts, hidden ones too, were all kept above
                }
                for (const GS::UniString& child : paletteNodes[node].children) {
                    if (FindVisibleLocalScript (child) == nullptr && newIndexOfFolder[node] != static_cast<size_t> (-1)) {
                        nodes[newIndexOfFolder[node]].children.push_back (child);
                    }
                }
            } else if (FindVisibleLocalScript (paletteNodes[node].key) == nullptr) {
                hiddenTopLevel.push_back (paletteNodes[node]);
            }
        }
        nodes.insert (nodes.begin (), hiddenTopLevel.begin (), hiddenTopLevel.end ());
        paletteNodes = nodes;
    }
    // DG moves the dragged row itself once this returns: the list is made again when the panel is idle. Set first, as
    // saving refreshes the details, which must not read the rows against the new nodes.
    pendingPaletteRefresh = true;
    pendingPaletteSelectFolder = movedIsFolder;
    pendingPaletteKey = movedKey;
    SavePaletteArrangement ();
}

void ScriptManager::PanelIdle (const DG::PanelIdleEvent&)
{
    if (drawAgainWhenIdle && drawFreezeDepth == 0) {
        drawAgainWhenIdle = false;
        if (IsVisible ()) {
            RepaintWindowAgain (GetWindow ());
        }
    }
    if (refreshFeedbackShown && std::chrono::steady_clock::now () - refreshDoneAt > std::chrono::seconds (3)) {
        refreshFeedbackShown = false;
        railRefreshCell.SetText (ManagerText (ID_SCRIPT_MANAGER_STRINGS_REFRESH));
    }
    if (pendingInlineRename && !pendingPaletteRefresh) {
        pendingInlineRename = false;
        if (isOnPaletteTab) {
            StartPaletteInlineRename ();
        }
    }
    if (pendingPaletteRefresh) {
        pendingPaletteRefresh = false;
        if (isOnPaletteTab) {
            RefreshPaletteList (!pendingPaletteKey.IsEmpty (), pendingPaletteSelectFolder, pendingPaletteKey);
        }
    }
}

void ScriptManager::ListBoxDoubleClicked (const DG::ListBoxDoubleClickEvent& ev)
{
    if (ev.GetSource () == &paletteList && ev.GetTabFieldIndex () != PaletteFoldTab) {   // two clicks on a triangle only fold twice
        StartPaletteInlineRename ();
    }
}

// A click on a folder's triangle folds or unfolds it, the folder selected, as Archicad's Property Manager does.
void ScriptManager::TogglePaletteFolder (short row)
{
    if (pendingPaletteRefresh || isEditingInline || row < 1 || static_cast<size_t> (row) > paletteRows.size ()) {
        return;
    }
    const PaletteRow& paletteRow = paletteRows[row - 1];
    if (paletteRow.child >= 0 || paletteRow.node >= paletteNodes.size () || !paletteNodes[paletteRow.node].isFolder) {
        return;
    }
    const GS::UniString key = paletteNodes[paletteRow.node].key;
    if (IsPaletteFolderCollapsed (key)) {
        collapsedPaletteFolders.erase (key);
    } else {
        collapsedPaletteFolders.insert (key);
    }
    RefreshPaletteList (true, true, key);
}

// A folder's +: a new folder after it and its scripts, its name edited at once (as Archicad's Property Manager does).
void ScriptManager::AddPaletteFolderAfter (short row)
{
    if (pendingPaletteRefresh || row < 1 || static_cast<size_t> (row) > paletteRows.size ()) {
        return;
    }
    const PaletteRow& paletteRow = paletteRows[row - 1];
    if (paletteRow.child >= 0 || paletteRow.node >= paletteNodes.size () || !paletteNodes[paletteRow.node].isFolder) {
        return;
    }
    const auto nameIsTaken = [&] (const GS::UniString& name) {
        return std::any_of (paletteNodes.begin (), paletteNodes.end (), [&] (const PaletteNode& node) { return node.isFolder && node.key == name; });
    };
    GS::UniString name = ManagerText (ID_SCRIPT_MANAGER_STRINGS_NEW_FOLDER);
    for (int i = 2; nameIsTaken (name); ++i) {
        name = GS::UniString::Printf (ManagerText (ID_SCRIPT_MANAGER_STRINGS_NEW_FOLDER_N), i);
    }
    PaletteNode folder;
    folder.isFolder = true;
    folder.key = name;
    paletteNodes.insert (paletteNodes.begin () + paletteRow.node + 1, folder);
    SavePaletteArrangement ();
    RefreshPaletteList (true, true, name);
    pendingInlineRename = true;   // after the click is over, so the list does not take the focus back
}

// A double-click on a folder edits its name in its row; Enter or a click elsewhere keeps it, Escape cancels.
void ScriptManager::StartPaletteInlineRename ()
{
    const short row = paletteList.GetSelectedItem ();
    if (pendingPaletteRefresh || row < 1 || static_cast<size_t> (row) > paletteRows.size ()) {
        return;
    }
    const PaletteRow& paletteRow = paletteRows[row - 1];
    if (paletteRow.node >= paletteNodes.size ()) {
        return;
    }
    const PaletteNode& node = paletteNodes[paletteRow.node];
    const bool isFolder = paletteRow.child < 0 && node.isFolder;
    GS::UniString text;
    if (isFolder) {
        text = node.key;
        inlineScriptKey.Clear ();
    } else {
        // A script's name in the palette, its own or the one it was given
        inlineScriptKey = paletteRow.child < 0 ? node.key : node.children[paletteRow.child];
        const LocalScript* script = FindVisibleLocalScript (inlineScriptKey);
        if (script == nullptr) {
            inlineScriptKey.Clear ();
            return;
        }
        text = PaletteShownName (*script);
    }
    inlineFolderNode = paletteRow.node;
    isEditingInline = true;
    paletteInlineEdit.SetText (text);
    // Over the folder's or the script's name, in its row: its place below the first row's (GetItemRect's origin is not the list's)
    const DG::Rect listRect = paletteList.GetRect ();
    DG::Rect rowRect;
    DG::Rect firstRect;
    paletteList.GetItemRect (row, &rowRect);
    paletteList.GetItemRect (1, &firstRect);
    const short nameLeft = static_cast<short> (listRect.GetLeft () + PaletteNameLeft - 2);
    const short nameRight = static_cast<short> (listRect.GetLeft () + paletteList.GetTabFieldBeginPosition (PaletteSourceTab));
    PlaceItem (paletteInlineEdit, nameLeft, static_cast<short> (listRect.GetTop () + 1 + PaletteHeaderHeight + rowRect.GetTop () - firstRect.GetTop ()),
        static_cast<short> (nameRight - nameLeft), static_cast<short> (rowRect.GetHeight () + 2));
    paletteInlineEdit.Show ();
    BringDialogItemToFront (GetId (), paletteInlineEdit.GetId ());   // above the list, so a click in it places the caret
    paletteInlineEdit.SetFocus ();
    paletteInlineEdit.SetSelection (DG::CharRange (0, static_cast<Int32> (paletteInlineEdit.GetText ().GetLength ())));   // all of it (SelectAll is AC26+)
    inlineReturnKey = RegisterHotKey (DG::Key::Return);
    inlineEnterKey = RegisterHotKey (DG::Key::Enter);
    inlineEscapeKey = RegisterHotKey (DG::Key::Escape);
}

void ScriptManager::EndPaletteInlineRename (bool apply)
{
    if (!isEditingInline) {
        return;
    }
    isEditingInline = false;
    UnregisterHotKey (inlineReturnKey);
    UnregisterHotKey (inlineEnterKey);
    UnregisterHotKey (inlineEscapeKey);
    paletteInlineEdit.Hide ();
    GS::UniString name = paletteInlineEdit.GetText ();
    name.Trim ();
    if (!inlineScriptKey.IsEmpty ()) {
        // A script: the name the palette shows for it; emptied, or its own name again, it has none of its own
        const GS::UniString key = inlineScriptKey;
        inlineScriptKey.Clear ();
        const LocalScript* script = FindVisibleLocalScript (key);
        if (apply && script != nullptr && name != PaletteShownName (*script) && localActions.setDisplayName != nullptr) {
            localActions.setDisplayName (key, name == PaletteRowName (*script) ? GS::EmptyUniString : name);   // lists again
        }
        RefreshPaletteList (true, false, key);
        paletteList.SetFocus ();
        return;
    }
    if (!name.IsEmpty () && inlineFolderNode < paletteNodes.size ()) {
        name = UniquePaletteFolderName (name, inlineFolderNode);   // the name of another folder gets a number
    }
    if (apply && !name.IsEmpty () && inlineFolderNode < paletteNodes.size () && paletteNodes[inlineFolderNode].isFolder &&
        name != paletteNodes[inlineFolderNode].key) {
        if (collapsedPaletteFolders.erase (paletteNodes[inlineFolderNode].key) > 0) {
            collapsedPaletteFolders.insert (name);   // a folded folder stays folded under its new name
        }
        paletteNodes[inlineFolderNode].key = name;
        SavePaletteArrangement ();
    }
    RefreshPaletteList (true, true, inlineFolderNode < paletteNodes.size () ? paletteNodes[inlineFolderNode].key : GS::EmptyUniString);
    paletteList.SetFocus ();
}

void ScriptManager::PanelHotkeyPressed (const DG::PanelHotKeyEvent& ev, bool* processed)
{
    if (!isEditingInline) {
        return;
    }
    const short key = ev.GetKeyId ();
    if (key == inlineReturnKey || key == inlineEnterKey || key == inlineEscapeKey) {
        EndPaletteInlineRename (key != inlineEscapeKey);
        *processed = true;
    }
}

// Display name, shortened by the cross after it when the script has a name of its own: the cross gives it its own name
// back (as emptying the field does)
void ScriptManager::PlacePaletteName (short x, short y, short width)
{
    paletteNameX = x;
    paletteNameY = y;
    paletteNameWidth = width;
    const bool cross = paletteNameRenamed && paletteNameEdit.IsVisible ();
    paletteNameEdit.Invalidate ();
    PlaceItem (paletteNameEdit, x, y, static_cast<short> (cross ? width - 24 : width), 22);
    paletteNameEdit.Invalidate ();
    PlaceItem (*paletteNameClear, static_cast<short> (x + width - 22), y, 22, 22);
    paletteNameClear->SetVisibility (cross);
    paletteNameClear->Invalidate ();
}

// The details' Palette name, for the script it was filled for; emptied, or its own name
// again, the script has none of its own.
void ScriptManager::CommitPaletteNameField ()
{
    if (paletteNameKey.IsEmpty () || localActions.setDisplayName == nullptr) {
        return;
    }
    GS::UniString name = paletteNameEdit.GetText ();
    name.Trim ();
    const LocalScript* script = FindVisibleLocalScript (paletteNameKey);
    if (script == nullptr) {
        for (const LocalScript& local : localScripts) {   // a hidden script has a palette name too
            if (local.arrangementKey == paletteNameKey) {
                script = &local;
            }
        }
    }
    if (script == nullptr || name == PaletteShownName (*script)) {
        return;
    }
    localActions.setDisplayName (paletteNameKey, name.IsEmpty () || name == PaletteRowName (*script) ? GS::EmptyUniString : name);
}

void ScriptManager::ItemFocusLost (const DG::ItemFocusEvent& ev)
{
    if (ev.GetSource () == &paletteNameEdit) {
        CommitPaletteNameField ();
        return;
    }
    if (isEditingInline && ev.GetSource () == &paletteInlineEdit) {
        EndPaletteInlineRename (true);
    }
}