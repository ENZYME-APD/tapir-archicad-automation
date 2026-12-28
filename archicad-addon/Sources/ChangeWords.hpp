#pragma once

// Standard C++ only, no Archicad header: tools/tests/test_change_words.py compiles this file on its own.
//
// How the Tapir Palette says what was done (ModelActivity.hpp), after the command, for a person: "Made 12 walls,
// changed 3 slabs". What a command is doing while it runs is CommandPhrase's.

#include <map>
#include <string>
#include <vector>

// Elements by type, as GetElementTypeNonLocalizedName names it ("CurtainWall"), and how many.
using ElementCounts = std::map<std::string, size_t>;

// "1 wall", "12 curtain walls", "12 walls, 3 slabs and 1 door", the most first; of more than three types
// "12 walls, 3 slabs and 8 other elements".
std::string CountedElements (const ElementCounts& counts);

// "Made 12 walls, changed 3 slabs, deleted 1 door"; empty when nothing was done.
std::string ChangesSentence (const ElementCounts& made, const ElementCounts& changed, const ElementCounts& deleted);

// Whether the elements a command answers with are new ones (Create..., Copy..., Split...), not ones it looked up.
bool CommandMakesElements (const std::string& commandName);

// What a command that changes no elements did, "Created layers", from its CommandPhrase. Empty for one that only
// moves the view, the selection or a dialog, or waits for the user: nothing worth telling afterwards.
std::string DoneWords (const std::string& commandName);

// What a command that only reads looked at, "element details"; empty when it says nothing to a person.
std::string ReadWords (const std::string& commandName);

// "Read elements, layers and 3 more".
std::string ReadSentence (const std::vector<std::string>& things);
