#include "OnlineCheckRules.hpp"

OnlineChecksSetting ReadOnlineChecksSetting (const std::string& value)
{
    if (value == "everyStart") {
        return OnlineChecksSetting::EveryStart;
    }
    if (value == "onRequest") {
        return OnlineChecksSetting::OnRequest;
    }
    return OnlineChecksSetting::Daily;
}

const char* OnlineChecksSettingName (OnlineChecksSetting setting)
{
    switch (setting) {
        case OnlineChecksSetting::EveryStart: return "everyStart";
        case OnlineChecksSetting::OnRequest:  return "onRequest";
        case OnlineChecksSetting::Daily:      break;
    }
    return "daily";
}

bool IsBetaUpdateChannel (const std::string& value)
{
    return value == "beta";
}

const char* UpdateChannelName (bool isBeta)
{
    return isBeta ? "beta" : "stable";
}

bool IsAutomaticOnlineCheckDue (OnlineChecksSetting setting, double lastCheckSeconds, double nowSeconds)
{
    switch (setting) {
        case OnlineChecksSetting::EveryStart: return true;
        case OnlineChecksSetting::OnRequest:  return false;
        case OnlineChecksSetting::Daily:      break;
    }
    if (lastCheckSeconds <= 0 || nowSeconds < lastCheckSeconds) {
        return true;
    }
    return nowSeconds - lastCheckSeconds >= DailyCheckIntervalSeconds;
}

namespace {

bool IsJsonWhitespace (char c)
{
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

size_t SkipWhitespace (const std::string& text, size_t pos)
{
    while (pos < text.size () && IsJsonWhitespace (text[pos])) {
        ++pos;
    }
    return pos;
}

// pos is at the opening quote; returns the position after the closing quote, or npos.
size_t SkipString (const std::string& text, size_t pos)
{
    for (size_t i = pos + 1; i < text.size (); ++i) {
        if (text[i] == '\\') {
            ++i;
        } else if (text[i] == '"') {
            return i + 1;
        }
    }
    return std::string::npos;
}

// pos is at the first character of a value; returns the position after it, or npos.
size_t SkipValue (const std::string& text, size_t pos)
{
    if (pos >= text.size ()) {
        return std::string::npos;
    }
    const char first = text[pos];
    if (first == '"') {
        return SkipString (text, pos);
    }
    if (first == '{' || first == '[') {
        size_t depth = 0;
        for (size_t i = pos; i < text.size (); ++i) {
            const char c = text[i];
            if (c == '"') {
                i = SkipString (text, i);
                if (i == std::string::npos) {
                    return std::string::npos;
                }
                --i;
            } else if (c == '{' || c == '[') {
                ++depth;
            } else if (c == '}' || c == ']') {
                if (depth == 0) {
                    return std::string::npos;
                }
                if (--depth == 0) {
                    return i + 1;
                }
            }
        }
        return std::string::npos;
    }
    size_t end = pos;
    while (end < text.size () && !IsJsonWhitespace (text[end]) && text[end] != ',' && text[end] != '}' && text[end] != ']') {
        ++end;
    }
    return end == pos ? std::string::npos : end;
}

std::string JsonString (const std::string& value)
{
    static const char* const hex = "0123456789abcdef";
    std::string out = "\"";
    for (const char c : value) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char> (c) < 0x20) {
                    out += "\\u00";
                    out += hex[(c >> 4) & 0xf];
                    out += hex[c & 0xf];
                } else {
                    out += c;
                }
        }
    }
    return out + "\"";
}

}

namespace {

// valueJson: the member's new value, already written as JSON.
bool SetTopLevelJsonMember (const std::string& text, const std::string& key, const std::string& valueJson, std::string& result)
{
    size_t pos = 0;
    if (text.compare (0, 3, "\xEF\xBB\xBF") == 0) {
        pos = 3;
    }
    pos = SkipWhitespace (text, pos);
    if (pos >= text.size () || text[pos] != '{') {
        return false;
    }
    const size_t afterBrace = pos + 1;
    const std::string quotedKey = JsonString (key);
    const std::string member = quotedKey + ": " + valueJson;

    size_t valueStart = std::string::npos;
    size_t valueEnd = std::string::npos;
    size_t firstMember = std::string::npos;
    size_t objectEnd = std::string::npos;
    pos = SkipWhitespace (text, afterBrace);
    if (pos < text.size () && text[pos] == '}') {
        objectEnd = pos;
    }
    while (objectEnd == std::string::npos) {
        if (pos >= text.size () || text[pos] != '"') {
            return false;
        }
        if (firstMember == std::string::npos) {
            firstMember = pos;
        }
        const size_t keyEnd = SkipString (text, pos);
        if (keyEnd == std::string::npos) {
            return false;
        }
        const bool isKey = text.compare (pos, keyEnd - pos, quotedKey) == 0;
        pos = SkipWhitespace (text, keyEnd);
        if (pos >= text.size () || text[pos] != ':') {
            return false;
        }
        pos = SkipWhitespace (text, pos + 1);
        const size_t end = SkipValue (text, pos);
        if (end == std::string::npos) {
            return false;
        }
        if (isKey && valueStart == std::string::npos) {
            valueStart = pos;
            valueEnd = end;
        }
        pos = SkipWhitespace (text, end);
        if (pos >= text.size ()) {
            return false;
        }
        if (text[pos] == ',') {
            pos = SkipWhitespace (text, pos + 1);
        } else if (text[pos] == '}') {
            objectEnd = pos;
        } else {
            return false;
        }
    }
    if (SkipWhitespace (text, objectEnd + 1) != text.size ()) {
        return false;
    }

    if (valueStart != std::string::npos) {
        result = text.substr (0, valueStart) + valueJson + text.substr (valueEnd);
        return true;
    }
    if (firstMember == std::string::npos) {
        result = text.substr (0, afterBrace) + "\n    " + member + "\n" + text.substr (objectEnd);
        return true;
    }
    const std::string space = text.substr (afterBrace, firstMember - afterBrace);
    const size_t lastNewline = space.rfind ('\n');
    if (lastNewline == std::string::npos) {
        result = text.substr (0, firstMember) + member + ", " + text.substr (firstMember);
    } else {
        result = text.substr (0, afterBrace) + "\n" + space.substr (lastNewline + 1) + member + "," + text.substr (afterBrace);
    }
    return true;
}

}

bool SetTopLevelJsonString (const std::string& text, const std::string& key, const std::string& value, std::string& result)
{
    return SetTopLevelJsonMember (text, key, JsonString (value), result);
}

bool SetTopLevelJsonBool (const std::string& text, const std::string& key, bool value, std::string& result)
{
    return SetTopLevelJsonMember (text, key, value ? "true" : "false", result);
}
