#include "Recorder.hpp"
#include "ObjectStateJSONConversion.hpp"

namespace Recorder {

static bool                   recording = false;
static RecordingBudget        budget;
static std::vector<Command>   commands;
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

static GS::UniString ToJSON (const GS::ObjectState& objectState)
{
    GS::UniString json;
    if (JSON::CreateFromObjectState (objectState, json) != NoError) {
        return GS::UniString ("{}");
    }
    return json;
}

// A UniString holds UTF-16: two bytes a character.
static size_t BytesOf (const GS::UniString& text)
{
    return (size_t) text.GetLength () * 2;
}

static void Add (Command&& command)
{
    const size_t commandBytes = BytesOf (command.command) + BytesOf (command.parameters);
    // A failed command's error is small and always kept with it; only a result may be left out.
    const Admission admission = command.succeeded ?
        budget.Admit (commandBytes, BytesOf (command.answer)) :
        budget.Admit (commandBytes + BytesOf (command.answer), 0);
    if (admission == Admission::Refuse) {
        return;
    }
    if (admission == Admission::KeepWithoutAnswer) {
        command.answer = GS::UniString ();
        command.resultOmitted = true;
    }
    commands.push_back (std::move (command));
}

void Start ()
{
    commands.clear ();
    budget.Reset ();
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

UInt32 RecordedBytes ()
{
    return (UInt32) budget.Bytes ();
}

bool IsTruncated ()
{
    return budget.IsTruncated ();
}

void AddTapirCommand (const GS::String& name, const GS::ObjectState& parameters, const GS::ObjectState& response)
{
    if (!recording) {
        return;
    }
    const GS::UniString commandName (name.ToCStr ());
    if (IsRecorderCommand (commandName) || budget.IsTruncated ()) {
        return;
    }

    Command command;
    command.command = commandName;
    command.parameters = ToJSON (parameters);
    // A command that fails answers {"error": {code, message}} as its whole response (CreateErrorResponse).
    const GS::ObjectState* error = response.Get ("error");
    if (error != nullptr && response.GetFieldCount () == 1) {
        command.succeeded = false;
        command.answer = ToJSON (*error);
    } else {
        command.answer = ToJSON (response);
    }
    Add (std::move (command));
}

bool AddArchicadCommand (const GS::UniString& name, const GS::ObjectState& parameters, bool succeeded, const GS::ObjectState& answer,
                         bool resultOmitted)
{
    if (!recording || budget.IsTruncated ()) {
        return false;
    }

    Command command;
    command.command = name.BeginsWith ("API.") ? name : GS::UniString ("API.") + name;
    if (command.command == "API.ExecuteAddOnCommand") {
        return false;
    }
    command.parameters = ToJSON (parameters);
    command.succeeded = succeeded;
    if (succeeded && resultOmitted) {
        command.resultOmitted = true;
    } else {
        command.answer = ToJSON (answer);
    }

    const size_t countBefore = commands.size ();
    Add (std::move (command));
    return commands.size () > countBefore;
}

const std::vector<Command>& Commands ()
{
    return commands;
}

GS::ObjectState ToObjectState (const GS::UniString& json)
{
    GS::ObjectState objectState;
    if (!json.IsEmpty ()) {
        JSON::ConvertToObjectState (json, objectState);
    }
    return objectState;
}

void SetStateChangedCallback (const std::function<void ()>& callback)
{
    stateChanged = callback;
}

}
