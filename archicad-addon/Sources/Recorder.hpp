#pragma once

#include "APIEnvir.h"
#include "ACAPinc.h"
#include "ObjectState.hpp"
#include "RecordingBudget.hpp"

#include <functional>
#include <vector>

// The palette's recorder: while it records, it keeps every command Archicad was sent, so that a script can be
// written from them (builtin-scripts/SaveRecordingAsScript.py). The Tapir commands are recorded here, in
// ArchicadSchemaCommand::Execute, which every one of them passes. Archicad tells an add-on nothing of the official
// commands (API.*) others send it, so those are recorded only when the program that sent one reports it with
// RecordArchicadCommand: aclib and the Tapir Grasshopper plugin do.
//
// The commands are kept as JSON text, which takes less memory than ObjectStates and tells how much it takes, within
// the limits of RecordingBudget.hpp.
//
// Everything here runs on Archicad's main thread: the commands are scheduled there
// (ScheduleForExecutionOnMainThread), and so are the palette's events.
namespace Recorder {

// One recorded command. command is a Tapir command's name, or an official command's with "API." before it.
struct Command
{
    GS::UniString command;
    GS::UniString parameters;       // JSON object
    bool          succeeded = true;
    GS::UniString answer;           // JSON: the result of a command that succeeded, the error ({code, message}) of one
                                    // that failed; empty when the result was left out
    bool          resultOmitted = false;   // the result was larger than MaxAnswerBytes
};

// Starts a new recording; what the last one recorded is forgotten.
void Start ();
// Stops recording; what it recorded is kept until the next Start.
void Stop ();
bool IsRecording ();
UInt32 CommandCount ();
// The memory the recording's text takes, in bytes.
UInt32 RecordedBytes ();
bool IsTruncated ();

// A Tapir command, as it was sent and answered. Does nothing when not recording, and for the recorder's own
// commands.
void AddTapirCommand (const GS::String& name, const GS::ObjectState& parameters, const GS::ObjectState& response);
// An official command a program reports (RecordArchicadCommand), with its result or, when it failed, its error;
// resultOmitted when the program left out a result larger than MaxAnswerBytes itself. False when it was not recorded:
// not recording, the recording is full, or it is API.ExecuteAddOnCommand, whose Tapir command was recorded when it ran.
bool AddArchicadCommand (const GS::UniString& name, const GS::ObjectState& parameters, bool succeeded, const GS::ObjectState& answer,
                         bool resultOmitted = false);

const std::vector<Command>& Commands ();

// The ObjectState of JSON text a Command keeps; an empty one when the text cannot be read.
GS::ObjectState ToObjectState (const GS::UniString& json);

// Called after Start and Stop, so the palette's Record button shows the state also when a script or a program
// started or stopped the recording.
void SetStateChangedCallback (const std::function<void ()>& callback);

}
