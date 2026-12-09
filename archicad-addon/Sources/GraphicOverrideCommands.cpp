#include "GraphicOverrideCommands.hpp"
#include "GraphicOverrideCriterion.hpp"

#ifdef ServerMainVers_2700

namespace {

GS::ObjectState CreateColorObjectState (const API_RGBColor& rgb)
{
    return GS::ObjectState ("red", rgb.f_red, "green", rgb.f_green, "blue", rgb.f_blue);
}

GS::ObjectState CreateFillTypesObjectState (const API_OverriddenFillType& fillType)
{
    return GS::ObjectState ("cutFill", fillType.overrideCutFill, "coverFill", fillType.overrideCoverFill, "draftingFill", fillType.overrideDraftingFill);
}

API_OverriddenFillType GetFillTypesFromObjectState (const GS::ObjectState& os)
{
    API_OverriddenFillType fillType = {};
    os.Get ("cutFill", fillType.overrideCutFill);
    os.Get ("coverFill", fillType.overrideCoverFill);
    os.Get ("draftingFill", fillType.overrideDraftingFill);
    return fillType;
}

// An override given without its ...AppliesTo object applies to every fill.
API_OverriddenFillType GetAllFillTypes ()
{
    API_OverriddenFillType fillType = {};
    fillType.overrideCutFill = true;
    fillType.overrideCoverFill = true;
    fillType.overrideDraftingFill = true;
    return fillType;
}

GS::ObjectState CreateSurfaceTypesObjectState (const API_OverriddenSurfaceType& surfaceType)
{
    return GS::ObjectState ("cutSurface", surfaceType.overrideCutSurface, "uncutSurface", surfaceType.overrideUncutSurface);
}

API_OverriddenSurfaceType GetSurfaceTypesFromObjectState (const GS::ObjectState& os)
{
    API_OverriddenSurfaceType surfaceType = {};
    os.Get ("cutSurface", surfaceType.overrideCutSurface);
    os.Get ("uncutSurface", surfaceType.overrideUncutSurface);
    return surfaceType;
}

// An override given without its ...AppliesTo object applies to every surface.
API_OverriddenSurfaceType GetAllSurfaceTypes ()
{
    API_OverriddenSurfaceType surfaceType = {};
    surfaceType.overrideCutSurface = true;
    surfaceType.overrideUncutSurface = true;
    return surfaceType;
}

void AddAttributeIfOverridden (GS::ObjectState& os, const char* fieldName, API_AttrTypeID typeID, const API_OverriddenAttribute& attribute)
{
    if (attribute.hasValue) {
        os.Add (fieldName, CreateGuidObjectState (GetAttributeGuidFromIndex (typeID, attribute.value)));
    }
}

GSErrCode GetAttributeFromField (const GS::ObjectState& os, const char* fieldName, API_AttrTypeID typeID, API_AttributeIndex& index, GS::UniString& errorMessage)
{
    const GS::ObjectState* attributeId = os.Get (fieldName);
    if (attributeId == nullptr) {
        errorMessage = GS::UniString::Printf ("The attribute in '%s' is not an attribute identifier.", fieldName);
        return APIERR_BADPARS;
    }
    const API_Guid guid = GetGuidFromObjectState (*attributeId);
    index = GetAttributeIndexFromGuid (typeID, guid);
    if (guid == APINULLGuid || GetAttributeGuidFromIndex (typeID, index) != guid) {
        errorMessage = GS::UniString::Printf ("The attribute in '%s' does not exist or has the wrong type.", fieldName);
        return APIERR_BADPARS;
    }
    return NoError;
}

GS::ObjectState CreateStyleObjectState (const API_OverrideRuleStyle& style)
{
    GS::ObjectState os;
    AddAttributeIfOverridden (os, "lineType", API_LinetypeID, style.lineType);
    if (style.lineMarkerTextPen.hasValue) {
        os.Add ("lineMarkerTextPen", static_cast<Int32> (style.lineMarkerTextPen.value));
    }
    AddAttributeIfOverridden (os, "fillType", API_FilltypeID, style.fillOverride);
    os.Add ("fillTypeAppliesTo", CreateFillTypesObjectState (style.fillType));
    if (style.fillForegroundPenOverride.hasValue) {
        os.Add ("fillForegroundPen", static_cast<Int32> (style.fillForegroundPenOverride.value));
    }
    os.Add ("fillForegroundPenAppliesTo", CreateFillTypesObjectState (style.fillTypeForegroundPen));
    if (style.fillBackgroundPenOverride.hasValue) {
        const auto& background = style.fillBackgroundPenOverride.value;
        if (background.IsType<API_PenIndex> ()) {
            os.Add ("fillBackgroundPen", static_cast<Int32> (background.Get<API_PenIndex> ()));
        } else {
            os.Add ("fillBackgroundColor", CreateColorObjectState (background.Get<API_RGBColor> ()));
        }
    }
    os.Add ("fillBackgroundPenAppliesTo", CreateFillTypesObjectState (style.fillTypeBackgroundPen));
    if (style.surfaceOverride.hasValue) {
        const auto& surface = style.surfaceOverride.value;
        if (surface.IsType<API_AttributeIndex> ()) {
            os.Add ("surface", CreateGuidObjectState (GetAttributeGuidFromIndex (API_MaterialID, surface.Get<API_AttributeIndex> ())));
        } else {
            os.Add ("surfaceColor", CreateColorObjectState (surface.Get<API_RGBColor> ()));
        }
    }
    os.Add ("surfaceAppliesTo", CreateSurfaceTypesObjectState (style.surfaceType));
    os.Add ("showSkinSeparators", style.showSkinSeparators);
    os.Add ("overridePenColorAndThickness", style.overridePenColorAndThickness);
    os.Add ("hiddenContours", CreateSurfaceTypesObjectState (style.hiddenContours));
    os.Add ("overrideContours", style.overrideContours);
    return os;
}

// A rule does not name its group; the group is given when it is known. With includeCriterion the
// criterion is also given as structured conditions, when its XML is in the format Archicad keeps.
GS::ObjectState CreateRuleObjectState (const API_OverrideRule& rule, const GS::Optional<GS::UniString>& ruleGroupName, bool includeCriterion)
{
    GS::ObjectState ruleOs (
        "graphicOverrideRuleId", CreateGuidObjectState (rule.guid),
        "name", rule.name,
        "criterionXML", rule.criterionXML,
        "style", CreateStyleObjectState (rule.style));
    if (ruleGroupName.HasValue ()) {
        ruleOs.Add ("ruleGroupName", ruleGroupName.Get ());
    }
    GS::ObjectState criterion;
    if (includeCriterion && GraphicOverrideCriterionFromXML (rule.criterionXML, criterion)) {
        ruleOs.Add ("criterion", criterion);
    }
    return ruleOs;
}

GSErrCode GetStyleFromObjectState (const GS::ObjectState& os, API_OverrideRuleStyle& style, GS::UniString& errorMessage)
{
    style = {};
    API_AttributeIndex index = {};
    Int32 pen = 0;
    API_RGBColor color = {};
    const GS::ObjectState* fieldOs = nullptr;

    if (os.Contains ("lineType")) {
        GSErrCode err = GetAttributeFromField (os, "lineType", API_LinetypeID, index, errorMessage);
        if (err != NoError) {
            return err;
        }
        style.lineType = index;
    }
    if (os.Get ("lineMarkerTextPen", pen)) {
        style.lineMarkerTextPen = static_cast<API_PenIndex> (pen);
    }
    if (os.Contains ("fillType")) {
        GSErrCode err = GetAttributeFromField (os, "fillType", API_FilltypeID, index, errorMessage);
        if (err != NoError) {
            return err;
        }
        style.fillOverride = index;
    }
    if ((fieldOs = os.Get ("fillTypeAppliesTo")) != nullptr) {
        style.fillType = GetFillTypesFromObjectState (*fieldOs);
    } else if (style.fillOverride.hasValue) {
        style.fillType = GetAllFillTypes ();
    }
    if (os.Get ("fillForegroundPen", pen)) {
        style.fillForegroundPenOverride = static_cast<API_PenIndex> (pen);
    }
    if ((fieldOs = os.Get ("fillForegroundPenAppliesTo")) != nullptr) {
        style.fillTypeForegroundPen = GetFillTypesFromObjectState (*fieldOs);
    } else if (style.fillForegroundPenOverride.hasValue) {
        style.fillTypeForegroundPen = GetAllFillTypes ();
    }
    if (os.Contains ("fillBackgroundPen") && os.Contains ("fillBackgroundColor")) {
        errorMessage = "Give either 'fillBackgroundPen' or 'fillBackgroundColor', not both.";
        return APIERR_BADPARS;
    }
    if (os.Get ("fillBackgroundPen", pen)) {
        APIVariant<API_PenIndex, API_RGBColor> background;
        background = static_cast<API_PenIndex> (pen);
        style.fillBackgroundPenOverride = background;
    } else if (GetColor (os, "fillBackgroundColor", color)) {
        APIVariant<API_PenIndex, API_RGBColor> background;
        background = color;
        style.fillBackgroundPenOverride = background;
    }
    if ((fieldOs = os.Get ("fillBackgroundPenAppliesTo")) != nullptr) {
        style.fillTypeBackgroundPen = GetFillTypesFromObjectState (*fieldOs);
    } else if (style.fillBackgroundPenOverride.hasValue) {
        style.fillTypeBackgroundPen = GetAllFillTypes ();
    }
    if (os.Contains ("surface") && os.Contains ("surfaceColor")) {
        errorMessage = "Give either 'surface' or 'surfaceColor', not both.";
        return APIERR_BADPARS;
    }
    if (os.Contains ("surface")) {
        GSErrCode err = GetAttributeFromField (os, "surface", API_MaterialID, index, errorMessage);
        if (err != NoError) {
            return err;
        }
        APIVariant<API_AttributeIndex, API_RGBColor> surface;
        surface = index;
        style.surfaceOverride = surface;
    } else if (GetColor (os, "surfaceColor", color)) {
        APIVariant<API_AttributeIndex, API_RGBColor> surface;
        surface = color;
        style.surfaceOverride = surface;
    }
    if ((fieldOs = os.Get ("surfaceAppliesTo")) != nullptr) {
        style.surfaceType = GetSurfaceTypesFromObjectState (*fieldOs);
    } else if (style.surfaceOverride.hasValue) {
        style.surfaceType = GetAllSurfaceTypes ();
    }
    os.Get ("showSkinSeparators", style.showSkinSeparators);
    os.Get ("overridePenColorAndThickness", style.overridePenColorAndThickness);
    if ((fieldOs = os.Get ("hiddenContours")) != nullptr) {
        style.hiddenContours = GetSurfaceTypesFromObjectState (*fieldOs);
    }
    os.Get ("overrideContours", style.overrideContours);
    return NoError;
}

// Finds a rule group by name; ruleIds, when given, receives its rules in their order.
bool FindRuleGroupByName (const GS::UniString& name, API_Guid& ruleGroupGuid, GS::Array<API_Guid>* ruleIds = nullptr)
{
    GS::Array<API_Guid> ruleGroupIds;
    if (ACAPI_GraphicalOverride_GetOverrideRuleGroupList (ruleGroupIds) != NoError) {
        return false;
    }
    for (const API_Guid& ruleGroupId : ruleGroupIds) {
        API_OverrideRuleGroup ruleGroup = {};
        ruleGroup.guid = ruleGroupId;
        GS::Array<API_Guid> groupRuleIds;
        if (ACAPI_GraphicalOverride_GetOverrideRuleGroup (ruleGroup, &groupRuleIds) == NoError && ruleGroup.name == name) {
            ruleGroupGuid = ruleGroup.guid;
            if (ruleIds != nullptr) {
                *ruleIds = groupRuleIds;
            }
            return true;
        }
    }
    return false;
}

// The rule functions may crash Archicad when given the guid of something that exists but is not a rule,
// e.g. an element, so a guid is checked against the rule list and the rules of the rule groups first.
bool IsGraphicOverrideRule (const API_Guid& guid)
{
    if (guid == APINULLGuid) {
        return false;
    }
    GS::Array<API_Guid> ruleIds;
    if (ACAPI_GraphicalOverride_GetOverrideRuleList (ruleIds) == NoError && ruleIds.Contains (guid)) {
        return true;
    }
    GS::Array<API_Guid> ruleGroupIds;
    if (ACAPI_GraphicalOverride_GetOverrideRuleGroupList (ruleGroupIds) != NoError) {
        return false;
    }
    for (const API_Guid& ruleGroupId : ruleGroupIds) {
        API_OverrideRuleGroup ruleGroup = {};
        ruleGroup.guid = ruleGroupId;
        GS::Array<API_Guid> groupRuleIds;
        if (ACAPI_GraphicalOverride_GetOverrideRuleGroup (ruleGroup, &groupRuleIds) == NoError && groupRuleIds.Contains (guid)) {
            return true;
        }
    }
    return false;
}

GSErrCode FindOrCreateRuleGroup (const GS::UniString& name, API_Guid& ruleGroupGuid)
{
    if (FindRuleGroupByName (name, ruleGroupGuid)) {
        return NoError;
    }
    API_OverrideRuleGroup ruleGroup = {};
    ruleGroup.name = name;
    const GSErrCode err = ACAPI_GraphicalOverride_CreateOverrideRuleGroup (ruleGroup);
    ruleGroupGuid = ruleGroup.guid;
    return err;
}

// The criterion of a rule comes either as Archicad's XML ("criterionXML") or as the structured
// "criterion", which is turned into that XML. Neither given leaves criterionXML unchanged.
GSErrCode GetCriterionXMLFromObjectState (const GS::ObjectState& item, GS::UniString& criterionXML, GS::UniString& errorMessage)
{
    const GS::ObjectState* criterion = item.Get ("criterion");
    if (criterion == nullptr) {
        item.Get ("criterionXML", criterionXML);
        return NoError;
    }
    if (item.Contains ("criterionXML")) {
        errorMessage = "Give either 'criterion' or 'criterionXML', not both.";
        return APIERR_BADPARS;
    }
    GS::UniString criterionError;
    if (!GraphicOverrideCriterionToXML (*criterion, criterionXML, criterionError)) {
        errorMessage = "Invalid 'criterion': " + criterionError;
        return APIERR_BADPARS;
    }
    return NoError;
}

GS::Array<API_Guid> GetRuleGuidsFromArray (const GS::Array<GS::ObjectState>& ruleIds)
{
    GS::Array<API_Guid> guids;
    for (const GS::ObjectState& ruleId : ruleIds) {
        guids.Push (GetGuidFromArrayItem ("graphicOverrideRuleId", ruleId));
    }
    return guids;
}

}

#else

namespace {

// Archicad 25 and 26 have the older override API (ACAPI_Override_*) without rule groups. A style
// field there is an API_OverriddenAttribute: an attribute index, or a pen index for the pen
// fields, with a flag that tells whether the rule overrides it. The functions below write the
// same JSON as the Archicad 27 branch, so a caller reads the rules the same way on every version.

GS::ObjectState CreateColorObjectState (const API_RGBColor& rgb)
{
    return GS::ObjectState ("red", rgb.f_red, "green", rgb.f_green, "blue", rgb.f_blue);
}

GS::ObjectState CreateFillTypesObjectState (const API_OverriddenFillType& fillType)
{
    return GS::ObjectState ("cutFill", fillType.overrideCutFill, "coverFill", fillType.overrideCoverFill, "draftingFill", fillType.overrideDraftingFill);
}

GS::ObjectState CreateSurfaceTypesObjectState (const API_OverriddenSurfaceType& surfaceType)
{
    return GS::ObjectState ("cutSurface", surfaceType.overrideCutSurface, "uncutSurface", surfaceType.overrideUncutSurface);
}

void AddAttributeIfOverridden (GS::ObjectState& os, const char* fieldName, API_AttrTypeID typeID, const API_OverriddenAttribute& attribute)
{
    if (attribute.overridden) {
        os.Add (fieldName, CreateGuidObjectState (GetAttributeGuidFromIndex (typeID, attribute.attributeIndex)));
    }
}

void AddPenIfOverridden (GS::ObjectState& os, const char* fieldName, const API_OverriddenAttribute& pen)
{
    if (pen.overridden) {
        os.Add (fieldName, static_cast<Int32> (pen.attributeIndex));
    }
}

GS::ObjectState CreateStyleObjectState (const API_OverrideRuleStyle& style)
{
    GS::ObjectState os;
    AddAttributeIfOverridden (os, "lineType", API_LinetypeID, style.lineType);
    AddPenIfOverridden (os, "lineMarkerTextPen", style.lineMarkerTextPen);
    AddAttributeIfOverridden (os, "fillType", API_FilltypeID, style.fillOverride);
    os.Add ("fillTypeAppliesTo", CreateFillTypesObjectState (style.fillType));
    AddPenIfOverridden (os, "fillForegroundPen", style.fillForegroundPenOverride);
    os.Add ("fillForegroundPenAppliesTo", CreateFillTypesObjectState (style.fillTypeForegroundPen));
    if (style.fillBackgroundPenOverride.overridden) {
        const auto& background = style.fillBackgroundPenOverride.attributeStyle;
        if (background.Is<API_AttributeIndex> ()) {
            os.Add ("fillBackgroundPen", static_cast<Int32> (background.Get<API_AttributeIndex> ()));
        } else {
            os.Add ("fillBackgroundColor", CreateColorObjectState (background.Get<API_RGBColor> ()));
        }
    }
    os.Add ("fillBackgroundPenAppliesTo", CreateFillTypesObjectState (style.fillTypeBackgroundPen));
    if (style.surfaceOverride.overridden) {
        const auto& surface = style.surfaceOverride.attributeStyle;
        if (surface.Is<API_AttributeIndex> ()) {
            os.Add ("surface", CreateGuidObjectState (GetAttributeGuidFromIndex (API_MaterialID, surface.Get<API_AttributeIndex> ())));
        } else {
            os.Add ("surfaceColor", CreateColorObjectState (surface.Get<API_RGBColor> ()));
        }
    }
    os.Add ("surfaceAppliesTo", CreateSurfaceTypesObjectState (style.surfaceType));
    os.Add ("showSkinSeparators", style.showSkinSeparators);
    os.Add ("overridePenColorAndThickness", style.overridePenColorAndThickness);
    os.Add ("hiddenContours", CreateSurfaceTypesObjectState (style.hiddenContours));
    os.Add ("overrideContours", style.overrideContours);
    return os;
}

// The JSON of the rules for GetGraphicOverrideRules and GetGraphicOverrideRulesByName: the same
// fields as on Archicad 27 and newer, without the rule group.
GS::ObjectState CreateRuleObjectState (const API_OverrideRule& rule)
{
    return GS::ObjectState (
        "graphicOverrideRuleId", CreateGuidObjectState (rule.guid),
        "name", rule.name,
        "criterionXML", rule.criterionXML,
        "style", CreateStyleObjectState (rule.style));
}

// The functions below are the writing side of the style converter above: they turn the JSON of
// CreateGraphicOverrideRules and ModifyGraphicOverrideRules into the older shape of the style
// fields, with the same rules as the Archicad 27 branch (an override without its ...AppliesTo
// object applies to every fill or surface).

API_OverriddenFillType GetFillTypesFromObjectState (const GS::ObjectState& os)
{
    API_OverriddenFillType fillType = {};
    os.Get ("cutFill", fillType.overrideCutFill);
    os.Get ("coverFill", fillType.overrideCoverFill);
    os.Get ("draftingFill", fillType.overrideDraftingFill);
    return fillType;
}

API_OverriddenFillType GetAllFillTypes ()
{
    API_OverriddenFillType fillType = {};
    fillType.overrideCutFill = true;
    fillType.overrideCoverFill = true;
    fillType.overrideDraftingFill = true;
    return fillType;
}

API_OverriddenSurfaceType GetSurfaceTypesFromObjectState (const GS::ObjectState& os)
{
    API_OverriddenSurfaceType surfaceType = {};
    os.Get ("cutSurface", surfaceType.overrideCutSurface);
    os.Get ("uncutSurface", surfaceType.overrideUncutSurface);
    return surfaceType;
}

API_OverriddenSurfaceType GetAllSurfaceTypes ()
{
    API_OverriddenSurfaceType surfaceType = {};
    surfaceType.overrideCutSurface = true;
    surfaceType.overrideUncutSurface = true;
    return surfaceType;
}

API_OverriddenAttribute CreateOverriddenAttribute (API_AttributeIndex index)
{
    API_OverriddenAttribute attribute = {};
    attribute.attributeIndex = index;
    attribute.overridden = true;
    return attribute;
}

GSErrCode GetAttributeFromField (const GS::ObjectState& os, const char* fieldName, API_AttrTypeID typeID, API_AttributeIndex& index, GS::UniString& errorMessage)
{
    const GS::ObjectState* attributeId = os.Get (fieldName);
    if (attributeId == nullptr) {
        errorMessage = GS::UniString::Printf ("The attribute in '%s' is not an attribute identifier.", fieldName);
        return APIERR_BADPARS;
    }
    const API_Guid guid = GetGuidFromObjectState (*attributeId);
    index = GetAttributeIndexFromGuid (typeID, guid);
    if (guid == APINULLGuid || GetAttributeGuidFromIndex (typeID, index) != guid) {
        errorMessage = GS::UniString::Printf ("The attribute in '%s' does not exist or has the wrong type.", fieldName);
        return APIERR_BADPARS;
    }
    return NoError;
}

GSErrCode GetStyleFromObjectState (const GS::ObjectState& os, API_OverrideRuleStyle& style, GS::UniString& errorMessage)
{
    style = {};
    API_AttributeIndex index = {};
    Int32 pen = 0;
    API_RGBColor color = {};
    const GS::ObjectState* fieldOs = nullptr;

    if (os.Contains ("lineType")) {
        GSErrCode err = GetAttributeFromField (os, "lineType", API_LinetypeID, index, errorMessage);
        if (err != NoError) {
            return err;
        }
        style.lineType = CreateOverriddenAttribute (index);
    }
    if (os.Get ("lineMarkerTextPen", pen)) {
        style.lineMarkerTextPen = CreateOverriddenAttribute (static_cast<API_AttributeIndex> (pen));
    }
    if (os.Contains ("fillType")) {
        GSErrCode err = GetAttributeFromField (os, "fillType", API_FilltypeID, index, errorMessage);
        if (err != NoError) {
            return err;
        }
        style.fillOverride = CreateOverriddenAttribute (index);
    }
    if ((fieldOs = os.Get ("fillTypeAppliesTo")) != nullptr) {
        style.fillType = GetFillTypesFromObjectState (*fieldOs);
    } else if (style.fillOverride.overridden) {
        style.fillType = GetAllFillTypes ();
    }
    if (os.Get ("fillForegroundPen", pen)) {
        style.fillForegroundPenOverride = CreateOverriddenAttribute (static_cast<API_AttributeIndex> (pen));
    }
    if ((fieldOs = os.Get ("fillForegroundPenAppliesTo")) != nullptr) {
        style.fillTypeForegroundPen = GetFillTypesFromObjectState (*fieldOs);
    } else if (style.fillForegroundPenOverride.overridden) {
        style.fillTypeForegroundPen = GetAllFillTypes ();
    }
    if (os.Contains ("fillBackgroundPen") && os.Contains ("fillBackgroundColor")) {
        errorMessage = "Give either 'fillBackgroundPen' or 'fillBackgroundColor', not both.";
        return APIERR_BADPARS;
    }
    if (os.Get ("fillBackgroundPen", pen)) {
        style.fillBackgroundPenOverride.attributeStyle = static_cast<API_AttributeIndex> (pen);
        style.fillBackgroundPenOverride.overridden = true;
    } else if (GetColor (os, "fillBackgroundColor", color)) {
        style.fillBackgroundPenOverride.attributeStyle = color;
        style.fillBackgroundPenOverride.overridden = true;
    }
    if ((fieldOs = os.Get ("fillBackgroundPenAppliesTo")) != nullptr) {
        style.fillTypeBackgroundPen = GetFillTypesFromObjectState (*fieldOs);
    } else if (style.fillBackgroundPenOverride.overridden) {
        style.fillTypeBackgroundPen = GetAllFillTypes ();
    }
    if (os.Contains ("surface") && os.Contains ("surfaceColor")) {
        errorMessage = "Give either 'surface' or 'surfaceColor', not both.";
        return APIERR_BADPARS;
    }
    if (os.Contains ("surface")) {
        GSErrCode err = GetAttributeFromField (os, "surface", API_MaterialID, index, errorMessage);
        if (err != NoError) {
            return err;
        }
        style.surfaceOverride.attributeStyle = index;
        style.surfaceOverride.overridden = true;
    } else if (GetColor (os, "surfaceColor", color)) {
        style.surfaceOverride.attributeStyle = color;
        style.surfaceOverride.overridden = true;
    }
    if ((fieldOs = os.Get ("surfaceAppliesTo")) != nullptr) {
        style.surfaceType = GetSurfaceTypesFromObjectState (*fieldOs);
    } else if (style.surfaceOverride.overridden) {
        style.surfaceType = GetAllSurfaceTypes ();
    }
    os.Get ("showSkinSeparators", style.showSkinSeparators);
    os.Get ("overridePenColorAndThickness", style.overridePenColorAndThickness);
    if ((fieldOs = os.Get ("hiddenContours")) != nullptr) {
        style.hiddenContours = GetSurfaceTypesFromObjectState (*fieldOs);
    }
    os.Get ("overrideContours", style.overrideContours);
    return NoError;
}

// The rule functions may crash Archicad when given the guid of something that exists but is not
// a rule, so a guid is checked against the rule list first (as on Archicad 27, without groups).
bool IsGraphicOverrideRule (const API_Guid& guid)
{
    GS::Array<API_Guid> ruleIds;
    return guid != APINULLGuid && ACAPI_Override_GetOverrideRuleList (ruleIds) == NoError && ruleIds.Contains (guid);
}

// The structured "criterion" is turned into XML by code that is built for Archicad 27 and newer
// only, so here a rule takes its criterion as criterionXML. Neither given leaves criterionXML
// unchanged.
GSErrCode GetCriterionXMLFromObjectState (const GS::ObjectState& item, GS::UniString& criterionXML, GS::UniString& errorMessage)
{
    if (item.Contains ("criterion")) {
        errorMessage = "The structured 'criterion' requires Archicad 27 or newer. Give 'criterionXML' instead.";
        return APIERR_NOTSUPPORTED;
    }
    item.Get ("criterionXML", criterionXML);
    return NoError;
}

GS::Array<API_Guid> GetRuleGuidsFromArray (const GS::Array<GS::ObjectState>& ruleIds)
{
    GS::Array<API_Guid> guids;
    for (const GS::ObjectState& ruleId : ruleIds) {
        guids.Push (GetGuidFromArrayItem ("graphicOverrideRuleId", ruleId));
    }
    return guids;
}

}

#endif

GetGraphicOverrideRulesCommand::GetGraphicOverrideRulesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetGraphicOverrideRulesCommand::GetName () const
{
    return "GetGraphicOverrideRules";
}

GS::Optional<GS::UniString> GetGraphicOverrideRulesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "includeCriterion": {
                "type": "boolean",
                "description": "Also return each rule's criterion as structured conditions ('criterion'), in the shape CreateGraphicOverrideRules and ModifyGraphicOverrideRules take. Default: false."
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> GetGraphicOverrideRulesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "graphicOverrideRules": {
                "type": "array",
                "description": "The graphic override rules of the project.",
                "items": {
                    "$ref": "#/GraphicOverrideRule"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "graphicOverrideRules"
        ]
    })";
}

GS::ObjectState GetGraphicOverrideRulesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    bool includeCriterion = false;
    parameters.Get ("includeCriterion", includeCriterion);

    GS::Array<API_Guid> ruleIds;
    GSErrCode err = ACAPI_GraphicalOverride_GetOverrideRuleList (ruleIds);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the graphic override rules.");
    }

    GS::HashTable<API_Guid, GS::UniString> ruleGroupNames;
    GS::Array<API_Guid> ruleGroupIds;
    if (ACAPI_GraphicalOverride_GetOverrideRuleGroupList (ruleGroupIds) == NoError) {
        for (const API_Guid& ruleGroupId : ruleGroupIds) {
            API_OverrideRuleGroup ruleGroup = {};
            ruleGroup.guid = ruleGroupId;
            GS::Array<API_Guid> ruleGroupRuleIds;
            if (ACAPI_GraphicalOverride_GetOverrideRuleGroup (ruleGroup, &ruleGroupRuleIds) == NoError) {
                for (const API_Guid& ruleId : ruleGroupRuleIds) {
                    ruleGroupNames.Put (ruleId, ruleGroup.name);
                }
            }
        }
    }

    GS::ObjectState response;
    const auto& graphicOverrideRulesList = response.AddList<GS::ObjectState> ("graphicOverrideRules");
    for (const API_Guid& ruleId : ruleIds) {
        API_OverrideRule rule = {};
        rule.guid = ruleId;
        if (ACAPI_GraphicalOverride_GetOverrideRuleById (rule) != NoError) {
            continue;
        }
        GS::Optional<GS::UniString> ruleGroupName;
        if (ruleGroupNames.ContainsKey (ruleId)) {
            ruleGroupName = ruleGroupNames[ruleId];
        }
        graphicOverrideRulesList (CreateRuleObjectState (rule, ruleGroupName, includeCriterion));
    }

    return response;
#else
    // The structured criterion is parsed by code that is built for Archicad 27 and newer only,
    // so includeCriterion has no effect here: the rules carry their criterionXML only.
    UNUSED_PARAMETER (parameters);

    GS::Array<API_Guid> ruleIds;
    const GSErrCode err = ACAPI_Override_GetOverrideRuleList (ruleIds);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the graphic override rules.");
    }

    GS::ObjectState response;
    const auto& graphicOverrideRulesList = response.AddList<GS::ObjectState> ("graphicOverrideRules");
    for (const API_Guid& ruleId : ruleIds) {
        API_OverrideRule rule = {};
        rule.guid = ruleId;
        if (ACAPI_Override_GetOverrideRule (rule) != NoError) {
            continue;
        }
        // Archicad 25 and 26 have no rule groups, so no rule names one.
        graphicOverrideRulesList (CreateRuleObjectState (rule));
    }

    return response;
#endif
}

GetGraphicOverrideRulesByNameCommand::GetGraphicOverrideRulesByNameCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetGraphicOverrideRulesByNameCommand::GetName () const
{
    return "GetGraphicOverrideRulesByName";
}

GS::Optional<GS::UniString> GetGraphicOverrideRulesByNameCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "graphicOverrideRules": {
                "type": "array",
                "description": "The graphic override rules to get, by name.",
                "items": {
                    "$ref": "#/GraphicOverrideRuleReference"
                }
            },
            "includeCriterion": {
                "type": "boolean",
                "description": "Also return each rule's criterion as structured conditions ('criterion'), in the shape CreateGraphicOverrideRules and ModifyGraphicOverrideRules take. Default: false."
            }
        },
        "additionalProperties": false,
        "required": [
            "graphicOverrideRules"
        ]
    })";
}

GS::Optional<GS::UniString> GetGraphicOverrideRulesByNameCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "graphicOverrideRules": {
                "type": "array",
                "description": "The rules, or errors, in the order of the input.",
                "items": {
                    "$ref": "#/GraphicOverrideRuleOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "graphicOverrideRules"
        ]
    })";
}

GS::ObjectState GetGraphicOverrideRulesByNameCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> graphicOverrideRules;
    if (!parameters.Get ("graphicOverrideRules", graphicOverrideRules)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'graphicOverrideRules' parameter.");
    }
    bool includeCriterion = false;
    parameters.Get ("includeCriterion", includeCriterion);

    // ACAPI_GraphicalOverride_GetOverrideRuleByName searches one rule group, so the groups are
    // listed once: a rule is looked up in the group named in its item, or in every group in turn.
    GS::Array<API_Guid> ruleGroupIds;
    const GSErrCode err = ACAPI_GraphicalOverride_GetOverrideRuleGroupList (ruleGroupIds);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the graphic override rule groups.");
    }
    GS::Array<API_OverrideRuleGroup> ruleGroups;
    for (const API_Guid& ruleGroupId : ruleGroupIds) {
        API_OverrideRuleGroup ruleGroup = {};
        ruleGroup.guid = ruleGroupId;
        if (ACAPI_GraphicalOverride_GetOverrideRuleGroup (ruleGroup) == NoError) {
            ruleGroups.Push (ruleGroup);
        }
    }

    GS::ObjectState response;
    const auto& graphicOverrideRulesList = response.AddList<GS::ObjectState> ("graphicOverrideRules");
    for (const GS::ObjectState& item : graphicOverrideRules) {
        GS::UniString name;
        if (!item.Get ("name", name)) {
            graphicOverrideRulesList (CreateErrorResponse (APIERR_BADPARS, "Missing 'name' parameter."));
            continue;
        }
        GS::UniString ruleGroupName;
        const bool hasRuleGroupName = item.Get ("ruleGroupName", ruleGroupName);

        bool ruleGroupFound = false;
        bool ruleFound = false;
        for (const API_OverrideRuleGroup& ruleGroup : ruleGroups) {
            if (hasRuleGroupName && ruleGroup.name != ruleGroupName) {
                continue;
            }
            ruleGroupFound = true;
            API_OverrideRule rule = {};
            rule.name = name;
            if (ACAPI_GraphicalOverride_GetOverrideRuleByName (rule, ruleGroup.guid) == NoError && rule.guid != APINULLGuid) {
                graphicOverrideRulesList (CreateRuleObjectState (rule, ruleGroup.name, includeCriterion));
                ruleFound = true;
                break;
            }
        }
        if (ruleFound) {
            continue;
        }
        if (hasRuleGroupName && !ruleGroupFound) {
            graphicOverrideRulesList (CreateErrorResponse (APIERR_BADNAME, "No rule group is named '" + ruleGroupName + "'."));
        } else if (hasRuleGroupName) {
            graphicOverrideRulesList (CreateErrorResponse (APIERR_BADNAME, "No graphic override rule is named '" + name + "' in the rule group '" + ruleGroupName + "'."));
        } else {
            graphicOverrideRulesList (CreateErrorResponse (APIERR_BADNAME, "No graphic override rule is named '" + name + "'."));
        }
    }

    return response;
#else
    // Archicad 25 and 26 have no rule groups: a ruleGroupName is ignored and every rule is
    // searched. includeCriterion has no effect, as in GetGraphicOverrideRules.
    GS::Array<GS::ObjectState> graphicOverrideRules;
    if (!parameters.Get ("graphicOverrideRules", graphicOverrideRules)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'graphicOverrideRules' parameter.");
    }

    GS::Array<API_Guid> ruleIds;
    const GSErrCode err = ACAPI_Override_GetOverrideRuleList (ruleIds);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the graphic override rules.");
    }
    GS::Array<API_OverrideRule> rules;
    for (const API_Guid& ruleId : ruleIds) {
        API_OverrideRule rule = {};
        rule.guid = ruleId;
        if (ACAPI_Override_GetOverrideRule (rule) == NoError) {
            rules.Push (rule);
        }
    }

    GS::ObjectState response;
    const auto& graphicOverrideRulesList = response.AddList<GS::ObjectState> ("graphicOverrideRules");
    for (const GS::ObjectState& item : graphicOverrideRules) {
        GS::UniString name;
        if (!item.Get ("name", name)) {
            graphicOverrideRulesList (CreateErrorResponse (APIERR_BADPARS, "Missing 'name' parameter."));
            continue;
        }
        bool ruleFound = false;
        for (const API_OverrideRule& rule : rules) {
            if (rule.name == name) {
                graphicOverrideRulesList (CreateRuleObjectState (rule));
                ruleFound = true;
                break;
            }
        }
        if (!ruleFound) {
            graphicOverrideRulesList (CreateErrorResponse (APIERR_BADNAME, "No graphic override rule is named '" + name + "'."));
        }
    }

    return response;
#endif
}

// Archicad throws an exception out of ACAPI_GraphicalOverride_CreateOverrideRule and
// ACAPI_GraphicalOverride_ChangeOverrideRule for a criterion it cannot use, e.g. "is not" on a
// multiple choice option set property (found on Archicad 29). Uncaught, it ended the undoable
// command: the rules written before it were undone while the response still listed them, and the
// rules after it got no result at all. Caught here, that one rule gets an error result.
template <typename ApiCall>
static GSErrCode CallCatchingArchicadException (const ApiCall& apiCall, bool& outThrown)
{
    outThrown = false;
    try {
        return apiCall ();
    } catch (...) {
        outThrown = true;
        return APIERR_GENERAL;
    }
}

CreateGraphicOverrideRulesCommand::CreateGraphicOverrideRulesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateGraphicOverrideRulesCommand::GetName () const
{
    return "CreateGraphicOverrideRules";
}

GS::Optional<GS::UniString> CreateGraphicOverrideRulesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "graphicOverrideRules": {
                "type": "array",
                "description": "The graphic override rules to create.",
                "items": {
                    "type": "object",
                    "properties": {
                        "name": {
                            "type": "string",
                            "description": "The name of the rule, unique within the project."
                        },
                        "ruleGroupName": {
                            "type": "string",
                            "description": "The name of the rule group to put the rule in. Created when it does not exist. Required on Archicad 27 and newer. Archicad 25 and 26 have no rule groups and ignore it."
                        },
                        "criterionXML": {
                            "type": "string",
                            "description": "The criterion of the rule, in the XML format Archicad saves override rules in. Take it from GetGraphicOverrideRules and change its values: Archicad drops XML written from scratch without an error, and the rule then applies to all elements. Left out together with 'criterion': Archicad's default criterion for new rules."
                        },
                        "criterion": {
                            "$ref": "#/GraphicOverrideCriterion",
                            "description": "The criterion of the rule as structured conditions, turned into Archicad's criterion XML. Use it instead of criterionXML, not with it. Available from Archicad 27; Archicad 25 and 26 take criterionXML only."
                        },
                        "style": {
                            "$ref": "#/GraphicOverrideStyle"
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "name"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "graphicOverrideRules"
        ]
    })";
}

GS::Optional<GS::UniString> CreateGraphicOverrideRulesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "graphicOverrideRuleIds": {
                "type": "array",
                "description": "The identifiers of the created rules, or errors, in the order of the input.",
                "items": {
                    "$ref": "#/GraphicOverrideRuleIdOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "graphicOverrideRuleIds"
        ]
    })";
}

GS::ObjectState CreateGraphicOverrideRulesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> graphicOverrideRules;
    if (!parameters.Get ("graphicOverrideRules", graphicOverrideRules)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'graphicOverrideRules' parameter.");
    }

    GS::ObjectState response;
    const auto& graphicOverrideRuleIdsList = response.AddList<GS::ObjectState> ("graphicOverrideRuleIds");
    ACAPI_CallUndoableCommand ("Create Graphic Override Rules", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : graphicOverrideRules) {
            API_OverrideRule rule = {};
            GS::UniString ruleGroupName;
            if (!item.Get ("name", rule.name) || !item.Get ("ruleGroupName", ruleGroupName)) {
                graphicOverrideRuleIdsList (CreateErrorResponse (APIERR_BADPARS, "Missing 'name' or 'ruleGroupName' parameter."));
                continue;
            }
            GS::UniString criterionErrorMessage;
            const GSErrCode criterionErr = GetCriterionXMLFromObjectState (item, rule.criterionXML, criterionErrorMessage);
            if (criterionErr != NoError) {
                graphicOverrideRuleIdsList (CreateErrorResponse (criterionErr, criterionErrorMessage));
                continue;
            }
            const GS::ObjectState* style = item.Get ("style");
            if (style != nullptr) {
                GS::UniString errorMessage;
                const GSErrCode err = GetStyleFromObjectState (*style, rule.style, errorMessage);
                if (err != NoError) {
                    graphicOverrideRuleIdsList (CreateErrorResponse (err, errorMessage));
                    continue;
                }
            }

            API_Guid ruleGroupGuid = APINULLGuid;
            GSErrCode err = FindOrCreateRuleGroup (ruleGroupName, ruleGroupGuid);
            if (err != NoError) {
                graphicOverrideRuleIdsList (CreateErrorResponse (err, "Failed to find or create the rule group '" + ruleGroupName + "'."));
                continue;
            }
            bool thrown = false;
            err = CallCatchingArchicadException ([&] () { return ACAPI_GraphicalOverride_CreateOverrideRule (rule, ruleGroupGuid); }, thrown);
            if (thrown) {
                graphicOverrideRuleIdsList (CreateErrorResponse (err, "Archicad refused the rule '" + rule.name + "': it cannot use its criterion."));
                continue;
            }
            if (err != NoError) {
                graphicOverrideRuleIdsList (CreateErrorResponse (err, "Failed to create the rule '" + rule.name + "'. Its name must be unique and not empty."));
                continue;
            }
            graphicOverrideRuleIdsList (GS::ObjectState ("graphicOverrideRuleId", CreateGuidObjectState (rule.guid)));
        }
        return NoError;
    });

    return response;
#else
    // Archicad 25 and 26 have no rule groups, so a ruleGroupName is ignored.
    GS::Array<GS::ObjectState> graphicOverrideRules;
    if (!parameters.Get ("graphicOverrideRules", graphicOverrideRules)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'graphicOverrideRules' parameter.");
    }

    GS::ObjectState response;
    const auto& graphicOverrideRuleIdsList = response.AddList<GS::ObjectState> ("graphicOverrideRuleIds");
    ACAPI_CallUndoableCommand ("Create Graphic Override Rules", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : graphicOverrideRules) {
            API_OverrideRule rule = {};
            if (!item.Get ("name", rule.name)) {
                graphicOverrideRuleIdsList (CreateErrorResponse (APIERR_BADPARS, "Missing 'name' parameter."));
                continue;
            }
            GS::UniString criterionErrorMessage;
            const GSErrCode criterionErr = GetCriterionXMLFromObjectState (item, rule.criterionXML, criterionErrorMessage);
            if (criterionErr != NoError) {
                graphicOverrideRuleIdsList (CreateErrorResponse (criterionErr, criterionErrorMessage));
                continue;
            }
            const GS::ObjectState* style = item.Get ("style");
            if (style != nullptr) {
                GS::UniString errorMessage;
                const GSErrCode err = GetStyleFromObjectState (*style, rule.style, errorMessage);
                if (err != NoError) {
                    graphicOverrideRuleIdsList (CreateErrorResponse (err, errorMessage));
                    continue;
                }
            }

            bool thrown = false;
            const GSErrCode err = CallCatchingArchicadException ([&] () { return ACAPI_Override_CreateOverrideRule (rule); }, thrown);
            if (thrown) {
                graphicOverrideRuleIdsList (CreateErrorResponse (err, "Archicad refused the rule '" + rule.name + "': it cannot use its criterion."));
                continue;
            }
            if (err != NoError) {
                graphicOverrideRuleIdsList (CreateErrorResponse (err, "Failed to create the rule '" + rule.name + "'. Its name must be unique and not empty."));
                continue;
            }
            graphicOverrideRuleIdsList (GS::ObjectState ("graphicOverrideRuleId", CreateGuidObjectState (rule.guid)));
        }
        return NoError;
    });

    return response;
#endif
}

ModifyGraphicOverrideRulesCommand::ModifyGraphicOverrideRulesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyGraphicOverrideRulesCommand::GetName () const
{
    return "ModifyGraphicOverrideRules";
}

GS::Optional<GS::UniString> ModifyGraphicOverrideRulesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "graphicOverrideRules": {
                "type": "array",
                "description": "The graphic override rules to modify.",
                "items": {
                    "type": "object",
                    "properties": {
                        "graphicOverrideRuleId": {
                            "$ref": "#/GraphicOverrideRuleId"
                        },
                        "name": {
                            "type": "string",
                            "description": "The new name of the rule."
                        },
                        "criterionXML": {
                            "type": "string",
                            "description": "The new criterion of the rule, in the XML format Archicad saves override rules in. Take it from GetGraphicOverrideRules and change its values: Archicad drops XML written from scratch without an error, and the rule then applies to all elements."
                        },
                        "criterion": {
                            "$ref": "#/GraphicOverrideCriterion",
                            "description": "The new criterion of the rule as structured conditions, turned into Archicad's criterion XML. Use it instead of criterionXML, not with it. Available from Archicad 27; Archicad 25 and 26 take criterionXML only."
                        },
                        "style": {
                            "$ref": "#/GraphicOverrideStyle"
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "graphicOverrideRuleId"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "graphicOverrideRules"
        ]
    })";
}

GS::Optional<GS::UniString> ModifyGraphicOverrideRulesCommand::GetRawResponseSchema () const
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

GS::ObjectState ModifyGraphicOverrideRulesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> graphicOverrideRules;
    if (!parameters.Get ("graphicOverrideRules", graphicOverrideRules)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'graphicOverrideRules' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand ("Modify Graphic Override Rules", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : graphicOverrideRules) {
            const GS::ObjectState* graphicOverrideRuleId = item.Get ("graphicOverrideRuleId");
            if (graphicOverrideRuleId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Missing 'graphicOverrideRuleId' parameter."));
                continue;
            }
            API_OverrideRule rule = {};
            rule.guid = GetGuidFromObjectState (*graphicOverrideRuleId);
            if (!IsGraphicOverrideRule (rule.guid)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "The graphic override rule does not exist."));
                continue;
            }
            GSErrCode err = ACAPI_GraphicalOverride_GetOverrideRuleById (rule);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "The graphic override rule does not exist."));
                continue;
            }
            item.Get ("name", rule.name);
            GS::UniString criterionErrorMessage;
            err = GetCriterionXMLFromObjectState (item, rule.criterionXML, criterionErrorMessage);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, criterionErrorMessage));
                continue;
            }
            const GS::ObjectState* style = item.Get ("style");
            if (style != nullptr) {
                GS::UniString errorMessage;
                err = GetStyleFromObjectState (*style, rule.style, errorMessage);
                if (err != NoError) {
                    executionResults (CreateFailedExecutionResult (err, errorMessage));
                    continue;
                }
            }

            bool thrown = false;
            err = CallCatchingArchicadException ([&] () { return ACAPI_GraphicalOverride_ChangeOverrideRule (rule); }, thrown);
            if (thrown) {
                executionResults (CreateFailedExecutionResult (err, "Archicad refused the rule '" + rule.name + "': it cannot use its criterion."));
                continue;
            }
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to modify the rule '" + rule.name + "'. Its name must be unique and not empty."));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
#else
    GS::Array<GS::ObjectState> graphicOverrideRules;
    if (!parameters.Get ("graphicOverrideRules", graphicOverrideRules)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'graphicOverrideRules' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand ("Modify Graphic Override Rules", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : graphicOverrideRules) {
            const GS::ObjectState* graphicOverrideRuleId = item.Get ("graphicOverrideRuleId");
            if (graphicOverrideRuleId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Missing 'graphicOverrideRuleId' parameter."));
                continue;
            }
            API_OverrideRule rule = {};
            rule.guid = GetGuidFromObjectState (*graphicOverrideRuleId);
            if (!IsGraphicOverrideRule (rule.guid)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "The graphic override rule does not exist."));
                continue;
            }
            GSErrCode err = ACAPI_Override_GetOverrideRule (rule);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "The graphic override rule does not exist."));
                continue;
            }
            item.Get ("name", rule.name);
            GS::UniString criterionErrorMessage;
            err = GetCriterionXMLFromObjectState (item, rule.criterionXML, criterionErrorMessage);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, criterionErrorMessage));
                continue;
            }
            const GS::ObjectState* style = item.Get ("style");
            if (style != nullptr) {
                GS::UniString errorMessage;
                err = GetStyleFromObjectState (*style, rule.style, errorMessage);
                if (err != NoError) {
                    executionResults (CreateFailedExecutionResult (err, errorMessage));
                    continue;
                }
            }

            bool thrown = false;
            err = CallCatchingArchicadException ([&] () { return ACAPI_Override_ChangeOverrideRule (rule); }, thrown);
            if (thrown) {
                executionResults (CreateFailedExecutionResult (err, "Archicad refused the rule '" + rule.name + "': it cannot use its criterion."));
                continue;
            }
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to modify the rule '" + rule.name + "'. Its name must be unique and not empty."));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
#endif
}

DeleteGraphicOverrideRulesCommand::DeleteGraphicOverrideRulesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteGraphicOverrideRulesCommand::GetName () const
{
    return "DeleteGraphicOverrideRules";
}

GS::Optional<GS::UniString> DeleteGraphicOverrideRulesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "graphicOverrideRuleIds": {
                "type": "array",
                "description": "The graphic override rules to delete.",
                "items": {
                    "$ref": "#/GraphicOverrideRuleIdArrayItem"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "graphicOverrideRuleIds"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteGraphicOverrideRulesCommand::GetRawResponseSchema () const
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

GS::ObjectState DeleteGraphicOverrideRulesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> graphicOverrideRuleIds;
    if (!parameters.Get ("graphicOverrideRuleIds", graphicOverrideRuleIds)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'graphicOverrideRuleIds' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    ACAPI_CallUndoableCommand ("Delete Graphic Override Rules", [&] () -> GSErrCode {
        for (const API_Guid& ruleGuid : GetRuleGuidsFromArray (graphicOverrideRuleIds)) {
            if (!IsGraphicOverrideRule (ruleGuid)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "The graphic override rule does not exist."));
                continue;
            }
            const GSErrCode err = ACAPI_GraphicalOverride_DeleteOverrideRule (ruleGuid);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to delete the graphic override rule."));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
#else
    GS::Array<GS::ObjectState> graphicOverrideRuleIds;
    if (!parameters.Get ("graphicOverrideRuleIds", graphicOverrideRuleIds)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'graphicOverrideRuleIds' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    ACAPI_CallUndoableCommand ("Delete Graphic Override Rules", [&] () -> GSErrCode {
        for (const API_Guid& ruleGuid : GetRuleGuidsFromArray (graphicOverrideRuleIds)) {
            if (!IsGraphicOverrideRule (ruleGuid)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "The graphic override rule does not exist."));
                continue;
            }
            const GSErrCode err = ACAPI_Override_DeleteOverrideRule (ruleGuid);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to delete the graphic override rule."));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
#endif
}

GetGraphicOverrideCombinationsCommand::GetGraphicOverrideCombinationsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetGraphicOverrideCombinationsCommand::GetName () const
{
    return "GetGraphicOverrideCombinations";
}

GS::Optional<GS::UniString> GetGraphicOverrideCombinationsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "graphicOverrideCombinations": {
                "type": "array",
                "description": "The graphic override combinations of the project.",
                "items": {
                    "type": "object",
                    "properties": {
                        "graphicOverrideCombinationId": {
                            "$ref": "#/GraphicOverrideCombinationId"
                        },
                        "name": {
                            "type": "string"
                        },
                        "graphicOverrideRuleIds": {
                            "type": "array",
                            "description": "The rules of the combination, in priority order.",
                            "items": {
                                "$ref": "#/GraphicOverrideRuleIdArrayItem"
                            }
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "graphicOverrideCombinationId",
                        "name",
                        "graphicOverrideRuleIds"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "graphicOverrideCombinations"
        ]
    })";
}

GS::ObjectState GetGraphicOverrideCombinationsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<API_Guid> combinationIds;
    const GSErrCode err = ACAPI_GraphicalOverride_GetOverrideCombinationList (combinationIds);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the graphic override combinations.");
    }

    GS::ObjectState response;
    const auto& graphicOverrideCombinationsList = response.AddList<GS::ObjectState> ("graphicOverrideCombinations");
    for (const API_Guid& combinationId : combinationIds) {
        API_OverrideCombination combination = {};
        combination.guid = combinationId;
        GS::Array<API_Guid> ruleIds;
        if (ACAPI_GraphicalOverride_GetOverrideCombination (combination, &ruleIds) != NoError) {
            continue;
        }
        GS::ObjectState combinationOs (
            "graphicOverrideCombinationId", CreateGuidObjectState (combination.guid),
            "name", combination.name);
        const auto& ruleIdsList = combinationOs.AddList<GS::ObjectState> ("graphicOverrideRuleIds");
        for (const API_Guid& ruleId : ruleIds) {
            ruleIdsList (GS::ObjectState ("graphicOverrideRuleId", CreateGuidObjectState (ruleId)));
        }
        graphicOverrideCombinationsList (combinationOs);
    }

    return response;
#else
    GS::Array<API_Guid> combinationIds;
    const GSErrCode err = ACAPI_Override_GetOverrideCombinationList (combinationIds);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the graphic override combinations.");
    }

    GS::ObjectState response;
    const auto& graphicOverrideCombinationsList = response.AddList<GS::ObjectState> ("graphicOverrideCombinations");
    for (const API_Guid& combinationId : combinationIds) {
        API_OverrideCombination combination = {};
        combination.guid = combinationId;
        GS::Array<API_Guid> ruleIds;
        if (ACAPI_Override_GetOverrideCombination (combination, &ruleIds) != NoError) {
            continue;
        }
        GS::ObjectState combinationOs (
            "graphicOverrideCombinationId", CreateGuidObjectState (combination.guid),
            "name", combination.name);
        const auto& ruleIdsList = combinationOs.AddList<GS::ObjectState> ("graphicOverrideRuleIds");
        for (const API_Guid& ruleId : ruleIds) {
            ruleIdsList (GS::ObjectState ("graphicOverrideRuleId", CreateGuidObjectState (ruleId)));
        }
        graphicOverrideCombinationsList (combinationOs);
    }

    return response;
#endif
}

CreateGraphicOverrideCombinationsCommand::CreateGraphicOverrideCombinationsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateGraphicOverrideCombinationsCommand::GetName () const
{
    return "CreateGraphicOverrideCombinations";
}

GS::Optional<GS::UniString> CreateGraphicOverrideCombinationsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "graphicOverrideCombinations": {
                "type": "array",
                "description": "The graphic override combinations to create.",
                "items": {
                    "type": "object",
                    "properties": {
                        "name": {
                            "type": "string",
                            "description": "The name of the combination, unique within the project."
                        },
                        "graphicOverrideRuleIds": {
                            "type": "array",
                            "description": "The rules of the combination, in priority order.",
                            "items": {
                                "$ref": "#/GraphicOverrideRuleIdArrayItem"
                            }
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "name",
                        "graphicOverrideRuleIds"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "graphicOverrideCombinations"
        ]
    })";
}

GS::Optional<GS::UniString> CreateGraphicOverrideCombinationsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "graphicOverrideCombinationIds": {
                "type": "array",
                "description": "The identifiers of the created combinations, or errors, in the order of the input.",
                "items": {
                    "$ref": "#/GraphicOverrideCombinationIdOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "graphicOverrideCombinationIds"
        ]
    })";
}

GS::ObjectState CreateGraphicOverrideCombinationsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> graphicOverrideCombinations;
    if (!parameters.Get ("graphicOverrideCombinations", graphicOverrideCombinations)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'graphicOverrideCombinations' parameter.");
    }

    GS::ObjectState response;
    const auto& graphicOverrideCombinationIdsList = response.AddList<GS::ObjectState> ("graphicOverrideCombinationIds");
    ACAPI_CallUndoableCommand ("Create Graphic Override Combinations", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : graphicOverrideCombinations) {
            API_OverrideCombination combination = {};
            GS::Array<GS::ObjectState> ruleIds;
            if (!item.Get ("name", combination.name) || !item.Get ("graphicOverrideRuleIds", ruleIds)) {
                graphicOverrideCombinationIdsList (CreateErrorResponse (APIERR_BADPARS, "Missing 'name' or 'graphicOverrideRuleIds' parameter."));
                continue;
            }
            const GSErrCode err = ACAPI_GraphicalOverride_CreateOverrideCombination (combination, GetRuleGuidsFromArray (ruleIds));
            if (err != NoError) {
                graphicOverrideCombinationIdsList (CreateErrorResponse (err, "Failed to create the combination '" + combination.name + "'. Its name must be unique and not empty, and its rules must exist."));
                continue;
            }
            graphicOverrideCombinationIdsList (GS::ObjectState ("graphicOverrideCombinationId", CreateGuidObjectState (combination.guid)));
        }
        return NoError;
    });

    return response;
#else
    GS::Array<GS::ObjectState> graphicOverrideCombinations;
    if (!parameters.Get ("graphicOverrideCombinations", graphicOverrideCombinations)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'graphicOverrideCombinations' parameter.");
    }

    GS::ObjectState response;
    const auto& graphicOverrideCombinationIdsList = response.AddList<GS::ObjectState> ("graphicOverrideCombinationIds");
    ACAPI_CallUndoableCommand ("Create Graphic Override Combinations", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : graphicOverrideCombinations) {
            API_OverrideCombination combination = {};
            GS::Array<GS::ObjectState> ruleIds;
            if (!item.Get ("name", combination.name) || !item.Get ("graphicOverrideRuleIds", ruleIds)) {
                graphicOverrideCombinationIdsList (CreateErrorResponse (APIERR_BADPARS, "Missing 'name' or 'graphicOverrideRuleIds' parameter."));
                continue;
            }
            const GSErrCode err = ACAPI_Override_CreateOverrideCombination (combination, GetRuleGuidsFromArray (ruleIds));
            if (err != NoError) {
                graphicOverrideCombinationIdsList (CreateErrorResponse (err, "Failed to create the combination '" + combination.name + "'. Its name must be unique and not empty, and its rules must exist."));
                continue;
            }
            graphicOverrideCombinationIdsList (GS::ObjectState ("graphicOverrideCombinationId", CreateGuidObjectState (combination.guid)));
        }
        return NoError;
    });

    return response;
#endif
}

ModifyGraphicOverrideCombinationsCommand::ModifyGraphicOverrideCombinationsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyGraphicOverrideCombinationsCommand::GetName () const
{
    return "ModifyGraphicOverrideCombinations";
}

GS::Optional<GS::UniString> ModifyGraphicOverrideCombinationsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "graphicOverrideCombinations": {
                "type": "array",
                "description": "The graphic override combinations to modify.",
                "items": {
                    "type": "object",
                    "properties": {
                        "graphicOverrideCombinationId": {
                            "$ref": "#/GraphicOverrideCombinationId"
                        },
                        "name": {
                            "type": "string",
                            "description": "The new name of the combination, unique within the project. The current name is kept when omitted."
                        },
                        "graphicOverrideRuleIds": {
                            "type": "array",
                            "description": "The new rules of the combination, in priority order. They replace the current rules. The current rules are kept when omitted.",
                            "items": {
                                "$ref": "#/GraphicOverrideRuleIdArrayItem"
                            }
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "graphicOverrideCombinationId"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "graphicOverrideCombinations"
        ]
    })";
}

GS::Optional<GS::UniString> ModifyGraphicOverrideCombinationsCommand::GetRawResponseSchema () const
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

GS::ObjectState ModifyGraphicOverrideCombinationsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> graphicOverrideCombinations;
    if (!parameters.Get ("graphicOverrideCombinations", graphicOverrideCombinations)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'graphicOverrideCombinations' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    ACAPI_CallUndoableCommand ("Modify Graphic Override Combinations", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : graphicOverrideCombinations) {
            // Read the combination first: ChangeOverrideCombination always applies the given name, so an
            // omitted name must be filled with the current one instead of being sent empty (APIERR_BADNAME).
            API_OverrideCombination combination = {};
            combination.guid = GetGuidFromArrayItem ("graphicOverrideCombinationId", item);
            if (ACAPI_GraphicalOverride_GetOverrideCombination (combination) != NoError) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "The graphic override combination does not exist."));
                continue;
            }
            item.Get ("name", combination.name);

            // A null rule list keeps the current rules of the combination.
            GS::Array<GS::ObjectState> ruleIds;
            GS::Array<API_Guid> ruleGuids;
            const bool hasRuleIds = item.Get ("graphicOverrideRuleIds", ruleIds);
            if (hasRuleIds) {
                ruleGuids = GetRuleGuidsFromArray (ruleIds);
            }

            const GSErrCode err = ACAPI_GraphicalOverride_ChangeOverrideCombination (combination, hasRuleIds ? &ruleGuids : nullptr);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to modify the combination '" + combination.name + "'. Its name must be unique and not empty, its rules must exist, and built-in combinations cannot be modified."));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
#else
    GS::Array<GS::ObjectState> graphicOverrideCombinations;
    if (!parameters.Get ("graphicOverrideCombinations", graphicOverrideCombinations)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'graphicOverrideCombinations' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    ACAPI_CallUndoableCommand ("Modify Graphic Override Combinations", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : graphicOverrideCombinations) {
            // As on Archicad 27: the combination is read first, so an omitted name keeps the current one.
            API_OverrideCombination combination = {};
            combination.guid = GetGuidFromArrayItem ("graphicOverrideCombinationId", item);
            if (ACAPI_Override_GetOverrideCombination (combination) != NoError) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "The graphic override combination does not exist."));
                continue;
            }
            item.Get ("name", combination.name);

            // A null rule list keeps the current rules of the combination.
            GS::Array<GS::ObjectState> ruleIds;
            GS::Array<API_Guid> ruleGuids;
            const bool hasRuleIds = item.Get ("graphicOverrideRuleIds", ruleIds);
            if (hasRuleIds) {
                ruleGuids = GetRuleGuidsFromArray (ruleIds);
            }

            const GSErrCode err = ACAPI_Override_ChangeOverrideCombination (combination, hasRuleIds ? &ruleGuids : nullptr);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to modify the combination '" + combination.name + "'. Its name must be unique and not empty, its rules must exist, and built-in combinations cannot be modified."));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
#endif
}

CreateGraphicOverrideRuleGroupsCommand::CreateGraphicOverrideRuleGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateGraphicOverrideRuleGroupsCommand::GetName () const
{
    return "CreateGraphicOverrideRuleGroups";
}

GS::Optional<GS::UniString> CreateGraphicOverrideRuleGroupsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "ruleGroupNames": {
                "type": "array",
                "description": "The names of the rule groups to create, unique within the project. The groups are created empty.",
                "items": {
                    "type": "string"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "ruleGroupNames"
        ]
    })";
}

GS::Optional<GS::UniString> CreateGraphicOverrideRuleGroupsCommand::GetRawResponseSchema () const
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

GS::ObjectState CreateGraphicOverrideRuleGroupsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::UniString> ruleGroupNames;
    if (!parameters.Get ("ruleGroupNames", ruleGroupNames)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'ruleGroupNames' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    ACAPI_CallUndoableCommand ("Create Graphic Override Rule Groups", [&] () -> GSErrCode {
        for (const GS::UniString& ruleGroupName : ruleGroupNames) {
            API_OverrideRuleGroup ruleGroup = {};
            ruleGroup.name = ruleGroupName;
            const GSErrCode err = ACAPI_GraphicalOverride_CreateOverrideRuleGroup (ruleGroup);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to create the rule group '" + ruleGroupName + "'. Its name must be unique and not empty."));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

GetGraphicOverrideRuleGroupsCommand::GetGraphicOverrideRuleGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetGraphicOverrideRuleGroupsCommand::GetName () const
{
    return "GetGraphicOverrideRuleGroups";
}

GS::Optional<GS::UniString> GetGraphicOverrideRuleGroupsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "graphicOverrideRuleGroups": {
                "type": "array",
                "description": "The graphic override rule groups of the project, empty ones included.",
                "items": {
                    "type": "object",
                    "properties": {
                        "name": {
                            "type": "string"
                        },
                        "graphicOverrideRuleIds": {
                            "type": "array",
                            "description": "The rules of the group.",
                            "items": {
                                "$ref": "#/GraphicOverrideRuleIdArrayItem"
                            }
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "name",
                        "graphicOverrideRuleIds"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "graphicOverrideRuleGroups"
        ]
    })";
}

GS::ObjectState GetGraphicOverrideRuleGroupsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<API_Guid> ruleGroupIds;
    const GSErrCode err = ACAPI_GraphicalOverride_GetOverrideRuleGroupList (ruleGroupIds);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the graphic override rule groups.");
    }

    GS::ObjectState response;
    const auto& graphicOverrideRuleGroupsList = response.AddList<GS::ObjectState> ("graphicOverrideRuleGroups");
    for (const API_Guid& ruleGroupId : ruleGroupIds) {
        API_OverrideRuleGroup ruleGroup = {};
        ruleGroup.guid = ruleGroupId;
        GS::Array<API_Guid> ruleIds;
        if (ACAPI_GraphicalOverride_GetOverrideRuleGroup (ruleGroup, &ruleIds) != NoError) {
            continue;
        }
        GS::ObjectState ruleGroupOs ("name", ruleGroup.name);
        const auto& ruleIdsList = ruleGroupOs.AddList<GS::ObjectState> ("graphicOverrideRuleIds");
        for (const API_Guid& ruleId : ruleIds) {
            ruleIdsList (GS::ObjectState ("graphicOverrideRuleId", CreateGuidObjectState (ruleId)));
        }
        graphicOverrideRuleGroupsList (ruleGroupOs);
    }

    return response;
#else
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

SetGraphicOverrideRuleOrderCommand::SetGraphicOverrideRuleOrderCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetGraphicOverrideRuleOrderCommand::GetName () const
{
    return "SetGraphicOverrideRuleOrder";
}

GS::Optional<GS::UniString> SetGraphicOverrideRuleOrderCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "graphicOverrideRuleGroups": {
                "type": "array",
                "description": "The rule groups to reorder, in the shape GetGraphicOverrideRuleGroups returns them.",
                "items": {
                    "type": "object",
                    "properties": {
                        "name": {
                            "type": "string",
                            "description": "The name of the rule group."
                        },
                        "graphicOverrideRuleIds": {
                            "type": "array",
                            "description": "The rules of the group in their new order. Each must be a rule of this group, listed once. The listed rules come first, in this order; the rules of the group that are not listed keep their order after them.",
                            "items": {
                                "$ref": "#/GraphicOverrideRuleIdArrayItem"
                            }
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "name",
                        "graphicOverrideRuleIds"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "graphicOverrideRuleGroups"
        ]
    })";
}

GS::Optional<GS::UniString> SetGraphicOverrideRuleOrderCommand::GetRawResponseSchema () const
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

GS::ObjectState SetGraphicOverrideRuleOrderCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> graphicOverrideRuleGroups;
    if (!parameters.Get ("graphicOverrideRuleGroups", graphicOverrideRuleGroups)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'graphicOverrideRuleGroups' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    ACAPI_CallUndoableCommand ("Set Graphic Override Rule Order", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : graphicOverrideRuleGroups) {
            GS::UniString ruleGroupName;
            if (!item.Get ("name", ruleGroupName)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Missing 'name' parameter."));
                continue;
            }
            GS::Array<GS::ObjectState> graphicOverrideRuleIds;
            if (!item.Get ("graphicOverrideRuleIds", graphicOverrideRuleIds)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Missing 'graphicOverrideRuleIds' parameter."));
                continue;
            }

            API_Guid ruleGroupGuid = APINULLGuid;
            GS::Array<API_Guid> currentRuleIds;
            if (!FindRuleGroupByName (ruleGroupName, ruleGroupGuid, &currentRuleIds)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADNAME, "No rule group is named '" + ruleGroupName + "'."));
                continue;
            }

            // Archicad takes the complete order of the group: the listed rules first, then the
            // rules of the group that are not listed, in the order they have now.
            GS::Array<API_Guid> orderedRuleIds;
            GS::UniString errorMessage;
            for (const API_Guid& ruleGuid : GetRuleGuidsFromArray (graphicOverrideRuleIds)) {
                if (!currentRuleIds.Contains (ruleGuid)) {
                    errorMessage = "The rule " + APIGuidToString (ruleGuid) + " is not in the rule group '" + ruleGroupName + "'.";
                    break;
                }
                if (orderedRuleIds.Contains (ruleGuid)) {
                    errorMessage = "The rule " + APIGuidToString (ruleGuid) + " is listed more than once.";
                    break;
                }
                orderedRuleIds.Push (ruleGuid);
            }
            if (!errorMessage.IsEmpty ()) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, errorMessage));
                continue;
            }
            for (const API_Guid& ruleGuid : currentRuleIds) {
                if (!orderedRuleIds.Contains (ruleGuid)) {
                    orderedRuleIds.Push (ruleGuid);
                }
            }

            const GSErrCode err = ACAPI_GraphicalOverride_SetOverrideRuleOrder (ruleGroupGuid, orderedRuleIds);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to set the rule order of the rule group '" + ruleGroupName + "'."));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

RenameGraphicOverrideRuleGroupsCommand::RenameGraphicOverrideRuleGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String RenameGraphicOverrideRuleGroupsCommand::GetName () const
{
    return "RenameGraphicOverrideRuleGroups";
}

GS::Optional<GS::UniString> RenameGraphicOverrideRuleGroupsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "ruleGroups": {
                "type": "array",
                "description": "The rule groups to rename. Their rules and the combinations that contain them are kept.",
                "items": {
                    "$ref": "#/GraphicOverrideRuleGroupRename"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "ruleGroups"
        ]
    })";
}

GS::Optional<GS::UniString> RenameGraphicOverrideRuleGroupsCommand::GetRawResponseSchema () const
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

GS::ObjectState RenameGraphicOverrideRuleGroupsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> ruleGroups;
    if (!parameters.Get ("ruleGroups", ruleGroups)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'ruleGroups' parameter.");
    }

    // Looked up again for each item, so a group renamed by an earlier item is found by its new name.
    const auto findRuleGroup = [] (const GS::UniString& name, API_OverrideRuleGroup& foundRuleGroup) -> bool {
        GS::Array<API_Guid> ruleGroupIds;
        if (ACAPI_GraphicalOverride_GetOverrideRuleGroupList (ruleGroupIds) != NoError) {
            return false;
        }
        for (const API_Guid& ruleGroupId : ruleGroupIds) {
            API_OverrideRuleGroup ruleGroup = {};
            ruleGroup.guid = ruleGroupId;
            if (ACAPI_GraphicalOverride_GetOverrideRuleGroup (ruleGroup) == NoError && ruleGroup.name == name) {
                foundRuleGroup = ruleGroup;
                return true;
            }
        }
        return false;
    };

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    ACAPI_CallUndoableCommand ("Rename Graphic Override Rule Groups", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : ruleGroups) {
            GS::UniString name;
            GS::UniString newName;
            if (!item.Get ("name", name) || !item.Get ("newName", newName)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Invalid or missing 'name' or 'newName'."));
                continue;
            }
            if (newName.IsEmpty ()) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "The new name of the rule group '" + name + "' is empty."));
                continue;
            }

            API_OverrideRuleGroup ruleGroup = {};
            if (!findRuleGroup (name, ruleGroup)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADNAME, "No rule group is named '" + name + "'."));
                continue;
            }
            if (newName == name) {
                executionResults (CreateSuccessfulExecutionResult ());
                continue;
            }
            API_OverrideRuleGroup otherRuleGroup = {};
            if (findRuleGroup (newName, otherRuleGroup)) {
                executionResults (CreateFailedExecutionResult (APIERR_NAMEALREADYUSED, "Another rule group is already named '" + newName + "'."));
                continue;
            }

            // The group is read whole and only its name is changed, so nothing else of it is reset.
            ruleGroup.name = newName;
            const GSErrCode err = ACAPI_GraphicalOverride_ChangeOverrideRuleGroup (ruleGroup);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to rename the rule group '" + name + "'."));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

DeleteGraphicOverrideRuleGroupsCommand::DeleteGraphicOverrideRuleGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteGraphicOverrideRuleGroupsCommand::GetName () const
{
    return "DeleteGraphicOverrideRuleGroups";
}

GS::Optional<GS::UniString> DeleteGraphicOverrideRuleGroupsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "ruleGroupNames": {
                "type": "array",
                "description": "The names of the rule groups to delete.",
                "items": {
                    "type": "string"
                }
            },
            "moveRulesToGroup": {
                "type": "string",
                "description": "The name of the rule group the rules of the deleted groups are moved to, so they are kept. Created when no rule group has this name."
            },
            "deleteRules": {
                "type": "boolean",
                "description": "Delete the rules of the deleted groups too. Without this or moveRulesToGroup, a group that still contains rules is not deleted."
            }
        },
        "additionalProperties": false,
        "required": [
            "ruleGroupNames"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteGraphicOverrideRuleGroupsCommand::GetRawResponseSchema () const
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

GS::ObjectState DeleteGraphicOverrideRuleGroupsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::UniString> ruleGroupNames;
    if (!parameters.Get ("ruleGroupNames", ruleGroupNames)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'ruleGroupNames' parameter.");
    }
    GS::UniString moveRulesToGroup;
    const bool moveRules = parameters.Get ("moveRulesToGroup", moveRulesToGroup);
    bool deleteRules = false;
    parameters.Get ("deleteRules", deleteRules);
    if (moveRules && deleteRules) {
        return CreateErrorResponse (APIERR_BADPARS, "Give either 'moveRulesToGroup' or 'deleteRules', not both.");
    }

    // Archicad deletes the rules of a group together with the group, and a rule cannot live
    // outside a group. So the rules are moved first, deleted on request, or the group is kept.

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    ACAPI_CallUndoableCommand ("Delete Graphic Override Rule Groups", [&] () -> GSErrCode {
        for (const GS::UniString& ruleGroupName : ruleGroupNames) {
            API_Guid ruleGroupGuid = APINULLGuid;
            GS::Array<API_Guid> ruleIds;
            if (!FindRuleGroupByName (ruleGroupName, ruleGroupGuid, &ruleIds)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADNAME, "No rule group is named '" + ruleGroupName + "'."));
                continue;
            }

            if (!ruleIds.IsEmpty () && moveRules) {
                if (moveRulesToGroup == ruleGroupName) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "The rules of '" + ruleGroupName + "' cannot be moved into the group itself."));
                    continue;
                }
                API_Guid targetGuid = APINULLGuid;
                GSErrCode err = FindOrCreateRuleGroup (moveRulesToGroup, targetGuid);
                if (err != NoError) {
                    executionResults (CreateFailedExecutionResult (err, "Failed to find or create the rule group '" + moveRulesToGroup + "'."));
                    continue;
                }
                // nextRule nullptr appends the rule to the target group, so the rules keep their order.
                UIndex movedCount = 0;
                for (; movedCount < ruleIds.GetSize (); ++movedCount) {
                    err = ACAPI_GraphicalOverride_MoveOverrideRule (ruleIds[movedCount], targetGuid, nullptr);
                    if (err != NoError) {
                        break;
                    }
                }
                if (err != NoError) {
                    // Put the rules already moved back in front of the one that failed, in their order,
                    // so the group is left as it was.
                    for (UIndex i = 0; i < movedCount; ++i) {
                        ACAPI_GraphicalOverride_MoveOverrideRule (ruleIds[i], ruleGroupGuid, &ruleIds[movedCount]);
                    }
                    executionResults (CreateFailedExecutionResult (err, "Failed to move the rules of '" + ruleGroupName + "'. The group and its rules are kept."));
                    continue;
                }
            } else if (!ruleIds.IsEmpty () && !deleteRules) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "The rule group '" + ruleGroupName + "' still contains " + GS::ValueToUniString (ruleIds.GetSize ()) + " rule(s). Set 'moveRulesToGroup' to keep them or 'deleteRules' to delete them."));
                continue;
            }

            const GSErrCode err = ACAPI_GraphicalOverride_DeleteOverrideRuleGroup (ruleGroupGuid);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to delete the rule group '" + ruleGroupName + "'."));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

SetGraphicOverrideRuleGroupOrderCommand::SetGraphicOverrideRuleGroupOrderCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetGraphicOverrideRuleGroupOrderCommand::GetName () const
{
    return "SetGraphicOverrideRuleGroupOrder";
}

GS::Optional<GS::UniString> SetGraphicOverrideRuleGroupOrderCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "ruleGroupNames": {
                "type": "array",
                "description": "The names of the rule groups in their new order. The groups not listed keep their order and follow the listed ones. Built-in groups, like the Renovation group, cannot be listed and keep their place.",
                "items": {
                    "type": "string"
                },
                "minItems": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "ruleGroupNames"
        ]
    })";
}

GS::Optional<GS::UniString> SetGraphicOverrideRuleGroupOrderCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState SetGraphicOverrideRuleGroupOrderCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::UniString> ruleGroupNames;
    if (!parameters.Get ("ruleGroupNames", ruleGroupNames) || ruleGroupNames.IsEmpty ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "Invalid or missing 'ruleGroupNames' parameter.");
    }

    GS::Array<API_Guid> ruleGroupIds;
    GSErrCode err = ACAPI_GraphicalOverride_GetOverrideRuleGroupList (ruleGroupIds);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the graphic override rule groups.");
    }

    GS::Array<GS::UniString> currentNames;
    for (const API_Guid& ruleGroupId : ruleGroupIds) {
        API_OverrideRuleGroup ruleGroup = {};
        ruleGroup.guid = ruleGroupId;
        err = ACAPI_GraphicalOverride_GetOverrideRuleGroup (ruleGroup);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Failed to get a graphic override rule group.");
        }
        currentNames.Push (ruleGroup.name);
    }

    GS::Array<UIndex> listedIndices;
    for (const GS::UniString& name : ruleGroupNames) {
        UIndex index = 0;
        while (index < currentNames.GetSize () && currentNames[index] != name) {
            ++index;
        }
        if (index == currentNames.GetSize ()) {
            return CreateFailedExecutionResult (APIERR_BADNAME, "No rule group is named '" + name + "'.");
        }
        if (listedIndices.Contains (index)) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "The rule group '" + name + "' is listed more than once.");
        }
        listedIndices.Push (index);
    }

    GS::UniString builtInListedName;
    err = ACAPI_CallUndoableCommand ("Set Graphic Override Rule Group Order", [&] () -> GSErrCode {
        // Archicad refuses to move a built-in rule group (APIERR_NOACCESSRIGHT), e.g. the Renovation group at the
        // top, and the API has no flag for it. Renaming a group to its own name changes nothing and fails only for
        // a built-in group, so that is how they are found. Built-in groups keep their place.
        GS::Array<bool> isBuiltIn;
        for (UIndex i = 0; i < ruleGroupIds.GetSize (); ++i) {
            const API_OverrideRuleGroup ruleGroup = { ruleGroupIds[i], currentNames[i] };
            isBuiltIn.Push (ACAPI_GraphicalOverride_ChangeOverrideRuleGroup (ruleGroup) == APIERR_NOACCESSRIGHT);
        }
        for (UIndex index : listedIndices) {
            if (isBuiltIn[index]) {
                builtInListedName = currentNames[index];
                return APIERR_NOACCESSRIGHT;
            }
        }

        // The listed groups come first among the movable ones in the given order, then the other movable groups in
        // their current order. They fill the slots of the movable groups, so every group of the project is passed.
        GS::Array<API_Guid> movableOrder;
        for (UIndex index : listedIndices) {
            movableOrder.Push (ruleGroupIds[index]);
        }
        for (UIndex i = 0; i < ruleGroupIds.GetSize (); ++i) {
            if (!isBuiltIn[i] && !listedIndices.Contains (i)) {
                movableOrder.Push (ruleGroupIds[i]);
            }
        }
        GS::Array<API_Guid> orderedRuleGroupIds;
        UIndex nextMovable = 0;
        for (UIndex i = 0; i < ruleGroupIds.GetSize (); ++i) {
            orderedRuleGroupIds.Push (isBuiltIn[i] ? ruleGroupIds[i] : movableOrder[nextMovable++]);
        }
        return ACAPI_GraphicalOverride_SetOverrideRuleGroupOrder (orderedRuleGroupIds);
    });
    if (!builtInListedName.IsEmpty ()) {
        return CreateFailedExecutionResult (APIERR_NOACCESSRIGHT, "The rule group '" + builtInListedName + "' is built in and cannot be moved.");
    }
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to set the order of the graphic override rule groups.");
    }

    return CreateSuccessfulExecutionResult ();
#else
    UNUSED_PARAMETER (parameters);
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

DeleteGraphicOverrideCombinationsCommand::DeleteGraphicOverrideCombinationsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteGraphicOverrideCombinationsCommand::GetName () const
{
    return "DeleteGraphicOverrideCombinations";
}

GS::Optional<GS::UniString> DeleteGraphicOverrideCombinationsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "graphicOverrideCombinationIds": {
                "type": "array",
                "description": "The graphic override combinations to delete. Their rules are kept.",
                "items": {
                    "$ref": "#/GraphicOverrideCombinationIdArrayItem"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "graphicOverrideCombinationIds"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteGraphicOverrideCombinationsCommand::GetRawResponseSchema () const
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

GS::ObjectState DeleteGraphicOverrideCombinationsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> graphicOverrideCombinationIds;
    if (!parameters.Get ("graphicOverrideCombinationIds", graphicOverrideCombinationIds)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'graphicOverrideCombinationIds' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    ACAPI_CallUndoableCommand ("Delete Graphic Override Combinations", [&] () -> GSErrCode {
        for (const GS::ObjectState& combinationId : graphicOverrideCombinationIds) {
            const API_Guid combinationGuid = GetGuidFromArrayItem ("graphicOverrideCombinationId", combinationId);
            const GSErrCode err = ACAPI_GraphicalOverride_DeleteOverrideCombination (combinationGuid);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to delete the graphic override combination."));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
#else
    GS::Array<GS::ObjectState> graphicOverrideCombinationIds;
    if (!parameters.Get ("graphicOverrideCombinationIds", graphicOverrideCombinationIds)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'graphicOverrideCombinationIds' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    ACAPI_CallUndoableCommand ("Delete Graphic Override Combinations", [&] () -> GSErrCode {
        for (const GS::ObjectState& combinationId : graphicOverrideCombinationIds) {
            const API_Guid combinationGuid = GetGuidFromArrayItem ("graphicOverrideCombinationId", combinationId);
            const GSErrCode err = ACAPI_Override_DeleteOverrideCombination (combinationGuid);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to delete the graphic override combination."));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
#endif
}

MoveGraphicOverrideRulesCommand::MoveGraphicOverrideRulesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String MoveGraphicOverrideRulesCommand::GetName () const
{
    return "MoveGraphicOverrideRules";
}

GS::Optional<GS::UniString> MoveGraphicOverrideRulesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "graphicOverrideRules": {
                "type": "array",
                "description": "The rules to move, processed in this order.",
                "items": {
                    "$ref": "#/GraphicOverrideRuleMove"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "graphicOverrideRules"
        ]
    })";
}

GS::Optional<GS::UniString> MoveGraphicOverrideRulesCommand::GetRawResponseSchema () const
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

GS::ObjectState MoveGraphicOverrideRulesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> graphicOverrideRules;
    if (!parameters.Get ("graphicOverrideRules", graphicOverrideRules)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing 'graphicOverrideRules' parameter.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    ACAPI_CallUndoableCommand ("Move Graphic Override Rules", [&] () -> GSErrCode {
        for (const GS::ObjectState& item : graphicOverrideRules) {
            const GS::ObjectState* ruleId = item.Get ("graphicOverrideRuleId");
            GS::UniString ruleGroupName;
            if (ruleId == nullptr || !item.Get ("ruleGroupName", ruleGroupName)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Missing 'graphicOverrideRuleId' or 'ruleGroupName' parameter."));
                continue;
            }
            API_OverrideRule rule = {};
            rule.guid = GetGuidFromObjectState (*ruleId);
            if (!IsGraphicOverrideRule (rule.guid) || ACAPI_GraphicalOverride_GetOverrideRuleById (rule) != NoError) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "The graphic override rule does not exist."));
                continue;
            }
            API_Guid targetGuid = APINULLGuid;
            GS::Array<API_Guid> targetRuleIds;
            const bool targetIsNew = !FindRuleGroupByName (ruleGroupName, targetGuid, &targetRuleIds);
            const GS::ObjectState* beforeId = item.Get ("beforeGraphicOverrideRuleId");
            API_Guid beforeGuid = APINULLGuid;
            if (beforeId != nullptr) {
                beforeGuid = GetGuidFromObjectState (*beforeId);
                if (!targetRuleIds.Contains (beforeGuid)) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "'beforeGraphicOverrideRuleId' is not a rule of the group '" + ruleGroupName + "'."));
                    continue;
                }
                if (beforeGuid == rule.guid) {
                    executionResults (CreateSuccessfulExecutionResult ());
                    continue;
                }
            }
            GSErrCode err = FindOrCreateRuleGroup (ruleGroupName, targetGuid);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to find or create the rule group '" + ruleGroupName + "'."));
                continue;
            }
            // Archicad refuses to move a rule into its own group (APIERR_NAMEALREADYUSED): change its place
            // in the group's order instead.
            if (targetRuleIds.Contains (rule.guid)) {
                GS::Array<API_Guid> newOrder;
                for (const API_Guid& ruleGuid : targetRuleIds) {
                    if (ruleGuid == rule.guid) {
                        continue;
                    }
                    if (beforeId != nullptr && ruleGuid == beforeGuid) {
                        newOrder.Push (rule.guid);
                    }
                    newOrder.Push (ruleGuid);
                }
                if (beforeId == nullptr) {
                    newOrder.Push (rule.guid);
                }
                err = ACAPI_GraphicalOverride_SetOverrideRuleOrder (targetGuid, newOrder);
            } else {
                err = ACAPI_GraphicalOverride_MoveOverrideRule (rule.guid, targetGuid, beforeId != nullptr ? &beforeGuid : nullptr);
            }
            if (err != NoError) {
                if (targetIsNew) {
                    ACAPI_GraphicalOverride_DeleteOverrideRuleGroup (targetGuid);
                }
                const GS::UniString reason =
                    err == APIERR_NAMEALREADYUSED ? " The target group already holds a rule with this name." :
                    err == APIERR_NOACCESSRIGHT ? " Built-in rules, like the renovation rules, cannot be moved." : "";
                executionResults (CreateFailedExecutionResult (err, "Failed to move the rule '" + rule.name + "'." + reason));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}
