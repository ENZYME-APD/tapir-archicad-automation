#pragma once

#include <cstddef>

// The limits of the palette's recorder (Recorder.hpp), which keeps each recorded command as JSON text. Standard C++
// with no Archicad header, so tools/tests/test_recording_budget.py compiles and tests it on any machine.
namespace Recorder {

// At most this many commands are kept.
constexpr size_t MaxCommands = 10000;
// The recording takes at most this much memory: the text of its commands, parameters and answers.
constexpr size_t MaxRecordingBytes = 64u * 1024u * 1024u;
// An answer larger than this is not kept (the command is, without it): a script uses an answer only for the GUIDs,
// points and names a later command takes from it, and a read of every element's details can take hundreds of MB.
constexpr size_t MaxAnswerBytes = 4u * 1024u * 1024u;

enum class Admission {
    Keep,                // keep the command with its answer
    KeepWithoutAnswer,   // keep the command, leave out its answer (larger than MaxAnswerBytes)
    Refuse               // the recording is full: it is truncated, and no later command is kept
};

// Counts what a recording holds and decides whether the next command fits.
class RecordingBudget
{
public:
    void Reset ();

    // commandBytes: the command's name and parameters; answerBytes: its answer (result or error).
    Admission Admit (size_t commandBytes, size_t answerBytes);

    size_t Count () const       { return count; }
    size_t Bytes () const       { return bytes; }
    bool   IsTruncated () const { return truncated; }

private:
    size_t count = 0;
    size_t bytes = 0;
    bool   truncated = false;
};

}
