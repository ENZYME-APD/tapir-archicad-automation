#pragma once

// Standard C++ only, no Archicad header: tools/tests/test_command_phrase.py compiles this file on its own.
//
// What the Tapir Palette says while Archicad works through Tapir (TapirPaletteProgress.cpp), for a person who looks
// up for a second while an AI assistant or a script sends commands: which words, and for how long.

#include <chrono>
#include <map>
#include <string>

// What a command does, in plain words without its final ellipsis, made from its name so that a new command has its
// words too: CreateWalls is "Creating walls", GetLayerCombinations "Reading layer combinations". UTF-8.
std::string CommandPhrase (const std::string& commandName);

// Whether the command changes something (Create..., Set..., any verb not known to only read).
bool CommandChangesSomething (const std::string& commandName);

// Which command the palette names. An AI assistant sends many commands a second, most of them done in milliseconds,
// and a text for each cannot be read: a text stays for HoldTime, and what runs meanwhile waits for its turn, the
// latest change before any reading. A command that likely takes long is named at once, as nothing can be painted
// while it keeps Archicad's main thread: one that took long the last time, or one that changes something and never
// ran yet.
class CommandTextPacer
{
public:
    using TimePoint = std::chrono::steady_clock::time_point;

    static constexpr std::chrono::milliseconds HoldTime { 1500 };
    static constexpr std::chrono::milliseconds LongCommand { 500 };
    static constexpr std::chrono::milliseconds BusyCommand { 3000 };

    // Each returns whether the shown text changed.
    bool Begin (const std::string& commandName, TimePoint now);
    bool End (TimePoint now);
    // The running command reports a step, or the palette's timer ticks.
    bool Tick (TimePoint now);

    // The palette shows nothing any more: the next command is named at once.
    void Reset ();

    // How long the running command took the last time, when that was BusyCommand or more; else zero. Archicad paints
    // nothing meanwhile, so the palette's ring would stand still as if Archicad had stopped: it says this instead.
    std::chrono::milliseconds BusyFor () const;

    bool               IsWaiting () const { return !waiting.name.empty (); }   // a text still waits for its turn
    const std::string& ShownName () const { return shown.name; }
    const std::string& ShownPhrase () const { return shown.phrase; }

private:
    struct Entry {
        std::string name;
        std::string phrase;
        bool        changes = false;
    };

    bool Show (const Entry& entry, TimePoint now);
    bool MayReplace (TimePoint now) const;

    Entry     shown;
    Entry     running;   // between Begin and End
    Entry     waiting;
    TimePoint shownSince;
    TimePoint began;
    std::map<std::string, std::chrono::milliseconds> took;   // by command name, the last time it ran
};
