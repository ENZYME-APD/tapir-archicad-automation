#include "ElementCategoryCommands.hpp"
#include "MigrationHelper.hpp"
#include "NotificationCommands.hpp"

#include <map>

// The names of the element categories (Structural Function, Position, Renovation Status ...)
// and of their values are localized, so the commands identify a category by its
// API_ElemCategoryID, carried as one of the strings below (the ElementCategoryType schema),
// and a value by its guid. The names are returned for display only.
const char* CategoryTypeToString (API_ElemCategoryID categoryID)
{
    switch (categoryID) {
        case API_ElemCategory_StructuralFunction: return "StructuralFunction";
        case API_ElemCategory_Position:           return "Position";
        case API_ElemCategory_RenovationStatus:   return "RenovationStatus";
        case API_ElemCategory_RenovationFilter:   return "RenovationFilter";
        case API_ElemCategory_BRI:                return "BRI";
        default:                                  return nullptr;
    }
}

static bool CategoryTypeFromString (const GS::UniString& str, API_ElemCategoryID& categoryID)
{
    static const API_ElemCategoryID knownCategoryIDs[] = {
        API_ElemCategory_StructuralFunction,
        API_ElemCategory_Position,
        API_ElemCategory_RenovationStatus,
        API_ElemCategory_RenovationFilter,
        API_ElemCategory_BRI
    };
    for (API_ElemCategoryID knownCategoryID : knownCategoryIDs) {
        if (str == CategoryTypeToString (knownCategoryID)) {
            categoryID = knownCategoryID;
            return true;
        }
    }
    return false;
}

static const API_ElemCategory* FindCategory (const GS::Array<API_ElemCategory>& categories, API_ElemCategoryID categoryID)
{
    for (const API_ElemCategory& category : categories) {
        if (category.categoryID == categoryID) {
            return &category;
        }
    }
    return nullptr;
}

static GS::ObjectState CreateCategoryValueObjectState (const API_ElemCategory& category, const API_ElemCategoryValue& value)
{
    return GS::ObjectState (
        "type", GS::UniString (CategoryTypeToString (category.categoryID)),
        "categoryId", CreateGuidObjectState (category.guid),
        "categoryValueId", CreateGuidObjectState (value.guid),
        "name", GS::UniString (value.name));
}

// The categories given in the optional "categories" parameter, in the requested order; every
// known category when none is given.
static GSErrCode GetRequestedCategories (const GS::ObjectState& parameters, GS::Array<API_ElemCategory>& categories, GS::UniString& errorMessage)
{
    GS::Array<API_ElemCategory> allCategories;
    const GSErrCode err = TAPIR_GetElementCategories (allCategories);
    if (err != NoError) {
        errorMessage = "Failed to get the element categories.";
        return err;
    }

    GS::Array<GS::UniString> categoryTypes;
    if (parameters.Get ("categories", categoryTypes) && !categoryTypes.IsEmpty ()) {
        for (const GS::UniString& categoryType : categoryTypes) {
            API_ElemCategoryID categoryID = API_ElemCategory_Undefined;
            if (!CategoryTypeFromString (categoryType, categoryID)) {
                errorMessage = GS::UniString::Printf ("Unknown category type '%T'.", categoryType.ToPrintf ());
                return APIERR_BADPARS;
            }
            const API_ElemCategory* category = FindCategory (allCategories, categoryID);
            if (category == nullptr) {
                errorMessage = GS::UniString::Printf ("The %T category is not available in this project.", categoryType.ToPrintf ());
                return APIERR_BADPARS;
            }
            categories.Push (*category);
        }
    } else {
        for (const API_ElemCategory& category : allCategories) {
            if (CategoryTypeToString (category.categoryID) != nullptr) {
                categories.Push (category);
            }
        }
    }

    return NoError;
}

GetElementCategoriesCommand::GetElementCategoriesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetElementCategoriesCommand::GetName () const
{
    return "GetElementCategories";
}

GS::Optional<GS::UniString> GetElementCategoriesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "categories": {
                "type": "array",
                "description": "The element categories of the project, each with its possible values.",
                "items": {
                    "$ref": "#/ElementCategoryDetails"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "categories"
        ]
    })";
}

GS::ObjectState GetElementCategoriesCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<API_ElemCategory> categories;
    GSErrCode err = TAPIR_GetElementCategories (categories);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the element categories.");
    }

    GS::ObjectState response;
    const auto& categoryList = response.AddList<GS::ObjectState> ("categories");

    for (const API_ElemCategory& category : categories) {
        const char* type = CategoryTypeToString (category.categoryID);
        if (type == nullptr) {
            continue;
        }

        GS::Array<API_ElemCategoryValue> values;
        err = TAPIR_GetElementCategoryValues (category, values);
        if (err != NoError) {
            return CreateErrorResponse (err, GS::UniString::Printf ("Failed to get the values of the %s category.", type));
        }

        GS::ObjectState categoryOS (
            "categoryId", CreateGuidObjectState (category.guid),
            "type", GS::UniString (type),
            "name", GS::UniString (category.name));
        const auto& valueList = categoryOS.AddList<GS::ObjectState> ("values");
        for (const API_ElemCategoryValue& value : values) {
            valueList (GS::ObjectState (
                "categoryValueId", CreateGuidObjectState (value.guid),
                "name", GS::UniString (value.name),
                "isVisibleOnUI", value.isVisibleOnUI,
                "usableAsCriteria", value.usableAsCriteria));
        }
        categoryList (categoryOS);
    }

    return response;
}

GetCategoryValuesOfElementsCommand::GetCategoryValuesOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetCategoryValuesOfElementsCommand::GetName () const
{
    return "GetCategoryValuesOfElements";
}

GS::Optional<GS::UniString> GetCategoryValuesOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            },
            "categories": {
                "type": "array",
                "description": "The categories to read. Left out: every category the element has.",
                "items": {
                    "$ref": "#/ElementCategoryType"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> GetCategoryValuesOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "categoryValuesOfElements": {
                "type": "array",
                "description": "The category values of each element, in the order of the input. A category the element does not have is left out of its list; an element that does not exist or has none of the requested categories (an annotation, for example) is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/ElementCategoryValues"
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
            "categoryValuesOfElements"
        ]
    })";
}

GS::ObjectState GetCategoryValuesOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::Array<API_ElemCategory> categories;
    GS::UniString errorMessage;
    const GSErrCode err = GetRequestedCategories (parameters, categories, errorMessage);
    if (err != NoError) {
        return CreateErrorResponse (err, errorMessage);
    }

    GS::ObjectState response;
    const auto& categoryValuesOfElements = response.AddList<GS::ObjectState> ("categoryValuesOfElements");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            categoryValuesOfElements (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        const API_Guid elemGuid = GetGuidFromObjectState (*elementId);
        API_Elem_Head header = {};
        if (!LoadElementHeaderByGuid (elemGuid, header)) {
            categoryValuesOfElements (CreateErrorResponse (APIERR_BADID, "Element not found."));
            continue;
        }

        GS::ObjectState categoryValuesOfElement;
        const auto& categoryValues = categoryValuesOfElement.AddList<GS::ObjectState> ("categoryValues");
        UInt32 foundCategories = 0;
        for (const API_ElemCategory& category : categories) {
            // An element type without this category (an annotation, for example) fails here or
            // yields no value; the category is left out of the element's list.
            API_ElemCategoryValue value = {};
            if (TAPIR_Element_GetCategoryValue (elemGuid, category, value) != NoError || value.guid == APINULLGuid) {
                continue;
            }
            categoryValues (CreateCategoryValueObjectState (category, value));
            ++foundCategories;
        }

        if (foundCategories == 0) {
            categoryValuesOfElements (CreateErrorResponse (APIERR_GENERAL, "The element has none of the requested categories."));
            continue;
        }

        categoryValuesOfElements (categoryValuesOfElement);
    }

    return response;
}

GetCategoryValuesOfDefaultsCommand::GetCategoryValuesOfDefaultsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetCategoryValuesOfDefaultsCommand::GetName () const
{
    return "GetCategoryValuesOfDefaults";
}

GS::Optional<GS::UniString> GetCategoryValuesOfDefaultsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementTypes": {
                "type": "array",
                "description": "The element types whose tool defaults (the settings new elements get) are read.",
                "items": {
                    "$ref": "#/ElementType"
                }
            },
            "categories": {
                "type": "array",
                "description": "The categories to read. Left out: every category of the project.",
                "items": {
                    "$ref": "#/ElementCategoryType"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "elementTypes"
        ]
    })";
}

GS::Optional<GS::UniString> GetCategoryValuesOfDefaultsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "categoryValuesOfDefaults": {
                "type": "array",
                "description": "The category values of the tool defaults of each element type, in the order of the input. A category Archicad cannot read for the type is left out of its list; an invalid element type, or one with none of the requested categories, is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/DefaultCategoryValues"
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
            "categoryValuesOfDefaults"
        ]
    })";
}

GS::ObjectState GetCategoryValuesOfDefaultsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::UniString> elementTypes;
    parameters.Get ("elementTypes", elementTypes);

    GS::Array<API_ElemCategory> categories;
    GS::UniString errorMessage;
    const GSErrCode err = GetRequestedCategories (parameters, categories, errorMessage);
    if (err != NoError) {
        return CreateErrorResponse (err, errorMessage);
    }

    GS::ObjectState response;
    const auto& categoryValuesOfDefaults = response.AddList<GS::ObjectState> ("categoryValuesOfDefaults");

    for (const GS::UniString& elementTypeStr : elementTypes) {
        const API_ElemTypeID typeID = GetElementTypeFromNonLocalizedName (elementTypeStr);
        if (typeID == API_ZombieElemID) {
            categoryValuesOfDefaults (CreateErrorResponse (APIERR_BADPARS,
                GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ())));
            continue;
        }

        GS::ObjectState categoryValuesOfDefault;
        const auto& categoryValues = categoryValuesOfDefault.AddList<GS::ObjectState> ("categoryValues");
        UInt32 foundCategories = 0;
        for (const API_ElemCategory& category : categories) {
            // A type without this category (an annotation, for example) fails here; the category
            // is left out of the type's list.
            API_ElemCategoryValue value = {};
            if (TAPIR_Element_GetCategoryValueDefault (typeID, category, value) != NoError) {
                continue;
            }
            if (value.guid == APINULLGuid) {
                categoryValues (GS::ObjectState (
                    "type", GS::UniString (CategoryTypeToString (category.categoryID)),
                    "categoryId", CreateGuidObjectState (category.guid)));
            } else {
                categoryValues (CreateCategoryValueObjectState (category, value));
            }
            ++foundCategories;
        }

        if (foundCategories == 0) {
            categoryValuesOfDefaults (CreateErrorResponse (APIERR_GENERAL, GS::UniString::Printf ("The defaults of elementType '%T' have none of the requested categories.", elementTypeStr.ToPrintf ())));
            continue;
        }

        categoryValuesOfDefaults (categoryValuesOfDefault);
    }

    return response;
}

SetCategoryValuesOfDefaultsCommand::SetCategoryValuesOfDefaultsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetCategoryValuesOfDefaultsCommand::GetName () const
{
    return "SetCategoryValuesOfDefaults";
}

GS::Optional<GS::UniString> SetCategoryValuesOfDefaultsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementTypes": {
                "type": "array",
                "description": "The element types whose tool defaults (the settings new elements get) are set.",
                "items": {
                    "$ref": "#/ElementType"
                },
                "minItems": 1
            },
            "categoryValues": {
                "type": "array",
                "description": "The category values to set for every element type: one category per item.",
                "items": {
                    "$ref": "#/DefaultCategoryValueData"
                },
                "minItems": 1
            },
            "dryRun": {
                "$ref": "#/DryRun"
            }
        },
        "additionalProperties": false,
        "required": [
            "elementTypes",
            "categoryValues"
        ]
    })";
}

GS::Optional<GS::UniString> SetCategoryValuesOfDefaultsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "dryRun": {
                "$ref": "#/DryRunFlag"
            },
            "executionResults": {
                "$ref": "#/ChangeExecutionResults",
                "description": "One result per element type and category value: for each element type, in the order of the input, one result per item of categoryValues, in their order. A real run reads each value back after setting it, and a value Archicad did not keep gets a failed execution result. On a dry run an item that passes every check made before writing (the element type is valid, the category and the value exist, and the tool defaults of the type have the category) gets wouldChange: oldValue is the default's value in the category now and newValue the value a real run would set, both as GetCategoryValuesOfDefaults gives them (type, categoryId, categoryValueId and name; oldValue has only type and categoryId when the default has no value in the category). Archicad can still refuse an item that passes them."
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState SetCategoryValuesOfDefaultsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::UniString> elementTypes;
    parameters.Get ("elementTypes", elementTypes);
    GS::Array<GS::ObjectState> categoryValueItems;
    parameters.Get ("categoryValues", categoryValueItems);
    const bool dryRun = IsDryRun (parameters);

    GS::Array<API_ElemCategory> categories;
    const GSErrCode err = TAPIR_GetElementCategories (categories);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the element categories.");
    }

    // Each item of categoryValues is checked once: the category it names and the value, which is
    // accepted only when it belongs to that category. An item that fails gets the same failed
    // result for every element type.
    struct RequestedValue {
        API_ElemCategory      category = {};
        API_ElemCategoryValue value = {};
        GS::UniString         categoryType;
        GSErrCode             errCode = NoError;
        GS::UniString         errorMessage;
    };
    std::map<API_ElemCategoryID, GS::Array<API_ElemCategoryValue>> valuesOfCategories;
    GS::Array<RequestedValue> requestedValues;
    for (const GS::ObjectState& item : categoryValueItems) {
        RequestedValue requested;
        API_ElemCategoryID categoryID = API_ElemCategory_Undefined;
        const GS::ObjectState* categoryValueId = item.Get ("categoryValueId");
        if (categoryValueId == nullptr) {
            requested.errCode = APIERR_BADPARS;
            requested.errorMessage = "categoryValueId is missing";
        } else if (!item.Get ("type", requested.categoryType) || !CategoryTypeFromString (requested.categoryType, categoryID)) {
            requested.errCode = APIERR_BADPARS;
            requested.errorMessage = GS::UniString::Printf ("Unknown category type '%T'.", requested.categoryType.ToPrintf ());
        } else {
            const API_ElemCategory* category = FindCategory (categories, categoryID);
            if (category == nullptr) {
                requested.errCode = APIERR_BADPARS;
                requested.errorMessage = GS::UniString::Printf ("The %T category is not available in this project.", requested.categoryType.ToPrintf ());
            } else {
                requested.category = *category;
                if (valuesOfCategories.find (categoryID) == valuesOfCategories.end ()) {
                    GS::Array<API_ElemCategoryValue> values;
                    const GSErrCode valuesErr = TAPIR_GetElementCategoryValues (*category, values);
                    if (valuesErr != NoError) {
                        requested.errCode = valuesErr;
                        requested.errorMessage = GS::UniString::Printf ("Failed to get the values of the %T category.", requested.categoryType.ToPrintf ());
                    } else {
                        valuesOfCategories[categoryID] = values;
                    }
                }
                if (requested.errCode == NoError) {
                    const API_Guid valueGuid = GetGuidFromObjectState (*categoryValueId);
                    const API_ElemCategoryValue* value = nullptr;
                    for (const API_ElemCategoryValue& candidate : valuesOfCategories[categoryID]) {
                        if (candidate.guid == valueGuid) {
                            value = &candidate;
                            break;
                        }
                    }
                    if (value == nullptr) {
                        requested.errCode = APIERR_BADPARS;
                        requested.errorMessage = GS::UniString::Printf ("categoryValueId %T is not a value of the %T category. GetElementCategories lists the values of each category.",
                            APIGuidToString (valueGuid).ToPrintf (), requested.categoryType.ToPrintf ());
                    } else {
                        requested.value = *value;
                        requested.value.category = *category;
                    }
                }
            }
        }
        requestedValues.Push (requested);
    }

    GS::ObjectState response;
    AddDryRunField (response, dryRun);
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    // On a dry run the same checks are made, outside an undo scope, and each value that would be
    // set is reported with the default's value in the category now.
    CallUndoableCommandOrDryRun (dryRun, "SetCategoryValuesOfDefaults", [&] () -> GSErrCode {
        for (const GS::UniString& elementTypeStr : elementTypes) {
            const API_ElemTypeID typeID = GetElementTypeFromNonLocalizedName (elementTypeStr);
            for (const RequestedValue& requested : requestedValues) {
                if (typeID == API_ZombieElemID) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS,
                        GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ())));
                    continue;
                }
                if (requested.errCode != NoError) {
                    executionResults (CreateFailedExecutionResult (requested.errCode, requested.errorMessage));
                    continue;
                }

                // Reading the default's value fails on an element type without this category,
                // the same way setting it does.
                API_ElemCategoryValue oldValue = {};
                const GSErrCode getErr = TAPIR_Element_GetCategoryValueDefault (typeID, requested.category, oldValue);
                if (getErr != NoError) {
                    executionResults (CreateFailedExecutionResult (getErr, GS::UniString::Printf ("Failed to set the %T category of the defaults of elementType '%T'. Elements of this type may not have this category.",
                        requested.categoryType.ToPrintf (), elementTypeStr.ToPrintf ())));
                    continue;
                }

                if (dryRun) {
                    const GS::ObjectState oldValueObject = oldValue.guid == APINULLGuid
                        ? GS::ObjectState ("type", GS::UniString (CategoryTypeToString (requested.category.categoryID)), "categoryId", CreateGuidObjectState (requested.category.guid))
                        : CreateCategoryValueObjectState (requested.category, oldValue);
                    executionResults (CreateWouldChangeExecutionResult (GS::ObjectState (
                        "oldValue", oldValueObject,
                        "newValue", CreateCategoryValueObjectState (requested.category, requested.value))));
                    continue;
                }

                const GSErrCode setErr = TAPIR_Element_SetCategoryValueDefault (typeID, requested.category, requested.value);
                if (setErr != NoError) {
                    executionResults (CreateFailedExecutionResult (setErr, GS::UniString::Printf ("Failed to set the %T category of the defaults of elementType '%T'. Elements of this type may not have this category.",
                        requested.categoryType.ToPrintf (), elementTypeStr.ToPrintf ())));
                    continue;
                }

                // The value is read back, so a value Archicad did not keep is reported.
                API_ElemCategoryValue newValue = {};
                const GSErrCode readBackErr = TAPIR_Element_GetCategoryValueDefault (typeID, requested.category, newValue);
                if (readBackErr != NoError) {
                    executionResults (CreateFailedExecutionResult (readBackErr, GS::UniString::Printf ("Failed to read back the %T category of the defaults of elementType '%T'.",
                        requested.categoryType.ToPrintf (), elementTypeStr.ToPrintf ())));
                    continue;
                }
                if (newValue.guid != requested.value.guid) {
                    executionResults (CreateFailedExecutionResult (APIERR_GENERAL, GS::UniString::Printf ("Archicad did not keep the value: the %T category of the defaults of elementType '%T' reads back as %T.",
                        requested.categoryType.ToPrintf (), elementTypeStr.ToPrintf (),
                        (newValue.guid == APINULLGuid ? GS::UniString ("no value") : APIGuidToString (newValue.guid)).ToPrintf ())));
                    continue;
                }

                executionResults (CreateSuccessfulExecutionResult ());
            }
        }

        return NoError;
    });

    return response;
}

SetCategoryValuesOfElementsCommand::SetCategoryValuesOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetCategoryValuesOfElementsCommand::GetName () const
{
    return "SetCategoryValuesOfElements";
}

GS::Optional<GS::UniString> SetCategoryValuesOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementCategoryValues": {
                "type": "array",
                "description": "The category values to set: one element and one category per item. The same element can appear in several items, one per category.",
                "items": {
                    "$ref": "#/ElementCategoryValueData"
                }
            },
            "dryRun": {
                "$ref": "#/DryRun"
            }
        },
        "additionalProperties": false,
        "required": [
            "elementCategoryValues"
        ]
    })";
}

GS::Optional<GS::UniString> SetCategoryValuesOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "dryRun": {
                "$ref": "#/DryRunFlag"
            },
            "executionResults": {
                "$ref": "#/ChangeExecutionResults",
                "description": "One result per item of the input, in the same order. On a dry run an item that passes every check made before writing (the category and the value exist, the element exists and has the category) gets wouldChange: oldValue is the element's value in the category now and newValue the value a real run would set, both as GetCategoryValuesOfElements gives them (type, categoryId, categoryValueId and name; oldValue has only type and categoryId when the element has no value in the category). Archicad can still refuse an item that passes them."
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState SetCategoryValuesOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elementCategoryValues;
    parameters.Get ("elementCategoryValues", elementCategoryValues);
    const bool dryRun = IsDryRun (parameters);

    GS::Array<API_ElemCategory> categories;
    const GSErrCode err = TAPIR_GetElementCategories (categories);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the element categories.");
    }

    // The values of each category, read once on first use: a value guid is accepted only when it
    // belongs to the category it is set for.
    std::map<API_ElemCategoryID, GS::Array<API_ElemCategoryValue>> valuesOfCategories;

    GS::ObjectState response;
    AddDryRunField (response, dryRun);
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    // A category value change may leave the element's modification stamp as it was, so the
    // elements changed are marked for the notification clients.
    ElementChangeReporter changeReporter;
    for (const GS::ObjectState& item : elementCategoryValues) {
        const GS::ObjectState* elementId = item.Get ("elementId");
        if (elementId != nullptr) {
            changeReporter.Add (GetGuidFromObjectState (*elementId));
        }
    }

    // On a dry run the same checks are made, outside an undo scope, and each value that would be
    // set is reported with the element's value in the category now.
    CallUndoableCommandOrDryRun (dryRun, "SetCategoryValuesOfElements", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : elementCategoryValues) {
            const GS::ObjectState* elementId = item.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            const GS::ObjectState* categoryValueId = item.Get ("categoryValueId");
            if (categoryValueId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "categoryValueId is missing"));
                continue;
            }

            GS::UniString categoryType;
            API_ElemCategoryID categoryID = API_ElemCategory_Undefined;
            if (!item.Get ("type", categoryType) || !CategoryTypeFromString (categoryType, categoryID)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString::Printf ("Unknown category type '%T'.", categoryType.ToPrintf ())));
                continue;
            }

            const API_ElemCategory* category = FindCategory (categories, categoryID);
            if (category == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString::Printf ("The %T category is not available in this project.", categoryType.ToPrintf ())));
                continue;
            }

            if (valuesOfCategories.find (categoryID) == valuesOfCategories.end ()) {
                GS::Array<API_ElemCategoryValue> values;
                const GSErrCode valuesErr = TAPIR_GetElementCategoryValues (*category, values);
                if (valuesErr != NoError) {
                    executionResults (CreateFailedExecutionResult (valuesErr, GS::UniString::Printf ("Failed to get the values of the %T category.", categoryType.ToPrintf ())));
                    continue;
                }
                valuesOfCategories[categoryID] = values;
            }

            const API_Guid valueGuid = GetGuidFromObjectState (*categoryValueId);
            const API_ElemCategoryValue* value = nullptr;
            for (const API_ElemCategoryValue& candidate : valuesOfCategories[categoryID]) {
                if (candidate.guid == valueGuid) {
                    value = &candidate;
                    break;
                }
            }
            if (value == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString::Printf ("categoryValueId %T is not a value of the %T category. GetElementCategories lists the values of each category.",
                    APIGuidToString (valueGuid).ToPrintf (), categoryType.ToPrintf ())));
                continue;
            }

            const API_Guid elemGuid = GetGuidFromObjectState (*elementId);
            API_Elem_Head header = {};
            if (!LoadElementHeaderByGuid (elemGuid, header)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "Element not found."));
                continue;
            }

            if (dryRun) {
                // Setting the category fails on an element type without it; reading the element's
                // value in the category fails the same way.
                API_ElemCategoryValue oldValue = {};
                const GSErrCode getErr = TAPIR_Element_GetCategoryValue (elemGuid, *category, oldValue);
                if (getErr != NoError) {
                    executionResults (CreateFailedExecutionResult (getErr, GS::UniString::Printf ("Failed to set the %T category of the element. Elements of this type may not have this category.", categoryType.ToPrintf ())));
                    continue;
                }
                const GS::ObjectState oldValueObject = oldValue.guid == APINULLGuid
                    ? GS::ObjectState ("type", GS::UniString (CategoryTypeToString (category->categoryID)), "categoryId", CreateGuidObjectState (category->guid))
                    : CreateCategoryValueObjectState (*category, oldValue);
                executionResults (CreateWouldChangeExecutionResult (GS::ObjectState (
                    "oldValue", oldValueObject,
                    "newValue", CreateCategoryValueObjectState (*category, *value))));
                continue;
            }

            API_ElemCategoryValue valueToSet = *value;
            valueToSet.category = *category;
            const GSErrCode setErr = TAPIR_Element_SetCategoryValue (elemGuid, valueToSet);
            if (setErr != NoError) {
                executionResults (CreateFailedExecutionResult (setErr, GS::UniString::Printf ("Failed to set the %T category of the element. Elements of this type may not have this category.", categoryType.ToPrintf ())));
                continue;
            }

            changeReporter.MarkChanged (elemGuid);
            executionResults (CreateSuccessfulExecutionResult ());
        }

        return NoError;
    });

    if (!dryRun) {
        changeReporter.Report ();
    }

    return response;
}

// The renovation status by its name in GetRenovationStatusNames and RenovationStatus (Existing,
// New, Demolished), or false for any other name.
static bool RenovationStatusFromString (const GS::UniString& name, API_RenovationStatusType& status)
{
    if (name == "Existing") {
        status = API_ExistingStatus;
    } else if (name == "New") {
        status = API_NewStatus;
    } else if (name == "Demolished") {
        status = API_DemolishedStatus;
    } else {
        return false;
    }
    return true;
}

// Sets the renovation status of one element through its header, the field the Renovation palette
// writes, which every element type has. The built-in Renovation Status property refuses some types
// (a morph answers read-only, a dimension is not supported), so SetPropertyValuesOfElements cannot
// set them; SetCategoryValuesOfElements can, but only by the guid of a category value.
static GSErrCode SetRenovationStatusOfElement (const API_Guid& elemGuid, API_RenovationStatusType status)
{
    API_Element element = {};
    element.header.guid = elemGuid;
    const GSErrCode getErr = ACAPI_Element_Get (&element);
    if (getErr != NoError) {
        return getErr;
    }
    if (element.header.renovationStatus == status) {
        return NoError;
    }

    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    ACAPI_ELEMENT_MASK_SET (mask, API_Elem_Head, renovationStatus);
    element.header.renovationStatus = status;
    const GSErrCode changeErr = ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
    if (changeErr != NoError) {
        return changeErr;
    }

    // Archicad answers NoError and keeps the status it had for a door or window in a New or
    // Demolished wall, which has the wall's status; only in an Existing wall can an opening have a
    // status of its own. So the status is read back, and a kept one is reported.
    API_Elem_Head header = {};
    header.guid = elemGuid;
    if (ACAPI_Element_GetHeader (&header) == NoError && header.renovationStatus != status) {
        return APIERR_NOACCESSRIGHT;
    }
    return NoError;
}

GetRenovationStatusOfElementsCommand::GetRenovationStatusOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetRenovationStatusOfElementsCommand::GetName () const
{
    return "GetRenovationStatusOfElements";
}

GS::Optional<GS::UniString> GetRenovationStatusOfElementsCommand::GetInputParametersSchema () const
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

GS::Optional<GS::UniString> GetRenovationStatusOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "renovationStatuses": {
                "type": "array",
                "description": "The renovation status of each element, in the order of the input, or an error for an element that was not found.",
                "items": {
                    "$ref": "#/ElementRenovationStatusOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "renovationStatuses"
        ]
    })";
}

GS::ObjectState GetRenovationStatusOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& renovationStatuses = response.AddList<GS::ObjectState> ("renovationStatuses");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            renovationStatuses (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head header = {};
        if (!LoadElementHeaderByGuid (GetGuidFromObjectState (*elementId), header)) {
            renovationStatuses (CreateErrorResponse (APIERR_BADID, "Element not found."));
            continue;
        }

        renovationStatuses (GS::ObjectState ("renovationStatus", GS::UniString (RenovationStatusToString (header.renovationStatus))));
    }

    return response;
}

SetRenovationStatusOfElementsCommand::SetRenovationStatusOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetRenovationStatusOfElementsCommand::GetName () const
{
    return "SetRenovationStatusOfElements";
}

GS::Optional<GS::UniString> SetRenovationStatusOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementsWithRenovationStatus": {
                "type": "array",
                "description": "The elements and the renovation status each gets.",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": {
                            "$ref": "#/ElementId"
                        },
                        "renovationStatus": {
                            "type": "string",
                            "description": "The renovation status to set, as GetRenovationStatusNames names it.",
                            "enum": [
                                "Existing",
                                "New",
                                "Demolished"
                            ]
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "elementId",
                        "renovationStatus"
                    ]
                }
            },
            "dryRun": {
                "$ref": "#/DryRun"
            }
        },
        "additionalProperties": false,
        "required": [
            "elementsWithRenovationStatus"
        ]
    })";
}

GS::Optional<GS::UniString> SetRenovationStatusOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            },
            "dryRun": {
                "$ref": "#/DryRunFlag"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState SetRenovationStatusOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elementsWithRenovationStatus;
    parameters.Get ("elementsWithRenovationStatus", elementsWithRenovationStatus);
    const bool dryRun = IsDryRun (parameters);

    GS::ObjectState response;
    AddDryRunField (response, dryRun);
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    // A header change may leave the element's modification stamp as it was, so the elements
    // changed are marked for the notification clients.
    ElementChangeReporter changeReporter;
    for (const GS::ObjectState& item : elementsWithRenovationStatus) {
        const GS::ObjectState* elementId = item.Get ("elementId");
        if (elementId != nullptr) {
            changeReporter.Add (GetGuidFromObjectState (*elementId));
        }
    }

    // On a dry run the same checks are made, outside an undo scope, and each status that would be
    // set is reported with the element's status now.
    CallUndoableCommandOrDryRun (dryRun, "SetRenovationStatusOfElements", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : elementsWithRenovationStatus) {
            const GS::ObjectState* elementId = item.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            GS::UniString statusName;
            API_RenovationStatusType status = API_UndefinedStatus;
            if (!item.Get ("renovationStatus", statusName) || !RenovationStatusFromString (statusName, status)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString::Printf ("Unknown renovation status '%T'. Use Existing, New or Demolished.", statusName.ToPrintf ())));
                continue;
            }

            const API_Guid elemGuid = GetGuidFromObjectState (*elementId);
            API_Elem_Head header = {};
            if (!LoadElementHeaderByGuid (elemGuid, header)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "Element not found."));
                continue;
            }

            if (dryRun) {
                executionResults (CreateWouldChangeExecutionResult (GS::ObjectState (
                    "oldValue", GS::UniString (RenovationStatusToString (header.renovationStatus)),
                    "newValue", statusName)));
                continue;
            }

            const GSErrCode setErr = SetRenovationStatusOfElement (elemGuid, status);
            if (setErr == APIERR_NOACCESSRIGHT) {
                executionResults (CreateFailedExecutionResult (setErr, GS::UniString::Printf ("Archicad kept the renovation status '%s' of the element: a door or window in a New or Demolished wall has the status of its wall.", RenovationStatusToString (header.renovationStatus))));
                continue;
            }
            if (setErr != NoError) {
                executionResults (CreateFailedExecutionResult (setErr, "Failed to set the renovation status of the element."));
                continue;
            }

            changeReporter.MarkChanged (elemGuid);
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
}
