#include "PropertyCommands.hpp"
#include "CommandCancel.hpp"
#include "MigrationHelper.hpp"
#include "NotificationCommands.hpp"
#include "HashTable.hpp"
#include <tuple>
#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <string>

using PropertyTypeTuple = std::tuple<API_PropertyCollectionType, API_VariantType, API_PropertyMeasureType>;

static GS::HashTable<GS::UniString, PropertyTypeTuple> PropertyTypeDictionary = {
    { "number",  PropertyTypeTuple (API_PropertySingleCollectionType, API_PropertyRealValueType,    API_PropertyDefaultMeasureType) },
    { "integer", PropertyTypeTuple (API_PropertySingleCollectionType, API_PropertyIntegerValueType, API_PropertyDefaultMeasureType) },
    { "string",  PropertyTypeTuple (API_PropertySingleCollectionType, API_PropertyStringValueType,  API_PropertyDefaultMeasureType) },
    { "boolean", PropertyTypeTuple (API_PropertySingleCollectionType, API_PropertyBooleanValueType, API_PropertyDefaultMeasureType) },
    { "guid",    PropertyTypeTuple (API_PropertySingleCollectionType, API_PropertyGuidValueType,    API_PropertyDefaultMeasureType) },

    { "length", PropertyTypeTuple (API_PropertySingleCollectionType, API_PropertyRealValueType,  API_PropertyLengthMeasureType) },
    { "area",   PropertyTypeTuple (API_PropertySingleCollectionType, API_PropertyRealValueType,  API_PropertyAreaMeasureType) },
    { "volume", PropertyTypeTuple (API_PropertySingleCollectionType, API_PropertyRealValueType,  API_PropertyVolumeMeasureType) },
    { "angle",  PropertyTypeTuple (API_PropertySingleCollectionType, API_PropertyRealValueType,  API_PropertyAngleMeasureType) },

    { "singleEnum", PropertyTypeTuple (API_PropertySingleChoiceEnumerationCollectionType,   API_PropertyStringValueType, API_PropertyDefaultMeasureType) },
    { "multiEnum",  PropertyTypeTuple (API_PropertyMultipleChoiceEnumerationCollectionType, API_PropertyStringValueType, API_PropertyDefaultMeasureType) },

    { "numberList",  PropertyTypeTuple (API_PropertyListCollectionType, API_PropertyRealValueType,    API_PropertyDefaultMeasureType) },
    { "integerList", PropertyTypeTuple (API_PropertyListCollectionType, API_PropertyIntegerValueType, API_PropertyDefaultMeasureType) },
    { "stringList",  PropertyTypeTuple (API_PropertyListCollectionType, API_PropertyStringValueType,  API_PropertyDefaultMeasureType) },
    { "booleanList", PropertyTypeTuple (API_PropertyListCollectionType, API_PropertyBooleanValueType,  API_PropertyDefaultMeasureType) },

    { "lengthList", PropertyTypeTuple (API_PropertyListCollectionType, API_PropertyRealValueType, API_PropertyLengthMeasureType) },
    { "areaList",   PropertyTypeTuple (API_PropertyListCollectionType, API_PropertyRealValueType, API_PropertyAreaMeasureType) },
    { "volumeList", PropertyTypeTuple (API_PropertyListCollectionType, API_PropertyRealValueType, API_PropertyVolumeMeasureType) },
    { "angleList",  PropertyTypeTuple (API_PropertyListCollectionType, API_PropertyRealValueType, API_PropertyAngleMeasureType) },
};

static GS::UniString GetPropertyTypeString (API_PropertyDefinitionType type)
{
    static GS::HashTable<API_PropertyDefinitionType, GS::UniString> TypeToString ({
        { API_PropertyStaticBuiltInDefinitionType, "StaticBuiltIn" },
        { API_PropertyDynamicBuiltInDefinitionType, "DynamicBuiltIn" },
        { API_PropertyCustomDefinitionType, "Custom" }
    });
    if (!TypeToString.ContainsKey (type)) {
        return GS::EmptyUniString;
    }
    return TypeToString[type];
}

static GS::UniString GetPropertyTypeString (API_PropertyCollectionType type)
{
    static GS::HashTable<API_PropertyCollectionType, GS::UniString> TypeToString ({
        { API_PropertyUndefinedCollectionType, "Undefined" },
        { API_PropertySingleCollectionType, "Single" },
        { API_PropertyListCollectionType, "List" },
        { API_PropertySingleChoiceEnumerationCollectionType, "SingleChoiceEnumeration" },
        { API_PropertyMultipleChoiceEnumerationCollectionType, "MultipleChoiceEnumeration" }
    });
    if (!TypeToString.ContainsKey (type)) {
        return GS::EmptyUniString;
    }
    return TypeToString[type];
}

static GS::UniString GetPropertyTypeString (API_VariantType type)
{
    static GS::HashTable<API_VariantType, GS::UniString> TypeToString ({
        { API_PropertyUndefinedValueType, "Undefined" },
        { API_PropertyIntegerValueType, "Integer" },
        { API_PropertyRealValueType, "Real" },
        { API_PropertyStringValueType, "String" },
        { API_PropertyBooleanValueType, "Boolean" },
        { API_PropertyGuidValueType, "Guid" }
    });
    if (!TypeToString.ContainsKey (type)) {
        return GS::EmptyUniString;
    }
    return TypeToString[type];
}

static GS::UniString GetPropertyTypeString (API_PropertyMeasureType type)
{
    switch (type) {
        case API_PropertyUndefinedMeasureType:  return "Undefined";
        case API_PropertyLengthMeasureType:     return "Length";
        case API_PropertyAreaMeasureType:       return "Area";
        case API_PropertyVolumeMeasureType:     return "Volume";
        case API_PropertyAngleMeasureType:      return "Angle";
        // Archicad 30 has further types for the attribute indices and text settings of some
        // built-in properties. They are no measures, and earlier versions give Default for them.
        default:                                return "Default";
    }
}

static API_Guid GetRandomGuid ()
{
    GS::Guid guid;
    guid.Generate ();
    return GSGuid2APIGuid (guid);
}

// The enumValue shape shared by CreatePropertyDefinitions, UpdatePropertyDefinitions and
// GetAllProperties - see PossibleEnumValues in CommonSchemaDefinitions.json.
static GS::ObjectState CreateEnumValueObjectState (const API_SingleEnumerationVariant& variant)
{
    GS::ObjectState enumValue;
    enumValue.Add ("displayValue", variant.displayVariant.uniStringValue);
    if (variant.nonLocalizedValue.HasValue ()) {
        enumValue.Add ("nonLocalizedValue", *variant.nonLocalizedValue);
    }

    // Not enumValueId: that is a oneOf over displayValue / nonLocalizedValue, so a guid
    // does not validate as one and a value read here could not be sent back.
    enumValue.Add ("guid", APIGuidToString (variant.keyVariant.guidValue));

    return GS::ObjectState ("enumValue", enumValue);
}

static API_Guid FindEnumValueGuid (const GS::Array<API_SingleEnumerationVariant>& possibleEnumValues,
                                   const GS::UniString& enumValueIdTypeStr,
                                   const GS::UniString& valueStr)
{
    const bool isNonLocalizedValue = enumValueIdTypeStr == "nonLocalizedValue";

    for (const API_SingleEnumerationVariant& v : possibleEnumValues) {
        if (isNonLocalizedValue) {
            if (v.nonLocalizedValue.HasValue () && *v.nonLocalizedValue == valueStr) {
                return v.keyVariant.guidValue;
            }
        } else if (v.displayVariant.uniStringValue == valueStr) {
            return v.keyVariant.guidValue;
        }
    }

    return APINULLGuid;
}

class PropertyConversionUtils : public API_PropertyConversionUtilsInterface
{
private:
    const GS::UniString degreeSymbol = L ("\u00B0");
    const GS::UniString minuteSymbol = "'";
    const GS::UniString secondSymbol = "\"";
    const GS::UniString gradientSymbol = "G";
    const GS::UniString radianSymbol = "R";
    const GS::UniString northSymbol = "N";
    const GS::UniString southSymbol = "S";
    const GS::UniString eastSymbol = "E";
    const GS::UniString westSymbol = "w";

public:
    PropertyConversionUtils () = default;
    virtual ~PropertyConversionUtils () = default;

    virtual const GS::UniString& GetDegreeSymbol1 () const { return degreeSymbol; }
    virtual const GS::UniString& GetDegreeSymbol2 () const { return degreeSymbol; }
    virtual const GS::UniString& GetMinuteSymbol () const { return minuteSymbol; }
    virtual const GS::UniString& GetSecondSymbol () const { return secondSymbol; }

    virtual const GS::UniString& GetGradientSymbol () const { return gradientSymbol; }
    virtual const GS::UniString& GetRadianSymbol () const { return radianSymbol; }

    virtual const GS::UniString& GetNorthSymbol () const { return northSymbol; }
    virtual const GS::UniString& GetSouthSymbol () const { return southSymbol; }
    virtual const GS::UniString& GetEastSymbol () const { return eastSymbol; }
    virtual const GS::UniString& GetWestSymbol () const { return westSymbol; }

    virtual GS::uchar_t GetDecimalDelimiterChar () const { return '.'; }
    virtual GS::Optional<GS::UniChar> GetThousandSeparatorChar () const { return ' '; }

    virtual API_LengthTypeID GetLengthType () const { return API_LengthTypeID::Meter; }
    virtual API_AreaTypeID GetAreaType () const { return API_AreaTypeID::SquareMeter; }
    virtual API_VolumeTypeID GetVolumeType () const { return API_VolumeTypeID::CubicMeter; }
    virtual API_AngleTypeID GetAngleType () const { return API_AngleTypeID::DecimalDegree; }
};

// ACAPI_Property_SetPropertyValueFromString reads only '.' as the decimal separator and
// stops without an error at the first character it does not expect. "11,5" became 11, and
// "1.234,500", the way GetPropertyValuesOfElements shows 1234.5 in a German Archicad,
// became 1.234. The number at the start of the text is rewritten to that form first:
// - when both '.' and ',' appear, the last one is the decimal separator
// - a separator that appears more than once groups the thousands
// - a single separator is the decimal separator
// - spaces and apostrophes between digits are dropped
// Anything after the number, such as a unit, is kept. Text that does not start with a
// number, or mixes the separators in another way, is passed on unchanged.
static GS::UniString NormalizeRealNumberText (const GS::UniString& text)
{
    using Char = GS::UniChar::Layout;
    const auto isDigit = [] (Char c) { return c >= '0' && c <= '9'; };
    const auto isGroupSpace = [] (Char c) { return c == ' ' || c == '\'' || c == 0x00A0 || c == 0x202F; };

    const USize length = text.GetLength ();
    UIndex numberStart = 0;
    while (numberStart < length && (static_cast<Char> (text[numberStart]) == ' ' || static_cast<Char> (text[numberStart]) == '\t')) {
        ++numberStart;
    }
    if (numberStart < length && (static_cast<Char> (text[numberStart]) == '-' || static_cast<Char> (text[numberStart]) == '+')) {
        ++numberStart;
    }
    if (numberStart >= length || !isDigit (text[numberStart])) {
        return text;
    }

    UIndex numberEnd = numberStart;
    USize dots = 0, commas = 0;
    UIndex lastDot = 0, lastComma = 0;
    while (numberEnd < length) {
        const Char c = text[numberEnd];
        if (c == '.') {
            ++dots;
            lastDot = numberEnd;
        } else if (c == ',') {
            ++commas;
            lastComma = numberEnd;
        } else if (!isDigit (c) && !(isGroupSpace (c) && numberEnd + 1 < length && isDigit (text[numberEnd - 1]) && isDigit (text[numberEnd + 1]))) {
            break;
        }
        ++numberEnd;
    }

    Char decimal = 0;
    if (dots > 0 && commas > 0) {
        decimal = lastComma > lastDot ? ',' : '.';
        if ((decimal == ',' && commas > 1) || (decimal == '.' && dots > 1)) {
            return text;
        }
    } else if (commas == 1) {
        decimal = ',';
    } else if (dots == 1) {
        decimal = '.';
    }

    GS::UniString result;
    result.Append (text, 0, numberStart);
    for (UIndex i = numberStart; i < numberEnd; ++i) {
        const Char c = text[i];
        if (isDigit (c)) {
            result.Append (GS::UniChar (c));
        } else if (c == decimal) {
            result.Append (GS::UniChar (static_cast<Char> ('.')));
        }
    }
    result.Append (text, numberEnd, length - numberEnd);
    return result;
}

// "true" and "false" in any case, the words GetPropertyValuesOfElements gives for a boolean
// ("True", "False"), whatever the language of Archicad.
static bool GetBooleanFromText (const GS::UniString& text, bool& value)
{
    GS::UniString trimmed (text);
    trimmed.Trim ();
    if (trimmed.Compare ("true", CaseInsensitive) == GS::UniString::Equal) {
        value = true;
        return true;
    }
    if (trimmed.Compare ("false", CaseInsensitive) == GS::UniString::Equal) {
        value = false;
        return true;
    }
    return false;
}

static GSErrCode SetPropertyValueFromText (const GS::UniString& text, const API_PropertyConversionUtilsInterface& conversionUtils, API_Property* property)
{
    // ACAPI_Property_SetPropertyValueFromString only takes "1", "0" and the words of Archicad's
    // language ("Wahr" in German) for a boolean, so "true" and "false" are set here (#3530).
    bool boolValue = false;
    if (property != nullptr &&
        property->definition.collectionType == API_PropertySingleCollectionType &&
        property->definition.valueType == API_PropertyBooleanValueType &&
        GetBooleanFromText (text, boolValue)) {
        property->isDefault = false;
        property->status = API_Property_HasValue;
        property->value.variantStatus = API_VariantStatusNormal;
        property->value.singleVariant.variant.type = API_PropertyBooleanValueType;
        property->value.singleVariant.variant.boolValue = boolValue;
        return NoError;
    }

    if (property != nullptr &&
        property->definition.collectionType == API_PropertySingleCollectionType &&
        property->definition.valueType == API_PropertyRealValueType) {
        return ACAPI_Property_SetPropertyValueFromString (NormalizeRealNumberText (text), conversionUtils, property);
    }
    return ACAPI_Property_SetPropertyValueFromString (text, conversionUtils, property);
}

constexpr uint32_t PackTypes (API_PropertyCollectionType colType, API_VariantType valType)
{
    return (static_cast<uint32_t> (colType) << 16) | static_cast<uint32_t> (valType);
}

GSErrCode GetPropertyValueString (const API_Property& propertyValue, GS::UniString& resultString)
{
    if (propertyValue.value.variantStatus == API_VariantStatusUserUndefined) {
        resultString = "<Undefined>";
        return NoError;
    }

    switch (PackTypes (propertyValue.definition.collectionType, propertyValue.definition.valueType)) {
        case PackTypes (API_PropertySingleCollectionType, API_PropertyStringValueType):
            resultString = propertyValue.value.singleVariant.variant.uniStringValue;
            return NoError;

        case PackTypes (API_PropertySingleCollectionType, API_PropertyBooleanValueType):
            resultString = propertyValue.value.singleVariant.variant.boolValue ? "True" : "False";
            return NoError;

        case PackTypes (API_PropertySingleCollectionType, API_PropertyIntegerValueType):
            resultString = GS::UniString::Printf ("%d", (int) propertyValue.value.singleVariant.variant.intValue);
            return NoError;

        case PackTypes (API_PropertySingleChoiceEnumerationCollectionType, API_PropertyStringValueType):
            {
                const API_Guid& selectedGuid = propertyValue.value.singleVariant.variant.guidValue;
                for (const API_SingleEnumerationVariant& enumVar : propertyValue.definition.possibleEnumValues) {
                    if (enumVar.keyVariant.guidValue == selectedGuid) {
                        resultString = enumVar.displayVariant.uniStringValue;
                        return NoError;
                    }
                }
                return ACAPI_Property_GetPropertyValueString (propertyValue, &resultString);
            }

        default:
            return ACAPI_Property_GetPropertyValueString (propertyValue, &resultString);
    }
}

// Keep enough significant digits to recover the double, then expand any exponent.
// Fixed decimal precision would either round small values to zero or lose digits.
// This also works with the C++14 toolchains used for older Archicad versions.
static bool FormatPropertyRealValue (double value, std::string& result)
{
    if (!std::isfinite (value)) {
        return false;
    }

    std::ostringstream stream;
    stream.imbue (std::locale::classic ());
    stream << std::setprecision (std::numeric_limits<double>::max_digits10) << value;
    result = stream.str ();

    const std::size_t exponentPos = result.find_first_of ("eE");
    if (exponentPos == std::string::npos) {
        return true;
    }

    // Move the decimal point by the exponent, padding with zeros when needed.
    const int exponent = std::stoi (result.substr (exponentPos + 1));
    const bool negative = result[0] == '-';
    const std::size_t start = negative ? 1 : 0;
    std::string digits = result.substr (start, exponentPos - start);
    const std::size_t pointPos = digits.find ('.');
    const int decimalPos = static_cast<int> (pointPos == std::string::npos ? digits.size () : pointPos) + exponent;
    if (pointPos != std::string::npos) {
        digits.erase (pointPos, 1);
    }

    result = negative ? "-" : "";
    if (decimalPos <= 0) {
        result += "0.";
        result.append (static_cast<std::size_t> (-decimalPos), '0');
        result += digits;
    } else if (decimalPos >= static_cast<int> (digits.size ())) {
        result += digits;
        result.append (static_cast<std::size_t> (decimalPos) - digits.size (), '0');
    } else {
        digits.insert (static_cast<std::size_t> (decimalPos), 1, '.');
        result += digits;
    }
    return true;
}

static GSErrCode GetPropertyValueStringInSIUnits (const API_Property& propertyValue, GS::UniString& resultString)
{
    const API_PropertyDefinition& definition = propertyValue.definition;
    const bool isNumeric = definition.valueType == API_PropertyRealValueType ||
                           definition.valueType == API_PropertyIntegerValueType;
    const bool isScalarOrList = definition.collectionType == API_PropertySingleCollectionType ||
                                definition.collectionType == API_PropertyListCollectionType;
    const bool isUndefined = propertyValue.value.variantStatus == API_VariantStatusUserUndefined;
    if (isUndefined || !isNumeric || !isScalarOrList) {
        return GetPropertyValueString (propertyValue, resultString);
    }

    const auto formatVariant = [&] (const API_Variant& variant, GS::UniString& text) -> GSErrCode {
        std::string number;
        if (definition.valueType == API_PropertyIntegerValueType) {
            number = std::to_string (variant.intValue);
        } else {
            // API measurements are already SI. Degrees are an intentional exception
            // because SetPropertyValuesOfElements parses suffix-free angles as degrees.
            constexpr double radiansToDegrees = 180.0 / 3.14159265358979323846;
            const double value = definition.measureType == API_PropertyAngleMeasureType ?
                variant.doubleValue * radiansToDegrees : variant.doubleValue;
            if (!FormatPropertyRealValue (value, number)) {
                return APIERR_BADPARS;
            }
        }
        text = number.c_str ();
        return NoError;
    };

    if (definition.collectionType == API_PropertySingleCollectionType) {
        return formatVariant (propertyValue.value.singleVariant.variant, resultString);
    }

    resultString.Clear ();
    bool first = true;
    for (const API_Variant& variant : propertyValue.value.listVariant.variants) {
        GS::UniString item;
        const GSErrCode err = formatVariant (variant, item);
        if (err != NoError) {
            return err;
        }
        if (!first) {
            resultString.Append ("; ");
        }
        resultString.Append (item);
        first = false;
    }
    return NoError;
}

// The details of a property definition, as GetAllProperties and SearchProperties return them
// (#/PropertyDetails). includeAvailability adds the availability of a custom property,
// includeEnumValues the possible and default values of an enumeration.
static GS::ObjectState CreatePropertyDetailsObjectState (const API_PropertyDefinition& definition, const API_PropertyGroup& group, bool includeAvailability, bool includeEnumValues)
{
    GS::ObjectState details;

    GS::ObjectState propertyId;
    propertyId.Add ("guid", APIGuidToString (definition.guid));
    details.Add ("propertyId", propertyId);

    details.Add ("propertyType", GetPropertyTypeString (definition.definitionType));
    details.Add ("propertyGroupName", group.name);
    details.Add ("propertyName", definition.name);
    details.Add ("propertyCollectionType", GetPropertyTypeString (definition.collectionType));
    details.Add ("propertyValueType", GetPropertyTypeString (definition.valueType));
    details.Add ("propertyMeasureType", GetPropertyTypeString (definition.measureType));
    details.Add ("propertyIsEditable", definition.canValueBeEditable);
    details.Add ("isExpressionBased", definition.defaultValue.hasExpression);
    details.Add ("propertyGroupId", CreateGuidObjectState (group.guid));
    details.Add ("propertyDescription", definition.description);
    if (definition.definitionType == API_PropertyCustomDefinitionType) {
        if (!definition.defaultValue.hasExpression &&
            definition.defaultValue.basicValue.variantStatus == API_VariantStatusNormal) {
            API_Property defaultProperty;
            defaultProperty.definition = definition;
            defaultProperty.isDefault = true;
            defaultProperty.status = API_Property_HasValue;
            defaultProperty.value = definition.defaultValue.basicValue;
            GS::UniString defaultString;
            if (GetPropertyValueString (defaultProperty, defaultString) == NoError) {
                details.Add ("defaultValueDisplay", defaultString);
            }
        }
        if (includeAvailability) {
            const auto& availabilityList = details.AddList<GS::ObjectState> ("availability");
            for (const API_Guid& itemGuid : definition.availability) {
                availabilityList (CreateIdObjectState ("classificationItemId", itemGuid));
            }
        }
        // The option guids an enum default holds. The display text above joins the
        // options of a multi-choice default, and two options can share a text, so a
        // caller checking "is this option the default" needs the guids.
        if (includeEnumValues && !definition.defaultValue.hasExpression &&
            definition.defaultValue.basicValue.variantStatus == API_VariantStatusNormal) {
            if (definition.collectionType == API_PropertySingleChoiceEnumerationCollectionType) {
                const auto& ids = details.AddList<GS::ObjectState> ("defaultEnumValueIds");
                ids (CreateGuidObjectState (definition.defaultValue.basicValue.singleVariant.variant.guidValue));
            } else if (definition.collectionType == API_PropertyMultipleChoiceEnumerationCollectionType) {
                const auto& ids = details.AddList<GS::ObjectState> ("defaultEnumValueIds");
                for (const API_Variant& v : definition.defaultValue.basicValue.listVariant.variants) {
                    ids (CreateGuidObjectState (v.guidValue));
                }
            }
        }
    }

    if (includeEnumValues && !definition.possibleEnumValues.IsEmpty ()) {
        const auto& enumValueList = details.AddList<GS::ObjectState> ("possibleEnumValues");
        for (const API_SingleEnumerationVariant& variant : definition.possibleEnumValues) {
            enumValueList (CreateEnumValueObjectState (variant));
        }
    }
    if (definition.defaultValue.hasExpression) {
        const auto& expressionList = details.AddList<GS::UniString> ("expressions");
        for (const GS::UniString& expr : definition.defaultValue.propertyExpressions) {
            expressionList (expr);
        }
    }

    return details;
}

GetAllPropertiesCommand::GetAllPropertiesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAllPropertiesCommand::GetName () const
{
    return "GetAllProperties";
}

GS::Optional<GS::UniString> GetAllPropertiesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "properties": {
                "$ref": "#/PropertyIds",
                "description": "Returns only the definitions of these properties. Identifiers not found in the project are left out of the response. All properties are returned when omitted."
            },
            "propertyTypes": {
                "type": "array",
                "description": "Returns only the properties of these types. All types are returned when omitted.",
                "items": {
                    "$ref": "#/PropertyDefinitionType"
                }
            },
            "includeAvailability": {
                "type": "boolean",
                "description": "Adds the availability list (the classification items a custom property is available for) to each custom property. Default is true."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetAllPropertiesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "properties": {
                "type": "array",
                "description": "A list of property identifiers.",
                "items": {
                    "$ref": "#/PropertyDetails"
                }
            },
            "propertyGroups": {
                "type": "array",
                "description": "Every property group, including empty ones.",
                "items": {
                    "$ref": "#/PropertyGroupDetails"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "properties"
        ]
    })";
}

GS::ObjectState GetAllPropertiesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> properties;
    const bool filterByIds = parameters.Get ("properties", properties);
    GS::HashSet<API_Guid> requestedGuids;
    for (const GS::ObjectState& property : properties) {
        const GS::ObjectState* propertyId = property.Get ("propertyId");
        if (propertyId != nullptr) {
            requestedGuids.Add (GetGuidFromObjectState (*propertyId));
        }
    }

    GS::Array<GS::UniString> propertyTypes;
    const bool filterByTypes = parameters.Get ("propertyTypes", propertyTypes);

    bool includeAvailability = true;
    parameters.Get ("includeAvailability", includeAvailability);

    GS::ObjectState response;
    auto propertyAdder = response.AddList<GS::ObjectState> ("properties");

    GS::Array<API_PropertyGroup> groups;
    ACAPI_Property_GetPropertyGroups (groups);
    const auto& groupList = response.AddList<GS::ObjectState> ("propertyGroups");
    for (const API_PropertyGroup& group : groups) {
        GS::ObjectState groupDetails;
        groupDetails.Add ("propertyGroupId", CreateGuidObjectState (group.guid));
        groupDetails.Add ("name", group.name);
        groupDetails.Add ("description", group.description);
        groupDetails.Add ("isCustom", group.groupType == API_PropertyCustomGroupType);
        groupList (groupDetails);

        GS::Array<API_PropertyDefinition> definitions;
        ACAPI_Property_GetPropertyDefinitions (group.guid, definitions);
        for (const API_PropertyDefinition& definition : definitions) {
            if (filterByIds && !requestedGuids.Contains (definition.guid)) {
                continue;
            }
            const GS::UniString propertyType = GetPropertyTypeString (definition.definitionType);
            if (filterByTypes && !propertyTypes.Contains (propertyType)) {
                continue;
            }

            propertyAdder (CreatePropertyDetailsObjectState (definition, group, includeAvailability, true));
        }
    }

    return response;
}

GetPropertyValuesOfElementsCommand::GetPropertyValuesOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetPropertyValuesOfElementsCommand::GetName () const
{
    return "GetPropertyValuesOfElements";
}

GS::Optional<GS::UniString> GetPropertyValuesOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            },
            "properties": {
                "$ref": "#/PropertyIds"
            },
            "includeAvailability": {
                "type": "boolean",
                "description": "Adds isAvailable to each property value or error, telling whether the property is available for the element (for example by its classification). Default is false."
            },
            "useSIUnits": {
                "type": "boolean",
                "default": false,
                "description": "Returns precise, locale-independent numeric strings in SI units, except degrees for angles. Default is false."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements",
            "properties"
        ]
    })";
}

GS::Optional<GS::UniString> GetPropertyValuesOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyValuesForElements": {
                "$ref": "#/PropertyValuesOrErrorArray",
                "description": "The order of the outer list is that of the given elements. The order of the inner lists are that of the given properties."
            },
            "cancelled": {
                "$ref": "#/CancelledFlag"
            }
        },
        "additionalProperties": false,
        "required": [
            "propertyValuesForElements"
        ]
    })";
}

// The guids of the given PropertyIds, skipping items without a valid propertyId.
static GS::Array<API_Guid> GetPropertyGuids (const GS::Array<GS::ObjectState>& properties)
{
    GS::Array<API_Guid> propertyGuids;
    for (const GS::ObjectState& property : properties) {
        const GS::ObjectState* propertyId = property.Get ("propertyId");
        if (propertyId != nullptr) {
            const API_Guid propertyGuid = GetGuidFromObjectState (*propertyId);
            if (propertyGuid != APINULLGuid) {
                propertyGuids.Push (propertyGuid);
            }
        }
    }
    return propertyGuids;
}

// The {propertyValues: [...]} item of a PropertyValuesOrErrorArray: one value or error per
// requested property, in the order of the request, from the properties fetched for one owner
// (an element or an element component). With availabilityElemGuid each value or error also
// gets isAvailable, whether the property is available for that element. With useSIUnits the
// values are formatted in SI units instead of the project's working units.
static GS::ObjectState CreatePropertyValuesObjectState (const GS::Array<GS::ObjectState>& properties, const GS::Array<API_Property>& fetchedProperties, const API_Guid* availabilityElemGuid = nullptr, bool useSIUnits = false)
{
    GS::HashTable<API_Guid, const API_Property*> propertyMap;
    for (const API_Property& prop : fetchedProperties) {
        if (!propertyMap.ContainsKey (prop.definition.guid)) {
            propertyMap.Add (prop.definition.guid, &prop);
        }
    }

    GS::ObjectState propertyValuesForOwner;
    const auto& propertyValues = propertyValuesForOwner.AddList<GS::ObjectState> ("propertyValues");

    for (const GS::ObjectState& property : properties) {
        const GS::ObjectState* propertyId = property.Get ("propertyId");
        if (propertyId == nullptr) {
            propertyValues (CreateErrorResponse (APIERR_BADPARS, "The 'propertyId' field is missing"));
            continue;
        }

        const API_Guid propertyGuid = GetGuidFromObjectState (*propertyId);

        const auto addPropertyValue = [&] (GS::ObjectState item) {
            if (availabilityElemGuid != nullptr) {
                item.Add ("isAvailable", ACAPI_Element_IsPropertyDefinitionAvailable (*availabilityElemGuid, propertyGuid));
            }
            propertyValues (item);
        };

        if (!propertyMap.ContainsKey (propertyGuid)) {
            addPropertyValue (CreateErrorResponse (APIERR_BADPROPERTY, "Property not found or invalid"));
            continue;
        }

        const API_Property& propertyValue = *propertyMap[propertyGuid];
        if (propertyValue.status == API_Property_NotAvailable || propertyValue.status == API_Property_NotEvaluated) {
            addPropertyValue (CreateErrorResponse (APIERR_BADPROPERTY, "Not available or not evaluated property"));
            continue;
        }

        GS::UniString propertyValueString;
        GSErrCode err = NoError;
        if (useSIUnits) {
            err = GetPropertyValueStringInSIUnits (propertyValue, propertyValueString);
        } else {
            err = GetPropertyValueString (propertyValue, propertyValueString);
        }

        if (err != NoError) {
            addPropertyValue (CreateErrorResponse (err, "Failed to get property value as string"));
            continue;
        }

        addPropertyValue (GS::ObjectState ("propertyValue", GS::ObjectState ("value", propertyValueString)));
    }

    return propertyValuesForOwner;
}

GS::ObjectState GetPropertyValuesOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::Array<GS::ObjectState> properties;
    parameters.Get ("properties", properties);

    bool includeAvailability = false;
    parameters.Get ("includeAvailability", includeAvailability);

    bool useSIUnits = false;
    parameters.Get ("useSIUnits", useSIUnits);

    GS::ObjectState response;
    const auto& propertyValuesForElements = response.AddList<GS::ObjectState> ("propertyValuesForElements");

    const GS::Array<API_Guid> propertyGuids = GetPropertyGuids (properties);

    CommandProgress progress ("Property values", static_cast<UInt32> (elements.GetSize ()));
    UInt32 done = 0;
    for (const GS::ObjectState& element : elements) {
        if (!progress.Step (done++)) {
            break;
        }
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            propertyValuesForElements (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        const API_Guid elemGuid = GetGuidFromObjectState (*elementId);

        GS::Array<API_Property> fetchedProperties;
        const GSErrCode err = ACAPI_Element_GetPropertyValuesByGuid (elemGuid, propertyGuids, fetchedProperties);
        if (err != NoError) {
            propertyValuesForElements (CreateErrorResponse (err, "Failed to get property values for element"));
            continue;
        }

        propertyValuesForElements (CreatePropertyValuesObjectState (properties, fetchedProperties, includeAvailability ? &elemGuid : nullptr, useSIUnits));
    }

    AddCancelledField (response, progress);
    return response;
}

// ---- GetTypedPropertyValuesOfElements (#285) ----
//
// The same values as GetPropertyValuesOfElements, but in JSON's own types instead of display
// strings: each value is a PropertyValueDetails ({type, status, value}, the shape Graphisoft's
// own API and CreatePropertyDefinitions use), with isDefault next to it. Measured values stay in
// the SI units the API keeps them in (meters, square meters, cubic meters, radians), so the
// project's working units and language do not change what a script reads.

// The PropertyDataType of a property definition ("length", "integerList", "multiEnum" ...), the
// way PropertyTypeDictionary names them; empty for a type that has no name there (a Guid value).
static GS::UniString GetPropertyDataTypeString (const API_PropertyDefinition& definition)
{
    if (definition.collectionType == API_PropertySingleChoiceEnumerationCollectionType) {
        return definition.valueType == API_PropertyStringValueType ? GS::UniString ("singleEnum") : GS::EmptyUniString;
    }
    if (definition.collectionType == API_PropertyMultipleChoiceEnumerationCollectionType) {
        return definition.valueType == API_PropertyStringValueType ? GS::UniString ("multiEnum") : GS::EmptyUniString;
    }
    const bool isList = definition.collectionType == API_PropertyListCollectionType;
    if (!isList && definition.collectionType != API_PropertySingleCollectionType) {
        return GS::EmptyUniString;
    }

    GS::UniString dataType;
    switch (definition.valueType) {
        case API_PropertyIntegerValueType: dataType = "integer"; break;
        case API_PropertyStringValueType:  dataType = "string"; break;
        case API_PropertyBooleanValueType: dataType = "boolean"; break;
        case API_PropertyRealValueType:
            switch (definition.measureType) {
                case API_PropertyLengthMeasureType: dataType = "length"; break;
                case API_PropertyAreaMeasureType:   dataType = "area"; break;
                case API_PropertyVolumeMeasureType: dataType = "volume"; break;
                case API_PropertyAngleMeasureType:  dataType = "angle"; break;
                default:                            dataType = "number"; break;
            }
            break;
        default:
            return GS::EmptyUniString;
    }
    if (isList) {
        dataType.Append ("List");
    }
    return dataType;
}

// The EnumValueId of the option a key variant refers to: its nonLocalizedValue when it has one (the
// same in every language), else its displayValue. False when the definition has no such option.
static bool CreateEnumValueIdObjectState (const API_PropertyDefinition& definition, const API_Variant& keyVariant, GS::ObjectState& enumValueId)
{
    for (const API_SingleEnumerationVariant& option : definition.possibleEnumValues) {
        if (option.keyVariant.guidValue != keyVariant.guidValue) {
            continue;
        }
        if (option.nonLocalizedValue.HasValue () && !option.nonLocalizedValue->IsEmpty ()) {
            enumValueId.Add ("type", "nonLocalizedValue");
            enumValueId.Add ("nonLocalizedValue", *option.nonLocalizedValue);
        } else {
            enumValueId.Add ("type", "displayValue");
            enumValueId.Add ("displayValue", option.displayVariant.uniStringValue);
        }
        return true;
    }
    return false;
}

// Adds the normal value of a property under "value" of propertyValue, in the JSON type of its
// PropertyValueDetails. Returns an error text for a value that has no JSON form (a real that is not
// finite, an option that is not in the definition), and an empty one when the value was added.
static GS::UniString AddTypedPropertyValue (const API_Property& property, GS::ObjectState& propertyValue)
{
    const API_PropertyDefinition& definition = property.definition;
    switch (definition.collectionType) {
        case API_PropertySingleCollectionType: {
            const API_Variant& variant = property.value.singleVariant.variant;
            switch (definition.valueType) {
                case API_PropertyIntegerValueType: propertyValue.Add ("value", variant.intValue); break;
                case API_PropertyStringValueType:  propertyValue.Add ("value", variant.uniStringValue); break;
                case API_PropertyBooleanValueType: propertyValue.Add ("value", variant.boolValue); break;
                case API_PropertyRealValueType:
                    if (!std::isfinite (variant.doubleValue)) {
                        return "The value of the property is not a finite number.";
                    }
                    propertyValue.Add ("value", variant.doubleValue);
                    break;
                default:
                    return "The value type of the property has no typed form.";
            }
        } break;
        case API_PropertyListCollectionType: {
            const GS::Array<API_Variant>& variants = property.value.listVariant.variants;
            switch (definition.valueType) {
                case API_PropertyIntegerValueType: {
                    const auto& values = propertyValue.AddList<Int32> ("value");
                    for (const API_Variant& variant : variants) {
                        values (variant.intValue);
                    }
                } break;
                case API_PropertyStringValueType: {
                    const auto& values = propertyValue.AddList<GS::UniString> ("value");
                    for (const API_Variant& variant : variants) {
                        values (variant.uniStringValue);
                    }
                } break;
                case API_PropertyBooleanValueType: {
                    const auto& values = propertyValue.AddList<bool> ("value");
                    for (const API_Variant& variant : variants) {
                        values (variant.boolValue);
                    }
                } break;
                case API_PropertyRealValueType: {
                    for (const API_Variant& variant : variants) {
                        if (!std::isfinite (variant.doubleValue)) {
                            return "A value of the property is not a finite number.";
                        }
                    }
                    const auto& values = propertyValue.AddList<double> ("value");
                    for (const API_Variant& variant : variants) {
                        values (variant.doubleValue);
                    }
                } break;
                default:
                    return "The value type of the property has no typed form.";
            }
        } break;
        case API_PropertySingleChoiceEnumerationCollectionType: {
            GS::ObjectState enumValueId;
            if (!CreateEnumValueIdObjectState (definition, property.value.singleVariant.variant, enumValueId)) {
                return "The chosen option is not one of the property's options.";
            }
            propertyValue.Add ("value", enumValueId);
        } break;
        case API_PropertyMultipleChoiceEnumerationCollectionType: {
            GS::Array<GS::ObjectState> enumValueIds;
            for (const API_Variant& variant : property.value.listVariant.variants) {
                GS::ObjectState enumValueId;
                if (!CreateEnumValueIdObjectState (definition, variant, enumValueId)) {
                    return "A chosen option is not one of the property's options.";
                }
                enumValueIds.Push (GS::ObjectState ("enumValueId", enumValueId));
            }
            const auto& values = propertyValue.AddList<GS::ObjectState> ("value");
            for (const GS::ObjectState& enumValueId : enumValueIds) {
                values (enumValueId);
            }
        } break;
        default:
            return "The collection type of the property has no typed form.";
    }
    return GS::EmptyUniString;
}

// One TypedPropertyValue or error per requested property, in the order of the request, from the
// properties fetched for one element.
static GS::ObjectState CreateTypedPropertyValuesObjectState (const GS::Array<GS::ObjectState>& properties, const GS::Array<API_Property>& fetchedProperties)
{
    GS::HashTable<API_Guid, const API_Property*> propertyMap;
    for (const API_Property& prop : fetchedProperties) {
        if (!propertyMap.ContainsKey (prop.definition.guid)) {
            propertyMap.Add (prop.definition.guid, &prop);
        }
    }

    GS::ObjectState propertyValuesForElement;
    const auto& propertyValues = propertyValuesForElement.AddList<GS::ObjectState> ("propertyValues");

    for (const GS::ObjectState& property : properties) {
        const GS::ObjectState* propertyId = property.Get ("propertyId");
        if (propertyId == nullptr) {
            propertyValues (CreateErrorResponse (APIERR_BADPARS, "The 'propertyId' field is missing"));
            continue;
        }

        const API_Guid propertyGuid = GetGuidFromObjectState (*propertyId);
        if (!propertyMap.ContainsKey (propertyGuid)) {
            propertyValues (CreateErrorResponse (APIERR_BADPROPERTY, "Property not found or invalid"));
            continue;
        }

        const API_Property& fetched = *propertyMap[propertyGuid];
        const GS::UniString dataType = GetPropertyDataTypeString (fetched.definition);
        if (dataType.IsEmpty ()) {
            propertyValues (CreateErrorResponse (APIERR_BADPROPERTY, "The type of the property has no typed form (for example a Guid value); GetPropertyValuesOfElements returns it as text."));
            continue;
        }

        GS::ObjectState propertyValue;
        propertyValue.Add ("type", dataType);

        if (fetched.status == API_Property_NotAvailable) {
            propertyValue.Add ("status", "notAvailable");
            propertyValues (GS::ObjectState ("propertyValue", propertyValue));
            continue;
        }
        if (fetched.status != API_Property_HasValue) {
            propertyValues (CreateErrorResponse (APIERR_BADPROPERTY, "The property could not be evaluated for the element."));
            continue;
        }

        if (fetched.value.variantStatus == API_VariantStatusUserUndefined) {
            propertyValue.Add ("status", "userUndefined");
        } else if (fetched.value.variantStatus == API_VariantStatusNormal) {
            propertyValue.Add ("status", "normal");
            const GS::UniString valueError = AddTypedPropertyValue (fetched, propertyValue);
            if (!valueError.IsEmpty ()) {
                propertyValues (CreateErrorResponse (APIERR_BADPROPERTY, valueError));
                continue;
            }
        } else {
            propertyValues (CreateErrorResponse (APIERR_BADPROPERTY, "The property has no valid value for the element."));
            continue;
        }

        GS::ObjectState item ("propertyValue", propertyValue);
        item.Add ("isDefault", fetched.isDefault);
        propertyValues (item);
    }

    return propertyValuesForElement;
}

GetTypedPropertyValuesOfElementsCommand::GetTypedPropertyValuesOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetTypedPropertyValuesOfElementsCommand::GetName () const
{
    return "GetTypedPropertyValuesOfElements";
}

GS::Optional<GS::UniString> GetTypedPropertyValuesOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            },
            "properties": {
                "$ref": "#/PropertyIds"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements",
            "properties"
        ]
    })";
}

GS::Optional<GS::UniString> GetTypedPropertyValuesOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyValuesForElements": {
                "type": "array",
                "description": "One item per given element, in their order: the values of the element's properties, or an error for an element that was not found.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/TypedPropertyValuesForElement"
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
            "propertyValuesForElements"
        ]
    })";
}

GS::ObjectState GetTypedPropertyValuesOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::Array<GS::ObjectState> properties;
    parameters.Get ("properties", properties);

    GS::ObjectState response;
    const auto& propertyValuesForElements = response.AddList<GS::ObjectState> ("propertyValuesForElements");

    const GS::Array<API_Guid> propertyGuids = GetPropertyGuids (properties);

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            propertyValuesForElements (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        const API_Guid elemGuid = GetGuidFromObjectState (*elementId);

        GS::Array<API_Property> fetchedProperties;
        const GSErrCode err = ACAPI_Element_GetPropertyValuesByGuid (elemGuid, propertyGuids, fetchedProperties);
        if (err != NoError) {
            propertyValuesForElements (CreateErrorResponse (err, "Failed to get property values for element"));
            continue;
        }

        propertyValuesForElements (CreateTypedPropertyValuesObjectState (properties, fetchedProperties));
    }

    return response;
}

// Element components (API_ElemComponentID): the building material skins or profile parts of an
// element. A component guid identifies the component only together with its element, so the
// JSON id always carries both: {elementComponentId: {elementId: {guid}, componentId: {guid}}}.

static GS::ObjectState CreateElementComponentIdObjectState (const API_ElemComponentID& elemComponent)
{
    GS::ObjectState elementComponentId;
    elementComponentId.Add ("elementId", CreateGuidObjectState (elemComponent.elemGuid));
    elementComponentId.Add ("componentId", CreateGuidObjectState (elemComponent.componentID.componentGuid));
    return GS::ObjectState ("elementComponentId", elementComponentId);
}

// ACAPI_Element_GetComponents crashes Archicad for some 2D and annotation elements (Dimension,
// LevelDimension, Hatch, RailingNode on AC29), so it is called only for the model element types
// known to answer it.
static bool ElementTypeCanHaveComponents (API_ElemTypeID typeID)
{
    switch (typeID) {
        case API_WallID:
        case API_ColumnID:
        case API_BeamID:
        case API_WindowID:
        case API_DoorID:
        case API_ObjectID:
        case API_LampID:
        case API_SlabID:
        case API_RoofID:
        case API_ShellID:
        case API_MeshID:
        case API_ZoneID:
        case API_MorphID:
        case API_CurtainWallID:
        case API_CurtainWallSegmentID:
        case API_CurtainWallFrameID:
        case API_CurtainWallPanelID:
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
        case API_RailingSegmentID:
            return true;
        default:
            return false;
    }
}

// On an element that does not exist or whose type has no components sets error and returns false.
static bool CheckElementCanHaveComponents (const API_Guid& elemGuid, GS::ObjectState& error)
{
    API_Elem_Head header = {};
    if (!LoadElementHeaderByGuid (elemGuid, header)) {
        error = CreateErrorResponse (APIERR_BADID, "Failed to find the element");
        return false;
    }

    const API_ElemTypeID typeID = GetElemTypeId (header);
    if (!ElementTypeCanHaveComponents (typeID)) {
        error = CreateErrorResponse (APIERR_BADPARS, "Element type '" + GetElementTypeNonLocalizedName (typeID) + "' has no components");
        return false;
    }

    return true;
}

// Reads an ElementComponentIdArrayItem; on a missing field or an element without components
// sets error and returns false.
static bool GetElemComponentIDFromObjectState (const GS::ObjectState& item, API_ElemComponentID& elemComponent, GS::ObjectState& error)
{
    const GS::ObjectState* elementComponentId = item.Get ("elementComponentId");
    if (elementComponentId == nullptr) {
        error = CreateErrorResponse (APIERR_BADPARS, "elementComponentId is missing");
        return false;
    }

    const GS::ObjectState* elementId = elementComponentId->Get ("elementId");
    if (elementId == nullptr) {
        error = CreateErrorResponse (APIERR_BADPARS, "elementComponentId/elementId is missing");
        return false;
    }

    const GS::ObjectState* componentId = elementComponentId->Get ("componentId");
    if (componentId == nullptr) {
        error = CreateErrorResponse (APIERR_BADPARS, "elementComponentId/componentId is missing");
        return false;
    }

    elemComponent.elemGuid = GetGuidFromObjectState (*elementId);
    elemComponent.componentID.componentGuid = GetGuidFromObjectState (*componentId);
    return CheckElementCanHaveComponents (elemComponent.elemGuid, error);
}

GetComponentsOfElementsCommand::GetComponentsOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetComponentsOfElementsCommand::GetName () const
{
    return "GetComponentsOfElements";
}

GS::Optional<GS::UniString> GetComponentsOfElementsCommand::GetInputParametersSchema () const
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

GS::Optional<GS::UniString> GetComponentsOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "componentsOfElements": {
                "$ref": "#/ElementComponentsOrErrorArray",
                "description": "The components of each element, in the order of the given elements. Each component id carries the element id too, so the items can be passed on to GetPropertyValuesOfElementComponents as they are."
            }
        },
        "additionalProperties": false,
        "required": [
            "componentsOfElements"
        ]
    })";
}

GS::ObjectState GetComponentsOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& componentsOfElements = response.AddList<GS::ObjectState> ("componentsOfElements");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            componentsOfElements (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        const API_Guid elemGuid = GetGuidFromObjectState (*elementId);
        GS::ObjectState error;
        if (!CheckElementCanHaveComponents (elemGuid, error)) {
            componentsOfElements (error);
            continue;
        }

        GS::Array<API_ElemComponentID> elemComponents;
        const GSErrCode err = ACAPI_Element_GetComponents (elemGuid, elemComponents);
        if (err != NoError) {
            componentsOfElements (CreateErrorResponse (err, "Failed to get the components of the element"));
            continue;
        }

        GS::ObjectState componentsOfElement;
        const auto& elementComponents = componentsOfElement.AddList<GS::ObjectState> ("elementComponents");
        for (const API_ElemComponentID& elemComponent : elemComponents) {
            elementComponents (CreateElementComponentIdObjectState (elemComponent));
        }

        componentsOfElements (componentsOfElement);
    }

    return response;
}

GetPropertyDefinitionsOfElementComponentsCommand::GetPropertyDefinitionsOfElementComponentsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetPropertyDefinitionsOfElementComponentsCommand::GetName () const
{
    return "GetPropertyDefinitionsOfElementComponents";
}

GS::Optional<GS::UniString> GetPropertyDefinitionsOfElementComponentsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementComponents": {
                "$ref": "#/ElementComponents"
            },
            "filter": {
                "type": "string",
                "description": "Which property definitions to return: the user defined (Custom) ones, the built-in ones, or all. The default is All.",
                "enum": [
                    "UserDefined",
                    "BuiltIn",
                    "All"
                ]
            }
        },
        "additionalProperties": false,
        "required": [
            "elementComponents"
        ]
    })";
}

GS::Optional<GS::UniString> GetPropertyDefinitionsOfElementComponentsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyDefinitionsOfElementComponents": {
                "type": "array",
                "description": "The property definitions available on each element component, in the order of the given element components. GetAllProperties returns the full details of a property.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/ComponentPropertyDefinitions"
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
            "propertyDefinitionsOfElementComponents"
        ]
    })";
}

GS::ObjectState GetPropertyDefinitionsOfElementComponentsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elementComponents;
    parameters.Get ("elementComponents", elementComponents);

    GS::UniString filterStr = "All";
    parameters.Get ("filter", filterStr);

    // Before AC28 the API splits the built-in properties into two filters (FundamentalBuiltIn and
    // UserLevelBuiltIn); since AC28 there is a single BuiltIn filter. To return the same on every
    // version, BuiltIn requests all definitions before AC28 and drops the user defined (Custom) ones.
    API_PropertyDefinitionFilter filter = API_PropertyDefinitionFilter_All;
    bool skipCustomDefinitions = false;
    if (filterStr == "UserDefined") {
        filter = API_PropertyDefinitionFilter_UserDefined;
    } else if (filterStr == "BuiltIn") {
#ifdef ServerMainVers_2800
        filter = API_PropertyDefinitionFilter_BuiltIn;
#else
        skipCustomDefinitions = true;
#endif
    }

    GS::ObjectState response;
    const auto& propertyDefinitionsOfElementComponents = response.AddList<GS::ObjectState> ("propertyDefinitionsOfElementComponents");

    for (const GS::ObjectState& item : elementComponents) {
        API_ElemComponentID elemComponent = {};
        GS::ObjectState error;
        if (!GetElemComponentIDFromObjectState (item, elemComponent, error)) {
            propertyDefinitionsOfElementComponents (error);
            continue;
        }

        GS::Array<API_PropertyDefinition> definitions;
        const GSErrCode err = TAPIR_ElemComponent_GetPropertyDefinitions (elemComponent, filter, definitions);
        if (err != NoError) {
            propertyDefinitionsOfElementComponents (CreateErrorResponse (err, "Failed to get the property definitions of the element component"));
            continue;
        }

        GS::ObjectState propertyDefinitionsOfElementComponent;
        const auto& propertyDefinitions = propertyDefinitionsOfElementComponent.AddList<GS::ObjectState> ("propertyDefinitions");
        for (const API_PropertyDefinition& definition : definitions) {
            if (skipCustomDefinitions && definition.definitionType == API_PropertyCustomDefinitionType) {
                continue;
            }
            GS::ObjectState propertyDefinition;
            propertyDefinition.Add ("propertyId", CreateGuidObjectState (definition.guid));
            propertyDefinition.Add ("propertyName", definition.name);
            propertyDefinition.Add ("propertyType", GetPropertyTypeString (definition.definitionType));
            propertyDefinitions (propertyDefinition);
        }

        propertyDefinitionsOfElementComponents (propertyDefinitionsOfElementComponent);
    }

    return response;
}

GetPropertyValuesOfElementComponentsCommand::GetPropertyValuesOfElementComponentsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetPropertyValuesOfElementComponentsCommand::GetName () const
{
    return "GetPropertyValuesOfElementComponents";
}

GS::Optional<GS::UniString> GetPropertyValuesOfElementComponentsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementComponents": {
                "$ref": "#/ElementComponents"
            },
            "properties": {
                "$ref": "#/PropertyIds"
            }
        },
        "additionalProperties": false,
        "required": [
            "elementComponents",
            "properties"
        ]
    })";
}

GS::Optional<GS::UniString> GetPropertyValuesOfElementComponentsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyValuesForElementComponents": {
                "$ref": "#/PropertyValuesOrErrorArray",
                "description": "The order of the outer list is that of the given element components. The order of the inner lists are that of the given properties. The items have the shape of GetPropertyValuesOfElements."
            }
        },
        "additionalProperties": false,
        "required": [
            "propertyValuesForElementComponents"
        ]
    })";
}

GS::ObjectState GetPropertyValuesOfElementComponentsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elementComponents;
    parameters.Get ("elementComponents", elementComponents);

    GS::Array<GS::ObjectState> properties;
    parameters.Get ("properties", properties);

    GS::ObjectState response;
    const auto& propertyValuesForElementComponents = response.AddList<GS::ObjectState> ("propertyValuesForElementComponents");

    const GS::Array<API_Guid> propertyGuids = GetPropertyGuids (properties);

    for (const GS::ObjectState& item : elementComponents) {
        API_ElemComponentID elemComponent = {};
        GS::ObjectState error;
        if (!GetElemComponentIDFromObjectState (item, elemComponent, error)) {
            propertyValuesForElementComponents (error);
            continue;
        }

        GS::Array<API_Property> fetchedProperties;
        const GSErrCode err = TAPIR_ElemComponent_GetPropertyValuesByGuid (elemComponent, propertyGuids, fetchedProperties);
        if (err != NoError) {
            propertyValuesForElementComponents (CreateErrorResponse (err, "Failed to get property values for element component"));
            continue;
        }

        propertyValuesForElementComponents (CreatePropertyValuesObjectState (properties, fetchedProperties));
    }

    return response;
}

// Build a temporary value; a bad item leaves the property unchanged.
static GSErrCode SetNumericListPropertyValueFromString (const GS::UniString& text, API_Property& property)
{
    const std::string input = text.ToCStr ().Get ();
    if (input.find_first_not_of (" +-0123456789.eE;\t\r\n\f\v") != std::string::npos) {
        return APIERR_BADPARS;
    }
    std::istringstream numbers (input);
    numbers.imbue (std::locale::classic ());
    API_PropertyValue value;
    numbers >> std::ws;
    while (!numbers.eof ()) {
        API_Variant item;
        item.type = property.definition.valueType;
        if (item.type == API_PropertyIntegerValueType) {
            if (!(numbers >> item.intValue)) {
                return APIERR_BADPARS;
            }
        } else if (!(numbers >> item.doubleValue) || !std::isfinite (item.doubleValue)) {
            return APIERR_BADPARS;
        }
        value.listVariant.variants.Push (item);
        numbers >> std::ws;
        if (numbers.eof ()) {
            break;
        }
        if (numbers.get () != ';' || (numbers >> std::ws).eof ()) {
            return APIERR_BADPARS;
        }
    }
    property.value = value;
    property.isDefault = false;
    property.status = API_Property_HasValue;
    return NoError;
}

namespace {

// One item of SetPropertyValuesOfElements or SetPropertyValuesOfAttributes.
struct PropertyValueItem {
    UIndex        resultIndex;
    API_Guid      propertyGuid;
    GS::UniString value;
    GS::UniString valueStatus;
};

GS::Array<API_Guid> GetPropertyGuids (const GS::Array<PropertyValueItem>& items)
{
    GS::Array<API_Guid> propertyGuids (items.GetSize ());
    for (const PropertyValueItem& item : items) {
        propertyGuids.Push (item.propertyGuid);
    }
    return propertyGuids;
}

const API_Property* FindPropertyValue (const GS::Array<API_Property>& propertyValues, const API_Guid& propertyGuid)
{
    for (const API_Property& propertyValue : propertyValues) {
        if (propertyValue.definition.guid == propertyGuid) {
            return &propertyValue;
        }
    }
    return nullptr;
}

}

SetPropertyValuesOfElementsCommand::SetPropertyValuesOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetPropertyValuesOfElementsCommand::GetName () const
{
    return "SetPropertyValuesOfElements";
}

GS::Optional<GS::UniString> SetPropertyValuesOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementPropertyValues": {
                "$ref": "#/ElementPropertyValues",
                "description": "A single real value accepts '.' or ',' as the decimal separator, so the value strings GetPropertyValuesOfElements returns can be written back: when both appear the last one is the decimal separator, a separator that appears more than once groups thousands, and a single separator is the decimal one. Unitless real and integer lists accept semicolon-separated numbers; an empty string sets an empty list. Invalid items reject the entire property write. When a property is given more than once for the same element, the values are written in the order they are given, so the last one that can be written is kept."
            },
            "dryRun": {
                "$ref": "#/DryRun"
            }
        },
        "additionalProperties": false,
        "required": [
            "elementPropertyValues"
        ]
    })";
}

GS::Optional<GS::UniString> SetPropertyValuesOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "dryRun": {
                "$ref": "#/DryRunFlag"
            },
            "executionResults": {
                "$ref": "#/ChangeExecutionResults",
                "description": "One result for each item of elementPropertyValues, in the order of the input. On a dry run an item that passes every check made before writing (the property values of the element can be read, the value is editable for the element and converts to the property's type) gets wouldChange: oldValue is the element's value now as GetPropertyValuesOfElements gives it (left out when the property is not available or not evaluated for the element), newValue the value that would be written in the same format (left out for valueStatus Default). Archicad can still refuse a value that passes them."
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

// Archicad answers NoError for some built-in properties and keeps the old value, e.g. for the Element ID of an
// Electrical Device in Archicad 30. So a built-in single text (the only values that read back exactly as they were
// written) is read back after the write; false when Archicad shows another text than the one written.
static bool IsBuiltInTextKept (const API_Guid& elemGuid, const API_Property& written)
{
    const API_PropertyDefinition& definition = written.definition;
    if (definition.definitionType == API_PropertyCustomDefinitionType || definition.valueType != API_PropertyStringValueType ||
        definition.collectionType != API_PropertySingleCollectionType || written.isDefault ||
        written.value.variantStatus != API_VariantStatusNormal) {
        return true;
    }
    GS::Array<API_Property> stored;
    if (ACAPI_Element_GetPropertyValuesByGuid (elemGuid, { definition.guid }, stored) != NoError || stored.GetSize () != 1 ||
        stored[0].status != API_Property_HasValue) {
        return true;    // not readable: no proof that it was not kept
    }
    return stored[0].value.singleVariant.variant.uniStringValue == written.value.singleVariant.variant.uniStringValue;
}

static GS::ObjectState CreateSetPropertyResult (const API_Guid& elemGuid, const API_Property& written)
{
    return IsBuiltInTextKept (elemGuid, written)
        ? CreateSuccessfulExecutionResult ()
        : CreateFailedExecutionResult (APIERR_REFUSEDPAR, "Archicad did not keep the new value of the property for this element");
}

GS::ObjectState SetPropertyValuesOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elementPropertyValues;
    parameters.Get ("elementPropertyValues", elementPropertyValues);
    const bool dryRun = IsDryRun (parameters);

    GS::ObjectState response;
    AddDryRunField (response, dryRun);
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    GS::Array<GS::ObjectState> results (elementPropertyValues.GetSize ());
    // The values are written together per element, in the order they are given, so of a
    // property given twice for the same element the last value that can be written is kept.
    GS::HashTable<API_Guid, GS::Array<PropertyValueItem>> valuesOfElements;

    PropertyConversionUtils conversionUtils;

    for (const GS::ObjectState& elementPropertyValue : elementPropertyValues) {
        const GS::ObjectState* elementId = elementPropertyValue.Get ("elementId");
        if (elementId == nullptr) {
            results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        const GS::ObjectState* propertyId = elementPropertyValue.Get ("propertyId");
        if (propertyId == nullptr) {
            results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "propertyId is missing"));
            continue;
        }

        // Default and UserUndefined need no propertyValue; Value (the default) sets it.
        GS::UniString valueStatus ("Value");
        elementPropertyValue.Get ("valueStatus", valueStatus);
        if (valueStatus != "Value" && valueStatus != "Default" && valueStatus != "UserUndefined") {
            results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "valueStatus must be Value, Default or UserUndefined"));
            continue;
        }

        GS::UniString propertyValueDisplayString;
        if (valueStatus == "Value") {
            const GS::ObjectState* propertyValue = elementPropertyValue.Get ("propertyValue");
            if (propertyValue == nullptr) {
                results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "propertyValue is missing"));
                continue;
            }

            if (!propertyValue->Get ("value", propertyValueDisplayString)) {
                results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "value is missing from propertyValue"));
                continue;
            }
        }

        GS::Array<PropertyValueItem>* valuesOfElement;
        valuesOfElements.Add (GetGuidFromObjectState (*elementId), {}, &valuesOfElement);
        valuesOfElement->Push ({ results.GetSize (), GetGuidFromObjectState (*propertyId), propertyValueDisplayString, valueStatus });
        results.PushNew ();
    }

    // A property value change may leave the element's modification stamp as it was, so the
    // elements with a value set are marked changed for the notification clients.
    ElementChangeReporter changeReporter;
    for (const auto& kv : valuesOfElements) {
#ifdef ServerMainVers_2800
        changeReporter.Add (kv.key);
#else
        changeReporter.Add (*kv.key);
#endif
    }

    CommandProgress progress ("Setting property values", static_cast<UInt32> (valuesOfElements.GetSize ()));
    UInt32 done = 0;
    // On a dry run the same checks and conversions are made, outside an undo scope, and each value
    // that would be written is reported with the element's value now instead of being written.
    CallUndoableCommandOrDryRun (dryRun, "SetPropertyValuesOfElementsCommand", [&]() -> GSErrCode {
        for (const auto& kv : valuesOfElements) {
            if (!progress.Step (done++)) {
                return APIERR_CANCEL;
            }
#ifdef ServerMainVers_2800
            const API_Guid& elemGuid = kv.key;
            const GS::Array<PropertyValueItem>& items = kv.value;
#else
            const API_Guid& elemGuid = *kv.key;
            const GS::Array<PropertyValueItem>& items = *kv.value;
#endif

            GS::Array<API_Property> propertyValues;
            const GSErrCode getErr = ACAPI_Element_GetPropertyValuesByGuid (elemGuid, GetPropertyGuids (items), propertyValues);
            if (getErr != NoError) {
                for (const PropertyValueItem& item : items) {
                    results[item.resultIndex] = CreateFailedExecutionResult (getErr, "Failed to get property values for element");
                }
                continue;
            }

            // The values that passed the checks and the conversion, written together below,
            // and the index of each one's execution result.
            GS::Array<API_Property> propertiesToSet;
            GS::Array<UIndex> propertiesToSetResultIndices;

            for (const PropertyValueItem& item : items) {
                auto& result = results[item.resultIndex];

                const API_Property* currentValue = FindPropertyValue (propertyValues, item.propertyGuid);
                if (currentValue == nullptr) {
                    result = CreateFailedExecutionResult (APIERR_BADPROPERTY, "The property is not available for the element");
                    continue;
                }
                API_Property propertyValue = *currentValue;

                const API_PropertyDefinition& definition = propertyValue.definition;
                if (!ACAPI_Element_IsPropertyDefinitionValueEditable (elemGuid, definition.guid)) {
                    result = CreateFailedExecutionResult (APIERR_READONLY, "Property value is read-only for element");
                    continue;
                }

                // The element's value now, as GetPropertyValuesOfElements gives it, read before it is changed below.
                GS::ObjectState wouldChange;
                if (dryRun && propertyValue.status != API_Property_NotAvailable && propertyValue.status != API_Property_NotEvaluated) {
                    GS::UniString oldValueString;
                    if (GetPropertyValueString (propertyValue, oldValueString) == NoError) {
                        wouldChange.Add ("oldValue", oldValueString);
                    }
                }

                const bool isNumericList = definition.collectionType == API_PropertyListCollectionType &&
                    definition.measureType == API_PropertyDefaultMeasureType &&
                    (definition.valueType == API_PropertyRealValueType || definition.valueType == API_PropertyIntegerValueType);
                GSErrCode err = NoError;
                if (item.valueStatus == "Default") {
                    // The element's own value is removed, so the property shows its default value (or expression) again.
                    propertyValue.isDefault = true;
                } else if (item.valueStatus == "UserUndefined") {
                    propertyValue.isDefault = false;
                    propertyValue.value.variantStatus = API_VariantStatusUserUndefined;
                } else if (isNumericList) {
                    err = SetNumericListPropertyValueFromString (item.value, propertyValue);
                } else {
                    err = SetPropertyValueFromText (item.value, conversionUtils, &propertyValue);
                }

                if (err != NoError) {
                    result = CreateFailedExecutionResult (err, "Failed to set property value for element");
                    continue;
                }

                if (dryRun) {
                    // A value set back to Default shows the default value or expression, which is
                    // only evaluated once written, so its newValue is left out.
                    GS::UniString newValueString;
                    if (item.valueStatus != "Default" && GetPropertyValueString (propertyValue, newValueString) == NoError) {
                        wouldChange.Add ("newValue", newValueString);
                    }
                    result = CreateWouldChangeExecutionResult (wouldChange);
                    continue;
                }

                propertiesToSet.Push (propertyValue);
                propertiesToSetResultIndices.Push (item.resultIndex);
            }

            if (propertiesToSet.IsEmpty ()) {
                continue;
            }

            // One call writes all values of the element; if it fails, the values are written
            // one by one, so each value gets its own error.
            if (propertiesToSet.GetSize () > 1 && ACAPI_Element_SetProperties (elemGuid, propertiesToSet) == NoError) {
                for (UIndex i = 0; i < propertiesToSet.GetSize (); ++i) {
                    // A value that a later one of the same property replaces is not looked for in the element.
                    bool replaced = false;
                    for (UIndex j = i + 1; j < propertiesToSet.GetSize () && !replaced; ++j) {
                        replaced = propertiesToSet[j].definition.guid == propertiesToSet[i].definition.guid;
                    }
                    results[propertiesToSetResultIndices[i]] = replaced
                        ? CreateSuccessfulExecutionResult ()
                        : CreateSetPropertyResult (elemGuid, propertiesToSet[i]);
                }
                changeReporter.MarkChanged (elemGuid);
                continue;
            }

            for (UIndex i = 0; i < propertiesToSet.GetSize (); ++i) {
                const GSErrCode err = ACAPI_Element_SetProperty (elemGuid, propertiesToSet[i]);
                if (err == NoError) {
                    changeReporter.MarkChanged (elemGuid);
                }
                results[propertiesToSetResultIndices[i]] = err == NoError
                    ? CreateSetPropertyResult (elemGuid, propertiesToSet[i])
                    : CreateFailedExecutionResult (err, "Failed to set property value for element");
            }
        }

        return NoError;
    });
    if (progress.IsCancelled ()) {
        return CreateCancelledErrorResponse (progress);
    }

    if (!dryRun) {
        changeReporter.Report ();
    }

    for (const GS::ObjectState& result : results) {
        executionResults (result);
    }

    return response;
}

static GS::ObjectState GetPropertyValuesWithStatusOfAttribute (const API_Attr_Head& attrHead, const GS::Array<GS::ObjectState>& properties, const GS::Array<API_PropertyDefinition>& definitions)
{
    if (attrHead.typeID == API_ZombieAttrID) {
        return CreateErrorResponse (APIERR_BADID, "Attribute not found");
    }

    GSErrCode err = NoError;
    GS::Array<API_Property> fetchedProperties;
    if (!definitions.IsEmpty ()) {
        err = ACAPI_Attribute_GetPropertyValues (attrHead, definitions, fetchedProperties);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to get property values for attribute");
        }
    }

    GS::HashTable<API_Guid, const API_Property*> propertyMap;
    for (const API_Property& prop : fetchedProperties) {
        if (!propertyMap.ContainsKey (prop.definition.guid)) {
            propertyMap.Add (prop.definition.guid, &prop);
        }
    }

    GS::ObjectState propertyValuesForAttribute;
    const auto& propertyValues = propertyValuesForAttribute.AddList<GS::ObjectState> ("propertyValues");

    for (const GS::ObjectState& property : properties) {
        const GS::ObjectState* propertyId = property.Get ("propertyId");
        if (propertyId == nullptr) {
            propertyValues (CreateErrorResponse (APIERR_BADPARS, "propertyId is missing"));
            continue;
        }

        const API_Guid propertyGuid = GetGuidFromObjectState (*propertyId);

        if (!propertyMap.ContainsKey (propertyGuid)) {
            propertyValues (CreateErrorResponse (APIERR_BADPROPERTY, "Property not found or invalid"));
            continue;
        }

        GS::ObjectState propertyValueWithStatus;
        propertyValueWithStatus.Add ("isAvailable", ACAPI_Attribute_IsPropertyDefinitionAvailable (attrHead, propertyGuid));
        propertyValueWithStatus.Add ("isEditable", ACAPI_Attribute_IsPropertyDefinitionValueEditable (attrHead, propertyGuid));
        propertyValueWithStatus.Add ("isVisible", ACAPI_Attribute_IsPropertyDefinitionVisible (attrHead, propertyGuid));

        API_Property propertyValue = *propertyMap[propertyGuid];
        if (propertyValue.status != API_Property_NotAvailable && propertyValue.status != API_Property_NotEvaluated) {
            GS::UniString propertyValueString;
            err = ACAPI_Property_GetPropertyValueString (propertyValue, &propertyValueString);

            if (err != NoError) {
                propertyValues (CreateErrorResponse (err, "Failed to get property value as string"));
                continue;
            }

            propertyValueWithStatus.Add ("propertyValue", GS::ObjectState ("value", propertyValueString));
        }

        propertyValues (propertyValueWithStatus);
    }

    return propertyValuesForAttribute;
}

SetPropertyValuesOfElementDefaultsCommand::SetPropertyValuesOfElementDefaultsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetPropertyValuesOfElementDefaultsCommand::GetName () const
{
    return "SetPropertyValuesOfElementDefaults";
}

GS::Optional<GS::UniString> SetPropertyValuesOfElementDefaultsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementDefaultPropertyValues": {
                "type": "array",
                "description": "The property values to set on the tool defaults (the settings new elements get) of element types.",
                "items": {
                    "type": "object",
                    "description": "A property value with the identifier of the property and the element type whose defaults own it.",
                    "properties": {
                        "elementType": {
                            "$ref": "#/ElementType"
                        },
                        "propertyId": {
                            "$ref": "#/PropertyId"
                        },
                        "propertyValue": {
                            "$ref": "#/PropertyValue"
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "elementType",
                        "propertyId",
                        "propertyValue"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "elementDefaultPropertyValues"
        ]
    })";
}

GS::Optional<GS::UniString> SetPropertyValuesOfElementDefaultsCommand::GetRawResponseSchema () const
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

// Archicad throws, instead of answering, for some built-in properties of some tool defaults (the
// Label default's arrow pen with a Section window active), and an exception that reaches Archicad's
// command loop ends Archicad. Turns it into APIERR_GENERAL.
template <typename ArchicadCall>
static GSErrCode CatchArchicadException (ArchicadCall&& archicadCall)
{
    try {
        return archicadCall ();
    } catch (...) {
        return APIERR_GENERAL;
    }
}

static const char* ToolDefaultPropertyThrewMessage = "Archicad failed to compute this property of the tool defaults.";

GS::ObjectState SetPropertyValuesOfElementDefaultsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elementDefaultPropertyValues;
    parameters.Get ("elementDefaultPropertyValues", elementDefaultPropertyValues);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    PropertyConversionUtils conversionUtils;

    ACAPI_CallUndoableCommand ("SetPropertyValuesOfElementDefaultsCommand", [&]() -> GSErrCode {
        for (const GS::ObjectState& elementDefaultPropertyValue : elementDefaultPropertyValues) {
            GS::UniString elementTypeStr;
            if (!elementDefaultPropertyValue.Get ("elementType", elementTypeStr)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementType is missing"));
                continue;
            }

            const API_ElemTypeID typeID = GetElementTypeFromNonLocalizedName (elementTypeStr);
            if (typeID == API_ZombieElemID) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS,
                    GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ())));
                continue;
            }

            const GS::ObjectState* propertyId = elementDefaultPropertyValue.Get ("propertyId");
            if (propertyId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "propertyId is missing"));
                continue;
            }

            const GS::ObjectState* propertyValue = elementDefaultPropertyValue.Get ("propertyValue");
            if (propertyValue == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "propertyValue is missing"));
                continue;
            }

            GS::UniString propertyValueDisplayString;
            if (!propertyValue->Get ("value", propertyValueDisplayString)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "value is missing from propertyValue"));
                continue;
            }

            API_PropertyDefinition definition;
            definition.guid = GetGuidFromObjectState (*propertyId);
            GSErrCode err = ACAPI_Property_GetPropertyDefinition (definition);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Property not found or invalid"));
                continue;
            }

            // The current value of the defaults carries the definition the string is
            // converted against, as the elements' setter reads the element's value first.
            GS::Array<API_PropertyDefinition> propertyDefinitions;
            propertyDefinitions.Push (definition);
            GS::Array<API_Property> propertyValues;
            err = CatchArchicadException ([&] { return TAPIR_Element_GetPropertyValuesOfDefaultElem (typeID, propertyDefinitions, propertyValues); });
            if (err == APIERR_GENERAL) {
                executionResults (CreateFailedExecutionResult (err, ToolDefaultPropertyThrewMessage));
                continue;
            }
            if (err != NoError || propertyValues.IsEmpty ()) {
                executionResults (CreateFailedExecutionResult (err != NoError ? err : APIERR_BADPROPERTY, "Failed to get property value for the element defaults"));
                continue;
            }

            API_Property& property = propertyValues[0];
            err = SetPropertyValueFromText (propertyValueDisplayString, conversionUtils, &property);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to set property value for the element defaults"));
                continue;
            }

            err = TAPIR_Element_SetPropertyOfDefaultElem (typeID, property);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to set property value for the element defaults"));
                continue;
            }

            executionResults (CreateSuccessfulExecutionResult ());
        }

        return NoError;
    });

    return response;
}

GetPropertyValuesOfAttributesCommand::GetPropertyValuesOfAttributesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetPropertyValuesOfAttributesCommand::GetName () const
{
    return "GetPropertyValuesOfAttributes";
}

GS::Optional<GS::UniString> GetPropertyValuesOfAttributesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "attributeIds": {
                "$ref": "#/AttributeIds"
            },
            "properties": {
                "$ref": "#/PropertyIds"
            },
            "includeStatus": {
                "type": "boolean",
                "description": "If true, each item also tells whether the property is available, editable and visible for the attribute, and a property without an available value is returned with its status and without a value instead of as an error. The default is false."
            }
        },
        "additionalProperties": false,
        "required": [
            "attributeIds",
            "properties"
        ]
    })";
}

GS::Optional<GS::UniString> GetPropertyValuesOfAttributesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyValuesForAttributes": {
                "type": "array",
                "description": "The order of the outer list is that of the given attributes. The order of the inner lists are that of the given properties.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/AttributePropertyValuesResult"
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
            "propertyValuesForAttributes"
        ]
    })";
}

GS::ObjectState GetPropertyValuesOfAttributesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> attributeIds;
    parameters.Get ("attributeIds", attributeIds);

    GS::Array<GS::ObjectState> properties;
    parameters.Get ("properties", properties);

    bool includeStatus = false;
    parameters.Get ("includeStatus", includeStatus);

    GS::ObjectState response;
    const auto& propertyValuesForAttributes = response.AddList<GS::ObjectState> ("propertyValuesForAttributes");

    GS::Array<API_PropertyDefinition> definitions;
    if (includeStatus) {
        GS::HashSet<API_Guid> definitionGuids;
        for (const GS::ObjectState& property : properties) {
            const GS::ObjectState* propertyId = property.Get ("propertyId");
            if (propertyId == nullptr) {
                continue;
            }

            API_PropertyDefinition definition = {};
            definition.guid = GetGuidFromObjectState (*propertyId);
            if (definitionGuids.Contains (definition.guid) || ACAPI_Property_GetPropertyDefinition (definition) != NoError) {
                continue;
            }

            definitionGuids.Add (definition.guid);
            definitions.Push (definition);
        }
    }

    for (const GS::ObjectState& attribute : attributeIds) {
        const GS::ObjectState* attributeId = attribute.Get ("attributeId");
        if (attributeId == nullptr) {
            propertyValuesForAttributes (CreateErrorResponse (APIERR_BADPARS, "attributeId is missing"));
            continue;
        }

        const API_Guid attGuid = GetGuidFromObjectState (*attributeId);

        if (includeStatus) {
            propertyValuesForAttributes (GetPropertyValuesWithStatusOfAttribute (GetAttributeHeadFromGuid (attGuid), properties, definitions));
            continue;
        }

        GS::ObjectState propertyValuesForAttribute;
        const auto& propertyValues = propertyValuesForAttribute.AddList<GS::ObjectState> ("propertyValues");

        for (const GS::ObjectState& property : properties) {
            const GS::ObjectState* propertyId = property.Get ("propertyId");
            if (propertyId == nullptr) {
                propertyValues (CreateErrorResponse (APIERR_BADPARS, "propertyId is missing"));
                continue;
            }

            const API_Guid propertyGuid = GetGuidFromObjectState (*propertyId);

            API_Property propertyValue;
            API_Attr_Head attrHead = GetAttributeHeadFromGuid (attGuid);
            GSErrCode err = ACAPI_Attribute_GetPropertyValue (attrHead, propertyGuid, propertyValue);

            if (err != NoError) {
                propertyValues (CreateErrorResponse (err, "Failed to get property value"));
                continue;
            }

            if (propertyValue.status == API_Property_NotAvailable || propertyValue.status == API_Property_NotEvaluated) {
                propertyValues (CreateErrorResponse (APIERR_BADPROPERTY, "Not available or not evaluated property"));
                continue;
            }

            GS::UniString propertyValueString;
            err = ACAPI_Property_GetPropertyValueString (propertyValue, &propertyValueString);

            if (err != NoError) {
                propertyValues (CreateErrorResponse (err, "Failed to get property value as string"));
                continue;
            }

            propertyValues (GS::ObjectState ("propertyValue", GS::ObjectState ("value", propertyValueString)));
        }

        propertyValuesForAttributes (propertyValuesForAttribute);
    }

    return response;
}

SetPropertyValuesOfAttributesCommand::SetPropertyValuesOfAttributesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetPropertyValuesOfAttributesCommand::GetName () const
{
    return "SetPropertyValuesOfAttributes";
}

GS::Optional<GS::UniString> SetPropertyValuesOfAttributesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "attributePropertyValues": {
                "$ref": "#/AttributePropertyValues",
                "description": "When a property is given more than once for the same attribute, the values are written in the order they are given, so the last one that can be written is kept."
            }
        },
        "additionalProperties": false,
        "required": [
            "attributePropertyValues"
        ]
    })";
}

GS::Optional<GS::UniString> SetPropertyValuesOfAttributesCommand::GetRawResponseSchema () const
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

GS::ObjectState SetPropertyValuesOfAttributesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> attributePropertyValues;
    parameters.Get ("attributePropertyValues", attributePropertyValues);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    GS::Array<GS::ObjectState> results (attributePropertyValues.GetSize ());
    // Written in the order they are given, so of a property given twice for the same
    // attribute the last value that can be written is kept.
    GS::HashTable<API_Guid, GS::Array<PropertyValueItem>> valuesOfAttributes;

    PropertyConversionUtils conversionUtils;

    for (const GS::ObjectState& attributePropertyValue : attributePropertyValues) {
        const GS::ObjectState* attributeId = attributePropertyValue.Get ("attributeId");
        if (attributeId == nullptr) {
            results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "attributeId is missing"));
            continue;
        }

        const GS::ObjectState* propertyId = attributePropertyValue.Get ("propertyId");
        if (propertyId == nullptr) {
            results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "propertyId is missing"));
            continue;
        }

        const GS::ObjectState* propertyValue = attributePropertyValue.Get ("propertyValue");
        if (propertyValue == nullptr) {
            results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "propertyValue is missing"));
            continue;
        }

        GS::UniString propertyValueDisplayString;
        if (!propertyValue->Get ("value", propertyValueDisplayString)) {
            results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "value is missing from propertyValue"));
            continue;
        }

        GS::Array<PropertyValueItem>* valuesOfAttribute;
        valuesOfAttributes.Add (GetGuidFromObjectState (*attributeId), {}, &valuesOfAttribute);
        valuesOfAttribute->Push ({ results.GetSize (), GetGuidFromObjectState (*propertyId), propertyValueDisplayString, "Value" });
        results.Push (CreateFailedExecutionResult (APIERR_BADPROPERTY, "The property is not available for the attribute"));
    }

    CallUndoableCommand ("SetPropertyValuesOfAttributesCommand", [&]() -> GSErrCode {
        for (const auto& kv : valuesOfAttributes) {
#ifdef ServerMainVers_2800
            const API_Guid& attGuid = kv.key;
            const GS::Array<PropertyValueItem>& items = kv.value;
#else
            const API_Guid& attGuid = *kv.key;
            const GS::Array<PropertyValueItem>& items = *kv.value;
#endif

            const API_Attr_Head attrHead = GetAttributeHeadFromGuid (attGuid);
            if (attrHead.typeID == API_ZombieAttrID) {
                for (const PropertyValueItem& item : items) {
                    results[item.resultIndex] = CreateFailedExecutionResult (APIERR_BADID, "Attribute not found");
                }
                continue;
            }

            GS::Array<API_Property> propertyValues;
            const GSErrCode getErr = ACAPI_Attribute_GetPropertyValuesByGuid (attrHead, GetPropertyGuids (items), propertyValues);
            if (getErr != NoError) {
                for (const PropertyValueItem& item : items) {
                    results[item.resultIndex] = CreateFailedExecutionResult (getErr, "Failed to get property values for attribute");
                }
                continue;
            }

            for (const PropertyValueItem& item : items) {
                const API_Property* currentValue = FindPropertyValue (propertyValues, item.propertyGuid);
                if (currentValue == nullptr || currentValue->status == API_Property_NotAvailable) {
                    continue;
                }

                API_Property propertyValue = *currentValue;
                GS::ObjectState& result = results[item.resultIndex];
                GSErrCode err = SetPropertyValueFromText (item.value, conversionUtils, &propertyValue);
                if (err != NoError) {
                    result = CreateFailedExecutionResult (err, "Failed to set property value for attribute");
                    continue;
                }

                err = ACAPI_Attribute_SetProperty (attrHead, propertyValue);
                if (err != NoError) {
                    result = CreateFailedExecutionResult (err, "Failed to set property value for attribute");
                    continue;
                }

                result = CreateSuccessfulExecutionResult ();
            }
        }

        return NoError;
    });

    for (const GS::ObjectState& result : results) {
        executionResults (result);
    }

    return response;
}

SetBuiltInPropertyValuesOfAttributesCommand::SetBuiltInPropertyValuesOfAttributesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetBuiltInPropertyValuesOfAttributesCommand::GetName () const
{
    return "SetBuiltInPropertyValuesOfAttributes";
}

GS::Optional<GS::UniString> SetBuiltInPropertyValuesOfAttributesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "attributes": {
                "type": "array",
                "description": "The attributes and the built-in property values to set on each.",
                "items": {
                    "$ref": "#/AttributeBuiltInPropertyValues"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "attributes"
        ]
    })";
}

GS::Optional<GS::UniString> SetBuiltInPropertyValuesOfAttributesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults",
                "description": "One result per given property value, attribute by attribute, in the order of the input. The values of one attribute are written together, so an error of that write is the result of each of them."
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState SetBuiltInPropertyValuesOfAttributesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    struct PropertyValueToSet {
        GSIndex resultIndex;
        API_Guid propertyGuid;
        GS::UniString value;
    };

    struct AttributeToSet {
        API_Guid attributeGuid;
        GS::Array<PropertyValueToSet> values;
    };

    GS::Array<GS::ObjectState> attributes;
    parameters.Get ("attributes", attributes);

    GS::Array<GS::ObjectState> results;
    GS::Array<AttributeToSet> attributesToSet;

    for (const GS::ObjectState& attribute : attributes) {
        GS::Array<GS::ObjectState> properties;
        attribute.Get ("properties", properties);

        const GS::ObjectState* attributeId = attribute.Get ("attributeId");
        if (attributeId == nullptr) {
            for (UIndex i = 0; i < properties.GetSize (); ++i) {
                results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "attributeId is missing"));
            }
            continue;
        }

        AttributeToSet attributeToSet;
        attributeToSet.attributeGuid = GetGuidFromObjectState (*attributeId);
        GS::HashSet<API_Guid> propertyGuids;

        for (const GS::ObjectState& property : properties) {
            const GSIndex resultIndex = results.GetSize ();
            results.PushNew ();

            const GS::ObjectState* propertyId = property.Get ("propertyId");
            if (propertyId == nullptr) {
                results[resultIndex] = CreateFailedExecutionResult (APIERR_BADPARS, "propertyId is missing");
                continue;
            }

            const GS::ObjectState* propertyValue = property.Get ("propertyValue");
            GS::UniString value;
            if (propertyValue == nullptr || !propertyValue->Get ("value", value)) {
                results[resultIndex] = CreateFailedExecutionResult (APIERR_BADPARS, "value is missing from propertyValue");
                continue;
            }

            const API_Guid propertyGuid = GetGuidFromObjectState (*propertyId);
            if (propertyGuids.Contains (propertyGuid)) {
                results[resultIndex] = CreateFailedExecutionResult (APIERR_BADPARS, "The property is given more than once for this attribute");
                continue;
            }
            propertyGuids.Add (propertyGuid);

            const PropertyValueToSet valueToSet = { resultIndex, propertyGuid, value };
            attributeToSet.values.Push (valueToSet);
        }

        if (!attributeToSet.values.IsEmpty ()) {
            attributesToSet.Push (attributeToSet);
        }
    }

    PropertyConversionUtils conversionUtils;

    CallUndoableCommand ("SetBuiltInPropertyValuesOfAttributesCommand", [&]() -> GSErrCode {
        for (const AttributeToSet& attributeToSet : attributesToSet) {
            const auto setAllResults = [&] (const GSErrCode err, const GS::UniString& message) {
                for (const PropertyValueToSet& valueToSet : attributeToSet.values) {
                    results[valueToSet.resultIndex] = CreateFailedExecutionResult (err, message);
                }
            };

            API_Attr_Head attrHead = GetAttributeHeadFromGuid (attributeToSet.attributeGuid);
            if (attrHead.typeID == API_ZombieAttrID) {
                setAllResults (APIERR_BADID, "Attribute not found");
                continue;
            }

            GS::Array<API_Guid> propertyGuids;
            for (const PropertyValueToSet& valueToSet : attributeToSet.values) {
                propertyGuids.Push (valueToSet.propertyGuid);
            }

            GS::Array<API_Property> currentValues;
            const GSErrCode getErr = ACAPI_Attribute_GetPropertyValuesByGuid (attrHead, propertyGuids, currentValues);
            if (getErr != NoError) {
                setAllResults (getErr, "Failed to get property values for attribute");
                continue;
            }

            GS::HashTable<API_Guid, API_Property> currentValuesByGuid;
            for (const API_Property& currentValue : currentValues) {
                currentValuesByGuid.Put (currentValue.definition.guid, currentValue);
            }

            GS::Array<API_Property> propertiesToSet;
            GS::Array<GSIndex> setResultIndices;
            GS::Array<bool> setReadOnly;
            for (const PropertyValueToSet& valueToSet : attributeToSet.values) {
                auto& result = results[valueToSet.resultIndex];

                if (!currentValuesByGuid.ContainsKey (valueToSet.propertyGuid)) {
                    result = CreateFailedExecutionResult (APIERR_BADPROPERTY, "The property is not available for the attribute");
                    continue;
                }

                API_Property propertyValue = currentValuesByGuid[valueToSet.propertyGuid];
                if (propertyValue.definition.definitionType == API_PropertyCustomDefinitionType) {
                    result = CreateFailedExecutionResult (APIERR_BADPROPERTY, "Not a built-in property, use SetPropertyValuesOfAttributes for custom properties");
                    continue;
                }

                const GSErrCode err = SetPropertyValueFromText (valueToSet.value, conversionUtils, &propertyValue);
                if (err != NoError) {
                    result = CreateFailedExecutionResult (err, "Failed to convert the property value");
                    continue;
                }

                propertiesToSet.Push (propertyValue);
                setResultIndices.Push (valueToSet.resultIndex);
                setReadOnly.Push (!propertyValue.definition.canValueBeEditable);
            }

            if (propertiesToSet.IsEmpty ()) {
                continue;
            }

            const GSErrCode setErr = ACAPI_Attribute_SetProperties (attrHead, propertiesToSet);
            for (UIndex i = 0; i < setResultIndices.GetSize (); ++i) {
                // A built-in property Archicad defines as not editable (canValueBeEditable false, e.g. the
                // Description of a Building Material, #3957) is refused by ACAPI_Attribute_SetProperties:
                // say so, as the value is kept as it was.
                results[setResultIndices[i]] = setErr == NoError
                    ? CreateSuccessfulExecutionResult ()
                    : CreateFailedExecutionResult (setErr, setReadOnly[i]
                        ? "Archicad refused the value: this built-in property is read-only (its definition is not editable), so the attribute keeps its value"
                        : "Failed to set the built-in property values of the attribute");
            }
        }

        return NoError;
    });

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    for (const GS::ObjectState& result : results) {
        executionResults (result);
    }

    return response;
}

SetPropertyValueOfAttributesCommand::SetPropertyValueOfAttributesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetPropertyValueOfAttributesCommand::GetName () const
{
    return "SetPropertyValueOfAttributes";
}

GS::Optional<GS::UniString> SetPropertyValueOfAttributesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyId": {
                "$ref": "#/PropertyId"
            },
            "propertyValue": {
                "$ref": "#/PropertyValue"
            },
            "attributeIds": {
                "$ref": "#/AttributeIds",
                "description": "The attributes to set the value on. The property must be available for every one of them."
            }
        },
        "additionalProperties": false,
        "required": [
            "propertyId",
            "propertyValue",
            "attributeIds"
        ]
    })";
}

GS::Optional<GS::UniString> SetPropertyValueOfAttributesCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState SetPropertyValueOfAttributesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> attributeIds;
    parameters.Get ("attributeIds", attributeIds);

    GS::Array<API_Attr_Head> attrHeads;
    for (const GS::ObjectState& attribute : attributeIds) {
        const GS::ObjectState* attributeId = attribute.Get ("attributeId");
        if (attributeId == nullptr) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "attributeId is missing");
        }

        const API_Attr_Head attrHead = GetAttributeHeadFromGuid (GetGuidFromObjectState (*attributeId));
        if (attrHead.typeID == API_ZombieAttrID) {
            return CreateFailedExecutionResult (APIERR_BADID, "Attribute not found");
        }
        attrHeads.Push (attrHead);
    }
    if (attrHeads.IsEmpty ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "attributeIds is empty");
    }

    const GS::ObjectState* propertyId = parameters.Get ("propertyId");
    if (propertyId == nullptr) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "propertyId is missing");
    }

    const GS::ObjectState* propertyValue = parameters.Get ("propertyValue");
    GS::UniString propertyValueDisplayString;
    if (propertyValue == nullptr || !propertyValue->Get ("value", propertyValueDisplayString)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "value is missing from propertyValue");
    }

    API_PropertyDefinition definition;
    definition.guid = GetGuidFromObjectState (*propertyId);
    GSErrCode err = ACAPI_Property_GetPropertyDefinition (definition);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "property not found");
    }

    API_Property property;
    property.definition = definition;
    property.isDefault = false;
    property.status = API_Property_HasValue;
    property.value.variantStatus = API_VariantStatusNormal;

    PropertyConversionUtils conversionUtils;
    err = SetPropertyValueFromText (propertyValueDisplayString, conversionUtils, &property);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "the value cannot be converted to the type of the property");
    }

    err = CallUndoableCommand ("SetPropertyValueOfAttributesCommand", [&]() -> GSErrCode {
#ifdef ServerMainVers_2700
        return ACAPI_Attribute_ModifyPropertyValue (property, attrHeads);
#else
        return ACAPI_AttributeList_ModifyPropertyValue (property, attrHeads);
#endif
    });

    return err == NoError
        ? CreateSuccessfulExecutionResult ()
        : CreateFailedExecutionResult (err, "Failed to set the property value, no attribute was changed. The property may not be available for every given attribute.");
}

GetPropertyDefinitionsOfAttributesCommand::GetPropertyDefinitionsOfAttributesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetPropertyDefinitionsOfAttributesCommand::GetName () const
{
    return "GetPropertyDefinitionsOfAttributes";
}

GS::Optional<GS::UniString> GetPropertyDefinitionsOfAttributesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "attributeIds": {
                "$ref": "#/AttributeIds"
            },
            "filter": {
                "$ref": "#/AttributePropertyDefinitionFilter",
                "description": "The default is UserDefined."
            }
        },
        "additionalProperties": false,
        "required": [
            "attributeIds"
        ]
    })";
}

GS::Optional<GS::UniString> GetPropertyDefinitionsOfAttributesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyDefinitionsOfAttributes": {
                "type": "array",
                "description": "The property definitions of each attribute, in the order of the given attributes.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/AttributePropertyIds"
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
            "propertyDefinitionsOfAttributes"
        ]
    })";
}

GS::ObjectState GetPropertyDefinitionsOfAttributesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> attributeIds;
    parameters.Get ("attributeIds", attributeIds);

    GS::UniString filterStr = "UserDefined";
    parameters.Get ("filter", filterStr);

    API_PropertyDefinitionFilter filter = API_PropertyDefinitionFilter_UserDefined;
    if (filterStr == "FundamentalBuiltIn") {
#ifdef ServerMainVers_2800
        filter = API_PropertyDefinitionFilter_BuiltIn;
#else
        filter = API_PropertyDefinitionFilter_FundamentalBuiltIn;
#endif
    } else if (filterStr == "All") {
        filter = API_PropertyDefinitionFilter_All;
    }

    GS::ObjectState response;
    const auto& propertyDefinitionsOfAttributes = response.AddList<GS::ObjectState> ("propertyDefinitionsOfAttributes");

    for (const GS::ObjectState& attribute : attributeIds) {
        const GS::ObjectState* attributeId = attribute.Get ("attributeId");
        if (attributeId == nullptr) {
            propertyDefinitionsOfAttributes (CreateErrorResponse (APIERR_BADPARS, "attributeId is missing"));
            continue;
        }

        const API_Attr_Head attrHead = GetAttributeHeadFromGuid (GetGuidFromObjectState (*attributeId));
        if (attrHead.typeID == API_ZombieAttrID) {
            propertyDefinitionsOfAttributes (CreateErrorResponse (APIERR_BADID, "Attribute not found"));
            continue;
        }

        GS::Array<API_PropertyDefinition> definitions;
        const GSErrCode err = ACAPI_Attribute_GetPropertyDefinitions (attrHead, filter, definitions);
        if (err != NoError) {
            propertyDefinitionsOfAttributes (CreateErrorResponse (err, "Failed to get the property definitions of the attribute"));
            continue;
        }

        GS::ObjectState propertyDefinitionsOfAttribute;
        const auto& propertyIds = propertyDefinitionsOfAttribute.AddList<GS::ObjectState> ("propertyIds");
        for (const API_PropertyDefinition& definition : definitions) {
            propertyIds (GS::ObjectState ("propertyId", CreateGuidObjectState (definition.guid)));
        }

        propertyDefinitionsOfAttributes (propertyDefinitionsOfAttribute);
    }

    return response;
}

GetPropertiesOfToolDefaultsCommand::GetPropertiesOfToolDefaultsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetPropertiesOfToolDefaultsCommand::GetName () const
{
    return "GetPropertiesOfToolDefaults";
}

GS::Optional<GS::UniString> GetPropertiesOfToolDefaultsCommand::GetInputParametersSchema () const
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
            "filter": {
                "$ref": "#/ToolDefaultPropertyFilter"
            },
            "includeValues": {
                "type": "boolean",
                "description": "Adds the value of each property in the tool default (propertyValue), or an error in its place when it has none. Default is false."
            }
        },
        "additionalProperties": false,
        "required": [
            "elementTypes"
        ]
    })";
}

GS::Optional<GS::UniString> GetPropertiesOfToolDefaultsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertiesOfToolDefaults": {
                "type": "array",
                "description": "The properties of the tool defaults of each element type, in the order of the given element types. Invalid element types are represented by error objects.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/ToolDefaultProperties"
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
            "propertiesOfToolDefaults"
        ]
    })";
}

GS::ObjectState GetPropertiesOfToolDefaultsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::UniString> elementTypes;
    parameters.Get ("elementTypes", elementTypes);

    GS::UniString filterStr = "All";
    parameters.Get ("filter", filterStr);

    bool includeValues = false;
    parameters.Get ("includeValues", includeValues);

    API_PropertyDefinitionFilter filter = API_PropertyDefinitionFilter_All;
    if (filterStr == "UserDefined") {
        filter = API_PropertyDefinitionFilter_UserDefined;
    } else if (filterStr == "FundamentalBuiltIn") {
#ifdef ServerMainVers_2800
        filter = API_PropertyDefinitionFilter_BuiltIn;
#else
        filter = API_PropertyDefinitionFilter_FundamentalBuiltIn;
#endif
    } else if (filterStr == "UserLevelBuiltIn") {
#ifdef ServerMainVers_2800
        filter = API_PropertyDefinitionFilter_BuiltIn;
#else
        filter = API_PropertyDefinitionFilter_UserLevelBuiltIn;
#endif
    }

    GS::ObjectState response;
    const auto& propertiesOfToolDefaults = response.AddList<GS::ObjectState> ("propertiesOfToolDefaults");

    for (const GS::UniString& elementTypeStr : elementTypes) {
        const API_ElemTypeID typeID = GetElementTypeFromNonLocalizedName (elementTypeStr);
        if (typeID == API_ZombieElemID) {
            propertiesOfToolDefaults (CreateErrorResponse (APIERR_BADPARS,
                GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ())));
            continue;
        }

        GS::Array<API_PropertyDefinition> definitions;
        GSErrCode err = TAPIR_Element_GetPropertyDefinitionsOfDefaultElem (typeID, filter, definitions);
        if (err != NoError) {
            propertiesOfToolDefaults (CreateErrorResponse (err, "Failed to get the property definitions of the tool defaults"));
            continue;
        }

        GS::ObjectState propertiesOfToolDefault;
        const auto& propertyList = propertiesOfToolDefault.AddList<GS::ObjectState> ("properties");
        for (const API_PropertyDefinition& definition : definitions) {
            GS::ObjectState details;
            details.Add ("propertyId", CreateGuidObjectState (definition.guid));
            details.Add ("propertyName", definition.name);
            details.Add ("propertyGroupId", CreateGuidObjectState (definition.groupGuid));

            if (includeValues) {
                const auto addError = [&details] (GSErrCode errorCode, const GS::UniString& errorMessage) {
                    const GS::ObjectState errorResponse = CreateErrorResponse (errorCode, errorMessage);
                    details.Add ("error", *errorResponse.Get ("error"));
                };

                API_Property propertyValue;
                err = CatchArchicadException ([&] { return TAPIR_Element_GetPropertyValueOfDefaultElem (typeID, definition.guid, propertyValue); });
                if (err == APIERR_GENERAL) {
                    addError (err, ToolDefaultPropertyThrewMessage);
                } else if (err != NoError) {
                    addError (err, "Failed to get the property value of the tool defaults");
                } else if (propertyValue.status == API_Property_NotAvailable || propertyValue.status == API_Property_NotEvaluated) {
                    addError (APIERR_BADPROPERTY, "Not available or not evaluated property");
                } else {
                    // GetPropertyValueString reads the value and collection types from the definition.
                    propertyValue.definition = definition;
                    GS::UniString propertyValueString;
                    err = GetPropertyValueString (propertyValue, propertyValueString);
                    if (err != NoError) {
                        addError (err, "Failed to get property value as string");
                    } else {
                        details.Add ("propertyValue", GS::ObjectState ("value", propertyValueString));
                    }
                }
            }

            propertyList (details);
        }

        propertiesOfToolDefaults (propertiesOfToolDefault);
    }

    return response;
}

#ifndef ServerMainVers_2800
static bool GetPropertyOfAttributesParameters (const GS::ObjectState& parameters, GS::Array<API_Attr_Head>& attrHeads, API_PropertyDefinition& definition, GS::ObjectState& failedResult)
{
    GS::Array<GS::ObjectState> attributeIds;
    parameters.Get ("attributeIds", attributeIds);

    for (const GS::ObjectState& attribute : attributeIds) {
        const GS::ObjectState* attributeId = attribute.Get ("attributeId");
        if (attributeId == nullptr) {
            failedResult = CreateFailedExecutionResult (APIERR_BADPARS, "attributeId is missing");
            return false;
        }

        const API_Attr_Head attrHead = GetAttributeHeadFromGuid (GetGuidFromObjectState (*attributeId));
        if (attrHead.typeID == API_ZombieAttrID) {
            failedResult = CreateFailedExecutionResult (APIERR_BADID, "Attribute not found");
            return false;
        }
        attrHeads.Push (attrHead);
    }
    if (attrHeads.IsEmpty ()) {
        failedResult = CreateFailedExecutionResult (APIERR_BADPARS, "attributeIds is empty");
        return false;
    }

    const GS::ObjectState* propertyId = parameters.Get ("propertyId");
    if (propertyId == nullptr) {
        failedResult = CreateFailedExecutionResult (APIERR_BADPARS, "propertyId is missing");
        return false;
    }

    definition.guid = GetGuidFromObjectState (*propertyId);
    GSErrCode err = ACAPI_Property_GetPropertyDefinition (definition);
    if (err != NoError) {
        failedResult = CreateFailedExecutionResult (err, "property not found");
        return false;
    }
    return true;
}
#endif

AddPropertyToAttributesCommand::AddPropertyToAttributesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String AddPropertyToAttributesCommand::GetName () const
{
    return "AddPropertyToAttributes";
}

GS::Optional<GS::UniString> AddPropertyToAttributesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyId": {
                "$ref": "#/PropertyId",
                "description": "An existing custom property. Create it first with CreatePropertyDefinitions if needed."
            },
            "attributeIds": {
                "$ref": "#/AttributeIds",
                "description": "The attributes (for example Building Materials) to make the property available for."
            }
        },
        "additionalProperties": false,
        "required": [
            "propertyId",
            "attributeIds"
        ]
    })";
}

GS::Optional<GS::UniString> AddPropertyToAttributesCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState AddPropertyToAttributesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifndef ServerMainVers_2800
    GS::Array<API_Attr_Head> attrHeads;
    API_PropertyDefinition definition;
    GS::ObjectState failedResult;
    if (!GetPropertyOfAttributesParameters (parameters, attrHeads, definition, failedResult)) {
        return failedResult;
    }

    GSErrCode err = CallUndoableCommand ("AddPropertyToAttributesCommand", [&]() -> GSErrCode {
#ifdef ServerMainVers_2700
        return ACAPI_Attribute_AddProperty (definition, attrHeads);
#else
        return ACAPI_AttributeList_AddProperty (definition, attrHeads);
#endif
    });

    return err == NoError
        ? CreateSuccessfulExecutionResult ()
        : CreateFailedExecutionResult (err, "Failed to add the property to the given attributes.");
#else
    UNUSED_PARAMETER (parameters);
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "This command is available only in Archicad 25, 26 and 27. The Archicad API of later versions has no function to add a property to attributes directly.");
#endif
}

RemovePropertyFromAttributesCommand::RemovePropertyFromAttributesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String RemovePropertyFromAttributesCommand::GetName () const
{
    return "RemovePropertyFromAttributes";
}

GS::Optional<GS::UniString> RemovePropertyFromAttributesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyId": {
                "$ref": "#/PropertyId"
            },
            "attributeIds": {
                "$ref": "#/AttributeIds",
                "description": "The attributes (for example Building Materials) to make the property unavailable for."
            },
            "dryRun": {
                "$ref": "#/DryRun"
            }
        },
        "additionalProperties": false,
        "required": [
            "propertyId",
            "attributeIds"
        ]
    })";
}

GS::Optional<GS::UniString> RemovePropertyFromAttributesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "description": "The result of the execution: success, with error when it failed. A dry run also answers dryRun, and wouldDelete when the property and every attribute exist.",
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
                "enum": [ true ]
            }
        },
        "additionalProperties": false,
        "required": [
            "success"
        ]
    })";
}

GS::ObjectState RemovePropertyFromAttributesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    const bool dryRun = IsDryRun (parameters);
#ifndef ServerMainVers_2800
    GS::Array<API_Attr_Head> attrHeads;
    API_PropertyDefinition definition;
    GS::ObjectState failedResult;
    if (!GetPropertyOfAttributesParameters (parameters, attrHeads, definition, failedResult)) {
        AddDryRunField (failedResult, dryRun);
        return failedResult;
    }

    if (dryRun) {
        GS::ObjectState result = CreateDryRunExecutionResult ("wouldDelete");
        AddDryRunField (result, true);
        return result;
    }

    GSErrCode err = CallUndoableCommand ("RemovePropertyFromAttributesCommand", [&]() -> GSErrCode {
#ifdef ServerMainVers_2700
        return ACAPI_Attribute_DeleteProperty (definition.guid, attrHeads);
#else
        return ACAPI_AttributeList_DeleteProperty (definition.guid, attrHeads);
#endif
    });

    return err == NoError
        ? CreateSuccessfulExecutionResult ()
        : CreateFailedExecutionResult (err, "Failed to remove the property from the given attributes.");
#else
    GS::ObjectState result = CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "This command is available only in Archicad 25, 26 and 27. The Archicad API of later versions has no function to remove a property from attributes directly.");
    AddDryRunField (result, dryRun);
    return result;
#endif
}

// The names of the property groups are unique in the project (APIERR_NAMEALREADYUSED): the error names the group
// that has the name, so the caller can use it.
static GS::UniString DescribeUsedPropertyGroupName (const API_PropertyGroup& refused)
{
    GS::UniString message = "a property group named '" + refused.name + "' already exists";
    GS::Array<API_PropertyGroup> groups;
    ACAPI_Property_GetPropertyGroups (groups);
    for (const API_PropertyGroup& group : groups) {
        if (group.name == refused.name) {
            message += " (propertyGroupId \"" + APIGuidToString (group.guid) + "\")";
            break;
        }
    }
    return message;
}

CreatePropertyGroupsCommand::CreatePropertyGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreatePropertyGroupsCommand::GetName () const
{
    return "CreatePropertyGroups";
}

GS::Optional<GS::UniString> CreatePropertyGroupsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyGroups": {
                "type": "array",
                "description": "The parameters of the new property groups.",
                "items": {
                    "$ref": "#/PropertyGroupArrayItem"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "propertyGroups"
        ]
    })";
}

GS::Optional<GS::UniString> CreatePropertyGroupsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyGroupIds": {
                "type": "array",
                "description": "The identifiers of the created property groups, one item for each group of the input, in the same order; an error for a group that was not created.",
                "items": {
                    "$ref": "#/PropertyGroupIdOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "propertyGroupIds"
        ]
    })";
}

GS::ObjectState CreatePropertyGroupsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> propertyGroups;
    parameters.Get ("propertyGroups", propertyGroups);

    GS::ObjectState response;
    const auto& propertyGroupIds = response.AddList<GS::ObjectState> ("propertyGroupIds");

    CallUndoableCommand ("CreatePropertyGroups", [&]() -> GSErrCode {
        for (const GS::ObjectState& g : propertyGroups) {
            const GS::ObjectState* propertyGroup = g.Get ("propertyGroup");
            if (propertyGroup == nullptr) {
                propertyGroupIds (CreateErrorResponse (APIERR_BADPARS, "propertyGroup is missing"));
                continue;
            }

            API_PropertyGroup apiPropertyGroup;
            if (!propertyGroup->Get ("name", apiPropertyGroup.name) || apiPropertyGroup.name.IsEmpty ()) {
                propertyGroupIds (CreateErrorResponse (APIERR_BADPARS, "name is missing or empty"));
                continue;
            }

            propertyGroup->Get ("description", apiPropertyGroup.description);
            GSErrCode err = ACAPI_Property_CreatePropertyGroup (apiPropertyGroup);
            if (err != NoError) {
                propertyGroupIds (CreateErrorResponse (err, err == APIERR_NAMEALREADYUSED
                    ? DescribeUsedPropertyGroupName (apiPropertyGroup)
                    : GS::UniString ("failed to create the property group")));
                continue;
            }

            propertyGroupIds (CreateIdObjectState ("propertyGroupId", apiPropertyGroup.guid));
        }

        return NoError;
    });

    return response;
}

DeletePropertyGroupsCommand::DeletePropertyGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeletePropertyGroupsCommand::GetName () const
{
    return "DeletePropertyGroups";
}

GS::Optional<GS::UniString> DeletePropertyGroupsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyGroupIds": {
                "type": "array",
                "description": "The identifiers of property groups to delete.",
                "items": {
                    "$ref": "#/PropertyGroupIdArrayItem"
                }
            },
            "dryRun": {
                "$ref": "#/DryRun"
            }
        },
        "additionalProperties": false,
        "required": [
            "propertyGroupIds"
        ]
    })";
}

GS::Optional<GS::UniString> DeletePropertyGroupsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "dryRun": {
                "$ref": "#/DryRunFlag"
            },
            "executionResults": {
                "$ref": "#/DeletionExecutionResults",
                "description": "One result for each input property group, in the order of the input. On a dry run a property group that exists gets wouldDelete; Archicad can still refuse to delete one that exists (for example a built-in group)."
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState DeletePropertyGroupsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    const bool dryRun = IsDryRun (parameters);
    return ExecuteForEachIdInList (parameters, "propertyGroupIds", "propertyGroupId", "DeletePropertyGroups", [dryRun] (const API_Guid& propertyGroupGuid) {
        if (dryRun) {
            API_PropertyGroup group;
            group.guid = propertyGroupGuid;
            const GSErrCode getErr = ACAPI_Property_GetPropertyGroup (group);
            if (getErr != NoError) {
                return CreateFailedExecutionResult (getErr, "failed to delete property group");
            }
            return CreateDryRunExecutionResult ("wouldDelete");
        }
        const GSErrCode err = ACAPI_Property_DeletePropertyGroup (propertyGroupGuid);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "failed to delete property group");
        }
        return CreateSuccessfulExecutionResult ();
    }, dryRun);
}

// Fills definition.defaultValue from a PropertyDefaultValue object: {expressions: [...]}
// or {basicDefaultValue: {...}}. Enum defaults are resolved against
// definition.possibleEnumValues, so apply enum edits before calling this.
static bool ParseDefaultValue (const GS::ObjectState& defaultValue, API_PropertyDefinition& definition, GS::UniString& error)
{
    GS::Array<GS::UniString> expressions;
    defaultValue.Get ("expressions", expressions);
    if (!expressions.IsEmpty ()) {
        definition.defaultValue.hasExpression = true;
        definition.defaultValue.propertyExpressions = expressions;
        return true;
    }

    const GS::ObjectState* basicDefaultValue = defaultValue.Get ("basicDefaultValue");
    if (basicDefaultValue == nullptr) {
        error = "both defaultValue/basicDefaultValue and defaultValue/expressions are missing or empty";
        return false;
    }

    definition.defaultValue.hasExpression = false;
    definition.defaultValue.propertyExpressions.Clear ();
    definition.defaultValue.basicValue = API_PropertyValue ();
    definition.defaultValue.basicValue.singleVariant.variant.type = definition.valueType;

    GS::UniString statusStr;
    if (!basicDefaultValue->Get ("status", statusStr) || statusStr.IsEmpty ()) {
        error = "defaultValue/basicDefaultValue/status is missing or empty";
        return false;
    }

    if (statusStr == "normal") {
        definition.defaultValue.basicValue.variantStatus = API_VariantStatusNormal;
        switch (definition.collectionType) {
            case API_PropertySingleCollectionType:
                switch (definition.valueType) {
                    case API_PropertyRealValueType:
                        basicDefaultValue->Get ("value", definition.defaultValue.basicValue.singleVariant.variant.doubleValue);
                        break;
                    case API_PropertyIntegerValueType:
                        basicDefaultValue->Get ("value", definition.defaultValue.basicValue.singleVariant.variant.intValue);
                        break;
                    case API_PropertyStringValueType:
                        basicDefaultValue->Get ("value", definition.defaultValue.basicValue.singleVariant.variant.uniStringValue);
                        break;
                    case API_PropertyBooleanValueType:
                        basicDefaultValue->Get ("value", definition.defaultValue.basicValue.singleVariant.variant.boolValue);
                        break;
                    case API_PropertyGuidValueType:
                        {
                            GS::String guidStr;
                            basicDefaultValue->Get ("value", guidStr);
                            definition.defaultValue.basicValue.singleVariant.variant.guidValue = APIGuidFromString (guidStr.ToCStr ());
                        }
                        break;
                }
                break;
            case API_PropertySingleChoiceEnumerationCollectionType:
                {
                    const GS::ObjectState* enumValueId = basicDefaultValue->Get ("value");
                    if (enumValueId == nullptr) {
                        error = "defaultValue/basicDefaultValue/value is missing";
                        return false;
                    }

                    GS::UniString enumValueIdTypeStr;
                    enumValueId->Get ("type", enumValueIdTypeStr);
                    if (enumValueIdTypeStr.IsEmpty ()) {
                        error = "defaultValue/basicDefaultValue/value/type is missing or empty";
                        return false;
                    }

                    definition.defaultValue.basicValue.singleVariant.variant.type = API_PropertyGuidValueType;
                    GS::UniString valueStr;
                    enumValueId->Get (enumValueIdTypeStr.ToCStr ().Get (), valueStr);
                    definition.defaultValue.basicValue.singleVariant.variant.guidValue = FindEnumValueGuid (definition.possibleEnumValues, enumValueIdTypeStr, valueStr);
                    if (definition.defaultValue.basicValue.singleVariant.variant.guidValue == APINULLGuid) {
                        error = GS::UniString::Printf ("defaultValue/basicDefaultValue/value/%T is missing or invalid", enumValueIdTypeStr.ToPrintf ());
                        return false;
                    }
                }
                break;
            case API_PropertyMultipleChoiceEnumerationCollectionType:
                {
                    GS::Array<GS::ObjectState> enumValueIds;
                    basicDefaultValue->Get ("value", enumValueIds);
                    if (enumValueIds.IsEmpty ()) {
                        error = "defaultValue/basicDefaultValue/value is missing or empty";
                        return false;
                    }
                    API_Variant v;
                    v.type = API_PropertyGuidValueType;
                    for (UIndex i = 0; i < enumValueIds.GetSize (); ++i) {
                        const GS::ObjectState* enumValueId = enumValueIds[i].Get ("enumValueId");
                        if (enumValueId == nullptr) {
                            error = GS::UniString::Printf ("defaultValue/basicDefaultValue/value[%d]/enumValueId is missing or empty", i);
                            return false;
                        }

                        GS::UniString enumValueIdTypeStr;
                        enumValueId->Get ("type", enumValueIdTypeStr);
                        if (enumValueIdTypeStr.IsEmpty ()) {
                            error = GS::UniString::Printf ("defaultValue/basicDefaultValue/value[%d]/enumValueId/type is missing or empty", i);
                            return false;
                        }

                        GS::UniString valueStr;
                        enumValueId->Get (enumValueIdTypeStr.ToCStr ().Get (), valueStr);
                        v.guidValue = FindEnumValueGuid (definition.possibleEnumValues, enumValueIdTypeStr, valueStr);
                        if (v.guidValue == APINULLGuid) {
                            error = GS::UniString::Printf ("defaultValue/basicDefaultValue/value[%d]/enumValueId/%T is missing or invalid", i, enumValueIdTypeStr.ToPrintf ());
                            return false;
                        }
                        definition.defaultValue.basicValue.listVariant.variants.Push (v);
                    }
                }
                break;
            case API_PropertyListCollectionType:
                switch (definition.valueType) {
                    case API_PropertyRealValueType:
                        {
                            GS::Array<double> doubleValues;
                            GetDoubleList (*basicDefaultValue, "value", doubleValues);
                            for (double d : doubleValues) {
                                API_Variant v;
                                v.type = definition.valueType;
                                v.doubleValue = d;
                                definition.defaultValue.basicValue.listVariant.variants.Push (v);
                            }
                        }
                        break;
                    case API_PropertyIntegerValueType:
                        {
                            GS::Array<int> intValues;
                            basicDefaultValue->Get ("value", intValues);
                            for (int i : intValues) {
                                API_Variant v;
                                v.type = definition.valueType;
                                v.intValue = i;
                                definition.defaultValue.basicValue.listVariant.variants.Push (v);
                            }
                        }
                        break;
                    case API_PropertyStringValueType:
                        {
                            GS::Array<GS::UniString> uniStringValues;
                            basicDefaultValue->Get ("value", uniStringValues);
                            for (GS::UniString s : uniStringValues) {
                                API_Variant v;
                                v.type = definition.valueType;
                                v.uniStringValue = s;
                                definition.defaultValue.basicValue.listVariant.variants.Push (v);
                            }
                        }
                        break;
                    case API_PropertyBooleanValueType:
                        {
                            GS::Array<bool> boolValues;
                            basicDefaultValue->Get ("value", boolValues);
                            for (bool b : boolValues) {
                                API_Variant v;
                                v.type = definition.valueType;
                                v.boolValue = b;
                                definition.defaultValue.basicValue.listVariant.variants.Push (v);
                            }
                        }
                        break;
                }
                break;
        }
    } else if (statusStr == "userUndefined") {
        definition.defaultValue.basicValue.variantStatus = API_VariantStatusUserUndefined;
    } else {
        definition.defaultValue.basicValue.variantStatus = API_VariantStatusNull;
    }
    return true;
}

// The Archicad API documents canValueBeEditable as "always true" for custom properties (DevKit
// AC27-AC30), and Archicad 29 answers NoError to false and keeps the property editable (#3433).
// isEditable false is therefore read back after it was written. Only false is checked: an
// expression-based property may read as not editable whatever was asked.
static const char* const NotEditableUnsupportedError =
    "isEditable false is not supported: the Archicad API keeps every custom property editable";
// CreatePropertyDefinitions keeps an expression-based property that still reads editable, and says so: Archicad
// calculates its value, and it was deleted again for this flag alone (#3827).
static const char* const ExpressionPropertyStillEditableWarning =
    "isEditable: false was sent, but Archicad reads the property back as editable. The property was created and kept, as Archicad calculates its value from the expression.";

static bool StillEditableAfterAskingFalse (const API_Guid& propertyGuid)
{
    API_PropertyDefinition readBack;
    readBack.guid = propertyGuid;
    if (ACAPI_Property_GetPropertyDefinition (readBack) != NoError) {
        return true;
    }
    return readBack.canValueBeEditable;
}

// Archicad refuses a second property of the same name in a group (APIERR_NAMEALREADYUSED). The error names
// the one that is there, so the caller can use or rename it instead of searching for it.
static GS::UniString DescribeUsedPropertyName (const API_PropertyDefinition& refused)
{
    GS::UniString message = "a property named '" + refused.name + "' already exists in the property group";
    GS::Array<API_PropertyDefinition> definitions;
    ACAPI_Property_GetPropertyDefinitions (refused.groupGuid, definitions);
    for (const API_PropertyDefinition& definition : definitions) {
        if (definition.name == refused.name) {
            message += " (propertyId \"" + APIGuidToString (definition.guid) + "\")";
            break;
        }
    }
    return message;
}

// Archicad 25-30 refused (APIERR_BADPARS) a custom enum property whose options carry a
// nonLocalizedValue, and accepted the same property without it (#3877, #3954). Whether that is
// why it refused this one is told by trying it again without them: when Archicad then accepts
// it, the property is taken out again and the error says what to leave out.
static GS::UniString ExplainRefusedPropertyDefinition (const API_PropertyDefinition& refused)
{
    API_PropertyDefinition withoutNonLocalized = refused;
    bool hadNonLocalized = false;
    for (API_SingleEnumerationVariant& option : withoutNonLocalized.possibleEnumValues) {
        if (option.nonLocalizedValue.HasValue ()) {
            option.nonLocalizedValue.Clear ();
            hadNonLocalized = true;
        }
    }
    if (hadNonLocalized && ACAPI_Property_CreatePropertyDefinition (withoutNonLocalized) == NoError) {
        ACAPI_Property_DeletePropertyDefinition (withoutNonLocalized.guid);
        return "Archicad does not accept a nonLocalizedValue on the options of a custom property: leave nonLocalizedValue out";
    }
    return "failed to create the property";
}

CreatePropertyDefinitionsCommand::CreatePropertyDefinitionsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreatePropertyDefinitionsCommand::GetName () const
{
    return "CreatePropertyDefinitions";
}

GS::Optional<GS::UniString> CreatePropertyDefinitionsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyDefinitions": {
                "type": "array",
                "description": "The parameters of the new properties.",
                "items": {
                    "$ref" : "#/PropertyDefinitionArrayItem"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "propertyDefinitions"
        ]
    })";
}

GS::Optional<GS::UniString> CreatePropertyDefinitionsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyIds": {
                "$ref" : "#/PropertyIdOrErrorArray"
            },
            "warnings": {
                "type": "array",
                "description": "What Archicad did not keep of a property that was created, prefixed with the index of its definition: isEditable false of an expression-based property that still reads editable. Left out when there is nothing to say.",
                "items": {
                    "type": "string"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "propertyIds"
        ]
    })";
}

GS::ObjectState CreatePropertyDefinitionsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> propertyDefinitions;
    parameters.Get ("propertyDefinitions", propertyDefinitions);

    GS::ObjectState response;
    const auto& propertyIds = response.AddList<GS::ObjectState> ("propertyIds");
    GS::Array<GS::UniString> warnings;

    CallUndoableCommand ("CreatePropertyDefinitions", [&]() -> GSErrCode {
        for (UIndex i = 0; i < propertyDefinitions.GetSize (); ++i) {
            const GS::ObjectState& p = propertyDefinitions[i];
            const GS::ObjectState* propertyDefinition = p.Get ("propertyDefinition");
            if (propertyDefinition == nullptr) {
                propertyIds (CreateErrorResponse (APIERR_BADPARS, "property is missing"));
                continue;
            }

            API_PropertyDefinition apiPropertyDefinition;
            apiPropertyDefinition.definitionType = API_PropertyCustomDefinitionType;

            const GS::ObjectState* group = propertyDefinition->Get ("group");
            if (group == nullptr) {
                propertyIds (CreateErrorResponse (APIERR_BADPARS, "group is missing"));
                continue;
            }
            const GS::ObjectState* groupGuid = group->Get ("propertyGroupId");
            if (groupGuid != nullptr) {
                apiPropertyDefinition.groupGuid = GetGuidFromObjectState (*groupGuid);
            } else {
                GS::UniString groupName;
                if (group->Get ("name", groupName) && !groupName.IsEmpty ()) {
                    GS::Array<API_PropertyGroup> groups;
                    ACAPI_Property_GetPropertyGroups (groups);
                    for (const auto& group : groups) {
                        if (group.name == groupName) {
                            apiPropertyDefinition.groupGuid = group.guid;
                            break;
                        }
                    }
                }
            }
            if (apiPropertyDefinition.groupGuid == APINULLGuid) {
                propertyIds (CreateErrorResponse (APIERR_BADPARS, "both group/name and group/propertyGroupId are missing or invalid"));
                continue;
            }

            if (!propertyDefinition->Get ("name", apiPropertyDefinition.name) || apiPropertyDefinition.name.IsEmpty ()) {
                propertyIds (CreateErrorResponse (APIERR_BADPARS, "name is missing or empty"));
                continue;
            }

            propertyDefinition->Get ("description", apiPropertyDefinition.description);

            GS::UniString typeStr;
            if (!propertyDefinition->Get ("type", typeStr) || typeStr.IsEmpty ()) {
                propertyIds (CreateErrorResponse (APIERR_BADPARS, "type is missing or empty"));
                continue;
            }
            const PropertyTypeTuple* typeTuple = PropertyTypeDictionary.GetPtr (typeStr);
            if (typeTuple == nullptr) {
                propertyIds (CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("invalid type '%T'", typeStr.ToPrintf ())));
                continue;
            }
            apiPropertyDefinition.collectionType = std::get<0> (*typeTuple);
            apiPropertyDefinition.valueType = std::get<1> (*typeTuple);
            apiPropertyDefinition.measureType = std::get<2> (*typeTuple);

            GS::Array<GS::ObjectState> availability;
            if (propertyDefinition->Get ("availability", availability)) {
                for (const GS::ObjectState& c : availability) {
                    const GS::ObjectState* classificationItemId = c.Get ("classificationItemId");
                    if (classificationItemId == nullptr) {
                        continue;
                    }
                    apiPropertyDefinition.availability.Push (GetGuidFromObjectState (*classificationItemId));
                }
            }

            GS::Array<GS::ObjectState> possibleEnumValues;
            if (propertyDefinition->Get ("possibleEnumValues", possibleEnumValues)) {
                for (const GS::ObjectState& e : possibleEnumValues) {
                    const GS::ObjectState* enumValue = e.Get ("enumValue");
                    if (enumValue == nullptr) {
                        continue;
                    }
                    // A fresh value for each option: a reused one kept the nonlocalized
                    // value of the option before, and Archicad refuses duplicate ones.
                    API_SingleEnumerationVariant v;
                    v.displayVariant.type = apiPropertyDefinition.valueType;
                    v.keyVariant.type = API_PropertyGuidValueType;
                    v.keyVariant.guidValue = GetRandomGuid ();

                    if (!enumValue->Get ("displayValue", v.displayVariant.uniStringValue)) {
                        continue;
                    }

                    GS::UniString nonLocalizedValueStr;
                    if (enumValue->Get ("nonLocalizedValue", nonLocalizedValueStr)) {
                        v.nonLocalizedValue = nonLocalizedValueStr;
                    }

                    apiPropertyDefinition.possibleEnumValues.Push (v);
                }
            }

            apiPropertyDefinition.defaultValue.hasExpression = false;
            apiPropertyDefinition.defaultValue.basicValue.singleVariant.variant.type = apiPropertyDefinition.valueType;
            // Archicad refuses a definition whose default value has the Null status, so a
            // missing defaultValue means an Undefined default, as in the Property Manager.
            apiPropertyDefinition.defaultValue.basicValue.variantStatus = API_VariantStatusUserUndefined;
            const GS::ObjectState* defaultValue = propertyDefinition->Get ("defaultValue");
            if (defaultValue != nullptr) {
                GS::UniString defaultError;
                if (!ParseDefaultValue (*defaultValue, apiPropertyDefinition, defaultError)) {
                    propertyIds (CreateErrorResponse (APIERR_BADPARS, defaultError));
                    continue;
                }
            }

            const bool hasIsEditable = propertyDefinition->Get ("isEditable", apiPropertyDefinition.canValueBeEditable);

            GSErrCode err = ACAPI_Property_CreatePropertyDefinition (apiPropertyDefinition);
            if (err != NoError) {
                propertyIds (CreateErrorResponse (err, err == APIERR_NAMEALREADYUSED
                    ? DescribeUsedPropertyName (apiPropertyDefinition)
                    : ExplainRefusedPropertyDefinition (apiPropertyDefinition)));
                continue;
            }

            if (hasIsEditable && !apiPropertyDefinition.canValueBeEditable && StillEditableAfterAskingFalse (apiPropertyDefinition.guid)) {
                if (!apiPropertyDefinition.defaultValue.hasExpression) {
                    // Archicad keeps a custom property editable whatever is asked (#3433): take the
                    // new property out again rather than answer with a property that is not as asked.
                    ACAPI_Property_DeletePropertyDefinition (apiPropertyDefinition.guid);
                    propertyIds (CreateErrorResponse (APIERR_BADPARS, NotEditableUnsupportedError));
                    continue;
                }
                warnings.Push (GS::UniString::Printf ("propertyDefinitions[%u]: ", static_cast<unsigned> (i)) + ExpressionPropertyStillEditableWarning);
            }

            propertyIds (CreateIdObjectState ("propertyId", apiPropertyDefinition.guid));
        }

        return NoError;
    });

    if (!warnings.IsEmpty ()) {
        response.Add ("warnings", warnings);
    }
    return response;
}

DeletePropertyDefinitionsCommand::DeletePropertyDefinitionsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeletePropertyDefinitionsCommand::GetName () const
{
    return "DeletePropertyDefinitions";
}

GS::Optional<GS::UniString> DeletePropertyDefinitionsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyIds": {
                "type": "array",
                "description": "The identifiers of properties to delete.",
                "items": {
                    "$ref": "#/PropertyIdArrayItem"
                }
            },
            "dryRun": {
                "$ref": "#/DryRun"
            }
        },
        "additionalProperties": false,
        "required": [
            "propertyIds"
        ]
    })";
}

GS::Optional<GS::UniString> DeletePropertyDefinitionsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "dryRun": {
                "$ref": "#/DryRunFlag"
            },
            "executionResults": {
                "$ref": "#/DeletionExecutionResults",
                "description": "One result for each input property, in the order of the input. On a dry run a property that exists gets wouldDelete; Archicad can still refuse to delete one that exists (for example a built-in property)."
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState DeletePropertyDefinitionsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    const bool dryRun = IsDryRun (parameters);
    return ExecuteForEachIdInList (parameters, "propertyIds", "propertyId", "DeletePropertyDefinitions", [dryRun] (const API_Guid& propertyGuid) {
        if (dryRun) {
            API_PropertyDefinition definition;
            definition.guid = propertyGuid;
            const GSErrCode getErr = ACAPI_Property_GetPropertyDefinition (definition);
            if (getErr != NoError) {
                return CreateFailedExecutionResult (getErr, "failed to delete property");
            }
            return CreateDryRunExecutionResult ("wouldDelete");
        }
        const GSErrCode err = ACAPI_Property_DeletePropertyDefinition (propertyGuid);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "failed to delete property");
        }
        return CreateSuccessfulExecutionResult ();
    }, dryRun);
}

static bool ApplyEnumEdits (const GS::ObjectState& item, API_PropertyDefinition& definition, GS::UniString& error)
{
    GS::Array<GS::ObjectState> renames, removes, adds;
    GS::Array<GS::UniString> order;
    const bool hasRenames = item.Get ("renameEnumValues", renames);
    const bool hasRemoves = item.Get ("removeEnumValues", removes);
    const bool hasAdds = item.Get ("possibleEnumValues", adds);
    const bool hasOrder = item.Get ("enumOrder", order);
    if (!hasRenames && !hasRemoves && !hasAdds && !hasOrder) {
        return true;
    }

    if (definition.collectionType != API_PropertySingleChoiceEnumerationCollectionType &&
        definition.collectionType != API_PropertyMultipleChoiceEnumerationCollectionType) {
        error = "property is not an enumeration";
        return false;
    }

    auto indexOfGuid = [&] (const API_Guid& guid) -> Int32 {
        for (UIndex i = 0; i < definition.possibleEnumValues.GetSize (); ++i) {
            if (definition.possibleEnumValues[i].keyVariant.guidValue == guid) {
                return (Int32) i;
            }
        }
        return -1;
    };

    // Renames keep the option's guid, so element values holding it follow the new text.
    for (const GS::ObjectState& r : renames) {
        const GS::ObjectState* enumValueId = r.Get ("enumValueId");
        GS::UniString displayValue;
        if (enumValueId == nullptr || !r.Get ("displayValue", displayValue)) {
            error = "a renameEnumValues entry needs enumValueId and displayValue";
            return false;
        }
        const Int32 i = indexOfGuid (GetGuidFromObjectState (*enumValueId));
        if (i < 0) {
            error = "renameEnumValues: enumValueId is not an option of this property";
            return false;
        }
        definition.possibleEnumValues[i].displayVariant.uniStringValue = displayValue;
        GS::UniString nonLocalizedValue;
        if (r.Get ("nonLocalizedValue", nonLocalizedValue)) {
            definition.possibleEnumValues[i].nonLocalizedValue = nonLocalizedValue;
        }
    }

    for (const GS::ObjectState& r : removes) {
        const GS::ObjectState* enumValueId = r.Get ("enumValueId");
        if (enumValueId == nullptr) {
            error = "a removeEnumValues entry needs enumValueId";
            return false;
        }
        const Int32 i = indexOfGuid (GetGuidFromObjectState (*enumValueId));
        if (i < 0) {
            error = "removeEnumValues: enumValueId is not an option of this property";
            return false;
        }
        definition.possibleEnumValues.Delete ((UIndex) i);
    }

    // Appending is the 1.5.4 behaviour, kept as it was: a value already on the property,
    // matched by nonLocalizedValue or displayValue, is not added twice.
    for (const GS::ObjectState& e : adds) {
        const GS::ObjectState* enumValue = e.Get ("enumValue");
        if (enumValue == nullptr) {
            error = "an enumValue is missing or has no displayValue";
            return false;
        }
        API_SingleEnumerationVariant variant;
        variant.displayVariant.type = definition.valueType;
        variant.keyVariant.type = API_PropertyGuidValueType;
        if (!enumValue->Get ("displayValue", variant.displayVariant.uniStringValue)) {
            error = "an enumValue is missing or has no displayValue";
            return false;
        }
        GS::UniString nonLocalizedValueStr;
        if (enumValue->Get ("nonLocalizedValue", nonLocalizedValueStr)) {
            variant.nonLocalizedValue = nonLocalizedValueStr;
        }
        // Matched on both keys, not just the one the incoming value happens to carry: a
        // value already on the property as {displayValue: "Door"} which is sent again with
        // a nonLocalizedValue added has to match the existing entry.
        const bool alreadyThere =
            (variant.nonLocalizedValue.HasValue () &&
             FindEnumValueGuid (definition.possibleEnumValues, "nonLocalizedValue", *variant.nonLocalizedValue) != APINULLGuid) ||
            FindEnumValueGuid (definition.possibleEnumValues, "displayValue", variant.displayVariant.uniStringValue) != APINULLGuid;
        if (alreadyThere) {
            continue;
        }
        variant.keyVariant.guidValue = GetRandomGuid ();
        definition.possibleEnumValues.Push (variant);
    }

    // enumOrder is by display text after the edits above, and must name every option once.
    if (hasOrder) {
        if (order.GetSize () != definition.possibleEnumValues.GetSize ()) {
            error = "enumOrder must list every option exactly once";
            return false;
        }
        GS::Array<API_SingleEnumerationVariant> reordered;
        for (const GS::UniString& text : order) {
            Int32 found = -1;
            for (UIndex i = 0; i < definition.possibleEnumValues.GetSize (); ++i) {
                if (definition.possibleEnumValues[i].displayVariant.uniStringValue == text) {
                    if (found >= 0) {
                        error = "enumOrder: two options share the text '" + text + "'";
                        return false;
                    }
                    found = (Int32) i;
                }
            }
            if (found < 0) {
                error = "enumOrder: '" + text + "' is not an option of this property";
                return false;
            }
            for (const API_SingleEnumerationVariant& already : reordered) {
                if (already.keyVariant.guidValue == definition.possibleEnumValues[found].keyVariant.guidValue) {
                    error = "enumOrder must list every option exactly once";
                    return false;
                }
            }
            reordered.Push (definition.possibleEnumValues[found]);
        }
        definition.possibleEnumValues = reordered;
    }

    return true;
}

static bool ApplyAvailabilityEdits (const GS::ObjectState& item, API_PropertyDefinition& definition, GS::UniString& error)
{
    const GS::ObjectState* availability = item.Get ("availability");
    if (availability == nullptr) {
        return true;
    }

    GS::Array<GS::ObjectState> set, add, remove;
    const bool hasSet = availability->Get ("set", set);
    const bool hasAdd = availability->Get ("add", add);
    const bool hasRemove = availability->Get ("remove", remove);
    if (hasSet && (hasAdd || hasRemove)) {
        error = "availability takes either set, or add and/or remove";
        return false;
    }

    auto guidsOf = [] (const GS::Array<GS::ObjectState>& list) {
        GS::Array<API_Guid> guids;
        for (const GS::ObjectState& os : list) {
            const GS::ObjectState* id = os.Get ("classificationItemId");
            if (id != nullptr) {
                guids.Push (GetGuidFromObjectState (*id));
            }
        }
        return guids;
    };

    if (hasSet) {
        definition.availability = guidsOf (set);
        return true;
    }

    for (const API_Guid& guid : guidsOf (add)) {
        if (!definition.availability.Contains (guid)) {
            definition.availability.Push (guid);
        }
    }
    const GS::Array<API_Guid> toRemove = guidsOf (remove);
    GS::Array<API_Guid> kept;
    for (const API_Guid& guid : definition.availability) {
        if (!toRemove.Contains (guid)) {
            kept.Push (guid);
        }
    }
    definition.availability = kept;
    return true;
}

UpdatePropertyDefinitionsCommand::UpdatePropertyDefinitionsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String UpdatePropertyDefinitionsCommand::GetName () const
{
    return "UpdatePropertyDefinitions";
}

GS::Optional<GS::UniString> UpdatePropertyDefinitionsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyDefinitions": {
                "type": "array",
                "description": "The property definitions to update. Only the fields given change; the definition keeps its guid, so element values survive.",
                "items": {
                    "$ref": "#/PropertyDefinitionUpdate"
                }
            }
        },
        "additionalProperties": false,
        "required": [ "propertyDefinitions" ]
    })";
}

GS::Optional<GS::UniString> UpdatePropertyDefinitionsCommand::GetRawResponseSchema () const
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

GS::ObjectState UpdatePropertyDefinitionsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> propertyDefinitions;
    parameters.Get ("propertyDefinitions", propertyDefinitions);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    CallUndoableCommand ("UpdatePropertyDefinitions", [&]() -> GSErrCode {
        for (const GS::ObjectState& item : propertyDefinitions) {
            const GS::ObjectState* propertyId = item.Get ("propertyId");
            if (propertyId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "propertyId is missing"));
                continue;
            }

            API_PropertyDefinition definition;
            definition.guid = GetGuidFromObjectState (*propertyId);
            if (ACAPI_Property_GetPropertyDefinition (definition) != NoError) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "property not found"));
                continue;
            }
            if (definition.definitionType != API_PropertyCustomDefinitionType) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "built-in properties cannot be changed"));
                continue;
            }

            const API_PropertyDefinition original = definition;
            item.Get ("name", definition.name);
            item.Get ("description", definition.description);
            // Whether users may edit the value of the property on elements. Left as it is when
            // not given; a change Archicad does not keep is read back and fails the item.
            const bool hasIsEditable = item.Get ("isEditable", definition.canValueBeEditable);
            const GS::ObjectState* groupId = item.Get ("groupId");
            if (groupId != nullptr) {
                definition.groupGuid = GetGuidFromObjectState (*groupId);
            }

            GS::UniString error;
            if (!ApplyEnumEdits (item, definition, error) || !ApplyAvailabilityEdits (item, definition, error)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, error));
                continue;
            }

            GS::Array<GS::UniString> expressions;
            const bool hasExpressions = item.Get ("expressions", expressions);
            const GS::ObjectState* defaultValue = item.Get ("defaultValue");
            if (hasExpressions && defaultValue != nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "send expressions or defaultValue, not both"));
                continue;
            }
            if (hasExpressions) {
                if (!definition.defaultValue.hasExpression) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "property is not expression-based"));
                    continue;
                }
                definition.defaultValue.propertyExpressions = expressions;
            }
            if (defaultValue != nullptr && !ParseDefaultValue (*defaultValue, definition, error)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, error));
                continue;
            }

            // A removed option can still be the default. Archicad would answer APIERR_BADVALUE;
            // say which rule was broken instead.
            if (!definition.defaultValue.hasExpression &&
                definition.defaultValue.basicValue.variantStatus == API_VariantStatusNormal &&
                (definition.collectionType == API_PropertySingleChoiceEnumerationCollectionType ||
                 definition.collectionType == API_PropertyMultipleChoiceEnumerationCollectionType)) {
                auto isOption = [&] (const API_Guid& guid) {
                    for (const API_SingleEnumerationVariant& v : definition.possibleEnumValues) {
                        if (v.keyVariant.guidValue == guid) {
                            return true;
                        }
                    }
                    return false;
                };
                bool defaultStillThere = true;
                if (definition.collectionType == API_PropertySingleChoiceEnumerationCollectionType) {
                    defaultStillThere = isOption (definition.defaultValue.basicValue.singleVariant.variant.guidValue);
                } else {
                    for (const API_Variant& v : definition.defaultValue.basicValue.listVariant.variants) {
                        defaultStillThere = defaultStillThere && isOption (v.guidValue);
                    }
                }
                if (!defaultStillThere) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "the default value is an option being removed; send a new defaultValue in the same item"));
                    continue;
                }
            }

            const GSErrCode err = ACAPI_Property_ChangePropertyDefinition (definition);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, DescribeDefinitionChangeError (err)));
                continue;
            }
            if (hasIsEditable && !definition.canValueBeEditable && StillEditableAfterAskingFalse (definition.guid)) {
                // Put the other fields of the item back too, so a failed item changed nothing.
                ACAPI_Property_ChangePropertyDefinition (original);
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, NotEditableUnsupportedError));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
}

UpdatePropertyGroupsCommand::UpdatePropertyGroupsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String UpdatePropertyGroupsCommand::GetName () const
{
    return "UpdatePropertyGroups";
}

GS::Optional<GS::UniString> UpdatePropertyGroupsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyGroups": {
                "type": "array",
                "description": "The custom property groups to update. Only the fields given change.",
                "items": {
                    "$ref": "#/PropertyGroupUpdate"
                }
            }
        },
        "additionalProperties": false,
        "required": [ "propertyGroups" ]
    })";
}

GS::Optional<GS::UniString> UpdatePropertyGroupsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": { "executionResults": { "$ref": "#/ExecutionResults" } },
        "additionalProperties": false,
        "required": [ "executionResults" ]
    })";
}

GS::ObjectState UpdatePropertyGroupsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> propertyGroups;
    parameters.Get ("propertyGroups", propertyGroups);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    CallUndoableCommand ("UpdatePropertyGroups", [&]() -> GSErrCode {
        for (const GS::ObjectState& item : propertyGroups) {
            const GS::ObjectState* groupId = item.Get ("propertyGroupId");
            if (groupId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "propertyGroupId is missing"));
                continue;
            }
            API_PropertyGroup group;
            group.guid = GetGuidFromObjectState (*groupId);
            if (ACAPI_Property_GetPropertyGroup (group) != NoError) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "property group not found"));
                continue;
            }
            if (group.groupType != API_PropertyCustomGroupType) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "built-in property groups cannot be changed"));
                continue;
            }
            item.Get ("name", group.name);
            item.Get ("description", group.description);
            const GSErrCode err = ACAPI_Property_ChangePropertyGroup (group);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, DescribeDefinitionChangeError (err)));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
}

// The import calls return only an error code. What they did is read off the
// definitions before and after: a guid-preserving replace is in neither list.
static GS::HashSet<API_Guid> AllCustomPropertyGuids ()
{
    GS::HashSet<API_Guid> guids;
    GS::Array<API_PropertyGroup> groups;
    ACAPI_Property_GetPropertyGroups (groups);
    for (const API_PropertyGroup& group : groups) {
        GS::Array<API_PropertyDefinition> definitions;
        ACAPI_Property_GetPropertyDefinitions (group.guid, definitions);
        for (const API_PropertyDefinition& d : definitions) {
            if (d.definitionType == API_PropertyCustomDefinitionType) {
                guids.Add (d.guid);
            }
        }
    }
    return guids;
}

ImportPropertiesXmlCommand::ImportPropertiesXmlCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String ImportPropertiesXmlCommand::GetName () const
{
    return "ImportPropertiesXml";
}

GS::Optional<GS::UniString> ImportPropertiesXmlCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "xml": { "type": "string", "description": "A Property Manager export (XML) to import." },
            "conflictPolicy": { "$ref": "#/PropertyImportConflictPolicy" }
        },
        "additionalProperties": false,
        "required": [ "xml", "conflictPolicy" ]
    })";
}

GS::Optional<GS::UniString> ImportPropertiesXmlCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResult": { "$ref": "#/ExecutionResult" },
            "created": { "type": "array", "items": { "$ref": "#/GuidId" } },
            "removed": { "type": "array", "items": { "$ref": "#/GuidId" } }
        },
        "additionalProperties": false,
        "required": [ "executionResult", "created", "removed" ]
    })";
}

GS::ObjectState ImportPropertiesXmlCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString xml, policyStr;
    parameters.Get ("xml", xml);
    parameters.Get ("conflictPolicy", policyStr);
    const API_PropertyDefinitionNameConflictResolutionPolicy policy =
        policyStr == "replace" ? API_ReplaceConflictingProperties :
        policyStr == "skip"    ? API_SkipConflictingProperties :
                                 API_AppendConflictingProperties;

    GS::ObjectState response;
    const GS::HashSet<API_Guid> before = AllCustomPropertyGuids ();
    GSErrCode err = NoError;
    ACAPI_CallUndoableCommand ("ImportPropertiesXml", [&]() -> GSErrCode {
        err = ACAPI_Property_Import (xml, policy);
        return err;
    });
    const GS::HashSet<API_Guid> after = AllCustomPropertyGuids ();

    response.Add ("executionResult", err == NoError ? CreateSuccessfulExecutionResult ()
                                                    : CreateFailedExecutionResult (err, err == APIERR_BADPARS ? GS::UniString ("invalid property XML") : DescribeDefinitionChangeError (err)));
    AddGuidDifference (after, before, response.AddList<GS::ObjectState> ("created"));
    AddGuidDifference (before, after, response.AddList<GS::ObjectState> ("removed"));
    return response;
}

GetPropertyValuesOfElementDefaultsCommand::GetPropertyValuesOfElementDefaultsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetPropertyValuesOfElementDefaultsCommand::GetName () const
{
    return "GetPropertyValuesOfElementDefaults";
}

GS::Optional<GS::UniString> GetPropertyValuesOfElementDefaultsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementType": {
                "$ref": "#/ElementType",
                "description": "The element type whose current tool default is read. This is the native tool default of the generic variation of the type, a Favorite counts only after it was applied."
            },
            "properties": {
                "$ref": "#/PropertyIds"
            }
        },
        "additionalProperties": false,
        "required": [
            "elementType",
            "properties"
        ]
    })";
}

GS::Optional<GS::UniString> GetPropertyValuesOfElementDefaultsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyValues": {
                "$ref": "#/PropertyValues",
                "description": "The order is that of the given properties. A property that is not available for the tool default is an error item."
            }
        },
        "additionalProperties": false,
        "required": [
            "propertyValues"
        ]
    })";
}

GS::ObjectState GetPropertyValuesOfElementDefaultsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString elementTypeStr;
    parameters.Get ("elementType", elementTypeStr);
    const API_ElemTypeID elemTypeId = GetElementTypeFromNonLocalizedName (elementTypeStr);
    if (elemTypeId == API_ZombieElemID) {
        return CreateErrorResponse (APIERR_BADPARS,
            GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ()));
    }

    GS::Array<GS::ObjectState> properties;
    parameters.Get ("properties", properties);

    GS::Array<API_Guid> propertyGuids;
    GS::Array<API_PropertyDefinition> propertyDefinitions;
    for (const GS::ObjectState& property : properties) {
        const GS::ObjectState* propertyId = property.Get ("propertyId");
        if (propertyId != nullptr) {
            // A property that does not exist makes Archicad fail the whole call,
            // so only the existing ones are asked for; the others become error items below.
            API_PropertyDefinition definition = {};
            definition.guid = GetGuidFromObjectState (*propertyId);
            if (definition.guid != APINULLGuid && ACAPI_Property_GetPropertyDefinition (definition) == NoError) {
                propertyGuids.Push (definition.guid);
                propertyDefinitions.Push (definition);
            }
        }
    }

    GS::Array<API_Property> fetchedProperties;
    GS::HashTable<API_Guid, GSErrCode> failedProperties;
    GSErrCode err = propertyGuids.IsEmpty () ? NoError :
        CatchArchicadException ([&] { return TAPIR_Element_GetPropertyValuesOfDefaultElemByGuid (elemTypeId, propertyGuids, fetchedProperties); });
    if (err == APIERR_GENERAL) {
        // One property threw: ask for them one by one, so that the others still answer.
        // The single read leaves the definition out, which the value string needs, so the one read above is kept.
        fetchedProperties.Clear ();
        err = NoError;
        for (const API_PropertyDefinition& definition : propertyDefinitions) {
            API_Property property;
            const GSErrCode propertyErr = CatchArchicadException ([&] { return TAPIR_Element_GetPropertyValueOfDefaultElem (elemTypeId, definition.guid, property); });
            if (propertyErr != NoError) {
                if (!failedProperties.ContainsKey (definition.guid)) {
                    failedProperties.Add (definition.guid, propertyErr);
                }
                continue;
            }
            property.definition = definition;
            fetchedProperties.Push (property);
        }
    }
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get property values of the tool default");
    }

    GS::HashTable<API_Guid, const API_Property*> propertyMap;
    for (const API_Property& prop : fetchedProperties) {
        if (!propertyMap.ContainsKey (prop.definition.guid)) {
            propertyMap.Add (prop.definition.guid, &prop);
        }
    }

    GS::ObjectState response;
    const auto& propertyValues = response.AddList<GS::ObjectState> ("propertyValues");

    for (const GS::ObjectState& property : properties) {
        const GS::ObjectState* propertyId = property.Get ("propertyId");
        if (propertyId == nullptr) {
            propertyValues (CreateErrorResponse (APIERR_BADPARS, "The 'propertyId' field is missing"));
            continue;
        }

        const API_Guid propertyGuid = GetGuidFromObjectState (*propertyId);

        if (failedProperties.ContainsKey (propertyGuid)) {
            const GSErrCode propertyErr = failedProperties[propertyGuid];
            propertyValues (CreateErrorResponse (propertyErr, propertyErr == APIERR_GENERAL ? ToolDefaultPropertyThrewMessage : "Failed to get the property value of the tool defaults"));
            continue;
        }
        if (!propertyMap.ContainsKey (propertyGuid)) {
            propertyValues (CreateErrorResponse (APIERR_BADPROPERTY, "Property not found or invalid"));
            continue;
        }

        const API_Property& propertyValue = *propertyMap[propertyGuid];
        if (propertyValue.status == API_Property_NotAvailable || propertyValue.status == API_Property_NotEvaluated) {
            propertyValues (CreateErrorResponse (APIERR_BADPROPERTY, "Not available or not evaluated property"));
            continue;
        }

        GS::UniString propertyValueString;
        err = GetPropertyValueString (propertyValue, propertyValueString);

        if (err != NoError) {
            propertyValues (CreateErrorResponse (err, "Failed to get property value as string"));
            continue;
        }

        propertyValues (GS::ObjectState ("propertyValue", GS::ObjectState ("value", propertyValueString)));
    }

    return response;
}

ModifyPropertyValueOfElementsCommand::ModifyPropertyValueOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyPropertyValueOfElementsCommand::GetName () const
{
    return "ModifyPropertyValueOfElements";
}

GS::Optional<GS::UniString> ModifyPropertyValueOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements to set the value on. The property must be available for every one of them."
            },
            "propertyId": {
                "$ref": "#/PropertyId"
            },
            "propertyValue": {
                "$ref": "#/PropertyValue"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements",
            "propertyId",
            "propertyValue"
        ]
    })";
}

GS::Optional<GS::UniString> ModifyPropertyValueOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState ModifyPropertyValueOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::Array<API_Guid> elemGuids;
    for (const GS::ObjectState& element : elements) {
        const API_Guid elemGuid = GetGuidFromElementsArrayItem (element);
        if (elemGuid == APINULLGuid) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing or invalid");
        }
        elemGuids.Push (elemGuid);
    }
    if (elemGuids.IsEmpty ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "elements is empty");
    }

    const GS::ObjectState* propertyId = parameters.Get ("propertyId");
    if (propertyId == nullptr) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "propertyId is missing");
    }

    const GS::ObjectState* propertyValue = parameters.Get ("propertyValue");
    GS::UniString propertyValueDisplayString;
    if (propertyValue == nullptr || !propertyValue->Get ("value", propertyValueDisplayString)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "value is missing from propertyValue");
    }

    API_PropertyDefinition definition;
    definition.guid = GetGuidFromObjectState (*propertyId);
    GSErrCode err = ACAPI_Property_GetPropertyDefinition (definition);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "property not found");
    }

    API_Property property;
    property.definition = definition;
    property.isDefault = false;
    property.status = API_Property_HasValue;
    property.value.variantStatus = API_VariantStatusNormal;

    PropertyConversionUtils conversionUtils;
    err = SetPropertyValueFromText (propertyValueDisplayString, conversionUtils, &property);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "the value cannot be converted to the type of the property");
    }

    // The value is set on every element or on none, so all of them are marked changed for the
    // notification clients when it succeeds.
    ElementChangeReporter changeReporter (elemGuids);

    err = CallUndoableCommand ("ModifyPropertyValueOfElementsCommand", [&]() -> GSErrCode {
#ifdef ServerMainVers_2700
        return ACAPI_Property_ModifyPropertyValue (property, elemGuids);
#else
        return ACAPI_ElementList_ModifyPropertyValue (property, elemGuids);
#endif
    });

    if (err == NoError) {
        for (const API_Guid& elemGuid : elemGuids) {
            changeReporter.MarkChanged (elemGuid);
        }
    }
    changeReporter.Report ();

    return err == NoError
        ? CreateSuccessfulExecutionResult ()
        : CreateFailedExecutionResult (err, "Failed to set the property value, no element was changed. The property may not be available for every given element.");
}

GetPropertyExpressionReferencesCommand::GetPropertyExpressionReferencesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetPropertyExpressionReferencesCommand::GetName () const
{
    return "GetPropertyExpressionReferences";
}

GS::Optional<GS::UniString> GetPropertyExpressionReferencesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyIds": {
                "$ref": "#/PropertyIds"
            }
        },
        "additionalProperties": false,
        "required": [
            "propertyIds"
        ]
    })";
}

GS::Optional<GS::UniString> GetPropertyExpressionReferencesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "references": {
                "type": "array",
                "description": "One item for each property, in the order of the input: its expression reference, or an error.",
                "items": {
                    "oneOf": [
                        {
                            "type": "object",
                            "properties": {
                                "reference": {
                                    "type": "string",
                                    "description": "The string that refers to the property in a property expression."
                                }
                            },
                            "additionalProperties": false,
                            "required": [
                                "reference"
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
            "references"
        ]
    })";
}

GS::ObjectState GetPropertyExpressionReferencesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> propertyIds;
    parameters.Get ("propertyIds", propertyIds);

    GS::ObjectState response;
    const auto& references = response.AddList<GS::ObjectState> ("references");

    for (const GS::ObjectState& p : propertyIds) {
        const GS::ObjectState* propertyId = p.Get ("propertyId");
        if (propertyId == nullptr) {
            references (CreateErrorResponse (APIERR_BADPARS, "propertyId is missing"));
            continue;
        }

        API_PropertyDefinition definition;
        definition.guid = GetGuidFromObjectState (*propertyId);
        GSErrCode err = ACAPI_Property_GetPropertyDefinition (definition);
        if (err != NoError) {
            references (CreateErrorResponse (err, "property not found"));
            continue;
        }

        GS::UniString reference;
        err = ACAPI_Property_GetPropertyExprReferenceString (&definition, &reference);
        if (err != NoError) {
            references (CreateErrorResponse (err, "failed to get the expression reference of the property"));
            continue;
        }

        references (GS::ObjectState ("reference", reference));
    }

    return response;
}

CheckPropertyValuesCommand::CheckPropertyValuesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CheckPropertyValuesCommand::GetName () const
{
    return "CheckPropertyValues";
}

GS::Optional<GS::UniString> CheckPropertyValuesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyValues": {
                "type": "array",
                "description": "The values to check, each with the property definition it is checked against.",
                "items": {
                    "$ref": "#/PropertyValueCheckInput"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "propertyValues"
        ]
    })";
}

GS::Optional<GS::UniString> CheckPropertyValuesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "results": {
                "type": "array",
                "description": "One item for each value, in the order of the input: whether it is acceptable, or an error if the property was not found.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/PropertyValueCheck"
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
            "results"
        ]
    })";
}

GS::ObjectState CheckPropertyValuesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> propertyValues;
    parameters.Get ("propertyValues", propertyValues);

    GS::ObjectState response;
    const auto& results = response.AddList<GS::ObjectState> ("results");

    PropertyConversionUtils conversionUtils;

    for (const GS::ObjectState& item : propertyValues) {
        const GS::ObjectState* propertyId = item.Get ("propertyId");
        if (propertyId == nullptr) {
            results (CreateErrorResponse (APIERR_BADPARS, "propertyId is missing"));
            continue;
        }

        const GS::ObjectState* propertyValue = item.Get ("propertyValue");
        GS::UniString propertyValueDisplayString;
        if (propertyValue == nullptr || !propertyValue->Get ("value", propertyValueDisplayString)) {
            results (CreateErrorResponse (APIERR_BADPARS, "value is missing from propertyValue"));
            continue;
        }

        API_PropertyDefinition definition;
        definition.guid = GetGuidFromObjectState (*propertyId);
        GSErrCode err = ACAPI_Property_GetPropertyDefinition (definition);
        if (err != NoError) {
            results (CreateErrorResponse (err, "property not found"));
            continue;
        }

        API_Property property;
        property.definition = definition;
        property.isDefault = false;
        property.status = API_Property_HasValue;
        property.value.variantStatus = API_VariantStatusNormal;

        err = SetPropertyValueFromText (propertyValueDisplayString, conversionUtils, &property);
        if (err != NoError) {
            GS::ObjectState result = CreateErrorResponse (err, "the value cannot be converted to the type of the property");
            result.Add ("isValid", false);
            results (result);
            continue;
        }

        results (GS::ObjectState ("isValid", ACAPI_Property_IsValidValue (property.value, property.definition)));
    }

    return response;
}

GetPropertyEditabilityCommand::GetPropertyEditabilityCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetPropertyEditabilityCommand::GetName () const
{
    return "GetPropertyEditability";
}

GS::Optional<GS::UniString> GetPropertyEditabilityCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "properties": {
                "$ref": "#/PropertyIds"
            },
            "elements": {
                "$ref": "#/Elements",
                "description": "Checks whether the value of each property can be modified for these elements, and whether each property is visible for them."
            },
            "elementTypes": {
                "type": "array",
                "description": "Checks whether the value of each property can be modified in the tool default of these element types.",
                "items": {
                    "$ref": "#/ElementType"
                }
            },
            "propertyDefinitionDefaults": {
                "type": "boolean",
                "description": "When true, checks whether the default value of each property definition can be modified. This is the default value of the property definition itself, not the tool default of an element type."
            }
        },
        "additionalProperties": false,
        "required": [
            "properties"
        ]
    })";
}

GS::Optional<GS::UniString> GetPropertyEditabilityCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "description": "Only the lists that were asked for are present.",
        "properties": {
            "editabilityOfElements": {
                "type": "array",
                "description": "Present when elements were given. The order of the outer list is that of the given elements. The order of the inner lists are that of the given properties.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/ElementPropertyEditabilityResult"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            },
            "editabilityOfElementTypeDefaults": {
                "type": "array",
                "description": "Present when elementTypes were given. The order of the outer list is that of the given element types. The order of the inner lists are that of the given properties.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/ToolDefaultPropertyEditabilityResult"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            },
            "editabilityOfPropertyDefinitionDefaults": {
                "type": "array",
                "description": "Present when propertyDefinitionDefaults is true. The order is that of the given properties.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "type": "object",
                            "properties": {
                                "editable": {
                                    "type": "boolean",
                                    "description": "Whether the default value of the property definition can be modified."
                                }
                            },
                            "additionalProperties": false,
                            "required": [
                                "editable"
                            ]
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false
    })";
}

GS::ObjectState GetPropertyEditabilityCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> properties;
    parameters.Get ("properties", properties);

    GS::Array<GS::ObjectState> elements;
    const bool hasElements = parameters.Get ("elements", elements);

    GS::Array<GS::UniString> elementTypes;
    const bool hasElementTypes = parameters.Get ("elementTypes", elementTypes);

    bool propertyDefinitionDefaults = false;
    parameters.Get ("propertyDefinitionDefaults", propertyDefinitionDefaults);

    // The editability functions return a plain bool, so an unknown property or element
    // would look like a locked one. Check every identifier first and report it as an error.
    GS::Array<API_Guid> propertyGuids;
    GS::Array<GS::Optional<GS::ObjectState>> propertyErrors;
    for (const GS::ObjectState& property : properties) {
        const GS::ObjectState* propertyId = property.Get ("propertyId");
        if (propertyId == nullptr) {
            propertyGuids.Push (APINULLGuid);
            propertyErrors.Push (CreateErrorResponse (APIERR_BADPARS, "The 'propertyId' field is missing"));
            continue;
        }

        API_PropertyDefinition definition = {};
        definition.guid = GetGuidFromObjectState (*propertyId);
        propertyGuids.Push (definition.guid);
        if (definition.guid == APINULLGuid || ACAPI_Property_GetPropertyDefinition (definition) != NoError) {
            propertyErrors.Push (CreateErrorResponse (APIERR_BADPROPERTY, "Property not found or invalid"));
            continue;
        }
        propertyErrors.Push (GS::NoValue);
    }

    GS::ObjectState response;

    if (hasElements) {
        const auto& editabilityOfElements = response.AddList<GS::ObjectState> ("editabilityOfElements");
        for (const GS::ObjectState& element : elements) {
            const GS::ObjectState* elementId = element.Get ("elementId");
            if (elementId == nullptr) {
                editabilityOfElements (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            const API_Guid elemGuid = GetGuidFromObjectState (*elementId);
            API_Elem_Head elemHead;
            if (elemGuid == APINULLGuid || !LoadElementHeaderByGuid (elemGuid, elemHead)) {
                editabilityOfElements (CreateErrorResponse (APIERR_BADID, "Element not found"));
                continue;
            }

            GS::ObjectState editabilityOfElement;
            const auto& propertyEditabilities = editabilityOfElement.AddList<GS::ObjectState> ("propertyEditabilities");
            for (UIndex i = 0; i < propertyGuids.GetSize (); ++i) {
                if (propertyErrors[i].HasValue ()) {
                    propertyEditabilities (propertyErrors[i].Get ());
                    continue;
                }

                GS::ObjectState editability;
                editability.Add ("editable", ACAPI_Element_IsPropertyDefinitionValueEditable (elemGuid, propertyGuids[i]));
                editability.Add ("visible", ACAPI_Element_IsPropertyDefinitionVisible (elemGuid, propertyGuids[i]));
                propertyEditabilities (editability);
            }
            editabilityOfElements (editabilityOfElement);
        }
    }

    if (hasElementTypes) {
        const auto& editabilityOfElementTypeDefaults = response.AddList<GS::ObjectState> ("editabilityOfElementTypeDefaults");
        for (const GS::UniString& elementTypeStr : elementTypes) {
            const API_ElemTypeID elemTypeId = GetElementTypeFromNonLocalizedName (elementTypeStr);
            if (elemTypeId == API_ZombieElemID) {
                editabilityOfElementTypeDefaults (CreateErrorResponse (APIERR_BADPARS,
                    GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ())));
                continue;
            }

#ifdef ServerMainVers_2600
            const API_ElemType elemType (elemTypeId);
            GS::ObjectState editabilityOfElementTypeDefault;
            const auto& propertyEditabilities = editabilityOfElementTypeDefault.AddList<GS::ObjectState> ("propertyEditabilities");
            for (UIndex i = 0; i < propertyGuids.GetSize (); ++i) {
                if (propertyErrors[i].HasValue ()) {
                    propertyEditabilities (propertyErrors[i].Get ());
                    continue;
                }

                propertyEditabilities (GS::ObjectState ("editable", ACAPI_Element_IsPropertyDefinitionValueEditableDefault (elemType, propertyGuids[i])));
            }
            editabilityOfElementTypeDefaults (editabilityOfElementTypeDefault);
#else
            editabilityOfElementTypeDefaults (CreateErrorResponse (APIERR_NOTSUPPORTED, "Tool default editability is available from Archicad 26."));
#endif
        }
    }

    if (propertyDefinitionDefaults) {
        const auto& editabilityOfPropertyDefinitionDefaults = response.AddList<GS::ObjectState> ("editabilityOfPropertyDefinitionDefaults");
        for (UIndex i = 0; i < propertyGuids.GetSize (); ++i) {
            if (propertyErrors[i].HasValue ()) {
                editabilityOfPropertyDefinitionDefaults (propertyErrors[i].Get ());
                continue;
            }

            // APINULLGuid as the element checks the default value of the property definition.
            editabilityOfPropertyDefinitionDefaults (GS::ObjectState ("editable", ACAPI_Element_IsPropertyDefinitionValueEditable (APINULLGuid, propertyGuids[i])));
        }
    }

    return response;
}

GetPropertyAvailabilityOfDefaultsCommand::GetPropertyAvailabilityOfDefaultsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetPropertyAvailabilityOfDefaultsCommand::GetName () const
{
    return "GetPropertyAvailabilityOfDefaults";
}

GS::Optional<GS::UniString> GetPropertyAvailabilityOfDefaultsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementType": {
                "$ref": "#/ElementType",
                "description": "The element type whose current tool default is checked. This is the native tool default, a Favorite counts only after it was applied."
            },
            "properties": {
                "$ref": "#/PropertyIds"
            }
        },
        "additionalProperties": false,
        "required": [
            "elementType",
            "properties"
        ]
    })";
}

GS::Optional<GS::UniString> GetPropertyAvailabilityOfDefaultsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "propertyAvailabilities": {
                "type": "array",
                "description": "The order is that of the given properties.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/DefaultPropertyAvailability"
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
            "propertyAvailabilities"
        ]
    })";
}

GS::ObjectState GetPropertyAvailabilityOfDefaultsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString elementTypeStr;
    parameters.Get ("elementType", elementTypeStr);
    const API_ElemTypeID elemTypeId = GetElementTypeFromNonLocalizedName (elementTypeStr);
    if (elemTypeId == API_ZombieElemID) {
        return CreateErrorResponse (APIERR_BADPARS,
            GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ()));
    }

#ifdef ServerMainVers_2600
    GS::Array<GS::ObjectState> properties;
    parameters.Get ("properties", properties);

    const API_ElemType elemType (elemTypeId);

    GS::ObjectState response;
    const auto& propertyAvailabilities = response.AddList<GS::ObjectState> ("propertyAvailabilities");
    for (const GS::ObjectState& property : properties) {
        const GS::ObjectState* propertyId = property.Get ("propertyId");
        if (propertyId == nullptr) {
            propertyAvailabilities (CreateErrorResponse (APIERR_BADPARS, "The 'propertyId' field is missing"));
            continue;
        }

        // The availability functions return a plain bool, so an unknown property would
        // look like an unavailable one. Check it first and report it as an error.
        API_PropertyDefinition definition = {};
        definition.guid = GetGuidFromObjectState (*propertyId);
        if (definition.guid == APINULLGuid || ACAPI_Property_GetPropertyDefinition (definition) != NoError) {
            propertyAvailabilities (CreateErrorResponse (APIERR_BADPROPERTY, "Property not found or invalid"));
            continue;
        }

        GS::ObjectState availability;
        availability.Add ("available", ACAPI_Element_IsPropertyDefinitionAvailableDefault (elemType, definition.guid));
        availability.Add ("visible", ACAPI_Element_IsPropertyDefinitionVisibleDefault (elemType, definition.guid));
        propertyAvailabilities (availability);
    }
    return response;
#else
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "Property availability of tool defaults is available from Archicad 26.");
#endif
}

#ifndef ServerMainVers_2800
static bool GetPropertyAvailabilityParameters (const GS::ObjectState& parameters, GS::Array<API_Guid>& elemGuids, API_PropertyDefinition& definition, GS::ObjectState& failedResult)
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    for (const GS::ObjectState& element : elements) {
        const API_Guid elemGuid = GetGuidFromElementsArrayItem (element);
        if (elemGuid == APINULLGuid) {
            failedResult = CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing or invalid");
            return false;
        }
        elemGuids.Push (elemGuid);
    }
    if (elemGuids.IsEmpty ()) {
        failedResult = CreateFailedExecutionResult (APIERR_BADPARS, "elements is empty");
        return false;
    }

    const GS::ObjectState* propertyId = parameters.Get ("propertyId");
    if (propertyId == nullptr) {
        failedResult = CreateFailedExecutionResult (APIERR_BADPARS, "propertyId is missing");
        return false;
    }

    definition.guid = GetGuidFromObjectState (*propertyId);
    GSErrCode err = ACAPI_Property_GetPropertyDefinition (definition);
    if (err != NoError) {
        failedResult = CreateFailedExecutionResult (err, "property not found");
        return false;
    }
    return true;
}
#endif

MakePropertyAvailableForElementsCommand::MakePropertyAvailableForElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String MakePropertyAvailableForElementsCommand::GetName () const
{
    return "MakePropertyAvailableForElements";
}

GS::Optional<GS::UniString> MakePropertyAvailableForElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements to make the property available for."
            },
            "propertyId": {
                "$ref": "#/PropertyId"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements",
            "propertyId"
        ]
    })";
}

GS::Optional<GS::UniString> MakePropertyAvailableForElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState MakePropertyAvailableForElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifndef ServerMainVers_2800
    GS::Array<API_Guid> elemGuids;
    API_PropertyDefinition definition;
    GS::ObjectState failedResult;
    if (!GetPropertyAvailabilityParameters (parameters, elemGuids, definition, failedResult)) {
        return failedResult;
    }

    GSErrCode err = CallUndoableCommand ("MakePropertyAvailableForElements", [&]() -> GSErrCode {
#ifdef ServerMainVers_2700
        return ACAPI_Property_AddProperty (definition, elemGuids);
#else
        return ACAPI_ElementList_AddProperty (definition, elemGuids);
#endif
    });

    return err == NoError
        ? CreateSuccessfulExecutionResult ()
        : CreateFailedExecutionResult (err, "Failed to make the property available for the given elements.");
#else
    UNUSED_PARAMETER (parameters);
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "This command is available only in Archicad 25, 26 and 27. The Archicad API of later versions has no function to change the availability of a property for elements directly.");
#endif
}

MakePropertyUnavailableForElementsCommand::MakePropertyUnavailableForElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String MakePropertyUnavailableForElementsCommand::GetName () const
{
    return "MakePropertyUnavailableForElements";
}

GS::Optional<GS::UniString> MakePropertyUnavailableForElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements to make the property unavailable for."
            },
            "propertyId": {
                "$ref": "#/PropertyId"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements",
            "propertyId"
        ]
    })";
}

GS::Optional<GS::UniString> MakePropertyUnavailableForElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState MakePropertyUnavailableForElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifndef ServerMainVers_2800
    GS::Array<API_Guid> elemGuids;
    API_PropertyDefinition definition;
    GS::ObjectState failedResult;
    if (!GetPropertyAvailabilityParameters (parameters, elemGuids, definition, failedResult)) {
        return failedResult;
    }

    GSErrCode err = CallUndoableCommand ("MakePropertyUnavailableForElements", [&]() -> GSErrCode {
#ifdef ServerMainVers_2700
        return ACAPI_Property_DeleteProperty (definition.guid, elemGuids);
#else
        return ACAPI_ElementList_DeleteProperty (definition.guid, elemGuids);
#endif
    });

    return err == NoError
        ? CreateSuccessfulExecutionResult ()
        : CreateFailedExecutionResult (err, "Failed to make the property unavailable for the given elements.");
#else
    UNUSED_PARAMETER (parameters);
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "This command is available only in Archicad 25, 26 and 27. The Archicad API of later versions has no function to change the availability of a property for elements directly.");
#endif
}

SearchPropertiesCommand::SearchPropertiesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SearchPropertiesCommand::GetName () const
{
    return "SearchProperties";
}

GS::Optional<GS::UniString> SearchPropertiesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "query": {
                "type": "string",
                "description": "Case-insensitive substring to search in property name or property group name."
            },
            "propertyGroup": {
                "type": "string",
                "description": "Optional case-insensitive substring to filter by property group name."
            },
            "propertyType": {
                "$ref": "#/PropertyType",
                "description": "Optional filter by property definition type."
            },
            "valueType": {
                "type": "string",
                "description": "Optional filter by property value type.",
                "enum": ["Integer", "Real", "String", "Boolean", "Guid"]
            },
            "collectionType": {
                "type": "string",
                "description": "Optional filter by property collection type.",
                "enum": ["Single", "List", "SingleChoiceEnumeration", "MultipleChoiceEnumeration"]
            },
            "includeEnumValues": {
                "type": "boolean",
                "description": "If true, includes possibleEnumValues for enumeration properties. Default is false to minimize token footprint."
            },
            "includeAvailability": {
                "type": "boolean",
                "description": "If true, includes classification availability. Default is false to minimize token footprint."
            },
            "limit": {
                "type": "integer",
                "description": "Maximum number of matching properties to return.",
                "minimum": 1
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> SearchPropertiesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "properties": {
                "type": "array",
                "description": "A list of property details matching the search criteria.",
                "items": {
                    "$ref": "#/PropertyDetails"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "properties"
        ]
    })";
}

GS::ObjectState SearchPropertiesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString query;
    bool hasQuery = parameters.Get ("query", query) && !query.IsEmpty ();
    GS::UniString queryLower = hasQuery ? GetLowerCasedString (query) : GS::EmptyUniString;

    GS::UniString propertyGroupFilter;
    bool hasGroupFilter = parameters.Get ("propertyGroup", propertyGroupFilter) && !propertyGroupFilter.IsEmpty ();
    GS::UniString groupFilterLower = hasGroupFilter ? GetLowerCasedString (propertyGroupFilter) : GS::EmptyUniString;

    GS::UniString propertyTypeFilter;
    bool hasPropertyTypeFilter = parameters.Get ("propertyType", propertyTypeFilter) && !propertyTypeFilter.IsEmpty ();

    GS::UniString valueTypeFilter;
    bool hasValueTypeFilter = parameters.Get ("valueType", valueTypeFilter) && !valueTypeFilter.IsEmpty ();

    GS::UniString collectionTypeFilter;
    bool hasCollectionTypeFilter = parameters.Get ("collectionType", collectionTypeFilter) && !collectionTypeFilter.IsEmpty ();

    bool includeEnumValues = false;
    parameters.Get ("includeEnumValues", includeEnumValues);

    bool includeAvailability = false;
    parameters.Get ("includeAvailability", includeAvailability);

    Int32 limit = 0;
    bool hasLimit = parameters.Get ("limit", limit) && limit > 0;

    GS::ObjectState response;
    auto propertyAdder = response.AddList<GS::ObjectState> ("properties");

    GS::Array<API_PropertyGroup> groups;
    ACAPI_Property_GetPropertyGroups (groups);

    Int32 matchCount = 0;

    for (const API_PropertyGroup& group : groups) {
        if (hasLimit && matchCount >= limit) {
            break;
        }

        const GS::UniString groupNameLower = GetLowerCasedString (group.name);
        if (hasGroupFilter && !groupNameLower.Contains (groupFilterLower)) {
            continue;
        }

        const bool groupMatchesQuery = hasQuery && groupNameLower.Contains (queryLower);

        GS::Array<API_PropertyDefinition> definitions;
        ACAPI_Property_GetPropertyDefinitions (group.guid, definitions);

        for (const API_PropertyDefinition& definition : definitions) {
            if (hasLimit && matchCount >= limit) {
                break;
            }

            const GS::UniString propTypeStr = GetPropertyTypeString (definition.definitionType);
            if (hasPropertyTypeFilter && propTypeStr != propertyTypeFilter) {
                continue;
            }

            const GS::UniString valTypeStr = GetPropertyTypeString (definition.valueType);
            if (hasValueTypeFilter && valTypeStr != valueTypeFilter) {
                continue;
            }

            const GS::UniString collTypeStr = GetPropertyTypeString (definition.collectionType);
            if (hasCollectionTypeFilter && collTypeStr != collectionTypeFilter) {
                continue;
            }

            if (hasQuery) {
                const GS::UniString propNameLower = GetLowerCasedString (definition.name);
                if (!groupMatchesQuery && !propNameLower.Contains (queryLower)) {
                    continue;
                }
            }

            propertyAdder (CreatePropertyDetailsObjectState (definition, group, includeAvailability, includeEnumValues));
            matchCount++;
        }
    }

    return response;
}
