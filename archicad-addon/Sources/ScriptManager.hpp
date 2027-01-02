#pragma once

#include "ScriptManagerLogo.hpp"
#include <map>
#include <memory>
#include <chrono>
#include "APIEnvir.h"
#include "ACAPinc.h"
#include "DGModule.hpp"
#ifdef ServerMainVers_2700
#include "UDImprovedSearchTextEdit.hpp"
#endif
#include "DGBrowser.hpp"
#include "MarketplaceInstalls.hpp"
#include "LocalScripts.hpp"
#include "ScriptRunResults.hpp"

#include <ctime>
#include <utility>
#include <vector>
#include <set>

// Shows a menu at the mouse and returns the command chosen, 0 when none was. An item with the command 0 is a
// separator; the commands in checked have a tick, and those in disabled are greyed out (the office policy, #4420;
// a caller still ignores them when chosen); icons gives a command its icon, by resource id.
ULong ShowMenuAtMouse (const std::vector<std::pair<ULong, GS::UniString>>& items, const std::vector<ULong>& checked = {}, const std::vector<ULong>& disabled = {},
                       const std::vector<std::pair<ULong, short>>& icons = {});

// The Tapir Script Manager (#2408): a resizable window with two tabs (#3446).
//
// Installed lists every script of the Tapir Palette (built-in, marketplace, the user's own, and those of the folders
// and repositories added to Documents/Tapir/config.json), filtered on the left by source, by category, Updates
// available and Hidden. The eye in front of each script shows or hides it in the palette's dropdown, and every selected
// script with it when it is one of several selected, as a layer's eye does in Archicad's Layer Settings (#4412).
// For the selected script it runs and stops it, with how its last run ended, shows or hides it in the palette's
// dropdown, puts it on one of the palette's six shortcut slots and names the slot's menu item (#4416), makes an own copy of it in the custom-scripts folder (Edit for the user's own file), and uninstalls a
// marketplace script or deletes an own file: both are moved to Documents/Tapir/removed-scripts, which Undo takes them
// back from until Archicad quits (the folder is emptied when the window opens in the next session). With several
// scripts selected, Update, the bin, the star and the right-click menu act on all of them that they fit and say how
// many; removing them asks once, listing them, and one Undo puts back all of them (#4431). A marketplace
// script also has its versions: update, go back to an older one, or keep this version (no update is offered for it).
// A built-in script can be kept at its version too (#3047): a copy of it is installed like a marketplace script, and
// the palette lists the copy in its place, also after Tapir is updated. Add (a new script, a .py file, a
// linked folder, a GitHub repository) and a right-click menu are there too.
//
// The Marketplace tab: the marketplace, the scripts listed on https://archicad-api.com/scripts/, filtered by category, New,
// Not installed and Built-in before Tapir 2.2 (the scripts every palette listed until 2.1.0), in the Scripts page's
// orders. It reads the catalogue that tools/generate_catalogue.py writes to
// the site-data branch, from raw.githubusercontent.com (never through GitHub's API), when the window opens and on
// Refresh; the catalogue of the office policy's marketplace source (OfficePolicy.hpp), else Documents/Tapir/config.json's
// marketplaceCatalogueUrl, overrides the address (a web address, a path or file://). The last good copy
// is kept in Documents/Tapir/marketplace/catalogue.json and shown when the fetch fails. Every file of the repository it
// reads from jsDelivr (cdn.jsdelivr.net/gh/...) or GitHub (raw.githubusercontent.com) it reads from the other of the
// two when the first fails (#4054: a network that blocks jsDelivr).
//
// Install downloads the chosen version's entry file at its pinned commit, checks its SHA-256 against the catalogue
// before anything is written, asks once per author whether their scripts may run, and writes it to
// Documents/Tapir/marketplace/<slug>/<version>/ (see MarketplaceInstalls.hpp). Installing another version of an
// installed script removes the old version's folder afterwards; shown or hidden is kept, and a Tapir Palette shortcut
// slot that pointed at the old version points at the new one. Marketplace's Install / Update and Uninstall buttons act
// on every selected script at once (#4412).
//
// The installed scripts are listed in the Tapir Palette's Marketplace section, with "(update available)" after the
// name of one that has an update (NotifyPalette).
//
// The details end with the script's README, formatted, and its screenshots, in one scrollable browser control. The
// page fetches them itself from the folder of the newest version's url (jsDelivr's CDN at its pinned commit), so
// selecting a script never keeps Archicad waiting for the network. A script on disk shows <script name>.md next to it,
// formatted the same way, with its own images where they are written (#4424), read from disk when it is selected;
// without one, its docstring.
class ScriptManager final : public DG::Palette,
    public DG::PanelObserver,
    public DG::ButtonItemObserver,
    public DG::ListBoxObserver,
    public DG::TextEditBaseObserver,
    public DG::CheckItemObserver,
    public DG::RadioItemObserver,
    public DG::PopUpObserver,
    public DG::StaticTextObserver,
    public DG::ImageObserver,   // the rail's icons
    public DG::SplitterObserver
#ifdef ServerMainVers_2700
    , public UD::ImprovedSearchEditObserver   // the search field with the magnifier
#endif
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
        GS::UniString    time;   // the moment it came out, YYYY-MM-DDTHH:MM:SSZ in UTC (the catalogue's time); empty
                                 // in a catalogue from before it had times. Orders the scripts of one day.
        // A kept built-in script's version (#3047), copied from this file instead of downloaded: the built-in
        // script the Tapir Palette lists. Its version is the hash of its code (MarketplaceInstalls::BuiltInVersion).
        IO::Location     localFile;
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
        bool                       authorSponsors = false;   // the author has a public GitHub Sponsors page
        GS::UniString              license;
        GS::UniString              entry;
        GS::UniString              changes;   // "model", "files", "read-only" or empty
        GS::Array<GS::UniString>   screenshots;
        std::vector<ScriptVersion> versions;
        // False for an installed script the catalogue no longer lists (or no catalogue could be loaded): it is only
        // on Installed, with its installed version as its one version.
        bool                       inCatalogue = true;
        bool                       builtIn = false;   // a kept copy of a built-in script (#3047)
    };

    virtual ~ScriptManager ();

    static bool           HasInstance ();
    static ScriptManager& Instance ();

    // Opens the window, or brings it to the front when it is open. Opening it fetches the catalogue.
    void Show ();
    // Tapir > Manage Script Shortcuts...: the window on Installed, the scripts with a shortcut first
    void ShowShortcuts ();
    // Shows the window on its Palette tab, where the palette's scripts are shown, hidden, ordered and renamed
    void ShowPaletteTab ();
    void Hide ();

    static GSErrCode RegisterPaletteControlCallBack ();

    // The Tapir Palette's list of scripts changed (Add, Remove, Reload scripts, a script shown or hidden): My
    // scripts reads it again.
    void LocalScriptsChanged ();
    // The latest Tapir became known, or an update now waits for Archicad to close: the details show again what a
    // script that needs a newer Tapir is offered (#4426).
    void TapirUpdateStateChanged ();

    // Tears the window and its browser control down. Called from FreeData, while Archicad's browser subsystem is
    // still alive (see ScriptUIPalette::Release).
    static void Release ();

    // The update check without the window: the Tapir Palette's repository download thread fetches the catalogue
    // when scripts are installed, at every start and on "Reload scripts..." (#3395 left updates unknown until the
    // Script Manager was opened). CatalogueUrl: the catalogue's address (the office policy's marketplace catalogue, the
    // config's marketplaceCatalogueUrl, else the site-data branch). FetchCatalogue: downloads it (from jsDelivr when GitHub fails); uses no Archicad API function and no resource, so it runs
    // on that thread; false when it could not be fetched. ApplyFetchedCatalogue, on the main thread: keeps it as the
    // cached catalogue and marks the installed scripts that have an update, as opening the window does; the palette
    // shows "(update available)" after their names once it lists its scripts again. Nothing happens when the
    // catalogue cannot be read. url: the address it was fetched from.
    static GS::UniString CatalogueUrl ();
    static bool          FetchCatalogue (const GS::UniString& url, std::vector<char>& catalogue);
    static void          ApplyFetchedCatalogue (const std::vector<char>& catalogue, const GS::UniString& url);
    // The slugs of the catalogue at url as far as Tapir knows it without going online, on the main thread (#3040: the
    // palette holds back the installed marketplace scripts an office catalogue does not list): the one read last from
    // that address, else a catalogue on a file server read from disk, else the cached copy of that address. readAgain
    // reads the file or the cached copy again first. False when none of them is known.
    static bool          KnownCatalogueSlugs (const GS::UniString& url, bool readAgain, std::vector<GS::UniString>& slugs);

private:
    enum class Tab {
        Mine,   // Installed: every script the Tapir Palette lists
        Get     // Marketplace: the catalogue's scripts
    };

    DG::TextEdit         searchEdit;
    DG::LeftText         searchLabel;    // "Search" before the search field, which cannot show a hint of its own
    bool                 versionStateAddsInfo = false;   // 
#ifdef ServerMainVers_2700
    UD::ImprovedSearchEdit searchBox;    // the native search field, magnifier and hint; searchEdit and searchLabel stay hidden
#else
    DG::TextEdit&        searchBox;      // Archicad 25 and 26 have no native search field: the plain one, without its label
#endif
    DG::RadioButton      availableTab;   // Marketplace
    DG::Button           copyButton;     // Make my own copy, or Edit for the user's own file
    DG::CheckBox         keepCheckBox;   // Keep this version
    DG::LeftText         catalogueTimeText;
    DG::Button           refreshButton;
    DG::MultiSelListBox  categoryList;   // the filters: sources and categories, then Updates, Hidden, New, Not installed
    DG::CheckBox         fitsCheckBox;
    // Several scripts can be selected, for the eye of My scripts and the Install / Update and Uninstall buttons of Get
    // scripts (#4412); the details show the first of them.
    DG::MultiSelListBox  scriptList;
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
    DG::CheckBox         enabledCheckBox;   // Show in the Tapir palette: always hidden, the eye does it (#4412); its item
                                            // stays in the dialog's resource, whose order numbers the items after it
    DG::Button           installButton;     // Marketplace: Install, Update to or Go back to the chosen version
    DG::Button           removeButton;      // Uninstall, Delete or Remove from list
    DG::Button           updateButton;      // Installed: Update to or Go back to the chosen version
    DG::Button           updateAllButton;
    DG::Browser          readmeBrowser;
    DG::RadioButton      scriptsTab;     // Installed
    DG::LeftText         resultText;     // how the last run of the selected script ended
    DG::Button           runButton;   // an icon with the text
    DG::Button           stopButton;
    DG::Button           outputButton;   // Details: the last lines of the script's output
    DG::Button           fixButton;      // Install uv, Try again or Report a problem
    DG::Button           addScriptButton;   // Add scripts...: a file, a folder, a repository
    DG::PopUp            categoryPopUp;     // the filters, in place of categoryList when the window is narrow
    DG::Button           newScriptButton;
    DG::PopUp            versionPopUp;      // the versions of a marketplace script that can be downloaded
    DG::PopUp            sortPopUp;         // Marketplace: the order of the list, the Scripts page's orders
    DG::LeftText         versionLabel;
    DG::Button           folderButton;      // Show in folder, or Open on GitHub
    DG::Button           reportButton;      // Report a problem with the script
    DG::LeftText         undoText;
    DG::Button           undoButton;
    DG::MultiSelListBox  creatorList;    // Marketplace: All creators, then the followed creators, then the others (#3480)
    DG::PopUp            creatorPopUp;   // the creators, in place of creatorList when the window is narrow
    DG::CheckBox         followCheckBox; // Follow the creator of the selected script
    DG::Button           applyButton;    // Marketplace: Install / Update, for the selected scripts (#4412)
    DG::Button           discardButton;  // Marketplace: Uninstall, for the selected installed scripts (#4412)
    DG::LeftText         categoryLabel;
    DG::LeftText         categoryValue;     // a link to the category's scripts (#4426)
    DG::LeftText         versionStateText;  // under the author: the version available, or installed
    // My scripts: the Tapir Palette's shortcut slot of the selected script and the slot's menu name (#4416), as Tapir >
    // Manage Script Shortcuts... sets them. Both apply at once.
    DG::LeftText         shortcutLabel;
    DG::PopUp            shortcutPopUp;  // None, then the slots 1 to 6, each with the script on it now
    DG::LeftText         menuNameLabel;
    DG::TextEdit         menuNameEdit;   // empty: the slot's default "Run Script Shortcut N"; disabled for None
    bool                 isFillingShortcut = false;   // filling the two sends no change here

    // Between the list and the details (wide layout): dragging it sets the details' width, a double-click gives it back
    // to the automatic layout (#4399). Made here, not in the resource, so the translations need no new item.
    DG::Splitter         detailsSplitter;
    DG::Splitter         filtersSplitter;   // between the filters' column (the Palette tab's actions) and the list

    // The Palette tab, made here, not in the resource. It arranges the palette's dropdown below the
    // favourites: folders of the user's own and the order of the scripts, kept in palette.json (PaletteState::
    // Arrangement). While it is shown every other item of the window is hidden, and shown again as it was when it is left.
    struct PaletteNode {
        bool                       isFolder = false;
        GS::UniString              key;        // a script's arrangement key, or a folder's name
        std::vector<GS::UniString> children;   // a folder's scripts, by their keys
    };
    struct PaletteRow {
        size_t node = 0;
        Int32  child = -1;   // -1: the node itself
    };
    DG::RadioButton      paletteTab;
    DG::MultiSelListBox  paletteList;   // several scripts can be selected and moved together
    DG::LeftText         paletteFolderLabel;
    DG::TextEdit         paletteFolderEdit;
    DG::Button           paletteNewFolderButton;
    DG::Button           paletteRenameButton;
    DG::Button           paletteDeleteFolderButton;
    DG::Button           paletteUpButton;
    DG::Button           paletteDownButton;
    DG::LeftText         paletteMoveLabel;
    DG::PopUp            paletteMovePopUp;   // Move to: the top level, then each folder
    DG::Button           paletteResetButton;
    DG::LeftText         paletteHintText;
    DG::TextEdit         paletteInlineEdit;   // a folder's or a script's name, edited in its row after a double-click
    // In the details of Installed and Palette, the name the palette shows for the script
    DG::LeftText         paletteNameLabel;
    DG::TextEdit         paletteNameEdit;
    // The wide layout's tabs, a rail down the window's left edge: a tinted band, each tab a
    // cell with its icon and name, the active one in the window's colour, open onto the content, with an accent bar;
    // Settings at the bottom. The tabs select the radio buttons, which the narrow layout shows instead.
    DG::CenterText       railBackground;
    DG::CenterText       railMarketplaceCell;
    DG::CenterText       railInstalledCell;
    DG::CenterText       railPaletteCell;
    DG::CenterText       railSettingsCell;
    DG::CenterText       railAddCell;
    DG::CenterText       railRefreshCell;
    DG::Separator        railAccent;         // the active tab's contour: its left side,
    DG::Separator        railContourTop;     // its top
    DG::Separator        railContourBottom;  // and its bottom; the rail's line is broken beside it
    DG::Separator        railLineTop;
    DG::Separator        railLineBottom;
    DG::IconItem         railMarketplaceIcon;
    DG::IconItem         railInstalledIcon;
    DG::IconItem         railPaletteIcon;
    DG::IconItem         railSettingsIcon;
    DG::IconItem         railAddIcon;
    DG::IconItem         railRefreshIcon;
    DG::IconItem         railLogo;   // Tapir's logo, at the bottom of the rail
    DG::LeftText         reportLink;   // Report a problem as a link
    DG::IconItem         tabLine;      // the green line under the chosen tab
    DG::IconItem         folderIcon;   // beside the two links
    DG::IconItem         reportIcon;
    DG::Button           shareOwnButton;      // Share..., for a script of the user's own
    // The "›" between the tabs, which are a path: where scripts are found, the scripts one has, how the palette shows
    // them. Not clickable.
    static constexpr short TabChevronCount = 2;
    std::unique_ptr<DG::CenterText> tabChevrons[TabChevronCount];
    DG::IconButton       searchStripButton;   // no longer shown: the search is above the list when the filters are not a column
    DG::IconButton       filtersFoldButton;   // the side bars, as in other programs: the filters at the left of the top bar,
    DG::IconButton       detailsFoldButton;   // the details at its right
    DG::IconButton       maximiseButton;   // the Mac: fills the screen, or back; beside minimiseButton
    DG::IconButton       minimiseButton;   // to Tapir's logo, at the right of the top bar
    DG::LeftText         folderLink;   // Show in folder (Open on GitHub) as a link beside it
    DG::Button           addButton;    // Add with its menu, at the right of the tabs on Marketplace and Installed; its + alone when
                                       // its words do not fit there
    bool                 addButtonNarrow = false;   // it shows its + alone
    DG::Button           severalHideButton;        // several scripts selected: in the palette or not,
    DG::Button           severalFavouriteButton;   // and favourites or not
    DG::LeftText         sponsorLink;  // the author's GitHub Sponsors page, under the author line, when they have one
    DG::LeftText         shortcutInfoText;
    DG::LeftText         recapText;   // the count in grey at the right of the bar above the list (Installed, Palette)
    // The filters folded: the chosen ones' names with their x in the bottom line
    DG::RightText        activeFiltersText;   // right-aligned, just before its x
    DG::CenterText       clearFiltersCross;
    // The filters not in their column (folded, or the window too narrow for it): Filters (n) at the right of the search,
    // above the list, opens them in a panel at the list's right, with Clear filters under them
    DG::Button           filtersButton;
    DG::Button           clearFiltersButton;
    short                drawFreezeDepth = 0;
    std::vector<bool>    mineRowsKept;      // Installed: by index in localScripts, kept by the search and the filters
    std::vector<bool>    paletteRowsOut;    // Palette: by row - 1, greyed out by the search or the filters   // DrawFreeze, the window drawn again once at the end of a layout
    int                  shownUpdateCount = 0;
    std::vector<GS::UniString> paletteFilterFolders;   // the Palette tab's filters
    std::vector<GS::UniString> paletteFilterFolderNames;
    bool                 paletteFilterRenamed = false;
    std::vector<short>   paletteFilterCategories;
    std::vector<GS::UniString> mineSelectedCreators;   // Installed's authors picked, by key
    bool                 paletteFilterShortcut = false;
    bool                 paletteFiltering = false;   // what the menu shows for the shortcut, and where its key is set
    GS::UniString        fileRowName;   // the file's whole name, cut to its row by LayoutDetails
    bool                 shownLocalSummaryOnly = false;   // Installed: a short docstring under the title, no page
    std::chrono::steady_clock::time_point refreshDoneAt;   // "Refreshed" in the rail for a few seconds
    bool                 refreshFeedbackShown = false;
    static constexpr short ShortcutBoxCount = 6;   // TapirPalette::ScriptShortcutSlotCount
    std::unique_ptr<DG::IconButton> shortcutBoxes[ShortcutBoxCount];
    std::unique_ptr<DG::IconButton> paletteNameClear;   // the cross after Display name: the script's own name again
    bool                 paletteNameRenamed = false;   // the selected script has a display name of its own
    short                paletteNameX = 0, paletteNameY = 0, paletteNameWidth = 0;   // where Display name was placed
    GS::UniString        shortcutSlotNames[ShortcutBoxCount];
    short                shortcutOwnSlot = -1;
    bool                 shortcutRowShown = false;
    GS::UniString        removeTipText;
    GS::UniString        folderTipText;
    void LayoutRail ();
    void ClickDetailsLink (bool isFolder);   // Show in folder or Report a problem
    void ClickRail (const DG::Item* source);   // a cell or an icon of the rail
    void TabChanged ();
    GS::UniString        paletteNameKey;      // the arrangementKey of the script the field was filled for
    GS::UniString        inlineScriptKey;     // the script whose name is edited in its row; empty: a folder's
    std::vector<PaletteNode> paletteNodes;
    std::vector<PaletteRow>  paletteRows;    // the row of each item of paletteList, from its first
    std::vector<std::pair<DG::Item*, bool>> visibilityBeforePalette;   // the other items, as the Palette tab found them
    bool                 isOnPaletteTab = false;
    bool                 isFillingPalette = false;
    bool                 isSavingPalette = false;
    bool                 pendingPaletteRefresh = false;   // after a drag: the list is made again when the panel is idle,
    bool                 pendingPaletteSelectFolder = false;   // as DG moves the dragged row itself after the event
    GS::UniString        pendingPaletteKey;
    bool                 isEditingInline = false;
    bool                 pendingInlineRename = false;
    std::set<GS::UniString> collapsedPaletteFolders;   // the folders shown folded, by name (this session only)
    bool IsPaletteFolderCollapsed (const GS::UniString& name) const { return collapsedPaletteFolders.count (name) > 0; }
    void TogglePaletteFolder (short row);   // a click on a folder's triangle
    GS::Array<short>     paletteSelectionAtHandle;   // the selection when the mouse came over a handle: dragging keeps only the row   // a folder made by its + is named when the panel is idle
    size_t               inlineFolderNode = 0;
    short                inlineReturnKey = 0;
    short                inlineEnterKey = 0;
    short                inlineEscapeKey = 0;

    // The widths the user dragged (#4399), kept in palette.json (PaletteState): the details column, and the list's
    // second and status columns, and My scripts' shortcut column (#4416) (the name takes what they leave); 0: the
    // automatic layout. Reset columns sets them to 0.
    short                savedDetailsWidth = 0;
    short                savedFiltersWidth = 0;   // 0: DefaultFiltersWidth
    short                savedPaletteSourceWidth = 0;     // the Palette tab's columns as dragged; 0: by the list's width
    short                savedPaletteCategoryWidth = 0;
    short                shownPaletteNameWidth = 0;       // the widths shown last, for the header's drags
    short                shownPaletteSourceWidth = 0;
    short                shownPaletteCategoryWidth = 0;
    short                layoutDepth = 0;   // layouts under way: the header's resize events then are not the user's
    short                fittedPaletteSourceWidth = 0;    // what the values need, measured once the list is made
    short                fittedPaletteCategoryWidth = 0;
    bool                 paletteSourceHidden = false;     // too narrow: the values are kept here, the cells empty
    bool                 paletteCategoryHidden = false;
    std::vector<GS::UniString> paletteSourceValues;
    std::vector<GS::UniString> paletteCategoryValues;
    short                savedSecondWidth = 0;
    short                savedStatusWidth = 0;
    short                savedShortcutWidth = 0;
    // The widths LayoutScriptListColumns gave the name, second, status and shortcut columns last (the shortcut's 0 on
    // Marketplace), which a header drag changes.
    short                shownNameWidth = 0;
    short                shownSecondWidth = 0;
    short                shownStatusWidth = 0;
    short                shownShortcutWidth = 0;

    std::vector<Script> scripts;            // the catalogue, in its order (by slug), then the installed scripts it lacks
    bool                hasCatalogue = false;
    std::time_t         catalogueTime = 0;   // when the shown catalogue was fetched
    std::vector<size_t> shownScripts;       // Marketplace: the index in scripts of each row of scriptList
    GS::UniString       selectedSlug;       // the script selected last, selected again when the list is rebuilt
    // Marketplace: every script selected with it, selected again with it when the list is rebuilt; only while it holds
    // selectedSlug (#4412).
    GS::Array<GS::UniString> selectedSlugs;
    bool                hiddenByArchicad = false;
    MarketplaceInstalls::State installs;     // installed.json
    GS::UniString       shownReadmeFolder;  // the folder whose README the browser shows; empty: none
    bool                shownLocalPageHasText = false;   // Installed: the page of a script on disk has a README, a docstring or a note

    // Installed
    LocalScriptActions       localActions;
    GS::Array<LocalScript>   localScripts;      // the Tapir Palette's list, as it was read last
    IO::Location             selectedLocalLocation;   // the script selected last, selected again when the list is rebuilt
    // Every script selected with it, selected again with it when the list is rebuilt; only while it holds
    // selectedLocalLocation, so a script selected alone (a new copy, the right-click menu's) is selected alone (#4412).
    GS::Array<IO::Location>  selectedLocalLocations;
    // The rows selected when a mouse button went down on the list, before the click changed the selection, and the
    // row it went down on: a click on the eye of a script among several selected shows or hides them all (#4412).
    GS::Array<short>         selectionBeforeClick;
    short                    clickedRow = 0;
    GS::UniString            licenceLabelText;  // the Licence label's own text
    GS::UniString            installLabelText;  // Install, the Install button's own text
    GS::UniString            keepLabelText;     // Keep this version, the check box's own text
    // The rows a window too low leaves out (Licence, then Tapir needed, then Archicad), one bit each
    unsigned                 fineRowsLeftOut = 0;
    bool                     readmeWanted = false;   // the details have a README or a long description to show
    bool                     filterClickCommand = false;     // the click on the filter list had Ctrl (Cmd) down
    bool                     noMatchRowShown = false;        // Marketplace's list shows "No scripts match these filters"
    // What Marketplace's empty list says: the catalogue being loaded, or why it could not be
    // (no copy kept either): the error and the address, with Try again on the row tryAgainRow
    bool                     catalogueLoading = false;
    bool                     catalogueTried = false;   // LoadCatalogue ran once since the window was built
    GS::UniString            catalogueError;
    GS::UniString            catalogueErrorUrl;
    short                    tryAgainRow = 0;
    // The links of the details (#4426): the author's key (AuthorKey) the author line filters by, the category's index
    // into CategoryKeys the Category row selects, and the page the licence opens; empty or -1 when it is no link.
    GS::UniString            linkedCreator;
    short                    linkedCategory = -1;
    GS::UniString            linkedLicenceUrl;
    GS::UniString            linkedSponsorUrl;
    // The sources of localScripts, in the order of the filters (see CollectLocalSources).
    GS::Array<GS::UniString> localSources;

    // The filters selected on each tab (#4429): the FilterCodes (ScriptManager.cpp) of the fixed filters, the sources
    // by their names and the categories by their index into CategoryKeys, as the codes of those change when the list
    // changes. None selected is All. Kept while the window exists.
    struct FilterSelection {
        std::vector<DGUserData>    codes;
        std::vector<GS::UniString> sources;
        std::vector<short>         categories;
    };
    FilterSelection          mineSelection;
    FilterSelection          getSelection;
    std::vector<DGUserData>  shownFilters;      // the codes of the filter list's items, the groups' All rows included
    // Marketplace's creator filter, combined with the other filters: the creators' keys (AuthorKey), none for All
    // creators; and the key of each item of the creators list and its pop-up.
    std::vector<GS::UniString> selectedCreators;
    std::vector<GS::UniString> shownCreators;
    std::vector<GS::UniString> filterCreators;   // the creators of the filter list's creators group, by code
    bool                     isFillingCreators = false;
    // The item of the filter list the mouse went down on, 0 for none, and whether Shift was down (#4429): a click on
    // a group's All row clears that group only, and a Shift-click selects a range within the group of that item.
    short                    filterClickItem = 0;
    bool                     filterClickShift = false;
    bool                     isFillingCategories = false;   // filling the filters sends no selection change here
    bool                     isFillingVersions = false;
    // The order of Marketplace's list, as the Scripts page offers them; the items of sortPopUp in this order.
    enum class SortOrder {
        Name,       // A to Z
        Category,   // by the order of the categories, then by name
        Author,     // by the author's name, then by name
        Updated,    // the newest version's day, the newest first, then by name; scripts without a day last
        Status,     // an update, New, kept, installed, then the others; then by name (#3480)
        Favourite,  // the star's header: the favourites first, then by name; no item of sortPopUp (#4412)
        Created     // the first version's day, the newest first
    };
    SortOrder                sortOrder = SortOrder::Name;
    // The Installed tab's order, by the column header clicked last (#3480).
    enum class MineSortOrder {
        Name,
        Source,
        Status,
        Shortcut,   // by the slot, the scripts on no slot last (#4416)
        Shown,      // the eye: the scripts in the palette's dropdown first, then the hidden ones (#4412)
        Favourite,  // the star: the favourites first (#4412)
        Author,     // the columns of #4433
        Updated,
        Created
    };
    MineSortOrder           mineSortOrder = MineSortOrder::Name;
    // A second click on the same column header reverses the order, on either tab.
    bool                     sortReversed = false;
    bool                     mineSortReversed = false;

    // What Undo puts back: the script uninstalled or the file deleted last, moved to removed-scripts, until another
    // one is (the folder is emptied when the window opens in the next session); after an action on several selected
    // scripts, every script it uninstalled or deleted (#4431).
    struct UndoAction {
        GS::UniString name;
        IO::Location  movedTo;
        IO::Location  movedFrom;
        bool          hasInstalled = false;
        MarketplaceInstalls::InstalledScript installed;   // its entry in installed.json, put back
        std::vector<std::pair<short, IO::Location>> slots;   // the shortcut slots it had
    };
    std::vector<UndoAction>  undo;
    bool                     hasUndo = false;
    // While an action on several scripts runs: each script it removes is added to undo, and Undo is offered once at
    // the end for all of them.
    bool                     isBatchRemoving = false;
    void AddUndo (const UndoAction& action, const GS::UniString& text);

    // Fetches the catalogue (falling back to the cached copy, see the top of the class) and fills the window.
    void LoadCatalogue ();
    // Re-reads installed.json and lists the installed scripts the catalogue lacks (see Script::inCatalogue).
    void LoadInstalls ();
    void MergeInstalledScripts ();

    const MarketplaceInstalls::InstalledScript* GetInstalled (const Script& script) const;
    const Script* FindScript (const GS::UniString& slug) const;
    // The version an installed script can be updated to: the newest version newer than the installed one that fits
    // this Archicad and Tapir and can be downloaded. nullptr when there is none, or the script is kept at its
    // version. FindUpdate: the same for any installed script (nullptr: not installed), without the window.
    const ScriptVersion* GetUpdate (const Script& script) const;
    static const ScriptVersion* FindUpdate (const Script& script, const MarketplaceInstalls::InstalledScript* installed);
    // Downloads (or for a kept built-in script copies), checks and writes the given version of the script, after
    // asking about its author. When another version of it is installed, that version's folder is removed afterwards,
    // and shown or hidden and a shortcut slot pointing at it are kept. A version other than the newest is kept: no
    // update is offered for it. False when it was not installed (the reason was shown).
    bool Install (const Script& script, const ScriptVersion& version);
    // Moves the installed script to removed-scripts and takes it out of installed.json; Undo puts it back.
    bool Uninstall (const Script& script);
    // Keep this version of a built-in script: installs a copy of it (#3047).
    void KeepBuiltIn (const LocalScript& localScript);
    void SetKept (const Script& script, bool keep);
    // Updates every installed script that has an update; true when any was updated.
    bool UpdateAll ();
    void ShowInstallError (const Script& script, bool isUpdate, const GS::UniString& reason) const;
    void ShowError (const GS::UniString& text, const GS::UniString& details = GS::EmptyUniString) const;
    // Tells the Tapir Palette which installed scripts have an update and has it list the installed scripts again;
    // called after a catalogue fetch, Install, Update, Uninstall and a change to Keep this version.
    void NotifyPalette () const;

    Tab GetCurrentTab () const;

    // The Palette tab
    std::vector<DG::Item*> GetStandardItems ();
    void EnterPaletteTab ();
    void LeavePaletteTab ();
    void EnforcePaletteTab ();   // hides again what the other tabs' refreshes showed while the Palette tab is shown
    void LayoutPaletteTab ();
    short TopTabWidth (const DG::CenterText& tab) const;
    bool HasListBar () const;           // Marketplace and Palette have buttons above their list
    short TextButtonWidth (const DG::Item& item, const GS::UniString& text, short room) const;
    void LayoutBottomLine ();           // the count, the updates, Undo, Refresh and Settings under the three parts
    void RefreshSeveralDetails ();      // the details of several selected scripts
    std::unique_ptr<ScriptManagerLogo> minimisedLogo;   // in place of the window while it is minimised
    bool                     logoHiddenByArchicad = false;
    void Minimise ();
    void Restore ();   // from the logo: the window as it was, without reading anything again
    short minimisedWidth = 0;    // its size when it was minimised
    short minimisedHeight = 0;
    bool changedWhileHidden = false;   // the scripts, while only the logo showed
    std::function<void ()>   minimise = [this] () { Minimise (); };
    bool                     minimiseInTitleBar = false;   // Windows: beside the x; else minimiseButton in the top bar
    bool                     filtersFolded = false;    // by its button
    bool                     detailsFolded = false;    // by its button
    // The search is above the filters; the filters folded, an icon button in a strip at the left of the list
    void RefreshSearchStripButton ();
    // The filters' column shows when they are not folded and the window has room for it beside the list and the details;
    // otherwise the search and Filters (n) are above the list, and Filters (n) opens the panel (Escape or a second click
    // closes it). Folding by width is not saved: widening the window brings the column back.
    bool FiltersColumnFits () const;
    bool FiltersColumnShown () const;
    short DetailsPart () const;          // the details and their margins, or their strip
    short ListRightWithoutPanel () const;
    short FiltersPanelWidth () const;
    int ActiveFilterCount () const;      // the filters chosen, for Filters (n)
    void PlaceSearchAndFilters ();       // the search, the fold button or Filters (n)
    void PlaceFilterList (short height); // the filter list in its column or the panel, or hidden
    void ClickFiltersButton ();
    void CloseFiltersPanel ();
    bool                     filtersPanelOpen = false;
    short                    filtersEscapeKey = 0;
    // Folding one makes the window narrower, opening it wider: the list keeps its width
    void FoldSideBar (bool filters);
    // The Add menu: Import a .py file... adds the chosen files as Add scripts did; Link a folder... and Link a GitHub
    // repository... do what the Settings' buttons do. Each then shows Installed, with the new script selected or
    // filtered on the new source.
    void ImportScriptFiles ();
    void LinkSource (bool isFolder);
    void ShowInstalledForAdded ();
    // A source just linked: selected in Installed's filters once its scripts are listed (a repository's come after
    // its download)
    GS::UniString          pendingSourceKey;
    void LayoutTopTab (DG::CenterText& cell, DG::IconItem& icon, short iconId, short offIconId, bool active, short x, short tabWidth);
    short LeastClientWidth () const;   // with the side bars that are open
    void KeepLeastWidth ();
    // Where the title bar has no maximise (the Mac): the window fills the usable part of its screen, or is as before
    DG::NativeRect UsableScreen () const;
    void ToggleMaximised ();
    bool IsMaximised () const;
    bool            maximised = false;      // by maximiseButton
    DG::NativePoint ownPosition;            // the window before that
    short           ownWidth = 0;
    short           ownHeight = 0;
    void SetWindowWidth (short width);
    bool settingWidth = false;   // its resize event lays nothing out: the caller does
    // The details folded: what is used most stays as a strip of icon buttons at the right of the list
    bool HasDetailsStrip () const;
    void LayoutDetailsStrip ();
    void RestoreStripTexts ();
    std::vector<DG::Button*> StripButtons ();
    std::map<const DG::Item*, GS::UniString> stripTexts;   // the words the strip's buttons have when they are not in it
    void ShowColumnMenu ();
    void ToggleColumn (short column);
    bool IsMouseOnColumnCross (short column);
    bool                     severalShown = false;      // the details show several scripts
    bool                     severalHides = true;       // severalHideButton hides them (else shows them)
    bool                     severalStars = true;       // severalFavouriteButton adds them (else removes them)
    // Where the list and the details are in this layout
    short ListLeft () const;
    short ListRight () const;
    short ListTop () const;
    short BarTop () const;       // the buttons' row above the list
    short DetailsLeft () const;
    void PlaceDetails (short firstTop, short& topEnd, short& bottomStart);
    void PlaceTopBar ();
    int FilterRowGroup (DGUserData code) const;
    bool IsDefaultFilters () const;
    void ClearFilters ();
    GS::UniString ActiveFilterNames () const;
    void RefreshFiltersToggle ();
    void EnforceStateVisibility ();
    void BackfillInstallDates ();
    bool IsPaletteRowOut (short row) const;
    bool PlaceActiveFilters (short left, short right, short textTop);
    std::vector<DG::Item*> GetPaletteHiddenItems ();
    void StartPaletteInlineRename ();
    void AddPaletteFolderAfter (short row);
    std::vector<short> GetSelectedPaletteRows (bool* hasFolder, const GS::Array<short>* from = nullptr);
    void EndPaletteInlineRename (bool apply);
    void LoadPaletteArrangement ();
    void SavePaletteArrangement ();
    GS::UniString UniquePaletteFolderName (const GS::UniString& name, size_t except) const;   // no two folders of one name
    void PlaceLooseScriptsInDefaultFolder ();   // the scripts of the top level into the folder "Scripts"
    // The columns' widths by the values they show; a column too narrow shows none
    void ForgetHiddenColumnValues ();
    void PlacePaletteName (short x, short y, short width);   // Display name, and its cross when it is renamed
    void CommitPaletteNameField ();   // the details' Palette name, for the script it was filled for
    void FitScriptListColumns ();
    void FitPaletteColumns ();
    void ShowOrHideColumnValues (DG::ListBox& list, short column, bool hide, bool* hidden, std::vector<GS::UniString>* values);
    void RefreshPaletteList (bool selectByKey, bool selectedIsFolder, const GS::UniString& selectedKey);
    void RefreshPaletteButtons ();
    const LocalScript* FindVisibleLocalScript (const GS::UniString& key) const;
    bool HandlePaletteButton (const DG::ButtonClickEvent& ev);
    void MovePaletteSelection (bool up);
    void MovePaletteSelectionTo (Int32 folderNode);   // -1: the top level
    // Whether the script's newest version (or the given version) fits the running Archicad and Tapir; reason: why
    // not, empty when it fits.
    static bool FitsThisArchicad (const Script& script, GS::UniString& reason);
    static bool FitsThisArchicad (const ScriptVersion& version, GS::UniString& reason);
    bool MatchesSearch (const Script& script, const GS::UniString& lowerCasedSearch) const;
    // New: its first version came out in the last days, or it is a script of a followed creator the user has not
    // selected yet (#3480).
    bool IsNew (const Script& script) const;
    bool IsFollowing (const Script& script) const;
    bool IsNewOfFollowed (const Script& script) const;
    // Follow or unfollow the creator of the script; their scripts of now are not New.
    void SetFollowing (const Script& script, bool follow);
    // A script of a followed creator the user selects is not New any more.
    void MarkSeen (const Script& script);
    // Marketplace acts on its selected scripts (#4412): Install / Update installs the newest version of those that are
    // not installed (when it can be downloaded and fits) and updates those that have an update; Uninstall asks once,
    // listing them, and uninstalls those that are installed.
    bool CanInstall (const Script& script) const;
    std::vector<Script> GetSelectedScripts () const;   // copies: installing rebuilds the list
    void InstallSelected ();
    void UninstallSelected ();
    // The two buttons with their numbers; a button that applies to none of the selected scripts is disabled.
    void RefreshBatchButtons ();
    // One of the Tapir palette's favourites (PaletteState): the star column and the Favourites filter (#3480).
    bool IsFavourite (const Script& script) const;
    void ToggleFavourite (short row);
    // The scripts of the current tab and search, Compatible scripts only and on Marketplace the creator included (unless
    // withCreator is false), before the filter: indexes into localScripts on Installed, into scripts on Marketplace.
    std::vector<size_t> GetScriptsOfTabAndSearch (bool withCreator = true) const;
    bool MatchesFilter (size_t index, DGUserData filter) const;
    // Several filters (#4429): within a group (sources, categories, the others) any of them, across groups all of them.
    // None is All.
    bool MatchesFilters (size_t index, const std::vector<DGUserData>& filters) const;
    bool MatchesCreators (const Script& script) const;
    std::vector<DGUserData> GetSelectedFilters () const;
    void SetSelectedFilters (const std::vector<DGUserData>& filters);
    // That one filter only, as a plain click selects it; an All row selects none.
    void SelectFilter (DGUserData filter);
    // The filters or creators selected in the list, after a click or a key there.
    void FilterListSelectionChanged ();
    void CreatorListSelectionChanged ();

    void RefreshAll ();          // the tab counts, the filters and the list
    void RefreshTabTexts ();
    void RefreshFilterList ();
    // The creators list and its pop-up, with the number of scripts of each with the search and the filter.
    void RefreshCreatorList ();
    void RefreshScriptList ();
    // Places every item for the window's size: three columns when it is wide, one column when it is narrow (docked
    // in a side panel, say).
    void LayoutItems ();
    void LayoutTabs ();
    // The rows of the details, one under the other, leaving out the hidden ones (wide layout).
    void LayoutDetails ();
    // The items that only the wide layout has room for stay hidden when the window is narrow; the right-click menu
    // has their commands.
    void ApplyNarrowVisibility ();
    void RefreshDetails ();
    void RefreshGetDetails ();
    // The Version pop-up of a catalogue script, and the Install or Update button for the version chosen in it.
    void RefreshVersions (const Script* script);
    const ScriptVersion* GetChosenVersion (const Script& script) const;
    void RefreshVersionButton (const Script* script);
    // The details' rows shared by both tabs (#4426): the author line as a link with the creator's number of scripts
    // and the version line under it, the Category row, the Archicad and Tapir rows checked against this Archicad and
    // Tapir (in the warning colour when not met), and the licence as a link to its text.
    void ShowAuthorLink (const Script& script);
    void ShowVersionState (const Script& script);
    void ShowCategory (const GS::UniString& category, bool onMine);
    void ShowRequirements (const std::vector<int>& archicadVersions, const GS::UniString& minTapirVersion);
    void ShowLicence (const GS::UniString& license);
    void ClearLinks ();
    // What a click on a link of the details does: only the creator's scripts on Marketplace (from Installed too), or
    // only the category's scripts on this tab.
    void ShowScriptsOfCreator (const GS::UniString& creator, const GS::UniString& slug);
    void ShowScriptsOfCategory (short category);
    // Shows the README and screenshots of the script in the browser; hides it when the catalogue gives no url.
    void RefreshReadme (const Script* script);
    void SetupScriptListColumns ();
    // Orders shownScripts by sortOrder, reversed with sortReversed.
    void SortShownScripts ();
    // The rank of the script's status in the Status order: an update, New, kept, installed, then the others.
    int GetStatusRank (const Script& script) const;
    void LayoutScriptListColumns ();
    // The details column's width in the wide layout: the one the user dragged, kept inside what the window leaves, else
    // the automatic one.
    short GetDetailsWidth () const;
    short GetFiltersWidth () const;
    // Writes the dragged widths to palette.json.
    void SaveWidths ();
    // Reset columns: the automatic widths of the list's columns and of the details again.
    void ResetColumns ();

    const Script* GetSelectedScript () const;
    // The catalogue's script the details show: the selected one on Marketplace, a marketplace script's on Installed.
    const Script* GetDetailsScript () const;

    // Installed
    void LoadLocalScripts ();
    // The source filters of localScripts (#4435): the families Built-in, Marketplace, Office and Personal, each followed
    // by its places (an office source, a subfolder of the custom-scripts folder, a folder or repository of config.json)
    // when it has more than one; a place's key is the family, a line break and the place.
    void CollectLocalSources ();
    void RefreshLocalScriptList ();
    void RefreshLocalDetails ();
    const LocalScript* GetSelectedLocalScript () const;
    const LocalScript* GetLocalScriptOfRow (short row) const;
    const Script* GetMarketplaceScript (const LocalScript& script) const;
    // The Run and Stop buttons and the result line of the selected script.
    void ShowRunResult ();
    void ShowLocalContextMenu (const LocalScript& script);
    void ShowAddMenu ();
    void RefreshEverything ();
    void LayoutListBottom ();
    void ShowRunResultRows ();
    void ShowShortcutBoxes (bool show);
    void LayoutFilterColumns ();
    void SyncReportLink ();
    bool CountsInAvailability (const Script& script) const;
    bool PaletteScriptMatches (const LocalScript& script, const GS::UniString& folder, int groupLeftOut);
    GS::UniString LocalAuthorName (const LocalScript& script) const;
    void RefreshPaletteFilterList ();
    void PaletteFilterSelectionChanged ();
    void MarkPaletteRowOut (short row);
    GS::UniString PageHintText () const;
    bool HandleShortcutBox (const DG::ButtonClickEvent& ev);
    void ShowUndo (const GS::UniString& text);
    void Undo ();
    void ShowInPalette (const std::vector<LocalScript>& scripts, bool show);
    // The Shortcut pop-up and the Menu name field of the selected script (#4416).
    void RefreshShortcutDetails (const LocalScript& script);
    // Puts the script on the slot (0-based; -1: on none). A slot another script holds moves to this one, and the
    // script leaves the slot it was on, as in Manage Script Shortcuts....
    void SetShortcutSlot (const LocalScript& script, short slot);
    // A click on the eye of a row of My scripts (#4412), as on a layer's eye in Archicad's Layer Settings: the script
    // switches between shown and hidden in the Tapir palette, and when it was one of several selected scripts, every
    // selected script takes its new state and they stay selected.
    void ClickEye (short row);
    void RememberLocalSelection ();
    void MakeOwnCopy (const LocalScript& script);
    void RemoveLocalScript (const LocalScript& script);   // Uninstall, Delete or Remove from list
    // reload: lists the scripts again afterwards; an action on several scripts does it once at the end.
    bool DeleteOwnFile (const LocalScript& script, bool reload = true);

    // Installed acts on its selected scripts (#4431): with several selected, the details' Update and bin buttons, the
    // star and the right-click menu apply to every selected script they fit and say how many; one that fits none is
    // disabled or left out of the menu.
    std::vector<LocalScript> GetSelectedLocalScripts () const;   // copies, in the list's order; Installed only
    bool HasSeveralLocalSelected () const;
    // What a selected script can be removed with: Uninstall (Use Tapir's version), Delete, Remove from list; 0: none.
    Int32 GetRemoveText (const LocalScript& script) const;
    const ScriptVersion* GetLocalUpdate (const LocalScript& script) const;
    // Updates every selected script that has an update; they stay selected.
    void UpdateSelectedLocal ();
    // Asks once, listing them, then uninstalls, deletes or removes from the list every selected script that can be;
    // one Undo puts back all that were uninstalled or deleted.
    void RemoveSelectedLocal ();
    // Adds the scripts to the favourites or takes them out; one already in that state is left as it is.
    void SetFavourite (const std::vector<LocalScript>& scripts, bool favourite);
    // What a click on the eye or the star of a row acts on: the row's script, or every selected script when it is one of
    // several selected, which stay selected.
    std::vector<LocalScript> GetClickedScripts (short row);
    // The right-click menu of several selected scripts: Update, Show and Hide in the palette, the favourites, Remove.
    void ShowSeveralContextMenu ();
    // Selects again the scripts given, found by their marketplace slug when an update moved them to another folder.
    void SelectLocalScriptsAgain (const std::vector<LocalScript>& scripts);
    bool                     batchUpdateShown = false;   // the details' Update button updates the selected scripts
    void NewScript ();
    void RemoveSource (const LocalScript& script);
    void ReportProblem (const LocalScript* localScript, const Script* script) const;
    static GS::Array<IO::Location> GetDroppedScripts (const DG::ListBoxDropTargetEvent& ev);
    DG::DragDrop::Effect GetDropEffect (const DG::ListBoxDropTargetEvent& ev) const;
    bool HandleLocalButton (const DG::ButtonClickEvent& ev);

    virtual void PanelCloseRequested (const DG::PanelCloseRequestEvent& ev, bool* accepted) override;
    virtual void PanelResized (const DG::PanelResizeEvent& ev) override;
    virtual void ButtonClicked (const DG::ButtonClickEvent& ev) override;
    virtual bool ListBoxSelectionChangeRequested (const DG::ListBoxMouseDownEvent& ev) override;
    virtual void ListBoxSelectionChanged (const DG::ListBoxSelectionEvent& ev) override;
    // A row of the Palette tab dragged by its handle
    virtual void ListBoxItemDragged (const DG::ListBoxDragEvent& ev) override;
    virtual void ListBoxMouseMoved (const DG::ListBoxMouseMoveEvent& ev, short* inArea) override;
    virtual void ListBoxDoubleClicked (const DG::ListBoxDoubleClickEvent& ev) override;
    virtual void PanelIdle (const DG::PanelIdleEvent& ev) override;
    virtual void PanelHotkeyPressed (const DG::PanelHotKeyEvent& ev, bool* processed) override;
    virtual void ItemFocusLost (const DG::ItemFocusEvent& ev) override;
    virtual void ListBoxContextMenuRequested (const DG::ListBoxContextMenuEvent& ev, bool* processed) override;
    virtual void ListBoxClicked (const DG::ListBoxClickEvent& ev) override;
    virtual void ListBoxMouseDown (const DG::ListBoxMouseDownEvent& ev, bool* processed) override;
    virtual void ListBoxHeaderItemClicked (const DG::ListBoxHeaderItemClickEvent& ev) override;
    // A column's border dragged in the list's header: the widths are kept (#4399).
    virtual short ListBoxHeaderItemResizeExited (const DG::ListBoxHeaderItemResizeEvent& ev) override;
    virtual void SplitterDragExited (const DG::SplitterDragEvent& ev) override;
    virtual void SplitterDoubleClicked (const DG::SplitterDoubleClickEvent& ev) override;
    // Both overloads of ListBoxDragEntered, so that whichever DG calls accepts the files.
    virtual void ListBoxDragEntered (const DG::ListBoxDropTargetEvent& ev, DG::DragDrop::Effect* effect, bool* defBehaviour) override;
    virtual void ListBoxDragEntered (const DG::ListBoxDropTargetEvent& ev, DG::DragDrop::Effect* effect, bool* defBehaviour,
        bool* rightDragMenu) override;
    virtual void ListBoxDragMoved (const DG::ListBoxDropTargetEvent& ev, DG::DragDrop::Effect* effect,
        DG::DragDrop::Feedback* denyFeedback) override;
    virtual void ListBoxDropped (const DG::ListBoxDropTargetEvent& ev, DG::DragDrop::Effect* effect) override;
    virtual void TextEditChanged (const DG::TextEditChangeEvent& ev) override;
#ifdef ServerMainVers_2700
    virtual void SearchTextChanged (const DG::SearchEditChangeEvent& ev) override;
    virtual void SearchEnded (const DG::SearchEditChangeEvent& ev) override;   // the clear button
#endif
    // The columns of the script list
    bool          IsScriptColumnVisible (short column) const;
    short         GetStoredColumnWidth (short column) const;
    void          SetStoredColumnWidth (short column, short width);
    short         GetDefaultColumnWidth (short column) const;
    GS::UniString GetColumnTitle (short column) const;
    virtual void CheckItemChanged (const DG::CheckItemChangeEvent& ev) override;
    virtual void RadioItemChanged (const DG::RadioItemChangeEvent& ev) override;
    virtual void PopUpChanged (const DG::PopUpChangeEvent& ev) override;
    virtual void StaticTextClicked (const DG::StaticTextClickEvent& ev) override;
    virtual void ImageClicked (const DG::ImageClickEvent& ev) override;
    // A row's whole summary, the versions Compatible scripts only checks, and why a greyed out button is (#3480).
    virtual void ItemToolTipRequested (const DG::ItemHelpEvent& ev, GS::UniString* toolTipText) override;

    static GSErrCode PaletteControlCallBack (Int32 paletteId, API_PaletteMessageID messageID, GS::IntPtr param);

    static const GS::Guid          paletteGuid;
    static GS::Ref<ScriptManager>  instance;

    ScriptManager ();
};
