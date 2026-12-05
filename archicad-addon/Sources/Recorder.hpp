#pragma once

#include "APIEnvir.h"
#include "ACAPinc.h"
#include "ObjectState.hpp"

#include <functional>
#include <vector>

// The palette's recorder: while it records, it keeps every command Archicad was sent, so that a script can be
// written from them (builtin-scripts/SaveRecordingAsScript.py). The Tapir commands are recorded here, in
// ArchicadSchemaCommand::Execute, which every one of them passes. Archicad tells an add-on nothing of the official
// commands (API.*) others send it, so those are recorded only when the program that sent one reports it with
// RecordArchicadCommand: aclib and the Tapir Grasshopper plugin do.
//
// Everything here runs on Archicad's main thread: the commands are scheduled there
// (ScheduleForExecutionOnMainThread), and so are the palette's events.
namespace Recorder {

// One recorded command. command is a Tapir command's name, or an official command's with "API." before it.
// result is the answer of a command that succeeded, error ({code, message}) that of one that failed.
struct Command
{
    GS::UniString   command;
    GS::ObjectState parameters;
    bool            succeeded = true;
    GS::ObjectState result;
    GS::ObjectState error;
};

// At most this many commands are kept; later ones are left out and the recording is marked truncated.
constexpr UInt32 MaxCommands = 10000;

// Starts a new recording; what the last one recorded is forgotten.
void Start ();
// Stops recording; what it recorded is kept until the next Start.
void Stop ();
bool IsRecording ();
UInt32 CommandCount ();
bool IsTruncated ();

// A Tapir command, as it was sent and answered. Does nothing when not recording, and for the recorder's own
// commands.
void AddTapirCommand (const GS::String& name, const GS::ObjectState& parameters, const GS::ObjectState& response);
// An official command a program reports (RecordArchicadCommand). False when it was not recorded: not recording,
// the recording is full, or it is API.ExecuteAddOnCommand, whose Tapir command was recorded when it ran.
bool AddArchicadCommand (const Command& command);

const std::vector<Command>& Commands ();

// Called after Start and Stop, so the palette's Record button shows the state also when a script or a program
// started or stopped the recording.
void SetStateChangedCallback (const std::function<void ()>& callback);

}
