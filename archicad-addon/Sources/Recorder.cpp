#include "Recorder.hpp"

namespace Recorder {

static bool                  recording = false;
static bool                  truncated = false;
static std::vector<Command>  commands;
static std::function<void ()> stateChanged;

// The recorder's own commands are never recorded: a script written from a recording has no use for them.
static bool IsRecorderCommand (const GS::UniString& name)
{
    return name == "StartRecording" || name == "StopRecording" || name == "GetRecordingStatus" ||
        name == "RecordArchicadCommand" || name == "GetRecordedCommands";
}

static void NotifyStateChanged ()
{
    if (stateChanged) {
        stateChanged ();
    }
}

static bool HasRoom ()
{
    if (commands.size () >= MaxCommands) {
        truncated = true;
        return false;
    }
    return true;
}

void Start ()
{
    commands.clear ();
    truncated = false;
    recording = true;
    NotifyStateChanged ();
}

void Stop ()
{
    recording = false;
    NotifyStateChanged ();
}

bool IsRecording ()
{
    return recording;
}

UInt32 CommandCount ()
{
    return (UInt32) commands.size ();
}

bool IsTruncated ()
{
    return truncated;
}

void AddTapirCommand (const GS::String& name, const GS::ObjectState& parameters, const GS::ObjectState& response)
{
    if (!recording) {
        return;
    }
    const GS::UniString commandName (name.ToCStr ());
    if (IsRecorderCommand (commandName) || !HasRoom ()) {
        return;
    }

    Command command;
    command.command = commandName;
    command.parameters = parameters;
    // A command that fails answers {"error": {code, message}} as its whole response (CreateErrorResponse).
    const GS::ObjectState* error = response.Get ("error");
    if (error != nullptr && response.GetFieldCount () == 1) {
        command.succeeded = false;
        command.error = *error;
    } else {
        command.result = response;
    }
    commands.push_back (std::move (command));
}

bool AddArchicadCommand (const Command& command)
{
    if (!recording || !HasRoom ()) {
        return false;
    }

    Command recorded = command;
    if (!recorded.command.BeginsWith ("API.")) {
        recorded.command = GS::UniString ("API.") + recorded.command;
    }
    if (recorded.command == "API.ExecuteAddOnCommand") {
        return false;
    }
    commands.push_back (std::move (recorded));
    return true;
}

const std::vector<Command>& Commands ()
{
    return commands;
}

void SetStateChangedCallback (const std::function<void ()>& callback)
{
    stateChanged = callback;
}

}
