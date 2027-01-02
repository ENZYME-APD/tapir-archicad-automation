#pragma once

#include "CommandBase.hpp"
#include "ElementCreationCommands.hpp"
#include "ObjectState.hpp"
#include <initializer_list>

// Replaces each "elementId" result whose element no longer exists with an error carrying
// droppedMessage: Archicad can remove a new element when the undoable command that created it
// ends (#2505). Run after that command; ExecuteCommands runs it after the batch's undo step.
void ReplaceDroppedElementsWithErrors (GS::Array<GS::ObjectState>& results, const GS::UniString& droppedMessage);
// The error of a new dimension of CreateAssociativeDimensions or CreateAssociativeDimensionsOnSection
// that Archicad removed when the undo step that created it ended (#2505, #3922).
extern const char* const AssociativeDimensionDroppedMessage;
extern const char* const AssociativeDimensionOnSectionDroppedMessage;

GS::Optional<GS::UniString> BuildMeshPolyMemoFromGeometry (
    API_Element& elem,
    API_ElementMemo& memo,
    GS::Array<GS::ObjectState>& polygonCoordinates,
    const GS::Array<GS::ObjectState>& polygonArcs,
    const GS::Array<GS::ObjectState>& holes);

// Gives an existing slab a new outline and holes (in the format of ModifySlabs), keeping the trim
// and side surface of every edge that lies on an old edge. Used by SplitElements.
GS::Optional<GS::UniString> ChangeSlabPolygonKeepingEdges (
    const API_Element& slab,
    GS::Array<GS::ObjectState>& polygonOutline,
    const GS::Array<GS::ObjectState>& polygonArcs,
    const GS::Array<GS::ObjectState>& holes,
    GSErrCode& err);

// The begCut and endCut of CreateBeams, ModifyBeams (#3238), CreateColumns and ModifyColumns
// (#3299): the cut at the start and at the end of a beam, at the bottom and at the top of a
// column, the first and the last of its nSegments + 1 cuts.
struct EndCuts {
    GS::Optional<API_AssemblySegmentCutData> begCut;
    GS::Optional<API_AssemblySegmentCutData> endCut;

    bool HasAny () const { return begCut.HasValue () || endCut.HasValue (); }
};

// Reads begCut and endCut of an item; returns an error text for a wrong one.
GS::Optional<GS::UniString> GetEndCuts (const GS::ObjectState& item, EndCuts& cuts);

// Writes the given end cuts into a Beam or a Column and reads them back; a cut Archicad did not
// keep returns APIERR_REFUSEDPAR with errorMessage naming the value sent and read back.
GSErrCode ApplyEndCuts (const API_Guid& elemGuid, const EndCuts& cuts, GS::UniString& errorMessage);

void BuildMeshSublinesMemoFromGeometry (
    API_Element& elem,
    API_ElementMemo& memo,
    const GS::Array<GS::ObjectState>& sublines);

// Shared by CreateSlabsCommand (ElementCreationCommands.cpp) and ModifySlabsCommand: applies the
// 'structureType' / 'buildingMaterialId' / 'compositeId' fields of details to element.slab.
// mask may be nullptr on create. Returns an error text on an invalid or conflicting selection.
GS::Optional<GS::UniString> ApplySlabStructure (
    API_Element& element,
    API_Element* mask,
    const GS::ObjectState& details,
    bool& changed);

// The names of the witness line forms (API_WitnessID) and of the dimension markers (API_MarkerID,
// #/DimensionMarker) of the dimension commands, shared by the linear dimension commands and the
// angle dimension commands (ElementCreationCommands.cpp). The Parse functions return false for an
// unknown name.
GS::UniString WitnessFormToString (API_WitnessID witnessForm);
bool ParseWitnessFormString (const GS::UniString& witnessForm, API_WitnessID& result);
GS::UniString DimensionMarkerName (API_MarkerID markerType);
bool ParseDimensionMarkerName (const GS::UniString& markerName, API_MarkerID& result);

// The settings of an Interior Elevation and of each of its segments (#/InteriorElevationDetails),
// read by GetDetailsOfElements (#2851).
void AddInteriorElevationDetails (const API_Element& elem, GS::ObjectState& os);

// Apply surface, cut fill and cover fill settings to the element and its mask.
// Creation discards the mask. A missing attribute returns an error before any write.
GS::Optional<GS::UniString> ApplyColumnSurfaceAndFillSettings (API_Element& element, API_Element& mask, const GS::ObjectState& details, bool& changed);
// Names zoneRel of a column (starting with a space) when details gives it and the stored column
// does not have the wanted value (#3693); empty otherwise.
GS::UniString GetColumnZoneRelNotKept (const API_ColumnType& wanted, const API_ColumnType& stored, const GS::ObjectState& details);
// Writes width and height (a column's depth) of a column or beam segment; see the definition.
void ApplySectionSize (API_AssemblySegmentData& segment, const GS::Optional<double>& width, const GS::Optional<double>& height, bool hasIsWidthAndHeightLinked, bool isWidthAndHeightLinked);
GS::Optional<GS::UniString> ApplyBeamSurfaceAndFillSettings (API_Element& element, API_Element& mask, const GS::ObjectState& details, bool& changed);
GS::Optional<GS::UniString> ApplySlabSurfaceAndFillSettings (API_Element& element, API_Element& mask, const GS::ObjectState& details, bool& changed);

// The building material (buildingMaterialId) and the top, side and bottom surface overrides
// (topMaterial, sideMaterial, bottomMaterial, materialsChained) of a Mesh, shared by CreateMeshes
// and ModifyMeshes (#2630). On a new element a given building material first clears the surface
// overrides (the given ones are written after it); ModifyMeshes keeps them. Returns an error,
// before anything is written, when a given attribute does not exist.
GS::Optional<GS::UniString> ApplyMeshStructureAndSurfaces (API_Element& element, API_Element& mask, const GS::ObjectState& details, bool isNewElement, bool& changed);

// The floor plan and section settings API_MeshType has (#2630): story visibility of the contour
// (visibility) and of the cover fill (fillVisibility), the cut fill pens (cutFillPen,
// cutFillBackgroundPen; before Archicad 27 through penOverride), sectionContourPen and the cover
// fill (floorFill, #/MeshFloorFill), shared by CreateMeshes and ModifyMeshes. Only the given keys
// and fields change. Returns an error, before anything is written, when a given fill does not exist.
GS::Optional<GS::UniString> ApplyMeshFloorPlanAndSection (API_Element& element, API_Element& mask, const GS::ObjectState& details, bool& changed);

// The extrusion body of an Opening element, in world coordinates: the outline lies in the plane through
// anchorPoint spanned by xAxis and yAxis, as a box from profileXMin to profileXMax along xAxis and from
// profileYMin to profileYMax along yAxis, and is extruded along extrusionDirection from extrusionStart to
// extrusionEnd (either may be infinite). Archicad 29 and later; used by Get3DBoundingBoxes.
struct OpeningExtrusionBody {
    API_Coord3D anchorPoint;
    API_Vector3D xAxis;
    API_Vector3D yAxis;
    API_Vector3D extrusionDirection;
    double profileXMin;
    double profileXMax;
    double profileYMin;
    double profileYMax;
    double extrusionStart;
    double extrusionEnd;
    GS::Array<API_Guid> cutElements;
};

GSErrCode GetOpeningExtrusionBody (const API_Guid& openingGuid, OpeningExtrusionBody& body);

// The world height of the anchor point of an Opening (API_OpeningID): its home story's level
// plus its anchor altitude. Used by SetDetailsOfElements' keepPosition (#3161).
struct OpeningAnchorLevel {
    API_Guid openingGuid;
    double   anchorLevel;
};

// The Openings whose parent element is parentGuid and that have an anchor altitude (a
// Horizontal or Aligned constraint), each with the world height of its anchor point.
GS::Array<OpeningAnchorLevel> GetOpeningAnchorLevelsOfParent (const API_Guid& parentGuid, const Stories& stories);

// Puts the anchor point of each Opening back at the world height it had, by changing its
// anchor altitude, and reads it back. Returns an error message, empty when all are back.
GS::UniString RestoreOpeningAnchorLevels (const GS::Array<OpeningAnchorLevel>& anchorLevels, const Stories& stories);

class CreateWallsCommand : public CreateElementsCommandBase
{
public:
    CreateWallsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GS::Optional<GS::ObjectState> CreateElement (API_Element& element, API_ElementMemo& memo, const GS::ObjectState& parameters) const override;
    virtual GSErrCode AfterCreate (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
};

class CreateBeamsCommand : public CreateElementsCommandBase
{
public:
    CreateBeamsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GSErrCode AfterCreate (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
    virtual GSErrCode AfterCreateWithReason (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const override;
    virtual GS::UniString GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
    virtual bool HasSettingsToCheckAfterCommand (const GS::ObjectState& parameters) const override;
    virtual GS::UniString GetSettingsNotKeptAfterCommand (const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;

private:
    // The segment length schemes SetTypeSpecificParameters gave the item being created, written
    // again by AfterCreate when Archicad stored other ones (#3086).
    mutable GS::Array<API_AssemblySegmentSchemeData> requestedSchemes;
};

class CreateStairsCommand : public CreateElementsCommandBase
{
public:
    CreateStairsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
protected:
    virtual GS::UniString GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
    virtual bool HasSettingsToCheckAfterCommand (const GS::ObjectState& parameters) const override;
    virtual GS::UniString GetSettingsNotKeptAfterCommand (const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
    virtual GS::UniString GetCreateFailureContext (const API_Element& requestedElement, const API_ElementMemo& memo, const GS::ObjectState& parameters) const override;
};

class CreateShellsCommand : public CreateElementsCommandBase
{
public:
    CreateShellsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GS::UniString GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
    virtual bool HasSettingsToCheckAfterCommand (const GS::ObjectState& parameters) const override;
    virtual GS::UniString GetSettingsNotKeptAfterCommand (const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
};

class CreateSkylightsCommand : public CreateElementsCommandBase
{
public:
    CreateSkylightsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GS::Optional<GS::ObjectState> CreateElement (API_Element& element, API_ElementMemo& memo, const GS::ObjectState& parameters) const override;
    virtual GSErrCode AfterCreate (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
    virtual GS::UniString GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
};

class CreateRadialDimensionsCommand : public CreateElementsCommandBase
{
public:
    CreateRadialDimensionsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GSErrCode AfterCreateWithReason (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const override;

private:
    // Kept here because CreateElementsCommandBase calls ACAPI_Element_Create after
    // SetTypeSpecificParameters has returned (note.contentUStr and prefixUStr point to them).
    mutable GS::UniString customText;
    mutable GS::UniString prefix;
};

// Changes the settings of existing radial dimensions with the keys CreateRadialDimensions takes and
// GetDetailsOfElements returns (#3133).
class ModifyRadialDimensionsCommand : public CommandBase
{
public:
    ModifyRadialDimensionsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class SolveStairBaselineCommand : public CommandBase
{
public:
    SolveStairBaselineCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyStairsCommand : public CommandBase
{
public:
    ModifyStairsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class RecreateStairsCommand : public CommandBase
{
public:
    RecreateStairsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class RecreateCurtainWallsCommand : public CommandBase
{
public:
    RecreateCurtainWallsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class RecreateRailingsCommand : public CommandBase
{
public:
    RecreateRailingsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class RecreateWindowsCommand : public CommandBase
{
public:
    RecreateWindowsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class RecreateDoorsCommand : public CommandBase
{
public:
    RecreateDoorsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class RecreateZonesCommand : public CommandBase
{
public:
    RecreateZonesCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class RecreateAngleDimensionsCommand : public CommandBase
{
public:
    RecreateAngleDimensionsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class RecreateSkylightsCommand : public CommandBase
{
public:
    RecreateSkylightsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateWindowsCommand : public CommandBase
{
public:
    CreateWindowsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateDoorsCommand : public CommandBase
{
public:
    CreateDoorsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateOpeningsCommand : public CommandBase
{
public:
    CreateOpeningsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class GetOpeningDetailsCommand : public CommandBase
{
public:
    GetOpeningDetailsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class SetOpeningDetailsCommand : public CommandBase
{
public:
    SetOpeningDetailsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateMorphsCommand : public CommandBase
{
public:
    CreateMorphsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateRoofsCommand : public CommandBase
{
public:
    CreateRoofsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateAssociativeDimensionsCommand : public CommandBase
{
public:
    CreateAssociativeDimensionsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateAssociativeDimensionsOnSectionCommand : public CommandBase
{
public:
    CreateAssociativeDimensionsOnSectionCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateWallThicknessDimensionsCommand : public CommandBase
{
public:
    CreateWallThicknessDimensionsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyWallsCommand : public CommandBase
{
public:
    ModifyWallsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyBeamsCommand : public CommandBase
{
public:
    ModifyBeamsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifySlabsCommand : public CommandBase
{
public:
    ModifySlabsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyCurtainWallsCommand : public CommandBase
{
public:
    ModifyCurtainWallsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyCurtainWallFramesCommand : public CommandBase
{
public:
    ModifyCurtainWallFramesCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyCurtainWallPanelsCommand : public CommandBase
{
public:
    ModifyCurtainWallPanelsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyCurtainWallClassesCommand : public CommandBase
{
public:
    ModifyCurtainWallClassesCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyColumnsCommand : public CommandBase
{
public:
    ModifyColumnsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyWindowsCommand : public CommandBase
{
public:
    ModifyWindowsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyMorphsCommand : public CommandBase
{
public:
    ModifyMorphsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyRoofsCommand : public CommandBase
{
public:
    ModifyRoofsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyShellsCommand : public CommandBase
{
public:
    ModifyShellsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyDoorsCommand : public CommandBase
{
public:
    ModifyDoorsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifySkylightsCommand : public CommandBase
{
public:
    ModifySkylightsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyOpeningsCommand : public CommandBase
{
public:
    ModifyOpeningsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateSectionsCommand : public CommandBase
{
public:
    CreateSectionsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifySectionsCommand : public CommandBase
{
public:
    ModifySectionsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateInteriorElevationsCommand : public CommandBase
{
public:
    CreateInteriorElevationsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyAssociativeDimensionsCommand : public CommandBase
{
public:
    ModifyAssociativeDimensionsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

// Adds the settings of a linear dimension (API_DimensionID) to the details GetDetailsOfElements
// returns, with the keys ModifyAssociativeDimensions takes.
void AddDimensionDetails (GS::ObjectState& details, const API_Element& element);

// Adds the line pen, marker and text placement of a linear dimension's settings with the keys of
// AddDimensionDetails; it reads nothing but the element, so it also reads a Favorite. Not the text
// height, pen, frame and font (defNote), which a Dimension Favorite does not give (#4461).
void AddDimensionLineSettings (GS::ObjectState& details, const API_Element& element);

// Adds the stored data and settings of a radial dimension (API_RadialDimensionID) to the details
// GetDetailsOfElements returns (#2660).
void AddRadialDimensionDetails (GS::ObjectState& details, const API_Element& element);

// The Rules and Standards of a stair (API_StairRulesData), with the keys of the StairRules
// definition: GetDetailsOfElements and SolveStairBaseline return them (#2531, #2526).
GS::ObjectState CreateStairRulesObjectState (const API_StairRulesData& rules);

// The headroom of a stair (API_StairHeadroomData), with the keys of the StairHeadroom definition:
// GetDetailsOfElements returns it (#2857).
GS::ObjectState CreateStairHeadroomObjectState (const API_StairHeadroomData& headroom);

class CreateElevationsCommand : public CommandBase
{
public:
    CreateElevationsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class GetSectionsAndElevationsDetailsCommand : public CommandBase
{
public:
    GetSectionsAndElevationsDetailsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class SetSectionsAndElevationsDetailsCommand : public CommandBase
{
public:
    SetSectionsAndElevationsDetailsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class SetInteriorElevationsDetailsCommand : public CommandBase
{
public:
    SetInteriorElevationsDetailsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class GetDimensionDataCommand : public CommandBase
{
public:
    GetDimensionDataCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class GetOpeningTransformationsCommand : public CommandBase
{
public:
    GetOpeningTransformationsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyMeshesCommand : public CommandBase
{
public:
    ModifyMeshesCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class GetOpeningFloorPlanParametersCommand : public CommandBase
{
public:
    GetOpeningFloorPlanParametersCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class SetOpeningFloorPlanParametersCommand : public CommandBase
{
public:
    SetOpeningFloorPlanParametersCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class GetOpeningSymbolParametersCommand : public CommandBase
{
public:
    GetOpeningSymbolParametersCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class SetOpeningSymbolParametersCommand : public CommandBase
{
public:
    SetOpeningSymbolParametersCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class GetOpeningDefaultCommand : public CommandBase
{
public:
    GetOpeningDefaultCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class SetOpeningDefaultCommand : public CommandBase
{
public:
    SetOpeningDefaultCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class PlaceOpeningsCommand : public CommandBase
{
public:
    PlaceOpeningsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateDetailMarkersCommand : public CommandBase
{
public:
    CreateDetailMarkersCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateWorksheetMarkersCommand : public CommandBase
{
public:
    CreateWorksheetMarkersCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyDetailMarkersCommand : public CommandBase
{
public:
    ModifyDetailMarkersCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyRailingsCommand : public CommandBase
{
public:
    ModifyRailingsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};
// Writes the fields of fieldMask of wanted on the stored element (wanted.header.guid) and reads
// them back, until a write path keeps them all: ACAPI_Element_Change with fieldMask, the same with every
// byte of each given field marked (Archicad keeps some fields only then), ACAPI_Element_ChangeParameters,
// and ACAPI_Element_Change with every mask bit set. wanted must be original with only the given fields
// changed, since the last one writes it whole. notKept compares what was written with what was read back
// and names the given fields that differ (empty: all kept). Answers an empty text when every field was kept;
// otherwise the element is put back as original (the element as read before the change) with
// PutElementBack, the same comparer telling whether it reads as before, and the text names the
// fields Archicad did not keep and whether the element was put back. err is the error code to
// answer the item with. With putBack false (a new element the caller deletes) it is not put back and
// the text only names the fields.
GS::UniString ChangeFieldsAndReadBack (const API_Element& original, const API_Element& wanted, const API_Element& fieldMask,
                                       const ElementCompare& notKept, GSErrCode& err, bool putBack = true);

// For a create command's GetSettingsNotKept: reads the new element back, lets apply write the given
// fields into a copy of it (and mark them in a mask), and writes those that differ (notKept) once more
// with ChangeFieldsAndReadBack (every write path). Answers an empty text when every field is kept in the
// end, otherwise one that names those that are not (the caller deletes the new element).
GS::UniString KeepFieldsOfNewElement (const API_Guid& newElementGuid,
                                      const std::function<void (API_Element& wanted, API_Element& mask)>& apply,
                                      const std::function<GS::UniString (const API_Element& wanted, const API_Element& got, const API_Element& mask)>& notKept);

// For a create command's GetSettingsNotKeptAfterCommand: reads the element back, lets apply write the
// given fields into a copy of it (and mark them in a mask), and answers notKept (wanted, read back,
// mask) with a leading space, or an empty text when every given field reads back as written.
GS::UniString FieldsNotKeptOnElement (const API_Guid& elementGuid,
                                      const std::function<void (API_Element& wanted, API_Element& mask)>& apply,
                                      const std::function<GS::UniString (const API_Element& wanted, const API_Element& got, const API_Element& mask)>& notKept);

// The given fields (marked in mask, every byte of each compared) that differ between an element as it was
// and as it is: their paths, or an empty text.
GS::UniString CompareGivenFields (const API_Element& before, const API_Element& after, const API_Element& mask);

// Puts the fields of mask, and the home story and layer, of an element back as they were in original, with
// the given memo parts, and reads them back: empty when it reads as before, otherwise what did not. A shell
// that was flipped is flipped back first (Archicad keeps isFlipped only when the shell is created).
// memoOnItsOwn writes the memo with ACAPI_Element_ChangeMemo, as the outline of a single-plane roof is written.
// maskAsWritten is the mask the fields were written with (first bytes only). Before Archicad 29, where there
// is no field table and mask marks the 8 bytes around each written field, the fields are put back with it
// first, and with mask only when they do not read back.
GS::UniString PutGivenFieldsBack (const API_Element& original, const API_Element& mask, const API_ElementMemo* originalMemo = nullptr,
                                  UInt64 memoMask = 0, bool memoOnItsOwn = false, const API_Element* maskAsWritten = nullptr);

// PutGivenFieldsBack, and then every byte of the element's type compared (its struct holds no pointers).
GS::UniString PutWholeElementBack (const API_Element& original, const API_Element& mask, size_t typeSize,
                                   const API_ElementMemo* originalMemo, UInt64 memoMask, const API_Element* maskAsWritten = nullptr);

// What an item of a Modify command wrote so far: the element as it was before the first write, the fields
// written since (one mask for all writes) and the memo parts as they were. PutBackIfFailed puts all of it
// back when the item fails after a write.
class ElementWrites {
public:
    ElementWrites (const API_Element& original, const char* what);
    ~ElementWrites ();
    ElementWrites (const ElementWrites&) = delete;
    ElementWrites& operator= (const ElementWrites&) = delete;

    // Adds the fields of a write: those of fieldMask, and those wanted holds another value of than before;
    // withMemo when it wrote the memo parts of KeepMemo too (only then they are put back).
    void                Add (const API_Element& before, const API_Element& wanted, const API_Element& fieldMask, bool withMemo = false);
    // Copies the fields written so far, as they are stored now, into the element the rest of the item is
    // written from: Archicad reads more of it than the masked fields.
    void                TakeWrittenFields (API_Element& element) const;
    // Keeps the memo parts as they are now, before a write changes them.
    GSErrCode           KeepMemo (UInt64 parts, bool changedOnItsOwn = false);
    // Something else of the item was written, which is not put back.
    void                AddOther () { otherWritten = true; }
    // Forgets the writes: they were put back, or cannot be.
    void                Clear ();

    bool                Any () const { return written; }
    const API_Element&  Original () const { return original; }
    const API_Element&  Mask () const { return mask; }
    // The masks of the writes as they were given to Add, without the bytes Add marks around them.
    const API_Element&  MaskAsWritten () const { return maskAsWritten; }
    const API_ElementMemo&  OriginalMemo () const { return originalMemo; }
    GS::UniString       PutBack () const;
    // The result of the item: a failed one after a write is put back first and says so.
    GS::ObjectState     PutBackIfFailed (const GS::ObjectState& result);

private:
    API_Element         original;
    API_Element         mask = {};
    API_Element         maskAsWritten = {};
    API_ElementMemo     originalMemo = {};
    UInt64              memoMask = 0;
    bool                memoOnItsOwn = false;
    bool                memoWritten = false;
    bool                written = false;
    bool                otherWritten = false;
    const char*         what;
};

// Calls PutBackIfFailed for the result an item pushes while this object lives, on every path out of it.
class PutBackOnFailedResult {
public:
    PutBackOnFailedResult (GS::Array<GS::ObjectState>& results, ElementWrites& writes) : results (results), writes (writes), first (results.GetSize ()) {}
    ~PutBackOnFailedResult ()
    {
        if (results.GetSize () > first) {
            results[first] = writes.PutBackIfFailed (results[first]);
        }
    }
    PutBackOnFailedResult (const PutBackOnFailedResult&) = delete;
    PutBackOnFailedResult& operator= (const PutBackOnFailedResult&) = delete;

private:
    GS::Array<GS::ObjectState>& results;
    ElementWrites&              writes;
    UIndex                      first;
};

// For a Modify command: lets apply write the given keys of an item into a copy of element and mark
// them in a mask (it answers whether any was given), and writes them on their own, first, with
// ChangeFieldsAndReadBack (every write path), reading them back with notKept (wanted, read back,
// mask); types are the element types that take them (another one fails the item). When Archicad did not keep one, answers the failed result to give for the item (naming the
// fields; the element is put back as it was and read back); otherwise answers nothing, with the write added
// to writes, whose PutBackIfFailed puts it back when the item fails later. Call it after the item was
// validated. what names the element ("beam").
GS::Optional<GS::ObjectState> WriteFieldsFirstAndReadBack (const API_Element& element, const char* what, std::initializer_list<API_ElemTypeID> types,
                                                           const std::function<bool (API_Element& wanted, API_Element& mask)>& apply,
                                                           const std::function<GS::UniString (const API_Element& wanted, const API_Element& got, const API_Element& mask)>& notKept,
                                                           ElementWrites& writes);

class CreateWallEndsCommand : public CommandBase
{
public:
    CreateWallEndsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};
