#include "ClassificationCommands.hpp"
#include "CommandCancel.hpp"
#include "MigrationHelper.hpp"
#include "NotificationCommands.hpp"

#ifdef ServerMainVers_2900
#include <chrono>
#endif
#include <algorithm>
#include <string>
#include <vector>

GetClassificationsOfElementsCommand::GetClassificationsOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetClassificationsOfElementsCommand::GetName () const
{
    return "GetClassificationsOfElements";
}

GS::Optional<GS::UniString> GetClassificationsOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            },
            "classificationSystemIds": {
                "$ref": "#/ClassificationSystemIds"
            }
        },
        "additionalProperties": false,
        "required": [
            "elements",
            "classificationSystemIds"
        ]
    })";
}

GS::Optional<GS::UniString> GetClassificationsOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementClassifications": {
                "$ref": "#/ElementClassificationsOrErrors",
                "description": "Order of the ids are the same as in the input. Non-existing elements or non-existing classification systems are represented by error objects."
            },
            "cancelled": {
                "$ref": "#/CancelledFlag"
            }
        },
        "additionalProperties": false,
        "required": [
            "elementClassifications"
        ]
    })";
}

GS::ObjectState GetClassificationsOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::Array<GS::ObjectState> classificationSystemIds;
    parameters.Get ("classificationSystemIds", classificationSystemIds);

    GS::ObjectState response;
    const auto& elementClassifications = response.AddList<GS::ObjectState> ("elementClassifications");

    CommandProgress progress ("Classifications", static_cast<UInt32> (elements.GetSize ()));
    UInt32 done = 0;
    for (const GS::ObjectState& element : elements) {
        if (!progress.Step (done++)) {
            break;
        }
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            elementClassifications (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        const API_Guid elemGuid = GetGuidFromObjectState (*elementId);

        GS::ObjectState elementClassification;
        const auto& classificationIds = elementClassification.AddList<GS::ObjectState> ("classificationIds");

        for (const GS::ObjectState& classificationSystemId : classificationSystemIds) {
            const GS::ObjectState* systemId = classificationSystemId.Get ("classificationSystemId");
            if (systemId == nullptr) {
                classificationIds (CreateErrorResponse (APIERR_BADPARS, "classificationSystemId is missing"));
                continue;
            }

            const API_Guid systemGuid = GetGuidFromObjectState (*systemId);

            API_ClassificationItem item;
            GSErrCode err = ACAPI_Element_GetClassificationInSystem (elemGuid, systemGuid, item);

            if (err != NoError) {
                classificationIds (CreateErrorResponse (err, "Failed to get classification item"));
                continue;
            }

            GS::ObjectState classificationId ("classificationSystemId", GS::ObjectState ("guid", APIGuidToString (systemGuid)));
            if (item.guid != APINULLGuid) {
                classificationId.Add ("classificationItemId", GS::ObjectState ("guid", APIGuidToString (item.guid)));
            }
            classificationIds (classificationId);
        }

        elementClassifications (elementClassification);
    }

    AddCancelledField (response, progress);
    return response;
}

GetElementsByClassificationCommand::GetElementsByClassificationCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetElementsByClassificationCommand::GetName () const
{
    return "GetElementsByClassification";
}

GS::Optional<GS::UniString> GetElementsByClassificationCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "classificationItemIds": {
                "$ref": "#/ClassificationItemIds"
            }
        },
        "additionalProperties": false,
        "required": [
            "classificationItemIds"
        ]
    })";
}

GS::Optional<GS::UniString> GetElementsByClassificationCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementsOfClassificationItems": {
                "type": "array",
                "description": "The elements classified with each classification item, aligned with the input, or an error for a non-existing classification item.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/ClassificationItemElements"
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
            "elementsOfClassificationItems"
        ]
    })";
}

GS::ObjectState GetElementsByClassificationCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> classificationItemIds;
    parameters.Get ("classificationItemIds", classificationItemIds);

    GS::ObjectState response;
    const auto& elementsOfClassificationItems = response.AddList<GS::ObjectState> ("elementsOfClassificationItems");

    for (const GS::ObjectState& classificationItemId : classificationItemIds) {
        const GS::ObjectState* itemId = classificationItemId.Get ("classificationItemId");
        if (itemId == nullptr) {
            elementsOfClassificationItems (CreateErrorResponse (APIERR_BADPARS, "classificationItemId is missing"));
            continue;
        }

        const API_Guid itemGuid = GetGuidFromObjectState (*itemId);

        GS::Array<API_Guid> elemGuids;
        GSErrCode err = ACAPI_Element_GetElementsWithClassification (itemGuid, elemGuids);
        if (err != NoError) {
            elementsOfClassificationItems (CreateErrorResponse (err, "Failed to get the elements of the classification item"));
            continue;
        }

        GS::ObjectState elementsOfClassificationItem;
        const auto& elements = elementsOfClassificationItem.AddList<GS::ObjectState> ("elements");
        for (const API_Guid& elemGuid : elemGuids) {
            elements (CreateElementIdObjectState (elemGuid));
        }
        elementsOfClassificationItems (elementsOfClassificationItem);
    }

    return response;
}

SetClassificationsOfElementsCommand::SetClassificationsOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetClassificationsOfElementsCommand::GetName () const
{
    return "SetClassificationsOfElements";
}

GS::Optional<GS::UniString> SetClassificationsOfElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementClassifications": {
                "$ref": "#/ElementClassifications"
            },
            "dryRun": {
                "$ref": "#/DryRun"
            }
        },
        "additionalProperties": false,
        "required": [
            "elementClassifications"
        ]
    })";
}

GS::Optional<GS::UniString> SetClassificationsOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "dryRun": {
                "$ref": "#/DryRunFlag"
            },
            "executionResults": {
                "$ref": "#/ChangeExecutionResults",
                "description": "One result for each item of elementClassifications, in the order of the input. On a dry run an item that passes every check made before writing (the classification item and its system exist, the element's classification in that system can be read) gets wouldChange: oldValue is the element's classificationId in the system now and newValue the one a real run would set, both as GetClassificationsOfElements gives them (without classificationItemId when the element is or would be unclassified in the system). An item whose element already has that classification in the system, so a real run would change nothing, gets only success, without wouldChange. Archicad can still refuse an item that passes them."
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

// A classificationId as GetClassificationsOfElements gives it: without classificationItemId when itemGuid is APINULLGuid (unclassified).
static GS::ObjectState CreateClassificationIdObjectState (const API_Guid& systemGuid, const API_Guid& itemGuid)
{
    GS::ObjectState classificationId ("classificationSystemId", GS::ObjectState ("guid", APIGuidToString (systemGuid)));
    if (itemGuid != APINULLGuid) {
        classificationId.Add ("classificationItemId", GS::ObjectState ("guid", APIGuidToString (itemGuid)));
    }
    return classificationId;
}

// Archicad refuses to change the classification of an element on a hidden layer with
// APIERR_READONLY (#3092), which says nothing about the layer; the refusal is explained like an
// element edit refusal (hidden or locked layer, Teamwork reservation, Edit > Locking).
static GS::UniString GetClassificationChangeFailureMessage (GSErrCode err, const API_Guid& elemGuid, const char* message)
{
    API_Elem_Head elemHead = {};
    elemHead.guid = elemGuid;
    if (ACAPI_Element_GetHeader (&elemHead) != NoError) {
        return message;
    }
    const GS::UniString refusal = DescribeElementEditRefusal (err == APIERR_READONLY ? APIERR_GENERAL : err, elemHead);
    if (refusal.IsEmpty ()) {
        return message;
    }
    return GS::UniString (message) + ", because " + refusal;
}

static bool IsElementOnHiddenLayer (const API_Guid& elemGuid)
{
    API_Elem_Head elemHead = {};
    elemHead.guid = elemGuid;
    if (ACAPI_Element_GetHeader (&elemHead) != NoError) {
        return false;
    }
    API_Attribute layerAttr = {};
    layerAttr.header.typeID = API_LayerID;
    layerAttr.header.index = elemHead.layer;
    return ACAPI_Attribute_Get (&layerAttr) == NoError && (layerAttr.header.flags & APILay_Hidden) != 0;
}

GS::ObjectState SetClassificationsOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elementClassifications;
    parameters.Get ("elementClassifications", elementClassifications);
    const bool dryRun = IsDryRun (parameters);

    GS::ObjectState response;
    AddDryRunField (response, dryRun);
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    // A classification change may leave the element's modification stamp as it was, so the
    // elements classified are marked changed for the notification clients.
    ElementChangeReporter changeReporter;
    for (const GS::ObjectState& elementClassification : elementClassifications) {
        const GS::ObjectState* elementId = elementClassification.Get ("elementId");
        if (elementId != nullptr) {
            changeReporter.Add (GetGuidFromObjectState (*elementId));
        }
    }

    CommandProgress progress ("Setting classifications", static_cast<UInt32> (elementClassifications.GetSize ()));
    UInt32 done = 0;
    // On a dry run the same checks are made, outside an undo scope, and each classification that
    // would be set is reported with the element's classification in that system now.
    CallUndoableCommandOrDryRun (dryRun, "SetClassificationsOfElementsCommand", [&] () -> GSErrCode {
        for (const GS::ObjectState& elementClassification : elementClassifications) {
            if (!progress.Step (done++)) {
                return APIERR_CANCEL;
            }
            const GS::ObjectState* elementId = elementClassification.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            const API_Guid elemGuid = GetGuidFromObjectState (*elementId);

            const GS::ObjectState* classificationId = elementClassification.Get ("classificationId");
            if (classificationId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "classificationId is missing"));
                continue;
            }

            const GS::ObjectState* classificationItemId = classificationId->Get ("classificationItemId");
            if (classificationItemId != nullptr) {
                const API_Guid classificationItemGuid = GetGuidFromObjectState (*classificationItemId);

                if (dryRun) {
                    // ACAPI_Element_AddClassificationItem fails on an item or element that does not
                    // exist; reading the item's system and the element's classification in it fails the same way.
                    API_ClassificationSystem system;
                    GSErrCode err = ACAPI_Classification_GetClassificationItemSystem (classificationItemGuid, system);
                    API_ClassificationItem oldItem;
                    if (err == NoError) {
                        err = ACAPI_Element_GetClassificationInSystem (elemGuid, system.guid, oldItem);
                    }
                    if (err != NoError) {
                        executionResults (CreateFailedExecutionResult (err, "Failed to set classification item for element"));
                        continue;
                    }
                    // Archicad refuses the write on a hidden layer (#3092), so the dry run does too.
                    if (IsElementOnHiddenLayer (elemGuid)) {
                        executionResults (CreateFailedExecutionResult (APIERR_READONLY, "Failed to set classification item for element, because its layer is hidden"));
                        continue;
                    }
                    // An element that already has the item would not change (#3460).
                    if (oldItem.guid == classificationItemGuid) {
                        executionResults (CreateSuccessfulExecutionResult ());
                        continue;
                    }
                    executionResults (CreateWouldChangeExecutionResult (GS::ObjectState (
                        "oldValue", CreateClassificationIdObjectState (system.guid, oldItem.guid),
                        "newValue", CreateClassificationIdObjectState (system.guid, classificationItemGuid))));
                    continue;
                }

                const GSErrCode err = ACAPI_Element_AddClassificationItem (elemGuid, classificationItemGuid);
                if (err != NoError) {
                    executionResults (CreateFailedExecutionResult (err, GetClassificationChangeFailureMessage (err, elemGuid, "Failed to set classification item for element")));
                    continue;
                }
            } else {
                const GS::ObjectState* classificationSystemId = classificationId->Get ("classificationSystemId");
                if (classificationSystemId == nullptr) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "classificationSystemId is missing"));
                    continue;
                }

                const API_Guid classificationSystemGuid = GetGuidFromObjectState (*classificationSystemId);

                API_ClassificationItem item;
                GSErrCode err = ACAPI_Element_GetClassificationInSystem (elemGuid, classificationSystemGuid, item);
                if (err != NoError) {
                    executionResults (CreateFailedExecutionResult (err, "Failed to get classification item for element"));
                    continue;
                }

                if (dryRun) {
                    // An element unclassified in the system would not change (#3460).
                    if (item.guid == APINULLGuid) {
                        executionResults (CreateSuccessfulExecutionResult ());
                        continue;
                    }
                    executionResults (CreateWouldChangeExecutionResult (GS::ObjectState (
                        "oldValue", CreateClassificationIdObjectState (classificationSystemGuid, item.guid),
                        "newValue", CreateClassificationIdObjectState (classificationSystemGuid, APINULLGuid))));
                    continue;
                }

                if (item.guid != APINULLGuid) {
                    err = ACAPI_Element_RemoveClassificationItem (elemGuid, item.guid);
                    if (err != NoError) {
                        executionResults (CreateFailedExecutionResult (err, GetClassificationChangeFailureMessage (err, elemGuid, "Failed to remove classification item for element")));
                        continue;
                    }
                }
            }

            changeReporter.MarkChanged (elemGuid);
            executionResults (CreateSuccessfulExecutionResult ());
        }

        return NoError;
    });
    if (progress.IsCancelled ()) {
        return CreateCancelledErrorResponse (progress);
    }

    if (!dryRun) {
        changeReporter.Report ();
    }

    return response;
}

GetClassificationsOfAttributesCommand::GetClassificationsOfAttributesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetClassificationsOfAttributesCommand::GetName () const
{
    return "GetClassificationsOfAttributes";
}

GS::Optional<GS::UniString> GetClassificationsOfAttributesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "attributeIds": {
                "$ref": "#/AttributeIds"
            }
        },
        "additionalProperties": false,
        "required": [
            "attributeIds"
        ]
    })";
}

GS::Optional<GS::UniString> GetClassificationsOfAttributesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "attributeClassifications": {
                "type": "array",
                "description": "The classifications of the attributes, in the order of the input. A non-existing attribute is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AttributeClassifications"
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
            "attributeClassifications"
        ]
    })";
}

GS::ObjectState GetClassificationsOfAttributesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> attributeIds;
    parameters.Get ("attributeIds", attributeIds);

    GS::ObjectState response;
    const auto& attributeClassifications = response.AddList<GS::ObjectState> ("attributeClassifications");

    for (const GS::ObjectState& attribute : attributeIds) {
        const GS::ObjectState* attributeId = attribute.Get ("attributeId");
        if (attributeId == nullptr) {
            attributeClassifications (CreateErrorResponse (APIERR_BADPARS, "attributeId is missing"));
            continue;
        }

        const API_Attr_Head attrHead = GetAttributeHeadFromGuid (GetGuidFromObjectState (*attributeId));
        if (attrHead.typeID == API_ZombieAttrID) {
            attributeClassifications (CreateErrorResponse (APIERR_BADID, "Attribute not found"));
            continue;
        }

        GS::Array<GS::Pair<API_Guid, API_Guid>> systemItemPairs;
        const GSErrCode err = ACAPI_Attribute_GetClassificationItems (attrHead, systemItemPairs);
        if (err != NoError) {
            attributeClassifications (CreateErrorResponse (err, "Failed to get the classifications of the attribute"));
            continue;
        }

        GS::ObjectState attributeClassification;
        const auto& classificationIds = attributeClassification.AddList<GS::ObjectState> ("classificationIds");
        for (const GS::Pair<API_Guid, API_Guid>& systemItemPair : systemItemPairs) {
            classificationIds (GS::ObjectState (
                "classificationSystemId", CreateGuidObjectState (systemItemPair.first),
                "classificationItemId", CreateGuidObjectState (systemItemPair.second)));
        }

        attributeClassifications (attributeClassification);
    }

    return response;
}

SetClassificationsOfAttributesCommand::SetClassificationsOfAttributesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetClassificationsOfAttributesCommand::GetName () const
{
    return "SetClassificationsOfAttributes";
}

GS::Optional<GS::UniString> SetClassificationsOfAttributesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "attributeClassifications": {
                "type": "array",
                "description": "The classifications to set, one per attribute and classification system.",
                "items": {
                    "$ref": "#/AttributeClassification"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "attributeClassifications"
        ]
    })";
}

GS::Optional<GS::UniString> SetClassificationsOfAttributesCommand::GetRawResponseSchema () const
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

static GS::UniString DescribeAttributeClassificationError (GSErrCode err, const GS::UniString& action)
{
    switch (err) {
        case APIERR_READONLY:          return action + ": the attribute cannot be modified (e.g. it comes from a hotlink) or you have no right to classify attributes in the teamwork project";
        case APIERR_BADID:             return action + ": classification item not found";
        case APIERR_BADCLASSIFICATION: return action + ": the classification item is not available for the attribute";
        case APIERR_BADPARS:           return action + ": the attribute does not have the classification item";
        default:                       return action;
    }
}

// The classification item of the attribute in the given system, or NoValue when it is unclassified there.
static GS::Optional<API_Guid> GetClassificationItemOfAttributeInSystem (const GS::Array<GS::Pair<API_Guid, API_Guid>>& systemItemPairs, const API_Guid& systemGuid)
{
    for (const GS::Pair<API_Guid, API_Guid>& systemItemPair : systemItemPairs) {
        if (systemItemPair.first == systemGuid) {
            return systemItemPair.second;
        }
    }
    return GS::NoValue;
}

GS::ObjectState SetClassificationsOfAttributesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> attributeClassifications;
    parameters.Get ("attributeClassifications", attributeClassifications);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    CallUndoableCommand ("SetClassificationsOfAttributesCommand", [&] () -> GSErrCode {
        for (const GS::ObjectState& attributeClassification : attributeClassifications) {
            const GS::ObjectState* attributeId = attributeClassification.Get ("attributeId");
            if (attributeId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "attributeId is missing"));
                continue;
            }

            const GS::ObjectState* classificationId = attributeClassification.Get ("classificationId");
            if (classificationId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "classificationId is missing"));
                continue;
            }

            const GS::ObjectState* classificationSystemId = classificationId->Get ("classificationSystemId");
            if (classificationSystemId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "classificationSystemId is missing"));
                continue;
            }

            const API_Attr_Head attrHead = GetAttributeHeadFromGuid (GetGuidFromObjectState (*attributeId));
            if (attrHead.typeID == API_ZombieAttrID) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "Attribute not found"));
                continue;
            }

            const API_Guid systemGuid = GetGuidFromObjectState (*classificationSystemId);

            GS::Array<GS::Pair<API_Guid, API_Guid>> systemItemPairs;
            GSErrCode err = ACAPI_Attribute_GetClassificationItems (attrHead, systemItemPairs);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to get the classifications of the attribute"));
                continue;
            }

            const GS::Optional<API_Guid> currentItemGuid = GetClassificationItemOfAttributeInSystem (systemItemPairs, systemGuid);

            const GS::ObjectState* classificationItemId = classificationId->Get ("classificationItemId");
            if (classificationItemId != nullptr) {
                const API_Guid itemGuid = GetGuidFromObjectState (*classificationItemId);

                if (currentItemGuid.HasValue () && currentItemGuid.Get () == itemGuid) {
                    executionResults (CreateSuccessfulExecutionResult ());
                    continue;
                }

                err = ACAPI_Attribute_AddClassificationItem (attrHead, itemGuid);
                if (err != NoError) {
                    executionResults (CreateFailedExecutionResult (err, DescribeAttributeClassificationError (err, "Failed to set the classification item of the attribute")));
                    continue;
                }

                // The new item replaces the previous one of its system. Archicad may already have done so;
                // when it has not, the previous item is removed here so the attribute keeps one item per system.
                systemItemPairs.Clear ();
                if (ACAPI_Attribute_GetClassificationItems (attrHead, systemItemPairs) == NoError) {
                    const API_Guid newItemSystemGuid = [&] () -> API_Guid {
                        for (const GS::Pair<API_Guid, API_Guid>& systemItemPair : systemItemPairs) {
                            if (systemItemPair.second == itemGuid) {
                                return systemItemPair.first;
                            }
                        }
                        return systemGuid;
                    } ();
                    for (const GS::Pair<API_Guid, API_Guid>& systemItemPair : systemItemPairs) {
                        if (systemItemPair.first == newItemSystemGuid && systemItemPair.second != itemGuid) {
                            err = ACAPI_Attribute_RemoveClassificationItem (attrHead, systemItemPair.second);
                            if (err != NoError) {
                                break;
                            }
                        }
                    }
                }
                if (err != NoError) {
                    executionResults (CreateFailedExecutionResult (err, DescribeAttributeClassificationError (err, "Failed to remove the previous classification item of the attribute")));
                    continue;
                }
            } else {
                if (currentItemGuid.HasValue ()) {
                    err = ACAPI_Attribute_RemoveClassificationItem (attrHead, currentItemGuid.Get ());
                    if (err != NoError) {
                        executionResults (CreateFailedExecutionResult (err, DescribeAttributeClassificationError (err, "Failed to remove the classification item of the attribute")));
                        continue;
                    }
                }
            }

            executionResults (CreateSuccessfulExecutionResult ());
        }

        return NoError;
    });

    return response;
}

GetClassificationOfAttributesInSystemCommand::GetClassificationOfAttributesInSystemCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetClassificationOfAttributesInSystemCommand::GetName () const
{
    return "GetClassificationOfAttributesInSystem";
}

GS::Optional<GS::UniString> GetClassificationOfAttributesInSystemCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "attributeIds": {
                "$ref": "#/AttributeIds"
            },
            "classificationSystemId": {
                "$ref": "#/ClassificationSystemId"
            }
        },
        "additionalProperties": false,
        "required": [
            "attributeIds",
            "classificationSystemId"
        ]
    })";
}

GS::Optional<GS::UniString> GetClassificationOfAttributesInSystemCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "attributeClassifications": {
                "$ref": "#/ClassificationIdsOrErrors",
                "description": "Order of the items is the same as in the input. classificationItemId is omitted when the attribute is unclassified in the system. Non-existing attributes or a non-existing classification system are represented by error objects."
            }
        },
        "additionalProperties": false,
        "required": [
            "attributeClassifications"
        ]
    })";
}

GS::ObjectState GetClassificationOfAttributesInSystemCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> attributeIds;
    parameters.Get ("attributeIds", attributeIds);

    const GS::ObjectState* systemId = parameters.Get ("classificationSystemId");
    if (systemId == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "classificationSystemId is missing");
    }
    const API_Guid systemGuid = GetGuidFromObjectState (*systemId);

    GS::ObjectState response;
    const auto& attributeClassifications = response.AddList<GS::ObjectState> ("attributeClassifications");

    for (const GS::ObjectState& attribute : attributeIds) {
        const GS::ObjectState* attributeId = attribute.Get ("attributeId");
        if (attributeId == nullptr) {
            attributeClassifications (CreateErrorResponse (APIERR_BADPARS, "attributeId is missing"));
            continue;
        }

        API_Attr_Head attrHead = GetAttributeHeadFromGuid (GetGuidFromObjectState (*attributeId));
        if (attrHead.typeID == API_ZombieAttrID) {
            attributeClassifications (CreateErrorResponse (APIERR_BADID, "Attribute not found"));
            continue;
        }

        API_ClassificationItem item;
        const GSErrCode err = ACAPI_Attribute_GetClassificationInSystem (attrHead, systemGuid, item);
        if (err != NoError) {
            attributeClassifications (CreateErrorResponse (err, "Failed to get classification item"));
            continue;
        }

        GS::ObjectState classificationId ("classificationSystemId", CreateGuidObjectState (systemGuid));
        if (item.guid != APINULLGuid) {
            classificationId.Add ("classificationItemId", CreateGuidObjectState (item.guid));
        }
        attributeClassifications (GS::ObjectState ("classificationId", classificationId));
    }

    return response;
}

GetClassificationsOfElementDefaultsCommand::GetClassificationsOfElementDefaultsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetClassificationsOfElementDefaultsCommand::GetName () const
{
    return "GetClassificationsOfElementDefaults";
}

GS::Optional<GS::UniString> GetClassificationsOfElementDefaultsCommand::GetInputParametersSchema () const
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
            "classificationSystemIds": {
                "$ref": "#/ClassificationSystemIds"
            }
        },
        "additionalProperties": false,
        "required": [
            "elementTypes",
            "classificationSystemIds"
        ]
    })";
}

GS::Optional<GS::UniString> GetClassificationsOfElementDefaultsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementDefaultClassifications": {
                "$ref": "#/ElementClassificationsOrErrors",
                "description": "Order of the outer list is that of the given element types, the inner list that of the given classification systems. Invalid element types or non-existing classification systems are represented by error objects."
            }
        },
        "additionalProperties": false,
        "required": [
            "elementDefaultClassifications"
        ]
    })";
}

GS::ObjectState GetClassificationsOfElementDefaultsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::UniString> elementTypes;
    parameters.Get ("elementTypes", elementTypes);

    GS::Array<GS::ObjectState> classificationSystemIds;
    parameters.Get ("classificationSystemIds", classificationSystemIds);

    GS::ObjectState response;
    const auto& elementDefaultClassifications = response.AddList<GS::ObjectState> ("elementDefaultClassifications");

    for (const GS::UniString& elementTypeStr : elementTypes) {
        const API_ElemTypeID typeID = GetElementTypeFromNonLocalizedName (elementTypeStr);
        if (typeID == API_ZombieElemID) {
            elementDefaultClassifications (CreateErrorResponse (APIERR_BADPARS,
                GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ())));
            continue;
        }

        GS::ObjectState elementClassification;
        const auto& classificationIds = elementClassification.AddList<GS::ObjectState> ("classificationIds");

        for (const GS::ObjectState& classificationSystemId : classificationSystemIds) {
            const GS::ObjectState* systemId = classificationSystemId.Get ("classificationSystemId");
            if (systemId == nullptr) {
                classificationIds (CreateErrorResponse (APIERR_BADPARS, "classificationSystemId is missing"));
                continue;
            }

            const API_Guid systemGuid = GetGuidFromObjectState (*systemId);

            API_ClassificationItem item;
            const GSErrCode err = TAPIR_Element_GetClassificationInSystemDefault (typeID, systemGuid, item);
            if (err != NoError) {
                classificationIds (CreateErrorResponse (err, "Failed to get classification item"));
                continue;
            }

            GS::ObjectState classificationId ("classificationSystemId", GS::ObjectState ("guid", APIGuidToString (systemGuid)));
            if (item.guid != APINULLGuid) {
                classificationId.Add ("classificationItemId", GS::ObjectState ("guid", APIGuidToString (item.guid)));
            }
            classificationIds (classificationId);
        }

        elementDefaultClassifications (elementClassification);
    }

    return response;
}

SetClassificationsOfElementDefaultsCommand::SetClassificationsOfElementDefaultsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetClassificationsOfElementDefaultsCommand::GetName () const
{
    return "SetClassificationsOfElementDefaults";
}

GS::Optional<GS::UniString> SetClassificationsOfElementDefaultsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementDefaultClassifications": {
                "type": "array",
                "description": "The classifications to set on the tool defaults (the settings new elements get).",
                "items": {
                    "$ref": "#/ElementDefaultClassification"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "elementDefaultClassifications"
        ]
    })";
}

GS::Optional<GS::UniString> SetClassificationsOfElementDefaultsCommand::GetRawResponseSchema () const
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

GS::ObjectState SetClassificationsOfElementDefaultsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elementDefaultClassifications;
    parameters.Get ("elementDefaultClassifications", elementDefaultClassifications);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand ("SetClassificationsOfElementDefaultsCommand", [&] () -> GSErrCode {
        for (const GS::ObjectState& elementDefaultClassification : elementDefaultClassifications) {
            GS::UniString elementTypeStr;
            if (!elementDefaultClassification.Get ("elementType", elementTypeStr)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementType is missing"));
                continue;
            }

            const API_ElemTypeID typeID = GetElementTypeFromNonLocalizedName (elementTypeStr);
            if (typeID == API_ZombieElemID) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS,
                    GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ())));
                continue;
            }

            const GS::ObjectState* classificationId = elementDefaultClassification.Get ("classificationId");
            if (classificationId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "classificationId is missing"));
                continue;
            }

            const GS::ObjectState* classificationItemId = classificationId->Get ("classificationItemId");
            if (classificationItemId != nullptr) {
                const API_Guid classificationItemGuid = GetGuidFromObjectState (*classificationItemId);

                const GSErrCode err = TAPIR_Element_AddClassificationItemDefault (typeID, classificationItemGuid);
                if (err == APIERR_BADCLASSIFICATION) {
                    executionResults (CreateFailedExecutionResult (err,
                        GS::UniString::Printf ("Archicad refused the classification item for the %T tool defaults: the item is not available for that element type.", elementTypeStr.ToPrintf ())));
                    continue;
                } else if (err != NoError) {
                    executionResults (CreateFailedExecutionResult (err, "Failed to set classification item for the element defaults"));
                    continue;
                }
            } else {
                const GS::ObjectState* classificationSystemId = classificationId->Get ("classificationSystemId");
                if (classificationSystemId == nullptr) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "classificationSystemId is missing"));
                    continue;
                }

                const API_Guid classificationSystemGuid = GetGuidFromObjectState (*classificationSystemId);

                API_ClassificationItem item;
                GSErrCode err = TAPIR_Element_GetClassificationInSystemDefault (typeID, classificationSystemGuid, item);
                if (err != NoError) {
                    executionResults (CreateFailedExecutionResult (err, "Failed to get classification item for the element defaults"));
                    continue;
                }

                if (item.guid != APINULLGuid) {
                    err = TAPIR_Element_RemoveClassificationItemDefault (typeID, item.guid);
                    if (err != NoError) {
                        executionResults (CreateFailedExecutionResult (err, "Failed to remove classification item for the element defaults"));
                        continue;
                    }
                }
            }

            executionResults (CreateSuccessfulExecutionResult ());
        }

        return NoError;
    });

    return response;
}

GetClassificationsOfToolDefaultsCommand::GetClassificationsOfToolDefaultsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetClassificationsOfToolDefaultsCommand::GetName () const
{
    return "GetClassificationsOfToolDefaults";
}

GS::Optional<GS::UniString> GetClassificationsOfToolDefaultsCommand::GetInputParametersSchema () const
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
            }
        },
        "additionalProperties": false,
        "required": [
            "elementTypes"
        ]
    })";
}

GS::Optional<GS::UniString> GetClassificationsOfToolDefaultsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "classificationsOfToolDefaults": {
                "type": "array",
                "description": "The classifications of the tool defaults of each element type, in the order of the given element types. Invalid element types are represented by error objects.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/ToolDefaultClassifications"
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
            "classificationsOfToolDefaults"
        ]
    })";
}

GS::ObjectState GetClassificationsOfToolDefaultsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::UniString> elementTypes;
    parameters.Get ("elementTypes", elementTypes);

    GS::ObjectState response;
    const auto& classificationsOfToolDefaults = response.AddList<GS::ObjectState> ("classificationsOfToolDefaults");

    for (const GS::UniString& elementTypeStr : elementTypes) {
        const API_ElemTypeID typeID = GetElementTypeFromNonLocalizedName (elementTypeStr);
        if (typeID == API_ZombieElemID) {
            classificationsOfToolDefaults (CreateErrorResponse (APIERR_BADPARS,
                GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ())));
            continue;
        }

        GS::Array<GS::Pair<API_Guid, API_Guid>> systemItemPairs;
        const GSErrCode err = TAPIR_Element_GetClassificationItemsDefault (typeID, systemItemPairs);
        if (err != NoError) {
            classificationsOfToolDefaults (CreateErrorResponse (err, "Failed to get the classifications of the tool defaults"));
            continue;
        }

        GS::ObjectState classificationsOfToolDefault;
        const auto& classificationIds = classificationsOfToolDefault.AddList<GS::ObjectState> ("classificationIds");
        for (const GS::Pair<API_Guid, API_Guid>& systemItemPair : systemItemPairs) {
            if (systemItemPair.second == APINULLGuid) {
                continue;
            }
            classificationIds (GS::ObjectState (
                "classificationSystemId", GS::ObjectState ("guid", APIGuidToString (systemItemPair.first)),
                "classificationItemId", GS::ObjectState ("guid", APIGuidToString (systemItemPair.second))));
        }

        classificationsOfToolDefaults (classificationsOfToolDefault);
    }

    return response;
}

GetAllClassificationSystemsCommand::GetAllClassificationSystemsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAllClassificationSystemsCommand::GetName () const
{
    return "GetAllClassificationSystems";
}

GS::Optional<GS::UniString> GetAllClassificationSystemsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "classificationSystems": {
                "type": "array",
                "description": "The classification systems of the project.",
                "items": {
                    "$ref": "#/ClassificationSystemSummary"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "classificationSystems"
        ]
    })";
}

static GS::UniString ClassificationSystemDateToString (const API_ClassificationSystem& system)
{
#ifdef ServerMainVers_2900
    return GS::UniString::Printf ("%04d-%02u-%02u",
        (int) system.editionDate.year (), (unsigned) system.editionDate.month (), (unsigned) system.editionDate.day ());
#else
    return GS::UniString::Printf ("%04u-%02u-%02u",
        (unsigned) system.editionDate.year, (unsigned) system.editionDate.month, (unsigned) system.editionDate.day);
#endif
}

GS::ObjectState GetAllClassificationSystemsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<API_ClassificationSystem> systems;
    const GSErrCode err = ACAPI_Classification_GetClassificationSystems (systems);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the classification systems");
    }

    GS::ObjectState response;
    const auto& classificationSystems = response.AddList<GS::ObjectState> ("classificationSystems");
    for (const API_ClassificationSystem& system : systems) {
        GS::ObjectState classificationSystem ("classificationSystemId", CreateGuidObjectState (system.guid));
        classificationSystem.Add ("name", system.name);
        classificationSystem.Add ("description", system.description);
        classificationSystem.Add ("source", system.source);
        classificationSystem.Add ("version", system.editionVersion);
        classificationSystem.Add ("date", ClassificationSystemDateToString (system));
        classificationSystems (classificationSystem);
    }

    return response;
}

CreateClassificationSystemsCommand::CreateClassificationSystemsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateClassificationSystemsCommand::GetName () const
{
    return "CreateClassificationSystems";
}

GS::Optional<GS::UniString> CreateClassificationSystemsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "classificationSystemsWithItems": {
                "$ref": "#/ClassificationSystemsWithItems"
            }
        },
        "additionalProperties": false,
        "required": [
           "classificationSystemsWithItems"
        ]
    })";
}

GS::Optional<GS::UniString> CreateClassificationSystemsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            },
            "classificationSystemIds": {
                "$ref": "#/ClassificationSystemIdsOrErrors",
                "description": "The identifiers of the new classification systems, in the order of the input. A system that could not be created is an error item. A system whose items failed is still listed, because it was created; its execution result has the error."
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults",
            "classificationSystemIds"
        ]
    })";
}

GSErrCode CreateClassificationItemsRecursively (const GS::Array<GS::ObjectState>& classificationItems, const API_Guid& classificationSystemGuid, const API_Guid& currentParentGuid)
{
    for (const GS::ObjectState& classificationItem : classificationItems) {
        API_ClassificationItem apiClassificationItem = {};
        apiClassificationItem.guid = APINULLGuid;
        classificationItem.Get ("name", apiClassificationItem.name);
        classificationItem.Get ("description", apiClassificationItem.description);
        classificationItem.Get ("id", apiClassificationItem.id);
        GSErrCode err = ACAPI_Classification_CreateClassificationItem(apiClassificationItem, classificationSystemGuid, currentParentGuid, APINULLGuid);
        if (err != NoError) {
            return err;
        }
        GS::Array<GS::ObjectState> childItems;
        if (classificationItem.Get ("children", childItems) && childItems.GetSize() > 0) {
            err = CreateClassificationItemsRecursively(childItems, classificationSystemGuid, apiClassificationItem.guid);
            if (err != NoError) {
                return err;
            }
        }
    }

    return NoError;
}

GS::ObjectState CreateClassificationSystemsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> classificationSystemsWithItems;
    parameters.Get ("classificationSystemsWithItems", classificationSystemsWithItems);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    const auto& classificationSystemIds = response.AddList<GS::ObjectState> ("classificationSystemIds");

    // One execution result and one id (or error item) per input system, in input order.
    const auto PushFailed = [&] (GSErrCode err, const char* message) {
        executionResults (CreateFailedExecutionResult (err, message));
        classificationSystemIds (CreateErrorResponse (err, message));
    };

    CallUndoableCommand ("CreateClassificationSystemsCommand", [&] () -> GSErrCode {
        for (const GS::ObjectState& classificationSystemWithItems : classificationSystemsWithItems) {
            GS::ObjectState classificationSystem;
            if (!classificationSystemWithItems.Get ("classificationSystem", classificationSystem)) {
                PushFailed (APIERR_BADPARS, "Failed to get classification system details");
                continue;
            }

            API_ClassificationSystem apiClassificationSystem = {};
            apiClassificationSystem.guid = APINULLGuid;
            classificationSystem.Get ("name", apiClassificationSystem.name);
            classificationSystem.Get ("description", apiClassificationSystem.description);
            classificationSystem.Get ("source", apiClassificationSystem.source);
            classificationSystem.Get ("version", apiClassificationSystem.editionVersion);
            GS::UniString date;
            classificationSystem.Get ("date", date);
            unsigned int year, month, day;
            date.SScanf ("%4u-%2u-%2u", &year, &month, &day);
#ifdef ServerMainVers_2900
            apiClassificationSystem.editionDate = std::chrono::year_month_day(std::chrono::year (year), std::chrono::month (month), std::chrono::day (day));
#else
            apiClassificationSystem.editionDate = GSDateRecord((unsigned short)year, (unsigned short)month, (unsigned short)day);
#endif

            GSErrCode err = ACAPI_Classification_CreateClassificationSystem (apiClassificationSystem);
            if (err != NoError) {
                PushFailed (err, "Failed to create classification system");
                continue;
            }
            classificationSystemIds (GS::ObjectState ("classificationSystemId", CreateGuidObjectState (apiClassificationSystem.guid)));

            GS::Array<GS::ObjectState> classificationItems;
            if (classificationSystemWithItems.Get ("classificationItems", classificationItems) && classificationItems.GetSize () > 0) {
                err = CreateClassificationItemsRecursively (classificationItems, apiClassificationSystem.guid, APINULLGuid);
            }
            if (err == NoError) {
                executionResults (CreateSuccessfulExecutionResult ());
            } else {
                executionResults (CreateFailedExecutionResult (err, "Failed to create items into classification system"));
            }
        }

        return NoError;
    });

    return response;
}

CreateClassificationItemsCommand::CreateClassificationItemsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateClassificationItemsCommand::GetName () const
{
    return "CreateClassificationItems";
}

GS::Optional<GS::UniString> CreateClassificationItemsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "newClassificationItems": {
                "$ref": "#/NewClassificationItems"
            }
        },
        "additionalProperties": false,
        "required": [
           "newClassificationItems"
        ]
    })";
}

GS::Optional<GS::UniString> CreateClassificationItemsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            },
            "classificationItemIds": {
                "$ref": "#/ClassificationItemIdsOrErrors",
                "description": "The identifiers of the new classification items, in the order of the input. An item that could not be created is an error item. An item whose children failed is still listed, because it was created; its execution result has the error."
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults",
            "classificationItemIds"
        ]
    })";
}

GS::ObjectState CreateClassificationItemsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> newClassificationItems;
    if (!parameters.Get ("newClassificationItems", newClassificationItems) || newClassificationItems.GetSize() == 0) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "newClassificationItems is missing or invalid");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    const auto& classificationItemIds = response.AddList<GS::ObjectState> ("classificationItemIds");

    // One execution result and one id (or error item) per input item, in input order.
    const auto PushFailed = [&] (GSErrCode err, const char* message) {
        executionResults (CreateFailedExecutionResult (err, message));
        classificationItemIds (CreateErrorResponse (err, message));
    };

    CallUndoableCommand ("CreateClassificationItemsCommand", [&] () -> GSErrCode {
        for (const GS::ObjectState& newClassificationItem : newClassificationItems) {
            GS::ObjectState classificationItemDetails;
            if (!newClassificationItem.Get ("classificationItemDetails", classificationItemDetails)) {
                PushFailed (APIERR_BADPARS, "Failed to get classification item details");
                continue;
            }

            const GS::ObjectState* classificationSystemId = newClassificationItem.Get ("classificationSystemId");
            if (classificationSystemId == nullptr) {
                PushFailed (APIERR_BADPARS, "classificationSystemId is missing");
                continue;
            }

            const GS::ObjectState* parentClassificationItemId = newClassificationItem.Get ("parentClassificationItemId");
            const GS::ObjectState* nextClassificationItemId = newClassificationItem.Get ("nextClassificationItemId");

            const API_Guid classificationSystemGuid = GetGuidFromObjectState (*classificationSystemId);
            const API_Guid currentParentGuid = parentClassificationItemId ? GetGuidFromObjectState (*parentClassificationItemId) : APINULLGuid;
            const API_Guid nextClassificationGuid = nextClassificationItemId ? GetGuidFromObjectState (*nextClassificationItemId) : APINULLGuid;

            API_ClassificationItem apiClassificationItem = {};
            apiClassificationItem.guid = APINULLGuid;
            classificationItemDetails.Get ("name", apiClassificationItem.name);
            classificationItemDetails.Get ("description", apiClassificationItem.description);
            classificationItemDetails.Get ("id", apiClassificationItem.id);
            GSErrCode err = ACAPI_Classification_CreateClassificationItem(apiClassificationItem, classificationSystemGuid, currentParentGuid, nextClassificationGuid);
            if (err != NoError) {
                PushFailed (err, "Failed to create classification item");
                continue;
            }
            classificationItemIds (GS::ObjectState ("classificationItemId", CreateGuidObjectState (apiClassificationItem.guid)));

            GS::Array<GS::ObjectState> childItems;
            if (classificationItemDetails.Get ("children", childItems) && childItems.GetSize () > 0) {
                err = CreateClassificationItemsRecursively (childItems, classificationSystemGuid, apiClassificationItem.guid);
            }
            if (err == NoError) {
                executionResults (CreateSuccessfulExecutionResult ());
            } else {
                executionResults (CreateFailedExecutionResult (err, "Failed to create child classification items"));
            }
        }

        return NoError;
    });

    return response;
}

DeleteClassificationSystemsCommand::DeleteClassificationSystemsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteClassificationSystemsCommand::GetName () const
{
    return "DeleteClassificationSystems";
}

GS::Optional<GS::UniString> DeleteClassificationSystemsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "classificationSystemIds": {
                "$ref": "#/ClassificationSystemIds"
            },
            "dryRun": {
                "$ref": "#/DryRun"
            }
        },
        "additionalProperties": false,
        "required": [
            "classificationSystemIds"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteClassificationSystemsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "dryRun": {
                "$ref": "#/DryRunFlag"
            },
            "executionResults": {
                "$ref": "#/DeletionExecutionResults",
                "description": "One result for each input classification system, in the order of the input. On a dry run a classification system that exists gets wouldDelete; Archicad can still refuse to delete one that exists."
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState DeleteClassificationSystemsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    const bool dryRun = IsDryRun (parameters);
    return ExecuteForEachIdInList (parameters, "classificationSystemIds", "classificationSystemId", "DeleteClassificationSystemsCommand", [dryRun] (const API_Guid& systemGuid) {
        if (dryRun) {
            API_ClassificationSystem system;
            system.guid = systemGuid;
            const GSErrCode getErr = ACAPI_Classification_GetClassificationSystem (system);
            if (getErr != NoError) {
                return CreateFailedExecutionResult (getErr, "failed to delete classification system");
            }
            return CreateDryRunExecutionResult ("wouldDelete");
        }
        const GSErrCode err = ACAPI_Classification_DeleteClassificationSystem (systemGuid);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "failed to delete classification system");
        }
        return CreateSuccessfulExecutionResult ();
    }, dryRun);
}

DeleteClassificationItemsCommand::DeleteClassificationItemsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteClassificationItemsCommand::GetName () const
{
    return "DeleteClassificationItems";
}

GS::Optional<GS::UniString> DeleteClassificationItemsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "classificationItemIds": {
                "$ref": "#/ClassificationItemIds"
            },
            "dryRun": {
                "$ref": "#/DryRun"
            }
        },
        "additionalProperties": false,
        "required": [
            "classificationItemIds"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteClassificationItemsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "dryRun": {
                "$ref": "#/DryRunFlag"
            },
            "executionResults": {
                "$ref": "#/DeletionExecutionResults",
                "description": "One result for each input classification item, in the order of the input. On a dry run a classification item that exists gets wouldDelete; Archicad can still refuse to delete one that exists."
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState DeleteClassificationItemsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    const bool dryRun = IsDryRun (parameters);
    return ExecuteForEachIdInList (parameters, "classificationItemIds", "classificationItemId", "DeleteClassificationItemsCommand", [dryRun] (const API_Guid& itemGuid) {
        if (dryRun) {
            API_ClassificationItem item;
            item.guid = itemGuid;
            const GSErrCode getErr = ACAPI_Classification_GetClassificationItem (item);
            if (getErr != NoError) {
                return CreateFailedExecutionResult (getErr, "failed to delete classification item");
            }
            return CreateDryRunExecutionResult ("wouldDelete");
        }
        const GSErrCode err = ACAPI_Classification_DeleteClassificationItem (itemGuid);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "failed to delete classification item");
        }
        return CreateSuccessfulExecutionResult ();
    }, dryRun);
}

UpdateClassificationSystemsCommand::UpdateClassificationSystemsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String UpdateClassificationSystemsCommand::GetName () const
{
    return "UpdateClassificationSystems";
}

GS::Optional<GS::UniString> UpdateClassificationSystemsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "classificationSystems": {
                "type": "array",
                "description": "The classification systems to update. Only the fields given change.",
                "items": {
                    "$ref": "#/ClassificationSystemUpdate"
                }
            }
        },
        "additionalProperties": false,
        "required": [ "classificationSystems" ]
    })";
}

GS::Optional<GS::UniString> UpdateClassificationSystemsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": { "executionResults": { "$ref": "#/ExecutionResults" } },
        "additionalProperties": false,
        "required": [ "executionResults" ]
    })";
}

GS::ObjectState UpdateClassificationSystemsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> systems;
    parameters.Get ("classificationSystems", systems);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    CallUndoableCommand ("UpdateClassificationSystems", [&]() -> GSErrCode {
        for (const GS::ObjectState& item : systems) {
            const GS::ObjectState* systemId = item.Get ("classificationSystemId");
            if (systemId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "classificationSystemId is missing"));
                continue;
            }
            API_ClassificationSystem system;
            system.guid = GetGuidFromObjectState (*systemId);
            if (ACAPI_Classification_GetClassificationSystem (system) != NoError) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "classification system not found"));
                continue;
            }
            item.Get ("name", system.name);
            item.Get ("description", system.description);
            item.Get ("source", system.source);
            item.Get ("version", system.editionVersion);
            GS::UniString date;
            if (item.Get ("date", date)) {
                unsigned int year = 0, month = 0, day = 0;
                if (date.SScanf ("%4u-%2u-%2u", &year, &month, &day) != 3) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "date must be YYYY-MM-DD"));
                    continue;
                }
#ifdef ServerMainVers_2900
                system.editionDate = std::chrono::year_month_day (std::chrono::year (year), std::chrono::month (month), std::chrono::day (day));
#else
                system.editionDate = GSDateRecord ((unsigned short) year, (unsigned short) month, (unsigned short) day);
#endif
            }
            const GSErrCode err = ACAPI_Classification_ChangeClassificationSystem (system);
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

UpdateClassificationItemsCommand::UpdateClassificationItemsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String UpdateClassificationItemsCommand::GetName () const
{
    return "UpdateClassificationItems";
}

GS::Optional<GS::UniString> UpdateClassificationItemsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "classificationItems": {
                "type": "array",
                "description": "The classification items to update. Only the fields given change; items keep their guid and their parent.",
                "items": {
                    "$ref": "#/ClassificationItemUpdate"
                }
            }
        },
        "additionalProperties": false,
        "required": [ "classificationItems" ]
    })";
}

GS::Optional<GS::UniString> UpdateClassificationItemsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": { "executionResults": { "$ref": "#/ExecutionResults" } },
        "additionalProperties": false,
        "required": [ "executionResults" ]
    })";
}

GS::ObjectState UpdateClassificationItemsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> items;
    parameters.Get ("classificationItems", items);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    CallUndoableCommand ("UpdateClassificationItems", [&]() -> GSErrCode {
        for (const GS::ObjectState& item : items) {
            const GS::ObjectState* itemId = item.Get ("classificationItemId");
            if (itemId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "classificationItemId is missing"));
                continue;
            }
            API_ClassificationItem classificationItem;
            classificationItem.guid = GetGuidFromObjectState (*itemId);
            if (ACAPI_Classification_GetClassificationItem (classificationItem) != NoError) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "classification item not found"));
                continue;
            }
            item.Get ("id", classificationItem.id);
            item.Get ("name", classificationItem.name);
            item.Get ("description", classificationItem.description);
            const GSErrCode err = ACAPI_Classification_ChangeClassificationItem (classificationItem);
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

static void AddClassificationItemGuids (const GS::Array<API_ClassificationItem>& items, GS::HashSet<API_Guid>& guids)
{
    for (const API_ClassificationItem& item : items) {
        guids.Add (item.guid);
        GS::Array<API_ClassificationItem> children;
        if (ACAPI_Classification_GetClassificationItemChildren (item.guid, children) == NoError) {
            AddClassificationItemGuids (children, guids);
        }
    }
}

// Every classification system and item guid, to tell what an import created and removed.
static GS::HashSet<API_Guid> AllClassificationGuids ()
{
    GS::HashSet<API_Guid> guids;
    GS::Array<API_ClassificationSystem> systems;
    ACAPI_Classification_GetClassificationSystems (systems);
    for (const API_ClassificationSystem& system : systems) {
        guids.Add (system.guid);
        GS::Array<API_ClassificationItem> roots;
        if (ACAPI_Classification_GetClassificationSystemRootItems (system.guid, roots) == NoError) {
            AddClassificationItemGuids (roots, guids);
        }
    }
    return guids;
}

GetClassificationItemParentsCommand::GetClassificationItemParentsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetClassificationItemParentsCommand::GetName () const
{
    return "GetClassificationItemParents";
}

GS::Optional<GS::UniString> GetClassificationItemParentsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "classificationItemIds": {
                "$ref": "#/ClassificationItemIds"
            }
        },
        "additionalProperties": false,
        "required": [
            "classificationItemIds"
        ]
    })";
}

GS::Optional<GS::UniString> GetClassificationItemParentsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "classificationItemParents": {
                "type": "array",
                "description": "The parent and the system of each given item, in the order of the input. A non-existing item is an error item.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/ClassificationItemParent"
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
            "classificationItemParents"
        ]
    })";
}

static bool IsRootItemOfClassificationSystem (const API_Guid& systemGuid, const API_Guid& itemGuid)
{
    GS::Array<API_ClassificationItem> roots;
    if (ACAPI_Classification_GetClassificationSystemRootItems (systemGuid, roots) != NoError) {
        return false;
    }
    for (const API_ClassificationItem& root : roots) {
        if (root.guid == itemGuid) {
            return true;
        }
    }
    return false;
}

GS::ObjectState GetClassificationItemParentsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> classificationItemIds;
    parameters.Get ("classificationItemIds", classificationItemIds);

    GS::ObjectState response;
    const auto& classificationItemParents = response.AddList<GS::ObjectState> ("classificationItemParents");

    for (const GS::ObjectState& classificationItemId : classificationItemIds) {
        const GS::ObjectState* itemId = classificationItemId.Get ("classificationItemId");
        if (itemId == nullptr) {
            classificationItemParents (CreateErrorResponse (APIERR_BADPARS, "classificationItemId is missing"));
            continue;
        }

        API_ClassificationItem item;
        item.guid = GetGuidFromObjectState (*itemId);
        if (ACAPI_Classification_GetClassificationItem (item) != NoError) {
            classificationItemParents (CreateErrorResponse (APIERR_BADID, "classification item not found"));
            continue;
        }

        API_ClassificationSystem system;
        GSErrCode err = ACAPI_Classification_GetClassificationItemSystem (item.guid, system);
        if (err != NoError) {
            classificationItemParents (CreateErrorResponse (err, "Failed to get the classification system of the item"));
            continue;
        }

        GS::ObjectState itemParent ("classificationSystemId", CreateGuidObjectState (system.guid));

        API_ClassificationItem parent;
        err = ACAPI_Classification_GetClassificationItemParent (item.guid, parent);
        if (err == NoError && parent.guid != APINULLGuid) {
            itemParent.Add ("parentClassificationItemId", CreateGuidObjectState (parent.guid));
        } else if (!IsRootItemOfClassificationSystem (system.guid, item.guid)) {
            // A top level item has no parent; whether Archicad reports that with an error or
            // an empty parent, the root items of the system tell the two cases apart.
            classificationItemParents (CreateErrorResponse (err != NoError ? err : APIERR_GENERAL, "Failed to get the parent of the classification item"));
            continue;
        }

        classificationItemParents (itemParent);
    }

    return response;
}

ImportClassificationsXmlCommand::ImportClassificationsXmlCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String ImportClassificationsXmlCommand::GetName () const
{
    return "ImportClassificationsXml";
}

GS::Optional<GS::UniString> ImportClassificationsXmlCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "xml": { "type": "string", "description": "A Classification Manager export (XML) to import." },
            "systemConflictPolicy": { "$ref": "#/ClassificationSystemConflictPolicy" },
            "itemConflictPolicy": { "$ref": "#/ClassificationItemConflictPolicy" }
        },
        "additionalProperties": false,
        "required": [ "xml", "systemConflictPolicy", "itemConflictPolicy" ]
    })";
}

GS::Optional<GS::UniString> ImportClassificationsXmlCommand::GetRawResponseSchema () const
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

GS::ObjectState ImportClassificationsXmlCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString xml, systemPolicyStr, itemPolicyStr;
    parameters.Get ("xml", xml);
    parameters.Get ("systemConflictPolicy", systemPolicyStr);
    parameters.Get ("itemConflictPolicy", itemPolicyStr);
    const API_ClassificationSystemNameConflictResolutionPolicy systemPolicy =
        systemPolicyStr == "replace" ? API_ReplaceConflictingSystems :
        systemPolicyStr == "skip"    ? API_SkipConflictingSystems :
                                       API_MergeConflictingSystems;
    const API_ClassificationItemNameConflictResolutionPolicy itemPolicy =
        itemPolicyStr == "replace" ? API_ReplaceConflictingItems : API_SkipConflicitingItems;

    GS::ObjectState response;
    const GS::HashSet<API_Guid> before = AllClassificationGuids ();
    GSErrCode err = NoError;
    ACAPI_CallUndoableCommand ("ImportClassificationsXml", [&]() -> GSErrCode {
        err = ACAPI_Classification_Import (xml, systemPolicy, itemPolicy);
        return err;
    });
    const GS::HashSet<API_Guid> after = AllClassificationGuids ();

    response.Add ("executionResult", err == NoError ? CreateSuccessfulExecutionResult ()
                                                    : CreateFailedExecutionResult (err, err == APIERR_BADPARS ? GS::UniString ("invalid classification XML") : DescribeDefinitionChangeError (err)));
    AddGuidDifference (after, before, response.AddList<GS::ObjectState> ("created"));
    AddGuidDifference (before, after, response.AddList<GS::ObjectState> ("removed"));
    return response;
}

// The items of a classification system, or the children of an item, in Archicad's order.
struct ClassificationNode {
    API_ClassificationItem          item;
    std::vector<ClassificationNode> children;
};
using ClassificationNodes = std::vector<ClassificationNode>;

struct ClassificationTree {
    API_ClassificationSystem system;
    ClassificationNodes      roots;
};

static GSErrCode ReadClassificationNodes (const GS::Array<API_ClassificationItem>& items, ClassificationNodes& nodes)
{
    for (const API_ClassificationItem& item : items) {
        ClassificationNode node { item, {} };
        GS::Array<API_ClassificationItem> children;
        GSErrCode err = ACAPI_Classification_GetClassificationItemChildren (item.guid, children);
        if (err == NoError) {
            err = ReadClassificationNodes (children, node.children);
        }
        if (err != NoError) {
            return err;
        }
        nodes.push_back (std::move (node));
    }
    return NoError;
}

static GSErrCode ReadClassificationTree (const API_Guid& systemGuid, ClassificationTree& tree)
{
    tree = {};
    tree.system.guid = systemGuid;
    GSErrCode err = ACAPI_Classification_GetClassificationSystem (tree.system);
    if (err != NoError) {
        return err;
    }
    GS::Array<API_ClassificationItem> roots;
    err = ACAPI_Classification_GetClassificationSystemRootItems (systemGuid, roots);
    return err == NoError ? ReadClassificationNodes (roots, tree.roots) : err;
}

// Finds an item in the tree: the list it is in and its place there.
static bool FindClassificationNode (ClassificationNodes& nodes, const API_Guid& itemGuid, ClassificationNodes*& siblings, size_t& index)
{
    for (size_t i = 0; i < nodes.size (); ++i) {
        if (nodes[i].item.guid == itemGuid) {
            siblings = &nodes;
            index = i;
            return true;
        }
        if (FindClassificationNode (nodes[i].children, itemGuid, siblings, index)) {
            return true;
        }
    }
    return false;
}

static bool IsSameClassificationOrder (const ClassificationNodes& one, const ClassificationNodes& other)
{
    return std::equal (one.begin (), one.end (), other.begin (), other.end (), [] (const ClassificationNode& a, const ClassificationNode& b) {
        return a.item.guid == b.item.guid && IsSameClassificationOrder (a.children, b.children);
    });
}

static void CollectClassificationItems (const ClassificationNodes& nodes, GS::Array<API_ClassificationItem>& items)
{
    for (const ClassificationNode& node : nodes) {
        items.Push (node.item);
        CollectClassificationItems (node.children, items);
    }
}

// What is different between the tree asked for and the one Archicad has; empty when they are the same.
static GS::UniString DescribeClassificationTreeDifference (const ClassificationTree& wanted, const ClassificationTree& read)
{
    const API_ClassificationSystem& a = wanted.system;
    const API_ClassificationSystem& b = read.system;
    if (a.name != b.name || a.description != b.description || a.source != b.source || a.editionVersion != b.editionVersion ||
        ClassificationSystemDateToString (a) != ClassificationSystemDateToString (b)) {
        return "the data of the classification system '" + a.name + "' would change";
    }
    GS::Array<API_ClassificationItem> wantedItems;
    GS::Array<API_ClassificationItem> readItems;
    CollectClassificationItems (wanted.roots, wantedItems);
    CollectClassificationItems (read.roots, readItems);
    GS::HashTable<API_Guid, API_ClassificationItem> readItemsByGuid;
    for (const API_ClassificationItem& item : readItems) {
        readItemsByGuid.Add (item.guid, item);
    }
    for (const API_ClassificationItem& item : wantedItems) {
        const API_ClassificationItem* readItem = readItemsByGuid.GetPtr (item.guid);
        if (readItem == nullptr) {
            return "the item '" + item.id + "' would be deleted";
        }
        if (readItem->id != item.id || readItem->name != item.name || readItem->description != item.description) {
            return "the texts of the item '" + item.id + "' would change";
        }
    }
    if (readItems.GetSize () != wantedItems.GetSize ()) {
        return "an item would be created";
    }
    if (!IsSameClassificationOrder (wanted.roots, read.roots)) {
        return "the items did not come into the asked order";
    }
    return {};
}

// The elements classified with each item of the tree.
static GSErrCode ReadElementsOfClassificationNodes (const ClassificationNodes& nodes, GS::HashTable<API_Guid, GS::HashSet<API_Guid>>& elementsOfItems)
{
    for (const ClassificationNode& node : nodes) {
        GS::Array<API_Guid> elemGuids;
        GSErrCode err = ACAPI_Element_GetElementsWithClassification (node.item.guid, elemGuids);
        if (err != NoError) {
            return err;
        }
        GS::HashSet<API_Guid> elements;
        for (const API_Guid& elemGuid : elemGuids) {
            elements.Add (elemGuid);
        }
        elementsOfItems.Add (node.item.guid, elements);
        err = ReadElementsOfClassificationNodes (node.children, elementsOfItems);
        if (err != NoError) {
            return err;
        }
    }
    return NoError;
}

static bool IsSameGuidSet (const GS::HashSet<API_Guid>& one, const GS::HashSet<API_Guid>& other)
{
    if (one.GetSize () != other.GetSize ()) {
        return false;
    }
    for (const API_Guid& guid : one) {
        if (!other.Contains (guid)) {
            return false;
        }
    }
    return true;
}

static void AppendXmlElement (std::string& xml, const char* tag, const GS::UniString& text)
{
    xml.append ("<").append (tag).append (">");
    const std::string utf8 (text.ToCStr (CC_UTF8).Get ());
    for (const char c : utf8) {
        switch (c) {
            case '&':  xml += "&amp;"; break;
            case '<':  xml += "&lt;";  break;
            case '>':  xml += "&gt;";  break;
            // As character references, so that reading the XML does not make spaces of them.
            case '\t': xml += "&#9;";  break;
            case '\n': xml += "&#10;"; break;
            case '\r': xml += "&#13;"; break;
            default:   xml += c;       break;
        }
    }
    xml.append ("</").append (tag).append (">");
}

static void AppendClassificationNodesXml (std::string& xml, const char* tag, const ClassificationNodes& nodes)
{
    xml.append ("<").append (tag).append (">");
    for (const ClassificationNode& node : nodes) {
        xml += "<Item>";
        AppendXmlElement (xml, "ID", node.item.id);
        AppendXmlElement (xml, "Name", node.item.name);
        AppendXmlElement (xml, "Description", node.item.description);
        AppendClassificationNodesXml (xml, "Children", node.children);
        xml += "</Item>";
    }
    xml.append ("</").append (tag).append (">");
}

// The whole system in the XML format of the Classification Manager.
static GS::UniString ClassificationTreeToXml (const ClassificationTree& tree)
{
    const API_ClassificationSystem& system = tree.system;
#ifdef ServerMainVers_2900
    const int year = static_cast<int> (system.editionDate.year ());
    const unsigned month = static_cast<unsigned> (system.editionDate.month ());
    const unsigned day = static_cast<unsigned> (system.editionDate.day ());
#else
    const int year = static_cast<int> (system.editionDate.year);
    const unsigned month = static_cast<unsigned> (system.editionDate.month);
    const unsigned day = static_cast<unsigned> (system.editionDate.day);
#endif
    std::string xml = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"no\" ?><BuildingInformation><Classification><System>";
    AppendXmlElement (xml, "Name", system.name);
    AppendXmlElement (xml, "EditionVersion", system.editionVersion);
    xml += "<EditionDate>";
    AppendXmlElement (xml, "Year", GS::UniString::Printf ("%d", year));
    AppendXmlElement (xml, "Month", GS::UniString::Printf ("%u", month));
    AppendXmlElement (xml, "Day", GS::UniString::Printf ("%u", day));
    xml += "</EditionDate>";
    AppendXmlElement (xml, "Description", system.description);
    AppendXmlElement (xml, "Source", system.source);
    AppendClassificationNodesXml (xml, "Items", tree.roots);
    xml += "</System></Classification></BuildingInformation>";
    return GS::UniString (xml.c_str (), CC_UTF8);
}

// Puts the item where the move asks for, in the tree read from Archicad. Returns why it cannot be
// there and leaves the tree as it is; empty when the item is at its new place.
static GS::UniString MoveClassificationNode (ClassificationNodes& roots, const API_Guid& itemGuid, const GS::ObjectState& move)
{
    const GS::ObjectState* parentId = move.Get ("parentClassificationItemId");
    const GS::ObjectState* previousId = move.Get ("previousClassificationItemId");
    const GS::ObjectState* nextId = move.Get ("nextClassificationItemId");
    bool topLevel = false;
    move.Get ("topLevel", topLevel);
    GS::UniString position;
    move.Get ("position", position);

    if ((parentId != nullptr) + topLevel + (previousId != nullptr) + (nextId != nullptr) > 1) {
        return "Give only one of parentClassificationItemId, topLevel, previousClassificationItemId and nextClassificationItemId: an item placed beside another one gets the parent of that item.";
    }
    if (!position.IsEmpty () && (previousId != nullptr || nextId != nullptr)) {
        return "position cannot be combined with previousClassificationItemId or nextClassificationItemId.";
    }

    ClassificationNodes* siblings = nullptr;
    size_t index = 0;
    if (!FindClassificationNode (roots, itemGuid, siblings, index)) {
        return "The item is not listed in its classification system.";
    }

    const GS::ObjectState* targetId = parentId != nullptr ? parentId : previousId != nullptr ? previousId : nextId;
    const API_Guid targetGuid = targetId != nullptr ? GetGuidFromObjectState (*targetId) : APINULLGuid;
    ClassificationNodes* targetSiblings = nullptr;
    size_t targetIndex = 0;
    if (targetId != nullptr) {
        if (targetGuid == itemGuid) {
            return "An item cannot be moved below or beside itself.";
        }
        if (FindClassificationNode ((*siblings)[index].children, targetGuid, targetSiblings, targetIndex)) {
            return "An item cannot be moved below itself.";
        }
        if (!FindClassificationNode (roots, targetGuid, targetSiblings, targetIndex)) {
            return GS::UniString (parentId != nullptr ? "parentClassificationItemId" : previousId != nullptr ? "previousClassificationItemId" : "nextClassificationItemId") +
                   " is not an item of the classification system of the item to move.";
        }
    }

    ClassificationNode node = std::move ((*siblings)[index]);
    siblings->erase (siblings->begin () + index);

    // Taking the item out can have moved the list the target is in, so it is looked for again.
    ClassificationNodes* newSiblings = topLevel ? &roots : siblings;
    if (targetId != nullptr) {
        FindClassificationNode (roots, targetGuid, targetSiblings, targetIndex);
        newSiblings = parentId != nullptr ? &(*targetSiblings)[targetIndex].children : targetSiblings;
    }
    size_t newIndex = position == "first" ? 0 : newSiblings->size ();
    if (previousId != nullptr) {
        newIndex = targetIndex + 1;
    } else if (nextId != nullptr) {
        newIndex = targetIndex;
    }
    newSiblings->insert (newSiblings->begin () + newIndex, std::move (node));
    return {};
}

MoveClassificationItemsCommand::MoveClassificationItemsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String MoveClassificationItemsCommand::GetName () const
{
    return "MoveClassificationItems";
}

GS::Optional<GS::UniString> MoveClassificationItemsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "classificationItemsToMove": {
                "type": "array",
                "description": "The items to move, one after the other. An item moves with the items below it, and only within its classification system.",
                "items": {
                    "type": "object",
                    "properties": {
                        "classificationItemId": { "$ref": "#/ClassificationItemId", "description": "The item to move." },
                        "parentClassificationItemId": { "$ref": "#/ClassificationItemId", "description": "Optional. The new parent of the item. Give at most one of parentClassificationItemId, topLevel, previousClassificationItemId and nextClassificationItemId; without any the item stays in its parent." },
                        "topLevel": { "type": "boolean", "description": "Optional, false by default. true moves the item to the top level of its classification system." },
                        "previousClassificationItemId": { "$ref": "#/ClassificationItemId", "description": "Optional. The item is placed right after this item, in the same parent." },
                        "nextClassificationItemId": { "$ref": "#/ClassificationItemId", "description": "Optional. The item is placed right before this item, in the same parent." },
                        "position": { "type": "string", "description": "Optional, last by default. The place among the children of the parent, or on the top level. Cannot be combined with previousClassificationItemId or nextClassificationItemId.", "enum": [ "first", "last" ] }
                    },
                    "additionalProperties": false,
                    "required": [ "classificationItemId" ]
                },
                "minItems": 1
            }
        },
        "additionalProperties": false,
        "required": [ "classificationItemsToMove" ]
    })";
}

GS::Optional<GS::UniString> MoveClassificationItemsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": { "executionResults": { "$ref": "#/ExecutionResults" } },
        "additionalProperties": false,
        "required": [ "executionResults" ]
    })";
}

// The API has no call that moves an item. Importing the XML of a system over itself, with both policies
// set to replace, puts every item where the XML has it and keeps the items it finds by their id - but it
// also deletes each item the XML does not hold. So the XML is written from the whole system, and what
// Archicad has after the import is compared with what was there before while the undo step is still open:
// any difference but the asked order returns an error, which takes the whole import back.
GS::ObjectState MoveClassificationItemsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> moves;
    parameters.Get ("classificationItemsToMove", moves);

    struct MovedSystem {
        ClassificationTree before;
        ClassificationTree wanted;
    };
    std::vector<MovedSystem> systems;
    std::vector<GS::ObjectState> results;       // empty for a move that can be made

    for (const GS::ObjectState& move : moves) {
        const GS::ObjectState* itemId = move.Get ("classificationItemId");
        if (itemId == nullptr) {
            results.push_back (CreateFailedExecutionResult (APIERR_BADPARS, "classificationItemId is missing"));
            continue;
        }
        API_ClassificationItem item;
        item.guid = GetGuidFromObjectState (*itemId);
        API_ClassificationSystem itemSystem;
        if (ACAPI_Classification_GetClassificationItem (item) != NoError ||
            ACAPI_Classification_GetClassificationItemSystem (item.guid, itemSystem) != NoError) {
            results.push_back (CreateFailedExecutionResult (APIERR_BADID, "classification item not found"));
            continue;
        }
        auto system = std::find_if (systems.begin (), systems.end (), [&] (const MovedSystem& s) { return s.before.system.guid == itemSystem.guid; });
        if (system == systems.end ()) {
            MovedSystem newSystem;
            const GSErrCode err = ReadClassificationTree (itemSystem.guid, newSystem.before);
            if (err != NoError) {
                results.push_back (CreateFailedExecutionResult (err, "Failed to read the classification system of the item."));
                continue;
            }
            newSystem.wanted = newSystem.before;
            systems.push_back (std::move (newSystem));
            system = systems.end () - 1;
        }
        const GS::UniString refusal = MoveClassificationNode (system->wanted.roots, item.guid, move);
        results.push_back (refusal.IsEmpty () ? GS::ObjectState () : CreateFailedExecutionResult (APIERR_BADPARS, refusal));
    }

    systems.erase (std::remove_if (systems.begin (), systems.end (), [] (const MovedSystem& s) {
        return IsSameClassificationOrder (s.before.roots, s.wanted.roots);
    }), systems.end ());

    GSErrCode err = NoError;
    GS::UniString errorMessage;
    if (!systems.empty ()) {
        const GS::HashSet<API_Guid> guidsBefore = AllClassificationGuids ();
        const auto fail = [&] (GSErrCode code, const GS::UniString& message) -> GSErrCode {
            errorMessage = message;
            return code;
        };
        const auto import = [&] (const MovedSystem& system) -> GSErrCode {
            const GS::UniString& name = system.before.system.name;
            GS::HashTable<API_Guid, GS::HashSet<API_Guid>> elementsBefore;
            GSErrCode importErr = ReadElementsOfClassificationNodes (system.before.roots, elementsBefore);
            if (importErr != NoError) {
                return fail (importErr, "Failed to get the elements classified in '" + name + "', so nothing was moved.");
            }
            importErr = ACAPI_Classification_Import (ClassificationTreeToXml (system.wanted), API_ReplaceConflictingSystems, API_ReplaceConflictingItems);
            if (importErr != NoError) {
                return fail (importErr, "Archicad did not import '" + name + "' in the new order, so nothing was moved: " +
                    (importErr == APIERR_BADPARS ? GS::UniString ("an item can have a text with a control character, which the XML cannot hold.") : DescribeDefinitionChangeError (importErr)));
            }

            ClassificationTree read;
            importErr = ReadClassificationTree (system.before.system.guid, read);
            if (importErr != NoError) {
                return fail (importErr, "Failed to read '" + name + "' back, so nothing was moved.");
            }
            const GS::UniString difference = DescribeClassificationTreeDifference (system.wanted, read);
            if (!difference.IsEmpty ()) {
                return fail (APIERR_GENERAL, "Nothing was moved: " + difference + ".");
            }
            GS::HashTable<API_Guid, GS::HashSet<API_Guid>> elementsAfter;
            importErr = ReadElementsOfClassificationNodes (read.roots, elementsAfter);
            if (importErr != NoError) {
                return fail (importErr, "Failed to get the elements classified in '" + name + "' after the move, so nothing was moved.");
            }
            GS::Array<API_ClassificationItem> items;
            CollectClassificationItems (system.before.roots, items);
            for (const API_ClassificationItem& item : items) {
                const GS::HashSet<API_Guid>* before = elementsBefore.GetPtr (item.guid);
                const GS::HashSet<API_Guid>* after = elementsAfter.GetPtr (item.guid);
                if (before == nullptr || after == nullptr || !IsSameGuidSet (*before, *after)) {
                    return fail (APIERR_GENERAL, "Nothing was moved: elements classified in '" + name + "' would lose their classification.");
                }
            }
            return NoError;
        };

        err = CallUndoableCommand ("Move Classification Items", [&] () -> GSErrCode {
            for (const MovedSystem& system : systems) {
                const GSErrCode importErr = import (system);
                if (importErr != NoError) {
                    return importErr;
                }
            }
            if (!IsSameGuidSet (guidsBefore, AllClassificationGuids ())) {
                return fail (APIERR_GENERAL, "Nothing was moved: classification items of another system would change.");
            }
            return NoError;
        });
        if (err != NoError && errorMessage.IsEmpty ()) {
            errorMessage = "Archicad did not complete the move, so nothing was moved.";
        }

        // Once more after the undo step: the new order, or everything as it was.
        for (const MovedSystem& system : systems) {
            ClassificationTree read;
            const GSErrCode readErr = ReadClassificationTree (system.before.system.guid, read);
            const GS::UniString difference = readErr == NoError
                ? DescribeClassificationTreeDifference (err == NoError ? system.wanted : system.before, read)
                : GS::UniString ("it cannot be read");
            if (!difference.IsEmpty ()) {
                errorMessage = "The classification system '" + system.before.system.name + "' is not as expected after the move (" + difference + "). Undo the last step in Archicad.";
                err = err != NoError ? err : readErr != NoError ? readErr : APIERR_GENERAL;
                break;
            }
        }
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    for (const GS::ObjectState& result : results) {
        if (!result.IsEmpty ()) {
            executionResults (result);
        } else {
            executionResults (err == NoError ? CreateSuccessfulExecutionResult () : CreateFailedExecutionResult (err, errorMessage));
        }
    }
    return response;
}

GetClassificationItemVisibilityCommand::GetClassificationItemVisibilityCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetClassificationItemVisibilityCommand::GetName () const
{
    return "GetClassificationItemVisibility";
}

GS::Optional<GS::UniString> GetClassificationItemVisibilityCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "targets": {
                "type": "array",
                "description": "The elements, element tool defaults and attributes to check the classification items for.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        { "$ref": "#/ElementIdArrayItem" },
                        { "$ref": "#/ClassificationVisibilityToolDefault" },
                        { "$ref": "#/AttributeIdArrayItem" }
                    ]
                },
                "minItems": 1
            },
            "classificationItemIds": {
                "$ref": "#/ClassificationItemIds"
            }
        },
        "additionalProperties": false,
        "required": [
            "targets",
            "classificationItemIds"
        ]
    })";
}

GS::Optional<GS::UniString> GetClassificationItemVisibilityCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "classificationItemVisibilities": {
                "type": "array",
                "description": "One entry per target, in the order of the input. A non-existing element or attribute, or an invalid element type, is represented by an error object.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/ClassificationItemVisibilities"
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
            "classificationItemVisibilities"
        ]
    })";
}

GS::ObjectState GetClassificationItemVisibilityCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> targets;
    parameters.Get ("targets", targets);

    GS::Array<GS::ObjectState> classificationItemIds;
    parameters.Get ("classificationItemIds", classificationItemIds);

    // The visibility functions return false for invalid parameters too,
    // so the classification items and the targets are checked first.
    GS::Array<API_Guid> itemGuids;
    GS::Array<bool> itemExists;
    for (const GS::ObjectState& classificationItemId : classificationItemIds) {
        const GS::ObjectState* itemId = classificationItemId.Get ("classificationItemId");
        API_ClassificationItem classificationItem;
        classificationItem.guid = itemId != nullptr ? GetGuidFromObjectState (*itemId) : APINULLGuid;
        itemGuids.Push (classificationItem.guid);
        itemExists.Push (itemId != nullptr && ACAPI_Classification_GetClassificationItem (classificationItem) == NoError);
    }

    GS::ObjectState response;
    const auto& classificationItemVisibilities = response.AddList<GS::ObjectState> ("classificationItemVisibilities");

    for (const GS::ObjectState& target : targets) {
        enum class TargetKind { Element, ElementDefault, Attribute };
        TargetKind targetKind = TargetKind::Element;
        API_Elem_Head elemHead = {};
        API_Attr_Head attrHead = {};
        GS::UniString elementTypeStr;

        if (const GS::ObjectState* elementId = target.Get ("elementId")) {
            elemHead.guid = GetGuidFromObjectState (*elementId);
            if (ACAPI_Element_GetHeader (&elemHead) != NoError) {
                classificationItemVisibilities (CreateErrorResponse (APIERR_BADID, "element not found"));
                continue;
            }
            targetKind = TargetKind::Element;
        } else if (target.Get ("elementType", elementTypeStr)) {
            const API_ElemTypeID elemTypeID = GetElementTypeFromNonLocalizedName (elementTypeStr);
            if (elemTypeID == API_ZombieElemID) {
                classificationItemVisibilities (CreateErrorResponse (APIERR_BADPARS,
                    GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ())));
                continue;
            }
#ifdef ServerMainVers_2600
            elemHead.type = elemTypeID;
#else
            elemHead.typeID = elemTypeID;
#endif
            targetKind = TargetKind::ElementDefault;
        } else if (const GS::ObjectState* attributeId = target.Get ("attributeId")) {
            attrHead = GetAttributeHeadFromGuid (GetGuidFromObjectState (*attributeId));
            if (attrHead.typeID == API_ZombieAttrID) {
                classificationItemVisibilities (CreateErrorResponse (APIERR_BADID, "attribute not found"));
                continue;
            }
            targetKind = TargetKind::Attribute;
        } else {
            classificationItemVisibilities (CreateErrorResponse (APIERR_BADPARS, "elementId, elementType or attributeId is missing"));
            continue;
        }

        GS::ObjectState targetVisibility;
        const auto& visibilities = targetVisibility.AddList<GS::ObjectState> ("visibilities");
        for (UIndex i = 0; i < itemGuids.GetSize (); ++i) {
            if (!itemExists[i]) {
                visibilities (CreateErrorResponse (APIERR_BADID, "classification item not found"));
                continue;
            }

            bool isVisible = false;
            switch (targetKind) {
                case TargetKind::Element:
                    isVisible = ACAPI_Element_IsClassificationItemVisible (elemHead.guid, itemGuids[i]);
                    break;
                case TargetKind::ElementDefault:
                    isVisible = TAPIR_Element_IsClassificationItemVisibleDefault (elemHead, itemGuids[i]);
                    break;
                case TargetKind::Attribute:
                    isVisible = ACAPI_Attribute_IsClassificationItemVisible (attrHead, itemGuids[i]);
                    break;
            }

            visibilities (GS::ObjectState (
                "classificationItemId", GS::ObjectState ("guid", APIGuidToString (itemGuids[i])),
                "isVisible", isVisible));
        }

        classificationItemVisibilities (targetVisibility);
    }

    return response;
}
