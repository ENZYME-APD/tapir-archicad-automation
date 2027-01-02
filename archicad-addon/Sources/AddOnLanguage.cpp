#include "AddOnLanguage.hpp"

#include "APIEnvir.h"
#include "ACAPinc.h"
#include "ResourceIds.hpp"
#include "BuiltInScriptsBundle.hpp"
#include "File.hpp"
#include "FileSystem.hpp"
#include "GSGuid.hpp"
#include "MigrationHelper.hpp"

// ACAPI::UI::Menu::MenuItem (Archicad 29 and later) names a menu item in Work Environment.
#if defined (ServerMainVers_2900) && __has_include ("ACAPI/UI/Menu/MenuItem.hpp")
#include "ACAPI/UI/Menu/MenuManager.hpp"
#include "ACAPI/UI/Menu/MenuItem.hpp"
#define TAPIR_HAS_MENU_ITEM_API
#endif

#include <string>
#include <vector>

static GSResModule languageModule = InvalidResModule;
static GS::UniString languageCode;

GS::UniString GetArchicadLanguageCode ()
{
    API_ServerApplicationInfo info;
    ACAPI_GetReleaseNumber (&info);
    return info.language;
}

// A file of the module is written under a temporary name of its folder and renamed into place once whole: a start cut
// off while writing, or a second Archicad starting at the same moment, never leaves a part of it under its name, which
// every later start of this version would trust (WriteLanguageModule skips a file that is there).
static bool WriteLanguageFile (const IO::Location& location, const std::vector<char>& bytes)
{
    IO::Location folder = location;
    folder.DeleteLastLocalName ();
    IO::fileSystem.CreateFolderTree (folder);
    IO::Name name;
    location.GetLastLocalName (&name);
    GS::Guid guid;
    guid.Generate ();
    IO::Location temporary = folder;
    temporary.AppendToLocal (IO::Name (name.ToString () + "." + guid.ToUniString () + ".tmp"));
    bool written = false;
    {
        IO::File file (temporary, IO::File::OnNotFound::Create);
        if (file.GetStatus () == NoError && file.Open (IO::File::WriteEmptyMode) == NoError) {
            written = bytes.empty () || file.WriteBin (bytes.data (), static_cast<USize> (bytes.size ())) == NoError;
            written = file.Close () == NoError && written;
        }
    }
    if (written && IO::fileSystem.Rename (temporary, name) == NoError) {
        return true;
    }
    IO::fileSystem.Delete (temporary);
    // Another Archicad starting at the same moment put the whole file there first
    bool exists = false;
    return IO::fileSystem.Contains (location, &exists) == NoError && exists;
}

// Writes the files of the language's module out of the pack, into <Tapir temporary folder>/Languages/<pack id>/<code>,
// once for each pack (a new add-on version has a new pack id), and returns the module's location: Tapir<code>.dll on
// Windows, Tapir<code>.bundle on macOS. False when the pack has no module of the language.
static bool ReadLanguagesPack (BuiltInScriptsBundle& pack)
{
    GSHandle packHandle = RSLoadResource ('FILE', ACAPI_GetOwnResModule (), ID_LANGUAGES_FILE);
    if (packHandle == nullptr) {
        return false;
    }
    const bool packRead = ReadBuiltInScriptsBundle (*packHandle, static_cast<std::size_t> (BMGetHandleSize (packHandle)), pack);
    BMKillHandle (&packHandle);
    return packRead;
}

static bool WriteLanguageModule (const GS::UniString& code, IO::Location& moduleLocation)
{
    BuiltInScriptsBundle pack;
    if (!ReadLanguagesPack (pack)) {
        return false;
    }
    const std::string prefix = std::string (code.ToCStr ().Get ()) + "/";
    IO::Location folder;
    IO::fileSystem.GetSpecialLocation (IO::FileSystem::TemporaryFolder, &folder);
    folder.AppendToLocal (IO::Name ("Tapir"));
    folder.AppendToLocal (IO::Name ("Languages"));
    folder.AppendToLocal (IO::Name (GS::UniString (pack.id.substr (0, 16).c_str ())));
    folder.AppendToLocal (IO::Name (code));
    bool any = false;
    for (const BundledFile& file : pack.files) {
        if (file.path.compare (0, prefix.size (), prefix) != 0) {
            continue;
        }
        any = true;
        IO::Location location = folder;
        location.AppendToLocal (IO::RelativeLocation (GS::UniString (file.path.substr (prefix.size ()).c_str (), CC_UTF8)));
        bool exists = false;
        if (IO::fileSystem.Contains (location, &exists) == NoError && exists) {
            continue;   // written by an earlier start of this version (the pack id names the folder)
        }
        if (!WriteLanguageFile (location, file.content)) {
            return false;
        }
    }
    if (!any) {
        return false;
    }
    moduleLocation = folder;
#if defined (WINDOWS)
    moduleLocation.AppendToLocal (IO::Name (GS::UniString ("Tapir") + code + ".dll"));
#else
    moduleLocation.AppendToLocal (IO::Name (GS::UniString ("Tapir") + code + ".bundle"));
#endif
    return true;
}

void InitAddOnLanguage (const GS::UniString& languageCodeAsGiven)
{
    // Archicad's codes and the pack's folders are upper case; config.json may say "fra" (Settings compares them so too)
    GS::UniString code = languageCodeAsGiven;
    code.Trim ();
    code.SetToUpperCase ();
    if (languageModule != InvalidResModule || code.IsEmpty () || code == "INT") {
        return;
    }
    IO::Location moduleLocation;
    if (!WriteLanguageModule (code, moduleLocation)) {
        return;   // no module of this language: English
    }
    GS::UniString path;
    moduleLocation.ToPath (&path);
#if defined (WINDOWS)
    languageModule = RSOpenResourceFile (path.ToUStr ().Get ());
#else
    languageModule = RSOpenResourceFile (path.ToCStr (0, MaxUSize, CC_UTF8).Get ());
#endif
    if (languageModule != InvalidResModule) {
        languageCode = code;
    }
}

const GS::UniString& GetAddOnLanguageCode ()
{
    return languageCode;
}

GSResModule GetLocalizedResModule ()
{
    return languageModule != InvalidResModule ? languageModule : ACAPI_GetOwnResModule ();
}

GS::UniString GetLocalizedString (GSResID resID, Int32 index)
{
    if (languageModule != InvalidResModule) {
        GS::UniString text;
        if (RSGetIndString (&text, resID, index, languageModule) && !text.IsEmpty ()) {
            return text;
        }
    }
    return RSGetIndString (resID, index, ACAPI_GetOwnResModule ());
}

std::string GetPythonFileTypeName ()
{
    static const char* const English = "Python Script";
    const GS::UniString name = GetLocalizedString (ID_SHARE_STRINGS, ID_SHARE_STRINGS_PYTHON_FILE_TYPE);
    if (name.IsEmpty ()) {
        return English;
    }
    const std::string bytes = name.ToCStr (CC_Default).Get ();
    if (bytes.empty () || bytes.size () > 31 || GS::UniString (bytes.c_str (), CC_Default) != name) {
        return English;
    }
    return bytes;
}

std::vector<GS::UniString> GetAvailableLanguageCodes ()
{
    std::vector<GS::UniString> codes { "INT" };
    BuiltInScriptsBundle pack;
    if (ReadLanguagesPack (pack)) {
        for (const BundledFile& file : pack.files) {
            const std::size_t slash = file.path.find ('/');
            if (slash == std::string::npos) {
                continue;
            }
            const GS::UniString code (file.path.substr (0, slash).c_str ());
            bool known = false;
            for (const GS::UniString& listed : codes) {
                known = known || listed == code;
            }
            if (!known) {
                codes.push_back (code);
            }
        }
    }
    return codes;
}

GS::UniString GetLanguageName (const GS::UniString& code)
{
    // Archicad's language codes, each language named in itself (UTF-8)
    static const struct { const char* code; const char* name; } names[] = {
        { "INT", "English" },
        { "FRA", "Fran\xC3\xA7" "ais" },
        { "GER", "Deutsch" },
        { "ITA", "Italiano" },
        { "SPA", "Espa\xC3\xB1" "ol" },
        { "POR", "Portugu\xC3\xAA" "s" },
        { "NED", "Nederlands" },
        { "POL", "Polski" },
        { "CZE", "\xC4\x8C" "e\xC5\xA1tina" },
        { "HUN", "Magyar" },
        { "RUS", "\xD0\xA0\xD1\x83\xD1\x81\xD1\x81\xD0\xBA\xD0\xB8\xD0\xB9" },
        { "JPN", "\xE6\x97\xA5\xE6\x9C\xAC\xE8\xAA\x9E" },
        { "CHI", "\xE4\xB8\xAD\xE6\x96\x87" },
        { "KOR", "\xED\x95\x9C\xEA\xB5\xAD\xEC\x96\xB4" },
    };
    for (const auto& entry : names) {
        if (code == entry.code) {
            return GS::UniString (entry.name, CC_UTF8);
        }
    }
    return code;
}

void ApplyLocalizedMenuTexts ()
{
    if (languageModule == InvalidResModule) {
        return;   // English: the resources' names, as Archicad registered them
    }
    static const struct { short menuResID; short itemIndex; } items[] = {
        { ID_ADDON_MENU, ID_ADDON_MENU_ABOUT },
        { ID_ADDON_MENU_FOR_PALETTE, ID_ADDON_MENU_PALETTE },
        { ID_ADDON_MENU_FOR_SCRIPT_MANAGER, ID_ADDON_MENU_SCRIPT_MANAGER },
        { ID_ADDON_MENU_FOR_UPDATE, ID_ADDON_MENU_UPDATE },
        { ID_ADDON_MENU_FOR_AUTO_UPDATE, ID_ADDON_MENU_AUTO_UPDATE },
        { ID_ADDON_MENU_FOR_SETTINGS, ID_ADDON_MENU_SETTINGS },
        { ID_ADDON_MENU_FOR_SHORTCUTS, ID_ADDON_MENU_MANAGE_SHORTCUTS },
        { ID_ADDON_MENU_FOR_SHARE, ID_ADDON_MENU_SHARE },
        { ID_ADDON_MENU_FOR_MY_SHARES, ID_ADDON_MENU_MY_SHARES },
    };
    for (const auto& item : items) {
        GS::UniString text;
        // The 'STR#' starts with the menu's name ("Tapir"): item N is its text N + 1
        if (!RSGetIndString (&text, item.menuResID, static_cast<Int32> (item.itemIndex + 1), languageModule) || text.IsEmpty ()) {
            continue;   // not translated: stays English
        }
        // The resource's text goes on with Archicad's menu codes (^E3^ES..., ^<icon>): the name is what comes before
        const UIndex codes = text.FindFirst ('^');
        if (codes != MaxUIndex) {
            text.SetLength (codes);
        }
        if (text.IsEmpty ()) {
            continue;
        }
        API_MenuItemRef itemRef = {};
        itemRef.menuResID = item.menuResID;
        itemRef.itemIndex = item.itemIndex;
        ACAPI_MenuItem_SetMenuItemText (&itemRef, nullptr, &text);
#if defined (TAPIR_HAS_MENU_ITEM_API)
        auto menuItem = ACAPI::UI::Menu::CreateMenuManager ().GetMenuItem (itemRef);
        if (menuItem.IsOk ()) {
            menuItem->SetWorkEnvironmentText (text);
        }
#endif
    }
}

void FreeAddOnLanguage ()
{
    if (languageModule != InvalidResModule) {
        RSCloseResourceFile (languageModule);
        languageModule = InvalidResModule;
        languageCode.Clear ();
    }
}
