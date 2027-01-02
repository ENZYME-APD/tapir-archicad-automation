#pragma once

#include "RS.hpp"
#include "UniString.hpp"

#include <string>
#include <vector>

// The add-on's language (#4400). Its own texts and dialogs are English (RINT/AddOn.grc). Every other R<code> folder
// is compiled into a resource module of that language and packed into the 'FILE' resource ID_LANGUAGES_FILE
// (Tools/CompileResources.py, CompileLanguageModules). At startup the module of the chosen language is written out to
// Tapir's temporary folder and opened: the texts and dialogs come from it, and a text it lacks from the English ones.

// Opens the module of the language, an Archicad language code (FRA, GER, ...). English (INT, an empty code) or a
// language the add-on has no module of: no module, the add-on's own resources. Called once, from Initialize.
void InitAddOnLanguage (const GS::UniString& languageCode);

// Archicad's language code, as the API gives it (API_ServerApplicationInfo::language), e.g. "FRA".
GS::UniString GetArchicadLanguageCode ();

// The language whose module is open, e.g. "FRA"; empty for the add-on's own (English).
const GS::UniString& GetAddOnLanguageCode ();

// The resource module of the texts and dialogs: the language's module, else the add-on's own.
GSResModule GetLocalizedResModule ();

// A text of a 'STR#' resource from the language's module, else (no module, or no such text in it) the English one.
GS::UniString GetLocalizedString (GSResID resID, Int32 index);

// The languages the add-on has texts of: INT (English, its own) then the codes of the packed modules, e.g. FRA.
std::vector<GS::UniString> GetAvailableLanguageCodes ();

// A language's name in that language, for Tapir > Settings... (e.g. "Deutsch" for GER); the code itself when
// unknown.
GS::UniString GetLanguageName (const GS::UniString& languageCode);

// Archicad names the add-on's menu items from its own (English) resources. With a language module open, this renames
// the menu items whose text does not change afterwards (Tapir > About, Palette, Script Manager, Check for Updates,
// Update Automatically, Settings, Manage Shortcuts, Share, My Shared Scripts) after the module's 'STR#' of each,
// in the menu and, from Archicad 29, in Work Environment. The palette names the script shortcuts' items itself, and
// the update item when a newer version is found. Called from Initialize, after InitAddOnLanguage.
void ApplyLocalizedMenuTexts ();

// The name of the Python file type in the Open and Save dialogs ("Python Script" in the language). The dialogs take
// it in the system's character set and at most 31 bytes: a name that does not fit (e.g. Japanese on a French
// Windows) gives the English one.
std::string GetPythonFileTypeName ();

// Closes the module. Called from FreeData.
void FreeAddOnLanguage ();
