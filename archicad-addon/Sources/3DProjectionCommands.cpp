#include "3DProjectionCommands.hpp"
#include "MigrationHelper.hpp"

#include <cmath>
#include <cstring>

// Both commands mirror API_3DProjectionInfo (the 3D Projection Settings of the 3D window):
// the common part (isPersp, camGuid, actCamSet) plus either the perspective parameters
// (API_PerspPars) or the axonometric ones (API_AxonoPars: projection type, azimuth and
// transformation matrix), whichever the projection currently is.

// The projMod values of API_AxonoPars (API_Projection_* in APIdefs_Elements.h), by the
// names the commands use. API_Projection_Perspective is left out: it is never the type
// of an axonometry.
static const std::pair<short, const char*> AxonometryProjectionTypes[] = {
    { API_Projection_YZ,          "YZ" },
    { API_Projection_XZ,          "XZ" },
    { API_Projection_XY,          "XY" },
    { API_Projection_Frontal,     "Frontal" },
    { API_Projection_Monometric,  "Monometric" },
    { API_Projection_Isometric,   "Isometric" },
    { API_Projection_Dimetric,    "Dimetric" },
    { API_Projection_Bottom,      "Bottom" },
    { API_Projection_FrontalB,    "FrontalBottom" },
    { API_Projection_MonometricB, "MonometricBottom" },
    { API_Projection_IzometricB,  "IsometricBottom" },
    { API_Projection_DimetricB,   "DimetricBottom" },
    { API_Projection_Parallel,    "Parallel" },
    { API_Projection_FreeAx,      "Custom" },
};

static GS::UniString GetAxonometryProjectionTypeName (short projMod)
{
    for (const auto& type : AxonometryProjectionTypes) {
        if (type.first == projMod) {
            return type.second;
        }
    }
    return "Unknown";
}

static bool GetAxonometryProjectionType (const GS::UniString& name, short& projMod)
{
    for (const auto& type : AxonometryProjectionTypes) {
        if (name == type.second) {
            projMod = type.first;
            return true;
        }
    }
    return false;
}

// The sun position of a projection (API_SunAngleSettings), by the names the commands use.
static GS::ObjectState CreateSunObjectState (const API_SunAngleSettings& sunAngSets)
{
    return GS::ObjectState (
        "sunPositionOption", GS::UniString (sunAngSets.sunPosOpt == API_SunPosition_GivenByDate ? "DateAndTime" : "Angles"),
        "sunAzimuth", sunAngSets.sunAzimuth,
        "sunAltitude", sunAngSets.sunAltitude,
        "year", static_cast<Int32> (sunAngSets.year),
        "month", static_cast<Int32> (sunAngSets.month),
        "day", static_cast<Int32> (sunAngSets.day),
        "hour", static_cast<Int32> (sunAngSets.hour),
        "minute", static_cast<Int32> (sunAngSets.minute),
        "second", static_cast<Int32> (sunAngSets.second),
        "summerTime", sunAngSets.summerTime);
}

// Overwrites the fields of sunAngSets that sun carries and keeps the others. Returns
// false, with the reason in error, when a value is invalid; sunAngSets may then be
// partly changed, so check on a copy first when that matters.
static bool ApplySunFromObjectState (const GS::ObjectState& sun, API_SunAngleSettings& sunAngSets, GS::UniString& error)
{
    if (sun.Contains ("sunPositionOption")) {
        GS::UniString sunPositionOption;
        sun.Get ("sunPositionOption", sunPositionOption);
        if (sunPositionOption == "Angles") {
            sunAngSets.sunPosOpt = API_SunPosition_GivenByAngles;
        } else if (sunPositionOption == "DateAndTime") {
            sunAngSets.sunPosOpt = API_SunPosition_GivenByDate;
        } else {
            error = "Invalid parameter: sun.sunPositionOption must be Angles or DateAndTime.";
            return false;
        }
    }

    const auto getAngle = [&] (const char* name, double& target) -> bool {
        if (!sun.Contains (name)) {
            return true;
        }
        if (!sun.Get (name, target)) {
            error = GS::UniString::Printf ("Invalid parameter: sun.%s must be a number.", name);
            return false;
        }
        return true;
    };
    // The date and time fields of API_SunAngleSettings are unsigned short. Year, month
    // and day accept 0: a sun given only by angles may carry no date, and what
    // Get3DProjectionSettings returns must be accepted back.
    const auto getDateField = [&] (const char* name, Int32 minimum, Int32 maximum, unsigned short& target) -> bool {
        if (!sun.Contains (name)) {
            return true;
        }
        Int32 value = 0;
        if (!sun.Get (name, value) || value < minimum || value > maximum) {
            error = GS::UniString::Printf ("Invalid parameter: sun.%s must be an integer from %d to %d.", name, (int) minimum, (int) maximum);
            return false;
        }
        target = static_cast<unsigned short> (value);
        return true;
    };

    if (!getAngle ("sunAzimuth", sunAngSets.sunAzimuth) ||
        !getAngle ("sunAltitude", sunAngSets.sunAltitude) ||
        !getDateField ("year", 0, 9999, sunAngSets.year) ||
        !getDateField ("month", 0, 12, sunAngSets.month) ||
        !getDateField ("day", 0, 31, sunAngSets.day) ||
        !getDateField ("hour", 0, 23, sunAngSets.hour) ||
        !getDateField ("minute", 0, 59, sunAngSets.minute) ||
        !getDateField ("second", 0, 59, sunAngSets.second)) {
        return false;
    }

    if (sun.Contains ("summerTime") && !sun.Get ("summerTime", sunAngSets.summerTime)) {
        error = "Invalid parameter: sun.summerTime must be a boolean.";
        return false;
    }
    return true;
}

// A perspective (API_PerspPars) as the PerspectiveProjectionParameters schema describes it.
// API_PerspPars keeps the X/Y of the camera and the target as 2D coordinates and their
// heights in separate fields.
static GS::ObjectState CreatePerspectiveObjectState (const API_PerspPars& persp)
{
    return GS::ObjectState (
        "cameraPosition", Create3DCoordinateObjectState (API_Coord3D { persp.pos.x, persp.pos.y, persp.cameraZ }),
        "targetPosition", Create3DCoordinateObjectState (API_Coord3D { persp.target.x, persp.target.y, persp.targetZ }),
        "distance", persp.distance,
        "azimuth", persp.azimuth,
        "viewCone", persp.viewCone,
        "rollAngle", persp.rollAngle,
        "isTwoPointPersp", persp.isTwoPointPersp,
        "sun", CreateSunObjectState (persp.sunAngSets));
}

Get3DProjectionSettingsCommand::Get3DProjectionSettingsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String Get3DProjectionSettingsCommand::GetName () const
{
    return "Get3DProjectionSettings";
}

GS::Optional<GS::UniString> Get3DProjectionSettingsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "isPersp": {
            "type": "boolean",
            "description": "True for a perspective projection, false for an axonometric one."
        },
        "cameraElementId": {
            "$ref": "#/ElementId",
            "description": "The Camera element the projection was set from. Missing when the projection does not come from a camera."
        },
        "activeCameraSetElementId": {
            "$ref": "#/ElementId",
            "description": "The active Camera Set element. Missing when there is none."
        },
        "perspective": {
            "$ref": "#/PerspectiveProjectionParameters",
            "description": "The perspective parameters. Present only when isPersp is true."
        },
        "axonometric": {
            "$ref": "#/AxonometricProjectionParameters",
            "description": "Present only when isPersp is false."
        }
    },
    "additionalProperties": false,
    "required": [
        "isPersp"
    ]
})";
}

GS::ObjectState Get3DProjectionSettingsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    API_3DProjectionInfo projectionInfo {};
    GSErrCode err = ACAPI_View_Get3DProjectionSets (&projectionInfo);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the 3D projection settings.");
    }

    GS::ObjectState response ("isPersp", projectionInfo.isPersp);
    if (projectionInfo.camGuid != APINULLGuid) {
        response.Add ("cameraElementId", CreateGuidObjectState (projectionInfo.camGuid));
    }
    if (projectionInfo.actCamSet != APINULLGuid) {
        response.Add ("activeCameraSetElementId", CreateGuidObjectState (projectionInfo.actCamSet));
    }

    if (projectionInfo.isPersp) {
        response.Add ("perspective", CreatePerspectiveObjectState (projectionInfo.u.persp));
    } else {
        const API_AxonoPars& axono = projectionInfo.u.axono;
        GS::ObjectState axonometric (
            "projectionType", GetAxonometryProjectionTypeName (axono.projMod),
            "azimuth", axono.azimuth,
            "sun", CreateSunObjectState (axono.sunAngSets));
        const auto& transformationMatrix = axonometric.AddList<double> ("transformationMatrix");
        for (double value : axono.tranmat.tmx) {
            transformationMatrix (value);
        }
        response.Add ("axonometric", axonometric);
    }

    return response;
}

GetCamerasCommand::GetCamerasCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetCamerasCommand::GetName () const
{
    return "GetCameras";
}

GS::Optional<GS::UniString> GetCamerasCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "cameraSets": {
            "type": "array",
            "description": "The Camera Sets to read, answered in this order. When missing, every Camera Set of the project is answered.",
            "items": {
                "type": "object",
                "properties": {
                    "cameraSetElementId": {
                        "$ref": "#/ElementId",
                        "description": "The Camera Set, as GetCameras or CreateCameraSets returns it."
                    }
                },
                "additionalProperties": false,
                "required": [
                    "cameraSetElementId"
                ]
            },
            "minItems": 1
        }
    },
    "additionalProperties": false,
    "required": []
})";
}

GS::Optional<GS::UniString> GetCamerasCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "cameraSets": {
            "type": "array",
            "description": "The Camera Sets (camera paths) of the project, each with its cameras; only those asked for, in their order, when cameraSets is given.",
            "items": {
                "type": "object",
                "properties": {
                    "cameraSetElementId": {
                        "$ref": "#/ElementId"
                    },
                    "name": {
                        "type": "string",
                        "description": "The name of the Camera Set, as the navigator shows it."
                    },
                    "isActive": {
                        "type": "boolean",
                        "description": "True for the active Camera Set."
                    },
                    "activeCameraElementId": {
                        "$ref": "#/ElementId",
                        "description": "The current camera of the set. Missing when the set has none."
                    },
                    "showFrom": {
                        "type": "integer",
                        "description": "The index of the first camera of the path the animation shows (API_PersCamSetPars::showFrom). Read only: Archicad does not keep a value written through its API."
                    },
                    "showTo": {
                        "type": "integer",
                        "description": "The index of the last camera of the path the animation shows (API_PersCamSetPars::showTo). Read only: Archicad does not keep a value written through its API."
                    },
                    "cameras": {
                        "type": "array",
                        "description": "The cameras of the set, in the order of the path.",
                        "items": {
                            "type": "object",
                            "properties": {
                                "cameraElementId": {
                                    "$ref": "#/ElementId"
                                },
                                "isActiveInPath": {
                                    "type": "boolean",
                                    "description": "True when the camera is active in the path of its Camera Set."
                                },
                                "pen": {
                                    "type": "integer",
                                    "description": "The pen index of the camera's symbol on the floor plan."
                                },
                                "waitFrames": {
                                    "type": "integer",
                                    "description": "The number of frames the animation of the path waits at this camera (API_PerspCamPars::waitFrames). CreateCameras and ModifyCameras take the same key."
                                },
                                "bezierLengthPrevious": {
                                    "type": "number",
                                    "description": "The length of the Bezier direction of the path towards the previous camera, in meters (API_PerspCamPars::lenPrev). It shapes the path when the Camera Set's path is a Bezier curve. Archicad computes it from the path. Read only: Archicad does not keep a value written through its API."
                                },
                                "bezierLengthNext": {
                                    "type": "number",
                                    "description": "The length of the Bezier direction of the path towards the next camera, in meters (API_PerspCamPars::lenNext). Archicad computes it from the path. Read only: Archicad does not keep a value written through its API."
                                },
                                "bezierDirectionAngle": {
                                    "type": "number",
                                    "description": "The angle of the Bezier direction of the path at this camera, in radians (API_PerspCamPars::dirAng). Archicad computes it from the path. Read only: Archicad does not keep a value written through its API."
                                },
                                "perspective": {
                                    "$ref": "#/PerspectiveProjectionParameters",
                                    "description": "The perspective of the camera, in the shape Set3DProjectionSettings accepts as its perspective, so passing it there shows the camera's view in the 3D window."
                                }
                            },
                            "additionalProperties": false,
                            "required": [
                                "cameraElementId",
                                "isActiveInPath",
                                "pen",
                                "waitFrames",
                                "bezierLengthPrevious",
                                "bezierLengthNext",
                                "bezierDirectionAngle",
                                "perspective"
                            ]
                        }
                    }
                },
                "additionalProperties": false,
                "required": [
                    "cameraSetElementId",
                    "name",
                    "isActive",
                    "showFrom",
                    "showTo",
                    "cameras"
                ]
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "cameraSets"
    ]
})";
}

static GS::ObjectState CreateCameraObjectState (const API_CameraType& camera)
{
    GS::ObjectState os (
        "cameraElementId", CreateGuidObjectState (camera.head.guid),
        "isActiveInPath", camera.perspCam.active,
        "pen", static_cast<Int32> (camera.perspCam.pen),
        "perspective", CreatePerspectiveObjectState (camera.perspCam.persp));
    // The animation settings of the camera in its path (#3693); CreateCameras and ModifyCameras write waitFrames, the rest is read only.
    os.Add ("waitFrames", static_cast<Int32> (camera.perspCam.waitFrames));
    os.Add ("bezierLengthPrevious", camera.perspCam.lenPrev);
    os.Add ("bezierLengthNext", camera.perspCam.lenNext);
    os.Add ("bezierDirectionAngle", camera.perspCam.dirAng);
    return os;
}

GS::ObjectState GetCamerasCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<API_Guid> cameraGuids;
    GSErrCode err = ACAPI_Element_GetElemList (API_CameraID, &cameraGuids);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to list the cameras.");
    }
    // The sets asked for, in their order (#4233), else every set of the project.
    GS::Array<API_Guid> cameraSetGuids;
    GS::Array<GS::ObjectState> requestedSets;
    const bool hasRequestedSets = parameters.Get ("cameraSets", requestedSets);
    if (hasRequestedSets) {
        for (const GS::ObjectState& requestedSet : requestedSets) {
            const GS::ObjectState* setId = requestedSet.Get ("cameraSetElementId");
            if (setId == nullptr) {
                return CreateErrorResponse (APIERR_BADPARS, "'cameraSetElementId' is missing.");
            }
            cameraSetGuids.Push (GetGuidFromObjectState (*setId));
        }
    } else {
        err = ACAPI_Element_GetElemList (API_CamSetID, &cameraSetGuids);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to list the camera sets.");
        }
    }

    // Every camera, read once; the sets then take theirs from here in path order.
    GS::HashTable<API_Guid, API_CameraType> cameras;
    GS::Array<API_Guid> cameraOrder;
    for (const API_Guid& guid : cameraGuids) {
        API_Element element {};
        element.header.guid = guid;
        if (ACAPI_Element_Get (&element) != NoError || GetElemTypeId (element.header) != API_CameraID) {
            continue;
        }
        cameras.Add (guid, element.camera);
        cameraOrder.Push (guid);
    }

    GS::HashSet<API_Guid> listedCameras;
    GS::ObjectState response;
    const auto& cameraSetsList = response.AddList<GS::ObjectState> ("cameraSets");
    for (const API_Guid& setGuid : cameraSetGuids) {
        API_Element element {};
        element.header.guid = setGuid;
        if (ACAPI_Element_Get (&element) != NoError || GetElemTypeId (element.header) != API_CamSetID) {
            if (hasRequestedSets) {
                return CreateErrorResponse (APIERR_BADID, "The element " + APIGuidToString (setGuid) + " is not a Camera Set of the project.");
            }
            continue;
        }
        const API_CamSetType& camSet = element.camset;

        GS::ObjectState cameraSet (
            "cameraSetElementId", CreateGuidObjectState (setGuid),
            "name", GS::UniString (camSet.name),
            "isActive", camSet.active);
        cameraSet.Add ("showFrom", camSet.perspPars.showFrom);
        cameraSet.Add ("showTo", camSet.perspPars.showTo);
        if (camSet.actCam != APINULLGuid) {
            cameraSet.Add ("activeCameraElementId", CreateGuidObjectState (camSet.actCam));
        }

        const auto& setCamerasList = cameraSet.AddList<GS::ObjectState> ("cameras");
        // The path: from the first camera along nextCam. A closed path leads back to the
        // first camera, so a camera already listed ends the walk.
        API_Guid cameraGuid = camSet.firstCam;
        while (cameraGuid != APINULLGuid && !listedCameras.Contains (cameraGuid)) {
            const API_CameraType* camera = cameras.GetPtr (cameraGuid);
            if (camera == nullptr || camera->camSetGuid != setGuid) {
                break;
            }
            setCamerasList (CreateCameraObjectState (*camera));
            listedCameras.Add (cameraGuid);
            cameraGuid = camera->perspCam.nextCam;
        }
        // Cameras of the set the walk did not reach, in the order Archicad lists them.
        for (const API_Guid& guid : cameraOrder) {
            const API_CameraType* camera = cameras.GetPtr (guid);
            if (camera != nullptr && camera->camSetGuid == setGuid && !listedCameras.Contains (guid)) {
                setCamerasList (CreateCameraObjectState (*camera));
                listedCameras.Add (guid);
            }
        }

        cameraSetsList (cameraSet);
    }

    return response;
}

// Camera Sets (API_CamSetType) are created with ACAPI_Element_Create, as the DevKit's Element_Test
// does (Do_CreateCamset). ACAPI_Element_Change does not take them: API_CamSetID is not in its list
// of element types (ACAPinc.h), and Archicad 29 refuses both a new name and the active flag
// through it (#3483). Their name and active flag are settings, so they are changed with
// ACAPI_Element_ChangeParameters, and every change is read back.

static void SetCameraSetName (API_CamSetType& camSet, const GS::UniString& name)
{
    const USize maxLength = static_cast<USize> (API_UniLongNameLen - 1);
    GS::ucscpy (camSet.name, name.ToUStr (0, GS::Min (name.GetLength (), maxLength)).Get ());
}

static GSErrCode GetCameraSet (const API_Guid& guid, API_Element& element)
{
    element = {};
    element.header.guid = guid;
    const GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return err;
    }
    return GetElemTypeId (element.header) == API_CamSetID ? NoError : APIERR_BADID;
}

static GSErrCode SetCameraSetActiveFlag (API_Element& element, bool active)
{
    API_Element mask {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    ACAPI_ELEMENT_MASK_SET (mask, API_CamSetType, active);
    element.camset.active = active;
    return ACAPI_Element_ChangeParameters ({ element.header.guid }, &element, nullptr, &mask);
}

// The active Camera Set is also the one the 3D window's perspective follows
// (API_3DProjectionInfo::actCamSet, which Get3DProjectionSettings returns), so when the active
// flag is not taken, the set is made the active one there, with its active camera (or its first)
// as the camera of the perspective.
static GSErrCode ActivateCameraSetIn3DProjection (const API_Guid& setGuid, const API_CamSetType& camSet)
{
    API_3DProjectionInfo projectionInfo {};
    const GSErrCode err = ACAPI_View_Get3DProjectionSets (&projectionInfo);
    if (err != NoError) {
        return err;
    }
    projectionInfo.actCamSet = setGuid;
    projectionInfo.camGuid = camSet.actCam != APINULLGuid ? camSet.actCam : camSet.firstCam;
    return ACAPI_View_Change3DProjectionSets (&projectionInfo, nullptr);
}

// Puts back what ActivateCameraSet changed before it failed: the active flags it wrote (each set
// with the value it had) and the 3D projection as it was before, each read back. Empty when
// everything reads back as before, otherwise why not.
static GS::UniString PutCameraSetActivationBack (const GS::Array<GS::Pair<API_Guid, bool>>& flagsWritten,
                                                 bool projectionWritten, bool hasProjectionBefore, const API_3DProjectionInfo& projectionBefore)
{
    GS::UniString differs;
    const auto add = [&differs] (const GS::UniString& what) {
        differs += (differs.IsEmpty () ? GS::UniString () : GS::UniString ("; ")) + what;
    };
    for (const GS::Pair<API_Guid, bool>& flag : flagsWritten) {
        API_Element set {};
        if (GetCameraSet (flag.first, set) != NoError) {
            add ("the Camera Set " + APIGuidToString (flag.first) + " could not be read");
            continue;
        }
        if (set.camset.active != flag.second) {
            SetCameraSetActiveFlag (set, flag.second);
            if (GetCameraSet (flag.first, set) != NoError || set.camset.active != flag.second) {
                add ("the active flag of the Camera Set " + APIGuidToString (flag.first) + " is not as before");
            }
        }
    }
    if (projectionWritten) {
        if (!hasProjectionBefore) {
            add ("the 3D projection could not be read before the change");
        } else {
            API_3DProjectionInfo restored = projectionBefore;
            const GSErrCode err = ACAPI_View_Change3DProjectionSets (&restored, nullptr);
            API_3DProjectionInfo readBack {};
            if (err != NoError) {
                add (GS::UniString::Printf ("Archicad refused to put the 3D projection back (error %d)", static_cast<int> (err)));
            } else if (ACAPI_View_Get3DProjectionSets (&readBack) != NoError) {
                add ("the 3D projection could not be read back");
            } else if (readBack.isPersp != projectionBefore.isPersp || readBack.actCamSet != projectionBefore.actCamSet || readBack.camGuid != projectionBefore.camGuid) {
                add ("the 3D projection reads back different from before (projection type, active Camera Set or camera)");
            }
        }
    }
    return differs;
}

// Makes setGuid the active Camera Set, and every other set inactive: there is one active set,
// and the API does not say whether Archicad switches the others off by itself. Called inside
// an undoable command. Returns APIERR_GENERAL when the read-back shows that Archicad did not
// make the change; then what it wrote (active flags, the 3D projection) is put back, and putBack
// is empty when that reads back as before, otherwise says why not.
static GSErrCode ActivateCameraSet (const API_Guid& setGuid, GS::UniString& putBack)
{
    putBack.Clear ();
    API_Element element {};
    GSErrCode err = GetCameraSet (setGuid, element);
    if (err != NoError) {
        return err;
    }
    API_3DProjectionInfo projectionBefore {};
    const bool hasProjectionBefore = ACAPI_View_Get3DProjectionSets (&projectionBefore) == NoError;
    GS::Array<GS::Pair<API_Guid, bool>> flagsWritten;
    bool projectionWritten = false;
    const auto fail = [&] (GSErrCode code) {
        putBack = PutCameraSetActivationBack (flagsWritten, projectionWritten, hasProjectionBefore, projectionBefore);
        return code;
    };

    if (!element.camset.active) {
        // Its result is checked by the read-back.
        flagsWritten.Push ({ setGuid, false });
        SetCameraSetActiveFlag (element, true);
        err = GetCameraSet (setGuid, element);
        if (err != NoError) {
            return fail (err);
        }
        if (!element.camset.active) {
            projectionWritten = true;
            err = ActivateCameraSetIn3DProjection (setGuid, element.camset);
            if (err != NoError) {
                return fail (err);
            }
        }
    }

    GS::Array<API_Guid> cameraSetGuids;
    err = ACAPI_Element_GetElemList (API_CamSetID, &cameraSetGuids);
    if (err != NoError) {
        return fail (err);
    }
    for (const API_Guid& otherGuid : cameraSetGuids) {
        if (otherGuid == setGuid) {
            continue;
        }
        API_Element other {};
        if (GetCameraSet (otherGuid, other) == NoError && other.camset.active) {
            // Checked by the read-back below, which also covers a set Archicad switched off itself.
            flagsWritten.Push ({ otherGuid, true });
            SetCameraSetActiveFlag (other, false);
        }
    }

    // Read back: a change Archicad accepts but does not make must not be reported as done.
    err = GetCameraSet (setGuid, element);
    if (err != NoError) {
        return fail (err);
    }
    if (!element.camset.active) {
        return fail (APIERR_GENERAL);
    }
    for (const API_Guid& otherGuid : cameraSetGuids) {
        API_Element other {};
        if (otherGuid != setGuid && GetCameraSet (otherGuid, other) == NoError && other.camset.active) {
            return fail (APIERR_GENERAL);
        }
    }
    return NoError;
}

// The sentence for a refused activation: what was put back.
static GS::UniString DescribeActivationPutBack (const GS::UniString& putBack)
{
    return putBack.IsEmpty () ? GS::UniString (" The active flags and the 3D projection were put back as they were.")
                              : " The active flags and the 3D projection were not put back as they were: " + putBack + ".";
}

CreateCameraSetsCommand::CreateCameraSetsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String CreateCameraSetsCommand::GetName () const
{
    return "CreateCameraSets";
}

GS::Optional<GS::UniString> CreateCameraSetsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "cameraSets": {
            "type": "array",
            "description": "The Camera Sets (camera paths) to create, each empty: cameras are added to them later.",
            "items": {
                "type": "object",
                "properties": {
                    "name": {
                        "type": "string",
                        "description": "The name of the new Camera Set, as the navigator shows it.",
                        "minLength": 1
                    },
                    "isActive": {
                        "type": "boolean",
                        "description": "If true, the new set becomes the active Camera Set, and the one active before is no longer active. Default is false."
                    }
                },
                "additionalProperties": false,
                "required": [
                    "name"
                ]
            },
            "minItems": 1
        }
    },
    "additionalProperties": false,
    "required": [
        "cameraSets"
    ]
})";
}

GS::Optional<GS::UniString> CreateCameraSetsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "elements": {
            "$ref": "#/ElementIdsOrErrors",
            "description": "The element ids of the new Camera Sets, in the order of the input, or an error for each one that could not be created. GetCameras lists them as cameraSetElementId."
        }
    },
    "additionalProperties": false,
    "required": [
        "elements"
    ]
})";
}

GS::ObjectState CreateCameraSetsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> cameraSets;
    parameters.Get ("cameraSets", cameraSets);

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

    ACAPI_CallUndoableCommand ("Create Camera Sets", [&]() -> GSErrCode {
        for (const GS::ObjectState& data : cameraSets) {
            GS::UniString name;
            if (!data.Get ("name", name) || name.IsEmpty ()) {
                elements (CreateErrorResponse (APIERR_BADPARS, "'name' must not be empty."));
                continue;
            }
            bool isActive = false;
            data.Get ("isActive", isActive);

            API_Element element {};
#ifdef ServerMainVers_2600
            element.header.type = API_CamSetID;
#else
            element.header.typeID = API_CamSetID;
#endif
            // The path options of the tool defaults; those of the DevKit's example when there are none.
            if (ACAPI_Element_GetDefaults (&element, nullptr) != NoError) {
                element.camset.perspPars.openedPath = true;
                element.camset.perspPars.bezierPath = false;
                element.camset.perspPars.smoothTarget = true;
                element.camset.perspPars.pen = 1;
                element.camset.perspPars.inFrames = 7;
            }
            element.camset.firstCam = APINULLGuid;
            element.camset.actCam = APINULLGuid;
            SetCameraSetName (element.camset, name);
            element.camset.active = isActive;

            GSErrCode err = ACAPI_Element_Create (&element, nullptr);
            if (err != NoError) {
                elements (CreateErrorResponse (err, "Failed to create the Camera Set."));
                continue;
            }
            const API_Guid setGuid = element.header.guid;
            if (isActive) {
                GS::UniString putBack;
                err = ActivateCameraSet (setGuid, putBack);
                if (err != NoError) {
                    elements (CreateErrorResponse (err, "The Camera Set was created, but it could not be made the active one." + DescribeActivationPutBack (putBack)));
                    continue;
                }
            }
            elements (CreateElementIdObjectState (setGuid));
        }
        return NoError;
    });

    return response;
}

ModifyCameraSetsCommand::ModifyCameraSetsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String ModifyCameraSetsCommand::GetName () const
{
    return "ModifyCameraSets";
}

GS::Optional<GS::UniString> ModifyCameraSetsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "cameraSets": {
            "type": "array",
            "description": "The Camera Sets to change, each with the values to change; the values not given are kept.",
            "items": {
                "type": "object",
                "properties": {
                    "cameraSetElementId": {
                        "$ref": "#/ElementId",
                        "description": "The Camera Set, as GetCameras or CreateCameraSets returns it."
                    },
                    "name": {
                        "type": "string",
                        "description": "The new name of the Camera Set, as the navigator shows it. Archicad refuses it through the API (APIERR_BADID from ACAPI_Element_ChangeParameters and ACAPI_Element_Change in Archicad 26, 29 and 30), and the item then fails.",
                        "minLength": 1
                    },
                    "isActive": {
                        "type": "boolean",
                        "description": "true makes the set the active Camera Set, and the one active before is no longer active. When Archicad does not take the set's active flag, the set is made active through the 3D projection settings, so a perspective 3D window then shows the view of the set's active camera (or its first one). Archicad 26, 29 and 30 keep neither (the flag answers APIERR_BADID, and the 3D projection reads no active Camera Set back), so the item fails, and the active flags and the 3D projection are put back as they were. false is refused: one set is always the active one, so make another set active instead."
                    }
                },
                "additionalProperties": false,
                "required": [
                    "cameraSetElementId"
                ]
            },
            "minItems": 1
        }
    },
    "additionalProperties": false,
    "required": [
        "cameraSets"
    ]
})";
}

GS::Optional<GS::UniString> ModifyCameraSetsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "executionResults": {
            "$ref": "#/ExecutionResults",
            "description": "One result for each Camera Set of the input, in its order."
        }
    },
    "additionalProperties": false,
    "required": [
        "executionResults"
    ]
})";
}

GS::ObjectState ModifyCameraSetsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> cameraSets;
    parameters.Get ("cameraSets", cameraSets);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand ("Modify Camera Sets", [&]() -> GSErrCode {
        for (const GS::ObjectState& data : cameraSets) {
            const GS::ObjectState* setId = data.Get ("cameraSetElementId");
            if (setId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "'cameraSetElementId' is missing."));
                continue;
            }
            GS::UniString name;
            bool isActive = false;
            const bool hasName = data.Get ("name", name);
            const bool hasIsActive = data.Get ("isActive", isActive);
            if (!hasName && !hasIsActive) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Nothing to change: give 'name' or 'isActive'."));
                continue;
            }
            if (hasName && name.IsEmpty ()) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "'name' must not be empty."));
                continue;
            }
            if (hasIsActive && !isActive) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "'isActive' can only be true: one Camera Set is always the active one, so make another set active instead."));
                continue;
            }

            const API_Guid setGuid = GetGuidFromObjectState (*setId);
            API_Element element {};
            GSErrCode err = GetCameraSet (setGuid, element);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "The element is not a Camera Set of the project."));
                continue;
            }

            if (hasName) {
                API_Element mask {};
                ACAPI_ELEMENT_MASK_CLEAR (mask);
                ACAPI_ELEMENT_MASK_SET (mask, API_CamSetType, name);
                SetCameraSetName (element.camset, name);
                err = ACAPI_Element_ChangeParameters ({ setGuid }, &element, nullptr, &mask);
                if (err != NoError) {
                    executionResults (CreateFailedExecutionResult (err, "Archicad refused to rename the Camera Set."));
                    continue;
                }
                // Read back: a name Archicad accepts but does not store must not be reported as done.
                const GS::UniString wanted (element.camset.name);
                if (GetCameraSet (setGuid, element) != NoError || GS::UniString (element.camset.name) != wanted) {
                    executionResults (CreateFailedExecutionResult (APIERR_GENERAL, "Archicad did not rename the Camera Set."));
                    continue;
                }
            }
            if (hasIsActive) {
                GS::UniString putBack;
                err = ActivateCameraSet (setGuid, putBack);
                if (err != NoError) {
                    executionResults (CreateFailedExecutionResult (err, GS::UniString (hasName ? "The Camera Set was renamed, but it could not be made the active one." : "The Camera Set could not be made the active one.") + DescribeActivationPutBack (putBack)));
                    continue;
                }
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
}

// Cameras (API_CameraType) are created with ACAPI_Element_Create as the DevKit's Element_Test
// does (Do_CreatePerspCam): from the tool defaults, with camSetGuid naming the Camera Set and
// prevCam the camera the new one follows in the path (APINULLGuid for the first one).

// The last camera of the path of a Camera Set: from firstCam along nextCam. A closed path leads
// back to the first camera, so a camera already visited ends the walk. APINULLGuid when the set
// has no camera.
static GSErrCode GetLastCameraOfSet (const API_Guid& setGuid, API_Guid& lastCameraGuid)
{
    lastCameraGuid = APINULLGuid;
    API_Element setElement {};
    GSErrCode err = GetCameraSet (setGuid, setElement);
    if (err != NoError) {
        return err;
    }

    GS::HashSet<API_Guid> visited;
    API_Guid cameraGuid = setElement.camset.firstCam;
    while (cameraGuid != APINULLGuid && !visited.Contains (cameraGuid)) {
        API_Element camera {};
        camera.header.guid = cameraGuid;
        if (ACAPI_Element_Get (&camera) != NoError || GetElemTypeId (camera.header) != API_CameraID || camera.camera.camSetGuid != setGuid) {
            break;
        }
        visited.Add (cameraGuid);
        lastCameraGuid = cameraGuid;
        cameraGuid = camera.camera.perspCam.nextCam;
    }
    return NoError;
}

// Overwrites the fields of camera that data carries (the camera and target positions, view
// cone, roll angle, two-point perspective, sun and pen) and keeps the others. Returns false,
// with the reason in error, when a value is invalid. Shared by the commands that write cameras.
static bool ApplyCameraFromObjectState (const GS::ObjectState& data, API_CameraType& camera, GS::UniString& error)
{
    API_PerspPars& persp = camera.perspCam.persp;

    // API_PerspPars keeps the X/Y of the camera and the target as 2D coordinates and their
    // heights in separate fields.
    GS::ObjectState position;
    if (data.Get ("cameraPosition", position)) {
        const API_Coord3D coord = Get3DCoordinateFromObjectState (position);
        persp.pos = API_Coord { coord.x, coord.y };
        persp.cameraZ = coord.z;
    }
    if (data.Get ("targetPosition", position)) {
        const API_Coord3D coord = Get3DCoordinateFromObjectState (position);
        persp.target = API_Coord { coord.x, coord.y };
        persp.targetZ = coord.z;
    }
    // Archicad keeps the azimuth (the direction from the target to the camera) and the plan
    // distance of the two next to the positions, so they are worked out from the new positions
    // and the stored data stays consistent.
    if (data.Contains ("cameraPosition") || data.Contains ("targetPosition")) {
        const double dx = persp.pos.x - persp.target.x;
        const double dy = persp.pos.y - persp.target.y;
        const double distance = std::sqrt (dx * dx + dy * dy);
        if (distance > 1e-9) {
            double azimuth = std::atan2 (dy, dx);
            if (azimuth < 0.0) {
                azimuth += 2.0 * 3.14159265358979323846;
            }
            persp.azimuth = azimuth;
            persp.distance = distance;
        }
    }

    if (data.Contains ("viewCone") && !data.Get ("viewCone", persp.viewCone)) {
        error = "Invalid parameter: viewCone must be a number.";
        return false;
    }
    if (data.Contains ("rollAngle") && !data.Get ("rollAngle", persp.rollAngle)) {
        error = "Invalid parameter: rollAngle must be a number.";
        return false;
    }
    if (data.Contains ("isTwoPointPersp") && !data.Get ("isTwoPointPersp", persp.isTwoPointPersp)) {
        error = "Invalid parameter: isTwoPointPersp must be a boolean.";
        return false;
    }

    GS::ObjectState sun;
    if (data.Get ("sun", sun)) {
        // Check on a copy: ApplySunFromObjectState may change part of it before it fails.
        API_SunAngleSettings sunAngSets = persp.sunAngSets;
        if (!ApplySunFromObjectState (sun, sunAngSets, error)) {
            return false;
        }
        persp.sunAngSets = sunAngSets;
    }

    if (data.Contains ("pen")) {
        Int32 pen = 0;
        if (!data.Get ("pen", pen) || pen < 1 || pen > 255) {
            error = "Invalid parameter: pen must be an integer from 1 to 255.";
            return false;
        }
        camera.perspCam.pen = static_cast<short> (pen);
    }

    // The animation settings of the camera in its path (#3693).
    if (data.Contains ("waitFrames")) {
        Int32 waitFrames = 0;
        if (!data.Get ("waitFrames", waitFrames) || waitFrames < 0 || waitFrames > 32767) {
            error = "Invalid parameter: waitFrames must be an integer from 0 to 32767.";
            return false;
        }
        camera.perspCam.waitFrames = static_cast<short> (waitFrames);
    }
    return true;
}

CreateCamerasCommand::CreateCamerasCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String CreateCamerasCommand::GetName () const
{
    return "CreateCameras";
}

GS::Optional<GS::UniString> CreateCamerasCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "cameras": {
            "type": "array",
            "description": "The perspective cameras to create. Each is added at the end of the path of its Camera Set, in the order of this list. The values not given come from the Camera tool defaults.",
            "items": {
                "type": "object",
                "properties": {
                    "cameraSetElementId": {
                        "$ref": "#/ElementId",
                        "description": "The Camera Set (camera path) the camera is added to, as GetCameras or CreateCameraSets returns it."
                    },
                    "cameraPosition": {
                        "$ref": "#/Coordinate3D",
                        "description": "The position of the camera; z is its height."
                    },
                    "targetPosition": {
                        "$ref": "#/Coordinate3D",
                        "description": "The position of the target point the camera looks at; z is its height. Archicad works out the distance and the azimuth of the camera from the two positions."
                    },
                    "viewCone": {
                        "type": "number",
                        "description": "The view cone angle of the camera, in the units GetCameras returns it."
                    },
                    "rollAngle": {
                        "type": "number",
                        "description": "The roll angle of the camera, in the units GetCameras returns it."
                    },
                    "isTwoPointPersp": {
                        "type": "boolean",
                        "description": "True for a two-point perspective (vertical edges stay vertical). Archicad 26, 29 and 30 create the camera without it and keep none written again, so true fails the item and the camera is not created."
                    },
                    "sun": {
                        "$ref": "#/ProjectionSunSettings",
                        "description": "The sun position of the camera's perspective, by angles or by date and time. Only the values given change; the others come from the Camera tool defaults."
                    },
                    "pen": {
                        "type": "integer",
                        "description": "The pen index of the camera's symbol on the floor plan.",
                        "minimum": 1,
                        "maximum": 255
                    },
                    "waitFrames": {
                        "type": "integer",
                        "description": "The number of frames the animation of the path waits at this camera, as GetCameras returns it.",
                        "minimum": 0,
                        "maximum": 32767
                    }
                },
                "additionalProperties": false,
                "required": [
                    "cameraSetElementId",
                    "cameraPosition",
                    "targetPosition"
                ]
            },
            "minItems": 1
        }
    },
    "additionalProperties": false,
    "required": [
        "cameras"
    ]
})";
}

GS::Optional<GS::UniString> CreateCamerasCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "elements": {
            "$ref": "#/ElementIdsOrErrors",
            "description": "The element ids of the new cameras, in the order of the input, or an error for each one that could not be created. GetCameras lists them as cameraElementId."
        }
    },
    "additionalProperties": false,
    "required": [
        "elements"
    ]
})";
}

GS::ObjectState CreateCamerasCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> cameras;
    parameters.Get ("cameras", cameras);

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

    ACAPI_CallUndoableCommand ("Create Cameras", [&]() -> GSErrCode {
        for (const GS::ObjectState& data : cameras) {
            const GS::ObjectState* setId = data.Get ("cameraSetElementId");
            if (setId == nullptr || !data.Contains ("cameraPosition") || !data.Contains ("targetPosition")) {
                elements (CreateErrorResponse (APIERR_BADPARS, "'cameraSetElementId', 'cameraPosition' and 'targetPosition' are required."));
                continue;
            }

            const API_Guid setGuid = GetGuidFromObjectState (*setId);
            API_Guid prevCameraGuid = APINULLGuid;
            GSErrCode err = GetLastCameraOfSet (setGuid, prevCameraGuid);
            if (err != NoError) {
                elements (CreateErrorResponse (err, "The element is not a Camera Set of the project."));
                continue;
            }

            API_Element element {};
#ifdef ServerMainVers_2600
            element.header.type = API_CameraID;
#else
            element.header.typeID = API_CameraID;
#endif
            err = ACAPI_Element_GetDefaults (&element, nullptr);
            if (err != NoError) {
                elements (CreateErrorResponse (err, "Failed to get the Camera tool defaults."));
                continue;
            }

            GS::UniString error;
            if (!ApplyCameraFromObjectState (data, element.camera, error)) {
                elements (CreateErrorResponse (APIERR_BADPARS, error));
                continue;
            }
            element.camera.camSetGuid = setGuid;
            element.camera.perspCam.prevCam = prevCameraGuid;
            element.camera.perspCam.nextCam = APINULLGuid;

            err = ACAPI_Element_Create (&element, nullptr);
            if (err != NoError) {
                elements (CreateErrorResponse (err, "Failed to create the camera."));
                continue;
            }
            const API_Guid cameraGuid = element.header.guid;

            // Read back: a camera Archicad created outside the requested set must not be reported as done.
            API_Element created {};
            created.header.guid = cameraGuid;
            if (ACAPI_Element_Get (&created) != NoError || created.camera.camSetGuid != setGuid) {
                elements (CreateErrorResponse (APIERR_GENERAL, "Archicad created the camera, but not in the given Camera Set. Delete it with DeleteElements: " + APIGuidToString (cameraGuid)));
                continue;
            }
            // Archicad (26 GER, 29 INT, 30 GER and INT) creates the camera without the two-point perspective it
            // was given, and keeps none written once more with ACAPI_Element_ChangeParameters either;
            // only then is the item refused.
            if (data.Contains ("isTwoPointPersp") && created.camera.perspCam.persp.isTwoPointPersp != element.camera.perspCam.persp.isTwoPointPersp) {
                API_Element twoPointMask {};
                ACAPI_ELEMENT_MASK_CLEAR (twoPointMask);
                ACAPI_ELEMENT_MASK_SET (twoPointMask, API_CameraType, perspCam.persp.isTwoPointPersp);
                created.camera.perspCam.persp.isTwoPointPersp = element.camera.perspCam.persp.isTwoPointPersp;
                API_Element reread {};
                reread.header.guid = cameraGuid;
                if (ACAPI_Element_ChangeParameters ({ cameraGuid }, &created, nullptr, &twoPointMask) != NoError || ACAPI_Element_Get (&reread) != NoError) {
                    reread.camera.perspCam.persp.isTwoPointPersp = !element.camera.perspCam.persp.isTwoPointPersp;
                }
                created.camera.perspCam.persp.isTwoPointPersp = reread.camera.perspCam.persp.isTwoPointPersp;
            }
            if (data.Contains ("isTwoPointPersp") && created.camera.perspCam.persp.isTwoPointPersp != element.camera.perspCam.persp.isTwoPointPersp) {
                elements (CreateErrorResponse (APIERR_REFUSEDPAR, "Archicad did not take isTwoPointPersp for the new camera, " + DeleteUnfinishedElement (cameraGuid) + "."));
                continue;
            }
            elements (CreateElementIdObjectState (cameraGuid));
        }
        return NoError;
    });

    return response;
}

ModifyCamerasCommand::ModifyCamerasCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String ModifyCamerasCommand::GetName () const
{
    return "ModifyCameras";
}

GS::Optional<GS::UniString> ModifyCamerasCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "cameras": {
            "type": "array",
            "description": "The perspective cameras to change, each with the values to change; the values not given are kept. A camera keeps its element id, its Camera Set and its place in the path.",
            "items": {
                "type": "object",
                "properties": {
                    "cameraElementId": {
                        "$ref": "#/ElementId",
                        "description": "The camera, as GetCameras or CreateCameras returns it."
                    },
                    "cameraPosition": {
                        "$ref": "#/Coordinate3D",
                        "description": "The new position of the camera; z is its height. Archicad 26, 29 and 30 keep the camera's x and y (ACAPI_Element_ChangeParameters, with the azimuth and distance worked out from the positions; ACAPI_Element_Change answers APIERR_BADID for cameras), so a new x or y fails the item, and the camera is put back as it was."
                    },
                    "targetPosition": {
                        "$ref": "#/Coordinate3D",
                        "description": "The new position of the target point the camera looks at; z is its height. Archicad works out the distance and the azimuth of the camera from the two positions. Archicad 26, 29 and 30 keep the target's x and y, as for cameraPosition."
                    },
                    "viewCone": {
                        "type": "number",
                        "description": "The view cone angle of the camera, in the units GetCameras returns it."
                    },
                    "rollAngle": {
                        "type": "number",
                        "description": "The roll angle of the camera, in the units GetCameras returns it."
                    },
                    "isTwoPointPersp": {
                        "type": "boolean",
                        "description": "True for a two-point perspective (vertical edges stay vertical). Archicad 26, 29 and 30 do not change it, so the item fails and the camera is put back as it was."
                    },
                    "sun": {
                        "$ref": "#/ProjectionSunSettings",
                        "description": "The sun position of the camera's perspective, by angles or by date and time. Only the values given change; the others are kept."
                    },
                    "pen": {
                        "type": "integer",
                        "description": "The pen index of the camera's symbol on the floor plan.",
                        "minimum": 1,
                        "maximum": 255
                    },
                    "waitFrames": {
                        "type": "integer",
                        "description": "The number of frames the animation of the path waits at this camera, as GetCameras returns it.",
                        "minimum": 0,
                        "maximum": 32767
                    }
                },
                "additionalProperties": false,
                "required": [
                    "cameraElementId"
                ]
            },
            "minItems": 1
        }
    },
    "additionalProperties": false,
    "required": [
        "cameras"
    ]
})";
}

GS::Optional<GS::UniString> ModifyCamerasCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "executionResults": {
            "$ref": "#/ExecutionResults",
            "description": "One result for each camera of the input, in its order."
        }
    },
    "additionalProperties": false,
    "required": [
        "executionResults"
    ]
})";
}

static bool IsSameCameraLength (double a, double b)
{
    return std::abs (a - b) < 1e-6;
}

// The ElementCompare of a camera over the fields mask marks: the names of those that differ
// between before and after, with both values.
static GS::UniString CompareCameraFields (const API_Element& before, const API_Element& after, const API_Element& mask)
{
    const API_PerspCamPars& b = before.camera.perspCam;
    const API_PerspCamPars& a = after.camera.perspCam;
    GS::UniString differs;
    const auto add = [&differs] (const char* name, double was, double is) {
        differs += GS::UniString (differs.IsEmpty () ? "" : ", ") + GS::UniString::Printf ("%s %g (was %g)", name, is, was);
    };
    struct LengthField {
        bool        masked;
        const char* name;
        double      was;
        double      is;
    };
    const LengthField lengths[] = {
        { ACAPI_ELEMENT_MASK_CHECK (mask, API_CameraType, perspCam.persp.pos.x), "camera x", b.persp.pos.x, a.persp.pos.x },
        { ACAPI_ELEMENT_MASK_CHECK (mask, API_CameraType, perspCam.persp.pos.y), "camera y", b.persp.pos.y, a.persp.pos.y },
        { ACAPI_ELEMENT_MASK_CHECK (mask, API_CameraType, perspCam.persp.cameraZ), "camera height", b.persp.cameraZ, a.persp.cameraZ },
        { ACAPI_ELEMENT_MASK_CHECK (mask, API_CameraType, perspCam.persp.target.x), "target x", b.persp.target.x, a.persp.target.x },
        { ACAPI_ELEMENT_MASK_CHECK (mask, API_CameraType, perspCam.persp.target.y), "target y", b.persp.target.y, a.persp.target.y },
        { ACAPI_ELEMENT_MASK_CHECK (mask, API_CameraType, perspCam.persp.targetZ), "target height", b.persp.targetZ, a.persp.targetZ },
        { ACAPI_ELEMENT_MASK_CHECK (mask, API_CameraType, perspCam.persp.azimuth), "azimuth", b.persp.azimuth, a.persp.azimuth },
        { ACAPI_ELEMENT_MASK_CHECK (mask, API_CameraType, perspCam.persp.distance), "distance", b.persp.distance, a.persp.distance },
        { ACAPI_ELEMENT_MASK_CHECK (mask, API_CameraType, perspCam.persp.viewCone), "viewCone", b.persp.viewCone, a.persp.viewCone },
        { ACAPI_ELEMENT_MASK_CHECK (mask, API_CameraType, perspCam.persp.rollAngle), "rollAngle", b.persp.rollAngle, a.persp.rollAngle }
    };
    for (const LengthField& length : lengths) {
        if (length.masked && !IsSameCameraLength (length.was, length.is)) {
            add (length.name, length.was, length.is);
        }
    }
    if (ACAPI_ELEMENT_MASK_CHECK (mask, API_CameraType, perspCam.persp.isTwoPointPersp) && b.persp.isTwoPointPersp != a.persp.isTwoPointPersp) {
        add ("isTwoPointPersp", b.persp.isTwoPointPersp ? 1 : 0, a.persp.isTwoPointPersp ? 1 : 0);
    }
    if (ACAPI_ELEMENT_MASK_CHECK (mask, API_CameraType, perspCam.persp.sunAngSets.sunAzimuth) &&
        std::memcmp (&b.persp.sunAngSets, &a.persp.sunAngSets, sizeof (API_SunAngleSettings)) != 0) {
        differs += GS::UniString (differs.IsEmpty () ? "" : ", ") + "sun";
    }
    if (ACAPI_ELEMENT_MASK_CHECK (mask, API_CameraType, perspCam.pen) && b.pen != a.pen) {
        add ("pen", b.pen, a.pen);
    }
    if (ACAPI_ELEMENT_MASK_CHECK (mask, API_CameraType, perspCam.waitFrames) && b.waitFrames != a.waitFrames) {
        add ("waitFrames", b.waitFrames, a.waitFrames);
    }
    return differs;
}

// PutElementBack for a camera: ACAPI_Element_Change answers APIERR_BADID for every camera, so the
// camera as it was is written with ACAPI_Element_ChangeParameters and the mask of the change, then
// read back and compared with CompareCameraFields. Empty only when it reads back as before.
static GS::UniString PutCameraBack (const API_Element& original, const API_Element& mask)
{
    API_Element restored = original;
    GSErrCode err = ACAPI_Element_ChangeParameters ({ original.header.guid }, &restored, nullptr, &mask);
    if (err != NoError) {
        return GS::UniString::Printf ("Archicad refused to put it back (error %d)", static_cast<int> (err));
    }
    API_Element readBack {};
    readBack.header.guid = original.header.guid;
    err = ACAPI_Element_Get (&readBack);
    if (err != NoError) {
        return GS::UniString::Printf ("it could not be read back after it was put back (error %d)", static_cast<int> (err));
    }
    const GS::UniString differs = CompareCameraFields (original, readBack, mask);
    if (!differs.IsEmpty ()) {
        return "it read back different from before after it was put back (" + differs + ")";
    }
    return {};
}

GS::ObjectState ModifyCamerasCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> cameras;
    parameters.Get ("cameras", cameras);

    static const char* const changeableFields[] = {
        "cameraPosition", "targetPosition", "viewCone", "rollAngle", "isTwoPointPersp", "sun", "pen",
        "waitFrames"
    };

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand ("Modify Cameras", [&]() -> GSErrCode {
        for (const GS::ObjectState& data : cameras) {
            const GS::ObjectState* cameraId = data.Get ("cameraElementId");
            if (cameraId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "'cameraElementId' is missing."));
                continue;
            }
            bool hasChange = false;
            for (const char* field : changeableFields) {
                hasChange = hasChange || data.Contains (field);
            }
            if (!hasChange) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Nothing to change: give at least one of cameraPosition, targetPosition, viewCone, rollAngle, isTwoPointPersp, sun, pen and waitFrames."));
                continue;
            }

            const API_Guid cameraGuid = GetGuidFromObjectState (*cameraId);
            API_Element element {};
            element.header.guid = cameraGuid;
            GSErrCode err = ACAPI_Element_Get (&element);
            if (err != NoError || GetElemTypeId (element.header) != API_CameraID) {
                executionResults (CreateFailedExecutionResult (err != NoError ? err : APIERR_BADID, "The element is not a camera of the project."));
                continue;
            }

            const API_Element original = element;
            GS::UniString error;
            if (!ApplyCameraFromObjectState (data, element.camera, error)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, error));
                continue;
            }

            // ACAPI_Element_Change does not support cameras: it returns APIERR_BADID for every
            // change (#3431, Archicad 29; API_CameraID is not in its list of supported types).
            // ACAPI_Element_ChangeParameters is the call the DevKit's Element_Test changes a
            // camera with. Only the given values are marked in the mask, so the Camera Set and
            // the path links (prevCam, nextCam) are not overwritten. A new position also marks
            // the azimuth and distance, which ApplyCameraFromObjectState works out from it.
            API_Element mask {};
            ACAPI_ELEMENT_MASK_CLEAR (mask);
            const bool hasCameraPosition = data.Contains ("cameraPosition");
            const bool hasTargetPosition = data.Contains ("targetPosition");
            if (hasCameraPosition) {
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.pos.x);
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.pos.y);
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.cameraZ);
            }
            if (hasTargetPosition) {
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.target.x);
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.target.y);
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.targetZ);
            }
            if (hasCameraPosition || hasTargetPosition) {
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.azimuth);
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.distance);
            }
            if (data.Contains ("viewCone")) {
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.viewCone);
            }
            if (data.Contains ("rollAngle")) {
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.rollAngle);
            }
            if (data.Contains ("isTwoPointPersp")) {
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.isTwoPointPersp);
            }
            if (data.Contains ("sun")) {
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.sunAngSets.sunAzimuth);
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.sunAngSets.sunAltitude);
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.sunAngSets.sunPosOpt);
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.sunAngSets.year);
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.sunAngSets.month);
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.sunAngSets.day);
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.sunAngSets.hour);
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.sunAngSets.minute);
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.sunAngSets.second);
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.persp.sunAngSets.summerTime);
            }
            if (data.Contains ("pen")) {
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.pen);
            }
            if (data.Contains ("waitFrames")) {
                ACAPI_ELEMENT_MASK_SET (mask, API_CameraType, perspCam.waitFrames);
            }

            err = ACAPI_Element_ChangeParameters ({ cameraGuid }, &element, nullptr, &mask);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to change the camera."));
                continue;
            }

            // Read back: ChangeParameters returns NoError for a camera it does not change (on a
            // locked layer, or a value it does not take), and that must not be reported as done.
            const API_PerspPars& wanted = element.camera.perspCam.persp;
            API_Element changed {};
            changed.header.guid = cameraGuid;
            if (ACAPI_Element_Get (&changed) != NoError) {
                const GS::UniString putBack = PutCameraBack (original, mask);
                executionResults (CreateFailedExecutionResult (APIERR_GENERAL, "The camera could not be read back after the change, " +
                    (putBack.IsEmpty () ? GS::UniString ("so it was put back as it was.") : "and it was not put back as it was: " + putBack + ".")));
                continue;
            }
            const API_PerspPars& stored = changed.camera.perspCam.persp;
            GS::Array<GS::UniString> notChanged;
            if (hasCameraPosition && (!IsSameCameraLength (stored.pos.x, wanted.pos.x) || !IsSameCameraLength (stored.pos.y, wanted.pos.y) ||
                                      !IsSameCameraLength (stored.cameraZ, wanted.cameraZ))) {
                notChanged.Push ("cameraPosition");
            }
            if (hasTargetPosition && (!IsSameCameraLength (stored.target.x, wanted.target.x) || !IsSameCameraLength (stored.target.y, wanted.target.y) ||
                                      !IsSameCameraLength (stored.targetZ, wanted.targetZ))) {
                notChanged.Push ("targetPosition");
            }
            if (data.Contains ("viewCone") && !IsSameCameraLength (stored.viewCone, wanted.viewCone)) {
                notChanged.Push ("viewCone");
            }
            if (data.Contains ("rollAngle") && !IsSameCameraLength (stored.rollAngle, wanted.rollAngle)) {
                notChanged.Push ("rollAngle");
            }
            if (data.Contains ("isTwoPointPersp") && stored.isTwoPointPersp != wanted.isTwoPointPersp) {
                notChanged.Push ("isTwoPointPersp");
            }
            if (data.Contains ("pen") && changed.camera.perspCam.pen != element.camera.perspCam.pen) {
                notChanged.Push ("pen");
            }
            if (data.Contains ("waitFrames") && changed.camera.perspCam.waitFrames != element.camera.perspCam.waitFrames) {
                notChanged.Push ("waitFrames");
            }
            if (!notChanged.IsEmpty ()) {
                GS::UniString names;
                for (const GS::UniString& name : notChanged) {
                    if (!names.IsEmpty ()) {
                        names += ", ";
                    }
                    names += name;
                }
                // Archicad keeps the other values of the item (camera height, pen, sun, ...), so the
                // camera is put back as it was and read back: a refused item changes nothing.
                const GS::UniString putBack = PutCameraBack (original, mask);
                executionResults (CreateFailedExecutionResult (APIERR_GENERAL, "Archicad did not change these values of the camera: " + names + ". " +
                    (putBack.IsEmpty () ? GS::UniString ("The camera was put back as it was.") : "The camera was not put back as it was: " + putBack + ".")));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
}

Set3DProjectionSettingsCommand::Set3DProjectionSettingsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String Set3DProjectionSettingsCommand::GetName () const
{
    return "Set3DProjectionSettings";
}

GS::Optional<GS::UniString> Set3DProjectionSettingsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "perspective": {
            "$ref": "#/PerspectiveProjectionParameters"
        },
        "axonometry": {
            "type": "object",
            "description": "Makes the projection axonometric. Only the given values change, in sun too; the others are kept from the current axonometry, or from the last one when the projection is a perspective.",
            "properties": {
                "projectionType": {
                    "$ref": "#/AxonometryProjectionType"
                },
                "azimuth": {
                    "type": "number",
                    "description": "The camera azimuth in degrees, the Azimuth of the 3D Projection Settings dialog: for a side view the direction from the model to the camera, counterclockwise from the X axis (270 looks from the south). A predefined axonometry looks from 45 degrees further on."
                },
                "transformationMatrix": {
                    "type": "array",
                    "description": "The 3x4 transformation matrix of the axonometric projection, row by row (12 numbers), as Get3DProjectionSettings returns it. Its 3x3 part must be invertible.",
                    "items": {
                        "type": "number"
                    },
                    "minItems": 12,
                    "maxItems": 12
                },
                "sun": {
                    "$ref": "#/ProjectionSunSettings",
                    "description": "The sun position of the axonometry. Only the values given change."
                }
            },
            "additionalProperties": false,
            "minProperties": 1
        }
    },
    "additionalProperties": false,
    "oneOf": [
        {
            "required": [
                "perspective"
            ]
        },
        {
            "required": [
                "axonometry"
            ]
        }
    ]
})";
}

GS::Optional<GS::UniString> Set3DProjectionSettingsCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

static GS::ObjectState SetPerspective (const GS::ObjectState& perspective)
{
    GS::ObjectState cameraPosition;
    GS::ObjectState targetPosition;
    double distance = 0.0;
    double azimuth = 0.0;
    double viewCone = 0.0;
    double rollAngle = 0.0;
    bool isTwoPointPersp = false;
    if (!perspective.Get ("cameraPosition", cameraPosition) ||
        !perspective.Get ("targetPosition", targetPosition) ||
        !perspective.Get ("distance", distance) ||
        !perspective.Get ("azimuth", azimuth) ||
        !perspective.Get ("viewCone", viewCone) ||
        !perspective.Get ("rollAngle", rollAngle) ||
        !perspective.Get ("isTwoPointPersp", isTwoPointPersp)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "Invalid parameter: every field of perspective is required.");
    }

    // Start from the current settings so the active camera set is kept; the camera
    // reference is cleared because the new values no longer describe any Camera element.
    API_3DProjectionInfo projectionInfo {};
    GSErrCode err = ACAPI_View_Get3DProjectionSets (&projectionInfo);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the current 3D projection settings.");
    }

    // The sun position is part of both the perspective and the axonometric settings;
    // keep the current one instead of zeroing it with the rest of the parameters.
    const API_SunAngleSettings sunAngSets = projectionInfo.isPersp ? projectionInfo.u.persp.sunAngSets : projectionInfo.u.axono.sunAngSets;

    projectionInfo.isPersp = true;
    projectionInfo.camGuid = APINULLGuid;
    API_PerspPars& persp = projectionInfo.u.persp;
    persp = API_PerspPars {};
    persp.sunAngSets = sunAngSets;
    GS::ObjectState sun;
    if (perspective.Get ("sun", sun)) {
        GS::UniString error;
        if (!ApplySunFromObjectState (sun, persp.sunAngSets, error)) {
            return CreateFailedExecutionResult (APIERR_BADPARS, error);
        }
    }
    // API_PerspPars keeps the X/Y of the camera and the target as 2D coordinates and
    // their heights in separate fields.
    const API_Coord3D camera = Get3DCoordinateFromObjectState (cameraPosition);
    const API_Coord3D target = Get3DCoordinateFromObjectState (targetPosition);
    persp.pos = API_Coord { camera.x, camera.y };
    persp.cameraZ = camera.z;
    persp.target = API_Coord { target.x, target.y };
    persp.targetZ = target.z;
    persp.distance = distance;
    persp.azimuth = azimuth;
    persp.viewCone = viewCone;
    persp.rollAngle = rollAngle;
    persp.isTwoPointPersp = isTwoPointPersp;

    err = ACAPI_CallUndoableCommand ("Set3DProjectionSettingsCommand", [&]() -> GSErrCode {
        return ACAPI_View_Change3DProjectionSets (&projectionInfo, nullptr);
    });

    return err == NoError
        ? CreateSuccessfulExecutionResult ()
        : CreateFailedExecutionResult (err, "Failed to set the 3D projection settings.");
}

Get3DStylesCommand::Get3DStylesCommand () :
    CommandBase (CommonSchema::NotUsed)
{}

GS::String Get3DStylesCommand::GetName () const
{
    return "Get3DStyles";
}

GS::Optional<GS::UniString> Get3DStylesCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "styleNames": {
            "type": "array",
            "description": "The names of the 3D styles of the project.",
            "items": {
                "type": "string"
            }
        },
        "currentStyleName": {
            "type": "string",
            "description": "The name of the current 3D style, the one the 3D window uses."
        }
    },
    "additionalProperties": false,
    "required": [
        "styleNames",
        "currentStyleName"
    ]
})";
}

GS::ObjectState Get3DStylesCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::UniString> styles;
    GS::UniString current;
    const GSErrCode err = ACAPI_View_Get3DStyleList (&styles, &current);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the 3D styles.");
    }

    GS::ObjectState response;
    const auto& styleNames = response.AddList<GS::UniString> ("styleNames");
    for (const GS::UniString& style : styles) {
        styleNames (style);
    }
    response.Add ("currentStyleName", current);

    return response;
}

ShowElementsIn3DCommand::ShowElementsIn3DCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String ShowElementsIn3DCommand::GetName () const
{
    return "ShowElementsIn3D";
}

GS::Optional<GS::UniString> ShowElementsIn3DCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "elements": {
            "$ref": "#/Elements",
            "description": "The elements to show in 3D. They become the selection, replacing the current one. Missing or empty: every element is shown, as Show All in 3D does."
        }
    },
    "additionalProperties": false,
    "required": []
})";
}

GS::Optional<GS::UniString> ShowElementsIn3DCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState ShowElementsIn3DCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    if (!parameters.Get ("elements", elements) || elements.IsEmpty ()) {
        const GSErrCode err = ACAPI_View_ShowAllIn3D ();
        return err == NoError
            ? CreateSuccessfulExecutionResult ()
            : CreateFailedExecutionResult (err, "Failed to show all elements in 3D.");
    }

    // Show Selection in 3D shows exactly the selected elements, so the given ones
    // replace the current selection instead of being added to it.
    GS::Array<API_Neig> neigs;
    for (const GS::ObjectState& element : elements) {
        const API_Guid guid = GetGuidFromElementsArrayItem (element);
        if (guid == APINULLGuid) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "Invalid parameter: elementId is missing or invalid.");
        }
        // Checked before the selection is cleared, so a wrong guid keeps the user's selection.
        API_Elem_Head head = {};
        head.guid = guid;
        if (ACAPI_Element_GetHeader (&head) != NoError) {
            return CreateFailedExecutionResult (APIERR_BADID, "Element not found.");
        }
        neigs.Push (API_Neig (guid));
    }

    GSErrCode err = ACAPI_Selection_DeselectAll ();
    if (err != NoError && err != APIERR_NOSEL) {
        return CreateFailedExecutionResult (err, "Failed to clear the selection.");
    }

    err = ACAPI_Selection_Select (neigs, true);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to select the elements.");
    }

    err = ACAPI_View_ShowSelectionIn3D ();
    return err == NoError
        ? CreateSuccessfulExecutionResult ()
        : CreateFailedExecutionResult (err, "Failed to show the selected elements in 3D.");
}

static GS::ObjectState SetAxonometry (const GS::ObjectState& axonometry)
{
    short projMod = 0;
    GS::UniString projectionType;
    const bool hasProjectionType = axonometry.Get ("projectionType", projectionType);
    if (hasProjectionType && !GetAxonometryProjectionType (projectionType, projMod)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "Invalid parameter: projectionType.");
    }

    double azimuth = 0.0;
    const bool hasAzimuth = axonometry.Get ("azimuth", azimuth);

    API_Tranmat tranmat {};
    API_Tranmat invtranmat {};
    GS::Array<double> transformationMatrix;
    const bool hasTransformationMatrix = GetDoubleList (axonometry, "transformationMatrix", transformationMatrix);
    if (hasTransformationMatrix) {
        if (transformationMatrix.GetSize () != 12) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "Invalid parameter: transformationMatrix must have 12 numbers.");
        }
        for (UIndex i = 0; i < 12; ++i) {
            tranmat.tmx[i] = transformationMatrix[i];
        }
        // Archicad keeps the inverse next to the matrix, to get model coordinates back from projected ones.
        if (!InvertTranmat (tranmat, invtranmat)) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "Invalid parameter: the 3x3 part of transformationMatrix is not invertible.");
        }
    }

    GS::ObjectState sun;
    const bool hasSun = axonometry.Get ("sun", sun);
    if (hasSun) {
        // Checked here, on a copy, so an invalid value changes nothing.
        API_SunAngleSettings checkedSunAngSets {};
        GS::UniString error;
        if (!ApplySunFromObjectState (sun, checkedSunAngSets, error)) {
            return CreateFailedExecutionResult (APIERR_BADPARS, error);
        }
    }

    if (!hasProjectionType && !hasAzimuth && !hasTransformationMatrix && !hasSun) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "Invalid parameter: give at least one of projectionType, azimuth, transformationMatrix and sun in axonometry.");
    }

    const GSErrCode err = ACAPI_CallUndoableCommand ("Set3DProjectionSettingsCommand", [&]() -> GSErrCode {
        API_3DProjectionInfo projectionInfo {};
        GSErrCode err = ACAPI_View_Get3DProjectionSets (&projectionInfo);
        if (err != NoError) {
            return err;
        }

        // A perspective shares its memory with the axonometric parameters, so they are
        // read after switching back to the last axonometry; the values not given come from it.
        if (projectionInfo.isPersp) {
            projectionInfo.isPersp = false;
            bool switchOnlyAxonoOrPersp = true;
            err = ACAPI_View_Change3DProjectionSets (&projectionInfo, &switchOnlyAxonoOrPersp);
            if (err == NoError) {
                err = ACAPI_View_Get3DProjectionSets (&projectionInfo);
            }
            if (err != NoError) {
                return err;
            }
        }

        API_AxonoPars& axono = projectionInfo.u.axono;
        if (hasProjectionType) {
            axono.projMod = projMod;
        }
        if (hasAzimuth) {
            axono.azimuth = azimuth;
        }
        if (hasTransformationMatrix) {
            axono.tranmat = tranmat;
            axono.invtranmat = invtranmat;
        }
        if (hasSun) {
            // Checked above, so this cannot fail.
            GS::UniString error;
            ApplySunFromObjectState (sun, axono.sunAngSets, error);
        }
        return ACAPI_View_Change3DProjectionSets (&projectionInfo, nullptr);
    });

    return err == NoError
        ? CreateSuccessfulExecutionResult ()
        : CreateFailedExecutionResult (err, "Failed to set the 3D projection settings.");
}

GS::ObjectState Set3DProjectionSettingsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState perspective;
    GS::ObjectState axonometry;
    const bool hasPerspective = parameters.Get ("perspective", perspective);
    const bool hasAxonometry = parameters.Get ("axonometry", axonometry);
    if (hasPerspective == hasAxonometry) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "Invalid parameters: give exactly one of perspective and axonometry.");
    }

    return hasPerspective ? SetPerspective (perspective) : SetAxonometry (axonometry);
}
// Both commands mirror API_3DWindowInfo: the pixel size of the 3D window (hSize, vSize) and
// the zoom of its projection (zoomScaleX/Y, zoomDispX/Y). Archicad applies the size only
// when setWindowSize is true and the zoom only when setZoom is true.

static const char* Window3DSettingsSchema = R"({
    "type": "object",
    "properties": {
        "hSize": {
            "type": "integer",
            "description": "The horizontal size of the 3D window in pixels."
        },
        "vSize": {
            "type": "integer",
            "description": "The vertical size of the 3D window in pixels."
        },
        "zoomScaleX": {
            "type": "number",
            "description": "The horizontal zoom scale of the 3D projection."
        },
        "zoomScaleY": {
            "type": "number",
            "description": "The vertical zoom scale of the 3D projection."
        },
        "zoomDispX": {
            "type": "number",
            "description": "The horizontal displacement (pan) of the 3D projection."
        },
        "zoomDispY": {
            "type": "number",
            "description": "The vertical displacement (pan) of the 3D projection."
        }
    },
    "additionalProperties": false,
    "required": [
        "hSize",
        "vSize",
        "zoomScaleX",
        "zoomScaleY",
        "zoomDispX",
        "zoomDispY"
    ]
})";

static GS::ObjectState Create3DWindowSettingsObjectState (const API_3DWindowInfo& windowInfo)
{
    return GS::ObjectState (
        "hSize", static_cast<Int32> (windowInfo.hSize),
        "vSize", static_cast<Int32> (windowInfo.vSize),
        "zoomScaleX", windowInfo.zoomScaleX,
        "zoomScaleY", windowInfo.zoomScaleY,
        "zoomDispX", windowInfo.zoomDispX,
        "zoomDispY", windowInfo.zoomDispY);
}

// Archicad 25 to 30 reset the zoom of a resized 3D window after Set3DWindowSettings has
// answered (#3831): the zoom the command applies again after the resize reads back kept in the
// same call, and the next call reads it reset (the scale fitted to the window). ACAPI_View_Rebuild
// (5b096ff86) or ACAPI_View_Redraw after the resize did not change that (AC30). Tapir does not write the zoom again in a
// later call (Get3DWindowSettings never changes the window); the schema tells to set the zoom in a
// call of its own after a resize, and docs/limits has the row.
static bool SameWindow3DValue (double a, double b)
{
    double scale = std::fabs (a) > std::fabs (b) ? std::fabs (a) : std::fabs (b);
    if (scale < 1.0) {
        scale = 1.0;
    }
    return std::fabs (a - b) <= 1e-6 * scale;
}

Get3DWindowSettingsCommand::Get3DWindowSettingsCommand () :
    CommandBase (CommonSchema::NotUsed)
{}

GS::String Get3DWindowSettingsCommand::GetName () const
{
    return "Get3DWindowSettings";
}

GS::Optional<GS::UniString> Get3DWindowSettingsCommand::GetRawResponseSchema () const
{
    return GS::UniString (Window3DSettingsSchema);
}

GS::ObjectState Get3DWindowSettingsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    API_3DWindowInfo windowInfo {};
    GSErrCode err = ACAPI_View_Get3DWindowSets (&windowInfo);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the 3D window settings.");
    }

    return Create3DWindowSettingsObjectState (windowInfo);
}

Set3DWindowSettingsCommand::Set3DWindowSettingsCommand () :
    CommandBase (CommonSchema::NotUsed)
{}

GS::String Set3DWindowSettingsCommand::GetName () const
{
    return "Set3DWindowSettings";
}

GS::Optional<GS::UniString> Set3DWindowSettingsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "hSize": {
            "type": "integer",
            "description": "The horizontal size of the 3D window in pixels.",
            "minimum": 1,
            "maximum": 32767
        },
        "vSize": {
            "type": "integer",
            "description": "The vertical size of the 3D window in pixels.",
            "minimum": 1,
            "maximum": 32767
        },
        "zoomScaleX": {
            "type": "number",
            "description": "The horizontal zoom scale of the 3D projection.",
            "minimum": 0, "not": {"enum": [0]}
        },
        "zoomScaleY": {
            "type": "number",
            "description": "The vertical zoom scale of the 3D projection.",
            "minimum": 0, "not": {"enum": [0]}
        },
        "zoomDispX": {
            "type": "number",
            "description": "The horizontal displacement (pan) of the 3D projection."
        },
        "zoomDispY": {
            "type": "number",
            "description": "The vertical displacement (pan) of the 3D projection."
        }
    },
    "additionalProperties": false,
    "minProperties": 1,
    "required": []
})";
}

GS::Optional<GS::UniString> Set3DWindowSettingsCommand::GetRawResponseSchema () const
{
    return GS::UniString (Window3DSettingsSchema);
}

GS::ObjectState Set3DWindowSettingsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    // Start from the current settings so every value that is not given is kept.
    API_3DWindowInfo windowInfo {};
    GSErrCode err = ACAPI_View_Get3DWindowSets (&windowInfo);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the current 3D window settings.");
    }
    windowInfo.setWindowSize = false;
    windowInfo.setZoom = false;

    // API_3DWindowInfo keeps the window size in shorts.
    const auto getSize = [&] (const char* name, short& size) -> bool {
        Int32 value = 0;
        if (!parameters.Get (name, value) || value < 1 || value > 32767) {
            return false;
        }
        size = static_cast<short> (value);
        windowInfo.setWindowSize = true;
        return true;
    };
    const auto getZoom = [&] (const char* name, bool mustBePositive, double& zoom) -> bool {
        double value = 0.0;
        if (!parameters.Get (name, value) || (mustBePositive && !(value > 0.0))) {
            return false;
        }
        zoom = value;
        windowInfo.setZoom = true;
        return true;
    };

    if (parameters.Contains ("hSize") && !getSize ("hSize", windowInfo.hSize)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid parameter: hSize must be an integer from 1 to 32767.");
    }
    if (parameters.Contains ("vSize") && !getSize ("vSize", windowInfo.vSize)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid parameter: vSize must be an integer from 1 to 32767.");
    }
    if (parameters.Contains ("zoomScaleX") && !getZoom ("zoomScaleX", true, windowInfo.zoomScaleX)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid parameter: zoomScaleX must be greater than 0.");
    }
    if (parameters.Contains ("zoomScaleY") && !getZoom ("zoomScaleY", true, windowInfo.zoomScaleY)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid parameter: zoomScaleY must be greater than 0.");
    }
    if (parameters.Contains ("zoomDispX") && !getZoom ("zoomDispX", false, windowInfo.zoomDispX)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid parameter: zoomDispX must be a number.");
    }
    if (parameters.Contains ("zoomDispY") && !getZoom ("zoomDispY", false, windowInfo.zoomDispY)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid parameter: zoomDispY must be a number.");
    }

    if (!windowInfo.setWindowSize && !windowInfo.setZoom) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid parameters: give at least one of hSize, vSize, zoomScaleX, zoomScaleY, zoomDispX and zoomDispY.");
    }

    // Archicad resets the zoom of a resized window after the command has answered (see
    // SameWindow3DValue), where no read-back in the call can see it: a call that changes the size and
    // is given a zoom is refused before anything changes, naming the zoom values.
    {
        API_3DWindowInfo current {};
        if (windowInfo.setWindowSize && ACAPI_View_Get3DWindowSets (&current) == NoError &&
            (current.hSize != windowInfo.hSize || current.vSize != windowInfo.vSize)) {
            GS::UniString zoomGiven;
            for (const char* name : { "zoomScaleX", "zoomScaleY", "zoomDispX", "zoomDispY" }) {
                double value = 0.0;
                if (parameters.Get (name, value)) {
                    zoomGiven += GS::UniString::Printf ("%s%s %g", zoomGiven.IsEmpty () ? "" : ", ", name, value);
                }
            }
            if (!zoomGiven.IsEmpty ()) {
                return CreateErrorResponse (APIERR_BADPARS, "Archicad resets the zoom of the 3D window after a resize, once the command has answered, so " + zoomGiven +
                    " would not be kept: set the size, then the zoom in a call of its own. Nothing was changed.");
            }
        }
    }

    // Archicad resets the zoom when it resizes the 3D window: after a size change alone
    // zoomDispX read back as half the new width instead of the value set before (#2470,
    // Archicad 26 and 28). So the size is changed first, and the zoom (the given values,
    // the others as they were before the call) is applied again after it.
    if (windowInfo.setWindowSize) {
        API_3DWindowInfo sizeInfo = windowInfo;
        sizeInfo.setZoom = false;
        err = ACAPI_View_Change3DWindowSets (&sizeInfo);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to set the size of the 3D window.");
        }
        windowInfo.setWindowSize = false;
        windowInfo.setZoom = true;
    }

    err = ACAPI_View_Change3DWindowSets (&windowInfo);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to set the 3D window settings.");
    }

    API_3DWindowInfo newWindowInfo {};
    err = ACAPI_View_Get3DWindowSets (&newWindowInfo);
    if (err != NoError) {
        return CreateErrorResponse (err, "The 3D window settings were changed, but reading them back failed.");
    }

    // Read back every value that was given: one Archicad did not keep is an error, not success.
    GS::Array<GS::UniString> notKept;
    const auto checkSize = [&] (const char* name, short read) {
        Int32 value = 0;
        if (parameters.Get (name, value) && value != read) {
            notKept.Push (GS::UniString::Printf ("%s (set %d, read back %d)", name, static_cast<int> (value), static_cast<int> (read)));
        }
    };
    const auto checkZoom = [&] (const char* name, double read) {
        double value = 0.0;
        if (parameters.Get (name, value) && !SameWindow3DValue (value, read)) {
            notKept.Push (GS::UniString::Printf ("%s (set %g, read back %g)", name, value, read));
        }
    };
    checkSize ("hSize", newWindowInfo.hSize);
    checkSize ("vSize", newWindowInfo.vSize);
    checkZoom ("zoomScaleX", newWindowInfo.zoomScaleX);
    checkZoom ("zoomScaleY", newWindowInfo.zoomScaleY);
    checkZoom ("zoomDispX", newWindowInfo.zoomDispX);
    checkZoom ("zoomDispY", newWindowInfo.zoomDispY);
    if (!notKept.IsEmpty ()) {
        GS::UniString message ("Archicad did not keep these 3D window settings:");
        for (UIndex i = 0; i < notKept.GetSize (); ++i) {
            message += (i == 0 ? " " : ", ") + notKept[i];
        }
        message += ".";
        return CreateErrorResponse (APIERR_GENERAL, message);
    }

    return Create3DWindowSettingsObjectState (newWindowInfo);
}

SetCurrent3DStyleCommand::SetCurrent3DStyleCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String SetCurrent3DStyleCommand::GetName () const
{
    return "SetCurrent3DStyle";
}

GS::Optional<GS::UniString> SetCurrent3DStyleCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "styleName": {
            "type": "string",
            "description": "The name of an existing 3D style, as Get3DStyles returns it.",
            "minLength": 1
        }
    },
    "additionalProperties": false,
    "required": [
        "styleName"
    ]
})";
}

GS::Optional<GS::UniString> SetCurrent3DStyleCommand::GetRawResponseSchema () const
{
    return R"({
    "$ref": "#/ExecutionResult"
})";
}

GS::ObjectState SetCurrent3DStyleCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString styleName;
    if (!parameters.Get ("styleName", styleName) || styleName.IsEmpty ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "styleName is missing or empty.");
    }

    GS::Array<GS::UniString> styles;
    GS::UniString current;
    GSErrCode err = ACAPI_View_Get3DStyleList (&styles, &current);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the 3D styles.");
    }
    if (!styles.Contains (styleName)) {
        return CreateFailedExecutionResult (APIERR_BADNAME, "There is no 3D style with the name '" + styleName + "'.");
    }

    // ACAPI_View_SetCurrent3DStyle is not called: in Archicad 28 and 29 it stops Archicad with the assertion "can't open
    // modification scope inside transaction" whatever it is called from - from this command, inside
    // ACAPI_CallUndoableCommand, and from the main event loop (ACAPI_AddOnAddOnCommunication_CallFromEventLoop),
    // because it runs one of Archicad's commands inside another. It has not been seen working in any Archicad, so the
    // command refuses rather than crash Archicad.
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED,
        "Switching the current 3D style is not available: Archicad's API function for it crashes Archicad.");
}

StoreViewSettingsCommand::StoreViewSettingsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String StoreViewSettingsCommand::GetName () const
{
    return "StoreViewSettings";
}

GS::Optional<GS::UniString> StoreViewSettingsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "action": {
            "type": "string",
            "description": "Store saves the current view settings, Restore puts the stored ones back. Call them in pairs: a second Store before a Restore is refused. Restore does not bring back the zoom or the Partial Structure Display of the window.",
            "enum": [
                "Store",
                "Restore"
            ]
        }
    },
    "additionalProperties": false,
    "required": [
        "action"
    ]
})";
}

GS::Optional<GS::UniString> StoreViewSettingsCommand::GetRawResponseSchema () const
{
    return R"({
    "$ref": "#/ExecutionResult"
})";
}

GS::ObjectState StoreViewSettingsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString action;
    parameters.Get ("action", action);
    if (action != "Store" && action != "Restore") {
        return CreateFailedExecutionResult (APIERR_BADPARS, "action must be Store or Restore.");
    }
    const bool store = (action == "Store");

    const GSErrCode err = ACAPI_View_StoreViewSettings (store);
    if (err == APIERR_BADPARS) {
        return CreateFailedExecutionResult (err, "Store and Restore must be called in pairs, one after the other.");
    }

    return err == NoError
        ? CreateSuccessfulExecutionResult ()
        : CreateFailedExecutionResult (err, store ? "Failed to store the view settings." : "Failed to restore the view settings.");
}
