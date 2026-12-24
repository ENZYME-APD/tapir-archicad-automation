#pragma once

// Standard C++ only, no Archicad header: tools/tests/test_online_check_rules.py compiles this file on its own.
//
// When Tapir goes online by itself: the "onlineChecks" setting of Documents/Tapir/config.json, which
// Tapir > Settings... also sets (SettingsDialog.cpp). It covers what Tapir does online without being asked: the update check at start,
// and the download of the script repositories a user added and of the marketplace catalogue at start (and again
// when the palette is opened after one that failed). What a user asks for always goes online: Check for Updates,
// Reload scripts, the Script Manager.

#include <string>

enum class OnlineChecksSetting {
    EveryStart,   // "everyStart": at every Archicad start, as Tapir did before the setting
    Daily,        // "daily": at the first start of a day, when the last check is DailyCheckIntervalSeconds old (default)
    OnRequest     // "onRequest": never by itself
};

// 20 hours, so that a start every morning checks every morning even when it is a little earlier than the day before.
constexpr double DailyCheckIntervalSeconds = 20.0 * 3600.0;

// The setting of a config.json value; anything else, an empty value included, is Daily.
OnlineChecksSetting ReadOnlineChecksSetting (const std::string& value);
const char* OnlineChecksSettingName (OnlineChecksSetting setting);

// The updateChannel key: "beta" also offers the betas, every green build of main (beta_release.yml). Anything else,
// and a file without the key, is "stable": releases only.
bool IsBetaUpdateChannel (const std::string& value);
const char* UpdateChannelName (bool isBeta);

// Whether Tapir goes online by itself now. lastCheckSeconds: when the last check succeeded, in seconds since 1970
// (0 or less: never). A last check in the future (the clock was set back) counts as old.
bool IsAutomaticOnlineCheckDue (OnlineChecksSetting setting, double lastCheckSeconds, double nowSeconds);

// Sets the top-level member key of the JSON object text to the string value, keeping the rest of the text as it is
// (its order, spacing, comments-free JSON as Tapir and people write it): the member's value is replaced when the
// object has it, else the member is added as the object's first. value and key are written as JSON strings. False,
// and result unchanged, when text is no JSON object.
bool SetTopLevelJsonString (const std::string& text, const std::string& key, const std::string& value, std::string& result);

// The same with the JSON literal true or false as the value.
bool SetTopLevelJsonBool (const std::string& text, const std::string& key, bool value, std::string& result);
