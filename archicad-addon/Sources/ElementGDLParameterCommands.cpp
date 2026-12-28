#include "ElementGDLParameterCommands.hpp"
#include "CommandCancel.hpp"
#include "MigrationHelper.hpp"
#include "NotificationCommands.hpp"
#include "LibraryCommands.hpp"
#include "GSUnID.hpp"
#include "BuiltInLibrary.hpp"

#ifdef ServerMainVers_2800
#include "GDLParamInterface.hpp"
#endif

#include <cmath>

constexpr const char* ParameterValueFieldName = "value";
constexpr USize MaxStrValueLength = 512;

static Int32 GetLibIndOfElement (const API_Element& apiElement)
{
    switch (GetElemTypeId (apiElement.header)) {
        case API_ObjectID:                return apiElement.object.libInd;
        case API_LampID:                  return apiElement.lamp.libInd;
        case API_WindowID:                return apiElement.window.openingBase.libInd;
        case API_DoorID:                  return apiElement.door.openingBase.libInd;
        case API_SkylightID:              return apiElement.skylight.openingBase.libInd;
        case API_ZoneID:                  return apiElement.zone.libInd;
        case API_LabelID:                 return apiElement.label.u.symbol.libInd;
        case API_DrawingID:               return apiElement.drawing.title.libInd;
        case API_CurtainWallFrameID:      return apiElement.cwFrame.libInd;
        case API_CurtainWallPanelID:      return apiElement.cwPanel.libInd;
        case API_CurtainWallJunctionID:   return apiElement.cwJunction.libInd;
        case API_CurtainWallAccessoryID:  return apiElement.cwAccessory.libInd;
        default:                          return -1;
    }
}

static GS::UniString ConvertAddParIDToString (API_AddParID addParID)
{
    switch (addParID) {
        case APIParT_Integer:			return "Integer";
        case APIParT_Length:			return "Length";
        case APIParT_Angle:				return "Angle";
        case APIParT_RealNum:			return "RealNumber";
        case APIParT_LightSw:			return "LightSwitch";
        case APIParT_ColRGB:			return "RGBColor";
        case APIParT_Intens:			return "Intensity";
        case APIParT_LineTyp:			return "LineType";
        case APIParT_Mater:				return "Material";
        case APIParT_FillPat:			return "FillPattern";
        case APIParT_PenCol:			return "PenColor";
        case APIParT_CString:			return "String";
        case APIParT_Boolean:			return "Boolean";
        case APIParT_Separator:			return "Separator";
        case APIParT_Title:				return "Title";
        case APIParT_BuildingMaterial:	return "BuildingMaterial";
        case APIParT_Profile:			return "Profile";
        case APIParT_Dictionary:		return "Dictionary";
        default:						return "UNKNOWN";
    }
}

static void AddValueInteger (GS::ObjectState& gdlParameterDetails,
                             const API_AddParType& actParam)
{
    if (actParam.typeMod == API_ParSimple) {
        gdlParameterDetails.Add (ParameterValueFieldName, static_cast<Int32> (actParam.value.real));
    } else {
        const auto& arrayValueItemAdder = gdlParameterDetails.AddList<Int32> (ParameterValueFieldName);
        Int32 arrayIndex = 0;
        for (Int32 i1 = 1; i1 <= actParam.dim1; i1++) {
            for (Int32 i2 = 1; i2 <= actParam.dim2; i2++) {
                arrayValueItemAdder (static_cast<Int32> (((double*) *actParam.value.array)[arrayIndex++]));
            }
        }
    }
}

static void AddValueDouble (GS::ObjectState& gdlParameterDetails,
                            const API_AddParType& actParam)
{
    if (actParam.typeMod == API_ParSimple) {
        gdlParameterDetails.Add (ParameterValueFieldName, actParam.value.real);
    } else {
        const auto& arrayValueItemAdder = gdlParameterDetails.AddList<double> (ParameterValueFieldName);
        Int32 arrayIndex = 0;
        for (Int32 i1 = 1; i1 <= actParam.dim1; i1++) {
            for (Int32 i2 = 1; i2 <= actParam.dim2; i2++) {
                arrayValueItemAdder (((double*) *actParam.value.array)[arrayIndex++]);
            }
        }
    }
}

template<typename T>
static void AddValueTrueFalseOptions (GS::ObjectState& gdlParameterDetails,
                                      const API_AddParType& actParam,
                                      T optionTrue,
                                      T optionFalse)
{
    if (actParam.typeMod == API_ParSimple) {
        gdlParameterDetails.Add (ParameterValueFieldName, static_cast<Int32> (actParam.value.real) == 0 ? optionFalse : optionTrue);
    } else {
        const auto& arrayValueItemAdder = gdlParameterDetails.AddList<T> (ParameterValueFieldName);
        Int32 arrayIndex = 0;
        for (Int32 i1 = 1; i1 <= actParam.dim1; i1++) {
            for (Int32 i2 = 1; i2 <= actParam.dim2; i2++) {
                arrayValueItemAdder (static_cast<Int32> (((double*) *actParam.value.array)[arrayIndex++]) == 0 ? optionFalse : optionTrue);
            }
        }
    }
}

static void AddValueOnOff (GS::ObjectState& gdlParameterDetails,
                           const API_AddParType& actParam)
{
    AddValueTrueFalseOptions (gdlParameterDetails, actParam, GS::String ("On"), GS::String ("Off"));
}

static void AddValueBool (GS::ObjectState& gdlParameterDetails,
                          const API_AddParType& actParam)
{
    AddValueTrueFalseOptions (gdlParameterDetails, actParam, true, false);
}

static void AddValueString (GS::ObjectState& gdlParameterDetails,
                            const API_AddParType& actParam)
{
    if (actParam.typeMod == API_ParSimple) {
        gdlParameterDetails.Add (ParameterValueFieldName, GS::UniString (actParam.value.uStr));
    } else {
        const auto& arrayValueItemAdder = gdlParameterDetails.AddList<GS::UniString> (ParameterValueFieldName);
        Int32 arrayIndex = 0;
        for (Int32 i1 = 1; i1 <= actParam.dim1; i1++) {
            for (Int32 i2 = 1; i2 <= actParam.dim2; i2++) {
                GS::uchar_t* uValueStr = (reinterpret_cast<GS::uchar_t*>(*actParam.value.array)) + arrayIndex;
                arrayIndex += GS::ucslen32 (uValueStr) + 1;
                arrayValueItemAdder (GS::UniString (uValueStr));
            }
        }
    }
}

// API_AddParType.arrayDescriptions (per-array-item text labels, e.g. naming each row of a table
// parameter) was never read before - walks it the same way AddValueString walks value.array:
// a GSHandle of consecutive null-terminated UTF-16 strings, one per array element.
static void AddArrayItemDescriptions (GS::ObjectState& gdlParameterDetails,
                                      const API_AddParType& actParam)
{
    if (actParam.typeMod != API_ParArray || actParam.arrayDescriptions == nullptr) {
        return;
    }

    const auto& itemDescriptionAdder = gdlParameterDetails.AddList<GS::UniString> ("itemDescriptions");
    Int32 descIndex = 0;
    for (Int32 i1 = 1; i1 <= actParam.dim1; i1++) {
        for (Int32 i2 = 1; i2 <= actParam.dim2; i2++) {
            GS::uchar_t* uDescStr = (reinterpret_cast<GS::uchar_t*> (*actParam.arrayDescriptions)) + descIndex;
            descIndex += GS::ucslen32 (uDescStr) + 1;
            itemDescriptionAdder (GS::UniString (uDescStr));
        }
    }
}

// The array dimensions, the value, the per-item descriptions of an array and the value
// description of a parameter, as both GetGDLParametersOfElements and
// GetMarkerParametersOfElements report them.
static void AddValueAndDescriptions (GS::ObjectState& gdlParameterDetails,
                                     const API_AddParType& actParam)
{
    if (actParam.typeMod == API_ParArray) {
        gdlParameterDetails.Add ("dimension1", actParam.dim1);
        gdlParameterDetails.Add ("dimension2", actParam.dim2);
    }

    switch (actParam.typeID) {
        case APIParT_Integer:
        case APIParT_PenCol:
        case APIParT_LineTyp:
        case APIParT_Mater:
        case APIParT_FillPat:
        case APIParT_BuildingMaterial:
        case APIParT_Profile:
            AddValueInteger (gdlParameterDetails, actParam);
            break;
        case APIParT_ColRGB:
        case APIParT_Intens:
        case APIParT_Length:
        case APIParT_RealNum:
        case APIParT_Angle:
            AddValueDouble (gdlParameterDetails, actParam);
            break;
        case APIParT_LightSw:
            AddValueOnOff (gdlParameterDetails, actParam);
            break;
        case APIParT_Boolean:
            AddValueBool (gdlParameterDetails, actParam);
            break;
        case APIParT_CString:
        case APIParT_Title:
            AddValueString (gdlParameterDetails, actParam);
            break;
        default:
        case APIParT_Dictionary:
            // Not supported by the Archicad API yet
            break;
    }

    AddArrayItemDescriptions (gdlParameterDetails, actParam);

    GS::UniString valueDescription (actParam.valueDescription);
    if (!valueDescription.IsEmpty ()) {
        gdlParameterDetails.Add ("valueDescription", valueDescription);
    }
}

static void AddParameterFlags (GS::ObjectState& gdlParameterDetails,
                               const API_AddParType& actParam)
{
    const auto& flags = gdlParameterDetails.AddList<GS::UniString> ("flags");
    if (actParam.flags & API_ParFlg_Hidden) {
        flags ("Hidden");
    }
    if (actParam.flags & API_ParFlg_SHidden) {
        flags ("HiddenFromScript");
    }
    if (actParam.flags & API_ParFlg_Disabled) {
        flags ("Disabled");
    }
    if (actParam.flags & API_ParFlg_Child) {
        flags ("Child");
    }
    if (actParam.flags & API_ParFlg_Unique) {
        flags ("Unique");
    }
    if (actParam.flags & API_ParFlg_Fixed) {
        flags ("Fixed");
    }
    if (actParam.flags & API_ParFlg_BoldName) {
        flags ("BoldName");
    }
    if (actParam.flags & API_ParFlg_Open) {
        flags ("Open");
    }
}

static bool SetParamValueInteger (API_ChangeParamType& changeParam,
                                  const GS::ObjectState& parameterDetails)
{
    Int32 value;
    if (parameterDetails.Get (ParameterValueFieldName, value)) {
        changeParam.realValue = value;
        return true;
    }
    return false;
}

static bool SetParamValueDouble (API_ChangeParamType& changeParam,
                                 const GS::ObjectState& parameterDetails)
{
    double value;
    if (parameterDetails.Get (ParameterValueFieldName, value)) {
        changeParam.realValue = value;
        return true;
    }
    return false;
}

// ACAPI_LibraryPart_ChangeAParameter takes the value of an Angle parameter in degrees, while
// the parameter list (GetGDLParametersOfElements, the marker commands) holds it in radians,
// like every other angle of the API. The commands take radians, so a value read can be
// written back unchanged (issue #1401).
static double ToChangeParamRealValue (API_AddParID typeID, double value)
{
    constexpr double DegreesPerRadian = 180.0 / 3.14159265358979323846;
    return typeID == APIParT_Angle ? value * DegreesPerRadian : value;
}

static bool SetParamValueOnOff (API_ChangeParamType& changeParam,
                                const GS::ObjectState& parameterDetails)
{
    GS::String value;
    if (parameterDetails.Get (ParameterValueFieldName, value)) {
        changeParam.realValue = (value == "Off" ? 0 : 1);
        return true;
    }
    return false;
}

static bool SetParamValueBool (API_ChangeParamType& changeParam,
                               const GS::ObjectState& parameterDetails)
{
    bool value;
    if (parameterDetails.Get (ParameterValueFieldName, value)) {
        changeParam.realValue = (value ? 1 : 0);
        return true;
    }
    return false;
}

static const API_AddParType* FindParameterByName (const API_GetParamsType& getParams, const char* name)
{
    const GSSize nParams = BMGetHandleSize ((GSHandle) getParams.params) / sizeof (API_AddParType);
    for (GSIndex ii = 0; ii < nParams; ++ii) {
        const API_AddParType& actParam = (*getParams.params)[ii];
        if (actParam.typeID != APIParT_Separator && CHCompareCStrings (actParam.name, name) == 0) {
            return &actParam;
        }
    }
    return nullptr;
}

constexpr double SizeTolerance = 1e-6;

// A or B as the parameter list holds it, in metres.
static GS::Optional<double> GetSizeParameter (const API_GetParamsType& getParams, const char* name)
{
    const API_AddParType* param = FindParameterByName (getParams, name);
    if (param == nullptr || param->typeMod != API_ParSimple) {
        return {};
    }
    return param->value.real;
}

// API_ObjectType.xRatio/yRatio hold the placed size itself only when useXYFixSize is on; otherwise
// they hold the size divided by the library part's own A/B (as documented). The parameter
// interface uses that stored unit for getParams.a/b and for a written A or B, while the parameter
// list and whatever the Parameter Script sets are in metres. The ratio of getParams.a/b to the
// parameter list's A/B right after ACAPI_LibraryPart_OpenParameters converts between the two.
// With useXYFixSize on both are metres, so the scale is only taken with it off. A degenerate
// scale is no scale, which leaves getParams.a/b and the written values as they are.
static GS::Optional<double> GetStoredSizeScale (double storedSize, const GS::Optional<double>& size)
{
    if (!size.HasValue () || std::abs (*size) < SizeTolerance || std::abs (storedSize) < SizeTolerance) {
        return {};
    }
    const double scale = storedSize / *size;
    if (!std::isfinite (scale)) {
        return {};
    }
    return scale;
}

// A or B in the stored unit; getParams.a/b as they are when there is no scale to convert with.
static double ToStoredSize (double storedSize, const GS::Optional<double>& size, const GS::Optional<double>& scale)
{
    if (!size.HasValue () || !scale.HasValue ()) {
        return storedSize;
    }
    return *size * *scale;
}

// Retrieving a list of numbers via ObjectState::Get<GS::Array<double>> does not convert integer items
// (their bit pattern is reinterpreted as double), so numbers are collected item by item instead.
class NumberArrayValueCollector : public GS::ObjectState::Processor
{
public:
    virtual void IntFound (const GS::String&, Int64 value) override
    {
        AddNumber (static_cast<double> (value));
    }

    virtual void UIntFound (const GS::String&, UInt64 value) override
    {
        AddNumber (static_cast<double> (value));
    }

    virtual void RealFound (const GS::String&, double value) override
    {
        AddNumber (value);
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
        ++depth;
        if (depth > 2) {
            failed = true;
        } else if (depth == 2) {
            rows.Push (GS::Array<double> ());
        }
    }

    virtual void ListExited (const GS::String&) override
    {
        --depth;
    }

    bool GetCollectedValues (GS::Array<double>& outFlatValues, Int32& outDim1, Int32& outDim2) const
    {
        if (failed || (!rows.IsEmpty () && !flatValues.IsEmpty ())) {
            return false;
        }
        if (!rows.IsEmpty ()) {
            outDim1 = static_cast<Int32> (rows.GetSize ());
            outDim2 = static_cast<Int32> (rows[0].GetSize ());
            if (outDim2 == 0) {
                return false;
            }
            for (const GS::Array<double>& row : rows) {
                if (static_cast<Int32> (row.GetSize ()) != outDim2) {
                    return false;
                }
                for (double value : row) {
                    outFlatValues.Push (value);
                }
            }
            return true;
        }
        if (!flatValues.IsEmpty ()) {
            outDim1 = static_cast<Int32> (flatValues.GetSize ());
            outDim2 = 1;
            outFlatValues = flatValues;
            return true;
        }
        return false;
    }

private:
    void AddNumber (double value)
    {
        if (depth == 1) {
            flatValues.Push (value);
        } else if (depth == 2) {
            rows.GetLast ().Push (value);
        } else {
            failed = true;
        }
    }

    GS::Array<double> flatValues;
    GS::Array<GS::Array<double>> rows;
    Int32 depth = 0;
    bool failed = false;
};

static bool GetNumberArrayValueField (const GS::ObjectState& parameter, GS::Array<double>& flatValues, Int32& dim1, Int32& dim2)
{
    if (!parameter.IsList (ParameterValueFieldName)) {
        return false;
    }
    NumberArrayValueCollector collector;
    parameter.Enumerate (ParameterValueFieldName, collector);
    return collector.GetCollectedValues (flatValues, dim1, dim2);
}

template<typename T>
static bool GetArrayValueField (const GS::ObjectState& parameter, GS::Array<T>& flatValues, Int32& dim1, Int32& dim2)
{
    GS::Array<GS::Array<T>> valuesIn2D;
    if (parameter.Get (ParameterValueFieldName, valuesIn2D)) {
        dim1 = static_cast<Int32> (valuesIn2D.GetSize ());
        if (dim1 == 0) {
            return false;
        }
        dim2 = static_cast<Int32> (valuesIn2D[0].GetSize ());
        if (dim2 == 0) {
            return false;
        }
        for (const GS::Array<T>& row : valuesIn2D) {
            if (static_cast<Int32> (row.GetSize ()) != dim2) {
                return false;
            }
            for (const T& value : row) {
                flatValues.Push (value);
            }
        }
        return true;
    }

    GS::Array<T> valuesIn1D;
    if (parameter.Get (ParameterValueFieldName, valuesIn1D)) {
        dim1 = static_cast<Int32> (valuesIn1D.GetSize ());
        if (dim1 == 0) {
            return false;
        }
        dim2 = 1;
        flatValues = valuesIn1D;
        return true;
    }

    return false;
}

// On a curtain wall frame these parameters mirror the frame's contour (a1, a2, b1, b2, the
// frameContour of GetDetailsOfElements), which Archicad derives from the frame's own settings:
// ACAPI_LibraryPart_ChangeAParameter and ACAPI_Element_Change accept a written value, but
// Archicad re-derives it from the contour, so nothing changes. They are rejected up front
// instead of reporting a change that did not happen.
static bool IsMirroredCurtainWallFrameSizeParameter (const char* name)
{
    static const char* const MirroredNames[] = { "A", "B", "ac_frameWidth", "ac_frameDepth" };
    for (const char* mirroredName : MirroredNames) {
        if (CHCompareCStrings (name, mirroredName) == 0) {
            return true;
        }
    }
    return false;
}

static bool SetParamValueString (API_ChangeParamType& changeParam,
                                 const GS::ObjectState& parameterDetails)
{
    GS::UniString value;
    if (parameterDetails.Get (ParameterValueFieldName, value)) {
        // MaxStrValueLength characters plus the terminating zero did not fit in the buffer,
        // a value of exactly that length wrote one character past its end.
        static GS::uchar_t strValuePtr[MaxStrValueLength];
        GS::ucscpy (strValuePtr, value.ToUStr (0, GS::Min (value.GetLength (), MaxStrValueLength - 1)).Get ());

        changeParam.uStrValue = strValuePtr;
        return true;
    }
    return false;
}

// The components of a railing that GetSubelementsOfHierarchicalElements lists (posts, rails,
// balusters, panels ...). The DevKit documents no parameter session for them:
// ACAPI_LibraryPart_OpenParameters fails on them (#2572), so their parameters are read from
// their own element memo instead.
static bool IsRailingComponentType (API_ElemTypeID typeId)
{
    switch (typeId) {
        case API_RailingToprailID:
        case API_RailingHandrailID:
        case API_RailingRailID:
        case API_RailingPostID:
        case API_RailingInnerPostID:
        case API_RailingBalusterID:
        case API_RailingPanelID:
        case API_RailingSegmentID:
        case API_RailingNodeID:
        case API_RailingBalusterSetID:
        case API_RailingPatternID:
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

// The parameterNames input of GetGDLParametersOfElements: when given, only the parameters named
// in it are returned (#2948); nullptr means all of them. GDL parameter names are case-insensitive.
static bool IsRequestedParameter (const GS::Array<GS::UniString>* parameterNames, const char* name)
{
    if (parameterNames == nullptr) {
        return true;
    }

    const GS::UniString nameStr (name);
    for (const GS::UniString& requestedName : *parameterNames) {
        if (requestedName.Compare (nameStr, CaseInsensitive) == GS::UniString::Equal) {
            return true;
        }
    }
    return false;
}

// The parameters of a railing component, from the APIMemoMask_AddPars memo of the component
// itself. Without a parameter session nothing reports locks or the Parameter Script's possible
// values, so isLocked is false and possibleValues is left out. Returns false when the component
// has no parameters there.
static bool AddMemoParametersOfRailingComponent (const API_Guid& elemGuid, const GS::Array<GS::UniString>* parameterNames, GS::ObjectState& gdlParameters)
{
    API_ElementMemo memo = {};
    const GS::OnExit memoGuard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (ACAPI_Element_GetMemo (elemGuid, &memo, APIMemoMask_AddPars) != NoError || memo.params == nullptr) {
        return false;
    }

    const GSSize nParams = BMGetHandleSize ((GSHandle) memo.params) / sizeof (API_AddParType);
    if (nParams == 0) {
        return false;
    }

    const auto& parameterListAdder = gdlParameters.AddList<GS::ObjectState> ("parameters");
    for (GSIndex ii = 0; ii < nParams; ++ii) {
        const API_AddParType& actParam = (*memo.params)[ii];
        if (actParam.typeID == APIParT_Separator || !IsRequestedParameter (parameterNames, actParam.name)) {
            continue;
        }

        GS::ObjectState gdlParameterDetails;
        gdlParameterDetails.Add ("name", actParam.name);
        gdlParameterDetails.Add ("displayName", GS::UniString (actParam.uDescname));
        gdlParameterDetails.Add ("index", actParam.index);
        gdlParameterDetails.Add ("type", ConvertAddParIDToString (actParam.typeID));
        AddValueAndDescriptions (gdlParameterDetails, actParam);
        gdlParameterDetails.Add ("isLocked", false);
        AddParameterFlags (gdlParameterDetails, actParam);
        parameterListAdder (gdlParameterDetails);
    }
    return true;
}

GetGDLParametersOfElementsCommand::GetGDLParametersOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetGDLParametersOfElementsCommand::GetName () const
{
    return "GetGDLParametersOfElements";
}

GS::Optional<GS::UniString> GetGDLParametersOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "elements": {
            "$ref": "#/Elements"
        },
        "parameterNames": {
            "type": "array",
            "description": "Optional. Only the parameters with these GDL variable names are returned (case-insensitive), in the order of the library part. A name the element's library part does not have is left out. All parameters are returned when it is not given.",
            "items": {
                "type": "string"
            }
        },
        "includePossibleValues": {
            "type": "boolean",
            "description": "Optional, true by default. When false, possibleValues (the value lists of the Parameter Script, e.g. every installed font for a font parameter) is left out of the answer, which makes it much smaller."
        }
    },
    "additionalProperties": false,
    "required": [
        "elements"
    ]
})";
}

GS::Optional<GS::UniString> GetGDLParametersOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "gdlParametersOfElements": {
            "type": "array",
            "description": "The GDL parameters of elements, one item for each element of the input, in the same order; an error for an element whose parameters cannot be read.",
            "items": {
                "$ref": "#/GDLParameterListOrError"
            }
        },
        "cancelled": {
            "$ref": "#/CancelledFlag"
        }
    },
    "additionalProperties": false,
    "required": [
        "gdlParametersOfElements"
    ]
})";
}

GS::ObjectState	GetGDLParametersOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::Array<GS::UniString> requestedNames;
    const bool hasParameterNames = parameters.Get ("parameterNames", requestedNames);
    const GS::Array<GS::UniString>* parameterNames = hasParameterNames ? &requestedNames : nullptr;

    bool includePossibleValues = true;
    parameters.Get ("includePossibleValues", includePossibleValues);

    GS::ObjectState response;
    const auto& elemGdlParameterListAdder = response.AddList<GS::ObjectState> ("gdlParametersOfElements");

    CommandProgress progress ("GDL parameters", static_cast<UInt32> (elements.GetSize ()));
    UInt32 done = 0;
    for (const GS::ObjectState& element : elements) {
        if (!progress.Step (done++)) {
            break;
        }
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            elemGdlParameterListAdder (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_ParamOwnerType paramOwner = {};
        paramOwner.libInd = -1;
        paramOwner.guid = GetGuidFromObjectState (*elementId);

        API_Element apiElement = {};
        apiElement.header.guid = paramOwner.guid;
        GSErrCode err = ACAPI_Element_Get (&apiElement);
        if (err != NoError) {
            const GS::UniString errorMsg = GS::UniString::Printf ("Not found element with guid %T!", APIGuidToString (paramOwner.guid).ToPrintf ());
            elemGdlParameterListAdder (CreateErrorResponse (err, errorMsg));
            continue;
        }

#ifdef ServerMainVers_2600
        paramOwner.type = apiElement.header.type;
#else
        paramOwner.typeID = apiElement.header.typeID;
#endif

        API_GetParamsType getParams = {};
        err = ACAPI_LibraryPart_OpenParameters (&paramOwner);
        if (err == NoError) {
            err = ACAPI_LibraryPart_GetActParameters (&getParams);
            if (err != NoError) {
                ACAPI_LibraryPart_CloseParameters ();
            }
        }

        if (err != NoError && IsRailingComponentType (GetElemTypeId (apiElement.header))) {
            GS::ObjectState gdlParameters;
            if (AddMemoParametersOfRailingComponent (paramOwner.guid, parameterNames, gdlParameters)) {
                elemGdlParameterListAdder (gdlParameters);
            } else {
                const GS::UniString errorMsg = GS::UniString::Printf ("Archicad gives no GDL parameters for the railing component with guid %T: neither a parameter session nor its element memo has them.", APIGuidToString (paramOwner.guid).ToPrintf ());
                elemGdlParameterListAdder (CreateErrorResponse (err, errorMsg));
            }
            continue;
        }

        if (err != NoError) {
            const GS::UniString errorMsg = GS::UniString::Printf ("Failed to get parameters of element with guid %T!", APIGuidToString (paramOwner.guid).ToPrintf ());
            elemGdlParameterListAdder (CreateErrorResponse (err, errorMsg));
            continue;
        }

        const Int32 libInd = GetLibIndOfElement (apiElement);

        // The library part's own parameter list, for the display names. Its handle is the
        // caller's to dispose of (ACAPI_LibraryPart_GetParams remarks in ACAPinc.h), and it is
        // left unset when the call fails (e.g. no library part, libInd -1), so it is checked.
        double a = 0.0;
        double b = 0.0;
        Int32 addParNum = 0;
        API_AddParType** addPars = nullptr;
        if (ACAPI_LibraryPart_GetParams (libInd, &a, &b, &addParNum, &addPars) != NoError) {
            addPars = nullptr;
        }
        const GSSize nLibPartParams = addPars != nullptr ? BMGetHandleSize ((GSHandle) addPars) / sizeof (API_AddParType) : 0;

        const GSSize nParams = BMGetHandleSize ((GSHandle) getParams.params) / sizeof (API_AddParType);
        GS::ObjectState gdlParameters;
        const auto& parameterListAdder = gdlParameters.AddList<GS::ObjectState> ("parameters");
        for (GSIndex ii = 0; ii < nParams; ++ii) {
            const API_AddParType& actParam = (*getParams.params)[ii];
            const API_AddParType& actLibPartParam = ii < nLibPartParams ? (*addPars)[ii] : actParam;

            if (actParam.typeID == APIParT_Separator || !IsRequestedParameter (parameterNames, actParam.name)) {
                continue;
            }

            API_GetParamValuesType getValues = {};
            getValues.index = actParam.index;
            ACAPI_LibraryPart_GetParamValues (&getValues);

            GS::ObjectState gdlParameterDetails;
            gdlParameterDetails.Add ("name", actParam.name);
            gdlParameterDetails.Add ("displayName", GS::UniString (actLibPartParam.uDescname));
            gdlParameterDetails.Add ("index", actParam.index);
            gdlParameterDetails.Add ("type", ConvertAddParIDToString (actParam.typeID));
            AddValueAndDescriptions (gdlParameterDetails, actParam);

            gdlParameterDetails.Add ("isLocked", getValues.locked);

            AddParameterFlags (gdlParameterDetails, actParam);

            if (getValues.nVals > 0) {
                if (actParam.typeID == APIParT_PenCol && getValues.nVals == 255) {
                    BMhFree ((GSHandle)getValues.realValues);
                } else if (!includePossibleValues) {
                    // The lists are read anyway (isLocked comes from the same call), so they are freed here.
                    if (getValues.uStrValues != nullptr) {
                        BMhFree ((GSHandle)getValues.uStrValues);
                    }
                    if (getValues.realValues != nullptr) {
                        BMhFree ((GSHandle)getValues.realValues);
                    }
                    gdlParameterDetails.Add ("canHaveCustomValue", getValues.custom);
                } else {
                    if (getValues.uStrValues != nullptr) {
                        const auto& possibleValues = gdlParameterDetails.AddList<GS::UniString> ("possibleValues");
                        GS::uchar_t *strPos = *getValues.uStrValues;
                        for (GSIndex valIdx = 0; valIdx < getValues.nVals; ++valIdx) {
                            GS::UniString tmpUStr (strPos);
                            possibleValues (tmpUStr);
                            strPos += GS::ucslen (strPos) + 1;
                        }
                        BMhFree ((GSHandle)getValues.uStrValues);
                    } else if (getValues.realValues != nullptr) {
                        const auto& possibleValues = gdlParameterDetails.AddList<GS::ObjectState> ("possibleValues");
                        for (GSIndex valIdx = 0; valIdx < getValues.nVals; ++valIdx) {
                            const auto& possibleValue = (*getValues.realValues)[valIdx];
                             GS::ObjectState os;
                            if (possibleValue.flags) {
                                if (possibleValue.flags == APIVLVal_LowerLimit) {
                                    os = GS::ObjectState ("value", possibleValue.lowerLimit, "flag", "GreaterThan");
                                } else if (possibleValue.flags & APIVLVal_LowerEqual) {
                                    os = GS::ObjectState ("value", possibleValue.lowerLimit, "flag", "GreaterThanOrEqual");
                                } else if (possibleValue.flags == APIVLVal_UpperLimit) {
                                    os = GS::ObjectState ("value", possibleValue.upperLimit, "flag", "LessThan");
                                } else if (possibleValue.flags & APIVLVal_UpperEqual) {
                                    os = GS::ObjectState ("value", possibleValue.upperLimit, "flag", "LessThanOrEqual");
                                } else if (possibleValue.flags == APIVLVal_Step) {
                                    // Previously two separate `os = GS::ObjectState (...)` assignments here -
                                    // the second silently clobbered the first, so stepBeg was always lost and
                                    // only stepVal (mislabeled "StepValue") ever reached the caller.
                                    os = GS::ObjectState ("flag", GS::UniString ("Step"));
                                    os.Add ("stepBegin", possibleValue.stepBeg);
                                    os.Add ("stepValue", possibleValue.stepVal);
                                }
                            } else {
                                os = GS::ObjectState ("value", possibleValue.value);
                            }
                            GS::UniString valueDescription (possibleValue.valueDescription);
                            if (!valueDescription.IsEmpty ()) {
                                os.Add ("description", valueDescription);
                            }
                            possibleValues (os);
                        }
                        BMhFree ((GSHandle)getValues.realValues);
                    }
                    gdlParameterDetails.Add ("canHaveCustomValue", getValues.custom);
                }
            }

            parameterListAdder (gdlParameterDetails);
        }
        elemGdlParameterListAdder (gdlParameters);
        // The parameter session opened above stayed open before (only SetGDLParametersOfElements
        // closed its own); the API pairs every ACAPI_LibraryPart_OpenParameters with a close.
        ACAPI_LibraryPart_CloseParameters ();
        ACAPI_DisposeAddParHdl (&getParams.params);
        ACAPI_DisposeAddParHdl (&addPars);
    }

    AddCancelledField (response, progress);
    return response;
}

// The parameter list is read again after every write, because the Parameter Script may have
// changed other parameters with it. The read used to go unchecked: when it fails, getParams.params
// stays empty and the element would be changed with no parameters at all, so it is an error.
static GSErrCode ReadParametersAgain (API_GetParamsType& getParams, const API_Guid& elemGuid, GS::UniString& errMessage)
{
    ACAPI_DisposeAddParHdl (&getParams.params);
    const GSErrCode err = ACAPI_LibraryPart_GetActParameters (&getParams);
    if (err != NoError) {
        errMessage = GS::UniString::Printf ("Failed to read back the GDL parameters of element with guid %T after a write (ACAPI_LibraryPart_GetActParameters)", APIGuidToString (elemGuid).ToPrintf ());
    }
    return err;
}

// Every parameter write ends in one ACAPI_Element_Change, which refuses an element Archicad does
// not let the user edit either - on a hidden or locked layer, locked with Edit > Locking, or in Teamwork not
// reserved by the user - with a bare error code, whatever the parameter (the one non-editable
// element of TestProject.pla answers every change with -2130312912, in SetDetailsOfElements too).
// The reason is reported next to the code, the way DeleteElements does, so the caller does not
// take the refusal for an invalid parameter or value.
static GS::UniString GetElementChangeFailureMessage (GSErrCode err, const API_Elem_Head& elemHead)
{
    const GS::UniString guidString = APIGuidToString (elemHead.guid);
    const GS::UniString refusal = DescribeElementEditRefusal (err, elemHead);
    if (!refusal.IsEmpty ()) {
        return GS::UniString::Printf ("The parameters of element with guid %T were not changed, because %T", guidString.ToPrintf (), refusal.ToPrintf ());
    }

    return GS::UniString::Printf ("The parameters of element with guid %T were set, but Archicad refused to change the element with them (ACAPI_Element_Change failed)", guidString.ToPrintf ());
}

// The largest difference two real parameter values may have to count as the same: 1e-7 of the
// larger of them, and at least 1e-7 (in metres for a length, radians for an angle).
static double GetRealParameterTolerance (double value1, double value2)
{
    return 1e-7 * GS::Max (1.0, GS::Max (std::abs (value1), std::abs (value2)));
}

static bool IsSameRealParameterValue (double value1, double value2)
{
    return std::abs (value1 - value2) <= GetRealParameterTolerance (value1, value2);
}

// Whether two parameter lists hold the same value for a parameter of the same name, type and shape.
// Types without a value that can be written (separators, titles, dictionaries) count as the same.
bool IsSameParameterValue (const API_AddParType& param1, const API_AddParType& param2)
{
    if (param1.typeID != param2.typeID || param1.typeMod != param2.typeMod) {
        return false;
    }
    if (param1.typeID == APIParT_Separator || param1.typeID == APIParT_Title || param1.typeID == APIParT_Dictionary) {
        return true;
    }

    const bool isString = (param1.typeID == APIParT_CString);
    if (param1.typeMod == API_ParSimple) {
        if (isString) {
            return GS::UniString (param1.value.uStr) == GS::UniString (param2.value.uStr);
        }
        return IsSameRealParameterValue (param1.value.real, param2.value.real);
    }

    if (param1.dim1 != param2.dim1 || param1.dim2 != param2.dim2) {
        return false;
    }
    if (param1.value.array == nullptr || param2.value.array == nullptr) {
        return param1.value.array == param2.value.array;
    }
    Int32 itemIndex = 0;
    Int32 strPos1 = 0;
    Int32 strPos2 = 0;
    for (Int32 i1 = 1; i1 <= param1.dim1; ++i1) {
        for (Int32 i2 = 1; i2 <= param1.dim2; ++i2) {
            if (isString) {
                // The same walk as AddValueString: consecutive null-terminated strings.
                const GS::uchar_t* valueStr1 = (reinterpret_cast<GS::uchar_t*> (*param1.value.array)) + strPos1;
                const GS::uchar_t* valueStr2 = (reinterpret_cast<GS::uchar_t*> (*param2.value.array)) + strPos2;
                strPos1 += GS::ucslen32 (valueStr1) + 1;
                strPos2 += GS::ucslen32 (valueStr2) + 1;
                if (GS::UniString (valueStr1) != GS::UniString (valueStr2)) {
                    return false;
                }
            } else {
                const double value1 = ((double*) *param1.value.array)[itemIndex];
                const double value2 = ((double*) *param2.value.array)[itemIndex];
                ++itemIndex;
                if (!IsSameRealParameterValue (value1, value2)) {
                    return false;
                }
            }
        }
    }
    return true;
}

// The names of `names`, separated by ", ", whose value in `after` (read back after a change) is
// missing or not the one in `written`. Empty when every value was kept.
static GS::UniString GetNotKeptParameterNames (const API_GetParamsType& written, const API_GetParamsType& after, const GS::Array<GS::String>& names)
{
    GS::UniString notKeptNames;
    for (const GS::String& name : names) {
        const API_AddParType* writtenParam = FindParameterByName (written, name.ToCStr ());
        const API_AddParType* readParam = FindParameterByName (after, name.ToCStr ());
        if (writtenParam == nullptr || readParam == nullptr || !IsSameParameterValue (*writtenParam, *readParam)) {
            if (!notKeptNames.IsEmpty ()) {
                notKeptNames.Append (", ");
            }
            notKeptNames.Append (GS::UniString (name.ToCStr ()));
        }
    }
    return notKeptNames;
}

// Whether a given number is kept, compared the way GetGDLParametersOfElements reads the value:
// integers as integers, booleans and light switches as on/off, the rest as real numbers.
static bool IsGivenNumberKept (API_AddParID typeID, double kept, double given)
{
    switch (typeID) {
        case APIParT_Integer:
        case APIParT_PenCol:
        case APIParT_LineTyp:
        case APIParT_Mater:
        case APIParT_FillPat:
        case APIParT_BuildingMaterial:
        case APIParT_Profile:
            return static_cast<Int32> (kept) == static_cast<Int32> (given);
        case APIParT_LightSw:
        case APIParT_Boolean:
            return (static_cast<Int32> (kept) == 0) == (static_cast<Int32> (given) == 0);
        default:
            return IsSameRealParameterValue (kept, given);
    }
}

// A given string as it can be read back: cut to MaxStrValueLength - 1 characters, as
// SetParamValueString and ApplyArrayParameterChanges cut it, and a simple value further to
// API_UAddParStrLen - 1, because API_AddParType::value.uStr holds no more (array items have no
// such limit).
static GS::UniString ToWrittenString (const GS::UniString& given, USize maxLength = MaxStrValueLength)
{
    return GS::UniString (given.ToUStr (0, GS::Min (given.GetLength (), maxLength - 1)).Get ());
}

// A parameter value: one item with dim1 = dim2 = 0, or the items of an array in the order
// GetGDLParametersOfElements reports them (and ApplyArrayParameterChanges writes them).
using GDLParameterValue = SetGDLParametersOfElementsCommand::ArrayParameterChange;

static bool IsStringParameterType (API_AddParID typeID)
{
    return typeID == APIParT_CString || typeID == APIParT_Title;
}

// The value a parameter holds: all of it, or only the array item at itemIndex (counted the way
// GetGDLParametersOfElements lists the items), which is then one item.
static GDLParameterValue GetParameterValue (const API_AddParType& param, const GS::Optional<UIndex>& itemIndex = {})
{
    GDLParameterValue value;
    value.name = param.name;
    value.typeID = param.typeID;
    const bool isString = IsStringParameterType (param.typeID);
    if (param.typeMod != API_ParArray) {
        if (isString) {
            value.stringValues.Push (GS::UniString (param.value.uStr));
        } else {
            value.numberValues.Push (param.value.real);
        }
        return value;
    }

    if (!itemIndex.HasValue ()) {
        value.dim1 = param.dim1;
        value.dim2 = param.dim2;
    }
    if (param.value.array == nullptr) {
        return value;
    }
    const USize itemCount = static_cast<USize> (param.dim1) * static_cast<USize> (param.dim2);
    Int32 strPos = 0;
    for (UIndex ii = 0; ii < itemCount; ++ii) {
        const bool wanted = !itemIndex.HasValue () || *itemIndex == ii;
        if (isString) {
            // The same walk as AddValueString: consecutive null-terminated strings.
            const GS::uchar_t* itemStr = (reinterpret_cast<GS::uchar_t*> (*param.value.array)) + strPos;
            strPos += GS::ucslen32 (itemStr) + 1;
            if (wanted) {
                value.stringValues.Push (GS::UniString (itemStr));
            }
        } else if (wanted) {
            value.numberValues.Push (((double*) *param.value.array)[ii]);
        }
    }
    return value;
}

// Whether `kept` (read back) holds the given value item by item, compared the way
// GetGDLParametersOfElements reads it; a given string as cut to maxStringLength when written.
static bool IsSameAsGiven (const GDLParameterValue& given, const GDLParameterValue& kept, USize maxStringLength)
{
    if (IsStringParameterType (given.typeID)) {
        if (given.stringValues.GetSize () != kept.stringValues.GetSize ()) {
            return false;
        }
        for (UIndex ii = 0; ii < given.stringValues.GetSize (); ++ii) {
            if (kept.stringValues[ii] != ToWrittenString (given.stringValues[ii], maxStringLength)) {
                return false;
            }
        }
        return true;
    }
    if (given.numberValues.GetSize () != kept.numberValues.GetSize ()) {
        return false;
    }
    for (UIndex ii = 0; ii < given.numberValues.GetSize (); ++ii) {
        if (!IsGivenNumberKept (given.typeID, kept.numberValues[ii], given.numberValues[ii])) {
            return false;
        }
    }
    return true;
}

// Whether a parameter holds exactly the given value: a simple value given with dim1 = dim2 = 0
// and one item, or a whole array value.
static bool IsGivenValueKept (const API_AddParType& param, const GDLParameterValue& given)
{
    if (given.dim1 == 0) {
        return param.typeMod == API_ParSimple && IsSameAsGiven (given, GetParameterValue (param), static_cast<USize> (API_UAddParStrLen));
    }
    return param.typeMod == API_ParArray && param.value.array != nullptr && IsSameAsGiven (given, GetParameterValue (param), MaxStrValueLength);
}

// ACAPI_Element_Change can succeed and still not keep a written parameter: Archicad overrides some
// parameters from the element's own settings, e.g. AC_TextSize_1 of a symbol label keeps its value
// (#1690). So the element's parameters are read back the way GetGDLParametersOfElements reads them,
// and each written parameter is compared with the value that was committed. Must be called with no
// parameter session open; it opens and closes its own.
//
// The committed value is not always the given one: ACAPI_LibraryPart_ChangeAParameter runs the
// object's parameter script after every change (after every item of an array), and a script that
// sets the parameter itself leaves the committed block, and so the read-back, at the old value
// (#2396). So the read-back is also compared with the value given in the request (givenValues: the
// simple values and whole arrays given, in the order they were written).
// With a non-null readParamsOut the parameters read back are handed over to the caller, who
// disposes them; it stays empty when they could not be read.
static GSErrCode CheckWrittenParametersKept (
    API_ParamOwnerType& paramOwner,
    const API_GetParamsType& committedParams,
    const GS::Array<GS::String>& writtenNames,
    const GS::Array<SetGDLParametersOfElementsCommand::ArrayParameterChange>& givenValues,
    const API_Guid& elemGuid,
    GS::UniString& errMessage,
    API_GetParamsType* readParamsOut = nullptr)
{
    if ((writtenNames.IsEmpty () && readParamsOut == nullptr) || committedParams.params == nullptr) {
        return NoError;
    }

    GSErrCode err = ACAPI_LibraryPart_OpenParameters (&paramOwner);
    if (err != NoError) {
        errMessage = GS::UniString::Printf ("The parameters of element with guid %T were changed, but could not be read back to check them (ACAPI_LibraryPart_OpenParameters)", APIGuidToString (elemGuid).ToPrintf ());
        return err;
    }

    API_GetParamsType readParams = {};
    err = ACAPI_LibraryPart_GetActParameters (&readParams);
    ACAPI_LibraryPart_CloseParameters ();
    if (err != NoError || readParams.params == nullptr) {
        ACAPI_DisposeAddParHdl (&readParams.params);
        errMessage = GS::UniString::Printf ("The parameters of element with guid %T were changed, but could not be read back to check them (ACAPI_LibraryPart_GetActParameters)", APIGuidToString (elemGuid).ToPrintf ());
        return (err != NoError) ? err : APIERR_GENERAL;
    }

    GS::UniString notKeptNames;
    for (const GS::String& name : writtenNames) {
        const API_AddParType* committedParam = FindParameterByName (committedParams, name.ToCStr ());
        const API_AddParType* readParam = FindParameterByName (readParams, name.ToCStr ());
        bool kept = committedParam != nullptr && readParam != nullptr && IsSameParameterValue (*committedParam, *readParam);
        if (kept && readParam != nullptr) {
            // The last value given for a name is the one that should be kept.
            const SetGDLParametersOfElementsCommand::ArrayParameterChange* givenValue = nullptr;
            for (const SetGDLParametersOfElementsCommand::ArrayParameterChange& given : givenValues) {
                if (given.name == name) {
                    givenValue = &given;
                }
            }
            if (givenValue != nullptr) {
                kept = IsGivenValueKept (*readParam, *givenValue);
            }
        }
        if (!kept) {
            if (!notKeptNames.IsEmpty ()) {
                notKeptNames.Append (", ");
            }
            notKeptNames.Append (GS::UniString (name.ToCStr ()));
        }
    }
    if (readParamsOut != nullptr) {
        *readParamsOut = readParams;
    } else {
        ACAPI_DisposeAddParHdl (&readParams.params);
    }

    if (notKeptNames.IsEmpty ()) {
        return NoError;
    }

    errMessage = GS::UniString::Printf ("Archicad accepted the change of element with guid %T but did not keep the given value of %T: reading the parameters back gives another value. Archicad may set these parameters from the element's own settings (e.g. the text settings of a label, changed with ModifyLabels), or the object's parameter script may set them. The other given parameters were written.", APIGuidToString (elemGuid).ToPrintf (), notKeptNames.ToPrintf ());
    return APIERR_GENERAL;
}

static GS::ObjectState CreateGDLParameterValueObjectState (const API_AddParType& param)
{
    GS::ObjectState parameter;
    parameter.Add ("name", param.name);
    parameter.Add ("index", param.index);
    parameter.Add ("type", ConvertAddParIDToString (param.typeID));
    AddValueAndDescriptions (parameter, param);
    return parameter;
}

// The wouldChange of a dry run of SetGDLParametersOfElements: the parameters a real run would write
// and the ones the Parameter Script would change with them, with their values before (oldValue)
// and after (newValue) in the format of GetGDLParametersOfElements. oldParams is the parameter list
// read before the first write, newParams the one after the last.
static GS::ObjectState CreateGDLParametersWouldChange (const API_GetParamsType& oldParams, const API_GetParamsType& newParams, const GS::Array<GS::String>& writtenNames)
{
    GS::ObjectState wouldChange;
    const auto& oldValue = wouldChange.AddList<GS::ObjectState> ("oldValue");
    const auto& newValue = wouldChange.AddList<GS::ObjectState> ("newValue");

    const GSSize nParams = newParams.params != nullptr ? BMGetHandleSize ((GSHandle) newParams.params) / sizeof (API_AddParType) : 0;
    for (GSIndex ii = 0; ii < nParams; ++ii) {
        const API_AddParType& newParam = (*newParams.params)[ii];
        if (newParam.typeID == APIParT_Separator) {
            continue;
        }
        const API_AddParType* oldParam = oldParams.params != nullptr ? FindParameterByName (oldParams, newParam.name) : nullptr;
        const bool changed = oldParam != nullptr && !IsSameParameterValue (*oldParam, newParam);
        if (!changed && !writtenNames.Contains (GS::String (newParam.name))) {
            continue;
        }
        if (oldParam != nullptr) {
            oldValue (CreateGDLParameterValueObjectState (*oldParam));
        }
        newValue (CreateGDLParameterValueObjectState (newParam));
    }

    return wouldChange;
}

// --- readBack of SetGDLParametersOfElements (#4387) ---

static bool IsRealParameterType (API_AddParID typeID)
{
    switch (typeID) {
        case APIParT_ColRGB:
        case APIParT_Intens:
        case APIParT_Length:
        case APIParT_RealNum:
        case APIParT_Angle:
            return true;
        default:
            return false;
    }
}

// A single value given for a parameter or an array item, read the way SetOneGDLParameter reads it
// (an Angle in radians, as given). False for a value of another type or a type without values.
static bool ParseGivenSingleValue (const GS::ObjectState& parameter, API_AddParID typeID, GDLParameterValue& value)
{
    if (IsStringParameterType (typeID)) {
        GS::UniString given;
        if (!parameter.Get (ParameterValueFieldName, given)) {
            return false;
        }
        value.stringValues.Push (given);
        return true;
    }

    API_ChangeParamType changeParam = {};
    bool parsed = false;
    switch (typeID) {
        case APIParT_Integer:
        case APIParT_PenCol:
        case APIParT_LineTyp:
        case APIParT_Mater:
        case APIParT_FillPat:
        case APIParT_BuildingMaterial:
        case APIParT_Profile:
            parsed = SetParamValueInteger (changeParam, parameter);
            break;
        case APIParT_LightSw:
            parsed = SetParamValueOnOff (changeParam, parameter);
            break;
        case APIParT_Boolean:
            parsed = SetParamValueBool (changeParam, parameter);
            break;
        default:
            parsed = IsRealParameterType (typeID) && SetParamValueDouble (changeParam, parameter);
            break;
    }
    if (parsed) {
        value.numberValues.Push (changeParam.realValue);
    }
    return parsed;
}

template<typename T, typename Convert>
static void AddNumberValue (GS::ObjectState& os, const char* field, const GDLParameterValue& value, Convert convert)
{
    if (value.dim1 == 0) {
        if (!value.numberValues.IsEmpty ()) {
            os.Add (field, convert (value.numberValues[0]));
        }
        return;
    }
    const auto& itemAdder = os.AddList<T> (field);
    for (double number : value.numberValues) {
        itemAdder (convert (number));
    }
}

// Adds the value in the format of the value of GetGDLParametersOfElements: one value, or the
// list of the items of an array.
static void AddParameterValue (GS::ObjectState& os, const char* field, const GDLParameterValue& value)
{
    switch (value.typeID) {
        case APIParT_CString:
        case APIParT_Title:
            if (value.dim1 == 0) {
                if (!value.stringValues.IsEmpty ()) {
                    os.Add (field, value.stringValues[0]);
                }
            } else {
                const auto& itemAdder = os.AddList<GS::UniString> (field);
                for (const GS::UniString& item : value.stringValues) {
                    itemAdder (item);
                }
            }
            break;
        case APIParT_Integer:
        case APIParT_PenCol:
        case APIParT_LineTyp:
        case APIParT_Mater:
        case APIParT_FillPat:
        case APIParT_BuildingMaterial:
        case APIParT_Profile:
            AddNumberValue<Int32> (os, field, value, [] (double number) { return static_cast<Int32> (number); });
            break;
        case APIParT_LightSw:
            AddNumberValue<GS::String> (os, field, value, [] (double number) { return GS::String (static_cast<Int32> (number) == 0 ? "Off" : "On"); });
            break;
        case APIParT_Boolean:
            AddNumberValue<bool> (os, field, value, [] (double number) { return static_cast<Int32> (number) != 0; });
            break;
        default:
            AddNumberValue<double> (os, field, value, [] (double number) { return number; });
            break;
    }
}

// The largest difference a real value read back may have from the one given and count as kept.
static double GetValueTolerance (const GDLParameterValue& given, const GDLParameterValue& kept)
{
    double tolerance = GetRealParameterTolerance (0.0, 0.0);
    const USize count = GS::Min (given.numberValues.GetSize (), kept.numberValues.GetSize ());
    for (UIndex ii = 0; ii < count; ++ii) {
        tolerance = GS::Max (tolerance, GetRealParameterTolerance (given.numberValues[ii], kept.numberValues[ii]));
    }
    return tolerance;
}

// One item of readBack: the given parameter (by name or index, an array item with index1/index2),
// the value requested, the value read back after the change and whether it was kept. readParams
// are the parameters read back, with no params when they could not be read.
static GS::ObjectState CreateGDLParameterReadBack (
    const GS::ObjectState& given,
    const API_GetParamsType& readParams,
    const GS::HashTable<GS::String, API_AddParID>& typeDictionary,
    const GS::HashTable<short, GS::String>& indexNameDictionary)
{
    GS::ObjectState item;
    GS::String name;
    short index = 0;
    const bool hasIndex = given.Get ("index", index);
    if (given.Get ("name", name)) {
        char truncatedName[API_NameLen] = {};
        CHTruncate (name.ToCStr (), truncatedName, API_NameLen);
        name = truncatedName;
    } else if (hasIndex && indexNameDictionary.ContainsKey (index)) {
        name = indexNameDictionary[index];
    }
    item.Add ("name", name);

    const API_AddParType* readParam = (readParams.params != nullptr && !name.IsEmpty ()) ? FindParameterByName (readParams, name.ToCStr ()) : nullptr;
    if (readParam != nullptr) {
        item.Add ("index", readParam->index);
    } else if (hasIndex) {
        item.Add ("index", index);
    }

    GDLParameterValue requested;
    requested.name = name;
    requested.typeID = typeDictionary.ContainsKey (name) ? typeDictionary[name] : APIParT_Dictionary;

    bool parsed = false;
    bool shapeMatches = false;
    GS::Optional<UIndex> itemIndex;
    USize maxStringLength = MaxStrValueLength;
    if (given.IsList (ParameterValueFieldName)) {
        parsed = SetGDLParametersOfElementsCommand::ParseArrayParameterValue (given, requested.typeID, requested);
        shapeMatches = readParam != nullptr && readParam->typeMod == API_ParArray && readParam->value.array != nullptr;
    } else {
        parsed = ParseGivenSingleValue (given, requested.typeID, requested);
        Int32 index1 = 0;
        if (given.Get ("index1", index1)) {
            Int32 index2 = 1;
            given.Get ("index2", index2);
            item.Add ("index1", index1);
            item.Add ("index2", index2);
            if (readParam != nullptr && readParam->typeMod == API_ParArray && readParam->value.array != nullptr &&
                index1 >= 1 && index1 <= readParam->dim1 && index2 >= 1 && index2 <= readParam->dim2) {
                itemIndex = static_cast<UIndex> ((index1 - 1) * readParam->dim2 + (index2 - 1));
                shapeMatches = true;
            }
        } else {
            shapeMatches = readParam != nullptr && readParam->typeMod == API_ParSimple;
            maxStringLength = static_cast<USize> (API_UAddParStrLen);
        }
    }
    if (parsed) {
        AddParameterValue (item, "requestedValue", requested);
    }

    // A title has no value, and a parameter that is gone or changed its type or shape cannot be compared.
    if (!parsed || !shapeMatches || readParam->typeID != requested.typeID || requested.typeID == APIParT_Title) {
        item.Add ("outcome", GS::String ("unverifiable"));
        return item;
    }

    const GDLParameterValue kept = GetParameterValue (*readParam, itemIndex);
    AddParameterValue (item, "valueReadBack", kept);
    if (IsRealParameterType (requested.typeID)) {
        item.Add ("tolerance", GetValueTolerance (requested, kept));
    }
    item.Add ("outcome", GS::String (IsSameAsGiven (requested, kept, maxStringLength) ? "kept" : "changed"));
    return item;
}

// readBack for every given parameter of an element, in the order given (the items of the legacy
// nested "parameters" lists in their place).
static GS::Array<GS::ObjectState> CreateGDLParametersReadBack (
    const GS::Array<GS::ObjectState>& elemGdlParameters,
    const API_GetParamsType& readParams,
    const GS::HashTable<GS::String, API_AddParID>& typeDictionary,
    const GS::HashTable<short, GS::String>& indexNameDictionary)
{
    GS::Array<GS::ObjectState> readBack;
    for (const GS::ObjectState& item : elemGdlParameters) {
        GS::Array<GS::ObjectState> nested;
        if (item.Get ("parameters", nested)) {
            for (const GS::ObjectState& parameter : nested) {
                readBack.Push (CreateGDLParameterReadBack (parameter, readParams, typeDictionary, indexNameDictionary));
            }
        } else {
            readBack.Push (CreateGDLParameterReadBack (item, readParams, typeDictionary, indexNameDictionary));
        }
    }
    return readBack;
}

SetGDLParametersOfElementsCommand::SetGDLParametersOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetGDLParametersOfElementsCommand::GetName () const
{
    return "SetGDLParametersOfElements";
}

GS::Optional<GS::UniString> SetGDLParametersOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "elementsWithGDLParameters": {
            "type": "array",
            "description": "The elements with GDL parameters dictionary pairs.",
            "items": {
                "type": "object",
                "properties": {
                    "elementId": {
                        "$ref": "#/ElementId"
                    },
                    "gdlParameters": {
                        "$ref": "#/SetGDLParameterArray"
                    }
                },
                "additionalProperties": false,
                "required": [
                    "elementId",
                    "gdlParameters"
                ]
            }
        },
        "dryRun": {
            "$ref": "#/DryRun"
        },
        "readBack": {
            "type": "boolean",
            "description": "Optional. When true, the result of every element that was changed lists each given parameter in readBack: the value requested, the value read back after the change and whether it was kept, also for A, B and single array items, which the default comparison leaves out. It does not change which results succeed. Not given on a dry run, whose wouldChange is a prediction, nor for railing components. Default is false."
        }
    },
    "additionalProperties": false,
    "required": [
        "elementsWithGDLParameters"
    ]
})";
}

GS::Optional<GS::UniString> SetGDLParametersOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "dryRun": {
                "$ref": "#/DryRunFlag"
            },
            "executionResults": {
                "type": "array",
                "description": "One result for each item of elementsWithGDLParameters, in the order of the input. On a dry run the parameters are written to the element's parameter list and its Parameter Script runs as in a real run, but the element is not changed. An element that passes every check made before changing it (the element and its parameters exist, every value is valid for its parameter, the element is editable) gets wouldChange: oldValue and newValue list the parameters a real run would change - the ones given and the ones the Parameter Script changes with them - before and after, each with name, index, type and value as GetGDLParametersOfElements gives them. Archicad can still refuse an element that passes them. With readBack true, the result of an element that was changed, successful or not, carries readBack.",
                "items": {
                    "oneOf": [
                        {
                            "type": "object",
                            "description": "The element was changed and every given value was kept, as compared by default.",
                            "properties": {
                                "success": {
                                    "type": "boolean",
                                    "enum": [ true ]
                                },
                                "readBack": {
                                    "$ref": "#/GDLParameterReadBackList"
                                }
                            },
                            "additionalProperties": false,
                            "required": [
                                "success"
                            ]
                        },
                        {
                            "$ref": "#/WouldChangeExecutionResult"
                        },
                        {
                            "type": "object",
                            "description": "The element was not changed, or a given value was not kept.",
                            "properties": {
                                "success": {
                                    "type": "boolean",
                                    "enum": [ false ]
                                },
                                "error": {
                                    "$ref": "#/Error"
                                },
                                "readBack": {
                                    "$ref": "#/GDLParameterReadBackList"
                                }
                            },
                            "additionalProperties": false,
                            "required": [
                                "success",
                                "error"
                            ]
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

static GSErrCode SetGDLParametersOfRailingComponent (const API_Element& element, const GS::Array<GS::ObjectState>& elemGdlParameters, bool dryRun, GS::ObjectState& wouldChange, GS::UniString& errMessage);

GS::ObjectState	SetGDLParametersOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elementsWithGDLParameters;
    parameters.Get ("elementsWithGDLParameters", elementsWithGDLParameters);
    const bool dryRun = IsDryRun (parameters);
    bool readBackRequested = false;
    parameters.Get ("readBack", readBackRequested);
    const bool reportReadBack = readBackRequested && !dryRun;

    GS::ObjectState response;
    AddDryRunField (response, dryRun);
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ElementChangeReporter changeReporter;
    for (const GS::ObjectState& elementWithGDLParameters : elementsWithGDLParameters) {
        const GS::ObjectState* elementId = elementWithGDLParameters.Get ("elementId");
        if (elementId != nullptr) {
            changeReporter.Add (GetGuidFromObjectState (*elementId));
        }
    }

    // On a dry run the parameters are written to the opened parameter list as in a real run, outside
    // an undo scope, and the element is not changed: the parameter list is only the element's once
    // ACAPI_Element_Change commits it.
    CallUndoableCommandOrDryRun (dryRun, "Set GDL Parameters of Elements", [&]() -> GSErrCode {
        for (const GS::ObjectState& elementWithGDLParameters : elementsWithGDLParameters) {
            GSErrCode err = NoError;
            GS::UniString errMessage;
            GS::ObjectState wouldChange;
            // With readBack true, filled once the element was changed.
            GS::Optional<GS::Array<GS::ObjectState>> readBack;
            const GS::ObjectState* elementId = elementWithGDLParameters.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            const API_Guid elemGuid = GetGuidFromObjectState (*elementId);

            // The owner's real element type is needed here, not hardcoded - GetGDLParametersOfElements
            // already reads it from the fetched element (see above) and supports Object/Lamp/Window/
            // Door/Skylight/Zone/Label/Drawing/CurtainWallFrame/Panel/Junction/Accessory; this command
            // used to hardcode API_ObjectID regardless of the actual type, so setting GDL parameters
            // on anything other than a plain Object was likely broken (never caught - the only existing
            // example script only exercises plain Objects). Fetch the element once here and reuse it
            // below for the post-loop xRatio/width/height patch too, instead of re-fetching.
            API_Element element = {};
            element.header.guid = elemGuid;
            err = ACAPI_Element_Get (&element);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, GS::UniString::Printf ("Failed to find element with guid %T", APIGuidToString (elemGuid).ToPrintf ())));
                continue;
            }

            API_ParamOwnerType paramOwner = {};
            paramOwner.libInd = -1;
#ifdef ServerMainVers_2600
            paramOwner.type = element.header.type;
#else
            paramOwner.typeID = element.header.typeID;
#endif
            paramOwner.guid = elemGuid;

            GS::Array<GS::ObjectState> elemGdlParameters;
            elementWithGDLParameters.Get ("gdlParameters", elemGdlParameters);

            const API_ElemTypeID elemTypeId = GetElemTypeId (element.header);

            err = ACAPI_LibraryPart_OpenParameters (&paramOwner);
            if (err != NoError && elemTypeId == API_CurtainWallFrameID && element.cwFrame.libInd <= 0) {
                // An invisible Boundary frame, for example: there is no library part to open the
                // parameters of, so the frame has no GDL parameters to set.
                errMessage = GS::UniString::Printf ("Curtain wall frame %T has no library part, so it has no GDL parameters", APIGuidToString (elemGuid).ToPrintf ());
            }
            if (err != NoError && IsRailingComponentType (elemTypeId)) {
                // No parameter session for a railing component: its own parameter memo is written.
                err = SetGDLParametersOfRailingComponent (element, elemGdlParameters, dryRun, wouldChange, errMessage);
            } else if (err == NoError) {
                API_GetParamsType getParams = {};
                // On a dry run, the parameter list before the first write, for the old values.
                API_GetParamsType paramsBefore = {};
                GS::Array<GS::String> writtenNames;
                // The values given, in the order written, checked against the element once it is changed.
                GS::Array<ArrayParameterChange> givenValues;
                bool elementChanged = false;
                GS::HashTable<GS::String, API_AddParID> gdlParametersTypeDictionary;
                GS::HashTable<short, GS::String> gdlParametersIndexNameDictionary;
                err = ACAPI_LibraryPart_GetActParameters (&getParams);
                if (err != NoError) {
                    errMessage = GS::UniString::Printf ("Failed to read the GDL parameters of element with guid %T (ACAPI_LibraryPart_GetActParameters)", APIGuidToString (elemGuid).ToPrintf ());
                } else {
                    if (dryRun && ACAPI_LibraryPart_GetActParameters (&paramsBefore) != NoError) {
                        paramsBefore.params = nullptr;
                    }
                    const GSSize nParams = BMGetHandleSize ((GSHandle) getParams.params) / sizeof (API_AddParType);
                    for (GSIndex ii = 0; ii < nParams; ++ii) {
                        const API_AddParType& actParam = (*getParams.params)[ii];
                        if (actParam.typeID != APIParT_Separator) {
                            auto name = GS::String (actParam.name);
                            gdlParametersIndexNameDictionary.Add (actParam.index, name);
                            gdlParametersTypeDictionary.Add (name, actParam.typeID);
                        }
                    }
                    GS::Optional<double> xRatioPerA;
                    GS::Optional<double> yRatioPerB;
                    if ((GetElemTypeId (element.header) == API_ObjectID || GetElemTypeId (element.header) == API_LampID) && !element.object.useXYFixSize) {
                        xRatioPerA = GetStoredSizeScale (getParams.a, GetSizeParameter (getParams, "A"));
                        yRatioPerB = GetStoredSizeScale (getParams.b, GetSizeParameter (getParams, "B"));
                    }

                    // The names of the parameters written, checked against the element once it is changed.
                    const auto addWrittenName = [&] (const GS::ObjectState& parameter) {
                        GS::String writtenName;
                        GS::String givenName;
                        short index = 0;
                        if (parameter.Get ("name", givenName)) {
                            char truncatedName[API_NameLen] = {};
                            CHTruncate (givenName.ToCStr (), truncatedName, API_NameLen);
                            writtenName = truncatedName;
                        } else if (parameter.Get ("index", index) && gdlParametersIndexNameDictionary.ContainsKey (index)) {
                            writtenName = gdlParametersIndexNameDictionary[index];
                        }
                        if (!writtenName.IsEmpty () && !writtenNames.Contains (writtenName)) {
                            writtenNames.Push (writtenName);
                        }
                    };

                    GS::Array<ArrayParameterChange> pendingArrayChanges;
                    for (const GS::ObjectState& elemGdlParametersItem : elemGdlParameters) {
                        GS::Array<GS::ObjectState> parameters;
                        if (elemGdlParametersItem.Get ("parameters", parameters)) {
                            // Legacy mode: old schema had nested list for parameters
                            for (const GS::ObjectState& parameter : parameters) {
                                err = SetOneGDLParameter (parameter, elemGuid, elemTypeId, getParams, gdlParametersTypeDictionary, gdlParametersIndexNameDictionary, xRatioPerA, yRatioPerB, pendingArrayChanges, givenValues, errMessage);
                                if (err == NoError) {
                                    addWrittenName (parameter);
                                    err = ReadParametersAgain (getParams, elemGuid, errMessage);
                                }
                                if (err != NoError) {
                                    break;
                                }
                            }
                            if (err != NoError) {
                                break;
                            }
                        } else {
                            err = SetOneGDLParameter (elemGdlParametersItem, elemGuid, elemTypeId, getParams, gdlParametersTypeDictionary, gdlParametersIndexNameDictionary, xRatioPerA, yRatioPerB, pendingArrayChanges, givenValues, errMessage);
                            if (err == NoError) {
                                addWrittenName (elemGdlParametersItem);
                                err = ReadParametersAgain (getParams, elemGuid, errMessage);
                            }
                            if (err != NoError) {
                                break;
                            }
                        }
                    }

                    if (err == NoError && !pendingArrayChanges.IsEmpty ()) {
                        err = ApplyArrayParameterChanges (getParams, pendingArrayChanges, elemGuid, errMessage);
                        // The arrays are written after the simple values, in the order given.
                        givenValues.Append (pendingArrayChanges);
                    }

                    if (err == NoError && getParams.params == nullptr) {
                        // Committing an APIMemoMask_AddPars memo with no parameter block is what
                        // leaves the element drawable but its parameters unreadable afterwards.
                        errMessage = GS::UniString::Printf ("Failed to read back the parameters of element with guid %T, nothing was changed", APIGuidToString (elemGuid).ToPrintf ());
                        err = APIERR_GENERAL;
                    }

                    if (err == NoError && dryRun) {
                        // ACAPI_Element_Change refuses an element the user could not edit in
                        // Archicad either (on a hidden or locked layer, locked, not reserved).
                        if (!DescribeElementEditRefusal (APIERR_GENERAL, element.header).IsEmpty ()) {
                            err = APIERR_GENERAL;
                            errMessage = GetElementChangeFailureMessage (err, element.header);
                        } else {
                            wouldChange = CreateGDLParametersWouldChange (paramsBefore, getParams, writtenNames);
                        }
                    } else if (err == NoError) {
                        API_Element mask = {};
                        API_ElementMemo memo = {};

                        ACAPI_ELEMENT_MASK_CLEAR (mask);
                        switch (GetElemTypeId (element.header)) {
                            case API_ObjectID:
                            case API_LampID:
                                element.object.xRatio = ToStoredSize (getParams.a, GetSizeParameter (getParams, "A"), xRatioPerA);
                                element.object.yRatio = ToStoredSize (getParams.b, GetSizeParameter (getParams, "B"), yRatioPerB);
                                ACAPI_ELEMENT_MASK_SET (mask, API_ObjectType, xRatio);
                                ACAPI_ELEMENT_MASK_SET (mask, API_ObjectType, yRatio);
                                break;
                            case API_WindowID:
                            case API_DoorID:
                                element.window.openingBase.width = getParams.a;
                                element.window.openingBase.height = getParams.b;
                                ACAPI_ELEMENT_MASK_SET (mask, API_WindowType, openingBase.width);
                                ACAPI_ELEMENT_MASK_SET (mask, API_WindowType, openingBase.height);
                                break;
                            case API_SkylightID:
                                element.skylight.openingBase.width = getParams.a;
                                element.skylight.openingBase.height = getParams.b;
                                ACAPI_ELEMENT_MASK_SET (mask, API_SkylightType, openingBase.width);
                                ACAPI_ELEMENT_MASK_SET (mask, API_SkylightType, openingBase.height);
                                break;
                            case API_CurtainWallFrameID:
                                // The frame's size follows its contour, not A and B; a written A or B is
                                // rejected in SetOneGDLParameter (see IsMirroredCurtainWallFrameSizeParameter).
                                break;
                            default:
                                // Not supported yet
                                break;
                        }

                        memo.params = getParams.params;
                        err = ACAPI_Element_Change (&element, &mask, &memo, APIMemoMask_AddPars, true);
                        if (err == APIERR_NOTSUPPORTED) {
                            // The markers of a Section, an Elevation (on the floor plan and the story handle)
                            // and an Interior Elevation (the common one) are Objects ACAPI_Element_Change
                            // refuses with this error. ACAPI_Element_ChangeParameters on the marker itself
                            // changes them and leaves the owner as it was (Archicad 30 INT), while
                            // ACAPI_Element_ChangeExt on the owner answers NoError and keeps nothing for an
                            // Elevation.
                            // ACAPI_Element_ChangeParameters skips an element the user cannot edit and
                            // answers NoError, so that is looked at first: the message then names the reason.
                            if (!DescribeElementEditRefusal (APIERR_GENERAL, element.header).IsEmpty ()) {
                                err = APIERR_GENERAL;
                            } else {
                                GS::Array<API_Guid> markerGuids;
                                markerGuids.Push (elemGuid);
                                err = ACAPI_Element_ChangeParameters (markerGuids, &element, &memo, &mask);
                            }
                        }
                        if (err != NoError) {
                            errMessage = GetElementChangeFailureMessage (err, element.header);
                        } else {
                            elementChanged = true;
                        }
                    }
                }
                ACAPI_LibraryPart_CloseParameters ();
                if (elementChanged) {
                    API_GetParamsType readParams = {};
                    err = CheckWrittenParametersKept (paramOwner, getParams, writtenNames, givenValues, elemGuid, errMessage, reportReadBack ? &readParams : nullptr);
                    if (reportReadBack) {
                        readBack = CreateGDLParametersReadBack (elemGdlParameters, readParams, gdlParametersTypeDictionary, gdlParametersIndexNameDictionary);
                    }
                    ACAPI_DisposeAddParHdl (&readParams.params);
                }
                ACAPI_DisposeAddParHdl (&getParams.params);
                ACAPI_DisposeAddParHdl (&paramsBefore.params);
            }

            GS::ObjectState result;
            if (err != NoError) {
                if (errMessage.IsEmpty ()) {
                    result = CreateFailedExecutionResult (err, GS::UniString::Printf ("Failed to change parameters of element with guid %T", APIGuidToString (elemGuid).ToPrintf ()));
                } else {
                    result = CreateFailedExecutionResult (err, errMessage);
                }
            } else if (dryRun) {
                result = CreateWouldChangeExecutionResult (wouldChange);
            } else {
                changeReporter.MarkChanged (elemGuid);
                result = CreateSuccessfulExecutionResult ();
            }
            if (readBack.HasValue ()) {
                result.Add ("readBack", *readBack);
            }
            executionResults (result);
        }

        return NoError;
    });

    if (!dryRun) {
        changeReporter.Report ();
    }

    return response;
}

GSErrCode
SetGDLParametersOfElementsCommand::SetOneGDLParameter (
    const GS::ObjectState& parameter,
    const API_Guid& elemGuid,
    API_ElemTypeID elemTypeId,
    const API_GetParamsType& getParams,
    const GS::HashTable<GS::String, API_AddParID>& gdlParametersTypeDictionary,
    const GS::HashTable<short, GS::String>& gdlParametersIndexNameDictionary,
    const GS::Optional<double>& xRatioPerA,
    const GS::Optional<double>& yRatioPerB,
    GS::Array<ArrayParameterChange>& pendingArrayChanges,
    GS::Array<ArrayParameterChange>& givenValues,
    GS::UniString& errMessage)
{
    API_ChangeParamType changeParam = {};
    GS::String name;
    if (parameter.Get ("name", name)) {
        CHTruncate (name.ToCStr (), changeParam.name, API_NameLen);
        if (!gdlParametersTypeDictionary.ContainsKey (changeParam.name)) {
            errMessage = GS::UniString::Printf ("Invalid input: %s is not a GDL parameter of element %T", changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
            return APIERR_BADPARS;
        }
    } else {
        short index;
        if (parameter.Get ("index", index)) {
            if (gdlParametersIndexNameDictionary.ContainsKey (index)) {
                CHTruncate (gdlParametersIndexNameDictionary[index].ToCStr (), changeParam.name, API_NameLen);
            } else {
                errMessage = GS::UniString::Printf ("Invalid input: no GDL parameter with index %d for element %T", index, APIGuidToString (elemGuid).ToPrintf ());
                return APIERR_BADPARS;
            }
        } else {
            errMessage = "Invalid input: both name and index are missing, one of them must be set!";
            return APIERR_BADPARS;
        }
    }

    if (!parameter.Contains (ParameterValueFieldName)) {
        errMessage = GS::UniString::Printf ("Invalid input: value is missing for parameter %s of element %T", changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
        return APIERR_BADPARS;
    }

    const API_AddParType* actParam = FindParameterByName (getParams, changeParam.name);
    if (actParam == nullptr) {
        errMessage = GS::UniString::Printf ("Invalid input: %s is not a GDL parameter of element %T", changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
        return APIERR_BADPARS;
    }

    if (elemTypeId == API_CurtainWallFrameID && IsMirroredCurtainWallFrameSizeParameter (changeParam.name)) {
        errMessage = GS::UniString::Printf ("Invalid input: %s of curtain wall frame %T mirrors the frame's contour (frameContour in GetDetailsOfElements), which Archicad derives from the frame's settings, so it cannot be set through the GDL parameters; change it in the frame's settings in Archicad instead",changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
        return APIERR_BADPARS;
    }

    const bool isArrayParameter = (actParam->typeMod == API_ParArray);

    if (parameter.IsList (ParameterValueFieldName)) {
        if (!isArrayParameter) {
            errMessage = GS::UniString::Printf ("Invalid input: %s is not an array parameter of element %T, provide a single value", changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
            return APIERR_BADPARS;
        }
        ArrayParameterChange change;
        change.name = changeParam.name;
        change.typeID = gdlParametersTypeDictionary[changeParam.name];
        if (!ParseArrayParameterValue (parameter, change.typeID, change)) {
            errMessage = GS::UniString::Printf ("Invalid input: the given value is not a valid array for parameter %s of element %T (use [v1, v2, ...] for one-dimensional and [[v11, v12], [v21, v22]] for two-dimensional arrays)", changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
            return APIERR_BADPARS;
        }
        pendingArrayChanges.Push (change);
        return NoError;
    }

    if (parameter.Contains ("index1")) {
        if (!isArrayParameter) {
            errMessage = GS::UniString::Printf ("Invalid input: %s is not an array parameter of element %T, index1 and index2 are not allowed", changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
            return APIERR_BADPARS;
        }
        Int32 index1 = 0;
        if (!parameter.Get ("index1", index1) || index1 < 1 || index1 > actParam->dim1) {
            errMessage = GS::UniString::Printf ("Invalid input: index1 must be an integer between 1 and %d for array parameter %s of element %T", actParam->dim1, changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
            return APIERR_BADPARS;
        }
        Int32 index2 = 1;
        if (parameter.Contains ("index2")) {
            if (!parameter.Get ("index2", index2) || index2 < 1 || index2 > actParam->dim2) {
                errMessage = GS::UniString::Printf ("Invalid input: index2 must be an integer between 1 and %d for array parameter %s of element %T", actParam->dim2, changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
                return APIERR_BADPARS;
            }
        }
        changeParam.ind1 = index1;
        changeParam.ind2 = index2;
    } else if (parameter.Contains ("index2")) {
        errMessage = GS::UniString::Printf ("Invalid input: index2 is given without index1 for parameter %s of element %T", changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
        return APIERR_BADPARS;
    } else if (isArrayParameter) {
        errMessage = GS::UniString::Printf ("Invalid input: %s is an array parameter of element %T, provide a list value with all of its items or use index1/index2 to change a single item", changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
        return APIERR_BADPARS;
    }

    switch (gdlParametersTypeDictionary[changeParam.name]) {
        case APIParT_Integer:
        case APIParT_PenCol:
        case APIParT_LineTyp:
        case APIParT_Mater:
        case APIParT_FillPat:
        case APIParT_BuildingMaterial:
        case APIParT_Profile:
            if (!SetParamValueInteger (changeParam, parameter)) {
                errMessage = GS::UniString::Printf ("Invalid input: the given value is not an integer for parameter %s of element %T", changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
                return APIERR_BADPARS;
            }
            break;
        case APIParT_ColRGB:
        case APIParT_Intens:
        case APIParT_Length:
        case APIParT_RealNum:
        case APIParT_Angle:
            if (!SetParamValueDouble (changeParam, parameter)) {
                errMessage = GS::UniString::Printf ("Invalid input: the given value is not a real number for parameter %s of element %T", changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
                return APIERR_BADPARS;
            }
            changeParam.realValue = ToChangeParamRealValue (gdlParametersTypeDictionary[changeParam.name], changeParam.realValue);
            break;
        case APIParT_LightSw:
            if (!SetParamValueOnOff (changeParam, parameter)) {
                errMessage = GS::UniString::Printf ("Invalid input: the given value is not 'On' or 'Off' for parameter %s of element %T", changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
                return APIERR_BADPARS;
            }
            break;
        case APIParT_Boolean:
            if (!SetParamValueBool (changeParam, parameter)) {
                errMessage = GS::UniString::Printf ("Invalid input: the given value is not a boolean for parameter %s of element %T", changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
                return APIERR_BADPARS;
            }
            break;
        case APIParT_CString:
        case APIParT_Title:
            if (!SetParamValueString (changeParam, parameter)) {
                errMessage = GS::UniString::Printf ("Invalid input: the given value is not a string for parameter %s of element %T", changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
                return APIERR_BADPARS;
            }
            break;
        default:
        case APIParT_Dictionary:
            // Not supported by the Archicad API yet
            break;
    }

    // The simple value given, in the unit of the parameter list (an Angle in radians, as given), to
    // check after the change that it is kept (#2396). A and B are left out: they are stored in the
    // stored size unit and follow the element's size. So is a single item of an array (index1).
    const bool isAOrB = CHCompareCStrings (changeParam.name, "A") == 0 || CHCompareCStrings (changeParam.name, "B") == 0;
    ArrayParameterChange givenValue;
    givenValue.name = changeParam.name;
    givenValue.typeID = gdlParametersTypeDictionary[changeParam.name];
    if (!isArrayParameter && !isAOrB) {
        switch (givenValue.typeID) {
            case APIParT_CString:
                givenValue.stringValues.Push (GS::UniString (changeParam.uStrValue));
                break;
            case APIParT_Angle: {
                double givenAngle = 0.0;
                if (parameter.Get (ParameterValueFieldName, givenAngle)) {
                    givenValue.numberValues.Push (givenAngle);
                }
                break;
            }
            case APIParT_Integer:
            case APIParT_PenCol:
            case APIParT_LineTyp:
            case APIParT_Mater:
            case APIParT_FillPat:
            case APIParT_BuildingMaterial:
            case APIParT_Profile:
            case APIParT_ColRGB:
            case APIParT_Intens:
            case APIParT_Length:
            case APIParT_RealNum:
            case APIParT_LightSw:
            case APIParT_Boolean:
                givenValue.numberValues.Push (changeParam.realValue);
                break;
            default:
                // Titles and dictionaries have no value to check.
                break;
        }
    }

    // A written A or B is read in the stored size unit (see GetStoredSizeScale).
    if (xRatioPerA.HasValue () && CHCompareCStrings (changeParam.name, "A") == 0) {
        changeParam.realValue *= *xRatioPerA;
    } else if (yRatioPerB.HasValue () && CHCompareCStrings (changeParam.name, "B") == 0) {
        changeParam.realValue *= *yRatioPerB;
    }

    GSErrCode err = ACAPI_LibraryPart_ChangeAParameter (&changeParam);
    if (err != NoError) {
        errMessage = GS::UniString::Printf ("Failed to change parameter %s of element with guid %T", changeParam.name, APIGuidToString (elemGuid).ToPrintf ());
        return err;
    }

    if (givenValue.stringValues.GetSize () + givenValue.numberValues.GetSize () == 1) {
        givenValues.Push (givenValue);
    }

    return err;
}

bool SetGDLParametersOfElementsCommand::ParseArrayParameterValue (
    const GS::ObjectState& parameter,
    API_AddParID typeID,
    ArrayParameterChange& change)
{
    switch (typeID) {
        case APIParT_Integer:
        case APIParT_PenCol:
        case APIParT_LineTyp:
        case APIParT_Mater:
        case APIParT_FillPat:
        case APIParT_BuildingMaterial:
        case APIParT_Profile: {
            GS::Array<Int32> values;
            if (!GetArrayValueField (parameter, values, change.dim1, change.dim2)) {
                return false;
            }
            for (Int32 value : values) {
                change.numberValues.Push (static_cast<double> (value));
            }
            return true;
        }
        case APIParT_ColRGB:
        case APIParT_Intens:
        case APIParT_Length:
        case APIParT_RealNum:
        case APIParT_Angle:
            return GetNumberArrayValueField (parameter, change.numberValues, change.dim1, change.dim2);
        case APIParT_LightSw: {
            GS::Array<GS::String> values;
            if (!GetArrayValueField (parameter, values, change.dim1, change.dim2)) {
                return false;
            }
            for (const GS::String& value : values) {
                change.numberValues.Push (value == "Off" ? 0.0 : 1.0);
            }
            return true;
        }
        case APIParT_Boolean: {
            GS::Array<bool> values;
            if (!GetArrayValueField (parameter, values, change.dim1, change.dim2)) {
                return false;
            }
            for (bool value : values) {
                change.numberValues.Push (value ? 1.0 : 0.0);
            }
            return true;
        }
        case APIParT_CString:
        case APIParT_Title:
            return GetArrayValueField (parameter, change.stringValues, change.dim1, change.dim2);
        default:
        case APIParT_Dictionary:
            // Not supported by the Archicad API yet
            return false;
    }
}

// Every item of the array is written through ACAPI_LibraryPart_ChangeAParameter, the same documented
// entry point the single-item (index1/index2) path and every scalar parameter already use.
//
// This used to overwrite actParam->value.array in the fetched parameter block directly and commit the
// whole block with one ACAPI_Element_Change, which skipped ACAPI_LibraryPart_ChangeAParameter for array
// parameters only. Nothing then validated the value, and the object's parameter script never got to
// reconcile the parameters that depend on the changed one, so the committed AddPars memo could end up
// inconsistent with the library part - the element still drew, but its parameters could no longer be
// read back at all (issue #557).
//
// Writing item by item cannot resize the array, and there is no documented API entry point that resizes
// an array parameter of a placed element, so a value list of a different size is now rejected instead of
// silently rewriting dim1/dim2 in the memo.
GSErrCode SetGDLParametersOfElementsCommand::ApplyArrayParameterChanges (
    API_GetParamsType& getParams,
    const GS::Array<ArrayParameterChange>& changes,
    const API_Guid& elemGuid,
    GS::UniString& errMessage)
{
    for (const ArrayParameterChange& change : changes) {
        const API_AddParType* actParam = FindParameterByName (getParams, change.name.ToCStr ());
        if (actParam == nullptr || actParam->typeMod != API_ParArray) {
            errMessage = GS::UniString::Printf ("Invalid input: %s is not an array parameter of element %T", change.name.ToCStr (), APIGuidToString (elemGuid).ToPrintf ());
            return APIERR_BADPARS;
        }

        // A flat list is taken as the whole array in the order GetGDLParametersOfElements
        // reports it - first index outer, second inner - so the values that command hands
        // out can be written straight back. Without this a 3 x 3 parameter read as nine
        // values would be rejected as "9 x 1", which is the shape of every round trip.
        Int32 dim1 = change.dim1;
        Int32 dim2 = change.dim2;
        if (dim2 == 1 && actParam->dim2 > 1 &&
            static_cast<USize> (dim1) == static_cast<USize> (actParam->dim1) * static_cast<USize> (actParam->dim2)) {
            dim1 = actParam->dim1;
            dim2 = actParam->dim2;
        }

        if (actParam->dim1 != dim1 || actParam->dim2 != dim2) {
            errMessage = GS::UniString::Printf ("Invalid input: array parameter %s of element %T has %d x %d items, but %d x %d were given - resizing an array parameter is not supported, give exactly as many values as the parameter has",
                                                change.name.ToCStr (), APIGuidToString (elemGuid).ToPrintf (), actParam->dim1, actParam->dim2, change.dim1, change.dim2);
            return APIERR_BADPARS;
        }

        const bool isStringArray = (change.typeID == APIParT_CString || change.typeID == APIParT_Title);
        const USize itemCount = isStringArray ? change.stringValues.GetSize () : change.numberValues.GetSize ();
        if (itemCount != static_cast<USize> (dim1) * static_cast<USize> (dim2)) {
            errMessage = GS::UniString::Printf ("Invalid input: the given value of array parameter %s of element %T is not a %d x %d array", change.name.ToCStr (), APIGuidToString (elemGuid).ToPrintf (), dim1, dim2);
            return APIERR_BADPARS;
        }

        UIndex itemIndex = 0;
        for (Int32 i1 = 1; i1 <= dim1; ++i1) {
            for (Int32 i2 = 1; i2 <= dim2; ++i2, ++itemIndex) {
                API_ChangeParamType changeParam = {};
                CHTruncate (change.name.ToCStr (), changeParam.name, API_NameLen);
                changeParam.ind1 = i1;
                changeParam.ind2 = i2;

                GS::uchar_t strValue[MaxStrValueLength] = {};
                if (isStringArray) {
                    const GS::UniString& value = change.stringValues[itemIndex];
                    GS::ucscpy (strValue, value.ToUStr (0, GS::Min (value.GetLength (), MaxStrValueLength - 1)).Get ());
                    changeParam.uStrValue = strValue;
                } else {
                    changeParam.realValue = ToChangeParamRealValue (change.typeID, change.numberValues[itemIndex]);
                }

                GSErrCode err = ACAPI_LibraryPart_ChangeAParameter (&changeParam);
                if (err != NoError) {
                    errMessage = GS::UniString::Printf ("Failed to change item %d,%d of array parameter %s of element with guid %T", i1, i2, change.name.ToCStr (), APIGuidToString (elemGuid).ToPrintf ());
                    return err;
                }

                // The parameter script may have changed other parameters in response, exactly as
                // after a single-value change - re-read the block so the next item and the final
                // ACAPI_Element_Change see what the script produced.
                ACAPI_DisposeAddParHdl (&getParams.params);
                err = ACAPI_LibraryPart_GetActParameters (&getParams);
                if (err != NoError) {
                    errMessage = GS::UniString::Printf ("Failed to re-read the parameters of element with guid %T after changing %s", APIGuidToString (elemGuid).ToPrintf (), change.name.ToCStr ());
                    return err;
                }
            }
        }
    }

    return NoError;
}

// --- Marker parameters of windows, doors and skylights ---

// The marker a window, door or skylight links to (openingBase.markGuid), APINULLGuid for none and
// for any other element. The skylight's openingBase sits at another offset than the window's, so
// it is read through its own struct.
static API_Guid GetOpeningMarkerGuid (const API_Element& element)
{
    switch (GetElemTypeId (element.header)) {
        case API_WindowID:   return element.window.openingBase.markGuid;
        case API_DoorID:     return element.door.openingBase.markGuid;
        case API_SkylightID: return element.skylight.openingBase.markGuid;
        default:             return APINULLGuid;
    }
}

// Reads a window, a door or a skylight (#3579) together with its Main Marker sub-element. There is no
// ACAPI_Element_GetExt for a placed element (only ACAPI_Element_GetDefaultsExt for the tool
// default): the marker is a separate object element the opening links to with
// openingBase.markGuid, so it is read the way the opening itself is, with ACAPI_Element_Get
// and ACAPI_Element_GetMemo. `memo` is left empty: none of the opening's own memo is needed.
// `memo` and `marker.memo` are the caller's to dispose, whether or not this succeeds.
// With allowChangeMarker a Change Marker is accepted too (#2930): its marker head is the
// object element changeMarker.markerGuid names, which ACAPI_Element_ChangeExt takes as the
// ChangeMarker's marker sub-element the way it takes an opening's marker. A Change Marker
// without a head (markerComponent CloudOnly) has no marker, whatever markerGuid says.
// With a non-null `hasMarker` an element without a marker is not an error (#3236): `hasMarker`
// is set to false and `marker` is left empty.
static GSErrCode GetWindowOrDoorWithMarker (const API_Guid& elemGuid, API_Element& element, API_ElementMemo& memo, API_SubElement& marker, GS::UniString& errMessage, bool allowChangeMarker = false, bool* hasMarker = nullptr)
{
    if (hasMarker != nullptr) {
        *hasMarker = false;
    }
    element = {};
    memo = {};
    marker = {};

    element.header.guid = elemGuid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        errMessage = GS::UniString::Printf ("Not found element with guid %T!", APIGuidToString (elemGuid).ToPrintf ());
        return err;
    }

    const API_ElemTypeID elemTypeId = GetElemTypeId (element.header);
    const bool isChangeMarker = allowChangeMarker && elemTypeId == API_ChangeMarkerID;
    if (elemTypeId != API_WindowID && elemTypeId != API_DoorID && elemTypeId != API_SkylightID && !isChangeMarker) {
        if (allowChangeMarker) {
            errMessage = GS::UniString::Printf ("Element with guid %T is not a window, a door, a skylight or a change marker, only those have a marker.", APIGuidToString (elemGuid).ToPrintf ());
        } else {
            errMessage = GS::UniString::Printf ("Element with guid %T is not a window, a door or a skylight, only those have a marker.", APIGuidToString (elemGuid).ToPrintf ());
        }
        return APIERR_BADELEMENTTYPE;
    }

    // Archicad 28 and 30 keep a hidden marker head on a Change Marker that shows only its cloud
    // (markerGuid is set), Archicad 29 none (#3882): the cloud-only marker has no head either way.
    const bool isCloudOnly = isChangeMarker && element.changeMarker.markerComponent == APICMCT_CloudOnly;
    const API_Guid markerGuid = isChangeMarker ? (isCloudOnly ? APINULLGuid : element.changeMarker.markerGuid) : GetOpeningMarkerGuid (element);
    if (markerGuid == APINULLGuid) {
        if (hasMarker != nullptr) {
            return NoError;
        }
        errMessage = GS::UniString::Printf ("Element with guid %T has no marker.", APIGuidToString (elemGuid).ToPrintf ());
        return APIERR_GENERAL;
    }

    marker.subType = APISubElement_MainMarker;
    marker.subElem.header.guid = markerGuid;
    err = ACAPI_Element_Get (&marker.subElem);
    if (err == NoError) {
        err = ACAPI_Element_GetMemo (markerGuid, &marker.memo, APIMemoMask_AddPars);
    }
    if (err != NoError) {
        errMessage = GS::UniString::Printf ("Failed to get the marker of element with guid %T!", APIGuidToString (elemGuid).ToPrintf ());
        return err;
    }

    if (marker.memo.params == nullptr) {
        errMessage = GS::UniString::Printf ("Element with guid %T has no marker parameters.", APIGuidToString (elemGuid).ToPrintf ());
        return APIERR_GENERAL;
    }

    if (hasMarker != nullptr) {
        *hasMarker = true;
    }
    return NoError;
}

// Changes the marker of an opening (or a Change Marker) to `marker` and nothing else of the element.
// ACAPI_Element_ChangeExt refuses a skylight (APIERR_BADID in AC30 INT; the DevKit does not list it,
// #3946), so the marker of a skylight, an object element of its own, is changed itself.
static GSErrCode ChangeMarkerOfElement (API_Element& element, API_ElementMemo& memo, API_SubElement& marker)
{
    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    if (GetElemTypeId (element.header) == API_SkylightID && marker.subElem.header.guid != APINULLGuid) {
        ACAPI_ELEMENT_MASK_SET (mask, API_ObjectType, libInd);
        return ACAPI_Element_Change (&marker.subElem, &mask, &marker.memo, APIMemoMask_AddPars, true);
    }
    ACAPI_ELEMENT_MASK_SETFULL (marker.mask);
    return ACAPI_Element_ChangeExt (&element, &mask, &memo, 0, 1UL, &marker, true, 0);
}

// Reads the marker of the opening back after a change and checks that it kept each of
// `writtenNames` with the value in `writtenParams`. An error names the parameters it did not keep.
static GSErrCode CheckMarkerParametersKept (const API_Guid& elemGuid, API_AddParType** writtenParams, const GS::Array<GS::String>& writtenNames, GS::UniString& errMessage)
{
    API_Element element = {};
    API_ElementMemo memo = {};
    API_SubElement marker = {};
    const GS::OnExit cleanup ([&]() {
        ACAPI_DisposeElemMemoHdls (&memo);
        ACAPI_DisposeElemMemoHdls (&marker.memo);
    });
    GS::UniString readError;
    const GSErrCode err = GetWindowOrDoorWithMarker (elemGuid, element, memo, marker, readError);
    if (err != NoError) {
        errMessage = GS::UniString::Printf ("The marker of element with guid %T was changed, but could not be read back to check it: %T", APIGuidToString (elemGuid).ToPrintf (), readError.ToPrintf ());
        return err;
    }

    API_GetParamsType paramsWritten = {};
    paramsWritten.params = writtenParams;
    API_GetParamsType paramsAfter = {};
    paramsAfter.params = marker.memo.params;

    const GS::UniString notKeptNames = GetNotKeptParameterNames (paramsWritten, paramsAfter, writtenNames);
    if (!notKeptNames.IsEmpty ()) {
        errMessage = GS::UniString::Printf ("Archicad accepted the change of the marker of element with guid %T but did not keep the value of %T: reading the marker back gives another value.", APIGuidToString (elemGuid).ToPrintf (), notKeptNames.ToPrintf ());
        return APIERR_GENERAL;
    }
    return NoError;
}

static void AddMarkerLibPartDetails (GS::ObjectState& os, Int32 libInd)
{
    API_LibPart libPart = {};
    libPart.index = libInd;
    if (ACAPI_LibraryPart_Get (&libPart) == NoError) {
        os.Add ("libPart", GS::ObjectState (
            "name", GS::UniString (libPart.docu_UName),
            "parentUnID", CreateGuidObjectState (GS::UnID (libPart.parentUnID).GetMainGuid ()),
            "ownUnID", CreateGuidObjectState (GS::UnID (libPart.ownUnID).GetMainGuid ())));
    }
    delete libPart.location;
}

// The display names by parameter name, from the library part: GetGDLParametersOfElements
// takes them from there too, not from the placed element's parameter list.
static GS::HashTable<GS::String, GS::UniString> GetParameterDisplayNames (Int32 libInd)
{
    GS::HashTable<GS::String, GS::UniString> displayNames;

    double a = 0.0;
    double b = 0.0;
    Int32 addParNum = 0;
    API_AddParType** addPars = nullptr;
    if (ACAPI_LibraryPart_GetParams (libInd, &a, &b, &addParNum, &addPars) != NoError || addPars == nullptr) {
        return displayNames;
    }

    const GSSize nParams = BMGetHandleSize ((GSHandle) addPars) / sizeof (API_AddParType);
    for (GSIndex ii = 0; ii < nParams; ++ii) {
        const API_AddParType& libPartParam = (*addPars)[ii];
        if (libPartParam.typeID == APIParT_Separator) {
            continue;
        }
        const GS::String name (libPartParam.name);
        if (!displayNames.ContainsKey (name)) {
            displayNames.Add (name, GS::UniString (libPartParam.uDescname));
        }
    }
    ACAPI_DisposeAddParHdl (&addPars);

    return displayNames;
}

GS::UniString GetParameterTypeName (const API_AddParType& param)
{
    return ConvertAddParIDToString (param.typeID);
}

void AddLibPartAndGDLParameters (GS::ObjectState& os, Int32 libInd, API_AddParType** params)
{
    GS::HashTable<GS::String, GS::UniString> displayNames;
    if (libInd > 0) {
        AddMarkerLibPartDetails (os, libInd);
        displayNames = GetParameterDisplayNames (libInd);
    }

    const GSSize nParams = params != nullptr ? BMGetHandleSize ((GSHandle) params) / sizeof (API_AddParType) : 0;
    const auto& parameterListAdder = os.AddList<GS::ObjectState> ("parameters");
    for (GSIndex ii = 0; ii < nParams; ++ii) {
        const API_AddParType& actParam = (*params)[ii];
        if (actParam.typeID == APIParT_Separator) {
            continue;
        }

        GS::ObjectState parameterDetails;
        parameterDetails.Add ("name", actParam.name);
        const GS::UniString* displayName = displayNames.GetPtr (GS::String (actParam.name));
        parameterDetails.Add ("displayName", displayName != nullptr ? *displayName : GS::UniString (actParam.uDescname));
        parameterDetails.Add ("index", actParam.index);
        parameterDetails.Add ("type", ConvertAddParIDToString (actParam.typeID));
        AddValueAndDescriptions (parameterDetails, actParam);
        AddParameterFlags (parameterDetails, actParam);
        parameterListAdder (parameterDetails);
    }
}

// Writes the value of a simple (not array) parameter held in a memo or in the model view options.
// When the value does not fit the type, `problem` says why and the parameter stays as it is.
static bool SetSimpleStoredValue (API_AddParType& param, const GS::ObjectState& parameter, GS::UniString& problem)
{
    switch (param.typeID) {
        case APIParT_Integer:
        case APIParT_PenCol:
        case APIParT_LineTyp:
        case APIParT_Mater:
        case APIParT_FillPat:
        case APIParT_BuildingMaterial:
        case APIParT_Profile: {
            Int32 value = 0;
            if (!parameter.Get (ParameterValueFieldName, value)) {
                problem = "the given value is not an integer";
                return false;
            }
            param.value.real = value;
            break;
        }
        case APIParT_ColRGB:
        case APIParT_Intens:
        case APIParT_Length:
        case APIParT_RealNum:
        case APIParT_Angle: {
            double value = 0.0;
            Int32 integerValue = 0;
            if (parameter.Get (ParameterValueFieldName, value)) {
                param.value.real = value;
            } else if (parameter.Get (ParameterValueFieldName, integerValue)) {
                param.value.real = integerValue;
            } else {
                problem = "the given value is not a real number";
                return false;
            }
            break;
        }
        case APIParT_LightSw: {
            GS::String value;
            if (!parameter.Get (ParameterValueFieldName, value) || (value != "On" && value != "Off")) {
                problem = "the given value is not 'On' or 'Off'";
                return false;
            }
            param.value.real = (value == "Off" ? 0 : 1);
            break;
        }
        case APIParT_Boolean: {
            bool value = false;
            if (!parameter.Get (ParameterValueFieldName, value)) {
                problem = "the given value is not a boolean";
                return false;
            }
            param.value.real = (value ? 1 : 0);
            break;
        }
        case APIParT_CString:
        case APIParT_Title: {
            GS::UniString value;
            if (!parameter.Get (ParameterValueFieldName, value)) {
                problem = "the given value is not a string";
                return false;
            }
            // uStr is a fixed buffer of API_UAddParStrLen characters, terminator included.
            GS::ucscpy (param.value.uStr, value.ToUStr (0, GS::Min (value.GetLength (), static_cast<USize> (API_UAddParStrLen - 1))).Get ());
            break;
        }
        default:
        case APIParT_Dictionary:
            problem = "its type is not supported";
            return false;
    }
    return true;
}

bool SetStoredParameterValue (API_AddParType& param, const GS::ObjectState& parameter, GS::UniString& problem)
{
    if (param.typeMod == API_ParSimple) {
        return SetSimpleStoredValue (param, parameter, problem);
    }

    SetGDLParametersOfElementsCommand::ArrayParameterChange change;
    if (!SetGDLParametersOfElementsCommand::ParseArrayParameterValue (parameter, param.typeID, change)) {
        problem = "the given value is not a list of values of its type";
        return false;
    }

    // A flat list is the whole array, first index outer, as AddValueAndDescriptions reports it.
    const bool isString = (param.typeID == APIParT_CString || param.typeID == APIParT_Title);
    const USize givenCount = isString ? change.stringValues.GetSize () : change.numberValues.GetSize ();
    const USize itemCount = static_cast<USize> (param.dim1) * static_cast<USize> (param.dim2);
    const bool isFlat = (change.dim2 == 1 && param.dim2 > 1);
    if (param.value.array == nullptr || givenCount != itemCount || (!isFlat && (change.dim1 != param.dim1 || change.dim2 != param.dim2))) {
        problem = GS::UniString::Printf ("it has %d x %d items here and %d x %d were given", (int) param.dim1, (int) param.dim2, (int) change.dim1, (int) change.dim2);
        return false;
    }

    if (!isString) {
        for (UIndex ii = 0; ii < itemCount; ++ii) {
            ((double*) *param.value.array)[ii] = change.numberValues[ii];
        }
        return true;
    }

    // The items are consecutive null-terminated strings, so new ones need a handle of their own.
    GSSize length = 0;
    for (const GS::UniString& item : change.stringValues) {
        length += item.GetLength () + 1;
    }
    GSHandle strings = BMAllocateHandle (length * sizeof (GS::uchar_t), ALLOCATE_CLEAR, 0);
    if (strings == nullptr) {
        problem = "not enough memory for its value";
        return false;
    }
    GS::uchar_t* position = reinterpret_cast<GS::uchar_t*> (*strings);
    for (const GS::UniString& item : change.stringValues) {
        GS::ucscpy (position, item.ToUStr ().Get ());
        position += item.GetLength () + 1;
    }
    BMKillHandle (&param.value.array);
    param.value.array = strings;
    return true;
}

// Changes one parameter of a stored parameter list in place: the marker's, or a railing
// component's (ownerKind names which, for the messages). There is no parameter interface
// (ACAPI_LibraryPart_OpenParameters) for these sub-elements, so unlike the rest of
// SetGDLParametersOfElements this writes the API_AddParType the list was read with. The name of
// the parameter written goes to writtenName when it is given.
static GSErrCode SetOneStoredParameter (const GS::ObjectState& parameter, const API_Guid& elemGuid, API_AddParType** params, const char* ownerKind, GS::UniString& errMessage, GS::String* writtenName)
{
    const GSSize nParams = BMGetHandleSize ((GSHandle) params) / sizeof (API_AddParType);

    API_AddParType* actParam = nullptr;
    GS::String name;
    short index = 0;
    if (parameter.Get ("name", name)) {
        for (GSIndex ii = 0; ii < nParams; ++ii) {
            API_AddParType& candidate = (*params)[ii];
            if (candidate.typeID != APIParT_Separator && CHCompareCStrings (candidate.name, name.ToCStr ()) == 0) {
                actParam = &candidate;
                break;
            }
        }
        if (actParam == nullptr) {
            errMessage = GS::UniString::Printf ("Invalid input: %s is not a parameter of the %s of element %T", name.ToCStr (), ownerKind, APIGuidToString (elemGuid).ToPrintf ());
            return APIERR_BADPARS;
        }
    } else if (parameter.Get ("index", index)) {
        for (GSIndex ii = 0; ii < nParams; ++ii) {
            API_AddParType& candidate = (*params)[ii];
            if (candidate.typeID != APIParT_Separator && candidate.index == index) {
                actParam = &candidate;
                break;
            }
        }
        if (actParam == nullptr) {
            errMessage = GS::UniString::Printf ("Invalid input: no %s parameter with index %d for element %T", ownerKind, index, APIGuidToString (elemGuid).ToPrintf ());
            return APIERR_BADPARS;
        }
    } else {
        errMessage = "Invalid input: both name and index are missing, one of them must be set!";
        return APIERR_BADPARS;
    }

    if (!parameter.Contains (ParameterValueFieldName)) {
        errMessage = GS::UniString::Printf ("Invalid input: value is missing for %s parameter %s of element %T", ownerKind, actParam->name, APIGuidToString (elemGuid).ToPrintf ());
        return APIERR_BADPARS;
    }

    if (actParam->typeMod != API_ParSimple) {
        errMessage = GS::UniString::Printf ("Invalid input: %s is an array parameter of the %s of element %T, array %s parameters are not supported", actParam->name, ownerKind, APIGuidToString (elemGuid).ToPrintf (), ownerKind);
        return APIERR_BADPARS;
    }

    GS::UniString problem;
    if (!SetSimpleStoredValue (*actParam, parameter, problem)) {
        errMessage = GS::UniString::Printf ("Invalid input: %T for %s parameter %s of element %T", problem.ToPrintf (), ownerKind, actParam->name, APIGuidToString (elemGuid).ToPrintf ());
        return APIERR_BADPARS;
    }

    if (writtenName != nullptr) {
        *writtenName = actParam->name;
    }
    return NoError;
}

// SetGDLParametersOfElements for a railing component (post, rail, baluster, panel ...), which has
// no parameter session (ACAPI_LibraryPart_OpenParameters fails on it, #2572). The parameters are
// written to the component's own APIMemoMask_AddPars memo, the list GetGDLParametersOfElements
// reads for it, and committed with ACAPI_Element_Change on the component. The DevKit lists
// railing components neither for parameter sessions nor among the elements whose params memo
// ACAPI_Element_Change changes, so every written value is read back afterwards and one Archicad
// did not keep is reported as a failure. No Parameter Script runs here: only the given values
// change, and a dry run lists only them.
static GSErrCode SetGDLParametersOfRailingComponent (
    const API_Element& element,
    const GS::Array<GS::ObjectState>& elemGdlParameters,
    bool dryRun,
    GS::ObjectState& wouldChange,
    GS::UniString& errMessage)
{
    const API_Guid elemGuid = element.header.guid;
    const GS::UniString guidString = APIGuidToString (elemGuid);

    API_ElementMemo memo = {};
    API_ElementMemo memoBefore = {};
    const GS::OnExit memoGuard ([&] () {
        ACAPI_DisposeElemMemoHdls (&memo);
        ACAPI_DisposeElemMemoHdls (&memoBefore);
    });
    if (ACAPI_Element_GetMemo (elemGuid, &memo, APIMemoMask_AddPars) != NoError || memo.params == nullptr ||
        BMGetHandleSize ((GSHandle) memo.params) / sizeof (API_AddParType) == 0) {
        errMessage = GS::UniString::Printf ("Archicad gives no GDL parameters for the railing component with guid %T, so none can be set", guidString.ToPrintf ());
        return APIERR_GENERAL;
    }
    if (ACAPI_Element_GetMemo (elemGuid, &memoBefore, APIMemoMask_AddPars) != NoError) {
        memoBefore.params = nullptr;
    }

    GS::Array<GS::ObjectState> flatParameters;
    for (const GS::ObjectState& elemGdlParametersItem : elemGdlParameters) {
        GS::Array<GS::ObjectState> nestedParameters;
        if (elemGdlParametersItem.Get ("parameters", nestedParameters)) {
            // Legacy mode: old schema had nested list for parameters
            for (const GS::ObjectState& nestedParameter : nestedParameters) {
                flatParameters.Push (nestedParameter);
            }
        } else {
            flatParameters.Push (elemGdlParametersItem);
        }
    }

    GS::Array<GS::String> writtenNames;
    for (const GS::ObjectState& parameter : flatParameters) {
        GS::String writtenName;
        const GSErrCode err = SetOneStoredParameter (parameter, elemGuid, memo.params, "railing component", errMessage, &writtenName);
        if (err != NoError) {
            return err;
        }
        if (!writtenNames.Contains (writtenName)) {
            writtenNames.Push (writtenName);
        }
    }

    API_GetParamsType paramsBefore = {};
    paramsBefore.params = memoBefore.params;
    API_GetParamsType paramsWritten = {};
    paramsWritten.params = memo.params;

    if (dryRun) {
        // ACAPI_Element_Change refuses an element the user could not edit in Archicad either.
        if (!DescribeElementEditRefusal (APIERR_GENERAL, element.header).IsEmpty ()) {
            errMessage = GetElementChangeFailureMessage (APIERR_GENERAL, element.header);
            return APIERR_GENERAL;
        }
        wouldChange = CreateGDLParametersWouldChange (paramsBefore, paramsWritten, writtenNames);
        return NoError;
    }

    // Only the parameters change: the cleared mask leaves the component's own fields alone.
    API_Element changed = element;
    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    GSErrCode err = ACAPI_Element_Change (&changed, &mask, &memo, APIMemoMask_AddPars, true);
    if (err != NoError) {
        errMessage = GetElementChangeFailureMessage (err, element.header);
        return err;
    }

    API_ElementMemo memoAfter = {};
    const GS::OnExit memoAfterGuard ([&memoAfter] () { ACAPI_DisposeElemMemoHdls (&memoAfter); });
    err = ACAPI_Element_GetMemo (elemGuid, &memoAfter, APIMemoMask_AddPars);
    if (err != NoError || memoAfter.params == nullptr) {
        errMessage = GS::UniString::Printf ("The parameters of the railing component with guid %T were changed, but could not be read back to check them", guidString.ToPrintf ());
        return (err != NoError) ? err : APIERR_GENERAL;
    }
    API_GetParamsType paramsAfter = {};
    paramsAfter.params = memoAfter.params;

    const GS::UniString notKeptNames = GetNotKeptParameterNames (paramsWritten, paramsAfter, writtenNames);
    if (!notKeptNames.IsEmpty ()) {
        errMessage = GS::UniString::Printf ("Archicad accepted the change of the railing component with guid %T but did not keep the value of %T: reading the parameters back gives another value. The Archicad API documents no way to change the GDL parameters of a railing component; the railing's settings may set them.", guidString.ToPrintf (), notKeptNames.ToPrintf ());
        return APIERR_GENERAL;
    }

    return NoError;
}

GetMarkerParametersOfElementsCommand::GetMarkerParametersOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetMarkerParametersOfElementsCommand::GetName () const
{
    return "GetMarkerParametersOfElements";
}

GS::Optional<GS::UniString> GetMarkerParametersOfElementsCommand::GetInputParametersSchema () const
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

GS::Optional<GS::UniString> GetMarkerParametersOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "markerParametersOfElements": {
            "type": "array",
            "description": "The marker of each given element, in the order of the input, or an error for an element that is not a window, a door, a skylight or a change marker, or has no marker (a change marker with only a cloud).",
            "items": {
                "type": "object",
                "oneOf": [
                    {
                        "$ref": "#/MarkerParametersOfElement"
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
        "markerParametersOfElements"
    ]
})";
}

GS::ObjectState GetMarkerParametersOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& markerParametersListAdder = response.AddList<GS::ObjectState> ("markerParametersOfElements");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            markerParametersListAdder (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }
        const API_Guid elemGuid = GetGuidFromObjectState (*elementId);

        API_Element apiElement = {};
        API_ElementMemo memo = {};
        API_SubElement marker = {};
        const GS::OnExit cleanup ([&]() {
            ACAPI_DisposeElemMemoHdls (&memo);
            ACAPI_DisposeElemMemoHdls (&marker.memo);
        });

        GS::UniString errMessage;
        const GSErrCode err = GetWindowOrDoorWithMarker (elemGuid, apiElement, memo, marker, errMessage, true);
        if (err != NoError) {
            markerParametersListAdder (CreateErrorResponse (err, errMessage));
            continue;
        }

        GS::ObjectState markerParameters;
        AddLibPartAndGDLParameters (markerParameters, marker.subElem.object.libInd, marker.memo.params);
        markerParametersListAdder (markerParameters);
    }

    return response;
}

SetMarkerParametersOfElementsCommand::SetMarkerParametersOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetMarkerParametersOfElementsCommand::GetName () const
{
    return "SetMarkerParametersOfElements";
}

GS::Optional<GS::UniString> SetMarkerParametersOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "elementsWithMarkerParameters": {
            "type": "array",
            "description": "The elements with the marker parameters to change.",
            "items": {
                "$ref": "#/ElementWithMarkerParameters"
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "elementsWithMarkerParameters"
    ]
})";
}

GS::Optional<GS::UniString> SetMarkerParametersOfElementsCommand::GetRawResponseSchema () const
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

// An element of a hotlinked module cannot be changed in the host project: Archicad refuses the
// change and ACAPI_Element_ChangeExt only answers a general error. So the setters refuse it first,
// before the marker is looked at, with a message that says why and where to change it. Reading its
// marker works as for any opening.
static GSErrCode RefuseElementFromHotlink (const API_Guid& elemGuid, GS::UniString& errMessage)
{
    API_Elem_Head header = {};
    header.guid = elemGuid;
    if (ACAPI_Element_GetHeader (&header) != NoError || header.hotlinkGuid == APINULLGuid) {
        return NoError;
    }
    errMessage = GS::UniString::Printf ("Element with guid %T comes from a hotlinked module, so its marker cannot be changed in this project; change it in the module's source file and update the hotlink.", APIGuidToString (elemGuid).ToPrintf ());
    return APIERR_BADPARS;
}

GS::ObjectState SetMarkerParametersOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elementsWithMarkerParameters;
    parameters.Get ("elementsWithMarkerParameters", elementsWithMarkerParameters);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ElementChangeReporter changeReporter;
    for (const GS::ObjectState& elementWithMarkerParameters : elementsWithMarkerParameters) {
        const GS::ObjectState* elementId = elementWithMarkerParameters.Get ("elementId");
        if (elementId != nullptr) {
            changeReporter.Add (GetGuidFromObjectState (*elementId));
        }
    }

    ACAPI_CallUndoableCommand ("Set Marker Parameters of Elements", [&]() -> GSErrCode {
        for (const GS::ObjectState& elementWithMarkerParameters : elementsWithMarkerParameters) {
            const GS::ObjectState* elementId = elementWithMarkerParameters.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }
            const API_Guid elemGuid = GetGuidFromObjectState (*elementId);

            GS::Array<GS::ObjectState> markerParameters;
            elementWithMarkerParameters.Get ("markerParameters", markerParameters);

            API_Element element = {};
            API_ElementMemo memo = {};
            API_SubElement marker = {};
            const GS::OnExit cleanup ([&]() {
                ACAPI_DisposeElemMemoHdls (&memo);
                ACAPI_DisposeElemMemoHdls (&marker.memo);
            });

            GS::UniString errMessage;
            GSErrCode err = RefuseElementFromHotlink (elemGuid, errMessage);
            if (err == NoError) {
                err = GetWindowOrDoorWithMarker (elemGuid, element, memo, marker, errMessage, true);
            }

            GS::Array<GS::String> writtenNames;
            for (const GS::ObjectState& parameter : markerParameters) {
                if (err != NoError) {
                    break;
                }
                GS::String writtenName;
                err = SetOneStoredParameter (parameter, elemGuid, marker.memo.params, "marker", errMessage, &writtenName);
                if (err == NoError && !writtenNames.Contains (writtenName)) {
                    writtenNames.Push (writtenName);
                }
            }

            if (err == NoError) {
                // Only the marker changes: the cleared mask and the empty memo mask leave the
                // opening's (or the Change Marker's) own fields and memo alone, and the marker goes back whole with the
                // parameters changed above - as ApplyWindowOrDoorFavoriteToDefaults hands a
                // favorite's marker to ACAPI_Element_ChangeDefaultsExt with a full mask.
                err = ChangeMarkerOfElement (element, memo, marker);
                if (err != NoError) {
                    errMessage = GS::UniString::Printf ("Failed to change the marker of element with guid %T", APIGuidToString (elemGuid).ToPrintf ());
                } else if (GetElemTypeId (element.header) == API_SkylightID) {
                    // The skylight's marker is read back (#3579): a value it did not keep fails.
                    err = CheckMarkerParametersKept (element.header.guid != APINULLGuid ? element.header.guid : elemGuid, marker.memo.params, writtenNames, errMessage);
                }
            }

            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, errMessage));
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

// The symbols a Stair shows on the floor plan and on the reflected ceiling plan are marker sub-elements of the
// Stair, found by their flag. The API gives a placed Stair only their number (nFPDMarkers, nRCPDMarkers), so
// they are reached in the tool defaults.
struct StairSymbolKind
{
    const char*         name;
    UInt32              flag;
};

static const StairSymbolKind StairSymbolKinds[] = {
    { "Grid",           APISubElemFlag_GridMarker },
    { "BreakMark",      APISubElemFlag_BreakMarkMarker },
    { "WalkingLine",    APISubElemFlag_WalkingLineMarker },
    { "Numbering",      APISubElemFlag_NumberingMarker },
    { "UpDownText",     APISubElemFlag_UpDownTextMarker },
    { "Description",    APISubElemFlag_DescriptionMarker },
};

struct StairSymbolView
{
    const char*         name;
    API_SubElementType  subType;
};

static const StairSymbolView StairSymbolViews[] = {
    { "FloorPlan",              APISubElement_StairFPDMarker },
    { "ReflectedCeilingPlan",   APISubElement_StairRCPDMarker },
};

// Reads the Stair tool defaults with one symbol. Archicad answers an error for a symbol the view does not
// have (the reflected ceiling plan has no numbering and no up/down text). The caller disposes both memos.
static GSErrCode GetStairDefaultsWithSymbol (const StairSymbolView& view, const StairSymbolKind& kind, API_Element& stair, API_ElementMemo& memo, API_SubElement& symbol)
{
    stair = {};
#ifdef ServerMainVers_2600
    stair.header.type = API_StairID;
#else
    stair.header.typeID = API_StairID;
#endif
    symbol.subType = view.subType;
    symbol.subElemFlags = kind.flag;
    const GSErrCode err = ACAPI_Element_GetDefaultsExt (&stair, &memo, 1UL, &symbol);
    if (err == NoError && symbol.memo.params == nullptr) {
        return APIERR_GENERAL;
    }
    return err;
}

// Archicad 30 INT refuses the sub-element with APIERR_BADPARS when its own mask is set, and takes its parameter
// list with the mask cleared. The mask of the stair is cleared too: only the symbol changes.
static GSErrCode ChangeStairSymbolOfDefaults (API_Element& stair, API_ElementMemo& memo, API_SubElement& symbol)
{
    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    ACAPI_ELEMENT_MASK_CLEAR (symbol.mask);
    return ACAPI_Element_ChangeDefaultsExt (&stair, &memo, &mask, 1UL, &symbol);
}

GetStairSymbolParametersOfDefaultsCommand::GetStairSymbolParametersOfDefaultsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetStairSymbolParametersOfDefaultsCommand::GetName () const
{
    return "GetStairSymbolParametersOfDefaults";
}

GS::Optional<GS::UniString> GetStairSymbolParametersOfDefaultsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "view": {
            "$ref": "#/StairSymbolViewType",
            "description": "Optional. Only the symbols of this view are returned."
        },
        "symbol": {
            "$ref": "#/StairSymbolType",
            "description": "Optional. Only this symbol is returned."
        },
        "parameterNames": {
            "type": "array",
            "description": "Optional. Only the parameters with these GDL variable names are returned (case-insensitive). A name a symbol does not have is left out.",
            "items": {
                "type": "string"
            }
        }
    },
    "additionalProperties": false
})";
}

GS::Optional<GS::UniString> GetStairSymbolParametersOfDefaultsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "symbols": {
            "type": "array",
            "description": "The symbols of the Stair tool defaults. A symbol a view does not have is left out.",
            "items": {
                "$ref": "#/StairSymbolParameters"
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "symbols"
    ]
})";
}

GS::ObjectState GetStairSymbolParametersOfDefaultsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString onlyView;
    GS::UniString onlySymbol;
    GS::Array<GS::UniString> parameterNames;
    parameters.Get ("view", onlyView);
    parameters.Get ("symbol", onlySymbol);
    const bool namesGiven = parameters.Get ("parameterNames", parameterNames);

    GS::ObjectState response;
    const auto& symbols = response.AddList<GS::ObjectState> ("symbols");
    for (const StairSymbolView& view : StairSymbolViews) {
        for (const StairSymbolKind& kind : StairSymbolKinds) {
            API_Element stair = {};
            API_ElementMemo memo = {};
            API_SubElement symbol = {};
            const GS::OnExit cleanup ([&]() {
                ACAPI_DisposeElemMemoHdls (&memo);
                ACAPI_DisposeElemMemoHdls (&symbol.memo);
            });
            if ((!onlyView.IsEmpty () && onlyView != view.name) || (!onlySymbol.IsEmpty () && onlySymbol != kind.name)) {
                continue;
            }
            if (GetStairDefaultsWithSymbol (view, kind, stair, memo, symbol) != NoError) {
                continue;
            }
            GS::ObjectState os ("view", GS::UniString (view.name), "symbol", GS::UniString (kind.name));
            GS::ObjectState libPartAndParameters;
            AddLibPartAndGDLParameters (libPartAndParameters, symbol.subElem.object.libInd, symbol.memo.params);
            GS::ObjectState libPart;
            if (libPartAndParameters.Get ("libPart", libPart)) {
                os.Add ("libPart", libPart);
            }
            GS::Array<GS::ObjectState> allParameters;
            libPartAndParameters.Get ("parameters", allParameters);
            const auto& symbolParameters = os.AddList<GS::ObjectState> ("parameters");
            for (const GS::ObjectState& parameter : allParameters) {
                GS::UniString name;
                parameter.Get ("name", name);
                bool wanted = !namesGiven;
                for (const GS::UniString& parameterName : parameterNames) {
                    wanted = wanted || name.IsEqual (parameterName, CaseInsensitive);
                }
                if (wanted) {
                    symbolParameters (parameter);
                }
            }
            symbols (os);
        }
    }
    return response;
}

SetStairSymbolParametersOfDefaultsCommand::SetStairSymbolParametersOfDefaultsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetStairSymbolParametersOfDefaultsCommand::GetName () const
{
    return "SetStairSymbolParametersOfDefaults";
}

GS::Optional<GS::UniString> SetStairSymbolParametersOfDefaultsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "symbols": {
            "type": "array",
            "description": "The symbols to change, with their parameters.",
            "items": {
                "$ref": "#/StairSymbolParametersUpdate"
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "symbols"
    ]
})";
}

GS::Optional<GS::UniString> SetStairSymbolParametersOfDefaultsCommand::GetRawResponseSchema () const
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

static GS::ObjectState SetStairSymbolParametersOfDefaults (const GS::ObjectState& data)
{
    GS::UniString viewName;
    GS::UniString symbolName;
    data.Get ("view", viewName);
    data.Get ("symbol", symbolName);
    const StairSymbolView* view = nullptr;
    for (const StairSymbolView& candidate : StairSymbolViews) {
        if (viewName == candidate.name) {
            view = &candidate;
        }
    }
    const StairSymbolKind* kind = nullptr;
    for (const StairSymbolKind& candidate : StairSymbolKinds) {
        if (symbolName == candidate.name) {
            kind = &candidate;
        }
    }
    if (view == nullptr || kind == nullptr) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "Unknown view or symbol.");
    }

    API_Element stair = {};
    API_ElementMemo memo = {};
    API_SubElement symbol = {};
    API_Element stairBefore = {};
    API_ElementMemo memoBefore = {};
    API_SubElement symbolBefore = {};
    API_Element stairAfter = {};
    API_ElementMemo memoAfter = {};
    API_SubElement symbolAfter = {};
    const GS::OnExit cleanup ([&]() {
        ACAPI_DisposeElemMemoHdls (&memo);
        ACAPI_DisposeElemMemoHdls (&symbol.memo);
        ACAPI_DisposeElemMemoHdls (&memoBefore);
        ACAPI_DisposeElemMemoHdls (&symbolBefore.memo);
        ACAPI_DisposeElemMemoHdls (&memoAfter);
        ACAPI_DisposeElemMemoHdls (&symbolAfter.memo);
    });

    GSErrCode err = GetStairDefaultsWithSymbol (*view, *kind, stair, memo, symbol);
    if (err == NoError) {
        err = GetStairDefaultsWithSymbol (*view, *kind, stairBefore, memoBefore, symbolBefore);
    }
    if (err != NoError) {
        return CreateFailedExecutionResult (err, GS::UniString ("The Stair tool defaults have no ") + symbolName + " symbol in the view " + viewName + " (see GetStairSymbolParametersOfDefaults).");
    }

    GS::Array<GS::ObjectState> parameters;
    data.Get ("parameters", parameters);
    GS::Array<GS::String> writtenNames;
    GS::UniString errMessage;
    for (const GS::ObjectState& parameter : parameters) {
        GS::String writtenName;
        err = SetOneStoredParameter (parameter, APINULLGuid, symbol.memo.params, "stair symbol", errMessage, &writtenName);
        if (err != NoError) {
            // SetOneStoredParameter names the element of the parameter list, which the defaults do not have.
            errMessage.ReplaceAll ("element " + APIGuidToString (APINULLGuid), "the Stair tool defaults");
            return CreateFailedExecutionResult (err, errMessage);
        }
        if (!writtenNames.Contains (writtenName)) {
            writtenNames.Push (writtenName);
        }
    }

    err = ChangeStairSymbolOfDefaults (stair, memo, symbol);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Archicad refused the change of the symbol in the Stair tool defaults.");
    }

    err = GetStairDefaultsWithSymbol (*view, *kind, stairAfter, memoAfter, symbolAfter);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "The symbol of the Stair tool defaults was changed, but could not be read back to check it.");
    }
    API_GetParamsType paramsWritten = {};
    paramsWritten.params = symbol.memo.params;
    API_GetParamsType paramsAfter = {};
    paramsAfter.params = symbolAfter.memo.params;
    const GS::UniString notKeptNames = GetNotKeptParameterNames (paramsWritten, paramsAfter, writtenNames);
    if (!notKeptNames.IsEmpty ()) {
        const bool putBack = ChangeStairSymbolOfDefaults (stairBefore, memoBefore, symbolBefore) == NoError;
        return CreateFailedExecutionResult (APIERR_GENERAL, GS::UniString ("Archicad did not keep the value of ") + notKeptNames +
            (putBack ? ". The symbol was put back as it was." : ". The symbol could not be put back as it was."));
    }
    return CreateSuccessfulExecutionResult ();
}

GS::ObjectState SetStairSymbolParametersOfDefaultsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> symbols;
    parameters.Get ("symbols", symbols);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    ACAPI_CallUndoableCommand ("Set Stair Symbol Parameters of Defaults", [&]() -> GSErrCode {
        for (const GS::ObjectState& symbol : symbols) {
            executionResults (SetStairSymbolParametersOfDefaults (symbol));
        }
        return NoError;
    });
    return response;
}

GetGDLParametersOfLibraryPartsCommand::GetGDLParametersOfLibraryPartsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetGDLParametersOfLibraryPartsCommand::GetName () const
{
    return "GetGDLParametersOfLibraryParts";
}

GS::Optional<GS::UniString> GetGDLParametersOfLibraryPartsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "libraryParts": {
            "type": "array",
            "description": "The library parts to read the default GDL parameters of.",
            "items": {
                "$ref": "#/LibraryPartGDLParameterQuery"
            }
        },
        "parameterNames": {
            "type": "array",
            "description": "Optional. Only the parameters with these GDL variable names are returned (case-insensitive), in the order of the library part, as GetGDLParametersOfElements does. A name a library part does not have is left out. All parameters are returned when it is not given, the ones a subtype inherits from its parents included.",
            "items": {
                "type": "string"
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "libraryParts"
    ]
})";
}

GS::Optional<GS::UniString> GetGDLParametersOfLibraryPartsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "gdlParametersOfLibraryParts": {
            "type": "array",
            "description": "The default GDL parameters of each given library part, in the order of the input, or an error for a name that no loaded library part has.",
            "items": {
                "type": "object",
                "oneOf": [
                    {
                        "$ref": "#/LibraryPartGDLParameters"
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
        "gdlParametersOfLibraryParts"
    ]
})";
}

// Reads the parameter list stored in the library part with ACAPI_LibraryPart_GetParams, the same
// call that fills a window's or door's parameters when CreateWindows/CreateDoors place it by
// libraryPartName. Nothing is placed and the tool defaults are not changed.
GS::ObjectState GetGDLParametersOfLibraryPartsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> libraryParts;
    parameters.Get ("libraryParts", libraryParts);
    GS::Array<GS::UniString> requestedNames;
    const GS::Array<GS::UniString>* parameterNames = parameters.Get ("parameterNames", requestedNames) ? &requestedNames : nullptr;

    GS::ObjectState response;
    const auto& libPartParametersListAdder = response.AddList<GS::ObjectState> ("gdlParametersOfLibraryParts");

    for (const GS::ObjectState& libraryPart : libraryParts) {
        GS::UniString libName;
        if (!libraryPart.Get ("libraryPartName", libName) || libName.IsEmpty ()) {
            libPartParametersListAdder (CreateErrorResponse (APIERR_BADPARS, "libraryPartName is missing"));
            continue;
        }

        const auto SearchLibPart = [] (const GS::UniString& name, API_LibPart& libPart) -> GSErrCode {
            libPart = {};
            const USize maxNameLength = sizeof (libPart.docu_UName) / sizeof (libPart.docu_UName[0]) - 1;
            GS::ucscpy (libPart.docu_UName, name.ToUStr (0, GS::Min (name.GetLength (), maxNameLength)).Get ());
            const GSErrCode searchErr = ACAPI_LibraryPart_Search (&libPart, false, true);
            delete libPart.location;
            libPart.location = nullptr;
            return searchErr;
        };

        API_LibPart libPart = {};
        GSErrCode err = SearchLibPart (libName, libPart);
        // The library part name has no file extension; accept the file name as GetAvailableLibraryParts
        // returns it and SetLibraryPartParameters takes it, too.
        GS::UniString lowerName = libName;
        lowerName.SetToLowerCase ();
        if (err != NoError && libName.GetLength () > 4 && lowerName.EndsWith (".gsm")) {
            API_LibPart libPartWithoutExtension = {};
            if (SearchLibPart (GS::UniString (libName.GetSubstring (0, libName.GetLength () - 4)), libPartWithoutExtension) == NoError) {
                libPart = libPartWithoutExtension;
                err = NoError;
            }
        }
        if (err != NoError) {
            libPartParametersListAdder (CreateErrorResponse (err, GS::UniString::Printf ("Not found library part with name '%T'", libName.ToPrintf ())));
            continue;
        }

        double a = 0.0;
        double b = 0.0;
        Int32 addParNum = 0;
        API_AddParType** addPars = nullptr;
        err = ACAPI_LibraryPart_GetParams (libPart.index, &a, &b, &addParNum, &addPars);
        const GS::OnExit cleanup ([&]() {
            if (addPars != nullptr) {
                ACAPI_DisposeAddParHdl (&addPars);
            }
        });
        if (err != NoError || addPars == nullptr) {
            libPartParametersListAdder (CreateErrorResponse (err != NoError ? err : APIERR_GENERAL, GS::UniString::Printf ("Failed to get the parameters of library part '%T'", libName.ToPrintf ())));
            continue;
        }

        GS::ObjectState libPartParameters;
        AddMarkerLibPartDetails (libPartParameters, libPart.index);

        const GSSize nParams = BMGetHandleSize ((GSHandle) addPars) / sizeof (API_AddParType);
        const auto& parameterListAdder = libPartParameters.AddList<GS::ObjectState> ("parameters");
        for (GSIndex ii = 0; ii < nParams; ++ii) {
            const API_AddParType& libPartParam = (*addPars)[ii];
            if (libPartParam.typeID == APIParT_Separator || !IsRequestedParameter (parameterNames, libPartParam.name)) {
                continue;
            }

            GS::ObjectState parameterDetails;
            parameterDetails.Add ("name", libPartParam.name);
            parameterDetails.Add ("displayName", GS::UniString (libPartParam.uDescname));
            parameterDetails.Add ("index", libPartParam.index);
            parameterDetails.Add ("type", ConvertAddParIDToString (libPartParam.typeID));
            AddValueAndDescriptions (parameterDetails, libPartParam);
            AddParameterFlags (parameterDetails, libPartParam);
            parameterListAdder (parameterDetails);
        }

        libPartParametersListAdder (libPartParameters);
    }

    return response;
}

SetMarkerLibraryPartOfElementsCommand::SetMarkerLibraryPartOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetMarkerLibraryPartOfElementsCommand::GetName () const
{
    return "SetMarkerLibraryPartOfElements";
}

GS::Optional<GS::UniString> SetMarkerLibraryPartOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "elementsWithMarkerLibraryPart": {
            "type": "array",
            "description": "The elements with the library part their marker should use: Windows, Doors, Skylights, Sections, Elevations, Interior Elevations, Details and Worksheets. A Window, Door or Skylight without a marker gets one with this library part; a Section, Elevation or Interior Elevation that shows no marker of the kind given gets none.",
            "items": {
                "type": "object",
                "properties": {
                    "elementId": {
                        "$ref": "#/ElementId"
                    },
                    "libraryPartName": {
                        "type": "string",
                        "description": "The name of the library part the marker should use, as GetMarkerParametersOfElements, GetDetailsOfElements (the libPart of the marker's own id) and GetAvailableLibraryParts report it. It has to be a marker library part: Archicad's marker parent for the element's type, a library part of the subtype the marker's present library part is in (Sections, Elevations, Interior Elevations, Details and Worksheets), or a library part derived from one of them. Any other library part is refused."
                    },
                    "marker": {
                        "type": "string",
                        "enum": [
                            "Main",
                            "StoryHandle",
                            "Common"
                        ],
                        "description": "Which marker of the element to change. Main (the default): the marker of a Window, Door, Skylight, Detail or Worksheet, the section marker of a Section, Elevation or Interior Elevation segment on the floor plan (its start, middle and end marker all take this library part). StoryHandle: the story handle marker of a Section, Elevation or Interior Elevation segment. Common: the common marker of an Interior Elevation."
                    },
                    "segmentIndex": {
                        "type": "integer",
                        "minimum": 0,
                        "description": "For an Interior Elevation with marker Main or StoryHandle, required: the index of the segment whose marker to change, as in the segments of GetDetailsOfElements. Not allowed for any other element or marker."
                    }
                },
                "additionalProperties": false,
                "required": [
                    "elementId",
                    "libraryPartName"
                ]
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "elementsWithMarkerLibraryPart"
    ]
})";
}

GS::Optional<GS::UniString> SetMarkerLibraryPartOfElementsCommand::GetRawResponseSchema () const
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

// Finds the library part named `libName` by its name only, as ResolveLibraryPartName does. The
// typeID that ACAPI_LibraryPart_Get returns for the marker's current part does not tell a marker
// from other parts (Archicad reports APILib_ObjectID for every part), and given to the search it
// made even the marker's own name not found.
static GSErrCode SearchMarkerLibraryPart (const GS::UniString& libName, API_LibPart& libPart)
{
    libPart = {};
    const USize maxNameLength = sizeof (libPart.docu_UName) / sizeof (libPart.docu_UName[0]) - 1;
    GS::ucscpy (libPart.docu_UName, libName.ToUStr (0, GS::Min (libName.GetLength (), maxNameLength)).Get ());
    GSErrCode err = ACAPI_LibraryPart_Search (&libPart, false, true);
    delete libPart.location;
    libPart.location = nullptr;
    return err;
}

// Whether libPart can be the marker of the opening: Archicad's marker parent for the opening's type
// (ACAPI_LibraryPart_GetMarkerParent) or a library part derived from it. The typeID of a marker part
// is APILib_ObjectID like that of any object, so only the ancestry tells a marker from a chair.
static GSErrCode GetMarkerParentOf (API_ElemTypeID typeID, API_LibPart& markerParent)
{
    markerParent = {};
#ifdef ServerMainVers_2700
    GSErrCode err = ACAPI_LibraryPart_GetMarkerParent (API_ElemType (typeID), markerParent);
#elif ServerMainVers_2600
    GSErrCode err = ACAPI_Goodies_GetMarkerParent (API_ElemType (typeID), markerParent);
#else
    GSErrCode err = ACAPI_Goodies (APIAny_GetMarkerParentID, (void*) &typeID, (void*) &markerParent);
#endif
    delete markerParent.location;
    markerParent.location = nullptr;
    return err;
}

// Whether libPart is the library part with the unique ID `ancestor` or one derived from it.
static bool IsLibraryPartOrSubtypeOf (const API_LibPart& libPart, const char* ancestor)
{
    if (strcmp (libPart.ownUnID, ancestor) == 0) {
        return true;
    }
#ifdef ServerMainVers_2700
    return ACAPI_LibraryPart_CheckLibPartSubtypeOf (libPart.ownUnID, ancestor) == NoError;
#else
    return ACAPI_Goodies (APIAny_CheckLibPartSubtypeOfID, (void*) libPart.ownUnID, (void*) ancestor) == NoError;
#endif
}

static bool IsMarkerLibraryPartOf (const API_Element& opening, const API_LibPart& libPart)
{
    const API_ElemTypeID openingTypeId = GetElemTypeId (opening.header);
    API_LibPart markerParent = {};
    GSErrCode err = GetMarkerParentOf (openingTypeId, markerParent);
    if (err != NoError && openingTypeId == API_SkylightID) {
        // The DevKit does not say whether skylights have a marker parent of their own; their
        // markers are window/door/skylight markers (BuiltInLibrary's WindowDoorSkylightMarker), so
        // the window's marker parent is taken when the skylight has none (#3579).
        err = GetMarkerParentOf (API_WindowID, markerParent);
    }
    if (err != NoError) {
        return false;
    }
    return IsLibraryPartOrSubtypeOf (libPart, markerParent.parentUnID[0] != '\0' ? markerParent.parentUnID : markerParent.ownUnID);
}

// The marker object a window or door without a marker gets (#3236): the marker of the opening
// tool's defaults (its pens and other object settings), as CreateWindows and
// CreateDoors place it. When the tool defaults have no marker to read (the tool's Dimension
// Marker is set to none, or its library part is missing), a bare object with the library part's
// own pens, as PrepareWindowOrDoorDefaults fills in an unset pen. The caller sets libInd and
// the parameters. `marker.memo` is the caller's to dispose.
static void PrepareNewMarkerOfOpening (const API_Element& opening, API_SubElement& marker)
{
    API_Element defaults = {};
    API_ElementMemo defaultsMemo = {};
#ifdef ServerMainVers_2600
    defaults.header.type = opening.header.type;
#else
    defaults.header.typeID = opening.header.typeID;
#endif
    marker = {};
    marker.subType = APISubElement_MainMarker;
    const GSErrCode err = ACAPI_Element_GetDefaultsExt (&defaults, &defaultsMemo, 1UL, &marker);
    ACAPI_DisposeElemMemoHdls (&defaultsMemo);
    if (err != NoError) {
        ACAPI_DisposeElemMemoHdls (&marker.memo);
        marker = {};
        marker.subType = APISubElement_MainMarker;
#ifdef ServerMainVers_2600
        marker.subElem.header.type = API_ObjectID;
#else
        marker.subElem.header.typeID = API_ObjectID;
#endif
    }

    // A marker of its own: none of the defaults' links to an existing element.
    marker.subElem.header.guid = APINULLGuid;
    marker.subElem.header.floorInd = opening.header.floorInd;
    if (marker.subElem.object.pen <= 0) {
        marker.subElem.object.pen = 166;
        marker.subElem.object.useObjPens = true;
    }
}

// The library part with this name, when it can be the marker of the opening (only its type counts).
static GSErrCode FindMarkerLibraryPartFor (const API_Element& opening, const GS::UniString& libName, API_LibPart& libPart, GS::UniString& errMessage)
{
    const API_ElemTypeID openingTypeId = GetElemTypeId (opening.header);
    const char* openingKind = openingTypeId == API_WindowID ? "Window" : (openingTypeId == API_DoorID ? "Door" : "Skylight");
    GSErrCode err = SearchMarkerLibraryPart (libName, libPart);
    if (err != NoError) {
        errMessage = GS::UniString::Printf ("Not found marker library part with name '%T' for a %s", libName.ToPrintf (), openingKind);
        return err;
    }

    // The search fills in the index; the unique ID the ancestry check needs comes with the full record.
    err = ACAPI_LibraryPart_Get (&libPart);
    delete libPart.location;
    libPart.location = nullptr;
    if (err != NoError || !IsMarkerLibraryPartOf (opening, libPart)) {
        errMessage = GS::UniString::Printf ("'%T' is not a marker library part for a %s", libName.ToPrintf (), openingKind);
        return APIERR_BADPARS;
    }
    return NoError;
}

// Gives the marker this library part with the library part's own default parameters, as
// PrepareWindowOrDoorDefaults gives them to a marker built from the marker parent.
static GSErrCode SetLibraryPartOfMarker (const API_LibPart& libPart, API_SubElement& marker, GS::UniString& errMessage)
{
    double a = 0.0;
    double b = 0.0;
    Int32 addParNum = 0;
    API_AddParType** addPars = nullptr;
    const GSErrCode err = ACAPI_LibraryPart_GetParams (libPart.index, &a, &b, &addParNum, &addPars);
    if (err != NoError || addPars == nullptr) {
        if (addPars != nullptr) {
            ACAPI_DisposeAddParHdl (&addPars);
        }
        errMessage = GS::UniString::Printf ("Failed to get the parameters of library part '%T'", GS::UniString (libPart.docu_UName).ToPrintf ());
        return err != NoError ? err : APIERR_GENERAL;
    }
    if (marker.memo.params != nullptr) {
        ACAPI_DisposeAddParHdl (&marker.memo.params);
    }
    marker.memo.params = addPars;
    marker.subElem.object.libInd = libPart.index;
    return NoError;
}

GSErrCode PrepareNewMarkerWithLibraryPart (const API_Element& opening, const GS::UniString& libName, API_SubElement& marker, GS::UniString& errMessage)
{
    API_LibPart libPart = {};
    const GSErrCode err = FindMarkerLibraryPartFor (opening, libName, libPart, errMessage);
    if (err != NoError) {
        return err;
    }
    ACAPI_DisposeElemMemoHdls (&marker.memo);
    PrepareNewMarkerOfOpening (opening, marker);
    return SetLibraryPartOfMarker (libPart, marker, errMessage);
}

// --- Markers of Sections, Elevations, Interior Elevations, Details and Worksheets (#4611) ---
//
// These markers are object elements of their own (the ids GetSectionsAndElevationsDetails and
// GetDetailsOfElements give), but ACAPI_Element_Change refuses them. ACAPI_Element_ChangeParameters on
// the marker itself changes them and leaves the owner as it was, as SetGDLParametersOfElements does it
// (#4604). The DevKit (API_CutPlaneType) changes them together with their owner, with
// ACAPI_Element_ChangeExt and the marker as a sub-element (Do_ChangeElem, Do_ChangeInteriorElevation).
// In Archicad 30 that answered NoError and kept nothing for an Elevation and for the common marker of an
// Interior Elevation, and changing a segment's marker set the common marker's size to 0 and its pen to 1
// (#3567, #4625). So it is only the second try, and never for those two. Everything is read back: the
// markers must use the new library part, and the owner's marker settings must be as they were. When
// they are not, the owner is put back.

enum class ViewMarkerKind {
    Main,
    StoryHandle,
    Common
};

static bool IsViewMarkerOwner (API_ElemTypeID typeId)
{
    return typeId == API_CutPlaneID || typeId == API_ElevationID || typeId == API_InteriorElevationID ||
        typeId == API_DetailID || typeId == API_WorksheetID;
}

static const char* GetViewMarkerKindName (ViewMarkerKind kind)
{
    switch (kind) {
        case ViewMarkerKind::StoryHandle: return "story handle marker";
        case ViewMarkerKind::Common:      return "common marker";
        default:                          return "marker";
    }
}

static GSSize CountInteriorElevationSegments (const API_ElementMemo& memo)
{
    return memo.intElevSegments != nullptr ? BMGetPtrSize (reinterpret_cast<GSPtr> (memo.intElevSegments)) / sizeof (API_SectionSegment) : 0;
}

// The segment whose markers are changed: the one of a Section or an Elevation, the given one of an
// Interior Elevation. Null for a Detail and a Worksheet, and for a segment index out of range.
static const API_SectionSegment* GetViewMarkerSegment (const API_Element& owner, const API_ElementMemo& memo, Int32 segmentIndex)
{
    switch (GetElemTypeId (owner.header)) {
        case API_CutPlaneID:
            return &owner.cutPlane.segment;
        case API_ElevationID:
            return &owner.elevation.segment;
        case API_InteriorElevationID:
            return (segmentIndex >= 0 && segmentIndex < CountInteriorElevationSegments (memo)) ? &memo.intElevSegments[segmentIndex] : nullptr;
        default:
            return nullptr;
    }
}

// The placed marker objects of this kind: the start, middle and end marker of a section line, which
// all show the one library part of the Marker panel, its story handle marker, the common marker of an
// Interior Elevation, or the marker of a Detail or a Worksheet. Markers that are not shown (a null
// guid) are left out.
static GS::Array<API_Guid> GetViewMarkerGuids (const API_Element& owner, const API_ElementMemo& memo, ViewMarkerKind kind, Int32 segmentIndex)
{
    GS::Array<API_Guid> guids;
    const auto add = [&guids] (const API_Guid& guid) {
        if (guid != APINULLGuid && !guids.Contains (guid)) {
            guids.Push (guid);
        }
    };

    const API_ElemTypeID typeId = GetElemTypeId (owner.header);
    if (typeId == API_DetailID || typeId == API_WorksheetID) {
        if (kind == ViewMarkerKind::Main) {
            add (owner.detail.markId);
        }
        return guids;
    }
    if (kind == ViewMarkerKind::Common) {
        if (typeId == API_InteriorElevationID) {
            add (owner.interiorElevation.markerGuid);
        }
        return guids;
    }
    const API_SectionSegment* segment = GetViewMarkerSegment (owner, memo, segmentIndex);
    if (segment == nullptr) {
        return guids;
    }
    if (kind == ViewMarkerKind::Main) {
        add (segment->begMarkerId);
        add (segment->midMarkerId);
        add (segment->endMarkerId);
    } else {
        add (segment->shSymbolId);
    }
    return guids;
}

// The owner's marker settings this change must leave as they were, as "name value" texts, so two
// readings can be compared and the difference named.
static GS::Array<GS::UniString> GetViewMarkerOwnerSettings (const API_Element& owner, const API_ElementMemo& memo, Int32 segmentIndex)
{
    GS::Array<GS::UniString> settings;
    const API_ElemTypeID typeId = GetElemTypeId (owner.header);
    if (typeId == API_InteriorElevationID) {
        const API_InteriorElevationType& intElev = owner.interiorElevation;
        settings.Push (GS::UniString::Printf ("useCommonMarker %s", intElev.useCommonMarker ? "true" : "false"));
        settings.Push (GS::UniString::Printf ("commonMarkerPenIndex %d", static_cast<int> (intElev.markerPen)));
        settings.Push (GS::UniString::Printf ("commonMarkerFontIndex %d", static_cast<int> (intElev.markerFont)));
        settings.Push (GS::UniString::Printf ("commonMarkerSize %.6f", intElev.markerSize));
        settings.Push (GS::UniString::Printf ("commonMarkerTextSize %.6f", intElev.markerTextSize));
    } else if (typeId == API_DetailID || typeId == API_WorksheetID) {
        settings.Push (GS::UniString::Printf ("penIndex %d", static_cast<int> (owner.detail.pen)));
        settings.Push (GS::UniString::Printf ("angle %.6f", owner.detail.angle));
        settings.Push (GS::UniString::Printf ("isHorizontalMarker %s", owner.detail.horizontalMarker ? "true" : "false"));
    }
    const API_SectionSegment* segment = GetViewMarkerSegment (owner, memo, segmentIndex < 0 ? 0 : segmentIndex);
    if (segment != nullptr) {
        settings.Push (GS::UniString::Printf ("markerSize %.6f", segment->markerSize));
        settings.Push (GS::UniString::Printf ("storyHandleMarkerPenIndex %d", static_cast<int> (segment->shMarkerPen)));
        settings.Push (GS::UniString::Printf ("storyHandleMarkerSize %.6f", segment->shMarkerSize));
    }
    return settings;
}

static GS::UniString DescribeChangedSettings (const GS::Array<GS::UniString>& before, const GS::Array<GS::UniString>& after)
{
    GS::UniString changed;
    for (UIndex i = 0; i < before.GetSize (); ++i) {
        const GS::UniString now = i < after.GetSize () ? after[i] : GS::UniString ("(not read)");
        if (now != before[i]) {
            changed += GS::UniString (changed.IsEmpty () ? "" : ", ") + now + " (was " + before[i] + ")";
        }
    }
    return changed;
}

// Whether libPart can be one of these markers: Archicad's marker parent for the owner's type, or the
// subtype the marker's present library part is in (a story handle marker has a parent of its own),
// or a library part derived from one of them.
static bool IsViewMarkerLibraryPart (API_ElemTypeID ownerTypeId, Int32 presentLibInd, const API_LibPart& libPart)
{
    API_LibPart markerParent = {};
    if (GetMarkerParentOf (ownerTypeId, markerParent) == NoError &&
        IsLibraryPartOrSubtypeOf (libPart, markerParent.parentUnID[0] != '\0' ? markerParent.parentUnID : markerParent.ownUnID)) {
        return true;
    }

    API_LibPart present = {};
    present.index = presentLibInd;
    const bool isRead = presentLibInd > 0 && ACAPI_LibraryPart_Get (&present) == NoError;
    delete present.location;
    present.location = nullptr;
    return isRead && present.parentUnID[0] != '\0' && IsLibraryPartOrSubtypeOf (libPart, present.parentUnID);
}

// Reads the owner, with its segments for an Interior Elevation. `memo` is the caller's to dispose.
static GSErrCode GetViewMarkerOwner (const API_Guid& guid, API_Element& owner, API_ElementMemo& memo)
{
    owner = {};
    memo = {};
    owner.header.guid = guid;
    GSErrCode err = ACAPI_Element_Get (&owner);
    if (err == NoError && GetElemTypeId (owner.header) == API_InteriorElevationID) {
        err = ACAPI_Element_GetMemo (guid, &memo, APIMemoMask_SectionSegments);
    }
    return err;
}

// Reads the placed marker object as the sub-element ACAPI_Element_ChangeExt takes. `marker.memo`
// is the caller's to dispose.
static GSErrCode GetViewMarkerSubElement (const API_Guid& markerGuid, ViewMarkerKind kind, API_SubElement& marker)
{
    marker = {};
    switch (kind) {
        case ViewMarkerKind::StoryHandle: marker.subType = APISubElement_SHMarker; break;
        case ViewMarkerKind::Common:      marker.subType = APISubElement_CommonMarker; break;
        default:                          marker.subType = APISubElement_MainMarker; break;
    }
    marker.subElem.header.guid = markerGuid;
    GSErrCode err = ACAPI_Element_Get (&marker.subElem);
    if (err == NoError) {
        err = ACAPI_Element_GetMemo (markerGuid, &marker.memo, APIMemoMask_AddPars);
    }
    if (err == NoError && marker.memo.params == nullptr) {
        err = APIERR_GENERAL;
    }
    ACAPI_ELEMENT_MASK_SETFULL (marker.mask);
    return err;
}

// Gives the placed marker objects themselves the library part and the parameters of `marker`.
// ACAPI_Element_ChangeParameters skips an element the user cannot edit and answers NoError, so the
// owner is looked at first.
static GSErrCode ChangeViewMarkerObjects (const API_Element& owner, const GS::Array<API_Guid>& markerGuids, const API_SubElement& marker)
{
    if (!DescribeElementEditRefusal (APIERR_GENERAL, owner.header).IsEmpty ()) {
        return APIERR_GENERAL;
    }
    for (const API_Guid& markerGuid : markerGuids) {
        API_Element element = {};
        element.header.guid = markerGuid;
        GSErrCode err = ACAPI_Element_Get (&element);
        if (err != NoError) {
            return err;
        }
        element.object.libInd = marker.subElem.object.libInd;
        API_Element mask = {};
        ACAPI_ELEMENT_MASK_CLEAR (mask);
        ACAPI_ELEMENT_MASK_SET (mask, API_ObjectType, libInd);
        API_ElementMemo memo = {};      // the parameters stay the caller's
        memo.params = marker.memo.params;
        err = ACAPI_Element_ChangeParameters ({ markerGuid }, &element, &memo, &mask);
        if (err != NoError) {
            return err;
        }
    }
    return NoError;
}

// Whether every one of these placed marker objects uses the library part.
static bool UseLibraryPart (const GS::Array<API_Guid>& markerGuids, Int32 libInd)
{
    for (const API_Guid& markerGuid : markerGuids) {
        API_Element marker = {};
        marker.header.guid = markerGuid;
        if (ACAPI_Element_Get (&marker) != NoError || marker.object.libInd != libInd) {
            return false;
        }
    }
    return !markerGuids.IsEmpty ();
}

// Changes the marker of `kind` of the owner (the segment `segmentIndex` of an Interior Elevation) to
// `marker` together with its owner, and nothing else of the owner.
static GSErrCode ChangeViewMarker (const API_Element& owner, ViewMarkerKind kind, Int32 segmentIndex, API_SubElement& marker)
{
    API_Element element = owner;
    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    API_ElementMemo memo = {};
    const GS::OnExit memoGuard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    UInt64 memoMask = 0;
    Int32 subIndex = 0;
    if (GetElemTypeId (owner.header) == API_InteriorElevationID) {
        // The segments go along unchanged, as in SetInteriorElevationsDetails: without them Archicad
        // refused a change of the interior elevation on AC29 (#3485).
        GSErrCode err = ACAPI_Element_GetMemo (owner.header.guid, &memo, APIMemoMask_SectionSegments);
        if (err != NoError || CountInteriorElevationSegments (memo) == 0) {
            return err != NoError ? err : APIERR_GENERAL;
        }
        subIndex = kind == ViewMarkerKind::Common ? 0 : segmentIndex;
        element.interiorElevation.segment = memo.intElevSegments[subIndex];
        memoMask = APIMemoMask_SectionSegments;
    }
    return ACAPI_Element_ChangeExt (&element, &mask, &memo, memoMask, 1UL, &marker, true, subIndex);
}

// Writes the owner's marker settings GetViewMarkerOwnerSettings compares back as they are in
// `original`, with ACAPI_Element_ChangeParameters, which SetInteriorElevationsDetails found to keep
// the common marker where ACAPI_Element_ChangeExt did not (#3567).
static GSErrCode PutBackViewMarkerOwnerSettings (const API_Element& original, const API_ElementMemo& originalMemo, Int32 segmentIndex)
{
    API_Element element = original;
    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    API_SectionSegment segmentMask = {};
    ACAPI_ELEMENT_MASK_SET (segmentMask, API_SectionSegment, markerSize);
    ACAPI_ELEMENT_MASK_SET (segmentMask, API_SectionSegment, shMarkerPen);
    ACAPI_ELEMENT_MASK_SET (segmentMask, API_SectionSegment, shMarkerSize);
    switch (GetElemTypeId (original.header)) {
        case API_CutPlaneID:
            mask.cutPlane.segment = segmentMask;
            break;
        case API_ElevationID:
            mask.elevation.segment = segmentMask;
            break;
        case API_InteriorElevationID: {
            ACAPI_ELEMENT_MASK_SET (mask, API_InteriorElevationType, useCommonMarker);
            ACAPI_ELEMENT_MASK_SET (mask, API_InteriorElevationType, markerPen);
            ACAPI_ELEMENT_MASK_SET (mask, API_InteriorElevationType, markerFont);
            ACAPI_ELEMENT_MASK_SET (mask, API_InteriorElevationType, markerSize);
            ACAPI_ELEMENT_MASK_SET (mask, API_InteriorElevationType, markerTextSize);
            const API_SectionSegment* segment = GetViewMarkerSegment (original, originalMemo, segmentIndex < 0 ? 0 : segmentIndex);
            if (segment != nullptr) {
                element.interiorElevation.segment = *segment;
                mask.interiorElevation.segment = segmentMask;
            }
            break;
        }
        case API_DetailID:
        case API_WorksheetID:
            ACAPI_ELEMENT_MASK_SET (mask, API_DetailType, pen);
            ACAPI_ELEMENT_MASK_SET (mask, API_DetailType, angle);
            ACAPI_ELEMENT_MASK_SET (mask, API_DetailType, horizontalMarker);
            break;
        default:
            return APIERR_BADPARS;
    }
    return ACAPI_Element_ChangeParameters ({ original.header.guid }, &element, nullptr, &mask);
}

static GS::ObjectState SetLibraryPartOfViewMarker (const API_Guid& elemGuid, const GS::UniString& libName, ViewMarkerKind kind, const GS::Optional<Int32>& givenSegmentIndex, bool& changed)
{
    changed = false;
    const GS::UniString guidText = APIGuidToString (elemGuid);

    API_Element owner = {};
    API_ElementMemo ownerMemo = {};
    const GS::OnExit ownerMemoGuard ([&ownerMemo] () { ACAPI_DisposeElemMemoHdls (&ownerMemo); });
    GSErrCode err = GetViewMarkerOwner (elemGuid, owner, ownerMemo);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, GS::UniString::Printf ("Failed to read element with guid %T.", guidText.ToPrintf ()));
    }

    const API_ElemTypeID typeId = GetElemTypeId (owner.header);
    const bool isInteriorElevation = typeId == API_InteriorElevationID;
    const bool isDetailOrWorksheet = typeId == API_DetailID || typeId == API_WorksheetID;
    if (isDetailOrWorksheet && kind != ViewMarkerKind::Main) {
        return CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString::Printf ("Element with guid %T is a Detail or a Worksheet, which has only its marker: leave marker out or give 'Main'.", guidText.ToPrintf ()));
    }
    if (!isInteriorElevation && kind == ViewMarkerKind::Common) {
        return CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString::Printf ("Element with guid %T is not an Interior Elevation: only those have a common marker.", guidText.ToPrintf ()));
    }
    const bool takesSegment = isInteriorElevation && kind != ViewMarkerKind::Common;
    if (givenSegmentIndex.HasValue () && !takesSegment) {
        return CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString::Printf ("segmentIndex is only for the marker and the story handle marker of a segment of an Interior Elevation (element %T).", guidText.ToPrintf ()));
    }
    const GSSize nSegments = CountInteriorElevationSegments (ownerMemo);
    const Int32 segmentIndex = givenSegmentIndex.HasValue () ? *givenSegmentIndex : -1;
    if (takesSegment && (segmentIndex < 0 || segmentIndex >= nSegments)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString::Printf ("Element with guid %T is an Interior Elevation: give the segmentIndex of the segment whose %s to change, from 0 to %d, or 'Common' as marker for its common marker.",
            guidText.ToPrintf (), GetViewMarkerKindName (kind), static_cast<int> (nSegments) - 1));
    }

    const GS::Array<API_Guid> markerGuids = GetViewMarkerGuids (owner, ownerMemo, kind, segmentIndex);
    if (markerGuids.IsEmpty ()) {
        return CreateFailedExecutionResult (APIERR_GENERAL, GS::UniString::Printf ("Element with guid %T shows no %s, and Archicad adds none this way: switch it on in the element's settings first.", guidText.ToPrintf (), GetViewMarkerKindName (kind)));
    }

    API_SubElement originalMarker = {};
    API_SubElement newMarker = {};
    const GS::OnExit markerGuard ([&] () {
        ACAPI_DisposeElemMemoHdls (&originalMarker.memo);
        ACAPI_DisposeElemMemoHdls (&newMarker.memo);
    });
    err = GetViewMarkerSubElement (markerGuids[0], kind, originalMarker);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, GS::UniString::Printf ("Failed to read the %s of element with guid %T.", GetViewMarkerKindName (kind), guidText.ToPrintf ()));
    }

    API_LibPart libPart = {};
    err = SearchMarkerLibraryPart (libName, libPart);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, GS::UniString::Printf ("Not found marker library part with name '%T' (element %T)", libName.ToPrintf (), guidText.ToPrintf ()));
    }
    err = ACAPI_LibraryPart_Get (&libPart);
    delete libPart.location;
    libPart.location = nullptr;
    if (err != NoError || !IsViewMarkerLibraryPart (typeId, originalMarker.subElem.object.libInd, libPart)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString::Printf ("'%T' is not a %s library part for this element (element %T): it has to be Archicad's marker parent for the element's type, or of the subtype of the library part the %s uses now.",
            libName.ToPrintf (), GetViewMarkerKindName (kind), guidText.ToPrintf (), GetViewMarkerKindName (kind)));
    }

    // The library part each marker uses, by its guid, and the owner's marker settings, as they were.
    const auto readLibIndices = [] (const GS::Array<API_Guid>& guids) {
        GS::Array<Int32> libIndices;
        for (const API_Guid& guid : guids) {
            API_Element marker = {};
            marker.header.guid = guid;
            libIndices.Push (ACAPI_Element_Get (&marker) == NoError ? marker.object.libInd : 0);
        }
        return libIndices;
    };
    const GS::Array<Int32> libIndicesBefore = readLibIndices (markerGuids);
    bool allUseIt = true;
    for (Int32 libInd : libIndicesBefore) {
        allUseIt = allUseIt && libInd == libPart.index;
    }
    if (allUseIt) {
        // Already this library part: the markers' parameters are kept as they are.
        return CreateSuccessfulExecutionResult ();
    }
    const GS::Array<GS::UniString> settingsBefore = GetViewMarkerOwnerSettings (owner, ownerMemo, segmentIndex);

    // The marker gets the new library part with its own default parameters, as an opening's marker does.
    newMarker = originalMarker;
    newMarker.memo = {};
    GS::UniString errMessage;
    err = SetLibraryPartOfMarker (libPart, newMarker, errMessage);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, errMessage);
    }

    err = ChangeViewMarkerObjects (owner, markerGuids, newMarker);
    if (typeId != API_ElevationID && !isInteriorElevation && (err != NoError || !UseLibraryPart (markerGuids, libPart.index)) &&
        DescribeElementEditRefusal (APIERR_GENERAL, owner.header).IsEmpty ()) {
        err = ChangeViewMarker (owner, kind, segmentIndex, newMarker);
    }
    if (err != NoError) {
        return CreateFailedExecutionResult (err, GS::UniString::Printf ("Archicad refused to change the %s of element with guid %T: ", GetViewMarkerKindName (kind), guidText.ToPrintf ()) + GetElementChangeFailureMessage (err, owner.header));
    }

    // Read back: the owner keeps its guid (ACAPI_Element_ChangeExt with withdel may give its markers new ones).
    const auto readBack = [&] (GS::Array<API_Guid>& guidsAfter, GS::Array<Int32>& libIndicesAfter, GS::Array<GS::UniString>& settingsAfter) {
        API_Element ownerAfter = {};
        API_ElementMemo ownerMemoAfter = {};
        const GS::OnExit guard ([&ownerMemoAfter] () { ACAPI_DisposeElemMemoHdls (&ownerMemoAfter); });
        if (GetViewMarkerOwner (elemGuid, ownerAfter, ownerMemoAfter) != NoError) {
            return false;
        }
        guidsAfter = GetViewMarkerGuids (ownerAfter, ownerMemoAfter, kind, segmentIndex);
        libIndicesAfter = readLibIndices (guidsAfter);
        settingsAfter = GetViewMarkerOwnerSettings (ownerAfter, ownerMemoAfter, segmentIndex);
        return true;
    };

    GS::Array<API_Guid> guidsAfter;
    GS::Array<Int32> libIndicesAfter;
    GS::Array<GS::UniString> settingsAfter;
    if (!readBack (guidsAfter, libIndicesAfter, settingsAfter)) {
        changed = true;
        return CreateFailedExecutionResult (APIERR_GENERAL, GS::UniString::Printf ("The %s of element with guid %T was changed, but the element could not be read back to check it.", GetViewMarkerKindName (kind), guidText.ToPrintf ()));
    }

    GS::UniString notKept;
    if (guidsAfter.IsEmpty ()) {
        notKept = GS::UniString::Printf ("the element shows no %s when read back", GetViewMarkerKindName (kind));
    } else {
        UIndex usingIt = 0;
        for (Int32 libInd : libIndicesAfter) {
            usingIt += libInd == libPart.index ? 1 : 0;
        }
        if (usingIt != libIndicesAfter.GetSize ()) {
            notKept = GS::UniString::Printf ("%u of its %u %ss read back with another library part than '%T'",
                static_cast<unsigned> (libIndicesAfter.GetSize () - usingIt), static_cast<unsigned> (libIndicesAfter.GetSize ()), GetViewMarkerKindName (kind), libName.ToPrintf ());
        }
    }
    const GS::UniString settingsChanged = DescribeChangedSettings (settingsBefore, settingsAfter);
    if (!settingsChanged.IsEmpty ()) {
        notKept += GS::UniString (notKept.IsEmpty () ? "" : "; ") + "the element's marker settings changed with it: " + settingsChanged;
    }
    if (notKept.IsEmpty ()) {
        changed = true;
        return CreateSuccessfulExecutionResult ();
    }

    // Put back as it was, when anything reads back different from before: the markers with their
    // library part and parameters, and the owner's marker settings.
    bool differs = !settingsChanged.IsEmpty () || libIndicesAfter.GetSize () != libIndicesBefore.GetSize ();
    for (UIndex i = 0; i < libIndicesAfter.GetSize () && !differs; ++i) {
        differs = libIndicesAfter[i] != libIndicesBefore[i];
    }
    GS::UniString putBack = " Nothing had changed.";
    if (differs) {
        changed = true;
        GS::Array<API_Guid> guidsBack;
        GS::Array<Int32> libIndicesBack;
        GS::Array<GS::UniString> settingsBack;
        API_SubElement restoreMarker = originalMarker;
        restoreMarker.subElem.header.guid = guidsAfter.IsEmpty () ? APINULLGuid : guidsAfter[0];
        GSErrCode backErr = ChangeViewMarkerObjects (owner, guidsAfter, restoreMarker);
        if (typeId != API_ElevationID && !isInteriorElevation && (backErr != NoError || !UseLibraryPart (guidsAfter, originalMarker.subElem.object.libInd))) {
            backErr = ChangeViewMarker (owner, kind, segmentIndex, restoreMarker);
        }
        if (backErr == NoError && !settingsChanged.IsEmpty ()) {
            backErr = PutBackViewMarkerOwnerSettings (owner, ownerMemo, segmentIndex);
        }
        bool isBack = backErr == NoError && readBack (guidsBack, libIndicesBack, settingsBack) &&
            DescribeChangedSettings (settingsBefore, settingsBack).IsEmpty () && libIndicesBack.GetSize () == libIndicesBefore.GetSize ();
        for (UIndex i = 0; i < libIndicesBack.GetSize () && isBack; ++i) {
            isBack = libIndicesBack[i] == libIndicesBefore[i];
        }
        putBack = isBack ? GS::UniString (" The element was put back as it was.") : GS::UniString (" The element could not be put back as it was: check it in Archicad, or undo the command.");
    }
    return CreateFailedExecutionResult (APIERR_GENERAL, GS::UniString::Printf ("Archicad accepted the change of the %s of element with guid %T but did not keep it: ", GetViewMarkerKindName (kind), guidText.ToPrintf ()) + notKept + "." + putBack);
}

GS::ObjectState SetMarkerLibraryPartOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elementsWithMarkerLibraryPart;
    parameters.Get ("elementsWithMarkerLibraryPart", elementsWithMarkerLibraryPart);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ElementChangeReporter changeReporter;
    for (const GS::ObjectState& elementWithMarkerLibraryPart : elementsWithMarkerLibraryPart) {
        const GS::ObjectState* elementId = elementWithMarkerLibraryPart.Get ("elementId");
        if (elementId != nullptr) {
            changeReporter.Add (GetGuidFromObjectState (*elementId));
        }
    }

    ACAPI_CallUndoableCommand ("Set Marker Library Part of Elements", [&]() -> GSErrCode {
        for (const GS::ObjectState& elementWithMarkerLibraryPart : elementsWithMarkerLibraryPart) {
            const GS::ObjectState* elementId = elementWithMarkerLibraryPart.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }
            const API_Guid elemGuid = GetGuidFromObjectState (*elementId);

            GS::UniString libName;
            if (!elementWithMarkerLibraryPart.Get ("libraryPartName", libName) || libName.IsEmpty ()) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "libraryPartName is missing"));
                continue;
            }

            GS::UniString markerName ("Main");
            elementWithMarkerLibraryPart.Get ("marker", markerName);
            ViewMarkerKind kind = ViewMarkerKind::Main;
            if (markerName == "StoryHandle") {
                kind = ViewMarkerKind::StoryHandle;
            } else if (markerName == "Common") {
                kind = ViewMarkerKind::Common;
            } else if (markerName != "Main") {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "marker must be 'Main', 'StoryHandle' or 'Common'"));
                continue;
            }
            GS::Optional<Int32> segmentIndex;
            if (elementWithMarkerLibraryPart.Contains ("segmentIndex")) {
                Int32 index = -1;
                elementWithMarkerLibraryPart.Get ("segmentIndex", index);
                segmentIndex = index;
            }

            GS::UniString errMessage;
            GSErrCode err = RefuseElementFromHotlink (elemGuid, errMessage);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, errMessage));
                continue;
            }

            API_Elem_Head head = {};
            head.guid = elemGuid;
            if (ACAPI_Element_GetHeader (&head) == NoError && IsViewMarkerOwner (GetElemTypeId (head))) {
                bool changed = false;
                const GS::ObjectState result = SetLibraryPartOfViewMarker (elemGuid, libName, kind, segmentIndex, changed);
                if (changed) {
                    changeReporter.MarkChanged (elemGuid);
                }
                executionResults (result);
                continue;
            }
            if (kind != ViewMarkerKind::Main || segmentIndex.HasValue ()) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString::Printf ("Element with guid %T: marker 'StoryHandle' and 'Common' and segmentIndex are only for Sections, Elevations and Interior Elevations.", APIGuidToString (elemGuid).ToPrintf ())));
                continue;
            }

            API_Element element = {};
            API_ElementMemo memo = {};
            API_SubElement marker = {};
            const GS::OnExit cleanup ([&]() {
                ACAPI_DisposeElemMemoHdls (&memo);
                ACAPI_DisposeElemMemoHdls (&marker.memo);
            });

            bool hasMarker = false;
            if (err == NoError) {
                err = GetWindowOrDoorWithMarker (elemGuid, element, memo, marker, errMessage, false, &hasMarker);
            }
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, errMessage));
                continue;
            }

            API_LibPart libPart = {};
            err = FindMarkerLibraryPartFor (element, libName, libPart, errMessage);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, errMessage + GS::UniString::Printf (" (element %T)", APIGuidToString (elemGuid).ToPrintf ())));
                continue;
            }

            if (hasMarker && libPart.index == marker.subElem.object.libInd) {
                // Already this library part: the marker's parameters are kept as they are.
                executionResults (CreateSuccessfulExecutionResult ());
                continue;
            }

            // An opening without a marker gets one (#3236), built like the tool's own marker.
            if (!hasMarker) {
                ACAPI_DisposeElemMemoHdls (&marker.memo);
                PrepareNewMarkerOfOpening (element, marker);
            }

            // The parameters the marker was read with belong to its previous library part, so it
            // gets the new library part's own defaults. SetMarkerParametersOfElements changes them
            // afterwards.
            err = SetLibraryPartOfMarker (libPart, marker, errMessage);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, errMessage));
                continue;
            }

            // Only the marker changes, as in SetMarkerParametersOfElements.
            err = ChangeMarkerOfElement (element, memo, marker);
            if (err != NoError) {
                GS::UniString failure = GS::UniString::Printf ("Failed to change the marker of element with guid %T", APIGuidToString (elemGuid).ToPrintf ());
                if (!hasMarker && GetElemTypeId (element.header) == API_SkylightID) {
                    failure += ": it is a Skylight without a marker, and Archicad adds none to a Skylight that is already placed. Create it with a marker (markerLibraryPartName or favoriteName of CreateSkylights).";
                }
                executionResults (CreateFailedExecutionResult (err, failure));
                continue;
            }

            if (!hasMarker || GetElemTypeId (element.header) == API_SkylightID) {
                // Whether Archicad took the new marker: success only when the opening now links to
                // one with the new library part. Skylights are always checked, as the DevKit lists
                // windows and doors for ACAPI_Element_ChangeExt, not skylights (#3579).
                API_Element readBack = {};
                readBack.header.guid = element.header.guid != APINULLGuid ? element.header.guid : elemGuid;
                const bool readOk = ACAPI_Element_Get (&readBack) == NoError;
                const API_Guid newMarkerGuid = readOk ? GetOpeningMarkerGuid (readBack) : APINULLGuid;
                if (newMarkerGuid == APINULLGuid) {
                    executionResults (CreateFailedExecutionResult (APIERR_GENERAL, hasMarker ?
                        GS::UniString::Printf ("Archicad accepted the change but element with guid %T has no marker when read back.", APIGuidToString (elemGuid).ToPrintf ()) :
                        GS::UniString::Printf ("Archicad did not add a marker to element with guid %T, which had none.", APIGuidToString (elemGuid).ToPrintf ())));
                    continue;
                }
                API_Element newMarker = {};
                newMarker.header.guid = newMarkerGuid;
                if (ACAPI_Element_Get (&newMarker) != NoError || newMarker.object.libInd != libPart.index) {
                    executionResults (CreateFailedExecutionResult (APIERR_GENERAL, GS::UniString::Printf ("Archicad accepted the change but the marker of element with guid %T does not use '%T': reading it back gives another library part.", APIGuidToString (elemGuid).ToPrintf (), libName.ToPrintf ())));
                    continue;
                }
            }

            changeReporter.MarkChanged (elemGuid);
            executionResults (CreateSuccessfulExecutionResult ());
        }

        return NoError;
    });

    changeReporter.Report ();

    return response;
}

// --- Library part of placed elements ---

using LibPartTypeId = decltype (API_LibPart::typeID);

// The library part index of a library part based element, and the library part type a part has
// to be of to replace it. False for the other elements, and for labels that are text labels.
static bool GetLibraryPartOfElement (const API_Element& element, Int32& libInd, LibPartTypeId& libTypeId)
{
    switch (GetElemTypeId (element.header)) {
        case API_ObjectID:
            libInd = element.object.libInd;
            libTypeId = APILib_ObjectID;
            return true;
        case API_LampID:
            libInd = element.lamp.libInd;
            libTypeId = APILib_LampID;
            return true;
        case API_WindowID:
            libInd = element.window.openingBase.libInd;
            libTypeId = APILib_WindowID;
            return true;
        case API_DoorID:
            libInd = element.door.openingBase.libInd;
            libTypeId = APILib_DoorID;
            return true;
        case API_SkylightID:
            libInd = element.skylight.openingBase.libInd;
            libTypeId = APILib_SkylightID;
            return true;
        case API_ZoneID:
            libInd = element.zone.libInd;
            libTypeId = APILib_RoomID;
            return true;
        case API_LabelID:
            if (element.label.labelClass != APILblClass_Symbol) {
                return false;
            }
            libInd = element.label.u.symbol.libInd;
            libTypeId = APILib_LabelID;
            return true;
        default:
            return false;
    }
}

// The index of each main guid of the loaded library parts, read once per command call on the first
// guid lookup, so a batch does not scan every library part for each element.
struct LibraryPartGuidTable {
    bool isRead = false;
    GS::HashTable<API_Guid, Int32> indexOfGuid;
};

// The library part a search looks for: a descendant of the subtype parentUnID when that is not
// empty, else a part of libTypeId.
static void SetLibraryPartSearchAncestor (API_LibPart& libPart, LibPartTypeId libTypeId, const GS::UniString& parentUnID)
{
    if (parentUnID.IsEmpty ()) {
        libPart.typeID = libTypeId;
    } else {
        CHTruncate (parentUnID.ToCStr ().Get (), libPart.parentUnID, sizeof (libPart.parentUnID));
    }
}

// The unique ID of the Wall End subtype. Wall ends are windows (variation Wall End) whose library
// parts are not of the Window subtype, so a search with the window typeID does not find them (#2634).
GS::UniString GetWallEndSubtypeUnID ()
{
    return BL::BuiltInLibraryMainGuidContainer::GetInstance ().GetUnIDWithNullRevGuid (BL::BuiltInLibPartID::WallEndLibPartID).ToUniString ();
}

// Whether the library part libInd is of the Wall End subtype: a search for its name among the
// descendants of that subtype finds it.
static bool IsWallEndLibraryPart (Int32 libInd)
{
    if (libInd <= 0) {
        return false;
    }
    API_LibPart libPart = {};
    libPart.index = libInd;
    if (ACAPI_LibraryPart_Get (&libPart) != NoError) {
        return false;
    }
    delete libPart.location;

    API_LibPart searched = {};
    SetLibraryPartSearchAncestor (searched, APILib_WindowID, GetWallEndSubtypeUnID ());
    GS::ucscpy (searched.docu_UName, libPart.docu_UName);
    const GSErrCode err = ACAPI_LibraryPart_Search (&searched, false, false);
    delete searched.location;
    return err == NoError;
}

// The placeable library part named name, found by its name alone, when it is of libTypeId (an
// Object element also takes a lamp part, as CheckLibraryPartTypeOfElement allows). A search with
// the typeID APILib_ObjectID finds only the descendants of the Model Element ("APILib_ObjectID
// corresponds to Model Elements", ACAPinc.h at the library part searches), so it missed a
// placeable Object part of another subtype, such as the revision table of a master layout, even
// for the part it had (#4477).
static bool SearchPlaceableLibraryPartOfTypeByName (const GS::UniString& name, LibPartTypeId libTypeId, Int32& libInd)
{
    API_LibPart libPart = {};
    const USize maxNameLength = sizeof (libPart.docu_UName) / sizeof (libPart.docu_UName[0]) - 1;
    GS::ucscpy (libPart.docu_UName, name.ToUStr (0, GS::Min (name.GetLength (), maxNameLength)).Get ());
    const GSErrCode err = ACAPI_LibraryPart_Search (&libPart, false, false);
    delete libPart.location;
    libPart.location = nullptr;
    if (err != NoError || libPart.index <= 0 || libPart.missingDef || !libPart.isPlaceable) {
        return false;
    }
    const API_LibTypeID partTypeId = GetLibPartTypeId (libPart);
    if (partTypeId != libTypeId && !(libTypeId == APILib_ObjectID && partTypeId == APILib_LampID)) {
        return false;
    }
    libInd = libPart.index;
    return true;
}

// Resolves the library part given by name, index or main guid. The part has to be of libTypeId,
// or a descendant of the subtype parentUnID when that is given (wall ends), which a search with
// that typeID or parentUnID checks (see FindWindowOrDoorLibraryPart: the typeID
// ACAPI_LibraryPart_Get returns does not tell a window from an object); a part given by index or
// guid is checked by searching for its name.
static GSErrCode ResolveLibraryPart (const GS::ObjectState& libraryPart, LibPartTypeId libTypeId, const GS::UniString& parentUnID, LibraryPartGuidTable& guidTable, Int32& libInd, GS::UniString& errMessage)
{
    GS::UniString name;
    GS::UniString guid;
    Int32 index = 0;
    if (libraryPart.Get ("index", index)) {
        API_LibPart libPart = {};
        libPart.index = index;
        const GSErrCode err = ACAPI_LibraryPart_Get (&libPart);
        delete libPart.location;
        if (err != NoError) {
            errMessage = GS::UniString::Printf ("Not found library part with index %d", index);
            return err;
        }
        name = GS::UniString (libPart.docu_UName);
    } else if (libraryPart.Get ("guid", guid)) {
        guid.DeleteAll (GS::UniChar (char ('{')));
        guid.DeleteAll (GS::UniChar (char ('}')));
        const API_Guid mainGuid = APIGuidFromString (guid.ToCStr ());
        if (mainGuid == APINULLGuid) {
            errMessage = GS::UniString::Printf ("Invalid input: '%T' is not a guid", guid.ToPrintf ());
            return APIERR_BADPARS;
        }
        if (!guidTable.isRead) {
            Int32 partCount = 0;
            const GSErrCode err = ACAPI_LibraryPart_GetNum (&partCount);
            if (err != NoError) {
                errMessage = "Failed to enumerate library parts.";
                return err;
            }
            for (Int32 i = 1; i <= partCount; ++i) {
                API_LibPart libPart = {};
                libPart.index = i;
                if (ACAPI_LibraryPart_Get (&libPart) != NoError) {
                    continue;
                }
                delete libPart.location;
                const API_Guid partGuid = GSGuid2APIGuid (GS::UnID (libPart.ownUnID).GetMainGuid ());
                Int32 firstIndex = 0;
                if (!guidTable.indexOfGuid.Get (partGuid, &firstIndex)) {
                    guidTable.indexOfGuid.Put (partGuid, i);
                }
            }
            guidTable.isRead = true;
        }
        if (!guidTable.indexOfGuid.Get (mainGuid, &index)) {
            errMessage = GS::UniString::Printf ("Not found library part with guid %T", guid.ToPrintf ());
            return APIERR_BADID;
        }
        API_LibPart libPart = {};
        libPart.index = index;
        const GSErrCode err = ACAPI_LibraryPart_Get (&libPart);
        delete libPart.location;
        if (err != NoError) {
            errMessage = GS::UniString::Printf ("Not found library part with guid %T", guid.ToPrintf ());
            return err;
        }
        name = GS::UniString (libPart.docu_UName);
    } else if (!libraryPart.Get ("name", name)) {
        errMessage = "Invalid input: libraryPart has none of name, index and guid.";
        return APIERR_BADPARS;
    }

    API_LibPart libPart = {};
    SetLibraryPartSearchAncestor (libPart, libTypeId, parentUnID);
    const USize maxNameLength = sizeof (libPart.docu_UName) / sizeof (libPart.docu_UName[0]) - 1;
    GS::ucscpy (libPart.docu_UName, name.ToUStr (0, GS::Min (name.GetLength (), maxNameLength)).Get ());
    const GSErrCode err = ACAPI_LibraryPart_Search (&libPart, false, true);
    delete libPart.location;
    if (err != NoError) {
        Int32 foundIndex = 0;
        if (parentUnID.IsEmpty () && SearchPlaceableLibraryPartOfTypeByName (name, libTypeId, foundIndex)) {
            libInd = (index != 0) ? index : foundIndex;
            return NoError;
        }
        errMessage = GS::UniString::Printf ("Not found a placeable library part named '%T' of the element's type%s in the loaded libraries", name.ToPrintf (), parentUnID.IsEmpty () ? "" : " (Wall End)");
        return err;
    }

    libInd = (index != 0) ? index : libPart.index;
    return NoError;
}

// Whether the value of a parameter of the element's current parameter list can be copied onto the
// parameter of the same name of the library part opened with ACAPI_LibraryPart_OpenParameters: only
// a parameter of the same type and shape, an array only with the same dimensions (an array
// parameter cannot be resized, see ApplyArrayParameterChanges).
static bool CanCopyParameterValue (const API_AddParType& oldParam, const API_AddParType& newParam)
{
    if (oldParam.typeID != newParam.typeID || oldParam.typeMod != newParam.typeMod) {
        return false;
    }

    switch (newParam.typeID) {
        case APIParT_Integer:
        case APIParT_Length:
        case APIParT_Angle:
        case APIParT_RealNum:
        case APIParT_LightSw:
        case APIParT_ColRGB:
        case APIParT_Intens:
        case APIParT_LineTyp:
        case APIParT_Mater:
        case APIParT_FillPat:
        case APIParT_PenCol:
        case APIParT_CString:
        case APIParT_Boolean:
        case APIParT_BuildingMaterial:
        case APIParT_Profile:
            break;
        default:
            // Separators and titles have no value, dictionaries are not supported by the Archicad API yet
            return false;
    }

    if (newParam.typeMod == API_ParSimple) {
        return true;
    }
    return oldParam.dim1 == newParam.dim1 && oldParam.dim2 == newParam.dim2 && oldParam.value.array != nullptr && newParam.value.array != nullptr;
}

static void WriteParameterItem (const char* name, Int32 ind1, Int32 ind2, const GS::uchar_t* uStrValue, double realValue)
{
    API_ChangeParamType changeParam = {};
    CHTruncate (name, changeParam.name, API_NameLen);
    changeParam.ind1 = ind1;
    changeParam.ind2 = ind2;
    GS::uchar_t strValue[MaxStrValueLength] = {};
    if (uStrValue != nullptr) {
        const GS::UniString value (uStrValue);
        GS::ucscpy (strValue, value.ToUStr (0, GS::Min (value.GetLength (), MaxStrValueLength - 1)).Get ());
        changeParam.uStrValue = strValue;
    } else {
        changeParam.realValue = realValue;
    }
    // A refused value keeps the part's value. The caller reads the parameters back and writes the
    // values the part does not hold once more, so the return code is not needed here.
    ACAPI_LibraryPart_ChangeAParameter (&changeParam);
}

// Writes the value of oldParam, a parameter of the element's current parameter list, onto curParam,
// the parameter of the same name of the opened library part, through
// ACAPI_LibraryPart_ChangeAParameter as SetGDLParametersOfElements writes values, an Angle in degrees
// (ToChangeParamRealValue; the parameter lists hold radians, #4046). Each call may run
// the part's parameter script, so only the values (and array items) that differ from the part's
// current ones are written. The two have to pass CanCopyParameterValue. Returns whether anything
// was written.
static bool CopyParameterValue (const API_AddParType& oldParam, const API_AddParType& curParam)
{
    const bool isString = (curParam.typeID == APIParT_CString);
    if (curParam.typeMod == API_ParSimple) {
        if (isString) {
            if (GS::UniString (oldParam.value.uStr) == GS::UniString (curParam.value.uStr)) {
                return false;
            }
            WriteParameterItem (curParam.name, 0, 0, oldParam.value.uStr, 0.0);
        } else {
            if (oldParam.value.real == curParam.value.real) {
                return false;
            }
            WriteParameterItem (curParam.name, 0, 0, nullptr, ToChangeParamRealValue (curParam.typeID, oldParam.value.real));
        }
        return true;
    }

    bool written = false;
    Int32 itemIndex = 0;
    Int32 oldStrPos = 0;
    Int32 curStrPos = 0;
    for (Int32 i1 = 1; i1 <= oldParam.dim1; ++i1) {
        for (Int32 i2 = 1; i2 <= oldParam.dim2; ++i2) {
            if (isString) {
                // The same walk as AddValueString: consecutive null-terminated strings.
                const GS::uchar_t* oldValueStr = (reinterpret_cast<GS::uchar_t*> (*oldParam.value.array)) + oldStrPos;
                const GS::uchar_t* curValueStr = (reinterpret_cast<GS::uchar_t*> (*curParam.value.array)) + curStrPos;
                oldStrPos += GS::ucslen32 (oldValueStr) + 1;
                curStrPos += GS::ucslen32 (curValueStr) + 1;
                if (GS::UniString (oldValueStr) != GS::UniString (curValueStr)) {
                    WriteParameterItem (curParam.name, i1, i2, oldValueStr, 0.0);
                    written = true;
                }
            } else {
                const double value = ((double*) *oldParam.value.array)[itemIndex];
                const double curValue = ((double*) *curParam.value.array)[itemIndex];
                ++itemIndex;
                if (value != curValue) {
                    WriteParameterItem (curParam.name, i1, i2, nullptr, ToChangeParamRealValue (curParam.typeID, value));
                    written = true;
                }
            }
        }
    }
    return written;
}

// GDL parameter names are case-insensitive, and parts may spell the same name differently (ZZYZX, zzyzx).
static bool IsSameParameterName (const char* name1, const char* name2)
{
    return GS::UniString (name1).Compare (GS::UniString (name2), CaseInsensitive) == GS::UniString::Equal;
}

static const API_AddParType* FindParameterByName (API_AddParType** params, const char* name)
{
    const GSSize nParams = BMGetHandleSize ((GSHandle) params) / sizeof (API_AddParType);
    for (GSIndex ii = 0; ii < nParams; ++ii) {
        const API_AddParType& param = (*params)[ii];
        if (param.typeID != APIParT_Separator && IsSameParameterName (param.name, name)) {
            return &param;
        }
    }
    return nullptr;
}

// A or B as a parameter list holds it, in metres.
static GS::Optional<double> GetSizeParameter (API_AddParType** params, const char* name)
{
    const API_AddParType* param = FindParameterByName (params, name);
    if (param == nullptr || param->typeMod != API_ParSimple || param->typeID != APIParT_Length) {
        return {};
    }
    return param->value.real;
}

// Whether the library part libInd can be placed as the element: the search ResolveLibraryPart
// makes with the Object typeID also finds door, window and other parts (#3545), and Archicad then
// takes a door part for an Object without an error. A part whose type (GetLibPartTypeId, as
// GetLibraryPartTypeDetails reports it) is another element type is refused; a part reported as
// a plain Object or with no known type is left to the search, which checked it already, and an
// Object may also take a Lamp part, as it could before.
static GSErrCode CheckLibraryPartTypeOfElement (Int32 libInd, LibPartTypeId libTypeId, API_ElemTypeID elemTypeId, GS::UniString& errMessage)
{
    API_LibPart libPart = {};
    libPart.index = libInd;
    if (ACAPI_LibraryPart_Get (&libPart) != NoError) {
        return NoError;
    }
    delete libPart.location;
    libPart.location = nullptr;

    const API_LibTypeID partTypeId = GetLibPartTypeId (libPart);
    switch (partTypeId) {
        case APILib_WindowID:
        case APILib_DoorID:
        case APILib_SkylightID:
        case APILib_LampID:
        case APILib_RoomID:
        case APILib_LabelID:
            break;
        default:
            return NoError;
    }
    if (partTypeId == libTypeId || (partTypeId == APILib_LampID && elemTypeId == API_ObjectID)) {
        return NoError;
    }

    errMessage = GS::UniString::Printf ("The library part '%T' is a %T part, which cannot be placed as a %T: give a library part of the element's type.",
        GS::UniString (libPart.docu_UName).ToPrintf (), LibPartTypeIdToString (partTypeId).ToPrintf (), LibPartTypeIdToString (libTypeId).ToPrintf ());
    return APIERR_BADPARS;
}

// Whether the element, read back, has the library part libInd and its parameters can be read, as
// GetGDLParametersOfElements reads them (#4610: a Zone answered success and kept its stamp).
static bool HoldsLibraryPart (const API_Guid& elemGuid, Int32 libInd)
{
    API_Element element = {};
    element.header.guid = elemGuid;
    Int32 readLibInd = 0;
    LibPartTypeId libTypeId = {};
    if (ACAPI_Element_Get (&element) != NoError || !GetLibraryPartOfElement (element, readLibInd, libTypeId) || readLibInd != libInd) {
        return false;
    }

    API_ParamOwnerType paramOwner = {};
    paramOwner.libInd = -1;
    paramOwner.guid = elemGuid;
#ifdef ServerMainVers_2600
    paramOwner.type = element.header.type;
#else
    paramOwner.typeID = element.header.typeID;
#endif
    if (ACAPI_LibraryPart_OpenParameters (&paramOwner) != NoError) {
        return false;
    }
    API_GetParamsType getParams = {};
    const bool isRead = ACAPI_LibraryPart_GetActParameters (&getParams) == NoError && getParams.params != nullptr;
    ACAPI_LibraryPart_CloseParameters ();
    ACAPI_DisposeAddParHdl (&getParams.params);
    return isRead;
}

static GSErrCode ChangeLibraryPartOfElement (const GS::ObjectState& elementWithLibraryPart, LibraryPartGuidTable& guidTable, GS::UniString& errMessage)
{
    const GS::ObjectState* elementId = elementWithLibraryPart.Get ("elementId");
    if (elementId == nullptr) {
        errMessage = "elementId is missing";
        return APIERR_BADPARS;
    }
    const API_Guid elemGuid = GetGuidFromObjectState (*elementId);

    const GS::ObjectState* libraryPart = elementWithLibraryPart.Get ("libraryPart");
    if (libraryPart == nullptr) {
        errMessage = "libraryPart is missing";
        return APIERR_BADPARS;
    }

    bool keepParameters = true;
    bool keepSize = true;
    elementWithLibraryPart.Get ("keepParameters", keepParameters);
    elementWithLibraryPart.Get ("keepSize", keepSize);

    API_Element element = {};
    element.header.guid = elemGuid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        errMessage = GS::UniString::Printf ("Not found element with guid %T!", APIGuidToString (elemGuid).ToPrintf ());
        return err;
    }

    Int32 oldLibInd = 0;
    LibPartTypeId libTypeId = {};
    if (!GetLibraryPartOfElement (element, oldLibInd, libTypeId)) {
        errMessage = GS::UniString::Printf ("Element with guid %T is not an Object, Lamp, Window, Door, Skylight, Zone or symbol Label.", APIGuidToString (elemGuid).ToPrintf ());
        return APIERR_BADELEMENTTYPE;
    }

    // A wall end (a window whose part is of the Wall End subtype) can only get another wall end part.
    GS::UniString parentUnID;
    if (GetElemTypeId (element.header) == API_WindowID && IsWallEndLibraryPart (oldLibInd)) {
        parentUnID = GetWallEndSubtypeUnID ();
    }

    Int32 newLibInd = 0;
    err = ResolveLibraryPart (*libraryPart, libTypeId, parentUnID, guidTable, newLibInd, errMessage);
    if (err != NoError) {
        return err;
    }
    err = CheckLibraryPartTypeOfElement (newLibInd, libTypeId, GetElemTypeId (element.header), errMessage);
    if (err != NoError) {
        return err;
    }
    if (newLibInd == oldLibInd) {
        // Already the requested part: nothing to change, its parameters are kept as they are.
        return NoError;
    }

    // The element keeps its own parameter list even when its library part is missing, so the
    // values to keep are read from the element, not from its old library part. They are also what
    // is put back when Archicad does not keep the change.
    API_ElementMemo oldMemo = {};
    const GS::OnExit disposeOldMemo ([&]() { ACAPI_DisposeElemMemoHdls (&oldMemo); });
    err = ACAPI_Element_GetMemo (elemGuid, &oldMemo, APIMemoMask_AddPars);
    if (keepParameters || keepSize) {
        if (err != NoError || oldMemo.params == nullptr) {
            errMessage = GS::UniString::Printf ("Failed to read the GDL parameters of element with guid %T; set keepParameters and keepSize to false to change its library part without keeping them.", APIGuidToString (elemGuid).ToPrintf ());
            return (err != NoError) ? err : APIERR_GENERAL;
        }
    }

    const API_ElemTypeID elemTypeId = GetElemTypeId (element.header);
    GS::Optional<double> oldA;
    GS::Optional<double> oldB;
    if (keepSize) {
        if (elemTypeId == API_WindowID || elemTypeId == API_DoorID) {
            oldA = element.window.openingBase.width;
            oldB = element.window.openingBase.height;
        } else if (elemTypeId == API_SkylightID) {
            oldA = element.skylight.openingBase.width;
            oldB = element.skylight.openingBase.height;
        } else {
            // In metres, unlike xRatio/yRatio (see GetStoredSizeScale).
            oldA = GetSizeParameter (oldMemo.params, "A");
            oldB = GetSizeParameter (oldMemo.params, "B");
        }
    }

    // The new part's own A and B, which xRatio/yRatio of an object without fixed size are relative to.
    double partA = 1.0;
    double partB = 1.0;
    if (elemTypeId == API_ObjectID || elemTypeId == API_LampID) {
        double a = 0.0;
        double b = 0.0;
        Int32 addParNum = 0;
        API_AddParType** addPars = nullptr;
        if (ACAPI_LibraryPart_GetParams (newLibInd, &a, &b, &addParNum, &addPars) == NoError) {
            if (a > SizeTolerance) {
                partA = a;
            }
            if (b > SizeTolerance) {
                partB = b;
            }
        }
        if (addPars != nullptr) {
            ACAPI_DisposeAddParHdl (&addPars);
        }
    }

    // The new part's default parameters, opened by its index (no element guid), get the kept
    // values through the parameter interface, so its parameter script reconciles the others.
    API_ParamOwnerType paramOwner = {};
    paramOwner.libInd = newLibInd;
#ifdef ServerMainVers_2600
    paramOwner.type = element.header.type;
#else
    paramOwner.typeID = element.header.typeID;
#endif
    paramOwner.guid = APINULLGuid;

    err = ACAPI_LibraryPart_OpenParameters (&paramOwner);
    if (err != NoError) {
        errMessage = GS::UniString::Printf ("Failed to open the parameters of the library part with index %d", newLibInd);
        return err;
    }

    // The session is closed before the change, so that the element's own parameters can be read
    // back after it (HoldsLibraryPart); the parameters read stay ours until the end.
    API_GetParamsType getParams = {};
    bool parametersOpen = true;
    const auto closeParameters = [&]() {
        if (parametersOpen) {
            ACAPI_LibraryPart_CloseParameters ();
            parametersOpen = false;
        }
    };
    const GS::OnExit closeAndDispose ([&]() {
        closeParameters ();
        ACAPI_DisposeAddParHdl (&getParams.params);
    });

    err = ACAPI_LibraryPart_GetActParameters (&getParams);
    if (err != NoError || getParams.params == nullptr) {
        errMessage = GS::UniString::Printf ("Failed to read the parameters of the library part with index %d", newLibInd);
        return (err != NoError) ? err : APIERR_GENERAL;
    }

    // The element's parameters to keep: those the new part has with the same name, type and shape.
    // A and B are the size, which keepSize decides about.
    GS::Array<GSIndex> keptParamIndices;
    if (keepParameters) {
        const GSSize nOldParams = BMGetHandleSize ((GSHandle) oldMemo.params) / sizeof (API_AddParType);
        for (GSIndex ii = 0; ii < nOldParams; ++ii) {
            const API_AddParType& oldParam = (*oldMemo.params)[ii];
            if (oldParam.typeID == APIParT_Separator || IsSameParameterName (oldParam.name, "A") || IsSameParameterName (oldParam.name, "B")) {
                continue;
            }
            const API_AddParType* newParam = FindParameterByName (getParams.params, oldParam.name);
            if (newParam != nullptr && CanCopyParameterValue (oldParam, *newParam)) {
                keptParamIndices.Push (ii);
            }
        }
    }

    // Writes the kept values that the opened part does not hold yet, and returns whether it wrote any.
    const char* sizeNames[] = { "A", "B" };
    const GS::Optional<double>* oldSizes[] = { &oldA, &oldB };
    const auto writeKeptValues = [&]() -> bool {
        bool written = false;
        for (const GSIndex ii : keptParamIndices) {
            const API_AddParType& oldParam = (*oldMemo.params)[ii];
            const API_AddParType* curParam = FindParameterByName (getParams.params, oldParam.name);
            if (curParam != nullptr && CanCopyParameterValue (oldParam, *curParam) && CopyParameterValue (oldParam, *curParam)) {
                written = true;
            }
        }
        for (UIndex ii = 0; ii < 2; ++ii) {
            const GS::Optional<double> curSize = GetSizeParameter (getParams.params, sizeNames[ii]);
            if (oldSizes[ii]->HasValue () && curSize.HasValue () && *curSize != **oldSizes[ii]) {
                WriteParameterItem (sizeNames[ii], 0, 0, nullptr, **oldSizes[ii]);
                written = true;
            }
        }
        return written;
    };

    // The parameter script a later value runs can reset an earlier value, and a value can be
    // refused until the values it depends on are set, so after reading the parameters back, the
    // kept values the part does not hold are written once more.
    for (UIndex pass = 0; pass < 2 && writeKeptValues (); ++pass) {
        ACAPI_DisposeAddParHdl (&getParams.params);
        err = ACAPI_LibraryPart_GetActParameters (&getParams);
        if (err != NoError || getParams.params == nullptr) {
            // Committing an APIMemoMask_AddPars memo with no parameter block leaves the element's
            // parameters unreadable (see SetGDLParametersOfElements).
            errMessage = GS::UniString::Printf ("Failed to read back the parameters for element with guid %T, nothing was changed", APIGuidToString (elemGuid).ToPrintf ());
            return (err != NoError) ? err : APIERR_GENERAL;
        }
    }

    const GS::Optional<double> newSizeA = GetSizeParameter (getParams.params, "A");
    const GS::Optional<double> newSizeB = GetSizeParameter (getParams.params, "B");
    const double newA = newSizeA.HasValue () ? *newSizeA : getParams.a;
    const double newB = newSizeB.HasValue () ? *newSizeB : getParams.b;
    closeParameters ();

    const API_Element oldElement = element;
    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    switch (elemTypeId) {
        case API_ObjectID:
        case API_LampID:
            // element.lamp aliases element.object (see ApplyObjectLampDetails in ElementCreationCommands).
            element.object.libInd = newLibInd;
            element.object.xRatio = element.object.useXYFixSize ? newA : newA / partA;
            element.object.yRatio = element.object.useXYFixSize ? newB : newB / partB;
            ACAPI_ELEMENT_MASK_SET (mask, API_ObjectType, libInd);
            ACAPI_ELEMENT_MASK_SET (mask, API_ObjectType, xRatio);
            ACAPI_ELEMENT_MASK_SET (mask, API_ObjectType, yRatio);
            break;
        case API_WindowID:
        case API_DoorID:
            element.window.openingBase.libInd = newLibInd;
            element.window.openingBase.width = newA;
            element.window.openingBase.height = newB;
            ACAPI_ELEMENT_MASK_SET (mask, API_WindowType, openingBase.libInd);
            ACAPI_ELEMENT_MASK_SET (mask, API_WindowType, openingBase.width);
            ACAPI_ELEMENT_MASK_SET (mask, API_WindowType, openingBase.height);
            break;
        case API_SkylightID:
            element.skylight.openingBase.libInd = newLibInd;
            element.skylight.openingBase.width = newA;
            element.skylight.openingBase.height = newB;
            ACAPI_ELEMENT_MASK_SET (mask, API_SkylightType, openingBase.libInd);
            ACAPI_ELEMENT_MASK_SET (mask, API_SkylightType, openingBase.width);
            ACAPI_ELEMENT_MASK_SET (mask, API_SkylightType, openingBase.height);
            break;
        case API_ZoneID:
            element.zone.libInd = newLibInd;
            ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, libInd);
            break;
        case API_LabelID:
            element.label.u.symbol.libInd = newLibInd;
            ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.symbol.libInd);
            break;
        default:
            break;
    }

    API_ElementMemo memo = {};
    memo.params = getParams.params;
    err = ACAPI_Element_Change (&element, &mask, &memo, APIMemoMask_AddPars, true);
    if (err != NoError) {
        errMessage = GS::UniString::Printf ("Failed to change the library part of element with guid %T", APIGuidToString (elemGuid).ToPrintf ());
        if (elemTypeId == API_ObjectID) {
            // Reported by a tester in Archicad 28: the components of a stair (treads, risers,
            // stringers, structures) are read as Objects but cannot be changed this way.
            errMessage += ". If it is a component of a stair or railing: those are not supported, change their library part in the stair or railing settings instead.";
        }
        return err;
    }
    if (HoldsLibraryPart (elemGuid, newLibInd)) {
        return NoError;
    }

    // Reported in Archicad 30 (#4610): on a Zone the call answers NoError, but the zone keeps its
    // stamp, and its parameters, now those of the new stamp, can no longer be read. The settings
    // path, which applies a zone favorite with its stamp, is tried next; the read-back decides.
    if (elemTypeId == API_ZoneID) {
        API_Element again = element;
        if (ACAPI_Element_ChangeParameters ({ elemGuid }, &again, &memo, &mask) == NoError && HoldsLibraryPart (elemGuid, newLibInd)) {
            return NoError;
        }
    }

    // Archicad did not keep the change: the old library part and its parameters are put back.
    API_Element restored = oldElement;
    API_ElementMemo restoredMemo = {};
    restoredMemo.params = oldMemo.params;
    const bool hasOldParams = oldMemo.params != nullptr;
    const bool putBack = ACAPI_Element_Change (&restored, &mask, hasOldParams ? &restoredMemo : nullptr, hasOldParams ? APIMemoMask_AddPars : 0, true) == NoError &&
        HoldsLibraryPart (elemGuid, oldLibInd);
    errMessage = GS::UniString::Printf ("Archicad did not keep the new library part of element with guid %T: it answered success, but the element kept its old library part or its parameters could no longer be read. %T",
        APIGuidToString (elemGuid).ToPrintf (),
        GS::UniString (putBack ? "Its old library part and parameters were put back." : "Putting back its old library part and parameters failed too; undo the command to restore the element.").ToPrintf ());
    return APIERR_GENERAL;
}

ChangeLibraryPartOfElementsCommand::ChangeLibraryPartOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ChangeLibraryPartOfElementsCommand::GetName () const
{
    return "ChangeLibraryPartOfElements";
}

GS::Optional<GS::UniString> ChangeLibraryPartOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "elementsWithLibraryPart": {
            "type": "array",
            "description": "The elements with the library part to change them to. Components of stairs and railings are not supported, even when they are reported as Objects.",
            "items": {
                "$ref": "#/ElementLibraryPartChange"
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "elementsWithLibraryPart"
    ]
})";
}

GS::Optional<GS::UniString> ChangeLibraryPartOfElementsCommand::GetRawResponseSchema () const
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

GS::ObjectState ChangeLibraryPartOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elementsWithLibraryPart;
    parameters.Get ("elementsWithLibraryPart", elementsWithLibraryPart);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ElementChangeReporter changeReporter;
    for (const GS::ObjectState& elementWithLibraryPart : elementsWithLibraryPart) {
        const GS::ObjectState* elementId = elementWithLibraryPart.Get ("elementId");
        if (elementId != nullptr) {
            changeReporter.Add (GetGuidFromObjectState (*elementId));
        }
    }

    ACAPI_CallUndoableCommand ("Change Library Part of Elements", [&]() -> GSErrCode {
        LibraryPartGuidTable guidTable;
        for (const GS::ObjectState& elementWithLibraryPart : elementsWithLibraryPart) {
            GS::UniString errMessage;
            const GSErrCode err = ChangeLibraryPartOfElement (elementWithLibraryPart, guidTable, errMessage);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, errMessage));
            } else {
                changeReporter.MarkChanged (GetGuidFromObjectState (*elementWithLibraryPart.Get ("elementId")));
                executionResults (CreateSuccessfulExecutionResult ());
            }
        }

        return NoError;
    });

    changeReporter.Report ();

    return response;
}

// --- Zone stamp of the Zone tool defaults (#2780) ---
//
// Every new Zone starts from the Zone tool defaults, including their zone stamp (zone.libInd).
// A project from a template of an older Archicad can carry a default stamp that is not in the
// loaded libraries, and then Archicad refuses to create any Zone ("Failed to create new Zone"),
// whatever category or favorite CreateZones is given.

static GSErrCode GetZoneDefaults (API_Element& element, API_ElementMemo* memo)
{
    element = {};
#ifdef ServerMainVers_2600
    element.header.type   = API_ZoneID;
#else
    element.header.typeID = API_ZoneID;
#endif
    return ACAPI_Element_GetDefaults (&element, memo);
}

// The stamp with index libInd: its index, whether it is missing, and its name and main guid when
// Archicad can read the library part.
static GS::ObjectState GetZoneStampDetails (Int32 libInd)
{
    GS::ObjectState stamp;
    stamp.Add ("index", libInd);

    API_LibPart libPart = {};
    libPart.index = libInd;
    const bool isRead = libInd > 0 && ACAPI_LibraryPart_Get (&libPart) == NoError;
    delete libPart.location;
    libPart.location = nullptr;

    stamp.Add ("isMissing", !isRead || libPart.missingDef);
    if (isRead) {
        stamp.Add ("name", GS::UniString (libPart.docu_UName));
        stamp.Add ("guid", APIGuidToString (GSGuid2APIGuid (GS::UnID (libPart.ownUnID).GetMainGuid ())));
    }
    return stamp;
}

// Reads the Zone Category with the given index.
static GSErrCode GetZoneCategory (API_AttributeIndex catInd, API_Attribute& category, GS::UniString& name)
{
    category = {};
    category.header.typeID = API_ZoneCatID;
    category.header.index = catInd;
    category.header.uniStringNamePtr = &name;
    const GSErrCode err = ACAPI_Attribute_Get (&category);
    category.header.uniStringNamePtr = nullptr;
    return err;
}

// The index of the category's own stamp in the loaded libraries, found by its main guid.
static GSErrCode ResolveStampOfZoneCategory (const API_Attribute& category, const GS::UniString& categoryName, LibraryPartGuidTable& guidTable, Int32& libInd, GS::UniString& errMessage)
{
    if (category.zoneCat.stampMainGuid == APINULLGuid) {
        errMessage = GS::UniString::Printf ("The Zone Category '%T' has no zone stamp.", categoryName.ToPrintf ());
        return APIERR_BADPARS;
    }
    GS::UniString ignoredMessage;
    const GSErrCode err = ResolveLibraryPart (GS::ObjectState ("guid", APIGuidToString (category.zoneCat.stampMainGuid)), APILib_RoomID, GS::UniString (), guidTable, libInd, ignoredMessage);
    if (err != NoError) {
        errMessage = GS::UniString::Printf ("The zone stamp '%T' of the Zone Category '%T' is not in the loaded libraries.",
            GS::UniString (category.zoneCat.stampName).ToPrintf (), categoryName.ToPrintf ());
    }
    return err;
}

GetZoneStampOfDefaultsCommand::GetZoneStampOfDefaultsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetZoneStampOfDefaultsCommand::GetName () const
{
    return "GetZoneStampOfDefaults";
}

GS::Optional<GS::UniString> GetZoneStampOfDefaultsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "stamp": {
            "$ref": "#/ZoneStampOfDefaults",
            "description": "The zone stamp of the Zone tool defaults."
        },
        "category": {
            "$ref": "#/ZoneStampCategory",
            "description": "Absent when the defaults refer to no existing Zone Category."
        }
    },
    "additionalProperties": false,
    "required": [
        "stamp"
    ]
})";
}

GS::ObjectState GetZoneStampOfDefaultsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    API_Element element = {};
    const GSErrCode err = GetZoneDefaults (element, nullptr);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to read the Zone tool defaults.");
    }

    GS::ObjectState response;
    response.Add ("stamp", GetZoneStampDetails (element.zone.libInd));

    API_Attribute category = {};
    GS::UniString categoryName;
    if (GetZoneCategory (element.zone.catInd, category, categoryName) == NoError) {
        GS::ObjectState categoryDetails;
        categoryDetails.Add ("categoryAttributeId", CreateGuidObjectState (category.header.guid));
        categoryDetails.Add ("name", categoryName);
        categoryDetails.Add ("categoryCode", GS::UniString (category.zoneCat.catCode));
        categoryDetails.Add ("stampName", GS::UniString (category.zoneCat.stampName));
        categoryDetails.Add ("stampMainGuid", APIGuidToString (category.zoneCat.stampMainGuid));

        LibraryPartGuidTable guidTable;
        Int32 stampIndex = 0;
        GS::UniString ignoredMessage;
        if (ResolveStampOfZoneCategory (category, categoryName, guidTable, stampIndex, ignoredMessage) == NoError) {
            categoryDetails.Add ("stampIndex", stampIndex);
        }
        response.Add ("category", categoryDetails);
    }

    return response;
}

SetZoneStampOfDefaultsCommand::SetZoneStampOfDefaultsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetZoneStampOfDefaultsCommand::GetName () const
{
    return "SetZoneStampOfDefaults";
}

GS::Optional<GS::UniString> SetZoneStampOfDefaultsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "libraryPart": {
            "$ref": "#/LibraryPartNameIndexOrGuid",
            "description": "The new zone stamp of the Zone tool defaults, given by one of name, index or guid. It has to be a zone stamp library part in the loaded libraries. Do not combine with useStampOfCategory."
        },
        "useStampOfCategory": {
            "type": "boolean",
            "description": "When true, the Zone tool defaults get the zone stamp of their Zone Category (the one given in categoryAttributeId, else the current one), as Archicad does when a category is picked in the Zone Settings. Fails when that stamp is not in the loaded libraries. Do not combine with libraryPart."
        },
        "categoryAttributeId": {
            "$ref": "#/AttributeId",
            "description": "The new Zone Category of the Zone tool defaults. Without libraryPart or useStampOfCategory the zone stamp is kept."
        }
    },
    "additionalProperties": false
})";
}

GS::Optional<GS::UniString> SetZoneStampOfDefaultsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "executionResult": {
            "$ref": "#/ExecutionResult"
        },
        "stamp": {
            "$ref": "#/ZoneStampOfDefaults",
            "description": "The zone stamp of the Zone tool defaults, read back after the change. Present when the change succeeded."
        }
    },
    "additionalProperties": false,
    "required": [
        "executionResult"
    ]
})";
}

GS::ObjectState SetZoneStampOfDefaultsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    const GS::ObjectState* libraryPart = parameters.Get ("libraryPart");
    const GS::ObjectState* categoryAttributeId = parameters.Get ("categoryAttributeId");
    bool useStampOfCategory = false;
    parameters.Get ("useStampOfCategory", useStampOfCategory);

    if (libraryPart != nullptr && useStampOfCategory) {
        return GS::ObjectState ("executionResult", CreateFailedExecutionResult (APIERR_BADPARS, "Give either libraryPart or useStampOfCategory, not both."));
    }
    if (libraryPart == nullptr && !useStampOfCategory && categoryAttributeId == nullptr) {
        return GS::ObjectState ("executionResult", CreateFailedExecutionResult (APIERR_BADPARS, "Give libraryPart, useStampOfCategory or categoryAttributeId."));
    }

    // The memo carries the parameters of the stamp; ACAPI_Element_ChangeDefaults refuses a new
    // stamp without them, and they have to be the new stamp's own.
    API_Element element = {};
    API_ElementMemo memo = {};
    const GS::OnExit disposeMemo ([&]() { ACAPI_DisposeElemMemoHdls (&memo); });
    GSErrCode err = GetZoneDefaults (element, &memo);
    if (err != NoError) {
        return GS::ObjectState ("executionResult", CreateFailedExecutionResult (err, "Failed to read the Zone tool defaults."));
    }

    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);

    if (categoryAttributeId != nullptr) {
        API_Attribute category = {};
        category.header.typeID = API_ZoneCatID;
        category.header.guid = GetGuidFromObjectState (*categoryAttributeId);
        if (category.header.guid == APINULLGuid || ACAPI_Attribute_Get (&category) != NoError) {
            return GS::ObjectState ("executionResult", CreateFailedExecutionResult (APIERR_BADPARS, "No Zone Category attribute was found for categoryAttributeId."));
        }
        element.zone.catInd = category.header.index;
        ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, catInd);
    }

    LibraryPartGuidTable guidTable;
    Int32 newLibInd = 0;
    GS::UniString errMessage;
    if (libraryPart != nullptr) {
        err = ResolveLibraryPart (*libraryPart, APILib_RoomID, GS::UniString (), guidTable, newLibInd, errMessage);
        if (err != NoError) {
            errMessage.ReplaceAll ("of the element's type", "of the zone stamp type");
            return GS::ObjectState ("executionResult", CreateFailedExecutionResult (err, errMessage));
        }
    } else if (useStampOfCategory) {
        API_Attribute category = {};
        GS::UniString categoryName;
        if (GetZoneCategory (element.zone.catInd, category, categoryName) != NoError) {
            return GS::ObjectState ("executionResult", CreateFailedExecutionResult (APIERR_BADPARS, "The Zone tool defaults have no existing Zone Category to take the zone stamp from; give categoryAttributeId."));
        }
        err = ResolveStampOfZoneCategory (category, categoryName, guidTable, newLibInd, errMessage);
        if (err != NoError) {
            return GS::ObjectState ("executionResult", CreateFailedExecutionResult (err, errMessage));
        }
    }

    if (newLibInd != 0) {
        double a = 0.0;
        double b = 0.0;
        Int32 addParNum = 0;
        API_AddParType** addPars = nullptr;
        err = ACAPI_LibraryPart_GetParams (newLibInd, &a, &b, &addParNum, &addPars);
        if (err != NoError || addPars == nullptr) {
            if (addPars != nullptr) {
                ACAPI_DisposeAddParHdl (&addPars);
            }
            return GS::ObjectState ("executionResult", CreateFailedExecutionResult (err != NoError ? err : APIERR_GENERAL,
                GS::UniString::Printf ("Failed to get the parameters of the library part with index %d.", newLibInd)));
        }
        ACAPI_DisposeAddParHdl (&memo.params);
        memo.params = addPars;
        element.zone.libInd = newLibInd;
        ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, libInd);
    }

    // A change of the category alone needs no memo, as SetLayerOfElementDefaults changes its field.
    err = ACAPI_Element_ChangeDefaults (&element, newLibInd != 0 ? &memo : nullptr, &mask);
    if (err != NoError) {
        return GS::ObjectState ("executionResult", CreateFailedExecutionResult (err, "Failed to change the Zone tool defaults."));
    }

    GS::ObjectState response ("executionResult", CreateSuccessfulExecutionResult ());
    API_Element changed = {};
    if (GetZoneDefaults (changed, nullptr) == NoError) {
        response.Add ("stamp", GetZoneStampDetails (changed.zone.libInd));
    }
    return response;
}

GetCalculatedParametersOfCurtainWallSubElementsCommand::GetCalculatedParametersOfCurtainWallSubElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetCalculatedParametersOfCurtainWallSubElementsCommand::GetName () const
{
    return "GetCalculatedParametersOfCurtainWallSubElements";
}

GS::Optional<GS::UniString> GetCalculatedParametersOfCurtainWallSubElementsCommand::GetInputParametersSchema () const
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

GS::Optional<GS::UniString> GetCalculatedParametersOfCurtainWallSubElementsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "calculatedParametersOfElements": {
            "type": "array",
            "description": "The calculated parameters of each given element, in the order of the input, or an error for an element that is not a curtain wall frame, panel, junction or accessory.",
            "items": {
                "type": "object",
                "oneOf": [
                    {
                        "type": "object",
                        "properties": {
                            "parameters": {
                                "type": "array",
                                "description": "The GDL parameters of the sub-element as Archicad calculated them for its place in the curtain wall.",
                                "items": {
                                    "type": "object",
                                    "properties": {
                                        "name": {
                                            "type": "string",
                                            "description": "The name of the parameter."
                                        },
                                        "displayName": {
                                            "type": "string",
                                            "description": "The display name of the parameter."
                                        },
                                        "index": {
                                            "type": "integer",
                                            "description": "The index of the parameter."
                                        },
                                        "type": {
                                            "type": "string",
                                            "description": "The type of the parameter."
                                        },
                                        "dimension1": {
                                            "type": "integer",
                                            "description": "The 1st dimension of array (in case of array value)."
                                        },
                                        "dimension2": {
                                            "type": "integer",
                                            "description": "The 2nd dimension of array (in case of array value)."
                                        },
                                        "value": {
                                            "description": "The value of the parameter."
                                        },
                                        "valueDescription": {
                                            "type": "string",
                                            "description": "The value description for numeric parameter."
                                        },
                                        "itemDescriptions": {
                                            "type": "array",
                                            "description": "Per-item text labels for an array-type parameter, one per array element in dim1xdim2 order. Only present when the library part defines them.",
                                            "items": {
                                                "type": "string"
                                            }
                                        },
                                        "flags": {
                                            "type": "array",
                                            "description": "The flags of the parameter.",
                                            "items": {
                                                "type": "string",
                                                "enum": [
                                                    "Hidden",
                                                    "HiddenFromScript",
                                                    "Disabled",
                                                    "Child",
                                                    "Unique",
                                                    "Fixed",
                                                    "BoldName",
                                                    "Open"
                                                ]
                                            }
                                        }
                                    },
                                    "additionalProperties": false,
                                    "required": [
                                        "name",
                                        "displayName",
                                        "index",
                                        "type",
                                        "value",
                                        "flags"
                                    ]
                                }
                            }
                        },
                        "additionalProperties": false,
                        "required": [
                            "parameters"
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
        "calculatedParametersOfElements"
    ]
})";
}

// The library part of a curtain wall frame, panel, junction or accessory; false for any other element.
static bool GetCurtainWallSubElementLibInd (const API_Element& element, Int32& libInd)
{
    switch (GetElemTypeId (element.header)) {
        case API_CurtainWallFrameID:        libInd = element.cwFrame.libInd;        return true;
        case API_CurtainWallPanelID:        libInd = element.cwPanel.libInd;        return true;
        case API_CurtainWallJunctionID:     libInd = element.cwJunction.libInd;     return true;
        case API_CurtainWallAccessoryID:    libInd = element.cwAccessory.libInd;    return true;
        default:                            return false;
    }
}

GS::ObjectState GetCalculatedParametersOfCurtainWallSubElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& calculatedParametersListAdder = response.AddList<GS::ObjectState> ("calculatedParametersOfElements");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            calculatedParametersListAdder (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }
        const API_Guid elemGuid = GetGuidFromObjectState (*elementId);

        API_Element apiElement = {};
        apiElement.header.guid = elemGuid;
        GSErrCode err = ACAPI_Element_Get (&apiElement);
        if (err != NoError) {
            calculatedParametersListAdder (CreateErrorResponse (err, GS::UniString::Printf ("Not found element with guid %T!", APIGuidToString (elemGuid).ToPrintf ())));
            continue;
        }

        Int32 libInd = 0;
        if (!GetCurtainWallSubElementLibInd (apiElement, libInd)) {
            calculatedParametersListAdder (CreateErrorResponse (APIERR_BADELEMENTTYPE, GS::UniString::Printf ("The element with guid %T is not a curtain wall frame, panel, junction or accessory.", APIGuidToString (elemGuid).ToPrintf ())));
            continue;
        }

        API_AddParType** params = nullptr;
        const GS::OnExit cleanup ([&]() {
            if (params != nullptr) {
                ACAPI_DisposeAddParHdl (&params);
            }
        });

        err = ACAPI_CurtainWall_GetCWSubElemParams (&elemGuid, &params);
        if (err != NoError || params == nullptr) {
            calculatedParametersListAdder (CreateErrorResponse (err != NoError ? err : APIERR_GENERAL, GS::UniString::Printf ("Failed to get the calculated parameters of the element with guid %T!", APIGuidToString (elemGuid).ToPrintf ())));
            continue;
        }

        const GS::HashTable<GS::String, GS::UniString> displayNames = GetParameterDisplayNames (libInd);

        GS::ObjectState calculatedParameters;
        const GSSize nParams = BMGetHandleSize ((GSHandle) params) / sizeof (API_AddParType);
        const auto& parameterListAdder = calculatedParameters.AddList<GS::ObjectState> ("parameters");
        for (GSIndex ii = 0; ii < nParams; ++ii) {
            const API_AddParType& actParam = (*params)[ii];
            if (actParam.typeID == APIParT_Separator) {
                continue;
            }

            GS::ObjectState parameterDetails;
            parameterDetails.Add ("name", actParam.name);
            const GS::UniString* displayName = displayNames.GetPtr (GS::String (actParam.name));
            parameterDetails.Add ("displayName", displayName != nullptr ? *displayName : GS::UniString (actParam.uDescname));
            parameterDetails.Add ("index", actParam.index);
            parameterDetails.Add ("type", ConvertAddParIDToString (actParam.typeID));
            AddValueAndDescriptions (parameterDetails, actParam);
            AddParameterFlags (parameterDetails, actParam);
            parameterListAdder (parameterDetails);
        }

        calculatedParametersListAdder (calculatedParameters);
    }

    return response;
}

GetHotspotsOfElementsCommand::GetHotspotsOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetHotspotsOfElementsCommand::GetName () const
{
    return "GetHotspotsOfElements";
}

GS::Optional<GS::UniString> GetHotspotsOfElementsCommand::GetInputParametersSchema () const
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

GS::Optional<GS::UniString> GetHotspotsOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "hotspotsOfElements": {
            "type": "array",
            "description": "The hotspots of the given library part instances, in the order of the input.",
            "items": {
                "type": "object",
                "oneOf": [
                    {
                        "$ref": "#/ElementHotspots"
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
        "hotspotsOfElements"
    ]
})";
}

GS::ObjectState GetHotspotsOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& hotspotsOfElementsAdder = response.AddList<GS::ObjectState> ("hotspotsOfElements");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            hotspotsOfElementsAdder (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Element apiElement = {};
        apiElement.header.guid = GetGuidFromObjectState (*elementId);
        GSErrCode err = ACAPI_Element_Get (&apiElement);
        if (err != NoError) {
            const GS::UniString errorMsg = GS::UniString::Printf ("Not found element with guid %T!", APIGuidToString (apiElement.header.guid).ToPrintf ());
            hotspotsOfElementsAdder (CreateErrorResponse (err, errorMsg));
            continue;
        }

        const Int32 libInd = GetLibIndOfElement (apiElement);
        if (libInd <= 0) {
            const GS::UniString errorMsg = GS::UniString::Printf ("The element with guid %T is not a library part instance!", APIGuidToString (apiElement.header.guid).ToPrintf ());
            hotspotsOfElementsAdder (CreateErrorResponse (APIERR_BADPARS, errorMsg));
            continue;
        }

        Int32 nHotspots = 0;
        API_PrimHotspot** hotspots = nullptr;
        err = ACAPI_LibraryPart_GetHotspots (libInd, apiElement.header.guid, &nHotspots, &hotspots);
        if (err != NoError) {
            BMKillHandle (reinterpret_cast<GSHandle*> (&hotspots));
            const GS::UniString errorMsg = GS::UniString::Printf ("Failed to get the hotspots of element with guid %T!", APIGuidToString (apiElement.header.guid).ToPrintf ());
            hotspotsOfElementsAdder (CreateErrorResponse (err, errorMsg));
            continue;
        }

        GS::ObjectState hotspotsOfElement;
        const auto& hotspotsAdder = hotspotsOfElement.AddList<GS::ObjectState> ("hotspots");
        for (Int32 i = 0; i < nHotspots && hotspots != nullptr; ++i) {
            hotspotsAdder (Create2DCoordinateObjectState ((*hotspots)[i].loc));
        }
        BMKillHandle (reinterpret_cast<GSHandle*> (&hotspots));

        hotspotsOfElementsAdder (hotspotsOfElement);
    }

    return response;
}

RunParameterScriptOfElementsCommand::RunParameterScriptOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String RunParameterScriptOfElementsCommand::GetName () const
{
    return "RunParameterScriptOfElements";
}

GS::Optional<GS::UniString> RunParameterScriptOfElementsCommand::GetInputParametersSchema () const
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

GS::Optional<GS::UniString> RunParameterScriptOfElementsCommand::GetRawResponseSchema () const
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

GS::ObjectState RunParameterScriptOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    // Running the parameter script can change the element's parameters, so it runs in an
    // undoable command like SetGDLParametersOfElements. The mask is left at its default (0).
    // The script may also leave the element as it was, so only an element whose modification
    // stamp changed is reported to the notification clients.
    ElementChangeReporter changeReporter;
    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId != nullptr) {
            changeReporter.Add (GetGuidFromObjectState (*elementId));
        }
    }

    ACAPI_CallUndoableCommand ("Run Parameter Script of Elements", [&]() -> GSErrCode {
        for (const GS::ObjectState& element : elements) {
            const GS::ObjectState* elementId = element.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }
            const API_Guid elemGuid = GetGuidFromObjectState (*elementId);

            API_Element apiElement = {};
            apiElement.header.guid = elemGuid;
            GSErrCode err = ACAPI_Element_Get (&apiElement);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, GS::UniString::Printf ("Failed to find element with guid %T", APIGuidToString (elemGuid).ToPrintf ())));
                continue;
            }

            // Only an element placed from a library part (an object, lamp, window, door, ...) has
            // a parameter script. On another element (a wall, a slab) nothing would run, which
            // must not be reported as success.
            if (GetLibIndOfElement (apiElement) <= 0) {
                executionResults (CreateFailedExecutionResult (APIERR_BADELEMENTTYPE, GS::UniString::Printf ("Element with guid %T is a %T, which has no library part, so it has no parameter script to run", APIGuidToString (elemGuid).ToPrintf (), GetElementTypeNonLocalizedName (GetElemTypeId (apiElement.header)).ToPrintf ())));
                continue;
            }

            err = ACAPI_LibraryManagement_RunGDLParScript (&apiElement.header);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, GS::UniString::Printf ("Failed to run the parameter script of element with guid %T", APIGuidToString (elemGuid).ToPrintf ())));
                continue;
            }

            executionResults (CreateSuccessfulExecutionResult ());
        }

        return NoError;
    });

    changeReporter.Report ();

    return response;
}

// --- GDL::Parameters lists, in the format of GetGDLParametersOfElements ---

const char* const GDLParameterValuesSchema = R"({
    "type": "array",
    "description": "The GDL parameters, in the format GetGDLParametersOfElements uses. Separators, titles and dictionary parameters have no value here and are left out.",
    "items": {
        "$ref": "#/GDLParameterValue"
    }
})";

const char* const SetGDLParameterValuesSchema = R"({
    "type": "array",
    "description": "The GDL parameters to change, by name, in the format SetGDLParametersOfElements uses. The parameters left out are not changed.",
    "items": {
        "$ref": "#/GDLParameterValueUpdate"
    }
})";

#ifdef ServerMainVers_2800

// The parameter type codes of GDL::Parameters::GetVarType, the ParT_ values of GDL/GDLDefs.h.
// They differ from API_AddParID (there is no type 1), so they are listed here.
enum class GDLVarType : short {
    Integer = 0,
    Length = 2,
    Angle = 3,
    RealNum = 4,
    LightSw = 5,
    ColRGB = 6,
    Intens = 7,
    LineTyp = 8,
    Mater = 9,
    FillPat = 10,
    PenCol = 11,
    CString = 12,
    Boolean = 13,
    Separator = 14,
    Title = 15,
    BuildingMaterial = 16,
    Profile = 17,
    Dictionary = 18
};

// How a value of a type is read and written: which getter and setter of GDL::Parameters,
// and its JSON form.
enum class GDLValueKind {
    None,
    Integer,
    Number,
    OnOff,
    Boolean,
    String
};

static GDLValueKind GetGDLValueKind (short type, const char** typeName)
{
    switch (static_cast<GDLVarType> (type)) {
        case GDLVarType::Integer:          *typeName = "Integer";          return GDLValueKind::Integer;
        case GDLVarType::Length:           *typeName = "Length";           return GDLValueKind::Number;
        case GDLVarType::Angle:            *typeName = "Angle";            return GDLValueKind::Number;
        case GDLVarType::RealNum:          *typeName = "RealNumber";       return GDLValueKind::Number;
        case GDLVarType::LightSw:          *typeName = "LightSwitch";      return GDLValueKind::OnOff;
        case GDLVarType::ColRGB:           *typeName = "RGBColor";         return GDLValueKind::Number;
        case GDLVarType::Intens:           *typeName = "Intensity";        return GDLValueKind::Number;
        case GDLVarType::LineTyp:          *typeName = "LineType";         return GDLValueKind::Integer;
        case GDLVarType::Mater:            *typeName = "Material";         return GDLValueKind::Integer;
        case GDLVarType::FillPat:          *typeName = "FillPattern";      return GDLValueKind::Integer;
        case GDLVarType::PenCol:           *typeName = "PenColor";         return GDLValueKind::Integer;
        case GDLVarType::CString:          *typeName = "String";           return GDLValueKind::String;
        case GDLVarType::Boolean:          *typeName = "Boolean";          return GDLValueKind::Boolean;
        case GDLVarType::BuildingMaterial: *typeName = "BuildingMaterial"; return GDLValueKind::Integer;
        case GDLVarType::Profile:          *typeName = "Profile";          return GDLValueKind::Integer;
        default:                           *typeName = nullptr;            return GDLValueKind::None;
    }
}

// A one-dimensional array has no second dimension; its items are read and written as the
// first column, like GetGDLParametersOfElements reports them.
static Int32 GetColumnCount (Int32 dim2)
{
    return dim2 > 0 ? dim2 : 1;
}

GS::Array<GS::ObjectState> GDLParametersToObjectStates (const GDL::Parameters& gdlParameters)
{
    GS::Array<GS::ObjectState> result;
    const Int32 varNumber = gdlParameters.GetVarNumber ();
    for (Int32 index = 0; index < varNumber; ++index) {
        bool isArray = false;
        Int32 dim1 = 0;
        Int32 dim2 = 0;
        const short type = gdlParameters.GetVarType (index, &isArray, &dim1, &dim2);
        const char* typeName = nullptr;
        const GDLValueKind kind = GetGDLValueKind (type, &typeName);
        const char* name = gdlParameters.GetVarNameRef (index);
        if (kind == GDLValueKind::None || name == nullptr) {
            continue;
        }

        GS::ObjectState parameter;
        parameter.Add ("name", GS::String (name));
        parameter.Add ("type", GS::String (typeName));

        if (!isArray) {
            switch (kind) {
                case GDLValueKind::Integer:
                    parameter.Add (ParameterValueFieldName, gdlParameters.GetIntVar (index));
                    break;
                case GDLValueKind::Number:
                    parameter.Add (ParameterValueFieldName, gdlParameters.GetNumVar (index));
                    break;
                case GDLValueKind::OnOff:
                    parameter.Add (ParameterValueFieldName, GS::String (gdlParameters.GetNumVar (index) == 0.0 ? "Off" : "On"));
                    break;
                case GDLValueKind::Boolean:
                    parameter.Add (ParameterValueFieldName, gdlParameters.GetBoolVar (index));
                    break;
                case GDLValueKind::String: {
                    GS::UniString value;
                    gdlParameters.GetUStrVar (index, value);
                    parameter.Add (ParameterValueFieldName, value);
                    break;
                }
                default:
                    break;
            }
            result.Push (parameter);
            continue;
        }

        const Int32 columns = GetColumnCount (dim2);
        parameter.Add ("dimension1", dim1);
        parameter.Add ("dimension2", columns);
        switch (kind) {
            case GDLValueKind::Integer: {
                const auto& itemAdder = parameter.AddList<Int32> (ParameterValueFieldName);
                for (Int32 i1 = 1; i1 <= dim1; ++i1) {
                    for (Int32 i2 = 1; i2 <= columns; ++i2) {
                        itemAdder (gdlParameters.GetIntArrayVal (index, i1, i2));
                    }
                }
                break;
            }
            case GDLValueKind::Number: {
                const auto& itemAdder = parameter.AddList<double> (ParameterValueFieldName);
                for (Int32 i1 = 1; i1 <= dim1; ++i1) {
                    for (Int32 i2 = 1; i2 <= columns; ++i2) {
                        itemAdder (gdlParameters.GetNumArrayVal (index, i1, i2));
                    }
                }
                break;
            }
            case GDLValueKind::OnOff: {
                const auto& itemAdder = parameter.AddList<GS::String> (ParameterValueFieldName);
                for (Int32 i1 = 1; i1 <= dim1; ++i1) {
                    for (Int32 i2 = 1; i2 <= columns; ++i2) {
                        itemAdder (GS::String (gdlParameters.GetNumArrayVal (index, i1, i2) == 0.0 ? "Off" : "On"));
                    }
                }
                break;
            }
            case GDLValueKind::Boolean: {
                const auto& itemAdder = parameter.AddList<bool> (ParameterValueFieldName);
                for (Int32 i1 = 1; i1 <= dim1; ++i1) {
                    for (Int32 i2 = 1; i2 <= columns; ++i2) {
                        itemAdder (gdlParameters.GetBoolArrayVal (index, i1, i2));
                    }
                }
                break;
            }
            case GDLValueKind::String: {
                const auto& itemAdder = parameter.AddList<GS::UniString> (ParameterValueFieldName);
                for (Int32 i1 = 1; i1 <= dim1; ++i1) {
                    for (Int32 i2 = 1; i2 <= columns; ++i2) {
                        GS::UniString value;
                        gdlParameters.GetUStrArrayVal (index, i1, i2, value);
                        itemAdder (value);
                    }
                }
                break;
            }
            default:
                break;
        }
        result.Push (parameter);
    }
    return result;
}

// The values of one parameter change, read from its "value": numbers (also integers, booleans
// and On/Off as 1 or 0) or strings, one for a single value and all items for a whole array.
struct GDLValueChange {
    GS::Array<double>           numbers;
    GS::Array<GS::UniString>    strings;
    Int32                       dim1 = 1;
    Int32                       dim2 = 1;
};

static bool IsOnOff (const GS::String& value)
{
    return value == "On" || value == "Off";
}

static bool GetSingleGDLValue (const GS::ObjectState& parameter, GDLValueKind kind, GDLValueChange& change)
{
    switch (kind) {
        case GDLValueKind::Integer: {
            Int32 value = 0;
            if (!parameter.Get (ParameterValueFieldName, value)) {
                return false;
            }
            change.numbers.Push (static_cast<double> (value));
            return true;
        }
        case GDLValueKind::Number: {
            double value = 0.0;
            if (!parameter.Get (ParameterValueFieldName, value)) {
                return false;
            }
            change.numbers.Push (value);
            return true;
        }
        case GDLValueKind::OnOff: {
            GS::String value;
            if (!parameter.Get (ParameterValueFieldName, value) || !IsOnOff (value)) {
                return false;
            }
            change.numbers.Push (value == "Off" ? 0.0 : 1.0);
            return true;
        }
        case GDLValueKind::Boolean: {
            bool value = false;
            if (!parameter.Get (ParameterValueFieldName, value)) {
                return false;
            }
            change.numbers.Push (value ? 1.0 : 0.0);
            return true;
        }
        case GDLValueKind::String: {
            GS::UniString value;
            if (!parameter.Get (ParameterValueFieldName, value)) {
                return false;
            }
            change.strings.Push (value);
            return true;
        }
        default:
            return false;
    }
}

static bool GetArrayGDLValues (const GS::ObjectState& parameter, GDLValueKind kind, GDLValueChange& change)
{
    switch (kind) {
        case GDLValueKind::Integer: {
            GS::Array<Int32> values;
            if (!GetArrayValueField (parameter, values, change.dim1, change.dim2)) {
                return false;
            }
            for (Int32 value : values) {
                change.numbers.Push (static_cast<double> (value));
            }
            return true;
        }
        case GDLValueKind::Number:
            return GetNumberArrayValueField (parameter, change.numbers, change.dim1, change.dim2);
        case GDLValueKind::OnOff: {
            GS::Array<GS::String> values;
            if (!GetArrayValueField (parameter, values, change.dim1, change.dim2)) {
                return false;
            }
            for (const GS::String& value : values) {
                if (!IsOnOff (value)) {
                    return false;
                }
                change.numbers.Push (value == "Off" ? 0.0 : 1.0);
            }
            return true;
        }
        case GDLValueKind::Boolean: {
            GS::Array<bool> values;
            if (!GetArrayValueField (parameter, values, change.dim1, change.dim2)) {
                return false;
            }
            for (bool value : values) {
                change.numbers.Push (value ? 1.0 : 0.0);
            }
            return true;
        }
        case GDLValueKind::String:
            return GetArrayValueField (parameter, change.strings, change.dim1, change.dim2);
        default:
            return false;
    }
}

// Writes item `itemIndex` of `change` into the parameter: the whole parameter when it is not
// an array, otherwise its item (ind1, ind2).
static GSErrCode WriteGDLValue (GDL::Parameters& gdlParameters, Int32 index, GDLValueKind kind, bool isArray, Int32 ind1, Int32 ind2, const GDLValueChange& change, UIndex itemIndex)
{
    switch (kind) {
        case GDLValueKind::Integer: {
            const Int32 value = static_cast<Int32> (change.numbers[itemIndex]);
            return isArray ? gdlParameters.ModifyIntArrayVal (index, ind1, ind2, value) : gdlParameters.ModifyIntVar (index, value);
        }
        case GDLValueKind::Number:
        case GDLValueKind::OnOff: {
            const double value = change.numbers[itemIndex];
            return isArray ? gdlParameters.ModifyNumArrayVal (index, ind1, ind2, value) : gdlParameters.ModifyNumVar (index, value);
        }
        case GDLValueKind::Boolean: {
            const bool value = change.numbers[itemIndex] != 0.0;
            return isArray ? gdlParameters.ModifyBoolArrayVal (index, ind1, ind2, value) : gdlParameters.ModifyBoolVar (index, value);
        }
        case GDLValueKind::String: {
            const GS::UniString& value = change.strings[itemIndex];
            return isArray ? gdlParameters.ModifyUStrArrayVal (index, ind1, ind2, value) : gdlParameters.ModifyUStrVar (index, value);
        }
        default:
            return APIERR_BADPARS;
    }
}

static GSErrCode SetOneGDLParameterValue (GDL::Parameters& gdlParameters, const GS::ObjectState& parameter, GS::UniString& errMessage)
{
    GS::String name;
    if (!parameter.Get ("name", name)) {
        errMessage = "Invalid input: the name of a parameter is missing.";
        return APIERR_BADPARS;
    }
    const Int32 index = gdlParameters.GetIndexOfName (name.ToCStr ());
    if (index < 0 || index >= gdlParameters.GetVarNumber ()) {
        errMessage = GS::UniString::Printf ("Invalid input: %s is not a GDL parameter.", name.ToCStr ());
        return APIERR_BADPARS;
    }

    bool isArray = false;
    Int32 dim1 = 0;
    Int32 dim2 = 0;
    const short type = gdlParameters.GetVarType (index, &isArray, &dim1, &dim2);
    const char* typeName = nullptr;
    const GDLValueKind kind = GetGDLValueKind (type, &typeName);
    if (kind == GDLValueKind::None) {
        errMessage = GS::UniString::Printf ("Invalid input: parameter %s is a separator, a title or a dictionary, which has no value to set.", name.ToCStr ());
        return APIERR_BADPARS;
    }
    if (!parameter.Contains (ParameterValueFieldName)) {
        errMessage = GS::UniString::Printf ("Invalid input: the value of parameter %s is missing.", name.ToCStr ());
        return APIERR_BADPARS;
    }
    const GS::UniString wrongTypeMessage = GS::UniString::Printf ("Invalid input: the value of parameter %s is not a valid %s value.", name.ToCStr (), typeName);

    GDLValueChange change;
    if (parameter.IsList (ParameterValueFieldName)) {
        if (!isArray) {
            errMessage = GS::UniString::Printf ("Invalid input: %s is not an array parameter, give a single value.", name.ToCStr ());
            return APIERR_BADPARS;
        }
        if (parameter.Contains ("index1") || parameter.Contains ("index2")) {
            errMessage = GS::UniString::Printf ("Invalid input: index1 and index2 of parameter %s need a single value, not a list.", name.ToCStr ());
            return APIERR_BADPARS;
        }
        if (!GetArrayGDLValues (parameter, kind, change)) {
            errMessage = wrongTypeMessage;
            return APIERR_BADPARS;
        }

        // A flat list is the whole array, the first index outer, as it is read.
        const Int32 columns = GetColumnCount (dim2);
        const USize itemCount = static_cast<USize> (dim1) * static_cast<USize> (columns);
        const USize givenCount = (kind == GDLValueKind::String) ? change.strings.GetSize () : change.numbers.GetSize ();
        if (dim1 < 1 || givenCount != itemCount || !((change.dim1 == dim1 && change.dim2 == columns) || change.dim2 == 1)) {
            errMessage = GS::UniString::Printf ("Invalid input: array parameter %s has %d x %d items, give exactly as many values; resizing an array is not supported.", name.ToCStr (), dim1, columns);
            return APIERR_BADPARS;
        }

        UIndex itemIndex = 0;
        for (Int32 i1 = 1; i1 <= dim1; ++i1) {
            for (Int32 i2 = 1; i2 <= columns; ++i2, ++itemIndex) {
                const GSErrCode err = WriteGDLValue (gdlParameters, index, kind, true, i1, i2, change, itemIndex);
                if (err != NoError) {
                    errMessage = GS::UniString::Printf ("Failed to set item %d,%d of parameter %s.", i1, i2, name.ToCStr ());
                    return err;
                }
            }
        }
        return NoError;
    }

    if (!GetSingleGDLValue (parameter, kind, change)) {
        errMessage = wrongTypeMessage;
        return APIERR_BADPARS;
    }

    Int32 ind1 = 0;
    Int32 ind2 = 0;
    if (parameter.Contains ("index1")) {
        if (!isArray) {
            errMessage = GS::UniString::Printf ("Invalid input: %s is not an array parameter, index1 and index2 are not allowed.", name.ToCStr ());
            return APIERR_BADPARS;
        }
        const Int32 columns = GetColumnCount (dim2);
        if (!parameter.Get ("index1", ind1) || ind1 < 1 || ind1 > dim1) {
            errMessage = GS::UniString::Printf ("Invalid input: index1 must be an integer between 1 and %d for array parameter %s.", dim1, name.ToCStr ());
            return APIERR_BADPARS;
        }
        ind2 = 1;
        if (parameter.Contains ("index2") && (!parameter.Get ("index2", ind2) || ind2 < 1 || ind2 > columns)) {
            errMessage = GS::UniString::Printf ("Invalid input: index2 must be an integer between 1 and %d for array parameter %s.", columns, name.ToCStr ());
            return APIERR_BADPARS;
        }
    } else if (parameter.Contains ("index2")) {
        errMessage = GS::UniString::Printf ("Invalid input: index2 is given without index1 for parameter %s.", name.ToCStr ());
        return APIERR_BADPARS;
    } else if (isArray) {
        errMessage = GS::UniString::Printf ("Invalid input: %s is an array parameter, give a list of all of its items or index1 (and index2) with a single value.", name.ToCStr ());
        return APIERR_BADPARS;
    }

    const GSErrCode err = WriteGDLValue (gdlParameters, index, kind, isArray, ind1, ind2, change, 0);
    if (err != NoError) {
        errMessage = GS::UniString::Printf ("Failed to set parameter %s.", name.ToCStr ());
    }
    return err;
}

GSErrCode SetGDLParametersFromObjectStates (GDL::Parameters& gdlParameters, const GS::Array<GS::ObjectState>& parameters, GS::UniString& errMessage)
{
    for (const GS::ObjectState& parameter : parameters) {
        const GSErrCode err = SetOneGDLParameterValue (gdlParameters, parameter, errMessage);
        if (err != NoError) {
            return err;
        }
    }
    return NoError;
}

#endif
