#pragma once

#include "DGModule.hpp"
#include "OnlineCheckRules.hpp"

#include <vector>

// Tapir > Settings...: the settings of Documents/Tapir/config.json a user sets by hand, the onlineChecks setting
// (OnlineCheckRules.hpp), when to ask about an update an online check found (askUpdatingAddOnAtStart,
// askUpdatingAddOnBeforeEachExecution), uvLocation and pythonLocation. It shows what the file holds, also when it was
// edited by hand, and OK writes only the members whose value changed, keeping every other key and the rest of the
// file's text as they are (Config::EditFile).
// Also the script sources, the localFolders and repositories of config.json the palette
// lists scripts from: added and removed in the list, written on OK.
class SettingsDialog :
    public DG::ModalDialog,
    public DG::ButtonItemObserver,
    public DG::PopUpObserver,
    public DG::ListBoxObserver,
    public DG::PanelObserver
{
public:
    SettingsDialog ();
    ~SettingsDialog ();

    static void Open ();
    // The Script Manager's Add menu, Link a folder... and Link a GitHub repository...: as Add folder or Add GitHub
    // repository here, then OK. Asks for the folder or the address, writes it to config.json and lists the scripts
    // again (downloading a repository's). place: the name the source's scripts show as their source, also for one
    // that was listed already (nothing is written then). False when nothing was chosen or it failed (said).
    static bool LinkFolder (GS::UniString& place);
    static bool LinkRepository (GS::UniString& place);

private:
    virtual void ButtonClicked (const DG::ButtonClickEvent& ev) override;
    virtual void PopUpChanged (const DG::PopUpChangeEvent& ev) override;
    virtual void ListBoxSelectionChanged (const DG::ListBoxSelectionEvent& ev) override;
    // The eye of the built-in scripts' row shows or hides them
    virtual void ListBoxClicked (const DG::ListBoxClickEvent& ev) override;
    // A double click on a source renames it, as Rename...; the location in full as a tooltip
    virtual void ListBoxDoubleClicked (const DG::ListBoxDoubleClickEvent& ev) override;
    virtual void ItemToolTipRequested (const DG::ItemHelpEvent& ev, GS::UniString* toolTipText) override;
    void RenameSelectedSource ();
    GS::UniString RowName (short row, bool forSettings) const;   // the name a row shows (forSettings) or the palette does
    GS::UniString RowLocation (short row) const;
    void RefreshSourceButtons ();
    void OpenSelectedSource ();
    // The window grows; the fields, the hint and the sources' list with it
    virtual void PanelResized (const DG::PanelResizeEvent& ev) override;
    void SetSourcesColumns ();

    // A folder or a GitHub repository the palette lists scripts from, as config.json names it
    struct Source {
        bool          isFolder = true;
        GS::UniString displayName;
        GS::UniString path;     // a folder
        GS::UniString owner;    // a repository
        GS::UniString name;
        GS::UniString folder;
        bool          isNew = false;   // added in this window, not yet in config.json
        GS::UniString savedDisplayName;   // its displayName in config.json: OK writes a renamed one
        GS::UniString DefaultName () const;   // a folder's own name, owner/repo
    };
    static bool SameSource (const Source& a, const Source& b);
    static bool IsBuiltInSource (const Source& source);
    void ApplyBuiltInCheckBox ();
    void FillSourcesList ();
    void AddFolderSource ();
    void AddRepositorySource ();
    void RemoveSelectedSource ();
    bool SourcesChanged () const;
    bool SaveSources ();
    static bool WriteSources (const std::vector<Source>& sources, const std::vector<Source>& removedSources);
    static bool LinkSource (Source& source, GS::UniString& place);

    void Browse (DG::TextEdit& edit, short titleIndex);
    bool Save ();
    OnlineChecksSetting SelectedOnlineChecksSetting () const;
    GS::UniString SelectedLanguage () const;
    // The update questions are disabled while Tapir looks for updates only when asked.
    void EnableUpdateQuestions ();

    DG::Button   okButton;
    DG::Button   cancelButton;
    DG::PopUp    onlineChecksPopUp;
    DG::CheckBox askUpdateAtStartCheckBox;
    DG::CheckBox askUpdateCheckBox;
    DG::TextEdit uvLocationEdit;
    DG::Button   uvBrowseButton;
    DG::TextEdit pythonLocationEdit;
    DG::Button   pythonBrowseButton;
    DG::LeftText locationsHint;
    DG::LeftText updateFoundLabel;
    DG::LeftText sourcesLabel;
    DG::SingleSelListBox sourcesList;
    DG::Button   addFolderButton;
    DG::Button   addRepositoryButton;
    DG::Button   removeSourceButton;
    DG::Button   openScriptsFolderButton;
    DG::Button   renameSourceButton;
    DG::CheckBox builtInCheckBox;   // hidden: the built-in row's eye keeps its state
    DG::LeftText updatesHeader;
    DG::LeftText advancedHeader;
    DG::LeftText onlineChecksLabel;
    DG::LeftText uvLabel;
    DG::LeftText pythonLabel;
    DG::Separator sourcesSeparator;
    DG::Separator updatesSeparator;
    DG::LeftText languageLabel;
    DG::PopUp    languagePopUp;
    DG::LeftText languageHint;
    // The pop-up's languages, in its order: "" (Automatic: Archicad's language), then INT, FRA, ...
    std::vector<GS::UniString> languageCodes;

    std::vector<Source> sources;          // what the list shows
    std::vector<Source> removedSources;   // in config.json, to be taken out on OK
    // Tapir's built-in scripts, a repository entry of config.json too: a check box, not a row of the list
    bool   hadBuiltIn = false;
    Source builtInSource;
    bool sourcesSaved = false;            // OK wrote them: the palette reads its scripts again
    bool repositoryAdded = false;         // ... and downloads them
    // The names of the built-in scripts' and My scripts' rows (builtInScriptsDisplayName, myScriptsDisplayName); empty:
    // the default ones. saved*: as config.json has them
    GS::UniString builtInName;
    GS::UniString myScriptsName;
    GS::UniString savedBuiltInName;
    GS::UniString savedMyScriptsName;
};
