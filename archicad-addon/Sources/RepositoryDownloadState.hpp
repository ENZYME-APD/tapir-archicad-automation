#pragma once

// Standard C++ only, no Archicad header: tools/tests/test_repository_download_state.py compiles this file on its own.

#include <cstdint>
#include <map>
#include <string>

// What the palette last downloaded of one configured script repository (TapirPalette::StartRepositoryDownload). It is
// kept in a file next to the downloads, so that the next download only asks GitHub whether the repository's folder
// changed (the ETag of its listing: an unchanged folder answers 304 Not Modified, with no listing), lists only the
// subfolders whose git tree changed, and downloads only the files whose git blob changed (#3390 left every start
// downloading every file again).
struct RepositoryDownloadState
{
    struct File
    {
        std::string   sha;         // the git blob of the file, as GitHub's listing gives it
        std::uint64_t size = 0;    // the bytes downloaded, to tell a file changed or cut short on disk
    };

    // The repository, its folder and the files left out of the download ("<owner>/<name>/<relativeLoc>" and the
    // excludeFromDownload pattern of the configuration): a state of another source is not used.
    std::string source;
    std::string exclude;
    // The ETag of the listing of the repository's folder; empty when that listing must be asked for without it
    // (the first download, or a file of the last one could not be downloaded or is no longer on disk).
    std::string etag;
    // Path in the repository -> git tree of a subfolder all of whose files were downloaded from that tree: its
    // files are kept as they are while GitHub lists the same tree.
    std::map<std::string, std::string> folders;
    // Path in the repository -> the downloaded file.
    std::map<std::string, File> files;
};

// What one download of the configured script repositories sent and got, for GetAddOnStartupStatistics (#3393), which
// compares the download as it was before #3395 (every file, every time) with the one now (only what changed).
struct RepositoryDownloadCounts
{
    std::uint32_t repositories = 0;      // the configured repositories it went through
    std::uint32_t listRequests = 0;      // to GitHub's API: one listing of a folder each
    std::uint32_t notModified = 0;       // of them, answered 304 Not Modified: nothing changed below the folder
    std::uint32_t fileRequests = 0;      // downloads of a file
    std::uint32_t filesDownloaded = 0;   // of them, answered with the file
    std::uint64_t bytes = 0;             // the bodies of every answer
    double        milliseconds = 0;      // from the first request to the end of the last
    bool          allListed = false;     // every repository could be listed (else its files stay as they were)
};

// The state as the text of its file, and back. Reading fails (false, state left empty) for anything this did not
// write, so a damaged file only makes the next download a full one.
std::string WriteRepositoryDownloadState (const RepositoryDownloadState& state);
bool ReadRepositoryDownloadState (const std::string& text, RepositoryDownloadState& state);

// A path below folder ("a/b/c" is below "a/b" and "a", not below "a/bc").
bool IsPathBelow (const std::string& path, const std::string& folder);

// Forgets a file that is no longer on disk as downloaded: the file itself, every folder above it and the ETag, so
// that the next download lists its folder again and downloads it.
void ForgetDownloadedFile (RepositoryDownloadState& state, const std::string& path);
