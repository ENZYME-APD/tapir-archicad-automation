#pragma once

// Standard C++ only, no Archicad header: tools/tests/test_built_in_scripts_bundle.py compiles this file on its own and
// reads the pack of builtin-scripts/ with it.
//
// The built-in scripts are packed into one file at build time (Tools/PackBuiltInScripts.py, whose docstring gives
// the format), which the add-on carries as the 'FILE' resource ID_BUILTIN_SCRIPTS_FILE. The palette writes them out
// from it (TapirPalette.cpp, UnpackBuiltInScripts) instead of downloading them from GitHub.

#include <cstddef>
#include <string>
#include <vector>

struct BundledFile {
    std::string       path;       // its path in the repository, '/' separated (builtin-scripts/...)
    std::vector<char> content;
};

struct BuiltInScriptsBundle {
    std::string              id;      // the SHA-256 of the pack's files: a different one means different files
    std::vector<BundledFile> files;
};

// Reads only the pack's id from its first line. False when the data is no pack of this format.
bool ReadBuiltInScriptsBundleId (const char* data, std::size_t size, std::string& id);

// Reads the whole pack. False when the data is no pack of this format, an entry is cut short, or a path is not a
// plain relative path (IsSafeBundlePath) or comes twice; bundle is then left empty.
bool ReadBuiltInScriptsBundle (const char* data, std::size_t size, BuiltInScriptsBundle& bundle);

// A relative path of '/' separated names, none of them empty, "." or "..", with no '\\' or ':' and no control
// character: a path that stays below the folder it is written to.
bool IsSafeBundlePath (const std::string& path);
