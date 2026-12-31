#include "ChangeWords.hpp"
#include "CommandPhrase.hpp"

#include <algorithm>
#include <cctype>
#include <utility>

namespace {

std::string FirstWord (const std::string& text)
{
    return text.substr (0, text.find (' '));
}

bool IsOneOf (const std::string& word, const std::vector<std::string>& words)
{
    for (const std::string& candidate : words) {
        if (word == candidate) {
            return true;
        }
    }
    return false;
}

bool EndsWith (const std::string& text, const std::string& end)
{
    return text.size () >= end.size () && text.compare (text.size () - end.size (), end.size (), end) == 0;
}

bool StartsWith (const std::string& text, const std::string& start)
{
    return text.compare (0, start.size (), start) == 0;
}

bool IsVowel (char c)
{
    return c == 'a' || c == 'e' || c == 'i' || c == 'o' || c == 'u';
}

// "CurtainWall" is "curtain wall", "PolyLine" "polyline", "MEPDuct" "MEP duct".
std::string ElementNoun (const std::string& type, size_t count)
{
    std::string noun;
    if (type == "PolyLine") {
        noun = "polyline";
    } else if (type == "Hatch") {
        noun = "fill";   // Archicad's own name for it
    } else if (type == "CutPlane") {
        noun = "section";
    } else if (type.empty () || type == "Unknown" || type == "Element" || type == "ExternalElement" || type == "External") {
        noun = "element";
    } else {
        for (size_t i = 0; i < type.size (); ++i) {
            const unsigned char c = static_cast<unsigned char> (type[i]);
            const bool isCapital = std::isupper (c) != 0;
            const bool nextIsSmall = i + 1 < type.size () && std::islower (static_cast<unsigned char> (type[i + 1])) != 0;
            const bool afterCapital = i > 0 && std::isupper (static_cast<unsigned char> (type[i - 1])) != 0;
            if (isCapital && i > 0 && (!afterCapital || nextIsSmall)) {
                noun += ' ';
            }
            // A short form (MEP) keeps its capitals.
            const bool inShortForm = isCapital && !nextIsSmall && (afterCapital || (i + 1 < type.size () && std::isupper (static_cast<unsigned char> (type[i + 1])) != 0));
            noun += inShortForm ? static_cast<char> (c) : static_cast<char> (std::tolower (c));
        }
    }
    if (count == 1) {
        return noun;
    }
    if (EndsWith (noun, "mesh") || EndsWith (noun, "x") || EndsWith (noun, "ss") || EndsWith (noun, "ch")) {
        return noun + "es";
    }
    if (noun.size () > 1 && noun.back () == 'y' && !IsVowel (noun[noun.size () - 2])) {
        return noun.substr (0, noun.size () - 1) + "ies";
    }
    return noun + "s";
}

// "Creating" is "Created", "Splitting" "Split"; empty for a word that is not something being done.
std::string PastOf (const std::string& doing)
{
    static const std::map<std::string, std::string> Irregular = {
        { "Breaking", "Broke" }, { "Finding", "Found" }, { "Making", "Made" }, { "Reading", "Read" },
        { "Rebuilding", "Rebuilt" }, { "Resetting", "Reset" }, { "Running", "Ran" }, { "Sending", "Sent" },
        { "Splitting", "Split" }, { "Taking", "Took" }, { "Transferring", "Transferred" }, { "Trimming", "Trimmed" },
    };
    const std::map<std::string, std::string>::const_iterator irregular = Irregular.find (doing);
    if (irregular != Irregular.end ()) {
        return irregular->second;
    }
    if (!EndsWith (doing, "ing") || doing.size () < 6) {
        return std::string ();
    }
    const std::string stem = doing.substr (0, doing.size () - 3);
    if (stem.back () == 'y' && !IsVowel (stem[stem.size () - 2])) {
        return stem.substr (0, stem.size () - 1) + "ied";
    }
    return stem + "ed";
}

void AddPart (std::string& sentence, const char* done, const ElementCounts& counts)
{
    if (counts.empty ()) {
        return;
    }
    std::string part = std::string (done) + " " + CountedElements (counts);
    if (sentence.empty ()) {
        part[0] = static_cast<char> (std::toupper (static_cast<unsigned char> (part[0])));
        sentence = part;
    } else {
        sentence += ", " + part;
    }
}

}

std::string CountedElements (const ElementCounts& counts)
{
    constexpr size_t Named = 3;
    // The most of them first.
    std::vector<std::pair<std::string, size_t>> types (counts.begin (), counts.end ());
    std::stable_sort (types.begin (), types.end (), [] (const std::pair<std::string, size_t>& a, const std::pair<std::string, size_t>& b) {
        return a.second > b.second;
    });
    if (types.size () > Named) {
        size_t others = 0;
        for (size_t i = Named - 1; i < types.size (); ++i) {
            others += types[i].second;
        }
        types.resize (Named - 1);
        types.emplace_back ("OtherElement", others);
    }
    std::string text;
    for (size_t i = 0; i < types.size (); ++i) {
        text += (i == 0 ? "" : i + 1 == types.size () ? " and " : ", ") + std::to_string (types[i].second) + " " + ElementNoun (types[i].first, types[i].second);
    }
    return text;
}

std::string ChangesSentence (const ElementCounts& made, const ElementCounts& changed, const ElementCounts& deleted)
{
    std::string sentence;
    AddPart (sentence, "made", made);
    AddPart (sentence, "changed", changed);
    AddPart (sentence, "deleted", deleted);
    return sentence;
}

bool CommandMakesElements (const std::string& commandName)
{
    static const std::vector<std::string> Starts = {
        "Create", "Copy", "RotateCopy", "Duplicate", "Place", "Recreate", "Split", "Mirror", "Import", "Insert", "Convert", "Generate",
    };
    for (const std::string& start : Starts) {
        if (StartsWith (commandName, start)) {
            return true;
        }
    }
    return false;
}

std::string DoneWords (const std::string& commandName)
{
    if (!CommandChangesSomething (commandName) || commandName == "ExecuteCommands" || commandName == "TestProgressRing") {
        return std::string ();   // a batch is told by the commands in it
    }
    const std::string phrase = CommandPhrase (commandName);
    const std::string doing = FirstWord (phrase);
    static const std::vector<std::string> NotWorthTelling = {
        "Clearing", "Finishing", "Highlighting", "Opening", "Redrawing", "Rotating", "Selecting", "Showing", "Switching", "Zooming",
    };
    if (IsOneOf (doing, NotWorthTelling) || EndsWith (commandName, "NotificationClient") || commandName == "SetDialogAutoClose") {
        return std::string ();
    }
    const std::string past = PastOf (doing);
    return past.empty () ? std::string () : past + phrase.substr (doing.size ());
}

std::string ReadWords (const std::string& commandName)
{
    if (CommandChangesSomething (commandName) || commandName == "GetAddOnVersion") {
        return std::string ();
    }
    const std::string phrase = CommandPhrase (commandName);
    const std::string doing = FirstWord (phrase);
    static const std::vector<std::string> Looking = { "Checking", "Finding", "Reading", "Searching" };
    if (!IsOneOf (doing, Looking) || phrase.size () <= doing.size () + 1) {
        return std::string ();
    }
    return phrase.substr (doing.size () + 1);
}

std::string ReadSentence (const std::vector<std::string>& things)
{
    constexpr size_t Named = 3;
    std::string sentence = "Read ";
    for (size_t i = 0; i < things.size () && i < Named; ++i) {
        const bool isLast = i + 1 == things.size ();
        sentence += (i == 0 ? "" : isLast ? " and " : ", ") + things[i];
    }
    if (things.size () > Named) {
        sentence += " and " + std::to_string (things.size () - Named) + " more";
    }
    return sentence;
}
