#include "RepositoryDownloadState.hpp"

#include <sstream>

namespace {

const char* const Header = "tapir-repository-download 1";

bool IsOneLine (const std::string& text)
{
    return text.find ('\n') == std::string::npos && text.find ('\r') == std::string::npos;
}

bool IsSha (const std::string& text)
{
    if (text.empty ()) {
        return false;
    }
    for (const char c : text) {
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) {
            return false;
        }
    }
    return true;
}

// Splits "<word> <rest>" at the first space; rest may contain spaces.
bool SplitFirst (const std::string& text, std::string& word, std::string& rest)
{
    const size_t space = text.find (' ');
    if (space == std::string::npos) {
        return false;
    }
    word = text.substr (0, space);
    rest = text.substr (space + 1);
    return true;
}

bool ReadSize (const std::string& text, std::uint64_t& size)
{
    if (text.empty () || text.size () > 19) {
        return false;
    }
    size = 0;
    for (const char c : text) {
        if (c < '0' || c > '9') {
            return false;
        }
        size = size * 10 + static_cast<std::uint64_t> (c - '0');
    }
    return true;
}

}

std::string WriteRepositoryDownloadState (const RepositoryDownloadState& state)
{
    std::ostringstream out;
    out << Header << '\n';
    // An entry that does not fit on one line is left out, and so is the ETag that vouches for it: the next download
    // then lists the folder and downloads that file again, which is what an empty state does too.
    bool complete = IsOneLine (state.source) && IsOneLine (state.exclude);
    out << "source " << (IsOneLine (state.source) ? state.source : std::string ()) << '\n';
    out << "exclude " << (IsOneLine (state.exclude) ? state.exclude : std::string ()) << '\n';
    std::ostringstream entries;
    for (const auto& folder : state.folders) {
        if (!IsSha (folder.second) || folder.first.empty () || !IsOneLine (folder.first)) {
            complete = false;
            continue;
        }
        entries << "folder " << folder.second << ' ' << folder.first << '\n';
    }
    for (const auto& file : state.files) {
        if (!IsSha (file.second.sha) || file.first.empty () || !IsOneLine (file.first)) {
            complete = false;
            continue;
        }
        entries << "file " << file.second.sha << ' ' << file.second.size << ' ' << file.first << '\n';
    }
    out << "etag " << (complete && IsOneLine (state.etag) ? state.etag : std::string ()) << '\n';
    out << entries.str ();
    return out.str ();
}

bool ReadRepositoryDownloadState (const std::string& text, RepositoryDownloadState& state)
{
    state = RepositoryDownloadState ();
    RepositoryDownloadState result;
    std::istringstream in (text);
    std::string line;
    if (!std::getline (in, line) || line != Header) {
        return false;
    }
    bool hasSource = false;
    bool hasExclude = false;
    bool hasEtag = false;
    while (std::getline (in, line)) {
        if (line.empty () || line.find ('\r') != std::string::npos) {
            return false;
        }
        std::string kind;
        std::string rest;
        if (!SplitFirst (line, kind, rest)) {
            return false;
        }
        if (kind == "source" && !hasSource) {
            result.source = rest;
            hasSource = true;
        } else if (kind == "exclude" && !hasExclude) {
            result.exclude = rest;
            hasExclude = true;
        } else if (kind == "etag" && !hasEtag) {
            result.etag = rest;
            hasEtag = true;
        } else if (kind == "folder") {
            std::string sha;
            std::string path;
            if (!SplitFirst (rest, sha, path) || !IsSha (sha) || path.empty () || !result.folders.emplace (path, sha).second) {
                return false;
            }
        } else if (kind == "file") {
            std::string sha;
            std::string sizeAndPath;
            std::string sizeText;
            std::string path;
            RepositoryDownloadState::File file;
            if (!SplitFirst (rest, sha, sizeAndPath) || !IsSha (sha) || !SplitFirst (sizeAndPath, sizeText, path) ||
                !ReadSize (sizeText, file.size) || path.empty ()) {
                return false;
            }
            file.sha = sha;
            if (!result.files.emplace (path, file).second) {
                return false;
            }
        } else {
            return false;
        }
    }
    if (!hasSource || !hasExclude || !hasEtag) {
        return false;
    }
    state = result;
    return true;
}

bool IsPathBelow (const std::string& path, const std::string& folder)
{
    return path.size () > folder.size () + 1 && path.compare (0, folder.size (), folder) == 0 && path[folder.size ()] == '/';
}

void ForgetDownloadedFile (RepositoryDownloadState& state, const std::string& path)
{
    state.files.erase (path);
    state.etag.clear ();
    for (auto it = state.folders.begin (); it != state.folders.end ();) {
        if (IsPathBelow (path, it->first)) {
            it = state.folders.erase (it);
        } else {
            ++it;
        }
    }
}
