#pragma once

#include "Definitions.hpp"
#include "UniString.hpp"
#include "Thread.hpp"

#include <atomic>
#include <functional>
#include <memory>

// Looks up the latest Tapir release on GitHub.
// The lookup runs on its own thread (StartCheck) with a bounded timeout, so Archicad never waits for GitHub
// while it starts or opens a project (#798). Until the lookup completes, or when it fails, the accessors
// report the current version as the latest one, or the result of an earlier lookup when one was given
// (UseEarlierResult): the onlineChecks setting (OnlineChecks.hpp) leaves the lookup out of most starts.
class VersionChecker {
public:
    static void CreateInstance (GS::UInt16 acMainVersion);
    // Starts the lookup on a background thread. onCompleted runs on Archicad's message loop (main thread)
    // once the result is available. Does nothing when the lookup was already started.
    // includeBetas: the newest build, beta or release (the updateChannel setting), instead of the latest release.
    static void StartCheck (bool includeBetas, const std::function<void ()>& onCompleted);
    // The update channel changed: as if Archicad had just started, with nothing looked up and no earlier result.
    static void ForgetResults ();
    // Whether StartCheck started the lookup since Archicad started.
    static bool HasStarted ();
    // Whether the lookup started by StartCheck has finished (not an earlier result).
    static bool IsLookupCompleted ();

    // The latest release as an earlier lookup found it (OnlineChecks saves it): the accessors report it until
    // a lookup of this session completes.
    struct Release {
        bool          includesBetas = false;   // looked up on the Beta channel
        GS::UniString latestVersion;
        GS::UniString latestVersionName;
        GS::UniString latestVersionDownloadUrl;
        GS::UniString latestInstallerDownloadUrl;
    };
    static void UseEarlierResult (const Release& release);
    // The lookup of this session, once it completed and GitHub answered: false while it runs, and when it failed.
    static bool GetLookupResult (Release& release);
    // Called from FreeData: the checker thread posts nothing more, and what it may still use is kept alive, so
    // that quitting Archicad while GitHub has not answered yet does not call into the unloaded add-on.
    static void StopOnQuit ();

    static bool IsCheckCompleted ();
    static bool IsUsingLatestVersion ();
    static bool IsNewerVersionWithoutAddOn ();
    static const GS::UniString& LatestVersion ();
    static const GS::UniString& LatestVersionName ();
    static const GS::UniString& LatestInstallerDownloadUrl ();
    static GS::UInt16           ArchicadMainVersion ();

private:
    // Written by the checker thread before completed is set, never changed afterwards: so once completed is
    // true (acquire), the strings may be read from the main thread without a lock.
    struct Result {
        std::atomic<bool> completed { false };
        bool              includesBetas = false;   // written by StartCheck, before the thread starts
        GS::UniString     latestVersion;
        GS::UniString     latestVersionName;
        GS::UniString     latestVersionDownloadUrl;
        GS::UniString     latestInstallerDownloadUrl;
    };
    class CheckTask;

    VersionChecker (GS::UInt16 acMainVersionIn);

    static void          GetVersionFromGithub (GS::UInt16 acMainVersion, Result& result);
    static const Result* GetCompletedResult ();

private:
    GS::UInt16              acMainVersion;
    std::shared_ptr<Result> result;   // shared with the CheckTask, so the thread never writes into a destroyed object
    std::shared_ptr<Result> earlierResult;   // UseEarlierResult; never changed by the checker thread
    bool                    checkStarted = false;
    GS::Thread              checkerThread;
};
