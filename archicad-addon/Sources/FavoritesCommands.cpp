#include "FavoritesCommands.hpp"
#include "MEPCommands.hpp"
#include "PropertyCommands.hpp"
#include "ElementGDLParameterCommands.hpp"
#include "ElementCategoryCommands.hpp"
#include "ExtendedElementCommands.hpp"
#include "MigrationHelper.hpp"
#include "NativeImage.hpp"
#include "MemoryOChannel32.hpp"
#include "Base64Converter.hpp"
#include "HashSet.hpp"
#include <algorithm>
#include <vector>

#ifdef ServerMainVers_2900
#include "ACAPI/Result.hpp"
#include "ACAPI/Favorite.hpp"
#include "ACAPI/Element/Opening/OpeningDefault.hpp"
#include "ACAPI_Analytical.hpp"
#include "ACAPI/MEPAdapter.hpp"
#include "ACAPI/MEPRoutingElement.hpp"
#include "ACAPI/MEPRoutingElementDefault.hpp"
#include "ACAPI/MEPRoutingSegmentDefault.hpp"
#include "ACAPI/MEPRoutingNodeDefault.hpp"
#include <cmath>
#include <optional>
#endif


GetFavoritesByTypeCommand::GetFavoritesByTypeCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetFavoritesByTypeCommand::GetName () const
{
    return "GetFavoritesByType";
}

GS::Optional<GS::UniString> GetFavoritesByTypeCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementType": {
                "$ref": "#/ElementType"
            }
        },
        "additionalProperties": false,
        "required": [
            "elementType"
        ]
    })";
}

GS::Optional<GS::UniString> GetFavoritesByTypeCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/FavoritesOrError"
    })";
}

GS::ObjectState GetFavoritesByTypeCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{   
    API_ElemTypeID elemType = API_ZombieElemID;
    GS::UniString elementTypeStr;
    if (parameters.Get ("elementType", elementTypeStr)) {
        elemType = GetElementTypeFromNonLocalizedName (elementTypeStr);
        if (elemType == API_ZombieElemID) {
            return CreateErrorResponse (APIERR_BADPARS,
                GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ()));
        }
    }

    GS::Array< GS::UniString > names;
#ifdef ServerMainVers_2600
    GSErrCode err = ACAPI_Favorite_GetNum (elemType, nullptr, nullptr, &names);
#else
    API_ElemVariationID variation = APIVarId_Generic;
    GSErrCode err = ACAPI_Favorite_GetNum (elemType, variation, nullptr, nullptr, &names);
#endif
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrieve favorites of the given type.");
    }

    GS::ObjectState response;
    const auto& favorites = response.AddList<GS::UniString> ("favorites");
    for (const GS::UniString& favoriteName : names) {
        favorites (favoriteName);
    }
    return response;
}

GetAllFavoritesCommand::GetAllFavoritesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAllFavoritesCommand::GetName () const
{
    return "GetAllFavorites";
}

GS::Optional<GS::UniString> GetAllFavoritesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementType": {
                "$ref": "#/ElementType",
                "description": "Only the Favorites of this element type are returned. Omit it to get every Favorite."
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> GetAllFavoritesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favorites": {
                "type": "array",
                "items": {
                    "$ref": "#/FavoriteSummary"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "favorites"
        ]
    })";
}

GS::ObjectState GetAllFavoritesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    API_ElemTypeID elemTypeId = API_ZombieElemID;
    GS::UniString elementTypeStr;
    const bool filterByType = parameters.Get ("elementType", elementTypeStr);
    if (filterByType) {
        elemTypeId = GetElementTypeFromNonLocalizedName (elementTypeStr);
        if (elemTypeId == API_ZombieElemID) {
            return CreateErrorResponse (APIERR_BADPARS,
                GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ()));
        }
    }

    const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
    const std::vector<ACAPI::Favorite::Favorite> favorites = filterByType
        ? manager.GetFavoritesByElementType (API_ElemType (elemTypeId))
        : manager.GetAllFavorites ();

    GS::ObjectState response;
    const auto& favoritesList = response.AddList<GS::ObjectState> ("favorites");
    for (const ACAPI::Favorite::Favorite& favorite : favorites) {
        if (!favorite.IsValid ()) {
            continue;
        }

        const auto favoriteName = favorite.GetName ();
        if (favoriteName.IsErr ()) {
            return CreateErrorResponse (favoriteName.UnwrapErr ().kind, "Failed to get the name of a Favorite.");
        }

        GS::ObjectState favoriteOs ("name", favoriteName.Unwrap ());
        // GetElementType reads the type without building the element default;
        // GetOldElementDefault throws inside Archicad for analytical support favorites.
        const auto elemType = favorite.GetElementType ();
        if (elemType.IsOk ()) {
            favoriteOs.Add ("elementType", GetElementTypeNonLocalizedName (GetElemTypeId (elemType.Unwrap ())));
        }
        favoritesList (favoriteOs);
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 29 or newer.");
#endif
}

GetFavoritePreviewImageCommand::GetFavoritePreviewImageCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetFavoritePreviewImageCommand::GetName () const
{
    return "GetFavoritePreviewImage";
}

GS::Optional<GS::UniString> GetFavoritePreviewImageCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favorite": {
                "type": "string",
                "description": "The name of the favorite."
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
            "favorite"
        ]
    })";
}

GS::Optional<GS::UniString> GetFavoritePreviewImageCommand::GetRawResponseSchema () const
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

GS::ObjectState GetFavoritePreviewImageCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString favorite;
    if (!parameters.Get ("favorite", favorite)) {
        return CreateErrorResponse (APIERR_BADPARS, "Missing favorite parameter.");
    }

    API_ImageViewID viewType = APIImage_Model3D;
    GS::UniString imageTypeStr;
    if (parameters.Get ("imageType", imageTypeStr)) {
        if (imageTypeStr == "2D") {
            viewType = APIImage_Model2D;
        } else if (imageTypeStr == "Section") {
            viewType = APIImage_Section;
        } else if (imageTypeStr == "3D") {
            viewType = APIImage_Model3D;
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
    GSErrCode err = ACAPI_Favorite_GetPreviewImage (favorite, viewType, &nativeImage);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get favorite preview image.");
    }

    GS::MemoryOChannel32 memChannel (GS::MemoryOChannel32::BMAllocation);
    if (!nativeImage.Encode (memChannel, encoding)) {
        return CreateErrorResponse (APIERR_GENERAL, "Failed to encode favorite preview image.");
    }

    auto str = Base64Converter::Encode (memChannel.GetDestination (), memChannel.GetDataSize ());
    str.DeleteAll (GS::UniChar(char('\n')));
    return GS::ObjectState ("previewImage", str);
}

// ============================================================================
// GetFavoriteDetails — read-only audit of what a Favorite would apply: its
// classifications, property values and element category values, as
// ACAPI_Favorite_Get fills them in (the same data ApplyFavoritesToElements and
// ApplyFavoritesToElementDefaults apply). The memo and the sub-elements are not
// requested, so no handle is allocated.
// ============================================================================

GetFavoriteDetailsCommand::GetFavoriteDetailsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetFavoriteDetailsCommand::GetName () const
{
    return "GetFavoriteDetails";
}

GS::Optional<GS::UniString> GetFavoriteDetailsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favorites": {
                "$ref": "#/Favorites"
            }
        },
        "additionalProperties": false,
        "required": [
            "favorites"
        ]
    })";
}

GS::Optional<GS::UniString> GetFavoriteDetailsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favoriteDetails": {
                "type": "array",
                "description": "The details of the given favorites, in the order of the input, or an error for a favorite that could not be read.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/FavoriteDetails"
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
            "favoriteDetails"
        ]
    })";
}

static GS::UniString PropertyValueStatusToString (API_PropertyValueStatus status)
{
    switch (status) {
        case API_Property_HasValue:     return "HasValue";
        case API_Property_NotEvaluated: return "NotEvaluated";
        default:                        return "NotAvailable";
    }
}

#ifdef ServerMainVers_2900
static GSErrCode GetPathOfFavoriteFolder (const ACAPI::Favorite::FavoriteFolder& folder, GS::Array<GS::UniString>& path, GS::UniString& errorMessage);

// The path of the folder the Favorite is in, the folder names from the root down; empty in the root.
static GSErrCode GetFolderPathOfFavorite (const ACAPI::Favorite::Favorite& favorite, GS::Array<GS::UniString>& path)
{
    const auto parentFolder = favorite.GetParentFolder ();
    if (parentFolder.IsErr ()) {
        return parentFolder.UnwrapErr ().kind;
    }
    GS::UniString errorMessage;
    return GetPathOfFavoriteFolder (parentFolder.Unwrap (), path, errorMessage);
}
#endif

GSErrCode GetFavoriteRefusingAnalyticalSupportsAndLoads (API_Favorite& favorite)
{
#ifdef ServerMainVers_2900
    const auto source = ACAPI::Favorite::GetFavoriteManager ().GetFavoriteByName (favorite.name);
    if (source.IsOk ()) {
        const auto elemType = source.Unwrap ().GetElementType ();
        if (elemType.IsOk ()) {
            const API_Guid& classID = elemType.Unwrap ().classID;
            if (classID == API_AnalyticalSupportID || classID == API_AnalyticalPointLoadID ||
                classID == API_AnalyticalEdgeLoadID || classID == API_AnalyticalSurfaceLoadID) {
                return APIERR_REFUSEDCMD;
            }
        }
    }
#endif
    return ACAPI_Favorite_Get (&favorite);
}

// ACAPI_Favorite_Get refuses (APIERR_REFUSEDCMD) a Favorite whose settings Archicad cannot hand
// out as an API_Element - every Drawing favorite (#652). From Archicad 29 the Favorite manager
// still gives its element type, folder, properties, classifications and category values: this
// fills those of them that favorite requests, empties the requested memos and sub-elements, and
// leaves favorite.element empty apart from its type. Returns refusedErr before Archicad 29 or
// when the Favorite manager cannot read the Favorite either.
static GSErrCode GetFavoriteWithoutElementSettings (API_Favorite& favorite, GSErrCode refusedErr)
{
#ifdef ServerMainVers_2900
    const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
    const auto source = manager.GetFavoriteByName (favorite.name);
    if (source.IsErr ()) {
        return refusedErr;
    }
    const auto elemType = source.Unwrap ().GetElementType ();
    const auto properties = source.Unwrap ().GetProperties ();
    const auto classifications = source.Unwrap ().GetClassifications ();
    const auto categoryValues = source.Unwrap ().GetElemCategoryValues ();
    if (elemType.IsErr () || properties.IsErr () || classifications.IsErr () || categoryValues.IsErr ()) {
        return refusedErr;
    }

    favorite.element = {};
    favorite.element.header.type = elemType.Unwrap ();
    if (favorite.memo.HasValue ()) {
        ACAPI_DisposeElemMemoHdls (&favorite.memo.Get ());
        favorite.memo.Get () = {};
    }
    if (favorite.elementMarker.HasValue ()) {
        favorite.elementMarker.Get () = {};
    }
    if (favorite.memoMarker.HasValue ()) {
        ACAPI_DisposeElemMemoHdls (&favorite.memoMarker.Get ());
        favorite.memoMarker.Get () = {};
    }
    if (favorite.subElements.HasValue ()) {
        for (API_SubElement& subElement : *favorite.subElements) {
            ACAPI_DisposeElemMemoHdls (&subElement.memo);
        }
        favorite.subElements->Clear ();
    }
    if (favorite.properties.HasValue ()) {
        favorite.properties->Clear ();
        for (const API_Property& property : properties.Unwrap ()) {
            favorite.properties->Push (property);
        }
    }
    if (favorite.classifications.HasValue ()) {
        favorite.classifications->Clear ();
        for (const GS::Pair<API_Guid, API_Guid>& pair : classifications.Unwrap ()) {
            favorite.classifications->Push (pair);
        }
    }
    if (favorite.elemCategoryValues.HasValue ()) {
        favorite.elemCategoryValues->Clear ();
        for (const API_ElemCategoryValue& categoryValue : categoryValues.Unwrap ()) {
            favorite.elemCategoryValues->Push (categoryValue);
        }
    }
    if (favorite.folder.HasValue () && GetFolderPathOfFavorite (source.Unwrap (), *favorite.folder) != NoError) {
        return refusedErr;
    }
    return NoError;
#else
    UNUSED_PARAMETER (favorite);
    return refusedErr;
#endif
}

// Archicad 29 and later answer an empty API_Favorite::folder from ACAPI_Favorite_Get, whatever
// folder the Favorite is in (#2641): this replaces it with the path the Favorite manager gives.
// Keeps what ACAPI_Favorite_Get gave when the Favorite manager cannot read it, and does nothing
// before Archicad 29.
static void FillFolderOfFavoriteFromManager (API_Favorite& favorite)
{
#ifdef ServerMainVers_2900
    if (!favorite.folder.HasValue ()) {
        return;
    }
    const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
    const auto source = manager.GetFavoriteByName (favorite.name);
    if (source.IsErr ()) {
        return;
    }
    GS::Array<GS::UniString> path;
    if (GetFolderPathOfFavorite (source.Unwrap (), path) == NoError) {
        *favorite.folder = path;
    }
#else
    UNUSED_PARAMETER (favorite);
#endif
}

// Makes the settings of the Favorite the defaults of its tool through the Favorite manager, which
// also works for the Favorites GetFavoriteWithoutElementSettings is for.
static GSErrCode SetFavoriteSettingsAsToolDefaults (const GS::UniString& favoriteName)
{
#ifdef ServerMainVers_2900
    const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
    const auto favorite = manager.GetFavoriteByName (favoriteName);
    if (favorite.IsErr ()) {
        return favorite.UnwrapErr ().kind;
    }
    const auto elementDefault = favorite.Unwrap ().GetElementDefault ();
    if (elementDefault.IsErr ()) {
        return elementDefault.UnwrapErr ().kind;
    }
    const auto setResult = elementDefault.Unwrap ().SetAsArchicadDefault ();
    return setResult.IsErr () ? setResult.UnwrapErr ().kind : NoError;
#else
    UNUSED_PARAMETER (favoriteName);
    return APIERR_NOTSUPPORTED;
#endif
}

GS::ObjectState GetFavoriteDetailsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::UniString> favorites;
    parameters.Get ("favorites", favorites);

    GS::ObjectState response;
    const auto& favoriteDetails = response.AddList<GS::ObjectState> ("favoriteDetails");

    for (const GS::UniString& favoriteName : favorites) {
        API_Favorite favorite;
        favorite.name = favoriteName;
        favorite.properties.New ();
        favorite.classifications.New ();
        favorite.elemCategoryValues.New ();

        GSErrCode err = GetFavoriteRefusingAnalyticalSupportsAndLoads (favorite);
        if (err == APIERR_REFUSEDCMD) {
            err = GetFavoriteWithoutElementSettings (favorite, err);
        }
        if (err != NoError) {
            favoriteDetails (CreateErrorResponse (err, GS::UniString::Printf ("Failed to get favorite '%T'.", favoriteName.ToPrintf ())));
            continue;
        }

        GS::ObjectState details;
        details.Add ("favorite", favoriteName);
        details.Add ("elementType", GetElementTypeNonLocalizedName (GetElemTypeId (favorite.element.header)));

        const auto& classifications = details.AddList<GS::ObjectState> ("classifications");
        for (const GS::Pair<API_Guid, API_Guid>& pair : *favorite.classifications) {
            GS::ObjectState classificationId;
            classificationId.Add ("classificationSystemId", CreateGuidObjectState (pair.first));
            classificationId.Add ("classificationItemId", CreateGuidObjectState (pair.second));
            classifications (GS::ObjectState ("classificationId", classificationId));
        }

        // The value is only valid for API_Property_HasValue, so it is left out otherwise
        // rather than reported as an empty string.
        const auto& properties = details.AddList<GS::ObjectState> ("properties");
        for (const API_Property& property : *favorite.properties) {
            GS::ObjectState propertyDetails;
            propertyDetails.Add ("propertyId", CreateGuidObjectState (property.definition.guid));
            propertyDetails.Add ("propertyName", property.definition.name);
            propertyDetails.Add ("status", PropertyValueStatusToString (property.status));
            propertyDetails.Add ("isDefault", property.isDefault);
            if (property.status == API_Property_HasValue) {
                GS::UniString valueString;
                const GSErrCode valueErr = GetPropertyValueString (property, valueString);
                if (valueErr == NoError) {
                    propertyDetails.Add ("propertyValue", GS::ObjectState ("value", valueString));
                } else {
                    GS::ObjectState error;
                    error.Add ("code", valueErr);
                    error.Add ("message", "Failed to get property value as string");
                    propertyDetails.Add ("error", error);
                }
            }
            properties (propertyDetails);
        }

        const auto& categoryValues = details.AddList<GS::ObjectState> ("categoryValues");
        for (const API_ElemCategoryValue& categoryValue : *favorite.elemCategoryValues) {
            GS::ObjectState categoryValueDetails;
            categoryValueDetails.Add ("categoryId", CreateGuidObjectState (categoryValue.category.guid));
            categoryValueDetails.Add ("categoryName", GS::UniString (categoryValue.category.name));
            categoryValueDetails.Add ("categoryValueId", CreateGuidObjectState (categoryValue.guid));
            categoryValueDetails.Add ("categoryValueName", GS::UniString (categoryValue.name));
            categoryValues (categoryValueDetails);
        }

        favoriteDetails (details);
    }

    return response;
}

ApplyFavoritesToElementDefaultsCommand::ApplyFavoritesToElementDefaultsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ApplyFavoritesToElementDefaultsCommand::GetName () const
{
    return "ApplyFavoritesToElementDefaults";
}

GS::Optional<GS::UniString> ApplyFavoritesToElementDefaultsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favorites": {
              "$ref": "#/Favorites"
            }
        },
        "additionalProperties": false,
        "required": [
            "favorites"
        ]
    })";
}

GS::Optional<GS::UniString> ApplyFavoritesToElementDefaultsCommand::GetRawResponseSchema () const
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

GS::ObjectState ApplyFavoritesToElementDefaultsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::UniString> favorites;
    parameters.Get ("favorites", favorites);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    API_Element mask;
    ACAPI_ELEMENT_MASK_SETFULL (mask);

    API_Favorite favorite;
    favorite.memo.New ();
    favorite.properties.New ();
    favorite.classifications.New ();
    favorite.elemCategoryValues.New ();

    ACAPI_CallUndoableCommand ("ApplyFavoritesToElementDefaults", [&]() -> GSErrCode {
        for (const GS::UniString& favoriteName : favorites) {
            favorite.name = favoriteName;

            GSErrCode err = GetFavoriteRefusingAnalyticalSupportsAndLoads (favorite);
            bool hasElementSettings = true;
            if (err == APIERR_REFUSEDCMD) {
                err = GetFavoriteWithoutElementSettings (favorite, err);
                hasElementSettings = false;
            }
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to get favorite"));
                ACAPI_DisposeElemMemoHdls (&favorite.memo.Get ());
                continue;
            }

            if (hasElementSettings) {
                err = ACAPI_Element_ChangeDefaults (&favorite.element, favorite.memo.GetPtr (), &mask);
            } else {
                err = SetFavoriteSettingsAsToolDefaults (favoriteName);
            }
            ACAPI_DisposeElemMemoHdls (&favorite.memo.Get ());
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to set element defaults"));
                continue;
            }

            for (const GS::Pair<API_Guid, API_Guid>& pair : *favorite.classifications) {
                TAPIR_Element_AddClassificationItemDefault (favorite.element.header, pair.second);
            }

            for (const API_ElemCategoryValue& categoryValue : *favorite.elemCategoryValues) {
                TAPIR_Element_SetCategoryValueDefault (favorite.element.header, categoryValue);
            }

            TAPIR_Element_SetPropertiesOfDefaultElem (favorite.element.header, *favorite.properties);

            executionResults (CreateSuccessfulExecutionResult ());
        }

        return NoError;
    });

    return response;
}

CreateFavoritesFromElementsCommand::CreateFavoritesFromElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateFavoritesFromElementsCommand::GetName () const
{
    return "CreateFavoritesFromElements";
}

GS::Optional<GS::UniString> CreateFavoritesFromElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favoritesFromElements": {
                "type": "array",
                "items": {
                    "$ref": "#/FavoriteFromElement"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "favoritesFromElements"
        ]
    })";
}

GS::Optional<GS::UniString> CreateFavoritesFromElementsCommand::GetRawResponseSchema () const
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

// GDL parameter names are case insensitive, but API_AddParType::name keeps the spelling the
// library part declared, so fold to lower case before comparing. `lowerCaseName` must already
// be lower case.
static bool IsGDLParameterNamed (const char* paramName, const char* lowerCaseName)
{
    UIndex ii = 0;
    for (; paramName[ii] != '\0' && lowerCaseName[ii] != '\0'; ++ii) {
        const char ch = (paramName[ii] >= 'A' && paramName[ii] <= 'Z')
            ? char (paramName[ii] - 'A' + 'a')
            : paramName[ii];
        if (ch != lowerCaseName[ii]) {
            return false;
        }
    }
    return paramName[ii] == '\0' && lowerCaseName[ii] == '\0';
}

// Some standard library window parts - the Hungarian "ablak" family (parentUnID A7D46BBD)
// among them - are dual-use GDL parts that both the Window tool and the Corner Window tool
// place. For those, ACAPI_Element_Get reports header.variationID as the corner window
// variation even for an element that was placed as an ordinary window, and handing that header
// to ACAPI_Favorite_Create/_Change files the new Favorite under the Corner Window section of
// the Favorites palette instead of the Window section.
// The part's own AC_CW_Function GDL parameter is the reliable signal: it stays 0 while the
// element is not acting as a corner window. Only then is the variation reset, and only to
// APIVarId_Generic - which is what a window placed with the Window tool carries anyway, so
// this is a no-op for every window whose header was already correct, and for every part that
// does not have the parameter at all.
static void ResetCornerWindowVariationIfNotCornerWindow (API_Elem_Head& header, const API_ElementMemo& memo)
{
    if (GetElemTypeId (header) != API_WindowID || memo.params == nullptr) {
        return;
    }

    const GSSize nParams = BMGetHandleSize ((GSHandle) memo.params) / sizeof (API_AddParType);
    for (GSIndex ii = 0; ii < nParams; ++ii) {
        const API_AddParType& actParam = (*memo.params)[ii];
        if (actParam.typeMod != API_ParSimple || !IsGDLParameterNamed (actParam.name, "ac_cw_function")) {
            continue;
        }
        if (actParam.value.real == 0.0) {
            SetElemVariationId (header, APIVarId_Generic);
        }
        return;
    }
}

static bool IsWindowOrDoor (const API_Elem_Head& header)
{
    const API_ElemTypeID typeId = GetElemTypeId (header);
    return typeId == API_WindowID || typeId == API_DoorID;
}

// A window's or door's marker (the Window/Door Marker library part with its own parameters) is
// a separate element the opening links to with API_OpeningBaseType::markGuid. A Favorite keeps it in
// API_Favorite::elementMarker/memoMarker - ApplyWindowOrDoorFavoriteToDefaults in
// ExtendedElementCommands.cpp reads it back from there - so a Favorite captured without them
// exported with an empty marker section, unlike one made in the Favorites palette (#812). The
// marker is read the way the opening itself is: ACAPI_Element_Get by guid and
// ACAPI_Element_GetMemo for its parameters. An opening without a marker leaves both empty.
static GS::Optional<GS::ObjectState> CaptureOpeningMarker (API_Favorite& favorite)
{
    // A skylight has a marker too (#3946); its openingBase sits at another offset than the window's.
    const bool isSkylight = GetElemTypeId (favorite.element.header) == API_SkylightID;
    if (!isSkylight && !IsWindowOrDoor (favorite.element.header)) {
        return {};
    }

    const API_Guid markerGuid = isSkylight ? favorite.element.skylight.openingBase.markGuid : favorite.element.window.openingBase.markGuid;
    if (markerGuid == APINULLGuid) {
        return {};
    }

    favorite.elementMarker.New ();
    *favorite.elementMarker = {};
    favorite.elementMarker->header.guid = markerGuid;
    GSErrCode err = ACAPI_Element_Get (favorite.elementMarker.GetPtr ());
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the marker of the element");
    }

    favorite.memoMarker.New ();
    *favorite.memoMarker = {};
    err = ACAPI_Element_GetMemo (markerGuid, favorite.memoMarker.GetPtr (), APIMemoMask_AddPars);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the parameters of the element's marker");
    }

    return {};
}

// Frees the memo handles BuildFavoriteFromElement had Archicad allocate.
static void DisposeFavoriteMemos (API_Favorite& favorite)
{
    if (favorite.memo.HasValue ()) {
        ACAPI_DisposeElemMemoHdls (favorite.memo.GetPtr ());
    }
    if (favorite.memoMarker.HasValue ()) {
        ACAPI_DisposeElemMemoHdls (favorite.memoMarker.GetPtr ());
    }
}

// Fills in favorite.element/classifications/properties/memo (and, for a window or door, the
// marker) by reading them off an existing element - shared by CreateFavoritesFromElements
// (-> ACAPI_Favorite_Create, a new entry) and UpdateFavoritesFromElements (-> ACAPI_Favorite_Change,
// re-capturing an existing entry in place). favorite.name is intentionally left untouched here -
// the two callers use it differently (new name to create vs. existing name to update).
// The caller owns the memo handles: free them with DisposeFavoriteMemos.
static GS::Optional<GS::ObjectState> BuildFavoriteFromElement (const API_Guid& elemGuid, API_Favorite& favorite)
{
    favorite.element.header.guid = elemGuid;
    GSErrCode err = ACAPI_Element_Get (&favorite.element);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to find element");
    }

    err = ACAPI_Element_GetClassificationItems (favorite.element.header.guid, favorite.classifications.Get ());
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the classifications of the element");
    }

    GS::Array<API_PropertyDefinition> definitions;
    err = ACAPI_Element_GetPropertyDefinitions (favorite.element.header.guid, API_PropertyDefinitionFilter_UserDefined, definitions);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the properties of the element");
    }

    err = ACAPI_Element_GetPropertyValues (favorite.element.header.guid, definitions, favorite.properties.Get ());
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the property values of the element");
    }
    for (UIndex ii = favorite.properties->GetSize (); ii >= 1; --ii) {
        const API_Property& p = favorite.properties->Get (ii - 1);
        if (p.isDefault || p.definition.canValueBeEditable == false || p.status != API_Property_HasValue)
            favorite.properties->Delete (ii - 1);
    }

    *favorite.memo = {};

    err = ACAPI_Element_GetMemo (favorite.element.header.guid, favorite.memo.GetPtr ());
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get details of the element");
    }

    ResetCornerWindowVariationIfNotCornerWindow (favorite.element.header, favorite.memo.Get ());

    return CaptureOpeningMarker (favorite);
}

#ifdef ServerMainVers_2900
static GSErrCode FindFavoriteFolderOfPath (const ACAPI::Favorite::FavoriteManager& manager, const GS::Array<GS::UniString>& path, std::optional<ACAPI::Favorite::FavoriteFolder>& folder, GS::UniString& errorMessage);

// Calls func with the settings a Favorite of an MEP element holds and returns its answer: those Pick
// Up Parameters takes from the element (PickUpDefault), for a route (Duct, Pipe or Cable Carrier) with
// its segment and node settings too, as Archicad's own pick-up does (#3746). An error, and
// errorMessage, when they cannot be taken; nothing when the element is not an MEP element whose
// settings can be picked up (see WithPickedUpMEPSettings).
static std::optional<GSErrCode> WithFavoriteSettingsOfMEPElement (const API_Guid& elemGuid, GS::UniString& errorMessage, const std::function<GSErrCode (const ACAPI::ElementDefault&)>& func)
{
    const ACAPI::Result<ACAPI::MEP::RoutingElement> routingElement = ACAPI::MEP::RoutingElement::Get (ACAPI::MEP::Adapter::UniqueID (elemGuid));
    if (routingElement.IsErr ()) {
        return WithPickedUpMEPSettings (elemGuid, func);
    }

    ACAPI::MEP::RoutingElementDefault routingElementDefault = routingElement->PickUpDefault ();
    const ACAPI::MEP::RoutingSegmentDefault segmentDefault = routingElement->GetRoutingSegmentDefaultParameters ();
    const ACAPI::MEP::RoutingNodeDefault nodeDefault = routingElement->GetRoutingNodeDefaultParameters ();
    const ACAPI::Result<void> modified = routingElementDefault.Modify ([&] (ACAPI::MEP::RoutingElementDefault::Modifier& modifier) {
        modifier.SetRoutingSegmentDefault (segmentDefault);
        modifier.SetRoutingNodeDefault (nodeDefault);
    });
    if (modified.IsErr ()) {
        errorMessage = GS::UniString::Printf ("Failed to take over the segment and node settings of the route: %s", modified.UnwrapErr ().text.c_str ());
        return modified.UnwrapErr ().kind;
    }
    return func (routingElementDefault);
}

// The execution result of making or changing the Favorite of an MEP element with
// WithFavoriteSettingsOfMEPElement, whose answer is err; nothing when the element was not an MEP element.
static GS::Optional<GS::ObjectState> ExecutionResultOfMEPElementFavorite (const std::optional<GSErrCode>& err, const GS::UniString& errorMessage)
{
    if (!err.has_value ()) {
        return GS::NoValue;
    }
    if (*err != NoError) {
        return CreateFailedExecutionResult (*err, errorMessage.IsEmpty () ? GS::UniString ("Failed to get the settings of the MEP element.") : errorMessage);
    }
    return CreateSuccessfulExecutionResult ();
}

// An MEP element (a route, terminal, accessory, equipment, fitting, flexible segment, branch or
// take-off; on Archicad 30 also an electrical panel or device) is not an API_Element, so
// ACAPI_Element_Get, and with it BuildFavoriteFromElement, fails on it. Its Favorite is made by the
// Favorite manager from the settings WithFavoriteSettingsOfMEPElement gives; the folder must exist.
// Returns nothing when the element is not such an MEP element.
static GS::Optional<GS::ObjectState> CreateFavoriteFromMEPElement (const API_Guid& elemGuid, const GS::UniString& name, const GS::Array<GS::UniString>& folderPath)
{
    const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
    GS::UniString errorMessage;
    const std::optional<GSErrCode> err = WithFavoriteSettingsOfMEPElement (elemGuid, errorMessage, [&] (const ACAPI::ElementDefault& settings) -> GSErrCode {
        std::optional<ACAPI::Favorite::FavoriteFolder> folder;
        const GSErrCode findErr = FindFavoriteFolderOfPath (manager, folderPath, folder, errorMessage);
        if (findErr != NoError) {
            return findErr;
        }
        const auto created = manager.CreateFavorite (name, *folder, settings);
        if (created.IsErr ()) {
            errorMessage = GS::UniString::Printf ("Failed to create the favorite: %s", created.UnwrapErr ().text.c_str ());
            return created.UnwrapErr ().kind;
        }
        return NoError;
    });
    return ExecutionResultOfMEPElementFavorite (err, errorMessage);
}

// Gives `favorite` the settings `settings`. FavoriteManager::ChangeFavorite answers Ok and keeps
// the old settings (#3925), while CreateFavorite takes the same settings, so this makes a new
// Favorite from them in the same folder under a free temporary name, deletes the old one and gives
// the new one its name. A failure before the delete leaves the old Favorite as it was. `changed`
// is the new Favorite. Needs a command scope, like the Favorite manager calls it makes.
static GSErrCode ReplaceSettingsOfFavorite (const ACAPI::Favorite::FavoriteManager& manager, const ACAPI::Favorite::Favorite& favorite, const ACAPI::ElementDefault& settings, std::optional<ACAPI::Favorite::Favorite>& changed, GS::UniString& errorMessage)
{
    const auto name = favorite.GetName ();
    if (name.IsErr ()) {
        errorMessage = GS::UniString::Printf ("Failed to read the name of the Favorite: %s", name.UnwrapErr ().text.c_str ());
        return name.UnwrapErr ().kind;
    }
    const auto folder = favorite.GetParentFolder ();
    if (folder.IsErr ()) {
        errorMessage = GS::UniString::Printf ("Failed to read the folder of the Favorite '%T': %s", name.Unwrap ().ToPrintf (), folder.UnwrapErr ().text.c_str ());
        return folder.UnwrapErr ().kind;
    }

    GS::UniString temporaryName;
    bool foundFreeName = false;
    for (UInt32 suffix = 1; suffix < 10000 && !foundFreeName; ++suffix) {
        temporaryName = GS::UniString::Printf ("%T (Tapir change %u)", name.Unwrap ().ToPrintf (), suffix);
        foundFreeName = manager.GetFavoriteByName (temporaryName).IsErr ();
    }
    if (!foundFreeName) {
        errorMessage = GS::UniString::Printf ("Found no free temporary name to change the Favorite '%T'.", name.Unwrap ().ToPrintf ());
        return APIERR_NAMEALREADYUSED;
    }

    const auto created = manager.CreateFavorite (temporaryName, folder.Unwrap (), settings);
    if (created.IsErr ()) {
        errorMessage = GS::UniString::Printf ("Failed to change the Favorite '%T': %s", name.Unwrap ().ToPrintf (), created.UnwrapErr ().text.c_str ());
        return created.UnwrapErr ().kind;
    }
    const auto deleted = manager.DeleteFavorite (favorite);
    if (deleted.IsErr ()) {
        manager.DeleteFavorite (created.Unwrap ());
        errorMessage = GS::UniString::Printf ("Failed to change the Favorite '%T', it keeps its old settings: %s", name.Unwrap ().ToPrintf (), deleted.UnwrapErr ().text.c_str ());
        return deleted.UnwrapErr ().kind;
    }
    const auto renamed = manager.RenameFavorite (created.Unwrap (), name.Unwrap ());
    if (renamed.IsErr ()) {
        errorMessage = GS::UniString::Printf ("The new settings of the Favorite '%T' are in the Favorite '%T', which could not be renamed: %s", name.Unwrap ().ToPrintf (), temporaryName.ToPrintf (), renamed.UnwrapErr ().text.c_str ());
        return renamed.UnwrapErr ().kind;
    }
    changed.emplace (created.Unwrap ());
    return NoError;
}

// Changes the Favorite named `name` to the settings of an MEP element, as CreateFavoriteFromMEPElement
// makes one. Returns nothing when the element is not such an MEP element.
static GS::Optional<GS::ObjectState> UpdateFavoriteFromMEPElement (const API_Guid& elemGuid, const GS::UniString& name)
{
    const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
    GS::UniString errorMessage;
    const std::optional<GSErrCode> err = WithFavoriteSettingsOfMEPElement (elemGuid, errorMessage, [&] (const ACAPI::ElementDefault& settings) -> GSErrCode {
        const auto existing = manager.GetFavoriteByName (name);
        if (existing.IsErr ()) {
            errorMessage = GS::UniString::Printf ("The Favorite '%T' was not found.", name.ToPrintf ());
            return existing.UnwrapErr ().kind;
        }
        std::optional<ACAPI::Favorite::Favorite> changed;
        return ReplaceSettingsOfFavorite (manager, existing.Unwrap (), settings, changed, errorMessage);
    });
    return ExecutionResultOfMEPElementFavorite (err, errorMessage);
}
#endif

GS::ObjectState CreateFavoritesFromElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> favoritesFromElements;
    parameters.Get ("favoritesFromElements", favoritesFromElements);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand ("CreateFavoritesFromElements", [&]() -> GSErrCode {
        for (const GS::ObjectState& favoriteFromElement : favoritesFromElements) {
            // One API_Favorite per element: the marker of a window or door must not carry over
            // to the next element, which may have none (see CaptureOpeningMarker).
            API_Favorite favorite;
            favorite.memo.New ();
            favorite.properties.New ();
            favorite.classifications.New ();
            favorite.elemCategoryValues.New ();
            favorite.subElements.New ();
            favorite.folder.New ();
            const GS::OnExit disposeMemos ([&favorite] () { DisposeFavoriteMemos (favorite); });

            favoriteFromElement.Get ("favorite", favorite.name);

            GS::Array<GS::UniString> folderParts;
            if (favoriteFromElement.Get ("folder", folderParts)) {
                for (const GS::UniString& part : folderParts) {
                    favorite.folder->Push (part);
                }
            }

            const API_Guid elemGuid = GetGuidFromElementsArrayItem (favoriteFromElement);
#ifdef ServerMainVers_2900
            const GS::Optional<GS::ObjectState> mepResult = CreateFavoriteFromMEPElement (elemGuid, favorite.name, folderParts);
            if (mepResult.HasValue ()) {
                executionResults (*mepResult);
                continue;
            }
#endif
            auto buildErr = BuildFavoriteFromElement (elemGuid, favorite);
            if (buildErr.HasValue ()) {
                executionResults (*buildErr);
                continue;
            }

            GSErrCode err = ACAPI_Favorite_Create (favorite);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to create the favorite"));
                continue;
            }

            executionResults (CreateSuccessfulExecutionResult ());
        }

        return NoError;
    });

    return response;
}


// ============================================================================
// ImportFavorites / ExportFavorites — wrap ACAPI_Favorite_Import / _Export
// so a caller can load a .prefs file into the project (replicating known-
// good GDL defaults across installs) or back the current Favorites database
// out to a file, both without going through AC's UI.
// ============================================================================

static IO::Location LocationFromPath (const GS::UniString& path)
{
    return IO::Location (path);
}

static API_FavoriteNameConflictResolutionPolicy ParseConflictPolicy (
    const GS::UniString& s, API_FavoriteNameConflictResolutionPolicy fallback)
{
    if (s == "Error")     return API_FavoriteError;
    if (s == "Skip")      return API_FavoriteSkip;
    if (s == "Overwrite") return API_FavoriteOverwrite;
    if (s == "Append")    return API_FavoriteAppend;
    return fallback;
}

GS::Array<GS::UniString> GetAllFavoriteNames ()
{
    GS::Array<GS::UniString> allNames;
#ifdef ServerMainVers_2900
    for (const ACAPI::Favorite::Favorite& favorite : ACAPI::Favorite::GetFavoriteManager ().GetAllFavorites ()) {
        if (!favorite.IsValid ()) {
            continue;
        }
        const auto name = favorite.GetName ();
        if (name.IsOk ()) {
            allNames.Push (name.Unwrap ());
        }
    }
#else
    for (Int32 type = API_FirstElemType; type <= API_LastElemType; ++type) {
        GS::Array<GS::UniString> names;
#ifdef ServerMainVers_2600
        const GSErrCode err = ACAPI_Favorite_GetNum (static_cast<API_ElemTypeID> (type), nullptr, nullptr, &names);
#else
        const GSErrCode err = ACAPI_Favorite_GetNum (static_cast<API_ElemTypeID> (type), APIVarId_Generic, nullptr, nullptr, &names);
#endif
        if (err == NoError) {
            allNames.Append (names);
        }
    }
#endif
    return allNames;
}

static GS::HashSet<GS::UniString> GetAllFavoriteNameSet ()
{
    GS::HashSet<GS::UniString> nameSet;
    for (const GS::UniString& name : GetAllFavoriteNames ()) {
        nameSet.Add (name);
    }
    return nameSet;
}

// The successful answer of ImportFavorites: success, and the Favorites the project has now and
// did not have before the import (namesBefore).
static GS::ObjectState CreateImportFavoritesResponse (const GS::HashSet<GS::UniString>& namesBefore)
{
    std::vector<GS::UniString> addedNames;
    for (const GS::UniString& name : GetAllFavoriteNames ()) {
        if (!namesBefore.Contains (name)) {
            addedNames.push_back (name);
        }
    }
    std::sort (addedNames.begin (), addedNames.end ());

    GS::ObjectState response;
    response.Add ("success", true);
    const auto& addedNamesList = response.AddList<GS::UniString> ("addedFavoriteNames");
    for (const GS::UniString& name : addedNames) {
        addedNamesList (name);
    }
    return response;
}

#ifdef ServerMainVers_2900

// The conflict policies of the ACAPI::Favorite::FavoriteManager calls (Archicad 29+), which differ
// from those of ACAPI_Favorite_Import above.
static bool ParseFavoriteManagerConflictPolicy (const GS::UniString& s, ACAPI::Favorite::FavoriteManager::ConflictPolicy& policy)
{
    if (s == "Error") {
        policy = ACAPI::Favorite::FavoriteManager::ConflictPolicy::Error;
    } else if (s == "Skip") {
        policy = ACAPI::Favorite::FavoriteManager::ConflictPolicy::Skip;
    } else if (s == "OverwriteExisting") {
        policy = ACAPI::Favorite::FavoriteManager::ConflictPolicy::OverwriteExisting;
    } else if (s == "RenameNew") {
        policy = ACAPI::Favorite::FavoriteManager::ConflictPolicy::RenameNew;
    } else {
        return false;
    }
    return true;
}

// Finds the folder of the Favorites palette at `path`, the folder names from the root down; an
// empty path is the root folder.
static GSErrCode FindFavoriteFolderOfPath (const ACAPI::Favorite::FavoriteManager& manager, const GS::Array<GS::UniString>& path, std::optional<ACAPI::Favorite::FavoriteFolder>& folder, GS::UniString& errorMessage)
{
    const auto rootFolder = manager.GetRootFolder ();
    if (rootFolder.IsErr ()) {
        errorMessage = "Failed to get the root folder of the Favorites.";
        return rootFolder.UnwrapErr ().kind;
    }
    folder.emplace (rootFolder.Unwrap ());

    for (const GS::UniString& name : path) {
        std::optional<ACAPI::Favorite::FavoriteFolder> found;
        for (const ACAPI::Favorite::FavoriteFolder& subFolder : folder->GetSubFolders ()) {
            const auto subFolderName = subFolder.GetName ();
            if (subFolderName.IsErr ()) {
                errorMessage = "Failed to get the name of a Favorites folder.";
                return subFolderName.UnwrapErr ().kind;
            }
            if (subFolderName.Unwrap () == name) {
                found.emplace (subFolder);
                break;
            }
        }
        if (!found.has_value ()) {
            errorMessage = GS::UniString::Printf ("The Favorites folder '%T' was not found.", name.ToPrintf ());
            return APIERR_BADNAME;
        }
        folder.emplace (*found);
    }

    return NoError;
}

// The path of `folder` from the root down as FavoriteFolder::GetPath gives it. Its documentation
// does not say whether it starts with the root folder (whose name is empty), so the path is taken
// as it is or without its first name, whichever leads from the root to a folder of the same name;
// false when neither does.
static bool GetPathOfFavoriteFolderFromApi (const ACAPI::Favorite::FavoriteFolder& folder, GS::Array<GS::UniString>& path)
{
    const auto name = folder.GetName ();
    if (name.IsErr ()) {
        return false;
    }

    const std::vector<GS::UniString> apiPath = folder.GetPath ();
    const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
    for (size_t skip = 0; skip <= 1 && skip < apiPath.size (); ++skip) {
        GS::Array<GS::UniString> candidate;
        for (size_t ii = skip; ii < apiPath.size (); ++ii) {
            candidate.Push (apiPath[ii]);
        }
        if (candidate.IsEmpty () || candidate.GetLast () != name.Unwrap ()) {
            continue;
        }
        std::optional<ACAPI::Favorite::FavoriteFolder> found;
        GS::UniString findError;
        if (FindFavoriteFolderOfPath (manager, candidate, found, findError) != NoError || !found.has_value ()) {
            continue;
        }
        // The folder found must be `folder` itself, not another one of the same name (A/Sub for
        // A/Sub/Sub when GetPath leaves out the last name): a different folder has a different path.
        if (found->GetPath () != apiPath) {
            continue;
        }
        path = candidate;
        return true;
    }
    return false;
}

// The path of `folder` from the root down: GetPath's when it checks out, else found by walking up
// its parents until the root.
static GSErrCode GetPathOfFavoriteFolder (const ACAPI::Favorite::FavoriteFolder& folder, GS::Array<GS::UniString>& path, GS::UniString& errorMessage)
{
    const auto folderIsRoot = folder.IsRoot ();
    if (folderIsRoot.IsOk () && !folderIsRoot.Unwrap () && GetPathOfFavoriteFolderFromApi (folder, path)) {
        return NoError;
    }

    // A guard against a parent chain that never reaches the root.
    const UIndex maxDepth = 1000;

    GS::Array<GS::UniString> namesUpwards;
    std::optional<ACAPI::Favorite::FavoriteFolder> current;
    current.emplace (folder);
    for (UIndex depth = 0; ; ++depth) {
        if (depth >= maxDepth) {
            errorMessage = "The Favorites folder hierarchy is too deep.";
            return APIERR_GENERAL;
        }

        const auto isRoot = current->IsRoot ();
        if (isRoot.IsErr ()) {
            errorMessage = "Failed to check whether a Favorites folder is the root.";
            return isRoot.UnwrapErr ().kind;
        }
        if (isRoot.Unwrap ()) {
            break;
        }

        const auto name = current->GetName ();
        if (name.IsErr ()) {
            errorMessage = "Failed to get the name of a Favorites folder.";
            return name.UnwrapErr ().kind;
        }
        namesUpwards.Push (name.Unwrap ());

        const auto parent = current->GetParentFolder ();
        if (parent.IsErr ()) {
            errorMessage = "Failed to get the parent of a Favorites folder.";
            return parent.UnwrapErr ().kind;
        }
        current.emplace (parent.Unwrap ());
    }

    path.Clear ();
    for (UIndex ii = namesUpwards.GetSize (); ii >= 1; --ii) {
        path.Push (namesUpwards[ii - 1]);
    }
    return NoError;
}

// Calls `func` with the settings a new or changed Favorite takes from `source`: those of another
// Favorite ({favoriteName}) or the current tool default ({toolDefault}, only Opening so far, the
// one tool whose ACAPI::ElementDefault the API can create).
template<typename Func>
static GSErrCode WithFavoriteSource (const ACAPI::Favorite::FavoriteManager& manager, const GS::ObjectState& source, GS::UniString& errorMessage, Func&& func)
{
    GS::UniString sourceFavoriteName;
    GS::UniString toolDefault;
    const bool hasFavoriteName = source.Get ("favoriteName", sourceFavoriteName);
    const bool hasToolDefault = source.Get ("toolDefault", toolDefault);
    if (hasFavoriteName == hasToolDefault) {
        errorMessage = "The source must have exactly one of favoriteName and toolDefault.";
        return APIERR_BADPARS;
    }

    if (hasFavoriteName) {
        const auto sourceFavorite = manager.GetFavoriteByName (sourceFavoriteName);
        if (sourceFavorite.IsErr ()) {
            errorMessage = GS::UniString::Printf ("The source Favorite '%T' was not found.", sourceFavoriteName.ToPrintf ());
            return sourceFavorite.UnwrapErr ().kind;
        }
        const auto elementDefault = sourceFavorite.Unwrap ().GetElementDefault ();
        if (elementDefault.IsErr ()) {
            errorMessage = GS::UniString::Printf ("Failed to get the settings of the source Favorite '%T': %s", sourceFavoriteName.ToPrintf (), elementDefault.UnwrapErr ().text.c_str ());
            return elementDefault.UnwrapErr ().kind;
        }
        return func (elementDefault.Unwrap ());
    }

    if (toolDefault != "Opening") {
        errorMessage = GS::UniString::Printf ("Invalid toolDefault '%T'.", toolDefault.ToPrintf ());
        return APIERR_BADPARS;
    }
    const ACAPI::Result<ACAPI::Element::OpeningDefault> openingDefault = ACAPI::Element::CreateOpeningDefault ();
    if (openingDefault.IsErr ()) {
        errorMessage = GS::UniString::Printf ("Failed to get the Opening tool default: %s", openingDefault.UnwrapErr ().text.c_str ());
        return openingDefault.UnwrapErr ().kind;
    }
    const ACAPI::ElementDefault& elementDefault = openingDefault.Unwrap ();
    return func (elementDefault);
}

#endif

ImportFavoritesCommand::ImportFavoritesCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String ImportFavoritesCommand::GetName () const
{
    return "ImportFavorites";
}

GS::Optional<GS::UniString> ImportFavoritesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "path": {
                "type": "string",
                "description": "Absolute path on the AC host. With the prefs format: a Favorites file (.prefs) or folder. With the xml format: the folder of Favorite files, as ExportFavorites writes it. With the legacyPRF format: the .prf file."
            },
            "format": {
                "$ref": "#/FavoriteImportFormat"
            },
            "fileNames": {
                "type": "array",
                "items": { "type": "string" },
                "description": "Only with the xml format: the names of the Favorite files in the folder to import. Default: every Favorite file of the folder."
            },
            "targetFolder": {
                "type": "array",
                "items": { "type": "string" },
                "description": "Folder hierarchy under which to import. Empty = root. With the xml and legacyPRF formats the folder must exist, and omitting it keeps the folders stored with the Favorites."
            },
            "importFolders": {
                "type": "boolean",
                "description": "Only with the prefs format: if true and `path` is a folder, the folder structure is preserved."
            },
            "conflictPolicy": {
                "$ref": "#/FavoriteImportConflictPolicy"
            }
        },
        "required": ["path"],
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> ImportFavoritesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "success": {
                "type": "boolean",
                "description": "True when the Favorites were imported. False when conflictPolicy=Error with the prefs format stopped the import on a name that already exists (firstConflictName); nothing was imported then."
            },
            "addedFavoriteNames": {
                "type": "array",
                "items": { "type": "string" },
                "description": "Set when success is true: the names of the Favorites the project has after the import and did not have before it, sorted. A Favorite that replaced one of the same name (Overwrite, OverwriteExisting) is not listed, and one RenameNew or Append renamed is listed under its new name."
            },
            "firstConflictName": {
                "type": "string",
                "description": "Set when conflictPolicy=Error with the prefs format and a name collided (success is false then); absent otherwise."
            }
        },
        "required": ["success"],
        "additionalProperties": false
    })";
}

GS::ObjectState ImportFavoritesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString path;
    parameters.Get ("path", path);
    if (path.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "path is required");
    }

    GS::UniString format = "prefs";
    parameters.Get ("format", format);
    if (format != "prefs" && format != "xml" && format != "legacyPRF") {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("Invalid format '%T'.", format.ToPrintf ()));
    }

    GS::Array<GS::UniString> fileNames;
    const bool hasFileNames = parameters.Get ("fileNames", fileNames);
    if (hasFileNames && format != "xml") {
        return CreateErrorResponse (APIERR_BADPARS, "fileNames can only be given with the xml format.");
    }

    API_FavoriteFolderHierarchy targetFolder;
    GS::Array<GS::UniString> folders;
    const bool hasTargetFolder = parameters.Get ("targetFolder", folders);
    for (const GS::UniString& f : folders) {
        targetFolder.Push (f);
    }

    const IO::Location location = LocationFromPath (path);

    if (format != "prefs") {
#ifdef ServerMainVers_2900
        GS::UniString managerPolicyStr = "Error";
        parameters.Get ("conflictPolicy", managerPolicyStr);
        ACAPI::Favorite::FavoriteManager::ConflictPolicy managerPolicy = ACAPI::Favorite::FavoriteManager::ConflictPolicy::Error;
        if (!ParseFavoriteManagerConflictPolicy (managerPolicyStr, managerPolicy)) {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("The %T format does not take conflictPolicy '%T'; use Error, Skip, OverwriteExisting or RenameNew.", format.ToPrintf (), managerPolicyStr.ToPrintf ()));
        }

        const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();

        // Without a target folder Archicad keeps the folders stored with the Favorites.
        std::optional<ACAPI::Favorite::FavoriteFolder> targetOrKeep;
        if (hasTargetFolder) {
            GS::UniString errorMessage;
            const GSErrCode findErr = FindFavoriteFolderOfPath (manager, folders, targetOrKeep, errorMessage);
            if (findErr != NoError) {
                return CreateErrorResponse (findErr, errorMessage);
            }
        }

        const GS::HashSet<GS::UniString> namesBefore = GetAllFavoriteNameSet ();

        // The import changes the project's Favorites, so it runs in an undoable command like every
        // other Favorites change: outside one, a Teamwork project drops it without an error (#1756).
        GS::UniString importErrorText;
        const GSErrCode importErr = ACAPI_CallUndoableCommand ("ImportFavorites", [&] () -> GSErrCode {
            const ACAPI::Result<void> importResult = [&] () -> ACAPI::Result<void> {
                if (format == "legacyPRF") {
                    return manager.ImportFavoritesFromLegacyPRF (location, managerPolicy, targetOrKeep);
                }
                if (!hasFileNames) {
                    return manager.ImportAllFavorites (location, managerPolicy, targetOrKeep);
                }
                std::vector<IO::Location> favoriteXMLs;
                for (const GS::UniString& fileName : fileNames) {
                    IO::Location fileLocation = location;
                    fileLocation.AppendToLocal (IO::Name (fileName));
                    favoriteXMLs.push_back (fileLocation);
                }
                return manager.ImportFavorites (favoriteXMLs, managerPolicy, targetOrKeep);
            } ();
            if (importResult.IsErr ()) {
                importErrorText = GS::UniString (importResult.UnwrapErr ().text.c_str ());
                return importResult.UnwrapErr ().kind;
            }
            return NoError;
        });
        if (importErr != NoError) {
            return CreateErrorResponse (importErr, GS::UniString::Printf ("Failed to import favorites: %T", importErrorText.ToPrintf ()));
        }
        return CreateImportFavoritesResponse (namesBefore);
#else
        UNUSED_VARIABLE (hasTargetFolder);
        return CreateErrorResponse (APIERR_NOTSUPPORTED, GS::UniString::Printf ("The %T format requires Archicad 29 or newer.", format.ToPrintf ()));
#endif
    }

    bool importFolders = false;
    parameters.Get ("importFolders", importFolders);

    GS::UniString policyStr = "Overwrite";
    parameters.Get ("conflictPolicy", policyStr);
    const auto policy = ParseConflictPolicy (policyStr, API_FavoriteOverwrite);
    const GS::HashSet<GS::UniString> namesBefore = GetAllFavoriteNameSet ();
    GS::UniString firstConflictName;
    // In an undoable command like every other Favorites change: outside one, a Teamwork project
    // drops the import without an error (#1756).
    GSErrCode err = ACAPI_CallUndoableCommand ("ImportFavorites", [&] () -> GSErrCode {
        return ACAPI_Favorite_Import (location, targetFolder, importFolders, policy, &firstConflictName);
    });
    // Archicad 30 answers NoError there and imports nothing, not even a conflict (measured in AC30
    // INT and GER): when the project has no Favorite it did not have before and no conflict was
    // reported, the file is imported once more by a call of its own, which imports it.
    const auto NothingAdded = [&] () {
        for (const GS::UniString& name : GetAllFavoriteNames ()) {
            if (!namesBefore.Contains (name)) {
                return false;
            }
        }
        return true;
    };
    if (err == NoError && firstConflictName.IsEmpty () && NothingAdded ()) {
        err = ACAPI_Favorite_Import (location, targetFolder, importFolders, policy, &firstConflictName);
    }

    // On conflictPolicy=Error + name collision, ACAPI returns
    // APIERR_NAMEALREADYUSED AND fills firstConflictName. We must NOT
    // collapse this into a generic error response, because the caller
    // (the MCP wrapper) special-cases firstConflictName to surface
    // ok=False with the name. Translate it to a structured success-
    // shape response so the field reaches the caller.
    if (err == APIERR_NAMEALREADYUSED && !firstConflictName.IsEmpty ()) {
        GS::ObjectState response;
        response.Add ("success", false);
        response.Add ("firstConflictName", firstConflictName);
        return response;
    }
    if (err == APIERR_NOACCESSRIGHT) {
        return CreateErrorResponse (err, "The Favorites are not editable. In a Teamwork project the Favorites lockable object set must be reserved first (see ReserveLockableObjectSet).");
    }
    if (err != NoError) {
        return CreateErrorResponse (err, "ACAPI_Favorite_Import failed.");
    }

    GS::ObjectState response = CreateImportFavoritesResponse (namesBefore);
    if (!firstConflictName.IsEmpty ()) {
        response.Add ("firstConflictName", firstConflictName);
    }
    return response;
}

ExportFavoritesCommand::ExportFavoritesCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String ExportFavoritesCommand::GetName () const
{
    return "ExportFavorites";
}

GS::Optional<GS::UniString> ExportFavoritesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "path": {
                "type": "string",
                "description": "Absolute path on the AC host. With the prefs format: Archicad writes a single file when the path has the extension of its Favorite binary file, otherwise a folder of that name. Archicad 29 creates a folder even at a .prefs path (seen with build 3200, #3087); ImportFavorites with the prefs format reads that folder back, and the legacyPRF format writes a single file. With the xml format: the folder to write the Favorite files to. With the legacyPRF format: the .prf file to write."
            },
            "names": {
                "type": "array",
                "items": { "type": "string" },
                "description": "Optional subset of Favorites to export. Default: export all."
            },
            "format": {
                "$ref": "#/FavoriteExportFormat",
                "description": "prefs (the default) works in every Archicad version. xml exports each Favorite to its own file in the folder, and legacyPRF exports to a Favorites file of earlier Archicad versions; these two require Archicad 29 or newer."
            },
            "overwrite": {
                "type": "boolean",
                "description": "Optional, true by default: an existing file is overwritten. false refuses to export when a file or folder already exists at path, and writes nothing. It needs an export to a single file (prefs format with a .prefs path, or legacyPRF format); with an export to a folder it is an error, as the names of the files written there are Archicad's."
            }
        },
        "required": ["path"],
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> ExportFavoritesCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState ExportFavoritesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString path;
    parameters.Get ("path", path);
    if (path.IsEmpty ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "path is required");
    }

    GS::UniString format = "prefs";
    parameters.Get ("format", format);
    if (format != "prefs" && format != "xml" && format != "legacyPRF") {
        return CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString::Printf ("Invalid format '%T'.", format.ToPrintf ()));
    }

    const IO::Location location = LocationFromPath (path);

    bool overwrite = true;
    if (parameters.Get ("overwrite", overwrite) && !overwrite) {
        // A folder export writes files Archicad names, which cannot be checked beforehand.
        GS::UniString lowerPath = path;
        lowerPath.SetToLowerCase ();
        const bool singleFile = format == "legacyPRF" || (format == "prefs" && lowerPath.EndsWith (".prefs"));
        if (!singleFile) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "overwrite false needs an export to a single file (prefs format with a .prefs path, or legacyPRF format), nothing was written.");
        }
        const GS::UniString overwriteRefusal = GetOverwriteRefusal (parameters, location);
        if (!overwriteRefusal.IsEmpty ()) {
            return CreateFailedExecutionResult (APIERR_BADPARS, overwriteRefusal);
        }
    }

    GSErrCode err = NoError;
    GS::Array<GS::UniString> names;
    const bool hasNames = parameters.Get ("names", names);
    if (format != "prefs") {
#ifdef ServerMainVers_2900
        const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
        std::vector<ACAPI::Favorite::Favorite> favorites;
        if (hasNames) {
            for (const GS::UniString& name : names) {
                const auto favorite = manager.GetFavoriteByName (name);
                if (favorite.IsErr ()) {
                    return CreateFailedExecutionResult (favorite.UnwrapErr ().kind, GS::UniString::Printf ("Favorite '%T' not found.", name.ToPrintf ()));
                }
                favorites.push_back (favorite.Unwrap ());
            }
        } else {
            favorites = manager.GetAllFavorites ();
        }

        if (format == "xml") {
            const auto exportResult = manager.ExportFavorites (favorites, location);
            if (exportResult.IsErr ()) {
                return CreateFailedExecutionResult (exportResult.UnwrapErr ().kind, "Failed to export favorites.");
            }
        } else {
            // ExportFavoritesToLegacyPRF takes the target file by non-const reference.
            IO::Location targetFile = location;
            const auto exportResult = manager.ExportFavoritesToLegacyPRF (favorites, targetFile);
            if (exportResult.IsErr ()) {
                return CreateFailedExecutionResult (exportResult.UnwrapErr ().kind, "Failed to export favorites.");
            }
        }
        return CreateSuccessfulExecutionResult ();
#else
        return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, GS::UniString::Printf ("The %T format requires Archicad 29 or newer.", format.ToPrintf ()));
#endif
    }

    if (hasNames) {
        err = ACAPI_Favorite_Export (location, &names);
    } else {
        err = ACAPI_Favorite_Export (location, nullptr);
    }
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to export favorites.");
    }

    return CreateSuccessfulExecutionResult ();
}

// ============================================================================
// ApplyFavoritesToElements — the real-element counterpart of
// ApplyFavoritesToElementDefaults (see above): same four calls, each swapped for
// its real-element equivalent (ACAPI_Element_ChangeParameters instead of
// ChangeDefaults - settings-only, keeps the target's own geometry (see
// MemoCarriesGeometry below) and its guid,
// ACAPI_Element_AddClassificationItem instead of the TAPIR_..._Default helper,
// TAPIR_Element_SetCategoryValue instead of TAPIR_Element_SetCategoryValueDefault,
// ACAPI_Element_SetProperties instead of TAPIR_Element_SetPropertiesOfDefaultElem).
// ============================================================================

// A Favorite's memo is captured from a real, placed element - see
// BuildFavoriteFromElement above, which fills it with ACAPI_Element_GetMemo, and the
// same holds for the Favorites that ship in Archicad's own templates. For the
// hierarchical element types that memo therefore also carries the source element's
// geometry: API_ElementMemo::stairBaseLine for a Stair - the very handle
// CreateStairsCommand::SetTypeSpecificParameters fills in to place one - and the
// sub-element arrays for a Railing or a Curtain Wall. Handing that memo to
// ACAPI_Element_ChangeParameters re-places the target element on the Favorite's own
// baseline instead of leaving it where it was, which is what made applying a stair
// Favorite scatter the placed stairs across the project (#576).
// For these types the memo is withheld, so only the settings that live in the
// API_Element struct are applied. The settings that live in the memo's sub-elements (a
// Stair's structure, treads and risers, a Railing's posts) are left untouched too -
// that is the price of the fix, and it is the safe half of the trade-off: an element
// that keeps some of its own settings is recoverable, one that has moved is not.
static bool MemoCarriesGeometry (const API_Elem_Head& header)
{
    switch (GetElemTypeId (header)) {
        case API_StairID:
        case API_RailingID:
        case API_CurtainWallID: return true;
        default:                return false;
    }
}

// ACAPI_Element_ChangeParameters returns APIERR_REFUSEDPAR for a Window or Door, even with a
// Favorite made from that very window (#812). The full mask it is given covers
// API_WindowType::owner and openingBase.markGuid as well - the links to the wall and to the marker, which
// no Favorite can supply. So an opening is changed with ACAPI_Element_Change instead, the call
// SetGDLParametersOfElements and ChangeDetailsOfElements already make on openings, and the
// way they do it: the record handed over is the target's own, and the mask names only the
// fields taken from the Favorite. Those are the opening settings in API_OpeningBaseType -
// library part, size, pens, line types, materials, section attributes - and the reveal
// fields, the same ones ChangeDetailsOfElements writes; the Favorite's A and B parameters in
// its memo match its size. Everything else in API_WindowType stays the target's without
// being named here: its wall, its marker, the position along the wall, the sill height and
// the sill/header anchor that gives it its meaning, the mirroring and side flags and any
// placement field a DevKit adds. The placement fields inside API_OpeningBaseType - the
// sill/header anchor (verticalLink), the subfloor thickness the sill height is measured from,
// and the three mirroring and side flags - are put back from the target for the same reason. The Favorite's marker is not applied.
static GSErrCode ApplyFavoriteToOpening (const API_Element& targetElement, API_Favorite& favorite)
{
    API_Element element = targetElement;
    element.window.openingBase = favorite.element.window.openingBase;
    element.window.openingBase.markGuid = targetElement.window.openingBase.markGuid;
    element.window.openingBase.verticalLink = targetElement.window.openingBase.verticalLink;
    element.window.openingBase.subFloorThickness = targetElement.window.openingBase.subFloorThickness;
    element.window.openingBase.reflected = targetElement.window.openingBase.reflected;
    element.window.openingBase.oSide = targetElement.window.openingBase.oSide;
    element.window.openingBase.refSide = targetElement.window.openingBase.refSide;
    element.window.reveal = favorite.element.window.reveal;
    element.window.revealDepthOffset = favorite.element.window.revealDepthOffset;

    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    ACAPI_ELEMENT_MASK_SET (mask, API_WindowType, openingBase);
    ACAPI_ELEMENT_MASK_SET (mask, API_WindowType, reveal);
    ACAPI_ELEMENT_MASK_SET (mask, API_WindowType, revealDepthOffset);

    API_ElementMemo* memo = favorite.memo.HasValue () && favorite.memo->params != nullptr
        ? favorite.memo.GetPtr ()
        : nullptr;
    const UInt64 memoMask = memo != nullptr ? APIMemoMask_AddPars : 0;
    return ACAPI_Element_Change (&element, &mask, memo, memoMask, true);
}

// The fields of the target element that `keepFields` can copy back after the Favorite has been
// applied (#903). A Favorite captured from a placed element carries that element's size, sill
// height, reference line, top link and Element ID, and ACAPI_Element_ChangeParameters applies
// them all - so swapping only the library part or the wall type of an element whose size,
// position and ID are already right took two or three extra calls per element. The listed
// fields are read off the target before the Favorite is applied and written back afterwards,
// with the same calls ModifyWindows/ModifyDoors/ModifyWalls/SetDetailsOfElements use for them.
// A field the target's type does not have is ignored.
// The cross section of a Column ('width', 'depth') and of a Beam ('width', 'height') is a
// Favorite setting (#2553): it lives in the segments of the memo, which the Favorite's memo
// replaces, so it is kept by writing the target's segment sizes back into the new segments.
// A Column's 'height' is its height, not a cross section size.
struct KeptFields
{
    bool id = false;
    bool layerIndex = false;
    bool width = false;
    bool height = false;
    bool depth = false;
    bool sillHeight = false;
    bool referenceLineLocation = false;
    bool topOffset = false;
    bool relativeTopStory = false;

    bool Any () const
    {
        return id || layerIndex || width || height || depth || sillHeight || referenceLineLocation || topOffset || relativeTopStory;
    }

    // Whether a size of the cross section of a Column or Beam is kept, so that the target's
    // segments must be read before the Favorite is applied.
    bool AnySectionSize (const API_Elem_Head& header) const
    {
        switch (GetElemTypeId (header)) {
            case API_ColumnID: return width || depth;
            case API_BeamID:   return width || height;
            default:           return false;
        }
    }
};

static GS::Optional<GS::UniString> ParseKeptFields (const GS::Array<GS::UniString>& names, KeptFields& kept)
{
    for (const GS::UniString& name : names) {
        if (name == "id") {
            kept.id = true;
        } else if (name == "layerIndex") {
            kept.layerIndex = true;
        } else if (name == "width") {
            kept.width = true;
        } else if (name == "height") {
            kept.height = true;
        } else if (name == "depth") {
            kept.depth = true;
        } else if (name == "sillHeight") {
            kept.sillHeight = true;
        } else if (name == "referenceLineLocation") {
            kept.referenceLineLocation = true;
        } else if (name == "topOffset") {
            kept.topOffset = true;
        } else if (name == "relativeTopStory") {
            kept.relativeTopStory = true;
        } else {
            return GS::UniString::Printf ("Unknown keepFields value '%T'.", name.ToPrintf ());
        }
    }
    return {};
}

// Copies the kept sizes of the cross section from the target's segments as they were before the
// Favorite was applied into its segments now. The Favorite can bring a different number of
// segments; a segment past the old ones takes the sizes of the last old one. The end sizes of
// a tapered segment are kept too: an old segment that was not tapered gives its nominal size,
// so a kept cross section stays the same along the whole element.
template <typename SegmentType>
static void CopySectionSizes (const SegmentType* before, GSSize nBefore, SegmentType* after, GSSize nAfter, bool keepWidth, bool keepHeight)
{
    if (before == nullptr || after == nullptr || nBefore <= 0) {
        return;
    }
    for (GSSize i = 0; i < nAfter; ++i) {
        const API_AssemblySegmentData& source = before[i < nBefore ? i : nBefore - 1].assemblySegmentData;
        API_AssemblySegmentData& target = after[i].assemblySegmentData;
        if (keepWidth) {
            target.nominalWidth = source.nominalWidth;
            target.endWidth = source.isHomogeneous ? source.nominalWidth : source.endWidth;
        }
        if (keepHeight) {
            target.nominalHeight = source.nominalHeight;
            target.endHeight = source.isHomogeneous ? source.nominalHeight : source.endHeight;
        }
    }
}

// Writes the kept sizes of a Column's or Beam's cross section back from `segmentsBefore`, its
// segments read with APIMemoMask_ColumnSegment or APIMemoMask_BeamSegment before the Favorite
// was applied, with the same memo call ModifyColumns/ModifyBeams change the cross section with.
static GSErrCode RestoreKeptSectionSizes (const API_Element& element, const API_ElementMemo& segmentsBefore, const KeptFields& kept)
{
    const API_ElemTypeID typeId = GetElemTypeId (element.header);
    if (typeId != API_ColumnID && typeId != API_BeamID) {
        return NoError;
    }
    const UInt64 memoMask = typeId == API_ColumnID ? APIMemoMask_ColumnSegment : APIMemoMask_BeamSegment;

    API_ElementMemo memo = {};
    const GS::OnExit disposeMemo ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    GSErrCode err = ACAPI_Element_GetMemo (element.header.guid, &memo, memoMask);
    if (err != NoError) {
        return err;
    }

    if (typeId == API_ColumnID) {
        if (memo.columnSegments == nullptr || segmentsBefore.columnSegments == nullptr) {
            return NoError;
        }
        const GSSize nBefore = static_cast<GSSize> (BMGetPtrSize (reinterpret_cast<GSPtr> (segmentsBefore.columnSegments)) / sizeof (API_ColumnSegmentType));
        const GSSize nAfter = static_cast<GSSize> (BMGetPtrSize (reinterpret_cast<GSPtr> (memo.columnSegments)) / sizeof (API_ColumnSegmentType));
        CopySectionSizes (segmentsBefore.columnSegments, nBefore, memo.columnSegments, nAfter, kept.width, kept.depth);
    } else {
        if (memo.beamSegments == nullptr || segmentsBefore.beamSegments == nullptr) {
            return NoError;
        }
        const GSSize nBefore = static_cast<GSSize> (BMGetPtrSize (reinterpret_cast<GSPtr> (segmentsBefore.beamSegments)) / sizeof (API_BeamSegmentType));
        const GSSize nAfter = static_cast<GSSize> (BMGetPtrSize (reinterpret_cast<GSPtr> (memo.beamSegments)) / sizeof (API_BeamSegmentType));
        CopySectionSizes (segmentsBefore.beamSegments, nBefore, memo.beamSegments, nAfter, kept.width, kept.height);
    }

    API_Guid guid = element.header.guid;
    return ACAPI_Element_ChangeMemo (guid, memoMask, &memo);
}

// Writes the kept fields back from `elementBefore`, the target as ACAPI_Element_Get returned it
// before the Favorite was applied, and from `memoBefore`, its memo read with
// APIMemoMask_ElemInfoString - the Element ID lives there (see GetDetailsOfElements), not in the
// API_Element struct. The element is read again after the apply and only the kept fields are
// copied into it and masked, the way ModifyWindows/ModifyWalls change them, so nothing else of
// the now stale `elementBefore` is written. The ID is restored last, with the same memo mask it
// was read with, so the Favorite's own properties cannot overwrite it afterwards. A kept size of
// a Column's or Beam's cross section is written back from `segmentsBefore` (see
// RestoreKeptSectionSizes).
static GSErrCode RestoreKeptFields (const API_Element& elementBefore, API_ElementMemo& memoBefore, const API_ElementMemo& segmentsBefore, const KeptFields& kept)
{
    API_Element element = {};
    element.header.guid = elementBefore.header.guid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return err;
    }

    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    bool hasMaskedField = false;

    if (kept.layerIndex) {
        element.header.layer = elementBefore.header.layer;
        ACAPI_ELEMENT_MASK_SET (mask, API_Elem_Head, layer);
        hasMaskedField = true;
    }

    switch (GetElemTypeId (element.header)) {
        case API_WindowID:
        case API_DoorID:
            if (kept.width) {
                element.window.openingBase.width = elementBefore.window.openingBase.width;
                ACAPI_ELEMENT_MASK_SET (mask, API_WindowType, openingBase.width);
                hasMaskedField = true;
            }
            if (kept.height) {
                element.window.openingBase.height = elementBefore.window.openingBase.height;
                ACAPI_ELEMENT_MASK_SET (mask, API_WindowType, openingBase.height);
                hasMaskedField = true;
            }
            if (kept.sillHeight) {
                element.window.lower = elementBefore.window.lower;
                ACAPI_ELEMENT_MASK_SET (mask, API_WindowType, lower);
                hasMaskedField = true;
            }
            break;
        case API_SkylightID:
            if (kept.width) {
                element.skylight.openingBase.width = elementBefore.skylight.openingBase.width;
                ACAPI_ELEMENT_MASK_SET (mask, API_SkylightType, openingBase.width);
                hasMaskedField = true;
            }
            if (kept.height) {
                element.skylight.openingBase.height = elementBefore.skylight.openingBase.height;
                ACAPI_ELEMENT_MASK_SET (mask, API_SkylightType, openingBase.height);
                hasMaskedField = true;
            }
            break;
        case API_WallID:
            if (kept.height) {
                element.wall.height = elementBefore.wall.height;
                ACAPI_ELEMENT_MASK_SET (mask, API_WallType, height);
                hasMaskedField = true;
            }
            if (kept.referenceLineLocation) {
                element.wall.referenceLineLocation = elementBefore.wall.referenceLineLocation;
                ACAPI_ELEMENT_MASK_SET (mask, API_WallType, referenceLineLocation);
                hasMaskedField = true;
            }
            if (kept.topOffset) {
                element.wall.topOffset = elementBefore.wall.topOffset;
                ACAPI_ELEMENT_MASK_SET (mask, API_WallType, topOffset);
                hasMaskedField = true;
            }
            if (kept.relativeTopStory) {
                element.wall.relativeTopStory = elementBefore.wall.relativeTopStory;
                ACAPI_ELEMENT_MASK_SET (mask, API_WallType, relativeTopStory);
                hasMaskedField = true;
            }
            break;
        case API_ColumnID:
            if (kept.height) {
                element.column.height = elementBefore.column.height;
                ACAPI_ELEMENT_MASK_SET (mask, API_ColumnType, height);
                hasMaskedField = true;
            }
            if (kept.topOffset) {
                element.column.topOffset = elementBefore.column.topOffset;
                ACAPI_ELEMENT_MASK_SET (mask, API_ColumnType, topOffset);
                hasMaskedField = true;
            }
            if (kept.relativeTopStory) {
                element.column.relativeTopStory = elementBefore.column.relativeTopStory;
                ACAPI_ELEMENT_MASK_SET (mask, API_ColumnType, relativeTopStory);
                hasMaskedField = true;
            }
            break;
        default:
            break;
    }

    if (hasMaskedField) {
        err = ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
        if (err != NoError) {
            return err;
        }
    }

    if (kept.AnySectionSize (element.header)) {
        err = RestoreKeptSectionSizes (element, segmentsBefore, kept);
        if (err != NoError) {
            return err;
        }
    }

    if (kept.id) {
        // An element whose ID is empty may come back without the string at all; the memo must
        // carry one for the write, and ACAPI_DisposeElemMemoHdls frees it with the rest.
        if (memoBefore.elemInfoString == nullptr) {
            memoBefore.elemInfoString = new GS::UniString ();
        }
        err = ACAPI_Element_ChangeMemo (element.header.guid, APIMemoMask_ElemInfoString, &memoBefore);
        if (err != NoError) {
            return err;
        }
    }

    return NoError;
}

// Puts the target back on the story it was on before the Favorite was applied, should
// ACAPI_Element_ChangeParameters have moved it despite the target's own story being passed in
// with the Favorite (#1565). Done with the same call SetDetailsOfElements changes floorIndex with.
static GSErrCode RestoreHomeStory (const API_Element& elementBefore)
{
    API_Element element = {};
    element.header.guid = elementBefore.header.guid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return err;
    }
    if (element.header.floorInd == elementBefore.header.floorInd) {
        return NoError;
    }

    element.header.floorInd = elementBefore.header.floorInd;
    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    ACAPI_ELEMENT_MASK_SET (mask, API_Elem_Head, floorInd);
    return ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
}

// Shows a Stair's home story while the Favorite is applied to it, and the story shown before
// afterwards. ACAPI_Element_ChangeParameters moves a Stair to the active story of the floor plan
// (Archicad 30; no Wall, Column, Slab or Curtain Wall), whatever story the element and the mask
// say, and changing floorInd back afterwards answers NoError and does nothing.
class StairStoryGuard {
public:
    explicit StairStoryGuard (const API_Element& element)
    {
        if (GetElemTypeId (element.header) != API_StairID) {
            return;
        }
        API_StoryInfo storyInfo = {};
        const GSErrCode err = ACAPI_ProjectSetting_GetStorySettings (&storyInfo);
        BMKillHandle (reinterpret_cast<GSHandle*> (&storyInfo.data));
        if (err == NoError && storyInfo.actStory != element.header.floorInd) {
            storyBefore = storyInfo.actStory;
            changed = GoToStory (element.header.floorInd);
        }
    }

    ~StairStoryGuard ()
    {
        if (changed) {
            GoToStory (storyBefore);
        }
    }

    StairStoryGuard (const StairStoryGuard&) = delete;
    StairStoryGuard& operator= (const StairStoryGuard&) = delete;

private:
    static bool GoToStory (short index)
    {
        API_StoryCmdType storyCmd = {};
        storyCmd.action = APIStory_GoTo;
        storyCmd.index = index;
        return ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd) == NoError;
    }

    short storyBefore = 0;
    bool  changed = false;
};

// Puts a Stair's flight width back to what it was before the Favorite was applied (#2528). The
// width is part of the stair's geometry, like its baseline, which the Favorite never moves (see
// MemoCarriesGeometry), but it lives in API_StairType, so the full mask handed to
// ACAPI_Element_ChangeParameters applied the Favorite's width: a 1.25 m stair came out 1.10 m
// wide on its own baseline. The target's width is already passed in with the Favorite; should
// Archicad still have changed it, it is written back with the call ModifyStairs makes, without a
// memo, so the baseline stays where it is.
static GSErrCode RestoreStairFlightWidth (const API_Element& elementBefore)
{
    if (GetElemTypeId (elementBefore.header) != API_StairID) {
        return NoError;
    }

    API_Element element = {};
    element.header.guid = elementBefore.header.guid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return err;
    }
    if (std::abs (element.stair.flightWidth - elementBefore.stair.flightWidth) < 1e-6) {
        return NoError;
    }

    element.stair.flightWidth = elementBefore.stair.flightWidth;
    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    ACAPI_ELEMENT_MASK_SET (mask, API_StairType, flightWidth);
    return ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
}

// The mask of the settings on the Floor Plan and Section panel of the element's settings dialog,
// for the 'FloorPlanAndSection' setting group of ApplyFavoritesToElements (#2802): story
// visibility, floor plan display and projection, the pens and line types of the cut, uncut,
// overhead and hidden lines, the cut fill pens and the cover fill - the same fields
// ModifyColumns and ModifyBeams write as the floor plan display. Nothing of the geometry, the
// cross section (building material, profile, size, which live in the memo's segments), the
// structural function or the layer is in it. Returns false for an element type it has no
// field list for.
static bool SetFloorPlanAndSectionMask (const API_Elem_Head& header, API_Element& mask)
{
    switch (GetElemTypeId (header)) {
        case API_ColumnID: {
            API_ColumnType& column = mask.column;
            MaskWholeMember (column.visibility);
            MaskWholeMember (column.isAutoOnStoryVisibility);
            MaskWholeMember (column.displayOption);
            MaskWholeMember (column.viewDepthLimitation);
            MaskWholeMember (column.corePen);
            MaskWholeMember (column.contLtype);
            MaskWholeMember (column.venLinePen);
            MaskWholeMember (column.venLineType);
            MaskWholeMember (column.coreSymbolType);
            MaskWholeMember (column.coreSymbolPen);
            MaskWholeMember (column.coreSymbolPar1);
            MaskWholeMember (column.coreSymbolPar2);
            MaskWholeMember (column.belowViewLinePen);
            MaskWholeMember (column.belowViewLineType);
            MaskWholeMember (column.aboveViewLinePen);
            MaskWholeMember (column.aboveViewLineType);
            MaskWholeMember (column.hiddenLinePen);
            MaskWholeMember (column.hiddenLineType);
#ifdef ServerMainVers_2700
            MaskWholeMember (column.cutFillPen);
            MaskWholeMember (column.cutFillBackgroundPen);
#else
            MaskWholeMember (column.penOverride);
#endif
            MaskWholeMember (column.useCoverFill);
            MaskWholeMember (column.useCoverFillFromSurface);
            MaskWholeMember (column.coverFillOrientationComesFrom3D);
            MaskWholeMember (column.coverFillType);
            MaskWholeMember (column.coverFillForegroundPen);
            MaskWholeMember (column.coverFillBackgroundPen);
            MaskWholeMember (column.coverFillTransformationType);
            MaskWholeMember (column.coverFillTransformation);
            return true;
        }
        case API_BeamID: {
            API_BeamType& beam = mask.beam;
            MaskWholeMember (beam.visibility);
            MaskWholeMember (beam.isAutoOnStoryVisibility);
            MaskWholeMember (beam.displayOption);
            MaskWholeMember (beam.viewDepthLimitation);
            MaskWholeMember (beam.uncutProjectionMode);
            MaskWholeMember (beam.overheadProjectionMode);
            MaskWholeMember (beam.showContourLines);
            MaskWholeMember (beam.showReferenceAxis);
            MaskWholeMember (beam.cutContourLinePen);
            MaskWholeMember (beam.cutContourLineType);
            MaskWholeMember (beam.belowViewLinePen);
            MaskWholeMember (beam.belowViewLineType);
            MaskWholeMember (beam.aboveViewLinePen);
            MaskWholeMember (beam.aboveViewLineType);
            MaskWholeMember (beam.hiddenLinePen);
            MaskWholeMember (beam.hiddenLineType);
            MaskWholeMember (beam.refPen);
            MaskWholeMember (beam.refLtype);
#ifdef ServerMainVers_2700
            MaskWholeMember (beam.cutFillPen);
            MaskWholeMember (beam.cutFillBackgroundPen);
#else
            MaskWholeMember (beam.penOverride);
#endif
            MaskWholeMember (beam.useCoverFill);
            MaskWholeMember (beam.useCoverFillFromSurface);
            MaskWholeMember (beam.coverFillOrientationComesFrom3D);
            MaskWholeMember (beam.coverFillType);
            MaskWholeMember (beam.coverFillForegroundPen);
            MaskWholeMember (beam.coverFillBackgroundPen);
            MaskWholeMember (beam.coverFillTransformationType);
            MaskWholeMember (beam.coverFillTransformation);
            return true;
        }
        default:
            return false;
    }
}

ApplyFavoritesToElementsCommand::ApplyFavoritesToElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ApplyFavoritesToElementsCommand::GetName () const
{
    return "ApplyFavoritesToElements";
}

GS::Optional<GS::UniString> ApplyFavoritesToElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favoritesToApply": {
                "type": "array",
                "description": "The elements and the Favorite to apply to each. Give this or favorite.",
                "items": {
                    "$ref": "#/FavoriteToApply"
                }
            },
            "favorite": {
                "type": "string",
                "description": "The name of one Favorite to apply to many elements, instead of favoritesToApply: to the given elements, or without elements to every element of the Favorite's type that matches the filter. The Favorite is read only once. Needs elements or filter."
            },
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements to apply the single favorite to, one execution result each, in the same order. Only with favorite."
            },
            "filter": {
                "$ref": "#/ElementTypeFloorLayerFilter",
                "description": "Server-side element filter for the single favorite. Without elements the favorite is applied to every element of its type that matches it; an element of elements that does not match it gets a failed execution result. Only with favorite."
            },
            "applySettings": {
                "type": "boolean",
                "description": "Whether to apply the Favorite's settings-type parameters (structure, materials, pens, etc.). The position and the home story are never applied - the element is not moved and stays on its own home story. The height, top link (relativeTopStory, topOffset) and reference line location of a Wall, and the height and top link of a Column, are settings of the Favorite and are applied; keepFields keeps them. A Window or Door takes the Favorite's library part and parameters, size included, while keeping its wall, marker and placement. A Stair keeps its own baseline and flight width. For the hierarchical types (Stair, Railing, Curtain Wall) the settings of the sub-elements are not applied, because they are inseparable from the Favorite's own geometry. A Dimension's text size, text pen and text frame are not changed (tested in Archicad 28): the dimension creation commands take textHeight, textPen and textFrame for them. Default is true."
            },
            "applyClassifications": {
                "type": "boolean",
                "description": "Whether to apply the Favorite's classifications. Default is true."
            },
            "applyCategories": {
                "type": "boolean",
                "description": "Whether to apply the Favorite's element categories (e.g. IFC categories). Default is true."
            },
            "applyProperties": {
                "type": "boolean",
                "description": "Whether to apply the Favorite's property values. Default is true."
            },
            "keepFields": {
                "type": "array",
                "description": "Fields of the target element to keep: after the Favorite has been applied, they are copied back from the target as it was before, so only the Favorite's other settings (e.g. its library part or wall type) take effect. 'id' and 'layerIndex' apply to every element type; 'width', 'height' and 'sillHeight' to a Window or Door ('width' and 'height' also to a Skylight); 'height', 'topOffset' and 'relativeTopStory' to a Wall or Column; 'referenceLineLocation' to a Wall; 'width' and 'depth' (the cross section) to a Column, and 'width' and 'height' (the cross section) to a Beam. The cross section of a Column or Beam is a Favorite setting and is applied unless it is kept. A field the target's type does not have is ignored. To keep a Wall's or Column's top exactly as it was, keep 'height', 'relativeTopStory' and 'topOffset' together - a kept 'height' alone is recomputed by Archicad while the Favorite's relativeTopStory links the top to a story. Default: nothing is kept.",
                "items": {
                    "$ref": "#/FavoriteKeepField"
                }
            },
            "settingGroups": {
                "type": "array",
                "description": "Apply only these panels of the Favorite's settings dialog, and nothing else of it - a positive list instead of keepFields. 'FloorPlanAndSection' applies the Floor Plan and Section settings: story visibility (Show on Stories), floor plan display and projection, the pens and line types of the cut, uncut, overhead and hidden lines (a Beam's reference axis too), the cut fill pens and the cover fill; geometry, size, cross section, building material, profile, layer and the other panels stay the target's. It is supported for Column and Beam elements; another element type gets a failed execution result and is left unchanged. 'ClassificationAndProperties' applies the Favorite's classifications, element categories (e.g. structural function) and property values, each still only when its own apply flag is not false; without it in the list none of them is applied. applySettings false turns 'FloorPlanAndSection' off. keepFields still applies. Default: the whole Favorite is applied as described for applySettings.",
                "items": {
                    "$ref": "#/FavoriteSettingGroup"
                },
                "minItems": 1
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> ApplyFavoritesToElementsCommand::GetRawResponseSchema () const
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

// What ApplyFavoritesToElements applies of a Favorite, and which fields of the target it keeps.
struct FavoriteApplyOptions
{
    bool applySettings = true;
    bool applyClassifications = true;
    bool applyCategories = true;
    bool applyProperties = true;
    KeptFields keptFields;
    // settingGroups (#2802): when given, only the listed panels of the Favorite are applied.
    bool hasSettingGroups = false;
    bool floorPlanAndSection = false;
    bool classificationAndProperties = false;
};

static GS::Optional<GS::UniString> ParseSettingGroups (const GS::Array<GS::UniString>& names, FavoriteApplyOptions& options)
{
    options.hasSettingGroups = true;
    for (const GS::UniString& name : names) {
        if (name == "FloorPlanAndSection") {
            options.floorPlanAndSection = true;
        } else if (name == "ClassificationAndProperties") {
            options.classificationAndProperties = true;
        } else {
            return GS::UniString::Printf ("Unknown settingGroups value '%T'.", name.ToPrintf ());
        }
    }
    // The classifications, categories and properties of the Favorite are the Classification and
    // Properties panel: without it in the list none of them is applied, whatever their own flags.
    if (!options.classificationAndProperties) {
        options.applyClassifications = false;
        options.applyCategories = false;
        options.applyProperties = false;
    }
    return {};
}

// Reads the Favorite of the given name for ApplyFavoritesToElements, with its memo, properties,
// classifications and element category values. On an error the memo is disposed and errorMessage
// says what went wrong; otherwise the caller disposes the memo.
static GSErrCode GetFavoriteToApply (const GS::UniString& favoriteName, API_Favorite& favorite, GS::UniString& errorMessage)
{
    favorite.memo.New ();
    favorite.properties.New ();
    favorite.classifications.New ();
    favorite.elemCategoryValues.New ();
    favorite.name = favoriteName;

    const GSErrCode err = GetFavoriteRefusingAnalyticalSupportsAndLoads (favorite);
    if (err == NoError) {
        return NoError;
    }
    ACAPI_DisposeElemMemoHdls (&favorite.memo.Get ());
    errorMessage = err == APIERR_REFUSEDCMD
        ? "Archicad does not give out the settings of this Favorite as element settings, so they cannot be applied to elements (the case for Drawing favorites). ApplyFavoritesToElementDefaults can still make them the tool's defaults."
        : "Failed to get favorite";
    return err;
}

// Applies a Favorite read by GetFavoriteToApply to one target element, as ACAPI_Element_Get
// returned it, and returns the element's execution result. This is the per-element part of
// ApplyFavoritesToElements, shared by its favoritesToApply list and its single favorite, so
// both apply a Favorite the same way. It does not dispose the Favorite's memo, so one Favorite
// can be applied to many elements.
static GS::ObjectState ApplyFavoriteToElement (const API_Element& targetElement, API_Favorite& favorite, const FavoriteApplyOptions& options)
{
    const API_Guid targetGuid = targetElement.header.guid;

    // Compare the type ID only - never the whole API_ElemType. On AC26+ that struct
    // also carries the variationID, and a Window favorite can legitimately hold a
    // different variation than the window it is applied to (dual-use library parts
    // report APIVarId_CornerWindow even when placed as regular windows), which made
    // every Window favorite look like a type mismatch. The same guard elsewhere
    // (see ExtendedElementCommands.cpp) compares the type ID for this reason.
    if (GetElemTypeId (favorite.element.header) != GetElemTypeId (targetElement.header)) {
        return CreateFailedExecutionResult (APIERR_BADID, "The Favorite's element type does not match the target element's type.");
    }

    // Checked before anything is applied, so an element of a type without the group's field list
    // is left as it was instead of getting only the Favorite's classifications (#2802).
    API_Element settingGroupsMask = {};
    ACAPI_ELEMENT_MASK_CLEAR (settingGroupsMask);
    const bool applySettingGroups = options.applySettings && options.hasSettingGroups && options.floorPlanAndSection;
    if (applySettingGroups && !SetFloorPlanAndSectionMask (targetElement.header, settingGroupsMask)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "settingGroups: 'FloorPlanAndSection' is only supported for Column and Beam elements yet; nothing was applied to this element.");
    }

    // The Element ID is read off the memo before anything is applied - see RestoreKeptFields.
    API_ElementMemo targetIdMemo = {};
    const GS::OnExit disposeTargetIdMemo ([&targetIdMemo] () { ACAPI_DisposeElemMemoHdls (&targetIdMemo); });
    GSErrCode err = NoError;
    if (options.keptFields.id) {
        err = ACAPI_Element_GetMemo (targetGuid, &targetIdMemo, APIMemoMask_ElemInfoString);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Failed to read the ID of the element");
        }
    }

    // So are the segments of a Column or Beam whose cross section is kept (#2553).
    API_ElementMemo targetSegmentsMemo = {};
    const GS::OnExit disposeTargetSegmentsMemo ([&targetSegmentsMemo] () { ACAPI_DisposeElemMemoHdls (&targetSegmentsMemo); });
    if (options.keptFields.AnySectionSize (targetElement.header)) {
        const UInt64 segmentsMask = GetElemTypeId (targetElement.header) == API_ColumnID ? APIMemoMask_ColumnSegment : APIMemoMask_BeamSegment;
        err = ACAPI_Element_GetMemo (targetGuid, &targetSegmentsMemo, segmentsMask);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Failed to read the cross section of the element");
        }
    }

    // ACAPI_Element_ChangeParameters (unlike ACAPI_Element_Change) only ever touches
    // settings-type parameters of the API_Element itself, never its geometry, and
    // always keeps the target's own guid - exactly the "apply favorite settings"
    // semantics we want here. The memo is the one part that can carry geometry, so
    // it is withheld for the types where it does (see MemoCarriesGeometry above).
    if (options.hasSettingGroups) {
        // Only the masked fields of the listed panels, and no memo: the memo carries the cross
        // section (building material, profile, size) and the geometry, none of which is on them.
        if (applySettingGroups) {
            GS::Array<API_Guid> targetGuids;
            targetGuids.Push (targetGuid);
            err = ACAPI_Element_ChangeParameters (targetGuids, &favorite.element, nullptr, &settingGroupsMask);
        }
    } else if (options.applySettings) {
        if (IsWindowOrDoor (targetElement.header)) {
            err = ApplyFavoriteToOpening (targetElement, favorite);
        } else {
            API_Element mask = {};
            ACAPI_ELEMENT_MASK_SETFULL (mask);

            GS::Array<API_Guid> targetGuids;
            targetGuids.Push (targetGuid);

            const API_ElementMemo* memoToApply = MemoCarriesGeometry (targetElement.header)
                ? nullptr
                : favorite.memo.GetPtr ();

            // The home story is part of the header the full mask covers, and the Favorite
            // carries the story of the element it was captured from: applied as is, it moved
            // a Wall from story 2 down to story 0 (#1565). The target keeps its own story.
            favorite.element.header.floorInd = targetElement.header.floorInd;
            mask.header.floorInd = 0;

            // A Stair's flight width is its geometry too, kept like its baseline (#2528).
            if (GetElemTypeId (targetElement.header) == API_StairID) {
                favorite.element.stair.flightWidth = targetElement.stair.flightWidth;
                mask.stair.flightWidth = 0;
            }

            {
                const StairStoryGuard stairStoryGuard (targetElement);
                err = ACAPI_Element_ChangeParameters (targetGuids, &favorite.element, memoToApply, &mask);
                if (err == NoError) {
                    err = RestoreHomeStory (targetElement);
                }
                if (err == NoError) {
                    err = RestoreStairFlightWidth (targetElement);
                }
            }
            // Read back: a Stair that is on another story than before is no success.
            API_Elem_Head headerAfter = {};
            headerAfter.guid = targetGuid;
            if (err == NoError && GetElemTypeId (targetElement.header) == API_StairID &&
                ACAPI_Element_GetHeader (&headerAfter) == NoError && headerAfter.floorInd != targetElement.header.floorInd) {
                return CreateFailedExecutionResult (APIERR_GENERAL, GS::UniString::Printf (
                    "The favorite was applied, but Archicad moved the stair from story %d to story %d.",
                    static_cast<int> (targetElement.header.floorInd), static_cast<int> (headerAfter.floorInd)));
            }
        }
    }
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to apply favorite to element");
    }

    if (options.applyClassifications) {
        for (const GS::Pair<API_Guid, API_Guid>& pair : *favorite.classifications) {
            ACAPI_Element_AddClassificationItem (targetGuid, pair.second);
        }
    }

    if (options.applyCategories) {
        for (const API_ElemCategoryValue& categoryValue : *favorite.elemCategoryValues) {
            TAPIR_Element_SetCategoryValue (targetGuid, categoryValue);
        }
    }

    if (options.applyProperties) {
        ACAPI_Element_SetProperties (targetGuid, *favorite.properties);
    }

    if (options.keptFields.Any ()) {
        err = RestoreKeptFields (targetElement, targetIdMemo, targetSegmentsMemo, options.keptFields);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "The favorite was applied, but a field listed in keepFields could not be restored");
        }
    }

    return CreateSuccessfulExecutionResult ();
}

GS::ObjectState ApplyFavoritesToElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    FavoriteApplyOptions options;
    parameters.Get ("applySettings", options.applySettings);
    parameters.Get ("applyClassifications", options.applyClassifications);
    parameters.Get ("applyCategories", options.applyCategories);
    parameters.Get ("applyProperties", options.applyProperties);

    GS::Array<GS::UniString> keepFieldNames;
    if (parameters.Get ("keepFields", keepFieldNames)) {
        const auto parseError = ParseKeptFields (keepFieldNames, options.keptFields);
        if (parseError.HasValue ()) {
            return CreateErrorResponse (APIERR_BADPARS, parseError.Get ());
        }
    }

    GS::Array<GS::UniString> settingGroupNames;
    if (parameters.Get ("settingGroups", settingGroupNames)) {
        const auto parseError = ParseSettingGroups (settingGroupNames, options);
        if (parseError.HasValue ()) {
            return CreateErrorResponse (APIERR_BADPARS, parseError.Get ());
        }
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    GS::UniString singleFavoriteName;
    if (parameters.Get ("favorite", singleFavoriteName)) {
        // One Favorite applied to many elements, read once (#1253).
        if (parameters.Contains ("favoritesToApply")) {
            return CreateErrorResponse (APIERR_BADPARS, "Give either 'favoritesToApply' or 'favorite', not both.");
        }
        const GS::ObjectState* filterObj = parameters.Get ("filter");
        const bool hasElements = parameters.Contains ("elements");
        if (!hasElements && filterObj == nullptr) {
            return CreateErrorResponse (APIERR_BADPARS, "Give 'elements' or 'filter' with 'favorite', so that it is not applied to the whole project by accident.");
        }

        ElementTypeFloorLayerFilter filter;
        if (filterObj != nullptr) {
            const auto filterError = filter.Read (*filterObj);
            if (filterError.HasValue ()) {
                return CreateErrorResponse (APIERR_BADPARS, "filter: " + filterError.Get ());
            }
        }

        API_Favorite favorite;
        GS::UniString favoriteErrorMessage;
        const GSErrCode favoriteErr = GetFavoriteToApply (singleFavoriteName, favorite, favoriteErrorMessage);
        if (favoriteErr != NoError) {
            return CreateErrorResponse (favoriteErr, GS::UniString::Printf ("Favorite '%T': ", singleFavoriteName.ToPrintf ()) + favoriteErrorMessage);
        }
        const GS::OnExit disposeFavoriteMemo ([&favorite] () { ACAPI_DisposeElemMemoHdls (&favorite.memo.Get ()); });

        GS::Array<API_Guid> targetGuids;
        if (hasElements) {
            GS::Array<GS::ObjectState> elements;
            parameters.Get ("elements", elements);
            targetGuids = elements.Transform<API_Guid> (GetGuidFromElementsArrayItem);
        } else {
            // Only elements of the Favorite's type can take it.
            const GSErrCode err = ACAPI_Element_GetElemList (GetElemTypeId (favorite.element.header), &targetGuids);
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to list the elements of the Favorite's type.");
            }
        }

        ACAPI_CallUndoableCommand ("ApplyFavoritesToElements", [&]() -> GSErrCode {
            for (const API_Guid& targetGuid : targetGuids) {
                API_Element targetElement = {};
                targetElement.header.guid = targetGuid;
                const GSErrCode err = ACAPI_Element_Get (&targetElement);
                if (err != NoError) {
                    executionResults (CreateFailedExecutionResult (err, "Failed to find element"));
                    continue;
                }

                // A listed element gets a result even when the filter leaves it out, so that the
                // results line up with 'elements'.
                if (!filter.Matches (targetElement.header)) {
                    if (hasElements) {
                        executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Not applied: the element does not match the filter."));
                    }
                    continue;
                }

                executionResults (ApplyFavoriteToElement (targetElement, favorite, options));
            }
            return NoError;
        });

        return response;
    }

    GS::Array<GS::ObjectState> favoritesToApply;
    if (!parameters.Get ("favoritesToApply", favoritesToApply)) {
        return CreateErrorResponse (APIERR_BADPARS, "Give 'favoritesToApply', or 'favorite' with 'elements' or 'filter'.");
    }
    if (parameters.Contains ("elements") || parameters.Contains ("filter")) {
        return CreateErrorResponse (APIERR_BADPARS, "'elements' and 'filter' only go with 'favorite'; each item of 'favoritesToApply' names its own element.");
    }

    ACAPI_CallUndoableCommand ("ApplyFavoritesToElements", [&]() -> GSErrCode {
        for (const GS::ObjectState& item : favoritesToApply) {
            const GS::ObjectState* elementId = item.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            API_Element targetElement = {};
            targetElement.header.guid = GetGuidFromObjectState (*elementId);
            const GSErrCode err = ACAPI_Element_Get (&targetElement);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to find element"));
                continue;
            }

            GS::UniString favoriteName;
            item.Get ("favorite", favoriteName);
            API_Favorite favorite;
            GS::UniString favoriteErrorMessage;
            const GSErrCode favoriteErr = GetFavoriteToApply (favoriteName, favorite, favoriteErrorMessage);
            if (favoriteErr != NoError) {
                executionResults (CreateFailedExecutionResult (favoriteErr, favoriteErrorMessage));
                continue;
            }

            executionResults (ApplyFavoriteToElement (targetElement, favorite, options));
            ACAPI_DisposeElemMemoHdls (&favorite.memo.Get ());
        }

        return NoError;
    });

    return response;
}

// ============================================================================
// UpdateFavoritesFromElements — wraps ACAPI_Favorite_Change, the "re-capture
// settings into an EXISTING Favorite" counterpart to CreateFavoritesFromElements
// (which always makes a new entry). Shares BuildFavoriteFromElement (above) with
// CreateFavoritesFromElementsCommand - only the final ACAPI_Favorite_* call differs.
// ============================================================================

UpdateFavoritesFromElementsCommand::UpdateFavoritesFromElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String UpdateFavoritesFromElementsCommand::GetName () const
{
    return "UpdateFavoritesFromElements";
}

GS::Optional<GS::UniString> UpdateFavoritesFromElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favoritesFromElements": {
                "type": "array",
                "items": {
                    "$ref": "#/FavoritesFromElementUpdate"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "favoritesFromElements"
        ]
    })";
}

GS::Optional<GS::UniString> UpdateFavoritesFromElementsCommand::GetRawResponseSchema () const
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

GS::ObjectState UpdateFavoritesFromElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> favoritesFromElements;
    parameters.Get ("favoritesFromElements", favoritesFromElements);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand ("UpdateFavoritesFromElements", [&]() -> GSErrCode {
        for (const GS::ObjectState& favoriteFromElement : favoritesFromElements) {
            // One API_Favorite per element, as in CreateFavoritesFromElements.
            API_Favorite favorite;
            favorite.memo.New ();
            favorite.properties.New ();
            favorite.classifications.New ();
            favorite.elemCategoryValues.New ();
            favorite.subElements.New ();
            const GS::OnExit disposeMemos ([&favorite] () { DisposeFavoriteMemos (favorite); });

            favoriteFromElement.Get ("favorite", favorite.name);

            const API_Guid elemGuid = GetGuidFromElementsArrayItem (favoriteFromElement);
#ifdef ServerMainVers_2900
            const GS::Optional<GS::ObjectState> mepResult = UpdateFavoriteFromMEPElement (elemGuid, favorite.name);
            if (mepResult.HasValue ()) {
                executionResults (*mepResult);
                continue;
            }
#endif
            auto buildErr = BuildFavoriteFromElement (elemGuid, favorite);
            if (buildErr.HasValue ()) {
                executionResults (*buildErr);
                continue;
            }

            // Without a mask ACAPI_Favorite_Change answers NoError and keeps the old settings:
            // a Favorite updated from a 0.3 m wall still placed the 0.2 m wall it was made
            // from (#2470). Every field of the element and every memo part are written, as
            // CreateFavoritesFromElements captures all of them.
            API_Element mask;
            ACAPI_ELEMENT_MASK_SETFULL (mask);
            GSErrCode err = ACAPI_Favorite_Change (favorite, &mask, APIMemoMask_All);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to update the favorite"));
                continue;
            }

            executionResults (CreateSuccessfulExecutionResult ());
        }

        return NoError;
    });

    return response;
}

// ============================================================================
// RenameFavorites / DeleteFavorites — trivial batch wrappers around
// ACAPI_Favorite_Rename / ACAPI_Favorite_Delete.
// ============================================================================

RenameFavoritesCommand::RenameFavoritesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String RenameFavoritesCommand::GetName () const
{
    return "RenameFavorites";
}

GS::Optional<GS::UniString> RenameFavoritesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "renames": {
                "type": "array",
                "items": {
                    "$ref": "#/FavoriteRename"
                }
            }
        },
        "additionalProperties": false,
        "required": ["renames"]
    })";
}

GS::Optional<GS::UniString> RenameFavoritesCommand::GetRawResponseSchema () const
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

GS::ObjectState RenameFavoritesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> renames;
    parameters.Get ("renames", renames);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand ("RenameFavorites", [&]() -> GSErrCode {
        for (const GS::ObjectState& rename : renames) {
            GS::UniString oldName;
            GS::UniString newName;
            rename.Get ("oldName", oldName);
            rename.Get ("newName", newName);

            const GSErrCode err = ACAPI_Favorite_Rename (oldName, newName);
            executionResults (err == NoError ? CreateSuccessfulExecutionResult () : CreateFailedExecutionResult (err, "Failed to rename favorite"));
        }

        return NoError;
    });

    return response;
}

DeleteFavoritesCommand::DeleteFavoritesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteFavoritesCommand::GetName () const
{
    return "DeleteFavorites";
}

GS::Optional<GS::UniString> DeleteFavoritesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favorites": {
                "$ref": "#/Favorites"
            }
        },
        "additionalProperties": false,
        "required": ["favorites"]
    })";
}

GS::Optional<GS::UniString> DeleteFavoritesCommand::GetRawResponseSchema () const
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

GS::ObjectState DeleteFavoritesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::UniString> favorites;
    parameters.Get ("favorites", favorites);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand ("DeleteFavorites", [&]() -> GSErrCode {
        for (const GS::UniString& favoriteName : favorites) {
            const GSErrCode err = ACAPI_Favorite_Delete (favoriteName);
            executionResults (err == NoError ? CreateSuccessfulExecutionResult () : CreateFailedExecutionResult (err, "Failed to delete favorite"));
        }

        return NoError;
    });

    return response;
}

SearchFavoritesCommand::SearchFavoritesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SearchFavoritesCommand::GetName () const
{
    return "SearchFavorites";
}

GS::Optional<GS::UniString> SearchFavoritesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "query": {
                "type": "string",
                "description": "Optional case-insensitive substring to search in favorite name or folder hierarchy."
            },
            "elementType": {
                "$ref": "#/ElementType",
                "description": "Optional filter by element type. If omitted, searches across all element types."
            },
            "limit": {
                "type": "integer",
                "description": "Maximum number of matching favorites to return.",
                "minimum": 1
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> SearchFavoritesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favorites": {
                "type": "array",
                "description": "The matching Favorites, each with its element type and folder.",
                "items": {
                    "$ref": "#/FavoriteSummary"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "favorites"
        ]
    })";
}

GS::ObjectState SearchFavoritesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString query;
    const bool hasQuery = parameters.Get ("query", query) && !query.IsEmpty ();
    const GS::UniString queryLower = hasQuery ? GetLowerCasedString (query) : GS::EmptyUniString;

    GS::Array<API_ElemTypeID> typesToQuery;
    GS::UniString elementTypeStr;
    if (parameters.Get ("elementType", elementTypeStr) && !elementTypeStr.IsEmpty ()) {
        const API_ElemTypeID elemType = GetElementTypeFromNonLocalizedName (elementTypeStr);
        if (elemType == API_ZombieElemID) {
            return CreateErrorResponse (APIERR_BADPARS,
                GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ()));
        }
        typesToQuery.Push (elemType);
    } else {
        // Every element type, as ScanFavorites in AttributeCommands.cpp does: a type without
        // Favorites (or one ACAPI_Favorite_GetNum refuses) is skipped in the loop below.
        for (Int32 type = API_FirstElemType; type <= API_LastElemType; ++type) {
            typesToQuery.Push (static_cast<API_ElemTypeID> (type));
        }
    }

    Int32 limit = 0;
    const bool hasLimit = parameters.Get ("limit", limit) && limit > 0;

    GS::ObjectState response;
    const auto& favoritesList = response.AddList<GS::ObjectState> ("favorites");

    Int32 matchCount = 0;

    for (const API_ElemTypeID typeId : typesToQuery) {
        if (hasLimit && matchCount >= limit) {
            break;
        }

        short count = 0;
        GS::Array<API_FavoriteFolderHierarchy> folders;
        GS::Array<GS::UniString> names;

#ifdef ServerMainVers_2600
        GSErrCode err = ACAPI_Favorite_GetNum (typeId, &count, &folders, &names);
#else
        API_ElemVariationID variation = APIVarId_Generic;
        GSErrCode err = ACAPI_Favorite_GetNum (typeId, variation, &count, &folders, &names);
#endif
        if (err != NoError || names.IsEmpty ()) {
            continue;
        }

        const GS::UniString elementTypeName = GetElementTypeNonLocalizedName (typeId);

        for (UIndex i = 0; i < names.GetSize (); ++i) {
            if (hasLimit && matchCount >= limit) {
                break;
            }

            const GS::UniString& favoriteName = names[i];
            bool matches = !hasQuery;

            if (hasQuery) {
                if (GetLowerCasedString (favoriteName).Contains (queryLower)) {
                    matches = true;
                } else if (i < folders.GetSize ()) {
                    for (const GS::UniString& folderSegment : folders[i]) {
                        if (GetLowerCasedString (folderSegment).Contains (queryLower)) {
                            matches = true;
                            break;
                        }
                    }
                }
            }

            if (!matches) {
                continue;
            }

            GS::ObjectState favoriteItem;
            favoriteItem.Add ("name", favoriteName);
            favoriteItem.Add ("elementType", elementTypeName);

            if (i < folders.GetSize () && !folders[i].IsEmpty ()) {
                const auto& folderList = favoriteItem.AddList<GS::UniString> ("folder");
                for (const GS::UniString& folderSegment : folders[i]) {
                    folderList (folderSegment);
                }
            }

            favoritesList (favoriteItem);
            matchCount++;
        }
    }

    return response;
}

#ifdef ServerMainVers_2900

// Writes the folder, its Favorites and its subfolders recursively. The path is
// built while walking down from the root, whose name and path are empty.
static GSErrCode AddFavoriteFolderToObjectState (const ACAPI::Favorite::FavoriteFolder& folder, const GS::UniString& name, const GS::Array<GS::UniString>& path, GS::ObjectState& os, GS::UniString& errorMessage)
{
    os.Add ("name", name);
    os.Add ("path", path);

    GS::Array<GS::UniString> favoriteNames;
    for (const ACAPI::Favorite::Favorite& favorite : folder.GetFavorites ()) {
        const auto favoriteName = favorite.GetName ();
        if (favoriteName.IsErr ()) {
            errorMessage = "Failed to get the name of a Favorite.";
            return favoriteName.UnwrapErr ().kind;
        }
        favoriteNames.Push (favoriteName.Unwrap ());
    }
    os.Add ("favorites", favoriteNames);

    const auto& subFoldersList = os.AddList<GS::ObjectState> ("subFolders");
    for (const ACAPI::Favorite::FavoriteFolder& subFolder : folder.GetSubFolders ()) {
        const auto subFolderName = subFolder.GetName ();
        if (subFolderName.IsErr ()) {
            errorMessage = "Failed to get the name of a Favorite folder.";
            return subFolderName.UnwrapErr ().kind;
        }
        GS::Array<GS::UniString> subFolderPath = path;
        subFolderPath.Push (subFolderName.Unwrap ());

        GS::ObjectState subFolderOs;
        const GSErrCode err = AddFavoriteFolderToObjectState (subFolder, subFolderName.Unwrap (), subFolderPath, subFolderOs, errorMessage);
        if (err != NoError) {
            return err;
        }
        subFoldersList (subFolderOs);
    }

    return NoError;
}

#endif

GetFavoriteFoldersCommand::GetFavoriteFoldersCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetFavoriteFoldersCommand::GetName () const
{
    return "GetFavoriteFolders";
}

GS::Optional<GS::UniString> GetFavoriteFoldersCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "rootFolder": {
                "$ref": "#/FavoriteFolderDetails"
            }
        },
        "additionalProperties": false,
        "required": [
            "rootFolder"
        ]
    })";
}

GS::ObjectState GetFavoriteFoldersCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
    const auto rootFolder = manager.GetRootFolder ();
    if (rootFolder.IsErr ()) {
        return CreateErrorResponse (rootFolder.UnwrapErr ().kind, "Failed to get the root folder of the Favorites.");
    }

    GS::ObjectState rootFolderOs;
    GS::UniString errorMessage;
    const GSErrCode err = AddFavoriteFolderToObjectState (rootFolder.Unwrap (), GS::UniString (), GS::Array<GS::UniString> (), rootFolderOs, errorMessage);
    if (err != NoError) {
        return CreateErrorResponse (err, errorMessage);
    }

    GS::ObjectState response;
    response.Add ("rootFolder", rootFolderOs);
    return response;
#else
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 29 or newer.");
#endif
}

#ifdef ServerMainVers_2900

// The name, folder path, classifications, category values and properties of the
// Favorite, or an error item when one of them cannot be read.
static GS::ObjectState GetFavoriteContentObjectState (const ACAPI::Favorite::Favorite& favorite, const GS::Array<GS::UniString>& folderPath)
{
    const auto favoriteName = favorite.GetName ();
    if (favoriteName.IsErr ()) {
        return CreateErrorResponse (favoriteName.UnwrapErr ().kind, "Failed to get the name of a Favorite.");
    }
    const GS::UniString name = favoriteName.Unwrap ();

    const auto classifications = favorite.GetClassifications ();
    if (classifications.IsErr ()) {
        return CreateErrorResponse (classifications.UnwrapErr ().kind, GS::UniString::Printf ("Failed to get the classifications of the Favorite '%T'.", name.ToPrintf ()));
    }
    const auto categoryValues = favorite.GetElemCategoryValues ();
    if (categoryValues.IsErr ()) {
        return CreateErrorResponse (categoryValues.UnwrapErr ().kind, GS::UniString::Printf ("Failed to get the category values of the Favorite '%T'.", name.ToPrintf ()));
    }
    const auto properties = favorite.GetProperties ();
    if (properties.IsErr ()) {
        return CreateErrorResponse (properties.UnwrapErr ().kind, GS::UniString::Printf ("Failed to get the properties of the Favorite '%T'.", name.ToPrintf ()));
    }

    GS::ObjectState favoriteOs ("name", name);

    const auto& folderPathAdder = favoriteOs.AddList<GS::UniString> ("folderPath");
    for (const GS::UniString& folderName : folderPath) {
        folderPathAdder (folderName);
    }

    // The pairs are (classification system, classification item), as ACAPI_Element_GetClassificationItems gives them.
    const auto& classificationsAdder = favoriteOs.AddList<GS::ObjectState> ("classifications");
    for (const GS::Pair<API_Guid, API_Guid>& pair : classifications.Unwrap ()) {
        GS::ObjectState classificationId ("classificationSystemId", CreateGuidObjectState (pair.first));
        if (pair.second != APINULLGuid) {
            classificationId.Add ("classificationItemId", CreateGuidObjectState (pair.second));
        }
        classificationsAdder (GS::ObjectState ("classificationId", classificationId));
    }

    const auto& categoryValuesAdder = favoriteOs.AddList<GS::ObjectState> ("categoryValues");
    for (const API_ElemCategoryValue& value : categoryValues.Unwrap ()) {
        const char* type = CategoryTypeToString (value.category.categoryID);
        if (type == nullptr) {
            continue;
        }
        categoryValuesAdder (GS::ObjectState (
            "type", GS::UniString (type),
            "categoryId", CreateGuidObjectState (value.category.guid),
            "categoryValueId", CreateGuidObjectState (value.guid),
            "name", GS::UniString (value.name)));
    }

    const auto& propertiesAdder = favoriteOs.AddList<GS::ObjectState> ("properties");
    for (const API_Property& property : properties.Unwrap ()) {
        GS::ObjectState propertyOs ("propertyId", CreateGuidObjectState (property.definition.guid));
        if (property.status == API_Property_NotAvailable || property.status == API_Property_NotEvaluated) {
            propertyOs.Add ("error", GS::ObjectState ("code", APIERR_BADPROPERTY, "message", GS::UniString ("Not available or not evaluated property.")));
            propertiesAdder (propertyOs);
            continue;
        }
        GS::UniString valueString;
        const GSErrCode err = ACAPI_Property_GetPropertyValueString (property, &valueString);
        if (err == NoError) {
            propertyOs.Add ("propertyValue", GS::ObjectState ("value", valueString));
        } else {
            propertyOs.Add ("error", GS::ObjectState ("code", err, "message", GS::UniString ("Failed to get property value as string.")));
        }
        propertiesAdder (propertyOs);
    }

    return favoriteOs;
}

// Collects the Favorites of the folder at folderPath and of its subfolders, recursively.
// folderPath leaves the root folder out, as the folder commands take it: the path Archicad's
// FavoriteFolder::GetPath gives starts with the root's name, which depends on the UI language.
static void CollectFavoriteContentsOfFolder (const ACAPI::Favorite::FavoriteFolder& folder, const GS::Array<GS::UniString>& folderPath, GS::Array<GS::ObjectState>& favorites)
{
    for (const ACAPI::Favorite::Favorite& favorite : folder.GetFavorites ()) {
        if (!favorite.IsValid ()) {
            continue;
        }
        favorites.Push (GetFavoriteContentObjectState (favorite, folderPath));
    }
    for (const ACAPI::Favorite::FavoriteFolder& subFolder : folder.GetSubFolders ()) {
        const auto subFolderName = subFolder.GetName ();
        if (subFolderName.IsErr ()) {
            favorites.Push (CreateErrorResponse (subFolderName.UnwrapErr ().kind, "Failed to get the name of a Favorites folder; its Favorites are left out."));
            continue;
        }
        GS::Array<GS::UniString> subFolderPath = folderPath;
        subFolderPath.Push (subFolderName.Unwrap ());
        CollectFavoriteContentsOfFolder (subFolder, subFolderPath, favorites);
    }
}

// Adds the folder to the response as "folder", with its path built from the
// parent path and the folder's name read back from Archicad.
static GSErrCode AddFavoriteFolderToResponse (const ACAPI::Favorite::FavoriteFolder& folder, const GS::Array<GS::UniString>& parentPath, GS::ObjectState& response, GS::UniString& errorMessage)
{
    const auto folderName = folder.GetName ();
    if (folderName.IsErr ()) {
        errorMessage = "Failed to get the name of a Favorite folder.";
        return folderName.UnwrapErr ().kind;
    }
    GS::Array<GS::UniString> folderPath = parentPath;
    folderPath.Push (folderName.Unwrap ());

    GS::ObjectState folderOs;
    const GSErrCode err = AddFavoriteFolderToObjectState (folder, folderName.Unwrap (), folderPath, folderOs, errorMessage);
    if (err != NoError) {
        return err;
    }
    response.Add ("folder", folderOs);
    return NoError;
}

// Refuses a name a subfolder of the parent already has: the commands find a
// folder by its path, so two folders of the same name could not be told apart.
static GSErrCode CheckFavoriteFolderNameIsFree (const ACAPI::Favorite::FavoriteFolder& parentFolder, const GS::UniString& name, GS::UniString& errorMessage)
{
    for (const ACAPI::Favorite::FavoriteFolder& sibling : parentFolder.GetSubFolders ()) {
        const auto siblingName = sibling.GetName ();
        if (siblingName.IsErr ()) {
            errorMessage = "Failed to get the name of a Favorite folder.";
            return siblingName.UnwrapErr ().kind;
        }
        if (siblingName.Unwrap () == name) {
            errorMessage = GS::UniString::Printf ("A Favorite folder named '%T' already exists in the same folder.", name.ToPrintf ());
            return APIERR_NAMEALREADYUSED;
        }
    }
    return NoError;
}

#endif

GetFavoriteContentsCommand::GetFavoriteContentsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetFavoriteContentsCommand::GetName () const
{
    return "GetFavoriteContents";
}

GS::Optional<GS::UniString> GetFavoriteContentsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "folderPath": {
                "type": "array",
                "description": "The folder to read, the folder names from the root of the Favorites palette down. The Favorites of its subfolders are returned too. Omit it or leave it empty for every Favorite.",
                "items": {
                    "type": "string"
                }
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> GetFavoriteContentsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favorites": {
                "type": "array",
                "description": "The Favorites of the folder and of its subfolders, or an error for a Favorite that could not be read.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/FavoriteContents"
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
            "favorites"
        ]
    })";
}

GS::ObjectState GetFavoriteContentsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::Array<GS::UniString> folderPath;
    parameters.Get ("folderPath", folderPath);

    const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
    std::optional<ACAPI::Favorite::FavoriteFolder> folder;
    GS::UniString errorMessage;
    const GSErrCode err = FindFavoriteFolderOfPath (manager, folderPath, folder, errorMessage);
    if (err != NoError) {
        return CreateErrorResponse (err, errorMessage);
    }

    GS::Array<GS::ObjectState> favorites;
    CollectFavoriteContentsOfFolder (*folder, folderPath, favorites);

    GS::ObjectState response;
    const auto& favoritesAdder = response.AddList<GS::ObjectState> ("favorites");
    for (const GS::ObjectState& favoriteOs : favorites) {
        favoritesAdder (favoriteOs);
    }
    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 29 or newer.");
#endif
}

#ifdef ServerMainVers_2900

// Finds the Favorite by name, in the folder at folderPath when it is given
// (only directly in that folder, not in its subfolders), anywhere otherwise.
static GSErrCode FindFavoriteToDelete (const ACAPI::Favorite::FavoriteManager& manager, const GS::UniString& name, const GS::Array<GS::UniString>* folderPath, std::optional<ACAPI::Favorite::Favorite>& favorite, GS::UniString& errorMessage)
{
    if (folderPath == nullptr) {
        const auto found = manager.GetFavoriteByName (name);
        if (found.IsErr ()) {
            errorMessage = GS::UniString::Printf ("Favorite '%T' not found.", name.ToPrintf ());
            return found.UnwrapErr ().kind;
        }
        favorite.emplace (found.Unwrap ());
        return NoError;
    }

    std::optional<ACAPI::Favorite::FavoriteFolder> folder;
    const GSErrCode err = FindFavoriteFolderOfPath (manager, *folderPath, folder, errorMessage);
    if (err != NoError) {
        return err;
    }
    for (const ACAPI::Favorite::Favorite& candidate : folder->GetFavorites ()) {
        const auto candidateName = candidate.GetName ();
        if (candidateName.IsOk () && candidateName.Unwrap () == name) {
            favorite.emplace (candidate);
            return NoError;
        }
    }
    errorMessage = GS::UniString::Printf ("Favorite '%T' not found in the given folder.", name.ToPrintf ());
    return APIERR_BADNAME;
}

#endif

DeleteFavoritesWithManagerCommand::DeleteFavoritesWithManagerCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteFavoritesWithManagerCommand::GetName () const
{
    return "DeleteFavoritesWithManager";
}

GS::Optional<GS::UniString> DeleteFavoritesWithManagerCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favorites": {
                "type": "array",
                "description": "The Favorites to delete.",
                "items": {
                    "$ref": "#/FavoriteNameAndFolder"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "favorites"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteFavoritesWithManagerCommand::GetRawResponseSchema () const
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

GS::ObjectState DeleteFavoritesWithManagerCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::Array<GS::ObjectState> favorites;
    parameters.Get ("favorites", favorites);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    // One undoable command for the whole call, as DeleteFavorites does.
    ACAPI_CallUndoableCommand ("DeleteFavoritesWithManager", [&]() -> GSErrCode {
        const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
        for (const GS::ObjectState& item : favorites) {
            GS::UniString name;
            if (!item.Get ("name", name) || name.IsEmpty ()) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "The name of the Favorite is missing."));
                continue;
            }

            GS::Array<GS::UniString> folderPath;
            const bool hasFolderPath = item.Get ("folderPath", folderPath);

            std::optional<ACAPI::Favorite::Favorite> favorite;
            GS::UniString errorMessage;
            const GSErrCode err = FindFavoriteToDelete (manager, name, hasFolderPath ? &folderPath : nullptr, favorite, errorMessage);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, errorMessage));
                continue;
            }

            const auto deleteResult = manager.DeleteFavorite (*favorite);
            if (deleteResult.IsErr ()) {
                executionResults (CreateFailedExecutionResult (deleteResult.UnwrapErr ().kind, GS::UniString::Printf ("Failed to delete the Favorite '%T'.", name.ToPrintf ())));
                continue;
            }

            executionResults (CreateSuccessfulExecutionResult ());
        }

        return NoError;
    });

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 29 or newer.");
#endif
}

CreateFavoriteFolderCommand::CreateFavoriteFolderCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateFavoriteFolderCommand::GetName () const
{
    return "CreateFavoriteFolder";
}

GS::Optional<GS::UniString> CreateFavoriteFolderCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "parentPath": {
                "type": "array",
                "description": "The path of the folder to create the new folder in, in the format GetFavoriteFolders returns: the folder names from the root down. Empty for the root folder.",
                "items": {
                    "type": "string"
                }
            },
            "name": {
                "type": "string",
                "description": "The name of the new folder. A name a folder in the parent folder already has is refused with an error, as RenameFavoriteFolder does.",
                "minLength": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "parentPath",
            "name"
        ]
    })";
}

GS::Optional<GS::UniString> CreateFavoriteFolderCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "folder": {
                "$ref": "#/FavoriteFolderDetails"
            }
        },
        "additionalProperties": false,
        "required": [
            "folder"
        ]
    })";
}

GS::ObjectState CreateFavoriteFolderCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::Array<GS::UniString> parentPath;
    GS::UniString name;
    parameters.Get ("parentPath", parentPath);
    parameters.Get ("name", name);
    if (name.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "The name of the new folder must not be empty.");
    }

    GS::ObjectState response;
    GS::UniString errorMessage = "Failed to create the Favorite folder.";
    // The Favorite folder functions need a NotUndoable command scope.
    const GSErrCode err = ACAPI_CallCommand ("CreateFavoriteFolder", [&]() -> GSErrCode {
        const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
        std::optional<ACAPI::Favorite::FavoriteFolder> parentFolder;
        const GSErrCode findErr = FindFavoriteFolderOfPath (manager, parentPath, parentFolder, errorMessage);
        if (findErr != NoError) {
            return findErr;
        }

        const GSErrCode nameErr = CheckFavoriteFolderNameIsFree (*parentFolder, name, errorMessage);
        if (nameErr != NoError) {
            return nameErr;
        }

        const auto newFolder = manager.CreateFolder (*parentFolder, name);
        if (newFolder.IsErr ()) {
            errorMessage = "Failed to create the Favorite folder.";
            return newFolder.UnwrapErr ().kind;
        }

        return AddFavoriteFolderToResponse (newFolder.Unwrap (), parentPath, response, errorMessage);
    });

    if (err != NoError) {
        return CreateErrorResponse (err, errorMessage);
    }
    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 29 or newer.");
#endif
}

RenameFavoriteFolderCommand::RenameFavoriteFolderCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String RenameFavoriteFolderCommand::GetName () const
{
    return "RenameFavoriteFolder";
}

GS::Optional<GS::UniString> RenameFavoriteFolderCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "path": {
                "type": "array",
                "description": "The path of the folder to rename, in the format GetFavoriteFolders returns: the folder names from the root down. The root folder cannot be renamed.",
                "items": {
                    "type": "string"
                },
                "minItems": 1
            },
            "newName": {
                "type": "string",
                "description": "The new name of the folder.",
                "minLength": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "path",
            "newName"
        ]
    })";
}

GS::Optional<GS::UniString> RenameFavoriteFolderCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "folder": {
                "$ref": "#/FavoriteFolderDetails"
            }
        },
        "additionalProperties": false,
        "required": [
            "folder"
        ]
    })";
}

GS::ObjectState RenameFavoriteFolderCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::Array<GS::UniString> path;
    GS::UniString newName;
    parameters.Get ("path", path);
    parameters.Get ("newName", newName);
    if (path.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "The root folder of the Favorites cannot be renamed.");
    }
    if (newName.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "The new name of the folder must not be empty.");
    }

    GS::Array<GS::UniString> parentPath;
    for (UIndex i = 0; i < path.GetSize () - 1; ++i) {
        parentPath.Push (path[i]);
    }

    GS::ObjectState response;
    GS::UniString errorMessage = "Failed to rename the Favorite folder.";
    // The Favorite folder functions need a NotUndoable command scope.
    const GSErrCode err = ACAPI_CallCommand ("RenameFavoriteFolder", [&]() -> GSErrCode {
        const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
        std::optional<ACAPI::Favorite::FavoriteFolder> parentFolder;
        const GSErrCode findParentErr = FindFavoriteFolderOfPath (manager, parentPath, parentFolder, errorMessage);
        if (findParentErr != NoError) {
            return findParentErr;
        }

        std::optional<ACAPI::Favorite::FavoriteFolder> folder;
        const GSErrCode findErr = FindFavoriteFolderOfPath (manager, path, folder, errorMessage);
        if (findErr != NoError) {
            return findErr;
        }

        // The folder is looked up by its new path after the rename, so a
        // sibling with the new name would be found instead of it.
        if (newName != path.GetLast ()) {
            const GSErrCode nameErr = CheckFavoriteFolderNameIsFree (*parentFolder, newName, errorMessage);
            if (nameErr != NoError) {
                return nameErr;
            }
        }

        const auto renameResult = manager.RenameFolder (*folder, newName);
        if (renameResult.IsErr ()) {
            errorMessage = "Failed to rename the Favorite folder.";
            return renameResult.UnwrapErr ().kind;
        }

        // Look the folder up again by its new path rather than reading the old
        // handle, so the response shows the folder as Archicad now holds it.
        GS::Array<GS::UniString> newPath = parentPath;
        newPath.Push (newName);
        std::optional<ACAPI::Favorite::FavoriteFolder> renamedFolder;
        const GSErrCode findRenamedErr = FindFavoriteFolderOfPath (manager, newPath, renamedFolder, errorMessage);
        if (findRenamedErr != NoError) {
            return findRenamedErr;
        }

        return AddFavoriteFolderToResponse (*renamedFolder, parentPath, response, errorMessage);
    });

    if (err != NoError) {
        return CreateErrorResponse (err, errorMessage);
    }
    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 29 or newer.");
#endif
}

DeleteFavoriteFolderCommand::DeleteFavoriteFolderCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteFavoriteFolderCommand::GetName () const
{
    return "DeleteFavoriteFolder";
}

GS::Optional<GS::UniString> DeleteFavoriteFolderCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "path": {
                "type": "array",
                "description": "The path of the folder to delete, in the format GetFavoriteFolders returns: the folder names from the root down. The root folder cannot be deleted.",
                "items": {
                    "type": "string"
                },
                "minItems": 1
            },
            "recursive": {
                "type": "boolean",
                "description": "Archicad deletes a folder together with everything in it: its Favorites and its subfolders with their Favorites. A folder that is not empty is deleted only if this is true. Default: false."
            }
        },
        "additionalProperties": false,
        "required": [
            "path"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteFavoriteFolderCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "deletedFolder": {
                "$ref": "#/FavoriteFolderDetails"
            }
        },
        "additionalProperties": false,
        "required": [
            "deletedFolder"
        ]
    })";
}

GS::ObjectState DeleteFavoriteFolderCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::Array<GS::UniString> path;
    bool recursive = false;
    parameters.Get ("path", path);
    parameters.Get ("recursive", recursive);
    if (path.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "The root folder of the Favorites cannot be deleted.");
    }

    GS::ObjectState response;
    GS::UniString errorMessage = "Failed to delete the Favorite folder.";
    // The Favorite folder functions need a NotUndoable command scope.
    const GSErrCode err = ACAPI_CallCommand ("DeleteFavoriteFolder", [&]() -> GSErrCode {
        const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
        std::optional<ACAPI::Favorite::FavoriteFolder> folder;
        const GSErrCode findErr = FindFavoriteFolderOfPath (manager, path, folder, errorMessage);
        if (findErr != NoError) {
            return findErr;
        }

        // Archicad deletes the content of the folder with it, so a folder that
        // is not empty is only deleted when the caller asked for it explicitly.
        if (!recursive && (!folder->GetFavorites ().empty () || !folder->GetSubFolders ().empty ())) {
            errorMessage = "The Favorite folder is not empty. Deleting it would also delete its Favorites and subfolders; set recursive to true to delete them.";
            return APIERR_BADPARS;
        }

        // Read the folder before deleting it, so the response shows what was deleted.
        GS::ObjectState deletedFolderOs;
        const GSErrCode readErr = AddFavoriteFolderToObjectState (*folder, path.GetLast (), path, deletedFolderOs, errorMessage);
        if (readErr != NoError) {
            return readErr;
        }

        const auto deleteResult = manager.DeleteFavoriteFolder (*folder);
        if (deleteResult.IsErr ()) {
            errorMessage = "Failed to delete the Favorite folder.";
            return deleteResult.UnwrapErr ().kind;
        }

        response.Add ("deletedFolder", deletedFolderOs);
        return NoError;
    });

    if (err != NoError) {
        return CreateErrorResponse (err, errorMessage);
    }
    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 29 or newer.");
#endif
}

// ============================================================================
// ReadFavoritesFile — wraps ACAPI_Favorite_Read, which reads the Favorites of a
// .prefs file or folder without importing them, so a caller can compare them
// with the project's Favorites before ImportFavorites overwrites anything.
// ============================================================================

ReadFavoritesFileCommand::ReadFavoritesFileCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ReadFavoritesFileCommand::GetName () const
{
    return "ReadFavoritesFile";
}

GS::Optional<GS::UniString> ReadFavoritesFileCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "path": {
                "type": "string",
                "description": "Absolute path on the AC host to a Favorites file (.prefs) or folder."
            }
        },
        "additionalProperties": false,
        "required": ["path"]
    })";
}

GS::Optional<GS::UniString> ReadFavoritesFileCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favorites": {
                "type": "array",
                "items": {
                    "$ref": "#/FavoriteFileEntry"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "favorites"
        ]
    })";
}

GS::ObjectState ReadFavoritesFileCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString path;
    parameters.Get ("path", path);
    if (path.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "path is required");
    }

    // Nothing is imported: ACAPI_Favorite_Read only fills this array, the project's
    // Favorites stay as they are.
    GS::Array<API_Favorite> favorites;
    const GSErrCode err = ACAPI_Favorite_Read (LocationFromPath (path), &favorites);

    GS::ObjectState response;
    const auto& favoritesList = response.AddList<GS::ObjectState> ("favorites");
    for (API_Favorite& favorite : favorites) {
        if (err == NoError) {
            GS::ObjectState favoriteOS;
            favoriteOS.Add ("name", favorite.name);
            favoriteOS.Add ("elementType", GetElementTypeNonLocalizedName (GetElemTypeId (favorite.element.header)));
            const auto& folder = favoriteOS.AddList<GS::UniString> ("folder");
            if (favorite.folder.HasValue ()) {
                for (const GS::UniString& part : *favorite.folder) {
                    folder (part);
                }
            }
            favoritesList (favoriteOS);
        }

        // Only the name, type and folder are returned; the memo handles the read
        // allocated are released here, also when it failed part way.
        if (favorite.memo.HasValue ()) {
            ACAPI_DisposeElemMemoHdls (&favorite.memo.Get ());
        }
        if (favorite.memoMarker.HasValue ()) {
            ACAPI_DisposeElemMemoHdls (&favorite.memoMarker.Get ());
        }
        if (favorite.subElements.HasValue ()) {
            for (API_SubElement& subElement : *favorite.subElements) {
                ACAPI_DisposeElemMemoHdls (&subElement.memo);
            }
        }
    }

    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to read the Favorites file or folder.");
    }

    return response;
}

// ============================================================================
// GetFavoriteSettings — reads what ACAPI_Favorite_Get returns about a Favorite
// (element type, the GDL parameters of its library part, its marker, its
// sub-elements and its folder) without applying it to the tool defaults or
// placing an element. Nothing is changed, so there is no undoable command.
// ============================================================================

// The library part index of the library part based element types; 0 for the others.
static Int32 GetLibIndOfElement (const API_Element& element)
{
    switch (GetElemTypeId (element.header)) {
        case API_ObjectID:      return element.object.libInd;
        case API_LampID:        return element.lamp.libInd;
        case API_WindowID:      return element.window.openingBase.libInd;
        case API_DoorID:        return element.door.openingBase.libInd;
        case API_SkylightID:    return element.skylight.openingBase.libInd;
        case API_ZoneID:        return element.zone.libInd;
        default:                return 0;
    }
}

GetFavoriteSettingsCommand::GetFavoriteSettingsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetFavoriteSettingsCommand::GetName () const
{
    return "GetFavoriteSettings";
}

GS::Optional<GS::UniString> GetFavoriteSettingsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favorites": {
                "$ref": "#/Favorites"
            }
        },
        "additionalProperties": false,
        "required": [
            "favorites"
        ]
    })";
}

GS::Optional<GS::UniString> GetFavoriteSettingsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favoriteSettings": {
                "type": "array",
                "description": "The settings of each given Favorite, in the order of the input, or an error for a Favorite that could not be read.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/FavoriteSettings"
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
            "favoriteSettings"
        ]
    })";
}

GS::ObjectState GetFavoriteSettingsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::UniString> favorites;
    parameters.Get ("favorites", favorites);

    GS::ObjectState response;
    const auto& favoriteSettingsAdder = response.AddList<GS::ObjectState> ("favoriteSettings");

    for (const GS::UniString& favoriteName : favorites) {
        API_Favorite favorite;
        favorite.name = favoriteName;
        favorite.memo.New ();
        favorite.elementMarker.New ();
        favorite.memoMarker.New ();
        favorite.subElements.New ();
        favorite.folder.New ();

        // ACAPI_Favorite_Get may have allocated some of the handles even when it fails.
        const GS::OnExit cleanup ([&]() {
            if (favorite.memo.HasValue ()) {
                ACAPI_DisposeElemMemoHdls (&favorite.memo.Get ());
            }
            if (favorite.memoMarker.HasValue ()) {
                ACAPI_DisposeElemMemoHdls (&favorite.memoMarker.Get ());
            }
            if (favorite.subElements.HasValue ()) {
                for (API_SubElement& subElement : *favorite.subElements) {
                    ACAPI_DisposeElemMemoHdls (&subElement.memo);
                }
            }
        });

        GSErrCode err = GetFavoriteRefusingAnalyticalSupportsAndLoads (favorite);
        if (err == APIERR_REFUSEDCMD) {
            err = GetFavoriteWithoutElementSettings (favorite, err);
        }
        if (err != NoError) {
            favoriteSettingsAdder (CreateErrorResponse (err, GS::UniString::Printf ("Failed to get favorite '%T'.", favoriteName.ToPrintf ())));
            continue;
        }
        FillFolderOfFavoriteFromManager (favorite);

        const API_ElemTypeID elemTypeId = GetElemTypeId (favorite.element.header);

        GS::ObjectState favoriteSettings;
        favoriteSettings.Add ("favorite", favoriteName);
        favoriteSettings.Add ("elementType", GetElementTypeNonLocalizedName (elemTypeId));

        if (favorite.folder.HasValue ()) {
            const auto& folderAdder = favoriteSettings.AddList<GS::UniString> ("folder");
            for (const GS::UniString& folderName : *favorite.folder) {
                folderAdder (folderName);
            }
        }

        AddLibPartAndGDLParameters (favoriteSettings,
            GetLibIndOfElement (favorite.element),
            favorite.memo.HasValue () ? favorite.memo->params : nullptr);

        // Only windows and doors have a marker; a Favorite of theirs without one has no marker
        // library part and no marker parameters, which is reported by leaving "marker" out.
        if ((elemTypeId == API_WindowID || elemTypeId == API_DoorID) &&
            favorite.elementMarker.HasValue () && favorite.memoMarker.HasValue ())
        {
            const Int32 markerLibInd = favorite.elementMarker->object.libInd;
            API_AddParType** markerParams = favorite.memoMarker->params;
            if (markerLibInd > 0 || markerParams != nullptr) {
                GS::ObjectState marker;
                AddLibPartAndGDLParameters (marker, markerLibInd, markerParams);
                favoriteSettings.Add ("marker", marker);
            }
        }

        // The text settings of a Dimension, Label or Text Favorite (#4461), with the keys
        // GetDetailsOfElements reads them with from a placed element. A Dimension Favorite's
        // defNote holds default values, not its text height, pen and font (tested in Archicad 28),
        // so only its line pen, marker and text placement are returned.
        if (elemTypeId == API_DimensionID) {
            GS::ObjectState dimensionSettings;
            AddDimensionLineSettings (dimensionSettings, favorite.element);
            favoriteSettings.Add ("dimensionSettings", dimensionSettings);
        } else if (elemTypeId == API_LabelID) {
            const API_LabelType& label = favorite.element.label;
            GS::ObjectState labelSettings;
            labelSettings.Add ("labelClass", label.labelClass == APILblClass_Symbol ? "Symbol" : "Text");
            labelSettings.Add ("hasLeaderLine", label.hasLeaderLine);
            GS::ObjectState leaderLine;
            TextLabelDetails::AddLabelLeaderLineDetails (leaderLine, label);
            labelSettings.Add ("leaderLine", leaderLine);
            TextLabelDetails::AddLabelTextWay (labelSettings, label);
            if (label.labelClass == APILblClass_Text) {
                GS::ObjectState style;
                TextLabelDetails::AddTextLabelStyleDetails (style, label, false);
                labelSettings.Add ("style", style);
            } else {
                GS::ObjectState symbolStyle;
                TextLabelDetails::AddLabelSymbolStyleDetails (symbolStyle, label);
                labelSettings.Add ("symbolStyle", symbolStyle);
            }
            favoriteSettings.Add ("labelSettings", labelSettings);
        } else if (elemTypeId == API_TextID) {
            GS::ObjectState style;
            TextLabelDetails::AddTextStyleDetails (style, favorite.element.text, false);
            style.Add ("nonBreaking", favorite.element.text.nonBreaking);
            favoriteSettings.Add ("textSettings", GS::ObjectState ("style", style));
        }

        const auto& subElementsAdder = favoriteSettings.AddList<GS::ObjectState> ("subElements");
        if (favorite.subElements.HasValue ()) {
            for (const API_SubElement& subElement : *favorite.subElements) {
                const API_ElemTypeID subElemTypeId = GetElemTypeId (subElement.subElem.header);
                GS::ObjectState subElementSettings;
                subElementSettings.Add ("subType", GS::UniString ((subElement.subType & APISubElement_MainMarker) != 0 ? "MainMarker" : "Other"));
                subElementSettings.Add ("elementType", GetElementTypeNonLocalizedName (subElemTypeId));
                AddLibPartAndGDLParameters (subElementSettings, GetLibIndOfElement (subElement.subElem), subElement.memo.params);
                subElementsAdder (subElementSettings);
            }
        }

        favoriteSettingsAdder (favoriteSettings);
    }

    return response;
}

// ============================================================================
// CreateFavorite / ChangeFavorite / ApplyFavoriteToToolDefault / MoveFavoriteFolder
// — the ACAPI::Favorite::FavoriteManager calls of Archicad 29, which take the
// settings of a Favorite as an ACAPI::ElementDefault (from another Favorite or
// from a tool default, see WithFavoriteSource) instead of an element.
// ============================================================================

CreateFavoriteCommand::CreateFavoriteCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateFavoriteCommand::GetName () const
{
    return "CreateFavorite";
}

GS::Optional<GS::UniString> CreateFavoriteCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "name": {
                "type": "string",
                "description": "The name of the new Favorite."
            },
            "folder": {
                "type": "array",
                "items": { "type": "string" },
                "description": "The folder of the Favorites palette to create the Favorite in, as the folder names from the root down. The folder must exist. Empty or omitted = root."
            },
            "source": {
                "$ref": "#/FavoriteSettingsSource"
            },
            "conflictPolicy": {
                "$ref": "#/FavoriteCreationConflictPolicy"
            }
        },
        "additionalProperties": false,
        "required": [
            "name",
            "source"
        ]
    })";
}

GS::Optional<GS::UniString> CreateFavoriteCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "name": {
                "type": "string",
                "description": "The name of the Favorite: the given name, or the new name with RenameNew."
            },
            "folder": {
                "type": "array",
                "items": { "type": "string" },
                "description": "The folder of the Favorite, as the folder names from the root down. Empty for the root. Missing when Archicad cannot read it."
            },
            "outcome": {
                "$ref": "#/FavoriteCreationOutcome"
            }
        },
        "additionalProperties": false,
        "required": [
            "name",
            "outcome"
        ]
    })";
}

GS::ObjectState CreateFavoriteCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::UniString name;
    parameters.Get ("name", name);
    if (name.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "name is required.");
    }

    GS::Array<GS::UniString> folderPath;
    parameters.Get ("folder", folderPath);

    const GS::ObjectState* source = parameters.Get ("source");
    if (source == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "source is required.");
    }

    GS::UniString policyStr = "Error";
    parameters.Get ("conflictPolicy", policyStr);
    if (policyStr != "Error" && policyStr != "Skip" && policyStr != "OverwriteExisting" && policyStr != "RenameNew") {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("Invalid conflictPolicy '%T'.", policyStr.ToPrintf ()));
    }

    GS::UniString usedName = name;
    GS::UniString outcome = "Created";
    std::optional<ACAPI::Favorite::Favorite> resultFavorite;
    GS::UniString errorMessage;

    const GSErrCode err = ACAPI_CallUndoableCommand ("CreateFavorite", [&] () -> GSErrCode {
        const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();

        const auto existing = manager.GetFavoriteByName (name);
        if (existing.IsOk ()) {
            if (policyStr == "Error") {
                errorMessage = GS::UniString::Printf ("A Favorite named '%T' already exists.", name.ToPrintf ());
                return APIERR_NAMEALREADYUSED;
            }
            if (policyStr == "Skip") {
                outcome = "Skipped";
                resultFavorite.emplace (existing.Unwrap ());
                return NoError;
            }
            if (policyStr == "OverwriteExisting") {
                outcome = "Overwritten";
                return WithFavoriteSource (manager, *source, errorMessage, [&] (const ACAPI::ElementDefault& elementDefault) -> GSErrCode {
                    return ReplaceSettingsOfFavorite (manager, existing.Unwrap (), elementDefault, resultFavorite, errorMessage);
                });
            }

            // RenameNew: the first of "name (2)", "name (3)", ... that is not taken.
            bool foundFreeName = false;
            for (UInt32 suffix = 2; suffix < 10000 && !foundFreeName; ++suffix) {
                usedName = GS::UniString::Printf ("%T (%u)", name.ToPrintf (), suffix);
                foundFreeName = manager.GetFavoriteByName (usedName).IsErr ();
            }
            if (!foundFreeName) {
                errorMessage = GS::UniString::Printf ("Found no free name for the Favorite '%T'.", name.ToPrintf ());
                return APIERR_NAMEALREADYUSED;
            }
        }

        std::optional<ACAPI::Favorite::FavoriteFolder> folder;
        const GSErrCode findErr = FindFavoriteFolderOfPath (manager, folderPath, folder, errorMessage);
        if (findErr != NoError) {
            return findErr;
        }

        return WithFavoriteSource (manager, *source, errorMessage, [&] (const ACAPI::ElementDefault& elementDefault) -> GSErrCode {
            const auto created = manager.CreateFavorite (usedName, *folder, elementDefault);
            if (created.IsErr ()) {
                errorMessage = GS::UniString::Printf ("Failed to create the Favorite: %s", created.UnwrapErr ().text.c_str ());
                return created.UnwrapErr ().kind;
            }
            resultFavorite.emplace (created.Unwrap ());
            return NoError;
        });
    });

    if (err != NoError) {
        return CreateErrorResponse (err, errorMessage.IsEmpty () ? GS::UniString ("Failed to create the Favorite.") : errorMessage);
    }

    GS::ObjectState response;
    response.Add ("name", usedName);
    response.Add ("outcome", outcome);
    if (resultFavorite.has_value ()) {
        const auto parentFolder = resultFavorite->GetParentFolder ();
        GS::Array<GS::UniString> resultFolderPath;
        GS::UniString pathErrorMessage;
        if (parentFolder.IsOk () && GetPathOfFavoriteFolder (parentFolder.Unwrap (), resultFolderPath, pathErrorMessage) == NoError) {
            const auto& folderAdder = response.AddList<GS::UniString> ("folder");
            for (const GS::UniString& folderName : resultFolderPath) {
                folderAdder (folderName);
            }
        }
    }
    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 29 or newer.");
#endif
}

ChangeFavoriteCommand::ChangeFavoriteCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ChangeFavoriteCommand::GetName () const
{
    return "ChangeFavorite";
}

GS::Optional<GS::UniString> ChangeFavoriteCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favoriteName": {
                "type": "string",
                "description": "The name of the Favorite to change."
            },
            "source": {
                "$ref": "#/FavoriteSettingsSource",
                "description": "Where the new settings of the Favorite come from: exactly one of favoriteName and toolDefault."
            }
        },
        "additionalProperties": false,
        "required": [
            "favoriteName",
            "source"
        ]
    })";
}

GS::Optional<GS::UniString> ChangeFavoriteCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState ChangeFavoriteCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::UniString favoriteName;
    parameters.Get ("favoriteName", favoriteName);

    const GS::ObjectState* source = parameters.Get ("source");
    if (source == nullptr) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "source is required.");
    }

    GS::UniString errorMessage;
    const GSErrCode err = ACAPI_CallUndoableCommand ("ChangeFavorite", [&] () -> GSErrCode {
        const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
        const auto favorite = manager.GetFavoriteByName (favoriteName);
        if (favorite.IsErr ()) {
            errorMessage = GS::UniString::Printf ("The Favorite '%T' was not found.", favoriteName.ToPrintf ());
            return favorite.UnwrapErr ().kind;
        }

        return WithFavoriteSource (manager, *source, errorMessage, [&] (const ACAPI::ElementDefault& elementDefault) -> GSErrCode {
            std::optional<ACAPI::Favorite::Favorite> changed;
            return ReplaceSettingsOfFavorite (manager, favorite.Unwrap (), elementDefault, changed, errorMessage);
        });
    });

    if (err != NoError) {
        return CreateFailedExecutionResult (err, errorMessage.IsEmpty () ? GS::UniString ("Failed to change the Favorite.") : errorMessage);
    }
    return CreateSuccessfulExecutionResult ();
#else
    UNUSED_PARAMETER (parameters);
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "This command requires Archicad 29 or newer.");
#endif
}

ApplyFavoriteToToolDefaultCommand::ApplyFavoriteToToolDefaultCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ApplyFavoriteToToolDefaultCommand::GetName () const
{
    return "ApplyFavoriteToToolDefault";
}

GS::Optional<GS::UniString> ApplyFavoriteToToolDefaultCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favoriteName": {
                "type": "string",
                "description": "The name of the Favorite whose settings become the settings of its tool."
            }
        },
        "additionalProperties": false,
        "required": [
            "favoriteName"
        ]
    })";
}

GS::Optional<GS::UniString> ApplyFavoriteToToolDefaultCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementType": {
                "$ref": "#/ElementType",
                "description": "The element type of the tool whose settings changed."
            }
        },
        "additionalProperties": false,
        "required": [
            "elementType"
        ]
    })";
}

GS::ObjectState ApplyFavoriteToToolDefaultCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::UniString favoriteName;
    parameters.Get ("favoriteName", favoriteName);

    const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
    const auto favorite = manager.GetFavoriteByName (favoriteName);
    if (favorite.IsErr ()) {
        return CreateErrorResponse (favorite.UnwrapErr ().kind, GS::UniString::Printf ("The Favorite '%T' was not found.", favoriteName.ToPrintf ()));
    }

    const auto elementDefault = favorite.Unwrap ().GetElementDefault ();
    if (elementDefault.IsErr ()) {
        return CreateErrorResponse (elementDefault.UnwrapErr ().kind, GS::UniString::Printf ("Failed to get the settings of the Favorite: %s", elementDefault.UnwrapErr ().text.c_str ()));
    }

    const auto setResult = elementDefault.Unwrap ().SetAsArchicadDefault ();
    if (setResult.IsErr ()) {
        return CreateErrorResponse (setResult.UnwrapErr ().kind, GS::UniString::Printf ("Failed to make the Favorite's settings the tool's settings: %s", setResult.UnwrapErr ().text.c_str ()));
    }

    return GS::ObjectState ("elementType", GetElementTypeNonLocalizedName (elementDefault.Unwrap ().GetElemType ().typeID));
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 29 or newer.");
#endif
}

MoveFavoriteFolderCommand::MoveFavoriteFolderCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String MoveFavoriteFolderCommand::GetName () const
{
    return "MoveFavoriteFolder";
}

GS::Optional<GS::UniString> MoveFavoriteFolderCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "folder": {
                "type": "array",
                "items": { "type": "string" },
                "description": "The folder of the Favorites palette to move, as the folder names from the root down. The root folder cannot be moved."
            },
            "targetFolder": {
                "type": "array",
                "items": { "type": "string" },
                "description": "The folder to move it into, as the folder names from the root down. Empty = root. It cannot be the moved folder or one of its subfolders."
            }
        },
        "additionalProperties": false,
        "required": [
            "folder",
            "targetFolder"
        ]
    })";
}

GS::Optional<GS::UniString> MoveFavoriteFolderCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "folder": {
                "type": "array",
                "items": { "type": "string" },
                "description": "The new path of the moved folder, as the folder names from the root down."
            }
        },
        "additionalProperties": false,
        "required": [
            "folder"
        ]
    })";
}

GS::ObjectState MoveFavoriteFolderCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::Array<GS::UniString> folderPath;
    GS::Array<GS::UniString> targetPath;
    parameters.Get ("folder", folderPath);
    parameters.Get ("targetFolder", targetPath);

    if (folderPath.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "The root folder cannot be moved.");
    }

    bool targetIsInFolder = targetPath.GetSize () >= folderPath.GetSize ();
    for (UIndex ii = 0; targetIsInFolder && ii < folderPath.GetSize (); ++ii) {
        targetIsInFolder = targetPath[ii] == folderPath[ii];
    }
    if (targetIsInFolder) {
        return CreateErrorResponse (APIERR_BADPARS, "A folder cannot be moved into itself or into one of its subfolders.");
    }

    std::optional<ACAPI::Favorite::FavoriteFolder> folder;
    GS::UniString errorMessage;
    const GSErrCode err = ACAPI_CallUndoableCommand ("MoveFavoriteFolder", [&] () -> GSErrCode {
        const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();

        GSErrCode findErr = FindFavoriteFolderOfPath (manager, folderPath, folder, errorMessage);
        if (findErr != NoError) {
            return findErr;
        }

        std::optional<ACAPI::Favorite::FavoriteFolder> targetFolder;
        findErr = FindFavoriteFolderOfPath (manager, targetPath, targetFolder, errorMessage);
        if (findErr != NoError) {
            return findErr;
        }

        const auto moveResult = manager.MoveFolder (*folder, *targetFolder);
        if (moveResult.IsErr ()) {
            errorMessage = GS::UniString::Printf ("Failed to move the folder: %s", moveResult.UnwrapErr ().text.c_str ());
            return moveResult.UnwrapErr ().kind;
        }
        return NoError;
    });

    if (err != NoError) {
        return CreateErrorResponse (err, errorMessage.IsEmpty () ? GS::UniString ("Failed to move the folder.") : errorMessage);
    }

    // Read after the undoable command, so that a failure here cannot undo the move.
    GS::Array<GS::UniString> newPath;
    const GSErrCode pathErr = GetPathOfFavoriteFolder (*folder, newPath, errorMessage);
    if (pathErr != NoError) {
        return CreateErrorResponse (pathErr, GS::UniString ("The folder was moved, but its new path could not be read: ") + errorMessage);
    }

    GS::ObjectState response;
    const auto& folderAdder = response.AddList<GS::UniString> ("folder");
    for (const GS::UniString& folderName : newPath) {
        folderAdder (folderName);
    }
    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 29 or newer.");
#endif
}

// ============================================================================
// GetFavoriteContents / DeleteFavoritesWithManager — the Favorites and their
// folders through ACAPI::Favorite::FavoriteManager (Archicad 29 and newer).
// ============================================================================

MoveFavoritesCommand::MoveFavoritesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String MoveFavoritesCommand::GetName () const
{
    return "MoveFavorites";
}

GS::Optional<GS::UniString> MoveFavoritesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favorites": {
                "$ref": "#/Favorites"
            },
            "targetPath": {
                "type": "array",
                "description": "The path of the folder to move the Favorites into, in the format GetFavoriteFolders returns: the folder names from the root down. Empty for the root folder.",
                "items": {
                    "type": "string"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "favorites",
            "targetPath"
        ]
    })";
}

GS::Optional<GS::UniString> MoveFavoritesCommand::GetRawResponseSchema () const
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

GS::ObjectState MoveFavoritesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::Array<GS::UniString> favorites;
    GS::Array<GS::UniString> targetPath;
    parameters.Get ("favorites", favorites);
    parameters.Get ("targetPath", targetPath);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    GS::UniString errorMessage = "Failed to move the Favorites.";
    const GSErrCode err = ACAPI_CallUndoableCommand ("MoveFavorites", [&]() -> GSErrCode {
        const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
        std::optional<ACAPI::Favorite::FavoriteFolder> targetFolder;
        const GSErrCode findErr = FindFavoriteFolderOfPath (manager, targetPath, targetFolder, errorMessage);
        if (findErr != NoError) {
            return findErr;
        }

        // A Favorite that cannot be found or moved does not stop the others.
        for (const GS::UniString& favoriteName : favorites) {
            const auto favorite = manager.GetFavoriteByName (favoriteName);
            if (favorite.IsErr ()) {
                executionResults (CreateFailedExecutionResult (favorite.UnwrapErr ().kind, GS::UniString::Printf ("Favorite '%T' not found.", favoriteName.ToPrintf ())));
                continue;
            }

            const auto moveResult = manager.MoveFavorite (favorite.Unwrap (), *targetFolder);
            if (moveResult.IsErr ()) {
                executionResults (CreateFailedExecutionResult (moveResult.UnwrapErr ().kind, GS::UniString::Printf ("Failed to move Favorite '%T'.", favoriteName.ToPrintf ())));
                continue;
            }

            executionResults (CreateSuccessfulExecutionResult ());
        }

        return NoError;
    });

    if (err != NoError) {
        return CreateErrorResponse (err, errorMessage);
    }
    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 29 or newer.");
#endif
}

// ============================================================================
// GetFavoriteDefaults — the element default stored in each Favorite, read through
// the Archicad 29 Favorite manager: Favorite::GetOldElementDefault, GetMemo,
// GetElementMarker, GetMemoMarker and GetSubElements. Besides what GetFavoriteSettings
// returns it gives the layer and the element ID the Favorite places, the marker of
// every element type that has one and every kind of each sub-element. Nothing is
// changed, so there is no undoable command. The memos belong to the caller and are
// disposed here, as the DevKit's Favorite_Test example does.
// ============================================================================

#ifdef ServerMainVers_2900
static const struct {
    API_SubElementType flag;
    const char*        name;
} subElementTypeNames[] = {
    { APISubElement_MainMarker,                "MainMarker" },
    { APISubElement_SHMarker,                  "SHMarker" },
    { APISubElement_CommonMarker,              "CommonMarker" },
    { APISubElement_CWFrameClass,              "CWFrameClass" },
    { APISubElement_CWPanelClass,              "CWPanelClass" },
    { APISubElement_CWJunction,                "CWJunction" },
    { APISubElement_CWAccessory,               "CWAccessory" },
    { APISubElement_StairRiser,                "StairRiser" },
    { APISubElement_StairTread,                "StairTread" },
    { APISubElement_StairStructure,            "StairStructure" },
    { APISubElement_StairFPDMarker,            "StairFPDMarker" },
    { APISubElement_StairRCPDMarker,           "StairRCPDMarker" },
    { APISubElement_RailingNode,               "RailingNode" },
    { APISubElement_RailingSegment,            "RailingSegment" },
    { APISubElement_RailingPost,               "RailingPost" },
    { APISubElement_RailingInnerPost,          "RailingInnerPost" },
    { APISubElement_RailingRail,               "RailingRail" },
    { APISubElement_RailingHandrail,           "RailingHandrail" },
    { APISubElement_RailingToprail,            "RailingToprail" },
    { APISubElement_RailingPanel,              "RailingPanel" },
    { APISubElement_RailingBaluster,           "RailingBaluster" },
    { APISubElement_RailingPattern,            "RailingPattern" },
    { APISubElement_RailingBalusterSet,        "RailingBalusterSet" },
    { APISubElement_RailingRailEnd,            "RailingRailEnd" },
    { APISubElement_RailingHandrailEnd,        "RailingHandrailEnd" },
    { APISubElement_RailingToprailEnd,         "RailingToprailEnd" },
    { APISubElement_RailingRailConnection,     "RailingRailConnection" },
    { APISubElement_RailingHandrailConnection, "RailingHandrailConnection" },
    { APISubElement_RailingToprailConnection,  "RailingToprailConnection" },
    { APISubElement_RailingFinish,             "RailingFinish" },
    { APISubElement_CWTag,                     "CWTag" },
    { APISubElement_NoElem,                    "NoElem" },
    { APISubElement_NoParams,                  "NoParams" }
};

// The element type, library part and GDL parameters of a marker or a sub-element.
static GS::ObjectState GetFavoriteDefaultPart (const API_Element& element, Int32 libInd, API_AddParType** params)
{
    GS::ObjectState part;
    part.Add ("elementType", GetElementTypeNonLocalizedName (GetElemTypeId (element.header)));
    AddLibPartAndGDLParameters (part, libInd, params);
    return part;
}

static GS::ObjectState GetFavoriteDefaultObjectState (const ACAPI::Favorite::Favorite& favorite, const GS::UniString& favoriteName)
{
    const auto elementResult = favorite.GetOldElementDefault ();
    if (elementResult.IsErr ()) {
        return CreateErrorResponse (elementResult.UnwrapErr ().kind, GS::UniString::Printf ("Failed to get the element default of the Favorite '%T'.", favoriteName.ToPrintf ()));
    }
    const API_Element& element = elementResult.Unwrap ();
    const API_ElemTypeID elemTypeId = GetElemTypeId (element.header);

    const auto memoResult = favorite.GetMemo ();
    if (memoResult.IsErr ()) {
        return CreateErrorResponse (memoResult.UnwrapErr ().kind, GS::UniString::Printf ("Failed to get the memo of the Favorite '%T'.", favoriteName.ToPrintf ()));
    }
    API_ElementMemo memo = memoResult.Unwrap ();
    const GS::OnExit disposeMemo ([&] () {
        ACAPI_DisposeElemMemoHdls (&memo);
    });

    GS::ObjectState favoriteDefault;
    favoriteDefault.Add ("favorite", favoriteName);
    favoriteDefault.Add ("elementType", GetElementTypeNonLocalizedName (elemTypeId));
    favoriteDefault.Add ("layerIndex", GetAttributeIndex (element.header.layer));
    if (memo.elemInfoString != nullptr && !memo.elemInfoString->IsEmpty ()) {
        favoriteDefault.Add ("elementId", *memo.elemInfoString);
    }

    const auto parentFolder = favorite.GetParentFolder ();
    GS::Array<GS::UniString> folderPath;
    GS::UniString pathErrorMessage;
    if (parentFolder.IsOk () && GetPathOfFavoriteFolder (parentFolder.Unwrap (), folderPath, pathErrorMessage) == NoError) {
        const auto& folderAdder = favoriteDefault.AddList<GS::UniString> ("folder");
        for (const GS::UniString& folderName : folderPath) {
            folderAdder (folderName);
        }
    }

    AddLibPartAndGDLParameters (favoriteDefault, GetLibIndOfElement (element), memo.params);

    // GetElementMarker and GetMemoMarker give an error for the element types without a
    // marker. Such a Favorite, like one whose marker has no library part and no
    // parameters, has no "marker" field.
    const auto markerResult = favorite.GetElementMarker ();
    const auto markerMemoResult = favorite.GetMemoMarker ();
    if (markerMemoResult.IsOk ()) {
        API_ElementMemo markerMemo = markerMemoResult.Unwrap ();
        if (markerResult.IsOk ()) {
            const API_Element& marker = markerResult.Unwrap ();
            // The marker of a Window or Door is an object, read as GetFavoriteSettings reads it.
            const Int32 markerLibInd = (elemTypeId == API_WindowID || elemTypeId == API_DoorID) ? marker.object.libInd : GetLibIndOfElement (marker);
            if (markerLibInd > 0 || markerMemo.params != nullptr) {
                favoriteDefault.Add ("marker", GetFavoriteDefaultPart (marker, markerLibInd, markerMemo.params));
            }
        }
        ACAPI_DisposeElemMemoHdls (&markerMemo);
    }

    const auto& subElementsAdder = favoriteDefault.AddList<GS::ObjectState> ("subElements");
    const auto subElementsResult = favorite.GetSubElements ();
    if (subElementsResult.IsOk ()) {
        std::vector<API_SubElement> subElements = subElementsResult.Unwrap ();
        for (API_SubElement& subElement : subElements) {
            GS::ObjectState subElementDefault = GetFavoriteDefaultPart (subElement.subElem, GetLibIndOfElement (subElement.subElem), subElement.memo.params);
            const auto& subTypesAdder = subElementDefault.AddList<GS::UniString> ("subTypes");
            for (const auto& subElementTypeName : subElementTypeNames) {
                if ((subElement.subType & subElementTypeName.flag) != 0) {
                    subTypesAdder (GS::UniString (subElementTypeName.name));
                }
            }
            subElementsAdder (subElementDefault);
            ACAPI_DisposeElemMemoHdls (&subElement.memo);
        }
    }

    return favoriteDefault;
}
#endif

GetFavoriteDefaultsCommand::GetFavoriteDefaultsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetFavoriteDefaultsCommand::GetName () const
{
    return "GetFavoriteDefaults";
}

GS::Optional<GS::UniString> GetFavoriteDefaultsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favorites": {
                "$ref": "#/Favorites"
            }
        },
        "additionalProperties": false,
        "required": [
            "favorites"
        ]
    })";
}

GS::Optional<GS::UniString> GetFavoriteDefaultsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "favoriteDefaults": {
                "type": "array",
                "description": "The element default of each given Favorite, in the order of the input, or an error for a Favorite that could not be read.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/FavoriteDefaults"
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
            "favoriteDefaults"
        ]
    })";
}

GS::ObjectState GetFavoriteDefaultsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2900
    GS::Array<GS::UniString> favorites;
    parameters.Get ("favorites", favorites);

    GS::ObjectState response;
    const auto& favoriteDefaultsAdder = response.AddList<GS::ObjectState> ("favoriteDefaults");

    const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
    for (const GS::UniString& favoriteName : favorites) {
        const auto favorite = manager.GetFavoriteByName (favoriteName);
        if (favorite.IsErr ()) {
            favoriteDefaultsAdder (CreateErrorResponse (favorite.UnwrapErr ().kind, GS::UniString::Printf ("The Favorite '%T' was not found.", favoriteName.ToPrintf ())));
            continue;
        }
        favoriteDefaultsAdder (GetFavoriteDefaultObjectState (favorite.Unwrap (), favoriteName));
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 29 or newer.");
#endif
}
