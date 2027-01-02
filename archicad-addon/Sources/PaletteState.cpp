#include "PaletteState.hpp"
#include "File.hpp"
#include "FileSystem.hpp"
#include "ObjectState.hpp"
#include "ObjectStateJSONConversion.hpp"

// Keeps the strings that are not empty, each once, in their order.
static GS::Array<GS::UniString> WithoutEmptyAndDuplicates (const GS::Array<GS::UniString>& strings)
{
    GS::Array<GS::UniString> result;
    for (const GS::UniString& str : strings) {
        if (!str.IsEmpty () && !result.Contains (str)) {
            result.Push (str);
        }
    }
    return result;
}

// A width in pixels under key; 0 when it is missing or not a sensible width.
static short ReadWidth (const GS::ObjectState& os, const char* key)
{
    Int32 value = 0;
    if (os.Contains (key) && os.Get (key, value) && value > 0 && value < 10000) {
        return static_cast<short> (value);
    }
    return 0;
}

IO::Location PaletteState::GetFileLocation ()
{
    IO::Location fileLoc;
    IO::fileSystem.GetSpecialLocation (IO::FileSystem::UserDocuments, &fileLoc);
    fileLoc.AppendToLocal (IO::Name ("Tapir"));
    fileLoc.AppendToLocal (IO::Name ("palette.json"));
    return fileLoc;
}

void PaletteState::Clear ()
{
    favourites.Clear ();
    recent.Clear ();
    hidden.Clear ();
    followedCreators.Clear ();
    knownScripts.Clear ();
    arrangement.Clear ();
    displayNames.Clear ();
    selected.Clear ();
    width = 0;
    showChanges = true;
    managerDetailsWidth = 0;
    managerFiltersWidth = 0;
    managerFiltersFolded = false;
    managerDetailsFolded = false;
    managerInstalledColumns = 0;
    managerMarketplaceColumns = 0;
    managerPaletteSourceWidth = 0;
    managerPaletteCategoryWidth = 0;
    managerSecondWidth = 0;
    managerStatusWidth = 0;
    managerShortcutWidth = 0;
}

void PaletteState::Load ()
{
    Clear ();

    const IO::Location fileLoc = GetFileLocation ();
    bool exists = false;
    if (IO::fileSystem.Contains (fileLoc, &exists) != NoError || !exists) {
        return;
    }

    // Anything unexpected in the file (not JSON, a key of another type) leaves the state empty; the next Save
    // writes the file again.
    try {
        GS::ObjectState os;
        {
            IO::File file (fileLoc);
            if (file.GetStatus () != NoError || file.Open (IO::File::ReadMode) != NoError) {
                return;
            }
            const GSErrCode err = JSON::ConvertToObjectState (file, os);
            file.Close ();
            if (err != NoError) {
                return;
            }
        }

        GS::Array<GS::UniString> readFavourites;
        GS::Array<GS::UniString> readRecent;
        GS::Array<GS::UniString> readHidden;
        GS::Array<GS::UniString> readFollowed;
        GS::Array<GS::UniString> readKnown;
        GS::UniString readSelected;
        if (os.Contains ("favourites")) {
            os.Get ("favourites", readFavourites);
        }
        if (os.Contains ("recent")) {
            os.Get ("recent", readRecent);
        }
        if (os.Contains ("hidden")) {
            os.Get ("hidden", readHidden);
        }
        if (os.Contains ("followedCreators")) {
            os.Get ("followedCreators", readFollowed);
        }
        if (os.Contains ("knownScripts")) {
            os.Get ("knownScripts", readKnown);
        }
        if (os.Contains ("selected")) {
            os.Get ("selected", readSelected);
        }
        if (os.Contains ("arrangement")) {
            os.Get ("arrangement", arrangement);   // kept as it is, "/" repeats
        }
        if (os.Contains ("displayNames")) {
            os.Get ("displayNames", displayNames);   // key, name, key, name...
            if (displayNames.GetSize () % 2 != 0) {
                displayNames.DeleteLast ();
            }
        }

        favourites = WithoutEmptyAndDuplicates (readFavourites);
        recent = WithoutEmptyAndDuplicates (readRecent);
        while (recent.GetSize () > MaxRecentCount) {
            recent.DeleteLast ();
        }
        hidden = WithoutEmptyAndDuplicates (readHidden);
        followedCreators = WithoutEmptyAndDuplicates (readFollowed);
        knownScripts = WithoutEmptyAndDuplicates (readKnown);
        selected = readSelected;
        Int32 readWidth = 0;
        if (os.Contains ("width") && os.Get ("width", readWidth) && readWidth > 0 && readWidth < 10000) {
            width = static_cast<short> (readWidth);
        }
        bool readShowChanges = true;
        if (os.Contains ("showChanges") && os.Get ("showChanges", readShowChanges)) {
            showChanges = readShowChanges;
        }
        managerDetailsWidth = ReadWidth (os, "managerDetailsWidth");
        managerFiltersWidth = ReadWidth (os, "managerFiltersWidth");
        os.Get ("managerFiltersFolded", managerFiltersFolded);
        os.Get ("managerDetailsFolded", managerDetailsFolded);
        os.Get ("managerInstalledColumns", managerInstalledColumns);
        os.Get ("managerMarketplaceColumns", managerMarketplaceColumns);
        managerPaletteSourceWidth = ReadWidth (os, "managerPaletteSourceWidth");
        managerPaletteCategoryWidth = ReadWidth (os, "managerPaletteCategoryWidth");
        managerSecondWidth = ReadWidth (os, "managerSecondWidth");
        managerStatusWidth = ReadWidth (os, "managerStatusWidth");
        managerShortcutWidth = ReadWidth (os, "managerShortcutWidth");
    } catch (...) {
        Clear ();
    }
}

void PaletteState::Save () const
{
    try {
        GS::ObjectState os;
        os.Add ("version", static_cast<Int32> (FileVersion));
        const auto& favouritesList = os.AddList<GS::UniString> ("favourites");
        for (const GS::UniString& path : favourites) {
            favouritesList (path);
        }
        const auto& recentList = os.AddList<GS::UniString> ("recent");
        for (const GS::UniString& path : recent) {
            recentList (path);
        }
        os.Add ("selected", selected);
        if (width > 0) {
            os.Add ("width", static_cast<Int32> (width));
        }
        if (!showChanges) {
            os.Add ("showChanges", false);
        }
        if (managerDetailsWidth > 0) {
            os.Add ("managerDetailsWidth", static_cast<Int32> (managerDetailsWidth));
        }
        if (managerFiltersFolded) {
            os.Add ("managerFiltersFolded", true);
        }
        if (managerDetailsFolded) {
            os.Add ("managerDetailsFolded", true);
        }
        if (managerInstalledColumns != 0) {
            os.Add ("managerInstalledColumns", managerInstalledColumns);
        }
        if (managerMarketplaceColumns != 0) {
            os.Add ("managerMarketplaceColumns", managerMarketplaceColumns);
        }
        if (managerFiltersWidth > 0) {
            os.Add ("managerFiltersWidth", static_cast<Int32> (managerFiltersWidth));
        }
        if (managerPaletteSourceWidth > 0 && managerPaletteCategoryWidth > 0) {
            os.Add ("managerPaletteSourceWidth", static_cast<Int32> (managerPaletteSourceWidth));
            os.Add ("managerPaletteCategoryWidth", static_cast<Int32> (managerPaletteCategoryWidth));
        }
        if (managerSecondWidth > 0 && managerStatusWidth > 0) {
            os.Add ("managerSecondWidth", static_cast<Int32> (managerSecondWidth));
            os.Add ("managerStatusWidth", static_cast<Int32> (managerStatusWidth));
        }
        if (managerShortcutWidth > 0) {
            os.Add ("managerShortcutWidth", static_cast<Int32> (managerShortcutWidth));
        }
        const auto& hiddenList = os.AddList<GS::UniString> ("hidden");
        for (const GS::UniString& path : hidden) {
            hiddenList (path);
        }
        const auto& followedList = os.AddList<GS::UniString> ("followedCreators");
        for (const GS::UniString& creator : followedCreators) {
            followedList (creator);
        }
        const auto& knownList = os.AddList<GS::UniString> ("knownScripts");
        for (const GS::UniString& slug : knownScripts) {
            knownList (slug);
        }
        if (!arrangement.IsEmpty ()) {
            const auto& arrangementList = os.AddList<GS::UniString> ("arrangement");
            for (const GS::UniString& entry : arrangement) {
                arrangementList (entry);
            }
        }
        if (!displayNames.IsEmpty ()) {
            const auto& namesList = os.AddList<GS::UniString> ("displayNames");
            for (const GS::UniString& entry : displayNames) {
                namesList (entry);
            }
        }

        const IO::Location fileLoc = GetFileLocation ();
        IO::Location folderLoc = fileLoc;
        folderLoc.DeleteLastLocalName ();
        IO::fileSystem.CreateFolderTree (folderLoc);

        IO::File file (fileLoc, IO::File::OnNotFound::Create);
        if (file.GetStatus () != NoError || file.Open (IO::File::WriteEmptyMode) != NoError) {
            return;
        }
        constexpr bool prettyPrint = true;
        JSON::CreateFromObjectState (os, file, prettyPrint);
        file.Close ();
    } catch (...) {
        // The state is only a convenience: a file that cannot be written is left as it is.
    }
}

// Adds the string to the list once, or takes every copy of it out; an empty string changes nothing.
static void SetContained (GS::Array<GS::UniString>& list, const GS::UniString& str, bool contained)
{
    if (str.IsEmpty ()) {
        return;
    }
    if (contained) {
        if (!list.Contains (str)) {
            list.Push (str);
        }
    } else {
        list.DeleteAll (str);
    }
}

GS::UniString PaletteState::DisplayName (const GS::UniString& scriptKey) const
{
    for (UIndex i = 0; i + 1 < displayNames.GetSize (); i += 2) {
        if (displayNames[i] == scriptKey) {
            return displayNames[i + 1];
        }
    }
    return GS::EmptyUniString;
}

void PaletteState::SetDisplayName (const GS::UniString& scriptKey, const GS::UniString& name)
{
    for (UIndex i = 0; i + 1 < displayNames.GetSize (); i += 2) {
        if (displayNames[i] == scriptKey) {
            if (name.IsEmpty ()) {
                displayNames.Delete (i, 2);
            } else {
                displayNames[i + 1] = name;
            }
            return;
        }
    }
    if (!scriptKey.IsEmpty () && !name.IsEmpty ()) {
        displayNames.Push (scriptKey);
        displayNames.Push (name);
    }
}

bool PaletteState::IsFavourite (const GS::UniString& scriptKey) const
{
    return !scriptKey.IsEmpty () && favourites.Contains (scriptKey);
}

void PaletteState::SetFavourite (const GS::UniString& scriptKey, bool isFavourite)
{
    SetContained (favourites, scriptKey, isFavourite);
}

GS::UniString PaletteState::MarketplaceKey (const GS::UniString& slug)
{
    return slug.IsEmpty () ? GS::UniString () : GS::UniString ("marketplace:") + slug;
}

bool PaletteState::IsFollowing (const GS::UniString& creatorKey) const
{
    return !creatorKey.IsEmpty () && followedCreators.Contains (creatorKey);
}

void PaletteState::SetFollowing (const GS::UniString& creatorKey, bool isFollowing)
{
    SetContained (followedCreators, creatorKey, isFollowing);
}

bool PaletteState::IsKnownScript (const GS::UniString& slug) const
{
    return !slug.IsEmpty () && knownScripts.Contains (slug);
}

void PaletteState::AddKnownScript (const GS::UniString& slug)
{
    SetContained (knownScripts, slug, true);
}

bool PaletteState::IsHidden (const GS::UniString& scriptPath) const
{
    return !scriptPath.IsEmpty () && hidden.Contains (scriptPath);
}

void PaletteState::SetHidden (const GS::UniString& scriptPath, bool isHidden)
{
    SetContained (hidden, scriptPath, isHidden);
}

void PaletteState::AddRecent (const GS::UniString& scriptPath)
{
    if (scriptPath.IsEmpty ()) {
        return;
    }
    recent.DeleteAll (scriptPath);
    recent.Insert (0, scriptPath);
    while (recent.GetSize () > MaxRecentCount) {
        recent.DeleteLast ();
    }
}
