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
        Recorder::Command command;
        if (!item.Get ("command", command.command) || command.command.IsEmpty ()) {
            continue;
        }
        item.Get ("parameters", command.parameters);
        item.Get ("succeeded", command.succeeded);
        item.Get ("result", command.result);
        item.Get ("error", command.error);
        if (!command.succeeded && !(command.error.Contains ("code") && command.error.Contains ("message"))) {
            command.error = GS::ObjectState ();
            command.error.Add ("code", (Int32) APIERR_GENERAL);
            command.error.Add ("message", GS::UniString ("The command failed; its caller gave no error."));
        }
        Recorder::AddArchicadCommand (command);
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
                "description": "True when the recording reached its limit of 10000 commands and left out the later ones."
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
        item.Add ("parameters", command.parameters);
        item.Add ("succeeded", command.succeeded);
        if (command.succeeded) {
            item.Add ("result", command.result);
        } else {
            item.Add ("error", command.error);
        }
        commands (item);
    }
    return response;
}
