#include "SchemaCompaction.hpp"

#include <cstring>

namespace {

class SchemaCompactor
{
public:
    explicit SchemaCompactor (const std::string& text) :
        mText (text),
        mPos (0)
    {
    }

    bool Run (std::string& out)
    {
        std::string result;
        result.reserve (mText.size () / 2);
        if (!Value (result, Context::Schema, 0)) {
            return false;
        }
        SkipWhitespace ();
        if (mPos != mText.size ()) {
            return false;
        }
        out.swap (result);
        return true;
    }

private:
    // Schema: an object here is a schema, or a map of names to schemas ("properties", the definitions); the
    // annotations are left out. Data: the value of "const", "enum", "default" or "examples", copied as it is.
    enum class Context { Schema, Data };

    static constexpr int MaxDepth = 512;

    static bool IsWhitespace (char c)
    {
        // The resource file of the common definitions may end with a 0 byte.
        return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\0';
    }

    void SkipWhitespace ()
    {
        while (mPos < mText.size () && IsWhitespace (mText[mPos])) {
            ++mPos;
        }
    }

    char Peek ()
    {
        SkipWhitespace ();
        return mPos < mText.size () ? mText[mPos] : '\0';
    }

    bool Consume (char expected)
    {
        if (Peek () != expected) {
            return false;
        }
        ++mPos;
        return true;
    }

    // A string, with its quotes and escapes as they are. content: the characters between the quotes.
    bool String (std::string& raw, std::string& content)
    {
        if (Peek () != '"') {
            return false;
        }
        const size_t start = mPos++;
        while (mPos < mText.size ()) {
            const char c = mText[mPos++];
            if (c == '"') {
                raw.assign (mText, start, mPos - start);
                content.assign (mText, start + 1, mPos - start - 2);
                return true;
            }
            if (c == '\\') {
                if (mPos >= mText.size ()) {
                    return false;
                }
                ++mPos;
            }
        }
        return false;
    }

    bool Literal (std::string& out)
    {
        SkipWhitespace ();
        const size_t start = mPos;
        while (mPos < mText.size ()) {
            const char c = mText[mPos];
            if (IsWhitespace (c) || std::strchr (",:{}[]\"", c) != nullptr) {
                break;
            }
            ++mPos;
        }
        if (mPos == start) {
            return false;
        }
        out.append (mText, start, mPos - start);
        return true;
    }

    // Reads a value and drops it.
    bool Skip (int depth)
    {
        std::string ignored;
        return Value (ignored, Context::Data, depth);
    }

    bool Value (std::string& out, Context context, int depth)
    {
        if (depth > MaxDepth) {
            return false;
        }
        switch (Peek ()) {
            case '{':
                return Object (out, context, depth);
            case '[':
                return Array (out, context, depth);
            case '"': {
                std::string raw;
                std::string content;
                if (!String (raw, content)) {
                    return false;
                }
                out += raw;
                return true;
            }
            default:
                return Literal (out);
        }
    }

    bool Array (std::string& out, Context context, int depth)
    {
        if (!Consume ('[')) {
            return false;
        }
        out += '[';
        if (Consume (']')) {
            out += ']';
            return true;
        }
        bool isFirst = true;
        do {
            if (!isFirst) {
                out += ',';
            }
            isFirst = false;
            if (!Value (out, context, depth + 1)) {
                return false;
            }
        } while (Consume (','));
        if (!Consume (']')) {
            return false;
        }
        out += ']';
        return true;
    }

    static bool IsAnnotation (const std::string& key, char valueStart)
    {
        if (key == "description" || key == "title" || key == "$comment") {
            return valueStart == '"';
        }
        if (key == "examples") {
            return valueStart == '[';
        }
        return false;
    }

    static bool IsDataKeyword (const std::string& key)
    {
        return key == "const" || key == "enum" || key == "default" || key == "examples";
    }

    bool Object (std::string& out, Context context, int depth)
    {
        if (!Consume ('{')) {
            return false;
        }
        out += '{';
        if (Consume ('}')) {
            out += '}';
            return true;
        }
        bool isFirst = true;
        do {
            std::string rawKey;
            std::string key;
            if (!String (rawKey, key) || !Consume (':')) {
                return false;
            }
            // A key with an escape is no keyword this looks for, and is kept as it is.
            const char valueStart = Peek ();
            if (context == Context::Schema && IsAnnotation (key, valueStart)) {
                if (!Skip (depth + 1)) {
                    return false;
                }
                continue;
            }
            if (!isFirst) {
                out += ',';
            }
            isFirst = false;
            out += rawKey;
            out += ':';
            if (context == Context::Schema && key == "$ref" && valueStart == '"') {
                std::string rawTarget;
                std::string target;
                if (!String (rawTarget, target)) {
                    return false;
                }
                if (target.compare (0, 2, "#/") == 0 && target.compare (0, 14, "#/definitions/") != 0) {
                    rawTarget.insert (3, "definitions/");
                }
                out += rawTarget;
                continue;
            }
            const Context valueContext = (context == Context::Data || IsDataKeyword (key)) ? Context::Data : Context::Schema;
            if (!Value (out, valueContext, depth + 1)) {
                return false;
            }
        } while (Consume (','));
        if (!Consume ('}')) {
            return false;
        }
        out += '}';
        return true;
    }

    const std::string& mText;
    size_t             mPos;
};

}

bool CompactSchemaForArchicad (const std::string& text, std::string& out)
{
    return SchemaCompactor (text).Run (out);
}
