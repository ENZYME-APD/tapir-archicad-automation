#include "RecorderCommands.hpp"
#include "Recorder.hpp"

static const char* RecordingStatusResponseSchema = R"({
        "$ref": "#/RecordingStatus"
    })";

static GS::ObjectState CreateRecordingStatus ()
{
    GS::ObjectState status;
    status.Add ("isRecording", Recorder::IsRecording ());
    status.Add ("commandCount", Recorder::CommandCount ());
    status.Add ("recordedBytes", Recorder::RecordedBytes ());
    status.Add ("truncated", Recorder::IsTruncated ());
    return status;
}

StartRecordingCommand::StartRecordingCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String StartRecordingCommand::GetName () const
{
    return "StartRecording";
}

GS::Optional<GS::UniString> StartRecordingCommand::GetRawResponseSchema () const
{
    return GS::UniString (RecordingStatusResponseSchema);
}

GS::ObjectState StartRecordingCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    Recorder::Start ();
    return CreateRecordingStatus ();
}

StopRecordingCommand::StopRecordingCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String StopRecordingCommand::GetName () const
{
    return "StopRecording";
}

GS::Optional<GS::UniString> StopRecordingCommand::GetRawResponseSchema () const
{
    return GS::UniString (RecordingStatusResponseSchema);
}

GS::ObjectState StopRecordingCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    Recorder::Stop ();
    return CreateRecordingStatus ();
}

GetRecordingStatusCommand::GetRecordingStatusCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetRecordingStatusCommand::GetName () const
{
    return "GetRecordingStatus";
}

GS::Optional<GS::UniString> GetRecordingStatusCommand::GetRawResponseSchema () const
{
    return GS::UniString (RecordingStatusResponseSchema);
}

GS::ObjectState GetRecordingStatusCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    return CreateRecordingStatus ();
}

RecordArchicadCommandCommand::RecordArchicadCommandCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String RecordArchicadCommandCommand::GetName () const
{
    return "RecordArchicadCommand";
}

GS::Optional<GS::UniString> RecordArchicadCommandCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "commands": {
                "type": "array",
                "description": "The official commands the caller sent to Archicad, in the order it sent them, each with its parameters and Archicad's answer. API. before a name may be left out. API.ExecuteAddOnCommand is never recorded from here: the Tapir command it runs was recorded when it ran.",
                "items": {
                    "$ref": "#/RecordedCommand"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "commands"
        ]
    })";
}

GS::Optional<GS::UniString> RecordArchicadCommandCommand::GetRawResponseSchema () const
{
    return GS::UniString (RecordingStatusResponseSchema);
}

GS::ObjectState RecordArchicadCommandCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> commands;
    parameters.Get ("commands", commands);

    for (const GS::ObjectState& item : commands) {
        GS::UniString name;
        if (!item.Get ("command", name) || name.IsEmpty ()) {
            continue;
        }
        GS::ObjectState commandParameters;
        item.Get ("parameters", commandParameters);
        bool succeeded = true;
        item.Get ("succeeded", succeeded);
        bool resultOmitted = false;
        item.Get ("resultOmitted", resultOmitted);
        GS::ObjectState answer;
        item.Get (succeeded ? "result" : "error", answer);
        if (!succeeded && !(answer.Contains ("code") && answer.Contains ("message"))) {
            answer = GS::ObjectState ();
            answer.Add ("code", (Int32) APIERR_GENERAL);
            answer.Add ("message", GS::UniString ("The command failed; its caller gave no error."));
        }
        Recorder::AddArchicadCommand (name, commandParameters, succeeded, answer, resultOmitted);
    }

    return CreateRecordingStatus ();
}

GetRecordedCommandsCommand::GetRecordedCommandsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetRecordedCommandsCommand::GetName () const
{
    return "GetRecordedCommands";
}

GS::Optional<GS::UniString> GetRecordedCommandsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "isRecording": {
                "type": "boolean",
                "description": "True while the recorder still records: the list then holds the commands recorded so far."
            },
            "truncated": {
                "type": "boolean",
                "description": "True when the recording reached a limit, 10000 commands or 64 MB, and left out the later commands."
            },
            "commands": {
                "type": "array",
                "description": "The commands of the current recording, or of the last one when none runs, in the order Archicad was sent them.",
                "items": {
                    "$ref": "#/RecordedCommand"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "isRecording",
            "truncated",
            "commands"
        ]
    })";
}

GS::ObjectState GetRecordedCommandsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    response.Add ("isRecording", Recorder::IsRecording ());
    response.Add ("truncated", Recorder::IsTruncated ());
    const auto& commands = response.AddList<GS::ObjectState> ("commands");
    for (const Recorder::Command& command : Recorder::Commands ()) {
        GS::ObjectState item;
        item.Add ("command", command.command);
        item.Add ("parameters", Recorder::ToObjectState (command.parameters));
        item.Add ("succeeded", command.succeeded);
        if (!command.succeeded) {
            item.Add ("error", Recorder::ToObjectState (command.answer));
        } else if (command.resultOmitted) {
            item.Add ("resultOmitted", true);
        } else {
            item.Add ("result", Recorder::ToObjectState (command.answer));
        }
        commands (item);
    }
    return response;
}
