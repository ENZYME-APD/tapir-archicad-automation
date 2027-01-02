#pragma once

#include "UniString.hpp"
#include "Array.hpp"
#include "Location.hpp"

// The Tapir Palette's own state in Documents/Tapir/palette.json, next to config.json:
//   { "version": 1, "favourites": [<script key>, ...], "recent": [<script path>, ...], "selected": <script path>,
//     "hidden": [<script path>, ...], "followedCreators": [<creator key>, ...], "knownScripts": [<slug>, ...], "width": 418,
//     "showChanges": false,
//     "managerDetailsWidth": 380, "managerSecondWidth": 160, "managerStatusWidth": 110, "managerShortcutWidth": 110 }
// A script is named by its file path (IO::Location::ToPath); a favourite marketplace script by MarketplaceKey of its
// slug instead, as its path changes with every version it is updated to (#3480). A missing or broken file is never an
// error: it reads as empty and is written again on the next Save. An older Tapir keeps the favourites, which it does
// not find by such a key, and drops the creators and the known scripts on its next Save.
class PaletteState
{
public:
    static constexpr Int32 FileVersion = 1;
    static constexpr UIndex MaxRecentCount = 10;

    void Load ();
    void Save () const;

    const GS::Array<GS::UniString>& Favourites () const { return favourites; }
    bool IsFavourite (const GS::UniString& scriptKey) const;
    void SetFavourite (const GS::UniString& scriptKey, bool isFavourite);
    // The key of a marketplace script in the favourites: "marketplace:<slug>", the same for every version of it,
    // installed or not, so that a script starred in the Script Manager's Marketplace is a favourite once it is installed.
    static GS::UniString MarketplaceKey (const GS::UniString& slug);

    // The creators of marketplace scripts the user follows in the Script Manager (#3480), by the Script Manager's
    // creator key; and the marketplace scripts of followed creators the user has seen, by slug: a script of a followed
    // creator that is not among them is New until it is selected.
    bool IsFollowing (const GS::UniString& creatorKey) const;
    void SetFollowing (const GS::UniString& creatorKey, bool isFollowing);
    bool IsKnownScript (const GS::UniString& slug) const;
    void AddKnownScript (const GS::UniString& slug);

    // The scripts hidden in the Script Manager (Show in the Tapir palette unticked): left out of the dropdown, still
    // listed in the Script Manager and run by their shortcut. A marketplace script is hidden with "enabled" in
    // installed.json instead (MarketplaceInstalls.hpp). An older Tapir ignores the key and drops it on its next Save.
    bool IsHidden (const GS::UniString& scriptPath) const;
    void SetHidden (const GS::UniString& scriptPath, bool isHidden);

    // The last MaxRecentCount scripts run, the newest first.
    const GS::Array<GS::UniString>& Recent () const { return recent; }
    void AddRecent (const GS::UniString& scriptPath);

    // The script selected in the palette's dropdown; empty when none was saved.
    const GS::UniString& Selected () const { return selected; }
    void SetSelected (const GS::UniString& scriptPath) { selected = scriptPath; }

    // The palette's width as the user dragged it; 0: as it is made.
    short Width () const { return width; }
    void SetWidth (short paletteWidth) { width = paletteWidth; }

    // The Script Manager's widths as the user dragged them (#4399): the details column, and the second and the status
    // column of its script list, and My scripts' shortcut column (#4416) (the name takes what they leave); 0: the
    // automatic layout. Reset columns sets them all to 0. An older Tapir ignores the keys and drops them on its next Save.
    short ManagerDetailsWidth () const { return managerDetailsWidth; }
    short ManagerFiltersWidth () const { return managerFiltersWidth; }
    bool IsManagerFiltersFolded () const { return managerFiltersFolded; }
    bool IsManagerDetailsFolded () const { return managerDetailsFolded; }
    short ManagerPaletteSourceWidth () const { return managerPaletteSourceWidth; }
    short ManagerPaletteCategoryWidth () const { return managerPaletteCategoryWidth; }
    short ManagerSecondWidth () const { return managerSecondWidth; }
    short ManagerStatusWidth () const { return managerStatusWidth; }
    short ManagerShortcutWidth () const { return managerShortcutWidth; }
    void SetManagerDetailsWidth (short value) { managerDetailsWidth = value; }
    void SetManagerFiltersWidth (short value) { managerFiltersWidth = value; }
    // The Script Manager's columns shown, a bit for each, on Installed and on Marketplace; 0: its own
    Int32 ManagerColumns (bool installed) const { return installed ? managerInstalledColumns : managerMarketplaceColumns; }
    void SetManagerColumns (Int32 installed, Int32 marketplace) { managerInstalledColumns = installed; managerMarketplaceColumns = marketplace; }
    void SetManagerFolded (bool filters, bool details) { managerFiltersFolded = filters; managerDetailsFolded = details; }
    void SetManagerPaletteColumnWidths (short source, short category) { managerPaletteSourceWidth = source; managerPaletteCategoryWidth = category; }
    void SetManagerColumnWidths (short second, short status, short shortcut)
    {
        managerSecondWidth = second;
        managerStatusWidth = status;
        managerShortcutWidth = shortcut;
    }

    // The order of the palette's dropdown below the favourites, as the Script Manager's Palette tab
    // arranges it: "folder:<name>" opens a folder, "/" closes it, any other string is a script key (a marketplace
    // script's MarketplaceKey, else its path). Empty: the dropdown's sections as before.
    const GS::Array<GS::UniString>& Arrangement () const { return arrangement; }
    void SetArrangement (const GS::Array<GS::UniString>& value) { arrangement = value; }

    // The name the palette shows for a script instead of its own, by the script's key (as
    // the arrangement's); empty: its own name. Kept as "displayNames": key, name, key, name...
    GS::UniString DisplayName (const GS::UniString& scriptKey) const;
    void SetDisplayName (const GS::UniString& scriptKey, const GS::UniString& name);   // empty: its own name again

    static IO::Location GetFileLocation ();

    // Whether what Tapir makes and changes lights up in the model (ModelActivity.hpp).
    bool ShowsChanges () const { return showChanges; }
    void SetShowsChanges (bool show) { showChanges = show; }

private:
    void Clear ();

    GS::Array<GS::UniString> favourites;
    GS::Array<GS::UniString> recent;
    GS::Array<GS::UniString> hidden;
    GS::Array<GS::UniString> followedCreators;
    GS::Array<GS::UniString> knownScripts;
    GS::Array<GS::UniString> arrangement;
    GS::Array<GS::UniString> displayNames;
    GS::UniString selected;
    short width = 0;
    bool showChanges = true;
    short managerDetailsWidth = 0;
    bool managerFiltersFolded = false;   // the Script Manager's side bars, folded by their buttons
    bool managerDetailsFolded = false;
    Int32 managerInstalledColumns = 0;
    Int32 managerMarketplaceColumns = 0;
    short managerFiltersWidth = 0;   // the filters' column of the Script Manager, dragged; 0: 200
    short managerPaletteSourceWidth = 0;     // the Palette tab's Source column, dragged; 0: by the list's width
    short managerPaletteCategoryWidth = 0;   // and its Category column
    short managerSecondWidth = 0;
    short managerStatusWidth = 0;
    short managerShortcutWidth = 0;
};
