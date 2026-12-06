#pragma once

#include "APIEnvir.h"
#include "ACAPinc.h"
#include "DGModule.hpp"
#include "DGBrowser.hpp"
#include "MarketplaceInstalls.hpp"
#include "LocalScripts.hpp"
#include "PaletteState.hpp"
#include "ScriptRunResults.hpp"

#include <ctime>
#include <utility>
#include <vector>

// The Tapir Script Manager (#2408): a resizable window for the scripts of Tapir. One list holds every script: the
// marketplace's, the scripts listed on https://archicad-api.com/scripts/, and the Tapir Palette's own (built-in, the
// user's, added folders and repositories). The tabs All, Installed, Built-in, Custom and Updates filter it, the
// categories filter within the tab, and the search filters both. A tick box beside each marketplace script shows
// whether it is installed: ticking and unticking boxes stages the change, and Apply installs and removes them in one
// go. The action bar under the list (Apply, Discard, Run, Stop, Details, Open folder, Update, Update all) works on
// every tab. A right-click menu, dropped .py files and Add script... are there too. It reads the catalogue that
// tools/generate_catalogue.py writes to the
// site-data branch, from raw.githubusercontent.com (never through GitHub's API), when the window opens and on
// Refresh; Documents/Tapir/config.json's marketplaceCatalogueUrl overrides the address for testing. The last good
// copy is kept in Documents/Tapir/marketplace/catalogue.json and shown when the fetch fails.
//
// Install downloads the newest version's entry file at its pinned commit, checks its SHA-256 against the catalogue
// before anything is written, asks once per author whether their scripts may run, and writes it to
// Documents/Tapir/marketplace/<slug>/<version>/ (see MarketplaceInstalls.hpp). Remove deletes that folder.
//
// Update installs the newest fitting version newer than the installed one the same way, then removes the old
// version's folder; Enabled is kept, and a Tapir Palette shortcut slot that pointed at the old version points at the
// new one. Remove clears the slot.
//
// The enabled installed scripts are listed in the Tapir Palette's Marketplace section, with "(update available)" after
// the name of one that has an update (NotifyPalette).
//
// The details end with the script's README, as plain text, and its screenshots, in one scrollable browser control. The
// page fetches them itself from the folder of the newest version's url (raw.githubusercontent.com at its pinned
// commit), so selecting a script never keeps Archicad waiting for the network.
class ScriptManager final : public DG::Palette,
    public DG::PanelObserver,
    public DG::ButtonItemObserver,
    public DG::ListBoxObserver,
    public DG::TextEditBaseObserver,
    public DG::CheckItemObserver,
    public DG::RadioItemObserver,
    public DG::PopUpObserver
{
public:
    // A version of a script, as in the catalogue. commit, url and sha256 are empty for a version that was never the
    // newest in a commit (see tools/generate_catalogue.py).
    struct ScriptVersion {
        GS::UniString    version;
        std::vector<int> archicadVersions;
        GS::UniString    minTapirVersion;
        GS::UniString    changelog;
        GS::UniString    commit;
        GS::UniString    url;
        GS::UniString    sha256;
    };

    // A script of the catalogue: the fields of its marketplace/<slug>/listing.json, the changes key of its entry
    // file's # /// tapir header, its screenshots, and its versions, the newest first.
    struct Script {
        GS::UniString              slug;
        GS::UniString              name;
        GS::UniString              summary;
        GS::UniString              category;
        GS::Array<GS::UniString>   tags;
        GS::UniString              authorName;
        GS::UniString              authorGithub;
        GS::UniString              license;
        GS::UniString              entry;
        GS::UniString              changes;   // "model", "files", "read-only" or empty
        GS::Array<GS::UniString>   screenshots;
        std::vector<ScriptVersion> versions;
        // False for an installed script the catalogue no longer lists (or no catalogue could be loaded): it is only
        // on the Installed tab, with its installed version as its one version.
        bool                       inCatalogue = true;
    };

    virtual ~ScriptManager ();

    static bool           HasInstance ();
    static ScriptManager& Instance ();

    // Opens the window, or brings it to the front when it is open. Opening it fetches the catalogue.
    void Show ();
    void Hide ();

    static GSErrCode RegisterPaletteControlCallBack ();

    // The Tapir Palette's list of scripts changed (Add, Remove, Reload scripts, an installed script enabled or
    // disabled): the list reads it again.
    void LocalScriptsChanged ();

    // Tears the window and its browser control down. Called from FreeData, while Archicad's browser subsystem is
    // still alive (see ScriptUIPalette::Release).
    static void Release ();

    // The update check without the window: the Tapir Palette's repository download thread fetches the catalogue
    // when scripts are installed, at every start and on "Reload scripts..." (#3395 left updates unknown until the
    // Script Manager was opened). CatalogueUrl: the catalogue's address (the config's marketplaceCatalogueUrl, else
    // the site-data branch). FetchCatalogue: downloads it; uses no Archicad API function and no resource, so it runs
    // on that thread; false when it could not be fetched. ApplyFetchedCatalogue, on the main thread: keeps it as the
    // cached catalogue and marks the installed scripts that have an update, as opening the window does; the palette
    // shows "(update available)" after their names once it lists its scripts again. Nothing happens when the
    // catalogue cannot be read.
    static GS::UniString CatalogueUrl ();
    static bool          FetchCatalogue (const GS::UniString& url, std::vector<char>& catalogue);
    static void          ApplyFetchedCatalogue (const std::vector<char>& catalogue);

private:
    // The tabs filter the one list of scripts; the categories filter within the tab, and every action works on any tab.
    enum class Tab {
        All,         // the catalogue's scripts and every script of the Tapir Palette
        Installed,   // the installed marketplace scripts
        BuiltIn,     // the scripts that come with Tapir
        MyScripts,   // the user's own scripts, added files, folders and repositories
        Favourites,  // the starred scripts, and the new scripts of the followed creators
        Updates      // the installed marketplace scripts with a newer fitting version
    };

    // A row of the list: a script of the catalogue (index into scripts) or of the Tapir Palette that is not a
    // marketplace install (index into localScripts). An installed catalogue script runs as the palette's copy of it,
    // localIndex; -1 when the palette does not list it (disabled).
    struct Row {
        bool   isCatalogue = true;
        size_t index = 0;
        Int32  localIndex = -1;
    };

    // The list's columns, sortable by a click on their header.
    enum Column : short {
        CheckColumn = 1,   // the tick box: ticked = installed, after Apply
        StarColumn,        // the favourite star
        NameColumn,
        StatusColumn,
        SummaryColumn,
        VersionColumn,
        ColumnCount = VersionColumn
    };

    DG::TextEdit         searchEdit;
    DG::RadioButton      builtInTab;
    DG::RadioButton      installedTab;
    DG::RadioButton      updatesTab;
    DG::LeftText         catalogueTimeText;
    DG::Button           refreshButton;
    DG::SingleSelListBox categoryList;
    DG::CheckBox         fitsCheckBox;
    DG::SingleSelListBox scriptList;
    DG::LeftText         nameText;
    DG::LeftText         bylineText;
    DG::LeftText         summaryText;
    DG::LeftText         changesLabel;
    DG::LeftText         changesValue;
    DG::LeftText         archicadLabel;
    DG::LeftText         archicadValue;
    DG::LeftText         tapirLabel;
    DG::LeftText         tapirValue;
    DG::LeftText         licenceLabel;
    DG::LeftText         licenceValue;
    DG::LeftText         whatIsNewTitle;
    DG::LeftText         changelogText;
    DG::Button           shareButton;
    DG::Button           scriptsPageButton;
    DG::Button           closeButton;
    DG::CheckBox         enabledCheckBox;
    DG::Button           applyButton;     // installs the ticked scripts and removes the unticked ones
    DG::Button           discardButton;   // the tick boxes back to what is installed
    DG::Button           updateButton;
    DG::Button           updateAllButton;
    DG::Browser          readmeBrowser;
    DG::RadioButton      allTab;
    DG::LeftText         resultText;     // how the last run of the selected script ended
    DG::Button           runButton;
    DG::Button           stopButton;
    DG::Button           outputButton;   // Details: the last lines of the script's output
    DG::Button           fixButton;      // Install uv, Try again or Report a problem
    DG::Button           addScriptButton;
    DG::PopUp            categoryPopUp;   // the categories, in place of categoryList when the window is narrow
    DG::Button           scriptsFolderButton;   // opens the custom-scripts folder
    DG::Button           openFolderButton;      // the selected script's folder, or its page on GitHub
    DG::RadioButton      myScriptsTab;
    DG::RadioButton      favouritesTab;
    DG::CheckBox         followCheckBox;    // follows the creator of the selected script
    DG::SingleSelListBox creatorList;       // "All creators", then the creators, the followed ones first
    DG::PopUp            creatorPopUp;      // the creators, in place of creatorList when the window is narrow

    std::vector<Script> scripts;            // the catalogue, in its order (by slug), then the installed scripts it lacks
    bool                hasCatalogue = false;
    std::time_t         catalogueTime = 0;   // when the shown catalogue was fetched
    std::vector<Row>    rows;               // the rows of scriptList, in their order
    GS::UniString       selectedSlug;       // the catalogue script selected last, selected again when the list is rebuilt
    IO::Location        selectedLocalLocation;   // the palette script selected last, the same way
    bool                hiddenByArchicad = false;
    MarketplaceInstalls::State installs;     // installed.json
    GS::UniString       shownReadmeFolder;  // the folder whose README the browser shows; empty: none
    short               sortColumn = NameColumn;
    bool                sortAscending = true;
    std::vector<GS::UniString> creatorKeys;   // the creator of each item of creatorList after "All creators"
    GS::UniString       selectedCreator;          // its key; empty: All creators
    // The tick boxes changed and not applied yet: the slug and whether it is to be installed (true) or removed.
    std::vector<std::pair<GS::UniString, bool>> pendingChanges;

    LocalScriptActions       localActions;
    GS::Array<LocalScript>   localScripts;      // the Tapir Palette's list, as it was read last
    GS::UniString            licenceLabelText;  // the Licence label's own text; a palette script shows Source in its place
    bool                     isNarrow = false;   // the window is too narrow for three columns: the single column layout
    // The details column of the wide layout, for LayoutDetailsColumn: its left edge, width and the README's bottom.
    short                    detailsX = 0;
    short                    detailsWidthNow = 0;
    short                    readmeBottom = 0;

    // Fetches the catalogue (falling back to the cached copy, see the top of the class) and fills the window.
    void LoadCatalogue ();
    // Re-reads installed.json and lists the installed scripts the catalogue lacks (see Script::inCatalogue).
    void LoadInstalls ();
    void MergeInstalledScripts ();

    const MarketplaceInstalls::InstalledScript* GetInstalled (const Script& script) const;
    // The version an installed script can be updated to: the newest version newer than the installed one that fits
    // this Archicad and Tapir and can be downloaded. nullptr when there is none. FindUpdate: the same for any
    // installed script (nullptr: not installed), without the window.
    const ScriptVersion* GetUpdate (const Script& script) const;
    static const ScriptVersion* FindUpdate (const Script& script, const MarketplaceInstalls::InstalledScript* installed);
    // Downloads, checks and writes the given version of the script, after asking about its author. When another
    // version of it is installed (an update), that version's folder is removed afterwards, and Enabled and a
    // shortcut slot pointing at it are kept. False when it was not installed (the reason was shown).
    bool Install (const Script& script, const ScriptVersion& version);
    // Removes the script's folder; asks first when ask is true (Apply asked once for all of them).
    bool Remove (const Script& script, bool ask);
    // Updates every installed script that has an update; true when any was updated.
    bool UpdateAll ();
    void ShowInstallError (const Script& script, bool isUpdate, const GS::UniString& reason) const;
    // Tells the Tapir Palette which installed scripts have an update and has it list the installed scripts again;
    // called after a catalogue fetch, Install, Update, Remove and a change to Enabled.
    void NotifyPalette () const;

    // The tick boxes: whether the script is to be installed after Apply, whether its box can be changed, the click
    // on it, and Apply.
    bool IsTicked (const Script& script) const;
    bool CanTick (const Script& script) const;
    void ToggleTick (const Script& script);
    void ApplyPendingChanges ();

    Tab GetCurrentTab () const;
    GS::UniString GetSelectedCategory () const;   // empty: All categories
    // Whether the script's newest version (or the given version) fits the running Archicad and Tapir; reason: why
    // not, empty when it fits.
    static bool FitsThisArchicad (const Script& script, GS::UniString& reason);
    static bool FitsThisArchicad (const ScriptVersion& version, GS::UniString& reason);
    bool MatchesSearch (const Script& script, const GS::UniString& lowerCasedSearch) const;
    bool IsBuiltIn (const LocalScript& script) const;
    bool IsMarketplaceCopy (const LocalScript& script) const;
    // The palette's copy of an installed catalogue script; -1 when it lists none.
    Int32 FindLocalCopy (const Script& script) const;
    // The rows of the current tab and search, the Fits filter included, before the category filter.
    std::vector<Row> GetRowsOfTabAndSearch () const;
    GS::UniString GetRowCategory (const Row& row) const;
    // The favourites and creators, kept by the Tapir Palette in palette.json (PaletteState): a script's favourite key
    // ("marketplace:<slug>" or its path), its creator's key ("github:<login>" or "name:<name>") and name.
    PaletteState* GetPaletteState () const;
    GS::UniString GetFavouriteKey (const Row& row) const;
    bool IsFavouriteRow (const Row& row) const;
    void ToggleFavourite (const Row& row);
    GS::UniString GetCreatorKey (const Row& row) const;
    GS::UniString GetCreatorName (const Row& row) const;
    bool IsFollowing (const GS::UniString& creatorKey) const;
    void SetFollowing (const GS::UniString& creatorKey, bool isFollowing);
    // A marketplace script of a followed creator that is not installed and was not shown before.
    bool IsNewScript (const Script& script) const;
    void RefreshCreatorList ();
    // The texts of a row's columns, as listed and as sorted.
    GS::UniString GetRowText (const Row& row, short column) const;
    void SortRows ();

    void RefreshAll ();          // the tab counts, the categories and the list
    void RefreshTabTexts ();
    void RefreshCategoryList ();
    void RefreshScriptList ();
    // Places every item for the window's size: three columns when it is wide, one column when it is narrow (docked
    // in a side panel, say).
    void LayoutItems ();
    // The rows of the details that only the wide layout has room for stay hidden when the window is narrow.
    void ApplyNarrowVisibility ();
    void RefreshDetails ();
    void RefreshCatalogueDetails (const Script& script);
    void RefreshLocalDetails (const LocalScript& script);
    // The action bar: Apply, Discard, Run, Stop, Details, Open folder, Update and Update all.
    void RefreshActions ();
    // Shows the README and screenshots of the script in the browser; hides it when the catalogue gives no url.
    void RefreshReadme (const Script* script);
    void SetupScriptListColumns ();
    void LayoutScriptListColumns ();
    void LayoutFilters ();
    void LayoutDetailsColumn ();
    GS::UniString GetDisabledButtonTip (const DG::Item* item) const;

    const Row*         GetSelectedRow () const;
    const Script*      GetSelectedScript () const;
    // The palette script of the selected row: the row's own, or the palette's copy of an installed catalogue script.
    const LocalScript* GetSelectedLocalScript () const;
    const LocalScript* GetLocalScriptOfRow (short row) const;

    void LoadLocalScripts ();
    // The Run and Stop buttons and the result line of the selected script.
    void ShowRunResult ();
    void ShowLocalContextMenu (const LocalScript& script);
    void OpenSelectedFolder ();
    static GS::Array<IO::Location> GetDroppedScripts (const DG::ListBoxDropTargetEvent& ev);
    DG::DragDrop::Effect GetDropEffect (const DG::ListBoxDropTargetEvent& ev) const;
    bool HandleLocalButton (const DG::ButtonClickEvent& ev);

    virtual void ListBoxClicked (const DG::ListBoxClickEvent& ev) override;
    virtual void ListBoxHeaderItemClicked (const DG::ListBoxHeaderItemClickEvent& ev) override;
    virtual void ItemToolTipRequested (const DG::ItemHelpEvent& ev, GS::UniString* toolTipText) override;
    virtual void PanelCloseRequested (const DG::PanelCloseRequestEvent& ev, bool* accepted) override;
    virtual void PanelResized (const DG::PanelResizeEvent& ev) override;
    virtual void ButtonClicked (const DG::ButtonClickEvent& ev) override;
    virtual void ListBoxSelectionChanged (const DG::ListBoxSelectionEvent& ev) override;
    virtual void ListBoxContextMenuRequested (const DG::ListBoxContextMenuEvent& ev, bool* processed) override;
    // Both overloads of ListBoxDragEntered, so that whichever DG calls accepts the files.
    virtual void ListBoxDragEntered (const DG::ListBoxDropTargetEvent& ev, DG::DragDrop::Effect* effect, bool* defBehaviour) override;
    virtual void ListBoxDragEntered (const DG::ListBoxDropTargetEvent& ev, DG::DragDrop::Effect* effect, bool* defBehaviour,
        bool* rightDragMenu) override;
    virtual void ListBoxDragMoved (const DG::ListBoxDropTargetEvent& ev, DG::DragDrop::Effect* effect,
        DG::DragDrop::Feedback* denyFeedback) override;
    virtual void ListBoxDropped (const DG::ListBoxDropTargetEvent& ev, DG::DragDrop::Effect* effect) override;
    virtual void TextEditChanged (const DG::TextEditChangeEvent& ev) override;
    virtual void CheckItemChanged (const DG::CheckItemChangeEvent& ev) override;
    virtual void RadioItemChanged (const DG::RadioItemChangeEvent& ev) override;
    virtual void PopUpChanged (const DG::PopUpChangeEvent& ev) override;

    static GSErrCode PaletteControlCallBack (Int32 paletteId, API_PaletteMessageID messageID, GS::IntPtr param);

    static const GS::Guid          paletteGuid;
    static GS::Ref<ScriptManager>  instance;

    ScriptManager ();
};
