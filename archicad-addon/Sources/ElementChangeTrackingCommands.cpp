#include "ElementChangeTrackingCommands.hpp"
#include "MigrationHelper.hpp"

#include "FileSystem.hpp"

namespace {

// A state captured by CaptureElementState: the generator type it was captured with and the file
// the generator wrote it to. ACAPI_DifferenceGenerator_GenerateDifference takes one type for both
// of its states, so two states captured with different types cannot be compared. The states are
// kept in files (APIDiffState_InFile), as the DevKit's Plan_Dump example does for every type: the
// modification stamp based generator "operates only with file" (APIdefs_ElementDifferenceGenerator.h).
struct StoredElementState {
    API_ElemDifferenceGeneratorTypeID type = APIDiff_ModificationStampBased;
    IO::Location                      fileLocation;
};

// Keyed by the stateId handed out by CaptureElementState. Every command runs on the main thread
// (CommandBase::GetExecutionPolicy) and so does the project event handler, so no lock is needed.
GS::HashTable<API_Guid, StoredElementState>& StoredStates ()
{
    static GS::HashTable<API_Guid, StoredElementState> states;
    return states;
}

const StoredElementState* FindStoredState (const API_Guid& stateId)
{
    return StoredStates ().GetPtr (stateId);
}

// <temporary folder>/Tapir/ElementStates/<stateId>: the stateId is a new GUID, so the states of
// other Archicad instances never share a file.
GSErrCode GetStateFileLocation (const API_Guid& stateId, API_ElemDifferenceGeneratorTypeID type, IO::Location& fileLocation)
{
    GSErrCode err = IO::fileSystem.GetSpecialLocation (IO::FileSystem::TemporaryFolder, &fileLocation);
    if (err != NoError) {
        return err;
    }
    fileLocation.AppendToLocal (IO::Name ("Tapir"));
    fileLocation.AppendToLocal (IO::Name ("ElementStates"));
    err = IO::fileSystem.CreateFolderTree (fileLocation);
    if (err != NoError) {
        return err;
    }
    // The modification stamp based state is a project file (Plan_Dump names it ForCompare.pln).
    GS::UniString fileName = APIGuidToString (stateId);
    if (type == APIDiff_ModificationStampBased) {
        fileName += ".pln";
    }
    fileLocation.AppendToLocal (IO::Name (fileName));
    return NoError;
}

void DeleteStateFile (const StoredElementState& stored)
{
    IO::fileSystem.Delete (stored.fileLocation);
}

bool ParseStateType (const GS::UniString& str, API_ElemDifferenceGeneratorTypeID& type)
{
    if (str == "ModificationStamp") {
        type = APIDiff_ModificationStampBased;
        return true;
    }
    if (str == "3DModel") {
        type = APIDiff_3DModelBased;
        return true;
    }
    return false;
}

GS::UniString StateTypeToString (API_ElemDifferenceGeneratorTypeID type)
{
    switch (type) {
        case APIDiff_3DModelBased:  return "3DModel";
        default:
        case APIDiff_ModificationStampBased: return "ModificationStamp";
    }
}

// The 3D model based generator only sees the 3D model while the 3D window is the current window:
// with the floor plan current, a 3DModel state captured and compared there lists no changes at
// all, while ModificationStamp lists them (#3470). So a 3DModel state is only captured, and only
// compared with the current project, from the 3D window; elsewhere the command fails instead of
// answering empty lists.
bool Is3DWindowCurrent ()
{
    API_WindowInfo windowInfo = {};
    return ACAPI_Window_GetCurrentWindow (&windowInfo) == NoError && windowInfo.typeID == APIWind_3DModelID;
}

GS::ObjectState Needs3DWindowError (const char* action)
{
    return CreateErrorResponse (APIERR_BADWINDOW,
        GS::UniString::Printf ("A 3DModel element state can only be %s while the 3D window is the current window; from other windows Archicad sees no changes in it. Open the 3D window (Window > 3D Window, or ChangeWindow with windowType 3DModel) and run the command again, or use the type ModificationStamp, which works from any window.",
            action));
}

GS::ObjectState UnknownStateIdError (const char* parameterName, const API_Guid& stateId)
{
    return CreateErrorResponse (APIERR_BADID,
        GS::UniString::Printf ("Unknown %s %T: it was not captured by CaptureElementState in this Archicad session, or it was released - by ReleaseElementState, by closing the project or by restarting Archicad.",
            parameterName, APIGuidToString (stateId).ToPrintf ()));
}

template <typename ElementGuids>
void AddElementList (GS::ObjectState& response, const char* fieldName, const ElementGuids& guids)
{
    const auto& elements = response.AddList<GS::ObjectState> (fieldName);
    for (const API_Guid& guid : guids) {
        elements (CreateElementIdObjectState (guid));
    }
}

} // namespace

void ReleaseAllElementStates ()
{
    StoredStates ().EnumerateValues ([] (const StoredElementState& stored) {
        DeleteStateFile (stored);
    });
    StoredStates ().Clear ();
}

CaptureElementStateCommand::CaptureElementStateCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CaptureElementStateCommand::GetName () const
{
    return "CaptureElementState";
}

GS::Optional<GS::UniString> CaptureElementStateCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "type": {
                "$ref": "#/ElementStateType"
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> CaptureElementStateCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "stateId": {
                "$ref": "#/ElementStateId"
            },
            "type": {
                "$ref": "#/ElementStateType",
                "description": "The type the state was captured with."
            }
        },
        "additionalProperties": false,
        "required": [
            "stateId",
            "type"
        ]
    })";
}

GS::ObjectState CaptureElementStateCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString typeStr = "ModificationStamp";
    parameters.Get ("type", typeStr);

    StoredElementState stored;
    if (!ParseStateType (typeStr, stored.type)) {
        return CreateErrorResponse (APIERR_BADPARS,
            GS::UniString::Printf ("Invalid type '%T'. Use ModificationStamp or 3DModel.", typeStr.ToPrintf ()));
    }
    if (stored.type == APIDiff_3DModelBased && !Is3DWindowCurrent ()) {
        return Needs3DWindowError ("captured");
    }

    GS::Guid guid;
    guid.Generate ();
    const API_Guid stateId = GSGuid2APIGuid (guid);

    GSErrCode err = GetStateFileLocation (stateId, stored.type, stored.fileLocation);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to create the folder of the element states in the temporary folder.");
    }

    API_ElemDifferenceGeneratorState state;
    state.stateType = APIDiffState_InFile;
    state.fileLocation = stored.fileLocation;
    err = ACAPI_DifferenceGenerator_GetState (stored.type, &state);
    if (err != NoError) {
        DeleteStateFile (stored);
        return CreateErrorResponse (err, GS::UniString::Printf ("Failed to capture the %T based element state.", StateTypeToString (stored.type).ToPrintf ()));
    }
    StoredStates ().Add (stateId, stored);

    GS::ObjectState response;
    response.Add ("stateId", CreateGuidObjectState (stateId));
    response.Add ("type", StateTypeToString (stored.type));
    return response;
}

GetElementChangesSinceCommand::GetElementChangesSinceCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetElementChangesSinceCommand::GetName () const
{
    return "GetElementChangesSince";
}

GS::Optional<GS::UniString> GetElementChangesSinceCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "stateId": {
                "$ref": "#/ElementStateId",
                "description": "The state to compare from, as returned by CaptureElementState."
            },
            "toStateId": {
                "$ref": "#/ElementStateId",
                "description": "The state to compare to, as returned by CaptureElementState with the same type as stateId. If omitted, the current state of the project is used, so the response lists what changed since stateId was captured."
            }
        },
        "additionalProperties": false,
        "required": [
            "stateId"
        ]
    })";
}

GS::Optional<GS::UniString> GetElementChangesSinceCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "newElements": {
                "$ref": "#/Elements",
                "description": "The elements that exist in the later state but not in the earlier one."
            },
            "modifiedElements": {
                "$ref": "#/Elements",
                "description": "The elements that exist in both states and changed between them."
            },
            "deletedElements": {
                "$ref": "#/Elements",
                "description": "The elements that exist in the earlier state but not in the later one. They cannot be read any more, only their identifiers are known."
            }
        },
        "additionalProperties": false,
        "required": [
            "newElements",
            "modifiedElements",
            "deletedElements"
        ]
    })";
}

GS::ObjectState GetElementChangesSinceCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    const GS::ObjectState* stateIdOS = parameters.Get ("stateId");
    if (stateIdOS == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "stateId is required.");
    }
    const API_Guid fromStateId = GetGuidFromObjectState (*stateIdOS);
    const StoredElementState* from = FindStoredState (fromStateId);
    if (from == nullptr) {
        return UnknownStateIdError ("stateId", fromStateId);
    }

    API_ElemDifferenceGeneratorState fromState;
    fromState.stateType = APIDiffState_InFile;
    fromState.fileLocation = from->fileLocation;

    // Without toStateId the comparison runs against the project as it is now
    // (APIDiffState_CurrentProject, which needs no ACAPI_DifferenceGenerator_GetState call).
    API_ElemDifferenceGeneratorState toState;
    toState.stateType = APIDiffState_CurrentProject;
    const GS::ObjectState* toStateIdOS = parameters.Get ("toStateId");
    if (toStateIdOS != nullptr) {
        const API_Guid toStateId = GetGuidFromObjectState (*toStateIdOS);
        const StoredElementState* to = FindStoredState (toStateId);
        if (to == nullptr) {
            return UnknownStateIdError ("toStateId", toStateId);
        }
        if (to->type != from->type) {
            return CreateErrorResponse (APIERR_BADPARS,
                GS::UniString::Printf ("stateId was captured with type %T and toStateId with type %T; only states of the same type can be compared.",
                    StateTypeToString (from->type).ToPrintf (), StateTypeToString (to->type).ToPrintf ()));
        }
        toState.stateType = APIDiffState_InFile;
        toState.fileLocation = to->fileLocation;
    }
    if (toStateIdOS == nullptr && from->type == APIDiff_3DModelBased && !Is3DWindowCurrent ()) {
        return Needs3DWindowError ("compared with the current project");
    }

    API_ElemDifference difference {};
    const GSErrCode err = ACAPI_DifferenceGenerator_GenerateDifference (from->type, &fromState, &toState, difference);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to generate the difference between the two element states.");
    }

    GS::ObjectState response;
    AddElementList (response, "newElements", difference.newElements);
    AddElementList (response, "modifiedElements", difference.modifiedElements);
    AddElementList (response, "deletedElements", difference.deletedElements);
    return response;
}

ReleaseElementStateCommand::ReleaseElementStateCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ReleaseElementStateCommand::GetName () const
{
    return "ReleaseElementState";
}

GS::Optional<GS::UniString> ReleaseElementStateCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "stateId": {
                "$ref": "#/ElementStateId",
                "description": "The state to free, as returned by CaptureElementState."
            }
        },
        "additionalProperties": false,
        "required": [
            "stateId"
        ]
    })";
}

GS::Optional<GS::UniString> ReleaseElementStateCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState ReleaseElementStateCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    const GS::ObjectState* stateIdOS = parameters.Get ("stateId");
    if (stateIdOS == nullptr) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "stateId is required.");
    }
    const API_Guid stateId = GetGuidFromObjectState (*stateIdOS);
    const StoredElementState* stored = FindStoredState (stateId);
    if (stored == nullptr) {
        return CreateFailedExecutionResult (UnknownStateIdError ("stateId", stateId));
    }

    DeleteStateFile (*stored);
    StoredStates ().Delete (stateId);
    return CreateSuccessfulExecutionResult ();
}
