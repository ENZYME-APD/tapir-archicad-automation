#include "ElementCommands.hpp"
#include "CommandCancel.hpp"

#include "ElementCreationCommands.hpp"
#include "PropertyCommands.hpp"
#include "ExtendedElementCommands.hpp"
#include "RevisionCommands.hpp"
#include "MigrationHelper.hpp"
#include "LibraryPartParameters.hpp"
#include "NotificationCommands.hpp"
#include "PolygonGeometry.hpp"
#include "MEPCommands.hpp"
#include "GSUnID.hpp"
#include "Plane.hpp"
#include "Polygon2D.hpp"
#include "Polyline2D.hpp"
#include "CoordTypedef.hpp"
#include "ModelEdge.hpp"
#include "ModelMeshBody.hpp"
#include "NativeImage.hpp"
#include "MemoryOChannel32.hpp"
#include "Base64Converter.hpp"
#ifdef ServerMainVers_2800
#include "ACAPI/ZoneBoundaryQuery.hpp"
#include "ACAPI/ZoneLabelingSettings.hpp"
#endif

#include <algorithm>
#include <cmath>
#include <locale>
#include <sstream>
#include <string>
#include <functional>
#include <limits>
#include <memory>
#include <optional>

// The pivot polygon of a multi-plane roof lives in the memo's additional polygon
// (APIMemoMask_AdditionalPolygon); the first sub-polygon is the outline. Its arcs
// (additionalPolyParcs) go to pivotPolygonArcs, indexed into pivotPolygonOutline from 0
// as polygonArcs are (#2582).
static void AddPivotPolygonFromMemo (const API_ElementMemo& memo, GS::ObjectState& os)
{
    if (memo.additionalPolyCoords == nullptr) {
        return;
    }
    const GSSize nCoords = BMhGetSize (reinterpret_cast<GSHandle> (memo.additionalPolyCoords)) / sizeof (API_Coord);
    GSIndex last = nCoords - 1;
    if (memo.additionalPolyPends != nullptr && BMhGetSize (reinterpret_cast<GSHandle> (memo.additionalPolyPends)) / sizeof (Int32) > 1) {
        last = (*memo.additionalPolyPends)[1];
    }
    const auto& coords = os.AddList<GS::ObjectState> ("pivotPolygonOutline");
    for (GSIndex i = 1; i <= last && i < nCoords; ++i) {
        coords (Create2DCoordinateObjectState ((*memo.additionalPolyCoords)[i]));
    }
    const GSSize nArcs = memo.additionalPolyParcs == nullptr ? 0 : BMhGetSize (reinterpret_cast<GSHandle> (memo.additionalPolyParcs)) / sizeof (API_PolyArc);
    if (nArcs > 0) {
        const auto& arcs = os.AddList<GS::ObjectState> ("pivotPolygonArcs");
        for (GSIndex i = 0; i < nArcs; ++i) {
            const API_PolyArc& arc = (*memo.additionalPolyParcs)[i];
            // only the arcs of the outline; those of the holes lie past its closing vertex
            if (arc.begIndex >= 1 && arc.endIndex <= last && arc.begIndex < arc.endIndex) {
                arcs (CreatePolyArcObjectState (arc));
            }
        }
    }
}

// The curve resolution of a multi-plane roof's curved pivot edges (API_PolyRoofData), with
// the API_ShellBaseSegmentTypeID names (#2582).
static GS::UniString RoofSegmentTypeToString (API_ShellBaseSegmentTypeID segmentType)
{
    return segmentType == APIShellBase_SegmentsByArc ? "SegmentsByArc" : "SegmentsByCircle";
}

static GS::UniString StructureTypeToString (API_ModelElemStructureType structureType);
static void AddShellBaseSurfaces (const API_ShellBaseType& base, GS::ObjectState& os);
static void AddPivotEdgesFromMemo (const API_ElementMemo& memo, GS::ObjectState& os);

static void AddShellBaseFloorPlanAndSection (const API_ShellBaseType& base, GS::ObjectState& os);

// The link of an element to its home story (LinkToSettings), as walls report it (#3693).
static GS::ObjectState CreateLinkToSettingsObjectState (const API_LinkToSettings& link)
{
    return GS::ObjectState (
        "homeStoryDifference", static_cast<Int32> (link.homeStoryDifference),
        "newCreationMode", link.newCreationMode);
}

static GS::UniString EdgeTrimTypeToString (API_EdgeTrimID sideType);

// The RoofDetails of a roof. The polygon is read from partMemo when given (a plane
// of a decomposed multi-plane roof, which has no memo of its own), else from the
// memo of the element with this guid.
static void AddRoofDetails (const API_RoofType& roof, const API_Guid& guid, short floorInd, const API_ElementMemo* partMemo, const Stories& stories, GS::ObjectState& os)
{
    const API_ShellBaseType& base = roof.shellBase;
    os.Add ("roofClass", roof.roofClass == API_PolyRoofID ? "MultiPlane" : "SinglePlane");
    os.Add ("structureType", StructureTypeToString (base.modelElemStructureType));
    os.Add ("thickness", base.thickness);
    os.Add ("level", base.level);
    os.Add ("zCoordinate", GetZPos (floorInd, base.level, stories));
    // The Junction Order, the home story link (#3693) and the trim Archicad keeps for the roof as
    // a whole, which ModifyRoofs writes with the same keys.
    os.Add ("junctionOrder", static_cast<Int32> (base.compositionPriority));
    os.Add ("linkToSettings", CreateLinkToSettingsObjectState (base.linkToSettings));
    GS::ObjectState edgeTrimOs;
    edgeTrimOs.Add ("trimType", EdgeTrimTypeToString (base.edgeTrim.sideType));
    edgeTrimOs.Add ("angle", base.edgeTrim.sideAngle);
    os.Add ("edgeTrim", edgeTrimOs);
    if (base.modelElemStructureType == API_CompositeStructure) {
        os.Add ("compositeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_CompWallID, base.composite)));
    } else {
        os.Add ("buildingMaterialId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_BuildingMaterialID, base.buildingMaterial)));
    }
    AddShellBaseSurfaces (base, os);
    AddShellBaseFloorPlanAndSection (base, os);
    if (roof.roofClass == API_PlaneRoofID) {
        os.Add ("angle", roof.u.planeRoof.angle);
        GS::ObjectState pivotLine;
        pivotLine.Add ("begin", Create2DCoordinateObjectState (roof.u.planeRoof.baseLine.c1));
        pivotLine.Add ("end", Create2DCoordinateObjectState (roof.u.planeRoof.baseLine.c2));
        os.Add ("pivotLine", pivotLine);
    } else {
        os.Add ("eavesOverhang", roof.u.polyRoof.eavesOverHang);
        os.Add ("overhangType", roof.u.polyRoof.overHangType == API_ManualOverhang ? "Manual" : "Offset");
        const auto& levels = os.AddList<GS::ObjectState> ("levels");
        for (short i = 0; i < roof.u.polyRoof.levelNum && i < 16; ++i) {
            GS::ObjectState level;
            level.Add ("height", roof.u.polyRoof.levelData[i].levelHeight);
            level.Add ("angle", roof.u.polyRoof.levelData[i].levelAngle);
            levels (level);
        }
        os.Add ("segmentType", RoofSegmentTypeToString (roof.u.polyRoof.segmentType));
        os.Add ("segmentsByArc", (Int32) roof.u.polyRoof.segmentsByArc);
        os.Add ("segmentsByCircle", (Int32) roof.u.polyRoof.segmentsByCircle);
        os.Add ("fitSkylightToCurve", roof.u.polyRoof.fitSkylightToCurve);
        if (partMemo == nullptr) {
            API_ElementMemo pivotMemo = {};
            const GS::OnExit pivotMemoGuard ([&pivotMemo] () { ACAPI_DisposeElemMemoHdls (&pivotMemo); });
            if (ACAPI_Element_GetMemo (guid, &pivotMemo, APIMemoMask_AdditionalPolygon) == NoError) {
                AddPivotPolygonFromMemo (pivotMemo, os);
                AddPivotEdgesFromMemo (pivotMemo, os);
            }
        }
    }
    // the roof's own polygon: the plane roof's outline, the multi-plane roof's contour
    if (partMemo != nullptr) {
        AddPolygonWithHolesFromMemoCoords (*partMemo, os, "polygonOutline", "polygonArcs", "holes", "polygonOutline", "polygonArcs");
    } else {
        AddPolygonWithHolesFromMemoCoords (guid, os, "polygonOutline", "polygonArcs", "holes", "polygonOutline", "polygonArcs");
    }
}

// Collects the single-plane parts ACAPI_Element_Decompose generates for a multi-plane
// roof. The part element and memo are only borrowed for the call (Archicad disposes
// the memo afterwards), so everything is serialized right here.
class RoofPlaneCollector : public API_ElementDecomposerInterface
{
public:
    RoofPlaneCollector (short floorInd, const Stories& stories) :
        floorInd (floorInd),
        stories (stories)
    {
    }

    virtual GSErrCode GeneratePartElement (const API_Guid& guid, const API_ElemPartId& partId, const API_Element& partElem, const API_ElementMemo& partMemo) override
    {
        GS::ObjectState plane;
        plane.Add ("partId", GS::ObjectState ("main", partId.main, "sub", partId.sub));
        GS::ObjectState details;
        AddRoofDetails (partElem.roof, guid, floorInd, &partMemo, stories, details);
        plane.Add ("details", details);
        planes.Push (plane);
        return NoError;
    }

    GS::Array<GS::ObjectState> planes;

private:
    const short     floorInd;
    const Stories&  stories;
};

// The surfaces of a Roof or Shell are in its API_ShellBaseType, in the same
// API_OverriddenAttribute shape as the Wall's and the Slab's (#1672).
static void AddShellBaseSurfaces (const API_ShellBaseType& base, GS::ObjectState& os)
{
    os.Add ("topMaterial", CreateOverriddenMaterialObjectState (base.topMat));
    os.Add ("sideMaterial", CreateOverriddenMaterialObjectState (base.sidMat));
    os.Add ("bottomMaterial", CreateOverriddenMaterialObjectState (base.botMat));
    os.Add ("materialsChained", base.materialsChained);
}

// The custom surface of each edge of a Shell (#2433): the edges of its profile at the begin and
// at the end, and the two edges along the surface from the first and the last profile point. Each
// is an API_ContourEdgeData of the shell class's data, read into the ShellEdgeMaterials shape.
static void AddShellEdgeMaterials (const API_ShellType& shell, GS::ObjectState& os)
{
    const API_ContourEdgeData* begEdge = nullptr;
    const API_ContourEdgeData* endEdge = nullptr;
    const API_ContourEdgeData* sideEdges = nullptr;
    switch (shell.shellClass) {
        case API_ExtrudedShellID:
            begEdge = &shell.u.extrudedShell.begShapeEdgeData;
            endEdge = &shell.u.extrudedShell.endShapeEdgeData;
            sideEdges = shell.u.extrudedShell.extrudedEdgeDatas;
            break;
        case API_RevolvedShellID:
            begEdge = &shell.u.revolvedShell.begShapeEdgeData;
            endEdge = &shell.u.revolvedShell.endShapeEdgeData;
            sideEdges = shell.u.revolvedShell.revolvedEdgeDatas;
            break;
        case API_RuledShellID:
            begEdge = &shell.u.ruledShell.begShapeEdgeData;
            endEdge = &shell.u.ruledShell.endShapeEdgeData;
            sideEdges = shell.u.ruledShell.ruledEdgeDatas;
            break;
        default:
            return;
    }
    GS::ObjectState edgeMaterials;
    edgeMaterials.Add ("begShapeEdge", CreateOverriddenMaterialObjectState (begEdge->sideMaterial));
    edgeMaterials.Add ("endShapeEdge", CreateOverriddenMaterialObjectState (endEdge->sideMaterial));
    edgeMaterials.Add ("begSideEdge", CreateOverriddenMaterialObjectState (sideEdges[0].sideMaterial));
    edgeMaterials.Add ("endSideEdge", CreateOverriddenMaterialObjectState (sideEdges[1].sideMaterial));
    os.Add ("edgeMaterials", edgeMaterials);
}


// The trims of a Shell's own edges, with the keys CreateShells takes them by.
static void AddShellEdgeTrims (const API_ShellType& shell, GS::ObjectState& os)
{
    const API_ContourEdgeData* edges[4] = {};
    switch (shell.shellClass) {
        case API_ExtrudedShellID:
            edges[0] = &shell.u.extrudedShell.begShapeEdgeData;
            edges[1] = &shell.u.extrudedShell.endShapeEdgeData;
            edges[2] = &shell.u.extrudedShell.extrudedEdgeDatas[0];
            edges[3] = &shell.u.extrudedShell.extrudedEdgeDatas[1];
            break;
        case API_RevolvedShellID:
            edges[0] = &shell.u.revolvedShell.begShapeEdgeData;
            edges[1] = &shell.u.revolvedShell.endShapeEdgeData;
            edges[2] = &shell.u.revolvedShell.revolvedEdgeDatas[0];
            edges[3] = &shell.u.revolvedShell.revolvedEdgeDatas[1];
            break;
        case API_RuledShellID:
            edges[0] = &shell.u.ruledShell.begShapeEdgeData;
            edges[1] = &shell.u.ruledShell.endShapeEdgeData;
            edges[2] = &shell.u.ruledShell.ruledEdgeDatas[0];
            edges[3] = &shell.u.ruledShell.ruledEdgeDatas[1];
            break;
        default:
            return;
    }
    const char* names[4] = { "begShapeEdgeTrim", "endShapeEdgeTrim", "begSideEdgeTrim", "endSideEdgeTrim" };
    for (UIndex i = 0; i < 4; ++i) {
        GS::ObjectState trimOs;
        trimOs.Add ("trimType", EdgeTrimTypeToString (edges[i]->edgeTrim.sideType));
        trimOs.Add ("angle", edges[i]->edgeTrim.sideAngle);
        os.Add (names[i], trimOs);
    }
}

static GS::UniString ShellBaseCutBodyTypeToString (API_ShellBaseCutBodyTypeID cutBodyType)
{
    switch (cutBodyType) {
        case APIShellBaseCutBody_Editable:            return "Editable";
        case APIShellBaseCutBody_ContoursDown:        return "ContoursDown";
        case APIShellBaseCutBody_PivotLinesDown:      return "PivotLinesDown";
        case APIShellBaseCutBody_UpwardsExtrusion:    return "UpwardsExtrusion";
        case APIShellBaseCutBody_DownwardsExtrusion:  return "DownwardsExtrusion";
        default:                                      return "Editable";
    }
}

#ifndef ServerMainVers_2700
// The cut fill pens of an element before Archicad 27, an API_PenOverrideType, under the keys
// cutFillPen and cutFillBackgroundPen in the shape CreateOverriddenPenObjectState gives from 27.
static void AddPenOverrideCutFillPens (const API_PenOverrideType& penOverride, GS::ObjectState& os)
{
    GS::ObjectState cutFillPenOs ("overridden", penOverride.overrideCutFillPen);
    if (penOverride.overrideCutFillPen) {
        cutFillPenOs.Add ("penIndex", (Int32) penOverride.cutFillPen);
    }
    os.Add ("cutFillPen", cutFillPenOs);
    GS::ObjectState cutFillBackgroundPenOs ("overridden", penOverride.overrideCutFillBackgroundPen);
    if (penOverride.overrideCutFillBackgroundPen) {
        cutFillBackgroundPenOs.Add ("penIndex", (Int32) penOverride.cutFillBackgroundPen);
    }
    os.Add ("cutFillBackgroundPen", cutFillBackgroundPenOs);
}
#endif

// The floor plan and section settings of a Roof or Shell, kept in its API_ShellBaseType
// (#1787), with the Wall's key names. Before Archicad 27 the cut fill pens are an
// API_PenOverrideType instead of two API_OverriddenPen, read into the same shape.
static void AddShellBaseFloorPlanAndSection (const API_ShellBaseType& base, GS::ObjectState& os)
{
    os.Add ("displayOption", ElemDisplayOptionToString (base.displayOption));
    os.Add ("viewDepthLimitation", ViewDepthLimitationToString (base.viewDepthLimitation));
    os.Add ("isAutoOnStoryVisibility", base.isAutoOnStoryVisibility);
    os.Add ("visibility", CreateStoryVisibilityObjectState (base.visibilityCont));
    os.Add ("fillVisibility", CreateStoryVisibilityObjectState (base.visibilityFill));
    os.Add ("cutBodyType", ShellBaseCutBodyTypeToString (base.cutBodyType));
#ifdef ServerMainVers_2700
    os.Add ("cutFillPen", CreateOverriddenPenObjectState (base.cutFillPen));
    os.Add ("cutFillBackgroundPen", CreateOverriddenPenObjectState (base.cutFillBackgroundPen));
#else
    AddPenOverrideCutFillPens (base.penOverride, os);
#endif
    os.Add ("sectionContourPen", (Int32) base.sectContPen);
    if (base.sectContLtype != APIInvalidAttributeIndex) {
        os.Add ("sectionContourLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, base.sectContLtype)));
    }
    os.Add ("contourPen", (Int32) base.pen);
    if (base.ltypeInd != APIInvalidAttributeIndex) {
        os.Add ("contourLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, base.ltypeInd)));
    }
    os.Add ("aboveViewLinePen", (Int32) base.aboveViewLinePen);
    if (base.aboveViewLineType != APIInvalidAttributeIndex) {
        os.Add ("aboveViewLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, base.aboveViewLineType)));
    }

    GS::ObjectState floorFillOs;
    floorFillOs.Add ("use", base.useFloorFill);
    floorFillOs.Add ("foregroundPen", (Int32) base.floorFillPen);
    floorFillOs.Add ("backgroundPen", (Int32) base.floorFillBGPen);
    if (base.floorFillInd != APIInvalidAttributeIndex) {
        floorFillOs.Add ("fillId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_FilltypeID, base.floorFillInd)));
    }
    floorFillOs.Add ("use3DHatching", base.use3DHatching);
    floorFillOs.Add ("useFillLocBaseLine", base.useFillLocBaseLine);
    floorFillOs.Add ("useSlantedFill", base.useSlantedFill);
    floorFillOs.Add ("orientation", CreateHatchOrientationObjectState (base.hatchOrientation));
    os.Add ("floorFill", floorFillOs);
}

// A shell's clipping contour or hole (#2431) in the ShellCutPolygon shape CreateShells and
// ModifyShells take: the first sub-polygon without its closing point, the plane in the coordinates
// of the shell's base plane (its axes are the columns of the 3x4 tmx), and the depth of a hole.
static GS::ObjectState CreateShellCutPolygonObjectState (const API_ShellContourData& contour, bool isHole)
{
    GS::ObjectState os;
    Int32 last = contour.poly.nCoords;
    if (contour.pends != nullptr && contour.poly.nSubPolys > 0) {
        last = (*contour.pends)[1];
    }
    const auto& coords = os.AddList<GS::ObjectState> ("coordinates");
    if (contour.coords != nullptr) {
        for (Int32 i = 1; i < last; ++i) {
            coords (Create2DCoordinateObjectState ((*contour.coords)[i]));
        }
    }
    if (contour.parcs != nullptr && contour.poly.nArcs > 0) {
        const auto& arcs = os.AddList<GS::ObjectState> ("arcs");
        for (Int32 i = 0; i < contour.poly.nArcs; ++i) {
            const API_PolyArc& arc = (*contour.parcs)[i];
            if (arc.begIndex >= 1 && arc.endIndex >= 1 && arc.begIndex <= last && arc.endIndex <= last) {
                arcs (CreatePolyArcObjectState (arc));
            }
        }
    }
    const double* tmx = contour.plane.tmx;
    os.Add ("plane", GS::ObjectState (
        "origin", Create3DCoordinateObjectState (API_Coord3D { tmx[3], tmx[7], tmx[11] }),
        "xAxis",  Create3DCoordinateObjectState (API_Coord3D { tmx[0], tmx[4], tmx[8] }),
        "yAxis",  Create3DCoordinateObjectState (API_Coord3D { tmx[1], tmx[5], tmx[9] }),
        "zAxis",  Create3DCoordinateObjectState (API_Coord3D { tmx[2], tmx[6], tmx[10] })));
    if (isHole) {
        os.Add ("depth", contour.height);
    }
    return os;
}

// The memo's shellContours hold the clipping contour first when hasContour, then numHoles holes.
static void AddShellCutPolygonsFromMemo (const API_Element& elem, GS::ObjectState& os)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (elem.header.guid, &memo, APIMemoMask_Polygon) != NoError) {
        return;
    }
    const UIndex first = elem.shell.hasContour ? 1 : 0;
    const USize count = elem.shell.numHoles + first;
    const USize stored = memo.shellContours == nullptr ? 0 : (USize) (BMGetPtrSize (reinterpret_cast<GSConstPtr> (memo.shellContours)) / sizeof (API_ShellContourData));
    if (stored < count) {
        return;
    }
    if (elem.shell.hasContour) {
        os.Add ("contour", CreateShellCutPolygonObjectState (memo.shellContours[0], false));
    }
    const auto& holes = os.AddList<GS::ObjectState> ("holes");
    for (UIndex i = first; i < count; ++i) {
        holes (CreateShellCutPolygonObjectState (memo.shellContours[i], true));
    }
}

// The custom side surfaces of a Roof's or Slab's polygon edges (APIMemoMask_SideMaterials), one per
// edge in the order of polygonOutline and then of each hole: sideMaterials[i] belongs to the
// edge from coords[i] to coords[i + 1], so index 0 and the closing vertex of each sub-polygon
// (the pends) carry no edge, the way AddPolyToMemo (ElementCreationCommands.cpp) fills them (#1672).
static void AddEdgeSideMaterialsFromMemo (const API_Guid& guid, GS::ObjectState& os)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (guid, &memo, APIMemoMask_Polygon | APIMemoMask_SideMaterials) != NoError || memo.coords == nullptr || memo.sideMaterials == nullptr) {
        return;
    }
    const GSSize nCoords = BMhGetSize (reinterpret_cast<GSHandle> (memo.coords)) / sizeof (API_Coord);
    const GSSize nSideMaterials = BMGetPtrSize (reinterpret_cast<GSPtr> (memo.sideMaterials)) / sizeof (API_OverriddenAttribute);
    const GSSize nPends = memo.pends == nullptr ? 0 : BMhGetSize (reinterpret_cast<GSHandle> (memo.pends)) / sizeof (Int32);

    const auto& edgeSideMaterials = os.AddList<GS::ObjectState> ("edgeSideMaterials");
    GSIndex iPend = 1;
    for (GSIndex i = 1; i < nCoords - 1 && i < nSideMaterials; ++i) {
        if (iPend < nPends && (*memo.pends)[iPend] == i) {
            ++iPend;
            continue;
        }
        edgeSideMaterials (CreateOverriddenMaterialObjectState (memo.sideMaterials[i]));
    }
}

// The colour depth of a picture (API_PictureType::colorDepth). Some values exist only on one
// platform (API_ColorDepthID in APIdefs_Elements.h).
static GS::UniString PictureColorDepthToString (API_ColorDepthID colorDepth)
{
    switch (colorDepth) {
        case APIColorDepth_FromSourceImage: return "FromSourceImage";
        case APIColorDepth_BW:              return "BlackAndWhite";
        case APIColorDepth_16C:             return "16Colors";
        case APIColorDepth_256C:            return "256Colors";
        case APIColorDepth_16G:             return "16Grays";
        case APIColorDepth_256G:            return "256Grays";
#ifdef macintosh
        case APIColorDepth_4C:              return "4Colors";
        case APIColorDepth_4G:              return "4Grays";
        case APIColorDepth_ThC:             return "ThousandsOfColors";
        case APIColorDepth_MiC:             return "MillionsOfColors";
        case APIColorDepth_MiCP:            return "MillionsOfColorsPlus";
#endif
#ifdef WINDOWS
        case APIColorDepth_64KC:            return "64KColors";
        case APIColorDepth_TC24:            return "TrueColor24";
        case APIColorDepth_TC32:            return "TrueColor32";
#endif
        default:                            return "Other";
    }
}

static GS::UniString EdgeTrimTypeToString (API_EdgeTrimID sideType)
{
    switch (sideType) {
        case APIEdgeTrim_Vertical:      return "Vertical";
        case APIEdgeTrim_Perpendicular: return "Perpendicular";
        case APIEdgeTrim_Horizontal:    return "Horizontal";
        case APIEdgeTrim_CustomAngle:   return "CustomAngle";
        case APIEdgeTrim_AlignWithCut:  return "AlignWithCut";
        default:                        return "Vertical";
    }
}

// The cut of each edge of a Roof's or a Slab's polygon (APIMemoMask_EdgeTrims): the outline of a
// Single-plane Roof or a Slab (#2562), the contour of a Multi-plane Roof (#2435), whose memo.coords
// hold the contour polygon as the DevKit's Plan_Dump example reads it. In the order of
// edgeSideMaterials: edgeTrims[i] belongs to the edge from coords[i] to coords[i + 1] (#2363).
static void AddEdgeTrimsFromMemo (const API_Guid& guid, GS::ObjectState& os)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (guid, &memo, APIMemoMask_Polygon | APIMemoMask_EdgeTrims) != NoError || memo.coords == nullptr || memo.edgeTrims == nullptr) {
        return;
    }
    const GSSize nCoords = BMhGetSize (reinterpret_cast<GSHandle> (memo.coords)) / sizeof (API_Coord);
    const GSSize nTrims = BMhGetSize (reinterpret_cast<GSHandle> (memo.edgeTrims)) / sizeof (API_EdgeTrim);
    const GSSize nPends = memo.pends == nullptr ? 0 : BMhGetSize (reinterpret_cast<GSHandle> (memo.pends)) / sizeof (Int32);

    const auto& edgeTrims = os.AddList<GS::ObjectState> ("edgeTrims");
    GSIndex iPend = 1;
    for (GSIndex i = 1; i < nCoords - 1 && i < nTrims; ++i) {
        if (iPend < nPends && (*memo.pends)[iPend] == i) {
            ++iPend;
            continue;
        }
        const API_EdgeTrim& trim = (*memo.edgeTrims)[i];
        GS::ObjectState trimOs;
        trimOs.Add ("trimType", EdgeTrimTypeToString (trim.sideType));
        trimOs.Add ("angle", trim.sideAngle);
        edgeTrims (trimOs);
    }
}

static GS::UniString RoofEdgeTypeToString (API_RoofEdgeTypeID edgeType)
{
    switch (edgeType) {
        case APIRoofEdgeType_Ridge:     return "Ridge";
        case APIRoofEdgeType_Valley:    return "Valley";
        case APIRoofEdgeType_Gable:     return "Gable";
        case APIRoofEdgeType_Hip:       return "Hip";
        case APIRoofEdgeType_Eaves:     return "Eaves";
        case APIRoofEdgeType_Peak:      return "Peak";
        case APIRoofEdgeType_SideWall:  return "SideWall";
        case APIRoofEdgeType_EndWall:   return "EndWall";
        case APIRoofEdgeType_RTDome:    return "RoofTransitionDome";
        case APIRoofEdgeType_RTHollow:  return "RoofTransitionHollow";
        default:                        return "Undefined";
    }
}

// The edge type of each edge of a roof's polygon (APIMemoMask_RoofEdgeTypes, the Edge Type of the
// Custom Edge Settings, used by schedules), in the order of edgeSideMaterials and edgeTrims (#2436).
// On a Multi-plane Roof the memo's polygon is the contour, as the DevKit documents the mask: "the
// edge types of the contour polygon of a roof element" (#2454). A roof without stored edge types
// has every edge Undefined.
static void AddRoofEdgeTypesFromMemo (const API_Guid& guid, GS::ObjectState& os)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (guid, &memo, APIMemoMask_Polygon | APIMemoMask_RoofEdgeTypes) != NoError || memo.coords == nullptr) {
        return;
    }
    const GSSize nCoords = BMhGetSize (reinterpret_cast<GSHandle> (memo.coords)) / sizeof (API_Coord);
    const GSSize nEdgeTypes = memo.roofEdgeTypes == nullptr ? 0 : BMGetPtrSize (reinterpret_cast<GSPtr> (memo.roofEdgeTypes)) / sizeof (API_RoofEdgeTypeID);
    const GSSize nPends = memo.pends == nullptr ? 0 : BMhGetSize (reinterpret_cast<GSHandle> (memo.pends)) / sizeof (Int32);

    const auto& edgeTypes = os.AddList<GS::UniString> ("edgeTypes");
    GSIndex iPend = 1;
    for (GSIndex i = 1; i < nCoords - 1; ++i) {
        if (iPend < nPends && (*memo.pends)[iPend] == i) {
            ++iPend;
            continue;
        }
        edgeTypes (RoofEdgeTypeToString (i < nEdgeTypes ? memo.roofEdgeTypes[i] : APIRoofEdgeType_Undefined));
    }
}

// The roof planes of each edge of a Multi-plane Roof's pivot polygon (APIMemoMask_AdditionalPolygon,
// which the DevKit calls APIMemoMask_PivotPolygon but does not define): per level the angle,
// the eaves overhang and whether the plane is a gable (#569). The items follow
// pivotPolygonOutline (see GetPivotEdgeIndices).
static void AddPivotEdgesFromMemo (const API_ElementMemo& memo, GS::ObjectState& os)
{
    if (memo.pivotPolyEdges == nullptr) {
        return;
    }
    const auto& pivotEdges = os.AddList<GS::ObjectState> ("pivotEdges");
    for (const GSIndex i : GetPivotEdgeIndices (memo)) {
        const API_PivotPolyEdgeData& edge = memo.pivotPolyEdges[i];
        GS::ObjectState edgeOs;
        const auto& levels = edgeOs.AddList<GS::ObjectState> ("levels");
        for (Int32 j = 0; j < edge.nLevelEdgeData && edge.levelEdgeData != nullptr; ++j) {
            const API_RoofSegmentData& segment = edge.levelEdgeData[j];
            GS::ObjectState level;
            level.Add ("angle", segment.angle);
            level.Add ("eavesOverhang", segment.eavesOverhang);
            level.Add ("angleType", segment.angleType == APIPolyRoof_SegmentAngleTypeGable ? "Gable" : "Sloped");
            // The plane's own surfaces and cover fill (Custom Plane Settings, #2582).
            const API_Guid topMaterial = GetAttributeGuidFromIndex (API_MaterialID, segment.topMaterial);
            if (topMaterial != APINULLGuid) {
                level.Add ("topMaterialId", CreateGuidObjectState (topMaterial));
            }
            const API_Guid bottomMaterial = GetAttributeGuidFromIndex (API_MaterialID, segment.bottomMaterial);
            if (bottomMaterial != APINULLGuid) {
                level.Add ("bottomMaterialId", CreateGuidObjectState (bottomMaterial));
            }
            const API_Guid coverFill = GetAttributeGuidFromIndex (API_FilltypeID, segment.coverFillType);
            if (coverFill != APINULLGuid) {
                level.Add ("coverFillId", CreateGuidObjectState (coverFill));
            }
            levels (level);
        }
        pivotEdges (edgeOs);
    }
}

// The length of a beam or column segment, from the element's assemblySegmentSchemes (#2551, #2552).
static GS::ObjectState CreateAssemblySegmentLengthObjectState (const API_AssemblySegmentSchemeData& scheme)
{
    GS::ObjectState length;
    if (scheme.lengthType == APIAssemblySegment_Fixed) {
        length.Add ("lengthType", "Fixed");
    } else if (scheme.lengthType == APIAssemblySegment_Proportional) {
        length.Add ("lengthType", "Proportional");
    } else {
        length.Add ("lengthType", "Unknown");
    }
    length.Add ("fixedLength", scheme.fixedLength);
    length.Add ("lengthProportion", scheme.lengthProportion);
    return length;
}

// The cross section, taper and length of a beam segment (#2551). scheme is nullptr when the beam
// has no scheme for the segment.
static GS::ObjectState CreateBeamSegmentGeometryObjectState (const API_AssemblySegmentData& segment, const API_AssemblySegmentSchemeData* scheme)
{
    GS::ObjectState os;
    os.Add ("structureType", StructureTypeToString (segment.modelElemStructureType));
    os.Add ("width", segment.nominalWidth);
    os.Add ("height", segment.nominalHeight);
    os.Add ("isWidthAndHeightLinked", segment.isWidthAndHeightLinked);
    os.Add ("circleBased", segment.circleBased);
    if (segment.modelElemStructureType == API_BasicStructure) {
        os.Add ("buildingMaterialId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_BuildingMaterialID, segment.buildingMaterial)));
    } else if (segment.modelElemStructureType == API_ProfileStructure) {
        os.Add ("profileId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_ProfileID, segment.profileAttr)));
    }
    os.Add ("isHomogeneous", segment.isHomogeneous);
    os.Add ("endWidth", segment.endWidth);
    os.Add ("endHeight", segment.endHeight);
    os.Add ("isEndWidthAndHeightLinked", segment.isEndWidthAndHeightLinked);
    if (scheme != nullptr) {
        os.Add ("length", CreateAssemblySegmentLengthObjectState (*scheme));
    }
    return os;
}

// The segments of a Beam and their length schemes, in the order of the beam (#2551).
static bool GetBeamSegmentsMemo (const API_Guid& beamGuid, API_ElementMemo& memo, GSSize& nSegments, GSSize& nSchemes)
{
    nSegments = 0;
    nSchemes = 0;
    if (ACAPI_Element_GetMemo (beamGuid, &memo, APIMemoMask_BeamSegment | APIMemoMask_AssemblySegmentScheme) != NoError || memo.beamSegments == nullptr) {
        return false;
    }
    nSegments = BMGetPtrSize (reinterpret_cast<GSPtr> (memo.beamSegments)) / sizeof (API_BeamSegmentType);
    if (memo.assemblySegmentSchemes != nullptr) {
        nSchemes = BMGetPtrSize (reinterpret_cast<GSPtr> (memo.assemblySegmentSchemes)) / sizeof (API_AssemblySegmentSchemeData);
    }
    return true;
}

// The index of a BeamSegment in its beam and its length (#2551).
static void AddBeamSegmentIndexAndLength (const API_BeamSegmentType& beamSegment, GS::ObjectState& os)
{
    if (beamSegment.owner == APINULLGuid) {
        return;
    }
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    GSSize nSegments = 0;
    GSSize nSchemes = 0;
    if (!GetBeamSegmentsMemo (beamSegment.owner, memo, nSegments, nSchemes)) {
        return;
    }
    for (GSIndex i = 0; i < nSegments; ++i) {
        if (memo.beamSegments[i].head.guid == beamSegment.head.guid) {
            os.Add ("segmentIndex", static_cast<Int32> (i));
            if (i < nSchemes) {
                os.Add ("length", CreateAssemblySegmentLengthObjectState (memo.assemblySegmentSchemes[i]));
            }
            return;
        }
    }
}

// The surfaces of a Beam or Column are kept on each of its segments (#1672).
static void AddBeamSegmentSurfacesFromMemo (const API_Guid& guid, GS::ObjectState& os)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    GSSize nSegments = 0;
    GSSize nSchemes = 0;
    if (!GetBeamSegmentsMemo (guid, memo, nSegments, nSchemes)) {
        return;
    }
    const auto& segments = os.AddList<GS::ObjectState> ("segments");
    for (GSIndex i = 0; i < nSegments; ++i) {
        const API_BeamSegmentType& segment = memo.beamSegments[i];
        GS::ObjectState segmentOs;
        segmentOs.Add ("geometry", CreateBeamSegmentGeometryObjectState (segment.assemblySegmentData, i < nSchemes ? &memo.assemblySegmentSchemes[i] : nullptr));
        segmentOs.Add ("leftMaterial", CreateOverriddenMaterialObjectState (segment.leftMaterial));
        segmentOs.Add ("topMaterial", CreateOverriddenMaterialObjectState (segment.topMaterial));
        segmentOs.Add ("rightMaterial", CreateOverriddenMaterialObjectState (segment.rightMaterial));
        segmentOs.Add ("bottomMaterial", CreateOverriddenMaterialObjectState (segment.bottomMaterial));
        segmentOs.Add ("endsMaterial", CreateOverriddenMaterialObjectState (segment.endsMaterial));
#ifdef ServerMainVers_2800
        // not a member of API_BeamSegmentType before Archicad 28
        segmentOs.Add ("extrusionMaterial", CreateOverriddenMaterialObjectState (segment.extrusionMaterial));
#endif
        segmentOs.Add ("materialsChained", segment.materialsChained);
        segments (segmentOs);
    }
}

// The cross section of one column segment, the same keys for the segments of a Column and for a ColumnSegment (#2552).
static void AddColumnSegmentCrossSection (const API_AssemblySegmentData& segment, GS::ObjectState& os)
{
    os.Add ("structureType", StructureTypeToString (segment.modelElemStructureType));
    os.Add ("width", segment.nominalWidth);
    os.Add ("depth", segment.nominalHeight);
    os.Add ("isWidthAndHeightLinked", segment.isWidthAndHeightLinked);
    os.Add ("circleBased", segment.circleBased);
    if (segment.modelElemStructureType == API_BasicStructure) {
        os.Add ("buildingMaterialId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_BuildingMaterialID, segment.buildingMaterial)));
    } else if (segment.modelElemStructureType == API_ProfileStructure) {
        os.Add ("profileId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_ProfileID, segment.profileAttr)));
    }
}

static GS::ObjectState CreateColumnSegmentTaperObjectState (const API_AssemblySegmentData& segment)
{
    GS::ObjectState taper;
    taper.Add ("isHomogeneous", segment.isHomogeneous);
    taper.Add ("endWidth", segment.endWidth);
    taper.Add ("endDepth", segment.endHeight);
    taper.Add ("isEndWidthAndDepthLinked", segment.isEndWidthAndHeightLinked);
    return taper;
}

// The segment schemes are kept in the Column's memo, one for each segment, in the order of the segments.
static void AddColumnSegmentLength (const API_ElementMemo& memo, GSIndex segmentIndex, GS::ObjectState& os)
{
    if (memo.assemblySegmentSchemes == nullptr || segmentIndex < 0) {
        return;
    }
    const GSSize nSchemes = BMGetPtrSize (reinterpret_cast<GSPtr> (memo.assemblySegmentSchemes)) / sizeof (API_AssemblySegmentSchemeData);
    if (segmentIndex < nSchemes) {
        os.Add ("length", CreateAssemblySegmentLengthObjectState (memo.assemblySegmentSchemes[segmentIndex]));
    }
}

static void AddColumnSegmentSurfacesFromMemo (const API_Guid& guid, GS::ObjectState& os)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (guid, &memo, APIMemoMask_ColumnSegment | APIMemoMask_AssemblySegmentScheme) != NoError || memo.columnSegments == nullptr) {
        return;
    }
    const GSSize nSegments = BMGetPtrSize (reinterpret_cast<GSPtr> (memo.columnSegments)) / sizeof (API_ColumnSegmentType);
    const auto& segments = os.AddList<GS::ObjectState> ("segments");
    for (GSIndex i = 0; i < nSegments; ++i) {
        const API_ColumnSegmentType& segment = memo.columnSegments[i];
        GS::ObjectState segmentOs;
        segmentOs.Add ("extrusionSurfaceMaterial", CreateOverriddenMaterialObjectState (segment.extrusionSurfaceMaterial));
        segmentOs.Add ("endsMaterial", CreateOverriddenMaterialObjectState (segment.endsMaterial));
        segmentOs.Add ("materialsChained", segment.materialsChained);
        segmentOs.Add ("veneer", CreateColumnVeneerObjectState (segment));
        AddColumnSegmentCrossSection (segment.assemblySegmentData, segmentOs);
        segmentOs.Add ("taper", CreateColumnSegmentTaperObjectState (segment.assemblySegmentData));
        AddColumnSegmentLength (memo, i, segmentOs);
        segments (segmentOs);
    }
}

// The length of a ColumnSegment subelement comes from the scheme of its owner Column with the same index.
static void AddColumnSegmentLengthFromOwner (const API_Guid& segmentGuid, const API_Guid& ownerGuid, GS::ObjectState& os)
{
    if (ownerGuid == APINULLGuid) {
        return;
    }
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (ownerGuid, &memo, APIMemoMask_ColumnSegment | APIMemoMask_AssemblySegmentScheme) != NoError || memo.columnSegments == nullptr) {
        return;
    }
    const GSSize nSegments = BMGetPtrSize (reinterpret_cast<GSPtr> (memo.columnSegments)) / sizeof (API_ColumnSegmentType);
    for (GSIndex i = 0; i < nSegments; ++i) {
        if (memo.columnSegments[i].head.guid == segmentGuid) {
            AddColumnSegmentLength (memo, i, os);
            return;
        }
    }
}

static const char* StairSegmentTypeToString (API_StairSegmentTypeID type)
{
    switch (type) {
        case APIST_StepsSegment:          return "Flight";
        case APIST_LandingSegment:        return "Landing";
        case APIST_DividedLandingSegment: return "DividedLanding";
        default:                          return "Unknown";
    }
}

static const char* ElemProjectionModeToString (API_ElemProjectionModesID projectionMode)
{
    switch (projectionMode) {
        case API_Projected: return "Projected";
        case API_Hybrid:    return "Hybrid";
        case API_Symbolic:
        default:            return "Symbolic";
    }
}

static const char* BeamVisibleLinesToString (API_BeamVisibleLinesID visibleLines)
{
    switch (visibleLines) {
        case APIBeamLineHideAlways: return "HideAlways";
        case APIBeamLineByMVO:      return "ByMVO";
        case APIBeamLineShowAlways:
        default:                    return "ShowAlways";
    }
}

static void AddLineTypeIdIfValid (GS::ObjectState& os, const char* key, API_AttributeIndex lineType)
{
    if (lineType != APIInvalidAttributeIndex) {
        os.Add (key, CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, lineType)));
    }
}

static const char* StairTurnTypeToString (API_StairTurnTypeID type)
{
    switch (type) {
        case APIST_NoTurn:             return "None";
        case APIST_LandingTurn:        return "Landing";
        case APIST_WinderTurn:         return "Winder";
        case APIST_DividedLandingTurn: return "DividedLanding";
        default:                       return "Unknown";
    }
}

// The floor plan and section settings of a Stair (#1788): the members of API_StairType that the
// Floor Plan and Section panel of Stair Settings shows, read the way the Wall case reads its own:
// attributes as { guid } ids (left out when unset), pens as integers, enums by name. The arrays of
// the DevKit are reported as arrays of objects that name their indices after the DevKit's index
// enums (API_StairStructSymbTypeID, API_StairStructSymbViewID, API_StairStructSymbPartID, ...).
// These members are the same, with the same names and types, in every supported DevKit.

static const char* StairDisplayTypeToString (API_StairDisplayTypeID type)
{
    switch (type) {
        case APIStairDisplay_Custom:             return "Custom";
        case APIStairDisplay_ByModelViewOptions: return "ByModelViewOptions";
        default:                                 return "Unknown";
    }
}

static const char* StairGridTypeToString (API_StairGridTypeID type)
{
    switch (type) {
        case APIStairGrid_NotRelevant:                  return "NotRelevant";
        case APIStairGrid_WithSingleBreaklineFull:      return "WithSingleBreaklineFull";
        case APIStairGrid_NoBreaklineFull:              return "NoBreaklineFull";
        case APIStairGrid_BelowBreakline:               return "BelowBreakline";
        case APIStairGrid_AboveBreakline:               return "AboveBreakline";
        case APIStairGrid_MiddleBreakline:              return "MiddleBreakline";
        case APIStairGrid_MiddleBreaklineFull:          return "MiddleBreaklineFull";
        case APIStairGrid_NoBreakMarkHidden:            return "NoBreakMarkHidden";
        case APIStairGrid_AboveBreakMarkHidden:         return "AboveBreakMarkHidden";
        case APIStairGrid_BelowBreakMarkHidden:         return "BelowBreakMarkHidden";
        case APIStairGrid_Multistory2DAllVisible:       return "Multistory2DAllVisible";
        case APIStairGrid_Multistory2DHiddenVisible:    return "Multistory2DHiddenVisible";
        case APIStairGrid_Multistory2DNoneVisibleHidden: return "Multistory2DNoneVisibleHidden";
        case APIStairGrid_WithBreakMarkAllVisible:      return "WithBreakMarkAllVisible";
        case APIStairGrid_WithBreakMarkHiddenVisible:   return "WithBreakMarkHiddenVisible";
        default:                                        return "Unknown";
    }
}

static const char* StairStoryVisibilityToString (API_StairStoryVisibilityID visibility)
{
    switch (visibility) {
        case APISSV_HomeStoryOnly:               return "HomeStoryOnly";
        case APISSV_HomeAndOneStoryUp:           return "HomeAndOneStoryUp";
        case APISSV_HomeAndOneStoryDown:         return "HomeAndOneStoryDown";
        case APISSV_HomeAndOneStoryUpAndDown:    return "HomeAndOneStoryUpAndDown";
        case APISSV_OneStoryUp:                  return "OneStoryUp";
        case APISSV_OneStoryDown:                return "OneStoryDown";
        case APISSV_AllStories:                  return "AllStories";
        case APISSV_AllRelevantStories:          return "AllRelevantStories";
        case APISSV_AllRelevantAndOneStoryUp:    return "AllRelevantAndOneStoryUp";
        case APISSV_AllRelevantAndOneStoryDown:  return "AllRelevantAndOneStoryDown";
        default:                                 return "Unknown";
    }
}

static const char* BreakLineAngleTypeToString (API_BreakLineAngleTypeID type)
{
    switch (type) {
        case APIBreakLineAngle_AngleToVertical:   return "AngleToVertical";
        case APIBreakLineAngle_AngleToHorizontal: return "AngleToHorizontal";
        case APIBreakLineAngle_NumberOfGoings:    return "NumberOfGoings";
        default:                                  return "Unknown";
    }
}

static const char* BreakLinePositionTypeToString (API_BreakLinePositionTypeID type)
{
    switch (type) {
        case APIBreakLinePosition_FloorPlanCutPlaneHeight: return "FloorPlanCutPlaneHeight";
        case APIBreakLinePosition_CustomHeight:            return "CustomHeight";
        case APIBreakLinePosition_AtNthRiser:              return "AtNthRiser";
        default:                                           return "Unknown";
    }
}

static const char* StairStructSymbTypeToString (Int32 type)
{
    switch (type) {
        case APIST_UnderStructure: return "UnderStructure";
        case APIST_Stringer:       return "Stringer";
        default:                   return "Unknown";
    }
}

static const char* StairStructSymbViewToString (Int32 view)
{
    switch (view) {
        case APISV_FloorPlan:   return "FloorPlan";
        case APISV_CeilingPlan: return "CeilingPlan";
        default:                return "Unknown";
    }
}

static const char* StairStructSymbVisibilityToString (Int32 structure)
{
    switch (structure) {
        case APISV_Beam:         return "Beam";
        case APISV_Cantilevered: return "Cantilevered";
        case APISV_Stringer:     return "Stringer";
        case APISV_Monolith:     return "Monolith";
        default:                 return "Unknown";
    }
}

static const char* StairStructSymbPartToString (Int32 part)
{
    switch (part) {
        case APISP_Visible: return "Visible";
        case APISP_Hidden:  return "Hidden";
        default:            return "Unknown";
    }
}

static const char* StairStructSymbRelevantStoriesToString (Int32 stories)
{
    switch (stories) {
        case APISCV_ALL_STORIES:     return "AllStories";
        case APISCV_BELOW_RELEVANT:  return "BelowRelevant";
        case APISCV_BOTTOM_RELEVANT: return "BottomRelevant";
        case APISCV_MID_RELEVANT:    return "MiddleRelevant";
        case APISCV_TOP_RELEVANT:    return "TopRelevant";
        case APISCV_ABOVE_RELEVANT:  return "AboveRelevant";
        default:                     return "Unknown";
    }
}

static void AddStairAttributeId (GS::ObjectState& os, const char* name, API_AttrTypeID typeID, API_AttributeIndex index)
{
    if (index != APIInvalidAttributeIndex) {
        os.Add (name, CreateGuidObjectState (GetAttributeGuidFromIndex (typeID, index)));
    }
}

static GS::ObjectState CreateStairLayoutObjectState (const API_StairLayoutData& layout)
{
    GS::ObjectState os;
    os.Add ("visibility", CreateStoryVisibilityObjectState (layout.visibility));
    os.Add ("isAutoOnStoryVisibility", layout.isAutoOnStoryVisibility);
    os.Add ("storyVisibility", StairStoryVisibilityToString (layout.storyVisibility));
    os.Add ("gridTypeAbove", StairGridTypeToString (layout.gridTypeAbove));
    os.Add ("gridTypeTop", StairGridTypeToString (layout.gridTypeTop));
    os.Add ("gridTypeMiddle", StairGridTypeToString (layout.gridTypeMiddle));
    os.Add ("gridTypeBottom", StairGridTypeToString (layout.gridTypeBottom));
    os.Add ("gridTypeBelow", StairGridTypeToString (layout.gridTypeBelow));
    os.Add ("showWalkingLine", layout.showWalkingLine);
    os.Add ("showNumbering", layout.showNumbering);
    os.Add ("showUpDownText", layout.showUpDownText);
    os.Add ("showDescription", layout.showDescription);
    os.Add ("showStructure", layout.showStructure);
    os.Add ("breakLineAngleType", BreakLineAngleTypeToString (layout.breakLineAngleType));
    os.Add ("breakLineAngle", layout.breakLineAngle);
    os.Add ("breakLineAngleNumberOfGoings", static_cast<Int32> (layout.breakLineAngleNumberOfGoings));
    os.Add ("breakLineDistance", layout.breakLineDistance);
    os.Add ("breakLinePositionType", BreakLinePositionTypeToString (layout.breakLinePositionType));
    os.Add ("upperBreakLineCustomPosition", layout.upperBreakLineCustomPosition);
    os.Add ("lowerBreakLineCustomPosition", layout.lowerBreakLineCustomPosition);
    os.Add ("upperBreakLineNthRiserPosition", static_cast<Int32> (layout.upperBreakLineNthRiserPosition));
    os.Add ("lowerBreakLineNthRiserPosition", static_cast<Int32> (layout.lowerBreakLineNthRiserPosition));
    os.Add ("overrideLineType", layout.overrideLineType);
    AddStairAttributeId (os, "lineTypeId", API_LinetypeID, layout.lineType);
    os.Add ("overridePen", layout.overridePen);
    os.Add ("pen", static_cast<Int32> (layout.pen));
    os.Add ("overrideSymbolFill", layout.overrideSymbolFill);
    AddStairAttributeId (os, "symbolFillId", API_FilltypeID, layout.symbolFill);
    os.Add ("symbolFillPen", static_cast<Int32> (layout.symbolFillPen));
    os.Add ("symbolFillBackgroundPen", static_cast<Int32> (layout.symbolFillBkgPen));
    return os;
}

static void AddStairStructureSymbolDetails (const API_StairType& stair, GS::ObjectState& os)
{
    const auto& symbols = os.AddList<GS::ObjectState> ("structureSymbols");
    for (Int32 type = 0; type < API_StairStructSymbTypeNum; ++type) {
        for (Int32 view = 0; view < API_StairStructSymbViewNum; ++view) {
            const API_StairStructureSymbolData& data = stair.structSymbData[type][view];
            GS::ObjectState symbol;
            symbol.Add ("structureType", StairStructSymbTypeToString (type));
            symbol.Add ("view", StairStructSymbViewToString (view));
            AddStairAttributeId (symbol, "visibleLineTypeId", API_LinetypeID, data.visibleLineType);
            symbol.Add ("visibleLinePen", static_cast<Int32> (data.visibleLinePen));
            AddStairAttributeId (symbol, "hiddenLineTypeId", API_LinetypeID, data.hiddenLineType);
            symbol.Add ("hiddenLinePen", static_cast<Int32> (data.hiddenLinePen));
            AddStairAttributeId (symbol, "visibleFillId", API_FilltypeID, data.visibleFillType);
            symbol.Add ("visibleFillPen", static_cast<Int32> (data.visibleFillPen));
            symbol.Add ("visibleFillBackgroundPen", static_cast<Int32> (data.visibleFillBackgroundPen));
            AddStairAttributeId (symbol, "hiddenFillId", API_FilltypeID, data.hiddenFillType);
            symbol.Add ("hiddenFillPen", static_cast<Int32> (data.hiddenFillPen));
            symbol.Add ("hiddenFillBackgroundPen", static_cast<Int32> (data.hiddenFillBackgroundPen));
            symbols (symbol);
        }
    }

    const auto& monolithSymbols = os.AddList<GS::ObjectState> ("monolithStructureSymbols");
    for (Int32 view = 0; view < API_StairStructSymbViewNum; ++view) {
        for (Int32 part = 0; part < API_StairStructSymbPartNum; ++part) {
            const API_StairMonolithStructureSymbolData& data = stair.monolithStructureSymbolData[view][part];
            GS::ObjectState symbol;
            symbol.Add ("view", StairStructSymbViewToString (view));
            symbol.Add ("part", StairStructSymbPartToString (part));
            AddStairAttributeId (symbol, "goingLineTypeId", API_LinetypeID, data.goingLineType);
            symbol.Add ("goingLinePen", static_cast<Int32> (data.goingLinePen));
            AddStairAttributeId (symbol, "goingNosingLineTypeId", API_LinetypeID, data.goingNosingLineType);
            symbol.Add ("goingNosingLinePen", static_cast<Int32> (data.goingNosingLinePen));
            AddStairAttributeId (symbol, "connectionLineTypeId", API_LinetypeID, data.connectionLineType);
            symbol.Add ("connectionLinePen", static_cast<Int32> (data.connectionLinePen));
            AddStairAttributeId (symbol, "connectionDetailLineTypeId", API_LinetypeID, data.connectionDetailLineType);
            symbol.Add ("connectionDetailLinePen", static_cast<Int32> (data.connectionDetailLinePen));
            AddStairAttributeId (symbol, "drainingFillId", API_FilltypeID, data.drainingFillType);
            symbol.Add ("drainingFillPen", static_cast<Int32> (data.drainingFillPen));
            symbol.Add ("drainingFillBackgroundPen", static_cast<Int32> (data.drainingFillBackGroundPen));
            AddStairAttributeId (symbol, "contourLineTypeId", API_LinetypeID, data.contourLineType);
            symbol.Add ("contourLinePen", static_cast<Int32> (data.contourLinePen));
            monolithSymbols (symbol);
        }
    }
}

static GS::ObjectState CreateStairStructureVisibilityOnStoryObjectState (Int32 relevantStories, const API_StairStructureComponentSettingsVisibilityOnStory& onStory)
{
    GS::ObjectState os;
    os.Add ("relevantStories", StairStructSymbRelevantStoriesToString (relevantStories));
    const auto& structures = os.AddList<GS::ObjectState> ("structures");
    for (Int32 part = 0; part < API_StairStructSymbPartNum; ++part) {
        for (Int32 structure = 0; structure < API_StairStructSymbVisibilityNum; ++structure) {
            structures (GS::ObjectState (
                "part", StairStructSymbPartToString (part),
                "structure", StairStructSymbVisibilityToString (structure),
                "visible", onStory.structureVisibility[part][structure]));
        }
    }
    const auto& fills = os.AddList<GS::ObjectState> ("fills");
    for (Int32 part = 0; part < API_StairStructSymbPartNum; ++part) {
        for (Int32 type = 0; type < API_StairStructSymbTypeNum; ++type) {
            fills (GS::ObjectState (
                "part", StairStructSymbPartToString (part),
                "structureType", StairStructSymbTypeToString (type),
                "visible", onStory.fillVisibility[part][type]));
        }
    }
    const auto& monolithParts = os.AddList<GS::ObjectState> ("monolithParts");
    for (Int32 part = 0; part < API_StairStructSymbPartNum; ++part) {
        const API_MonolithPartsVisibilityData& data = onStory.monolithPartsVisibility[part];
        GS::ObjectState partOS;
        partOS.Add ("part", StairStructSymbPartToString (part));
        partOS.Add ("connectionVisible", data.connectionVisible);
        partOS.Add ("drainingVisible", data.drainingVisible);
        partOS.Add ("landingLineVisible", data.landingLineVisible);
        partOS.Add ("structureGoingVisible", data.structureGoingVisible);
        partOS.Add ("structureGoingNosingVisible", data.structureGoingNosingVisible);
        monolithParts (partOS);
    }
    return os;
}

static void AddStairFloorPlanDetails (const API_StairType& stair, GS::ObjectState& os)
{
    os.Add ("stairDisplayType", StairDisplayTypeToString (stair.stairDisplayType));
    os.Add ("floorPlanLayout", CreateStairLayoutObjectState (stair.fpdLayout));
    os.Add ("reflectedCeilingPlanLayout", CreateStairLayoutObjectState (stair.rcpdLayout));
    os.Add ("structureVisibility", stair.structureVisibility);
    AddStairStructureSymbolDetails (stair, os);

    const auto& onStories = os.AddList<GS::ObjectState> ("structureVisibilityOnStories");
    for (Int32 view = 0; view < API_StairStructSymbViewNum; ++view) {
        const API_StairStructureComponentSettingsVisibility& visibility = stair.structureVisibilityOnStories[view];
        GS::ObjectState viewOS;
        viewOS.Add ("view", StairStructSymbViewToString (view));
        viewOS.Add ("uniformSymbolRepresentationEnabled", visibility.uniformSymbolRepresentationEnabled);
        const auto& stories = viewOS.AddList<GS::ObjectState> ("stories");
        for (Int32 relevantStories = 0; relevantStories < API_StairStructSymbRelevantStoriesNum; ++relevantStories) {
            stories (CreateStairStructureVisibilityOnStoryObjectState (relevantStories, visibility.structureVisibilityOnStories[relevantStories]));
        }
        onStories (viewOS);
    }
}

// The baseline position of a stair, with the names CreateStairs takes (Auto only on reading).
static const char* StairLinePositionToString (API_LinePositionID position)
{
    switch (position) {
        case APILP_Left:   return "Left";
        case APILP_Right:  return "Right";
        case APILP_Center: return "Center";
        case APILP_Auto:   return "Auto";
        default:           return "Unknown";
    }
}

static const char* StairPartRoleToString (API_StairPartRoleID role)
{
    switch (role) {
        case APISR_Run:     return "Run";
        case APISR_Landing: return "Landing";
        default:            return "Unknown";
    }
}

static const char* StairStructureSideToString (API_StairStructureSideID side)
{
    switch (side) {
        case APISS_LeftSide:  return "LeftSide";
        case APISS_RightSide: return "RightSide";
        case APISS_UnderSide: return "UnderSide";
        default:              return "Unknown";
    }
}

static const char* StairStructureTypeToString (API_StairStructureTypeID structType)
{
    switch (structType) {
        case APIST_Side:                return "Side";
        case APIST_Monolith:            return "Monolith";
        case APIST_BeamSupport:         return "BeamSupport";
        case APIST_CantileveredSupport: return "CantileveredSupport";
        default:                        return "Unknown";
    }
}

static const char* StairStructBottomTypeToString (API_StairStructBottomTypeID bottomType)
{
    switch (bottomType) {
        case APISB_Stepped: return "Stepped";
        case APISB_Flat:    return "Flat";
        case APISB_Smooth:  return "Smooth";
        default:            return "Unknown";
    }
}

// The cut fill pens of a monolithic stair structure: API_OverriddenPen from Archicad 27, before
// that an API_OverriddenAttribute whose attributeIndex holds the pen (AC25 and AC26 DevKits, where
// the background pen is named cutFillBackPen). Both are read into the OverriddenPen shape.
static void AddStairMonolithCutFillPens (const API_MonolithStairStructData& monolith, GS::ObjectState& os)
{
#ifdef ServerMainVers_2700
    os.Add ("cutFillPen", CreateOverriddenPenObjectState (monolith.cutFillPen));
    os.Add ("cutFillBackgroundPen", CreateOverriddenPenObjectState (monolith.cutFillBackgroundPen));
#else
    GS::ObjectState cutFillPenOs ("overridden", monolith.cutFillPen.overridden);
    if (monolith.cutFillPen.overridden) {
        cutFillPenOs.Add ("penIndex", static_cast<Int32> (monolith.cutFillPen.attributeIndex));
    }
    os.Add ("cutFillPen", cutFillPenOs);
    GS::ObjectState cutFillBackgroundPenOs ("overridden", monolith.cutFillBackPen.overridden);
    if (monolith.cutFillBackPen.overridden) {
        cutFillBackgroundPenOs.Add ("penIndex", static_cast<Int32> (monolith.cutFillBackPen.attributeIndex));
    }
    os.Add ("cutFillBackgroundPen", cutFillBackgroundPenOs);
#endif
}

static GS::ObjectState CreateStairMonolithObjectState (const API_MonolithStairStructData& monolith)
{
    GS::ObjectState os;
    os.Add ("thinning", monolith.thinning);
    os.Add ("monolithThickness", monolith.monolithThickness);
    os.Add ("bottomOversize", monolith.bottomOversize);
    AddStairAttributeId (os, "buildingMaterialId", API_BuildingMaterialID, monolith.buildingMaterial);
    AddStairAttributeId (os, "sideFillId", API_FilltypeID, monolith.sideFill);
    os.Add ("materialsChained", monolith.materialsChained);
    os.Add ("topMaterial", CreateOverriddenMaterialObjectState (monolith.topMaterial));
    os.Add ("leftMaterial", CreateOverriddenMaterialObjectState (monolith.leftMaterial));
    os.Add ("rightMaterial", CreateOverriddenMaterialObjectState (monolith.rightMaterial));
    os.Add ("bottomMaterial", CreateOverriddenMaterialObjectState (monolith.bottomMaterial));
    AddStairAttributeId (os, "surfaceMaterialId", API_MaterialID, monolith.surfaceMaterial);
    AddStairAttributeId (os, "cutLineTypeId", API_LinetypeID, monolith.cutLineType);
    os.Add ("cutLinePen", static_cast<Int32> (monolith.cutLinePen));
    AddStairAttributeId (os, "lineTypeId", API_LinetypeID, monolith.lineType);
    os.Add ("pen", static_cast<Int32> (monolith.pen));
    AddStairMonolithCutFillPens (monolith, os);
    os.Add ("uniformDrainings", monolith.uniformDrainings);
    const auto& drainings = os.AddList<GS::ObjectState> ("drainings");
    for (Int32 side = 0; side < API_StairDrainSideNum; ++side) {
        const API_StairStructureDrainingData& draining = monolith.draining[side];
        GS::ObjectState drainingOs;
        drainingOs.Add ("side", side == APIDS_Left ? "Left" : "Right");
        drainingOs.Add ("enabled", draining.enabled);
        drainingOs.Add ("width", draining.width);
        drainingOs.Add ("offset", draining.offset);
        drainingOs.Add ("horizontalDepth", draining.horizontalDepth);
        drainingOs.Add ("verticalDepth", draining.verticalDepth);
        drainingOs.Add ("material", CreateOverriddenMaterialObjectState (draining.material));
        drainingOs.Add ("surfaceType", draining.surfaceType == APIST_Smooth ? "Smooth" : "Stepped");
        drainings (drainingOs);
    }
    return os;
}

static GS::ObjectState CreateStairSideStructureObjectState (const API_SideStairStructData& sideStair)
{
    GS::ObjectState os;
    os.Add ("width", sideStair.width);
    os.Add ("heightAboveTread", sideStair.heightAboveTread);
    os.Add ("heightMeasure", sideStair.heightMeasure == APIHM_Vertical ? "Vertical" : "Perpendicular");
    return os;
}

// One structure of a stair (#2866), in the StairStructureDetails shape: the per-part settings
// ModifyStairs writes, and the data of its type. API_StairStructureType::data is a union, so only
// the member of the structure's type is read: monolith for a Monolith, sideStair for a Side
// structure; beam supported and cantilevered structures have none. The role and side are given,
// since the per-part settings of the stair (API_StairType::structure[role][side]) are indexed by
// them, while a StairStructure subelement carries its own.
static void AddStairStructureDetails (const API_StairStructureType& structure, API_StairPartRoleID role, API_StairStructureSideID side, GS::ObjectState& os)
{
    os.Add ("role", StairPartRoleToString (role));
    os.Add ("side", StairStructureSideToString (side));
    os.Add ("visible", structure.visible);
    os.Add ("structureType", StairStructureTypeToString (structure.structType));
    os.Add ("bottomType", StairStructBottomTypeToString (structure.bottomType));
    os.Add ("thickness", structure.thickness);
    os.Add ("horizontalThickness", structure.horizontalThickness);
    if (structure.structType == APIST_Monolith) {
        os.Add ("monolith", CreateStairMonolithObjectState (structure.data.monolith));
    } else if (structure.structType == APIST_Side) {
        os.Add ("sideStair", CreateStairSideStructureObjectState (structure.data.sideStair));
    }
}

// What identifies a tread, riser or structure subelement within its stair (#3693): the library part
// Archicad built it from, the number of the step it belongs to and its subelement id. Archicad sets
// them when it builds the stair, so they are read only.
static void AddStairSubelementIdentity (const API_Guid& libId, UInt32 sequenceNumber, UInt32 subElemId, GS::ObjectState& os)
{
    os.Add ("libraryPartGuid", APIGuidToString (libId));
    os.Add ("stepNumber", static_cast<Int64> (sequenceNumber));
    os.Add ("subelementId", static_cast<Int64> (subElemId));
}

// The structure settings of every part and side of a stair (API_StairType::structure), in the
// order Run LeftSide, RightSide, UnderSide, then the same for Landing.
static void AddStairStructures (const API_StairType& stair, GS::ObjectState& os)
{
    const auto& structures = os.AddList<GS::ObjectState> ("structures");
    for (Int32 role = 0; role < API_StairPartRoleNum; ++role) {
        for (Int32 side = 0; side < API_StairStructureSideNum; ++side) {
            GS::ObjectState structureOs;
            AddStairStructureDetails (stair.structure[role][side], static_cast<API_StairPartRoleID> (role), static_cast<API_StairStructureSideID> (side), structureOs);
            structureOs.Add ("libraryPartGuid", APIGuidToString (stair.structure[role][side].libId));
            structures (structureOs);
        }
    }
}

// The enum winder settings of a baseline vertex, in the names of the StairWinderNumType,
// StairWinderType, StairInnerWidthOffsetType and StairDividedLandingWinderNumType definitions.
static void AddStairVertexWinderEnums (const API_StairPolylineVertexData& vertex, GS::ObjectState& os)
{
    switch (vertex.numOfWindersType) {
        case APIWN_Min: os.Add ("numOfWindersType", "Minimum"); break;
        case APIWN_Fix: os.Add ("numOfWindersType", "Fixed");   break;
        default: break;
    }
    switch (vertex.winderType) {
        case APIWT_DINTurn: os.Add ("winderType", "AuxiliaryWalkingLine"); break;
        case APIWT_NZETurn: os.Add ("winderType", "TwoPoints");            break;
        case APIWT_SIPTurn: os.Add ("winderType", "SinglePoint");          break;
        case APIWT_AGNTurn: os.Add ("winderType", "PrincipalLines");       break;
        default: break;
    }
    switch (vertex.innerWidthOffsetType) {
        case APIIWO_Min: os.Add ("innerWidthOffsetType", "Minimum"); break;
        case APIIWO_Fix: os.Add ("innerWidthOffsetType", "Fixed");   break;
        default: break;
    }
    switch (vertex.dividedLandingNumOfWindersType) {
        case APIDWN_Max:     os.Add ("dividedLandingNumOfWindersType", "Maximum"); break;
        case APIDWN_Optimal: os.Add ("dividedLandingNumOfWindersType", "Optimal"); break;
        case APIDWN_Fix:     os.Add ("dividedLandingNumOfWindersType", "Fixed");   break;
        case APIDWN_Uniform: os.Add ("dividedLandingNumOfWindersType", "Uniform"); break;
        default: break;
    }
}

// The segment type of each baseline edge and the turn of each baseline vertex (memo
// stairBaseLine.edgeData and vertexData, plain pointers). The DevKit does not state their size;
// on Archicad 29 both hold nPoints + 1 entries with slot 0 unused, like the coords (#1628): entry i
// belongs to point i, and edge i runs from point i to point i + 1. They are reported without
// slot 0, so they line up with baseLinePoints.
static void AddStairBaseLineSegmentsFromMemo (const API_StairPolylineData& baseLine, GSIndex nPoints, GS::ObjectState& os)
{
    if (baseLine.edgeData != nullptr) {
        const GSSize nEdgeData = BMGetPtrSize (reinterpret_cast<GSPtr> (baseLine.edgeData)) / sizeof (API_StairPolylineEdgeData);
        const auto& edges = os.AddList<GS::ObjectState> ("baseLineEdges");
        for (GSIndex i = 1; i < nPoints && i < nEdgeData; ++i) {
            edges (GS::ObjectState ("segmentType", StairSegmentTypeToString (baseLine.edgeData[i].segmentType)));
        }
    }
    if (baseLine.vertexData != nullptr) {
        const GSSize nVertexData = BMGetPtrSize (reinterpret_cast<GSPtr> (baseLine.vertexData)) / sizeof (API_StairPolylineVertexData);
        const auto& vertices = os.AddList<GS::ObjectState> ("baseLineVertices");
        for (GSIndex i = 1; i <= nPoints && i < nVertexData; ++i) {
            const API_StairPolylineVertexData& vertex = baseLine.vertexData[i];
            GS::ObjectState vertexOs (
                "turnType", StairTurnTypeToString (vertex.turnType),
                "landingStartEdgeOffset", vertex.currLandingStartEdgeOffset,
                "landingEndEdgeOffset", vertex.currLandingEndEdgeOffset,
                "minLandingStartEdgeOffset", vertex.minLandingStartEdgeOffset,
                "minLandingEndEdgeOffset", vertex.minLandingEndEdgeOffset);
            // The per-turn winder settings (#3152), which CreateStairs takes in the same names. An
            // enum value this add-on does not know is left out.
            vertexOs.Add ("winderStepNumBackward", static_cast<Int32> (vertex.winderStepNumBackward));
            vertexOs.Add ("winderStepNumForward", static_cast<Int32> (vertex.winderStepNumForward));
            AddStairVertexWinderEnums (vertex, vertexOs);
            vertexOs.Add ("dividedLandingFixedNumOfSteps", static_cast<Int32> (vertex.dividedLandingFixedNumOfSteps));
            vertexOs.Add ("symmetricalLandingOffset", vertex.symmetricalLandingOffset);
            vertices (vertexOs);
        }
    }
}

// The baseline of a Stair is a polyline, not a polygon: it lives in the memo's stairBaseLine
// (the very handle CreateStairsCommand::SetTypeSpecificParameters fills in to place one),
// 1-based like the other memo polygons, with no closing vertex. Read with APIMemoMask_All,
// the way CalculateStairBounds and GetSubelementsOfHierarchicalElements already read the
// Stair's memo in this file. The arcs come back with the same 0-based indices as the
// polygon arcs of the other element types.
// On a placed stair the coords are in the stair's basePlane (a stair created at (110, 0)
// reads its baseline from (0, 0), #1561), so they are transformed by it (StairPlanToModel)
// to report them in the same coordinates as CreateStairs takes them.
// The going of a Stair (#823). API_StairType::treadDepth is not kept in step with the modeled
// treads (Archicad 29 reads 0 on every placed stair, whatever its going, and 1 on some), so it
// is not used: the stair is laid out from its rules and its baseline. The going is
// measured along the walking line, so on a stair without landings it is the walking line's
// length divided by the number of treads (checked on straight and winder stairs, with and without
// the extra top tread). A landing is on the walking line too, so a stair with one gets no value.
static GS::Optional<double> GetStairGoing (const API_ElementMemo& memo, const API_StairType& stair)
{
    if (stair.treadNum == 0 || memo.stairWalkingLine.coords == nullptr) {
        return GS::NoValue;
    }

    const API_StairPolylineData& baseLine = memo.stairBaseLine;
    if (baseLine.coords != nullptr) {
        const GSSize nBaseCoords = BMhGetSize (reinterpret_cast<GSHandle> (baseLine.coords)) / sizeof (API_Coord);
        if (baseLine.edgeData != nullptr) {
            const GSSize nEdgeData = BMGetPtrSize (reinterpret_cast<GSPtr> (baseLine.edgeData)) / sizeof (API_StairPolylineEdgeData);
            for (GSIndex i = 1; i < nBaseCoords - 1 && i < nEdgeData; ++i) {
                if (baseLine.edgeData[i].segmentType != APIST_StepsSegment) {
                    return GS::NoValue;
                }
            }
        }
        if (baseLine.vertexData != nullptr) {
            // The end points report a landing turn on every stair; only the inner ones count.
            const GSSize nVertexData = BMGetPtrSize (reinterpret_cast<GSPtr> (baseLine.vertexData)) / sizeof (API_StairPolylineVertexData);
            for (GSIndex i = 2; i < nBaseCoords - 1 && i < nVertexData; ++i) {
                const API_StairTurnTypeID turnType = baseLine.vertexData[i].turnType;
                if (turnType == APIST_LandingTurn || turnType == APIST_DividedLandingTurn) {
                    return GS::NoValue;
                }
            }
        }
    }

    const API_StairPolylineData& line = memo.stairWalkingLine;
    const GSSize nCoords = BMhGetSize (reinterpret_cast<GSHandle> (line.coords)) / sizeof (API_Coord);
    GSIndex last = nCoords - 1;
    if (line.pends != nullptr && BMhGetSize (reinterpret_cast<GSHandle> (line.pends)) / sizeof (Int32) > 1) {
        last = (*line.pends)[1];
    }
    const GSSize nArcs = line.parcs != nullptr ? BMhGetSize (reinterpret_cast<GSHandle> (line.parcs)) / sizeof (API_PolyArc) : 0;
    double length = 0.0;
    for (GSIndex i = 2; i <= last && i < nCoords; ++i) {
        const API_Coord& from = (*line.coords)[i - 1];
        const API_Coord& to = (*line.coords)[i];
        double segment = std::sqrt ((to.x - from.x) * (to.x - from.x) + (to.y - from.y) * (to.y - from.y));
        for (GSIndex k = 0; k < nArcs; ++k) {
            const API_PolyArc& arc = (*line.parcs)[k];
            if (arc.begIndex == i - 1 && arc.endIndex == i && std::abs (arc.arcAngle) > 1e-9) {
                const double halfAngle = std::abs (arc.arcAngle) / 2.0;
                segment *= halfAngle / std::sin (halfAngle);
            }
        }
        length += segment;
    }
    if (length <= 0.0) {
        return GS::NoValue;
    }
    return length / stair.treadNum;
}

// The memo polylines of a stair (baseline, boundaries, walking lines) are in the stair's own
// coordinate system, basePlane: a point is basePoint + x * axisX + y * axisY in model coordinates.
// Adding only basePoint was right for a stair that is neither rotated nor mirrored; a mirrored
// stair (axisY reversed) came back mirrored about its start point. A mirrored stair (axisX and
// axisY of the opposite handedness) also bends its arcs the other way.
static API_Coord StairPlanToModel (const API_Plane3D& plane, const API_Coord& c)
{
    return { plane.basePoint.x + c.x * plane.axisX.x + c.y * plane.axisY.x,
             plane.basePoint.y + c.x * plane.axisX.y + c.y * plane.axisY.y };
}

static bool IsStairPlaneMirrored (const API_Plane3D& plane)
{
    return plane.axisX.x * plane.axisY.y - plane.axisX.y * plane.axisY.x < 0.0;
}

static GS::ObjectState CreateStairPlanArcObjectState (const API_Plane3D& plane, const API_PolyArc& arc)
{
    const double arcAngle = IsStairPlaneMirrored (plane) ? -arc.arcAngle : arc.arcAngle;
    return GS::ObjectState ("begIndex", arc.begIndex - 1, "endIndex", arc.endIndex - 1, "arcAngle", arcAngle);
}

static void AddStairBaseLineFromMemo (const API_ElementMemo& memo, const API_Plane3D& plane, GS::ObjectState& os)
{
    const auto& coords = os.AddList<GS::ObjectState> ("baseLinePoints");
    if (memo.stairBaseLine.coords == nullptr) {
        return;
    }
    const auto& baseLine = memo.stairBaseLine;

    const GSSize nCoords = BMhGetSize (reinterpret_cast<GSHandle> (baseLine.coords)) / sizeof (API_Coord);
    GSIndex last = nCoords - 1;
    if (baseLine.pends != nullptr && BMhGetSize (reinterpret_cast<GSHandle> (baseLine.pends)) / sizeof (Int32) > 1) {
        last = (*baseLine.pends)[1];
    }
    for (GSIndex i = 1; i <= last && i < nCoords; ++i) {
        coords (Create2DCoordinateObjectState (StairPlanToModel (plane, (*baseLine.coords)[i])));
    }

    AddStairBaseLineSegmentsFromMemo (baseLine, last < nCoords ? last : nCoords - 1, os);

    if (baseLine.parcs == nullptr) {
        return;
    }
    const GSSize nArcs = BMhGetSize (reinterpret_cast<GSHandle> (baseLine.parcs)) / sizeof (API_PolyArc);
    if (nArcs == 0) {
        return;
    }
    const auto& arcs = os.AddList<GS::ObjectState> ("baseLineArcs");
    for (GSIndex i = 0; i < nArcs; ++i) {
        arcs (CreateStairPlanArcObjectState (plane, (*baseLine.parcs)[i]));
    }
}

// The last point of the first (and only) polyline of a stair memo polyline: pends[1] when
// given, else the last coord. Like the baseline, the coords are 1-based with slot 0 unused.
static GSIndex GetStairMemoPolylineLast (API_Coord** coords, Int32** pends)
{
    if (coords == nullptr) {
        return 0;
    }
    const GSSize nCoords = BMhGetSize (reinterpret_cast<GSHandle> (coords)) / sizeof (API_Coord);
    GSIndex last = nCoords - 1;
    if (pends != nullptr && BMhGetSize (reinterpret_cast<GSHandle> (pends)) / sizeof (Int32) > 1 && (*pends)[1] < nCoords) {
        last = (*pends)[1];
    }
    return last;
}

// The arcs of a stair memo polyline whose both ends are within its first polyline.
static void AddStairMemoPolylineArcs (const API_Plane3D& plane, API_PolyArc** parcs, GSIndex last, GS::ObjectState& os)
{
    const auto& arcs = os.AddList<GS::ObjectState> ("arcs");
    if (parcs == nullptr) {
        return;
    }
    const GSSize nArcs = BMhGetSize (reinterpret_cast<GSHandle> (parcs)) / sizeof (API_PolyArc);
    for (GSIndex i = 0; i < nArcs; ++i) {
        const API_PolyArc& arc = (*parcs)[i];
        if (arc.begIndex >= 1 && arc.endIndex <= last) {
            arcs (CreateStairPlanArcObjectState (plane, arc));
        }
    }
}

// A walking line of a stair (memo stairWalkingLine, stairCustomWalkLine, stairCenterWalkLine):
// its points in model coordinates like the baseline, and its arcs.
// Not added when the memo has no such line.
static void AddStairWalkingLineFromMemo (const API_StairPolylineData& line, const API_Plane3D& plane, const char* name, GS::ObjectState& os)
{
    const GSIndex last = GetStairMemoPolylineLast (line.coords, line.pends);
    if (last < 1) {
        return;
    }
    GS::ObjectState lineOs;
    const auto& points = lineOs.AddList<GS::ObjectState> ("points");
    for (GSIndex i = 1; i <= last; ++i) {
        points (Create2DCoordinateObjectState (StairPlanToModel (plane, (*line.coords)[i])));
    }
    AddStairMemoPolylineArcs (plane, line.parcs, last, lineOs);
    os.Add (name, lineOs);
}

// The left (index 0) or right (index 1) boundary of a stair (memo stairBoundary): the outline of
// the stair on that side, and whether each edge is visible (edgeData, aligned the way the baseline's
// edgeData is). The vertexData zValue is not reported: Archicad 29 reads 0 at every point of a
// rising stair, so it is not the elevation of the point.
static void AddStairBoundaryFromMemo (const API_StairBoundaryData& boundary, const API_Plane3D& plane, const char* name, GS::ObjectState& os)
{
    const GSIndex last = GetStairMemoPolylineLast (boundary.coords, boundary.pends);
    if (last < 1) {
        return;
    }
    const GSSize nEdgeData = boundary.edgeData != nullptr ? BMGetPtrSize (reinterpret_cast<GSPtr> (boundary.edgeData)) / sizeof (API_StairBoundaryEdgeData) : 0;

    GS::ObjectState boundaryOs;
    boundaryOs.Add ("isCustom", boundary.isCustom);
    const auto& points = boundaryOs.AddList<GS::ObjectState> ("points");
    for (GSIndex i = 1; i <= last; ++i) {
        points (Create2DCoordinateObjectState (StairPlanToModel (plane, (*boundary.coords)[i])));
    }
    AddStairMemoPolylineArcs (plane, boundary.parcs, last, boundaryOs);
    const auto& edges = boundaryOs.AddList<GS::ObjectState> ("edges");
    for (GSIndex i = 1; i < last && i < nEdgeData; ++i) {
        edges (GS::ObjectState ("visible", boundary.edgeData[i].visible));
    }
    os.Add (name, boundaryOs);
}

// The plan geometry of a stair that is not its baseline: its two boundaries and its walking lines.
static void AddStairOutlineFromMemo (const API_ElementMemo& memo, const API_Plane3D& plane, GS::ObjectState& os)
{
    AddStairBoundaryFromMemo (memo.stairBoundary[0], plane, "leftBoundary", os);
    AddStairBoundaryFromMemo (memo.stairBoundary[1], plane, "rightBoundary", os);
    AddStairWalkingLineFromMemo (memo.stairWalkingLine, plane, "walkingLine", os);
    AddStairWalkingLineFromMemo (memo.stairCustomWalkLine, plane, "customWalkingLine", os);
    AddStairWalkingLineFromMemo (memo.stairCenterWalkLine, plane, "centerWalkingLine", os);
}

// The section line, the marked distant area line and the depth line of a Section (CutPlane), or of an
// Elevation, live in the memo's sectionSegmentMainCoords, sectionSegmentDistCoords and
// sectionSegmentDepthCoords, 0-based pointers with cutPlane.segment.nMainCoord, nDistCoord and
// nDepthCoord points (the main and depth lines are the very ones CreateSectionsCommand
// fills in to place one, #1607; the distant area line #4613). The counts are checked against the pointer sizes. depth and
// viewDirection are derived from the first segment of the section line and the first depth
// point, the way CreateSections puts the depth line to the left of start -> end.
static void AddSectionLinesFromMemo (const API_Guid& guid, GSSize nMainCoord, GSSize nDistCoord, GSSize nDepthCoord, GS::ObjectState& os)
{
    const auto& mainCoords = os.AddList<GS::ObjectState> ("mainCoordinates");
    const auto& distantAreaCoords = os.AddList<GS::ObjectState> ("distantAreaCoordinates");
    const auto& depthCoords = os.AddList<GS::ObjectState> ("depthCoordinates");

    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (guid, &memo, APIMemoMask_All) != NoError || memo.sectionSegmentMainCoords == nullptr) {
        return;
    }

    const GSSize nMain = std::min<GSSize> (nMainCoord,
        BMGetPtrSize (reinterpret_cast<GSPtr> (memo.sectionSegmentMainCoords)) / sizeof (API_Coord));
    for (GSIndex i = 0; i < nMain; ++i) {
        mainCoords (Create2DCoordinateObjectState (memo.sectionSegmentMainCoords[i]));
    }
    // The marked distant area line: memo sectionSegmentDistCoords, segment.nDistCoord points.
    if (memo.sectionSegmentDistCoords != nullptr) {
        const GSSize nDist = std::min<GSSize> (nDistCoord,
            BMGetPtrSize (reinterpret_cast<GSPtr> (memo.sectionSegmentDistCoords)) / sizeof (API_Coord));
        for (GSIndex i = 0; i < nDist; ++i) {
            distantAreaCoords (Create2DCoordinateObjectState (memo.sectionSegmentDistCoords[i]));
        }
    }
    if (nMain < 2) {
        return;
    }
    const API_Coord& begC = memo.sectionSegmentMainCoords[0];
    const API_Coord& endC = memo.sectionSegmentMainCoords[nMain - 1];
    os.Add ("startCoordinate", Create2DCoordinateObjectState (begC));
    os.Add ("endCoordinate", Create2DCoordinateObjectState (endC));

    if (memo.sectionSegmentDepthCoords == nullptr) {
        return;
    }
    const GSSize nDepth = std::min<GSSize> (nDepthCoord,
        BMGetPtrSize (reinterpret_cast<GSPtr> (memo.sectionSegmentDepthCoords)) / sizeof (API_Coord));
    for (GSIndex i = 0; i < nDepth; ++i) {
        depthCoords (Create2DCoordinateObjectState (memo.sectionSegmentDepthCoords[i]));
    }
    if (nDepth < 1) {
        return;
    }

    const API_Coord& secondC = memo.sectionSegmentMainCoords[1];
    const double dx = secondC.x - begC.x;
    const double dy = secondC.y - begC.y;
    const double length = std::sqrt (dx * dx + dy * dy);
    if (length < 1e-9) {
        return;
    }
    // Signed distance of the first depth point from the first segment, positive on its left.
    const API_Coord& depthC = memo.sectionSegmentDepthCoords[0];
    const double leftDistance = (dx * (depthC.y - begC.y) - dy * (depthC.x - begC.x)) / length;
    os.Add ("depth", std::fabs (leftDistance));
    const double side = leftDistance < 0.0 ? -1.0 : 1.0;
    const API_Coord viewDirection = { -dy / length * side, dx / length * side };
    os.Add ("viewDirection", Create2DCoordinateObjectState (viewDirection));
}

// The z values of curtain wall segments, frames and panels (begC, endC, gridOrigin, the panel
// polygon) are measured from the curtain wall's home story, not from project zero like the
// curtain wall's own 3D box. homeStoryLevel is that story's absolute level, so callers can add it.
static void AddCurtainWallHomeStoryLevel (const API_Guid& curtainWallGuid, const Stories& stories, GS::ObjectState& os)
{
    API_Element curtainWall = {};
    curtainWall.header.guid = curtainWallGuid;
    if (ACAPI_Element_Get (&curtainWall) == NoError) {
        os.Add ("homeStoryLevel", GetZPos (curtainWall.header.floorInd, 0.0, stories));
    }
}

// Shared "line-family settings" fields present on Line/PolyLine/Arc/Circle/Spline
// (API_LineType/API_PolyLineType/API_ArcType/API_SplineType all share this exact shape).
// NOTE: penWeight is deliberately NOT exposed here (GET or SET) - confirmed live that a raw
// penWeight override does not reliably take visible effect in Archicad; line thickness is
// controlled by which pen (linePenIndex) is assigned, since each pen has its own weight defined
// in the project's pen table. Exposing a non-functional field would be misleading.
static void AddLineFamilySettingsDetails (GS::ObjectState& os, const API_ExtendedPenType& linePen, API_AttributeIndex ltypeInd, bool roomSeparator, short determination)
{
    os.Add ("roomSeparator", roomSeparator);
    os.Add ("linePenIndex", linePen.penIndex);
    os.Add ("lineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, ltypeInd)));
    os.Add ("lineCategory", LineCategoryToString (determination));
}

// Reads the "lineCategory" of SetDetailsOfElements into determination and remembers it in
// requested for the read-back after the change. Returns the error text of an unknown category.
static GS::Optional<GS::UniString> SetLineCategoryField (const GS::ObjectState& typeSpecificDetails, short& determination, GS::Optional<short>& requested)
{
    GS::UniString lineCategory;
    if (!typeSpecificDetails.Get ("lineCategory", lineCategory)) {
        return {};
    }
    if (!LineCategoryFromString (lineCategory, determination)) {
        return GS::UniString ("lineCategory must be Drafting, Cut or SkinSeparator.");
    }
    requested = determination;
    return {};
}

// Returns true if any field was actually set (caller still needs to set its own type's mask bits).
static bool SetLineFamilySettingsFields (const GS::ObjectState& typeSpecificDetails, API_ExtendedPenType& linePen, API_AttributeIndex& ltypeInd, bool& roomSeparator,
                                         bool& penChanged, bool& ltypeChanged, bool& roomSepChanged)
{
    short penIndex = 0;
    if (typeSpecificDetails.Get ("linePenIndex", penIndex)) {
        linePen.penIndex = penIndex;
        linePen.colorOverridePenIndex = 0;
        penChanged = true;
    }
    const GS::ObjectState* lineTypeId = typeSpecificDetails.Get ("lineTypeId");
    if (lineTypeId != nullptr) {
        ltypeInd = GetAttributeIndexFromGuid (API_LinetypeID, GetGuidFromObjectState (*lineTypeId));
        ltypeChanged = true;
    }
    if (typeSpecificDetails.Get ("roomSeparator", roomSeparator)) {
        roomSepChanged = true;
    }
    return penChanged || ltypeChanged || roomSepChanged;
}

// Writes the "bezierHandles" of SetDetailsOfElements to a placed Spline (#4612): its points as they
// are, the handles given (one per point) and autoSmooth off, in a change of their own, then reads
// the handles back. The DevKit says ACAPI_Element_Change reaches only a spline's settings, so what
// Archicad did not keep is found by that read-back, and the spline is then put back as it was.
// Returns the error text of the item; empty when Archicad kept every handle.
static GS::UniString ApplySplineBezierHandles (const API_Guid& splineGuid, const GS::Array<GS::ObjectState>& handles)
{
    API_Element original = {};
    original.header.guid = splineGuid;
    API_ElementMemo originalMemo = {};
    const GS::OnExit originalMemoGuard ([&originalMemo] () { ACAPI_DisposeElemMemoHdls (&originalMemo); });
    if (ACAPI_Element_Get (&original) != NoError || ACAPI_Element_GetMemo (splineGuid, &originalMemo, APIMemoMask_All) != NoError || originalMemo.coords == nullptr) {
        return "The spline could not be read, so nothing of it was changed.";
    }
    const Int32 nPoints = (Int32) (BMGetHandleSize (reinterpret_cast<GSHandle> (originalMemo.coords)) / sizeof (API_Coord));
    if ((Int32) handles.GetSize () != nPoints) {
        return GS::UniString::Printf ("bezierHandles must have one handle for each of the %d points of the spline, not %d; nothing of it was changed.", nPoints, (Int32) handles.GetSize ());
    }

    API_ElementMemo memo = {};
    const GS::OnExit memoGuard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    memo.coords = reinterpret_cast<API_Coord**> (BMAllocateHandle (nPoints * sizeof (API_Coord), ALLOCATE_CLEAR, 0));
    if (memo.coords == nullptr || !SetSplineBezierDirs (handles, memo)) {
        return "Failed to allocate the Bezier handles of the spline; nothing of it was changed.";
    }
    for (Int32 i = 0; i < nPoints; ++i) {
        (*memo.coords)[i] = (*originalMemo.coords)[i];
    }

    API_Element elem = original;
    elem.spline.autoSmooth = false;
    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, autoSmooth);
    const GSErrCode err = ACAPI_Element_Change (&elem, &mask, &memo, APIMemoMask_Polygon, true);
    const GS::UniString notKept = err == NoError ? GetSplineBezierHandlesNotKept (splineGuid, handles) : GS::UniString::Printf (" bezierHandles (Archicad answered error %d).", static_cast<int> (err));
    if (notKept.IsEmpty ()) {
        return {};
    }

    // Put back: the handles the spline had, and its autoSmooth.
    GS::Array<GS::ObjectState> originalHandles;
    if (originalMemo.bezierDirs != nullptr) {
        const Int32 nDirs = (Int32) (BMGetHandleSize (reinterpret_cast<GSHandle> (originalMemo.bezierDirs)) / sizeof (API_SplineDir));
        for (Int32 i = 0; i < nDirs; ++i) {
            const API_SplineDir& dir = (*originalMemo.bezierDirs)[i];
            originalHandles.Push (GS::ObjectState ("direction", dir.dirAng, "previousLength", dir.lenPrev, "nextLength", dir.lenNext));
        }
    }
    GS::UniString notPutBack = PutElementBack (original, mask, &originalMemo, APIMemoMask_Polygon,
        [] (const API_Element& before, const API_Element& after) { return before.spline.autoSmooth != after.spline.autoSmooth ? GS::UniString ("autoSmooth") : GS::UniString (); });
    if (notPutBack.IsEmpty () && !originalHandles.IsEmpty () && !GetSplineBezierHandlesNotKept (splineGuid, originalHandles).IsEmpty ()) {
        notPutBack = "its Bezier handles differ";
    }
    return "Archicad did not keep the Bezier handles of the spline:" + notKept + " Archicad's API changes only the settings of a placed spline; delete it and create it again with CreateSplines and bezierHandles." +
        (notPutBack.IsEmpty () ? GS::UniString (" The spline was put back as it was, and nothing else of the item was changed.") : " The spline was not put back as it was: " + notPutBack + ".");
}

// Applies the "startArrow"/"endArrow" of SetDetailsOfElements to a Line/PolyLine/Arc/Spline and
// marks them in the mask (lineMask is the same union member of the mask). Returns an error text.
template <typename T>
static GS::Optional<GS::UniString> SetLineArrowsFields (const GS::ObjectState& typeSpecificDetails, T& lineElem, T& lineMask)
{
    bool changed = false;
    GS::Optional<GS::UniString> error = ApplyLineArrows (typeSpecificDetails, GetLineArrows (lineElem), changed);
    if (!error.HasValue () && changed) {
        SetLineArrowsMask (lineMask);
    }
    return error;
}

struct API_RoomUpdateParams {
    bool keepStampPos;
    bool undoTopTrim;
    bool undoBotTrim;
    bool filler_1[5];

    API_RoomUpdateParams() : keepStampPos(true), undoTopTrim(false), undoBotTrim(false)
    {}
};

typedef enum {
    APIInternal_UpdateRoomsID    = 'UPDR',
} API_InternalID;

extern "C" {
    GSErrCode ACAPI_Internal (API_InternalID code, void* par1 = nullptr, void* par2 = nullptr, void* par3 = nullptr);
}

static API_ElemFilterFlags ConvertFilterStringToFlag (const GS::UniString& filter)
{
    if (filter == "IsEditable")
        return APIFilt_IsEditable;
    if (filter == "IsVisibleByLayer")
        return APIFilt_OnVisLayer;
    if (filter == "IsVisibleByRenovation")
        return APIFilt_IsVisibleByRenovation;
    if (filter == "IsVisibleByStructureDisplay")
        return APIFilt_IsInStructureDisplay;
    if (filter == "IsVisibleIn3D")
        return APIFilt_In3D;
    if (filter == "OnActualFloor")
        return APIFilt_OnActFloor;
    if (filter == "OnActualLayout")
        return APIFilt_OnActLayout;
    if (filter == "InMyWorkspace")
        return APIFilt_InMyWorkspace;
    if (filter == "IsIndependent")
        return APIFilt_IsIndependent;
    if (filter == "InCroppedView")
        return APIFilt_InCroppedView;
    if (filter == "HasAccessRight")
        return APIFilt_HasAccessRight;
    if (filter == "IsOverriddenByRenovation")
        return APIFilt_IsOverridden;
    return APIFilt_None;
}

static GS::UniString DrawingNumberingTypeToString (API_NumberingTypeValues numberingType)
{
    switch (numberingType) {
        case APINumbering_ByViewId:   return "ByViewId";
        case APINumbering_CustomNum:  return "CustomNumber";
        default:
        case APINumbering_ByLayout:   return "ByLayout";
    }
}

static API_NumberingTypeValues DrawingNumberingTypeFromString (const GS::UniString& str)
{
    if (str == "ByViewId")
        return APINumbering_ByViewId;
    if (str == "CustomNumber")
        return APINumbering_CustomNum;
    return APINumbering_ByLayout;
}

// Drawing Settings > Pens and Colors: which pen table the drawing uses (API_PenTableUsageModeValues).
static GS::UniString DrawingPenTableUsageModeToString (API_PenTableUsageModeValues mode)
{
    switch (mode) {
        case APIPenTableUsageMode_UseModelPenTable:  return "ModelPenTable";
        case APIPenTableUsageMode_UsePenTableIndex:  return "PenTableIndex";
        default:
        case APIPenTableUsageMode_UseOwnPenTable:    return "OwnPenTable";
    }
}

static bool DrawingPenTableUsageModeFromString (const GS::UniString& str, API_PenTableUsageModeValues& mode)
{
    if (str == "OwnPenTable")   { mode = APIPenTableUsageMode_UseOwnPenTable;   return true; }
    if (str == "ModelPenTable") { mode = APIPenTableUsageMode_UseModelPenTable; return true; }
    if (str == "PenTableIndex") { mode = APIPenTableUsageMode_UsePenTableIndex; return true; }
    return false;
}

// Drawing Settings > Pens and Colors: original colors, black and white or grayscale (API_ColorModeValues).
static GS::UniString DrawingColorModeToString (API_ColorModeValues mode)
{
    switch (mode) {
        case APIColorMode_BlackAndWhite:  return "BlackAndWhite";
        case APIColorMode_GrayScale:      return "Grayscale";
        default:
        case APIColorMode_OriginalColors: return "OriginalColors";
    }
}

static bool DrawingColorModeFromString (const GS::UniString& str, API_ColorModeValues& mode)
{
    if (str == "OriginalColors") { mode = APIColorMode_OriginalColors; return true; }
    if (str == "BlackAndWhite")  { mode = APIColorMode_BlackAndWhite;  return true; }
    if (str == "Grayscale")      { mode = APIColorMode_GrayScale;      return true; }
    return false;
}

// Drawing Settings > Title: preview the title with the drawing or alone (API_TitlePreviewModes).
static GS::UniString DrawingTitlePreviewModeToString (API_TitlePreviewModes mode)
{
    switch (mode) {
        case APITitlePreviewMode_TitleOnly:        return "TitleOnly";
        default:
        case APITitlePreviewMode_DrawingWithTitle: return "DrawingWithTitle";
    }
}

static bool DrawingTitlePreviewModeFromString (const GS::UniString& str, API_TitlePreviewModes& mode)
{
    if (str == "DrawingWithTitle") { mode = APITitlePreviewMode_DrawingWithTitle; return true; }
    if (str == "TitleOnly")        { mode = APITitlePreviewMode_TitleOnly;        return true; }
    return false;
}

static bool DrawingAnchorPointFromString (const GS::UniString& str, API_AnchorID& anchor)
{
    // AnchorIdFromString falls back to its default for an unknown name; MM is its own "Center".
    const API_AnchorID parsed = AnchorIdFromString (str, APIAnc_MM);
    if (parsed == APIAnc_MM && str != "Center")
        return false;
    anchor = parsed;
    return true;
}

// The status ACAPI_Drawing_CheckDrawingStatus reports is the Drawing Manager's Status column:
// 1 is OK (the drawing is up to date with its source), 0 is Modified (the source changed since
// the drawing was last updated). Anything else (-1, e.g. a source that cannot be checked, like
// a missing external file) is reported as Unknown. It is the status Archicad last worked out
// ("quickly", says the header), not a fresh check of the source: a drawing reads 1 after
// UpdateDrawings even when its source was changed since (#4048), and no API function makes
// Archicad check it again (the Drawing Manager's Check Status button has none).
static GS::UniString DrawingStatusToString (Int32 status)
{
    switch (status) {
        case 1:  return "UpToDate";
        case 0:  return "Modified";
        default: return "Unknown";
    }
}

// The Drawing Manager's Source column (API_DrawingLinkTypeID).
static GS::UniString DrawingLinkTypeToString (API_DrawingLinkTypeID linkType)
{
    switch (linkType) {
        case API_DrawingLink_InternalViewID: return "InternalView";
        case API_DrawingLink_ExternalViewID: return "ExternalView";
        case API_DrawingLink_DrawingID:      return "Drawing";
        case API_DrawingLink_DXF_DWGID:      return "DXF_DWG";
        case API_DrawingLink_PDFID:          return "PDF";
        case API_DrawingLink_ImageID:        return "Image";
        case API_DrawingLink_PMKID:          return "PlotMaker";
        case API_DrawingLink_APIID:          return "AddOn";
        case API_DrawingLink_UnknownID:      return "Unknown";
        default:                             return "Other";
    }
}

static GS::UniString DrawingContentTypeToString (API_IDFTypeID idfTypeID)
{
    switch (idfTypeID) {
        case API_IDFTypeDrawing:   return "Drawing";
        case API_IDFTypeImage:     return "Image";
        case API_IDFTypePdf:       return "PDF";
        case API_IDFTypeUndefined:
        default:                   return "Undefined";
    }
}

// Adds the Drawing Manager columns that are not stored in API_DrawingType itself:
// status (ACAPI_Drawing_CheckDrawingStatus), and the source link type, content type, path and
// view path (ACAPI_Drawing_GetDrawingLink). Each is left out when its API call fails.
static void AddDrawingManagerDetails (const API_Guid& drawingGuid, GS::ObjectState& os)
{
    API_Guid guid = drawingGuid;
    Int32 status = 0;
    if (ACAPI_Drawing_CheckDrawingStatus (&guid, &status) == NoError) {
        os.Add ("status", DrawingStatusToString (status));
    }

    API_DrawingLinkInfo linkInfo = {};
    const GSErrCode linkErr = ACAPI_Drawing_GetDrawingLink (&drawingGuid, &linkInfo);
    // linkPath (an IO::Location) and viewPath (a GSPtr) are allocated by the API and owned by
    // the caller - released the same way as in the DevKit's Database_Control example, also
    // when the call fails.
    const GS::OnExit linkInfoGuard ([&linkInfo] () {
        delete linkInfo.linkPath;
        if (linkInfo.viewPath != nullptr) {
            BMKillPtr (&linkInfo.viewPath);
        }
    });
    if (linkErr != NoError) {
        return;
    }

    os.Add ("linkType", DrawingLinkTypeToString (linkInfo.linkTypeID));
    if (linkInfo.linkPath != nullptr) {
        os.Add ("linkPath", linkInfo.linkPath->ToDisplayText ());
    }
    os.Add ("linkContentType", DrawingContentTypeToString (linkInfo.idfTypeID));
    // The path of the source view in the Project Navigator, which Archicad gives for view type links only.
    if (linkInfo.viewPath != nullptr) {
        os.Add ("linkViewPath", GS::UniString (linkInfo.viewPath, CC_UTF8));
    }
    // The navigator item the drawing shows: the same guid as the sourceNavigatorItemId of the
    // drawing's Layout Book item (see FindDrawingOfNavigatorItemInCurrentDatabase), so it can be
    // passed to GetViewSettings - unlike navigatorItemId, which is the drawing's own link item.
    if (linkInfo.linkGuid != APINULLGuid) {
        os.Add ("sourceNavigatorItemId", CreateGuidObjectState (linkInfo.linkGuid));
    }
}

static GS::UniString StructureTypeToString (API_ModelElemStructureType structureType)
{
    switch (structureType) {
        case API_BasicStructure:
            return "Basic";
        case API_CompositeStructure:
            return "Composite";
        case API_ProfileStructure:
            return "Profile";
        default:
            return "Basic";
    }
}

// The API filter flags of the filters of a listing (#/ElementFilter). IncludeSubElemObjects is no API flag:
// without it the objects that belong to another element (zone stamps, the parts of stairs, railings and
// curtain walls) are left out by Archicad's own IsIndependent filter. Reading every object to see whether it
// has an owner gives the same list, but takes milliseconds per object, which on a large project blocked
// Archicad for minutes (#1839). canListObjects: only a listing of Objects or of every type can contain them.
static API_ElemFilterFlags GetListingFilterFlags (const GS::ObjectState& parameters, bool canListObjects)
{
    API_ElemFilterFlags filterFlags = APIFilt_None;
    bool includeSubElemObjects = false;
    GS::Array<GS::UniString> filters;
    parameters.Get ("filters", filters);
    for (const GS::UniString& filter : filters) {
        if (filter == "IncludeSubElemObjects") {
            includeSubElemObjects = true;
        } else {
            filterFlags |= ConvertFilterStringToFlag (filter);
        }
    }
    if (canListObjects && !includeSubElemObjects) {
        filterFlags |= APIFilt_IsIndependent;
    }
    return filterFlags;
}

// The owners of elemType of the section elements of the current database. A section, elevation or
// interior elevation database holds no model elements, only the section elements drawn from them, so
// listing a model element type there finds nothing, while a listing of every type (GetAllElements)
// reports the owner of each section element (#2948). This gives the listings of one type the same
// owners. Empty in a database without section elements (the floor plan, a layout, a worksheet).
static GS::Array<API_Guid> GetOwnersOfSectionElementsOfType (API_ElemTypeID elemType, API_ElemFilterFlags filterFlags)
{
    GS::Array<API_Guid> owners;
    if (elemType == API_ZombieElemID || elemType == API_SectElemID) {
        return owners;
    }

    GS::Array<API_Guid> sectionElements;
    if (ACAPI_Element_GetElemList (API_SectElemID, &sectionElements, filterFlags) != NoError) {
        return owners;
    }

    GS::HashSet<API_Guid> ownerSet;
    for (const API_Guid& sectionElementGuid : sectionElements) {
        API_Element element = {};
        element.header.guid = sectionElementGuid;
        if (ACAPI_Element_Get (&element) != NoError) {
            continue;
        }
#ifdef ServerMainVers_2600
        const API_ElemTypeID ownerType = GetElemTypeId (element.sectElem.parentType);
#else
        const API_ElemTypeID ownerType = element.sectElem.parentID;
#endif
        const API_Guid ownerGuid = element.sectElem.parentGuid;
        if (ownerType != elemType || ownerGuid == APINULLGuid || ownerSet.Contains (ownerGuid)) {
            continue;
        }
        ownerSet.Add (ownerGuid);
        owners.Push (ownerGuid);
    }
    return owners;
}

// With cancelled, the listing shows the progress ring (CommandProgress) and stops when the user stops it, with
// *cancelled set; a call after a stopped one lists nothing and returns APIERR_CANCEL.
template <typename ListProxyType>
static GSErrCode GetElementsFromCurrentDatabase (const GS::ObjectState& parameters, ListProxyType& elementsListProxy, bool* cancelled = nullptr)
{
    if (cancelled != nullptr && *cancelled) {
        return APIERR_CANCEL;
    }

    API_ElemTypeID elemType = API_ZombieElemID;
    GS::UniString elementTypeStr;
    if (parameters.Get ("elementType", elementTypeStr)) {
        elemType = GetElementTypeFromNonLocalizedName (elementTypeStr);
    }

    const API_ElemFilterFlags filterFlags = GetListingFilterFlags (parameters, elemType == API_ObjectID || elemType == API_ZombieElemID);

    GS::Array<API_Guid> elemList;
    GSErrCode err = ACAPI_Element_GetElemList (elemType, &elemList, filterFlags);
    if (err != NoError) {
        return err;
    }

    GS::HashSet<API_Guid> listedGuids;
    CommandProgress progress ("Listing elements", elemList.GetSize (), cancelled != nullptr);
    UInt32 done = 0;
    for (const API_Guid& elemGuid : elemList) {
        if (!progress.Step (done++)) {
            *cancelled = true;
            return NoError;
        }
        const API_Guid parentGuid = GetParentElemOfSectElem (elemGuid);
        // Archicad can list the circles among the arcs as well (GetElemTypeIdOfElement): they are Circles.
        if (elemType == API_ArcID) {
            API_Element arc = {};
            arc.header.guid = elemGuid;
            if (ACAPI_Element_Get (&arc) == NoError && GetElemTypeIdOfElement (arc) == API_CircleID) {
                continue;
            }
        }
        if (!listedGuids.Contains (parentGuid)) {
            listedGuids.Add (parentGuid);
        }
        elementsListProxy (CreateElementIdObjectState (parentGuid));
    }

    // In a section or elevation database the elements of the type are found through their section elements.
    for (const API_Guid& ownerGuid : GetOwnersOfSectionElementsOfType (elemType, filterFlags)) {
        if (listedGuids.Contains (ownerGuid)) {
            continue;
        }
        listedGuids.Add (ownerGuid);
        elementsListProxy (CreateElementIdObjectState (ownerGuid));
    }
    return NoError;
}

// The property criteria (#/PropertyCriterion) of GetElementsByCriteria, and of the listing GetModelSummary,
// GetPropertyValueSummary and GetElementTable share: an element matches when it passes all of them.
enum class PropertyCriterionOperator {
    Equals, NotEquals, Contains,
    GreaterThan, LessThan, GreaterOrEqual, LessOrEqual,
    HasValue, IsUserUndefined, IsNotAvailable, IsDefault, HasCustomValue
};

struct ResolvedPropertyCriterion {
    API_Guid propertyGuid = APINULLGuid;
    PropertyCriterionOperator op = PropertyCriterionOperator::Equals;
    GS::UniString expectedValueLower;
    double numericValue = 0.0;
    bool compareNumbers = false;
};

struct PropertyCriteria {
    GS::Array<ResolvedPropertyCriterion> criteria;
    GS::Array<API_Guid> propertyGuids;

    GS::Optional<GS::UniString> Read (const GS::ObjectState& parameters);
    bool Matches (const API_Guid& elemGuid) const;
};

// The listing GetModelSummary, GetPropertyValueSummary and GetElementTable share: the given "elements", or else the
// elements of the current database, or of the given "databases", as GetAllElements lists them with the "filters";
// of those, the ones that match the "filter" (#/ElementTypeFloorLayerFilter) and every "propertyCriteria"
// (#/PropertyCriterion). perElement is called once per element (an element listed in several databases once) while
// its database is the current one. Returns an error response when the input is wrong or the listing could not be
// made; databaseResults gets one execution result per given database.
static GS::Optional<GS::ObjectState> ForEachListedElement (const GS::ObjectState& parameters,
    const std::function<void (const API_Guid&)>& perElement, GS::Array<GS::ObjectState>& databaseResults)
{
    ElementTypeFloorLayerFilter elementFilter;
    const GS::ObjectState* filter = parameters.Get ("filter");
    if (filter != nullptr) {
        const auto filterError = elementFilter.Read (*filter);
        if (filterError.HasValue ()) {
            return CreateErrorResponse (APIERR_BADPARS, "filter: " + filterError.Get ());
        }
    }
    PropertyCriteria propertyCriteria;
    const auto criteriaError = propertyCriteria.Read (parameters);
    if (criteriaError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, criteriaError.Get ());
    }

    GS::HashSet<API_Guid> visited;
    const auto visit = [&] (const API_Guid& elemGuid) {
        if (elemGuid == APINULLGuid || visited.Contains (elemGuid)) {
            return;
        }
        visited.Add (elemGuid);
        if (filter != nullptr) {
            API_Elem_Head header = {};
            header.guid = elemGuid;
            if (ACAPI_Element_GetHeader (&header) != NoError || !elementFilter.Matches (header)) {
                return;
            }
        }
        if (propertyCriteria.Matches (elemGuid)) {
            perElement (elemGuid);
        }
    };

    GS::Array<GS::ObjectState> elements;
    if (parameters.Get ("elements", elements)) {
        for (const GS::ObjectState& element : elements) {
            visit (GetGuidFromElementsArrayItem (element));
        }
        return GS::NoValue;
    }

    // Only the filters of the input reach the listing: it would read an elementType too.
    GS::ObjectState listingParameters;
    GS::Array<GS::UniString> filters;
    if (parameters.Get ("filters", filters)) {
        listingParameters.Add ("filters", filters);
    }
    const auto listCurrentDatabase = [&] () -> GSErrCode {
        auto addElement = [&] (const GS::ObjectState& elementId) {
            visit (GetGuidFromElementsArrayItem (elementId));
        };
        return GetElementsFromCurrentDatabase (listingParameters, addElement);
    };

    GS::Array<GS::ObjectState> databases;
    if (!parameters.Get ("databases", databases) || databases.IsEmpty ()) {
        const GSErrCode err = listCurrentDatabase ();
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to list the elements of the current database.");
        }
        return GS::NoValue;
    }

    const GS::Array<API_Guid> databaseIds = databases.Transform<API_Guid> (GetGuidFromDatabaseArrayItem);
    const GSErrCode err = ExecuteActionForEachDatabase (databaseIds, listCurrentDatabase,
        [&] () { databaseResults.Push (CreateSuccessfulExecutionResult ()); },
        [&] (GSErrCode actionErr, const GS::UniString& errMsg) { databaseResults.Push (CreateFailedExecutionResult (actionErr, errMsg)); });
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrieve the starting database or to switch back to it after execution.");
    }
    return GS::NoValue;
}

// Adds "executionResultForDatabases" to the response of a command that was given databases.
static void AddDatabaseResults (GS::ObjectState& response, const GS::Array<GS::ObjectState>& databaseResults)
{
    if (databaseResults.IsEmpty ()) {
        return;
    }
    const auto& executionResultForDatabases = response.AddList<GS::ObjectState> ("executionResultForDatabases");
    for (const GS::ObjectState& result : databaseResults) {
        executionResultForDatabases (result);
    }
}

// The values one property has across the listed elements, as Archicad displays them: GetPropertyValueSummary, and
// GetModelSummary's groupByProperties. A value is counted per element; one that is not available for an element (the
// property does not apply to it) or empty is counted apart.
struct PropertyValueCount {
    Int32               count = 0;
    GS::Array<API_Guid> samples;
};

struct PropertyValueTally {
    API_Guid                                   propertyGuid = APINULLGuid;
    Int32                                      elementCount = 0;
    Int32                                      notAvailableCount = 0;
    PropertyValueCount                         blank;
    std::map<std::string, PropertyValueCount>  values;

    void Add (const API_Guid& elemGuid, const API_Property* property, UInt32 samplesPerValue)
    {
        ++elementCount;
        if (property == nullptr || property->status == API_Property_NotAvailable || property->status == API_Property_NotEvaluated) {
            ++notAvailableCount;
            return;
        }
        GS::UniString valueText;
        PropertyValueCount* valueCount = &blank;
        if (GetPropertyValueString (*property, valueText) == NoError && !valueText.IsEmpty ()) {
            const auto key = valueText.ToCStr (CC_UTF8);
            valueCount = &values[std::string (key.Get ())];
        }
        ++valueCount->count;
        if (valueCount->samples.GetSize () < samplesPerValue) {
            valueCount->samples.Push (elemGuid);
        }
    }
};

// Reads the given properties of one element into their tallies (in the order of propertyGuids).
static void AddPropertyValuesToTallies (const API_Guid& elemGuid, const GS::Array<API_Guid>& propertyGuids,
    UInt32 samplesPerValue, std::vector<PropertyValueTally>& tallies)
{
    GS::Array<API_Property> properties;
    if (ACAPI_Element_GetPropertyValuesByGuid (elemGuid, propertyGuids, properties) != NoError) {
        properties.Clear ();
    }
    for (PropertyValueTally& tally : tallies) {
        const API_Property* found = nullptr;
        for (const API_Property& property : properties) {
            if (property.definition.guid == tally.propertyGuid) {
                found = &property;
                break;
            }
        }
        tally.Add (elemGuid, found, samplesPerValue);
    }
}

static void AddSampleElements (GS::ObjectState& os, const GS::Array<API_Guid>& samples)
{
    if (samples.IsEmpty ()) {
        return;
    }
    const auto& sampleElements = os.AddList<GS::ObjectState> ("sampleElements");
    for (const API_Guid& sample : samples) {
        sampleElements (CreateElementIdObjectState (sample));
    }
}

// The #/PropertyValueSummary of a tally: its values the most frequent first (those counted at least minCount times,
// at most maxValues of them).
static GS::ObjectState CreatePropertyValueSummary (const PropertyValueTally& tally, Int32 minCount, UInt32 maxValues)
{
    GS::ObjectState summary;
    summary.Add ("propertyId", CreateGuidObjectState (tally.propertyGuid));
    summary.Add ("elementCount", tally.elementCount);
    summary.Add ("notAvailableCount", tally.notAvailableCount);
    GS::ObjectState blank ("count", tally.blank.count);
    AddSampleElements (blank, tally.blank.samples);
    summary.Add ("blank", blank);
    summary.Add ("distinctValueCount", static_cast<Int32> (tally.values.size ()));

    std::vector<std::pair<const std::string*, const PropertyValueCount*>> sorted;
    for (const auto& value : tally.values) {
        if (value.second.count >= minCount) {
            sorted.emplace_back (&value.first, &value.second);
        }
    }
    std::stable_sort (sorted.begin (), sorted.end (), [] (const auto& a, const auto& b) {
        return a.second->count > b.second->count;
    });
    const auto& values = summary.AddList<GS::ObjectState> ("values");
    for (UIndex i = 0; i < sorted.size () && i < maxValues; ++i) {
        GS::ObjectState value ("value", GS::UniString (sorted[i].first->c_str (), CC_UTF8), "count", sorted[i].second->count);
        AddSampleElements (value, sorted[i].second->samples);
        values (value);
    }
    summary.Add ("valuesTruncated", sorted.size () > maxValues);
    return summary;
}

// The property guids of the "properties" input; an item whose property does not exist gets its error instead.
static GS::Array<API_Guid> GetExistingPropertyGuids (const GS::Array<GS::ObjectState>& properties, GS::Array<GS::Optional<GS::ObjectState>>& errors)
{
    GS::Array<API_Guid> propertyGuids;
    for (const GS::ObjectState& property : properties) {
        const GS::ObjectState* propertyId = property.Get ("propertyId");
        const API_Guid propertyGuid = propertyId != nullptr ? GetGuidFromObjectState (*propertyId) : APINULLGuid;
        API_PropertyDefinition definition = {};
        definition.guid = propertyGuid;
        if (ACAPI_Property_GetPropertyDefinition (definition) != NoError) {
            errors.Push (CreateErrorResponse (APIERR_BADPROPERTY, "The property does not exist."));
            continue;
        }
        errors.Push (GS::NoValue);
        propertyGuids.Push (propertyGuid);
    }
    return propertyGuids;
}

// GetModelSummary: the counts of the elements GetElementsFromCurrentDatabase lists, by type, story, layer, renovation
// status and, when asked, classification. Standard containers keep the iteration the same in every Archicad version.
struct ModelSummaryClassification {
    API_Guid systemGuid = APINULLGuid;
    API_Guid itemGuid = APINULLGuid;
    Int32    count = 0;
};

struct ModelSummary {
    Int32                                                  elementCount = 0;
    std::map<std::string, Int32>                           byType;
    std::map<short, Int32>                                 byStory;
    std::vector<std::pair<API_AttributeIndex, Int32>>      byLayer;
    std::map<int, Int32>                                   byRenovationStatus;
    std::map<std::string, ModelSummaryClassification>      byClassification;
    Int32                                                  unclassifiedCount = 0;
    GS::HashSet<API_Guid>                                  countedElements;
};

// Counts one listed element. An element listed twice (in two of the given databases) is counted once.
static void AddToModelSummary (const API_Guid& elemGuid, bool includeClassifications, ModelSummary& summary)
{
    if (summary.countedElements.Contains (elemGuid)) {
        return;
    }
    API_Elem_Head header = {};
    header.guid = elemGuid;
    if (ACAPI_Element_GetHeader (&header) != NoError) {
        return;
    }
    summary.countedElements.Add (elemGuid);
    ++summary.elementCount;

    const auto typeName = GetElementTypeNonLocalizedName (GetElemTypeId (header)).ToCStr (CC_UTF8);
    ++summary.byType[std::string (typeName.Get ())];
    ++summary.byStory[header.floorInd];
    ++summary.byRenovationStatus[static_cast<int> (header.renovationStatus)];

    bool layerFound = false;
    for (auto& layerCount : summary.byLayer) {
        if (layerCount.first == header.layer) {
            ++layerCount.second;
            layerFound = true;
            break;
        }
    }
    if (!layerFound) {
        summary.byLayer.emplace_back (header.layer, 1);
    }

    if (!includeClassifications) {
        return;
    }
    GS::Array<GS::Pair<API_Guid, API_Guid>> classifications;
    if (ACAPI_Element_GetClassificationItems (elemGuid, classifications) != NoError || classifications.IsEmpty ()) {
        ++summary.unclassifiedCount;
        return;
    }
    for (const GS::Pair<API_Guid, API_Guid>& classification : classifications) {
        const GS::UniString keyText = APIGuidToString (classification.first) + "/" + APIGuidToString (classification.second);
        const auto key = keyText.ToCStr (CC_UTF8);
        ModelSummaryClassification& entry = summary.byClassification[std::string (key.Get ())];
        entry.systemGuid = classification.first;
        entry.itemGuid = classification.second;
        ++entry.count;
    }
}

template <typename CountType>
static void SortByCountDescending (std::vector<CountType>& items)
{
    std::stable_sort (items.begin (), items.end (), [] (const CountType& a, const CountType& b) {
        return a.second > b.second;
    });
}

static GS::ObjectState CreateModelSummaryResponse (const ModelSummary& summary, bool includeClassifications)
{
    GS::ObjectState response;
    response.Add ("elementCount", summary.elementCount);

    std::vector<std::pair<std::string, Int32>> types (summary.byType.begin (), summary.byType.end ());
    SortByCountDescending (types);
    const auto& byType = response.AddList<GS::ObjectState> ("byType");
    for (const auto& type : types) {
        byType (GS::ObjectState ("elementType", GS::UniString (type.first.c_str (), CC_UTF8), "count", type.second));
    }

    const std::map<short, GS::UniString> storyNames = GetStoryNames ();
    const auto& byStory = response.AddList<GS::ObjectState> ("byStory");
    for (const auto& story : summary.byStory) {
        GS::ObjectState storyCount ("floorIndex", static_cast<Int32> (story.first), "count", story.second);
        const auto storyName = storyNames.find (story.first);
        if (storyName != storyNames.end ()) {
            storyCount.Add ("storyName", storyName->second);
        }
        byStory (storyCount);
    }

    std::vector<std::pair<API_AttributeIndex, Int32>> layers = summary.byLayer;
    SortByCountDescending (layers);
    const auto& byLayer = response.AddList<GS::ObjectState> ("byLayer");
    for (const auto& layer : layers) {
        GS::ObjectState layerCount;
        layerCount.Add ("attributeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LayerID, layer.first)));
        API_Attribute layerAttribute = {};
        layerAttribute.header.typeID = API_LayerID;
        layerAttribute.header.index = layer.first;
        GS::UniString layerName;
        layerAttribute.header.uniStringNamePtr = &layerName;
        if (ACAPI_Attribute_Get (&layerAttribute) == NoError) {
            layerCount.Add ("name", layerName);
        }
        layerCount.Add ("count", layer.second);
        byLayer (layerCount);
    }

    const auto& byRenovationStatus = response.AddList<GS::ObjectState> ("byRenovationStatus");
    for (const auto& status : summary.byRenovationStatus) {
        byRenovationStatus (GS::ObjectState ("renovationStatus", RenovationStatusToString (static_cast<API_RenovationStatusType> (status.first)), "count", status.second));
    }

    if (includeClassifications) {
        std::vector<ModelSummaryClassification> classifications;
        for (const auto& entry : summary.byClassification) {
            classifications.push_back (entry.second);
        }
        std::stable_sort (classifications.begin (), classifications.end (), [] (const ModelSummaryClassification& a, const ModelSummaryClassification& b) {
            return a.count > b.count;
        });
        const auto& byClassification = response.AddList<GS::ObjectState> ("byClassification");
        for (const ModelSummaryClassification& classification : classifications) {
            GS::ObjectState classificationId;
            classificationId.Add ("classificationSystemId", CreateGuidObjectState (classification.systemGuid));
            classificationId.Add ("classificationItemId", CreateGuidObjectState (classification.itemGuid));
            byClassification (GS::ObjectState ("classificationId", classificationId, "count", classification.count));
        }
        response.Add ("unclassifiedCount", summary.unclassifiedCount);
    }
    return response;
}

GetModelSummaryCommand::GetModelSummaryCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetModelSummaryCommand::GetName () const
{
    return "GetModelSummary";
}

GS::Optional<GS::UniString> GetModelSummaryCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "filters": {
                "type": "array",
                "description": "Count only the elements that pass every filter, as GetAllElements lists them. Objects that belong to another element (zone stamps, the parts of stairs and railings) are left out unless IncludeSubElemObjects is given.",
                "items": {
                    "$ref": "#/ElementFilter"
                },
                "minItems": 1
            },
            "databases": {
                "$ref": "#/Databases",
                "description": "The databases to count, together. Default: the current database (the floor plan when it is in front; in a section or elevation the model elements it shows and its own 2D elements). An element in several of them is counted once."
            },
            "filter": {
                "$ref": "#/ElementTypeFloorLayerFilter",
                "description": "Count only the elements of these types, home stories and layers."
            },
            "propertyCriteria": {
                "type": "array",
                "description": "Count only the elements that match all of these conditions on property values (as GetElementsByCriteria takes them).",
                "items": {
                    "$ref": "#/PropertyCriterion"
                },
                "minItems": 1
            },
            "includeClassifications": {
                "type": "boolean",
                "description": "Also count the elements per classification item (byClassification) and those with none (unclassifiedCount). Reads each element's classifications, so it takes longer on a large model. Default: false."
            },
            "groupByProperties": {
                "type": "array",
                "description": "Also count the elements per value of these properties, at most 10 (byProperty): the 50 most frequent values of each, the empty values and the elements the property is not available for. Reads each element's values, so it takes longer on a large model. GetPropertyValueSummary gives more values and sample elements.",
                "items": {
                    "$ref": "#/PropertyIdArrayItem"
                },
                "minItems": 1,
                "maxItems": 10
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetModelSummaryCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementCount": {
                "type": "integer",
                "description": "The number of elements counted."
            },
            "byType": {
                "type": "array",
                "description": "The number of elements of each type, the most frequent first.",
                "items": {
                    "$ref": "#/ModelElementTypeCount"
                }
            },
            "byStory": {
                "type": "array",
                "description": "The number of elements per home story, by floor index from the lowest.",
                "items": {
                    "$ref": "#/ModelStoryCount"
                }
            },
            "byLayer": {
                "type": "array",
                "description": "The number of elements on each layer, the most used first.",
                "items": {
                    "$ref": "#/ModelLayerCount"
                }
            },
            "byRenovationStatus": {
                "type": "array",
                "description": "The number of elements per renovation status.",
                "items": {
                    "$ref": "#/ModelRenovationStatusCount"
                }
            },
            "byClassification": {
                "type": "array",
                "description": "Only with includeClassifications: the number of elements classified as each item, the most used first. An element classified in several systems counts once in each.",
                "items": {
                    "$ref": "#/ModelClassificationCount"
                }
            },
            "unclassifiedCount": {
                "type": "integer",
                "description": "Only with includeClassifications: the number of elements classified in no system."
            },
            "byProperty": {
                "type": "array",
                "description": "Only with groupByProperties: the counts per value of each given property, in the order given, or an error when the property does not exist.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/PropertyValueSummary"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            },
            "executionResultForDatabases": {
                "type": "array",
                "description": "Only with databases: whether each database could be counted, in the order given.",
                "items": {
                    "$ref": "#/ExecutionResult"
                }
            }
        },
        "additionalProperties": false,
        "required": ["elementCount", "byType", "byStory", "byLayer", "byRenovationStatus"]
    })";
}

GS::ObjectState GetModelSummaryCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    bool includeClassifications = false;
    parameters.Get ("includeClassifications", includeClassifications);

    GS::Array<GS::ObjectState> groupByProperties;
    const bool groupByProperty = parameters.Get ("groupByProperties", groupByProperties);
    GS::Array<GS::Optional<GS::ObjectState>> propertyErrors;
    const GS::Array<API_Guid> propertyGuids = GetExistingPropertyGuids (groupByProperties, propertyErrors);
    std::vector<PropertyValueTally> tallies (propertyGuids.GetSize ());
    for (UIndex i = 0; i < propertyGuids.GetSize (); ++i) {
        tallies[i].propertyGuid = propertyGuids[i];
    }

    ModelSummary summary;
    GS::Array<GS::ObjectState> databaseResults;
    const GS::Optional<GS::ObjectState> error = ForEachListedElement (parameters, [&] (const API_Guid& elemGuid) {
        const Int32 countBefore = summary.elementCount;
        AddToModelSummary (elemGuid, includeClassifications, summary);
        if (!tallies.empty () && summary.elementCount > countBefore) {
            AddPropertyValuesToTallies (elemGuid, propertyGuids, 0, tallies);
        }
    }, databaseResults);
    if (error.HasValue ()) {
        return error.Get ();
    }
    GS::ObjectState response = CreateModelSummaryResponse (summary, includeClassifications);
    if (groupByProperty) {
        const auto& byProperty = response.AddList<GS::ObjectState> ("byProperty");
        UIndex tallyIndex = 0;
        for (const GS::Optional<GS::ObjectState>& propertyError : propertyErrors) {
            if (propertyError.HasValue ()) {
                byProperty (propertyError.Get ());
            } else {
                byProperty (CreatePropertyValueSummary (tallies[tallyIndex++], 1, 50));
            }
        }
    }
    AddDatabaseResults (response, databaseResults);
    return response;
}

GetPropertyValueSummaryCommand::GetPropertyValueSummaryCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetPropertyValueSummaryCommand::GetName () const
{
    return "GetPropertyValueSummary";
}

GS::Optional<GS::UniString> GetPropertyValueSummaryCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "properties": {
                "type": "array",
                "description": "The properties to summarize, at most 20.",
                "items": {
                    "$ref": "#/PropertyIdArrayItem"
                },
                "minItems": 1,
                "maxItems": 20
            },
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements to read, for example the selection. Without it the elements of the current database, or of the given databases, are read as GetAllElements lists them, with the filters."
            },
            "filters": {
                "type": "array",
                "description": "Without elements: read only the elements that pass every filter, as GetAllElements lists them.",
                "items": {
                    "$ref": "#/ElementFilter"
                },
                "minItems": 1
            },
            "databases": {
                "$ref": "#/Databases",
                "description": "Without elements: the databases to read, together. Default: the current database. An element in several of them is read once."
            },
            "filter": {
                "$ref": "#/ElementTypeFloorLayerFilter",
                "description": "Read only the elements of these types, home stories and layers. It narrows the given elements too."
            },
            "propertyCriteria": {
                "type": "array",
                "description": "Read only the elements that match all of these conditions on property values (as GetElementsByCriteria takes them). It narrows the given elements too.",
                "items": {
                    "$ref": "#/PropertyCriterion"
                },
                "minItems": 1
            },
            "minCount": {
                "type": "integer",
                "description": "List only the values that at least this many elements have: 2 lists only the repeated values, such as duplicate Element IDs. Default: 1.",
                "minimum": 1
            },
            "maxValues": {
                "type": "integer",
                "description": "List at most this many values per property, the most frequent first (valuesTruncated tells when there were more). Default: 50.",
                "minimum": 1,
                "maximum": 1000
            },
            "samplesPerValue": {
                "type": "integer",
                "description": "The number of elements named for each value and for the blanks, so that a few of them can be shown or selected. Default: 3.",
                "minimum": 0,
                "maximum": 20
            }
        },
        "additionalProperties": false,
        "required": [
            "properties"
        ]
    })";
}

GS::Optional<GS::UniString> GetPropertyValueSummaryCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyValueSummaries": {
                "type": "array",
                "description": "One summary per given property, in the order given, or an error when the property does not exist.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/PropertyValueSummary"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            },
            "executionResultForDatabases": {
                "type": "array",
                "description": "Only with databases: whether each database could be read, in the order given.",
                "items": {
                    "$ref": "#/ExecutionResult"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "propertyValueSummaries"
        ]
    })";
}

GS::ObjectState GetPropertyValueSummaryCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> properties;
    parameters.Get ("properties", properties);
    Int32 minCount = 1;
    parameters.Get ("minCount", minCount);
    Int32 maxValues = 50;
    parameters.Get ("maxValues", maxValues);
    Int32 samplesPerValue = 3;
    parameters.Get ("samplesPerValue", samplesPerValue);

    GS::Array<GS::Optional<GS::ObjectState>> propertyErrors;
    const GS::Array<API_Guid> propertyGuids = GetExistingPropertyGuids (properties, propertyErrors);
    std::vector<PropertyValueTally> tallies (propertyGuids.GetSize ());
    for (UIndex i = 0; i < propertyGuids.GetSize (); ++i) {
        tallies[i].propertyGuid = propertyGuids[i];
    }

    GS::Array<GS::ObjectState> databaseResults;
    if (!tallies.empty ()) {
        const GS::Optional<GS::ObjectState> error = ForEachListedElement (parameters, [&] (const API_Guid& elemGuid) {
            AddPropertyValuesToTallies (elemGuid, propertyGuids, static_cast<UInt32> (samplesPerValue), tallies);
        }, databaseResults);
        if (error.HasValue ()) {
            return error.Get ();
        }
    }

    GS::ObjectState response;
    const auto& summaries = response.AddList<GS::ObjectState> ("propertyValueSummaries");
    UIndex tallyIndex = 0;
    for (const GS::Optional<GS::ObjectState>& propertyError : propertyErrors) {
        if (propertyError.HasValue ()) {
            summaries (propertyError.Get ());
        } else {
            summaries (CreatePropertyValueSummary (tallies[tallyIndex++], minCount, static_cast<UInt32> (maxValues)));
        }
    }
    AddDatabaseResults (response, databaseResults);
    return response;
}

// GetElementTable: chosen columns of the listed elements as rows of strings, a page at a time.
enum class ElementTableField {
    ElementID,
    ElementType,
    Layer,
    Story,
    RenovationStatus,
    Property
};

struct ElementTableColumn {
    ElementTableField field = ElementTableField::Property;
    API_Guid          propertyGuid = APINULLGuid;
};

static const std::vector<std::pair<const char*, ElementTableField>>& ElementTableFieldNames ()
{
    static const std::vector<std::pair<const char*, ElementTableField>> names = {
        { "ElementID", ElementTableField::ElementID },
        { "ElementType", ElementTableField::ElementType },
        { "Layer", ElementTableField::Layer },
        { "Story", ElementTableField::Story },
        { "RenovationStatus", ElementTableField::RenovationStatus }
    };
    return names;
}

// The row of one element: its guid, then one string per column ("" when it has no value or the property is not
// available for it).
static GS::Array<GS::UniString> CreateElementTableRow (const API_Guid& elemGuid, const std::vector<ElementTableColumn>& columns,
    const GS::Array<API_Guid>& propertyGuids, const std::map<short, GS::UniString>& storyNames,
    std::map<Int32, GS::UniString>& layerNames)
{
    GS::Array<GS::UniString> row;
    row.Push (APIGuidToString (elemGuid));

    API_Elem_Head header = {};
    header.guid = elemGuid;
    const bool hasHeader = ACAPI_Element_GetHeader (&header) == NoError;

    GS::Array<API_Property> properties;
    if (hasHeader && !propertyGuids.IsEmpty () && ACAPI_Element_GetPropertyValuesByGuid (elemGuid, propertyGuids, properties) != NoError) {
        properties.Clear ();
    }

    for (const ElementTableColumn& column : columns) {
        GS::UniString value;
        if (!hasHeader) {
            row.Push (value);
            continue;
        }
        switch (column.field) {
            case ElementTableField::ElementID:
                GetElementId (elemGuid, value);
                break;
            case ElementTableField::ElementType:
                value = GetElementTypeNonLocalizedName (header, GetElemTypeId (header));
                break;
            case ElementTableField::Layer: {
                const Int32 layerKey = GetAttributeIndex (header.layer);
                const auto cached = layerNames.find (layerKey);
                if (cached != layerNames.end ()) {
                    value = cached->second;
                    break;
                }
                API_Attribute layerAttribute = {};
                layerAttribute.header.typeID = API_LayerID;
                layerAttribute.header.index = header.layer;
                layerAttribute.header.uniStringNamePtr = &value;
                if (ACAPI_Attribute_Get (&layerAttribute) != NoError) {
                    value.Clear ();
                }
                layerNames[layerKey] = value;
                break;
            }
            case ElementTableField::Story: {
                const auto storyName = storyNames.find (header.floorInd);
                value = storyName != storyNames.end () && !storyName->second.IsEmpty () ? storyName->second : GS::ValueToUniString (static_cast<Int32> (header.floorInd));
                break;
            }
            case ElementTableField::RenovationStatus:
                value = RenovationStatusToString (header.renovationStatus);
                break;
            case ElementTableField::Property:
                for (const API_Property& property : properties) {
                    if (property.definition.guid == column.propertyGuid) {
                        if (property.status != API_Property_NotAvailable && property.status != API_Property_NotEvaluated &&
                            GetPropertyValueString (property, value) != NoError) {
                            value.Clear ();
                        }
                        break;
                    }
                }
                break;
        }
        row.Push (value);
    }
    return row;
}

GetElementTableCommand::GetElementTableCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetElementTableCommand::GetName () const
{
    return "GetElementTable";
}

GS::Optional<GS::UniString> GetElementTableCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "columns": {
                "type": "array",
                "description": "The columns of the table after the element's guid, in this order, at most 50: a field of every element, or a property.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/ElementTableFieldColumn"
                        },
                        {
                            "$ref": "#/PropertyIdArrayItem",
                            "description": "A property, its value as Archicad displays it (GetPropertyIds finds the id)."
                        }
                    ]
                },
                "minItems": 1,
                "maxItems": 50
            },
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements to list, for example the selection, in this order. Without it the elements of the current database, or of the given databases, are listed as GetAllElements lists them, with the filters, again for every page, which costs about as much as GetAllElements: for a large project list them once with GetAllElements and pass them here in chunks of about 2000."
            },
            "filters": {
                "type": "array",
                "description": "Without elements: list only the elements that pass every filter, as GetAllElements lists them.",
                "items": {
                    "$ref": "#/ElementFilter"
                },
                "minItems": 1
            },
            "databases": {
                "$ref": "#/Databases",
                "description": "Without elements: the databases to list, together. Default: the current database. An element in several of them is listed once."
            },
            "filter": {
                "$ref": "#/ElementTypeFloorLayerFilter",
                "description": "List only the elements of these types, home stories and layers. It narrows the given elements too."
            },
            "propertyCriteria": {
                "type": "array",
                "description": "List only the elements that match all of these conditions on property values (as GetElementsByCriteria takes them). It narrows the given elements too.",
                "items": {
                    "$ref": "#/PropertyCriterion"
                },
                "minItems": 1
            },
            "offset": {
                "type": "integer",
                "description": "Skip this many rows: the nextOffset of the previous page. Default: 0. Without elements a page costs the same whatever the offset, as every element is listed and counted again.",
                "minimum": 0
            },
            "limit": {
                "type": "integer",
                "description": "Return at most this many rows. Default: 500.",
                "minimum": 1,
                "maximum": 5000
            }
        },
        "additionalProperties": false,
        "required": [
            "columns"
        ]
    })";
}

GS::Optional<GS::UniString> GetElementTableCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "columns": {
                "type": "array",
                "description": "The header of the table: guid, then the field name or the property's name of each given column.",
                "items": {
                    "type": "string"
                }
            },
            "rows": {
                "type": "array",
                "description": "One row per element of this page: its guid, then the value of each column as a string, in the order of columns. A value is empty when the element has none or the property is not available for it.",
                "items": {
                    "type": "array",
                    "items": {
                        "type": "string"
                    }
                }
            },
            "totalRowCount": {
                "type": "integer",
                "description": "The number of listed elements, on every page."
            },
            "nextOffset": {
                "type": "integer",
                "description": "Only when more rows follow: the offset of the next page."
            },
            "executionResultForDatabases": {
                "type": "array",
                "description": "Only with databases: whether each database could be read, in the order given.",
                "items": {
                    "$ref": "#/ExecutionResult"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "columns",
            "rows",
            "totalRowCount"
        ]
    })";
}

GS::ObjectState GetElementTableCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> columnInputs;
    parameters.Get ("columns", columnInputs);
    Int32 offset = 0;
    parameters.Get ("offset", offset);
    Int32 limit = 500;
    parameters.Get ("limit", limit);

    std::vector<ElementTableColumn> columns;
    GS::Array<GS::UniString> header;
    header.Push ("guid");
    GS::Array<API_Guid> propertyGuids;
    for (UIndex i = 0; i < columnInputs.GetSize (); ++i) {
        ElementTableColumn column;
        GS::UniString fieldName;
        if (columnInputs[i].Get ("field", fieldName)) {
            bool known = false;
            for (const auto& name : ElementTableFieldNames ()) {
                if (fieldName == name.first) {
                    column.field = name.second;
                    known = true;
                    break;
                }
            }
            if (!known) {
                return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("Column %u: unknown field.", static_cast<unsigned> (i + 1)));
            }
            header.Push (fieldName);
        } else {
            const GS::ObjectState* propertyId = columnInputs[i].Get ("propertyId");
            API_PropertyDefinition definition = {};
            definition.guid = propertyId != nullptr ? GetGuidFromObjectState (*propertyId) : APINULLGuid;
            if (ACAPI_Property_GetPropertyDefinition (definition) != NoError) {
                return CreateErrorResponse (APIERR_BADPROPERTY, GS::UniString::Printf ("Column %u: the property does not exist.", static_cast<unsigned> (i + 1)));
            }
            column.propertyGuid = definition.guid;
            if (!propertyGuids.Contains (definition.guid)) {
                propertyGuids.Push (definition.guid);
            }
            header.Push (definition.name);
        }
        columns.push_back (column);
    }

    const std::map<short, GS::UniString> storyNames = GetStoryNames ();
    std::map<Int32, GS::UniString> layerNames;
    GS::Array<GS::Array<GS::UniString>> rows;
    Int32 rowCount = 0;
    GS::Array<GS::ObjectState> databaseResults;
    const GS::Optional<GS::ObjectState> error = ForEachListedElement (parameters, [&] (const API_Guid& elemGuid) {
        if (rowCount >= offset && rowCount - offset < limit) {
            rows.Push (CreateElementTableRow (elemGuid, columns, propertyGuids, storyNames, layerNames));
        }
        ++rowCount;
    }, databaseResults);
    if (error.HasValue ()) {
        return error.Get ();
    }

    GS::ObjectState response;
    response.Add ("columns", header);
    response.Add ("rows", rows);
    response.Add ("totalRowCount", rowCount);
    if (offset + static_cast<Int32> (rows.GetSize ()) < rowCount) {
        response.Add ("nextOffset", offset + static_cast<Int32> (rows.GetSize ()));
    }
    AddDatabaseResults (response, databaseResults);
    return response;
}

// The elements drawn in a section/elevation/interior elevation database, together with the
// owner element each of them was generated from. Every other listing command converts a
// section element to its owner (GetParentElemOfSectElem above), so this is the only way to
// obtain a raw API_SectElemID guid - which is what CreateAssociativeDimensionsOnSection
// requires for its sectionElementId (#509).
template <typename ListProxyType>
static GSErrCode GetSectionElementsFromCurrentDatabase (ListProxyType& sectionElementsListProxy)
{
    GS::Array<API_Guid> elemList;
    GSErrCode err = ACAPI_Element_GetElemList (API_SectElemID, &elemList);
    if (err != NoError) {
        return err;
    }

    for (const API_Guid& elemGuid : elemList) {
        API_Element element = {};
        element.header.guid = elemGuid;
        if (ACAPI_Element_Get (&element) != NoError) {
            continue;
        }

        GS::ObjectState sectionElement;
        sectionElement.Add ("sectionElementId", CreateGuidObjectState (elemGuid));
        sectionElement.Add ("ownerElementId", CreateGuidObjectState (element.sectElem.parentGuid));

        // The owner lives in the model, not in this database, so its header is not always
        // readable while the section database is the current one - the type is reported only
        // when it resolves, rather than guessed.
        API_Elem_Head ownerHead = {};
        ownerHead.guid = element.sectElem.parentGuid;
        if (ACAPI_Element_GetHeader (&ownerHead) == NoError) {
            sectionElement.Add ("ownerElementType", GetElementTypeNonLocalizedName (GetElemTypeId (ownerHead)));
        }

        sectionElementsListProxy (sectionElement);
    }

    return NoError;
}

GetSectionElementsCommand::GetSectionElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetSectionElementsCommand::GetName () const
{
    return "GetSectionElements";
}

GS::Optional<GS::UniString> GetSectionElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "databases": {
                "$ref": "#/Databases",
                "description": "The section, elevation or interior elevation databases to list the section elements of. If omitted, the current database is used."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetSectionElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "sectionElements": {
                "type": "array",
                "description": "The elements drawn in the given databases, each with the owner element it was generated from.",
                "items": {
                    "type": "object",
                    "properties": {
                        "sectionElementId": {
                            "$ref": "#/ElementId",
                            "description": "The identifier of the section element itself, accepted by CreateAssociativeDimensionsOnSection as sectionElementId."
                        },
                        "ownerElementId": {
                            "$ref": "#/ElementId",
                            "description": "The identifier of the owner element the section element was generated from - this is what every other listing command returns."
                        },
                        "ownerElementType": {
                            "$ref": "#/ElementType",
                            "description": "The type of the owner element. Only present when the owner's header is readable from the section database."
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "sectionElementId",
                        "ownerElementId"
                    ]
                }
            },
            "executionResultForDatabases": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "sectionElements"
        ]
    })";
}

GS::ObjectState GetSectionElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    const auto& sectionElements = response.AddList<GS::ObjectState> ("sectionElements");

    GS::Array<GS::ObjectState> databases;
    if (!parameters.Get ("databases", databases) || databases.IsEmpty ()) {
        const GSErrCode err = GetSectionElementsFromCurrentDatabase (sectionElements);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to list the section elements of the current database.");
        }
        return response;
    }

    const auto& executionResultForDatabases = response.AddList<GS::ObjectState> ("executionResultForDatabases");
    const GS::Array<API_Guid> databaseIds = databases.Transform<API_Guid> (GetGuidFromDatabaseArrayItem);

    // #3472: a section just made by CreateSections could not be switched to, and had no section
    // elements, until its window was opened once.
    OpenDatabasesIfNeverOpened (databaseIds);

    auto action = [&]() -> GSErrCode {
        return GetSectionElementsFromCurrentDatabase (sectionElements);
    };
    auto actionSuccess = [&]() -> void {
        executionResultForDatabases (CreateSuccessfulExecutionResult ());
    };
    auto actionFailure = [&](GSErrCode err, const GS::UniString& errMsg) -> void {
        const GS::UniString message = err == APIERR_BADDATABASE
            ? (errMsg.EndsWith (".") ? errMsg : errMsg + ".") + " If it is a view whose window has never been opened, open it once with ChangeWindow first."
            : errMsg;
        executionResultForDatabases (CreateFailedExecutionResult (err, message));
    };

    const GSErrCode err = ExecuteActionForEachDatabase (databaseIds, action, actionSuccess, actionFailure);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrieve the starting database or to switch back to it after execution.");
    }

    return response;
}

// Closes a draw order walk on every way out of the function.
class DrawOrderWalk {
public:
    DrawOrderWalk () : error (ACAPI_DrawOrder_DrawOrderInit ()) {}
    ~DrawOrderWalk () { if (error == NoError) ACAPI_DrawOrder_DrawOrderTerm (); }
    const GSErrCode error;
};

// Walks the current database with ACAPI_DrawOrder_DrawOrderGetNext between DrawOrderInit and
// DrawOrderTerm, as the DevKit requires (calling GetNext without Init crashed Archicad, #1548).
// The walk ends when GetNext returns an error, APIERR_NOMORE after the last element. The visited
// set stops it should a database ever hand back an element twice.
template <typename ListProxyType>
static GSErrCode GetElementsInDrawOrderFromCurrentDatabase (const GS::ObjectState& parameters, ListProxyType& elementsListProxy)
{
    API_ElemTypeID elemType = API_ZombieElemID;
    GS::UniString elementTypeStr;
    if (parameters.Get ("elementType", elementTypeStr)) {
        elemType = GetElementTypeFromNonLocalizedName (elementTypeStr);
    }

    const API_ElemFilterFlags filterFlags = GetListingFilterFlags (parameters, elemType == API_ObjectID || elemType == API_ZombieElemID);

    const DrawOrderWalk walk;
    if (walk.error != NoError) {
        return walk.error;
    }

    GS::HashSet<API_Guid> visitedGuids;
    GS::HashSet<API_Guid> reportedGuids;
    API_Elem_Head elemHead = {};
    while (ACAPI_DrawOrder_DrawOrderGetNext (filterFlags, &elemHead) == NoError) {
        if (elemHead.guid == APINULLGuid || visitedGuids.Contains (elemHead.guid)) {
            break;
        }
        visitedGuids.Add (elemHead.guid);

        const API_Guid elemGuid = GetParentElemOfSectElem (elemHead.guid);
        API_Elem_Head reportedHead = {};
        reportedHead.guid = elemGuid;
        if (ACAPI_Element_GetHeader (&reportedHead) != NoError) {
            // The walk also hands back items whose header Archicad cannot read: no other command finds them by
            // their guid (ACAPI_Element_GetHeader, GetDetailsOfElements and API.GetTypesOfElements all fail), and
            // GetAllElements does not list them, so they are left out (#2492). The owner of a section element is
            // kept: its header may be readable only in the database it belongs to.
            if (elemGuid == elemHead.guid) {
                continue;
            }
            reportedHead = elemHead;
        }
        const API_ElemTypeID reportedType = GetElemTypeId (reportedHead);
        if (elemType != API_ZombieElemID && reportedType != elemType) {
            continue;
        }
        if (reportedGuids.Contains (elemGuid)) {
            continue;
        }
        reportedGuids.Add (elemGuid);
        elementsListProxy (CreateElementIdObjectState (elemGuid));
    }

    return NoError;
}

GetElementsInDrawOrderCommand::GetElementsInDrawOrderCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetElementsInDrawOrderCommand::GetName () const
{
    return "GetElementsInDrawOrder";
}

GS::Optional<GS::UniString> GetElementsInDrawOrderCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementType": {
                "$ref": "#/ElementType",
                "description": "Optional. Only elements of this type are returned, still in drawing order. If omitted, every element is returned."
            },
            "filters": {
                "type": "array",
                "description": "Optional. The filters an element must pass to be returned, the same as for GetElementsByType.",
                "items": {
                    "$ref": "#/ElementFilter"
                },
                "minItems": 1
            },
            "databases": {
                "$ref": "#/Databases",
                "description": "The databases to list the elements of, each in its own drawing order. If omitted, the current database is used."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetElementsInDrawOrderCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ElementsWithExecutionResultsOrError"
    })";
}

GS::ObjectState GetElementsInDrawOrderCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString elementTypeStr;
    if (parameters.Get ("elementType", elementTypeStr)) {
        if (GetElementTypeFromNonLocalizedName (elementTypeStr) == API_ZombieElemID) {
            return CreateErrorResponse (APIERR_BADPARS,
                GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ()));
        }
    }

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

    GS::Array<GS::ObjectState> databases;
    if (!parameters.Get ("databases", databases) || databases.IsEmpty ()) {
        const GSErrCode err = GetElementsInDrawOrderFromCurrentDatabase (parameters, elements);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to list the elements of the current database in drawing order.");
        }
        return response;
    }

    const auto& executionResultForDatabases = response.AddList<GS::ObjectState> ("executionResultForDatabases");
    const GS::Array<API_Guid> databaseIds = databases.Transform<API_Guid> (GetGuidFromDatabaseArrayItem);

    auto action = [&]() -> GSErrCode {
        return GetElementsInDrawOrderFromCurrentDatabase (parameters, elements);
    };
    auto actionSuccess = [&]() -> void {
        executionResultForDatabases (CreateSuccessfulExecutionResult ());
    };
    auto actionFailure = [&](GSErrCode err, const GS::UniString& errMsg) -> void {
        executionResultForDatabases (CreateFailedExecutionResult (err, errMsg));
    };

    const GSErrCode err = ExecuteActionForEachDatabase (databaseIds, action, actionSuccess, actionFailure);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrieve the starting database or to switch back to it after execution.");
    }

    return response;
}

GetElementsByTypeCommand::GetElementsByTypeCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetElementsByTypeCommand::GetName () const
{
    return "GetElementsByType";
}

GS::Optional<GS::UniString> GetElementsByTypeCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementType": {
                "$ref": "#/ElementType"
            },
            "filters": {
                "type": "array",
                "items": {
                    "$ref": "#/ElementFilter"
                },
                "minItems": 1
            },
            "databases": {
                "$ref": "#/Databases"
            }
        },
        "additionalProperties": false,
        "required": [
            "elementType"
        ]
    })";
}

GS::Optional<GS::UniString> GetElementsByTypeCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ElementsWithExecutionResultsOrError"
    })";
}

GS::ObjectState GetElementsByTypeCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString elementTypeStr;
    if (parameters.Get ("elementType", elementTypeStr)) {
        if (GetElementTypeFromNonLocalizedName (elementTypeStr) == API_ZombieElemID) {
            return CreateErrorResponse (APIERR_BADPARS,
                GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ()));
        }
    }

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

    GS::Array<GS::ObjectState> databases;
    bool databasesParameterExists = parameters.Get ("databases", databases);
    bool cancelled = false;
    if (!databasesParameterExists || databases.IsEmpty ()) {
        GetElementsFromCurrentDatabase (parameters, elements, &cancelled);
    }
    else {
        const auto& executionResultForDatabases = response.AddList<GS::ObjectState> ("executionResultForDatabases");

        const GS::Array<API_Guid> databaseIds = databases.Transform<API_Guid> (GetGuidFromDatabaseArrayItem);

        auto action = [&]() -> GSErrCode {
            return GetElementsFromCurrentDatabase (parameters, elements, &cancelled);
        };
        auto actionSuccess = [&]() -> void {
            executionResultForDatabases (CreateSuccessfulExecutionResult ());
        };
        auto actionFailure = [&](GSErrCode err, const GS::UniString& errMsg) -> void {
            executionResultForDatabases (CreateFailedExecutionResult (err, errMsg));
        };

        GSErrCode err = ExecuteActionForEachDatabase (databaseIds, action,  actionSuccess, actionFailure);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to retrieve the starting database or to switch back to it after execution.");
        }
    }

    if (cancelled) {
        response.Add ("cancelled", true);
    }
    return response;
}

GS::String GetAllElementsCommand::GetName () const
{
    return "GetAllElements";
}

GS::Optional<GS::UniString> GetAllElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "filters": {
                "type": "array",
                "items": {
                    "$ref": "#/ElementFilter"
                },
                "minItems": 1
            },
            "databases": {
                "$ref": "#/Databases"
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GetElementTypeNamesCommand::GetElementTypeNamesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetElementTypeNamesCommand::GetName () const
{
    return "GetElementTypeNames";
}

GS::Optional<GS::UniString> GetElementTypeNamesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementTypes": {
                "type": "array",
                "description": "The element types to get the localized names of.",
                "items": {
                    "$ref": "#/ElementType"
                },
                "minItems": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "elementTypes"
        ]
    })";
}

GS::Optional<GS::UniString> GetElementTypeNamesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "names": {
                "type": "array",
                "description": "The localized name of each element type, aligned with the input, or an error.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/ElementTypeName"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "names"
        ]
    })";
}

GS::ObjectState GetElementTypeNamesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::UniString> elementTypes;
    parameters.Get ("elementTypes", elementTypes);

    GS::ObjectState response;
    const auto& names = response.AddList<GS::ObjectState> ("names");

    for (const GS::UniString& elementTypeStr : elementTypes) {
        const API_ElemTypeID typeId = GetElementTypeFromNonLocalizedName (elementTypeStr);
        if (typeId == API_ZombieElemID) {
            names (CreateErrorResponse (APIERR_BADPARS,
                GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ())));
            continue;
        }

        GS::UniString name;
        const GSErrCode err = ACAPI_Element_GetElemTypeName (API_ElemType (typeId), name);
        if (err != NoError) {
            names (CreateErrorResponse (err,
                GS::UniString::Printf ("Failed to get the name of elementType '%T'.", elementTypeStr.ToPrintf ())));
            continue;
        }

        names (GS::ObjectState ("elementType", elementTypeStr, "name", name));
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

// ACAPI_DrawOrder_CreationOrderGetNext reads the table set up by ACAPI_DrawOrder_InitCreationOrderTable
// (a nullptr filter keeps every element type), which must be disposed afterwards. It replaces the given
// guid with the next one in creation order, starting from the first for APINULLGuid, and signals the end
// with APIERR_NOMORE or APINULLGuid; any other error fails the list. The seen set guards against a
// sequence that would not end.
template <typename ListProxyType>
static GSErrCode GetElementsInCreationOrderFromCurrentDatabase (ListProxyType& elementsListProxy)
{
    GSErrCode err = ACAPI_DrawOrder_InitCreationOrderTable (nullptr);
    if (err != NoError) {
        return err;
    }

    GS::HashSet<API_Guid> seenGuids;
    API_Guid guid = APINULLGuid;
    while (true) {
        err = ACAPI_DrawOrder_CreationOrderGetNext (&guid);
        if (err == APIERR_NOMORE) {
            err = NoError;
            break;
        }
        if (err != NoError || guid == APINULLGuid || seenGuids.Contains (guid)) {
            break;
        }
        seenGuids.Add (guid);
        elementsListProxy (CreateElementIdObjectState (guid));
    }

    ACAPI_DrawOrder_DisposeCreationOrderTable ();
    return err;
}

GetElementsInCreationOrderCommand::GetElementsInCreationOrderCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetElementsInCreationOrderCommand::GetName () const
{
    return "GetElementsInCreationOrder";
}

GS::Optional<GS::UniString> GetElementsInCreationOrderCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "databases": {
                "$ref": "#/Databases"
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetElementsInCreationOrderCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ElementsWithExecutionResultsOrError"
    })";
}

GS::ObjectState GetElementsInCreationOrderCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

    GS::Array<GS::ObjectState> databases;
    bool databasesParameterExists = parameters.Get ("databases", databases);
    if (!databasesParameterExists || databases.IsEmpty ()) {
        const GSErrCode err = GetElementsInCreationOrderFromCurrentDatabase (elements);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to read the creation order table.");
        }
    }
    else {
        const auto& executionResultForDatabases = response.AddList<GS::ObjectState> ("executionResultForDatabases");

        const GS::Array<API_Guid> databaseIds = databases.Transform<API_Guid> (GetGuidFromDatabaseArrayItem);

        auto action = [&]() -> GSErrCode {
            return GetElementsInCreationOrderFromCurrentDatabase (elements);
        };
        auto actionSuccess = [&]() -> void {
            executionResultForDatabases (CreateSuccessfulExecutionResult ());
        };
        auto actionFailure = [&](GSErrCode err, const GS::UniString& errMsg) -> void {
            executionResultForDatabases (CreateFailedExecutionResult (err, errMsg));
        };

        GSErrCode err = ExecuteActionForEachDatabase (databaseIds, action, actionSuccess, actionFailure);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to retrieve the starting database or to switch back to it after execution.");
        }
    }

    return response;
}

GetDetailsOfElementsCommand::GetDetailsOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetDetailsOfElementsCommand::GetName () const
{
    return "GetDetailsOfElements";
}

GS::Optional<GS::UniString> GetDetailsOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "Optional list of elements to get details for. When omitted, all elements in the current database (optionally filtered by the filter and filters parameters) are used, without the objects that belong to another element (see filters); an empty list returns no details. A listed element is always returned, also a zone stamp."
            },
            "fields": {
                "type": "array",
                "description": "Optional filter for the fields to return for each element. When omitted, every field is returned. Fields not listed are not computed at all, so listing only what you need skips in particular the floorPlanPolygons extraction, which regenerates each element's 2D drawing primitives and can dominate the execution time of batch reads.",
                "items": {
                    "$ref": "#/ElementDetailsField"
                },
                "minItems": 1
            },
            "filter": {
                "$ref": "#/ElementTypeFloorLayerFilter",
                "description": "Optional server-side filter. Without elements, only the elements matching it are returned. A listed element that does not match it gets an error entry in its place."
            },
            "filters": {
                "type": "array",
                "description": "Optional Archicad API element filter flags for the query of a call without elements; an error together with elements. Objects that belong to another element (zone stamps, the parts of stairs, railings and curtain walls) are left out unless IncludeSubElemObjects is given, as in GetElementsByType and GetAllElements.",
                "items": {
                    "$ref": "#/ElementFilter"
                }
            },
            "additionalFields": {
                "type": "array",
                "description": "Optional extra fields to return for each element, on top of the ones selected by fields. None of them is returned unless listed here, so callers that do not give this parameter get the same response as before.",
                "items": {
                    "$ref": "#/ElementDetailsAdditionalField"
                },
                "minItems": 1
            },
            "readFromOtherDatabases": {
                "type": "boolean",
                "description": "Optional, default false. When true, a listed element of another database (a drawing on a layout that is not open, an element of a worksheet, a section, a master layout ...) is read in full: the add-on makes the element's own database the current one while it reads it, without opening a window, and puts the starting database back afterwards. Without it, such an element returns only its header fields with fromOtherDatabase set to true. An element whose database cannot be made current (for example a worksheet whose window was never opened) still returns only its header. Archicad 29 already reads such elements in full without this key (seen on macOS), so it changes nothing there."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetDetailsOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "detailsOfElements": {
                "type": "array",
                "description": "One entry per input element, in the same order as the input elements array. An element that cannot be read, or that does not match the filter, gets an error entry in its place, so the position of an entry tells which input element it belongs to. Without elements, one entry per element that matches the filter.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/DetailsOfElement"
                        },
                        {
                            "$ref": "#/ElementHeaderFromOtherDatabase"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            },
            "cancelled": {
                "$ref": "#/CancelledFlag"
            }
        },
        "additionalProperties": false,
        "required": [
            "detailsOfElements"
        ]
    })";
}

// ── Floor plan polygon infrastructure (used by GetDetailsOfElements) ─────────

struct FloorPlanCollectorContext {
    GS::Array<GS::Array<API_Coord>> polys;
    bool inCutFill = false;
};

static thread_local FloorPlanCollectorContext* tl_floorPlanCtx = nullptr;

static GSErrCode CollectCutFillPolygons (const API_PrimElement* primElem,
                                          const void* par1, const void* par2, const void* /*par3*/)
{
    if (tl_floorPlanCtx == nullptr)
        return NoError;

    switch (primElem->header.typeID) {
        case API_PrimCtrl_HatchBorderBegID: {
            const auto* border = static_cast<const API_PrimHatchBorder*> (par1);
            tl_floorPlanCtx->inCutFill = (border != nullptr && border->determination == APIHatch_CutFills);
            break;
        }
        case API_PrimCtrl_HatchBorderEndID:
            tl_floorPlanCtx->inCutFill = false;
            break;
        case API_PrimPolyID: {
            if (!tl_floorPlanCtx->inCutFill)
                break;
            const Int32 nCoords = primElem->poly.nCoords;
            if (nCoords < 3)
                break;
            const auto* coords = static_cast<const API_Coord*> (par1);
            const auto* pends  = static_cast<const Int32*> (par2);
            // par1 is only guaranteed to carry the coordinate array for the primitives this
            // callback is meant to see - never dereference it unchecked, a poly primitive that
            // arrives without one would otherwise take the whole application down with us.
            if (coords == nullptr)
                break;
            Int32 start = 1;
            const Int32 nSubPolys = primElem->poly.nSubPolys;
            for (Int32 sub = 1; sub <= nSubPolys; ++sub) {
                // pends is 1 based and its last entry is nCoords; clamp anyway so a subpoly
                // count that disagrees with the coordinate count cannot read past the array.
                Int32 end = (pends != nullptr) ? pends[sub] : nCoords;
                if (end > nCoords)
                    end = nCoords;
                GS::Array<API_Coord> ring;
                for (Int32 i = start; i <= end; ++i)
                    ring.Push (coords[i]);
                if (ring.GetSize () >= 3)
                    tl_floorPlanCtx->polys.Push (ring);
                start = end + 1;
            }
            break;
        }
        default:
            break;
    }
    return NoError;
}

// Which element types are handed to the shape primitive decomposition below.
//
// GetDetailsOfElements used to call it for every element it was asked about, whatever the
// type - including types it has no branch for at all and types Tapir cannot even name
// (GetElementTypeNonLocalizedName returns "Unknown" for them, and GetElementsByType cannot
// ask for them). Only elements the floor plan actually cuts through have a cut fill to
// collect, so restricting the call to those loses nothing and keeps element types the
// decomposition was never exercised against out of it.
//
// This is the list of construction element types whose floor plan symbol comes from a real
// cut through the element. Deliberately not in it: types drawn by a GDL 2D script (Object,
// Lamp, Window, Door, Skylight) and every 2D, annotation, viewpoint and marker type - a GDL
// script can emit a cut fill, so an object shaped like a column may stop reporting polygons
// here; that is the intended trade against feeding arbitrary elements to the decomposition.
static bool CanHaveFloorPlanCutFill (API_ElemTypeID typeID)
{
    switch (typeID) {
        case API_WallID:
        case API_ColumnID:
        case API_ColumnSegmentID:
        case API_BeamID:
        case API_BeamSegmentID:
        case API_SlabID:
        case API_RoofID:
        case API_ShellID:
        case API_MeshID:
        case API_MorphID:
        case API_CurtainWallID:
        case API_CurtainWallSegmentID:
        case API_CurtainWallPanelID:
        case API_CurtainWallFrameID:
        case API_StairID:
        case API_StairStructureID:
        case API_RiserID:
        case API_TreadID:
            return true;
        default:
            return false;
    }
}

static void AddFloorPlanPolygonsIfAvailable (const API_Guid& guid, GS::ObjectState& os)
{
    FloorPlanCollectorContext ctx;
    tl_floorPlanCtx = &ctx;
    const GS::OnExit ctxGuard ([&] () { tl_floorPlanCtx = nullptr; });

    API_Elem_Head elemHead = {};
    elemHead.guid = guid;

    API_ShapePrimsParams params = {};
    params.dontClip   = true;
    params.allStories = true;
    params.polygon    = nullptr;

    // The floor plan primitives of a model element are only generated in the floor plan
    // database: with the 3D window (or a section, ...) current, the same request returned no
    // floorPlanPolygons for a wall that has them on the floor plan (#3090). So the CURRENT
    // DATABASE - not the visible window - is switched to the floor plan for this read and put
    // back on every exit path, as Get3DBoundingBoxes does it (#1482). From the floor plan nothing
    // is touched.
    API_DatabaseInfo previousDatabase = {};
    bool databaseSwitched = false;
    const GS::OnExit restoreDatabase ([&] () {
        if (databaseSwitched) {
            ACAPI_Database_ChangeCurrentDatabase (&previousDatabase);
        }
    });
    SwitchCurrentDatabaseToFloorPlan (previousDatabase, databaseSwitched);

#if defined(ServerMainVers_2700)
    const GSErrCode fpErr = ACAPI_DrawingPrimitive_ShapePrimsExt (elemHead, CollectCutFillPolygons, &params);
#else
    const GSErrCode fpErr = ACAPI_Element_ShapePrimsExt (elemHead, CollectCutFillPolygons, &params);
#endif
    if (fpErr != NoError)
        return;
    if (ctx.polys.IsEmpty ())
        return;

    const auto& polygonsOS = os.AddList<GS::ObjectState> ("floorPlanPolygons");
    for (const GS::Array<API_Coord>& poly : ctx.polys) {
        GS::ObjectState polyOS;
        const auto& coordsOS = polyOS.AddList<GS::ObjectState> ("coordinates");
        for (const API_Coord& c : poly)
            coordsOS (Create2DCoordinateObjectState (c));
        polygonsOS (polyOS);
    }
}

static GS::ObjectState CreateColorObjectState (const API_RGBColor& color)
{
    return GS::ObjectState ("red", color.f_red, "green", color.f_green, "blue", color.f_blue);
}

static void AddLibPartBasedElementDetails (GS::ObjectState& os, const Int32 libInd, const API_Guid& owner, API_ElemTypeID ownerType = API_ZombieElemID)
{
    API_LibPart	lp = {};
    lp.index = libInd;
    ACAPI_LibraryPart_Get (&lp);
    // ACAPI_LibraryPart_Get allocates the location, which the caller frees (ACAPinc.h remarks).
    delete lp.location;
    lp.location = nullptr;
    os.Add ("libPart", GS::ObjectState (
        "name", GS::UniString (lp.docu_UName),
        "parentUnID", CreateGuidObjectState (GS::UnID (lp.parentUnID).GetMainGuid ()),
        "ownUnID", CreateGuidObjectState (GS::UnID (lp.ownUnID).GetMainGuid ())));

    if (owner != APINULLGuid) {
        os.Add ("ownerElementId", CreateGuidObjectState (owner));
        if (ownerType == API_ZombieElemID) {
            API_Elem_Head elemHead = {};
            elemHead.guid = owner;
            ACAPI_Element_GetHeader (&elemHead);
            ownerType = GetElemTypeId (elemHead);
        }
        os.Add ("ownerElementType", GetElementTypeNonLocalizedName (ownerType));
    }
}

// The placed size in metres. xRatio/yRatio hold it directly only with useXYFixSize on; otherwise
// they hold it divided by the library part's own A/B (as documented). Like the other library part
// reads here, a failed lookup leaves the stored values as they are.
static API_Coord GetObjectPlanSize (const API_Element& elem)
{
    API_Coord size = { elem.object.xRatio, elem.object.yRatio };
    if (elem.object.useXYFixSize) {
        return size;
    }
    double libraryPartA = 0.0;
    double libraryPartB = 0.0;
    Int32 addParNum = 0;
    API_AddParType** addPars = nullptr;
    const GSErrCode err = ACAPI_LibraryPart_GetParams (elem.object.libInd, &libraryPartA, &libraryPartB, &addParNum, &addPars);
    if (addPars != nullptr) {
        ACAPI_DisposeAddParHdl (&addPars);
    }
    if (err == NoError) {
        if (libraryPartA > 1e-6) {
            size.x *= libraryPartA;
        }
        if (libraryPartB > 1e-6) {
            size.y *= libraryPartB;
        }
    }
    return size;
}

// Reads every non-reserved field of API_ObjectType (shared verbatim as API_LampType) into
// `typeSpecificDetails`, in the shape the "ObjectDetails" schema definition
// (CommonSchemaDefinitions.json) expects - the same shape CreateObjects/CreateLamps/ModifyObjects/
// ModifyLamps accept back. lightColor/lightIsOn are Lamp-only (elem.object.lightColor/lightIsOn
// exist on the shared struct but are only meaningful for API_LampID). lookId, the internal 2D-draw
// "same look" id, is read only (#3772): no command writes it. Per the SDK's own remarks, per-story visibility (showRelAbove/showRelBelow) and
// linkToSettings.newCreationMode were "not extended" for Object/Lamp the way they were for Morph -
// still exposed here for schema symmetry, but Archicad may silently no-op them on write.
static void AddObjectLampDetails (GS::ObjectState& typeSpecificDetails, const API_Element& elem, const Stories& stories)
{
    const bool isLamp = GetElemTypeId (elem.header) == API_LampID;
#ifdef ServerMainVers_2600
    auto ownerType = elem.object.ownerType;
#else
    auto ownerType = elem.object.ownerID;
#endif
    AddLibPartBasedElementDetails (typeSpecificDetails, elem.object.libInd, elem.object.owner, GetElemTypeId (ownerType));
    typeSpecificDetails.Add ("origin", Create3DCoordinateObjectState ({elem.object.pos.x, elem.object.pos.y, GetZPos (elem.header.floorInd, elem.object.level, stories)}));
    typeSpecificDetails.Add ("lookId", static_cast<Int64> (elem.object.lookId));

    double zDimension = 0.0;
    API_ElementMemo objectMemo = {};
    const GS::OnExit objectMemoGuard ([&objectMemo] () { ACAPI_DisposeElemMemoHdls (&objectMemo); });
    ACAPI_Element_GetMemo (elem.header.guid, &objectMemo, APIMemoMask_AddPars);
    const GSSize nParams = BMGetHandleSize ((GSHandle) objectMemo.params) / sizeof (API_AddParType);
    for (GSIndex ii = 0; ii < nParams; ++ii) {
        API_AddParType& actParam = (*objectMemo.params)[ii];

        // Without case, as GDL: a part's own list may spell it zzyzx.
        if (CHEqualCStringsInsensitive (actParam.name, "ZZYZX")) {
            zDimension = actParam.value.real;
            break;
        }
    }
    const API_Coord planSize = GetObjectPlanSize (elem);
    typeSpecificDetails.Add ("dimensions", Create3DCoordinateObjectState ({planSize.x, planSize.y, zDimension}));
    typeSpecificDetails.Add ("angle", elem.object.angle);

    typeSpecificDetails.Add ("pen", (Int32) elem.object.pen);
    if (elem.object.ltypeInd != APIInvalidAttributeIndex) {
        typeSpecificDetails.Add ("lineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.object.ltypeInd)));
    }
    if (elem.object.mat != APIInvalidAttributeIndex) {
        typeSpecificDetails.Add ("surfaceId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_MaterialID, elem.object.mat)));
    }
    if (elem.object.sectFill != APIInvalidAttributeIndex) {
        typeSpecificDetails.Add ("sectionFillId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_FilltypeID, elem.object.sectFill)));
    }
    typeSpecificDetails.Add ("sectionFillPen", (Int32) elem.object.sectFillPen);
    typeSpecificDetails.Add ("sectionFillBackgroundPen", (Int32) elem.object.sectBGPen);
    typeSpecificDetails.Add ("sectionContourPen", (Int32) elem.object.sectContPen);
    typeSpecificDetails.Add ("useObjectPens", elem.object.useObjPens);
    typeSpecificDetails.Add ("useObjectLineTypes", elem.object.useObjLtypes);
    typeSpecificDetails.Add ("useObjectMaterials", elem.object.useObjMaterials);
    typeSpecificDetails.Add ("useObjectSectionAttributes", elem.object.useObjSectAttrs);
    typeSpecificDetails.Add ("reflected", elem.object.reflected);
    typeSpecificDetails.Add ("useFixSize", elem.object.useXYFixSize);
    typeSpecificDetails.Add ("fixPoint", (Int32) elem.object.fixPoint);
    typeSpecificDetails.Add ("offset", Create2DCoordinateObjectState (elem.object.offset));
    typeSpecificDetails.Add ("useFixedAngle", elem.object.fixedAngle != 0);
    typeSpecificDetails.Add ("isAutoOnStoryVisibility", elem.object.isAutoOnStoryVisibility);

    if (isLamp) {
        typeSpecificDetails.Add ("lightColor", CreateColorObjectState (elem.object.lightColor));
        typeSpecificDetails.Add ("lightIsOn", elem.object.lightIsOn);
    }

    {
        GS::ObjectState visibilityOS;
        visibilityOS.Add ("showOnHome", elem.object.visibility.showOnHome);
        visibilityOS.Add ("showAllAbove", elem.object.visibility.showAllAbove);
        visibilityOS.Add ("showAllBelow", elem.object.visibility.showAllBelow);
        visibilityOS.Add ("showRelAbove", (Int32) elem.object.visibility.showRelAbove);
        visibilityOS.Add ("showRelBelow", (Int32) elem.object.visibility.showRelBelow);
        typeSpecificDetails.Add ("visibility", visibilityOS);
    }
    {
        GS::ObjectState linkOS;
        linkOS.Add ("homeStoryDifference", (Int32) elem.object.linkToSettings.homeStoryDifference);
        linkOS.Add ("newCreationMode", elem.object.linkToSettings.newCreationMode);
        typeSpecificDetails.Add ("linkToSettings", linkOS);
    }
}

static std::vector<API_Coord> GetCWPanelSurfaceCoords (const API_Guid& cwPanelGuid)
{
    std::vector<PolygonData> polygonData = GetPolygonsFromMemoCoords (cwPanelGuid);
    if (polygonData.empty ()) {
        return {};
    }

    return polygonData[0].coords;
}

static Geometry::Point2d GridMeshVertexToPoint2d (const API_GridMeshVertex& vertex)
{
    return Geometry::Point2d (vertex.surfaceParam.x, vertex.surfaceParam.y);
}

static const API_GridMeshEdge& GetGridMeshEdge (const API_GridMesh& gridMesh, const API_GridEdgeInfo& edgeInfo)
{
    return edgeInfo.mainAxis
        ? gridMesh.meshEdgesMainAxis[edgeInfo.id]
        : gridMesh.meshEdgesSecondaryAxis[edgeInfo.id];
}

static std::pair<API_Coord, API_Coord> GetFrameSurfaceParamCoords (const API_CWFrameType& cwFrame, const API_GridMesh& ownerGridMesh)
{
    const API_Coord& begRel = cwFrame.begRel;
    const API_Coord& endRel = cwFrame.endRel;
    const API_GridMeshPolygon& gridMeshPolygon = ownerGridMesh.meshPolygons[cwFrame.cellID];
    const API_GridMeshEdge& edgeX = GetGridMeshEdge(ownerGridMesh, gridMeshPolygon.edges[0]);
    const API_GridMeshEdge& edgeY = GetGridMeshEdge(ownerGridMesh, gridMeshPolygon.edges[1]);
    const Geometry::Point2d vX1 = GridMeshVertexToPoint2d(ownerGridMesh.meshVertices[edgeX.begID]);
    const Geometry::Point2d vX2 = GridMeshVertexToPoint2d(ownerGridMesh.meshVertices[edgeX.endID]);
    const Geometry::Point2d vY1 = GridMeshVertexToPoint2d(ownerGridMesh.meshVertices[edgeY.begID]);
    const Geometry::Point2d vY2 = GridMeshVertexToPoint2d(ownerGridMesh.meshVertices[edgeY.endID]);
    const Geometry::Point2d& cellOrigo = vX1;
    const Geometry::Vector2d vX = vX2 - vX1;
    const Geometry::Vector2d vY = vY2 - vY1;
    return {API_Coord {cellOrigo.x + vX.x * begRel.x + vY.x * begRel.x, cellOrigo.y + vX.y * begRel.y + vY.y * begRel.y},
            API_Coord {cellOrigo.x + vX.x * endRel.x + vY.x * endRel.x, cellOrigo.y + vX.y * endRel.y + vY.y * endRel.y}};
}

static const API_CWFrameType* FindNextFrameOfPanel (std::vector<const API_CWFrameType*>& framePtrs, std::vector<API_Coord3D>& polygonCoords)
{
    for (auto it = framePtrs.begin (); it != framePtrs.end (); ++it) {
        const API_CWFrameType* framePtr = *it;
        if (IsSame3DCoordinate (polygonCoords.back (), framePtr->begC)) {
            polygonCoords.push_back (framePtr->endC);
            framePtrs.erase (it);
            return framePtr;
        } else if (IsSame3DCoordinate (polygonCoords.back (), framePtr->endC)) {
            polygonCoords.push_back (framePtr->begC);
            framePtrs.erase (it);
            return framePtr;
        }
    }
    return nullptr;
}

// The corners of a curtain wall panel and the frames around it, found among the frames of the
// panel's segment by the edges of the panel's polygon. Both stay empty when the curtain wall, its
// segment's grid mesh or the panel's grid cells cannot be read.
static void GetCurtainWallPanelPolygonAndFrames (const API_Element& elem, std::vector<API_Coord3D>& polygonCoords, std::vector<API_Guid>& frameGuids)
{
    // The default panel of a curtain wall, which holds the settings of its panels and which
    // GetElementsByClassification lists as well, has no edges and is in no cell of the grid.
    // Reading its polygon from the memo crashes Archicad (30, VBElem::CWPanel::GetOwnerCWSegmentID).
    if (elem.cwPanel.defaultSubElem || elem.cwPanel.edgesNum == 0) {
        return;
    }

    API_Element ownerCW = {};
    ownerCW.header.guid = elem.cwPanel.owner;
    if (ACAPI_Element_Get (&ownerCW) != NoError) {
        return;
    }

    API_ElementMemo cwMemo = {};
    const GS::OnExit cwMemoGuard ([&cwMemo] () { ACAPI_DisposeElemMemoHdls (&cwMemo); });
    if (ACAPI_Element_GetMemo (ownerCW.header.guid, &cwMemo, APIMemoMask_CWallSegments | APIMemoMask_CWallFrames) != NoError ||
        cwMemo.cWallSegments == nullptr || cwMemo.cWallFrames == nullptr || elem.cwPanel.segmentID >= ownerCW.curtainWall.nSegments) {
        return;
    }
    const API_Guid ownerCWSegment = cwMemo.cWallSegments[elem.cwPanel.segmentID].head.guid;

    API_ElementMemo cwSegmentMemo = {};
    const GS::OnExit cwSegmentMemoGuard ([&cwSegmentMemo] () { ACAPI_DisposeElemMemoHdls (&cwSegmentMemo); });
    if (ACAPI_Element_GetMemo (ownerCWSegment, &cwSegmentMemo, APIMemoMask_CWSegGridMesh) != NoError || cwSegmentMemo.cWSegGridMesh == nullptr) {
        return;
    }
    const API_GridMesh& ownerGridMesh = *cwSegmentMemo.cWSegGridMesh;

    API_ElementMemo cwPanelMemo = {};
    const GS::OnExit cwPanelMemoGuard ([&cwPanelMemo] () { ACAPI_DisposeElemMemoHdls (&cwPanelMemo); });
    if (ACAPI_Element_GetMemo (elem.header.guid, &cwPanelMemo, APIMemoMask_CWallPanels) != NoError ||
        cwPanelMemo.cWallPanelGridIDTable == nullptr || !cwPanelMemo.cWallPanelGridIDTable->ContainsKey (elem.header.guid)) {
        return;
    }

    const GS::Array<API_GridElemID>& gridIDs = (*cwPanelMemo.cWallPanelGridIDTable)[elem.header.guid];
    GS::Array<API_GridElemID> gridMeshPolygonIDs = gridIDs;
    for (const API_GridElemID& polygonID : gridIDs) {
        if (!ownerGridMesh.meshPolygons.ContainsKey (polygonID)) {
            continue;
        }
        const API_GridMeshPolygon& gridMeshPolygon = ownerGridMesh.meshPolygons[polygonID];
        gridMeshPolygonIDs.Append (gridMeshPolygon.neighbourIDs[API_GridMeshDirection::API_GridMeshRight]);
        gridMeshPolygonIDs.Append (gridMeshPolygon.neighbourIDs[API_GridMeshDirection::API_GridMeshUpper]);
    }

    const std::vector<API_Coord> panelSurfaceCoords = GetCWPanelSurfaceCoords (elem.header.guid);

    std::vector<const API_CWFrameType*> framePtrs;
    std::vector<const API_CWFrameType*> cornerFramesOfNextSegment;
    for (UIndex i = 0; i < ownerCW.curtainWall.nFrames; ++i) {
        const API_CWFrameType& frame = cwMemo.cWallFrames[i];
        if (frame.segmentID == elem.cwPanel.segmentID) {
            if (gridMeshPolygonIDs.Contains (frame.cellID)) {
                if (panelSurfaceCoords.size () >= 2 && ownerGridMesh.meshPolygons.ContainsKey (frame.cellID)) {
                    const auto frameSurfaceCoords = GetFrameSurfaceParamCoords (frame, ownerGridMesh);
                    for (size_t j = 0; j + 1 < panelSurfaceCoords.size (); ++j) {
                        const API_Coord& c1 = panelSurfaceCoords[j];
                        const API_Coord& c2 = panelSurfaceCoords[j + 1];
                        if ((IsSame2DCoordinate (frameSurfaceCoords.first, c1) && IsSame2DCoordinate (frameSurfaceCoords.second, c2)) ||
                            (IsSame2DCoordinate (frameSurfaceCoords.first, c2) && IsSame2DCoordinate (frameSurfaceCoords.second, c1))) {
                            framePtrs.push_back (&frame);
                            break;
                        }
                    }
                }
                if (framePtrs.size () >= elem.cwPanel.edgesNum) {
                    break;
                }
            }
        } else if (frame.classID == APICWFrameClass_Corner && frame.segmentID == elem.cwPanel.segmentID + 1) {
            cornerFramesOfNextSegment.push_back (&frame);
        }
    }
    if (framePtrs.size () < elem.cwPanel.edgesNum) {
        framePtrs.insert (framePtrs.end (), cornerFramesOfNextSegment.begin (), cornerFramesOfNextSegment.end ());
    }

    if (framePtrs.empty ()) {
        return;
    }
    polygonCoords = { framePtrs[0]->begC, framePtrs[0]->endC };
    frameGuids.push_back (framePtrs[0]->head.guid);
    framePtrs.erase (framePtrs.begin ());
    while (polygonCoords.size () != (elem.cwPanel.edgesNum + 1) && !framePtrs.empty ()) {
        const API_CWFrameType* framePtr = FindNextFrameOfPanel (framePtrs, polygonCoords);
        if (framePtr == nullptr) {
            break;
        }
        frameGuids.push_back (framePtr->head.guid);
    }
}

using CWSegmentGridCellID = std::pair<UInt32, API_GridElemID>;

// The reference line of a curtain wall: memo.coords from index 1, one vertex more than the
// segments, as CreateCurtainWalls and ModifyCurtainWalls write it, on the floor plan also after a flip
// on Archicad 25 and 26 (CurtainWallMemoToFloorPlan, #3791).
static void AddCurtainWallReferenceLine (const API_Element& elem, GS::ObjectState& typeSpecificDetails)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    const auto& referenceLine = typeSpecificDetails.AddList<GS::ObjectState> ("referenceLine");
    const auto& referenceLineArcs = typeSpecificDetails.AddList<GS::ObjectState> ("referenceLineArcs");
    if (ACAPI_Element_GetMemo (elem.header.guid, &memo, APIMemoMask_Polygon) != NoError || memo.coords == nullptr) {
        return;
    }
    const Int32 nCoords = BMGetHandleSize (reinterpret_cast<GSHandle> (memo.coords)) / sizeof (API_Coord) - 1;
    const Int32 nVertices = std::min<Int32> (nCoords, static_cast<Int32> (elem.curtainWall.nSegments) + 1);
    for (Int32 i = 1; i <= nVertices; ++i) {
        referenceLine (Create2DCoordinateObjectState (CurtainWallMemoToFloorPlan (elem.curtainWall, (*memo.coords)[i])));
    }
    // The curved segments, in the form CreateCurtainWalls and RecreateCurtainWalls take them as arcs.
    for (const API_PolyArc& arc : GetCurtainWallReferenceLineArcs (elem.curtainWall, memo, nVertices)) {
        referenceLineArcs (GS::ObjectState ("begIndex", arc.begIndex, "endIndex", arc.endIndex, "arcAngle", arc.arcAngle));
    }
}

// The custom frame classes and the panel classes of a curtain wall (cWallFrameDefaults and
// cWallPanelDefaults), numbered as the frames, the panels and ModifyCurtainWallClasses number them.
static void AddCurtainWallClasses (const API_Element& elem, GS::ObjectState& typeSpecificDetails)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (elem.header.guid, &memo, APIMemoMask_CWallFrameClasses | APIMemoMask_CWallPanelClasses) != NoError) {
        return;
    }
    if (memo.cWallFrameDefaults != nullptr) {
        const auto& frameClasses = typeSpecificDetails.AddList<GS::ObjectState> ("frameClasses");
        const UInt32 nFrameClasses = static_cast<UInt32> (BMpGetSize (reinterpret_cast<GSPtr> (memo.cWallFrameDefaults)) / sizeof (API_CWFrameType));
        for (UInt32 i = 0; i < nFrameClasses; ++i) {
            const API_CWFrameType& frameClass = memo.cWallFrameDefaults[i];
            frameClasses (GS::ObjectState (
                "classIndex", static_cast<Int32> (APICWFrameClass_FirstCustomClass + i),
                "className", GS::UniString (frameClass.className),
                "frameContour", GS::ObjectState ("a1", frameClass.a1, "a2", frameClass.a2, "b1", frameClass.b1, "b2", frameClass.b2)));
        }
    }
    if (memo.cWallPanelDefaults != nullptr) {
        const auto& panelClasses = typeSpecificDetails.AddList<GS::ObjectState> ("panelClasses");
        const UInt32 nPanelClasses = static_cast<UInt32> (BMpGetSize (reinterpret_cast<GSPtr> (memo.cWallPanelDefaults)) / sizeof (API_CWPanelType));
        for (UInt32 i = 0; i < nPanelClasses; ++i) {
            const API_CWPanelType& panelClass = memo.cWallPanelDefaults[i];
            GS::ObjectState panelClassOS (
                "classIndex", static_cast<Int32> (APICWPanelClass_FirstCustomClass + i),
                "className", GS::UniString (panelClass.className),
                "thickness", panelClass.thickness,
                "isDefault", panelClass.defaultSubElem,
                "hasLibraryPart", panelClass.objectType == APICWPaObjectType_GDL);
            if (panelClass.objectType == APICWPaObjectType_GDL && panelClass.libInd > 0) {
                panelClassOS.Add ("libraryPartIndex", static_cast<Int32> (panelClass.libInd));
                API_LibPart libPart = {};
                libPart.index = panelClass.libInd;
                if (ACAPI_LibraryPart_Get (&libPart) == NoError) {
                    panelClassOS.Add ("libraryPartName", GS::UniString (libPart.docu_UName));
                    delete libPart.location;
                }
            }
            const auto addSurface = [&panelClassOS] (const char* key, const API_OverriddenAttribute& surface) {
                API_AttributeIndex index = ACAPI_CreateAttributeIndex (0);
                if (GetOverriddenAttribute (surface, index)) {
                    panelClassOS.Add (key, CreateGuidObjectState (GetAttributeGuidFromIndex (API_MaterialID, index)));
                }
            };
            addSurface ("outerSurfaceId", panelClass.outerSurfaceMaterial);
            addSurface ("innerSurfaceId", panelClass.innerSurfaceMaterial);
            addSurface ("edgeSurfaceId", panelClass.cutSurfaceMaterial);
            panelClasses (panelClassOS);
        }
    }
}

// A column (primary) or row (secondary) pattern of a curtain wall as a CurtainWallPattern, the inverse
// of ApplyCurtainWallPattern (ElementCreationCommands.cpp), so CreateCurtainWalls and ModifyCurtainWalls
// take it back as it is. Returns false for a pattern they cannot write: one without sizes, with a size
// that is not positive, or with the number-of-divisions logic, which their logic field does not take.
static bool CreateCurtainWallPatternObjectState (const API_CWSegmentPatternData& pattern, GS::ObjectState& patternOS)
{
    if (pattern.nPattern == 0 || pattern.pattern == nullptr ||
        static_cast<UInt32> (BMpGetSize (reinterpret_cast<GSConstPtr> (pattern.pattern)) / sizeof (double)) < pattern.nPattern) {
        return false;
    }
    if (pattern.logic != APICWSePL_FixedSizes && pattern.logic != APICWSePL_BestDivision) {
        return false;
    }
    for (UInt32 i = 0; i < pattern.nPattern; ++i) {
        if (pattern.pattern[i] <= 0.0) {
            return false;
        }
    }

    const auto& sizes = patternOS.AddList<double> ("sizes");
    for (UInt32 i = 0; i < pattern.nPattern; ++i) {
        sizes (pattern.pattern[i]);
    }
    patternOS.Add ("logic", pattern.logic == APICWSePL_FixedSizes ? "FixedSizes" : "BestDivision");
    // An origin the write does not know is left out, and writing the pattern back keeps it.
    switch (pattern.gridOriginType) {
        case APICWSeGridOrigin_StartWithPattern:    patternOS.Add ("origin", "StartWithPattern"); break;
        case APICWSeGridOrigin_StartFromCenter:     patternOS.Add ("origin", "StartFromCenter"); break;
        case APICWSeGridOrigin_AlignToCenter:       patternOS.Add ("origin", "AlignToCenter"); break;
        case APICWSeGridOrigin_EndWithPattern:      patternOS.Add ("origin", "EndWithPattern"); break;
        default: break;
    }
    // Always given, because the write rewrites them every time (all of them when omitted); an index
    // outside the pattern, which the write refuses, is left out.
    const UInt32 nStoredFlexibleIDs = pattern.flexibleIDs != nullptr
        ? static_cast<UInt32> (BMpGetSize (reinterpret_cast<GSConstPtr> (pattern.flexibleIDs)) / sizeof (UInt32))
        : 0;
    const UInt32 nFlexibleIDs = std::min (pattern.nFlexibleIDs, nStoredFlexibleIDs);
    GS::Array<UInt32> flexibleIDs;
    for (UInt32 i = 0; i < nFlexibleIDs; ++i) {
        const UInt32 id = pattern.flexibleIDs[i];
        if (id < pattern.nPattern && !flexibleIDs.Contains (id)) {
            flexibleIDs.Push (id);
        }
    }
    const auto& flexibleIndices = patternOS.AddList<Int32> ("flexibleIndices");
    for (UInt32 id : flexibleIDs) {
        flexibleIndices (static_cast<Int32> (id));
    }
    return true;
}

// The cells of the pattern unit of a curtain wall as CurtainWallPatternCell items, the inverse of
// ApplyCurtainWallPatternCells (ElementCreationCommands.cpp): stored row by row from the bottom row,
// each row from the start of the segment. A class index that the write refuses (outside the panel and
// frame classes of the curtain wall, e.g. a customized cell) is left out of its item, so writing the
// cells back keeps it. Nothing is added when Archicad returns fewer cells than the pattern unit has.
static void AddCurtainWallPatternCells (const API_Element& elem, const API_ElementMemo& memo, GS::ObjectState& typeSpecificDetails)
{
    const UInt32 nColumns = memo.cWSegPrimaryPattern.nPattern;
    const UInt32 nRows = memo.cWSegSecondaryPattern.nPattern;
    const UInt32 nCells = nColumns * nRows;
    const UInt32 nStoredCells = memo.cWSegPatternCells != nullptr
        ? static_cast<UInt32> (BMpGetSize (reinterpret_cast<GSConstPtr> (memo.cWSegPatternCells)) / sizeof (API_CWSegmentPatternCellData))
        : 0;
    if (nCells == 0 || nStoredCells < nCells) {
        return;
    }

    // The class counts ModifyCurtainWalls bounds the indices by.
    const UInt32 nPanelClasses = elem.curtainWall.nPanelDefaults;
    const UInt32 nFrameClasses = elem.curtainWall.nFrameDefaults;
    const auto isValidPanelClass = [&] (UInt32 index) {
        return index == APICWPanelClass_Deleted ||
               (index >= APICWPanelClass_FirstCustomClass && index - APICWPanelClass_FirstCustomClass < nPanelClasses);
    };
    const auto isValidFrameClass = [&] (UInt32 index) {
        return index < APICWFrameClass_FirstCustomClass || index - APICWFrameClass_FirstCustomClass < nFrameClasses;
    };

    const auto& cells = typeSpecificDetails.AddList<GS::ObjectState> ("cells");
    for (UInt32 i = 0; i < nCells; ++i) {
        const API_CWSegmentPatternCellData& cell = memo.cWSegPatternCells[i];
        GS::ObjectState cellOS;
        cellOS.Add ("columnIndex", static_cast<Int32> (i % nColumns));
        cellOS.Add ("rowIndex", static_cast<Int32> (i / nColumns));
        if (isValidPanelClass (cell.leftPanelID)) {
            cellOS.Add ("panelClassIndex", static_cast<Int32> (cell.leftPanelID));
        }
        if (isValidPanelClass (cell.rightPanelID)) {
            cellOS.Add ("rightPanelClassIndex", static_cast<Int32> (cell.rightPanelID));
        }
        if (isValidFrameClass (cell.leftFrameID)) {
            cellOS.Add ("leftFrameClassIndex", static_cast<Int32> (cell.leftFrameID));
        }
        if (isValidFrameClass (cell.bottomFrameID)) {
            cellOS.Add ("bottomFrameClassIndex", static_cast<Int32> (cell.bottomFrameID));
        }
        switch (cell.crossingFrameType) {
            case APICWCFT_NoCrossingFrame:              cellOS.Add ("crossingFrameType", "None"); break;
            case APICWCFT_FromBottomLeftToTopRight:     cellOS.Add ("crossingFrameType", "FromBottomLeftToTopRight"); break;
            case APICWCFT_FromTopLeftToBottomRight:     cellOS.Add ("crossingFrameType", "FromTopLeftToBottomRight"); break;
            default: break;
        }
        if (isValidFrameClass (cell.crossingFrameID)) {
            cellOS.Add ("crossingFrameClassIndex", static_cast<Int32> (cell.crossingFrameID));
        }
        cells (cellOS);
    }
}

// A default frame of a curtain wall (cornerFrameData and boundaryFrameData, #3671): its settings under the names of the
// CurtainWallFrameSettings definition, as ModifyCurtainWalls writes them, and what Archicad keeps
// of the frame besides under those of CurtainWallFrameInfo, read only.
// The settings of a curtain wall frame, a default frame of the curtain wall or a placed one, under the
// names of the CurtainWallFrameSettings definition, as ModifyCurtainWalls and ModifyCurtainWallFrames write them.
static GS::ObjectState CreateCurtainWallFrameSettingsObjectState (const API_CWFrameType& frame)
{
    GS::ObjectState settings;
    settings.Add ("cutLinePen", (Int32) frame.cutLinePen);
    if (frame.cutLineType != APIInvalidAttributeIndex) {
        settings.Add ("cutLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, frame.cutLineType)));
    }
    settings.Add ("useOwnSurface", frame.useOwnMaterial);
    if (frame.buildingMaterial != APIInvalidAttributeIndex) {
        settings.Add ("buildingMaterialId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_BuildingMaterialID, frame.buildingMaterial)));
    }
    if (frame.material != APIInvalidAttributeIndex) {
        settings.Add ("surfaceId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_MaterialID, frame.material)));
    }
    settings.Add ("panelConnectionHole", GS::ObjectState ("d", frame.d, "w", frame.w));
    settings.Add ("frameContour", GS::ObjectState ("a1", frame.a1, "a2", frame.a2, "b1", frame.b1, "b2", frame.b2));
    settings.Add ("angle", frame.angle);
    settings.Add ("objectType",
        frame.objectType == APICWFrObjectType_Invisible ? "Invisible" :
        frame.objectType == APICWFrObjectType_GDL ? "GDL" :
        frame.objectType == APICWFrObjectType_InvisibleConnectedTurning ? "InvisibleConnectedTurning" : "InvisibleConnectedStill");
    settings.Add ("connectionPriority", (Int32) frame.connPriority);
    return settings;
}

static void AddCurtainWallDefaultFrame (const API_CWFrameType& frame, const char* settingsKey, const char* infoKey, GS::ObjectState& typeSpecificDetails)
{
    typeSpecificDetails.Add (settingsKey, CreateCurtainWallFrameSettingsObjectState (frame));

    GS::ObjectState info;
    info.Add ("pen", (Int32) frame.pen);
    if (frame.material != APIInvalidAttributeIndex) {
        info.Add ("surfaceId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_MaterialID, frame.material)));
    }
    info.Add ("classIndex", frame.classID == APICWFrameClass_Customized ? -1 : static_cast<Int32> (frame.classID));
    info.Add ("className", GS::UniString (frame.className));
    info.Add ("hasLibraryPart", frame.hasSymbol);
    info.Add ("libraryPartGuid", APIGuidToString (frame.symbolID));
    info.Add ("libraryPartIndex", (Int32) frame.libInd);
    info.Add ("deleteFlag", frame.deleteFlag);
    info.Add ("isDefaultSubElement", frame.defaultSubElem);
    info.Add ("segmentIndex", (Int32) frame.segmentID);
    info.Add ("cellIndex", (Int32) frame.cellID);
    info.Add ("joinedFramesAtStart", (Int32) frame.joinedCWFramesBegCNum);
    info.Add ("joinedFramesAtEnd", (Int32) frame.joinedCWFramesEndCNum);
    info.Add ("associatedPanels", (Int32) frame.assocCWPanelsNum);
    info.Add ("auxiliaryPanelDirections", (Int32) frame.auxPanelDirsNum);
    info.Add ("contourId", (Int32) frame.contourID);
    typeSpecificDetails.Add (infoKey, info);
}

// The default junction or accessory of a curtain wall (junctionData, accessoryData, #3671): its
// setting under the names of the CurtainWallMemberSettings definition, and what Archicad keeps of it
// besides under those of CurtainWallMemberInfo. Both are read only: ModifyCurtainWalls does not take
// them, as Archicad 27 kept junctionData.flipped and accessoryData.flipped as they were when
// ACAPI_Element_Change set them with their mask (tested on PR #3682).
// API_CWJunctionType and API_CWAccessoryType have these members under the same names.
template <typename MemberType>
static void AddCurtainWallDefaultMember (const MemberType& member, bool customCategory, const char* settingsKey, const char* infoKey, GS::ObjectState& typeSpecificDetails)
{
    typeSpecificDetails.Add (settingsKey, GS::ObjectState ("flipped", member.flipped));

    GS::ObjectState info;
    info.Add ("pen", (Int32) member.pen);
    info.Add ("category", GS::UniString (customCategory ? "Custom" : "System"));
    info.Add ("hasLibraryPart", member.hasSymbol);
    info.Add ("libraryPartGuid", APIGuidToString (member.symbolID));
    info.Add ("libraryPartIndex", (Int32) member.libInd);
    typeSpecificDetails.Add (infoKey, info);
}

// The column and row patterns and the cells of a curtain wall, as CreateCurtainWalls and
// ModifyCurtainWalls take them in primaryPattern, secondaryPattern and cells. Those commands write the
// curtain wall's own cWSeg* memo, from which Archicad builds every segment (as the DevKit's
// Element_Test changes it), so that memo is read here, not the memo of the segments.
static void AddCurtainWallPatterns (const API_Element& elem, GS::ObjectState& typeSpecificDetails)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (elem.header.guid, &memo, APIMemoMask_CWSegPrimaryPattern | APIMemoMask_CWSegSecPattern | APIMemoMask_CWSegPanelPattern) != NoError) {
        return;
    }
    GS::ObjectState primaryPattern;
    if (CreateCurtainWallPatternObjectState (memo.cWSegPrimaryPattern, primaryPattern)) {
        typeSpecificDetails.Add ("primaryPattern", primaryPattern);
    }
    GS::ObjectState secondaryPattern;
    if (CreateCurtainWallPatternObjectState (memo.cWSegSecondaryPattern, secondaryPattern)) {
        typeSpecificDetails.Add ("secondaryPattern", secondaryPattern);
    }
    AddCurtainWallPatternCells (elem, memo, typeSpecificDetails);
}

// A CoordinateSystem3D as CreateShells reads it: the axes are the columns of the 3x4 row-major
// tmx and the origin is its translation column.
static GS::ObjectState CreateCoordinateSystem3DObjectState (const API_Tranmat& tranmat)
{
    const double* tmx = tranmat.tmx;
    GS::ObjectState system;
    system.Add ("origin", Create3DCoordinateObjectState ({ tmx[3], tmx[7], tmx[11] }));
    system.Add ("xAxis", Create3DCoordinateObjectState ({ tmx[0], tmx[4], tmx[8] }));
    system.Add ("yAxis", Create3DCoordinateObjectState ({ tmx[1], tmx[5], tmx[9] }));
    system.Add ("zAxis", Create3DCoordinateObjectState ({ tmx[2], tmx[6], tmx[10] }));
    return system;
}

// The first profile polyline of a shell as a ShellProfile, the inverse of CreateShells' FillShellShape:
// the shape is stored as a closed polygon from index 1 whose last coordinate repeats the first, and
// the bodyFlag of the closing edge tells whether that edge is part of the profile.
static bool CreateShellProfileObjectState (const API_Polygon& shape, const API_ShellShapeData& shapeData, GS::ObjectState& profile)
{
    if (shapeData.coords == nullptr || shape.nCoords < 2) {
        return false;
    }
    const Int32 nStored = static_cast<Int32> (BMGetHandleSize (reinterpret_cast<GSHandle> (shapeData.coords)) / sizeof (API_Coord)) - 1;
    Int32 last = std::min<Int32> (shape.nCoords, nStored);
    if (shapeData.pends != nullptr && shape.nSubPolys >= 1 && BMGetHandleSize (reinterpret_cast<GSHandle> (shapeData.pends)) / sizeof (Int32) > 1) {
        last = std::min<Int32> (last, (*shapeData.pends)[1]);
    }
    if (last < 2) {
        return false;
    }
    const bool repeatsFirst = IsSame2DCoordinate ((*shapeData.coords)[1], (*shapeData.coords)[last]);
    const Int32 nPoints = repeatsFirst ? last - 1 : last;
    bool closed = false;
    if (repeatsFirst && shapeData.bodyFlags != nullptr && BMGetHandleSize (reinterpret_cast<GSHandle> (shapeData.bodyFlags)) / (GSSize) sizeof (bool) > nPoints) {
        closed = (*shapeData.bodyFlags)[nPoints];
    }

    const auto& coordinates = profile.AddList<GS::ObjectState> ("coordinates");
    for (Int32 i = 1; i <= nPoints; ++i) {
        coordinates (Create2DCoordinateObjectState ((*shapeData.coords)[i]));
    }
    const auto& arcs = profile.AddList<GS::ObjectState> ("arcs");
    if (shapeData.parcs != nullptr) {
        const Int32 nArcs = std::min<Int32> (shape.nArcs, static_cast<Int32> (BMGetHandleSize (reinterpret_cast<GSHandle> (shapeData.parcs)) / sizeof (API_PolyArc)));
        for (Int32 i = 0; i < nArcs; ++i) {
            const API_PolyArc& arc = (*shapeData.parcs)[i];
            if (arc.begIndex >= 1 && arc.endIndex >= 1 && arc.begIndex <= last && arc.endIndex <= last) {
                arcs (CreatePolyArcObjectState (arc));
            }
        }
    }
    profile.Add ("closed", closed);
    return true;
}

// The axis, the angles, the segments and the profile of a revolved shell (#2859), with the keys
// CreateShells takes. The profile is the first shell shape of the polygon memo.
static void AddRevolvedShellGeometry (const API_Element& elem, GS::ObjectState& typeSpecificDetails)
{
    const API_RevolvedShellData& revolved = elem.shell.u.revolvedShell;
    typeSpecificDetails.Add ("axis", CreateCoordinateSystem3DObjectState (revolved.axisBase));
    typeSpecificDetails.Add ("revolutionAngle", revolved.revolutionAngle);
    typeSpecificDetails.Add ("beginAngle", revolved.begAngle);
    typeSpecificDetails.Add ("slantAngle", revolved.slantAngle);
    typeSpecificDetails.Add ("distortionAngle", revolved.distortionAngle);
    // The direction of the shear in the axis' XY plane, which Archicad keeps with distortionAngle (#3693).
    GS::ObjectState distortionDirection;
    distortionDirection.Add ("x", revolved.distortionVector.x);
    distortionDirection.Add ("y", revolved.distortionVector.y);
    typeSpecificDetails.Add ("distortionDirection", distortionDirection);
    typeSpecificDetails.Add ("segmentType", revolved.segmentType == APIShellBase_SegmentsByArc ? "ByArc" : "ByCircle");
    typeSpecificDetails.Add ("segmentsByCircle", revolved.segmentsByCircle);
    typeSpecificDetails.Add ("segmentsByArc", revolved.segmentsByArc);
    typeSpecificDetails.Add ("segmentedSurfaces", revolved.segmentedSurfaces);

    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (elem.header.guid, &memo, APIMemoMask_Polygon) != NoError) {
        return;
    }
    GS::ObjectState profile;
    if (CreateShellProfileObjectState (revolved.shellShape, memo.shellShapes[0], profile)) {
        typeSpecificDetails.Add ("profile", profile);
    }
}

// The two profiles of a ruled shell, each with its plane, and how they are joined (#2859), with
// the keys CreateShells takes. The profiles are the first and the second shell shape of the memo.
static void AddRuledShellGeometry (const API_Element& elem, GS::ObjectState& typeSpecificDetails)
{
    const API_RuledShellData& ruled = elem.shell.u.ruledShell;
    typeSpecificDetails.Add ("profilePlane", CreateCoordinateSystem3DObjectState (ruled.plane1));
    typeSpecificDetails.Add ("secondProfilePlane", CreateCoordinateSystem3DObjectState (ruled.plane2));
    typeSpecificDetails.Add ("morphingRule", ruled.morphingRule == APIMorphingRule_Smooth ? "Smooth" : "Paired");

    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (elem.header.guid, &memo, APIMemoMask_Polygon) != NoError) {
        return;
    }
    GS::ObjectState profile;
    if (CreateShellProfileObjectState (ruled.shellShape1, memo.shellShapes[0], profile)) {
        typeSpecificDetails.Add ("profile", profile);
    }
    GS::ObjectState secondProfile;
    if (CreateShellProfileObjectState (ruled.shellShape2, memo.shellShapes[1], secondProfile)) {
        typeSpecificDetails.Add ("secondProfile", secondProfile);
    }
}

// The geometry of a shell in the fields CreateShells takes, so it can be read, changed and fed back:
// the base plane of every shell, the profile and extrusion of an extruded shell (#2425), and the
// profiles, axis and angles of revolved and ruled shells (#2859).
static void AddShellGeometry (const API_Element& elem, GS::ObjectState& typeSpecificDetails)
{
    typeSpecificDetails.Add ("basePlane", CreateCoordinateSystem3DObjectState (elem.shell.basePlane));
    typeSpecificDetails.Add ("defaultEdgeType", ShellContourEdgeTypeToString (elem.shell.defEdgeType));
    if (elem.shell.shellClass == API_RevolvedShellID) {
        AddRevolvedShellGeometry (elem, typeSpecificDetails);
        return;
    }
    if (elem.shell.shellClass == API_RuledShellID) {
        AddRuledShellGeometry (elem, typeSpecificDetails);
        return;
    }
    if (elem.shell.shellClass != API_ExtrudedShellID) {
        return;
    }

    const API_ExtrudedShellData& extruded = elem.shell.u.extrudedShell;
    const API_Vector3D& vector = extruded.extrusionVector;
    typeSpecificDetails.Add ("extrusionStart", Create3DCoordinateObjectState (extruded.begC));
    typeSpecificDetails.Add ("extrusionVector", Create3DCoordinateObjectState ({ vector.x, vector.y, vector.z }));
    typeSpecificDetails.Add ("extrusionLength", std::sqrt (vector.x * vector.x + vector.y * vector.y + vector.z * vector.z));
    typeSpecificDetails.Add ("shapePlaneTilt", extruded.shapePlaneTilt);
    typeSpecificDetails.Add ("begPlaneTilt", extruded.begPlaneTilt);
    typeSpecificDetails.Add ("endPlaneTilt", extruded.endPlaneTilt);
    typeSpecificDetails.Add ("slantAngle", extruded.slantAngle);
    typeSpecificDetails.Add ("shapeDirection", Create2DCoordinateObjectState ({ extruded.shapeDirection.x, extruded.shapeDirection.y }));

    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (elem.header.guid, &memo, APIMemoMask_Polygon) != NoError) {
        return;
    }
    GS::ObjectState profile;
    if (CreateShellProfileObjectState (extruded.shellShape, memo.shellShapes[0], profile)) {
        typeSpecificDetails.Add ("profile", profile);
    }
}

// The reference line of a railing (memo.coords from index 1, one vertex per node) with its arcs
// (memo.parcs; API_RailingType has no nArcs, so their number is the size of the handle), the
// height of each generated segment, which can differ from defSegment.height once a segment was
// edited, and the settings of each segment and node that ModifyRailings can change one by one.
static GS::ObjectState CreateRailingVerticalPositionObjectState (const API_RailingVerticalPosData& position);
static void AddRailingRailEndSettings (GS::ObjectState& typeSpecificDetails, const API_RailingRailEndType& railEnd);
static void AddRailingNodeModels (GS::ObjectState& os, const API_RailingNodeType& node);
namespace {
GS::ObjectState CreateRailingPatternEntryObjectState (const API_RailingPatternType& pattern);
GS::HashTable<API_Guid, GS::ObjectState> GetRailingSymbolLibParts (const GS::HashSet<API_Guid>& symbols);
}

// The settings of a railing segment and its top rail, handrail and rail models, of the default segment
// of a railing or of one of its segments, with the same keys.
static void AddRailingSegmentSettings (GS::ObjectState& os, const API_RailingSegmentType& segment)
{
    os.Add ("height", segment.height);
    os.Add ("lateralOffset", segment.yOffset);
    os.Add ("referenceLineLocation", segment.refLineLocation == APIRLL_Left ? "Left" : (segment.refLineLocation == APIRLL_Right ? "Right" : "Center"));
    os.Add ("visible", segment.visible);
    os.Add ("verticalOffset", segment.zOffset);
    os.Add ("slantAngle", segment.slantAngle);
    os.Add ("skewAngle", segment.skewAngle);
    os.Add ("relativeSkewingAngle", segment.relativeSkewingAngle);
    const auto addSymbol = [] (GS::ObjectState& model, const API_Guid& symbol) {
        if (symbol != APINULLGuid) {
            model.Add ("symbolId", APIGuidToString (symbol));
        }
    };
    GS::ObjectState toprail ("visible", segment.defToprail.visible);
    addSymbol (toprail, segment.defToprail.symbID);
    os.Add ("toprailModel", toprail);
    const auto handrailModel = [&] (const API_RailingHandrailType& handrail) {
        GS::ObjectState model ("visible", handrail.visible, "doubleHandrail", handrail.doubleHandrail, "horizontalOffset", handrail.horizontalOffset, "height", handrail.height);
        addSymbol (model, handrail.symbID);
        return model;
    };
    os.Add ("handrailModel", handrailModel (segment.defDefaultHandrail));
    os.Add ("handrailsModel", handrailModel (segment.defHandrails));
    const auto railModel = [&] (const API_RailingRailType& rail) {
        GS::ObjectState model ("visible", rail.visible, "relative", rail.relative, "horizontalOffset", rail.horizontalOffset, "height", rail.height);
        addSymbol (model, rail.symbID);
        return model;
    };
    os.Add ("railModel", railModel (segment.defDefaultRail));
    os.Add ("railsModel", railModel (segment.defRails));
}
static void AddRailingReferenceLineAndSegments (const API_Element& elem, GS::ObjectState& typeSpecificDetails)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    const auto& referenceLine = typeSpecificDetails.AddList<GS::ObjectState> ("referenceLine");
    const auto& referenceLineArcs = typeSpecificDetails.AddList<GS::ObjectState> ("referenceLineArcs");
    const auto& segmentHeights = typeSpecificDetails.AddList<double> ("segmentHeights");
    const auto& segments = typeSpecificDetails.AddList<GS::ObjectState> ("segments");
    const auto& nodes = typeSpecificDetails.AddList<GS::ObjectState> ("nodes");
    if (ACAPI_Element_GetMemo (elem.header.guid, &memo, APIMemoMask_Polygon | APIMemoMask_RailingSegment | APIMemoMask_RailingNode) != NoError) {
        return;
    }
    if (memo.coords != nullptr) {
        const Int32 nCoords = BMGetHandleSize (reinterpret_cast<GSHandle> (memo.coords)) / sizeof (API_Coord) - 1;
        const Int32 nVertices = std::min<Int32> (nCoords, static_cast<Int32> (elem.railing.nVertices));
        for (Int32 i = 1; i <= nVertices; ++i) {
            referenceLine (Create2DCoordinateObjectState ((*memo.coords)[i]));
        }
        // CreateRailingsFromPolyline writes the arcs with indices from 1, as the coords, but
        // ACAPI_Element_GetMemo returns a railing's arcs with indices from 0 (the first node is 0):
        // the arc written as begIndex 2, endIndex 3 (between the 2nd and the 3rd node) read back as
        // begIndex 1, endIndex 2 on Archicad 26 and 28 (#2807). So they are reported as they are, not shifted like the arcs
        // of a polygon (CreatePolyArcObjectState).
        if (memo.parcs != nullptr) {
            const Int32 nArcs = static_cast<Int32> (BMGetHandleSize (reinterpret_cast<GSHandle> (memo.parcs)) / sizeof (API_PolyArc));
            for (Int32 i = 0; i < nArcs; ++i) {
                const API_PolyArc& arc = (*memo.parcs)[i];
                if (arc.begIndex >= 0 && arc.endIndex >= 0 && arc.begIndex < nVertices && arc.endIndex < nVertices && std::abs (arc.arcAngle) > 1e-9) {
                    referenceLineArcs (GS::ObjectState ("begIndex", arc.begIndex, "endIndex", arc.endIndex, "arcAngle", arc.arcAngle));
                }
            }
        }
    }
    // The counts of the element, bounded by what the memo holds.
    if (memo.railingSegments != nullptr) {
        const GSSize nStoredSegments = BMGetPtrSize (reinterpret_cast<GSPtr> (memo.railingSegments)) / sizeof (API_RailingSegmentType);
        for (UInt32 i = 0; i < elem.railing.nSegments && static_cast<GSSize> (i) < nStoredSegments; ++i) {
            const API_RailingSegmentType& segment = memo.railingSegments[i];
            segmentHeights (segment.height);
            GS::ObjectState segmentDetails;
            segmentDetails.Add ("elementId", CreateGuidObjectState (segment.head.guid));
            AddRailingSegmentSettings (segmentDetails, segment);
            segmentDetails.Add ("pattern", CreateRailingPatternEntryObjectState (segment.defPattern));
            segments (segmentDetails);
        }
    }
    if (memo.railingNodes != nullptr) {
        const GSSize nStoredNodes = BMGetPtrSize (reinterpret_cast<GSPtr> (memo.railingNodes)) / sizeof (API_RailingNodeType);
        for (UInt32 i = 0; i < elem.railing.nNodes && static_cast<GSSize> (i) < nStoredNodes; ++i) {
            const API_RailingNodeType& node = memo.railingNodes[i];
            GS::ObjectState nodeDetails;
            nodeDetails.Add ("elementId", CreateGuidObjectState (node.head.guid));
            nodeDetails.Add ("postOffset", node.postOffset);
            nodeDetails.Add ("elevation", node.elevation);
            nodeDetails.Add ("unifyPatterns", node.unifyPatterns);
            nodeDetails.Add ("visible", node.visible);
            nodeDetails.Add ("isStatic", node.isStatic);
            nodeDetails.Add ("tiltedPost", node.tiltedPost);
            nodeDetails.Add ("autoConnectionOffset", node.autoConnectionOffset);
            nodeDetails.Add ("connectionOffset", node.connectionOffset);
            nodeDetails.Add ("endingOffset", node.endingOffset);
            // The post and rail end models the node's posts and rail ends are generated from (#3938).
            GS::ObjectState post ("verticalPosition", CreateRailingVerticalPositionObjectState (node.defPost.verticalPosition));
            if (node.defPost.symbID != APINULLGuid) {
                post.Add ("symbolId", APIGuidToString (node.defPost.symbID));
            }
            nodeDetails.Add ("post", post);
            AddRailingNodeModels (nodeDetails, node);
            nodes (nodeDetails);
        }
    }
}

// The components of a railing (posts, rails, panels, balusters and the rest, #2572): the element
// that owns each one (a node, a segment, a pattern, a baluster set or a rail) and, for the ones
// placed from a library part, that library part. The library part is looked up from the unique
// ID Archicad reports for the component, and left out when it is not in the loaded libraries.
// The owner to report for a railing component. The DevKit documents the node, segment, pattern, baluster
// set or rail as the owner field of a component, but Archicad 29 (build 5101, FRA, checked in Archicad)
// gives the railing itself in that field for every component. The component's immediate parent in its
// hierarchical element is the documented owner there, so it is reported instead of the railing.
static API_Guid GetRailingComponentOwner (const API_Elem_Head& header, const API_Guid& owner)
{
    if (owner != APINULLGuid) {
        API_Elem_Head ownerHead = {};
        ownerHead.guid = owner;
        if (ACAPI_Element_GetHeader (&ownerHead) != NoError || GetElemTypeId (ownerHead) != API_RailingID) {
            return owner;
        }
    }
    const API_HierarchicalOwnerType ownerType = API_ParentHierarchicalOwner;
    API_HierarchicalElemType hierarchicalElemType = API_UnknownElemType;
    API_Guid parentGuid = APINULLGuid;
    if (ACAPI_HierarchicalEditing_GetHierarchicalElementOwner (&header.guid, &ownerType, &hierarchicalElemType, &parentGuid) != NoError ||
        parentGuid == APINULLGuid || parentGuid == header.guid) {
        return owner;
    }
    return parentGuid;
}

static void AddRailingComponentOwnerAndSymbol (GS::ObjectState& typeSpecificDetails, const API_Elem_Head& header, const API_Guid& structOwner, const API_Guid* symbolId)
{
    const API_Guid owner = GetRailingComponentOwner (header, structOwner);
    if (owner != APINULLGuid) {
        typeSpecificDetails.Add ("ownerElementId", CreateGuidObjectState (owner));
        API_Elem_Head ownerHead = {};
        ownerHead.guid = owner;
        if (ACAPI_Element_GetHeader (&ownerHead) == NoError) {
            typeSpecificDetails.Add ("ownerElementType", GetElementTypeNonLocalizedName (GetElemTypeId (ownerHead)));
        }
    }
    if (symbolId == nullptr) {
        return;
    }
    if (*symbolId != APINULLGuid) {
        typeSpecificDetails.Add ("symbolId", APIGuidToString (*symbolId));
    }

    API_Elem_Head elemHead = header;
    char unId[256] = {};
    if (ACAPI_LibraryPart_GetElemLibPartUnId (&elemHead, unId) == NoError && unId[0] != '\0') {
        API_LibPart libPart = {};
        CHTruncate (unId, libPart.ownUnID, sizeof (libPart.ownUnID));
        const GSErrCode err = ACAPI_LibraryPart_Search (&libPart, false, false);
        delete libPart.location;
        if (err == NoError && libPart.index > 0) {
            typeSpecificDetails.Add ("libPart", GS::ObjectState (
                "name", GS::UniString (libPart.docu_UName),
                "parentUnID", CreateGuidObjectState (GS::UnID (libPart.parentUnID).GetMainGuid ()),
                "ownUnID", CreateGuidObjectState (GS::UnID (libPart.ownUnID).GetMainGuid ())));
            return;
        }
    }
    // Archicad gives no library part this way for a placed post or top rail (Archicad 30 INT: their details
    // had a symbolId and no libPart). The symbol is the main GUID of the component's library part, which
    // ModifyRailings takes as symbolId, so the part is found by it, as for the models of a pattern.
    if (*symbolId != APINULLGuid) {
        GS::HashSet<API_Guid> symbols;
        symbols.Add (*symbolId);
        const GS::HashTable<API_Guid, GS::ObjectState> libParts = GetRailingSymbolLibParts (symbols);
        if (libParts.ContainsKey (*symbolId)) {
            typeSpecificDetails.Add ("libPart", libParts[*symbolId]);
        }
    }
}

// A pattern of a railing and the segment it belongs to.
struct RailingPatternOfSegment {
    API_Guid pattern;
    API_Guid segment;
};

// The pattern that owns a railing component (inner post, panel or baluster set), or APINULLGuid when
// its owner is not a pattern (a panel can be owned by the segment itself).
template <typename ComponentType>
static API_Guid GetOwningRailingPattern (const ComponentType& component)
{
    API_Elem_Head ownerHead = {};
    ownerHead.guid = GetRailingComponentOwner (component.head, component.owner);
    if (ownerHead.guid == APINULLGuid || ACAPI_Element_GetHeader (&ownerHead) != NoError || GetElemTypeId (ownerHead) != API_RailingPatternID) {
        return APINULLGuid;
    }
    return ownerHead.guid;
}

template <typename ComponentType>
static void AddOwningRailingPatterns (const ComponentType* components, GS::Array<RailingPatternOfSegment>& patterns, GS::HashSet<API_Guid>& listed)
{
    const GSSize count = components == nullptr ? 0 : BMGetPtrSize (reinterpret_cast<GSPtr> (const_cast<ComponentType*> (components))) / sizeof (ComponentType);
    for (GSSize i = 0; i < count; ++i) {
        const API_Guid patternGuid = GetOwningRailingPattern (components[i]);
        if (patternGuid == APINULLGuid || listed.Contains (patternGuid)) {
            continue;
        }
        listed.Add (patternGuid);
        API_Element pattern = {};
        pattern.header.guid = patternGuid;
        if (ACAPI_Element_Get (&pattern) != NoError) {
            continue;
        }
        patterns.Push ({ patternGuid, GetRailingComponentOwner (pattern.header, pattern.railingPattern.owner) });
    }
}

// The patterns of a railing with their segments. Archicad 29 and 30 (INT; checked in Archicad 30 build 3001, and seen in #3814 on 29.2.1) leave
// them out of the railing's memo: API_ElementMemo::railingPatterns is empty, while the inner posts and
// baluster sets of each segment are owned by a RailingPattern element that can be read. So when the memo
// has no pattern, the patterns are found as the owners of the inner posts, baluster sets and panels of the
// memo, which must have been asked for (APIMemoMask_RailingInnerPost, _RailingBalusterSet, _RailingPanel).
static GS::Array<RailingPatternOfSegment> GetRailingPatternsOfMemo (const API_ElementMemo& memo)
{
    GS::Array<RailingPatternOfSegment> patterns;
    const GSSize nPatterns = memo.railingPatterns == nullptr ? 0 : BMGetPtrSize (reinterpret_cast<GSPtr> (memo.railingPatterns)) / sizeof (API_RailingPatternType);
    for (GSSize i = 0; i < nPatterns; ++i) {
        // The owner field may hold the railing (or nothing) instead of the segment, as it does for the
        // components in Archicad 29; then no segment would list the pattern and its inner posts and
        // baluster sets (#4451), so the pattern's parent in the hierarchy is taken as its segment.
        patterns.Push ({ memo.railingPatterns[i].head.guid, GetRailingComponentOwner (memo.railingPatterns[i].head, memo.railingPatterns[i].owner) });
    }
    if (!patterns.IsEmpty ()) {
        return patterns;
    }
    GS::HashSet<API_Guid> listed;
    AddOwningRailingPatterns (memo.railingInnerPosts, patterns, listed);
    AddOwningRailingPatterns (memo.railingBalusterSets, patterns, listed);
    AddOwningRailingPatterns (memo.railingPanels, patterns, listed);
    return patterns;
}

static GS::ObjectState CreateRailingVerticalPositionObjectState (const API_RailingVerticalPosData& position)
{
    return GS::ObjectState (
        "bottomRailIndex", static_cast<Int32> (position.bottomRailIndex),
        "topRailIndex", static_cast<Int32> (position.topRailIndex));
}

static GS::ObjectState CreateRailingHorizontalPositionObjectState (const API_RailingHorizontalPosData& position)
{
    return GS::ObjectState (
        "position", position.position,
        "isStretchable", position.isStretchable);
}

static GS::ObjectState CreateRailingFrameObjectState (const API_RailingFrameData& frame)
{
    GS::ObjectState os;
    os.Add ("lateralOffset", frame.yOffset);
    os.Add ("topOffset", frame.zTopOffset);
    os.Add ("bottomOffset", frame.zBottomOffset);
    os.Add ("beginOffset", frame.xBeginOffset);
    os.Add ("endOffset", frame.xEndOffset);
    os.Add ("placeIndex", static_cast<Int32> (frame.placeIndex));
    os.Add ("verticalPosition", CreateRailingVerticalPositionObjectState (frame.verticalPosition));
    return os;
}

static GS::ObjectState CreateRailingDistributionObjectState (const API_RailingDistributionData& distribution)
{
    const char* type = "Divisions";
    switch (distribution.type) {
        case APIDT_Divisions:               type = "Divisions"; break;
        case APIDT_PatternLength:           type = "PatternLength"; break;
        case APIDT_BestDivisionByLength:    type = "BestDivisionByLength"; break;
    }
    const char* alignment = "StartWithPattern";
    switch (distribution.alignment) {
        case APIPA_StartWithPattern:        alignment = "StartWithPattern"; break;
        case APIPA_StartFromCenter:         alignment = "StartFromCenter"; break;
        case APIPA_CenterAligned:           alignment = "CenterAligned"; break;
        case APIPA_EndWithPattern:          alignment = "EndWithPattern"; break;
    }
    GS::ObjectState os;
    os.Add ("type", type);
    os.Add ("alignment", alignment);
    os.Add ("length", distribution.length);
    os.Add ("patternAmount", static_cast<Int32> (distribution.patternAmount));
    return os;
}

// The settings of a rail end, of a rail end element or of a rail end model of a railing's default node.
static void AddRailingRailEndSettings (GS::ObjectState& typeSpecificDetails, const API_RailingRailEndType& railEnd)
{
    const char* type = "Extension";
    switch (railEnd.type) {
        case APIRE_Extension:               type = "Extension"; break;
        case APIRE_Curve:                   type = "Curve"; break;
        case APIRE_FullReturn:              type = "FullReturn"; break;
        case APIRE_ConnectWithDuplicate:    type = "ConnectWithDuplicate"; break;
    }
    const char* fixtureConnection = "SegmentPlane";
    switch (railEnd.fixtureConnection) {
        case APIRC_SegmentPlane:            fixtureConnection = "SegmentPlane"; break;
        case APIRC_HorizontalRight:         fixtureConnection = "HorizontalRight"; break;
        case APIRC_HorizontalLeft:          fixtureConnection = "HorizontalLeft"; break;
    }
    const char* secondExtrusionMode = "CustomLength";
    switch (railEnd.secondExtrusionMode) {
        case APIEM_CustomLength:            secondExtrusionMode = "CustomLength"; break;
        case APIEM_ToReferenceLine:         secondExtrusionMode = "ToReferenceLine"; break;
        case APIEM_ToHandrailSibling:       secondExtrusionMode = "ToHandrailSibling"; break;
    }
    typeSpecificDetails.Add ("endType", type);
    typeSpecificDetails.Add ("baseConnection", railEnd.baseConnection == APIBC_Tangential ? "Tangential" : "Horizontal");
    typeSpecificDetails.Add ("firstExtrusionOffset", railEnd.firstExtrusionOffset);
    typeSpecificDetails.Add ("firstExtrusionLength", railEnd.firstExtrusionLength);
    typeSpecificDetails.Add ("filletRadius", railEnd.filletRadius);
    typeSpecificDetails.Add ("fixtureConnection", fixtureConnection);
    typeSpecificDetails.Add ("arcAngleMode", railEnd.arcAngleMode == APIAM_CustomAngle ? "CustomAngle" : "SetToVertical");
    typeSpecificDetails.Add ("arcAngle", railEnd.arcAngle);
    typeSpecificDetails.Add ("arcRadius", railEnd.arcRadius);
    typeSpecificDetails.Add ("secondExtrusionLength", railEnd.secondExtrusionLength);
    typeSpecificDetails.Add ("thirdExtrusionLength", railEnd.thirdExtrusionLength);
    typeSpecificDetails.Add ("secondExtrusionMode", secondExtrusionMode);
    // A rail end element already has its symbolId from AddRailingComponentOwnerAndSymbol; a rail end
    // model of a default node gets it here (#3669).
    if (railEnd.symbID != APINULLGuid && !typeSpecificDetails.Contains ("symbolId")) {
        typeSpecificDetails.Add ("symbolId", APIGuidToString (railEnd.symbID));
    }
    if (railEnd.finishDef.symbID != APINULLGuid) {
        typeSpecificDetails.Add ("finishSymbolId", APIGuidToString (railEnd.finishDef.symbID));
    }
}

static void AddRailingRailEndDetails (GS::ObjectState& typeSpecificDetails, const API_RailingRailEndType& railEnd)
{
    AddRailingComponentOwnerAndSymbol (typeSpecificDetails, railEnd.head, railEnd.owner, &railEnd.symbID);
    AddRailingRailEndSettings (typeSpecificDetails, railEnd);
}

// The settings of a rail connection, of a rail connection element or of a rail connection model of a
// railing's default node.
static void AddRailingRailConnectionSettings (GS::ObjectState& typeSpecificDetails, const API_RailingRailConnectionType& connection)
{
    const char* type = "NoRailConnection";
    switch (connection.type) {
        case APICT_NoRailConnection:        type = "NoRailConnection"; break;
        case APICT_GooseneckRailConnection: type = "GooseneckRailConnection"; break;
        case APICT_DirectRailConnection:    type = "DirectRailConnection"; break;
    }
    typeSpecificDetails.Add ("connectionType", type);
    typeSpecificDetails.Add ("baseConnection", connection.baseConnection == APIBB_Tangential ? "Tangential" : "Horizontal");
    typeSpecificDetails.Add ("railEndOffset", connection.railEndOffset);
    typeSpecificDetails.Add ("railEndFillet", connection.railEndFillet);
    typeSpecificDetails.Add ("firstExtrusionLength", connection.firstExtrusionLength);
    typeSpecificDetails.Add ("secondExtrusionLength", connection.secondExtrusionLength);
    typeSpecificDetails.Add ("horizontalFillet", connection.horizontalFillet);
    typeSpecificDetails.Add ("gooseneckFillet", connection.gooseneckFillet);
    typeSpecificDetails.Add ("gooseneckOffset", connection.gooseneckOffset);
    typeSpecificDetails.Add ("verticalBottomFillet", connection.verticalBottomFillet);
    typeSpecificDetails.Add ("directFillet", connection.directFillet);
    // A rail connection element already has its symbolId from AddRailingComponentOwnerAndSymbol; a
    // rail connection model of a default node gets it here (#3669).
    if (connection.symbID != APINULLGuid && !typeSpecificDetails.Contains ("symbolId")) {
        typeSpecificDetails.Add ("symbolId", APIGuidToString (connection.symbID));
    }
}

// The rail end and rail connection models of a railing node and its number of visible posts, of the default
// node of a railing (#3669) or of one of its nodes (#3938), with the same keys.
static void AddRailingNodeModels (GS::ObjectState& os, const API_RailingNodeType& node)
{
    GS::ObjectState railEnd;
    AddRailingRailEndSettings (railEnd, node.defRailEnd);
    os.Add ("railEnd", railEnd);
    GS::ObjectState railConnection;
    AddRailingRailConnectionSettings (railConnection, node.defRailConnection);
    os.Add ("railConnection", railConnection);
    GS::ObjectState toprailEnd;
    AddRailingRailEndSettings (toprailEnd, node.defToprailEnd);
    os.Add ("toprailEnd", toprailEnd);
    GS::ObjectState toprailConnection;
    AddRailingRailConnectionSettings (toprailConnection, node.defToprailConnection);
    os.Add ("toprailConnection", toprailConnection);
    GS::Array<GS::ObjectState> handrailConnections;
    for (const API_RailingRailConnectionType& handrailConnection : node.defHandrailConnection) {
        GS::ObjectState handrailConnectionOs;
        AddRailingRailConnectionSettings (handrailConnectionOs, handrailConnection);
        handrailConnections.Push (handrailConnectionOs);
    }
    os.Add ("handrailConnections", handrailConnections);
    GS::Array<GS::ObjectState> handrailEnds;
    for (const API_RailingRailEndType& handrailEnd : node.defHandrailEnd) {
        GS::ObjectState handrailEndOs;
        AddRailingRailEndSettings (handrailEndOs, handrailEnd);
        handrailEnds.Push (handrailEndOs);
    }
    os.Add ("handrailEnds", handrailEnds);
    os.Add ("visiblePostNum", static_cast<Int32> (node.visiblePostNum));
}

// The default node of a railing (API_RailingType::defNode), the model Archicad makes the nodes of the
// railing from, with its settings, its post model and its rail end and rail connection models (#3669).
static GS::ObjectState CreateRailingDefaultNodeObjectState (const API_RailingType& railing)
{
    GS::ObjectState os;
    os.Add ("visible", railing.defNode.visible);
    os.Add ("unifyPatterns", railing.defNode.unifyPatterns);
    os.Add ("isStatic", railing.defNode.isStatic);
    os.Add ("postOffset", railing.defNode.postOffset);
    os.Add ("elevation", railing.defNode.elevation);
    os.Add ("tiltedPost", railing.defNode.tiltedPost);
    os.Add ("autoConnectionOffset", railing.defNode.autoConnectionOffset);
    os.Add ("connectionOffset", railing.defNode.connectionOffset);
    os.Add ("endingOffset", railing.defNode.endingOffset);
    GS::ObjectState post ("verticalPosition", CreateRailingVerticalPositionObjectState (railing.defNode.defPost.verticalPosition));
    if (railing.defNode.defPost.symbID != APINULLGuid) {
        post.Add ("symbolId", APIGuidToString (railing.defNode.defPost.symbID));
    }
    os.Add ("post", post);
    AddRailingNodeModels (os, railing.defNode);
    return os;
}

static void AddRailingRailConnectionDetails (GS::ObjectState& typeSpecificDetails, const API_RailingRailConnectionType& connection)
{
    AddRailingComponentOwnerAndSymbol (typeSpecificDetails, connection.head, connection.owner, &connection.symbID);
    AddRailingRailConnectionSettings (typeSpecificDetails, connection);
}

// The fields of GetDetailsOfElements requested through additionalFields. Each one is left out
// when Archicad reports an error or nothing for the element (e.g. libraryPartUnId on a wall),
// so a field the element type does not have never turns the whole entry into an error.
static void AddAdditionalElementDetails (GS::ObjectState& os, const API_Elem_Head& header, const GS::Array<GS::UniString>& additionalFields)
{
    if (additionalFields.Contains (GS::UniString ("infoString"))) {
        GS::UniString infoString;
        if (ACAPI_Element_GetElementInfoString (&header.guid, &infoString) == NoError) {
            os.Add ("infoString", infoString);
        }
    }
    if (additionalFields.Contains (GS::UniString ("compoundInfoString"))) {
        GS::UniString compoundInfoString;
        if (ACAPI_Element_GetCompoundInfoString (&header.guid, &compoundInfoString) == NoError && !compoundInfoString.IsEmpty ()) {
            os.Add ("compoundInfoString", compoundInfoString);
        }
    }
    if (additionalFields.Contains (GS::UniString ("libraryPartUnId"))) {
        API_Elem_Head elemHead = header;
        char unId[256] = {};
        if (ACAPI_LibraryPart_GetElemLibPartUnId (&elemHead, unId) == NoError && unId[0] != '\0') {
            os.Add ("libraryPartUnId", GS::UniString (unId));
        }
    }
    if (additionalFields.Contains (GS::UniString ("creatorToolUnId"))) {
        API_Elem_Head elemHead = header;
        char unId[256] = {};
        if (ACAPI_Element_GetElemCreatorToolUnId (&elemHead, unId) == NoError && unId[0] != '\0') {
            os.Add ("creatorToolUnId", GS::UniString (unId));
        }
    }
}

static GSErrCode ChangeToContainingDatabase (const API_Guid& elemGuid, API_DatabaseInfo& currentDatabase);
static GS::Optional<GS::UniString> GetOtherDatabaseOfElement (const API_Guid& elemGuid);

GS::ObjectState GetDetailsOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    // Only an absent "elements" means the whole project; an empty list stays empty.
    const bool hasElementsParam = parameters.Get ("elements", elements);

    GS::Array<GS::UniString> fields;
    const bool filterFields = parameters.Get ("fields", fields) && !fields.IsEmpty ();
    const auto isFieldRequested = [&] (const char* fieldName) {
        return !filterFields || fields.Contains (GS::UniString (fieldName));
    };

    // The elementId tells which element an entry is when elements is omitted; otherwise the
    // position of the entry does, so it is added only when asked for (earlier responses stay the same).
    const bool addElementId = !hasElementsParam || (filterFields && fields.Contains (GS::UniString ("elementId")));

    ElementTypeFloorLayerFilter filter;
    const GS::ObjectState* filterObj = parameters.Get ("filter");
    if (filterObj != nullptr) {
        const auto filterError = filter.Read (*filterObj);
        if (filterError.HasValue ()) {
            return CreateErrorResponse (APIERR_BADPARS, "filter: " + filterError.Get ());
        }
    }
    const auto matchesFilter = [&] (const API_Elem_Head& header) {
        return filterObj == nullptr || filter.Matches (header);
    };

    API_ElemFilterFlags queryFlags = APIFilt_None;
    bool includeSubElemObjects = false;
    GS::Array<GS::UniString> queryFilters;
    if (parameters.Get ("filters", queryFilters)) {
        if (hasElementsParam) {
            return CreateErrorResponse (APIERR_BADPARS, "filters is only used without elements: it chooses the elements of the query.");
        }
        for (const GS::UniString& queryFilter : queryFilters) {
            if (queryFilter == "IncludeSubElemObjects") {
                includeSubElemObjects = true;
            } else {
                queryFlags |= ConvertFilterStringToFlag (queryFilter);
            }
        }
    }
    // Objects that belong to another element (zone stamps, the parts of stairs and railings) are left out
    // of the query by Archicad's own filter, as the listing commands leave them out.
    const API_ElemFilterFlags objectQueryFlags = includeSubElemObjects ? queryFlags : (queryFlags | APIFilt_IsIndependent);

    GS::Array<API_Guid> elementGuids;
    if (hasElementsParam) {
        elementGuids.SetCapacity (elements.GetSize ());
        for (const GS::ObjectState& element : elements) {
            const GS::ObjectState* elementId = element.Get ("elementId");
            if (elementId != nullptr) {
                elementGuids.Push (GetGuidFromObjectState (*elementId));
            } else {
                elementGuids.Push (APINULLGuid);
            }
        }
    } else if (!filter.types.IsEmpty ()) {
        for (const API_ElemTypeID typeId : filter.types) {
            GS::Array<API_Guid> typeGuids;
            if (ACAPI_Element_GetElemList (typeId, &typeGuids, typeId == API_ObjectID ? objectQueryFlags : queryFlags) == NoError) {
                elementGuids.Append (typeGuids);
            }
        }
    } else {
        ACAPI_Element_GetElemList (API_ZombieElemID, &elementGuids, objectQueryFlags);
    }

    GS::Array<GS::UniString> additionalFields;
    parameters.Get ("additionalFields", additionalFields);

    // With readFromOtherDatabases an element of another database is read in its own database
    // (#2791), which is made the current one the way Get3DBoundingBoxes does it, without opening
    // a window; the starting database is put back when the command returns.
    bool readFromOtherDatabases = false;
    parameters.Get ("readFromOtherDatabases", readFromOtherDatabases);
    API_DatabaseInfo startingDatabase = {};
    if (readFromOtherDatabases) {
        const GSErrCode databaseErr = ACAPI_Database_GetCurrentDatabase (&startingDatabase);
        if (databaseErr != NoError) {
            return CreateErrorResponse (databaseErr, "Failed to get the current database.");
        }
    }
    API_DatabaseInfo currentDatabase = startingDatabase;
    const GS::OnExit restoreDatabase ([&] () {
        if (readFromOtherDatabases) {
            ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
        }
    });

    GS::ObjectState response;
    const auto& detailsOfElements = response.AddList<GS::ObjectState> ("detailsOfElements");

    const Stories stories = GetStories ();

    CommandProgress progress ("Element details", static_cast<UInt32> (elementGuids.GetSize ()));
    UInt32 done = 0;
    for (const API_Guid& guid : elementGuids) {
        if (!progress.Step (done++)) {
            break;
        }
        if (guid == APINULLGuid) {
            if (hasElementsParam) {
                detailsOfElements (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            }
            continue;
        }

        API_Element elem = {};
        elem.header.guid = guid;
        GSErrCode err = ACAPI_Element_Get (&elem);

        if (err == APIERR_BADID && readFromOtherDatabases && ChangeToContainingDatabase (guid, currentDatabase) == NoError) {
            // Now in the element's own database, so it is read again from there. When that
            // database was already the current one, the read fails the same way as before.
            elem = {};
            elem.header.guid = guid;
            err = ACAPI_Element_Get (&elem);
        }

        if (err == APIERR_BADID) {
            // Not in the current database: an element of another database (a layout, a section,
            // a worksheet ...) can still be read from anywhere, but only its header is reported.
            API_Element elemFromAnywhere = {};
            elemFromAnywhere.header.guid = elem.header.guid;
            if (ACAPI_Element_GetElementFromAnywhere (&elemFromAnywhere.header.guid, &elemFromAnywhere) == NoError) {
                const API_Elem_Head& header = elemFromAnywhere.header;
                if (!matchesFilter (header)) {
                    detailsOfElements (CreateErrorResponse (APIERR_BADPARS, "The element does not match the filter (element guid: \"" + APIGuidToString (header.guid) + "\")"));
                    continue;
                }
                GS::ObjectState detailsOfElement;
                if (addElementId) {
                    detailsOfElement.Add ("elementId", CreateGuidObjectState (header.guid));
                }
                if (isFieldRequested ("type")) {
                    detailsOfElement.Add ("type", GetElementTypeNonLocalizedName (header, GetElemTypeId (header)));
                }
                if (isFieldRequested ("floorIndex")) {
                    detailsOfElement.Add ("floorIndex", header.floorInd);
                }
                if (isFieldRequested ("layerIndex")) {
                    detailsOfElement.Add ("layerIndex", GetAttributeIndex (header.layer));
                }
                if (isFieldRequested ("drawIndex")) {
                    detailsOfElement.Add ("drawIndex", static_cast<short> (header.drwIndex));
                }
                if (isFieldRequested ("hotlinkId") && header.hotlinkGuid != APINULLGuid) {
                    detailsOfElement.Add ("hotlinkId", CreateGuidObjectState (header.hotlinkGuid));
                }
                detailsOfElement.Add ("fromOtherDatabase", true);
                detailsOfElements (detailsOfElement);
                continue;
            }
        }

        if (err != NoError) {
            if (hasElementsParam) {
                detailsOfElements (CreateErrorResponse (err, "Failed to get the details of element (element guid: \"" + APIGuidToString (elem.header.guid) + "\")"));
            }
            continue;
        }

        const API_ElemTypeID typeID = GetElemTypeIdOfElement (elem);

        if (!matchesFilter (elem.header)) {
            // A listed element keeps its place in the response, so the entries still line up with 'elements'.
            if (hasElementsParam) {
                detailsOfElements (CreateErrorResponse (APIERR_BADPARS, "The element does not match the filter (element guid: \"" + APIGuidToString (elem.header.guid) + "\")"));
            }
            continue;
        }

        GS::ObjectState detailsOfElement;

        if (addElementId) {
            detailsOfElement.Add ("elementId", CreateGuidObjectState (elem.header.guid));
        }
        if (isFieldRequested ("type")) {
            detailsOfElement.Add ("type", GetElementTypeNonLocalizedName (elem.header, typeID));
        }
        if (isFieldRequested ("floorIndex")) {
            detailsOfElement.Add ("floorIndex", elem.header.floorInd);
        }
        if (isFieldRequested ("layerIndex")) {
            detailsOfElement.Add ("layerIndex", GetAttributeIndex (elem.header.layer));
        }
        if (isFieldRequested ("drawIndex")) {
            detailsOfElement.Add ("drawIndex", static_cast<short> (elem.header.drwIndex));
        }
        if (isFieldRequested ("hotlinkId") && elem.header.hotlinkGuid != APINULLGuid) {
            detailsOfElement.Add ("hotlinkId", CreateGuidObjectState (elem.header.hotlinkGuid));
        }

        if (isFieldRequested ("id")) {
            // Read the way ChangeElementId writes and checks it.
            GS::UniString elementId;
            GetElementId (elem.header.guid, elementId);
            detailsOfElement.Add ("id", elementId);
        }

        if (!additionalFields.IsEmpty ()) {
            AddAdditionalElementDetails (detailsOfElement, elem.header, additionalFields);
        }

        if (!isFieldRequested ("details")) {
            if (isFieldRequested ("floorPlanPolygons") && CanHaveFloorPlanCutFill (typeID)) {
                AddFloorPlanPolygonsIfAvailable (elem.header.guid, detailsOfElement);
            }
            detailsOfElements (detailsOfElement);
            continue;
        }

        GS::ObjectState typeSpecificDetails;

        switch (typeID) {
            case API_WallID:
                switch (elem.wall.type) {
                    case APIWtyp_Normal:
                        typeSpecificDetails.Add ("geometryType", "Straight");
                        typeSpecificDetails.Add ("arcAngle", elem.wall.angle);
                        break;
                    case APIWtyp_Trapez:
                        typeSpecificDetails.Add ("geometryType", "Trapezoid");
                        break;
                    case APIWtyp_Poly:
                        {
                            typeSpecificDetails.Add ("geometryType", "Polygonal");
                            AddPolygonFromMemoCoords (elem.header.guid, typeSpecificDetails, "polygonOutline", "polygonArcs");
                            break;
                        }
                }
                typeSpecificDetails.Add ("structureType", StructureTypeToString (elem.wall.modelElemStructureType));
                typeSpecificDetails.Add ("zCoordinate", GetZPos (elem.header.floorInd, elem.wall.bottomOffset, stories));
                typeSpecificDetails.Add ("begCoordinate", Create2DCoordinateObjectState (elem.wall.begC));
                typeSpecificDetails.Add ("endCoordinate", Create2DCoordinateObjectState (elem.wall.endC));
                typeSpecificDetails.Add ("height", elem.wall.height);
                typeSpecificDetails.Add ("bottomOffset", elem.wall.bottomOffset);
                typeSpecificDetails.Add ("offset", elem.wall.offset);
                typeSpecificDetails.Add ("flipped", elem.wall.flipped);
                if (elem.wall.type == APIWtyp_Poly) {
                    typeSpecificDetails.Add ("begThickness", 0);
                    typeSpecificDetails.Add ("endThickness", 0);
                } else {
                    typeSpecificDetails.Add ("begThickness", elem.wall.thickness);
                    typeSpecificDetails.Add ("endThickness", elem.wall.thickness1);
                }
                // StructureTypeToString reads any other value as Basic.
                if (elem.wall.modelElemStructureType == API_CompositeStructure) {
                    typeSpecificDetails.Add ("compositeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_CompWallID, elem.wall.composite)));
                } else if (elem.wall.modelElemStructureType == API_ProfileStructure) {
                    typeSpecificDetails.Add ("profileId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_ProfileID, elem.wall.profileAttr)));
                } else {
                    typeSpecificDetails.Add ("buildingMaterialId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_BuildingMaterialID, elem.wall.buildingMaterial)));
                }
                typeSpecificDetails.Add ("referenceLineLocation", WallReferenceLineLocationToString (elem.wall.referenceLineLocation));
                {
                    const char* profileTypeStr = "Normal";
                    if (elem.wall.profileType == APISect_Slanted) {
                        profileTypeStr = "Slanted";
                    } else if (elem.wall.profileType == APISect_Trapez) {
                        profileTypeStr = "Trapez";
                    } else if (elem.wall.profileType == APISect_Poly) {
                        profileTypeStr = "Poly";
                    }
                    typeSpecificDetails.Add ("profileType", profileTypeStr);
                }
                typeSpecificDetails.Add ("slantAlpha", elem.wall.slantAlpha);
                typeSpecificDetails.Add ("slantBeta", elem.wall.slantBeta);
                typeSpecificDetails.Add ("topOffset", elem.wall.topOffset);
                typeSpecificDetails.Add ("relativeTopStory", elem.wall.relativeTopStory);
                typeSpecificDetails.Add ("zoneRel", ZoneRelToString (elem.wall.zoneRel));
                typeSpecificDetails.Add ("visibility", CreateStoryVisibilityObjectState (elem.wall.visibility));
                typeSpecificDetails.Add ("isAutoOnStoryVisibility", elem.wall.isAutoOnStoryVisibility);
                typeSpecificDetails.Add ("referenceMaterial", CreateOverriddenMaterialObjectState (elem.wall.refMat));
                typeSpecificDetails.Add ("oppositeMaterial", CreateOverriddenMaterialObjectState (elem.wall.oppMat));
                typeSpecificDetails.Add ("sideMaterial", CreateOverriddenMaterialObjectState (elem.wall.sidMat));
#ifdef ServerMainVers_2700
                typeSpecificDetails.Add ("cutFillPen", CreateOverriddenPenObjectState (elem.wall.cutFillPen));
                typeSpecificDetails.Add ("cutFillBackgroundPen", CreateOverriddenPenObjectState (elem.wall.cutFillBackgroundPen));
#else
                typeSpecificDetails.Add ("cutFillPen", GS::ObjectState ("overridden", false));
                typeSpecificDetails.Add ("cutFillBackgroundPen", GS::ObjectState ("overridden", false));
#endif
                typeSpecificDetails.Add ("contourPen", (Int32) elem.wall.contPen);
                typeSpecificDetails.Add ("contourPen3D", (Int32) elem.wall.contPen3D);
                if (elem.wall.contLtype != APIInvalidAttributeIndex) {
                    typeSpecificDetails.Add ("contourLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.wall.contLtype)));
                }
                if (elem.wall.belowViewLineType != APIInvalidAttributeIndex) {
                    typeSpecificDetails.Add ("belowViewLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.wall.belowViewLineType)));
                }
                typeSpecificDetails.Add ("aboveViewLinePen", (Int32) elem.wall.aboveViewLinePen);
                if (elem.wall.aboveViewLineType != APIInvalidAttributeIndex) {
                    typeSpecificDetails.Add ("aboveViewLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.wall.aboveViewLineType)));
                }
                typeSpecificDetails.Add ("displayOption", ElemDisplayOptionToString (elem.wall.displayOption));
                typeSpecificDetails.Add ("viewDepthLimitation", ViewDepthLimitationToString (elem.wall.viewDepthLimitation));
                typeSpecificDetails.Add ("connectionPriority", (Int32) elem.wall.wallConnPriority);
                typeSpecificDetails.Add ("useCompositePriority", elem.wall.useCompositePriority);
                typeSpecificDetails.Add ("junctionSequence", elem.wall.sequence);
                {
                    GS::ObjectState linkOS;
                    linkOS.Add ("homeStoryDifference", (Int32) elem.wall.linkToSettings.homeStoryDifference);
                    linkOS.Add ("newCreationMode", elem.wall.linkToSettings.newCreationMode);
                    typeSpecificDetails.Add ("linkToSettings", linkOS);
                }
                typeSpecificDetails.Add ("inheritEndSurface", elem.wall.inheritEndSurface);
                typeSpecificDetails.Add ("alignTexture", elem.wall.alignTexture);
                typeSpecificDetails.Add ("offsetFromOutside", elem.wall.offsetFromOutside);
                typeSpecificDetails.Add ("polyCanChange", elem.wall.polyCanChange);
                typeSpecificDetails.Add ("materialsChained", elem.wall.materialsChained);
                typeSpecificDetails.Add ("logHeight", elem.wall.logHeight);
                {
                    GS::ObjectState logDetailsOS;
                    logDetailsOS.Add ("startWithHalfLog", (elem.wall.beamFlags & APIWBeam_HalfLog) != 0);
                    logDetailsOS.Add ("squareLogs", (elem.wall.beamFlags & APIWBeam_QuadricLog) != 0);
                    logDetailsOS.Add ("roundedOnRightSide", (elem.wall.beamFlags & APIWBeam_RightLog) != 0);
                    logDetailsOS.Add ("roundedOnLeftSide", (elem.wall.beamFlags & APIWBeam_LeftLog) != 0);
                    logDetailsOS.Add ("radiusFromOppositeSide", (elem.wall.beamFlags & APIWBeam_Stretched) != 0);
                    logDetailsOS.Add ("referenceSideSurfaceOnHorizontalEdges", (elem.wall.beamFlags & APIWBeam_RefMater) != 0);
                    logDetailsOS.Add ("oppositeSideSurfaceOnHorizontalEdges", (elem.wall.beamFlags & APIWBeam_OppMater) != 0);
                    typeSpecificDetails.Add ("logDetails", logDetailsOS);
                }
                typeSpecificDetails.Add ("hasWindow", elem.wall.hasWindow);
                typeSpecificDetails.Add ("hasDoor", elem.wall.hasDoor);
                break;

            case API_BeamID: {
                typeSpecificDetails.Add ("zCoordinate", GetZPos (elem.header.floorInd, elem.beam.level, stories));
                typeSpecificDetails.Add ("begCoordinate", Create2DCoordinateObjectState (elem.beam.begC));
                typeSpecificDetails.Add ("endCoordinate", Create2DCoordinateObjectState (elem.beam.endC));
                typeSpecificDetails.Add ("level", elem.beam.level);
                typeSpecificDetails.Add ("offset", elem.beam.offset);
                typeSpecificDetails.Add ("slantAngle", elem.beam.slantAngle);
                typeSpecificDetails.Add ("arcAngle", elem.beam.curveAngle);
                typeSpecificDetails.Add ("verticalCurveHeight", elem.beam.verticalCurveHeight);
                const char* beamShapeStr = "Straight";
                if (elem.beam.beamShape == API_HorizontallyCurvedBeam) {
                    beamShapeStr = "HorizontallyCurved";
                } else if (elem.beam.beamShape == API_VerticallyCurvedBeam) {
                    beamShapeStr = "VerticallyCurved";
                }
                typeSpecificDetails.Add ("beamShape", beamShapeStr);
                typeSpecificDetails.Add ("isSlanted", elem.beam.isSlanted);
                typeSpecificDetails.Add ("isFlipped", elem.beam.isFlipped);
                typeSpecificDetails.Add ("profileAngle", elem.beam.profileAngle);
                typeSpecificDetails.Add ("anchorPoint", AnchorIdToString (static_cast<API_AnchorID> (elem.beam.anchorPoint)));
                // The junction sequence (read only: Archicad does not keep a written value as given) and
                // the home story link (#3693).
                typeSpecificDetails.Add ("junctionSequence", elem.beam.sequence);
                typeSpecificDetails.Add ("linkToSettings", CreateLinkToSettingsObjectState (elem.beam.linkToSettings));
                // The floor plan display settings, under the names ModifyBeams takes (#2529).
                typeSpecificDetails.Add ("visibility", CreateStoryVisibilityObjectState (elem.beam.visibility));
                typeSpecificDetails.Add ("isAutoOnStoryVisibility", elem.beam.isAutoOnStoryVisibility);
                typeSpecificDetails.Add ("displayOption", ElemDisplayOptionToString (elem.beam.displayOption));
                typeSpecificDetails.Add ("viewDepthLimitation", ViewDepthLimitationToString (elem.beam.viewDepthLimitation));
                typeSpecificDetails.Add ("uncutProjectionMode", ElemProjectionModeToString (elem.beam.uncutProjectionMode));
                typeSpecificDetails.Add ("overheadProjectionMode", ElemProjectionModeToString (elem.beam.overheadProjectionMode));
                typeSpecificDetails.Add ("showContourLines", BeamVisibleLinesToString (elem.beam.showContourLines));
                typeSpecificDetails.Add ("showReferenceAxis", BeamVisibleLinesToString (elem.beam.showReferenceAxis));
                typeSpecificDetails.Add ("cutContourLinePen", (Int32) elem.beam.cutContourLinePen);
                AddLineTypeIdIfValid (typeSpecificDetails, "cutContourLineTypeId", elem.beam.cutContourLineType);
                typeSpecificDetails.Add ("belowViewLinePen", (Int32) elem.beam.belowViewLinePen);
                AddLineTypeIdIfValid (typeSpecificDetails, "belowViewLineTypeId", elem.beam.belowViewLineType);
                typeSpecificDetails.Add ("aboveViewLinePen", (Int32) elem.beam.aboveViewLinePen);
                AddLineTypeIdIfValid (typeSpecificDetails, "aboveViewLineTypeId", elem.beam.aboveViewLineType);
                typeSpecificDetails.Add ("hiddenLinePen", (Int32) elem.beam.hiddenLinePen);
                AddLineTypeIdIfValid (typeSpecificDetails, "hiddenLineTypeId", elem.beam.hiddenLineType);
                typeSpecificDetails.Add ("referenceLinePen", (Int32) elem.beam.refPen);
                AddLineTypeIdIfValid (typeSpecificDetails, "referenceLineTypeId", elem.beam.refLtype);
#ifdef ServerMainVers_2700
                typeSpecificDetails.Add ("cutFillPen", CreateOverriddenPenObjectState (elem.beam.cutFillPen));
                typeSpecificDetails.Add ("cutFillBackgroundPen", CreateOverriddenPenObjectState (elem.beam.cutFillBackgroundPen));
#else
                typeSpecificDetails.Add ("cutFillPen", GS::ObjectState ("overridden", false));
                typeSpecificDetails.Add ("cutFillBackgroundPen", GS::ObjectState ("overridden", false));
#endif
                typeSpecificDetails.Add ("coverFill", CreateCoverFillObjectState (
                    elem.beam.useCoverFill, elem.beam.useCoverFillFromSurface, elem.beam.coverFillOrientationComesFrom3D,
                    elem.beam.coverFillType, elem.beam.coverFillForegroundPen, elem.beam.coverFillBackgroundPen,
                    elem.beam.coverFillTransformationType, elem.beam.coverFillTransformation));
                AddBeamHolesFromMemo (elem.header.guid, typeSpecificDetails, "holes");
                typeSpecificDetails.Add ("holeDefaults", CreateBeamHoleDefaultsObjectState (elem.beam));
                AddBeamSectionFromMemo (elem.header.guid, typeSpecificDetails);
                AddEndCutsFromMemo (elem.header.guid, typeSpecificDetails);
                AddBeamSegmentSurfacesFromMemo (elem.header.guid, typeSpecificDetails);
            } break;

            case API_BeamSegmentID: {
                const API_AssemblySegmentData& segment = elem.beamSegment.assemblySegmentData;
                if (elem.beamSegment.owner != APINULLGuid) {
                    typeSpecificDetails.Add ("ownerElementId", CreateGuidObjectState (elem.beamSegment.owner));
                }
                typeSpecificDetails.Add ("structureType", StructureTypeToString (segment.modelElemStructureType));
                typeSpecificDetails.Add ("width", segment.nominalWidth);
                typeSpecificDetails.Add ("height", segment.nominalHeight);
                typeSpecificDetails.Add ("isWidthAndHeightLinked", segment.isWidthAndHeightLinked);
                typeSpecificDetails.Add ("circleBased", segment.circleBased);
                if (segment.modelElemStructureType == API_BasicStructure) {
                    typeSpecificDetails.Add ("buildingMaterialId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_BuildingMaterialID, segment.buildingMaterial)));
                } else if (segment.modelElemStructureType == API_ProfileStructure) {
                    typeSpecificDetails.Add ("profileId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_ProfileID, segment.profileAttr)));
                }
                typeSpecificDetails.Add ("isHomogeneous", segment.isHomogeneous);
                typeSpecificDetails.Add ("endWidth", segment.endWidth);
                typeSpecificDetails.Add ("endHeight", segment.endHeight);
                typeSpecificDetails.Add ("isEndWidthAndHeightLinked", segment.isEndWidthAndHeightLinked);
                typeSpecificDetails.Add ("relativeHomeStoryLevel", segment.relativeHomeStoryLevel);
                AddBeamSegmentIndexAndLength (elem.beamSegment, typeSpecificDetails);
            } break;

            case API_SlabID:
                typeSpecificDetails.Add ("structureType", StructureTypeToString (elem.slab.modelElemStructureType));
                typeSpecificDetails.Add ("thickness", elem.slab.thickness);
                typeSpecificDetails.Add ("level", elem.slab.level);
                typeSpecificDetails.Add ("offsetFromTop", elem.slab.offsetFromTop);
                typeSpecificDetails.Add ("zCoordinate", GetZPos (elem.header.floorInd, elem.slab.level, stories));
                typeSpecificDetails.Add ("referencePlaneLocation", SlabReferencePlaneLocationToString (elem.slab.referencePlaneLocation));
                if (elem.slab.modelElemStructureType == API_CompositeStructure) {
                    typeSpecificDetails.Add ("compositeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_CompWallID, elem.slab.composite)));
                } else {
                    typeSpecificDetails.Add ("buildingMaterialId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_BuildingMaterialID, elem.slab.buildingMaterial)));
                }
                typeSpecificDetails.Add ("topMaterial", CreateOverriddenMaterialObjectState (elem.slab.topMat));
                typeSpecificDetails.Add ("sideMaterial", CreateOverriddenMaterialObjectState (elem.slab.sideMat));
                typeSpecificDetails.Add ("bottomMaterial", CreateOverriddenMaterialObjectState (elem.slab.botMat));
#ifdef ServerMainVers_2700
                typeSpecificDetails.Add ("cutFillPen", CreateOverriddenPenObjectState (elem.slab.cutFillPen));
                typeSpecificDetails.Add ("cutFillBackgroundPen", CreateOverriddenPenObjectState (elem.slab.cutFillBackgroundPen));
#else
                typeSpecificDetails.Add ("cutFillPen", GS::ObjectState ("overridden", false));
                typeSpecificDetails.Add ("cutFillBackgroundPen", GS::ObjectState ("overridden", false));
#endif
                {
                    GS::ObjectState floorFillOs;
                    floorFillOs.Add ("use", elem.slab.useFloorFill);
                    floorFillOs.Add ("foregroundPen", elem.slab.floorFillPen);
                    floorFillOs.Add ("backgroundPen", elem.slab.floorFillBGPen);
                    floorFillOs.Add ("fillId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_FilltypeID, elem.slab.floorFillInd)));
                    floorFillOs.Add ("use3DHatching", elem.slab.use3DHatching);
                    floorFillOs.Add ("orientation", CreateHatchOrientationObjectState (elem.slab.hatchOrientation));
                    typeSpecificDetails.Add ("floorFill", floorFillOs);
                }
                // The floor plan and section display (#2561), with the Wall's and the Roof's key
                // names, so CreateSlabs and ModifySlabs take back what is read here.
                typeSpecificDetails.Add ("materialsChained", elem.slab.materialsChained);
                typeSpecificDetails.Add ("contourPen", (Int32) elem.slab.pen);
                if (elem.slab.ltypeInd != APIInvalidAttributeIndex) {
                    typeSpecificDetails.Add ("contourLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.slab.ltypeInd)));
                }
                typeSpecificDetails.Add ("sectionContourPen", (Int32) elem.slab.sectContPen);
                if (elem.slab.sectContLtype != APIInvalidAttributeIndex) {
                    typeSpecificDetails.Add ("sectionContourLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.slab.sectContLtype)));
                }
                typeSpecificDetails.Add ("hiddenContourLinePen", (Int32) elem.slab.hiddenContourLinePen);
                if (elem.slab.hiddenContourLineType != APIInvalidAttributeIndex) {
                    typeSpecificDetails.Add ("hiddenContourLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.slab.hiddenContourLineType)));
                }
#ifdef ServerMainVers_2900
                typeSpecificDetails.Add ("isAutoOnStoryVisibility", elem.slab.isAutoOnStoryVisibility);
#endif
                typeSpecificDetails.Add ("visibility", CreateStoryVisibilityObjectState (elem.slab.visibilityCont));
                typeSpecificDetails.Add ("fillVisibility", CreateStoryVisibilityObjectState (elem.slab.visibilityFill));
                {
                    GS::ObjectState linkOS;
                    linkOS.Add ("homeStoryDifference", (Int32) elem.slab.linkToSettings.homeStoryDifference);
                    linkOS.Add ("newCreationMode", elem.slab.linkToSettings.newCreationMode);
                    typeSpecificDetails.Add ("linkToSettings", linkOS);
                }
                AddPolygonWithHolesFromMemoCoords (elem.header.guid, typeSpecificDetails, "polygonOutline", "polygonArcs", "holes", "polygonOutline", "polygonArcs");
                AddEdgeSideMaterialsFromMemo (elem.header.guid, typeSpecificDetails);
                AddEdgeTrimsFromMemo (elem.header.guid, typeSpecificDetails);
                break;

            case API_ZoneID:
                typeSpecificDetails.Add ("name", GS::UniString (elem.zone.roomName));
                typeSpecificDetails.Add ("numberStr", GS::UniString (elem.zone.roomNoStr));
                typeSpecificDetails.Add ("categoryAttributeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_ZoneCatID, elem.zone.catInd)));
                typeSpecificDetails.Add ("stampPosition", Create2DCoordinateObjectState (elem.zone.pos));
                typeSpecificDetails.Add ("stampAngle", elem.zone.stampAngle);
                typeSpecificDetails.Add ("fixedStampAngle", elem.zone.fixedAngle);
                typeSpecificDetails.Add ("isManual", elem.zone.manual);
                if (!elem.zone.manual) {
                    // The point an automatic zone was placed from (CreateZones geometry.referencePosition);
                    // the stamp is often moved away from it, so it is the only way to recreate the zone as it was.
                    typeSpecificDetails.Add ("referencePosition", Create2DCoordinateObjectState (elem.zone.refPos));
                    // refLineFlag: surrounded by the walls' reference lines, not their side lines; it tells
                    // whether polygonDisplay has an effect (#2631).
                    typeSpecificDetails.Add ("boundaryMethod", GS::UniString (elem.zone.refLineFlag ? "ReferenceLine" : "InnerEdge"));
                }
                typeSpecificDetails.Add ("zCoordinate", GetZPos (elem.header.floorInd, elem.zone.roomBaseLev, stories));
                AddZoneContourAndCoverFill (elem.zone, typeSpecificDetails);
                AddZoneSurface (elem.zone, typeSpecificDetails);
                AddZoneDisplayStampPenAndReduction (elem.zone, typeSpecificDetails);
                typeSpecificDetails.Add ("height", elem.zone.roomHeight);
                typeSpecificDetails.Add ("bottomOffset", elem.zone.roomBaseLev);
                typeSpecificDetails.Add ("topOffset", elem.zone.roomTopOffset);
                typeSpecificDetails.Add ("relativeTopStory", elem.zone.relativeTopStory);
                typeSpecificDetails.Add ("floorThickness", elem.zone.roomFlThick);
                // In millimetres, as Archicad stores it (#2867).
                typeSpecificDetails.Add ("roomLSize", elem.zone.roomLSize);
                typeSpecificDetails.Add ("linkToSettings", CreateLinkToSettingsObjectState (elem.zone.linkToSettings));
                AddPolygonWithHolesFromMemoCoords (elem.header.guid, typeSpecificDetails, "polygonOutline", "polygonArcs", "holes", "polygonOutline", "polygonArcs");
                break;

            case API_ColumnID:
                typeSpecificDetails.Add ("origin", Create2DCoordinateObjectState (elem.column.origoPos));
                typeSpecificDetails.Add ("coreAnchor", AnchorIdToString (static_cast<API_AnchorID> (elem.column.coreAnchor)));
                typeSpecificDetails.Add ("zCoordinate", GetZPos (elem.header.floorInd, elem.column.bottomOffset, stories));
                typeSpecificDetails.Add ("height", elem.column.height);
                typeSpecificDetails.Add ("bottomOffset", elem.column.bottomOffset);
                typeSpecificDetails.Add ("axisRotationAngle", elem.column.axisRotationAngle);
                typeSpecificDetails.Add ("isSlanted", elem.column.isSlanted);
                typeSpecificDetails.Add ("slantAngle", elem.column.slantAngle);
                typeSpecificDetails.Add ("slantDirectionAngle", elem.column.slantDirectionAngle);
                typeSpecificDetails.Add ("isFlipped", elem.column.isFlipped);
                typeSpecificDetails.Add ("wrapping", elem.column.wrapping);
                typeSpecificDetails.Add ("topOffset", elem.column.topOffset);
                typeSpecificDetails.Add ("relativeTopStory", elem.column.relativeTopStory);
                // The relation to zones, which CreateColumns and ModifyColumns write, and the home story link (#3693).
                typeSpecificDetails.Add ("zoneRel", ZoneRelToString (elem.column.zoneRel));
                typeSpecificDetails.Add ("linkToSettings", CreateLinkToSettingsObjectState (elem.column.linkToSettings));
                // The floor plan display settings, under the names ModifyColumns takes (#2529).
                typeSpecificDetails.Add ("visibility", CreateStoryVisibilityObjectState (elem.column.visibility));
                typeSpecificDetails.Add ("isAutoOnStoryVisibility", elem.column.isAutoOnStoryVisibility);
                typeSpecificDetails.Add ("displayOption", ElemDisplayOptionToString (elem.column.displayOption));
                typeSpecificDetails.Add ("viewDepthLimitation", ViewDepthLimitationToString (elem.column.viewDepthLimitation));
                typeSpecificDetails.Add ("contourPen", (Int32) elem.column.corePen);
                if (elem.column.contLtype != APIInvalidAttributeIndex) {
                    typeSpecificDetails.Add ("contourLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.column.contLtype)));
                }
                typeSpecificDetails.Add ("veneerLinePen", (Int32) elem.column.venLinePen);
                if (elem.column.venLineType != APIInvalidAttributeIndex) {
                    typeSpecificDetails.Add ("veneerLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.column.venLineType)));
                }
                typeSpecificDetails.Add ("coreSymbolPen", (Int32) elem.column.coreSymbolPen);
                {
                    // The core symbol and its crosshair sizes, written by ModifyColumns (#2858).
                    GS::UniString coreSymbolType;
                    if (ColumnCoreSymbolTypeToString (elem.column.coreSymbolType, coreSymbolType)) {
                        typeSpecificDetails.Add ("coreSymbolType", coreSymbolType);
                    }
                }
                typeSpecificDetails.Add ("coreSymbolPar1", elem.column.coreSymbolPar1);
                typeSpecificDetails.Add ("coreSymbolPar2", elem.column.coreSymbolPar2);
                typeSpecificDetails.Add ("belowViewLinePen", (Int32) elem.column.belowViewLinePen);
                if (elem.column.belowViewLineType != APIInvalidAttributeIndex) {
                    typeSpecificDetails.Add ("belowViewLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.column.belowViewLineType)));
                }
                typeSpecificDetails.Add ("aboveViewLinePen", (Int32) elem.column.aboveViewLinePen);
                if (elem.column.aboveViewLineType != APIInvalidAttributeIndex) {
                    typeSpecificDetails.Add ("aboveViewLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.column.aboveViewLineType)));
                }
                typeSpecificDetails.Add ("hiddenLinePen", (Int32) elem.column.hiddenLinePen);
                if (elem.column.hiddenLineType != APIInvalidAttributeIndex) {
                    typeSpecificDetails.Add ("hiddenLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.column.hiddenLineType)));
                }
#ifdef ServerMainVers_2700
                typeSpecificDetails.Add ("cutFillPen", CreateOverriddenPenObjectState (elem.column.cutFillPen));
                typeSpecificDetails.Add ("cutFillBackgroundPen", CreateOverriddenPenObjectState (elem.column.cutFillBackgroundPen));
#else
                typeSpecificDetails.Add ("cutFillPen", GS::ObjectState ("overridden", false));
                typeSpecificDetails.Add ("cutFillBackgroundPen", GS::ObjectState ("overridden", false));
#endif
                typeSpecificDetails.Add ("coverFill", CreateCoverFillObjectState (
                    elem.column.useCoverFill, elem.column.useCoverFillFromSurface, elem.column.coverFillOrientationComesFrom3D,
                    elem.column.coverFillType, elem.column.coverFillForegroundPen, elem.column.coverFillBackgroundPen,
                    elem.column.coverFillTransformationType, elem.column.coverFillTransformation));
                AddColumnSectionFromMemo (elem.header.guid, typeSpecificDetails);
                AddEndCutsFromMemo (elem.header.guid, typeSpecificDetails);
                AddColumnSegmentSurfacesFromMemo (elem.header.guid, typeSpecificDetails);
                break;

            case API_ColumnSegmentID: {
                const API_AssemblySegmentData& segment = elem.columnSegment.assemblySegmentData;
                if (elem.columnSegment.owner != APINULLGuid) {
                    typeSpecificDetails.Add ("ownerElementId", CreateGuidObjectState (elem.columnSegment.owner));
                }
                AddColumnSegmentCrossSection (segment, typeSpecificDetails);
                typeSpecificDetails.Add ("veneer", CreateColumnVeneerObjectState (elem.columnSegment));
                typeSpecificDetails.Add ("taper", CreateColumnSegmentTaperObjectState (segment));
                typeSpecificDetails.Add ("relativeHomeStoryLevel", segment.relativeHomeStoryLevel);
                AddColumnSegmentLengthFromOwner (elem.header.guid, elem.columnSegment.owner, typeSpecificDetails);
            } break;

            case API_DoorID:
            case API_WindowID:
                AddLibPartBasedElementDetails (typeSpecificDetails, elem.window.openingBase.libInd, elem.window.owner);
                // The element's variation (API_Elem_Head::type.variationID): "Generic", or the
                // four-character code of a corner window ("CRWD"), a wall end ("WAEN") and so on (#4613).
                // A dual-use window part placed with the Window tool reports CRWD while it does not
                // act as a corner window (the default window of the German library does, #4638): it
                // is a plain window, as the Favorites commands read it too.
                {
#ifdef ServerMainVers_2600
                    API_ElemVariationID variationID = elem.header.type.variationID;
#else
                    API_ElemVariationID variationID = elem.header.variationID;
#endif
                    if (variationID == APIVarId_CornerWindow && GetElemTypeId (elem.header) == API_WindowID) {
                        API_ElementMemo parMemo = {};
                        if (ACAPI_Element_GetMemo (elem.header.guid, &parMemo, APIMemoMask_AddPars) == NoError &&
                            IsDualUseWindowNotActingAsCornerWindow (parMemo.params)) {
                            variationID = APIVarId_Generic;
                        }
                        ACAPI_DisposeElemMemoHdls (&parMemo);
                    }
                    typeSpecificDetails.Add ("variation", variationID == APIVarId_Generic ? GS::UniString ("Generic") : ToolVariationToString (variationID));
                }
                typeSpecificDetails.Add ("width", elem.window.openingBase.width);
                typeSpecificDetails.Add ("height", elem.window.openingBase.height);
                typeSpecificDetails.Add ("sillHeight", elem.window.lower);
                typeSpecificDetails.Add ("centerOffset", elem.window.objLoc);
                typeSpecificDetails.Add ("reflected", elem.window.openingBase.reflected);
                typeSpecificDetails.Add ("refSide", elem.window.openingBase.refSide);
                typeSpecificDetails.Add ("oSide", elem.window.openingBase.oSide);
                // The same two members ModifyWindows/ModifyDoors write (#581), so a script can read
                // its own write back (#895).
                typeSpecificDetails.Add ("reveal", elem.window.reveal);
                typeSpecificDetails.Add ("revealDepthOffset", elem.window.revealDepthOffset);
                // Floor plan and section settings (API_OpeningBaseType), with the key names of the
                // Wall and Object cases (#1791).
                {
                    const API_OpeningBaseType& opening = elem.window.openingBase;
                    typeSpecificDetails.Add ("displayOption", ElemDisplayOptionToString (opening.displayOption));
                    typeSpecificDetails.Add ("pen", (Int32) opening.pen);
                    if (opening.ltypeInd != APIInvalidAttributeIndex) {
                        typeSpecificDetails.Add ("lineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, opening.ltypeInd)));
                    }
                    if (opening.cutLineType != APIInvalidAttributeIndex) {
                        typeSpecificDetails.Add ("cutLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, opening.cutLineType)));
                    }
                    if (opening.sectFill != APIInvalidAttributeIndex) {
                        typeSpecificDetails.Add ("sectionFillId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_FilltypeID, opening.sectFill)));
                    }
                    typeSpecificDetails.Add ("sectionFillPen", (Int32) opening.sectFillPen);
                    typeSpecificDetails.Add ("sectionFillBackgroundPen", (Int32) opening.sectBGPen);
                    typeSpecificDetails.Add ("sectionContourPen", (Int32) opening.sectContPen);
                    typeSpecificDetails.Add ("aboveViewLinePen", (Int32) opening.aboveViewLinePen);
                    if (opening.aboveViewLineType != APIInvalidAttributeIndex) {
                        typeSpecificDetails.Add ("aboveViewLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, opening.aboveViewLineType)));
                    }
                    typeSpecificDetails.Add ("belowViewLinePen", (Int32) opening.belowViewLinePen);
                    if (opening.belowViewLineType != APIInvalidAttributeIndex) {
                        typeSpecificDetails.Add ("belowViewLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, opening.belowViewLineType)));
                    }
                    typeSpecificDetails.Add ("useObjectPens", opening.useObjPens);
                    typeSpecificDetails.Add ("useObjectLineTypes", opening.useObjLtypes);
                    typeSpecificDetails.Add ("useObjectSectionAttributes", opening.useObjSectAttrs);
                }
                // Anchor, sub-floor, reveal anchor, surface and plane settings (#2575).
                AddWindowOrDoorPositioningDetails (elem, typeSpecificDetails);
                break;

            case API_SkylightID:
                // The settings CreateSkylights and ModifySkylights write, read back (#2229).
                AddLibPartBasedElementDetails (typeSpecificDetails, elem.skylight.openingBase.libInd, elem.skylight.owner);
                AddSkylightDetails (elem, typeSpecificDetails);
                break;

            case API_LabelID: {
                // A label in a section, elevation, interior elevation or 3D document belongs to the section
                // element that shows its model element there; the owner is reported as that model element,
                // the way the element listing commands report a section element (#2876).
                API_Guid labelOwner = elem.label.parent;
                API_ElemTypeID labelOwnerType = GetElemTypeId (elem.label.parentType);
                if (labelOwnerType == API_SectElemID) {
                    labelOwner = GetParentElemOfSectElem (labelOwner);
                    labelOwnerType = API_ZombieElemID; // read from the owner's header
                }
                AddLibPartBasedElementDetails (typeSpecificDetails, ((elem.label.labelClass == APILblClass_Symbol) ? elem.label.u.symbol.libInd : -1), labelOwner, labelOwnerType);
                typeSpecificDetails.Add ("begCoordinate", Create2DCoordinateObjectState (elem.label.begC));
                typeSpecificDetails.Add ("midCoordinate", Create2DCoordinateObjectState (elem.label.midC));
                typeSpecificDetails.Add ("endCoordinate", Create2DCoordinateObjectState (elem.label.endC));
                typeSpecificDetails.Add ("hasLeaderLine", elem.label.hasLeaderLine);

                typeSpecificDetails.Add ("labelClass", elem.label.labelClass == APILblClass_Symbol ? "Symbol" : "Text");

                GS::ObjectState leaderLineOS;
                TextLabelDetails::AddLabelLeaderLineDetails (leaderLineOS, elem.label);
                typeSpecificDetails.Add ("leaderLine", leaderLineOS);
                TextLabelDetails::AddLabelTextWay (typeSpecificDetails, elem.label);

                if (elem.label.labelClass == APILblClass_Text) {
                    GS::ObjectState styleOS;
                    TextLabelDetails::AddTextLabelStyleDetails (styleOS, elem.label, true);
                    typeSpecificDetails.Add ("style", styleOS);
                    if (TextLabelDetails::AddTextContent (typeSpecificDetails, elem.header.guid) != NoError) {
                        // The fields are required by the schema; an unreadable memo reads as empty content.
                        typeSpecificDetails.Add ("text", GS::EmptyUniString);
                        typeSpecificDetails.Add ("paragraphCount", 0);
                    }
                } else {
                    GS::ObjectState symbolStyleOS;
                    TextLabelDetails::AddLabelSymbolStyleDetails (symbolStyleOS, elem.label);
                    typeSpecificDetails.Add ("symbolStyle", symbolStyleOS);
                }
                break;
            }

            case API_TextID: {
                // The flat fields are the ones SetDetailsOfElements takes back (position, angle, height,
                // justification) and the Grasshopper TextDetails type reads; "style" carries the full
                // style state and AddTextContent adds "text", "paragraphCount" and the styled "runs".
                typeSpecificDetails.Add ("position", Create2DCoordinateObjectState (elem.text.loc));
                typeSpecificDetails.Add ("angle", elem.text.angle);
                typeSpecificDetails.Add ("height", elem.text.size);
                typeSpecificDetails.Add ("pen", (Int32) elem.text.pen);
                typeSpecificDetails.Add ("justification", JustificationToString (static_cast<API_JustID> (elem.text.just)));
                typeSpecificDetails.Add ("zCoordinate", GetZPos (elem.header.floorInd, 0, stories));
                // The wrap width as CreateTexts and ModifyTexts write it with "width": the box width
                // while word wrap is on, 0 for an auto-width text, so it can be sent back as it is read.
                typeSpecificDetails.Add ("width", (!elem.text.nonBreaking && elem.text.width > 0.0) ? elem.text.width : 0.0);
                GS::ObjectState styleOS;
                TextLabelDetails::AddTextStyleDetails (styleOS, elem.text, true);
                // Whether boxWidth is the wrap width CreateTexts/ModifyTexts set with "width".
                styleOS.Add ("nonBreaking", elem.text.nonBreaking);
                typeSpecificDetails.Add ("style", styleOS);
                if (TextLabelDetails::AddTextContent (typeSpecificDetails, elem.header.guid) != NoError) {
                    // The fields are required by the schema; an unreadable memo reads as empty content.
                    typeSpecificDetails.Add ("text", GS::EmptyUniString);
                    typeSpecificDetails.Add ("paragraphCount", 0);
                }
                break;
            }

            case API_DimensionID:
                // The settings ModifyAssociativeDimensions takes; the witness points are read
                // with GetDimensionData.
                AddDimensionDetails (typeSpecificDetails, elem);
                break;

            case API_RadialDimensionID:
                // The stored data as it is; the DevKit does not document how the base is stored.
                AddRadialDimensionDetails (typeSpecificDetails, elem);
                break;

            case API_ChangeMarkerID: {
                // The marker of a revision Change (#2658): the Change it is linked to, which parts it
                // shows, and its geometry. The cloud polygon is read from the memo.
                const API_ChangeMarkerType& changeMarker = elem.changeMarker;
                typeSpecificDetails.Add ("linkType", ChangeMarkerLinkTypeToString (changeMarker.linkType));
                typeSpecificDetails.Add ("markerComponent", ChangeMarkerComponentToString (changeMarker.markerComponent));
                typeSpecificDetails.Add ("changeId", GS::UniString (changeMarker.changeId));
                typeSpecificDetails.Add ("changeDescription", GS::UniString (changeMarker.changeName));
                typeSpecificDetails.Add ("position", Create2DCoordinateObjectState (changeMarker.pos));
                if (changeMarker.poly.nCoords > 0) {
                    AddPolygonFromMemoCoords (elem.header.guid, typeSpecificDetails, "polygon", "polygonArcs");
                }
                if (changeMarker.markerGuid != APINULLGuid) {
                    typeSpecificDetails.Add ("markerId", CreateGuidObjectState (changeMarker.markerGuid));
                }
                typeSpecificDetails.Add ("angle", changeMarker.angle);
                typeSpecificDetails.Add ("horizontalMarker", changeMarker.horizontalMarker);
                break;
            }

            case API_LevelDimensionID: {
                // "level" is the value the dimension shows: the parent's height at "position"
                // for an associative one, the floor level or the static value otherwise.
                typeSpecificDetails.Add ("position", Create2DCoordinateObjectState (elem.levelDimension.loc));
                typeSpecificDetails.Add ("level", elem.levelDimension.level);
                typeSpecificDetails.Add ("staticLevel", elem.levelDimension.staticLevel);
                const API_ElemTypeID parentTypeId = GetElemTypeId (elem.levelDimension.parentType);
                if (parentTypeId != API_ZombieElemID && elem.levelDimension.parentGuid != APINULLGuid) {
                    typeSpecificDetails.Add ("ownerElementId", CreateGuidObjectState (elem.levelDimension.parentGuid));
                    typeSpecificDetails.Add ("ownerElementType", GetElementTypeNonLocalizedName (parentTypeId));
                }
                typeSpecificDetails.Add ("dimForm", (Int32) elem.levelDimension.dimForm);
                typeSpecificDetails.Add ("needPlus", elem.levelDimension.needPlus);
                typeSpecificDetails.Add ("pen", (Int32) elem.levelDimension.pen);
                typeSpecificDetails.Add ("textHeight", elem.levelDimension.note1.noteSize);
                typeSpecificDetails.Add ("textPen", (Int32) elem.levelDimension.note1.notePen);
                typeSpecificDetails.Add ("markerSize", elem.levelDimension.markerSize);
                typeSpecificDetails.Add ("angle", elem.levelDimension.angle);
                typeSpecificDetails.Add ("origin", DimensionOriginToString (elem.levelDimension.origin));
                typeSpecificDetails.Add ("fontIndex", (Int32) elem.levelDimension.note1.noteFont);
                const GS::Optional<GS::UniString> fontName = GetFontNameFromIndex (elem.levelDimension.note1.noteFont);
                if (fontName.HasValue ()) {
                    typeSpecificDetails.Add ("fontName", *fontName);
                }
                typeSpecificDetails.Add ("bold", (elem.levelDimension.note1.faceBits & APIFace_Bold) != 0);
                typeSpecificDetails.Add ("italic", (elem.levelDimension.note1.faceBits & APIFace_Italic) != 0);
                typeSpecificDetails.Add ("underline", (elem.levelDimension.note1.faceBits & APIFace_Underline) != 0);
#ifdef ServerMainVers_2900
                typeSpecificDetails.Add ("hideWithBaseElem", elem.levelDimension.hideWithBaseElem);
#endif
                // The text content of both texts (#2656); the custom texts are read with Autotext keys.
                typeSpecificDetails.Add ("textContent", LevelDimensionContentTypeToString (elem.levelDimension.note1.contentType));
                typeSpecificDetails.Add ("secondTextContent", LevelDimensionContentTypeToString (elem.levelDimension.note2.contentType));
                if (elem.levelDimension.note1.contentType == API_NoteContent_Custom || elem.levelDimension.note2.contentType == API_NoteContent_Custom) {
                    const LevelDimensionTexts texts = GetLevelDimensionTexts (elem);
                    if (elem.levelDimension.note1.contentType == API_NoteContent_Custom) {
                        typeSpecificDetails.Add ("customText", texts.text1);
                    }
                    if (elem.levelDimension.note2.contentType == API_NoteContent_Custom) {
                        typeSpecificDetails.Add ("secondCustomText", texts.text2);
                    }
                }
                AddLevelDimensionTextBoxDetails (elem.levelDimension, typeSpecificDetails);
                break;
            }

            case API_AngleDimensionID: {
                // The reference points as CreateAngleDimensions takes them, and the measured angle.
                AddAngleDimensionLinesDetails (elem.angleDimension, typeSpecificDetails);
                typeSpecificDetails.Add ("arcPosition", Create2DCoordinateObjectState (elem.angleDimension.pos));
                typeSpecificDetails.Add ("arcCenter", Create2DCoordinateObjectState (elem.angleDimension.origo));
                typeSpecificDetails.Add ("radius", elem.angleDimension.radius);
                typeSpecificDetails.Add ("measuredAngle", elem.angleDimension.dimVal);
                typeSpecificDetails.Add ("smallArc", elem.angleDimension.smallArc);
                typeSpecificDetails.Add ("pen", (Int32) elem.angleDimension.linPen);
                typeSpecificDetails.Add ("textHeight", elem.angleDimension.note.noteSize);
                typeSpecificDetails.Add ("textPen", (Int32) elem.angleDimension.note.notePen);
                AddAngleDimensionSettingsDetails (elem.angleDimension, typeSpecificDetails);
                typeSpecificDetails.Add ("textContent", LevelDimensionContentTypeToString (elem.angleDimension.note.contentType));
                if (elem.angleDimension.note.contentType == API_NoteContent_Custom) {
                    typeSpecificDetails.Add ("customText", ReadAngleDimensionCustomText (elem.header.guid));
                }
                break;
            }

            case API_ObjectID:
            case API_LampID:
                AddObjectLampDetails (typeSpecificDetails, elem, stories);
                break;

            case API_DetailID:
            case API_WorksheetID: {
                typeSpecificDetails.Add ("basePoint", Create2DCoordinateObjectState (elem.detail.pos));
                typeSpecificDetails.Add ("angle", elem.detail.angle);
                typeSpecificDetails.Add ("markerId", CreateGuidObjectState (elem.detail.markId));
                GS::UniString detailName;
                GS::UniString detailIdStr;
                GetDetailMarkerNameAndId (elem, detailName, detailIdStr);
                typeSpecificDetails.Add ("detailName", detailName);
                typeSpecificDetails.Add ("detailIdStr", detailIdStr);
                typeSpecificDetails.Add ("isHorizontalMarker", elem.detail.horizontalMarker);
                typeSpecificDetails.Add ("isWindowOpened", elem.detail.windOpened);
                typeSpecificDetails.Add ("constructionElementsOnly", elem.detail.constructionElementsOnly);
                // The pen and line type ModifyDetailMarkers writes, under its names, so every Archicad
                // version reads them back (GetElementFields has no field table before Archicad 29, #4237).
                typeSpecificDetails.Add ("penIndex", static_cast<Int32> (elem.detail.pen));
                typeSpecificDetails.Add ("lineTypeIndex", GetAttributeIndex (elem.detail.ltypeInd));
                AddPolygonFromMemoCoords (elem.header.guid, typeSpecificDetails, "clipPolygon");
                GS::ObjectState linkDataOS;
                // Each guid Archicad gives: the referringLevel it answers does not tell which of them is
                // set (see GetMarkerReferringLevel), and a link to a view has the view's viewpoint too.
                const API_MarkerLinkDataType& linkData = elem.detail.linkData;
                if (linkData.referredView != APINULLGuid) {
                    linkDataOS.Add ("referredView", CreateGuidObjectState (linkData.referredView));
                }
                if (linkData.referredDrawing != APINULLGuid) {
                    linkDataOS.Add ("referredDrawing", CreateGuidObjectState (linkData.referredDrawing));
                }
                if (linkData.referredPMViewPoint != APINULLGuid) {
                    linkDataOS.Add ("referredPMViewPoint", CreateGuidObjectState (linkData.referredPMViewPoint));
                }
                // Whether the marker is a source, an unlinked (custom) or a linked one, and whether
                // a source or linked marker refers to the drawing (#3693). ModifyDetailMarkers writes
                // them through markerReference.
                linkDataOS.Add ("sourceMarker", elem.detail.linkData.sourceMarker);
                linkDataOS.Add ("customMarker", elem.detail.linkData.customMarker);
                linkDataOS.Add ("referToDrawing", elem.detail.linkData.referToDrawing);
                typeSpecificDetails.Add ("linkData", linkDataOS);
            } break;

            case API_PolyLineID: {
                AddPolygonFromMemoCoords (elem.header.guid, typeSpecificDetails, "coordinates", "arcs");
                AddLineFamilySettingsDetails (typeSpecificDetails, elem.polyLine.linePen, elem.polyLine.ltypeInd, elem.polyLine.roomSeparator, elem.polyLine.determination);
                typeSpecificDetails.Add ("drawSegmentMode", PolylineDrawSegmentModeToString (elem.polyLine.drawSegmentMode));
                AddLineArrowsDetails (typeSpecificDetails, GetLineArrows (elem.polyLine));
                typeSpecificDetails.Add ("zCoordinate", GetZPos (elem.header.floorInd, 0, stories));
            } break;

            case API_HatchID: {
                AddPolygonWithHolesFromMemoCoords (elem.header.guid, typeSpecificDetails, "coordinates", "arcs", "holes", "polygonOutline", "polygonArcs");
                typeSpecificDetails.Add ("contourPenIndex", elem.hatch.contPen.penIndex);
                typeSpecificDetails.Add ("contourPenWeight", elem.hatch.penWeight);
                typeSpecificDetails.Add ("fillPenIndex", elem.hatch.fillPen.penIndex);
                typeSpecificDetails.Add ("fillBackgroundPenIndex", elem.hatch.fillBGPen);
                // The RGB colors are only reported when they override the pens, so their absence means the pens are in effect.
                if ((elem.hatch.hatchFlags & APIHatch_HasFgRGBColor) != 0) {
                    typeSpecificDetails.Add ("foregroundColor", CreateColorObjectState (elem.hatch.foregroundRGB));
                }
                if ((elem.hatch.hatchFlags & APIHatch_HasBkgRGBColor) != 0) {
                    typeSpecificDetails.Add ("backgroundColor", CreateColorObjectState (elem.hatch.backgroundRGB));
                }
                typeSpecificDetails.Add ("fillId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_FilltypeID, elem.hatch.fillInd)));
                typeSpecificDetails.Add ("buildingMaterialId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_BuildingMaterialID, elem.hatch.buildingMaterial)));
                typeSpecificDetails.Add ("roomSpecial", (Int32) elem.hatch.roomSpecial);
                typeSpecificDetails.Add ("showArea", elem.hatch.showArea);
                typeSpecificDetails.Add ("areaTextPen", (Int32) elem.hatch.note.notePen);
                typeSpecificDetails.Add ("areaTextSize", elem.hatch.note.noteSize);
                typeSpecificDetails.Add ("areaTextLeaderLine", elem.hatch.note.useLeaderLine);
                typeSpecificDetails.Add ("fillOrientation", CreateHatchOrientationObjectState (elem.hatch.hatchOrientation));
                typeSpecificDetails.Add ("fillCategory", HatchFillCategoryToString (elem.hatch.determination));
                typeSpecificDetails.Add ("contourLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.hatch.ltypeInd)));
                typeSpecificDetails.Add ("zCoordinate", GetZPos (elem.header.floorInd, 0, stories));
            } break;

            case API_LineID: {
                typeSpecificDetails.Add ("begCoordinate", Create2DCoordinateObjectState (elem.line.begC));
                typeSpecificDetails.Add ("endCoordinate", Create2DCoordinateObjectState (elem.line.endC));
                AddLineFamilySettingsDetails (typeSpecificDetails, elem.line.linePen, elem.line.ltypeInd, elem.line.roomSeparator, elem.line.determination);
                AddLineArrowsDetails (typeSpecificDetails, GetLineArrows (elem.line));
                typeSpecificDetails.Add ("zCoordinate", GetZPos (elem.header.floorInd, 0, stories));
            } break;

            case API_ArcID:
            case API_CircleID: {
                typeSpecificDetails.Add ("origin", Create2DCoordinateObjectState (elem.arc.origC));
                typeSpecificDetails.Add ("radius", elem.arc.r);
                typeSpecificDetails.Add ("angle", elem.arc.angle);
                typeSpecificDetails.Add ("ratio", elem.arc.ratio);
                if (typeID == API_ArcID) {
                    typeSpecificDetails.Add ("begAngle", elem.arc.begAng);
                    typeSpecificDetails.Add ("endAngle", elem.arc.endAng);
                }
                typeSpecificDetails.Add ("reflected", elem.arc.reflected);
                AddLineFamilySettingsDetails (typeSpecificDetails, elem.arc.linePen, elem.arc.ltypeInd, elem.arc.roomSeparator, elem.arc.determination);
                if (typeID == API_ArcID) {
                    AddLineArrowsDetails (typeSpecificDetails, GetLineArrows (elem.arc));
                }
                typeSpecificDetails.Add ("zCoordinate", GetZPos (elem.header.floorInd, 0, stories));
            } break;

            case API_HotspotID: {
                typeSpecificDetails.Add ("position", Create2DCoordinateObjectState (elem.hotspot.pos));
                typeSpecificDetails.Add ("height", elem.hotspot.height);
                typeSpecificDetails.Add ("penIndex", elem.hotspot.pen);
            } break;

            case API_PictureID: {
                // Read the way API_PictureType stores it: destBox is the box the picture fills in
                // model units, origBox the image's own box, pixelSizeX/Y its size in pixels.
                const API_PictureType& picture = elem.picture;
                typeSpecificDetails.Add ("name", GS::UniString (picture.pictName));
                typeSpecificDetails.Add ("mimeType", GS::UniString (picture.mime));
                const double pictureWidth = picture.destBox.xMax - picture.destBox.xMin;
                const double pictureHeight = picture.destBox.yMax - picture.destBox.yMin;
                // A mirrored picture is mirrored to the local vertical axis through destBox.xMin, so
                // Archicad draws it one width to the left of destBox (along the rotated x axis when
                // the picture is rotated). Report the box it is drawn in, as for an unmirrored one.
                double boxShiftX = 0.0;
                double boxShiftY = 0.0;
                if (picture.mirrored) {
                    boxShiftX = -pictureWidth * std::cos (picture.rotAngle);
                    boxShiftY = -pictureWidth * std::sin (picture.rotAngle);
                }
                GS::ObjectState boxOS;
                boxOS.Add ("xMin", picture.destBox.xMin + boxShiftX);
                boxOS.Add ("yMin", picture.destBox.yMin + boxShiftY);
                boxOS.Add ("xMax", picture.destBox.xMax + boxShiftX);
                boxOS.Add ("yMax", picture.destBox.yMax + boxShiftY);
                typeSpecificDetails.Add ("box", boxOS);
                // The point ModifyPictures places the anchor point at, with the same key.
                typeSpecificDetails.Add ("position", Create2DCoordinateObjectState (GetPicturePosition (picture)));
                typeSpecificDetails.Add ("width", pictureWidth);
                typeSpecificDetails.Add ("height", pictureHeight);
                typeSpecificDetails.Add ("pixelWidth", static_cast<Int32> (picture.pixelSizeX));
                typeSpecificDetails.Add ("pixelHeight", static_cast<Int32> (picture.pixelSizeY));
                typeSpecificDetails.Add ("angle", picture.rotAngle);
                typeSpecificDetails.Add ("mirrored", picture.mirrored);
                typeSpecificDetails.Add ("transparent", picture.transparent);
                typeSpecificDetails.Add ("anchorPoint", AnchorIdToString (picture.anchorPoint));
                // The image's own box and its colour depth, which Archicad keeps from the image
                // file (#3693). Read only: resizing a picture changes its box above.
                GS::ObjectState origBoxOS;
                origBoxOS.Add ("xMin", picture.origBox.xMin);
                origBoxOS.Add ("yMin", picture.origBox.yMin);
                origBoxOS.Add ("xMax", picture.origBox.xMax);
                origBoxOS.Add ("yMax", picture.origBox.yMax);
                typeSpecificDetails.Add ("originalBox", origBoxOS);
                typeSpecificDetails.Add ("colorDepth", PictureColorDepthToString (picture.colorDepth));
            } break;

            case API_SplineID: {
                // Spline has no poly/nCoords summary field (unlike Line/PolyLine/Hatch) - the
                // point count is implicit in the coords memo handle's byte size. Index 0 is a
                // real point here (not a dummy sentinel), and no closing duplicate is stored even
                // when closed=true (per the ACAPI_SplineType reference docs).
                // The Bezier handles of the points (bezierDirs, one per point, #4612) come with
                // the whole memo, as GetSplineMaxDistances reads them.
                API_ElementMemo splineMemo = {};
                if (ACAPI_Element_GetMemo (elem.header.guid, &splineMemo, APIMemoMask_All) == NoError && splineMemo.coords != nullptr) {
                    const Int32 nPoints = BMGetHandleSize (reinterpret_cast<GSHandle> (splineMemo.coords)) / sizeof (API_Coord);
                    const auto& coords = typeSpecificDetails.AddList<GS::ObjectState> ("coordinates");
                    for (Int32 i = 0; i < nPoints; ++i) {
                        coords (Create2DCoordinateObjectState ((*splineMemo.coords)[i]));
                    }
                    if (splineMemo.bezierDirs != nullptr) {
                        const Int32 nDirs = BMGetHandleSize (reinterpret_cast<GSHandle> (splineMemo.bezierDirs)) / sizeof (API_SplineDir);
                        const auto& handles = typeSpecificDetails.AddList<GS::ObjectState> ("bezierHandles");
                        for (Int32 i = 0; i < nDirs; ++i) {
                            const API_SplineDir& dir = (*splineMemo.bezierDirs)[i];
                            handles (GS::ObjectState ("direction", dir.dirAng, "previousLength", dir.lenPrev, "nextLength", dir.lenNext));
                        }
                    }
                }
                ACAPI_DisposeElemMemoHdls (&splineMemo);
                typeSpecificDetails.Add ("closed", elem.spline.closed);
                typeSpecificDetails.Add ("autoSmooth", elem.spline.autoSmooth);
                AddLineFamilySettingsDetails (typeSpecificDetails, elem.spline.linePen, elem.spline.ltypeInd, elem.spline.roomSeparator, elem.spline.determination);
                AddLineArrowsDetails (typeSpecificDetails, GetLineArrows (elem.spline));
                typeSpecificDetails.Add ("zCoordinate", GetZPos (elem.header.floorInd, 0, stories));
            } break;

            case API_RailingID: {
                typeSpecificDetails.Add ("bottomOffset", elem.railing.bottomOffset);
                typeSpecificDetails.Add ("zCoordinate", GetZPos (elem.header.floorInd, elem.railing.bottomOffset, stories));
                typeSpecificDetails.Add ("height", elem.railing.defSegment.height);
                AddRailingReferenceLineAndSegments (elem, typeSpecificDetails);
                typeSpecificDetails.Add ("visibility", CreateStoryVisibilityObjectState (elem.railing.visibility));
                typeSpecificDetails.Add ("isAutoOnStoryVisibility", elem.railing.isAutoOnStoryVisibility);
                typeSpecificDetails.Add ("referenceLinePen", (Int32) elem.railing.referenceLinePen);
                typeSpecificDetails.Add ("contourPen", (Int32) elem.railing.contourPen);
                typeSpecificDetails.Add ("defaultNode", CreateRailingDefaultNodeObjectState (elem.railing));
                GS::ObjectState defaultSegment;
                AddRailingSegmentSettings (defaultSegment, elem.railing.defSegment);
                defaultSegment.Add ("pattern", CreateRailingPatternEntryObjectState (elem.railing.defSegment.defPattern));
                typeSpecificDetails.Add ("defaultSegment", defaultSegment);
            } break;

            // The components of a railing, as GetSubelementsOfHierarchicalElements lists them (#2572).
            case API_RailingPostID: {
                AddRailingComponentOwnerAndSymbol (typeSpecificDetails, elem.header, elem.railingPost.owner, &elem.railingPost.symbID);
                typeSpecificDetails.Add ("verticalPosition", CreateRailingVerticalPositionObjectState (elem.railingPost.verticalPosition));
            } break;

            case API_RailingInnerPostID: {
                AddRailingComponentOwnerAndSymbol (typeSpecificDetails, elem.header, elem.railingInnerPost.owner, &elem.railingInnerPost.symbID);
                typeSpecificDetails.Add ("doublePostOffset", elem.railingInnerPost.doublePostOffset);
                typeSpecificDetails.Add ("postCount", static_cast<Int32> (elem.railingInnerPost.postNum));
                typeSpecificDetails.Add ("verticalPosition", CreateRailingVerticalPositionObjectState (elem.railingInnerPost.verticalPosition));
                typeSpecificDetails.Add ("horizontalPosition", CreateRailingHorizontalPositionObjectState (elem.railingInnerPost.horizontalPosition));
            } break;

            case API_RailingToprailID: {
                AddRailingComponentOwnerAndSymbol (typeSpecificDetails, elem.header, elem.railingToprail.owner, &elem.railingToprail.symbID);
                typeSpecificDetails.Add ("visible", elem.railingToprail.visible);
            } break;

            case API_RailingHandrailID: {
                AddRailingComponentOwnerAndSymbol (typeSpecificDetails, elem.header, elem.railingHandrail.owner, &elem.railingHandrail.symbID);
                typeSpecificDetails.Add ("visible", elem.railingHandrail.visible);
                typeSpecificDetails.Add ("doubleHandrail", elem.railingHandrail.doubleHandrail);
                typeSpecificDetails.Add ("horizontalOffset", elem.railingHandrail.horizontalOffset);
                typeSpecificDetails.Add ("height", elem.railingHandrail.height);
            } break;

            case API_RailingRailID: {
                AddRailingComponentOwnerAndSymbol (typeSpecificDetails, elem.header, elem.railingRail.owner, &elem.railingRail.symbID);
                typeSpecificDetails.Add ("visible", elem.railingRail.visible);
                typeSpecificDetails.Add ("relative", elem.railingRail.relative);
                typeSpecificDetails.Add ("horizontalOffset", elem.railingRail.horizontalOffset);
                typeSpecificDetails.Add ("height", elem.railingRail.height);
            } break;

            case API_RailingBalusterID: {
                AddRailingComponentOwnerAndSymbol (typeSpecificDetails, elem.header, elem.railingBaluster.owner, &elem.railingBaluster.symbID);
                typeSpecificDetails.Add ("horizontalPosition", CreateRailingHorizontalPositionObjectState (elem.railingBaluster.horizontalPosition));
            } break;

            case API_RailingBalusterSetID: {
                AddRailingComponentOwnerAndSymbol (typeSpecificDetails, elem.header, elem.railingBalusterSet.owner, nullptr);
                typeSpecificDetails.Add ("frame", CreateRailingFrameObjectState (elem.railingBalusterSet.frame));
                typeSpecificDetails.Add ("distribution", CreateRailingDistributionObjectState (elem.railingBalusterSet.distribution));
                typeSpecificDetails.Add ("balusterCount", static_cast<Int32> (elem.railingBalusterSet.nBalusters));
                GS::ObjectState baluster ("horizontalPosition", CreateRailingHorizontalPositionObjectState (elem.railingBalusterSet.defBaluster.horizontalPosition));
                if (elem.railingBalusterSet.defBaluster.symbID != APINULLGuid) {
                    baluster.Add ("symbolId", APIGuidToString (elem.railingBalusterSet.defBaluster.symbID));
                }
                typeSpecificDetails.Add ("baluster", baluster);
            } break;

            case API_RailingPanelID: {
                AddRailingComponentOwnerAndSymbol (typeSpecificDetails, elem.header, elem.railingPanel.owner, &elem.railingPanel.symbID);
                typeSpecificDetails.Add ("visible", elem.railingPanel.visible);
                typeSpecificDetails.Add ("frame", CreateRailingFrameObjectState (elem.railingPanel.frame));
            } break;

            case API_RailingPatternID: {
                AddRailingComponentOwnerAndSymbol (typeSpecificDetails, elem.header, elem.railingPattern.owner, nullptr);
                typeSpecificDetails.Add ("distribution", CreateRailingDistributionObjectState (elem.railingPattern.distribution));
                typeSpecificDetails.Add ("panelCount", static_cast<Int32> (elem.railingPattern.nPanels));
                typeSpecificDetails.Add ("balusterSetCount", static_cast<Int32> (elem.railingPattern.nBalusterSets));
                typeSpecificDetails.Add ("innerPostCount", static_cast<Int32> (elem.railingPattern.nInnerPosts));
            } break;

            case API_RailingToprailEndID:
                AddRailingRailEndDetails (typeSpecificDetails, elem.railingToprailEnd);
                break;

            case API_RailingHandrailEndID:
                AddRailingRailEndDetails (typeSpecificDetails, elem.railingHandrailEnd);
                break;

            case API_RailingRailEndID:
                AddRailingRailEndDetails (typeSpecificDetails, elem.railingRailEnd);
                break;

            case API_RailingToprailConnectionID:
                AddRailingRailConnectionDetails (typeSpecificDetails, elem.railingToprailConnection);
                break;

            case API_RailingHandrailConnectionID:
                AddRailingRailConnectionDetails (typeSpecificDetails, elem.railingHandrailConnection);
                break;

            case API_RailingRailConnectionID:
                AddRailingRailConnectionDetails (typeSpecificDetails, elem.railingRailConnection);
                break;

            case API_RailingEndFinishID:
                AddRailingComponentOwnerAndSymbol (typeSpecificDetails, elem.header, elem.railingEndFinish.owner, &elem.railingEndFinish.symbID);
                break;

            case API_CurtainWallID: {
                typeSpecificDetails.Add ("height", elem.curtainWall.height);
                double actualHeight = 0.0;
                if (ACAPI_CurtainWall_GetCWHeight (&elem.header.guid, &actualHeight) == NoError) {
                    typeSpecificDetails.Add ("actualHeight", actualHeight);
                }
                {
                    // The base level is storyRelLevel, which Archicad keeps up to date. planeOffset
                    // is only what ACAPI_Element_Create places the base by: changing the base offset
                    // in the Settings dialog leaves it as it was, so a curtain wall raised to 3 m
                    // there read 0 (Archicad 29). storyRelLevel is the bottom of the panels, which
                    // the panel offset lifts by offset * cos (angle) on a slanted curtain wall (by
                    // -offset * cos (angle) when flipped; angle in degrees, 90 is vertical). That
                    // rise is taken off, so zCoordinate is the reference line's elevation, as
                    // CreateCurtainWalls and ModifyCurtainWalls take it.
                    const double cosAngle = std::fabs (elem.curtainWall.angle - 90.0) > 1e-9 ? std::cos (elem.curtainWall.angle * std::acos (-1.0) / 180.0) : 0.0;
                    const double panelRise = (elem.curtainWall.flipped ? -1.0 : 1.0) * elem.curtainWall.offset * cosAngle;
                    typeSpecificDetails.Add ("zCoordinate", GetZPos (elem.header.floorInd, elem.curtainWall.storyRelLevel - panelRise, stories));
                }
                AddCurtainWallReferenceLine (elem, typeSpecificDetails);
                typeSpecificDetails.Add ("angle", elem.curtainWall.angle);
                typeSpecificDetails.Add ("flipped", elem.curtainWall.flipped);
                typeSpecificDetails.Add ("offset", elem.curtainWall.offset);
                typeSpecificDetails.Add ("nominalWidth", elem.curtainWall.nominalWidth);
                typeSpecificDetails.Add ("zoneRel", ZoneRelToString (elem.curtainWall.zoneRel));
                typeSpecificDetails.Add ("distanceInside", elem.curtainWall.distanceInside);
                typeSpecificDetails.Add ("distanceOutside", elem.curtainWall.distanceOutside);
                {
                    const GS::Optional<GS::UniString> boundaryFramePosition = CWBoundaryFramePositionToString (elem.curtainWall.boundaryFramePosition);
                    if (boundaryFramePosition.HasValue ()) {
                        typeSpecificDetails.Add ("boundaryFramePosition", boundaryFramePosition.Get ());
                    }
                    GS::ObjectState linkOS;
                    linkOS.Add ("homeStoryDifference", (Int32) elem.curtainWall.linkToSettings.homeStoryDifference);
                    linkOS.Add ("newCreationMode", elem.curtainWall.linkToSettings.newCreationMode);
                    typeSpecificDetails.Add ("linkToSettings", linkOS);
                    typeSpecificDetails.Add ("junctionPlacement", elem.curtainWall.placementMethod == APICW_Placement_Manual ? "Manual" : "AllGridPoints");
                    // The curtain wall's default segment data (API_CurtainWallType::segmentData); each
                    // segment has its own, which GetDetailsOfElements reads on the segment.
                    GS::ObjectState segmentOS;
                    segmentOS.Add ("pen", (Int32) elem.curtainWall.segmentData.pen);
                    segmentOS.Add ("category", elem.curtainWall.segmentData.category == APICWSeC_Custom ? "Custom" : "System");
                    segmentOS.Add ("gridAngle", elem.curtainWall.segmentData.gridAngle);
                    if (elem.curtainWall.segmentData.segmentType == APICWSeT_Line || elem.curtainWall.segmentData.segmentType == APICWSeT_Arc) {
                        segmentOS.Add ("segmentType", elem.curtainWall.segmentData.segmentType == APICWSeT_Arc ? "Arc" : "Line");
                    }
                    typeSpecificDetails.Add ("segmentDefaults", segmentOS);
                }
                AddCurtainWallDefaultFrame (elem.curtainWall.cornerFrameData, "cornerFrame", "cornerFrameInfo", typeSpecificDetails);
                AddCurtainWallDefaultFrame (elem.curtainWall.boundaryFrameData, "boundaryFrame", "boundaryFrameInfo", typeSpecificDetails);
                AddCurtainWallPatterns (elem, typeSpecificDetails);
                AddCurtainWallDefaultMember (elem.curtainWall.junctionData, elem.curtainWall.junctionData.category == APICWJunC_Custom, "junction", "junctionInfo", typeSpecificDetails);
                AddCurtainWallDefaultMember (elem.curtainWall.accessoryData, elem.curtainWall.accessoryData.category == APICWAccC_Custom, "accessory", "accessoryInfo", typeSpecificDetails);
                typeSpecificDetails.Add ("displayOption", ElemDisplayOptionToString (elem.curtainWall.displayOption));
                typeSpecificDetails.Add ("viewDepthLimitation", ViewDepthLimitationToString (elem.curtainWall.viewDepthLimitation));
                typeSpecificDetails.Add ("visibility", CreateStoryVisibilityObjectState (elem.curtainWall.visibility));
                typeSpecificDetails.Add ("isAutoOnStoryVisibility", elem.curtainWall.isAutoOnStoryVisibility);
                typeSpecificDetails.Add ("cutProjectionMode", ElemProjectionModeToString (elem.curtainWall.cutProjectionMode));
                typeSpecificDetails.Add ("uncutProjectionMode", ElemProjectionModeToString (elem.curtainWall.uncutProjectionMode));
                typeSpecificDetails.Add ("overheadProjectionMode", ElemProjectionModeToString (elem.curtainWall.overheadProjectionMode));
#ifdef ServerMainVers_2700
                typeSpecificDetails.Add ("cutFillPen", CreateOverriddenPenObjectState (elem.curtainWall.cutFillPen));
                typeSpecificDetails.Add ("cutFillBackgroundPen", CreateOverriddenPenObjectState (elem.curtainWall.cutFillBackgroundPen));
#else
                AddPenOverrideCutFillPens (elem.curtainWall.penOverride, typeSpecificDetails);
#endif
                typeSpecificDetails.Add ("frameCutLinePen", (Int32) elem.curtainWall.frameCutLinePen);
                if (elem.curtainWall.frameCutLineType != APIInvalidAttributeIndex) {
                    typeSpecificDetails.Add ("frameCutLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.curtainWall.frameCutLineType)));
                }
                typeSpecificDetails.Add ("panelCutLinePen", (Int32) elem.curtainWall.panelCutLinePen);
                if (elem.curtainWall.panelCutLineType != APIInvalidAttributeIndex) {
                    typeSpecificDetails.Add ("panelCutLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.curtainWall.panelCutLineType)));
                }
                typeSpecificDetails.Add ("useFrameTypesAttributes", elem.curtainWall.useFrameTypesAttributes);
                typeSpecificDetails.Add ("usePanelTypesAttributes", elem.curtainWall.usePanelTypesAttributes);
                typeSpecificDetails.Add ("pen", (Int32) elem.curtainWall.pen);
                typeSpecificDetails.Add ("belowViewLinePen", (Int32) elem.curtainWall.uncutLinePen);
                if (elem.curtainWall.uncutLineType != APIInvalidAttributeIndex) {
                    typeSpecificDetails.Add ("belowViewLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.curtainWall.uncutLineType)));
                }
                typeSpecificDetails.Add ("aboveViewLinePen", (Int32) elem.curtainWall.overheadLinePen);
                if (elem.curtainWall.overheadLineType != APIInvalidAttributeIndex) {
                    typeSpecificDetails.Add ("aboveViewLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, elem.curtainWall.overheadLineType)));
                }
                AddCurtainWallClasses (elem, typeSpecificDetails);
            } break;

            case API_CurtainWallSegmentID: {
                typeSpecificDetails.Add ("begCoordinate", Create3DCoordinateObjectState (elem.cwSegment.begC));
                typeSpecificDetails.Add ("endCoordinate", Create3DCoordinateObjectState (elem.cwSegment.endC));
                typeSpecificDetails.Add ("extrusionVector", Create3DCoordinateObjectState (elem.cwSegment.extrusion));
                typeSpecificDetails.Add ("gridOrigin", Create3DCoordinateObjectState (elem.cwSegment.gridOrigin));
                typeSpecificDetails.Add ("gridAngle", elem.cwSegment.gridAngle);
                if (elem.cwSegment.segmentType == API_CWSegmentTypeID::APICWSeT_Arc) {
                    typeSpecificDetails.Add ("arcOrigin", Create3DCoordinateObjectState (elem.cwSegment.arcOrigin));
                    typeSpecificDetails.Add ("isNegativeArc", elem.cwSegment.negArc);
                }
                // Read only, under the names of the curtain wall's segmentDefaults (#3772).
                typeSpecificDetails.Add ("pen", static_cast<Int32> (elem.cwSegment.pen));
                typeSpecificDetails.Add ("category", GS::UniString (elem.cwSegment.category == APICWSeC_Custom ? "Custom" : "System"));
                if (elem.cwSegment.segmentType == APICWSeT_Line || elem.cwSegment.segmentType == APICWSeT_Arc) {
                    typeSpecificDetails.Add ("segmentType", GS::UniString (elem.cwSegment.segmentType == APICWSeT_Arc ? "Arc" : "Line"));
                }
                typeSpecificDetails.Add ("contourCount", static_cast<Int32> (elem.cwSegment.contourNum));
                typeSpecificDetails.Add ("patternCellCount", static_cast<Int32> (elem.cwSegment.patternCellNum));
                AddCurtainWallHomeStoryLevel (elem.cwSegment.owner, stories, typeSpecificDetails);
            } break;

            case API_CurtainWallPanelID: {
                std::vector<API_Coord3D> panelPolygonCoords;
                std::vector<API_Guid> panelFrameGuids;
                GetCurtainWallPanelPolygonAndFrames (elem, panelPolygonCoords, panelFrameGuids);
                const auto& polygonCoordinates = typeSpecificDetails.AddList<GS::ObjectState> ("polygonCoordinates");
                for (const API_Coord3D& c : panelPolygonCoords) {
                    polygonCoordinates (Create3DCoordinateObjectState (c));
                }
                const auto& frames = typeSpecificDetails.AddList<GS::ObjectState> ("frames");
                for (const API_Guid& frameGuid : panelFrameGuids) {
                    frames (CreateElementIdObjectState (frameGuid));
                }
                typeSpecificDetails.Add ("centroid", Create3DCoordinateObjectState (elem.cwPanel.centroid));
                typeSpecificDetails.Add ("isHidden", elem.cwPanel.hidden);
                typeSpecificDetails.Add ("isDefaultSubElement", elem.cwPanel.defaultSubElem);
                bool isDegenerate = false;
                if (ACAPI_CurtainWall_IsCWPanelDegenerate (&elem.header.guid, &isDegenerate) == NoError) {
                    typeSpecificDetails.Add ("isDegenerate", isDegenerate);
                }
                typeSpecificDetails.Add ("segmentIndex", elem.cwPanel.segmentID);
                typeSpecificDetails.Add ("className", GS::UniString (elem.cwPanel.className));
                typeSpecificDetails.Add ("classIndex", elem.cwPanel.classID == APICWPanelClass_Customized ? -1 : static_cast<Int32> (elem.cwPanel.classID));
                typeSpecificDetails.Add ("hasLibraryPart", elem.cwPanel.objectType == APICWPaObjectType_GDL);
                if (elem.cwPanel.objectType == APICWPaObjectType_GDL && elem.cwPanel.libInd > 0) {
                    typeSpecificDetails.Add ("libraryPartIndex", static_cast<Int32> (elem.cwPanel.libInd));
                }
                AddCurtainWallHomeStoryLevel (elem.cwPanel.owner, stories, typeSpecificDetails);
            } break;

            case API_CurtainWallFrameID: {
                typeSpecificDetails.Add ("begCoordinate", Create3DCoordinateObjectState (elem.cwFrame.begC));
                typeSpecificDetails.Add ("endCoordinate", Create3DCoordinateObjectState (elem.cwFrame.endC));
                typeSpecificDetails.Add ("orientationVector", Create3DCoordinateObjectState (elem.cwFrame.orientation));
                typeSpecificDetails.Add ("panelConnectionHole", GS::ObjectState ("d", elem.cwFrame.d, "w", elem.cwFrame.w));
                typeSpecificDetails.Add ("frameContour", GS::ObjectState ("a1", elem.cwFrame.a1, "a2", elem.cwFrame.a2, "b1", elem.cwFrame.b1, "b2", elem.cwFrame.b2));
                typeSpecificDetails.Add ("segmentIndex", elem.cwFrame.segmentID);
                typeSpecificDetails.Add ("className", GS::UniString (elem.cwFrame.className));
                typeSpecificDetails.Add ("type",
                    elem.cwFrame.classID == APICWFrameClass_Merged ? "Deleted" :
                    elem.cwFrame.classID == APICWFrameClass_Boundary ? "Boundary" :
                    elem.cwFrame.classID == APICWFrameClass_Corner ? "Corner" :
                    elem.cwFrame.classID == APICWFrameClass_Division ? "Division" : "Custom");
                // type above is the frame's class; ModifyCurtainWallFrames takes the class as
                // classIndex and its "type" is the object type, so both are read as it takes them.
                typeSpecificDetails.Add ("classIndex", elem.cwFrame.classID == APICWFrameClass_Customized ? -1 : static_cast<Int32> (elem.cwFrame.classID));
                typeSpecificDetails.Add ("objectType", GS::UniString (
                    elem.cwFrame.objectType == APICWFrObjectType_Invisible ? "Invisible" :
                    elem.cwFrame.objectType == APICWFrObjectType_GDL ? "GDL" :
                    elem.cwFrame.objectType == APICWFrObjectType_InvisibleConnectedTurning ? "InvisibleConnectedTurning" : "InvisibleConnectedStill"));
                typeSpecificDetails.Add ("settings", CreateCurtainWallFrameSettingsObjectState (elem.cwFrame));
                // The geometry and class fields as ModifyCurtainWallFrames takes them.
                typeSpecificDetails.Add ("geometry", GS::ObjectState (
                    "begCoordinate", Create3DCoordinateObjectState (elem.cwFrame.begC),
                    "endCoordinate", Create3DCoordinateObjectState (elem.cwFrame.endC),
                    "orientationVector", Create3DCoordinateObjectState (elem.cwFrame.orientation),
                    "begRel", Create2DCoordinateObjectState (elem.cwFrame.begRel),
                    "endRel", Create2DCoordinateObjectState (elem.cwFrame.endRel)));
                typeSpecificDetails.Add ("classFields", GS::ObjectState (
                    "className", GS::UniString (elem.cwFrame.className),
                    "deleteFlag", elem.cwFrame.deleteFlag,
                    "isDefaultSubElement", elem.cwFrame.defaultSubElem,
                    "libraryPart", GS::ObjectState ("hasLibraryPart", elem.cwFrame.hasSymbol, "libraryPartGuid", APIGuidToString (elem.cwFrame.symbolID), "libraryPartIndex", (Int32) elem.cwFrame.libInd)));
                AddCurtainWallHomeStoryLevel (elem.cwFrame.owner, stories, typeSpecificDetails);
            } break;

            case API_MeshID: {
                // MeshDetails documents the home story here too (the Meshes tool component reads it).
                typeSpecificDetails.Add ("floorIndex", elem.header.floorInd);
                typeSpecificDetails.Add ("level", elem.mesh.level);
                typeSpecificDetails.Add ("linkToSettings", CreateLinkToSettingsObjectState (elem.mesh.linkToSettings));
                if (elem.mesh.skirt == 3) {
                    typeSpecificDetails.Add ("skirtType", "SurfaceOnlyWithoutSkirt");
                } else if (elem.mesh.skirt == 2) {
                    typeSpecificDetails.Add ("skirtType", "WithSkirt");
                } else {
                    typeSpecificDetails.Add ("skirtType", "SolidBodyWithSkirt");
                }
                typeSpecificDetails.Add ("skirtLevel", elem.mesh.skirtLevel);
                if (elem.mesh.smoothRidges == APIRidge_AllSharp) {
                    typeSpecificDetails.Add ("ridges", GS::UniString ("AllSharp"));
                } else if (elem.mesh.smoothRidges == APIRidge_AllSmooth) {
                    typeSpecificDetails.Add ("ridges", GS::UniString ("AllSmooth"));
                } else {
                    typeSpecificDetails.Add ("ridges", GS::UniString ("UserDefined"));
                }
                typeSpecificDetails.Add ("showLines",    elem.mesh.showLines != 0);
                typeSpecificDetails.Add ("contourPen",   (Int32)elem.mesh.contPen);
                typeSpecificDetails.Add ("levelPen",     (Int32)elem.mesh.levelPen);
                typeSpecificDetails.Add ("lineTypeIndex", GetAttributeIndex (elem.mesh.ltypeInd));
                typeSpecificDetails.Add ("buildingMaterialId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_BuildingMaterialID, elem.mesh.buildingMaterial)));
                typeSpecificDetails.Add ("topMaterial", CreateOverriddenMaterialObjectState (elem.mesh.topMat));
                typeSpecificDetails.Add ("sideMaterial", CreateOverriddenMaterialObjectState (elem.mesh.sideMat));
                typeSpecificDetails.Add ("bottomMaterial", CreateOverriddenMaterialObjectState (elem.mesh.botMat));
                typeSpecificDetails.Add ("materialsChained", elem.mesh.materialsChained);
                typeSpecificDetails.Add ("visibility", CreateStoryVisibilityObjectState (elem.mesh.visibilityCont));
                typeSpecificDetails.Add ("fillVisibility", CreateStoryVisibilityObjectState (elem.mesh.visibilityFill));
#ifdef ServerMainVers_2700
                typeSpecificDetails.Add ("cutFillPen", CreateOverriddenPenObjectState (elem.mesh.cutFillPen));
                typeSpecificDetails.Add ("cutFillBackgroundPen", CreateOverriddenPenObjectState (elem.mesh.cutFillBackgroundPen));
#else
                AddPenOverrideCutFillPens (elem.mesh.penOverride, typeSpecificDetails);
#endif
                typeSpecificDetails.Add ("sectionContourPen", (Int32) elem.mesh.sectContPen);
                {
                    GS::ObjectState floorFillOs;
                    floorFillOs.Add ("use", elem.mesh.useFloorFill);
                    floorFillOs.Add ("foregroundPen", (Int32) elem.mesh.floorFillPen);
                    floorFillOs.Add ("backgroundPen", (Int32) elem.mesh.floorFillBGPen);
                    if (elem.mesh.floorFillInd != APIInvalidAttributeIndex) {
                        floorFillOs.Add ("fillId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_FilltypeID, elem.mesh.floorFillInd)));
                    }
                    floorFillOs.Add ("useLocalOrigin", elem.mesh.useLocalOrigo);
                    floorFillOs.Add ("localOrigin", Create2DCoordinateObjectState (elem.mesh.locOrigo));
                    floorFillOs.Add ("angle", elem.mesh.fillAngle);
                    floorFillOs.Add ("use3DHatching", elem.mesh.use3DHatching);
                    typeSpecificDetails.Add ("floorFill", floorFillOs);
                }
                constexpr bool includeZCoords = true;
                AddPolygonWithHolesFromMemoCoords (elem.header.guid, typeSpecificDetails, "polygonCoordinates", "polygonArcs", "holes", "polygonCoordinates", "polygonArcs", includeZCoords);
                if (elem.mesh.levelLines.nSubLines > 0) {
                    API_ElementMemo memo = {};
                    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
                    if (ACAPI_Element_GetMemo (elem.header.guid, &memo, APIMemoMask_MeshLevel) == NoError && memo.meshLevelCoords != nullptr && memo.meshLevelEnds != nullptr) {
                        const auto& sublines = typeSpecificDetails.AddList<GS::ObjectState> ("sublines");
                        const GSSize nSublines = BMhGetSize (reinterpret_cast<GSHandle> (memo.meshLevelEnds)) / sizeof (Int32);
                        const GSSize nLevelCoords = BMhGetSize (reinterpret_cast<GSHandle> (memo.meshLevelCoords)) / sizeof (API_MeshLevelCoord);
                        Int32 iCoord = 0;
                        for (Int32 i = 0; i < nSublines; ++i) {
                            GS::ObjectState subline;
                            const auto& coordinates = subline.AddList<GS::ObjectState> ("coordinates");

                            // An end index past the coordinates the memo holds is cut back to them.
                            const Int32 nCoords = static_cast<Int32> (std::min<GSSize> ((*memo.meshLevelEnds)[i], nLevelCoords));
                            for (; iCoord < nCoords; ++iCoord) {
                                const API_MeshLevelCoord& coord = (*memo.meshLevelCoords)[iCoord];
                                coordinates (Create3DCoordinateObjectState (coord.c));
                            }
                            sublines (subline);
                        }
                    }
                }
            } break;

            case API_DrawingID: {
                typeSpecificDetails.Add ("pos",           Create2DCoordinateObjectState (elem.drawing.pos));
                // Output only (API_DrawingType::offset): equal to pos when the drawing is clipped
                // with a frame polygon, otherwise the subvector of pos and the anchor's coordinate.
                typeSpecificDetails.Add ("offset",        Create2DCoordinateObjectState (elem.drawing.offset));
                typeSpecificDetails.Add ("angle",         elem.drawing.angle);
                typeSpecificDetails.Add ("ratio",         elem.drawing.ratio);
                typeSpecificDetails.Add ("drawingScale",  elem.drawing.drawingScale);
                typeSpecificDetails.Add ("modelOffset",   Create2DCoordinateObjectState (elem.drawing.modelOffset));
                typeSpecificDetails.Add ("isCutWithFrame", elem.drawing.isCutWithFrame);
                // Not the source view: once the Drawing exists Archicad reports its own link id
                // here, which navigator commands do not accept (#1480).
                typeSpecificDetails.Add ("navigatorItemId", CreateGuidObjectState (elem.drawing.drawingGuid));
                typeSpecificDetails.Add ("bounds", GS::ObjectState (
                    "xMin", elem.drawing.bounds.xMin,
                    "yMin", elem.drawing.bounds.yMin,
                    "xMax", elem.drawing.bounds.xMax,
                    "yMax", elem.drawing.bounds.yMax));
                if (elem.drawing.isCutWithFrame) {
                    AddPolygonFromMemoCoords (elem.header.guid, typeSpecificDetails, "clipPolygon");
                }
                typeSpecificDetails.Add ("nameType",      DrawingNameTypeToString (elem.drawing.nameType));
                if (elem.drawing.nameType == APIName_CustomName) {
                    typeSpecificDetails.Add ("customName", GS::UniString (elem.drawing.name));
                }
                typeSpecificDetails.Add ("numberingType",  DrawingNumberingTypeToString (elem.drawing.numberingType));
                if (elem.drawing.numberingType == APINumbering_CustomNum) {
                    typeSpecificDetails.Add ("customNumber", GS::UniString (elem.drawing.customNumber));
                }
                typeSpecificDetails.Add ("isInNumbering", elem.drawing.isInNumbering);
                // Drawing Settings > "Include scale in Autotext and index" (#817)
                typeSpecificDetails.Add ("isScaleIncludedInAutotextAndIndex", elem.drawing.includeInAutoTextsAndIES);
                typeSpecificDetails.Add ("hasBorderLine",       elem.drawing.hasBorderLine);
                typeSpecificDetails.Add ("borderLineTypeIndex", GetAttributeIndex (elem.drawing.borderLineType));
                typeSpecificDetails.Add ("borderPenIndex",      (Int32)elem.drawing.borderPen);
                typeSpecificDetails.Add ("borderSize",          elem.drawing.borderSize);
                // Drawing Settings > Pens and Colors and the anchor (#2230).
                typeSpecificDetails.Add ("penTableUsageMode",       DrawingPenTableUsageModeToString (elem.drawing.penTableUsageMode));
                typeSpecificDetails.Add ("penTableIndex",           GetAttributeIndex (elem.drawing.penTableIndex));
                typeSpecificDetails.Add ("colorMode",               DrawingColorModeToString (elem.drawing.colorMode));
                typeSpecificDetails.Add ("isTransparentBackground", elem.drawing.isTransparentBk);
                typeSpecificDetails.Add ("rasterizeDPI",            elem.drawing.rasterizeDPI);
                typeSpecificDetails.Add ("anchorPoint",             AnchorIdToString (elem.drawing.anchorPoint));
                typeSpecificDetails.Add ("useOwnOriginAsAnchor",    elem.drawing.useOwnOrigoAsAnchor);
                // Drawing Manager columns: Update Type and Stored in Project come from the element
                // itself, Status and Source from their own API calls.
                typeSpecificDetails.Add ("manualUpdate",    elem.drawing.manualUpdate);
                typeSpecificDetails.Add ("storedInProject", elem.drawing.storedInProject);
                AddDrawingManagerDetails (elem.header.guid, typeSpecificDetails);
                // Library part index of the title (API_DrawingTitle::libInd) - a negative/invalid
                // index here means no title object is instantiated at all (nothing to show); setting
                // it to a valid index (e.g. copied from another drawing) is what makes Archicad
                // create the title's own placed element.
                typeSpecificDetails.Add ("titleLibraryPartIndex", elem.drawing.title.libInd);
                if (elem.drawing.title.guid != APINULLGuid) {
                    // The drawing title is itself a placed, GDL-parameterized library part
                    // element (API_DrawingTitle::guid, "object based elements from Archicad 10")
                    // - its own settings (font/pen/size aside) are reachable like any other
                    // element via this id, e.g. with Get/SetGDLParametersOfElements.
                    typeSpecificDetails.Add ("titleElementId", CreateGuidObjectState (elem.drawing.title.guid));
                }
                // Drawing Settings > Title: the text and pen settings the drawing gives its title (#3693).
                typeSpecificDetails.Add ("titlePreviewMode", DrawingTitlePreviewModeToString (elem.drawing.title.previewMode));
                typeSpecificDetails.Add ("titleUseUniformTextFormat", elem.drawing.title.useUniformTextFormat);
                typeSpecificDetails.Add ("titleFontIndex", (Int32) elem.drawing.title.font);
                const GS::Optional<GS::UniString> titleFontName = GetFontNameFromIndex (elem.drawing.title.font);
                if (titleFontName.HasValue ()) {
                    typeSpecificDetails.Add ("titleFontName", *titleFontName);
                }
                typeSpecificDetails.Add ("titleBold", (elem.drawing.title.faceBits & APIFace_Bold) != 0);
                typeSpecificDetails.Add ("titleItalic", (elem.drawing.title.faceBits & APIFace_Italic) != 0);
                typeSpecificDetails.Add ("titleUnderline", (elem.drawing.title.faceBits & APIFace_Underline) != 0);
                typeSpecificDetails.Add ("titleTextPenIndex", (Int32) elem.drawing.title.textPen);
                typeSpecificDetails.Add ("titleTextSize", elem.drawing.title.textSize);
                typeSpecificDetails.Add ("titleFlipped", elem.drawing.title.flipped);
                typeSpecificDetails.Add ("titleUseUniformSymbolPens", elem.drawing.title.useUniformSymbolPens);
                typeSpecificDetails.Add ("titlePenIndex", (Int32) elem.drawing.title.pen);
                // Read-only: what Archicad keeps about the drawing's source and pages (#3693).
                typeSpecificDetails.Add ("sortIndex",           (Int32) elem.drawing.sortIndex);
                typeSpecificDetails.Add ("parentOriginalScale", elem.drawing.parentOriginalScale);
                typeSpecificDetails.Add ("isScheduleAdjusted",  elem.drawing.isScheduleAdjusted);
                typeSpecificDetails.Add ("isMultiPageDrawing",  elem.drawing.isMultiPageDrawing);
                if (elem.drawing.isMultiPageDrawing) {
                    typeSpecificDetails.Add ("pageOffset",  Create2DCoordinateObjectState (elem.drawing.pageOffset));
                    typeSpecificDetails.Add ("pageNumberX", (Int32) elem.drawing.pageNumberX);
                    typeSpecificDetails.Add ("pageNumberY", (Int32) elem.drawing.pageNumberY);
                }
            } break;

            case API_MorphID:
                AddMorphBodyFromMemo (elem, typeSpecificDetails);
                break;

            case API_RoofID:
                AddRoofDetails (elem.roof, elem.header.guid, elem.header.floorInd, nullptr, stories, typeSpecificDetails);
                AddEdgeSideMaterialsFromMemo (elem.header.guid, typeSpecificDetails);
                AddEdgeTrimsFromMemo (elem.header.guid, typeSpecificDetails);
                AddRoofEdgeTypesFromMemo (elem.header.guid, typeSpecificDetails);
                break;

            case API_ShellID: {
                // The structure, as for roofs: both keep it in an API_ShellBaseType (#1663).
                const API_ShellBaseType& base = elem.shell.shellBase;
                switch (elem.shell.shellClass) {
                    case API_RevolvedShellID: typeSpecificDetails.Add ("shellClass", "Revolved"); break;
                    case API_RuledShellID:    typeSpecificDetails.Add ("shellClass", "Ruled");    break;
                    default:                  typeSpecificDetails.Add ("shellClass", "Extruded"); break;
                }
                typeSpecificDetails.Add ("structureType", StructureTypeToString (base.modelElemStructureType));
                typeSpecificDetails.Add ("thickness", base.thickness);
                typeSpecificDetails.Add ("isFlipped", elem.shell.isFlipped);
                typeSpecificDetails.Add ("level", base.level);
                if (base.modelElemStructureType == API_CompositeStructure) {
                    typeSpecificDetails.Add ("compositeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_CompWallID, base.composite)));
                } else {
                    typeSpecificDetails.Add ("buildingMaterialId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_BuildingMaterialID, base.buildingMaterial)));
                }
                // The surfaces, as the roof's: top and bottom are the two faces of the
                // shell, side its edges (#2433). ModifyShells writes them.
                AddShellBaseSurfaces (base, typeSpecificDetails);
                AddShellEdgeMaterials (elem.shell, typeSpecificDetails);
                AddShellEdgeTrims (elem.shell, typeSpecificDetails);
                AddShellBaseFloorPlanAndSection (base, typeSpecificDetails);
                AddShellCutPolygonsFromMemo (elem, typeSpecificDetails);
                AddShellGeometry (elem, typeSpecificDetails);
                // The Junction Order (legacy intersections), which CreateShells and ModifyShells
                // write, the home story link and the trim Archicad keeps for the shell as a whole
                // (#3693).
                typeSpecificDetails.Add ("junctionOrder", static_cast<Int32> (base.compositionPriority));
                GS::ObjectState linkOS;
                linkOS.Add ("homeStoryDifference", static_cast<Int32> (base.linkToSettings.homeStoryDifference));
                typeSpecificDetails.Add ("linkToSettings", linkOS);
                GS::ObjectState edgeTrimOS;
                edgeTrimOS.Add ("trimType", EdgeTrimTypeToString (base.edgeTrim.sideType));
                edgeTrimOS.Add ("angle", base.edgeTrim.sideAngle);
                typeSpecificDetails.Add ("edgeTrim", edgeTrimOS);
            } break;

            case API_HotlinkID: {
                API_Coord3D origin;
                double rotationAngle;
                bool mirrored;
                DecomposeHotlinkTransformation (elem.hotlink.transformation, origin, rotationAngle, mirrored);
                typeSpecificDetails.Add ("hotlinkType", elem.hotlink.type == APIHotlink_XRef ? "XRef" : "Module");
                typeSpecificDetails.Add ("hotlinkNodeId", CreateGuidObjectState (elem.hotlink.hotlinkNodeGuid));
                // The element group Archicad made for the placed elements (#3693); only read.
                if (elem.hotlink.hotlinkGroupGuid != APINULLGuid) {
                    typeSpecificDetails.Add ("hotlinkGroupId", CreateGuidObjectState (elem.hotlink.hotlinkGroupGuid));
                }
                typeSpecificDetails.Add ("origin", Create3DCoordinateObjectState (origin));
                typeSpecificDetails.Add ("rotationAngle", rotationAngle);
                typeSpecificDetails.Add ("mirrored", mirrored);
                typeSpecificDetails.Add ("floorDifference", elem.hotlink.floorDifference);
                typeSpecificDetails.Add ("skipNested", elem.hotlink.skipNested);
                typeSpecificDetails.Add ("suspendFixAngle", elem.hotlink.suspendFixAngle);
                typeSpecificDetails.Add ("ignoreTopFloorLinks", elem.hotlink.ignoreTopFloorLinks);
                typeSpecificDetails.Add ("relinkWallOpenings", elem.hotlink.relinkWallOpenings);
                typeSpecificDetails.Add ("adjustLevelDiffs", elem.hotlink.adjustLevelDiffs);
            } break;

            // The treads and risers of a stair (GetSubelementsOfHierarchicalElements lists them):
            // what API_StairTreadType and API_StairRiserType hold beyond their GDL object, whose
            // parameters GetGDLParametersOfElements reads.
            case API_TreadID:
                typeSpecificDetails.Add ("role", GS::UniString (elem.stairTread.role == APISR_Landing ? "Landing" : "Run"));
                typeSpecificDetails.Add ("visible", elem.stairTread.visible);
                typeSpecificDetails.Add ("isCustom", elem.stairTread.isCustom);
                typeSpecificDetails.Add ("nosingType", GS::UniString (elem.stairTread.nosingType == APITN_BySlanting ? "BySlanting" : "ByValue"));
                typeSpecificDetails.Add ("nosingValue", elem.stairTread.nosingValue);
                typeSpecificDetails.Add ("nosingSlant", elem.stairTread.nosingSlant);
                typeSpecificDetails.Add ("offset", elem.stairTread.offset);
                typeSpecificDetails.Add ("thickness", elem.stairTread.thickness);
                typeSpecificDetails.Add ("zOffset", elem.stairTread.zOffset);
                typeSpecificDetails.Add ("stairId", CreateGuidObjectState (elem.stairTread.owner));
                AddStairSubelementIdentity (elem.stairTread.libId, elem.stairTread.sequenceNumber, elem.stairTread.subElemId, typeSpecificDetails);
                break;

            case API_RiserID:
                typeSpecificDetails.Add ("role", GS::UniString (elem.stairRiser.role == APISR_Landing ? "Landing" : "Run"));
                typeSpecificDetails.Add ("visible", elem.stairRiser.visible);
                typeSpecificDetails.Add ("riserPosition", GS::UniString (elem.stairRiser.riserPosition == APIRP_BehindTread ? "BehindTread" : "OnTread"));
                typeSpecificDetails.Add ("crossSection", GS::UniString (elem.stairRiser.crossSect == APIRCS_Slanted ? "Slanted" : "Simple"));
                typeSpecificDetails.Add ("angle", elem.stairRiser.angle);
                typeSpecificDetails.Add ("offset", elem.stairRiser.offset);
                typeSpecificDetails.Add ("thickness", elem.stairRiser.thickness);
                typeSpecificDetails.Add ("stairId", CreateGuidObjectState (elem.stairRiser.owner));
                AddStairSubelementIdentity (elem.stairRiser.libId, elem.stairRiser.sequenceNumber, elem.stairRiser.subElemId, typeSpecificDetails);
                break;

            case API_StairID: {
                // The fields CreateStairs writes, read back (#823). The finishes and the
                // structure are modeled by the Stair's subelements (risers, treads and
                // structures, see GetSubelementsOfHierarchicalElements), not by the Stair
                // element itself. On a placed stair basePlane.basePoint is in model
                // coordinates: its z is the absolute elevation of the base, not the offset
                // from the home story CreateStairs writes (a stair created on the 6.4 story
                // reads 6.4, and read 12.8 as zCoordinate when the story level was added
                // again, #1561), and its x and y are the origin of the baseline's coords.
                // The floor plan and section display follows (#1788); no command writes it yet.
                const API_Coord3D& basePoint = elem.stair.basePlane.basePoint;
                // The going, the baseline and the outline all come from the stair's whole memo, read once.
                API_ElementMemo stairMemo = {};
                const GS::OnExit stairMemoGuard ([&stairMemo] () { ACAPI_DisposeElemMemoHdls (&stairMemo); });
                const bool hasStairMemo = ACAPI_Element_GetMemo (elem.header.guid, &stairMemo, APIMemoMask_All) == NoError;
                typeSpecificDetails.Add ("stepNum", static_cast<Int32> (elem.stair.stepNum));
                typeSpecificDetails.Add ("riserHeight", elem.stair.riserHeight);
                GS::Optional<double> going;
                if (hasStairMemo) {
                    going = GetStairGoing (stairMemo, elem.stair);
                }
                if (going.HasValue ()) {
                    typeSpecificDetails.Add ("treadDepth", going.Get ());
                }
                typeSpecificDetails.Add ("flightWidth", elem.stair.flightWidth);
                typeSpecificDetails.Add ("totalHeight", elem.stair.totalHeight);
                // The top offset, the locks and the rules (#2531). relativeTopStory is not reported:
                // ACAPI_Element_Get returns 0 in it even for a top-linked stair (tested on AC26 and AC28).
                typeSpecificDetails.Add ("topOffset", elem.stair.topOffset);
                typeSpecificDetails.Add ("treadDepthLocked", elem.stair.treadDepthLocked);
                typeSpecificDetails.Add ("totalHeightLocked", elem.stair.totalHeightLocked);
                typeSpecificDetails.Add ("rules", CreateStairRulesObjectState (elem.stair.rules));
                typeSpecificDetails.Add ("headroom", CreateStairHeadroomObjectState (elem.stair.stairHeadroomData));
                typeSpecificDetails.Add ("level", basePoint.z - GetZPos (elem.header.floorInd, 0.0, stories));
                typeSpecificDetails.Add ("zCoordinate", basePoint.z);
                typeSpecificDetails.Add ("finishVisible", elem.stair.finishVisible);
                // The other settings CreateStairs and ModifyStairs write (ApplyStairSettings), read
                // back with the same keys and values. The structure settings are left to the stair
                // structure reading, inputDirection to the baseline reading below.
                typeSpecificDetails.Add ("extraTopTread", elem.stair.extraTopTread);
                typeSpecificDetails.Add ("extraBottomTread", elem.stair.extraBottomTread);
                typeSpecificDetails.Add ("walkingLinePosition", GS::UniString (
                    elem.stair.walkingLinePosition == APILP_Left ? "Left" :
                    elem.stair.walkingLinePosition == APILP_Right ? "Right" :
                    elem.stair.walkingLinePosition == APILP_Center ? "Center" : "Auto"));
                typeSpecificDetails.Add ("walkingLineOffset", elem.stair.walkingLineOffset);
                typeSpecificDetails.Add ("walkingLineSymbolPosition", GS::UniString (
                    elem.stair.walkLineSymbPos == APISP_Center ? "Center" :
                    elem.stair.walkLineSymbPos == APISP_Custom ? "Custom" : "Auto"));
                typeSpecificDetails.Add ("numberingType", GS::UniString (elem.stair.numberingType == APISN_Risers ? "Risers" : "Treads"));
                typeSpecificDetails.Add ("uniformFinish", elem.stair.uniformFinish);
                typeSpecificDetails.Add ("uniformMonolithAttributes", elem.stair.uniformMonolithAttributes);
                typeSpecificDetails.Add ("uniformDrainings", elem.stair.uniformDrainings);
                {
                    const auto& treads = typeSpecificDetails.AddList<GS::ObjectState> ("treads");
                    const auto& risers = typeSpecificDetails.AddList<GS::ObjectState> ("risers");
                    for (const API_StairPartRoleID role : { APISR_Run, APISR_Landing }) {
                        const GS::UniString roleName (role == APISR_Landing ? "Landing" : "Run");
                        const API_StairTreadType& tread = elem.stair.tread[role];
                        GS::ObjectState treadOS ("role", roleName);
                        treadOS.Add ("visible", tread.visible);
                        treadOS.Add ("thickness", tread.thickness);
                        treadOS.Add ("offset", tread.offset);
                        treadOS.Add ("nosingType", GS::UniString (tread.nosingType == APITN_BySlanting ? "BySlanting" : "ByValue"));
                        treadOS.Add ("nosingValue", tread.nosingValue);
                        treadOS.Add ("nosingSlant", tread.nosingSlant);
                        treadOS.Add ("isCustom", tread.isCustom);
                        treadOS.Add ("zOffset", tread.zOffset);
                        treadOS.Add ("libraryPartGuid", APIGuidToString (tread.libId));
                        treads (treadOS);
                        const API_StairRiserType& riser = elem.stair.riser[role];
                        GS::ObjectState riserOS ("role", roleName);
                        riserOS.Add ("visible", riser.visible);
                        riserOS.Add ("thickness", riser.thickness);
                        riserOS.Add ("offset", riser.offset);
                        riserOS.Add ("crossSection", GS::UniString (riser.crossSect == APIRCS_Slanted ? "Slanted" : "Simple"));
                        riserOS.Add ("angle", riser.angle);
                        riserOS.Add ("position", GS::UniString (riser.riserPosition == APIRP_BehindTread ? "BehindTread" : "OnTread"));
                        riserOS.Add ("libraryPartGuid", APIGuidToString (riser.libId));
                        risers (riserOS);
                    }
                }
                if (hasStairMemo) {
                    AddStairBaseLineFromMemo (stairMemo, elem.stair.basePlane, typeSpecificDetails);
                } else {
                    typeSpecificDetails.AddList<GS::ObjectState> ("baseLinePoints");
                }
                typeSpecificDetails.Add ("basePlane", GS::ObjectState (
                    "origin", Create3DCoordinateObjectState (elem.stair.basePlane.basePoint),
                    "xAxis", Create3DCoordinateObjectState ({ elem.stair.basePlane.axisX.x, elem.stair.basePlane.axisX.y, elem.stair.basePlane.axisX.z }),
                    "yAxis", Create3DCoordinateObjectState ({ elem.stair.basePlane.axisY.x, elem.stair.basePlane.axisY.y, elem.stair.basePlane.axisY.z }),
                    "zAxis", Create3DCoordinateObjectState ({ elem.stair.basePlane.axisZ.x, elem.stair.basePlane.axisZ.y, elem.stair.basePlane.axisZ.z })));
                typeSpecificDetails.Add ("isMirrored", IsStairPlaneMirrored (elem.stair.basePlane));
                typeSpecificDetails.Add ("baselinePosition", StairLinePositionToString (elem.stair.baselinePosition));
                typeSpecificDetails.Add ("baselineOffset", elem.stair.baselineOffset);
                typeSpecificDetails.Add ("inputDirection", GS::UniString (elem.stair.inputDirection == APISD_Inverse ? "Inverse" : "Upward"));
                if (hasStairMemo) {
                    AddStairOutlineFromMemo (stairMemo, elem.stair.basePlane, typeSpecificDetails);
                }
                {
                    GS::ObjectState linkOS;
                    linkOS.Add ("homeStoryDifference", (Int32) elem.stair.linkToSettings.homeStoryDifference);
                    linkOS.Add ("newCreationMode", elem.stair.linkToSettings.newCreationMode);
                    typeSpecificDetails.Add ("linkToSettings", linkOS);
                }
                typeSpecificDetails.Add ("uniformLeftRightSideSupports", GS::ObjectState (
                    "run", elem.stair.uniformLeftRightSideSupports[APISR_Run],
                    "landing", elem.stair.uniformLeftRightSideSupports[APISR_Landing]));
                AddStairFloorPlanDetails (elem.stair, typeSpecificDetails);
                AddStairStructures (elem.stair, typeSpecificDetails);
            } break;

            case API_StairStructureID:
                // A structure subelement of a stair (#2866), with the keys of the stair's
                // structures: the values Archicad solved for this part.
                AddStairStructureDetails (elem.stairStructure, elem.stairStructure.role, elem.stairStructure.side, typeSpecificDetails);
                AddStairSubelementIdentity (elem.stairStructure.libId, elem.stairStructure.sequenceNumber, elem.stairStructure.subElemId, typeSpecificDetails);
                typeSpecificDetails.Add ("isLanding", elem.stairStructure.isLanding);
                break;

            case API_CutPlaneID: {
                // The fields CreateSections writes, read back (#1607).
                typeSpecificDetails.Add ("name", GS::UniString (elem.cutPlane.segment.cutPlName));
                typeSpecificDetails.Add ("idStr", GS::UniString (elem.cutPlane.segment.cutPlIdStr));
                AddSectionLinesFromMemo (elem.header.guid, static_cast<GSSize> (elem.cutPlane.segment.nMainCoord), static_cast<GSSize> (elem.cutPlane.segment.nDistCoord), static_cast<GSSize> (elem.cutPlane.segment.nDepthCoord), typeSpecificDetails);
            } break;

            case API_ElevationID: {
                // API_ElevationType is API_CutPlaneType, and an elevation keeps its lines in the
                // same memo fields as a section, so the section reader applies as it is.
                typeSpecificDetails.Add ("name", GS::UniString (elem.elevation.segment.cutPlName));
                typeSpecificDetails.Add ("idStr", GS::UniString (elem.elevation.segment.cutPlIdStr));
                AddSectionLinesFromMemo (elem.header.guid, static_cast<GSSize> (elem.elevation.segment.nMainCoord), static_cast<GSSize> (elem.elevation.segment.nDistCoord), static_cast<GSSize> (elem.elevation.segment.nDepthCoord), typeSpecificDetails);
            } break;

            case API_InteriorElevationID:
                // The interior elevation's settings and its segments, each with its lines and
                // the keys of SectionElevationDetails (#2851).
                AddInteriorElevationDetails (elem, typeSpecificDetails);
                break;

            case API_OpeningID:
                // The opening's own settings are read by GetOpeningDetails (#2629).
                typeSpecificDetails.Add ("error", "The details of an Opening are not returned here; use GetOpeningDetails. The id, layerIndex and the other common fields above are the Opening's.");
                break;

            // Junctions and accessories have no geometry of their own in API_Element: they are GDL
            // objects placed by their curtain wall (their parameters are read by
            // GetGDLParametersOfElements, their library part by the libraryPartUnId field).
            case API_CurtainWallJunctionID:
                typeSpecificDetails.Add ("category", GS::UniString (elem.cwJunction.category == APICWJunC_Custom ? "Custom" : "System"));
                typeSpecificDetails.Add ("flipped", elem.cwJunction.flipped);
                typeSpecificDetails.Add ("clampingFrameCount", static_cast<Int32> (elem.cwJunction.clampFramesNum));
                typeSpecificDetails.Add ("clampingPanelCount", static_cast<Int32> (elem.cwJunction.clampPanelsNum));
                typeSpecificDetails.Add ("curtainWallId", CreateGuidObjectState (elem.cwJunction.owner));
                // Read only, under the names of CurtainWallMemberInfo (#3772).
                typeSpecificDetails.Add ("pen", static_cast<Int32> (elem.cwJunction.pen));
                typeSpecificDetails.Add ("hasLibraryPart", elem.cwJunction.hasSymbol);
                typeSpecificDetails.Add ("libraryPartGuid", APIGuidToString (elem.cwJunction.symbolID));
                typeSpecificDetails.Add ("clampingFrameOrientationCount", static_cast<Int32> (elem.cwJunction.clampFrameOrientsNum));
                break;

            case API_CurtainWallAccessoryID:
                typeSpecificDetails.Add ("category", GS::UniString (elem.cwAccessory.category == APICWAccC_Custom ? "Custom" : "System"));
                typeSpecificDetails.Add ("flipped", elem.cwAccessory.flipped);
                typeSpecificDetails.Add ("referenceFrameId", CreateGuidObjectState (elem.cwAccessory.refFrame));
                typeSpecificDetails.Add ("curtainWallId", CreateGuidObjectState (elem.cwAccessory.owner));
                // Read only, under the names of the curtain wall's accessoryInfo (#3772).
                typeSpecificDetails.Add ("pen", static_cast<Int32> (elem.cwAccessory.pen));
                typeSpecificDetails.Add ("hasLibraryPart", elem.cwAccessory.hasSymbol);
                typeSpecificDetails.Add ("libraryPartGuid", APIGuidToString (elem.cwAccessory.symbolID));
                break;

#ifdef ServerMainVers_2800
            case API_ExternalElemID: {
                // An MEP element: its details as the MEP commands give them (GetMEPRoutingElements,
                // GetMEPElementDetails). An external element of another add-on stays unsupported.
                const std::optional<GS::ObjectState> mepDetails = GetDetailsOfMEPElement (elem.header);
                if (!mepDetails.has_value ()) {
                    typeSpecificDetails.Add ("error", "Not yet supported element type");
                } else if (const GS::ObjectState* error = mepDetails->Get ("error"); error != nullptr) {
                    GS::UniString message;
                    error->Get ("message", message);
                    typeSpecificDetails.Add ("error", message);
                } else {
                    typeSpecificDetails = mepDetails.value ();
                }
            } break;
#endif

            default:
                typeSpecificDetails.Add ("error", "Not yet supported element type");
                break;
        }

        detailsOfElement.Add ("details", typeSpecificDetails);
        if (isFieldRequested ("floorPlanPolygons") && CanHaveFloorPlanCutFill (typeID)) {
            AddFloorPlanPolygonsIfAvailable (elem.header.guid, detailsOfElement);
        }

        detailsOfElements (detailsOfElement);
    }

    AddCancelledField (response, progress);
    return response;
}

SetDetailsOfElementsCommand::SetDetailsOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetDetailsOfElementsCommand::GetName () const
{
    return "SetDetailsOfElements";
}

GS::Optional<GS::UniString> SetDetailsOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementsWithDetails": {
                "type": "array",
                "description": "The elements with parameters.",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": {
                            "$ref": "#/ElementId"
                        },
                        "details": {
                            "type": "object",
                            "description": "Details of an element.",
                            "properties": {
                                "id": {
                                    "type": "string",
                                    "description": "The Element ID (the ID field of the element's Settings dialog, shown in schedules and labels). The same string GetDetailsOfElements returns as id."
                                },
                                "floorIndex": {
                                    "type": "number"
                                },
                                "keepPosition": {
                                    "type": "boolean",
                                    "description": "Optional, only with floorIndex. When true, the element keeps its place in the model when its home story changes: it is moved back vertically by the level difference of the two stories (as MoveElements would), and the Openings (Opening tool) cut into it get their anchor altitude changed so they stay at the same height. Doors, windows and skylights follow their wall or roof. Default is false: the element keeps its height above its home story and moves with it. A Railing is read back on its new home story after the change, and when Archicad did not keep it there at that height, the item fails and the railing is put back on its old story."
                                },
                                "layerIndex": {
                                    "type": "number"
                                },
                                "drawIndex": {
                                    "type": "number",
                                    "description": "The element's level in Archicad's Display Order (Bring Forward, Send Backward): a whole number from 1 to 14, where an element of a higher level is drawn over one of a lower level (1 is the back, 14 the front), or 0 to reset the element to the default level of its type (Reset Display Order), e.g. 6 for a fill. Only the level changes; among the elements of the same level the element keeps its place. Doors, windows and skylights cannot go below level 7 or below their wall or roof. Any other value (15, -1, 2.5) gives an error item and changes nothing of the element. A level Archicad does not keep (below 7 or below the host for a door, window or skylight; an Opening (Opening tool) element cannot be moved) is an error that names the level the element stayed on; the other details given are applied."
                                },
                                "typeSpecificDetails": {
                                    "$ref": "#/TypeSpecificSettings"
                                }
                            },
                            "additionalProperties": false,
                            "required": []
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "elementId",
                        "details"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "elementsWithDetails"
        ]
    })";
}

GS::Optional<GS::UniString> SetDetailsOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

// ============================================================
// drawIndex repositioning — implementation notes
// ============================================================
//
// WHY NOT ACAPI_Element_Change WITH drwIndex MASK
// ------------------------------------------------
// ACAPI_Element_Change silently ignores the drwIndex field even when the
// mask bit is set (confirmed Graphisoft bug, AC27). The only working API
// is ACAPI_Grouping_Tool with the following commands:
//   APITool_BringForward  (+1, reliable)
//   APITool_SendBackward  (-1, reliable)
//   APITool_ResetOrder    (→ class default, unreliable for some types — see below)
//
// DEAD ENDS (do not reintroduce)
// --------------------------------
//   APITool_BringToFront : unreliable on Wall and its sub-elements; causes
//                          unexpected level jumps. Removed from all strategies.
//   APITool_SendToBack   : does NOT reliably reach level 1. In sparse files
//                          it stops at 2 or 3. Removed from all strategies.
//
// STRATEGIES FOR NORMAL ELEMENTS
// --------------------------------
// Target clamped to [1, 14]. Two strategies, cheapest wins:
//   Direct  : |target - current| × BringForward or SendBackward
//   ViaReset: 1 ResetOrder + |target - classDefault| steps
//             (disabled for Morph, Railing, PolyLine — ResetOrder is a no-op
//              for these types; a simulated default from GetDefaultDrwIndex is
//              used instead if they need to reach their default level)
//
// CLASS DEFAULTS (per ArchiCAD documentation, levels 1-4 and 11-14 are void)
//   5  : Drawing
//   6  : Hatch, Zone
//   7  : Wall, Slab, Roof, Shell, Morph, Mesh, Column, CurtainWall, Stair,
//         Railing, Door, Window, Skylight, Opening
//   8  : Lamp, Object
//   9  : Line, Arc, Spline, PolyLine, Beam, Hotspot, ChangeMarker, Detail,
//         Worksheet
//   10 : Dimension (all types), Label, Text, CutPlane, Elevation,
//         InteriorElevation
//
// OPENINGS (Door, Window, Skylight) — special case
// --------------------------------------------------
// ArchiCAD enforces a hard minimum of 7 for elements embedded in a host
// (wall or roof/shell). Levels 1-6 are unreachable regardless of strategy.
//
// Host types by opening type:
//   Door   → Wall
//   Window → Wall
//   Skylight → Roof or Shell
//
// Levels 8-14 require indirect host manipulation:
//   1. Step host UP  (target - hostOriginal) × BringForward  → opening follows
//   2. Step host DOWN the same number of times × SendBackward → host returns,
//      opening stays elevated (the two are decoupled once host passes the
//      opening's natural level)
//
// Reset (drawIndex = 0) on an elevated opening is a no-op via direct
// ResetOrder. It must be applied to the HOST instead, which resets all its
// openings to level 7.
//
// Reverse host lookup (opening → host) uses the owner guid stored directly on
// the opening element (API_WindowType::owner for door/window, API_SkylightType::owner
// for skylight) via ACAPI_Element_Get — no need to scan hosts.
//
// BATCH ORDERING CONSTRAINT
// --------------------------
// Openings are processed before all other elements within the same batch.
// This ensures the host manipulation reads the host's pre-batch position, not
// a position already shifted by another element in the same call.
//
// KNOWN LIMITATIONS
// -----------------
// • Door/Window/Skylight: levels 1-6 are unreachable (ArchiCAD constraint).
// • An opening cannot be below its host's current level. If the host wall/roof
//   is at level 9, the opening cannot reach levels 7 or 8.
// • Multiple openings in the same host wall/roof with different targets in a
//   single batch: all will end up at the same level (the last one processed),
//   because moving the host affects all its openings simultaneously.
// • Opening (API_OpeningID, generic void): completely immovable. All
//   Grouping_Tool calls are no-ops. ArchiCAD displays level 0 for these
//   elements (outside the 1-14 ordering system); the API may report 7
//   (class default) but the actual display order cannot be changed. Likely
//   due to multi-host nature (can span Wall, Slab, Roof, Shell, Beam, Column).
// • Morph, Railing, PolyLine: ResetOrder is a no-op; reset (drawIndex = 0)
//   is simulated by stepping from current position to the class default.
// • A level 1-14 the element did not reach is read back and reported as a
//   failed execution result (DescribeDrawIndexNotApplied, #3495); a reset is
//   not checked.
// ============================================================

static bool IsOpeningType (const API_Elem_Head& head)
{
    switch (GetElemTypeId (head)) {
        case API_DoorID:
        case API_WindowID:
        case API_SkylightID: return true;
        default:             return false;
    }
}

static bool IsResetOrderReliable (const API_Elem_Head& head)
{
    switch (GetElemTypeId (head)) {
        case API_MorphID:
        case API_RailingID:
        case API_PolyLineID: return false;
        default:             return true;
    }
}

static Int32 GetDefaultDrwIndex (const API_Elem_Head& head)
{
    switch (GetElemTypeId (head)) {
        case API_DrawingID:                                                      return 5;
        case API_HatchID:     case API_ZoneID:                                   return 6;
        case API_WallID:      case API_SlabID:      case API_RoofID:
        case API_ShellID:     case API_MorphID:     case API_MeshID:
        case API_ColumnID:    case API_CurtainWallID: case API_StairID:
        case API_RailingID:   case API_DoorID:      case API_WindowID:
        case API_SkylightID:  case API_OpeningID:                                return 7;
        case API_LampID:      case API_ObjectID:                                 return 8;
        case API_LineID:      case API_ArcID:       case API_SplineID:
        case API_PolyLineID:  case API_BeamID:      case API_HotspotID:
        case API_ChangeMarkerID: case API_DetailID: case API_WorksheetID:        return 9;
        case API_DimensionID: case API_RadialDimensionID:
        case API_LevelDimensionID: case API_AngleDimensionID:
        case API_LabelID:     case API_TextID:      case API_CutPlaneID:
        case API_ElevationID: case API_InteriorElevationID:                      return 10;
        default:                                                                  return 7;
    }
}

static void ApplyDrawIndexStrategy (GS::Array<API_Guid>& guids, const API_Elem_Head& head, Int32 target, Int32 current)
{
    target = GS::Max (1, GS::Min (target, 14));
    const Int32 defaultLevel = GetDefaultDrwIndex (head);
    const Int32 directCost   = GS::Abs (target - current);
    const Int32 viaResetCost = IsResetOrderReliable (head)
                             ? 1 + GS::Abs (target - defaultLevel)
                             : INT_MAX;

    if (viaResetCost < directCost) {
        ACAPI_Grouping_Tool (guids, APITool_ResetOrder, nullptr);
        const API_ToolCmdID step = (target > defaultLevel) ? APITool_BringForward : APITool_SendBackward;
        for (Int32 i = 0; i < GS::Abs (target - defaultLevel); ++i)
            ACAPI_Grouping_Tool (guids, step, nullptr);
    } else {
        const API_ToolCmdID step = (target > current) ? APITool_BringForward : APITool_SendBackward;
        for (Int32 i = 0; i < directCost; ++i)
            ACAPI_Grouping_Tool (guids, step, nullptr);
    }
}

void MoveElementToDrawIndex (const API_Elem_Head& head, Int32 target)
{
    GS::Array<API_Guid> guids = { head.guid };
    if (target == 0 && IsResetOrderReliable (head)) {
        ACAPI_Grouping_Tool (guids, APITool_ResetOrder, nullptr);
    } else {
        const Int32 resolvedTarget = (target == 0) ? GetDefaultDrwIndex (head) : target;
        ApplyDrawIndexStrategy (guids, head, resolvedTarget, (Int32) head.drwIndex);
    }
}

static GS::HashTable<API_Guid, API_Guid> BuildOpeningToHostMap (const GS::HashSet<API_Guid>& targetGuids)
{
    GS::HashTable<API_Guid, API_Guid> result;
    for (const API_Guid& guid : targetGuids) {
        API_Element elem = {};
        elem.header.guid = guid;
        if (ACAPI_Element_Get (&elem) != NoError)
            continue;

        switch (GetElemTypeId (elem.header)) {
            case API_DoorID:
            case API_WindowID:   result.Add (guid, elem.window.owner);   break;
            case API_SkylightID: result.Add (guid, elem.skylight.owner); break;
            default: break;
        }
    }
    return result;
}

// JSON has no separate integer type, so clients routinely send 2.0 where an index is
// expected. GS::ObjectState::Get with an integer target rejects such a value, which used to
// drop the field without any error (#530). This accepts a floating point value as well and
// floors it - std::floor, not truncation, so a negative index (stories below 0) rounds the
// same way as a positive one.
template <typename IntType>
static bool GetIndexValue (const GS::ObjectState& os, const char* fieldName, IntType& target)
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

// drawIndex of SetDetailsOfElements is a Display Order level: 1 (back) to 14 (front), or 0 for the
// element type's default level. Any other value used to be answered with success: 15 and -1 changed
// nothing, 15 was clamped to 14 and 2.5 floored to 2 (#3494). A whole number given as 2.0 is
// accepted. Returns false and the error message when drawIndex is given and is not such a level;
// target is left as it is when drawIndex is not given.
static bool GetDrawIndexTarget (const GS::ObjectState& details, short& target, GS::UniString& errorMessage)
{
    if (!details.Contains ("drawIndex")) {
        return true;
    }
    double value = 0.0;
    Int32 intValue = 0;
    if (details.Get ("drawIndex", intValue)) {
        value = intValue;
    } else if (!details.Get ("drawIndex", value)) {
        errorMessage = "drawIndex must be a whole number from 0 to 14; nothing of the element was changed.";
        return false;
    }
    if (value < 0.0 || value > 14.0 || std::floor (value) != value) {
        errorMessage = GS::UniString::Printf (
            "drawIndex must be a whole number from 0 to 14 (1 is the back, 14 the front, 0 resets the element to the default level of its type), not %g; nothing of the element was changed.",
            value);
        return false;
    }
    target = static_cast<short> (value);
    return true;
}

// The memo of a polyline with one contour, used by SetDetailsOfElements and SplitElements: a dummy
// (-1, 0) point at index 0, then the points, one vertex ID per point. vertexIDs[0] must hold the
// largest vertex ID of the shape (not be left at 0): without it Archicad answers APIERR_BADPOLY
// even when the points are written back unchanged. Sets poly only when every handle was allocated.
static bool BuildPolyLineMemo (const GS::Array<GS::ObjectState>& coordinates, const GS::Array<GS::ObjectState>& arcs, API_Polygon& poly, API_ElementMemo& memo)
{
    const GS::Array<API_PolyArc> polyArcs = GetPolyArcs (arcs, 1);
    const Int32 nCoords = (Int32) coordinates.GetSize ();
    memo.coords    = reinterpret_cast<API_Coord**>   (BMAllocateHandle ((nCoords + 1) * sizeof (API_Coord), ALLOCATE_CLEAR, 0));
    memo.pends     = reinterpret_cast<Int32**>       (BMAllocateHandle (2 * sizeof (Int32), ALLOCATE_CLEAR, 0));
    memo.parcs     = reinterpret_cast<API_PolyArc**> (BMAllocateHandle (polyArcs.GetSize () * sizeof (API_PolyArc), ALLOCATE_CLEAR, 0));
    memo.vertexIDs = reinterpret_cast<UInt32**>      (BMAllocateHandle ((nCoords + 1) * sizeof (UInt32), ALLOCATE_CLEAR, 0));
    if (memo.coords == nullptr || memo.pends == nullptr || memo.vertexIDs == nullptr) {
        return false;
    }
    (*memo.coords)[0] = { -1.0, 0.0 };
    (*memo.vertexIDs)[0] = (UInt32) nCoords;
    for (Int32 i = 0; i < nCoords; ++i) {
        (*memo.coords)[i + 1] = Get2DCoordinateFromObjectState (coordinates[i]);
        (*memo.vertexIDs)[i + 1] = (UInt32) (i + 1);
    }
    (*memo.pends)[0] = 0;
    (*memo.pends)[1] = nCoords;
    if (memo.parcs != nullptr) {
        Int32 iArc = 0;
        for (const API_PolyArc& a : polyArcs) {
            (*memo.parcs)[iArc++] = a;
        }
    }
    poly.nCoords = nCoords;
    poly.nSubPolys = 1;
    poly.nArcs = (Int32) polyArcs.GetSize ();
    return true;
}

// The Drawing settings of Pens and Colors and of the anchor (#2230) a SetDetailsOfElements call
// gave. ACAPI_Element_Change can return NoError and keep a value it does not take (as it does
// with drawingScale, #1476), so they are read back and a value not taken is named.
struct RequestedDrawingSettings {
    GS::Optional<API_PenTableUsageModeValues> penTableUsageMode;
    GS::Optional<Int32>                       penTableIndex;
    GS::Optional<API_ColorModeValues>         colorMode;
    GS::Optional<bool>                        isTransparentBk;
    GS::Optional<double>                      rasterizeDPI;
    GS::Optional<bool>                        useOwnOrigoAsAnchor;
    GS::Optional<bool>                        manualUpdate;
    // Drawing Settings > Title (#3693).
    GS::Optional<API_TitlePreviewModes>       titlePreviewMode;
    GS::Optional<bool>                        titleUseUniformTextFormat;
    GS::Optional<short>                       titleFont;
    GS::Optional<unsigned short>              titleFaceBits;
    GS::Optional<short>                       titleTextPen;
    GS::Optional<double>                      titleTextSize;
    GS::Optional<bool>                        titleFlipped;
    GS::Optional<bool>                        titleUseUniformSymbolPens;
    GS::Optional<short>                       titlePen;

    bool HasValue () const
    {
        return penTableUsageMode.HasValue () || penTableIndex.HasValue () || colorMode.HasValue () ||
            isTransparentBk.HasValue () || rasterizeDPI.HasValue () || useOwnOrigoAsAnchor.HasValue () ||
            manualUpdate.HasValue () || titlePreviewMode.HasValue () || titleUseUniformTextFormat.HasValue () ||
            titleFont.HasValue () || titleFaceBits.HasValue () || titleTextPen.HasValue () ||
            titleTextSize.HasValue () || titleFlipped.HasValue () || titleUseUniformSymbolPens.HasValue () ||
            titlePen.HasValue ();
    }

    // The names of the given settings the drawing does not have, comma separated; empty when all were taken.
    GS::UniString NotApplied (const API_DrawingType& drawing) const
    {
        GS::Array<GS::UniString> names;
        if (penTableUsageMode.HasValue () && drawing.penTableUsageMode != *penTableUsageMode)
            names.Push ("penTableUsageMode");
        if (penTableIndex.HasValue () && GetAttributeIndex (drawing.penTableIndex) != *penTableIndex)
            names.Push ("penTableIndex");
        if (colorMode.HasValue () && drawing.colorMode != *colorMode)
            names.Push ("colorMode");
        if (isTransparentBk.HasValue () && drawing.isTransparentBk != *isTransparentBk)
            names.Push ("isTransparentBackground");
        if (rasterizeDPI.HasValue () && GS::Abs (drawing.rasterizeDPI - *rasterizeDPI) > 1e-6)
            names.Push ("rasterizeDPI");
        if (useOwnOrigoAsAnchor.HasValue () && drawing.useOwnOrigoAsAnchor != *useOwnOrigoAsAnchor)
            names.Push ("useOwnOriginAsAnchor");
        if (manualUpdate.HasValue () && drawing.manualUpdate != *manualUpdate)
            names.Push ("manualUpdate");
        if (titlePreviewMode.HasValue () && drawing.title.previewMode != *titlePreviewMode)
            names.Push ("titlePreviewMode");
        if (titleUseUniformTextFormat.HasValue () && drawing.title.useUniformTextFormat != *titleUseUniformTextFormat)
            names.Push ("titleUseUniformTextFormat");
        if (titleFont.HasValue () && drawing.title.font != *titleFont)
            names.Push ("titleFontIndex");
        if (titleFaceBits.HasValue () && drawing.title.faceBits != *titleFaceBits)
            names.Push ("titleBold, titleItalic or titleUnderline");
        if (titleTextPen.HasValue () && drawing.title.textPen != *titleTextPen)
            names.Push ("titleTextPenIndex");
        if (titleTextSize.HasValue () && GS::Abs (drawing.title.textSize - *titleTextSize) > 1e-6)
            names.Push ("titleTextSize");
        if (titleFlipped.HasValue () && drawing.title.flipped != *titleFlipped)
            names.Push ("titleFlipped");
        if (titleUseUniformSymbolPens.HasValue () && drawing.title.useUniformSymbolPens != *titleUseUniformSymbolPens)
            names.Push ("titleUseUniformSymbolPens");
        if (titlePen.HasValue () && drawing.title.pen != *titlePen)
            names.Push ("titlePenIndex");

        GS::UniString result;
        for (const GS::UniString& name : names) {
            if (!result.IsEmpty ())
                result += ", ";
            result += name;
        }
        return result;
    }
};

// Archicad (29 and 30 seen, 26 for windows and doors) keeps a window, door or Opening on the layer of the element it is cut into:
// a new layer of the opening itself is not kept (a window's) or refused (an Opening's), and a new
// layer of the wall moves its openings with it.
static const char* const OpeningFollowsHostLayerNote = "This Archicad keeps a window, door or Opening on the layer of the element it is cut into; set the layer of that element instead.";

// Reported live (#2824): ACAPI_Element_Change returns NoError for a new layer or story of a
// Curtain Wall frame or panel and keeps the old one, because these parts follow their Curtain
// Wall. The header is read back so a value not taken is reported, not answered with success.
// Returns the error message, or an empty string when everything given was applied.
static GS::UniString DescribeHeaderNotApplied (const API_Elem_Head&       elemHead,
                                               const GS::Optional<short>& requestedFloorIndex,
                                               const GS::Optional<Int32>& requestedLayerIndex)
{
    API_Elem_Head changedHead = {};
    changedHead.guid = elemHead.guid;
    if (ACAPI_Element_GetHeader (&changedHead) != NoError) {
        return GS::UniString ();
    }

    GS::UniString notApplied;
    if (requestedLayerIndex.HasValue () && GetAttributeIndex (changedHead.layer) != *requestedLayerIndex) {
        notApplied += GS::UniString::Printf ("layerIndex (it stayed %d instead of %d)",
            static_cast<int> (GetAttributeIndex (changedHead.layer)), static_cast<int> (*requestedLayerIndex));
    }
    if (requestedFloorIndex.HasValue () && changedHead.floorInd != *requestedFloorIndex) {
        if (!notApplied.IsEmpty ())
            notApplied += " and ";
        notApplied += GS::UniString::Printf ("floorIndex (it stayed %d instead of %d)",
            static_cast<int> (changedHead.floorInd), static_cast<int> (*requestedFloorIndex));
    }
    if (notApplied.IsEmpty ()) {
        return GS::UniString ();
    }

    GS::UniString message = "Archicad did not apply " + notApplied + ".";
    switch (GetElemTypeId (changedHead)) {
        case API_CurtainWallFrameID:
        case API_CurtainWallPanelID:
        case API_CurtainWallJunctionID:
        case API_CurtainWallAccessoryID:
            message += " The layer and story of a Curtain Wall frame, panel, junction or accessory follow its Curtain Wall; set them on the Curtain Wall.";
            break;
        case API_WindowID:
        case API_DoorID:
        case API_OpeningID:
            message += " " + GS::UniString (OpeningFollowsHostLayerNote);
            break;
        default:
            message += " If the element is a part of another element (of a Stair, Railing, Beam or Column, for example), its layer and story follow that element; set them on it.";
            break;
    }
    message += " The other details given were applied.";
    return message;
}

// The Display Order commands (ACAPI_Grouping_Tool) do not fail when Archicad keeps the element
// where it was: a door, window or skylight never goes below 7 or below its host, and an Opening
// tool element does not move at all (see the notes above). The level is read back so a drawIndex
// not taken is reported, not answered with success (#3495). elem is the element as it was read
// before the change, for the host of a door, window or skylight. Returns the error message, or an
// empty string when the element is on the requested level. A reset (drawIndex 0) is not checked.
static GS::UniString DescribeDrawIndexNotApplied (const API_Element& elem, short requestedDrawIndex)
{
    if (requestedDrawIndex <= 0) {
        return GS::UniString ();
    }
    const Int32 expected = GS::Max (1, GS::Min ((Int32) requestedDrawIndex, 14));

    API_Elem_Head changedHead = {};
    changedHead.guid = elem.header.guid;
    if (ACAPI_Element_GetHeader (&changedHead) != NoError || (Int32) changedHead.drwIndex == expected) {
        return GS::UniString ();
    }

    GS::UniString message = GS::UniString::Printf ("Archicad did not apply drawIndex: the element stayed on display order level %d instead of %d.",
        static_cast<int> (changedHead.drwIndex), static_cast<int> (expected));
    switch (GetElemTypeId (elem.header)) {
        case API_DoorID:
        case API_WindowID:
        case API_SkylightID: {
            API_Elem_Head hostHead = {};
            hostHead.guid = (GetElemTypeId (elem.header) == API_SkylightID) ? elem.skylight.owner : elem.window.owner;
            if (ACAPI_Element_GetHeader (&hostHead) == NoError) {
                message += GS::UniString::Printf (" A door, window or skylight cannot go below level 7, nor below its host wall or roof, which is on level %d.",
                    static_cast<int> (hostHead.drwIndex));
            } else {
                message += " A door, window or skylight cannot go below level 7, nor below its host wall or roof.";
            }
            message += " drawIndex 0 resets its host and the host's openings to their default level.";
        } break;
        case API_OpeningID:
            message += " The display order of an Opening (Opening tool) element cannot be changed.";
            break;
        default:
            break;
    }
    message += " The other details given were applied.";
    return message;
}

// A value of a wall that was asked for. Archicad can keep another one with NoError: a trapezoid wall of a
// composite gets no thinner than the composite, whatever begThickness and endThickness say.
struct RequestedWallValue {
    const char* name;
    double API_WallType::* field;
    double value;
};

// The requested values the wall does not have after the change, such as "begThickness (it is 0.3, not 0.2)".
static GS::UniString DescribeWallValuesNotApplied (const API_Guid& wallGuid, const std::vector<RequestedWallValue>& requestedValues)
{
    GS::UniString notApplied;
    API_Element wall = {};
    wall.header.guid = wallGuid;
    if (requestedValues.empty () || ACAPI_Element_Get (&wall) != NoError) {
        return notApplied;
    }
    for (const RequestedWallValue& requested : requestedValues) {
        const double current = wall.wall.*(requested.field);
        if (GS::Abs (current - requested.value) > EPS) {
            notApplied += (notApplied.IsEmpty () ? "" : ", ") + GS::UniString::Printf ("%s (it is %g, not %g)", requested.name, current, requested.value);
        }
    }
    return notApplied;
}

// begThickness and endThickness set the two ends of a trapezoid wall. Any other wall has one thickness (a
// polygonal wall none), so another value than the one GetDetailsOfElements returns for it is an error; the
// same value is accepted, so what was read can be written back. Empty when there is nothing to report.
static GS::UniString GetNotTrapezoidThicknessError (const GS::ObjectState& details, const API_WallType& wall)
{
    const bool isPolygonal = wall.type == APIWtyp_Poly;
    const GS::Pair<const char*, double> currentValues[] = {
        { "begThickness", isPolygonal ? 0.0 : wall.thickness },
        { "endThickness", isPolygonal ? 0.0 : wall.thickness1 }
    };
    for (const GS::Pair<const char*, double>& current : currentValues) {
        double requested = 0.0;
        if (details.Get (current.first, requested) && GS::Abs (requested - current.second) > EPS) {
            return GS::UniString::Printf ("%s sets one end of a trapezoid wall, and this wall is not one: it is %g, not %g. Nothing of the wall was changed.",
                current.first, current.second, requested);
        }
    }
    return GS::EmptyUniString;
}

GS::ObjectState SetDetailsOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elementsWithDetails;
    parameters.Get ("elementsWithDetails", elementsWithDetails);

    struct RailingStoryCheck {
        UIndex      resultIndex;
        API_Guid    guid;
        short       floorInd;
        double      bottom;
        short       oldFloorInd;
        double      oldBottom;
    };
    GS::Array<RailingStoryCheck> railingStoryChecks;

    // Pre-scan: identify openings (Door/Window/Skylight) that need host manipulation:
    //   - target > 7  : elevate via host (step up, step back)
    //   - target == 0 : reset via host ResetOrder (direct ResetOrder on opening doesn't work when elevated)
    GS::HashSet<API_Guid> openingsNeedingHost;
    for (const GS::ObjectState& ewd : elementsWithDetails) {
        const GS::ObjectState* eid = ewd.Get ("elementId");
        const GS::ObjectState* det = ewd.Get ("details");
        if (eid == nullptr || det == nullptr) continue;
        short tgt = -1;
        GetIndexValue (*det, "drawIndex", tgt);
        if (tgt > 0 && tgt <= 7) continue;   // 1-7: no host needed
        API_Element hdr = {};
        hdr.header.guid = GetGuidFromObjectState (*eid);
        if (ACAPI_Element_GetHeader (&hdr.header) != NoError) continue;
        if (IsOpeningType (hdr.header))
            openingsNeedingHost.Add (hdr.header.guid);
    }
    const GS::HashTable<API_Guid, API_Guid> openingToHost = BuildOpeningToHostMap (openingsNeedingHost);

    // Process openings first so host manipulation starts from the host's natural position,
    // not a position already shifted by another element in the same batch. The items are
    // kept by their index in the input, as their results are returned in that order.
    GS::Array<UIndex> sortedIndices;
    GS::Array<UIndex> otherIndices;
    for (UIndex i = 0; i < elementsWithDetails.GetSize (); ++i) {
        const GS::ObjectState* eid = elementsWithDetails[i].Get ("elementId");
        if (eid != nullptr && openingsNeedingHost.Contains (GetGuidFromObjectState (*eid))) {
            sortedIndices.Push (i);
        } else {
            otherIndices.Push (i);
        }
    }
    sortedIndices.Append (otherIndices);

    // The results, added to the response at the end, so a railing that Archicad did not keep on its
    // new home story at its height can still fail its item after the undo step (#4518).
    GS::Array<GS::ObjectState> results;
    results.SetSize (elementsWithDetails.GetSize ());
    UIndex currentIndex = 0;
    const auto executionResults = [&results, &currentIndex] (const GS::ObjectState& result) {
        results[currentIndex] = result;
    };

    ElementChangeReporter changeReporter;
    for (const GS::ObjectState& ewd : elementsWithDetails) {
        const GS::ObjectState* eid = ewd.Get ("elementId");
        if (eid != nullptr) {
            changeReporter.Add (GetGuidFromObjectState (*eid));
        }
    }

    // The story levels, for keepPosition.
    const Stories stories = GetStories ();

    CommandProgress progress ("Setting element details", static_cast<UInt32> (sortedIndices.GetSize ()));
    UInt32 done = 0;
    CallUndoableCommand ("SetDetailsOfElementsCommand", [&]() -> GSErrCode {
        // Archicad finds an element of another 2D database (a 3D Document, a worksheet, a detail,
        // a layout ...) from the current one, but its changes and draw order tools then answer
        // NoError and leave it untouched (#3549). So the current database is switched to the one
        // that contains such an element for its change, as GetDetailsOfElements does with
        // readFromOtherDatabases, and the starting database is put back before the next element
        // and on every exit path. Floor plan elements (model elements too) are changed from the
        // starting database, as before.
        API_DatabaseInfo startingDatabase = {};
        const bool hasStartingDatabase = ACAPI_Database_GetCurrentDatabase (&startingDatabase) == NoError;
        API_DatabaseInfo currentDatabase = startingDatabase;
        bool databaseSwitched = false;
        const GS::OnExit restoreDatabase ([&] () {
            if (databaseSwitched) {
                ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
            }
        });

        for (const UIndex index : sortedIndices) {
            if (!progress.Step (done++)) {
                return APIERR_CANCEL;
            }
            currentIndex = index;
            const GS::ObjectState& elementWithDetails = elementsWithDetails[index];
            const GS::ObjectState* elementId = elementWithDetails.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            if (databaseSwitched) {
                ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
                currentDatabase = startingDatabase;
                databaseSwitched = false;
            }
            if (hasStartingDatabase) {
                const API_Guid elemGuid = GetGuidFromObjectState (*elementId);
                const GS::Optional<GS::UniString> otherDatabase = GetOtherDatabaseOfElement (elemGuid);
                if (otherDatabase.HasValue ()) {
                    const GSErrCode switchErr = ChangeToContainingDatabase (elemGuid, currentDatabase);
                    if (switchErr != NoError) {
                        executionResults (CreateFailedExecutionResult (APIERR_BADDATABASE, GS::UniString::Printf (
                            "Nothing of the element was changed, because it is in another database (%T) than the current one, and Archicad could not switch to it. Activate its window first (see GetContainingDatabases and ChangeWindow).",
                            otherDatabase->ToPrintf ())));
                        continue;
                    }
                    databaseSwitched = true;
                }
            }

            API_Element elem = {};
            elem.header.guid = GetGuidFromObjectState (*elementId);
            GSErrCode err = ACAPI_Element_Get (&elem);

            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to find the element"));
                continue;
            }
            // The header before the details are applied: a refusal is explained from the layer the
            // element is on, and from the requested layerIndex only as the target.
            const API_Elem_Head currentHead = elem.header;
            // The element as it was, to put a zone back when Archicad does not keep its cover fill origin or angle.
            const API_Element originalElem = elem;

            const GS::ObjectState* details = elementWithDetails.Get ("details");
            if (details == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "details field is missing"));
                continue;
            }

            API_Element mask = {};
            ACAPI_ELEMENT_MASK_CLEAR (mask);
            bool hasElementChanges = false;
            // Kept to read them back after the change (#2824).
            GS::Optional<short> requestedFloorIndex;
            GS::Optional<Int32> requestedLayerIndex;
            if (GetIndexValue (*details, "floorIndex", elem.header.floorInd)) {
                ACAPI_ELEMENT_MASK_SET (mask, API_Elem_Head, floorInd);
                requestedFloorIndex = elem.header.floorInd;
                hasElementChanges = true;
            }
            bool keepPosition = false;
            details->Get ("keepPosition", keepPosition);
            if (keepPosition && !requestedFloorIndex.HasValue ()) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "keepPosition is only used together with floorIndex; nothing of the element was changed."));
                continue;
            }
            // A railing on a new home story (#4518): Archicad kept its bottomOffset relative to the old story
            // (moved from a story at +89.4 to one at +65.1 its bottom came 24.3 below its height above the old
            // one). So its bottomOffset is written with the story: the same height above the new story, or
            // with keepPosition its old position, and it is read back after the undo step.
            const bool isRailingStoryChange = GetElemTypeId (currentHead) == API_RailingID &&
                requestedFloorIndex.HasValue () && *requestedFloorIndex != currentHead.floorInd;
            double railingBottom = 0.0;
            if (isRailingStoryChange) {
                railingBottom = GetZPos (keepPosition ? currentHead.floorInd : *requestedFloorIndex, originalElem.railing.bottomOffset, stories);
                elem.railing.bottomOffset = railingBottom - GetZPos (*requestedFloorIndex, 0.0, stories);
                ACAPI_ELEMENT_MASK_SET (mask, API_RailingType, bottomOffset);
            }
            // keepPosition (#3161): the element is moved back by this after its home story changed.
            const bool moveBackToPosition = keepPosition && *requestedFloorIndex != currentHead.floorInd && !isRailingStoryChange;
            Int32 layerIndex;
            if (GetIndexValue (*details, "layerIndex", layerIndex)) {
                elem.header.layer = ACAPI_CreateAttributeIndex (layerIndex);
                ACAPI_ELEMENT_MASK_SET (mask, API_Elem_Head, layer);
                requestedLayerIndex = layerIndex;
                hasElementChanges = true;
            }
            short drwIndexTarget = -1;
            GS::UniString drawIndexError;
            if (!GetDrawIndexTarget (*details, drwIndexTarget, drawIndexError)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, drawIndexError));
                continue;
            }
            GS::Optional<double> requestedDrawingScale;
            std::vector<RequestedWallValue> requestedWallValues;
            GS::Optional<bool> requestedSubelementVisible;
            RequestedDrawingSettings requestedDrawingSettings;
            GS::Optional<short> requestedLineCategory;
            GS::Optional<GS::Array<GS::ObjectState>> requestedSplineHandles;

            API_ElementMemo clipMemo = {};
            UInt64 memoMask = 0;
            bool hasMemoChanges = false;

            const GS::ObjectState* typeSpecificDetails = details->Get ("typeSpecificDetails");
            if (typeSpecificDetails != nullptr) {
                switch (GetElemTypeId (elem.header)) {
                    case API_WallID: {
                        const GS::ObjectState* begCoordinate = typeSpecificDetails->Get ("begCoordinate");
                        if (begCoordinate != nullptr) {
                            elem.wall.begC = Get2DCoordinateFromObjectState (*begCoordinate);
                            ACAPI_ELEMENT_MASK_SET (mask, API_WallType, begC);
                        }
                        const GS::ObjectState* endCoordinate = typeSpecificDetails->Get ("endCoordinate");
                        if (endCoordinate != nullptr) {
                            elem.wall.endC = Get2DCoordinateFromObjectState (*endCoordinate);
                            ACAPI_ELEMENT_MASK_SET (mask, API_WallType, endC);
                        }
                        if (typeSpecificDetails->Get ("height", elem.wall.height)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_WallType, height);
                        }
                        double wallBottomOffset = 0.0;
                        if (typeSpecificDetails->Get ("bottomOffset", wallBottomOffset)) {
                            elem.wall.bottomOffset = wallBottomOffset;
                            ACAPI_ELEMENT_MASK_SET (mask, API_WallType, bottomOffset);
                            requestedWallValues.push_back ({ "bottomOffset", &API_WallType::bottomOffset, wallBottomOffset });
                        }
                        if (typeSpecificDetails->Get ("offset", elem.wall.offset)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_WallType, offset);
                        }

                        switch (elem.wall.type) {
                            case APIWtyp_Trapez: {
                                if (typeSpecificDetails->Get ("begThickness", elem.wall.thickness)) {
                                    ACAPI_ELEMENT_MASK_SET (mask, API_WallType, thickness);
                                    requestedWallValues.push_back ({ "begThickness", &API_WallType::thickness, elem.wall.thickness });
                                }
                                if (typeSpecificDetails->Get ("endThickness", elem.wall.thickness1)) {
                                    ACAPI_ELEMENT_MASK_SET (mask, API_WallType, thickness1);
                                    requestedWallValues.push_back ({ "endThickness", &API_WallType::thickness1, elem.wall.thickness1 });
                                }
                            } break;
                            default: {
                                const GS::UniString thicknessError = GetNotTrapezoidThicknessError (*typeSpecificDetails, elem.wall);
                                if (!thicknessError.IsEmpty ()) {
                                    ACAPI_DisposeElemMemoHdls (&clipMemo);
                                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS, thicknessError));
                                    continue;
                                }
                            } break;
                        }
                    } break;
                    case API_ZoneID: {
                        // The same fields as ModifyZones, applied by the same helper.
                        auto zoneError = ApplyZoneSettings (*typeSpecificDetails, elem, mask);
                        if (zoneError.HasValue ()) {
                            ACAPI_DisposeElemMemoHdls (&clipMemo);
                            executionResults (CreateFailedExecutionResult (*zoneError));
                            continue;
                        }
                        // Only an automatic zone is found around its reference point; a manual
                        // zone has its outline instead, so the field is ignored for it.
                        const GS::ObjectState* referencePosition = typeSpecificDetails->Get ("referencePosition");
                        if (referencePosition != nullptr && !elem.zone.manual) {
                            elem.zone.refPos = Get2DCoordinateFromObjectState (*referencePosition);
                            ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, refPos);
                        }
                    } break;
                    case API_LineID: {
                        const GS::ObjectState* begCoordinate = typeSpecificDetails->Get ("begCoordinate");
                        if (begCoordinate != nullptr) {
                            elem.line.begC = Get2DCoordinateFromObjectState (*begCoordinate);
                            ACAPI_ELEMENT_MASK_SET (mask, API_LineType, begC);
                        }
                        const GS::ObjectState* endCoordinate = typeSpecificDetails->Get ("endCoordinate");
                        if (endCoordinate != nullptr) {
                            elem.line.endC = Get2DCoordinateFromObjectState (*endCoordinate);
                            ACAPI_ELEMENT_MASK_SET (mask, API_LineType, endC);
                        }
                        bool penChanged = false, ltypeChanged = false, roomSepChanged = false;
                        SetLineFamilySettingsFields (*typeSpecificDetails, elem.line.linePen, elem.line.ltypeInd, elem.line.roomSeparator, penChanged, ltypeChanged, roomSepChanged);
                        if (penChanged) ACAPI_ELEMENT_MASK_SET (mask, API_LineType, linePen);
                        if (ltypeChanged) ACAPI_ELEMENT_MASK_SET (mask, API_LineType, ltypeInd);
                        if (roomSepChanged) ACAPI_ELEMENT_MASK_SET (mask, API_LineType, roomSeparator);
                        const GS::Optional<GS::UniString> lineCategoryError = SetLineCategoryField (*typeSpecificDetails, elem.line.determination, requestedLineCategory);
                        if (lineCategoryError.HasValue ()) {
                            ACAPI_DisposeElemMemoHdls (&clipMemo);
                            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, lineCategoryError.Get ()));
                            continue;
                        }
                        if (requestedLineCategory.HasValue ()) ACAPI_ELEMENT_MASK_SET (mask, API_LineType, determination);
                        const GS::Optional<GS::UniString> arrowsError = SetLineArrowsFields (*typeSpecificDetails, elem.line, mask.line);
                        if (arrowsError.HasValue ()) {
                            ACAPI_DisposeElemMemoHdls (&clipMemo);
                            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, arrowsError.Get ()));
                            continue;
                        }
                    } break;
                    case API_ArcID:
                    case API_CircleID: {
                        const GS::ObjectState* origin = typeSpecificDetails->Get ("origin");
                        if (origin != nullptr) {
                            elem.arc.origC = Get2DCoordinateFromObjectState (*origin);
                            ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, origC);
                        }
                        if (typeSpecificDetails->Get ("radius", elem.arc.r)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, r);
                        }
                        if (typeSpecificDetails->Get ("angle", elem.arc.angle)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, angle);
                        }
                        if (typeSpecificDetails->Get ("ratio", elem.arc.ratio)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, ratio);
                        }
                        if (GetElemTypeIdOfElement (elem) == API_ArcID) {
                            if (typeSpecificDetails->Get ("begAngle", elem.arc.begAng)) {
                                ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, begAng);
                            }
                            if (typeSpecificDetails->Get ("endAngle", elem.arc.endAng)) {
                                ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, endAng);
                            }
                            const bool anglesGiven = typeSpecificDetails->Contains ("begAngle") || typeSpecificDetails->Contains ("endAngle");
                            const GS::UniString sweepError = anglesGiven ? GetDegenerateArcSweepReason (elem.arc.begAng, elem.arc.endAng) : GS::UniString ();
                            if (!sweepError.IsEmpty ()) {
                                ACAPI_DisposeElemMemoHdls (&clipMemo);
                                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "The arc was not changed: " + sweepError));
                                continue;
                            }
                        }
                        if (typeSpecificDetails->Get ("reflected", elem.arc.reflected)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, reflected);
                        }
                        bool penChanged = false, ltypeChanged = false, roomSepChanged = false;
                        SetLineFamilySettingsFields (*typeSpecificDetails, elem.arc.linePen, elem.arc.ltypeInd, elem.arc.roomSeparator, penChanged, ltypeChanged, roomSepChanged);
                        if (penChanged) ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, linePen);
                        if (ltypeChanged) ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, ltypeInd);
                        if (roomSepChanged) ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, roomSeparator);
                        const GS::Optional<GS::UniString> lineCategoryError = SetLineCategoryField (*typeSpecificDetails, elem.arc.determination, requestedLineCategory);
                        if (lineCategoryError.HasValue ()) {
                            ACAPI_DisposeElemMemoHdls (&clipMemo);
                            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, lineCategoryError.Get ()));
                            continue;
                        }
                        if (requestedLineCategory.HasValue ()) ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, determination);
                        const GS::Optional<GS::UniString> arrowsError = SetLineArrowsFields (*typeSpecificDetails, elem.arc, mask.arc);
                        if (arrowsError.HasValue ()) {
                            ACAPI_DisposeElemMemoHdls (&clipMemo);
                            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, arrowsError.Get ()));
                            continue;
                        }
                    } break;
                    // One placed tread, riser or structure of a stair: whether it is shown. Archicad 30 INT
                    // kept it through ACAPI_Element_Change of the subelement; it is read back below.
                    case API_TreadID:
                    case API_RiserID:
                    case API_StairStructureID: {
                        bool visible = false;
                        if (typeSpecificDetails->Get ("visible", visible)) {
                            const API_ElemTypeID subelementType = GetElemTypeId (elem.header);
                            if (subelementType == API_TreadID) {
                                elem.stairTread.visible = visible;
                                ACAPI_ELEMENT_MASK_SET (mask, API_StairTreadType, visible);
                            } else if (subelementType == API_RiserID) {
                                elem.stairRiser.visible = visible;
                                ACAPI_ELEMENT_MASK_SET (mask, API_StairRiserType, visible);
                            } else {
                                elem.stairStructure.visible = visible;
                                ACAPI_ELEMENT_MASK_SET (mask, API_StairStructureType, visible);
                            }
                            requestedSubelementVisible = visible;
                        }
                    } break;
                    case API_HotspotID: {
                        const GS::ObjectState* position = typeSpecificDetails->Get ("position");
                        if (position != nullptr) {
                            elem.hotspot.pos = Get2DCoordinateFromObjectState (*position);
                            ACAPI_ELEMENT_MASK_SET (mask, API_HotspotType, pos);
                        }
                        if (typeSpecificDetails->Get ("height", elem.hotspot.height)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_HotspotType, height);
                        }
                        short hotspotPen = 0;
                        if (typeSpecificDetails->Get ("penIndex", hotspotPen)) {
                            elem.hotspot.pen = hotspotPen;
                            ACAPI_ELEMENT_MASK_SET (mask, API_HotspotType, pen);
                        }
                    } break;
                    case API_SplineID: {
                        // Geometry (coordinates/closed) cannot be modified via ACAPI_Element_Change
                        // for Spline (documented ACAPI limitation) - only these settings fields.
                        // Any other field (e.g. the coordinates of PolylineSettings, which the oneOf of
                        // TypeSpecificSettings lets through) used to be dropped with success (#2662), so
                        // it fails the item instead and nothing of it is changed.
                        // bezierHandles (#4612) are tried in a change of their own below and read back.
                        GS::UniString unsupportedFields;
                        for (const GS::String& fieldName : typeSpecificDetails->GetFieldNames ()) {
                            const bool isSplineSetting = fieldName == "linePenIndex" || fieldName == "lineTypeId" || fieldName == "roomSeparator" || fieldName == "lineCategory" ||
                                                         fieldName == "startArrow" || fieldName == "endArrow" || fieldName == "linkedArrowAttributes" || fieldName == "bezierHandles";
                            if (!isSplineSetting) {
                                if (!unsupportedFields.IsEmpty ()) {
                                    unsupportedFields += ", ";
                                }
                                unsupportedFields += GS::UniString (fieldName.ToCStr ());
                            }
                        }
                        if (!unsupportedFields.IsEmpty ()) {
                            ACAPI_DisposeElemMemoHdls (&clipMemo);
                            executionResults (CreateFailedExecutionResult (APIERR_BADPARS,
                                GS::UniString ("A Spline takes only linePenIndex, lineTypeId, roomSeparator, lineCategory, startArrow, endArrow, linkedArrowAttributes and bezierHandles; its points cannot be changed by Archicad's API (delete it and create it again with CreateSplines). Not supported: ") + unsupportedFields));
                            continue;
                        }
                        GS::Array<GS::ObjectState> bezierHandles;
                        if (typeSpecificDetails->Get ("bezierHandles", bezierHandles)) {
                            requestedSplineHandles = bezierHandles;
                        }
                        bool penChanged = false, ltypeChanged = false, roomSepChanged = false;
                        SetLineFamilySettingsFields (*typeSpecificDetails, elem.spline.linePen, elem.spline.ltypeInd, elem.spline.roomSeparator, penChanged, ltypeChanged, roomSepChanged);
                        if (penChanged) ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, linePen);
                        if (ltypeChanged) ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, ltypeInd);
                        if (roomSepChanged) ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, roomSeparator);
                        const GS::Optional<GS::UniString> lineCategoryError = SetLineCategoryField (*typeSpecificDetails, elem.spline.determination, requestedLineCategory);
                        if (lineCategoryError.HasValue ()) {
                            ACAPI_DisposeElemMemoHdls (&clipMemo);
                            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, lineCategoryError.Get ()));
                            continue;
                        }
                        if (requestedLineCategory.HasValue ()) ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, determination);
                        const GS::Optional<GS::UniString> arrowsError = SetLineArrowsFields (*typeSpecificDetails, elem.spline, mask.spline);
                        if (arrowsError.HasValue ()) {
                            ACAPI_DisposeElemMemoHdls (&clipMemo);
                            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, arrowsError.Get ()));
                            continue;
                        }
                    } break;
                    case API_DrawingID: {
                        GS::Array<GS::ObjectState> clipCoords;
                        if (typeSpecificDetails->Get ("clipPolygon", clipCoords) && clipCoords.GetSize () >= 3) {
                            // Drop the closing vertex when the caller already repeated the first point at the end.
                            const API_Coord first = Get2DCoordinateFromObjectState (clipCoords.GetFirst ());
                            const API_Coord last  = Get2DCoordinateFromObjectState (clipCoords.GetLast ());
                            if (first.x == last.x && first.y == last.y)
                                clipCoords.Pop ();
                            const Int32 nUnique = (Int32) clipCoords.GetSize ();
                            elem.drawing.isCutWithFrame    = true;
                            elem.drawing.poly.nSubPolys    = 1;
                            elem.drawing.poly.nCoords      = nUnique + 1; // +1 for closing vertex
                            elem.drawing.poly.nArcs        = 0;
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, isCutWithFrame);
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, poly);
                            // Memo polygon convention: coords[1..nUnique] are the vertices, coords[nUnique+1]
                            // repeats coords[1], coords[0] is unused.
                            clipMemo.coords = reinterpret_cast<API_Coord**> (BMAllocateHandle ((nUnique + 2) * sizeof (API_Coord), ALLOCATE_CLEAR, 0));
                            clipMemo.pends  = reinterpret_cast<Int32**>     (BMAllocateHandle (2 * sizeof (Int32), ALLOCATE_CLEAR, 0));
                            if (clipMemo.coords != nullptr && clipMemo.pends != nullptr) {
                                for (Int32 i = 0; i < nUnique; ++i)
                                    (*clipMemo.coords)[i + 1] = Get2DCoordinateFromObjectState (clipCoords[i]);
                                (*clipMemo.coords)[nUnique + 1] = (*clipMemo.coords)[1]; // closing vertex
                                (*clipMemo.pends)[1] = nUnique + 1;
                                memoMask = APIMemoMask_Polygon;
                                hasMemoChanges = true;
                            }
                        } else if (typeSpecificDetails->Get ("isCutWithFrame", elem.drawing.isCutWithFrame)) {
                            // No clipPolygon supplied: only the flag itself is changed. false clears
                            // cropping and restores the full extent (#651); true re-enables whatever
                            // clip polygon is still stored on the Drawing.
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, isCutWithFrame);
                        }
                        if (typeSpecificDetails->Get ("drawingScale", elem.drawing.drawingScale)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, drawingScale);
                            requestedDrawingScale = elem.drawing.drawingScale;
                        }
                        if (typeSpecificDetails->Get ("ratio", elem.drawing.ratio)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, ratio);
                        }
                        if (typeSpecificDetails->Get ("angle", elem.drawing.angle)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, angle);
                        }
                        const GS::ObjectState* posState = typeSpecificDetails->Get ("pos");
                        if (posState != nullptr) {
                            elem.drawing.pos = Get2DCoordinateFromObjectState (*posState);
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, pos);
                        }
                        const GS::ObjectState* modelOffsetState = typeSpecificDetails->Get ("modelOffset");
                        if (modelOffsetState != nullptr) {
                            elem.drawing.modelOffset = Get2DCoordinateFromObjectState (*modelOffsetState);
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, modelOffset);
                        }
                        // drawingGuid (the Drawing's source link) is intentionally not settable here:
                        // confirmed live that ACAPI_Element_Change silently discards any change to it
                        // after creation - it can only be set once, at CreateDrawings time.
                        GS::UniString nameTypeStr;
                        if (typeSpecificDetails->Get ("nameType", nameTypeStr)) {
                            elem.drawing.nameType = DrawingNameTypeFromString (nameTypeStr);
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, nameType);
                        }
                        if (SetCharProperty (typeSpecificDetails, "customName", elem.drawing.name)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, name);
                        }
                        GS::UniString numberingTypeStr;
                        if (typeSpecificDetails->Get ("numberingType", numberingTypeStr)) {
                            elem.drawing.numberingType = DrawingNumberingTypeFromString (numberingTypeStr);
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, numberingType);
                        }
                        if (SetCharProperty (typeSpecificDetails, "customNumber", elem.drawing.customNumber)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, customNumber);
                        }
                        if (typeSpecificDetails->Get ("isInNumbering", elem.drawing.isInNumbering)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, isInNumbering);
                        }
                        if (typeSpecificDetails->Get ("isScaleIncludedInAutotextAndIndex", elem.drawing.includeInAutoTextsAndIES)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, includeInAutoTextsAndIES);
                        }
                        if (typeSpecificDetails->Get ("hasBorderLine", elem.drawing.hasBorderLine)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, hasBorderLine);
                        }
                        Int32 borderLineTypeIndex = 0;
                        if (typeSpecificDetails->Get ("borderLineTypeIndex", borderLineTypeIndex) && borderLineTypeIndex > 0) {
                            elem.drawing.borderLineType = ACAPI_CreateAttributeIndex (borderLineTypeIndex);
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, borderLineType);
                        }
                        short borderPen = 0;
                        if (typeSpecificDetails->Get ("borderPenIndex", borderPen)) {
                            elem.drawing.borderPen = borderPen;
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, borderPen);
                        }
                        if (typeSpecificDetails->Get ("borderSize", elem.drawing.borderSize)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, borderSize);
                        }
                        if (typeSpecificDetails->Get ("titleLibraryPartIndex", elem.drawing.title.libInd)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, title.libInd);
                        }
                        // Drawing Settings > Title: the title's text and pen settings (#3693).
                        GS::UniString titlePreviewModeStr;
                        if (typeSpecificDetails->Get ("titlePreviewMode", titlePreviewModeStr) &&
                            DrawingTitlePreviewModeFromString (titlePreviewModeStr, elem.drawing.title.previewMode)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, title.previewMode);
                            requestedDrawingSettings.titlePreviewMode = elem.drawing.title.previewMode;
                        }
                        if (typeSpecificDetails->Get ("titleUseUniformTextFormat", elem.drawing.title.useUniformTextFormat)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, title.useUniformTextFormat);
                            requestedDrawingSettings.titleUseUniformTextFormat = elem.drawing.title.useUniformTextFormat;
                        }
                        GS::UniString titleFontName;
                        short titleFont = 0;
                        if (typeSpecificDetails->Get ("titleFontName", titleFontName)) {
                            const GS::Optional<short> foundFont = GetFontIndexFromName (titleFontName);
                            if (!foundFont.HasValue ()) {
                                ACAPI_DisposeElemMemoHdls (&clipMemo);
                                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString ("No loaded font is named '") + titleFontName + "' (titleFontName)."));
                                continue;
                            }
                            elem.drawing.title.font = *foundFont;
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, title.font);
                            requestedDrawingSettings.titleFont = elem.drawing.title.font;
                        } else if (typeSpecificDetails->Get ("titleFontIndex", titleFont)) {
                            elem.drawing.title.font = titleFont;
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, title.font);
                            requestedDrawingSettings.titleFont = elem.drawing.title.font;
                        }
                        bool titleBold      = (elem.drawing.title.faceBits & APIFace_Bold) != 0;
                        bool titleItalic    = (elem.drawing.title.faceBits & APIFace_Italic) != 0;
                        bool titleUnderline = (elem.drawing.title.faceBits & APIFace_Underline) != 0;
                        const bool hasTitleBold      = typeSpecificDetails->Get ("titleBold", titleBold);
                        const bool hasTitleItalic    = typeSpecificDetails->Get ("titleItalic", titleItalic);
                        const bool hasTitleUnderline = typeSpecificDetails->Get ("titleUnderline", titleUnderline);
                        if (hasTitleBold || hasTitleItalic || hasTitleUnderline) {
                            // Only these three bits change; any other face bit the title has stays.
                            const unsigned short otherBits = elem.drawing.title.faceBits & ~static_cast<unsigned short> (APIFace_Bold | APIFace_Italic | APIFace_Underline);
                            elem.drawing.title.faceBits = static_cast<unsigned short> (otherBits |
                                (titleBold ? APIFace_Bold : 0) | (titleItalic ? APIFace_Italic : 0) | (titleUnderline ? APIFace_Underline : 0));
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, title.faceBits);
                            requestedDrawingSettings.titleFaceBits = elem.drawing.title.faceBits;
                        }
                        short titleTextPen = 0;
                        if (typeSpecificDetails->Get ("titleTextPenIndex", titleTextPen)) {
                            elem.drawing.title.textPen = titleTextPen;
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, title.textPen);
                            requestedDrawingSettings.titleTextPen = elem.drawing.title.textPen;
                        }
                        if (typeSpecificDetails->Get ("titleTextSize", elem.drawing.title.textSize)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, title.textSize);
                            requestedDrawingSettings.titleTextSize = elem.drawing.title.textSize;
                        }
                        if (typeSpecificDetails->Get ("titleFlipped", elem.drawing.title.flipped)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, title.flipped);
                            requestedDrawingSettings.titleFlipped = elem.drawing.title.flipped;
                        }
                        if (typeSpecificDetails->Get ("titleUseUniformSymbolPens", elem.drawing.title.useUniformSymbolPens)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, title.useUniformSymbolPens);
                            requestedDrawingSettings.titleUseUniformSymbolPens = elem.drawing.title.useUniformSymbolPens;
                        }
                        short titlePen = 0;
                        if (typeSpecificDetails->Get ("titlePenIndex", titlePen)) {
                            elem.drawing.title.pen = titlePen;
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, title.pen);
                            requestedDrawingSettings.titlePen = elem.drawing.title.pen;
                        }
                        // Drawing Settings > Pens and Colors (#2230).
                        GS::UniString penTableUsageModeStr;
                        if (typeSpecificDetails->Get ("penTableUsageMode", penTableUsageModeStr) &&
                            DrawingPenTableUsageModeFromString (penTableUsageModeStr, elem.drawing.penTableUsageMode)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, penTableUsageMode);
                            requestedDrawingSettings.penTableUsageMode = elem.drawing.penTableUsageMode;
                        }
                        Int32 penTableIndex = 0;
                        if (GetIndexValue (*typeSpecificDetails, "penTableIndex", penTableIndex) && penTableIndex > 0) {
                            elem.drawing.penTableIndex = ACAPI_CreateAttributeIndex (penTableIndex);
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, penTableIndex);
                            requestedDrawingSettings.penTableIndex = penTableIndex;
                        }
                        GS::UniString colorModeStr;
                        if (typeSpecificDetails->Get ("colorMode", colorModeStr) &&
                            DrawingColorModeFromString (colorModeStr, elem.drawing.colorMode)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, colorMode);
                            requestedDrawingSettings.colorMode = elem.drawing.colorMode;
                        }
                        if (typeSpecificDetails->Get ("isTransparentBackground", elem.drawing.isTransparentBk)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, isTransparentBk);
                            requestedDrawingSettings.isTransparentBk = elem.drawing.isTransparentBk;
                        }
                        if (typeSpecificDetails->Get ("rasterizeDPI", elem.drawing.rasterizeDPI)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, rasterizeDPI);
                            requestedDrawingSettings.rasterizeDPI = elem.drawing.rasterizeDPI;
                        }
                        // The Drawing Manager's Update Type (#3076): true is Manual, false Automatic.
                        if (typeSpecificDetails->Get ("manualUpdate", elem.drawing.manualUpdate)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, manualUpdate);
                            requestedDrawingSettings.manualUpdate = elem.drawing.manualUpdate;
                        }
                        // Drawing Settings > Size and Display: the anchor point the drawing is
                        // placed by. Graphisoft support confirmed ACAPI_Element_Change resets
                        // anchorPoint back to BottomLeft whenever it is changed together with
                        // useOwnOrigoAsAnchor, or while useOwnOrigoAsAnchor is already false, in
                        // one combined mask - exactly the shape of the shared mask/call this
                        // command uses below for everything else, so going through it here would
                        // silently lose the requested anchorPoint (or fail it via NotApplied).
                        // Applied as two separate calls instead, right away: first anchorPoint
                        // together with useOwnOrigoAsAnchor forced true, then, unless
                        // useOwnOrigoAsAnchor is also requested true, a second call (whose mask
                        // excludes anchorPoint) sets it back to false alone.
                        GS::UniString anchorPointStr;
                        if (typeSpecificDetails->Get ("anchorPoint", anchorPointStr) &&
                            DrawingAnchorPointFromString (anchorPointStr, elem.drawing.anchorPoint)) {
                            const API_AnchorID requestedAnchorPoint = elem.drawing.anchorPoint;
                            bool requestedUseOwnOrigoAsAnchor = elem.drawing.useOwnOrigoAsAnchor;
                            typeSpecificDetails->Get ("useOwnOriginAsAnchor", requestedUseOwnOrigoAsAnchor);

                            API_Element anchorElem = elem;
                            API_Element anchorMask = {};
                            ACAPI_ELEMENT_MASK_CLEAR (anchorMask);
                            anchorElem.drawing.anchorPoint = requestedAnchorPoint;
                            anchorElem.drawing.useOwnOrigoAsAnchor = true;
                            ACAPI_ELEMENT_MASK_SET (anchorMask, API_DrawingType, anchorPoint);
                            ACAPI_ELEMENT_MASK_SET (anchorMask, API_DrawingType, useOwnOrigoAsAnchor);
                            err = ACAPI_Element_Change (&anchorElem, &anchorMask, nullptr, 0, true);
                            if (err != NoError) {
                                ACAPI_DisposeElemMemoHdls (&clipMemo);
                                executionResults (CreateFailedExecutionResult (err, "Failed to set the anchor point of the drawing"));
                                continue;
                            }
                            elem.drawing.anchorPoint = requestedAnchorPoint;
                            elem.drawing.useOwnOrigoAsAnchor = true;

                            if (!requestedUseOwnOrigoAsAnchor) {
                                API_Element restoreElem = elem;
                                API_Element restoreMask = {};
                                ACAPI_ELEMENT_MASK_CLEAR (restoreMask);
                                restoreElem.drawing.useOwnOrigoAsAnchor = false;
                                ACAPI_ELEMENT_MASK_SET (restoreMask, API_DrawingType, useOwnOrigoAsAnchor);
                                err = ACAPI_Element_Change (&restoreElem, &restoreMask, nullptr, 0, true);
                                if (err != NoError) {
                                    ACAPI_DisposeElemMemoHdls (&clipMemo);
                                    executionResults (CreateFailedExecutionResult (err, "Failed to restore useOwnOriginAsAnchor after setting the anchor point"));
                                    continue;
                                }
                                elem.drawing.useOwnOrigoAsAnchor = false;
                            }
                        } else if (typeSpecificDetails->Get ("useOwnOriginAsAnchor", elem.drawing.useOwnOrigoAsAnchor)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, useOwnOrigoAsAnchor);
                            requestedDrawingSettings.useOwnOrigoAsAnchor = elem.drawing.useOwnOrigoAsAnchor;
                        }
                    } break;
                    case API_TextID: {
                        const GS::ObjectState* position = typeSpecificDetails->Get ("position");
                        if (position != nullptr) {
                            elem.text.loc = Get2DCoordinateFromObjectState (*position);
                            ACAPI_ELEMENT_MASK_SET (mask, API_TextType, loc);
                        }
                        if (typeSpecificDetails->Get ("angle", elem.text.angle)) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_TextType, angle);
                        }
                        const bool heightChanged = typeSpecificDetails->Get ("height", elem.text.size);
                        if (heightChanged) {
                            ACAPI_ELEMENT_MASK_SET (mask, API_TextType, size);
                        }
                        GS::UniString justification;
                        if (typeSpecificDetails->Get ("justification", justification)) {
                            elem.text.just = ParseJustificationString (justification);
                            ACAPI_ELEMENT_MASK_SET (mask, API_TextType, just);
                        }
                        GS::UniString text;
                        if (typeSpecificDetails->Get ("text", text)) {
                            // Same content handling as CreateTexts: the whole textContent is replaced
                            // and the paragraphs memo is rebuilt with one run and one paragraph per line, so any
                            // per-run formatting of the old content is dropped and the element becomes
                            // auto-width (nonBreaking) - mask exactly the API_TextType fields the helper sets.
                            // A new height given alongside is carried into the rebuilt run via elem.text.size.
                            SetTextContentAndParagraphs (clipMemo, elem.text, text);
                            ACAPI_ELEMENT_MASK_SET (mask, API_TextType, nLine);
                            ACAPI_ELEMENT_MASK_SET (mask, API_TextType, useEolPos);
#ifndef ServerMainVers_2800
                            ACAPI_ELEMENT_MASK_SET (mask, API_TextType, charCode); // the content is UTF-16 (see ApplyTextContent)
#endif
                            ACAPI_ELEMENT_MASK_SET (mask, API_TextType, nonBreaking);
                            ACAPI_ELEMENT_MASK_SET (mask, API_TextType, width);
                            ACAPI_ELEMENT_MASK_SET (mask, API_TextType, height);
                            memoMask = TextContentMemoMask;
                            hasMemoChanges = true;
                        } else if (heightChanged) {
                            // A multistyle Text (which every UI-placed or Tapir-created Text is) takes
                            // its character height from the per-run sizes in the paragraphs memo, not
                            // from API_TextType::size, so masking size alone is silently ignored (see
                            // ModifyTexts). Rebuild the content from its read-back with the new height
                            // merged into every run; the runs' own pen/font/faces/effects are kept.
                            GS::ObjectState heightStyle;
                            heightStyle.Add ("height", elem.text.size);
                            GS::ObjectState contentParams;
                            auto contentError = TextLabelDetails::ReadContentForStyleOnlyModify (elem.header.guid, heightStyle, contentParams);
                            if (!contentError.HasValue ()) {
                                contentError = TextLabelDetails::ApplyTextContent (clipMemo, elem.text, contentParams);
                            }
                            if (contentError.HasValue ()) {
                                ACAPI_DisposeElemMemoHdls (&clipMemo);
                                executionResults (CreateFailedExecutionResult (*contentError));
                                continue;
                            }
                            ACAPI_ELEMENT_MASK_SET (mask, API_TextType, nLine);
                            ACAPI_ELEMENT_MASK_SET (mask, API_TextType, useEolPos);
#ifndef ServerMainVers_2800
                            ACAPI_ELEMENT_MASK_SET (mask, API_TextType, charCode); // the content is UTF-16 (see ApplyTextContent)
#endif
                            ACAPI_ELEMENT_MASK_SET (mask, API_TextType, nonBreaking);
                            ACAPI_ELEMENT_MASK_SET (mask, API_TextType, width);
                            ACAPI_ELEMENT_MASK_SET (mask, API_TextType, height);
                            memoMask = TextContentMemoMask;
                            hasMemoChanges = true;
                        }
                    } break;
                    case API_LabelID: {
                        GS::UniString text;
                        if (elem.label.labelClass == APILblClass_Text && typeSpecificDetails->Get ("text", text)) {
                            // Same content handling as CreateLabels (see the API_TextID case above).
                            SetTextContentAndParagraphs (clipMemo, elem.label.u.text, text);
                            ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.text.nLine);
                            ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.text.useEolPos);
#ifndef ServerMainVers_2800
                            ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.text.charCode); // the content is UTF-16 (see ApplyTextContent)
#endif
                            ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.text.nonBreaking);
                            ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.text.width);
                            ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.text.height);
                            memoMask = TextContentMemoMask;
                            hasMemoChanges = true;
                        }
                    } break;
                    case API_CutPlaneID:
                    case API_ElevationID: {
                        // GetDetailsOfElements reads these back, but nothing of them is written here;
                        // they used to be dropped with success (#2837), so the item fails instead and
                        // names the commands that do change them.
                        GS::UniString givenFields;
                        for (const GS::String& fieldName : typeSpecificDetails->GetFieldNames ()) {
                            if (!givenFields.IsEmpty ()) {
                                givenFields += ", ";
                            }
                            givenFields += GS::UniString (fieldName.ToCStr ());
                        }
                        if (!givenFields.IsEmpty ()) {
                            ACAPI_DisposeElemMemoHdls (&clipMemo);
                            executionResults (CreateFailedExecutionResult (APIERR_BADPARS,
                                GS::UniString ("The typeSpecificDetails of a Section or an Elevation are not changed by SetDetailsOfElements: use ModifySections for startCoordinate, endCoordinate, depth, name and id, and SetSectionsAndElevationsDetails for its settings. Not supported: ") + givenFields));
                            continue;
                        }
                    } break;
                    case API_DetailID:
                    case API_WorksheetID: {
                        // A marker's own settings (name, ID, clip polygon, marker) are written by
                        // ModifyDetailMarkers, not here. They used to be dropped with success (#1377), so
                        // the item fails instead and nothing of it is changed. An empty
                        // typeSpecificDetails changes nothing and is let through.
                        if (!typeSpecificDetails->IsEmpty ()) {
                            GS::UniString givenFields;
                            for (const GS::String& fieldName : typeSpecificDetails->GetFieldNames ()) {
                                if (!givenFields.IsEmpty ()) {
                                    givenFields += ", ";
                                }
                                givenFields += GS::UniString (fieldName.ToCStr ());
                            }
                            ACAPI_DisposeElemMemoHdls (&clipMemo);
                            executionResults (CreateFailedExecutionResult (APIERR_BADPARS,
                                GS::UniString ("A Detail or Worksheet marker takes no typeSpecificDetails in SetDetailsOfElements: change its name, ID and clip polygon with ModifyDetailMarkers. Not applied: ") + givenFields));
                            continue;
                        }
                    } break;
                    default:
                    break;
                }
                hasElementChanges = true;
            }

            if (typeSpecificDetails != nullptr && GetElemTypeId (elem.header) == API_PolyLineID) {
                GS::Array<GS::ObjectState> coordinates;
                if (typeSpecificDetails->Get ("coordinates", coordinates) && coordinates.GetSize () >= 2) {
                    GS::Array<GS::ObjectState> arcs;
                    typeSpecificDetails->Get ("arcs", arcs);
                    if (BuildPolyLineMemo (coordinates, arcs, elem.polyLine.poly, clipMemo)) {
                        ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, poly);
                        memoMask = APIMemoMask_Polygon;
                        hasMemoChanges = true;
                        hasElementChanges = true;
                    }
                }
                {
                    bool penChanged = false, ltypeChanged = false, roomSepChanged = false;
                    if (SetLineFamilySettingsFields (*typeSpecificDetails, elem.polyLine.linePen, elem.polyLine.ltypeInd, elem.polyLine.roomSeparator, penChanged, ltypeChanged, roomSepChanged)) {
                        if (penChanged) ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, linePen);
                        if (ltypeChanged) ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, ltypeInd);
                        if (roomSepChanged) ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, roomSeparator);
                        hasElementChanges = true;
                    }
                }
                const GS::Optional<GS::UniString> lineCategoryError = SetLineCategoryField (*typeSpecificDetails, elem.polyLine.determination, requestedLineCategory);
                if (lineCategoryError.HasValue ()) {
                    ACAPI_DisposeElemMemoHdls (&clipMemo);
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS, lineCategoryError.Get ()));
                    continue;
                }
                if (requestedLineCategory.HasValue ()) {
                    ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, determination);
                    hasElementChanges = true;
                }
                GS::UniString drawSegmentMode;
                if (typeSpecificDetails->Get ("drawSegmentMode", drawSegmentMode)) {
                    if (!PolylineDrawSegmentModeFromString (drawSegmentMode, elem.polyLine.drawSegmentMode)) {
                        ACAPI_DisposeElemMemoHdls (&clipMemo);
                        executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "drawSegmentMode must be SegmentBySegment or Continuous."));
                        continue;
                    }
                    ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, drawSegmentMode);
                    hasElementChanges = true;
                }
                const GS::Optional<GS::UniString> arrowsError = SetLineArrowsFields (*typeSpecificDetails, elem.polyLine, mask.polyLine);
                if (arrowsError.HasValue ()) {
                    ACAPI_DisposeElemMemoHdls (&clipMemo);
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS, arrowsError.Get ()));
                    continue;
                }
            } else if (typeSpecificDetails != nullptr && GetElemTypeId (elem.header) == API_HatchID) {
                // The memo layout of a Hatch (closing vertices, per-contour vertex IDs) is
                // described at BuildHatchPolygonMemo, shared with CreateHatches.
                GS::Array<GS::ObjectState> coordinates;
                if (typeSpecificDetails->Get ("coordinates", coordinates) && coordinates.GetSize () >= 3) {
                    GS::Array<GS::ObjectState> arcs;
                    typeSpecificDetails->Get ("arcs", arcs);
                    GS::Array<GS::ObjectState> holes;
                    typeSpecificDetails->Get ("holes", holes);
                    auto holesError = ValidateHoles (holes);
                    if (holesError.HasValue ()) {
                        executionResults (CreateFailedExecutionResult (APIERR_BADPARS, holesError.Get ()));
                        continue;
                    }

                    if (BuildHatchPolygonMemo (coordinates, arcs, holes, elem.hatch.poly, clipMemo)) {
                        ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, poly);
                        memoMask = APIMemoMask_Polygon;
                        hasMemoChanges = true;
                        hasElementChanges = true;
                    }
                }

                short contourPenIndex = 0;
                if (typeSpecificDetails->Get ("contourPenIndex", contourPenIndex)) {
                    elem.hatch.contPen.penIndex = contourPenIndex;
                    elem.hatch.contPen.colorOverridePenIndex = 0;
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, contPen);
                    hasElementChanges = true;
                }
                // A given pen index clears the matching RGB override so the pen actually shows;
                // a given color sets the override and wins over the pen.
                short fillPenIndex = 0;
                if (typeSpecificDetails->Get ("fillPenIndex", fillPenIndex)) {
                    elem.hatch.fillPen.penIndex = fillPenIndex;
                    elem.hatch.fillPen.colorOverridePenIndex = 0;
                    elem.hatch.hatchFlags &= ~APIHatch_HasFgRGBColor;
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, fillPen);
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, hatchFlags);
                    hasElementChanges = true;
                }
                if (typeSpecificDetails->Get ("fillBackgroundPenIndex", elem.hatch.fillBGPen)) {
                    elem.hatch.hatchFlags &= ~APIHatch_HasBkgRGBColor;
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, fillBGPen);
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, hatchFlags);
                    hasElementChanges = true;
                }
                if (GetColor (*typeSpecificDetails, "foregroundColor", elem.hatch.foregroundRGB)) {
                    elem.hatch.hatchFlags |= APIHatch_HasFgRGBColor;
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, foregroundRGB);
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, hatchFlags);
                    hasElementChanges = true;
                }
                if (GetColor (*typeSpecificDetails, "backgroundColor", elem.hatch.backgroundRGB)) {
                    elem.hatch.hatchFlags |= APIHatch_HasBkgRGBColor;
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, backgroundRGB);
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, hatchFlags);
                    hasElementChanges = true;
                }
                // The hatch type decides which of fillInd and buildingMaterial Archicad uses, so a given
                // attribute alone also switches the type. GetDetailsOfElements reports both, so when both are
                // given the type is kept and the details read can be written back unchanged.
                const GS::ObjectState* fillId = typeSpecificDetails->Get ("fillId");
                const GS::ObjectState* buildingMaterialId = typeSpecificDetails->Get ("buildingMaterialId");
                if (fillId != nullptr) {
                    elem.hatch.fillInd = GetAttributeIndexFromGuid (API_FilltypeID, GetGuidFromObjectState (*fillId));
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, fillInd);
                    if (buildingMaterialId == nullptr) {
                        elem.hatch.hatchType = API_FillHatch;
                        ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, hatchType);
                    }
                    hasElementChanges = true;
                }
                if (buildingMaterialId != nullptr) {
                    elem.hatch.buildingMaterial = GetAttributeIndexFromGuid (API_BuildingMaterialID, GetGuidFromObjectState (*buildingMaterialId));
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, buildingMaterial);
                    if (fillId == nullptr) {
                        elem.hatch.hatchType = API_BuildingMaterialHatch;
                        ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, hatchType);
                    }
                    hasElementChanges = true;
                }
                Int32 roomSpecial = 0;
                if (typeSpecificDetails->Get ("roomSpecial", roomSpecial)) {
                    elem.hatch.roomSpecial = (char) roomSpecial;
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, roomSpecial);
                    hasElementChanges = true;
                }
                if (typeSpecificDetails->Get ("showArea", elem.hatch.showArea)) {
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, showArea);
                    hasElementChanges = true;
                }
                if (typeSpecificDetails->Get ("areaTextPen", elem.hatch.note.notePen)) {
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, note.notePen);
                    hasElementChanges = true;
                }
                if (typeSpecificDetails->Get ("areaTextSize", elem.hatch.note.noteSize)) {
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, note.noteSize);
                    hasElementChanges = true;
                }
                if (typeSpecificDetails->Get ("areaTextLeaderLine", elem.hatch.note.useLeaderLine)) {
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, note.useLeaderLine);
                    hasElementChanges = true;
                }
                GS::ObjectState fillOrientationOs;
                if (typeSpecificDetails->Get ("fillOrientation", fillOrientationOs)) {
                    ApplyHatchFillOrientation (fillOrientationOs, elem.hatch.hatchOrientation);
                    TAPIR_MASK_SET_HATCH_ORIENTATION (mask, API_HatchType, hatchOrientation);
                    hasElementChanges = true;
                }
                GS::UniString fillCategory;
                if (typeSpecificDetails->Get ("fillCategory", fillCategory) && HatchFillCategoryFromString (fillCategory, elem.hatch.determination)) {
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, determination);
                    hasElementChanges = true;
                }
                const GS::ObjectState* contourLineTypeId = typeSpecificDetails->Get ("contourLineTypeId");
                if (contourLineTypeId != nullptr) {
                    elem.hatch.ltypeInd = GetAttributeIndexFromGuid (API_LinetypeID, GetGuidFromObjectState (*contourLineTypeId));
                    ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, ltypeInd);
                    hasElementChanges = true;
                }
            }

            // The Bezier handles of a Spline (#4612) are written first, in a change of their own,
            // and read back: when Archicad did not keep them, nothing of the item is changed.
            if (requestedSplineHandles.HasValue ()) {
                const GS::UniString handlesError = ApplySplineBezierHandles (elem.header.guid, *requestedSplineHandles);
                if (!handlesError.IsEmpty ()) {
                    ACAPI_DisposeElemMemoHdls (&clipMemo);
                    executionResults (CreateFailedExecutionResult (APIERR_GENERAL, handlesError));
                    continue;
                }
            }

            // The Element ID is a memo part of its own (elemInfoString), written separately
            // from the element change below so it never depends on the type specific mask.
            // It is written first, before anything else of the element is changed, so a
            // failed id write leaves the element untouched.
            GS::UniString id;
            const bool hasId = details->Get ("id", id);
            GS::UniString originalId;
            // A zone is put back if Archicad does not apply its cover fill or story link, so
            // what is needed for that is read before anything is written.
            // So is a Line, PolyLine, Arc, Circle or Spline whose arrowheads Archicad does not keep.
            const bool isZone = GetElemTypeId (elem.header) == API_ZoneID;
            const bool lineArrowsGiven = typeSpecificDetails != nullptr && LineFamilyTypeSize (elem.header) > 0 &&
                (typeSpecificDetails->Contains ("startArrow") || typeSpecificDetails->Contains ("endArrow") || typeSpecificDetails->Contains ("linkedArrowAttributes"));
            API_ElementMemo originalMemo = {};
            const GS::OnExit originalMemoGuard ([&originalMemo] () { ACAPI_DisposeElemMemoHdls (&originalMemo); });
            if ((isZone || lineArrowsGiven || requestedSubelementVisible.HasValue ()) && ((hasId && GetElementId (elem.header.guid, originalId) != NoError) ||
                           (hasMemoChanges && ACAPI_Element_GetMemo (elem.header.guid, &originalMemo, memoMask) != NoError))) {
                ACAPI_DisposeElemMemoHdls (&clipMemo);
                executionResults (CreateFailedExecutionResult (APIERR_GENERAL, isZone ? "The Element ID or the polygon of the zone could not be read, so nothing was changed" : "The Element ID or the polygon of the element could not be read, so nothing was changed"));
                continue;
            }
            if (hasId) {
                err = ChangeElementId (elem.header.guid, id);
                if (err == APIERR_BADELEMENTTYPE && (GetElemTypeId (elem.header) == API_DetailID || GetElemTypeId (elem.header) == API_WorksheetID)) {
                    // Archicad keeps no Element ID for these markers (ACAPI_Element_ChangeElementInfoString
                    // answers APIERR_BADELEMENTTYPE, the elemInfoString memo part keeps nothing). Their
                    // reference ID is detailIdStr, which ModifyDetailMarkers writes as 'id'.
                    ACAPI_DisposeElemMemoHdls (&clipMemo);
                    executionResults (CreateFailedExecutionResult (err, "Failed to set the id of the element, because Archicad keeps no Element ID for a Detail or Worksheet marker; its reference ID is set with ModifyDetailMarkers 'id'. No other details were changed"));
                    continue;
                }
                if (err != NoError) {
                    ACAPI_DisposeElemMemoHdls (&clipMemo);
                    const GS::UniString refusal = DescribeElementEditRefusal (err, currentHead);
                    executionResults (CreateFailedExecutionResult (err, refusal.IsEmpty () ? GS::UniString ("Failed to set the id of the element, no other details were changed") : "Failed to set the id of the element, because " + refusal + "; no other details were changed"));
                    continue;
                }
            }

            // Read before the story changes: the Openings cut into the element move with it.
            GS::Array<OpeningAnchorLevel> openingAnchorLevels;
            if (moveBackToPosition) {
                openingAnchorLevels = GetOpeningAnchorLevelsOfParent (elem.header.guid, stories);
            }

            constexpr bool withDel = true;
            if (hasElementChanges || hasMemoChanges) {
                err = ACAPI_Element_Change (&elem, &mask,
                                            hasMemoChanges ? &clipMemo : nullptr,
                                            memoMask, withDel);
                ACAPI_DisposeElemMemoHdls (&clipMemo);
                if (err != NoError) {
                    GS::UniString message = "Failed to change element";
                    const GS::UniString refusal = DescribeElementEditRefusal (err, currentHead, elem.header.layer);
                    if (!refusal.IsEmpty ()) {
                        message += ", because " + refusal;
                    } else if (requestedLayerIndex.HasValue () && (IsOpeningType (currentHead) || GetElemTypeId (currentHead) == API_OpeningID)) {
                        // Archicad refuses an Opening's own new layer this way (seen in Archicad 29 and 30).
                        // The layer it stayed on is read back after the refused change.
                        API_Elem_Head afterHead = {};
                        afterHead.guid = elem.header.guid;
                        if (ACAPI_Element_GetHeader (&afterHead) == NoError && GetAttributeIndex (afterHead.layer) != *requestedLayerIndex) {
                            message += GS::UniString::Printf (" (its layerIndex %d was not applied; it stayed %d). ",
                                static_cast<int> (*requestedLayerIndex), static_cast<int> (GetAttributeIndex (afterHead.layer))) +
                                OpeningFollowsHostLayerNote;
                            if (hasId) {
                                message += " Only its id was set.";
                            }
                            executionResults (CreateFailedExecutionResult (err, message));
                            continue;
                        }
                    }
                    if (hasId) {
                        message += refusal.IsEmpty () ? ", only its id was set" : "; only its id was set";
                    }
                    executionResults (CreateFailedExecutionResult (err, message));
                    continue;
                }

                // See ReapplyZoneTopOffset (#1869): a topOffset given with a new top link is
                // written again in a change of its own.
                if (typeSpecificDetails != nullptr && GetElemTypeId (elem.header) == API_ZoneID) {
                    err = ReapplyZoneTopOffset (*typeSpecificDetails, elem.header.guid);
                    if (err != NoError) {
                        executionResults (CreateFailedExecutionResult (err, "The zone was changed, but Archicad did not apply topOffset."));
                        continue;
                    }
                    // A cover fill origin or angle (#3409) or a home story link (#3773) Archicad did not keep.
                    const GS::Optional<GS::UniString> unappliedError = GetUnappliedZoneSettings (elem.header.guid, *typeSpecificDetails);
                    if (unappliedError.HasValue ()) {
                        GS::UniString notPutBack = PutElementBack (originalElem, mask, hasMemoChanges ? &originalMemo : nullptr, memoMask,
                            [] (const API_Element& before, const API_Element& after) { return CompareTypeBytes (before, after, sizeof (API_ZoneType)); },
                            [] (const API_ElementMemo& before, const API_ElementMemo& after) { return ComparePolygonMemo (before, after, false); });
                        GS::UniString idBack;
                        if (hasId && (ChangeElementId (elem.header.guid, originalId) != NoError || GetElementId (elem.header.guid, idBack) != NoError || idBack != originalId) && notPutBack.IsEmpty ()) {
                            notPutBack = "its Element ID could not be put back";
                        }
                        executionResults (CreateFailedExecutionResult (APIERR_GENERAL, *unappliedError + (notPutBack.IsEmpty () ? GS::UniString (" The zone was put back as it was.") : " The zone was not put back as it was: " + notPutBack + ".")));
                        continue;
                    }
                }

                // The arrowheads of a Line, PolyLine, Arc, Circle or Spline are read back: Archicad
                // answers NoError but keeps none on a Circle, which has no ends.
                if (lineArrowsGiven) {
                    API_Element kept = {};
                    kept.header.guid = elem.header.guid;
                    const GS::UniString notKept = ACAPI_Element_Get (&kept) == NoError ? CompareLineArrows (*typeSpecificDetails, elem, kept) : GS::UniString ("the element could not be read back");
                    if (!notKept.IsEmpty ()) {
                        const size_t typeSize = LineFamilyTypeSize (elem.header);
                        GS::UniString notPutBack = PutElementBack (originalElem, mask, hasMemoChanges ? &originalMemo : nullptr, memoMask,
                            [typeSize] (const API_Element& before, const API_Element& after) { return CompareTypeBytes (before, after, typeSize); },
                            [] (const API_ElementMemo& before, const API_ElementMemo& after) { return ComparePolygonMemo (before, after, false); });
                        GS::UniString idBack;
                        if (hasId && (ChangeElementId (elem.header.guid, originalId) != NoError || GetElementId (elem.header.guid, idBack) != NoError || idBack != originalId) && notPutBack.IsEmpty ()) {
                            notPutBack = "its Element ID could not be put back";
                        }
                        const bool isCircle = GetElemTypeId (elem.header) == API_CircleID;
                        executionResults (CreateFailedExecutionResult (APIERR_GENERAL, "Archicad did not keep the arrowheads (" + notKept + ")" +
                            (isCircle ? GS::UniString (": a Circle has no ends.") : GS::UniString (".")) +
                            (notPutBack.IsEmpty () ? GS::UniString (" The element was put back as it was.") : " The element was not put back as it was: " + notPutBack + ".")));
                        continue;
                    }
                }
            }

            // The visible of a placed tread, riser or structure, read back: when Archicad did not keep it,
            // what the item wrote is put back.
            if (requestedSubelementVisible.HasValue ()) {
                API_Element changedElem = {};
                changedElem.header.guid = elem.header.guid;
                err = ACAPI_Element_Get (&changedElem);
                const API_ElemTypeID subelementType = GetElemTypeId (elem.header);
                const bool keptVisible = subelementType == API_TreadID ? changedElem.stairTread.visible :
                                         subelementType == API_RiserID ? changedElem.stairRiser.visible : changedElem.stairStructure.visible;
                if (err != NoError || keptVisible != *requestedSubelementVisible) {
                    GS::UniString notPutBack = PutElementBack (originalElem, mask, nullptr, 0,
                        [&mask] (const API_Element& before, const API_Element& after) { return CompareGivenFields (before, after, mask); });
                    GS::UniString idBack;
                    if (hasId && (ChangeElementId (elem.header.guid, originalId) != NoError || GetElementId (elem.header.guid, idBack) != NoError || idBack != originalId) && notPutBack.IsEmpty ()) {
                        notPutBack = "its Element ID could not be put back";
                    }
                    const GS::UniString message = err != NoError
                        ? GS::UniString::Printf ("The element could not be read back after visible was changed (error %d).", static_cast<int> (err))
                        : GS::UniString ("Archicad did not apply visible: it reads ") + (keptVisible ? "true" : "false") + ".";
                    executionResults (CreateFailedExecutionResult (err != NoError ? err : APIERR_GENERAL, message +
                        (notPutBack.IsEmpty () ? GS::UniString (" The element was put back as it was.") : " The element was not put back as it was: " + notPutBack + ".")));
                    continue;
                }
            }

            if (drwIndexTarget >= 0) {
                if (IsOpeningType (elem.header) && drwIndexTarget > 7) {
                    // Openings (Door/Window/Skylight) can only reach levels above 7 by
                    // temporarily elevating their host wall/roof step by step, then
                    // bringing it back the same way (BringToFront is unreliable on walls).
                    const API_Guid* hostGuidPtr = openingToHost.GetPtr (elem.header.guid);
                    if (hostGuidPtr != nullptr) {
                        API_Element hostElem = {};
                        hostElem.header.guid = *hostGuidPtr;
                        if (ACAPI_Element_Get (&hostElem) == NoError) {
                            const Int32 hostOriginal = (Int32) hostElem.header.drwIndex;
                            const Int32 target       = GS::Max (8, GS::Min ((Int32) drwIndexTarget, 14));
                            const Int32 steps        = target - hostOriginal;
                            GS::Array<API_Guid> hostGuids = { *hostGuidPtr };
                            if (steps > 0) {
                                // Step host up — opening follows
                                for (Int32 i = 0; i < steps; ++i)
                                    ACAPI_Grouping_Tool (hostGuids, APITool_BringForward, nullptr);
                                // Step host back down — opening stays elevated
                                for (Int32 i = 0; i < steps; ++i)
                                    ACAPI_Grouping_Tool (hostGuids, APITool_SendBackward, nullptr);
                            }
                        }
                    }
                } else if (drwIndexTarget == 0 && IsOpeningType (elem.header)) {
                    // Reset elevated opening via its host (direct ResetOrder on opening doesn't work)
                    const API_Guid* hostGuidPtr = openingToHost.GetPtr (elem.header.guid);
                    if (hostGuidPtr != nullptr) {
                        GS::Array<API_Guid> hostGuids = { *hostGuidPtr };
                        ACAPI_Grouping_Tool (hostGuids, APITool_ResetOrder, nullptr);
                    }
                } else {
                    MoveElementToDrawIndex (elem.header, (Int32) drwIndexTarget);
                }
            }

            // Reported live (#1476): ACAPI_Element_Change can return NoError on a placed
            // Drawing and still keep its old drawingScale, while the rest of the change
            // (ratio, name, ...) is applied. Read it back so an ignored scale is not
            // reported as a success.
            if (requestedDrawingScale.HasValue ()) {
                API_Element changedElem = {};
                changedElem.header.guid = elem.header.guid;
                if (ACAPI_Element_Get (&changedElem) == NoError &&
                    GS::Abs (changedElem.drawing.drawingScale - *requestedDrawingScale) > 1e-9 * GS::Max (1.0, GS::Abs (*requestedDrawingScale))) {
                    executionResults (CreateFailedExecutionResult (APIERR_GENERAL, GS::UniString::Printf (
                        "Archicad did not apply drawingScale: it stayed %g instead of %g. The other details given were applied.",
                        changedElem.drawing.drawingScale, *requestedDrawingScale)));
                    continue;
                }
            }
            const GS::UniString wallValuesNotApplied = DescribeWallValuesNotApplied (elem.header.guid, requestedWallValues);
            if (!wallValuesNotApplied.IsEmpty ()) {
                executionResults (CreateFailedExecutionResult (APIERR_GENERAL,
                    "Archicad did not apply " + wallValuesNotApplied + ". The other details given were applied."));
                continue;
            }
            if (requestedLineCategory.HasValue ()) {
                API_Element changedElem = {};
                changedElem.header.guid = elem.header.guid;
                if (ACAPI_Element_Get (&changedElem) == NoError && GetLineFamilyDetermination (changedElem) != *requestedLineCategory) {
                    executionResults (CreateFailedExecutionResult (APIERR_GENERAL,
                        "Archicad did not apply lineCategory: it stayed " + LineCategoryToString (GetLineFamilyDetermination (changedElem)) +
                        " instead of " + LineCategoryToString (*requestedLineCategory) + ". The other details given were applied."));
                    continue;
                }
            }
            if (requestedFloorIndex.HasValue () || requestedLayerIndex.HasValue ()) {
                const GS::UniString notApplied = DescribeHeaderNotApplied (elem.header, requestedFloorIndex, requestedLayerIndex);
                if (!notApplied.IsEmpty ()) {
                    executionResults (CreateFailedExecutionResult (APIERR_GENERAL, notApplied));
                    continue;
                }
            }
            if (moveBackToPosition) {
                // Archicad keeps an element's height above its home story, so a new story moves it
                // by the level difference. It is dragged back by that (as MoveElements does, which
                // keeps the new story), and the Openings cut into it, which a drag of the element
                // leaves where they are, get their anchor altitude back (#3161).
                const double levelDifference = GetZPos (currentHead.floorInd, 0.0, stories) - GetZPos (*requestedFloorIndex, 0.0, stories);
                if (std::fabs (levelDifference) > 1e-9) {
                    GS::Array<API_Neig> elementsToEdit = { API_Neig (elem.header.guid) };
                    API_EditPars editPars = {};
                    editPars.typeID = APIEdit_Drag;
                    editPars.endC.x = 0.0;
                    editPars.endC.y = 0.0;
                    editPars.endC.z = levelDifference;
                    editPars.withDelete = true;
                    err = ACAPI_Element_Edit (&elementsToEdit, editPars);
                    if (err != NoError) {
                        executionResults (CreateFailedExecutionResult (err, GS::UniString::Printf (
                            "The home story was changed to %d, but the element could not be moved back by %g to keep its position. The other details given were applied.",
                            static_cast<int> (*requestedFloorIndex), levelDifference)));
                        continue;
                    }
                    const GS::UniString storyNotKept = DescribeHeaderNotApplied (elem.header, requestedFloorIndex, GS::NoValue);
                    if (!storyNotKept.IsEmpty ()) {
                        executionResults (CreateFailedExecutionResult (APIERR_GENERAL,
                            "The element was moved back to keep its position, but its home story did not stay the requested one: " + storyNotKept));
                        continue;
                    }
                    const GS::UniString openingsNotKept = RestoreOpeningAnchorLevels (openingAnchorLevels, stories);
                    if (!openingsNotKept.IsEmpty ()) {
                        executionResults (CreateFailedExecutionResult (APIERR_GENERAL,
                            "The home story was changed and the element kept its position, but " + openingsNotKept + "."));
                        continue;
                    }
                }
            }
            if (requestedDrawingSettings.HasValue ()) {
                API_Element changedElem = {};
                changedElem.header.guid = elem.header.guid;
                if (ACAPI_Element_Get (&changedElem) == NoError) {
                    const GS::UniString notApplied = requestedDrawingSettings.NotApplied (changedElem.drawing);
                    if (!notApplied.IsEmpty ()) {
                        executionResults (CreateFailedExecutionResult (APIERR_GENERAL,
                            "Archicad did not apply " + notApplied + " of the Drawing. The other details given were applied."));
                        continue;
                    }
                }
            }
            // Checked last, after the other read-backs and the move back (#3495).
            const GS::UniString drawIndexNotApplied = DescribeDrawIndexNotApplied (elem, drwIndexTarget);
            if (!drawIndexNotApplied.IsEmpty ()) {
                executionResults (CreateFailedExecutionResult (APIERR_GENERAL, drawIndexNotApplied));
                continue;
            }

            changeReporter.MarkChanged (elem.header.guid);
            if (isRailingStoryChange) {
                railingStoryChecks.Push ({ currentIndex, elem.header.guid, *requestedFloorIndex, railingBottom,
                    currentHead.floorInd, GetZPos (currentHead.floorInd, originalElem.railing.bottomOffset, stories) });
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }

        return NoError;
    });
    if (progress.IsCancelled ()) {
        return CreateCancelledErrorResponse (progress);
    }

    // The railings on a new home story, read back after the undo step (inside it a railing's bottomOffset
    // still reads as before); one that is not where it was asked to be is moved there, and one that cannot
    // be is put back on its old story (#4518). Inside a batch the undo step is the batch's, so they are not.
    if (!UndoableBatchScope::IsOpen ()) {
        for (const RailingStoryCheck& check : railingStoryChecks) {
            const GS::UniString notPlaced = PlaceRailingOnStory (check.guid, check.floorInd, check.bottom, stories);
            if (notPlaced.IsEmpty ()) {
                continue;
            }
            const GS::UniString notPutBack = PlaceRailingOnStory (check.guid, check.oldFloorInd, check.oldBottom, stories);
            results[check.resultIndex] = CreateFailedExecutionResult (APIERR_GENERAL,
                "Archicad did not keep the railing on its new home story at its height: " + notPlaced +
                (notPutBack.IsEmpty () ? GS::UniString (". It was put back on its old story at its old height; its other details were applied.")
                                       : ". It could not be put back on its old story either: " + notPutBack + "."));
        }
    }

    changeReporter.Report ();

    GS::ObjectState response;
    const auto& responseResults = response.AddList<GS::ObjectState> ("executionResults");
    for (const GS::ObjectState& result : results) {
        responseResults (result);
    }

    return response;
}

SetElementInfoStringsCommand::SetElementInfoStringsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetElementInfoStringsCommand::GetName () const
{
    return "SetElementInfoStrings";
}

GS::Optional<GS::UniString> SetElementInfoStringsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "type": "array",
                "items": {
                    "$ref": "#/ElementInfoString"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> SetElementInfoStringsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState SetElementInfoStringsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ElementChangeReporter changeReporter;
    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId != nullptr) {
            changeReporter.Add (GetGuidFromObjectState (*elementId));
        }
    }

    CallUndoableCommand ("SetElementInfoStrings",[&]() -> GSErrCode {
        for (const GS::ObjectState& element : elements) {
            const GS::ObjectState* elementId = element.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            GS::UniString infoString;
            if (!element.Get ("infoString", infoString)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "infoString is missing"));
                continue;
            }

            const API_Guid elemGuid = GetGuidFromObjectState (*elementId);
            // ChangeElementId reads the ID back: Archicad answers NoError for some elements and
            // keeps the old ID, e.g. for an Electrical Device in Archicad 30.
            const GSErrCode err = ChangeElementId (elemGuid, infoString);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, err == APIERR_REFUSEDPAR
                    ? "Archicad did not keep the new info string (Element ID) of the element"
                    : "Failed to change the info string of the element"));
                continue;
            }

            changeReporter.MarkChanged (elemGuid);
            executionResults (CreateSuccessfulExecutionResult ());
        }

        return NoError;
    });

    changeReporter.Report ();

    return response;
}

GetSelectedElementsCommand::GetSelectedElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetSelectedElementsCommand::GetName () const
{
    return "GetSelectedElements";
}

GS::Optional<GS::UniString> GetSelectedElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::ObjectState GetSelectedElementsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    API_SelectionInfo selectionInfo = {};
    GS::Array<API_Neig> selectedNeigs;
    GSErrCode err = ACAPI_Selection_Get (&selectionInfo, &selectedNeigs, false);
    // The marquee polygon handle is owned by the caller (same as the Selection_Manager DevKit example).
    BMKillHandle (reinterpret_cast<GSHandle*> (&selectionInfo.marquee.coords));
    if (err != NoError && err != APIERR_NOSEL) {
        return CreateErrorResponse (err, "Failed to retrieve selected elements.");
    }

    GS::ObjectState response;
    const auto& elementsList = response.AddList<GS::ObjectState> ("elements");
    if (err == APIERR_NOSEL || selectionInfo.typeID == API_SelEmpty) {
        return response;
    }

    for (const API_Neig& selectedNeig : selectedNeigs) {
        elementsList (CreateElementIdObjectState (GetParentElemOfSectElem (selectedNeig.guid)));
    }

    return response;
}

ChangeSelectionOfElementsCommand::ChangeSelectionOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ChangeSelectionOfElementsCommand::GetName () const
{
    return "ChangeSelectionOfElements";
}

GS::Optional<GS::UniString> ChangeSelectionOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "addElementsToSelection": {
                "$ref": "#/Elements"
            },
            "removeElementsFromSelection": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
        ]
    })";
}

GS::Optional<GS::UniString> ChangeSelectionOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResultsOfAddToSelection": {
                "$ref": "#/ExecutionResults"
            },
            "executionResultsOfRemoveFromSelection": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResultsOfAddToSelection",
            "executionResultsOfRemoveFromSelection"
        ]
    })";
}

// The guids of the selected elements, each also as its owner (GetSelectedElements reports
// section elements as their owner, so a guid given in either form is found).
static GS::HashSet<API_Guid> GetSelectedGuids ()
{
    GS::HashSet<API_Guid> guids;
    API_SelectionInfo selectionInfo = {};
    GS::Array<API_Neig> selectedNeigs;
    const GSErrCode err = ACAPI_Selection_Get (&selectionInfo, &selectedNeigs, false);
    BMKillHandle (reinterpret_cast<GSHandle*> (&selectionInfo.marquee.coords));
    if (err != NoError) {
        return guids;
    }
    for (const API_Neig& neig : selectedNeigs) {
        guids.Add (neig.guid);
        guids.Add (GetParentElemOfSectElem (neig.guid));
    }
    return guids;
}

// Whether the current window is the 3D window showing a chosen set of elements instead of every element
// its element type and story filter lets through.
static bool Does3DWindowShowChosenElements ()
{
    API_WindowInfo currentWindow = {};
    if (ACAPI_Window_GetCurrentWindow (&currentWindow) != NoError || currentWindow.typeID != APIWind_3DModelID) {
        return false;
    }
#ifdef ServerMainVers_2600
    API_3DFilterAndCutSettings filter {};
#else
    API_3DImageInfo filter {};
#endif
    return ACAPI_View_Get3DImageSets (&filter) == NoError && filter.filterMode == API_FilterBySelection;
}

// Adds a list of elements to the selection, or removes it, and returns one execution
// result per element of the list.
//
// ACAPI_Selection_Select takes an array, and one call per element costs a selection
// transaction each: a list of some thousands then takes minutes, and a list of tens of
// thousands does not finish inside any sensible timeout. So the whole list goes in one
// call. That call reports a single error code, so when it fails the elements are tried
// one by one, which says which of them Archicad refused and keeps the per-element
// results of the response meaningful.
static GS::Array<GS::ObjectState> ChangeSelectionOfElements (const GS::Array<GS::ObjectState>& elements, bool add)
{
    const char* const failure = add ? "Failed to add to selection" : "Failed to remove from selection";

    GS::Array<API_Neig> neigs;
    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId != nullptr) {
            neigs.Push (API_Neig (GetGuidFromObjectState (*elementId)));
        }
    }

    GS::Array<GSErrCode> errors;
    const GSErrCode err = neigs.IsEmpty () ? NoError : ACAPI_Selection_Select (neigs, add);
    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            errors.Push (APIERR_BADPARS);
        } else if (err == NoError) {
            errors.Push (NoError);
        } else {
            errors.Push (ACAPI_Selection_Select ({ API_Neig (GetGuidFromObjectState (*elementId)) }, add));
        }
    }

    // ACAPI_Selection_Select answers NoError also for an element it leaves out: one on a hidden
    // layer, or one the current window does not show (a 2D element while the 3D window is
    // active). The selection is read back, so such an element is reported instead of a success.
    const GS::HashSet<API_Guid> selected = GetSelectedGuids ();
    // When the 3D window shows a chosen set of elements (ShowElementsIn3D, Show Selection in 3D), the
    // selection read back here still holds an element outside that set, and Archicad drops it once the
    // command has ended, so there the visibility in 3D is asked for as well. An element hidden by the
    // element type filter of the 3D window stays selected.
    const bool windowShowsChosenElements = Does3DWindowShowChosenElements ();
    GS::Array<GS::ObjectState> results;
    for (UIndex i = 0; i < elements.GetSize (); ++i) {
        const GS::ObjectState* elementId = elements[i].Get ("elementId");
        if (elementId == nullptr) {
            results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
        } else if (errors[i] != NoError) {
            results.Push (CreateFailedExecutionResult (errors[i], failure));
        } else if (selected.Contains (GetGuidFromObjectState (*elementId)) != add ||
                   (add && windowShowsChosenElements && !ACAPI_Element_Filter (GetGuidFromObjectState (*elementId), APIFilt_In3D))) {
            API_Elem_Head header = {};
            header.guid = GetGuidFromObjectState (*elementId);
            if (ACAPI_Element_GetHeader (&header) != NoError) {
                results.Push (CreateFailedExecutionResult (APIERR_BADID, "The element does not exist."));
            } else {
                results.Push (CreateFailedExecutionResult (APIERR_GENERAL, add
                    ? "Archicad did not select the element: it is on a hidden layer, hidden by the renovation filter, or the current window does not show it (for example a 2D element in the 3D window, or an element that ShowElementsIn3D left out)."
                    : "Archicad did not remove the element from the selection."));
            }
        } else {
            results.Push (CreateSuccessfulExecutionResult ());
        }
    }
    return results;
}

GS::ObjectState ChangeSelectionOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> addElementsToSelection;
    parameters.Get ("addElementsToSelection", addElementsToSelection);
    GS::Array<GS::ObjectState> removeElementsFromSelection;
    parameters.Get ("removeElementsFromSelection", removeElementsFromSelection);

    GS::ObjectState response;
    const auto& executionResultsOfAddToSelection = response.AddList<GS::ObjectState> ("executionResultsOfAddToSelection");
    const auto& executionResultsOfRemoveFromSelection = response.AddList<GS::ObjectState> ("executionResultsOfRemoveFromSelection");

    for (const GS::ObjectState& result : ChangeSelectionOfElements (addElementsToSelection, true)) {
        executionResultsOfAddToSelection (result);
    }

    for (const GS::ObjectState& result : ChangeSelectionOfElements (removeElementsFromSelection, false)) {
        executionResultsOfRemoveFromSelection (result);
    }

    return response;
}

DeselectAllCommand::DeselectAllCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeselectAllCommand::GetName () const
{
    return "DeselectAll";
}

GS::Optional<GS::UniString> DeselectAllCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState DeselectAllCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    const GSErrCode err = ACAPI_Selection_DeselectAll ();
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to deselect all elements.");
    }

    return CreateSuccessfulExecutionResult ();
}

// The marquee of the current window is read and written through API_SelectionInfo:
// typeID tells the marquee shape (API_MarqueeHorBox, API_MarqueeRotBox, API_MarqueePoly),
// marquee.box/boxRotAngle hold a rectangle, marquee.coords/nCoords a polygon, and multiStory
// the "thick" marquee. Measured on Archicad 29:
// - Unlike memo polygons, marquee.coords is 0-based: nCoords vertices from index 0, the last
//   one repeating the first. Writing it 1-based adds the unused vertex 0 (the origin) to the
//   outline, which reading it 1-based hides.
// - A rotated rectangle has no coords, also when it is drawn by hand. Its box lies in the
//   coordinate system rotated by boxRotAngle around the project origin, so the corners of the
//   outline are the box's corners rotated by boxRotAngle around the origin.

static bool IsMarqueeSelectionType (API_SelTypeID typeID)
{
    return typeID == API_MarqueePoly || typeID == API_MarqueeHorBox || typeID == API_MarqueeRotBox;
}

static GS::ObjectState CreateBoxObjectState (const API_Box& box)
{
    return GS::ObjectState (
        "xMin", box.xMin,
        "yMin", box.yMin,
        "xMax", box.xMax,
        "yMax", box.yMax);
}

static void AddMarqueePolygonFromCoords (const API_Region& marquee, GS::ObjectState& os)
{
    if (marquee.coords == nullptr) {
        return;
    }

    const GSSize handleSize = BMhGetSize (reinterpret_cast<GSHandle> (marquee.coords)) / sizeof (API_Coord);
    GSSize count = handleSize;
    if (marquee.nCoords > 0 && marquee.nCoords < count) {
        count = marquee.nCoords;
    }

    // The closing vertex repeats the first one; the response lists each vertex once.
    if (count > 1 && IsSame2DCoordinate ((*marquee.coords)[count - 1], (*marquee.coords)[0])) {
        --count;
    }
    if (count < 1) {
        return;
    }

    const auto& polygon = os.AddList<GS::ObjectState> ("polygon");
    for (GSIndex i = 0; i < count; ++i) {
        polygon (Create2DCoordinateObjectState ((*marquee.coords)[i]));
    }
}

static void AddRotatedBoxPolygon (const API_Box& box, double rotationAngle, GS::ObjectState& os)
{
    const double c = std::cos (rotationAngle);
    const double s = std::sin (rotationAngle);
    const auto& polygon = os.AddList<GS::ObjectState> ("polygon");
    for (const API_Coord& corner : { API_Coord { box.xMin, box.yMin }, API_Coord { box.xMax, box.yMin }, API_Coord { box.xMax, box.yMax }, API_Coord { box.xMin, box.yMax } }) {
        polygon (Create2DCoordinateObjectState ({ corner.x * c - corner.y * s, corner.x * s + corner.y * c }));
    }
}

GetMarqueeCommand::GetMarqueeCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetMarqueeCommand::GetName () const
{
    return "GetMarquee";
}

GS::Optional<GS::UniString> GetMarqueeCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "type": {
                "$ref": "#/MarqueeType"
            },
            "multiStory": {
                "type": "boolean",
                "description": "True for a multi-story (thick) marquee, false for a single-story (thin) one. Absent when there is no marquee."
            },
            "box": {
                "$ref": "#/BoundingBox2D",
                "description": "The rectangle of a 'rectangle' or 'rotatedRectangle' marquee. For a rotated rectangle it is given as Archicad stores it: in the coordinate system rotated by rotationAngle around the project origin, not around the box itself. Use polygon for the corners on the plan."
            },
            "rotationAngle": {
                "type": "number",
                "description": "The rotation angle (radians) of a 'rotatedRectangle' marquee."
            },
            "polygon": {
                "type": "array",
                "description": "The vertices of the marquee outline on the plan, each listed once: the four corners of a 'rectangle' or 'rotatedRectangle' marquee, the vertices of a 'polygon' marquee.",
                "items": {
                    "$ref": "#/Coordinate2D"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "type"
        ]
    })";
}

GS::ObjectState GetMarqueeCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    API_SelectionInfo selectionInfo = {};
    GS::Array<API_Neig> selectedNeigs;
    const GSErrCode err = ACAPI_Selection_Get (&selectionInfo, &selectedNeigs, false);
    if (err != NoError && err != APIERR_NOSEL) {
        BMKillHandle (reinterpret_cast<GSHandle*> (&selectionInfo.marquee.coords));
        return CreateErrorResponse (err, "Failed to retrieve the marquee.");
    }

    // APIERR_NOSEL only means that no element is selected: a marquee drawn over empty space
    // returns it too, with typeID still holding the marquee type. So typeID alone decides.
    GS::ObjectState response;
    if (!IsMarqueeSelectionType (selectionInfo.typeID)) {
        BMKillHandle (reinterpret_cast<GSHandle*> (&selectionInfo.marquee.coords));
        response.Add ("type", GS::UniString ("none"));
        return response;
    }

    const API_Region& marquee = selectionInfo.marquee;
    switch (selectionInfo.typeID) {
        case API_MarqueeHorBox:
            response.Add ("type", GS::UniString ("rectangle"));
            response.Add ("box", CreateBoxObjectState (marquee.box));
            {
                const auto& polygon = response.AddList<GS::ObjectState> ("polygon");
                polygon (Create2DCoordinateObjectState ({ marquee.box.xMin, marquee.box.yMin }));
                polygon (Create2DCoordinateObjectState ({ marquee.box.xMax, marquee.box.yMin }));
                polygon (Create2DCoordinateObjectState ({ marquee.box.xMax, marquee.box.yMax }));
                polygon (Create2DCoordinateObjectState ({ marquee.box.xMin, marquee.box.yMax }));
            }
            break;
        case API_MarqueeRotBox:
            response.Add ("type", GS::UniString ("rotatedRectangle"));
            response.Add ("box", CreateBoxObjectState (marquee.box));
            response.Add ("rotationAngle", marquee.boxRotAngle);
            AddRotatedBoxPolygon (marquee.box, marquee.boxRotAngle, response);
            break;
        default:
            response.Add ("type", GS::UniString ("polygon"));
            AddMarqueePolygonFromCoords (marquee, response);
            break;
    }
    response.Add ("multiStory", selectionInfo.multiStory);

    BMKillHandle (reinterpret_cast<GSHandle*> (&selectionInfo.marquee.coords));

    return response;
}

SetMarqueeCommand::SetMarqueeCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetMarqueeCommand::GetName () const
{
    return "SetMarquee";
}

GS::Optional<GS::UniString> SetMarqueeCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "polygon": {
                "type": "array",
                "description": "The vertices of a polygon marquee, in order. The polygon is closed automatically; a repeated first vertex at the end is accepted. Give either polygon or box.",
                "items": {
                    "$ref": "#/Coordinate2D"
                },
                "minItems": 3
            },
            "box": {
                "$ref": "#/BoundingBox2D",
                "description": "A rectangle marquee. With rotationAngle it is a rotated rectangle, and the box is read the way Archicad stores it (see GetMarquee): in the coordinate system rotated by rotationAngle around the project origin. Give either polygon or box."
            },
            "rotationAngle": {
                "type": "number",
                "description": "Rotation angle (radians) of the box around the project origin. Only together with box. The default is 0: a horizontal rectangle."
            },
            "multiStory": {
                "type": "boolean",
                "description": "True for a multi-story (thick) marquee, false for a single-story (thin) one. The default is false."
            }
        },
        "additionalProperties": false,
        "required": [
        ]
    })";
}

GS::Optional<GS::UniString> SetMarqueeCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState SetMarqueeCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> polygon;
    const bool hasPolygon = parameters.Get ("polygon", polygon) && !polygon.IsEmpty ();
    GS::ObjectState boxOS;
    const bool hasBox = parameters.Get ("box", boxOS);
    if (hasPolygon && hasBox) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "Give either polygon or box, not both.");
    }
    if (!hasBox && parameters.Contains ("rotationAngle")) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "rotationAngle needs a box.");
    }

    API_SelectionInfo selectionInfo = {};
    parameters.Get ("multiStory", selectionInfo.multiStory);

    if (hasBox) {
        API_Box& box = selectionInfo.marquee.box;
        if (!boxOS.Get ("xMin", box.xMin) || !boxOS.Get ("yMin", box.yMin) ||
            !boxOS.Get ("xMax", box.xMax) || !boxOS.Get ("yMax", box.yMax)) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "box needs xMin, yMin, xMax and yMax.");
        }
        if (box.xMax <= box.xMin || box.yMax <= box.yMin) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "box must have a positive width and height.");
        }
        double rotationAngle = 0.0;
        parameters.Get ("rotationAngle", rotationAngle);
        if (std::fabs (rotationAngle) > 1e-9) {
            selectionInfo.typeID = API_MarqueeRotBox;
            selectionInfo.marquee.boxRotAngle = rotationAngle;
        } else {
            selectionInfo.typeID = API_MarqueeHorBox;
        }
    } else if (hasPolygon) {
        // The closing vertex is added here, so drop it when the caller already repeated the first one.
        USize nUnique = polygon.GetSize ();
        if (nUnique > 1 && IsSame2DCoordinate (polygon[nUnique - 1], polygon[0])) {
            --nUnique;
        }
        if (nUnique < 3) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "polygon needs at least 3 distinct vertices.");
        }

        // 0-based, unlike memo polygons, with the closing vertex repeated (see above).
        const Int32 nCoords = (Int32) nUnique + 1;
        selectionInfo.typeID = API_MarqueePoly;
        selectionInfo.marquee.nCoords = nCoords;
        selectionInfo.marquee.coords = reinterpret_cast<API_Coord**> (BMAllocateHandle (nCoords * sizeof (API_Coord), ALLOCATE_CLEAR, 0));
        if (selectionInfo.marquee.coords == nullptr) {
            return CreateFailedExecutionResult (APIERR_MEMFULL, "Failed to allocate the marquee polygon.");
        }
        for (USize i = 0; i < nUnique; ++i) {
            (*selectionInfo.marquee.coords)[i] = Get2DCoordinateFromObjectState (polygon[i]);
        }
        (*selectionInfo.marquee.coords)[nUnique] = (*selectionInfo.marquee.coords)[0];
    } else {
        selectionInfo.typeID = API_SelEmpty; // removes the marquee
    }

    const GSErrCode err = ACAPI_Selection_SetMarquee (&selectionInfo);
    BMKillHandle (reinterpret_cast<GSHandle*> (&selectionInfo.marquee.coords));
    if (err != NoError) {
        return CreateFailedExecutionResult (err, selectionInfo.typeID == API_SelEmpty ? "Failed to remove the marquee." : "Failed to set the marquee.");
    }

    return CreateSuccessfulExecutionResult ();
}

GetSubelementsOfHierarchicalElementsCommand::GetSubelementsOfHierarchicalElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetSubelementsOfHierarchicalElementsCommand::GetName () const
{
    return "GetSubelementsOfHierarchicalElements";
}

GS::Optional<GS::UniString> GetSubelementsOfHierarchicalElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetSubelementsOfHierarchicalElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "subelements": {
                "type": "array",
                "items": {
                    "$ref": "#/SubelementsOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "subelements"
        ]
    })";
}

template<typename APIElemType>
static void AddSubelementsToObjectState (GS::ObjectState& subelements, APIElemType* subelemArray, const char* subelementType)
{
    const GSSize nSubelementsWithThisType = BMGetPtrSize (reinterpret_cast<GSPtr>(subelemArray)) / sizeof (APIElemType);
    if (nSubelementsWithThisType == 0) {
        return;
    }

    const auto& subelementsWithThisType = subelements.AddList<GS::ObjectState> (subelementType);
    for (GSIndex i = 0; i < nSubelementsWithThisType; ++i) {
        subelementsWithThisType (CreateElementIdObjectState (subelemArray[i].head.guid));
    }
}

GS::ObjectState GetSubelementsOfHierarchicalElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& subelementsOfHierarchicalElements = response.AddList<GS::ObjectState> ("subelements");

    for (const GS::ObjectState& hierarchicalElement : elements) {
        const GS::ObjectState* elementId = hierarchicalElement.Get ("elementId");
        if (elementId == nullptr) {
            subelementsOfHierarchicalElements (CreateErrorResponse (APIERR_BADPARS, "elementId of hierarchicalElement is missing"));
            continue;
        }

        const API_Guid elemGuid = GetGuidFromObjectState (*elementId);

#ifdef ServerMainVers_2800
        API_Elem_Head header = {};
        header.guid = elemGuid;
        if (ACAPI_Element_GetHeader (&header) == NoError && GetElemTypeId (header) == API_ExternalElemID) {
            std::vector<API_SubElement> externalSubelements;
            const GS::OnExit externalGuard ([&externalSubelements] () {
                for (API_SubElement& externalSubelement : externalSubelements) {
                    ACAPI_DisposeElemMemoHdls (&externalSubelement.memo);
                }
            });
            const GSErrCode err = ACAPI_Element_GetMemo_ExternalHierarchical (elemGuid, externalSubelements);
            if (err != NoError) {
                subelementsOfHierarchicalElements (CreateErrorResponse (err, "Failed to get the subelements"));
                continue;
            }

            GS::ObjectState subelements;
            if (!externalSubelements.empty ()) {
                const auto& externalSubelementIds = subelements.AddList<GS::ObjectState> ("externalSubelements");
                for (const API_SubElement& externalSubelement : externalSubelements) {
                    externalSubelementIds (CreateElementIdObjectState (externalSubelement.subElem.header.guid));
                }
            }
            subelementsOfHierarchicalElements (subelements);
            continue;
        }
#endif

        API_ElementMemo memo = {};
        const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
        GSErrCode err = ACAPI_Element_GetMemo (elemGuid, &memo, APIMemoMask_All);

        if (err != NoError) {
            subelementsOfHierarchicalElements (CreateErrorResponse (err, "Failed to get the subelements"));
            continue;
        }

        GS::ObjectState subelements;

#define AddSubelements(memoArrayFieldName) AddSubelementsToObjectState(subelements, memo.memoArrayFieldName, #memoArrayFieldName)

        AddSubelements (cWallSegments);
        AddSubelements (cWallFrames);
        AddSubelements (cWallPanels);
        AddSubelements (cWallJunctions);
        AddSubelements (cWallAccessories);

        AddSubelements (stairRisers);
        AddSubelements (stairTreads);
        AddSubelements (stairStructures);

        AddSubelements (railingNodes);
        AddSubelements (railingSegments);
        AddSubelements (railingPosts);
        AddSubelements (railingRailEnds);
        AddSubelements (railingRailConnections);
        AddSubelements (railingHandrailEnds);
        AddSubelements (railingHandrailConnections);
        AddSubelements (railingToprailEnds);
        AddSubelements (railingToprailConnections);
        AddSubelements (railingRails);
        AddSubelements (railingToprails);
        AddSubelements (railingHandrails);
        const GS::Array<RailingPatternOfSegment> railingPatterns = GetRailingPatternsOfMemo (memo);
        if (!railingPatterns.IsEmpty ()) {
            const auto& patternIds = subelements.AddList<GS::ObjectState> ("railingPatterns");
            for (const RailingPatternOfSegment& pattern : railingPatterns) {
                patternIds (CreateElementIdObjectState (pattern.pattern));
            }
        }
        AddSubelements (railingInnerPosts);
        AddSubelements (railingPanels);
        AddSubelements (railingBalusterSets);
        AddSubelements (railingBalusters);

        AddSubelements (beamSegments);

        AddSubelements (columnSegments);

#undef AddSubelements

        subelementsOfHierarchicalElements (subelements);
    }

    return response;
}

GetRailingSegmentPatternsCommand::GetRailingSegmentPatternsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetRailingSegmentPatternsCommand::GetName () const
{
    return "GetRailingSegmentPatterns";
}

GS::Optional<GS::UniString> GetRailingSegmentPatternsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The railings to read."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetRailingSegmentPatternsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "railings": {
                "type": "array",
                "description": "One item per given element, in the order of the input. An element that is not a railing, or whose segments cannot be read, is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/RailingSegmentPatternsResult"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "railings"
        ]
    })";
}

namespace {

// The components of a pattern entry (API_RailingSegmentType::defPattern) are settings, not placed
// elements: they have no owner and no library part to look up, only the symbol they are drawn with.
void AddRailingEntrySymbol (GS::ObjectState& os, const API_Guid& symbolId)
{
    if (symbolId != APINULLGuid) {
        os.Add ("symbolId", APIGuidToString (symbolId));
    }
}

// The library parts of the given symbols (the main GUIDs in symbID), as libPart objects, found in
// one pass over the loaded library parts: a pattern model is no placed element, so
// ACAPI_LibraryPart_GetElemLibPartUnId has nothing to read for it.
GS::HashTable<API_Guid, GS::ObjectState> GetRailingSymbolLibParts (const GS::HashSet<API_Guid>& symbols)
{
    GS::HashTable<API_Guid, GS::ObjectState> found;
    Int32 partCount = 0;
    if (symbols.IsEmpty () || ACAPI_LibraryPart_GetNum (&partCount) != NoError) {
        return found;
    }
    for (Int32 i = 1; i <= partCount && found.GetSize () < symbols.GetSize (); ++i) {
        API_LibPart libPart = {};
        libPart.index = i;
        if (ACAPI_LibraryPart_Get (&libPart) != NoError) {
            continue;
        }
        delete libPart.location;
        const API_Guid mainGuid = GSGuid2APIGuid (GS::UnID (libPart.ownUnID).GetMainGuid ());
        if (symbols.Contains (mainGuid) && !found.ContainsKey (mainGuid)) {
            found.Add (mainGuid, GS::ObjectState (
                "name", GS::UniString (libPart.docu_UName),
                "parentUnID", CreateGuidObjectState (GS::UnID (libPart.parentUnID).GetMainGuid ()),
                "ownUnID", CreateGuidObjectState (GS::UnID (libPart.ownUnID).GetMainGuid ())));
        }
    }
    return found;
}

GS::ObjectState CreateRailingPatternEntryObjectState (const API_RailingPatternType& pattern)
{
    GS::ObjectState panel;
    AddRailingEntrySymbol (panel, pattern.defPanel.symbID);
    panel.Add ("visible", pattern.defPanel.visible);
    panel.Add ("frame", CreateRailingFrameObjectState (pattern.defPanel.frame));

    GS::ObjectState balusterSet;
    balusterSet.Add ("frame", CreateRailingFrameObjectState (pattern.defBalusterSet.frame));
    balusterSet.Add ("distribution", CreateRailingDistributionObjectState (pattern.defBalusterSet.distribution));
    balusterSet.Add ("balusterCount", static_cast<Int32> (pattern.defBalusterSet.nBalusters));

    GS::ObjectState baluster;
    AddRailingEntrySymbol (baluster, pattern.defBalusterSet.defBaluster.symbID);
    baluster.Add ("horizontalPosition", CreateRailingHorizontalPositionObjectState (pattern.defBalusterSet.defBaluster.horizontalPosition));

    GS::ObjectState innerPost;
    AddRailingEntrySymbol (innerPost, pattern.defInnerPost.symbID);
    innerPost.Add ("doublePostOffset", pattern.defInnerPost.doublePostOffset);
    innerPost.Add ("postCount", static_cast<Int32> (pattern.defInnerPost.postNum));
    innerPost.Add ("verticalPosition", CreateRailingVerticalPositionObjectState (pattern.defInnerPost.verticalPosition));
    innerPost.Add ("horizontalPosition", CreateRailingHorizontalPositionObjectState (pattern.defInnerPost.horizontalPosition));

    GS::ObjectState entry;
    entry.Add ("distribution", CreateRailingDistributionObjectState (pattern.distribution));
    entry.Add ("panelCount", static_cast<Int32> (pattern.nPanels));
    entry.Add ("balusterSetCount", static_cast<Int32> (pattern.nBalusterSets));
    entry.Add ("innerPostCount", static_cast<Int32> (pattern.nInnerPosts));
    GS::HashSet<API_Guid> symbols;
    for (const API_Guid& symbol : { pattern.defPanel.symbID, pattern.defBalusterSet.defBaluster.symbID, pattern.defInnerPost.symbID }) {
        if (symbol != APINULLGuid) {
            symbols.Add (symbol);
        }
    }
    const GS::HashTable<API_Guid, GS::ObjectState> libParts = GetRailingSymbolLibParts (symbols);
    const auto addLibPart = [&libParts] (GS::ObjectState& os, const API_Guid& symbol) {
        if (libParts.ContainsKey (symbol)) {
            os.Add ("libPart", libParts[symbol]);
        }
    };
    addLibPart (panel, pattern.defPanel.symbID);
    addLibPart (baluster, pattern.defBalusterSet.defBaluster.symbID);
    addLibPart (innerPost, pattern.defInnerPost.symbID);
    entry.Add ("panel", panel);
    entry.Add ("balusterSet", balusterSet);
    entry.Add ("baluster", baluster);
    entry.Add ("innerPost", innerPost);
    return entry;
}

template <typename ComponentType>
GSSize GetRailingMemoCount (const ComponentType* components)
{
    return components == nullptr ? 0 : BMGetPtrSize (reinterpret_cast<GSPtr> (const_cast<ComponentType*> (components))) / sizeof (ComponentType);
}

// The components of a memo array owned by the segment itself or by one of the given patterns of
// the segment: the DevKit names the segment as the owner of a panel, and a pattern as the owner of
// an inner post and a baluster set, so both are accepted. Where Archicad gives the railing itself
// in the owner field, the component's parent in the hierarchy is asked instead.
template <typename ComponentType>
GS::Array<GS::ObjectState> GetRailingSegmentComponents (const ComponentType* components, const API_Guid& segmentGuid, const GS::HashSet<API_Guid>& segmentPatterns)
{
    GS::Array<GS::ObjectState> ids;
    const GSSize count = GetRailingMemoCount (components);
    for (GSSize i = 0; i < count; ++i) {
        const API_Guid owner = GetRailingComponentOwner (components[i].head, components[i].owner);
        if (owner == segmentGuid || segmentPatterns.Contains (owner)) {
            ids.Push (CreateElementIdObjectState (components[i].head.guid));
        }
    }
    return ids;
}

}

GS::ObjectState GetRailingSegmentPatternsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& railings = response.AddList<GS::ObjectState> ("railings");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            railings (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head header = {};
        header.guid = GetGuidFromObjectState (*elementId);
        if (ACAPI_Element_GetHeader (&header) != NoError) {
            railings (CreateErrorResponse (APIERR_BADID, "The element does not exist."));
            continue;
        }
        if (GetElemTypeId (header) != API_RailingID) {
            railings (CreateErrorResponse (APIERR_BADID, "The element is not a railing."));
            continue;
        }

        API_ElementMemo memo = {};
        const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
        const GSErrCode err = ACAPI_Element_GetMemo (header.guid, &memo, APIMemoMask_RailingSegment | APIMemoMask_RailingPattern |
                                                     APIMemoMask_RailingPanel | APIMemoMask_RailingBalusterSet | APIMemoMask_RailingInnerPost);
        if (err != NoError) {
            railings (CreateErrorResponse (err, "Failed to read the segments of the railing."));
            continue;
        }

        GS::ObjectState railing;
        const auto& segments = railing.AddList<GS::ObjectState> ("segments");
        const GSSize nSegments = GetRailingMemoCount (memo.railingSegments);
        const GS::Array<RailingPatternOfSegment> railingPatterns = GetRailingPatternsOfMemo (memo);
        for (GSSize i = 0; i < nSegments; ++i) {
            const API_RailingSegmentType& segment = memo.railingSegments[i];

            GS::HashSet<API_Guid> segmentPatterns;
            GS::Array<GS::ObjectState> patterns;
            for (const RailingPatternOfSegment& pattern : railingPatterns) {
                if (pattern.segment == segment.head.guid) {
                    segmentPatterns.Add (pattern.pattern);
                    patterns.Push (CreateElementIdObjectState (pattern.pattern));
                }
            }

            GS::ObjectState instances;
            instances.Add ("patterns", patterns);
            instances.Add ("panels", GetRailingSegmentComponents (memo.railingPanels, segment.head.guid, segmentPatterns));
            instances.Add ("balusterSets", GetRailingSegmentComponents (memo.railingBalusterSets, segment.head.guid, segmentPatterns));
            instances.Add ("innerPosts", GetRailingSegmentComponents (memo.railingInnerPosts, segment.head.guid, segmentPatterns));

            GS::ObjectState segmentDetails;
            segmentDetails.Add ("segmentIndex", static_cast<Int32> (i));
            segmentDetails.Add ("segmentId", CreateGuidObjectState (segment.head.guid));
            segmentDetails.Add ("entry", CreateRailingPatternEntryObjectState (segment.defPattern));
            segmentDetails.Add ("instances", instances);
            segments (segmentDetails);
        }
        railings (railing);
    }

    return response;
}

EditHierarchicalElementCommand::EditHierarchicalElementCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String EditHierarchicalElementCommand::GetName () const
{
    return "EditHierarchicalElement";
}

GS::Optional<GS::UniString> EditHierarchicalElementCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementId": {
                "$ref": "#/ElementId",
                "description": "The hierarchical element (Curtain Wall, Stair, Railing, Beam or Column) to open in hierarchical editing mode."
            }
        },
        "additionalProperties": false,
        "required": [
            "elementId"
        ]
    })";
}

GS::Optional<GS::UniString> EditHierarchicalElementCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState EditHierarchicalElementCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#if defined (ServerMainVers_2700)
    const GS::ObjectState* elementId = parameters.Get ("elementId");
    if (elementId == nullptr) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing");
    }

    const API_Guid elemGuid = GetGuidFromObjectState (*elementId);
    if (elemGuid == APINULLGuid) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "elementId is corrupt or missing");
    }

    // A complete operation: it must not run inside ACAPI_CallUndoableCommand, so it is called directly.
    const GSErrCode err = ACAPI_HierarchicalEditing_EditHierarchicalElem (&elemGuid);
    if (err == APIERR_REFUSEDCMD) {
        return CreateFailedExecutionResult (err, "Archicad refused to enter the hierarchical editing mode; it may already be in an editing mode. Leave that mode in Archicad first.");
    }
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to open the element in hierarchical editing mode; it must be a Curtain Wall, Stair, Railing, Beam or Column.");
    }

    return CreateSuccessfulExecutionResult ();
#else
    UNUSED_PARAMETER (parameters);
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "EditHierarchicalElement requires Archicad 27 or later.");
#endif
}

FinishHierarchicalEditingCommand::FinishHierarchicalEditingCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String FinishHierarchicalEditingCommand::GetName () const
{
    return "FinishHierarchicalEditing";
}

GS::Optional<GS::UniString> FinishHierarchicalEditingCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "accept": {
                "type": "boolean",
                "description": "True to accept the changes made in the hierarchical editing mode (OK), false to discard them (Cancel)."
            }
        },
        "additionalProperties": false,
        "required": [
            "accept"
        ]
    })";
}

GS::Optional<GS::UniString> FinishHierarchicalEditingCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState FinishHierarchicalEditingCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#if defined (ServerMainVers_2700)
    // Required, never defaulted: the changes are only discarded when the caller asks for it.
    bool accept = false;
    if (!parameters.Get ("accept", accept)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "Missing parameter: accept.");
    }

    // Complete operations: they must not run inside ACAPI_CallUndoableCommand, so they are called directly.
    const GSErrCode err = accept
        ? ACAPI_HierarchicalEditing_OkHierarchicalElem ()
        : ACAPI_HierarchicalEditing_CancelHierarchicalElem ();
    if (err == APIERR_REFUSEDCMD) {
        return CreateFailedExecutionResult (err, "Archicad is not in a hierarchical editing mode that can be finished.");
    }
    if (err != NoError) {
        return CreateFailedExecutionResult (err, accept ? "Failed to accept the hierarchical editing." : "Failed to cancel the hierarchical editing.");
    }

    return CreateSuccessfulExecutionResult ();
#else
    UNUSED_PARAMETER (parameters);
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "FinishHierarchicalEditing requires Archicad 27 or later.");
#endif
}

GetHierarchicalElementOwnersCommand::GetHierarchicalElementOwnersCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetHierarchicalElementOwnersCommand::GetName () const
{
    return "GetHierarchicalElementOwners";
}

GS::Optional<GS::UniString> GetHierarchicalElementOwnersCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements whose owners are looked up, e.g. Curtain Wall frames or panels, Stair treads or Railing posts."
            },
            "ownerMode": {
                "$ref": "#/HierarchicalOwnerMode",
                "description": "root by default."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetHierarchicalElementOwnersCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "owners": {
                "type": "array",
                "description": "The owner of each element, aligned with the input.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/HierarchicalElementOwner"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "owners"
        ]
    })";
}

static GS::Optional<GS::UniString> GetHierarchicalElemTypeName (API_HierarchicalElemType hierarchicalElemType)
{
    switch (hierarchicalElemType) {
        case API_MainElemInMultipleElem:    return GS::UniString ("MainElement");
        case API_ChildElemInMultipleElem:   return GS::UniString ("ChildElement");
        case API_SingleElem:                return GS::UniString ("SingleElement");
        default:                            return {};
    }
}

GS::ObjectState GetHierarchicalElementOwnersCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    API_HierarchicalOwnerType ownerType = API_RootHierarchicalOwner;
    GS::UniString ownerModeStr;
    if (parameters.Get ("ownerMode", ownerModeStr)) {
        if (ownerModeStr == "parent") {
            ownerType = API_ParentHierarchicalOwner;
        } else if (ownerModeStr != "root") {
            return CreateErrorResponse (APIERR_BADPARS,
                GS::UniString::Printf ("Invalid ownerMode '%T'.", ownerModeStr.ToPrintf ()));
        }
    }

    GS::ObjectState response;
    const auto& owners = response.AddList<GS::ObjectState> ("owners");

    for (const GS::ObjectState& elementOS : elements) {
        const GS::ObjectState* elementId = elementOS.Get ("elementId");
        if (elementId == nullptr) {
            owners (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        const API_Guid elemGuid = GetGuidFromObjectState (*elementId);

        API_HierarchicalElemType hierarchicalElemType = API_UnknownElemType;
        API_Guid ownerGuid = APINULLGuid;
        const GSErrCode err = ACAPI_HierarchicalEditing_GetHierarchicalElementOwner (&elemGuid, &ownerType, &hierarchicalElemType, &ownerGuid);
        if (err != NoError) {
            owners (CreateErrorResponse (err, "Failed to get the owner of the element"));
            continue;
        }

        const GS::Optional<GS::UniString> hierarchicalElemTypeName = GetHierarchicalElemTypeName (hierarchicalElemType);
        if (!hierarchicalElemTypeName.HasValue () || ownerGuid == APINULLGuid) {
            owners (CreateErrorResponse (APIERR_BADID, "Failed to get the owner of the element"));
            continue;
        }

        GS::ObjectState ownerOS;
        ownerOS.Add ("ownerElementId", CreateGuidObjectState (ownerGuid));
        ownerOS.Add ("hierarchicalElementType", *hierarchicalElemTypeName);
        owners (ownerOS);
    }

    return response;
}

template<typename APIElemType>
static void AddSubelementGuids (APIElemType* subelemArray, GS::Array<API_Guid>& guids, GS::HashSet<API_Guid>& listed)
{
    if (subelemArray == nullptr) {
        return;
    }
    const GSSize count = BMGetPtrSize (reinterpret_cast<GSPtr>(subelemArray)) / sizeof (APIElemType);
    for (GSIndex i = 0; i < count; ++i) {
        if (listed.Add (subelemArray[i].head.guid)) {
            guids.Push (subelemArray[i].head.guid);
        }
    }
}

// ACAPI_Grouping_GetConnectedElements returns nothing for the frames, panels, ... of a
// Curtain Wall and the posts, rails, ... of a Railing (#3471), so the subelements of a
// hierarchical owner are also read from its memo, as GetSubelementsOfHierarchicalElements does.
static void AddSubelementsOfTypeFromMemo (const API_Guid& ownerGuid, API_ElemTypeID subelemType, GS::Array<API_Guid>& guids)
{
    UInt64 mask = 0;
    switch (subelemType) {
        case API_CurtainWallSegmentID:          mask = APIMemoMask_CWallSegments; break;
        case API_CurtainWallFrameID:            mask = APIMemoMask_CWallFrames; break;
        case API_CurtainWallPanelID:            mask = APIMemoMask_CWallPanels; break;
        case API_CurtainWallJunctionID:         mask = APIMemoMask_CWallJunctions; break;
        case API_CurtainWallAccessoryID:        mask = APIMemoMask_CWallAccessories; break;
        case API_RiserID:                       mask = APIMemoMask_StairRiser; break;
        case API_TreadID:                       mask = APIMemoMask_StairTread; break;
        case API_StairStructureID:              mask = APIMemoMask_StairStructure; break;
        case API_RailingNodeID:                 mask = APIMemoMask_RailingNode; break;
        case API_RailingSegmentID:              mask = APIMemoMask_RailingSegment; break;
        case API_RailingPostID:                 mask = APIMemoMask_RailingPost; break;
        case API_RailingInnerPostID:            mask = APIMemoMask_RailingInnerPost; break;
        case API_RailingRailID:                 mask = APIMemoMask_RailingRail; break;
        case API_RailingHandrailID:             mask = APIMemoMask_RailingHandrail; break;
        case API_RailingToprailID:              mask = APIMemoMask_RailingToprail; break;
        case API_RailingPanelID:                mask = APIMemoMask_RailingPanel; break;
        case API_RailingBalusterID:             mask = APIMemoMask_RailingBaluster; break;
        case API_RailingPatternID:              mask = APIMemoMask_RailingPattern; break;
        case API_RailingBalusterSetID:          mask = APIMemoMask_RailingBalusterSet; break;
        case API_RailingRailEndID:              mask = APIMemoMask_RailingRailEnd; break;
        case API_RailingHandrailEndID:          mask = APIMemoMask_RailingHandrailEnd; break;
        case API_RailingToprailEndID:           mask = APIMemoMask_RailingToprailEnd; break;
        case API_RailingRailConnectionID:       mask = APIMemoMask_RailingRailConnection; break;
        case API_RailingHandrailConnectionID:   mask = APIMemoMask_RailingHandrailConnection; break;
        case API_RailingToprailConnectionID:    mask = APIMemoMask_RailingToprailConnection; break;
        case API_BeamSegmentID:                 mask = APIMemoMask_BeamSegment; break;
        case API_ColumnSegmentID:               mask = APIMemoMask_ColumnSegment; break;
        default:                                return;
    }

    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (ownerGuid, &memo, mask) != NoError) {
        return;
    }

    GS::HashSet<API_Guid> listed;
    for (const API_Guid& guid : guids) {
        listed.Add (guid);
    }

    switch (subelemType) {
        case API_CurtainWallSegmentID:          AddSubelementGuids (memo.cWallSegments, guids, listed); break;
        case API_CurtainWallFrameID:            AddSubelementGuids (memo.cWallFrames, guids, listed); break;
        case API_CurtainWallPanelID:            AddSubelementGuids (memo.cWallPanels, guids, listed); break;
        case API_CurtainWallJunctionID:         AddSubelementGuids (memo.cWallJunctions, guids, listed); break;
        case API_CurtainWallAccessoryID:        AddSubelementGuids (memo.cWallAccessories, guids, listed); break;
        case API_RiserID:                       AddSubelementGuids (memo.stairRisers, guids, listed); break;
        case API_TreadID:                       AddSubelementGuids (memo.stairTreads, guids, listed); break;
        case API_StairStructureID:              AddSubelementGuids (memo.stairStructures, guids, listed); break;
        case API_RailingNodeID:                 AddSubelementGuids (memo.railingNodes, guids, listed); break;
        case API_RailingSegmentID:              AddSubelementGuids (memo.railingSegments, guids, listed); break;
        case API_RailingPostID:                 AddSubelementGuids (memo.railingPosts, guids, listed); break;
        case API_RailingInnerPostID:            AddSubelementGuids (memo.railingInnerPosts, guids, listed); break;
        case API_RailingRailID:                 AddSubelementGuids (memo.railingRails, guids, listed); break;
        case API_RailingHandrailID:             AddSubelementGuids (memo.railingHandrails, guids, listed); break;
        case API_RailingToprailID:              AddSubelementGuids (memo.railingToprails, guids, listed); break;
        case API_RailingPanelID:                AddSubelementGuids (memo.railingPanels, guids, listed); break;
        case API_RailingBalusterID:             AddSubelementGuids (memo.railingBalusters, guids, listed); break;
        case API_RailingPatternID:              AddSubelementGuids (memo.railingPatterns, guids, listed); break;
        case API_RailingBalusterSetID:          AddSubelementGuids (memo.railingBalusterSets, guids, listed); break;
        case API_RailingRailEndID:              AddSubelementGuids (memo.railingRailEnds, guids, listed); break;
        case API_RailingHandrailEndID:          AddSubelementGuids (memo.railingHandrailEnds, guids, listed); break;
        case API_RailingToprailEndID:           AddSubelementGuids (memo.railingToprailEnds, guids, listed); break;
        case API_RailingRailConnectionID:       AddSubelementGuids (memo.railingRailConnections, guids, listed); break;
        case API_RailingHandrailConnectionID:   AddSubelementGuids (memo.railingHandrailConnections, guids, listed); break;
        case API_RailingToprailConnectionID:    AddSubelementGuids (memo.railingToprailConnections, guids, listed); break;
        case API_BeamSegmentID:                 AddSubelementGuids (memo.beamSegments, guids, listed); break;
        case API_ColumnSegmentID:               AddSubelementGuids (memo.columnSegments, guids, listed); break;
        default:                                break;
    }
}

GetConnectedElementsCommand::GetConnectedElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetConnectedElementsCommand::GetName () const
{
    return "GetConnectedElements";
}

GS::Optional<GS::UniString> GetConnectedElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The owner (host) elements whose connected elements are collected, e.g. Walls, Curtain Walls, Stairs or Railings."
            },
            "connectedElementType": {
                "$ref": "#/ElementType",
                "description": "The type of the connected elements to collect, e.g. Window or Door for a Wall owner, or a subelement type of a Curtain Wall, Stair or Railing owner."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements",
            "connectedElementType"
        ]
    })";
}

GS::Optional<GS::UniString> GetConnectedElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ConnectedElementsOrError"
    })";
}

GS::ObjectState GetConnectedElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    API_ElemTypeID elemType = API_ZombieElemID;
    GS::UniString elementTypeStr;
    if (parameters.Get ("connectedElementType", elementTypeStr)) {
        elemType = GetElementTypeFromNonLocalizedName (elementTypeStr);
        if (elemType == API_ZombieElemID) {
            return CreateErrorResponse (APIERR_BADPARS,
                GS::UniString::Printf ("Invalid connectedElementType '%T'.", elementTypeStr.ToPrintf ()));
        }
    }

    GS::ObjectState response;
    const auto& connectedElementsOfInputElements = response.AddList<GS::ObjectState> ("connectedElements");

    for (const GS::ObjectState& ownerElementOS : elements) {
        const GS::ObjectState* elementId = ownerElementOS.Get ("elementId");
        if (elementId == nullptr) {
            connectedElementsOfInputElements (CreateErrorResponse (APIERR_BADPARS, "elementId of owner element is missing"));
            continue;
        }

        const API_Guid ownerElemGuid = GetGuidFromObjectState (*elementId);

        API_Elem_Head ownerHead = {};
        ownerHead.guid = ownerElemGuid;
        const GSErrCode headerErr = ACAPI_Element_GetHeader (&ownerHead);
        if (headerErr != NoError) {
            connectedElementsOfInputElements (CreateErrorResponse (headerErr, "Owner element not found."));
            continue;
        }

        GS::ObjectState elementsOS;
        const auto& elements = elementsOS.AddList<GS::ObjectState> ("elements");
        GS::Array<API_Guid> connectedElements;
        if (ACAPI_Grouping_GetConnectedElements (ownerElemGuid, elemType, &connectedElements) != NoError) {
            connectedElements.Clear ();
        }
        switch (GetElemTypeId (ownerHead)) {
            case API_CurtainWallID:
            case API_StairID:
            case API_RailingID:
            case API_BeamID:
            case API_ColumnID:
                AddSubelementsOfTypeFromMemo (ownerElemGuid, elemType, connectedElements);
                break;
            default:
                break;
        }
        for (const API_Guid& elem : connectedElements) {
            elements (CreateElementIdObjectState (elem));
        }

        connectedElementsOfInputElements (elementsOS);
    }

    return response;
}

GetRelationsOfElementsCommand::GetRelationsOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetRelationsOfElementsCommand::GetName () const
{
    return "GetRelationsOfElements";
}

GS::Optional<GS::UniString> GetRelationsOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            },
            "otherElementType": {
                "$ref": "#/ElementType",
                "description": "Optional filter: only relations to elements of this type are returned."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetRelationsOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "relations": {
                "type": "array",
                "description": "Type-specific relations of each element, aligned with the input.",
                "items": {
                    "$ref": "#/ElementRelationsOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "relations"
        ]
    })";
}

#ifdef ServerMainVers_2600

static GS::ObjectState ConvertConnectionGuidItem (const API_ConnectionGuidItem& item)
{
    GS::ObjectState itemOS;
    itemOS.Add ("elementId", CreateGuidObjectState (item.guid));
    itemOS.Add ("connectedWithBeginPoint", item.conWithBeg);
    return itemOS;
}

static void AddConnectionList (GS::ObjectState& os, const char* fieldName, const API_ConnectionGuidItem* const* itemsHandle, Int32 itemCount)
{
    const auto& list = os.AddList<GS::ObjectState> (fieldName);
    if (itemsHandle == nullptr || *itemsHandle == nullptr) {
        return;
    }
    for (Int32 i = 0; i < itemCount; ++i) {
        list (ConvertConnectionGuidItem ((*itemsHandle)[i]));
    }
}

static void AddConnectionList (GS::ObjectState& os, const char* fieldName, const GS::Array<API_ConnectionGuidItem>* items)
{
    const auto& list = os.AddList<GS::ObjectState> (fieldName);
    if (items == nullptr) {
        return;
    }
    for (const API_ConnectionGuidItem& item : *items) {
        list (ConvertConnectionGuidItem (item));
    }
}

static GS::ObjectState ConvertZoneBoundaryPart (const API_WallPart& part, bool addRoomEdgeIndex)
{
    GS::ObjectState partOS;
    partOS.Add ("elementId", CreateGuidObjectState (part.guid));
    if (addRoomEdgeIndex) {
        partOS.Add ("roomEdgeIndex", part.roomEdge);
    }
    partOS.Add ("begDistance", part.tBeg);
    partOS.Add ("endDistance", part.tEnd);
    return partOS;
}

static GS::ObjectState GetWallRelations (const API_Guid& guid, const API_ElemType& otherType)
{
    API_WallRelation relation = {};
    const GSErrCode err = ACAPI_Element_GetRelations (guid, otherType, &relation);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the relations of the element.");
    }

    GS::ObjectState connections;
    AddConnectionList (connections, "connectedToBeginPoint", relation.conBeg, relation.nConBeg);
    AddConnectionList (connections, "connectedToEndPoint", relation.conEnd, relation.nConEnd);
    AddConnectionList (connections, "connectedWithReferenceLineToEndPoints", relation.conRef, relation.nConRef);
    AddConnectionList (connections, "connectedToReferenceLine", relation.con, relation.nCon);
    AddConnectionList (connections, "crossingReferenceLine", relation.conX, relation.nConX);
    ACAPI_DisposeWallRelationHdls (&relation);

    return GS::ObjectState ("wallConnections", connections);
}

static GS::ObjectState GetBeamRelations (const API_Guid& guid, const API_ElemType& otherType)
{
    API_BeamRelation relation = {};
    const GSErrCode err = ACAPI_Element_GetRelations (guid, otherType, &relation);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the relations of the element.");
    }

    GS::ObjectState connections;
    AddConnectionList (connections, "connectedToBeginPoint", relation.conBeg);
    AddConnectionList (connections, "connectedToEndPoint", relation.conEnd);
    AddConnectionList (connections, "connectedWithReferenceLineToEndPoints", relation.conRef);
    AddConnectionList (connections, "connectedToReferenceLine", relation.con);
    AddConnectionList (connections, "crossingReferenceLine", relation.conX);
    ACAPI_DisposeBeamRelationHdls (&relation);

    return GS::ObjectState ("beamConnections", connections);
}

static GS::ObjectState GetBeamSegmentRelations (const API_Guid& guid, const API_ElemType& otherType)
{
    API_BeamSegmentRelation relation = {};
    const GSErrCode err = ACAPI_Element_GetRelations (guid, otherType, &relation);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the relations of the element.");
    }

    GS::ObjectState connections;
    AddConnectionList (connections, "connectedToBeginPoint", relation.conBeg);
    AddConnectionList (connections, "connectedToEndPoint", relation.conEnd);
    AddConnectionList (connections, "connectedWithReferenceLineToEndPoints", relation.conRef);
    AddConnectionList (connections, "connectedToReferenceLine", relation.con);
    AddConnectionList (connections, "crossingReferenceLine", relation.conX);
    ACAPI_DisposeBeamSegmentRelationHdls (&relation);

    return GS::ObjectState ("beamSegmentConnections", connections);
}

static GS::ObjectState GetZoneRelations (const API_Guid& guid, const API_ElemType& otherType)
{
    API_RoomRelation relation = {};
    const GSErrCode err = ACAPI_Element_GetRelations (guid, otherType, &relation);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the relations of the element.");
    }

    GS::ObjectState zoneRelations;
    const auto& elementsGroupedByType = zoneRelations.AddList<GS::ObjectState> ("elementsGroupedByType");
    relation.elementsGroupedByType.Enumerate ([&] (const API_ElemType& elemType, const GS::Array<API_Guid>& elemGuids) {
        GS::ObjectState elementsOfTypeOS;
        elementsOfTypeOS.Add ("elementType", GetElementTypeNonLocalizedName (elemType.typeID));
        const auto& elementsOS = elementsOfTypeOS.AddList<GS::ObjectState> ("elements");
        for (const API_Guid& elemGuid : elemGuids) {
            elementsOS (CreateElementIdObjectState (elemGuid));
        }
        elementsGroupedByType (elementsOfTypeOS);
    });

    const auto& wallParts = zoneRelations.AddList<GS::ObjectState> ("wallParts");
    for (const API_WallPart& part : relation.wallPart) {
        wallParts (ConvertZoneBoundaryPart (part, true));
    }

    const auto& beamParts = zoneRelations.AddList<GS::ObjectState> ("beamParts");
    for (const API_BeamPart& part : relation.beamPart) {
        GS::ObjectState partOS;
        partOS.Add ("elementId", CreateGuidObjectState (part.guid));
        partOS.Add ("begDistance", part.tBeg);
        partOS.Add ("endDistance", part.tEnd);
        beamParts (partOS);
    }

    const auto& curtainWallSegmentParts = zoneRelations.AddList<GS::ObjectState> ("curtainWallSegmentParts");
    for (const API_CWSegmentPart& part : relation.cwSegmentPart) {
        curtainWallSegmentParts (ConvertZoneBoundaryPart (part, true));
    }

    ACAPI_DisposeRoomRelationHdls (&relation);

    return GS::ObjectState ("zoneRelations", zoneRelations);
}

static GS::ObjectState GetOpeningRelations (const API_Guid& guid, const API_ElemType& otherType)
{
    API_CWPanelRelation relation = {};
    const GSErrCode err = ACAPI_Element_GetRelations (guid, otherType, &relation);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the relations of the element.");
    }

    GS::ObjectState openingRelations;
    if (relation.fromRoom != APINULLGuid) {
        openingRelations.Add ("fromRoom", CreateGuidObjectState (relation.fromRoom));
    }
    if (relation.toRoom != APINULLGuid) {
        openingRelations.Add ("toRoom", CreateGuidObjectState (relation.toRoom));
    }

    return GS::ObjectState ("openingRelations", openingRelations);
}

static GS::ObjectState GetRoofOrShellRelations (const API_Guid& guid, const API_ElemType& otherType)
{
    API_RoofRelation relation = {};
    // The rooms array is provided by the caller; if the API replaces the
    // pointer with its own allocation, that one is released below.
    GS::Array<API_Guid> roomGuids;
    relation.rooms = &roomGuids;
    const GSErrCode err = ACAPI_Element_GetRelations (guid, otherType, &relation);
    if (err != NoError) {
        if (relation.rooms != nullptr && relation.rooms != &roomGuids) {
            delete relation.rooms;
        }
        return CreateErrorResponse (err, "Failed to get the relations of the element.");
    }

    GS::ObjectState roofOrShellRelations;
    const auto& connectedRooms = roofOrShellRelations.AddList<GS::ObjectState> ("connectedRooms");
    if (relation.rooms != nullptr) {
        for (const API_Guid& roomGuid : *relation.rooms) {
            connectedRooms (CreateElementIdObjectState (roomGuid));
        }
    }
    if (relation.rooms != nullptr && relation.rooms != &roomGuids) {
        delete relation.rooms;
    }

    return GS::ObjectState ("roofOrShellRelations", roofOrShellRelations);
}

#endif

GS::ObjectState GetRelationsOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2600
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    API_ElemType otherType = API_ZombieElemID;
    GS::UniString otherTypeStr;
    if (parameters.Get ("otherElementType", otherTypeStr)) {
        otherType = GetElementTypeFromNonLocalizedName (otherTypeStr);
        if (otherType == API_ZombieElemID) {
            return CreateErrorResponse (APIERR_BADPARS,
                GS::UniString::Printf ("Invalid otherElementType '%T'.", otherTypeStr.ToPrintf ()));
        }
    }

    GS::ObjectState response;
    const auto& relations = response.AddList<GS::ObjectState> ("relations");

    for (const GS::ObjectState& elementOS : elements) {
        const GS::ObjectState* elementId = elementOS.Get ("elementId");
        if (elementId == nullptr) {
            relations (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        if (ACAPI_Element_GetHeader (&elemHead) != NoError) {
            relations (CreateErrorResponse (APIERR_BADID, "Failed to find the element."));
            continue;
        }

        switch (elemHead.type.typeID) {
            case API_WallID:
                relations (GetWallRelations (elemHead.guid, otherType));
                break;
            case API_BeamID:
                relations (GetBeamRelations (elemHead.guid, otherType));
                break;
            case API_BeamSegmentID:
                relations (GetBeamSegmentRelations (elemHead.guid, otherType));
                break;
            case API_ZoneID:
                relations (GetZoneRelations (elemHead.guid, otherType));
                break;
            case API_CurtainWallPanelID:
            case API_SkylightID:
            case API_WindowID:
            case API_DoorID:
                relations (GetOpeningRelations (elemHead.guid, otherType));
                break;
            case API_RoofID:
            case API_ShellID:
                relations (GetRoofOrShellRelations (elemHead.guid, otherType));
                break;
            default:
                relations (CreateErrorResponse (APIERR_BADPARS,
                    GS::UniString::Printf ("Element type '%T' is not supported. Supported types: Wall, Beam, BeamSegment, Zone, CurtainWallPanel, Skylight, Window, Door, Roof, Shell.",
                        GetElementTypeNonLocalizedName (elemHead.type.typeID).ToPrintf ())));
                break;
        }
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "GetRelationsOfElements requires Archicad 26 or newer.");
#endif
}

// ---------------------------------------------------------------------------
// Element links (LinkElements, UnlinkElements, GetLinksOfElements)
// ---------------------------------------------------------------------------

// Reads the two ends of a link item and checks that both elements exist.
// Returns false with a FailedExecutionResult in failedResult otherwise.
static bool GetElementLinkEnds (const GS::ObjectState& linkOS, API_Guid& fromGuid, API_Guid& toGuid, GS::ObjectState& failedResult)
{
    GS::ObjectState fromIdOS, toIdOS;
    if (!linkOS.Get ("fromElementId", fromIdOS) || !linkOS.Get ("toElementId", toIdOS)) {
        failedResult = CreateFailedExecutionResult (APIERR_BADPARS, "fromElementId or toElementId is missing.");
        return false;
    }

    fromGuid = GetGuidFromObjectState (fromIdOS);
    toGuid = GetGuidFromObjectState (toIdOS);

    API_Elem_Head fromHead = {};
    fromHead.guid = fromGuid;
    if (ACAPI_Element_GetHeader (&fromHead) != NoError) {
        failedResult = CreateFailedExecutionResult (APIERR_BADID, "Failed to find the element given as fromElementId.");
        return false;
    }

    API_Elem_Head toHead = {};
    toHead.guid = toGuid;
    if (ACAPI_Element_GetHeader (&toHead) != NoError) {
        failedResult = CreateFailedExecutionResult (APIERR_BADID, "Failed to find the element given as toElementId.");
        return false;
    }

    return true;
}

LinkElementsCommand::LinkElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String LinkElementsCommand::GetName () const
{
    return "LinkElements";
}

GS::Optional<GS::UniString> LinkElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "links": {
                "type": "array",
                "description": "The links to create, each from one element to another.",
                "items": {
                    "$ref": "#/ElementLinkData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "links"
        ]
    })";
}

GS::Optional<GS::UniString> LinkElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults",
                "description": "One result per link, aligned with the input."
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState LinkElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> links;
    parameters.Get ("links", links);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand ("LinkElements", [&] () -> GSErrCode {
        for (const GS::ObjectState& linkOS : links) {
            API_Guid fromGuid = APINULLGuid;
            API_Guid toGuid = APINULLGuid;
            GS::ObjectState failedResult;
            if (!GetElementLinkEnds (linkOS, fromGuid, toGuid, failedResult)) {
                executionResults (failedResult);
                continue;
            }

            Int32 flags = 0;
            linkOS.Get ("flags", flags);

            const GSErrCode err = ACAPI_ElementLink_Link (fromGuid, toGuid, static_cast<GSFlags> (flags));
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to link the elements."));
            } else {
                executionResults (CreateSuccessfulExecutionResult ());
            }
        }
        return NoError;
    });

    return response;
}

UnlinkElementsCommand::UnlinkElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String UnlinkElementsCommand::GetName () const
{
    return "UnlinkElements";
}

GS::Optional<GS::UniString> UnlinkElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "links": {
                "type": "array",
                "description": "The links to remove, each from one element to another.",
                "items": {
                    "$ref": "#/ElementLinkReference"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "links"
        ]
    })";
}

GS::Optional<GS::UniString> UnlinkElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults",
                "description": "One result per link, aligned with the input."
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState UnlinkElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> links;
    parameters.Get ("links", links);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand ("UnlinkElements", [&] () -> GSErrCode {
        for (const GS::ObjectState& linkOS : links) {
            API_Guid fromGuid = APINULLGuid;
            API_Guid toGuid = APINULLGuid;
            GS::ObjectState failedResult;
            if (!GetElementLinkEnds (linkOS, fromGuid, toGuid, failedResult)) {
                executionResults (failedResult);
                continue;
            }

            const GSErrCode err = ACAPI_ElementLink_Unlink (fromGuid, toGuid);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to unlink the elements."));
            } else {
                executionResults (CreateSuccessfulExecutionResult ());
            }
        }
        return NoError;
    });

    return response;
}

GetLinksOfElementsCommand::GetLinksOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetLinksOfElementsCommand::GetName () const
{
    return "GetLinksOfElements";
}

GS::Optional<GS::UniString> GetLinksOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements whose outgoing links are returned."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetLinksOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "linksOfElements": {
                "type": "array",
                "description": "The links starting from each element, aligned with the input.",
                "items": {
                    "$ref": "#/ElementLinksOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "linksOfElements"
        ]
    })";
}

GS::ObjectState GetLinksOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& linksOfElements = response.AddList<GS::ObjectState> ("linksOfElements");

    for (const GS::ObjectState& elementOS : elements) {
        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromElementsArrayItem (elementOS);
        if (ACAPI_Element_GetHeader (&elemHead) != NoError) {
            linksOfElements (CreateErrorResponse (APIERR_BADID, "Failed to find the element."));
            continue;
        }

        GS::Array<API_Guid> linkedGuids;
        const GSErrCode err = ACAPI_ElementLink_GetLinks (elemHead.guid, &linkedGuids);
        if (err != NoError) {
            linksOfElements (CreateErrorResponse (err, "Failed to get the links of the element."));
            continue;
        }

        GS::ObjectState elementLinksOS;
        const auto& linkList = elementLinksOS.AddList<GS::ObjectState> ("links");
        for (const API_Guid& linkedGuid : linkedGuids) {
            GSFlags flags = 0;
            ACAPI_ElementLink_GetLinkFlags (elemHead.guid, linkedGuid, &flags);

            GS::ObjectState linkOS;
            linkOS.Add ("elementId", CreateGuidObjectState (linkedGuid));
            linkOS.Add ("flags", static_cast<Int32> (flags));
            linkList (linkOS);
        }
        linksOfElements (elementLinksOS);
    }

    return response;
}

GetZoneBoundariesCommand::GetZoneBoundariesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetZoneBoundariesCommand::GetName () const
{
    return "GetZoneBoundaries";
}

GS::Optional<GS::UniString> GetZoneBoundariesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "zoneElementId": {
                "$ref": "#/ElementId",
                "description": "The identifier of a single Zone. Prefer the zones array: querying many Zones in one call is much faster than one call per Zone."
            },
            "zones": {
                "$ref": "#/Elements",
                "description": "A list of Zones. Only one of zoneElementId and zones can be given."
            }
        },
        "additionalProperties": false,
        "required": [
        ]
    })";
}

GS::Optional<GS::UniString> GetZoneBoundariesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "oneOf": [
            {
                "$ref": "#/ZoneBoundariesOrError"
            },
            {
                "$ref": "#/ZoneBoundariesOfZonesWrapper"
            }
        ]
    })";
}

#ifdef ServerMainVers_2800

static GS::ObjectState GetBoundariesOfZone (ACAPI::ZoneBoundaryQuery& query, const API_Guid& zoneGuid)
{
    const ACAPI::Result<std::vector<ACAPI::ZoneBoundary>> boundaries = query.GetZoneBoundaries (zoneGuid);

    if (boundaries.IsErr ()) {
        return CreateErrorResponse (boundaries.UnwrapErr ().kind, "Failed to get zone boundary");
    }

    GS::ObjectState zoneBoundariesOS;
    const auto& zoneBoundaries = zoneBoundariesOS.AddList<GS::ObjectState> ("zoneBoundaries");

    for (const ACAPI::ZoneBoundary& boundary : boundaries.Unwrap ()) {
        GS::ObjectState boundaryOS;
        boundaryOS.Add ("connectedElementId", CreateGuidObjectState (boundary.GetElemId ()));
        boundaryOS.Add ("isExternal", boundary.IsExternal ());
        boundaryOS.Add ("neighbouringZoneElementId", CreateGuidObjectState (boundary.GetNeighbouringZoneId ()));
        boundaryOS.Add ("area", boundary.GetArea ());

        const auto& polygonOutline = boundaryOS.AddList<GS::ObjectState> ("polygonOutline");
        const ModelerAPI::MeshBody& body = boundary.GetBody ();
        const ModelerAPI::Polygon& poly = boundary.GetPolygon ();
        {
            ModelerAPI::Edge edge;
            ModelerAPI::Vertex vertex;
            for (Int32 edgeIdx = 1; edgeIdx <= poly.GetEdgeCount (); ++edgeIdx) {

                const Int32 edgeIndex = poly.GetEdgeIndex (edgeIdx);

                if (edgeIndex == 0) {
                    body.GetVertex (edge.GetVertexIndex2 (), &vertex);
                    polygonOutline (Create3DCoordinateObjectState (*reinterpret_cast<API_Coord3D*> (&vertex)));
                    break;
                }
                
                body.GetEdge (edgeIndex, &edge);
                body.GetVertex (edge.GetVertexIndex1 (), &vertex);

                polygonOutline (Create3DCoordinateObjectState (*reinterpret_cast<API_Coord3D*> (&vertex)));

                if (edgeIdx == poly.GetEdgeCount ()) {
                    body.GetVertex (edge.GetVertexIndex2 (), &vertex);
                    polygonOutline (Create3DCoordinateObjectState (*reinterpret_cast<API_Coord3D*> (&vertex)));
                }
            }
        }

        zoneBoundaries (boundaryOS);
    }

    return zoneBoundariesOS;
}

#endif

GS::ObjectState GetZoneBoundariesCommand::Execute (
    const GS::ObjectState& parameters,
#ifdef ServerMainVers_2800
    GS::ProcessControl& processControl) const
#else
    GS::ProcessControl& /*processControl*/) const
#endif
{
    const GS::ObjectState* zoneElementId = parameters.Get ("zoneElementId");
    GS::Array<GS::ObjectState> zones;
    const bool zonesGiven = parameters.Get ("zones", zones);

    if (zoneElementId == nullptr && !zonesGiven) {
        return CreateErrorResponse (APIERR_BADPARS, "One of zoneElementId and zones is required");
    }

    if (zoneElementId != nullptr && zonesGiven) {
        return CreateErrorResponse (APIERR_BADPARS, "Only one of zoneElementId and zones can be given");
    }

#ifdef ServerMainVers_2800
    ACAPI::ZoneBoundaryQuery query = ACAPI::CreateZoneBoundaryQuery ();

    ACAPI::Result updateResult = query.Modify (
        [&] (ACAPI::ZoneBoundaryQuery::Modifier& modifier) -> GSErrCode {
            ACAPI::Result<void> result = modifier.Update (processControl);
            return result.IsOk () ? NoError : result.UnwrapErr ().kind;
        }
    );

    if (updateResult.IsErr ()) {
        return CreateErrorResponse (updateResult.UnwrapErr ().kind, "Failed to execute zone boundary query");
    }

    if (zoneElementId != nullptr) {
        return GetBoundariesOfZone (query, GetGuidFromObjectState (*zoneElementId));
    }

    GS::ObjectState response;
    const auto& zoneBoundariesOfZones = response.AddList<GS::ObjectState> ("zoneBoundariesOfZones");

    for (const GS::ObjectState& zone : zones) {
        const GS::ObjectState* elementId = zone.Get ("elementId");
        if (elementId == nullptr) {
            zoneBoundariesOfZones (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        zoneBoundariesOfZones (GetBoundariesOfZone (query, GetGuidFromObjectState (*elementId)));
    }

    return response;
#else
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command is only supported in ArchiCAD 28 or later.");
#endif
}

GetZoneReductionsCommand::GetZoneReductionsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetZoneReductionsCommand::GetName () const
{
    return "GetZoneReductions";
}

GS::Optional<GS::UniString> GetZoneReductionsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "A list of Zones."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetZoneReductionsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "reductionsOfZones": {
                "type": "array",
                "description": "The area reductions of each Zone, aligned with the input array of elements, or an error.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/ZoneReductions"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "reductionsOfZones"
        ]
    })";
}

// API_RoomReductionPolyType::type is a short holding an APIRoomReduction_* value.
static GS::UniString RoomReductionPolyTypeToString (short type)
{
    switch (type) {
        case APIRoomReduction_Rest:   return "Rest";
        case APIRoomReduction_Wall:   return "Wall";
        case APIRoomReduction_Column: return "Column";
        case APIRoomReduction_Hatch:  return "Hatch";
        case APIRoomReduction_Gable:  return "Gable";
        default:                      return "Unknown";
    }
}

// ACAPI_Element_RoomReductions (ACAPI_Database with APIDb_RoomReductionsID before Archicad 27,
// see MigrationHelper.hpp) hands every reduction polygon to a plain callback without a user
// data parameter, so the list under construction is reached through a thread local pointer, the
// same way the floor plan primitive collector above does it.
static thread_local GS::Array<GS::ObjectState>* tl_roomReductions = nullptr;

// Adds the coordinates startIndex..endIndex (1 based, inclusive) of a reduction polygon as
// polygonOutline and the arcs between them as polygonArcs (only when there is one), with the arc
// indices rebased to that subpolygon the same way GetPolygonsFromMemoCoords does.
static void AddRoomReductionSubPolygon (GS::ObjectState& os, const API_RoomReductionPolyType& roomReduction, Int32 startIndex, Int32 endIndex)
{
    const auto& coords = os.AddList<GS::ObjectState> ("polygonOutline");
    for (Int32 iCoord = startIndex; iCoord <= endIndex; ++iCoord) {
        coords (Create2DCoordinateObjectState ((*roomReduction.coords)[iCoord]));
    }

    GS::Array<GS::ObjectState> arcsOfSubPoly;
    const Int32 nArcs = roomReduction.arcs == nullptr ? 0 : roomReduction.nArcs;
    for (Int32 iArc = 0; iArc < nArcs; ++iArc) {
        API_PolyArc arc = (*roomReduction.arcs)[iArc];
        if (arc.begIndex < startIndex || arc.endIndex > endIndex) {
            continue;
        }
        arc.begIndex -= startIndex - 1;
        arc.endIndex -= startIndex - 1;
        arcsOfSubPoly.Push (CreatePolyArcObjectState (arc));
    }
    if (arcsOfSubPoly.IsEmpty ()) {
        return;
    }

    const auto& arcs = os.AddList<GS::ObjectState> ("polygonArcs");
    for (const GS::ObjectState& arcOS : arcsOfSubPoly) {
        arcs (arcOS);
    }
}

// The polygon of a reduction uses the memo polygon convention: coords[0] is unused, the
// coordinates of subpolygon k run from subPolys[k - 1] + 1 to subPolys[k] (both 1 based), the
// first subpolygon is the outline and the rest are holes, every subpolygon repeats its first
// coordinate as its last one, and the arcs index into the whole coordinate array.
static void CollectRoomReduction (const API_RoomReductionPolyType* roomReduction)
{
    if (roomReduction == nullptr) {
        return;
    }
    // The handles of the polygon are the callback's to dispose of (API_RoomReductionPolyType).
    const GS::OnExit polygonGuard ([roomReduction] () {
        API_Coord** coords = roomReduction->coords;
        Int32** subPolys = roomReduction->subPolys;
        API_PolyArc** arcs = roomReduction->arcs;
        BMKillHandle (reinterpret_cast<GSHandle*> (&coords));
        BMKillHandle (reinterpret_cast<GSHandle*> (&subPolys));
        BMKillHandle (reinterpret_cast<GSHandle*> (&arcs));
    });
    if (tl_roomReductions == nullptr) {
        return;
    }

    GS::ObjectState reductionOS;
    reductionOS.Add ("type", RoomReductionPolyTypeToString (roomReduction->type));
    reductionOS.Add ("percent", roomReduction->percent);
    reductionOS.Add ("area", roomReduction->area);

    const auto& holes = reductionOS.AddList<GS::ObjectState> ("holes");

    const Int32 nCoords = roomReduction->coords == nullptr ? 0 : roomReduction->nCoords;
    // Without subpolygon end indices the whole coordinate array is the outline.
    const Int32 nSubPolys = roomReduction->subPolys == nullptr ? 1 : roomReduction->nSubPolys;

    bool outlineAdded = false;
    Int32 startIndex = 1;
    for (Int32 iSubPoly = 1; iSubPoly <= nSubPolys && startIndex <= nCoords; ++iSubPoly) {
        // Clamp so a subpolygon count that disagrees with the coordinate count cannot read past the array.
        Int32 endIndex = roomReduction->subPolys == nullptr ? nCoords : (*roomReduction->subPolys)[iSubPoly];
        if (endIndex > nCoords) {
            endIndex = nCoords;
        }
        if (endIndex < startIndex) {
            break;
        }

        if (!outlineAdded) {
            AddRoomReductionSubPolygon (reductionOS, *roomReduction, startIndex, endIndex);
            outlineAdded = true;
        } else {
            GS::ObjectState holeOS;
            AddRoomReductionSubPolygon (holeOS, *roomReduction, startIndex, endIndex);
            holes (holeOS);
        }

        startIndex = endIndex + 1;
    }

    if (!outlineAdded) {
        reductionOS.AddList<GS::ObjectState> ("polygonOutline");
    }

    tl_roomReductions->Push (reductionOS);
}

static GS::ObjectState GetReductionsOfZone (const API_Guid& zoneGuid)
{
    API_Elem_Head elemHead = {};
    elemHead.guid = zoneGuid;
    GSErrCode err = ACAPI_Element_GetHeader (&elemHead);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to find element in Archicad");
    }

    if (GetElemTypeId (elemHead) != API_ZoneID) {
        return CreateErrorResponse (APIERR_BADELEMENTTYPE, "Element is not a Zone");
    }

    GS::Array<GS::ObjectState> reductions;
    tl_roomReductions = &reductions;
    const GS::OnExit guard ([] () { tl_roomReductions = nullptr; });

    err = ACAPI_Element_RoomReductions (&elemHead.guid, CollectRoomReduction);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the area reductions of the Zone");
    }

    GS::ObjectState reductionsOfZone;
    const auto& reductionsList = reductionsOfZone.AddList<GS::ObjectState> ("reductions");
    for (const GS::ObjectState& reduction : reductions) {
        reductionsList (reduction);
    }
    return reductionsOfZone;
}

GS::ObjectState GetZoneReductionsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& reductionsOfZones = response.AddList<GS::ObjectState> ("reductionsOfZones");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            reductionsOfZones (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        reductionsOfZones (GetReductionsOfZone (GetGuidFromObjectState (*elementId)));
    }

    return response;
}

UpdateZonesCommand::UpdateZonesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String UpdateZonesCommand::GetName () const
{
    return "UpdateZones";
}

GS::Optional<GS::UniString> UpdateZonesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "keepStampPosition": {
                "type": "boolean",
                "description": "Keep the position of the Zone Stamps. The default is true."
            },
            "undoTopTrim": {
                "type": "boolean",
                "description": "Undo the trimming of the top of the Zones. The default is false."
            },
            "undoBottomTrim": {
                "type": "boolean",
                "description": "Undo the trimming of the bottom of the Zones. The default is false."
            },
            "zones": {
                "$ref": "#/Elements",
                "description": "Optional list of the Zones to update, on any story. They are selected instead of the current selection and stay selected: Archicad updates the selected Zones right after the command has returned, not during it, and may leave them selected when it is done. So do not change the selection until then, and read the new geometry with a later command. Every Zone is checked first; if one cannot be updated (not a Zone, listed twice, hidden or locked layer, not editable), nothing is selected or updated. An empty list updates nothing. Without the list the current selection is updated, or every Zone when nothing is selected; as a call with the list may leave its Zones selected, give the Zones to update in zones (all of them from GetElementsByType) rather than rely on the selection being empty."
            }
        },
        "additionalProperties": false,
        "required": [
        ]
    })";
}

GS::Optional<GS::UniString> UpdateZonesCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

static GS::Optional<GS::ObjectState> GetFailedExecutionResultIfNotEditable (const API_Guid& elemGuid, const char* operation);

// APIInternal_UpdateRoomsID updates the Zones that are selected when Archicad gets to it, which is
// after the command has returned (measured on Archicad 29: about 0.3 s later, whether it is called
// inside an undoable command, outside one, or from the main event loop). With an empty selection it
// updates every Zone (#894). So the listed Zones are checked, made the selection and left selected;
// Archicad clears the selection after the update. Putting the previous selection back here would make
// the deferred update work on that selection instead (#900).
static GS::Optional<GS::ObjectState> SelectZonesToUpdate (const GS::Array<GS::ObjectState>& zones)
{
    GS::Array<API_Neig> neigs;
    GS::HashSet<API_Guid> listed;
    GS::UniString errors;
    for (const GS::ObjectState& zone : zones) {
        const GS::ObjectState* elementId = zone.Get ("elementId");
        if (elementId == nullptr) {
            errors += "An item has no elementId. ";
            continue;
        }
        const API_Guid guid = GetGuidFromObjectState (*elementId);
        const GS::UniString guidString = APIGuidToString (guid);
        API_Elem_Head head = {};
        head.guid = guid;
        if (ACAPI_Element_GetHeader (&head) != NoError) {
            errors += guidString + ": the element does not exist. ";
            continue;
        }
        if (GetElemTypeId (head) != API_ZoneID) {
            errors += guidString + ": the element is not a Zone. ";
            continue;
        }
        if (listed.Contains (guid)) {
            errors += guidString + ": the Zone is listed twice. ";
            continue;
        }
        listed.Add (guid);
        const GS::Optional<GS::ObjectState> notEditable = GetFailedExecutionResultIfNotEditable (guid, "updated");
        if (notEditable.HasValue ()) {
            GS::UniString message;
            const GS::ObjectState* error = notEditable->Get ("error");
            if (error != nullptr) {
                error->Get ("message", message);
            }
            errors += guidString + ": " + message + " ";
            continue;
        }
        neigs.Push (API_Neig (guid));
    }
    if (!errors.IsEmpty ()) {
        errors.Trim ();
        return CreateFailedExecutionResult (APIERR_BADPARS, "No Zone was selected or updated. " + errors);
    }

    GSErrCode err = ACAPI_Selection_DeselectAll ();
    if (err == NoError) {
        err = ACAPI_Selection_Select (neigs, true);
    }
    // The update works on whatever is selected, so it may only go ahead when the selection is exactly
    // the listed Zones.
    API_SelectionInfo selectionInfo = {};
    GS::Array<API_Neig> selected;
    if (err == NoError) {
        err = ACAPI_Selection_Get (&selectionInfo, &selected, false);
        BMKillHandle ((GSHandle*) &selectionInfo.marquee.coords);
    }
    bool exact = err == NoError && selected.GetSize () == neigs.GetSize ();
    for (UIndex i = 0; exact && i < selected.GetSize (); ++i) {
        exact = listed.Contains (selected[i].guid);
    }
    if (!exact) {
        ACAPI_Selection_DeselectAll ();
        return CreateFailedExecutionResult (err != NoError ? err : APIERR_GENERAL, "Failed to select exactly the listed Zones, so none was updated.");
    }
    return GS::NoValue;
}

GS::ObjectState UpdateZonesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    API_RoomUpdateParams roomUpdateParams;
    parameters.Get ("keepStampPosition", roomUpdateParams.keepStampPos);
    parameters.Get ("undoTopTrim", roomUpdateParams.undoTopTrim);
    parameters.Get ("undoBottomTrim", roomUpdateParams.undoBotTrim);

    GS::Array<GS::ObjectState> zones;
    if (parameters.Get ("zones", zones)) {
        if (zones.IsEmpty ()) {
            return CreateSuccessfulExecutionResult ();
        }
        const GS::Optional<GS::ObjectState> selectError = SelectZonesToUpdate (zones);
        if (selectError.HasValue ()) {
            return selectError.Get ();
        }
    }

    GSErrCode err = NoError;

    ACAPI_CallUndoableCommand ("UpdateZonesCommand", [&]() {
        err = ACAPI_Internal (APIInternal_UpdateRoomsID, &roomUpdateParams);

        return err;
    });

    return err == NoError
        ? CreateSuccessfulExecutionResult ()
        : CreateFailedExecutionResult (err, "Failed to update zones.");
}

SetZoneLabelingSettingsCommand::SetZoneLabelingSettingsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetZoneLabelingSettingsCommand::GetName () const
{
    return "SetZoneLabelingSettings";
}

GS::Optional<GS::UniString> SetZoneLabelingSettingsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "automaticLabeling": {
                "type": "boolean",
                "description": "Turns the automatic labeling of Zones (placing a Label on each new Zone) on or off."
            },
            "favoriteName": {
                "type": "string",
                "description": "The name of the Label Favorite that is placed on each new Zone by the automatic labeling."
            }
        },
        "additionalProperties": false,
        "minProperties": 1
    })";
}

GS::Optional<GS::UniString> SetZoneLabelingSettingsCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState SetZoneLabelingSettingsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    bool automaticLabeling = false;
    const bool hasAutomaticLabeling = parameters.Get ("automaticLabeling", automaticLabeling);
    GS::UniString favoriteName;
    const bool hasFavoriteName = parameters.Get ("favoriteName", favoriteName);
    if (!hasAutomaticLabeling && !hasFavoriteName) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "Neither automaticLabeling nor favoriteName is given.");
    }

#ifdef ServerMainVers_2800
    ACAPI::ZoneLabelingSettings settings = ACAPI::CreateZoneLabelingSettings ();

    GS::UniString errorMessage = "Failed to modify the zone labeling settings.";
    ACAPI::Result<void> modifyResult = settings.Modify (
        [&] (ACAPI::ZoneLabelingSettings::Modifier& modifier) -> ACAPI::Result<void> {
            if (hasFavoriteName) {
                ACAPI::Result<void> favoriteResult = modifier.SetSelectedFavorite (favoriteName);
                if (favoriteResult.IsErr ()) {
                    switch (favoriteResult.UnwrapErr ().kind) {
                        case APIERR_GENERAL:
                            errorMessage = "Failed to select the Favorite '" + favoriteName + "': there are no Favorites in the project.";
                            break;
                        case APIERR_BADNAME:
                            errorMessage = "Failed to select the Favorite '" + favoriteName + "': there is no Favorite with this name.";
                            break;
                        case APIERR_BADELEMENTTYPE:
                            errorMessage = "Failed to select the Favorite '" + favoriteName + "': it is not a Label Favorite.";
                            break;
                        default:
                            errorMessage = "Failed to select the Favorite '" + favoriteName + "'.";
                            break;
                    }
                    return favoriteResult;
                }
            }
            if (hasAutomaticLabeling) {
                modifier.SetAutomaticLabeling (automaticLabeling);
            }
            return ACAPI::Ok ();
        }
    );

    return modifyResult.IsOk ()
        ? CreateSuccessfulExecutionResult ()
        : CreateFailedExecutionResult (modifyResult.UnwrapErr ().kind, errorMessage);
#else
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "This command is only supported in Archicad 28 or later.");
#endif
}

GetZoneLabelingSettingsCommand::GetZoneLabelingSettingsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetZoneLabelingSettingsCommand::GetName () const
{
    return "GetZoneLabelingSettings";
}

GS::Optional<GS::UniString> GetZoneLabelingSettingsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "isAutomaticLabelingOn": {
                "type": "boolean",
                "description": "Whether the automatic labeling of Zones (placing a Label on each new Zone) is on."
            },
            "selectedFavoriteName": {
                "type": "string",
                "description": "The name of the Label Favorite that is placed on each new Zone. Missing when no Favorite is selected."
            }
        },
        "additionalProperties": false,
        "required": [
            "isAutomaticLabelingOn"
        ]
    })";
}

GS::ObjectState GetZoneLabelingSettingsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    ACAPI::ZoneLabelingSettings settings = ACAPI::CreateZoneLabelingSettings ();

    GS::ObjectState response;
    response.Add ("isAutomaticLabelingOn", settings.IsAutomaticLabelingOn ());

    ACAPI::Result<GS::UniString> favoriteName = settings.GetSelectedFavoriteName ();
    if (favoriteName.IsOk ()) {
        response.Add ("selectedFavoriteName", favoriteName.Unwrap ());
    }

    return response;
#else
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command is only supported in Archicad 28 or later.");
#endif
}

GetCollisionsCommand::GetCollisionsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetCollisionsCommand::GetName () const
{
    return "GetCollisions";
}

GS::Optional<GS::UniString> GetCollisionsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementsGroup1": {
                "$ref": "#/Elements"
            },
            "elementsGroup2": {
                "$ref": "#/Elements"
            },
            "settings": {
                "$ref": "#/CollisionCheckSettings"
            }
        },
        "additionalProperties": false,
        "required": [
            "elementsGroup1",
            "elementsGroup2"
        ]
    })";
}

GS::Optional<GS::UniString> GetCollisionsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "collisions": {
                "type": "array",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId1": {
                            "$ref": "#/ElementId"
                        },
                        "elementId2": {
                            "$ref": "#/ElementId"
                        },
                        "hasBodyCollision": {
                            "type": "boolean",
                            "description": "True when the bodies of the two elements collide."
                        },
                        "hasClearenceCollision": {
                            "type": "boolean",
                            "description": "True when Archicad reports a clearance collision: one element is in the free space required around the other. The name is spelled as in the Archicad API."
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "elementId1",
                        "elementId2",
                        "hasBodyCollision",
                        "hasClearenceCollision"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "collisions"
        ]
    })";
}

static API_Guid ShowByRenovationFilter (const GS::Array<API_Guid>& guids, const API_Guid& ownFilter);

// ACAPI_Element_GetCollisions answers from the model as the current window shows it. With a Layout
// current it leaves out wall joins (two joined walls collide), and under a renovation filter that
// hides one of the elements it leaves out that element's joins; so does one that shows both an
// Existing and a New wall ("05 New Construction" of the INT template), so showing them is not
// enough (Archicad 29 and 30). So the command computes in the database that contains the elements
// (the floor plan), under the first renovation filter of the project that shows them all (the same
// for every window), and puts the plan's filter, the starting database and the front window's own
// filter back afterwards: setting the plan's filter with the 3D window in front changes the 3D
// window's filter too. In front of a viewpoint that is not Auto-rebuild Model the filter is left
// alone: changing it there opens a modal warning (#3107).
GS::ObjectState GetCollisionsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elementsGroup1;
    parameters.Get ("elementsGroup1", elementsGroup1);
    GS::Array<GS::ObjectState> elementsGroup2;
    parameters.Get ("elementsGroup2", elementsGroup2);

    API_CollisionDetectionSettings collisionSettings = {};
    collisionSettings.volumeTolerance = 0.001;
    collisionSettings.performSurfaceCheck = false;
    collisionSettings.surfaceTolerance = 0.001;
    GS::ObjectState settings;
    if (parameters.Get ("settings", settings)) {
        settings.Get ("volumeTolerance", collisionSettings.volumeTolerance);
        settings.Get ("performSurfaceCheck", collisionSettings.performSurfaceCheck);
        settings.Get ("surfaceTolerance", collisionSettings.surfaceTolerance);
    }

    const GS::Array<API_Guid> elemIds1 = elementsGroup1.Transform<API_Guid> (GetGuidFromElementsArrayItem);
    const GS::Array<API_Guid> elemIds2 = elementsGroup2.Transform<API_Guid> (GetGuidFromElementsArrayItem);

    API_DatabaseInfo startingDatabase = {};
    const bool hasStartingDatabase = ACAPI_Database_GetCurrentDatabase (&startingDatabase) == NoError;
    API_Guid frontWindowFilter = APINULLGuid;
    const bool hasFrontWindowFilter = hasStartingDatabase && ACAPI_Renovation_GetActualRenovationFilter (&frontWindowFilter) == NoError;
    // With a Layout, Master Layout, Worksheet or Detail in front, setting the plan's filter opens the
    // modal warning about a non Auto-rebuild viewpoint for each change (Archicad 29), so the plan's
    // own filter is used there, and the command fails when it hides one of the elements.
    const bool drawingInFront = hasStartingDatabase &&
        (startingDatabase.typeID == APIWind_LayoutID || startingDatabase.typeID == APIWind_MasterLayoutID ||
         startingDatabase.typeID == APIWind_WorksheetID || startingDatabase.typeID == APIWind_DetailID);
    const bool mayChangeRenovationFilter = !drawingInFront && !GetNonAutoRebuildViewpointOfCurrentWindow ().HasValue ();
    API_DatabaseInfo currentDatabase = startingDatabase;
    API_Guid planFilter = APINULLGuid;
    bool hasPlanFilter = false;
    GS::Array<API_Guid> allIds = elemIds1;
    allIds.Append (elemIds2);
    // In a model window with no filter of the project that shows every element (a project without
    // "Show All Elements"), Archicad would check one of them without its joins, as from a Layout.
    bool noFilterShowsAll = false;
    if (hasStartingDatabase && !allIds.IsEmpty ()) {
        ChangeToContainingDatabase (allIds.GetFirst (), currentDatabase);
        hasPlanFilter = mayChangeRenovationFilter && ACAPI_Renovation_GetActualRenovationFilter (&planFilter) == NoError;
        if (hasPlanFilter) {
            noFilterShowsAll = ShowByRenovationFilter (allIds, APINULLGuid) == APINULLGuid;
        }
        for (UIndex i = 0; !hasPlanFilter && i < allIds.GetSize (); ++i) {
            if (!ACAPI_Element_Filter (allIds[i], APIFilt_IsVisibleByRenovation)) {
                ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
                return CreateErrorResponse (APIERR_GENERAL, "The floor plan's renovation filter hides one of the elements, so Archicad would check it without its joins, and the filter can't be changed with this window in front (a Layout, Worksheet or Detail opens a modal warning; so does a section, elevation or 3D document that is not Auto-rebuild Model). Call GetCollisions with the floor plan, the 3D window or another model window in front, or set the floor plan's renovation filter to one that shows every element.");
            }
        }
    }

    GS::Array<GS::Pair<API_CollisionElem, API_CollisionElem>> resultArray;
    GSErrCode err = noFilterShowsAll ? APIERR_GENERAL : ACAPI_Element_GetCollisions (elemIds1, elemIds2, resultArray, collisionSettings);

    // Each filter is set back only when it differs, as setting one also changes the front window's.
    API_Guid filterNow = APINULLGuid;
    if (hasPlanFilter && ACAPI_Renovation_GetActualRenovationFilter (&filterNow) == NoError && filterNow != planFilter) {
        ACAPI_Renovation_SetActualRenovationFilter (&planFilter);
    }
    if (hasStartingDatabase) {
        ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
        if (hasFrontWindowFilter && ACAPI_Renovation_GetActualRenovationFilter (&filterNow) == NoError && filterNow != frontWindowFilter) {
            ACAPI_Renovation_SetActualRenovationFilter (&frontWindowFilter);
        }
    }
    if (noFilterShowsAll) {
        return CreateErrorResponse (APIERR_GENERAL, "No renovation filter of the project shows every element, so Archicad would check one of them without its joins. Add a filter that shows all elements (as \"Show All Elements\" does) and call GetCollisions again.");
    }
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to perform collision detection.");
    }

    GS::ObjectState response;
    const auto& collisions = response.AddList<GS::ObjectState> ("collisions");

    for (const auto& collisionElement : resultArray) {
        collisions (GS::ObjectState (
            "elementId1", CreateGuidObjectState (collisionElement.first.collidedElemGuid),
            "elementId2", CreateGuidObjectState (collisionElement.second.collidedElemGuid),
            "hasBodyCollision", collisionElement.first.hasBodyCollision,
            // The published key stays "hasClearenceCollision" on every version;
            // only the API struct member was renamed in Archicad 30.
#ifdef ServerMainVers_3000
            "hasClearenceCollision", collisionElement.second.hasClearanceCollision));
#else
            "hasClearenceCollision", collisionElement.second.hasClearenceCollision));
#endif
    }

    return response;
}

MoveElementsCommand::MoveElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String MoveElementsCommand::GetName () const
{
    return "MoveElements";
}

GS::Optional<GS::UniString> MoveElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementsWithMoveVectors": {
                "type": "array",
                "description": "The elements with move vector pairs.",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": {
                            "$ref": "#/ElementId"
                        },
                        "moveVector": {
                            "type": "object",
                            "description" : "Move vector of a 3D point.",
                            "properties" : {
                                "x": {
                                    "type": "number",
                                    "description" : "X value of the vector."
                                },
                                "y" : {
                                    "type": "number",
                                    "description" : "Y value of the vector."
                                },
                                "z" : {
                                    "type": "number",
                                    "description" : "Z value of the vector."
                                }
                            },
                            "additionalProperties": false,
                            "required" : [
                                "x",
                                "y",
                                "z"
                            ]
                        },
                        "copy": {
                            "type": "boolean",
                            "description" : "Optional parameter. If true, then a copy of the element will be moved. By default it's false."
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "elementId",
                        "moveVector"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "elementsWithMoveVectors"
        ]
    })";
}

GS::Optional<GS::UniString> MoveElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

// ACAPI_Element_Edit also reports NoError and leaves the element untouched when
// the element lives in a 2D database (worksheet, detail, layout, ...) that is
// not the current one (#1473). Returns the name of that database, or nothing
// when the element is in the current database, on the floor plan (model
// elements are edited from the 3D, section, ... windows too, so they are left
// as they were), or when its database cannot be determined.
static GS::Optional<GS::UniString> GetOtherDatabaseOfElement (const API_Guid& elemGuid)
{
    API_DatabaseInfo currentDb = {};
    if (ACAPI_Database_GetCurrentDatabase (&currentDb) != NoError) {
        return GS::NoValue;
    }

    API_DatabaseInfo elemDb = {};
    if (ACAPI_Database_GetContainingDatabase (&elemGuid, &elemDb) != NoError) {
        return GS::NoValue;
    }

    // Fills in the type and the name of the database from its id, as
    // GetContainingDatabases does.
    if (ACAPI_Window_GetDatabaseInfo (&elemDb) != NoError) {
        return GS::NoValue;
    }

    if (elemDb.typeID == APIWind_FloorPlanID) {
        return GS::NoValue;
    }

    const DatabaseIdResolver& resolver = DatabaseIdResolver::Instance ();
    if (resolver.GetIdOfDatabase (elemDb) == resolver.GetIdOfDatabase (currentDb)) {
        return GS::NoValue;
    }

    return GS::UniString (elemDb.name);
}

// ACAPI_Element_Edit reports NoError for an element it is not allowed to edit
// (hidden or locked layer, locked element, teamwork access, another database)
// and leaves it untouched, so the element is checked before the edit. Returns the failed
// execution result for an element that cannot be edited, and nothing when the
// edit may go ahead. operation is the past participle of the edit ("moved").
static GS::Optional<GS::ObjectState> GetFailedExecutionResultIfNotEditable (const API_Guid& elemGuid, const char* operation)
{
    API_Elem_Head elemHead = {};
    if (!LoadElementHeaderByGuid (elemGuid, elemHead)) {
        return CreateFailedExecutionResult (APIERR_BADID, "Element does not exist.");
    }

    GS::UniString layerReason;
    const GSErrCode layerError = GetLayerChangeError (elemHead.layer, layerReason);
    if (layerError != NoError) {
        return CreateFailedExecutionResult (layerError, GS::UniString::Printf ("The element was not %s, because %T.", operation, layerReason.ToPrintf ()));
    }

    if (!ACAPI_Element_Filter (elemGuid, APIFilt_IsEditable)) {
        return CreateFailedExecutionResult (APIERR_GENERAL, GS::UniString::Printf ("The element was not %s, because ", operation) + DescribeNotEditableElement () + ".");
    }

    const GS::Optional<GS::UniString> otherDatabase = GetOtherDatabaseOfElement (elemGuid);
    if (otherDatabase.HasValue ()) {
        return CreateFailedExecutionResult (APIERR_BADDATABASE,
            GS::UniString::Printf ("The element was not %s, because it is in another database (%T) than the current one. Activate its window first (see GetContainingDatabases and ChangeWindow).",
                operation, otherDatabase->ToPrintf ()));
    }

    return GS::NoValue;
}

// Reads the edit of one item of the list into editPars (all but withDelete), or
// returns the failed execution result of an item whose edit is missing or invalid.
using ReadEditParsOfItem = std::function<GS::Optional<GS::ObjectState> (const GS::ObjectState& item, API_EditPars& editPars)>;

// The shared body of MoveElements, ElevateElements, RotateElements and MirrorElements:
// True when an ACAPI_Element_Edit without delete of the element elemGuid made a copy: then the
// neigs hold the guid of the copy (and of the copies of its group's other members). When
// Archicad makes no copy, the edit still reports NoError and keeps the guid of the original.
static bool HasCopyGuid (const GS::Array<API_Neig>& editedNeigs, const API_Guid& elemGuid)
{
    for (const API_Neig& neig : editedNeigs) {
        if (neig.guid != APINULLGuid && neig.guid != elemGuid) {
            return true;
        }
    }
    return false;
}

static GS::UniString GetNoCopyMadeMessage (const API_Guid& elemGuid)
{
    API_Elem_Head elemHead = {};
    if (!LoadElementHeaderByGuid (elemGuid, elemHead)) {
        return "Archicad made no copy of this element.";
    }
    return "Archicad made no copy of this element of type " + GetElementTypeNonLocalizedName (GetElemTypeId (elemHead)) + ".";
}

// edits the element of each item of the list with ACAPI_Element_Edit, all in one undo
// step, and reports one execution result per item. operation is the past participle
// ("moved") and verb the infinitive ("move") of the edit, used in the error messages.
// With reportChanges the edited originals are reported to the notification clients
// (ElementChangeReporter); an edited copy is a new element and is not reported.
static GS::ObjectState EditElementsOneByOne (const GS::ObjectState& parameters,
                                             const char* listName,
                                             const char* undoStepName,
                                             const char* operation,
                                             const char* verb,
                                             bool reportChanges,
                                             const ReadEditParsOfItem& readEditPars)
{
    GS::Array<GS::ObjectState> items;
    parameters.Get (listName, items);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ElementChangeReporter changeReporter;

    CallUndoableCommand (undoStepName, [&]() -> GSErrCode {
        // ACAPI_Element_Edit reports NoError and leaves an element of the floor plan untouched
        // while another database is current, e.g. a Text of the floor plan while an elevation
        // window is active (#3232). So, as the creation commands do (#2956,
        // SwitchCurrentDatabaseToFloorPlan), the CURRENT DATABASE - not the visible window - is
        // switched to the floor plan for the edit of a floor plan element, switched back before
        // an element of another database, and put back on every exit path. From the floor plan
        // nothing is touched.
        API_DatabaseInfo startingDatabase = {};
        bool floorPlanSwitched = false;
        const GS::OnExit restoreDatabase ([&] () {
            if (floorPlanSwitched) {
                ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
            }
        });

        for (const GS::ObjectState& item : items) {
            const GS::ObjectState* elementId = item.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            API_EditPars editPars = {};
            const GS::Optional<GS::ObjectState> invalidItemResult = readEditPars (item, editPars);
            if (invalidItemResult.HasValue ()) {
                executionResults (*invalidItemResult);
                continue;
            }

            const API_Guid elemGuid = GetGuidFromObjectState (*elementId);

            bool copy = false;
            item.Get ("copy", copy);

            if (IsElementInFloorPlanDatabase (elemGuid)) {
                if (!floorPlanSwitched) {
                    const GSErrCode switchErr = SwitchCurrentDatabaseToFloorPlan (startingDatabase, floorPlanSwitched);
                    if (switchErr != NoError) {
                        executionResults (CreateFailedExecutionResult (switchErr,
                            GS::UniString::Printf ("The element was not %s, because the floor plan database, which contains it, could not be activated. Activate the floor plan and run the command again.", operation)));
                        continue;
                    }
                }
            } else if (floorPlanSwitched) {
                ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
                floorPlanSwitched = false;
            }

            // #3504: the edit of a hotlink instance returns NoError and changes the instance's
            // origin, but not the hotlinked elements, which stay where they were; the instance
            // and its content then disagree. An instance is placed by its transformation, which
            // ChangeHotlinkInstances changes, so it is refused here with an error naming that.
            API_Elem_Head header = {};
            header.guid = elemGuid;
            if (ACAPI_Element_GetHeader (&header) == NoError && GetElemTypeId (header) == API_HotlinkID) {
                executionResults (CreateFailedExecutionResult (APIERR_BADELEMENTTYPE,
                    GS::UniString::Printf ("The element with guid %T is a hotlink instance and was not %s: Archicad would move its origin but not the hotlinked elements. Use ChangeHotlinkInstances to move, rotate or mirror a hotlink instance.",
                        APIGuidToString (elemGuid).ToPrintf (), operation)));
                continue;
            }

            const GS::Optional<GS::ObjectState> notEditableResult = GetFailedExecutionResultIfNotEditable (elemGuid, operation);
            if (notEditableResult.HasValue ()) {
                executionResults (*notEditableResult);
                continue;
            }

            if (reportChanges && !copy) {
                changeReporter.Add (elemGuid);
            }

            GS::Array<API_Neig> elementsToEdit = { API_Neig (elemGuid) };
            editPars.withDelete = !copy;

            const GSErrCode err = ACAPI_Element_Edit (&elementsToEdit, editPars);
            if (err != NoError) {
                const GS::UniString errorMsg = GS::UniString::Printf ("Failed to %s element with guid %T!", verb, APIGuidToString (elemGuid).ToPrintf ());
                executionResults (CreateFailedExecutionResult (err, errorMsg));
            } else if (copy && !HasCopyGuid (elementsToEdit, elemGuid)) {
                // The edit reports NoError and keeps the guid of the original in the neig when
                // Archicad makes no copy, e.g. of a dimension in a 3D Document (#3550).
                executionResults (CreateFailedExecutionResult (APIERR_NOTSUPPORTED, GetNoCopyMadeMessage (elemGuid)));
            } else {
                if (reportChanges && !copy) {
                    changeReporter.MarkChanged (elemGuid);
                }
                executionResults (CreateSuccessfulExecutionResult ());
            }
        }

        return NoError;
    });

    changeReporter.Report ();

    return response;
}

GS::ObjectState	MoveElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    return EditElementsOneByOne (parameters, "elementsWithMoveVectors", "Move Elements", "moved", "move", true,
        [] (const GS::ObjectState& item, API_EditPars& editPars) -> GS::Optional<GS::ObjectState> {
            const GS::ObjectState* moveVector = item.Get ("moveVector");
            if (moveVector == nullptr) {
                return CreateFailedExecutionResult (APIERR_BADPARS, "moveVector is missing");
            }

            editPars.typeID = APIEdit_Drag;
            editPars.endC = Get3DCoordinateFromObjectState (*moveVector);
            return GS::NoValue;
        });
}

StretchElementsCommand::StretchElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String StretchElementsCommand::GetName () const
{
    return "StretchElements";
}

GS::Optional<GS::UniString> StretchElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "polygon": {
                "type": "array",
                "description": "The area on the floor plan, as the marquee draws it: its corners in order, the last one joined to the first. A point on its boundary counts as inside.",
                "items": {
                    "$ref": "#/Coordinate2D"
                },
                "minItems": 3
            },
            "stretchVector": {
                "$ref": "#/Coordinate2D",
                "description": "The move of the points inside the polygon on the floor plan, in meters."
            },
            "elements": {
                "$ref": "#/Elements",
                "description": "Optional. Only these elements are stretched, and each gets an item in the answer. Without it, every Wall, Slab and Zone of the stories in floorIndices with a point inside the polygon is stretched."
            },
            "floorIndices": {
                "type": "array",
                "description": "The stories to work on, by floor index. Required without elements; with elements, a given element on another story gets an error.",
                "items": {
                    "type": "integer"
                }
            },
            "dryRun": {
                "$ref": "#/DryRun",
                "description": "On a dry run each element lists how many of its points are inside the polygon and whether it would move as a whole."
            }
        },
        "additionalProperties": false,
        "required": [
            "polygon",
            "stretchVector"
        ]
    })";
}

GS::Optional<GS::UniString> StretchElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "stretchedElements": {
                "type": "array",
                "description": "One item per element: every given element, or, without elements, every Wall, Slab and Zone of the stories with a point inside the polygon, also those that could not be stretched.",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": {
                            "$ref": "#/ElementId"
                        },
                        "pointsInPolygon": {
                            "type": "integer",
                            "description": "The number of the element's points inside the polygon: the ends of a Wall's reference line, the corners of a Slab or a Zone."
                        },
                        "wholeElement": {
                            "type": "boolean",
                            "description": "True when every point of the element is inside the polygon, so the element is moved as a whole, as the marquee's Stretch does. Present when a point is inside."
                        },
                        "executionResult": {
                            "$ref": "#/ExecutionResult",
                            "description": "A success only when every point inside the polygon was read back at its new place. When Archicad did not move a point of an element, the whole stretch is undone, and every element gets a failed result saying so."
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "elementId",
                        "pointsInPolygon",
                        "executionResult"
                    ]
                }
            },
            "dryRun": {
                "$ref": "#/DryRunFlag"
            }
        },
        "additionalProperties": false,
        "required": [
            "stretchedElements"
        ]
    })";
}

namespace {

// A point of an element that StretchElements moves, as ACAPI_Element_GetHotspots gives it.
struct StretchNode {
    API_Neig    neig = {};
    API_Coord3D coord = {};
};

struct StretchTarget {
    API_Guid                        guid = APINULLGuid;
    API_ElemTypeID                  typeId = API_ZombieElemID;
    GS::Array<StretchNode>          nodesInPolygon;
    bool                            wholeElement = false;
    // Set when the element is not stretched: the reason, found before or after the edit.
    GS::Optional<GS::ObjectState>   failedResult;
};

}

static bool IsStretchedElementType (API_ElemTypeID typeId)
{
    return typeId == API_WallID || typeId == API_SlabID || typeId == API_ZoneID;
}

// The neigs of the points the marquee's Stretch moves: the ends of a wall's reference line,
// the vertices of a slab's or a zone's polygon.
static bool IsStretchNodeNeig (API_ElemTypeID typeId, API_NeigID neigId)
{
    switch (typeId) {
        case API_WallID: return neigId == APINeig_Wall;
        case API_SlabID: return neigId == APINeig_Ceil;
        case API_ZoneID: return neigId == APINeig_Room;
        default:         return false;
    }
}

static API_Coord ToCoord2D (const API_Coord3D& coord)
{
    API_Coord result = {};
    result.x = coord.x;
    result.y = coord.y;
    return result;
}

// The points of the element that a stretch moves, each once (a closed polygon gives its first
// point again at the end, and a point can come with its 3D position too).
static GSErrCode GetStretchNodes (const API_Guid& elemGuid, API_ElemTypeID typeId, GS::Array<StretchNode>& nodes)
{
    nodes.Clear ();
    GS::Array<API_ElementHotspot> hotspots;
    const GSErrCode err = ACAPI_Element_GetHotspots (elemGuid, &hotspots);
    if (err != NoError) {
        return err;
    }

    for (const API_ElementHotspot& hotspot : hotspots) {
        const API_Neig& neig = hotspot.first;
        if (!IsStretchNodeNeig (typeId, neig.neigID)) {
            continue;
        }
        bool known = false;
        for (const StretchNode& node : nodes) {
            if (node.neig.neigID == neig.neigID &&
                (node.neig.inIndex == neig.inIndex || IsSame2DCoordinate (ToCoord2D (node.coord), ToCoord2D (hotspot.second)))) {
                known = true;
                break;
            }
        }
        if (!known) {
            StretchNode node;
            node.neig = neig;
            node.coord = hotspot.second;
            nodes.Push (node);
        }
    }
    return NoError;
}

// How many of the target's points inside the polygon are now at their old place moved by stretchVector.
static USize CountMovedNodes (const StretchTarget& target, const API_Coord& stretchVector)
{
    GS::Array<StretchNode> nodesAfter;
    if (GetStretchNodes (target.guid, target.typeId, nodesAfter) != NoError) {
        return 0;
    }

    USize moved = 0;
    for (const StretchNode& before : target.nodesInPolygon) {
        API_Coord expected = ToCoord2D (before.coord);
        expected.x += stretchVector.x;
        expected.y += stretchVector.y;
        for (const StretchNode& after : nodesAfter) {
            if (after.neig.neigID == before.neig.neigID && after.neig.inIndex == before.neig.inIndex) {
                if (IsSame2DCoordinate (ToCoord2D (after.coord), expected)) {
                    ++moved;
                }
                break;
            }
        }
    }
    return moved;
}

GS::ObjectState StretchElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> polygonCoordinates;
    parameters.Get ("polygon", polygonCoordinates);
    std::vector<API_Coord> polygon;
    for (const GS::ObjectState& coordinate : polygonCoordinates) {
        polygon.push_back (Get2DCoordinateFromObjectState (coordinate));
    }
    if (polygon.size () < 3) {
        return CreateErrorResponse (APIERR_BADPARS, "polygon needs at least 3 points.");
    }

    const GS::ObjectState* stretchVectorState = parameters.Get ("stretchVector");
    if (stretchVectorState == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "stretchVector is missing.");
    }
    const API_Coord stretchVector = Get2DCoordinateFromObjectState (*stretchVectorState);

    const bool hasElements = parameters.Contains ("elements");
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    const bool hasFloorIndices = parameters.Contains ("floorIndices");
    GS::Array<Int32> floorIndices;
    parameters.Get ("floorIndices", floorIndices);

    if (!hasElements && !hasFloorIndices) {
        return CreateErrorResponse (APIERR_BADPARS, "Give floorIndices, the stories to stretch on, or elements, the elements to stretch.");
    }

    const bool dryRun = IsDryRun (parameters);

    // The elements are found and edited in the floor plan database (#3232, see EditElementsOneByOne).
    API_DatabaseInfo startingDatabase = {};
    bool floorPlanSwitched = false;
    const GS::OnExit restoreDatabase ([&] () {
        if (floorPlanSwitched) {
            ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
        }
    });
    const GSErrCode switchErr = SwitchCurrentDatabaseToFloorPlan (startingDatabase, floorPlanSwitched);
    if (switchErr != NoError) {
        return CreateErrorResponse (switchErr, "The floor plan database could not be activated. Activate the floor plan and run the command again.");
    }

    bool suspendGroups = false;
    ACAPI_View_IsSuspendGroupOn (&suspendGroups);

    const auto isOnGivenStory = [&] (short floorInd) {
        if (!hasFloorIndices) {
            return true;
        }
        for (Int32 floorIndex : floorIndices) {
            if (floorIndex == floorInd) {
                return true;
            }
        }
        return false;
    };

    GS::Array<StretchTarget> targets;

    // A given element always gets an item; of the elements found on the stories only those with a
    // point inside the polygon do, as the marquee leaves the others alone.
    const auto addTarget = [&] (const API_Guid& elemGuid, bool given) {
        StretchTarget target;
        target.guid = elemGuid;
        const auto failGiven = [&] (GSErrCode code, const GS::UniString& message) {
            if (given) {
                target.failedResult = CreateFailedExecutionResult (code, message);
                targets.Push (target);
            }
        };

        API_Elem_Head header = {};
        if (!LoadElementHeaderByGuid (elemGuid, header)) {
            failGiven (APIERR_BADID, "Element does not exist.");
            return;
        }
        target.typeId = GetElemTypeId (header);
        if (!IsStretchedElementType (target.typeId)) {
            failGiven (APIERR_BADELEMENTTYPE, "The element was not stretched: StretchElements stretches Walls, Slabs and Zones, and this element is a " + GetElementTypeNonLocalizedName (header, target.typeId) + ".");
            return;
        }
        if (!IsElementInFloorPlanDatabase (elemGuid)) {
            failGiven (APIERR_BADDATABASE, "The element was not stretched, because it is not on the floor plan.");
            return;
        }
        if (!isOnGivenStory (header.floorInd)) {
            failGiven (APIERR_BADPARS, GS::UniString::Printf ("The element was not stretched, because it is on story %d, which floorIndices does not name.", static_cast<int> (header.floorInd)));
            return;
        }

        GS::Array<StretchNode> nodes;
        const GSErrCode nodesErr = GetStretchNodes (elemGuid, target.typeId, nodes);
        if (nodesErr != NoError) {
            failGiven (nodesErr, "The element was not stretched, because its points could not be read.");
            return;
        }
        for (const StretchNode& node : nodes) {
            if (GetRingPosition (polygon, ToCoord2D (node.coord)) != RingPosition::Outside) {
                target.nodesInPolygon.Push (node);
            }
        }
        if (target.nodesInPolygon.IsEmpty ()) {
            failGiven (APIERR_GENERAL, "The element was not stretched, because none of its points is inside the polygon.");
            return;
        }
        target.wholeElement = target.nodesInPolygon.GetSize () == nodes.GetSize ();

        const GS::Optional<GS::ObjectState> notEditableResult = GetFailedExecutionResultIfNotEditable (elemGuid, "stretched");
        if (notEditableResult.HasValue ()) {
            target.failedResult = notEditableResult;
        } else if (header.groupGuid != APINULLGuid && !suspendGroups) {
            // ACAPI_Element_Edit would add the other members of the group to the edit.
            target.failedResult = CreateFailedExecutionResult (APIERR_GENERAL,
                "The element was not stretched, because it is in a group and Suspend Groups is off, so Archicad would move the other members of the group too. Turn Suspend Groups on with SetSuspendGroupsMode first.");
        }
        targets.Push (target);
    };

    if (hasElements) {
        for (const GS::ObjectState& element : elements) {
            const GS::ObjectState* elementId = element.Get ("elementId");
            if (elementId != nullptr) {
                addTarget (GetGuidFromObjectState (*elementId), true);
            }
        }
    } else {
        for (const API_ElemTypeID typeId : { API_WallID, API_SlabID, API_ZoneID }) {
            GS::Array<API_Guid> elemGuids;
            if (ACAPI_Element_GetElemList (typeId, &elemGuids) != NoError) {
                continue;
            }
            for (const API_Guid& elemGuid : elemGuids) {
                addTarget (elemGuid, false);
            }
        }
    }

    ElementChangeReporter changeReporter;

    if (!dryRun) {
        for (const StretchTarget& target : targets) {
            if (!target.failedResult.HasValue ()) {
                changeReporter.Add (target.guid);
            }
        }

        // Set when Archicad did not move every point: the stretch is then undone as a whole.
        bool stretchUndone = false;
        const GSErrCode undoErr = CallUndoableCommand ("Stretch Elements", [&] () -> GSErrCode {
            GS::Array<API_Neig> wholeElementNeigs;
            for (const StretchTarget& target : targets) {
                if (!target.failedResult.HasValue () && target.wholeElement) {
                    wholeElementNeigs.Push (API_Neig (target.guid));
                }
            }

            // The elements wholly inside the polygon are moved in one drag, as the marquee's Stretch does.
            GSErrCode dragErr = NoError;
            if (!wholeElementNeigs.IsEmpty ()) {
                API_EditPars dragPars = {};
                dragPars.typeID = APIEdit_Drag;
                dragPars.withDelete = true;
                dragPars.endC.x = stretchVector.x;
                dragPars.endC.y = stretchVector.y;
                dragErr = ACAPI_Element_Edit (&wholeElementNeigs, dragPars);
            }

            // The points inside the polygon of the others are stretched one by one, each by its neig.
            for (StretchTarget& target : targets) {
                if (target.failedResult.HasValue () || target.wholeElement) {
                    continue;
                }
                for (const StretchNode& node : target.nodesInPolygon) {
                    GS::Array<API_Neig> nodeNeigs = { node.neig };
                    API_EditPars stretchPars = {};
                    stretchPars.typeID = APIEdit_Stretch;
                    stretchPars.begC = node.coord;
                    stretchPars.endC = node.coord;
                    stretchPars.endC.x += stretchVector.x;
                    stretchPars.endC.y += stretchVector.y;
                    const GSErrCode stretchErr = ACAPI_Element_Edit (&nodeNeigs, stretchPars);
                    if (stretchErr != NoError) {
                        target.failedResult = CreateFailedExecutionResult (stretchErr,
                            GS::UniString::Printf ("Archicad refused to stretch point %d of the element (error %d), so the whole stretch was undone and nothing was changed.",
                                static_cast<int> (node.neig.inIndex), static_cast<int> (stretchErr)));
                        stretchUndone = true;
                        break;
                    }
                }
            }

            // Read back: every point inside the polygon must be at its new place.
            for (StretchTarget& target : targets) {
                if (target.failedResult.HasValue ()) {
                    continue;
                }
                const USize moved = CountMovedNodes (target, stretchVector);
                if (moved != target.nodesInPolygon.GetSize ()) {
                    GS::UniString message = GS::UniString::Printf ("Archicad moved %u of the %u points of the element inside the polygon",
                        static_cast<unsigned> (moved), static_cast<unsigned> (target.nodesInPolygon.GetSize ()));
                    if (target.wholeElement && dragErr != NoError) {
                        message += GS::UniString::Printf (" (the move of the elements wholly inside it failed with error %d)", static_cast<int> (dragErr));
                    }
                    message += ", so the whole stretch was undone and nothing was changed.";
                    target.failedResult = CreateFailedExecutionResult (APIERR_GENERAL, message);
                    stretchUndone = true;
                }
            }

            return stretchUndone ? APIERR_GENERAL : NoError;
        });

        for (StretchTarget& target : targets) {
            if (target.failedResult.HasValue () || target.nodesInPolygon.IsEmpty ()) {
                continue;
            }
            if (stretchUndone) {
                target.failedResult = CreateFailedExecutionResult (APIERR_GENERAL,
                    "The element was not stretched: Archicad did not stretch another element as asked (see its error), so the whole stretch was undone and nothing was changed.");
            } else if (undoErr != NoError) {
                target.failedResult = CreateFailedExecutionResult (undoErr, "The element was not stretched, because the stretch could not be made as one undo step.");
            } else {
                changeReporter.MarkChanged (target.guid);
            }
        }
    }

    GS::ObjectState response;
    const auto& stretchedElements = response.AddList<GS::ObjectState> ("stretchedElements");
    for (const StretchTarget& target : targets) {
        GS::ObjectState item;
        item.Add ("elementId", CreateGuidObjectState (target.guid));
        item.Add ("pointsInPolygon", static_cast<Int32> (target.nodesInPolygon.GetSize ()));
        if (!target.nodesInPolygon.IsEmpty ()) {
            item.Add ("wholeElement", target.wholeElement);
        }
        item.Add ("executionResult", target.failedResult.HasValue () ? *target.failedResult : CreateSuccessfulExecutionResult ());
        stretchedElements (item);
    }
    AddDryRunField (response, dryRun);

    changeReporter.Report ();

    return response;
}

CopyElementsToDatabaseCommand::CopyElementsToDatabaseCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CopyElementsToDatabaseCommand::GetName () const
{
    return "CopyElementsToDatabase";
}

GS::Optional<GS::UniString> CopyElementsToDatabaseCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The 2D elements to copy: Line, PolyLine, Arc, Circle, Spline, Hotspot, Text, Hatch or Label (not associated with an element). Drawings are not copied yet: created from their own data they lose the link to their source view."
            },
            "sourceDatabaseId": {
                "$ref": "#/DatabaseId",
                "description": "The database the elements are in. Default is the current database."
            },
            "targetDatabaseId": {
                "$ref": "#/DatabaseId",
                "description": "The database to copy the elements into, e.g. a worksheet, a detail or a layout (see GetDatabases)."
            },
            "offset": {
                "$ref": "#/Coordinate2D",
                "description": "Optional vector the copies are moved by in the target database. Without it they keep the coordinates of the originals."
            }
        },
        "additionalProperties": false,
        "required": ["elements", "targetDatabaseId"]
    })";
}

GS::Optional<GS::UniString> CopyElementsToDatabaseCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/ElementIdsOrErrors",
                "description": "The new element of each given element, in the same order, or the reason it was not copied."
            }
        },
        "additionalProperties": false,
        "required": ["elements"]
    })";
}

static bool IsCopyableToDatabase (API_ElemTypeID typeId)
{
    switch (typeId) {
        case API_LineID:
        case API_PolyLineID:
        case API_ArcID:
        case API_CircleID:
        case API_SplineID:
        case API_HotspotID:
        case API_TextID:
        case API_HatchID:
        case API_LabelID:
            return true;
        default:
            return false;
    }
}

// #819: copies 2D elements from one database into another (worksheet to worksheet, layout to
// layout, ...). The elements are read with their memo in the source database and created from
// them in the target, so every field the element has is kept without per-type code; the offset
// is applied afterwards with the same drag MoveElements uses. Elements that reference others
// of the source database (dimensions, associated labels) are refused, as those cannot exist
// in the target.
GS::ObjectState CopyElementsToDatabaseCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);
    const API_Guid targetDatabaseId = GetGuidFromObjectState (*parameters.Get ("targetDatabaseId"));
    const GS::ObjectState* sourceDatabaseIdOs = parameters.Get ("sourceDatabaseId");
    API_Vector3D offset = {};
    if (const GS::ObjectState* offsetOs = parameters.Get ("offset")) {
        const API_Coord offset2D = Get2DCoordinateFromObjectState (*offsetOs);
        offset.x = offset2D.x;
        offset.y = offset2D.y;
    }

    struct Copy {
        API_Element element = {};
        API_ElementMemo memo = {};
        GS::Optional<GS::ObjectState> result;
    };
    GS::Array<Copy> copies;
    for (UIndex i = 0; i < elements.GetSize (); ++i) {
        copies.Push (Copy ());
    }
    const GS::OnExit disposeMemos ([&copies] () {
        for (Copy& copy : copies) {
            ACAPI_DisposeElemMemoHdls (&copy.memo);
        }
    });

    GS::Array<API_Guid> databasesToOpen = { targetDatabaseId };
    if (sourceDatabaseIdOs != nullptr) {
        databasesToOpen.Push (GetGuidFromObjectState (*sourceDatabaseIdOs));
    }
    OpenDatabasesIfNeverOpened (databasesToOpen);

    API_DatabaseInfo startingDatabase = {};
    GSErrCode err = ACAPI_Database_GetCurrentDatabase (&startingDatabase);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the current database.");
    }

    // #3145: with Archicad's autotext flag on, the memo of a text or a label is read with its
    // autotexts replaced by their values, and the copy would hold those values instead of the
    // keys. The flag is turned off for the read and the creation, as GetRawTextContent and
    // CreateElementsCommandBase do, so the copy keeps the keys and resolves them in the target
    // database. It is restored when the command ends.
    bool savedAutoTextFlag = false;
    const bool autoTextFlagRead = ACAPI_AutoText_GetAutoTextFlag (&savedAutoTextFlag) == NoError;
    if (autoTextFlagRead && savedAutoTextFlag) {
        bool keysAutoTextFlag = false;
        ACAPI_AutoText_ChangeAutoTextFlag (&keysAutoTextFlag);
    }
    const GS::OnExit restoreAutoTextFlag ([&autoTextFlagRead, &savedAutoTextFlag] () {
        if (autoTextFlagRead && savedAutoTextFlag) {
            ACAPI_AutoText_ChangeAutoTextFlag (&savedAutoTextFlag);
        }
    });

    err = ACAPI_CallUndoableCommand ("Copy Elements To Database", [&]() -> GSErrCode {
        if (sourceDatabaseIdOs != nullptr) {
            const GSErrCode sourceErr = ChangeCurrentDatabaseTo (GetGuidFromObjectState (*sourceDatabaseIdOs));
            if (sourceErr != NoError) {
                for (Copy& copy : copies) {
                    copy.result = CreateErrorResponse (sourceErr, "Failed to switch to the source database.");
                }
                return NoError;
            }
        }

        for (UIndex i = 0; i < elements.GetSize (); ++i) {
            Copy& copy = copies[i];
            const GS::ObjectState* elementId = elements[i].Get ("elementId");
            copy.element.header.guid = elementId != nullptr ? GetGuidFromObjectState (*elementId) : APINULLGuid;
            GSErrCode getErr = ACAPI_Element_Get (&copy.element);
            if (getErr != NoError) {
                copy.result = CreateErrorResponse (getErr, "Failed to find the element in the source database.");
                continue;
            }
            const API_ElemTypeID typeId = GetElemTypeId (copy.element.header);
            if (!IsCopyableToDatabase (typeId)) {
                copy.result = CreateErrorResponse (APIERR_NOTSUPPORTED, "Elements of type " + GetElementTypeNonLocalizedName (typeId) + " cannot be copied to another database.");
                continue;
            }
            if (typeId == API_LabelID && copy.element.label.parent != APINULLGuid) {
                copy.result = CreateErrorResponse (APIERR_NOTSUPPORTED, "A label associated with an element cannot be copied to another database.");
                continue;
            }
            getErr = ACAPI_Element_GetMemo (copy.element.header.guid, &copy.memo, APIMemoMask_All);
            if (getErr != NoError) {
                copy.result = CreateErrorResponse (getErr, "Failed to read the element's memo.");
            }
        }

        const GSErrCode targetErr = ChangeCurrentDatabaseTo (targetDatabaseId);
        if (targetErr != NoError) {
            // #3159: name the likely cause, as a viewpoint's database only exists once its window was opened.
            const GS::UniString targetMessage = targetErr == APIERR_BADDATABASE
                ? GS::UniString ("Failed to switch to the target database. If it is a view whose window has never been opened, open it once with ChangeWindow first.")
                : GS::UniString ("Failed to switch to the target database.");
            for (Copy& copy : copies) {
                if (!copy.result.HasValue ()) {
                    copy.result = CreateErrorResponse (targetErr, targetMessage);
                }
            }
            ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
            return NoError;
        }

        for (Copy& copy : copies) {
            if (copy.result.HasValue ()) {
                continue;
            }
            copy.element.header.guid = APINULLGuid;
            copy.element.header.groupGuid = APINULLGuid;
            copy.element.header.hotlinkGuid = APINULLGuid;
            GSErrCode createErr = ACAPI_Element_Create (&copy.element, &copy.memo);
            if (createErr != NoError) {
                copy.result = CreateErrorResponse (createErr, "Failed to create the copy in the target database.");
                continue;
            }
            if (offset.x != 0.0 || offset.y != 0.0) {
                // The drag reports NoError for a copy it may not edit (it keeps the source's layer
                // and lock, which can be hidden or locked) and leaves it in place, so the copy is
                // checked first, as MoveElements does.
                const GS::Optional<GS::ObjectState> notEditableResult = GetFailedExecutionResultIfNotEditable (copy.element.header.guid, "moved by the offset");
                if (notEditableResult.HasValue ()) {
                    Int32 code = APIERR_GENERAL;
                    GS::UniString message;
                    if (const GS::ObjectState* error = notEditableResult->Get ("error")) {
                        error->Get ("code", code);
                        error->Get ("message", message);
                    }
                    copy.result = CreateErrorResponse (static_cast<GSErrCode> (code), "The copy was created at the coordinates of the original. " + message);
                    continue;
                }
                createErr = MoveElement (copy.element.header.guid, offset, false);
                if (createErr != NoError) {
                    copy.result = CreateErrorResponse (createErr, "The copy was created, but could not be moved by the offset.");
                    continue;
                }
            }
            copy.result = CreateElementIdObjectState (copy.element.header.guid);
        }

        ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
        return NoError;
    });
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to copy the elements.");
    }

    GS::ObjectState response;
    const auto& results = response.AddList<GS::ObjectState> ("elements");
    for (const Copy& copy : copies) {
        results (copy.result.HasValue () ? copy.result.Get () : CreateErrorResponse (APIERR_GENERAL, "The element was not copied."));
    }
    return response;
}

ElevateElementsCommand::ElevateElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ElevateElementsCommand::GetName () const
{
    return "ElevateElements";
}

GS::Optional<GS::UniString> ElevateElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementsWithElevations": {
                "type": "array",
                "description": "The elements with elevation offset pairs.",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": {
                            "$ref": "#/ElementId"
                        },
                        "elevation": {
                            "type": "number",
                            "description" : "The vertical offset in meters to move the element by, like Edit > Move > Elevate. A positive value moves the element up, a negative value moves it down. The home story of the element does not change."
                        },
                        "copy": {
                            "type": "boolean",
                            "description" : "Optional parameter. If true, then a copy of the element will be elevated. By default it's false."
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "elementId",
                        "elevation"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "elementsWithElevations"
        ]
    })";
}

GS::Optional<GS::UniString> ElevateElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState	ElevateElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    return EditElementsOneByOne (parameters, "elementsWithElevations", "Elevate Elements", "elevated", "elevate", false,
        [] (const GS::ObjectState& item, API_EditPars& editPars) -> GS::Optional<GS::ObjectState> {
            double elevation = 0.0;
            if (!item.Get ("elevation", elevation)) {
                return CreateFailedExecutionResult (APIERR_BADPARS, "elevation is missing");
            }

            editPars.typeID = APIEdit_Elevate;
            editPars.endC.z = elevation;
            return GS::NoValue;
        });
}

RotateElementsCommand::RotateElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String RotateElementsCommand::GetName () const
{
    return "RotateElements";
}

GS::Optional<GS::UniString> RotateElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementsWithRotations": {
                "type": "array",
                "description": "The elements with rotation settings.",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": {
                            "$ref": "#/ElementId"
                        },
                        "rotation": {
                            "type": "object",
                            "description": "Rotation parameters for an element.",
                            "properties": {
                                "beginPoint": {
                                    "$ref": "#/Coordinate2D",
                                    "description": "Starting point of the rotation arc."
                                },
                                "endPoint": {
                                    "$ref": "#/Coordinate2D",
                                    "description": "End point of the rotation arc."
                                },
                                "origin": {
                                    "$ref": "#/Coordinate2D",
                                    "description": "Center of rotation."
                                }
                            },
                            "additionalProperties": false,
                            "required": ["beginPoint", "endPoint", "origin"]
                        },
                        "copy": {
                            "type": "boolean",
                            "description": "Optional parameter. If true, a copy of the element is rotated. By default it's false."
                        }
                    },
                    "additionalProperties": false,
                    "required": ["elementId", "rotation"]
                }
            }
        },
        "additionalProperties": false,
        "required": ["elementsWithRotations"]
    })";
}

GS::Optional<GS::UniString> RotateElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState RotateElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    return EditElementsOneByOne (parameters, "elementsWithRotations", "Rotate Elements", "rotated", "rotate", true,
        [] (const GS::ObjectState& item, API_EditPars& editPars) -> GS::Optional<GS::ObjectState> {
            const GS::ObjectState* rotation = item.Get ("rotation");
            if (rotation == nullptr) {
                return CreateFailedExecutionResult (APIERR_BADPARS, "rotation is missing");
            }

            const GS::ObjectState* beginPoint = rotation->Get ("beginPoint");
            const GS::ObjectState* endPoint = rotation->Get ("endPoint");
            const GS::ObjectState* origin = rotation->Get ("origin");
            if (beginPoint == nullptr || endPoint == nullptr || origin == nullptr) {
                return CreateFailedExecutionResult (APIERR_BADPARS, "rotation beginPoint, endPoint, or origin is missing");
            }

            const API_Coord arcBegin = Get2DCoordinateFromObjectState (*beginPoint);
            const API_Coord arcEnd = Get2DCoordinateFromObjectState (*endPoint);
            editPars.typeID = APIEdit_Rotate;
            editPars.begC = API_Coord3D { arcBegin.x, arcBegin.y, 0.0 };
            editPars.endC = API_Coord3D { arcEnd.x, arcEnd.y, 0.0 };
            editPars.origC = Get2DCoordinateFromObjectState (*origin);
            return GS::NoValue;
        });
}

MirrorElementsCommand::MirrorElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String MirrorElementsCommand::GetName () const
{
    return "MirrorElements";
}

GS::Optional<GS::UniString> MirrorElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementsWithMirrorAxes": {
                "type": "array",
                "description": "The elements with mirror axes.",
                "items": {
                    "$ref": "#/ElementMirrorData"
                }
            }
        },
        "additionalProperties": false,
        "required": ["elementsWithMirrorAxes"]
    })";
}

GS::Optional<GS::UniString> MirrorElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState MirrorElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    return EditElementsOneByOne (parameters, "elementsWithMirrorAxes", "Mirror Elements", "mirrored", "mirror", true,
        [] (const GS::ObjectState& item, API_EditPars& editPars) -> GS::Optional<GS::ObjectState> {
            const GS::ObjectState* mirrorAxis = item.Get ("mirrorAxis");
            if (mirrorAxis == nullptr) {
                return CreateFailedExecutionResult (APIERR_BADPARS, "mirrorAxis is missing");
            }

            const GS::ObjectState* beginPoint = mirrorAxis->Get ("beginPoint");
            const GS::ObjectState* endPoint = mirrorAxis->Get ("endPoint");
            if (beginPoint == nullptr || endPoint == nullptr) {
                return CreateFailedExecutionResult (APIERR_BADPARS, "mirrorAxis beginPoint or endPoint is missing");
            }

            const API_Coord axisBegin = Get2DCoordinateFromObjectState (*beginPoint);
            const API_Coord axisEnd = Get2DCoordinateFromObjectState (*endPoint);
            if (IsSame2DCoordinate (axisBegin, axisEnd)) {
                return CreateFailedExecutionResult (APIERR_BADPARS, "mirrorAxis beginPoint and endPoint are the same point, so they do not define an axis");
            }

            // The mirror axis is the line through beginPoint and endPoint, given in begC
            // and endC like the two points of the rotation arc in RotateElements.
            editPars.typeID = APIEdit_Mirror;
            editPars.begC = API_Coord3D { axisBegin.x, axisBegin.y, 0.0 };
            editPars.endC = API_Coord3D { axisEnd.x, axisEnd.y, 0.0 };
            return GS::NoValue;
        });
}

static const char* CopiesResponseSchema = R"({
    "type": "object",
    "properties": {
        "copies": {
            "type": "array",
            "description": "One item for each given element, in the same order.",
            "items": {
                "type": "object",
                "properties": {
                    "elements": {
                        "$ref": "#/Elements",
                        "description": "The new elements made from this element, the first copy first. When the element is in a group and Suspend Groups is off, Archicad copies the whole group, and the copies of the other members are listed too."
                    },
                    "error": {
                        "$ref": "#/Error",
                        "description": "Why the element, or some of its copies, could not be made. The copies made before the error are still listed in elements."
                    }
                },
                "additionalProperties": false,
                "required": ["elements"]
            }
        }
    },
    "additionalProperties": false,
    "required": ["copies"]
})";

// Sets editPars to make copy number copyIndex (1-based) of an element.
using SetCopyEditPars = std::function<void (Int32 copyIndex, API_EditPars& editPars)>;

// The shared body of CopyElements and RotateCopyElements (#2187). Every copy is made from the
// original element with ACAPI_Element_Edit without delete (the drag or rotate a copy of
// Archicad's Edit menu), which keeps every setting of the element without per-type code and
// returns the guid of the new element in the neig. Copy n is moved by n times the offset (or
// rotated by n times the angle), so count copies make a linear (or circular) array. When
// Archicad makes no copy (it keeps the guid of the original in the neig, e.g. for a part of a
// curtain wall, stair or railing), the element gets an error naming its type, and the other
// elements are still copied. All copies are one undo step.
static GS::ObjectState CopyElementsByEdit (const GS::ObjectState& parameters, const char* undoStepName, const SetCopyEditPars& setEditPars)
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    Int32 count = 1;
    parameters.Get ("count", count);

    if (count < 1) {
        return CreateErrorResponse (APIERR_BADPARS, "count must be at least 1.");
    }

    GS::Array<GS::ObjectState> copies;

    ACAPI_CallUndoableCommand (undoStepName, [&]() -> GSErrCode {
        for (const GS::ObjectState& element : elements) {
            GS::Array<API_Guid> newGuids;
            GS::Optional<GS::ObjectState> error;

            const GS::ObjectState* elementId = element.Get ("elementId");
            const API_Guid elemGuid = elementId != nullptr ? GetGuidFromObjectState (*elementId) : APINULLGuid;

            API_Elem_Head elemHead = {};
            if (elemGuid == APINULLGuid || !LoadElementHeaderByGuid (elemGuid, elemHead)) {
                error = CreateErrorResponse (APIERR_BADID, "Element does not exist.");
            } else {
                // The edit reports NoError for an element it may not edit and makes no copy.
                const GS::Optional<GS::ObjectState> notEditableResult = GetFailedExecutionResultIfNotEditable (elemGuid, "copied");
                if (notEditableResult.HasValue ()) {
                    error = GS::ObjectState ("error", *notEditableResult->Get ("error"));
                }
            }

            for (Int32 copyIndex = 1; !error.HasValue () && copyIndex <= count; ++copyIndex) {
                GS::Array<API_Neig> elementsToEdit = { API_Neig (elemGuid) };
                API_EditPars editPars = {};
                setEditPars (copyIndex, editPars);
                editPars.withDelete = false;

                const GSErrCode err = ACAPI_Element_Edit (&elementsToEdit, editPars);
                if (err != NoError) {
                    error = CreateErrorResponse (err, GS::UniString::Printf ("Failed to make copy %d of %d.", copyIndex, count));
                    break;
                }

                bool copied = false;
                for (const API_Neig& neig : elementsToEdit) {
                    if (neig.guid != APINULLGuid && neig.guid != elemGuid) {
                        newGuids.Push (neig.guid);
                        copied = true;
                    }
                }
                if (!copied) {
                    error = CreateErrorResponse (APIERR_NOTSUPPORTED, GetNoCopyMadeMessage (elemGuid));
                }
            }

            GS::ObjectState copy;
            const auto& newElements = copy.AddList<GS::ObjectState> ("elements");
            for (const API_Guid& newGuid : newGuids) {
                newElements (CreateElementIdObjectState (newGuid));
            }
            if (error.HasValue ()) {
                copy.Add ("error", *error->Get ("error"));
            }
            copies.Push (copy);
        }

        return NoError;
    });

    GS::ObjectState response;
    const auto& copiesList = response.AddList<GS::ObjectState> ("copies");
    for (const GS::ObjectState& copy : copies) {
        copiesList (copy);
    }

    return response;
}

CopyElementsCommand::CopyElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CopyElementsCommand::GetName () const
{
    return "CopyElements";
}

GS::Optional<GS::UniString> CopyElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements to copy."
            },
            "offset": {
                "$ref": "#/Coordinate3D",
                "description": "The vector in meters the first copy is moved by from its element."
            },
            "count": {
                "type": "integer",
                "minimum": 1,
                "maximum": 1000,
                "description": "Optional number of copies of each element. Copy n is moved by n times the offset, so more than one makes a linear array. By default it's 1."
            }
        },
        "additionalProperties": false,
        "required": ["elements", "offset"]
    })";
}

GS::Optional<GS::UniString> CopyElementsCommand::GetRawResponseSchema () const
{
    return GS::UniString (CopiesResponseSchema);
}

GS::ObjectState CopyElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    const API_Coord3D offset = Get3DCoordinateFromObjectState (*parameters.Get ("offset"));
    return CopyElementsByEdit (parameters, "Copy Elements",
        [&offset] (Int32 copyIndex, API_EditPars& editPars) {
            editPars.typeID = APIEdit_Drag;
            editPars.endC = API_Coord3D { offset.x * copyIndex, offset.y * copyIndex, offset.z * copyIndex };
        });
}

RotateCopyElementsCommand::RotateCopyElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String RotateCopyElementsCommand::GetName () const
{
    return "RotateCopyElements";
}

GS::Optional<GS::UniString> RotateCopyElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements to copy."
            },
            "center": {
                "$ref": "#/Coordinate2D",
                "description": "The center of the rotation on the floor plan."
            },
            "angle": {
                "type": "number",
                "description": "The angle in radians the first copy is rotated by from its element, counterclockwise."
            },
            "count": {
                "type": "integer",
                "minimum": 1,
                "maximum": 1000,
                "description": "Optional number of copies of each element. Copy n is rotated by n times the angle, so more than one makes a circular array. By default it's 1."
            }
        },
        "additionalProperties": false,
        "required": ["elements", "center", "angle"]
    })";
}

GS::Optional<GS::UniString> RotateCopyElementsCommand::GetRawResponseSchema () const
{
    return GS::UniString (CopiesResponseSchema);
}

GS::ObjectState RotateCopyElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    const API_Coord center = Get2DCoordinateFromObjectState (*parameters.Get ("center"));
    double angle = 0.0;
    parameters.Get ("angle", angle);
    return CopyElementsByEdit (parameters, "Rotate Copy Elements",
        [&center, angle] (Int32 copyIndex, API_EditPars& editPars) {
            // The rotation is given like the two clicks of Edit > Rotate: the arc from begC to
            // endC around origC, as in RotateElements.
            const double copyAngle = angle * copyIndex;
            editPars.typeID = APIEdit_Rotate;
            editPars.origC = center;
            editPars.begC = API_Coord3D { center.x + 1.0, center.y, 0.0 };
            editPars.endC = API_Coord3D { center.x + std::cos (copyAngle), center.y + std::sin (copyAngle), 0.0 };
        });
}

// ---------------------------------------------------------------------------
// SplitElements
// ---------------------------------------------------------------------------

SplitElementsCommand::SplitElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SplitElementsCommand::GetName () const
{
    return "SplitElements";
}

GS::Optional<GS::UniString> SplitElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements to split. Supported: straight walls (not polygonal, without Opening tool elements; each door and window stays on the part it lies in, and a line that crosses one is an error naming it), straight beams (not slanted or curved, one segment, without holes or openings), lines, slabs, meshes (without level lines or points), fills and polylines (one contour). Other types are reported with their type name."
            },
            "line": {
                "type": "object",
                "description": "The split line in project coordinates: the infinite line through begin and end, as the split line of Archicad's Split command.",
                "properties": {
                    "begin": {
                        "$ref": "#/Coordinate2D"
                    },
                    "end": {
                        "$ref": "#/Coordinate2D"
                    }
                },
                "additionalProperties": false,
                "required": ["begin", "end"]
            }
        },
        "additionalProperties": false,
        "required": ["elements", "line"]
    })";
}

GS::Optional<GS::UniString> SplitElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "results": {
                "type": "array",
                "description": "One item per given element, in the same order.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/SplitElementParts"
                        },
                        {
                            "$ref": "#/ElementNotSplit"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": ["results"]
    })";
}

// The parameter along begC -> endC where the infinite line through lineBeg and lineEnd
// crosses the segment, or nothing when it is parallel to it or crosses it at an end
// point or outside. tolerance is a length in meters at each end.
static GS::Optional<double> GetSplitParameter (const API_Coord& begC, const API_Coord& endC, const API_Coord& lineBeg, const API_Coord& lineEnd, double tolerance)
{
    const double dx = endC.x - begC.x;
    const double dy = endC.y - begC.y;
    const double ex = lineEnd.x - lineBeg.x;
    const double ey = lineEnd.y - lineBeg.y;
    const double segmentLength = std::sqrt (dx * dx + dy * dy);
    const double lineLength = std::sqrt (ex * ex + ey * ey);
    if (segmentLength < tolerance || lineLength < tolerance) {
        return GS::NoValue;
    }

    const double denom = dx * ey - dy * ex;
    if (std::fabs (denom) < 1e-9 * segmentLength * lineLength) {
        return GS::NoValue;
    }

    const double t = ((lineBeg.x - begC.x) * ey - (lineBeg.y - begC.y) * ex) / denom;
    if (t * segmentLength <= tolerance || (1.0 - t) * segmentLength <= tolerance) {
        return GS::NoValue;
    }
    return t;
}

static bool HasConnectedElementsOfType (const API_Guid& ownerGuid, API_ElemTypeID typeID)
{
    GS::Array<API_Guid> connected;
    return ACAPI_Grouping_GetConnectedElements (ownerGuid, typeID, &connected) == NoError && !connected.IsEmpty ();
}

static bool HasBeamHoles (const API_Guid& beamGuid)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (beamGuid, &memo, APIMemoMask_BeamHole) != NoError || memo.beamHoles == nullptr) {
        return false;
    }
    return BMhGetSize (reinterpret_cast<GSHandle> (memo.beamHoles)) / sizeof (API_Beam_Hole) > 0;
}

// Returns why the element cannot be split, or nothing when it can. Fills in the end
// points of its reference line.
static GS::Optional<GS::UniString> GetSplitRefusal (const API_Element& element, API_Coord& begC, API_Coord& endC)
{
    const API_Guid& guid = element.header.guid;
    switch (GetElemTypeId (element.header)) {
        case API_WallID:
            if (element.wall.type == APIWtyp_Poly) {
                return GS::UniString ("Polygonal walls cannot be split.");
            }
            if (std::fabs (element.wall.angle) > 1e-6) {
                return GS::UniString ("Curved walls cannot be split yet.");
            }
            // Doors and windows are kept on the part they lie in (SplitWallOpening below).
            if (HasConnectedElementsOfType (guid, API_OpeningID)) {
                return GS::UniString ("Walls with Opening elements (of the Opening tool) cannot be split yet. Walls with doors and windows can.");
            }
            begC = element.wall.begC;
            endC = element.wall.endC;
            return GS::NoValue;
        case API_BeamID:
            if (element.beam.beamShape != API_StraightBeam || std::fabs (element.beam.curveAngle) > 1e-6) {
                return GS::UniString ("Curved beams cannot be split yet.");
            }
            if (element.beam.isSlanted) {
                return GS::UniString ("Slanted beams cannot be split yet.");
            }
            if (element.beam.nSegments > 1) {
                return GS::UniString ("Beams with more than one segment cannot be split yet.");
            }
            if (HasBeamHoles (guid) || HasConnectedElementsOfType (guid, API_OpeningID)) {
                return GS::UniString ("Beams with holes or openings cannot be split yet.");
            }
            begC = element.beam.begC;
            endC = element.beam.endC;
            return GS::NoValue;
        case API_LineID:
            begC = element.line.begC;
            endC = element.line.endC;
            return GS::NoValue;
        default:
            return "Elements of type " + GetElementTypeNonLocalizedName (GetElemTypeId (element.header)) + " cannot be split yet. Supported types: Wall, Beam, Line, Slab, Mesh, Fill (Hatch), PolyLine.";
    }
}

// Sets the part of the element from 'from' to 'to' (both on its reference line), t0 and t1
// being their parameters along the original reference line. keepBegin and keepEnd tell
// whether the part keeps the begin or the end of the original (its line arrows). The geometry
// fields of element are overwritten; its header is left as it is.
static GSErrCode ChangeToSplitPart (API_Element& element, const API_Coord& from, const API_Coord& to, double t0, double t1, bool keepBegin, bool keepEnd)
{
    API_Element mask;
    ACAPI_ELEMENT_MASK_CLEAR (mask);

    switch (GetElemTypeId (element.header)) {
        case API_WallID: {
            if (element.wall.type == APIWtyp_Trapez) {
                // The thickness changes linearly along a trapezoid wall.
                const double begThickness = element.wall.thickness;
                const double endThickness = element.wall.thickness1;
                element.wall.thickness = begThickness + (endThickness - begThickness) * t0;
                element.wall.thickness1 = begThickness + (endThickness - begThickness) * t1;
                ACAPI_ELEMENT_MASK_SET (mask, API_WallType, thickness);
                ACAPI_ELEMENT_MASK_SET (mask, API_WallType, thickness1);
            }
            element.wall.begC = from;
            element.wall.endC = to;
            ACAPI_ELEMENT_MASK_SET (mask, API_WallType, begC);
            ACAPI_ELEMENT_MASK_SET (mask, API_WallType, endC);
            break;
        }
        case API_BeamID:
            element.beam.begC = from;
            element.beam.endC = to;
            ACAPI_ELEMENT_MASK_SET (mask, API_BeamType, begC);
            ACAPI_ELEMENT_MASK_SET (mask, API_BeamType, endC);
            break;
        case API_LineID:
            element.line.begC = from;
            element.line.endC = to;
            ACAPI_ELEMENT_MASK_SET (mask, API_LineType, begC);
            ACAPI_ELEMENT_MASK_SET (mask, API_LineType, endC);
            // The arrows stay at the original ends of the line, not at the split point.
#ifdef ServerMainVers_2900
            if (!keepBegin) {
                element.line.startArrowData.arrowVisibility = false;
                ACAPI_ELEMENT_MASK_SET (mask, API_LineType, startArrowData.arrowVisibility);
            }
            if (!keepEnd) {
                element.line.endArrowData.arrowVisibility = false;
                ACAPI_ELEMENT_MASK_SET (mask, API_LineType, endArrowData.arrowVisibility);
            }
#else
            if (!keepBegin) {
                element.line.arrowData.begArrow = false;
                ACAPI_ELEMENT_MASK_SET (mask, API_LineType, arrowData.begArrow);
            }
            if (!keepEnd) {
                element.line.arrowData.endArrow = false;
                ACAPI_ELEMENT_MASK_SET (mask, API_LineType, arrowData.endArrow);
            }
#endif
            break;
        default:
            return APIERR_BADELEMENTTYPE;
    }

    return ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
}

// Copies the element with Archicad's Drag a Copy, so the copy keeps every setting of the
// original: layer, classifications, properties and the rest. The copy is moved away by
// a vector, its geometry is set right after. Returns the guid of the copy.
static GSErrCode CopyElementForSplit (const API_Guid& elemGuid, API_Guid& copyGuid)
{
    GS::Array<API_Neig> elementsToEdit = { API_Neig (elemGuid) };

    API_EditPars editPars = {};
    editPars.typeID = APIEdit_Drag;
    editPars.endC = API_Coord3D { 1.0, 0.0, 0.0 };
    editPars.withDelete = false;

    const GSErrCode err = ACAPI_Element_Edit (&elementsToEdit, editPars);
    if (err != NoError) {
        return err;
    }

    // ACAPI_Element_Edit returns the guid of the new element in place of the original.
    if (elementsToEdit.GetSize () != 1 || elementsToEdit[0].guid == elemGuid || elementsToEdit[0].guid == APINULLGuid) {
        return APIERR_GENERAL;
    }
    copyGuid = elementsToEdit[0].guid;
    return NoError;
}

// Why the element cannot be edited (its layer, lock, teamwork reservation or group), or nothing.
static GS::Optional<GS::ObjectState> GetSplitEditRefusal (const API_Element& element)
{
    const GS::Optional<GS::ObjectState> notEditableResult = GetFailedExecutionResultIfNotEditable (element.header.guid, "split");
    if (notEditableResult.HasValue ()) {
        GS::ObjectState error;
        notEditableResult->Get ("error", error);
        return GS::ObjectState ("error", error);
    }

    // Drag a Copy of a grouped element copies its whole group (unless the groups are
    // suspended), which would leave copies of the other members behind.
    if (element.header.groupGuid != APINULLGuid) {
        return CreateErrorResponse (APIERR_GENERAL, "The element is in a group. Ungroup it first.");
    }
    return GS::NoValue;
}

// A door or window of a wall that is split: the distance of its center from the begin point
// of the wall (objLoc) and half its width.
struct SplitWallOpening {
    API_Guid       guid;
    API_ElemTypeID typeID;
    double         center;
    double         halfWidth;
};

static GS::Array<SplitWallOpening> GetSplitWallOpenings (const API_Guid& wallGuid)
{
    GS::Array<SplitWallOpening> openings;
    for (const API_ElemTypeID typeID : { API_WindowID, API_DoorID }) {
        GS::Array<API_Guid> guids;
        if (ACAPI_Grouping_GetConnectedElements (wallGuid, typeID, &guids) != NoError) {
            continue;
        }
        for (const API_Guid& guid : guids) {
            API_Element opening = {};
            opening.header.guid = guid;
            if (ACAPI_Element_Get (&opening) == NoError) {
                openings.Push ({ guid, typeID, opening.window.objLoc, opening.window.openingBase.width / 2.0 });
            }
        }
    }
    return openings;
}

// Why the wall cannot be split at splitDistance (from its begin point): a door or window the
// split line crosses. Nothing when every door and window lies on one side of it.
static GS::Optional<GS::UniString> GetSplitWallOpeningCrossing (const GS::Array<SplitWallOpening>& openings, double splitDistance, double tolerance)
{
    for (const SplitWallOpening& opening : openings) {
        if (opening.center - opening.halfWidth < splitDistance - tolerance && opening.center + opening.halfWidth > splitDistance + tolerance) {
            return "The split line crosses the " + GetElementTypeNonLocalizedName (opening.typeID) + " " + APIGuidToString (opening.guid) +
                GS::UniString::Printf (" (from %.3f m to %.3f m along the wall, split at %.3f m). Split the wall beside it.", opening.center - opening.halfWidth, opening.center + opening.halfWidth, splitDistance);
        }
    }
    return GS::NoValue;
}

static bool SplitElementExists (const API_Guid& guid)
{
    API_Elem_Head head = {};
    head.guid = guid;
    return ACAPI_Element_GetHeader (&head) == NoError;
}

// Deletes the doors and windows that lie on the other part of the split wall: those before
// splitDistance when keepAfter, else those after it. One Archicad deleted already is skipped.
static GSErrCode DeleteSplitWallOpenings (const GS::Array<SplitWallOpening>& openings, double splitDistance, bool keepAfter)
{
    GS::Array<API_Guid> toDelete;
    for (const SplitWallOpening& opening : openings) {
        if ((opening.center < splitDistance) == keepAfter && SplitElementExists (opening.guid)) {
            toDelete.Push (opening.guid);
        }
    }
    return toDelete.IsEmpty () ? NoError : ACAPI_Element_Delete (toDelete);
}

// Deletes the copy made for a split that failed, with the doors and windows Archicad copied with it.
static void DeleteSplitCopy (const API_Guid& copyGuid)
{
    GS::Array<API_Guid> toDelete;
    for (const SplitWallOpening& opening : GetSplitWallOpenings (copyGuid)) {
        toDelete.Push (opening.guid);
    }
    toDelete.Push (copyGuid);
    ACAPI_Element_Delete (toDelete);
}

// Reads back the doors and windows a part of the split wall keeps, and moves each to its place
// on the part when Archicad did not: shift is the distance of the part's begin point from the
// original begin point. Returns what is wrong when one is missing or not in its place.
static GS::Optional<GS::UniString> PlaceSplitWallOpenings (const GS::Array<SplitWallOpening>& openings, double splitDistance, bool keepAfter, double shift)
{
    for (const SplitWallOpening& opening : openings) {
        if ((opening.center < splitDistance) == keepAfter) {
            continue;
        }
        const GS::UniString name = GetElementTypeNonLocalizedName (opening.typeID) + " " + APIGuidToString (opening.guid);
        API_Element element = {};
        element.header.guid = opening.guid;
        if (ACAPI_Element_Get (&element) != NoError) {
            return "Archicad deleted the " + name + " when the wall was split.";
        }
        const double expected = opening.center - shift;
        if (std::fabs (element.window.objLoc - expected) <= 1e-6) {
            continue;
        }
        API_Element mask;
        ACAPI_ELEMENT_MASK_CLEAR (mask);
        element.window.objLoc = expected;
        ACAPI_ELEMENT_MASK_SET (mask, API_WindowType, objLoc);
        ACAPI_Element_Change (&element, &mask, nullptr, 0, true);

        API_Element readBack = {};
        readBack.header.guid = opening.guid;
        if (ACAPI_Element_Get (&readBack) != NoError || std::fabs (readBack.window.objLoc - expected) > 1e-6) {
            return "Archicad did not keep the " + name + GS::UniString::Printf (" at %.3f m from the begin point of its part of the wall.", expected);
        }
    }
    return GS::NoValue;
}

// ---------------------------------------------------------------------------
// SplitElements: slabs, meshes, fills and polylines
// ---------------------------------------------------------------------------

// One contour of a part of a split element: its vertices (the first one is not repeated at the
// end) and the arc angle of the edge after each vertex (0 for a straight edge). A polyline has
// one edge less than vertices.
struct SplitContour {
    GS::Array<API_Coord> coords;
    GS::Array<double>    arcAngles;
};

// A part of a split element: the outline and then the holes of a polygon, or the one contour of
// a polyline.
using SplitPart = GS::Array<SplitContour>;

static bool IsPolygonSplitType (API_ElemTypeID typeID)
{
    return typeID == API_SlabID || typeID == API_MeshID || typeID == API_HatchID || typeID == API_PolyLineID;
}

static const API_Polygon& GetSplitElementPolygon (const API_Element& element)
{
    switch (GetElemTypeId (element.header)) {
        case API_SlabID: return element.slab.poly;
        case API_MeshID: return element.mesh.poly;
        case API_HatchID: return element.hatch.poly;
        default: return element.polyLine.poly;
    }
}

// The half plane on one side of the infinite line through lineBeg and lineEnd. Polygon2D::Cut
// and Polyline2D::Cut keep the part where ca * x + cb * y <= cc.
static HalfPlane2DData GetSplitHalfPlane (const API_Coord& lineBeg, const API_Coord& lineEnd, bool otherSide)
{
    const double ex = lineEnd.x - lineBeg.x;
    const double ey = lineEnd.y - lineBeg.y;
    const double length = std::sqrt (ex * ex + ey * ey);
    const double sign = otherSide ? -1.0 : 1.0;
    const double ca = sign * ey / length;
    const double cb = -sign * ex / length;
    return HalfPlane2DData (ca, cb, ca * lineBeg.x + cb * lineBeg.y);
}

static GS::Array<Point2D> GetSplitMemoCoords (const API_ElementMemo& memo, Int32 nCoords)
{
    GS::Array<Point2D> coords;
    for (Int32 i = 0; i <= nCoords; ++i) {
        coords.Push (Point2D { (*memo.coords)[i].x, (*memo.coords)[i].y });
    }
    return coords;
}

static GS::Array<PolyArcRec> GetSplitMemoArcs (const API_ElementMemo& memo, Int32 nArcs)
{
    GS::Array<PolyArcRec> arcs;
    for (Int32 i = 0; memo.parcs != nullptr && i < nArcs; ++i) {
        PolyArcRec arc;
        arc.begIndex = (UIndex) (*memo.parcs)[i].begIndex;
        arc.endIndex = (UIndex) (*memo.parcs)[i].endIndex;
        arc.arcAngle = (*memo.parcs)[i].arcAngle;
        arcs.Push (arc);
    }
    return arcs;
}

static SplitPart GetSplitPolygonPart (const Geometry::Polygon2D& polygon)
{
    SplitPart part;
    for (auto contourIt = polygon.EnumerateContour (); contourIt != nullptr; ++contourIt) {
        SplitContour contour;
        for (auto vertexIt = contourIt->EnumerateVertex (); vertexIt != nullptr; ++vertexIt) {
            const Point2D& coord = vertexIt->GetCoord ();
            contour.coords.Push (API_Coord { coord.x, coord.y });
            const auto edgeIt = contourIt->GetNextEdge (vertexIt);
            contour.arcAngles.Push (edgeIt->IsStraight () ? 0.0 : edgeIt->GetArcAngle ());
        }
        if (contour.coords.GetSize () > 1 && IsSame2DCoordinate (contour.coords.GetFirst (), contour.coords.GetLast ())) {
            contour.coords.Pop ();
            contour.arcAngles.Pop ();
        }
        if (contour.coords.GetSize () >= 3) {
            part.Push (contour);
        }
    }
    return part;
}

// Cuts the polygon of a slab, mesh or fill along the line. Each side may give more than one
// part (a concave polygon); the part with the largest area comes first, the original keeps it.
static GS::Optional<GS::UniString> CutSplitPolygon (const API_ElementMemo& memo, const API_Polygon& poly, const API_Coord& lineBeg, const API_Coord& lineEnd, GS::Array<SplitPart>& parts)
{
    if (memo.coords == nullptr || memo.pends == nullptr || poly.nCoords < 4 || poly.nSubPolys < 1) {
        return GS::UniString ("The polygon of the element could not be read.");
    }
    GS::Array<UIndex> contourEnds;
    for (Int32 i = 0; i <= poly.nSubPolys; ++i) {
        contourEnds.Push ((UIndex) (*memo.pends)[i]);
    }
    const Geometry::MultiPolygon2D polygons = Geometry::Polygon2D::Create (GetSplitMemoCoords (memo, poly.nCoords), GetSplitMemoArcs (memo, poly.nArcs), contourEnds, Geometry::PolyCreateFlags_VBElemPolygonDataRepresentation);
    if (polygons.GetSize () != 1) {
        return GS::UniString ("The polygon of the element could not be read.");
    }

    UIndex largest = 0;
    double largestArea = -1.0;
    for (const bool otherSide : { false, true }) {
        const Geometry::MultiPolygon2D side = polygons[0].Cut (GetSplitHalfPlane (lineBeg, lineEnd, otherSide));
        const UIndex partsBefore = parts.GetSize ();
        for (const Geometry::Polygon2D& piece : side) {
            const SplitPart part = GetSplitPolygonPart (piece);
            if (part.IsEmpty ()) {
                continue;
            }
            const double area = std::fabs (piece.CalcArea ());
            if (area > largestArea) {
                largestArea = area;
                largest = parts.GetSize ();
            }
            parts.Push (part);
        }
        // Nothing on one side: the line does not cross the polygon, or only touches it.
        if (parts.GetSize () == partsBefore) {
            parts.Clear ();
            return GS::NoValue;
        }
    }

    if (largest > 0) {
        const SplitPart first = parts[largest];
        parts.Delete (largest);
        parts.Insert (0, first);
    }
    return GS::NoValue;
}

static SplitContour GetSplitPolylineContour (const Geometry::Polyline2D& polyline)
{
    SplitContour contour;
    const USize nVertices = polyline.GetVertexNum ();
    UIndex index = 0;
    for (auto vertexIt = polyline.EnumerateVertex (); vertexIt != nullptr; ++vertexIt, ++index) {
        const Point2D& coord = vertexIt->GetCoord ();
        contour.coords.Push (API_Coord { coord.x, coord.y });
        if (index + 1 < nVertices) {
            const auto edgeIt = polyline.GetNextEdge (vertexIt);
            contour.arcAngles.Push (edgeIt->IsStraight () ? 0.0 : edgeIt->GetArcAngle ());
        }
    }
    return contour;
}

// Cuts a polyline along the line. It is cut at every crossing, so it may give more than two
// parts; the original keeps the part with the polyline's begin point.
static GS::Optional<GS::UniString> CutSplitPolyline (const API_ElementMemo& memo, const API_Polygon& poly, const API_Coord& lineBeg, const API_Coord& lineEnd, GS::Array<SplitPart>& parts)
{
    if (memo.coords == nullptr || poly.nCoords < 2) {
        return GS::UniString ("The points of the polyline could not be read.");
    }
    if (poly.nSubPolys > 1) {
        return GS::UniString ("Polylines with more than one contour cannot be split yet.");
    }
    const Geometry::Polyline2D polyline = Geometry::Polyline2D::Create (GetSplitMemoCoords (memo, poly.nCoords), GetSplitMemoArcs (memo, poly.nArcs), Geometry::PolyCreateFlags_DummyCoordAtIdxZero | Geometry::PolyCreateFlags_IdxRefInArcFromZero);
    if (polyline.GetVertexNum () < 2) {
        return GS::UniString ("The points of the polyline could not be read.");
    }

    const API_Coord begC = (*memo.coords)[1];
    const API_Coord endC = (*memo.coords)[poly.nCoords];
    const bool closed = IsSame2DCoordinate (begC, endC);

    for (const bool otherSide : { false, true }) {
        const Geometry::MultiPolyline2D side = polyline.Cut (GetSplitHalfPlane (lineBeg, lineEnd, otherSide));
        GS::Array<SplitContour> contours;
        for (const Geometry::Polyline2D& piece : side) {
            SplitContour contour = GetSplitPolylineContour (piece);
            if (contour.coords.GetSize () >= 2) {
                contours.Push (contour);
            }
        }
        // Nothing on one side: the line does not cross the polyline, or only touches it.
        if (contours.IsEmpty ()) {
            parts.Clear ();
            return GS::NoValue;
        }

        // A closed polyline is cut at its begin point too: the piece that ends there and the one
        // that starts there are one part.
        if (closed) {
            for (UIndex last = 0; last < contours.GetSize (); ++last) {
                if (!IsSame2DCoordinate (contours[last].coords.GetLast (), begC)) {
                    continue;
                }
                for (UIndex first = 0; first < contours.GetSize (); ++first) {
                    if (first == last || !IsSame2DCoordinate (contours[first].coords.GetFirst (), begC)) {
                        continue;
                    }
                    for (UIndex i = 1; i < contours[first].coords.GetSize (); ++i) {
                        contours[last].coords.Push (contours[first].coords[i]);
                    }
                    for (const double arcAngle : contours[first].arcAngles) {
                        contours[last].arcAngles.Push (arcAngle);
                    }
                    contours.Delete (first);
                    break;
                }
                break;
            }
        }

        for (const SplitContour& contour : contours) {
            parts.Push (SplitPart { contour });
        }
    }

    for (UIndex i = 1; i < parts.GetSize (); ++i) {
        if (IsSame2DCoordinate (parts[i][0].coords.GetFirst (), begC)) {
            const SplitPart first = parts[i];
            parts.Delete (i);
            parts.Insert (0, first);
            break;
        }
    }
    return GS::NoValue;
}

// The height of a point on the outline of the original mesh: interpolated along the edge it lies
// on (an arc edge is taken by its chord), from the heights of the mesh's polygon points.
static double GetSplitMeshHeight (const API_ElementMemo& memo, const API_Polygon& poly, const API_Coord& c)
{
    double bestDistance = std::numeric_limits<double>::max ();
    double bestHeight = 0.0;
    Int32 contour = 1;
    for (Int32 i = 1; i < poly.nCoords; ++i) {
        // The closing point of a contour starts no edge.
        if (contour <= poly.nSubPolys && i == (*memo.pends)[contour]) {
            ++contour;
            continue;
        }
        const API_Coord& a = (*memo.coords)[i];
        const API_Coord& b = (*memo.coords)[i + 1];
        const double dx = b.x - a.x;
        const double dy = b.y - a.y;
        const double lengthSquare = dx * dx + dy * dy;
        double t = lengthSquare < 1e-12 ? 0.0 : ((c.x - a.x) * dx + (c.y - a.y) * dy) / lengthSquare;
        t = std::max (0.0, std::min (1.0, t));
        const double px = a.x + dx * t - c.x;
        const double py = a.y + dy * t - c.y;
        const double distance = std::sqrt (px * px + py * py);
        if (distance < bestDistance) {
            bestDistance = distance;
            bestHeight = (*memo.meshPolyZ)[i] + ((*memo.meshPolyZ)[i + 1] - (*memo.meshPolyZ)[i]) * t;
        }
    }
    return bestHeight;
}

// One contour in the JSON format of the Create/Modify commands: its points, and its arcs indexed
// from its first point. originalMemo is given for a mesh, whose points get their heights from it.
static void GetSplitContourObjectStates (const SplitContour& contour, bool closed, const API_ElementMemo* originalMemo, const API_Polygon& originalPoly, GS::Array<GS::ObjectState>& coords, GS::Array<GS::ObjectState>& arcs)
{
    for (const API_Coord& c : contour.coords) {
        if (originalMemo != nullptr) {
            coords.Push (Create3DCoordinateObjectState (API_Coord3D { c.x, c.y, GetSplitMeshHeight (*originalMemo, originalPoly, c) }));
        } else {
            coords.Push (Create2DCoordinateObjectState (c));
        }
    }
    const UIndex nEdges = closed ? contour.coords.GetSize () : contour.coords.GetSize () - 1;
    for (UIndex i = 0; i < nEdges && i < contour.arcAngles.GetSize (); ++i) {
        if (std::fabs (contour.arcAngles[i]) > 1e-9) {
            arcs.Push (GS::ObjectState ("begIndex", (Int32) i, "endIndex", (Int32) i + 1, "arcAngle", contour.arcAngles[i]));
        }
    }
}

// Gives one part to the element: its outline and holes, or its polyline points. Each type is
// changed the way its Modify command (ModifySlabs, ModifyMeshes, SetDetailsOfElements for fills
// and polylines) changes it.
static GSErrCode SetSplitPartGeometry (const API_Guid& elemGuid, const SplitPart& part, const API_ElementMemo& originalMemo, const API_Polygon& originalPoly, GS::UniString& message)
{
    API_Element element = {};
    element.header.guid = elemGuid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        message = "the element could not be read";
        return err;
    }
    const API_ElemTypeID typeID = GetElemTypeId (element.header);

    GS::Array<GS::ObjectState> coords;
    GS::Array<GS::ObjectState> arcs;
    GS::Array<GS::ObjectState> holes;
    const bool closed = typeID != API_PolyLineID;
    const API_ElementMemo* heightMemo = typeID == API_MeshID ? &originalMemo : nullptr;
    GetSplitContourObjectStates (part[0], closed, heightMemo, originalPoly, coords, arcs);
    for (UIndex i = 1; i < part.GetSize (); ++i) {
        GS::Array<GS::ObjectState> holeCoords;
        GS::Array<GS::ObjectState> holeArcs;
        GetSplitContourObjectStates (part[i], closed, heightMemo, originalPoly, holeCoords, holeArcs);
        GS::ObjectState hole;
        hole.Add ("polygonOutline", holeCoords);
        if (!holeArcs.IsEmpty ()) {
            hole.Add ("polygonArcs", holeArcs);
        }
        holes.Push (hole);
    }

    switch (typeID) {
        case API_SlabID: {
            const GS::Optional<GS::UniString> error = ChangeSlabPolygonKeepingEdges (element, coords, arcs, holes, err);
            if (error.HasValue ()) {
                message = *error;
            }
            return err;
        }
        case API_MeshID: {
            API_ElementMemo memo = {};
            const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
            err = ACAPI_Element_GetMemo (elemGuid, &memo, APIMemoMask_Polygon | APIMemoMask_MeshPolyZ);
            if (err != NoError) {
                message = "the polygon of the mesh could not be read";
                return err;
            }
            const GS::Optional<GS::UniString> error = BuildMeshPolyMemoFromGeometry (element, memo, coords, arcs, holes);
            if (error.HasValue ()) {
                message = *error;
                return APIERR_BADPARS;
            }
            API_Element mask;
            ACAPI_ELEMENT_MASK_CLEAR (mask);
            err = ACAPI_Element_Change (&element, &mask, &memo, APIMemoMask_Polygon | APIMemoMask_MeshPolyZ, true);
            if (err != NoError) {
                message = "the polygon of the mesh could not be changed";
            }
            return err;
        }
        case API_HatchID:
        case API_PolyLineID: {
            API_ElementMemo memo = {};
            const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
            API_Element mask;
            ACAPI_ELEMENT_MASK_CLEAR (mask);
            bool built = false;
            if (typeID == API_HatchID) {
                built = BuildHatchPolygonMemo (coords, arcs, holes, element.hatch.poly, memo);
                ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, poly);
            } else {
                built = BuildPolyLineMemo (coords, arcs, element.polyLine.poly, memo);
                ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, poly);
            }
            if (!built) {
                message = "out of memory";
                return APIERR_MEMFULL;
            }
            err = ACAPI_Element_Change (&element, &mask, &memo, APIMemoMask_Polygon, true);
            if (err != NoError) {
                message = "the points of the element could not be changed";
            }
            return err;
        }
        default:
            message = "the type of the element cannot be split";
            return APIERR_BADELEMENTTYPE;
    }
}

// Copies the element as CopyElementForSplit does, then moves the copy back onto the original, so
// whatever Drag a Copy moved with it (the origin of a fill pattern, for example) is where the
// original has it. Returns the guid of the copy.
static GSErrCode CopyElementInPlaceForSplit (const API_Guid& elemGuid, API_Guid& copyGuid)
{
    GSErrCode err = CopyElementForSplit (elemGuid, copyGuid);
    if (err != NoError) {
        return err;
    }

    GS::Array<API_Neig> elementsToMove = { API_Neig (copyGuid) };
    API_EditPars editPars = {};
    editPars.typeID = APIEdit_Drag;
    editPars.endC = API_Coord3D { -1.0, 0.0, 0.0 };
    editPars.withDelete = true;
    err = ACAPI_Element_Edit (&elementsToMove, editPars);
    if (err != NoError) {
        ACAPI_Element_Delete ({ copyGuid });
        return err;
    }
    if (elementsToMove.GetSize () == 1 && elementsToMove[0].guid != APINULLGuid) {
        copyGuid = elementsToMove[0].guid;
    }
    return NoError;
}

static GS::ObjectState SplitPolygonElement (const API_Element& element, const API_Coord& lineBeg, const API_Coord& lineEnd, ElementChangeReporter& changeReporter)
{
    const API_Guid elemGuid = element.header.guid;
    const API_ElemTypeID typeID = GetElemTypeId (element.header);
    if (typeID == API_MeshID && element.mesh.levelLines.nSubLines > 0) {
        return CreateErrorResponse (APIERR_BADELEMENTTYPE, "Meshes with level lines or level points cannot be split yet.");
    }

    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    GSErrCode err = ACAPI_Element_GetMemo (elemGuid, &memo, APIMemoMask_Polygon | (typeID == API_MeshID ? APIMemoMask_MeshPolyZ : 0));
    if (err != NoError || (typeID == API_MeshID && memo.meshPolyZ == nullptr)) {
        return CreateErrorResponse (err != NoError ? err : APIERR_GENERAL, "Failed to read the polygon of the element.");
    }
    const API_Polygon& poly = GetSplitElementPolygon (element);

    GS::Array<SplitPart> parts;
    const GS::Optional<GS::UniString> refusal = typeID == API_PolyLineID
        ? CutSplitPolyline (memo, poly, lineBeg, lineEnd, parts)
        : CutSplitPolygon (memo, poly, lineBeg, lineEnd, parts);
    if (refusal.HasValue ()) {
        return CreateErrorResponse (APIERR_GENERAL, *refusal);
    }
    if (parts.GetSize () < 2) {
        return GS::ObjectState ("notCut", true);
    }

    const GS::Optional<GS::ObjectState> editRefusal = GetSplitEditRefusal (element);
    if (editRefusal.HasValue ()) {
        return *editRefusal;
    }

    // The new parts first, each a copy of the untouched original; the original is changed last.
    GS::Array<API_Guid> copies;
    GS::UniString message;
    for (UIndex i = 1; i < parts.GetSize (); ++i) {
        API_Guid copyGuid = APINULLGuid;
        err = CopyElementInPlaceForSplit (elemGuid, copyGuid);
        if (err != NoError) {
            if (!copies.IsEmpty ()) {
                ACAPI_Element_Delete (copies);
            }
            return CreateErrorResponse (err, "Failed to copy the element for the split, it was left as it was.");
        }
        copies.Push (copyGuid);
        err = SetSplitPartGeometry (copyGuid, parts[i], memo, poly, message);
        if (err != NoError) {
            ACAPI_Element_Delete (copies);
            return CreateErrorResponse (err, "Failed to set the geometry of a new part (" + message + "), the element was left as it was.");
        }
    }

    changeReporter.Add (elemGuid);
    err = SetSplitPartGeometry (elemGuid, parts[0], memo, poly, message);
    if (err != NoError) {
        ACAPI_Element_Delete (copies);
        const GS::UniString reason = DescribeElementEditRefusal (err, element.header);
        return CreateErrorResponse (err, "Failed to change the element (" + (reason.IsEmpty () ? message : reason) + "), it was left as it was.");
    }
    changeReporter.MarkChanged (elemGuid);

    GS::ObjectState splitResult;
    const auto& resultParts = splitResult.AddList<GS::ObjectState> ("elements");
    resultParts (CreateElementIdObjectState (elemGuid));
    for (const API_Guid& copyGuid : copies) {
        resultParts (CreateElementIdObjectState (copyGuid));
    }
    return splitResult;
}

GS::ObjectState SplitElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState lineOs;
    parameters.Get ("line", lineOs);
    const GS::ObjectState* lineBegOs = lineOs.Get ("begin");
    const GS::ObjectState* lineEndOs = lineOs.Get ("end");
    if (lineBegOs == nullptr || lineEndOs == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "line needs a begin and an end point.");
    }
    const API_Coord lineBeg = Get2DCoordinateFromObjectState (*lineBegOs);
    const API_Coord lineEnd = Get2DCoordinateFromObjectState (*lineEndOs);
    if (IsSame2DCoordinate (lineBeg, lineEnd)) {
        return CreateErrorResponse (APIERR_BADPARS, "The begin and end points of line are the same point, so they do not define a line.");
    }

    // A part shorter than this is not made: the line only touches the element's end.
    constexpr double Tolerance = 1e-4;

    GS::ObjectState response;
    const auto& results = response.AddList<GS::ObjectState> ("results");

    ElementChangeReporter changeReporter;

    const GSErrCode undoErr = CallUndoableCommand ("Split Elements",[&] () -> GSErrCode {
        for (const GS::ObjectState& item : elements) {
            const API_Guid elemGuid = GetGuidFromElementsArrayItem (item);

            API_Element element = {};
            element.header.guid = elemGuid;
            if (elemGuid == APINULLGuid || ACAPI_Element_Get (&element) != NoError) {
                results (CreateErrorResponse (APIERR_BADID, "Element does not exist."));
                continue;
            }

            if (IsPolygonSplitType (GetElemTypeId (element.header))) {
                results (SplitPolygonElement (element, lineBeg, lineEnd, changeReporter));
                continue;
            }

            API_Coord begC = {};
            API_Coord endC = {};
            const GS::Optional<GS::UniString> refusal = GetSplitRefusal (element, begC, endC);
            if (refusal.HasValue ()) {
                results (CreateErrorResponse (APIERR_BADELEMENTTYPE, *refusal));
                continue;
            }

            const GS::Optional<double> t = GetSplitParameter (begC, endC, lineBeg, lineEnd, Tolerance);
            if (!t.HasValue ()) {
                results (GS::ObjectState ("notCut", true));
                continue;
            }

            const GS::Optional<GS::ObjectState> editRefusal = GetSplitEditRefusal (element);
            if (editRefusal.HasValue ()) {
                results (*editRefusal);
                continue;
            }

            const API_Coord splitC = { begC.x + (endC.x - begC.x) * *t, begC.y + (endC.y - begC.y) * *t };

            // The doors and windows of a wall: each stays on the part it lies in. The original
            // keeps those before the split line, the copy those after it.
            const double splitDistance = *t * std::hypot (endC.x - begC.x, endC.y - begC.y);
            const GS::Array<SplitWallOpening> openings = GetElemTypeId (element.header) == API_WallID ? GetSplitWallOpenings (elemGuid) : GS::Array<SplitWallOpening> ();
            const GS::Optional<GS::UniString> crossing = GetSplitWallOpeningCrossing (openings, splitDistance, Tolerance);
            if (crossing.HasValue ()) {
                results (CreateErrorResponse (APIERR_BADPARS, *crossing));
                continue;
            }

            API_Guid copyGuid = APINULLGuid;
            GSErrCode err = CopyElementForSplit (elemGuid, copyGuid);
            if (err != NoError) {
                results (CreateErrorResponse (err, "Failed to copy the element for the split."));
                continue;
            }

            const GS::Array<SplitWallOpening> copyOpenings = openings.IsEmpty () ? GS::Array<SplitWallOpening> () : GetSplitWallOpenings (copyGuid);
            if (copyOpenings.GetSize () != openings.GetSize ()) {
                DeleteSplitCopy (copyGuid);
                results (CreateErrorResponse (APIERR_GENERAL, GS::UniString::Printf ("Archicad copied %u of the %u doors and windows with the wall, the element was left as it was.", (unsigned) copyOpenings.GetSize (), (unsigned) openings.GetSize ())));
                continue;
            }

            API_Element copy = {};
            copy.header.guid = copyGuid;
            err = DeleteSplitWallOpenings (copyOpenings, splitDistance, true);
            if (err == NoError) {
                err = ACAPI_Element_Get (&copy);
            }
            if (err == NoError) {
                err = ChangeToSplitPart (copy, splitC, endC, *t, 1.0, false, true);
            }
            if (err != NoError) {
                DeleteSplitCopy (copyGuid);
                results (CreateErrorResponse (err, "Failed to set the geometry of the new part, the element was left as it was."));
                continue;
            }
            const GS::Optional<GS::UniString> copyOpeningsWrong = PlaceSplitWallOpenings (copyOpenings, splitDistance, true, splitDistance);
            if (copyOpeningsWrong.HasValue ()) {
                DeleteSplitCopy (copyGuid);
                results (CreateErrorResponse (APIERR_GENERAL, *copyOpeningsWrong + " The element was left as it was."));
                continue;
            }

            changeReporter.Add (elemGuid);
            err = ChangeToSplitPart (element, begC, splitC, 0.0, *t, true, false);
            if (err == NoError) {
                changeReporter.MarkChanged (elemGuid);
                err = DeleteSplitWallOpenings (openings, splitDistance, false);
                if (err != NoError) {
                    results (CreateErrorResponse (err, "The wall was split into " + APIGuidToString (elemGuid) + " and " + APIGuidToString (copyGuid) + ", but the doors and windows after the split line could not be deleted from the original part."));
                    continue;
                }
                const GS::Optional<GS::UniString> openingsWrong = PlaceSplitWallOpenings (openings, splitDistance, false, 0.0);
                if (openingsWrong.HasValue ()) {
                    results (CreateErrorResponse (APIERR_GENERAL, "The wall was split into " + APIGuidToString (elemGuid) + " and " + APIGuidToString (copyGuid) + ", but " + *openingsWrong));
                    continue;
                }
            }
            if (err != NoError) {
                DeleteSplitCopy (copyGuid);
                const GS::UniString reason = DescribeElementEditRefusal (err, element.header);
                results (CreateErrorResponse (err, reason.IsEmpty () ? GS::UniString ("Failed to shorten the element, it was left as it was.") : "Failed to shorten the element, because " + reason + "; it was left as it was."));
                continue;
            }
            changeReporter.MarkChanged (elemGuid);

            GS::ObjectState splitResult;
            const auto& parts = splitResult.AddList<GS::ObjectState> ("elements");
            parts (CreateElementIdObjectState (elemGuid));
            parts (CreateElementIdObjectState (copyGuid));
            results (splitResult);
        }
        return NoError;
    });

    if (undoErr != NoError) {
        return CreateErrorResponse (undoErr, "Failed to open the undo step of the split.");
    }

    changeReporter.Report ();

    return response;
}

ScaleElementsCommand::ScaleElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ScaleElementsCommand::GetName () const
{
    return "ScaleElements";
}

GS::Optional<GS::UniString> ScaleElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements to scale: Wall, Column, Beam, Slab, Roof, Mesh, Zone, Line, PolyLine, Arc, Circle, Spline, Hatch, Hotspot or Morph, in the current database."
            },
            "center": {
                "$ref": "#/Coordinate2D",
                "description": "The fixed point of the scaling on the floor plan; every point of the elements moves away from it (factor > 1) or towards it (factor < 1)."
            },
            "factor": {
                "type": "number",
                "minimum": 0, "not": {"enum": [0]},
                "description": "The scale factor, greater than 0: 2 doubles the distances from the center, 0.5 halves them."
            },
            "factorY": {
                "type": "number",
                "minimum": 0, "not": {"enum": [0]},
                "description": "Optional scale factor in Y. Archicad's Resize scales X and Y by one ratio, so it must be the same as factor (or left out); a different value is refused."
            },
            "factorZ": {
                "type": "number",
                "minimum": 0, "not": {"enum": [0]},
                "description": "Optional scale factor in Z, default 1 (heights kept). Only a Morph is scaled in Z: its vertical distances from centerZ are multiplied by factorZ, so factor 1 with factorZ 0.9 makes a morph 10% lower and keeps its plan. An element of another type gets a failed execution result when factorZ is not 1."
            },
            "centerZ": {
                "type": "number",
                "description": "Optional height of the fixed point of factorZ, from the project zero. Default: the bottom of each morph's 3D bounding box, so a morph keeps its base and its top moves."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements",
            "center",
            "factor"
        ]
    })";
}

GS::Optional<GS::UniString> ScaleElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

// The types ScaleElements resizes (#2188): elements whose plan geometry is made of points that
// the Resize edit scales around its center. Library parts (Object, Lamp, doors, windows, ...)
// keep their size in parameters that the Resize dialog's options decide about, and those options
// cannot be set through the API; Stair, Railing and CurtainWall are built by rules from their
// settings, Shell is a 3D body built from its own profiles, Text keeps its font size, and
// subelements, dimensions and labels follow what they belong to. So these are refused rather
// than scaled unpredictably. A Morph is scaled by its transformation (ScaleMorph), not by Resize.
static bool IsScalableType (API_ElemTypeID typeId)
{
    switch (typeId) {
        case API_WallID:
        case API_ColumnID:
        case API_BeamID:
        case API_SlabID:
        case API_RoofID:
        case API_MeshID:
        case API_ZoneID:
        case API_LineID:
        case API_PolyLineID:
        case API_ArcID:
        case API_CircleID:
        case API_SplineID:
        case API_HatchID:
        case API_HotspotID:
            return true;
        default:
            return false;
    }
}

// A morph's body is placed by its tranmat (x' = tmx[0] x + tmx[1] y + tmx[2] z + tmx[3], and the
// same for y' with tmx[4..7] and z' with tmx[8..11]), so scaling the morph around (center, centerZ)
// by (factor, factor, factorZ) multiplies each row by its factor and moves the translation the same
// way, without touching the body's vertices (#4522). The transformation is read back: when Archicad
// did not keep it, the morph gets its old one back and the item fails.
static GS::Optional<GS::UniString> ScaleMorph (const API_Guid& elemGuid, const API_Coord& center, double factor, double factorZ, const GS::Optional<double>& requestedCenterZ)
{
    API_Element element = {};
    element.header.guid = elemGuid;
    if (ACAPI_Element_Get (&element) != NoError) {
        return GS::UniString ("Failed to read the morph before scaling it.");
    }

    double centerZ = 0.0;
    if (requestedCenterZ.HasValue ()) {
        centerZ = requestedCenterZ.Get ();
    } else if (std::abs (factorZ - 1.0) > 1e-9) {
        API_Box3D box3D = {};
        if (ACAPI_Element_CalcBounds (&element.header, &box3D) != NoError) {
            return GS::UniString ("The morph was not scaled, because its bottom could not be read; give centerZ.");
        }
        centerZ = box3D.zMin;
    }

    const API_Tranmat original = element.morph.tranmat;
    const double factors[3] = { factor, factor, factorZ };
    const double centers[3] = { center.x, center.y, centerZ };
    for (UIndex row = 0; row < 3; ++row) {
        double* tmxRow = element.morph.tranmat.tmx + 4 * row;
        for (UIndex column = 0; column < 3; ++column) {
            tmxRow[column] *= factors[row];
        }
        tmxRow[3] = centers[row] + factors[row] * (tmxRow[3] - centers[row]);
    }
    const API_Tranmat wanted = element.morph.tranmat;

    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    ACAPI_ELEMENT_MASK_SET (mask, API_MorphType, tranmat);
    const GSErrCode err = ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
    if (err != NoError) {
        return GS::UniString::Printf ("Failed to scale the morph (error %d).", (int) err);
    }

    API_Element changed = {};
    changed.header.guid = elemGuid;
    if (ACAPI_Element_Get (&changed) != NoError) {
        return GS::UniString ("Failed to read the morph back after scaling it.");
    }
    for (UIndex i = 0; i < 12; ++i) {
        if (std::abs (changed.morph.tranmat.tmx[i] - wanted.tmx[i]) > 1e-6) {
            changed.morph.tranmat = original;
            ACAPI_Element_Change (&changed, &mask, nullptr, 0, true);
            return GS::UniString ("The morph was not scaled, because Archicad did not keep its scaled transformation; it was put back as it was.");
        }
    }
    return GS::Optional<GS::UniString> ();
}

GS::ObjectState ScaleElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    const GS::ObjectState* centerObject = parameters.Get ("center");
    if (centerObject == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "center is missing.");
    }
    const API_Coord center = Get2DCoordinateFromObjectState (*centerObject);

    double factor = 0.0;
    if (!parameters.Get ("factor", factor) || factor <= 0.0) {
        return CreateErrorResponse (APIERR_BADPARS, "factor must be a number greater than 0.");
    }

    double factorY = factor;
    if (parameters.Contains ("factorY")) {
        parameters.Get ("factorY", factorY);
        if (factorY <= 0.0) {
            return CreateErrorResponse (APIERR_BADPARS, "factorY must be a number greater than 0.");
        }
        if (std::abs (factorY - factor) > 1e-9) {
            return CreateErrorResponse (APIERR_BADPARS, "Archicad's Resize scales X and Y by one ratio, so factorY must be the same as factor. Scaling by different factors in X and Y is not supported.");
        }
    }

    double factorZ = 1.0;
    if (parameters.Contains ("factorZ")) {
        parameters.Get ("factorZ", factorZ);
        if (factorZ <= 0.0) {
            return CreateErrorResponse (APIERR_BADPARS, "factorZ must be a number greater than 0.");
        }
    }
    const bool scalesZ = std::abs (factorZ - 1.0) > 1e-9;

    GS::Optional<double> centerZ;
    if (parameters.Contains ("centerZ")) {
        double value = 0.0;
        parameters.Get ("centerZ", value);
        centerZ = value;
    }

    // Resize scales around begC by a ratio given as a reference vector (endC - begC) and its
    // scaled image (endC2 - begC), as in the DevKit's Do_ResizeElems example (origC is unused).
    // Both vectors are on the diagonal, so the ratio of their lengths and the ratio of each of
    // their components is factor; z stays 0, so nothing is elevated.
    API_EditPars editPars = {};
    editPars.typeID = APIEdit_Resize;
    editPars.withDelete = true;
    editPars.begC = API_Coord3D { center.x, center.y, 0.0 };
    editPars.endC = API_Coord3D { center.x + 1.0, center.y + 1.0, 0.0 };
    editPars.endC2 = API_Coord3D { center.x + factor, center.y + factor, 0.0 };

    const bool isIdentity = std::abs (factor - 1.0) < 1e-9;

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ElementChangeReporter changeReporter;

    CallUndoableCommand ("Scale Elements",[&]() -> GSErrCode {
        GS::HashSet<API_Guid> seen;
        for (const GS::ObjectState& element : elements) {
            const GS::ObjectState* elementId = element.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            const API_Guid elemGuid = GetGuidFromObjectState (*elementId);
            if (seen.Contains (elemGuid)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "The element was not scaled again, because it is given more than once."));
                continue;
            }
            seen.Add (elemGuid);

            const GS::Optional<GS::ObjectState> notEditableResult = GetFailedExecutionResultIfNotEditable (elemGuid, "scaled");
            if (notEditableResult.HasValue ()) {
                executionResults (*notEditableResult);
                continue;
            }

            API_Elem_Head elemHead = {};
            if (!LoadElementHeaderByGuid (elemGuid, elemHead)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "Element does not exist."));
                continue;
            }

            const API_ElemTypeID typeId = GetElemTypeId (elemHead);
            if (typeId == API_MorphID) {
                if (isIdentity && !scalesZ) {
                    executionResults (CreateSuccessfulExecutionResult ());
                    continue;
                }
                changeReporter.Add (elemGuid);
                const GS::Optional<GS::UniString> morphError = ScaleMorph (elemGuid, center, factor, factorZ, centerZ);
                if (morphError.HasValue ()) {
                    executionResults (CreateFailedExecutionResult (APIERR_GENERAL, morphError.Get ()));
                } else {
                    changeReporter.MarkChanged (elemGuid);
                    executionResults (CreateSuccessfulExecutionResult ());
                }
                continue;
            }

            if (!IsScalableType (typeId)) {
                executionResults (CreateFailedExecutionResult (APIERR_NOTSUPPORTED,
                    GS::UniString::Printf ("The element was not scaled, because elements of type %T are not supported.", GetElementTypeNonLocalizedName (typeId).ToPrintf ())));
                continue;
            }

            if (scalesZ) {
                executionResults (CreateFailedExecutionResult (APIERR_NOTSUPPORTED,
                    GS::UniString::Printf ("The element was not scaled, because only morphs are scaled in Z (factorZ), not elements of type %T.", GetElementTypeNonLocalizedName (typeId).ToPrintf ())));
                continue;
            }

            if (isIdentity) {
                executionResults (CreateSuccessfulExecutionResult ());
                continue;
            }

            // Resize scales a beam's absolute elevation by the factor too (#2566), while walls,
            // columns and slabs keep theirs, so the beam's level is read here and restored below.
            API_Element beamBefore = {};
            if (typeId == API_BeamID) {
                beamBefore.header.guid = elemGuid;
                if (ACAPI_Element_Get (&beamBefore) != NoError) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADID, "Failed to read the beam before scaling it."));
                    continue;
                }
            }

            changeReporter.Add (elemGuid);
            GS::Array<API_Neig> elementsToEdit = { API_Neig (elemGuid) };
            GSErrCode err = ACAPI_Element_Edit (&elementsToEdit, editPars);
            if (err == NoError && typeId == API_BeamID) {
                API_Element beamAfter = {};
                beamAfter.header.guid = elementsToEdit.IsEmpty () ? elemGuid : elementsToEdit[0].guid;
                err = ACAPI_Element_Get (&beamAfter);
                if (err == NoError && (beamAfter.header.floorInd != beamBefore.header.floorInd || std::abs (beamAfter.beam.level - beamBefore.beam.level) > 1e-9)) {
                    API_Element mask = {};
                    ACAPI_ELEMENT_MASK_CLEAR (mask);
                    beamAfter.header.floorInd = beamBefore.header.floorInd;
                    beamAfter.beam.level = beamBefore.beam.level;
                    ACAPI_ELEMENT_MASK_SET (mask, API_Elem_Head, floorInd);
                    ACAPI_ELEMENT_MASK_SET (mask, API_BeamType, level);
                    err = ACAPI_Element_Change (&beamAfter, &mask, nullptr, 0, true);
                }
            }
            if (err != NoError) {
                const GS::UniString errorMsg = GS::UniString::Printf ("Failed to scale element with guid %T!", APIGuidToString (elemGuid).ToPrintf ());
                executionResults (CreateFailedExecutionResult (err, errorMsg));
            } else {
                changeReporter.MarkChanged (elemGuid);
                executionResults (CreateSuccessfulExecutionResult ());
            }
        }

        return NoError;
    });

    changeReporter.Report ();

    return response;
}

FilterElementsCommand::FilterElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String FilterElementsCommand::GetName () const
{
    return "FilterElements";
}

GS::Optional<GS::UniString> FilterElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            },
            "filters": {
                "type": "array",
                "description": "Optional. Archicad's own flag filters. An element is kept only when it fulfills all of them.",
                "items": {
                    "$ref": "#/ElementFilter"
                },
                "minItems": 1
            },
            "layerIndices": {
                "type": "array",
                "description": "Optional. An element is kept only when it is on one of these layers (the layerIndex field of GetDetailsOfElements).",
                "items": {
                    "type": "integer"
                },
                "minItems": 1
            },
            "floorIndices": {
                "type": "array",
                "description": "Optional. An element is kept only when its home story is one of these (the floorIndex field of GetDetailsOfElements).",
                "items": {
                    "type": "integer"
                },
                "minItems": 1
            },
            "elementTypes": {
                "type": "array",
                "description": "Optional. An element is kept only when its type is one of these.",
                "items": {
                    "$ref": "#/ElementType"
                },
                "minItems": 1
            },
            "fromHotlink": {
                "type": "boolean",
                "description": "Optional. true keeps only the elements that came in through a placed hotlink (they are read-only), false only the project's own elements."
            },
            "hotlinkIds": {
                "type": "array",
                "description": "Optional. An element is kept only when it came in through one of these placed hotlink instances (the hotlinkId field of GetDetailsOfElements, elements of type Hotlink).",
                "items": {
                    "$ref": "#/ElementId"
                },
                "minItems": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> FilterElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            },
            "cancelled": {
                "$ref": "#/CancelledFlag"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::ObjectState FilterElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::Array<GS::UniString> filters;
    parameters.Get ("filters", filters);

    API_ElemFilterFlags filterFlags = APIFilt_None;
    for (const GS::UniString& filter : filters) {
        filterFlags |= ConvertFilterStringToFlag (filter);
    }
    if (!filters.IsEmpty () && filterFlags == APIFilt_None) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing filters!");
    }

    GS::Array<Int32> layerIndices;
    parameters.Get ("layerIndices", layerIndices);

    GS::Array<Int32> floorIndices;
    parameters.Get ("floorIndices", floorIndices);

    GS::Array<GS::UniString> elementTypeStrs;
    parameters.Get ("elementTypes", elementTypeStrs);
    GS::Array<API_ElemTypeID> elementTypes;
    for (const GS::UniString& elementTypeStr : elementTypeStrs) {
        const API_ElemTypeID elementType = GetElementTypeFromNonLocalizedName (elementTypeStr);
        if (elementType == API_ZombieElemID) {
            return CreateErrorResponse (APIERR_BADPARS,
                GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ()));
        }
        elementTypes.Push (elementType);
    }

    bool fromHotlink = false;
    const bool checkFromHotlink = parameters.Get ("fromHotlink", fromHotlink);

    GS::Array<GS::ObjectState> hotlinkIdStates;
    parameters.Get ("hotlinkIds", hotlinkIdStates);
    GS::HashSet<API_Guid> hotlinkIds;
    for (const GS::ObjectState& hotlinkIdState : hotlinkIdStates) {
        hotlinkIds.Add (GetGuidFromObjectState (hotlinkIdState));
    }

    // The header based criteria (layer, home story, type, hotlink) are checked only when at least one of them is given.
    const bool checkHeader = !layerIndices.IsEmpty () || !floorIndices.IsEmpty () || !elementTypes.IsEmpty () ||
        checkFromHotlink || !hotlinkIds.IsEmpty ();
    if (filterFlags == APIFilt_None && !checkHeader) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing filters!");
    }

    GS::ObjectState response;
    const auto& filteredElements = response.AddList<GS::ObjectState> ("elements");

    CommandProgress progress ("Filtering elements", static_cast<UInt32> (elements.GetSize ()));
    UInt32 done = 0;
    for (const GS::ObjectState& element : elements) {
        if (!progress.Step (done++)) {
            break;
        }
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            continue;
        }

        const API_Guid elemGuid = GetGuidFromObjectState (*elementId);
        if (filterFlags != APIFilt_None && !ACAPI_Element_Filter (elemGuid, filterFlags)) {
            continue;
        }

        if (checkHeader) {
            API_Elem_Head elemHead = {};
            elemHead.guid = elemGuid;
            if (ACAPI_Element_GetHeader (&elemHead) != NoError) {
                continue;
            }
            if (!layerIndices.IsEmpty () && !layerIndices.Contains (GetAttributeIndex (elemHead.layer))) {
                continue;
            }
            if (!floorIndices.IsEmpty () && !floorIndices.Contains (elemHead.floorInd)) {
                continue;
            }
            if (!elementTypes.IsEmpty () && !elementTypes.Contains (GetElemTypeId (elemHead))) {
                continue;
            }
            // hotlinkGuid is the placed hotlink instance the element came in through, APINULLGuid
            // for the project's own elements (#1657).
            if (checkFromHotlink && (elemHead.hotlinkGuid != APINULLGuid) != fromHotlink) {
                continue;
            }
            if (!hotlinkIds.IsEmpty () && !hotlinkIds.Contains (elemHead.hotlinkGuid)) {
                continue;
            }
        }

        filteredElements (CreateElementIdObjectState (elemGuid));
    }

    AddCancelledField (response, progress);
    return response;
}

HighlightElementsCommand::HighlightElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String HighlightElementsCommand::GetName () const
{
    return "HighlightElements";
}

GS::Optional<GS::UniString> HighlightElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            },
            "highlightedColors": {
                "type": "array",
                "description": "A list of colors to highlight elements.",
                "items": {
                    "type": "array",
                    "description": "Color of the highlighted element as an [r, g, b, a] array. Each component must be in the 0-255 range.",
                    "items": {
                        "type": "integer"
                    },
                    "minItems": 4,
                    "maxItems": 4
                }
            },
            "wireframe3D": {
                "type": "boolean",
                "description" : "Optional parameter. Switch non highlighted elements in the 3D window to wireframe."
            },
            "nonHighlightedColor": {
                "type": "array",
                "description": "Optional parameter. Color of the non highlighted elements as an [r, g, b, a] array. Each component must be in the 0-255 range. Ignored on Archicad 25.",
                "items": {
                    "type": "integer"
                },
                "minItems": 4,
                "maxItems": 4
            }
        },
        "additionalProperties": false,
        "required": [
            "elements",
            "highlightedColors"
        ]
    })";
}

GS::Optional<GS::UniString> HighlightElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

static API_RGBAColor GetRGBAColorFromArray (const GS::Array<GS::Int32>& color)
{
    return API_RGBAColor {
        color[0] / 255.0,
        color[1] / 255.0,
        color[2] / 255.0,
        color[3] / 255.0
    };
}

static GS::Optional<API_RGBAColor> GetRGBAColorFromObjectState (const GS::ObjectState& os, const GS::String& name)
{
    GS::Array<GS::Int32> color;
    if (os.Get (name, color)) {
        return GetRGBAColorFromArray (color);
    } else {
        return {};
    }
}

GS::ObjectState HighlightElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    if (elements.IsEmpty ()) {
        ACAPI_UserInput_ClearElementHighlight ();
        // need to call redraw for changes to take effect
        ACAPI_View_Redraw ();
        return CreateSuccessfulExecutionResult ();
    }

    GS::Array<GS::Array<GS::Int32>> highlightedColors;
    parameters.Get ("highlightedColors", highlightedColors);

    if (highlightedColors.GetSize () != elements.GetSize ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "The size of 'elements' array and 'highlightedColors' array does not match.");
    }

    GS::HashTable<API_Guid, API_RGBAColor> elementsWithColors;
    for (USize i = 0; i < elements.GetSize (); ++i) {
        GS::ObjectState elementId;
        if (elements[i].Get ("elementId", elementId)) {
            const API_Guid elemGuid = GetGuidFromObjectState (elementId);
            const API_RGBAColor color = GetRGBAColorFromArray (highlightedColors[i]);
            elementsWithColors.Add (elemGuid, color);
        }
    }

    GS::Optional<bool> wireframe3D;
    bool tmp;
    if (parameters.Get ("wireframe3D", tmp)) {
        wireframe3D = tmp;
    }

    const GS::Optional<API_RGBAColor> nonHighlightedColor = GetRGBAColorFromObjectState (parameters, "nonHighlightedColor");

    ACAPI_UserInput_SetElementHighlight (elementsWithColors, wireframe3D, nonHighlightedColor);

    // need to call redraw for changes to take effect
    ACAPI_View_Redraw ();

    return CreateSuccessfulExecutionResult ();
}

static void UpdateGlobalBoundsWithPoint (API_Box3D& globalBounds, const API_Coord3D& pt)
{
    if (pt.x < globalBounds.xMin) globalBounds.xMin = pt.x;
    if (pt.x > globalBounds.xMax) globalBounds.xMax = pt.x;
    if (pt.y < globalBounds.yMin) globalBounds.yMin = pt.y;
    if (pt.y > globalBounds.yMax) globalBounds.yMax = pt.y;
    if (pt.z < globalBounds.zMin) globalBounds.zMin = pt.z;
    if (pt.z > globalBounds.zMax) globalBounds.zMax = pt.z;
}

static void InitializeEmptyBounds (API_Box3D& bounds)
{
    bounds.xMin = bounds.yMin = bounds.zMin = 1e30;
    bounds.xMax = bounds.yMax = bounds.zMax = -1e30;
}

static bool IsEmptyBounds (const API_Box3D& bounds)
{
    return bounds.xMin > bounds.xMax || bounds.yMin > bounds.yMax || bounds.zMin > bounds.zMax;
}

// Extends bounds with the solid 3D bodies of the element. foundSolidBody is only ever set to
// true here, so the same accumulator can be run over several elements in a row.
static GSErrCode AccumulateSolidBodyBounds (const API_Elem_Head& elemHead, API_Box3D& bounds, bool& foundSolidBody)
{
    API_ElemInfo3D info3D = {};
    GSErrCode err = ACAPI_ModelAccess_Get3DInfo (elemHead, &info3D);
    if (err != NoError) {
        return err;
    }

    for (Int32 iBody = info3D.fbody; iBody <= info3D.lbody; ++iBody) {
        API_Component3D bodyComp = {};
        bodyComp.header.typeID = API_BodyID;
        bodyComp.header.index = iBody;

        if (ACAPI_ModelAccess_GetComponent (&bodyComp) != NoError) continue;

        if (bodyComp.body.nPgon == 0) { // Skip non-solid bodies
            continue;
        }

        foundSolidBody = true;

        // body.xmin..zmax is the body's bounding box in world coordinates: measured on a
        // live model it equals the min/max of the body's vertices *after* they are
        // transformed by body.tranmat. Applying tranmat to it again adds the placement a
        // second time, which is what made a stair report twice its height (#563). It went
        // unnoticed for Roofs and Zones only because their tranmat is the identity.
        UpdateGlobalBoundsWithPoint (bounds, API_Coord3D { bodyComp.body.xmin, bodyComp.body.ymin, bodyComp.body.zmin });
        UpdateGlobalBoundsWithPoint (bounds, API_Coord3D { bodyComp.body.xmax, bodyComp.body.ymax, bodyComp.body.zmax });
    }

    return NoError;
}

static GSErrCode CalculateSolidBodyBounds (const API_Elem_Head& elemHead, API_Box3D& outBounds)
{
    InitializeEmptyBounds (outBounds);

    bool foundSolidBody = false;
    GSErrCode err = AccumulateSolidBodyBounds (elemHead, outBounds, foundSolidBody);
    if (err != NoError) {
        return err;
    }

    if (!foundSolidBody) {
        return APIERR_GENERAL;
    }

    return NoError;
}

#ifdef ServerMainVers_2800
// Widens bounds by the solid bodies of an external element (an MEP element). A routing element and
// a routing segment have no body of their own: the rigid segments, elbows and transitions under
// them carry the 3D model. ACAPI_Element_CalcBounds gives such elements only their plan box, at z 0.
static void AccumulateExternalElementBounds (const API_Guid& elemGuid, API_Box3D& bounds, bool& foundSolidBody)
{
    std::vector<API_Guid> bodyGuids = GetMEPRouteBodyPartGuids (elemGuid);
    bodyGuids.push_back (elemGuid);
    for (const API_Guid& bodyGuid : bodyGuids) {
        API_Elem_Head bodyHead = {};
        bodyHead.guid = bodyGuid;
        if (ACAPI_Element_GetHeader (&bodyHead) == NoError) {
            AccumulateSolidBodyBounds (bodyHead, bounds, foundSolidBody);
        }
    }
}
#endif

#ifdef ServerMainVers_2900
static API_Coord3D TransformBodyVertex (const API_Tranmat& tranmat, double x, double y, double z);

// Widens [extentMin, extentMax] to the extent of the element's solid bodies along `direction`, measured
// from `origin`: unlike their bounding box, the vertices give the thickness of a diagonal wall.
static void AccumulateSolidBodyExtent (const API_Elem_Head& elemHead, const API_Coord3D& origin, const API_Vector3D& direction, double& extentMin, double& extentMax, bool& foundSolidBody)
{
    API_ElemInfo3D info3D = {};
    if (ACAPI_ModelAccess_Get3DInfo (elemHead, &info3D) != NoError) {
        return;
    }

    for (Int32 iBody = info3D.fbody; iBody <= info3D.lbody; ++iBody) {
        API_Component3D component = {};
        component.header.typeID = API_BodyID;
        component.header.index = iBody;
        if (ACAPI_ModelAccess_GetComponent (&component) != NoError || component.body.nPgon == 0) {
            continue;
        }

        const API_BodyType body = component.body;
        for (Int32 iVert = 1; iVert <= body.nVert; ++iVert) {
            component.header.typeID = API_VertID;
            component.header.index = iVert;
            if (ACAPI_ModelAccess_GetComponent (&component) != NoError) {
                continue;
            }
            const API_Coord3D vertex = TransformBodyVertex (body.tranmat, component.vert.x, component.vert.y, component.vert.z);
            const double t = (vertex.x - origin.x) * direction.x + (vertex.y - origin.y) * direction.y + (vertex.z - origin.z) * direction.z;
            extentMin = std::min (extentMin, t);
            extentMax = std::max (extentMax, t);
            foundSolidBody = true;
        }
    }
}

// An Opening element only cuts other elements, and ACAPI_Element_CalcBounds answers with
// zMin == zMax == 0 for it. So the bounds are those of the
// opening's outline extruded along its extrusion direction. An extrusion that is infinite at one or
// both ends is limited to the extent of the solid bodies of the elements the opening cuts, and the
// box to their bounding box, since the opening has no effect beyond them.
static GSErrCode CalculateOpeningBounds (const API_Guid& openingGuid, API_Box3D& outBounds)
{
    OpeningExtrusionBody body;
    GSErrCode err = GetOpeningExtrusionBody (openingGuid, body);
    if (err != NoError) {
        return err;
    }

    const API_Coord3D& anchor = body.anchorPoint;
    const API_Vector3D& e = body.extrusionDirection;
    const bool isInfinite = std::isinf (body.extrusionStart) || std::isinf (body.extrusionEnd);
    API_Box3D cutBounds = {};
    if (isInfinite) {
        InitializeEmptyBounds (cutBounds);
        double cutStart = std::numeric_limits<double>::infinity ();
        double cutEnd = -cutStart;
        bool foundSolidBody = false;
        for (const API_Guid& cutElementGuid : body.cutElements) {
            API_Elem_Head cutElemHead = {};
            cutElemHead.guid = cutElementGuid;
            if (ACAPI_Element_GetHeader (&cutElemHead) == NoError) {
                AccumulateSolidBodyBounds (cutElemHead, cutBounds, foundSolidBody);
                AccumulateSolidBodyExtent (cutElemHead, anchor, e, cutStart, cutEnd, foundSolidBody);
            }
        }
        if (!foundSolidBody) {
            return APIERR_GENERAL;
        }
        body.extrusionStart = std::max (body.extrusionStart, cutStart);
        body.extrusionEnd = std::min (body.extrusionEnd, cutEnd);
        if (body.extrusionStart > body.extrusionEnd) {
            return APIERR_GENERAL;
        }
    }

    InitializeEmptyBounds (outBounds);
    for (const double u : { body.profileXMin, body.profileXMax }) {
        for (const double v : { body.profileYMin, body.profileYMax }) {
            for (const double t : { body.extrusionStart, body.extrusionEnd }) {
                UpdateGlobalBoundsWithPoint (outBounds, API_Coord3D {
                    anchor.x + u * body.xAxis.x + v * body.yAxis.x + t * e.x,
                    anchor.y + u * body.xAxis.y + v * body.yAxis.y + t * e.y,
                    anchor.z + u * body.xAxis.z + v * body.yAxis.z + t * e.z
                });
            }
        }
    }

    if (isInfinite) {
        outBounds.xMin = std::max (outBounds.xMin, cutBounds.xMin);
        outBounds.yMin = std::max (outBounds.yMin, cutBounds.yMin);
        outBounds.zMin = std::max (outBounds.zMin, cutBounds.zMin);
        outBounds.xMax = std::min (outBounds.xMax, cutBounds.xMax);
        outBounds.yMax = std::min (outBounds.yMax, cutBounds.yMax);
        outBounds.zMax = std::min (outBounds.zMax, cutBounds.zMax);
        if (outBounds.xMin > outBounds.xMax || outBounds.yMin > outBounds.yMax || outBounds.zMin > outBounds.zMax) {
            return APIERR_GENERAL;
        }
    }
    return NoError;
}
#endif

template<typename APIElemType>
static void AccumulateSubelementBounds (APIElemType* subelemArray, API_Box3D& bounds, bool& foundSolidBody)
{
    if (subelemArray == nullptr) {
        return;
    }

    const GSSize nSubelements = BMGetPtrSize (reinterpret_cast<GSPtr>(subelemArray)) / sizeof (APIElemType);
    for (GSIndex i = 0; i < nSubelements; ++i) {
        AccumulateSolidBodyBounds (subelemArray[i].head, bounds, foundSolidBody);
    }
}

// A Stair carries its 3D geometry in its subelements (risers, treads and structures), so neither
// ACAPI_Element_CalcBounds nor the 3D model of the Stair element itself gives back the vertical
// extent of the flight - both answer with zMin == zMax == 0 (#563). The bounds are the union of
// the solid bodies of the Stair and of all of its subelements.
static GSErrCode CalculateStairBounds (const API_Elem_Head& stairElemHead, API_Box3D& outBounds)
{
    InitializeEmptyBounds (outBounds);

    bool foundSolidBody = false;
    AccumulateSolidBodyBounds (stairElemHead, outBounds, foundSolidBody);

    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (stairElemHead.guid, &memo, APIMemoMask_All) == NoError) {
        AccumulateSubelementBounds (memo.stairRisers, outBounds, foundSolidBody);
        AccumulateSubelementBounds (memo.stairTreads, outBounds, foundSolidBody);
        AccumulateSubelementBounds (memo.stairStructures, outBounds, foundSolidBody);
    }

    if (!foundSolidBody) {
        return APIERR_GENERAL;
    }

    return NoError;
}

// A Railing, like a Stair, carries its 3D geometry in its subelements (posts, balusters, panels,
// rails and their ends and connections), and ACAPI_Element_CalcBounds answers with
// zMin == zMax == 0 for it (#1868). The bounds are the union of the solid bodies of the Railing
// and of the same subelements Get3DGeometryOfElements collects for it.
static GSErrCode CalculateRailingBounds (const API_Elem_Head& railingElemHead, API_Box3D& outBounds)
{
    InitializeEmptyBounds (outBounds);

    bool foundSolidBody = false;
    AccumulateSolidBodyBounds (railingElemHead, outBounds, foundSolidBody);

    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (railingElemHead.guid, &memo, APIMemoMask_All) == NoError) {
        AccumulateSubelementBounds (memo.railingPosts, outBounds, foundSolidBody);
        AccumulateSubelementBounds (memo.railingInnerPosts, outBounds, foundSolidBody);
        AccumulateSubelementBounds (memo.railingBalusters, outBounds, foundSolidBody);
        AccumulateSubelementBounds (memo.railingPanels, outBounds, foundSolidBody);
        AccumulateSubelementBounds (memo.railingRails, outBounds, foundSolidBody);
        AccumulateSubelementBounds (memo.railingToprails, outBounds, foundSolidBody);
        AccumulateSubelementBounds (memo.railingHandrails, outBounds, foundSolidBody);
        AccumulateSubelementBounds (memo.railingRailEnds, outBounds, foundSolidBody);
        AccumulateSubelementBounds (memo.railingToprailEnds, outBounds, foundSolidBody);
        AccumulateSubelementBounds (memo.railingHandrailEnds, outBounds, foundSolidBody);
        AccumulateSubelementBounds (memo.railingRailConnections, outBounds, foundSolidBody);
        AccumulateSubelementBounds (memo.railingToprailConnections, outBounds, foundSolidBody);
        AccumulateSubelementBounds (memo.railingHandrailConnections, outBounds, foundSolidBody);
    }

    if (!foundSolidBody) {
        return APIERR_GENERAL;
    }

    return NoError;
}

// ACAPI_Element_CalcBounds only finds elements of the current database, and the 3D model of a
// Slab, Zone or Roof can't be read while a layout or a section is the current database. So the
// current database is switched to the one that contains the element (the floor plan for model
// elements; a layout, a master layout, a worksheet, a section ... for 2D elements), and the
// starting database is put back after the last element.
static GSErrCode ChangeToContainingDatabase (const API_Guid& elemGuid, API_DatabaseInfo& currentDatabase)
{
    API_DatabaseInfo elemDatabase = {};
    GSErrCode err = ACAPI_Database_GetContainingDatabase (&elemGuid, &elemDatabase);
    if (err != NoError) {
        return err;
    }

    const DatabaseIdResolver& resolver = DatabaseIdResolver::Instance ();
    if (resolver.GetIdOfDatabase (elemDatabase) == resolver.GetIdOfDatabase (currentDatabase)) {
        return NoError;
    }

    err = ACAPI_Window_GetDatabaseInfo (&elemDatabase);
    if (err != NoError) {
        return err;
    }
    err = ACAPI_Database_ChangeCurrentDatabase (&elemDatabase);
    if (err != NoError) {
        return err;
    }
    currentDatabase = elemDatabase;
    return NoError;
}

Get3DBoundingBoxesCommand::Get3DBoundingBoxesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String Get3DBoundingBoxesCommand::GetName () const
{
    return "Get3DBoundingBoxes";
}

GS::Optional<GS::UniString> Get3DBoundingBoxesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> Get3DBoundingBoxesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
            "properties": {
            "boundingBoxes3D": {
                "$ref": "#/BoundingBoxes3D"
            },
            "cancelled": {
                "$ref": "#/CancelledFlag"
            }
        },
        "additionalProperties": false,
        "required": [
            "boundingBoxes3D"
        ]
    })";
}

GS::ObjectState Get3DBoundingBoxesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    API_DatabaseInfo startingDatabase = {};
    GSErrCode err = ACAPI_Database_GetCurrentDatabase (&startingDatabase);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the current database.");
    }
    API_DatabaseInfo currentDatabase = startingDatabase;
    const GS::OnExit restoreDatabase ([&] () { ACAPI_Database_ChangeCurrentDatabase (&startingDatabase); });

    GS::ObjectState response;
    const auto& boundingBoxes3D = response.AddList<GS::ObjectState> ("boundingBoxes3D");

    CommandProgress progress ("3D bounding boxes", static_cast<UInt32> (elements.GetSize ()));
    UInt32 done = 0;
    for (const GS::ObjectState& element : elements) {
        if (!progress.Step (done++)) {
            break;
        }
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            boundingBoxes3D (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        err = ChangeToContainingDatabase (elemHead.guid, currentDatabase);
        if (err != NoError) {
            boundingBoxes3D (CreateErrorResponse (err, err == APIERR_BADID ? "Failed to find element in Archicad" : "Failed to switch to the database of the element"));
            continue;
        }
        err = ACAPI_Element_GetHeader (&elemHead);
        if (err != NoError) {
            boundingBoxes3D (CreateErrorResponse (err, "Failed to find element in Archicad"));
            continue;
        }
        const API_ElemTypeID typeID = GetElemTypeId (elemHead);

        API_Box3D box3D = {};
        if (typeID == API_RoofID || typeID == API_ZoneID || typeID == API_SlabID) {
            // The Slab is routed here to avoid a crash, not for precision: for a Slab,
            // ACAPI_Element_CalcBounds goes through Archicad's 2D bound calculation, which
            // dereferences the current window's draw environment - null when the slab is not
            // drawn in that window (another story is displayed, its layer is hidden, or a
            // non-floor-plan window is active), so Archicad dies with a SIGSEGV instead of
            // returning an error (#686). Deliberately no CalcBounds fallback for the Slab:
            // the situations that leave it without a solid body are the very ones in which
            // CalcBounds crashes.
            InitializeEmptyBounds (box3D);
            bool foundSolidBody = false;
            err = AccumulateSolidBodyBounds (elemHead, box3D, foundSolidBody);
            if (err == NoError && !foundSolidBody) {
                // Archicad's 3D model of the element is there but holds no solid body: a trim can
                // remove the whole body, e.g. of an in-place copy trimmed like its original (#3088).
                boundingBoxes3D (CreateErrorResponse (APIERR_GENERAL, "Archicad's 3D model of the element has no solid body (it may be trimmed away entirely), so there is no 3D bounding box"));
                continue;
            }
        } else if (typeID == API_WallID || typeID == API_ObjectID || typeID == API_LampID) {
            // ACAPI_Element_CalcBounds measures a Wall along its reference line, so it leaves
            // out what the wall connections add: at an L or T corner the 3D body reaches up to
            // half the wall thickness beyond the end of the reference line. An Object or Lamp
            // may build a body of another size than its A, B and height from its 3D script
            // (#3928). The solid bodies give the element as the 3D model shows it. One without
            // a solid body (e.g. filtered out of the 3D model) keeps the old answer.
            err = CalculateSolidBodyBounds (elemHead, box3D);
            if (err != NoError) {
                err = ACAPI_Element_CalcBounds (&elemHead, &box3D);
            }
        } else if (typeID == API_StairID) {
            err = CalculateStairBounds (elemHead, box3D);
            if (err != NoError) {
                // The Stair has no solid body at all - for example it is filtered out of the 3D
                // model - so fall back to the old answer instead of failing the whole element.
                err = ACAPI_Element_CalcBounds (&elemHead, &box3D);
            }
        } else if (typeID == API_RailingID) {
            err = CalculateRailingBounds (elemHead, box3D);
            if (err != NoError) {
                // No solid body at all (e.g. the Railing is filtered out of the 3D model): the old answer.
                err = ACAPI_Element_CalcBounds (&elemHead, &box3D);
            }
        } else if (typeID == API_RiserID || typeID == API_TreadID || typeID == API_StairStructureID) {
            // A riser, tread or structure of a Stair carries the 3D body CalculateStairBounds
            // unions for the Stair, so it is read from its solid bodies the same way (#823);
            // ACAPI_Element_CalcBounds stays the fallback when it has none.
            err = CalculateSolidBodyBounds (elemHead, box3D);
            if (err != NoError) {
                err = ACAPI_Element_CalcBounds (&elemHead, &box3D);
            }
#ifdef ServerMainVers_2900
        } else if (typeID == API_OpeningID) {
            err = CalculateOpeningBounds (elemHead.guid, box3D);
#endif
#ifdef ServerMainVers_2800
        } else if (typeID == API_ExternalElemID) {
            InitializeEmptyBounds (box3D);
            bool foundSolidBody = false;
            AccumulateExternalElementBounds (elemHead.guid, box3D, foundSolidBody);
            if (!foundSolidBody) {
                // No solid body in the 3D model (e.g. filtered out of it): the plan box, as before.
                err = ACAPI_Element_CalcBounds (&elemHead, &box3D);
            }
#endif
        } else {
            err = ACAPI_Element_CalcBounds (&elemHead, &box3D);
        }
        if (err != NoError) {
            boundingBoxes3D (CreateErrorResponse (err, "Failed to get the 3D bounding box"));
            continue;
        }
        if (IsEmptyBounds (box3D)) {
            // ACAPI_Element_CalcBounds succeeds with an empty, inverted box (min 1e35, max -1e35)
            // for an element that has no 3D geometry of its own, e.g. a Stair tread whose 3D model
            // cannot be read (#1567). That is no bounding box, so it is reported as an error.
            boundingBoxes3D (CreateErrorResponse (APIERR_GENERAL, "The element has no 3D geometry to get the bounding box of"));
            continue;
        }

        GS::ObjectState boundingBox3D ("xMin", box3D.xMin,
                                       "xMax", box3D.xMax,
                                       "yMin", box3D.yMin,
                                       "yMax", box3D.yMax,
                                       "zMin", box3D.zMin,
                                       "zMax", box3D.zMax);
        boundingBoxes3D (GS::ObjectState ("boundingBox3D", boundingBox3D));
    }

    AddCancelledField (response, progress);
    return response;
}

// The plan box of an element of the current database, as Get2DBoundingBoxes reports it. The box
// can be empty (see IsEmptyBounds) for an element without geometry.
static GSErrCode Calculate2DBounds (API_Elem_Head& elemHead, API_Box3D& outBounds)
{
    if (GetElemTypeId (elemHead) == API_SlabID) {
        // ACAPI_Element_CalcBounds crashes Archicad for a Slab that is not drawn in the current
        // window (#686, see Get3DBoundingBoxes), so its box is the plan view of its 3D body.
        return CalculateSolidBodyBounds (elemHead, outBounds);
    }
    return ACAPI_Element_CalcBounds (&elemHead, &outBounds);
}

Get2DBoundingBoxesCommand::Get2DBoundingBoxesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String Get2DBoundingBoxesCommand::GetName () const
{
    return "Get2DBoundingBoxes";
}

GS::Optional<GS::UniString> Get2DBoundingBoxesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> Get2DBoundingBoxesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
            "properties": {
            "boundingBoxes2D": {
                "$ref": "#/BoundingBoxes2D"
            },
            "cancelled": {
                "$ref": "#/CancelledFlag"
            }
        },
        "additionalProperties": false,
        "required": [
            "boundingBoxes2D"
        ]
    })";
}

GS::ObjectState Get2DBoundingBoxesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    API_DatabaseInfo startingDatabase = {};
    GSErrCode err = ACAPI_Database_GetCurrentDatabase (&startingDatabase);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the current database.");
    }
    API_DatabaseInfo currentDatabase = startingDatabase;
    const GS::OnExit restoreDatabase ([&] () { ACAPI_Database_ChangeCurrentDatabase (&startingDatabase); });

    GS::ObjectState response;
    const auto& boundingBoxes2D = response.AddList<GS::ObjectState> ("boundingBoxes2D");

    CommandProgress progress ("2D bounding boxes", static_cast<UInt32> (elements.GetSize ()));
    UInt32 done = 0;
    for (const GS::ObjectState& element : elements) {
        if (!progress.Step (done++)) {
            break;
        }
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            boundingBoxes2D (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        err = ChangeToContainingDatabase (elemHead.guid, currentDatabase);
        if (err != NoError) {
            boundingBoxes2D (CreateErrorResponse (err, err == APIERR_BADID ? "Failed to find element in Archicad" : "Failed to switch to the database of the element"));
            continue;
        }
        err = ACAPI_Element_GetHeader (&elemHead);
        if (err != NoError) {
            boundingBoxes2D (CreateErrorResponse (err, "Failed to find element in Archicad"));
            continue;
        }

        API_Box3D box3D = {};
        err = Calculate2DBounds (elemHead, box3D);
        if (err != NoError) {
            boundingBoxes2D (CreateErrorResponse (err, "Failed to get the 2D bounding box"));
            continue;
        }
        if (IsEmptyBounds (box3D)) {
            boundingBoxes2D (CreateErrorResponse (APIERR_GENERAL, "The element has no geometry to get the bounding box of"));
            continue;
        }

        GS::ObjectState boundingBox2D ("xMin", box3D.xMin,
                                       "yMin", box3D.yMin,
                                       "xMax", box3D.xMax,
                                       "yMax", box3D.yMax);
        boundingBoxes2D (GS::ObjectState ("boundingBox2D", boundingBox2D));
    }

    AddCancelledField (response, progress);
    return response;
}

// The types AlignElements and DistributeElements move (#2188): those that stand on their own
// in the plan and are moved as a whole by the drag MoveElements uses. Hosted elements (doors,
// windows, skylights, openings) only slide along their host, subelements (curtain wall, stair
// and railing parts) belong to their parent, and dimensions and labels follow what they are
// attached to, so they are refused rather than moved by an amount that does not align them.
static bool IsArrangeableType (API_ElemTypeID typeId)
{
    switch (typeId) {
        case API_WallID:
        case API_ColumnID:
        case API_BeamID:
        case API_SlabID:
        case API_RoofID:
        case API_ShellID:
        case API_MorphID:
        case API_MeshID:
        case API_ZoneID:
        case API_ObjectID:
        case API_LampID:
        case API_StairID:
        case API_RailingID:
        case API_CurtainWallID:
        case API_LineID:
        case API_PolyLineID:
        case API_ArcID:
        case API_CircleID:
        case API_SplineID:
        case API_HatchID:
        case API_TextID:
        case API_HotspotID:
            return true;
        default:
            return false;
    }
}

// A move shorter than this (in meters) is no move: the element is already in place.
static constexpr double ArrangeTolerance = 1e-6;

struct ElementToArrange {
    API_Guid guid = APINULLGuid;
    API_Box3D bounds = {};
    API_Vector3D moveVector = {};
    GS::Optional<GS::ObjectState> failedResult;
};

// Reads the elements of AlignElements or DistributeElements with their plan boxes, in input
// order. An element that cannot be arranged gets its failed execution result instead: a missing
// elementId, an element given twice, one that cannot be edited, an unsupported type or one
// without a box. operation is the past participle of the edit ("aligned").
static GS::Array<ElementToArrange> GetElementsToArrange (const GS::Array<GS::ObjectState>& elements, const char* operation)
{
    GS::Array<ElementToArrange> result;
    GS::HashSet<API_Guid> seen;
    for (const GS::ObjectState& element : elements) {
        ElementToArrange item;
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            item.failedResult = CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing");
            result.Push (item);
            continue;
        }

        item.guid = GetGuidFromObjectState (*elementId);
        if (seen.Contains (item.guid)) {
            item.failedResult = CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString::Printf ("The element was not %s again, because it is given more than once.", operation));
            result.Push (item);
            continue;
        }
        seen.Add (item.guid);

        item.failedResult = GetFailedExecutionResultIfNotEditable (item.guid, operation);
        if (item.failedResult.HasValue ()) {
            result.Push (item);
            continue;
        }

        API_Elem_Head elemHead = {};
        if (!LoadElementHeaderByGuid (item.guid, elemHead)) {
            item.failedResult = CreateFailedExecutionResult (APIERR_BADID, "Element does not exist.");
            result.Push (item);
            continue;
        }

        const API_ElemTypeID typeId = GetElemTypeId (elemHead);
        if (!IsArrangeableType (typeId)) {
            item.failedResult = CreateFailedExecutionResult (APIERR_NOTSUPPORTED,
                GS::UniString::Printf ("The element was not %s, because elements of type %T are not supported.", operation, GetElementTypeNonLocalizedName (typeId).ToPrintf ()));
            result.Push (item);
            continue;
        }

        if (Calculate2DBounds (elemHead, item.bounds) != NoError || IsEmptyBounds (item.bounds)) {
            item.failedResult = CreateFailedExecutionResult (APIERR_GENERAL,
                GS::UniString::Printf ("The element was not %s, because its bounding box could not be calculated.", operation));
        }
        result.Push (item);
    }
    return result;
}

// Moves each element by its moveVector with the drag MoveElements uses, all in one undo step,
// and returns one execution result per element in input order. An element whose move is shorter
// than ArrangeTolerance is already in place and is not edited.
static GS::ObjectState MoveArrangedElements (const GS::Array<ElementToArrange>& items, const char* undoStepName)
{
    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ElementChangeReporter changeReporter;

    CallUndoableCommand (undoStepName, [&]() -> GSErrCode {
        for (const ElementToArrange& item : items) {
            if (item.failedResult.HasValue ()) {
                executionResults (*item.failedResult);
                continue;
            }

            if (std::abs (item.moveVector.x) < ArrangeTolerance && std::abs (item.moveVector.y) < ArrangeTolerance) {
                executionResults (CreateSuccessfulExecutionResult ());
                continue;
            }

            changeReporter.Add (item.guid);
            const GSErrCode err = MoveElement (item.guid, item.moveVector, false);
            if (err != NoError) {
                const GS::UniString errorMsg = GS::UniString::Printf ("Failed to move element with guid %T!", APIGuidToString (item.guid).ToPrintf ());
                executionResults (CreateFailedExecutionResult (err, errorMsg));
            } else {
                changeReporter.MarkChanged (item.guid);
                executionResults (CreateSuccessfulExecutionResult ());
            }
        }

        return NoError;
    });

    changeReporter.Report ();

    return response;
}

AlignElementsCommand::AlignElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String AlignElementsCommand::GetName () const
{
    return "AlignElements";
}

GS::Optional<GS::UniString> AlignElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements to align: Wall, Column, Beam, Slab, Roof, Shell, Morph, Mesh, Zone, Object, Lamp, Stair, Railing, CurtainWall, Line, PolyLine, Arc, Circle, Spline, Hatch, Text or Hotspot, in the current database."
            },
            "alignTo": {
                "type": "string",
                "enum": ["left", "right", "top", "bottom", "centerX", "centerY"],
                "description": "The edge of the plan bounding boxes to align: left (smallest X), right (largest X), bottom (smallest Y), top (largest Y), centerX (the middle in X, so the elements line up on one vertical line) or centerY (the middle in Y, on one horizontal line)."
            },
            "reference": {
                "$ref": "#/ElementId",
                "description": "Optional element to align to; it is not moved itself. Without it the elements are aligned to the outermost edge of the whole set (its leftmost left edge, its topmost top edge, ...), or for centerX and centerY to the middle of the bounding box of the whole set."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements",
            "alignTo"
        ]
    })";
}

GS::Optional<GS::UniString> AlignElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState AlignElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::UniString alignTo;
    parameters.Get ("alignTo", alignTo);

    const bool alongX = (alignTo == "left" || alignTo == "right" || alignTo == "centerX");
    if (!alongX && alignTo != "top" && alignTo != "bottom" && alignTo != "centerY") {
        return CreateErrorResponse (APIERR_BADPARS, "alignTo must be one of left, right, top, bottom, centerX and centerY.");
    }

    // The coordinate of a box that is aligned: one of its edges or its middle.
    const auto alignedCoordinateOf = [&alignTo] (const API_Box3D& box) -> double {
        if (alignTo == "left") {
            return box.xMin;
        } else if (alignTo == "right") {
            return box.xMax;
        } else if (alignTo == "centerX") {
            return (box.xMin + box.xMax) / 2.0;
        } else if (alignTo == "bottom") {
            return box.yMin;
        } else if (alignTo == "top") {
            return box.yMax;
        }
        return (box.yMin + box.yMax) / 2.0;
    };

    GS::Array<ElementToArrange> items = GetElementsToArrange (elements, "aligned");

    double target = 0.0;
    if (const GS::ObjectState* referenceId = parameters.Get ("reference")) {
        API_Elem_Head referenceHead = {};
        if (!LoadElementHeaderByGuid (GetGuidFromObjectState (*referenceId), referenceHead)) {
            return CreateErrorResponse (APIERR_BADID, "The reference element does not exist.");
        }
        API_Box3D referenceBounds = {};
        if (Calculate2DBounds (referenceHead, referenceBounds) != NoError || IsEmptyBounds (referenceBounds)) {
            return CreateErrorResponse (APIERR_GENERAL, "Failed to calculate the bounding box of the reference element. It must be in the current database.");
        }
        target = alignedCoordinateOf (referenceBounds);
    } else {
        API_Box3D setBounds = {};
        InitializeEmptyBounds (setBounds);
        for (const ElementToArrange& item : items) {
            if (item.failedResult.HasValue ()) {
                continue;
            }
            setBounds.xMin = std::min (setBounds.xMin, item.bounds.xMin);
            setBounds.yMin = std::min (setBounds.yMin, item.bounds.yMin);
            setBounds.xMax = std::max (setBounds.xMax, item.bounds.xMax);
            setBounds.yMax = std::max (setBounds.yMax, item.bounds.yMax);
        }
        // With no element to align setBounds stays empty, and target is never used.
        target = alignedCoordinateOf (setBounds);
    }

    for (ElementToArrange& item : items) {
        if (item.failedResult.HasValue ()) {
            continue;
        }
        const double move = target - alignedCoordinateOf (item.bounds);
        if (alongX) {
            item.moveVector.x = move;
        } else {
            item.moveVector.y = move;
        }
    }

    return MoveArrangedElements (items, "Align Elements");
}

DistributeElementsCommand::DistributeElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DistributeElementsCommand::GetName () const
{
    return "DistributeElements";
}

GS::Optional<GS::UniString> DistributeElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "At least 3 elements to distribute: Wall, Column, Beam, Slab, Roof, Shell, Morph, Mesh, Zone, Object, Lamp, Stair, Railing, CurtainWall, Line, PolyLine, Arc, Circle, Spline, Hatch, Text or Hotspot, in the current database. Their order does not matter: they are distributed in the order of the middles of their plan bounding boxes along the direction."
            },
            "direction": {
                "type": "string",
                "enum": ["horizontal", "vertical"],
                "description": "horizontal distributes the elements along X, vertical along Y. They are not moved in the other direction."
            },
            "mode": {
                "type": "string",
                "enum": ["centers", "gaps"],
                "description": "centers makes the distances between the middles of the plan bounding boxes equal, gaps makes the empty space between neighbouring bounding boxes equal (the gap is negative, so the boxes overlap, when the elements are wider together than the space between the two outermost elements)."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements",
            "direction",
            "mode"
        ]
    })";
}

GS::Optional<GS::UniString> DistributeElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState DistributeElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);
    if (elements.GetSize () < 3) {
        return CreateErrorResponse (APIERR_BADPARS, "At least 3 elements are needed to distribute them.");
    }

    GS::UniString direction;
    parameters.Get ("direction", direction);
    if (direction != "horizontal" && direction != "vertical") {
        return CreateErrorResponse (APIERR_BADPARS, "direction must be horizontal or vertical.");
    }
    const bool alongX = (direction == "horizontal");

    GS::UniString mode;
    parameters.Get ("mode", mode);
    if (mode != "centers" && mode != "gaps") {
        return CreateErrorResponse (APIERR_BADPARS, "mode must be centers or gaps.");
    }

    const auto minOf = [alongX] (const API_Box3D& box) -> double {
        return alongX ? box.xMin : box.yMin;
    };
    const auto maxOf = [alongX] (const API_Box3D& box) -> double {
        return alongX ? box.xMax : box.yMax;
    };
    const auto centerOf = [&] (const API_Box3D& box) -> double {
        return (minOf (box) + maxOf (box)) / 2.0;
    };

    GS::Array<ElementToArrange> items = GetElementsToArrange (elements, "distributed");

    // The elements that can be moved, ordered by the middles of their boxes along the direction
    // (equal middles keep the input order). The first and the last stay where they are.
    std::vector<UIndex> order;
    for (UIndex i = 0; i < items.GetSize (); ++i) {
        if (!items[i].failedResult.HasValue ()) {
            order.push_back (i);
        }
    }
    std::stable_sort (order.begin (), order.end (), [&] (UIndex a, UIndex b) {
        return centerOf (items[a].bounds) < centerOf (items[b].bounds);
    });

    // With fewer than 3 movable elements there is nothing between the outermost ones to move.
    const size_t count = order.size ();
    if (count >= 3) {
        const ElementToArrange& first = items[order.front ()];
        const ElementToArrange& last = items[order.back ()];
        const double steps = static_cast<double> (count - 1);

        if (mode == "centers") {
            const double firstCenter = centerOf (first.bounds);
            const double step = (centerOf (last.bounds) - firstCenter) / steps;
            for (size_t k = 1; k + 1 < count; ++k) {
                ElementToArrange& item = items[order[k]];
                const double move = firstCenter + step * static_cast<double> (k) - centerOf (item.bounds);
                (alongX ? item.moveVector.x : item.moveVector.y) = move;
            }
        } else {
            double innerSizes = 0.0;
            for (size_t k = 1; k + 1 < count; ++k) {
                const API_Box3D& box = items[order[k]].bounds;
                innerSizes += maxOf (box) - minOf (box);
            }
            const double gap = (minOf (last.bounds) - maxOf (first.bounds) - innerSizes) / steps;
            double nextMin = maxOf (first.bounds) + gap;
            for (size_t k = 1; k + 1 < count; ++k) {
                ElementToArrange& item = items[order[k]];
                const double move = nextMin - minOf (item.bounds);
                (alongX ? item.moveVector.x : item.moveVector.y) = move;
                nextMin += maxOf (item.bounds) - minOf (item.bounds) + gap;
            }
        }
    }

    return MoveArrangedElements (items, "Distribute Elements");
}

GetLibPartTransformationsCommand::GetLibPartTransformationsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetLibPartTransformationsCommand::GetName () const
{
    return "GetLibPartTransformations";
}

GS::Optional<GS::UniString> GetLibPartTransformationsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetLibPartTransformationsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "transformations": {
                "type": "array",
                "description": "The placement transformation of each element, aligned with the input, or an error.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/ElementLibraryPartTransformation"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "transformations"
        ]
    })";
}

GS::ObjectState GetLibPartTransformationsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& transformations = response.AddList<GS::ObjectState> ("transformations");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            transformations (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        GSErrCode err = ACAPI_Element_GetHeader (&elemHead);
        if (err != NoError) {
            transformations (CreateErrorResponse (err, "Failed to find element in Archicad"));
            continue;
        }

        // ACAPI_Element_GetSyTran is documented for these types only, so the others are
        // rejected here instead of being passed to it.
        const API_ElemTypeID typeID = GetElemTypeId (elemHead);
        if (typeID != API_WindowID && typeID != API_DoorID && typeID != API_ObjectID &&
            typeID != API_LampID && typeID != API_ZoneID) {
            transformations (CreateErrorResponse (APIERR_BADPARS, "Invalid element type, only Window, Door, Object, Lamp and Zone are supported"));
            continue;
        }

        API_SyTran syTran = {};
        err = ACAPI_Element_GetSyTran (&elemHead, &syTran);
        if (err != NoError) {
            transformations (CreateErrorResponse (err, "Failed to get the transformation of the element"));
            continue;
        }

        GS::ObjectState transformation ("location", GS::ObjectState ("x", syTran.loc.x, "y", syTran.loc.y),
                                        "angle", syTran.angle,
                                        "xRatio", syTran.xRatio,
                                        "yRatio", syTran.yRatio);
        transformations (GS::ObjectState ("transformation", transformation));
    }

    return response;
}

GetSnapPointsOfElementsCommand::GetSnapPointsOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetSnapPointsOfElementsCommand::GetName () const
{
    return "GetSnapPointsOfElements";
}

GS::Optional<GS::UniString> GetSnapPointsOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetSnapPointsOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "snapPointsOfElements": {
                "type": "array",
                "description": "The snap points (hotspots) of each element, aligned with the input array of elements, or an error.",
                "items": {
                    "oneOf": [
                        {
                            "type": "object",
                            "properties": {
                                "snapPoints": {
                                    "type": "array",
                                    "description": "The snap points (hotspots) of the element: the points Archicad snaps to and dimensions attach to, in world coordinates (meters, absolute Z). Empty when the element has none.",
                                    "items": {
                                        "type": "object",
                                        "properties": {
                                            "coordinate": {
                                                "$ref": "#/Coordinate3D"
                                            },
                                            "neigId": {
                                                "type": "integer",
                                                "description": "Which kind of point of the element the hotspot is, as the DevKit's API_NeigID enumerator value of its neig (for example the begin or end point of a Wall's reference line, or a vertex of a Slab's polygon)."
                                            },
                                            "inIndex": {
                                                "type": "integer",
                                                "description": "Subindex of the point within its kind (API_Neig inIndex), for example the vertex index in the element's polygon."
                                            }
                                        },
                                        "additionalProperties": false,
                                        "required": [
                                            "coordinate",
                                            "neigId",
                                            "inIndex"
                                        ]
                                    }
                                }
                            },
                            "additionalProperties": false,
                            "required": [
                                "snapPoints"
                            ]
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "snapPointsOfElements"
        ]
    })";
}

GS::ObjectState GetSnapPointsOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& snapPointsOfElements = response.AddList<GS::ObjectState> ("snapPointsOfElements");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            snapPointsOfElements (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        GSErrCode err = ACAPI_Element_GetHeader (&elemHead);
        if (err != NoError) {
            snapPointsOfElements (CreateErrorResponse (err, "Failed to find element in Archicad"));
            continue;
        }

        // The hotspots are the element's neigs with their 3D position: the same points the
        // cursor snaps to on the floor plan and the dimension tool attaches to.
        // API_ElementHotspot is a GS::Pair<API_Neig, API_Coord3D>: first is the neig, second the point.
        GS::Array<API_ElementHotspot> elementHotspots;
        err = ACAPI_Element_GetHotspots (elemHead.guid, &elementHotspots);
        if (err != NoError) {
            snapPointsOfElements (CreateErrorResponse (err, "Failed to get the hotspots of the element"));
            continue;
        }

        GS::ObjectState snapPointsOfElement;
        const auto& snapPoints = snapPointsOfElement.AddList<GS::ObjectState> ("snapPoints");
        for (const API_ElementHotspot& elementHotspot : elementHotspots) {
            const API_Neig& neig = elementHotspot.first;
            const API_Coord3D& coord3D = elementHotspot.second;
            GS::ObjectState hotspot;
            hotspot.Add ("coordinate", Create3DCoordinateObjectState (coord3D));
            hotspot.Add ("neigId", static_cast<Int32> (neig.neigID));
            hotspot.Add ("inIndex", static_cast<Int32> (neig.inIndex));
            snapPoints (hotspot);
        }
        snapPointsOfElements (snapPointsOfElement);
    }

    return response;
}

GetPolygonVertexIdsOfElementsCommand::GetPolygonVertexIdsOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetPolygonVertexIdsOfElementsCommand::GetName () const
{
    return "GetPolygonVertexIdsOfElements";
}

GS::Optional<GS::UniString> GetPolygonVertexIdsOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetPolygonVertexIdsOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "polygonVertexIdsOfElements": {
                "type": "array",
                "description": "The polygon vertices of each element, aligned with the input array of elements, or an error for an element without a polygon that has vertex IDs.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/ElementPolygonVertexIds"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "polygonVertexIdsOfElements"
        ]
    })";
}

GS::ObjectState GetPolygonVertexIdsOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& polygonVertexIdsOfElements = response.AddList<GS::ObjectState> ("polygonVertexIdsOfElements");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            polygonVertexIdsOfElements (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        GSErrCode err = ACAPI_Element_GetHeader (&elemHead);
        if (err != NoError) {
            polygonVertexIdsOfElements (CreateErrorResponse (err, "Failed to find element in Archicad"));
            continue;
        }

        API_ElementMemo memo = {};
        const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
        err = ACAPI_Element_GetMemo (elemHead.guid, &memo, APIMemoMask_Polygon);
        if (err != NoError) {
            polygonVertexIdsOfElements (CreateErrorResponse (err, "Failed to get the polygon of the element"));
            continue;
        }

        // The memo's coords, pends and vertexIDs are 1-based: coords[0] and vertexIDs[0] are not
        // vertices (vertexIDs[0] holds the largest vertex ID), pends[k] is the index of the closing
        // point of contour k, which repeats the contour's first point. A witness point refers to a
        // vertex by its index in coords (inIndex) and by its vertex ID (node_id) together (#3004).
        // An edge (line true) is referred to by the index and the vertex ID of its start point, as
        // API_Base documents node_id as the polygon vertex id (#633). edgeIDs[i] belongs to the edge
        // from coords[i] to coords[i + 1], so the closing point of each contour carries none, as for
        // edgeTrims and sideMaterials (#3034).
        const Int32 nCoords = memo.coords == nullptr ? 0 : static_cast<Int32> (BMhGetSize (reinterpret_cast<GSHandle> (memo.coords)) / sizeof (API_Coord)) - 1;
        const Int32 nVertexIds = memo.vertexIDs == nullptr ? 0 : static_cast<Int32> (BMhGetSize (reinterpret_cast<GSHandle> (memo.vertexIDs)) / sizeof (UInt32)) - 1;
        const Int32 nEdgeIds = memo.edgeIDs == nullptr ? 0 : static_cast<Int32> (BMhGetSize (reinterpret_cast<GSHandle> (memo.edgeIDs)) / sizeof (UInt32)) - 1;
        if (nCoords < 1 || nVertexIds < nCoords) {
            polygonVertexIdsOfElements (CreateErrorResponse (APIERR_BADPARS, "The element has no polygon with vertex IDs."));
            continue;
        }

        GS::Array<Int32> contourEnds;
        if (memo.pends == nullptr) {
            contourEnds.Push (nCoords);
        } else {
            const Int32 nContours = static_cast<Int32> (BMhGetSize (reinterpret_cast<GSHandle> (memo.pends)) / sizeof (Int32)) - 1;
            for (Int32 contourIndex = 1; contourIndex <= nContours; ++contourIndex) {
                contourEnds.Push (std::min ((*memo.pends)[contourIndex], nCoords));
            }
        }

        GS::ObjectState polygonVertexIds;
        const auto& contours = polygonVertexIds.AddList<GS::ObjectState> ("contours");
        Int32 startIndex = 1;
        for (const Int32 endIndex : contourEnds) {
            GS::ObjectState contour;
            const auto& points = contour.AddList<GS::ObjectState> ("points");
            for (Int32 coordIndex = startIndex; coordIndex <= endIndex; ++coordIndex) {
                GS::ObjectState point;
                point.Add ("coordinate", Create2DCoordinateObjectState ((*memo.coords)[coordIndex]));
                point.Add ("inIndex", coordIndex);
                point.Add ("vertexId", static_cast<Int64> ((*memo.vertexIDs)[coordIndex]));
                if (coordIndex < endIndex && coordIndex <= nEdgeIds) {
                    point.Add ("edgeId", static_cast<Int64> ((*memo.edgeIDs)[coordIndex]));
                }
                points (point);
            }
            contours (contour);
            startIndex = endIndex + 1;
        }
        polygonVertexIdsOfElements (polygonVertexIds);
    }

    return response;
}

ConvertRevealOffsetsCommand::ConvertRevealOffsetsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ConvertRevealOffsetsCommand::GetName () const
{
    return "ConvertRevealOffsets";
}

GS::Optional<GS::UniString> ConvertRevealOffsetsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "openings": {
                "type": "array",
                "description": "Windows and doors placed in walls, each with exactly one of coreOffset or sideOffset.",
                "items": {
                    "$ref": "#/OpeningRevealOffsetData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "openings"
        ]
    })";
}

GS::Optional<GS::UniString> ConvertRevealOffsetsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "revealOffsets": {
                "type": "array",
                "description": "The reveal depth offset of each opening in both references, aligned with the input, or an error.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/OpeningRevealOffsets"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "revealOffsets"
        ]
    })";
}

GS::ObjectState ConvertRevealOffsetsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> openings;
    parameters.Get ("openings", openings);

    GS::ObjectState response;
    const auto& revealOffsets = response.AddList<GS::ObjectState> ("revealOffsets");

    for (const GS::ObjectState& opening : openings) {
        const GS::ObjectState* elementId = opening.Get ("elementId");
        if (elementId == nullptr) {
            revealOffsets (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        const bool hasCoreOffset = opening.Contains ("coreOffset");
        const bool hasSideOffset = opening.Contains ("sideOffset");
        if (hasCoreOffset == hasSideOffset) {
            revealOffsets (CreateErrorResponse (APIERR_BADPARS, "Exactly one of coreOffset or sideOffset must be given"));
            continue;
        }

        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        GSErrCode err = ACAPI_Element_GetHeader (&elemHead);
        if (err != NoError) {
            revealOffsets (CreateErrorResponse (err, "Failed to find element in Archicad"));
            continue;
        }
        const API_ElemTypeID typeID = GetElemTypeId (elemHead);
        if (typeID != API_WindowID && typeID != API_DoorID) {
            revealOffsets (CreateErrorResponse (APIERR_BADPARS, "The element is not a window or a door"));
            continue;
        }

        double coreOffset = 0.0;
        double sideOffset = 0.0;
        if (hasCoreOffset) {
            // ACAPI_Element_CalcCoreOffsetToSideOffset subtracts the distance between the core and
            // the wall side where it should add it on a composite wall, so core -> side -> core drifts
            // by twice that distance (#3467). ACAPI_Element_CalcSideOffsetToCoreOffset matches the
            // opening's own revealDepthOffset and revealDepthFromSide, and the two offsets differ by a
            // shift along the same depth, so the side offset is found by inverting that direction
            // from two of its values.
            opening.Get ("coreOffset", coreOffset);
            const double sideSample0 = 0.0;
            const double sideSample1 = 1.0;
            double coreSample0 = 0.0;
            double coreSample1 = 0.0;
            err = ACAPI_Element_CalcSideOffsetToCoreOffset (&elemHead.guid, &sideSample0, &coreSample0);
            if (err == NoError) {
                err = ACAPI_Element_CalcSideOffsetToCoreOffset (&elemHead.guid, &sideSample1, &coreSample1);
            }
            if (err == NoError) {
                const double slope = coreSample1 - coreSample0;
                if (std::abs (slope) < 1e-9) {
                    revealOffsets (CreateErrorResponse (APIERR_GENERAL, "Failed to convert the reveal depth offset; Archicad gave the same core offset for every side offset"));
                    continue;
                }
                sideOffset = (coreOffset - coreSample0) / slope;
            }
        } else {
            opening.Get ("sideOffset", sideOffset);
            err = ACAPI_Element_CalcSideOffsetToCoreOffset (&elemHead.guid, &sideOffset, &coreOffset);
        }
        if (err != NoError) {
            revealOffsets (CreateErrorResponse (err, "Failed to convert the reveal depth offset; the element must be a window or door placed in a wall"));
            continue;
        }

        revealOffsets (GS::ObjectState ("coreOffset", coreOffset, "sideOffset", sideOffset));
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

// Body-local vertex -> world coordinates with the body's placement. API_Tranmat is a 3x4 matrix
// stored row by row (tmx[3], tmx[7] and tmx[11] are the translation), the same layout the Morph
// code in ExtendedElementCommands.cpp reads and writes.
static API_Coord3D TransformBodyVertex (const API_Tranmat& tranmat, double x, double y, double z)
{
    const double* tmx = tranmat.tmx;
    return API_Coord3D {
        tmx[0] * x + tmx[1] * y + tmx[2] * z + tmx[3],
        tmx[4] * x + tmx[5] * y + tmx[6] * z + tmx[7],
        tmx[8] * x + tmx[9] * y + tmx[10] * z + tmx[11]
    };
}

// Reads polygon iPgon of the body last fetched with ACAPI_ModelAccess_GetComponent: its data in
// `pgon` and its vertex loops in `contours`, the outer contour first and then its holes, each as
// 0-based vertex indices within the body. Once a body has been fetched, the vertex, edge,
// polygon-edge and polygon indices are 1-based within that body. A polygon lists its edges in
// fpedg..lpedg as signed edge indices - the sign is the direction the edge is traversed in, so the
// loop continues with vert1 of a positive and vert2 of a negative entry - and a 0 entry separates
// the outer contour from the holes that follow it. False when the polygon cannot be read.
static bool ReadBodyPolygonContours (Int32 iPgon, API_PgonType& pgon, GS::Array<GS::Array<Int32>>& contours)
{
    API_Component3D component = {};
    component.header.typeID = API_PgonID;
    component.header.index = iPgon;
    if (ACAPI_ModelAccess_GetComponent (&component) != NoError) {
        return false;
    }
    pgon = component.pgon;

    contours.Clear ();
    contours.Push (GS::Array<Int32> ());
    for (Int32 iPedg = pgon.fpedg; iPedg <= pgon.lpedg; ++iPedg) {
        component.header.typeID = API_PedgID;
        component.header.index = iPedg;
        if (ACAPI_ModelAccess_GetComponent (&component) != NoError) {
            continue;
        }
        const Int32 pedg = component.pedg.pedg;
        if (pedg == 0) {
            contours.Push (GS::Array<Int32> ());
            continue;
        }
        component.header.typeID = API_EdgeID;
        component.header.index = pedg > 0 ? pedg : -pedg;
        if (ACAPI_ModelAccess_GetComponent (&component) != NoError) {
            continue;
        }
        contours.GetLast ().Push ((pedg > 0 ? component.edge.vert1 : component.edge.vert2) - 1);
    }
    return true;
}

// Adds the solid bodies of the element's own 3D model to `bodies`, in the shape the "Body3D"
// schema definition describes: world-coordinate vertices and the faces as 0-based vertex loops.
// The model is walked through the component API like AccumulateSolidBodyBounds above, each
// polygon read with ReadBodyPolygonContours.
static GSErrCode CollectSolidBodies (const API_Elem_Head& elemHead, GS::Array<GS::ObjectState>& bodies)
{
    API_ElemInfo3D info3D = {};
    GSErrCode err = ACAPI_ModelAccess_Get3DInfo (elemHead, &info3D);
    if (err != NoError) {
        return err;
    }

    for (Int32 iBody = info3D.fbody; iBody <= info3D.lbody; ++iBody) {
        API_Component3D component = {};
        component.header.typeID = API_BodyID;
        component.header.index = iBody;
        if (ACAPI_ModelAccess_GetComponent (&component) != NoError) {
            continue;
        }
        if (component.body.nPgon == 0) { // Skip non-solid bodies
            continue;
        }

        // `component` is reused for every other component type below, so keep the body's data.
        const API_BodyType body = component.body;

        GS::ObjectState bodyOS;
        const auto& vertices = bodyOS.AddList<GS::ObjectState> ("vertices");
        for (Int32 iVert = 1; iVert <= body.nVert; ++iVert) {
            component.header.typeID = API_VertID;
            component.header.index = iVert;
            API_Coord3D vertex = { 0.0, 0.0, 0.0 };
            if (ACAPI_ModelAccess_GetComponent (&component) == NoError) {
                vertex = TransformBodyVertex (body.tranmat, component.vert.x, component.vert.y, component.vert.z);
            }
            // Written even when the read failed, so the polygons' indices keep pointing at the
            // right vertices.
            vertices (Create3DCoordinateObjectState (vertex));
        }

        const auto& polygons = bodyOS.AddList<GS::ObjectState> ("polygons");
        for (Int32 iPgon = 1; iPgon <= body.nPgon; ++iPgon) {
            API_PgonType pgon = {};
            GS::Array<GS::Array<Int32>> contours;
            if (!ReadBodyPolygonContours (iPgon, pgon, contours)) {
                continue;
            }
            if (contours[0].GetSize () < 3) {
                continue;
            }

            GS::ObjectState polygonOS;
            {
                const auto& vertexIds = polygonOS.AddList<Int32> ("vertexIds");
                for (Int32 vertexId : contours[0]) {
                    vertexIds (vertexId);
                }
            }
            if (contours.GetSize () > 1) {
                const auto& holes = polygonOS.AddList<GS::ObjectState> ("holes");
                for (UIndex h = 1; h < contours.GetSize (); ++h) {
                    if (contours[h].GetSize () < 3) {
                        continue;
                    }
                    GS::ObjectState hole;
                    const auto& holeVertexIds = hole.AddList<Int32> ("vertexIds");
                    for (Int32 vertexId : contours[h]) {
                        holeVertexIds (vertexId);
                    }
                    holes (hole);
                }
            }

            // The face's surface: the entry of the model's material table the polygon refers to
            // carries the surface attribute it was made from. A material defined by a GDL script
            // is not a project attribute, so it has no guid and the field is left out.
            if (pgon.iumat > 0) {
                component.header.typeID = API_UmatID;
                component.header.index = pgon.iumat;
                if (ACAPI_ModelAccess_GetComponent (&component) == NoError) {
                    // The material comes with its texture's file location allocated, which the
                    // caller deletes (3D_Test.c, after ACAPI_ModelAccess_GetComponent of API_UmatID).
                    delete component.umat.mater.texture.fileLoc;
                    component.umat.mater.texture.fileLoc = nullptr;
                    const API_Guid surfaceGuid = GetAttributeGuidFromIndex (API_MaterialID, component.umat.mater.head.index);
                    if (surfaceGuid != APINULLGuid) {
                        polygonOS.Add ("surfaceId", CreateGuidObjectState (surfaceGuid));
                    }
                }
            }

            polygons (polygonOS);
        }

        bodies.Push (bodyOS);
    }

    return NoError;
}

template<typename APIElemType>
static void CollectSubelementBodies (APIElemType* subelemArray, GS::Array<GS::ObjectState>& bodies)
{
    if (subelemArray == nullptr) {
        return;
    }

    const GSSize nSubelements = BMGetPtrSize (reinterpret_cast<GSPtr>(subelemArray)) / sizeof (APIElemType);
    for (GSIndex i = 0; i < nSubelements; ++i) {
        CollectSolidBodies (subelemArray[i].head, bodies);
    }
}

// A Stair carries its 3D geometry in its subelements (see CalculateStairBounds above), and so do
// a Railing and a Curtain Wall, so their subelements' bodies are collected too. The 3D model of a
// Column or a Beam belongs to its segments, so theirs are collected when the element itself has
// no body, which keeps a body from being answered twice. Returns whether the element is one of those.
static bool CollectBodiesOfSubelements (const API_Elem_Head& elemHead, GS::Array<GS::ObjectState>& bodies)
{
    const API_ElemTypeID typeID = GetElemTypeId (elemHead);
    const bool isSegmented = typeID == API_ColumnID || typeID == API_BeamID;
    if (typeID != API_StairID && typeID != API_RailingID && typeID != API_CurtainWallID && !isSegmented) {
        return false;
    }
    if (isSegmented && !bodies.IsEmpty ()) {
        return true;
    }

    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (elemHead.guid, &memo, APIMemoMask_All) != NoError) {
        return true;
    }

    CollectSubelementBodies (memo.stairRisers, bodies);
    CollectSubelementBodies (memo.stairTreads, bodies);
    CollectSubelementBodies (memo.stairStructures, bodies);

    CollectSubelementBodies (memo.railingPosts, bodies);
    CollectSubelementBodies (memo.railingInnerPosts, bodies);
    CollectSubelementBodies (memo.railingBalusters, bodies);
    CollectSubelementBodies (memo.railingPanels, bodies);
    CollectSubelementBodies (memo.railingRails, bodies);
    CollectSubelementBodies (memo.railingToprails, bodies);
    CollectSubelementBodies (memo.railingHandrails, bodies);
    CollectSubelementBodies (memo.railingRailEnds, bodies);
    CollectSubelementBodies (memo.railingToprailEnds, bodies);
    CollectSubelementBodies (memo.railingHandrailEnds, bodies);
    CollectSubelementBodies (memo.railingRailConnections, bodies);
    CollectSubelementBodies (memo.railingToprailConnections, bodies);
    CollectSubelementBodies (memo.railingHandrailConnections, bodies);

    CollectSubelementBodies (memo.cWallFrames, bodies);
    CollectSubelementBodies (memo.cWallPanels, bodies);
    CollectSubelementBodies (memo.cWallJunctions, bodies);
    CollectSubelementBodies (memo.cWallAccessories, bodies);

    CollectSubelementBodies (memo.columnSegments, bodies);
    CollectSubelementBodies (memo.beamSegments, bodies);

    return true;
}

Get3DGeometryOfElementsCommand::Get3DGeometryOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String Get3DGeometryOfElementsCommand::GetName () const
{
    return "Get3DGeometryOfElements";
}

GS::Optional<GS::UniString> Get3DGeometryOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> Get3DGeometryOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "geometries3D": {
                "type": "array",
                "description": "The 3D geometry of each element, aligned with the input: the solid bodies of its 3D model, or an error.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/ElementGeometry3D"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "geometries3D"
        ]
    })";
}

GS::ObjectState Get3DGeometryOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& geometries3D = response.AddList<GS::ObjectState> ("geometries3D");

    // ACAPI_ModelAccess_Get3DInfo answers APIERR_BADDATABASE (-2130313110) when the current
    // database is a 3D Document (and likewise a section, elevation, layout, ...), while it works
    // from the floor plan and the 3D window (#1482). So switch the CURRENT DATABASE - not the
    // visible window - to the floor plan for the reads in those cases, as CreateWindows and
    // CreateDoors do (see SwitchCurrentDatabaseToFloorPlan in ExtendedElementCommands.cpp), and
    // put the previous one back on every exit path.
    API_DatabaseInfo previousDatabase = {};
    bool databaseSwitched = false;
    const GS::OnExit restoreDatabase ([&]() {
        if (databaseSwitched) {
            ACAPI_Database_ChangeCurrentDatabase (&previousDatabase);
        }
    });
    if (ACAPI_Database_GetCurrentDatabase (&previousDatabase) == NoError &&
        previousDatabase.typeID != APIWind_FloorPlanID &&
        previousDatabase.typeID != APIWind_3DModelID)
    {
        API_DatabaseInfo floorPlanDatabase = {};
        floorPlanDatabase.typeID = APIWind_FloorPlanID;
        if (ACAPI_Window_GetDatabaseInfo (&floorPlanDatabase) == NoError &&
            ACAPI_Database_ChangeCurrentDatabase (&floorPlanDatabase) == NoError)
        {
            databaseSwitched = true;
        }
    }

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            geometries3D (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        GSErrCode err = ACAPI_Element_GetHeader (&elemHead);
        if (err != NoError) {
            geometries3D (CreateErrorResponse (err, "Failed to find element in Archicad"));
            continue;
        }

        GS::Array<GS::ObjectState> bodies;
        err = CollectSolidBodies (elemHead, bodies);
        if (CollectBodiesOfSubelements (elemHead, bodies)) {
            // A hierarchical element may have no 3D model of its own (a Stair answers Get3DInfo
            // with nothing, see CalculateStairBounds); its subelements' bodies are the answer.
            err = NoError;
        }
        if (err != NoError) {
            geometries3D (CreateErrorResponse (err, "Failed to get the 3D model of the element"));
            continue;
        }

        GS::ObjectState geometry;
        const auto& bodiesList = geometry.AddList<GS::ObjectState> ("bodies");
        for (const GS::ObjectState& body : bodies) {
            bodiesList (body);
        }
        geometries3D (geometry);
    }

    return response;
}

// ACAPI_Element_GetSkylightHolePolygon is the Archicad 27+ name; Archicad 25/26 reach the same
// function through the untyped ACAPI_Goodies dispatcher with APIAny_GetSkylightHolePolygonID, the
// same split the TAPIR_Polygon_* wrappers in ExtendedElementCommands.cpp make.
static GSErrCode TAPIR_Element_GetSkylightHolePolygon (const API_Guid* skylightGuid, Geometry::Polygon2D* holePoly)
{
#ifdef ServerMainVers_2700
    return ACAPI_Element_GetSkylightHolePolygon (skylightGuid, holePoly);
#else
    return ACAPI_Goodies (APIAny_GetSkylightHolePolygonID, (void*) skylightGuid, holePoly);
#endif
}

// The vertices of one contour of a Polygon2D. A contour may repeat its first vertex at its end to
// close itself; that copy is dropped, the outline is closed implicitly like every other polygon
// outline of the add-on. Arcs are not carried: a curved edge comes back as its end points.
template<typename ContourIterator>
static GS::Array<API_Coord> GetContourCoordinates (const ContourIterator& contourIt)
{
    GS::Array<API_Coord> coords;
    for (auto vertexIt = contourIt->BeginVertex (); vertexIt != contourIt->EndVertex (); ++vertexIt) {
        const Coord& coord = vertexIt->GetCoord ();
        coords.Push (API_Coord { coord.x, coord.y });
    }
    if (coords.GetSize () > 1 && coords.GetFirst ().x == coords.GetLast ().x && coords.GetFirst ().y == coords.GetLast ().y) {
        coords.Pop ();
    }
    return coords;
}

GetSkylightHolePolygonsCommand::GetSkylightHolePolygonsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetSkylightHolePolygonsCommand::GetName () const
{
    return "GetSkylightHolePolygons";
}

GS::Optional<GS::UniString> GetSkylightHolePolygonsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetSkylightHolePolygonsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "skylightHolePolygons": {
                "type": "array",
                "description": "The hole each Skylight cuts into its host Roof or Shell, aligned with the input: its polygon, or an error (for example for an element that is not a Skylight).",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/SkylightHolePolygon"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "skylightHolePolygons"
        ]
    })";
}

GS::ObjectState GetSkylightHolePolygonsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& skylightHolePolygons = response.AddList<GS::ObjectState> ("skylightHolePolygons");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            skylightHolePolygons (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        GSErrCode err = ACAPI_Element_GetHeader (&elemHead);
        if (err != NoError) {
            skylightHolePolygons (CreateErrorResponse (err, "Failed to find element in Archicad"));
            continue;
        }
        if (GetElemTypeId (elemHead) != API_SkylightID) {
            skylightHolePolygons (CreateErrorResponse (APIERR_BADPARS, "The element is not a Skylight."));
            continue;
        }

        Geometry::Polygon2D holePolygon;
        err = TAPIR_Element_GetSkylightHolePolygon (&elemHead.guid, &holePolygon);
        if (err != NoError) {
            skylightHolePolygons (CreateErrorResponse (err, "Failed to get the hole polygon of the Skylight."));
            continue;
        }

        // The first contour of a Polygon2D is its outline, the ones after it are its holes.
        GS::Array<GS::Array<API_Coord>> contours;
        for (auto contourIt = holePolygon.BeginContour (); contourIt != holePolygon.EndContour (); ++contourIt) {
            contours.Push (GetContourCoordinates (contourIt));
        }
        if (contours.IsEmpty () || contours[0].GetSize () < 3) {
            skylightHolePolygons (CreateErrorResponse (APIERR_GENERAL, "The Skylight cuts no hole into its host."));
            continue;
        }

        GS::ObjectState polygonOS;
        {
            const auto& polygonOutline = polygonOS.AddList<GS::ObjectState> ("polygonOutline");
            for (const API_Coord& coord : contours[0]) {
                polygonOutline (Create2DCoordinateObjectState (coord));
            }
        }
        const auto& holes = polygonOS.AddList<GS::ObjectState> ("holes");
        for (UIndex i = 1; i < contours.GetSize (); ++i) {
            if (contours[i].GetSize () < 3) {
                continue;
            }
            GS::ObjectState hole;
            const auto& holeOutline = hole.AddList<GS::ObjectState> ("polygonOutline");
            for (const API_Coord& coord : contours[i]) {
                holeOutline (Create2DCoordinateObjectState (coord));
            }
            holes (hole);
        }
        skylightHolePolygons (polygonOS);
    }

    return response;
}

GetVisibleSkinStatusCommand::GetVisibleSkinStatusCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetVisibleSkinStatusCommand::GetName () const
{
    return "GetVisibleSkinStatus";
}

GS::Optional<GS::UniString> GetVisibleSkinStatusCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            },
            "structureDisplay": {
                "$ref": "#/PartialStructureDisplay",
                "description": "The Partial Structure Display mode to check the elements in. The current window is not changed."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements",
            "structureDisplay"
        ]
    })";
}

GS::Optional<GS::UniString> GetVisibleSkinStatusCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "visibleSkinStatuses": {
                "type": "array",
                "description": "Whether each element has a visible skin in the given Partial Structure Display mode, aligned with the input, or an error.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/VisibleSkinStatus"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "visibleSkinStatuses"
        ]
    })";
}

GS::ObjectState GetVisibleSkinStatusCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString structureDisplayStr;
    parameters.Get ("structureDisplay", structureDisplayStr);

    API_StructureDisplay structureDisplay = API_EntireStructure;
    if      (structureDisplayStr == "EntireStructure")  structureDisplay = API_EntireStructure;
    else if (structureDisplayStr == "CoreOnly")         structureDisplay = API_CoreOnly;
    else if (structureDisplayStr == "WithoutFinishes")  structureDisplay = API_WithoutFinishes;
    else if (structureDisplayStr == "StructureOnly")    structureDisplay = API_StructureOnly;
    else {
        return CreateErrorResponse (APIERR_BADPARS, "structureDisplay must be one of EntireStructure, CoreOnly, WithoutFinishes, StructureOnly.");
    }

    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& visibleSkinStatuses = response.AddList<GS::ObjectState> ("visibleSkinStatuses");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            visibleSkinStatuses (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        GSErrCode err = ACAPI_Element_GetHeader (&elemHead);
        if (err != NoError) {
            visibleSkinStatuses (CreateErrorResponse (err, "Failed to find element in Archicad"));
            continue;
        }

        bool hasVisibleSkin = false;
        err = ACAPI_Element_ElemHasVisibleSkin (&elemHead.guid, &structureDisplay, &hasVisibleSkin);
        if (err != NoError) {
            visibleSkinStatuses (CreateErrorResponse (err, "Failed to check the visible skins of the element"));
            continue;
        }

        visibleSkinStatuses (GS::ObjectState ("hasVisibleSkin", hasVisibleSkin));
    }

    return response;
}

GetRoofPlanesCommand::GetRoofPlanesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetRoofPlanesCommand::GetName () const
{
    return "GetRoofPlanes";
}

GS::Optional<GS::UniString> GetRoofPlanesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetRoofPlanesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "roofPlanesOfElements": {
                "type": "array",
                "description": "The planes of each roof, aligned with the input, or an error.",
                "items": {
                    "oneOf": [
                        {
                            "type": "object",
                            "properties": {
                                "planes": {
                                    "type": "array",
                                    "description": "The single planes of the roof: the planes Archicad decomposes a multi-plane roof into, or the roof itself for a single-plane roof.",
                                    "items": {
                                        "type": "object",
                                        "properties": {
                                            "partId": {
                                                "type": "object",
                                                "description": "Archicad's identifier of the plane within the multi-plane roof (API_ElemPartId). Missing for a single-plane roof.",
                                                "properties": {
                                                    "main": {
                                                        "type": "number",
                                                        "description": "The main part of Archicad's identifier of the plane (API_ElemPartId main)."
                                                    },
                                                    "sub": {
                                                        "type": "number",
                                                        "description": "The sub part of Archicad's identifier of the plane (API_ElemPartId sub)."
                                                    }
                                                },
                                                "additionalProperties": false,
                                                "required": [
                                                    "main",
                                                    "sub"
                                                ]
                                            },
                                            "details": {
                                                "$ref": "#/RoofDetails",
                                                "description": "The plane as a single-plane roof: slope, pivot line, level and outline."
                                            }
                                        },
                                        "additionalProperties": false,
                                        "required": [
                                            "details"
                                        ]
                                    }
                                }
                            },
                            "additionalProperties": false,
                            "required": [
                                "planes"
                            ]
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "roofPlanesOfElements"
        ]
    })";
}

GS::ObjectState GetRoofPlanesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& roofPlanesOfElements = response.AddList<GS::ObjectState> ("roofPlanesOfElements");

    const Stories stories = GetStories ();

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            roofPlanesOfElements (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Element elem = {};
        elem.header.guid = GetGuidFromObjectState (*elementId);
        GSErrCode err = ACAPI_Element_Get (&elem);
        if (err != NoError) {
            roofPlanesOfElements (CreateErrorResponse (err, "Failed to find element in Archicad"));
            continue;
        }
        if (GetElemTypeId (elem.header) != API_RoofID) {
            roofPlanesOfElements (CreateErrorResponse (APIERR_BADPARS, "The element is not a Roof"));
            continue;
        }

        GS::ObjectState roofPlanes;
        const auto& planes = roofPlanes.AddList<GS::ObjectState> ("planes");
        if (elem.roof.roofClass == API_PlaneRoofID) {
            GS::ObjectState details;
            AddRoofDetails (elem.roof, elem.header.guid, elem.header.floorInd, nullptr, stories, details);
            planes (GS::ObjectState ("details", details));
        } else {
            RoofPlaneCollector collector (elem.header.floorInd, stories);
            err = ACAPI_Element_Decompose (elem.header.guid, &collector);
            if (err != NoError) {
                roofPlanesOfElements (CreateErrorResponse (err, "Failed to decompose the roof into its planes"));
                continue;
            }
            for (const GS::ObjectState& plane : collector.planes) {
                planes (plane);
            }
        }
        roofPlanesOfElements (roofPlanes);
    }

    return response;
}

GetElementAtCoordinateCommand::GetElementAtCoordinateCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetElementAtCoordinateCommand::GetName () const
{
    return "GetElementAtCoordinate";
}

GS::Optional<GS::UniString> GetElementAtCoordinateCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementType": {
                "$ref": "#/ElementType",
                "description": "The type of the element to look for. Only polygonal element types can be searched, for example Slab, Roof, Mesh, Zone or Hatch."
            },
            "coordinate": {
                "$ref": "#/Coordinate2D",
                "description": "The point to search at, in the project's coordinates, on the floor plan of the current database."
            },
            "z": {
                "type": "number",
                "description": "Optional. The elevation of the search point, handed to Archicad together with the coordinate. Archicad finds the highest element whose top is below z. Default is 0; without z a point 1 mm higher is also tried, so an element whose top is at 0 (for example a slab at the story level) is found, and then the topmost element on the active story, so an element whose top is above the story level is found too, like a click on the floor plan."
            },
            "filters": {
                "type": "array",
                "description": "Optional. Only an element passing every given filter is found (the same values as FilterElements accepts).",
                "items": {
                    "$ref": "#/ElementFilter"
                },
                "minItems": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "elementType",
            "coordinate"
        ]
    })";
}

GS::Optional<GS::UniString> GetElementAtCoordinateCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "found": {
                "type": "boolean",
                "description": "True when an element of the given type was found at the coordinate."
            },
            "elementId": {
                "$ref": "#/ElementId",
                "description": "The identifier of the found element. Absent when nothing was found."
            }
        },
        "additionalProperties": false,
        "required": [
            "found"
        ]
    })";
}

GS::ObjectState GetElementAtCoordinateCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString elementTypeStr;
    parameters.Get ("elementType", elementTypeStr);
    const API_ElemTypeID typeID = GetElementTypeFromNonLocalizedName (elementTypeStr);
    if (typeID == API_ZombieElemID) {
        return CreateErrorResponse (APIERR_BADPARS,
            GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ()));
    }

    // Archicad is documented to answer APIERR_REFUSEDPAR for these, but Archicad 26 and 28 answer
    // APIERR_BADPARS, which reads as "nothing found"; types without a polygon are refused here.
    switch (typeID) {
        case API_WallID:
        case API_ColumnID:
        case API_BeamID:
        case API_WindowID:
        case API_DoorID:
        case API_SkylightID:
        case API_ObjectID:
        case API_LampID:
        case API_LineID:
        case API_PolyLineID:
        case API_ArcID:
        case API_SplineID:
        case API_HotspotID:
        case API_TextID:
        case API_LabelID:
        case API_DimensionID:
            return CreateErrorResponse (APIERR_REFUSEDPAR, "Only polygonal element types can be searched by coordinate (for example Slab, Roof, Mesh, Zone or Hatch).");
        default:
            break;
    }

    const GS::ObjectState* coordinate = parameters.Get ("coordinate");
    if (coordinate == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "coordinate is missing");
    }

    // The same search Archicad runs for a click on the floor plan: the element of the given
    // type at the point, restricted by the filter flags (none by default).
    API_ElemSearchPars searchPars = {};
#ifdef ServerMainVers_2600
    searchPars.type = typeID;
#else
    searchPars.typeID = typeID;
#endif
    searchPars.loc = Get2DCoordinateFromObjectState (*coordinate);
    searchPars.z = 0.0;
    const bool zGiven = parameters.Get ("z", searchPars.z);

    GS::Array<GS::UniString> filters;
    if (parameters.Get ("filters", filters)) {
        API_ElemFilterFlags filterFlags = APIFilt_None;
        for (const GS::UniString& filter : filters) {
            filterFlags |= ConvertFilterStringToFlag (filter);
        }
        searchPars.filterBits = static_cast<decltype (searchPars.filterBits)> (filterFlags);
    }

    API_Guid elemGuid = APINULLGuid;
    GSErrCode err = ACAPI_Element_SearchElementByCoord (&searchPars, &elemGuid);
    if (err == APIERR_BADPARS && !zGiven) {
        // Archicad 27 and later miss an element whose top is exactly at the default elevation
        // (a slab with its top at the story level), so the search is repeated slightly above it.
        searchPars.z = 0.001;
        elemGuid = APINULLGuid;
        err = ACAPI_Element_SearchElementByCoord (&searchPars, &elemGuid);
    }
    if (err == APIERR_BADPARS && !zGiven) {
        // Archicad only finds an element below z, so a slab whose top is above the story level
        // (the default slab of some templates) is still missed. Search down from high above,
        // as Archicad's own examples emulate a click on the floor plan, limited to the active
        // story so an element of an upper story is not found instead.
        searchPars.z = 1.0E6;
        searchPars.filterBits = static_cast<decltype (searchPars.filterBits)> (searchPars.filterBits | APIFilt_OnActFloor);
        elemGuid = APINULLGuid;
        err = ACAPI_Element_SearchElementByCoord (&searchPars, &elemGuid);
    }
    if (err == APIERR_REFUSEDPAR) {
        return CreateErrorResponse (err, "Only polygonal element types can be searched by coordinate (for example Slab, Roof, Mesh, Zone or Hatch).");
    }
    // Both pointers are valid here, so APIERR_BADPARS is Archicad's way of saying that there
    // is no element at the point.
    if (err != NoError && err != APIERR_BADPARS) {
        return CreateErrorResponse (err, "Failed to search for an element at the coordinate.");
    }

    GS::ObjectState response;
    const bool found = (err == NoError && elemGuid != APINULLGuid);
    response.Add ("found", found);
    if (found) {
        response.Add ("elementId", CreateGuidObjectState (elemGuid));
    }
    return response;
}

DeleteElementsCommand::DeleteElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteElementsCommand::GetName () const
{
    return "DeleteElements";
}

GS::Optional<GS::UniString> DeleteElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements to delete, of any database (the floor plan, a section, a worksheet, a layout, ...): each is deleted in the database that contains it, whichever window is the current one, and the current window stays. The zones among them are deleted before all the others, so an automatic zone deleted together with its bounding elements is gone before its boundary is; likewise the cameras are deleted before the other elements, so a Camera Set can be deleted together with its cameras. Deleting the boundary of an automatic zone without the zone itself can open Archicad's modal 'No closed polygon found around the clicked point' dialog, which blocks the command until someone clicks it in Archicad."
            },
            "dryRun": {
                "$ref": "#/DryRun"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "dryRun": {
                "$ref": "#/DryRunFlag"
            },
            "executionResults": {
                "$ref": "#/DeletionExecutionResults",
                "description": "One result for each input element, in the order of the input. On a dry run an element that passes every check made before deleting (it exists, its layer is not locked, it is editable) gets wouldDelete; Archicad can still refuse an element that passes them."
            },
            "deletedDependentElements": {
                "$ref": "#/Elements",
                "description": "The elements that were not in the input but Archicad deleted together with the input elements, because they belong to one of them: the railings associated with the edge of a deleted slab, roof, wall or stair (their nodes read isStatic false in GetDetailsOfElements), the doors, windows and openings of a deleted wall or slab, and the skylights of a deleted roof. Only these element types are looked for. Given only when Archicad deleted such an element, so never on a dry run, which deletes nothing."
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

// A renovation filter of the project under which every one of guids is shown in the current database,
// set as its filter; APINULLGuid when no filter shows them all, and the window keeps its own.
// ACAPI_Element_Delete skips an element the window's renovation filter hides, with NoError (a New
// element on a Current State plan), so DeleteElements shows them first (#3310). Each filter is tried
// in turn, starting from the window's own; the caller puts the window's own filter back. With ownFilter
// APINULLGuid every filter is tried in the project's order, and when none shows them all the last one
// tried stays set for the caller to put its own back.
static API_Guid ShowByRenovationFilter (const GS::Array<API_Guid>& guids, const API_Guid& ownFilter)
{
    const auto allShown = [&] () {
        for (const API_Guid& guid : guids) {
            if (!ACAPI_Element_Filter (guid, APIFilt_IsVisibleByRenovation)) {
                return false;
            }
        }
        return true;
    };
    GS::Array<API_Guid> filters;
    if (ACAPI_Renovation_GetRenovationFilters (&filters) != NoError) {
        return APINULLGuid;
    }
    // The filter in force is tested without setting it again: setting a filter of the plan also
    // changes the filter of the 3D window or Layout in front.
    API_Guid active = APINULLGuid;
    ACAPI_Renovation_GetActualRenovationFilter (&active);
    for (const API_Guid& filter : filters) {
        if (filter == ownFilter) {
            continue;
        }
        API_Guid candidate = filter;
        if (filter != active) {
            if (ACAPI_Renovation_SetActualRenovationFilter (&candidate) != NoError) {
                continue;
            }
            active = filter;
        }
        if (allShown ()) {
            return filter;
        }
    }
    if (ownFilter != APINULLGuid) {
        API_Guid own = ownFilter;
        ACAPI_Renovation_SetActualRenovationFilter (&own);
    }
    return APINULLGuid;
}

// A viewpoint window (section, elevation, interior elevation, detail, worksheet, 3D document) in front
// while elemGuids hold the marker of a viewpoint: brings the floor plan to the front and answers true
// with the viewpoint window in window. See DeleteElementsCommand::Execute.
static bool BringFloorPlanToFrontToDeleteMarkers (const GS::Array<API_Guid>& elemGuids, API_WindowInfo& window)
{
    if (ACAPI_Window_GetCurrentWindow (&window) != NoError) {
        return false;
    }
    switch (window.typeID) {
        case APIWind_SectionID:
        case APIWind_ElevationID:
        case APIWind_InteriorElevationID:
        case APIWind_DetailID:
        case APIWind_WorksheetID:
        case APIWind_DocumentFrom3DID:
            break;
        default:
            return false;
    }
    API_DatabaseInfo database = {};
    bool hasMarker = false;
    for (const API_Guid& elemGuid : elemGuids) {
        API_Elem_Head head = {};
        if (ChangeToContainingDatabase (elemGuid, database) != NoError || !LoadElementHeaderByGuid (elemGuid, head)) {
            continue;
        }
        switch (GetElemTypeId (head)) {
            case API_CutPlaneID:
            case API_ElevationID:
            case API_InteriorElevationID:
            case API_DetailID:
            case API_WorksheetID:
                hasMarker = true;
                break;
            default:
                break;
        }
        if (hasMarker) {
            break;
        }
    }
    API_DatabaseInfo front = window;
    ACAPI_Database_ChangeCurrentDatabase (&front);
    if (!hasMarker) {
        return false;
    }
    API_WindowInfo floorPlan = {};
    floorPlan.typeID = APIWind_FloorPlanID;
    return ACAPI_Window_ChangeWindow (&floorPlan) == NoError;
}

GS::ObjectState DeleteElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);
    const bool dryRun = IsDryRun (parameters);

    const GS::Array<API_Guid> elemGuids = elements.Transform<API_Guid> (GetGuidFromElementsArrayItem);

    // A guid that is not in the project must not reach ACAPI_Element_Delete:
    // listed after an existing element it makes the whole call fail, the
    // undoable command rolls back and that existing element stays in the
    // project (#749). Such guids are left out of the calls and reported as
    // APIERR_BADID below.
    //
    // The zones of the call are deleted before everything else (#901). An automatic
    // zone is recomputed from its bounding elements when one of them is deleted, and
    // when the room is no longer closed Archicad opens its modal "No closed polygon
    // found around the clicked point" dialog - which blocks this command, and every
    // later one, until someone clicks it in Archicad. One ACAPI_Element_Delete call
    // with the walls listed before their zone opened that dialog, while deleting the
    // zone first in a call of its own did not; so the zones get a call of their own,
    // before the rest, within the same undoable command.
    //
    // Each element is checked and deleted with the database that contains it as the
    // current database, and the starting database is put back at the end, so the front
    // window stays: ACAPI_Element_Delete did not delete a Dimension of the floor plan
    // while the 3D window was the current one, nor a Text of a worksheet while another
    // worksheet was (#1473). So the elements other than zones get one call for each
    // database that contains some of them.
    //
    // In each database the cameras get a call of their own, before the other elements
    // (#3432): one call with a camera and its Camera Set failed with APIERR_BADID and
    // deleted neither (most likely the set takes its cameras with it, so a camera guid of
    // the call no longer exists, as in #749), while the camera and then the set, one by
    // one, were deleted.
    //
    // Deleting the marker of a section, elevation, interior elevation, detail or worksheet while
    // a viewpoint window is in front ended Archicad inside ACAPI_Element_Delete (an
    // ACCESS_VIOLATION after an assertion, tool_default_properties_in_section_window.json, whose
    // section the runner deletes with its window still in front). Then the floor plan is brought to
    // the front for the call, and the viewpoint window again afterwards when it is still there.
    API_WindowInfo viewpointWindow = {};
    const bool movedFromViewpointWindow = !dryRun && BringFloorPlanToFrontToDeleteMarkers (elemGuids, viewpointWindow);
    const GS::OnExit restoreViewpointWindow ([&] () {
        API_DatabaseInfo stillThere = viewpointWindow;
        if (movedFromViewpointWindow && ACAPI_Window_GetDatabaseInfo (&stillThere) == NoError) {
            ACAPI_Window_ChangeWindow (&viewpointWindow);
        }
    });

    API_DatabaseInfo startingDatabase = {};
    const bool hasStartingDatabase = ACAPI_Database_GetCurrentDatabase (&startingDatabase) == NoError;
    API_DatabaseInfo currentDatabase = startingDatabase;
    const GS::OnExit restoreDatabase ([&] () {
        if (hasStartingDatabase) {
            ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
        }
    });
    const auto changeToContainingDatabase = [&] (const API_Guid& elemGuid) {
        if (hasStartingDatabase) {
            ChangeToContainingDatabase (elemGuid, currentDatabase);
        }
    };

    GS::Array<bool> existedBeforeDelete;
    GS::Array<API_Guid> hiddenByRenovation;
    GS::Array<API_Guid> databaseIdsOfHiddenGuids;
    GS::HashTable<API_Guid, GS::Array<API_Guid>> hiddenGuidsByDatabaseId;
    GS::Array<API_Guid> zoneGuids;
    GS::Array<API_Guid> databaseIdsOfOtherGuids;
    GS::HashTable<API_Guid, GS::Array<API_Guid>> otherGuidsByDatabaseId;
    GS::HashSet<API_Guid> cameraGuids;
    ElementChangeReporter changeReporter;
    for (const API_Guid& elemGuid : elemGuids) {
        changeToContainingDatabase (elemGuid);
        API_Elem_Head elemHead = {};
        const bool exists = LoadElementHeaderByGuid (elemGuid, elemHead);
        existedBeforeDelete.Push (exists);
        if (!exists) {
            continue;
        }
        changeReporter.Add (elemGuid);
        const API_Guid databaseId = DatabaseIdResolver::Instance ().GetIdOfDatabase (currentDatabase);
        if (!ACAPI_Element_Filter (elemGuid, APIFilt_IsVisibleByRenovation)) {
            hiddenByRenovation.Push (elemGuid);
            if (!hiddenGuidsByDatabaseId.ContainsKey (databaseId)) {
                databaseIdsOfHiddenGuids.Push (databaseId);
                hiddenGuidsByDatabaseId.Add (databaseId, {});
            }
            hiddenGuidsByDatabaseId[databaseId].Push (elemGuid);
        }
        if (GetElemTypeId (elemHead) == API_ZoneID) {
            zoneGuids.Push (elemGuid);
        } else {
            if (GetElemTypeId (elemHead) == API_CameraID) {
                cameraGuids.Add (elemGuid);
            }
            if (!otherGuidsByDatabaseId.ContainsKey (databaseId)) {
                databaseIdsOfOtherGuids.Push (databaseId);
                otherGuidsByDatabaseId.Add (databaseId, {});
            }
            otherGuidsByDatabaseId[databaseId].Push (elemGuid);
        }
    }

    // Archicad deletes some elements together with the element they belong to: the railings
    // placed on the edge of a slab, roof, wall or stair (their nodes have isStatic false), the
    // doors, windows and openings of a wall or slab, the skylights of a roof (#3248). The API
    // gives no link from a host to them, so the elements of these types in each database the
    // call deletes in are listed before the deletion, and those of them that are gone after it
    // and were not asked for are reported as deletedDependentElements.
    GS::HashSet<API_Guid> requestedGuids;
    for (const API_Guid& elemGuid : elemGuids) {
        requestedGuids.Add (elemGuid);
    }
    const auto listDependentCandidates = [&] () {
        GS::Array<API_Guid> candidates;
        for (const API_ElemTypeID typeId : { API_RailingID, API_DoorID, API_WindowID, API_SkylightID, API_OpeningID }) {
            GS::Array<API_Guid> guidsOfType;
            if (ACAPI_Element_GetElemList (typeId, &guidsOfType) != NoError) {
                continue;
            }
            for (const API_Guid& guid : guidsOfType) {
                if (!requestedGuids.Contains (guid)) {
                    candidates.Push (guid);
                }
            }
        }
        return candidates;
    };
    GS::Array<API_Guid> deletedDependentGuids;

    // The elements a renovation filter hides are shown by another of the project's filters while they
    // are deleted, and each filter is put back afterwards. The filter that counts is the one of the
    // database an element is deleted in: the floor plan's for a model element, even with the 3D window
    // in front, whose own filter may show it (#3310). So the check (in the loop above) and the switch
    // are made with that database current. A viewpoint that does not rebuild itself would ask about a
    // change of its filter in a modal dialog, so with one in front, or as an element's database, no
    // filter is changed.
    struct ChangedRenovationFilter {
        API_DatabaseInfo database;
        API_Guid ownFilter;
    };
    GS::Array<ChangedRenovationFilter> changedRenovationFilters;
    // The hidden elements of the databases whose filter was changed to show them, for their error.
    GS::HashSet<API_Guid> shownByRenovationFilter;
    if (hasStartingDatabase) {
        currentDatabase = startingDatabase;
        ACAPI_Database_ChangeCurrentDatabase (&currentDatabase);
    }
    const bool mayChangeRenovationFilter = !dryRun && !GetNonAutoRebuildViewpointOfCurrentWindow ().HasValue ();
    // The front window's own filter, read before any change: setting the filter of another database
    // with the 3D window in front changes the 3D window's filter too, so it is put back last.
    API_Guid frontWindowFilter = APINULLGuid;
    const bool hasFrontWindowFilter = hasStartingDatabase && ACAPI_Renovation_GetActualRenovationFilter (&frontWindowFilter) == NoError;
    if (mayChangeRenovationFilter) {
        for (const API_Guid& databaseId : databaseIdsOfHiddenGuids) {
            const GS::Array<API_Guid>& hiddenGuids = hiddenGuidsByDatabaseId[databaseId];
            changeToContainingDatabase (hiddenGuids.GetFirst ());
            // The element's own database may be such a viewpoint too (a 2D element of a section that
            // does not rebuild itself, with the floor plan in front), whose filter is left alone.
            if (GetNonAutoRebuildViewpointOfCurrentWindow ().HasValue ()) {
                continue;
            }
            API_Guid ownFilter = APINULLGuid;
            if (ACAPI_Renovation_GetActualRenovationFilter (&ownFilter) == NoError &&
                ShowByRenovationFilter (hiddenGuids, ownFilter) != APINULLGuid) {
                changedRenovationFilters.Push ({ currentDatabase, ownFilter });
                for (const API_Guid& guid : hiddenGuids) {
                    shownByRenovationFilter.Add (guid);
                }
            }
        }
    }
    // ShowByRenovationFilter sets filters also when none of them shows the elements, and with the 3D
    // window in front that changes the 3D window's filter too, so it is put back whenever one was tried.
    const bool renovationFilterTried = mayChangeRenovationFilter && !databaseIdsOfHiddenGuids.IsEmpty ();
    GSErrCode deleteErr = NoError;
    if (!zoneGuids.IsEmpty () || !databaseIdsOfOtherGuids.IsEmpty ()) {
        CallUndoableCommandUnlessDryRun (dryRun, "DeleteElementsCommand", [&]() {
            if (!zoneGuids.IsEmpty ()) {
                changeToContainingDatabase (zoneGuids.GetFirst ());
                deleteErr = ACAPI_Element_Delete (zoneGuids);
            }
            for (const API_Guid& databaseId : databaseIdsOfOtherGuids) {
                const GS::Array<API_Guid>& otherGuids = otherGuidsByDatabaseId[databaseId];
                changeToContainingDatabase (otherGuids.GetFirst ());
                const GS::Array<API_Guid> candidates = listDependentCandidates ();
                GS::Array<API_Guid> camerasOfDatabase;
                GS::Array<API_Guid> restOfDatabase;
                for (const API_Guid& elemGuid : otherGuids) {
                    (cameraGuids.Contains (elemGuid) ? camerasOfDatabase : restOfDatabase).Push (elemGuid);
                }
                for (const GS::Array<API_Guid>* guidsToDelete : { &camerasOfDatabase, &restOfDatabase }) {
                    if (guidsToDelete->IsEmpty ()) {
                        continue;
                    }
                    const GSErrCode otherErr = ACAPI_Element_Delete (*guidsToDelete);
                    if (deleteErr == NoError) {
                        deleteErr = otherErr;
                    }
                }
                for (const API_Guid& candidate : candidates) {
                    API_Elem_Head candidateHead = {};
                    if (!LoadElementHeaderByGuid (candidate, candidateHead)) {
                        deletedDependentGuids.Push (candidate);
                    }
                }
            }

            return deleteErr;
        });
    }
    for (ChangedRenovationFilter& changed : changedRenovationFilters) {
        currentDatabase = changed.database;
        ACAPI_Database_ChangeCurrentDatabase (&currentDatabase);
        ACAPI_Renovation_SetActualRenovationFilter (&changed.ownFilter);
    }
    if (renovationFilterTried && hasFrontWindowFilter) {
        currentDatabase = startingDatabase;
        ACAPI_Database_ChangeCurrentDatabase (&currentDatabase);
        API_Guid filterNow = APINULLGuid;
        if (ACAPI_Renovation_GetActualRenovationFilter (&filterNow) == NoError && filterNow != frontWindowFilter) {
            ACAPI_Renovation_SetActualRenovationFilter (&frontWindowFilter);
        }
    }

    if (!dryRun) {
        changeReporter.Report ();
    }

    GS::ObjectState response;
    AddDryRunField (response, dryRun);
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    // ACAPI_Element_Delete reports NoError even when it skips elements it is
    // not allowed to delete (locked layer, locked element, teamwork access),
    // so success is decided per element by whether the element is really gone
    // afterwards. An element that existed and is gone is the asked-for outcome
    // however it got there: deleted by this call or deleted with its owner.
    for (UIndex i = 0; i < elemGuids.GetSize (); ++i) {
        if (!existedBeforeDelete[i]) {
            executionResults (CreateFailedExecutionResult (APIERR_BADID, "The element was not deleted, because it does not exist."));
            continue;
        }

        // With dryRun every existing element is still there, and the checks below say
        // whether the deletion would skip it.
        const API_Guid& elemGuid = elemGuids[i];
        changeToContainingDatabase (elemGuid);
        API_Elem_Head elemHead = {};
        if (!LoadElementHeaderByGuid (elemGuid, elemHead)) {
            executionResults (CreateSuccessfulExecutionResult ());
            continue;
        }

        // A hidden layer makes the element not editable too, so the layer is asked
        // first, or the element would be reported as locked itself (#4107).
        GS::UniString layerReason;
        const GSErrCode layerError = GetLayerChangeError (elemHead.layer, layerReason);
        if (layerError != NoError) {
            executionResults (CreateFailedExecutionResult (layerError, "The element was not deleted, because " + layerReason + "."));
        } else if (!ACAPI_Element_Filter (elemGuid, APIFilt_IsEditable)) {
            executionResults (CreateFailedExecutionResult (APIERR_GENERAL, "The element was not deleted, because " + DescribeNotEditableElement () + "."));
        } else if (dryRun) {
            executionResults (CreateDryRunExecutionResult ("wouldDelete"));
        } else if (hiddenByRenovation.Contains (elemGuid)) {
            executionResults (CreateFailedExecutionResult (APIERR_GENERAL, shownByRenovationFilter.Contains (elemGuid)
                ? GS::UniString ("The element was not deleted. The renovation filter of the current window hides it, and it was not deleted under the project's filter that shows it either.")
                : GS::UniString ("The element was not deleted, because the renovation filter of the current window hides it and no renovation filter of the project shows it there (or the window is a viewpoint that does not rebuild itself, whose filter is left alone). Bring a window to the front whose renovation filter shows it.")));
        } else {
            executionResults (CreateFailedExecutionResult (deleteErr != NoError ? deleteErr : APIERR_GENERAL, "Failed to delete the element."));
        }
    }

    if (!dryRun && !deletedDependentGuids.IsEmpty ()) {
        const auto& deletedDependentElements = response.AddList<GS::ObjectState> ("deletedDependentElements");
        for (const API_Guid& guid : deletedDependentGuids) {
            deletedDependentElements (CreateElementIdObjectState (guid));
        }
    }

    return response;
}

DeleteSelectedElementsCommand::DeleteSelectedElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteSelectedElementsCommand::GetName () const
{
    return "DeleteSelectedElements";
}

GS::Optional<GS::UniString> DeleteSelectedElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "dryRun": {
                "$ref": "#/DryRun"
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> DeleteSelectedElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "description": "The result of the execution. A real run answers success, with error when it failed; a dry run also answers dryRun, and the elements it would delete.",
        "properties": {
            "dryRun": {
                "$ref": "#/DryRunFlag"
            },
            "success": {
                "type": "boolean"
            },
            "error": {
                "$ref": "#/Error"
            },
            "wouldDelete": {
                "type": "boolean",
                "description": "Only on a dry run that passed the checks: true when at least one element is selected."
            },
            "elements": {
                "$ref": "#/Elements",
                "description": "Only on a dry run: the selected elements (for a marquee, the ones it touches). A real run deletes them, together with the other members of their groups when Suspend Groups is off and the elements linked to them (labels, dimensions, ...)."
            }
        },
        "additionalProperties": false,
        "required": [
            "success"
        ]
    })";
}

GS::ObjectState DeleteSelectedElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    if (IsDryRun (parameters)) {
        // Archicad deletes the selection as a whole or not at all: one selected element it does
        // not let the user edit (locked, on a locked layer, not reserved in Teamwork) stops it.
        API_SelectionInfo selectionInfo = {};
        GS::Array<API_Neig> selectedNeigs;
        GSErrCode err = ACAPI_Selection_Get (&selectionInfo, &selectedNeigs, false);
        BMKillHandle (reinterpret_cast<GSHandle*> (&selectionInfo.marquee.coords));
        if (err != NoError && err != APIERR_NOSEL) {
            GS::ObjectState result = CreateFailedExecutionResult (err, "Failed to get the selected elements.");
            AddDryRunField (result, true);
            return result;
        }

        API_SelectionInfo editableSelectionInfo = {};
        GS::Array<API_Neig> editableNeigs;
        err = ACAPI_Selection_Get (&editableSelectionInfo, &editableNeigs, true);
        BMKillHandle (reinterpret_cast<GSHandle*> (&editableSelectionInfo.marquee.coords));
        if (err != NoError && err != APIERR_NOSEL) {
            GS::ObjectState result = CreateFailedExecutionResult (err, "Failed to get the selected elements.");
            AddDryRunField (result, true);
            return result;
        }

        GS::ObjectState result;
        if (editableNeigs.GetSize () < selectedNeigs.GetSize ()) {
            result = CreateFailedExecutionResult (APIERR_NOTMINE, "At least one selected element cannot be edited (it is locked, on a locked layer or not reserved), so Archicad would delete none of them.");
        } else {
            result = GS::ObjectState ("success", true, "wouldDelete", !selectedNeigs.IsEmpty ());
        }
        AddDryRunField (result, true);
        const auto& elements = result.AddList<GS::ObjectState> ("elements");
        for (const API_Neig& neig : selectedNeigs) {
            elements (CreateElementIdObjectState (neig.guid));
        }
        return result;
    }

    // The selected elements are read before they are deleted, so the deleted ones can be
    // reported to the notification clients. Only needed when a client wants them.
    ElementChangeReporter changeReporter;
    if (AddElementNotificationClientCommand::HasClientToNotifyOnModification ()) {
        API_SelectionInfo selectionInfo = {};
        GS::Array<API_Neig> selectedNeigs;
        ACAPI_Selection_Get (&selectionInfo, &selectedNeigs, false);
        // The marquee polygon handle is owned by the caller (same as the Selection_Manager DevKit example).
        BMKillHandle (reinterpret_cast<GSHandle*> (&selectionInfo.marquee.coords));
        for (const API_Neig& neig : selectedNeigs) {
            changeReporter.Add (neig.guid);
        }
    }

    GSErrCode err = ACAPI_CallUndoableCommand ("DeleteSelectedElementsCommand", [&]() {
        return ACAPI_Element_DeleteSelected ();
    });

    changeReporter.Report ();

    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to delete the selected elements.");
    }

    return CreateSuccessfulExecutionResult ();
}

LockElementsCommand::LockElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String LockElementsCommand::GetName () const
{
    return "LockElements";
}

GS::Optional<GS::UniString> LockElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> LockElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState LockElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GSErrCode err = NoError;

    const GS::Array<API_Guid> elemGuids = elements.Transform<API_Guid> (GetGuidFromElementsArrayItem);
    ElementChangeReporter changeReporter (elemGuids);

    ACAPI_CallUndoableCommand ("LockElementsCommand", [&]() {
        err = ACAPI_Grouping_Tool (elemGuids, APITool_Lock, nullptr);
        return err;
    });

    if (err == NoError) {
        for (const API_Guid& elemGuid : elemGuids) {
            changeReporter.MarkChanged (elemGuid);
        }
    }
    changeReporter.Report ();

    return err == NoError
        ? CreateSuccessfulExecutionResult ()
        : CreateFailedExecutionResult (err, "Failed to lock elements.");
}

UnlockElementsCommand::UnlockElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String UnlockElementsCommand::GetName () const
{
    return "UnlockElements";
}

GS::Optional<GS::UniString> UnlockElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> UnlockElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState UnlockElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GSErrCode err = NoError;

    const GS::Array<API_Guid> elemGuids = elements.Transform<API_Guid> (GetGuidFromElementsArrayItem);
    ElementChangeReporter changeReporter (elemGuids);

    ACAPI_CallUndoableCommand ("UnlockElementsCommand", [&]() {
        err = ACAPI_Grouping_Tool (elemGuids, APITool_Unlock, nullptr);
        return err;
    });

    if (err == NoError) {
        for (const API_Guid& elemGuid : elemGuids) {
            changeReporter.MarkChanged (elemGuid);
        }
    }
    changeReporter.Report ();

    return err == NoError
        ? CreateSuccessfulExecutionResult ()
        : CreateFailedExecutionResult (err, "Failed to unlock elements.");
}

RefreshElementsCommand::RefreshElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String RefreshElementsCommand::GetName () const
{
    return "RefreshElements";
}

GS::Optional<GS::UniString> RefreshElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            },
            "force": {
                "type": "boolean",
                "description": "Forces the rebuild of GDL-based elements, which runs their parameter script. The default is false."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> RefreshElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

// ACAPI_Element_RefreshElement is a non-undoable data structure modifier, so,
// like the hotlink node functions in UpdateHotlinks, it is not wrapped in
// ACAPI_CallUndoableCommand.
GS::ObjectState RefreshElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    bool force = false;
    parameters.Get ("force", force);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    for (const GS::ObjectState& element : elements) {
        const API_Guid elemGuid = GetGuidFromElementsArrayItem (element);

        // The header is read from the current database, so an element of
        // another database (or a deleted one) is reported here instead of
        // being passed to the refresh with an incomplete header.
        API_Elem_Head elemHead = {};
        if (!LoadElementHeaderByGuid (elemGuid, elemHead)) {
            executionResults (CreateFailedExecutionResult (APIERR_BADID, "The element was not found in the current database (the floor plan, section or detail window that is open)."));
            continue;
        }

        const GSErrCode err = ACAPI_Element_RefreshElement (&elemHead, &force);
        if (err != NoError) {
            executionResults (CreateFailedExecutionResult (err, "Failed to refresh the element."));
            continue;
        }
        executionResults (CreateSuccessfulExecutionResult ());
    }

    return response;
}

GetElementPreviewImageCommand::GetElementPreviewImageCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetElementPreviewImageCommand::GetName () const
{
    return "GetElementPreviewImage";
}

GS::Optional<GS::UniString> GetElementPreviewImageCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementId": {
                "$ref": "#/ElementId"
            },
            "imageType": {
                "type": "string",
                "description": "The type of the preview image. Default is 3D.",
                "enum": ["2D", "Section", "3D"]
            },
            "format": {
                "type": "string",
                "description": "The image format. Default is png.",
                "enum": ["png", "jpg"]
            },
            "width": {
                "type": "integer",
                "description": "The width of the preview image in pixels. Default is 128."
            },
            "height": {
                "type": "integer",
                "description": "The height of the preview image in pixels. Default is 128."
            }
        },
        "additionalProperties": false,
        "required": [
            "elementId"
        ]
    })";
}

GS::Optional<GS::UniString> GetElementPreviewImageCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "previewImage": {
                "type": "string",
                "description": "The base64 encoded preview image."
            }
        },
        "additionalProperties": false,
        "required": [
            "previewImage"
        ]
    })";
}

GS::ObjectState GetElementPreviewImageCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    API_VisualOverriddenImage image = {};
    image.view = APIImage_Model3D;
    GS::UniString imageTypeStr;
    if (parameters.Get ("imageType", imageTypeStr)) {
        if (imageTypeStr == "2D") {
            image.view = APIImage_Model2D;
        } else if (imageTypeStr == "Section") {
            image.view = APIImage_Section;
        } else if (imageTypeStr == "3D") {
            image.view = APIImage_Model3D;
        } else {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid imageType parameter.");
        }
    }

    NewDisplay::NativeImage::Encoding encoding = NewDisplay::NativeImage::Encoding::PNG;
    GS::UniString formatStr;
    if (parameters.Get ("format", formatStr)) {
        if (formatStr == "png") {
            encoding = NewDisplay::NativeImage::Encoding::PNG;
        } else if (formatStr == "jpg") {
            encoding = NewDisplay::NativeImage::Encoding::JPEG;
        } else {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid format parameter.");
        }
    }

    UInt32 width = 128;
    UInt32 height = 128;
    parameters.Get ("width", width);
    parameters.Get ("height", height);

    NewDisplay::NativeImage nativeImage (width, height, 32, nullptr);
    image.nativeImagePtr = &nativeImage;
    GSErrCode err = ACAPI_GraphicalOverride_GetVisualOverriddenImage (GetGuidFromElementsArrayItem (parameters), &image);
    BMhFree (image.vectorImageHandle);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get element preview image.");
    }

    GS::MemoryOChannel32 memChannel (GS::MemoryOChannel32::BMAllocation);
    if (!nativeImage.Encode (memChannel, encoding)) {
        return CreateErrorResponse (APIERR_GENERAL, "Failed to encode element preview image.");
    }

    auto str = Base64Converter::Encode (memChannel.GetDestination (), memChannel.GetDataSize ());
    str.DeleteAll (GS::UniChar(char('\n')));
    return GS::ObjectState ("previewImage", str);
}

GetRoomImageCommand::GetRoomImageCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetRoomImageCommand::GetName () const
{
    return "GetRoomImage";
}

GS::Optional<GS::UniString> GetRoomImageCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "zoneId": {
                "$ref": "#/ElementId"
            },
            "format": {
                "type": "string",
                "description": "The image format. Default is png.",
                "enum": ["png", "jpg"]
            },
            "width": {
                "type": "integer",
                "description": "The width of the preview image in pixels. Default is 256."
            },
            "height": {
                "type": "integer",
                "description": "The height of the preview image in pixels. Default is 256."
            },
            "offset": {
                "type": "number",
                "description": "Offset of the clip polygon from the edge of the zone. Default is 0.001."
            },
            "scale": {
                "type": "number",
                "description": "Scale of the view (e.g. 0.005 for 1:200). Default is 0.005."
            },
            "backgroundColor": {
                "$ref": "#/ColorRGB",
                "description": "Background color of the generated image. Default is white (1.0, 1.0, 1.0)."
            }
        },
        "additionalProperties": false,
        "required": [
            "zoneId"
        ]
    })";
}

GS::Optional<GS::UniString> GetRoomImageCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "roomImage": {
                "type": "string",
                "description": "The base64 encoded room image."
            }
        },
        "additionalProperties": false,
        "required": [
            "roomImage"
        ]
    })";
}

GS::ObjectState GetRoomImageCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    API_RoomImage image = {};
    image.roomGuid = GetGuidFromArrayItem ("zoneId", parameters);
    image.viewType = APIImage_Model2D;

    NewDisplay::NativeImage::Encoding encoding = NewDisplay::NativeImage::Encoding::PNG;
    GS::UniString formatStr;
    if (parameters.Get ("format", formatStr)) {
        if (formatStr == "png") {
            encoding = NewDisplay::NativeImage::Encoding::PNG;
        } else if (formatStr == "jpg") {
            encoding = NewDisplay::NativeImage::Encoding::JPEG;
        } else {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid format parameter.");
        }
    }

    UInt32 width = 256;
    UInt32 height = 256;
    parameters.Get ("width", width);
    parameters.Get ("height", height);

    image.offset = 0.001;
    parameters.Get ("offset", image.offset);

    image.scale = 0.005;
    parameters.Get ("scale", image.scale);

    image.backgroundColor = {1.0, 1.0, 1.0};
    GetColor(parameters, "backgroundColor", image.backgroundColor);

    NewDisplay::NativeImage nativeImage (width, height, 32, nullptr);
    image.nativeImagePtr = &nativeImage;
    GSErrCode err = ACAPI_Element_GetRoomImage (&image);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get room image.");
    }

    GS::MemoryOChannel32 memChannel (GS::MemoryOChannel32::BMAllocation);
    if (!nativeImage.Encode (memChannel, encoding)) {
        return CreateErrorResponse (APIERR_GENERAL, "Failed to encode room image.");
    }

    auto str = Base64Converter::Encode (memChannel.GetDestination (), memChannel.GetDataSize ());
    str.DeleteAll (GS::UniChar(char('\n')));
    return GS::ObjectState ("roomImage", str);
}

// TriangulatePolygonsOfElements

// ACAPI_Polygon_TriangulatePoly is the Archicad 27+ name (ACAPI_Goodies.h); Archicad 25/26 reach the
// same function through the untyped ACAPI_Goodies dispatcher with APIAny_TriangulatePolyID, the same
// split the TAPIR_Polygon_* wrappers in ExtendedElementCommands.cpp make.
static GSErrCode TAPIR_Polygon_TriangulatePoly (API_ElementMemo* memo, API_Coord*** coords)
{
#ifdef ServerMainVers_2700
    return ACAPI_Polygon_TriangulatePoly (memo, coords);
#else
    return ACAPI_Goodies (APIAny_TriangulatePolyID, memo, coords);
#endif
}

// The element types whose memo coords hold one plan polygon with holes, as GetDetailsOfElements
// reads it: the outline of a Slab, Zone, Hatch or Mesh, and the outline (single-plane) or contour
// (multi-plane) of a Roof.
static bool HasTriangulablePolygon (API_ElemTypeID typeId)
{
    switch (typeId) {
        case API_SlabID:
        case API_ZoneID:
        case API_HatchID:
        case API_MeshID:
        case API_RoofID:
            return true;
        default:
            return false;
    }
}

// Decomposes one face of a body into convex polygons from its own vertex loops (`contours` as
// ReadBodyPolygonContours gives them, `vertices` the body's vertices in world coordinates), for a
// face ACAPI_ModelAccess_DecomposePgon gives nothing for. A face without holes that is convex
// already is added as it is; any other face is laid onto its plane, triangulated like the plan
// polygons of TriangulatePolygonsOfElements (TAPIR_Polygon_TriangulatePoly), and its triangles
// are lifted back onto the plane; a face without holes that Archicad does not triangulate is cut
// into triangles here (ear clipping), so a face of a curved surface is not left out (#4254).
// False when the face gives no convex polygon, with `failure` saying why.
static bool DecomposeFaceIntoConvexPolygons (const GS::Array<GS::Array<Int32>>& contours, const GS::Array<API_Coord3D>& vertices, GS::Array<GS::ObjectState>& convexPolygons, GS::UniString& failure)
{
    const auto samePoint = [] (const API_Coord3D& a, const API_Coord3D& b) {
        return std::fabs (a.x - b.x) < 1e-9 && std::fabs (a.y - b.y) < 1e-9 && std::fabs (a.z - b.z) < 1e-9;
    };

    // The loops without unknown or repeated vertices; a hole of fewer than 3 vertices is left out,
    // and so are empty loops before the outer one (an edge list that starts with a separator).
    GS::Array<GS::Array<API_Coord3D>> loops;
    for (UIndex c = 0; c < contours.GetSize (); ++c) {
        if (loops.IsEmpty () && contours[c].IsEmpty ()) {
            continue;
        }
        GS::Array<API_Coord3D> loop;
        for (Int32 vertexIndex : contours[c]) {
            if (vertexIndex < 0 || vertexIndex >= static_cast<Int32> (vertices.GetSize ())) {
                continue;
            }
            if (loop.IsEmpty () || !samePoint (loop.GetLast (), vertices[vertexIndex])) {
                loop.Push (vertices[vertexIndex]);
            }
        }
        while (loop.GetSize () > 1 && samePoint (loop.GetLast (), loop[0])) {
            loop.Pop ();
        }
        if (loop.GetSize () < 3) {
            if (loops.IsEmpty ()) {
                failure = GS::UniString::Printf ("Its outer contour has %d distinct vertices, fewer than 3.", static_cast<Int32> (loop.GetSize ()));
                return false;
            }
            continue;
        }
        loops.Push (loop);
    }
    if (loops.IsEmpty ()) {
        failure = "It has no edges in the 3D model.";
        return false;
    }
    const GS::Array<API_Coord3D>& outer = loops[0];

    // The face's normal (Newell's method, along which the outer loop turns counterclockwise) and
    // two axes u, v in its plane with u x v = n, so the outer loop is counterclockwise in (u, v).
    double nx = 0.0, ny = 0.0, nz = 0.0;
    for (UIndex i = 0; i < outer.GetSize (); ++i) {
        const API_Coord3D& a = outer[i];
        const API_Coord3D& b = outer[(i + 1) % outer.GetSize ()];
        nx += (a.y - b.y) * (a.z + b.z);
        ny += (a.z - b.z) * (a.x + b.x);
        nz += (a.x - b.x) * (a.y + b.y);
    }
    const double nLength = std::sqrt (nx * nx + ny * ny + nz * nz);
    if (nLength < 1e-12) {
        failure = "Its outer contour encloses no area.";
        return false;
    }
    nx /= nLength; ny /= nLength; nz /= nLength;
    // u is perpendicular to the normal, from the world axis least aligned with it.
    double ax = 0.0, ay = 0.0, az = 0.0;
    if (std::fabs (nx) <= std::fabs (ny) && std::fabs (nx) <= std::fabs (nz)) {
        ax = 1.0;
    } else if (std::fabs (ny) <= std::fabs (nz)) {
        ay = 1.0;
    } else {
        az = 1.0;
    }
    double ux = ay * nz - az * ny, uy = az * nx - ax * nz, uz = ax * ny - ay * nx;
    const double uLength = std::sqrt (ux * ux + uy * uy + uz * uz);
    ux /= uLength; uy /= uLength; uz /= uLength;
    const double vx = ny * uz - nz * uy, vy = nz * ux - nx * uz, vz = nx * uy - ny * ux;
    const API_Coord3D origin = outer[0];
    const auto toPlane = [&] (const API_Coord3D& p, double vSign) {
        const double dx = p.x - origin.x, dy = p.y - origin.y, dz = p.z - origin.z;
        return API_Coord { dx * ux + dy * uy + dz * uz, vSign * (dx * vx + dy * vy + dz * vz) };
    };
    const auto fromPlane = [&] (const API_Coord& c, double vSign) {
        const double cv = vSign * c.y;
        return API_Coord3D { origin.x + c.x * ux + cv * vx, origin.y + c.x * uy + cv * vy, origin.z + c.x * uz + cv * vz };
    };

    if (loops.GetSize () == 1) {
        bool isConvex = true;
        const UIndex n = outer.GetSize ();
        for (UIndex i = 0; i < n && isConvex; ++i) {
            const API_Coord a = toPlane (outer[i], 1.0);
            const API_Coord b = toPlane (outer[(i + 1) % n], 1.0);
            const API_Coord c = toPlane (outer[(i + 2) % n], 1.0);
            if ((b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x) < -1e-9) {
                isConvex = false;
            }
        }
        if (isConvex) {
            GS::ObjectState polygonOS;
            const auto& polygonVertices = polygonOS.AddList<GS::ObjectState> ("vertices");
            for (const API_Coord3D& p : outer) {
                polygonVertices (Create3DCoordinateObjectState (p));
            }
            convexPolygons.Push (polygonOS);
            return true;
        }
    }

    // Triangulated as a plan polygon with holes: the coordinates from item 1, each loop closed by
    // repeating its first point, pends the index of each loop's last point. Should Archicad refuse
    // the loops' orientation, they are tried once more mirrored (v reversed), which reverses it.
    for (const double vSign : { 1.0, -1.0 }) {
        API_ElementMemo memo = {};
        const GS::OnExit memoGuard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
        Int32 nCoords = 0;
        for (const GS::Array<API_Coord3D>& loop : loops) {
            nCoords += static_cast<Int32> (loop.GetSize ()) + 1;
        }
        memo.coords = reinterpret_cast<API_Coord**> (BMAllocateHandle ((nCoords + 1) * sizeof (API_Coord), ALLOCATE_CLEAR, 0));
        memo.pends = reinterpret_cast<Int32**> (BMAllocateHandle ((static_cast<Int32> (loops.GetSize ()) + 1) * sizeof (Int32), ALLOCATE_CLEAR, 0));
        if (memo.coords == nullptr || memo.pends == nullptr) {
            failure = "Out of memory.";
            return false;
        }
        Int32 k = 0;
        (*memo.pends)[0] = 0;
        for (UIndex c = 0; c < loops.GetSize (); ++c) {
            for (const API_Coord3D& p : loops[c]) {
                (*memo.coords)[++k] = toPlane (p, vSign);
            }
            (*memo.coords)[++k] = toPlane (loops[c][0], vSign);
            (*memo.pends)[c + 1] = k;
        }

        API_Coord** triangleCoords = nullptr;
        const GSErrCode err = TAPIR_Polygon_TriangulatePoly (&memo, &triangleCoords);
        const GS::OnExit coordsGuard ([&triangleCoords] () {
            if (triangleCoords != nullptr) {
                BMKillHandle (reinterpret_cast<GSHandle*> (&triangleCoords));
            }
        });
        if (err != NoError || triangleCoords == nullptr) {
            continue;
        }

        const USize nPolygonsBefore = convexPolygons.GetSize ();
        const GSSize nTriangleCoords = BMhGetSize (reinterpret_cast<GSHandle> (triangleCoords)) / sizeof (API_Coord);
        // As in Execute: should item 0 be left unused, the triangles start at item 1.
        const GSSize firstIndex = nTriangleCoords % 3 == 1 ? 1 : 0;
        for (GSSize i = firstIndex; i + 2 < nTriangleCoords; i += 3) {
            GS::ObjectState polygonOS;
            const auto& polygonVertices = polygonOS.AddList<GS::ObjectState> ("vertices");
            for (GSSize j = 0; j < 3; ++j) {
                polygonVertices (Create3DCoordinateObjectState (fromPlane ((*triangleCoords)[i + j], vSign)));
            }
            convexPolygons.Push (polygonOS);
        }
        if (convexPolygons.GetSize () > nPolygonsBefore) {
            return true;
        }
    }

    if (loops.GetSize () > 1) {
        failure = GS::UniString::Printf ("Archicad did not triangulate it (an outer contour of %d vertices with %d holes).", static_cast<Int32> (outer.GetSize ()), static_cast<Int32> (loops.GetSize ()) - 1);
        return false;
    }

    // Archicad did not triangulate this face without holes (a non-convex face of a curved surface,
    // whose vertices are not quite on one plane, #4254): cut ears off its outline in the plane.
    // The outer loop turns counterclockwise in (u, v), so an ear turns left; when no proper ear is
    // left, a vertex where the outline goes straight on (or doubles back) is dropped instead.
    GS::Array<API_Coord> plane;
    for (const API_Coord3D& p : outer) {
        plane.Push (toPlane (p, 1.0));
    }
    const auto turn = [] (const API_Coord& a, const API_Coord& b, const API_Coord& c) {
        return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
    };
    GS::Array<UIndex> remaining;
    for (UIndex i = 0; i < outer.GetSize (); ++i) {
        remaining.Push (i);
    }
    GS::Array<GS::ObjectState> triangles;
    const auto addTriangle = [&] (UIndex a, UIndex b, UIndex c) {
        GS::ObjectState polygonOS;
        const auto& polygonVertices = polygonOS.AddList<GS::ObjectState> ("vertices");
        polygonVertices (Create3DCoordinateObjectState (outer[a]));
        polygonVertices (Create3DCoordinateObjectState (outer[b]));
        polygonVertices (Create3DCoordinateObjectState (outer[c]));
        triangles.Push (polygonOS);
    };
    while (remaining.GetSize () > 3) {
        const UIndex n = remaining.GetSize ();
        bool clipped = false;
        for (UIndex i = 0; i < n && !clipped; ++i) {
            const UIndex ia = remaining[(i + n - 1) % n], ib = remaining[i], ic = remaining[(i + 1) % n];
            if (turn (plane[ia], plane[ib], plane[ic]) <= 1e-12) {
                continue;
            }
            bool isEar = true;
            for (UIndex j = 0; j < n && isEar; ++j) {
                const UIndex ip = remaining[j];
                if (ip == ia || ip == ib || ip == ic) {
                    continue;
                }
                const API_Coord& p = plane[ip];
                if (turn (plane[ia], plane[ib], p) >= -1e-12 && turn (plane[ib], plane[ic], p) >= -1e-12 && turn (plane[ic], plane[ia], p) >= -1e-12) {
                    isEar = false;
                }
            }
            if (isEar) {
                addTriangle (ia, ib, ic);
                remaining.Delete (i);
                clipped = true;
            }
        }
        for (UIndex i = 0; i < n && !clipped; ++i) {
            const UIndex ia = remaining[(i + n - 1) % n], ib = remaining[i], ic = remaining[(i + 1) % n];
            if (std::fabs (turn (plane[ia], plane[ib], plane[ic])) <= 1e-12) {
                remaining.Delete (i);
                clipped = true;
            }
        }
        if (!clipped) {
            failure = GS::UniString::Printf ("Archicad did not triangulate it, and its outline of %d vertices crosses itself on its plane.", static_cast<Int32> (outer.GetSize ()));
            return false;
        }
    }
    if (remaining.GetSize () == 3 && turn (plane[remaining[0]], plane[remaining[1]], plane[remaining[2]]) > 1e-12) {
        addTriangle (remaining[0], remaining[1], remaining[2]);
    }
    if (triangles.IsEmpty ()) {
        failure = GS::UniString::Printf ("Archicad did not triangulate it, and its outline of %d vertices encloses no area on its plane.", static_cast<Int32> (outer.GetSize ()));
        return false;
    }
    for (const GS::ObjectState& triangle : triangles) {
        convexPolygons.Push (triangle);
    }
    return true;
}

// The convex polygons of the faces of the element's own 3D model. The bodies are walked like
// CollectSolidBodies does; fetching a body makes it the active body, whose polygons
// ACAPI_ModelAccess_DecomposePgon decomposes. The handle it returns holds
//   -n, -m1, i1 .. i(m1), -m2, j1 .. j(m2), ...
// n being the number of convex polygons (0 for a degenerate face), mi the number of vertices of
// the next one and i1.. its 1-based vertex indices within the body; the caller disposes it.
// A face it gives nothing for (Archicad 30 refuses it for every face, #3921) is decomposed from its
// own vertex loops by DecomposeFaceIntoConvexPolygons.
// When no convex polygon comes out, errorMessage says why (no 3D model, or which call failed for
// every face) and the returned code is not NoError, so the command never answers an empty list as
// a success (#3921). When some came out, every face and body left out is added to `leftOutFaces`
// (the "LeftOutFace" schema definition), so a partial answer never passes for a whole one (#4254).
static GSErrCode CollectConvexPolygons (const API_Elem_Head& elemHead, GS::Array<GS::ObjectState>& convexPolygons, GS::Array<GS::ObjectState>& leftOutFaces, GS::UniString& errorMessage)
{
    const auto leaveOut = [&leftOutFaces] (Int32 bodyIndex, Int32 faceIndex, const API_PgonType* pgon, Int32 nVertices, const GS::UniString& reason) {
        GS::ObjectState faceOS ("bodyIndex", bodyIndex);
        if (faceIndex >= 0) {
            faceOS.Add ("faceIndex", faceIndex);
        }
        if (pgon != nullptr) {
            faceOS.Add ("curved", (pgon->status & APIPgon_Curved) != 0);
            faceOS.Add ("vertexCount", nVertices);
        }
        faceOS.Add ("reason", reason);
        leftOutFaces.Push (faceOS);
    };

    API_ElemInfo3D info3D = {};
    GSErrCode err = ACAPI_ModelAccess_Get3DInfo (elemHead, &info3D);
    if (err != NoError) {
        errorMessage = "Failed to get the 3D model of the element.";
        return err;
    }

    Int32 nFaces = 0;
    Int32 nDecomposeFailures = 0;
    Int32 nUndecomposedFaces = 0;
    GSErrCode decomposeErr = NoError;
    GSErrCode bodyErr = NoError;

    for (Int32 iBody = info3D.fbody; iBody <= info3D.lbody && info3D.fbody > 0; ++iBody) {
        API_Component3D component = {};
        component.header.typeID = API_BodyID;
        component.header.index = iBody;
        err = ACAPI_ModelAccess_GetComponent (&component);
        if (err != NoError) {
            bodyErr = err;
            leaveOut (iBody - info3D.fbody, -1, nullptr, 0, "Archicad could not read the body.");
            continue;
        }
        if (component.body.nPgon == 0) { // Skip non-solid bodies
            continue;
        }

        const API_BodyType body = component.body;

        GS::Array<API_Coord3D> vertices;
        for (Int32 iVert = 1; iVert <= body.nVert; ++iVert) {
            component.header.typeID = API_VertID;
            component.header.index = iVert;
            API_Coord3D vertex = { 0.0, 0.0, 0.0 };
            if (ACAPI_ModelAccess_GetComponent (&component) == NoError) {
                vertex = TransformBodyVertex (body.tranmat, component.vert.x, component.vert.y, component.vert.z);
            }
            vertices.Push (vertex);
        }

        // DecomposePgon works on the active body, which fetching the body makes it; fetch it again
        // after the vertex reads so the polygon indices below are surely those of this body.
        component.header.typeID = API_BodyID;
        component.header.index = iBody;
        err = ACAPI_ModelAccess_GetComponent (&component);
        if (err != NoError) {
            bodyErr = err;
            leaveOut (iBody - info3D.fbody, -1, nullptr, 0, "Archicad could not read the body again after its vertices.");
            continue;
        }

        for (Int32 iPgon = 1; iPgon <= body.nPgon; ++iPgon) {
            ++nFaces;
            const USize nPolygonsBefore = convexPolygons.GetSize ();
            Int32** cpoly = nullptr;
            err = ACAPI_ModelAccess_DecomposePgon (iPgon, &cpoly);
            const GS::OnExit cpolyGuard ([&cpoly] () {
                if (cpoly != nullptr) {
                    BMKillHandle (reinterpret_cast<GSHandle*> (&cpoly));
                }
            });
            if (err != NoError || cpoly == nullptr) {
                ++nDecomposeFailures;
                if (decomposeErr == NoError) {
                    decomposeErr = err != NoError ? err : APIERR_GENERAL;
                }
            } else {
                const GSSize nItems = BMhGetSize (reinterpret_cast<GSHandle> (cpoly)) / sizeof (Int32);
                const Int32 nSubpolygons = nItems < 1 ? 0 : -(*cpoly)[0];
                GSSize i = 1;
                for (Int32 iSub = 0; iSub < nSubpolygons && i < nItems; ++iSub) {
                    const Int32 nSubVertices = -(*cpoly)[i++];
                    if (nSubVertices <= 0 || i + nSubVertices > nItems) {
                        break;
                    }
                    GS::ObjectState polygonOS;
                    const auto& polygonVertices = polygonOS.AddList<GS::ObjectState> ("vertices");
                    bool valid = true;
                    for (Int32 j = 0; j < nSubVertices; ++j) {
                        const Int32 vertexIndex = (*cpoly)[i + j];
                        if (vertexIndex < 1 || vertexIndex > static_cast<Int32> (vertices.GetSize ())) {
                            valid = false;
                            break;
                        }
                        polygonVertices (Create3DCoordinateObjectState (vertices[vertexIndex - 1]));
                    }
                    i += nSubVertices;
                    if (valid && nSubVertices >= 3) {
                        convexPolygons.Push (polygonOS);
                    }
                }
            }
            if (convexPolygons.GetSize () > nPolygonsBefore) {
                continue;
            }

            // Archicad gave nothing for this face (Archicad 30 refuses DecomposePgon for every
            // face, #3921): decompose it from its own vertex loops instead.
            API_PgonType pgon = {};
            GS::Array<GS::Array<Int32>> contours;
            if (!ReadBodyPolygonContours (iPgon, pgon, contours)) {
                ++nUndecomposedFaces;
                leaveOut (iBody - info3D.fbody, iPgon - 1, nullptr, 0, "Archicad could not read the face.");
                continue;
            }
            GS::UniString failure;
            if (!DecomposeFaceIntoConvexPolygons (contours, vertices, convexPolygons, failure)) {
                ++nUndecomposedFaces;
                leaveOut (iBody - info3D.fbody, iPgon - 1, &pgon, contours.IsEmpty () ? 0 : static_cast<Int32> (contours[0].GetSize ()), failure);
            }
        }
    }

    if (!convexPolygons.IsEmpty ()) {
        return NoError;
    }
    if (nFaces == 0) {
        errorMessage = bodyErr != NoError
            ? GS::UniString ("Failed to read the bodies of the 3D model of the element.")
            : GS::UniString ("The element has no faces in its own 3D model.");
        return bodyErr != NoError ? bodyErr : APIERR_GENERAL;
    }
    errorMessage = GS::UniString::Printf ("None of the %d faces of the 3D model could be decomposed into convex polygons (ACAPI_ModelAccess_DecomposePgon failed for %d of them, and %d could not be decomposed from their vertex loops either).", nFaces, nDecomposeFailures, nUndecomposedFaces);
    return decomposeErr != NoError ? decomposeErr : APIERR_GENERAL;
}

TriangulatePolygonsOfElementsCommand::TriangulatePolygonsOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String TriangulatePolygonsOfElementsCommand::GetName () const
{
    return "TriangulatePolygonsOfElements";
}

GS::Optional<GS::UniString> TriangulatePolygonsOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            },
            "convex": {
                "type": "boolean",
                "description": "Optional. When true, the faces of the 3D model of each element (its own bodies, any element type) are decomposed into convex polygons instead, as Archicad does it, and returned as convexPolygons. An element with no faces in its own 3D model, or whose faces Archicad does not decompose, gets an error item that says why; when only some faces could not be decomposed, the answer lists them in leftOutFaces. Default value is false."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> TriangulatePolygonsOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "triangulations": {
                "type": "array",
                "description": "The triangulation of the polygon of each element, aligned with the input: its triangles (or with convex: true its convex polygons), or an error (for example for an element type that has no polygon).",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/ElementTriangulation"
                        },
                        {
                            "$ref": "#/ElementConvexPolygons"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "triangulations"
        ]
    })";
}

GS::ObjectState TriangulatePolygonsOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);
    bool convex = false;
    parameters.Get ("convex", convex);

    // The 3D model is read from the floor plan database (ACAPI_ModelAccess_Get3DInfo fails from a
    // section, layout or 3D document), as Get3DGeometryOfElements does.
    // std::unique_ptr, not std::optional: the Archicad 25 and 26 builds compile as C++14.
    std::unique_ptr<ModelDatabaseScope> modelDatabase;
    if (convex) {
        modelDatabase.reset (new ModelDatabaseScope ());
    }

    GS::ObjectState response;
    const auto& triangulations = response.AddList<GS::ObjectState> ("triangulations");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            triangulations (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        GSErrCode err = ACAPI_Element_GetHeader (&elemHead);
        if (err != NoError) {
            triangulations (CreateErrorResponse (err, "Failed to find element in Archicad"));
            continue;
        }

        if (convex) {
            GS::Array<GS::ObjectState> convexPolygons;
            GS::Array<GS::ObjectState> leftOutFaces;
            GS::UniString errorMessage;
            err = CollectConvexPolygons (elemHead, convexPolygons, leftOutFaces, errorMessage);
            if (err != NoError) {
                triangulations (CreateErrorResponse (err, errorMessage));
                continue;
            }
            GS::ObjectState decomposition;
            const auto& convexPolygonsList = decomposition.AddList<GS::ObjectState> ("convexPolygons");
            for (const GS::ObjectState& convexPolygon : convexPolygons) {
                convexPolygonsList (convexPolygon);
            }
            if (!leftOutFaces.IsEmpty ()) {
                const auto& leftOutFacesList = decomposition.AddList<GS::ObjectState> ("leftOutFaces");
                for (const GS::ObjectState& leftOutFace : leftOutFaces) {
                    leftOutFacesList (leftOutFace);
                }
            }
            triangulations (decomposition);
            continue;
        }

        if (!HasTriangulablePolygon (GetElemTypeId (elemHead))) {
            triangulations (CreateErrorResponse (APIERR_BADPARS, "The element has no polygon to triangulate. Supported types: Slab, Zone, Hatch, Mesh, Roof."));
            continue;
        }

        API_ElementMemo memo = {};
        const GS::OnExit memoGuard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
        err = ACAPI_Element_GetMemo (elemHead.guid, &memo, APIMemoMask_Polygon);
        if (err != NoError || memo.coords == nullptr) {
            triangulations (CreateErrorResponse (err != NoError ? err : APIERR_GENERAL, "Failed to get the polygon of the element."));
            continue;
        }

        // The triangles come back in a new handle owned by the caller, three coordinates per
        // triangle; it is disposed with BMKillHandle like the other handles Archicad allocates.
        API_Coord** triangleCoords = nullptr;
        err = TAPIR_Polygon_TriangulatePoly (&memo, &triangleCoords);
        const GS::OnExit coordsGuard ([&triangleCoords] () {
            if (triangleCoords != nullptr) {
                BMKillHandle (reinterpret_cast<GSHandle*> (&triangleCoords));
            }
        });
        if (err != NoError) {
            triangulations (CreateErrorResponse (err, "Failed to triangulate the polygon of the element."));
            continue;
        }

        GS::ObjectState triangulation;
        const auto& triangles = triangulation.AddList<GS::ObjectState> ("triangles");
        if (triangleCoords != nullptr) {
            const GSSize nCoords = BMhGetSize (reinterpret_cast<GSHandle> (triangleCoords)) / sizeof (API_Coord);
            // Memo coordinate handles leave their item 0 unused; should this one do the same,
            // its size is one more than a multiple of three and the triangles start at item 1.
            const GSSize firstIndex = nCoords % 3 == 1 ? 1 : 0;
            for (GSSize i = firstIndex; i + 2 < nCoords; i += 3) {
                GS::ObjectState triangle;
                const auto& vertices = triangle.AddList<GS::ObjectState> ("vertices");
                for (GSSize j = 0; j < 3; ++j) {
                    vertices (Create2DCoordinateObjectState ((*triangleCoords)[i + j]));
                }
                triangles (triangle);
            }
        }
        triangulations (triangulation);
    }

    return response;
}

// Get3DModelCounts

Get3DModelCountsCommand::Get3DModelCountsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String Get3DModelCountsCommand::GetName () const
{
    return "Get3DModelCounts";
}

GS::Optional<GS::UniString> Get3DModelCountsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "counts": {
                "type": "array",
                "description": "The number of components of each type in the 3D model Archicad currently holds, one item per type, or an error for a type that could not be counted.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/Model3DCount"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "counts"
        ]
    })";
}

GS::ObjectState Get3DModelCountsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    // ACAPI_ModelAccess_GetNum counts only the bodies, materials and lights; it refuses the
    // body dependent components (APIERR_REFUSEDPAR), whose numbers are summed from the
    // nPgon, nPedg, nEdge, nVert and nVect fields of every API_BodyType instead, skipping
    // the bodies removed from the model (APIERR_DELETED).
    Int32 bodyCount = 0;
    const GSErrCode bodyErr = ACAPI_ModelAccess_GetNum (API_BodyID, &bodyCount);

    Int64 pgonCount = 0;
    Int64 pedgCount = 0;
    Int64 edgeCount = 0;
    Int64 vertCount = 0;
    Int64 vectCount = 0;
    GSErrCode bodyComponentErr = bodyErr;
    for (Int32 iBody = 1; bodyComponentErr == NoError && iBody <= bodyCount; ++iBody) {
        API_Component3D component = {};
        component.header.typeID = API_BodyID;
        component.header.index = iBody;
        bodyComponentErr = ACAPI_ModelAccess_GetComponent (&component);
        if (bodyComponentErr == APIERR_DELETED) {
            // A body of a deleted element, a shadow body or one eliminated while the model was built.
            bodyComponentErr = NoError;
            continue;
        }
        if (bodyComponentErr != NoError) {
            break;
        }
        pgonCount += component.body.nPgon;
        pedgCount += component.body.nPedg;
        edgeCount += component.body.nEdge;
        vertCount += component.body.nVert;
        vectCount += component.body.nVect;
    }

    GS::ObjectState response;
    const auto& counts = response.AddList<GS::ObjectState> ("counts");

    const auto AddCount = [&counts] (const char* componentType, GSErrCode err, Int64 count) {
        if (err != NoError) {
            counts (CreateErrorResponse (err, GS::UniString::Printf ("Failed to count the %s components of the 3D model", componentType)));
            return;
        }
        GS::ObjectState countOS;
        countOS.Add ("componentType", GS::UniString (componentType));
        countOS.Add ("count", count);
        counts (countOS);
    };

    // Every API_3DTypeID except API_Zombie3DID, in the order of the enum.
    AddCount ("Body", bodyErr, bodyCount);
    AddCount ("Pgon", bodyComponentErr, pgonCount);
    AddCount ("Pedg", bodyComponentErr, pedgCount);
    AddCount ("Edge", bodyComponentErr, edgeCount);
    AddCount ("Vert", bodyComponentErr, vertCount);
    AddCount ("Vect", bodyComponentErr, vectCount);

    Int32 umatCount = 0;
    const GSErrCode umatErr = ACAPI_ModelAccess_GetNum (API_UmatID, &umatCount);
    AddCount ("Umat", umatErr, umatCount);

    Int32 lghtCount = 0;
    const GSErrCode lghtErr = ACAPI_ModelAccess_GetNum (API_LghtID, &lghtCount);
    AddCount ("Lght", lghtErr, lghtCount);

    return response;
#else
    return CreateErrorResponse (APIERR_GENERAL, "Get3DModelCounts is available from Archicad 27.");
#endif
}

// Get3DModelBodiesOfElements

Get3DModelBodiesOfElementsCommand::Get3DModelBodiesOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String Get3DModelBodiesOfElementsCommand::GetName () const
{
    return "Get3DModelBodiesOfElements";
}

GS::Optional<GS::UniString> Get3DModelBodiesOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements to report, e.g. the ones an export expects. The output is then aligned with this list, and an element without a body in the model is reported as absent. Left out, every element that has a body in the model and is not on a hidden layer is reported, in the order of its first body."
            },
            "includeSurfaces": {
                "type": "boolean",
                "description": "Also list the surface attributes the faces of each element's bodies use, which reads every face of those bodies. False by default."
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> Get3DModelBodiesOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "type": "array",
                "description": "The bodies of each element in the 3D model, or an error for an element that does not exist.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/Model3DElementBodies"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            },
            "bodyCount": {
                "type": "integer",
                "description": "The number of bodies in the 3D model, the bodies of every element included (the Body count of Get3DModelCounts, without the bodies removed from the model)."
            },
            "unassignedBodyCount": {
                "type": "integer",
                "description": "The number of bodies of the 3D model that belong to no element."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements",
            "bodyCount",
            "unassignedBodyCount"
        ]
    })";
}

namespace {

struct Model3DBodyStats {
    Int32 bodyCount = 0;
    Int64 polygonCount = 0;
    Int64 edgeCount = 0;
    Int64 vertexCount = 0;
    GS::Array<API_Guid> surfaces;
};

}

// Adds the surface attributes the polygons of the body last fetched with
// ACAPI_ModelAccess_GetComponent use to `surfaces`, each once, as CollectSolidBodies reads a
// polygon's surface. `surfaceOfUmat` caches the surface of each entry of the model's material
// table; a material a GDL script defines is no project attribute and is left out.
static void AddSurfacesOfBody (Int32 polygonCount, GS::HashTable<Int32, API_Guid>& surfaceOfUmat, GS::Array<API_Guid>& surfaces)
{
    for (Int32 iPgon = 1; iPgon <= polygonCount; ++iPgon) {
        API_Component3D component = {};
        component.header.typeID = API_PgonID;
        component.header.index = iPgon;
        if (ACAPI_ModelAccess_GetComponent (&component) != NoError) {
            continue;
        }
        const Int32 iumat = component.pgon.iumat;
        if (iumat <= 0) {
            continue;
        }
        API_Guid surfaceGuid = APINULLGuid;
        if (!surfaceOfUmat.Get (iumat, &surfaceGuid)) {
            component = {};
            component.header.typeID = API_UmatID;
            component.header.index = iumat;
            if (ACAPI_ModelAccess_GetComponent (&component) == NoError) {
                // The material comes with its texture's file location allocated, which the
                // caller deletes (3D_Test.c, after ACAPI_ModelAccess_GetComponent of API_UmatID).
                delete component.umat.mater.texture.fileLoc;
                component.umat.mater.texture.fileLoc = nullptr;
                surfaceGuid = GetAttributeGuidFromIndex (API_MaterialID, component.umat.mater.head.index);
            }
            surfaceOfUmat.Add (iumat, surfaceGuid);
        }
        if (surfaceGuid != APINULLGuid && !surfaces.Contains (surfaceGuid)) {
            surfaces.Push (surfaceGuid);
        }
    }
}

GS::ObjectState Get3DModelBodiesOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    const bool elementsGiven = parameters.Get ("elements", elements);
    bool includeSurfaces = false;
    parameters.Get ("includeSurfaces", includeSurfaces);

    GS::Array<API_Guid> requestedGuids;
    GS::HashSet<API_Guid> requested;
    for (const GS::ObjectState& elementOS : elements) {
        const GS::ObjectState* elementId = elementOS.Get ("elementId");
        const API_Guid guid = elementId != nullptr ? GetGuidFromObjectState (*elementId) : APINULLGuid;
        requestedGuids.Push (guid);
        if (guid != APINULLGuid) {
            requested.Add (guid);
        }
    }

    // Only reads the 3D model Archicad holds (the one of the 3D window): nothing is generated,
    // and the camera, the selection and the filters are left as they are. The model is read in
    // the 3D window's sight, selected with a null sight as the DevKit's 3D_Test example
    // (Do_Dump3DModel) does: the add-on's own sight holds only what Get3DInfo built, and was
    // empty when a tester read it after opening and rebuilding the 3D window. The previous sight
    // is selected again on every exit path.
    void* previousSight = nullptr;
#ifdef ServerMainVers_2700
    GSErrCode err = ACAPI_Sight_SelectSight (nullptr, &previousSight);
#else
    GSErrCode err = ACAPI_3D_SelectSight (nullptr, &previousSight);
#endif
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to select the sight of the 3D window.");
    }
    const GS::OnExit restoreSight ([&] () {
        void* replacedSight = nullptr;
#ifdef ServerMainVers_2700
        ACAPI_Sight_SelectSight (previousSight, &replacedSight);
#else
        ACAPI_3D_SelectSight (previousSight, &replacedSight);
#endif
    });

    Int32 modelBodyCount = 0;
#ifdef ServerMainVers_2700
    err = ACAPI_ModelAccess_GetNum (API_BodyID, &modelBodyCount);
#else
    err = ACAPI_3D_GetNum (API_BodyID, &modelBodyCount);
#endif
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to count the bodies of the 3D model.");
    }

    GS::HashTable<API_Guid, Model3DBodyStats> bodiesOfElement;
    GS::Array<API_Guid> elementOrder;
    GS::HashTable<Int32, API_Guid> surfaceOfUmat;
    Int32 bodyCount = 0;
    Int32 unassignedBodyCount = 0;
    for (Int32 iBody = 1; iBody <= modelBodyCount; ++iBody) {
        API_Component3D component = {};
        component.header.typeID = API_BodyID;
        component.header.index = iBody;
        err = ACAPI_ModelAccess_GetComponent (&component);
        if (err == APIERR_DELETED) {
            // A body of a deleted element, a shadow body or one eliminated while the model was built.
            continue;
        }
        if (err != NoError) {
            return CreateErrorResponse (err, GS::UniString::Printf ("Failed to read body %d of the 3D model.", iBody));
        }
        ++bodyCount;

        const API_BodyType body = component.body;
        const API_Guid elemGuid = body.parent.guid;
        if (elemGuid == APINULLGuid) {
            ++unassignedBodyCount;
            continue;
        }
        if (elementsGiven && !requested.Contains (elemGuid)) {
            continue;
        }

        if (!bodiesOfElement.ContainsKey (elemGuid)) {
            bodiesOfElement.Add (elemGuid, Model3DBodyStats ());
            elementOrder.Push (elemGuid);
        }
        Model3DBodyStats& stats = bodiesOfElement[elemGuid];
        ++stats.bodyCount;
        stats.polygonCount += body.nPgon;
        stats.edgeCount += body.nEdge;
        stats.vertexCount += body.nVert;
        if (includeSurfaces) {
            AddSurfacesOfBody (body.nPgon, surfaceOfUmat, stats.surfaces);
        }
    }

    GS::ObjectState response;
    const auto& elementsOutput = response.AddList<GS::ObjectState> ("elements");
    response.Add ("bodyCount", bodyCount);
    response.Add ("unassignedBodyCount", unassignedBodyCount);

    const GS::Array<API_Guid>& reported = elementsGiven ? requestedGuids : elementOrder;
    for (const API_Guid& elemGuid : reported) {
        if (elemGuid == APINULLGuid) {
            elementsOutput (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }
        API_Elem_Head header = {};
        if (!LoadElementHeaderByGuid (elemGuid, header)) {
            elementsOutput (CreateErrorResponse (APIERR_BADID, "The element does not exist."));
            continue;
        }

        GS::ObjectState elementOS;
        elementOS.Add ("elementId", CreateGuidObjectState (elemGuid));

        API_HierarchicalOwnerType ownerType = API_RootHierarchicalOwner;
        API_HierarchicalElemType hierarchicalElemType = API_UnknownElemType;
        API_Guid ownerGuid = APINULLGuid;
        if (ACAPI_HierarchicalEditing_GetHierarchicalElementOwner (&elemGuid, &ownerType, &hierarchicalElemType, &ownerGuid) == NoError &&
            ownerGuid != APINULLGuid && ownerGuid != elemGuid) {
            elementOS.Add ("ownerElementId", CreateGuidObjectState (ownerGuid));
        }

        // The layer's own Hidden flag, as DeleteElements reads it: ACAPI_Element_Filter with
        // APIFilt_OnVisLayer called a wall on a hidden layer visible in a tester's Archicad 30.
        // The 3D window does not show an element of a hidden layer, but Archicad 30 kept its
        // bodies in the model after Rebuild & Regenerate, where Archicad 26 and 28 had none, so
        // such bodies are not counted as the element's on any version.
        API_Attribute layerAttr = {};
        layerAttr.header.typeID = API_LayerID;
        layerAttr.header.index = header.layer;
        const bool onHiddenLayer = ACAPI_Attribute_Get (&layerAttr) == NoError && (layerAttr.header.flags & APILay_Hidden) != 0;
        if (onHiddenLayer && !elementsGiven) {
            continue;
        }

        const Model3DBodyStats* stats = onHiddenLayer ? nullptr : bodiesOfElement.GetPtr (elemGuid);
        if (stats != nullptr) {
            elementOS.Add ("status", GS::UniString ("present"));
            elementOS.Add ("bodyCount", stats->bodyCount);
            elementOS.Add ("polygonCount", stats->polygonCount);
            elementOS.Add ("edgeCount", stats->edgeCount);
            elementOS.Add ("vertexCount", stats->vertexCount);
            if (includeSurfaces) {
                const auto& surfaces = elementOS.AddList<GS::ObjectState> ("surfaces");
                for (const API_Guid& surfaceGuid : stats->surfaces) {
                    surfaces (GS::ObjectState ("attributeId", CreateGuidObjectState (surfaceGuid)));
                }
            }
        } else {
            elementOS.Add ("status", GS::UniString ("absent"));
            elementOS.Add ("bodyCount", 0);
            elementOS.Add ("polygonCount", 0);
            elementOS.Add ("edgeCount", 0);
            elementOS.Add ("vertexCount", 0);
            if (includeSurfaces) {
                elementOS.AddList<GS::ObjectState> ("surfaces");
            }
            // The reasons Archicad's element filters give; none of them when the element passes
            // every filter, e.g. a library part whose script makes no body, an element outside
            // the 3D window's marquee, selection or cutaway, or a model not yet rebuilt.
            const auto& reasons = elementOS.AddList<GS::UniString> ("absenceReasons");
            bool explained = false;
            const auto AddReason = [&] (API_ElemFilterFlags flag, const char* reason) {
                if (!ACAPI_Element_Filter (elemGuid, flag)) {
                    reasons (GS::UniString (reason));
                    explained = true;
                }
            };
            if (onHiddenLayer) {
                reasons (GS::UniString ("hiddenLayer"));
                explained = true;
            }
            AddReason (APIFilt_IsVisibleByRenovation, "hiddenByRenovationFilter");
            AddReason (APIFilt_IsInStructureDisplay, "hiddenByStructureDisplay");
            AddReason (APIFilt_In3D, "notShownIn3D");
            if (!explained) {
                reasons (GS::UniString ("unknown"));
            }
        }
        elementsOutput (elementOS);
    }

    return response;
}

// GetModelExtent

GetModelExtentCommand::GetModelExtentCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetModelExtentCommand::GetName () const
{
    return "GetModelExtent";
}

GS::Optional<GS::UniString> GetModelExtentCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/BoundingBox3D"
    })";
}

GS::ObjectState GetModelExtentCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    // The region Fit in Window would show in the current database, vertical range included.
    API_Box3D extent3D = {};
    GSErrCode err = ACAPI_Element_GetExtent3D (&extent3D);

    // From the floor plan ACAPI_Element_GetExtent3D fails, while it works when the 3D window is
    // the current window (#3470). So when it fails elsewhere, the CURRENT DATABASE - not the
    // visible window - is switched to the 3D model for one more try and put back on every exit
    // path. Where the first call works nothing is touched.
    API_DatabaseInfo previousDatabase = {};
    bool databaseSwitched = false;
    const GS::OnExit restoreDatabase ([&] () {
        if (databaseSwitched) {
            ACAPI_Database_ChangeCurrentDatabase (&previousDatabase);
        }
    });
    if (err != NoError &&
        SwitchCurrentDatabase (APIWind_3DModelID, previousDatabase, databaseSwitched) == NoError &&
        databaseSwitched)
    {
        extent3D = {};
        err = ACAPI_Element_GetExtent3D (&extent3D);
    }

    // Archicad 28 and 30 still refuse it with only the current database switched (#3853): they
    // give the extent only while the 3D window is the current window. So, as a last try, the 3D
    // window is made current for the call and the previous window is made current again on
    // every exit path (before the database is put back, as the destructors run in reverse).
    API_WindowInfo previousWindow = {};
    bool windowSwitched = false;
    const GS::OnExit restoreWindow ([&] () {
        if (windowSwitched) {
            ACAPI_Window_ChangeWindow (&previousWindow);
        }
    });
    if (err != NoError &&
        ACAPI_Window_GetCurrentWindow (&previousWindow) == NoError &&
        previousWindow.typeID != APIWind_3DModelID)
    {
        API_WindowInfo modelWindow = {};
        modelWindow.typeID = APIWind_3DModelID;
        windowSwitched = ACAPI_Window_ChangeWindow (&modelWindow) == NoError;
        if (windowSwitched) {
            extent3D = {};
            err = ACAPI_Element_GetExtent3D (&extent3D);
        }
    }
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the model extent. Archicad only gives it with the 3D window as the current window, and the command could not open it: open the 3D window (Window > 3D Window, or ChangeWindow with windowType 3DModel) and run the command again.");
    }

    return GS::ObjectState ("xMin", extent3D.xMin,
                            "xMax", extent3D.xMax,
                            "yMin", extent3D.yMin,
                            "yMax", extent3D.yMax,
                            "zMin", extent3D.zMin,
                            "zMax", extent3D.zMax);
}

// DeleteUserDataOfElements

// ACAPI_UserData_DeleteUserData is the Archicad 27+ name (ACAPinc.h); Archicad 25/26 call the same
// function ACAPI_Element_DeleteUserData.
static GSErrCode TAPIR_UserData_DeleteUserData (API_Elem_Head* elemHead)
{
#ifdef ServerMainVers_2700
    return ACAPI_UserData_DeleteUserData (elemHead);
#else
    return ACAPI_Element_DeleteUserData (elemHead);
#endif
}

DeleteUserDataOfElementsCommand::DeleteUserDataOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteUserDataOfElementsCommand::GetName () const
{
    return "DeleteUserDataOfElements";
}

GS::Optional<GS::UniString> DeleteUserDataOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            },
            "dryRun": {
                "$ref": "#/DryRun"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteUserDataOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "dryRun": {
                "$ref": "#/DryRunFlag"
            },
            "executionResults": {
                "$ref": "#/DeletionExecutionResults",
                "description": "One result per element, aligned with the input. On a dry run an element that exists gets wouldDelete; Archicad can still refuse to delete its user data."
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState DeleteUserDataOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    // Archicad keeps the user data of an element per add-on, so this deletes only what this
    // add-on stored on the element.
    const bool dryRun = IsDryRun (parameters);
    return ExecuteForEachIdInList (parameters, "elements", "elementId", "DeleteUserDataOfElements", [dryRun] (const API_Guid& elemGuid) {
        API_Elem_Head elemHead = {};
        elemHead.guid = elemGuid;
        GSErrCode err = ACAPI_Element_GetHeader (&elemHead);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Failed to find the element");
        }

        if (dryRun) {
            return CreateDryRunExecutionResult ("wouldDelete");
        }

        err = TAPIR_UserData_DeleteUserData (&elemHead);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Failed to delete the user data of the element.");
        }
        return CreateSuccessfulExecutionResult ();
    }, dryRun);
}

// GetTextureCoordinates

// The texture coordinates of the faces of the element's own 3D model, one body after the other
// like CollectSolidBodies walks them. ACAPI_ModelAccess_GetTextureCoord identifies a body by the
// 0-based element and body indices of its header, so a body whose header has none has no texture
// information. The coordinates are taken at the first vertex of each face, the start of the
// first edge of its outer contour.
static GSErrCode CollectTextureCoordinates (const API_Elem_Head& elemHead, GS::Array<GS::ObjectState>& bodies)
{
    API_ElemInfo3D info3D = {};
    GSErrCode err = ACAPI_ModelAccess_Get3DInfo (elemHead, &info3D);
    if (err != NoError) {
        return err;
    }

    for (Int32 iBody = info3D.fbody; iBody <= info3D.lbody; ++iBody) {
        API_Component3D component = {};
        component.header.typeID = API_BodyID;
        component.header.index = iBody;
        if (ACAPI_ModelAccess_GetComponent (&component) != NoError) {
            continue;
        }
        if (component.body.nPgon == 0) { // Skip non-solid bodies
            continue;
        }

        const API_BodyType body = component.body;
        const Int32 elemIdx = static_cast<Int32> (body.head.elemIndex) - 1;
        const Int32 bodyIdx = static_cast<Int32> (body.head.bodyIndex) - 1;
        if (elemIdx < 0 || bodyIdx < 0) {
            bodies.Push (CreateErrorResponse (APIERR_GENERAL, "The body has no texture information."));
            continue;
        }

        GS::ObjectState bodyOS;
        const auto& polygons = bodyOS.AddList<GS::ObjectState> ("polygons");
        for (Int32 iPgon = 1; iPgon <= body.nPgon; ++iPgon) {
            component.header.typeID = API_PgonID;
            component.header.index = iPgon;
            err = ACAPI_ModelAccess_GetComponent (&component);
            if (err != NoError) {
                polygons (CreateErrorResponse (err, "Failed to get the face."));
                continue;
            }
            const API_PgonType pgon = component.pgon;

            component.header.typeID = API_PedgID;
            component.header.index = pgon.fpedg;
            err = ACAPI_ModelAccess_GetComponent (&component);
            const Int32 pedg = component.pedg.pedg;
            if (err != NoError || pedg == 0) {
                polygons (CreateErrorResponse (err != NoError ? err : APIERR_GENERAL, "Failed to get the first edge of the face."));
                continue;
            }
            component.header.typeID = API_EdgeID;
            component.header.index = pedg > 0 ? pedg : -pedg;
            err = ACAPI_ModelAccess_GetComponent (&component);
            if (err != NoError) {
                polygons (CreateErrorResponse (err, "Failed to get the first edge of the face."));
                continue;
            }
            component.header.typeID = API_VertID;
            component.header.index = pedg > 0 ? component.edge.vert1 : component.edge.vert2;
            err = ACAPI_ModelAccess_GetComponent (&component);
            if (err != NoError) {
                polygons (CreateErrorResponse (err, "Failed to get the first vertex of the face."));
                continue;
            }
            // The body's own coordinates, as the DevKit's 3D_Test example passes them.
            const API_Coord3D vert = { component.vert.x, component.vert.y, component.vert.z };

            API_TexCoordPars texCoordPars = {};
            texCoordPars.elemIdx = static_cast<UInt32> (elemIdx);
            texCoordPars.bodyIdx = static_cast<UInt32> (bodyIdx);
            texCoordPars.pgonIndex = static_cast<UInt32> (iPgon);
            texCoordPars.surfacePoint.x = vert.x;
            texCoordPars.surfacePoint.y = vert.y;
            texCoordPars.surfacePoint.z = vert.z;
            API_UVCoord uvCoord = {};
            err = ACAPI_ModelAccess_GetTextureCoord (&texCoordPars, &uvCoord);
            if (err != NoError) {
                polygons (CreateErrorResponse (err, "Failed to get the texture coordinates of the face."));
                continue;
            }

            GS::ObjectState polygonOS;
            polygonOS.Add ("point", Create3DCoordinateObjectState (TransformBodyVertex (body.tranmat, vert.x, vert.y, vert.z)));
            polygonOS.Add ("u", uvCoord.u);
            polygonOS.Add ("v", uvCoord.v);
            polygons (polygonOS);
        }

        bodies.Push (bodyOS);
    }

    return NoError;
}

GetTextureCoordinatesCommand::GetTextureCoordinatesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetTextureCoordinatesCommand::GetName () const
{
    return "GetTextureCoordinates";
}

GS::Optional<GS::UniString> GetTextureCoordinatesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetTextureCoordinatesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "textureCoordinates": {
                "type": "array",
                "description": "The texture coordinates of each element, aligned with the input: per solid body of its 3D model, or an error.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/ElementTextureCoordinates"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "textureCoordinates"
        ]
    })";
}

GS::ObjectState GetTextureCoordinatesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& textureCoordinates = response.AddList<GS::ObjectState> ("textureCoordinates");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            textureCoordinates (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        GSErrCode err = ACAPI_Element_GetHeader (&elemHead);
        if (err != NoError) {
            textureCoordinates (CreateErrorResponse (err, "Failed to find element in Archicad"));
            continue;
        }

        GS::Array<GS::ObjectState> bodies;
        err = CollectTextureCoordinates (elemHead, bodies);
        if (err != NoError) {
            textureCoordinates (CreateErrorResponse (err, "Failed to get the 3D model of the element"));
            continue;
        }

        GS::ObjectState textureCoordinatesOfElement;
        const auto& bodiesList = textureCoordinatesOfElement.AddList<GS::ObjectState> ("bodies");
        for (const GS::ObjectState& body : bodies) {
            bodiesList (body);
        }
        textureCoordinates (textureCoordinatesOfElement);
    }

    return response;
}

// GetQuantitiesOfElements

GetQuantitiesOfElementsCommand::GetQuantitiesOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetQuantitiesOfElementsCommand::GetName () const
{
    return "GetQuantitiesOfElements";
}

GS::Optional<GS::UniString> GetQuantitiesOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            },
            "minOpeningSize": {
                "type": "number",
                "minimum": 0,
                "description": "Optional minimum opening size in square meters. Openings smaller than this are not subtracted from the conditional surfaces of a Wall (referenceSideSurfaceConditional and oppositeSideSurfaceConditional). Archicad only uses it for walls; the conditional volume follows the project's calculation rules instead. A wall with an opening whose conditional surfaces Archicad does not change by it gets an error item that says so. Archicad ignores it (seen in Archicad 26 and 28 German, 29 international and 30 international and German): the conditional surfaces follow the project's calculation rules. Default value is 0, so every opening is subtracted."
            },
            "calculateInOneCall": {
                "type": "boolean",
                "description": "Optional. When true, Archicad calculates the quantities of all the supported elements of one type in one call (one call per element type, because Archicad only calculates elements of the same type together) instead of one call per element, which can be faster for many elements. The output has the same format. If the call of a type fails, every element of that type gets the same error. Default value is false."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetQuantitiesOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "quantitiesOfElements": {
                "type": "array",
                "description": "The quantities of the elements, in the order of the given elements. Lengths are in meters, areas in square meters and volumes in cubic meters.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/ElementQuantityDetails"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "quantitiesOfElements"
        ]
    })";
}

static bool AreQuantitiesSupported (API_ElemTypeID typeID)
{
    switch (typeID) {
        case API_WallID:
        case API_ColumnID:
        case API_BeamID:
        case API_SlabID:
        case API_RoofID:
        case API_ShellID:
        case API_MorphID:
        case API_ZoneID:
        case API_ColumnSegmentID:
        case API_BeamSegmentID:
        case API_StairID:
            return true;
        default:
            return false;
    }
}

static void AddTypeSpecificQuantities (API_ElemTypeID typeID, const API_ElementQuantity& elementQuantity, GS::ObjectState& quantities)
{
    switch (typeID) {
        case API_WallID: {
            const auto& q = elementQuantity.wall;
            quantities.Add ("volume", q.volume);
            quantities.Add ("volumeConditional", q.volume_cond);
            quantities.Add ("grossVolume", q.grossVolume);
            quantities.Add ("referenceSideSurface", q.surface1);
            quantities.Add ("oppositeSideSurface", q.surface2);
            quantities.Add ("edgeSurface", q.surface3);
            quantities.Add ("referenceSideSurfaceConditional", q.surface1_cond);
            quantities.Add ("oppositeSideSurfaceConditional", q.surface2_cond);
            quantities.Add ("grossReferenceSideSurface", q.grossSurf1);
            quantities.Add ("grossOppositeSideSurface", q.grossSurf2);
            quantities.Add ("length", q.length);
            quantities.Add ("referenceSideLength", q.length12);
            quantities.Add ("oppositeSideLength", q.length34);
            quantities.Add ("centerLength", q.centerLength);
            quantities.Add ("referenceLineLength", q.refLineLength);
            quantities.Add ("minHeight", q.minHeight);
            quantities.Add ("maxHeight", q.maxHeight);
            quantities.Add ("area", q.area);
            quantities.Add ("perimeter", q.perimeter);
            quantities.Add ("windowsSurface", q.windowsSurf);
            quantities.Add ("doorsSurface", q.doorsSurf);
            quantities.Add ("emptyOpeningsSurface", q.emptyholesSurf);
            quantities.Add ("emptyOpeningsVolume", q.emptyHolesVolume);
            break;
        }
        case API_ColumnID: {
            const auto& q = elementQuantity.column;
            quantities.Add ("coreVolume", q.coreVolume);
            quantities.Add ("veneerVolume", q.veneVolume);
            quantities.Add ("coreGrossVolume", q.coreGrossVolume);
            quantities.Add ("veneerGrossVolume", q.veneGrossVolume);
            quantities.Add ("coreSurface", q.coreSurface);
            quantities.Add ("veneerSurface", q.veneSurface);
            quantities.Add ("coreGrossSurface", q.coreGrossSurf);
            quantities.Add ("veneerGrossSurface", q.veneGrossSurf);
            quantities.Add ("area", q.area);
            quantities.Add ("perimeter", q.perimeter);
            quantities.Add ("minHeight", q.minHeight);
            quantities.Add ("maxHeight", q.maxHeight);
            quantities.Add ("crossSectionAreaCutBegin", q.crossSectionAreaCutBegin);
            quantities.Add ("crossSectionAreaCutEnd", q.crossSectionAreaCutEnd);
            break;
        }
        case API_BeamID: {
            const auto& q = elementQuantity.beam;
            quantities.Add ("volume", q.volume);
            quantities.Add ("volumeConditional", q.volume_cond);
            quantities.Add ("holesVolume", q.holesVolume);
            quantities.Add ("area", q.area);
            quantities.Add ("leftLength", q.leftLength);
            quantities.Add ("rightLength", q.rightLength);
            quantities.Add ("topSurface", q.topSurface);
            quantities.Add ("bottomSurface", q.bottomSurface);
            quantities.Add ("leftSurface", q.edgeSurfaceLeft);
            quantities.Add ("rightSurface", q.edgeSurfaceRight);
            quantities.Add ("endSurface", q.edgeSurface);
            quantities.Add ("holesSurface", q.holesSurface);
            quantities.Add ("holesEdgeSurface", q.holesEdgeSurface);
            quantities.Add ("holesNumber", static_cast<Int32> (q.holesNumber));
            quantities.Add ("crossSectionAreaCutBegin", q.crossSectionAreaCutBegin);
            quantities.Add ("crossSectionAreaCutEnd", q.crossSectionAreaCutEnd);
            break;
        }
        case API_SlabID: {
            const auto& q = elementQuantity.slab;
            quantities.Add ("volume", q.volume);
            quantities.Add ("volumeConditional", q.volume_cond);
            quantities.Add ("grossVolume", q.grossVolume);
            quantities.Add ("topSurface", q.topSurface);
            quantities.Add ("bottomSurface", q.bottomSurface);
            quantities.Add ("edgeSurface", q.edgeSurface);
            quantities.Add ("topSurfaceConditional", q.topSurface_cond);
            quantities.Add ("bottomSurfaceConditional", q.bottomSurface_cond);
            quantities.Add ("grossTopSurface", q.grossTopSurf);
            quantities.Add ("grossBottomSurface", q.grossBotSurf);
            quantities.Add ("grossEdgeSurface", q.grossEdgeSurf);
            quantities.Add ("perimeter", q.perimeter);
            quantities.Add ("holesSurface", q.holesSurf);
            quantities.Add ("holesPerimeter", q.holesPrm);
            break;
        }
        case API_RoofID: {
            const auto& q = elementQuantity.roof;
            quantities.Add ("volume", q.volume);
            quantities.Add ("volumeConditional", q.volume_cond);
            quantities.Add ("grossVolume", q.grossVolume);
            quantities.Add ("topSurface", q.topSurface);
            quantities.Add ("bottomSurface", q.bottomSurface);
            quantities.Add ("edgeSurface", q.edgeSurface);
            quantities.Add ("topSurfaceConditional", q.topSurface_cond);
            quantities.Add ("bottomSurfaceConditional", q.bottomSurface_cond);
            quantities.Add ("grossTopSurface", q.grossTopSurf);
            quantities.Add ("grossBottomSurface", q.grossBotSurf);
            quantities.Add ("grossEdgeSurface", q.grossEdgeSurf);
            quantities.Add ("contourArea", q.contourArea);
            quantities.Add ("perimeter", q.perimeter);
            quantities.Add ("holesSurface", q.holesSurf);
            quantities.Add ("holesPerimeter", q.holesPrm);
            quantities.Add ("openingsSurface", q.openingSurf);
            quantities.Add ("ridgesLength", q.ridgesLength);
            quantities.Add ("valleysLength", q.valleysLength);
            quantities.Add ("hipsLength", q.hipsLength);
            quantities.Add ("gablesLength", q.gablesLength);
            quantities.Add ("eavesLength", q.eavesLength);
            quantities.Add ("peaksLength", q.peaksLength);
            break;
        }
        case API_ShellID: {
            const auto& q = elementQuantity.shell;
            quantities.Add ("volume", q.volume);
            quantities.Add ("volumeConditional", q.volume_cond);
            quantities.Add ("grossVolume", q.grossVolume);
            quantities.Add ("referenceSurface", q.referenceSurface);
            quantities.Add ("oppositeSurface", q.oppositeSurface);
            quantities.Add ("edgeSurface", q.edgeSurface);
            quantities.Add ("referenceSurfaceConditional", q.referenceSurface_cond);
            quantities.Add ("oppositeSurfaceConditional", q.oppositeSurface_cond);
            quantities.Add ("grossReferenceSurface", q.grossReferenceSurf);
            quantities.Add ("grossOppositeSurface", q.grossOppositeSurf);
            quantities.Add ("grossEdgeSurface", q.grossEdgeSurf);
            quantities.Add ("perimeter", q.perimeter);
            quantities.Add ("holesSurface", q.holesSurf);
            quantities.Add ("holesPerimeter", q.holesPrm);
            quantities.Add ("floorPlanArea", q.floorplanArea);
            break;
        }
        case API_MorphID: {
            const auto& q = elementQuantity.morph;
            quantities.Add ("volume", q.volume);
            quantities.Add ("surface", q.surface);
            quantities.Add ("floorPlanArea", q.floorPlanArea);
            quantities.Add ("floorPlanPerimeter", q.floorPlanPerimeter);
            quantities.Add ("height", q.wholeHeight);
            break;
        }
        case API_ZoneID: {
            const auto& q = elementQuantity.zone;
            quantities.Add ("area", q.area);
            quantities.Add ("netArea", q.netarea);
            quantities.Add ("calculatedArea", q.calcArea);
            quantities.Add ("perimeter", q.perimeter);
            quantities.Add ("netPerimeter", q.netperimeter);
            quantities.Add ("volume", q.volume);
            quantities.Add ("height", q.height);
            quantities.Add ("wallsPerimeter", q.wallsPrm);
            quantities.Add ("wallsSurface", q.wallsSurf);
            quantities.Add ("doorsSurface", q.doorsSurf);
            quantities.Add ("windowsSurface", q.windowsSurf);
            break;
        }
        case API_ColumnSegmentID: {
            const auto& q = elementQuantity.columnSegment;
            quantities.Add ("volume", q.volume);
            quantities.Add ("grossVolume", q.grossVolume);
            quantities.Add ("coreVolume", q.coreVolume);
            quantities.Add ("coreGrossVolume", q.coreGrossVolume);
            quantities.Add ("veneerVolume", q.veneerNetVolume);
            quantities.Add ("veneerGrossVolume", q.veneerGrossVolume);
            quantities.Add ("coreSurface", q.coreNetSurface);
            quantities.Add ("veneerSideSurface", q.veneerSideSurface);
            quantities.Add ("length", q.length);
            quantities.Add ("area", q.area);
            quantities.Add ("height", q.height);
            quantities.Add ("minHeight", q.minHeight);
            quantities.Add ("maxHeight", q.maxHeight);
            break;
        }
        case API_BeamSegmentID: {
            const auto& q = elementQuantity.beamSegment;
            quantities.Add ("volume", q.volume);
            quantities.Add ("holesVolume", q.holesVolume);
            quantities.Add ("length", q.length);
            quantities.Add ("leftLength", q.leftLength);
            quantities.Add ("rightLength", q.rightLength);
            quantities.Add ("topSurface", q.topSurface);
            quantities.Add ("bottomSurface", q.bottomSurface);
            quantities.Add ("leftSurface", q.leftSurface);
            quantities.Add ("rightSurface", q.rightSurface);
            quantities.Add ("endSurface", q.endSurface);
            quantities.Add ("holesSurface", q.holesSurface);
            break;
        }
        case API_StairID: {
            // The fields API_StairQuantity has in both the Archicad 27 and 29 DevKits (Archicad 27
            // also has a length, which Archicad 29 no longer has).
            const auto& q = elementQuantity.stair;
            quantities.Add ("area", q.area);
            quantities.Add ("volume", q.volume);
            quantities.Add ("height", q.height);
            quantities.Add ("walkingLineLength", q.walklineLength);
            quantities.Add ("gradient", q.gradient);
            quantities.Add ("numberOfRisers", static_cast<Int32> (q.numOfRisers));
            quantities.Add ("numberOfTreads", static_cast<Int32> (q.numOfTreads));
            break;
        }
        default:
            break;
    }
}

static GS::ObjectState CreateQuantitiesOfElement (API_ElemTypeID typeID, const API_ElementQuantity& elementQuantity, const GS::Array<API_CompositeQuantity>& composites)
{
    GS::ObjectState typeSpecificQuantities;
    AddTypeSpecificQuantities (typeID, elementQuantity, typeSpecificQuantities);

    GS::ObjectState quantitiesOfElement;
    quantitiesOfElement.Add ("type", GetElementTypeNonLocalizedName (typeID));
    quantitiesOfElement.Add ("quantities", typeSpecificQuantities);

    const auto& compositesList = quantitiesOfElement.AddList<GS::ObjectState> ("composites");
    for (const API_CompositeQuantity& composite : composites) {
        GS::ObjectState compositeOs;
        compositeOs.Add ("buildingMaterialId", CreateAttributeIdObjectState (GetAttributeGuidFromIndex (API_BuildingMaterialID, composite.buildMatIndices)));
        compositeOs.Add ("volume", composite.volumes);
        compositeOs.Add ("projectedArea", composite.projectedArea);
        compositeOs.Add ("isCore", (composite.flags & APICWallComp_Core) != 0);
        compositeOs.Add ("isFinish", (composite.flags & APICWallComp_Finish) != 0);
        if (composite.compositeId.subElementGuid != APINULLGuid) {
            compositeOs.Add ("subElementId", CreateGuidObjectState (composite.compositeId.subElementGuid));
        }
        compositesList (compositeOs);
    }

    return quantitiesOfElement;
}

// Whether Archicad ignores minOpeningSize for this wall: it has a window or a door, and its conditional
// surfaces are the same with minOpeningSize 0 as with one larger than any opening. Archicad 30 INT
// subtracted a 4 m2 window from the conditional surface with minOpeningSize 10 as with 0, and left a
// 1.2 m2 one in with 0 as with 2 (element_quantities.json): those values follow the project's
// calculation rules.
static bool ArchicadIgnoresMinOpeningSize (const API_Guid& wallGuid, API_QuantitiesMask& mask)
{
    GS::Array<API_Guid> openings;
    GS::Array<API_Guid> doors;
    ACAPI_Grouping_GetConnectedElements (wallGuid, API_WindowID, &openings);
    ACAPI_Grouping_GetConnectedElements (wallGuid, API_DoorID, &doors);
    openings.Append (doors);
    if (openings.IsEmpty ()) {
        return false;
    }
    const auto conditionalSurfaces = [&] (double minOpeningSize, double& surface1, double& surface2) {
        API_QuantityPar params = {};
        params.minOpeningSize = minOpeningSize;
        API_ElementQuantity elementQuantity = {};
        GS::Array<API_CompositeQuantity> composites;
        API_Quantities quantities = {};
        quantities.elements = &elementQuantity;
        quantities.composites = &composites;
        if (ACAPI_Element_GetQuantities (wallGuid, &params, &quantities, &mask) != NoError) {
            return false;
        }
        surface1 = elementQuantity.wall.surface1_cond;
        surface2 = elementQuantity.wall.surface2_cond;
        return true;
    };
    double withNone1 = 0.0, withNone2 = 0.0, withAll1 = 0.0, withAll2 = 0.0;
    if (!conditionalSurfaces (0.0, withNone1, withNone2) || !conditionalSurfaces (1.0e6, withAll1, withAll2)) {
        return false;
    }
    return std::abs (withNone1 - withAll1) < 1e-6 && std::abs (withNone2 - withAll2) < 1e-6;
}

static const char* MinOpeningSizeIgnoredError = "Archicad ignored minOpeningSize for this wall: its conditional surfaces are the same with minOpeningSize 0 as with one larger than any of its openings. They follow the opening sizes of the project's calculation rules.";

GS::ObjectState GetQuantitiesOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    API_QuantityPar quantityParams = {};
    quantityParams.minOpeningSize = 0.0;
    parameters.Get ("minOpeningSize", quantityParams.minOpeningSize);

    bool calculateInOneCall = false;
    parameters.Get ("calculateInOneCall", calculateInOneCall);

    // Pass a full mask: Archicad crashes when the mask is nullptr, although the API documentation allows it.
    API_QuantitiesMask mask;
    ACAPI_ELEMENT_QUANTITIES_MASK_SETFULL (mask);

    // One item per input element, in the input order. With calculateInOneCall the supported elements
    // get a placeholder here, filled in after the loop from the result of the one call.
    GS::Array<GS::ObjectState> results;
    GS::Array<UIndex> resultIndicesInOneCall;
    GS::Array<API_Guid> guidsInOneCall;
    GS::Array<API_ElemTypeID> typeIDsInOneCall;

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            results.Push (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        GSErrCode err = ACAPI_Element_GetHeader (&elemHead);
        if (err != NoError) {
            results.Push (CreateErrorResponse (err, "Failed to find element in Archicad"));
            continue;
        }

        // Reject unsupported types before Archicad calculates their quantities.
        const API_ElemTypeID typeID = GetElemTypeId (elemHead);
        if (!AreQuantitiesSupported (typeID)) {
            results.Push (CreateErrorResponse (APIERR_BADELEMENTTYPE,
                GS::UniString ("Quantities are not supported for this element type: ") + GetElementTypeNonLocalizedName (typeID)));
            continue;
        }

        if (typeID == API_WallID && quantityParams.minOpeningSize > 0.0 && ArchicadIgnoresMinOpeningSize (elemHead.guid, mask)) {
            results.Push (CreateErrorResponse (APIERR_GENERAL, MinOpeningSizeIgnoredError));
            continue;
        }

        if (calculateInOneCall) {
            resultIndicesInOneCall.Push (results.GetSize ());
            guidsInOneCall.Push (elemHead.guid);
            typeIDsInOneCall.Push (typeID);
            results.Push (GS::ObjectState ());
            continue;
        }

        API_ElementQuantity elementQuantity = {};
        GS::Array<API_CompositeQuantity> composites;
        API_Quantities quantities = {};
        quantities.elements = &elementQuantity;
        quantities.composites = &composites;

        err = ACAPI_Element_GetQuantities (elemHead.guid, &quantityParams, &quantities, &mask);
        if (err != NoError) {
            results.Push (CreateErrorResponse (err, "Failed to get the quantities of the element"));
            continue;
        }

        results.Push (CreateQuantitiesOfElement (typeID, elementQuantity, composites));
    }

    // ACAPI_Element_GetMoreQuantities calculates "multiple elements of the same type": given a
    // wall, a slab and a zone together, it failed for all of them (#2470). So there is one call
    // per element type, in the order the types first appear.
    GS::Array<API_ElemTypeID> typesInOneCall;
    for (API_ElemTypeID typeID : typeIDsInOneCall) {
        if (!typesInOneCall.Contains (typeID)) {
            typesInOneCall.Push (typeID);
        }
    }

    for (API_ElemTypeID typeInOneCall : typesInOneCall) {
        GS::Array<UIndex> indicesOfType;
        GS::Array<API_Guid> guidsOfType;
        for (UIndex i = 0; i < guidsInOneCall.GetSize (); ++i) {
            if (typeIDsInOneCall[i] == typeInOneCall) {
                indicesOfType.Push (i);
                guidsOfType.Push (guidsInOneCall[i]);
            }
        }

        // Each element gets its own storage, like in the per element call above. All of it is pushed
        // before any address is taken, so no reallocation can invalidate the pointers.
        const UIndex count = guidsOfType.GetSize ();
        GS::Array<API_ElementQuantity> elementQuantities;
        GS::Array<GS::Array<API_CompositeQuantity>> compositesOfElements;
        for (UIndex i = 0; i < count; ++i) {
            elementQuantities.Push (API_ElementQuantity {});
            compositesOfElements.Push (GS::Array<API_CompositeQuantity> ());
        }

        GS::Array<API_Quantities> quantities;
        for (UIndex i = 0; i < count; ++i) {
            API_Quantities quantitiesOfElement = {};
            quantitiesOfElement.elements = &elementQuantities[i];
            quantitiesOfElement.composites = &compositesOfElements[i];
            quantities.Push (quantitiesOfElement);
        }

        GSErrCode err = ACAPI_Element_GetMoreQuantities (&guidsOfType, &quantityParams, &quantities, &mask);
        if (err == NoError && quantities.GetSize () != count) {
            err = APIERR_GENERAL;
        }

        const GS::Array<API_CompositeQuantity> noComposites;
        for (UIndex i = 0; i < count; ++i) {
            const UIndex resultIndex = resultIndicesInOneCall[indicesOfType[i]];
            if (err != NoError) {
                results[resultIndex] = CreateErrorResponse (err, "Failed to get the quantities of the elements");
                continue;
            }

            // Read through the pointers of the returned items rather than the storage directly,
            // so the result is still right if Archicad replaces the items.
            const API_Quantities& quantitiesOfElement = quantities[i];
            if (quantitiesOfElement.elements == nullptr) {
                results[resultIndex] = CreateErrorResponse (APIERR_GENERAL, "Failed to get the quantities of the element");
                continue;
            }

            results[resultIndex] = CreateQuantitiesOfElement (typeInOneCall, *quantitiesOfElement.elements,
                quantitiesOfElement.composites != nullptr ? *quantitiesOfElement.composites : noComposites);
        }
    }

    GS::ObjectState response;
    const auto& quantitiesOfElements = response.AddList<GS::ObjectState> ("quantitiesOfElements");
    for (const GS::ObjectState& result : results) {
        quantitiesOfElements (result);
    }

    return response;
}

// GetSurfaceQuantitiesOfElements

GetSurfaceQuantitiesOfElementsCommand::GetSurfaceQuantitiesOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetSurfaceQuantitiesOfElementsCommand::GetName () const
{
    return "GetSurfaceQuantitiesOfElements";
}

GS::Optional<GS::UniString> GetSurfaceQuantitiesOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements to get the surface quantities of. An element without a 3D model (a Text, Label, Line, Dimension or other 2D element) gets an error item."
            },
            "coverElements": {
                "$ref": "#/Elements",
                "description": "Optional covering elements: the area where one of them overlaps a surface of an element is subtracted from that surface, so for example a slab on a wall takes its footprint off the top surface of the wall. When omitted, every Wall, Column, Beam, Slab, Roof, Shell, Morph, Mesh, Stair and Curtain Wall of the project is a covering element. Pass an empty array to get the whole surfaces with nothing subtracted. An element never covers itself, and a covering element without a 3D model (a Text, Label, Line or other 2D element) covers nothing."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetSurfaceQuantitiesOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "surfaceQuantitiesOfElements": {
                "type": "array",
                "description": "The surface quantities of the elements, in the order of the given elements. Areas are in square meters.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/ElementSurfaceQuantities"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "surfaceQuantitiesOfElements"
        ]
    })";
}

// The covering elements when the caller names none: every modelled construction element of the
// project, the ones that can hide a surface of another element.
static GS::Array<API_Guid> GetDefaultCoverElements ()
{
    static const API_ElemTypeID coverElemTypes[] = {
        API_WallID, API_ColumnID, API_BeamID, API_SlabID, API_RoofID,
        API_ShellID, API_MorphID, API_MeshID, API_StairID, API_CurtainWallID
    };

    GS::Array<API_Guid> coverElemGuids;
    for (API_ElemTypeID typeID : coverElemTypes) {
        GS::Array<API_Guid> elemList;
        if (ACAPI_Element_GetElemList (typeID, &elemList) != NoError) {
            continue;
        }
        for (const API_Guid& elemGuid : elemList) {
            coverElemGuids.Push (elemGuid);
        }
    }
    return coverElemGuids;
}

// The element types Archicad builds a 3D model of, so they have surfaces. Archicad closes when
// ACAPI_Element_GetSurfaceQuantities is given a Text or a Label (#4479), so every other type is
// refused before the call.
static bool HasSurfaceQuantities (API_ElemTypeID typeID)
{
    switch (typeID) {
        case API_WallID:
        case API_ColumnID:
        case API_ColumnSegmentID:
        case API_BeamID:
        case API_BeamSegmentID:
        case API_WindowID:
        case API_DoorID:
        case API_SkylightID:
        case API_ObjectID:
        case API_LampID:
        case API_SlabID:
        case API_RoofID:
        case API_ShellID:
        case API_MorphID:
        case API_MeshID:
        case API_ZoneID:
        case API_CurtainWallID:
        case API_CurtainWallSegmentID:
        case API_CurtainWallFrameID:
        case API_CurtainWallPanelID:
        case API_CurtainWallJunctionID:
        case API_CurtainWallAccessoryID:
        case API_StairID:
        case API_RiserID:
        case API_TreadID:
        case API_StairStructureID:
        case API_RailingID:
        case API_RailingToprailID:
        case API_RailingHandrailID:
        case API_RailingRailID:
        case API_RailingPostID:
        case API_RailingInnerPostID:
        case API_RailingBalusterID:
        case API_RailingPanelID:
        case API_RailingToprailEndID:
        case API_RailingHandrailEndID:
        case API_RailingRailEndID:
        case API_RailingToprailConnectionID:
        case API_RailingHandrailConnectionID:
        case API_RailingRailConnectionID:
        case API_RailingEndFinishID:
            return true;
        default:
            return false;
    }
}

GS::ObjectState GetSurfaceQuantitiesOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::Array<API_Guid> coverElemGuids;
    GS::Array<GS::ObjectState> coverElements;
    if (parameters.Get ("coverElements", coverElements)) {
        for (const GS::ObjectState& coverElement : coverElements) {
            const GS::ObjectState* coverElementId = coverElement.Get ("elementId");
            if (coverElementId == nullptr) {
                continue;
            }
            // A covering element without a 3D model (a Text, a Label, a Line) covers no surface,
            // and is not handed to Archicad, which may close on it as it does on such an element.
            API_Elem_Head coverElemHead = {};
            coverElemHead.guid = GetGuidFromObjectState (*coverElementId);
            if (ACAPI_Element_GetHeader (&coverElemHead) == NoError && !HasSurfaceQuantities (GetElemTypeId (coverElemHead))) {
                continue;
            }
            coverElemGuids.Push (coverElemHead.guid);
        }
    } else {
        coverElemGuids = GetDefaultCoverElements ();
    }

    GS::ObjectState response;
    const auto& surfaceQuantitiesOfElements = response.AddList<GS::ObjectState> ("surfaceQuantitiesOfElements");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            surfaceQuantitiesOfElements (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        GSErrCode err = ACAPI_Element_GetHeader (&elemHead);
        if (err != NoError) {
            surfaceQuantitiesOfElements (CreateErrorResponse (err, "Failed to find element in Archicad"));
            continue;
        }

        const API_ElemTypeID typeID = GetElemTypeId (elemHead);
        if (!HasSurfaceQuantities (typeID)) {
            surfaceQuantitiesOfElements (CreateErrorResponse (APIERR_BADELEMENTTYPE,
                GS::UniString ("Surface quantities are not supported for this element type, as it has no 3D model: ") + GetElementTypeNonLocalizedName (typeID)));
            continue;
        }

        // One call per element keeps the result aligned with the input and reports a failure
        // for that element only. The element is left out of its own covering elements.
        GS::Array<API_Guid> elemGuids = { elemHead.guid };
        GS::Array<API_Guid> coverElemGuidsOfElement;
        for (const API_Guid& coverElemGuid : coverElemGuids) {
            if (coverElemGuid != elemHead.guid) {
                coverElemGuidsOfElement.Push (coverElemGuid);
            }
        }

        // Archicad rejects a nullptr covering element array (APIERR_BADPARS), so an empty one
        // is passed for the whole surfaces.
        GS::Array<API_ElemPartSurfaceQuantity> surfaceQuantities;
        err = ACAPI_Element_GetSurfaceQuantities (&elemGuids, &coverElemGuidsOfElement, &surfaceQuantities);
        if (err != NoError) {
            surfaceQuantitiesOfElements (CreateErrorResponse (err, "Failed to get the surface quantities of the element"));
            continue;
        }

        GS::ObjectState surfaceQuantitiesOfElement;
        const auto& surfaces = surfaceQuantitiesOfElement.AddList<GS::ObjectState> ("surfaces");
        for (const API_ElemPartSurfaceQuantity& surfaceQuantity : surfaceQuantities) {
            GS::ObjectState surfaceOs;
            // A surface defined by a GDL script is not a project attribute, so it has no guid
            // and the field is left out, as in Get3DGeometryOfElements.
            const API_Guid surfaceGuid = GetAttributeGuidFromIndex (API_MaterialID, surfaceQuantity.materialIndex);
            if (surfaceGuid != APINULLGuid) {
                surfaceOs.Add ("surfaceId", CreateAttributeIdObjectState (surfaceGuid));
            }
            surfaceOs.Add ("buildingMaterialId", CreateAttributeIdObjectState (GetAttributeGuidFromIndex (API_BuildingMaterialID, surfaceQuantity.buildMatIdx)));
            surfaceOs.Add ("exposedArea", surfaceQuantity.exposedSurface);
            surfaces (surfaceOs);
        }

        surfaceQuantitiesOfElements (surfaceQuantitiesOfElement);
    }

    return response;
}

GetCurtainWallAbsoluteBottomsCommand::GetCurtainWallAbsoluteBottomsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetCurtainWallAbsoluteBottomsCommand::GetName () const
{
    return "GetCurtainWallAbsoluteBottoms";
}

GS::Optional<GS::UniString> GetCurtainWallAbsoluteBottomsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetCurtainWallAbsoluteBottomsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "absoluteBottoms": {
                "type": "array",
                "description": "The absolute bottom of each element, aligned with the input, or an error.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/CurtainWallAbsoluteBottom"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "absoluteBottoms"
        ]
    })";
}

static bool IsCurtainWallOrItsSubelement (API_ElemTypeID typeID)
{
    switch (typeID) {
        case API_CurtainWallID:
        case API_CurtainWallSegmentID:
        case API_CurtainWallFrameID:
        case API_CurtainWallPanelID:
        case API_CurtainWallJunctionID:
        case API_CurtainWallAccessoryID:
            return true;
        default:
            return false;
    }
}

GS::ObjectState GetCurtainWallAbsoluteBottomsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& absoluteBottoms = response.AddList<GS::ObjectState> ("absoluteBottoms");
    const Stories stories = GetStories ();

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            absoluteBottoms (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        GSErrCode err = ACAPI_Element_GetHeader (&elemHead);
        if (err != NoError) {
            absoluteBottoms (CreateErrorResponse (err, "Failed to find element in Archicad"));
            continue;
        }

        // Only a Curtain Wall or one of its subelements is passed on to Archicad.
        const API_ElemTypeID typeID = GetElemTypeId (elemHead);
        if (!IsCurtainWallOrItsSubelement (typeID)) {
            absoluteBottoms (CreateErrorResponse (APIERR_BADELEMENTTYPE,
                GS::UniString::Printf ("Element type '%T' is not supported. Supported types: CurtainWall, CurtainWallSegment, CurtainWallFrame, CurtainWallPanel, CurtainWallJunction, CurtainWallAccessory.",
                    GetElementTypeNonLocalizedName (typeID).ToPrintf ())));
            continue;
        }

        // Despite its name, ACAPI_CurtainWall_GetCWAbsoluteBottom returns the bottom relative to
        // the element's home story (DevKit: "As against the function name the bottom is relative
        // to the element's home story"; a curtain wall drawn on a story at 4 m answers 0). The
        // level of the home story is added to make it absolute, as the name of this command says.
        double bottom = 0.0;
        err = ACAPI_CurtainWall_GetCWAbsoluteBottom (&elemHead.guid, &bottom);
        if (err != NoError) {
            absoluteBottoms (CreateErrorResponse (err, "Failed to get the absolute bottom of the curtain wall"));
            continue;
        }

        GS::ObjectState bottomOS;
        bottomOS.Add ("absoluteBottom", GetZPos (elemHead.floorInd, bottom, stories));
        bottomOS.Add ("bottomFromHomeStory", bottom);
        absoluteBottoms (bottomOS);
    }

    return response;
}

// -------------------------------------------------------------------------------------------------
// GetElementsByCriteriaCommand
// In-process server-side element criteria evaluator.
// Concept and propertyCriteria specification designed by @DaviiiiiDave (Issue #1253).
// -------------------------------------------------------------------------------------------------
GetElementsByCriteriaCommand::GetElementsByCriteriaCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetElementsByCriteriaCommand::GetName () const
{
    return "GetElementsByCriteria";
}

GS::Optional<GS::UniString> GetElementsByCriteriaCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "types": {
                "type": "array",
                "description": "Optional filter for element types (e.g. ['Wall', 'Column']).",
                "items": {
                    "$ref": "#/ElementType"
                }
            },
            "floorIndices": {
                "type": "array",
                "description": "Optional filter for story/floor indices (e.g. [0, 1]).",
                "items": {
                    "type": "integer"
                }
            },
            "layerIndices": {
                "type": "array",
                "description": "Optional filter for layer attribute indices.",
                "items": {
                    "type": "integer"
                }
            },
            "filters": {
                "type": "array",
                "description": "Optional Archicad API element filter flags. Objects that belong to another element (zone stamps, the parts of stairs, railings and curtain walls) are left out unless IncludeSubElemObjects is given, as in GetElementsByType and GetAllElements.",
                "items": {
                    "$ref": "#/ElementFilter"
                }
            },
            "propertyCriteria": {
                "type": "array",
                "description": "Optional list of property evaluation criteria. All criteria must match (AND condition).",
                "items": {
                    "$ref": "#/PropertyCriterion"
                }
            },
            "countOnly": {
                "type": "boolean",
                "description": "If true, only returns the count of matching elements without listing their GUIDs. Minimizes token usage."
            },
            "limit": {
                "type": "integer",
                "description": "Maximum number of matching elements to list. The count is still the total number of matches.",
                "minimum": 1
            },
            "databases": {
                "$ref": "#/Databases",
                "description": "Optional. The databases to search, as GetDatabases lists them; an element found in more than one is counted once. If omitted, the current database is searched: the floor plan, or in a section or elevation window the model elements it shows."
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> GetElementsByCriteriaCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "count": {
                "type": "integer",
                "description": "Total number of matching elements."
            },
            "elements": {
                "$ref": "#/Elements",
                "description": "List of matching elements."
            },
            "executionResultForDatabases": {
                "$ref": "#/ExecutionResults",
                "description": "Only when databases is given: whether each database could be searched, in the order of databases."
            }
        },
        "additionalProperties": false,
        "required": [
            "count"
        ]
    })";
}

// Parses a criterion value written with a decimal point, independent of the C locale.
static bool ParseCriterionNumber (const GS::UniString& str, double& result)
{
    std::istringstream stream (std::string (str.ToCStr ().Get ()));
    stream.imbue (std::locale::classic ());
    stream >> result;
    if (stream.fail ()) {
        return false;
    }
    stream >> std::ws;
    return stream.eof ();
}

static bool IsNumericPropertyDefinition (const API_PropertyDefinition& definition)
{
    return definition.collectionType == API_PropertySingleCollectionType &&
        (definition.valueType == API_PropertyRealValueType || definition.valueType == API_PropertyIntegerValueType);
}

// The typed value in internal units (m, m², m³, rad), not the display string.
static double GetNumericPropertyValue (const API_Property& property)
{
    if (property.definition.valueType == API_PropertyIntegerValueType) {
        return (double) property.value.singleVariant.variant.intValue;
    }
    return property.value.singleVariant.variant.doubleValue;
}

static bool AreCriterionNumbersEqual (double a, double b)
{
    return std::fabs (a - b) <= 1e-9 * std::fmax (1.0, std::fmax (std::fabs (a), std::fabs (b)));
}

// Reads the "propertyCriteria" of parameters (#/PropertyCriterion items); returns the error of an unknown property or
// operator or of a bad value.
GS::Optional<GS::UniString> PropertyCriteria::Read (const GS::ObjectState& parameters)
{
    static const GS::HashTable<GS::UniString, PropertyCriterionOperator> operatorsByName = {
        { "equals", PropertyCriterionOperator::Equals },
        { "notEquals", PropertyCriterionOperator::NotEquals },
        { "contains", PropertyCriterionOperator::Contains },
        { "greaterThan", PropertyCriterionOperator::GreaterThan },
        { "lessThan", PropertyCriterionOperator::LessThan },
        { "greaterOrEqual", PropertyCriterionOperator::GreaterOrEqual },
        { "lessOrEqual", PropertyCriterionOperator::LessOrEqual },
        { "hasValue", PropertyCriterionOperator::HasValue },
        { "hasAnyValue", PropertyCriterionOperator::HasValue },
        { "isUndefined", PropertyCriterionOperator::IsUserUndefined },
        { "isUserUndefined", PropertyCriterionOperator::IsUserUndefined },
        { "isNotAvailable", PropertyCriterionOperator::IsNotAvailable },
        { "isDefault", PropertyCriterionOperator::IsDefault },
        { "hasCustomValue", PropertyCriterionOperator::HasCustomValue }
    };

    GS::Array<GS::ObjectState> rawCriteria;
    if (parameters.Get ("propertyCriteria", rawCriteria) && !rawCriteria.IsEmpty ()) {
        struct NamedDefinition {
            API_PropertyDefinition definition;
            GS::UniString groupName;
            GS::UniString nameLower;
            GS::UniString groupNameLower;
        };
        GS::Array<NamedDefinition> allDefinitions;
        bool definitionsLoaded = false;

        for (UInt32 i = 0; i < rawCriteria.GetSize (); ++i) {
            const GS::ObjectState& c = rawCriteria[i];
            const GS::UniString where = GS::UniString::Printf ("propertyCriteria[%u]: ", i);
            ResolvedPropertyCriterion rpc;
            API_PropertyDefinition definition;

            const GS::ObjectState* propIdOs = c.Get ("propertyId");
            GS::UniString propName;
            if (propIdOs != nullptr) {
                definition.guid = GetGuidFromObjectState (*propIdOs);
                if (definition.guid == APINULLGuid || ACAPI_Property_GetPropertyDefinition (definition) != NoError) {
                    return where + "no property with the given propertyId.";
                }
            } else if (c.Get ("propertyName", propName)) {
                if (!definitionsLoaded) {
                    GS::Array<API_PropertyGroup> groups;
                    ACAPI_Property_GetPropertyGroups (groups);
                    for (const API_PropertyGroup& grp : groups) {
                        GS::Array<API_PropertyDefinition> defs;
                        ACAPI_Property_GetPropertyDefinitions (grp.guid, defs);
                        const GS::UniString grpNameLower = GetLowerCasedString (grp.name);
                        for (const API_PropertyDefinition& def : defs) {
                            allDefinitions.Push ({ def, grp.name, GetLowerCasedString (def.name), grpNameLower });
                        }
                    }
                    definitionsLoaded = true;
                }

                GS::UniString groupName;
                const bool hasGroupName = c.Get ("propertyGroupName", groupName);
                const GS::UniString propNameLower = GetLowerCasedString (propName);
                const GS::UniString groupNameLower = GetLowerCasedString (groupName);
                GS::Array<const NamedDefinition*> matches;
                for (const NamedDefinition& nd : allDefinitions) {
                    if (nd.nameLower == propNameLower && (!hasGroupName || nd.groupNameLower == groupNameLower)) {
                        matches.Push (&nd);
                    }
                }

                if (matches.IsEmpty ()) {
                    return where + "no property named '" + propName + "'" +
                        (hasGroupName ? " in group '" + groupName + "'." : GS::UniString ("."));
                }
                if (matches.GetSize () > 1) {
                    GS::UniString groupList;
                    for (const NamedDefinition* nd : matches) {
                        groupList += (groupList.IsEmpty () ? "'" : ", '") + nd->groupName + "'";
                    }
                    return where + "property name '" + propName +
                        "' is ambiguous, it is in the groups " + groupList + ". Give propertyGroupName or propertyId.";
                }
                definition = matches[0]->definition;
            } else {
                return where + "give propertyId or propertyName.";
            }
            rpc.propertyGuid = definition.guid;

            GS::UniString operatorStr;
            if (!c.Get ("operator", operatorStr) || operatorStr.IsEmpty ()) {
                operatorStr = "equals";
            }
            if (!operatorsByName.ContainsKey (operatorStr)) {
                return where + "unknown operator '" + operatorStr + "'.";
            }
            rpc.op = operatorsByName[operatorStr];

            const bool isRangeOperator = rpc.op == PropertyCriterionOperator::GreaterThan || rpc.op == PropertyCriterionOperator::LessThan ||
                rpc.op == PropertyCriterionOperator::GreaterOrEqual || rpc.op == PropertyCriterionOperator::LessOrEqual;
            const bool isComparison = isRangeOperator || rpc.op == PropertyCriterionOperator::Equals ||
                rpc.op == PropertyCriterionOperator::NotEquals || rpc.op == PropertyCriterionOperator::Contains;

            if (isComparison) {
                GS::UniString expectedValue;
                if (!c.Get ("value", expectedValue)) {
                    return where + "operator '" + operatorStr + "' needs a value.";
                }
                rpc.expectedValueLower = GetLowerCasedString (expectedValue);

                const bool numericProperty = IsNumericPropertyDefinition (definition);
                if (isRangeOperator && !numericProperty) {
                    return where + "operator '" + operatorStr +
                        "' needs a number, integer, length, area, volume or angle property.";
                }
                if (numericProperty && rpc.op != PropertyCriterionOperator::Contains) {
                    if (!ParseCriterionNumber (expectedValue, rpc.numericValue)) {
                        return where + "value '" + expectedValue +
                            "' is not a number. Write it in internal units (m, m², m³, rad) with a decimal point.";
                    }
                    rpc.compareNumbers = true;
                }
            }

            criteria.Push (rpc);
            if (!propertyGuids.Contains (rpc.propertyGuid)) {
                propertyGuids.Push (rpc.propertyGuid);
            }
        }
    }

    return GS::NoValue;
}

// Whether the element passes every criterion (true without criteria).
bool PropertyCriteria::Matches (const API_Guid& elemGuid) const
{
    if (criteria.IsEmpty ()) {
        return true;
    }
    GS::Array<API_Property> fetchedProperties;
    GSErrCode propErr = ACAPI_Element_GetPropertyValuesByGuid (elemGuid, propertyGuids, fetchedProperties);
    if (propErr != NoError) {
        return false;
    }

    GS::HashTable<API_Guid, const API_Property*> propMap;
    for (const API_Property& fp : fetchedProperties) {
        propMap.Add (fp.definition.guid, &fp);
    }

    bool allCriteriaPassed = true;
    for (const auto& crit : criteria) {
        const API_Property* prop = propMap.ContainsKey (crit.propertyGuid) ? propMap[crit.propertyGuid] : nullptr;

        // Not available: the property does not apply to this element.
        const bool isNotAvailable = (prop == nullptr || prop->status == API_Property_NotAvailable);
        // Not evaluated is neither a value nor user undefined.
        const bool isNotEvaluated = (!isNotAvailable && prop->status == API_Property_NotEvaluated);
        const bool isUserUndefined = (!isNotAvailable && !isNotEvaluated && prop->value.variantStatus == API_VariantStatusUserUndefined);
        const bool hasValue = (!isNotAvailable && !isNotEvaluated && !isUserUndefined);

        bool passed = false;
        switch (crit.op) {
            case PropertyCriterionOperator::IsNotAvailable:  passed = isNotAvailable; break;
            case PropertyCriterionOperator::IsUserUndefined: passed = isUserUndefined; break;
            case PropertyCriterionOperator::HasValue:        passed = hasValue; break;
            case PropertyCriterionOperator::IsDefault:       passed = !isNotAvailable && prop->isDefault; break;
            case PropertyCriterionOperator::HasCustomValue:  passed = !isNotAvailable && !isNotEvaluated && !prop->isDefault; break;
            default:
                // Comparisons only match real values.
                if (!hasValue) {
                    break;
                }
                if (crit.compareNumbers) {
                    const double actual = GetNumericPropertyValue (*prop);
                    switch (crit.op) {
                        case PropertyCriterionOperator::Equals:         passed = AreCriterionNumbersEqual (actual, crit.numericValue); break;
                        case PropertyCriterionOperator::NotEquals:      passed = !AreCriterionNumbersEqual (actual, crit.numericValue); break;
                        case PropertyCriterionOperator::GreaterThan:    passed = actual > crit.numericValue && !AreCriterionNumbersEqual (actual, crit.numericValue); break;
                        case PropertyCriterionOperator::LessThan:       passed = actual < crit.numericValue && !AreCriterionNumbersEqual (actual, crit.numericValue); break;
                        case PropertyCriterionOperator::GreaterOrEqual: passed = actual > crit.numericValue || AreCriterionNumbersEqual (actual, crit.numericValue); break;
                        case PropertyCriterionOperator::LessOrEqual:    passed = actual < crit.numericValue || AreCriterionNumbersEqual (actual, crit.numericValue); break;
                        default: break;
                    }
                } else {
                    GS::UniString actualStr;
                    GetPropertyValueString (*prop, actualStr);
                    const GS::UniString actualLower = GetLowerCasedString (actualStr);
                    switch (crit.op) {
                        case PropertyCriterionOperator::Equals:    passed = actualLower == crit.expectedValueLower; break;
                        case PropertyCriterionOperator::NotEquals: passed = actualLower != crit.expectedValueLower; break;
                        case PropertyCriterionOperator::Contains:  passed = actualLower.Contains (crit.expectedValueLower); break;
                        default: break;
                    }
                }
                break;
        }

        if (!passed) {
            allCriteriaPassed = false;
            break;
        }
    }

    return allCriteriaPassed;
}

GS::ObjectState GetElementsByCriteriaCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    // types, floorIndices and layerIndices are the fields of #/ElementTypeFloorLayerFilter.
    ElementTypeFloorLayerFilter elementFilter;
    const auto filterError = elementFilter.Read (parameters);
    if (filterError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, filterError.Get ());
    }

    const API_ElemFilterFlags filterFlags = GetListingFilterFlags (parameters, elementFilter.types.IsEmpty () || elementFilter.types.Contains (API_ObjectID));

    bool countOnly = false;
    parameters.Get ("countOnly", countOnly);

    Int32 limit = 0;
    const bool hasLimit = parameters.Get ("limit", limit) && limit > 0;

    PropertyCriteria propertyCriteria;
    const auto criteriaError = propertyCriteria.Read (parameters);
    if (criteriaError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, criteriaError.Get ());
    }

    GS::ObjectState response;
    auto elementsAdder = response.AddList<GS::ObjectState> ("elements");
    Int32 matchCount = 0;
    // An element found in more than one of the given databases is counted once.
    GS::HashSet<API_Guid> evaluatedGuids;

    const auto evaluateCurrentDatabase = [&] () -> GSErrCode {
        // As in GetAllElements, a section element of a section or elevation database stands for the
        // model element it was drawn from, so the criteria are evaluated on that owner (#2948).
        GS::Array<API_Guid> candidateGuids;
        if (elementFilter.types.GetSize () == 1) {
            ACAPI_Element_GetElemList (elementFilter.types[0], &candidateGuids, filterFlags);
            candidateGuids.Append (GetOwnersOfSectionElementsOfType (elementFilter.types[0], filterFlags));
        } else {
            GS::Array<API_Guid> elemList;
            ACAPI_Element_GetElemList (API_ZombieElemID, &elemList, filterFlags);
            for (const API_Guid& elemGuid : elemList) {
                candidateGuids.Push (GetParentElemOfSectElem (elemGuid));
            }
        }

        for (const API_Guid& elemGuid : candidateGuids) {
            if (evaluatedGuids.Contains (elemGuid)) {
                continue;
            }
            evaluatedGuids.Add (elemGuid);

            API_Elem_Head head = {};
            head.guid = elemGuid;
            if (ACAPI_Element_GetHeader (&head) != NoError) {
                continue;
            }

            if (!elementFilter.Matches (head)) {
                continue;
            }

            if (!propertyCriteria.Matches (elemGuid)) {
                continue;
            }

            // count is the total number of matches; limit only caps the listed elements.
            matchCount++;
            if (!countOnly && (!hasLimit || matchCount <= limit)) {
                elementsAdder (CreateElementIdObjectState (elemGuid));
            }
        }
        return NoError;
    };

    GS::Array<GS::ObjectState> databases;
    if (!parameters.Get ("databases", databases) || databases.IsEmpty ()) {
        evaluateCurrentDatabase ();
    } else {
        const auto& executionResultForDatabases = response.AddList<GS::ObjectState> ("executionResultForDatabases");
        const GS::Array<API_Guid> databaseIds = databases.Transform<API_Guid> (GetGuidFromDatabaseArrayItem);

        auto actionSuccess = [&]() -> void {
            executionResultForDatabases (CreateSuccessfulExecutionResult ());
        };
        auto actionFailure = [&](GSErrCode err, const GS::UniString& errMsg) -> void {
            executionResultForDatabases (CreateFailedExecutionResult (err, errMsg));
        };

        const GSErrCode err = ExecuteActionForEachDatabase (databaseIds, evaluateCurrentDatabase, actionSuccess, actionFailure);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to retrieve the starting database or to switch back to it after execution.");
        }
    }

    response.Add ("count", matchCount);
    return response;
}
