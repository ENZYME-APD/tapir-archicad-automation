#pragma once

#include "UniString.hpp"
#include "Array.hpp"
#include "Location.hpp"

// The Tapir Palette's own state in Documents/Tapir/palette.json, next to config.json:
//   { "version": 1, "favourites": [<script path>, ...], "recent": [<script path>, ...], "selected": <script path>,
//     "followedCreators": [<creator key>, ...], "knownScripts": [<slug>, ...] }
// A script is named by its file path (IO::Location::ToPath); a marketplace script's favourite by "marketplace:<slug>"
// (FavouriteKeyOfSlug), so that it stays a favourite when it is updated to a new version folder. The Script Manager
// follows creators ("github:<login>" or "name:<name>") and keeps the marketplace scripts of followed creators it has
// shown, so that one they publish later shows as new. A missing or broken file is never an error: it reads as
// empty and is written again on the next Save.
class PaletteState
{
public:
    static constexpr Int32 FileVersion = 1;
    static constexpr UIndex MaxRecentCount = 10;

    void Load ();
    void Save () const;

    const GS::Array<GS::UniString>& Favourites () const { return favourites; }
    bool IsFavourite (const GS::UniString& scriptPath) const;
    void SetFavourite (const GS::UniString& scriptPath, bool isFavourite);

    // The last MaxRecentCount scripts run, the newest first.
    const GS::Array<GS::UniString>& Recent () const { return recent; }
    void AddRecent (const GS::UniString& scriptPath);

    static GS::UniString FavouriteKeyOfSlug (const GS::UniString& slug) { return "marketplace:" + slug; }

    const GS::Array<GS::UniString>& FollowedCreators () const { return followedCreators; }
    bool IsFollowing (const GS::UniString& creatorKey) const;
    void SetFollowing (const GS::UniString& creatorKey, bool isFollowing);

    bool IsKnownScript (const GS::UniString& slug) const;
    void AddKnownScript (const GS::UniString& slug);

    // The script selected in the palette's dropdown; empty when none was saved.
    const GS::UniString& Selected () const { return selected; }
    void SetSelected (const GS::UniString& scriptPath) { selected = scriptPath; }

    static IO::Location GetFileLocation ();

private:
    void Clear ();

    GS::Array<GS::UniString> favourites;
    GS::Array<GS::UniString> recent;
    GS::UniString selected;
    GS::Array<GS::UniString> followedCreators;
    GS::Array<GS::UniString> knownScripts;
};
