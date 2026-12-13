#include "BatchCommands.hpp"
#include "DeveloperTools.hpp"
#include "ExtendedElementCommands.hpp"
#include "MigrationHelper.hpp"
#include "SchemaDefinitions.hpp"

#include "ObjectStateJSONConversion.hpp"
#include "JSON/SchemaDocument.hpp"
#include "JSON/JDOMParser.hpp"
#include "JSON/JDOMWriter.hpp"
#include "JSON/Value.hpp"

#include <exception>
#include <string>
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
// droppedMessage marks the commands whose own check after their undo step cannot run inside the
// batch's: Archicad may remove a new associative dimension when the undo step that created it ends
// (#2505, #3922), so the batch runs that check (ReplaceDroppedElementsWithErrors, with the command's
// own message) once its own step has ended.
// Keep the names in the same order as the enum of the input schema.
struct BatchableCommand
{
    const char*    name;
    API_ElemTypeID defaultsType;
    const char*    droppedMessage = nullptr;
};

const BatchableCommand BatchableCommands[] = {
    { "CreateArcs",                     API_ArcID },
    { "CreateAssociativeDimensions",    API_DimensionID, AssociativeDimensionDroppedMessage },
    { "CreateAssociativeDimensionsOnSection", API_DimensionID, AssociativeDimensionOnSectionDroppedMessage },
    { "CreateBeams",                    API_BeamID },
    { "CreateCircles",                  API_CircleID },
    { "CreateClassificationItems",      API_ZombieElemID },
    { "CreateClassificationSystems",    API_ZombieElemID },
    { "CreateColumns",                  API_ColumnID },
    { "CreateDoors",                    API_DoorID },
    { "CreateDrawings",                 API_ZombieElemID },
    { "CreateElevations",               API_ZombieElemID },
    { "CreateHatches",                  API_HatchID },
    { "CreateHotspots",                 API_HotspotID },
    { "CreateLabels",                   API_LabelID },
    { "CreateLamps",                    API_LampID },
    { "CreateLayers",                   API_ZombieElemID },
    { "CreateLayout",                   API_ZombieElemID },
    { "CreateLevelDimensions",          API_LevelDimensionID },
    { "CreateLineElements",             API_LineID },
    { "CreateMeshes",                   API_MeshID },
    { "CreateMorphs",                   API_MorphID },
    { "CreateObjects",                  API_ObjectID },
    { "CreatePolylines",                API_PolyLineID },
    { "CreatePropertyDefinitions",      API_ZombieElemID },
    { "CreatePropertyGroups",           API_ZombieElemID },
    { "CreateSections",                 API_CutPlaneID },
    { "CreateShells",                   API_ShellID },
    { "CreateSlabs",                    API_SlabID },
    { "CreateSplines",                  API_SplineID },
    { "CreateTexts",                    API_TextID },
    { "CreateViewsInViewMap",           API_ZombieElemID },
    { "CreateWalls",                    API_WallID },
    { "CreateWindows",                  API_WindowID },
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
    // Whether the parameters hold a resultOf reference to the answer of an earlier command of the
    // batch: they are then completed and checked against the schema only when the item runs.
    bool                   hasResultReferences = false;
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

// A parameter value of a batch item may be {"resultOf": {"commandIndex": <n>, "path": "<path>"}}: it is
// replaced, before the item runs, by the value at path in the answer of the earlier command n of the same
// batch, so a door can be placed in the wall a command before it created, in the same undo step.
// path is written as the community checks write theirs: keys joined with dots and list items in brackets,
// e.g. "elements[0].elementId".
const char* const ResultReferenceKey = "resultOf";

bool IsResultReference (const JSON::ValueRef& value)
{
    if (value == nullptr || value->GetType () != JSON::Value::ObjectType) {
        return false;
    }
    const JSON::ObjectValueRef object = GS::DynamicCast<JSON::ObjectValue> (value);
    return object != nullptr && object->GetSize () == 1 && object->GetName (0) == ResultReferenceKey;
}

// The command index and the path of a reference; the reason when they are not given as the schema says.
GS::Optional<GS::UniString> ReadResultReference (const JSON::ValueRef& value, Int32& commandIndex, GS::UniString& path)
{
    const JSON::ObjectValueRef object = GS::DynamicCast<JSON::ObjectValue> (value);
    JSON::ObjectValueRef reference;
    if (object != nullptr && object->GetSize () == 1) {
        reference = GS::DynamicCast<JSON::ObjectValue> (object->Get (0));
    }
    if (reference == nullptr) {
        return GS::UniString ("resultOf must be an object with commandIndex and path");
    }
    try {
        reference->GetMandatoryMember ("commandIndex", commandIndex);
        reference->GetMandatoryMember ("path", path);
    } catch (...) {
        return GS::UniString ("resultOf needs an integer commandIndex and a string path");
    }
    if (path.IsEmpty ()) {
        return GS::UniString ("the path of resultOf is empty");
    }
    return {};
}

// Splits "elements[0].elementId" into its keys and list indices; false when it is not written that way.
struct PathStep
{
    std::string key;
    Int32       index = -1;
};

bool SplitPath (const GS::UniString& path, std::vector<PathStep>& steps)
{
    const std::string text (path.ToCStr (CC_UTF8).Get ());
    size_t i = 0;
    while (i < text.size ()) {
        if (text[i] == '[') {
            const size_t end = text.find (']', i);
            if (end == std::string::npos || end == i + 1) {
                return false;
            }
            Int32 index = 0;
            for (size_t j = i + 1; j < end; ++j) {
                if (text[j] < '0' || text[j] > '9' || index > 100000000) {
                    return false;
                }
                index = index * 10 + (text[j] - '0');
            }
            PathStep step;
            step.index = index;
            steps.push_back (step);
            i = end + 1;
            if (i < text.size () && text[i] == '.') {
                ++i;
                if (i == text.size ()) {
                    return false;
                }
            }
            continue;
        }
        const size_t end = text.find_first_of (".[", i);
        const size_t stop = end == std::string::npos ? text.size () : end;
        if (stop == i) {
            return false;
        }
        PathStep step;
        step.key = text.substr (i, stop - i);
        steps.push_back (step);
        i = stop;
        if (i < text.size () && text[i] == '.') {
            ++i;
            if (i == text.size ()) {
                return false;
            }
        }
    }
    return !steps.empty ();
}

// Every resultOf reference in value, checked before anything runs: it must name an earlier command of the
// batch and a path written as the checks write theirs. found tells whether there was any.
GS::Optional<GS::UniString> CheckResultReferences (const JSON::ValueRef& value, Int32 ownIndex, bool& found)
{
    if (value == nullptr) {
        return {};
    }
    if (IsResultReference (value)) {
        found = true;
        Int32 commandIndex = -1;
        GS::UniString path;
        const GS::Optional<GS::UniString> error = ReadResultReference (value, commandIndex, path);
        if (error.HasValue ()) {
            return error;
        }
        if (commandIndex < 0 || commandIndex >= ownIndex) {
            return GS::UniString::Printf ("resultOf names command %d, but only the commands before this one (0 to %d) have answered by then", static_cast<int> (commandIndex), static_cast<int> (ownIndex) - 1);
        }
        std::vector<PathStep> steps;
        if (!SplitPath (path, steps)) {
            return "the path of resultOf, '" + path + "', is not written as keys joined with dots and list items in brackets, e.g. elements[0].elementId";
        }
        return {};
    }
    if (value->GetType () == JSON::Value::ObjectType) {
        const JSON::ObjectValueRef object = GS::DynamicCast<JSON::ObjectValue> (value);
        for (UIndex i = 0; object != nullptr && i < object->GetSize (); ++i) {
            const GS::Optional<GS::UniString> error = CheckResultReferences (object->Get (i), ownIndex, found);
            if (error.HasValue ()) {
                return error;
            }
        }
    } else if (value->GetType () == JSON::Value::ArrayType) {
        const JSON::ArrayValueRef array = GS::DynamicCast<JSON::ArrayValue> (value);
        for (UIndex i = 0; array != nullptr && i < array->GetSize (); ++i) {
            const GS::Optional<GS::UniString> error = CheckResultReferences (array->Get (i), ownIndex, found);
            if (error.HasValue ()) {
                return error;
            }
        }
    }
    return {};
}

// The value at path in an answer; the reason when the answer has nothing there.
GS::Optional<GS::UniString> FindAtPath (const JSON::ValueRef& answer, const GS::UniString& path, JSON::ValueRef& found)
{
    std::vector<PathStep> steps;
    if (!SplitPath (path, steps)) {
        return "the path '" + path + "' is not written as keys joined with dots and list items in brackets";
    }
    JSON::ValueRef current = answer;
    for (const PathStep& step : steps) {
        if (current == nullptr) {
            break;
        }
        if (step.index >= 0) {
            JSON::ArrayValueRef array;
            if (current->GetType () == JSON::Value::ArrayType) {
                array = GS::DynamicCast<JSON::ArrayValue> (current);
            }
            if (array == nullptr || static_cast<UIndex> (step.index) >= array->GetSize ()) {
                return "the answer has no item [" + GS::UniString::Printf ("%d", static_cast<int> (step.index)) + "] on the path '" + path + "'";
            }
            current = array->Get (static_cast<UIndex> (step.index));
        } else {
            JSON::ObjectValueRef object;
            if (current->GetType () == JSON::Value::ObjectType) {
                object = GS::DynamicCast<JSON::ObjectValue> (current);
            }
            JSON::ValueRef member;
            if (object == nullptr || !object->GetOptionalMember (GS::UniString (step.key.c_str (), CC_UTF8), member) || member == nullptr) {
                return "the answer has no '" + GS::UniString (step.key.c_str (), CC_UTF8) + "' on the path '" + path + "'";
            }
            current = member;
        }
    }
    if (current == nullptr) {
        return "the answer has nothing at the path '" + path + "'";
    }
    found = current;
    return {};
}

// Replaces every resultOf reference in value by the value it names in answers (the answers of the commands
// that ran before, as JSON).
GS::Optional<GS::UniString> ResolveResultReferences (JSON::ValueRef& value, const std::vector<JSON::ValueRef>& answers)
{
    if (value == nullptr) {
        return {};
    }
    if (IsResultReference (value)) {
        Int32 commandIndex = -1;
        GS::UniString path;
        const GS::Optional<GS::UniString> error = ReadResultReference (value, commandIndex, path);
        if (error.HasValue ()) {
            return error;
        }
        if (commandIndex < 0 || static_cast<size_t> (commandIndex) >= answers.size ()) {
            return GS::UniString::Printf ("resultOf names command %d, which has not answered", static_cast<int> (commandIndex));
        }
        JSON::ValueRef found;
        const GS::Optional<GS::UniString> pathError = FindAtPath (answers[static_cast<size_t> (commandIndex)], path, found);
        if (pathError.HasValue ()) {
            return GS::UniString::Printf ("resultOf command %d: ", static_cast<int> (commandIndex)) + pathError.Get ();
        }
        value = found;
        return {};
    }
    if (value->GetType () == JSON::Value::ObjectType) {
        JSON::ObjectValueRef object = GS::DynamicCast<JSON::ObjectValue> (value);
        for (UIndex i = 0; object != nullptr && i < object->GetSize (); ++i) {
            const GS::Optional<GS::UniString> error = ResolveResultReferences (object->Get (i), answers);
            if (error.HasValue ()) {
                return error;
            }
        }
    } else if (value->GetType () == JSON::Value::ArrayType) {
        JSON::ArrayValueRef array = GS::DynamicCast<JSON::ArrayValue> (value);
        for (UIndex i = 0; array != nullptr && i < array->GetSize (); ++i) {
            const GS::Optional<GS::UniString> error = ResolveResultReferences (array->Get (i), answers);
            if (error.HasValue ()) {
                return error;
            }
        }
    }
    return {};
}

// An object state as a JSON value, or nullptr when it cannot be written and read back.
JSON::ValueRef ToJSONValue (const GS::ObjectState& objectState)
{
    GS::UniString text;
    if (JSON::CreateFromObjectState (objectState, text) != NoError) {
        return JSON::ValueRef ();
    }
    try {
        JSON::JDOMStringParser parser;
        return parser.Parse (text);
    } catch (...) {
        return JSON::ValueRef ();
    }
}

// A JSON value as an object state; false when it cannot be converted. Numbers keep 17 digits, so a
// coordinate is passed on as it was given.
bool ToObjectState (const JSON::ValueRef& value, GS::ObjectState& objectState)
{
    if (value == nullptr) {
        return false;
    }
    GS::UniString text;
    try {
        JSON::JDOMStringWriter writer (*value, text, false, 17);
    } catch (...) {
        return false;
    }
    objectState.Clear ();
    return JSON::ConvertToObjectState (text, objectState) == NoError;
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
                                "CreateAssociativeDimensions",
                                "CreateAssociativeDimensionsOnSection",
                                "CreateBeams",
                                "CreateCircles",
                                "CreateClassificationItems",
                                "CreateClassificationSystems",
                                "CreateColumns",
                                "CreateDoors",
                                "CreateDrawings",
                                "CreateElevations",
                                "CreateHatches",
                                "CreateHotspots",
                                "CreateLabels",
                                "CreateLamps",
                                "CreateLayers",
                                "CreateLayout",
                                "CreateLevelDimensions",
                                "CreateLineElements",
                                "CreateMeshes",
                                "CreateMorphs",
                                "CreateObjects",
                                "CreatePolylines",
                                "CreatePropertyDefinitions",
                                "CreatePropertyGroups",
                                "CreateSections",
                                "CreateShells",
                                "CreateSlabs",
                                "CreateSplines",
                                "CreateTexts",
                                "CreateViewsInViewMap",
                                "CreateWalls",
                                "CreateWindows",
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
                            "description": "The parameters of the command, as it takes them on its own. They are checked against the command's input schema before anything runs. A top-level databaseId is not accepted in a batch. Any value in them may instead be {\"resultOf\": {\"commandIndex\": <n>, \"path\": \"<path>\"}}: it is replaced, just before this command runs, by the value at path in the response of the earlier command n of the same batch (counted from 0), e.g. {\"resultOf\": {\"commandIndex\": 0, \"path\": \"elements[0].elementId\"}} for the wall the first command created, as the ownerWallId of a door. path joins keys with dots and gives list items in brackets. Parameters with such a reference are checked against the schema when the command runs, and when they do not match, or the path names nothing, the whole batch is rolled back."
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
                "description": "True when every command ran without an error: their changes are kept, as one undo step (on a dry run: every command would succeed, and the changes were rolled back). False when the batch was refused before anything ran, or a command failed and Archicad rolled back everything the batch did, or Archicad removed a dimension of CreateAssociativeDimensions or CreateAssociativeDimensionsOnSection when the batch's undo step ended (the rest of the batch is then kept, see rolledBack)."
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
                "description": "When success is false, or on a dry run: true when commands had run and Archicad rolled back everything they did (and the tool defaults were put back), false when nothing ran, or when every command had run and Archicad removed a dimension they created only once the batch's undo step had ended: the dimension's item in results is then an error, and the rest of the batch is kept, as one undo step that one Undo in Archicad takes back."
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
        const GS::Optional<GS::UniString> referenceError = CheckResultReferences (ToJSONValue (item.parameters), index, item.hasResultReferences);
        if (referenceError.HasValue ()) {
            return refuse (index, item.name, "The parameters of '" + item.name + "' were refused, so nothing was run: " + referenceError.Get () + ".");
        }
        // Parameters with a resultOf reference are checked against the schema when the item runs, once
        // the reference is replaced by the value it names; a refusal then rolls back the whole batch.
        if (!item.hasResultReferences) {
            const GS::Optional<GS::UniString> schemaError = CheckParametersAgainstSchema (*item.command, item.parameters);
            if (schemaError.HasValue ()) {
                return refuse (index, item.name, "The parameters of '" + item.name + "' were refused, so nothing was run: " + schemaError.Get ());
            }
        }
        // CreateDoors, CreateWindows and CreateSections make the floor plan the current database when it
        // is not, which was never tried inside the batch's undo step; with the floor plan current they
        // switch nothing.
        if (item.defaultsType == API_DoorID || item.defaultsType == API_WindowID || item.defaultsType == API_CutPlaneID) {
            API_DatabaseInfo currentDatabase = {};
            if (ACAPI_Database_GetCurrentDatabase (&currentDatabase) != NoError || currentDatabase.typeID != APIWind_FloorPlanID) {
                return refuse (index, item.name, "'" + item.name + "' runs in a batch only while the floor plan is the current database, so nothing was run. Open the floor plan first (ChangeWindow), or run this command on its own.");
            }
        }
        // CreateDrawings applies an anchorPoint in a second undo step of its own, after the one that
        // created the Drawing: changing a Drawing in the undo step that created it crashed Archicad
        // (see ChangeDrawingLink). A batch has one undo step, so it cannot apply it.
        if (item.name == "CreateDrawings") {
            GS::Array<GS::ObjectState> drawingsData;
            item.parameters.Get ("drawingsData", drawingsData);
            for (const GS::ObjectState& drawingData : drawingsData) {
                if (drawingData.Contains ("anchorPoint")) {
                    return refuse (index, item.name, "A Drawing with an anchorPoint cannot be created in a batch: CreateDrawings applies it in an undo step of its own, after the one that created the Drawing, so nothing was run. Set it afterwards with SetDetailsOfElements, or run CreateDrawings on its own.");
                }
            }
        }
        items.push_back (item);
    }
    bool anyResultReferences = false;
    for (const BatchItem& item : items) {
        anyResultReferences = anyResultReferences || item.hasResultReferences;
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
        // The answers of the commands that ran, as JSON, for the resultOf references of the later ones.
        std::vector<JSON::ValueRef> answers;
        for (UIndex i = 0; i < items.size (); ++i) {
            const BatchItem& item = items[i];
            const Int32 index = static_cast<Int32> (i);
            GS::ObjectState itemParameters = item.parameters;
            if (item.hasResultReferences) {
                JSON::ValueRef parametersValue = ToJSONValue (item.parameters);
                GS::Optional<GS::UniString> referenceError;
                if (parametersValue == nullptr) {
                    referenceError = GS::UniString ("its parameters could not be read as JSON");
                } else {
                    referenceError = ResolveResultReferences (parametersValue, answers);
                }
                if (!referenceError.HasValue () && !ToObjectState (parametersValue, itemParameters)) {
                    referenceError = GS::UniString ("its parameters could not be completed");
                }
                if (!referenceError.HasValue ()) {
                    referenceError = CheckParametersAgainstSchema (*item.command, itemParameters);
                }
                if (referenceError.HasValue ()) {
                    commandFailed = true;
                    failure = CreateBatchFailure (index, item.name, "The parameters of '" + item.name + "' were refused (" + referenceError.Get () + "), so Archicad rolled back everything the batch did.");
                    return APIERR_GENERAL;
                }
            }
            GS::ObjectState commandResponse;
            GS::UniString reason;
            try {
                commandResponse = item.command->Execute (itemParameters, processControl);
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
                if (anyResultReferences) {
                    answers.push_back (ToJSONValue (commandResponse));
                }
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

    // Archicad may remove a new associative dimension when the undo step that created it ends (#2505,
    // #3922); in a batch that is the batch's step, so the command's own check, made inside it, found
    // it still there. Checked again now, with the command's own check and message: such a dimension
    // fails its item, and the batch answers success false, though the rest of it is kept, as one
    // undo step (it cannot be rolled back now).
    if (success && !dryRun) {
        bool dimensionRemoved = false;
        for (UIndex i = 0; i < items.size () && i < results.GetSize (); ++i) {
            const BatchableCommand* batchable = FindBatchableCommand (items[i].name);
            if (batchable == nullptr || batchable->droppedMessage == nullptr) {
                continue;
            }
            GS::ObjectState commandResponse;
            GS::Array<GS::ObjectState> elements;
            results[i].Get ("response", commandResponse);
            commandResponse.Get ("elements", elements);
            const GS::Array<GS::ObjectState> answered = elements;
            ReplaceDroppedElementsWithErrors (elements, batchable->droppedMessage);
            bool removed = false;
            for (UIndex j = 0; j < elements.GetSize (); ++j) {
                removed = removed || (answered[j].Contains ("elementId") && !elements[j].Contains ("elementId"));
            }
            if (!removed) {
                continue;
            }
            GS::ObjectState checkedResponse;
            const auto& checkedElements = checkedResponse.AddList<GS::ObjectState> ("elements");
            for (const GS::ObjectState& element : elements) {
                checkedElements (element);
            }
            GS::ObjectState checkedResult;
            checkedResult.Add ("command", items[i].name);
            checkedResult.Add ("response", checkedResponse);
            results[i] = checkedResult;
            if (!dimensionRemoved) {
                dimensionRemoved = true;
                failure = CreateBatchFailure (static_cast<Int32> (i), items[i].name, "Archicad removed a dimension that '" + items[i].name + "' created, when the batch's undo step ended, because it could not keep its witness points. The rest of the batch is kept, as one undo step: one Undo in Archicad takes it back.");
            }
        }
        if (dimensionRemoved) {
            response.Add ("success", false);
            AddResults (response, results);
            response.Add ("failure", failure);
            response.Add ("rolledBack", false);
            return response;
        }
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
