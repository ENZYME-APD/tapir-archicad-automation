#include "AnalyticalCommands.hpp"
#include "MigrationHelper.hpp"

// The Structural Analytical Model functions are called with their ACAPI_Analytical_* names and the
// add-on's own token, which is how the Archicad 27 and newer DevKits declare them. Archicad 26 declares
// the same functions in ACAPI_Analytical.hpp as ACAPI_AnalyticalModel_*, and Archicad 25 in ACAPinc.h,
// without the token and with pointer outputs. The commands that only call functions of Archicad 27 and
// newer report "not supported" before; the others call the older names through the TAPIR_ wrappers below.
#ifdef ServerMainVers_2600
#include "ACAPI_Analytical.hpp"
#endif

namespace {

template <typename EnumType>
struct EnumName
{
    EnumType    value;
    const char* name;
};

template <typename EnumType, size_t N>
const char* EnumToString (const EnumName<EnumType> (&names)[N], EnumType value)
{
    for (const EnumName<EnumType>& item : names) {
        if (item.value == value) {
            return item.name;
        }
    }
    return nullptr;
}

template <typename EnumType, size_t N>
bool EnumFromString (const EnumName<EnumType> (&names)[N], const GS::UniString& name, EnumType& value)
{
    for (const EnumName<EnumType>& item : names) {
        if (name == GS::UniString (item.name)) {
            value = item.value;
            return true;
        }
    }
    return false;
}

#ifdef ServerMainVers_2600
const EnumName<API_AnalyticalMemberType> AnalyticalMemberTypeNames[] = {
    { API_AnalyticalMemberType::Unknown, "Unknown" },
    { API_AnalyticalMemberType::Beam,    "Beam" },
    { API_AnalyticalMemberType::Column,  "Column" },
    { API_AnalyticalMemberType::Roof,    "Roof" },
    { API_AnalyticalMemberType::Slab,    "Slab" },
    { API_AnalyticalMemberType::Wall,    "Wall" }
};

const EnumName<API_AM_VisibilityMode> AnalyticalVisibilityModeNames[] = {
    { API_AM_VisibilityMode::AnalyticalModelOnly,              "AnalyticalModelOnly" },
    { API_AM_VisibilityMode::AnalyticalModelWithinEntireModel, "AnalyticalModelWithinEntireModel" }
};

const EnumName<API_LoadVisibilityMode> AnalyticalLoadVisibilityModeNames[] = {
    { API_LoadVisibilityMode::API_LoadVisibilityMode_FilterByActive, "FilterByActive" },
    { API_LoadVisibilityMode::API_LoadVisibilityMode_HideAll,        "HideAll" },
    { API_LoadVisibilityMode::API_LoadVisibilityMode_ShowAll,        "ShowAll" }
};

struct VisibilityFlag
{
    bool API_AM_VisibilitySettings::* field;
    const char* name;
};

const VisibilityFlag AnalyticalVisibilityFlags[] = {
    { &API_AM_VisibilitySettings::isAnalyticalModelVisible,       "isAnalyticalModelVisible" },
    { &API_AM_VisibilitySettings::areMembersTransparent,          "areMembersTransparent" },
    { &API_AM_VisibilitySettings::areSymbolsTransparent,          "areSymbolsTransparent" },
    { &API_AM_VisibilitySettings::areNodesVisible,                "areNodesVisible" },
    { &API_AM_VisibilitySettings::areReleasesVisible,             "areReleasesVisible" },
    { &API_AM_VisibilitySettings::areCrossSectionsVisible,        "areCrossSectionsVisible" },
    { &API_AM_VisibilitySettings::areCoordinationProfilesVisible, "areCoordinationProfilesVisible" },
    { &API_AM_VisibilitySettings::areLocalCoordSystemsVisible,    "areLocalCoordSystemsVisible" }
};
#else
// Archicad 25 names the member types API_AnalyticalMember_<Name>Type; the JSON uses the names of Archicad 26 and newer.
const EnumName<API_AnalyticalMemberType> AnalyticalMemberTypeNames[] = {
    { API_AnalyticalMember_UnknownType, "Unknown" },
    { API_AnalyticalMember_BeamType,    "Beam" },
    { API_AnalyticalMember_ColumnType,  "Column" },
    { API_AnalyticalMember_RoofType,    "Roof" },
    { API_AnalyticalMember_SlabType,    "Slab" },
    { API_AnalyticalMember_WallType,    "Wall" }
};
#endif

GSErrCode TAPIR_GetAnalyticalModelVariation (const API_Guid& amGuid, API_AnalyticalModelVariation& variation)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_GetAnalyticalModelVariation (ACAPI_GetToken (), amGuid, variation);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_GetAnalyticalModelVariation (ACAPI_GetToken (), amGuid, variation);
#else
    return ACAPI_AnalyticalModel_GetAnalyticalModelVariation (amGuid, &variation);
#endif
}

GSErrCode TAPIR_GetAnalyticalModel (const API_AnalyticalModelVariation& variation, API_Guid& amGuid)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_GetAnalyticalModel (ACAPI_GetToken (), variation, amGuid);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_GetAnalyticalModel (ACAPI_GetToken (), variation, amGuid);
#else
    return ACAPI_AnalyticalModel_GetAnalyticalModel (variation, &amGuid);
#endif
}

GSErrCode TAPIR_GetComplementaryProjectMemberType (const API_Guid& elemGuid, API_AnalyticalMemberType& memberType)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_GetComplementaryProjectMemberType (ACAPI_GetToken (), elemGuid, memberType);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_GetComplementaryProjectMemberType (ACAPI_GetToken (), elemGuid, memberType);
#else
    return ACAPI_AnalyticalModel_GetComplementaryProjectMemberType (elemGuid, &memberType);
#endif
}

#ifdef ServerMainVers_2600
GSErrCode TAPIR_GetAnalyticalVisibilitySettings (API_AM_VisibilitySettings& settings)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_GetVisibilitySettings (ACAPI_GetToken (), settings);
#else
    return ACAPI_AnalyticalModel_GetVisibilitySettings (ACAPI_GetToken (), settings);
#endif
}

GSErrCode TAPIR_SetAnalyticalVisibilitySettings (const API_AM_VisibilitySettings& settings)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_SetVisibilitySettings (ACAPI_GetToken (), settings);
#else
    return ACAPI_AnalyticalModel_SetVisibilitySettings (ACAPI_GetToken (), settings);
#endif
}
#endif

// Reads the optional analyticalModelId parameter. Without it the model of the current view is used,
// which the API can only tell from Archicad 27 on. Returns an error response on failure.
GS::Optional<GS::ObjectState> GetAnalyticalModelGuidFromParameters (const GS::ObjectState& parameters, API_Guid& amGuid)
{
    const GS::ObjectState* analyticalModelId = parameters.Get ("analyticalModelId");
    if (analyticalModelId != nullptr) {
        amGuid = GetGuidFromObjectState (*analyticalModelId);
        if (amGuid == APINULLGuid) {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid analyticalModelId.");
        }
        return GS::NoValue;
    }

#ifdef ServerMainVers_2700
    const GSErrCode err = ACAPI_Analytical_GetCurrentAnalyticalModel (ACAPI_GetToken (), amGuid);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the Structural Analytical Model of the current view.");
    }
    return GS::NoValue;
#else
    return CreateErrorResponse (APIERR_BADPARS, "analyticalModelId is required before Archicad 27.");
#endif
}

GS::ObjectState CreateAnalyticalModelVariationObjectState (const API_AnalyticalModelVariation& variation)
{
    GS::ObjectState variationOS;
#ifdef ServerMainVers_2700
    variationOS.Add ("amVariationGuid", CreateGuidObjectState (variation.amVariationGuid));
#else
    variationOS.Add ("renovationFilterGuid", CreateGuidObjectState (variation.renovationFilterGuid));
#ifdef ServerMainVers_2600
    const auto& classIds = variationOS.AddList<GS::ObjectState> ("layerConnectionClassIds");
    for (const auto& kv : variation.layerConnectionClassIds) {
        // Pre-2800 GS::HashTable's const range-for pair exposes pointer members.
        GS::ObjectState classId;
        classId.Add ("layerIndex", GetAttributeIndex (*kv.key));
        classId.Add ("connectionClassId", *kv.value);
        classIds (classId);
    }
#else
    const auto& classIds = variationOS.AddList<Int32> ("layerConnectionClassIds");
    for (Int32 classId : variation.layerConnectionClassIds) {
        classIds (classId);
    }
#endif
#endif
    return variationOS;
}

// Fills the variation from its JSON form. Returns an error response on failure.
GS::Optional<GS::ObjectState> GetAnalyticalModelVariationFromObjectState (const GS::ObjectState& variationOS, API_AnalyticalModelVariation& variation)
{
#ifdef ServerMainVers_2700
    const GS::ObjectState* amVariationGuid = variationOS.Get ("amVariationGuid");
    if (amVariationGuid == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "variation.amVariationGuid is required from Archicad 27.");
    }
    variation.amVariationGuid = GetGuidFromObjectState (*amVariationGuid);
#else
    const GS::ObjectState* renovationFilterGuid = variationOS.Get ("renovationFilterGuid");
    if (renovationFilterGuid == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "variation.renovationFilterGuid is required before Archicad 27.");
    }
    variation.renovationFilterGuid = GetGuidFromObjectState (*renovationFilterGuid);
#ifdef ServerMainVers_2600
    GS::Array<GS::ObjectState> classIds;
    variationOS.Get ("layerConnectionClassIds", classIds);
    for (const GS::ObjectState& classId : classIds) {
        Int32 layerIndex = 0;
        Int32 connectionClassId = 0;
        if (!classId.Get ("layerIndex", layerIndex) || !classId.Get ("connectionClassId", connectionClassId)) {
            return CreateErrorResponse (APIERR_BADPARS, "Each item of variation.layerConnectionClassIds needs a layerIndex and a connectionClassId in Archicad 26.");
        }
        variation.layerConnectionClassIds.Put (ACAPI_CreateAttributeIndex (layerIndex), connectionClassId);
    }
#else
    variationOS.Get ("layerConnectionClassIds", variation.layerConnectionClassIds);
#endif
#endif
    return GS::NoValue;
}

#ifdef ServerMainVers_2600
GS::ObjectState CreateAnalyticalVisibilitySettingsObjectState (const API_AM_VisibilitySettings& settings)
{
    GS::ObjectState settingsOS;
    const char* visibilityMode = EnumToString (AnalyticalVisibilityModeNames, settings.visibilityMode);
    if (visibilityMode != nullptr) {
        settingsOS.Add ("visibilityMode", GS::UniString (visibilityMode));
    }
    for (const VisibilityFlag& flag : AnalyticalVisibilityFlags) {
        settingsOS.Add (flag.name, settings.*(flag.field));
    }
    // Archicad can hold a load visibility mode the API has no name for (#3843): answer it as Unknown
    // rather than leaving the field out.
    const char* loadVisibilityMode = EnumToString (AnalyticalLoadVisibilityModeNames, settings.loadVisibilityMode);
    settingsOS.Add ("loadVisibilityMode", GS::UniString (loadVisibilityMode != nullptr ? loadVisibilityMode : "Unknown"));
    return settingsOS;
}
#endif

// GS::HashTable's const range-for pair holds references from Archicad 28 and pointers before.
template <typename Pair>
const auto& PairKey (const Pair& pair)
{
#ifdef ServerMainVers_2800
    return pair.key;
#else
    return *pair.key;
#endif
}

template <typename Pair>
const auto& PairValue (const Pair& pair)
{
#ifdef ServerMainVers_2800
    return pair.value;
#else
    return *pair.value;
#endif
}

template <typename EnumType, size_t N>
void AddEnumName (GS::ObjectState& os, const char* fieldName, const EnumName<EnumType> (&names)[N], EnumType value)
{
    const char* name = EnumToString (names, value);
    if (name != nullptr) {
        os.Add (fieldName, GS::UniString (name));
    }
}

const EnumName<API_AnalyticalCurveType> AnalyticalCurveTypeNames[] = {
    { API_AnalyticalCurve_LineType,    "Line" },
    { API_AnalyticalCurve_ArcType,     "Arc" },
    { API_AnalyticalCurve_SplineType,  "Spline" },
#ifdef ServerMainVers_2600
    { API_AnalyticalCurve_BezierType,  "Bezier" },
#endif
    { API_AnalyticalCurve_EllipseType, "Ellipse" }
};

const EnumName<API_AnalyticalCrossSectionType> AnalyticalCrossSectionTypeNames[] = {
    { API_CrossSection_Rectangle, "Rectangle" },
    { API_CrossSection_Circle,    "Circle" },
    { API_CrossSection_Attribute, "Attribute" },
    { API_CrossSection_Custom,    "Custom" }
};

const EnumName<API_Analytical1DFEMType> Analytical1DFEMTypeNames[] = {
    { API_Analytical1DFEM_Standard,        "Standard" },
    { API_Analytical1DFEM_AxialForceOnly,  "AxialForceOnly" },
    { API_Analytical1DFEM_CompressionOnly, "CompressionOnly" },
    { API_Analytical1DFEM_TensionOnly,     "TensionOnly" }
};

const EnumName<API_Analytical2DFEMType> Analytical2DFEMTypeNames[] = {
    { API_Analytical2DFEM_Plate, "Plate" },
    { API_Analytical2DFEM_Wall,  "Wall" },
    { API_Analytical2DFEM_Shell, "Shell" }
};

const EnumName<API_AnalyticalSurfaceType> AnalyticalSurfaceTypeNames[] = {
    { API_AnalyticalSurface_PlaneType,    "Plane" },
    { API_AnalyticalSurface_CylinderType, "Cylinder" }
};

#ifdef ServerMainVers_2600
const EnumName<API_AnalyticalAlignmentType> AnalyticalAlignmentTypeNames[] = {
    { API_AnalyticalAlignmentType::TopLeft,     "TopLeft" },
    { API_AnalyticalAlignmentType::Top,         "Top" },
    { API_AnalyticalAlignmentType::TopRight,    "TopRight" },
    { API_AnalyticalAlignmentType::Left,        "Left" },
    { API_AnalyticalAlignmentType::Center,      "Center" },
    { API_AnalyticalAlignmentType::Right,       "Right" },
    { API_AnalyticalAlignmentType::BottomLeft,  "BottomLeft" },
    { API_AnalyticalAlignmentType::Bottom,      "Bottom" },
    { API_AnalyticalAlignmentType::BottomRight, "BottomRight" },
    { API_AnalyticalAlignmentType::None,        "None" }
};

const EnumName<API_AnalyticalMemberPartRefType> AnalyticalMemberPartRefTypeNames[] = {
    { API_AMPartRef_BegVertex,     "BegVertex" },
    { API_AMPartRef_EndVertex,     "EndVertex" },
    { API_AMPartRef_CustomVertex,  "CustomVertex" },
    { API_AMPartRef_Edge,          "Edge" },
    { API_AMPartRef_RatioEdge,     "RatioEdge" },
    { API_AMPartRef_Surface,       "Surface" },
    { API_AMPartRef_CustomSurface, "CustomSurface" },
    { API_AMPartRef_CustomEdge,    "CustomEdge" }
};

const EnumName<API_AnalyticalRigidityType> AnalyticalRigidityTypeNames[] = {
    { API_FreeType,                  "Free" },
    { API_RigidType,                 "Rigid" },
    { API_CustomType,                "Custom" },
    { API_RigidCompressionOnlyType,  "RigidCompressionOnly" },
    { API_RigidTensionOnlyType,      "RigidTensionOnly" },
    { API_CustomCompressionOnlyType, "CustomCompressionOnly" },
    { API_CustomTensionOnlyType,     "CustomTensionOnly" }
};

struct ReleaseComponent
{
    API_AnalyticalRigidityType API_AnalyticalReleaseDescription::* rigidity;
    double API_AnalyticalReleaseDescription::* stiffness;
    const char* rigidityName;
    const char* stiffnessName;
};

const ReleaseComponent AnalyticalReleaseComponents[] = {
    { &API_AnalyticalReleaseDescription::ux,  &API_AnalyticalReleaseDescription::stiffnessX,   "ux",  "stiffnessX" },
    { &API_AnalyticalReleaseDescription::uy,  &API_AnalyticalReleaseDescription::stiffnessY,   "uy",  "stiffnessY" },
    { &API_AnalyticalReleaseDescription::uz,  &API_AnalyticalReleaseDescription::stiffnessZ,   "uz",  "stiffnessZ" },
    { &API_AnalyticalReleaseDescription::fix, &API_AnalyticalReleaseDescription::stiffnessFix, "fix", "stiffnessFix" },
    { &API_AnalyticalReleaseDescription::fiy, &API_AnalyticalReleaseDescription::stiffnessFiy, "fiy", "stiffnessFiy" },
    { &API_AnalyticalReleaseDescription::fiz, &API_AnalyticalReleaseDescription::stiffnessFiz, "fiz", "stiffnessFiz" }
};
#endif

GSErrCode TAPIR_GetCurveElements (const API_Guid& amGuid, GS::Array<API_Guid>& curveElements)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_GetCurveElements (ACAPI_GetToken (), amGuid, curveElements);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_GetCurveElements (ACAPI_GetToken (), amGuid, curveElements);
#else
    return ACAPI_AnalyticalModel_GetCurveElements (amGuid, &curveElements);
#endif
}

GSErrCode TAPIR_GetSurfaceElements (const API_Guid& amGuid, GS::Array<API_Guid>& surfaceElements)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_GetSurfaceElements (ACAPI_GetToken (), amGuid, surfaceElements);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_GetSurfaceElements (ACAPI_GetToken (), amGuid, surfaceElements);
#else
    return ACAPI_AnalyticalModel_GetSurfaceElements (amGuid, &surfaceElements);
#endif
}

GSErrCode TAPIR_GetCurveMember (const API_Guid& amGuid, const API_Guid& elemGuid, API_AnalyticalCurveMember& curveMember)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_GetCurveMember (ACAPI_GetToken (), amGuid, elemGuid, curveMember);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_GetCurveMember (ACAPI_GetToken (), amGuid, elemGuid, curveMember);
#else
    return ACAPI_AnalyticalModel_GetCurveMember (amGuid, elemGuid, &curveMember);
#endif
}

GSErrCode TAPIR_GetSurfaceMember (const API_Guid& amGuid, const API_Guid& elemGuid, API_AnalyticalSurfaceMember& surfaceMember, API_ExportIdMappingType& idMapping)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_GetSurfaceMember (ACAPI_GetToken (), amGuid, elemGuid, surfaceMember, idMapping);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_GetSurfaceMember (ACAPI_GetToken (), amGuid, elemGuid, surfaceMember, idMapping);
#else
    return ACAPI_AnalyticalModel_GetSurfaceMember (amGuid, elemGuid, &surfaceMember, idMapping);
#endif
}

GSErrCode TAPIR_GetSegmentedSurfaceMember (const API_Guid& amGuid, const API_Guid& elemGuid, GS::Array<API_AnalyticalSurfaceMember>& surfaceMembers, double centralAngle, API_ExportIdMappingType& idMapping)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_GetSegmentedSurfaceMember (ACAPI_GetToken (), amGuid, elemGuid, surfaceMembers, centralAngle, idMapping);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_GetSegmentedSurfaceMember (ACAPI_GetToken (), amGuid, elemGuid, surfaceMembers, centralAngle, idMapping);
#else
    return ACAPI_AnalyticalModel_GetSegmentedSurfaceMember (amGuid, elemGuid, &surfaceMembers, centralAngle, idMapping);
#endif
}

GSErrCode TAPIR_GetAnalyticalMemberConnections (const API_Guid& amGuid, const API_Guid& elemGuid, GS::HashSet<API_Guid>& connections)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_GetAnalyticalMemberConnections (ACAPI_GetToken (), amGuid, elemGuid, connections);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_GetAnalyticalMemberConnections (ACAPI_GetToken (), amGuid, elemGuid, connections);
#else
    return ACAPI_AnalyticalModel_GetAnalyticalMemberConnections (amGuid, elemGuid, connections);
#endif
}

// Archicad 25 declares the functions that take an API_AnalyticalMemberPartRef too, but the fields of its
// part reference are not known here, so the commands using part references start with Archicad 26.
#ifdef ServerMainVers_2600
GSErrCode TAPIR_GetAnalyticalMemberPartRefCoord (const API_Guid& amGuid, const API_AnalyticalMemberPartRef& memberPartRef, API_AnalyticalNode& node)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_GetAnalyticalMemberPartRefCoord (ACAPI_GetToken (), amGuid, memberPartRef, node);
#else
    return ACAPI_AnalyticalModel_GetAnalyticalMemberPartRefCoord (ACAPI_GetToken (), amGuid, memberPartRef, node);
#endif
}

GSErrCode TAPIR_GetAnalyticalMemberPartRefCurve (const API_Guid& amGuid, const API_AnalyticalMemberPartRef& memberPartRef, API_AnalyticalCurve& curve)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_GetAnalyticalMemberPartRefCurve (ACAPI_GetToken (), amGuid, memberPartRef, curve);
#else
    return ACAPI_AnalyticalModel_GetAnalyticalMemberPartRefCurve (ACAPI_GetToken (), amGuid, memberPartRef, curve);
#endif
}

GSErrCode TAPIR_GetLCSOfAnalyticalMember (const API_AnalyticalMemberPartRef& memberPartRef, API_CoordinateSystem& coordinateSystem)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_GetLCSOfAnalyticalMember (ACAPI_GetToken (), memberPartRef, coordinateSystem);
#else
    return ACAPI_AnalyticalModel_GetLCSOfAnalyticalMember (ACAPI_GetToken (), memberPartRef, coordinateSystem);
#endif
}

GSErrCode TAPIR_GetLCSOfAnalyticalMemberInIntersection (const API_AnalyticalMemberPartRef& memberPartRef, const API_AnalyticalMemberPartRef& intersectingMemberPartRef, API_CoordinateSystem& coordinateSystem)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_GetLCSOfAnalyticalMemberInIntersection (ACAPI_GetToken (), memberPartRef, intersectingMemberPartRef, coordinateSystem);
#else
    return ACAPI_AnalyticalModel_GetLCSOfAnalyticalMemberInIntersection (ACAPI_GetToken (), memberPartRef, intersectingMemberPartRef, coordinateSystem);
#endif
}

GSErrCode TAPIR_GetAnalyticalRelease (const API_Guid& amGuid, const API_Guid& elemGuid, API_AnalyticalReleaseType& release)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_GetAnalyticalRelease (ACAPI_GetToken (), amGuid, elemGuid, release);
#else
    return ACAPI_AnalyticalModel_GetAnalyticalRelease (ACAPI_GetToken (), amGuid, elemGuid, release);
#endif
}

GSErrCode TAPIR_SetAnalyticalRelease (const API_Guid& elemGuid, const API_AnalyticalReleaseType& release)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_SetAnalyticalRelease (ACAPI_GetToken (), elemGuid, release);
#else
    return ACAPI_AnalyticalModel_SetAnalyticalRelease (ACAPI_GetToken (), elemGuid, release);
#endif
}
#endif

// API_Vector3D is API_Coord3D from Archicad 27 and its own struct with the same fields before.
template <typename Vector>
GS::ObjectState CreateVector3DObjectState (const Vector& v)
{
    return GS::ObjectState ("x", v.x, "y", v.y, "z", v.z);
}

GS::ObjectState CreateAnalyticalNodeObjectState (const API_AnalyticalNode& node)
{
    return GS::ObjectState (
        "nodeId", static_cast<Int32> (node.nodeId),
        "coord", Create3DCoordinateObjectState (node.coord));
}

GS::ObjectState CreateAnalyticalCurveObjectState (const API_AnalyticalCurve& curve)
{
    GS::ObjectState curveOS;
    AddEnumName (curveOS, "type", AnalyticalCurveTypeNames, curve.type);
    curveOS.Add ("begNode", CreateAnalyticalNodeObjectState (curve.begNode));
    curveOS.Add ("endNode", CreateAnalyticalNodeObjectState (curve.endNode));
    const auto& midCoords = curveOS.AddList<GS::ObjectState> ("midCoords");
    for (const API_Coord3D& coord : curve.midCoords) {
        midCoords (Create3DCoordinateObjectState (coord));
    }
    return curveOS;
}

void AddAnalyticalNodes (GS::ObjectState& os, const char* fieldName, const GS::Array<API_AnalyticalNode>& nodes)
{
    const auto& nodesOS = os.AddList<GS::ObjectState> (fieldName);
    for (const API_AnalyticalNode& node : nodes) {
        nodesOS (CreateAnalyticalNodeObjectState (node));
    }
}

void AddAnalyticalCurves (GS::ObjectState& os, const char* fieldName, const GS::Array<API_AnalyticalCurve>& curves)
{
    const auto& curvesOS = os.AddList<GS::ObjectState> (fieldName);
    for (const API_AnalyticalCurve& curve : curves) {
        curvesOS (CreateAnalyticalCurveObjectState (curve));
    }
}

// The profile image of Archicad 26 and newer has no JSON form and is left out.
GS::ObjectState CreateAnalyticalCrossSectionObjectState (const API_AnalyticalCrossSection& crossSection)
{
    GS::ObjectState crossSectionOS;
    AddEnumName (crossSectionOS, "crossSectionType", AnalyticalCrossSectionTypeNames, crossSection.crossSectionType);
    crossSectionOS.Add ("width", crossSection.width);
    crossSectionOS.Add ("height", crossSection.height);
    crossSectionOS.Add ("veneerThickness", crossSection.veneerThickness);
    crossSectionOS.Add ("profileAttrIndex", GetAttributeIndex (crossSection.profileAttrIndex));
    const auto& materialAttrIndices = crossSectionOS.AddList<Int32> ("materialAttrIndices");
    for (const API_AttributeIndex& materialAttrIndex : crossSection.materialAttrIndices) {
        materialAttrIndices (GetAttributeIndex (materialAttrIndex));
    }
    const auto& profileParameters = crossSectionOS.AddList<GS::ObjectState> ("profileParameters");
    for (const auto& kv : crossSection.profileParameters) {
        profileParameters (GS::ObjectState (
            "parameterId", CreateGuidObjectState (PairKey (kv)),
            "value", PairValue (kv)));
    }
#ifdef ServerMainVers_2600
    AddEnumName (crossSectionOS, "alignment", AnalyticalAlignmentTypeNames, crossSection.alignment);
#endif
    return crossSectionOS;
}

GS::ObjectState CreateAnalyticalCurveMemberObjectState (const API_AnalyticalCurveMember& curveMember)
{
    GS::ObjectState curveMemberOS;
    AddEnumName (curveMemberOS, "analyticalMemberType", AnalyticalMemberTypeNames, curveMember.analyticalMemberType);
    curveMemberOS.Add ("elemGuid", CreateGuidObjectState (curveMember.elemGuid));
    curveMemberOS.Add ("crossSection", CreateAnalyticalCrossSectionObjectState (curveMember.crossSection));
    curveMemberOS.Add ("curve", CreateAnalyticalCurveObjectState (curveMember.curve));
    AddAnalyticalNodes (curveMemberOS, "internalNodes", curveMember.internalNodes);
    curveMemberOS.Add ("rotationAngle", curveMember.rotationAngle);
    curveMemberOS.Add ("ey", curveMember.ey);
    curveMemberOS.Add ("eyVector", CreateVector3DObjectState (curveMember.eyVector));
    curveMemberOS.Add ("ez", curveMember.ez);
    curveMemberOS.Add ("ezVector", CreateVector3DObjectState (curveMember.ezVector));
    curveMemberOS.Add ("layerAttrIndex", GetAttributeIndex (curveMember.layerAttrIndex));
    AddEnumName (curveMemberOS, "FEMType", Analytical1DFEMTypeNames, curveMember.FEMType);
#ifdef ServerMainVers_2600
    const auto& varyingSegmentList = curveMemberOS.AddList<GS::ObjectState> ("varyingSegmentList");
    for (const API_AnalyticalVaryingSegment& segment : curveMember.varyingSegmentList) {
        GS::ObjectState segmentOS;
        segmentOS.Add ("begProfile", CreateAnalyticalCrossSectionObjectState (segment.begProfile));
        if (segment.endProfile.HasValue ()) {
            segmentOS.Add ("endProfile", CreateAnalyticalCrossSectionObjectState (*segment.endProfile));
        }
        segmentOS.Add ("span", segment.span);
        varyingSegmentList (segmentOS);
    }
#endif
    return curveMemberOS;
}

GS::ObjectState CreateAnalyticalSurfaceObjectState (const API_AnalyticalSurface& surface)
{
    GS::ObjectState surfaceOS;
    AddEnumName (surfaceOS, "surfaceType", AnalyticalSurfaceTypeNames, surface.surfaceType);
    surfaceOS.Add ("planeSurface", GS::ObjectState (
        "basePoint", Create3DCoordinateObjectState (surface.planeSurface.basePoint),
        "normalVector", CreateVector3DObjectState (surface.planeSurface.normalVector)));
    surfaceOS.Add ("cylinderSurface", GS::ObjectState (
        "basePoint", Create3DCoordinateObjectState (surface.cylinderSurface.basePoint),
        "axisDirection", CreateVector3DObjectState (surface.cylinderSurface.axisDirection),
        "referenceRay", CreateVector3DObjectState (surface.cylinderSurface.referenceRay)));
    return surfaceOS;
}

GS::ObjectState CreateAnalyticalSurfaceMemberObjectState (const API_AnalyticalSurfaceMember& surfaceMember)
{
    GS::ObjectState surfaceMemberOS;
    AddEnumName (surfaceMemberOS, "analyticalMemberType", AnalyticalMemberTypeNames, surfaceMember.analyticalMemberType);
    surfaceMemberOS.Add ("elemGuid", CreateGuidObjectState (surfaceMember.elemGuid));
    surfaceMemberOS.Add ("surface", CreateAnalyticalSurfaceObjectState (surfaceMember.surface));
    AddAnalyticalCurves (surfaceMemberOS, "contour", surfaceMember.contour);
    const auto& holeContours = surfaceMemberOS.AddList<GS::ObjectState> ("holeContours");
    for (const GS::Array<API_AnalyticalCurve>& holeContour : surfaceMember.holeContours) {
        GS::ObjectState holeContourOS;
        AddAnalyticalCurves (holeContourOS, "contour", holeContour);
        holeContours (holeContourOS);
    }
    AddAnalyticalNodes (surfaceMemberOS, "internalNodes", surfaceMember.internalNodes);
    surfaceMemberOS.Add ("thickness", surfaceMember.thickness);
#ifdef ServerMainVers_2600
    surfaceMemberOS.Add ("lcsXVector", CreateVector3DObjectState (surfaceMember.lcsXVector));
#endif
    surfaceMemberOS.Add ("ez", surfaceMember.ez);
    surfaceMemberOS.Add ("ezVector", CreateVector3DObjectState (surfaceMember.ezVector));
    surfaceMemberOS.Add ("materialAttrIndex", GetAttributeIndex (surfaceMember.materialAttrIndex));
    surfaceMemberOS.Add ("layerAttrIndex", GetAttributeIndex (surfaceMember.layerAttrIndex));
    AddEnumName (surfaceMemberOS, "FEMType", Analytical2DFEMTypeNames, surfaceMember.FEMType);
    surfaceMemberOS.Add ("groupId", CreateGuidObjectState (surfaceMember.groupId));
    return surfaceMemberOS;
}

#ifdef ServerMainVers_2600
GS::ObjectState CreateInternalAnalyticalMemberPartIdObjectState (const API_InternalAnalyticalMemberPartId& partId)
{
    return GS::ObjectState (
        "contourIdx", static_cast<Int32> (partId.contourIdx),
        "edgeOrVertexIdx", static_cast<Int32> (partId.edgeOrVertexIdx),
        "edgeFragmentIndex", static_cast<Int32> (partId.edgeFragmentIndex));
}

GS::ObjectState CreateExportMappingTableObjectState (const API_ExportMappingTable& table)
{
    GS::ObjectState tableOS;
    const auto& items = tableOS.AddList<GS::ObjectState> ("items");
    for (const auto& kv : table) {
        GS::ObjectState item;
        item.Add ("partId", CreateInternalAnalyticalMemberPartIdObjectState (PairKey (kv)));
        const auto& elemPartIds = item.AddList<GS::ObjectState> ("elemPartIds");
        for (const API_AnalyticalElemPartId& elemPartId : PairValue (kv)) {
            elemPartIds (GS::ObjectState (
                "memberGuid", CreateGuidObjectState (elemPartId.memberGuid),
                "contourIndex", static_cast<Int32> (elemPartId.contourIndex),
                "edgeOrVertexIndex", static_cast<Int32> (elemPartId.edgeOrVertexIndex)));
        }
        items (item);
    }
    return tableOS;
}

GS::ObjectState CreateExportIdMappingObjectState (const API_ExportIdMappingType& idMapping)
{
    return GS::ObjectState (
        "edges", CreateExportMappingTableObjectState (idMapping.edges),
        "vertices", CreateExportMappingTableObjectState (idMapping.vertices));
}

GS::ObjectState CreateAnalyticalMemberPartRefObjectState (const API_AnalyticalMemberPartRef& memberPartRef)
{
    GS::ObjectState memberPartRefOS;
    memberPartRefOS.Add ("elemGuid", CreateGuidObjectState (memberPartRef.elemGuid));
    AddEnumName (memberPartRefOS, "partRefType", AnalyticalMemberPartRefTypeNames, memberPartRef.partRefType);
    memberPartRefOS.Add ("partId", CreateInternalAnalyticalMemberPartIdObjectState (memberPartRef.partId));
    memberPartRefOS.Add ("customVertexData", GS::ObjectState ("customVertexCoord", Create3DCoordinateObjectState (memberPartRef.customVertexData.customVertexCoord)));
    memberPartRefOS.Add ("ratioEdgeData", GS::ObjectState (
        "ratioStart", memberPartRef.ratioEdgeData.ratioStart,
        "ratioEnd", memberPartRef.ratioEdgeData.ratioEnd));
    return memberPartRefOS;
}

// Fills the part reference from its JSON form; partId, customVertexData and ratioEdgeData are zero when
// left out. Returns an error response on failure.
GS::Optional<GS::ObjectState> GetAnalyticalMemberPartRefFromObjectState (const GS::ObjectState& memberPartRefOS, API_AnalyticalMemberPartRef& memberPartRef)
{
    const GS::ObjectState* elemGuid = memberPartRefOS.Get ("elemGuid");
    if (elemGuid == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "The member part reference has no elemGuid.");
    }
    memberPartRef.elemGuid = GetGuidFromObjectState (*elemGuid);

    GS::UniString partRefType;
    if (!memberPartRefOS.Get ("partRefType", partRefType)) {
        return CreateErrorResponse (APIERR_BADPARS, "The member part reference has no partRefType.");
    }
    if (!EnumFromString (AnalyticalMemberPartRefTypeNames, partRefType, memberPartRef.partRefType)) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("Unknown partRefType '%T'.", partRefType.ToPrintf ()));
    }

    Int32 contourIdx = 0;
    Int32 edgeOrVertexIdx = 0;
    Int32 edgeFragmentIndex = 0;
    const GS::ObjectState* partId = memberPartRefOS.Get ("partId");
    if (partId != nullptr) {
        partId->Get ("contourIdx", contourIdx);
        partId->Get ("edgeOrVertexIdx", edgeOrVertexIdx);
        partId->Get ("edgeFragmentIndex", edgeFragmentIndex);
    }
    memberPartRef.partId.contourIdx = static_cast<UIndex> (contourIdx);
    memberPartRef.partId.edgeOrVertexIdx = static_cast<UIndex> (edgeOrVertexIdx);
    memberPartRef.partId.edgeFragmentIndex = static_cast<UIndex> (edgeFragmentIndex);

    memberPartRef.customVertexData.customVertexCoord = API_Coord3D {};
    const GS::ObjectState* customVertexData = memberPartRefOS.Get ("customVertexData");
    if (customVertexData != nullptr) {
        const GS::ObjectState* customVertexCoord = customVertexData->Get ("customVertexCoord");
        if (customVertexCoord != nullptr) {
            memberPartRef.customVertexData.customVertexCoord = Get3DCoordinateFromObjectState (*customVertexCoord);
        }
    }

    memberPartRef.ratioEdgeData.ratioStart = 0.0;
    memberPartRef.ratioEdgeData.ratioEnd = 0.0;
    const GS::ObjectState* ratioEdgeData = memberPartRefOS.Get ("ratioEdgeData");
    if (ratioEdgeData != nullptr) {
        ratioEdgeData->Get ("ratioStart", memberPartRef.ratioEdgeData.ratioStart);
        ratioEdgeData->Get ("ratioEnd", memberPartRef.ratioEdgeData.ratioEnd);
    }

    return GS::NoValue;
}

GS::ObjectState CreateAnalyticalReleaseObjectState (const API_AnalyticalReleaseType& release)
{
    GS::ObjectState releaseOS;
    releaseOS.Add ("guid", CreateGuidObjectState (release.guid));
    const auto& releaseDescriptions = releaseOS.AddList<GS::ObjectState> ("releaseDescriptions");
    for (const API_AnalyticalReleaseDescription& description : release.releaseDescriptions) {
        GS::ObjectState descriptionOS;
        for (const ReleaseComponent& component : AnalyticalReleaseComponents) {
            AddEnumName (descriptionOS, component.rigidityName, AnalyticalRigidityTypeNames, description.*(component.rigidity));
            descriptionOS.Add (component.stiffnessName, description.*(component.stiffness));
        }
        descriptionOS.Add ("amPartRef", CreateAnalyticalMemberPartRefObjectState (description.amPartRef));
        releaseDescriptions (descriptionOS);
    }
    return releaseOS;
}

// Fills the release from its JSON form, as GetAnalyticalReleases returns it. Every rigidity is required,
// a stiffness left out is 0. Returns an error response on failure.
GS::Optional<GS::ObjectState> GetAnalyticalReleaseFromObjectState (const GS::ObjectState& releaseOS, API_AnalyticalReleaseType& release)
{
    const GS::ObjectState* guid = releaseOS.Get ("guid");
    if (guid == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "The release has no guid.");
    }
    release.guid = GetGuidFromObjectState (*guid);

    GS::Array<GS::ObjectState> descriptionsOS;
    releaseOS.Get ("releaseDescriptions", descriptionsOS);
    release.releaseDescriptions.Clear ();
    for (const GS::ObjectState& descriptionOS : descriptionsOS) {
        API_AnalyticalReleaseDescription description {};
        for (const ReleaseComponent& component : AnalyticalReleaseComponents) {
            GS::UniString rigidity;
            if (!descriptionOS.Get (component.rigidityName, rigidity)) {
                return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("A release description has no %s.", component.rigidityName));
            }
            if (!EnumFromString (AnalyticalRigidityTypeNames, rigidity, description.*(component.rigidity))) {
                return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("Unknown %s '%T'.", component.rigidityName, rigidity.ToPrintf ()));
            }
            description.*(component.stiffness) = 0.0;
            descriptionOS.Get (component.stiffnessName, description.*(component.stiffness));
        }
        const GS::ObjectState* amPartRef = descriptionOS.Get ("amPartRef");
        if (amPartRef == nullptr) {
            return CreateErrorResponse (APIERR_BADPARS, "A release description has no amPartRef.");
        }
        const GS::Optional<GS::ObjectState> partRefError = GetAnalyticalMemberPartRefFromObjectState (*amPartRef, description.amPartRef);
        if (partRefError.HasValue ()) {
            return partRefError;
        }
        release.releaseDescriptions.Push (description);
    }
    return GS::NoValue;
}

GS::ObjectState CreateCoordinateSystemObjectState (const API_CoordinateSystem& coordinateSystem)
{
    return GS::ObjectState (
        "xVector", CreateVector3DObjectState (coordinateSystem.xVector),
        "yVector", CreateVector3DObjectState (coordinateSystem.yVector));
}

// Supports and links are read from and written to their API_Element with the *FromElement and
// SetElementFrom* functions, which Archicad 25 does not have, and refer to member parts, so they
// start with Archicad 26 as the part references do.
GSErrCode TAPIR_GetAnalyticalSupportGeometry (const API_Guid& amGuid, const API_Guid& elemGuid, API_AnalyticalSupportGeometry& geometry)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_GetAnalyticalSupportGeometry (ACAPI_GetToken (), amGuid, elemGuid, geometry);
#else
    return ACAPI_AnalyticalModel_GetAnalyticalSupportGeometry (ACAPI_GetToken (), amGuid, elemGuid, geometry);
#endif
}

GSErrCode TAPIR_GetSupportFromElement (const API_Element& element, API_AnalyticalSupportType& support)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_GetSupportFromElement (ACAPI_GetToken (), element, support);
#else
    return ACAPI_AnalyticalModel_GetSupportFromElement (ACAPI_GetToken (), element, support);
#endif
}

GSErrCode TAPIR_SetElementFromSupport (const API_AnalyticalSupportType& support, API_Element& element)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_SetElementFromSupport (ACAPI_GetToken (), support, element);
#else
    return ACAPI_AnalyticalModel_SetElementFromSupport (ACAPI_GetToken (), support, element);
#endif
}

GSErrCode TAPIR_GetAnalyticalLinkGeometry (const API_Guid& amGuid, const API_Guid& elemGuid, API_AnalyticalLinkGeometry& geometry)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_GetAnalyticalLinkGeometry (ACAPI_GetToken (), amGuid, elemGuid, geometry);
#else
    return ACAPI_AnalyticalModel_GetAnalyticalLinkGeometry (ACAPI_GetToken (), amGuid, elemGuid, geometry);
#endif
}

GSErrCode TAPIR_GetLinkFromElement (const API_Element& element, API_AnalyticalLinkType& link)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_GetLinkFromElement (ACAPI_GetToken (), element, link);
#else
    return ACAPI_AnalyticalModel_GetLinkFromElement (ACAPI_GetToken (), element, link);
#endif
}

GSErrCode TAPIR_SetElementFromLink (const API_AnalyticalLinkType& link, API_Element& element)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_SetElementFromLink (ACAPI_GetToken (), link, element);
#else
    return ACAPI_AnalyticalModel_SetElementFromLink (ACAPI_GetToken (), link, element);
#endif
}

GSErrCode TAPIR_ConvertAnalyticalLinkToNonShortest (const API_Guid& amGuid, const API_Guid& elemGuid, API_AnalyticalLinkType& link)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_ConvertAnalyticalLinkToNonShortest (ACAPI_GetToken (), amGuid, elemGuid, link);
#else
    return ACAPI_AnalyticalModel_ConvertAnalyticalLinkToNonShortest (ACAPI_GetToken (), amGuid, elemGuid, link);
#endif
}

const EnumName<API_AnalyticalSupport_SupportType> AnalyticalSupportTypeNames[] = {
    { API_SimplePoint, "SimplePoint" },
    { API_SingleLine,  "SingleLine" },
    { API_Surface,     "Surface" }
};

const EnumName<API_AnalyticalCoordSysDirection> AnalyticalCoordSysDirectionNames[] = {
    { API_Global, "Global" },
    { API_Local,  "Local" }
};

const EnumName<API_AnalyticalLink_LinkGeometry> AnalyticalLinkGeometryNames[] = {
    { API_Link1D, "Link1D" },
    { API_Link2D, "Link2D" }
};

const EnumName<API_AnalyticalLink_LinkType> AnalyticalLinkTypeNames[] = {
    { API_Rigid,  "Rigid" },
    { API_Spring, "Spring" }
};

const EnumName<API_AnalyticalLink_RigidLinkConnectionType> AnalyticalRigidLinkConnectionTypeNames[] = {
    { API_RigidConnection, "RigidConnection" },
    { API_HingeConnection, "HingeConnection" }
};

template <typename Settings>
struct RigidityComponent
{
    API_AnalyticalRigidityType Settings::* type;
    double Settings::* value;
    const char* typeName;
    const char* valueName;
};

template <typename Settings>
struct ResistanceComponent
{
    bool Settings::* resistance;
    double Settings::* value;
    const char* resistanceName;
    const char* valueName;
};

const RigidityComponent<API_AnalyticalSupport_SupportValues> AnalyticalSupportValueComponents[] = {
    { &API_AnalyticalSupport_SupportValues::xType,  &API_AnalyticalSupport_SupportValues::xValue,  "xType",  "xValue" },
    { &API_AnalyticalSupport_SupportValues::yType,  &API_AnalyticalSupport_SupportValues::yValue,  "yType",  "yValue" },
    { &API_AnalyticalSupport_SupportValues::zType,  &API_AnalyticalSupport_SupportValues::zValue,  "zType",  "zValue" },
    { &API_AnalyticalSupport_SupportValues::rxType, &API_AnalyticalSupport_SupportValues::rxValue, "rxType", "rxValue" },
    { &API_AnalyticalSupport_SupportValues::ryType, &API_AnalyticalSupport_SupportValues::ryValue, "ryType", "ryValue" },
    { &API_AnalyticalSupport_SupportValues::rzType, &API_AnalyticalSupport_SupportValues::rzValue, "rzType", "rzValue" }
};

const RigidityComponent<API_AnalyticalLink_Translation> AnalyticalLinkTranslationRigidities[] = {
    { &API_AnalyticalLink_Translation::kxType, &API_AnalyticalLink_Translation::kxValue, "kxType", "kxValue" },
    { &API_AnalyticalLink_Translation::kyType, &API_AnalyticalLink_Translation::kyValue, "kyType", "kyValue" },
    { &API_AnalyticalLink_Translation::kzType, &API_AnalyticalLink_Translation::kzValue, "kzType", "kzValue" }
};

const ResistanceComponent<API_AnalyticalLink_Translation> AnalyticalLinkTranslationResistances[] = {
    { &API_AnalyticalLink_Translation::resistanceFx, &API_AnalyticalLink_Translation::fxValue, "resistanceFx", "fxValue" },
    { &API_AnalyticalLink_Translation::resistanceFy, &API_AnalyticalLink_Translation::fyValue, "resistanceFy", "fyValue" },
    { &API_AnalyticalLink_Translation::resistanceFz, &API_AnalyticalLink_Translation::fzValue, "resistanceFz", "fzValue" }
};

const RigidityComponent<API_AnalyticalLink_Rotation> AnalyticalLinkRotationRigidities[] = {
    { &API_AnalyticalLink_Rotation::kxxType, &API_AnalyticalLink_Rotation::kxxValue, "kxxType", "kxxValue" },
    { &API_AnalyticalLink_Rotation::kyyType, &API_AnalyticalLink_Rotation::kyyValue, "kyyType", "kyyValue" },
    { &API_AnalyticalLink_Rotation::kzzType, &API_AnalyticalLink_Rotation::kzzValue, "kzzType", "kzzValue" }
};

const ResistanceComponent<API_AnalyticalLink_Rotation> AnalyticalLinkRotationResistances[] = {
    { &API_AnalyticalLink_Rotation::resistanceMx, &API_AnalyticalLink_Rotation::mxValue, "resistanceMx", "mxValue" },
    { &API_AnalyticalLink_Rotation::resistanceMy, &API_AnalyticalLink_Rotation::myValue, "resistanceMy", "myValue" },
    { &API_AnalyticalLink_Rotation::resistanceMz, &API_AnalyticalLink_Rotation::mzValue, "resistanceMz", "mzValue" }
};

// Reads a required enum field by its name. Returns an error response on failure.
template <typename EnumType, size_t N>
GS::Optional<GS::ObjectState> GetEnumField (const GS::ObjectState& os, const char* objectName, const char* fieldName, const EnumName<EnumType> (&names)[N], EnumType& value)
{
    GS::UniString name;
    if (!os.Get (fieldName, name)) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("%s has no %s.", objectName, fieldName));
    }
    if (!EnumFromString (names, name, value)) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("Unknown %s.%s '%T'.", objectName, fieldName, name.ToPrintf ()));
    }
    return GS::NoValue;
}

// Reads a required JSON object field. Returns an error response when it is missing.
GS::Optional<GS::ObjectState> GetObjectField (const GS::ObjectState& os, const char* objectName, const char* fieldName, const GS::ObjectState*& field)
{
    field = os.Get (fieldName);
    if (field == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("%s has no %s.", objectName, fieldName));
    }
    return GS::NoValue;
}

template <typename Settings, size_t N>
GS::ObjectState CreateRigiditiesObjectState (const Settings& settings, const RigidityComponent<Settings> (&rigidities)[N])
{
    GS::ObjectState os;
    for (const RigidityComponent<Settings>& component : rigidities) {
        AddEnumName (os, component.typeName, AnalyticalRigidityTypeNames, settings.*(component.type));
        os.Add (component.valueName, settings.*(component.value));
    }
    return os;
}

// Every rigidity type is required; a value left out is 0. Returns an error response on failure.
template <typename Settings, size_t N>
GS::Optional<GS::ObjectState> GetRigiditiesFromObjectState (const GS::ObjectState& os, const char* objectName, const RigidityComponent<Settings> (&rigidities)[N], Settings& settings)
{
    for (const RigidityComponent<Settings>& component : rigidities) {
        const GS::Optional<GS::ObjectState> typeError = GetEnumField (os, objectName, component.typeName, AnalyticalRigidityTypeNames, settings.*(component.type));
        if (typeError.HasValue ()) {
            return typeError;
        }
        settings.*(component.value) = 0.0;
        os.Get (component.valueName, settings.*(component.value));
    }
    return GS::NoValue;
}

template <typename Settings, size_t R, size_t S>
GS::ObjectState CreateSpringComponentObjectState (const Settings& settings, const RigidityComponent<Settings> (&rigidities)[R], const ResistanceComponent<Settings> (&resistances)[S])
{
    GS::ObjectState os = CreateRigiditiesObjectState (settings, rigidities);
    for (const ResistanceComponent<Settings>& component : resistances) {
        os.Add (component.resistanceName, settings.*(component.resistance));
        os.Add (component.valueName, settings.*(component.value));
    }
    return os;
}

// A resistance left out is false and its value 0. Returns an error response on failure.
template <typename Settings, size_t R, size_t S>
GS::Optional<GS::ObjectState> GetSpringComponentFromObjectState (const GS::ObjectState& os, const char* objectName, const RigidityComponent<Settings> (&rigidities)[R], const ResistanceComponent<Settings> (&resistances)[S], Settings& settings)
{
    const GS::Optional<GS::ObjectState> error = GetRigiditiesFromObjectState (os, objectName, rigidities, settings);
    if (error.HasValue ()) {
        return error;
    }
    for (const ResistanceComponent<Settings>& component : resistances) {
        settings.*(component.resistance) = false;
        os.Get (component.resistanceName, settings.*(component.resistance));
        settings.*(component.value) = 0.0;
        os.Get (component.valueName, settings.*(component.value));
    }
    return GS::NoValue;
}

GS::ObjectState CreateAnalyticalSupportObjectState (const API_AnalyticalSupportType& support)
{
    const API_AnalyticalSupport_Settings& settings = support.supportSettings;
    GS::ObjectState settingsOS;
    AddEnumName (settingsOS, "supportType", AnalyticalSupportTypeNames, settings.supportType);
    settingsOS.Add ("supportValues", CreateRigiditiesObjectState (settings.supportValues, AnalyticalSupportValueComponents));
    AddEnumName (settingsOS, "coordinateSystem", AnalyticalCoordSysDirectionNames, settings.coordinateSystem);
    return GS::ObjectState (
        "supportSettings", settingsOS,
        "supportedMemberPartRef", CreateAnalyticalMemberPartRefObjectState (support.supportedMemberPartRef));
}

// Fills the support from its JSON form, as GetAnalyticalSupports returns it. Returns an error response on failure.
GS::Optional<GS::ObjectState> GetAnalyticalSupportFromObjectState (const GS::ObjectState& supportOS, API_AnalyticalSupportType& support)
{
    const GS::ObjectState* settingsOS = nullptr;
    GS::Optional<GS::ObjectState> error = GetObjectField (supportOS, "The support", "supportSettings", settingsOS);
    if (error.HasValue ()) {
        return error;
    }
    API_AnalyticalSupport_Settings& settings = support.supportSettings;
    error = GetEnumField (*settingsOS, "supportSettings", "supportType", AnalyticalSupportTypeNames, settings.supportType);
    if (error.HasValue ()) {
        return error;
    }
    const GS::ObjectState* supportValuesOS = nullptr;
    error = GetObjectField (*settingsOS, "supportSettings", "supportValues", supportValuesOS);
    if (error.HasValue ()) {
        return error;
    }
    error = GetRigiditiesFromObjectState (*supportValuesOS, "supportValues", AnalyticalSupportValueComponents, settings.supportValues);
    if (error.HasValue ()) {
        return error;
    }
    error = GetEnumField (*settingsOS, "supportSettings", "coordinateSystem", AnalyticalCoordSysDirectionNames, settings.coordinateSystem);
    if (error.HasValue ()) {
        return error;
    }

    const GS::ObjectState* memberPartRefOS = nullptr;
    error = GetObjectField (supportOS, "The support", "supportedMemberPartRef", memberPartRefOS);
    if (error.HasValue ()) {
        return error;
    }
    return GetAnalyticalMemberPartRefFromObjectState (*memberPartRefOS, support.supportedMemberPartRef);
}

GS::ObjectState CreateAnalyticalLinkObjectState (const API_AnalyticalLinkType& link)
{
    const API_AnalyticalLink_Settings& settings = link.linkSettings;
    GS::ObjectState settingsOS;
    AddEnumName (settingsOS, "geometry", AnalyticalLinkGeometryNames, settings.geometry);
    AddEnumName (settingsOS, "type", AnalyticalLinkTypeNames, settings.type);

    GS::ObjectState rigidSettingsOS;
    AddEnumName (rigidSettingsOS, "startConnectionType", AnalyticalRigidLinkConnectionTypeNames, settings.rigidSettings.startConnectionType);
    AddEnumName (rigidSettingsOS, "endConnectionType", AnalyticalRigidLinkConnectionTypeNames, settings.rigidSettings.endConnectionType);
    settingsOS.Add ("rigidSettings", rigidSettingsOS);

    GS::ObjectState springSettingsOS;
    AddEnumName (springSettingsOS, "direction", AnalyticalCoordSysDirectionNames, settings.springSettings.direction);
    springSettingsOS.Add ("translation", CreateSpringComponentObjectState (settings.springSettings.translation, AnalyticalLinkTranslationRigidities, AnalyticalLinkTranslationResistances));
    springSettingsOS.Add ("rotation", CreateSpringComponentObjectState (settings.springSettings.rotation, AnalyticalLinkRotationRigidities, AnalyticalLinkRotationResistances));
    settingsOS.Add ("springSettings", springSettingsOS);

    return GS::ObjectState (
        "linkSettings", settingsOS,
        "startElementPartRef", CreateAnalyticalMemberPartRefObjectState (link.startElementPartRef),
        "endElementPartRef", CreateAnalyticalMemberPartRefObjectState (link.endElementPartRef));
}

// Fills the link from its JSON form, as GetAnalyticalLinks returns it. Both the rigid and the spring
// settings are required, whichever type the link has. Returns an error response on failure.
GS::Optional<GS::ObjectState> GetAnalyticalLinkFromObjectState (const GS::ObjectState& linkOS, API_AnalyticalLinkType& link)
{
    const GS::ObjectState* settingsOS = nullptr;
    GS::Optional<GS::ObjectState> error = GetObjectField (linkOS, "The link", "linkSettings", settingsOS);
    if (error.HasValue ()) {
        return error;
    }
    API_AnalyticalLink_Settings& settings = link.linkSettings;
    error = GetEnumField (*settingsOS, "linkSettings", "geometry", AnalyticalLinkGeometryNames, settings.geometry);
    if (error.HasValue ()) {
        return error;
    }
    error = GetEnumField (*settingsOS, "linkSettings", "type", AnalyticalLinkTypeNames, settings.type);
    if (error.HasValue ()) {
        return error;
    }

    const GS::ObjectState* rigidSettingsOS = nullptr;
    error = GetObjectField (*settingsOS, "linkSettings", "rigidSettings", rigidSettingsOS);
    if (error.HasValue ()) {
        return error;
    }
    error = GetEnumField (*rigidSettingsOS, "rigidSettings", "startConnectionType", AnalyticalRigidLinkConnectionTypeNames, settings.rigidSettings.startConnectionType);
    if (error.HasValue ()) {
        return error;
    }
    error = GetEnumField (*rigidSettingsOS, "rigidSettings", "endConnectionType", AnalyticalRigidLinkConnectionTypeNames, settings.rigidSettings.endConnectionType);
    if (error.HasValue ()) {
        return error;
    }

    const GS::ObjectState* springSettingsOS = nullptr;
    error = GetObjectField (*settingsOS, "linkSettings", "springSettings", springSettingsOS);
    if (error.HasValue ()) {
        return error;
    }
    error = GetEnumField (*springSettingsOS, "springSettings", "direction", AnalyticalCoordSysDirectionNames, settings.springSettings.direction);
    if (error.HasValue ()) {
        return error;
    }
    const GS::ObjectState* translationOS = nullptr;
    error = GetObjectField (*springSettingsOS, "springSettings", "translation", translationOS);
    if (error.HasValue ()) {
        return error;
    }
    error = GetSpringComponentFromObjectState (*translationOS, "translation", AnalyticalLinkTranslationRigidities, AnalyticalLinkTranslationResistances, settings.springSettings.translation);
    if (error.HasValue ()) {
        return error;
    }
    const GS::ObjectState* rotationOS = nullptr;
    error = GetObjectField (*springSettingsOS, "springSettings", "rotation", rotationOS);
    if (error.HasValue ()) {
        return error;
    }
    error = GetSpringComponentFromObjectState (*rotationOS, "rotation", AnalyticalLinkRotationRigidities, AnalyticalLinkRotationResistances, settings.springSettings.rotation);
    if (error.HasValue ()) {
        return error;
    }

    const GS::ObjectState* startElementPartRefOS = nullptr;
    error = GetObjectField (linkOS, "The link", "startElementPartRef", startElementPartRefOS);
    if (error.HasValue ()) {
        return error;
    }
    error = GetAnalyticalMemberPartRefFromObjectState (*startElementPartRefOS, link.startElementPartRef);
    if (error.HasValue ()) {
        return error;
    }
    const GS::ObjectState* endElementPartRefOS = nullptr;
    error = GetObjectField (linkOS, "The link", "endElementPartRef", endElementPartRefOS);
    if (error.HasValue ()) {
        return error;
    }
    return GetAnalyticalMemberPartRefFromObjectState (*endElementPartRefOS, link.endElementPartRef);
}

template <typename Geometry>
GS::ObjectState CreateStiffnessGeometryObjectState (const Geometry& geometry)
{
    GS::ObjectState geometryOS;
    const auto& coordinates = geometryOS.AddList<GS::ObjectState> ("coordinates");
    for (const API_Coord3D& coord : geometry.coordinates) {
        coordinates (Create3DCoordinateObjectState (coord));
    }
    geometryOS.Add ("translationStiffnessVector", CreateVector3DObjectState (geometry.translationStiffnessVector));
    geometryOS.Add ("rotationStiffnessVector", CreateVector3DObjectState (geometry.rotationStiffnessVector));
    return geometryOS;
}

GS::ObjectState CreateAnalyticalLinkGeometryObjectState (const API_AnalyticalLinkGeometry& geometry)
{
    GS::ObjectState geometryOS = CreateStiffnessGeometryObjectState (geometry);
    AddAnalyticalCurves (geometryOS, "curves", geometry.curves);
    return geometryOS;
}

// Reads the element and checks its type, the class ID of an external element type (e.g. API_AnalyticalSupportID).
// Returns an error response on failure.
GS::Optional<GS::ObjectState> GetElementOfType (const API_Guid& elemGuid, const API_Guid& classID, const char* typeName, API_Element& element)
{
    element = {};
    element.header.guid = elemGuid;
    const GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the element.");
    }
    if (element.header.type.classID != classID) {
        return CreateErrorResponse (APIERR_BADID, GS::UniString::Printf ("The element is not an %s.", typeName));
    }
    return GS::NoValue;
}

// Creates one element of the given type on layer; setElement fills it from the support or link
// (SetElementFromSupport and SetElementFromLink set the type and the external element data). It is built as in the
// DevKit's StructuralAnalyticalModel_Test, in its order: a new element filled first, then its header, no memo,
// renovation status Existing in no renovation filter (see CreateAnalyticalLoadElement).
template <typename SetElement>
GS::ObjectState CreateAnalyticalElement (const API_Guid& classID, const char* typeName, const API_AttributeIndex& layer, const SetElement& setElement)
{
    API_Element element = {};
    GSErrCode err = setElement (element);
    if (err != NoError) {
        return CreateErrorResponse (err, GS::UniString::Printf ("Failed to fill the %s element.", typeName));
    }
    element.header.type = API_ElemType (classID);
    element.header.layer = layer;
    element.header.renovationStatus = API_ExistingStatus;
    element.header.renovationFilterGuid = APINULLGuid;
    err = ACAPI_Element_Create (&element, nullptr);
    if (err != NoError) {
        return CreateErrorResponse (err, GS::UniString::Printf ("Failed to create the %s.", typeName));
    }
    return CreateElementIdObjectState (element.header.guid);
}

// Creates one support, on the layer of its supported member. The defaults of the Analytical Support tool are not
// read, as ACAPI_Element_GetDefaults of the load classes makes Archicad exit (#3650) and is the likely cause here
// too: the first support always failed with APIERR_COMMANDFAILED in Archicad 27 to 30, whatever its form and also
// when only the layer of the defaults was used, while a link was created (#3842).
GS::ObjectState CreateAnalyticalSupport (const API_AnalyticalSupportType& support)
{
    API_Elem_Head memberHead = {};
    memberHead.guid = support.supportedMemberPartRef.elemGuid;
    const GSErrCode err = ACAPI_Element_GetHeader (&memberHead);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the supported member of the analytical support.");
    }
    return CreateAnalyticalElement (API_AnalyticalSupportID, "analytical support", memberHead.layer, [&] (API_Element& element) {
        return TAPIR_SetElementFromSupport (support, element);
    });
}

// Creates one link, on the layer of the Analytical Link tool. Only the layer is taken from the tool defaults.
GS::ObjectState CreateAnalyticalLink (const API_AnalyticalLinkType& link)
{
    API_Element defaults = {};
    defaults.header.type = API_ElemType (API_AnalyticalLinkID);
    const GSErrCode err = ACAPI_Element_GetDefaults (&defaults, nullptr);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the defaults of the analytical link.");
    }
    const GS::Optional<GS::ObjectState> missingLayer = GetMissingDefaultLayerError (defaults.header, nullptr, false);
    if (missingLayer.HasValue ()) {
        return missingLayer.Get ();
    }
    return CreateAnalyticalElement (API_AnalyticalLinkID, "analytical link", defaults.header.layer, [&] (API_Element& element) {
        return TAPIR_SetElementFromLink (link, element);
    });
}

// Whether the part reference is a point already, so no end of a shortest link: a shortest link follows an edge.
bool IsVertexPartRef (const API_AnalyticalMemberPartRef& partRef)
{
    return partRef.partRefType == API_AMPartRef_BegVertex || partRef.partRefType == API_AMPartRef_EndVertex || partRef.partRefType == API_AMPartRef_CustomVertex;
}

// What an element that is deleted and created again under its own guid has besides its header and its own fields: the
// Element ID, the classifications and the custom property values set on the element itself.
class ReplacedElementData {
public:
    explicit ReplacedElementData (const API_Guid& elemGuid)
    {
        hasId = GetElementId (elemGuid, elementId) == NoError;
        ACAPI_Element_GetClassificationItems (elemGuid, classificationItems);
        GS::Array<API_PropertyDefinition> definitions;
        GS::Array<API_Property> values;
        if (ACAPI_Element_GetPropertyDefinitions (elemGuid, API_PropertyDefinitionFilter_UserDefined, definitions) == NoError &&
            ACAPI_Element_GetPropertyValues (elemGuid, definitions, values) == NoError) {
            for (const API_Property& value : values) {
                if (!value.isDefault && value.status == API_Property_HasValue) {
                    properties.Push (value);
                }
            }
        }
    }

    // The classifications first: which properties an element has follows from them.
    bool WriteTo (const API_Guid& elemGuid) const
    {
        bool written = true;
        GS::Array<GS::Pair<API_Guid, API_Guid>> itemsNow;
        ACAPI_Element_GetClassificationItems (elemGuid, itemsNow);
        for (const GS::Pair<API_Guid, API_Guid>& item : itemsNow) {
            if (!classificationItems.Contains (item)) {
                ACAPI_Element_RemoveClassificationItem (elemGuid, item.second);
            }
        }
        for (const GS::Pair<API_Guid, API_Guid>& item : classificationItems) {
            if (!itemsNow.Contains (item)) {
                written = ACAPI_Element_AddClassificationItem (elemGuid, item.second) == NoError && written;
            }
        }
        if (!properties.IsEmpty ()) {
            written = ACAPI_Element_SetProperties (elemGuid, properties) == NoError && written;
        }
        GS::UniString idNow;
        if (hasId && (GetElementId (elemGuid, idNow) != NoError || idNow != elementId)) {
            written = ChangeElementId (elemGuid, elementId) == NoError && written;
        }
        return written;
    }

private:
    bool                                    hasId = false;
    GS::UniString                           elementId;
    GS::Array<GS::Pair<API_Guid, API_Guid>> classificationItems;
    GS::Array<API_Property>                 properties;
};

// Converts one shortest link and returns its result item. ACAPI_Analytical_ConvertAnalyticalLinkToNonShortest only
// returns the converted link: the element still had its Edge after it in Archicad 30, so the link is replaced by the
// converted one here. It also returns a vertex end as a CustomVertex; that end is a point already and is kept as it
// is, so it still follows its member. The result is the link read back from the element.
GS::ObjectState ConvertAnalyticalLinkElement (const API_Guid& analyticalModelGuid, const API_Guid& elemGuid)
{
    API_Element element;
    const GS::Optional<GS::ObjectState> elementError = GetElementOfType (elemGuid, API_AnalyticalLinkID, "analytical link", element);
    if (elementError.HasValue ()) {
        return *elementError;
    }
    API_AnalyticalLinkType link {};
    GSErrCode err = TAPIR_GetLinkFromElement (element, link);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the link of the element.");
    }

    API_AnalyticalLinkType converted {};
    err = TAPIR_ConvertAnalyticalLinkToNonShortest (analyticalModelGuid, elemGuid, converted);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to convert the link.");
    }
    const bool convertStart = !IsVertexPartRef (link.startElementPartRef);
    const bool convertEnd = !IsVertexPartRef (link.endElementPartRef);
    if (!convertStart && !convertEnd) {
        return CreateErrorResponse (APIERR_BADPARS, "The link is not a shortest link: both of its ends are at a vertex already. It was not changed.");
    }
    if (convertStart) {
        link.startElementPartRef = converted.startElementPartRef;
    }
    if (convertEnd) {
        link.endElementPartRef = converted.endElementPartRef;
    }

    // Archicad 30 keeps no other part reference that ACAPI_Element_Change writes into a link (it answers NoError and
    // the link still follows its edge), so the link is made again with the converted end: deleted, and created
    // with the header of the old one, its guid included.
    const API_Element oldElement = element;
    const ReplacedElementData oldData (elemGuid);
    API_Element newElement = {};
    err = TAPIR_SetElementFromLink (link, newElement);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to fill the analytical link element.");
    }
    newElement.header = oldElement.header;
    err = ACAPI_Element_Delete ({ elemGuid });
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to replace the link; it was not changed.");
    }
    err = ACAPI_Element_Create (&newElement, nullptr);
    if (err != NoError || newElement.header.guid != elemGuid) {
        const GSErrCode createErr = err != NoError ? err : APIERR_GENERAL;
        if (err == NoError) {
            ACAPI_Element_Delete ({ newElement.header.guid });
        }
        API_Element restored = oldElement;
        const bool putBack = ACAPI_Element_Create (&restored, nullptr) == NoError && restored.header.guid == elemGuid && oldData.WriteTo (elemGuid);
        return CreateErrorResponse (createErr, putBack
            ? "Archicad did not create the converted link; the link was put back as it was."
            : "Archicad did not create the converted link, and the old one could not be put back: undo the last step.");
    }
    if (!oldData.WriteTo (elemGuid)) {
        return CreateErrorResponse (APIERR_GENERAL, "The link was converted, but its Element ID, classifications or property values could not all be set again; undo the last step to get the old link back.");
    }

    API_Element changedElement;
    const GS::Optional<GS::ObjectState> changedError = GetElementOfType (elemGuid, API_AnalyticalLinkID, "analytical link", changedElement);
    if (changedError.HasValue ()) {
        return *changedError;
    }
    API_AnalyticalLinkType changedLink {};
    err = TAPIR_GetLinkFromElement (changedElement, changedLink);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to read the converted link back.");
    }
    if (!IsVertexPartRef (changedLink.startElementPartRef) || !IsVertexPartRef (changedLink.endElementPartRef)) {
        return CreateErrorResponse (APIERR_GENERAL, "Archicad did not keep the conversion: the link still follows an edge of its member.");
    }
    return GS::ObjectState ("link", CreateAnalyticalLinkObjectState (changedLink));
}

// Creates the items of CreateAnalyticalSupports or CreateAnalyticalLinks in one undo step; createItem (i) creates
// item i and returns its result item. When Archicad throws while it creates one, ACAPI_CallUndoableCommand returns
// APIERR_COMMANDFAILED and the step loses every item, so one item failed the whole command (#3842). Then each item
// without an element is created again in an undo step of its own: the one Archicad throws on gets an error item
// of its own, and the others are created. An item whose element is still there after the failed step is kept, not
// created twice, and an error item of the first step (which made nothing) is kept as it is.
template <typename CreateItem>
GSErrCode CreateAnalyticalItems (const char* undoString, const char* typeName, UIndex count, const CreateItem& createItem, GS::Array<GS::ObjectState>& results)
{
    GS::Array<GS::ObjectState> batch;
    const GSErrCode err = ACAPI_CallUndoableCommand (undoString, [&] () -> GSErrCode {
        for (UIndex i = 0; i < count; ++i) {
            batch.Push (createItem (i));
        }
        return NoError;
    });
    if (err != APIERR_COMMANDFAILED) {
        results = batch;
        return err;
    }

    for (UIndex i = 0; i < count; ++i) {
        if (i < batch.GetSize ()) {
            const API_Guid guid = GetGuidFromElementsArrayItem (batch[i]);
            API_Elem_Head head = {};
            head.guid = guid;
            if (guid == APINULLGuid || ACAPI_Element_GetHeader (&head) == NoError) {
                results.Push (batch[i]);
                continue;
            }
        }
        GS::ObjectState result;
        const GSErrCode itemErr = ACAPI_CallUndoableCommand (undoString, [&] () -> GSErrCode {
            result = createItem (i);
            return NoError;
        });
        if (itemErr != NoError) {
            result = CreateErrorResponse (itemErr, GS::UniString::Printf ("Archicad failed while it created the %s, and created none.", typeName));
        }
        results.Push (result);
    }
    return NoError;
}

// Loads are read from and written to their API_Element with the *FromElement and SetElementFrom*
// functions, and refer to a member part, so they start with Archicad 26 as supports and links do.
// The curve of an edge load and the contour of a surface load (their custom data) are kept in the
// element's memo.
GSErrCode TAPIR_GetAnalyticalPointLoadGeometry (const API_Guid& amGuid, const API_Guid& elemGuid, API_AnalyticalPointLoadGeometry& geometry)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_GetAnalyticalPointLoadGeometry (ACAPI_GetToken (), amGuid, elemGuid, geometry);
#else
    return ACAPI_AnalyticalModel_GetAnalyticalPointLoadGeometry (ACAPI_GetToken (), amGuid, elemGuid, geometry);
#endif
}

GSErrCode TAPIR_GetPointLoadFromElement (const API_Element& element, API_AnalyticalPointLoadType& pointLoad)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_GetPointLoadFromElement (ACAPI_GetToken (), element, pointLoad);
#else
    return ACAPI_AnalyticalModel_GetPointLoadFromElement (ACAPI_GetToken (), element, pointLoad);
#endif
}

GSErrCode TAPIR_SetElementFromPointLoad (const API_AnalyticalPointLoadType& pointLoad, API_Element& element)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_SetElementFromPointLoad (ACAPI_GetToken (), pointLoad, element);
#else
    return ACAPI_AnalyticalModel_SetElementFromPointLoad (ACAPI_GetToken (), pointLoad, element);
#endif
}

GSErrCode TAPIR_GetEdgeLoadGeometry (const API_Guid& amGuid, const API_Guid& elemGuid, API_EdgeLoadCustomData& geometry)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_GetEdgeLoadGeometry (ACAPI_GetToken (), amGuid, elemGuid, geometry);
#else
    return ACAPI_AnalyticalModel_GetEdgeLoadGeometry (ACAPI_GetToken (), amGuid, elemGuid, geometry);
#endif
}

GSErrCode TAPIR_GetEdgeLoadFromElement (const API_Element& element, API_AnalyticalEdgeLoadType& edgeLoad)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_GetEdgeLoadFromElement (ACAPI_GetToken (), element, edgeLoad);
#else
    return ACAPI_AnalyticalModel_GetEdgeLoadFromElement (ACAPI_GetToken (), element, edgeLoad);
#endif
}

GSErrCode TAPIR_SetElementFromEdgeLoad (const API_AnalyticalEdgeLoadType& edgeLoad, API_Element& element)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_SetElementFromEdgeLoad (ACAPI_GetToken (), edgeLoad, element);
#else
    return ACAPI_AnalyticalModel_SetElementFromEdgeLoad (ACAPI_GetToken (), edgeLoad, element);
#endif
}

GSErrCode TAPIR_SetEdgeLoadCustomDataFromMemo (const API_ElementMemo& memo, API_EdgeLoadCustomData& customData)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_SetEdgeLoadCustomDataFromMemo (ACAPI_GetToken (), memo, customData);
#else
    return ACAPI_AnalyticalModel_SetEdgeLoadCustomDataFromMemo (ACAPI_GetToken (), memo, customData);
#endif
}

GSErrCode TAPIR_SetMemoFromEdgeLoadCustomData (const API_EdgeLoadCustomData& customData, API_ElementMemo& memo)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_SetMemoFromEdgeLoadCustomData (ACAPI_GetToken (), customData, memo);
#else
    return ACAPI_AnalyticalModel_SetMemoFromEdgeLoadCustomData (ACAPI_GetToken (), customData, memo);
#endif
}

GSErrCode TAPIR_GetSurfaceLoadGeometry (const API_Guid& amGuid, const API_Guid& elemGuid, API_SurfaceLoadCustomData& geometry)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_GetSurfaceLoadGeometry (ACAPI_GetToken (), amGuid, elemGuid, geometry);
#else
    return ACAPI_AnalyticalModel_GetSurfaceLoadGeometry (ACAPI_GetToken (), amGuid, elemGuid, geometry);
#endif
}

GSErrCode TAPIR_GetSurfaceLoadFromElement (const API_Element& element, API_AnalyticalSurfaceLoadType& surfaceLoad)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_GetSurfaceLoadFromElement (ACAPI_GetToken (), element, surfaceLoad);
#else
    return ACAPI_AnalyticalModel_GetSurfaceLoadFromElement (ACAPI_GetToken (), element, surfaceLoad);
#endif
}

GSErrCode TAPIR_SetElementFromSurfaceLoad (const API_AnalyticalSurfaceLoadType& surfaceLoad, API_Element& element)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_SetElementFromSurfaceLoad (ACAPI_GetToken (), surfaceLoad, element);
#else
    return ACAPI_AnalyticalModel_SetElementFromSurfaceLoad (ACAPI_GetToken (), surfaceLoad, element);
#endif
}

GSErrCode TAPIR_SetSurfaceLoadCustomDataFromMemo (const API_ElementMemo& memo, API_SurfaceLoadCustomData& customData)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_SetSurfaceLoadCustomDataFromMemo (ACAPI_GetToken (), memo, customData);
#else
    return ACAPI_AnalyticalModel_SetSurfaceLoadCustomDataFromMemo (ACAPI_GetToken (), memo, customData);
#endif
}

GSErrCode TAPIR_SetMemoFromSurfaceLoadCustomData (const API_SurfaceLoadCustomData& customData, API_ElementMemo& memo)
{
#ifdef ServerMainVers_2700
    return ACAPI_Analytical_SetMemoFromSurfaceLoadCustomData (ACAPI_GetToken (), customData, memo);
#else
    return ACAPI_AnalyticalModel_SetMemoFromSurfaceLoadCustomData (ACAPI_GetToken (), customData, memo);
#endif
}

const EnumName<API_AnalyticalLoad_LoadForceType> AnalyticalLoadForceTypeNames[] = {
    { API_Force,  "Force" },
    { API_Moment, "Moment" }
};

const EnumName<API_AnalyticalLoad_LoadDistributionType> AnalyticalLoadDistributionTypeNames[] = {
    { API_Uniform,   "Uniform" },
    { API_Trapezoid, "Trapezoid" }
};

// Reads a required {guid} object field. Returns an error response when it is missing or invalid.
GS::Optional<GS::ObjectState> GetGuidIdField (const GS::ObjectState& os, const char* objectName, const char* fieldName, API_Guid& guid)
{
    const GS::ObjectState* idOS = nullptr;
    const GS::Optional<GS::ObjectState> error = GetObjectField (os, objectName, fieldName, idOS);
    if (error.HasValue ()) {
        return error;
    }
    guid = GetGuidFromObjectState (*idOS);
    if (guid == APINULLGuid) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("Invalid %s.%s.", objectName, fieldName));
    }
    return GS::NoValue;
}

// Reads a required number field. Returns an error response when it is missing.
GS::Optional<GS::ObjectState> GetNumberField (const GS::ObjectState& os, const char* objectName, const char* fieldName, double& value)
{
    if (!os.Get (fieldName, value)) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("%s has no %s.", objectName, fieldName));
    }
    return GS::NoValue;
}

// API_Vector3D is API_Coord3D from Archicad 27 and its own struct with the same fields before.
// Reads a required {x, y, z} field. Returns an error response when it is missing.
template <typename Vector>
GS::Optional<GS::ObjectState> GetVector3DField (const GS::ObjectState& os, const char* objectName, const char* fieldName, Vector& v)
{
    const GS::ObjectState* vectorOS = nullptr;
    const GS::Optional<GS::ObjectState> error = GetObjectField (os, objectName, fieldName, vectorOS);
    if (error.HasValue ()) {
        return error;
    }
    if (!vectorOS->Get ("x", v.x) || !vectorOS->Get ("y", v.y) || !vectorOS->Get ("z", v.z)) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("%s.%s needs x, y and z.", objectName, fieldName));
    }
    return GS::NoValue;
}

// Fills the node from its JSON form; the nodeId is 0 when left out.
GS::Optional<GS::ObjectState> GetLoadCurveNodeFromObjectState (const GS::ObjectState& curveOS, const char* fieldName, API_AnalyticalNode& node)
{
    const GS::ObjectState* nodeOS = nullptr;
    GS::Optional<GS::ObjectState> error = GetObjectField (curveOS, "A curve", fieldName, nodeOS);
    if (error.HasValue ()) {
        return error;
    }
    const GS::ObjectState* coordOS = nullptr;
    error = GetObjectField (*nodeOS, fieldName, "coord", coordOS);
    if (error.HasValue ()) {
        return error;
    }
    Int32 nodeId = 0;
    nodeOS->Get ("nodeId", nodeId);
    node.nodeId = static_cast<UInt32> (nodeId);
    node.coord = Get3DCoordinateFromObjectState (*coordOS);
    return GS::NoValue;
}

// Fills the curves of the custom data of an edge or a surface load from their JSON form, as
// GetAnalyticalLoads returns them; the type of a curve is Line when left out. Returns an error response
// on failure.
GS::Optional<GS::ObjectState> GetLoadCurvesFromObjectState (const GS::ObjectState& os, const char* fieldName, GS::Array<API_AnalyticalCurve>& curves)
{
    GS::Array<GS::ObjectState> curvesOS;
    if (!os.Get (fieldName, curvesOS) || curvesOS.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("customData.%s is required and must not be empty.", fieldName));
    }
    curves.Clear ();
    for (const GS::ObjectState& curveOS : curvesOS) {
        API_AnalyticalCurve curve {};
        curve.type = API_AnalyticalCurve_LineType;
        GS::UniString type;
        if (curveOS.Get ("type", type) && !EnumFromString (AnalyticalCurveTypeNames, type, curve.type)) {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("Unknown curve type '%T'.", type.ToPrintf ()));
        }
        GS::Optional<GS::ObjectState> error = GetLoadCurveNodeFromObjectState (curveOS, "begNode", curve.begNode);
        if (error.HasValue ()) {
            return error;
        }
        error = GetLoadCurveNodeFromObjectState (curveOS, "endNode", curve.endNode);
        if (error.HasValue ()) {
            return error;
        }
        GS::Array<GS::ObjectState> midCoords;
        curveOS.Get ("midCoords", midCoords);
        for (const GS::ObjectState& midCoord : midCoords) {
            curve.midCoords.Push (Get3DCoordinateFromObjectState (midCoord));
        }
        curves.Push (curve);
    }
    return GS::NoValue;
}

GS::ObjectState CreateAnalyticalPointLoadObjectState (const API_AnalyticalPointLoadType& pointLoad)
{
    const API_AnalyticalPointLoad_Settings& settings = pointLoad.analyticalPointLoadSettings;
    GS::ObjectState settingsOS;
    settingsOS.Add ("loadCaseId", CreateGuidObjectState (settings.loadCaseId));
    AddEnumName (settingsOS, "loadForceType", AnalyticalLoadForceTypeNames, settings.loadForceType);
    AddEnumName (settingsOS, "coordinateSystemType", AnalyticalCoordSysDirectionNames, settings.coordinateSystemType);
    settingsOS.Add ("xValue", settings.xValue);
    settingsOS.Add ("yValue", settings.yValue);
    settingsOS.Add ("zValue", settings.zValue);
    return GS::ObjectState (
        "loadSettings", settingsOS,
        "loadedMemberPartRef", CreateAnalyticalMemberPartRefObjectState (pointLoad.loadedMemberPartRef));
}

GS::ObjectState CreateAnalyticalEdgeLoadObjectState (const API_AnalyticalEdgeLoadType& edgeLoad)
{
    const API_AnalyticalEdgeLoad_Settings& settings = edgeLoad.analyticalEdgeLoadSettings;
    GS::ObjectState settingsOS;
    settingsOS.Add ("loadCaseId", CreateGuidObjectState (settings.loadCaseId));
    AddEnumName (settingsOS, "loadForceType", AnalyticalLoadForceTypeNames, settings.loadForceType);
    AddEnumName (settingsOS, "loadDistributionType", AnalyticalLoadDistributionTypeNames, settings.loadDistributionType);
    AddEnumName (settingsOS, "coordinateSystemType", AnalyticalCoordSysDirectionNames, settings.coordinateSystemType);
    settingsOS.Add ("startValue", CreateVector3DObjectState (settings.startValue));
    settingsOS.Add ("endValue", CreateVector3DObjectState (settings.endValue));
    return GS::ObjectState (
        "loadSettings", settingsOS,
        "loadedMemberPartRef", CreateAnalyticalMemberPartRefObjectState (edgeLoad.loadedMemberPartRef));
}

GS::ObjectState CreateAnalyticalSurfaceLoadObjectState (const API_AnalyticalSurfaceLoadType& surfaceLoad)
{
    const API_AnalyticalSurfaceLoad_Settings& settings = surfaceLoad.analyticalSurfaceLoadSettings;
    GS::ObjectState settingsOS;
    settingsOS.Add ("loadCaseId", CreateGuidObjectState (settings.loadCaseId));
    AddEnumName (settingsOS, "coordinateSystemType", AnalyticalCoordSysDirectionNames, settings.coordinateSystemType);
    settingsOS.Add ("xValue", settings.xValue);
    settingsOS.Add ("yValue", settings.yValue);
    settingsOS.Add ("zValue", settings.zValue);
    return GS::ObjectState (
        "loadSettings", settingsOS,
        "loadedMemberPartRef", CreateAnalyticalMemberPartRefObjectState (surfaceLoad.loadedMemberPartRef));
}

// Reads the loadSettings object and the loadedMemberPartRef of a load. Returns an error response on failure.
GS::Optional<GS::ObjectState> GetLoadSettingsAndPartRefFromObjectState (const GS::ObjectState& loadOS, const GS::ObjectState*& settingsOS, API_AnalyticalMemberPartRef& loadedMemberPartRef)
{
    GS::Optional<GS::ObjectState> error = GetObjectField (loadOS, "The load", "loadSettings", settingsOS);
    if (error.HasValue ()) {
        return error;
    }
    const GS::ObjectState* memberPartRefOS = nullptr;
    error = GetObjectField (loadOS, "The load", "loadedMemberPartRef", memberPartRefOS);
    if (error.HasValue ()) {
        return error;
    }
    return GetAnalyticalMemberPartRefFromObjectState (*memberPartRefOS, loadedMemberPartRef);
}

// Fills the point load from its JSON form, as GetAnalyticalLoads returns it. Every field of loadSettings
// is required. Returns an error response on failure.
GS::Optional<GS::ObjectState> GetAnalyticalPointLoadFromObjectState (const GS::ObjectState& loadOS, API_AnalyticalPointLoadType& pointLoad)
{
    const GS::ObjectState* settingsOS = nullptr;
    GS::Optional<GS::ObjectState> error = GetLoadSettingsAndPartRefFromObjectState (loadOS, settingsOS, pointLoad.loadedMemberPartRef);
    if (error.HasValue ()) {
        return error;
    }
    API_AnalyticalPointLoad_Settings& settings = pointLoad.analyticalPointLoadSettings;
    error = GetGuidIdField (*settingsOS, "loadSettings", "loadCaseId", settings.loadCaseId);
    if (error.HasValue ()) {
        return error;
    }
    error = GetEnumField (*settingsOS, "loadSettings", "loadForceType", AnalyticalLoadForceTypeNames, settings.loadForceType);
    if (error.HasValue ()) {
        return error;
    }
    error = GetEnumField (*settingsOS, "loadSettings", "coordinateSystemType", AnalyticalCoordSysDirectionNames, settings.coordinateSystemType);
    if (error.HasValue ()) {
        return error;
    }
    error = GetNumberField (*settingsOS, "loadSettings", "xValue", settings.xValue);
    if (error.HasValue ()) {
        return error;
    }
    error = GetNumberField (*settingsOS, "loadSettings", "yValue", settings.yValue);
    if (error.HasValue ()) {
        return error;
    }
    return GetNumberField (*settingsOS, "loadSettings", "zValue", settings.zValue);
}

// Fills the edge load from its JSON form, as GetAnalyticalLoads returns it. Every field of loadSettings
// is required. Returns an error response on failure.
GS::Optional<GS::ObjectState> GetAnalyticalEdgeLoadFromObjectState (const GS::ObjectState& loadOS, API_AnalyticalEdgeLoadType& edgeLoad)
{
    const GS::ObjectState* settingsOS = nullptr;
    GS::Optional<GS::ObjectState> error = GetLoadSettingsAndPartRefFromObjectState (loadOS, settingsOS, edgeLoad.loadedMemberPartRef);
    if (error.HasValue ()) {
        return error;
    }
    API_AnalyticalEdgeLoad_Settings& settings = edgeLoad.analyticalEdgeLoadSettings;
    error = GetGuidIdField (*settingsOS, "loadSettings", "loadCaseId", settings.loadCaseId);
    if (error.HasValue ()) {
        return error;
    }
    error = GetEnumField (*settingsOS, "loadSettings", "loadForceType", AnalyticalLoadForceTypeNames, settings.loadForceType);
    if (error.HasValue ()) {
        return error;
    }
    error = GetEnumField (*settingsOS, "loadSettings", "loadDistributionType", AnalyticalLoadDistributionTypeNames, settings.loadDistributionType);
    if (error.HasValue ()) {
        return error;
    }
    error = GetEnumField (*settingsOS, "loadSettings", "coordinateSystemType", AnalyticalCoordSysDirectionNames, settings.coordinateSystemType);
    if (error.HasValue ()) {
        return error;
    }
    error = GetVector3DField (*settingsOS, "loadSettings", "startValue", settings.startValue);
    if (error.HasValue ()) {
        return error;
    }
    return GetVector3DField (*settingsOS, "loadSettings", "endValue", settings.endValue);
}

// Fills the surface load from its JSON form, as GetAnalyticalLoads returns it. Every field of loadSettings
// is required. Returns an error response on failure.
GS::Optional<GS::ObjectState> GetAnalyticalSurfaceLoadFromObjectState (const GS::ObjectState& loadOS, API_AnalyticalSurfaceLoadType& surfaceLoad)
{
    const GS::ObjectState* settingsOS = nullptr;
    GS::Optional<GS::ObjectState> error = GetLoadSettingsAndPartRefFromObjectState (loadOS, settingsOS, surfaceLoad.loadedMemberPartRef);
    if (error.HasValue ()) {
        return error;
    }
    API_AnalyticalSurfaceLoad_Settings& settings = surfaceLoad.analyticalSurfaceLoadSettings;
    error = GetGuidIdField (*settingsOS, "loadSettings", "loadCaseId", settings.loadCaseId);
    if (error.HasValue ()) {
        return error;
    }
    error = GetEnumField (*settingsOS, "loadSettings", "coordinateSystemType", AnalyticalCoordSysDirectionNames, settings.coordinateSystemType);
    if (error.HasValue ()) {
        return error;
    }
    error = GetNumberField (*settingsOS, "loadSettings", "xValue", settings.xValue);
    if (error.HasValue ()) {
        return error;
    }
    error = GetNumberField (*settingsOS, "loadSettings", "yValue", settings.yValue);
    if (error.HasValue ()) {
        return error;
    }
    return GetNumberField (*settingsOS, "loadSettings", "zValue", settings.zValue);
}

// Reads the load of one element of GetAnalyticalLoads, with its custom data and its geometry, and returns
// its result item.
GS::ObjectState GetAnalyticalLoadOfElement (const API_Guid& amGuid, const API_Guid& elemGuid)
{
    API_Element element = {};
    element.header.guid = elemGuid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the element.");
    }

    // Loads are external elements, told apart by the class ID of their type.
    const API_Guid classID = element.header.type.classID;
    if (classID == API_AnalyticalPointLoadID) {
        API_AnalyticalPointLoadType pointLoad {};
        err = TAPIR_GetPointLoadFromElement (element, pointLoad);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to get the point load of the element.");
        }
        API_AnalyticalPointLoadGeometry geometry {};
        err = TAPIR_GetAnalyticalPointLoadGeometry (amGuid, elemGuid, geometry);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to get the geometry of the point load in the Structural Analytical Model.");
        }
        return GS::ObjectState (
            "pointLoad", CreateAnalyticalPointLoadObjectState (pointLoad),
            "layerIndex", GetAttributeIndex (element.header.layer),
            "geometry", GS::ObjectState ("coordinate", Create3DCoordinateObjectState (geometry.coordinate)));
    }

    if (classID != API_AnalyticalEdgeLoadID && classID != API_AnalyticalSurfaceLoadID) {
        return CreateErrorResponse (APIERR_BADID, "The element is not an analytical point, edge or surface load.");
    }

    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    err = ACAPI_Element_GetMemo (elemGuid, &memo, APIMemoMask_All);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the memo of the load.");
    }

    if (classID == API_AnalyticalEdgeLoadID) {
        API_AnalyticalEdgeLoadType edgeLoad {};
        err = TAPIR_GetEdgeLoadFromElement (element, edgeLoad);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to get the edge load of the element.");
        }
        // Only a load on a CustomEdge part has its curve in the memo; for any other part the memo holds
        // none and SetEdgeLoadCustomDataFromMemo fails, so the list stays empty (#3650).
        API_EdgeLoadCustomData customData;
        if (edgeLoad.loadedMemberPartRef.partRefType == API_AMPartRef_CustomEdge) {
            err = TAPIR_SetEdgeLoadCustomDataFromMemo (memo, customData);
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to get the custom data of the edge load.");
            }
        }
        API_EdgeLoadCustomData geometry;
        err = TAPIR_GetEdgeLoadGeometry (amGuid, elemGuid, geometry);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to get the geometry of the edge load in the Structural Analytical Model.");
        }
        GS::ObjectState customDataOS;
        AddAnalyticalCurves (customDataOS, "curve", customData.curve);
        GS::ObjectState geometryOS;
        AddAnalyticalCurves (geometryOS, "curve", geometry.curve);
        return GS::ObjectState (
            "edgeLoad", CreateAnalyticalEdgeLoadObjectState (edgeLoad),
            "layerIndex", GetAttributeIndex (element.header.layer),
            "customData", customDataOS,
            "geometry", geometryOS);
    }

    API_AnalyticalSurfaceLoadType surfaceLoad {};
    err = TAPIR_GetSurfaceLoadFromElement (element, surfaceLoad);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the surface load of the element.");
    }
    // Only a load on a CustomSurface part has its contour in the memo (see the edge load above).
    API_SurfaceLoadCustomData customData;
    if (surfaceLoad.loadedMemberPartRef.partRefType == API_AMPartRef_CustomSurface) {
        err = TAPIR_SetSurfaceLoadCustomDataFromMemo (memo, customData);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to get the custom data of the surface load.");
        }
    }
    API_SurfaceLoadCustomData geometry;
    err = TAPIR_GetSurfaceLoadGeometry (amGuid, elemGuid, geometry);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the geometry of the surface load in the Structural Analytical Model.");
    }
    GS::ObjectState customDataOS;
    AddAnalyticalCurves (customDataOS, "contour", customData.contour);
    GS::ObjectState geometryOS;
    AddAnalyticalCurves (geometryOS, "contour", geometry.contour);
    return GS::ObjectState (
        "surfaceLoad", CreateAnalyticalSurfaceLoadObjectState (surfaceLoad),
        "layerIndex", GetAttributeIndex (element.header.layer),
        "customData", customDataOS,
        "geometry", geometryOS);
}

// The members of the Structural Analytical Model. Archicad stops with an access violation when a function
// of the model is given an element that is not a member (the local coordinate system of GetLCSOfAnalyticalMembers,
// #2402, and a load on it in CreateAnalyticalLoads, #3523, in Archicad 29), so only members are passed on:
// the curve and surface members of the model of analyticalModelId, else of the current view, from Archicad 27,
// existing elements before (Archicad 26 has no current model). When the members cannot be read, Read returns
// an error response, and the command fails rather than guess.
class AnalyticalMemberSet {
public:
    GS::Optional<GS::ObjectState> Read (const GS::ObjectState& parameters)
    {
#ifdef ServerMainVers_2700
        API_Guid analyticalModelGuid = APINULLGuid;
        const GS::Optional<GS::ObjectState> modelError = GetAnalyticalModelGuidFromParameters (parameters, analyticalModelGuid);
        if (modelError.HasValue ()) {
            return modelError;
        }
        GS::Array<API_Guid> curveElements;
        GSErrCode err = TAPIR_GetCurveElements (analyticalModelGuid, curveElements);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to get the curve members of the Structural Analytical Model.");
        }
        GS::Array<API_Guid> surfaceElements;
        err = TAPIR_GetSurfaceElements (analyticalModelGuid, surfaceElements);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to get the surface members of the Structural Analytical Model.");
        }
        for (const API_Guid& guid : curveElements) {
            members.Add (guid);
        }
        for (const API_Guid& guid : surfaceElements) {
            members.Add (guid);
        }
#else
        UNUSED_PARAMETER (parameters);
#endif
        return GS::NoValue;
    }

    bool Contains (const API_Guid& guid) const
    {
#ifdef ServerMainVers_2700
        return members.Contains (guid);
#else
        API_Elem_Head elemHead = {};
        elemHead.guid = guid;
        return ACAPI_Element_GetHeader (&elemHead) == NoError;
#endif
    }

private:
#ifdef ServerMainVers_2700
    GS::HashSet<API_Guid> members;
#endif
};

// Creates one load element as the DevKit's StructuralAnalyticalModel_Test does: setElement fills the element
// from the load (the SetElementFrom* functions set the type and the external element data), then the header
// gets the type, the layer and the Existing renovation status. The element is not started from the tool
// defaults: ACAPI_Element_GetDefaults of the point, edge and surface load classes makes Archicad exit with
// an access violation (a null read in VBElemAMPlugin.dll under AnalyticalModelAPI_Impl.dll) in Archicad 29
// and 30, with or without a memo and also on an element filled first as the example fills it (#3650).
// The header gets the layerIndex of the item, else the layer of the loaded member. Archicad was seen putting a
// load on its member's layer whatever header.layer says (#3650), so the layer is read back after the load is
// created: when it is not the one asked for, the load is deleted again and an error item says so, instead of
// a load on another layer than the one asked for. Only a load on a custom part (CustomEdge, CustomSurface)
// gets a memo, a new one that setMemo fills with its custom data; any other load is created without a memo.
template <typename SetElement, typename SetMemo>
GS::ObjectState CreateAnalyticalLoadElement (const GS::ObjectState& itemOS, const API_Guid& memberGuid, const API_Guid& classID, const char* typeName, const SetElement& setElement, bool hasCustomData, const SetMemo& setMemo)
{
    API_Element element = {};
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });

    GSErrCode err = setElement (element);
    if (err != NoError) {
        return CreateErrorResponse (err, GS::UniString::Printf ("Failed to fill the %s element.", typeName));
    }
    element.header.type = API_ElemType (classID);
    element.header.renovationStatus = API_ExistingStatus;
    element.header.renovationFilterGuid = APINULLGuid;
    API_Elem_Head memberHead = {};
    memberHead.guid = memberGuid;
    err = ACAPI_Element_GetHeader (&memberHead);
    if (err != NoError) {
        return CreateErrorResponse (err, GS::UniString::Printf ("Failed to get the loaded member of the %s.", typeName));
    }
    const Int32 memberLayer = GetAttributeIndex (memberHead.layer);
    Int32 layerIndex = 0;
    if (itemOS.Get ("layerIndex", layerIndex) && layerIndex > 0) {
        element.header.layer = ACAPI_CreateAttributeIndex (layerIndex);
    } else {
        layerIndex = memberLayer;
        element.header.layer = memberHead.layer;
    }
    if (hasCustomData) {
        err = setMemo (memo);
        if (err != NoError) {
            return CreateErrorResponse (err, GS::UniString::Printf ("Failed to write the custom data of the %s.", typeName));
        }
    }
    err = ACAPI_Element_Create (&element, hasCustomData ? &memo : nullptr);
    if (err != NoError) {
        return CreateErrorResponse (err, GS::UniString::Printf ("Failed to create the %s.", typeName));
    }
    API_Elem_Head createdHead = {};
    createdHead.guid = element.header.guid;
    err = ACAPI_Element_GetHeader (&createdHead);
    if (err != NoError) {
        return CreateErrorResponse (err, GS::UniString::Printf ("Failed to read the layer of the new %s, ", typeName) + DeleteUnfinishedElement (element.header.guid) + ".");
    }
    const Int32 createdLayer = GetAttributeIndex (createdHead.layer);
    if (createdLayer != layerIndex) {
        return CreateErrorResponse (APIERR_REFUSEDPAR, GS::UniString::Printf (
            "Archicad put the new %s on layer %d, not on layerIndex %d (the layer of its loaded member is %d), ",
            typeName, static_cast<int> (createdLayer), static_cast<int> (layerIndex), static_cast<int> (memberLayer)) +
            DeleteUnfinishedElement (element.header.guid) +
            GS::UniString::Printf (". Leave layerIndex out or pass %d.", static_cast<int> (createdLayer)));
    }
    return CreateElementIdObjectState (element.header.guid);
}

GS::Optional<GS::ObjectState> CheckLoadedMember (const AnalyticalMemberSet& members, const API_AnalyticalMemberPartRef& loadedMemberPartRef)
{
    if (!members.Contains (loadedMemberPartRef.elemGuid)) {
        return CreateErrorResponse (APIERR_BADID, "The loaded element is not a member of the Structural Analytical Model.");
    }
    return GS::NoValue;
}

// Creates the element of one item of CreateAnalyticalLoads and returns its result item. A load on an element that
// is not in members is not created.
GS::ObjectState CreateAnalyticalLoad (const GS::ObjectState& itemOS, const AnalyticalMemberSet& members)
{
    const GS::ObjectState* pointLoadOS = itemOS.Get ("pointLoad");
    const GS::ObjectState* edgeLoadOS = itemOS.Get ("edgeLoad");
    const GS::ObjectState* surfaceLoadOS = itemOS.Get ("surfaceLoad");
    if ((pointLoadOS != nullptr ? 1 : 0) + (edgeLoadOS != nullptr ? 1 : 0) + (surfaceLoadOS != nullptr ? 1 : 0) != 1) {
        return CreateErrorResponse (APIERR_BADPARS, "Each load needs exactly one of pointLoad, edgeLoad and surfaceLoad.");
    }

    if (pointLoadOS != nullptr) {
        if (itemOS.Contains ("customData")) {
            return CreateErrorResponse (APIERR_BADPARS, "A point load has no customData.");
        }
        API_AnalyticalPointLoadType pointLoad {};
        GS::Optional<GS::ObjectState> error = GetAnalyticalPointLoadFromObjectState (*pointLoadOS, pointLoad);
        if (!error.HasValue ()) {
            error = CheckLoadedMember (members, pointLoad.loadedMemberPartRef);
        }
        if (error.HasValue ()) {
            return *error;
        }
        return CreateAnalyticalLoadElement (itemOS, pointLoad.loadedMemberPartRef.elemGuid, API_AnalyticalPointLoadID, "analytical point load",
            [&] (API_Element& element) { return TAPIR_SetElementFromPointLoad (pointLoad, element); },
            false, [] (API_ElementMemo&) -> GSErrCode { return NoError; });
    }

    // Tapir writes the custom data (the curve of an edge load, the contour of a surface load) only for
    // a load on a custom part (CustomEdge, CustomSurface); a load on any other part is created without a
    // memo (see CreateAnalyticalLoadElement, #3650) and follows the member's own edge or surface. So
    // customData is required for a custom part and refused for any other one, instead of being dropped (#3651).
    const GS::ObjectState* customDataOS = itemOS.Get ("customData");
    // An empty list (as GetAnalyticalLoads returns it for a load on another part) loses nothing.
    const auto checkCustomData = [&] (bool isCustomPart, const char* customPart, const char* loadName, const char* listName) -> GS::Optional<GS::ObjectState> {
        if (isCustomPart && customDataOS == nullptr) {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("A %s on a %s part needs customData.", loadName, customPart));
        }
        GS::Array<GS::ObjectState> curves;
        if (!isCustomPart && customDataOS != nullptr && (!customDataOS->Get (listName, curves) || !curves.IsEmpty ())) {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf (
                "customData is not stored for this %s: Tapir writes it only for a load on a %s part, and creates a load on any other part without it, as the DevKit's example does (#3650); such a load follows the member's own geometry. Leave customData out.",
                loadName, customPart));
        }
        return GS::NoValue;
    };
    GS::Optional<GS::ObjectState> error;

    if (edgeLoadOS != nullptr) {
        API_AnalyticalEdgeLoadType edgeLoad {};
        error = GetAnalyticalEdgeLoadFromObjectState (*edgeLoadOS, edgeLoad);
        if (!error.HasValue ()) {
            error = CheckLoadedMember (members, edgeLoad.loadedMemberPartRef);
        }
        const bool isCustomEdge = edgeLoad.loadedMemberPartRef.partRefType == API_AMPartRef_CustomEdge;
        if (!error.HasValue ()) {
            error = checkCustomData (isCustomEdge, "CustomEdge", "edge load", "curve");
        }
        if (error.HasValue ()) {
            return *error;
        }
        API_EdgeLoadCustomData customData;
        if (isCustomEdge) {
            error = GetLoadCurvesFromObjectState (*customDataOS, "curve", customData.curve);
            if (error.HasValue ()) {
                return *error;
            }
        }
        return CreateAnalyticalLoadElement (itemOS, edgeLoad.loadedMemberPartRef.elemGuid, API_AnalyticalEdgeLoadID, "analytical edge load",
            [&] (API_Element& element) { return TAPIR_SetElementFromEdgeLoad (edgeLoad, element); },
            isCustomEdge,
            [&] (API_ElementMemo& memo) { return TAPIR_SetMemoFromEdgeLoadCustomData (customData, memo); });
    }

    API_AnalyticalSurfaceLoadType surfaceLoad {};
    error = GetAnalyticalSurfaceLoadFromObjectState (*surfaceLoadOS, surfaceLoad);
    if (!error.HasValue ()) {
        error = CheckLoadedMember (members, surfaceLoad.loadedMemberPartRef);
    }
    const bool isCustomSurface = surfaceLoad.loadedMemberPartRef.partRefType == API_AMPartRef_CustomSurface;
    if (!error.HasValue ()) {
        error = checkCustomData (isCustomSurface, "CustomSurface", "surface load", "contour");
    }
    if (error.HasValue ()) {
        return *error;
    }
    API_SurfaceLoadCustomData customData;
    if (isCustomSurface) {
        error = GetLoadCurvesFromObjectState (*customDataOS, "contour", customData.contour);
        if (error.HasValue ()) {
            return *error;
        }
    }
    return CreateAnalyticalLoadElement (itemOS, surfaceLoad.loadedMemberPartRef.elemGuid, API_AnalyticalSurfaceLoadID, "analytical surface load",
        [&] (API_Element& element) { return TAPIR_SetElementFromSurfaceLoad (surfaceLoad, element); },
        isCustomSurface,
        [&] (API_ElementMemo& memo) { return TAPIR_SetMemoFromSurfaceLoadCustomData (customData, memo); });
}


GS::ObjectState CreateImportMappingTableObjectState (const API_ImportMappingTable& table)
{
    GS::ObjectState tableOS;
    const auto& items = tableOS.AddList<GS::ObjectState> ("items");
    for (const auto& kv : table) {
        const API_AnalyticalElemPartId& elemPartId = PairKey (kv);
        items (GS::ObjectState (
            "elemPartId", GS::ObjectState (
                "memberGuid", CreateGuidObjectState (elemPartId.memberGuid),
                "contourIndex", static_cast<Int32> (elemPartId.contourIndex),
                "edgeOrVertexIndex", static_cast<Int32> (elemPartId.edgeOrVertexIndex)),
            "memberPartRef", CreateAnalyticalMemberPartRefObjectState (PairValue (kv))));
    }
    return tableOS;
}

GS::ObjectState CreateImportIdMappingObjectState (const API_ImportIdMappingType& idMapping)
{
    return GS::ObjectState (
        "edges", CreateImportMappingTableObjectState (idMapping.edges),
        "vertices", CreateImportMappingTableObjectState (idMapping.vertices));
}
#endif

// The members are created from the given structs: the elemGuid of the input is not passed on, the
// function fills in the GUID of the new element. Archicad 25 returns the GUID in an output parameter,
// Archicad 26 and newer in the elemGuid of the member (of a segment for a segmented member).
// Archicad 25 gets no profile image and no id mapping, whose part references are not known here.
GSErrCode TAPIR_CreateElementFromCurveMember (API_AnalyticalCurveMember& curveMember, const GS::Optional<GS::UniString>& favoriteName, API_Guid& elemGuid)
{
#if defined (ServerMainVers_2700)
    const GSErrCode err = ACAPI_Analytical_CreateElementFromCurveMember (ACAPI_GetToken (), curveMember, favoriteName);
    elemGuid = curveMember.elemGuid;
    return err;
#elif defined (ServerMainVers_2600)
    const GSErrCode err = ACAPI_AnalyticalModel_CreateElementFromCurveMember (ACAPI_GetToken (), curveMember, favoriteName);
    elemGuid = curveMember.elemGuid;
    return err;
#else
    return ACAPI_AnalyticalModel_CreateElementFromCurveMember (curveMember, nullptr, favoriteName.HasValue () ? *favoriteName : GS::UniString (), &elemGuid);
#endif
}

GSErrCode TAPIR_CreateElementFromSurfaceMember (API_AnalyticalSurfaceMember& surfaceMember, const GS::Optional<GS::UniString>& favoriteName, API_ImportIdMappingType& idMapping, API_Guid& elemGuid)
{
#if defined (ServerMainVers_2700)
    const GSErrCode err = ACAPI_Analytical_CreateElementFromSurfaceMember (ACAPI_GetToken (), surfaceMember, favoriteName, &idMapping);
    elemGuid = surfaceMember.elemGuid;
    return err;
#elif defined (ServerMainVers_2600)
    const GSErrCode err = ACAPI_AnalyticalModel_CreateElementFromSurfaceMember (ACAPI_GetToken (), surfaceMember, favoriteName, &idMapping);
    elemGuid = surfaceMember.elemGuid;
    return err;
#else
    UNUSED_PARAMETER (idMapping);
    return ACAPI_AnalyticalModel_CreateElementFromSurfaceMember (surfaceMember, favoriteName.HasValue () ? *favoriteName : GS::UniString (), &elemGuid, nullptr);
#endif
}

#ifdef ServerMainVers_2600
API_Guid GetFirstElemGuid (const GS::Array<API_AnalyticalSurfaceMember>& surfaceMembers)
{
    for (const API_AnalyticalSurfaceMember& surfaceMember : surfaceMembers) {
        if (surfaceMember.elemGuid != APINULLGuid) {
            return surfaceMember.elemGuid;
        }
    }
    return APINULLGuid;
}
#endif

GSErrCode TAPIR_CreateElementFromSegmentedSurfaceMember (GS::Array<API_AnalyticalSurfaceMember>& surfaceMembers, const GS::Optional<GS::UniString>& favoriteName, API_ImportIdMappingType& idMapping, API_Guid& elemGuid)
{
#if defined (ServerMainVers_2700)
    const GSErrCode err = ACAPI_Analytical_CreateElementFromSegmentedSurfaceMember (ACAPI_GetToken (), surfaceMembers, favoriteName, &idMapping);
    elemGuid = GetFirstElemGuid (surfaceMembers);
    return err;
#elif defined (ServerMainVers_2600)
    const GSErrCode err = ACAPI_AnalyticalModel_CreateElementFromSegmentedSurfaceMember (ACAPI_GetToken (), surfaceMembers, favoriteName, &idMapping);
    elemGuid = GetFirstElemGuid (surfaceMembers);
    return err;
#else
    UNUSED_PARAMETER (idMapping);
    return ACAPI_AnalyticalModel_CreateElementFromSegmentedSurfaceMember (surfaceMembers, favoriteName.HasValue () ? *favoriteName : GS::UniString (), &elemGuid, nullptr);
#endif
}

// Reads the enumerator named in the field when it is given, and leaves the value unchanged otherwise.
// Returns an error response for an unknown name.
template <typename EnumType, size_t N>
GS::Optional<GS::ObjectState> GetEnumFromObjectState (const GS::ObjectState& os, const char* fieldName, const EnumName<EnumType> (&names)[N], EnumType& value)
{
    GS::UniString name;
    if (os.Get (fieldName, name) && !EnumFromString (names, name, value)) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("Unknown %s '%T'.", fieldName, name.ToPrintf ()));
    }
    return GS::NoValue;
}

template <typename EnumType, size_t N>
GS::Optional<GS::ObjectState> GetRequiredEnumFromObjectState (const GS::ObjectState& os, const char* fieldName, const EnumName<EnumType> (&names)[N], EnumType& value)
{
    if (!os.Contains (fieldName)) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("%s is required.", fieldName));
    }
    return GetEnumFromObjectState (os, fieldName, names, value);
}

void GetCoord3DFromObjectState (const GS::ObjectState& os, const char* fieldName, API_Coord3D& coord)
{
    const GS::ObjectState* coordOS = os.Get (fieldName);
    if (coordOS != nullptr) {
        coord = Get3DCoordinateFromObjectState (*coordOS);
    }
}

// API_Vector3D is API_Coord3D from Archicad 27 and its own struct with the same fields before.
template <typename Vector>
void GetVector3DFromObjectState (const GS::ObjectState& os, const char* fieldName, Vector& v)
{
    const GS::ObjectState* vectorOS = os.Get (fieldName);
    if (vectorOS != nullptr) {
        vectorOS->Get ("x", v.x);
        vectorOS->Get ("y", v.y);
        vectorOS->Get ("z", v.z);
    }
}

void GetAttributeIndexFromObjectState (const GS::ObjectState& os, const char* fieldName, API_AttributeIndex& index)
{
    Int32 value = 0;
    if (os.Get (fieldName, value)) {
        index = ACAPI_CreateAttributeIndex (value);
    }
}

void GetAnalyticalNodeFromObjectState (const GS::ObjectState& nodeOS, API_AnalyticalNode& node)
{
    Int32 nodeId = 0;
    nodeOS.Get ("nodeId", nodeId);
    node.nodeId = static_cast<UInt32> (nodeId);
    GetCoord3DFromObjectState (nodeOS, "coord", node.coord);
}

void GetAnalyticalNodesFromObjectState (const GS::ObjectState& os, const char* fieldName, GS::Array<API_AnalyticalNode>& nodes)
{
    GS::Array<GS::ObjectState> nodesOS;
    os.Get (fieldName, nodesOS);
    nodes.Clear ();
    for (const GS::ObjectState& nodeOS : nodesOS) {
        API_AnalyticalNode node {};
        GetAnalyticalNodeFromObjectState (nodeOS, node);
        nodes.Push (node);
    }
}

// Fills the curve from its JSON form; the type is Line when left out. Returns an error response on failure.
GS::Optional<GS::ObjectState> GetAnalyticalCurveFromObjectState (const GS::ObjectState& curveOS, API_AnalyticalCurve& curve)
{
    curve.type = API_AnalyticalCurve_LineType;
    const GS::Optional<GS::ObjectState> typeError = GetEnumFromObjectState (curveOS, "type", AnalyticalCurveTypeNames, curve.type);
    if (typeError.HasValue ()) {
        return typeError;
    }

    const GS::ObjectState* begNode = curveOS.Get ("begNode");
    const GS::ObjectState* endNode = curveOS.Get ("endNode");
    if (begNode == nullptr || endNode == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "A curve needs a begNode and an endNode.");
    }
    GetAnalyticalNodeFromObjectState (*begNode, curve.begNode);
    GetAnalyticalNodeFromObjectState (*endNode, curve.endNode);

    GS::Array<GS::ObjectState> midCoords;
    curveOS.Get ("midCoords", midCoords);
    curve.midCoords.Clear ();
    for (const GS::ObjectState& midCoord : midCoords) {
        curve.midCoords.Push (Get3DCoordinateFromObjectState (midCoord));
    }
    return GS::NoValue;
}

GS::Optional<GS::ObjectState> GetAnalyticalCurvesFromObjectState (const GS::ObjectState& os, const char* fieldName, GS::Array<API_AnalyticalCurve>& curves)
{
    GS::Array<GS::ObjectState> curvesOS;
    os.Get (fieldName, curvesOS);
    curves.Clear ();
    for (const GS::ObjectState& curveOS : curvesOS) {
        API_AnalyticalCurve curve {};
        const GS::Optional<GS::ObjectState> curveError = GetAnalyticalCurveFromObjectState (curveOS, curve);
        if (curveError.HasValue ()) {
            return curveError;
        }
        curves.Push (curve);
    }
    return GS::NoValue;
}

// Fills the cross section from its JSON form, as GetAnalyticalMemberDetails returns it. The profile image
// of Archicad 26 and newer stays empty. Returns an error response on failure.
GS::Optional<GS::ObjectState> GetAnalyticalCrossSectionFromObjectState (const GS::ObjectState& crossSectionOS, API_AnalyticalCrossSection& crossSection)
{
    GS::Optional<GS::ObjectState> enumError = GetEnumFromObjectState (crossSectionOS, "crossSectionType", AnalyticalCrossSectionTypeNames, crossSection.crossSectionType);
    if (enumError.HasValue ()) {
        return enumError;
    }
    crossSectionOS.Get ("width", crossSection.width);
    crossSectionOS.Get ("height", crossSection.height);
    crossSectionOS.Get ("veneerThickness", crossSection.veneerThickness);
    GetAttributeIndexFromObjectState (crossSectionOS, "profileAttrIndex", crossSection.profileAttrIndex);

    GS::Array<Int32> materialAttrIndices;
    crossSectionOS.Get ("materialAttrIndices", materialAttrIndices);
    crossSection.materialAttrIndices.Clear ();
    for (Int32 materialAttrIndex : materialAttrIndices) {
        crossSection.materialAttrIndices.Push (ACAPI_CreateAttributeIndex (materialAttrIndex));
    }

    GS::Array<GS::ObjectState> profileParameters;
    crossSectionOS.Get ("profileParameters", profileParameters);
    crossSection.profileParameters.Clear ();
    for (const GS::ObjectState& profileParameter : profileParameters) {
        const GS::ObjectState* parameterId = profileParameter.Get ("parameterId");
        double value = 0.0;
        if (parameterId == nullptr || !profileParameter.Get ("value", value)) {
            return CreateErrorResponse (APIERR_BADPARS, "Each profile parameter needs a parameterId and a value.");
        }
        crossSection.profileParameters.Put (GetGuidFromObjectState (*parameterId), value);
    }

#ifdef ServerMainVers_2600
    enumError = GetEnumFromObjectState (crossSectionOS, "alignment", AnalyticalAlignmentTypeNames, crossSection.alignment);
    if (enumError.HasValue ()) {
        return enumError;
    }
#endif
    return GS::NoValue;
}

// Fills the curve member from its JSON form, as GetAnalyticalMemberDetails returns it. analyticalMemberType
// and curve are required, the other fields keep their value when left out. Returns an error response on failure.
GS::Optional<GS::ObjectState> GetAnalyticalCurveMemberFromObjectState (const GS::ObjectState& curveMemberOS, API_AnalyticalCurveMember& curveMember)
{
    GS::Optional<GS::ObjectState> error = GetRequiredEnumFromObjectState (curveMemberOS, "analyticalMemberType", AnalyticalMemberTypeNames, curveMember.analyticalMemberType);
    if (error.HasValue ()) {
        return error;
    }

    const GS::ObjectState* crossSection = curveMemberOS.Get ("crossSection");
    if (crossSection != nullptr) {
        error = GetAnalyticalCrossSectionFromObjectState (*crossSection, curveMember.crossSection);
        if (error.HasValue ()) {
            return error;
        }
    }

    const GS::ObjectState* curve = curveMemberOS.Get ("curve");
    if (curve == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "curve is required.");
    }
    error = GetAnalyticalCurveFromObjectState (*curve, curveMember.curve);
    if (error.HasValue ()) {
        return error;
    }

    GetAnalyticalNodesFromObjectState (curveMemberOS, "internalNodes", curveMember.internalNodes);
    curveMemberOS.Get ("rotationAngle", curveMember.rotationAngle);
    curveMemberOS.Get ("ey", curveMember.ey);
    GetVector3DFromObjectState (curveMemberOS, "eyVector", curveMember.eyVector);
    curveMemberOS.Get ("ez", curveMember.ez);
    GetVector3DFromObjectState (curveMemberOS, "ezVector", curveMember.ezVector);
    GetAttributeIndexFromObjectState (curveMemberOS, "layerAttrIndex", curveMember.layerAttrIndex);
    error = GetEnumFromObjectState (curveMemberOS, "FEMType", Analytical1DFEMTypeNames, curveMember.FEMType);
    if (error.HasValue ()) {
        return error;
    }

#ifdef ServerMainVers_2600
    GS::Array<GS::ObjectState> varyingSegmentList;
    curveMemberOS.Get ("varyingSegmentList", varyingSegmentList);
    curveMember.varyingSegmentList.Clear ();
    for (const GS::ObjectState& segmentOS : varyingSegmentList) {
        API_AnalyticalVaryingSegment segment {};
        const GS::ObjectState* begProfile = segmentOS.Get ("begProfile");
        if (begProfile == nullptr) {
            return CreateErrorResponse (APIERR_BADPARS, "Each varying segment needs a begProfile.");
        }
        error = GetAnalyticalCrossSectionFromObjectState (*begProfile, segment.begProfile);
        if (error.HasValue ()) {
            return error;
        }
        const GS::ObjectState* endProfile = segmentOS.Get ("endProfile");
        if (endProfile != nullptr) {
            API_AnalyticalCrossSection endCrossSection {};
            error = GetAnalyticalCrossSectionFromObjectState (*endProfile, endCrossSection);
            if (error.HasValue ()) {
                return error;
            }
            segment.endProfile = endCrossSection;
        }
        segmentOS.Get ("span", segment.span);
        curveMember.varyingSegmentList.Push (segment);
    }
#endif

    curveMember.elemGuid = APINULLGuid;
    return GS::NoValue;
}

GS::Optional<GS::ObjectState> GetAnalyticalSurfaceFromObjectState (const GS::ObjectState& surfaceOS, API_AnalyticalSurface& surface)
{
    const GS::Optional<GS::ObjectState> typeError = GetEnumFromObjectState (surfaceOS, "surfaceType", AnalyticalSurfaceTypeNames, surface.surfaceType);
    if (typeError.HasValue ()) {
        return typeError;
    }
    const GS::ObjectState* planeSurface = surfaceOS.Get ("planeSurface");
    if (planeSurface != nullptr) {
        GetCoord3DFromObjectState (*planeSurface, "basePoint", surface.planeSurface.basePoint);
        GetVector3DFromObjectState (*planeSurface, "normalVector", surface.planeSurface.normalVector);
    }
    const GS::ObjectState* cylinderSurface = surfaceOS.Get ("cylinderSurface");
    if (cylinderSurface != nullptr) {
        GetCoord3DFromObjectState (*cylinderSurface, "basePoint", surface.cylinderSurface.basePoint);
        GetVector3DFromObjectState (*cylinderSurface, "axisDirection", surface.cylinderSurface.axisDirection);
        GetVector3DFromObjectState (*cylinderSurface, "referenceRay", surface.cylinderSurface.referenceRay);
    }
    return GS::NoValue;
}

// Fills the surface member from its JSON form, as GetAnalyticalMemberDetails returns it. analyticalMemberType
// and contour are required, the other fields keep their value when left out. Returns an error response on failure.
GS::Optional<GS::ObjectState> GetAnalyticalSurfaceMemberFromObjectState (const GS::ObjectState& surfaceMemberOS, API_AnalyticalSurfaceMember& surfaceMember)
{
    GS::Optional<GS::ObjectState> error = GetRequiredEnumFromObjectState (surfaceMemberOS, "analyticalMemberType", AnalyticalMemberTypeNames, surfaceMember.analyticalMemberType);
    if (error.HasValue ()) {
        return error;
    }

    const GS::ObjectState* surface = surfaceMemberOS.Get ("surface");
    if (surface != nullptr) {
        error = GetAnalyticalSurfaceFromObjectState (*surface, surfaceMember.surface);
        if (error.HasValue ()) {
            return error;
        }
    }

    error = GetAnalyticalCurvesFromObjectState (surfaceMemberOS, "contour", surfaceMember.contour);
    if (error.HasValue ()) {
        return error;
    }
    if (surfaceMember.contour.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "contour is required and must not be empty.");
    }

    GS::Array<GS::ObjectState> holeContours;
    surfaceMemberOS.Get ("holeContours", holeContours);
    surfaceMember.holeContours.Clear ();
    for (const GS::ObjectState& holeContourOS : holeContours) {
        GS::Array<API_AnalyticalCurve> holeContour;
        error = GetAnalyticalCurvesFromObjectState (holeContourOS, "contour", holeContour);
        if (error.HasValue ()) {
            return error;
        }
        surfaceMember.holeContours.Push (holeContour);
    }

    GetAnalyticalNodesFromObjectState (surfaceMemberOS, "internalNodes", surfaceMember.internalNodes);
    surfaceMemberOS.Get ("thickness", surfaceMember.thickness);
#ifdef ServerMainVers_2600
    GetVector3DFromObjectState (surfaceMemberOS, "lcsXVector", surfaceMember.lcsXVector);
#endif
    surfaceMemberOS.Get ("ez", surfaceMember.ez);
    GetVector3DFromObjectState (surfaceMemberOS, "ezVector", surfaceMember.ezVector);
    GetAttributeIndexFromObjectState (surfaceMemberOS, "materialAttrIndex", surfaceMember.materialAttrIndex);
    GetAttributeIndexFromObjectState (surfaceMemberOS, "layerAttrIndex", surfaceMember.layerAttrIndex);
    error = GetEnumFromObjectState (surfaceMemberOS, "FEMType", Analytical2DFEMTypeNames, surfaceMember.FEMType);
    if (error.HasValue ()) {
        return error;
    }
    const GS::ObjectState* groupId = surfaceMemberOS.Get ("groupId");
    if (groupId != nullptr) {
        surfaceMember.groupId = GetGuidFromObjectState (*groupId);
    }

    surfaceMember.elemGuid = APINULLGuid;
    return GS::NoValue;
}

// Creates the element of one item of CreateElementsFromAnalyticalMembers and returns its result item.
GS::ObjectState CreateElementFromAnalyticalMember (const GS::ObjectState& memberOS)
{
    GS::Optional<GS::UniString> favoriteName;
    GS::UniString favoriteNameValue;
    if (memberOS.Get ("favoriteName", favoriteNameValue)) {
        favoriteName = favoriteNameValue;
    }

    const GS::ObjectState* curveMemberOS = memberOS.Get ("curveMember");
    const GS::ObjectState* surfaceMemberOS = memberOS.Get ("surfaceMember");
    GS::Array<GS::ObjectState> segmentsOS;
    const bool segmented = memberOS.Get ("segmentedSurfaceMembers", segmentsOS);
    if ((curveMemberOS != nullptr ? 1 : 0) + (surfaceMemberOS != nullptr ? 1 : 0) + (segmented ? 1 : 0) != 1) {
        return CreateErrorResponse (APIERR_BADPARS, "Each member needs exactly one of curveMember, surfaceMember and segmentedSurfaceMembers.");
    }

    API_Guid elemGuid = APINULLGuid;
    API_ImportIdMappingType idMapping;
    GSErrCode err = NoError;
    bool hasIdMapping = false;

    if (curveMemberOS != nullptr) {
        API_AnalyticalCurveMember curveMember {};
        const GS::Optional<GS::ObjectState> memberError = GetAnalyticalCurveMemberFromObjectState (*curveMemberOS, curveMember);
        if (memberError.HasValue ()) {
            return *memberError;
        }
        err = TAPIR_CreateElementFromCurveMember (curveMember, favoriteName, elemGuid);
    } else if (surfaceMemberOS != nullptr) {
        API_AnalyticalSurfaceMember surfaceMember {};
        const GS::Optional<GS::ObjectState> memberError = GetAnalyticalSurfaceMemberFromObjectState (*surfaceMemberOS, surfaceMember);
        if (memberError.HasValue ()) {
            return *memberError;
        }
        err = TAPIR_CreateElementFromSurfaceMember (surfaceMember, favoriteName, idMapping, elemGuid);
        hasIdMapping = true;
    } else {
        if (segmentsOS.IsEmpty ()) {
            return CreateErrorResponse (APIERR_BADPARS, "segmentedSurfaceMembers must not be empty.");
        }
        GS::Array<API_AnalyticalSurfaceMember> surfaceMembers;
        for (const GS::ObjectState& segmentOS : segmentsOS) {
            API_AnalyticalSurfaceMember surfaceMember {};
            const GS::Optional<GS::ObjectState> memberError = GetAnalyticalSurfaceMemberFromObjectState (segmentOS, surfaceMember);
            if (memberError.HasValue ()) {
                return *memberError;
            }
            surfaceMembers.Push (surfaceMember);
        }
        err = TAPIR_CreateElementFromSegmentedSurfaceMember (surfaceMembers, favoriteName, idMapping, elemGuid);
        hasIdMapping = true;
    }

    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to create the element from the analytical member.");
    }
    if (elemGuid == APINULLGuid) {
        return CreateErrorResponse (APIERR_GENERAL, "The element was created, but Archicad did not return its identifier.");
    }

    GS::ObjectState result = CreateElementIdObjectState (elemGuid);
#ifdef ServerMainVers_2600
    if (hasIdMapping) {
        result.Add ("idMapping", CreateImportIdMappingObjectState (idMapping));
    }
#else
    UNUSED_VARIABLE (hasIdMapping);
#endif
    return result;
}

GS::HashSet<API_Guid> CreateGuidSet (const GS::Array<API_Guid>& guids)
{
    GS::HashSet<API_Guid> result;
    for (const API_Guid& guid : guids) {
        result.Add (guid);
    }
    return result;
}

}

GetCurrentAnalyticalModelCommand::GetCurrentAnalyticalModelCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetCurrentAnalyticalModelCommand::GetName () const
{
    return "GetCurrentAnalyticalModel";
}

GS::Optional<GS::UniString> GetCurrentAnalyticalModelCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "analyticalModelId": {
                "$ref": "#/GuidId",
                "description": "The identifier of the Structural Analytical Model of the current view."
            }
        },
        "additionalProperties": false,
        "required": [
            "analyticalModelId"
        ]
    })";
}

GS::ObjectState GetCurrentAnalyticalModelCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    API_Guid analyticalModelGuid = APINULLGuid;
    const GSErrCode err = ACAPI_Analytical_GetCurrentAnalyticalModel (ACAPI_GetToken (), analyticalModelGuid);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the Structural Analytical Model of the current view.");
    }

    return GS::ObjectState ("analyticalModelId", CreateGuidObjectState (analyticalModelGuid));
#else
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

UpdateAnalyticalModelCommand::UpdateAnalyticalModelCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String UpdateAnalyticalModelCommand::GetName () const
{
    return "UpdateAnalyticalModel";
}

GS::Optional<GS::UniString> UpdateAnalyticalModelCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "analyticalModelId": {
                "$ref": "#/GuidId",
                "description": "The identifier of the Structural Analytical Model to update. The model of the current view is updated when it is omitted."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> UpdateAnalyticalModelCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState UpdateAnalyticalModelCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    API_Guid analyticalModelGuid = APINULLGuid;
    const GS::ObjectState* analyticalModelId = parameters.Get ("analyticalModelId");
    if (analyticalModelId != nullptr) {
        analyticalModelGuid = GetGuidFromObjectState (*analyticalModelId);
        if (analyticalModelGuid == APINULLGuid) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "Invalid analyticalModelId.");
        }
    } else {
        const GSErrCode err = ACAPI_Analytical_GetCurrentAnalyticalModel (ACAPI_GetToken (), analyticalModelGuid);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Failed to get the Structural Analytical Model of the current view.");
        }
    }

    const GSErrCode err = ACAPI_CallUndoableCommand ("Update Analytical Model", [&] () -> GSErrCode {
        return ACAPI_Analytical_UpdateAnalyticalModel (ACAPI_GetToken (), analyticalModelGuid);
    });
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to update the Structural Analytical Model.");
    }

    return CreateSuccessfulExecutionResult ();
#else
    UNUSED_VARIABLE (parameters);
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

SetAnalyticalGenerationSettingsToNoRuleCommand::SetAnalyticalGenerationSettingsToNoRuleCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetAnalyticalGenerationSettingsToNoRuleCommand::GetName () const
{
    return "SetAnalyticalGenerationSettingsToNoRule";
}

GS::Optional<GS::UniString> SetAnalyticalGenerationSettingsToNoRuleCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState SetAnalyticalGenerationSettingsToNoRuleCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    const GSErrCode err = ACAPI_CallUndoableCommand ("Set Analytical Generation Settings To No Rule", [&] () -> GSErrCode {
        return ACAPI_Analytical_SetGenerationSettingsToNoRule (ACAPI_GetToken ());
    });
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to set the Structural Analytical Model generation settings to no rule.");
    }

    return CreateSuccessfulExecutionResult ();
#else
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

GetAnalyticalModelCheckTypeIdCommand::GetAnalyticalModelCheckTypeIdCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAnalyticalModelCheckTypeIdCommand::GetName () const
{
    return "GetAnalyticalModelCheckTypeId";
}

GS::Optional<GS::UniString> GetAnalyticalModelCheckTypeIdCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "modelCheckTypeId": {
                "$ref": "#/GuidId",
                "description": "The type identifier of the Structural Analytical Model check."
            }
        },
        "additionalProperties": false,
        "required": [
            "modelCheckTypeId"
        ]
    })";
}

GS::ObjectState GetAnalyticalModelCheckTypeIdCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    API_Guid typeId = APINULLGuid;
    const GSErrCode err = ACAPI_Analytical_GetModelCheckTypeId (ACAPI_GetToken (), typeId);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the Structural Analytical Model check type identifier.");
    }

    return GS::ObjectState ("modelCheckTypeId", CreateGuidObjectState (typeId));
#else
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 29 or newer.");
#endif
}

GetAnalyticalModelVariationCommand::GetAnalyticalModelVariationCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAnalyticalModelVariationCommand::GetName () const
{
    return "GetAnalyticalModelVariation";
}

GS::Optional<GS::UniString> GetAnalyticalModelVariationCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "analyticalModelId": {
                "$ref": "#/GuidId",
                "description": "The identifier of the Structural Analytical Model. The model of the current view is used when it is omitted; before Archicad 27 it is required."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetAnalyticalModelVariationCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "variation": {
                "$ref": "#/AnalyticalModelVariation"
            }
        },
        "additionalProperties": false,
        "required": [
            "variation"
        ]
    })";
}

GS::ObjectState GetAnalyticalModelVariationCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    API_Guid analyticalModelGuid = APINULLGuid;
    const GS::Optional<GS::ObjectState> modelError = GetAnalyticalModelGuidFromParameters (parameters, analyticalModelGuid);
    if (modelError.HasValue ()) {
        return *modelError;
    }

    API_AnalyticalModelVariation variation = {};
    const GSErrCode err = TAPIR_GetAnalyticalModelVariation (analyticalModelGuid, variation);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the variation of the Structural Analytical Model.");
    }

    return GS::ObjectState ("variation", CreateAnalyticalModelVariationObjectState (variation));
}

GetAnalyticalModelCommand::GetAnalyticalModelCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAnalyticalModelCommand::GetName () const
{
    return "GetAnalyticalModel";
}

GS::Optional<GS::UniString> GetAnalyticalModelCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "variation": {
                "$ref": "#/AnalyticalModelVariation"
            }
        },
        "additionalProperties": false,
        "required": [
            "variation"
        ]
    })";
}

GS::Optional<GS::UniString> GetAnalyticalModelCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "analyticalModelId": {
                "$ref": "#/GuidId",
                "description": "The identifier of the Structural Analytical Model of the variation."
            }
        },
        "additionalProperties": false,
        "required": [
            "analyticalModelId"
        ]
    })";
}

GS::ObjectState GetAnalyticalModelCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    const GS::ObjectState* variationOS = parameters.Get ("variation");
    if (variationOS == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "variation is missing.");
    }

    API_AnalyticalModelVariation variation = {};
    const GS::Optional<GS::ObjectState> variationError = GetAnalyticalModelVariationFromObjectState (*variationOS, variation);
    if (variationError.HasValue ()) {
        return *variationError;
    }

    API_Guid analyticalModelGuid = APINULLGuid;
    const GSErrCode err = TAPIR_GetAnalyticalModel (variation, analyticalModelGuid);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the Structural Analytical Model of the variation.");
    }

    return GS::ObjectState ("analyticalModelId", CreateGuidObjectState (analyticalModelGuid));
}

GetAnalyticalVisibilitySettingsCommand::GetAnalyticalVisibilitySettingsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAnalyticalVisibilitySettingsCommand::GetName () const
{
    return "GetAnalyticalVisibilitySettings";
}

GS::Optional<GS::UniString> GetAnalyticalVisibilitySettingsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "visibilitySettings": {
                "$ref": "#/AnalyticalVisibilitySettings",
                "description": "The Structural Analytical Model visibility settings, with every field."
            }
        },
        "additionalProperties": false,
        "required": [
            "visibilitySettings"
        ]
    })";
}

GS::ObjectState GetAnalyticalVisibilitySettingsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2600
    API_AM_VisibilitySettings settings {};
    const GSErrCode err = TAPIR_GetAnalyticalVisibilitySettings (settings);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the Structural Analytical Model visibility settings.");
    }

    return GS::ObjectState ("visibilitySettings", CreateAnalyticalVisibilitySettingsObjectState (settings));
#else
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 26 or newer.");
#endif
}

SetAnalyticalVisibilitySettingsCommand::SetAnalyticalVisibilitySettingsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetAnalyticalVisibilitySettingsCommand::GetName () const
{
    return "SetAnalyticalVisibilitySettings";
}

GS::Optional<GS::UniString> SetAnalyticalVisibilitySettingsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "visibilitySettings": {
                "$ref": "#/AnalyticalVisibilitySettings",
                "description": "The fields to change. The fields left out keep their current value."
            }
        },
        "additionalProperties": false,
        "required": [
            "visibilitySettings"
        ]
    })";
}

GS::Optional<GS::UniString> SetAnalyticalVisibilitySettingsCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState SetAnalyticalVisibilitySettingsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2600
    const GS::ObjectState* settingsOS = parameters.Get ("visibilitySettings");
    if (settingsOS == nullptr) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "visibilitySettings is missing.");
    }

    API_AM_VisibilitySettings settings {};
    GSErrCode err = TAPIR_GetAnalyticalVisibilitySettings (settings);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the Structural Analytical Model visibility settings.");
    }

    GS::UniString visibilityMode;
    if (settingsOS->Get ("visibilityMode", visibilityMode) && !EnumFromString (AnalyticalVisibilityModeNames, visibilityMode, settings.visibilityMode)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString::Printf ("Unknown visibilityMode '%T'.", visibilityMode.ToPrintf ()));
    }
    for (const VisibilityFlag& flag : AnalyticalVisibilityFlags) {
        settingsOS->Get (flag.name, settings.*(flag.field));
    }
    GS::UniString loadVisibilityMode;
    if (settingsOS->Get ("loadVisibilityMode", loadVisibilityMode) && loadVisibilityMode == "Unknown") {
        return CreateFailedExecutionResult (APIERR_BADPARS, "loadVisibilityMode Unknown cannot be set: give FilterByActive, HideAll or ShowAll.");
    }
    if (settingsOS->Get ("loadVisibilityMode", loadVisibilityMode) && !EnumFromString (AnalyticalLoadVisibilityModeNames, loadVisibilityMode, settings.loadVisibilityMode)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString::Printf ("Unknown loadVisibilityMode '%T'.", loadVisibilityMode.ToPrintf ()));
    }

    err = ACAPI_CallUndoableCommand ("Set Analytical Visibility Settings", [&] () -> GSErrCode {
        return TAPIR_SetAnalyticalVisibilitySettings (settings);
    });
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to set the Structural Analytical Model visibility settings.");
    }

    // Read back, so a given field Archicad did not keep is reported instead of a success.
    API_AM_VisibilitySettings kept {};
    err = TAPIR_GetAnalyticalVisibilitySettings (kept);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to read the Structural Analytical Model visibility settings back after the change.");
    }
    GS::UniString notKept;
    if (settingsOS->Contains ("visibilityMode") && kept.visibilityMode != settings.visibilityMode) {
        const char* keptName = EnumToString (AnalyticalVisibilityModeNames, kept.visibilityMode);
        notKept += GS::UniString (" visibilityMode is ") + (keptName != nullptr ? keptName : "unknown") + ".";
    }
    for (const VisibilityFlag& flag : AnalyticalVisibilityFlags) {
        if (settingsOS->Contains (flag.name) && kept.*(flag.field) != settings.*(flag.field)) {
            notKept += GS::UniString (" ") + flag.name + (kept.*(flag.field) ? " is true." : " is false.");
        }
    }
    // A given load mode that reads back as anything else, also a value the API has no name for (#3843),
    // was not kept. The raw value is named so what Archicad holds can be told apart.
    if (settingsOS->Contains ("loadVisibilityMode") && kept.loadVisibilityMode != settings.loadVisibilityMode) {
        const char* keptName = EnumToString (AnalyticalLoadVisibilityModeNames, kept.loadVisibilityMode);
        if (keptName != nullptr) {
            notKept += GS::UniString (" loadVisibilityMode is ") + keptName + ".";
        } else {
            notKept += GS::UniString::Printf (" loadVisibilityMode is Unknown (value %d, which the Archicad API has no name for).", static_cast<int> (kept.loadVisibilityMode));
        }
    }
    if (!notKept.IsEmpty ()) {
        return CreateFailedExecutionResult (APIERR_GENERAL, "Archicad did not keep every given visibility setting:" + notKept);
    }

    return CreateSuccessfulExecutionResult ();
#else
    UNUSED_VARIABLE (parameters);
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "This command requires Archicad 26 or newer.");
#endif
}

GetAnalyticalMemberTypesOfElementsCommand::GetAnalyticalMemberTypesOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAnalyticalMemberTypesOfElementsCommand::GetName () const
{
    return "GetAnalyticalMemberTypesOfElements";
}

GS::Optional<GS::UniString> GetAnalyticalMemberTypesOfElementsCommand::GetInputParametersSchema () const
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

GS::Optional<GS::UniString> GetAnalyticalMemberTypesOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "memberTypesOfElements": {
                "type": "array",
                "description": "The analytical member type of each element, in the order of the input, as the Complementary Project (the structural analysis project exchanged with Archicad) gives it: Unknown for every element when the project has none. An element that does not exist, or whose type cannot be got, is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AnalyticalMemberTypeResult"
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
            "memberTypesOfElements"
        ]
    })";
}

GS::ObjectState GetAnalyticalMemberTypesOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& memberTypesOfElements = response.AddList<GS::ObjectState> ("memberTypesOfElements");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            memberTypesOfElements (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        // The API answers Unknown, not an error, for a guid that is no element, so check it first.
        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        if (ACAPI_Element_GetHeader (&elemHead) != NoError) {
            memberTypesOfElements (CreateErrorResponse (APIERR_BADID, "The element does not exist."));
            continue;
        }

        API_AnalyticalMemberType memberType = {};
        const GSErrCode err = TAPIR_GetComplementaryProjectMemberType (elemHead.guid, memberType);
        if (err != NoError) {
            memberTypesOfElements (CreateErrorResponse (err, "Failed to get the analytical member type of the element."));
            continue;
        }

        const char* memberTypeName = EnumToString (AnalyticalMemberTypeNames, memberType);
        memberTypesOfElements (GS::ObjectState ("memberType", GS::UniString (memberTypeName != nullptr ? memberTypeName : "Unknown")));
    }

    return response;
}

namespace {

// The load enums are plain C enums with the same enumerators in Archicad 25 to 30; the JSON uses the
// enumerator names without their API_AnalyticalLoad*_ prefix.
const EnumName<API_AnalyticalLoadGroupType> AnalyticalLoadGroupTypeNames[] = {
    { API_AnalyticalLoadGroup_PermanentLoad,  "PermanentLoad" },
    { API_AnalyticalLoadGroup_VariableLoad,   "VariableLoad" },
    { API_AnalyticalLoadGroup_AccidentalLoad, "AccidentalLoad" },
    { API_AnalyticalLoadGroup_SeismicLoad,    "SeismicLoad" },
    { API_AnalyticalLoadGroup_MovingLoad,     "MovingLoad" },
    { API_AnalyticalLoadGroup_TensioningLoad, "TensioningLoad" },
    { API_AnalyticalLoadGroup_FireLoad,       "FireLoad" }
};

const EnumName<API_AnalyticalLoadGroupRelation> AnalyticalLoadGroupRelationNames[] = {
    { API_AnalyticalLoadGroup_ExclusiveRelation, "ExclusiveRelation" },
    { API_AnalyticalLoadGroup_StandardRelation,  "StandardRelation" },
    { API_AnalyticalLoadGroup_TogetherRelation,  "TogetherRelation" }
};

const EnumName<API_AnalyticalLoadCaseActionType> AnalyticalLoadCaseActionTypeNames[] = {
    { API_AnalyticalLoadCase_PermanentAction,  "PermanentAction" },
    { API_AnalyticalLoadCase_VariableAction,   "VariableAction" },
    { API_AnalyticalLoadCase_AccidentalAction, "AccidentalAction" }
};

const EnumName<API_AnalyticalLoadCaseLoadType> AnalyticalLoadCaseLoadTypeNames[] = {
    { API_AnalyticalLoadCase_SelfWeightLoad,  "SelfWeightLoad" },
    { API_AnalyticalLoadCase_PrestressLoad,   "PrestressLoad" },
    { API_AnalyticalLoadCase_DynamicLoad,     "DynamicLoad" },
    { API_AnalyticalLoadCase_StaticLoad,      "StaticLoad" },
    { API_AnalyticalLoadCase_TemperatureLoad, "TemperatureLoad" },
    { API_AnalyticalLoadCase_WindLoad,        "WindLoad" },
    { API_AnalyticalLoadCase_SnowLoad,        "SnowLoad" },
    { API_AnalyticalLoadCase_MaintenanceLoad, "MaintenanceLoad" },
    { API_AnalyticalLoadCase_FireLoad,        "FireLoad" },
    { API_AnalyticalLoadCase_MovingLoad,      "MovingLoad" },
    { API_AnalyticalLoadCase_SeismicLoad,     "SeismicLoad" },
    { API_AnalyticalLoadCase_StandardLoad,    "StandardLoad" },
    { API_AnalyticalLoadCase_OthersLoad,      "OthersLoad" }
};

const EnumName<API_AnalyticalLoadCaseDuration> AnalyticalLoadCaseDurationNames[] = {
    { API_AnalyticalLoadCase_LongDuration,          "LongDuration" },
    { API_AnalyticalLoadCase_MediumDuration,        "MediumDuration" },
    { API_AnalyticalLoadCase_ShortDuration,         "ShortDuration" },
    { API_AnalyticalLoadCase_InstantaneousDuration, "InstantaneousDuration" }
};

const EnumName<API_AnalyticalLoadCombinationCategory> AnalyticalLoadCombinationCategoryNames[] = {
    { API_AnalyticalLoadCombination_ULS,        "ULS" },
    { API_AnalyticalLoadCombination_SLS,        "SLS" },
    { API_AnalyticalLoadCombination_ALS,        "ALS" },
    { API_AnalyticalLoadCombination_ANS,        "ANS" },
    { API_AnalyticalLoadCombination_NotDefined, "NotDefined" }
};

const EnumName<API_AnalyticalLoadCombinationNationalStandard> AnalyticalLoadCombinationNationalStandardNames[] = {
    { API_AnalyticalLoadNationalStandard_ENULSSTRGEOSetB,       "ENULSSTRGEOSetB" },
    { API_AnalyticalLoadNationalStandard_ENULSSTRGEOSetC,       "ENULSSTRGEOSetC" },
    { API_AnalyticalLoadNationalStandard_ENAccidental1,         "ENAccidental1" },
    { API_AnalyticalLoadNationalStandard_ENAccidental2,         "ENAccidental2" },
    { API_AnalyticalLoadNationalStandard_ENSeismic,             "ENSeismic" },
    { API_AnalyticalLoadNationalStandard_ENSLSCharacteristic,   "ENSLSCharacteristic" },
    { API_AnalyticalLoadNationalStandard_ENSLSFrequent,         "ENSLSFrequent" },
    { API_AnalyticalLoadNationalStandard_ENSLSQuasipermanent,   "ENSLSQuasipermanent" },
    { API_AnalyticalLoadNationalStandard_IBCLRFDultimate,       "IBCLRFDultimate" },
    { API_AnalyticalLoadNationalStandard_IBCASDultimate,        "IBCASDultimate" },
    { API_AnalyticalLoadNationalStandard_IBCASDserviceability,  "IBCASDserviceability" },
    { API_AnalyticalLoadNationalStandard_IBCASDseismic,         "IBCASDseismic" },
    { API_AnalyticalLoadNationalStandard_IBCLRFDseismic,        "IBCLRFDseismic" }
};

#ifdef ServerMainVers_2700
const EnumName<API_LoadCombinationType> AnalyticalLoadCombinationTypeNames[] = {
    { API_LoadCombinationType::API_LoadCombinationType_Envelope,  "Envelope" },
    { API_LoadCombinationType::API_LoadCombinationType_Linear,    "Linear" },
    { API_LoadCombinationType::API_LoadCombinationType_Nonlinear, "Nonlinear" }
};
#endif

GSErrCode TAPIR_GetAnalyticalLoadGroups (GS::Array<API_Guid>& loadGroups)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_GetAnalyticalLoadGroups (ACAPI_GetToken (), loadGroups);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_GetAnalyticalLoadGroups (ACAPI_GetToken (), loadGroups);
#else
    return ACAPI_AnalyticalModel_GetAnalyticalLoadGroups (&loadGroups);
#endif
}

GSErrCode TAPIR_GetAnalyticalLoadGroup (const API_Guid& loadGroupGuid, API_AnalyticalLoadGroup& loadGroup)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_GetAnalyticalLoadGroup (ACAPI_GetToken (), loadGroupGuid, loadGroup);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_GetAnalyticalLoadGroup (ACAPI_GetToken (), loadGroupGuid, loadGroup);
#else
    return ACAPI_AnalyticalModel_GetAnalyticalLoadGroup (loadGroupGuid, &loadGroup);
#endif
}

GSErrCode TAPIR_CreateAnalyticalLoadGroup (API_AnalyticalLoadGroup& loadGroup)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_CreateAnalyticalLoadGroup (ACAPI_GetToken (), loadGroup);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_CreateAnalyticalLoadGroup (ACAPI_GetToken (), loadGroup);
#else
    return ACAPI_AnalyticalModel_CreateAnalyticalLoadGroup (loadGroup);
#endif
}

GSErrCode TAPIR_DeleteAnalyticalLoadGroup (const API_Guid& loadGroupGuid)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_DeleteAnalyticalLoadGroup (ACAPI_GetToken (), loadGroupGuid);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_DeleteAnalyticalLoadGroup (ACAPI_GetToken (), loadGroupGuid);
#else
    return ACAPI_AnalyticalModel_DeleteAnalyticalLoadGroup (loadGroupGuid);
#endif
}

GSErrCode TAPIR_GetAllAnalyticalLoadCases (GS::Array<API_Guid>& loadCases)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_GetAllAnalyticalLoadCases (ACAPI_GetToken (), loadCases);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_GetAllAnalyticalLoadCases (ACAPI_GetToken (), loadCases);
#else
    return ACAPI_AnalyticalModel_GetAllAnalyticalLoadCases (&loadCases);
#endif
}

GSErrCode TAPIR_GetAnalyticalLoadCases (const API_Guid& loadGroupGuid, GS::Array<API_Guid>& loadCases)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_GetAnalyticalLoadCases (ACAPI_GetToken (), loadGroupGuid, loadCases);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_GetAnalyticalLoadCases (ACAPI_GetToken (), loadGroupGuid, loadCases);
#else
    return ACAPI_AnalyticalModel_GetAnalyticalLoadCases (loadGroupGuid, &loadCases);
#endif
}

GSErrCode TAPIR_GetAnalyticalLoadCase (const API_Guid& loadCaseGuid, API_AnalyticalLoadCase& loadCase)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_GetAnalyticalLoadCase (ACAPI_GetToken (), loadCaseGuid, loadCase);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_GetAnalyticalLoadCase (ACAPI_GetToken (), loadCaseGuid, loadCase);
#else
    return ACAPI_AnalyticalModel_GetAnalyticalLoadCase (loadCaseGuid, &loadCase);
#endif
}

GSErrCode TAPIR_CreateAnalyticalLoadCase (API_AnalyticalLoadCase& loadCase)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_CreateAnalyticalLoadCase (ACAPI_GetToken (), loadCase);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_CreateAnalyticalLoadCase (ACAPI_GetToken (), loadCase);
#else
    return ACAPI_AnalyticalModel_CreateAnalyticalLoadCase (loadCase);
#endif
}

GSErrCode TAPIR_DeleteAnalyticalLoadCase (const API_Guid& loadCaseGuid)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_DeleteAnalyticalLoadCase (ACAPI_GetToken (), loadCaseGuid);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_DeleteAnalyticalLoadCase (ACAPI_GetToken (), loadCaseGuid);
#else
    return ACAPI_AnalyticalModel_DeleteAnalyticalLoadCase (loadCaseGuid);
#endif
}

GSErrCode TAPIR_GetAnalyticalLoadCombinations (GS::Array<API_Guid>& loadCombinations)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_GetAnalyticalLoadCombinations (ACAPI_GetToken (), loadCombinations);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_GetAnalyticalLoadCombinations (ACAPI_GetToken (), loadCombinations);
#else
    return ACAPI_AnalyticalModel_GetAnalyticalLoadCombinations (&loadCombinations);
#endif
}

GSErrCode TAPIR_GetAnalyticalLoadCombination (const API_Guid& loadCombinationGuid, API_AnalyticalLoadCombination& loadCombination)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_GetAnalyticalLoadCombination (ACAPI_GetToken (), loadCombinationGuid, loadCombination);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_GetAnalyticalLoadCombination (ACAPI_GetToken (), loadCombinationGuid, loadCombination);
#else
    return ACAPI_AnalyticalModel_GetAnalyticalLoadCombination (loadCombinationGuid, &loadCombination);
#endif
}

GSErrCode TAPIR_CreateAnalyticalLoadCombination (API_AnalyticalLoadCombination& loadCombination)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_CreateAnalyticalLoadCombination (ACAPI_GetToken (), loadCombination);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_CreateAnalyticalLoadCombination (ACAPI_GetToken (), loadCombination);
#else
    return ACAPI_AnalyticalModel_CreateAnalyticalLoadCombination (loadCombination);
#endif
}

GSErrCode TAPIR_DeleteAnalyticalLoadCombination (const API_Guid& loadCombinationGuid)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_DeleteAnalyticalLoadCombination (ACAPI_GetToken (), loadCombinationGuid);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_DeleteAnalyticalLoadCombination (ACAPI_GetToken (), loadCombinationGuid);
#else
    return ACAPI_AnalyticalModel_DeleteAnalyticalLoadCombination (loadCombinationGuid);
#endif
}

GSErrCode TAPIR_AddLoadCaseToLoadCombination (const API_AnalyticalLoadFactor& loadFactor, const API_Guid& loadCombinationGuid)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Analytical_AddLoadCaseToLoadCombination (ACAPI_GetToken (), loadFactor, loadCombinationGuid);
#elif defined (ServerMainVers_2600)
    return ACAPI_AnalyticalModel_AddLoadCaseToLoadCombination (ACAPI_GetToken (), loadFactor, loadCombinationGuid);
#else
    return ACAPI_AnalyticalModel_AddLoadCaseToLoadCombination (loadFactor, loadCombinationGuid);
#endif
}

template <typename EnumType, size_t N>
void AddEnumField (GS::ObjectState& os, const char* key, const EnumName<EnumType> (&names)[N], EnumType value)
{
    const char* name = EnumToString (names, value);
    if (name != nullptr) {
        os.Add (key, GS::UniString (name));
    }
}

// Reads a required enum field. Returns an error response when it is missing or unknown.
template <typename EnumType, size_t N>
GS::Optional<GS::ObjectState> GetRequiredEnumField (const GS::ObjectState& os, const char* key, const EnumName<EnumType> (&names)[N], EnumType& value)
{
    GS::UniString name;
    if (!os.Get (key, name)) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("%s is missing.", key));
    }
    if (!EnumFromString (names, name, value)) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("Unknown %s '%T'.", key, name.ToPrintf ()));
    }
    return GS::NoValue;
}

// Reads a guid object field. Returns an error response when it is missing or invalid.
GS::Optional<GS::ObjectState> GetRequiredGuidField (const GS::ObjectState& os, const char* key, API_Guid& guid)
{
    const GS::ObjectState* guidOS = os.Get (key);
    if (guidOS == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("%s is missing.", key));
    }
    guid = GetGuidFromObjectState (*guidOS);
    if (guid == APINULLGuid) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("Invalid %s.", key));
    }
    return GS::NoValue;
}

// Reads the guids of the given id key from a list of objects like [{"loadGroupId": {"guid": ...}}].
// An item without a valid id gets APINULLGuid.
GS::Array<API_Guid> GetGuidsFromIdList (const GS::ObjectState& parameters, const char* listKey, const char* idKey)
{
    GS::Array<GS::ObjectState> items;
    parameters.Get (listKey, items);

    GS::Array<API_Guid> guids;
    for (const GS::ObjectState& item : items) {
        const GS::ObjectState* idOS = item.Get (idKey);
        guids.Push (idOS != nullptr ? GetGuidFromObjectState (*idOS) : APINULLGuid);
    }
    return guids;
}

GS::ObjectState CreateAnalyticalLoadGroupObjectState (const API_AnalyticalLoadGroup& loadGroup)
{
    GS::ObjectState loadGroupOS;
    loadGroupOS.Add ("loadGroupId", CreateGuidObjectState (loadGroup.guid));
    loadGroupOS.Add ("name", loadGroup.name);
    AddEnumField (loadGroupOS, "groupType", AnalyticalLoadGroupTypeNames, loadGroup.groupType);
    AddEnumField (loadGroupOS, "relation", AnalyticalLoadGroupRelationNames, loadGroup.relation);
    loadGroupOS.Add ("loadType", loadGroup.loadType);
    return loadGroupOS;
}

GS::Optional<GS::ObjectState> GetAnalyticalLoadGroupFromObjectState (const GS::ObjectState& loadGroupOS, API_AnalyticalLoadGroup& loadGroup)
{
    if (!loadGroupOS.Get ("name", loadGroup.name)) {
        return CreateErrorResponse (APIERR_BADPARS, "name is missing.");
    }
    // Archicad creates a load group with an empty name and answers NoError (#3662).
    if (loadGroup.name.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "name is empty.");
    }
    GS::Optional<GS::ObjectState> error = GetRequiredEnumField (loadGroupOS, "groupType", AnalyticalLoadGroupTypeNames, loadGroup.groupType);
    if (error.HasValue ()) {
        return error;
    }
    error = GetRequiredEnumField (loadGroupOS, "relation", AnalyticalLoadGroupRelationNames, loadGroup.relation);
    if (error.HasValue ()) {
        return error;
    }
    loadGroupOS.Get ("loadType", loadGroup.loadType);
    return GS::NoValue;
}

GS::ObjectState CreateAnalyticalLoadCaseObjectState (const API_AnalyticalLoadCase& loadCase)
{
    GS::ObjectState loadCaseOS;
    loadCaseOS.Add ("loadCaseId", CreateGuidObjectState (loadCase.loadCaseGuid));
    loadCaseOS.Add ("name", loadCase.name);
    loadCaseOS.Add ("description", loadCase.description);
    AddEnumField (loadCaseOS, "actionType", AnalyticalLoadCaseActionTypeNames, loadCase.actionType);
    loadCaseOS.Add ("loadGroupId", CreateGuidObjectState (loadCase.loadGroupGuid));
    AddEnumField (loadCaseOS, "loadType", AnalyticalLoadCaseLoadTypeNames, loadCase.loadType);
    if (loadCase.duration.HasValue ()) {
        AddEnumField (loadCaseOS, "duration", AnalyticalLoadCaseDurationNames, loadCase.duration.Get ());
    }
    return loadCaseOS;
}

GS::Optional<GS::ObjectState> GetAnalyticalLoadCaseFromObjectState (const GS::ObjectState& loadCaseOS, API_AnalyticalLoadCase& loadCase)
{
    if (!loadCaseOS.Get ("name", loadCase.name)) {
        return CreateErrorResponse (APIERR_BADPARS, "name is missing.");
    }
    loadCaseOS.Get ("description", loadCase.description);
    GS::Optional<GS::ObjectState> error = GetRequiredEnumField (loadCaseOS, "actionType", AnalyticalLoadCaseActionTypeNames, loadCase.actionType);
    if (error.HasValue ()) {
        return error;
    }
    error = GetRequiredGuidField (loadCaseOS, "loadGroupId", loadCase.loadGroupGuid);
    if (error.HasValue ()) {
        return error;
    }
    error = GetRequiredEnumField (loadCaseOS, "loadType", AnalyticalLoadCaseLoadTypeNames, loadCase.loadType);
    if (error.HasValue ()) {
        return error;
    }
    if (loadCaseOS.Contains ("duration")) {
        API_AnalyticalLoadCaseDuration duration = API_AnalyticalLoadCase_LongDuration;
        error = GetRequiredEnumField (loadCaseOS, "duration", AnalyticalLoadCaseDurationNames, duration);
        if (error.HasValue ()) {
            return error;
        }
        loadCase.duration = duration;
    }
    return GS::NoValue;
}

GS::ObjectState CreateAnalyticalLoadFactorObjectState (const API_AnalyticalLoadFactor& loadFactor)
{
    GS::ObjectState loadFactorOS;
    loadFactorOS.Add ("loadCaseId", CreateGuidObjectState (loadFactor.loadCaseGuid));
    if (loadFactor.factor.HasValue ()) {
        loadFactorOS.Add ("factor", loadFactor.factor.Get ());
    }
    loadFactorOS.Add ("multiplier", loadFactor.multiplier);
    return loadFactorOS;
}

GS::Optional<GS::ObjectState> GetAnalyticalLoadFactorFromObjectState (const GS::ObjectState& loadFactorOS, API_AnalyticalLoadFactor& loadFactor)
{
    GS::Optional<GS::ObjectState> error = GetRequiredGuidField (loadFactorOS, "loadCaseId", loadFactor.loadCaseGuid);
    if (error.HasValue ()) {
        return error;
    }
    double factor = 0.0;
    if (loadFactorOS.Get ("factor", factor)) {
        loadFactor.factor = factor;
    }
    if (!loadFactorOS.Get ("multiplier", loadFactor.multiplier)) {
        return CreateErrorResponse (APIERR_BADPARS, "multiplier is missing.");
    }
    return GS::NoValue;
}

GS::ObjectState CreateAnalyticalLoadCombinationObjectState (const API_AnalyticalLoadCombination& loadCombination)
{
    GS::ObjectState loadCombinationOS;
    loadCombinationOS.Add ("loadCombinationId", CreateGuidObjectState (loadCombination.guid));
    loadCombinationOS.Add ("name", loadCombination.name);
    loadCombinationOS.Add ("description", loadCombination.description);
    AddEnumField (loadCombinationOS, "category", AnalyticalLoadCombinationCategoryNames, loadCombination.category);
    if (loadCombination.nationalStandard.HasValue ()) {
        AddEnumField (loadCombinationOS, "nationalStandard", AnalyticalLoadCombinationNationalStandardNames, loadCombination.nationalStandard.Get ());
    }
#ifdef ServerMainVers_2700
    if (loadCombination.type.HasValue ()) {
        AddEnumField (loadCombinationOS, "type", AnalyticalLoadCombinationTypeNames, loadCombination.type.Get ());
    }
#endif
    const auto& loadFactors = loadCombinationOS.AddList<GS::ObjectState> ("loadFactors");
    for (const API_AnalyticalLoadFactor& loadFactor : loadCombination.loadFactors) {
        loadFactors (CreateAnalyticalLoadFactorObjectState (loadFactor));
    }
    return loadCombinationOS;
}

GS::Optional<GS::ObjectState> GetAnalyticalLoadCombinationFromObjectState (const GS::ObjectState& loadCombinationOS, API_AnalyticalLoadCombination& loadCombination)
{
    if (!loadCombinationOS.Get ("name", loadCombination.name)) {
        return CreateErrorResponse (APIERR_BADPARS, "name is missing.");
    }
    loadCombinationOS.Get ("description", loadCombination.description);
    GS::Optional<GS::ObjectState> error = GetRequiredEnumField (loadCombinationOS, "category", AnalyticalLoadCombinationCategoryNames, loadCombination.category);
    if (error.HasValue ()) {
        return error;
    }
    if (loadCombinationOS.Contains ("nationalStandard")) {
        API_AnalyticalLoadCombinationNationalStandard nationalStandard = API_AnalyticalLoadNationalStandard_ENULSSTRGEOSetB;
        error = GetRequiredEnumField (loadCombinationOS, "nationalStandard", AnalyticalLoadCombinationNationalStandardNames, nationalStandard);
        if (error.HasValue ()) {
            return error;
        }
        loadCombination.nationalStandard = nationalStandard;
    }
    // The DevKit's StructuralAnalyticalModel_Test sets a national standard only for the ANS category and a type
    // only for categories other than ANS and ALS; Archicad 29 dropped the others without an error (#3458). They are
    // not refused here: CreateAnalyticalLoadCombinations reads the combination back and refuses what Archicad did
    // not keep (GetAnalyticalLoadCombinationFieldsNotKept), in every version.
    if (loadCombinationOS.Contains ("type")) {
#ifdef ServerMainVers_2700
        API_LoadCombinationType type = API_LoadCombinationType::API_LoadCombinationType_Linear;
        error = GetRequiredEnumField (loadCombinationOS, "type", AnalyticalLoadCombinationTypeNames, type);
        if (error.HasValue ()) {
            return error;
        }
        loadCombination.type = type;
#else
        return CreateErrorResponse (APIERR_BADPARS, "type is available from Archicad 27.");
#endif
    }
    GS::Array<GS::ObjectState> loadFactors;
    loadCombinationOS.Get ("loadFactors", loadFactors);
    for (const GS::ObjectState& loadFactorOS : loadFactors) {
        API_AnalyticalLoadFactor loadFactor = {};
        error = GetAnalyticalLoadFactorFromObjectState (loadFactorOS, loadFactor);
        if (error.HasValue ()) {
            return error;
        }
        // Archicad creates a combination whose load factor names a load case that does not exist and answers NoError (#3662).
        API_AnalyticalLoadCase loadCase = {};
        if (TAPIR_GetAnalyticalLoadCase (loadFactor.loadCaseGuid, loadCase) != NoError || loadCase.loadCaseGuid != loadFactor.loadCaseGuid) {
            return CreateErrorResponse (APIERR_BADPARS, "The load case " + APIGuidToString (loadFactor.loadCaseGuid) + " does not exist.");
        }
        loadCombination.loadFactors.Push (loadFactor);
    }
    return GS::NoValue;
}

// Reads a new load combination back and names the optional fields it was created with that Archicad did not keep
// (Archicad 29 dropped them without an error where the category does not allow them, #3458). Empty when it kept them
// or cannot be read back.
GS::UniString GetAnalyticalLoadCombinationFieldsNotKept (const API_Guid& guid, const API_AnalyticalLoadCombination& sent)
{
    API_AnalyticalLoadCombination readBack = {};
    if (TAPIR_GetAnalyticalLoadCombination (guid, readBack) != NoError) {
        return GS::UniString ();
    }
    GS::UniString notKept;
    if (sent.nationalStandard.HasValue () && (!readBack.nationalStandard.HasValue () || readBack.nationalStandard.Get () != sent.nationalStandard.Get ())) {
        notKept = "nationalStandard";
    }
#ifdef ServerMainVers_2700
    if (sent.type.HasValue () && (!readBack.type.HasValue () || readBack.type.Get () != sent.type.Get ())) {
        notKept += notKept.IsEmpty () ? "type" : " and type";
    }
#endif
    return notKept;
}

// Deletes the objects of the given ids in one undo step, with one execution result per id.
GS::ObjectState DeleteAnalyticalLoadObjects (const GS::Array<API_Guid>& guids, const char* undoName, const char* idKey, const char* failureMessage, GSErrCode (*deleteFunction) (const API_Guid&))
{
    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand (undoName, [&] () -> GSErrCode {
        for (const API_Guid& guid : guids) {
            if (guid == APINULLGuid) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString::Printf ("%s is missing or invalid.", idKey)));
                continue;
            }
            const GSErrCode err = deleteFunction (guid);
            executionResults (err == NoError
                ? CreateSuccessfulExecutionResult ()
                : CreateFailedExecutionResult (err, failureMessage));
        }
        return NoError;
    });

    return response;
}

}

GetAnalyticalLoadGroupsCommand::GetAnalyticalLoadGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAnalyticalLoadGroupsCommand::GetName () const
{
    return "GetAnalyticalLoadGroups";
}

GS::Optional<GS::UniString> GetAnalyticalLoadGroupsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loadGroupIds": {
                "type": "array",
                "description": "The load groups to read, answered in this order, an error object for one that does not exist. Every load group of the project is listed when it is omitted.",
                "items": {
                    "$ref": "#/AnalyticalLoadGroupIdArrayItem"
                }
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetAnalyticalLoadGroupsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loadGroups": {
                "type": "array",
                "description": "The load groups of the project, or the ones given in loadGroupIds. A load group that cannot be read is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AnalyticalLoadGroup"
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
            "loadGroups"
        ]
    })";
}

GS::ObjectState GetAnalyticalLoadGroupsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<API_Guid> loadGroupGuids;
    if (parameters.Contains ("loadGroupIds")) {
        loadGroupGuids = GetGuidsFromIdList (parameters, "loadGroupIds", "loadGroupId");
    } else {
        const GSErrCode err = TAPIR_GetAnalyticalLoadGroups (loadGroupGuids);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to get the analytical load groups.");
        }
    }

    GS::ObjectState response;
    const auto& loadGroups = response.AddList<GS::ObjectState> ("loadGroups");
    for (const API_Guid& loadGroupGuid : loadGroupGuids) {
        if (loadGroupGuid == APINULLGuid) {
            loadGroups (CreateErrorResponse (APIERR_BADPARS, "loadGroupId is missing or invalid."));
            continue;
        }
        API_AnalyticalLoadGroup loadGroup = {};
        const GSErrCode getErr = TAPIR_GetAnalyticalLoadGroup (loadGroupGuid, loadGroup);
        if (getErr != NoError) {
            loadGroups (CreateErrorResponse (getErr, "Failed to get the analytical load group."));
            continue;
        }
        loadGroups (CreateAnalyticalLoadGroupObjectState (loadGroup));
    }

    return response;
}

GetAnalyticalLoadCasesCommand::GetAnalyticalLoadCasesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAnalyticalLoadCasesCommand::GetName () const
{
    return "GetAnalyticalLoadCases";
}

GS::Optional<GS::UniString> GetAnalyticalLoadCasesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loadGroupId": {
                "$ref": "#/GuidId",
                "description": "The identifier of the load group to list the load cases of. Every load case of the project is listed when it is omitted."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetAnalyticalLoadCasesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loadCases": {
                "type": "array",
                "description": "The load cases. A load case that cannot be read is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AnalyticalLoadCase"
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
            "loadCases"
        ]
    })";
}

GS::ObjectState GetAnalyticalLoadCasesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<API_Guid> loadCaseGuids;
    GSErrCode err = NoError;
    if (parameters.Contains ("loadGroupId")) {
        API_Guid loadGroupGuid = APINULLGuid;
        const GS::Optional<GS::ObjectState> error = GetRequiredGuidField (parameters, "loadGroupId", loadGroupGuid);
        if (error.HasValue ()) {
            return *error;
        }
        err = TAPIR_GetAnalyticalLoadCases (loadGroupGuid, loadCaseGuids);
    } else {
        err = TAPIR_GetAllAnalyticalLoadCases (loadCaseGuids);
    }
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the analytical load cases.");
    }

    GS::ObjectState response;
    const auto& loadCases = response.AddList<GS::ObjectState> ("loadCases");
    for (const API_Guid& loadCaseGuid : loadCaseGuids) {
        API_AnalyticalLoadCase loadCase = {};
        const GSErrCode getErr = TAPIR_GetAnalyticalLoadCase (loadCaseGuid, loadCase);
        if (getErr != NoError) {
            loadCases (CreateErrorResponse (getErr, "Failed to get the analytical load case."));
            continue;
        }
        loadCases (CreateAnalyticalLoadCaseObjectState (loadCase));
    }

    return response;
}

GetAnalyticalLoadCombinationsCommand::GetAnalyticalLoadCombinationsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAnalyticalLoadCombinationsCommand::GetName () const
{
    return "GetAnalyticalLoadCombinations";
}

GS::Optional<GS::UniString> GetAnalyticalLoadCombinationsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loadCombinationIds": {
                "type": "array",
                "description": "The load combinations to read, answered in this order, an error object for one that does not exist. Every load combination of the project is listed when it is omitted.",
                "items": {
                    "$ref": "#/AnalyticalLoadCombinationIdArrayItem"
                }
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetAnalyticalLoadCombinationsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loadCombinations": {
                "type": "array",
                "description": "The load combinations of the project, or the ones given in loadCombinationIds. A load combination that cannot be read is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AnalyticalLoadCombination"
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
            "loadCombinations"
        ]
    })";
}

GS::ObjectState GetAnalyticalLoadCombinationsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<API_Guid> loadCombinationGuids;
    if (parameters.Contains ("loadCombinationIds")) {
        loadCombinationGuids = GetGuidsFromIdList (parameters, "loadCombinationIds", "loadCombinationId");
    } else {
        const GSErrCode err = TAPIR_GetAnalyticalLoadCombinations (loadCombinationGuids);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to get the analytical load combinations.");
        }
    }

    GS::ObjectState response;
    const auto& loadCombinations = response.AddList<GS::ObjectState> ("loadCombinations");
    for (const API_Guid& loadCombinationGuid : loadCombinationGuids) {
        if (loadCombinationGuid == APINULLGuid) {
            loadCombinations (CreateErrorResponse (APIERR_BADPARS, "loadCombinationId is missing or invalid."));
            continue;
        }
        API_AnalyticalLoadCombination loadCombination = {};
        const GSErrCode getErr = TAPIR_GetAnalyticalLoadCombination (loadCombinationGuid, loadCombination);
        if (getErr != NoError) {
            loadCombinations (CreateErrorResponse (getErr, "Failed to get the analytical load combination."));
            continue;
        }
        loadCombinations (CreateAnalyticalLoadCombinationObjectState (loadCombination));
    }

    return response;
}

CreateAnalyticalLoadGroupsCommand::CreateAnalyticalLoadGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateAnalyticalLoadGroupsCommand::GetName () const
{
    return "CreateAnalyticalLoadGroups";
}

GS::Optional<GS::UniString> CreateAnalyticalLoadGroupsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loadGroups": {
                "type": "array",
                "description": "The load groups to create.",
                "items": {
                    "$ref": "#/AnalyticalLoadGroupData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "loadGroups"
        ]
    })";
}

GS::Optional<GS::UniString> CreateAnalyticalLoadGroupsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loadGroupIds": {
                "type": "array",
                "description": "The identifiers of the new load groups, in the order of the input. A load group that could not be created is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AnalyticalLoadGroupIdArrayItem"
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
            "loadGroupIds"
        ]
    })";
}

GS::ObjectState CreateAnalyticalLoadGroupsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> loadGroups;
    parameters.Get ("loadGroups", loadGroups);

    GS::ObjectState response;
    const auto& loadGroupIds = response.AddList<GS::ObjectState> ("loadGroupIds");

    ACAPI_CallUndoableCommand ("Create Analytical Load Groups", [&] () -> GSErrCode {
        for (const GS::ObjectState& loadGroupOS : loadGroups) {
            API_AnalyticalLoadGroup loadGroup = {};
            const GS::Optional<GS::ObjectState> error = GetAnalyticalLoadGroupFromObjectState (loadGroupOS, loadGroup);
            if (error.HasValue ()) {
                loadGroupIds (*error);
                continue;
            }
            const GSErrCode err = TAPIR_CreateAnalyticalLoadGroup (loadGroup);
            if (err != NoError) {
                loadGroupIds (CreateErrorResponse (err, "Failed to create the analytical load group."));
                continue;
            }
            loadGroupIds (GS::ObjectState ("loadGroupId", CreateGuidObjectState (loadGroup.guid)));
        }
        return NoError;
    });

    return response;
}

CreateAnalyticalLoadCasesCommand::CreateAnalyticalLoadCasesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateAnalyticalLoadCasesCommand::GetName () const
{
    return "CreateAnalyticalLoadCases";
}

GS::Optional<GS::UniString> CreateAnalyticalLoadCasesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loadCases": {
                "type": "array",
                "description": "The load cases to create.",
                "items": {
                    "$ref": "#/AnalyticalLoadCaseData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "loadCases"
        ]
    })";
}

GS::Optional<GS::UniString> CreateAnalyticalLoadCasesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loadCaseIds": {
                "type": "array",
                "description": "The identifiers of the new load cases, in the order of the input. A load case that could not be created is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AnalyticalLoadCaseIdArrayItem"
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
            "loadCaseIds"
        ]
    })";
}

GS::ObjectState CreateAnalyticalLoadCasesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> loadCases;
    parameters.Get ("loadCases", loadCases);

    GS::ObjectState response;
    const auto& loadCaseIds = response.AddList<GS::ObjectState> ("loadCaseIds");

    ACAPI_CallUndoableCommand ("Create Analytical Load Cases", [&] () -> GSErrCode {
        for (const GS::ObjectState& loadCaseOS : loadCases) {
            API_AnalyticalLoadCase loadCase = {};
            const GS::Optional<GS::ObjectState> error = GetAnalyticalLoadCaseFromObjectState (loadCaseOS, loadCase);
            if (error.HasValue ()) {
                loadCaseIds (*error);
                continue;
            }
            const GSErrCode err = TAPIR_CreateAnalyticalLoadCase (loadCase);
            if (err != NoError) {
                loadCaseIds (CreateErrorResponse (err, "Failed to create the analytical load case."));
                continue;
            }
            loadCaseIds (GS::ObjectState ("loadCaseId", CreateGuidObjectState (loadCase.loadCaseGuid)));
        }
        return NoError;
    });

    return response;
}

CreateAnalyticalLoadCombinationsCommand::CreateAnalyticalLoadCombinationsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateAnalyticalLoadCombinationsCommand::GetName () const
{
    return "CreateAnalyticalLoadCombinations";
}

GS::Optional<GS::UniString> CreateAnalyticalLoadCombinationsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loadCombinations": {
                "type": "array",
                "description": "The load combinations to create.",
                "items": {
                    "$ref": "#/AnalyticalLoadCombinationData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "loadCombinations"
        ]
    })";
}

GS::Optional<GS::UniString> CreateAnalyticalLoadCombinationsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loadCombinationIds": {
                "type": "array",
                "description": "The identifiers of the new load combinations, in the order of the input. A load combination that could not be created is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AnalyticalLoadCombinationIdArrayItem"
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
            "loadCombinationIds"
        ]
    })";
}

GS::ObjectState CreateAnalyticalLoadCombinationsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> loadCombinations;
    parameters.Get ("loadCombinations", loadCombinations);

    GS::ObjectState response;
    const auto& loadCombinationIds = response.AddList<GS::ObjectState> ("loadCombinationIds");

    ACAPI_CallUndoableCommand ("Create Analytical Load Combinations", [&] () -> GSErrCode {
        for (const GS::ObjectState& loadCombinationOS : loadCombinations) {
            API_AnalyticalLoadCombination loadCombination = {};
            const GS::Optional<GS::ObjectState> error = GetAnalyticalLoadCombinationFromObjectState (loadCombinationOS, loadCombination);
            if (error.HasValue ()) {
                loadCombinationIds (*error);
                continue;
            }
            const API_AnalyticalLoadCombination requested = loadCombination;
            const GSErrCode err = TAPIR_CreateAnalyticalLoadCombination (loadCombination);
            if (err != NoError) {
                loadCombinationIds (CreateErrorResponse (err, "Failed to create the analytical load combination."));
                continue;
            }
            const GS::UniString notKept = GetAnalyticalLoadCombinationFieldsNotKept (loadCombination.guid, requested);
            if (!notKept.IsEmpty ()) {
                const GS::UniString message = GS::UniString ("Archicad did not keep ") + notKept + " of the load combination";
                if (TAPIR_DeleteAnalyticalLoadCombination (loadCombination.guid) != NoError) {
                    loadCombinationIds (CreateErrorResponse (APIERR_BADPARS,
                        message + ", and it could not be deleted again: the load combination " + APIGuidToString (loadCombination.guid) + " stays in the project without it."));
                    continue;
                }
                loadCombinationIds (CreateErrorResponse (APIERR_BADPARS,
                    message + ", so it was not created. Leave it out to create the load combination without it."));
                continue;
            }
            loadCombinationIds (GS::ObjectState ("loadCombinationId", CreateGuidObjectState (loadCombination.guid)));
        }
        return NoError;
    });

    return response;
}

DeleteAnalyticalLoadGroupsCommand::DeleteAnalyticalLoadGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteAnalyticalLoadGroupsCommand::GetName () const
{
    return "DeleteAnalyticalLoadGroups";
}

GS::Optional<GS::UniString> DeleteAnalyticalLoadGroupsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loadGroupIds": {
                "type": "array",
                "description": "The load groups to delete.",
                "items": {
                    "$ref": "#/AnalyticalLoadGroupIdArrayItem"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "loadGroupIds"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteAnalyticalLoadGroupsCommand::GetRawResponseSchema () const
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

GS::ObjectState DeleteAnalyticalLoadGroupsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    return DeleteAnalyticalLoadObjects (GetGuidsFromIdList (parameters, "loadGroupIds", "loadGroupId"),
        "Delete Analytical Load Groups", "loadGroupId", "Failed to delete the analytical load group.", TAPIR_DeleteAnalyticalLoadGroup);
}

DeleteAnalyticalLoadCasesCommand::DeleteAnalyticalLoadCasesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteAnalyticalLoadCasesCommand::GetName () const
{
    return "DeleteAnalyticalLoadCases";
}

GS::Optional<GS::UniString> DeleteAnalyticalLoadCasesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loadCaseIds": {
                "type": "array",
                "description": "The load cases to delete.",
                "items": {
                    "$ref": "#/AnalyticalLoadCaseIdArrayItem"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "loadCaseIds"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteAnalyticalLoadCasesCommand::GetRawResponseSchema () const
{
    return DeleteAnalyticalLoadGroupsCommand ().GetRawResponseSchema ();
}

GS::ObjectState DeleteAnalyticalLoadCasesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    return DeleteAnalyticalLoadObjects (GetGuidsFromIdList (parameters, "loadCaseIds", "loadCaseId"),
        "Delete Analytical Load Cases", "loadCaseId", "Failed to delete the analytical load case.", TAPIR_DeleteAnalyticalLoadCase);
}

DeleteAnalyticalLoadCombinationsCommand::DeleteAnalyticalLoadCombinationsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteAnalyticalLoadCombinationsCommand::GetName () const
{
    return "DeleteAnalyticalLoadCombinations";
}

GS::Optional<GS::UniString> DeleteAnalyticalLoadCombinationsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loadCombinationIds": {
                "type": "array",
                "description": "The load combinations to delete.",
                "items": {
                    "$ref": "#/AnalyticalLoadCombinationIdArrayItem"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "loadCombinationIds"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteAnalyticalLoadCombinationsCommand::GetRawResponseSchema () const
{
    return DeleteAnalyticalLoadGroupsCommand ().GetRawResponseSchema ();
}

GS::ObjectState DeleteAnalyticalLoadCombinationsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    return DeleteAnalyticalLoadObjects (GetGuidsFromIdList (parameters, "loadCombinationIds", "loadCombinationId"),
        "Delete Analytical Load Combinations", "loadCombinationId", "Failed to delete the analytical load combination.", TAPIR_DeleteAnalyticalLoadCombination);
}

AddLoadCasesToLoadCombinationCommand::AddLoadCasesToLoadCombinationCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String AddLoadCasesToLoadCombinationCommand::GetName () const
{
    return "AddLoadCasesToLoadCombination";
}

GS::Optional<GS::UniString> AddLoadCasesToLoadCombinationCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loadCombinationId": {
                "$ref": "#/GuidId",
                "description": "The identifier of the load combination to add the load cases to."
            },
            "loadFactors": {
                "type": "array",
                "description": "The load cases to add, with their factors.",
                "items": {
                    "$ref": "#/AnalyticalLoadFactor"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "loadCombinationId",
            "loadFactors"
        ]
    })";
}

GS::Optional<GS::UniString> AddLoadCasesToLoadCombinationCommand::GetRawResponseSchema () const
{
    return DeleteAnalyticalLoadGroupsCommand ().GetRawResponseSchema ();
}

GS::ObjectState AddLoadCasesToLoadCombinationCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    API_Guid loadCombinationGuid = APINULLGuid;
    const GS::Optional<GS::ObjectState> combinationError = GetRequiredGuidField (parameters, "loadCombinationId", loadCombinationGuid);
    if (combinationError.HasValue ()) {
        return *combinationError;
    }

    GS::Array<GS::ObjectState> loadFactors;
    parameters.Get ("loadFactors", loadFactors);

    // Archicad keeps the factor of a load case that is already in the combination and still
    // answers NoError, and the API has no call to change a factor, so such a case is an error.
    API_AnalyticalLoadCombination loadCombination = {};
    const GSErrCode getErr = TAPIR_GetAnalyticalLoadCombination (loadCombinationGuid, loadCombination);
    if (getErr != NoError) {
        return CreateErrorResponse (getErr, "Failed to get the load combination.");
    }
    GS::HashSet<API_Guid> loadCasesInCombination;
    for (const API_AnalyticalLoadFactor& existingLoadFactor : loadCombination.loadFactors) {
        loadCasesInCombination.Add (existingLoadFactor.loadCaseGuid);
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand ("Add Load Cases To Load Combination", [&] () -> GSErrCode {
        for (const GS::ObjectState& loadFactorOS : loadFactors) {
            API_AnalyticalLoadFactor loadFactor = {};
            const GS::Optional<GS::ObjectState> error = GetAnalyticalLoadFactorFromObjectState (loadFactorOS, loadFactor);
            if (error.HasValue ()) {
                executionResults (CreateFailedExecutionResult (*error));
                continue;
            }
            if (loadCasesInCombination.Contains (loadFactor.loadCaseGuid)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS,
                    "The load case is already in the load combination; its factor cannot be changed through the Archicad API."));
                continue;
            }
            const GSErrCode err = TAPIR_AddLoadCaseToLoadCombination (loadFactor, loadCombinationGuid);
            if (err == NoError) {
                loadCasesInCombination.Add (loadFactor.loadCaseGuid);
            }
            executionResults (err == NoError
                ? CreateSuccessfulExecutionResult ()
                : CreateFailedExecutionResult (err, "Failed to add the load case to the load combination."));
        }
        return NoError;
    });

    return response;
}

GetAnalyticalMembersCommand::GetAnalyticalMembersCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAnalyticalMembersCommand::GetName () const
{
    return "GetAnalyticalMembers";
}

GS::Optional<GS::UniString> GetAnalyticalMembersCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "analyticalModelId": {
                "$ref": "#/GuidId",
                "description": "The identifier of the Structural Analytical Model. The model of the current view is used when it is omitted; before Archicad 27 it is required."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetAnalyticalMembersCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "curveMembers": {
                "$ref": "#/Elements",
                "description": "The elements of the curve members (beams, columns) of the model."
            },
            "surfaceMembers": {
                "$ref": "#/Elements",
                "description": "The elements of the surface members (walls, slabs, roofs) of the model."
            }
        },
        "additionalProperties": false,
        "required": [
            "curveMembers",
            "surfaceMembers"
        ]
    })";
}

GS::ObjectState GetAnalyticalMembersCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    API_Guid analyticalModelGuid = APINULLGuid;
    const GS::Optional<GS::ObjectState> modelError = GetAnalyticalModelGuidFromParameters (parameters, analyticalModelGuid);
    if (modelError.HasValue ()) {
        return *modelError;
    }

    GS::Array<API_Guid> curveElements;
    GSErrCode err = TAPIR_GetCurveElements (analyticalModelGuid, curveElements);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the curve members of the Structural Analytical Model.");
    }

    GS::Array<API_Guid> surfaceElements;
    err = TAPIR_GetSurfaceElements (analyticalModelGuid, surfaceElements);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the surface members of the Structural Analytical Model.");
    }

    GS::ObjectState response;
    const auto& curveMembers = response.AddList<GS::ObjectState> ("curveMembers");
    for (const API_Guid& elemGuid : curveElements) {
        curveMembers (CreateElementIdObjectState (elemGuid));
    }
    const auto& surfaceMembers = response.AddList<GS::ObjectState> ("surfaceMembers");
    for (const API_Guid& elemGuid : surfaceElements) {
        surfaceMembers (CreateElementIdObjectState (elemGuid));
    }
    return response;
}

GetAnalyticalMemberDetailsCommand::GetAnalyticalMemberDetailsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAnalyticalMemberDetailsCommand::GetName () const
{
    return "GetAnalyticalMemberDetails";
}

GS::Optional<GS::UniString> GetAnalyticalMemberDetailsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "analyticalModelId": {
                "$ref": "#/GuidId",
                "description": "The identifier of the Structural Analytical Model. The model of the current view is used when it is omitted; before Archicad 27 it is required."
            },
            "elements": {
                "$ref": "#/Elements"
            },
            "segmentationCentralAngle": {
                "type": "number",
                "description": "When given, surface members are read as segmented surface members (for curved walls), each segment spanning at most this central angle, in radians."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetAnalyticalMemberDetailsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "analyticalMembers": {
                "type": "array",
                "description": "The analytical member of each element, in the order of the input. An element that is no member of the model, or whose member cannot be read, is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AnalyticalCurveMemberDetails"
                        },
                        {
                            "$ref": "#/AnalyticalSurfaceMemberDetails"
                        },
                        {
                            "$ref": "#/AnalyticalSegmentedSurfaceMemberDetails"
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
            "analyticalMembers"
        ]
    })";
}

GS::ObjectState GetAnalyticalMemberDetailsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    API_Guid analyticalModelGuid = APINULLGuid;
    const GS::Optional<GS::ObjectState> modelError = GetAnalyticalModelGuidFromParameters (parameters, analyticalModelGuid);
    if (modelError.HasValue ()) {
        return *modelError;
    }

    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    double centralAngle = 0.0;
    const bool segmented = parameters.Get ("segmentationCentralAngle", centralAngle);

    GS::Array<API_Guid> curveElements;
    GSErrCode err = TAPIR_GetCurveElements (analyticalModelGuid, curveElements);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the curve members of the Structural Analytical Model.");
    }
    GS::Array<API_Guid> surfaceElements;
    err = TAPIR_GetSurfaceElements (analyticalModelGuid, surfaceElements);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the surface members of the Structural Analytical Model.");
    }
    const GS::HashSet<API_Guid> curveElementSet = CreateGuidSet (curveElements);
    const GS::HashSet<API_Guid> surfaceElementSet = CreateGuidSet (surfaceElements);

    GS::ObjectState response;
    const auto& analyticalMembers = response.AddList<GS::ObjectState> ("analyticalMembers");

    for (const GS::ObjectState& element : elements) {
        const API_Guid elemGuid = GetGuidFromElementsArrayItem (element);
        if (elemGuid == APINULLGuid) {
            analyticalMembers (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        GS::ObjectState memberOS;
        if (curveElementSet.Contains (elemGuid)) {
            API_AnalyticalCurveMember curveMember;
            err = TAPIR_GetCurveMember (analyticalModelGuid, elemGuid, curveMember);
            if (err != NoError) {
                analyticalMembers (CreateErrorResponse (err, "Failed to get the curve member of the element."));
                continue;
            }
            memberOS.Add ("curveMember", CreateAnalyticalCurveMemberObjectState (curveMember));
        } else if (surfaceElementSet.Contains (elemGuid)) {
            API_ExportIdMappingType idMapping;
            if (segmented) {
                GS::Array<API_AnalyticalSurfaceMember> surfaceMembers;
                err = TAPIR_GetSegmentedSurfaceMember (analyticalModelGuid, elemGuid, surfaceMembers, centralAngle, idMapping);
                if (err != NoError) {
                    analyticalMembers (CreateErrorResponse (err, "Failed to get the segmented surface member of the element."));
                    continue;
                }
                const auto& segmentsOS = memberOS.AddList<GS::ObjectState> ("segmentedSurfaceMembers");
                for (const API_AnalyticalSurfaceMember& surfaceMember : surfaceMembers) {
                    segmentsOS (CreateAnalyticalSurfaceMemberObjectState (surfaceMember));
                }
            } else {
                API_AnalyticalSurfaceMember surfaceMember;
                err = TAPIR_GetSurfaceMember (analyticalModelGuid, elemGuid, surfaceMember, idMapping);
                if (err != NoError) {
                    analyticalMembers (CreateErrorResponse (err, "Failed to get the surface member of the element."));
                    continue;
                }
                memberOS.Add ("surfaceMember", CreateAnalyticalSurfaceMemberObjectState (surfaceMember));
            }
#ifdef ServerMainVers_2600
            memberOS.Add ("idMapping", CreateExportIdMappingObjectState (idMapping));
#endif
        } else {
            analyticalMembers (CreateErrorResponse (APIERR_BADID, "The element is not a member of the Structural Analytical Model."));
            continue;
        }

        GS::HashSet<API_Guid> connections;
        err = TAPIR_GetAnalyticalMemberConnections (analyticalModelGuid, elemGuid, connections);
        if (err != NoError) {
            analyticalMembers (CreateErrorResponse (err, "Failed to get the connections of the analytical member."));
            continue;
        }
        const auto& connectionsOS = memberOS.AddList<GS::ObjectState> ("connections");
        for (const API_Guid& connection : connections) {
            connectionsOS (CreateGuidObjectState (connection));
        }

        analyticalMembers (memberOS);
    }

    return response;
}

GetAnalyticalReleasesCommand::GetAnalyticalReleasesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAnalyticalReleasesCommand::GetName () const
{
    return "GetAnalyticalReleases";
}

GS::Optional<GS::UniString> GetAnalyticalReleasesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "analyticalModelId": {
                "$ref": "#/GuidId",
                "description": "The identifier of the Structural Analytical Model. The model of the current view is used when it is omitted; in Archicad 26 it is required."
            },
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

GS::Optional<GS::UniString> GetAnalyticalReleasesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "releases": {
                "type": "array",
                "description": "The release of each element, in the order of the input. An element the release cannot be got for is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AnalyticalReleaseResult"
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
            "releases"
        ]
    })";
}

GS::ObjectState GetAnalyticalReleasesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2600
    API_Guid analyticalModelGuid = APINULLGuid;
    const GS::Optional<GS::ObjectState> modelError = GetAnalyticalModelGuidFromParameters (parameters, analyticalModelGuid);
    if (modelError.HasValue ()) {
        return *modelError;
    }

    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& releases = response.AddList<GS::ObjectState> ("releases");

    for (const GS::ObjectState& element : elements) {
        const API_Guid elemGuid = GetGuidFromElementsArrayItem (element);
        if (elemGuid == APINULLGuid) {
            releases (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_AnalyticalReleaseType release;
        const GSErrCode err = TAPIR_GetAnalyticalRelease (analyticalModelGuid, elemGuid, release);
        if (err != NoError) {
            releases (CreateErrorResponse (err, "Failed to get the release of the element."));
            continue;
        }
        releases (GS::ObjectState ("release", CreateAnalyticalReleaseObjectState (release)));
    }

    return response;
#else
    UNUSED_VARIABLE (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 26 or newer.");
#endif
}

SetAnalyticalReleasesCommand::SetAnalyticalReleasesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetAnalyticalReleasesCommand::GetName () const
{
    return "SetAnalyticalReleases";
}

GS::Optional<GS::UniString> SetAnalyticalReleasesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "releases": {
                "type": "array",
                "description": "The element and its new release, as GetAnalyticalReleases returns it. The release replaces the element's release as a whole. The release of a beam or column has one release description for each end (partRefType BegVertex and EndVertex); a release without them is refused. Rigid at every component is no hinge.",
                "items": {
                    "$ref": "#/ElementAnalyticalRelease"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "releases"
        ]
    })";
}

GS::Optional<GS::UniString> SetAnalyticalReleasesCommand::GetRawResponseSchema () const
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

GS::ObjectState SetAnalyticalReleasesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> releases;
    parameters.Get ("releases", releases);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

#ifdef ServerMainVers_2600
    const GSErrCode undoErr = ACAPI_CallUndoableCommand ("Set Analytical Releases", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : releases) {
            const API_Guid elemGuid = GetGuidFromElementsArrayItem (item);
            if (elemGuid == APINULLGuid) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }
            const GS::ObjectState* releaseOS = item.Get ("release");
            if (releaseOS == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "release is missing"));
                continue;
            }

            API_AnalyticalReleaseType release;
            const GS::Optional<GS::ObjectState> releaseError = GetAnalyticalReleaseFromObjectState (*releaseOS, release);
            if (releaseError.HasValue ()) {
                executionResults (CreateFailedExecutionResult (*releaseError));
                continue;
            }

            const GSErrCode err = TAPIR_SetAnalyticalRelease (elemGuid, release);
            if (err != NoError) {
                bool hasBegVertex = false;
                bool hasEndVertex = false;
                for (const API_AnalyticalReleaseDescription& description : release.releaseDescriptions) {
                    hasBegVertex |= description.amPartRef.partRefType == API_AMPartRef_BegVertex;
                    hasEndVertex |= description.amPartRef.partRefType == API_AMPartRef_EndVertex;
                }
                executionResults (CreateFailedExecutionResult (err, hasBegVertex && hasEndVertex ?
                    "Archicad refused the release of the element." :
                    "Archicad refused the release of the element. The release of a beam or column describes both of its ends: one release description with partRefType BegVertex and one with EndVertex."));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });
    if (undoErr != NoError) {
        return CreateErrorResponse (undoErr, "Failed to set the releases.");
    }
#else
    for (UIndex i = 0; i < releases.GetSize (); ++i) {
        executionResults (CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "This command requires Archicad 26 or newer."));
    }
#endif

    return response;
}

GetCustomCurveMemberStretchCommand::GetCustomCurveMemberStretchCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetCustomCurveMemberStretchCommand::GetName () const
{
    return "GetCustomCurveMemberStretch";
}

GS::Optional<GS::UniString> GetCustomCurveMemberStretchCommand::GetInputParametersSchema () const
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

GS::Optional<GS::UniString> GetCustomCurveMemberStretchCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "stretches": {
                "type": "array",
                "description": "The custom stretch of the curve member of each element, in the order of the input. An element the stretch cannot be got for is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AnalyticalCurveMemberStretch"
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
            "stretches"
        ]
    })";
}

GS::ObjectState GetCustomCurveMemberStretchCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& stretches = response.AddList<GS::ObjectState> ("stretches");

    for (const GS::ObjectState& element : elements) {
        const API_Guid elemGuid = GetGuidFromElementsArrayItem (element);
        if (elemGuid == APINULLGuid) {
            stretches (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        double begAdditionalLength = 0.0;
        double endAdditionalLength = 0.0;
        const GSErrCode err = ACAPI_Analytical_GetCustomCurveMemberStretchValues (ACAPI_GetToken (), elemGuid, begAdditionalLength, endAdditionalLength);
        if (err != NoError) {
            stretches (CreateErrorResponse (err, "Failed to get the custom stretch of the curve member."));
            continue;
        }
        stretches (GS::ObjectState (
            "begAdditionalLength", begAdditionalLength,
            "endAdditionalLength", endAdditionalLength));
    }

    return response;
#else
    UNUSED_VARIABLE (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 29 or newer.");
#endif
}

SetCustomCurveMemberStretchCommand::SetCustomCurveMemberStretchCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetCustomCurveMemberStretchCommand::GetName () const
{
    return "SetCustomCurveMemberStretch";
}

GS::Optional<GS::UniString> SetCustomCurveMemberStretchCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "stretches": {
                "type": "array",
                "description": "The element of the curve member and the lengths to add to it.",
                "items": {
                    "$ref": "#/AnalyticalCurveMemberStretchUpdate"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "stretches"
        ]
    })";
}

GS::Optional<GS::UniString> SetCustomCurveMemberStretchCommand::GetRawResponseSchema () const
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

GS::ObjectState SetCustomCurveMemberStretchCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> stretches;
    parameters.Get ("stretches", stretches);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

#ifdef ServerMainVers_2900
    const GSErrCode undoErr = ACAPI_CallUndoableCommand ("Set Custom Curve Member Stretch", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : stretches) {
            const API_Guid elemGuid = GetGuidFromElementsArrayItem (item);
            double begAdditionalLength = 0.0;
            double endAdditionalLength = 0.0;
            if (elemGuid == APINULLGuid || !item.Get ("begAdditionalLength", begAdditionalLength) || !item.Get ("endAdditionalLength", endAdditionalLength)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId, begAdditionalLength and endAdditionalLength are required"));
                continue;
            }

            const GSErrCode err = ACAPI_Analytical_SetCustomCurveMember (ACAPI_GetToken (), elemGuid, begAdditionalLength, endAdditionalLength);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to set the custom stretch of the curve member."));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });
    if (undoErr != NoError) {
        return CreateErrorResponse (undoErr, "Failed to set the custom stretches.");
    }
#else
    for (UIndex i = 0; i < stretches.GetSize (); ++i) {
        executionResults (CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "This command requires Archicad 29 or newer."));
    }
#endif

    return response;
}

GetLCSOfAnalyticalMembersCommand::GetLCSOfAnalyticalMembersCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetLCSOfAnalyticalMembersCommand::GetName () const
{
    return "GetLCSOfAnalyticalMembers";
}

GS::Optional<GS::UniString> GetLCSOfAnalyticalMembersCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "memberParts": {
                "type": "array",
                "description": "The member parts to get the local coordinate system of.",
                "items": {
                    "$ref": "#/AnalyticalMemberCoordinateSystemRequest"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "memberParts"
        ]
    })";
}

GS::Optional<GS::UniString> GetLCSOfAnalyticalMembersCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "localCoordinateSystems": {
                "type": "array",
                "description": "The local coordinate system of each member part, in the order of the input. A member part the coordinate system cannot be got for is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AnalyticalMemberCoordinateSystem"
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
            "localCoordinateSystems"
        ]
    })";
}

GS::ObjectState GetLCSOfAnalyticalMembersCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2600
    GS::Array<GS::ObjectState> memberParts;
    parameters.Get ("memberParts", memberParts);

    // Only members of the Structural Analytical Model are passed on (see AnalyticalMemberSet).
    AnalyticalMemberSet members;
    const GS::Optional<GS::ObjectState> membersError = members.Read (parameters);
    if (membersError.HasValue ()) {
        return *membersError;
    }

    GS::ObjectState response;
    const auto& localCoordinateSystems = response.AddList<GS::ObjectState> ("localCoordinateSystems");

    for (const GS::ObjectState& memberPart : memberParts) {
        const GS::ObjectState* memberPartRefOS = memberPart.Get ("memberPartRef");
        if (memberPartRefOS == nullptr) {
            localCoordinateSystems (CreateErrorResponse (APIERR_BADPARS, "memberPartRef is missing"));
            continue;
        }
        API_AnalyticalMemberPartRef memberPartRef;
        GS::Optional<GS::ObjectState> partRefError = GetAnalyticalMemberPartRefFromObjectState (*memberPartRefOS, memberPartRef);
        if (partRefError.HasValue ()) {
            localCoordinateSystems (*partRefError);
            continue;
        }
        if (!members.Contains (memberPartRef.elemGuid)) {
            localCoordinateSystems (CreateErrorResponse (APIERR_BADID, "The element is not a member of the Structural Analytical Model."));
            continue;
        }

        API_CoordinateSystem coordinateSystem;
        GSErrCode err = NoError;
        const GS::ObjectState* intersectingMemberPartRefOS = memberPart.Get ("intersectingMemberPartRef");
        if (intersectingMemberPartRefOS != nullptr) {
            API_AnalyticalMemberPartRef intersectingMemberPartRef;
            partRefError = GetAnalyticalMemberPartRefFromObjectState (*intersectingMemberPartRefOS, intersectingMemberPartRef);
            if (partRefError.HasValue ()) {
                localCoordinateSystems (*partRefError);
                continue;
            }
            if (!members.Contains (intersectingMemberPartRef.elemGuid)) {
                localCoordinateSystems (CreateErrorResponse (APIERR_BADID, "The intersecting element is not a member of the Structural Analytical Model."));
                continue;
            }
            err = TAPIR_GetLCSOfAnalyticalMemberInIntersection (memberPartRef, intersectingMemberPartRef, coordinateSystem);
        } else {
            err = TAPIR_GetLCSOfAnalyticalMember (memberPartRef, coordinateSystem);
        }
        if (err != NoError) {
            localCoordinateSystems (CreateErrorResponse (err, "Failed to get the local coordinate system of the member part."));
            continue;
        }
        localCoordinateSystems (GS::ObjectState ("localCoordinateSystem", CreateCoordinateSystemObjectState (coordinateSystem)));
    }

    return response;
#else
    UNUSED_VARIABLE (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 26 or newer.");
#endif
}

GetAnalyticalMemberPartGeometriesCommand::GetAnalyticalMemberPartGeometriesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAnalyticalMemberPartGeometriesCommand::GetName () const
{
    return "GetAnalyticalMemberPartGeometries";
}

GS::Optional<GS::UniString> GetAnalyticalMemberPartGeometriesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "analyticalModelId": {
                "$ref": "#/GuidId",
                "description": "The identifier of the Structural Analytical Model. The model of the current view is used when it is omitted; in Archicad 26 it is required."
            },
            "memberPartRefs": {
                "type": "array",
                "description": "The member parts to get the geometry of: vertices (BegVertex, EndVertex, CustomVertex) give a node, edges (Edge, RatioEdge, CustomEdge) a curve.",
                "items": {
                    "$ref": "#/AnalyticalMemberPartRef"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "memberPartRefs"
        ]
    })";
}

GS::Optional<GS::UniString> GetAnalyticalMemberPartGeometriesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "geometries": {
                "type": "array",
                "description": "The node or curve of each member part, in the order of the input. A member part the geometry cannot be got for, a surface among them, is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AnalyticalMemberPartNode"
                        },
                        {
                            "$ref": "#/AnalyticalMemberPartCurve"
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
            "geometries"
        ]
    })";
}

GS::ObjectState GetAnalyticalMemberPartGeometriesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2600
    API_Guid analyticalModelGuid = APINULLGuid;
    const GS::Optional<GS::ObjectState> modelError = GetAnalyticalModelGuidFromParameters (parameters, analyticalModelGuid);
    if (modelError.HasValue ()) {
        return *modelError;
    }

    GS::Array<GS::ObjectState> memberPartRefs;
    parameters.Get ("memberPartRefs", memberPartRefs);

    GS::ObjectState response;
    const auto& geometries = response.AddList<GS::ObjectState> ("geometries");

    for (const GS::ObjectState& memberPartRefOS : memberPartRefs) {
        API_AnalyticalMemberPartRef memberPartRef;
        const GS::Optional<GS::ObjectState> partRefError = GetAnalyticalMemberPartRefFromObjectState (memberPartRefOS, memberPartRef);
        if (partRefError.HasValue ()) {
            geometries (*partRefError);
            continue;
        }

        switch (memberPartRef.partRefType) {
            case API_AMPartRef_BegVertex:
            case API_AMPartRef_EndVertex:
            case API_AMPartRef_CustomVertex: {
                API_AnalyticalNode node;
                const GSErrCode err = TAPIR_GetAnalyticalMemberPartRefCoord (analyticalModelGuid, memberPartRef, node);
                if (err != NoError) {
                    geometries (CreateErrorResponse (err, "Failed to get the node of the member part."));
                } else {
                    geometries (GS::ObjectState ("node", CreateAnalyticalNodeObjectState (node)));
                }
                break;
            }
            case API_AMPartRef_Edge:
            case API_AMPartRef_RatioEdge:
            case API_AMPartRef_CustomEdge: {
                API_AnalyticalCurve curve;
                const GSErrCode err = TAPIR_GetAnalyticalMemberPartRefCurve (analyticalModelGuid, memberPartRef, curve);
                if (err != NoError) {
                    geometries (CreateErrorResponse (err, "Failed to get the curve of the member part."));
                } else {
                    geometries (GS::ObjectState ("curve", CreateAnalyticalCurveObjectState (curve)));
                }
                break;
            }
            default:
                geometries (CreateErrorResponse (APIERR_BADPARS, "Only vertices and edges have a node or a curve."));
                break;
        }
    }

    return response;
#else
    UNUSED_VARIABLE (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 26 or newer.");
#endif
}

GetAnalyticalSupportsCommand::GetAnalyticalSupportsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAnalyticalSupportsCommand::GetName () const
{
    return "GetAnalyticalSupports";
}

GS::Optional<GS::UniString> GetAnalyticalSupportsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "analyticalModelId": {
                "$ref": "#/GuidId",
                "description": "The identifier of the Structural Analytical Model the geometry is read from. The model of the current view is used when it is omitted; in Archicad 26 it is required."
            },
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

GS::Optional<GS::UniString> GetAnalyticalSupportsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "supports": {
                "type": "array",
                "description": "The support and its geometry for each element, in the order of the input. An element that is not an analytical support, or whose support cannot be got, is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AnalyticalSupportDetails"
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
            "supports"
        ]
    })";
}

GS::ObjectState GetAnalyticalSupportsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2600
    API_Guid analyticalModelGuid = APINULLGuid;
    const GS::Optional<GS::ObjectState> modelError = GetAnalyticalModelGuidFromParameters (parameters, analyticalModelGuid);
    if (modelError.HasValue ()) {
        return *modelError;
    }

    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& supports = response.AddList<GS::ObjectState> ("supports");

    for (const GS::ObjectState& item : elements) {
        const API_Guid elemGuid = GetGuidFromElementsArrayItem (item);
        if (elemGuid == APINULLGuid) {
            supports (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Element element;
        const GS::Optional<GS::ObjectState> elementError = GetElementOfType (elemGuid, API_AnalyticalSupportID, "analytical support", element);
        if (elementError.HasValue ()) {
            supports (*elementError);
            continue;
        }

        API_AnalyticalSupportType support {};
        GSErrCode err = TAPIR_GetSupportFromElement (element, support);
        if (err != NoError) {
            supports (CreateErrorResponse (err, "Failed to get the support of the element."));
            continue;
        }

        API_AnalyticalSupportGeometry geometry;
        err = TAPIR_GetAnalyticalSupportGeometry (analyticalModelGuid, elemGuid, geometry);
        if (err != NoError) {
            supports (CreateErrorResponse (err, "Failed to get the geometry of the support in the Structural Analytical Model."));
            continue;
        }

        supports (GS::ObjectState (
            "support", CreateAnalyticalSupportObjectState (support),
            "geometry", CreateStiffnessGeometryObjectState (geometry)));
    }

    return response;
#else
    UNUSED_VARIABLE (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 26 or newer.");
#endif
}

GetAnalyticalLinksCommand::GetAnalyticalLinksCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAnalyticalLinksCommand::GetName () const
{
    return "GetAnalyticalLinks";
}

GS::Optional<GS::UniString> GetAnalyticalLinksCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "analyticalModelId": {
                "$ref": "#/GuidId",
                "description": "The identifier of the Structural Analytical Model the geometry is read from. The model of the current view is used when it is omitted; in Archicad 26 it is required."
            },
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

GS::Optional<GS::UniString> GetAnalyticalLinksCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "links": {
                "type": "array",
                "description": "The link and its geometry for each element, in the order of the input. An element that is not an analytical link, or whose link cannot be got, is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AnalyticalLinkDetails"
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
            "links"
        ]
    })";
}

GS::ObjectState GetAnalyticalLinksCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2600
    API_Guid analyticalModelGuid = APINULLGuid;
    const GS::Optional<GS::ObjectState> modelError = GetAnalyticalModelGuidFromParameters (parameters, analyticalModelGuid);
    if (modelError.HasValue ()) {
        return *modelError;
    }

    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& links = response.AddList<GS::ObjectState> ("links");

    for (const GS::ObjectState& item : elements) {
        const API_Guid elemGuid = GetGuidFromElementsArrayItem (item);
        if (elemGuid == APINULLGuid) {
            links (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Element element;
        const GS::Optional<GS::ObjectState> elementError = GetElementOfType (elemGuid, API_AnalyticalLinkID, "analytical link", element);
        if (elementError.HasValue ()) {
            links (*elementError);
            continue;
        }

        API_AnalyticalLinkType link {};
        GSErrCode err = TAPIR_GetLinkFromElement (element, link);
        if (err != NoError) {
            links (CreateErrorResponse (err, "Failed to get the link of the element."));
            continue;
        }

        API_AnalyticalLinkGeometry geometry;
        err = TAPIR_GetAnalyticalLinkGeometry (analyticalModelGuid, elemGuid, geometry);
        if (err != NoError) {
            links (CreateErrorResponse (err, "Failed to get the geometry of the link in the Structural Analytical Model."));
            continue;
        }

        links (GS::ObjectState (
            "link", CreateAnalyticalLinkObjectState (link),
            "geometry", CreateAnalyticalLinkGeometryObjectState (geometry)));
    }

    return response;
#else
    UNUSED_VARIABLE (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 26 or newer.");
#endif
}

CreateAnalyticalSupportsCommand::CreateAnalyticalSupportsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateAnalyticalSupportsCommand::GetName () const
{
    return "CreateAnalyticalSupports";
}

GS::Optional<GS::UniString> CreateAnalyticalSupportsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "supports": {
                "type": "array",
                "description": "The supports to create, as GetAnalyticalSupports returns them. Each is created on the layer of its supported member with the Existing renovation status, not from the defaults of the Analytical Support tool (#3842).",
                "items": {
                    "$ref": "#/AnalyticalSupport"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "supports"
        ]
    })";
}

GS::Optional<GS::UniString> CreateAnalyticalSupportsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/ElementIdsOrErrors"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::ObjectState CreateAnalyticalSupportsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> supports;
    parameters.Get ("supports", supports);

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

#ifdef ServerMainVers_2600
    GS::Array<GS::ObjectState> results;
    const GSErrCode undoErr = CreateAnalyticalItems ("Create Analytical Supports", "analytical support", supports.GetSize (), [&] (UIndex i) -> GS::ObjectState {
        API_AnalyticalSupportType support {};
        const GS::Optional<GS::ObjectState> supportError = GetAnalyticalSupportFromObjectState (supports[i], support);
        if (supportError.HasValue ()) {
            return *supportError;
        }
        return CreateAnalyticalSupport (support);
    }, results);
    if (undoErr != NoError) {
        return CreateErrorResponse (undoErr, "Failed to create the supports.");
    }
    for (const GS::ObjectState& result : results) {
        elements (result);
    }
#else
    for (UIndex i = 0; i < supports.GetSize (); ++i) {
        elements (CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 26 or newer."));
    }
#endif

    return response;
}

CreateAnalyticalLinksCommand::CreateAnalyticalLinksCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateAnalyticalLinksCommand::GetName () const
{
    return "CreateAnalyticalLinks";
}

GS::Optional<GS::UniString> CreateAnalyticalLinksCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "links": {
                "type": "array",
                "description": "The links to create, as GetAnalyticalLinks returns them. Each is created from the defaults of the Analytical Link tool.",
                "items": {
                    "$ref": "#/AnalyticalLink"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "links"
        ]
    })";
}

GS::Optional<GS::UniString> CreateAnalyticalLinksCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/ElementIdsOrErrors"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::ObjectState CreateAnalyticalLinksCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> links;
    parameters.Get ("links", links);

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

#ifdef ServerMainVers_2600
    GS::Array<GS::ObjectState> results;
    const GSErrCode undoErr = CreateAnalyticalItems ("Create Analytical Links", "analytical link", links.GetSize (), [&] (UIndex i) -> GS::ObjectState {
        API_AnalyticalLinkType link {};
        const GS::Optional<GS::ObjectState> linkError = GetAnalyticalLinkFromObjectState (links[i], link);
        if (linkError.HasValue ()) {
            return *linkError;
        }
        return CreateAnalyticalLink (link);
    }, results);
    if (undoErr != NoError) {
        return CreateErrorResponse (undoErr, "Failed to create the links.");
    }
    for (const GS::ObjectState& result : results) {
        elements (result);
    }
#else
    for (UIndex i = 0; i < links.GetSize (); ++i) {
        elements (CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 26 or newer."));
    }
#endif

    return response;
}

ConvertAnalyticalLinksToNonShortestCommand::ConvertAnalyticalLinksToNonShortestCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ConvertAnalyticalLinksToNonShortestCommand::GetName () const
{
    return "ConvertAnalyticalLinksToNonShortest";
}

GS::Optional<GS::UniString> ConvertAnalyticalLinksToNonShortestCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "analyticalModelId": {
                "$ref": "#/GuidId",
                "description": "The identifier of the Structural Analytical Model. The model of the current view is used when it is omitted; in Archicad 26 it is required."
            },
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

GS::Optional<GS::UniString> ConvertAnalyticalLinksToNonShortestCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "links": {
                "type": "array",
                "description": "The link each element holds after the conversion, read back from it, in the order of the input: an end that followed an edge is a CustomVertex at a fixed coordinate, an end at a vertex is unchanged. Archicad changes no link, so it is replaced by the converted one, which keeps its elementId, Element ID, classifications and property values. An element that cannot be converted, or a link with both ends at a vertex already, is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/ConvertedAnalyticalLink"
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
            "links"
        ]
    })";
}

GS::ObjectState ConvertAnalyticalLinksToNonShortestCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2600
    API_Guid analyticalModelGuid = APINULLGuid;
    const GS::Optional<GS::ObjectState> modelError = GetAnalyticalModelGuidFromParameters (parameters, analyticalModelGuid);
    if (modelError.HasValue ()) {
        return *modelError;
    }

    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& links = response.AddList<GS::ObjectState> ("links");

    const GSErrCode undoErr = ACAPI_CallUndoableCommand ("Convert Analytical Links to Non-Shortest", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : elements) {
            const API_Guid elemGuid = GetGuidFromElementsArrayItem (item);
            if (elemGuid == APINULLGuid) {
                links (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            links (ConvertAnalyticalLinkElement (analyticalModelGuid, elemGuid));
        }
        return NoError;
    });
    if (undoErr != NoError) {
        return CreateErrorResponse (undoErr, "Failed to convert the links.");
    }

    return response;
#else
    UNUSED_VARIABLE (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 26 or newer.");
#endif
}

GetAnalyticalLoadsCommand::GetAnalyticalLoadsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAnalyticalLoadsCommand::GetName () const
{
    return "GetAnalyticalLoads";
}

GS::Optional<GS::UniString> GetAnalyticalLoadsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "analyticalModelId": {
                "$ref": "#/GuidId",
                "description": "The identifier of the Structural Analytical Model the geometry is read from. The model of the current view is used when it is omitted; in Archicad 26 it is required."
            },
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

GS::Optional<GS::UniString> GetAnalyticalLoadsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loads": {
                "type": "array",
                "description": "The load of each element, in the order of the input, with its geometry in the Structural Analytical Model and, for an edge or a surface load, its custom data (the curve or contour stored with a load on a CustomEdge or CustomSurface part, an empty list for a load on any other part). The geometry of a load is in the model once it is updated after the load was created (UpdateAnalyticalModel); before that, reading it can fail with an error object. An element that is not an analytical point, edge or surface load, or whose load cannot be got, is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AnalyticalPointLoadDetails"
                        },
                        {
                            "$ref": "#/AnalyticalEdgeLoadDetails"
                        },
                        {
                            "$ref": "#/AnalyticalSurfaceLoadDetails"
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
            "loads"
        ]
    })";
}

GS::ObjectState GetAnalyticalLoadsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2600
    API_Guid analyticalModelGuid = APINULLGuid;
    const GS::Optional<GS::ObjectState> modelError = GetAnalyticalModelGuidFromParameters (parameters, analyticalModelGuid);
    if (modelError.HasValue ()) {
        return *modelError;
    }

    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& loads = response.AddList<GS::ObjectState> ("loads");

    for (const GS::ObjectState& item : elements) {
        const API_Guid elemGuid = GetGuidFromElementsArrayItem (item);
        if (elemGuid == APINULLGuid) {
            loads (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }
        loads (GetAnalyticalLoadOfElement (analyticalModelGuid, elemGuid));
    }

    return response;
#else
    UNUSED_VARIABLE (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 26 or newer.");
#endif
}

CreateAnalyticalLoadsCommand::CreateAnalyticalLoadsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateAnalyticalLoadsCommand::GetName () const
{
    return "CreateAnalyticalLoads";
}

GS::Optional<GS::UniString> CreateAnalyticalLoadsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "loads": {
                "type": "array",
                "description": "The loads to create, as GetAnalyticalLoads returns them without their geometry. Each is created as the DevKit's example creates loads, not from the defaults of its tool, whose reading makes Archicad exit (#3650). A load goes on its layerIndex, else on the layer of its loaded member; a load Archicad puts on another layer than the one asked for is deleted again and reported as an error item. An edge load on a CustomEdge part needs the curve and a surface load on a CustomSurface part the contour it is applied on, in customData. A load on any other part follows the member's own edge or surface and is created without custom data (#3650), so a curve or contour given for it is refused (an error item).",
                "items": {
                    "type": "object",
                    "oneOf": [
                        { "$ref": "#/AnalyticalPointLoadData" },
                        { "$ref": "#/AnalyticalEdgeLoadData" },
                        { "$ref": "#/AnalyticalSurfaceLoadData" }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "loads"
        ]
    })";
}

GS::Optional<GS::UniString> CreateAnalyticalLoadsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/ElementIdsOrErrors"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::ObjectState CreateAnalyticalLoadsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> loads;
    parameters.Get ("loads", loads);

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

#ifdef ServerMainVers_2600
    AnalyticalMemberSet members;
    const GS::Optional<GS::ObjectState> membersError = members.Read (parameters);
    if (membersError.HasValue ()) {
        return *membersError;
    }
    const GSErrCode undoErr = ACAPI_CallUndoableCommand ("Create Analytical Loads", [&] () -> GSErrCode {
        for (const GS::ObjectState& load : loads) {
            elements (CreateAnalyticalLoad (load, members));
        }
        return NoError;
    });
    if (undoErr != NoError) {
        return CreateErrorResponse (undoErr, "Failed to create the loads.");
    }
#else
    for (UIndex i = 0; i < loads.GetSize (); ++i) {
        elements (CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 26 or newer."));
    }
#endif

    return response;
}


CreateElementsFromAnalyticalMembersCommand::CreateElementsFromAnalyticalMembersCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateElementsFromAnalyticalMembersCommand::GetName () const
{
    return "CreateElementsFromAnalyticalMembers";
}

GS::Optional<GS::UniString> CreateElementsFromAnalyticalMembersCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "members": {
                "type": "array",
                "description": "The analytical members to create elements from, in the form GetAnalyticalMemberDetails returns them, so a member read there can be passed on as it is. The elemGuid of a member is ignored. A curve member needs analyticalMemberType and curve, a surface member (or segment) analyticalMemberType and contour; the other fields are zero when left out.",
                "items": {
                    "$ref": "#/ElementFromAnalyticalMemberData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "members"
        ]
    })";
}

GS::Optional<GS::UniString> CreateElementsFromAnalyticalMembersCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "type": "array",
                "description": "The new element of each member, in the order of the input. A member no element could be created from is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/ElementFromAnalyticalMember"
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
            "elements"
        ]
    })";
}

GS::ObjectState CreateElementsFromAnalyticalMembersCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> members;
    parameters.Get ("members", members);

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

    const GSErrCode undoErr = ACAPI_CallUndoableCommand ("Create Elements From Analytical Members", [&] () -> GSErrCode {
        for (const GS::ObjectState& member : members) {
            elements (CreateElementFromAnalyticalMember (member));
        }
        return NoError;
    });
    if (undoErr != NoError) {
        return CreateErrorResponse (undoErr, "Failed to create the elements from the analytical members.");
    }

    return response;
}
