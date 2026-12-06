#include "BatchCommands.hpp"
#include "DeveloperTools.hpp"
#include "MigrationHelper.hpp"
#include "SchemaDefinitions.hpp"

#include "ObjectStateJSONConversion.hpp"
#include "JSON/SchemaDocument.hpp"
#include "JSON/JDOMParser.hpp"

#include <exception>
#include <vector>

namespace {

// The commands a batch may run (#1820): each opens its undo step through CallUndoableCommand (or
// none at all), so inside the batch's one undo step it runs its body directly instead of being
// refused by Archicad. Left out on purpose: commands that read their result back after their undo
// step has ended (ModifyRailings, ModifyBeams, ModifyColumns), commands that open several undo
// steps (the Recreate* commands, CreateRailings) or none may (the complete operations), and commands
// that change the tool defaults on purpose, which are outside the undo transaction.
// defaultsType is the element type whose tool defaults the command may change while it runs (a
// favoriteName is applied through them): the batch puts them back when it fails.
// Keep the names in the same order as the enum of the input schema.
struct BatchableCommand
{
    const char*    name;
    API_ElemTypeID defaultsType;
};

const BatchableCommand BatchableCommands[] = {
    { "CreateArcs",                     API_ArcID },
    { "CreateBeams",                    API_BeamID },
    { "CreateCircles",                  API_CircleID },
    { "CreateClassificationItems",      API_ZombieElemID },
    { "CreateClassificationSystems",    API_ZombieElemID },
    { "CreateColumns",                  API_ColumnID },
    { "CreateHatches",                  API_HatchID },
    { "CreateHotspots",                 API_HotspotID },
    { "CreateLamps",                    API_LampID },
    { "CreateLayers",                   API_ZombieElemID },
    { "CreateLineElements",             API_LineID },
    { "CreateMeshes",                   API_MeshID },
    { "CreateMorphs",                   API_MorphID },
    { "CreateObjects",                  API_ObjectID },
    { "CreatePolylines",                API_PolyLineID },
    { "CreatePropertyDefinitions",      API_ZombieElemID },
    { "CreatePropertyGroups",           API_ZombieElemID },
    { "CreateShells",                   API_ShellID },
    { "CreateSlabs",                    API_SlabID },
    { "CreateSplines",                  API_SplineID },
    { "CreateTexts",                    API_TextID },
    { "CreateWalls",                    API_WallID },
    { "CreateZones",                    API_ZoneID },
    { "DeleteClassificationItems",      API_ZombieElemID },
    { "DeleteClassificationSystems",    API_ZombieElemID },
    { "DeleteElements",                 API_ZombieElemID },
    { "DeletePropertyDefinitions",      API_ZombieElemID },
    { "DeletePropertyGroups",           API_ZombieElemID },
    { "ElevateElements",                API_ZombieElemID },
    { "MirrorElements",                 API_ZombieElemID },
    { "ModifyHatches",                  API_ZombieElemID },
    { "ModifyLamps",                    API_ZombieElemID },
    { "ModifyLayers",                   API_ZombieElemID },
    { "ModifyMeshes",                   API_ZombieElemID },
    { "ModifyMorphs",                   API_ZombieElemID },
    { "ModifyObjects",                  API_ZombieElemID },
    { "ModifyPolylines",                API_ZombieElemID },
    { "ModifyRoofs",                    API_ZombieElemID },
    { "ModifyShells",                   API_ZombieElemID },
    { "ModifySlabs",                    API_ZombieElemID },
    { "ModifyTexts",                    API_ZombieElemID },
    { "ModifyWalls",                    API_ZombieElemID },
    { "ModifyZones",                    API_ZombieElemID },
    { "MoveElements",                   API_ZombieElemID },
    { "RotateElements",                 API_ZombieElemID },
    { "SetClassificationsOfAttributes", API_ZombieElemID },
    { "SetClassificationsOfElements",   API_ZombieElemID },
    { "SetDetailsOfElements",           API_ZombieElemID },
    { "SetPropertyValuesOfAttributes",  API_ZombieElemID },
    { "SetPropertyValuesOfElements",    API_ZombieElemID },
    { "UpdateClassificationItems",      API_ZombieElemID },
    { "UpdateClassificationSystems",    API_ZombieElemID },
    { "UpdatePropertyDefinitions",      API_ZombieElemID },
    { "UpdatePropertyGroups",           API_ZombieElemID }
};

const BatchableCommand* FindBatchableCommand (const GS::UniString& name)
{
    for (const BatchableCommand& command : BatchableCommands) {
        if (name == command.name) {
            return &command;
        }
    }
    return nullptr;
}

// One item of the batch, checked before anything runs.
struct BatchItem
{
    GS::UniString          name;
    GS::ObjectState        parameters;
    const CommandBase*     command = nullptr;
    API_ElemTypeID         defaultsType = API_ZombieElemID;
};

// The tool defaults of one element type as they were before the batch (#1820): Archicad does not
// roll them back with the undo step, so a failed batch writes them back itself.
struct DefaultsSnapshot
{
    API_ElemTypeID  type = API_ZombieElemID;
    API_Element     element = {};
    API_ElementMemo memo = {};
    bool            read = false;
};

GS::UniString GetExceptionText (const GS::Exception& exception)
{
    return exception.GetMessage ().IsEmpty () ? GS::UniString (exception.GetName ()) : exception.GetMessage ();
}

// Archicad checks the parameters of a command against its input schema before it runs it, but not
// when a batch runs it: so the batch does the same check, with the schema and definitions Archicad
// gets for the command (ArchicadSchemaCommand). Returns the reason when they do not match. When the
// schema cannot be read, the item is refused too, so a command never gets parameters nobody checked.
GS::Optional<GS::UniString> CheckParametersAgainstSchema (const CommandBase& command, const GS::ObjectState& parameters)
{
    const GS::Optional<GS::UniString> schema = command.GetInputParametersSchema ();
    if (!schema.HasValue ()) {
        return {};
    }
    GS::UniString schemaText = ToArchicadSchema (schema.Get ());
    const GS::Optional<GS::UniString> definitions = command.GetSchemaDefinitions ();
    if (definitions.HasValue ()) {
        // Archicad resolves "#/definitions/<Name>" (ToArchicadSchema) from the root of the document,
        // so the definitions go into a root that requires the command's schema.
        schemaText = GS::UniString ("{\"definitions\":") + definitions.Get () + ",\"allOf\":[" + schemaText + "]}";
    }

    GS::UniString parametersText;
    if (JSON::CreateFromObjectState (parameters, parametersText) != NoError) {
        return GS::UniString ("its parameters could not be written as JSON, so they cannot be checked");
    }
    try {
        JSON::SchemaDocument schemaDocument (schemaText);
        JSON::JDOMStringParser parser;
        parser.Parse (parametersText, schemaDocument);
    } catch (const GS::Exception& exception) {
        return GS::UniString ("its parameters do not match its input schema: ") + GetExceptionText (exception);
    } catch (...) {
        return GS::UniString ("its parameters do not match its input schema");
    }
    return {};
}

// Whether a command's answer says that something it was asked failed: an "error" anywhere in it
// (the error response of the whole command, or an item of "elements" that was not created), or a
// "success": false (an execution result). message gets the first error message found.
bool FindFailure (const GS::ObjectState& response, GS::UniString& message)
{
    if (response.IsObject ("error")) {
        GS::ObjectState error;
        response.Get ("error", error);
        if (!error.Get ("message", message) || message.IsEmpty ()) {
            message = "the command answered an error";
        }
        return true;
    }
    bool success = true;
    if (response.Get ("success", success) && !success) {
        message = "the command answered success: false";
        return true;
    }
    bool found = false;
    response.EnumerateFields ([&] (const GS::String& key) {
        if (found) {
            return;
        }
        if (response.IsObject (key)) {
            GS::ObjectState child;
            if (response.Get (key, child) && FindFailure (child, message)) {
                found = true;
            }
        } else if (response.IsList (key)) {
            GS::Array<GS::ObjectState> items;
            if (!response.Get (key, items)) {
                return;
            }
            for (const GS::ObjectState& item : items) {
                if (FindFailure (item, message)) {
                    found = true;
                    return;
                }
            }
        }
    });
    return found;
}

GS::ObjectState CreateBatchFailure (Int32 commandIndex, const GS::UniString& commandName, const GS::UniString& reason)
{
    GS::ObjectState failure;
    failure.Add ("commandIndex", commandIndex);
    if (!commandName.IsEmpty ()) {
        failure.Add ("command", commandName);
    }
    failure.Add ("message", reason);
    return failure;
}

void AddResults (GS::ObjectState& response, const GS::Array<GS::ObjectState>& results)
{
    const auto& list = response.AddList<GS::ObjectState> ("results");
    for (const GS::ObjectState& result : results) {
        list (result);
    }
}

void SetElementType (API_Element& element, API_ElemTypeID type)
{
#ifdef ServerMainVers_2600
    element.header.type = type;
#else
    element.header.typeID = type;
#endif
}

}

ExecuteCommandsCommand::ExecuteCommandsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ExecuteCommandsCommand::GetName () const
{
    return "ExecuteCommands";
}

GS::Optional<GS::UniString> ExecuteCommandsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "commands": {
                "type": "array",
                "description": "The commands to run, in this order, in one undo step. The batch stops at the first one that fails, and Archicad then rolls back everything the batch did.",
                "items": {
                    "type": "object",
                    "properties": {
                        "command": {
                            "type": "string",
                            "description": "The name of the Tapir command. Only these commands can run in a batch for now; others are refused before anything runs.",
                            "enum": [
                                "CreateArcs",
                                "CreateBeams",
                                "CreateCircles",
                                "CreateClassificationItems",
                                "CreateClassificationSystems",
                                "CreateColumns",
                                "CreateHatches",
                                "CreateHotspots",
                                "CreateLamps",
                                "CreateLayers",
                                "CreateLineElements",
                                "CreateMeshes",
                                "CreateMorphs",
                                "CreateObjects",
                                "CreatePolylines",
                                "CreatePropertyDefinitions",
                                "CreatePropertyGroups",
                                "CreateShells",
                                "CreateSlabs",
                                "CreateSplines",
                                "CreateTexts",
                                "CreateWalls",
                                "CreateZones",
                                "DeleteClassificationItems",
                                "DeleteClassificationSystems",
                                "DeleteElements",
                                "DeletePropertyDefinitions",
                                "DeletePropertyGroups",
                                "ElevateElements",
                                "MirrorElements",
                                "ModifyHatches",
                                "ModifyLamps",
                                "ModifyLayers",
                                "ModifyMeshes",
                                "ModifyMorphs",
                                "ModifyObjects",
                                "ModifyPolylines",
                                "ModifyRoofs",
                                "ModifyShells",
                                "ModifySlabs",
                                "ModifyTexts",
                                "ModifyWalls",
                                "ModifyZones",
                                "MoveElements",
                                "RotateElements",
                                "SetClassificationsOfAttributes",
                                "SetClassificationsOfElements",
                                "SetDetailsOfElements",
                                "SetPropertyValuesOfAttributes",
                                "SetPropertyValuesOfElements",
                                "UpdateClassificationItems",
                                "UpdateClassificationSystems",
                                "UpdatePropertyDefinitions",
                                "UpdatePropertyGroups"
                            ]
                        },
                        "parameters": {
                            "type": "object",
                            "description": "The parameters of the command, as it takes them on its own. They are checked against the command's input schema before anything runs. A top-level databaseId is not accepted in a batch."
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "command"
                    ]
                },
                "minItems": 1
            },
            "undoName": {
                "type": "string",
                "description": "The name of the undo step in Archicad's Edit menu. Default: Execute Commands."
            },
            "dryRun": {
                "$ref": "#/DryRun",
                "description": "If true, the batch runs every command as a real run does, returns their answers, and then Archicad rolls back everything it did, as after a failed command, and puts the tool defaults back: the answers show what the batch would do, and the project is left unchanged, with no undo step. The elements and attributes the answers name no longer exist afterwards. Default is false."
            }
        },
        "additionalProperties": false,
        "required": [
            "commands"
        ]
    })";
}

GS::Optional<GS::UniString> ExecuteCommandsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "success": {
                "type": "boolean",
                "description": "True when every command ran without an error: their changes are kept, as one undo step (on a dry run: every command would succeed, and the changes were rolled back). False when the batch was refused before anything ran, or a command failed and Archicad rolled back everything the batch did."
            },
            "results": {
                "type": "array",
                "description": "One item per command that ran, in order, up to and including the one that failed. After a rollback the elements and attributes these answers name no longer exist.",
                "items": {
                    "type": "object",
                    "properties": {
                        "command": {
                            "type": "string",
                            "description": "The name of the command."
                        },
                        "response": {
                            "type": "object",
                            "description": "The command's answer, as it gives it on its own."
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "command",
                        "response"
                    ]
                }
            },
            "failure": {
                "type": "object",
                "description": "Only when success is false: which command failed or was refused, and why.",
                "properties": {
                    "commandIndex": {
                        "type": "integer",
                        "description": "The index of the command in commands, from 0."
                    },
                    "command": {
                        "type": "string",
                        "description": "The name of the command."
                    },
                    "message": {
                        "type": "string",
                        "description": "Why it failed."
                    }
                },
                "additionalProperties": false,
                "required": [
                    "commandIndex",
                    "message"
                ]
            },
            "rolledBack": {
                "type": "boolean",
                "description": "When success is false, or on a dry run: true when commands had run and Archicad rolled back everything they did (and the tool defaults were put back), false when nothing ran."
            },
            "dryRun": {
                "$ref": "#/DryRunFlag"
            }
        },
        "additionalProperties": false,
        "required": [
            "success",
            "results"
        ]
    })";
}

GS::ObjectState ExecuteCommandsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const
{
    GS::Array<GS::ObjectState> commandItems;
    parameters.Get ("commands", commandItems);
    GS::UniString undoName ("Execute Commands");
    parameters.Get ("undoName", undoName);
    // A dry run runs the batch as a real one and then rolls it back the way a failed command does (#1820 showed that an
    // error returned from the undo step discards all of it), so its answers are those of a real run.
    const bool dryRun = IsDryRun (parameters);

    GS::ObjectState response;
    GS::Array<GS::ObjectState> results;
    const auto refuse = [&] (Int32 index, const GS::UniString& name, const GS::UniString& reason) {
        response.Add ("success", false);
        AddResults (response, results);
        response.Add ("failure", CreateBatchFailure (index, name, reason));
        response.Add ("rolledBack", false);
        AddDryRunField (response, dryRun);
        return response;
    };

    // Every item is checked before the undo step opens, so a batch that cannot run changes nothing.
    std::vector<BatchItem> items;
    for (UIndex i = 0; i < commandItems.GetSize (); ++i) {
        const Int32 index = static_cast<Int32> (i);
        BatchItem item;
        commandItems[i].Get ("command", item.name);
        const BatchableCommand* batchable = FindBatchableCommand (item.name);
        if (batchable == nullptr) {
            return refuse (index, item.name, "'" + item.name + "' cannot run in a batch: it is not one of the commands ExecuteCommands accepts, so nothing was run.");
        }
        item.defaultsType = batchable->defaultsType;
        item.command = FindRegisteredCommand (item.name);
        if (item.command == nullptr) {
            return refuse (index, item.name, "The command '" + item.name + "' is not registered in this Archicad, so nothing was run.");
        }
        if (commandItems[i].Contains ("parameters") && !commandItems[i].Get ("parameters", item.parameters)) {
            return refuse (index, item.name, "parameters must be an object, so nothing was run.");
        }
        if (item.parameters.Contains ("databaseId")) {
            // Switching the current database and window inside the batch's undo step was never tried.
            return refuse (index, item.name, "databaseId is not accepted in a batch yet, so nothing was run. Run this command on its own, or open its database with ChangeWindow first.");
        }
        const GS::Optional<GS::UniString> schemaError = CheckParametersAgainstSchema (*item.command, item.parameters);
        if (schemaError.HasValue ()) {
            return refuse (index, item.name, "The parameters of '" + item.name + "' were refused, so nothing was run: " + schemaError.Get ());
        }
        items.push_back (item);
    }

    // The tool defaults are not part of the undo transaction (tested on the issue, #1820): a command
    // that applies a favoriteName changes them, and one that fails halfway may leave them changed. So
    // the defaults of every element type the commands may change are read now and written back when
    // the batch fails.
    std::vector<DefaultsSnapshot> snapshots;
    for (const BatchItem& item : items) {
        if (item.defaultsType == API_ZombieElemID) {
            continue;
        }
        bool known = false;
        for (const DefaultsSnapshot& snapshot : snapshots) {
            known = known || snapshot.type == item.defaultsType;
        }
        if (!known) {
            DefaultsSnapshot snapshot;
            snapshot.type = item.defaultsType;
            snapshots.push_back (snapshot);
        }
    }
    const GS::OnExit disposeSnapshots ([&] () {
        for (DefaultsSnapshot& snapshot : snapshots) {
            ACAPI_DisposeElemMemoHdls (&snapshot.memo);
        }
    });
    for (DefaultsSnapshot& snapshot : snapshots) {
        SetElementType (snapshot.element, snapshot.type);
        snapshot.read = ACAPI_Element_GetDefaults (&snapshot.element, &snapshot.memo) == NoError;
    }
    // After a rollback (a failed command or a dry run) the tool defaults are written back as they were.
    const auto restoreDefaults = [&] () {
        for (DefaultsSnapshot& snapshot : snapshots) {
            if (snapshot.read) {
                API_Element mask;
                ACAPI_ELEMENT_MASK_SETFULL (mask);
                ACAPI_Element_ChangeDefaults (&snapshot.element, &snapshot.memo, &mask);
            }
        }
    };

    bool bodyRan = false;
    bool commandFailed = false;
    bool allCommandsSucceeded = false;
    GS::ObjectState failure;
    const GSErrCode undoErr = ACAPI_CallUndoableCommand (undoName, [&] () -> GSErrCode {
        bodyRan = true;
        UndoableBatchScope batchScope;
        for (UIndex i = 0; i < items.size (); ++i) {
            const BatchItem& item = items[i];
            const Int32 index = static_cast<Int32> (i);
            GS::ObjectState commandResponse;
            GS::UniString reason;
            try {
                commandResponse = item.command->Execute (item.parameters, processControl);
            } catch (const GS::Exception& exception) {
                reason = "the command stopped with an exception: " + GetExceptionText (exception);
            } catch (const std::exception& exception) {
                reason = GS::UniString ("the command stopped with an exception: ") + exception.what ();
            } catch (...) {
                reason = "the command stopped with an exception";
            }
            if (reason.IsEmpty ()) {
                GS::ObjectState result;
                result.Add ("command", item.name);
                result.Add ("response", commandResponse);
                results.Push (result);
                if (!FindFailure (commandResponse, reason) && batchScope.BodyFailed ()) {
                    reason = "an undoable part of the command returned an error";
                }
            }
            if (!reason.IsEmpty ()) {
                commandFailed = true;
                failure = CreateBatchFailure (index, item.name, "'" + item.name + "' failed (" + reason + "), so Archicad rolled back everything the batch did.");
                // An error returned here makes Archicad discard the whole undo step.
                return APIERR_GENERAL;
            }
        }
        allCommandsSucceeded = true;
        // A dry run discards the whole undo step the same way, once every command has answered.
        return dryRun ? APIERR_GENERAL : NoError;
    });

    if (dryRun && bodyRan && allCommandsSucceeded) {
        restoreDefaults ();
        response.Add ("success", true);
        AddResults (response, results);
        response.Add ("rolledBack", true);
        AddDryRunField (response, true);
        return response;
    }

    const bool success = bodyRan && !commandFailed && undoErr == NoError;
    if (!success) {
        restoreDefaults ();
    }

    response.Add ("success", success);
    AddResults (response, results);
    if (success) {
        return response;
    }
    if (!bodyRan) {
        response.Add ("failure", CreateBatchFailure (0, GS::UniString (), "Archicad did not start the undo step of the batch, so nothing was run."));
        response.Add ("rolledBack", false);
        AddDryRunField (response, dryRun);
        return response;
    }
    if (!commandFailed) {
        failure = CreateBatchFailure (results.IsEmpty () ? 0 : static_cast<Int32> (results.GetSize ()) - 1, GS::UniString (),
            GS::UniString::Printf ("Archicad ended the undo step of the batch with error %d, so it rolled back everything the batch did.", static_cast<int> (undoErr)));
    }
    response.Add ("failure", failure);
    response.Add ("rolledBack", true);
    AddDryRunField (response, dryRun);
    return response;
}
