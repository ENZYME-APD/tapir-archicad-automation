#pragma once

#include "CommandBase.hpp"

// Shared with SetDetailsOfElementsCommand (ElementCommands.cpp): fills the memo's
// textContent/paragraphs handles and updates the API_TextType fields (nLine, useEolPos,
// nonBreaking, width, height) for the given content.
void SetTextContentAndParagraphs (API_ElementMemo& memo, API_TextType& textData, const GS::UniString& text);
// The memo mask for writing the content built by SetTextContentAndParagraphs/ApplyTextContent
// with ACAPI_Element_Change. Before Archicad 28 the content is UTF-16 with character offsets
// (charCode CC_UniCode), which the *Uni masks declare. With the plain masks every content or
// height change of a text with two or more characters failed on Archicad 26 (#759) while a
// one-character text and ACAPI_Element_Create, which takes no memo mask and goes by the
// element's charCode, worked: that is the pattern of ACAPI_Element_Change taking the handle as
// an 8-bit string, which ends at the first character's high zero byte, so only a one-character
// text has paragraph/run ranges that fit. From Archicad 28 the content is a GS::UniString and
// the plain masks are the only ones.
#ifdef ServerMainVers_2800
constexpr UInt64 TextContentMemoMask = APIMemoMask_TextContent | APIMemoMask_Paragraph;
#else
constexpr UInt64 TextContentMemoMask = APIMemoMask_TextContentUni | APIMemoMask_ParagraphUni;
#endif
const char* JustificationToString (API_JustID just);
// Shared with GetDetailsOfElementsCommand (ElementCommands.cpp): the origin a level dimension
// measures from, as the "DimensionOrigin" schema names it.
const char* DimensionOriginToString (API_DimOriginID origin);
bool ParseDimensionOriginString (const GS::UniString& origin, API_DimOriginID& result);
API_JustID ParseJustificationString (const GS::UniString& justification);
// Shared with GetDetailsOfElementsCommand (ElementCommands.cpp): where the anchor point of a picture
// is, as ModifyPictures takes it in "position", so a picture read can be sent back where it is.
API_Coord GetPicturePosition (const API_PictureType& picture);

// Shared by CreateCurtainWallsCommand and ModifyCurtainWallsCommand (ExtendedElementCommands.cpp):
// rewrite a column/row pattern (API_CWSegmentPatternData) from a CurtainWallPattern object, and the
// pattern cells of a memo from CurtainWallPatternCell objects. Both return the reason on invalid input.
GS::Optional<GS::UniString> ApplyCurtainWallPattern (const GS::ObjectState& patternOS, const char* fieldName, API_CWSegmentPatternData& pattern);
GS::Optional<GS::UniString> ApplyCurtainWallPatternCells (const GS::Array<GS::ObjectState>& cells, const API_Element& element, API_ElementMemo& memo, bool patternChanged);
// Shared by GetDetailsOfElementsCommand (ElementCommands.cpp) and ModifyCurtainWallsCommand
// (ExtendedElementCommands.cpp): a vertex of the reference line of a vertical curtain wall between
// memo.coords as read and the floor plan (#3791). Archicad 25 and 26 give the memo.coords of a
// flipped vertical curtain wall back with y negated: after a flip the end of a reference line at
// y 940 read -940. They take written coordinates on the floor plan. From Archicad 27 on, and for a
// slanted or unflipped curtain wall, the coordinates are returned unchanged.
API_Coord CurtainWallMemoToFloorPlan (const API_CurtainWallType& curtainWall, const API_Coord& coord);

// The curved segments of a curtain wall's reference line in memo, indexed from 0 into its nVertices points
// as the arcs of CreateCurtainWalls and the referenceLineArcs of GetDetailsOfElements.
GS::Array<API_PolyArc> GetCurtainWallReferenceLineArcs (const API_CurtainWallType& curtainWall, const API_ElementMemo& memo, Int32 nVertices);
// Reads the curtain wall back and names the curved segments of wanted it does not have (starting with a
// space), or nothing when it has them all. Shared by CreateCurtainWalls and RecreateCurtainWalls.
GS::UniString GetCurtainWallArcsNotKept (const API_Guid& curtainWallGuid, const GS::Array<API_PolyArc>& wanted);

class CreateElementsCommandBase : public CommandBase
{
public:
    CreateElementsCommandBase (const GS::String& commandName, API_ElemTypeID elemTypeID, const GS::String& arrayFieldName);
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
protected:
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const = 0;
    // Called right after ACAPI_Element_Create with the element as SetTypeSpecificParameters
    // prepared it and the item's parameters, for what the create itself does not keep. An error
    // deletes the new element.
    virtual GSErrCode AfterCreate (const API_Element& /*requestedElement*/, const API_Guid& /*newElementGuid*/, const GS::ObjectState& /*parameters*/) const { return NoError; }
    // Creates the element SetTypeSpecificParameters prepared. The default calls ACAPI_Element_Create;
    // a command overrides it for what has to happen around the create itself (CreateWalls switches
    // the Wall tool default to a Basic structure for a polygonal wall, #2563). Returns the error
    // response of the item, or nothing when the element was created (element.header.guid is its guid).
    virtual GS::Optional<GS::ObjectState> CreateElement (API_Element& element, API_ElementMemo& memo, const GS::ObjectState& parameters) const;
    // Called after AfterCreate: reads the new element back and names the settings of the item
    // Archicad did not keep (each starting with a space). A non-empty text deletes the new element
    // and fails the item with it.
    virtual GS::UniString GetSettingsNotKept (const API_Element& /*requestedElement*/, const API_Guid& /*newElementGuid*/, const GS::ObjectState& /*parameters*/) const { return {}; }
    // Whether an item has settings GetSettingsNotKeptAfterCommand reads back once the undoable command
    // has ended (Archicad may drop them only then, #3693). False by default.
    virtual bool HasSettingsToCheckAfterCommand (const GS::ObjectState& /*parameters*/) const { return false; }
    // Called after the undoable command for such an item: reads the new element back and names the
    // settings Archicad did not keep (each starting with a space); a non-empty text deletes the new
    // element again and fails the item with it.
    virtual GS::UniString GetSettingsNotKeptAfterCommand (const API_Guid& /*newElementGuid*/, const GS::ObjectState& /*parameters*/) const { return {}; }
    // AfterCreate for a command that also says why the new element could not be finished: the
    // item's answer gives failureReason. The default calls AfterCreate and gives no reason.
    virtual GSErrCode AfterCreateWithReason (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& /*failureReason*/) const { return AfterCreate (requestedElement, newElementGuid, parameters); }
    // Called when ACAPI_Element_Create refused the item: the input it was refused with, for the
    // error message, since Archicad names no reason. Each part starts with a space; empty by default.
    virtual GS::UniString GetCreateFailureContext (const API_Element& /*requestedElement*/, const API_ElementMemo& /*memo*/, const GS::ObjectState& /*parameters*/) const { return {}; }
    // The error response of an item Archicad refused to create: GetCreateFailureContext, then each
    // index of the element the project does not hold (GetMissingIndicesOfNewElement, #3727).
    GS::ObjectState CreateFailureResponse (GSErrCode err, const API_Element& requestedElement, const API_ElementMemo& memo, const GS::ObjectState& parameters) const;
    // Called once inside the undoable command, with the database the elements would be created in
    // (the one given by databaseId, else the current one): a non-empty text says why this element
    // type cannot be placed there, and the call fails with it before anything is created. Empty by
    // default, so every database is accepted.
    virtual GS::UniString GetDatabaseRefusal (const API_DatabaseInfo& /*database*/) const { return {}; }
protected:
    GS::String     commandName;
    API_ElemTypeID elemTypeID;
    GS::String     arrayFieldName;
};

// Shared by SetDetailsOfElementsCommand (ElementCommands.cpp, where it is defined) and the optional
// "drawIndex" of the Create* commands (#3496): moves an element that is not a door, window or
// skylight to the Display Order level target (1-14), or to the default level of its type for 0,
// with the Bring Forward / Send Backward / Reset tools. It does not read the result back.
void MoveElementToDrawIndex (const API_Elem_Head& head, Int32 target);

// Optional "layerIndex" of the Create* commands: puts the new element on that layer instead of the layer
// of the favorite or of the tool defaults. Returns an error response for a missing or locked layer.
GS::Optional<GS::ObjectState> ApplyLayerIndexFromParameters (const GS::ObjectState& parameters, API_Element& element);
// The same for the commands whose layerIndex takes effect only when it is positive: 0 or a negative index
// keeps the layer of the favorite or of the tool defaults.
GS::Optional<GS::ObjectState> ApplyPositiveLayerIndexFromParameters (const GS::ObjectState& parameters, API_Element& element);

class CreateColumnsCommand : public CreateElementsCommandBase
{
public:
    CreateColumnsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GSErrCode AfterCreateWithReason (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const override;
    virtual GS::UniString GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
};

class CreateSlabsCommand : public CreateElementsCommandBase
{
public:
    CreateSlabsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
};

class CreateZonesCommand : public CreateElementsCommandBase
{
public:
    CreateZonesCommand ();
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
};

// The contour line and cover fill of a zone on the floor plan (contourLine, coverFill), shared by
// GetDetailsOfElements, SetDetailsOfElements and CreateZones. Apply only sets the given fields and,
// with a mask, marks them in it; it returns an error message for an unknown attribute id.
void AddZoneContourAndCoverFill (const API_ZoneType& zone, GS::ObjectState& details);
GS::Optional<GS::UniString> ApplyZoneContourAndCoverFill (const GS::ObjectState& details, API_ZoneType& zone, API_Element* mask);
// Reads a changed zone back and names each of coverFill.useLocalOrigo, locOrigo and fillAngle given
// in details, and linkToSettings.homeStoryDifference (#3773), that Archicad did not keep:
// ACAPI_Element_Change returns NoError while it leaves them as they were (#3409), so ModifyZones
// and SetDetailsOfElements fail the item instead of a success.
GS::Optional<GS::UniString> GetUnappliedZoneSettings (const API_Guid& guid, const GS::ObjectState& details, bool withBoundaryMethod = true);

// The element type of an element read with ACAPI_Element_Get. Archicad can read a circle back as an Arc
// (API_ArcID) whose whole flag is set, list it among the arcs too and make an Arc favorite of it (seen
// in Archicad 26, 29 and 30). This answers API_CircleID for such an arc, so a circle stays a Circle.
API_ElemTypeID GetElemTypeIdOfElement (const API_Element& element);

// The reason an Arc with these angles (radians) would be no arc, or empty when it is one. Archicad keeps an
// end angle a whole turn from the beginning as the beginning itself, so a full turn (0 to 2*pi) became an arc
// of zero length that answered success (#4366); equal angles make the same. CreateArcs and SetDetailsOfElements
// refuse both.
GS::UniString GetDegenerateArcSweepReason (double begAngle, double endAngle);

// Compares the polygon memo parts of a Zone or a Mesh given back to PutElementBack: the corners of
// each contour in order (a start at another corner of the same contour counts as the same, as
// Archicad may store it so), with the heights of a mesh's corners (meshPolyZ) and its level lines
// when withMeshParts. Answers an empty text when they are the same, otherwise what differs.
GS::UniString ComparePolygonMemo (const API_ElementMemo& before, const API_ElementMemo& after, bool withMeshParts);

void AddZoneDisplayStampPenAndReduction (const API_ZoneType& zone, GS::ObjectState& details);
GS::Optional<GS::UniString> ApplyZoneDisplayStampPenAndReduction (const GS::ObjectState& details, API_ZoneType& zone, API_Element* mask);

// The 3D surface of a zone (surface: surfaceId and useOnAllSides, the Model panel of the Zone
// Settings dialog), shared the same way as the contour line and the cover fill.
void AddZoneSurface (const API_ZoneType& zone, GS::ObjectState& details);
GS::Optional<GS::UniString> ApplyZoneSurface (const GS::ObjectState& details, API_ZoneType& zone, API_Element* mask);

// The overlap pre-check of CreateZones for a manual zone with the polygon of the existing zone
// zoneGuid (RecreateZones), which is left out: the error response naming the zone of story floorInd
// it would overlap, as CreateZones gives it, or nothing.
GS::Optional<GS::ObjectState> FindOverlapOfZonePolygon (const API_Guid& zoneGuid, short floorInd);

class CreatePolylinesCommand : public CreateElementsCommandBase
{
public:
    CreatePolylinesCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GSErrCode AfterCreateWithReason (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const override;
    virtual GS::UniString GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
};

class ModifyPolylinesCommand : public CommandBase
{
public:
    ModifyPolylinesCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateLineElementsCommand : public CreateElementsCommandBase
{
public:
    CreateLineElementsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GSErrCode AfterCreateWithReason (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const override;
    virtual GS::UniString GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
};

class CreateArcsCommand : public CreateElementsCommandBase
{
public:
    CreateArcsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GSErrCode AfterCreateWithReason (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const override;
    virtual GS::UniString GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
};

class CreateCirclesCommand : public CreateElementsCommandBase
{
public:
    CreateCirclesCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GSErrCode AfterCreateWithReason (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const override;
};

class CreateHotspotsCommand : public CreateElementsCommandBase
{
public:
    CreateHotspotsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
};

class CreatePicturesCommand : public CreateElementsCommandBase
{
public:
    CreatePicturesCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
};

class CreateHatchesCommand : public CreateElementsCommandBase
{
public:
    CreateHatchesCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GS::UniString GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
    virtual bool HasSettingsToCheckAfterCommand (const GS::ObjectState& parameters) const override;
    virtual GS::UniString GetSettingsNotKeptAfterCommand (const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
};

class ModifyHatchesCommand : public CommandBase
{
public:
    ModifyHatchesCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateSplinesCommand : public CreateElementsCommandBase
{
public:
    CreateSplinesCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GSErrCode AfterCreateWithReason (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const override;
    virtual GS::UniString GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
};

class CreateObjectsCommand : public CreateElementsCommandBase
{
public:
    CreateObjectsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GSErrCode AfterCreateWithReason (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const override;
};

class CreateLampsCommand : public CreateElementsCommandBase
{
public:
    CreateLampsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GSErrCode AfterCreateWithReason (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const override;
};

class CreateMeshesCommand : public CreateElementsCommandBase
{
public:
    CreateMeshesCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
};

class CreateCurtainWallsCommand : public CreateElementsCommandBase
{
public:
    CreateCurtainWallsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
protected:
    virtual GS::UniString GetCreateFailureContext (const API_Element& requestedElement, const API_ElementMemo& memo, const GS::ObjectState& parameters) const override;
    virtual GS::UniString GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
};

class CreateRailingsCommand : public CreateElementsCommandBase
{
public:
    CreateRailingsCommand ();
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    // A railing from a favorite (Archicad 29 and later) is created with its parts' GDL parameters.
    virtual GS::Optional<GS::ObjectState> CreateElement (API_Element& element, API_ElementMemo& memo, const GS::ObjectState& parameters) const override;
    // Gives a railing made from templateElementId the template's renovation status and renovation filter,
    // which ACAPI_Element_Create does not take from the header of a railing (#3146).
    virtual GSErrCode AfterCreateWithReason (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const override;

protected:
    // The bottom (absolute, as GetDetailsOfElements' zCoordinate) an item asks for on the story it goes to,
    // read back after the creation (#4518); none when the item does not say it.
    virtual GS::Optional<double> GetRequestedBottom (const GS::ObjectState& data, short story, const Stories& stories) const;

private:
    // itemStories gets the story of each item, in the order of the request; it stays empty when the
    // stories could not be read.
    GS::ObjectState CreateOnTheirStories (const GS::ObjectState& parameters, GS::ProcessControl& processControl, std::vector<short>& itemStories) const;
};

// Whether a railing that ACAPI_Element_Create answered NoError for is really in the project:
// its header and its whole element can be read. Archicad 29 answered NoError for a railing of a
// favorite whose posts, rails and panels were library parts not loaded in the project, and then
// had no such railing (#3206). Shared by CreateRailings and RecreateRailings.
bool IsRailingInProject (const API_Guid& railingGuid);

// Puts a railing on story floorInd with its bottom at absoluteBottom (the zCoordinate of GetDetailsOfElements)
// and reads it back, each time after the undo step of the change, as a railing's bottomOffset reads as before
// inside it. Archicad put a railing created with another story active on the active story, and kept a
// railing's bottomOffset relative to its old story when its home story was changed (#4518), so a railing that
// is elsewhere is moved there, at most twice. Returns where the railing is when it is not there in the end,
// empty when it is. Called outside every undo step; it opens its own.
GS::UniString PlaceRailingOnStory (const API_Guid& railingGuid, short floorInd, double absoluteBottom, const Stories& stories);

// Railings along a 3D reference polyline with arc segments. Derived from CreateRailingsCommand for its
// Execute, which creates each railing with its home story made active.
class CreateRailingsFromPolylineCommand : public CreateRailingsCommand
{
public:
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
};

class CreateLabelsCommand : public CreateElementsCommandBase
{
public:
    CreateLabelsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GSErrCode AfterCreate (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
    virtual GS::UniString GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
    virtual GS::UniString GetCreateFailureContext (const API_Element& requestedElement, const API_ElementMemo& memo, const GS::ObjectState& parameters) const override;
};

class CreateTextsCommand : public CreateElementsCommandBase
{
public:
    CreateTextsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GSErrCode AfterCreate (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
};

// The custom texts of the two notes of a level dimension. ApplyLevelDimensionSettings points the
// notes' contentUStr at these strings, so they must live until ACAPI_Element_Create or
// ACAPI_Element_Change has been called with the element.
struct LevelDimensionTexts {
    GS::UniString text1;
    GS::UniString text2;
};

class CreateLevelDimensionsCommand : public CreateElementsCommandBase
{
public:
    CreateLevelDimensionsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GS::UniString GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
    virtual GS::UniString GetDatabaseRefusal (const API_DatabaseInfo& database) const override;

private:
    // Kept here because CreateElementsCommandBase calls ACAPI_Element_Create after
    // SetTypeSpecificParameters has returned.
    mutable LevelDimensionTexts customTexts;
};

class CreateAngleDimensionsCommand : public CreateElementsCommandBase
{
public:
    CreateAngleDimensionsCommand ();
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::ObjectState> SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const override;
    virtual GSErrCode AfterCreate (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;
    virtual GS::UniString GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const override;

private:
    // The custom text the new dimension's note.contentUStr points to, which must outlive
    // SetTypeSpecificParameters until the element is created.
    mutable GS::UniString customText;
};

// The custom text of an angle dimension (note.contentUStr), read with the autotext flag off so
// its Autotext keys stay keys; empty when it cannot be read.
GS::UniString ReadAngleDimensionCustomText (const API_Guid& guid);

// Shared with GetDetailsOfElementsCommand (ElementCommands.cpp): the settings of an angle dimension
// that CreateAngleDimensions and ModifyAngleDimensions take beside smallArc, pen, textHeight and
// textPen (onlyDimensionText, textPosition, textDirection, witnessForm, witnessValue, marker and
// textBox), with the same keys (#3133).
void AddAngleDimensionSettingsDetails (const API_AngleDimensionType& angleDimension, GS::ObjectState& details);
// The measured lines of an angle dimension for GetDetailsOfElements (firstLine and secondLine,
// #/AngleDimensionLine), with the 3D locations of their points.
void AddAngleDimensionLinesDetails (const API_AngleDimensionType& angleDimension, GS::ObjectState& details);

// The text box of a dimension text (#/DimensionNote, API_NoteType), shared by the angle dimension
// commands and the radial dimension commands (ExtendedElementCommands.cpp, #3133).
// CreateDimensionNoteObjectState returns all of its fields. ApplyDimensionNote writes the fields
// given in noteOS, and marks them in noteMask when it is not nullptr; path is the key of noteOS,
// named in its error messages. GetDimensionNoteNotKept names (each with a leading space, prefixed
// with path) the fields given in noteOS that got, the note read back, does not have as wanted.
GS::ObjectState CreateDimensionNoteObjectState (const API_NoteType& note);
// The leader line of a dimension text (API note begC, midC, endC), as DimensionTextLeaderLine.
GS::ObjectState CreateDimensionTextLeaderLineObjectState (const API_NoteType& note);
GS::Optional<GS::ObjectState> ApplyDimensionNote (const GS::ObjectState& noteOS, const GS::UniString& path, API_NoteType& note, API_NoteType* noteMask);
GS::UniString GetDimensionNoteNotKept (const GS::ObjectState& noteOS, const API_NoteType& wanted, const API_NoteType& got, const GS::UniString& path);
// Names (comma separated, prefixed with path) the fields of a dimension note that noteMask marks as
// written and that differ between before and after (doubles within 1e-6), for PutElementBack.
GS::UniString CompareWrittenDimensionNoteFields (const API_NoteType& noteMask, const API_NoteType& before, const API_NoteType& after, const GS::UniString& path);

class ModifyAngleDimensionsCommand : public CommandBase
{
public:
    ModifyAngleDimensionsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

// Shared by CreateLevelDimensionsCommand and ModifyLevelDimensionsCommand: applies the pen, texts,
// marker and origin settings of parameters to element.levelDimension, and sets their bits in mask
// when it is not nullptr. Custom texts are stored in texts. Returns the error response of an invalid value.
GS::Optional<GS::ObjectState> ApplyLevelDimensionSettings (const GS::ObjectState& parameters, API_Element& element, API_Element* mask, LevelDimensionTexts& texts);

// The content of the two notes of a level dimension read with ACAPI_Element_Get, as Archicad stores
// it: with the autotext flag off, so an autotext reads as its key, as CreateLevelDimensions takes it.
LevelDimensionTexts GetLevelDimensionTexts (const API_Element& element);

// "Measured" or "Custom", the content type of a level dimension note.
GS::UniString LevelDimensionContentTypeToString (API_NoteContentType contentType);

// The text boxes of the two texts of a level dimension (#/DimensionNote: textAngle, opaque, frame,
// backgroundPen, framePen) as textBox and secondTextBox, read by GetDetailsOfElements (#3133).
void AddLevelDimensionTextBoxDetails (const API_LevelDimensionType& levelDimension, GS::ObjectState& details);

class ModifyLevelDimensionsCommand : public CommandBase
{
public:
    ModifyLevelDimensionsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyObjectsCommand : public CommandBase
{
public:
    ModifyObjectsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyLampsCommand : public CommandBase
{
public:
    ModifyLampsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyTextsCommand : public CommandBase
{
public:
    ModifyTextsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyPicturesCommand : public CommandBase
{
public:
    ModifyPicturesCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyLabelsCommand : public CommandBase
{
public:
    ModifyLabelsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ChangeTextContentCommand : public CommandBase
{
public:
    ChangeTextContentCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ModifyZonesCommand : public CommandBase
{
public:
    ModifyZonesCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

// Shared with SetDetailsOfElementsCommand (ElementCommands.cpp): applies the ZoneSettings
// fields of the common schema (name, number, category, stamp and the levels) to the zone
// and marks the changed fields in the mask. Returns an error response for an invalid field.
GS::Optional<GS::ObjectState> ApplyZoneSettings (const GS::ObjectState& details, API_Element& element, API_Element& mask);

// Called after the ACAPI_Element_Change of ApplyZoneSettings' fields: writes topOffset again
// when Archicad replaced it while linking the top of the zone to a story in the same change.
GSErrCode ReapplyZoneTopOffset (const GS::ObjectState& details, const API_Guid& zoneGuid);

class MeasureTextsCommand : public CommandBase
{
public:
    MeasureTextsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

// The image formats the Picture tool takes (API_PictureFormat), told apart by their first bytes.
enum class PictureFileFormat { Unknown, Bitmap, GIF, TIFF, JPEG, PNG };

// Reads the format and the size in pixels from the header of an image file. Returns false when
// the data is none of PNG, JPEG, GIF, TIFF and BMP or its size cannot be found. Only the header is
// read: the image itself is decoded by Archicad. CreatePictures needs the size to keep the
// proportions when only the width or only the height is given; GetCurrentViewImage reports it.
bool GetPictureFileInfo (const unsigned char* data, UInt64 size, PictureFileFormat& format, UInt32& width, UInt32& height);

// Shared helpers for Text/Label style, content and leader-line fields - declared here so
// GetDetailsOfElementsCommand (ElementCommands.cpp) can read them back via AddXDetails.
namespace TextLabelDetails {

void AddTextStyleDetails (GS::ObjectState& os, const API_TextType& text, bool includeReadOnly);
// Returns an error response for a fontName no loaded font has.
GS::Optional<GS::ObjectState> ApplyTextStyleSettableDetails (const GS::ObjectState& details, API_TextType& text, API_Element* mask, bool isLabelUnion);

// Reads memo.textContent and every paragraph's runs back into "text" (flat concatenation),
// "paragraphCount" and, when the content has paragraphs, "runs" (array of TextRunDetails).
// Returns the error of the memo read; nothing is added then.
GSErrCode AddTextContent (GS::ObjectState& os, const API_Guid& elemGuid);
// The content to rebuild for a style-only modify: the element's own content read back, with the
// explicitly given per-run style fields (pen, font, faces, height, effects) applied to every run,
// as a multistyle element takes those from its runs rather than from the element-level fields.
// Returns an error response when the content cannot be read, or when it holds an autotext run
// (a protected run), which a rebuild from the read-back could replace with its resolved value.
GS::Optional<GS::ObjectState> ReadContentForStyleOnlyModify (const API_Guid& elemGuid, const GS::ObjectState& style, GS::ObjectState& contentParams);
// Whether a style change has to be written into the runs: only the fields a run carries (pen,
// font, faces, height, effects) need the content rebuilt; the element-level ones (angle, anchor,
// justification, frame, ...) apply through their own masks, leaving the content - and any
// autotext reference in it - untouched.
bool StyleNeedsContentRebuild (const GS::ObjectState& style);
// Whether a style change of a standalone Text has to be written into its paragraphs: Archicad reads
// the justification and the line spacing of a multistyle text from its paragraphs, not from
// API_TextType, so a change of those alone left the text as it was (#3407).
bool StyleNeedsParagraphRebuild (const GS::ObjectState& style);
// The element-level style fields given in 'style' (justification, spacing, the text frame fields)
// whose read-back value 'got' differs from the value written, 'wanted', as a space-separated list
// of their keys; empty when every one took effect.
GS::UniString TextStyleFieldsNotApplied (const GS::ObjectState& style, const API_TextType& wanted, const API_TextType& got);
// Builds memo.textContent/paragraphs from either a "runs" array or a plain "text" string.
GS::Optional<GS::ObjectState> ApplyTextContent (API_ElementMemo& memo, API_TextType& textData, const GS::ObjectState& parameters);
// Writes widthFactor and charSpaceFactor of a Text or text-class Label again, without a memo, when
// they differ from the given values. Reported on Archicad 29 (#1585): a create or change that
// carries the content memo leaves both factors at 1, whatever the element struct holds, while a
// change of the two fields alone without a memo keeps them. So every write of the content is
// followed by this. Does nothing for other elements.
GSErrCode KeepTextFactors (const API_Guid& elemGuid, double widthFactor, double charSpaceFactor);
// Turns word wrap on for a standalone Text (nonBreaking false) with the given box width in mm,
// without a memo, so the content and its runs stay as they are. A content write makes the text
// auto-width (see ApplyTextContent), so CreateTexts and ModifyTexts call this after it.
GSErrCode SetTextWrapWidth (const API_Guid& elemGuid, double width);

// A Text label draws its frame with the pen of its leader line and anchors its text on the line of
// the leader line's anchorPoint (Top, Middle or Bottom), on the side the leader line comes from:
// Archicad reads u.text.contourPen back from the label's pen and u.text.anchor from anchorPoint and
// that side, and drops a value written to u.text alone (AC30 INT, AC29 GER, #3887). So
// style.usedContour also sets the label's framed, style.contourPenIndex its pen, style.anchor its
// anchorPoint and style.contourOffset its contourOffset, unless leaderLine gives them; a usedContour,
// contourPenIndex or anchor line that contradicts leaderLine.framed, penIndex or anchorPoint is refused
// as a bad parameter. Writes only the label's own
// fields, so it can be called before or after the style.
GS::Optional<GS::ObjectState> ApplyTextLabelPenAndAnchorFromStyle (const GS::ObjectState* styleOS, const GS::ObjectState* leaderLineOS, API_LabelType& label, API_Element* mask);
// The style fields of a Text label Archicad may not keep (angle, anchor, usedContour, contourPenIndex,
// contourOffset, the label's own) that style gives and got does not hold as wanted has them, each as " style.<key>".
GS::UniString TextLabelStyleFieldsNotKept (const GS::ObjectState& style, const API_LabelType& wanted, const API_LabelType& got);
// The fields of a label ModifyLabels wrote (those in mask) that read back different from before, for
// PutElementBack: lengths, angles and factors with a tolerance (the factors skipped with skipFactors,
// as a content write resets them and they are written after it), the rest exactly.
GS::UniString TextLabelPutBackDifferences (const API_Element& mask, const API_Element& before, const API_Element& after, bool skipFactors);
// The text content (its text, paragraphs and run styles) that differs between two text memos.
GS::UniString TextContentDifferences (const API_ElementMemo& before, const API_ElementMemo& after);
// The style of a Text label as AddTextStyleDetails gives it, with the label's own frame offset.
void AddTextLabelStyleDetails (GS::ObjectState& os, const API_LabelType& label, bool includeReadOnly);
void AddLabelLeaderLineDetails (GS::ObjectState& os, const API_LabelType& label);
// Returns an error response for an attribute reference that cannot be resolved.
GS::Optional<GS::ObjectState> ApplyLabelLeaderLineSettableDetails (const GS::ObjectState& details, API_LabelType& label, API_Element* mask);

void AddLabelSymbolStyleDetails (GS::ObjectState& os, const API_LabelType& label);
// Returns an error response for a fontName no loaded font has.
GS::Optional<GS::ObjectState> ApplyLabelSymbolStyleSettableDetails (const GS::ObjectState& details, API_LabelType& label, API_Element* mask);
// The symbol pen and attribute fields given in 'symbolStyle' whose read-back value 'got' differs
// from the value written, 'wanted', as a space-separated list of their keys; empty when every one
// took effect.
GS::UniString LabelSymbolStyleFieldsNotApplied (const GS::ObjectState& symbolStyle, const API_LabelType& wanted, const API_LabelType& got);
// The fields symbolStyle gives (the symbol's and the label's own) that differ between a label as it
// was and as read back after it was put back, for PutElementBack; empty when all are as before.
GS::UniString LabelSymbolStylePutBackDifferences (const GS::ObjectState& symbolStyle, const API_LabelType& before, const API_LabelType& after);

// Adds "textWay", the label's text direction (API_LabelType::textWay), for either label class.
void AddLabelTextWay (GS::ObjectState& os, const API_LabelType& label);
// Applies the label-level "textWay" of a CreateLabels/ModifyLabels item, for either label class.
// Returns an error response when symbolStyle carries a textWay too.
GS::Optional<GS::ObjectState> ApplyLabelTextWay (const GS::ObjectState& item, API_LabelType& label, API_Element* mask);

}
