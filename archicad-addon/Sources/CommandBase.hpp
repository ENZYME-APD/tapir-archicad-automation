#pragma once

#include "APIEnvir.h"
#include "ACAPinc.h"
#include "OnExit.hpp"

#include "ObjectState.hpp"
#include "BiHashTable.hpp"
#include "HashSet.hpp"

#include <cmath>
#include <functional>
#include <vector>
#include <map>
#include <mutex>

enum class CommonSchema
{
    Used,
    NotUsed
};

class CommandBase : public API_AddOnCommand
{
public:
    CommandBase (CommonSchema commonSchema);

    virtual GS::String GetNamespace () const override final;
    virtual API_AddOnCommandExecutionPolicy GetExecutionPolicy () const override final;
    virtual void OnResponseValidationFailed (const GS::ObjectState& response) const override final;
#ifdef ServerMainVers_2600
    virtual bool IsProcessWindowVisible () const override final;
#endif
    virtual GS::Optional<GS::UniString> GetSchemaDefinitions () const override final;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    // Archicad uses the response schema for exactly one thing: validating what
    // the command returns. A failing command answers {"error": {code, message}}
    // as the whole response, which no command's own schema accepts, so declaring
    // one makes Archicad discard the error and report schema validation error
    // 4009 instead - the caller never sees the message. Nothing else reads it:
    // the documented schema comes from GetRawResponseSchema. So the API-facing
    // one stays empty and the commands override GetRawResponseSchema.
    virtual GS::Optional<GS::UniString> GetResponseSchema () const override final;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const;
    // Whether the Tapir Palette shows its spinner while the command runs (ArchicadSchemaCommand::Execute). False
    // for the commands that are the palette's own display (ShowScriptProgress, a script's dialog).
    virtual bool ShowsSpinner () const { return true; }

private:
    CommonSchema mCommonSchema;
    // Only the common definitions the schemas reference (see GetCommonSchemaDefinitionsFor),
    // worked out on the first GetSchemaDefinitions call.
    mutable std::once_flag mSchemaDefinitionsOnce;
    mutable GS::Optional<GS::UniString> mSchemaDefinitions;
};

// What Archicad gets for a command (RegisterCommand installs it): the command itself, but with its
// input schema and definitions compact and their "$ref"s written the way Archicad resolves them (see
// ToArchicadSchema in SchemaDefinitions.hpp). Without the references Archicad accepts any value for a
// part of an input that is a "$ref". The docs and GetCommands keep reading the command's own schemas.
class ArchicadSchemaCommand : public API_AddOnCommand
{
public:
    explicit ArchicadSchemaCommand (GS::Owner<CommandBase> command);

    virtual GS::String GetName () const override;
    virtual GS::String GetNamespace () const override;
    virtual GS::Optional<GS::UniString> GetSchemaDefinitions () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetResponseSchema () const override;
    virtual API_AddOnCommandExecutionPolicy GetExecutionPolicy () const override;
#ifdef ServerMainVers_2600
    virtual bool IsProcessWindowVisible () const override;
#endif
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
    virtual void OnResponseValidationFailed (const GS::ObjectState& response) const override;

private:
    GS::Owner<CommandBase> mCommand;
    mutable std::once_flag mInputParametersSchemaOnce;
    mutable GS::Optional<GS::UniString> mInputParametersSchema;
};

// Installs the command for Archicad, wrapped in ArchicadSchemaCommand. Not a template, so the
// wrapping is compiled once, not once per command: RegisterCommand is instantiated for every
// command in one file, and MSVC refuses that file with C1128 (too many sections) otherwise.
GSErrCode InstallArchicadSchemaCommand (GS::Owner<CommandBase> command);

GS::ObjectState CreateErrorResponse (GSErrCode errorCode, const GS::UniString& errorMessage);
GS::ObjectState CreateFailedExecutionResult (GSErrCode errorCode, const GS::UniString& errorMessage);
// The FailedExecutionResult shape for an error already built with CreateErrorResponse.
GS::ObjectState CreateFailedExecutionResult (const GS::ObjectState& errorResponse);
GS::ObjectState CreateSuccessfulExecutionResult ();
// The optional boolean "overwrite" input of the commands that write a file to a path the caller
// gives (#1856): omitted or true, an existing file is overwritten. When it is false and something
// already exists at location (or that cannot be checked), returns the message to fail with, naming
// the path; empty otherwise.
GS::UniString GetOverwriteRefusal (const GS::ObjectState& parameters, const IO::Location& location);

// The navigator item of a guid given by the caller. A guid that belongs to another kind of object (an
// element, a database, an attribute, ...) makes ACAPI_Navigator_GetNavigatorItem fail an ODB
// assertion, and Archicad quits (#2342, Archicad 29 and 30). So the guid is looked for in the navigator
// trees first, and one that is in none of them gets APIERR_BADID.
GSErrCode GetNavigatorItemOfGuid (const API_Guid& guid, API_NavigatorItem& item);

// Frees what ACAPI_Navigator_GetNavigatorView allocates for a view with custom settings (as the
// DevKit's Navigator_Test example does). Call it on every view ACAPI_Navigator_GetNavigatorView filled.
void FreeNavigatorView (API_NavigatorView& navigatorView);

// The undo step of a command (#1820). Runs body as one undoable command named undoString, as
// ACAPI_CallUndoableCommand does, and returns its error. Inside an UndoableBatchScope it runs body
// directly instead and returns body's error: Archicad refuses an undoable command that the same
// add-on opens inside another one (APIERR_REFUSEDCMD) and does not run its body, so a command
// that runs inside the one undo step of a batch must not open its own. There an error of body is
// recorded in the scope (UndoableBatchScope::BodyFailed), because Archicad rolls back only the
// whole outer step, and an exception thrown by body reaches the caller of the batch's own
// ACAPI_CallUndoableCommand, which rolls the step back. Commands use this, not
// ACAPI_CallUndoableCommand, so that they can run in a batch.
GSErrCode CallUndoableCommand (const GS::UniString& undoString, const std::function<GSErrCode ()>& body);

// Open while a batch of commands runs inside one undo step the batch opened itself (#1820): every
// CallUndoableCommand meanwhile runs its body inside that step. Open it inside the batch's
// ACAPI_CallUndoableCommand, around the commands. Scopes nest; the failure record is cleared when
// the outermost one opens.
class UndoableBatchScope
{
public:
    UndoableBatchScope ();
    ~UndoableBatchScope ();
    UndoableBatchScope (const UndoableBatchScope&) = delete;
    UndoableBatchScope& operator= (const UndoableBatchScope&) = delete;

    // Whether a body run by CallUndoableCommand returned an error since the outermost scope opened.
    bool BodyFailed () const;
    // Whether a scope is open, so CallUndoableCommand opens no undo step of its own.
    static bool IsOpen ();
};

// The optional boolean "dryRun" input of the commands that delete or change (#2195), the #/DryRun
// schema definition. A dry run makes every check of a real run and resolves the same targets, with
// the same errors, but changes nothing in the project. A command reads the flag once with
// IsDryRun, makes its checks, wraps the step that writes with CallUndoableCommandUnlessDryRun,
// reports each target that passed the checks with CreateDryRunExecutionResult, and adds the
// response's "dryRun" field with AddDryRunField.
bool IsDryRun (const GS::ObjectState& parameters);
// Runs write as one undoable command named undoString and returns its error; on a dry run it does
// not run write at all (so no undo step is made either) and returns NoError.
GSErrCode CallUndoableCommandUnlessDryRun (bool dryRun, const GS::UniString& undoString, const std::function<GSErrCode ()>& write);
// Adds "dryRun": true to the response of a dry run (#/DryRunFlag); a real run's response is left as it is.
void AddDryRunField (GS::ObjectState& response, bool dryRun);
// The execution result of a dry run for a target that passed every check: {"success": true, <wouldKey>: true},
// e.g. "wouldDelete" (#/WouldDeleteExecutionResult).
GS::ObjectState CreateDryRunExecutionResult (const char* wouldKey);
// For the commands whose checks and writes are interleaved target by target: runs body as one
// undoable command named undoString; on a dry run it runs body directly, outside any undo scope, so
// no undo step is made and a write body would still attempt is refused by Archicad. body reads the
// same dryRun flag, makes every check of a real run and skips only its writes.
GSErrCode CallUndoableCommandOrDryRun (bool dryRun, const GS::UniString& undoString, const std::function<GSErrCode ()>& body);
// The execution result of a dry run for a target a real run would change: {"success": true,
// "wouldChange": wouldChange} (#/WouldChangeExecutionResult), wouldChange holding the target's
// "oldValue" and the "newValue" a real run would write, each left out when it is not cheap to tell.
GS::ObjectState CreateWouldChangeExecutionResult (const GS::ObjectState& wouldChange);
GS::UniString DescribeDefinitionChangeError (GSErrCode err);
// Why Archicad refused to change an element the user could not edit in Archicad either, as the end
// of a sentence ("its layer is hidden"); empty when the refusal has another cause. elemHead is the
// element as it is in the project; targetLayer is the layer a change moves it to, if any.
GS::UniString DescribeElementEditRefusal (GSErrCode err, const API_Elem_Head& elemHead, const GS::Optional<API_AttributeIndex>& targetLayer = GS::NoValue);
// Why an element on an unlocked, visible layer is not editable, as the end of a sentence: the element
// itself is locked (Edit > Locking, UnlockElements), or in a Teamwork project possibly not reserved.
GS::UniString DescribeNotEditableElement ();
// message ("Failed to modify wall.") with the reason DescribeElementEditRefusal gives, if any:
// "Failed to modify wall, because it is locked (...).".
GS::UniString AddElementEditRefusal (const GS::UniString& message, GSErrCode err, const API_Elem_Head& elemHead);

// One of "Free", "Editable", "Locked", "NotAvailable", "NotExist".
const char* LockableStatusToString (API_LockableStatus status);

// Adds {"guid": ...} to `list` for every guid in `from` that is not in `minus`. The import
// commands use it to report what an import created and removed.
template <typename List>
void AddGuidDifference (const GS::HashSet<API_Guid>& from, const GS::HashSet<API_Guid>& minus, const List& list)
{
    for (const API_Guid& guid : from) {
        if (!minus.Contains (guid)) {
            list (GS::ObjectState ("guid", APIGuidToString (guid)));
        }
    }
}

// Marks a whole member of an element mask, every byte of it, the way ACAPI_ELEMENT_MASK_SETFULL
// marks the whole element: ACAPI_ELEMENT_MASK_SET only marks the first byte, which for a struct
// member (a story visibility, a cover fill transformation, an overridden pen) is only its first
// field, so Archicad keeps the others (#2821).
template <typename T>
void MaskWholeMember (T& maskMember)
{
    memset (&maskMember, 0xFF, sizeof (T));
}

API_Guid    GetGuidFromObjectState (const GS::ObjectState& os);

// A guid string field that may be left out. Archicad does not check the type of fields whose schema
// is a $ref (e.g. "#/Guid"), so a wrapped {"guid": ...} object would otherwise read as "not given".
enum class OptionalGuidField { NotGiven, Valid, Invalid };
// Reads the guid string field 'name' of 'os' into 'guid'. Invalid when the field is given but is not
// a string holding a guid.
OptionalGuidField GetOptionalGuidField (const GS::ObjectState& os, const GS::String& name, API_Guid& guid);
API_Guid    GetGuidFromArrayItem (const GS::String& idFieldName, const GS::ObjectState& os);
inline API_Guid GetGuidFromElementsArrayItem (const GS::ObjectState& os)        { return GetGuidFromArrayItem ("elementId", os); }
inline API_Guid GetGuidFromAttributesArrayItem (const GS::ObjectState& os)      { return GetGuidFromArrayItem ("attributeId", os); }
inline API_Guid GetGuidFromIssuesArrayItem (const GS::ObjectState& os)          { return GetGuidFromArrayItem ("issueId", os); }
inline API_Guid GetGuidFromNavigatorItemIdArrayItem (const GS::ObjectState& os) { return GetGuidFromArrayItem ("navigatorItemId", os); }
inline API_Guid GetGuidFromDatabaseArrayItem (const GS::ObjectState& os)        { return GetGuidFromArrayItem ("databaseId", os); }
bool   IsSame2DCoordinate (const API_Coord& c1, const API_Coord& c2);
bool   IsSame3DCoordinate (const API_Coord3D& c1, const API_Coord3D& c2);
bool   IsSame2DCoordinate (const GS::ObjectState& o1, const GS::ObjectState& o2);
bool   IsSameDirection (double angle1, double angle2);
API_Coord   Get2DCoordinateFromObjectState (const GS::ObjectState& objectState);
API_Coord3D Get3DCoordinateFromObjectState (const GS::ObjectState& objectState);
API_RGBColor GetColorFromObjectState (const GS::ObjectState& objectState);
bool GetColor (const GS::ObjectState& objectState, const GS::String& fieldName, API_RGBColor& outColor);
// Reads a list of numbers, integer items included; false when the field is not a list of numbers.
bool GetDoubleList (const GS::ObjectState& parameters, const char* fieldName, GS::Array<double>& outValues);
GS::ObjectState Create2DCoordinateObjectState (const API_Coord& c);
GS::ObjectState Create3DCoordinateObjectState (const API_Coord3D& c);
GS::ObjectState CreatePolyArcObjectState (const API_PolyArc& a);
inline GS::ObjectState CreateGuidObjectState (const API_Guid& guid) { return GS::ObjectState ("guid", APIGuidToString (guid)); }
inline GS::ObjectState CreateGuidObjectState (const GS::Guid& guid) { return GS::ObjectState ("guid", guid.ToUniString()); }
GS::ObjectState CreateIdObjectState (const GS::String& idFieldName, const API_Guid& guid);
inline GS::ObjectState CreateElementIdObjectState (const API_Guid& guid)   { return CreateIdObjectState ("elementId", guid); }
inline GS::ObjectState CreateAttributeIdObjectState (const API_Guid& guid) { return CreateIdObjectState ("attributeId", guid); }
inline GS::ObjectState CreateIssueIdObjectState (const API_Guid& guid)     { return CreateIdObjectState ("issueId", guid); }
inline GS::ObjectState CreateDatabaseIdObjectState (const API_Guid& guid)  { return CreateIdObjectState ("databaseId", guid); }

// Inverts the affine transformation of a 3x4 API_Tranmat (rotation/scale part plus translation).
// Returns false, leaving inverse unchanged, when the 3x3 part is singular.
bool InvertTranmat (const API_Tranmat& tranmat, API_Tranmat& inverse);

// A hotlink instance is placed by an API_Tranmat. Every caller of this add-on
// thinks in an origin, a rotation and a mirror flag, so the two directions of
// that conversion live here, shared by the hotlink commands and by
// GetDetailsOfElements. Mirroring reflects the module's local X axis before
// the rotation is applied; a reflection is an orthogonal matrix, which is what
// Archicad expects.
API_Tranmat CreateHotlinkTransformation (const API_Coord3D& origin, double rotationAngle, bool mirrored);
void        DecomposeHotlinkTransformation (const API_Tranmat& transformation, API_Coord3D& origin, double& rotationAngle, bool& mirrored);

struct PolygonData {
    std::vector<API_Coord>   coords;
    std::vector<API_PolyArc> arcs;
    std::vector<double>      zCoords;
};
std::vector<PolygonData> GetPolygonsFromMemoCoords (const API_Guid& elemGuid, bool includeZCoords = false);
// The same from a memo the caller already has (coords, pends, parcs and, with
// includeZCoords, meshPolyZ); the memo is only read, never modified or disposed.
std::vector<PolygonData> GetPolygonsFromMemoCoords (const API_ElementMemo& memo, bool includeZCoords = false);
void AddPolygonFromMemoCoords (const API_Guid& elemGuid, GS::ObjectState& os, const GS::String& coordsFieldName, const GS::Optional<GS::String>& arcsFieldName = {});
void AddPolygonWithHolesFromMemoCoords (const API_Guid& elemGuid, GS::ObjectState& os, const GS::String& coordsFieldName, const GS::Optional<GS::String>& arcsFieldName, const GS::String& holesArrayFieldName, const GS::String& holeCoordsFieldName, const GS::Optional<GS::String>& holeArcsFieldName, bool includeZCoords = false);
void AddPolygonWithHolesFromMemoCoords (const API_ElementMemo& memo, GS::ObjectState& os, const GS::String& coordsFieldName, const GS::Optional<GS::String>& arcsFieldName, const GS::String& holesArrayFieldName, const GS::String& holeCoordsFieldName, const GS::Optional<GS::String>& holeArcsFieldName, bool includeZCoords = false);
bool GetHoleGeometry (const GS::ObjectState& holeOs, GS::Array<GS::ObjectState>& outCoords, GS::Array<GS::ObjectState>& outArcs);
GS::Optional<GS::UniString> ValidateHoles (const GS::Array<GS::ObjectState>& holes);
GS::Array<GS::ObjectState> GetOpenHatchOutline (const GS::Array<GS::ObjectState>& coordinates);
bool BuildHatchPolygonMemo (const GS::Array<GS::ObjectState>& coordinates, const GS::Array<GS::ObjectState>& arcs, const GS::Array<GS::ObjectState>& holes, API_Polygon& poly, API_ElementMemo& memo);
void AddBeamHolesFromMemo (const API_Guid& elemGuid, GS::ObjectState& os, const GS::String& holesFieldName);
// The settings a new hole of a beam starts from (API_BeamType holeType, holeContureOn, holeWidth,
// holeHeight, holeLevel), in the BeamHoleDefaults shape; written by CreateBeams and ModifyBeams.
GS::ObjectState CreateBeamHoleDefaultsObjectState (const API_BeamType& beam);
// Writes the given fields of holeDefaults into element and marks them in mask; false when none is given.
bool ApplyBeamHoleDefaults (const GS::ObjectState& holeDefaults, API_Element& element, API_Element& mask);
// Names the hole default fields marked in mask that differ between wanted and got (empty: none).
GS::UniString BeamHoleDefaultsNotKept (const API_Element& wanted, const API_Element& got, const API_Element& mask);
// The default edge type of a shell's contour edges (API_ShellType::defEdgeType) by its name in the
// ShellContourEdgeType definition, and back (false for an unknown name).
GS::UniString ShellContourEdgeTypeToString (API_ShellBaseContourEdgeTypeID edgeType);
bool ShellContourEdgeTypeFromString (const GS::UniString& name, API_ShellBaseContourEdgeTypeID& edgeType);
// Writes defaultEdgeType and (Extruded only) shapeDirection of a shell item into element and marks them
// in mask. Answers an error for a wrong value; given is set when one of them is given.
GS::Optional<GS::UniString> ApplyShellEdgeTypeAndShapeDirection (const GS::ObjectState& details, API_Element& element, API_Element& mask, bool& given);
// Names the fields of those two marked in mask that differ between wanted and got (empty: none).
GS::UniString ShellEdgeTypeAndShapeDirectionNotKept (const API_Element& wanted, const API_Element& got, const API_Element& mask);
void AddColumnSectionFromMemo (const API_Guid& elemGuid, GS::ObjectState& os);
// Adds "anchorPosition", the point CreateColumns and ModifyColumns place the column by (#3008).
void AddColumnAnchorPosition (const API_ColumnType& column, GS::ObjectState& os);
void AddBeamSectionFromMemo (const API_Guid& elemGuid, GS::ObjectState& os);
GS::ObjectState CreateAssemblySegmentCutObjectState (const API_AssemblySegmentCutData& cut);
void AddEndCutsFromMemo (const API_Guid& elemGuid, GS::ObjectState& os);
GS::UniString AnchorIdToString (API_AnchorID anchorId);
API_AnchorID AnchorIdFromString (const GS::UniString& str, API_AnchorID defaultValue = APIAnc_MM);
GS::UniString WallReferenceLineLocationToString (API_WallReferenceLineLocationID location);
API_WallReferenceLineLocationID WallReferenceLineLocationFromString (const GS::UniString& str, API_WallReferenceLineLocationID defaultValue = APIWallRefLine_Outside);
GS::UniString ZoneRelToString (API_ZoneRelID zoneRel);
API_ZoneRelID ZoneRelFromString (const GS::UniString& str, API_ZoneRelID defaultValue = APIZRel_Boundary);
bool IsKnownZoneRel (const GS::UniString& str);
GS::Optional<GS::UniString> CWBoundaryFramePositionToString (API_CWBoundaryFramePosID position);
GS::ObjectState CreateStoryVisibilityObjectState (const API_StoryVisibility& visibility);
API_StoryVisibility GetStoryVisibilityFromObjectState (const GS::ObjectState& os);
GS::UniString SlabReferencePlaneLocationToString (API_SlabReferencePlaneLocationID location);
API_SlabReferencePlaneLocationID SlabReferencePlaneLocationFromString (const GS::UniString& str, API_SlabReferencePlaneLocationID defaultValue = APISlabRefPlane_Top);
GS::ObjectState CreateOverriddenMaterialObjectState (const API_OverriddenAttribute& attr);
API_OverriddenAttribute GetOverriddenMaterialFromObjectState (const GS::ObjectState& os);
#ifdef ServerMainVers_2700
GS::ObjectState CreateOverriddenPenObjectState (const API_OverriddenPen& pen);
API_OverriddenPen GetOverriddenPenFromObjectState (const GS::ObjectState& os);
// The guid of a Model View Options combination read by index with ACAPI_Navigator_ModelViewOptions_Get
// (name is the uniStringNamePtr it filled). A combination has no guid of its own ("Model View Options do not
// have own GUID", APIdefs_Attributes.h, AC27 to AC30): Archicad 28 to 30 leave head.guid empty there (#3482,
// #4163), so it is then asked from ACAPI_Navigator_ModelViewOptions_Search by the same index and name; a guid
// that search gives for another index is not taken. In Archicad 28 and 30 it gives none either, by index, by
// name and by both (#4163). APINULLGuid when Archicad gives none.
API_Guid GetModelViewOptionGuid (const API_ModelViewOptions_Head& head, const GS::UniString& name);
// Adds modelViewOptionId to os only when the combination has a guid, so no command returns an empty id
// that it would then refuse as input.
void AddModelViewOptionId (GS::ObjectState& os, const API_Guid& guid);
#endif
GS::UniString CoverFillTransformationTypeToString (API_CoverFillTransformationTypeID type);
API_CoverFillTransformationTypeID CoverFillTransformationTypeFromString (const GS::UniString& str, API_CoverFillTransformationTypeID defaultValue = API_CoverFillTransformationType_Global);
GS::ObjectState CreateCoverFillTransformationObjectState (const API_CoverFillTransformation& transformation);
API_CoverFillTransformation GetCoverFillTransformationFromObjectState (const GS::ObjectState& os);
GS::ObjectState CreateCoverFillObjectState (bool use, bool useFromSurface, bool orientationComesFrom3D, API_AttributeIndex fillIndex, short foregroundPen, short backgroundPen, API_CoverFillTransformationTypeID transformationType, const API_CoverFillTransformation& transformation);
GS::UniString HatchOrientationTypeToString (API_HatchOrientationTypeID type);
API_HatchOrientationTypeID HatchOrientationTypeFromString (const GS::UniString& str, API_HatchOrientationTypeID defaultValue = API_HatchGlobal);
GS::ObjectState CreateHatchOrientationObjectState (const API_HatchOrientation& orientation);
API_HatchOrientation GetHatchOrientationFromObjectState (const GS::ObjectState& os, const API_HatchOrientation& currentOrientation);
// Applies the fillOrientation object of a Hatch, as SetDetailsOfElements and CreateHatches share it:
// a given origin unsnaps the fill from the project origin and turns a Global fill into a Rotated
// one unless a type is given as well.
void ApplyHatchFillOrientation (const GS::ObjectState& os, API_HatchOrientation& orientation);
// The fill category of a Hatch (API_HatchType::determination): Drafting, Cut or Cover.
GS::UniString HatchFillCategoryToString (short determination);
bool HatchFillCategoryFromString (const GS::UniString& str, short& determination);
// The Line Category of a Line, PolyLine, Arc, Circle or Spline (their determination,
// APILine_DetOrigin/DetContourLine/DetInnerLine): Drafting, Cut or SkinSeparator (definition LineCategory).
GS::UniString LineCategoryToString (short determination);
bool LineCategoryFromString (const GS::UniString& str, short& determination);
// The determination (Line Category) of a Line, PolyLine, Arc, Circle or Spline.
short GetLineFamilyDetermination (const API_Element& elem);

// ACAPI_ELEMENT_MASK_SET marks only the first byte of a field, so masking a whole
// API_HatchOrientation would let only its type through: every member is masked on its own.
#define TAPIR_MASK_SET_HATCH_ORIENTATION(mask, typ, varnam)         \
    do {                                                            \
        ACAPI_ELEMENT_MASK_SET (mask, typ, varnam.type);            \
        ACAPI_ELEMENT_MASK_SET (mask, typ, varnam.flags);           \
        ACAPI_ELEMENT_MASK_SET (mask, typ, varnam.origo);           \
        ACAPI_ELEMENT_MASK_SET (mask, typ, varnam.matrix00);        \
        ACAPI_ELEMENT_MASK_SET (mask, typ, varnam.matrix10);        \
        ACAPI_ELEMENT_MASK_SET (mask, typ, varnam.matrix01);        \
        ACAPI_ELEMENT_MASK_SET (mask, typ, varnam.matrix11);        \
        ACAPI_ELEMENT_MASK_SET (mask, typ, varnam.innerRadius);     \
    } while (false)
GS::UniString DrawingNameTypeToString (API_NameTypeValues nameType);
API_NameTypeValues DrawingNameTypeFromString (const GS::UniString& str, API_NameTypeValues defaultValue = APIName_ViewOrSrcFileName);

// Defined in ExtendedElementCommands.cpp (not ElementCommands.cpp, where it's called from) -
// reading a Morph's body needs Model3D/MeshBody.hpp, which cannot be included in the same
// translation unit as ModelMeshBody.hpp (already required by ElementCommands.cpp for zone
// boundaries) without a "'GS' n'est pas membre de 'GS'" GDL header conflict - confirmed live,
// root cause not fully understood, kept as two separate translation units instead.
void AddMorphBodyFromMemo (const API_Element& elem, GS::ObjectState& typeSpecificDetails);

// The GetDetailsOfElements keys of a Skylight, the ones CreateSkylights and ModifySkylights write
// (ApplySkylightDetails) - defined next to them in ExtendedElementCommands.cpp.
void AddSkylightDetails (const API_Element& elem, GS::ObjectState& typeSpecificDetails);

// The GetDetailsOfElements keys of a Window or Door for its anchor, sub-floor, reveal anchor,
// surface and plane settings (#2575), the ones ApplyWindowOrDoorDetails writes, plus the values
// Archicad computes - defined next to them in ExtendedElementCommands.cpp.
void AddWindowOrDoorPositioningDetails (const API_Element& elem, GS::ObjectState& typeSpecificDetails);

// Shared by Morph and Wall (Get and Modify/Create) - defined in ExtendedElementCommands.cpp.
GS::UniString ElemDisplayOptionToString (API_ElemDisplayOptionsID displayOption);
bool ElemDisplayOptionFromString (const GS::UniString& str, API_ElemDisplayOptionsID& out);
GS::UniString ViewDepthLimitationToString (API_ElemViewDepthLimitationsID viewDepthLimitation);
bool ViewDepthLimitationFromString (const GS::UniString& str, API_ElemViewDepthLimitationsID& out);

// API_ColumnType::coreSymbolType (1 Plain, 2 Slash, 3 X, 4 CrossHair) <-> its name (#2858).
// ToString returns false for a value outside 1-4. Defined in ExtendedElementCommands.cpp.
bool ColumnCoreSymbolTypeToString (short coreSymbolType, GS::UniString& out);
bool ColumnCoreSymbolTypeFromString (const GS::UniString& str, short& out);

// API_PolyLineType::drawSegmentMode (0: the line type's dashes restart on every segment,
// 1: they run continuously over the whole polyline) <-> "SegmentBySegment" / "Continuous".
// Shared by CreatePolylines and Get/SetDetailsOfElements.
GS::UniString PolylineDrawSegmentModeToString (short drawSegmentMode);
bool PolylineDrawSegmentModeFromString (const GS::UniString& str, short& out);

// The arrowheads of a Line, PolyLine, Arc or Spline (the "startArrow"/"endArrow" JSON keys,
// definition LineArrowhead). Archicad 29 stores one API_ArrowData per end (startArrowData,
// endArrowData, plus linkedArrowAttributes); Archicad 25-28 store one arrowData whose type, size
// and pen both ends share, with a begArrow/endArrow flag per end. LineArrows refers to those
// members of one element (or of a mask), whichever layout the DevKit has.
struct LineArrows {
#ifdef ServerMainVers_2900
    API_ArrowData& start;
    API_ArrowData& end;
    bool&          linked;
#else
    API_ArrowData& data;
#endif
};

// T is API_LineType, API_PolyLineType, API_ArcType or API_SplineType (same member names).
template <typename T>
LineArrows GetLineArrows (T& lineElem)
{
#ifdef ServerMainVers_2900
    return LineArrows { lineElem.startArrowData, lineElem.endArrowData, lineElem.linkedArrowAttributes };
#else
    return LineArrows { lineElem.arrowData };
#endif
}

// Adds "startArrow" and "endArrow" (visible, type, size, pen) to the details, and from Archicad 29
// "linkedArrowAttributes".
void AddLineArrowsDetails (GS::ObjectState& os, const LineArrows& arrows);

// Applies the optional "startArrow"/"endArrow" objects and "linkedArrowAttributes" flag of the
// parameters. Sets changed when any was given. Returns an error text for an unknown type, for
// linked ends given different sizes or pens, or, before Archicad 29, for two ends given different
// types, sizes or pens or for linkedArrowAttributes false.
GS::Optional<GS::UniString> ApplyLineArrows (const GS::ObjectState& parameters, const LineArrows& arrows, bool& changed);

// Marks every arrowhead member in the mask's union member (a Circle is an API_ArcType), each named
// with ACAPI_ELEMENT_MASK_SET.
void SetLineArrowsMask (API_LineType& mask);
void SetLineArrowsMask (API_PolyLineType& mask);
void SetLineArrowsMask (API_ArcType& mask);
void SetLineArrowsMask (API_SplineType& mask);

// The arrowhead members the parameters give ("startArrow"/"endArrow" and, from Archicad 29,
// "linkedArrowAttributes") of a Line, PolyLine, Arc, Circle or Spline that differ between the element
// as written and as read back, each with both values (empty when all are the same, and for other
// element types). Members the parameters leave out are Archicad's to fill (a shown arrowhead's pen 0
// reads back 1).
GS::UniString CompareLineArrows (const GS::ObjectState& parameters, const API_Element& wanted, const API_Element& kept);

// sizeof the type struct of a Line, PolyLine, Arc, Circle or Spline (0 for other element types).
size_t LineFamilyTypeSize (const API_Elem_Head& head);

// The Bezier handles of a Spline's points (#/SplineBezierHandle: direction, previousLength,
// nextLength; API_SplineDir dirAng, lenPrev, lenNext), one per point of its coords memo.
// SetSplineBezierDirs allocates memo.bezierDirs from them (false when out of memory).
// GetSplineBezierHandlesNotKept reads the spline's memo back and names, with both values, each
// handle that differs from the given ones (directions compared modulo a full turn); empty when
// Archicad kept them all.
bool          SetSplineBezierDirs (const GS::Array<GS::ObjectState>& handles, API_ElementMemo& memo);
GS::UniString GetSplineBezierHandlesNotKept (const API_Guid& splineGuid, const GS::Array<GS::ObjectState>& handles);

struct Story {
    Story (short _index, double _level)
        : index (_index)
        , level (_level)
    {}

    short  index;
    double level;
};
using Stories = std::map<short, Story>;

Stories GetStories ();
// The name of every story by its index.
std::map<short, GS::UniString> GetStoryNames ();
// The renovation status as the commands name it: Existing, New, Demolished or Undefined (#/RenovationStatus).
const char* RenovationStatusToString (API_RenovationStatusType status);
// Maps an arc given by begIndex/endIndex, 0-based into a closed contour of nVertices points, onto the
// edge it lies on, returned forward (i -> i+1, the closing edge ending at index nVertices); outReversed
// is true when it was given backwards, and its arcAngle must then be negated. False when the arc is not
// on an edge of the contour. Used by CreateProfiles, the fill commands and SetOpeningDetails.
bool GetProfileContourArcEdge (Int32 begIndex, Int32 endIndex, Int32 nVertices, Int32& outBegIndex, Int32& outEndIndex, bool& outReversed);
// The main GUID of the built-in railing component subtype with the international name subtypeName
// ("Railing Rail Component", "Railing Post Component", "Railing End Component"), the same in every
// language's library while its name is not. Null when subtypeName is none of these or Archicad gives none.
GS::Guid GetBuiltInRailingSubtypeMainGuid (const GS::UniString& subtypeName);
// Returns the index of the highest story whose level is at or below zPos and the offset of zPos
// from that level. A zPos below every story resolves to the lowest story with a negative offset.
GS::Pair<short, double> GetFloorIndexAndOffset (const double zPos, const Stories& stories);
double GetZPos (const short floorIndex, const double offset, const Stories& stories);
// Same result as GetFloorIndexAndOffset (zPos, stories), except an explicit floorIndex value under
// floorIndexFieldName in `parameters` (when present) picks the floor directly instead of it being
// derived from zPos - the offset is still computed against zPos, just relative to the chosen
// floor's own base level. Use this wherever a Create/Modify command currently derives floorInd
// purely from a Z coordinate, to let callers pin the floor explicitly instead of relying on a
// guess that can land on the wrong floor for a Z value shared by more than one story.
GS::Pair<short, double> ResolveFloorIndexAndOffset (const GS::ObjectState& parameters, const char* floorIndexFieldName, const double zPos, const Stories& stories);
GS::UniString GetElementTypeNonLocalizedName (API_ElemTypeID typeID);
// The four-character code of an element variation ('CRWD' is "CRWD"); empty for APIVarId_Generic.
GS::UniString ToolVariationToString (API_ElemVariationID variationID);
// The same name for an element of type typeID (GetElemTypeId of its header, or the type read from the
// element), except that an MEP element (API_ExternalElemID with an MEP class ID, Archicad 28 or later)
// gets its MEP type as GetMEPElements names it ("RigidSegment", "Terminal", ...) instead of "Unknown"
// (#4036). Defined in CommandBase.cpp.
GS::UniString GetElementTypeNonLocalizedName (const API_Elem_Head& header, API_ElemTypeID typeID);
// The MEP type of an MEP element's class ID, as GetMEPElements names it; empty for any other class ID and
// before Archicad 28. Defined in MEPCommands.cpp.
GS::UniString GetMEPElementTypeNameOfClassId (const API_Guid& classId);

// JSON has no separate integer type, so clients routinely send 2.0 where an index is
// expected. GS::ObjectState::Get with an integer target rejects such a value, which used to
// drop the field without any error (#530). This accepts a floating point value as well and
// floors it - std::floor, not truncation, so a negative index (stories below 0) rounds the
// same way as a positive one. Read every story index of the parameters with it (floorInd,
// floorIndex, storyIndex): a story index sent as 1.0 put elements on the current story and
// answered success (#4110).
template <typename IntType>
bool GetIndexValue (const GS::ObjectState& os, const char* fieldName, IntType& target)
{
    if (os.Get (fieldName, target)) {
        return true;
    }
    double doubleValue = 0.0;
    if (os.Get (fieldName, doubleValue)) {
        target = static_cast<IntType> (std::floor (doubleValue));
        return true;
    }
    return false;
}

// Compares an element as it was with the element as read back; answers an empty text when the
// fields that matter are the same, otherwise the names of those that differ (with both values).
using ElementCompare = std::function<GS::UniString (const API_Element& before, const API_Element& after)>;
// Compares the memo parts given back (same contract as ElementCompare).
using ElementMemoCompare = std::function<GS::UniString (const API_ElementMemo& before, const API_ElementMemo& after)>;

// Puts an element back after Tapir changed it and then refused the item: writes original (the
// element as ACAPI_Element_Get read it before the change) with the mask of that change, and
// originalMemo with memoMask when the change wrote memo parts, then reads the element (and those
// memo parts) back and compares them with compare / compareMemo. Answers an empty text only when
// the layer, the story and everything the comparers check are as before; otherwise why not. A
// failed write or read-back is never taken as put back. originalMemo must be a memo that was read
// successfully before the change (never an empty one standing in for a failed read).
GS::UniString PutElementBack (const API_Element& original, const API_Element& mask,
                              const API_ElementMemo* originalMemo, UInt64 memoMask,
                              const ElementCompare& compare, const ElementMemoCompare& compareMemo = nullptr);

// For pointer-free type structs only (e.g. API_ZoneType, API_MeshType, API_StairType if it holds no
// pointers — check the DevKit header): compares the typeSize bytes after the header. Doubles are
// compared bitwise and fields Archicad recomputes make it answer "differs", so prefer a per-field
// comparer where either applies.
GS::UniString CompareTypeBytes (const API_Element& before, const API_Element& after, size_t typeSize);


API_ElemTypeID GetElementTypeFromNonLocalizedName (const GS::UniString& typeStr);

// The server-side element filter of #/ElementTypeFloorLayerFilter (types, floorIndices,
// layerIndices), used by GetDetailsOfElements, GetElementsByCriteria and ApplyFavoritesToElements:
// an element matches when its type, home story and layer are each among the listed ones; an
// omitted or empty list does not filter.
struct ElementTypeFloorLayerFilter {
    GS::Array<API_ElemTypeID> types;
    GS::Array<short> floorIndices;
    GS::Array<Int32> layerIndices;

    // Reads the fields from os; returns an error message for an unknown element type.
    GS::Optional<GS::UniString> Read (const GS::ObjectState& os);
    bool Matches (const API_Elem_Head& header) const;
};

// The model element a section/elevation element was cut from, or elemGuid itself for any other element.
API_Guid GetParentElemOfSectElem (const API_Guid& elemGuid);
short ParseAnchorPointString (const GS::UniString& anchorPoint);

// The indices into memo.pivotPolyEdges of the edges of a Multi-plane Roof's pivot polygon, in
// the order of the polygon (#569). pivotPolyEdges is indexed like the pivot polygon's coords
// (the DevKit's Plan_Dump reads it that way), so index 0 and the closing vertex of each
// contour carry no edge. memo is read with APIMemoMask_AdditionalPolygon.
GS::Array<GSIndex> GetPivotEdgeIndices (const API_ElementMemo& memo);

API_Guid GetAttributeGuidFromIndex (API_AttrTypeID typeID, API_AttributeIndex index);
API_Attr_Head GetAttributeHeadFromGuid (API_Guid guid);
API_AttributeIndex GetAttributeIndexFromGuid (API_AttrTypeID typeID, API_Guid guid);

// The veneer of a column segment (#1044): type ("Core", "Finish" or "Other"), thickness and,
// for a segment with a building material cross section, the building material of the veneer.
// A thickness of 0 means no veneer. CreateColumns and ModifyColumns apply one veneer object to
// every segment of the column, as they do with the cross section fields.
GS::ObjectState CreateColumnVeneerObjectState (const API_ColumnSegmentType& segment);
// Applies the given fields of veneer to segment; returns an error message for an unknown type or
// building material, and changes nothing then.
GS::Optional<GS::UniString> ApplyColumnVeneer (const GS::ObjectState& veneer, API_ColumnSegmentType& segment);

// Text and Label fields reference fonts by index (from 1), which is what the commands carry as
// fontIndex. These map that index to and from the font's name (the name the Text tool's font list
// shows), through the Font API from Archicad 27 and the Font attributes (API_FontID) before. The
// lookup by name is exact first, then case-insensitive, then Archicad's font search (as
// GetFontsByName does, which also finds "Century Gothic" as "Century Gothic Western"); NoValue
// when no loaded font has the name, or the index none.
GS::Optional<short> GetFontIndexFromName (const GS::UniString& fontName);
GS::Optional<GS::UniString> GetFontNameFromIndex (short fontIndex);
// Archicad's own font search (ACAPI_Font_SearchFont, ACAPI_Attribute_Search before Archicad 27),
// limited to the fonts that were loaded before it: for a name no font has, Archicad can answer
// NoError with a new index past the loaded fonts (#2470), which is refused here. NoValue then.
GS::Optional<short> SearchLoadedFont (const GS::UniString& fontName);

class DatabaseIdResolver {
public:
    static const DatabaseIdResolver& Instance ();

    API_Guid         GetIdOfDatabase(const API_DatabaseInfo& database) const;
    API_DatabaseInfo GetDatabaseWithId(const API_Guid& id) const;

private:
    DatabaseIdResolver();
    DatabaseIdResolver(const DatabaseIdResolver&) = delete;

    GS::BiHashTable<API_WindowTypeID, API_Guid> databaseTypeToIdTable;
};

GSErrCode ExecuteActionForEachDatabase (
    const GS::Array<API_Guid>& databaseIds,
    const std::function<GSErrCode ()>& action,
    const std::function<void ()>& actionSuccess,
    const std::function<void (GSErrCode, const GS::UniString&)>& actionFailure);

// The body of the commands that take a list of ids and do one thing per id (the Delete commands):
// in one undoable command named undoName, calls perItem with the guid under idFieldName of every
// item of the list listFieldName of parameters. Returns {"executionResults": [...]}, one result per
// item in input order: "<idFieldName> is missing" for an item without the id, else perItem's result.
// On a dry run (dryRun, see IsDryRun) perItem is called outside any undoable command, so it must
// only make its checks and answer CreateDryRunExecutionResult, and the response gets "dryRun": true.
GS::ObjectState ExecuteForEachIdInList (
    const GS::ObjectState& parameters,
    const char* listFieldName,
    const char* idFieldName,
    const GS::UniString& undoName,
    const std::function<GS::ObjectState (const API_Guid&)>& perItem,
    bool dryRun = false);

// The Project Map item of an independent worksheet, detail or 3D Document database, found by its database;
// NoValue for any other database type or when the Project Map has no such item.
GS::Optional<API_Guid> FindProjectMapItemOfWorksheetOrDetail (const API_DatabaseInfo& database);

// Makes the database with this id (as GetDatabases and the databaseId inputs give it) the current
// database, without changing the front window.
GSErrCode ChangeCurrentDatabaseTo (const API_Guid& databaseId);

// A worksheet or detail whose window was never opened, e.g. one just made by CreateWorksheets,
// cannot be made the current database (APIERR_BADDATABASE) until its Project Map item has been
// opened once, as ChangeWindow does it (#1602). Called outside the undoable command; returns
// whether a window was opened, so the caller can bring the starting window back.
bool OpenDatabaseIfNeverOpened (const API_Guid& databaseId);

// OpenDatabaseIfNeverOpened for each of these databases, then the starting window is brought back
// when a window was opened. A section just made by CreateSections has no section elements and no
// story levels to read until its window was opened once (#3472). Called outside the undoable command.
void OpenDatabasesIfNeverOpened (const GS::Array<API_Guid>& databaseIds);

// The name and the reference ID of a Detail or Worksheet marker. A Worksheet element reports an
// empty detailIdStr (Archicad 29) while its viewpoint has the ID, so both are taken from the
// viewpoint's database when it can be read, and from the element otherwise.
void GetDetailMarkerNameAndId (const API_Element& element, GS::UniString& name, GS::UniString& id);

template<std::size_t N>
bool SetCharProperty (const GS::ObjectState* os, const char* propertyKey, char (&targetProperty)[N])
{
    GS::UniString propertyValue;
    if (os->Get (propertyKey, propertyValue)) {
        CHTruncate (propertyValue.ToCStr ().Get (), targetProperty, N);
        return true;
    }

    return false;
};

template<std::size_t N>
bool SetUCharProperty (const GS::ObjectState* os, const char* propertyKey, GS::uchar_t (&targetProperty)[N])
{
    GS::UniString propertyValue;
    if (os->Get (propertyKey, propertyValue)) {

        const auto ustrObject = propertyValue.ToUStr ();
        const GS::uchar_t* sourceString = ustrObject;

        GS::ucsncpy (targetProperty, sourceString, N);
        targetProperty[N - 1] = 0;
        return true;
    }

    return false;
}

GS::Array<API_PolyArc> GetPolyArcs (const GS::Array<GS::ObjectState>& arcs, Int32 startIndex);

void AddPolyToMemo (
    const GS::Array<GS::ObjectState>& coords,
    const GS::Array<GS::ObjectState>& arcs,
    Int32& iCoord,
    Int32& iArc,
    Int32& iPends,
    API_ElementMemo& memo,
    const API_EdgeTrimID* edgeTrimSideType = nullptr,
    const API_OverriddenAttribute* sideMaterial = nullptr,
    bool processVertexIDs = false);

GS::Optional<GS::UniString> BuildSlabMemoFromGeometry (
    API_Element& element,
    API_ElementMemo& memo,
    GS::Array<GS::ObjectState>& polygonOutline,
    const GS::Array<GS::ObjectState>& polygonArcs,
    const GS::Array<GS::ObjectState>& holes);

// ACAPI_Favorite_Get, except that it refuses an Analytical Support, Point Load, Edge (Line) Load or
// Surface Load Favorite with APIERR_REFUSEDCMD without asking Archicad. Archicad 29 ends while it hands
// out their settings as an API_Element, and nothing can catch it (#3289): for a support it throws
// (AMIO::AM2AMIO_AnalyticalSupportSettings) and aborts, as in #1704 through
// Favorite::GetOldElementDefault; for a load it dereferences a null pointer (AMElem::Load::GetDrawIndex).
// Analytical Link Favorites read fine. APIERR_REFUSEDCMD is what Archicad itself answers for a Drawing
// Favorite, so callers that skip a refused Favorite or fall back on the Favorite manager
// (GetFavoriteDetails) do the same for these. Only from Archicad 29, where the Favorite manager gives a
// Favorite's type without building its settings; before, it is ACAPI_Favorite_Get. Every caller of
// ACAPI_Favorite_Get goes through it. Defined in FavoritesCommands.cpp.
GSErrCode GetFavoriteRefusingAnalyticalSupportsAndLoads (API_Favorite& favorite);

// The kind of the current window ("section", "3D document", ...) when it is a viewpoint that is not
// set to Auto-rebuild Model: changing its renovation filter (#3107) or its graphic override combination
// (#4038) makes Archicad open a modal warning that a JSON command cannot answer. Nothing otherwise. Defined in NavigatorCommands.cpp.
GS::Optional<GS::UniString> GetNonAutoRebuildViewpointOfCurrentWindow ();

// The names of every Favorite of the project. From Archicad 29 the Favorite manager lists them all, also
// those of the MEP and Analytical element types (API_ExternalElemID with a class ID), which a loop over
// ACAPI_Favorite_GetNum from API_FirstElemType to API_LastElemType never reaches (#3746); before Archicad 29,
// that loop, a type ACAPI_Favorite_GetNum refuses skipped. Defined in FavoritesCommands.cpp.
GS::Array<GS::UniString> GetAllFavoriteNames ();

// One Solid Element Operation link of an element, seen from that element: the element at its other
// end, and the link's operation and flags.
struct SolidElementLink {
    API_Guid                other = APINULLGuid;
    API_SolidOperationID    operation = APISolid_Substract;
    GSFlags                 flags = 0;
};

// The Solid Element Operation links an element takes part in, read before the element is deleted and
// made again, so that the new one can be linked the same way. On Archicad 27
// ACAPI_Element_SolidLink_GetFlags is missing from the API library and the shim in MigrationHelper.hpp
// answers 0, so the links come back there without their flags.
struct SolidElementLinksOfElement {
    GS::Array<SolidElementLink> operators;  // the elements that cut it: it is their target
    GS::Array<SolidElementLink> targets;    // the elements it cuts: it is their operator
};

// Reads every Solid Element Operation link of elemGuid. Defined in CommandBase.cpp.
GSErrCode GetSolidElementLinksOfElement (const API_Guid& elemGuid, SolidElementLinksOfElement& links);

// Whether the element is in the floor plan database (model elements and the 2D elements drawn
// on the floor plan). False when its database cannot be determined. Defined in CommandBase.cpp.
bool IsElementInFloorPlanDatabase (const API_Guid& elemGuid);

// Drags the element by moveVector with ACAPI_Element_Edit (APIEdit_Drag), as MoveElements does;
// withCopy drags a copy and leaves the original. Defined in CommandBase.cpp.
GSErrCode MoveElement (const API_Guid& elemGuid, const API_Vector3D& moveVector, bool withCopy);

// Pushes the named favorite into the tool defaults of expectedTypeId, so a subsequent
// ACAPI_Element_GetDefaults returns the favorite's settings as the baseline for a new
// element. Mirrors ApplyFavoritesToElementDefaultsCommand: the element state plus the
// favorite's classifications, category values and user properties (some favorites are
// rejected by the create call without that extra metadata). Returns APIERR_REFUSEDPAR
// when the favorite belongs to a different element type. Defined in
// ExtendedElementCommands.cpp, next to the Window/Door specific variant.
// A favorite can keep a layer the project no longer has (it was deleted after the favorite was
// saved), and Archicad then refuses the whole favorite with APIERR_BADINDEX (#4108). With
// missingLayer, such a favorite is applied on the Archicad Layer and *missingLayer gets the
// favorite's layer index (0 when its layer is there); the caller puts that index back into the
// new element's header after ACAPI_Element_GetDefaults, so the item's layerIndex replaces it or
// GetMissingDefaultLayerError refuses the item naming the favorite. Without missingLayer such a
// favorite is not applied and APIERR_BADINDEX is returned.
GSErrCode ApplyFavoriteToElementDefaults (const GS::UniString& favoriteName, API_ElemTypeID expectedTypeId, Int32* missingLayer = nullptr);

// Why ApplyFavoriteToElementDefaults (or a type's own variant of it) failed, for the error
// "Failed to apply favoriteName '...' to the <type> defaults: <reason>.": a favorite of another
// type (APIERR_REFUSEDPAR), no favorite of this name (APIERR_BADNAME), else that Archicad refused
// its settings. Defined in ExtendedElementCommands.cpp.
GS::UniString GetApplyFavoriteFailureReason (GSErrCode err, const GS::UniString& elemTypeName);

// Makes the database of the given window type (e.g. the floor plan or the 3D model) the current
// database (not the front window) and reports in `switched` whether it had to; the caller puts
// `previousDatabase` back when it did. Defined in ExtendedElementCommands.cpp.
GSErrCode SwitchCurrentDatabase (API_WindowTypeID databaseType, API_DatabaseInfo& previousDatabase, bool& switched);

inline GSErrCode SwitchCurrentDatabaseToFloorPlan (API_DatabaseInfo& previousDatabase, bool& switched)
{
    return SwitchCurrentDatabase (APIWind_FloorPlanID, previousDatabase, switched);
}

// Calls an Archicad API function that may throw a C++ exception out of Archicad and returns its
// error code, or APIERR_GENERAL with `outThrown` set when it threw. Uncaught, such an exception ended
// the undoable command or closed Archicad; caught, only that one item gets an error. Found in
// ACAPI_GraphicalOverride_CreateOverrideRule / ChangeOverrideRule for a criterion they cannot use
// (e.g. "is not" on a multiple choice option set property, Archicad 29), and in the cut functions
// of ACAPI_CuttingPlane for a mesh with smooth ridges and a level line (MeshBodyEditor::
// PgonToPolygon2DData, Archicad 29, #4533). An access violation is no C++ exception and is not caught.
template <typename ApiCall>
GSErrCode CallCatchingArchicadException (const ApiCall& apiCall, bool& outThrown)
{
    outThrown = false;
    try {
        return apiCall ();
    } catch (...) {
        outThrown = true;
        return APIERR_GENERAL;
    }
}

// Makes one database of a scan over every view and layout database the current one, and tells
// whether to scan it. A database Archicad answers does not exist (APIERR_BADDATABASE) holds no
// element and is skipped without a warning: a view that was never generated (#3527), or a
// database whose window was never opened, such as a new 3D Document's, which Archicad lists
// but answers this way until it is opened (#3159, #3814). Any other failure is named in
// `warnings`, with its error code.
bool ChangeToScannedDatabase (const API_DatabaseInfo& database, GS::Array<GS::UniString>& warnings);

bool LoadElementHeaderByGuid (const API_Guid& elementGuid, API_Elem_Head& elementHeader);
bool DoesElementExist (const API_Guid& elementGuid, API_ElemTypeID expectedTypeId);

// Why an element on this layer cannot be created or changed: APIERR_LOCKEDLAY with the reason
// "its layer is locked", APIERR_HIDDENLAY with "its layer is hidden", or NoError when the layer
// is shown and unlocked.
GSErrCode GetLayerChangeError (const API_AttributeIndex& layer, GS::UniString& reason);

// The tool defaults (or a favorite) of a project opened from an office template can name a layer the
// project does not have, and Archicad refuses such a new element with APIERR_BADINDEX (#3738). Call
// it after the defaults, the favorite and the item's layerIndex are applied and before
// ACAPI_Element_Create: when the item gave no positive "layerIndex" and the layer of the new element
// is not in the project (layer 0, which Archicad fills in itself, is left alone), it returns the
// error item (APIERR_BADINDEX) that names the layer and whether it came from the favorite of the
// item or from the tool defaults, and the element must not be created. The element is never put on
// another layer the request did not ask for: that would hide a misconfigured template from
// layer-based views, combinations and takeoffs. takesLayerIndex: whether the command accepts
// layerIndex, so the error says to pass it (otherwise to change the defaults).
GS::Optional<GS::ObjectState> GetMissingDefaultLayerError (const API_Elem_Head& header, const GS::ObjectState* item, bool takesLayerIndex);

// Reads the Element ID of an element, the "id" of GetDetailsOfElements: with
// ACAPI_Element_GetElementInfoString, or the elemInfoString memo part when that fails.
// Defined in CommandBase.cpp.
GSErrCode GetElementId (const API_Guid& elementGuid, GS::UniString& id);

// Writes the Element ID of an existing element with ACAPI_Element_ChangeElementInfoString
// (APIDb_ChangeElementInfoStringID before Archicad 27) and reads it back with GetElementId:
// APIERR_REFUSEDPAR when Archicad did not keep it. When that call refuses the element
// (APIERR_BADID, APIERR_BADELEMENTTYPE) the elemInfoString memo part is tried instead, and an
// ID that is not kept then answers with that call's refusal. From Archicad 29 a failed write on a
// line, arc, circle, polyline, spline or hotspot, which have no Element ID, always answers
// APIERR_BADELEMENTTYPE, as the Create* commands document (#2762). Must be called inside an
// undoable command. Defined in CommandBase.cpp.
GSErrCode ChangeElementId (const API_Guid& elementGuid, const GS::UniString& id);

// Deletes a new element that a create command could not finish (its id or a later setting could
// not be written) and returns the end of the item's error message: "so it was not created", or,
// when Archicad refuses the delete too, that the element was left in the project, with its guid,
// so the caller is never told that an existing element does not exist (#2632). Must be called
// inside an undoable command. Defined in CommandBase.cpp.
GS::UniString DeleteUnfinishedElement (const API_Guid& elementGuid);

// The model lives in the floor plan database, which the 3D window shows: with a section,
// elevation, worksheet or layout current, ACAPI_ModelAccess_GenerateModelWithSeparateComponents
// and ACAPI_ModelAccess_Get3DInfo fail with APIERR_BADDATABASE (#3573), ACAPI_Element_Create
// refuses a morph, and the MEP create calls put the new element in that database instead of the
// model. So the current database (not the visible window) is the floor plan while the scope
// lives, unless the floor plan or the 3D window is current already, and the previous one is put
// back on every exit path. GetError is the error of making the floor plan current, or NoError.
// The constructor and destructor are defined in CommandBase.cpp, where MigrationHelper.hpp gives
// the database calls their names before Archicad 27.
class ModelDatabaseScope
{
public:
    ModelDatabaseScope ();
    ~ModelDatabaseScope ();

    ModelDatabaseScope (const ModelDatabaseScope&) = delete;
    ModelDatabaseScope& operator= (const ModelDatabaseScope&) = delete;

    GSErrCode GetError () const { return error; }

private:
    API_DatabaseInfo    previousDatabase = {};
    bool                switched = false;
    GSErrCode           error = NoError;
};
