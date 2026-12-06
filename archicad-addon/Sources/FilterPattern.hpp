#pragma once

// Standard C++ only, no Archicad header: tools/tests/test_filter_pattern.py compiles this file on its own.
//
// A file filter of Documents/Tapir/config.json: the includePattern, excludePattern and excludeFromDownloadPattern
// of a repository or local folder, a regular expression (ECMAScript, as std::regex) matched against the whole path.
// The constructor and Matches throw nothing: a pattern that is no regular expression (such as the wildcard "*.py")
// made std::regex throw while the palette listed its scripts, which left the palette unbuilt, or, on the repository
// download thread, ended Archicad. Such a pattern is not set, so the source is used as if it had none; the caller
// tells the user with Error.

#include <memory>
#include <regex>
#include <string>

class FilterPattern {
public:
    explicit FilterPattern (const std::string& pattern);

    // A pattern that is a regular expression: Matches tests it.
    bool IsSet () const { return regex != nullptr; }
    // A pattern was given but it is no regular expression; Error says why.
    bool IsInvalid () const { return !error.empty (); }
    const std::string& Error () const { return error; }
    const std::string& Pattern () const { return pattern; }

    // Whether the whole text matches. False when the pattern is not set, and when std::regex gives up on the text
    // (a pattern too complex for it), which then counts as no match.
    bool Matches (const std::string& text) const;

private:
    std::string                  pattern;
    std::string                  error;
    std::unique_ptr<std::regex>  regex;
};
