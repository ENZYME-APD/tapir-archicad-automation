#include "SettingsDialog.hpp"

#include "AddOnLanguage.hpp"
#include "Config.hpp"
#include "OfficePolicy.hpp"
#include "OnlineCheckRules.hpp"
#include "ResourceIds.hpp"
#include "ScriptRunResults.hpp"
#include "ShareDialog.hpp"
#include "TapirPalette.hpp"
#include "JSON/Value.hpp"
#include "MigrationHelper.hpp"

#include "APIEnvir.h"
#include "ACAPinc.h"

#include "FileSystem.hpp"

#include <string>

namespace {

GS::UniString SettingsText (short index)
{
    return GetLocalizedString (ID_SETTINGS_STRINGS, index);
}

std::string Utf8Of (const GS::UniString& text)
{
    return std::string (text.ToCStr (CC_UTF8).Get ());
}

// The items of the Online checks pop-up, in their order (1-based).
const OnlineChecksSetting OnlineChecksItems[] = {
    OnlineChecksSetting::EveryStart,
    OnlineChecksSetting::Daily,
    OnlineChecksSetting::OnRequest
};
const short OnlineChecksItemTexts[] = {
    ID_SETTINGS_STRINGS_ONLINE_EVERY_START,
    ID_SETTINGS_STRINGS_ONLINE_DAILY,
    ID_SETTINGS_STRINGS_ONLINE_ON_REQUEST
};
constexpr short OnlineChecksItemCount = 3;

OnlineChecksSetting CurrentOnlineChecksSetting ()
{
    return ReadOnlineChecksSetting (Utf8Of (Config::Instance ().OnlineChecksValue ()));
}

GS::UniString Trimmed (const GS::UniString& text)
{
    GS::UniString trimmed = text;
    trimmed.Trim ();
    return trimmed;
}

// The Script Manager's texts of the sources, and its question for a text
GS::UniString ManagerString (short index)
{
    return GetLocalizedString (ID_SCRIPT_MANAGER_STRINGS, index);
}

void ShowSourceError (const GS::UniString& text)
{
    DGAlert (DG_ERROR, SettingsText (ID_SETTINGS_STRINGS_SAVE_FAILED_TITLE), text, "", SettingsText (ID_SETTINGS_STRINGS_OK));
}

void ShowSaveFailed ()
{
    DGAlert (DG_ERROR, SettingsText (ID_SETTINGS_STRINGS_SAVE_FAILED_TITLE),
        GS::UniString::Printf (SettingsText (ID_SETTINGS_STRINGS_SAVE_FAILED_TEXT),
            Config::GetConfigFileLocation ().ToDisplayText ().ToPrintf ()),
        "", SettingsText (ID_SETTINGS_STRINGS_OK));
}

}

bool ParseRepositoryAddress (const GS::UniString& address, GS::UniString& owner, GS::UniString& name, GS::UniString& folder);   // ScriptManager.cpp
bool AskForText (const GS::UniString& title, const GS::UniString& prompt, GS::UniString& text);   // ScriptManager.cpp
bool AskForName (const GS::UniString& title, const GS::UniString& prompt, const GS::UniString& initial, GS::UniString& name);   // ScriptManager.cpp
void OpenTapirWebpage (const GS::UniString& webpage);   // ScriptManager.cpp

namespace {
// The sources' list: the eye, the name, the location; the built-in scripts and the user's own
// scripts are its first two rows, then config.json's folders and repositories
constexpr short SourceEyeTab = 1;
constexpr short SourceNameTab = 2;
constexpr short SourceLocationTab = 3;
constexpr short SourceEyeWidth = 26;
constexpr short FixedSourceRows = 2;
}

SettingsDialog::SettingsDialog () :
    DG::ModalDialog (GetLocalizedResModule (), ID_SETTINGS_DIALOG, ACAPI_GetOwnResModule ()),
    okButton (GetReference (), ID_SETTINGS_DIALOG_OK_BUTTON),
    cancelButton (GetReference (), ID_SETTINGS_DIALOG_CANCEL_BUTTON),
    onlineChecksPopUp (GetReference (), ID_SETTINGS_DIALOG_ONLINE_POPUP),
    askUpdateAtStartCheckBox (GetReference (), ID_SETTINGS_DIALOG_ASK_UPDATE_START_CHECK),
    askUpdateCheckBox (GetReference (), ID_SETTINGS_DIALOG_ASK_UPDATE_CHECK),
    uvLocationEdit (GetReference (), ID_SETTINGS_DIALOG_UV_EDIT),
    uvBrowseButton (GetReference (), ID_SETTINGS_DIALOG_UV_BROWSE_BUTTON),
    pythonLocationEdit (GetReference (), ID_SETTINGS_DIALOG_PYTHON_EDIT),
    pythonBrowseButton (GetReference (), ID_SETTINGS_DIALOG_PYTHON_BROWSE_BUTTON),
    locationsHint (GetReference (), ID_SETTINGS_DIALOG_LOCATIONS_HINT),
    updateFoundLabel (GetReference (), ID_SETTINGS_DIALOG_UPDATE_FOUND_LABEL),
    sourcesLabel (GetReference (), ID_SETTINGS_DIALOG_SOURCES_LABEL),
    sourcesList (GetReference (), ID_SETTINGS_DIALOG_SOURCES_LIST),
    addFolderButton (GetReference (), ID_SETTINGS_DIALOG_ADD_FOLDER_BUTTON),
    addRepositoryButton (GetReference (), ID_SETTINGS_DIALOG_ADD_REPOSITORY_BUTTON),
    removeSourceButton (GetReference (), ID_SETTINGS_DIALOG_REMOVE_SOURCE_BUTTON),
    openScriptsFolderButton (GetReference (), ID_SETTINGS_DIALOG_OPEN_SCRIPTS_BUTTON),
    renameSourceButton (GetReference (), DG::Rect (0, 0, 90, 24)),
    builtInCheckBox (GetReference (), ID_SETTINGS_DIALOG_BUILT_IN_CHECK),
    updatesHeader (GetReference (), ID_SETTINGS_DIALOG_UPDATES_HEADER),
    advancedHeader (GetReference (), ID_SETTINGS_DIALOG_ADVANCED_HEADER),
    onlineChecksLabel (GetReference (), ID_SETTINGS_DIALOG_ONLINE_LABEL),
    uvLabel (GetReference (), ID_SETTINGS_DIALOG_UV_LABEL),
    pythonLabel (GetReference (), ID_SETTINGS_DIALOG_PYTHON_LABEL),
    sourcesSeparator (GetReference (), DG::Rect (10, 172, 730, 174)),
    updatesSeparator (GetReference (), DG::Rect (10, 318, 730, 320)),
    languageLabel (GetReference (), ID_SETTINGS_DIALOG_LANGUAGE_LABEL),
    languagePopUp (GetReference (), ID_SETTINGS_DIALOG_LANGUAGE_POPUP),
    languageHint (GetReference (), ID_SETTINGS_DIALOG_LANGUAGE_HINT)
{
    Attach (*this);
    SetMinClientSize (GetClientWidth (), GetClientHeight ());
    okButton.Attach (*this);
    cancelButton.Attach (*this);
    uvBrowseButton.Attach (*this);
    pythonBrowseButton.Attach (*this);
    onlineChecksPopUp.Attach (*this);
    sourcesList.Attach (*this);
    addFolderButton.Attach (*this);
    addRepositoryButton.Attach (*this);
    removeSourceButton.Attach (*this);
    openScriptsFolderButton.Attach (*this);
    renameSourceButton.Attach (*this);

    // What config.json holds now (Config::Instance reads it again when it was edited by hand since).
    const Config& config = Config::Instance ();
    const OnlineChecksSetting setting = CurrentOnlineChecksSetting ();
    for (short i = 0; i < OnlineChecksItemCount; ++i) {
        onlineChecksPopUp.AppendItem ();
        onlineChecksPopUp.SetItemText (DG::PopUp::BottomItem, SettingsText (OnlineChecksItemTexts[i]));
        if (OnlineChecksItems[i] == setting) {
            onlineChecksPopUp.SelectItem (static_cast<short> (i + 1));
        }
    }
    // The language: Automatic (no language key, or an empty one), then every language the add-on has texts of. A
    // code config.json names that this version has no texts of is listed too, so OK keeps it.
    languageCodes.push_back (GS::EmptyUniString);
    for (const GS::UniString& code : GetAvailableLanguageCodes ()) {
        languageCodes.push_back (code);
    }
    const GS::UniString configLanguage = config.Language ();
    bool configLanguageListed = configLanguage.IsEmpty ();
    for (const GS::UniString& code : languageCodes) {
        configLanguageListed = configLanguageListed || code.Compare (configLanguage, CaseInsensitive) == GS::UniString::Equal;
    }
    if (!configLanguageListed) {
        languageCodes.push_back (configLanguage);
    }
    for (std::size_t i = 0; i < languageCodes.size (); ++i) {
        languagePopUp.AppendItem ();
        languagePopUp.SetItemText (DG::PopUp::BottomItem, languageCodes[i].IsEmpty () ?
            SettingsText (ID_SETTINGS_STRINGS_LANGUAGE_AUTOMATIC) : GetLanguageName (languageCodes[i]));
        if (languageCodes[i].Compare (configLanguage, CaseInsensitive) == GS::UniString::Equal) {
            languagePopUp.SelectItem (static_cast<short> (i + 1));
        }
    }
    languageHint.SetTextColor (Gfx::Color (0x80, 0x80, 0x80));
    askUpdateAtStartCheckBox.SetState (config.AskUpdatingAddOnAtStart ());
    askUpdateCheckBox.SetState (config.AskUpdatingAddOnBeforeEachExecution ());
    EnableUpdateQuestions ();
    uvLocationEdit.SetText (config.uvLocation ());
    pythonLocationEdit.SetText (config.pythonLocation ());

    // The script sources: the folders, then the repositories, as config.json lists them
    for (const Config::LocalFolder& folder : config.LocalFolders ()) {
        Source source;
        source.isFolder = true;
        source.displayName = Trimmed (folder.displayName);
        source.savedDisplayName = source.displayName;
        source.path = folder.path;
        sources.push_back (source);
    }
    for (const Config::Repository& repository : config.Repositories ()) {
        Source source;
        source.isFolder = false;
        source.displayName = Trimmed (repository.displayName);
        source.savedDisplayName = source.displayName;
        source.owner = repository.repoOwner;
        source.name = repository.repoName;
        source.folder = repository.relativeLoc;
        if (IsBuiltInSource (source)) {
            hadBuiltIn = true;
            builtInSource = source;
            continue;
        }
        sources.push_back (source);
    }
    builtInCheckBox.SetState (hadBuiltIn);
    builtInCheckBox.Hide ();
    builtInName = savedBuiltInName = config.BuiltInScriptsDisplayName ();
    myScriptsName = savedMyScriptsName = config.MyScriptsDisplayName ();
    // Rename... left of the folder icon, as high as it
    {
        const DG::Rect folderRect = openScriptsFolderButton.GetRect ();
        const short renameWidth = 90;
        renameSourceButton.SetRect (DG::Rect (static_cast<short> (folderRect.GetLeft () - 8 - renameWidth), folderRect.GetTop (),
            static_cast<short> (folderRect.GetLeft () - 8), folderRect.GetBottom ()));
        renameSourceButton.SetText (SettingsText (ID_SETTINGS_STRINGS_RENAME));
        renameSourceButton.Show ();
    }
    sourcesList.SetHelpStyle (DG::ListBox::HSForItem);
    sourcesList.SetTabFieldCount (3);
    SetSourcesColumns ();
    sourcesList.SetHeaderSynchronState (true);
    sourcesList.SetHeaderItemText (SourceEyeTab, GS::EmptyUniString);
    sourcesList.SetHeaderItemText (SourceNameTab, SettingsText (ID_SETTINGS_STRINGS_SOURCE_NAME));
    sourcesList.SetHeaderItemText (SourceLocationTab, SettingsText (ID_SETTINGS_STRINGS_SOURCE_LOCATION));
    FillSourcesList ();
    if (sourcesList.GetItemCount () > 0) {
        sourcesList.SelectItem (1);   // A row selected, so the buttons say what they can do
    }
    // Open the folder is the details' folder icon; the hint under the fields in grey
    openScriptsFolderButton.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_FOLDER_ICON));
    openScriptsFolderButton.SetText (GS::EmptyUniString);
    locationsHint.SetTextColor (Gfx::Color (0x80, 0x80, 0x80));
    updateFoundLabel.SetTextColor (Gfx::Color (0x80, 0x80, 0x80));
    RefreshSourceButtons ();
    // Nothing to type by mistake at opening: the focus on the sources, not on uv location
    sourcesList.SetFocus ();
}

SettingsDialog::~SettingsDialog ()
{
    Detach (*this);
    okButton.Detach (*this);
    cancelButton.Detach (*this);
    uvBrowseButton.Detach (*this);
    pythonBrowseButton.Detach (*this);
    onlineChecksPopUp.Detach (*this);
    sourcesList.Detach (*this);
    addFolderButton.Detach (*this);
    addRepositoryButton.Detach (*this);
    removeSourceButton.Detach (*this);
    openScriptsFolderButton.Detach (*this);
    renameSourceButton.Detach (*this);
}

OnlineChecksSetting SettingsDialog::SelectedOnlineChecksSetting () const
{
    const short selected = onlineChecksPopUp.GetSelectedItem ();
    return (selected >= 1 && selected <= OnlineChecksItemCount) ?
        OnlineChecksItems[selected - 1] : CurrentOnlineChecksSetting ();
}

GS::UniString SettingsDialog::SelectedLanguage () const
{
    const short selected = languagePopUp.GetSelectedItem ();
    return (selected >= 1 && selected <= static_cast<short> (languageCodes.size ())) ?
        languageCodes[selected - 1] : Config::Instance ().Language ();
}

void SettingsDialog::EnableUpdateQuestions ()
{
    // With "Only when I ask" Tapir does not look for a new version by itself, so there is nothing to ask about. The
    // boxes keep their state, which is saved as it is.
    // An office policy's addOn.updates other than "offer" turns the start's lookup off whatever is chosen here, and
    // this window never turns it back on (#4398).
    const bool looksByItself = SelectedOnlineChecksSetting () != OnlineChecksSetting::OnRequest &&
        OfficePolicy::Current ().LooksForAddOnUpdateByItself ();
    askUpdateAtStartCheckBox.SetStatus (looksByItself);
    askUpdateCheckBox.SetStatus (looksByItself);
}

void SettingsDialog::PopUpChanged (const DG::PopUpChangeEvent& ev)
{
    if (ev.GetSource () == &onlineChecksPopUp) {
        EnableUpdateQuestions ();
    }
}

void SettingsDialog::Open ()
{
    SettingsDialog dialog;
    dialog.Invoke ();
    // New or removed sources: the palette, and with it the Script Manager, reads its scripts again, downloading an
    // added repository
    if (dialog.sourcesSaved && TapirPalette::HasInstance ()) {
        TapirPalette::Instance ().GetLocalScriptActions ().reload (dialog.repositoryAdded);
    }
}

void SettingsDialog::SetSourcesColumns ()
{
    const short listWidth = sourcesList.GetItemWidth ();
    const short nameWidth = static_cast<short> (listWidth / 4 < 120 ? 120 : listWidth / 4);
    sourcesList.SetTabFieldProperties (SourceEyeTab, 0, SourceEyeWidth, DG::ListBox::Center, DG::ListBox::NoTruncate, false);
    sourcesList.SetTabFieldProperties (SourceNameTab, SourceEyeWidth, static_cast<short> (SourceEyeWidth + nameWidth), DG::ListBox::Left, DG::ListBox::EndTruncate, false);
    sourcesList.SetTabFieldProperties (SourceLocationTab, static_cast<short> (SourceEyeWidth + nameWidth), listWidth, DG::ListBox::Left, DG::ListBox::MiddleTruncate, false);
}

void SettingsDialog::PanelResized (const DG::PanelResizeEvent& ev)
{
    const short dx = ev.GetHorizontalChange ();
    const short dy = ev.GetVerticalChange ();
    BeginMoveResizeItems ();
    // The sources' list takes the height; what is under it moves down
    sourcesList.Resize (dx, dy);
    addFolderButton.Move (0, dy);
    addRepositoryButton.Move (0, dy);
    removeSourceButton.Move (dx, dy);
    openScriptsFolderButton.Move (dx, dy);
    renameSourceButton.Move (dx, dy);
    DG::Item* const movedDown[] = { &updatesHeader, &advancedHeader, &onlineChecksLabel, &onlineChecksPopUp, &uvLabel, &pythonLabel,
        &languageLabel, &languagePopUp, &languageHint };
    for (DG::Item* item : movedDown) {
        item->Move (0, dy);
    }
    DG::Item* const widenedDown[] = { &sourcesSeparator, &updatesSeparator, &updateFoundLabel, &askUpdateAtStartCheckBox, &askUpdateCheckBox,
        &uvLocationEdit, &pythonLocationEdit, &locationsHint };
    for (DG::Item* item : widenedDown) {
        item->MoveAndResize (0, dy, dx, 0);   // one call: Move then Resize between BeginMoveResizeItems and its end keeps only the last
    }
    uvBrowseButton.Move (dx, dy);
    pythonBrowseButton.Move (dx, dy);
    okButton.Move (dx, dy);
    cancelButton.Move (dx, dy);
    EndMoveResizeItems ();
    SetSourcesColumns ();
    Redraw ();   // the whole window: moved items otherwise leave their old place drawn until the window is moved
}

// As the palette's IsBuiltInScriptsRepository: ENZYME-APD/tapir-archicad-automation, its builtin-scripts folder
bool SettingsDialog::IsBuiltInSource (const Source& source)
{
    if (source.isFolder) {
        return false;
    }
    GS::UniString folder = source.folder;
    while (folder.GetLength () > 0 && (folder[0] == '/' || folder[0] == '\\')) {
        folder.Delete (0);
    }
    while (folder.GetLength () > 0 && (folder[folder.GetLength () - 1] == '/' || folder[folder.GetLength () - 1] == '\\')) {
        folder.Delete (folder.GetLength () - 1);
    }
    return source.owner.Compare ("ENZYME-APD", CaseInsensitive) == GS::UniString::Equal &&
        source.name.Compare ("tapir-archicad-automation", CaseInsensitive) == GS::UniString::Equal &&
        folder.Compare ("builtin-scripts", CaseInsensitive) == GS::UniString::Equal;
}

// The check box into the sources: unchecked takes Tapir's entry out, checked puts it back as a new installation has it
void SettingsDialog::ApplyBuiltInCheckBox ()
{
    const bool show = builtInCheckBox.IsChecked ();
    if (hadBuiltIn && !show) {
        removedSources.push_back (builtInSource);
    } else if (!hadBuiltIn && show) {
        Source source;
        source.isFolder = false;
        source.owner = "ENZYME-APD";
        source.name = "tapir-archicad-automation";
        source.folder = "builtin-scripts";
        source.isNew = true;
        sources.push_back (source);
    }
    hadBuiltIn = show;   // once only
}

bool SettingsDialog::SameSource (const Source& a, const Source& b)
{
    if (a.isFolder != b.isFolder) {
        return false;
    }
    if (a.isFolder) {
        return IO::Location (a.path) == IO::Location (b.path);
    }
    return a.owner.Compare (b.owner, CaseInsensitive) == GS::UniString::Equal &&
        a.name.Compare (b.name, CaseInsensitive) == GS::UniString::Equal && a.folder == b.folder;
}

void SettingsDialog::FillSourcesList ()
{
    const short selected = sourcesList.GetSelectedItem ();
    sourcesList.DisableDraw ();
    sourcesList.DeleteItem (DG::ListBox::AllItems);
    // Tapir's built-in scripts, with the eye that shows or hides them, and
    // the user's own scripts, which are always listed (a fixed eye)
    const bool showBuiltIn = builtInCheckBox.IsChecked ();
    sourcesList.AppendItem ();
    sourcesList.SetTabItemIcon (1, SourceEyeTab, DG::Icon (ACAPI_GetOwnResModule (), showBuiltIn ? ID_SCRIPTMANAGER_EYE_ICON : ID_SCRIPTMANAGER_EYE_HIDDEN_ICON));
    sourcesList.SetTabItemText (1, SourceNameTab, RowName (1, true));
    sourcesList.SetTabItemText (1, SourceLocationTab, SettingsText (ID_SETTINGS_STRINGS_INCLUDED_WITH_TAPIR));
    if (!showBuiltIn) {
        sourcesList.SetTabItemColor (1, SourceNameTab, Gfx::Color (0x99, 0x99, 0x99));
        sourcesList.SetTabItemColor (1, SourceLocationTab, Gfx::Color (0x99, 0x99, 0x99));
    }
    sourcesList.AppendItem ();
    sourcesList.SetTabItemIcon (2, SourceEyeTab, DG::Icon (ACAPI_GetOwnResModule (), ID_SCRIPTMANAGER_EYE_ICON));
    sourcesList.SetTabItemText (2, SourceNameTab, RowName (2, true));
    sourcesList.SetTabItemText (2, SourceLocationTab, GS::UniString ("Documents/Tapir/custom-scripts"));
    for (size_t index = 0; index < sources.size (); ++index) {
        sourcesList.AppendItem ();
        const short row = sourcesList.GetItemCount ();
        sourcesList.SetTabItemText (row, SourceNameTab, RowName (row, true));
        sourcesList.SetTabItemText (row, SourceLocationTab, RowLocation (row));   // always the real place
    }
    if (selected >= 1 && selected <= sourcesList.GetItemCount ()) {
        sourcesList.SelectItem (selected);
    } else if (sourcesList.GetItemCount () > 0 && selected > sourcesList.GetItemCount ()) {
        sourcesList.SelectItem (sourcesList.GetItemCount ());
    }
    sourcesList.EnableDraw ();
    sourcesList.Redraw ();
    RefreshSourceButtons ();
}

// Remove only for config.json's sources, not the two first rows; the folder for every row but the built-in scripts'
void SettingsDialog::RefreshSourceButtons ()
{
    const short selected = sourcesList.GetSelectedItem ();
    removeSourceButton.SetStatus (selected > FixedSourceRows);
    // Office policy sources are not rows of this list (the policy names them), so every row can be renamed
    renameSourceButton.SetStatus (selected >= 1 && selected <= sourcesList.GetItemCount ());
    openScriptsFolderButton.SetStatus (TapirPalette::HasInstance () && selected >= 2);
}

void SettingsDialog::ListBoxSelectionChanged (const DG::ListBoxSelectionEvent& ev)
{
    if (ev.GetSource () == &sourcesList) {
        RefreshSourceButtons ();
    }
}

void SettingsDialog::ListBoxClicked (const DG::ListBoxClickEvent& ev)
{
    if (ev.GetSource () == &sourcesList && ev.GetListItem () == 1 && ev.GetTabFieldIndex () == SourceEyeTab) {
        builtInCheckBox.SetState (!builtInCheckBox.IsChecked ());   // applied on OK (ApplyBuiltInCheckBox)
        FillSourcesList ();
    }
}

GS::UniString SettingsDialog::Source::DefaultName () const
{
    if (!isFolder) {
        return owner + "/" + name;   // as the palette names a repository without displayName
    }
    IO::Name folderName;
    return IO::Location (path).GetLastLocalName (&folderName) == NoError ? folderName.ToString () : path;
}

// The name of a row: the one given with Rename..., else its default. The two first rows show
// "Built-in scripts" in this window by default, and "Built-in" in the palette and the Script Manager.
GS::UniString SettingsDialog::RowName (short row, bool forSettings) const
{
    if (row == 1) {
        return !builtInName.IsEmpty () ? builtInName : forSettings ? SettingsText (ID_SETTINGS_STRINGS_BUILT_IN_SCRIPTS) : LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_BUILT_IN);
    }
    if (row == 2) {
        return !myScriptsName.IsEmpty () ? myScriptsName : LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_MY_SCRIPTS);
    }
    const size_t index = static_cast<size_t> (row - FixedSourceRows - 1);
    if (row <= FixedSourceRows || index >= sources.size ()) {
        return GS::EmptyUniString;
    }
    return sources[index].displayName.IsEmpty () ? sources[index].DefaultName () : sources[index].displayName;
}

GS::UniString SettingsDialog::RowLocation (short row) const
{
    if (row == 1) {
        return SettingsText (ID_SETTINGS_STRINGS_INCLUDED_WITH_TAPIR);
    }
    if (row == 2) {
        return GS::UniString ("Documents/Tapir/custom-scripts");
    }
    const size_t index = static_cast<size_t> (row - FixedSourceRows - 1);
    if (row <= FixedSourceRows || index >= sources.size ()) {
        return GS::EmptyUniString;
    }
    const Source& source = sources[index];
    if (source.isFolder) {
        return source.path;
    }
    GS::UniString location = "github.com/" + source.owner + "/" + source.name;
    if (!source.folder.IsEmpty ()) {
        location += " (" + source.folder + ")";
    }
    return location;
}

// Rename... (or a double click): the name the source is shown with everywhere, nothing else.
// Trimmed; empty gives the default name back; a name another source has (also Marketplace's) is refused. Written on OK.
void SettingsDialog::RenameSelectedSource ()
{
    const short row = sourcesList.GetSelectedItem ();
    if (row < 1 || row > sourcesList.GetItemCount ()) {
        return;
    }
    GS::UniString name;
    if (!AskForName (SettingsText (ID_SETTINGS_STRINGS_RENAME_TITLE), SettingsText (ID_SETTINGS_STRINGS_RENAME_PROMPT),
                     RowName (row, true), name)) {
        return;   // Cancel, or Esc
    }
    // The same name as another source, as the palette and the Script Manager would show both
    if (!name.IsEmpty ()) {
        const auto same = [&name] (const GS::UniString& other) {
            return !other.IsEmpty () && other.Compare (name, CaseInsensitive) == GS::UniString::Equal;
        };
        bool taken = same (LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_MARKETPLACE)) || same (LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_OFFICE));
        for (short other = 1; other <= sourcesList.GetItemCount () && !taken; ++other) {
            if (other != row) {
                taken = same (RowName (other, false)) || same (RowName (other, true));
            }
        }
        if (taken) {
            ShowSourceError (GS::UniString::Printf (SettingsText (ID_SETTINGS_STRINGS_NAME_TAKEN), name.ToPrintf ()));
            return;
        }
    }
    if (row == 1) {
        builtInName = name == SettingsText (ID_SETTINGS_STRINGS_BUILT_IN_SCRIPTS) || name == LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_BUILT_IN) ? GS::EmptyUniString : name;
    } else if (row == 2) {
        myScriptsName = name == LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_MY_SCRIPTS) ? GS::EmptyUniString : name;
    } else {
        Source& source = sources[static_cast<size_t> (row - FixedSourceRows - 1)];
        source.displayName = name == source.DefaultName () ? GS::EmptyUniString : name;
    }
    FillSourcesList ();
}

void SettingsDialog::ListBoxDoubleClicked (const DG::ListBoxDoubleClickEvent& ev)
{
    if (ev.GetSource () == &sourcesList && ev.GetListItem () >= 1) {
        RenameSelectedSource ();
    }
}

void SettingsDialog::ItemToolTipRequested (const DG::ItemHelpEvent& ev, GS::UniString* toolTipText)
{
    if (toolTipText != nullptr && ev.GetSource () == &removeSourceButton) {
        const short row = sourcesList.GetSelectedItem ();
        if (row == 1) {
            *toolTipText = SettingsText (ID_SETTINGS_STRINGS_BUILT_IN_NOT_REMOVABLE);
        } else if (row == 2) {
            *toolTipText = SettingsText (ID_SETTINGS_STRINGS_MY_SCRIPTS_NOT_REMOVABLE);
        }
        return;
    }
    if (toolTipText != nullptr && ev.GetSource () == &sourcesList) {
        const short row = ev.GetSubItem ();
        if (row >= 1 && row <= sourcesList.GetItemCount ()) {
            *toolTipText = RowName (row, true) + "\n" + RowLocation (row);
        }
    }
}

// My scripts: the custom-scripts folder; a folder: itself; a repository: its page on GitHub
void SettingsDialog::OpenSelectedSource ()
{
    const short selected = sourcesList.GetSelectedItem ();
    if (!TapirPalette::HasInstance () || selected < 2) {
        return;
    }
    if (selected == 2) {
        TapirPalette::Instance ().GetLocalScriptActions ().openScriptsFolder ();
        return;
    }
    const size_t index = static_cast<size_t> (selected - FixedSourceRows - 1);
    if (index >= sources.size ()) {
        return;
    }
    const Source& source = sources[index];
    if (source.isFolder) {
        IO::Location inside (source.path);
        inside.AppendToLocal (IO::Name ("x"));   // showInFolder opens the folder of the file it is given
        TapirPalette::Instance ().GetLocalScriptActions ().showInFolder (inside);
    } else {
        GS::UniString url = "https://github.com/" + source.owner + "/" + source.name;
        if (!source.folder.IsEmpty ()) {
            url += "/tree/HEAD/" + source.folder;
        }
        OpenTapirWebpage (url);
    }
}

// Add a folder of scripts: listed in the palette under the folder's name, where it is.
void SettingsDialog::AddFolderSource ()
{
    DG::FileDialog dialog (DG::FileDialog::OpenFolder);
    dialog.SetHeader (ManagerString (ID_SCRIPT_MANAGER_STRINGS_FOLDER_TITLE));
    if (!dialog.Invoke ()) {
        return;
    }
    const IO::Location folder = dialog.GetSelectedFolder ();
    Source source;
    source.isFolder = true;
    folder.ToPath (&source.path);
    source.isNew = true;   // no displayName: its folder's name, until renamed
    for (const Source& listed : sources) {
        if (SameSource (listed, source)) {
            ShowSourceError (GS::UniString::Printf (ManagerString (ID_SCRIPT_MANAGER_STRINGS_ALREADY_LISTED), source.path.ToPrintf ()));
            return;
        }
    }
    sources.push_back (source);
    FillSourcesList ();
    sourcesList.SelectItem (static_cast<short> (sources.size () + FixedSourceRows));
    RefreshSourceButtons ();
}

// Add a GitHub repository: its address, https://github.com/<owner>/<name>[/tree/<branch>/<folder>] or <owner>/<name>.
void SettingsDialog::AddRepositorySource ()
{
    GS::UniString address;
    if (!AskForText (ManagerString (ID_SCRIPT_MANAGER_STRINGS_REPOSITORY_TITLE), ManagerString (ID_SCRIPT_MANAGER_STRINGS_REPOSITORY_PROMPT), address)) {
        return;
    }
    Source source;
    source.isFolder = false;
    if (!ParseRepositoryAddress (address, source.owner, source.name, source.folder)) {
        ShowSourceError (GS::UniString::Printf (ManagerString (ID_SCRIPT_MANAGER_STRINGS_REPOSITORY_INVALID), address.ToPrintf ()));
        return;
    }
    source.isNew = true;   // no displayName: owner/repo, until renamed
    for (const Source& listed : sources) {
        if (SameSource (listed, source)) {
            ShowSourceError (GS::UniString::Printf (ManagerString (ID_SCRIPT_MANAGER_STRINGS_ALREADY_LISTED), address.ToPrintf ()));
            return;
        }
    }
    sources.push_back (source);
    FillSourcesList ();
    sourcesList.SelectItem (static_cast<short> (sources.size () + FixedSourceRows));
    RefreshSourceButtons ();
}

// Remove: the source's scripts are no longer listed; nothing is deleted. Cancel keeps it.
void SettingsDialog::RemoveSelectedSource ()
{
    const short selected = sourcesList.GetSelectedItem ();
    if (selected <= FixedSourceRows || static_cast<size_t> (selected - FixedSourceRows) > sources.size ()) {
        return;
    }
    const size_t index = static_cast<size_t> (selected - FixedSourceRows - 1);
    const Source source = sources[index];
    sources.erase (sources.begin () + static_cast<std::ptrdiff_t> (index));
    if (!source.isNew) {
        removedSources.push_back (source);
    }
    FillSourcesList ();
}

bool SettingsDialog::SourcesChanged () const
{
    if (!removedSources.empty ()) {
        return true;
    }
    for (const Source& source : sources) {
        if (source.isNew || source.displayName != source.savedDisplayName) {
            return true;
        }
    }
    return false;
}

// Writes the removed and added sources to config.json's localFolders and repositories, keeping every other key
bool SettingsDialog::WriteSources (const std::vector<Source>& sources, const std::vector<Source>& removedSources)
{
    const bool saved = UpdateConfigFile ([&] (JSON::ObjectValue& config) {
        for (const char* key : { "localFolders", "repositories" }) {
            const bool isFolderList = std::string (key) == "localFolders";
            JSON::ArrayValueRef list;
            if (!config.GetOptionalMember (key, list) || list == nullptr) {
                list = JSON::ArrayValueRef (new JSON::ArrayValue ());
                bool hasNew = false;
                for (const Source& source : sources) {
                    hasNew = hasNew || (source.isNew && source.isFolder == isFolderList);
                }
                if (!hasNew) {
                    continue;
                }
                config.Remove (key);
                config.AddValue (key, list);
            }
            for (UIndex i = list->GetSize (); i > 0; --i) {
                const JSON::ObjectValueRef entry = JSON::ObjectValue::Cast (list->Get (i - 1));
                if (entry == nullptr) {
                    continue;
                }
                Source listed;
                listed.isFolder = isFolderList;
                entry->GetOptionalMember ("path", listed.path);
                entry->GetOptionalMember ("repoOwner", listed.owner);
                entry->GetOptionalMember ("repoName", listed.name);
                entry->GetOptionalMember ("relativeLoc", listed.folder);
                bool removedEntry = false;
                for (const Source& removed : removedSources) {
                    if (SameSource (removed, listed)) {
                        list->Remove (i - 1);
                        removedEntry = true;
                        break;
                    }
                }
                if (removedEntry) {
                    continue;
                }
                // A renamed source: its displayName, taken out when back to the default
                for (const Source& source : sources) {
                    if (!source.isNew && source.displayName != source.savedDisplayName && SameSource (source, listed)) {
                        entry->Remove (GS::UniString ("displayName"));
                        if (!source.displayName.IsEmpty ()) {
                            entry->Add ("displayName", source.displayName);
                        }
                        break;
                    }
                }
            }
            for (const Source& source : sources) {
                if (!source.isNew || source.isFolder != isFolderList) {
                    continue;
                }
                JSON::ObjectValueRef entry (new JSON::ObjectValue ());
                if (!source.displayName.IsEmpty ()) {
                    entry->Add ("displayName", source.displayName);
                }
                if (source.isFolder) {
                    entry->Add ("path", source.path);
                } else {
                    entry->Add ("repoOwner", source.owner);
                    entry->Add ("repoName", source.name);
                    entry->Add ("relativeLoc", source.folder);
                    entry->Add ("token", GS::EmptyUniString);
                    entry->Add ("excludeFromDownloadPattern", GS::EmptyUniString);
                }
                entry->Add ("includePattern", GS::EmptyUniString);
                entry->Add ("excludePattern", GS::EmptyUniString);
                entry->Add ("uvProject", GS::EmptyUniString);
                list->AddValue (entry);
            }
        }
    });
    if (!saved) {
        return false;
    }
    Config::Instance ().Reload ();
    return true;
}

bool SettingsDialog::SaveSources ()
{
    if (!WriteSources (sources, removedSources)) {
        return false;
    }
    sourcesSaved = true;
    for (const Source& source : sources) {
        repositoryAdded = repositoryAdded || (source.isNew && !source.isFolder);
    }
    return true;
}

// As Add folder or Add GitHub repository, then OK: the source is written to config.json at once and the palette, and
// with it the Script Manager, lists the scripts again (downloading a repository's). One listed already is not written
// again, and is not an error here.
bool SettingsDialog::LinkSource (Source& source, GS::UniString& place)
{
    const Config& config = Config::Instance ();
    for (const Config::LocalFolder& folder : config.LocalFolders ()) {
        Source listed;
        listed.isFolder = true;
        listed.path = folder.path;
        if (SameSource (listed, source)) {
            place = Trimmed (folder.displayName).IsEmpty () ? listed.DefaultName () : Trimmed (folder.displayName);
            return true;
        }
    }
    for (const Config::Repository& repository : config.Repositories ()) {
        Source listed;
        listed.isFolder = false;
        listed.owner = repository.repoOwner;
        listed.name = repository.repoName;
        listed.folder = repository.relativeLoc;
        if (SameSource (listed, source)) {
            place = Trimmed (repository.displayName).IsEmpty () ? listed.DefaultName () : Trimmed (repository.displayName);
            return true;
        }
    }
    source.isNew = true;   // no displayName: its default name, until renamed
    if (!WriteSources ({ source }, {})) {
        ShowSaveFailed ();
        return false;
    }
    place = source.DefaultName ();
    if (TapirPalette::HasInstance ()) {
        TapirPalette::Instance ().GetLocalScriptActions ().reload (!source.isFolder);
    }
    return true;
}

bool SettingsDialog::LinkFolder (GS::UniString& place)
{
    DG::FileDialog dialog (DG::FileDialog::OpenFolder);
    dialog.SetHeader (ManagerString (ID_SCRIPT_MANAGER_STRINGS_FOLDER_TITLE));
    if (!dialog.Invoke ()) {
        return false;
    }
    Source source;
    source.isFolder = true;
    dialog.GetSelectedFolder ().ToPath (&source.path);
    return LinkSource (source, place);
}

bool SettingsDialog::LinkRepository (GS::UniString& place)
{
    GS::UniString address;
    if (!AskForText (ManagerString (ID_SCRIPT_MANAGER_STRINGS_REPOSITORY_TITLE), ManagerString (ID_SCRIPT_MANAGER_STRINGS_REPOSITORY_PROMPT), address)) {
        return false;
    }
    Source source;
    source.isFolder = false;
    if (!ParseRepositoryAddress (address, source.owner, source.name, source.folder)) {
        ShowSourceError (GS::UniString::Printf (ManagerString (ID_SCRIPT_MANAGER_STRINGS_REPOSITORY_INVALID), address.ToPrintf ()));
        return false;
    }
    return LinkSource (source, place);
}

void SettingsDialog::ButtonClicked (const DG::ButtonClickEvent& ev)
{
    if (ev.GetSource () == &okButton) {
        // A file that cannot be written keeps the dialog open, so what was entered is not lost.
        if (Save ()) {
            PostCloseRequest (DG::ModalDialog::Accept);
        }
    } else if (ev.GetSource () == &cancelButton) {
        PostCloseRequest (DG::ModalDialog::Cancel);
    } else if (ev.GetSource () == &uvBrowseButton) {
        Browse (uvLocationEdit, ID_SETTINGS_STRINGS_SELECT_UV_TITLE);
    } else if (ev.GetSource () == &pythonBrowseButton) {
        Browse (pythonLocationEdit, ID_SETTINGS_STRINGS_SELECT_PYTHON_TITLE);
    } else if (ev.GetSource () == &addFolderButton) {
        AddFolderSource ();
    } else if (ev.GetSource () == &addRepositoryButton) {
        AddRepositorySource ();
    } else if (ev.GetSource () == &removeSourceButton) {
        RemoveSelectedSource ();
    } else if (ev.GetSource () == &openScriptsFolderButton) {
        OpenSelectedSource ();
    } else if (ev.GetSource () == &renameSourceButton) {
        RenameSelectedSource ();
    }
}

void SettingsDialog::Browse (DG::TextEdit& edit, short titleIndex)
{
    DG::FileDialog dialog (DG::FileDialog::OpenFile);
    dialog.SetHeader (SettingsText (titleIndex));
    dialog.SetOKButtonText (SettingsText (ID_SETTINGS_STRINGS_SELECT_BUTTON));

    // Opens in the folder of the file the field names, when there is one.
    const GS::UniString current = Trimmed (edit.GetText ());
    if (current.Contains ("/") || current.Contains ("\\")) {
        IO::Location folder (current);
        folder.DeleteLastLocalName ();
        bool exists = false;
        if (IO::fileSystem.Contains (folder, &exists) == NoError && exists) {
            dialog.SetFolder (folder);
        }
    }

    if (!dialog.Invoke () || dialog.GetSelectionCount () == 0) {
        return;
    }
    GS::UniString path;
    dialog.GetSelectedFile (0).ToPath (&path);
    edit.SetText (path);
}

bool SettingsDialog::Save ()
{
    Config& config = Config::Instance ();

    const OnlineChecksSetting setting = SelectedOnlineChecksSetting ();
    const bool askUpdateAtStart = askUpdateAtStartCheckBox.IsChecked ();
    const bool askUpdate = askUpdateCheckBox.IsChecked ();
    const GS::UniString uvLocation = Trimmed (uvLocationEdit.GetText ());
    const GS::UniString pythonLocation = Trimmed (pythonLocationEdit.GetText ());
    const GS::UniString language = SelectedLanguage ();

    // Only the members whose value changed are written: a file without a key keeps going without it.
    const bool onlineChanged = setting != CurrentOnlineChecksSetting ();
    const bool askAtStartChanged = askUpdateAtStart != config.AskUpdatingAddOnAtStart ();
    const bool askChanged = askUpdate != config.AskUpdatingAddOnBeforeEachExecution ();
    const bool uvChanged = uvLocation != config.uvLocation ();
    const bool pythonChanged = pythonLocation != config.pythonLocation ();
    // Taken into account at the next Archicad start, when the add-on opens its language's texts
    const bool languageChanged = language.Compare (config.Language (), CaseInsensitive) != GS::UniString::Equal;
    ApplyBuiltInCheckBox ();
    const bool sourcesChanged = SourcesChanged ();
    // The two first rows' names, top-level keys written only once renamed ("" gives back the
    // default)
    const bool builtInNameChanged = builtInName != savedBuiltInName;
    const bool myScriptsNameChanged = myScriptsName != savedMyScriptsName;
    if (!onlineChanged && !askAtStartChanged && !askChanged && !uvChanged && !pythonChanged && !languageChanged && !builtInNameChanged && !myScriptsNameChanged) {
        if (sourcesChanged && !SaveSources ()) {
            ShowSaveFailed ();
            return false;
        }
        return true;
    }

    const bool saved = config.EditFile ([&] (std::string& text) {
        std::string result;
        if (onlineChanged) {
            if (!SetTopLevelJsonString (text, "onlineChecks", OnlineChecksSettingName (setting), result)) {
                return false;
            }
            text = result;
        }
        if (askAtStartChanged) {
            if (!SetTopLevelJsonBool (text, "askUpdatingAddOnAtStart", askUpdateAtStart, result)) {
                return false;
            }
            text = result;
        }
        if (askChanged) {
            if (!SetTopLevelJsonBool (text, "askUpdatingAddOnBeforeEachExecution", askUpdate, result)) {
                return false;
            }
            text = result;
        }
        if (uvChanged) {
            if (!SetTopLevelJsonString (text, "uvLocation", Utf8Of (uvLocation), result)) {
                return false;
            }
            text = result;
        }
        if (pythonChanged) {
            if (!SetTopLevelJsonString (text, "pythonLocation", Utf8Of (pythonLocation), result)) {
                return false;
            }
            text = result;
        }
        if (languageChanged) {
            if (!SetTopLevelJsonString (text, "language", Utf8Of (language), result)) {
                return false;
            }
            text = result;
        }
        if (builtInNameChanged) {
            if (!SetTopLevelJsonString (text, "builtInScriptsDisplayName", Utf8Of (builtInName), result)) {
                return false;
            }
            text = result;
        }
        if (myScriptsNameChanged) {
            if (!SetTopLevelJsonString (text, "myScriptsDisplayName", Utf8Of (myScriptsName), result)) {
                return false;
            }
            text = result;
        }
        return true;
    });
    if (saved && onlineChanged) {
        // Ticked only while Tapir looks for updates by itself
        TapirPalette::ApplyAutomaticUpdateMenuItemState ();
    }
    if (saved && (builtInNameChanged || myScriptsNameChanged)) {
        sourcesSaved = true;   // the palette and the Script Manager read the scripts again, with the new names
    }

    if (!saved || (sourcesChanged && !SaveSources ())) {
        ShowSaveFailed ();
        return false;
    }
    return true;
}
