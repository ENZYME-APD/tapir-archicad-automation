#include "BuiltInScriptsBundle.hpp"

#include <cstring>
#include <set>

static const char FormatLine[] = "tapir-built-in-scripts 1 ";
static constexpr std::size_t FormatLineLength = sizeof (FormatLine) - 1;
static constexpr std::size_t IdLength = 64;

// The line that starts at pos, without its '\n'; pos moves past the '\n'. False when there is no '\n'.
static bool ReadLine (const char* data, std::size_t size, std::size_t& pos, std::string& line)
{
    const void* end = pos < size ? std::memchr (data + pos, '\n', size - pos) : nullptr;
    if (end == nullptr) {
        return false;
    }
    const std::size_t lineEnd = static_cast<std::size_t> (static_cast<const char*> (end) - data);
    line.assign (data + pos, lineEnd - pos);
    pos = lineEnd + 1;
    return true;
}

static bool IsLowerHex (char c)
{
    return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
}

static bool ReadIdLine (const char* data, std::size_t size, std::size_t& pos, std::string& id)
{
    std::string line;
    if (data == nullptr || !ReadLine (data, size, pos, line)) {
        return false;
    }
    if (line.size () != FormatLineLength + IdLength || line.compare (0, FormatLineLength, FormatLine) != 0) {
        return false;
    }
    id = line.substr (FormatLineLength);
    for (const char c : id) {
        if (!IsLowerHex (c)) {
            return false;
        }
    }
    return true;
}

bool ReadBuiltInScriptsBundleId (const char* data, std::size_t size, std::string& id)
{
    std::size_t pos = 0;
    id.clear ();
    if (!ReadIdLine (data, size, pos, id)) {
        id.clear ();
        return false;
    }
    return true;
}

bool IsSafeBundlePath (const std::string& path)
{
    if (path.empty () || path.front () == '/' || path.back () == '/') {
        return false;
    }
    std::size_t nameStart = 0;
    while (nameStart <= path.size ()) {
        std::size_t nameEnd = path.find ('/', nameStart);
        if (nameEnd == std::string::npos) {
            nameEnd = path.size ();
        }
        const std::string name = path.substr (nameStart, nameEnd - nameStart);
        if (name.empty () || name == "." || name == "..") {
            return false;
        }
        nameStart = nameEnd + 1;
    }
    for (const char c : path) {
        if (c == '\\' || c == ':' || static_cast<unsigned char> (c) < 0x20 || c == 0x7f) {
            return false;
        }
    }
    return true;
}

static bool ReadEntries (const char* data, std::size_t size, std::size_t pos, std::vector<BundledFile>& files)
{
    std::set<std::string> paths;
    std::string line;
    while (pos < size) {
        if (!ReadLine (data, size, pos, line) || line.compare (0, 5, "file ") != 0) {
            return false;
        }
        std::size_t i = 5;
        std::size_t length = 0;
        const std::size_t digitsStart = i;
        while (i < line.size () && line[i] >= '0' && line[i] <= '9') {
            if (i - digitsStart >= 12) {
                return false;   // no built-in script is a terabyte
            }
            length = length * 10 + static_cast<std::size_t> (line[i] - '0');
            ++i;
        }
        if (i == digitsStart || i >= line.size () || line[i] != ' ') {
            return false;
        }
        const std::string path = line.substr (i + 1);
        if (!IsSafeBundlePath (path) || !paths.insert (path).second) {
            return false;
        }
        if (length > size - pos || size - pos - length < 1 || data[pos + length] != '\n') {
            return false;
        }
        files.push_back ({ path, std::vector<char> (data + pos, data + pos + length) });
        pos += length + 1;
    }
    return true;
}

bool ReadBuiltInScriptsBundle (const char* data, std::size_t size, BuiltInScriptsBundle& bundle)
{
    bundle = BuiltInScriptsBundle ();
    std::size_t pos = 0;
    if (!ReadIdLine (data, size, pos, bundle.id) || !ReadEntries (data, size, pos, bundle.files)) {
        bundle = BuiltInScriptsBundle ();
        return false;
    }
    return true;
}
