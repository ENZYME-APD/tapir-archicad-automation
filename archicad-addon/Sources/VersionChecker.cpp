#include "VersionChecker.hpp"
#include "OwnVersion.hpp"
#include "TapirVersion.hpp"

#include "HTTP/Client/ClientConnection.hpp"
#include "HTTP/Client/Request.hpp"
#include "HTTP/Client/Response.hpp"
#include "JSON/Value.hpp"
#include "JSON/JDOMParser.hpp"
#include "IBinaryChannelUtilities.hpp"
#include "IOBinProtocolXs.hpp"
#include "IChannelX.hpp"
#include "StringConversion.hpp"
#include "MessageLoopExecutor.hpp"

#include <mutex>
#include <string>
#include <vector>

static std::unique_ptr<VersionChecker> Intance;

// The completions the checker threads posted to the message loop, and whether Archicad is closing (StopOnQuit).
// A task still queued at quit is destroyed by Archicad after this add-on is unloaded, so StopOnQuit keeps it
// alive on purpose, like TapirPalette::StopRunningScriptOnQuit does with the script output.
static std::mutex                    completedTaskMutex;
static std::vector<GS::RunnableTask> completedTasks;   // one, and one more per channel change (ForgetResults)
static bool                          quitting = false;

// Bounds how long the checker thread waits for GitHub. The lookup does not block Archicad, so the value only
// limits how long the thread lives when GitHub accepts the connection but never answers (#798).
static constexpr int VersionCheckTimeoutMs = 15 * 1000;

// Runs the GitHub lookup on the checker thread, then hands the completion back to the message loop,
// like the UIUpdaterThread of the palette does for the script output.
class VersionChecker::CheckTask : public GS::Runnable {
    GS::UInt16              acMainVersion;
    std::shared_ptr<Result> result;
    std::function<void ()>  onCompleted;

    class CompletedTask : public GS::Runnable {
        std::shared_ptr<Result> result;
        std::function<void ()>  onCompleted;
    public:
        CompletedTask (const std::shared_ptr<Result>& resultIn, const std::function<void ()>& onCompletedIn)
            : result (resultIn)
            , onCompleted (onCompletedIn)
        {
        }
        virtual void Run () override
        {
            // Not a lookup that was forgotten meanwhile (ForgetResults)
            if (Intance && Intance->result == result) {
                onCompleted ();
            }
        }
    };

public:
    CheckTask (GS::UInt16 acMainVersionIn, const std::shared_ptr<Result>& resultIn, const std::function<void ()>& onCompletedIn)
        : acMainVersion (acMainVersionIn)
        , result (resultIn)
        , onCompleted (onCompletedIn)
    {
    }

    virtual void Run () override
    {
        GetVersionFromGithub (acMainVersion, *result);
        result->completed.store (true, std::memory_order_release);
        if (onCompleted) {
            std::lock_guard<std::mutex> lock (completedTaskMutex);
            if (!quitting) {   // posted now, it would only run after the add-on has been unloaded
                completedTasks.push_back (new CompletedTask (result, onCompleted));
                GS::MessageLoopExecutor ().Execute (completedTasks.back ());
            }
        }
    }
};

void VersionChecker::CreateInstance (GS::UInt16 acMainVersion)
{
    Intance.reset (new VersionChecker (acMainVersion));
}

void VersionChecker::ForgetResults ()
{
    if (!Intance) {
        return;
    }
    const GS::UInt16 acMainVersion = Intance->acMainVersion;
    // As in StopOnQuit: never destroy the thread object of a lookup that still runs.
    if (Intance->checkStarted && !Intance->result->completed.load (std::memory_order_acquire)) {
        Intance.release ();
    }
    CreateInstance (acMainVersion);
}

void VersionChecker::StartCheck (bool includeBetas, const std::function<void ()>& onCompleted)
{
    if (!Intance || Intance->checkStarted) {
        return;
    }
    Intance->checkStarted = true;
    Intance->result->includesBetas = includeBetas;   // before the thread that reads it starts

    try {
        Intance->checkerThread = GS::Thread (new CheckTask (Intance->acMainVersion, Intance->result, onCompleted), "TapirVersionCheck");
        Intance->checkerThread.Start ();
    } catch (...) {
        // Without the thread there is no lookup: the empty result counts as "no newer version", like a failed query.
        Intance->result->completed.store (true, std::memory_order_release);
    }
}

void VersionChecker::StopOnQuit ()
{
    {
        std::lock_guard<std::mutex> lock (completedTaskMutex);
        quitting = true;
        for (const GS::RunnableTask& task : completedTasks) {
            new GS::RunnableTask (task);   // never freed: it may still be queued
        }
    }
    // A lookup still waiting for GitHub runs on in its thread: never destroy that thread's object under it.
    if (Intance && !Intance->result->completed.load (std::memory_order_acquire)) {
        Intance.release ();
    }
}

const VersionChecker::Result* VersionChecker::GetCompletedResult ()
{
    if (!Intance) {
        return nullptr;
    }
    // A lookup of this session that failed (no answer) does not hide what an earlier lookup found.
    const bool completed = Intance->result->completed.load (std::memory_order_acquire);
    if (completed && !Intance->result->latestVersion.IsEmpty ()) {
        return Intance->result.get ();
    }
    if (Intance->earlierResult != nullptr) {
        return Intance->earlierResult.get ();
    }
    return completed ? Intance->result.get () : nullptr;
}

bool VersionChecker::HasStarted ()
{
    return Intance && Intance->checkStarted;
}

bool VersionChecker::IsLookupCompleted ()
{
    return Intance && Intance->checkStarted && Intance->result->completed.load (std::memory_order_acquire);
}

void VersionChecker::UseEarlierResult (const Release& release)
{
    if (!Intance || release.latestVersion.IsEmpty ()) {
        return;
    }
    std::shared_ptr<Result> earlier = std::make_shared<Result> ();
    earlier->latestVersion = release.latestVersion;
    earlier->latestVersionName = release.latestVersionName;
    earlier->latestVersionDownloadUrl = release.latestVersionDownloadUrl;
    earlier->latestInstallerDownloadUrl = release.latestInstallerDownloadUrl;
    earlier->completed.store (true, std::memory_order_release);
    Intance->earlierResult = earlier;
}

bool VersionChecker::GetLookupResult (Release& release)
{
    if (!IsLookupCompleted () || Intance->result->latestVersion.IsEmpty ()) {
        return false;
    }
    const Result& result = *Intance->result;
    release.includesBetas = result.includesBetas;
    release.latestVersion = result.latestVersion;
    release.latestVersionName = result.latestVersionName;
    release.latestVersionDownloadUrl = result.latestVersionDownloadUrl;
    release.latestInstallerDownloadUrl = result.latestInstallerDownloadUrl;
    return true;
}

bool VersionChecker::IsCheckCompleted ()
{
    return GetCompletedResult () != nullptr;
}

bool VersionChecker::IsUsingLatestVersion ()
{
    const Result* result = GetCompletedResult ();
    if (result == nullptr) {
        return true;
    }

    // Without an Add-On for this Archicad version in the latest release there is nothing to update to.
    if (result->latestVersionDownloadUrl.IsEmpty ()) {
        return true;
    }

    return !IsNewerTapirVersion (result->latestVersion.ToCStr ().Get (), OwnTapirVersion ());
}

// True when the latest release is newer but has no Add-On for this Archicad version.
bool VersionChecker::IsNewerVersionWithoutAddOn ()
{
    const Result* result = GetCompletedResult ();
    if (result == nullptr || !result->latestVersionDownloadUrl.IsEmpty ()) {
        return false;
    }

    return IsNewerTapirVersion (result->latestVersion.ToCStr ().Get (), OwnTapirVersion ());
}

const GS::UniString& VersionChecker::LatestVersion ()
{
    const Result* result = GetCompletedResult ();
    if (result == nullptr) {
        return GS::EmptyUniString;
    }

    return result->latestVersion;
}

const GS::UniString& VersionChecker::LatestVersionName ()
{
    const Result* result = GetCompletedResult ();
    if (result == nullptr) {
        return GS::EmptyUniString;
    }

    return result->latestVersionName;
}

const GS::UniString& VersionChecker::LatestInstallerDownloadUrl ()
{
    const Result* result = GetCompletedResult ();
    if (result == nullptr) {
        return GS::EmptyUniString;
    }

    return result->latestInstallerDownloadUrl;
}

GS::UInt16 VersionChecker::ArchicadMainVersion ()
{
    if (!Intance) {
        return 0;
    }

    return Intance->acMainVersion;
}

VersionChecker::VersionChecker (GS::UInt16 acMainVersionIn)
    : acMainVersion (acMainVersionIn)
    , result (std::make_shared<Result> ())
{
}

// Reads one release of GitHub's answer: its version, the Add-On for this Archicad version and system, and the installer.
static VersionChecker::Release ReadRelease (const JSON::ObjectValueRef& releaseObject, const GS::UniString& addOnNamePart, const GS::UniString& installerName)
{
    VersionChecker::Release release;
    JSON::StringValueRef tagNameValue = GS::DynamicCast<JSON::StringValue> (releaseObject->Get ("tag_name"));
    release.latestVersion = tagNameValue->Get ();

    JSON::ArrayValueRef arrayValue;
    releaseObject->GetMandatoryMember ("assets", arrayValue);
    for (GS::UIndex i = 0; i < arrayValue->GetSize (); ++i) {
        JSON::ValueRef assetValue = arrayValue->Get (i);
        JSON::ObjectValueRef assetObject = GS::DynamicCast<JSON::ObjectValue> (assetValue);
        JSON::StringValueRef nameValue = GS::DynamicCast<JSON::StringValue> (assetObject->Get ("name"));

        GS::UniString name = nameValue->Get ();
        if (release.latestVersionDownloadUrl.IsEmpty () && name.Contains (addOnNamePart)) {
            JSON::StringValueRef downloadUrlValue = GS::DynamicCast<JSON::StringValue> (assetObject->Get ("browser_download_url"));
            release.latestVersionDownloadUrl = downloadUrlValue->Get ();
            release.latestVersionName = name;
        } else if (release.latestInstallerDownloadUrl.IsEmpty () && name == installerName) {
            JSON::StringValueRef downloadUrlValue = GS::DynamicCast<JSON::StringValue> (assetObject->Get ("browser_download_url"));
            release.latestInstallerDownloadUrl = downloadUrlValue->Get ();
        }
        if (!release.latestVersionDownloadUrl.IsEmpty () && !release.latestInstallerDownloadUrl.IsEmpty ()) {
            break;
        }
    }
    return release;
}

void VersionChecker::GetVersionFromGithub (GS::UInt16 acMainVersion, Result& result)
{
    GS::UniString namePostfix = "AC" + GS::ValueToUniString (acMainVersion);
#if defined (WINDOWS)
    namePostfix += "_Win";
    const GS::UniString installerName ("TapirInstaller_Win.exe");
#else
    namePostfix += "_Mac";
    const GS::UniString installerName ("TapirInstaller_Mac.zip");
#endif

    try {
        IO::URI::URI connectionUrl ("https://api.github.com");
        HTTP::Client::ClientConnection clientConnection (connectionUrl);
        clientConnection.SetTimeout (VersionCheckTimeoutMs);
        clientConnection.Connect ();

        // "latest" never is a beta (a pre-release). The list has the newest first, betas and releases.
        const GS::UniString path = result.includesBetas ?
            "/repos/ENZYME-APD/tapir-archicad-automation/releases?per_page=10" :
            "/repos/ENZYME-APD/tapir-archicad-automation/releases/latest";
        HTTP::Client::Request request (HTTP::MessageHeader::Method::Get, path);
        request.GetRequestHeaderFieldCollection ().Add (HTTP::MessageHeader::HeaderFieldName::UserAgent,
                "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/135.0.0.0 Safari/537.36");
        clientConnection.Send (request);

        HTTP::Client::Response response;
        JSON::JDOMParser parser;
        JSON::ValueRef parsed = parser.Parse (clientConnection.BeginReceive (response));

        if (response.GetStatusCode () == HTTP::MessageHeader::StatusCode::OK) {
            Release newest;
            if (result.includesBetas) {
                JSON::ArrayValueRef releases = GS::DynamicCast<JSON::ArrayValue> (parsed);
                for (GS::UIndex i = 0; i < releases->GetSize (); ++i) {
                    JSON::ValueRef releaseValue = releases->Get (i);
                    JSON::ObjectValueRef releaseObject = GS::DynamicCast<JSON::ObjectValue> (releaseValue);
                    const Release release = ReadRelease (releaseObject, namePostfix, installerName);
                    if (IsNewerTapirVersion (release.latestVersion.ToCStr ().Get (), newest.latestVersion.ToCStr ().Get ())) {
                        newest = release;
                    }
                }
                // A beta has no installer of its own: the latest release's installs it (--betaVersions).
                if (IsBetaTapirVersion (newest.latestVersion.ToCStr ().Get ()) && newest.latestInstallerDownloadUrl.IsEmpty ()) {
                    newest.latestInstallerDownloadUrl = GS::UniString ("https://github.com/ENZYME-APD/tapir-archicad-automation/releases/latest/download/") + installerName;
                }
            } else {
                JSON::ObjectValueRef releaseObject = GS::DynamicCast<JSON::ObjectValue> (parsed);
                newest = ReadRelease (releaseObject, namePostfix, installerName);
            }
            result.latestVersion = newest.latestVersion;
            result.latestVersionName = newest.latestVersionName;
            result.latestVersionDownloadUrl = newest.latestVersionDownloadUrl;
            result.latestInstallerDownloadUrl = newest.latestInstallerDownloadUrl;
        }

        clientConnection.Close (false);
    } catch (...) {
        // A failed or timed out query leaves the result empty, which counts as "no newer version".
    }
}
