#include "TapirPalette.hpp"
#include "AddOnLanguage.hpp"
#include "ToolbarReflow.hpp"
#include <set>
#include "UvManager.hpp" 
#include "ResourceIds.hpp"
#include "OfficePolicy.hpp"
#include "VersionChecker.hpp"
#include "HTTP/Client/ClientConnection.hpp"
#include "HTTP/Client/Request.hpp"
#include "HTTP/Client/Response.hpp"
#include "JSON/Value.hpp"
#include "JSON/JDOMParser.hpp"
#include "IBinaryChannelUtilities.hpp"
#include "StringConversion.hpp"
#include "FileSystem.hpp"
#include "Folder.hpp"
#include "OnExit.hpp"
#include "MessageLoopExecutor.hpp"
#include "AddOnVersion.hpp"
#include "MigrationHelper.hpp"
#include "ProjectCommands.hpp"
#include "ScriptRequirements.hpp"
#include "ScriptUIPalette.hpp"
#include "ModelActivity.hpp"
#include "ScriptManager.hpp"
#include "ScriptRunResults.hpp"
#include "MarketplaceInstalls.hpp"
#include "WebLinks.hpp"
#include "RepositoryDownloadState.hpp"
#include "BuiltInScriptsBundle.hpp"
#include "FilterPattern.hpp"
#include "OnlineChecks.hpp"
#include "AutomaticUpdateRules.hpp"
#include "RS.hpp"

#include <cerrno>
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <functional>
#include <initializer_list>
#include <map>
#include <string>
#include <utility>
#include <vector>

#if defined (WINDOWS)
#pragma warning (push)
#pragma warning (disable : 4995 4091)   // as in the DevKit's Win32ShellInterface.hpp
#include <shellapi.h>
#include <tlhelp32.h>
#pragma warning (pop)
#pragma comment (lib, "shell32.lib")
#endif

// ACAPI::UI::Menu::MenuItem (Archicad 29 and later) reads the keys of a menu item and names it in Work Environment.
#if defined (ServerMainVers_2900) && __has_include ("ACAPI/UI/Menu/MenuItem.hpp")
#include "ACAPI/UI/Menu/MenuManager.hpp"
#include "ACAPI/UI/Menu/MenuItem.hpp"
#define TAPIR_HAS_MENU_ITEM_API
#endif

#if defined (macintosh)
#include <sys/sysctl.h>
#include <libproc.h>
#include <signal.h>
#include <unistd.h>
#endif

const GS::Guid        TapirPalette::paletteGuid("{2D42DF37-222F-40CD-BA86-B3279CCA1FEE}");
GS::Ref<TapirPalette> TapirPalette::instance;
std::atomic<bool>     TapirPalette::quitting (false);
std::mutex                    TapirPalette::postedTasksMutex;
std::vector<GS::RunnableTask> TapirPalette::postedTasks;
std::vector<GS::RunnableTask> TapirPalette::finishedTasks;

// True while UpdateAddOn runs. Archicad handles its events during the installer download, so the palette's
// Run button and the shortcut slots must not start a script that the installer would then interrupt.
static bool isUpdatingAddOn = false;

// True while the palette is hidden by Archicad (APIPalMsg_HidePalette_Begin, e.g. on a tab switch or Hide All Palettes)
// and was visible before. Only then does APIPalMsg_HidePalette_End show it again: a palette the user closed stays
// closed (#1915). Showing or hiding it any other way clears it.
static bool isHiddenByArchicad = false;

// The script repositories are read from GitHub while Archicad starts, on the main thread. Without a timeout
// a connection that GitHub accepts but never answers kept Archicad from starting or opening a project (#798).
static constexpr int RepositoryRequestTimeoutMs = 15 * 1000;

// The texts of the user interface, from the localized resources (RINT/AddOn.grc, see LOCALIZATION.md)
static GS::UniString PaletteText (Int32 index)
{
    return GetLocalizedString (ID_PALETTE_STRINGS, index);
}

// The Marketplace section's texts are the Script Manager's, so ID_PALETTE_STRINGS stays as it is.
static GS::UniString MarketplaceText (Int32 index)
{
    return GetLocalizedString (ID_SCRIPT_MANAGER_STRINGS, index);
}

static GS::UniString FavouriteText (Int32 index)
{
    return GetLocalizedString (ID_PALETTE_FAVOURITE_STRINGS, index);
}

static GS::UniString EditText (Int32 index)
{
    return GetLocalizedString (ID_PALETTE_EDIT_STRINGS, index);
}

static GS::UniString UpdateText (Int32 index)
{
    return GetLocalizedString (ID_AUTOUPDATE_STRINGS, index);
}

static GS::UniString ReportText (Int32 index)
{
    return GetLocalizedString (ID_REPORT_STRINGS, index);
}

// A filter of config.json (includePattern, excludePattern, excludeFromDownloadPattern) as FilterPattern reads it.
static FilterPattern ReadFilterPattern (const GS::UniString& pattern)
{
    return FilterPattern (pattern.ToCStr ().Get ());
}

// The token of a listed script's repository as config.json has it now, found by owner, name and folder; empty when
// the repository is no longer configured. A script keeps a copy of its repository from when it was listed, and
// config.json may have changed since (edited, Share, the online-checks menu): a token taken from that copy could be
// out of date, and one read through a pointer into the config's list, as before, could be another repository's.
static GS::UniString CurrentRepositoryToken (const Config::Repository& listed)
{
    for (const Config::Repository& repo : Config::Instance ().Repositories ()) {
        if (repo.repoOwner == listed.repoOwner && repo.repoName == listed.repoName && repo.relativeLoc == listed.relativeLoc) {
            return repo.token;
        }
    }
    return GS::EmptyUniString;
}

// The Report window line for a filter of config.json that is no regular expression, which is then ignored. On the
// main thread only (ACAPI_WriteReport and the resources).
static void ReportInvalidFilterPattern (const FilterPattern& filter, const char* key, const GS::UniString& sourceName, const GS::UniString& pattern)
{
    if (!filter.IsInvalid ()) {
        return;
    }
    const GS::UniString keyName (key);
    const GS::UniString error (filter.Error ().c_str ());
    ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_INVALID_FILTER_PATTERN), false,
        keyName.ToPrintf (), sourceName.ToPrintf (), pattern.ToPrintf (), error.ToPrintf ());
}

// Report window lines of the repository download thread (StartRepositoryDownload). ACAPI_WriteReport and the
// resources are used on the main thread only, so the thread collects its lines and the main thread writes them.
using DeferredReports = std::vector<std::function<void ()>>;

static UShort GetConnectionPort ()
{
    UShort portNumber;
    ACAPI_Command_GetHttpConnectionPort (&portNumber);
    return portNumber;
}

// Builds a UniString from the raw bytes of a script's output, replacing invalid UTF-8
// sequences with '?'. GSRoot's UTF-8 assert (Unicode.cpp:343) must never fire: its report
// path converts the same bad string again and can recurse into a stack overflow that kills
// Archicad (WER 0xc00000fd in GSRoot.dll). Script output is not always valid UTF-8: Python
// writes to a pipe in the system code page (for example cp932 tracebacks on Japanese
// Windows), and a multi-byte character can be split at a read-chunk boundary.
static GS::UniString SafeUTF8String (const char* bytes, GS::USize size)
{
    std::string clean;
    clean.reserve (size);
    GS::USize i = 0;
    while (i < size) {
        const unsigned char c = static_cast<unsigned char> (bytes[i]);
        // Well-formed sequences as in Table 3-7 of the Unicode Standard: the lead byte gives
        // the length, and the range of the second byte also excludes overlong encodings,
        // UTF-16 surrogates and code points above U+10FFFF.
        GS::USize seqLen = 0;
        unsigned char secondMin = 0x80;
        unsigned char secondMax = 0xBF;
        if (c < 0x80) {
            seqLen = 1;
        } else if (c >= 0xC2 && c <= 0xDF) {
            seqLen = 2;
        } else if (c >= 0xE0 && c <= 0xEF) {
            seqLen = 3;
            if (c == 0xE0) {
                secondMin = 0xA0;
            } else if (c == 0xED) {
                secondMax = 0x9F;
            }
        } else if (c >= 0xF0 && c <= 0xF4) {
            seqLen = 4;
            if (c == 0xF0) {
                secondMin = 0x90;
            } else if (c == 0xF4) {
                secondMax = 0x8F;
            }
        }
        bool valid = seqLen > 0 && i + seqLen <= size;
        for (GS::USize j = 1; valid && j < seqLen; ++j) {
            const unsigned char next = static_cast<unsigned char> (bytes[i + j]);
            valid = (j == 1) ? (next >= secondMin && next <= secondMax) : ((next & 0xC0) == 0x80);
        }
        if (valid) {
            clean.append (bytes + i, seqLen);
            i += seqLen;
        } else {
            clean.push_back ('?');
            ++i;
        }
    }
    return GS::UniString (clean.c_str (), static_cast<GS::USize> (clean.size ()), CC_UTF8);
}

static IO::Location GetTapirTemporaryFolder ()
{
    IO::Location tempFolder;
    IO::fileSystem.GetSpecialLocation (IO::FileSystem::TemporaryFolder, &tempFolder);
    tempFolder.AppendToLocal (IO::Name ("Tapir"));
    return tempFolder;
}

// The downloaded content is kept as raw bytes and written to disk unchanged.
// The repositories may contain binary files (images, pdf, zip, ...) next to the
// scripts, and those bytes are not valid UTF-8: converting them through
// GS::UniString corrupted the files and triggers a GSRoot assert in Archicad 30.
static bool SaveBuiltInScript (const IO::Location& baseFolderLoc, const IO::RelativeLocation& relLoc, const std::vector<char>& content)
{
    IO::Location fileLoc = baseFolderLoc;
    fileLoc.AppendToLocal (relLoc);

    IO::Location folderToCreate = fileLoc;
    folderToCreate.DeleteLastLocalName ();

    IO::fileSystem.CreateFolderTree (folderToCreate);

    IO::File file (fileLoc, IO::File::OnNotFound::Create);
    if (file.Open (IO::File::WriteEmptyMode) != NoError) {
        return false;
    }

    if (!content.empty () && file.WriteBin (content.data (), (GS::USize) content.size ()) != NoError) {
        return false;
    }

    return file.Close () == NoError;
}

static std::vector<char> ReadAllBytes (GS::IBinaryChannel& channel)
{
    constexpr GS::USize BufferSize = 16 * 1024;
    std::vector<char> bytes;
    char buffer[BufferSize];

    try {
        while (true) {
            const GS::USize bytesRead = channel.Read (buffer, BufferSize);
            if (bytesRead == 0) {
                break;
            }
            bytes.insert (bytes.end (), buffer, buffer + bytesRead);
        }
    } catch (const GS::Exception&) {
        // End of input: the channel signalled it with an exception instead of returning 0.
    }

    return bytes;
}

// The body of the file at fileDownloadUrl, and the HTTP status code of the answer. Only a 200 answer is the file:
// any other (e.g. 429 or 403 when GitHub limits the requests) is a page about the error.
static std::vector<char> DownloadFileContent (const GS::UniString& fileDownloadUrl, const std::map<GS::UniString, GS::UniString>& headers, int& statusCode)
{
    IO::URI::URI connectionUrl (fileDownloadUrl);
    HTTP::Client::ClientConnection clientConnection (connectionUrl);
    clientConnection.SetTimeout (RepositoryRequestTimeoutMs);
    clientConnection.Connect ();

    HTTP::Client::Request getRequest (HTTP::MessageHeader::Method::Get, "");

    getRequest.GetRequestHeaderFieldCollection ().Add (HTTP::MessageHeader::HeaderFieldName::UserAgent,
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/54.0.2840.99 Safari/537.36");
    for (const auto& kv : headers) {
        getRequest.GetRequestHeaderFieldCollection ().Add(kv.first, kv.second);
    }
    clientConnection.Send (getRequest);

    HTTP::Client::Response response;
    std::vector<char> body = ReadAllBytes (clientConnection.BeginReceive (response));
    statusCode = static_cast<int> (response.GetStatusCode ());

    clientConnection.FinishReceive ();
    clientConnection.Close (false);

    return body;
}

// Splits "https://host/path?query" into "https://host" and "/path?query".
static bool SplitUrl (const GS::UniString& url, GS::UniString& origin, GS::UniString& pathAndQuery)
{
    const UIndex schemeEnd = url.FindFirst (GS::UniString ("://"));
    if (schemeEnd == MaxUIndex) {
        return false;
    }

    const UIndex pathStart = url.FindFirst (GS::UniChar ('/'), schemeEnd + 3);
    if (pathStart == MaxUIndex) {
        origin = url;
        pathAndQuery = "/";
        return true;
    }

    origin = GS::UniString (url.GetSubstring (0, pathStart));
    pathAndQuery = GS::UniString (url.GetSubstring (pathStart, url.GetLength () - pathStart));
    return true;
}

// Resolves the Location header of a redirect that origin + pathAndQuery answered with.
static GS::UniString ResolveRedirectLocation (const GS::UniString& location, const GS::UniString& origin, const GS::UniString& pathAndQuery)
{
    if (location.BeginsWith (GS::UniString ("https://")) || location.BeginsWith (GS::UniString ("http://"))) {
        return location;
    }
    if (location.BeginsWith (GS::UniString ("//"))) {
        return GS::UniString (origin.GetSubstring (0, origin.FindFirst (GS::UniChar (':')) + 1)) + location;
    }
    if (location.BeginsWith (GS::UniChar ('/'))) {
        return origin + location;
    }

    // Relative to the folder of the requested path
    UIndex pathEnd = pathAndQuery.FindFirst (GS::UniChar ('?'));
    if (pathEnd == MaxUIndex) {
        pathEnd = pathAndQuery.GetLength ();
    }
    const GS::UniString path (pathAndQuery.GetSubstring (0, pathEnd));
    return origin + GS::UniString (path.GetSubstring (0, path.FindLast (GS::UniChar ('/')) + 1)) + location;
}

static GS::UniString GetExceptionText (const GS::Exception& exception)
{
    return exception.GetMessage ().IsEmpty () ? GS::UniString (exception.GetName ()) : exception.GetMessage ();
}

// The body may end with an exception instead of a 0 byte read (see ReadAllBytes). Such an exception counts
// as the end of the body only when the response has a Content-Length: the length check in DownloadBinaryFile
// then tells a complete body from one that stopped early. Without a Content-Length nothing can tell them apart,
// so the exception is passed on and a dropped connection is reported instead of accepted as a complete file.
// The text of a swallowed exception is kept in readError, so an incomplete download can tell why it stopped.
static USize ReadBodyChunk (GS::IBinaryChannel& channel, char* buffer, USize bufferSize, bool hasContentLength, GS::UniString& readError)
{
    try {
        return channel.Read (buffer, bufferSize);
    } catch (const GS::Exception& e) {
        if (!hasContentLength) {
            throw;
        }
        readError = GetExceptionText (e);
        return 0;
    }
}

enum class DownloadResult {
    Succeeded,
    Failed,
    Cancelled
};

// Receives the downloaded size and the total size (0 when unknown); returns false to cancel the download.
using DownloadProgressCallback = std::function<bool (GS::UInt64 downloadedSize, GS::UInt64 totalSize)>;

// A text made later, on the main thread: a download on its own thread does not read the add-on's resources.
using DeferredText = std::function<GS::UniString ()>;

// Downloads a binary file (e.g. a release asset). Redirects are followed here instead of by the client,
// so the signed query string of the redirect target is sent exactly as received on every Archicad version.
static DownloadResult DownloadBinaryFile (const GS::UniString& fileDownloadUrl, const IO::Location& fileLoc, const DownloadProgressCallback& progress, DeferredText& error)
{
    constexpr int maxRedirectCount = 10;
    GS::UniString url = fileDownloadUrl;
    try {
        for (int redirectCount = 0; redirectCount <= maxRedirectCount; ++redirectCount) {
            GS::UniString origin;
            GS::UniString pathAndQuery;
            if (!SplitUrl (url, origin, pathAndQuery)) {
                error = [url] () { return GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_ERROR_INVALID_URL), url.ToPrintf ()); };
                return DownloadResult::Failed;
            }
            // Lets the user cancel before every connection, the redirect hops included
            if (!progress (0, 0)) {
                return DownloadResult::Cancelled;
            }

            const IO::URI::URI connectionUrl (origin);
            HTTP::Client::ClientConnection clientConnection (connectionUrl);
            clientConnection.SetFollowRedirect (false);
            clientConnection.SetTimeout (60000); // 60 seconds
            clientConnection.Connect ();

            HTTP::Client::Request getRequest (HTTP::MessageHeader::Method::Get, pathAndQuery);
            getRequest.GetRequestHeaderFieldCollection ().Add (HTTP::MessageHeader::HeaderFieldName::UserAgent, "Tapir-Archicad-AddOn/" ADDON_VERSION);
            clientConnection.Send (getRequest);

            HTTP::Client::Response response;
            HTTP::Encoding::BodyIBinaryChannel& body = clientConnection.BeginReceive (response);
            // Closing the connection, also in its destructor, first reads the rest of the body: after Cancel the rest of
            // the installer, after a dropped connection until the timeout. So it is aborted unless it was closed normally.
            GS::OnExit abortConnection ([&clientConnection] () {
                try {
                    clientConnection.Abort ();
                } catch (...) {
                }
            });
            const int statusCode = static_cast<int> (response.GetStatusCode ());
            if (statusCode == 301 || statusCode == 302 || statusCode == 303 || statusCode == 307 || statusCode == 308) {
                const GS::UniString location = response.GetResponseHeaderFieldCollection ().GetHeaderValue (HTTP::MessageHeader::HeaderFieldName::Location);
                clientConnection.FinishReceive ();
                clientConnection.Close (false);
                abortConnection.Deactivate ();
                if (location.IsEmpty ()) {
                    error = [origin] () { return GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_ERROR_REDIRECT_NO_LOCATION), origin.ToPrintf ()); };
                    return DownloadResult::Failed;
                }
                url = ResolveRedirectLocation (location, origin, pathAndQuery);
                continue;
            }
            if (statusCode != 200) {
                error = [statusCode, origin] () { return GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_ERROR_HTTP_STATUS), statusCode, origin.ToPrintf ()); };
                return DownloadResult::Failed;
            }

            GS::UInt64 contentLength = 0;
            const bool hasContentLength = response.GetResponseHeaderFieldCollection ().GetContentLength (contentLength);
            const GS::UInt64 totalSize = hasContentLength ? contentLength : 0;

            GS::UInt64 writtenSize = 0;
            GS::UniString readError;
            {
                IO::File file (fileLoc, IO::File::OnNotFound::Create);
                if (file.GetStatus () != NoError || file.Open (IO::File::WriteEmptyMode) != NoError) {
                    GS::UniString filePath;
                    fileLoc.ToPath (&filePath);
                    error = [filePath] () { return GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_ERROR_CANNOT_WRITE), filePath.ToPrintf ()); };
                    return DownloadResult::Failed;
                }

                std::vector<char> buffer (64 * 1024);
                USize readSize = ReadBodyChunk (body, buffer.data (), static_cast<USize> (buffer.size ()), hasContentLength, readError);
                while (readSize > 0) {
                    if (file.WriteBin (buffer.data (), readSize) != NoError) {
                        error = [] () { return UpdateText (ID_AUTOUPDATE_ERROR_WRITE_FAILED); };
                        return DownloadResult::Failed;
                    }
                    writtenSize += readSize;
                    if (!progress (writtenSize, totalSize)) {
                        return DownloadResult::Cancelled;
                    }
                    readSize = ReadBodyChunk (body, buffer.data (), static_cast<USize> (buffer.size ()), hasContentLength, readError);
                }
                if (file.Close () != NoError) {
                    error = [] () { return UpdateText (ID_AUTOUPDATE_ERROR_WRITE_FAILED); };
                    return DownloadResult::Failed;
                }
            }

            if (hasContentLength && contentLength != writtenSize) {
                error = [readError] () {
                    GS::UniString text = UpdateText (ID_AUTOUPDATE_ERROR_INCOMPLETE);
                    if (!readError.IsEmpty ()) {
                        text += " " + readError;
                    }
                    return text;
                };
                return DownloadResult::Failed;
            }
            if (writtenSize == 0) {
                error = [] () { return UpdateText (ID_AUTOUPDATE_ERROR_EMPTY); };
                return DownloadResult::Failed;
            }

            // The file is complete, so an error while closing the connection (e.g. after the body ended with an exception) does not matter.
            try {
                clientConnection.FinishReceive ();
                clientConnection.Close (false);
                abortConnection.Deactivate ();
            } catch (const GS::Exception&) {
            }
            return DownloadResult::Succeeded;
        }
        error = [] () { return UpdateText (ID_AUTOUPDATE_ERROR_TOO_MANY_REDIRECTS); };
    } catch (const GS::Exception& e) {
        const GS::UniString text = GetExceptionText (e);
        error = [text] () { return text; };
    } catch (...) {
        error = [] () { return UpdateText (ID_AUTOUPDATE_ERROR_UNEXPECTED); };
    }

    return DownloadResult::Failed;
}

static std::string ToUtf8String (const GS::UniString& text)
{
    return std::string (text.ToCStr (0, MaxUSize, CC_UTF8).Get ());
}

static GS::UniString FromUtf8String (const std::string& text)
{
    return GS::UniString (text.c_str (), CC_UTF8);
}

// One entry of the listing of a folder of a GitHub repository.
struct GitHubEntry {
    GS::UniString path;          // in the repository
    bool          isFolder = false;
    std::string   sha;           // the git tree of a folder, the git blob of a file
    GS::UniString downloadUrl;   // of a file
};

enum class GitHubListing { Listed, NotModified, Failed };

// Lists one folder of a GitHub repository (the repository's relativeLoc when folderPath is empty) into entries, and
// gives the ETag of the answer. With ifNoneMatch, the ETag of an earlier listing of the folder, GitHub answers 304
// Not Modified, with no listing, when nothing below the folder changed. Failed: the folder could not be listed (no
// connection yet, a timeout, GitHub's limit of unauthenticated requests, an answer that is not a listing), and the
// caller keeps the files it downloaded before (#2731). The answer is read as bytes, as the files are (ReadAllBytes,
// which also takes an exception at the end of the body as its end), and parsed afterwards. Runs on the repository
// download thread: its Report window lines go to reports, and it sends no request once cancelled is set (Archicad
// is closing). counts gets the request and the size of its answer.
static GitHubListing ListGitHubFolder (
    const Config::Repository& repository,
    const GS::UniString& folderPath,
    const std::string& ifNoneMatch,
    std::vector<GitHubEntry>& entries,
    std::string& etag,
    RepositoryDownloadCounts& counts,
    DeferredReports& reports,
    const std::atomic<bool>& cancelled)
{
    entries.clear ();
    etag.clear ();
    if (cancelled) {
        return GitHubListing::Failed;
    }
    ++counts.listRequests;
    const GS::UniString repoOwner = repository.repoOwner;
    const GS::UniString repoName = repository.repoName;

    try {
        IO::URI::URI connectionUrl ("https://api.github.com");
        HTTP::Client::ClientConnection clientConnection (connectionUrl);
        clientConnection.SetTimeout (RepositoryRequestTimeoutMs);
        clientConnection.Connect ();

        const GS::UniString& relativeLocation = folderPath.IsEmpty () ? repository.relativeLoc : folderPath;
        HTTP::Client::Request request (HTTP::MessageHeader::Method::Get, "/repos/" + repository.repoOwner + "/" + repository.repoName + "/contents/" + relativeLocation);
        request.GetRequestHeaderFieldCollection ().Add (HTTP::MessageHeader::HeaderFieldName::UserAgent,
            "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/135.0.0.0 Safari/537.36");
        request.GetRequestHeaderFieldCollection ().Add ("Accept", "application/vnd.github+json");
        if (!repository.token.IsEmpty ()) {
            request.GetRequestHeaderFieldCollection ().Add ("Authorization", "Bearer " + repository.token);
        }
        if (!ifNoneMatch.empty ()) {
            request.GetRequestHeaderFieldCollection ().Add ("If-None-Match", FromUtf8String (ifNoneMatch));
        }
        clientConnection.Send (request);

        HTTP::Client::Response response;
        const std::vector<char> body = ReadAllBytes (clientConnection.BeginReceive (response));
        const int statusCode = static_cast<int> (response.GetStatusCode ());
        clientConnection.FinishReceive ();
        clientConnection.Close (false);
        counts.bytes += static_cast<std::uint64_t> (body.size ());

        const auto& responseHeaders = response.GetResponseHeaderFieldCollection ();
        for (UIndex i = 0; i < responseHeaders.GetSize (); ++i) {
            const auto* field = responseHeaders.GetHeaderField (i);
            if (field != nullptr && field->NameIsEqual (GS::UniString ("ETag"))) {
                etag = ToUtf8String (field->GetValues ());
            }
        }

        if (statusCode == 304 && !ifNoneMatch.empty ()) {
            ++counts.notModified;
            return GitHubListing::NotModified;
        }
        if (statusCode != 200) {
            reports.push_back ([=] () {
                ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_LIST_FAILED_WITH_STATUS), false, repoOwner.ToPrintf (), repoName.ToPrintf (), statusCode);
            });
            return GitHubListing::Failed;
        }

        JSON::ArrayValueRef arrayValue;
        if (!body.empty ()) {
            const GS::UniString text (body.data (), static_cast<GS::USize> (body.size ()), CC_UTF8);
            JSON::JDOMStringParser parser;
            arrayValue = GS::DynamicCast<JSON::ArrayValue> (parser.Parse (text));
        }
        if (arrayValue == nullptr) {
            reports.push_back ([=] () {
                ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_LIST_FAILED), false, repoOwner.ToPrintf (), repoName.ToPrintf ());
            });
            return GitHubListing::Failed;
        }

        arrayValue->Enumerate ([&] (const JSON::ValueRef& assetValue) {
            JSON::ObjectValueRef objectValue = GS::DynamicCast<JSON::ObjectValue> (assetValue);
            if (objectValue == nullptr) {
                return;
            }
            JSON::StringValueRef typeValue = GS::DynamicCast<JSON::StringValue> (objectValue->Get ("type"));
            JSON::StringValueRef pathValue = GS::DynamicCast<JSON::StringValue> (objectValue->Get ("path"));
            if (typeValue == nullptr || pathValue == nullptr) {
                return;
            }
            GitHubEntry entry;
            entry.path = pathValue->Get ();
            JSON::StringValueRef shaValue = GS::DynamicCast<JSON::StringValue> (objectValue->Get ("sha"));
            if (shaValue != nullptr) {
                entry.sha = ToUtf8String (shaValue->Get ());
            }
            if (typeValue->Get () == "dir") {
                entry.isFolder = true;
            } else {
                // download_url is null for a submodule, which has nothing to download
                JSON::StringValueRef downloadUrlValue = GS::DynamicCast<JSON::StringValue> (objectValue->Get ("download_url"));
                if (downloadUrlValue == nullptr) {
                    return;
                }
                entry.downloadUrl = downloadUrlValue->Get ();
            }
            entries.push_back (entry);
        });
        return GitHubListing::Listed;
    } catch (const GS::Exception& e) {
        const GS::UniString errorText = GetExceptionText (e);
        reports.push_back ([=] () {
            ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_LIST_FAILED_WITH_ERROR), false, repoOwner.ToPrintf (), repoName.ToPrintf (), errorText.ToPrintf ());
        });
    } catch (...) {
        reports.push_back ([=] () {
            ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_LIST_FAILED), false, repoOwner.ToPrintf (), repoName.ToPrintf ());
        });
    }
    entries.clear ();
    return GitHubListing::Failed;
}

TapirPalette::TapirPalette ()
    : DG::Palette (GetLocalizedResModule (), ID_PALETTE, ACAPI_GetOwnResModule (), paletteGuid)
    , tapirButton (GetReference (), 1)
    , scriptSelectionPopUp (GetReference (), 2)
    , runScriptButton (GetReference (), 3)
    , favouriteButton (GetReference (), ID_PALETTE_FAVOURITE_BUTTON)
    , scriptManagerButton (GetReference (), ID_PALETTE_SCRIPTMANAGER_BUTTON)
    , moreButton (GetReference (), ID_PALETTE_MORE_BUTTON)
    , editButton (GetReference (), ID_PALETTE_EDIT_BUTTON)
    , progressTextItem (GetReference (), ID_PALETTE_PROGRESS_TEXT)
    , progressStopItem (GetReference (), ID_PALETTE_PROGRESS_RING)
    , resizeHandleItem (GetReference (), ID_PALETTE_RESIZE_HANDLE)
{
    Attach (*this);
    AttachToAllItems (*this);
    AttachProgressDrawer ();
    AttachResizeHandle ();
    // Like the pop-ups of Archicad's Info Box: the name from the left, with no icon.
    scriptSelectionPopUp.SetButtonType (UC::Popup::TextOnly);
    scriptSelectionPopUp.SetTextAlignment (UC::Popup::LeftAligned);

    paletteState.Load ();
    paletteState.SetSelected (GS::EmptyUniString);   // Archicad starts with no script chosen: the list says Tapir
    LoadScriptsToPopUp ();
    StartRepositoryDownload (true);

    SetRunButtonIcon ();

    BeginEventProcessing ();
}

TapirPalette::~TapirPalette ()
{
    DetachProgressDrawer ();
    DetachResizeHandle ();
    DetachFromAllItems (*this);
    EndEventProcessing ();
}

bool TapirPalette::HasInstance ()
{
    return instance != nullptr;
}

TapirPalette& TapirPalette::Instance ()
{
    if (!HasInstance ()) {
        instance = new TapirPalette ();
    }
    return *instance;
}

void TapirPalette::StopRunningScriptOnQuit ()
{
    if (!HasInstance ()) {
        return;
    }
    // The output reader checks this before it touches the process or posts anything to the message loop: a task
    // posted now would only run after the add-on has been unloaded.
    quitting = true;
    // Every running script ends, with the processes it started; then each output reader is given up to 2 seconds.
    TapirPalette& palette = Instance ();
    for (const std::unique_ptr<RunningScript>& script : palette.runningScripts) {
        if (!script->ended) {
            try {
                palette.KillScript (*script, false);
            } catch (...) {
            }
        }
    }
    for (const std::unique_ptr<RunningScript>& script : palette.runningScripts) {
        script->executor.Wait (GS::Timeout (0, 0, 2));
    }
    StopRepositoryDownloadOnQuit ();

    // Output posted while Archicad was already closing is still queued, and the message loop does not run it any
    // more: Archicad would destroy those tasks after this add-on is unloaded and crash in their destructors. Keep
    // them alive on purpose (never freed), so that discarding them later does not call into the unloaded add-on.
    std::lock_guard<std::mutex> lock (postedTasksMutex);
    finishedTasks.clear ();
    if (!postedTasks.empty ()) {
        new std::vector<GS::RunnableTask> (std::move (postedTasks));
        postedTasks.clear ();
    }
}

void TapirPalette::Release ()
{
    if (!HasInstance ()) {
        return;
    }
    // An output reader that did not stop in StopRunningScriptOnQuit still uses its script and the palette:
    // keep them alive on purpose (never freed) rather than destroying its executor under the running thread.
    for (const std::unique_ptr<RunningScript>& script : instance->runningScripts) {
        if (!script->executor.Wait (GS::Timeout (0, 0, 0, 0))) {
            new GS::Ref<TapirPalette> (instance);
            break;
        }
    }
    instance = nullptr;
}

void TapirPalette::KeepPostedTask (const GS::RunnableTask& task)
{
    std::lock_guard<std::mutex> lock (postedTasksMutex);
    finishedTasks.clear ();
    postedTasks.push_back (task);
}

void TapirPalette::ForgetPostedTask (const GS::Runnable* task)
{
    std::lock_guard<std::mutex> lock (postedTasksMutex);
    for (auto it = postedTasks.begin (); it != postedTasks.end (); ++it) {
        if (it->operator-> () == task) {
            finishedTasks.push_back (*it);
            postedTasks.erase (it);
            return;
        }
    }
}

void TapirPalette::Show ()
{
    isHiddenByArchicad = false;
    DG::Palette::Show ();
    // Shown again from the menu it gets no PanelOpened, and Archicad may give it its kept size again (#4417).
    FitPaletteToItemsForAWhile ();
    SetMenuItemCheckedState (true);
}

void TapirPalette::Hide ()
{
    isHiddenByArchicad = false;
    ModelActivity::PutOut ();   // no timer would
    DG::Palette::Hide ();
    SetMenuItemCheckedState (false);
}

static void SetMenuItemChecked (short menuResID, short itemIndex, bool isChecked)
{
    API_MenuItemRef    itemRef = {};
    GSFlags            itemFlags = {};

    itemRef.menuResID = menuResID;
    itemRef.itemIndex = itemIndex;

    ACAPI_MenuItem_GetMenuItemFlags (&itemRef, &itemFlags);
    if (isChecked)
        itemFlags |= API_MenuItemChecked;
    else
        itemFlags &= ~API_MenuItemChecked;
    ACAPI_MenuItem_SetMenuItemFlags (&itemRef, &itemFlags);
}

void TapirPalette::SetMenuItemCheckedState (bool isChecked)
{
    SetMenuItemChecked (ID_ADDON_MENU_FOR_PALETTE, ID_ADDON_MENU_PALETTE, isChecked);
}

void TapirPalette::PanelCloseRequested (const DG::PanelCloseRequestEvent&, bool* accepted)
{
    Hide ();
    *accepted = true;
}

void TapirPalette::PanelOpened (const DG::PanelOpenEvent&)
{
    // First the window fits what is in it, whatever size Archicad kept for it (#4417), then the saved width.
    FitPaletteToItemsForAWhile ();
    // Only now: a palette that opens docked gets the width it is made with.
    if (paletteState.Width () > 0) {
        SetPaletteWidth (paletteState.Width ());
    }

    // A repository that could not be listed while Archicad started (no network yet, a timeout, GitHub's limit of
    // requests) is listed again the first time the palette is opened, instead of only by "Reload scripts..." (#2731).
    // The download runs in the background: the list is updated when it is done.
    if (repositoryListingFailed && !repositoryListingRetried) {
        repositoryListingRetried = true;
        StartRepositoryDownload (true);
    }

    AddScriptsFromPreferences ();
    RebuildScriptPopUp (GetSavedSelection ());
    RefreshScriptListShortcutLabels ();
    SetRunButtonIcon ();
}

static void OpenWebpage (const GS::UniString& webpage)
{
    const GS::UniString command = GS::UniString::Printf (
        "%s %T",
#ifdef WINDOWS
        "start",
#else
        "open",
#endif
        webpage.ToPrintf ());
    system (command.ToCStr ().Get ());
}

static void OpenFileInExplorer (const IO::Location& file)
{
    IO::Location folderLoc = file;
    folderLoc.DeleteLastLocalName ();

    GS::UniString pathStr;
    folderLoc.ToPath (&pathStr);
    const GS::UniString command = GS::UniString::Printf (
        "%s %T",
#ifdef WINDOWS
        "explorer",
#else
        "open",
#endif
        pathStr.ToPrintf ());
    system (command.ToCStr ().Get ());
}

// Opens a folder in Explorer or the Finder, for the Script Manager's Scripts folder button (#3048). Windows: the
// folder's "open" verb, which takes a path with spaces as it is. macOS: open, the path in single quotes.
static void OpenFolderInExplorer (const IO::Location& folder)
{
    GS::UniString path;
    folder.ToPath (&path);
    if (path.IsEmpty ()) {
        return;
    }
#if defined (WINDOWS)
    // The UStr object owns the UTF-16 string, it must live until ShellExecuteW returns
    const auto pathUStr = path.ToUStr ();
    ShellExecuteW (nullptr, L"open", reinterpret_cast<LPCWSTR> (pathUStr.Get ()), nullptr, nullptr, SW_SHOWNORMAL);
#else
    GS::UniString quotedPath = path;
    quotedPath.ReplaceAll ("'", "'\\''");
    const GS::UniString command = "open '" + quotedPath + "'";
    system (command.ToCStr (CC_UTF8).Get ());
#endif
}

// Documents/Tapir/custom-scripts: the Python scripts in it and in its subfolders are listed in the Tapir Palette.
static IO::Location GetCustomScriptsFolder ()
{
    IO::Location folder;
    IO::fileSystem.GetSpecialLocation (IO::FileSystem::UserDocuments, &folder);
    folder.AppendToLocal (IO::Name ("Tapir"));
    folder.AppendToLocal (IO::Name ("custom-scripts"));
    return folder;
}

#if defined (WINDOWS)
// VS Code's Code.exe, from its per-user installer (%LOCALAPPDATA%\Programs) or its system installer
// (%ProgramFiles%); empty when neither is there.
static std::wstring FindVSCode ()
{
    const std::pair<const wchar_t*, const wchar_t*> candidates[] = {
        { L"LOCALAPPDATA", L"\\Programs\\Microsoft VS Code\\Code.exe" },
        { L"ProgramFiles", L"\\Microsoft VS Code\\Code.exe" },
    };
    for (const auto& candidate : candidates) {
        wchar_t folder[MAX_PATH] = {};
        const DWORD length = GetEnvironmentVariableW (candidate.first, folder, MAX_PATH);
        if (length == 0 || length >= MAX_PATH) {
            continue;
        }
        const std::wstring exe = std::wstring (folder) + candidate.second;
        const DWORD attributes = GetFileAttributesW (exe.c_str ());
        if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            return exe;
        }
    }
    return std::wstring ();
}
#endif

// Opens a script in an editor, for the palette's Edit button and the Script Manager's Edit: VS Code when it is
// installed (its Python extension then completes the multiconn_archicad commands and their parameters), else
// Windows: the file type's "edit" verb, else Notepad, never "open", which runs a .py file; macOS: the default
// text editor (open -t). The path is quoted for the command line in both. Never while the office policy's
// "authoring": {"allowEdit": false} is in force (#4420): also not a new script or a new copy of one.
static void OpenFileInEditor (const IO::Location& file)
{
    if (!OfficePolicy::Current ().allowEdit) {
        return;
    }
    GS::UniString path;
    file.ToPath (&path);
    if (path.IsEmpty ()) {
        return;
    }
#if defined (WINDOWS)
    // The UStr objects own the UTF-16 strings, they must live until ShellExecuteW returns
    const GS::UniString quotedPath = GS::UniString ("\"") + path + "\"";
    const auto quotedPathUStr = quotedPath.ToUStr ();
    const std::wstring vsCode = FindVSCode ();
    if (!vsCode.empty ()) {
        const HINSTANCE result = ShellExecuteW (nullptr, L"open", vsCode.c_str (), reinterpret_cast<LPCWSTR> (quotedPathUStr.Get ()), nullptr, SW_SHOWNORMAL);
        if (reinterpret_cast<INT_PTR> (result) > 32) {
            return;
        }
    }
    const auto pathUStr = path.ToUStr ();
    const HINSTANCE result = ShellExecuteW (nullptr, L"edit", reinterpret_cast<LPCWSTR> (pathUStr.Get ()), nullptr, nullptr, SW_SHOWNORMAL);
    if (reinterpret_cast<INT_PTR> (result) <= 32) {
        ShellExecuteW (nullptr, L"open", L"notepad.exe", reinterpret_cast<LPCWSTR> (quotedPathUStr.Get ()), nullptr, SW_SHOWNORMAL);
    }
#else
    GS::UniString quotedPath = path;
    quotedPath.ReplaceAll ("'", "'\\''");
    // open -b fails when no app has VS Code's bundle id; the default text editor opens the file then
    const GS::UniString command = "open -b com.microsoft.VSCode '" + quotedPath + "' 2>/dev/null || open -t '" + quotedPath + "'";
    system (command.ToCStr (CC_UTF8).Get ());
#endif
}

GS::UniString TapirPalette::GetScriptWebUrl (const PopUpItemData& popUpItemData)
{
    if (popUpItemData.repo == nullptr) {
        return GS::EmptyUniString;
    }
    return "https://github.com/" + popUpItemData.repo->repoOwner + "/" + popUpItemData.repo->repoName + "/blob/main/" + popUpItemData.repoRelLoc;
}

void TapirPalette::ButtonClicked (const DG::ButtonClickEvent& ev)
{
    // A click on the Stop button waited in the queue while the command ran and arrives now, on the Run button under
    // it: not a click on Run (#2193).
    if ((ev.GetSource () == &runScriptButton || ev.GetSource () == &favouriteButton) && IsJustAfterCommandProgress ()) {
        return;
    }
    if (ev.GetSource () == &runScriptButton) {
        GS::Ref<PopUpItemData> popUpItemData = GetSelectedScript ();
        if (popUpItemData != nullptr) {
            RunOrStopScript (*popUpItemData);
        }
    } else if (ev.GetSource () == &tapirButton) {
        OpenWebpage ("https://tapir-api.com");   // redirects to the Tapir website
    } else if (ev.GetSource () == &moreButton) {
        ShowMoreMenu ();
    } else if (ev.GetSource () == &scriptManagerButton) {
        ScriptManager::Instance ().Show ();
    } else if (ev.GetSource () == &favouriteButton) {
        ToggleFavourite ();
    } else if (ev.GetSource () == &editButton) {
        const GS::Ref<PopUpItemData> selectedScript = GetSelectedScript ();
        if (selectedScript != nullptr && selectedScript->repo == nullptr) {
            OpenFileInEditor (selectedScript->fileLocation);
        }
    }
}

// What Tapir did in this project, the newest first; a line with elements shows them in the model.
void TapirPalette::ShowMoreMenu ()
{
    enum : ULong { NothingYet = 1, LightUp = 2, FitToolbars = 3, FirstLine = 100 };
    const auto text = [] (Int32 index) { return GetLocalizedString (ID_ACTIVITY_STRINGS, index); };

    std::vector<std::pair<ULong, GS::UniString>> items;
    const std::vector<ModelActivity::ListLine> list = ModelActivity::List ();
    for (size_t i = 0; i < list.size (); ++i) {
        const ULong command = FirstLine + static_cast<ULong> (i);
        // Archicad's context menu leaves a disabled item out, so every line can be chosen; an arrow tells which
        // ones show something.
        GS::UniString lineText = list[i].text;
        if (list[i].canShow) {
            lineText += "  ";
            lineText.Append (GS::UniChar (static_cast<GS::UniChar::Layout> (0x2192)));
        }
        items.emplace_back (command, lineText);
    }
    if (list.empty ()) {
        items.emplace_back (NothingYet, text (ID_ACTIVITY_STRINGS_NOTHING_YET));
    }
    items.emplace_back (0, GS::EmptyUniString);
    items.emplace_back (LightUp, text (ID_ACTIVITY_STRINGS_LIGHT_UP));
    if (ToolbarReflow::IsAvailable ()) {
        items.emplace_back (FitToolbars, text (ID_ACTIVITY_STRINGS_FIT_TOOLBARS));
    }
    std::vector<ULong> checked;
    if (paletteState.ShowsChanges ()) {
        checked.push_back (LightUp);
    }
    if (Config::Instance ().ToolbarsFitWindow ()) {
        checked.push_back (FitToolbars);
    }

    const ULong chosen = ShowMenuAtMouse (items, checked);
    if (chosen == LightUp) {
        paletteState.SetShowsChanges (!paletteState.ShowsChanges ());
        paletteState.Save ();
        if (!paletteState.ShowsChanges ()) {
            ModelActivity::PutOut ();
        }
    } else if (chosen == FitToolbars) {
        const bool turnOn = !Config::Instance ().ToolbarsFitWindow ();
        const bool saved = Config::Instance ().EditFile ([&] (std::string& configText) {
            std::string result;
            if (!SetTopLevelJsonBool (configText, "toolbarsFitWindow", turnOn, result)) {
                return false;
            }
            configText = result;
            return true;
        });
        if (!saved) {
            DGAlert (DG_ERROR, GetLocalizedString (ID_SETTINGS_STRINGS, ID_SETTINGS_STRINGS_SAVE_FAILED_TITLE),
                GS::UniString::Printf (GetLocalizedString (ID_SETTINGS_STRINGS, ID_SETTINGS_STRINGS_SAVE_FAILED_TEXT),
                    Config::GetConfigFileLocation ().ToDisplayText ().ToPrintf ()),
                GS::EmptyUniString, GetLocalizedString (ID_SETTINGS_STRINGS, ID_SETTINGS_STRINGS_OK));
        } else if (turnOn) {
            ToolbarReflow::ArrangeNow ();
        }
    } else if (chosen >= FirstLine && chosen < FirstLine + list.size ()) {
        ModelActivity::ShowLine (chosen - FirstLine);
    }
}

void TapirPalette::ToggleFavourite ()
{
    const GS::Ref<PopUpItemData> selectedScript = GetSelectedScript ();
    if (selectedScript == nullptr) {
        return;
    }
    SetFavourite (*selectedScript, !IsFavouriteScript (*selectedScript));
}

// A marketplace script by its slug, so that it stays a favourite when it is updated (#3480); any other by its path.
GS::UniString TapirPalette::GetFavouriteKey (const PopUpItemData& popUpItemData)
{
    return popUpItemData.marketplaceSlug.IsEmpty () ? GetScriptPath (popUpItemData) : PaletteState::MarketplaceKey (popUpItemData.marketplaceSlug);
}

// By its key, or by its path as a marketplace script was named before #3480.
bool TapirPalette::IsFavouriteScript (const PopUpItemData& popUpItemData) const
{
    return paletteState.IsFavourite (GetFavouriteKey (popUpItemData)) || paletteState.IsFavourite (GetScriptPath (popUpItemData));
}

void TapirPalette::SetFavourite (const PopUpItemData& popUpItemData, bool isFavourite)
{
    paletteState.SetFavourite (GetFavouriteKey (popUpItemData), isFavourite);
    if (!isFavourite) {
        paletteState.SetFavourite (GetScriptPath (popUpItemData), false);
    }
    const GS::Ref<PopUpItemData> selectedScript = GetSelectedScript ();
    RebuildScriptPopUp (selectedScript);   // it moves into or out of the favourites section, and stays selected
    SelectedScriptChanged ();              // palette.json gets the favourites as well
}

void TapirPalette::SetFavouriteButtonIcon ()
{
    const GS::Ref<PopUpItemData> selectedScript = GetSelectedScript ();
    const bool isFavourite = selectedScript != nullptr && IsFavouriteScript (*selectedScript);
    favouriteButton.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), isFavourite ? ID_STARFILLED_BUTTON_ICON : ID_STAR_BUTTON_ICON));
    if (selectedScript != nullptr && !progress.displayed) {   // disabled while the spinner shows
        favouriteButton.Enable ();
    } else {
        favouriteButton.Disable ();
    }
}

// A repository's script is replaced when it updates, so only the user's own scripts (custom-scripts, added files,
// configured local folders) can be edited, as in the Script Manager. Not one of an office policy's folder source
// (#3040): that file is the office's, on a shared folder, so one person's edit would change it for everyone. Not at all
// while the policy's "authoring": {"allowEdit": false} is in force (#4420).
void TapirPalette::SetEditButtonState ()
{
    const GS::Ref<PopUpItemData> selectedScript = GetSelectedScript ();
    if (OfficePolicy::Current ().allowEdit && selectedScript != nullptr && selectedScript->repo == nullptr && !OfficePolicy::Current ().IsInPolicyFolder (selectedScript->fileLocation)) {
        editButton.Enable ();
    } else {
        editButton.Disable ();
    }
}

void TapirPalette::SelectedScriptChanged ()
{
    SaveScriptsToPreferences ();
    SetRunButtonIcon ();   // Stop when the newly selected script runs
    SetFavouriteButtonIcon ();
    SetEditButtonState ();
}

bool TapirPalette::IsPopUpContainsFile (const IO::Location& fileLocation) const
{
    for (const GS::Ref<PopUpItemData>& popUpItemData : GetAllScripts ()) {
        if (popUpItemData->fileLocation == fileLocation) {
            return true;
        }
    }
    return false;
}

TapirPalette::ScriptList TapirPalette::GetAllScripts () const
{
    ScriptList scripts;
    for (const ScriptList* list : { &addedScripts, &customScripts, &listedScripts, &marketplaceScripts }) {
        for (const GS::Ref<PopUpItemData>& popUpItemData : *list) {
            if (!popUpItemData->hiddenByKeptCopy && !popUpItemData->heldByPolicy) {
                scripts.Push (popUpItemData);
            }
        }
    }
    return scripts;
}

// A script the Script Manager hid (Show in the Tapir palette unticked), and a built-in script the user keeps a copy
// of, are not in the dropdown; the hidden ones still run by their shortcut. A script the office policy holds back is
// neither in the dropdown nor run (GetAllScripts leaves it out).
bool TapirPalette::IsHiddenInDropdown (const PopUpItemData& popUpItemData) const
{
    return popUpItemData.hiddenByKeptCopy || popUpItemData.heldByPolicy || popUpItemData.marketplaceHidden || paletteState.IsHidden (GetScriptPath (popUpItemData));
}

static bool IsBuiltInScriptsRepository (const Config::Repository& repo);

// The rule of OfficePolicy.hpp for one script of the palette's lists.
bool TapirPalette::IsAllowedByOfficePolicy (const PopUpItemData& popUpItemData, const ScriptList& list) const
{
    const OfficePolicy::Policy& policy = OfficePolicy::Current ();
    if (!policy.IsSet ()) {
        return true;
    }
    // A script of a folder source of the policy.
    if (policy.IsInPolicyFolder (popUpItemData.fileLocation)) {
        return true;
    }
    if (&list == &marketplaceScripts) {
        if (!popUpItemData.keptBuiltInEntry.IsEmpty ()) {
            return policy.allowBuiltIn;
        }
        if (policy.marketplaceHidden) {
            return false;
        }
        // An office catalogue offers only the scripts it lists, also those installed before the policy came; while it
        // has not been read, none.
        if (!policy.catalogueUrl.IsEmpty () &&
            (!officeCatalogueKnown || std::find (officeCatalogueSlugs.begin (), officeCatalogueSlugs.end (), popUpItemData.marketplaceSlug) == officeCatalogueSlugs.end ()))
        {
            return false;
        }
        if (!policy.hasAllowedScripts) {
            return true;
        }
        const OfficePolicy::AllowedScript* allowed = policy.FindAllowed (popUpItemData.marketplaceSlug);
        return allowed != nullptr && (allowed->version.IsEmpty () || allowed->version == popUpItemData.marketplaceVersion);
    }
    if (popUpItemData.repo != nullptr && IsBuiltInScriptsRepository (*popUpItemData.repo)) {
        return policy.allowBuiltIn;
    }
    // The person's own scripts: the custom-scripts folder, Add scripts, and config.json's localFolders and repositories.
    return policy.personalScripts;
}

void TapirPalette::ReadOfficeCatalogue (bool readAgain)
{
    officeCatalogueSlugs.clear ();
    const GS::UniString& url = OfficePolicy::Current ().catalogueUrl;
    officeCatalogueKnown = !url.IsEmpty () && ScriptManager::KnownCatalogueSlugs (url, readAgain, officeCatalogueSlugs);
}

void TapirPalette::ApplyOfficePolicy ()
{
    ReadOfficeCatalogue (false);
    heldByPolicyCount = 0;
    for (ScriptList* list : { &addedScripts, &customScripts, &listedScripts, &marketplaceScripts }) {
        for (GS::Ref<PopUpItemData>& popUpItemData : *list) {
            popUpItemData->heldByPolicy = !IsAllowedByOfficePolicy (*popUpItemData, *list);
            if (popUpItemData->heldByPolicy && !popUpItemData->hiddenByKeptCopy) {
                ++heldByPolicyCount;
            }
        }
    }
}

// The dropdown's sections: each list followed by its separator when shown, then "Reload scripts...".
static bool IsBuiltInScriptsRepository (const Config::Repository& repo);

// The dropdown's sections fold and unfold on a click on their
// heading. Kept in memory only.
static std::set<GS::UniString> foldedSections;
static IO::Location keepVisibleLocation;   // the selected script stays listed in a folded section

static GS::UniString FoldHeadingText (const GS::UniString& text, bool folded, USize count)
{
    // Triangles as in a tree: pointing right when folded (with the number of scripts it hides), down when unfolded.
    if (folded) {
        return GS::UniString ("\xE2\x96\xB8 ", CC_UTF8) + text + GS::UniString::Printf (" (%u)", (unsigned) count);
    }
    return GS::UniString ("\xE2\x96\xBE ", CC_UTF8) + text;
}

// The scripts sit to the right of their heading's name (the pop-up has no indent of its own on Windows).
static const char* const ScriptIndent = "   ";               // under a section heading (light: the closed pop-up shows it too)
static const char* const SubfolderScriptIndent = "       ";   // under a subfolder heading of custom-scripts (its heading has 4 spaces)

// The pop-up sizes its list on its longest item, so every label ends with no-break spaces (never trimmed)
// to leave after the longest one about the room the check column and the indent leave before it.
static GS::UniString DropdownTrailingPad ()
{
    return GS::UniString ("\xC2\xA0\xC2\xA0\xC2\xA0\xC2\xA0\xC2\xA0\xC2\xA0\xC2\xA0\xC2\xA0", CC_UTF8);
}

TapirPalette::VisibleItemList TapirPalette::BuildVisibleItems (bool forDropdown) const
{
    // The scripts of the list that are shown in the section: the favourites only in their own section, and in the
    // dropdown no hidden script. The layout of older Tapir versions leaves out only the marketplace scripts that are
    // not enabled, as they did.
    const auto getSectionScripts = [&] (const ScriptList& scripts, bool favouritesSection) {
        ScriptList sectionScripts;
        for (const GS::Ref<PopUpItemData>& popUpItemData : scripts) {
            if (forDropdown ? IsHiddenInDropdown (*popUpItemData) : popUpItemData->marketplaceHidden) {
                continue;
            }
            const bool isFavourite = forDropdown && IsFavouriteScript (*popUpItemData);
            if (isFavourite == favouritesSection) {
                sectionScripts.Push (popUpItemData);
            }
        }
        return sectionScripts;
    };

    VisibleItemList items;
    if (forDropdown) {
        items.Push (VisibleItem (VisibleItem::Kind::NoScript));
        // What the office policy does, under "Tapir", so the list does not look broken (#3040).
        const OfficePolicy::Policy& policy = OfficePolicy::Current ();
        Int32 policyNote = 0;
        if (policy.source == OfficePolicy::Source::Unreadable) {
            policyNote = ID_OFFICE_POLICY_STRINGS_UNREADABLE;
        } else if (policy.source == OfficePolicy::Source::LastCopy) {
            policyNote = ID_OFFICE_POLICY_STRINGS_LAST_COPY;
        } else if (heldByPolicyCount > 0) {
            policyNote = ID_OFFICE_POLICY_STRINGS_HELD_BACK;
        }
        if (policyNote != 0) {
            VisibleItem note (VisibleItem::Kind::Heading);
            note.headingText = GetLocalizedString (ID_OFFICE_POLICY_STRINGS, policyNote);
            items.Push (note);
        }
    }
    // A section and its separator, in the layout older Tapir versions numbered the items by: a separator follows a
    // section when it exists. A script of a subfolder of the custom-scripts folder follows a heading with the
    // folder's name (#2963).
    const auto appendSection = [&] (const ScriptList& scripts, bool hasSeparator, bool withFolderHeadings) {
        GS::UniString currentFolderName;
        for (const GS::Ref<PopUpItemData>& popUpItemData : scripts) {
            if (withFolderHeadings && !popUpItemData->customFolderName.IsEmpty () && popUpItemData->customFolderName != currentFolderName) {
                VisibleItem heading (VisibleItem::Kind::Heading);
                heading.headingText = popUpItemData->customFolderName;
                items.Push (heading);
            }
            currentFolderName = popUpItemData->customFolderName;
            items.Push (VisibleItem (VisibleItem::Kind::Script, popUpItemData));
        }
        if (hasSeparator) {
            items.Push (VisibleItem (VisibleItem::Kind::Separator));
        }
    };
    bool arranged = false;   // the Script Manager's Palette tab arranged the list
    if (forDropdown) {
        // The dropdown: each section under its heading, a section without scripts left out. The selection is kept
        // by the script's path (palette.json), not by the item's number, so the headings move no saved choice.
        GS::UniString currentSection;
        const auto pushHeading = [&] (const GS::UniString& text, USize count) {
            if (!items.IsEmpty () && items.GetLast ().kind != VisibleItem::Kind::Separator) {
                items.Push (VisibleItem (VisibleItem::Kind::Separator));
            }
            currentSection = text;
            const bool folded = foldedSections.find (text) != foldedSections.end ();
            VisibleItem heading (VisibleItem::Kind::Heading);
            heading.headingText = FoldHeadingText (text, folded, count);
            heading.sectionKey = text;
            items.Push (heading);
        };
        const auto isFolded = [&] (const GS::UniString& key) { return foldedSections.find (key) != foldedSections.end (); };
        const auto keepsVisible = [&] (const PopUpItemData& data) { return data.fileLocation == keepVisibleLocation; };
        // A subfolder of the custom-scripts folder is a subheading, indented under "Personal" (#2963, #4435).
        const auto pushScripts = [&] (const ScriptList& scripts) {
            const bool sectionFolded = isFolded (currentSection);
            GS::UniString currentFolderName;
            for (const GS::Ref<PopUpItemData>& popUpItemData : scripts) {
                const GS::UniString& folder = popUpItemData->customFolderName;
                const GS::UniString folderKey = currentSection + "/" + folder;
                if (!folder.IsEmpty () && folder != currentFolderName && !sectionFolded) {
                    USize count = 0;
                    for (const GS::Ref<PopUpItemData>& other : scripts) {
                        if (other->customFolderName == folder) {
                            ++count;
                        }
                    }
                    VisibleItem heading (VisibleItem::Kind::Heading);
                    heading.headingText = "    " + FoldHeadingText (folder, isFolded (folderKey), count);
                    heading.sectionKey = folderKey;
                    items.Push (heading);
                }
                currentFolderName = folder;
                const bool folded = sectionFolded || (!folder.IsEmpty () && isFolded (folderKey));
                if (!folded || keepsVisible (*popUpItemData)) {
                    VisibleItem scriptItem (VisibleItem::Kind::Script, popUpItemData);
                    scriptItem.indent = folder.IsEmpty () ? ScriptIndent : SubfolderScriptIndent;
                    items.Push (scriptItem);
                }
            }
        };
        const ScriptList favourites = getSectionScripts (GetAllScripts (), true);
        if (!favourites.IsEmpty ()) {
            pushHeading (PaletteText (ID_PALETTE_STRINGS_FAVOURITES), favourites.GetSize ());
            for (const GS::Ref<PopUpItemData>& popUpItemData : favourites) {
                if (!isFolded (currentSection) || keepsVisible (*popUpItemData)) {
                    VisibleItem scriptItem (VisibleItem::Kind::Script, popUpItemData);
                    scriptItem.indent = ScriptIndent;
                    items.Push (scriptItem);
                }
            }
        }
        // The order of the Script Manager's Palette tab, below the favourites: its folders as
        // foldable headings; its scripts of the top level and the scripts it does not name yet (installed or added
        // since) in the folder "Scripts". It takes the place of the sections, the Marketplace one included.
        if (!paletteState.Arrangement ().IsEmpty ()) {
            arranged = true;
            const ScriptList pool = getSectionScripts (GetAllScripts (), false);
            std::vector<bool> placed (pool.GetSize (), false);
            const auto findScript = [&] (const GS::UniString& key) -> Int32 {
                for (UIndex index = 0; index < pool.GetSize (); ++index) {
                    if (!placed[index] && GetFavouriteKey (*pool[index]) == key) {
                        return static_cast<Int32> (index);
                    }
                }
                return -1;
            };
            const GS::Array<GS::UniString>& arrangement = paletteState.Arrangement ();
            const GS::UniString folderPrefix ("folder:");
            const GS::UniString folderEnd ("/");
            // The folders with their scripts, then the scripts of no folder (of the top level, or not named yet) at the
            // end of the folder "Scripts", made at the end when there is none, as the Script Manager's Palette tab does
            std::vector<std::pair<GS::UniString, ScriptList>> folders;
            ScriptList loose;
            for (UIndex i = 0; i < arrangement.GetSize (); ++i) {
                const GS::UniString& entry = arrangement[i];
                if (entry.BeginsWith (folderPrefix)) {
                    folders.push_back ({ entry.GetSubstring (folderPrefix.GetLength (), entry.GetLength () - folderPrefix.GetLength ()), ScriptList () });
                    for (++i; i < arrangement.GetSize () && arrangement[i] != folderEnd; ++i) {
                        const Int32 index = findScript (arrangement[i]);
                        if (index >= 0) {
                            placed[index] = true;
                            folders.back ().second.Push (pool[index]);
                        }
                    }
                } else if (entry != folderEnd) {
                    const Int32 index = findScript (entry);
                    if (index >= 0) {
                        placed[index] = true;
                        loose.Push (pool[index]);
                    }
                }
            }
            for (UIndex index = 0; index < pool.GetSize (); ++index) {
                if (!placed[index]) {
                    loose.Push (pool[index]);
                }
            }
            if (!loose.IsEmpty ()) {
                const GS::UniString defaultName (DefaultScriptFolderName);
                auto folder = std::find_if (folders.begin (), folders.end (), [&] (const auto& f) { return f.first == defaultName; });
                if (folder == folders.end ()) {
                    folders.push_back ({ defaultName, ScriptList () });
                    folder = folders.end () - 1;
                }
                for (const GS::Ref<PopUpItemData>& script : loose) {
                    folder->second.Push (script);
                }
            }
            for (const auto& folderEntry : folders) {   // no structured bindings: Archicad 25 and 26 build as C++14
                const GS::UniString& name = folderEntry.first;
                const auto& folderScripts = folderEntry.second;
                if (folderScripts.IsEmpty ()) {
                    continue;   // a folder whose scripts are all hidden or gone is left out, as a section is
                }
                pushHeading (name, folderScripts.GetSize ());
                const bool folded = isFolded (name);
                for (const GS::Ref<PopUpItemData>& popUpItemData : folderScripts) {
                    if (!folded || keepsVisible (*popUpItemData)) {
                        VisibleItem scriptItem (VisibleItem::Kind::Script, popUpItemData);
                        scriptItem.indent = ScriptIndent;
                        items.Push (scriptItem);
                    }
                }
            }
        }
        const ScriptList added = getSectionScripts (addedScripts, false);
        const ScriptList custom = getSectionScripts (customScripts, false);
        ScriptList own;
        ScriptList builtIn;
        // The scripts of the office policy's folder sources (#3040), each under the source's name: they are the
        // office's, not the user's own.
        std::vector<std::pair<GS::UniString, ScriptList>> officeFolders;
        const OfficePolicy::Policy& officePolicy = OfficePolicy::Current ();
        for (const GS::Ref<PopUpItemData>& popUpItemData : getSectionScripts (listedScripts, false)) {
            const OfficePolicy::FolderSource* officeFolder = popUpItemData->repo == nullptr ? officePolicy.FindFolder (popUpItemData->fileLocation) : nullptr;
            if (popUpItemData->repo != nullptr && IsBuiltInScriptsRepository (*popUpItemData->repo)) {
                builtIn.Push (popUpItemData);
            } else if (officeFolder != nullptr) {
                const GS::UniString heading = officeFolder->name.IsEmpty () ? LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_OFFICE) : officeFolder->name;
                auto group = std::find_if (officeFolders.begin (), officeFolders.end (),
                    [&] (const std::pair<GS::UniString, ScriptList>& entry) { return entry.first == heading; });
                if (group == officeFolders.end ()) {
                    officeFolders.emplace_back (heading, ScriptList ());
                    group = officeFolders.end () - 1;
                }
                group->second.Push (popUpItemData);
            } else {
                own.Push (popUpItemData);
            }
        }
        for (const std::pair<GS::UniString, ScriptList>& officeFolder : officeFolders) {
            if (arranged) {
                break;
            }
            pushHeading (officeFolder.first, officeFolder.second.GetSize ());
            pushScripts (officeFolder.second);
        }
        if (arranged) {
            // the sections are left out
        } else if (!added.IsEmpty () || !custom.IsEmpty () || !own.IsEmpty ()) {
            pushHeading (PaletteText (ID_PALETTE_STRINGS_MY_SCRIPTS), added.GetSize () + custom.GetSize () + own.GetSize ());
            pushScripts (added);
            pushScripts (custom);
            pushScripts (own);
        }
        if (!builtIn.IsEmpty () && !arranged) {
            pushHeading (PaletteText (ID_PALETTE_STRINGS_TAPIR_SCRIPTS), builtIn.GetSize ());
            pushScripts (builtIn);
        }
    } else {
        appendSection (getSectionScripts (addedScripts, false), hasAddedScript, false);
        appendSection (getSectionScripts (customScripts, false), hasCustomScript, true);
        for (const GS::Ref<PopUpItemData>& popUpItemData : getSectionScripts (listedScripts, false)) {
            items.Push (VisibleItem (VisibleItem::Kind::Script, popUpItemData));
        }
    }
    // The marketplace scripts last, after a separator and their "Marketplace" heading (#2408), so the items before
    // them keep the numbers older Tapir versions saved. The section is left out while it shows no script.
    const ScriptList marketplace = getSectionScripts (marketplaceScripts, false);
    if (!marketplace.IsEmpty () && !arranged) {
        if (!items.IsEmpty ()) {
            items.Push (VisibleItem (VisibleItem::Kind::Separator));
        }
        VisibleItem marketplaceHeading (VisibleItem::Kind::Heading);
        const bool marketplaceFolded = forDropdown && foldedSections.find ("Marketplace") != foldedSections.end ();
        if (forDropdown) {
            marketplaceHeading.headingText = FoldHeadingText (MarketplaceText (ID_SCRIPT_MANAGER_STRINGS_PALETTE_SECTION), marketplaceFolded, marketplace.GetSize ());
            marketplaceHeading.sectionKey = "Marketplace";
        }
        items.Push (marketplaceHeading);
        for (const GS::Ref<PopUpItemData>& popUpItemData : marketplace) {
            if (!marketplaceFolded || popUpItemData->fileLocation == keepVisibleLocation) {
                VisibleItem scriptItem (VisibleItem::Kind::Script, popUpItemData);
                if (forDropdown) {
                    scriptItem.indent = ScriptIndent;
                }
                items.Push (scriptItem);
            }
        }
    }

    items.Push (VisibleItem (VisibleItem::Kind::Separator));
    items.Push (VisibleItem (VisibleItem::Kind::Customize));
    items.Push (VisibleItem (VisibleItem::Kind::Reload));

    // The dropdown never shows two separators in a row (a section followed by an empty one)
    if (forDropdown) {
        for (UIndex i = items.GetSize () - 1; i > 0; --i) {
            if (items[i].kind == VisibleItem::Kind::Separator && items[i - 1].kind == VisibleItem::Kind::Separator) {
                items.Delete (i);
            }
        }
    }
    return items;
}

GS::Array<GS::UniString> TapirPalette::GetDefaultArrangement () const
{
    // The sections of the dropdown, in its order, each a folder: the office's folders, Personal (a subfolder of the
    // custom-scripts folder a folder of its own after it), Built-in and Marketplace (#4435).
    std::vector<std::pair<GS::UniString, ScriptList>> folders;
    const auto addTo = [&] (const GS::UniString& folderName, const GS::Ref<PopUpItemData>& popUpItemData) {
        auto folder = std::find_if (folders.begin (), folders.end (),
            [&] (const std::pair<GS::UniString, ScriptList>& entry) { return entry.first == folderName; });
        if (folder == folders.end ()) {
            folders.emplace_back (folderName, ScriptList ());
            folder = folders.end () - 1;
        }
        folder->second.Push (popUpItemData);
    };
    const GS::UniString myScripts = PaletteText (ID_PALETTE_STRINGS_MY_SCRIPTS);
    const OfficePolicy::Policy& officePolicy = OfficePolicy::Current ();
    // The office's folders first, as in the dropdown
    for (const GS::Ref<PopUpItemData>& popUpItemData : listedScripts) {
        const OfficePolicy::FolderSource* officeFolder = popUpItemData->repo == nullptr ? officePolicy.FindFolder (popUpItemData->fileLocation) : nullptr;
        if (officeFolder != nullptr && !IsHiddenInDropdown (*popUpItemData)) {
            addTo (officeFolder->name.IsEmpty () ? LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_OFFICE) : officeFolder->name, popUpItemData);
        }
    }
    for (const ScriptList* list : { &addedScripts, &customScripts }) {
        for (const GS::Ref<PopUpItemData>& popUpItemData : *list) {
            if (!IsHiddenInDropdown (*popUpItemData) && popUpItemData->customFolderName.IsEmpty ()) {
                addTo (myScripts, popUpItemData);
            }
        }
    }
    for (const GS::Ref<PopUpItemData>& popUpItemData : listedScripts) {
        const bool isOffice = popUpItemData->repo == nullptr && officePolicy.FindFolder (popUpItemData->fileLocation) != nullptr;
        const bool isBuiltIn = popUpItemData->repo != nullptr && IsBuiltInScriptsRepository (*popUpItemData->repo);
        if (!IsHiddenInDropdown (*popUpItemData) && !isOffice && !isBuiltIn) {
            addTo (myScripts, popUpItemData);
        }
    }
    for (const GS::Ref<PopUpItemData>& popUpItemData : customScripts) {
        if (!IsHiddenInDropdown (*popUpItemData) && !popUpItemData->customFolderName.IsEmpty ()) {
            addTo (popUpItemData->customFolderName, popUpItemData);
        }
    }
    for (const GS::Ref<PopUpItemData>& popUpItemData : listedScripts) {
        if (!IsHiddenInDropdown (*popUpItemData) && popUpItemData->repo != nullptr && IsBuiltInScriptsRepository (*popUpItemData->repo)) {
            addTo (PaletteText (ID_PALETTE_STRINGS_TAPIR_SCRIPTS), popUpItemData);
        }
    }
    for (const GS::Ref<PopUpItemData>& popUpItemData : marketplaceScripts) {
        if (!IsHiddenInDropdown (*popUpItemData)) {
            addTo (MarketplaceText (ID_SCRIPT_MANAGER_STRINGS_PALETTE_SECTION), popUpItemData);
        }
    }

    GS::Array<GS::UniString> arrangement;
    for (const std::pair<GS::UniString, ScriptList>& folder : folders) {
        arrangement.Push (GS::UniString ("folder:") + folder.first);
        for (const GS::Ref<PopUpItemData>& popUpItemData : folder.second) {
            arrangement.Push (GetFavouriteKey (*popUpItemData));
        }
        arrangement.Push (GS::UniString ("/"));
    }
    return arrangement;
}

const TapirPalette::VisibleItem* TapirPalette::GetVisibleItem (short item) const
{
    if (item < DG::PopUp::TopItem || static_cast<UIndex> (item - DG::PopUp::TopItem) >= visibleItems.GetSize ()) {
        return nullptr;
    }
    return &visibleItems[static_cast<UIndex> (item - DG::PopUp::TopItem)];
}

GS::Ref<TapirPalette::PopUpItemData> TapirPalette::GetScriptOfPopUpItem (short item) const
{
    const VisibleItem* visibleItem = GetVisibleItem (item);
    if (visibleItem == nullptr || visibleItem->kind != VisibleItem::Kind::Script) {
        return GS::Ref<PopUpItemData> ();
    }
    return visibleItem->script;
}

GS::Ref<TapirPalette::PopUpItemData> TapirPalette::GetSelectedScript () const
{
    return GetScriptOfPopUpItem (static_cast<short> (scriptSelectionPopUp.GetSelectedItem ()));
}

// The script's name in the dropdown: its file name without the extension ("BatchPublisher"), or a marketplace
// script's name. Where two listed scripts would show the same name, both show their file name and where they come
// from, as the Script Shortcuts dialog does. The pop-up's tooltip names the folder.
GS::UniString TapirPalette::GetDropdownLabel (const PopUpItemData& popUpData) const
{
    const auto shortName = [] (const PopUpItemData& data) {
        if (!data.marketplaceSlug.IsEmpty ()) {
            return data.baseDisplayText;
        }
        if (!data.info.title.IsEmpty ()) {
            return data.info.title;   // its title, with its spaces, as the Script Manager shows it
        }
        IO::Name name;
        data.fileLocation.GetLastLocalName (&name);
        GS::UniString text = name.ToString ();
        const UIndex dot = text.FindLast ('.');
        if (dot != MaxUIndex && dot > 0) {
            text = text.GetPrefix (dot);
        }
        return text;
    };
    // The name the user gave it in the Script Manager, instead of its own
    const GS::UniString displayName = paletteState.DisplayName (GetFavouriteKey (popUpData));
    if (!displayName.IsEmpty ()) {
        return displayName + ShortcutSuffix (popUpData);
    }
    const GS::UniString name = shortName (popUpData);
    bool collides = false;
    for (const VisibleItem& item : visibleItems) {
        if (item.kind == VisibleItem::Kind::Script && item.script->fileLocation != popUpData.fileLocation && shortName (*item.script) == name) {
            collides = true;
            break;
        }
    }
    return (collides ? popUpData.baseDisplayText : name) + ShortcutSuffix (popUpData);
}

GS::UniString TapirPalette::ShortcutSuffix (const PopUpItemData& popUpData) const
{
    const short slot = FindShortcutSlot (popUpData.fileLocation);
    if (slot >= 0) {
        return "   " + GS::UniString::Printf (PaletteText (ID_PALETTE_STRINGS_SHORTCUT_SUFFIX), (int) (slot + 1));
    }
    return GS::EmptyUniString;
}

GS::UniString TapirPalette::GetScriptLabel (const PopUpItemData& popUpData) const
{
    return popUpData.baseDisplayText + ShortcutSuffix (popUpData);
}

void TapirPalette::RebuildScriptPopUp (const GS::Ref<PopUpItemData>& scriptToSelect)
{
    // Every change of the lists ends here, so a script added in any way is held back when the policy says so.
    ApplyOfficePolicy ();
    ApplyPolicyShortcuts ();
    keepVisibleLocation = scriptToSelect != nullptr ? scriptToSelect->fileLocation : IO::Location ();
    visibleItems = BuildVisibleItems (true);
    scriptSelectionPopUp.DeleteAllItems ();
    for (const VisibleItem& visibleItem : visibleItems) {
        switch (visibleItem.kind) {
            case VisibleItem::Kind::NoScript:
                scriptSelectionPopUp.AppendItem ();
                scriptSelectionPopUp.SetItemText (scriptSelectionPopUp.GetItemCount (), GS::UniString ("Tapir"));
                break;
            case VisibleItem::Kind::Script:
                scriptSelectionPopUp.AppendItem ();
                scriptSelectionPopUp.SetItemText (scriptSelectionPopUp.GetItemCount (), visibleItem.indent + GetDropdownLabel (*visibleItem.script));
                break;
            case VisibleItem::Kind::Customize:
                scriptSelectionPopUp.AppendItem ();
                scriptSelectionPopUp.SetItemText (scriptSelectionPopUp.GetItemCount (), PaletteText (ID_PALETTE_STRINGS_CUSTOMIZE_PALETTE));
                break;
            case VisibleItem::Kind::Reload:
                scriptSelectionPopUp.AppendItem ();
                scriptSelectionPopUp.SetItemText (scriptSelectionPopUp.GetItemCount (), PaletteText (ID_PALETTE_STRINGS_RELOAD_SCRIPTS));
                break;
            case VisibleItem::Kind::Heading:
                // The pop-up has no section headings, so the heading is a disabled item in bold.
            {
                scriptSelectionPopUp.AppendItem ();
                const UIndex headingItem = scriptSelectionPopUp.GetItemCount ();
                scriptSelectionPopUp.SetItemText (headingItem, (visibleItem.headingText.IsEmpty () ? MarketplaceText (ID_SCRIPT_MANAGER_STRINGS_PALETTE_SECTION) : visibleItem.headingText) + DropdownTrailingPad ());
                scriptSelectionPopUp.SetItemTextStyle (headingItem, DG::Font::Bold);
                if (visibleItem.sectionKey.IsEmpty ()) {
                    scriptSelectionPopUp.DisableItem (headingItem);
                }
                break;
            }
            case VisibleItem::Kind::Separator:
            default:
                scriptSelectionPopUp.AppendSeparator ();
                break;
        }
    }

    SelectScript (scriptToSelect);
    RefreshRunningMarks ();
    SetRunButtonIcon ();   // the selected script may have changed
    SetFavouriteButtonIcon ();
    SetEditButtonState ();
    if (ScriptManager::HasInstance ()) {
        ScriptManager::Instance ().LocalScriptsChanged ();   // Add, Remove and Reload scripts all rebuild the dropdown
    }
}

void TapirPalette::SelectScript (const GS::Ref<PopUpItemData>& script)
{
    // Without a script, or when it is not listed any more, the first item: "Tapir", no script chosen.
    short itemToSelect = DG::PopUp::TopItem;
    for (UIndex i = 0; i < visibleItems.GetSize (); ++i) {
        const VisibleItem& visibleItem = visibleItems[i];
        if (visibleItem.kind != VisibleItem::Kind::Script) {
            continue;
        }
        if (script != nullptr && visibleItem.script->fileLocation == script->fileLocation) {
            itemToSelect = static_cast<short> (DG::PopUp::TopItem + i);
            break;
        }
    }
    scriptPopUpSelection = itemToSelect;   // "Reload scripts..." is never selected, so choosing it is a change
    scriptSelectionPopUp.SelectItem (scriptPopUpSelection);
}

// A running script is marked after its name. Not with the item's icon: the pop-up then gives every item an icon
// slot, and Archicad draws its selection frame around an empty one, an empty box before the selected name.
void TapirPalette::RefreshRunningMarks ()
{
    for (UIndex i = 0; i < visibleItems.GetSize (); ++i) {
        const VisibleItem& visibleItem = visibleItems[i];
        if (visibleItem.kind != VisibleItem::Kind::Script) {
            continue;
        }
        GS::UniString label = visibleItem.indent + GetDropdownLabel (*visibleItem.script);
        if (IsScriptRunning (visibleItem.script->fileLocation)) {
            label += "  " + PaletteText (ID_PALETTE_STRINGS_RUNNING_SUFFIX);
        }
        scriptSelectionPopUp.SetItemText (DG::PopUp::TopItem + i, label + DropdownTrailingPad ());
    }
}

void TapirPalette::UserControlChanged (const DG::UserControlChangeEvent& ev)
{
    if (ev.GetSource () == &scriptSelectionPopUp) {
        const short previousSelection = scriptPopUpSelection;
        scriptPopUpSelection = static_cast<short> (scriptSelectionPopUp.GetSelectedItem ());
        const VisibleItem* selectedItem = GetVisibleItem (scriptPopUpSelection);

        // A click on a foldable heading folds or unfolds its section; the script selected before stays.
        if (selectedItem != nullptr && selectedItem->kind == VisibleItem::Kind::Heading && !selectedItem->sectionKey.IsEmpty ()) {
            const GS::UniString key = selectedItem->sectionKey;
            if (foldedSections.find (key) != foldedSections.end ()) {
                foldedSections.erase (key);
            } else {
                foldedSections.insert (key);
            }
            const GS::Ref<PopUpItemData> previousScript = GetScriptOfPopUpItem (previousSelection);
            RebuildScriptPopUp (previousScript);
            scriptSelectionPopUp.ShowAndTrackPopup ();   // the list opens again at once, folded or unfolded
            return;
        }

        if (selectedItem != nullptr && selectedItem->kind == VisibleItem::Kind::Customize) {
            // Opens the Script Manager's Palette tab; the script selected before stays selected
            SelectScript (GetScriptOfPopUpItem (previousSelection));
            ScriptManager::Instance ().ShowPaletteTab ();
        }

        if (selectedItem != nullptr && selectedItem->kind == VisibleItem::Kind::Reload) {
            // The script selected before stays selected while it is still listed, found by its file
            const GS::Ref<PopUpItemData> previousScript = GetScriptOfPopUpItem (previousSelection);
            LoadScriptsToPopUp ();
            SelectScript (previousScript);
            // The repositories are downloaded again in the background, and the list is updated when that is done:
            // waiting for GitHub here froze Archicad for minutes where GitHub is slow or blocked.
            StartRepositoryDownload (false);
        }

        SelectedScriptChanged ();
    }
}

// min-tapir-version of the script's header against the installed Tapir (ScriptRequirements.hpp).
static ScriptRequirements::MinTapirVersionResult CheckMinTapirVersion (const ScriptInfo& info)
{
    return ScriptRequirements::CheckMinTapirVersion (info.minTapirVersion.ToCStr (CC_UTF8).Get (), ADDON_VERSION);
}

// False only when the script's header lists Archicad versions and the running one is not among them.
static bool IsRunningArchicadListed (const ScriptInfo& info)
{
    std::vector<int> versions;
    for (UIndex i = 0; i < info.archicadVersions.GetSize (); ++i) {
        versions.push_back (static_cast<int> (info.archicadVersions[i]));
    }
    return ScriptRequirements::IsArchicadVersionListed (versions, static_cast<int> (VersionChecker::ArchicadMainVersion ()));
}

// "28, 29, 30"
static GS::UniString JoinArchicadVersions (const GS::Array<Int32>& versions)
{
    GS::UniString result;
    for (UIndex i = 0; i < versions.GetSize (); ++i) {
        if (i > 0) {
            result += ", ";
        }
        result += GS::ValueToUniString (versions[i]);
    }
    return result;
}

// The badge of the header's `changes` key; empty without one.
static GS::UniString GetScriptBadge (const ScriptInfo& info)
{
    if (info.ChangesModel ()) {
        return PaletteText (ID_PALETTE_STRINGS_BADGE_CHANGES_MODEL);
    } else if (info.WritesFiles ()) {
        return PaletteText (ID_PALETTE_STRINGS_BADGE_WRITES_FILES);
    } else if (info.IsReadOnly ()) {
        return PaletteText (ID_PALETTE_STRINGS_BADGE_READ_ONLY);
    }
    return GS::EmptyUniString;
}

// Adds line to text on a line of its own; an empty line adds nothing.
static void AddLine (GS::UniString& text, const GS::UniString& line)
{
    if (line.IsEmpty ()) {
        return;
    }
    if (!text.IsEmpty ()) {
        text += "\n";
    }
    text += line;
}

// The requirements of the `# /// tapir` header, one per line, each with what the running Tapir or Archicad is when it
// does not satisfy it. A key that is absent or malformed shows nothing.
static GS::UniString GetScriptRequirements (const ScriptInfo& info)
{
    GS::UniString requirements;
    const auto addLine = [&requirements] (const GS::UniString& line) {
        AddLine (requirements, line);
    };

    switch (CheckMinTapirVersion (info)) {
        case ScriptRequirements::MinTapirVersionResult::Satisfied:
            addLine (GS::UniString::Printf (PaletteText (ID_PALETTE_STRINGS_NEEDS_TAPIR),
                info.minTapirVersion.ToPrintf ()));
            break;
        case ScriptRequirements::MinTapirVersionResult::TooOld:
            addLine (GS::UniString::Printf (PaletteText (ID_PALETTE_STRINGS_NEEDS_TAPIR_NOT_MET),
                info.minTapirVersion.ToPrintf (), ADDON_VERSION));
            break;
        default:
            break;
    }
    if (!info.archicadVersions.IsEmpty ()) {
        const GS::UniString versionList = JoinArchicadVersions (info.archicadVersions);
        if (IsRunningArchicadListed (info)) {
            addLine (GS::UniString::Printf (PaletteText (ID_PALETTE_STRINGS_TESTED_ON_AC),
                versionList.ToPrintf ()));
        } else {
            addLine (GS::UniString::Printf (PaletteText (ID_PALETTE_STRINGS_TESTED_ON_AC_NOT_MET),
                versionList.ToPrintf (), static_cast<int> (VersionChecker::ArchicadMainVersion ())));
        }
    }
    return requirements;
}

GS::UniString TapirPalette::GetScriptDescription (const ScriptInfo& info)
{
    GS::UniString description = info.summary;
    AddLine (description, GetScriptBadge (info));
    AddLine (description, GetScriptRequirements (info));
    return description;
}

static bool IsBuiltInScriptsRepository (const Config::Repository& repo);

static bool IsTapirRepository (const Config::Repository* repo)
{
    return repo != nullptr &&
        repo->repoOwner.Compare ("ENZYME-APD", CaseInsensitive) == GS::UniString::Equal &&
        repo->repoName.Compare ("tapir-archicad-automation", CaseInsensitive) == GS::UniString::Equal;
}

// The file name of a script directly in the Tapir repository's builtin-scripts folder (path: its path in the
// repository), which the user can keep a copy of (#3047); empty for any other script.
static GS::UniString GetBuiltInEntry (const Config::Repository* repo, const GS::UniString& path)
{
    static const GS::UniString folder ("builtin-scripts/");
    if (!IsTapirRepository (repo) || !path.BeginsWith (folder)) {
        return GS::EmptyUniString;
    }
    const GS::UniString entry (path.GetSubstring (folder.GetLength (), path.GetLength () - folder.GetLength ()));
    if (entry.Contains ("/") || !MarketplaceInstalls::IsSafeName (entry)) {
        return GS::EmptyUniString;
    }
    return entry;
}

// A script's file name as the lists show it, without its .py (the details show the whole name)
static GS::UniString WithoutPyExtension (const GS::UniString& fileName)
{
    if (fileName.GetLength () > 3 && GS::UniString (fileName.GetSuffix (3)).Compare (".py", CaseInsensitive) == GS::UniString::Equal) {
        return GS::UniString (fileName.GetPrefix (fileName.GetLength () - 3));
    }
    return fileName;
}

// Where a script comes from, for the Script Manager's Installed tab, as a family (#4435) and its place in it:
// a script of this repository's builtin-scripts or marketplace folder is Built-in or Marketplace; one of a folder
// source of the office policy is Office, its place the source's name; a folder of config.json (localFolders, also
// one added there by hand) is Linked folders and a GitHub repository GitHub repositories, their names as the place;
// everything else is the user's own, Personal: the scripts they added and those of the custom-scripts folder (a
// subfolder's name as its place, as the dropdown's heading, #4380).
static void GetScriptSource (const Config::Repository* repo, const GS::UniString& sourceName, bool isUsersOwn, const GS::UniString& customFolderName,
    const OfficePolicy::FolderSource* officeFolder, GS::UniString& family, GS::UniString& place)
{
    family = FixedSourceName (ID_LOCAL_SCRIPT_STRINGS_MY_SCRIPTS);
    place.Clear ();
    if (isUsersOwn) {
        if (customFolderName.IsEmpty ()) {
            return;
        }
        // A subfolder named like one of the families is not a place of its own: it would read as that family.
        const GS::UniString reserved[] = { family, FixedSourceName (ID_LOCAL_SCRIPT_STRINGS_BUILT_IN), LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_MARKETPLACE),
            LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_OFFICE), LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_MY_SCRIPTS), LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_BUILT_IN),
            GS::UniString ("My scripts") };   // the name Personal had before #4435
        for (const GS::UniString& name : reserved) {
            if (customFolderName.Compare (name, CaseInsensitive) == GS::UniString::Equal) {
                return;
            }
        }
        place = customFolderName;
        return;
    }
    if (repo == nullptr) {
        if (officeFolder != nullptr) {
            family = LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_OFFICE);
            place = officeFolder->name;
        } else {
            family = LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_LINKED_FOLDERS);
            place = sourceName;
        }
        return;
    }
    if (IsTapirRepository (repo)) {
        GS::UniString folder = repo->relativeLoc;
        folder.Trim ();
        if (folder.BeginsWith (GS::UniChar ('/'))) {
            folder = GS::UniString (folder.GetSubstring (1, folder.GetLength () - 1));
        }
        if (folder.BeginsWith (GS::UniString ("builtin-scripts"))) {
            family = FixedSourceName (ID_LOCAL_SCRIPT_STRINGS_BUILT_IN);
            return;
        }
        if (folder.BeginsWith (GS::UniString ("marketplace"))) {
            family = LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_MARKETPLACE);
            return;
        }
    }
    family = LocalScriptText (ID_LOCAL_SCRIPT_STRINGS_GITHUB_REPOSITORIES);
    place = repo->displayName.IsEmpty () ? repo->repoOwner + "/" + repo->repoName : repo->displayName;
}

GS::Array<LocalScript> TapirPalette::GetLocalScripts () const
{
    GS::Array<LocalScript> scripts;
    const std::pair<const ScriptList*, bool> lists[] = {
        { &addedScripts, true },
        { &customScripts, true },
        { &listedScripts, false },
        { &marketplaceScripts, false }
    };
    for (const auto& list : lists) {
        for (const GS::Ref<PopUpItemData>& popUpItemData : *list.first) {
            if (popUpItemData->hiddenByKeptCopy || popUpItemData->heldByPolicy) {
                continue;
            }
            LocalScript script;
            script.fileLocation = popUpItemData->fileLocation;
            IO::Name name;
            if (popUpItemData->fileLocation.GetLastLocalName (&name) == NoError) {
                script.fileName = name.ToString ();
            }
            script.name = popUpItemData->info.title.IsEmpty () ? WithoutPyExtension (script.fileName) : popUpItemData->info.title;
            // A kept copy of a built-in script is still Built-in to the user; it is installed like a marketplace script.
            if (list.first != &marketplaceScripts) {
                const OfficePolicy::FolderSource* officeFolder = list.second || popUpItemData->repo != nullptr ? nullptr :
                    OfficePolicy::Current ().FindFolder (popUpItemData->fileLocation);
                GetScriptSource (popUpItemData->repo.get (), popUpItemData->sourceName, list.second, popUpItemData->customFolderName,
                    officeFolder, script.source, script.place);
            } else {
                script.source = FixedSourceName (popUpItemData->keptBuiltInEntry.IsEmpty () ? ID_LOCAL_SCRIPT_STRINGS_MARKETPLACE : ID_LOCAL_SCRIPT_STRINGS_BUILT_IN);
            }
            if (!popUpItemData->repoRelLoc.IsEmpty ()) {
                script.webUrl = GetScriptWebUrl (*popUpItemData);
            }
            script.isAdded = list.first == &addedScripts;
            if (list.first == &addedScripts) {
                script.kind = LocalScriptKind::Added;
            } else if (list.first == &customScripts) {
                script.kind = LocalScriptKind::Custom;
            } else if (list.first == &marketplaceScripts) {
                script.kind = LocalScriptKind::Marketplace;
                script.marketplaceSlug = popUpItemData->marketplaceSlug;
                script.builtInEntry = popUpItemData->keptBuiltInEntry;
            } else if (popUpItemData->repo == nullptr) {
                script.kind = LocalScriptKind::LocalFolder;
                script.folderPath = popUpItemData->localFolderPath;
            } else {
                script.kind = IsBuiltInScriptsRepository (*popUpItemData->repo) ? LocalScriptKind::BuiltIn : LocalScriptKind::Repository;
                script.builtInEntry = GetBuiltInEntry (popUpItemData->repo.get (), popUpItemData->repoRelLoc);
                script.repoOwner = popUpItemData->repo->repoOwner;
                script.repoName = popUpItemData->repo->repoName;
                script.repoFolder = popUpItemData->repo->relativeLoc;
            }
            script.isHidden = popUpItemData->marketplaceHidden || paletteState.IsHidden (GetScriptPath (*popUpItemData));
            script.isFavourite = IsFavouriteScript (*popUpItemData);
            script.arrangementKey = GetFavouriteKey (*popUpItemData);
            script.displayName = paletteState.DisplayName (script.arrangementKey);
            script.info = popUpItemData->info;
            scripts.Push (script);
        }
    }
    return scripts;
}

LocalScriptActions TapirPalette::GetLocalScriptActions ()
{
    LocalScriptActions actions;
    actions.getScripts = [this] () { return GetLocalScripts (); };
    actions.isRunning = [this] (const IO::Location& fileLocation) { return IsScriptRunning (fileLocation); };
    actions.run = [this] (const IO::Location& fileLocation) { RunListedScript (fileLocation); };
    actions.stop = [this] (const IO::Location& fileLocation) { StopScript (fileLocation); };
    actions.openWebpage = [] (const GS::UniString& url) { OpenUrl (url); };
    actions.shortcutKeys = [this] (const IO::Location& fileLocation) {
        const short slot = FindShortcutSlot (fileLocation);
        return slot < 0 ? GS::UniString () : GetShortcutKeys (slot);
    };
    actions.editFile = [] (const IO::Location& fileLocation) { OpenFileInEditor (fileLocation); };
    actions.showInFolder = [] (const IO::Location& fileLocation) { OpenFileInExplorer (fileLocation); };
    actions.openScriptsFolder = [] () {
        const IO::Location folder = GetCustomScriptsFolder ();
        IO::fileSystem.CreateFolderTree (folder);
        OpenFolderInExplorer (folder);
    };
    actions.remove = [this] (const IO::Location& fileLocation) { RemoveAddedScript (fileLocation); };
    actions.addScripts = [this] (const GS::Array<IO::Location>& files) { AddScriptFiles (files); };
    actions.addScriptWithDialog = [this] () { AddNewScript (); };
    actions.setHidden = [this] (const LocalScript& script, bool isHidden) { SetScriptHidden (script, isHidden); };
    actions.setDisplayName = [this] (const GS::UniString& key, const GS::UniString& name) {
        GS::UniString trimmed = name;
        trimmed.Trim ();
        paletteState.SetDisplayName (key, trimmed);
        paletteState.Save ();
        RebuildScriptPopUp (GetSelectedScript ());   // the dropdown shows it; the Script Manager reads the scripts again
    };
    actions.reload = [this] (bool download) { ReloadAllScripts (download); };
    actions.setFavourite = [this] (const LocalScript& script, bool isFavourite) {
        for (const GS::Ref<PopUpItemData>& popUpItemData : GetAllScripts ()) {
            if (popUpItemData->fileLocation == script.fileLocation) {
                SetFavourite (*popUpItemData, isFavourite);
                return;
            }
        }
    };
    actions.paletteState = [this] () -> PaletteState& { return paletteState; };
    actions.savePaletteState = [this] () { paletteState.Save (); };
    actions.defaultArrangement = [this] () { return GetDefaultArrangement (); };
    actions.arrangementChanged = [this] () {
        paletteState.Save ();
        RebuildScriptPopUp (GetSelectedScript ());
    };
    actions.scriptsFolder = [] () {
        const IO::Location folder = GetCustomScriptsFolder ();
        IO::fileSystem.CreateFolderTree (folder);
        return folder;
    };
    return actions;
}

// A marketplace script is hidden with "enabled" in installed.json, as before; any other one in palette.json.
void TapirPalette::SetScriptHidden (const LocalScript& script, bool isHidden)
{
    if (script.kind == LocalScriptKind::Marketplace) {
        MarketplaceInstalls::State state = MarketplaceInstalls::Load ();
        for (MarketplaceInstalls::InstalledScript& installed : state.scripts) {
            if (installed.slug == script.marketplaceSlug) {
                installed.enabled = !isHidden;
            }
        }
        MarketplaceInstalls::Save (state);
        ReloadMarketplaceScripts ();
        return;
    }
    for (const GS::Ref<PopUpItemData>& popUpItemData : GetAllScripts ()) {
        if (popUpItemData->fileLocation == script.fileLocation) {
            paletteState.SetHidden (GetScriptPath (*popUpItemData), isHidden);
        }
    }
    paletteState.Save ();
    const GS::Ref<PopUpItemData> selectedScript = GetSelectedScript ();
    RebuildScriptPopUp (selectedScript);   // a hidden selected script gives way to "Tapir"
    SelectedScriptChanged ();
}

// For the Script Manager after it added or removed a file, a folder or a repository: the scripts on disk are listed
// again; with download, the repositories are downloaded again too, as "Reload scripts..." does.
void TapirPalette::ReloadAllScripts (bool download)
{
    const GS::Ref<PopUpItemData> selectedScript = GetSelectedScript ();
    LoadScriptsToPopUp ();
    SelectScript (selectedScript);
    if (download) {
        StartRepositoryDownload (false);
    }
    SelectedScriptChanged ();
}

void TapirPalette::RunListedScript (const IO::Location& fileLocation)
{
    if (IsScriptRunning (fileLocation)) {
        return;
    }
    for (const GS::Ref<PopUpItemData>& popUpItemData : GetAllScripts ()) {
        if (popUpItemData->fileLocation == fileLocation) {
            RunOrStopScript (*popUpItemData);
            return;
        }
    }
}

void TapirPalette::StopScript (const IO::Location& fileLocation)
{
    RunningScript* runningScript = FindRunningScript (fileLocation);
    if (runningScript != nullptr) {
        KillScript (*runningScript, true);
    }
}

// Runs before every script start (ExecuteScript), so the palette's Run button and the shortcut slots follow the same
// rule. A script that needs a newer Tapir does not run; one not tested on this Archicad runs after a warning.
bool TapirPalette::ConfirmScriptRequirements (const PopUpItemData& popUpItemData)
{
    const ScriptInfo& info = popUpItemData.info;

    GS::UniString scriptName;
    IO::Name name;
    if (popUpItemData.fileLocation.GetLastLocalName (&name) == NoError) {
        scriptName = name.ToString ();
    }
    const GS::UniString title = PaletteText (ID_PALETTE_STRINGS_REQUIREMENT_TITLE);

    switch (CheckMinTapirVersion (info)) {
        case ScriptRequirements::MinTapirVersionResult::Malformed:
            WriteReport (DG_WARNING, PaletteText (ID_PALETTE_STRINGS_MIN_TAPIR_MALFORMED),
                scriptName.ToPrintf (), info.minTapirVersion.ToPrintf ());
            break;
        case ScriptRequirements::MinTapirVersionResult::TooOld:
            // The update dialog with the reason when a Tapir that is enough is known, else what stands in the way
            // (#4426). It does not run without the update, so this is shown whatever the update reminders are.
            OfferUpdateForScript (info.minTapirVersion,
                GS::UniString::Printf (PaletteText (ID_PALETTE_STRINGS_TAPIR_TOO_OLD_TEXT),
                    scriptName.ToPrintf (), info.minTapirVersion.ToPrintf (), ADDON_VERSION));
            return false;
        default:
            break;
    }

    if (!IsRunningArchicadListed (info)) {
        const short response = DGAlert (DG_WARNING, title,
            GS::UniString::Printf (PaletteText (ID_PALETTE_STRINGS_AC_NOT_LISTED_TEXT1),
                scriptName.ToPrintf (), JoinArchicadVersions (info.archicadVersions).ToPrintf (), static_cast<int> (VersionChecker::ArchicadMainVersion ())),
            PaletteText (ID_PALETTE_STRINGS_AC_NOT_LISTED_TEXT2),
            PaletteText (ID_PALETTE_STRINGS_RUN_ANYWAY),
            PaletteText (ID_PALETTE_STRINGS_CANCEL));
        if (response != DG_OK) {
            return false;
        }
    }
    return true;
}

// The selected script's summary and badge, on the script list and on the Run button (while the selected script
// does not run, when the button is Stop).
void TapirPalette::ItemToolTipRequested (const DG::ItemHelpEvent& ev, GS::UniString* toolTipText)
{
    if (toolTipText != nullptr && ev.GetSource () == &favouriteButton) {
        const GS::Ref<PopUpItemData> selectedScript = GetSelectedScript ();
        const bool isFavourite = selectedScript != nullptr && IsFavouriteScript (*selectedScript);
        *toolTipText = FavouriteText (isFavourite ? ID_PALETTE_FAVOURITE_STRINGS_REMOVE : ID_PALETTE_FAVOURITE_STRINGS_ADD);
        return;
    }
    if (toolTipText != nullptr && ev.GetSource () == &editButton) {
        if (!OfficePolicy::Current ().allowEdit) {
            *toolTipText = OfficePolicy::TurnedOffText ();
            return;
        }
        const GS::Ref<PopUpItemData> selectedScript = GetSelectedScript ();
        const bool editable = selectedScript == nullptr || selectedScript->repo == nullptr;
        *toolTipText = EditText (editable ? ID_PALETTE_EDIT_STRINGS_EDIT : ID_PALETTE_EDIT_STRINGS_NOT_EDITABLE);
        return;
    }

    if (toolTipText != nullptr && ev.GetSource () == &progressStopItem) {
        if (progress.stopDisplayed) {   // else, on the Mac, it is the grey Run triangle (UpdateProgressDisplay)
            *toolTipText = PaletteText (ID_PALETTE_STRINGS_STOP_TOOLTIP);
        }
        return;
    }
    if (toolTipText != nullptr && ev.GetSource () == &progressTextItem) {
        *toolTipText = ProgressToolTip ();   // the command that runs
        return;
    }

    const bool isPopUp = ev.GetSource () == &scriptSelectionPopUp;
    const bool isRunButton = ev.GetSource () == &runScriptButton;
    if (toolTipText == nullptr || !(isPopUp || isRunButton)) {
        return;
    }

    GS::Ref<PopUpItemData> popUpItemData = GetSelectedScript ();
    if (isRunButton && popUpItemData == nullptr) {
        *toolTipText = PaletteText (ID_PALETTE_STRINGS_CHOOSE_SCRIPT);
        return;
    }
    if (isRunButton && popUpItemData != nullptr && IsScriptRunning (popUpItemData->fileLocation)) {
        return;
    }

    // The Run button tells about an update that waits for Archicad to close
    GS::UniString pendingUpdateText;
    GS::UniString pendingVersion;
    if (isRunButton && GetPendingAddOnUpdate (pendingVersion)) {
        pendingUpdateText = GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_PENDING_TEXT), pendingVersion.ToPrintf ());
    }

    const GS::UniString description = popUpItemData != nullptr ? GetScriptDescription (popUpItemData->info) : GS::EmptyUniString;
    if (isRunButton) {
        if (description.IsEmpty () && pendingUpdateText.IsEmpty ()) {
            return;
        }
        GS::UniString text = PaletteText (ID_PALETTE_STRINGS_RUN_SCRIPT);
        if (!description.IsEmpty ()) {
            text += "\n" + description;
        }
        if (!pendingUpdateText.IsEmpty ()) {
            text += "\n\n" + pendingUpdateText;
        }
        *toolTipText = text;
    } else if (popUpItemData != nullptr) {
        // The script's description, and where it is: the names in the pop-up leave out the file's folder.
        IO::Location folder = popUpItemData->fileLocation;
        folder.DeleteLastLocalName ();
        GS::UniString text = description;
        if (!text.IsEmpty ()) {
            text += "\n\n";
        }
        *toolTipText = text + folder.ToDisplayText ();
    }
}

void TapirPalette::RunShortcutSlot (short slotIndex)
{
    // Uses DG_ERROR (pops an alert) rather than DG_WARNING (silently logged) for every failure
    // path here on purpose: a keyboard-shortcut-triggered action needs to be impossible to miss —
    // a report-log-only warning looks identical to "nothing happened" if the Report window isn't open.
    if (slotIndex >= 0 && slotIndex < ScriptShortcutSlotCount && policyShortcuts[slotIndex].isSet && policyShortcuts[slotIndex].location.IsEmpty ()) {
        // The office's script is not offered: never another one, and why
        WriteReport (DG_ERROR, GS::UniString ("%T"), policyShortcuts[slotIndex].problem.ToPrintf ());
        return;
    }
    const IO::Location slotLocation = GetShortcutSlot (slotIndex);
    if (slotLocation.IsEmpty ()) {
        WriteReport (DG_ERROR, PaletteText (ID_PALETTE_STRINGS_SLOT_EMPTY), (int) (slotIndex + 1));
        return;
    }

    // Like the Run button: the slot stops its script while it runs, and other scripts may run meanwhile.
    const ScriptList scripts = GetAllScripts ();
    for (const GS::Ref<PopUpItemData>& popUpItemData : scripts) {
        if (popUpItemData->fileLocation == slotLocation) {
            RunOrStopScript (*popUpItemData);
            return;
        }
    }
    RunningScript* runningScript = FindRunningScript (slotLocation);
    if (runningScript != nullptr) {
        // still running after the script list was reloaded without it
        KillScript (*runningScript, true);
        return;
    }
    WriteReport (DG_ERROR, PaletteText (ID_PALETTE_STRINGS_SLOT_SCRIPT_NOT_FOUND),
        (int) (slotIndex + 1), (int) scripts.GetSize ());
}

void TapirPalette::GetAvailableScripts (GS::Array<std::pair<GS::UniString, IO::Location>>& outScripts)
{
    outScripts.Clear ();
    for (const GS::Ref<PopUpItemData>& popUpItemData : GetAllScripts ()) {
        outScripts.Push ({ GetScriptLabel (*popUpItemData), popUpItemData->fileLocation });
    }
}

IO::Location TapirPalette::GetShortcutSlot (short slotIndex) const
{
    if (slotIndex < 0 || slotIndex >= ScriptShortcutSlotCount) {
        return IO::Location ();
    }
    if (policyShortcuts[slotIndex].isSet) {
        return policyShortcuts[slotIndex].location;
    }
    return scriptShortcutSlots[slotIndex];
}

bool TapirPalette::IsShortcutSetByPolicy (short slotIndex) const
{
    return slotIndex >= 0 && slotIndex < ScriptShortcutSlotCount && policyShortcuts[slotIndex].isSet;
}

void TapirPalette::SetShortcutSlot (short slotIndex, const IO::Location& location)
{
    // The person cannot change a slot the office policy sets
    if (slotIndex < 0 || slotIndex >= ScriptShortcutSlotCount || policyShortcuts[slotIndex].isSet) {
        return;
    }
    // A script only ever occupies one slot — clear it from any other slot first.
    if (!location.IsEmpty ()) {
        for (short slot = 0; slot < ScriptShortcutSlotCount; ++slot) {
            if (scriptShortcutSlots[slot] == location) {
                scriptShortcutSlots[slot] = IO::Location ();
            }
        }
    }
    scriptShortcutSlots[slotIndex] = location;
    SaveScriptsToPreferences ();
    RefreshScriptListShortcutLabels ();
    // Refresh every slot: the dedup loop above may have cleared another one.
    ApplyAllShortcutMenuItemTexts ();
}

GS::UniString TapirPalette::GetShortcutLabel (short slotIndex) const
{
    if (slotIndex < 0 || slotIndex >= ScriptShortcutSlotCount) {
        return GS::EmptyUniString;
    }
    if (policyShortcuts[slotIndex].isSet) {
        return policyShortcuts[slotIndex].label;
    }
    return scriptShortcutLabels[slotIndex];
}

void TapirPalette::SetShortcutLabel (short slotIndex, const GS::UniString& label)
{
    if (slotIndex < 0 || slotIndex >= ScriptShortcutSlotCount || policyShortcuts[slotIndex].isSet) {
        return;
    }
    if (scriptShortcutLabels[slotIndex] == label) {
        return;
    }
    scriptShortcutLabels[slotIndex] = label;
    ApplyShortcutMenuItemText (slotIndex);
    SaveScriptsToPreferences ();
}

// scriptSelectionPopUp items get "  [Shortcut N]" appended when the script backing them is assigned
// to a slot, so both "which slot is this" and "what's already taken" are visible while just browsing
// the normal script dropdown, not only inside the dedicated Shortcuts dialog.
void TapirPalette::RefreshScriptListShortcutLabels ()
{
    RefreshRunningMarks ();   // sets each script's label, with its running mark
}

// The menu item of each shortcut slot (the menu commands 32020-32025 that keys are given to in Work Environment).
static API_MenuItemRef ShortcutMenuItemRef (short slotIndex)
{
    static const short menuResIds[TapirPalette::ScriptShortcutSlotCount] = {
        ID_ADDON_MENU_RUNSCRIPT_1, ID_ADDON_MENU_RUNSCRIPT_2, ID_ADDON_MENU_RUNSCRIPT_3,
        ID_ADDON_MENU_RUNSCRIPT_4, ID_ADDON_MENU_RUNSCRIPT_5, ID_ADDON_MENU_RUNSCRIPT_6
    };
    API_MenuItemRef itemRef = {};
    itemRef.menuResID = menuResIds[slotIndex];
    itemRef.itemIndex = ID_ADDON_MENU_RUNSCRIPT_ITEM;
    return itemRef;
}

short TapirPalette::FindShortcutSlot (const IO::Location& location) const
{
    if (location.IsEmpty ()) {
        return -1;
    }
    // The office's slot first: the person may still have the same script on one of their own
    for (short slot = 0; slot < ScriptShortcutSlotCount; ++slot) {
        if (policyShortcuts[slot].isSet && policyShortcuts[slot].location == location) {
            return slot;
        }
    }
    for (short slot = 0; slot < ScriptShortcutSlotCount; ++slot) {
        if (!policyShortcuts[slot].isSet && scriptShortcutSlots[slot] == location) {
            return slot;
        }
    }
    return -1;
}

// The rule of OfficePolicy.hpp's "shortcuts" (#4422): each slot it sets holds the script of the source it names among
// the scripts listed now, which are only those the policy offers; when there is none, nothing, and the Report window
// says why, once each time the policy is read.
void TapirPalette::ApplyPolicyShortcuts ()
{
    const OfficePolicy::Policy& policy = OfficePolicy::Current ();
    const ScriptList scripts = GetAllScripts ();
    const MarketplaceInstalls::State installs = policy.shortcuts.empty () ? MarketplaceInstalls::State () : MarketplaceInstalls::Load ();
    bool changed = false;
    for (short slot = 0; slot < ScriptShortcutSlotCount; ++slot) {
        PolicyShortcut next;
        const OfficePolicy::ShortcutSetting* setting = policy.FindShortcut (slot);
        if (setting != nullptr) {
            next.isSet = true;
            const OfficePolicy::NamedSource* source = policy.FindSource (setting->source);
            GS::UniString scriptName;
            if (source == nullptr) {
                next.problem = GS::UniString::Printf (GetLocalizedString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_SHORTCUT_NO_SOURCE),
                    (int) (slot + 1), setting->source.ToPrintf ());
            } else {
                for (const GS::Ref<PopUpItemData>& popUpItemData : scripts) {
                    bool matches = false;
                    switch (source->kind) {
                        case OfficePolicy::NamedSource::Kind::Folder:
                            matches = popUpItemData->repo == nullptr && popUpItemData->marketplaceSlug.IsEmpty () && !source->folderPath.IsEmpty () &&
                                OfficePolicy::RelativePath (popUpItemData->fileLocation, IO::Location (source->folderPath)).Compare (setting->script, CaseInsensitive) == GS::UniString::Equal;
                            break;
                        case OfficePolicy::NamedSource::Kind::BuiltIn:
                            // The built-in script, or the copy of it the person keeps (#3047), which is listed instead
                            matches = GetBuiltInEntry (popUpItemData->repo.get (), popUpItemData->repoRelLoc).Compare (setting->script, CaseInsensitive) == GS::UniString::Equal ||
                                (!popUpItemData->keptBuiltInEntry.IsEmpty () && popUpItemData->keptBuiltInEntry.Compare (setting->script, CaseInsensitive) == GS::UniString::Equal);
                            break;
                        case OfficePolicy::NamedSource::Kind::Marketplace:
                            matches = popUpItemData->keptBuiltInEntry.IsEmpty () && !popUpItemData->marketplaceSlug.IsEmpty () && popUpItemData->marketplaceSlug == setting->script;
                            break;
                    }
                    if (matches) {
                        next.location = popUpItemData->fileLocation;
                        break;
                    }
                }
                if (next.location.IsEmpty ()) {
                    switch (source->kind) {
                        case OfficePolicy::NamedSource::Kind::Folder:
                            next.problem = GS::UniString::Printf (GetLocalizedString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_SHORTCUT_NOT_IN_FOLDER),
                                (int) (slot + 1), setting->script.ToPrintf (), source->name.ToPrintf (), source->folderPath.ToPrintf ());
                            break;
                        case OfficePolicy::NamedSource::Kind::BuiltIn:
                            next.problem = GS::UniString::Printf (GetLocalizedString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_SHORTCUT_NOT_BUILT_IN),
                                (int) (slot + 1), setting->script.ToPrintf ());
                            break;
                        case OfficePolicy::NamedSource::Kind::Marketplace:
                            next.problem = GS::UniString::Printf (GetLocalizedString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_SHORTCUT_NOT_INSTALLED),
                                (int) (slot + 1), setting->script.ToPrintf ());
                            break;
                    }
                } else if (source->kind == OfficePolicy::NamedSource::Kind::Marketplace) {
                    const MarketplaceInstalls::InstalledScript* installed = installs.Find (setting->script);
                    if (installed != nullptr) {
                        scriptName = installed->name;
                    }
                }
            }
            if (!next.location.IsEmpty ()) {
                IO::Name fileName;
                if (scriptName.IsEmpty () && next.location.GetLastLocalName (&fileName) == NoError) {
                    fileName.DeleteExtension ();
                    scriptName = fileName.ToString ();
                }
                // The policy's menu name, else "Tapir: " and the script's name, as the Script Manager names a slot
                next.label = !setting->name.IsEmpty () ? setting->name :
                    GS::UniString::Printf (PaletteText (ID_PALETTE_STRINGS_SHORTCUT_WE_TEXT), scriptName.ToPrintf ());
            }
        }
        PolicyShortcut& current = policyShortcuts[slot];
        if (current.isSet != next.isSet || current.location != next.location || current.label != next.label) {
            changed = true;
        }
        current = next;
        if (!next.problem.IsEmpty () && next.problem != reportedPolicyShortcutProblems[slot]) {
            ACAPI_WriteReport (GS::UniString ("%T"), false, next.problem.ToPrintf ());
        }
        reportedPolicyShortcutProblems[slot] = next.problem;
    }
    if (changed) {
        ApplyAllShortcutMenuItemTexts ();
    }
}


// Archicad's API can read the keys of the add-on's menu items but cannot assign one: the keys are set by the
// user in Options > Work Environment > Keyboard Shortcuts (docs/limits/).
GS::UniString TapirPalette::GetShortcutKeys (short slotIndex) const
{
    GS::UniString keys;
#if defined (TAPIR_HAS_MENU_ITEM_API)
    if (slotIndex < 0 || slotIndex >= ScriptShortcutSlotCount) {
        return keys;
    }
    const auto menuItem = ACAPI::UI::Menu::CreateMenuManager ().GetMenuItem (ShortcutMenuItemRef (slotIndex));
    if (menuItem.IsErr ()) {
        return keys;
    }
    for (const GS::UniString& shortcut : menuItem->GetShortcuts ()) {
        if (shortcut.IsEmpty ()) {
            continue;
        }
        if (!keys.IsEmpty ()) {
            keys += ", ";
        }
        keys += shortcut;
    }
#else
    (void) slotIndex;
#endif
    return keys;
}

void TapirPalette::ApplyShortcutMenuItemText (short slotIndex)
{
    if (slotIndex < 0 || slotIndex >= ScriptShortcutSlotCount) {
        return;
    }

    // The office policy's slot (#4422) has its menu name, and its script or none
    const IO::Location slotLocation = GetShortcutSlot (slotIndex);
    GS::UniString label = GetShortcutLabel (slotIndex);
    if (label.IsEmpty ()) {
        label = GS::UniString::Printf (PaletteText (ID_PALETTE_STRINGS_SHORTCUT_DEFAULT_LABEL), (int) (slotIndex + 1));
    }

    API_MenuItemRef itemRef = ShortcutMenuItemRef (slotIndex);
    ACAPI_MenuItem_SetMenuItemText (&itemRef, nullptr, &label);

#if defined (TAPIR_HAS_MENU_ITEM_API)
    // Work Environment lists the six commands under their resource names, all "Run Script Shortcut N", so each is
    // named after the script of its slot, e.g. "Tapir: element_heatmap" (short: toolbars show it too).
    auto menuItem = ACAPI::UI::Menu::CreateMenuManager ().GetMenuItem (itemRef);
    if (menuItem.IsOk ()) {
        GS::UniString workEnvironmentText = GS::UniString::Printf (PaletteText (ID_PALETTE_STRINGS_SHORTCUT_DEFAULT_LABEL), (int) (slotIndex + 1));
        IO::Name scriptName;
        if (!slotLocation.IsEmpty () && slotLocation.GetLastLocalName (&scriptName) == NoError) {
            scriptName.DeleteExtension ();
            workEnvironmentText = GS::UniString::Printf (PaletteText (ID_PALETTE_STRINGS_SHORTCUT_WE_TEXT), scriptName.ToString ().ToPrintf ());
        }
        menuItem->SetWorkEnvironmentText (workEnvironmentText);
    }
#endif

    // The API offers no way to hide add-on menu items, so slots without an
    // assigned script are disabled (greyed out) instead.
    GSFlags itemFlags = {};
    ACAPI_MenuItem_GetMenuItemFlags (&itemRef, &itemFlags);
    if (slotLocation.IsEmpty ()) {
        itemFlags |= API_MenuItemDisabled;
    } else {
        itemFlags &= ~API_MenuItemDisabled;
    }
    ACAPI_MenuItem_SetMenuItemFlags (&itemRef, &itemFlags);
}

void TapirPalette::ApplyAllShortcutMenuItemTexts ()
{
    for (short slot = 0; slot < ScriptShortcutSlotCount; ++slot) {
        ApplyShortcutMenuItemText (slot);
    }
}

GSErrCode TapirPalette::PaletteControlCallBack (Int32, API_PaletteMessageID messageID, GS::IntPtr param)
{
    switch (messageID) {
        case APIPalMsg_OpenPalette:
            Instance ().Show ();
            break;

        case APIPalMsg_ClosePalette:
            if (!HasInstance ())
                break;
            Instance ().Hide ();
            break;

        case APIPalMsg_HidePalette_Begin:
            if (HasInstance () && Instance ().IsVisible ()) {
                Instance ().Hide ();
                isHiddenByArchicad = true;
            }
            break;

        case APIPalMsg_HidePalette_End:
            if (isHiddenByArchicad && HasInstance () && !Instance ().IsVisible ())
                Instance ().Show ();
            isHiddenByArchicad = false;
            break;

        case APIPalMsg_IsPaletteVisible:
            *(reinterpret_cast<bool*> (param)) = HasInstance () && Instance ().IsVisible ();
            break;

        default:
            break;
    }

    return NoError;
}

GSErrCode TapirPalette::RegisterPaletteControlCallBack ()
{
    return ACAPI_RegisterModelessWindow (
                    GS::CalculateHashValue (paletteGuid),
                    PaletteControlCallBack,
                    API_PalEnabled_FloorPlan + API_PalEnabled_Section + API_PalEnabled_Elevation +
                    API_PalEnabled_InteriorElevation + API_PalEnabled_3D + API_PalEnabled_Detail +
                    API_PalEnabled_Worksheet + API_PalEnabled_Layout + API_PalEnabled_DocumentFrom3D,
                    GSGuid2APIGuid (paletteGuid));
}

// ---- Stopping a script ----
//
// GS::Process::Kill ends only the process the palette started. For a Python script that is uv, and the Python
// process(es) uv started kept running without a parent (issue #769): a script waiting for something, such as a
// ShowScriptUI page, went on in the background, and a second run of it competed with it for the same Archicad.
// So Stop ends the started process together with all of its descendants. GS::Process gives no process id: the
// started process is found just after the start, among the child processes of this Archicad that did not run
// before it was started and are not the started process of another running script, by the file name of its
// executable. Scripts run at the same time (issue #1819), but they are started one after the other on the main
// thread, and the Add-On waits for its other uv runs, so this is unambiguous. A script that is not Python may run
// as its interpreter (a shell script as bash, a .bat as cmd.exe), so when no file name matches, the first started
// of those child processes is taken. Stop then finds the process again by its id and start time. A process id
// can be reused, so a process is taken as the child of another only when it started after it.

#if defined (WINDOWS)
using ProcessId = DWORD;
#else
using ProcessId = pid_t;
#endif

struct ProcessInfo {
    ProcessId     id = 0;
    ProcessId     parentId = 0;
    GS::UInt64    startTime = 0;     // in platform units, only compared with each other
    GS::UniString executableName;    // the file name without the folder
};

#if defined (WINDOWS)

static ProcessId GetThisProcessId ()
{
    return GetCurrentProcessId ();
}

static GS::Array<ProcessInfo> ListProcesses ()
{
    GS::Array<ProcessInfo> processes;
    const HANDLE snapshot = CreateToolhelp32Snapshot (TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return processes;
    }
    PROCESSENTRY32W entry = {};
    entry.dwSize = static_cast<DWORD> (sizeof (entry));
    for (BOOL hasEntry = Process32FirstW (snapshot, &entry); hasEntry; hasEntry = Process32NextW (snapshot, &entry)) {
        ProcessInfo info;
        info.id = entry.th32ProcessID;
        info.parentId = entry.th32ParentProcessID;
        info.executableName = GS::UniString (reinterpret_cast<const GS::UniChar::Layout*> (entry.szExeFile), static_cast<USize> (wcslen (entry.szExeFile)));
        const HANDLE processHandle = OpenProcess (PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID);
        if (processHandle != nullptr) {
            FILETIME creationTime = {}, exitTime = {}, kernelTime = {}, userTime = {};
            if (GetProcessTimes (processHandle, &creationTime, &exitTime, &kernelTime, &userTime)) {
                info.startTime = (static_cast<GS::UInt64> (creationTime.dwHighDateTime) << 32) | creationTime.dwLowDateTime;
            }
            CloseHandle (processHandle);
        }
        processes.Push (info);
    }
    CloseHandle (snapshot);
    return processes;
}

static void KillProcess (ProcessId id)
{
    const HANDLE processHandle = OpenProcess (PROCESS_TERMINATE, FALSE, id);
    if (processHandle != nullptr) {
        TerminateProcess (processHandle, 1);
        CloseHandle (processHandle);
    }
}

// Windows file names are case-insensitive, and the command may name uv without its .exe extension
static GS::UniString NormalizeExecutableName (const GS::UniString& name)
{
    constexpr USize extensionLength = 4;
    if (name.GetLength () > extensionLength &&
        GS::UniString (name.GetSubstring (name.GetLength () - extensionLength, extensionLength)).Compare (".exe", CaseInsensitive) == GS::UniString::Equal) {
        return GS::UniString (name.GetSubstring (0, name.GetLength () - extensionLength));
    }
    return name;
}

static bool IsSameExecutableName (const GS::UniString& name1, const GS::UniString& name2)
{
    return NormalizeExecutableName (name1).Compare (NormalizeExecutableName (name2), CaseInsensitive) == GS::UniString::Equal;
}

#else

static ProcessId GetThisProcessId ()
{
    return getpid ();
}

static GS::Array<ProcessInfo> ListProcesses ()
{
    GS::Array<ProcessInfo> processes;
    int name[] = { CTL_KERN, KERN_PROC, KERN_PROC_ALL, 0 };
    size_t size = 0;
    if (sysctl (name, 4, nullptr, &size, nullptr, 0) != 0) {
        return processes;
    }
    std::vector<kinfo_proc> entries (size / sizeof (kinfo_proc) + 32);   // room for processes started since the size was asked
    size = entries.size () * sizeof (kinfo_proc);
    if (sysctl (name, 4, entries.data (), &size, nullptr, 0) != 0) {
        return processes;
    }
    entries.resize (size / sizeof (kinfo_proc));
    for (const kinfo_proc& entry : entries) {
        ProcessInfo info;
        info.id = entry.kp_proc.p_pid;
        info.parentId = entry.kp_eproc.e_ppid;
        info.startTime = static_cast<GS::UInt64> (entry.kp_proc.p_starttime.tv_sec) * 1000000 + static_cast<GS::UInt64> (entry.kp_proc.p_starttime.tv_usec);
        char path[PROC_PIDPATHINFO_MAXSIZE] = {};
        const char* executableName = entry.kp_proc.p_comm;   // the name cut to 16 characters, for processes whose path cannot be read
        if (proc_pidpath (entry.kp_proc.p_pid, path, sizeof (path)) > 0) {
            const char* lastSlash = strrchr (path, '/');
            executableName = lastSlash != nullptr ? lastSlash + 1 : path;
        }
        info.executableName = GS::UniString (executableName, static_cast<USize> (strlen (executableName)), CC_UTF8);
        processes.Push (info);
    }
    return processes;
}

static void KillProcess (ProcessId id)
{
    kill (id, SIGKILL);
}

static bool IsSameExecutableName (const GS::UniString& name1, const GS::UniString& name2)
{
    return name1 == name2;
}

#endif

// The file name of the command's executable: the command is an absolute path, or on Windows the bare "uv"
static GS::UniString GetExecutableName (const GS::UniString& command)
{
    UIndex nameStart = 0;
    for (UIndex i = 0; i < command.GetLength (); ++i) {
        const GS::UniChar ch = command.GetChar (i);
        if (ch == '/' || ch == '\\') {
            nameStart = i + 1;
        }
    }
    return GS::UniString (command.GetSubstring (nameStart, command.GetLength () - nameStart));
}

static bool IsChildOf (const ProcessInfo& process, const ProcessInfo& parent)
{
    return process.parentId == parent.id && process.id != parent.id && process.startTime >= parent.startTime;
}

static void CollectDescendants (const GS::Array<ProcessInfo>& processes, const ProcessInfo& parent, GS::Array<ProcessId>& descendants)
{
    for (const ProcessInfo& process : processes) {
        if (IsChildOf (process, parent) && !descendants.Contains (process.id)) {
            descendants.Push (process.id);
            CollectDescendants (processes, process, descendants);
        }
    }
}

static const ProcessInfo* FindThisProcess (const GS::Array<ProcessInfo>& processes)
{
    for (const ProcessInfo& process : processes) {
        if (process.id == GetThisProcessId ()) {
            return &process;
        }
    }
    return nullptr;
}

// The ids of the running processes this Archicad started
static GS::Array<GS::UInt64> ListChildProcessIds ()
{
    GS::Array<GS::UInt64> childIds;
    const GS::Array<ProcessInfo> processes = ListProcesses ();
    const ProcessInfo* thisProcess = FindThisProcess (processes);
    if (thisProcess == nullptr) {
        return childIds;
    }
    for (const ProcessInfo& process : processes) {
        if (IsChildOf (process, *thisProcess)) {
            childIds.Push (static_cast<GS::UInt64> (process.id));
        }
    }
    return childIds;
}

// The process this Archicad has just started for the command: a child process that did not run before it was
// started (childIdsBeforeStart) and is not the started process of another running script (otherStartedIds).
// Returns false when it is not found.
static bool FindStartedProcess (const GS::UniString& command, const GS::Array<GS::UInt64>& childIdsBeforeStart,
    const GS::Array<GS::UInt64>& otherStartedIds, ProcessInfo& result)
{
    const GS::Array<ProcessInfo> processes = ListProcesses ();
    const GS::UniString executableName = GetExecutableName (command);

    const ProcessInfo* thisProcess = FindThisProcess (processes);
    if (thisProcess == nullptr) {
        return false;
    }

    const ProcessInfo* startedProcess = nullptr;   // the most recently started one, should there be more
    const ProcessInfo* firstNewChild = nullptr;
    for (const ProcessInfo& process : processes) {
        const GS::UInt64 id = static_cast<GS::UInt64> (process.id);
        if (!IsChildOf (process, *thisProcess) || childIdsBeforeStart.Contains (id) || otherStartedIds.Contains (id)) {
            continue;
        }
        if (IsSameExecutableName (process.executableName, executableName) &&
            (startedProcess == nullptr || process.startTime > startedProcess->startTime)) {
            startedProcess = &process;
        }
        if (firstNewChild == nullptr || process.startTime < firstNewChild->startTime) {
            firstNewChild = &process;
        }
    }
    if (startedProcess == nullptr) {
        startedProcess = firstNewChild;
    }
    if (startedProcess == nullptr) {
        return false;
    }
    result = *startedProcess;
    return true;
}

// The processes started by the given process (found by its id and start time, as the id may be reused), the
// processes those started, and so on. Returns false when the process is not found.
static bool FindDescendantsOfProcess (GS::UInt64 id, GS::UInt64 startTime, GS::Array<ProcessId>& descendants)
{
    const GS::Array<ProcessInfo> processes = ListProcesses ();
    for (const ProcessInfo& process : processes) {
        if (static_cast<GS::UInt64> (process.id) == id && process.startTime == startTime) {
            CollectDescendants (processes, process, descendants);
            return true;
        }
    }
    return false;
}

void TapirPalette::KillScript (RunningScript& script, bool reportNotFound)
{
    // Found before Kill: afterwards the descendants have no parent any more (macOS gives them to launchd), and
    // the id of the ended process may be reused
    if (!quitting) {
        ScriptRunResults::Instance ().ScriptStopRequested (script.fileLocation);   // its exit code then shows "Stopped", not an error
    }
    GS::Array<ProcessId> descendants;
    const bool found = script.startedProcessFound &&
        FindDescendantsOfProcess (script.startedProcessId, script.startedProcessStartTime, descendants);
    script.process.Kill ();
    if (!found && reportNotFound) {
        WriteReport (DG_WARNING, "[%T] %T", script.scriptName.ToPrintf (), PaletteText (ID_PALETTE_STRINGS_PROCESSES_NOT_FOUND).ToPrintf ());
    }
    for (const ProcessId descendant : descendants) {
        KillProcess (descendant);
    }
}

TapirPalette::RunningScript* TapirPalette::FindRunningScript (const IO::Location& fileLocation) const
{
    for (const std::unique_ptr<RunningScript>& script : runningScripts) {
        if (!script->ended && script->fileLocation == fileLocation) {
            return script.get ();
        }
    }
    return nullptr;
}

void TapirPalette::RunOrStopScript (const PopUpItemData& popUpItemData)
{
    RunningScript* runningScript = FindRunningScript (popUpItemData.fileLocation);
    if (runningScript != nullptr) {
        KillScript (*runningScript, true);
        return;
    }
    if (isUpdatingAddOn) {
        return;
    }
    if (Config::Instance ().AskUpdatingAddOnBeforeEachExecution () && UpdateAddOn ()) {
        return;
    }
    ExecuteScript (popUpItemData);
}

void TapirPalette::RemoveEndedScript (const GS::UniString& scriptId)
{
    // A script that showed its progress and ended without taking it away leaves no ring behind; another script that
    // still runs shows its own again with its next ShowScriptProgress. Nor does the spinner wait for its next command.
    EndScriptProgress ();
    EndSpinnerWait ();
    // The output reader posted this as its last step, so it returns at once. A reader that still does not
    // return in time is kept, and removed with the next ended script; an ended script no longer counts as running.
    for (auto it = runningScripts.begin (); it != runningScripts.end ();) {
        RunningScript& script = **it;
        const bool isEnded = script.ended || script.scriptId == scriptId;
        if (isEnded && script.executor.Wait (GS::Timeout (0, 0, 0, 500 /*ms*/))) {
            it = runningScripts.erase (it);
        } else {
            ++it;
        }
    }
}

// The value of an environment variable in Archicad's environment, empty when it is not set. The name must be ASCII.
static GS::UniString GetEnvironmentVariableValue (const char* name)
{
#if defined (WINDOWS)
    const std::string nameStr (name);
    const std::wstring nameW (nameStr.begin (), nameStr.end ());
    const DWORD valueSize = GetEnvironmentVariableW (nameW.c_str (), nullptr, 0);
    if (valueSize == 0) {
        return GS::EmptyUniString;
    }
    std::vector<wchar_t> valueW (valueSize + 1, L'\0');
    if (GetEnvironmentVariableW (nameW.c_str (), valueW.data (), valueSize) >= valueSize) {
        return GS::EmptyUniString;
    }
    return GS::UniString (reinterpret_cast<const GS::UniChar::Layout*> (valueW.data ()));
#else
    const char* value = getenv (name);
    return value == nullptr ? GS::EmptyUniString : GS::UniString (value, CC_UTF8);
#endif
}

// Sets an environment variable in Archicad's environment while this object exists, so that only the process
// started meanwhile inherits it, then puts back the value Archicad had. The name must be ASCII; the value may
// be any text (a path with the user's name in it, for example).
class ScopedEnvironmentVariable {
public:
    ScopedEnvironmentVariable (const char* _name, const GS::UniString& value) : name (_name)
    {
#if defined (WINDOWS)
        const std::wstring nameW (name.begin (), name.end ());
        const DWORD oldValueSize = GetEnvironmentVariableW (nameW.c_str (), nullptr, 0);
        std::vector<wchar_t> oldValueW (oldValueSize + 1);
        hasOldValue = oldValueSize > 0 && GetEnvironmentVariableW (nameW.c_str (), oldValueW.data (), oldValueSize) < oldValueSize;
        if (hasOldValue) {
            oldValue = std::wstring (oldValueW.data ());
        }
        const std::wstring valueW (reinterpret_cast<const wchar_t*> (value.ToUStr ().Get ()));
        SetEnvironmentVariableW (nameW.c_str (), valueW.c_str ());
#else
        const char* old = getenv (name.c_str ());
        hasOldValue = old != nullptr;
        if (hasOldValue) {
            oldValue = old;
        }
        const std::string valueStr (value.ToCStr (CC_UTF8).Get ());
        setenv (name.c_str (), valueStr.c_str (), 1);
#endif
    }

    ~ScopedEnvironmentVariable ()
    {
#if defined (WINDOWS)
        const std::wstring nameW (name.begin (), name.end ());
        SetEnvironmentVariableW (nameW.c_str (), hasOldValue ? oldValue.c_str () : nullptr);
#else
        if (hasOldValue) {
            setenv (name.c_str (), oldValue.c_str (), 1);
        } else {
            unsetenv (name.c_str ());
        }
#endif
    }

    ScopedEnvironmentVariable (const ScopedEnvironmentVariable&) = delete;
    ScopedEnvironmentVariable& operator= (const ScopedEnvironmentVariable&) = delete;

private:
    const std::string name;
    bool hasOldValue = false;
#if defined (WINDOWS)
    std::wstring oldValue;
#else
    std::string oldValue;
#endif
};

// Starts every line of the text with "[<script name>] ", so that the output of scripts running at the same time
// can be told apart in the Report window.
static GS::UniString PrefixLines (const GS::UniString& scriptName, const GS::UniString& text)
{
    const GS::UniString prefix = "[" + scriptName + "] ";
    const USize length = text.GetLength ();
    GS::UniString result;
    UIndex lineStart = 0;
    for (UIndex i = 0; i < length; ++i) {
        if (text[i] == '\n') {
            result += prefix + GS::UniString (text.GetSubstring (lineStart, i + 1 - lineStart));
            lineStart = i + 1;
        }
    }
    if (lineStart < length) {
        result += prefix + GS::UniString (text.GetSubstring (lineStart, length - lineStart));
    }
    return result;
}

// The folder of the built-in scripts the palette downloaded from the Tapir repository (see AddScriptsFromRepositories),
// which holds the helpers utilities/ and aclib/ that marketplace scripts import (issue #2608). Empty when the
// helpers are not there, for example because the download failed or the repository was removed from the config.
static GS::UniString GetBuiltInHelpersPath ()
{
    IO::Location folderLoc = GetTapirTemporaryFolder ();
    folderLoc.AppendToLocal (IO::Name ("ENZYME-APD"));
    folderLoc.AppendToLocal (IO::Name ("tapir-archicad-automation"));
    folderLoc.AppendToLocal (IO::Name ("builtin-scripts"));

    for (const char* helper : { "utilities", "aclib" }) {
        IO::Location initLoc = folderLoc;
        initLoc.AppendToLocal (IO::Name (helper));
        initLoc.AppendToLocal (IO::Name ("__init__.py"));
        bool exists = false;
        if (IO::fileSystem.Contains (initLoc, &exists) != NoError || !exists) {
            return GS::EmptyUniString;
        }
    }

    GS::UniString folderPath;
    folderLoc.ToPath (&folderPath);
    return folderPath;
}

// PYTHONPATH for a Python script: the folder of the built-in scripts' helpers, followed by the PYTHONPATH the user
// already has. Python looks in the script's own folder first, so a script that ships its own copies of the helpers
// still uses those. Empty when the helpers were not downloaded, then PYTHONPATH is left as it is.
static GS::UniString GetPythonPathWithBuiltInHelpers ()
{
    const GS::UniString helpersPath = GetBuiltInHelpersPath ();
    if (helpersPath.IsEmpty ()) {
        return GS::EmptyUniString;
    }

    const GS::UniString oldPythonPath = GetEnvironmentVariableValue ("PYTHONPATH");
    if (oldPythonPath.IsEmpty ()) {
        return helpersPath;
    }
#if defined (WINDOWS)
    return helpersPath + ";" + oldPythonPath;
#else
    return helpersPath + ":" + oldPythonPath;
#endif
}

static void RestoreBuiltInScriptsBeforeRun (const Config::Repository& repo);

void TapirPalette::ExecuteScript (const PopUpItemData& popUpItemData)
{
    if (!ConfirmScriptRequirements (popUpItemData)) {
        return;
    }
    // The script finds its helpers utilities/ and aclib/ next to it, also when a cleaner deleted them (#4516).
    if (popUpItemData.repo != nullptr) {
        RestoreBuiltInScriptsBeforeRun (*popUpItemData.repo);
    }

    paletteState.AddRecent (GetScriptPath (popUpItemData));
    paletteState.Save ();

    GS::UniString filePath;
    popUpItemData.fileLocation.ToPath (&filePath);

    // Reads the output of one script. Several run at the same time, one for each running script, each on the
    // thread of its script's executor. The RunningScript is removed only after this has returned.
    class UIUpdaterThread : public GS::Runnable
    {
        RunningScript& script;
        GS::Process& process;
        const GS::UniString scriptId;
        const GS::UniString scriptName;
        const IO::Location fileLocation;   // a copy, read on the reader thread
        const bool runWithUv;

        // The script's Script UI window is free for other scripts once it ended or was stopped, and the palette
        // forgets the script, so its Run button and shortcut slot start it again. The Script Manager shows how it
        // ended.
        class ScriptEndedTask : public GS::Runnable {
            GS::UniString scriptId;
            IO::Location fileLocation;
            int exitCode;
        public:
            ScriptEndedTask (const GS::UniString& _scriptId, const IO::Location& _fileLocation, int _exitCode)
                : scriptId(_scriptId), fileLocation(_fileLocation), exitCode(_exitCode)
            {}
            virtual void Run ()
            {
                ForgetPostedTask (this);
                ScriptUIPalette::ReleaseScript (scriptId);
                TapirPalette::Instance ().RemoveEndedScript (scriptId);
                TapirPalette::Instance ().RefreshRunningMarks ();
                TapirPalette::Instance ().SetRunButtonIcon ();
                ScriptRunResults::Instance ().ScriptEnded (fileLocation, exitCode);
            }
        };

        class IconUpdateTask : public GS::Runnable {
        public:
            IconUpdateTask () = default;
            virtual void Run ()
            {
                ForgetPostedTask (this);
                TapirPalette::Instance ().SetRunButtonIcon ();
            }
        };
        // The text is the script's output, never a format string. The Report window gets it with the script's name
        // before each line, the Script Manager as the script wrote it.
        class OutputUpdateTask : public GS::Runnable {
            short type;
            GS::UniString text;
            IO::Location fileLocation;
            GS::UniString output;
        public:
            OutputUpdateTask (short _type, const GS::UniString& _text, const IO::Location& _fileLocation, const GS::UniString& _output)
                : type(_type), text(_text), fileLocation(_fileLocation), output(_output)
            {}
            virtual void Run ()
            {
                ForgetPostedTask (this);
                ScriptRunResults::Instance ().ScriptOutput (fileLocation, output);
                TapirPalette::Instance ().WriteReport (type, "%T", text.ToPrintf ());
            }
        };
        // The text is read from the resources in Run, on the main thread, not on the reader thread.
        class ExitCodeReportTask : public GS::Runnable {
            GS::UniString scriptName;
            int exitCode;
        public:
            ExitCodeReportTask (const GS::UniString& _scriptName, int _exitCode) : scriptName(_scriptName), exitCode(_exitCode)
            {}
            virtual void Run ()
            {
                ForgetPostedTask (this);
                const GS::UniString text = GS::UniString::Printf (PaletteText (ID_PALETTE_STRINGS_EXIT_CODE), exitCode);
                TapirPalette::Instance ().WriteReport (DG_INFORMATION, "%T", PrefixLines (scriptName, text).ToPrintf ());
            }
        };
#if defined (macintosh)
        // The hint for a uv that aborted (exit code 134), also read from the resources on the main thread.
        class AbortedUvHintTask : public GS::Runnable {
            GS::UniString scriptName;
        public:
            explicit AbortedUvHintTask (const GS::UniString& _scriptName) : scriptName(_scriptName)
            {}
            virtual void Run ()
            {
                ForgetPostedTask (this);
                TapirPalette::Instance ().WriteReport (DG_ERROR, "%T", PrefixLines (scriptName, UvManager::GetAbortedUvHint ()).ToPrintf ());
            }
        };
#endif

        void ProcessStderrBlock (const GS::UniString& stderrContent)
        {
            if (stderrContent.IsEmpty ()) {
                return;
            }

#ifdef ServerMainVers_3000
            const GS::UniString lowerContent = stderrContent.GetLowerCased ();
#else
            const GS::UniString lowerContent = stderrContent.ToLowerCase ();
#endif

            const GS::UniString text = PrefixLines (scriptName, stderrContent);
            if (lowerContent.Contains ("error:") || lowerContent.Contains ("failed") || lowerContent.Contains ("traceback (most recent call last)")) {
                Post (new OutputUpdateTask (DG_ERROR, text, fileLocation, stderrContent));
                return;
            }
            if (lowerContent.Contains ("warning:")) {
                Post (new OutputUpdateTask (DG_WARNING, text, fileLocation, stderrContent));
                return;
            }
            Post (new OutputUpdateTask (DG_INFORMATION, text, fileLocation, stderrContent));
        }

        // A task posted while Archicad is closing would only run after the add-on has been unloaded.
        static void Post (const GS::RunnableTask& task)
        {
            if (!quitting) {
                KeepPostedTask (task);
                GS::MessageLoopExecutor ().Execute (task);
            }
        }

    public:
        UIUpdaterThread (RunningScript& _script, bool _runWithUv)
            : script(_script), process(_script.process), scriptId(_script.scriptId), scriptName(_script.scriptName), fileLocation(_script.fileLocation), runWithUv(_runWithUv)
        {
        }
        GS::UniString ReadFromChannel (GS::IBinaryChannel& channel)
        {
            if (channel.GetAvailable () <= 0) {
                return GS::EmptyUniString;
            }

            const GS::USize uSize = static_cast<GS::USize> (channel.GetAvailable ());
            std::unique_ptr<char[]> buffer (new char[uSize + 1]);

            GS::IBinaryChannelUtilities::ReadFully (channel, buffer.get (), uSize);
            return SafeUTF8String (buffer.get (), uSize);
        }
        void ReadFromChannels ()
        {
            const GS::UniString stdError = ReadFromChannel (process.GetStandardErrorChannel ());
            ProcessStderrBlock (stdError);

            const GS::UniString stdOutput = ReadFromChannel (process.GetStandardOutputChannel ());
            if (!stdOutput.IsEmpty ()) {
                Post (new OutputUpdateTask (DG_INFORMATION, PrefixLines (scriptName, stdOutput), fileLocation, stdOutput));
            }
        }
        virtual void Run () override final
        {
            Post (new IconUpdateTask ());

            const GS::Timeout Timeout = {0, 0, 0, 10 /*ms*/};
            while (!process.WaitFor (Timeout)) {
                if (quitting) {
                    return;   // StopRunningScriptOnQuit kills the process and waits for this thread
                }
                ReadFromChannels ();
            }
            if (quitting) {
                return;
            }

            const int exitCode = process.GetExitCode ();
            ReadFromChannels ();
            script.ended = true;   // no longer running; the last thing done with script

            Post (new ExitCodeReportTask (scriptName, exitCode));
#if defined (macintosh)
            // Exit code 134 is an abort (SIGABRT). uv builds that need a newer macOS than the one running
            // abort at start with "macOS <x> or later required" (issue #392).
            if (runWithUv && exitCode == 134) {
                Post (new AbortedUvHintTask (scriptName));
            }
#endif
            Post (new ScriptEndedTask (scriptId, fileLocation, exitCode));   // last: it removes the script once this has returned
        }
    };

    IO::Name scriptFileName;
    popUpItemData.fileLocation.GetLastLocalName (&scriptFileName);
    const GS::UniString scriptName = scriptFileName.ToString ();
    GS::UniString scriptId;

    try {
        WriteReport (DG_INFORMATION, "%T", PrefixLines (scriptName,
            GS::UniString::Printf (PaletteText (ID_PALETTE_STRINGS_EXECUTING_WITH_UV), filePath.ToPrintf ())).ToPrintf ());

        GS::UniString command;
        GS::Array<GS::UniString> argv;
        if (filePath.EndsWith (".py")) {
            const GS::UniString uvCommand = uvManager.GetUvExecutablePath ();
            if (uvCommand.IsEmpty ()) {
                // An alert was already shown to the user inside the manager, so we just exit.
                ScriptRunResults::Instance ().ScriptNotStarted (popUpItemData.fileLocation, scriptName, true);
                return;
            }
            command = uvCommand;
            argv = {"run"};
            argv.Append (uvManager.GetPythonSelectionArgs ());
            if (popUpItemData.uvProjectPath.IsEmpty ()) {
                argv.Append ({"--script", filePath});
            } else {
                // uv ignores pyproject.toml with --script; --project runs the script in the configured project
                // (a script with inline metadata still runs with its own dependencies).
                argv.Append ({"--project", popUpItemData.uvProjectPath, filePath});
            }
            argv.Append ({"--port", GS::ValueToUniString (GetConnectionPort ())});
            if (popUpItemData.repo != nullptr) {
                const GS::UniString token = CurrentRepositoryToken (*popUpItemData.repo);
                if (!token.IsEmpty ()) {
                    argv.Append ({"--token", token});
                }
            }
        } else {
            command = filePath;
            argv = {"--port", GS::ValueToUniString (GetConnectionPort ())};
        }

        constexpr bool redirectStandardOutput = true;
        constexpr bool redirectStandardInput = false;
        constexpr bool redirectStandardError = true;
        const GS::Array<GS::UInt64> childProcessIdsBeforeStart = ListChildProcessIds ();

        // Every started script gets its own id in TAPIR_SCRIPT_ID, which aclib passes to the Script UI commands as
        // scriptId, so that each script has its own Script UI window, titled with the script's name (issue #1819).
        // The id of this Archicad's process keeps the ids of two Archicads apart.
        scriptId = "tapir-" + GS::ValueToUniString (static_cast<GS::UInt32> (GetThisProcessId ())) +
            "-" + GS::ValueToUniString (++startedScriptCount);
        ScriptUIPalette::SetScriptName (scriptId, scriptName);

        std::unique_ptr<RunningScript> script (new RunningScript ());
        script->fileLocation = popUpItemData.fileLocation;
        script->scriptName = scriptName;
        script->scriptId = scriptId;
        {
            const ScopedEnvironmentVariable scriptIdVariable ("TAPIR_SCRIPT_ID", scriptId);
            // A Python script finds the helpers utilities and aclib of the built-in scripts even when it runs from a
            // local folder that has no copies of them, such as a marketplace script installed by hand (issue #2608).
            std::unique_ptr<ScopedEnvironmentVariable> pythonPathVariable;
            if (filePath.EndsWith (".py")) {
                const GS::UniString pythonPath = GetPythonPathWithBuiltInHelpers ();
                if (!pythonPath.IsEmpty ()) {
                    pythonPathVariable.reset (new ScopedEnvironmentVariable ("PYTHONPATH", pythonPath));
                }
            }
#if defined (WINDOWS)
            // Python writes to a pipe in the system code page unless told otherwise (cp932 on Japanese
            // Windows), while the output is read as UTF-8. PYTHONIOENCODING makes the script's standard
            // streams UTF-8, so non-ASCII output stays readable. It is set in Archicad's environment only
            // while the process is started, and only when the user has not set it.
            const wchar_t* pythonIOEncodingName = L"PYTHONIOENCODING";
            const bool setPythonIOEncoding = GetEnvironmentVariableW (pythonIOEncodingName, nullptr, 0) == 0 &&
                SetEnvironmentVariableW (pythonIOEncodingName, L"utf-8") != 0;
            const GS::OnExit restorePythonIOEncoding ([&] () {
                if (setPythonIOEncoding) {
                    SetEnvironmentVariableW (pythonIOEncodingName, nullptr);
                }
            });
#endif
            script->process = GS::Process::Create (command, argv, GS::Process::CreateNoWindow, redirectStandardOutput, redirectStandardInput, redirectStandardError);
        }
        if (!script->process.IsValid ()) {
            ScriptUIPalette::ReleaseScript (scriptId);
            ScriptRunResults::Instance ().ScriptNotStarted (popUpItemData.fileLocation, scriptName, filePath.EndsWith (".py"));
            WriteReport (DG_ERROR, PaletteText (ID_PALETTE_STRINGS_UV_START_FAILED));
            return;
        }

        // The started process is found now, while it surely runs and before another script is started: later the
        // processes started meanwhile for other scripts would be among the new child processes too. Scripts are
        // only started here, on the main thread, one after the other.
        GS::Array<GS::UInt64> otherStartedIds;
        for (const std::unique_ptr<RunningScript>& other : runningScripts) {
            if (other->startedProcessFound) {
                otherStartedIds.Push (other->startedProcessId);
            }
        }
        ProcessInfo startedProcess;
        if (FindStartedProcess (command, childProcessIdsBeforeStart, otherStartedIds, startedProcess)) {
            script->startedProcessFound = true;
            script->startedProcessId = static_cast<GS::UInt64> (startedProcess.id);
            script->startedProcessStartTime = startedProcess.startTime;
        }

        RunningScript& startedScript = *script;
        runningScripts.push_back (std::move (script));
        // Before the reader starts, so that the panel keeps all of the script's output.
        ScriptRunResults::Instance ().ScriptStarted (popUpItemData.fileLocation, scriptName);
        startedScript.executor.Execute (new UIUpdaterThread (startedScript, filePath.EndsWith (".py")));
    } catch (const GS::ProcessException&) {
        if (!scriptId.IsEmpty ()) {
            ScriptUIPalette::ReleaseScript (scriptId);
        }
        ScriptRunResults::Instance ().ScriptNotStarted (popUpItemData.fileLocation, scriptName, false);
        WriteReport (DG_ERROR, PaletteText (ID_PALETTE_STRINGS_EXECUTE_FAILED), filePath.ToPrintf ());
    } catch (...) {
        if (!scriptId.IsEmpty ()) {
            ScriptUIPalette::ReleaseScript (scriptId);
        }
        ScriptRunResults::Instance ().ScriptNotStarted (popUpItemData.fileLocation, scriptName, false);
        WriteReport (DG_ERROR, PaletteText (ID_PALETTE_STRINGS_EXECUTE_UNEXPECTED), filePath.ToPrintf ());
    }
    RefreshRunningMarks ();
    SetRunButtonIcon ();
}

// The helper folders the scripts import, aclib, utilities and content, and a package's __init__.py, are no scripts:
// no list shows them, from any source, but they stay where they are, so the scripts still import them.
static bool IsHelperFolderName (const GS::UniString& name)
{
    for (const char* helper : { "aclib", "utilities", "content" }) {
        if (name.Compare (helper, CaseInsensitive) == GS::UniString::Equal) {
            return true;
        }
    }
    return false;
}

static bool IsPackageInitFile (const GS::UniString& fileName)
{
    return fileName.Compare ("__init__.py", CaseInsensitive) == GS::UniString::Equal;
}

// A file of a source by its path in the source ("sub/folder/script.py"): in a helper folder, or an __init__.py
static bool IsHelperPath (const GS::UniString& relativePath)
{
    GS::UniString rest = relativePath;
    rest.ReplaceAll ("\\", "/");
    for (UIndex slash = rest.FindFirst ('/'); slash != MaxUIndex; slash = rest.FindFirst ('/')) {
        if (IsHelperFolderName (GS::UniString (rest.GetPrefix (slash)))) {
            return true;
        }
        rest = GS::UniString (rest.GetSuffix (rest.GetLength () - slash - 1));
    }
    return IsPackageInitFile (rest);
}

bool TapirPalette::PrepareScript (PopUpItemData& popUpData)
{
    if (!IsValidLocation (popUpData.fileLocation)) {
        return false;
    }

    IO::Name name;
    popUpData.fileLocation.GetLastLocalName (&name);
    if (IsPackageInitFile (name.ToString ())) {
        return false;
    }

#if defined (macintosh)
    if (name.ToString ().BeginsWith ('.')) {
        return false;
    }
#endif

    if (popUpData.repo) {
        const Config::Repository* repo = popUpData.repo.get ();
        if (repo->displayName.IsEmpty ()) {
            popUpData.baseDisplayText = name.ToString () + " (" + repo->repoOwner + "/" + repo->repoName + ")";
        } else {
            popUpData.baseDisplayText = name.ToString () + " (" + repo->displayName + ")";
        }
    } else if (!popUpData.sourceName.IsEmpty ()) {
        popUpData.baseDisplayText = name.ToString () + " (" + popUpData.sourceName + ")";
    } else {
        popUpData.baseDisplayText = name.ToString ();
    }
    popUpData.info = ReadScriptInfo (popUpData.fileLocation);

    return true;
}

// The folder of the uv project configured as uvProject (a path relative to baseFolderLoc, with '/' or '\'
// separators, "." for baseFolderLoc itself, optionally ending in pyproject.toml), or empty when none is
// configured or the path leaves baseFolderLoc.
static GS::UniString GetUvProjectPath (const IO::Location& baseFolderLoc, const GS::UniString& configuredUvProject)
{
    GS::UniString uvProject = configuredUvProject;
    uvProject.Trim ();
    if (uvProject.IsEmpty ()) {
        return GS::EmptyUniString;
    }

    IO::Location projectLoc = baseFolderLoc;
    GS::UniString lastName;
    UIndex nameStart = 0;
    for (UIndex i = 0; i <= uvProject.GetLength (); ++i) {
        if (i < uvProject.GetLength () && uvProject[i] != '/' && uvProject[i] != '\\') {
            continue;
        }
        GS::UniString name (uvProject.GetSubstring (nameStart, i - nameStart));
        name.Trim ();
        nameStart = i + 1;
        if (name.IsEmpty () || name == ".") {
            continue;
        }
        if (name == "..") {
            ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_UV_PROJECT_OUTSIDE), false, uvProject.ToPrintf ());
            return GS::EmptyUniString;
        }
        projectLoc.AppendToLocal (IO::Name (name));
        lastName = name;
    }
    if (lastName.Compare ("pyproject.toml", CaseInsensitive) == GS::UniString::Equal) {
        projectLoc.DeleteLastLocalName ();
    }

    GS::UniString projectPath;
    projectLoc.ToPath (&projectPath);
    return projectPath;
}

// The file in a repository's download folder that records what was downloaded (RepositoryDownloadState). It is no
// file of the repository: CollectFilesInFolder leaves it out.
static const GS::UniString RepositoryDownloadStateFileName (".tapir-download-state");
// The file in the built-in scripts' folder that records which pack of the add-on they were written out from
// (UnpackBuiltInScripts). It is no file of the repository either.
static const GS::UniString BuiltInScriptsPackIdFileName (".tapir-built-in-scripts");

// Collects every file below folderLoc as (folder-relative path with '/' separators, file location),
// mirroring the paths a repository's listing gives (ListGitHubFolder).
static void CollectFilesInFolder (const IO::Location& folderLoc, const GS::UniString& relativePrefix, std::map<GS::UniString, IO::Location>& files)
{
    IO::Folder folder (folderLoc);
    if (folder.GetStatus () != NoError) {
        return;
    }

    folder.Enumerate ([&] (const IO::Name& name, bool isFolder) {
        if (relativePrefix.IsEmpty () && !isFolder &&
            (name.ToString () == RepositoryDownloadStateFileName || name.ToString () == BuiltInScriptsPackIdFileName)) {
            return;
        }
        const GS::UniString relativePath = relativePrefix.IsEmpty () ? name.ToString () : relativePrefix + "/" + name.ToString ();
        const IO::Location entryLoc (folderLoc, name);
        if (isFolder) {
            CollectFilesInFolder (entryLoc, relativePath, files);
        } else {
            files[relativePath] = entryLoc;
        }
    });
}

// Deletes the downloads of the repositories that are no longer in the config: the folders <owner>/<name> of the
// Tapir temporary folder that no configured repository downloads to. The folder used to be deleted as a whole on
// every reload; now each repository's folder is kept until it has been listed again (AddScriptsFromRepositories).
static void DeleteDownloadsOfRemovedRepositories (const IO::Location& tapirTempFolder, const std::vector<Config::Repository>& repositories)
{
    IO::Folder tempFolder (tapirTempFolder);
    if (tempFolder.GetStatus () != NoError) {
        return;
    }

    GS::Array<IO::Location> foldersToDelete;
    tempFolder.Enumerate ([&] (const IO::Name& ownerName, bool isFolder) {
        const IO::Location ownerLoc (tapirTempFolder, ownerName);
        if (!isFolder) {
            foldersToDelete.Push (ownerLoc);
            return;
        }
        bool ownerUsed = false;
        GS::Array<IO::Location> unusedRepoFolders;
        IO::Folder ownerFolder (ownerLoc);
        if (ownerFolder.GetStatus () == NoError) {
            ownerFolder.Enumerate ([&] (const IO::Name& repoName, bool /*isFolder*/) {
                bool used = false;
                for (const Config::Repository& repo : repositories) {
                    if (repo.repoOwner == ownerName.ToString () && repo.repoName == repoName.ToString ()) {
                        used = true;
                        break;
                    }
                }
                if (used) {
                    ownerUsed = true;
                } else {
                    unusedRepoFolders.Push (IO::Location (ownerLoc, repoName));
                }
            });
        }
        if (ownerUsed) {
            foldersToDelete.Append (unusedRepoFolders);
        } else {
            foldersToDelete.Push (ownerLoc);
        }
    });

    for (const IO::Location& folderLoc : foldersToDelete) {
        IO::fileSystem.Delete (folderLoc);
    }
}

// What the repository download thread got from one configured repository.
struct RepositoryDownload {
    GS::UniString repoOwner;
    GS::UniString repoName;
    // false: the repository could not be listed (offline, a timeout, GitHub's limit of requests) or the download
    // was stopped; the files downloaded before stay (#2731)
    bool listed = false;
    // GitHub answered that nothing changed since the last download (304 Not Modified): no file was downloaded
    bool unchanged = false;
    std::vector<std::pair<GS::UniString, std::vector<char>>> files;   // the new and changed files: path in the repository -> content
    RepositoryDownloadState state;                                     // every file that is to be on disk once they are written
};

// The folder of a repository's downloads in the Tapir temporary folder: <owner>/<name>, which holds the files under
// their path in the repository.
static IO::Location RepositoryDownloadFolder (const IO::Location& tapirTempFolder, const GS::UniString& repoOwner, const GS::UniString& repoName)
{
    IO::RelativeLocation repoRelativeLoc (repoOwner);
    repoRelativeLoc.Append (IO::Name (repoName));
    IO::Location repoDownloadLoc = tapirTempFolder;
    repoDownloadLoc.AppendToLocal (repoRelativeLoc);
    return repoDownloadLoc;
}

static bool GetFileLength (const IO::Location& fileLoc, UInt64& length)
{
    length = 0;
    IO::File file (fileLoc, IO::File::OnNotFound::Fail);
    if (file.GetStatus () != NoError || file.Open (IO::File::ReadMode) != NoError || file.GetDataLength (&length) != NoError) {
        return false;
    }
    return true;
}

// What was downloaded of the repository the last time, as far as it is still on disk: a file deleted or changed
// since (its size differs) is downloaded again. An empty state, for the same repository, folder and
// excludeFromDownload pattern, when there is none or it is of another configuration. On the main thread.
// The state of a repository nothing was downloaded of yet: the next download lists every folder and downloads every
// file.
static RepositoryDownloadState EmptyRepositoryDownloadStateOf (const Config::Repository& repo)
{
    RepositoryDownloadState empty;
    empty.source = ToUtf8String (repo.repoOwner + "/" + repo.repoName + "/" + repo.relativeLoc);
    empty.exclude = ToUtf8String (repo.excludeFromDownloadPattern);
    return empty;
}

static RepositoryDownloadState ReadRepositoryDownloadStateOf (const IO::Location& tapirTempFolder, const Config::Repository& repo)
{
    const RepositoryDownloadState empty = EmptyRepositoryDownloadStateOf (repo);

    const IO::Location repoDownloadLoc = RepositoryDownloadFolder (tapirTempFolder, repo.repoOwner, repo.repoName);
    IO::Location stateLoc = repoDownloadLoc;
    stateLoc.AppendToLocal (IO::Name (RepositoryDownloadStateFileName));
    IO::File stateFile (stateLoc, IO::File::OnNotFound::Fail);
    UInt64 length = 0;
    if (stateFile.GetStatus () != NoError || stateFile.Open (IO::File::ReadMode) != NoError ||
        stateFile.GetDataLength (&length) != NoError || length == 0 || length > 16ull * 1024 * 1024) {
        return empty;
    }
    std::string text (static_cast<size_t> (length), '\0');
    USize read = 0;
    if (stateFile.ReadBin (&text[0], static_cast<USize> (length), &read) != NoError || read != length) {
        return empty;
    }
    stateFile.Close ();

    RepositoryDownloadState state;
    if (!ReadRepositoryDownloadState (text, state) || state.source != empty.source || state.exclude != empty.exclude) {
        return empty;
    }
    std::vector<std::string> gone;
    for (const auto& file : state.files) {
        IO::Location fileLoc = repoDownloadLoc;
        fileLoc.AppendToLocal (IO::RelativeLocation (FromUtf8String (file.first)));
        UInt64 fileLength = 0;
        if (!GetFileLength (fileLoc, fileLength) || fileLength != file.second.size) {
            gone.push_back (file.first);
        }
    }
    for (const std::string& path : gone) {
        ForgetDownloadedFile (state, path);
    }
    return state;
}

// Downloads what changed below one listed folder of a repository since the last download (previous). A subfolder
// whose git tree is the one of the last download is not listed, and its files are kept as they are; every other
// subfolder is listed and gone through the same way, and every file whose git blob is new or changed is downloaded.
// download.state gets every file that is to be on disk. Returns false when a subfolder could not be listed or the
// download was stopped: nothing is written then, as before. complete becomes false when a file could not be
// downloaded: the state then keeps the file as it was (or leaves it out), and no ETag or tree vouches for it, so
// the next download tries it again. counts gets every request and the size of its answer. Runs on the repository
// download thread.
static bool DownloadChangedFiles (
    const Config::Repository& repo,
    const std::vector<GitHubEntry>& entries,
    const RepositoryDownloadState& previous,
    const FilterPattern& excludeFromDownload,
    const std::map<GS::UniString, GS::UniString>& headers,
    RepositoryDownload& download,
    bool& complete,
    RepositoryDownloadCounts& counts,
    DeferredReports& reports,
    const std::atomic<bool>& cancelled)
{
    for (const GitHubEntry& entry : entries) {
        if (cancelled) {
            return false;
        }
        const std::string path = ToUtf8String (entry.path);
        if (entry.isFolder) {
            const auto known = previous.folders.find (path);
            if (known != previous.folders.end () && !entry.sha.empty () && known->second == entry.sha) {
                download.state.folders[path] = entry.sha;
                for (const auto& folder : previous.folders) {
                    if (IsPathBelow (folder.first, path)) {
                        download.state.folders.insert (folder);
                    }
                }
                for (const auto& file : previous.files) {
                    if (IsPathBelow (file.first, path)) {
                        download.state.files.insert (file);
                    }
                }
                continue;
            }
            std::vector<GitHubEntry> folderEntries;
            std::string ignoredEtag;
            if (ListGitHubFolder (repo, entry.path, std::string (), folderEntries, ignoredEtag, counts, reports, cancelled) != GitHubListing::Listed) {
                return false;
            }
            bool folderComplete = true;
            if (!DownloadChangedFiles (repo, folderEntries, previous, excludeFromDownload, headers, download, folderComplete, counts, reports, cancelled)) {
                return false;
            }
            if (folderComplete && !entry.sha.empty ()) {
                download.state.folders[path] = entry.sha;
            }
            complete = complete && folderComplete;
            continue;
        }

        const GS::UniString repoLoc = repo.repoOwner + "/" + repo.repoName + "/" + entry.path;
        if (excludeFromDownload.Matches (repoLoc.ToCStr ().Get ())) {
            reports.push_back ([=] () { ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_SKIP_DOWNLOAD_EXCLUDED), false, repoLoc.ToPrintf ()); });
            continue;
        }
        const auto known = previous.files.find (path);
        if (known != previous.files.end () && !entry.sha.empty () && known->second.sha == entry.sha) {
            download.state.files.insert (*known);
            continue;
        }
        // A failed download (e.g. the timeout) skips this file only; a file downloaded before stays until it can be
        // downloaded again.
        std::vector<char> content;
        int statusCode = 0;
        bool downloaded = false;
        ++counts.fileRequests;
        try {
            content = DownloadFileContent (entry.downloadUrl, headers, statusCode);
            counts.bytes += static_cast<std::uint64_t> (content.size ());
            if (statusCode != 200) {
                reports.push_back ([=] () { ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_DOWNLOAD_FAILED_WITH_STATUS), false, repoLoc.ToPrintf (), statusCode); });
            } else {
                downloaded = true;
            }
        } catch (const GS::Exception& e) {
            const GS::UniString errorText = GetExceptionText (e);
            reports.push_back ([=] () { ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_DOWNLOAD_FAILED_WITH_ERROR), false, repoLoc.ToPrintf (), errorText.ToPrintf ()); });
        } catch (...) {
            reports.push_back ([=] () { ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_DOWNLOAD_FAILED), false, repoLoc.ToPrintf ()); });
        }
        if (!downloaded) {
            complete = false;
            if (known != previous.files.end ()) {
                download.state.files.insert (*known);
            }
            continue;
        }
        ++counts.filesDownloaded;
        reports.push_back ([=] () { ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_DOWNLOADED), false, repoLoc.ToPrintf ()); });
        RepositoryDownloadState::File file;
        file.sha = entry.sha;
        file.size = static_cast<std::uint64_t> (content.size ());
        download.state.files[path] = file;
        download.files.emplace_back (entry.path, std::move (content));
    }
    return true;
}

// Downloads the new and changed files of the configured repositories into memory: for each, one request asks GitHub
// whether its folder changed since the last download (previousStates, in the same order), and when it did, only the
// changed subfolders are listed and only the changed files downloaded. Runs on the repository download thread: it
// uses no palette member and no Archicad API function, its Report window lines go to reports, and it sends no
// request once cancelled is set (Archicad is closing). The main thread writes the files (WriteRepositoryDownloads).
// counts gets what it sent and got (GetAddOnStartupStatistics).
static std::vector<RepositoryDownload> DownloadRepositories (
    const std::vector<Config::Repository>& repositories,
    const std::vector<RepositoryDownloadState>& previousStates,
    RepositoryDownloadCounts& counts,
    DeferredReports& reports,
    const std::atomic<bool>& cancelled)
{
    const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now ();
    counts = RepositoryDownloadCounts ();
    counts.allListed = true;
    std::vector<RepositoryDownload> downloads;
    for (size_t index = 0; index < repositories.size () && index < previousStates.size (); ++index) {
        if (cancelled) {
            counts.allListed = false;
            break;
        }
        ++counts.repositories;
        const Config::Repository& repo = repositories[index];
        const RepositoryDownloadState& previous = previousStates[index];
        RepositoryDownload download;
        download.repoOwner = repo.repoOwner;
        download.repoName = repo.repoName;
        download.state.source = previous.source;
        download.state.exclude = previous.exclude;

        const FilterPattern excludeFromDownload = ReadFilterPattern (repo.excludeFromDownloadPattern);
        if (excludeFromDownload.IsInvalid ()) {
            const GS::UniString sourceName = repo.repoOwner + "/" + repo.repoName;
            const GS::UniString pattern = repo.excludeFromDownloadPattern;
            const GS::UniString error (excludeFromDownload.Error ().c_str ());
            reports.push_back ([=] () {
                ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_INVALID_FILTER_PATTERN), false,
                    GS::UniString ("excludeFromDownloadPattern").ToPrintf (), sourceName.ToPrintf (), pattern.ToPrintf (), error.ToPrintf ());
            });
        }
        std::map<GS::UniString, GS::UniString> headers;
        if (!repo.token.IsEmpty ()) {
            headers.emplace ("Authorization", "Bearer " + repo.token);
        }

        std::vector<GitHubEntry> entries;
        std::string etag;
        const GitHubListing listing = ListGitHubFolder (repo, GS::EmptyUniString, previous.etag, entries, etag, counts, reports, cancelled);
        if (listing == GitHubListing::NotModified) {
            download.listed = true;
            download.unchanged = true;
            download.state = previous;
        } else if (listing == GitHubListing::Listed) {
            bool complete = true;
            download.listed = DownloadChangedFiles (repo, entries, previous, excludeFromDownload, headers, download, complete, counts, reports, cancelled);
            if (download.listed && complete) {
                download.state.etag = etag;
            }
        }
        if (!download.listed) {
            download.files.clear ();
            counts.allListed = false;
        }
        downloads.push_back (std::move (download));
    }
    counts.milliseconds = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now () - start).count ();
    return downloads;
}

// On the main thread: writes the new and changed files of each repository that was listed, under their path in the
// repository, deletes its files that are no longer in it, and records what is on disk now (RepositoryDownloadState)
// for the next download. A repository that could not be listed keeps the files downloaded before. Returns false
// when a repository could not be listed. filesWritten: the files it wrote. tapirTempFolder: the Tapir temporary
// folder (GetTapirTemporaryFolder), or the scratch folder of MeasureRepositoryDownload.
static bool WriteRepositoryDownloads (const IO::Location& tapirTempFolder, const std::vector<RepositoryDownload>& downloads, UInt32& filesWritten)
{
    bool allListed = true;
    filesWritten = 0;
    for (const RepositoryDownload& download : downloads) {
        IO::RelativeLocation repoRelativeLoc (download.repoOwner);
        repoRelativeLoc.Append (IO::Name (download.repoName));
        const IO::Location repoDownloadLoc = RepositoryDownloadFolder (tapirTempFolder, download.repoOwner, download.repoName);

        if (!download.listed) {
            allListed = false;
            std::map<GS::UniString, IO::Location> earlierFiles;
            CollectFilesInFolder (repoDownloadLoc, GS::EmptyUniString, earlierFiles);
            if (!earlierFiles.empty ()) {
                ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_USING_EARLIER_DOWNLOAD), false, download.repoOwner.ToPrintf (), download.repoName.ToPrintf ());
            }
            continue;
        }

        RepositoryDownloadState state = download.state;
        for (const auto& file : download.files) {
            IO::RelativeLocation relLoc = repoRelativeLoc;
            relLoc.Append (IO::RelativeLocation (file.first));
            if (SaveBuiltInScript (tapirTempFolder, relLoc, file.second)) {
                ++filesWritten;
            } else {
                ForgetDownloadedFile (state, ToUtf8String (file.first));
            }
        }

        // The files of the repository that are no longer in it (or left out of the download) go, as the whole folder
        // used to be deleted before every download.
        std::map<GS::UniString, IO::Location> onDisk;
        CollectFilesInFolder (repoDownloadLoc, GS::EmptyUniString, onDisk);
        for (const auto& file : onDisk) {
            if (state.files.find (ToUtf8String (file.first)) == state.files.end ()) {
                IO::fileSystem.Delete (file.second);
            }
        }

        IO::fileSystem.CreateFolderTree (repoDownloadLoc);
        const std::string stateText = WriteRepositoryDownloadState (state);
        const std::vector<char> stateBytes (stateText.begin (), stateText.end ());
        SaveBuiltInScript (repoDownloadLoc, IO::RelativeLocation (RepositoryDownloadStateFileName), stateBytes);
    }
    return allListed;
}

// The built-in scripts: the default repository entry of Documents/Tapir/config.json (Config::GetDefaults), the
// builtin-scripts folder of the Tapir repository. They are not downloaded from GitHub: the add-on carries them,
// packed at build time (Tools/PackBuiltInScripts.py), and writes them out to where the download used to put them, so
// the palette lists them and the scripts find their helpers as before. They are the scripts of the add-on's own
// release, which use the commands it has, and they change when Tapir is updated.
static bool IsBuiltInScriptsRepository (const Config::Repository& repo)
{
    std::string relativeLoc = ToUtf8String (repo.relativeLoc);
    while (!relativeLoc.empty () && (relativeLoc.front () == '/' || relativeLoc.front () == '\\')) {
        relativeLoc.erase (0, 1);
    }
    while (!relativeLoc.empty () && (relativeLoc.back () == '/' || relativeLoc.back () == '\\')) {
        relativeLoc.pop_back ();
    }
    return repo.repoOwner.Compare ("ENZYME-APD", CaseInsensitive) == GS::UniString::Equal &&
        repo.repoName.Compare ("tapir-archicad-automation", CaseInsensitive) == GS::UniString::Equal &&
        FromUtf8String (relativeLoc).Compare ("builtin-scripts", CaseInsensitive) == GS::UniString::Equal;
}

// The configured repositories that are downloaded from GitHub: all but the built-in scripts.
static std::vector<Config::Repository> RepositoriesToDownload ()
{
    std::vector<Config::Repository> repositories;
    for (const Config::Repository& repo : Config::Instance ().Repositories ()) {
        if (!IsBuiltInScriptsRepository (repo)) {
            repositories.push_back (repo);
        }
    }
    return repositories;
}

static bool ReadSmallFile (const IO::Location& fileLoc, std::string& content)
{
    content.clear ();
    IO::File file (fileLoc, IO::File::OnNotFound::Fail);
    UInt64 length = 0;
    if (file.GetStatus () != NoError || file.Open (IO::File::ReadMode) != NoError ||
        file.GetDataLength (&length) != NoError || length > 4096) {
        return false;
    }
    content.resize (static_cast<size_t> (length));
    USize read = 0;
    if (length > 0 && (file.ReadBin (&content[0], static_cast<USize> (length), &read) != NoError || read != length)) {
        content.clear ();
        return false;
    }
    file.Close ();
    return true;
}

static TapirPalette::LastBuiltInScriptsUnpack lastBuiltInScriptsUnpack;

// Whether a file of the built-in scripts' pack is to be written out, by the repository entry's
// excludeFromDownloadPattern (as from the download).
static bool IsExcludedBuiltInScript (const FilterPattern& excludeFilter, const Config::Repository& repo, const BundledFile& file)
{
    if (!excludeFilter.IsSet ()) {
        return false;
    }
    const GS::UniString repoLoc = repo.repoOwner + "/" + repo.repoName + "/" + FromUtf8String (file.path);
    return excludeFilter.Matches (repoLoc.ToCStr ().Get ());
}

// Whether every file of the pack that is written out is in repoDownloadLoc with its size. A cleaner of the temporary
// folder (Windows' Storage Sense, Disk Cleanup) deletes the files that were not read for a while: the helpers
// utilities/ and aclib/, whose code Python reads from its __pycache__, go first, while the pack's id and the scripts
// run often stay, and a script then fails with "No module named 'utilities'" (#4516).
static bool AllBuiltInScriptsOnDisk (const IO::Location& repoDownloadLoc, const Config::Repository& repo, const FilterPattern& excludeFilter, const BuiltInScriptsBundle& bundle)
{
    for (const BundledFile& file : bundle.files) {
        if (IsExcludedBuiltInScript (excludeFilter, repo, file)) {
            continue;
        }
        IO::Location fileLoc = repoDownloadLoc;
        fileLoc.AppendToLocal (IO::RelativeLocation (FromUtf8String (file.path)));
        UInt64 length = 0;
        if (!GetFileLength (fileLoc, length) || length != static_cast<UInt64> (file.content.size ())) {
            return false;
        }
    }
    return true;
}

// On the main thread, before the built-in scripts are listed or one of them is run: writes them out from the add-on's
// pack to the repository's folder in tapirTempFolder when the files there are not of this pack (the first start, a
// Tapir update, a temporary folder the system emptied) or one of them is missing or has another size (a cleaner of the
// temporary folder deleted it, #4516), else only reads the pack and checks the files. The folder is emptied first, so
// the files of an earlier download from GitHub and its state go. The repository entry's excludeFromDownloadPattern
// leaves files out as it did from the download. result: what it did. Returns false when the add-on has no readable
// pack or a file could not be written.
static bool UnpackBuiltInScripts (const IO::Location& tapirTempFolder, const Config::Repository& repo, TapirPalette::LastBuiltInScriptsUnpack& result)
{
    const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now ();
    const auto finish = [&] (bool succeeded) {
        result.failed = !succeeded;
        result.milliseconds = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now () - start).count ();
        return succeeded;
    };
    ++result.checks;
    result.packFound = false;
    result.unpacked = false;
    result.files = 0;
    result.filesWritten = 0;

    GSHandle packHandle = RSLoadResource ('FILE', ACAPI_GetOwnResModule (), ID_BUILTIN_SCRIPTS_FILE);
    if (packHandle == nullptr) {
        return finish (false);
    }
    const char* packData = *packHandle;
    const size_t packSize = static_cast<size_t> (BMGetHandleSize (packHandle));

    const IO::Location repoDownloadLoc = RepositoryDownloadFolder (tapirTempFolder, repo.repoOwner, repo.repoName);
    IO::Location packIdLoc = repoDownloadLoc;
    packIdLoc.AppendToLocal (IO::Name (BuiltInScriptsPackIdFileName));
    const std::string exclude = ToUtf8String (repo.excludeFromDownloadPattern);
    // The id on disk is the pack's id and the pattern the files were left out with.
    std::string packId;
    std::string onDisk;
    if (!ReadBuiltInScriptsBundleId (packData, packSize, packId)) {
        BMKillHandle (&packHandle);
        return finish (false);
    }
    const std::string wanted = packId + "\n" + exclude;
    const bool packIdOnDisk = ReadSmallFile (packIdLoc, onDisk) && onDisk == wanted;

    BuiltInScriptsBundle bundle;
    const bool packRead = ReadBuiltInScriptsBundle (packData, packSize, bundle);
    BMKillHandle (&packHandle);
    if (!packRead) {
        return finish (false);
    }
    result.packFound = true;
    result.files = static_cast<UInt32> (bundle.files.size ());

    const FilterPattern excludeFilter (exclude);
    if (packIdOnDisk && AllBuiltInScriptsOnDisk (repoDownloadLoc, repo, excludeFilter, bundle)) {
        return finish (true);
    }
    ReportInvalidFilterPattern (excludeFilter, "excludeFromDownloadPattern", repo.repoOwner + "/" + repo.repoName, repo.excludeFromDownloadPattern);

    result.unpacked = true;
    IO::fileSystem.Delete (repoDownloadLoc);
    IO::RelativeLocation repoRelativeLoc (repo.repoOwner);
    repoRelativeLoc.Append (IO::Name (repo.repoName));
    bool allWritten = true;
    for (const BundledFile& file : bundle.files) {
        if (IsExcludedBuiltInScript (excludeFilter, repo, file)) {
            continue;
        }
        const GS::UniString path = FromUtf8String (file.path);
        IO::RelativeLocation relLoc = repoRelativeLoc;
        relLoc.Append (IO::RelativeLocation (path));
        if (SaveBuiltInScript (tapirTempFolder, relLoc, file.content)) {
            ++result.filesWritten;
        } else {
            allWritten = false;
        }
    }
    // Recorded only when every file is on disk: otherwise the next listing writes them out again.
    if (allWritten) {
        allWritten = SaveBuiltInScript (repoDownloadLoc, IO::RelativeLocation (BuiltInScriptsPackIdFileName), std::vector<char> (wanted.begin (), wanted.end ()));
    }
    return finish (allWritten);
}

// Before a script of the repository is run: writes the built-in scripts out again when a file of them is gone since
// they were listed, which can happen while Archicad stays open for days (#4516). Nothing for other repositories.
static void RestoreBuiltInScriptsBeforeRun (const Config::Repository& repo)
{
    if (IsBuiltInScriptsRepository (repo)) {
        UnpackBuiltInScripts (GetTapirTemporaryFolder (), repo, lastBuiltInScriptsUnpack);
    }
}

bool TapirPalette::GetLastBuiltInScriptsUnpack (LastBuiltInScriptsUnpack& last)
{
    last = lastBuiltInScriptsUnpack;
    return last.checks > 0;
}

// The repository download: at most one runs at a time, on its own thread (main thread state only).
static GS::ThreadedExecutor* repositoryDownloadExecutor = nullptr;
static bool                  repositoryDownloadRunning = false;
static bool                  repositoryDownloadRequestedAgain = false;   // asked for while one ran: one more follows
static bool                  repositoryDownloadRequestedAgainByUser = false;   // ... and once by "Reload scripts..."
static TapirPalette::LastRepositoryDownload lastRepositoryDownload;      // the last one that finished (finished: 0 none)

// Downloads the configured repositories on a background thread, then writes their files and lists the scripts again
// on the main thread. The palette is created during the Add-On's Initialize and the download used to run right
// there: where GitHub is slow or blocked, each of its requests waited for its timeout, and Archicad took minutes to
// start; "Reload scripts..." froze it the same way (#798 left this for a follow-up). When marketplace scripts are
// installed, the same thread also fetches the Script Manager's catalogue, so that the palette marks the scripts that
// have an update without the Script Manager being opened first.
void TapirPalette::StartRepositoryDownload (bool automatic)
{
    if (quitting) {
        return;
    }
    if (repositoryDownloadRunning) {
        repositoryDownloadRequestedAgain = true;
        repositoryDownloadRequestedAgainByUser = repositoryDownloadRequestedAgainByUser || !automatic;
        return;
    }
    // The onlineChecks setting: at a start after the first of a day ("daily") or at every start ("onRequest"), the
    // palette lists what the last download left on disk, and only "Reload scripts..." downloads.
    if (automatic) {
        const bool due = OnlineChecks::IsDue (OnlineChecks::Check::ScriptDownload);
        OnlineChecks::StartDecisions& atStart = OnlineChecks::AtStart ();
        if (!atStart.scriptDownloadDecided) {
            atStart.scriptDownloadDecided = true;
            atStart.scriptDownloadOnline = due;
        }
        if (!due) {
            return;
        }
        // "updates": "manual" in the office policy: only Reload scripts... downloads (#3040).
        if (OfficePolicy::Current ().manualUpdates) {
            atStart.scriptDownloadOnline = false;
            ACAPI_WriteReport (GetLocalizedString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_REPORT_MANUAL_UPDATES), false);
            return;
        }
    }
    // What Archicad waits for on the main thread: from here to the start of the thread, and the writing (and the
    // catalogue's marks) once the download is done (GetAddOnStartupStatistics).
    const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now ();
    // The built-in scripts are not downloaded: the add-on carries them (UnpackBuiltInScripts).
    const std::vector<Config::Repository> repositories = RepositoriesToDownload ();
    // Empty: no marketplace script is installed, and the catalogue is not fetched.
    // Nor while the office policy hides the marketplace.
    const GS::UniString catalogueUrl = MarketplaceInstalls::Load ().scripts.empty () || OfficePolicy::Current ().marketplaceHidden ? GS::EmptyUniString : ScriptManager::CatalogueUrl ();
    if (repositories.empty () && catalogueUrl.IsEmpty ()) {
        return;
    }

    class DownloadTask : public GS::Runnable {
        const std::vector<Config::Repository> repositories;
        const std::vector<RepositoryDownloadState> previousStates;
        const GS::UniString catalogueUrl;
        const bool hadEarlierDownload;
        const double startMilliseconds;

        class CompletedTask : public GS::Runnable {
            const std::vector<RepositoryDownload> downloads;
            const DeferredReports reports;
            const std::vector<char> catalogue;   // empty: not fetched
            const GS::UniString catalogueUrl;    // where it was fetched from
            const bool catalogueWanted;          // it was to be fetched (a marketplace script is installed)
            const RepositoryDownloadCounts counts;
            const bool hadEarlierDownload;
            const double startMilliseconds;
        public:
            CompletedTask (std::vector<RepositoryDownload>&& _downloads, DeferredReports&& _reports, std::vector<char>&& _catalogue, const GS::UniString& _catalogueUrl, const RepositoryDownloadCounts& _counts, bool _hadEarlierDownload, double _startMilliseconds)
                : downloads (std::move (_downloads)), reports (std::move (_reports)), catalogue (std::move (_catalogue)), catalogueUrl (_catalogueUrl), catalogueWanted (!_catalogueUrl.IsEmpty ()), counts (_counts), hadEarlierDownload (_hadEarlierDownload), startMilliseconds (_startMilliseconds)
            {
            }
            virtual void Run () override
            {
                ForgetPostedTask (this);
                repositoryDownloadRunning = false;
                if (quitting) {
                    return;
                }
                for (const std::function<void ()>& report : reports) {
                    report ();
                }
                UInt32 filesWritten = 0;
                const std::chrono::steady_clock::time_point writeStart = std::chrono::steady_clock::now ();
                const bool allListed = WriteRepositoryDownloads (GetTapirTemporaryFolder (), downloads, filesWritten);
                if (!catalogue.empty ()) {
                    ScriptManager::ApplyFetchedCatalogue (catalogue, catalogueUrl);
                }
                // "daily" waits a day after a download that got everything, not after one that failed.
                if (allListed && (!catalogueWanted || !catalogue.empty ())) {
                    OnlineChecks::RecordScriptDownload ();
                }
                ++lastRepositoryDownload.finished;
                lastRepositoryDownload.hadEarlierDownload = hadEarlierDownload;
                lastRepositoryDownload.filesWritten = filesWritten;
                lastRepositoryDownload.counts = counts;
                lastRepositoryDownload.archicadWaitedMilliseconds = startMilliseconds +
                    std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now () - writeStart).count ();
                // Lists the scripts again, with the marks of the updates just found.
                if (TapirPalette::HasInstance ()) {
                    TapirPalette::Instance ().RepositoryDownloadCompleted (allListed);
                }
                if (repositoryDownloadRequestedAgain) {
                    repositoryDownloadRequestedAgain = false;
                    const bool automatic = !repositoryDownloadRequestedAgainByUser;
                    repositoryDownloadRequestedAgainByUser = false;
                    if (TapirPalette::HasInstance ()) {
                        TapirPalette::Instance ().StartRepositoryDownload (automatic);
                    }
                }
            }
        };

    public:
        DownloadTask (const std::vector<Config::Repository>& _repositories, std::vector<RepositoryDownloadState>&& _previousStates, const GS::UniString& _catalogueUrl, bool _hadEarlierDownload, double _startMilliseconds)
            : repositories (_repositories), previousStates (std::move (_previousStates)), catalogueUrl (_catalogueUrl), hadEarlierDownload (_hadEarlierDownload), startMilliseconds (_startMilliseconds)
        {
        }
        virtual void Run () override
        {
            DeferredReports reports;
            RepositoryDownloadCounts counts;
            std::vector<RepositoryDownload> downloads = DownloadRepositories (repositories, previousStates, counts, reports, quitting);
            // A catalogue that cannot be fetched is left out quietly: the Script Manager reports it when it is opened.
            std::vector<char> catalogue;
            if (!catalogueUrl.IsEmpty () && !quitting && !ScriptManager::FetchCatalogue (catalogueUrl, catalogue)) {
                catalogue.clear ();
            }
            // Under the lock, so that StopRunningScriptOnQuit either finds the task among the posted ones or this
            // sees quitting: a task posted while Archicad is closing would only run after the add-on is unloaded.
            std::lock_guard<std::mutex> lock (postedTasksMutex);
            if (!quitting) {
                GS::RunnableTask task = new CompletedTask (std::move (downloads), std::move (reports), std::move (catalogue), catalogueUrl, counts, hadEarlierDownload, startMilliseconds);
                finishedTasks.clear ();
                postedTasks.push_back (task);
                GS::MessageLoopExecutor ().Execute (task);
            }
        }
    };

    if (repositoryDownloadExecutor != nullptr) {
        // Its completion has run, so at most the end of its Run is left.
        repositoryDownloadExecutor->Wait ();
        delete repositoryDownloadExecutor;
        repositoryDownloadExecutor = nullptr;
    }
    // What the last download left on disk, read here on the main thread: the download thread then asks GitHub only
    // for what changed since.
    const IO::Location tapirTempFolder = GetTapirTemporaryFolder ();
    std::vector<RepositoryDownloadState> previousStates;
    bool hadEarlierDownload = false;
    for (const Config::Repository& repo : repositories) {
        ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_DOWNLOADING_REPOSITORY), false, repo.repoOwner.ToPrintf (), repo.repoName.ToPrintf ());
        previousStates.push_back (ReadRepositoryDownloadStateOf (tapirTempFolder, repo));
        hadEarlierDownload = hadEarlierDownload || !previousStates.back ().etag.empty () || !previousStates.back ().files.empty ();
    }
    try {
        repositoryDownloadExecutor = new GS::ThreadedExecutor ();
        repositoryDownloadRunning = true;
        const double startMilliseconds = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now () - start).count ();
        repositoryDownloadExecutor->Execute (new DownloadTask (repositories, std::move (previousStates), catalogueUrl, hadEarlierDownload, startMilliseconds));
    } catch (...) {
        // Without the thread nothing is downloaded: the scripts stay listed from the files downloaded before.
        repositoryDownloadRunning = false;
    }
}

// Called on the main thread once the download's files are written: lists the scripts again, so that new and
// changed scripts of the repositories appear, keeping the selected script.
void TapirPalette::RepositoryDownloadCompleted (bool allListed)
{
    repositoryListingFailed = !allListed;
    LoadScriptsToPopUp ();
}

bool TapirPalette::GetLastRepositoryDownload (LastRepositoryDownload& last)
{
    last = lastRepositoryDownload;
    last.running = repositoryDownloadRunning;
    return last.finished > 0;
}

void TapirPalette::MeasureRepositoryDownload (RepositoryDownloadMeasurement& before3390, RepositoryDownloadMeasurement& after3395, BuiltInScriptsMeasurement& builtIn)
{
    using Clock = std::chrono::steady_clock;
    const auto millisecondsSince = [] (Clock::time_point start) {
        return std::chrono::duration<double, std::milli> (Clock::now () - start).count ();
    };
    before3390 = RepositoryDownloadMeasurement ();
    after3395 = RepositoryDownloadMeasurement ();
    builtIn = BuiltInScriptsMeasurement ();

    const std::vector<Config::Repository> repositories = Config::Instance ().Repositories ();
    // The files go to a scratch folder next to the real downloads, which stay as they are, and are deleted at the end.
    IO::Location scratchFolder = GetTapirTemporaryFolder ();
    scratchFolder.AppendToLocal (IO::Name ("startup-measurement"));
    IO::fileSystem.Delete (scratchFolder);
    // The Report window lines of the downloads (one per file) are left out.
    DeferredReports reports;

    // Before #3390: on the main thread while Archicad started (and on "Reload scripts..."), every folder listed, then
    // the repository's folder deleted and every file downloaded and written. Archicad waited for all of it.
    std::vector<RepositoryDownloadState> emptyStates;
    for (const Config::Repository& repo : repositories) {
        emptyStates.push_back (EmptyRepositoryDownloadStateOf (repo));
    }
    const std::vector<RepositoryDownload> downloads = DownloadRepositories (repositories, emptyStates, before3390.counts, reports, quitting);
    const Clock::time_point writeStart = Clock::now ();
    for (const RepositoryDownload& download : downloads) {
        if (!download.listed) {
            continue;
        }
        IO::RelativeLocation repoRelativeLoc (download.repoOwner);
        repoRelativeLoc.Append (IO::Name (download.repoName));
        IO::fileSystem.Delete (RepositoryDownloadFolder (scratchFolder, download.repoOwner, download.repoName));
        for (const auto& file : download.files) {
            IO::RelativeLocation relLoc = repoRelativeLoc;
            relLoc.Append (IO::RelativeLocation (file.first));
            SaveBuiltInScript (scratchFolder, relLoc, file.second);
        }
    }
    before3390.writeMilliseconds = millisecondsSince (writeStart);
    before3390.archicadWaitedMilliseconds = before3390.counts.milliseconds + before3390.writeMilliseconds;

    // What that download leaves for the next one, as WriteRepositoryDownloads records it (not timed).
    for (const RepositoryDownload& download : downloads) {
        if (download.listed) {
            const std::string stateText = WriteRepositoryDownloadState (download.state);
            SaveBuiltInScript (RepositoryDownloadFolder (scratchFolder, download.repoOwner, download.repoName),
                IO::RelativeLocation (RepositoryDownloadStateFileName), std::vector<char> (stateText.begin (), stateText.end ()));
        }
    }

    // After #3395, the next start (or "Reload scripts...") with nothing changed on GitHub: on the main thread the
    // state is read and the files on disk checked, the download runs on its own thread, and then on the main thread
    // the changed files and the state are written. Archicad waits only for the two parts on the main thread.
    const Clock::time_point readStart = Clock::now ();
    std::vector<RepositoryDownloadState> previousStates;
    for (const Config::Repository& repo : repositories) {
        previousStates.push_back (ReadRepositoryDownloadStateOf (scratchFolder, repo));
    }
    const double readMilliseconds = millisecondsSince (readStart);
    reports.clear ();
    const std::vector<RepositoryDownload> changedDownloads = DownloadRepositories (repositories, previousStates, after3395.counts, reports, quitting);
    const Clock::time_point changedWriteStart = Clock::now ();
    UInt32 filesWritten = 0;
    WriteRepositoryDownloads (scratchFolder, changedDownloads, filesWritten);
    after3395.writeMilliseconds = millisecondsSince (changedWriteStart);
    after3395.archicadWaitedMilliseconds = readMilliseconds + after3395.writeMilliseconds;

    // Now: the built-in scripts written out from the add-on, with no request, the first time into an empty folder
    // and then again with nothing changed, as at every later start. The download of the other repositories, if any,
    // runs as after #3395.
    IO::fileSystem.Delete (scratchFolder);
    const Config::Repository builtInRepository ("Tapir", "ENZYME-APD", "tapir-archicad-automation", "builtin-scripts");
    LastBuiltInScriptsUnpack first;
    UnpackBuiltInScripts (scratchFolder, builtInRepository, first);
    builtIn.packFound = first.packFound;
    builtIn.files = first.filesWritten;
    builtIn.firstMilliseconds = first.milliseconds;
    std::map<GS::UniString, IO::Location> unpackedFiles;
    CollectFilesInFolder (RepositoryDownloadFolder (scratchFolder, builtInRepository.repoOwner, builtInRepository.repoName), GS::EmptyUniString, unpackedFiles);
    for (const auto& file : unpackedFiles) {
        UInt64 length = 0;
        if (GetFileLength (file.second, length)) {
            builtIn.bytes += length;
        }
    }
    LastBuiltInScriptsUnpack later;
    UnpackBuiltInScripts (scratchFolder, builtInRepository, later);
    builtIn.laterMilliseconds = later.milliseconds;
    builtIn.laterWroteNothing = later.packFound && !later.unpacked && later.filesWritten == 0;

    IO::fileSystem.Delete (scratchFolder);
}

// Called from StopRunningScriptOnQuit, after quitting is set: the download thread sends no further request and
// posts nothing, and is given up to 2 seconds to end. A request it is waiting for may take until its timeout: its
// executor is then kept alive on purpose (never freed), rather than destroyed under the running thread.
void TapirPalette::StopRepositoryDownloadOnQuit ()
{
    if (repositoryDownloadExecutor == nullptr) {
        return;
    }
    if (repositoryDownloadExecutor->Wait (GS::Timeout (0, 0, 2))) {
        delete repositoryDownloadExecutor;
    }
    repositoryDownloadExecutor = nullptr;
}

// Lists the scripts of the configured repositories from the files downloaded to the Tapir temporary folder, which
// StartRepositoryDownload keeps current. It waits for no network.
void TapirPalette::AddScriptsFromRepositories ()
{
    const IO::Location tapirTempFolder = GetTapirTemporaryFolder ();

    // A copy: Config::Instance () reads config.json again when it changed, which rebuilds its list.
    const std::vector<Config::Repository> repositories = Config::Instance ().Repositories ();
    DeleteDownloadsOfRemovedRepositories (tapirTempFolder, repositories);
    for (auto& repo : repositories) {
        if (IsBuiltInScriptsRepository (repo)) {
            UnpackBuiltInScripts (tapirTempFolder, repo, lastBuiltInScriptsUnpack);
        }
        const FilterPattern exclude = ReadFilterPattern (repo.excludePattern);
        const FilterPattern include = ReadFilterPattern (repo.includePattern);
        ReportInvalidFilterPattern (exclude, "excludePattern", repo.repoOwner + "/" + repo.repoName, repo.excludePattern);
        ReportInvalidFilterPattern (include, "includePattern", repo.repoOwner + "/" + repo.repoName, repo.includePattern);
        // Each script keeps its own copy of the repository, never a pointer into the config's list (see PopUpItemData).
        const std::shared_ptr<const Config::Repository> repoCopy = std::make_shared<const Config::Repository> (repo);

        IO::RelativeLocation repoRelativeLoc (repo.repoOwner);
        repoRelativeLoc.Append (IO::Name (repo.repoName));
        IO::RelativeLocation repoFolderRelativeLoc (repoRelativeLoc);
        if (!repo.relativeLoc.IsEmpty ()) {
            repoFolderRelativeLoc.Append (IO::RelativeLocation (repo.relativeLoc));
        };
        // Only the files below relativeLoc are downloaded (under their path in the repository), so the project is
        // looked for below that folder.
        IO::Location repoFolderLoc = tapirTempFolder;
        repoFolderLoc.AppendToLocal (repoFolderRelativeLoc);
        const GS::UniString uvProjectPath = GetUvProjectPath (repoFolderLoc, repo.uvProject);
        // The folder of the repository's downloads, which hold the files under their path in the repository
        IO::Location repoDownloadLoc = tapirTempFolder;
        repoDownloadLoc.AppendToLocal (repoRelativeLoc);

        // The repository's files on disk, by their path in the repository
        std::map<GS::UniString, IO::Location> files;
        CollectFilesInFolder (repoDownloadLoc, GS::EmptyUniString, files);

        for (const auto& kv : files) {
            if (IsHelperPath (kv.first)) {
                continue;
            }
            const GS::UniString repoLoc = repo.repoOwner + "/" + repo.repoName + "/" + kv.first;
            const IO::Location& fileLoc = kv.second;
            IO::RelativeLocation relLoc = repoRelativeLoc;
            relLoc.Append (IO::RelativeLocation (kv.first));
            if (exclude.IsSet ()) {
                if (exclude.Matches (kv.first.ToCStr ().Get ())) {
                    ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_SKIP_USE_EXCLUDED), false, repoLoc.ToPrintf ());
                    continue;
                }
            } else if (include.IsSet ()) {
                if (!include.Matches (kv.first.ToCStr ().Get ())) {
                    ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_SKIP_USE_NOT_INCLUDED), false, repoLoc.ToPrintf ());
                    continue;
                }
            } else {
                IO::Name fileName;
                if (relLoc.GetLength () != (1 + repoFolderRelativeLoc.GetLength ()) ||
                    fileLoc.GetLastLocalName (&fileName) != NoError ||
#ifdef ServerMainVers_3000
                    fileName.GetExtension ().GetLowerCased () != "py") {
#else
                    fileName.GetExtension ().ToLowerCase () != "py") {
#endif
                    continue;
                }
            }
            ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_ADDED_TO_POPUP), false, repoLoc.ToPrintf ());
            GS::Ref<PopUpItemData> popUpItemData = GS::NewRef<PopUpItemData> (fileLoc, kv.first, repoCopy);
            popUpItemData->uvProjectPath = uvProjectPath;
            if (PrepareScript (*popUpItemData)) {
                listedScripts.Push (popUpItemData);
            }
        }
    }
}

void TapirPalette::AddScriptsFromLocalFolders ()
{
    // A copy: Config::Instance () reads config.json again when it changed, which rebuilds its list.
    std::vector<Config::LocalFolder> localFolders = Config::Instance ().LocalFolders ();
    // The office policy's folder sources (#3040) are listed as these are, unless config.json lists the same folder.
    for (const OfficePolicy::FolderSource& policyFolder : OfficePolicy::Current ().folders) {
        bool listed = false;
        for (const Config::LocalFolder& localFolder : localFolders) {
            listed = listed || OfficePolicy::LocationOf (localFolder.path) == IO::Location (policyFolder.path);
        }
        if (!listed) {
            localFolders.push_back (Config::LocalFolder (policyFolder.name, policyFolder.path));
        }
    }
    for (auto& localFolder : localFolders) {
        if (localFolder.path.IsEmpty ()) {
            continue;
        }

        const IO::Location folderLoc (localFolder.path);
        if (!IsValidLocation (folderLoc)) {
            ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_LOCAL_FOLDER_NOT_FOUND), false, localFolder.path.ToPrintf ());
            continue;
        }

        const FilterPattern exclude = ReadFilterPattern (localFolder.excludePattern);
        const FilterPattern include = ReadFilterPattern (localFolder.includePattern);
        ReportInvalidFilterPattern (exclude, "excludePattern", localFolder.path, localFolder.excludePattern);
        ReportInvalidFilterPattern (include, "includePattern", localFolder.path, localFolder.includePattern);
        GS::UniString sourceName = localFolder.displayName;
        if (sourceName.IsEmpty ()) {
            IO::Name folderName;
            sourceName = folderLoc.GetLastLocalName (&folderName) == NoError ? folderName.ToString () : localFolder.path;
        }

        const GS::UniString uvProjectPath = GetUvProjectPath (folderLoc, localFolder.uvProject);

        ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_LOADING_LOCAL_FOLDER), false, localFolder.path.ToPrintf ());
        std::map<GS::UniString, IO::Location> files;
        CollectFilesInFolder (folderLoc, GS::EmptyUniString, files);
        for (const auto& kv : files) {
            if (IsHelperPath (kv.first)) {
                continue;
            }
            if (exclude.IsSet ()) {
                if (exclude.Matches (kv.first.ToCStr ().Get ())) {
                    ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_SKIP_USE_EXCLUDED), false, kv.first.ToPrintf ());
                    continue;
                }
            } else if (include.IsSet ()) {
                if (!include.Matches (kv.first.ToCStr ().Get ())) {
                    ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_SKIP_USE_NOT_INCLUDED), false, kv.first.ToPrintf ());
                    continue;
                }
            } else {
                // Same default as for repositories: only the .py files directly in the folder.
                IO::Name fileName;
                if (kv.first.Contains ("/") ||
                    kv.second.GetLastLocalName (&fileName) != NoError ||
#ifdef ServerMainVers_3000
                    fileName.GetExtension ().GetLowerCased () != "py") {
#else
                    fileName.GetExtension ().ToLowerCase () != "py") {
#endif
                    continue;
                }
            }
            ACAPI_WriteReport (ReportText (ID_REPORT_STRINGS_ADDED_TO_POPUP_FROM), false, kv.first.ToPrintf (), sourceName.ToPrintf ());
            GS::Ref<PopUpItemData> popUpItemData = GS::NewRef<PopUpItemData> (kv.second);
            popUpItemData->sourceName = sourceName;
            popUpItemData->localFolderPath = localFolder.path;
            popUpItemData->uvProjectPath = uvProjectPath;
            if (PrepareScript (*popUpItemData)) {
                listedScripts.Push (popUpItemData);
            }
        }
    }
}

void TapirPalette::AddScriptsFromCustomScriptsFolder ()
{
    const IO::Location customScriptsFolderLoc = GetCustomScriptsFolder ();

    IO::fileSystem.CreateFolderTree (customScriptsFolderLoc);

    std::vector<IO::Name> subfolderNames;
    IO::Folder customScriptsFolder (customScriptsFolderLoc);
    customScriptsFolder.Enumerate ([&] (const IO::Name& name, bool isFolder) {
        if (isFolder) {
            // Folders starting with '.' or '_' (__pycache__, .venv) and the helper folders (aclib, utilities,
            // content: the modules the scripts import) hold no scripts to list.
            const GS::UniString folderName = name.ToString ();
            if (!folderName.BeginsWith ('.') && !folderName.BeginsWith ('_') && !IsHelperFolderName (folderName)) {
                subfolderNames.push_back (name);
            }
            return;
        }

        // A script's README, <script name>.md next to it, which the Script Manager shows (#4424), is no script.
#ifdef ServerMainVers_3000
        if (name.GetExtension ().GetLowerCased () == "md") {
#else
        if (name.GetExtension ().ToLowerCase () == "md") {
#endif
            return;
        }

        hasCustomScript = true;

        // Each one goes first, as when they were inserted at the top of the dropdown.
        GS::Ref<PopUpItemData> popUpItemData = GS::NewRef<PopUpItemData> (IO::Location (customScriptsFolderLoc, name));
        if (PrepareScript (*popUpItemData)) {
            customScripts.Insert (0, popUpItemData);
        }
    });

    // The .py files directly in each subfolder, after the files of the folder itself, by folder and file name; the
    // dropdown shows each subfolder's name as a heading before its scripts (#2963). Deeper folders are not read.
    const auto byName = [] (const IO::Name& a, const IO::Name& b) {
        return a.ToString ().IsLess (b.ToString (), CaseInsensitive);
    };
    std::stable_sort (subfolderNames.begin (), subfolderNames.end (), byName);
    for (const IO::Name& subfolderName : subfolderNames) {
        const IO::Location subfolderLoc (customScriptsFolderLoc, subfolderName);
        std::vector<IO::Name> fileNames;
        IO::Folder subfolder (subfolderLoc);
        if (subfolder.GetStatus () != NoError) {
            continue;
        }
        subfolder.Enumerate ([&] (const IO::Name& name, bool isFolder) {
#ifdef ServerMainVers_3000
            if (!isFolder && name.GetExtension ().GetLowerCased () == "py") {
#else
            if (!isFolder && name.GetExtension ().ToLowerCase () == "py") {
#endif
                fileNames.push_back (name);
            }
        });
        std::stable_sort (fileNames.begin (), fileNames.end (), byName);
        for (const IO::Name& fileName : fileNames) {
            GS::Ref<PopUpItemData> popUpItemData = GS::NewRef<PopUpItemData> (IO::Location (subfolderLoc, fileName));
            if (PrepareScript (*popUpItemData)) {
                popUpItemData->customFolderName = subfolderName.ToString ();
                customScripts.Push (popUpItemData);
                hasCustomScript = true;
            }
        }
    }
}

// The enabled scripts of installed.json, by name; one whose entry file is missing is left out. Reads only local
// files, so installed scripts are listed offline too. "(update available)" follows the name of one the Script
// Manager found an update for in the catalogue it fetched last.
void TapirPalette::AddScriptsFromMarketplace ()
{
    marketplaceScripts.Clear ();

    MarketplaceInstalls::State state = MarketplaceInstalls::Load ();
    // Every installed script, also the hidden ones (not "enabled"), which the Script Manager lists and their
    // shortcuts run; the dropdown leaves them out.
    std::vector<MarketplaceInstalls::InstalledScript> installed (state.scripts.begin (), state.scripts.end ());

    // A built-in script the user keeps a copy of (#3047) is not listed, the copy is, also while it is hidden.
    for (GS::Ref<PopUpItemData>& popUpItemData : listedScripts) {
        const GS::UniString entry = GetBuiltInEntry (popUpItemData->repo.get (), popUpItemData->repoRelLoc);
        popUpItemData->hiddenByKeptCopy = false;
        for (const MarketplaceInstalls::InstalledScript& script : state.scripts) {
            if (!entry.IsEmpty () && script.builtIn && script.entry == entry) {
                popUpItemData->hiddenByKeptCopy = true;
            }
        }
    }
    std::stable_sort (installed.begin (), installed.end (),
        [] (const MarketplaceInstalls::InstalledScript& a, const MarketplaceInstalls::InstalledScript& b) {
            return a.name.IsLess (b.name, CaseInsensitive);
        });

    for (const MarketplaceInstalls::InstalledScript& script : installed) {
        IO::Location entryLoc = MarketplaceInstalls::GetVersionFolder (script.slug, script.version);
        entryLoc.AppendToLocal (IO::Name (script.entry));
        GS::Ref<PopUpItemData> popUpItemData = GS::NewRef<PopUpItemData> (entryLoc);
        if (!PrepareScript (*popUpItemData)) {
            continue;
        }
        popUpItemData->baseDisplayText = script.name;
        popUpItemData->marketplaceSlug = script.slug;
        popUpItemData->marketplaceVersion = script.version;
        popUpItemData->marketplaceHidden = !script.enabled;
        if (script.builtIn) {
            popUpItemData->keptBuiltInEntry = script.entry;
        }
        if (MarketplaceInstalls::HasUpdate (script.slug)) {
            popUpItemData->baseDisplayText = GS::UniString::Printf (MarketplaceText (ID_SCRIPT_MANAGER_STRINGS_UPDATE_AVAILABLE), script.name.ToPrintf ());
        }
        marketplaceScripts.Push (popUpItemData);
    }
}

void TapirPalette::ReloadMarketplaceScripts ()
{
    const GS::Ref<PopUpItemData> selectedScript = GetSelectedScript ();

    AddScriptsFromMarketplace ();

    // The selected script stays selected, wherever its item is now (SelectScript finds it by its file); a removed or
    // disabled one gives way to "Tapir".
    RebuildScriptPopUp (selectedScript);
    SelectedScriptChanged ();
}

void TapirPalette::LoadScriptsToPopUp ()
{
    addedScripts.Clear ();
    customScripts.Clear ();
    listedScripts.Clear ();
    marketplaceScripts.Clear ();
    hasCustomScript = false;
    hasAddedScript = false;

    // The office policy is read again whenever every source is listed again: at the start, by Reload scripts... and
    // after a download. RebuildScriptPopUp applies it.
    const OfficePolicy::Policy& policy = OfficePolicy::Reload ();
    ApplyShareMenuItemState ();
    // Each time it is read, the Report window says again why a slot it sets is empty.
    for (GS::UniString& reported : reportedPolicyShortcutProblems) {
        reported.Clear ();
    }
    // Its catalogue too, which may have changed on the file server; reported when it is not known yet, as the
    // installed marketplace scripts are held back until it is.
    ReadOfficeCatalogue (true);
    if (!policy.catalogueUrl.IsEmpty () && !policy.marketplaceHidden && !officeCatalogueKnown && !MarketplaceInstalls::Load ().scripts.empty ()) {
        ACAPI_WriteReport (GetLocalizedString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_REPORT_CATALOGUE_UNKNOWN), false, policy.catalogueUrl.ToPrintf ());
    }

    AddScriptsFromCustomScriptsFolder ();
    AddScriptsFromPreferences ();
    AddScriptsFromLocalFolders ();
    AddScriptsFromRepositories ();
    AddScriptsFromMarketplace ();

    RebuildScriptPopUp (GetSavedSelection ());
}

void TapirPalette::SetRunButtonIcon ()
{
    // Stop while the selected script runs; other scripts may run meanwhile.
    const GS::Ref<PopUpItemData> selectedScript = GetSelectedScript ();
    const bool isStop = selectedScript != nullptr && IsScriptRunning (selectedScript->fileLocation);
    short resId = ID_RUN_BUTTON_ICON;
    GS::UniString pendingVersion;
    if (isStop) {
        resId = ID_KILL_BUTTON_ICON;
    } else if (VersionChecker::IsUsingLatestVersion () || GetPendingAddOnUpdate (pendingVersion)) {
        // An update that waits for Archicad to close is not offered again; the tooltip tells about it
        resId = ID_RUN_BUTTON_ICON;
    } else {
        resId = ID_RUNWITHUPDATE_BUTTON_ICON;
    }
    // Grey and disabled while the spinner shows, and while no script is chosen; but a running script can always be
    // stopped, also while its commands show the spinner.
    const bool disabled = !isStop && (selectedScript == nullptr || (progress.displayed && !progress.stopDisplayed));
    if (disabled) {
        resId = ID_RUN_DISABLED_BUTTON_ICON;
    }
    runScriptButton.SetIcon (DG::Icon (ACAPI_GetOwnResModule (), resId));
    if (disabled) {
        runScriptButton.Disable ();
    } else {
        runScriptButton.Enable ();
    }
}

void TapirPalette::ApplyShareMenuItemState ()
{
    API_MenuItemRef itemRef = {};
    itemRef.menuResID = ID_ADDON_MENU_FOR_SHARE;
    itemRef.itemIndex = ID_ADDON_MENU_SHARE;
    // (Before Archicad 27 these calls are macros that end with a semicolon, so their result is not used.)
    GSFlags itemFlags = {};
    ACAPI_MenuItem_GetMenuItemFlags (&itemRef, &itemFlags);
    if (OfficePolicy::Current ().allowShare) {
        itemFlags &= ~API_MenuItemDisabled;
    } else {
        itemFlags |= API_MenuItemDisabled;
    }
    ACAPI_MenuItem_SetMenuItemFlags (&itemRef, &itemFlags);
}

void TapirPalette::ApplyUpdateMenuItemState ()
{
    API_MenuItemRef itemRef = {};
    itemRef.menuResID = ID_ADDON_MENU_FOR_UPDATE;
    itemRef.itemIndex = ID_ADDON_MENU_UPDATE;

    // The text from the resource ("Check for Updates...") stays until a newer version is found.
    if (!VersionChecker::IsUsingLatestVersion ()) {
        GS::UniString label = GS::UniString::Printf (
            UpdateText (ID_AUTOUPDATE_UPDATE_MENU_TEXT),
            VersionChecker::LatestVersion ().ToPrintf ());
        ACAPI_MenuItem_SetMenuItemText (&itemRef, nullptr, &label);
    }

    // Nothing disables this item on purpose: make sure it never shows greyed out.
    // (Before Archicad 27 these calls are macros that end with a semicolon, so their result is not used.)
    GSFlags itemFlags = {};
    ACAPI_MenuItem_GetMenuItemFlags (&itemRef, &itemFlags);
    if ((itemFlags & API_MenuItemDisabled) != 0) {
        itemFlags &= ~API_MenuItemDisabled;
        ACAPI_MenuItem_SetMenuItemFlags (&itemRef, &itemFlags);
    }
}

// Asked for by CheckForUpdates while the lookup ran: it tells the result once the lookup is done.
static bool updateResultRequested = false;
// The lookup was started by Archicad's start (StartUpdateCheckAtStart), not by Check for Updates.
static bool updateLookupAtStart = false;

// On the main thread, once the lookup of the latest release is done.
static void UpdateLookupCompleted ()
{
    VersionChecker::Release release;
    const bool answered = VersionChecker::GetLookupResult (release);
    if (answered) {
        OnlineChecks::RecordUpdateCheck (release);
    }
    TapirPalette::ApplyUpdateMenuItemState ();
    // The Script Manager's details offer the update a script needs (#4426)
    if (ScriptManager::HasInstance ()) {
        ScriptManager::Instance ().TapirUpdateStateChanged ();
    }
    if (TapirPalette::HasInstance ()) {
        TapirPalette::Instance ().SetRunButtonIcon ();
        if (updateResultRequested) {
            updateResultRequested = false;
            TapirPalette::Instance ().CheckForUpdates ();
        } else if (answered && TapirPalette::StartAutomaticUpdate ()) {
            // Installed when Archicad closes ("Update Tapir Automatically"): nothing to ask
        } else if (updateLookupAtStart && answered && Config::Instance ().AskUpdatingAddOnAtStart () &&
                   !VersionChecker::IsUsingLatestVersion ()) {
            // "Ask when Archicad starts" (Tapir > Settings...): one dialog, once the start's online check found the
            // update. UpdateAddOn asks nothing while an update already waits for Archicad to close.
            TapirPalette::Instance ().UpdateAddOn ();
        }
    }
    updateLookupAtStart = false;
}

void TapirPalette::StartUpdateLookup (bool showResult)
{
    updateResultRequested = updateResultRequested || showResult;
    VersionChecker::StartCheck (UpdateLookupCompleted);
}

void TapirPalette::StartUpdateCheckAtStart ()
{
    OnlineChecks::StartDecisions& atStart = OnlineChecks::AtStart ();
    if (OfficePolicy::Current ().addOnUpdates == OfficePolicy::AddOnUpdates::Office) {
        // The office installs Tapir (#4398): no lookup and nothing offered, so no earlier result either.
        atStart.decided = true;
        ApplyUpdateMenuItemState ();
        return;
    }

    // What the last lookup found, shown until this start's lookup (if any) is done.
    VersionChecker::Release earlier;
    const bool hasEarlier = OnlineChecks::LastUpdateCheck (earlier);
    if (hasEarlier) {
        VersionChecker::UseEarlierResult (earlier);
    }
    // With addOn.updates "onRequest" IsDue is false: nothing is looked up by itself (OnlineChecks.cpp, #4398).
    const bool due = OnlineChecks::IsDue (OnlineChecks::Check::UpdateCheck);
    atStart.decided = true;
    atStart.updateCheckOnline = due;
    atStart.updateCheckUsedEarlierResult = hasEarlier && !due;
    if (due) {
        updateLookupAtStart = true;
        StartUpdateLookup (false);
    } else {
        ApplyUpdateMenuItemState ();
    }
}

void TapirPalette::CheckForUpdates ()
{
    const OfficePolicy::Policy& officePolicy = OfficePolicy::Current ();
    if (officePolicy.addOnUpdates == OfficePolicy::AddOnUpdates::Office) {
        // The office installs Tapir (#4398): nothing is looked up.
        DGAlert (DG_INFORMATION, UpdateText (ID_AUTOUPDATE_ALERT_TITLE),
            GetLocalizedString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_OFFICE_MANAGES),
            GS::UniString::Printf (GetLocalizedString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_OFFICE_VERSION), GS::UniString (ADDON_VERSION).ToPrintf ()),
            UpdateText (ID_AUTOUPDATE_OK_BUTTON));
        return;
    }
    GS::UniString pendingVersion;
    if (GetPendingAddOnUpdate (pendingVersion)) {
        // An update waits for Archicad to close: no second download
        DGAlert (DG_INFORMATION, UpdateText (ID_AUTOUPDATE_ALERT_TITLE),
            GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_PENDING_TEXT), pendingVersion.ToPrintf ()),
            GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_USING_VERSION_TEXT), ADDON_VERSION),
            UpdateText (ID_AUTOUPDATE_OK_BUTTON));
        return;
    }
    // A start that left the lookup out (the onlineChecks setting) has only what an earlier lookup found: look now,
    // and tell the result once it is in.
    if (!VersionChecker::HasStarted ()) {
        StartUpdateLookup (true);
        return;
    }
    if (!VersionChecker::IsLookupCompleted ()) {
        DGAlert (DG_INFORMATION, UpdateText (ID_AUTOUPDATE_ALERT_TITLE),
            UpdateText (ID_AUTOUPDATE_STILL_CHECKING_TEXT1),
            UpdateText (ID_AUTOUPDATE_STILL_CHECKING_TEXT2),
            UpdateText (ID_AUTOUPDATE_OK_BUTTON));
    } else if (!VersionChecker::IsUsingLatestVersion ()) {
        UpdateAddOn ();
    } else if (VersionChecker::IsNewerVersionWithoutAddOn ()) {
        DGAlert (DG_INFORMATION, UpdateText (ID_AUTOUPDATE_ALERT_TITLE),
            GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_NOT_YET_FOR_AC_TEXT1),
                VersionChecker::LatestVersion ().ToPrintf (), static_cast<int> (VersionChecker::ArchicadMainVersion ())),
            GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_NOT_YET_FOR_AC_TEXT2), ADDON_VERSION),
            UpdateText (ID_AUTOUPDATE_OK_BUTTON));
    } else {
        DGAlert (DG_INFORMATION,
            UpdateText (ID_AUTOUPDATE_LATESTVERSION_ALERT_TITLE),
            GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_LATESTVERSION_ALERT_TEXT), ADDON_VERSION),
            GS::EmptyUniString,
            UpdateText (ID_AUTOUPDATE_LATESTVERSION_ALERT_BUTTON));
    }
}

TapirPalette::ScriptUpdateOffer TapirPalette::GetScriptUpdateOffer (const GS::UniString& minTapirVersion, GS::UniString& version)
{
    const std::string minVersion (minTapirVersion.ToCStr (CC_UTF8).Get ());
    const auto isEnough = [&minVersion] (const GS::UniString& candidate) {
        return ScriptRequirements::CheckMinTapirVersion (minVersion, candidate.ToCStr (CC_UTF8).Get ()) !=
            ScriptRequirements::MinTapirVersionResult::TooOld;
    };
    // An update that waits for Archicad to close: no second one.
    GS::UniString pendingVersion;
    if (GetPendingAddOnUpdate (pendingVersion)) {
        version = pendingVersion;
        return isEnough (pendingVersion) ? ScriptUpdateOffer::Pending : ScriptUpdateOffer::NotEnough;
    }
    version = VersionChecker::LatestVersion ();
    if (version.IsEmpty ()) {
        return ScriptUpdateOffer::Unknown;
    }
    if (!isEnough (version)) {
        return ScriptUpdateOffer::NotEnough;
    }
    if (VersionChecker::IsNewerVersionWithoutAddOn ()) {
        return ScriptUpdateOffer::NotForThisArchicad;
    }
    // The latest is enough, so it is newer than this Tapir, which is not: only an empty download can stop it.
    return VersionChecker::IsUsingLatestVersion () ? ScriptUpdateOffer::NotEnough : ScriptUpdateOffer::Update;
}

void TapirPalette::OfferUpdateForScript (const GS::UniString& minTapirVersion, const GS::UniString& reason)
{
    GS::UniString version;
    switch (GetScriptUpdateOffer (minTapirVersion, version)) {
        case ScriptUpdateOffer::Update:
            UpdateAddOn (reason);
            break;
        case ScriptUpdateOffer::Pending:
            DGAlert (DG_INFORMATION, PaletteText (ID_PALETTE_STRINGS_REQUIREMENT_TITLE), reason,
                GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_PENDING_TEXT), version.ToPrintf ()),
                UpdateText (ID_AUTOUPDATE_OK_BUTTON));
            break;
        case ScriptUpdateOffer::NotEnough:
            DGAlert (DG_WARNING, PaletteText (ID_PALETTE_STRINGS_REQUIREMENT_TITLE), reason,
                GS::UniString::Printf (PaletteText (ID_PALETTE_STRINGS_LATEST_NOT_ENOUGH), version.ToPrintf ()),
                UpdateText (ID_AUTOUPDATE_OK_BUTTON));
            break;
        case ScriptUpdateOffer::NotForThisArchicad:
            DGAlert (DG_WARNING, PaletteText (ID_PALETTE_STRINGS_REQUIREMENT_TITLE), reason,
                GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_NOT_YET_FOR_AC_TEXT1),
                    version.ToPrintf (), static_cast<int> (VersionChecker::ArchicadMainVersion ())),
                UpdateText (ID_AUTOUPDATE_OK_BUTTON));
            break;
        case ScriptUpdateOffer::Unknown:
        default:
            {
                const short response = DGAlert (DG_WARNING, PaletteText (ID_PALETTE_STRINGS_REQUIREMENT_TITLE), reason,
                    GS::EmptyUniString,
                    PaletteText (ID_PALETTE_STRINGS_CHECK_FOR_UPDATES),
                    PaletteText (ID_PALETTE_STRINGS_CANCEL));
                if (response == DG_OK) {
                    CheckForUpdates ();
                }
            }
            break;
    }
}

#if defined (WINDOWS)

// Quotes an argument so that CommandLineToArgvW (and the C runtime) of the started program gives it back unchanged.
static GS::UniString QuoteWindowsArgument (const GS::UniString& argument)
{
    GS::UniString quoted ("\"");
    USize backslashCount = 0;
    for (UIndex i = 0; i < argument.GetLength (); ++i) {
        const GS::UniChar ch = argument.GetChar (i);
        if (ch == '\\') {
            ++backslashCount;
            continue;
        }
        // Backslashes are only special in front of a quote
        if (ch == '"') {
            backslashCount = backslashCount * 2 + 1;
        }
        for (; backslashCount > 0; --backslashCount) {
            quoted += GS::UniChar ('\\');
        }
        quoted += ch;
    }
    // Trailing backslashes must not escape the closing quote
    for (backslashCount *= 2; backslashCount > 0; --backslashCount) {
        quoted += GS::UniChar ('\\');
    }
    quoted += GS::UniChar ('"');
    return quoted;
}

// Whether the installer can replace the Add-On with the user's rights: it creates the new file next to the
// Add-On and renames it onto the Add-On, which a read-only file does not allow.
static bool CanReplaceAddOnWithoutElevation (const IO::Location& addOnFile)
{
    IO::Location probeFile = addOnFile;
    probeFile.DeleteLastLocalName ();
    probeFile.AppendToLocal (IO::Name (".TapirWriteCheck_" + GS::ValueToUniString (static_cast<GS::UInt32> (GetCurrentProcessId ()))));

    GS::UniString addOnPath;
    addOnFile.ToPath (&addOnPath);
    GS::UniString probePath;
    probeFile.ToPath (&probePath);
    const auto addOnPathUStr = addOnPath.ToUStr ();
    const auto probePathUStr = probePath.ToUStr ();

    // Deleted when closed, so it also checks that the user may delete files there
    const HANDLE probeHandle = CreateFileW (reinterpret_cast<LPCWSTR> (probePathUStr.Get ()), GENERIC_WRITE | DELETE, 0, nullptr,
        CREATE_ALWAYS, FILE_ATTRIBUTE_TEMPORARY | FILE_FLAG_DELETE_ON_CLOSE, nullptr);
    if (probeHandle == INVALID_HANDLE_VALUE) {
        return false;
    }
    CloseHandle (probeHandle);

    const DWORD attributes = GetFileAttributesW (reinterpret_cast<LPCWSTR> (addOnPathUStr.Get ()));
    return attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_READONLY) == 0;
}

// The installer asks for administrator rights in its manifest (--uac-admin). The RunAsInvoker compatibility layer
// starts it with the user's rights instead, without the prompt. Windows takes the layer from the environment, which
// the installer's own child process (PyInstaller's one-file mode) inherits too. So it is set in Archicad's environment
// only while the installer is started, and Archicad's own value is put back.
static bool StartWithoutElevation (const GS::UniString& programPath, const GS::UniString& parameters, DWORD& lastError)
{
    const wchar_t* compatLayerName = L"__COMPAT_LAYER";
    const DWORD oldValueSize = GetEnvironmentVariableW (compatLayerName, nullptr, 0);
    std::vector<wchar_t> oldValue (oldValueSize + 1);
    const bool hasOldValue = oldValueSize > 0 && GetEnvironmentVariableW (compatLayerName, oldValue.data (), oldValueSize) < oldValueSize;

    const GS::UniString commandLine = QuoteWindowsArgument (programPath) + " " + parameters;
    const auto programPathUStr = programPath.ToUStr ();
    const auto commandLineUStr = commandLine.ToUStr ();
    // CreateProcessW may write into the command line, so it gets a copy
    const wchar_t* commandLineChars = reinterpret_cast<const wchar_t*> (commandLineUStr.Get ());
    std::vector<wchar_t> commandLineBuffer (commandLineChars, commandLineChars + commandLine.GetLength () + 1);

    STARTUPINFOW startupInfo = {};
    startupInfo.cb = static_cast<DWORD> (sizeof (startupInfo));
    PROCESS_INFORMATION processInfo = {};
    SetEnvironmentVariableW (compatLayerName, L"RunAsInvoker");
    const BOOL started = CreateProcessW (reinterpret_cast<LPCWSTR> (programPathUStr.Get ()), commandLineBuffer.data (),
        nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startupInfo, &processInfo);
    lastError = started ? ERROR_SUCCESS : GetLastError ();
    SetEnvironmentVariableW (compatLayerName, hasOldValue ? oldValue.data () : nullptr);
    if (!started) {
        return false;
    }

    CloseHandle (processInfo.hThread);
    CloseHandle (processInfo.hProcess);
    return true;
}

// The installer requires administrator rights, so the shell starts it with the administrator (UAC) prompt. A standard
// user can only decline that prompt, but an Add-On in a folder the user can write to needs no administrator rights:
// then the installer is started with the user's rights instead, as the legacy update script updates such an Add-On.
// Returns false with an empty error when the prompt was declined and the Add-On cannot be replaced without it.
// isAutomatic: nobody asked for the update just now, so there is no prompt (StartAutomaticUpdate checked that the
// Add-On can be replaced without it).
static bool StartInstaller (const IO::Location& installerFile, const IO::Location& addOnFile, const GS::Array<GS::UniString>& arguments, bool isAutomatic, GS::UniString& error)
{
    GS::UniString installerPath;
    installerFile.ToPath (&installerPath);

    GS::UniString parameters;
    for (const GS::UniString& argument : arguments) {
        if (!parameters.IsEmpty ()) {
            parameters += GS::UniChar (' ');
        }
        parameters += QuoteWindowsArgument (argument);
    }

    if (isAutomatic) {
        DWORD startError = ERROR_SUCCESS;
        if (StartWithoutElevation (installerPath, parameters, startError)) {
            return true;
        }
        error = GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_ERROR_WINDOWS_CODE), GS::ValueToUniString (static_cast<GS::UInt32> (startError)).ToPrintf ());
        return false;
    }

    // The UStr objects own the UTF-16 strings, they must live until ShellExecuteExW returns
    const auto installerPathUStr = installerPath.ToUStr ();
    const auto parametersUStr = parameters.ToUStr ();

    SHELLEXECUTEINFOW executeInfo = {};
    executeInfo.cbSize = static_cast<DWORD> (sizeof (executeInfo));
    executeInfo.fMask = SEE_MASK_NOASYNC;
    executeInfo.hwnd = GetForegroundWindow ();
    executeInfo.lpVerb = L"runas";
    executeInfo.lpFile = reinterpret_cast<LPCWSTR> (installerPathUStr.Get ());
    executeInfo.lpParameters = reinterpret_cast<LPCWSTR> (parametersUStr.Get ());
    executeInfo.nShow = SW_SHOWNORMAL;
    if (ShellExecuteExW (&executeInfo)) {
        return true;
    }

    DWORD lastError = GetLastError ();
    // ERROR_CANCELLED: the prompt was declined, ERROR_ACCESS_DENIED: a policy denies the user administrator rights
    if (lastError == ERROR_CANCELLED || lastError == ERROR_ACCESS_DENIED) {
        if (CanReplaceAddOnWithoutElevation (addOnFile)) {
            if (StartWithoutElevation (installerPath, parameters, lastError)) {
                return true;
            }
        } else if (lastError == ERROR_CANCELLED) {
            return false;
        }
    }

    error = GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_ERROR_WINDOWS_CODE), GS::ValueToUniString (static_cast<GS::UInt32> (lastError)).ToPrintf ());
    return false;
}

#endif

#if defined (macintosh)

// GS::Process does not search the PATH, so command must be an absolute path.
static bool RunAndWait (const GS::UniString& command, const GS::Array<GS::UniString>& arguments)
{
    try {
        GS::Process childProcess = GS::Process::Create (command, arguments, GS::Process::CreateNoWindow);
        if (!childProcess.IsValid ()) {
            return false;
        }
        childProcess.WaitFor ();
        return childProcess.GetExitCode () == 0;
    } catch (...) {
        return false;
    }
}

// Whether this Mac has an Apple silicon processor, also when Archicad runs translated by Rosetta.
static bool IsAppleSiliconMac ()
{
#if defined (__arm64__) || defined (__aarch64__)
    return true;
#else
    int isTranslated = 0;
    size_t size = sizeof (isTranslated);
    return sysctlbyname ("sysctl.proc_translated", &isTranslated, &size, nullptr, 0) == 0 && isTranslated == 1;
#endif
}

static GS::UInt32 ReadBigEndianUInt32 (const unsigned char* bytes)
{
    return (static_cast<GS::UInt32> (bytes[0]) << 24) | (static_cast<GS::UInt32> (bytes[1]) << 16) |
        (static_cast<GS::UInt32> (bytes[2]) << 8) | static_cast<GS::UInt32> (bytes[3]);
}

// Whether the Mach-O executable surely has no code for Intel processors. Anything that cannot be read is left
// to open. The values are those of <mach-o/fat.h>, <mach-o/loader.h> and <mach/machine.h>.
static bool LacksIntelCode (const IO::Location& executableFile)
{
    constexpr GS::UInt32 fatMagic = 0xcafebabe;             // FAT_MAGIC
    constexpr GS::UInt32 fatMagic64 = 0xcafebabf;           // FAT_MAGIC_64
    constexpr GS::UInt32 swappedMachMagic64 = 0xcffaedfe;   // MH_CIGAM_64: MH_MAGIC_64 of a little-endian executable
    constexpr GS::UInt32 cpuTypeX86_64 = 0x01000007;        // CPU_TYPE_X86_64

    unsigned char header[4096] = {};
    USize readSize = 0;
    IO::File file (executableFile);
    if (file.GetStatus () != NoError || file.Open (IO::File::ReadMode) != NoError) {
        return false;
    }
    file.ReadBin (reinterpret_cast<char*> (header), sizeof (header), &readSize);
    file.Close ();
    if (readSize < 8 || readSize > sizeof (header)) {
        return false;
    }

    const GS::UInt32 magic = ReadBigEndianUInt32 (header);
    if (magic == fatMagic || magic == fatMagic64) {
        // A universal executable: a big-endian list of fat_arch (or fat_arch_64) entries, each starting with its CPU type
        const GS::UInt64 archCount = ReadBigEndianUInt32 (header + 4);
        const GS::UInt64 archSize = magic == fatMagic ? 20 : 32;
        if (archCount == 0 || 8 + archCount * archSize > readSize) {
            return false;
        }
        for (GS::UInt64 i = 0; i < archCount; ++i) {
            if (ReadBigEndianUInt32 (header + 8 + i * archSize) == cpuTypeX86_64) {
                return false;
            }
        }
        return true;
    }
    if (magic == swappedMachMagic64) {
        // An executable for a single CPU type, its header is little-endian
        const unsigned char cpuTypeBytes[4] = { header[7], header[6], header[5], header[4] };
        return ReadBigEndianUInt32 (cpuTypeBytes) != cpuTypeX86_64;
    }
    return false;
}

// Whether the installer can replace the Add-On without the administrator password: it copies the new bundle next to
// the Add-On, moves the old one aside and deletes it.
static bool CanReplaceAddOnWithoutElevation (const IO::Location& addOnFile)
{
    IO::Location addOnFolder = addOnFile;
    addOnFolder.DeleteLastLocalName ();
    GS::UniString addOnPath;
    addOnFile.ToPath (&addOnPath);
    GS::UniString addOnFolderPath;
    addOnFolder.ToPath (&addOnFolderPath);
    return access (addOnFolderPath.ToCStr (CC_UTF8).Get (), W_OK) == 0 && access (addOnPath.ToCStr (CC_UTF8).Get (), W_OK) == 0;
}

// The installer app is started through LaunchServices, so it is not a child of Archicad and keeps running when Archicad quits.
// The Add-On is replaced by the installer, which asks for the administrator password itself when it needs to.
// isAutomatic: nobody asked for the update just now, so the app is started in the background (-g).
static bool StartInstaller (const IO::Location& installerFile, const IO::Location& /*addOnFile*/, const GS::Array<GS::UniString>& arguments, bool isAutomatic, GS::UniString& error)
{
    IO::Location installerFolder = installerFile;
    installerFolder.DeleteLastLocalName ();
    IO::Location installerApp = installerFolder;
    installerApp.AppendToLocal (IO::Name ("TapirInstaller.app"));

    GS::UniString installerPath;
    installerFile.ToPath (&installerPath);
    GS::UniString installerFolderPath;
    installerFolder.ToPath (&installerFolderPath);
    GS::UniString installerAppPath;
    installerApp.ToPath (&installerAppPath);

    // ditto keeps the symbolic links and the signature of the app bundle intact
    bool installerAppExists = false;
    if (!RunAndWait ("/usr/bin/ditto", { "-x", "-k", installerPath, installerFolderPath }) ||
        IO::fileSystem.Contains (installerApp, &installerAppExists) != NoError || !installerAppExists) {
        error = GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_ERROR_EXTRACT_FAILED), installerPath.ToPrintf ());
        return false;
    }

    // The installer of a release may be built for Apple silicon only, while the Add-On also runs on Intel Macs.
    // open would then fail, or only show the system's alert, without telling that the update can be installed manually.
    IO::Location installerExecutable = installerApp;
    installerExecutable.AppendToLocal (IO::Name ("Contents"));
    installerExecutable.AppendToLocal (IO::Name ("MacOS"));
    installerExecutable.AppendToLocal (IO::Name ("TapirInstaller"));
    if (!IsAppleSiliconMac () && LacksIntelCode (installerExecutable)) {
        error = UpdateText (ID_AUTOUPDATE_ERROR_NO_INTEL_CODE);
        return false;
    }

    // -n: start a new instance even if an installer is already running, otherwise the arguments would be ignored
    GS::Array<GS::UniString> openArguments;
    if (isAutomatic) {
        openArguments.Push ("-g");
    }
    openArguments.Append (GS::Array<GS::UniString> { "-n", installerAppPath, "--args" });
    openArguments.Append (arguments);
    if (!RunAndWait ("/usr/bin/open", openArguments)) {
        error = GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_ERROR_OPEN_FAILED), installerAppPath.ToPrintf ());
        return false;
    }

    return true;
}

#endif

static bool IsProcessAlive (GS::UInt64 processId);

// Every update downloads the installer into a new folder, named "<creation time>_<process id>": the installer
// of an earlier update may still be open (its window stays open after a failure), and its files must not be
// overwritten (Windows locks the running exe) or deleted (on macOS it would go on running from deleted files).
// Not in the Tapir temporary folder: that one is deleted whenever the scripts are reloaded.
static bool CreateInstallerFolder (const GS::UniString& processIdStr, IO::Location& installerFolder, GS::UniString& error)
{
    IO::Location installersFolder;
    IO::fileSystem.GetSpecialLocation (IO::FileSystem::TemporaryFolder, &installersFolder);
    installersFolder.AppendToLocal (IO::Name ("TapirInstaller"));

    const GS::Int64 now = static_cast<GS::Int64> (std::time (nullptr));

    // Folders younger than a day are kept, their installer may still be open. So are the folders of an Archicad
    // that still runs: an update installed when Archicad closes waits for that Archicad for as long as it runs.
    // Deleting may fail, e.g. for the folder of a running installer on Windows; that folder is tried again next time.
    GS::Array<IO::Location> oldFolders;
    IO::Folder folder (installersFolder);
    if (folder.GetStatus () == NoError) {
        folder.Enumerate ([&] (const IO::Name& name, bool isFolder) {
            const auto nameCStr = name.ToString ().ToCStr ();
            char* nameEnd = nullptr;
            const GS::Int64 creationTime = std::strtoll (nameCStr.Get (), &nameEnd, 10);
            if (isFolder && nameEnd != nameCStr.Get () && *nameEnd == '_' && now - creationTime > 24 * 60 * 60 &&
                !IsProcessAlive (std::strtoull (nameEnd + 1, nullptr, 10))) {
                oldFolders.Push (IO::Location (installersFolder, name));
            }
        });
    }
    for (const IO::Location& oldFolder : oldFolders) {
        IO::fileSystem.Delete (oldFolder);
    }

    const GS::UniString folderName = GS::ValueToUniString (now) + "_" + processIdStr;
    installerFolder = installersFolder;
    installerFolder.AppendToLocal (IO::Name (folderName));
    if (IO::fileSystem.CreateFolderTree (installerFolder) != NoError) {
        GS::UniString installerFolderPath;
        installerFolder.ToPath (&installerFolderPath);
        error = GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_ERROR_CANNOT_CREATE), installerFolderPath.ToPrintf ());
        return false;
    }

    return true;
}

// Archicad's process window with a progress bar and a Cancel button, open while this object exists, so it is
// closed on every return path. Checking for Cancel also lets Archicad handle its events during the download,
// otherwise Windows marks Archicad "Not Responding" on a slow connection.
class DownloadProcessWindow {
public:
    DownloadProcessWindow (const GS::UniString& title, const GS::UniString& subtitle)
        : isOpen (false)
        , percent (0)
    {
        Int32 phaseCount = 1;
        // A menu command could start a second update or a script during the download
        API_ProcessControlTypeID controlType = API_MenuCommandDisabled;
        isOpen = ACAPI_ProcessWindow_InitProcessWindow (&title, &phaseCount, &controlType) == NoError;
        if (isOpen) {
            Int32 maxValue = 100;
            // Archicad passes maxValue on to the progress bar only with showPercent (seen in the Archicad 29 API),
            // otherwise the bar's maximum is 0
            bool showPercent = true;
            ACAPI_ProcessWindow_SetNextProcessPhase (&subtitle, &maxValue, &showPercent);
        }
    }

    ~DownloadProcessWindow ()
    {
        if (isOpen) {
            ACAPI_ProcessWindow_CloseProcessWindow ();
        }
    }

    DownloadProcessWindow (const DownloadProcessWindow&) = delete;
    DownloadProcessWindow& operator= (const DownloadProcessWindow&) = delete;

    // Returns false when the user cancelled.
    bool SetProgress (GS::UInt64 downloadedSize, GS::UInt64 totalSize)
    {
        if (!isOpen) {
            return true;
        }
        if (totalSize > 0) {
            Int32 newPercent = downloadedSize >= totalSize ? 100 : static_cast<Int32> (downloadedSize * 100 / totalSize);
            if (newPercent != percent) {
                percent = newPercent;
                ACAPI_ProcessWindow_SetProcessValue (&newPercent);
            }
        }
        return ACAPI_ProcessWindow_IsProcessCanceled () != APIERR_CANCEL;
    }

private:
    bool  isOpen;
    Int32 percent;
};

// "Update when Archicad closes" (#2182): Archicad loads Add-Ons only when it starts, so the installer waits for this
// Archicad to exit (--waitForArchicadExit) and replaces the Add-On then, without starting Archicad again. While it
// waits, a marker file in the temporary folder tells the palette and the update menu command that the update is
// pending, also in another Archicad that runs the same Add-On file: the marker is named after a hash of the Add-On
// file's path, not after the port. The installer deletes it however the update ends (--pendingMarker); the Add-On
// deletes it when it is stale. The legacy update script never reads it.
//
// The marker has five lines (below), then "key=value" lines: archicadStart, arrangedAt and automatic (=1, an update
// Tapir started by itself, which is called off by deleting the marker) written here, the waiting
// installer's installerPid and installerStart, and an alsoWaitFor line ("<pid> <start time>") from every other
// Archicad that runs the same Add-On file, which the installer waits for too, so the update happens when the last
// of them closes. Process ids are compared with their start times, as an id is reused once its process exited (after
// a restart of the computer, any process may have the id of the Archicad that arranged the update). The installer's
// copy of these rules is in Installer/tapir_installer.py (ReadPendingMarkerEntries, GetProcessStartTime).
struct PendingProcess {
    GS::UInt64 id = 0;
    GS::Int64  startTime = -1;        // whole seconds since 1970, -1 when not known
};

struct PendingAddOnUpdate {
    GS::UniString version;            // the version that was the latest when the update was arranged
    GS::UniString installerPath;
    GS::UniString addOnPath;
    GS::UInt64    processId = 0;      // the Archicad the installer waits for
    GS::UniString arrangedByVersion;  // the version of the Add-On that arranged the update
    GS::Int64     archicadStartTime = -1;
    GS::Int64     arrangedAt = 0;     // when the update was arranged, seconds since 1970
    bool          isAutomatic = false;  // "Update Tapir Automatically", not the user's choice
    bool          hasInstaller = false;
    PendingProcess installer;         // the installer that waits, once it registered
    std::vector<PendingProcess> alsoWaitFor;
};

// Until the installer registered its process in the marker (it does so at once, after the Windows administrator
// prompt), the marker counts as pending while the Archicad that arranged it runs; after this time without the
// installer it is stale: the installer did not start, or was ended before it registered.
static const GS::Int64 PendingInstallerStartGraceSeconds = 10 * 60;
// A marker older than this is stale whatever it says: then the update is offered again, so that a process id that a
// process the Add-On cannot inspect happens to reuse never hides updates for good.
static const GS::Int64 PendingUpdateMaxAgeSeconds = 30 * 24 * 60 * 60;
// The palette reads the marker for its Run button and tooltip: it is read again at most this often.
static const double PendingUpdateCacheSeconds = 3.0;

static GS::UniString GetOwnAddOnPath ()
{
    IO::Location addOnLocation;
    ACAPI_GetOwnLocation (&addOnLocation);
    GS::UniString addOnPath;
    addOnLocation.ToPath (&addOnPath);
    return addOnPath;
}

// A file in the temporary folder that belongs to one Add-On file: named after a hash of its path.
static IO::Location GetUpdateFileLocation (const GS::UniString& addOnPath, const GS::UniString& namePrefix, const GS::UniString& extension)
{
    GS::UniString normalizedPath = addOnPath;
#if defined (WINDOWS)
    // Windows file names are case-insensitive
    normalizedPath.SetToLowerCase ();
#endif
    // FNV-1a: the same in every Archicad version and build, unlike std::hash
    GS::UInt64 hash = 14695981039346656037ULL;
    const auto pathCStr = normalizedPath.ToCStr (CC_UTF8);
    for (const char* ch = pathCStr.Get (); *ch != '\0'; ++ch) {
        hash ^= static_cast<unsigned char> (*ch);
        hash *= 1099511628211ULL;
    }
    // Formatted by hand: an older DevKit (Archicad 25, 26) defines snprintf as a macro on Windows.
    char hashText[17] = {};
    for (int digit = 15; digit >= 0; --digit) {
        hashText[digit] = "0123456789abcdef"[hash & 0xF];
        hash >>= 4;
    }

    IO::Location fileLocation;
    IO::fileSystem.GetSpecialLocation (IO::FileSystem::TemporaryFolder, &fileLocation);
    fileLocation.AppendToLocal (IO::Name (namePrefix + hashText + extension));
    return fileLocation;
}

static IO::Location GetPendingUpdateMarkerLocation (const GS::UniString& addOnPath)
{
    return GetUpdateFileLocation (addOnPath, "TapirPendingUpdate_", ".txt");
}

// What the waiting installer finishes at the next login when the computer is shut down with Archicad open (the
// installer's GetFinishUpdateName); without the file it does nothing then.
static IO::Location GetFinishUpdateRequestLocation (const GS::UniString& addOnPath)
{
    return GetUpdateFileLocation (addOnPath, "TapirFinishUpdate_", ".json");
}

static GS::UInt64 GetOwnProcessId ()
{
#if defined (WINDOWS)
    return static_cast<GS::UInt64> (GetCurrentProcessId ());
#else
    return static_cast<GS::UInt64> (getpid ());
#endif
}

static bool IsProcessAlive (GS::UInt64 processId)
{
    if (processId == 0) {
        return false;
    }
#if defined (WINDOWS)
    const HANDLE processHandle = OpenProcess (SYNCHRONIZE, FALSE, static_cast<DWORD> (processId));
    if (processHandle == nullptr) {
        // A process of another user (an elevated Archicad) cannot be opened, but it runs
        return GetLastError () == ERROR_ACCESS_DENIED;
    }
    const bool isAlive = WaitForSingleObject (processHandle, 0) == WAIT_TIMEOUT;
    CloseHandle (processHandle);
    return isAlive;
#else
    return kill (static_cast<pid_t> (processId), 0) == 0 || errno == EPERM;
#endif
}

// The start time of a process in whole seconds since 1970, or -1 when it cannot be read. The installer computes the
// same value (GetProcessStartTime in tapir_installer.py).
static GS::Int64 GetProcessStartTime (GS::UInt64 processId)
{
#if defined (WINDOWS)
    const HANDLE processHandle = OpenProcess (PROCESS_QUERY_LIMITED_INFORMATION, FALSE, static_cast<DWORD> (processId));
    if (processHandle == nullptr) {
        return -1;
    }
    FILETIME creationTime = {};
    FILETIME exitTime = {};
    FILETIME kernelTime = {};
    FILETIME userTime = {};
    const BOOL hasTimes = GetProcessTimes (processHandle, &creationTime, &exitTime, &kernelTime, &userTime);
    CloseHandle (processHandle);
    if (!hasTimes) {
        return -1;
    }
    // 100 ns steps since 1601
    const GS::UInt64 creation = (static_cast<GS::UInt64> (creationTime.dwHighDateTime) << 32) | creationTime.dwLowDateTime;
    return static_cast<GS::Int64> ((creation - 116444736000000000ULL) / 10000000ULL);
#else
    struct proc_bsdinfo info = {};
    if (proc_pidinfo (static_cast<int> (processId), PROC_PIDTBSDINFO, 0, &info, sizeof (info)) != static_cast<int> (sizeof (info))) {
        return -1;
    }
    return static_cast<GS::Int64> (info.pbi_start_tvsec);
#endif
}

// Whether the process runs and is the one that was registered: a process with the same id that started later is not
// (an id is reused only after its process exited). An earlier or unreadable start time counts as the same process.
static bool IsPendingProcessRunning (const PendingProcess& process)
{
    if (!IsProcessAlive (process.id)) {
        return false;
    }
    if (process.startTime < 0) {
        return true;
    }
    const GS::Int64 startTime = GetProcessStartTime (process.id);
    return startTime < 0 || startTime <= process.startTime + 1;
}

static GS::Int64 ParseInt64 (const GS::UniString& text, GS::Int64 defaultValue)
{
    const auto textCStr = text.ToCStr ();
    char* end = nullptr;
    const long long value = std::strtoll (textCStr.Get (), &end, 10);
    return end != textCStr.Get () ? static_cast<GS::Int64> (value) : defaultValue;
}

// "<pid> <start time>", the start time may be missing
static bool ParsePendingProcess (const GS::UniString& text, PendingProcess& process)
{
    const auto textCStr = text.ToCStr ();
    char* end = nullptr;
    process.id = std::strtoull (textCStr.Get (), &end, 10);
    if (end == textCStr.Get () || process.id == 0) {
        return false;
    }
    char* startEnd = nullptr;
    const long long startTime = std::strtoll (end, &startEnd, 10);
    process.startTime = startEnd != end && startTime > 0 ? static_cast<GS::Int64> (startTime) : -1;
    return true;
}

// "<pid> <start time>", or only "<pid>" when the start time cannot be read
static GS::UniString FormatPendingProcess (GS::UInt64 processId)
{
    const GS::Int64 startTime = GetProcessStartTime (processId);
    if (startTime <= 0) {
        return GS::UniString::Printf ("%llu", static_cast<unsigned long long> (processId));
    }
    return GS::UniString::Printf ("%llu %lld", static_cast<unsigned long long> (processId), static_cast<long long> (startTime));
}

static bool WriteMarkerContent (const IO::Location& markerLocation, const GS::UniString& content)
{
    const auto contentCStr = content.ToCStr (CC_UTF8);
    IO::File file (markerLocation, IO::File::OnNotFound::Create);
    if (file.GetStatus () != NoError || file.Open (IO::File::WriteEmptyMode) != NoError) {
        return false;
    }
    const bool isWritten = file.WriteBin (contentCStr.Get (), static_cast<GS::USize> (strlen (contentCStr.Get ()))) == NoError;
    file.Close ();
    return isWritten;
}

static bool WritePendingUpdateMarker (const IO::Location& markerLocation, const PendingAddOnUpdate& pendingUpdate)
{
    GS::UniString content = pendingUpdate.version + "\n" + pendingUpdate.installerPath + "\n" + pendingUpdate.addOnPath + "\n" +
        GS::ValueToUniString (pendingUpdate.processId) + "\n" + pendingUpdate.arrangedByVersion + "\n" +
        GS::UniString::Printf ("arrangedAt=%lld\n", static_cast<long long> (pendingUpdate.arrangedAt));
    // Only a start time that was read: the installer would take any other value as one
    if (pendingUpdate.archicadStartTime > 0) {
        content += GS::UniString::Printf ("archicadStart=%lld\n", static_cast<long long> (pendingUpdate.archicadStartTime));
    }
    if (pendingUpdate.isAutomatic) {
        content += "automatic=1\n";
    }
    const bool isWritten = WriteMarkerContent (markerLocation, content);
    if (!isWritten) {
        IO::fileSystem.Delete (markerLocation);
    }
    return isWritten;
}

static bool ReadMarkerContent (const IO::Location& markerLocation, std::string& content)
{
    IO::File file (markerLocation, IO::File::OnNotFound::Fail);
    if (file.GetStatus () != NoError || file.Open (IO::File::ReadMode) != NoError) {
        return false;
    }
    USize size = 0;
    if (file.GetDataLength (&size) == NoError && size > 0 && size < 64 * 1024) {
        content.resize (size);
        USize readSize = 0;
        if (file.ReadBin (&content[0], size, &readSize) != NoError) {
            readSize = 0;
        }
        content.resize (readSize);
    }
    file.Close ();
    return true;
}

// Whether the update is still pending: the installer that registered runs, or, before it registered, the Archicad
// that arranged the update runs and the installer still has time to start.
static bool IsPendingUpdateWaiting (const PendingAddOnUpdate& pendingUpdate)
{
    const GS::Int64 now = static_cast<GS::Int64> (std::time (nullptr));
    if (now - pendingUpdate.arrangedAt > PendingUpdateMaxAgeSeconds) {
        return false;
    }
    if (pendingUpdate.hasInstaller) {
        return IsPendingProcessRunning (pendingUpdate.installer);
    }
    PendingProcess archicad;
    archicad.id = pendingUpdate.processId;
    archicad.startTime = pendingUpdate.archicadStartTime;
    return now - pendingUpdate.arrangedAt < PendingInstallerStartGraceSeconds && IsPendingProcessRunning (archicad);
}

// Reads the marker of this Add-On file. A marker is stale when its installer is gone (it has run, gave up, crashed or
// was ended), when this Add-On's version is not the one that arranged the update (it was installed), or when it
// cannot be read; a stale marker is deleted. A pending update that this Archicad is not yet part of gets this
// Archicad added (alsoWaitFor), so the installer waits for it too and the "when you close Archicad" text holds here.
static bool ReadPendingUpdateMarker (PendingAddOnUpdate& pendingUpdate)
{
    const GS::UniString addOnPath = GetOwnAddOnPath ();
    const IO::Location markerLocation = GetPendingUpdateMarkerLocation (addOnPath);

    std::string content;
    if (!ReadMarkerContent (markerLocation, content)) {
        return false;
    }

    std::vector<GS::UniString> lines;
    size_t lineStart = 0;
    for (size_t lineEnd = content.find ('\n'); lineEnd != std::string::npos; lineEnd = content.find ('\n', lineStart)) {
        lines.push_back (GS::UniString (content.c_str () + lineStart, static_cast<GS::USize> (lineEnd - lineStart), CC_UTF8));
        lineStart = lineEnd + 1;
    }

    bool isValid = false;
    if (lines.size () >= 5) {
        pendingUpdate.version = lines[0];
        pendingUpdate.installerPath = lines[1];
        pendingUpdate.addOnPath = lines[2];
        pendingUpdate.processId = std::strtoull (lines[3].ToCStr ().Get (), nullptr, 10);
        pendingUpdate.arrangedByVersion = lines[4];
        for (size_t lineIndex = 5; lineIndex < lines.size (); ++lineIndex) {
            const GS::UniString& line = lines[lineIndex];
            const UIndex separator = line.FindFirst (GS::UniChar ('='));
            if (separator == MaxUIndex) {
                continue;
            }
            const GS::UniString key = line.GetSubstring (0, separator);
            const GS::UniString value = line.GetSubstring (separator + 1, line.GetLength () - separator - 1);
            if (key == "archicadStart") {
                pendingUpdate.archicadStartTime = ParseInt64 (value, -1);
                if (pendingUpdate.archicadStartTime <= 0) {
                    pendingUpdate.archicadStartTime = -1;
                }
            } else if (key == "arrangedAt") {
                pendingUpdate.arrangedAt = ParseInt64 (value, 0);
            } else if (key == "automatic") {
                pendingUpdate.isAutomatic = value == "1";
            } else if (key == "installerPid") {
                pendingUpdate.installer.id = static_cast<GS::UInt64> (ParseInt64 (value, 0));
                pendingUpdate.hasInstaller = pendingUpdate.installer.id != 0;
            } else if (key == "installerStart") {
                pendingUpdate.installer.startTime = ParseInt64 (value, -1);
                if (pendingUpdate.installer.startTime <= 0) {
                    pendingUpdate.installer.startTime = -1;
                }
            } else if (key == "alsoWaitFor") {
                PendingProcess process;
                if (ParsePendingProcess (value, process)) {
                    pendingUpdate.alsoWaitFor.push_back (process);
                }
            }
        }
        // The path guards against a hash collision with another Add-On file
        isValid = !pendingUpdate.version.IsEmpty () &&
            pendingUpdate.addOnPath == addOnPath &&
            pendingUpdate.arrangedByVersion == GS::UniString (ADDON_VERSION) &&
            IsPendingUpdateWaiting (pendingUpdate);
    }
    if (!isValid) {
        IO::fileSystem.Delete (markerLocation);
        return false;
    }

    const GS::UInt64 ownProcessId = GetOwnProcessId ();
    bool isWaitedFor = pendingUpdate.processId == ownProcessId;
    for (const PendingProcess& process : pendingUpdate.alsoWaitFor) {
        isWaitedFor = isWaitedFor || (process.id == ownProcessId && IsPendingProcessRunning (process));
    }
    if (!isWaitedFor) {
        if (!content.empty () && content.back () != '\n') {
            content += '\n';
        }
        const GS::UniString ownEntry = "alsoWaitFor=" + FormatPendingProcess (ownProcessId) + "\n";
        content += ownEntry.ToCStr (CC_UTF8).Get ();
        WriteMarkerContent (markerLocation, GS::UniString (content.c_str (), CC_UTF8));
    }
    return true;
}

static struct {
    bool                                  isRead = false;
    std::chrono::steady_clock::time_point readAt;
    bool                                  isPending = false;
    GS::UniString                         version;
} pendingUpdateCache;

static void SetPendingUpdateCache (bool isPending, const GS::UniString& version)
{
    pendingUpdateCache.isRead = true;
    pendingUpdateCache.readAt = std::chrono::steady_clock::now ();
    pendingUpdateCache.isPending = isPending;
    pendingUpdateCache.version = version;
}

// The automatic update whose installer is being downloaded (StartAutomaticUpdate). Main thread state only.
static struct {
    GS::ThreadedExecutor* executor = nullptr;
    bool                  isRunning = false;
    GS::UniString         version;
} automaticUpdate;

bool TapirPalette::GetPendingAddOnUpdate (GS::UniString& version)
{
    // On its way already: it is not offered a second time while its installer is downloaded
    if (automaticUpdate.isRunning) {
        version = automaticUpdate.version;
        return true;
    }
    const auto now = std::chrono::steady_clock::now ();
    if (!pendingUpdateCache.isRead || std::chrono::duration<double> (now - pendingUpdateCache.readAt).count () >= PendingUpdateCacheSeconds) {
        PendingAddOnUpdate pendingUpdate;
        const bool isPending = ReadPendingUpdateMarker (pendingUpdate);
        SetPendingUpdateCache (isPending, isPending ? pendingUpdate.version : GS::EmptyUniString);
    }
    version = pendingUpdateCache.version;
    return pendingUpdateCache.isPending;
}

void TapirPalette::JoinPendingAddOnUpdate ()
{
    // Reading the marker adds this Archicad to a pending update of the same Add-On file
    GS::UniString version;
    pendingUpdateCache.isRead = false;
    GetPendingAddOnUpdate (version);
}

// The installer quits Archicad with the QuitArchicad command, which closes the project without Archicad's
// own save or send prompt, so a solo project's unsaved changes and a Teamwork project's unsent changes were
// lost (#2494). The API cannot tell whether the project has changes, so the user is asked each time: the
// project is saved (solo) or the changes are sent (Teamwork) here, or the update is cancelled.
// Returns false when the update must not go on.
static bool SaveOrSendBeforeQuit ()
{
    API_ProjectInfo projectInfo = {};
    const bool hasProjectInfo = ACAPI_ProjectOperation_Project (&projectInfo) == NoError;

    if (hasProjectInfo && projectInfo.teamwork) {
        const short response = DGAlert (DG_WARNING, UpdateText (ID_AUTOUPDATE_ALERT_TITLE),
            UpdateText (ID_AUTOUPDATE_UNSENT_TEXT1), UpdateText (ID_AUTOUPDATE_UNSENT_TEXT2),
            UpdateText (ID_AUTOUPDATE_SEND_AND_UPDATE_BUTTON), UpdateText (ID_AUTOUPDATE_CANCEL_BUTTON),
            UpdateText (ID_AUTOUPDATE_UPDATE_WITHOUT_SENDING));
        if (response == DG_THIRD) {
            return true;
        }
        if (response != DG_OK) {
            return false;
        }
        const GSErrCode err = ACAPI_Teamwork_SendChanges ();
        if (err != NoError) {
            DGAlert (DG_ERROR, UpdateText (ID_AUTOUPDATE_ALERT_TITLE),
                GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_SEND_FAILED), static_cast<int> (err)),
                GS::EmptyUniString, UpdateText (ID_AUTOUPDATE_OK_BUTTON));
            return false;
        }
        return true;
    }

    if (!hasProjectInfo || projectInfo.untitled) {
        // An untitled project can only be saved with a file dialog: File > Save As is left to the user.
        const short response = DGAlert (DG_WARNING, UpdateText (ID_AUTOUPDATE_ALERT_TITLE),
            UpdateText (ID_AUTOUPDATE_UNTITLED_TEXT1), UpdateText (ID_AUTOUPDATE_UNTITLED_TEXT2),
            UpdateText (ID_AUTOUPDATE_UPDATE_WITHOUT_SAVING), UpdateText (ID_AUTOUPDATE_CANCEL_BUTTON));
        return response == DG_OK;
    }

    const short response = DGAlert (DG_WARNING, UpdateText (ID_AUTOUPDATE_ALERT_TITLE),
        UpdateText (ID_AUTOUPDATE_UNSAVED_TEXT1), UpdateText (ID_AUTOUPDATE_UNSAVED_TEXT2),
        UpdateText (ID_AUTOUPDATE_SAVE_AND_UPDATE_BUTTON), UpdateText (ID_AUTOUPDATE_CANCEL_BUTTON),
        UpdateText (ID_AUTOUPDATE_UPDATE_WITHOUT_SAVING));
    if (response == DG_THIRD) {
        return true;
    }
    if (response != DG_OK) {
        return false;
    }
    const GSErrCode err = SaveOpenProjectInPlace ();
    if (err != NoError) {
        DGAlert (DG_ERROR, UpdateText (ID_AUTOUPDATE_ALERT_TITLE),
            GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_SAVE_FAILED), static_cast<int> (err)),
            GS::EmptyUniString, UpdateText (ID_AUTOUPDATE_OK_BUTTON));
        return false;
    }
    return true;
}

// Where the installer of a new update is downloaded to, in a folder of its own.
static bool CreateInstallerFile (IO::Location& installerFile, GS::UniString& error)
{
    if (!CreateInstallerFolder (GS::ValueToUniString (GetOwnProcessId ()), installerFile, error)) {
        return false;
    }
#if defined (WINDOWS)
    installerFile.AppendToLocal (IO::Name ("TapirInstaller_Win.exe"));
#else
    installerFile.AppendToLocal (IO::Name ("TapirInstaller_Mac.zip"));
#endif
    return true;
}

// The palette's Run button and tooltip and the Script Manager's details tell about an update that waits.
static void ShowPendingUpdate (bool isPending, const GS::UniString& version)
{
    SetPendingUpdateCache (isPending, version);
    if (TapirPalette::HasInstance ()) {
        TapirPalette::Instance ().SetRunButtonIcon ();
    }
    if (ScriptManager::HasInstance ()) {
        ScriptManager::Instance ().TapirUpdateStateChanged ();
    }
}

enum class AddOnUpdateKind {
    Restart,              // the installer quits this Archicad, replaces exactly this Add-On and starts Archicad again
    WhenArchicadCloses,   // it waits until this Archicad process has exited, and does not start Archicad again
    Automatic             // the same without a window or a prompt, as nobody asked for it just now
};

// Starts the downloaded installer. False when it did not start: failure and error say why (isDeclined: the user
// declined the administrator prompt), and nothing is pending.
static bool StartAddOnUpdate (const IO::Location& installerFile, const GS::UniString& version, AddOnUpdateKind kind, bool& isDeclined, GS::UniString& failure, GS::UniString& error)
{
    isDeclined = false;
    IO::Location addOnLocation;
    ACAPI_GetOwnLocation (&addOnLocation);
    const GS::UniString addOnPath = GetOwnAddOnPath ();

    GS::Array<GS::UniString> installerArguments = {
        "--addOnFile", addOnPath,
        "--versions", GS::ValueToUniString (VersionChecker::ArchicadMainVersion ()),
        "--archicadPort", GS::ValueToUniString (GetConnectionPort ()),
        "--archicadPid", GS::ValueToUniString (GetOwnProcessId ()) };
    const bool isWaiting = kind != AddOnUpdateKind::Restart;
    const IO::Location markerLocation = GetPendingUpdateMarkerLocation (addOnPath);
    if (isWaiting) {
        // Written before the installer starts, which deletes it when the update ended
        PendingAddOnUpdate pendingUpdate;
        pendingUpdate.version = version;
        installerFile.ToPath (&pendingUpdate.installerPath);
        pendingUpdate.addOnPath = addOnPath;
        pendingUpdate.processId = GetOwnProcessId ();
        pendingUpdate.arrangedByVersion = ADDON_VERSION;
        pendingUpdate.archicadStartTime = GetProcessStartTime (pendingUpdate.processId);
        pendingUpdate.arrangedAt = static_cast<GS::Int64> (std::time (nullptr));
        pendingUpdate.isAutomatic = kind == AddOnUpdateKind::Automatic;
        GS::UniString markerPath;
        markerLocation.ToPath (&markerPath);
        if (!WritePendingUpdateMarker (markerLocation, pendingUpdate)) {
            failure = UpdateText (ID_AUTOUPDATE_ARRANGE_FAILED);
            error = GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_ERROR_CANNOT_WRITE), markerPath.ToPrintf ());
            return false;
        }
        installerArguments.Push ("--waitForArchicadExit");
        installerArguments.Push ("--pendingMarker");
        installerArguments.Push (markerPath);
        if (pendingUpdate.isAutomatic) {
            installerArguments.Push ("--automatic");
        }
    }

    error = GS::EmptyUniString;
    if (!StartInstaller (installerFile, addOnLocation, installerArguments, kind == AddOnUpdateKind::Automatic, error)) {
        if (isWaiting) {
            IO::fileSystem.Delete (markerLocation);
            SetPendingUpdateCache (false, GS::EmptyUniString);
        }
        const GS::UniString manualUpdateText = UpdateText (ID_AUTOUPDATE_MANUAL_UPDATE);
        if (error.IsEmpty ()) {
            // No error (Windows only): the user declined the administrator prompt, which the Add-On's folder needs.
            isDeclined = true;
            failure = UpdateText (ID_AUTOUPDATE_CANCELLED);
            error = UpdateText (ID_AUTOUPDATE_NEEDS_ADMINISTRATOR) + " " + manualUpdateText;
        } else {
            failure = UpdateText (ID_AUTOUPDATE_INSTALLER_START_FAILED);
            error += "\n\n" + manualUpdateText;
        }
        return false;
    }

    if (isWaiting) {
        ShowPendingUpdate (true, version);
    }
    return true;
}

// "Update Tapir Automatically" and what it depends on: the office policy and the onlineChecks setting.
static AutomaticUpdateState GetAutomaticUpdateState ()
{
    AutomaticUpdateState state;
#if defined (ADDON_RELEASE_BUILD)
    state.isReleaseBuild = true;
#endif
    state.isTurnedOn = Config::Instance ().AutoUpdateAddOn ();
    state.officeAllows = OfficePolicy::Current ().LooksForAddOnUpdateByItself ();
    state.looksByItself = OnlineChecks::Setting () != OnlineChecksSetting::OnRequest;
    return state;
}

static bool IsAutomaticUpdateEffective ()
{
    const AutomaticUpdateState state = GetAutomaticUpdateState ();
    return IsAutomaticUpdateEffective (state.isTurnedOn, state.officeAllows, state.looksByItself);
}

bool TapirPalette::StartAutomaticUpdate ()
{
    // While a lookup runs, UpdateLookupCompleted decides. Without the palette, StopRunningScriptOnQuit would not keep
    // the posted task alive at quit.
    if (quitting || !HasInstance () || isUpdatingAddOn || (VersionChecker::HasStarted () && !VersionChecker::IsLookupCompleted ())) {
        return false;
    }
    if (automaticUpdate.isRunning) {
        return true;
    }

    AutomaticUpdateState state = GetAutomaticUpdateState ();
    state.hasNewerVersion = !VersionChecker::IsUsingLatestVersion ();
    if (!state.isReleaseBuild || !state.hasNewerVersion || !IsAutomaticUpdateEffective ()) {
        return false;   // before the folder is probed below
    }
    const GS::UniString version = VersionChecker::LatestVersion ();
    const GS::UniString installerUrl = VersionChecker::LatestInstallerDownloadUrl ();
    GS::UniString pendingVersion;
    IO::Location addOnLocation;
    ACAPI_GetOwnLocation (&addOnLocation);
    state.hasInstaller = !installerUrl.IsEmpty ();
    state.isPending = GetPendingAddOnUpdate (pendingVersion);
    state.canReplaceAddOn = CanReplaceAddOnWithoutElevation (addOnLocation);
    state.earlierAttempts = OnlineChecks::AutomaticUpdateAttempts (version);
    switch (DecideAutomaticUpdate (state)) {
        case AutomaticUpdate::Start:
            break;
        case AutomaticUpdate::No:
            return state.isPending;
        // Both are told once per release, not at every start: the attempt count moves on when they were
        case AutomaticUpdate::NeedsAdministrator:
            if (state.earlierAttempts == 0) {
                OnlineChecks::SetAutomaticUpdateAttempts (version, 1);
                ACAPI_WriteReport (UpdateText (ID_AUTOUPDATE_AUTO_NEEDS_ADMINISTRATOR), false, version.ToPrintf (), version.ToPrintf ());
            }
            return false;
        case AutomaticUpdate::GaveUp:
            if (state.earlierAttempts == MaxAutomaticUpdateAttempts) {
                OnlineChecks::SetAutomaticUpdateAttempts (version, MaxAutomaticUpdateAttempts + 1);
                ACAPI_WriteReport (UpdateText (ID_AUTOUPDATE_AUTO_GAVE_UP), false, version.ToPrintf (), MaxAutomaticUpdateAttempts, version.ToPrintf ());
            }
            return false;
    }

    GS::UniString error;
    IO::Location installerFile;
    if (!CreateInstallerFile (installerFile, error)) {
        ACAPI_WriteReport (UpdateText (ID_AUTOUPDATE_AUTO_FAILED), false, version.ToPrintf (), error.ToPrintf ());
        return false;
    }

    // Downloads the installer on its own thread, then starts it on the main thread, as StartRepositoryDownload does.
    class DownloadTask : public GS::Runnable {
        const GS::UniString installerUrl;
        const IO::Location  installerFile;
        const GS::UniString version;

        class CompletedTask : public GS::Runnable {
            const DownloadResult result;
            const DeferredText   downloadError;
            const IO::Location   installerFile;
            const GS::UniString  version;
        public:
            CompletedTask (DownloadResult _result, const DeferredText& _downloadError, const IO::Location& _installerFile, const GS::UniString& _version)
                : result (_result), downloadError (_downloadError), installerFile (_installerFile), version (_version)
            {
            }
            virtual void Run () override
            {
                ForgetPostedTask (this);
                automaticUpdate.isRunning = false;
                if (quitting) {
                    return;
                }
                // Another Archicad on the same Add-On file may have arranged it meanwhile, and the user may have
                // turned it off.
                GS::UniString pendingVersion;
                pendingUpdateCache.isRead = false;
                if (GetPendingAddOnUpdate (pendingVersion) || !IsAutomaticUpdateEffective ()) {
                    ShowPendingUpdate (pendingUpdateCache.isPending, pendingVersion);
                    return;
                }
                GS::UniString error;
                if (result == DownloadResult::Succeeded) {
                    OnlineChecks::SetAutomaticUpdateAttempts (version, OnlineChecks::AutomaticUpdateAttempts (version) + 1);
                    bool isDeclined = false;
                    GS::UniString failure;
                    if (StartAddOnUpdate (installerFile, version, AddOnUpdateKind::Automatic, isDeclined, failure, error)) {
                        ACAPI_WriteReport (UpdateText (ID_AUTOUPDATE_PENDING_TEXT), false, version.ToPrintf ());
                        return;
                    }
                    error = failure + " " + error;
                } else if (downloadError) {
                    error = UpdateText (ID_AUTOUPDATE_DOWNLOAD_FAILED) + " " + downloadError ();
                }
                // Offered as without the automatic update; the next start tries again
                ShowPendingUpdate (false, GS::EmptyUniString);
                ACAPI_WriteReport (UpdateText (ID_AUTOUPDATE_AUTO_FAILED), false, version.ToPrintf (), error.ToPrintf ());
            }
        };

    public:
        DownloadTask (const GS::UniString& _installerUrl, const IO::Location& _installerFile, const GS::UniString& _version)
            : installerUrl (_installerUrl), installerFile (_installerFile), version (_version)
        {
        }
        virtual void Run () override
        {
            DeferredText downloadError;
            const DownloadResult result = DownloadBinaryFile (installerUrl, installerFile, [] (GS::UInt64, GS::UInt64) { return !quitting; }, downloadError);
            // Under the lock, for the reason given in StartRepositoryDownload
            std::lock_guard<std::mutex> lock (postedTasksMutex);
            if (!quitting) {
                GS::RunnableTask task = new CompletedTask (result, downloadError, installerFile, version);
                finishedTasks.clear ();
                postedTasks.push_back (task);
                GS::MessageLoopExecutor ().Execute (task);
            }
        }
    };

    if (automaticUpdate.executor != nullptr) {
        // Its completion has run, so at most the end of its Run is left.
        automaticUpdate.executor->Wait ();
        delete automaticUpdate.executor;
        automaticUpdate.executor = nullptr;
    }
    try {
        automaticUpdate.executor = new GS::ThreadedExecutor ();
        automaticUpdate.version = version;
        automaticUpdate.isRunning = true;
        automaticUpdate.executor->Execute (new DownloadTask (installerUrl, installerFile, version));
    } catch (...) {
        automaticUpdate.isRunning = false;
        return false;
    }
    Instance ().SetRunButtonIcon ();
    return true;
}

void TapirPalette::StopAutomaticUpdateOnQuit ()
{
    if (automaticUpdate.executor == nullptr) {
        return;
    }
    // StopRunningScriptOnQuit has set quitting, which cancels the download; the next start tries again. A thread that
    // still waits for the server is left to itself, as in StopRepositoryDownloadOnQuit.
    if (automaticUpdate.executor->Wait (GS::Timeout (0, 0, 2))) {
        delete automaticUpdate.executor;
    }
    automaticUpdate.executor = nullptr;
}

// Turned off while the installer waits for Archicad to close: it gives up when its marker is gone. An update the user
// chose ("Update when Archicad closes") stays.
static void CallOffAutomaticUpdate ()
{
    PendingAddOnUpdate pendingUpdate;
    if (!ReadPendingUpdateMarker (pendingUpdate) || !pendingUpdate.isAutomatic) {
        return;
    }
    const GS::UniString addOnPath = GetOwnAddOnPath ();
    IO::fileSystem.Delete (GetPendingUpdateMarkerLocation (addOnPath));
    IO::fileSystem.Delete (GetFinishUpdateRequestLocation (addOnPath));
    ShowPendingUpdate (false, GS::EmptyUniString);
}

void TapirPalette::ToggleAutomaticUpdates ()
{
    const auto tell = [] (const GS::UniString& text1, const GS::UniString& text2) {
        DGAlert (DG_INFORMATION, UpdateText (ID_AUTOUPDATE_ALERT_TITLE), text1, text2, UpdateText (ID_AUTOUPDATE_OK_BUTTON));
    };
    const AutomaticUpdateState state = GetAutomaticUpdateState ();
    if (!state.officeAllows) {
        tell (OfficePolicy::Current ().addOnUpdates == OfficePolicy::AddOnUpdates::Office ?
            GetLocalizedString (ID_OFFICE_POLICY_STRINGS, ID_OFFICE_POLICY_STRINGS_OFFICE_MANAGES) :
            UpdateText (ID_AUTOUPDATE_AUTO_OFFICE_ON_REQUEST), GS::EmptyUniString);
        return;
    }
    if (!state.looksByItself) {
        tell (UpdateText (ID_AUTOUPDATE_AUTO_NOT_ONLINE_TEXT1), UpdateText (ID_AUTOUPDATE_AUTO_NOT_ONLINE_TEXT2));
        return;
    }

    const bool turnOn = !state.isTurnedOn;
    const bool saved = Config::Instance ().EditFile ([turnOn] (std::string& text) {
        std::string result;
        if (!SetTopLevelJsonBool (text, "autoUpdateAddOn", turnOn, result)) {
            return false;
        }
        text = result;
        return true;
    });
    if (!saved) {
        DGAlert (DG_ERROR, GetLocalizedString (ID_SETTINGS_STRINGS, ID_SETTINGS_STRINGS_SAVE_FAILED_TITLE),
            GS::UniString::Printf (GetLocalizedString (ID_SETTINGS_STRINGS, ID_SETTINGS_STRINGS_SAVE_FAILED_TEXT),
                Config::GetConfigFileLocation ().ToDisplayText ().ToPrintf ()),
            GS::EmptyUniString, UpdateText (ID_AUTOUPDATE_OK_BUTTON));
        return;
    }
    ApplyAutomaticUpdateMenuItemState ();
    if (turnOn) {
        // Asked for now, so a release that could not be installed before is tried again
        const GS::UniString version = VersionChecker::LatestVersion ();
        if (OnlineChecks::AutomaticUpdateAttempts (version) > 0) {
            OnlineChecks::SetAutomaticUpdateAttempts (version, 0);
        }
        StartAutomaticUpdate ();
    } else {
        CallOffAutomaticUpdate ();
    }
}

void TapirPalette::ApplyAutomaticUpdateMenuItemState ()
{
    SetMenuItemChecked (ID_ADDON_MENU_FOR_AUTO_UPDATE, ID_ADDON_MENU_AUTO_UPDATE, IsAutomaticUpdateEffective ());
}

bool TapirPalette::UpdateAddOn (const GS::UniString& reason)
{
    // A second call during the download (e.g. from the menu) returns true, so the callers do not run a script
    if (isUpdatingAddOn) {
        return true;
    }
    // The office installs Tapir (#4398): nothing is offered, whoever asks (also askUpdatingAddOnBeforeEachExecution)
    const OfficePolicy::Policy& officePolicy = OfficePolicy::Current ();
    if (officePolicy.addOnUpdates == OfficePolicy::AddOnUpdates::Office) {
        return false;
    }
    isUpdatingAddOn = true;
    const GS::OnExit resetIsUpdatingAddOn ([] () { isUpdatingAddOn = false; });

    if (VersionChecker::IsUsingLatestVersion ()) {
        return false;
    }

    // An update of this Add-On file already waits for Archicad to close (also one arranged by another Archicad):
    // no second download, and the script runs.
    GS::UniString pendingVersion;
    if (GetPendingAddOnUpdate (pendingVersion)) {
        return false;
    }

    // "Update when Archicad closes" is the first, default button. The second one is the dialog's cancel button,
    // so it is "Continue with this version": closing the dialog never quits Archicad. With a reason (a script that
    // needs a newer Tapir, #4426) the reason comes first and the versions follow it.
    const GS::UniString versionsText = GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_NEWVERSION_ALERT_TEXT1),
        ADDON_VERSION, VersionChecker::LatestVersion ().ToPrintf ());
    const short response = DGAlert (DG_WARNING,
        UpdateText (ID_AUTOUPDATE_NEWVERSION_ALERT_TITLE),
        reason.IsEmpty () ? versionsText : reason,
        reason.IsEmpty () ? UpdateText (ID_AUTOUPDATE_NEWVERSION_ALERT_TEXT2) :
            versionsText + " " + UpdateText (ID_AUTOUPDATE_NEWVERSION_ALERT_TEXT2),
        UpdateText (ID_AUTOUPDATE_UPDATE_WHEN_CLOSED_BUTTON),
        UpdateText (ID_AUTOUPDATE_NEWVERSION_ALERT_BUTTON2),
        UpdateText (ID_AUTOUPDATE_NEWVERSION_ALERT_BUTTON1));

    if (response != DG_OK && response != DG_THIRD) {
        return false;
    }
    const bool updateWhenArchicadCloses = response == DG_OK;

    const GS::UniString& installerDownloadUrl = VersionChecker::LatestInstallerDownloadUrl ();
    if (installerDownloadUrl.IsEmpty ()) {
        DGAlert (DG_ERROR, UpdateText (ID_AUTOUPDATE_ALERT_TITLE), UpdateText (ID_AUTOUPDATE_INSTALLER_MISSING_TEXT1),
            UpdateText (ID_AUTOUPDATE_INSTALLER_MISSING_TEXT2), UpdateText (ID_AUTOUPDATE_OK_BUTTON));
        return false;
    }

    // Only "Update and Restart Archicad" quits Archicad without its own prompt: an update when Archicad closes leaves
    // the closing, and Archicad's save prompt, to the user.
    if (!updateWhenArchicadCloses && !SaveOrSendBeforeQuit ()) {
        return false;
    }

    GS::UniString error;
    IO::Location installerFile;
    if (!CreateInstallerFile (installerFile, error)) {
        DGAlert (DG_ERROR, UpdateText (ID_AUTOUPDATE_ALERT_TITLE), UpdateText (ID_AUTOUPDATE_DOWNLOAD_FAILED), error, UpdateText (ID_AUTOUPDATE_OK_BUTTON));
        return false;
    }

    DownloadResult downloadResult = DownloadResult::Failed;
    DeferredText downloadError;
    {
        DownloadProcessWindow processWindow (UpdateText (ID_AUTOUPDATE_ALERT_TITLE), UpdateText (ID_AUTOUPDATE_DOWNLOADING));
        downloadResult = DownloadBinaryFile (installerDownloadUrl, installerFile, [&processWindow] (GS::UInt64 downloadedSize, GS::UInt64 totalSize) {
            return processWindow.SetProgress (downloadedSize, totalSize);
        }, downloadError);
    }
    if (downloadResult == DownloadResult::Cancelled) {
        return false;
    }
    if (downloadResult != DownloadResult::Succeeded) {
        DGAlert (DG_ERROR, UpdateText (ID_AUTOUPDATE_ALERT_TITLE), UpdateText (ID_AUTOUPDATE_DOWNLOAD_FAILED), downloadError (), UpdateText (ID_AUTOUPDATE_OK_BUTTON));
        return false;
    }

    const AddOnUpdateKind kind = updateWhenArchicadCloses ? AddOnUpdateKind::WhenArchicadCloses : AddOnUpdateKind::Restart;
    bool isDeclined = false;
    GS::UniString failure;
    if (!StartAddOnUpdate (installerFile, VersionChecker::LatestVersion (), kind, isDeclined, failure, error)) {
        DGAlert (isDeclined ? DG_INFORMATION : DG_ERROR, UpdateText (ID_AUTOUPDATE_ALERT_TITLE), failure, error, UpdateText (ID_AUTOUPDATE_OK_BUTTON));
        return false;
    }

    if (updateWhenArchicadCloses) {
        DGAlert (DG_INFORMATION,
            UpdateText (ID_AUTOUPDATE_NEWVERSION_ALERT_TITLE),
            GS::UniString::Printf (UpdateText (ID_AUTOUPDATE_UPDATE_WHEN_CLOSED_TEXT), VersionChecker::LatestVersion ().ToPrintf ()),
            GS::EmptyUniString, UpdateText (ID_AUTOUPDATE_OK_BUTTON));
        // Archicad keeps running, so the caller may run its script
        return false;
    }

    return true;
}

#define PREFERENCES_VERSION 12
#define PREFERENCES_VERSION_BEFORE_SHORTCUT_LABELS 11
#define PREFERENCES_VERSION_BEFORE_SHORTCUT_SLOTS 10
static const GS::UniString ShortcutSlotEmptyMarker ("(unassigned)");   // never a valid file path; "" would be dropped by SkipEmptyParts
static const GS::UniString ShortcutLabelDefaultMarker ("(default)");   // means "use the default 'Run Script Shortcut N' text"; "" would be dropped by SkipEmptyParts

void TapirPalette::SaveScriptsToPreferences ()
{
    GS::UniString preferencesStr;
    for (const GS::Ref<PopUpItemData>& popUpItemData : addedScripts) {
        GS::UniString pathStr;
        popUpItemData->fileLocation.ToPath (&pathStr);
        preferencesStr += pathStr + '\n';
    }
    // The dropdown's item index, as before, so that every Tapir version reads the blob the same way
    const GS::Ref<PopUpItemData> selectedScript = GetSelectedScript ();
    preferencesStr += GS::ValueToUniString (GetPreferencesItemIndex (selectedScript));
    for (short slot = 0; slot < ScriptShortcutSlotCount; ++slot) {
        GS::UniString slotPathStr = ShortcutSlotEmptyMarker;
        if (!scriptShortcutSlots[slot].IsEmpty ()) {
            scriptShortcutSlots[slot].ToPath (&slotPathStr);
        }
        preferencesStr += '\n' + slotPathStr;
    }
    for (short slot = 0; slot < ScriptShortcutSlotCount; ++slot) {
        const GS::UniString& labelStr = scriptShortcutLabels[slot].IsEmpty () ? ShortcutLabelDefaultMarker : scriptShortcutLabels[slot];
        preferencesStr += '\n' + labelStr;
    }
    auto cStr = preferencesStr.ToCStr ();
    // +1 keeps the terminating null in the stored blob; older builds stored strlen bytes
    // only, which made the load side read past its buffer (see AddScriptsFromPreferences).
    ACAPI_SetPreferences (PREFERENCES_VERSION, (GSSize)strlen (cStr.Get()) + 1, cStr.Get());

    // The selection by its path as well, which outlives a change of the list (GetSavedSelection)
    paletteState.SetSelected (selectedScript != nullptr ? GetScriptPath (*selectedScript) : GS::EmptyUniString);
    paletteState.Save ();
}

GS::UniString TapirPalette::GetScriptPath (const PopUpItemData& popUpData)
{
    GS::UniString path;
    popUpData.fileLocation.ToPath (&path);
    return path;
}

GS::Ref<TapirPalette::PopUpItemData> TapirPalette::GetSavedSelection () const
{
    const GS::UniString& selectedPath = paletteState.Selected ();
    if (!selectedPath.IsEmpty ()) {
        for (const GS::Ref<PopUpItemData>& popUpItemData : GetAllScripts ()) {
            if (GetScriptPath (*popUpItemData) == selectedPath) {
                return popUpItemData;
            }
        }
    }

    return GS::Ref<PopUpItemData> ();
}

short TapirPalette::GetPreferencesItemIndex (const GS::Ref<PopUpItemData>& script) const
{
    if (script != nullptr) {
        const VisibleItemList items = BuildVisibleItems (false);
        for (UIndex i = 0; i < items.GetSize (); ++i) {
            if (items[i].kind == VisibleItem::Kind::Script && items[i].script == script) {
                return static_cast<short> (DG::PopUp::TopItem + i);
            }
        }
    }
    return DG::PopUp::TopItem;
}

bool TapirPalette::IsValidLocation (const IO::Location& location)
{
    if (location.IsEmpty ()) {
        return false;
    }

    bool exists = false;
    GSErrCode err = IO::fileSystem.Contains (location, &exists);
    return err == NoError && exists;
}

short TapirPalette::AddScriptsFromPreferences ()
{
    // The caller shows the result with RebuildScriptPopUp. hasAddedScript stays as it was, as the separator did.
    addedScripts.Clear ();
    for (short slot = 0; slot < ScriptShortcutSlotCount; ++slot) {
        scriptShortcutSlots[slot] = IO::Location ();
        scriptShortcutLabels[slot] = GS::EmptyUniString;
    }

    Int32 version;
    GSSize nBytes;

    ACAPI_GetPreferences (&version, &nBytes, nullptr);
    if (nBytes <= 0 || (version != PREFERENCES_VERSION && version != PREFERENCES_VERSION_BEFORE_SHORTCUT_LABELS && version != PREFERENCES_VERSION_BEFORE_SHORTCUT_SLOTS)) {
        return DG::PopUp::TopItem;
    }

    std::unique_ptr<char[]> data (new char[nBytes + 1]);
    ACAPI_GetPreferences (&version, &nBytes, data.get ());
    // Blobs stored by older builds have no terminating null (they stored strlen bytes),
    // so the length must come from nBytes, never from scanning for a null. strnlen still
    // trims the terminator that current builds do store. The code page stays the one
    // SaveScriptsToPreferences writes with (ToCStr's default), so older blobs read as before.
    data.get ()[nBytes] = '\0';
    const GS::USize textLen = static_cast<GS::USize> (strnlen (data.get (), static_cast<size_t> (nBytes)));
    GS::Array<GS::UniString> scriptPathArray;
    GS::UniString (data.get (), textLen).Split ("\n", GS::UniString::SkipEmptyParts, &scriptPathArray);

    if (version == PREFERENCES_VERSION && scriptPathArray.GetSize () >= 2 * ScriptShortcutSlotCount) {
        // Labels were appended last, so they must be popped first.
        for (short slot = ScriptShortcutSlotCount - 1; slot >= 0; --slot) {
            GS::UniString labelStr = scriptPathArray.GetLast ();
            scriptPathArray.DeleteLast ();
            // A menu text the Script Manager wrote before it was shortened, "Run Script Shortcut 2: Name", is now
            // "Tapir: Name", the Script Manager's SHORTCUT_MENU_TEXT then the name (what it writes when it shows the script)
            const GS::UniString oldPrefix = GS::UniString::Printf ("Run Script Shortcut %d: ", (int) (slot + 1));
            if (labelStr.BeginsWith (oldPrefix)) {
                labelStr = MarketplaceText (ID_SCRIPT_MANAGER_STRINGS_SHORTCUT_MENU_TEXT) + labelStr.GetSuffix (labelStr.GetLength () - oldPrefix.GetLength ());
            }
            if (labelStr != ShortcutLabelDefaultMarker) {
                scriptShortcutLabels[slot] = labelStr;
            }
        }
        for (short slot = ScriptShortcutSlotCount - 1; slot >= 0; --slot) {
            GS::UniString slotPathStr = scriptPathArray.GetLast ();
            scriptPathArray.DeleteLast ();
            if (slotPathStr != ShortcutSlotEmptyMarker) {
                scriptShortcutSlots[slot] = IO::Location (slotPathStr);
            }
        }
    } else if (version == PREFERENCES_VERSION_BEFORE_SHORTCUT_LABELS && scriptPathArray.GetSize () >= ScriptShortcutSlotCount) {
        for (short slot = ScriptShortcutSlotCount - 1; slot >= 0; --slot) {
            GS::UniString slotPathStr = scriptPathArray.GetLast ();
            scriptPathArray.DeleteLast ();
            if (slotPathStr != ShortcutSlotEmptyMarker) {
                scriptShortcutSlots[slot] = IO::Location (slotPathStr);
            }
        }
    }

    ApplyAllShortcutMenuItemTexts ();

    short selectedItemBeforeClose = -1;
    if (!scriptPathArray.IsEmpty () && GS::UniStringToValue<short> (scriptPathArray.GetLast (), selectedItemBeforeClose, GS::ToValueMode::Strict)) {
        scriptPathArray.DeleteLast();
    }
    for (auto&& scriptPath : scriptPathArray) {
        IO::Location ownScript (scriptPath);
        if (!IsValidLocation (ownScript)) {
            continue;
        }
        hasAddedScript = true;
        // Each one goes first, as when they were inserted at the top of the dropdown.
        GS::Ref<PopUpItemData> popUpItemData = GS::NewRef<PopUpItemData> (ownScript);
        if (PrepareScript (*popUpItemData)) {
            addedScripts.Insert (0, popUpItemData);
        }
    }
    return selectedItemBeforeClose;
}

// Add scripts...: not while the office policy turns it off ("personalScripts": false, or "authoring":
// {"allowAddScripts": false}, #4420).
bool TapirPalette::AddNewScript ()
{
    if (!OfficePolicy::Current ().AllowsAddScripts ()) {
        return false;
    }
    const std::string pythonTypeName = GetPythonFileTypeName ();
    FTM::FileTypeManager	ftMan ("Python Script");
    FTM::GroupID			gid = ftMan.AddGroup (pythonTypeName.c_str ());
    ftMan.AddType (FTM::FileType (pythonTypeName.c_str (), "py", '    ', '    ', 0), gid);
    DG::FileDialog dlg (DG::FileDialog::OpenMultiFile);
    dlg.AddFilter (gid);
    dlg.SetHeader (PaletteText (ID_PALETTE_STRINGS_SELECT_SCRIPTS_TITLE));
    dlg.SetOKButtonText (PaletteText (ID_PALETTE_STRINGS_SELECT_SCRIPTS_BUTTON));
    if (!dlg.Invoke ()) {
        return false;
    }
    GS::Array<IO::Location> files;
    for (UIndex i = 0; i < dlg.GetSelectionCount (); ++i) {
        files.Push (dlg.GetSelectedFile (i));
    }
    return AddScriptFiles (files);
}

bool TapirPalette::AddScriptFiles (const GS::Array<IO::Location>& files)
{
    if (!OfficePolicy::Current ().AllowsAddScripts ()) {   // also files dropped on the Script Manager
        return false;
    }
    bool hasNew = false;
    for (const IO::Location& file : files) {
        if (IsPopUpContainsFile (file)) {
            continue;
        }
        hasAddedScript = true;
        GS::Ref<PopUpItemData> popUpItemData = GS::NewRef<PopUpItemData> (file);
        if (PrepareScript (*popUpItemData)) {
            addedScripts.Insert (0, popUpItemData);
        }
        hasNew = true;
    }

    if (hasNew) {
        // The newest added script, the first of its section
        RebuildScriptPopUp (addedScripts.IsEmpty () ? GS::Ref<PopUpItemData> () : addedScripts[0]);
        SaveScriptsToPreferences ();
        }

    return hasNew;
}

// The Script Manager's Remove: as the Remove button, for any script the user added, whichever the dropdown shows. The
// dropdown keeps its script unless that is the one removed.
void TapirPalette::RemoveAddedScript (const IO::Location& fileLocation)
{
    UIndex index = 0;
    while (index < addedScripts.GetSize () && !(addedScripts[index]->fileLocation == fileLocation)) {
        ++index;
    }
    if (index >= addedScripts.GetSize ()) {
        return;
    }

    GS::Ref<PopUpItemData> selectedScript = GetSelectedScript ();
    const IO::Location selectedLocation = selectedScript != nullptr ? selectedScript->fileLocation : IO::Location ();
    addedScripts.Delete (index);
    if (addedScripts.IsEmpty ()) {
        hasAddedScript = false;
    }

    // The dropdown keeps its script; when that is the removed one, it goes back to "Tapir".
    RebuildScriptPopUp (selectedScript != nullptr && selectedLocation == fileLocation ? GS::Ref<PopUpItemData> () : selectedScript);
    SetRunButtonIcon ();

    SaveScriptsToPreferences ();
}

