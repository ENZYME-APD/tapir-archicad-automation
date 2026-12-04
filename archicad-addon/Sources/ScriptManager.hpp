#pragma once

#include "APIEnvir.h"
#include "ACAPinc.h"
#include "DGModule.hpp"
#include "DGBrowser.hpp"
#include "MarketplaceInstalls.hpp"
#include "LocalScripts.hpp"
#include "ScriptRunResults.hpp"

#include <ctime>
#include <vector>

// The Tapir Script Manager (#2408): a resizable window for the scripts of Tapir. Its Scripts tab lists every script of
// the Tapir Palette (built-in, marketplace and the user's own) by source, category and search, shows what each one does, and
// runs and stops it, with how its last run ended; a right-click menu, dropped .py files and Add script... are there
// too. The other tabs are the marketplace, the scripts listed on https://archicad-api.com/scripts/. It reads the catalogue that tools/generate_catalogue.py writes to the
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
        GS::UniString    date;   // the day it came out, YYYY-MM-DD (the catalogue's date); empty when unknown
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
    // disabled): the Scripts tab reads it again.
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
    enum class Tab {
        Scripts,     // every script the Tapir Palette lists, to run
        Available,   // the catalogue's scripts
        Installed,
        Updates
    };

    DG::TextEdit         searchEdit;
    DG::LeftText         searchLabel;    // "Search" before the search field, which cannot show a hint of its own
    DG::RadioButton      availableTab;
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
    DG::Button           installButton;
    DG::Button           removeButton;
    DG::Button           updateButton;
    DG::Button           updateAllButton;
    DG::Browser          readmeBrowser;
    DG::RadioButton      scriptsTab;
    DG::LeftText         resultText;     // the Scripts tab: how the last run of the selected script ended
    DG::Button           runButton;
    DG::Button           stopButton;
    DG::Button           outputButton;   // Details: the last lines of the script's output
    DG::Button           fixButton;      // Install uv, Try again or Report a problem
    DG::Button           addScriptButton;
    DG::PopUp            categoryPopUp;   // the categories, in place of categoryList when the window is narrow
    DG::Button           scriptsFolderButton;   // the Scripts tab, in Refresh's place: opens the custom-scripts folder
    DG::PopUp            sourcePopUp;     // the Scripts tab: All sources, then each source of localScripts (#3203)
    DG::PopUp            sortPopUp;       // Available: the order of the list, the Scripts page's orders

    std::vector<Script> scripts;            // the catalogue, in its order (by slug), then the installed scripts it lacks
    bool                hasCatalogue = false;
    std::time_t         catalogueTime = 0;   // when the shown catalogue was fetched
    std::vector<size_t> shownScripts;       // the index in scripts of each row of scriptList
    GS::UniString       selectedSlug;       // the script selected last, selected again when the list is rebuilt
    bool                hiddenByArchicad = false;
    MarketplaceInstalls::State installs;     // installed.json
    GS::UniString       shownReadmeFolder;  // the folder whose README the browser shows; empty: none

    // The Scripts tab
    LocalScriptActions       localActions;
    GS::Array<LocalScript>   localScripts;      // the Tapir Palette's list, as it was read last
    IO::Location             selectedLocalLocation;   // the script selected last on the Scripts tab, selected again when the list is rebuilt
    GS::UniString            licenceLabelText;  // the Licence label's own text; the Scripts tab shows Source in its place
    bool                     isNarrow = false;   // the window is too narrow for three columns: the single column layout
    // The Source filter: the sources of sourcePopUp's items after All sources, and the one selected (empty: All
    // sources). The selection is kept while the window exists, and set back to All sources when no script has it.
    GS::Array<GS::UniString> localSources;
    GS::UniString            selectedSource;
    bool                     isFillingSourcePopUp = false;

    // The categories listed after All categories, as indexes into CategoryKeys (see RefreshCategoryList), and the
    // selected one (-1: All categories). Selecting a category keeps it while the window exists.
    std::vector<short>       shownCategories;
    short                    selectedCategory = -1;
    bool                     isFillingCategories = false;   // filling the list sends no selection change here
    // The order of the Available tab's list, as the Scripts page offers them; the items of sortPopUp in this order.
    // Kept while the window exists.
    enum class SortOrder {
        Name,       // A to Z
        Category,   // by the order of the categories, then by name
        Author,     // by the author's name, then by name
        Updated     // the newest version's day, the newest first, then by name; scripts without a day last
    };
    SortOrder                sortOrder = SortOrder::Name;
    // Installed and Updates are only shown once they can list something (see RefreshTabTexts)
    bool                     showsInstalledTab = false;
    bool                     showsUpdatesTab = false;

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
    bool Remove (const Script& script);
    // Updates every installed script on the Updates tab; true when any was updated.
    bool UpdateAll ();
    void ShowInstallError (const Script& script, bool isUpdate, const GS::UniString& reason) const;
    // Tells the Tapir Palette which installed scripts have an update and has it list the installed scripts again;
    // called after a catalogue fetch, Install, Update, Remove and a change to Enabled.
    void NotifyPalette () const;

    Tab GetCurrentTab () const;
    GS::UniString GetSelectedCategory () const;   // empty: All categories
    short GetCategoryOfItem (short item) const;
    // Whether the script's newest version (or the given version) fits the running Archicad and Tapir; reason: why
    // not, empty when it fits.
    static bool FitsThisArchicad (const Script& script, GS::UniString& reason);
    static bool FitsThisArchicad (const ScriptVersion& version, GS::UniString& reason);
    bool MatchesSearch (const Script& script, const GS::UniString& lowerCasedSearch) const;
    // The scripts of the current tab and search, the Fits and Source filters included, before the category filter.
    std::vector<size_t> GetScriptsOfTabAndSearch () const;

    void RefreshAll ();          // the tab counts, the categories and the list
    void RefreshTabTexts ();
    void RefreshCategoryList ();
    void RefreshScriptList ();
    // Places every item for the window's size: three columns when it is wide, one column when it is narrow (docked
    // in a side panel, say).
    void LayoutItems ();
    void LayoutTabs ();
    // The rows of the details that only the wide layout has room for stay hidden when the window is narrow.
    void ApplyNarrowVisibility ();
    void RefreshDetails ();
    void RefreshDetailsOfTab ();
    // Shows the README and screenshots of the script in the browser; hides it when the catalogue gives no url.
    void RefreshReadme (const Script* script);
    void SetupScriptListColumns ();
    short GetScriptListColumnCount () const;
    // Orders shownScripts by sortOrder on Available, by name on the other tabs.
    void SortShownScripts ();
    void LayoutScriptListColumns ();

    const Script* GetSelectedScript () const;

    // The Scripts tab
    void LoadLocalScripts ();
    // The sources of localScripts: Built-in, Marketplace and My scripts first, then the added folders and
    // repositories in the order of the list.
    void CollectLocalSources ();
    // The Source pop-up's items with the number of scripts of each that match the search.
    void RefreshSourcePopUp ();
    // Places the Source pop-up (shown on the Scripts tab only) and the categories beside or under it.
    void LayoutFilters ();
    void RefreshLocalScriptList ();
    void RefreshLocalDetails ();
    const LocalScript* GetSelectedLocalScript () const;
    const LocalScript* GetLocalScriptOfRow (short row) const;
    // The Run and Stop buttons and the result line of the selected script.
    void ShowRunResult ();
    void ShowLocalContextMenu (const LocalScript& script);
    static GS::Array<IO::Location> GetDroppedScripts (const DG::ListBoxDropTargetEvent& ev);
    DG::DragDrop::Effect GetDropEffect (const DG::ListBoxDropTargetEvent& ev) const;
    bool HandleLocalButton (const DG::ButtonClickEvent& ev);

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
