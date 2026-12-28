#include "FilterPattern.hpp"

FilterPattern::FilterPattern (const std::string& patternIn)
    : pattern (patternIn)
{
    if (pattern.empty ()) {
        return;
    }
    try {
        regex = std::make_unique<std::regex> (pattern);
    } catch (const std::regex_error& e) {
        regex = nullptr;
        error = e.what ();
        if (error.empty ()) {
            error = "not a regular expression";
        }
    } catch (...) {
        regex = nullptr;
        error = "not a regular expression";
    }
}

bool FilterPattern::Matches (const std::string& text) const
{
    if (regex == nullptr) {
        return false;
    }
    try {
        return std::regex_match (text, *regex);
    } catch (...) {
        return false;
    }
}
