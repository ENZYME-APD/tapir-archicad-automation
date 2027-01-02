#include "CommandBase.hpp"

#include "SchemaDefinitions.hpp"
#include "MigrationHelper.hpp"
#include "FileSystem.hpp"
#include "ModelActivity.hpp"
#include "TapirPalette.hpp"
#include "MissingIndices.hpp"
#include "GSUnID.hpp"
#include "BuiltInLibrary.hpp"

#include <cmath>
#include <cstring>
#include <functional>
#include <utility>

constexpr double EPS = 0.001;
constexpr const char* CommandNamespace = "TapirCommand";

CommandBase::CommandBase (CommonSchema commonSchema) :
    mCommonSchema (commonSchema)
{
}

GS::String CommandBase::GetNamespace () const
{
    return CommandNamespace;
}

API_AddOnCommandExecutionPolicy CommandBase::GetExecutionPolicy () const
{
    return API_AddOnCommandExecutionPolicy::ScheduleForExecutionOnMainThread;
}

void CommandBase::OnResponseValidationFailed (const GS::ObjectState& /*response*/) const
{

}

#ifdef ServerMainVers_2600
bool CommandBase::IsProcessWindowVisible () const
{
    return false;
}
#endif

GS::Optional<GS::UniString> CommandBase::GetSchemaDefinitions () const
{
    if (mCommonSchema != CommonSchema::Used) {
        return {};
    }

    // Archicad checks requests against the definitions it is given, so hand it only the ones this
    // command's schemas reference instead of the whole file. The schemas never change, so this is
    // worked out once; call_once because Archicad may ask from more than one thread.
    std::call_once (mSchemaDefinitionsOnce, [this] () {
        GS::Array<GS::UniString> schemas;
        const GS::Optional<GS::UniString> inputParametersSchema = GetInputParametersSchema ();
        if (inputParametersSchema.HasValue ()) {
            schemas.Push (inputParametersSchema.Get ());
        }
        const GS::Optional<GS::UniString> responseSchema = GetResponseSchema ();
        if (responseSchema.HasValue ()) {
            schemas.Push (responseSchema.Get ());
        }
        mSchemaDefinitions = GetCommonSchemaDefinitionsFor (schemas);
        if (mSchemaDefinitions.HasValue ()) {
            mSchemaDefinitions = ToArchicadSchema (mSchemaDefinitions.Get ());
        }
    });
    return mSchemaDefinitions;
}

GS::Optional<GS::UniString> CommandBase::GetInputParametersSchema () const
{
    return {};
}

GS::Optional<GS::UniString> CommandBase::GetRawResponseSchema () const
{
    return {};
}

// Deliberately empty - see the comment on the declaration. The schema the command
// declares is documented, not handed to Archicad's response validation.
GS::Optional<GS::UniString> CommandBase::GetResponseSchema () const
{
    return {};
}

ArchicadSchemaCommand::ArchicadSchemaCommand (GS::Owner<CommandBase> command) :
    mCommand (std::move (command))
{
}

GS::String ArchicadSchemaCommand::GetName () const
{
    return mCommand->GetName ();
}

GS::String ArchicadSchemaCommand::GetNamespace () const
{
    return mCommand->GetNamespace ();
}

GS::Optional<GS::UniString> ArchicadSchemaCommand::GetSchemaDefinitions () const
{
    return mCommand->GetSchemaDefinitions ();
}

GS::Optional<GS::UniString> ArchicadSchemaCommand::GetInputParametersSchema () const
{
    // The schema never changes; call_once because Archicad may ask from more than one thread. Archicad parses it
    // while Tapir registers its commands, so it gets the compact text (ToArchicadSchema).
    std::call_once (mInputParametersSchemaOnce, [this] () {
        mInputParametersSchema = mCommand->GetInputParametersSchema ();
        if (mInputParametersSchema.HasValue ()) {
            mInputParametersSchema = ToArchicadSchema (mInputParametersSchema.Get ());
        }
    });
    return mInputParametersSchema;
}

GS::Optional<GS::UniString> ArchicadSchemaCommand::GetResponseSchema () const
{
    return mCommand->GetResponseSchema ();
}

API_AddOnCommandExecutionPolicy ArchicadSchemaCommand::GetExecutionPolicy () const
{
    return mCommand->GetExecutionPolicy ();
}

#ifdef ServerMainVers_2600
bool ArchicadSchemaCommand::IsProcessWindowVisible () const
{
    return mCommand->IsProcessWindowVisible ();
}
#endif

GS::ObjectState ArchicadSchemaCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const
{
    // The palette's spinner shows while the command runs and a moment after (#2193). Archicad runs the commands on
    // the main thread (CommandBase::GetExecutionPolicy), one after the other; a command ExecuteCommands runs is
    // called directly, not through here, so it shows no spinner of its own.
    static int depth = 0;   // a command that calls another through Archicad keeps the outer one's spinner
    if (!mCommand->ShowsSpinner () || depth > 0) {
        return mCommand->Execute (parameters, processControl);
    }
    struct Spinner {
        explicit Spinner (const GS::String& name) { ++depth; TapirPalette::BeginCommandSpinner (GS::UniString (name.ToCStr ())); }
        ~Spinner () { TapirPalette::EndCommandSpinner (); --depth; }
    } spinner (mCommand->GetName ());
    ModelActivity::CommandWatch watch (mCommand->GetName (), parameters);
    const GS::ObjectState response = mCommand->Execute (parameters, processControl);
    watch.Finish (response);
    return response;
}

void ArchicadSchemaCommand::OnResponseValidationFailed (const GS::ObjectState& response) const
{
    mCommand->OnResponseValidationFailed (response);
}

GSErrCode InstallArchicadSchemaCommand (GS::Owner<CommandBase> command)
{
    return ACAPI_AddOnAddOnCommunication_InstallAddOnCommandHandler (GS::NewOwned<ArchicadSchemaCommand> (std::move (command)));
}

GS::ObjectState CreateErrorResponse (GSErrCode errorCode, const GS::UniString& errorMessage)
{
    GS::ObjectState error;
    error.Add ("code", errorCode);
    error.Add ("message", errorMessage.ToCStr ().Get ());
    return GS::ObjectState ("error", error);
}

GS::ObjectState CreateFailedExecutionResult (GSErrCode errorCode, const GS::UniString& errorMessage)
{
    GS::ObjectState error = CreateErrorResponse (errorCode, errorMessage);
    error.Add ("success", false);
    return error;
}

GS::ObjectState CreateFailedExecutionResult (const GS::ObjectState& errorResponse)
{
    GS::ObjectState result = errorResponse;
    result.Add ("success", false);
    return result;
}

GS::ObjectState CreateSuccessfulExecutionResult ()
{
    return GS::ObjectState (
        "success", true);
}

static bool NavigatorTreeContains (API_NavigatorItem item, API_NavigatorMapID mapId, const API_Guid& guid)
{
    if (item.guid == guid) {
        return true;
    }
    item.mapId = mapId;
    GS::Array<API_NavigatorItem> children;
    if (ACAPI_Navigator_GetNavigatorChildrenItems (&item, &children) != NoError) {
        return false;
    }
    for (const API_NavigatorItem& child : children) {
        if (NavigatorTreeContains (child, mapId, guid)) {
            return true;
        }
    }
    return false;
}

static bool IsNavigatorItemGuid (const API_Guid& guid)
{
    for (const API_NavigatorMapID mapId : { API_ProjectMap, API_PublicViewMap, API_MyViewMap, API_LayoutMap, API_PublisherSets }) {
        // A project has one set of each map, except the publisher sets.
        Int32 setCount = 1;
        if (mapId == API_PublisherSets && ACAPI_Navigator_GetNavigatorSetNum (&setCount) != NoError) {
            continue;
        }
        for (Int32 ii = 0; ii < setCount; ++ii) {
            API_NavigatorSet navigatorSet = {};
            navigatorSet.mapId = mapId;
            if (ACAPI_Navigator_GetNavigatorSet (&navigatorSet, &ii) != NoError) {
                continue;
            }
            if (navigatorSet.rootGuid == guid) {
                return true;
            }
            // The root guid comes from Archicad itself, so it is a navigator item.
            API_NavigatorItem rootItem = {};
            if (ACAPI_Navigator_GetNavigatorItem (&navigatorSet.rootGuid, &rootItem) != NoError) {
                continue;
            }
            if (NavigatorTreeContains (rootItem, mapId, guid)) {
                return true;
            }
        }
    }
    return false;
}

GSErrCode GetNavigatorItemOfGuid (const API_Guid& guid, API_NavigatorItem& item)
{
    if (guid == APINULLGuid || !IsNavigatorItemGuid (guid)) {
        return APIERR_BADID;
    }
    API_Guid itemGuid = guid;
    return ACAPI_Navigator_GetNavigatorItem (&itemGuid, &item);
}

void FreeNavigatorView (API_NavigatorView& navigatorView)
{
    if (navigatorView.modelViewOpt != nullptr) {
        ACAPI_FreeGDLModelViewOptionsPtr (&navigatorView.modelViewOpt->gdlOptions);
        BMKillPtr ((GSPtr*) &navigatorView.modelViewOpt);
    }
#ifdef ServerMainVers_2700
    delete navigatorView.layerStats;
    navigatorView.layerStats = nullptr;
    delete navigatorView.pens;
    navigatorView.pens = nullptr;
#else
    BMKillHandle ((GSHandle*) &navigatorView.layerStats);
    BMKillPtr ((GSPtr*) &navigatorView.pens);
#endif
    BMKillPtr ((GSPtr*) &navigatorView.dimPrefs);
}

// The state of UndoableBatchScope. Commands run on Archicad's main thread, one at a time.
static int  undoableBatchDepth = 0;
static bool undoableBatchBodyFailed = false;

UndoableBatchScope::UndoableBatchScope ()
{
    if (undoableBatchDepth == 0) {
        undoableBatchBodyFailed = false;
    }
    ++undoableBatchDepth;
}

UndoableBatchScope::~UndoableBatchScope ()
{
    --undoableBatchDepth;
}

bool UndoableBatchScope::BodyFailed () const
{
    return undoableBatchBodyFailed;
}

bool UndoableBatchScope::IsOpen ()
{
    return undoableBatchDepth > 0;
}

GSErrCode CallUndoableCommand (const GS::UniString& undoString, const std::function<GSErrCode ()>& body)
{
    if (!UndoableBatchScope::IsOpen ()) {
        return ACAPI_CallUndoableCommand (undoString, body);
    }
    const GSErrCode err = body ();
    if (err != NoError) {
        undoableBatchBodyFailed = true;
    }
    return err;
}

bool IsDryRun (const GS::ObjectState& parameters)
{
    bool dryRun = false;
    parameters.Get ("dryRun", dryRun);
    return dryRun;
}

GSErrCode CallUndoableCommandUnlessDryRun (bool dryRun, const GS::UniString& undoString, const std::function<GSErrCode ()>& write)
{
    if (dryRun) {
        return NoError;
    }
    return CallUndoableCommand (undoString, write);
}

void AddDryRunField (GS::ObjectState& response, bool dryRun)
{
    if (dryRun) {
        response.Add ("dryRun", true);
    }
}

GS::ObjectState CreateDryRunExecutionResult (const char* wouldKey)
{
    return GS::ObjectState (
        "success", true,
        wouldKey, true);
}

GSErrCode CallUndoableCommandOrDryRun (bool dryRun, const GS::UniString& undoString, const std::function<GSErrCode ()>& body)
{
    if (dryRun) {
        return body ();
    }
    return CallUndoableCommand (undoString, body);
}

GS::ObjectState CreateWouldChangeExecutionResult (const GS::ObjectState& wouldChange)
{
    return GS::ObjectState (
        "success", true,
        "wouldChange", wouldChange);
}

GS::UniString GetOverwriteRefusal (const GS::ObjectState& parameters, const IO::Location& location)
{
    bool overwrite = true;
    parameters.Get ("overwrite", overwrite);
    if (overwrite) {
        return {};
    }
    bool exists = false;
    if (IO::fileSystem.Contains (location, &exists) != NoError) {
        return "Failed to check whether '" + location.ToDisplayText () + "' already exists, and overwrite is false: nothing was written.";
    }
    if (exists) {
        return "The file '" + location.ToDisplayText () + "' already exists and overwrite is false: nothing was written.";
    }
    return {};
}

const char* LockableStatusToString (API_LockableStatus status)
{
    switch (status) {
        case APILockableStatus_Free:         return "Free";
        case APILockableStatus_Editable:     return "Editable";
        case APILockableStatus_Locked:       return "Locked";
        case APILockableStatus_NotAvailable: return "NotAvailable";
        case APILockableStatus_NotExist:
        default:                             return "NotExist";
    }
}

// Plain wording for the errors the Change* / Import property and classification calls
// return, so a caller sees why a definition edit was refused without an error table.
GS::UniString DescribeDefinitionChangeError (GSErrCode err)
{
    switch (err) {
        case APIERR_NOACCESSRIGHT:   return "no access right: in Teamwork this needs the right to modify properties or classifications";
        case APIERR_NAMEALREADYUSED: return "the name is already used in the target group or system";
        case APIERR_BADVALUE:        return "an enum option or the default value is not one of the allowed options";
        case APIERR_BADID:           return "an id does not refer to an existing property, group or classification item";
        case APIERR_BADPARS:         return "inconsistent definition, for example a default value that does not match the property type";
        default:                     return GS::UniString::Printf ("Archicad refused the change (error %d)", (int) err);
    }
}

static GSFlags GetLayerFlags (const API_AttributeIndex& layer)
{
    API_Attribute layerAttr = {};
    layerAttr.header.typeID = API_LayerID;
    layerAttr.header.index = layer;
    return ACAPI_Attribute_Get (&layerAttr) == NoError ? layerAttr.header.flags : 0;
}

// ACAPI_Element_Change refuses an element on a hidden or locked layer, locked with Edit > Locking,
// or in Teamwork not reserved by the user with a bare error code. Only these codes are explained:
// any other error (bad parameters, for example) keeps its plain message even when the element
// happens to be on a hidden layer. The layer flags are read because the code does not always name
// the layer (an element locked by Edit > Locking can come back as a general error).
GS::UniString DescribeElementEditRefusal (GSErrCode err, const API_Elem_Head& elemHead, const GS::Optional<API_AttributeIndex>& targetLayer)
{
    if (err != APIERR_HIDDENLAY && err != APIERR_LOCKEDLAY && err != APIERR_NOTMINE &&
        err != APIERR_NOACCESSRIGHT && err != APIERR_GENERAL) {
        return {};
    }

    const GSFlags layerFlags = GetLayerFlags (elemHead.layer);
    if ((layerFlags & APILay_Hidden) != 0) {
        return "its layer is hidden";
    }
    if ((layerFlags & APILay_Locked) != 0) {
        return "its layer is locked";
    }
    if (targetLayer.HasValue () && targetLayer.Get () != elemHead.layer) {
        const GSFlags targetFlags = GetLayerFlags (targetLayer.Get ());
        if ((targetFlags & APILay_Hidden) != 0) {
            return "the layer given by layerIndex is hidden";
        }
        if ((targetFlags & APILay_Locked) != 0) {
            return "the layer given by layerIndex is locked";
        }
    }
    if (err == APIERR_HIDDENLAY) {
        return "its layer is hidden";
    }
    if (err == APIERR_NOTMINE || err == APIERR_NOACCESSRIGHT) {
        return "it is not reserved by you in the Teamwork project";
    }
    // Archicad answers APIERR_LOCKEDLAY also for an element locked with Edit > Locking (#3456).
    // Neither its layer nor the target layer is locked here, so the element itself is.
    if (err == APIERR_LOCKEDLAY || !ACAPI_Element_Filter (elemHead.guid, APIFilt_IsEditable)) {
        return DescribeNotEditableElement ();
    }
    return {};
}

GS::UniString DescribeNotEditableElement ()
{
    API_ProjectInfo projectInfo = {};
    if (ACAPI_ProjectOperation_Project (&projectInfo) == NoError && projectInfo.teamwork) {
        return "the element itself is locked (Edit > Locking; UnlockElements unlocks it) or not reserved by you in the Teamwork project";
    }
    return "the element itself is locked (Edit > Locking; UnlockElements unlocks it)";
}

GS::UniString AddElementEditRefusal (const GS::UniString& message, GSErrCode err, const API_Elem_Head& elemHead)
{
    const GS::UniString refusal = DescribeElementEditRefusal (err, elemHead);
    if (refusal.IsEmpty ()) {
        return message;
    }
    GS::UniString start = message;
    if (start.EndsWith (GS::UniString ("."))) {
        start.DeleteLast ();
    }
    return start + ", because " + refusal + ".";
}

API_Guid GetGuidFromObjectState (const GS::ObjectState& os)
{
    GS::String guid;
    if (!os.Get ("guid", guid)) {
        return APINULLGuid;
    }
    return APIGuidFromString (guid.ToCStr ());
}

OptionalGuidField GetOptionalGuidField (const GS::ObjectState& os, const GS::String& name, API_Guid& guid)
{
    guid = APINULLGuid;
    if (!os.Contains (name)) {
        return OptionalGuidField::NotGiven;
    }
    GS::String guidStr;
    if (!os.Get (name, guidStr)) {
        return OptionalGuidField::Invalid;
    }
    guid = APIGuidFromString (guidStr.ToCStr ());
    return guid == APINULLGuid ? OptionalGuidField::Invalid : OptionalGuidField::Valid;
}

API_Guid GetGuidFromArrayItem (const GS::String& idFieldName, const GS::ObjectState& os)
{
    GS::ObjectState idField;
    if (!os.Get (idFieldName, idField)) {
        return APINULLGuid;
    }
    return GetGuidFromObjectState (idField);
}

bool   IsSame3DCoordinate (const API_Coord3D& c1, const API_Coord3D& c2)
{
    return std::abs (c1.x - c2.x) < EPS && std::abs (c1.y - c2.y) < EPS && std::abs (c1.z - c2.z) < EPS;
}

bool   IsSame2DCoordinate (const API_Coord& c1, const API_Coord& c2)
{
    return std::abs (c1.x - c2.x) < EPS && std::abs (c1.y - c2.y) < EPS;
}

bool   IsSame2DCoordinate (const GS::ObjectState& o1, const GS::ObjectState& o2)
{
    return IsSame2DCoordinate (Get2DCoordinateFromObjectState (o1), Get2DCoordinateFromObjectState (o2));
}

// Archicad may store an angle normalized to another full turn, so angles are compared modulo 2 pi.
bool IsSameDirection (double angle1, double angle2)
{
    const double fullTurn = 2.0 * 3.14159265358979323846;
    double diff = std::fmod (angle1 - angle2, fullTurn);
    if (diff < 0.0)
        diff += fullTurn;
    return diff < 1e-6 || fullTurn - diff < 1e-6;
}

API_Coord Get2DCoordinateFromObjectState (const GS::ObjectState& objectState)
{
    API_Coord coordinate = {};
    objectState.Get ("x", coordinate.x);
    objectState.Get ("y", coordinate.y);
    return coordinate;
}

GS::ObjectState Create2DCoordinateObjectState (const API_Coord& c)
{
    return GS::ObjectState ("x", c.x, "y", c.y);
}

GS::ObjectState Create3DCoordinateObjectState (const API_Coord3D& c)
{
    return GS::ObjectState ("x", c.x, "y", c.y, "z", c.z);
}

GS::ObjectState CreatePolyArcObjectState (const API_PolyArc& a)
{
    return GS::ObjectState ("begIndex", a.begIndex - 1, "endIndex", a.endIndex - 1, "arcAngle", a.arcAngle);
}

std::vector<PolygonData> GetPolygonsFromMemoCoords (const API_Guid& elemGuid, bool includeZCoords)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    const UInt64 mask = includeZCoords ? APIMemoMask_Polygon | APIMemoMask_MeshPolyZ : APIMemoMask_Polygon;
    if (ACAPI_Element_GetMemo (elemGuid, &memo, mask) != NoError) {
        return {};
    }

    return GetPolygonsFromMemoCoords (memo, includeZCoords);
}

std::vector<PolygonData> GetPolygonsFromMemoCoords (const API_ElementMemo& memo, bool includeZCoords)
{
    if (memo.coords == nullptr) {
        return {};
    }

    const GSSize nPolys = memo.pends == nullptr
        ? 1
        : BMhGetSize (reinterpret_cast<GSHandle> (memo.pends)) / sizeof (Int32) - 1;
    std::vector<std::pair<GS::Int32, GS::Int32>> startEndIndices;
    startEndIndices.reserve (nPolys);
    std::vector<PolygonData> polygons (nPolys);
    Int32 startIndex = 1;
    for (GSIndex iPoly = 0; iPoly < nPolys; ++iPoly) {
        Int32 endIndex = memo.pends == nullptr
            ? (BMhGetSize (reinterpret_cast<GSHandle> (memo.coords)) / sizeof (API_Coord)) - 1
            : (*memo.pends)[iPoly + 1];
        startEndIndices.emplace_back (startIndex, endIndex);
        std::vector<API_Coord>& coords = polygons[iPoly].coords;
        coords.reserve (endIndex - startIndex + 1);
        for (GSIndex iCoord = startIndex; iCoord <= endIndex; ++iCoord) {
            coords.push_back ((*memo.coords)[iCoord]);
        }
        if (includeZCoords) {
            std::vector<double>& zCoords = polygons[iPoly].zCoords;
            zCoords.reserve (endIndex - startIndex + 1);
            for (GSIndex iCoord = startIndex; iCoord <= endIndex; ++iCoord) {
                zCoords.push_back ((*memo.meshPolyZ)[iCoord]);
            }
        }
        startIndex = endIndex + 1;
    }

    const GSSize nArcs = BMhGetSize (reinterpret_cast<GSHandle> (memo.parcs)) / sizeof (API_PolyArc);
    for (GSIndex iArc = 0; iArc < nArcs; ++iArc) {
        API_PolyArc arc = (*memo.parcs)[iArc];
        GSIndex iPoly = 0;
        for (; iPoly < nPolys; ++iPoly) {
            const auto& startEndPair = startEndIndices[iPoly];
            if (arc.begIndex >= startEndPair.first && arc.endIndex <= startEndPair.second) {
                arc.begIndex -= startEndPair.first - 1;
                arc.endIndex -= startEndPair.first - 1;
                break;
            }
        }
        // An arc that lies in no single contour would be written past the last polygon.
        if (iPoly < nPolys) {
            polygons[iPoly].arcs.push_back (arc);
        }
    }

    return polygons;
}

GS::UniString AnchorIdToString (API_AnchorID anchorId)
{
    switch (anchorId) {
        case APIAnc_LT: return "TopLeft";
        case APIAnc_MT: return "TopCenter";
        case APIAnc_RT: return "TopRight";
        case APIAnc_LM: return "MiddleLeft";
        case APIAnc_MM: return "Center";
        case APIAnc_RM: return "MiddleRight";
        case APIAnc_LB: return "BottomLeft";
        case APIAnc_MB: return "BottomCenter";
        case APIAnc_RB: return "BottomRight";
        default:        return "Center";
    }
}

API_AnchorID AnchorIdFromString (const GS::UniString& str, API_AnchorID defaultValue)
{
    if (str == "TopLeft")      return APIAnc_LT;
    if (str == "TopCenter")    return APIAnc_MT;
    if (str == "TopRight")     return APIAnc_RT;
    if (str == "MiddleLeft")   return APIAnc_LM;
    if (str == "Center")       return APIAnc_MM;
    if (str == "MiddleRight")  return APIAnc_RM;
    if (str == "BottomLeft")   return APIAnc_LB;
    if (str == "BottomCenter") return APIAnc_MB;
    if (str == "BottomRight")  return APIAnc_RB;
    return defaultValue;
}

GS::UniString WallReferenceLineLocationToString (API_WallReferenceLineLocationID location)
{
    switch (location) {
        case APIWallRefLine_Outside:     return "Outside";
        case APIWallRefLine_Center:      return "Center";
        case APIWallRefLine_Inside:      return "Inside";
        case APIWallRefLine_CoreOutside: return "CoreOutside";
        case APIWallRefLine_CoreCenter:  return "CoreCenter";
        case APIWallRefLine_CoreInside:  return "CoreInside";
        default:                         return "Outside";
    }
}

API_WallReferenceLineLocationID WallReferenceLineLocationFromString (const GS::UniString& str, API_WallReferenceLineLocationID defaultValue)
{
    if (str == "Outside")     return APIWallRefLine_Outside;
    if (str == "Center")      return APIWallRefLine_Center;
    if (str == "Inside")      return APIWallRefLine_Inside;
    if (str == "CoreOutside") return APIWallRefLine_CoreOutside;
    if (str == "CoreCenter")  return APIWallRefLine_CoreCenter;
    if (str == "CoreInside")  return APIWallRefLine_CoreInside;
    return defaultValue;
}

GS::UniString ZoneRelToString (API_ZoneRelID zoneRel)
{
    switch (zoneRel) {
        case APIZRel_Boundary:        return "Boundary";
        case APIZRel_ReduceArea:      return "ReduceArea";
        case APIZRel_None:            return "None";
#ifdef ServerMainVers_2700
        case APIZRel_SubtractFromZone:return "SubtractFromZone";
#endif
        default:                      return "Boundary";
    }
}

API_ZoneRelID ZoneRelFromString (const GS::UniString& str, API_ZoneRelID defaultValue)
{
    if (str == "Boundary")         return APIZRel_Boundary;
    if (str == "ReduceArea")       return APIZRel_ReduceArea;
    if (str == "None")             return APIZRel_None;
#ifdef ServerMainVers_2700
    if (str == "SubtractFromZone") return APIZRel_SubtractFromZone;
#endif
    return defaultValue;
}

// True for a zone relation ZoneRelFromString knows in this Archicad version (SubtractFromZone from
// Archicad 27 on), so a command can refuse the others instead of writing the default.
bool IsKnownZoneRel (const GS::UniString& str)
{
    if (str == "Boundary" || str == "ReduceArea" || str == "None") {
        return true;
    }
#ifdef ServerMainVers_2700
    return str == "SubtractFromZone";
#else
    return false;
#endif
}

// The boundary frame position of a curtain wall (API_CurtainWallType::boundaryFramePosition), under the
// names of the CurtainWallBoundaryFramePosition definition; nothing for APICW_Boundary_Unknown.
GS::Optional<GS::UniString> CWBoundaryFramePositionToString (API_CWBoundaryFramePosID position)
{
    switch (position) {
        case APICW_Boundary_OutSide: return GS::UniString ("Outside");
        case APICW_Boundary_Center:  return GS::UniString ("Center");
        case APICW_Boundary_Inside:  return GS::UniString ("Inside");
        default:                     return {};
    }
}

GS::ObjectState CreateStoryVisibilityObjectState (const API_StoryVisibility& visibility)
{
    return GS::ObjectState (
        "showOnHome", visibility.showOnHome,
        "showAllAbove", visibility.showAllAbove,
        "showAllBelow", visibility.showAllBelow,
        "showRelAbove", visibility.showRelAbove,
        "showRelBelow", visibility.showRelBelow);
}

API_StoryVisibility GetStoryVisibilityFromObjectState (const GS::ObjectState& os)
{
    API_StoryVisibility visibility = {};
    os.Get ("showOnHome", visibility.showOnHome);
    os.Get ("showAllAbove", visibility.showAllAbove);
    os.Get ("showAllBelow", visibility.showAllBelow);
    short showRelAbove = 0;
    if (os.Get ("showRelAbove", showRelAbove)) {
        visibility.showRelAbove = showRelAbove;
    }
    short showRelBelow = 0;
    if (os.Get ("showRelBelow", showRelBelow)) {
        visibility.showRelBelow = showRelBelow;
    }
    return visibility;
}

GS::UniString SlabReferencePlaneLocationToString (API_SlabReferencePlaneLocationID location)
{
    switch (location) {
        case APISlabRefPlane_Top:        return "Top";
        case APISlabRefPlane_CoreTop:    return "CoreTop";
        case APISlabRefPlane_CoreBottom: return "CoreBottom";
        case APISlabRefPlane_Bottom:     return "Bottom";
        default:                         return "Top";
    }
}

API_SlabReferencePlaneLocationID SlabReferencePlaneLocationFromString (const GS::UniString& str, API_SlabReferencePlaneLocationID defaultValue)
{
    if (str == "Top")        return APISlabRefPlane_Top;
    if (str == "CoreTop")    return APISlabRefPlane_CoreTop;
    if (str == "CoreBottom") return APISlabRefPlane_CoreBottom;
    if (str == "Bottom")     return APISlabRefPlane_Bottom;
    return defaultValue;
}

GS::ObjectState CreateOverriddenMaterialObjectState (const API_OverriddenAttribute& attr)
{
#ifdef ServerMainVers_2700
    const bool overridden = attr.hasValue;
    const API_AttributeIndex index = attr.value;
#else
    const bool overridden = attr.overridden;
    const API_AttributeIndex index = attr.attributeIndex;
#endif
    GS::ObjectState os ("overridden", overridden);
    if (overridden) {
        os.Add ("attributeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_MaterialID, index)));
    }
    return os;
}

API_OverriddenAttribute GetOverriddenMaterialFromObjectState (const GS::ObjectState& os)
{
    API_OverriddenAttribute attr = {};
    bool overridden = false;
    os.Get ("overridden", overridden);

    API_AttributeIndex index = {};
    GS::ObjectState attributeIdOs;
    if (overridden && os.Get ("attributeId", attributeIdOs)) {
        index = GetAttributeIndexFromGuid (API_MaterialID, GetGuidFromObjectState (attributeIdOs));
    }

#ifdef ServerMainVers_2700
    attr.hasValue = overridden;
    attr.value = index;
#else
    attr.overridden = overridden;
    attr.attributeIndex = index;
#endif
    return attr;
}

#ifdef ServerMainVers_2700
GS::ObjectState CreateOverriddenPenObjectState (const API_OverriddenPen& pen)
{
    GS::ObjectState os ("overridden", pen.hasValue);
    if (pen.hasValue) {
        os.Add ("penIndex", static_cast<Int32> (pen.value));
    }
    return os;
}

API_OverriddenPen GetOverriddenPenFromObjectState (const GS::ObjectState& os)
{
    API_OverriddenPen pen = {};
    bool overridden = false;
    os.Get ("overridden", overridden);
    Int32 penIndex = 0;
    if (overridden && os.Get ("penIndex", penIndex)) {
        pen = static_cast<API_PenIndex> (penIndex);
    } else {
        pen = APINullValue;
    }
    return pen;
}

API_Guid GetModelViewOptionGuid (const API_ModelViewOptions_Head& head, const GS::UniString& name)
{
    if (head.guid != APINULLGuid) {
        return head.guid;
    }

    API_ModelViewOptions_Head searchHead = {};
    searchHead.index = head.index;
    CHTruncate (name.ToCStr (CC_UTF8).Get (), searchHead.name, sizeof (searchHead.name));
    if (ACAPI_Navigator_ModelViewOptions_Search (&searchHead) != NoError || searchHead.index != head.index) {
        return APINULLGuid;
    }
    return searchHead.guid;
}

void AddModelViewOptionId (GS::ObjectState& os, const API_Guid& guid)
{
    if (guid != APINULLGuid) {
        os.Add ("modelViewOptionId", CreateGuidObjectState (guid));
    }
}
#endif

GS::UniString CoverFillTransformationTypeToString (API_CoverFillTransformationTypeID type)
{
    switch (type) {
        case API_CoverFillTransformationType_Rotated:   return "Rotated";
        case API_CoverFillTransformationType_Distorted: return "Distorted";
        case API_CoverFillTransformationType_Global:
        default:                                        return "Global";
    }
}

API_CoverFillTransformationTypeID CoverFillTransformationTypeFromString (const GS::UniString& str, API_CoverFillTransformationTypeID defaultValue)
{
    if (str == "Rotated")   return API_CoverFillTransformationType_Rotated;
    if (str == "Distorted") return API_CoverFillTransformationType_Distorted;
    if (str == "Global")    return API_CoverFillTransformationType_Global;
    return defaultValue;
}

GS::ObjectState CreateCoverFillTransformationObjectState (const API_CoverFillTransformation& transformation)
{
    GS::ObjectState os;
    os.Add ("origin", Create2DCoordinateObjectState (transformation.origo));
    os.Add ("xAxis", GS::ObjectState ("x", transformation.xAxis.x, "y", transformation.xAxis.y));
    os.Add ("yAxis", GS::ObjectState ("x", transformation.yAxis.x, "y", transformation.yAxis.y));
    return os;
}

API_CoverFillTransformation GetCoverFillTransformationFromObjectState (const GS::ObjectState& os)
{
    API_CoverFillTransformation transformation = {};
    GS::ObjectState originOs;
    if (os.Get ("origin", originOs)) {
        transformation.origo = Get2DCoordinateFromObjectState (originOs);
    }
    GS::ObjectState xAxisOs;
    if (os.Get ("xAxis", xAxisOs)) {
        const API_Coord xAxis = Get2DCoordinateFromObjectState (xAxisOs);
        transformation.xAxis.x = xAxis.x;
        transformation.xAxis.y = xAxis.y;
    }
    GS::ObjectState yAxisOs;
    if (os.Get ("yAxis", yAxisOs)) {
        const API_Coord yAxis = Get2DCoordinateFromObjectState (yAxisOs);
        transformation.yAxis.x = yAxis.x;
        transformation.yAxis.y = yAxis.y;
    }
    return transformation;
}

GS::ObjectState CreateCoverFillObjectState (bool use, bool useFromSurface, bool orientationComesFrom3D, API_AttributeIndex fillIndex, short foregroundPen, short backgroundPen, API_CoverFillTransformationTypeID transformationType, const API_CoverFillTransformation& transformation)
{
    GS::ObjectState os;
    os.Add ("use", use);
    os.Add ("useFromSurface", useFromSurface);
    os.Add ("orientationComesFrom3D", orientationComesFrom3D);
    os.Add ("fillId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_FilltypeID, fillIndex)));
    os.Add ("foregroundPen", foregroundPen);
    os.Add ("backgroundPen", backgroundPen);
    os.Add ("transformationType", CoverFillTransformationTypeToString (transformationType));
    os.Add ("transformation", CreateCoverFillTransformationObjectState (transformation));
    return os;
}

GS::UniString HatchOrientationTypeToString (API_HatchOrientationTypeID type)
{
    switch (type) {
        case API_HatchRotated:   return "Rotated";
        case API_HatchDistorted: return "Distorted";
        case API_HatchCentered:  return "Centered";
        case API_HatchGlobal:
        default:                 return "Global";
    }
}

API_HatchOrientationTypeID HatchOrientationTypeFromString (const GS::UniString& str, API_HatchOrientationTypeID defaultValue)
{
    if (str == "Rotated")   return API_HatchRotated;
    if (str == "Distorted") return API_HatchDistorted;
    if (str == "Centered")  return API_HatchCentered;
    if (str == "Global")    return API_HatchGlobal;
    return defaultValue;
}

GS::ObjectState CreateHatchOrientationObjectState (const API_HatchOrientation& orientation)
{
    GS::ObjectState os;
    os.Add ("type", HatchOrientationTypeToString (orientation.type));
    os.Add ("origin", Create2DCoordinateObjectState (orientation.origo));
    os.Add ("matrix00", orientation.matrix00);
    os.Add ("matrix10", orientation.matrix10);
    os.Add ("matrix01", orientation.matrix01);
    os.Add ("matrix11", orientation.matrix11);
    os.Add ("innerRadius", orientation.innerRadius);
    return os;
}

API_HatchOrientation GetHatchOrientationFromObjectState (const GS::ObjectState& os, const API_HatchOrientation& currentOrientation)
{
    API_HatchOrientation orientation = currentOrientation;
    GS::UniString typeStr;
    if (os.Get ("type", typeStr)) {
        orientation.type = HatchOrientationTypeFromString (typeStr, orientation.type);
    }
    GS::ObjectState originOs;
    if (os.Get ("origin", originOs)) {
        originOs.Get ("x", orientation.origo.x);
        originOs.Get ("y", orientation.origo.y);
    }
    os.Get ("matrix00", orientation.matrix00);
    os.Get ("matrix10", orientation.matrix10);
    os.Get ("matrix01", orientation.matrix01);
    os.Get ("matrix11", orientation.matrix11);
    os.Get ("innerRadius", orientation.innerRadius);
    return orientation;
}

void ApplyHatchFillOrientation (const GS::ObjectState& os, API_HatchOrientation& orientation)
{
    orientation = GetHatchOrientationFromObjectState (os, orientation);
    if (os.Get ("origin") != nullptr) {
        // Archicad ignores the origin while the fill is snapped to the project origin (the
        // GlobalOrigo flag, set on every Global fill), so a given origin unsnaps it and turns
        // a Global fill into a Rotated one unless a type was sent as well.
        GS::UniString typeStr;
        if (!os.Get ("type", typeStr) && orientation.type == API_HatchGlobal) {
            orientation.type = API_HatchRotated;
        }
        orientation.flags &= ~APIHatchOrinFlag_GlobalOrigo;
    }
}

GS::UniString HatchFillCategoryToString (short determination)
{
    switch (determination) {
        case APIHatch_CutFills:      return "Cut";
        case APIHatch_CoverFills:    return "Cover";
        case APIHatch_DraftingFills:
        default:                     return "Drafting";
    }
}

bool HatchFillCategoryFromString (const GS::UniString& str, short& determination)
{
    if (str == "Drafting") { determination = APIHatch_DraftingFills; return true; }
    if (str == "Cut")      { determination = APIHatch_CutFills;      return true; }
    if (str == "Cover")    { determination = APIHatch_CoverFills;    return true; }
    return false;
}

GS::UniString LineCategoryToString (short determination)
{
    switch (determination) {
        case APILine_DetContourLine: return "Cut";
        case APILine_DetInnerLine:   return "SkinSeparator";
        case APILine_DetOrigin:
        default:                     return "Drafting";
    }
}

bool LineCategoryFromString (const GS::UniString& str, short& determination)
{
    if (str == "Drafting")      { determination = APILine_DetOrigin;      return true; }
    if (str == "Cut")          { determination = APILine_DetContourLine; return true; }
    if (str == "SkinSeparator") { determination = APILine_DetInnerLine;   return true; }
    return false;
}

short GetLineFamilyDetermination (const API_Element& elem)
{
    switch (GetElemTypeId (elem.header)) {
        case API_LineID:     return elem.line.determination;
        case API_PolyLineID: return elem.polyLine.determination;
        case API_ArcID:
        case API_CircleID:   return elem.arc.determination;
        case API_SplineID:   return elem.spline.determination;
        default:             return APILine_DetOrigin;
    }
}

GS::UniString DrawingNameTypeToString (API_NameTypeValues nameType)
{
    switch (nameType) {
        case APIName_ViewIdAndName:  return "ViewIdAndName";
        case APIName_CustomName:     return "CustomName";
        default:
        case APIName_ViewOrSrcFileName: return "ViewOrSourceFileName";
    }
}

API_NameTypeValues DrawingNameTypeFromString (const GS::UniString& str, API_NameTypeValues defaultValue)
{
    if (str == "ViewIdAndName")
        return APIName_ViewIdAndName;
    if (str == "CustomName")
        return APIName_CustomName;
    if (str == "ViewOrSourceFileName")
        return APIName_ViewOrSrcFileName;
    return defaultValue;
}

void AddBeamHolesFromMemo (const API_Guid& elemGuid, GS::ObjectState& os, const GS::String& holesFieldName)
{
    const auto& holes = os.AddList<GS::ObjectState> (holesFieldName);

    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (elemGuid, &memo, APIMemoMask_BeamHole) != NoError || memo.beamHoles == nullptr) {
        return;
    }

    const GSSize nHoles = BMhGetSize (reinterpret_cast<GSHandle> (memo.beamHoles)) / sizeof (API_Beam_Hole);
    for (GSIndex i = 0; i < nHoles; ++i) {
        const API_Beam_Hole& hole = (*memo.beamHoles)[i];
        holes (GS::ObjectState (
            "holeId", hole.holeID,
            "type", hole.holeType == APIBHole_Circular ? GS::UniString ("Circular") : GS::UniString ("Rectangular"),
            "showContour", hole.holeContureOn,
            "centerX", hole.centerx,
            "centerZ", hole.centerz,
            "width", hole.width,
            "height", hole.height));
    }
}

GS::ObjectState CreateBeamHoleDefaultsObjectState (const API_BeamType& beam)
{
    return GS::ObjectState (
        "type", beam.holeType == APIBHole_Circular ? GS::UniString ("Circular") : GS::UniString ("Rectangular"),
        "showContour", beam.holeContureOn,
        "width", beam.holeWidth,
        "height", beam.holeHeight,
        "level", beam.holeLevel);
}

bool ApplyBeamHoleDefaults (const GS::ObjectState& holeDefaults, API_Element& element, API_Element& mask)
{
    bool given = false;
    GS::UniString type;
    if (holeDefaults.Get ("type", type)) {
        element.beam.holeType = (type == "Circular") ? APIBHole_Circular : APIBHole_Rectangular;
        ACAPI_ELEMENT_MASK_SET (mask, API_BeamType, holeType);
        given = true;
    }
    if (holeDefaults.Get ("showContour", element.beam.holeContureOn)) {
        ACAPI_ELEMENT_MASK_SET (mask, API_BeamType, holeContureOn);
        given = true;
    }
    if (holeDefaults.Get ("width", element.beam.holeWidth)) {
        ACAPI_ELEMENT_MASK_SET (mask, API_BeamType, holeWidth);
        given = true;
    }
    if (holeDefaults.Get ("height", element.beam.holeHeight)) {
        ACAPI_ELEMENT_MASK_SET (mask, API_BeamType, holeHeight);
        given = true;
    }
    if (holeDefaults.Get ("level", element.beam.holeLevel)) {
        ACAPI_ELEMENT_MASK_SET (mask, API_BeamType, holeLevel);
        given = true;
    }
    return given;
}

GS::UniString BeamHoleDefaultsNotKept (const API_Element& wanted, const API_Element& got, const API_Element& mask)
{
    GS::UniString notKept;
    const auto add = [&notKept] (const GS::UniString& text) {
        notKept += notKept.IsEmpty () ? text : ", " + text;
    };
    const API_BeamType& w = wanted.beam;
    const API_BeamType& g = got.beam;
    if (ACAPI_ELEMENT_MASK_CHECK (mask, API_BeamType, holeType) && g.holeType != w.holeType) {
        add (GS::UniString ("holeDefaults.type (read back ") + (g.holeType == APIBHole_Circular ? "Circular" : "Rectangular") + ")");
    }
    if (ACAPI_ELEMENT_MASK_CHECK (mask, API_BeamType, holeContureOn) && g.holeContureOn != w.holeContureOn) {
        add (GS::UniString ("holeDefaults.showContour (read back ") + (g.holeContureOn ? "true" : "false") + ")");
    }
    if (ACAPI_ELEMENT_MASK_CHECK (mask, API_BeamType, holeWidth) && std::fabs (g.holeWidth - w.holeWidth) > 1e-6) {
        add (GS::UniString::Printf ("holeDefaults.width (read back %g)", g.holeWidth));
    }
    if (ACAPI_ELEMENT_MASK_CHECK (mask, API_BeamType, holeHeight) && std::fabs (g.holeHeight - w.holeHeight) > 1e-6) {
        add (GS::UniString::Printf ("holeDefaults.height (read back %g)", g.holeHeight));
    }
    if (ACAPI_ELEMENT_MASK_CHECK (mask, API_BeamType, holeLevel) && std::fabs (g.holeLevel - w.holeLevel) > 1e-6) {
        add (GS::UniString::Printf ("holeDefaults.level (read back %g)", g.holeLevel));
    }
    return notKept;
}

static const struct { API_ShellBaseContourEdgeTypeID type; const char* name; } ShellContourEdgeTypeNames[] = {
    { APIShellBaseContour_Undefined, "Undefined" },
    { APIShellBaseContour_Ridge, "Ridge" },
    { APIShellBaseContour_Valley, "Valley" },
    { APIShellBaseContour_Gable, "Gable" },
    { APIShellBaseContour_Hip, "Hip" },
    { APIShellBaseContour_Eaves, "Eaves" },
    { APIShellBaseContour_Peak, "Peak" },
    { APIShellBaseContour_SideWall, "SideWall" },
    { APIShellBaseContour_EndWall, "EndWall" },
    { APIShellBaseContour_RTDome, "RoofTransitionDome" },
    { APIShellBaseContour_RTHollow, "RoofTransitionHollow" }
};

GS::UniString ShellContourEdgeTypeToString (API_ShellBaseContourEdgeTypeID edgeType)
{
    for (const auto& entry : ShellContourEdgeTypeNames) {
        if (entry.type == edgeType) {
            return entry.name;
        }
    }
    return "Undefined";
}

bool ShellContourEdgeTypeFromString (const GS::UniString& name, API_ShellBaseContourEdgeTypeID& edgeType)
{
    for (const auto& entry : ShellContourEdgeTypeNames) {
        if (name == entry.name) {
            edgeType = entry.type;
            return true;
        }
    }
    return false;
}

GS::Optional<GS::UniString> ApplyShellEdgeTypeAndShapeDirection (const GS::ObjectState& details, API_Element& element, API_Element& mask, bool& given)
{
    given = false;
    GS::UniString edgeTypeName;
    if (details.Get ("defaultEdgeType", edgeTypeName)) {
        if (!ShellContourEdgeTypeFromString (edgeTypeName, element.shell.defEdgeType)) {
            return GS::UniString ("Invalid defaultEdgeType.");
        }
        ACAPI_ELEMENT_MASK_SET (mask, API_ShellType, defEdgeType);
        given = true;
    }
    const GS::ObjectState* direction = details.Get ("shapeDirection");
    if (direction != nullptr) {
        if (element.shell.shellClass != API_ExtrudedShellID) {
            return GS::UniString ("'shapeDirection' can only be given for an Extruded shell.");
        }
        double x = 0.0;
        double y = 0.0;
        if (!direction->Get ("x", x) || !direction->Get ("y", y)) {
            return GS::UniString ("'shapeDirection' needs x and y.");
        }
        element.shell.u.extrudedShell.shapeDirection.x = x;
        element.shell.u.extrudedShell.shapeDirection.y = y;
        ACAPI_ELEMENT_MASK_SET (mask, API_ShellType, u.extrudedShell.shapeDirection);
        given = true;
    }
    return {};
}

GS::UniString ShellEdgeTypeAndShapeDirectionNotKept (const API_Element& wanted, const API_Element& got, const API_Element& mask)
{
    GS::UniString notKept;
    if (ACAPI_ELEMENT_MASK_CHECK (mask, API_ShellType, defEdgeType) && got.shell.defEdgeType != wanted.shell.defEdgeType) {
        notKept = "defaultEdgeType (read back " + ShellContourEdgeTypeToString (got.shell.defEdgeType) + ")";
    }
    if (ACAPI_ELEMENT_MASK_CHECK (mask, API_ShellType, u.extrudedShell.shapeDirection)) {
        const API_Vector& w = wanted.shell.u.extrudedShell.shapeDirection;
        const API_Vector& g = got.shell.u.extrudedShell.shapeDirection;
        if (std::fabs (g.x - w.x) > 1e-6 || std::fabs (g.y - w.y) > 1e-6) {
            const GS::UniString text = GS::UniString::Printf ("shapeDirection (read back %g, %g)", g.x, g.y);
            notKept += notKept.IsEmpty () ? text : ", " + text;
        }
    }
    return notKept;
}

void AddColumnSectionFromMemo (const API_Guid& elemGuid, GS::ObjectState& os)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (elemGuid, &memo, APIMemoMask_ColumnSegment) != NoError || memo.columnSegments == nullptr) {
        return;
    }
    const GSSize nSegments = BMGetPtrSize (reinterpret_cast<GSPtr> (memo.columnSegments)) / sizeof (API_ColumnSegmentType);
    if (nSegments == 0) {
        return;
    }
    const API_AssemblySegmentData& segment = memo.columnSegments[0].assemblySegmentData;
    os.Add ("width", segment.nominalWidth);
    os.Add ("depth", segment.nominalHeight);
    os.Add ("isWidthAndHeightLinked", segment.isWidthAndHeightLinked);
    os.Add ("circleBased", segment.circleBased);
    if (segment.modelElemStructureType == API_BasicStructure) {
        os.Add ("buildingMaterialId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_BuildingMaterialID, segment.buildingMaterial)));
    } else if (segment.modelElemStructureType == API_ProfileStructure) {
        os.Add ("profileId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_ProfileID, segment.profileAttr)));
    }
    // The veneer ModifyColumns writes to all segments, read from the first one like the cross
    // section above, so the read value can be sent back with the same key.
    os.Add ("veneer", CreateColumnVeneerObjectState (memo.columnSegments[0]));
}

// Archicad takes origoPos as the coreAnchor point when it is written and gives the center of the core
// when it is read (measured on Archicad 29, #3008). The anchor point is half the core's width and depth
// away from the center, turned with the column. Only left out where that offset is not known to be
// right: a custom profile, and off the center also a veneer, a slant, a flip or several segments.
void AddColumnAnchorPosition (const API_ColumnType& column, GS::ObjectState& os)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (column.head.guid, &memo, APIMemoMask_ColumnSegment) != NoError || memo.columnSegments == nullptr) {
        return;
    }
    const GSSize nSegments = BMGetPtrSize (reinterpret_cast<GSPtr> (memo.columnSegments)) / sizeof (API_ColumnSegmentType);
    if (nSegments == 0 || column.coreAnchor < APIAnc_LT || column.coreAnchor > APIAnc_RB) {
        return;
    }
    const API_ColumnSegmentType& segment = memo.columnSegments[0];
    if (segment.assemblySegmentData.modelElemStructureType != API_BasicStructure) {
        return;
    }
    API_Coord anchor = column.origoPos;
    if (column.coreAnchor != APIAnc_MM) {
        if (nSegments > 1 || segment.venThick > 0.0 || column.isSlanted || column.isFlipped) {
            return;
        }
        // The anchors are numbered row by row from the top left one.
        const double x = (column.coreAnchor % 3 - 1) * segment.assemblySegmentData.nominalWidth / 2.0;
        const double y = (1 - column.coreAnchor / 3) * segment.assemblySegmentData.nominalHeight / 2.0;
        const double c = cos (column.axisRotationAngle);
        const double s = sin (column.axisRotationAngle);
        anchor.x += c * x - s * y;
        anchor.y += s * x + c * y;
    }
    os.Add ("anchorPosition", Create2DCoordinateObjectState (anchor));
}

void AddBeamSectionFromMemo (const API_Guid& elemGuid, GS::ObjectState& os)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (elemGuid, &memo, APIMemoMask_BeamSegment) != NoError || memo.beamSegments == nullptr) {
        return;
    }
    const GSSize nSegments = BMGetPtrSize (reinterpret_cast<GSPtr> (memo.beamSegments)) / sizeof (API_BeamSegmentType);
    if (nSegments == 0) {
        return;
    }
    const API_AssemblySegmentData& segment = memo.beamSegments[0].assemblySegmentData;
    os.Add ("width", segment.nominalWidth);
    os.Add ("height", segment.nominalHeight);
    os.Add ("isWidthAndHeightLinked", segment.isWidthAndHeightLinked);
    os.Add ("circleBased", segment.circleBased);
    if (segment.modelElemStructureType == API_BasicStructure) {
        os.Add ("buildingMaterialId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_BuildingMaterialID, segment.buildingMaterial)));
    } else if (segment.modelElemStructureType == API_ProfileStructure) {
        os.Add ("profileId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_ProfileID, segment.profileAttr)));
    }
}

// One cut of a Beam (#3238), in the shape of the BeamEndCut definition: customAngle only for a
// Custom cut, the only type that uses it.
GS::ObjectState CreateAssemblySegmentCutObjectState (const API_AssemblySegmentCutData& cut)
{
    GS::ObjectState os;
    switch (cut.cutType) {
        case APIAssemblySegmentCut_Horizontal:
            os.Add ("cutType", GS::UniString ("Horizontal"));
            break;
        case APIAssemblySegmentCut_Vertical:
            os.Add ("cutType", GS::UniString ("Vertical"));
            break;
        case APIAssemblySegmentCut_Custom:
        default:
            os.Add ("cutType", GS::UniString ("Custom"));
            os.Add ("customAngle", cut.customAngle);
            break;
    }
    return os;
}

// The cuts at the start and at the end of a Beam (#3238), or at the bottom and at the top of a
// Column (#3299): the first and the last of its nSegments + 1 cuts; the ones between are the
// joints of its segments.
void AddEndCutsFromMemo (const API_Guid& elemGuid, GS::ObjectState& os)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (elemGuid, &memo, APIMemoMask_AssemblySegmentCut) != NoError || memo.assemblySegmentCuts == nullptr) {
        return;
    }
    const GSSize nCuts = BMGetPtrSize (reinterpret_cast<GSPtr> (memo.assemblySegmentCuts)) / sizeof (API_AssemblySegmentCutData);
    if (nCuts < 2) {
        return;
    }
    os.Add ("begCut", CreateAssemblySegmentCutObjectState (memo.assemblySegmentCuts[0]));
    os.Add ("endCut", CreateAssemblySegmentCutObjectState (memo.assemblySegmentCuts[nCuts - 1]));
}

void AddPolygonFromMemoCoords (const API_Guid& elemGuid, GS::ObjectState& os, const GS::String& coordsFieldName, const GS::Optional<GS::String>& arcsFieldName)
{
    const auto& coords = os.AddList<GS::ObjectState> (coordsFieldName);

    const auto polygons = GetPolygonsFromMemoCoords (elemGuid);
    if (polygons.empty ()) {
        return;
    }

    for (const auto& coord : polygons[0].coords) {
        coords (Create2DCoordinateObjectState (coord));
    }

    if (arcsFieldName.HasValue () && !polygons[0].arcs.empty ()) {
        const auto& arcs = os.AddList<GS::ObjectState> (*arcsFieldName);

        for (const auto& arc : polygons[0].arcs) {
            arcs (CreatePolyArcObjectState (arc));
        }
    }
}

static void AddPolygonWithHoles (const std::vector<PolygonData>& polygons, GS::ObjectState& os, const GS::String& coordsFieldName, const GS::Optional<GS::String>& arcsFieldName, const GS::String& holesArrayFieldName, const GS::String& holeCoordsFieldName, const GS::Optional<GS::String>& holeArcsFieldName, bool includeZCoords)
{
    const auto& coords = os.AddList<GS::ObjectState> (coordsFieldName);
    const auto& holes = os.AddList<GS::ObjectState> (holesArrayFieldName);

    if (polygons.empty ()) {
        return;
    }

    if (includeZCoords) {
        for (size_t i = 0; i < polygons[0].coords.size (); ++i) {
            coords (Create3DCoordinateObjectState (API_Coord3D {
                polygons[0].coords[i].x,
                polygons[0].coords[i].y,
                polygons[0].zCoords[i]
            }));
        }
    } else {
        for (const auto& coord : polygons[0].coords) {
            coords (Create2DCoordinateObjectState (coord));
        }
    }

    if (arcsFieldName.HasValue () && !polygons[0].arcs.empty ()) {
        const auto& arcs = os.AddList<GS::ObjectState> (*arcsFieldName);

        for (const auto& arc : polygons[0].arcs) {
            arcs (CreatePolyArcObjectState (arc));
        }
    }

    for (size_t i = 1; i < polygons.size (); ++i) {
        GS::ObjectState hole;
        const auto& holeCoords = hole.AddList<GS::ObjectState> (holeCoordsFieldName);
        if (includeZCoords) {
            for (size_t j = 0; j < polygons[i].coords.size (); ++j) {
                holeCoords (Create3DCoordinateObjectState (API_Coord3D {
                    polygons[i].coords[j].x,
                    polygons[i].coords[j].y,
                    polygons[i].zCoords[j]
                }));
            }
        } else {
            for (const auto& coord : polygons[i].coords) {
                holeCoords (Create2DCoordinateObjectState (coord));
            }
        }

        if (holeArcsFieldName.HasValue () && !polygons[i].arcs.empty ()) {
            const auto& holeArcs = hole.AddList<GS::ObjectState> (*holeArcsFieldName);

            for (const auto& arc : polygons[i].arcs) {
                holeArcs (CreatePolyArcObjectState (arc));
            }
        }

        holes (hole);
    }
}

void AddPolygonWithHolesFromMemoCoords (const API_Guid& elemGuid, GS::ObjectState& os, const GS::String& coordsFieldName, const GS::Optional<GS::String>& arcsFieldName, const GS::String& holesArrayFieldName, const GS::String& holeCoordsFieldName, const GS::Optional<GS::String>& holeArcsFieldName, bool includeZCoords)
{
    AddPolygonWithHoles (GetPolygonsFromMemoCoords (elemGuid, includeZCoords), os, coordsFieldName, arcsFieldName, holesArrayFieldName, holeCoordsFieldName, holeArcsFieldName, includeZCoords);
}

void AddPolygonWithHolesFromMemoCoords (const API_ElementMemo& memo, GS::ObjectState& os, const GS::String& coordsFieldName, const GS::Optional<GS::String>& arcsFieldName, const GS::String& holesArrayFieldName, const GS::String& holeCoordsFieldName, const GS::Optional<GS::String>& holeArcsFieldName, bool includeZCoords)
{
    AddPolygonWithHoles (GetPolygonsFromMemoCoords (memo, includeZCoords), os, coordsFieldName, arcsFieldName, holesArrayFieldName, holeCoordsFieldName, holeArcsFieldName, includeZCoords);
}

bool GetHoleGeometry (const GS::ObjectState& holeOs, GS::Array<GS::ObjectState>& outCoords, GS::Array<GS::ObjectState>& outArcs)
{
    if (!holeOs.Get ("polygonCoordinates", outCoords) && !holeOs.Get ("polygonOutline", outCoords)) { //support legacy polygonCoordinates key
        return false;
    }
    holeOs.Get ("polygonArcs", outArcs);

    if (!outCoords.IsEmpty () && IsSame2DCoordinate (outCoords.GetFirst (), outCoords.GetLast ())) {
        outCoords.Pop ();
    }
    return true;
}

GS::Optional<GS::UniString> ValidateHoles (const GS::Array<GS::ObjectState>& holes)
{
    for (UIndex holeIndex = 0; holeIndex < holes.GetSize (); ++holeIndex) {
        GS::Array<GS::ObjectState> holeCoords;
        GS::Array<GS::ObjectState> holeArcs;
        if (!GetHoleGeometry (holes[holeIndex], holeCoords, holeArcs)) {
            return GS::UniString::Printf ("Invalid hole at index %d: each hole must be an object with a 'polygonOutline' (or legacy 'polygonCoordinates') coordinate array.", (int) holeIndex);
        }
        if (holeCoords.GetSize () < 3) {
            return GS::UniString::Printf ("Invalid hole at index %d: the hole outline must contain at least 3 coordinates.", (int) holeIndex);
        }
    }
    return {};
}

GS::Array<GS::ObjectState> GetOpenHatchOutline (const GS::Array<GS::ObjectState>& coordinates)
{
    GS::Array<GS::ObjectState> outline = coordinates;
    if (outline.GetSize () > 1 && IsSame2DCoordinate (outline.GetFirst (), outline.GetLast ())) {
        outline.Pop ();
    }
    return outline;
}

// Hatch is a CLOSED polygon (unlike PolyLine): coords[0] dummy is (0,0) not
// (-1,0), and every contour (the main outline, plus each hole) needs its own
// explicit closing vertex duplicating that contour's first point, whose vertexID
// also duplicates that first point's ID. Vertex IDs restart at 1 for EACH contour
// (not continued sequentially across contours) - confirmed live: global numbering
// across contours reproducibly failed with APIERR_BADPOLY for a hatch with holes,
// per-contour numbering works. The holes are expected to be checked by ValidateHoles.
// The outline may repeat its first point at the end, the closed form GetDetailsOfElements
// returns; that point is dropped (GetOpenHatchOutline), as GetHoleGeometry drops it from
// the holes. Arc indices stay valid: an arc ending on the dropped point ends on the
// closing duplicate written below, at the same index.
// Returns false (with poly untouched) when the memo handles could not be allocated.
bool BuildHatchPolygonMemo (const GS::Array<GS::ObjectState>& outlineCoordinates, const GS::Array<GS::ObjectState>& arcs, const GS::Array<GS::ObjectState>& holes, API_Polygon& poly, API_ElementMemo& memo)
{
    const GS::Array<GS::ObjectState> coordinates = GetOpenHatchOutline (outlineCoordinates);

    // Each contour: N unique coords -> N+1 stored coords (with closing duplicate).
    Int32 totalCoords = (Int32) coordinates.GetSize () + 1;
    // Counted as GetPolyArcs reads them, which skips an arc without begIndex, endIndex or arcAngle,
    // so nArcs matches the arcs written below.
    Int32 totalArcs = (Int32) GetPolyArcs (arcs, 0).GetSize ();
    GS::Array<GS::Array<GS::ObjectState>> holeCoordsList;
    GS::Array<GS::Array<GS::ObjectState>> holeArcsList;
    for (const GS::ObjectState& hole : holes) {
        GS::Array<GS::ObjectState> holeCoords, holeArcs;
        if (GetHoleGeometry (hole, holeCoords, holeArcs) && holeCoords.GetSize () >= 3) {
            totalCoords += (Int32) holeCoords.GetSize () + 1;
            totalArcs += (Int32) GetPolyArcs (holeArcs, 0).GetSize ();
            holeCoordsList.Push (holeCoords);
            holeArcsList.Push (holeArcs);
        }
    }
    const Int32 nSubPolys = 1 + (Int32) holeCoordsList.GetSize ();

    memo.coords    = reinterpret_cast<API_Coord**>   (BMAllocateHandle ((totalCoords + 1) * sizeof (API_Coord), ALLOCATE_CLEAR, 0));
    memo.pends     = reinterpret_cast<Int32**>       (BMAllocateHandle ((nSubPolys + 1) * sizeof (Int32), ALLOCATE_CLEAR, 0));
    memo.parcs     = reinterpret_cast<API_PolyArc**> (BMAllocateHandle (totalArcs * sizeof (API_PolyArc), ALLOCATE_CLEAR, 0));
    memo.vertexIDs = reinterpret_cast<UInt32**>      (BMAllocateHandle ((totalCoords + 1) * sizeof (UInt32), ALLOCATE_CLEAR, 0));
    if (memo.coords == nullptr || memo.pends == nullptr || memo.vertexIDs == nullptr || (totalArcs > 0 && memo.parcs == nullptr)) {
        return false;
    }

    Int32 maxContourUnique = (Int32) coordinates.GetSize ();
    for (const auto& hc : holeCoordsList) {
        maxContourUnique = GS::Max (maxContourUnique, (Int32) hc.GetSize ());
    }
    (*memo.coords)[0] = { 0.0, 0.0 };
    (*memo.vertexIDs)[0] = (UInt32) maxContourUnique;
    (*memo.pends)[0] = 0;

    Int32 iCoord = 0;
    Int32 iArc = 0;
    Int32 subPolyIndex = 1;

    auto writeContour = [&] (const GS::Array<GS::ObjectState>& contourCoords, const GS::Array<GS::ObjectState>& contourArcs) {
        const Int32 firstIndex = iCoord + 1;
        const Int32 nUniqueLocal = (Int32) contourCoords.GetSize ();
        for (Int32 i = 0; i < nUniqueLocal; ++i) {
            ++iCoord;
            (*memo.coords)[iCoord] = Get2DCoordinateFromObjectState (contourCoords[i]);
            (*memo.vertexIDs)[iCoord] = (UInt32) (i + 1); // per-contour, restarts at 1
        }
        ++iCoord;
        (*memo.coords)[iCoord] = (*memo.coords)[firstIndex]; // closing duplicate
        (*memo.vertexIDs)[iCoord] = (*memo.vertexIDs)[firstIndex];
        (*memo.pends)[subPolyIndex++] = iCoord;

        if (memo.parcs != nullptr) {
            const GS::Array<API_PolyArc> localArcs = GetPolyArcs (contourArcs, firstIndex);
            for (const API_PolyArc& a : localArcs)
                (*memo.parcs)[iArc++] = a;
        }
    };

    writeContour (coordinates, arcs);
    for (UIndex i = 0; i < holeCoordsList.GetSize (); ++i) {
        writeContour (holeCoordsList[i], holeArcsList[i]);
    }

    poly.nCoords   = totalCoords;
    poly.nSubPolys = nSubPolys;
    poly.nArcs     = totalArcs;
    return true;
}

GS::ObjectState CreateIdObjectState (const GS::String& idFieldName, const API_Guid& guid)
{
    return GS::ObjectState (idFieldName, CreateGuidObjectState (guid));
}

API_Coord3D Get3DCoordinateFromObjectState (const GS::ObjectState& objectState)
{
    API_Coord3D coordinate = {};
    objectState.Get ("x", coordinate.x);
    objectState.Get ("y", coordinate.y);
    objectState.Get ("z", coordinate.z);
    return coordinate;
}

// Archicad keeps a color component as a 16-bit integer, converting the double by truncating
// component * 65535 to unsigned short: a value outside 0...1 wraps around (1.2 became 0.2), and
// k / 65535, which Archicad itself returns, became k - 1 whenever the product came out a hair below k,
// so every write of what a Get read lowered it by 1/65535 (#3429). The value is clamped to 0...1 and
// sent as the nearest 16-bit step plus a quarter step, which truncating and rounding both turn into
// that step; 0 and 1 are sent exactly.
static double ToArchicadColorComponent (double value)
{
    if (!(value > 0.0)) {
        return 0.0;
    }
    if (value >= 1.0) {
        return 1.0;
    }
    const double step = std::round (value * 65535.0);
    if (step <= 0.0) {
        return 0.0;
    }
    if (step >= 65535.0) {
        return 1.0;
    }
    return (step + 0.25) / 65535.0;
}

API_RGBColor GetColorFromObjectState (const GS::ObjectState& objectState)
{
    API_RGBColor color = {};
    objectState.Get ("red", color.f_red);
    objectState.Get ("green", color.f_green);
    objectState.Get ("blue", color.f_blue);
    color.f_red = ToArchicadColorComponent (color.f_red);
    color.f_green = ToArchicadColorComponent (color.f_green);
    color.f_blue = ToArchicadColorComponent (color.f_blue);
    return color;
}

bool GetColor (const GS::ObjectState& objectState, const GS::String& fieldName, API_RGBColor& outColor)
{
    GS::ObjectState colorOS;
    if (!objectState.Get (fieldName, colorOS)) {
        return false;
    }

    outColor = GetColorFromObjectState(colorOS);

    return true;
}

// A list of numbers read with ObjectState::Get<GS::Array<double>> does not convert integer items
// (their bit pattern is taken as a double), so the items are collected one by one.
class DoubleListCollector : public GS::ObjectState::Processor
{
public:
    virtual void IntFound (const GS::String&, Int64 value) override
    {
        values.Push (static_cast<double> (value));
    }

    virtual void UIntFound (const GS::String&, UInt64 value) override
    {
        values.Push (static_cast<double> (value));
    }

    virtual void RealFound (const GS::String&, double value) override
    {
        values.Push (value);
    }

    virtual void BoolFound (const GS::String&, bool) override
    {
        failed = true;
    }

    virtual void StringFound (const GS::String&, const GS::UniString&) override
    {
        failed = true;
    }

    virtual bool ObjectFound (const GS::String&, const GS::ObjectState&) override
    {
        failed = true;
        return false;
    }

    virtual bool ListFound (const GS::String&) override
    {
        return !failed;
    }

    virtual void ListEntered (const GS::String&) override
    {
        if (++depth > 1) {
            failed = true;
        }
    }

    virtual void ListExited (const GS::String&) override
    {
        --depth;
    }

    bool Get (GS::Array<double>& outValues) const
    {
        if (failed) {
            return false;
        }
        outValues = values;
        return true;
    }

private:
    GS::Array<double> values;
    Int32 depth = 0;
    bool failed = false;
};

bool GetDoubleList (const GS::ObjectState& parameters, const char* fieldName, GS::Array<double>& outValues)
{
    if (!parameters.IsList (fieldName)) {
        return false;
    }
    DoubleListCollector collector;
    parameters.Enumerate (fieldName, collector);
    return collector.Get (outValues);
}

Stories GetStories ()
{
    Stories stories;
    API_StoryInfo storyInfo = {};

    GSErrCode err = ACAPI_ProjectSetting_GetStorySettings (&storyInfo);

    if (err == NoError) {
        const short numberOfStories = storyInfo.lastStory - storyInfo.firstStory + 1;
        for (short i = 0; i < numberOfStories; ++i) {
            const Story story = { (*storyInfo.data)[i].index, (*storyInfo.data)[i].level };
            stories.emplace ((*storyInfo.data)[i].index, story);
        }
        BMKillHandle ((GSHandle*) &storyInfo.data);
    }

    return stories;
}

GS::Pair<short, double> GetFloorIndexAndOffset (const double zPos, const Stories& stories)
{
    const Story* storyPtr = nullptr;
    for (const auto& kv : stories) {
        const Story& story = kv.second;
        if (story.level > zPos) {
            break;
        }
        storyPtr = &story;
    }

    if (storyPtr == nullptr) {
        if (stories.empty ()) {
            return { 0, zPos };
        }
        // zPos is below the level of every story: keep the element on the lowest one with a
        // negative offset instead of jumping to story 0 (which may be several stories higher).
        storyPtr = &stories.begin ()->second;
    }

    return { storyPtr->index, zPos - storyPtr->level };
}

double GetZPos (const short floorIndex, const double offset, const Stories& stories)
{
    if (stories.empty ()) {
        return offset;
    }

    auto it = stories.find (floorIndex);
    if (it == stories.end ()) {
        return offset;
    }

    const Story& story = it->second;
    return story.level + offset;
}

GS::Pair<short, double> ResolveFloorIndexAndOffset (const GS::ObjectState& parameters, const char* floorIndexFieldName, const double zPos, const Stories& stories)
{
    short floorIndex = 0;
    if (GetIndexValue (parameters, floorIndexFieldName, floorIndex)) {
        return { floorIndex, zPos - GetZPos (floorIndex, 0.0, stories) };
    }
    return GetFloorIndexAndOffset (zPos, stories);
}

GS::UniString PolylineDrawSegmentModeToString (short drawSegmentMode)
{
    return drawSegmentMode == 1 ? "Continuous" : "SegmentBySegment";
}

bool PolylineDrawSegmentModeFromString (const GS::UniString& str, short& out)
{
    if (str == "SegmentBySegment") {
        out = 0;
        return true;
    }
    if (str == "Continuous") {
        out = 1;
        return true;
    }
    return false;
}

// The names of API_ArrowID, in the order of the enum (the same in every DevKit from AC25).
struct ArrowTypeName {
    API_ArrowID arrowType;
    const char* name;
};

static const ArrowTypeName ArrowTypeNames[] = {
    { APIArr_EmptyCirc,      "EmptyCircle" },
    { APIArr_CrossCircIs,    "CrossCircle" },
    { APIArr_FullCirc,       "FullCircle" },
    { APIArr_SlashLine15,    "SlashLine15" },
    { APIArr_OpenArrow15,    "OpenArrow15" },
    { APIArr_ClosArrow15,    "ClosedArrow15" },
    { APIArr_FullArrow15,    "FullArrow15" },
    { APIArr_SlashLine30,    "SlashLine30" },
    { APIArr_OpenArrow30,    "OpenArrow30" },
    { APIArr_ClosArrow30,    "ClosedArrow30" },
    { APIArr_FullArrow30,    "FullArrow30" },
    { APIArr_SlashLine45,    "SlashLine45" },
    { APIArr_OpenArrow45,    "OpenArrow45" },
    { APIArr_ClosArrow45,    "ClosedArrow45" },
    { APIArr_FullArrow45,    "FullArrow45" },
    { APIArr_SlashLine60,    "SlashLine60" },
    { APIArr_OpenArrow60,    "OpenArrow60" },
    { APIArr_ClosArrow60,    "ClosedArrow60" },
    { APIArr_FullArrow60,    "FullArrow60" },
    { APIArr_SlashLine90,    "SlashLine90" },
    { APIArr_PepitaCirc,     "PepitaCircle" },
    { APIArr_BandArrow,      "BandArrow" },
    { APIArr_HalfArrowCcw15, "HalfArrowCcw15" },
    { APIArr_HalfArrowCw15,  "HalfArrowCw15" },
    { APIArr_HalfArrowCcw30, "HalfArrowCcw30" },
    { APIArr_HalfArrowCw30,  "HalfArrowCw30" },
    { APIArr_HalfArrowCcw45, "HalfArrowCcw45" },
    { APIArr_HalfArrowCw45,  "HalfArrowCw45" },
    { APIArr_HalfArrowCcw60, "HalfArrowCcw60" },
    { APIArr_HalfArrowCw60,  "HalfArrowCw60" },
    { APIArr_SlashLine75,    "SlashLine75" }
};

static GS::UniString ArrowTypeToString (API_ArrowID arrowType)
{
    for (const ArrowTypeName& entry : ArrowTypeNames) {
        if (entry.arrowType == arrowType) {
            return entry.name;
        }
    }
    return GS::UniString::Printf ("%d", (int) arrowType);
}

static bool ArrowTypeFromString (const GS::UniString& str, API_ArrowID& out)
{
    for (const ArrowTypeName& entry : ArrowTypeNames) {
        if (str == entry.name) {
            out = entry.arrowType;
            return true;
        }
    }
    return false;
}

// A size of 0 and a pen of 0 are what Archicad stores for an arrowhead that was never set (a line
// drawn without arrowheads); the commands that write an arrowhead refuse both, so they are left out
// and the answer can be written back as it is (#4125).
static GS::ObjectState CreateLineArrowObjectState (bool visible, API_ArrowID arrowType, double arrowSize, short arrowPen)
{
    GS::ObjectState os (
        "visible", visible,
        "type", ArrowTypeToString (arrowType));
    if (arrowSize > 0.0) {
        os.Add ("size", arrowSize);
    }
    if (arrowPen >= 1 && arrowPen <= 255) {
        os.Add ("pen", arrowPen);
    }
    return os;
}

void AddLineArrowsDetails (GS::ObjectState& os, const LineArrows& arrows)
{
#ifdef ServerMainVers_2900
    os.Add ("startArrow", CreateLineArrowObjectState (arrows.start.arrowVisibility, arrows.start.arrowType, arrows.start.arrowSize, arrows.start.arrowPen));
    os.Add ("endArrow", CreateLineArrowObjectState (arrows.end.arrowVisibility, arrows.end.arrowType, arrows.end.arrowSize, arrows.end.arrowPen));
    os.Add ("linkedArrowAttributes", arrows.linked);
#else
    os.Add ("startArrow", CreateLineArrowObjectState (arrows.data.begArrow, arrows.data.arrowType, arrows.data.arrowSize, arrows.data.arrowPen));
    os.Add ("endArrow", CreateLineArrowObjectState (arrows.data.endArrow, arrows.data.arrowType, arrows.data.arrowSize, arrows.data.arrowPen));
#endif
}

namespace {

// One end's requested values; a given arrow object shows its arrowhead unless visible is false.
struct RequestedLineArrow {
    bool                     given = false;
    bool                     visible = true;
    GS::Optional<API_ArrowID> type;
    GS::Optional<double>     size;
    GS::Optional<short>      pen;
};

}

static GS::Optional<GS::UniString> ReadRequestedLineArrow (const GS::ObjectState& parameters, const char* key, RequestedLineArrow& out)
{
    const GS::ObjectState* arrow = parameters.Get (key);
    if (arrow == nullptr) {
        return {};
    }
    out.given = true;
    arrow->Get ("visible", out.visible);
    GS::UniString typeStr;
    if (arrow->Get ("type", typeStr)) {
        API_ArrowID arrowType = APIArr_EmptyCirc;
        if (!ArrowTypeFromString (typeStr, arrowType)) {
            return GS::UniString::Printf ("%s.type '%T' is not an arrowhead type.", key, typeStr.ToPrintf ());
        }
        out.type = arrowType;
    }
    double size = 0.0;
    if (arrow->Get ("size", size)) {
        if (size <= 0.0) {
            return GS::UniString::Printf ("%s.size must be greater than 0.", key);
        }
        out.size = size;
    }
    Int32 pen = 0;
    if (arrow->Get ("pen", pen)) {
        if (pen < 1 || pen > 255) {
            return GS::UniString::Printf ("%s.pen must be between 1 and 255.", key);
        }
        out.pen = (short) pen;
    }
    return {};
}

GS::Optional<GS::UniString> ApplyLineArrows (const GS::ObjectState& parameters, const LineArrows& arrows, bool& changed)
{
    RequestedLineArrow start;
    RequestedLineArrow end;
    GS::Optional<GS::UniString> error = ReadRequestedLineArrow (parameters, "startArrow", start);
    if (!error.HasValue ()) {
        error = ReadRequestedLineArrow (parameters, "endArrow", end);
    }
    if (error.HasValue ()) {
        return error;
    }
    bool linkedRequested = false;
    const bool linkedGiven = parameters.Get ("linkedArrowAttributes", linkedRequested);
    if (!start.given && !end.given && !linkedGiven) {
        return {};
    }

#ifdef ServerMainVers_2900
    // Linked ends share their size and pen: a size or pen given for one end only applies to both.
    if (linkedGiven && linkedRequested) {
        if (start.size.HasValue () && end.size.HasValue () && start.size.Get () != end.size.Get ()) {
            return GS::UniString ("Linked arrowheads share one size: with linkedArrowAttributes true, startArrow.size and endArrow.size must be the same.");
        }
        if (start.pen.HasValue () && end.pen.HasValue () && start.pen.Get () != end.pen.Get ()) {
            return GS::UniString ("Linked arrowheads share one pen: with linkedArrowAttributes true, startArrow.pen and endArrow.pen must be the same.");
        }
    }

    const auto apply = [] (const RequestedLineArrow& requested, API_ArrowData& data) {
        if (!requested.given) {
            return;
        }
        data.arrowVisibility = requested.visible;
        if (requested.type.HasValue ()) {
            data.arrowType = requested.type.Get ();
        }
        if (requested.size.HasValue ()) {
            data.arrowSize = requested.size.Get ();
        }
        if (requested.pen.HasValue ()) {
            data.arrowPen = requested.pen.Get ();
        }
    };
    apply (start, arrows.start);
    apply (end, arrows.end);
    if (linkedGiven && linkedRequested) {
        // The end that was given a size or pen sets it for both; otherwise the start's is used.
        if (end.size.HasValue () && !start.size.HasValue ()) {
            arrows.start.arrowSize = arrows.end.arrowSize;
        } else {
            arrows.end.arrowSize = arrows.start.arrowSize;
        }
        if (end.pen.HasValue () && !start.pen.HasValue ()) {
            arrows.start.arrowPen = arrows.end.arrowPen;
        } else {
            arrows.end.arrowPen = arrows.start.arrowPen;
        }
        arrows.linked = true;
    } else if (linkedGiven) {
        arrows.linked = false;
    } else if (arrows.start.arrowSize != arrows.end.arrowSize || arrows.start.arrowPen != arrows.end.arrowPen) {
        // Linked ends share their size and pen in Archicad, so ends given different ones are unlinked.
        arrows.linked = false;
    }
#else
    // Both ends always share one size and pen before Archicad 29, so they cannot be unlinked.
    if (linkedGiven && !linkedRequested) {
        return GS::UniString ("Before Archicad 29 both ends of a line always share one arrowhead size and pen: linkedArrowAttributes cannot be false.");
    }
    // Both ends share one type, size and pen before Archicad 29.
    if (start.type.HasValue () && end.type.HasValue () && start.type.Get () != end.type.Get ()) {
        return GS::UniString ("Before Archicad 29 both ends of a line share one arrowhead type: startArrow.type and endArrow.type must be the same.");
    }
    if (start.size.HasValue () && end.size.HasValue () && start.size.Get () != end.size.Get ()) {
        return GS::UniString ("Before Archicad 29 both ends of a line share one arrowhead size: startArrow.size and endArrow.size must be the same.");
    }
    if (start.pen.HasValue () && end.pen.HasValue () && start.pen.Get () != end.pen.Get ()) {
        return GS::UniString ("Before Archicad 29 both ends of a line share one arrowhead pen: startArrow.pen and endArrow.pen must be the same.");
    }
    if (start.given) {
        arrows.data.begArrow = start.visible;
    }
    if (end.given) {
        arrows.data.endArrow = end.visible;
    }
    for (const RequestedLineArrow* requested : { &start, &end }) {
        if (requested->type.HasValue ()) {
            arrows.data.arrowType = requested->type.Get ();
        }
        if (requested->size.HasValue ()) {
            arrows.data.arrowSize = requested->size.Get ();
        }
        if (requested->pen.HasValue ()) {
            arrows.data.arrowPen = requested->pen.Get ();
        }
    }
#endif
    changed = true;
    return {};
}

void SetLineArrowsMask (API_LineType& mask)
{
#ifdef ServerMainVers_2900
    ACAPI_ELEMENT_MASK_SET (mask, API_LineType, startArrowData.arrowType);
    ACAPI_ELEMENT_MASK_SET (mask, API_LineType, startArrowData.arrowVisibility);
    ACAPI_ELEMENT_MASK_SET (mask, API_LineType, startArrowData.arrowPen);
    ACAPI_ELEMENT_MASK_SET (mask, API_LineType, startArrowData.arrowSize);
    ACAPI_ELEMENT_MASK_SET (mask, API_LineType, endArrowData.arrowType);
    ACAPI_ELEMENT_MASK_SET (mask, API_LineType, endArrowData.arrowVisibility);
    ACAPI_ELEMENT_MASK_SET (mask, API_LineType, endArrowData.arrowPen);
    ACAPI_ELEMENT_MASK_SET (mask, API_LineType, endArrowData.arrowSize);
    ACAPI_ELEMENT_MASK_SET (mask, API_LineType, linkedArrowAttributes);
#else
    ACAPI_ELEMENT_MASK_SET (mask, API_LineType, arrowData.arrowType);
    ACAPI_ELEMENT_MASK_SET (mask, API_LineType, arrowData.begArrow);
    ACAPI_ELEMENT_MASK_SET (mask, API_LineType, arrowData.endArrow);
    ACAPI_ELEMENT_MASK_SET (mask, API_LineType, arrowData.arrowPen);
    ACAPI_ELEMENT_MASK_SET (mask, API_LineType, arrowData.arrowSize);
#endif
}

void SetLineArrowsMask (API_PolyLineType& mask)
{
#ifdef ServerMainVers_2900
    ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, startArrowData.arrowType);
    ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, startArrowData.arrowVisibility);
    ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, startArrowData.arrowPen);
    ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, startArrowData.arrowSize);
    ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, endArrowData.arrowType);
    ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, endArrowData.arrowVisibility);
    ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, endArrowData.arrowPen);
    ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, endArrowData.arrowSize);
    ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, linkedArrowAttributes);
#else
    ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, arrowData.arrowType);
    ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, arrowData.begArrow);
    ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, arrowData.endArrow);
    ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, arrowData.arrowPen);
    ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, arrowData.arrowSize);
#endif
}

void SetLineArrowsMask (API_ArcType& mask)
{
#ifdef ServerMainVers_2900
    ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, startArrowData.arrowType);
    ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, startArrowData.arrowVisibility);
    ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, startArrowData.arrowPen);
    ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, startArrowData.arrowSize);
    ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, endArrowData.arrowType);
    ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, endArrowData.arrowVisibility);
    ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, endArrowData.arrowPen);
    ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, endArrowData.arrowSize);
    ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, linkedArrowAttributes);
#else
    ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, arrowData.arrowType);
    ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, arrowData.begArrow);
    ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, arrowData.endArrow);
    ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, arrowData.arrowPen);
    ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, arrowData.arrowSize);
#endif
}

void SetLineArrowsMask (API_SplineType& mask)
{
#ifdef ServerMainVers_2900
    ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, startArrowData.arrowType);
    ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, startArrowData.arrowVisibility);
    ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, startArrowData.arrowPen);
    ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, startArrowData.arrowSize);
    ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, endArrowData.arrowType);
    ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, endArrowData.arrowVisibility);
    ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, endArrowData.arrowPen);
    ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, endArrowData.arrowSize);
    ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, linkedArrowAttributes);
#else
    ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, arrowData.arrowType);
    ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, arrowData.begArrow);
    ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, arrowData.endArrow);
    ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, arrowData.arrowPen);
    ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, arrowData.arrowSize);
#endif
}

namespace {

// Which of the "startArrow"/"endArrow" members and "linkedArrowAttributes" the parameters give.
struct GivenLineArrows {
    struct End {
        bool visible = false;
        bool type = false;
        bool size = false;
        bool pen = false;
    };
    End  start;
    End  end;
    bool linked = false;
};

}

static GivenLineArrows GetGivenLineArrows (const GS::ObjectState& parameters)
{
    GivenLineArrows given;
    const auto readEnd = [&parameters] (const char* key, GivenLineArrows::End& end) {
        const GS::ObjectState* arrow = parameters.Get (key);
        if (arrow != nullptr) {
            // A given arrow object shows its arrowhead unless visible is false.
            end.visible = true;
            end.type = arrow->Contains ("type");
            end.size = arrow->Contains ("size");
            end.pen = arrow->Contains ("pen");
        }
    };
    readEnd ("startArrow", given.start);
    readEnd ("endArrow", given.end);
    given.linked = parameters.Contains ("linkedArrowAttributes");
    return given;
}

// The given arrowhead members of two Line, PolyLine, Arc or Spline structs that differ (T as for
// GetLineArrows). Archicad clears the type, size and pen of an end whose arrowhead is hidden, so
// those are compared only for a shown one (before Archicad 29, when either end is shown).
template <typename T>
static GS::UniString CompareLineArrowMembers (const GivenLineArrows& given, const T& wanted, const T& kept)
{
    GS::UniString differ;
    const auto add = [&differ] (bool isGiven, const char* name, double wantedValue, double keptValue) {
        if (isGiven && std::abs (wantedValue - keptValue) > 1e-6) {
            differ += GS::UniString::Printf ("%s%s is %g, not %g", differ.IsEmpty () ? "" : "; ", name, keptValue, wantedValue);
        }
    };
#ifdef ServerMainVers_2900
    const auto addEnd = [&add] (const GivenLineArrows::End& givenEnd, const char* visible, const char* type, const char* size, const char* pen, const API_ArrowData& wantedData, const API_ArrowData& keptData) {
        add (givenEnd.visible, visible, wantedData.arrowVisibility, keptData.arrowVisibility);
        if (wantedData.arrowVisibility) {
            add (givenEnd.type, type, wantedData.arrowType, keptData.arrowType);
            add (givenEnd.size, size, wantedData.arrowSize, keptData.arrowSize);
            add (givenEnd.pen, pen, wantedData.arrowPen, keptData.arrowPen);
        }
    };
    addEnd (given.start, "startArrow.visible", "startArrow.type", "startArrow.size", "startArrow.pen", wanted.startArrowData, kept.startArrowData);
    addEnd (given.end, "endArrow.visible", "endArrow.type", "endArrow.size", "endArrow.pen", wanted.endArrowData, kept.endArrowData);
    add (given.linked, "linkedArrowAttributes", wanted.linkedArrowAttributes, kept.linkedArrowAttributes);
#else
    add (given.start.visible, "startArrow.visible", wanted.arrowData.begArrow, kept.arrowData.begArrow);
    add (given.end.visible, "endArrow.visible", wanted.arrowData.endArrow, kept.arrowData.endArrow);
    if (wanted.arrowData.begArrow || wanted.arrowData.endArrow) {
        add (given.start.type || given.end.type, "arrowhead type", wanted.arrowData.arrowType, kept.arrowData.arrowType);
        add (given.start.size || given.end.size, "arrowhead size", wanted.arrowData.arrowSize, kept.arrowData.arrowSize);
        add (given.start.pen || given.end.pen, "arrowhead pen", wanted.arrowData.arrowPen, kept.arrowData.arrowPen);
    }
#endif
    return differ;
}

GS::UniString CompareLineArrows (const GS::ObjectState& parameters, const API_Element& wanted, const API_Element& kept)
{
    const GivenLineArrows given = GetGivenLineArrows (parameters);
    switch (GetElemTypeId (wanted.header)) {
        case API_LineID:     return CompareLineArrowMembers (given, wanted.line, kept.line);
        case API_PolyLineID: return CompareLineArrowMembers (given, wanted.polyLine, kept.polyLine);
        case API_ArcID:
        case API_CircleID:   return CompareLineArrowMembers (given, wanted.arc, kept.arc);
        case API_SplineID:   return CompareLineArrowMembers (given, wanted.spline, kept.spline);
        default:             return {};
    }
}

size_t LineFamilyTypeSize (const API_Elem_Head& head)
{
    switch (GetElemTypeId (head)) {
        case API_LineID:     return sizeof (API_LineType);
        case API_PolyLineID: return sizeof (API_PolyLineType);
        case API_ArcID:
        case API_CircleID:   return sizeof (API_ArcType);
        case API_SplineID:   return sizeof (API_SplineType);
        default:             return 0;
    }
}

bool SetSplineBezierDirs (const GS::Array<GS::ObjectState>& handles, API_ElementMemo& memo)
{
    const Int32 nHandles = (Int32) handles.GetSize ();
    memo.bezierDirs = reinterpret_cast<API_SplineDir**> (BMAllocateHandle (nHandles * sizeof (API_SplineDir), ALLOCATE_CLEAR, 0));
    if (memo.bezierDirs == nullptr) {
        return false;
    }
    for (Int32 i = 0; i < nHandles; ++i) {
        API_SplineDir& dir = (*memo.bezierDirs)[i];
        handles[i].Get ("direction", dir.dirAng);
        handles[i].Get ("previousLength", dir.lenPrev);
        handles[i].Get ("nextLength", dir.lenNext);
    }
    return true;
}

GS::UniString GetSplineBezierHandlesNotKept (const API_Guid& splineGuid, const GS::Array<GS::ObjectState>& handles)
{
    API_ElementMemo memo = {};
    const GS::OnExit memoGuard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (splineGuid, &memo, APIMemoMask_All) != NoError || memo.bezierDirs == nullptr) {
        return " bezierHandles (they could not be read back).";
    }
    const Int32 nKept = (Int32) (BMGetHandleSize (reinterpret_cast<GSHandle> (memo.bezierDirs)) / sizeof (API_SplineDir));
    if (nKept != (Int32) handles.GetSize ()) {
        return GS::UniString::Printf (" bezierHandles (it has %d, not %d).", nKept, (Int32) handles.GetSize ());
    }
    constexpr double Eps = 1e-6;
    GS::UniString notKept;
    for (Int32 i = 0; i < nKept; ++i) {
        double direction = 0.0, previousLength = 0.0, nextLength = 0.0;
        handles[i].Get ("direction", direction);
        handles[i].Get ("previousLength", previousLength);
        handles[i].Get ("nextLength", nextLength);
        const API_SplineDir& kept = (*memo.bezierDirs)[i];
        if (!IsSameDirection (kept.dirAng, direction)) {
            notKept += GS::UniString::Printf (" bezierHandles[%d].direction (it is %g, not %g).", i, kept.dirAng, direction);
        }
        if (std::abs (kept.lenPrev - previousLength) > Eps) {
            notKept += GS::UniString::Printf (" bezierHandles[%d].previousLength (it is %g, not %g).", i, kept.lenPrev, previousLength);
        }
        if (std::abs (kept.lenNext - nextLength) > Eps) {
            notKept += GS::UniString::Printf (" bezierHandles[%d].nextLength (it is %g, not %g).", i, kept.lenNext, nextLength);
        }
    }
    return notKept;
}

GS::UniString PutElementBack (const API_Element& original, const API_Element& mask,
                              const API_ElementMemo* originalMemo, UInt64 memoMask,
                              const ElementCompare& compare, const ElementMemoCompare& compareMemo)
{
    API_Element restored = original;
    API_ElementMemo memoCopy = {};
    if (originalMemo != nullptr) {
        memoCopy = *originalMemo;
    }
    GSErrCode err = ACAPI_Element_Change (&restored, const_cast<API_Element*> (&mask),
                                          originalMemo != nullptr ? &memoCopy : nullptr,
                                          originalMemo != nullptr ? memoMask : 0, true);
    if (err != NoError) {
        return GS::UniString::Printf ("Archicad refused to put it back (error %d)", static_cast<int> (err));
    }
    API_Element readBack = {};
    readBack.header.guid = original.header.guid;
    err = ACAPI_Element_Get (&readBack);
    if (err != NoError) {
        return GS::UniString::Printf ("it could not be read back after it was put back (error %d)", static_cast<int> (err));
    }
    GS::UniString differs;
    if (readBack.header.layer != original.header.layer) {
        differs += "layer";
    }
    if (readBack.header.floorInd != original.header.floorInd) {
        differs += differs.IsEmpty () ? "story" : ", story";
    }
    if (compare != nullptr) {
        const GS::UniString fields = compare (original, readBack);
        if (!fields.IsEmpty ()) {
            differs += differs.IsEmpty () ? fields : ", " + fields;
        }
    }
    if (originalMemo != nullptr && memoMask != 0 && compareMemo != nullptr) {
        API_ElementMemo memoBack = {};
        err = ACAPI_Element_GetMemo (original.header.guid, &memoBack, memoMask);
        if (err != NoError) {
            ACAPI_DisposeElemMemoHdls (&memoBack);
            return GS::UniString::Printf ("its memo could not be read back after it was put back (error %d)", static_cast<int> (err));
        }
        const GS::UniString memoFields = compareMemo (*originalMemo, memoBack);
        ACAPI_DisposeElemMemoHdls (&memoBack);
        if (!memoFields.IsEmpty ()) {
            differs += differs.IsEmpty () ? memoFields : ", " + memoFields;
        }
    }
    if (!differs.IsEmpty ()) {
        return "it read back different from before after it was put back (" + differs + ")";
    }
    return {};
}

GS::UniString CompareTypeBytes (const API_Element& before, const API_Element& after, size_t typeSize)
{
    const size_t headSize = sizeof (API_Elem_Head);
    if (typeSize <= headSize) {
        return {};
    }
    return std::memcmp (reinterpret_cast<const char*> (&after) + headSize,
                        reinterpret_cast<const char*> (&before) + headSize, typeSize - headSize) == 0
        ? GS::UniString () : GS::UniString ("its settings");
}

GS::UniString ToolVariationToString (API_ElemVariationID variationID)
{
    const UInt32 v = static_cast<UInt32> (variationID);
    char s[5] = {
        (char) ((v >> 24) & 0xFF),
        (char) ((v >> 16) & 0xFF),
        (char) ((v >> 8) & 0xFF),
        (char) (v & 0xFF),
        0
    };
    return GS::UniString (s);
}



GS::UniString GetElementTypeNonLocalizedName (API_ElemTypeID typeID)
{
    switch (typeID) {
        case API_WallID: return "Wall";
        case API_ColumnID: return "Column";
        case API_BeamID: return "Beam";
        case API_WindowID: return "Window";
        case API_DoorID: return "Door";
        case API_ObjectID: return "Object";
        case API_LampID: return "Lamp";
        case API_SlabID: return "Slab";
        case API_RoofID: return "Roof";
        case API_MeshID: return "Mesh";
        case API_DimensionID: return "Dimension";
        case API_RadialDimensionID: return "RadialDimension";
        case API_LevelDimensionID: return "LevelDimension";
        case API_AngleDimensionID: return "AngleDimension";
        case API_TextID: return "Text";
        case API_LabelID: return "Label";
        case API_ZoneID: return "Zone";
        case API_HatchID: return "Hatch";
        case API_LineID: return "Line";
        case API_PolyLineID: return "PolyLine";
        case API_ArcID: return "Arc";
        case API_CircleID: return "Circle";
        case API_SplineID: return "Spline";
        case API_HotspotID: return "Hotspot";
        case API_CutPlaneID: return "CutPlane";
        case API_CameraID: return "Camera";
        case API_CamSetID: return "CamSet";
        case API_GroupID: return "Group";
        case API_SectElemID: return "SectElem";
        case API_DrawingID: return "Drawing";
        case API_PictureID: return "Picture";
        case API_DetailID: return "Detail";
        case API_ElevationID: return "Elevation";
        case API_InteriorElevationID: return "InteriorElevation";
        case API_WorksheetID: return "Worksheet";
        case API_HotlinkID: return "Hotlink";
        case API_CurtainWallID: return "CurtainWall";
        case API_CurtainWallSegmentID: return "CurtainWallSegment";
        case API_CurtainWallFrameID: return "CurtainWallFrame";
        case API_CurtainWallPanelID: return "CurtainWallPanel";
        case API_CurtainWallJunctionID: return "CurtainWallJunction";
        case API_CurtainWallAccessoryID: return "CurtainWallAccessory";
        case API_ShellID: return "Shell";
        case API_SkylightID: return "Skylight";
        case API_MorphID: return "Morph";
        case API_ChangeMarkerID: return "ChangeMarker";
        case API_StairID: return "Stair";
        case API_RiserID: return "Riser";
        case API_TreadID: return "Tread";
        case API_StairStructureID: return "StairStructure";
        case API_RailingID: return "Railing";
        case API_RailingToprailID: return "RailingToprail";
        case API_RailingHandrailID: return "RailingHandrail";
        case API_RailingRailID: return "RailingRail";
        case API_RailingPostID: return "RailingPost";
        case API_RailingInnerPostID: return "RailingInnerPost";
        case API_RailingBalusterID: return "RailingBaluster";
        case API_RailingPanelID: return "RailingPanel";
        case API_RailingSegmentID: return "RailingSegment";
        case API_RailingNodeID: return "RailingNode";
        case API_RailingBalusterSetID: return "RailingBalusterSet";
        case API_RailingPatternID: return "RailingPattern";
        case API_RailingToprailEndID: return "RailingToprailEnd";
        case API_RailingHandrailEndID: return "RailingHandrailEnd";
        case API_RailingRailEndID: return "RailingRailEnd";
        case API_RailingToprailConnectionID: return "RailingToprailConnection";
        case API_RailingHandrailConnectionID: return "RailingHandrailConnection";
        case API_RailingRailConnectionID: return "RailingRailConnection";
        case API_RailingEndFinishID: return "RailingEndFinish";
        case API_BeamSegmentID: return "BeamSegment";
        case API_ColumnSegmentID: return "ColumnSegment";
        case API_OpeningID: return "Opening";
        default: return "Unknown";
    }
}

GS::UniString GetElementTypeNonLocalizedName (const API_Elem_Head& header, API_ElemTypeID typeID)
{
#ifdef ServerMainVers_2800
    if (typeID == API_ExternalElemID) {
        const GS::UniString mepTypeName = GetMEPElementTypeNameOfClassId (header.type.classID);
        if (!mepTypeName.IsEmpty ()) {
            return mepTypeName;
        }
    }
#else
    UNUSED_PARAMETER (header);
#endif
    return GetElementTypeNonLocalizedName (typeID);
}

API_ElemTypeID GetElementTypeFromNonLocalizedName (const GS::UniString& typeStr)
{
    if (typeStr == "Wall") return API_WallID;
    if (typeStr == "Column") return API_ColumnID;
    if (typeStr == "Beam") return API_BeamID;
    if (typeStr == "Window") return API_WindowID;
    if (typeStr == "Door") return API_DoorID;
    if (typeStr == "Object") return API_ObjectID;
    if (typeStr == "Lamp") return API_LampID;
    if (typeStr == "Slab") return API_SlabID;
    if (typeStr == "Roof") return API_RoofID;
    if (typeStr == "Mesh") return API_MeshID;
    if (typeStr == "Dimension") return API_DimensionID;
    if (typeStr == "RadialDimension") return API_RadialDimensionID;
    if (typeStr == "LevelDimension") return API_LevelDimensionID;
    if (typeStr == "AngleDimension") return API_AngleDimensionID;
    if (typeStr == "Text") return API_TextID;
    if (typeStr == "Label") return API_LabelID;
    if (typeStr == "Zone") return API_ZoneID;
    if (typeStr == "Hatch") return API_HatchID;
    if (typeStr == "Line") return API_LineID;
    if (typeStr == "PolyLine") return API_PolyLineID;
    if (typeStr == "Arc") return API_ArcID;
    if (typeStr == "Circle") return API_CircleID;
    if (typeStr == "Spline") return API_SplineID;
    if (typeStr == "Hotspot") return API_HotspotID;
    if (typeStr == "CutPlane") return API_CutPlaneID;
    if (typeStr == "Camera") return API_CameraID;
    if (typeStr == "CamSet") return API_CamSetID;
    if (typeStr == "Group") return API_GroupID;
    if (typeStr == "SectElem") return API_SectElemID;
    if (typeStr == "Drawing") return API_DrawingID;
    if (typeStr == "Picture") return API_PictureID;
    if (typeStr == "Detail") return API_DetailID;
    if (typeStr == "Elevation") return API_ElevationID;
    if (typeStr == "InteriorElevation") return API_InteriorElevationID;
    if (typeStr == "Worksheet") return API_WorksheetID;
    if (typeStr == "Hotlink") return API_HotlinkID;
    if (typeStr == "CurtainWall") return API_CurtainWallID;
    if (typeStr == "CurtainWallSegment") return API_CurtainWallSegmentID;
    if (typeStr == "CurtainWallFrame") return API_CurtainWallFrameID;
    if (typeStr == "CurtainWallPanel") return API_CurtainWallPanelID;
    if (typeStr == "CurtainWallJunction") return API_CurtainWallJunctionID;
    if (typeStr == "CurtainWallAccessory") return API_CurtainWallAccessoryID;
    if (typeStr == "Shell") return API_ShellID;
    if (typeStr == "Skylight") return API_SkylightID;
    if (typeStr == "Morph") return API_MorphID;
    if (typeStr == "ChangeMarker") return API_ChangeMarkerID;
    if (typeStr == "Stair") return API_StairID;
    if (typeStr == "Riser") return API_RiserID;
    if (typeStr == "Tread") return API_TreadID;
    if (typeStr == "StairStructure") return API_StairStructureID;
    if (typeStr == "Railing") return API_RailingID;
    if (typeStr == "RailingToprail") return API_RailingToprailID;
    if (typeStr == "RailingHandrail") return API_RailingHandrailID;
    if (typeStr == "RailingRail") return API_RailingRailID;
    if (typeStr == "RailingPost") return API_RailingPostID;
    if (typeStr == "RailingInnerPost") return API_RailingInnerPostID;
    if (typeStr == "RailingBaluster") return API_RailingBalusterID;
    if (typeStr == "RailingPanel") return API_RailingPanelID;
    if (typeStr == "RailingSegment") return API_RailingSegmentID;
    if (typeStr == "RailingNode") return API_RailingNodeID;
    if (typeStr == "RailingBalusterSet") return API_RailingBalusterSetID;
    if (typeStr == "RailingPattern") return API_RailingPatternID;
    if (typeStr == "RailingToprailEnd") return API_RailingToprailEndID;
    if (typeStr == "RailingHandrailEnd") return API_RailingHandrailEndID;
    if (typeStr == "RailingRailEnd") return API_RailingRailEndID;
    if (typeStr == "RailingToprailConnection") return API_RailingToprailConnectionID;
    if (typeStr == "RailingHandrailConnection") return API_RailingHandrailConnectionID;
    if (typeStr == "RailingRailConnection") return API_RailingRailConnectionID;
    if (typeStr == "RailingEndFinish") return API_RailingEndFinishID;
    if (typeStr == "BeamSegment") return API_BeamSegmentID;
    if (typeStr == "ColumnSegment") return API_ColumnSegmentID;
    if (typeStr == "Opening") return API_OpeningID;
    return API_ZombieElemID;
}

GS::Optional<GS::UniString> ElementTypeFloorLayerFilter::Read (const GS::ObjectState& os)
{
    GS::Array<GS::UniString> typeNames;
    if (os.Get ("types", typeNames)) {
        for (const GS::UniString& typeName : typeNames) {
            const API_ElemTypeID typeId = GetElementTypeFromNonLocalizedName (typeName);
            if (typeId == API_ZombieElemID) {
                return GS::UniString ("Unknown element type in types: ") + typeName;
            }
            types.Push (typeId);
        }
    }
    os.Get ("floorIndices", floorIndices);
    os.Get ("layerIndices", layerIndices);
    return {};
}

bool ElementTypeFloorLayerFilter::Matches (const API_Elem_Head& header) const
{
    return (types.IsEmpty () || types.Contains (GetElemTypeId (header))) &&
        (floorIndices.IsEmpty () || floorIndices.Contains (header.floorInd)) &&
        (layerIndices.IsEmpty () || layerIndices.Contains (GetAttributeIndex (header.layer)));
}

API_Guid GetParentElemOfSectElem (const API_Guid& elemGuid)
{
    API_Element element = {};
    element.header.guid = elemGuid;
    if (ACAPI_Element_GetHeader (&element.header) != NoError ||
        GetElemTypeId (element.header) != API_SectElemID ||
        ACAPI_Element_Get (&element) != NoError) {
        return elemGuid;
    }
    return element.sectElem.parentGuid;
}

GS::Array<GSIndex> GetPivotEdgeIndices (const API_ElementMemo& memo)
{
    GS::Array<GSIndex> indices;
    if (memo.pivotPolyEdges == nullptr || memo.additionalPolyCoords == nullptr) {
        return indices;
    }
    const GSSize nCoords = BMhGetSize (reinterpret_cast<GSHandle> (memo.additionalPolyCoords)) / sizeof (API_Coord);
    const GSSize nEdges = BMGetPtrSize (reinterpret_cast<GSPtr> (memo.pivotPolyEdges)) / sizeof (API_PivotPolyEdgeData);
    const GSSize nPends = memo.additionalPolyPends == nullptr ? 0 : BMhGetSize (reinterpret_cast<GSHandle> (memo.additionalPolyPends)) / sizeof (Int32);
    GSIndex iPend = 1;
    for (GSIndex i = 1; i < nCoords - 1 && i < nEdges; ++i) {
        if (iPend < nPends && (*memo.additionalPolyPends)[iPend] == i) {
            ++iPend;
            continue;
        }
        indices.Push (i);
    }
    return indices;
}

short ParseAnchorPointString (const GS::UniString& anchorPoint)
{
    return static_cast<short> (AnchorIdFromString (anchorPoint));
}

API_Guid GetAttributeGuidFromIndex (API_AttrTypeID typeID, API_AttributeIndex index)
{
    API_Attribute attr = {};
    attr.header.typeID = typeID;
    attr.header.index = index;

    if (ACAPI_Attribute_Get (&attr) != NoError) {
        return APINULLGuid;
    }
    DisposeAttribute (attr);

    return attr.header.guid;
}

API_Attr_Head GetAttributeHeadFromGuid (API_Guid guid)
{
    API_Attr_Head attrHead = {};
    attrHead.guid = guid;

    if (ACAPI_Attribute_Search (&attrHead) != NoError) {
        attrHead.typeID = API_ZombieAttrID;
        attrHead.index = ACAPI_CreateAttributeIndex (-1);
    }

    return attrHead;
}

API_AttributeIndex GetAttributeIndexFromGuid (API_AttrTypeID typeID, API_Guid guid)
{
    API_Attribute attr = {};
    attr.header.typeID = typeID;
    attr.header.guid = guid;

    if (ACAPI_Attribute_Get (&attr) != NoError) {
        return ACAPI_CreateAttributeIndex (-1);
    }
    DisposeAttribute (attr);

    return attr.header.index;
}

static const char* ColumnVeneerTypeToString (API_VeneerTypeID venType)
{
    switch (venType) {
        case APIVeneer_Finish: return "Finish";
        case APIVeneer_Other:  return "Other";
        case APIVeneer_Core:
        default:               return "Core";
    }
}

GS::ObjectState CreateColumnVeneerObjectState (const API_ColumnSegmentType& segment)
{
    GS::ObjectState veneer;
    veneer.Add ("type", ColumnVeneerTypeToString (segment.venType));
    veneer.Add ("thickness", segment.venThick);
    if (segment.assemblySegmentData.modelElemStructureType == API_BasicStructure) {
        veneer.Add ("buildingMaterialId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_BuildingMaterialID, segment.venBuildingMaterial)));
    }
    return veneer;
}

GS::Optional<GS::UniString> ApplyColumnVeneer (const GS::ObjectState& veneer, API_ColumnSegmentType& segment)
{
    API_VeneerTypeID venType = segment.venType;
    GS::UniString typeStr;
    if (veneer.Get ("type", typeStr)) {
        if (typeStr == "Core") {
            venType = APIVeneer_Core;
        } else if (typeStr == "Finish") {
            venType = APIVeneer_Finish;
        } else if (typeStr == "Other") {
            venType = APIVeneer_Other;
        } else {
            return GS::UniString ("Unknown veneer type '") + typeStr + "': use Core, Finish or Other.";
        }
    }

    API_AttributeIndex venBuildingMaterial = segment.venBuildingMaterial;
    const GS::ObjectState* buildingMaterialIdOs = veneer.Get ("buildingMaterialId");
    if (buildingMaterialIdOs != nullptr) {
        venBuildingMaterial = GetAttributeIndexFromGuid (API_BuildingMaterialID, GetGuidFromObjectState (*buildingMaterialIdOs));
        if (venBuildingMaterial == ACAPI_CreateAttributeIndex (-1)) {
            return GS::UniString ("The veneer buildingMaterialId does not refer to an existing building material.");
        }
    }

    segment.venType = venType;
    segment.venBuildingMaterial = venBuildingMaterial;
    double thickness = segment.venThick;
    if (veneer.Get ("thickness", thickness)) {
        segment.venThick = thickness;
    }
    return GS::NoValue;
}

GS::Optional<GS::UniString> GetFontNameFromIndex (short fontIndex)
{
    // The legacy 8-bit name field loses characters; Archicad hands out the real Unicode name
    // through uniStringNamePtr, which has to point at storage before the Get call (the
    // same way GetAttributeName in AttributeCommands.cpp reads attribute names).
    GS::UniString name;
#ifdef ServerMainVers_2700
    // From Archicad 27 fonts are no attributes; they have their own API, indexed from 1.
    API_FontType font = {};
    font.head.index = fontIndex;
    font.head.uniStringNamePtr = &name;

    if (ACAPI_Font_GetFont (font) != NoError) {
        return GS::NoValue;
    }
#else
    API_Attribute attr = {};
    attr.header.typeID = API_FontID;
    attr.header.index = ACAPI_CreateAttributeIndex (fontIndex);
    attr.header.uniStringNamePtr = &name;

    if (ACAPI_Attribute_Get (&attr) != NoError) {
        return GS::NoValue;
    }
#endif

    return name;
}

static bool IsFontAddedBySearch (short fontIndex);

GS::Optional<short> GetFontIndexFromName (const GS::UniString& fontName)
{
    GS::Array<short> fontIndices;
#ifdef ServerMainVers_2700
    const Int32 fontNum = ACAPI_Font_GetFontNum ();
    for (Int32 fontIndex = 1; fontIndex <= fontNum; ++fontIndex) {
        fontIndices.Push (static_cast<short> (fontIndex));
    }
#else
    GS::Array<API_Attribute> fonts;
    ACAPI_Attribute_GetAttributesByType (API_FontID, fonts);
    for (const API_Attribute& font : fonts) {
        fontIndices.Push (static_cast<short> (GetAttributeIndex (font.header.index)));
    }
#endif

    GS::Optional<short> caseInsensitiveMatch;
    for (const short fontIndex : fontIndices) {
        const GS::Optional<GS::UniString> name = GetFontNameFromIndex (fontIndex);
        if (!name.HasValue () || IsFontAddedBySearch (fontIndex)) {
            continue;
        }
        if (*name == fontName) {
            return fontIndex;
        }
        if (!caseInsensitiveMatch.HasValue () && name->Compare (fontName, CaseInsensitive) == GS::UniString::Equal) {
            caseInsensitiveMatch = fontIndex;
        }
    }

    if (caseInsensitiveMatch.HasValue ()) {
        return caseInsensitiveMatch;
    }

    // Last, Archicad's own font search, as GetFontsByName uses: it also resolves a family name
    // ("Century Gothic") to the font Archicad lists with its script ("Century Gothic Western", or
    // "Century Gothic Occidental" in Spanish), so scripts need not know the language's suffix
    // (issue #1824).
    return SearchLoadedFont (fontName);
}

static Int32 GetLoadedFontCount ()
{
#ifdef ServerMainVers_2700
    return ACAPI_Font_GetFontNum ();
#else
    API_AttributeIndex count = 0;
    if (ACAPI_Attribute_GetNum (API_FontID, &count) != NoError) {
        return 0;
    }
    return static_cast<Int32> (count);
#endif
}

// The fonts Archicad's search added to the font list for a name no font has, with the name they
// got: a later search for that name finds them as if they were loaded (#2839, Archicad 30).
static std::map<short, GS::UniString>& FontsAddedBySearch ()
{
    static std::map<short, GS::UniString> fonts;
    return fonts;
}

static bool IsFontAddedBySearch (short fontIndex)
{
    const std::map<short, GS::UniString>& fonts = FontsAddedBySearch ();
    const auto found = fonts.find (fontIndex);
    if (found == fonts.end ()) {
        return false;
    }
    const GS::Optional<GS::UniString> name = GetFontNameFromIndex (fontIndex);
    return name.HasValue () && *name == found->second;
}

GS::Optional<short> SearchLoadedFont (const GS::UniString& fontName)
{
    // Fonts are their own API from Archicad 27 and attributes (API_FontID) before.
    const Int32 loadedFontCount = GetLoadedFontCount ();
    GS::UniString nameToSearch = fontName;
#ifdef ServerMainVers_2700
    API_FontType font = {};
    font.head.uniStringNamePtr = &nameToSearch;
    if (ACAPI_Font_SearchFont (font) != NoError) {
        return GS::NoValue;
    }
    const short foundIndex = static_cast<short> (font.head.index);
#else
    API_Attr_Head attrHead = {};
    attrHead.typeID = API_FontID;
    attrHead.uniStringNamePtr = &nameToSearch;
    if (ACAPI_Attribute_Search (&attrHead) != NoError) {
        return GS::NoValue;
    }
    const short foundIndex = static_cast<short> (GetAttributeIndex (attrHead.index));
#endif

    // Only an index of a font that was loaded before the search is returned: on Archicad 26 and 28
    // (German) a name no font has was answered with NoError and a new index (1907, 1908), as if
    // the search had added the font to the list (#2470).
    // Archicad 30 keeps the added font in the list, so it is remembered and refused again later.
    if (foundIndex > loadedFontCount) {
        const GS::Optional<GS::UniString> addedName = GetFontNameFromIndex (foundIndex);
        if (addedName.HasValue ()) {
            FontsAddedBySearch ()[foundIndex] = *addedName;
        }
        return GS::NoValue;
    }
    if (foundIndex < 1 || !GetFontNameFromIndex (foundIndex).HasValue () || IsFontAddedBySearch (foundIndex)) {
        return GS::NoValue;
    }
    return foundIndex;
}

const DatabaseIdResolver& DatabaseIdResolver::Instance ()
{
    static DatabaseIdResolver instance;
    return instance;
}

API_Guid DatabaseIdResolver::GetIdOfDatabase (const API_DatabaseInfo& database) const
{
    if (databaseTypeToIdTable.ContainsLeftKey (database.typeID)) {
        return databaseTypeToIdTable.GetRight (database.typeID);
    }
    return database.databaseUnId.elemSetId;
}

API_DatabaseInfo DatabaseIdResolver::GetDatabaseWithId (const API_Guid& id) const
{
    API_DatabaseInfo db = {};
    if (databaseTypeToIdTable.ContainsRightKey (id)) {
        db.typeID = databaseTypeToIdTable.GetLeft (id);
    } else {
        db.databaseUnId.elemSetId = id;
    }
    return db;
}

DatabaseIdResolver::DatabaseIdResolver ()
    : databaseTypeToIdTable ({
        {APIWind_FloorPlanID, APIGuidFromString ("d5d16dd4-093f-4674-895d-410d634d8c7e")},
        {APIWind_3DModelID, APIGuidFromString ("f6a45617-c97c-44c8-9b98-25dbf98c35f3")}
    })
{
}

GSErrCode ExecuteActionForEachDatabase (
    const GS::Array<API_Guid>& databaseIds,
    const std::function<GSErrCode ()>& action,
    const std::function<void ()>& actionSuccess,
    const std::function<void (GSErrCode, const GS::UniString&)>& actionFailure)
{
    API_DatabaseInfo startingDatabase;
    GSErrCode err = ACAPI_Database_GetCurrentDatabase (&startingDatabase);
    if (err != NoError) {
        return err;
    }
    for (const API_Guid databaseId : databaseIds) {
        API_DatabaseInfo targetDbInfo = DatabaseIdResolver::Instance ().GetDatabaseWithId (databaseId);
        err = ACAPI_Window_GetDatabaseInfo (&targetDbInfo);
        if (err != NoError) {
            actionFailure (err, "Failed to get database info");
            continue;
        }
        err = ACAPI_Database_ChangeCurrentDatabase (&targetDbInfo);
        if (err != NoError) {
            actionFailure (err, "Failed to switch to database");
            continue;
        }
        err = action ();
        if (err == NoError) {
            actionSuccess ();
        }
        else {
            actionFailure (err, "Failed to execute command for this database.");
        }
    }

    return ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
}

GS::ObjectState ExecuteForEachIdInList (
    const GS::ObjectState& parameters,
    const char* listFieldName,
    const char* idFieldName,
    const GS::UniString& undoName,
    const std::function<GS::ObjectState (const API_Guid&)>& perItem,
    bool dryRun)
{
    GS::Array<GS::ObjectState> items;
    parameters.Get (listFieldName, items);

    GS::ObjectState response;
    AddDryRunField (response, dryRun);
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    bool itemsVisited = false;
    const auto forEachItem = [&] () -> GSErrCode {
        itemsVisited = true;
        for (const GS::ObjectState& item : items) {
            const GS::ObjectState* id = item.Get (idFieldName);
            if (id == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString (idFieldName) + " is missing"));
                continue;
            }

            executionResults (perItem (GetGuidFromObjectState (*id)));
        }

        return NoError;
    };

    // A dry run makes the same checks item by item, but outside an undoable command, so nothing
    // can be written and no undo step is made; perItem itself must not write on a dry run.
    if (dryRun) {
        forEachItem ();
    } else {
        const GSErrCode err = CallUndoableCommand (undoName, forEachItem);
        if (err != NoError && !itemsVisited) {
            // Archicad did not start the undoable command, so no item was handled: an empty
            // executionResults list would read as if nothing had been asked.
            return CreateErrorResponse (err, "Archicad did not start the undoable command, so nothing was changed.");
        }
    }

    return response;
}

void GetDetailMarkerNameAndId (const API_Element& element, GS::UniString& name, GS::UniString& id)
{
    name = GS::UniString (element.detail.detailName);
    id = GS::UniString (element.detail.detailIdStr);

    API_DatabaseInfo databaseInfo = {};
    databaseInfo.typeID = GetElemTypeId (element.header) == API_WorksheetID ? APIWind_WorksheetID : APIWind_DetailID;
    databaseInfo.databaseUnId = element.detail.databaseID;
    if (ACAPI_Window_GetDatabaseInfo (&databaseInfo) == NoError) {
        name = GS::UniString (databaseInfo.name);
        id = GS::UniString (databaseInfo.ref);
    }
}

GS::Optional<API_Guid> FindProjectMapItemOfWorksheetOrDetail (const API_DatabaseInfo& database)
{
    API_NavigatorItem filterItem = {};
    if (database.typeID == APIWind_WorksheetID) {
        filterItem.itemType = API_WorksheetDrawingNavItem;
    } else if (database.typeID == APIWind_DetailID) {
        filterItem.itemType = API_DetailDrawingNavItem;
    } else if (database.typeID == APIWind_DocumentFrom3DID) {
        filterItem.itemType = API_DocumentFrom3DNavItem;
    } else {
        return {};
    }
    filterItem.mapId           = API_ProjectMap;
    filterItem.db.databaseUnId = database.databaseUnId;

    GS::Array<API_NavigatorItem> results;
    if (ACAPI_Navigator_SearchNavigatorItem (&filterItem, &results) != NoError) {
        return {};
    }
    for (const API_NavigatorItem& result : results) {
        if (result.itemType == filterItem.itemType) {
            return result.guid;
        }
    }
    return {};
}

GSErrCode ChangeCurrentDatabaseTo (const API_Guid& databaseId)
{
    API_DatabaseInfo database = DatabaseIdResolver::Instance ().GetDatabaseWithId (databaseId);
    GSErrCode err = ACAPI_Window_GetDatabaseInfo (&database);
    if (err != NoError) {
        return err;
    }
    return ACAPI_Database_ChangeCurrentDatabase (&database);
}

bool OpenDatabaseIfNeverOpened (const API_Guid& databaseId)
{
    API_DatabaseInfo startingDatabase = {};
    if (ACAPI_Database_GetCurrentDatabase (&startingDatabase) != NoError) {
        return false;
    }
    const GSErrCode err = ChangeCurrentDatabaseTo (databaseId);
    ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
    if (err != APIERR_BADDATABASE) {
        return false;
    }
    const API_DatabaseInfo resolvedDatabase = DatabaseIdResolver::Instance ().GetDatabaseWithId (databaseId);
    API_DatabaseInfo database = resolvedDatabase;
    bool resolved = ACAPI_Window_GetDatabaseInfo (&database) == NoError;
    if (!resolved && resolvedDatabase.typeID == API_ZombieWindowID) {
        // #3159: the database of a section, elevation or interior elevation whose window was never
        // opened is not found from its id alone (APIERR_BADDATABASE), only with its type given,
        // as ChangeWindow does with the windowType.
        for (const API_WindowTypeID typeID : { APIWind_SectionID, APIWind_ElevationID, APIWind_InteriorElevationID }) {
            database = resolvedDatabase;
            database.typeID = typeID;
            if (ACAPI_Window_GetDatabaseInfo (&database) == NoError) {
                resolved = true;
                break;
            }
        }
    }
    if (!resolved) {
        return false;
    }
    const GS::Optional<API_Guid> projectMapItem = FindProjectMapItemOfWorksheetOrDetail (database);
    if (projectMapItem.HasValue ()) {
        const GS::UniString guidStr = APIGuidToString (projectMapItem.Get ());
        return ACAPI_View_GoToView (guidStr.ToCStr ().Get ()) == NoError;
    }
    // #3159: any other database whose window was never opened (a section or an elevation just
    // made by CreateSections or by hand) gets one when its window is opened, as ChangeWindow does.
    if (database.typeID == APIWind_SectionID || database.typeID == APIWind_ElevationID || database.typeID == APIWind_InteriorElevationID) {
        return ACAPI_Window_ChangeWindow (&database) == NoError;
    }
    return false;
}

void OpenDatabasesIfNeverOpened (const GS::Array<API_Guid>& databaseIds)
{
    API_WindowInfo startingWindow = {};
    const bool hasStartingWindow = ACAPI_Window_GetCurrentWindow (&startingWindow) == NoError;
    bool openedWindow = false;
    for (const API_Guid& databaseId : databaseIds) {
        openedWindow = OpenDatabaseIfNeverOpened (databaseId) || openedWindow;
    }
    if (openedWindow && hasStartingWindow) {
        ACAPI_Database_ChangeCurrentDatabase (&startingWindow);
        ACAPI_Window_ChangeWindow (&startingWindow);
    }
}

bool ChangeToScannedDatabase (const API_DatabaseInfo& database, GS::Array<GS::UniString>& warnings)
{
    API_DatabaseInfo current = database;
    const GSErrCode err = ACAPI_Database_ChangeCurrentDatabase (&current);
    if (err == NoError) {
        return true;
    }
    if (err != APIERR_BADDATABASE) {
        warnings.Push (GS::UniString::Printf ("The view or layout database '%T' could not be opened (error %d), so its elements were not checked.", GS::UniString (database.name).ToPrintf (), (int) err));
    }
    return false;
}

bool LoadElementHeaderByGuid (const API_Guid& elementGuid, API_Elem_Head& elementHeader)
{
    elementHeader = {};
    elementHeader.guid = elementGuid;
    return ACAPI_Element_GetHeader (&elementHeader) == NoError;
}

bool DoesElementExist (const API_Guid& elementGuid, API_ElemTypeID expectedTypeId)
{
    API_Elem_Head header = {};
    if (!LoadElementHeaderByGuid (elementGuid, header)) {
        return false;
    }
    return GetElemTypeId (header) == expectedTypeId;
}

GSErrCode GetLayerChangeError (const API_AttributeIndex& layer, GS::UniString& reason)
{
    API_Attribute layerAttr = {};
    layerAttr.header.typeID = API_LayerID;
    layerAttr.header.index = layer;
    if (ACAPI_Attribute_Get (&layerAttr) != NoError) {
        return NoError;
    }
    if ((layerAttr.header.flags & APILay_Locked) != 0) {
        reason = "its layer is locked";
        return APIERR_LOCKEDLAY;
    }
    if ((layerAttr.header.flags & APILay_Hidden) != 0) {
        reason = "its layer is hidden";
        return APIERR_HIDDENLAY;
    }
    return NoError;
}

GS::Optional<GS::ObjectState> GetMissingDefaultLayerError (const API_Elem_Head& header, const GS::ObjectState* item, bool takesLayerIndex)
{
    Int32 requestedLayer = 0;
    if (takesLayerIndex && item != nullptr && item->Get ("layerIndex", requestedLayer) && requestedLayer > 0) {
        return GS::NoValue;
    }
    // Layer 0 is no layer: some defaults leave it so (windows and doors before they are placed),
    // and Archicad then picks the layer itself, as it did before #3738.
    const Int32 layer = GetAttributeIndex (header.layer);
    if (layer == 0 || AttributeIndexExists (API_LayerID, layer)) {
        return GS::NoValue;
    }
    const GS::UniString typeName = GetElementTypeNonLocalizedName (GetElemTypeId (header));
    GS::UniString favoriteName;
    const bool hasFavorite = item != nullptr && item->Get ("favoriteName", favoriteName) && !favoriteName.IsEmpty ();
    const GS::UniString source = hasFavorite ? "the favorite '" + favoriteName + "'" : "the " + typeName + " tool defaults";
    GS::UniString message = "Failed to create new " + typeName + GS::UniString::Printf (": its layer %d (header.layer, from ", static_cast<int> (layer)) +
        source + ") is not in this project, so it was not created.";
    if (takesLayerIndex) {
        message += " Pass layerIndex to place it on a layer of the project.";
    } else {
        message += " Put " + source + " on a layer of the project (SetLayerOfElementDefaults for the tool defaults).";
    }
    return CreateErrorResponse (APIERR_BADINDEX, message);
}


// Inverts the affine transformation of a 3x4 API_Tranmat (rotation/scale part plus translation).
bool InvertTranmat (const API_Tranmat& tranmat, API_Tranmat& inverse)
{
    const double* m = tranmat.tmx;
    const double c00 = m[5] * m[10] - m[6] * m[9];
    const double c01 = m[6] * m[8] - m[4] * m[10];
    const double c02 = m[4] * m[9] - m[5] * m[8];
    const double det = m[0] * c00 + m[1] * c01 + m[2] * c02;
    if (std::fabs (det) < 1e-12) {
        return false;
    }

    double* r = inverse.tmx;
    r[0]  = c00 / det;
    r[1]  = (m[2] * m[9] - m[1] * m[10]) / det;
    r[2]  = (m[1] * m[6] - m[2] * m[5]) / det;
    r[4]  = c01 / det;
    r[5]  = (m[0] * m[10] - m[2] * m[8]) / det;
    r[6]  = (m[2] * m[4] - m[0] * m[6]) / det;
    r[8]  = c02 / det;
    r[9]  = (m[1] * m[8] - m[0] * m[9]) / det;
    r[10] = (m[0] * m[5] - m[1] * m[4]) / det;

    r[3]  = -(r[0] * m[3] + r[1] * m[7] + r[2] * m[11]);
    r[7]  = -(r[4] * m[3] + r[5] * m[7] + r[6] * m[11]);
    r[11] = -(r[8] * m[3] + r[9] * m[7] + r[10] * m[11]);
    return true;
}


API_Tranmat CreateHotlinkTransformation (const API_Coord3D& origin, double rotationAngle, bool mirrored)
{
    API_Tranmat transformation = {};
    const double co = std::cos (rotationAngle);
    const double si = std::sin (rotationAngle);
    const double mx = mirrored ? -1.0 : 1.0;

    transformation.tmx[0]  = co * mx;
    transformation.tmx[1]  = -si;
    transformation.tmx[2]  = 0.0;
    transformation.tmx[3]  = origin.x;

    transformation.tmx[4]  = si * mx;
    transformation.tmx[5]  = co;
    transformation.tmx[6]  = 0.0;
    transformation.tmx[7]  = origin.y;

    transformation.tmx[8]  = 0.0;
    transformation.tmx[9]  = 0.0;
    transformation.tmx[10] = 1.0;
    transformation.tmx[11] = origin.z;

    return transformation;
}

void DecomposeHotlinkTransformation (const API_Tranmat& transformation, API_Coord3D& origin, double& rotationAngle, bool& mirrored)
{
    origin = { transformation.tmx[3], transformation.tmx[7], transformation.tmx[11] };
    // The image of the local Y axis is the second column, (-sin, cos), and a
    // mirror of the local X axis leaves it alone - so the angle reads off it
    // regardless of mirroring, and the mirror reads off the determinant.
    rotationAngle = std::atan2 (-transformation.tmx[1], transformation.tmx[5]);
    const double det = transformation.tmx[0] * transformation.tmx[5] - transformation.tmx[1] * transformation.tmx[4];
    mirrored = det < 0.0;
}

GSErrCode GetElementId (const API_Guid& elementGuid, GS::UniString& id)
{
    if (ACAPI_Element_GetElementInfoString (&elementGuid, &id) == NoError) {
        return NoError;
    }
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    const GSErrCode err = ACAPI_Element_GetMemo (elementGuid, &memo, APIMemoMask_ElemInfoString);
    if (err != NoError) {
        return err;
    }
    id = memo.elemInfoString != nullptr ? *memo.elemInfoString : GS::EmptyUniString;
    return NoError;
}

static GSErrCode WriteElementId (const API_Guid& elementGuid, const GS::UniString& id)
{
    // Not the elemInfoString memo part: writing it answers NoError on polylines and
    // splines and leaves their ID empty (#2470). Before Archicad 27 MigrationHelper.hpp
    // calls APIDb_ChangeElementInfoStringID.
    GSErrCode err = ACAPI_Element_ChangeElementInfoString (&elementGuid, &id);
    // That call's refusal, kept when the memo part below is tried instead.
    GSErrCode infoStringRefusal = NoError;
    if (err == APIERR_BADID || err == APIERR_BADELEMENTTYPE) {
        // Some element types are not handled by that call although they have an ID: it answers
        // APIERR_BADID for an Opening (#2629). Their ID is written through the elemInfoString
        // memo part instead; the read back below catches a write Archicad did not keep.
        API_ElementMemo memo = {};
        const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
        memo.elemInfoString = new GS::UniString (id);
        API_Guid guid = elementGuid;
        const GSErrCode memoErr = ACAPI_Element_ChangeMemo (guid, APIMemoMask_ElemInfoString, &memo);
        if (memoErr != NoError) {
            return err;
        }
        infoStringRefusal = err;
        err = NoError;
    }
    if (err != NoError) {
        return err;
    }

    // Read back: an ID Archicad answered NoError for but did not keep is a failure, so a
    // caller never reports an ID the element does not have. When the memo part was only the
    // second try, the first call's refusal says why: lines, arcs, circles, polylines, splines
    // and hotspots have no Element ID in Archicad 29 (APIERR_BADELEMENTTYPE, #2762), and the memo
    // write answers NoError on them and keeps nothing.
    GS::UniString written;
    if (GetElementId (elementGuid, written) != NoError || written != id) {
        return infoStringRefusal != NoError ? infoStringRefusal : APIERR_REFUSEDPAR;
    }
    return NoError;
}

GSErrCode ChangeElementId (const API_Guid& elementGuid, const GS::UniString& id)
{
    const GSErrCode err = WriteElementId (elementGuid, id);
#ifdef ServerMainVers_2900
    // Lines, arcs, circles, polylines, splines and hotspots have no Element ID in Archicad 29, and
    // the Create* commands document that an id on them is refused with APIERR_BADELEMENTTYPE
    // (#2762). On Archicad 29.0.0 5101 the write answered APIERR_REFUSEDPAR instead (the read back's
    // code: the memo write answered NoError and kept nothing), so any failed write on these types
    // answers the documented code, whichever step refused it.
    if (err != NoError && err != APIERR_BADELEMENTTYPE) {
        API_Elem_Head head = {};
        if (LoadElementHeaderByGuid (elementGuid, head)) {
            switch (GetElemTypeId (head)) {
                case API_LineID:
                case API_ArcID:
                case API_CircleID:
                case API_PolyLineID:
                case API_SplineID:
                case API_HotspotID:
                    return APIERR_BADELEMENTTYPE;
                default:
                    break;
            }
        }
    }
#endif
    return err;
}

GS::UniString DeleteUnfinishedElement (const API_Guid& elementGuid)
{
    if (ACAPI_Element_Delete ({ elementGuid }) == NoError) {
        return "so it was not created";
    }
    return GS::UniString ("and Archicad refused to delete it again, so it was left in the project with elementId ") + APIGuidToString (elementGuid);
}

GSErrCode GetSolidElementLinksOfElement (const API_Guid& elemGuid, SolidElementLinksOfElement& links)
{
    GS::Array<API_Guid> operators;
    if (ACAPI_Element_SolidLink_GetOperators (elemGuid, &operators) == NoError) {
        for (const API_Guid& operatorGuid : operators) {
            SolidElementLink link;
            link.other = operatorGuid;
            if (ACAPI_Element_SolidLink_GetOperation (elemGuid, operatorGuid, &link.operation) != NoError ||
                ACAPI_Element_SolidLink_GetFlags (elemGuid, operatorGuid, &link.flags) != NoError) {
                return APIERR_GENERAL;
            }
            links.operators.Push (link);
        }
    }
    GS::Array<API_Guid> targets;
    if (ACAPI_Element_SolidLink_GetTargets (elemGuid, &targets) == NoError) {
        for (const API_Guid& targetGuid : targets) {
            SolidElementLink link;
            link.other = targetGuid;
            if (ACAPI_Element_SolidLink_GetOperation (targetGuid, elemGuid, &link.operation) != NoError ||
                ACAPI_Element_SolidLink_GetFlags (targetGuid, elemGuid, &link.flags) != NoError) {
                return APIERR_GENERAL;
            }
            links.targets.Push (link);
        }
    }
    return NoError;
}

ModelDatabaseScope::ModelDatabaseScope ()
{
    API_DatabaseInfo currentDatabase = {};
    if (ACAPI_Database_GetCurrentDatabase (&currentDatabase) == NoError &&
        currentDatabase.typeID != APIWind_3DModelID)
    {
        error = SwitchCurrentDatabaseToFloorPlan (previousDatabase, switched);
    }
}

ModelDatabaseScope::~ModelDatabaseScope ()
{
    if (switched) {
        ACAPI_Database_ChangeCurrentDatabase (&previousDatabase);
    }
}

// Whether the element is in the floor plan database (model elements and the 2D elements drawn
// on the floor plan). False when its database cannot be determined.
bool IsElementInFloorPlanDatabase (const API_Guid& elemGuid)
{
    API_DatabaseInfo elemDb = {};
    if (ACAPI_Database_GetContainingDatabase (&elemGuid, &elemDb) != NoError) {
        return false;
    }
    if (ACAPI_Window_GetDatabaseInfo (&elemDb) != NoError) {
        return false;
    }
    return elemDb.typeID == APIWind_FloorPlanID;
}

GSErrCode MoveElement (const API_Guid& elemGuid, const API_Vector3D& moveVector, bool withCopy)
{
    GS::Array<API_Neig> elementsToEdit = { API_Neig (elemGuid) };

    API_EditPars editPars = {};
    editPars.typeID = APIEdit_Drag;
    editPars.endC = moveVector;
    editPars.withDelete = !withCopy;

    return ACAPI_Element_Edit (&elementsToEdit, editPars);
}

// The name of every story by its index.
std::map<short, GS::UniString> GetStoryNames ()
{
    std::map<short, GS::UniString> names;
    API_StoryInfo storyInfo = {};
    if (ACAPI_ProjectSetting_GetStorySettings (&storyInfo) == NoError && storyInfo.data != nullptr) {
        const short storyCount = storyInfo.lastStory - storyInfo.firstStory + 1;
        for (short i = 0; i < storyCount; ++i) {
            const API_StoryType& story = (*storyInfo.data)[i];
            names[story.index] = GS::UniString (story.uName);
        }
    }
    BMKillHandle (reinterpret_cast<GSHandle*> (&storyInfo.data));
    return names;
}

// The renovation status as the commands name it (#/RenovationStatus).
const char* RenovationStatusToString (API_RenovationStatusType status)
{
    switch (status) {
        case API_ExistingStatus:   return "Existing";
        case API_NewStatus:        return "New";
        case API_DemolishedStatus: return "Demolished";
        default:                   return "Undefined";
    }
}

// Maps an arc of a CreateProfiles newSkins contour (begIndex/endIndex 0-based within the contour's own
// polygonCoordinates, nVertices of them) onto the contour's closed vertex list, in which the closing edge
// ends at the repeated first vertex, index nVertices (see BuildHatchPolygonGeometry). The arc must lie on
// one edge of the contour, in either direction; the closing edge may be given as nVertices-1 -> 0 (as
// CreateSlabs takes it) or nVertices-1 -> nVertices. The edge is always returned forward (i -> i+1), as
// Archicad's polygons store their arcs; outReversed is true when the arc was given backwards, and its
// arcAngle must then be negated to describe the same arc. Returns false for an arc that is not on an
// edge of the contour.
bool GetProfileContourArcEdge (Int32 begIndex, Int32 endIndex, Int32 nVertices, Int32& outBegIndex, Int32& outEndIndex, bool& outReversed)
{
    if (nVertices < 3 || begIndex < 0 || endIndex < 0 || begIndex > nVertices || endIndex > nVertices) {
        return false;
    }
    const Int32 beg = begIndex % nVertices;
    const Int32 end = endIndex % nVertices;
    if ((beg + 1) % nVertices == end) {
        outBegIndex = beg;
        outEndIndex = beg + 1;
        outReversed = false;
        return true;
    }
    if ((end + 1) % nVertices == beg) {
        outBegIndex = end;
        outEndIndex = end + 1;
        outReversed = true;
        return true;
    }
    return false;
}

// The main GUID of the built-in railing component subtype with the international name subtypeName, the same in
// every language's library while its name is not: German Archicad's library has no part named "Railing Post
// Component". Null when subtypeName is none of these subtypes or Archicad gives no id for it.
GS::Guid GetBuiltInRailingSubtypeMainGuid (const GS::UniString& subtypeName)
{
    static const std::pair<const char*, BL::BuiltInLibPartID> subtypes[] = {
        { "Railing Rail Component", BL::BuiltInLibPartID::RailingRailComponentLibPartID },
        { "Railing Post Component", BL::BuiltInLibPartID::RailingPostComponentLibPartID },
        { "Railing End Component", BL::BuiltInLibPartID::RailingEndComponentLibPartID }
    };
    for (const auto& subtype : subtypes) {
        if (GS::UniString (subtype.first) == subtypeName) {
            return BL::BuiltInLibraryMainGuidContainer::GetInstance ().GetUnIDWithNullRevGuid (subtype.second).GetMainGuid ();
        }
    }
    return GS::Guid ();
}
