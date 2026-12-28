#include "ProjectCommands.hpp"
#include "ElementCreationCommands.hpp"
#include "MigrationHelper.hpp"
#include "Location.hpp"
#include "FileSystem.hpp"
#include "File.hpp"
#include "DGModule.hpp"
#include "NativeImage.hpp"
#include "MemoryOChannel32.hpp"
#include "Base64Converter.hpp"
#include "HashSet.hpp"

#ifdef ServerMainVers_2800
#include "ACAPI/IFCObjectAccessor.hpp"
#include "ACAPI/IFCObjectID.hpp"
#endif

#include <algorithm>
#include <cmath>
#include <map>
#include <unordered_map>
#include <unordered_set>
#include <optional>
#include <initializer_list>
#include <utility>

GetProjectInfoCommand::GetProjectInfoCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String GetProjectInfoCommand::GetName () const
{
    return "GetProjectInfo";
}

GS::Optional<GS::UniString> GetProjectInfoCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "isUntitled": {
                "type": "boolean",
                "description": "True, if the project is not saved yet."
            },
            "isTeamwork": {
                "type": "boolean",
                "description": "True, if the project is a Teamwork (BIMcloud) project."
            },
            "projectLocation": {
                "type": "string",
                "description": "The location of the project in the filesystem or a BIMcloud project reference. A BIMcloud project reference is returned without the user name and login token.",
                "minLength": 1
            },
            "projectPath": {
                "type": "string",
                "description": "The path of the project. A filesystem path or a BIMcloud server relative path.",
                "minLength": 1
            },
            "projectName": {
                "type": "string",
                "description": "The name of the project.",
                "minLength": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "isUntitled",
            "isTeamwork"
        ]
    })";
}

// A Teamwork location reads as teamwork://<user>:<token>@<server>/<project>. The user name and
// the BIMcloud login token must not leave the add-on, so the user info is removed: everything up to
// the last '@' before the first '/' after an '@'. So a user name with '@' (an e-mail address) and a
// token with an unencoded '/' are removed as a whole; a location without '@' is returned as it is.
static GS::UniString RemoveUserInfoFromUrl (const GS::UniString& url)
{
    const UIndex schemeEnd = url.FindFirst (GS::UniString ("://"));
    if (schemeEnd == MaxUIndex) {
        return url;
    }

    const UIndex authorityStart = schemeEnd + 3;
    const UIndex firstAt = url.FindFirst (GS::UniChar ('@'), authorityStart);
    if (firstAt == MaxUIndex) {
        return url;
    }

    UIndex pathStart = url.FindFirst (GS::UniChar ('/'), firstAt);
    if (pathStart == MaxUIndex) {
        pathStart = url.GetLength ();
    }

    // Holds firstAt, so it has an '@'.
    const GS::UniString userInfoAndHost (url.GetSubstring (authorityStart, pathStart - authorityStart));
    const UIndex hostStart = authorityStart + userInfoAndHost.FindLast (GS::UniChar ('@')) + 1;
    return GS::UniString (url.GetSubstring (0, authorityStart)) + GS::UniString (url.GetSubstring (hostStart, url.GetLength () - hostStart));
}

GS::ObjectState GetProjectInfoCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    API_ProjectInfo projectInfo = {};
    GSErrCode err = ACAPI_ProjectOperation_Project (&projectInfo);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrieve project information. Check the opened project!");
    }

    GS::ObjectState response;
    response.Add ("isUntitled", projectInfo.untitled);
    response.Add ("isTeamwork", projectInfo.teamwork);
    if (!projectInfo.untitled) {
        // A Teamwork project has its location in location_team (as in GetSpecialFolders).
        const IO::Location* projectLocation = projectInfo.teamwork ? projectInfo.location_team : projectInfo.location;
        if (projectLocation != nullptr) {
            const GS::UniString locationText = projectLocation->ToDisplayText ();
            response.Add ("projectLocation", projectInfo.teamwork ? RemoveUserInfoFromUrl (locationText) : locationText);
        }
        if (projectInfo.projectPath) {
            response.Add ("projectPath", *projectInfo.projectPath);
        }
        if (projectInfo.projectName) {
            response.Add ("projectName", *projectInfo.projectName);
        }
    }

    return response;
}

GetProjectInfoFieldsCommand::GetProjectInfoFieldsCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String GetProjectInfoFieldsCommand::GetName () const
{
    return "GetProjectInfoFields";
}

GS::Optional<GS::UniString> GetProjectInfoFieldsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "fields": {
                "$ref": "#/ProjectInfoFields"
            }
        },
        "additionalProperties": false,
        "required": [
            "fields"
        ]
    })";
}

// The autotexts of the project info fields among all autotexts: the built-in ones by their
// fixed keys, the custom ones by the 'autotext-' prefix of the key.
static bool IsProjectInfoAutoTextId (const GS::UniString& autoTextId)
{
    static const GS::Array<GS::UniString> validPrefixes = {
        "PROJECT", "KEYWORD", "NOTES", "SITE", "BUILDING", "CONTACT", "CAD_TECHNICIAN", "CLIENT"
    };

    for (const GS::UniString& validPrefix : validPrefixes) {
        if (autoTextId.BeginsWith (validPrefix) || autoTextId.BeginsWith ("autotext-" + validPrefix)) {
            return true;
        }
    }
    return false;
}

GS::ObjectState GetProjectInfoFieldsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ArrayFB<GS::UniString, 3>> autoTexts;
    API_AutotextType type = APIAutoText_All;

    GSErrCode err = ACAPI_AutoText_GetAutoTexts (&autoTexts, type);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrieve project information fields.");
    }

    GS::ObjectState response;
    const auto& listAdder = response.AddList<GS::ObjectState> ("fields");

    for (const auto& autoText : autoTexts) {
        const GS::UniString& autoTextName = autoText[0];
        const GS::UniString& autoTextId = autoText[1];
        const GS::UniString& autoTextValue = autoText[2];

        // Custom fields always carry an "autotext-" prefixed id, but the part after the
        // prefix is not always a known section name: fields added on the UI get ids like
        // "autotext-CLIENT-1", while CreateProjectInfoFields mints "autotext-<GUID>" ids.
        // The section prefixes are only needed to pick the built-in fields out of the
        // full autotext list (which also contains e.g. LONGDATE or FILENAME).
        if (!autoTextId.BeginsWith ("autotext-") && !IsProjectInfoAutoTextId (autoTextId)) {
            continue;
        }

        GS::ObjectState projectInfoData;
        projectInfoData.Add ("projectInfoId", autoTextId);
        projectInfoData.Add ("projectInfoName", autoTextName);
        projectInfoData.Add ("projectInfoValue", autoTextValue);
        listAdder (projectInfoData);
    }

    return response;
}

SetProjectInfoFieldCommand::SetProjectInfoFieldCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String SetProjectInfoFieldCommand::GetName () const
{
    return "SetProjectInfoField";
}

GS::Optional<GS::UniString> SetProjectInfoFieldCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "projectInfoId": {
                "type": "string",
                "description": "The id of the project info field.",
                "minLength": 1
            },
            "projectInfoValue": {
                "type": "string",
                "description": "The new value of the project info field. An empty string clears the field."
            }
        },
        "additionalProperties": false,
        "required": [
            "projectInfoId",
            "projectInfoValue"
        ]
    })";
}

GS::ObjectState SetProjectInfoFieldCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString projectInfoId;
    GS::UniString projectInfoValue;
    if (!parameters.Get ("projectInfoId", projectInfoId) || !parameters.Get ("projectInfoValue", projectInfoValue)) {
        return CreateErrorResponse (Error, "Invalid input parameters.");
    }

    // Clearing a field is a nullptr value, not an empty string - the DevKit is explicit:
    // "You can set the autotext value empty by passing nullptr in the autotextValue
    // parameter." Passing an empty UniString instead does not clear it.
    const bool clearTheField = projectInfoValue.IsEmpty ();

    // ACAPI_AutoText_SetAnAutoText reports success for an id that is not in the project,
    // so look the id up in the autotext list first.
    GS::Array<GS::ArrayFB<GS::UniString, 3>> autoTexts;
    GSErrCode err = ACAPI_AutoText_GetAutoTexts (&autoTexts, APIAutoText_All);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrieve project information fields.");
    }
    bool fieldFound = false;
    for (const auto& autoText : autoTexts) {
        if (autoText[1] == projectInfoId) {
            fieldFound = true;
            break;
        }
    }
    if (!fieldFound) {
        return CreateErrorResponse (APIERR_BADPARS, "The project information field does not exist.");
    }

    err = ACAPI_AutoText_SetAnAutoText (&projectInfoId,
                                                  clearTheField ? nullptr : &projectInfoValue);
    if (err != NoError) {
        return CreateErrorResponse (err, clearTheField
            ? "Failed to clear project information field."
            : "Failed to set project information field.");
    }

    return {};
}

GetAutoTextKeysCommand::GetAutoTextKeysCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAutoTextKeysCommand::GetName () const
{
    return "GetAutoTextKeys";
}

GS::Optional<GS::UniString> GetAutoTextKeysCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementId": {
                "$ref": "#/ElementId",
                "description": "Optional. The element to retrieve context dependent autotext keys for (its own properties, plus the ones common to all element types, e.g. 'Element ID', 'Area'). When omitted, only the property based autotext keys common to all element types are returned. The other autotexts (Project Info, layout, drawing, date, ...) are returned either way."
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> GetAutoTextKeysCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "autoTextKeys": {
                "type": "array",
                "items": {
                    "type": "object",
                    "properties": {
                        "name": {
                            "type": "string",
                            "description": "The autotext's name, as shown in the Insert Autotext dialog of Archicad."
                        },
                        "key": {
                            "type": "string",
                            "description": "The autotext's key. To embed it in the content of a Text or Label element, surround it with '<' and '>', e.g. '<PROJECTNAME>' or '<PROPERTY-69A58F6F-DD3B-478D-B5EF-09A16BD0C548>'."
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "name",
                        "key"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "autoTextKeys"
        ]
    })";
}

GS::ObjectState GetAutoTextKeysCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    // guid can legitimately be APINULLGuid here (no elementId given) - per the DevKit doc this
    // still returns the autotext keys common to all element types (e.g. "Element ID", "Area"),
    // just not the ones specific to a single element's own type (e.g. "Thickness of the wall").
    const GS::ObjectState* elementIdOS = parameters.Get ("elementId");
    API_Guid guid = (elementIdOS != nullptr) ? GetGuidFromObjectState (*elementIdOS) : APINULLGuid;
    if (elementIdOS != nullptr && guid == APINULLGuid) {
        // A given but unparseable guid must not fall back to the generic list.
        return CreateErrorResponse (APIERR_BADPARS, "Invalid elementId.");
    }

    // Before AC27 the call is the APIAny_GetPropertyAutoTextKeyTableID goodie, wrapped in
    // MigrationHelper.hpp like the other ACAPI_AutoText_* functions.
    GS::HashTable<GS::UniString, GS::UniString> keyTable;
    GSErrCode err = ACAPI_AutoText_GetPropertyAutoTextKeyTable (&guid, &keyTable);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrieve the autotext keys.");
    }

    // The property table only has the property based keys. The other autotexts (Project Info,
    // layout, drawing, date, ...) come from the same list GetProjectInfoFields filters; its
    // second item is the key that is embedded as '<KEY>' (e.g. 'PROJECTNAME').
    GS::Array<GS::ArrayFB<GS::UniString, 3>> autoTexts;
    err = ACAPI_AutoText_GetAutoTexts (&autoTexts, APIAutoText_All);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrieve the autotexts.");
    }

    GS::ObjectState response;
    const auto& listAdder = response.AddList<GS::ObjectState> ("autoTextKeys");
    GS::HashSet<GS::UniString> addedKeys;

    for (const auto& autoText : autoTexts) {
        const GS::UniString& autoTextKey = autoText[1];
        if (autoTextKey.IsEmpty () || addedKeys.Contains (autoTextKey)) {
            continue;
        }
        addedKeys.Add (autoTextKey);

        GS::ObjectState keyData;
        keyData.Add ("name", autoText[0]);
        keyData.Add ("key", autoTextKey);
        listAdder (keyData);
    }

    // GS::HashTable's pair iterator hands out references from AC28 and pointers before
    // (GSRoot/HashTable.hpp: ConstCurrentPair::key is `const Key&` vs `const Key*`).
    for (const auto& keyPair : keyTable) {
#ifdef ServerMainVers_2800
        const GS::UniString& name = keyPair.key;
        const GS::UniString& key = keyPair.value;
#else
        const GS::UniString& name = *keyPair.key;
        const GS::UniString& key = *keyPair.value;
#endif
        if (addedKeys.Contains (key)) {
            continue;
        }
        addedKeys.Add (key);

        GS::ObjectState keyData;
        keyData.Add ("name", name);
        keyData.Add ("key", key);
        listAdder (keyData);
    }

    return response;
}

GetAutoTextNameCommand::GetAutoTextNameCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAutoTextNameCommand::GetName () const
{
    return "GetAutoTextName";
}

GS::Optional<GS::UniString> GetAutoTextNameCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "keys": {
                "type": "array",
                "description": "Autotext keys as returned by GetAutoTextKeys or GetProjectInfoFields (without the surrounding '<' and '>'), e.g. 'PROPERTY-69A58F6F-DD3B-478D-B5EF-09A16BD0C548' or 'PROJECTNAME'.",
                "items": {
                    "$ref": "#/AutoTextKeyValue"
                },
                "minItems": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "keys"
        ]
    })";
}

GS::Optional<GS::UniString> GetAutoTextNameCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "autoTextNames": {
                "$ref": "#/AutoTextNamesOrErrors"
            }
        },
        "additionalProperties": false,
        "required": [
            "autoTextNames"
        ]
    })";
}

// Resolves a single key against an already-fetched generic autotext list (avoids
// re-enumerating the project info fields once per key when called from a batch).
static GS::ObjectState ResolveAutoTextName (const GS::UniString& key, GSErrCode genericAutoTextsErr, const GS::Array<GS::ArrayFB<GS::UniString, 3>>& genericAutoTexts)
{
    if (key.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "Empty autotext key.");
    }

    static const GS::UniString propertyPrefix ("PROPERTY-");
    if (key.BeginsWith (propertyPrefix)) {
        // Property-based (context dependent) autotext key: everything after the prefix is the
        // guid of a real property definition. A single direct lookup by guid - no need to
        // enumerate every property definition in the project just to resolve one name.
        const GS::UniString guidPart (key.ToCStr () + propertyPrefix.GetLength ());

        API_PropertyDefinition definition = {};
        definition.guid = APIGuidFromString (guidPart.ToCStr ());
        GSErrCode err = ACAPI_Property_GetPropertyDefinition (definition);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to find a property definition for this autotext key.");
        }
        return GS::ObjectState ("name", definition.name);
    }

    // Generic (project-level) autotext key: the SDK has no single-key metadata lookup for
    // these (ACAPI_AutoText_InterpretAutoText resolves the *value*, not the name), so the
    // small, fixed list of project info fields is matched against the list fetched once
    // upfront by the caller, instead of being re-fetched for every key in the batch. A failed
    // fetch is reported as such, not as an unknown key.
    if (genericAutoTextsErr != NoError) {
        return CreateErrorResponse (genericAutoTextsErr, "Failed to retrieve the autotexts.");
    }
    for (const auto& autoText : genericAutoTexts) {
        if (autoText[1] == key) {
            return GS::ObjectState ("name", autoText[0]);
        }
    }

    return CreateErrorResponse (APIERR_BADID, "No autotext found for this key.");
}

GS::ObjectState GetAutoTextNameCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::UniString> keys;
    if (!parameters.Get ("keys", keys) || keys.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "Missing 'keys' parameter.");
    }

    GS::Array<GS::ArrayFB<GS::UniString, 3>> genericAutoTexts;
    const GSErrCode genericAutoTextsErr = ACAPI_AutoText_GetAutoTexts (&genericAutoTexts, APIAutoText_All);

    GS::ObjectState response;
    const auto& listAdder = response.AddList<GS::ObjectState> ("autoTextNames");
    for (const GS::UniString& key : keys) {
        listAdder (ResolveAutoTextName (key, genericAutoTextsErr, genericAutoTexts));
    }

    return response;
}

GetAllAutoTextKeysCommand::GetAllAutoTextKeysCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String GetAllAutoTextKeysCommand::GetName () const
{
    return "GetAllAutoTextKeys";
}

GS::Optional<GS::UniString> GetAllAutoTextKeysCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "autoTexts": {
                "type": "array",
                "items": {
                    "type": "object",
                    "properties": {
                        "key": {
                            "type": "string",
                            "description": "The autotext's key. To embed it in the content of a Text or Label element, surround it with '<' and '>'."
                        },
                        "value": {
                            "type": "string",
                            "description": "The autotext's current value, as Archicad resolves it without a context."
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "key",
                        "value"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "autoTexts"
        ]
    })";
}

GS::ObjectState GetAllAutoTextKeysCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    // Per the DevKit documentation both arrays are allocated by Archicad as BM pointers, one
    // char* per autotext, and the caller disposes every string and then the arrays themselves.
    char** keys = nullptr;
    char** values = nullptr;
    GSErrCode err = ACAPI_AutoText_GetAutoTextKeys (&keys, &values);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrieve the autotext keys.");
    }

    GS::ObjectState response;
    const auto& listAdder = response.AddList<GS::ObjectState> ("autoTexts");

    const GSSize nKeys = (keys != nullptr) ? BMGetPtrSize (reinterpret_cast<GSPtr> (keys)) / sizeof (char*) : 0;
    const GSSize nValues = (values != nullptr) ? BMGetPtrSize (reinterpret_cast<GSPtr> (values)) / sizeof (char*) : 0;
    for (GSSize i = 0; i < nKeys; ++i) {
        if (keys[i] != nullptr) {
            GS::ObjectState autoTextData;
            autoTextData.Add ("key", GS::UniString (keys[i], CC_UTF8));
            autoTextData.Add ("value", (i < nValues && values[i] != nullptr) ? GS::UniString (values[i], CC_UTF8) : GS::UniString ());
            listAdder (autoTextData);
        }
        BMKillPtr (&keys[i]);
    }
    for (GSSize i = 0; i < nValues; ++i) {
        BMKillPtr (&values[i]);
    }
    BMKillPtr (reinterpret_cast<GSPtr*> (&keys));
    BMKillPtr (reinterpret_cast<GSPtr*> (&values));

    return response;
}

InterpretAutoTextsCommand::InterpretAutoTextsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String InterpretAutoTextsCommand::GetName () const
{
    return "InterpretAutoTexts";
}

GS::Optional<GS::UniString> InterpretAutoTextsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "autoTexts": {
                "type": "array",
                "description": "The autotexts to resolve, either as they are written in the content of a Text or Label element, e.g. '<LAYOUTID>' or '<PROPERTY-69A58F6F-DD3B-478D-B5EF-09A16BD0C548>', or as bare keys without the surrounding '<' and '>', e.g. 'LAYOUTID'.",
                "items": {
                    "$ref": "#/AutoTextExpression"
                },
                "minItems": 1
            },
            "elementId": {
                "$ref": "#/ElementId",
                "description": "Optional. The element in whose context the autotexts are resolved, e.g. a Text on a layout for layout autotexts. When omitted, they are resolved without an element context."
            }
        },
        "additionalProperties": false,
        "required": [
            "autoTexts"
        ]
    })";
}

GS::Optional<GS::UniString> InterpretAutoTextsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "values": {
                "type": "array",
                "description": "One result per input autotext, in the same order.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/InterpretedAutoText"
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
            "values"
        ]
    })";
}

GS::ObjectState InterpretAutoTextsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::UniString> autoTexts;
    if (!parameters.Get ("autoTexts", autoTexts) || autoTexts.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "Missing 'autoTexts' parameter.");
    }

    const GS::ObjectState* elementIdOS = parameters.Get ("elementId");
    const API_Guid guid = (elementIdOS != nullptr) ? GetGuidFromObjectState (*elementIdOS) : APINULLGuid;
    if (elementIdOS != nullptr && guid == APINULLGuid) {
        // A given but unparseable guid must not fall back to the context free resolution.
        return CreateErrorResponse (APIERR_BADPARS, "Invalid elementId.");
    }

    GS::ObjectState response;
    const auto& listAdder = response.AddList<GS::ObjectState> ("values");
    for (const GS::UniString& autoText : autoTexts) {
        // Archicad takes the key without the surrounding '<' and '>' (ACAPI_AutoText_InterpretAutoText),
        // so the form written in a Text is unwrapped; a bare key is passed on as it is.
        GS::UniString key = autoText;
        if (key.GetLength () >= 2 && key.BeginsWith (GS::UniChar ('<')) && key.EndsWith (GS::UniChar ('>'))) {
            key = GS::UniString (key.GetSubstring (1, key.GetLength () - 2));
        }
        GS::UniString value;
        const GSErrCode err = ACAPI_AutoText_InterpretAutoText (&key, &guid, &value);
        if (err != NoError) {
            listAdder (CreateErrorResponse (err, "Failed to interpret the autotext."));
        } else {
            listAdder (GS::ObjectState ("value", value));
        }
    }

    return response;
}

// Some autotext functions may report NoError even when they have no effect: the report
// in #667 suggests that ACAPI_AutoText_CreateAnAutoText can return NoError without
// creating anything, and that ACAPI_AutoText_DeleteAnAutoText returns NoError for an id
// that matches nothing (neither is verified against the DevKit). The create/delete
// commands therefore verify their effect against the actual autotext list instead of
// trusting the returned error code alone.
#ifndef ServerMainVers_3000
static GSErrCode GetAutoTextIds (GS::HashSet<GS::UniString>& autoTextIds)
{
    GS::Array<GS::ArrayFB<GS::UniString, 3>> autoTexts;
    GSErrCode err = ACAPI_AutoText_GetAutoTexts (&autoTexts, APIAutoText_All);
    if (err != NoError) {
        return err;
    }
    autoTextIds.Clear ();
    for (const auto& autoText : autoTexts) {
        autoTextIds.Add (autoText[1]);
    }
    return NoError;
}
#endif

#ifdef ServerMainVers_3000

// Plain wording for the errors the ACAPI_ProjectInfo_* calls return (ACAPinc.h, "ProjectInfo
// Group and Field Management", Archicad 30), so a caller sees why a change was refused without
// an error table. APIERR_REFUSEDPAR means something else for every call, so its wording is the
// caller's.
static GS::ObjectState CreateProjectInfoErrorResponse (GSErrCode err, const GS::UniString& failedAction, const GS::UniString& refusedParReason = GS::UniString ())
{
    GS::UniString reason;
    switch (err) {
        case APIERR_BADID:           reason = "no Project Info group or field has the given id"; break;
        case APIERR_NAMEALREADYUSED: reason = "the name is already used"; break;
        case APIERR_NOACCESSRIGHT:   reason = "no access right: in Teamwork this needs the permission to modify Project Info"; break;
        case APIERR_REFUSEDPAR:      reason = refusedParReason; break;
        default:                     break;
    }
    return CreateErrorResponse (err, reason.IsEmpty () ? failedAction + "." : failedAction + ": " + reason + ".");
}

// The autotexts that can be fields of the Project Info groups: the built-in ones by their fixed
// keys and every custom one, whose key starts with 'autotext-' whatever follows (the fields the
// dialog adds get 'autotext-<section>-<n>', the ones created by the API 'autotext-<guid>').
static bool IsProjectInfoOrCustomAutoTextId (const GS::UniString& autoTextId)
{
    return IsProjectInfoAutoTextId (autoTextId) || autoTextId.BeginsWith ("autotext-");
}

// The autotext key of a project info field with the given name, the key GetProjectInfoFields
// returns and SetProjectInfoField takes. The Project Info API identifies a field by a guid and
// the autotext API by a key, and nothing in the DevKit maps one to the other, so the two are
// matched by the name the field shows on the UI - only when exactly one project info autotext
// has it, as a wrong key would change another field.
static GS::Optional<GS::UniString> FindProjectInfoAutoTextKey (const GS::Array<GS::ArrayFB<GS::UniString, 3>>& autoTexts, const GS::UniString& fieldName)
{
    GS::Optional<GS::UniString> foundKey;
    for (const auto& autoText : autoTexts) {
        if (autoText[0] != fieldName || !IsProjectInfoOrCustomAutoTextId (autoText[1])) {
            continue;
        }
        if (foundKey.HasValue ()) {
            return GS::NoValue;
        }
        foundKey = autoText[1];
    }
    return foundKey;
}

// The name a project info field shows on the UI, by its autotext key: the way back from the key
// to the field of the Project Info API (see FindProjectInfoAutoTextKey). Only project info keys
// are taken: another kind of autotext may show the same name as a custom field.
static GS::Optional<GS::UniString> FindProjectInfoAutoTextName (const GS::Array<GS::ArrayFB<GS::UniString, 3>>& autoTexts, const GS::UniString& autoTextKey)
{
    if (!IsProjectInfoOrCustomAutoTextId (autoTextKey)) {
        return GS::NoValue;
    }
    for (const auto& autoText : autoTexts) {
        if (autoText[1] == autoTextKey) {
            return autoText[0];
        }
    }
    return GS::NoValue;
}

// The field of the Project Info API with the given UI name, searched in every group - only when
// exactly one field has the name, for the same reason as in FindProjectInfoAutoTextKey. No value
// means no field or more than one has it; a failed API call is returned as such.
static GSErrCode FindProjectInfoFieldByName (const GS::UniString& fieldName, GS::Optional<API_Guid>& foundFieldGuid)
{
    foundFieldGuid = GS::NoValue;

    std::vector<API_Guid> groupGuids;
    GSErrCode err = ACAPI_ProjectInfo_GetGroups (groupGuids);
    if (err != NoError) {
        return err;
    }

    for (const API_Guid& groupGuid : groupGuids) {
        std::vector<API_Guid> fieldGuids;
        err = ACAPI_ProjectInfo_GetFields (groupGuid, fieldGuids);
        if (err != NoError) {
            return err;
        }

        for (const API_Guid& fieldGuid : fieldGuids) {
            GS::UniString name;
            GS::UniString value;
            err = ACAPI_ProjectInfo_GetField (fieldGuid, name, value);
            if (err != NoError) {
                return err;
            }
            if (name != fieldName) {
                continue;
            }
            if (foundFieldGuid.HasValue ()) {
                foundFieldGuid = GS::NoValue;
                return NoError;
            }
            foundFieldGuid = fieldGuid;
        }
    }

    return NoError;
}

// The group a new field goes to when the caller names none: the first group of the Project Info
// dialog (the one with the built-in project fields).
static GSErrCode GetFirstProjectInfoGroup (API_Guid& groupGuid)
{
    std::vector<API_Guid> groupGuids;
    const GSErrCode err = ACAPI_ProjectInfo_GetGroups (groupGuids);
    if (err != NoError) {
        return err;
    }
    if (groupGuids.empty ()) {
        return APIERR_GENERAL;
    }
    groupGuid = groupGuids.front ();
    return NoError;
}

static GS::ObjectState DeleteProjectInfoField (const API_Guid& fieldGuid)
{
    const GSErrCode err = ACAPI_ProjectInfo_DeleteField (fieldGuid);
    if (err != NoError) {
        return CreateFailedExecutionResult (CreateProjectInfoErrorResponse (err, "Failed to delete the project info field",
            "the field is a fixed (built-in) field and cannot be deleted"));
    }
    return CreateSuccessfulExecutionResult ();
}

// The shared body of the commands that change a list of Project Info groups or fields one by one,
// in one undo step named after the command: reads the list, checks the id of each item and passes
// the item with its guid to applyItem, which returns the execution result of the item.
template <typename ApplyItemFunc>
static GS::ObjectState ApplyToProjectInfoItems (const GS::ObjectState& parameters, const char* commandName, const char* listName, const char* idName, const ApplyItemFunc& applyItem)
{
    GS::Array<GS::ObjectState> items;
    if (!parameters.Get (listName, items) || items.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString (listName) + " is missing or empty.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand (commandName, [&]() -> GSErrCode {
        for (const GS::ObjectState& item : items) {
            const API_Guid guid = GetGuidFromArrayItem (idName, item);
            if (guid == APINULLGuid) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString ("Missing or invalid '") + idName + "' parameter."));
                continue;
            }

            executionResults (applyItem (item, guid));
        }
        return NoError;
    });

    return response;
}

#endif

GetNoteAutotextsCommand::GetNoteAutotextsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetNoteAutotextsCommand::GetName () const
{
    return "GetNoteAutotexts";
}

GS::Optional<GS::UniString> GetNoteAutotextsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "noteOwnerType": {
                "$ref": "#/ElementType",
                "description": "The type of the element that owns the note, e.g. 'Dimension', 'RadialDimension', 'LevelDimension' or 'AngleDimension'."
            },
            "dimensionAppearance": {
                "$ref": "#/DimensionAppearance",
                "description": "Optional dimension type, as in the Dimension Settings, whose note autotexts are listed when noteOwnerType is 'Dimension'. Defaults to Linear. Not allowed with other owner types."
            }
        },
        "additionalProperties": false,
        "required": [
            "noteOwnerType"
        ]
    })";
}

GS::Optional<GS::UniString> GetNoteAutotextsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "noteAutotexts": {
                "type": "array",
                "description": "The autotexts available in the notes of the given owner type, in ascending order of autotextId.",
                "items": {
                    "$ref": "#/NoteAutotextDetails"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "noteAutotexts"
        ]
    })";
}

GS::ObjectState GetNoteAutotextsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2600
    GS::UniString noteOwnerTypeStr;
    parameters.Get ("noteOwnerType", noteOwnerTypeStr);
    const API_ElemTypeID noteOwnerTypeID = GetElementTypeFromNonLocalizedName (noteOwnerTypeStr);
    if (noteOwnerTypeID == API_ZombieElemID) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid noteOwnerType.");
    }

    // The API needs dimAppear for API_DimensionID (it returns APIERR_BADID without it, #1867)
    // and does not use it for the other owner types, so it is only passed for dimensions.
    GS::Optional<API_AppearID> dimAppear;
    GS::UniString dimensionAppearance;
    const bool hasDimensionAppearance = parameters.Get ("dimensionAppearance", dimensionAppearance);
    if (noteOwnerTypeID == API_DimensionID) {
        API_AppearID appearID = APIApp_Normal;
        if (!hasDimensionAppearance || dimensionAppearance == "Linear") {
            appearID = APIApp_Normal;
        } else if (dimensionAppearance == "Cumulative") {
            appearID = APIApp_Cumu;
        } else if (dimensionAppearance == "Baseline") {
            appearID = APIApp_CumuSv;
        } else if (dimensionAppearance == "Elevation") {
            appearID = APIApp_Elev;
        } else {
            return CreateErrorResponse (APIERR_BADPARS, "Unknown 'dimensionAppearance' value: " + dimensionAppearance);
        }
        dimAppear = appearID;
    } else if (hasDimensionAppearance) {
        return CreateErrorResponse (APIERR_BADPARS, "dimensionAppearance is only allowed when noteOwnerType is 'Dimension'.");
    }

    std::unordered_map<API_NoteAutotextID, std::unordered_set<API_ElemType>> elemTypesForAutotextIDs;
    const GSErrCode err = ACAPI_AutoText_GetNoteAutotexts (API_ElemType (noteOwnerTypeID), elemTypesForAutotextIDs, dimAppear);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrieve the note autotexts.");
    }

    // The map is unordered, so the autotexts are sorted by id, and element types that differ
    // only in variation are listed once, so the output is stable.
    std::map<Int32, GS::Array<GS::UniString>> elemTypeNamesForAutotextIDs;
    for (const auto& autotextIdAndElemTypes : elemTypesForAutotextIDs) {
        GS::Array<GS::UniString>& elemTypeNames = elemTypeNamesForAutotextIDs[static_cast<Int32> (autotextIdAndElemTypes.first)];
        for (const API_ElemType& elemType : autotextIdAndElemTypes.second) {
            const GS::UniString elemTypeName = GetElementTypeNonLocalizedName (elemType.typeID);
            if (!elemTypeNames.Contains (elemTypeName)) {
                elemTypeNames.Push (elemTypeName);
            }
        }
    }

    GS::ObjectState response;
    const auto& listAdder = response.AddList<GS::ObjectState> ("noteAutotexts");
    for (const auto& autotextIdAndElemTypeNames : elemTypeNamesForAutotextIDs) {
        GS::ObjectState noteAutotext;
        noteAutotext.Add ("autotextId", autotextIdAndElemTypeNames.first);
        const auto& elemTypesAdder = noteAutotext.AddList<GS::UniString> ("elementTypes");
        for (const GS::UniString& elemTypeName : autotextIdAndElemTypeNames.second) {
            elemTypesAdder (elemTypeName);
        }
        listAdder (noteAutotext);
    }

    return response;
#else
    (void) parameters;
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "GetNoteAutotexts needs Archicad 26 or later.");
#endif
}

GetNoteAutoTextKeywordsCommand::GetNoteAutoTextKeywordsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetNoteAutoTextKeywordsCommand::GetName () const
{
    return "GetNoteAutoTextKeywords";
}

GS::Optional<GS::UniString> GetNoteAutoTextKeywordsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "autoTextIds": {
                "type": "array",
                "description": "Numeric values of the API_NoteAutotextID enumeration of the Archicad API (the autotexts of dimension, label and other element notes).",
                "items": {
                    "type": "integer",
                    "minimum": 0
                },
                "minItems": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "autoTextIds"
        ]
    })";
}

GS::Optional<GS::UniString> GetNoteAutoTextKeywordsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "keywords": {
                "type": "array",
                "description": "One result per input id, in the same order.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/NoteAutoTextKeyword"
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
            "keywords"
        ]
    })";
}

GS::ObjectState GetNoteAutoTextKeywordsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2600
    GS::Array<Int32> autoTextIds;
    if (!parameters.Get ("autoTextIds", autoTextIds) || autoTextIds.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "Missing 'autoTextIds' parameter.");
    }

    GS::ObjectState response;
    const auto& listAdder = response.AddList<GS::ObjectState> ("keywords");
    for (Int32 autoTextId : autoTextIds) {
        if (autoTextId < 0) {
            listAdder (CreateErrorResponse (APIERR_BADPARS, "Invalid autotext id."));
            continue;
        }

        // The id is passed through as it is; an id the enumeration does not have is
        // expected to be refused by Archicad with an error code.
        GS::UniString keyword;
        GSErrCode err = ACAPI_AutoText_GetNoteKeywordForAutotextID (static_cast<API_NoteAutotextID> (autoTextId), keyword);
        if (err != NoError) {
            listAdder (CreateErrorResponse (err, "Failed to get the keyword of this note autotext id."));
        } else {
            listAdder (GS::ObjectState ("keyword", keyword));
        }
    }

    return response;
#else
    (void) parameters;
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "GetNoteAutoTextKeywords requires Archicad 26 or later.");
#endif
}

CreateProjectInfoFieldsCommand::CreateProjectInfoFieldsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateProjectInfoFieldsCommand::GetName () const
{
    return "CreateProjectInfoFields";
}

GS::Optional<GS::UniString> CreateProjectInfoFieldsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "projectInfoFields": {
                "type": "array",
                "description": "Array of custom project info fields to create.",
                "items": {
                    "$ref": "#/ProjectInfoFieldData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "projectInfoFields"
        ]
    })";
}

GS::Optional<GS::UniString> CreateProjectInfoFieldsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "fields": {
                "$ref": "#/CreatedProjectInfoFieldsOrErrors"
            }
        },
        "additionalProperties": false,
        "required": [
            "fields"
        ]
    })";
}

GS::ObjectState CreateProjectInfoFieldsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> projectInfoFields;
    if (!parameters.Get ("projectInfoFields", projectInfoFields) || projectInfoFields.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "projectInfoFields is missing or empty.");
    }

    GS::ObjectState response;
    const auto& fieldsAdder = response.AddList<GS::ObjectState> ("fields");

    ACAPI_CallUndoableCommand ("CreateProjectInfoFields", [&]() -> GSErrCode {
#ifndef ServerMainVers_3000
        GS::HashSet<GS::UniString> knownIds;
        const GSErrCode knownIdsErr = GetAutoTextIds (knownIds);
#endif
        for (const GS::ObjectState& projectInfoField : projectInfoFields) {
            GS::UniString projectInfoName;
            if (!projectInfoField.Get ("projectInfoName", projectInfoName) || projectInfoName.IsEmpty ()) {
                fieldsAdder (CreateErrorResponse (APIERR_BADPARS, "projectInfoName is missing or empty."));
                continue;
            }

            GS::UniString projectInfoValue;
            projectInfoField.Get ("projectInfoValue", projectInfoValue);

#ifdef ServerMainVers_3000
            // On the Project Info API of Archicad 30 (ACAPinc.h, "ProjectInfo Group and Field
            // Management"), which replaces the autotext goodies the older versions use below.
            // A given but unparseable group id is an error, not a silent fallback to the first group.
            API_Guid groupGuid = APINULLGuid;
            if (projectInfoField.Contains ("projectInfoGroupId")) {
                groupGuid = GetGuidFromArrayItem ("projectInfoGroupId", projectInfoField);
                if (groupGuid == APINULLGuid) {
                    fieldsAdder (CreateErrorResponse (APIERR_BADPARS, "Invalid 'projectInfoGroupId' parameter."));
                    continue;
                }
            } else {
                const GSErrCode groupErr = GetFirstProjectInfoGroup (groupGuid);
                if (groupErr != NoError) {
                    fieldsAdder (CreateErrorResponse (groupErr, "Failed to find the Project Info group to create the field in."));
                    continue;
                }
            }

            API_Guid fieldGuid = APINULLGuid;
            GSErrCode err = ACAPI_ProjectInfo_CreateField (groupGuid, projectInfoName, fieldGuid);
            if (err != NoError) {
                fieldsAdder (CreateProjectInfoErrorResponse (err, "Failed to create the project information field"));
                continue;
            }

            // A new field starts empty, so an empty value needs no call.
            if (!projectInfoValue.IsEmpty ()) {
                err = ACAPI_ProjectInfo_SetFieldValue (fieldGuid, projectInfoValue);
                if (err != NoError) {
                    // The item is reported as an error, so the field it created is removed again
                    // rather than left behind empty with no id for the caller to find it by.
                    ACAPI_ProjectInfo_DeleteField (fieldGuid);
                    fieldsAdder (CreateProjectInfoErrorResponse (err, "Failed to set the initial value of the project information field"));
                    continue;
                }
            }

            GS::ObjectState createdField;
            createdField.Add ("projectInfoFieldId", CreateGuidObjectState (fieldGuid));

            // The autotext key of the new field, for SetProjectInfoField, when it can be told
            // (see FindProjectInfoAutoTextKey). The list is fetched after the creation so that it
            // contains the new field.
            GS::Array<GS::ArrayFB<GS::UniString, 3>> autoTexts;
            if (ACAPI_AutoText_GetAutoTexts (&autoTexts, APIAutoText_All) == NoError) {
                const GS::Optional<GS::UniString> autoTextKey = FindProjectInfoAutoTextKey (autoTexts, projectInfoName);
                if (autoTextKey.HasValue ()) {
                    createdField.Add ("projectInfoId", autoTextKey.Get ());
                }
            }

            createdField.Add ("projectInfoName", projectInfoName);
            createdField.Add ("projectInfoValue", projectInfoValue);
            fieldsAdder (createdField);
#else
            // The autotext API knows no groups; a requested group is refused rather than ignored.
            if (projectInfoField.Contains ("projectInfoGroupId")) {
                fieldsAdder (CreateErrorResponse (APIERR_NOTSUPPORTED, "projectInfoGroupId requires Archicad 30 or newer."));
                continue;
            }

            if (knownIdsErr != NoError) {
                fieldsAdder (CreateErrorResponse (knownIdsErr, "Failed to retrieve the autotexts."));
                continue;
            }

            GS::Guid guid;
            guid.Generate ();
            API_Guid dbKey = GSGuid2APIGuid (guid);

            GSErrCode err = ACAPI_AutoText_CreateAnAutoText (&dbKey, projectInfoName.ToCStr ());
            if (err != NoError) {
                fieldsAdder (CreateErrorResponse (err, "Failed to create project information field."));
                continue;
            }

            // ACAPI_AutoText_CreateAnAutoText may report NoError without creating anything
            // (#667), and the id of the created field is not guaranteed to be "autotext-"
            // followed by the guid passed in, so the re-fetched autotext list is the only
            // reliable source for both the success of the call and the new field's id.
            GS::Array<GS::ArrayFB<GS::UniString, 3>> autoTextsAfterCreate;
            err = ACAPI_AutoText_GetAutoTexts (&autoTextsAfterCreate, APIAutoText_All);
            if (err != NoError) {
                fieldsAdder (CreateErrorResponse (err, "Failed to retrieve the autotexts."));
                continue;
            }

            // The new field is the one id that was not in the list before the call. The
            // stored name is only used as a tie breaker, since Archicad is not guaranteed
            // to keep it byte for byte (whitespace, case, length limits).
            GS::UniString projectInfoId;
            GS::UniString firstNewId;
            for (const auto& autoText : autoTextsAfterCreate) {
                if (knownIds.Contains (autoText[1])) {
                    continue;
                }
                if (firstNewId.IsEmpty ()) {
                    firstNewId = autoText[1];
                }
                if (autoText[0] == projectInfoName) {
                    projectInfoId = autoText[1];
                    break;
                }
            }
            if (projectInfoId.IsEmpty ()) {
                projectInfoId = firstNewId;
            }
            if (projectInfoId.IsEmpty ()) {
                fieldsAdder (CreateErrorResponse (APIERR_GENERAL, "ACAPI_AutoText_CreateAnAutoText reported success, but the new field did not appear in the autotext list."));
                continue;
            }
            knownIds.Add (projectInfoId);

            // A freshly created field starts out empty, and setting an empty value would
            // need a nullptr instead of an empty string (see SetProjectInfoField), so the
            // call is simply skipped in that case.
            if (!projectInfoValue.IsEmpty ()) {
                err = ACAPI_AutoText_SetAnAutoText (&projectInfoId, &projectInfoValue);
                if (err != NoError) {
                    fieldsAdder (CreateErrorResponse (err, "Failed to set the initial value of the project information field."));
                    continue;
                }
            }

            GS::ObjectState createdField;
            createdField.Add ("projectInfoId", projectInfoId);
            createdField.Add ("projectInfoName", projectInfoName);
            createdField.Add ("projectInfoValue", projectInfoValue);
            fieldsAdder (createdField);
#endif
        }

        return NoError;
    });

    return response;
}

DeleteProjectInfoFieldsCommand::DeleteProjectInfoFieldsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteProjectInfoFieldsCommand::GetName () const
{
    return "DeleteProjectInfoFields";
}

GS::Optional<GS::UniString> DeleteProjectInfoFieldsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "projectInfoIds": {
                "type": "array",
                "description": "List of project info field ids (autotext keys, as GetProjectInfoFields returns them) to delete. Only custom fields can be deleted. On Archicad 30 a key is matched to the field by its name, so it fails when more than one field has the name; delete such a field by its projectInfoFieldId instead.",
                "items": {
                    "type": "string"
                }
            },
            "projectInfoFieldIds": {
                "type": "array",
                "description": "List of fields of the Project Info groups to delete, by the ids GetProjectInfoGroups returns. Available from Archicad 30. Their results follow the results of projectInfoIds.",
                "items": {
                    "$ref": "#/ProjectInfoFieldIdArrayItem"
                }
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> DeleteProjectInfoFieldsCommand::GetRawResponseSchema () const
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

GS::ObjectState DeleteProjectInfoFieldsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::UniString> projectInfoIds;
    parameters.Get ("projectInfoIds", projectInfoIds);
    GS::Array<GS::ObjectState> projectInfoFieldIds;
    parameters.Get ("projectInfoFieldIds", projectInfoFieldIds);
    if (projectInfoIds.IsEmpty () && projectInfoFieldIds.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "projectInfoIds and projectInfoFieldIds are both missing or empty.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand ("DeleteProjectInfoFields", [&]() -> GSErrCode {
#ifdef ServerMainVers_3000
        // The autotext keys are matched to the fields of the Project Info API by name (see
        // FindProjectInfoAutoTextKey); the list is fetched once, before the first deletion.
        GS::Array<GS::ArrayFB<GS::UniString, 3>> autoTexts;
        const GSErrCode autoTextsErr = ACAPI_AutoText_GetAutoTexts (&autoTexts, APIAutoText_All);
#else
        GS::HashSet<GS::UniString> existingIds;
        const GSErrCode existingIdsErr = GetAutoTextIds (existingIds);
#endif
        for (const GS::UniString& projectInfoId : projectInfoIds) {
#ifdef ServerMainVers_3000
            if (autoTextsErr != NoError) {
                executionResults (CreateFailedExecutionResult (autoTextsErr, "Failed to retrieve the project info fields."));
                continue;
            }

            // Only the key of a project info or custom autotext may lead to a field: another
            // autotext (a date or story one, say) could share a custom field's name.
            if (!IsProjectInfoOrCustomAutoTextId (projectInfoId)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "The id is not the id of a project info field."));
                continue;
            }

            const GS::Optional<GS::UniString> fieldName = FindProjectInfoAutoTextName (autoTexts, projectInfoId);
            if (!fieldName.HasValue ()) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "No project info field has the given id."));
                continue;
            }

            GS::Optional<API_Guid> fieldGuid;
            const GSErrCode err = FindProjectInfoFieldByName (fieldName.Get (), fieldGuid);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to retrieve the fields of the Project Info groups."));
                continue;
            }
            if (!fieldGuid.HasValue ()) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID,
                    "The project info field cannot be matched by its name to exactly one field of the Project Info groups; delete it by its projectInfoFieldId."));
                continue;
            }

            executionResults (DeleteProjectInfoField (fieldGuid.Get ()));
#else
            if (!projectInfoId.BeginsWith ("autotext-")) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS,
                    "Only custom project info fields (ids starting with 'autotext-') can be deleted."));
                continue;
            }

            if (existingIdsErr != NoError) {
                executionResults (CreateFailedExecutionResult (existingIdsErr, "Failed to retrieve the autotexts."));
                continue;
            }

            // ACAPI_AutoText_DeleteAnAutoText returns NoError for an id that matches
            // nothing (#667), so a missing field must be caught before the call.
            if (!existingIds.Contains (projectInfoId)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "No project info field found with this id."));
                continue;
            }

            GSErrCode err = ACAPI_AutoText_DeleteAnAutoText (projectInfoId.ToCStr ());
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to delete project info field."));
                continue;
            }

            GS::HashSet<GS::UniString> idsAfterDelete;
            if (GetAutoTextIds (idsAfterDelete) == NoError) {
                if (idsAfterDelete.Contains (projectInfoId)) {
                    executionResults (CreateFailedExecutionResult (APIERR_GENERAL, "ACAPI_AutoText_DeleteAnAutoText reported success, but the field is still present in the autotext list."));
                    continue;
                }
                existingIds = idsAfterDelete;
            }
            executionResults (CreateSuccessfulExecutionResult ());
#endif
        }

        for (const GS::ObjectState& projectInfoFieldId : projectInfoFieldIds) {
#ifdef ServerMainVers_3000
            const API_Guid fieldGuid = GetGuidFromArrayItem ("projectInfoFieldId", projectInfoFieldId);
            if (fieldGuid == APINULLGuid) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Missing or invalid 'projectInfoFieldId' parameter."));
                continue;
            }

            executionResults (DeleteProjectInfoField (fieldGuid));
#else
            (void) projectInfoFieldId; // suppress unused variable warning
            executionResults (CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "projectInfoFieldIds requires Archicad 30 or newer."));
#endif
        }

        return NoError;
    });

    return response;
}

RenameProjectInfoFieldsCommand::RenameProjectInfoFieldsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String RenameProjectInfoFieldsCommand::GetName () const
{
    return "RenameProjectInfoFields";
}

GS::Optional<GS::UniString> RenameProjectInfoFieldsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "projectInfoFields": {
                "type": "array",
                "description": "The fields of the Project Info groups to rename, each with its new name. Fixed (built-in) fields cannot be renamed.",
                "items": {
                    "$ref": "#/ProjectInfoFieldRename"
                },
                "minItems": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "projectInfoFields"
        ]
    })";
}

GS::Optional<GS::UniString> RenameProjectInfoFieldsCommand::GetRawResponseSchema () const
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

GS::ObjectState RenameProjectInfoFieldsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    return ApplyToProjectInfoItems (parameters, "RenameProjectInfoFields", "projectInfoFields", "projectInfoFieldId",
        [] (const GS::ObjectState& projectInfoField, const API_Guid& fieldGuid) -> GS::ObjectState {
            GS::UniString name;
            if (!projectInfoField.Get ("name", name) || name.IsEmpty ()) {
                return CreateFailedExecutionResult (APIERR_BADPARS, "name is missing or empty.");
            }

            const GSErrCode err = ACAPI_ProjectInfo_RenameField (fieldGuid, name);
            if (err != NoError) {
                return CreateFailedExecutionResult (CreateProjectInfoErrorResponse (err, "Failed to rename the project info field",
                    "the field is a fixed (built-in) field and cannot be renamed"));
            }

            return CreateSuccessfulExecutionResult ();
        });
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 30 or newer.");
#endif
}

MoveProjectInfoFieldsCommand::MoveProjectInfoFieldsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String MoveProjectInfoFieldsCommand::GetName () const
{
    return "MoveProjectInfoFields";
}

GS::Optional<GS::UniString> MoveProjectInfoFieldsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "projectInfoFields": {
                "type": "array",
                "description": "The fields of the Project Info groups to move, in the order the moves are made. A subfield of a calculated field cannot be moved on its own, it moves with its parent field.",
                "items": {
                    "$ref": "#/ProjectInfoFieldMove"
                },
                "minItems": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "projectInfoFields"
        ]
    })";
}

GS::Optional<GS::UniString> MoveProjectInfoFieldsCommand::GetRawResponseSchema () const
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

GS::ObjectState MoveProjectInfoFieldsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    GS::Array<GS::ObjectState> projectInfoFields;
    if (!parameters.Get ("projectInfoFields", projectInfoFields) || projectInfoFields.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "projectInfoFields is missing or empty.");
    }

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand ("MoveProjectInfoFields", [&]() -> GSErrCode {
        for (const GS::ObjectState& projectInfoField : projectInfoFields) {
            const API_Guid fieldGuid = GetGuidFromArrayItem ("projectInfoFieldId", projectInfoField);
            if (fieldGuid == APINULLGuid) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Missing or invalid 'projectInfoFieldId' parameter."));
                continue;
            }

            const API_Guid toGroupGuid = GetGuidFromArrayItem ("projectInfoGroupId", projectInfoField);
            if (toGroupGuid == APINULLGuid) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Missing or invalid 'projectInfoGroupId' parameter."));
                continue;
            }

            // No 'beforeProjectInfoFieldId' is "to the end of the group", which the API takes as
            // std::nullopt; a given but invalid one is an error, not a silent move to the end.
            std::optional<API_Guid> beforeFieldGuid;
            if (projectInfoField.Contains ("beforeProjectInfoFieldId")) {
                const API_Guid beforeGuid = GetGuidFromArrayItem ("beforeProjectInfoFieldId", projectInfoField);
                if (beforeGuid == APINULLGuid) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "Invalid 'beforeProjectInfoFieldId' parameter."));
                    continue;
                }
                beforeFieldGuid = beforeGuid;
            }

            const GSErrCode err = ACAPI_ProjectInfo_MoveField (fieldGuid, toGroupGuid, beforeFieldGuid);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (CreateProjectInfoErrorResponse (err, "Failed to move the project info field",
                    "the field is a subfield, which moves with its parent field")));
                continue;
            }

            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 30 or newer.");
#endif
}

GetProjectInfoGroupsCommand::GetProjectInfoGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetProjectInfoGroupsCommand::GetName () const
{
    return "GetProjectInfoGroups";
}

GS::Optional<GS::UniString> GetProjectInfoGroupsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "projectInfoGroups": {
                "$ref": "#/ProjectInfoGroups"
            }
        },
        "additionalProperties": false,
        "required": [
            "projectInfoGroups"
        ]
    })";
}

GS::ObjectState GetProjectInfoGroupsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    std::vector<API_Guid> groupGuids;
    GSErrCode err = ACAPI_ProjectInfo_GetGroups (groupGuids);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrieve the Project Info groups.");
    }

    // For the autotext keys of the fields (see FindProjectInfoAutoTextKey); without the list no
    // field gets one, the groups are still returned.
    GS::Array<GS::ArrayFB<GS::UniString, 3>> autoTexts;
    if (ACAPI_AutoText_GetAutoTexts (&autoTexts, APIAutoText_All) != NoError) {
        autoTexts.Clear ();
    }

    GS::ObjectState response;
    const auto& projectInfoGroups = response.AddList<GS::ObjectState> ("projectInfoGroups");

    for (const API_Guid& groupGuid : groupGuids) {
        GS::UniString groupName;
        err = ACAPI_ProjectInfo_GetGroupName (groupGuid, groupName);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to retrieve the name of a Project Info group.");
        }

        std::vector<API_Guid> fieldGuids;
        err = ACAPI_ProjectInfo_GetFields (groupGuid, fieldGuids);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to retrieve the fields of a Project Info group.");
        }

        GS::ObjectState projectInfoGroup;
        projectInfoGroup.Add ("projectInfoGroupId", CreateGuidObjectState (groupGuid));
        projectInfoGroup.Add ("name", groupName);
        const auto& fields = projectInfoGroup.AddList<GS::ObjectState> ("fields");

        for (const API_Guid& fieldGuid : fieldGuids) {
            GS::UniString fieldName;
            GS::UniString fieldValue;
            err = ACAPI_ProjectInfo_GetField (fieldGuid, fieldName, fieldValue);
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to retrieve a field of a Project Info group.");
            }

            GS::ObjectState field;
            field.Add ("projectInfoFieldId", CreateGuidObjectState (fieldGuid));
            field.Add ("name", fieldName);
            field.Add ("value", fieldValue);
            const GS::Optional<GS::UniString> autoTextKey = FindProjectInfoAutoTextKey (autoTexts, fieldName);
            if (autoTextKey.HasValue ()) {
                field.Add ("projectInfoId", autoTextKey.Get ());
            }
            fields (field);
        }

        projectInfoGroups (projectInfoGroup);
    }

    return response;
#else
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 30 or newer.");
#endif
}

CreateProjectInfoGroupsCommand::CreateProjectInfoGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateProjectInfoGroupsCommand::GetName () const
{
    return "CreateProjectInfoGroups";
}

GS::Optional<GS::UniString> CreateProjectInfoGroupsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "projectInfoGroups": {
                "type": "array",
                "description": "The Project Info groups to create, in order. Each is added to the end of the group list.",
                "items": { "$ref": "#/ProjectInfoGroupCreationData" },
                "minItems": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "projectInfoGroups"
        ]
    })";
}

GS::Optional<GS::UniString> CreateProjectInfoGroupsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "projectInfoGroupIdsOrErrors": {
                "$ref": "#/ProjectInfoGroupIdsOrErrors"
            }
        },
        "additionalProperties": false,
        "required": [
            "projectInfoGroupIdsOrErrors"
        ]
    })";
}

GS::ObjectState CreateProjectInfoGroupsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    GS::Array<GS::ObjectState> projectInfoGroups;
    if (!parameters.Get ("projectInfoGroups", projectInfoGroups) || projectInfoGroups.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "projectInfoGroups is missing or empty.");
    }

    GS::ObjectState response;
    const auto& projectInfoGroupIdsOrErrors = response.AddList<GS::ObjectState> ("projectInfoGroupIdsOrErrors");

    ACAPI_CallUndoableCommand ("CreateProjectInfoGroups", [&]() -> GSErrCode {
        for (const GS::ObjectState& projectInfoGroup : projectInfoGroups) {
            GS::UniString name;
            if (!projectInfoGroup.Get ("name", name) || name.IsEmpty ()) {
                projectInfoGroupIdsOrErrors (CreateErrorResponse (APIERR_BADPARS, "name is missing or empty."));
                continue;
            }

            API_Guid groupGuid = APINULLGuid;
            const GSErrCode err = ACAPI_ProjectInfo_CreateGroup (name, groupGuid);
            if (err != NoError) {
                projectInfoGroupIdsOrErrors (CreateProjectInfoErrorResponse (err, "Failed to create the Project Info group"));
                continue;
            }

            // Archicad 30 puts a new group first, so the groups of one call came out in reverse order
            // before the template's; the command puts it at the end of the list, as documented.
            const GSErrCode moveErr = ACAPI_ProjectInfo_MoveGroup (groupGuid, std::nullopt);
            if (moveErr != NoError) {
                projectInfoGroupIdsOrErrors (CreateProjectInfoErrorResponse (moveErr, "The Project Info group was created first in the list, but could not be moved to the end"));
                continue;
            }

            projectInfoGroupIdsOrErrors (CreateIdObjectState ("projectInfoGroupId", groupGuid));
        }
        return NoError;
    });

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 30 or newer.");
#endif
}

RenameProjectInfoGroupsCommand::RenameProjectInfoGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String RenameProjectInfoGroupsCommand::GetName () const
{
    return "RenameProjectInfoGroups";
}

GS::Optional<GS::UniString> RenameProjectInfoGroupsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "projectInfoGroups": {
                "type": "array",
                "description": "The Project Info groups to rename, each with its new name.",
                "items": {
                    "$ref": "#/ProjectInfoGroupRename"
                },
                "minItems": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "projectInfoGroups"
        ]
    })";
}

GS::Optional<GS::UniString> RenameProjectInfoGroupsCommand::GetRawResponseSchema () const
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

GS::ObjectState RenameProjectInfoGroupsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    return ApplyToProjectInfoItems (parameters, "RenameProjectInfoGroups", "projectInfoGroups", "projectInfoGroupId",
        [] (const GS::ObjectState& projectInfoGroup, const API_Guid& groupGuid) -> GS::ObjectState {
            GS::UniString name;
            if (!projectInfoGroup.Get ("name", name) || name.IsEmpty ()) {
                return CreateFailedExecutionResult (APIERR_BADPARS, "name is missing or empty.");
            }

            const GSErrCode err = ACAPI_ProjectInfo_RenameGroup (groupGuid, name);
            if (err != NoError) {
                return CreateFailedExecutionResult (CreateProjectInfoErrorResponse (err, "Failed to rename the Project Info group"));
            }

            return CreateSuccessfulExecutionResult ();
        });
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 30 or newer.");
#endif
}

DeleteProjectInfoGroupsCommand::DeleteProjectInfoGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteProjectInfoGroupsCommand::GetName () const
{
    return "DeleteProjectInfoGroups";
}

GS::Optional<GS::UniString> DeleteProjectInfoGroupsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "projectInfoGroups": {
                "type": "array",
                "description": "The Project Info groups to delete. A group that contains fixed (built-in) fields cannot be deleted.",
                "items": {
                    "$ref": "#/ProjectInfoGroupIdArrayItem"
                },
                "minItems": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "projectInfoGroups"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteProjectInfoGroupsCommand::GetRawResponseSchema () const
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

GS::ObjectState DeleteProjectInfoGroupsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    return ApplyToProjectInfoItems (parameters, "DeleteProjectInfoGroups", "projectInfoGroups", "projectInfoGroupId",
        [] (const GS::ObjectState& /*projectInfoGroup*/, const API_Guid& groupGuid) -> GS::ObjectState {
            const GSErrCode err = ACAPI_ProjectInfo_DeleteGroup (groupGuid);
            if (err != NoError) {
                return CreateFailedExecutionResult (CreateProjectInfoErrorResponse (err, "Failed to delete the Project Info group",
                    "the group contains fixed (built-in) fields and cannot be deleted"));
            }

            return CreateSuccessfulExecutionResult ();
        });
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 30 or newer.");
#endif
}

MoveProjectInfoGroupsCommand::MoveProjectInfoGroupsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String MoveProjectInfoGroupsCommand::GetName () const
{
    return "MoveProjectInfoGroups";
}

GS::Optional<GS::UniString> MoveProjectInfoGroupsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "projectInfoGroups": {
                "type": "array",
                "description": "The Project Info groups to move, in the order the moves are made.",
                "items": {
                    "$ref": "#/ProjectInfoGroupMove"
                },
                "minItems": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "projectInfoGroups"
        ]
    })";
}

GS::Optional<GS::UniString> MoveProjectInfoGroupsCommand::GetRawResponseSchema () const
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

GS::ObjectState MoveProjectInfoGroupsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    return ApplyToProjectInfoItems (parameters, "MoveProjectInfoGroups", "projectInfoGroups", "projectInfoGroupId",
        [] (const GS::ObjectState& projectInfoGroup, const API_Guid& groupGuid) -> GS::ObjectState {
            // No 'beforeProjectInfoGroupId' is "to the end", which the API takes as std::nullopt;
            // a given but invalid one is an error, not a silent move to the end.
            std::optional<API_Guid> beforeGroupGuid;
            if (projectInfoGroup.Contains ("beforeProjectInfoGroupId")) {
                const API_Guid beforeGuid = GetGuidFromArrayItem ("beforeProjectInfoGroupId", projectInfoGroup);
                if (beforeGuid == APINULLGuid) {
                    return CreateFailedExecutionResult (APIERR_BADPARS, "Invalid 'beforeProjectInfoGroupId' parameter.");
                }
                beforeGroupGuid = beforeGuid;
            }

            const GSErrCode err = ACAPI_ProjectInfo_MoveGroup (groupGuid, beforeGroupGuid);
            if (err != NoError) {
                return CreateFailedExecutionResult (CreateProjectInfoErrorResponse (err, "Failed to move the Project Info group"));
            }

            return CreateSuccessfulExecutionResult ();
        });
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 30 or newer.");
#endif
}

GetHotlinksCommand::GetHotlinksCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetHotlinksCommand::GetName () const
{
    return "GetHotlinks";
}

GS::Optional<GS::UniString> GetHotlinksCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "sourceLocation": {
                "type": "string",
                "description": "Optional. Only the hotlink nodes of this source file are listed (the location of a top level node). Archicad keeps a node it created without a placed instance even after it is deleted, so a script lists the nodes of its own file with it. All nodes are listed when it is not given."
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> GetHotlinksCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "hotlinks": {
                "$ref": "#/Hotlinks"
            }
        },
        "additionalProperties": false,
        "required": [
            "hotlinks"
        ]
    })";
}

static GS::Optional<GS::UniString> GetLocationOfHotlink (const API_Guid& hotlinkGuid)
{
    API_HotlinkNode hotlinkNode = {};
    hotlinkNode.guid = hotlinkGuid;

    bool enableUnplaced = true;     // also a node created and not placed yet (#3502)
    ACAPI_Hotlink_GetHotlinkNode (&hotlinkNode, &enableUnplaced);
    if (hotlinkNode.sourceLocation == nullptr) {
        return GS::NoValue;
    }

    return hotlinkNode.sourceLocation->ToDisplayText ();
}

// `path` holds the nodes from the root down to the current one. A module placed in itself (or in
// one of its own modules) makes the node tree cyclic once its cache is updated: the node then
// shows up again among its own descendants. Such a node is listed, but its children are not
// walked again, otherwise the recursion never ends and Archicad crashes on a stack overflow.
// `listed` collects every node written, so GetHotlinks can add the nodes the tree leaves out.
static GS::ObjectState DumpHotlinkWithChildren (const API_Guid& hotlinkGuid,
    GS::HashTable<API_Guid, GS::Array<API_Guid>>& hotlinkTree,
    GS::HashSet<API_Guid>& path,
    GS::HashSet<API_Guid>& listed)
{
    GS::ObjectState hotlinkNodeOS;

    const auto& location = GetLocationOfHotlink (hotlinkGuid);
    if (location.HasValue ()) {
        hotlinkNodeOS.Add ("location", location.Get ());
    }

    // The node guid is what CreateHotlinkInstances needs; the name and type
    // are what a caller shows. All three are additions to the original shape.
    hotlinkNodeOS.Add ("hotlinkNodeId", CreateGuidObjectState (hotlinkGuid));
    API_HotlinkNode hotlinkNode = {};
    hotlinkNode.guid = hotlinkGuid;
    bool enableUnplaced = true;
    if (ACAPI_Hotlink_GetHotlinkNode (&hotlinkNode, &enableUnplaced) == NoError) {
        hotlinkNodeOS.Add ("name", GS::UniString (hotlinkNode.name));
        hotlinkNodeOS.Add ("type", hotlinkNode.type == APIHotlink_XRef ? "XRef" : "Module");
    }

    // The instances are the API_HotlinkType elements placed from the node - what
    // ChangeHotlinkInstances and DeleteElements take; the node itself is not an
    // element. Listed in the order Archicad returns them, and left out when the
    // node's instances cannot be read, so an empty list means none are placed.
    GS::Array<API_Guid> instanceGuids;
    if (ACAPI_Hotlink_GetHotlinkInstances (&hotlinkGuid, &instanceGuids) == NoError) {
        const auto& instanceAdder = hotlinkNodeOS.AddList<GS::ObjectState> ("instances");
        for (const API_Guid& instanceGuid : instanceGuids) {
            instanceAdder (CreateElementIdObjectState (instanceGuid));
        }
    }

    listed.Add (hotlinkGuid);
    // An unplaced node is not in the tree (and the tree is empty when it could not be read):
    // Retrieve asserts on a missing key, so such a node is listed without children.
    if (path.Contains (hotlinkGuid) || !hotlinkTree.ContainsKey (hotlinkGuid)) {
        return hotlinkNodeOS;
    }

    const auto& children = hotlinkTree.Retrieve (hotlinkGuid);
    if (!children.IsEmpty ()) {
        path.Add (hotlinkGuid);
        const auto& listAdder = hotlinkNodeOS.AddList<GS::ObjectState> ("children");
        for (const API_Guid& childNodeGuid : children) {
            listAdder (DumpHotlinkWithChildren (childNodeGuid, hotlinkTree, path, listed));
        }
        path.Delete (hotlinkGuid);
    }

    return hotlinkNodeOS;
}

GS::ObjectState GetHotlinksCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    const auto& allAdder = response.AddList<GS::ObjectState> ("hotlinks");
    GS::UniString sourcePath;
    const bool filtered = parameters.Get ("sourceLocation", sourcePath) && !sourcePath.IsEmpty ();
    const IO::Location sourceLocation (sourcePath);
    const auto listAdder = [&] (const GS::ObjectState& hotlinkNodeOS) {
        GS::UniString location;
        if (!filtered || (hotlinkNodeOS.Get ("location", location) && IO::Location (location) == sourceLocation)) {
            allAdder (hotlinkNodeOS);
        }
    };

    for (API_HotlinkTypeID type : {APIHotlink_Module, APIHotlink_XRef}) {
        GS::HashTable<API_Guid, GS::Array<API_Guid>> hotlinkTree;
        GS::HashSet<API_Guid> listed;
        API_Guid hotlinkRootNodeGuid = APINULLGuid;
        if (ACAPI_Hotlink_GetHotlinkRootNodeGuid (&type, &hotlinkRootNodeGuid) == NoError) {
            if (ACAPI_Hotlink_GetHotlinkNodeTree (&hotlinkRootNodeGuid, &hotlinkTree) == NoError &&
                hotlinkTree.ContainsKey (hotlinkRootNodeGuid)) {
                GS::HashSet<API_Guid> path;
                for (const API_Guid& childNodeGuid : hotlinkTree.Retrieve (hotlinkRootNodeGuid)) {
                    listAdder (DumpHotlinkWithChildren (childNodeGuid, hotlinkTree, path, listed));
                }
            }
        }

        // A node created (CreateHotlinkNodes) and not placed yet is not in the tree, but it is in
        // the project: CreateHotlinkNodes returns it as existing and MergeFile refuses its file.
        // Such nodes are listed after the tree, with no instances (#3502). AC25 has no way to ask
        // for them, so there the list is what the tree gives.
        bool enableUnplaced = true;
        GS::Array<API_Guid> allNodes;
        if (ACAPI_Hotlink_GetHotlinkNodes (&type, &allNodes, &enableUnplaced) == NoError) {
            for (const API_Guid& nodeGuid : allNodes) {
                if (!listed.Contains (nodeGuid)) {
                    GS::HashSet<API_Guid> path;
                    GS::ObjectState unplacedNodeOS = DumpHotlinkWithChildren (nodeGuid, hotlinkTree, path, listed);
                    if (!unplacedNodeOS.Contains ("instances")) {
                        unplacedNodeOS.AddList<GS::ObjectState> ("instances");     // none placed, whatever the read says
                    }
                    listAdder (unplacedNodeOS);
                }
            }
        }
    }

    return response;
}

// The story at this position (0 is the bottom one) as GetStories reports it (#/StoryParameters).
static GS::ObjectState CreateStoryParametersObjectState (const API_StoryInfo& storyInfo, const short position)
{
    // The array holds one record more than there are stories: the virtual story above
    // the top one, whose level is where the top story ends (API_StoryInfo says it is
    // there so that the height of the top story can be calculated). The record count
    // comes from the handle itself, so a level is never read past the array.
    const short recordCount = (short) (BMGetHandleSize ((GSHandle) storyInfo.data) / sizeof (API_StoryType));

    const API_StoryType& story = (*storyInfo.data)[position];
    GS::ObjectState storyData;
    GS::UniString uName = story.uName;

    storyData.Add ("index", story.index);
    storyData.Add ("floorId", story.floorId);
    storyData.Add ("dispOnSections", story.dispOnSections);
    storyData.Add ("level", story.level);
    if (position + 1 < recordCount) {
        storyData.Add ("height", (*storyInfo.data)[position + 1].level - story.level);
    }
    storyData.Add ("name", uName);

#ifdef ServerMainVers_2800
    // The IFC GlobalId of the IfcBuildingStorey the story is exported as. The IFC
    // object accessor only exists from Archicad 28; older versions leave the field out.
    auto ifcAccessor = IFCAPI::GetObjectAccessor ();
    auto storyObjectID = ifcAccessor.CreateIfcBuildingStoreyObjectID (story.index);
    if (storyObjectID.IsOk ()) {
        auto unWrappedStoryObjectID = storyObjectID.Unwrap ();
        auto ifcId = ifcAccessor.GetGlobalId (unWrappedStoryObjectID);
        if (ifcId.IsOk ()) {
            storyData.Add ("ifcId", ifcId.Unwrap ());
        }
    }
#endif

    return storyData;
}

// The height of the story at this position (0 is the bottom one), from the level of the record
// above it (the virtual one for the top story); 0 when there is no such record.
static double GetStoryHeightAt (const API_StoryInfo& storyInfo, const short position)
{
    const short recordCount = (short) (BMGetHandleSize ((GSHandle) storyInfo.data) / sizeof (API_StoryType));
    if (position < 0 || position + 1 >= recordCount) {
        return 0.0;
    }
    return (*storyInfo.data)[position + 1].level - (*storyInfo.data)[position].level;
}

// The position (0 is the bottom one) of the story with this floorId, or -1.
static short FindStoryPosition (const API_StoryInfo& storyInfo, const short floorId)
{
    for (short i = 0; i <= storyInfo.lastStory - storyInfo.firstStory; ++i) {
        if ((*storyInfo.data)[i].floorId == floorId) {
            return i;
        }
    }
    return -1;
}

GetStoriesCommand::GetStoriesCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String GetStoriesCommand::GetName () const
{
    return "GetStories";
}

GS::Optional<GS::UniString> GetStoriesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "firstStory": {
                "type": "integer",
                "description": "First story index."
            },
            "lastStory": {
                "type": "integer",
                "description": "Last story index."
            },
            "actStory": {
                "type": "integer",
                "description": "Actual (currently visible in 2D) story index."
            },
            "skipNullFloor": {
                "type": "boolean",
                "description": "Floor indices above ground-floor level may start with 1 instead of 0."
            },
            "stories": {
                "$ref": "#/StoriesParameters"
            }
        },
        "additionalProperties": false,
        "required": [
            "firstStory",
            "lastStory",
            "actStory",
            "skipNullFloor",
            "stories"
        ]
    })";
}


GS::ObjectState GetStoriesCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    API_StoryInfo storyInfo = {};
    GSErrCode err = ACAPI_ProjectSetting_GetStorySettings (&storyInfo);
    if (err != NoError) {
        BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
        return CreateErrorResponse (err, "Failed to retrive stories info.");
    }

    GS::ObjectState response;
    response.Add ("firstStory", storyInfo.firstStory);
    response.Add ("lastStory", storyInfo.lastStory);
    response.Add ("actStory", storyInfo.actStory);
    response.Add ("skipNullFloor", storyInfo.skipNullFloor);

    const auto& listAdder = response.AddList<GS::ObjectState> ("stories");

    short storyCount = storyInfo.lastStory - storyInfo.firstStory + 1;
    for (short i = 0; i < storyCount; i++) {
        listAdder (CreateStoryParametersObjectState (storyInfo, i));
    }

    BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));

    return response;
}

// The requested stories are matched to the existing ones positionally, bottom-up. The
// optional index of any of them pins the numbering of the whole list: the story at
// position i is meant to become story (index - i). Without an index the numbering of
// the existing structure is kept, so the list can only grow and shrink on the top.
static bool GetNewFirstStoryIndex (const GS::Array<GS::ObjectState>& stories, const short currentFirstStory, short& newFirstStory)
{
    newFirstStory = currentFirstStory;

    bool isPinned = false;
    for (GS::UIndex i = 0; i < stories.GetSize (); ++i) {
        short index = 0;
        if (!stories[i].Get ("index", index)) {
            continue;
        }

        const short firstStoryFromIndex = index - static_cast<short> (i);
        if (!isPinned) {
            newFirstStory = firstStoryFromIndex;
            isPinned = true;
        } else if (firstStoryFromIndex != newFirstStory) {
            return false;
        }
    }

    return true;
}

// Two story levels closer to each other than this are considered to be the same.
constexpr double StoryLevelTolerance = 0.0001;

static void FillNewStoryCmd (const GS::Array<GS::ObjectState>& stories, const GS::UIndex storyPos, API_StoryCmdType& storyCmd)
{
    if (storyPos >= stories.GetSize ()) {
        return;
    }

    stories[storyPos].Get ("dispOnSections", storyCmd.dispOnSections);
    stories[storyPos].Get ("level", storyCmd.elevation);

    // The story at the top of the requested list has no next one to take the height
    // from, so fall back to the height of the story below it. The levels are set
    // exactly later on anyway, this is only to avoid creating zero height stories.
    double neighbourLevel = 0.0;
    if (storyPos + 1 < stories.GetSize () && stories[storyPos + 1].Get ("level", neighbourLevel)) {
        storyCmd.height = neighbourLevel - storyCmd.elevation;
    } else if (storyPos > 0 && stories[storyPos - 1].Get ("level", neighbourLevel)) {
        storyCmd.height = storyCmd.elevation - neighbourLevel;
    }

    GS::UniString name;
    stories[storyPos].Get ("name", name);
    GS::ucscpy (storyCmd.uName, name.ToUStr (0, GS::Min (name.GetLength (), (USize) GS::ArraySize (storyCmd.uName) - 1)).Get ());
}

// A copy of what a story looks like right now. API_StoryInfo::data is a handle which every
// refresh disposes and reallocates, so anything read out of it has to be copied before the
// next ChangeStorySettings call rather than referenced.
struct StorySnapshot {
    short           index;
    double          level;
    bool            dispOnSections;
    GS::UniString   name;
};

static void TakeStorySnapshot (const API_StoryInfo& storyInfo, GS::Array<StorySnapshot>& snapshot)
{
    snapshot.Clear ();

    if (storyInfo.data == nullptr) {
        return;
    }

    for (short index = storyInfo.firstStory; index <= storyInfo.lastStory; ++index) {
        const API_StoryType& story = (*storyInfo.data)[index - storyInfo.firstStory];
        snapshot.Push (StorySnapshot { story.index, story.level, story.dispOnSections, GS::UniString (story.uName) });
    }
}

static GSErrCode RefreshStoryInfo (API_StoryInfo& storyInfo)
{
    BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
    return ACAPI_ProjectSetting_GetStorySettings (&storyInfo);
}

static GSErrCode CountElementsOnStory (const short storyIndex, GS::USize& count);

SetStoriesCommand::SetStoriesCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String SetStoriesCommand::GetName () const
{
    return "SetStories";
}

GS::Optional<GS::UniString> SetStoriesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "stories": {
                "$ref": "#/StoriesSettings"
            },
            "dryRun": {
                "$ref": "#/DryRun",
                "description": "If true, nothing is changed in the project and no undo step is created: the list is checked as in a real run, and the response lists the existing stories a real run would delete (with the number of elements Archicad would delete with each) and the number of stories it would insert. Default is false."
            }
        },
        "additionalProperties": false,
        "required": [
            "stories"
        ]
    })";
}

GS::Optional<GS::UniString> SetStoriesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "success": {
                "type": "boolean",
                "description": "Whether the story structure was set, or on a dry run, whether the list passed the checks a real run makes first."
            },
            "error": {
                "$ref": "#/Error"
            },
            "wouldDeleteStories": {
                "type": "array",
                "description": "Only on a successful dry run: the existing stories a real run would delete, from the bottom up. Empty when it would delete none.",
                "items": {
                    "type": "object",
                    "properties": {
                        "index": {
                            "type": "integer",
                            "description": "The index of the story."
                        },
                        "name": {
                            "type": "string",
                            "description": "The name of the story."
                        },
                        "elementCount": {
                            "type": "integer",
                            "description": "The number of elements whose home story is the story (in the floor plan database): Archicad deletes them together with it."
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "index",
                        "name",
                        "elementCount"
                    ]
                }
            },
            "wouldInsertStoryCount": {
                "type": "integer",
                "description": "Only on a successful dry run: the number of new stories a real run would add below and above the existing ones until they reach the requested indices. When the requested indices leave a gap above or below the existing stories, this includes the stories in the gap, which the real run deletes again."
            },
            "dryRun": {
                "$ref": "#/DryRunFlag"
            }
        },
        "additionalProperties": false,
        "required": [
            "success"
        ]
    })";
}


GS::ObjectState SetStoriesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    const bool dryRun = IsDryRun (parameters);
    const auto failed = [dryRun] (GSErrCode errorCode, const GS::UniString& errorMessage) {
        GS::ObjectState result = CreateFailedExecutionResult (errorCode, errorMessage);
        AddDryRunField (result, dryRun);
        return result;
    };

    GS::Array<GS::ObjectState> stories;
    parameters.Get ("stories", stories);

    if (stories.IsEmpty ()) {
        return failed (APIERR_BADPARS, "stories is missing or empty.");
    }

    API_StoryInfo storyInfo = {};
    GSErrCode err = ACAPI_ProjectSetting_GetStorySettings (&storyInfo);
    if (err != NoError) {
        BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
        return failed (err, "Failed to retrive stories info.");
    }

    short newFirstStory = storyInfo.firstStory;
    if (!GetNewFirstStoryIndex (stories, storyInfo.firstStory, newFirstStory)) {
        BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
        return failed (APIERR_BADPARS, "The given story indices are not consecutive.");
    }

    const short newLastStory = newFirstStory + static_cast<short> (stories.GetSize ()) - 1;

    if (dryRun) {
        // A real run first inserts stories below and above the existing structure until it
        // spans the requested indices, then deletes as many stories from the bottom and from
        // the top as the grown structure has below and above them. So of the existing stories
        // it deletes the ones outside the requested index range (with the elements on them),
        // and of the inserted ones those in a gap between the existing and requested ranges.
        GS::Array<StorySnapshot> existingStories;
        TakeStorySnapshot (storyInfo, existingStories);
        const short firstStory = storyInfo.firstStory;
        const short lastStory  = storyInfo.lastStory;
        BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));

        GS::ObjectState result ("success", true);
        const auto& wouldDeleteStories = result.AddList<GS::ObjectState> ("wouldDeleteStories");
        for (const StorySnapshot& story : existingStories) {
            if (story.index >= newFirstStory && story.index <= newLastStory) {
                continue;
            }

            GS::USize elementCount = 0;
            err = CountElementsOnStory (story.index, elementCount);
            if (err != NoError) {
                return failed (err, "Failed to count the elements on the stories to delete.");
            }

            wouldDeleteStories (GS::ObjectState (
                "index", story.index,
                "name", story.name,
                "elementCount", static_cast<Int32> (elementCount)));
        }

        // The stories the real run inserts below and above the existing structure, including
        // the ones in a gap between it and the requested indices, which it deletes again.
        const Int32 insertBelowCount = GS::Max (0, static_cast<Int32> (firstStory) - static_cast<Int32> (newFirstStory));
        const Int32 insertAboveCount = GS::Max (0, static_cast<Int32> (newLastStory) - static_cast<Int32> (lastStory));
        result.Add ("wouldInsertStoryCount", insertBelowCount + insertAboveCount);
        AddDryRunField (result, dryRun);
        return result;
    }

    // Grow the structure first - downwards and upwards - and only then cut off the
    // stories which are not needed any more, so the project never runs out of stories.
    while (storyInfo.firstStory > newFirstStory) {
        API_StoryCmdType storyCmd = {};
        storyCmd.action = APIStory_InsBelow;
        storyCmd.index  = storyInfo.firstStory;
        FillNewStoryCmd (stories, static_cast<GS::UIndex> (storyInfo.firstStory - 1 - newFirstStory), storyCmd);

        err = ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
        if (err != NoError) {
            BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
            return CreateFailedExecutionResult (err, "Failed to create new story below the first one.");
        }

        const short prevFirstStory = storyInfo.firstStory;
        err = RefreshStoryInfo (storyInfo);
        if (err != NoError) {
            BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
            return CreateFailedExecutionResult (err, "Failed to retrive stories info.");
        }

        if (storyInfo.firstStory >= prevFirstStory) {
            BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
            return CreateFailedExecutionResult (APIERR_GENERAL, "Failed to create new story below the first one.");
        }
    }

    while (storyInfo.lastStory < newLastStory) {
        API_StoryCmdType storyCmd = {};
        storyCmd.action = APIStory_InsAbove;
        storyCmd.index  = storyInfo.lastStory;
        FillNewStoryCmd (stories, static_cast<GS::UIndex> (storyInfo.lastStory + 1 - newFirstStory), storyCmd);

        err = ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
        if (err != NoError) {
            BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
            return CreateFailedExecutionResult (err, "Failed to create new story.");
        }

        const short prevLastStory = storyInfo.lastStory;
        err = RefreshStoryInfo (storyInfo);
        if (err != NoError) {
            BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
            return CreateFailedExecutionResult (err, "Failed to retrive stories info.");
        }

        if (storyInfo.lastStory <= prevLastStory) {
            BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
            return CreateFailedExecutionResult (APIERR_GENERAL, "Failed to create new story.");
        }
    }

    // Deleting a story deletes its elements as well, so never delete more stories than
    // the number the grown structure has above the requested one. The number to delete
    // from the bottom and from the top is fixed here, on the grown structure, rather than
    // read from the indices after each deletion: Archicad may renumber the remaining
    // stories when one is deleted, and then the stories deleted would no longer be the
    // ones outside the requested indices (nor the ones a dry run lists).
    GS::USize storiesToDeleteBelow = static_cast<GS::USize> (GS::Max (0, static_cast<Int32> (newFirstStory) - static_cast<Int32> (storyInfo.firstStory)));
    GS::USize storiesToDeleteAbove = static_cast<GS::USize> (GS::Max (0, static_cast<Int32> (storyInfo.lastStory) - static_cast<Int32> (newLastStory)));

    while (storiesToDeleteBelow > 0 || storiesToDeleteAbove > 0) {
        const bool deleteFromBottom = storiesToDeleteBelow > 0;

        API_StoryCmdType storyCmd = {};
        storyCmd.action = APIStory_Delete;
        storyCmd.index  = deleteFromBottom ? storyInfo.firstStory : storyInfo.lastStory;

        err = ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
        if (err != NoError) {
            BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
            return CreateFailedExecutionResult (err, "Failed to delete story.");
        }

        const short prevFirstStory = storyInfo.firstStory;
        const short prevLastStory  = storyInfo.lastStory;
        err = RefreshStoryInfo (storyInfo);
        if (err != NoError) {
            BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
            return CreateFailedExecutionResult (err, "Failed to retrive stories info.");
        }

        if (storyInfo.lastStory - storyInfo.firstStory >= prevLastStory - prevFirstStory) {
            BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
            return CreateFailedExecutionResult (APIERR_GENERAL, "Failed to delete story.");
        }

        if (deleteFromBottom) {
            --storiesToDeleteBelow;
        } else {
            --storiesToDeleteAbove;
        }
    }

    const GS::USize storyCount = static_cast<GS::USize> (storyInfo.lastStory - storyInfo.firstStory + 1);

    if (storyCount != stories.GetSize ()) {
        BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
        return CreateFailedExecutionResult (APIERR_GENERAL, "Failed to set up the requested story structure.");
    }

    // Everything below works off snapshots rather than off storyInfo.data: that handle is
    // disposed and reallocated by every refresh, so a reference into it does not survive a
    // single ChangeStorySettings call - which is where the garbage story indices in the
    // error messages came from.
    GS::Array<StorySnapshot> currentStories;
    TakeStorySnapshot (storyInfo, currentStories);
    if (currentStories.GetSize () != storyCount) {
        BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
        return CreateFailedExecutionResult (APIERR_GENERAL, "Failed to read the story structure.");
    }

    // Neither renaming a story nor changing its display setting moves any of them, so
    // these can be set in one pass on the state read above.
    bool storySettingsChanged = false;

    for (GS::UIndex i = 0; i < storyCount; ++i) {
        API_StoryCmdType storyCmd = {};
        storyCmd.index = currentStories[i].index;

        stories[i].Get ("dispOnSections", storyCmd.dispOnSections);

        if (currentStories[i].dispOnSections != storyCmd.dispOnSections) {
            storyCmd.action = APIStory_SetDispOnSections;

            err = ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
            if (err != NoError) {
                BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
                return CreateFailedExecutionResult (err, "Failed to modify dispOnSections settings.");
            }

            storySettingsChanged = true;
        }

        GS::UniString name;
        stories[i].Get ("name", name);

        if (currentStories[i].name != name) {
            GS::ucscpy (storyCmd.uName, name.ToUStr (0, GS::Min (name.GetLength (), (USize) GS::ArraySize (storyCmd.uName) - 1)).Get ());
            storyCmd.action = APIStory_Rename;

            err = ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
            if (err != NoError) {
                BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
                return CreateFailedExecutionResult (err, "Failed to rename story.");
            }

            storySettingsChanged = true;
        }
    }

    if (storySettingsChanged) {
        err = RefreshStoryInfo (storyInfo);
        if (err != NoError) {
            BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
            return CreateFailedExecutionResult (err, "Failed to retrive stories info.");
        }

        if (static_cast<GS::USize> (storyInfo.lastStory - storyInfo.firstStory + 1) != storyCount) {
            BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
            return CreateFailedExecutionResult (APIERR_GENERAL, "The story structure changed unexpectedly.");
        }

        TakeStorySnapshot (storyInfo, currentStories);
    }

    // The requested levels, defaulting to where the story already sits when the caller did
    // not ask for one.
    GS::Array<double> targetLevels;
    for (GS::UIndex i = 0; i < storyCount; ++i) {
        double level = currentStories[i].level;
        stories[i].Get ("level", level);
        targetLevels.Push (level);
    }

    // Every story that is not on its requested level is made the active story and given
    // its elevation directly. APIStory_SetElevation moves the story it names and nothing
    // else, while which side of a boundary APIStory_SetHeight moves differs between
    // Archicad versions (on Archicad 27 it moves the active story below the boundary, on
    // Archicad 28 the story above it), so heights are not used here at all.
    //
    // A story never crosses a neighbour: the stories that go down are moved first, from
    // the bottom up, so the one below has already reached its lower level or is still
    // below its own higher one; then the stories that go up are moved from the top down,
    // with the same argument mirrored. The previously active story is restored afterwards.
    const short originalActStory = storyInfo.actStory;
    bool actStoryMoved = false;
    const GS::OnExit restoreActStory ([&] () {
        if (actStoryMoved) {
            API_StoryCmdType storyCmd = {};
            storyCmd.action = APIStory_GoTo;
            storyCmd.index  = originalActStory;
            ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
        }
    });

    GS::Array<GS::UIndex> moveOrder;
    for (GS::UIndex i = 0; i < storyCount; ++i) {
        if (targetLevels[i] <= currentStories[i].level - StoryLevelTolerance) {
            moveOrder.Push (i);
        }
    }
    for (GS::UIndex i = storyCount; i > 0; --i) {
        if (targetLevels[i - 1] >= currentStories[i - 1].level + StoryLevelTolerance) {
            moveOrder.Push (i - 1);
        }
    }

    for (const GS::UIndex i : moveOrder) {
        API_StoryCmdType goToCmd = {};
        goToCmd.action = APIStory_GoTo;
        goToCmd.index  = currentStories[i].index;
        err = ACAPI_ProjectSetting_ChangeStorySettings (&goToCmd);
        if (err != NoError) {
            BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
            return CreateFailedExecutionResult (err, "Failed to make the story active to set its level.");
        }
        actStoryMoved = currentStories[i].index != originalActStory;

        API_StoryCmdType elevationCmd = {};
        elevationCmd.action    = APIStory_SetElevation;
        elevationCmd.index     = currentStories[i].index;
        elevationCmd.elevation = targetLevels[i];
        err = ACAPI_ProjectSetting_ChangeStorySettings (&elevationCmd);
        if (err != NoError) {
            BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
            return CreateFailedExecutionResult (err, "Failed to change story elevation.");
        }
    }

    err = RefreshStoryInfo (storyInfo);
    if (err != NoError) {
        BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
        return CreateFailedExecutionResult (err, "Failed to retrive stories info.");
    }
    if (static_cast<GS::USize> (storyInfo.lastStory - storyInfo.firstStory + 1) != storyCount) {
        BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
        return CreateFailedExecutionResult (APIERR_GENERAL, "The story structure changed unexpectedly.");
    }
    TakeStorySnapshot (storyInfo, currentStories);

    // A structure which silently ended up somewhere else than requested is worse than an
    // error, so report the first level which could not be set, naming both levels so the
    // message says what actually happened, and the story that is active.
    for (GS::UIndex i = 0; i < storyCount; ++i) {
        if (std::abs (currentStories[i].level - targetLevels[i]) >= StoryLevelTolerance) {
            const GS::UniString message = GS::UniString::Printf (
                "Failed to set the level of story %d: requested %.4f, got %.4f (active story: %d).",
                static_cast<int> (currentStories[i].index), targetLevels[i], currentStories[i].level,
                static_cast<int> (storyInfo.actStory));
            BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
            return CreateFailedExecutionResult (APIERR_GENERAL, message);
        }
    }

    BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));

    return CreateSuccessfulExecutionResult ();
}

// The number of elements of the floor plan whose home story is the given one: the elements
// Archicad deletes together with the story. They are listed in the floor plan database,
// which is made the current one for the count when another database (a section, a layout)
// is current, and put back afterwards.
static GSErrCode CountElementsPerStory (std::map<short, GS::USize>& countByStoryIndex)
{
    countByStoryIndex.clear ();

    API_DatabaseInfo startingDatabase = {};
    GSErrCode err = ACAPI_Database_GetCurrentDatabase (&startingDatabase);
    if (err != NoError) {
        return err;
    }

    bool databaseChanged = false;
    if (startingDatabase.typeID != APIWind_FloorPlanID) {
        API_DatabaseInfo floorPlanDatabase = {};
        floorPlanDatabase.typeID = APIWind_FloorPlanID;
        ACAPI_Window_GetDatabaseInfo (&floorPlanDatabase);
        err = ACAPI_Database_ChangeCurrentDatabase (&floorPlanDatabase);
        if (err != NoError) {
            return err;
        }
        databaseChanged = true;
    }
    const GS::OnExit restoreDatabase ([&] () {
        if (databaseChanged) {
            ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
        }
    });

    GS::Array<API_Guid> elemList;
    err = ACAPI_Element_GetElemList (API_ZombieElemID, &elemList);
    if (err != NoError) {
        return err;
    }

    for (const API_Guid& elemGuid : elemList) {
        API_Elem_Head elemHead = {};
        elemHead.guid = elemGuid;
        if (ACAPI_Element_GetHeader (&elemHead) == NoError) {
            ++countByStoryIndex[elemHead.floorInd];
        }
    }

    return NoError;
}

static GSErrCode CountElementsOnStory (const short storyIndex, GS::USize& count)
{
    std::map<short, GS::USize> countByStoryIndex;
    const GSErrCode err = CountElementsPerStory (countByStoryIndex);
    const auto found = countByStoryIndex.find (storyIndex);
    count = found != countByStoryIndex.end () ? found->second : 0;
    return err;
}

// The number of floor plan elements per story, keyed by the story's floorId, which, unlike its
// index, does not change when a story is inserted or deleted. Elements whose home story index
// is not a story are counted under the key ElementsOnNoStory.
constexpr short ElementsOnNoStory = -32768;
static GSErrCode CountElementsPerFloorId (std::map<short, GS::USize>& countByFloorId)
{
    countByFloorId.clear ();

    std::map<short, GS::USize> countByStoryIndex;
    GSErrCode err = CountElementsPerStory (countByStoryIndex);
    if (err != NoError) {
        return err;
    }

    API_StoryInfo storyInfo = {};
    err = ACAPI_ProjectSetting_GetStorySettings (&storyInfo);
    const GS::OnExit disposeStoryInfo ([&] () {
        BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
    });
    if (err != NoError) {
        return err;
    }

    for (const auto& entry : countByStoryIndex) {
        const bool isStory = entry.first >= storyInfo.firstStory && entry.first <= storyInfo.lastStory;
        const short key = isStory ? (*storyInfo.data)[entry.first - storyInfo.firstStory].floorId : ElementsOnNoStory;
        countByFloorId[key] += entry.second;
    }
    return NoError;
}

// Whether every story kept its elements, comparing the counts by floorId from before and after
// a change of the stories; the story of skippedFloorId (a deleted one) is left out. The stories
// whose count changed are described in difference.
static bool ElementsKeptTheirStories (const std::map<short, GS::USize>& before,
                                      const std::map<short, GS::USize>& after,
                                      const short skippedFloorId,
                                      GS::UniString& difference)
{
    std::map<short, std::pair<GS::USize, GS::USize>> counts;
    for (const auto& entry : before) {
        counts[entry.first].first = entry.second;
    }
    for (const auto& entry : after) {
        counts[entry.first].second = entry.second;
    }

    for (const auto& entry : counts) {
        if (entry.first == skippedFloorId || entry.second.first == entry.second.second) {
            continue;
        }
        if (!difference.IsEmpty ()) {
            difference += ", ";
        }
        if (entry.first == ElementsOnNoStory) {
            difference += GS::UniString::Printf ("no story: %u before, %u after",
                static_cast<unsigned int> (entry.second.first), static_cast<unsigned int> (entry.second.second));
        } else {
            difference += GS::UniString::Printf ("floorId %d: %u before, %u after", static_cast<int> (entry.first),
                static_cast<unsigned int> (entry.second.first), static_cast<unsigned int> (entry.second.second));
        }
    }
    return difference.IsEmpty ();
}

// Runs func with the floor plan database as the current one, and puts back the database that
// was current before.
static GSErrCode RunOnFloorPlanDatabase (const std::function<GSErrCode ()>& func)
{
    API_DatabaseInfo startingDatabase = {};
    GSErrCode err = ACAPI_Database_GetCurrentDatabase (&startingDatabase);
    if (err != NoError) {
        return err;
    }

    bool databaseChanged = false;
    if (startingDatabase.typeID != APIWind_FloorPlanID) {
        API_DatabaseInfo floorPlanDatabase = {};
        floorPlanDatabase.typeID = APIWind_FloorPlanID;
        ACAPI_Window_GetDatabaseInfo (&floorPlanDatabase);
        err = ACAPI_Database_ChangeCurrentDatabase (&floorPlanDatabase);
        if (err != NoError) {
            return err;
        }
        databaseChanged = true;
    }
    const GS::OnExit restoreDatabase ([&] () {
        if (databaseChanged) {
            ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
        }
    });

    return func ();
}

// The home story (floorId) of every floor plan element; ElementsOnNoStory for an element whose
// home story index is not a story.
static GSErrCode GetHomeStoryOfElements (GS::Array<std::pair<API_Guid, short>>& floorIdByElement)
{
    floorIdByElement.Clear ();

    API_StoryInfo storyInfo = {};
    GSErrCode err = ACAPI_ProjectSetting_GetStorySettings (&storyInfo);
    const GS::OnExit disposeStoryInfo ([&] () {
        BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
    });
    if (err != NoError) {
        return err;
    }

    return RunOnFloorPlanDatabase ([&] () -> GSErrCode {
        GS::Array<API_Guid> elemList;
        const GSErrCode listErr = ACAPI_Element_GetElemList (API_ZombieElemID, &elemList);
        if (listErr != NoError) {
            return listErr;
        }
        for (const API_Guid& elemGuid : elemList) {
            API_Elem_Head elemHead = {};
            elemHead.guid = elemGuid;
            if (ACAPI_Element_GetHeader (&elemHead) == NoError) {
                const bool isStory = elemHead.floorInd >= storyInfo.firstStory && elemHead.floorInd <= storyInfo.lastStory;
                floorIdByElement.Push ({ elemGuid, isStory ? (*storyInfo.data)[elemHead.floorInd - storyInfo.firstStory].floorId : ElementsOnNoStory });
            }
        }
        return NoError;
    });
}

// Archicad keeps some elements on their story index, not on their story, when a story is inserted
// or deleted: on Archicad 30, inserting a story below Ground Floor (done as APIStory_InsAbove on
// the story under it) moved the walls of Ground Floor up with it, but left its Elevation markers
// and the elements that belong to them on the old index, which became the new story (#2843).
// Every floor plan element whose home story is not the one of floorIdBefore any more is put back
// on that story. The elements that could not be put back are counted in failedCount.
static GSErrCode RestoreHomeStoryOfElements (const GS::Array<std::pair<API_Guid, short>>& homeStoriesBefore, GS::USize& failedCount)
{
    failedCount = 0;

    GS::HashTable<API_Guid, short> floorIdBefore;
    for (const auto& entry : homeStoriesBefore) {
        floorIdBefore.Put (entry.first, entry.second);
    }

    GS::Array<std::pair<API_Guid, short>> floorIdAfter;
    GSErrCode err = GetHomeStoryOfElements (floorIdAfter);
    if (err != NoError) {
        return err;
    }

    API_StoryInfo storyInfo = {};
    err = ACAPI_ProjectSetting_GetStorySettings (&storyInfo);
    const GS::OnExit disposeStoryInfo ([&] () {
        BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
    });
    if (err != NoError) {
        return err;
    }

    GS::Array<std::pair<API_Guid, short>> elementsToMove;
    for (const auto& entry : floorIdAfter) {
        const API_Guid& elemGuid = entry.first;
        if (!floorIdBefore.ContainsKey (elemGuid)) {
            continue;
        }
        const short before = floorIdBefore.Get (elemGuid);
        if (before == ElementsOnNoStory || before == entry.second) {
            continue;
        }
        const short position = FindStoryPosition (storyInfo, before);
        if (position < 0) {
            continue;
        }
        elementsToMove.Push ({ elemGuid, (*storyInfo.data)[position].index });
    }
    if (elementsToMove.IsEmpty ()) {
        return NoError;
    }

    return RunOnFloorPlanDatabase ([&] () -> GSErrCode {
        return ACAPI_CallUndoableCommand ("Keep the home stories of the elements", [&] () -> GSErrCode {
            for (const auto& elementToMove : elementsToMove) {
                API_Element element = {};
                element.header.guid = elementToMove.first;
                if (ACAPI_Element_Get (&element) != NoError) {
                    ++failedCount;
                    continue;
                }
                // An element that belongs to another one may have moved with it already.
                if (element.header.floorInd == elementToMove.second) {
                    continue;
                }
                API_Element mask = {};
                ACAPI_ELEMENT_MASK_CLEAR (mask);
                element.header.floorInd = elementToMove.second;
                ACAPI_ELEMENT_MASK_SET (mask, API_Elem_Head, floorInd);
                if (ACAPI_Element_Change (&element, &mask, nullptr, 0, true) != NoError) {
                    ++failedCount;
                }
            }
            return NoError;
        });
    });
}

InsertStoryCommand::InsertStoryCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String InsertStoryCommand::GetName () const
{
    return "InsertStory";
}

GS::Optional<GS::UniString> InsertStoryCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "storyIndex": {
                "type": "integer",
                "description": "The index of an existing story (see GetStories) next to which the new story is inserted."
            },
            "position": {
                "$ref": "#/StoryInsertionPosition"
            },
            "name": {
                "type": "string",
                "description": "The name of the new story. Default is an empty name."
            },
            "height": {
                "type": "number",
                "description": "The height of the new story, greater than zero. Default is the height of the story of storyIndex.",
                "minimum": 0, "not": {"enum": [0]}
            },
            "dispOnSections": {
                "type": "boolean",
                "description": "Whether the level line of the new story appears on sections and elevations. Default is what Archicad gives a new story."
            }
        },
        "additionalProperties": false,
        "required": [
            "storyIndex",
            "position"
        ]
    })";
}

GS::Optional<GS::UniString> InsertStoryCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "story": {
                "$ref": "#/StoryParameters",
                "description": "The new story, as GetStories reports it after the insertion."
            }
        },
        "additionalProperties": false,
        "required": [
            "story"
        ]
    })";
}

GS::ObjectState InsertStoryCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    short storyIndex = 0;
    GS::UniString position;
    if (!parameters.Get ("storyIndex", storyIndex) || !parameters.Get ("position", position)) {
        return CreateErrorResponse (APIERR_BADPARS, "storyIndex and position are required.");
    }
    if (position != "Above" && position != "Below") {
        return CreateErrorResponse (APIERR_BADPARS, "position must be Above or Below.");
    }
    const bool insertAbove = position == "Above";

    API_StoryInfo storyInfo = {};
    GSErrCode err = ACAPI_ProjectSetting_GetStorySettings (&storyInfo);
    const GS::OnExit disposeStoryInfo ([&] () {
        BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
    });
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrive stories info.");
    }

    if (storyIndex < storyInfo.firstStory || storyIndex > storyInfo.lastStory) {
        return CreateErrorResponse (APIERR_BADINDEX, "storyIndex is out of range; see GetStories for the valid story indices.");
    }

    // Archicad's APIStory_InsBelow leaves the elements of the stories that move up on their old
    // index, so they end up one story lower (tested on Archicad 30 in #2843: the elements of the
    // story of storyIndex were then on the new story). Below a story that has a story under it,
    // the new story is the same as one inserted above that lower story, so APIStory_InsAbove is
    // used there; APIStory_InsBelow only below the bottom story, where no story moves up.
    const short referencePosition = storyIndex - storyInfo.firstStory;
    const bool useInsAbove = insertAbove || storyIndex > storyInfo.firstStory;
    const short cmdPosition = insertAbove || !useInsAbove ? referencePosition : referencePosition - 1;

    // The heights of the reference story and of the story of the command (the same one, except
    // for a Below insert done as Above); the array has a record above the top story too (see
    // CreateStoryParametersObjectState), so every story has one. A story may be 0 high (a datum).
    const short referenceFloorId = (*storyInfo.data)[referencePosition].floorId;
    const short cmdFloorId = (*storyInfo.data)[cmdPosition].floorId;
    const short originalActFloorId = (*storyInfo.data)[storyInfo.actStory - storyInfo.firstStory].floorId;
    const double referenceHeight = GetStoryHeightAt (storyInfo, referencePosition);
    const double cmdHeight = GetStoryHeightAt (storyInfo, cmdPosition);
    if (referenceHeight < 0.0 || cmdHeight < 0.0) {
        return CreateErrorResponse (APIERR_GENERAL, "Failed to read the height of the story of storyIndex.");
    }

    // The elements per story, to check afterwards that every element is still on its story.
    std::map<short, GS::USize> elementsBefore;
    err = CountElementsPerFloorId (elementsBefore);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to count the elements of the stories.");
    }
    GS::Array<std::pair<API_Guid, short>> homeStoriesBefore;
    err = GetHomeStoryOfElements (homeStoriesBefore);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to read the home stories of the elements.");
    }

    double height = referenceHeight;
    if (parameters.Get ("height", height) && height <= 0.0) {
        return CreateErrorResponse (APIERR_BADPARS, "height must be greater than zero.");
    }

    // The new story is the one whose floorId was not there before: the indices of the other
    // stories may change with the insertion.
    GS::HashSet<short> floorIdsBefore;
    for (short i = 0; i <= storyInfo.lastStory - storyInfo.firstStory; ++i) {
        floorIdsBefore.Add ((*storyInfo.data)[i].floorId);
    }
    const short storyCountBefore = storyInfo.lastStory - storyInfo.firstStory + 1;

    API_StoryCmdType storyCmd = {};
    storyCmd.action = useInsAbove ? APIStory_InsAbove : APIStory_InsBelow;
    storyCmd.index  = (*storyInfo.data)[cmdPosition].index;
    // Archicad gives this height to the story of the command, not to the new one (tested on
    // Archicad 30 in #2843: the new story got the reference story's old height). So that
    // story is asked to keep its own height, and the new story's height is set afterwards
    // with APIStory_SetHeight; the heights are read back and checked.
    storyCmd.height = cmdHeight;

    GS::UniString name;
    parameters.Get ("name", name);
    GS::ucscpy (storyCmd.uName, name.ToUStr (0, GS::Min (name.GetLength (), (USize) GS::ArraySize (storyCmd.uName) - 1)).Get ());

    err = ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to insert the story.");
    }

    err = RefreshStoryInfo (storyInfo);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrive stories info.");
    }
    if (storyInfo.lastStory - storyInfo.firstStory + 1 != storyCountBefore + 1) {
        return CreateErrorResponse (APIERR_GENERAL, "Archicad did not insert the story.");
    }

    short newPosition = -1;
    for (short i = 0; i <= storyInfo.lastStory - storyInfo.firstStory; ++i) {
        if (!floorIdsBefore.Contains ((*storyInfo.data)[i].floorId)) {
            newPosition = i;
            break;
        }
    }
    if (newPosition < 0) {
        return CreateErrorResponse (APIERR_GENERAL, "Failed to find the inserted story.");
    }
    const short newFloorId = (*storyInfo.data)[newPosition].floorId;

    // The heights are set on the active story, as in the DevKit's Environment_Control example;
    // the story that was active before is made active again afterwards.
    bool actStoryMoved = false;
    const GS::OnExit restoreActStory ([&] () {
        if (actStoryMoved && RefreshStoryInfo (storyInfo) == NoError) {
            const short actPosition = FindStoryPosition (storyInfo, originalActFloorId);
            if (actPosition >= 0) {
                API_StoryCmdType goToCmd = {};
                goToCmd.action = APIStory_GoTo;
                goToCmd.index  = (*storyInfo.data)[actPosition].index;
                ACAPI_ProjectSetting_ChangeStorySettings (&goToCmd);
            }
        }
    });
    const auto setStoryHeight = [&] (const short floorId, const double targetHeight) -> GSErrCode {
        const short position = FindStoryPosition (storyInfo, floorId);
        if (position < 0) {
            return APIERR_GENERAL;
        }
        if (std::abs (GetStoryHeightAt (storyInfo, position) - targetHeight) < StoryLevelTolerance) {
            return NoError;
        }

        API_StoryCmdType goToCmd = {};
        goToCmd.action = APIStory_GoTo;
        goToCmd.index  = (*storyInfo.data)[position].index;
        GSErrCode cmdErr = ACAPI_ProjectSetting_ChangeStorySettings (&goToCmd);
        if (cmdErr != NoError) {
            return cmdErr;
        }
        actStoryMoved = true;

        API_StoryCmdType heightCmd = {};
        heightCmd.action = APIStory_SetHeight;
        heightCmd.index  = goToCmd.index;
        heightCmd.height = targetHeight;
        cmdErr = ACAPI_ProjectSetting_ChangeStorySettings (&heightCmd);
        if (cmdErr != NoError) {
            return cmdErr;
        }
        return RefreshStoryInfo (storyInfo);
    };

    err = setStoryHeight (cmdFloorId, cmdHeight);
    if (err == NoError && referenceFloorId != cmdFloorId) {
        err = setStoryHeight (referenceFloorId, referenceHeight);
    }
    if (err != NoError) {
        return CreateErrorResponse (err, "The story was inserted, but failed to keep the height of the story next to it.");
    }
    err = setStoryHeight (newFloorId, height);
    if (err != NoError) {
        return CreateErrorResponse (err, "The story was inserted, but failed to set its height.");
    }

    const short referencePositionAfter = FindStoryPosition (storyInfo, referenceFloorId);
    const short cmdPositionAfter = FindStoryPosition (storyInfo, cmdFloorId);
    newPosition = FindStoryPosition (storyInfo, newFloorId);
    if (newPosition < 0 || referencePositionAfter < 0 || cmdPositionAfter < 0) {
        return CreateErrorResponse (APIERR_GENERAL, "The story structure changed unexpectedly.");
    }
    if (std::abs (GetStoryHeightAt (storyInfo, newPosition) - height) >= StoryLevelTolerance ||
        std::abs (GetStoryHeightAt (storyInfo, referencePositionAfter) - referenceHeight) >= StoryLevelTolerance ||
        std::abs (GetStoryHeightAt (storyInfo, cmdPositionAfter) - cmdHeight) >= StoryLevelTolerance) {
        return CreateErrorResponse (APIERR_GENERAL, GS::UniString::Printf (
            "The story was inserted, but Archicad gave it the height %.4f instead of %.4f, and the story of storyIndex the height %.4f instead of %.4f.",
            GetStoryHeightAt (storyInfo, newPosition), height, GetStoryHeightAt (storyInfo, referencePositionAfter), referenceHeight));
    }
    if (insertAbove ? newPosition != referencePositionAfter + 1 : newPosition + 1 != referencePositionAfter) {
        return CreateErrorResponse (APIERR_GENERAL, "The story was inserted, but not next to the story of storyIndex.");
    }

    GS::USize notRestoredCount = 0;
    err = RestoreHomeStoryOfElements (homeStoriesBefore, notRestoredCount);
    if (err != NoError) {
        return CreateErrorResponse (err, "The story was inserted, but failed to put the elements back on their home stories.");
    }
    err = RefreshStoryInfo (storyInfo);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrive stories info.");
    }
    newPosition = FindStoryPosition (storyInfo, newFloorId);
    if (newPosition < 0) {
        return CreateErrorResponse (APIERR_GENERAL, "The story structure changed unexpectedly.");
    }

    std::map<short, GS::USize> elementsAfter;
    err = CountElementsPerFloorId (elementsAfter);
    if (err != NoError) {
        return CreateErrorResponse (err, "The story was inserted, but failed to count the elements of the stories.");
    }
    GS::UniString elementDifference;
    if (!ElementsKeptTheirStories (elementsBefore, elementsAfter, newFloorId, elementDifference)) {
        return CreateErrorResponse (APIERR_GENERAL, GS::UniString::Printf (
            "The story was inserted, but Archicad changed the home story of elements, and %u of them could not be put back (element counts per story ",
            static_cast<unsigned int> (notRestoredCount)) + elementDifference + ").");
    }
    if (elementsAfter.find (newFloorId) != elementsAfter.end ()) {
        return CreateErrorResponse (APIERR_GENERAL, GS::UniString::Printf (
            "The story was inserted, but Archicad put %u element(s) on it.", static_cast<unsigned int> (elementsAfter.at (newFloorId))));
    }

    bool dispOnSections = false;
    if (parameters.Get ("dispOnSections", dispOnSections) && (*storyInfo.data)[newPosition].dispOnSections != dispOnSections) {
        API_StoryCmdType dispCmd = {};
        dispCmd.action         = APIStory_SetDispOnSections;
        dispCmd.index          = (*storyInfo.data)[newPosition].index;
        dispCmd.dispOnSections = dispOnSections;
        err = ACAPI_ProjectSetting_ChangeStorySettings (&dispCmd);
        if (err != NoError) {
            return CreateErrorResponse (err, "The story was inserted, but failed to set its dispOnSections.");
        }

        err = RefreshStoryInfo (storyInfo);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to retrive stories info.");
        }
        if (newPosition > storyInfo.lastStory - storyInfo.firstStory) {
            return CreateErrorResponse (APIERR_GENERAL, "The story structure changed unexpectedly.");
        }
    }

    GS::ObjectState response;
    response.Add ("story", CreateStoryParametersObjectState (storyInfo, newPosition));
    return response;
}

DeleteStoryCommand::DeleteStoryCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String DeleteStoryCommand::GetName () const
{
    return "DeleteStory";
}

GS::Optional<GS::UniString> DeleteStoryCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "storyIndex": {
                "type": "integer",
                "description": "The index of the story to delete (see GetStories)."
            },
            "deleteElements": {
                "type": "boolean",
                "description": "Archicad deletes every element whose home story is the deleted story. Without true here, a story that is the home story of any element is not deleted, and the response says how many elements it has. Default is false."
            },
            "dryRun": {
                "$ref": "#/DryRun"
            }
        },
        "additionalProperties": false,
        "required": [
            "storyIndex"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteStoryCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "success": {
                "type": "boolean",
                "description": "Whether the story was deleted, or on a dry run, whether a real run would delete it."
            },
            "error": {
                "$ref": "#/Error"
            },
            "wouldDelete": {
                "type": "boolean",
                "description": "Present, and true, on a dry run that a real run would delete the story.",
                "enum": [ true ]
            },
            "elementCount": {
                "type": "integer",
                "description": "The number of elements whose home story is the story (in the floor plan database): the elements deleted with it, or that kept it from being deleted. Absent when the story was not found."
            },
            "dryRun": {
                "$ref": "#/DryRunFlag"
            }
        },
        "additionalProperties": false,
        "required": [
            "success"
        ]
    })";
}

GS::ObjectState DeleteStoryCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    const bool dryRun = IsDryRun (parameters);

    short storyIndex = 0;
    if (!parameters.Get ("storyIndex", storyIndex)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "storyIndex is required.");
    }
    bool deleteElements = false;
    parameters.Get ("deleteElements", deleteElements);

    API_StoryInfo storyInfo = {};
    GSErrCode err = ACAPI_ProjectSetting_GetStorySettings (&storyInfo);
    const GS::OnExit disposeStoryInfo ([&] () {
        BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
    });
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to retrive stories info.");
    }

    if (storyIndex < storyInfo.firstStory || storyIndex > storyInfo.lastStory) {
        return CreateFailedExecutionResult (APIERR_BADINDEX, "storyIndex is out of range; see GetStories for the valid story indices.");
    }
    if (storyInfo.firstStory == storyInfo.lastStory) {
        return CreateFailedExecutionResult (APIERR_GENERAL, "The only story of the project cannot be deleted.");
    }
    const short storyCountBefore = storyInfo.lastStory - storyInfo.firstStory + 1;

    GS::USize elementCount = 0;
    err = CountElementsOnStory (storyIndex, elementCount);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to count the elements on the story.");
    }

    if (elementCount > 0 && !deleteElements) {
        GS::ObjectState result = CreateFailedExecutionResult (APIERR_GENERAL, GS::UniString::Printf (
            "The story is the home story of %u element(s), which would be deleted with it; give deleteElements: true to delete them as well.",
            static_cast<unsigned int> (elementCount)));
        result.Add ("elementCount", static_cast<Int32> (elementCount));
        AddDryRunField (result, dryRun);
        return result;
    }

    if (dryRun) {
        GS::ObjectState result = CreateDryRunExecutionResult ("wouldDelete");
        result.Add ("elementCount", static_cast<Int32> (elementCount));
        AddDryRunField (result, dryRun);
        return result;
    }

    // The elements per story, to check afterwards that the elements of the other stories are
    // still on their stories (the stories above the deleted one get lower indices).
    const short deletedFloorId = (*storyInfo.data)[storyIndex - storyInfo.firstStory].floorId;
    std::map<short, GS::USize> elementsBefore;
    err = CountElementsPerFloorId (elementsBefore);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to count the elements of the stories.");
    }
    GS::Array<std::pair<API_Guid, short>> homeStoriesBefore;
    err = GetHomeStoryOfElements (homeStoriesBefore);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to read the home stories of the elements.");
    }

    // APIStory_Delete is a complete, undoable operation of its own (ACAPI_ProjectSetting_ChangeStorySettings).
    API_StoryCmdType storyCmd = {};
    storyCmd.action = APIStory_Delete;
    storyCmd.index  = storyIndex;
    err = ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to delete the story.");
    }

    err = RefreshStoryInfo (storyInfo);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to retrive stories info.");
    }
    if (storyInfo.lastStory - storyInfo.firstStory + 1 != storyCountBefore - 1) {
        return CreateFailedExecutionResult (APIERR_GENERAL, "Archicad did not delete the story.");
    }

    // The elements of the deleted story are gone, and its floorId is no story any more, so only
    // the elements of the other stories are put back.
    GS::USize notRestoredCount = 0;
    err = RestoreHomeStoryOfElements (homeStoriesBefore, notRestoredCount);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "The story was deleted, but failed to put the elements of the other stories back on their home stories.");
    }

    std::map<short, GS::USize> elementsAfter;
    err = CountElementsPerFloorId (elementsAfter);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "The story was deleted, but failed to count the elements of the stories.");
    }
    GS::UniString elementDifference;
    if (!ElementsKeptTheirStories (elementsBefore, elementsAfter, deletedFloorId, elementDifference)) {
        GS::ObjectState failed = CreateFailedExecutionResult (APIERR_GENERAL,
            GS::UniString ("The story was deleted, but Archicad changed the home story of elements of other stories (element counts per story ") + elementDifference + ").");
        failed.Add ("elementCount", static_cast<Int32> (elementCount));
        return failed;
    }

    GS::ObjectState result = CreateSuccessfulExecutionResult ();
    result.Add ("elementCount", static_cast<Int32> (elementCount));
    return result;
}

ModifyStoryCommand::ModifyStoryCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String ModifyStoryCommand::GetName () const
{
    return "ModifyStory";
}

GS::Optional<GS::UniString> ModifyStoryCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "storyIndex": {
                "type": "integer",
                "description": "The index of the story to modify (see GetStories)."
            },
            "name": {
                "type": "string",
                "description": "The new name of the story."
            },
            "level": {
                "type": "number",
                "description": "The new level of the story. Only this story moves: the story below gets taller or shorter, and the stories above stay where they are unless height is given too. It must stay above the level of the story below, and, without height, below the level of the story above. On the top story without height its top stays where it is: moving it up makes it shorter by as much, and moving it down taller."
            },
            "height": {
                "type": "number",
                "description": "The new height of the story, greater than zero. As in Archicad's Story Settings dialog, every story above moves up or down with the top of this story and keeps its height.",
                "minimum": 0, "not": {"enum": [0]}
            },
            "dispOnSections": {
                "type": "boolean",
                "description": "Whether the level line of the story appears on sections and elevations."
            }
        },
        "additionalProperties": false,
        "required": [
            "storyIndex"
        ]
    })";
}

GS::Optional<GS::UniString> ModifyStoryCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "story": {
                "$ref": "#/StoryParameters",
                "description": "The modified story, as GetStories reports it after the change."
            }
        },
        "additionalProperties": false,
        "required": [
            "story"
        ]
    })";
}

GS::ObjectState ModifyStoryCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    short storyIndex = 0;
    if (!parameters.Get ("storyIndex", storyIndex)) {
        return CreateErrorResponse (APIERR_BADPARS, "storyIndex is required.");
    }

    GS::UniString name;
    const bool hasName = parameters.Get ("name", name);
    double level = 0.0;
    const bool hasLevel = parameters.Get ("level", level);
    double height = 0.0;
    const bool hasHeight = parameters.Get ("height", height);
    bool dispOnSections = false;
    const bool hasDispOnSections = parameters.Get ("dispOnSections", dispOnSections);

    if (!hasName && !hasLevel && !hasHeight && !hasDispOnSections) {
        return CreateErrorResponse (APIERR_BADPARS, "Give at least one of name, level, height and dispOnSections.");
    }
    if (hasHeight && height <= 0.0) {
        return CreateErrorResponse (APIERR_BADPARS, "height must be greater than zero.");
    }

    API_StoryInfo storyInfo = {};
    GSErrCode err = ACAPI_ProjectSetting_GetStorySettings (&storyInfo);
    const GS::OnExit disposeStoryInfo ([&] () {
        BMKillHandle (reinterpret_cast<GSHandle *> (&storyInfo.data));
    });
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrive stories info.");
    }

    if (storyIndex < storyInfo.firstStory || storyIndex > storyInfo.lastStory) {
        return CreateErrorResponse (APIERR_BADINDEX, "storyIndex is out of range; see GetStories for the valid story indices.");
    }

    // Copied out of the handle, which every refresh disposes (see StorySnapshot).
    GS::Array<StorySnapshot> before;
    TakeStorySnapshot (storyInfo, before);
    const GS::USize storyCount = static_cast<GS::USize> (storyInfo.lastStory - storyInfo.firstStory + 1);
    if (before.GetSize () != storyCount) {
        return CreateErrorResponse (APIERR_GENERAL, "Failed to read the story structure.");
    }

    const GS::UIndex position = static_cast<GS::UIndex> (storyIndex - storyInfo.firstStory);
    const bool isTopStory = position + 1 == storyCount;
    const double oldLevel = before[position].level;

    // Where the story ends now: the level of the story above, or for the top story that of the
    // virtual story Archicad keeps above it (see CreateStoryParametersObjectState).
    const GS::USize recordCount = static_cast<GS::USize> (BMGetHandleSize ((GSHandle) storyInfo.data) / sizeof (API_StoryType));
    const bool hasOldTop = position + 1 < recordCount;
    const double oldTop = hasOldTop ? (*storyInfo.data)[position + 1].level : 0.0;

    const double targetLevel = hasLevel ? level : oldLevel;
    if (hasLevel && position > 0 && targetLevel <= before[position - 1].level + StoryLevelTolerance) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf (
            "level must be above the level of the story below (%.4f).", before[position - 1].level));
    }
    if (hasLevel && !hasHeight && !isTopStory && targetLevel >= before[position + 1].level - StoryLevelTolerance) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf (
            "level must be below the level of the story above (%.4f), unless height is given too.", before[position + 1].level));
    }

    // How far the stories above this one move: with the top of this story when height is given.
    const double aboveShift = (hasHeight && !isTopStory) ? targetLevel + height - before[position + 1].level : 0.0;

    // Archicad refuses every story settings change (rename, level line display, going to a
    // story) while another window than the floor plan is in front, for example a worksheet or
    // a layout (#3434). The floor plan window is brought to the front for the changes, and the
    // window and database that were current are put back afterwards. This is declared before
    // the active story is moved below, so the story is restored first, while the floor plan is
    // still in front.
    API_WindowInfo previousWindow = {};
    API_DatabaseInfo previousDatabase = {};
    bool windowSwitched = false;
    if (ACAPI_Window_GetCurrentWindow (&previousWindow) == NoError && previousWindow.typeID != APIWind_FloorPlanID) {
        if (ACAPI_Database_GetCurrentDatabase (&previousDatabase) != NoError) {
            return CreateErrorResponse (APIERR_BADDATABASE, "Failed to read the current database before switching to the floor plan.");
        }
        API_WindowInfo floorPlanWindow = {};
        floorPlanWindow.typeID = APIWind_FloorPlanID;
        if (ACAPI_Window_GetDatabaseInfo (&floorPlanWindow) == NoError) {
            ACAPI_Database_ChangeCurrentDatabase (&floorPlanWindow);
        }
        err = ACAPI_Window_ChangeWindow (&floorPlanWindow);
        if (err != NoError) {
            ACAPI_Database_ChangeCurrentDatabase (&previousDatabase);
            return CreateErrorResponse (err, "Archicad changes stories only while the floor plan window is in front, and failed to switch to it; activate the floor plan first (see ChangeWindow).");
        }
        windowSwitched = true;
    }
    const GS::OnExit restoreWindow ([&] () {
        if (windowSwitched) {
            API_WindowInfo windowInfo = previousWindow;
            ACAPI_Window_ChangeWindow (&windowInfo);
            ACAPI_Database_ChangeCurrentDatabase (&previousDatabase);
        }
    });

    // Neither renaming a story nor changing its level line display moves any story.
    if (hasDispOnSections && before[position].dispOnSections != dispOnSections) {
        API_StoryCmdType storyCmd = {};
        storyCmd.action         = APIStory_SetDispOnSections;
        storyCmd.index          = storyIndex;
        storyCmd.dispOnSections = dispOnSections;
        err = ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to modify dispOnSections.");
        }
    }

    if (hasName && before[position].name != name) {
        API_StoryCmdType storyCmd = {};
        storyCmd.action = APIStory_Rename;
        storyCmd.index  = storyIndex;
        GS::ucscpy (storyCmd.uName, name.ToUStr (0, GS::Min (name.GetLength (), (USize) GS::ArraySize (storyCmd.uName) - 1)).Get ());
        err = ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to rename the story.");
        }
    }

    const bool levelGoesUp   = targetLevel >= oldLevel + StoryLevelTolerance;
    const bool levelGoesDown = targetLevel <= oldLevel - StoryLevelTolerance;

    if (levelGoesUp || levelGoesDown || hasHeight) {
        // The story is made the active one, as Archicad's own example does for APIStory_SetHeight
        // (on which side of the boundary SetHeight moves depends on the active story, see
        // SetStoriesCommand), and the previously active story is restored afterwards.
        const short originalActStory = storyInfo.actStory;
        bool actStoryMoved = false;
        const GS::OnExit restoreActStory ([&] () {
            if (actStoryMoved) {
                API_StoryCmdType storyCmd = {};
                storyCmd.action = APIStory_GoTo;
                storyCmd.index  = originalActStory;
                ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
            }
        });

        API_StoryCmdType goToCmd = {};
        goToCmd.action = APIStory_GoTo;
        goToCmd.index  = storyIndex;
        err = ACAPI_ProjectSetting_ChangeStorySettings (&goToCmd);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to make the story active to change its level or height.");
        }
        actStoryMoved = storyIndex != originalActStory;

        // APIStory_SetElevation moves this story and nothing else, APIStory_SetHeight moves every
        // story above it with its top. A story never crosses a neighbour: when it goes up and
        // height is given, the stories above are moved up first, to where they end up.
        const auto setElevation = [&] () -> GSErrCode {
            API_StoryCmdType storyCmd = {};
            storyCmd.action    = APIStory_SetElevation;
            storyCmd.index     = storyIndex;
            storyCmd.elevation = targetLevel;
            return ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
        };
        const auto setHeight = [&] (const double newHeight) -> GSErrCode {
            API_StoryCmdType storyCmd = {};
            storyCmd.action = APIStory_SetHeight;
            storyCmd.index  = storyIndex;
            storyCmd.height = newHeight;
            return ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
        };

        // The height is only left alone when the level stays and the height is already right.
        const bool heightAlreadySet = !levelGoesUp && !levelGoesDown && hasOldTop && std::abs ((oldTop - oldLevel) - height) < StoryLevelTolerance;

        if (levelGoesUp && hasHeight && !isTopStory) {
            err = setHeight (targetLevel + height - oldLevel);
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to change the story height.");
            }
            err = setElevation ();
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to change the story level.");
            }
        } else {
            if (levelGoesUp || levelGoesDown) {
                err = setElevation ();
                if (err != NoError) {
                    return CreateErrorResponse (err, "Failed to change the story level.");
                }
            }
            if (hasHeight && !heightAlreadySet) {
                err = setHeight (height);
                if (err != NoError) {
                    return CreateErrorResponse (err, "Failed to change the story height.");
                }
            }
        }
    }

    err = RefreshStoryInfo (storyInfo);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to retrive stories info.");
    }

    GS::Array<StorySnapshot> after;
    TakeStorySnapshot (storyInfo, after);
    if (after.GetSize () != storyCount || static_cast<GS::USize> (storyInfo.lastStory - storyInfo.firstStory + 1) != storyCount) {
        return CreateErrorResponse (APIERR_GENERAL, "The story structure changed unexpectedly.");
    }

    // A structure which silently ended up somewhere else than requested is worse than an error,
    // so every level is checked: the stories below stay, this one is on its level, the ones above
    // moved by aboveShift. The changes made are undoable in Archicad (Edit > Undo).
    for (GS::UIndex i = 0; i < storyCount; ++i) {
        const double expectedLevel = i < position ? before[i].level : (i == position ? targetLevel : before[i].level + aboveShift);
        if (std::abs (after[i].level - expectedLevel) >= StoryLevelTolerance) {
            return CreateErrorResponse (APIERR_GENERAL, GS::UniString::Printf (
                "Failed to modify the story: story %d is at level %.4f instead of %.4f.",
                static_cast<int> (after[i].index), after[i].level, expectedLevel));
        }
    }
    if (hasHeight) {
        const GS::USize newRecordCount = static_cast<GS::USize> (BMGetHandleSize ((GSHandle) storyInfo.data) / sizeof (API_StoryType));
        if (position + 1 < newRecordCount) {
            const double newHeight = (*storyInfo.data)[position + 1].level - (*storyInfo.data)[position].level;
            if (std::abs (newHeight - height) >= StoryLevelTolerance) {
                return CreateErrorResponse (APIERR_GENERAL, GS::UniString::Printf (
                    "Failed to set the height of the story: requested %.4f, got %.4f.", height, newHeight));
            }
        }
    }

    GS::ObjectState response;
    response.Add ("story", CreateStoryParametersObjectState (storyInfo, static_cast<short> (position)));
    return response;
}

OpenProjectCommand::OpenProjectCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String OpenProjectCommand::GetName () const
{
    return "OpenProject";
}

GS::Optional<GS::UniString> OpenProjectCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "projectFilePath": {
                "type": "string",
                "description": "The target project file to open, a .pln or a .pla. A .pla is opened with the library parts inside the archive. While it opens, Archicad's dialogs are closed with their default button, as with SetDialogAutoClose, so nobody has to answer them. Tested in Archicad 30 on Windows."
            }
        },
        "additionalProperties": false,
        "required": [
            "projectFilePath"
        ]
    })";
}

GS::Optional<GS::UniString> OpenProjectCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState OpenProjectCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString projectFilePath;
    if (!parameters.Get ("projectFilePath", projectFilePath)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "projectFilePath parameter is missing");
    }

    IO::Location projectLocation (projectFilePath);
    IO::Name lastLocalName;
    if (projectLocation.GetLastLocalName (&lastLocalName) != NoError) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "projectFilePath parameter is invalid");
    }

    const GS::UniString extension = lastLocalName.GetExtension ();
    API_FileOpenPars openPars = {};
    if (extension.Compare ("pln", CaseInsensitive) == GS::UniString::Equal) {
        openPars.fileTypeID = APIFType_PlanFile;
    } else if (extension.Compare ("pla", CaseInsensitive) == GS::UniString::Equal) {
        openPars.fileTypeID = APIFType_A_PlanFile;
    } else {
        return CreateFailedExecutionResult (APIERR_BADPARS, "projectFilePath parameter is invalid, the extension must be pln or pla");
    }

    openPars.libGiven = false;
    openPars.useStoredLib = true;
#ifndef ServerMainVers_2900
    openPars.enableSaveAlert = false;
#endif
    openPars.file = &projectLocation;

    // Archicad can ask in a dialog what to do with the library parts of an archive, which nobody answers
    // when a script runs. In Archicad 30 on Windows it does so with useStoredLib false, or with libGiven
    // and an archiveLib, but not with useStoredLib true. Should it ask all the same, the auto close answers
    // with the default: read the library parts from the archive.
    const bool turnAutoCloseOn = openPars.fileTypeID == APIFType_A_PlanFile && !DGIsAutoCloseEnabled ();
    if (turnAutoCloseOn) {
        DGEnableAutoClose ();
    }
    const GSErrCode err = ACAPI_ProjectOperation_Open (&openPars);
    if (turnAutoCloseOn) {
        DGDisableAutoClose ();
    }
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to open the given project");
    }

    return CreateSuccessfulExecutionResult ();
}

NewProjectCommand::NewProjectCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String NewProjectCommand::GetName () const
{
    return "NewProject";
}

GS::Optional<GS::UniString> NewProjectCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "newAndReset": {
                "type": "boolean",
                "description": "Optional. Also reset the working environment to the template's, as File > New > New and Reset All does, instead of keeping the current one as File > New does. Defaults to false."
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> NewProjectCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

// Like OpenProject, this runs outside an undoable command: the new project replaces the
// open one, whose unsaved changes are discarded without a save alert. The API takes no
// template: the new project uses the template set in Archicad's New Project settings.
GS::ObjectState NewProjectCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    bool newAndReset = false;
    parameters.Get ("newAndReset", newAndReset);

    API_NewProjectPars newProjectPars = {};
    newProjectPars.newAndReset = newAndReset;
#ifndef ServerMainVers_2900
    newProjectPars.enableSaveAlert = false;
#endif

    const GSErrCode err = ACAPI_ProjectOperation_NewProject (&newProjectPars);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to start a new project. Archicad might have refused the command, for example while a dialog is open or in a Teamwork project.");
    }

    return CreateSuccessfulExecutionResult ();
}

CloseProjectCommand::CloseProjectCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String CloseProjectCommand::GetName () const
{
    return "CloseProject";
}

GS::Optional<GS::UniString> CloseProjectCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

// What tells the open project apart from another one: whether it is saved or Teamwork, its file
// (or server location) and the modification stamp of its database.
struct OpenProjectIdentity {
    bool          untitled = false;
    bool          teamwork = false;
    GS::UniString location;
    UInt64        modiStamp = 0;

    explicit OpenProjectIdentity (const API_ProjectInfo& projectInfo) :
        untitled (projectInfo.untitled),
        teamwork (projectInfo.teamwork),
        modiStamp (projectInfo.modiStamp)
    {
        const IO::Location* projectLocation = projectInfo.teamwork ? projectInfo.location_team : projectInfo.location;
        if (!projectInfo.untitled && projectLocation != nullptr) {
            location = projectLocation->ToDisplayText ();
        }
    }

    bool IsSameAs (const OpenProjectIdentity& other) const
    {
        return untitled == other.untitled && teamwork == other.teamwork && location == other.location && modiStamp == other.modiStamp;
    }
};

// ACAPI_ProjectOperation_Close can answer NoError and leave the project open (#2798, Archicad 29
// on macOS: Archicad keeps its last open project), so the project is read again afterwards and
// the command only succeeds when the project it found before is no longer the open one.
GS::ObjectState CloseProjectCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    GS::Optional<OpenProjectIdentity> projectBefore;
    {
        API_ProjectInfo projectInfo = {};
        if (ACAPI_ProjectOperation_Project (&projectInfo) == NoError) {
            projectBefore = OpenProjectIdentity (projectInfo);
        }
    }

    const GSErrCode err = ACAPI_ProjectOperation_Close ();

    // Archicad 26 on Windows answers an error instead of NoError for its last open project and keeps
    // it open (#2808, #4322; no other close exists in its API), so the project is read again in both
    // cases; the error code stays the one each case had.
    if (projectBefore.HasValue ()) {
        API_ProjectInfo projectInfo = {};
        if (ACAPI_ProjectOperation_Project (&projectInfo) == NoError && OpenProjectIdentity (projectInfo).IsSameAs (*projectBefore)) {
            return CreateFailedExecutionResult (err != NoError ? APIERR_COMMANDFAILED : APIERR_REFUSEDCMD, "Archicad did not close the project: it is still open. Archicad keeps its last open project open; use OpenProject or NewProject to replace it, or QuitArchicad to quit.");
        }
    }

    if (err != NoError) {
        return CreateFailedExecutionResult (APIERR_COMMANDFAILED, "Failed to close the project. There might be none currently open.");
    }
    return CreateSuccessfulExecutionResult ();
}

SaveProjectCommand::SaveProjectCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String SaveProjectCommand::GetName () const
{
    return "SaveProject";
}

GS::Optional<GS::UniString> SaveProjectCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "projectPath": {
                "type": "string",
                "description": "Optional. Full path of a .pln file to save the project to, as File > Save As does: the open project then refers to that file. This saves an untitled project, or one opened from an older Archicad version, which cannot be saved in place. An existing file at the path is overwritten, unless overwrite is false. When omitted, or when it is the project's own file, the project is saved in place, which keeps the refusal of a project opened read-only. A save in place of a project opened from an older Archicad version shows Archicad's alert that the file will no longer open in earlier versions, and the command waits until someone answers it (Cancel answers APIERR_READONLY); the API cannot tell such a project apart beforehand, so save it to a new path the first time, after which saves in place work without the alert."
            },
            "overwrite": {
                "type": "boolean",
                "description": "Optional, true by default. Only together with projectPath: false refuses to save when a file already exists at projectPath, the project's own file included, and writes nothing."
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> SaveProjectCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

// Whether the location is the file of the open project (a solo project saved before). The paths
// are compared as text without case, as for the hotlink sources below, so a path that differs from
// the project's own only in case still counts as its own file.
static bool IsFileOfOpenProject (const IO::Location& location)
{
    API_ProjectInfo projectInfo = {};
    if (ACAPI_ProjectOperation_Project (&projectInfo) != NoError) {
        return false;
    }
    return !projectInfo.untitled && projectInfo.location != nullptr &&
        projectInfo.location->ToDisplayText ().Compare (location.ToDisplayText (), CaseInsensitive) == GS::UniString::Equal;
}

GSErrCode SaveOpenProjectInPlace ()
{
    // The parameterless save acts on the current window - "saves the content of
    // the current window", ACAPI_Automate.h - so from a 3D, section or other
    // non-plan window it tries to save that window's content, which has no file
    // of its own, and answers APIERR_READONLY (#681). So the Floor Plan window
    // is activated around the save and the previous window restored afterwards.
    //
    // Two shortcuts were measured on Archicad 29 and rejected. Switching only
    // the current database leaves the save failing exactly as before. Saving
    // as a plan file to the project's own location does work from the 3D
    // window, but it also overwrites a project that Archicad opened read-only
    // (a stale lock, another user editing it), where File > Save refuses -
    // and API_ProjectInfo has no read-only flag to check first. The plain save
    // keeps every one of those refusals, so it is the one to use.
    API_WindowInfo previousWindow = {};
    bool windowSwitched = false;
    if (ACAPI_Window_GetCurrentWindow (&previousWindow) == NoError &&
        previousWindow.typeID != APIWind_FloorPlanID) {
        API_WindowInfo floorPlanWindow = {};
        floorPlanWindow.typeID = APIWind_FloorPlanID;
        windowSwitched = ACAPI_Window_ChangeWindow (&floorPlanWindow) == NoError;
    }
    const GS::OnExit restoreWindow ([&] () {
        if (windowSwitched) {
            ACAPI_Window_ChangeWindow (&previousWindow);
        }
    });

    return ACAPI_ProjectOperation_Save ();
}

// Why a save in place failed, from the errors ACAPI_ProjectOperation_Save documents. The message
// names the code too, because some clients show only an error's message.
static GS::UniString DescribeSaveInPlaceFailure (GSErrCode err)
{
    switch (err) {
        case APIERR_READONLY:
            return "Failed to save the project (APIERR_READONLY): it is open read-only (from an archive, or a file that is locked or open elsewhere) or has never been saved, or it was opened from an older Archicad version and Archicad's alert about saving it in the new version was cancelled; save it to a new file with projectPath. A save from another window than the Floor Plan also fails this way when the Floor Plan window could not be activated.";
        case APIERR_REFUSEDCMD:
            return "Failed to save the project (APIERR_REFUSEDCMD): Archicad refused the command, as it does while another add-on command or an unfinished input such as a selection rectangle is running. Try again when Archicad is idle.";
        default:
            return GS::UniString::Printf ("Failed to save the project (error code %d).", err);
    }
}

GS::ObjectState SaveProjectCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString projectPath;
    if (parameters.Get ("projectPath", projectPath) && !projectPath.IsEmpty ()) {
        IO::Location fileLoc (projectPath);
        const GS::UniString overwriteRefusal = GetOverwriteRefusal (parameters, fileLoc);
        if (!overwriteRefusal.IsEmpty ()) {
            return CreateFailedExecutionResult (APIERR_BADPARS, overwriteRefusal);
        }
        // The project's own file takes the plain save below: a Save As to its own location would
        // also overwrite a project that Archicad opened read-only, which the plain save refuses.
        if (!IsFileOfOpenProject (fileLoc)) {
            API_FileSavePars fsp = {};
            fsp.fileTypeID = APIFType_PlanFile;
            fsp.file = &fileLoc;
            GSErrCode err = ACAPI_ProjectOperation_Save (&fsp);
            if (err != NoError) {
                return CreateFailedExecutionResult (err, GS::UniString::Printf ("Failed to save the project to the given path (error code %d).", err));
            }
            return CreateSuccessfulExecutionResult ();
        }
    } else {
        bool overwrite = true;
        if (parameters.Get ("overwrite", overwrite) && !overwrite) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "overwrite false needs projectPath: a save in place always overwrites the project's own file, nothing was written.");
        }
    }

    const GSErrCode err = SaveOpenProjectInPlace ();
    if (err != NoError) {
        return CreateFailedExecutionResult (err, DescribeSaveInPlaceFailure (err));
    }
    return CreateSuccessfulExecutionResult ();
}

SaveAsModuleFileCommand::SaveAsModuleFileCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SaveAsModuleFileCommand::GetName () const
{
    return "SaveAsModuleFile";
}

GS::Optional<GS::UniString> SaveAsModuleFileCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "moduleFilePath": {
                "type": "string",
                "description": "Absolute path of the .mod file to write. An existing file is overwritten, unless overwrite is false. The current window must be a floor plan, section, elevation or detail, or the 3D window, from which the floor plan is used (the front window stays as it is)."
            },
            "overwrite": {
                "type": "boolean",
                "description": "Optional, true by default. false refuses to save when a file already exists at moduleFilePath, and writes nothing."
            },
            "elements": {
                "$ref": "#/Elements",
                "description": "Optional. The elements that go into the module; omitted, the current selection does, as Save Selection as Module would. Pass GetAllElements for the whole project. Archicad 25 and 26 support the selection form only."
            }
        },
        "additionalProperties": false,
        "required": [
            "moduleFilePath"
        ]
    })";
}

GS::Optional<GS::UniString> SaveAsModuleFileCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState SaveAsModuleFileCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString moduleFilePath;
    if (!parameters.Get ("moduleFilePath", moduleFilePath) || moduleFilePath.IsEmpty ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "moduleFilePath is missing.");
    }
    IO::Location location (moduleFilePath);

    GS::Array<GS::ObjectState> elements;
    const bool listGiven = parameters.Get ("elements", elements);
    GS::Array<API_Elem_Head> heads;
    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            continue;
        }
        API_Elem_Head head = {};
        head.guid = GetGuidFromObjectState (*elementId);
        heads.Push (head);
    }
    if (listGiven && heads.IsEmpty ()) {
        // A given-but-empty list must not fall back to whatever is selected.
        return CreateFailedExecutionResult (APIERR_BADPARS, "elements was given but holds no item with an elementId; omit the parameter to export the current selection.");
    }

#ifndef ServerMainVers_2700
    if (!heads.IsEmpty ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "An element list needs Archicad 27 or later; on 25 and 26 select the elements and omit the list.");
    }
#endif
    const GS::UniString overwriteRefusal = GetOverwriteRefusal (parameters, location);
    if (!overwriteRefusal.IsEmpty ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, overwriteRefusal);
    }
    // ACAPI_ProjectOperation_SaveAsModuleFile needs the current database to be a floor plan, section,
    // elevation or detail (APIERR_BADDATABASE otherwise, ACAPI_Automate.h). The 3D window shows the
    // floor plan's model, but its database is the 3D model's: with the 3D window in front the save
    // answered APIERR_BADDATABASE (AC30 INT, merge_file after the 3D window checks). So there the
    // floor plan database is made current for the save (not the front window) and put back.
    API_DatabaseInfo currentDatabase = {};
    const bool hasCurrentDatabase = ACAPI_Database_GetCurrentDatabase (&currentDatabase) == NoError;
    API_DatabaseInfo previousDatabase = {};
    bool switched = false;
    if (hasCurrentDatabase && currentDatabase.typeID == APIWind_3DModelID) {
        const GSErrCode switchErr = SwitchCurrentDatabaseToFloorPlan (previousDatabase, switched);
        if (switchErr != NoError) {
            return CreateFailedExecutionResult (switchErr, "Failed to save the module file: the 3D window is in front, and the floor plan, which Archicad saves a module from, could not be made the current database. Nothing was written.");
        }
    }
    const GSErrCode err = ACAPI_ProjectOperation_SaveAsModuleFile (&location, heads.IsEmpty () ? nullptr : &heads);
    if (switched) {
        const GSErrCode backErr = ACAPI_Database_ChangeCurrentDatabase (&previousDatabase);
        if (backErr != NoError) {
            return CreateFailedExecutionResult (backErr, GS::UniString (err == NoError ? "The module file was saved" : "The module file was not saved") +
                GS::UniString::Printf (", but the 3D model's database could not be made current again after the save from the floor plan (error code %d): the floor plan is the current database now.", static_cast<int> (backErr)));
        }
    }
    if (err == APIERR_BADDATABASE) {
        return CreateFailedExecutionResult (err, "Failed to save the module file: Archicad saves a module only from a floor plan, section, elevation or detail, and the current window is none of these. Change to one of them (ChangeWindow), or use the 3D window, from which the floor plan is used.");
    }
    if (err == APIERR_BADINDEX) {
        return CreateFailedExecutionResult (err, "Failed to save the module file: no element to save (none of the given elements, or nothing selected).");
    }
    if (err != NoError) {
        return CreateFailedExecutionResult (err, GS::UniString::Printf ("Failed to save the module file (error code %d): the file cannot be written, or Archicad refused the save.", static_cast<int> (err)));
    }
    return CreateSuccessfulExecutionResult ();
}

SaveProjectAsArchiveCommand::SaveProjectAsArchiveCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SaveProjectAsArchiveCommand::GetName () const
{
    return "SaveProjectAsArchive";
}

GS::Optional<GS::UniString> SaveProjectAsArchiveCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "archiveFilePath": {
                "type": "string",
                "description": "Absolute path of the .pla archive to write. An existing file is overwritten, unless overwrite is false. A Teamwork project stays open as the shared project (tried in Archicad 27); whether a solo project switches to the archive, as Save As does, is not checked."
            },
            "overwrite": {
                "type": "boolean",
                "description": "Optional, true by default. false refuses to save when a file already exists at archiveFilePath, and writes nothing."
            },
            "includeLibraryParts": {
                "type": "boolean",
                "description": "Optional, true by default. Whether the full library goes into the archive, which makes the archive usable as a linked library of another project. With false the archive is much smaller, and in Archicad 27 it still held every library part placed in the project."
            },
            "includeProperties": {
                "type": "boolean",
                "description": "Optional, true by default. Whether the properties go into the archive."
            },
            "includeTextures": {
                "type": "boolean",
                "description": "Optional, false by default. Whether the linked textures go into the archive."
            },
            "includeBackgroundPicture": {
                "type": "boolean",
                "description": "Optional, false by default. Whether the background picture goes into the archive."
            }
        },
        "additionalProperties": false,
        "required": [
            "archiveFilePath"
        ]
    })";
}

GS::Optional<GS::UniString> SaveProjectAsArchiveCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState SaveProjectAsArchiveCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString archiveFilePath;
    if (!parameters.Get ("archiveFilePath", archiveFilePath) || archiveFilePath.IsEmpty ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "archiveFilePath is missing.");
    }
    IO::Location location (archiveFilePath);

    bool includeLibraryParts = true;
    bool includeProperties = true;
    bool includeTextures = false;
    bool includeBackgroundPicture = false;
    parameters.Get ("includeLibraryParts", includeLibraryParts);
    parameters.Get ("includeProperties", includeProperties);
    parameters.Get ("includeTextures", includeTextures);
    parameters.Get ("includeBackgroundPicture", includeBackgroundPicture);

    const GS::UniString overwriteRefusal = GetOverwriteRefusal (parameters, location);
    if (!overwriteRefusal.IsEmpty ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, overwriteRefusal);
    }

    API_FileSavePars fileSavePars = {};
    fileSavePars.fileTypeID = APIFType_A_PlanFile;
    fileSavePars.file = &location;

    API_SavePars_Archive savePars = {};
    savePars.picturesInTIFF = false;
    savePars.texturesOn = includeTextures;
    savePars.backgroundPictOn = includeBackgroundPicture;
    savePars.propertiesOn = includeProperties;
    savePars.libraryPartsOn = includeLibraryParts;

    const GSErrCode err = ACAPI_ProjectOperation_Save (&fileSavePars, &savePars);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to save the project as an archive: no project is open, or the file cannot be written.");
    }
    return CreateSuccessfulExecutionResult ();
}

SaveCurrentWindowAsImageCommand::SaveCurrentWindowAsImageCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SaveCurrentWindowAsImageCommand::GetName () const
{
    return "SaveCurrentWindowAsImage";
}

GS::Optional<GS::UniString> SaveCurrentWindowAsImageCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "imageFilePath": {
                "type": "string",
                "description": "Absolute path of the image file to write. An existing file is overwritten, unless overwrite is false."
            },
            "overwrite": {
                "type": "boolean",
                "description": "Optional, true by default. false refuses to save when a file already exists at imageFilePath, and writes nothing."
            },
            "format": {
                "$ref": "#/ImageFormat",
                "description": "Optional. When omitted, inferred from the extension of imageFilePath (.png, .jpg or .jpeg, .bmp, .tif or .tiff, .gif)."
            },
            "colorDepth": {
                "$ref": "#/ImageColorDepth",
                "description": "Optional, trueColor by default."
            },
            "dithered": {
                "type": "boolean",
                "description": "Optional, false by default. Whether the image is dithered when its color depth drops colors."
            },
            "entireDrawing": {
                "type": "boolean",
                "description": "Optional, false by default. Whether the image covers the entire drawing of a 2D window instead of its current zoom, as the Entire Drawing option of the Save as picture dialog does. With width, height or resolution the image of a 2D window always covers the entire drawing, so false is refused with them."
            },
            "width": {
                "type": "integer",
                "description": "Optional. The width of the image in pixels. For a 2D window give one of width, height and resolution: the image shows the entire drawing with a margin around it, in the proportions of the window, so the other side follows. For the 3D window give width and height together. A 2D window gives at most 4000 pixels on the longer side, the 3D window at most 100 million pixels.",
                "minimum": 16,
                "maximum": 32767
            },
            "height": {
                "type": "integer",
                "description": "Optional. The height of the image in pixels, see width.",
                "minimum": 16,
                "maximum": 32767
            },
            "resolution": {
                "type": "integer",
                "description": "Optional, 2D windows only. The resolution of the image in dots per inch on paper, at the drawing scale of the window: at 100, the 420 mm of an A3 layout are 1654 pixels, and the margin comes on top. The longer side of the image cannot be more than 4000 pixels.",
                "minimum": 1,
                "maximum": 2400
            }
        },
        "additionalProperties": false,
        "required": [
            "imageFilePath"
        ]
    })";
}

GS::Optional<GS::UniString> SaveCurrentWindowAsImageCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "imageFilePath": {
                "type": "string",
                "description": "The path of the written image file."
            },
            "width": {
                "type": "integer",
                "description": "The width of the written image in pixels, read from the file."
            },
            "height": {
                "type": "integer",
                "description": "The height of the written image in pixels, read from the file."
            },
            "zoom": {
                "$ref": "#/Zoom",
                "description": "The zoom of the window the image shows, as GetView2DTransformations reports it. An image of the entire drawing (entireDrawing, width, height or resolution) shows more than this box. Absent for the 3D window."
            },
            "rotation": {
                "type": "number",
                "description": "The orientation of the window in radian, as GetView2DTransformations reports it. Absent for the 3D window."
            }
        },
        "additionalProperties": false,
        "required": [
            "imageFilePath"
        ]
    })";
}

bool ParseImageFileType (const GS::UniString& format, API_FTypeID& fileTypeID)
{
    if (format == "png") {
        fileTypeID = APIFType_PNGFile;
    } else if (format == "jpg") {
        fileTypeID = APIFType_JPEGFile;
    } else if (format == "bmp") {
        fileTypeID = APIFType_BMPFile;
    } else if (format == "tiff") {
        fileTypeID = APIFType_TIFFFile;
    } else if (format == "gif") {
        fileTypeID = APIFType_GIFFile;
    } else {
        return false;
    }
    return true;
}

bool ParseImageFileTypeFromExtension (const GS::UniString& imageFilePath, API_FTypeID& fileTypeID)
{
    const UIndex dotIndex = imageFilePath.FindLast (GS::UniChar ('.'));
    if (dotIndex == MaxUIndex) {
        return false;
    }
    GS::UniString extension (imageFilePath.GetSubstring (dotIndex + 1, imageFilePath.GetLength () - dotIndex - 1));
    extension.SetToLowerCase ();
    if (extension == "jpeg") {
        extension = "jpg";
    } else if (extension == "tif") {
        extension = "tiff";
    }
    return ParseImageFileType (extension, fileTypeID);
}

// The true color depths are platform-specific enumerators of API_ColorDepthID.
#if defined (macintosh)
static const API_ColorDepthID TrueColorDepth = APIColorDepth_MiC;            // Millions of Colors
static const API_ColorDepthID TrueColorWithAlphaDepth = APIColorDepth_MiCP;  // Millions of Colors+
#else
static const API_ColorDepthID TrueColorDepth = APIColorDepth_TC24;           // True Color - 24 bit
static const API_ColorDepthID TrueColorWithAlphaDepth = APIColorDepth_TC32;  // True Color - 32 bit
#endif

static bool ParseColorDepth (const GS::UniString& colorDepth, API_ColorDepthID& colorDepthID)
{
    if (colorDepth == "blackAndWhite") {
        colorDepthID = APIColorDepth_BW;
    } else if (colorDepth == "16Colors") {
        colorDepthID = APIColorDepth_16C;
    } else if (colorDepth == "256Colors") {
        colorDepthID = APIColorDepth_256C;
    } else if (colorDepth == "16Grays") {
        colorDepthID = APIColorDepth_16G;
    } else if (colorDepth == "256Grays") {
        colorDepthID = APIColorDepth_256G;
    } else if (colorDepth == "trueColor") {
        colorDepthID = TrueColorDepth;
    } else if (colorDepth == "trueColorWithAlpha") {
        colorDepthID = TrueColorWithAlphaDepth;
    } else {
        return false;
    }
    return true;
}

// Archicad makes the picture of an entire drawing at most this large on its longer side: beyond
// it the picture gets smaller than the zoom asks for, without an error.
static constexpr double MaxDrawingImageSide = 4000.0;
// A picture of the 3D window takes 4 bytes a pixel while Archicad draws it.
static constexpr double Max3DImagePixels = 100.0e6;

struct ImageSize {
    double width = 0.0;
    double height = 0.0;

    double LongerSide () const { return std::max (width, height); }
};

static bool GetImageFileSize (const IO::Location& location, ImageSize& size)
{
    IO::File file (location, IO::File::OnNotFound::Fail);
    if (file.GetStatus () != NoError || file.Open (IO::File::ReadMode) != NoError) {
        return false;
    }
    UInt64 length = 0;
    GS::Array<char> bytes;
    USize read = 0;
    bool ok = file.GetDataLength (&length) == NoError && length > 0 && length <= 0x7FFFFFFF;
    if (ok) {
        bytes.SetSize (static_cast<USize> (length));
        ok = file.ReadBin (bytes.GetContent (), static_cast<USize> (length), &read) == NoError && read == static_cast<USize> (length);
    }
    file.Close ();

    PictureFileFormat format = PictureFileFormat::Unknown;
    UInt32 width = 0;
    UInt32 height = 0;
    if (!ok || !GetPictureFileInfo (reinterpret_cast<const unsigned char*> (bytes.GetContent ()), length, format, width, height) || width == 0 || height == 0) {
        return false;
    }
    size.width = width;
    size.height = height;
    return true;
}

static GSErrCode SaveWindowPicture (const IO::Location& location, API_FTypeID fileTypeID, API_SavePars_Picture savePars)
{
    IO::Location fileLocation (location);
    API_FileSavePars fileSavePars = {};
    fileSavePars.fileTypeID = fileTypeID;
    fileSavePars.file = &fileLocation;
    return ACAPI_ProjectOperation_Save (&fileSavePars, &savePars);
}

// The size in pixels of the picture the 2D window in front gives at its current zoom, learned from
// a temporary file: the size of the window with crop, of the entire drawing without.
static GSErrCode MeasureWindowPicture (bool crop, ImageSize& size)
{
    IO::Location location;
    GSErrCode err = IO::fileSystem.GetSpecialLocation (IO::FileSystem::TemporaryFolder, &location);
    if (err != NoError) {
        return err;
    }
    location.AppendToLocal (IO::Name ("TapirWindowImage_" + GS::Guid (GS::Guid::GenerateGuid).ToUniString () + ".png"));

    API_SavePars_Picture savePars = {};
    savePars.colorDepth = TrueColorDepth;
    savePars.view2D = true;
    savePars.crop = crop;
    err = SaveWindowPicture (location, APIFType_PNGFile, savePars);
    if (err == NoError && !GetImageFileSize (location, size)) {
        err = APIERR_GENERAL;
    }
    bool exists = false;
    if (IO::fileSystem.Contains (location, &exists) == NoError && exists) {
        IO::fileSystem.Delete (location);
    }
    return err;
}

struct RequestedImageSize {
    Int32 width = 0;        // 0: not given
    Int32 height = 0;
    Int32 resolution = 0;

    bool IsGiven () const { return width > 0 || height > 0 || resolution > 0; }
};

static GS::Optional<GS::ObjectState> CheckWrittenImageSize (const IO::Location& location, const RequestedImageSize& requested, const ImageSize& expected)
{
    ImageSize written;
    if (!GetImageFileSize (location, written)) {
        return CreateErrorResponse (APIERR_GENERAL, "The image was saved, but its size could not be read back.");
    }
    // A side that was not given follows from the drawing, whose edges fall between two pixels.
    const auto isAsExpected = [] (Int32 requestedSide, double writtenSide, double expectedSide) {
        return requestedSide > 0 ? writtenSide == requestedSide : std::fabs (writtenSide - expectedSide) <= 2.0 + 0.02 * expectedSide;
    };
    if (!isAsExpected (requested.width, written.width, expected.width) || !isAsExpected (requested.height, written.height, expected.height)) {
        return CreateErrorResponse (APIERR_GENERAL, GS::UniString::Printf ("The image was saved, but Archicad made it %.0f x %.0f pixels instead of %.0f x %.0f.",
                                                                           written.width, written.height, expected.width, expected.height));
    }
    return GS::NoValue;
}

// API_SavePars_Picture has no size, but the picture of an entire drawing is as large as the drawing
// is at the current zoom of the window: so the window gets the zoom that gives the wanted size, and
// its own zoom back after the save.
static GS::Optional<GS::ObjectState> SaveDrawingInSize (const IO::Location& location, API_FTypeID fileTypeID, API_SavePars_Picture savePars, const RequestedImageSize& requested)
{
    API_Box originalBox = {};
    API_Tranmat tranmat = {};
    GSErrCode err = ACAPI_View_GetZoom (&originalBox, &tranmat);
    if (err != NoError || originalBox.xMax <= originalBox.xMin || originalBox.yMax <= originalBox.yMin) {
        return CreateErrorResponse (err != NoError ? err : APIERR_GENERAL, "Failed to get the zoom of the current window, which an image of a given size needs.");
    }

    // The magnification of the window compared with its own zoom, around the same center.
    double magnification = 1.0;
    const auto magnify = [&] (double newMagnification) -> GSErrCode {
        magnification = newMagnification;
        const double centerX = (originalBox.xMin + originalBox.xMax) / 2.0;
        const double centerY = (originalBox.yMin + originalBox.yMax) / 2.0;
        const double halfWidth = (originalBox.xMax - originalBox.xMin) / 2.0 / magnification;
        const double halfHeight = (originalBox.yMax - originalBox.yMin) / 2.0 / magnification;
        API_Box box = { centerX - halfWidth, centerY - halfHeight, centerX + halfWidth, centerY + halfHeight };
        return ACAPI_View_Zoom (&box, nullptr, &tranmat);
    };

    const auto save = [&] () -> GS::Optional<GS::ObjectState> {
        static const char* const cannotSave = "Failed to save the current window as an image: the current window cannot be saved as a picture (only model, layout and 3D windows can), it is empty, or the file cannot be written.";
        static const char* const cannotZoom = "Failed to set the zoom that gives the image its size.";

        // Far zoomed in the picture is cut to 4000 pixels, and far zoomed out it is a few pixels or
        // cannot be saved at all: neither tells the size of the drawing, so it is measured at a zoom
        // between the two.
        ImageSize drawing;
        err = MeasureWindowPicture (false, drawing);
        for (int i = 0; i < 10 && (err != NoError || drawing.LongerSide () >= MaxDrawingImageSide || drawing.LongerSide () < 1000.0); ++i) {
            if (err != NoError && i >= 5) {
                break;
            }
            const double step = err != NoError ? 16.0 : drawing.LongerSide () >= MaxDrawingImageSide ? 1.0 / 16.0 : 2000.0 / drawing.LongerSide ();
            if (magnify (magnification * step) != NoError) {
                return CreateErrorResponse (APIERR_GENERAL, cannotZoom);
            }
            err = MeasureWindowPicture (false, drawing);
        }
        if (err != NoError) {
            return CreateErrorResponse (err, cannotSave);
        }

        double factor = 1.0;
        if (requested.resolution > 0) {
            double scale = 0.0;
            err = ACAPI_Drawing_GetDrawingScale (&scale);
            if (err != NoError || scale <= 0.0) {
                return CreateErrorResponse (err != NoError ? err : APIERR_GENERAL, "Failed to get the drawing scale of the current window, which resolution needs.");
            }
            ImageSize window;
            err = MeasureWindowPicture (true, window);
            if (err != NoError) {
                return CreateErrorResponse (err, cannotSave);
            }
            const double pixelsPerMeter = window.width / (originalBox.xMax - originalBox.xMin) * magnification;
            factor = requested.resolution / 0.0254 / scale / pixelsPerMeter;
        } else {
            factor = requested.width > 0 ? requested.width / drawing.width : requested.height / drawing.height;
        }
        const ImageSize expected = { drawing.width * factor, drawing.height * factor };
        if (std::round (expected.LongerSide ()) > MaxDrawingImageSide) {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("The image would be %.0f x %.0f pixels, but Archicad makes the image of a drawing at most 4000 pixels on its longer side: nothing was written. PublishPublisherSet can give a larger one.",
                                                                              expected.width, expected.height));
        }

        // The first guess can miss the wanted side by a few pixels, so the zoom is narrowed down
        // between one that gives too little and one that gives too much.
        const double wanted = requested.width > 0 ? requested.width : requested.height;
        double tooSmall = 0.0;
        double tooLarge = 0.0;
        err = magnify (magnification * factor);
        for (int i = 0; i < 12 && err == NoError && requested.resolution == 0; ++i) {
            err = MeasureWindowPicture (false, drawing);
            if (err != NoError) {
                return CreateErrorResponse (err, cannotSave);
            }
            const double side = requested.width > 0 ? drawing.width : drawing.height;
            if (side == wanted) {
                break;
            }
            (side < wanted ? tooSmall : tooLarge) = magnification;
            err = magnify (tooSmall > 0.0 && tooLarge > 0.0
                ? (tooSmall + tooLarge) / 2.0
                : magnification * (wanted + (side < wanted ? 0.5 : -0.5)) / side);
        }
        if (err != NoError) {
            return CreateErrorResponse (err, cannotZoom);
        }

        savePars.crop = false;
        err = SaveWindowPicture (location, fileTypeID, savePars);
        if (err != NoError) {
            return CreateErrorResponse (err, cannotSave);
        }
        return CheckWrittenImageSize (location, requested, expected);
    };

    GS::Optional<GS::ObjectState> error = save ();
    err = ACAPI_View_Zoom (&originalBox, nullptr, &tranmat);
    if (err != NoError && !error.HasValue ()) {
        return CreateErrorResponse (err, "The image was saved, but the zoom of the window could not be put back.");
    }
    return error;
}

// The picture of the 3D window has the size of the window: so the window gets the wanted size, and
// its own size back after the save.
static GS::Optional<GS::ObjectState> Save3DWindowInSize (const IO::Location& location, API_FTypeID fileTypeID, const API_SavePars_Picture& savePars, const RequestedImageSize& requested)
{
    API_3DWindowInfo original = {};
    GSErrCode err = ACAPI_View_Get3DWindowSets (&original);
    if (err != NoError || original.hSize <= 0 || original.vSize <= 0) {
        return CreateErrorResponse (err != NoError ? err : APIERR_GENERAL, "Failed to get the size of the 3D window.");
    }

    // The zoom of the 3D window is in pixels from its corner: after a resize alone the view would stay
    // in that corner in its old size, so it is enlarged with the window, around the center.
    const auto resize = [&] (short width, short height) -> GSErrCode {
        const double enlargement = std::min (static_cast<double> (width) / original.hSize, static_cast<double> (height) / original.vSize);
        API_3DWindowInfo windowInfo = original;
        windowInfo.setWindowSize = true;
        windowInfo.setZoom = true;
        windowInfo.hSize = width;
        windowInfo.vSize = height;
        windowInfo.zoomScaleX = original.zoomScaleX * enlargement;
        windowInfo.zoomScaleY = original.zoomScaleY * enlargement;
        windowInfo.zoomDispX = width / 2.0 + (original.zoomDispX - original.hSize / 2.0) * enlargement;
        windowInfo.zoomDispY = -height / 2.0 + (original.zoomDispY + original.vSize / 2.0) * enlargement;
        const GSErrCode resizeErr = ACAPI_View_Change3DWindowSets (&windowInfo);
        if (resizeErr != NoError) {
            return resizeErr;
        }
        // Archicad resets the zoom when it resizes the window (#2470), so it is set again.
        windowInfo.setWindowSize = false;
        return ACAPI_View_Change3DWindowSets (&windowInfo);
    };

    GS::Optional<GS::ObjectState> error;
    const ImageSize expected = { static_cast<double> (requested.width), static_cast<double> (requested.height) };
    ImageSize windowSize = expected;
    for (int i = 0; i < 2; ++i) {
        err = resize (static_cast<short> (windowSize.width), static_cast<short> (windowSize.height));
        if (err != NoError) {
            error = CreateErrorResponse (err, "Failed to give the 3D window the size of the image.");
            break;
        }
        err = SaveWindowPicture (location, fileTypeID, savePars);
        if (err != NoError) {
            error = CreateErrorResponse (err, "Failed to save the 3D window as an image: the file cannot be written, or the image is too large.");
            break;
        }
        error = CheckWrittenImageSize (location, requested, expected);
        ImageSize written;
        if (!error.HasValue () || !GetImageFileSize (location, written)) {
            break;
        }
        // On a Retina Mac the image has more pixels than the window has points.
        windowSize.width = std::max (1.0, std::round (windowSize.width * expected.width / written.width));
        windowSize.height = std::max (1.0, std::round (windowSize.height * expected.height / written.height));
    }

    err = resize (original.hSize, original.vSize);
    if (err != NoError && !error.HasValue ()) {
        return CreateErrorResponse (err, "The image was saved, but the size of the 3D window could not be put back.");
    }
    return error;
}

GS::ObjectState SaveCurrentWindowAsImageCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString imageFilePath;
    if (!parameters.Get ("imageFilePath", imageFilePath) || imageFilePath.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "imageFilePath is missing.");
    }
    IO::Location location (imageFilePath);

    API_FTypeID fileTypeID = APIFType_PNGFile;
    GS::UniString format;
    if (parameters.Get ("format", format)) {
        if (!ParseImageFileType (format, fileTypeID)) {
            return CreateErrorResponse (APIERR_BADPARS, "format must be one of png, jpg, bmp, tiff and gif.");
        }
    } else if (!ParseImageFileTypeFromExtension (imageFilePath, fileTypeID)) {
        return CreateErrorResponse (APIERR_BADPARS, "format is missing and the extension of imageFilePath is not one of .png, .jpg, .jpeg, .bmp, .tif, .tiff and .gif.");
    }

    API_ColorDepthID colorDepthID = TrueColorDepth;
    GS::UniString colorDepth;
    if (parameters.Get ("colorDepth", colorDepth) && !ParseColorDepth (colorDepth, colorDepthID)) {
        return CreateErrorResponse (APIERR_BADPARS, "colorDepth is not one of the allowed values.");
    }

    bool dithered = false;
    bool entireDrawing = false;
    parameters.Get ("dithered", dithered);
    parameters.Get ("entireDrawing", entireDrawing);

    // The picture save renders the front window: the 2D content of a model or
    // layout window, or the 3D window. view2D tells the two apart.
    API_WindowInfo currentWindow = {};
    const GSErrCode windowErr = ACAPI_Window_GetCurrentWindow (&currentWindow);
    if (windowErr != NoError) {
        return CreateErrorResponse (windowErr, "Failed to get the current window.");
    }
    // In a master layout window the picture save writes the floor plan instead,
    // and ACAPI_View_GetZoom reports the floor plan's zoom (issue #1478).
    if (currentWindow.typeID == APIWind_MasterLayoutID) {
        return CreateErrorResponse (APIERR_BADDATABASE, "The current window is a master layout, which cannot be saved as an image: Archicad would write another window instead. Activate a layout that uses this master layout and save that one (see ChangeWindow).");
    }
    const bool view2D = currentWindow.typeID != APIWind_3DModelID;

    RequestedImageSize requestedSize;
    const std::pair<const char*, Int32*> sizeParameters[] = { { "width", &requestedSize.width }, { "height", &requestedSize.height }, { "resolution", &requestedSize.resolution } };
    for (const auto& sizeParameter : sizeParameters) {
        Int32& value = *sizeParameter.second;
        if (parameters.Contains (sizeParameter.first) && (!parameters.Get (sizeParameter.first, value) || value < 1 || value > 32767)) {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString (sizeParameter.first) + " must be an integer from 1 to 32767.");
        }
    }
    if (requestedSize.IsGiven ()) {
        if (view2D) {
            if ((requestedSize.width > 0) + (requestedSize.height > 0) + (requestedSize.resolution > 0) != 1) {
                return CreateErrorResponse (APIERR_BADPARS, "Give only one of width, height and resolution for a 2D window: the other side of the image follows from the proportions of the window.");
            }
            if (parameters.Contains ("entireDrawing") && !entireDrawing) {
                return CreateErrorResponse (APIERR_BADPARS, "An image with a given width, height or resolution always covers the entire drawing: leave out entireDrawing, or the size.");
            }
        } else {
            if (requestedSize.width == 0 || requestedSize.height == 0 || requestedSize.resolution > 0) {
                return CreateErrorResponse (APIERR_BADPARS, "Give width and height together for the 3D window, without resolution.");
            }
            if (static_cast<double> (requestedSize.width) * requestedSize.height > Max3DImagePixels) {
                return CreateErrorResponse (APIERR_BADPARS, "The image would have more than 100 million pixels: nothing was written.");
            }
        }
    }

    const GS::UniString overwriteRefusal = GetOverwriteRefusal (parameters, location);
    if (!overwriteRefusal.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, overwriteRefusal);
    }

    API_SavePars_Picture savePars = {};
    savePars.colorDepth = colorDepthID;
    savePars.dithered = dithered;
    savePars.view2D = view2D;
    // crop means "crop to the current zoom"; the Entire Drawing option is its opposite.
    savePars.crop = !entireDrawing;

    if (requestedSize.IsGiven ()) {
        const GS::Optional<GS::ObjectState> error = view2D
            ? SaveDrawingInSize (location, fileTypeID, savePars, requestedSize)
            : Save3DWindowInSize (location, fileTypeID, savePars, requestedSize);
        if (error.HasValue ()) {
            return error.Get ();
        }
    } else {
        const GSErrCode err = SaveWindowPicture (location, fileTypeID, savePars);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to save the current window as an image: the current window cannot be saved as a picture (only model, layout and 3D windows can), or the file cannot be written.");
        }
    }

    GS::ObjectState response ("imageFilePath", imageFilePath);
    ImageSize writtenSize;
    if (GetImageFileSize (location, writtenSize)) {
        response.Add ("width", static_cast<Int32> (writtenSize.width));
        response.Add ("height", static_cast<Int32> (writtenSize.height));
    }
    if (view2D) {
        // The same data GetView2DTransformations reports for the current database,
        // so a caller can map the pixels of the image back to model coordinates.
        API_Box zoomBox = {};
        API_Tranmat tranmat = {};
        if (ACAPI_View_GetZoom (&zoomBox, &tranmat) == NoError) {
            response.Add ("zoom", GS::ObjectState (
                "xMin", zoomBox.xMin,
                "yMin", zoomBox.yMin,
                "xMax", zoomBox.xMax,
                "yMax", zoomBox.yMax));
            response.Add ("rotation", std::atan2 (tranmat.tmx[4], tranmat.tmx[0]));
        }
    }
    return response;
}

GetCurrentViewImageCommand::GetCurrentViewImageCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetCurrentViewImageCommand::GetName () const
{
    return "GetCurrentViewImage";
}

GS::Optional<GS::UniString> GetCurrentViewImageCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "source": {
                "$ref": "#/ViewImageSource",
                "description": "Optional, 3DWindow by default."
            },
            "format": {
                "$ref": "#/ViewImageFormat",
                "description": "Optional, png by default."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetCurrentViewImageCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "image": {
                "type": "string",
                "description": "The base64 encoded image, in the requested format."
            },
            "width": {
                "type": "integer",
                "description": "The width of the image in pixels, as encoded (on a Retina Mac twice the window's size in points)."
            },
            "height": {
                "type": "integer",
                "description": "The height of the image in pixels, as encoded (on a Retina Mac twice the window's size in points)."
            }
        },
        "additionalProperties": false,
        "required": [
            "image",
            "width",
            "height"
        ]
    })";
}

GS::ObjectState GetCurrentViewImageCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    // ACAPI_View_GetCurrentImage is new in the Archicad 30 API: it gets the image of the
    // 3D window or of the PhotoRendering window, whichever API_ImageSource selects.
    API_ImageSource imageSource = API_ImageSource::From3DWindow;
    GS::UniString windowName = "3D";
    GS::UniString sourceStr;
    if (parameters.Get ("source", sourceStr)) {
        if (sourceStr == "3DWindow") {
            imageSource = API_ImageSource::From3DWindow;
            windowName = "3D";
        } else if (sourceStr == "RenderingWindow") {
            imageSource = API_ImageSource::FromRenderingWindow;
            windowName = "PhotoRendering";
        } else {
            return CreateErrorResponse (APIERR_BADPARS, "source must be 3DWindow or RenderingWindow.");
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
            return CreateErrorResponse (APIERR_BADPARS, "format must be png or jpg.");
        }
    }

    NewDisplay::NativeImage nativeImage;
    const GSErrCode err = ACAPI_View_GetCurrentImage (nativeImage, imageSource);
    if (err != NoError) {
        return CreateErrorResponse (err, GS::UniString ("Failed to get the image of the ") + windowName + " window: the window is not open, or it has no image yet.");
    }
    if (nativeImage.GetWidth () == 0 || nativeImage.GetHeight () == 0) {
        return CreateErrorResponse (APIERR_GENERAL, GS::UniString ("The ") + windowName + " window has no image: the window is not open, or it has not been rendered yet.");
    }

    GS::MemoryOChannel32 memChannel (GS::MemoryOChannel32::BMAllocation);
    if (!nativeImage.Encode (memChannel, encoding)) {
        return CreateErrorResponse (APIERR_GENERAL, GS::UniString ("Failed to encode the image of the ") + windowName + " window.");
    }

    // GetWidth and GetHeight are in logical units (points on a Retina Mac), while the encoded
    // image has GetResolutionFactor times as many pixels (#3752): report the size the encoded
    // image's own header gives, which is the size of what the caller decodes.
    PictureFileFormat encodedFormat = PictureFileFormat::Unknown;
    UInt32 pixelWidth = 0;
    UInt32 pixelHeight = 0;
    if (!GetPictureFileInfo (reinterpret_cast<const unsigned char*> (memChannel.GetDestination ()), memChannel.GetDataSize (), encodedFormat, pixelWidth, pixelHeight) ||
        pixelWidth == 0 || pixelHeight == 0) {
        const double resolutionFactor = nativeImage.GetResolutionFactor () > 0.0 ? nativeImage.GetResolutionFactor () : 1.0;
        pixelWidth = static_cast<UInt32> (std::lround (nativeImage.GetWidth () * resolutionFactor));
        pixelHeight = static_cast<UInt32> (std::lround (nativeImage.GetHeight () * resolutionFactor));
    }

    auto str = Base64Converter::Encode (memChannel.GetDestination (), memChannel.GetDataSize ());
    str.DeleteAll (GS::UniChar (char ('\n')));
    return GS::ObjectState (
        "image", str,
        "width", static_cast<Int32> (pixelWidth),
        "height", static_cast<Int32> (pixelHeight));
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "Available from Archicad 30.");
#endif
}

GetGeoLocationCommand::GetGeoLocationCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetGeoLocationCommand::GetName () const
{
    return "GetGeoLocation";
}

GS::Optional<GS::UniString> GetGeoLocationCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "projectLocation": {
                "$ref": "#/ProjectLocation"
            },
            "surveyPoint": {
                "$ref": "#/SurveyPoint"
            }
        },
        "additionalProperties": false,
        "required": [
            "projectLocation",
            "surveyPoint"
        ]
    })";
}

GS::ObjectState GetGeoLocationCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    API_GeoLocation apiGeoLocation = {};
    const GSErrCode err = ACAPI_GeoLocation_GetGeoLocation (&apiGeoLocation);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the geolocation.");
    }

    GS::ObjectState surveyPoint (
        "position", GS::ObjectState (
            "eastings", apiGeoLocation.geoReferenceData.eastings,
            "northings", apiGeoLocation.geoReferenceData.northings,
            "elevation", apiGeoLocation.geoReferenceData.orthogonalHeight),
        "positionInProject", Create3DCoordinateObjectState (apiGeoLocation.surveyPointPosition),
        "geoReferencingParameters", GS::ObjectState (
            "crsName", apiGeoLocation.geoReferenceData.name,
            "description", apiGeoLocation.geoReferenceData.description,
            "geodeticDatum", apiGeoLocation.geoReferenceData.geodeticDatum,
            "verticalDatum", apiGeoLocation.geoReferenceData.verticalDatum,
            "mapProjection", apiGeoLocation.geoReferenceData.mapProjection,
            "mapZone", apiGeoLocation.geoReferenceData.mapZone,
            "xAxisAbscissa", apiGeoLocation.geoReferenceData.xAxisAbscissa,
            "xAxisOrdinate", apiGeoLocation.geoReferenceData.xAxisOrdinate,
            "scale", apiGeoLocation.geoReferenceData.scale));

    bool isVisible = false;
    if (ACAPI_SurveyPoint_IsSurveyPointVisible (&isVisible) == NoError) {
        surveyPoint.Add ("isVisible", isVisible);
    }
#ifdef ServerMainVers_2600
    // The survey point lock exists from Archicad 26; older versions leave isLocked out.
    bool isLocked = false;
    if (ACAPI_SurveyPoint_IsSurveyPointLocked (&isLocked) == NoError) {
        surveyPoint.Add ("isLocked", isLocked);
    }
#endif

    return GS::ObjectState (
        "projectLocation", GS::ObjectState (
            "longitude", apiGeoLocation.placeInfo.longitude,
            "latitude", apiGeoLocation.placeInfo.latitude,
            "altitude", apiGeoLocation.placeInfo.altitude,
            "north", apiGeoLocation.placeInfo.north),
        "surveyPoint", surveyPoint);
}

GetSurveyPointTransformationCommand::GetSurveyPointTransformationCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String GetSurveyPointTransformationCommand::GetName () const
{
    return "GetSurveyPointTransformation";
}

GS::Optional<GS::UniString> GetSurveyPointTransformationCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "projectToSurvey": {
                "type": "array",
                "description": "The 3x4 matrix that transforms a point given in the Project Origin coordinate system into the Survey Point coordinate system, row by row (12 numbers): x' = m[0]*x + m[1]*y + m[2]*z + m[3], y' = m[4]*x + m[5]*y + m[6]*z + m[7], z' = m[8]*x + m[9]*y + m[10]*z + m[11].",
                "items": {
                    "type": "number"
                },
                "minItems": 12,
                "maxItems": 12
            },
            "surveyToProject": {
                "type": "array",
                "description": "The inverse of projectToSurvey in the same row by row layout: it transforms a point given in the Survey Point coordinate system into the Project Origin coordinate system. Missing when projectToSurvey is not invertible.",
                "items": {
                    "type": "number"
                },
                "minItems": 12,
                "maxItems": 12
            }
        },
        "additionalProperties": false,
        "required": [
            "projectToSurvey"
        ]
    })";
}

GS::ObjectState GetSurveyPointTransformationCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    API_Tranmat projectToSurvey = {};
    const GSErrCode err = ACAPI_SurveyPoint_GetSurveyPointTransformation (&projectToSurvey);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the survey point transformation.");
    }

    GS::ObjectState response;
    const auto& projectToSurveyList = response.AddList<double> ("projectToSurvey");
    for (double value : projectToSurvey.tmx) {
        projectToSurveyList (value);
    }

    API_Tranmat surveyToProject = {};
    if (InvertTranmat (projectToSurvey, surveyToProject)) {
        const auto& surveyToProjectList = response.AddList<double> ("surveyToProject");
        for (double value : surveyToProject.tmx) {
            surveyToProjectList (value);
        }
    }
    return response;
#else
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

SetGeoLocationCommand::SetGeoLocationCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetGeoLocationCommand::GetName () const
{
    return "SetGeoLocation";
}

GS::Optional<GS::UniString> SetGeoLocationCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "projectLocation": {
                "$ref": "#/ProjectLocationUpdate"
            },
            "surveyPoint": {
                "$ref": "#/SurveyPointUpdate"
            }
        },
        "additionalProperties": false,
        "required": [
        ]
    })";
}

GS::Optional<GS::UniString> SetGeoLocationCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState SetGeoLocationCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    // The fields not given are written back as they are read here, so a failed read must not
    // let zeros overwrite them.
    API_GeoLocation apiGeoLocation = {};
    const GSErrCode getErr = ACAPI_GeoLocation_GetGeoLocation (&apiGeoLocation);
    if (getErr != NoError) {
        return CreateFailedExecutionResult (getErr, "Failed to get the current geolocation.");
    }

    bool hasGeoLocationInput = false;
    bool isVisible = false;
    bool setVisibility = false;
    bool isLocked = false;
    bool setLocked = false;

    GS::ObjectState projectLocation;
    if (parameters.Get ("projectLocation", projectLocation)) {
        hasGeoLocationInput |= projectLocation.Get ("longitude", apiGeoLocation.placeInfo.longitude);
        hasGeoLocationInput |= projectLocation.Get ("latitude", apiGeoLocation.placeInfo.latitude);
        hasGeoLocationInput |= projectLocation.Get ("altitude", apiGeoLocation.placeInfo.altitude);
        hasGeoLocationInput |= projectLocation.Get ("north", apiGeoLocation.placeInfo.north);
    }
    GS::ObjectState surveyPoint;
    if (parameters.Get ("surveyPoint", surveyPoint)) {
        GS::ObjectState position;
        if (surveyPoint.Get ("position", position)) {
            hasGeoLocationInput |= position.Get ("eastings", apiGeoLocation.geoReferenceData.eastings);
            hasGeoLocationInput |= position.Get ("northings", apiGeoLocation.geoReferenceData.northings);
            hasGeoLocationInput |= position.Get ("elevation", apiGeoLocation.geoReferenceData.orthogonalHeight);
        }
        GS::ObjectState positionInProject;
        if (surveyPoint.Get ("positionInProject", positionInProject)) {
            apiGeoLocation.surveyPointPosition = Get3DCoordinateFromObjectState (positionInProject);
            hasGeoLocationInput = true;
        }
        GS::ObjectState geoReferencingParameters;
        if (surveyPoint.Get ("geoReferencingParameters", geoReferencingParameters)) {
            hasGeoLocationInput |= geoReferencingParameters.Get ("crsName", apiGeoLocation.geoReferenceData.name);
            hasGeoLocationInput |= geoReferencingParameters.Get ("description", apiGeoLocation.geoReferenceData.description);
            hasGeoLocationInput |= geoReferencingParameters.Get ("geodeticDatum", apiGeoLocation.geoReferenceData.geodeticDatum);
            hasGeoLocationInput |= geoReferencingParameters.Get ("verticalDatum", apiGeoLocation.geoReferenceData.verticalDatum);
            hasGeoLocationInput |= geoReferencingParameters.Get ("mapProjection", apiGeoLocation.geoReferenceData.mapProjection);
            hasGeoLocationInput |= geoReferencingParameters.Get ("mapZone", apiGeoLocation.geoReferenceData.mapZone);
            hasGeoLocationInput |= geoReferencingParameters.Get ("xAxisAbscissa", apiGeoLocation.geoReferenceData.xAxisAbscissa);
            hasGeoLocationInput |= geoReferencingParameters.Get ("xAxisOrdinate", apiGeoLocation.geoReferenceData.xAxisOrdinate);
            hasGeoLocationInput |= geoReferencingParameters.Get ("scale", apiGeoLocation.geoReferenceData.scale);
        }
        setVisibility = surveyPoint.Get ("isVisible", isVisible);
        setLocked = surveyPoint.Get ("isLocked", isLocked);
    }

#ifndef ServerMainVers_2600
    if (setLocked) {
        return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "The survey point lock (surveyPoint.isLocked) needs Archicad 26 or later.");
    }
#endif

    if (!hasGeoLocationInput && !setVisibility && !setLocked) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "No valid input parameters provided to update geolocation.");
    }

    GS::UniString errorMessage;
    GSErrCode err = ACAPI_CallUndoableCommand ("Change GeoLocation", [&] () -> GSErrCode {
        GSErrCode stepErr = NoError;
#ifdef ServerMainVers_2600
        // Unlock before the position changes and lock after them, so one call can both
        // move a locked survey point and lock a moved one.
        if (setLocked && !isLocked) {
            stepErr = ACAPI_SurveyPoint_SetSurveyPointLocked (&isLocked);
            if (stepErr != NoError) {
                errorMessage = "Failed to unlock the survey point.";
                return stepErr;
            }
        }
#endif
        if (hasGeoLocationInput) {
            stepErr = ACAPI_GeoLocation_SetGeoLocation (&apiGeoLocation);
            if (stepErr != NoError) {
                errorMessage = "Failed to set geolocation.";
                return stepErr;
            }
        }
        if (setVisibility) {
            stepErr = ACAPI_SurveyPoint_SetSurveyPointVisibility (&isVisible);
            if (stepErr != NoError) {
                errorMessage = "Failed to set the survey point visibility.";
                return stepErr;
            }
        }
#ifdef ServerMainVers_2600
        if (setLocked && isLocked) {
            stepErr = ACAPI_SurveyPoint_SetSurveyPointLocked (&isLocked);
            if (stepErr != NoError) {
                errorMessage = "Failed to lock the survey point.";
                return stepErr;
            }
        }
#endif
        return NoError;
    });
    if (err != NoError) {
        return CreateFailedExecutionResult (err, errorMessage.IsEmpty () ? GS::UniString ("Failed to set geolocation.") : errorMessage);
    }

    return CreateSuccessfulExecutionResult ();
}

GetCoordinateOriginsCommand::GetCoordinateOriginsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetCoordinateOriginsCommand::GetName () const
{
    return "GetCoordinateOrigins";
}

GS::Optional<GS::UniString> GetCoordinateOriginsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "virtualOriginOffset": {
                "$ref": "#/Coordinate2D",
                "description": "The offset of the origin of the virtual coordinate system from the world origin. Archicad sets it after a project is opened when the model is far from the world origin. Missing when Archicad does not return it for the current window."
            },
            "userOrigin": {
                "$ref": "#/Coordinate3D",
                "description": "The user origin of the current database, relative to the origin of the virtual coordinate system. Missing when the current window has none (only floor plan, section, detail and 3D windows have one)."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::ObjectState GetCoordinateOriginsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;

    API_Coord offset = {};
    const GSErrCode offsetErr = ACAPI_ProjectSetting_GetOffset (&offset);
    if (offsetErr == NoError) {
        response.Add ("virtualOriginOffset", Create2DCoordinateObjectState (offset));
    }

    API_Coord3D userOrigin = {};
    const GSErrCode userOriginErr = ACAPI_Database_GetLocOrigo (&userOrigin);
    if (userOriginErr == NoError) {
        response.Add ("userOrigin", Create3DCoordinateObjectState (userOrigin));
    }

    if (offsetErr != NoError && userOriginErr != NoError) {
        return CreateErrorResponse (offsetErr, "Failed to get the coordinate origins for the current window.");
    }

    return response;
}

// The fields of API_ProjectNoteInfo, in its order: fields of File > Info > Project Info, not of the Project Notes
// palette, which the Archicad API does not reach (#4026). notes holds 1023 bytes, the others 255.
static const char* ProjectNotesPropertiesSchema = R"(
            "client": {
                "type": "string",
                "description": "Client."
            },
            "projectName": {
                "type": "string",
                "description": "Project name."
            },
            "company": {
                "type": "string",
                "description": "Company."
            },
            "street": {
                "type": "string",
                "description": "Street."
            },
            "city": {
                "type": "string",
                "description": "City."
            },
            "country": {
                "type": "string",
                "description": "Country."
            },
            "postalCode": {
                "type": "string",
                "description": "Postal code."
            },
            "architect": {
                "type": "string",
                "description": "Architect: the full name of the Project Info contact. Archicad keeps it as name parts (title prefix, given, middle and family name, title suffix); SetProjectNotes puts a new value into the given name and clears the other parts, so it reads back unchanged. Use SetProjectInfoField to set the parts."
            },
            "draftsmen": {
                "type": "string",
                "description": "Draftsmen: the full name of the Project Info CAD technician, kept as name parts like architect."
            },
            "projectStatus": {
                "type": "string",
                "description": "Project status."
            },
            "dateOfIssue": {
                "type": "string",
                "description": "Date of issue (free text, as typed in Project Info)."
            },
            "keywords": {
                "type": "string",
                "description": "Keywords."
            },
            "notes": {
                "type": "string",
                "description": "The Notes field of the Project Info (File > Info > Project Info), at most 1023 bytes. Not the text of the Project Notes palette (File > Info > Project Notes), which the Archicad API cannot read or write."
            })";

GetProjectNotesCommand::GetProjectNotesCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String GetProjectNotesCommand::GetName () const
{
    return "GetProjectNotes";
}

GS::Optional<GS::UniString> GetProjectNotesCommand::GetRawResponseSchema () const
{
    return GS::UniString (R"({
        "type": "object",
        "properties": {)") + ProjectNotesPropertiesSchema + R"(
        },
        "additionalProperties": false,
        "required": [
            "client",
            "projectName",
            "company",
            "street",
            "city",
            "country",
            "postalCode",
            "architect",
            "draftsmen",
            "projectStatus",
            "dateOfIssue",
            "keywords",
            "notes"
        ]
    })";
}

GS::ObjectState GetProjectNotesCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    API_ProjectNoteInfo projectNotes = {};
    GSErrCode err = ACAPI_ProjectSetting_GetProjectNotes (&projectNotes);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the project notes.");
    }

    return GS::ObjectState (
        "client", GS::UniString (projectNotes.client),
        "projectName", GS::UniString (projectNotes.projectName),
        "company", GS::UniString (projectNotes.company),
        "street", GS::UniString (projectNotes.street),
        "city", GS::UniString (projectNotes.city),
        "country", GS::UniString (projectNotes.country),
        "postalCode", GS::UniString (projectNotes.code),
        "architect", GS::UniString (projectNotes.architect),
        "draftsmen", GS::UniString (projectNotes.draftsmen),
        "projectStatus", GS::UniString (projectNotes.projectStatus),
        "dateOfIssue", GS::UniString (projectNotes.dateOfIssue),
        "keywords", GS::UniString (projectNotes.keywords),
        "notes", GS::UniString (projectNotes.notes));
}

SetProjectNotesCommand::SetProjectNotesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetProjectNotesCommand::GetName () const
{
    return "SetProjectNotes";
}

GS::Optional<GS::UniString> SetProjectNotesCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
        "type": "object",
        "properties": {)") + ProjectNotesPropertiesSchema + R"(
        },
        "additionalProperties": false,
        "required": [
        ]
    })";
}

GS::Optional<GS::UniString> SetProjectNotesCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

// architect and draftsmen are the full names of two Project Info persons, which Archicad keeps as name parts.
// ACAPI_ProjectSetting_ChangeProjectNotes writes the full name it is given into the given name and keeps the other
// parts, so every write added a copy of the name (#1559, tested on Archicad 29). The parts are read before the
// write and set afterwards: back to how they were for an unchanged name, or to the new name in the given name
// alone, so the full name reads back as it was written.
static const char* ProjectNotesNameParts[] = { "PREFIXTITLE", "GIVENNAME", "MIDDLENAME", "FAMILYNAME", "SUFFIXTITLE" };

static GS::HashTable<GS::UniString, GS::UniString> GetProjectInfoAutoTexts ()
{
    GS::HashTable<GS::UniString, GS::UniString> values;
    GS::Array<GS::ArrayFB<GS::UniString, 3>> autoTexts;
    if (ACAPI_AutoText_GetAutoTexts (&autoTexts, APIAutoText_All) == NoError) {
        for (const auto& autoText : autoTexts) {
            values.Put (autoText[1], autoText[2]);
        }
    }
    return values;
}

static GSErrCode SetNameParts (const GS::UniString& person, const GS::HashTable<GS::UniString, GS::UniString>& before, const GS::Optional<GS::UniString>& newFullName)
{
    const GS::HashTable<GS::UniString, GS::UniString> current = GetProjectInfoAutoTexts ();
    for (const char* part : ProjectNotesNameParts) {
        GS::UniString id = person + "_" + part;
        if (!before.ContainsKey (id) || !current.ContainsKey (id)) {
            continue;
        }
        GS::UniString value = before.Get (id);
        if (newFullName.HasValue ()) {
            value = GS::UniString (part) == "GIVENNAME" ? newFullName.Get () : GS::UniString ();
        }
        if (current.Get (id) != value) {
            // An empty value is cleared with nullptr, see SetProjectInfoFieldCommand.
            const GSErrCode err = ACAPI_AutoText_SetAnAutoText (&id, value.IsEmpty () ? nullptr : &value);
            if (err != NoError) {
                return err;
            }
        }
    }
    return NoError;
}

GS::ObjectState SetProjectNotesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    API_ProjectNoteInfo projectNotes = {};
    GSErrCode err = ACAPI_ProjectSetting_GetProjectNotes (&projectNotes);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the project notes.");
    }
    const API_ProjectNoteInfo notesBefore = projectNotes;
    const GS::HashTable<GS::UniString, GS::UniString> autoTextsBefore = GetProjectInfoAutoTexts ();

    // Fields that are not given keep their current value. Longer texts are truncated to the field's length.
    bool hasAnyInput = false;
    hasAnyInput |= SetCharProperty (&parameters, "client", projectNotes.client);
    hasAnyInput |= SetCharProperty (&parameters, "projectName", projectNotes.projectName);
    hasAnyInput |= SetCharProperty (&parameters, "company", projectNotes.company);
    hasAnyInput |= SetCharProperty (&parameters, "street", projectNotes.street);
    hasAnyInput |= SetCharProperty (&parameters, "city", projectNotes.city);
    hasAnyInput |= SetCharProperty (&parameters, "country", projectNotes.country);
    hasAnyInput |= SetCharProperty (&parameters, "postalCode", projectNotes.code);
    hasAnyInput |= SetCharProperty (&parameters, "architect", projectNotes.architect);
    hasAnyInput |= SetCharProperty (&parameters, "draftsmen", projectNotes.draftsmen);
    hasAnyInput |= SetCharProperty (&parameters, "projectStatus", projectNotes.projectStatus);
    hasAnyInput |= SetCharProperty (&parameters, "dateOfIssue", projectNotes.dateOfIssue);
    hasAnyInput |= SetCharProperty (&parameters, "keywords", projectNotes.keywords);
    hasAnyInput |= SetCharProperty (&parameters, "notes", projectNotes.notes);

    if (!hasAnyInput) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "No project notes field was given to change.");
    }

    // A name counts as changed when the stored text changes; the new name is taken from the request, which keeps its
    // non-ASCII characters (the project notes hold 8-bit text).
    const auto getNewFullName = [&] (const char* key, const char* before, const char* after) -> GS::Optional<GS::UniString> {
        GS::UniString requested;
        if (strcmp (before, after) == 0 || !parameters.Get (key, requested)) {
            return GS::NoValue;
        }
        return requested;
    };
    const GS::Optional<GS::UniString> newArchitect = getNewFullName ("architect", notesBefore.architect, projectNotes.architect);
    const GS::Optional<GS::UniString> newDraftsmen = getNewFullName ("draftsmen", notesBefore.draftsmen, projectNotes.draftsmen);
    // The name parts are set inside the same undoable command, so one Undo takes back the whole change.
    bool namePartsFailed = false;
    err = ACAPI_CallUndoableCommand ("Change Project Notes", [&] () -> GSErrCode {
        GSErrCode changeErr = ACAPI_ProjectSetting_ChangeProjectNotes (&projectNotes);
        if (changeErr != NoError) {
            return changeErr;
        }
        changeErr = SetNameParts ("CONTACT", autoTextsBefore, newArchitect);
        if (changeErr == NoError) {
            changeErr = SetNameParts ("CAD_TECHNICIAN", autoTextsBefore, newDraftsmen);
        }
        namePartsFailed = changeErr != NoError;
        return changeErr;
    });
    if (err != NoError) {
        return CreateFailedExecutionResult (err, namePartsFailed ?
            "Failed to set the name parts of the architect or the draftsmen in the project info." :
            "Failed to change the project notes.");
    }

    return CreateSuccessfulExecutionResult ();
}

// The sun commands work on API_PlaceInfo, the project's date, time and location
// (Options > Project Preferences > Location Settings), from which Archicad
// calculates the sun angles sunAngXY (azimuth) and sunAngZ (altitude), in radians.

// Overwrites the date and time fields of placeInfo that dateTime carries (a
// SunDateTimeUpdate); returns whether it carried any.
static bool GetSunDateTimeFromObjectState (const GS::ObjectState& dateTime, API_PlaceInfo& placeInfo)
{
    bool hasAnyField = false;
    // The date and time fields of API_PlaceInfo are unsigned short.
    const auto getUShortField = [&] (const char* fieldName, unsigned short& target) {
        Int32 value = 0;
        if (dateTime.Get (fieldName, value)) {
            target = static_cast<unsigned short> (value);
            hasAnyField = true;
        }
    };
    getUShortField ("year", placeInfo.year);
    getUShortField ("month", placeInfo.month);
    getUShortField ("day", placeInfo.day);
    getUShortField ("hour", placeInfo.hour);
    getUShortField ("minute", placeInfo.minute);
    getUShortField ("second", placeInfo.second);
    hasAnyField |= dateTime.Get ("daylightSaving", placeInfo.sumTime);
    return hasAnyField;
}

static GS::ObjectState CreateSunDateTimeObjectState (const API_PlaceInfo& placeInfo)
{
    return GS::ObjectState (
        "year", static_cast<Int32> (placeInfo.year),
        "month", static_cast<Int32> (placeInfo.month),
        "day", static_cast<Int32> (placeInfo.day),
        "hour", static_cast<Int32> (placeInfo.hour),
        "minute", static_cast<Int32> (placeInfo.minute),
        "second", static_cast<Int32> (placeInfo.second),
        "daylightSaving", placeInfo.sumTime);
}

static GS::ObjectState CreateSunPositionObjectState (const API_PlaceInfo& placeInfo)
{
    const double radiansToDegrees = 180.0 / std::acos (-1.0);
    return GS::ObjectState (
        "azimuth", placeInfo.sunAngXY * radiansToDegrees,
        "altitude", placeInfo.sunAngZ * radiansToDegrees);
}

GetSunSettingsCommand::GetSunSettingsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetSunSettingsCommand::GetName () const
{
    return "GetSunSettings";
}

GS::Optional<GS::UniString> GetSunSettingsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "dateTime": {
                "$ref": "#/SunDateTime"
            },
            "timeZoneInMinutes": {
                "type": "integer",
                "description": "The time zone of the project location in minutes, as Archicad stores it."
            },
            "timeZoneOffset": {
                "type": "integer",
                "description": "The time zone offset of the project location in minutes, as Archicad stores it."
            },
            "sunPosition": {
                "$ref": "#/SunPosition",
                "description": "The sun position for the project's date, time and location."
            },
            "sunLight": {
                "$ref": "#/SunLightSettings",
                "description": "Missing when Archicad cannot report them."
            }
        },
        "additionalProperties": false,
        "required": [
            "dateTime",
            "timeZoneInMinutes",
            "timeZoneOffset",
            "sunPosition"
        ]
    })";
}

GS::ObjectState GetSunSettingsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    API_PlaceInfo placeInfo = {};
    GSErrCode err = ACAPI_GeoLocation_GetPlaceSets (&placeInfo);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the project's date, time and location.");
    }

    // Report the sun position of the date, time and location just read rather than
    // the angles stored with them, so the response is consistent with itself.
    API_PlaceInfo calculatedPlaceInfo = placeInfo;
    if (TAPIR_GeoLocation_CalcSunOnPlace (calculatedPlaceInfo) == NoError) {
        placeInfo.sunAngXY = calculatedPlaceInfo.sunAngXY;
        placeInfo.sunAngZ = calculatedPlaceInfo.sunAngZ;
    }

    GS::ObjectState response (
        "dateTime", CreateSunDateTimeObjectState (placeInfo),
        "timeZoneInMinutes", placeInfo.timeZoneInMinutes,
        "timeZoneOffset", placeInfo.timeZoneOffset,
        "sunPosition", CreateSunPositionObjectState (placeInfo));

    API_SunInfo sunInfo = {};
    if (ACAPI_GeoLocation_GetSunSets (&sunInfo) == NoError) {
        response.Add ("sunLight", GS::ObjectState (
            "sunColor", GS::ObjectState ("red", sunInfo.sunRGB.f_red, "green", sunInfo.sunRGB.f_green, "blue", sunInfo.sunRGB.f_blue),
            "sunIntensity", static_cast<Int32> (sunInfo.sunIntensity),
            "ambientColor", GS::ObjectState ("red", sunInfo.ambientRGB.f_red, "green", sunInfo.ambientRGB.f_green, "blue", sunInfo.ambientRGB.f_blue),
            "ambientIntensity", static_cast<Int32> (sunInfo.ambientIntensity)));
    }

    return response;
}

CalculateSunPositionCommand::CalculateSunPositionCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CalculateSunPositionCommand::GetName () const
{
    return "CalculateSunPosition";
}

GS::Optional<GS::UniString> CalculateSunPositionCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "dateTime": {
                "$ref": "#/SunDateTimeUpdate",
                "description": "The date and time to calculate the sun position for; the fields left out keep the project's date and time."
            },
            "location": {
                "$ref": "#/ProjectLocationUpdate",
                "description": "The location to calculate the sun position at; the fields left out keep the project location."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> CalculateSunPositionCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/SunPosition"
    })";
}

GS::ObjectState CalculateSunPositionCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    // Start from the project's settings so every field the caller leaves out keeps
    // its value; the project itself is not changed.
    API_PlaceInfo placeInfo = {};
    GSErrCode err = ACAPI_GeoLocation_GetPlaceSets (&placeInfo);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the project's date, time and location.");
    }

    GS::ObjectState dateTime;
    if (parameters.Get ("dateTime", dateTime)) {
        GetSunDateTimeFromObjectState (dateTime, placeInfo);
    }
    GS::ObjectState location;
    if (parameters.Get ("location", location)) {
        location.Get ("longitude", placeInfo.longitude);
        location.Get ("latitude", placeInfo.latitude);
        location.Get ("altitude", placeInfo.altitude);
        location.Get ("north", placeInfo.north);
    }

    err = TAPIR_GeoLocation_CalcSunOnPlace (placeInfo);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to calculate the sun position.");
    }

    return CreateSunPositionObjectState (placeInfo);
}

GetCalculationUnitsCommand::GetCalculationUnitsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetCalculationUnitsCommand::GetName () const
{
    return "GetCalculationUnits";
}

GS::Optional<GS::UniString> GetCalculationUnitsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "length": {
                "type": "object",
                "properties": {
                    "unit": {
                        "$ref": "#/LengthType"
                    },
                    "accuracy": {
                        "$ref": "#/AccuracyType"
                    },
                    "decimals": {
                        "type": "integer",
                        "description": "Number of decimals to display for length values."
                    },
                    "roundInch": {
                        "type": "integer",
                        "description": "Fractional inches."
                    }
                },
                "additionalProperties": false,
                "required": [
                    "unit",
                    "accuracy",
                    "decimals"
                ]
            },
            "area": {
                "$ref": "#/CalculationUnitAreaFormat"
            },
            "volume": {
                "$ref": "#/CalculationUnitVolumeFormat"
            },
            "angle": {
                "$ref": "#/AngleUnitFormat"
            }
        },
        "additionalProperties": false,
        "required": [
            "length",
            "area",
            "volume",
            "angle"
        ]
    })";
}

static GS::UniString ConvertAPILengthType (API_LengthTypeID apiLengthUnit)
{
    switch (apiLengthUnit) {
        case API_LengthTypeID::Meter: return "Meter";
        case API_LengthTypeID::Decimeter: return "Decimeter";
        case API_LengthTypeID::Centimeter: return "Centimeter";
        case API_LengthTypeID::Millimeter: return "Millimeter";
        case API_LengthTypeID::FootFracInch: return "FootFracInch";
        case API_LengthTypeID::FootDecInch: return "FootDecInch";
        case API_LengthTypeID::DecFoot: return "DecFoot";
        case API_LengthTypeID::FracInch: return "FracInch";
        case API_LengthTypeID::DecInch: return "DecInch";
        default: return "Unknown";
    }
}

static GS::UniString ConvertAPIAreaType (API_AreaTypeID apiAreaUnit)
{
    switch (apiAreaUnit) {
        case API_AreaTypeID::SquareMeter: return "SquareMeter";
        case API_AreaTypeID::SquareCentimeter: return "SquareCentimeter";
        case API_AreaTypeID::SquareMillimeter: return "SquareMillimeter";
        case API_AreaTypeID::SquareFoot: return "SquareFoot";
        case API_AreaTypeID::SquareInch: return "SquareInch";
        default: return "Unknown";
    }
}

static GS::UniString ConvertAPIVolumeType (API_VolumeTypeID apiVolumeUnit)
{
    switch (apiVolumeUnit) {
        case API_VolumeTypeID::CubicMeter: return "CubicMeter";
        case API_VolumeTypeID::Liter: return "Liter";
        case API_VolumeTypeID::CubicCentimeter: return "CubicCentimeter";
        case API_VolumeTypeID::CubicMillimeter: return "CubicMillimeter";
        case API_VolumeTypeID::CubicFoot: return "CubicFoot";
        case API_VolumeTypeID::CubicInch: return "CubicInch";
        case API_VolumeTypeID::CubicYard: return "CubicYard";
        case API_VolumeTypeID::Gallon: return "Gallon";
        default: return "Unknown";
    }
}

static GS::UniString ConvertAPIAngleType (API_AngleTypeID apiAngleUnit)
{
    switch (apiAngleUnit) {
        case API_AngleTypeID::DecimalDegree: return "DecimalDegree";
        case API_AngleTypeID::DegreeMinSec: return "DegreeMinSec";
        case API_AngleTypeID::Grad: return "Grad";
        case API_AngleTypeID::Radian: return "Radian";
        case API_AngleTypeID::Surveyors: return "Surveyors";
        default: return "Unknown";
    }
}

static GS::UniString ConvertAPIExtraAccuracyType (API_ExtraAccuracyID apiExtraAccuracy)
{
    switch (apiExtraAccuracy) {
        case API_ExtraAccuracyID::APIExtAc_Off: return "Off";
        case API_ExtraAccuracyID::APIExtAc_Small5: return "ShowSmall5";
        case API_ExtraAccuracyID::APIExtAc_Small25: return "ShowSmall25";
        case API_ExtraAccuracyID::APIExtAc_Small1: return "ShowSmall1";
        case API_ExtraAccuracyID::APIExtAc_Small01: return "ShowSmall01";
        case API_ExtraAccuracyID::APIExtAc_Fractions: return "InchCaseFractions";
        default: return "Unknown";
    }
}

static GS::ObjectState CreateCalculationUnitsObjectState (const API_CalcUnitPrefs& unitPrefs)
{
    return GS::ObjectState (
        "length", GS::ObjectState (
            "unit", ConvertAPILengthType (unitPrefs.length.unit),
            "accuracy", ConvertAPIExtraAccuracyType (unitPrefs.length.accuracy),
            "decimals", unitPrefs.length.decimals),
        "area", GS::ObjectState (
            "unit", ConvertAPIAreaType (unitPrefs.area.unit),
            "accuracy", ConvertAPIExtraAccuracyType (unitPrefs.area.accuracy),
            "decimals", unitPrefs.area.decimals),
        "volume", GS::ObjectState (
            "unit", ConvertAPIVolumeType (unitPrefs.volume.unit),
            "accuracy", ConvertAPIExtraAccuracyType (unitPrefs.volume.accuracy),
            "decimals", unitPrefs.volume.decimals),
        "angle", GS::ObjectState (
            "unit", ConvertAPIAngleType (unitPrefs.angle.unit),
            "decimals", unitPrefs.angle.decimals,
            "accuracy", unitPrefs.angle.accuracy));
}

GetDimensionStandardsCommand::GetDimensionStandardsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetDimensionStandardsCommand::GetName () const
{
    return "GetDimensionStandards";
}

GS::Optional<GS::UniString> GetDimensionStandardsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "name": {
                "type": "string",
                "description": "Only the dimension standard with this name is returned (case-sensitive). The list is empty when no standard has this name."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetDimensionStandardsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "dimensionStandards": {
                "type": "array",
                "items": {
                    "$ref": "#/DimensionStandard"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "dimensionStandards"
        ]
    })";
}

#ifdef ServerMainVers_2700
static GS::ObjectState ConvertAPILengthDimFormat (const API_LengthDimFormat& format)
{
    return GS::ObjectState (
        "unit", ConvertAPILengthType (format.unit),
        "decimals", format.lenDecimals,
        "showSmall5", static_cast<Int32> (format.showSmall5),
        "roundInch", format.roundInch,
        "showZeroWhole", static_cast<bool> (format.show0Whole),
        "showZeroInch", static_cast<Int32> (format.show0Inch),
        "hideZeroDecimals", static_cast<bool> (format.hide0Dec));
}
#endif

GS::ObjectState GetDimensionStandardsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::UniString nameFilter;
    const bool hasNameFilter = parameters.Get ("name", nameFilter);

    UInt32 count = 0;
    GSErrCode err = ACAPI_Navigator_DimStand_GetNum (count);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the number of dimension standards.");
    }

    GS::ObjectState response;
    const auto& dimensionStandards = response.AddList<GS::ObjectState> ("dimensionStandards");

    for (UInt32 i = 1; i <= count; ++i) {
        GS::UniString name;
        API_DimensionStandardsType dimStand = {};
        dimStand.head.index = i;
        dimStand.head.uniStringNamePtr = &name;

        if (ACAPI_Navigator_DimStand_Get (dimStand) != NoError) {
            continue;
        }
        if (hasNameFilter && name != nameFilter) {
            continue;
        }

        const API_DimensionPrefs& dim = dimStand.dim;
        dimensionStandards (GS::ObjectState (
            "index", static_cast<Int32> (i),
            "name", name,
            "settings", GS::ObjectState (
                "linear", ConvertAPILengthDimFormat (dim.linear),
                "angle", GS::ObjectState (
                    "unit", ConvertAPIAngleType (dim.angle.unit),
                    "decimals", dim.angle.angleDecimals,
                    "accuracy", dim.angle.angleAccuracy,
                    "hideZeroDecimals", static_cast<bool> (dim.angle.hide0Dec)),
                "radial", ConvertAPILengthDimFormat (dim.radial),
                "level", ConvertAPILengthDimFormat (dim.level),
                "elevation", ConvertAPILengthDimFormat (dim.elevation),
                "doorWindow", ConvertAPILengthDimFormat (dim.doorwindow),
                "parapet", ConvertAPILengthDimFormat (dim.parapet),
                "area", GS::ObjectState (
                    "unit", ConvertAPIAreaType (dim.area.unit),
                    "decimals", dim.area.lenDecimals,
                    "hideZeroDecimals", static_cast<bool> (dim.area.hide0Dec)))));
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

GetExportToleranceCommand::GetExportToleranceCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String GetExportToleranceCommand::GetName () const
{
    return "GetExportTolerance";
}

GS::Optional<GS::UniString> GetExportToleranceCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "arcTolerance": {
                "type": "number",
                "description": "The largest distance allowed between an arc and the straight segments that replace it when Archicad segments curves for export, in meters."
            }
        },
        "additionalProperties": false,
        "required": [
            "arcTolerance"
        ]
    })";
}

GS::ObjectState GetExportToleranceCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    double arcDiff = 0.0;
    const GSErrCode err = ACAPI_ProjectSetting_GetExportTolerance (&arcDiff);
    if (err == APIERR_NOTSUPPORTED) {
        // Archicad documents APIERR_NOTSUPPORTED for this function as "Not at export":
        // the tolerance only exists while an export (a file format add-on's save) runs.
        return CreateErrorResponse (err, "Archicad provides the export tolerance only while an export is in progress, and no export is in progress now.");
    }
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the export tolerance.");
    }

    return GS::ObjectState ("arcTolerance", arcDiff);
}

static GS::Optional<GS::ObjectState> GetLast3DDefaultLevelsElemTypes (const GS::ObjectState& parameters, GS::Array<API_ElemTypeID>& typeIDs)
{
    GS::Array<GS::UniString> elementTypes;
    parameters.Get ("elementTypes", elementTypes);
    if (elementTypes.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "elementTypes must contain at least one element type.");
    }

    for (const GS::UniString& elementTypeStr : elementTypes) {
        const API_ElemTypeID typeID = GetElementTypeFromNonLocalizedName (elementTypeStr);
        if (typeID == API_ZombieElemID) {
            return CreateErrorResponse (APIERR_BADPARS,
                GS::UniString::Printf ("Invalid elementType '%T'.", elementTypeStr.ToPrintf ()));
        }
        typeIDs.Push (typeID);
    }
    return {};
}

GetLast3DDefaultLevelsCommand::GetLast3DDefaultLevelsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetLast3DDefaultLevelsCommand::GetName () const
{
    return "GetLast3DDefaultLevels";
}

GS::Optional<GS::UniString> GetLast3DDefaultLevelsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementTypes": {
                "type": "array",
                "description": "The element types to get the last 3D default level of.",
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

GS::Optional<GS::UniString> GetLast3DDefaultLevelsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "levels": {
                "type": "array",
                "description": "The last 3D default level of each element type, in the order of elementTypes, in meters.",
                "items": {
                    "type": "number"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "levels"
        ]
    })";
}

GS::ObjectState GetLast3DDefaultLevelsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<API_ElemTypeID> typeIDs;
    const GS::Optional<GS::ObjectState> badInput = GetLast3DDefaultLevelsElemTypes (parameters, typeIDs);
    if (badInput.HasValue ()) {
        return *badInput;
    }

    GS::Array<double> levels;
    const GSErrCode err = TAPIR_ProjectSetting_GetLast3DDefLevels (typeIDs, levels);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the last 3D default levels.");
    }
    if (levels.GetSize () != typeIDs.GetSize ()) {
        return CreateErrorResponse (APIERR_GENERAL,
            GS::UniString::Printf ("Archicad returned %u levels for %u element types.", levels.GetSize (), typeIDs.GetSize ()));
    }

    GS::ObjectState response;
    const auto& levelsList = response.AddList<double> ("levels");
    for (const double level : levels) {
        levelsList (level);
    }
    return response;
}

SetLast3DDefaultLevelsCommand::SetLast3DDefaultLevelsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetLast3DDefaultLevelsCommand::GetName () const
{
    return "SetLast3DDefaultLevels";
}

GS::Optional<GS::UniString> SetLast3DDefaultLevelsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementTypes": {
                "type": "array",
                "description": "The element types to set the last 3D default level of.",
                "items": {
                    "$ref": "#/ElementType"
                },
                "minItems": 1
            },
            "levels": {
                "type": "array",
                "description": "The new last 3D default level of each element type, in the order of elementTypes, in meters.",
                "items": {
                    "type": "number"
                },
                "minItems": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "elementTypes",
            "levels"
        ]
    })";
}

GS::Optional<GS::UniString> SetLast3DDefaultLevelsCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState SetLast3DDefaultLevelsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<API_ElemTypeID> typeIDs;
    const GS::Optional<GS::ObjectState> badInput = GetLast3DDefaultLevelsElemTypes (parameters, typeIDs);
    if (badInput.HasValue ()) {
        return CreateFailedExecutionResult (*badInput);
    }

    GS::Array<double> levels;
    GetDoubleList (parameters, "levels", levels);
    if (levels.GetSize () != typeIDs.GetSize ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "levels must contain one level for each of elementTypes.");
    }

    const GSErrCode err = ACAPI_CallUndoableCommand ("Set Last 3D Default Levels", [&] () -> GSErrCode {
        return TAPIR_ProjectSetting_SetLast3DDefLevels (typeIDs, levels);
    });
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to set the last 3D default levels.");
    }

    return CreateSuccessfulExecutionResult ();
}

GS::ObjectState GetCalculationUnitsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    API_CalcUnitPrefs unitPrefs = {};
    ACAPI_ProjectSetting_GetPreferences (&unitPrefs, APIPrefs_CalcUnitsID);

    return CreateCalculationUnitsObjectState (unitPrefs);
}

// Project preferences (Options > Project Preferences)
//
// Every page is one DevKit struct, read whole with ACAPI_ProjectSetting_GetPreferences
// and written back whole with ACAPI_ProjectSetting_SetPreferences. So SetProjectPreferences
// reads the page first, changes only the fields it was given and keeps the rest as it is.
// The names of the units are the ones GetCalculationUnits answers with, parsed back here.
// Writing a page back needs ACAPI_ProjectSetting_SetPreferences, which Archicad 27
// introduced (ACAPI_Environment has no set-preferences function before it), so
// SetProjectPreferences is available from Archicad 27.

static GS::ObjectState CreateWorkingUnitsObjectState (const API_WorkingUnitPrefs& prefs)
{
    return GS::ObjectState (
        "length", GS::ObjectState (
            "unit", ConvertAPILengthType (prefs.lengthUnit),
            "decimals", prefs.lenDecimals,
            "roundInch", prefs.roundInch),
        "area", GS::ObjectState (
            "unit", ConvertAPIAreaType (prefs.areaUnit),
            "decimals", prefs.areaDecimals),
        "volume", GS::ObjectState (
            "unit", ConvertAPIVolumeType (prefs.volumeUnit),
            "decimals", prefs.volumeDecimals),
        "angle", GS::ObjectState (
            "unit", ConvertAPIAngleType (prefs.angleUnit),
            "decimals", prefs.angleDecimals,
            "accuracy", prefs.angleAccuracy));
}

// The flag fields of the dimension formats are bool or char in the DevKit, answered as booleans.
static GS::ObjectState CreateLengthDimFormatObjectState (const API_LengthDimFormat& format)
{
    return GS::ObjectState (
        "unit", ConvertAPILengthType (format.unit),
        "decimals", format.lenDecimals,
        "roundInch", format.roundInch,
        "accuracy", ConvertAPIExtraAccuracyType (static_cast<API_ExtraAccuracyID> (format.showSmall5)),
        "showZeroWhole", format.show0Whole != 0,
        "showZeroInch", format.show0Inch != 0,
        "hideZeroDecimals", format.hide0Dec != 0);
}

static GS::ObjectState CreateAngleDimFormatObjectState (const API_AngleDimFormat& format)
{
    return GS::ObjectState (
        "unit", ConvertAPIAngleType (format.unit),
        "decimals", format.angleDecimals,
        "hideZeroDecimals", format.hide0Dec != 0);
}

static GS::ObjectState CreateAreaDimFormatObjectState (const API_AreaDimFormat& format)
{
    return GS::ObjectState (
        "unit", ConvertAPIAreaType (format.unit),
        "decimals", format.lenDecimals,
        "hideZeroDecimals", format.hide0Dec != 0);
}

static GS::ObjectState CreateDimensionsObjectState (const API_DimensionPrefs& prefs)
{
    return GS::ObjectState (
        "dimensionStandardIndex", prefs.index,
        "linear", CreateLengthDimFormatObjectState (prefs.linear),
        "angle", CreateAngleDimFormatObjectState (prefs.angle),
        "radial", CreateLengthDimFormatObjectState (prefs.radial),
        "level", CreateLengthDimFormatObjectState (prefs.level),
        "elevation", CreateLengthDimFormatObjectState (prefs.elevation),
        "doorWindow", CreateLengthDimFormatObjectState (prefs.doorwindow),
        "parapet", CreateLengthDimFormatObjectState (prefs.parapet),
        "area", CreateAreaDimFormatObjectState (prefs.area));
}

// The Zones page (API_ZonePrefs). Up to ZoneHeightLimitCount ceiling height limits
// (roomHeightLimits, nLowAreas of them in use) split a zone into height ranges, each
// reduced in the calculated area by its own percent (roomRedPercents: one per limit and
// a last one for the area above the highest limit). The wall inset (niche) sizes of the
// dialog are not in the struct, so the page has only the low ceiling area reduction.
static const UIndex ZoneHeightLimitCount = 3;

static GS::ObjectState CreateZonesObjectState (const API_ZonePrefs& prefs)
{
    GS::ObjectState lowCeilingAreaReduction;
    lowCeilingAreaReduction.Add ("activeHeightLimits", static_cast<Int32> (prefs.nLowAreas));
    const auto& heightLimitAdder = lowCeilingAreaReduction.AddList<GS::ObjectState> ("heightLimits");
    for (UIndex i = 0; i < ZoneHeightLimitCount; ++i) {
        heightLimitAdder (GS::ObjectState (
            "height", prefs.roomHeightLimits[i],
            "reductionPercent", prefs.roomRedPercents[i]));
    }
    lowCeilingAreaReduction.Add ("reductionPercentAboveHeightLimits", prefs.roomRedPercents[ZoneHeightLimitCount]);

    return GS::ObjectState ("lowCeilingAreaReduction", lowCeilingAreaReduction);
}

// The Reference Levels page (API_RefLevelsPrefs): two named levels, each with its
// elevation from Project Zero. ACAPI_ProjectSetting_GetPreferences sets the name
// pointers to strings Archicad keeps, so they are only read, never freed (as in the
// DevKit's Environment_Control example).
static GS::ObjectState CreateReferenceLevelObjectState (const GS::UniString* name, double elevation)
{
    return GS::ObjectState (
        "name", name != nullptr ? *name : GS::UniString (),
        "elevation", elevation);
}

static GS::ObjectState CreateReferenceLevelsObjectState (const API_RefLevelsPrefs& prefs)
{
    return GS::ObjectState (
        "level1", CreateReferenceLevelObjectState (prefs.level1UStr, prefs.level1val),
        "level2", CreateReferenceLevelObjectState (prefs.level2UStr, prefs.level2val));
}

// The Floor Plan Cut Plane Settings (API_FloorPlanCutDefinition): the cut plane height
// from the current story, the top and bottom of the floor plan range (each a story
// relative to the current story and an offset from it) and the absolute display limit.
static GS::ObjectState CreateFloorPlanCutPlaneObjectState (const API_FloorPlanCutDefinition& prefs)
{
    return GS::ObjectState (
        "cutPlaneHeight", prefs.currCutLevel,
        "topLevel", GS::ObjectState (
            "relativeStory", static_cast<Int32> (prefs.topCutBaseStoryRelInd),
            "offset", prefs.topCutLevel),
        "bottomLevel", GS::ObjectState (
            "relativeStory", static_cast<Int32> (prefs.bottomCutBaseStoryRelInd),
            "offset", prefs.bottomCutLevel),
        "absoluteDisplayLimit", prefs.fixLevel2Absolute0);
}

// The Legacy page (API_LegacyPrefs): the column intersection priority, the line types of
// construction elements shown above and below their home story, the roof contour display
// and two switches. The line types are answered as attribute ids.
static GS::UniString ConvertRoofContourDisplay (API_RoofContourDisplay display)
{
    switch (display) {
        case APIRoofDisplay_OnlyTheTopSurfaceOldWay: return "OnlyTheTopSurface";
        case APIRoofDisplay_AllVisibleContours:
        default:                                     return "AllVisibleContours";
    }
}

static GS::ObjectState CreateLegacyObjectState (const API_LegacyPrefs& prefs)
{
    return GS::ObjectState (
        "columnIntersectionPriority", static_cast<Int32> (prefs.coluConnPriority),
        "aboveHomeStoryLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, prefs.aboveLineType)),
        "belowHomeStoryLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, prefs.belowLineType)),
        "roofContourDisplay", ConvertRoofContourDisplay (prefs.roofContourDisplay),
        "useLegacyIntersections", prefs.useLegacyIntersections,
        "hideZonesOnSections", prefs.hideZonesOnSections);
}

// The Imaging and Calculation page of the Work Environment (API_ImagingAndCalcPrefs).
// The report level and the listing of selected elements are the APIReportLevel_* and
// APICalcSelElems_* values, answered by name.
static GS::UniString ConvertReportLevel (short reportLevel)
{
    switch (reportLevel) {
        case APIReportLevel_Brief:    return "Brief";
        case APIReportLevel_Short:    return "Short";
        case APIReportLevel_Detailed: return "Detailed";
        case APIReportLevel_Full:     return "Full";
        case APIReportLevel_No:
        default:                      return "No";
    }
}

static GS::UniString ConvertSelectedElementsListing (short selElemsListing)
{
    switch (selElemsListing) {
        case APICalcSelElems_ListAll:    return "ListAll";
        case APICalcSelElems_UseFilters: return "UseFilters";
        case APICalcSelElems_ShowAlert:
        default:                         return "ShowAlert";
    }
}

static GS::ObjectState CreateImagingAndCalculationObjectState (const API_ImagingAndCalcPrefs& prefs)
{
    return GS::ObjectState (
        "autoRebuild3D", prefs.autoRebuild3D,
        "activate3DOnChange", prefs.activate3DOnChange,
        "keepZoomedSection", prefs.keepZoomedSection,
        "showProgressWindow", prefs.showProgressWindow,
        "interruptOnError", prefs.interruptOnError,
        "progressSounds", prefs.progressSounds,
        "generate3DReport", prefs.generate3DReport,
        "reportLevel", ConvertReportLevel (prefs.reportLevel),
        "selectedElementsListing", ConvertSelectedElementsListing (prefs.selElemsListing));
}

// The Layouts page (API_LayoutsPrefs).
static GS::ObjectState CreateLayoutsObjectState (const API_LayoutsPrefs& prefs)
{
    return GS::ObjectState (
        "masterItemsColor", GS::ObjectState ("red", prefs.masterColor.f_red, "green", prefs.masterColor.f_green, "blue", prefs.masterColor.f_blue),
        "useOwnMasterItemsColor", prefs.useOwnMasterColor,
        "adjustDrawingFrameToViewZoom", prefs.adjustDrawingFrameToViewZoom);
}

// The Data Safety page (API_SafetyPrefs): ACAPI_ProjectSetting_GetPreferences allocates
// the temporary folder's location, which the caller deletes (as in the DevKit's
// Environment_Control example). ACAPI_ProjectSetting_SetPreferences refuses this page.
static GSErrCode GetDataSafetyObjectState (GS::ObjectState& result)
{
    API_SafetyPrefs prefs = {};
    const GSErrCode err = ACAPI_ProjectSetting_GetPreferences (&prefs, APIPrefs_DataSafetyID);
    if (err != NoError) {
        return err;
    }

    GS::UniString temporaryFolder;
    if (prefs.tempFolder != nullptr) {
        prefs.tempFolder->ToPath (&temporaryFolder);
        delete prefs.tempFolder;
    }

    result = GS::ObjectState ("temporaryFolder", temporaryFolder);
    return NoError;
}

// The Calculation Rules page (API_CalcRulesPrefs): the conditional element rules and the
// fill sets Archicad counts as insulation and air fills. The fills are answered as
// attribute ids, the element types of a rule by their non-localized names.
static GS::UniString ConvertConditionalElementPropertyType (API_ConditionalElementPropertyTypeID propertyType)
{
    switch (propertyType) {
        case APIConditionalElementPropertyType_Surface: return "Surface";
        case APIConditionalElementPropertyType_Length:  return "Length";
        case APIConditionalElementPropertyType_Volume:
        default:                                        return "Volume";
    }
}

// The element types of a rule are API_ElemType from Archicad 26, API_ElemTypeID before.
#ifdef ServerMainVers_2600
static API_ElemTypeID GetCalculationRuleElementTypeID (const API_ElemType& elemType)
{
    return elemType.typeID;
}
#else
static API_ElemTypeID GetCalculationRuleElementTypeID (API_ElemTypeID elemType)
{
    return elemType;
}
#endif

static GS::Array<GS::ObjectState> CreateFillAttributeIds (const GS::HashSet<API_AttributeIndex>& fills)
{
    GS::Array<GS::ObjectState> attributeIds;
    for (const API_AttributeIndex& fill : fills) {
        attributeIds.Push (GS::ObjectState ("attributeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_FilltypeID, fill))));
    }
    return attributeIds;
}

static GS::ObjectState CreateCalculationRulesObjectState (const API_CalcRulesPrefs& prefs)
{
    GS::Array<GS::ObjectState> elementRules;
    for (const API_ConditionalElementRule& rule : prefs.elementRules) {
        GS::Array<GS::UniString> elementTypes;
        for (const auto& elemType : rule.elementTypes) {
            elementTypes.Push (GetElementTypeNonLocalizedName (GetCalculationRuleElementTypeID (elemType)));
        }
        elementRules.Push (GS::ObjectState (
            "propertyType", ConvertConditionalElementPropertyType (rule.propertyType),
            "holeLimit", rule.holeLimit,
            "elementTypes", elementTypes));
    }

    return GS::ObjectState (
        "elementRules", elementRules,
        "wallInsulationFills", CreateFillAttributeIds (prefs.wallInsulationFills),
        "wallAirFills", CreateFillAttributeIds (prefs.wallAirFills),
        "roofInsulationFills", CreateFillAttributeIds (prefs.roofInsulationFills),
        "shellInsulationFills", CreateFillAttributeIds (prefs.shellInsulationFills));
}

#ifdef ServerMainVers_2700

template <typename EnumType>
static bool ParseEnumByName (const GS::UniString& str, std::initializer_list<EnumType> values, GS::UniString (*toString) (EnumType), EnumType& result)
{
    for (EnumType value : values) {
        if (toString (value) == str) {
            result = value;
            return true;
        }
    }
    return false;
}

static bool ParseAPILengthType (const GS::UniString& str, API_LengthTypeID& result)
{
    return ParseEnumByName (str, {
        API_LengthTypeID::Meter,
        API_LengthTypeID::Decimeter,
        API_LengthTypeID::Centimeter,
        API_LengthTypeID::Millimeter,
        API_LengthTypeID::FootFracInch,
        API_LengthTypeID::FootDecInch,
        API_LengthTypeID::DecFoot,
        API_LengthTypeID::FracInch,
        API_LengthTypeID::DecInch
    }, ConvertAPILengthType, result);
}

static bool ParseAPIAreaType (const GS::UniString& str, API_AreaTypeID& result)
{
    return ParseEnumByName (str, {
        API_AreaTypeID::SquareMeter,
        API_AreaTypeID::SquareCentimeter,
        API_AreaTypeID::SquareMillimeter,
        API_AreaTypeID::SquareFoot,
        API_AreaTypeID::SquareInch
    }, ConvertAPIAreaType, result);
}

static bool ParseAPIVolumeType (const GS::UniString& str, API_VolumeTypeID& result)
{
    return ParseEnumByName (str, {
        API_VolumeTypeID::CubicMeter,
        API_VolumeTypeID::Liter,
        API_VolumeTypeID::CubicCentimeter,
        API_VolumeTypeID::CubicMillimeter,
        API_VolumeTypeID::CubicFoot,
        API_VolumeTypeID::CubicInch,
        API_VolumeTypeID::CubicYard,
        API_VolumeTypeID::Gallon
    }, ConvertAPIVolumeType, result);
}

static bool ParseAPIAngleType (const GS::UniString& str, API_AngleTypeID& result)
{
    return ParseEnumByName (str, {
        API_AngleTypeID::DecimalDegree,
        API_AngleTypeID::DegreeMinSec,
        API_AngleTypeID::Grad,
        API_AngleTypeID::Radian,
        API_AngleTypeID::Surveyors
    }, ConvertAPIAngleType, result);
}

static bool ParseAPIExtraAccuracyType (const GS::UniString& str, API_ExtraAccuracyID& result)
{
    return ParseEnumByName (str, {
        API_ExtraAccuracyID::APIExtAc_Off,
        API_ExtraAccuracyID::APIExtAc_Small5,
        API_ExtraAccuracyID::APIExtAc_Small25,
        API_ExtraAccuracyID::APIExtAc_Small1,
        API_ExtraAccuracyID::APIExtAc_Small01,
        API_ExtraAccuracyID::APIExtAc_Fractions
    }, ConvertAPIExtraAccuracyType, result);
}

// Reads an integer field of the preferences from `os`, into the (mostly short) struct field.
template <typename IntType>
static bool GetPreferenceIntegerField (const GS::ObjectState& os, const char* key, IntType& target)
{
    Int32 value = 0;
    if (!os.Get (key, value)) {
        return false;
    }
    target = static_cast<IntType> (value);
    return true;
}

// Reads a boolean field of the preferences from `os`, into the bool or char struct field.
template <typename FlagType>
static bool GetPreferenceFlagField (const GS::ObjectState& os, const char* key, FlagType& target)
{
    bool value = false;
    if (!os.Get (key, value)) {
        return false;
    }
    target = static_cast<FlagType> (value ? 1 : 0);
    return true;
}

// Reads the "unit" field of a unit object into `target`, with the parser of its unit type.
// Returns the error message for a name no unit has, NoValue otherwise.
template <typename UnitType>
static GS::Optional<GS::UniString> GetPreferenceUnitField (const GS::ObjectState& os, const char* quantity, bool (*parse) (const GS::UniString&, UnitType&), UnitType& target, bool& changed)
{
    GS::UniString unitStr;
    if (!os.Get ("unit", unitStr)) {
        return GS::NoValue;
    }
    if (!parse (unitStr, target)) {
        return GS::UniString ("Unknown ") + quantity + " unit: " + unitStr;
    }
    changed = true;
    return GS::NoValue;
}

static GS::Optional<GS::UniString> GetPreferenceAccuracyField (const GS::ObjectState& os, const char* quantity, API_ExtraAccuracyID& target, bool& changed)
{
    GS::UniString accuracyStr;
    if (!os.Get ("accuracy", accuracyStr)) {
        return GS::NoValue;
    }
    if (!ParseAPIExtraAccuracyType (accuracyStr, target)) {
        return GS::UniString ("Unknown ") + quantity + " accuracy: " + accuracyStr;
    }
    changed = true;
    return GS::NoValue;
}

// --- Working Units page

// The Apply functions change the fields of `prefs` that `os` gives and set `changed`
// when there was one. They return the error message for a value that cannot be
// applied, NoValue otherwise.
static GS::Optional<GS::UniString> ApplyWorkingUnits (const GS::ObjectState& os, API_WorkingUnitPrefs& prefs, bool& changed)
{
    GS::Optional<GS::UniString> error;

    GS::ObjectState length;
    if (os.Get ("length", length)) {
        error = GetPreferenceUnitField (length, "length", ParseAPILengthType, prefs.lengthUnit, changed);
        if (error.HasValue ()) {
            return error;
        }
        changed |= GetPreferenceIntegerField (length, "decimals", prefs.lenDecimals);
        changed |= GetPreferenceIntegerField (length, "roundInch", prefs.roundInch);
    }

    GS::ObjectState area;
    if (os.Get ("area", area)) {
        error = GetPreferenceUnitField (area, "area", ParseAPIAreaType, prefs.areaUnit, changed);
        if (error.HasValue ()) {
            return error;
        }
        changed |= GetPreferenceIntegerField (area, "decimals", prefs.areaDecimals);
    }

    GS::ObjectState volume;
    if (os.Get ("volume", volume)) {
        error = GetPreferenceUnitField (volume, "volume", ParseAPIVolumeType, prefs.volumeUnit, changed);
        if (error.HasValue ()) {
            return error;
        }
        changed |= GetPreferenceIntegerField (volume, "decimals", prefs.volumeDecimals);
    }

    GS::ObjectState angle;
    if (os.Get ("angle", angle)) {
        error = GetPreferenceUnitField (angle, "angle", ParseAPIAngleType, prefs.angleUnit, changed);
        if (error.HasValue ()) {
            return error;
        }
        changed |= GetPreferenceIntegerField (angle, "decimals", prefs.angleDecimals);
        changed |= GetPreferenceIntegerField (angle, "accuracy", prefs.angleAccuracy);
    }

    return GS::NoValue;
}

// --- Calculation Units page

static GS::Optional<GS::UniString> ApplyCalculationUnits (const GS::ObjectState& os, API_CalcUnitPrefs& prefs, bool& changed)
{
    GS::Optional<GS::UniString> error;

    GS::ObjectState length;
    if (os.Get ("length", length)) {
        error = GetPreferenceUnitField (length, "length", ParseAPILengthType, prefs.length.unit, changed);
        if (error.HasValue ()) {
            return error;
        }
        error = GetPreferenceAccuracyField (length, "length", prefs.length.accuracy, changed);
        if (error.HasValue ()) {
            return error;
        }
        changed |= GetPreferenceIntegerField (length, "decimals", prefs.length.decimals);
    }

    GS::ObjectState area;
    if (os.Get ("area", area)) {
        error = GetPreferenceUnitField (area, "area", ParseAPIAreaType, prefs.area.unit, changed);
        if (error.HasValue ()) {
            return error;
        }
        error = GetPreferenceAccuracyField (area, "area", prefs.area.accuracy, changed);
        if (error.HasValue ()) {
            return error;
        }
        changed |= GetPreferenceIntegerField (area, "decimals", prefs.area.decimals);
    }

    GS::ObjectState volume;
    if (os.Get ("volume", volume)) {
        error = GetPreferenceUnitField (volume, "volume", ParseAPIVolumeType, prefs.volume.unit, changed);
        if (error.HasValue ()) {
            return error;
        }
        error = GetPreferenceAccuracyField (volume, "volume", prefs.volume.accuracy, changed);
        if (error.HasValue ()) {
            return error;
        }
        changed |= GetPreferenceIntegerField (volume, "decimals", prefs.volume.decimals);
    }

    GS::ObjectState angle;
    if (os.Get ("angle", angle)) {
        error = GetPreferenceUnitField (angle, "angle", ParseAPIAngleType, prefs.angle.unit, changed);
        if (error.HasValue ()) {
            return error;
        }
        changed |= GetPreferenceIntegerField (angle, "decimals", prefs.angle.decimals);
        changed |= GetPreferenceIntegerField (angle, "accuracy", prefs.angle.accuracy);
    }

    return GS::NoValue;
}

// --- Dimensions page

static GS::Optional<GS::UniString> ApplyLengthDimFormat (const GS::ObjectState& os, const char* name, API_LengthDimFormat& format, bool& changed)
{
    GS::Optional<GS::UniString> error = GetPreferenceUnitField (os, name, ParseAPILengthType, format.unit, changed);
    if (error.HasValue ()) {
        return error;
    }

    API_ExtraAccuracyID accuracy = static_cast<API_ExtraAccuracyID> (format.showSmall5);
    error = GetPreferenceAccuracyField (os, name, accuracy, changed);
    if (error.HasValue ()) {
        return error;
    }
    format.showSmall5 = static_cast<decltype (format.showSmall5)> (accuracy);

    changed |= GetPreferenceIntegerField (os, "decimals", format.lenDecimals);
    changed |= GetPreferenceIntegerField (os, "roundInch", format.roundInch);
    changed |= GetPreferenceFlagField (os, "showZeroWhole", format.show0Whole);
    changed |= GetPreferenceFlagField (os, "showZeroInch", format.show0Inch);
    changed |= GetPreferenceFlagField (os, "hideZeroDecimals", format.hide0Dec);

    return GS::NoValue;
}

static GS::Optional<GS::UniString> ApplyAngleDimFormat (const GS::ObjectState& os, API_AngleDimFormat& format, bool& changed)
{
    const GS::Optional<GS::UniString> error = GetPreferenceUnitField (os, "angle dimension", ParseAPIAngleType, format.unit, changed);
    if (error.HasValue ()) {
        return error;
    }

    changed |= GetPreferenceIntegerField (os, "decimals", format.angleDecimals);
    changed |= GetPreferenceFlagField (os, "hideZeroDecimals", format.hide0Dec);

    return GS::NoValue;
}

static GS::Optional<GS::UniString> ApplyAreaDimFormat (const GS::ObjectState& os, API_AreaDimFormat& format, bool& changed)
{
    const GS::Optional<GS::UniString> error = GetPreferenceUnitField (os, "area dimension", ParseAPIAreaType, format.unit, changed);
    if (error.HasValue ()) {
        return error;
    }

    changed |= GetPreferenceIntegerField (os, "decimals", format.lenDecimals);
    changed |= GetPreferenceFlagField (os, "hideZeroDecimals", format.hide0Dec);

    return GS::NoValue;
}

static GS::Optional<GS::UniString> ApplyDimensions (const GS::ObjectState& os, API_DimensionPrefs& prefs, bool& changed)
{
    changed |= GetPreferenceIntegerField (os, "dimensionStandardIndex", prefs.index);

    struct LengthDimFormatField {
        const char* key;
        const char* name;
        API_LengthDimFormat API_DimensionPrefs::* format;
    };
    static const LengthDimFormatField lengthDimFormatFields[] = {
        { "linear", "linear dimension", &API_DimensionPrefs::linear },
        { "radial", "radial dimension", &API_DimensionPrefs::radial },
        { "level", "level dimension", &API_DimensionPrefs::level },
        { "elevation", "elevation dimension", &API_DimensionPrefs::elevation },
        { "doorWindow", "door/window dimension", &API_DimensionPrefs::doorwindow },
        { "parapet", "sill height dimension", &API_DimensionPrefs::parapet }
    };

    GS::Optional<GS::UniString> error;
    for (const LengthDimFormatField& field : lengthDimFormatFields) {
        GS::ObjectState format;
        if (os.Get (field.key, format)) {
            error = ApplyLengthDimFormat (format, field.name, prefs.*(field.format), changed);
            if (error.HasValue ()) {
                return error;
            }
        }
    }

    GS::ObjectState angle;
    if (os.Get ("angle", angle)) {
        error = ApplyAngleDimFormat (angle, prefs.angle, changed);
        if (error.HasValue ()) {
            return error;
        }
    }

    GS::ObjectState area;
    if (os.Get ("area", area)) {
        error = ApplyAreaDimFormat (area, prefs.area, changed);
        if (error.HasValue ()) {
            return error;
        }
    }

    return GS::NoValue;
}

// Archicad 29 answers NoError to a written Dimensions page but may keep the formats of
// the page as they were (#3428): the formats follow the dimension standard, which no
// API function changes. So the page is read back after writing, and every given field
// that kept its old value is named here.
static void CollectUnappliedLengthDimFormatFields (const GS::ObjectState& os, const GS::UniString& key, const API_LengthDimFormat& wanted, const API_LengthDimFormat& got, GS::Array<GS::UniString>& fields)
{
    const auto check = [&] (const char* name, bool differs) {
        if (differs && os.Contains (name)) {
            fields.Push (key + "." + name);
        }
    };
    check ("unit", wanted.unit != got.unit);
    check ("decimals", wanted.lenDecimals != got.lenDecimals);
    check ("roundInch", wanted.roundInch != got.roundInch);
    check ("accuracy", wanted.showSmall5 != got.showSmall5);
    check ("showZeroWhole", (wanted.show0Whole != 0) != (got.show0Whole != 0));
    check ("showZeroInch", (wanted.show0Inch != 0) != (got.show0Inch != 0));
    check ("hideZeroDecimals", (wanted.hide0Dec != 0) != (got.hide0Dec != 0));
}

static GS::Optional<GS::UniString> VerifyDimensions (const GS::ObjectState& os, const API_DimensionPrefs& wanted, const API_DimensionPrefs& got)
{
    GS::Array<GS::UniString> fields;
    if (os.Contains ("dimensionStandardIndex") && wanted.index != got.index) {
        fields.Push ("dimensionStandardIndex");
    }

    struct LengthDimFormatField {
        const char* key;
        API_LengthDimFormat API_DimensionPrefs::* format;
    };
    static const LengthDimFormatField lengthDimFormatFields[] = {
        { "linear", &API_DimensionPrefs::linear },
        { "radial", &API_DimensionPrefs::radial },
        { "level", &API_DimensionPrefs::level },
        { "elevation", &API_DimensionPrefs::elevation },
        { "doorWindow", &API_DimensionPrefs::doorwindow },
        { "parapet", &API_DimensionPrefs::parapet }
    };
    for (const LengthDimFormatField& field : lengthDimFormatFields) {
        GS::ObjectState format;
        if (os.Get (field.key, format)) {
            CollectUnappliedLengthDimFormatFields (format, field.key, wanted.*(field.format), got.*(field.format), fields);
        }
    }

    GS::ObjectState angle;
    if (os.Get ("angle", angle)) {
        if (wanted.angle.unit != got.angle.unit && angle.Contains ("unit")) {
            fields.Push ("angle.unit");
        }
        if (wanted.angle.angleDecimals != got.angle.angleDecimals && angle.Contains ("decimals")) {
            fields.Push ("angle.decimals");
        }
        if ((wanted.angle.hide0Dec != 0) != (got.angle.hide0Dec != 0) && angle.Contains ("hideZeroDecimals")) {
            fields.Push ("angle.hideZeroDecimals");
        }
    }

    GS::ObjectState area;
    if (os.Get ("area", area)) {
        if (wanted.area.unit != got.area.unit && area.Contains ("unit")) {
            fields.Push ("area.unit");
        }
        if (wanted.area.lenDecimals != got.area.lenDecimals && area.Contains ("decimals")) {
            fields.Push ("area.decimals");
        }
        if ((wanted.area.hide0Dec != 0) != (got.area.hide0Dec != 0) && area.Contains ("hideZeroDecimals")) {
            fields.Push ("area.hideZeroDecimals");
        }
    }

    if (fields.IsEmpty ()) {
        return GS::NoValue;
    }

    GS::UniString names;
    for (const GS::UniString& field : fields) {
        if (!names.IsEmpty ()) {
            names += ", ";
        }
        names += field;
    }
    return GS::UniString ("Archicad answered success but kept the previous value of these dimensions fields: ") + names +
        ". The Archicad API cannot change the formats of a dimension standard; set them in Options > Project Preferences > Dimensions. The other given fields were written.";
}

// --- Zones page

static GS::Optional<GS::UniString> ApplyZones (const GS::ObjectState& os, API_ZonePrefs& prefs, bool& changed)
{
    GS::ObjectState lowCeilingAreaReduction;
    if (os.Get ("lowCeilingAreaReduction", lowCeilingAreaReduction)) {
        Int32 activeHeightLimits = 0;
        if (lowCeilingAreaReduction.Get ("activeHeightLimits", activeHeightLimits)) {
            if (activeHeightLimits < 0 || activeHeightLimits > static_cast<Int32> (ZoneHeightLimitCount)) {
                return GS::UniString ("activeHeightLimits has to be between 0 and 3.");
            }
            prefs.nLowAreas = static_cast<decltype (prefs.nLowAreas)> (activeHeightLimits);
            changed = true;
        }

        // The given items change the limits of the same index; the rest keep their values.
        GS::Array<GS::ObjectState> heightLimits;
        if (lowCeilingAreaReduction.Get ("heightLimits", heightLimits)) {
            if (heightLimits.IsEmpty () || heightLimits.GetSize () > ZoneHeightLimitCount) {
                return GS::UniString ("heightLimits has to have 1 to 3 items.");
            }
            for (UIndex i = 0; i < heightLimits.GetSize (); ++i) {
                changed |= heightLimits[i].Get ("height", prefs.roomHeightLimits[i]);
                changed |= heightLimits[i].Get ("reductionPercent", prefs.roomRedPercents[i]);
            }
        }

        changed |= lowCeilingAreaReduction.Get ("reductionPercentAboveHeightLimits", prefs.roomRedPercents[ZoneHeightLimitCount]);
    }

    return GS::NoValue;
}

// --- Reference Levels page

// A changed name is kept in `nameStorage`, which has to live until the page is written;
// an unchanged name keeps the pointer Archicad gave.
static bool ApplyReferenceLevel (const GS::ObjectState& os, const char* key, GS::UniString*& name, double& elevation, GS::UniString& nameStorage)
{
    GS::ObjectState level;
    if (!os.Get (key, level)) {
        return false;
    }

    bool changed = false;
    if (level.Get ("name", nameStorage)) {
        name = &nameStorage;
        changed = true;
    }
    changed |= level.Get ("elevation", elevation);
    return changed;
}

// --- Floor Plan Cut Plane page

static GS::Optional<GS::UniString> ApplyFloorPlanCutLevel (const GS::ObjectState& os, const char* key, short& relativeStory, double& offset, bool& changed)
{
    GS::ObjectState level;
    if (!os.Get (key, level)) {
        return GS::NoValue;
    }

    Int32 relativeStoryValue = 0;
    if (level.Get ("relativeStory", relativeStoryValue)) {
        if (relativeStoryValue < -32768 || relativeStoryValue > 32767) {
            return GS::UniString (key) + ".relativeStory is out of range.";
        }
        relativeStory = static_cast<short> (relativeStoryValue);
        changed = true;
    }
    changed |= level.Get ("offset", offset);
    return GS::NoValue;
}

static GS::Optional<GS::UniString> ApplyFloorPlanCutPlane (const GS::ObjectState& os, API_FloorPlanCutDefinition& prefs, bool& changed)
{
    changed |= os.Get ("cutPlaneHeight", prefs.currCutLevel);

    GS::Optional<GS::UniString> error = ApplyFloorPlanCutLevel (os, "topLevel", prefs.topCutBaseStoryRelInd, prefs.topCutLevel, changed);
    if (error.HasValue ()) {
        return error;
    }
    error = ApplyFloorPlanCutLevel (os, "bottomLevel", prefs.bottomCutBaseStoryRelInd, prefs.bottomCutLevel, changed);
    if (error.HasValue ()) {
        return error;
    }

    changed |= os.Get ("absoluteDisplayLimit", prefs.fixLevel2Absolute0);
    return GS::NoValue;
}

// --- Legacy page

static GS::Optional<GS::UniString> ApplyLegacyLineType (const GS::ObjectState& os, const char* key, API_AttributeIndex& target, bool& changed)
{
    GS::ObjectState lineTypeId;
    if (!os.Get (key, lineTypeId)) {
        return GS::NoValue;
    }

    const API_Guid guid = GetGuidFromObjectState (lineTypeId);
    const API_AttributeIndex index = guid != APINULLGuid ? GetAttributeIndexFromGuid (API_LinetypeID, guid) : ACAPI_CreateAttributeIndex (-1);
    if (!index.IsPositive ()) {
        return GS::UniString (key) + " is not the attributeId of a line type of the project.";
    }
    target = index;
    changed = true;
    return GS::NoValue;
}

static GS::Optional<GS::UniString> ApplyLegacy (const GS::ObjectState& os, API_LegacyPrefs& prefs, bool& changed)
{
    changed |= GetPreferenceIntegerField (os, "columnIntersectionPriority", prefs.coluConnPriority);

    GS::Optional<GS::UniString> error = ApplyLegacyLineType (os, "aboveHomeStoryLineTypeId", prefs.aboveLineType, changed);
    if (error.HasValue ()) {
        return error;
    }
    error = ApplyLegacyLineType (os, "belowHomeStoryLineTypeId", prefs.belowLineType, changed);
    if (error.HasValue ()) {
        return error;
    }

    GS::UniString roofContourDisplay;
    if (os.Get ("roofContourDisplay", roofContourDisplay)) {
        if (roofContourDisplay == "AllVisibleContours") {
            prefs.roofContourDisplay = APIRoofDisplay_AllVisibleContours;
        } else if (roofContourDisplay == "OnlyTheTopSurface") {
            prefs.roofContourDisplay = APIRoofDisplay_OnlyTheTopSurfaceOldWay;
        } else {
            return GS::UniString ("Unknown roofContourDisplay: ") + roofContourDisplay;
        }
        changed = true;
    }

    changed |= GetPreferenceFlagField (os, "useLegacyIntersections", prefs.useLegacyIntersections);
    changed |= GetPreferenceFlagField (os, "hideZonesOnSections", prefs.hideZonesOnSections);
    return GS::NoValue;
}

// --- Imaging and Calculation page

static GS::Optional<GS::UniString> ApplyImagingAndCalculation (const GS::ObjectState& os, API_ImagingAndCalcPrefs& prefs, bool& changed)
{
    changed |= GetPreferenceFlagField (os, "autoRebuild3D", prefs.autoRebuild3D);
    changed |= GetPreferenceFlagField (os, "activate3DOnChange", prefs.activate3DOnChange);
    changed |= GetPreferenceFlagField (os, "keepZoomedSection", prefs.keepZoomedSection);
    changed |= GetPreferenceFlagField (os, "showProgressWindow", prefs.showProgressWindow);
    changed |= GetPreferenceFlagField (os, "interruptOnError", prefs.interruptOnError);
    changed |= GetPreferenceFlagField (os, "progressSounds", prefs.progressSounds);
    changed |= GetPreferenceFlagField (os, "generate3DReport", prefs.generate3DReport);

    GS::UniString reportLevel;
    if (os.Get ("reportLevel", reportLevel)) {
        static const short reportLevels[] = { APIReportLevel_No, APIReportLevel_Brief, APIReportLevel_Short, APIReportLevel_Detailed, APIReportLevel_Full };
        bool found = false;
        for (short level : reportLevels) {
            if (ConvertReportLevel (level) == reportLevel) {
                prefs.reportLevel = level;
                found = true;
                break;
            }
        }
        if (!found) {
            return GS::UniString ("Unknown reportLevel: ") + reportLevel;
        }
        changed = true;
    }

    GS::UniString selectedElementsListing;
    if (os.Get ("selectedElementsListing", selectedElementsListing)) {
        static const short listings[] = { APICalcSelElems_ShowAlert, APICalcSelElems_ListAll, APICalcSelElems_UseFilters };
        bool found = false;
        for (short listing : listings) {
            if (ConvertSelectedElementsListing (listing) == selectedElementsListing) {
                prefs.selElemsListing = listing;
                found = true;
                break;
            }
        }
        if (!found) {
            return GS::UniString ("Unknown selectedElementsListing: ") + selectedElementsListing;
        }
        changed = true;
    }

    return GS::NoValue;
}

// --- Layouts page

static GS::Optional<GS::UniString> ApplyLayouts (const GS::ObjectState& os, API_LayoutsPrefs& prefs, bool& changed)
{
    changed |= GetColor (os, "masterItemsColor", prefs.masterColor);
    changed |= GetPreferenceFlagField (os, "useOwnMasterItemsColor", prefs.useOwnMasterColor);
    changed |= GetPreferenceFlagField (os, "adjustDrawingFrameToViewZoom", prefs.adjustDrawingFrameToViewZoom);
    return GS::NoValue;
}

// --- Calculation Rules page

// The element types the API documents as valid for each property type of a rule.
static bool IsValidCalculationRuleElementType (API_ConditionalElementPropertyTypeID propertyType, API_ElemTypeID typeID)
{
    switch (propertyType) {
        case APIConditionalElementPropertyType_Volume:
            return typeID == API_WallID || typeID == API_SlabID || typeID == API_RoofID || typeID == API_ShellID || typeID == API_BeamID;
        case APIConditionalElementPropertyType_Surface:
            return typeID == API_WallID || typeID == API_SlabID || typeID == API_RoofID || typeID == API_ShellID;
        case APIConditionalElementPropertyType_Length:
            return typeID == API_WallID;
        default:
            return false;
    }
}

static GS::Optional<GS::UniString> ApplyCalculationRuleElementRules (const GS::ObjectState& os, GS::Array<API_ConditionalElementRule>& target, bool& changed)
{
    GS::Array<GS::ObjectState> elementRules;
    if (!os.Get ("elementRules", elementRules)) {
        return GS::NoValue;
    }

    GS::Array<API_ConditionalElementRule> rules;
    for (const GS::ObjectState& ruleOs : elementRules) {
        API_ConditionalElementRule rule = {};

        GS::UniString propertyType;
        if (!ruleOs.Get ("propertyType", propertyType) ||
            !ParseEnumByName (propertyType, {
                APIConditionalElementPropertyType_Volume,
                APIConditionalElementPropertyType_Surface,
                APIConditionalElementPropertyType_Length
            }, ConvertConditionalElementPropertyType, rule.propertyType)) {
            return GS::UniString ("Unknown propertyType of an element rule: ") + propertyType;
        }

        if (!ruleOs.Get ("holeLimit", rule.holeLimit)) {
            return GS::UniString ("An element rule has no holeLimit.");
        }
        if (rule.holeLimit < 0.0) {
            return GS::UniString ("The holeLimit of an element rule must not be negative.");
        }

        GS::Array<GS::UniString> elementTypes;
        ruleOs.Get ("elementTypes", elementTypes);
        if (elementTypes.IsEmpty ()) {
            return GS::UniString ("An element rule has no elementTypes.");
        }
        for (const GS::UniString& elementType : elementTypes) {
            const API_ElemTypeID typeID = GetElementTypeFromNonLocalizedName (elementType);
            if (!IsValidCalculationRuleElementType (rule.propertyType, typeID)) {
                return GS::UniString ("The element type ") + elementType + " cannot have a " + propertyType + " rule.";
            }
            rule.elementTypes.Add (API_ElemType (typeID));
        }

        rules.Push (rule);
    }

    target = rules;
    changed = true;
    return GS::NoValue;
}

static GS::Optional<GS::UniString> ApplyCalculationRuleFills (const GS::ObjectState& os, const char* key, GS::HashSet<API_AttributeIndex>& target, bool& changed)
{
    GS::Array<GS::ObjectState> attributeIds;
    if (!os.Get (key, attributeIds)) {
        return GS::NoValue;
    }

    GS::HashSet<API_AttributeIndex> fills;
    for (const GS::ObjectState& item : attributeIds) {
        GS::ObjectState attributeId;
        const API_Guid guid = item.Get ("attributeId", attributeId) ? GetGuidFromObjectState (attributeId) : APINULLGuid;
        const API_AttributeIndex index = guid != APINULLGuid ? GetAttributeIndexFromGuid (API_FilltypeID, guid) : ACAPI_CreateAttributeIndex (-1);
        if (!index.IsPositive ()) {
            return GS::UniString (key) + " holds an attributeId that is not a fill of the project.";
        }
        fills.Add (index);
    }

    target = fills;
    changed = true;
    return GS::NoValue;
}

static GS::Optional<GS::UniString> ApplyCalculationRules (const GS::ObjectState& os, API_CalcRulesPrefs& prefs, bool& changed)
{
    GS::Optional<GS::UniString> error = ApplyCalculationRuleElementRules (os, prefs.elementRules, changed);
    if (error.HasValue ()) {
        return error;
    }

    static const char* fillKeys[] = { "wallInsulationFills", "wallAirFills", "roofInsulationFills", "shellInsulationFills" };
    GS::HashSet<API_AttributeIndex>* fillSets[] = { &prefs.wallInsulationFills, &prefs.wallAirFills, &prefs.roofInsulationFills, &prefs.shellInsulationFills };
    for (UIndex i = 0; i < 4; ++i) {
        error = ApplyCalculationRuleFills (os, fillKeys[i], *fillSets[i], changed);
        if (error.HasValue ()) {
            return error;
        }
    }

    return GS::NoValue;
}

// --- The commands

// Reads the page `prefsType`, applies the fields of `pageFields` to it with `apply`
// (one of the Apply functions above) and writes it back. When `verify` is given, the page
// is read back and `verify` names the given fields Archicad did not keep (the page is then
// written, but the item fails). Answers an ExecutionResult.
template <typename PrefsType, typename ApplyFunction>
static GS::ObjectState SetProjectPreferencesPage (const char* pageName, API_PrefsTypeID prefsType, const GS::ObjectState& pageFields, ApplyFunction apply,
    GS::Optional<GS::UniString> (*verify) (const GS::ObjectState&, const PrefsType&, const PrefsType&) = nullptr)
{
    PrefsType prefs = {};
    GSErrCode err = ACAPI_ProjectSetting_GetPreferences (&prefs, prefsType);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, GS::UniString ("Failed to read the ") + pageName + " preferences.");
    }

    bool changed = false;
    const GS::Optional<GS::UniString> error = apply (pageFields, prefs, changed);
    if (error.HasValue ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, error.Get ());
    }
    if (!changed) {
        return CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString ("No field of the ") + pageName + " preferences given.");
    }

    err = ACAPI_CallUndoableCommand ("Set Project Preferences", [&] () -> GSErrCode {
        return ACAPI_ProjectSetting_SetPreferences (&prefs, prefsType);
    });
    if (err != NoError) {
        return CreateFailedExecutionResult (err, GS::UniString ("Failed to set the ") + pageName + " preferences. In Teamwork the PreferencesDialog lockable object set has to be reserved first.");
    }

    if (verify != nullptr) {
        PrefsType readBack = {};
        err = ACAPI_ProjectSetting_GetPreferences (&readBack, prefsType);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, GS::UniString ("The ") + pageName + " preferences were written but could not be read back.");
        }
        const GS::Optional<GS::UniString> unapplied = verify (pageFields, prefs, readBack);
        if (unapplied.HasValue ()) {
            return CreateFailedExecutionResult (APIERR_GENERAL, unapplied.Get ());
        }
    }

    return CreateSuccessfulExecutionResult ();
}

// The Reference Levels page has its own setter: a new name is pointed to from the
// struct, so its string has to live until the page is written.
static GS::ObjectState SetReferenceLevelsPage (const GS::ObjectState& pageFields)
{
    API_RefLevelsPrefs prefs = {};
    GSErrCode err = ACAPI_ProjectSetting_GetPreferences (&prefs, APIPrefs_ReferenceLevelsID);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to read the reference levels preferences.");
    }

    GS::UniString level1Name;
    GS::UniString level2Name;
    bool changed = ApplyReferenceLevel (pageFields, "level1", prefs.level1UStr, prefs.level1val, level1Name);
    changed |= ApplyReferenceLevel (pageFields, "level2", prefs.level2UStr, prefs.level2val, level2Name);
    if (!changed) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "No field of the reference levels preferences given.");
    }

    err = ACAPI_CallUndoableCommand ("Set Project Preferences", [&] () -> GSErrCode {
        return ACAPI_ProjectSetting_SetPreferences (&prefs, APIPrefs_ReferenceLevelsID);
    });
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to set the reference levels preferences. In Teamwork the PreferencesDialog lockable object set has to be reserved first.");
    }

    return CreateSuccessfulExecutionResult ();
}

#endif

// Complete preference reads and partial updates use separate shared contracts.
static GS::UniString GetWorkingUnitsSchema (bool allFieldsRequired)
{
    if (allFieldsRequired) {
        return R"({"$ref": "#/WorkingUnitPreferences"})";
    }
    return R"({"$ref": "#/WorkingUnitPreferencesUpdate"})";
}

static GS::UniString GetDimensionsSchema (bool allFieldsRequired)
{
    if (allFieldsRequired) {
        return R"({"$ref": "#/DimensionPreferences"})";
    }
    return R"({"$ref": "#/DimensionPreferencesUpdate"})";
}

static GS::UniString GetCalculationUnitsPageSchema (bool allFieldsRequired)
{
    if (allFieldsRequired) {
        return R"({"$ref": "#/CalculationUnitPreferences"})";
    }
    return R"({"$ref": "#/CalculationUnitPreferencesUpdate"})";
}

static GS::UniString GetZonesSchema (bool allFieldsRequired)
{
    if (allFieldsRequired) {
        return R"({"$ref": "#/ZonePreferences"})";
    }
    return R"({"$ref": "#/ZonePreferencesUpdate"})";
}

static GS::UniString GetReferenceLevelsSchema (bool allFieldsRequired)
{
    if (allFieldsRequired) {
        return R"({"$ref": "#/ProjectReferenceLevels"})";
    }
    return R"({"$ref": "#/ProjectReferenceLevelsUpdate"})";
}

static GS::UniString GetFloorPlanCutPlaneSchema (bool allFieldsRequired)
{
    if (allFieldsRequired) {
        return R"({"$ref": "#/FloorPlanCutPlanePreferences"})";
    }
    return R"({"$ref": "#/FloorPlanCutPlanePreferencesUpdate"})";
}

static GS::UniString GetLegacySchema (bool allFieldsRequired)
{
    if (allFieldsRequired) {
        return R"({"$ref": "#/LegacyPreferences"})";
    }
    return R"({"$ref": "#/LegacyPreferencesUpdate"})";
}

static GS::UniString GetImagingAndCalculationSchema (bool allFieldsRequired)
{
    if (allFieldsRequired) {
        return R"({"$ref": "#/ImagingAndCalculationPreferences"})";
    }
    return R"({"$ref": "#/ImagingAndCalculationPreferencesUpdate"})";
}

static GS::UniString GetLayoutsSchema (bool allFieldsRequired)
{
    if (allFieldsRequired) {
        return R"({"$ref": "#/LayoutPreferences"})";
    }
    return R"({"$ref": "#/LayoutPreferencesUpdate"})";
}

// Not named Get...Schema: the docs generator reads such a call without
// arguments as the command's own schema method.
static GS::UniString BuildDataSafetySchema ()
{
    return R"({
        "$ref": "#/DataSafetyPreferences"
    })";
}

static GS::UniString GetCalculationRulesSchema (bool allFieldsRequired)
{
    if (allFieldsRequired) {
        return R"({"$ref": "#/CalculationRulePreferences"})";
    }
    return R"({"$ref": "#/CalculationRulePreferencesUpdate"})";
}

GetProjectPreferencesCommand::GetProjectPreferencesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetProjectPreferencesCommand::GetName () const
{
    return "GetProjectPreferences";
}

GS::Optional<GS::UniString> GetProjectPreferencesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "preferenceTypes": {
                "type": "array",
                "description": "The preference pages to get. Every page when missing.",
                "items": {
                    "$ref": "#/ProjectPreferenceType"
                },
                "minItems": 1
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetProjectPreferencesCommand::GetRawResponseSchema () const
{
    GS::UniString schema = R"({
        "type": "object",
        "description": "The pages asked for, by name.",
        "properties": {
            "workingUnits": )";
    schema += GetWorkingUnitsSchema (true);
    schema += R"(,
            "dimensions": )";
    schema += GetDimensionsSchema (true);
    schema += R"(,
            "calculationUnits": )";
    schema += GetCalculationUnitsPageSchema (true);
    schema += R"(,
            "zones": )";
    schema += GetZonesSchema (true);
    schema += R"(,
            "referenceLevels": )";
    schema += GetReferenceLevelsSchema (true);
    schema += R"(,
            "floorPlanCutPlane": )";
    schema += GetFloorPlanCutPlaneSchema (true);
    schema += R"(,
            "legacy": )";
    schema += GetLegacySchema (true);
    schema += R"(,
            "imagingAndCalculation": )";
    schema += GetImagingAndCalculationSchema (true);
    schema += R"(,
            "layouts": )";
    schema += GetLayoutsSchema (true);
    schema += R"(,
            "dataSafety": )";
    schema += BuildDataSafetySchema ();
    schema += R"(,
            "calculationRules": )";
    schema += GetCalculationRulesSchema (true);
    schema += R"(
        },
        "additionalProperties": false,
        "required": [
        ]
    })";
    return schema;
}

GS::ObjectState GetProjectPreferencesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::UniString> preferenceTypes;
    if (!parameters.Get ("preferenceTypes", preferenceTypes)) {
        preferenceTypes.Push ("WorkingUnits");
        preferenceTypes.Push ("Dimensions");
        preferenceTypes.Push ("CalculationUnits");
        preferenceTypes.Push ("Zones");
        preferenceTypes.Push ("ReferenceLevels");
        preferenceTypes.Push ("FloorPlanCutPlane");
        preferenceTypes.Push ("Legacy");
        preferenceTypes.Push ("ImagingAndCalculation");
        preferenceTypes.Push ("Layouts");
        preferenceTypes.Push ("DataSafety");
        preferenceTypes.Push ("CalculationRules");
    }

    GS::ObjectState response;
    for (const GS::UniString& preferenceType : preferenceTypes) {
        if (preferenceType == "WorkingUnits") {
            API_WorkingUnitPrefs prefs = {};
            const GSErrCode err = ACAPI_ProjectSetting_GetPreferences (&prefs, APIPrefs_WorkingUnitsID);
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to read the working units preferences.");
            }
            response.Add ("workingUnits", CreateWorkingUnitsObjectState (prefs));
        } else if (preferenceType == "Dimensions") {
            API_DimensionPrefs prefs = {};
            const GSErrCode err = ACAPI_ProjectSetting_GetPreferences (&prefs, APIPrefs_DimensionsID);
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to read the dimensions preferences.");
            }
            response.Add ("dimensions", CreateDimensionsObjectState (prefs));
        } else if (preferenceType == "CalculationUnits") {
            API_CalcUnitPrefs prefs = {};
            const GSErrCode err = ACAPI_ProjectSetting_GetPreferences (&prefs, APIPrefs_CalcUnitsID);
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to read the calculation units preferences.");
            }
            response.Add ("calculationUnits", CreateCalculationUnitsObjectState (prefs));
        } else if (preferenceType == "Zones") {
            API_ZonePrefs prefs = {};
            const GSErrCode err = ACAPI_ProjectSetting_GetPreferences (&prefs, APIPrefs_ZonesID);
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to read the zones preferences.");
            }
            response.Add ("zones", CreateZonesObjectState (prefs));
        } else if (preferenceType == "ReferenceLevels") {
            API_RefLevelsPrefs prefs = {};
            const GSErrCode err = ACAPI_ProjectSetting_GetPreferences (&prefs, APIPrefs_ReferenceLevelsID);
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to read the reference levels preferences.");
            }
            response.Add ("referenceLevels", CreateReferenceLevelsObjectState (prefs));
        } else if (preferenceType == "FloorPlanCutPlane") {
            API_FloorPlanCutDefinition prefs = {};
            const GSErrCode err = ACAPI_ProjectSetting_GetPreferences (&prefs, APIPrefs_FloorPlanCutPlaneDef);
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to read the floor plan cut plane settings.");
            }
            response.Add ("floorPlanCutPlane", CreateFloorPlanCutPlaneObjectState (prefs));
        } else if (preferenceType == "Legacy") {
            API_LegacyPrefs prefs = {};
            const GSErrCode err = ACAPI_ProjectSetting_GetPreferences (&prefs, APIPrefs_LegacyID);
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to read the legacy preferences.");
            }
            response.Add ("legacy", CreateLegacyObjectState (prefs));
        } else if (preferenceType == "ImagingAndCalculation") {
            API_ImagingAndCalcPrefs prefs = {};
            const GSErrCode err = ACAPI_ProjectSetting_GetPreferences (&prefs, APIPrefs_ImagingAndCalcID);
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to read the imaging and calculation preferences.");
            }
            response.Add ("imagingAndCalculation", CreateImagingAndCalculationObjectState (prefs));
        } else if (preferenceType == "Layouts") {
            API_LayoutsPrefs prefs = {};
            const GSErrCode err = ACAPI_ProjectSetting_GetPreferences (&prefs, APIPrefs_LayoutsID);
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to read the layouts preferences.");
            }
            response.Add ("layouts", CreateLayoutsObjectState (prefs));
        } else if (preferenceType == "DataSafety") {
            GS::ObjectState dataSafety;
            const GSErrCode err = GetDataSafetyObjectState (dataSafety);
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to read the data safety preferences.");
            }
            response.Add ("dataSafety", dataSafety);
        } else if (preferenceType == "CalculationRules") {
            API_CalcRulesPrefs prefs;
            const GSErrCode err = ACAPI_ProjectSetting_GetPreferences (&prefs, APIPrefs_CalcRulesID);
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to read the calculation rules preferences.");
            }
            response.Add ("calculationRules", CreateCalculationRulesObjectState (prefs));
        } else {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString ("Unknown preference type: ") + preferenceType);
        }
    }

    return response;
}

SetProjectPreferencesCommand::SetProjectPreferencesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetProjectPreferencesCommand::GetName () const
{
    return "SetProjectPreferences";
}

GS::Optional<GS::UniString> SetProjectPreferencesCommand::GetInputParametersSchema () const
{
    GS::UniString schema = R"({
        "type": "object",
        "description": "The pages to change, by name. Only the given fields of a page change, the rest keeps its value. In Teamwork the PreferencesDialog lockable object set has to be reserved first (ReserveLockableObjectSet).",
        "properties": {
            "workingUnits": )";
    schema += GetWorkingUnitsSchema (false);
    schema += R"(,
            "dimensions": )";
    schema += GetDimensionsSchema (false);
    schema += R"(,
            "calculationUnits": )";
    schema += GetCalculationUnitsPageSchema (false);
    schema += R"(,
            "zones": )";
    schema += GetZonesSchema (false);
    schema += R"(,
            "referenceLevels": )";
    schema += GetReferenceLevelsSchema (false);
    schema += R"(,
            "floorPlanCutPlane": )";
    schema += GetFloorPlanCutPlaneSchema (false);
    schema += R"(,
            "legacy": )";
    schema += GetLegacySchema (false);
    schema += R"(,
            "imagingAndCalculation": )";
    schema += GetImagingAndCalculationSchema (false);
    schema += R"(,
            "layouts": )";
    schema += GetLayoutsSchema (false);
    schema += R"(,
            "calculationRules": )";
    schema += GetCalculationRulesSchema (false);
    schema += R"(
        },
        "additionalProperties": false,
        "required": [
        ]
    })";
    return schema;
}

GS::Optional<GS::UniString> SetProjectPreferencesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "description": "One execution result per page given in the input, by name.",
        "properties": {
            "workingUnits": {
                "$ref": "#/ExecutionResult"
            },
            "dimensions": {
                "$ref": "#/ExecutionResult"
            },
            "calculationUnits": {
                "$ref": "#/ExecutionResult"
            },
            "zones": {
                "$ref": "#/ExecutionResult"
            },
            "referenceLevels": {
                "$ref": "#/ExecutionResult"
            },
            "floorPlanCutPlane": {
                "$ref": "#/ExecutionResult"
            },
            "legacy": {
                "$ref": "#/ExecutionResult"
            },
            "imagingAndCalculation": {
                "$ref": "#/ExecutionResult"
            },
            "layouts": {
                "$ref": "#/ExecutionResult"
            },
            "calculationRules": {
                "$ref": "#/ExecutionResult"
            }
        },
        "additionalProperties": false,
        "required": [
        ]
    })";
}

GS::ObjectState SetProjectPreferencesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::ObjectState response;
    bool anyPage = false;

    GS::ObjectState workingUnits;
    if (parameters.Get ("workingUnits", workingUnits)) {
        anyPage = true;
        response.Add ("workingUnits", SetProjectPreferencesPage<API_WorkingUnitPrefs> ("working units", APIPrefs_WorkingUnitsID, workingUnits, ApplyWorkingUnits));
    }

    GS::ObjectState dimensions;
    if (parameters.Get ("dimensions", dimensions)) {
        anyPage = true;
        response.Add ("dimensions", SetProjectPreferencesPage<API_DimensionPrefs> ("dimensions", APIPrefs_DimensionsID, dimensions, ApplyDimensions, VerifyDimensions));
    }

    GS::ObjectState calculationUnits;
    if (parameters.Get ("calculationUnits", calculationUnits)) {
        anyPage = true;
        response.Add ("calculationUnits", SetProjectPreferencesPage<API_CalcUnitPrefs> ("calculation units", APIPrefs_CalcUnitsID, calculationUnits, ApplyCalculationUnits));
    }

    GS::ObjectState zones;
    if (parameters.Get ("zones", zones)) {
        anyPage = true;
        response.Add ("zones", SetProjectPreferencesPage<API_ZonePrefs> ("zones", APIPrefs_ZonesID, zones, ApplyZones));
    }

    GS::ObjectState referenceLevels;
    if (parameters.Get ("referenceLevels", referenceLevels)) {
        anyPage = true;
        response.Add ("referenceLevels", SetReferenceLevelsPage (referenceLevels));
    }

    GS::ObjectState floorPlanCutPlane;
    if (parameters.Get ("floorPlanCutPlane", floorPlanCutPlane)) {
        anyPage = true;
        response.Add ("floorPlanCutPlane", SetProjectPreferencesPage<API_FloorPlanCutDefinition> ("floor plan cut plane", APIPrefs_FloorPlanCutPlaneDef, floorPlanCutPlane, ApplyFloorPlanCutPlane));
    }

    GS::ObjectState legacy;
    if (parameters.Get ("legacy", legacy)) {
        anyPage = true;
        response.Add ("legacy", SetProjectPreferencesPage<API_LegacyPrefs> ("legacy", APIPrefs_LegacyID, legacy, ApplyLegacy));
    }

    GS::ObjectState imagingAndCalculation;
    if (parameters.Get ("imagingAndCalculation", imagingAndCalculation)) {
        anyPage = true;
        response.Add ("imagingAndCalculation", SetProjectPreferencesPage<API_ImagingAndCalcPrefs> ("imaging and calculation", APIPrefs_ImagingAndCalcID, imagingAndCalculation, ApplyImagingAndCalculation));
    }

    GS::ObjectState layouts;
    if (parameters.Get ("layouts", layouts)) {
        anyPage = true;
        response.Add ("layouts", SetProjectPreferencesPage<API_LayoutsPrefs> ("layouts", APIPrefs_LayoutsID, layouts, ApplyLayouts));
    }

    GS::ObjectState calculationRules;
    if (parameters.Get ("calculationRules", calculationRules)) {
        anyPage = true;
        response.Add ("calculationRules", SetProjectPreferencesPage<API_CalcRulesPrefs> ("calculation rules", APIPrefs_CalcRulesID, calculationRules, ApplyCalculationRules));
    }

    if (!anyPage) {
        return CreateErrorResponse (APIERR_BADPARS, "No preference page given. Give workingUnits, dimensions, calculationUnits, zones, referenceLevels, floorPlanCutPlane, legacy, imagingAndCalculation, layouts or calculationRules.");
    }

    return response;
#else
    (void) parameters;
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "SetProjectPreferences requires Archicad 27 or newer.");
#endif
}

static bool ParseElementsToIfcExport (const GS::UniString& str, API_ElementsToIfcExportID& result)
{
    if (str == "EntireProject") {
        result = API_EntireProject;
    } else if (str == "VisibleElementsOnAllStories") {
        result = API_VisibleElementsOnAllStories;
    } else if (str == "AllElementsOnCurrentStory") {
        result = API_AllElementsOnCurrentStorey;
    } else if (str == "VisibleElementsOnCurrentStory") {
        result = API_VisibleElementsOnCurrentStorey;
    } else if (str == "SelectedElementsOnly") {
        result = API_SelectedElementsOnly;
    } else {
        return false;
    }
    return true;
}

// Saves the project as IFC with an export translator chosen by name, through the
// Automate API. The add-on communication path in Execute cannot choose one: the IFC
// add-on saves with the translator Archicad remembers from its own Save dialog, which
// an automated caller can neither see nor set. The floor plan or the 3D window has to
// be the front window, as for any IFC save.
static GS::ObjectState SaveProjectAsIfcWithTranslator (const GS::ObjectState& parameters, IO::Location& ifcFileLocation, Int32 fileTypeRefCon, const GS::UniString& translatorName)
{
    // The Automate API saves plain IFC and one packed form: IFC ZIP from Archicad 27
    // on, IFC XML before that.
    API_IfcTypeID subType;
    if (fileTypeRefCon == 1) {
        subType = API_IFC;
#ifdef ServerMainVers_2700
    } else if (fileTypeRefCon == 3) {
        subType = API_IFCZIP;
    } else {
        return CreateFailedExecutionResult (APIERR_BADPARS, "translatorName needs a fileType of ifc or ifczip");
#else
    } else if (fileTypeRefCon == 2) {
        subType = API_IFCXML;
    } else {
        return CreateFailedExecutionResult (APIERR_BADPARS, "translatorName needs a fileType of ifc or ifcxml on this Archicad version");
#endif
    }

    API_ElementsToIfcExportID elementsToExport = API_VisibleElementsOnAllStories;
    GS::UniString elementsToExportStr;
    if (parameters.Get ("elementsToExport", elementsToExportStr) && !ParseElementsToIfcExport (elementsToExportStr, elementsToExport)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "elementsToExport parameter is invalid");
    }

    GS::Array<API_IFCTranslatorIdentifier> translators;
    GSErrCode err = ACAPI_IFC_GetIFCExportTranslatorsList (translators);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to list the IFC export translators of the project");
    }

    const API_IFCTranslatorIdentifier* translator = nullptr;
    GS::UniString availableNames;
    for (const API_IFCTranslatorIdentifier& candidate : translators) {
        if (candidate.name == translatorName) {
            translator = &candidate;
        }
        if (!availableNames.IsEmpty ()) {
            availableNames += ", ";
        }
        availableNames += "\"" + candidate.name + "\"";
    }
    if (translator == nullptr) {
        return CreateFailedExecutionResult (APIERR_BADNAME, "The project has no IFC export translator named \"" + translatorName + "\". Its translators: " + availableNames);
    }

    API_FileSavePars fileSavePars = {};
    fileSavePars.fileTypeID = APIFType_IfcFile;
    fileSavePars.file = &ifcFileLocation;

    API_SavePars_Ifc savePars = {};
    savePars.subType = subType;
    savePars.translatorIdentifier = *translator;
    savePars.elementsToIfcExport = elementsToExport;
    savePars.elementsSet = nullptr;
#ifdef ServerMainVers_2600
    savePars.includeBoundingBoxGeometry = false;
#endif

    err = ACAPI_ProjectOperation_Save (&fileSavePars, &savePars);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to save the project as IFC");
    }

    return CreateSuccessfulExecutionResult ();
}

IFCFileOperationCommand::IFCFileOperationCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String IFCFileOperationCommand::GetName () const
{
    return "IFCFileOperation";
}

GS::Optional<GS::UniString> IFCFileOperationCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "method": {
                "type": "string",
                "description": "The file operation method to use.",
                "enum": ["save", "merge", "open"]
            },
            "ifcFilePath": {
                "type": "string",
                "description": "The target IFC file to use. The save method overwrites an existing file, unless overwrite is false."
            },
            "overwrite": {
                "type": "boolean",
                "description": "Optional, true by default. Only for the save method: false refuses to save when a file already exists at ifcFilePath, and writes nothing."
            },
            "fileType": {
                "type": "string",
                "description": "The type of the IFC file. The default is 'ifc'.",
                "enum": ["ifc", "ifcxml", "ifczip", "ifcxmlzip"]
            },
            "translatorName": {
                "type": "string",
                "description": "Only for the save method: the name of the IFC export translator to save with, as GetIFCExportTranslators lists them. Without it the save runs with the translator Archicad would offer in its own Save dialog. Needs a fileType of ifc or ifczip (ifc or ifcxml on Archicad 25 and 26)."
            },
            "elementsToExport": {
                "$ref": "#/IFCElementsToExport",
                "description": "Only for the save method, and only together with translatorName. The default is VisibleElementsOnAllStories."
            },
            "storyIndex": {
                "type": "integer",
                "description": "Only for the merge method: the story the first storey of the IFC file is placed on, the IFC's other storeys follow on the stories above it. Without it Archicad uses the active story of the floor plan. The active story and the current window are restored after the merge. See GetStories for the valid story indices."
            }
        },
        "additionalProperties": false,
        "required": [
            "method",
            "ifcFilePath"
        ]
    })";
}

GS::Optional<GS::UniString> IFCFileOperationCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState IFCFileOperationCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString ifcFilePath;
    if (!parameters.Get ("ifcFilePath", ifcFilePath)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "ifcFilePath parameter is missing");
    }

    GS::UniString methodStr;
    if (!parameters.Get ("method", methodStr)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "method parameter is missing");
    }

    API_IOParams ioParams = {};
    ioParams.fileTypeID = APIFType_IfcFile;
    if (methodStr == "open") {
        ioParams.method = IO_OPEN;
    } else if (methodStr == "merge") {
        ioParams.method = IO_MERGE;
    } else if (methodStr == "save") {
        ioParams.method = IO_SAVEAS;
    } else {
        return CreateFailedExecutionResult (APIERR_BADPARS, "method parameter is invalid");
    }

    GS::UniString fileTypeStr;
    if (!parameters.Get ("fileType", fileTypeStr)) {
        ioParams.refCon = 1;
    } else {
        if (fileTypeStr == "ifc") {
            ioParams.refCon = 1;
        } else if (fileTypeStr == "ifcxml") {
            ioParams.refCon = 2;
        } else if (fileTypeStr == "ifczip") {
            ioParams.refCon = 3;
        } else if (fileTypeStr == "ifcxmlzip") {
            ioParams.refCon = 4;
        } else {
            return CreateFailedExecutionResult (APIERR_BADPARS, "fileType parameter is invalid");
        }
    }

    IO::Location ifcFileLocation (ifcFilePath);
    IO::Name lastLocalName;
    if (ifcFileLocation.GetLastLocalName (&lastLocalName) != NoError) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "ifcFilePath parameter is invalid");
    }
    if (parameters.Contains ("overwrite")) {
        if (ioParams.method != IO_SAVEAS) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "overwrite is only valid with the save method");
        }
        const GS::UniString overwriteRefusal = GetOverwriteRefusal (parameters, ifcFileLocation);
        if (!overwriteRefusal.IsEmpty ()) {
            return CreateFailedExecutionResult (APIERR_BADPARS, overwriteRefusal);
        }
    }
    GS::UniString translatorName;
    if (parameters.Get ("translatorName", translatorName) && !translatorName.IsEmpty ()) {
        if (ioParams.method != IO_SAVEAS) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "translatorName is only valid with the save method");
        }
        return SaveProjectAsIfcWithTranslator (parameters, ifcFileLocation, ioParams.refCon, translatorName);
    }
    if (parameters.Contains ("elementsToExport")) {
        // The add-on path below has no element filter, so a filter without a translator
        // would be dropped without a word.
        return CreateFailedExecutionResult (APIERR_BADPARS, "elementsToExport is only valid together with translatorName");
    }

    // Without a dialog, a merge puts the first storey of the IFC file on the active story of
    // the floor plan and the next storeys on the stories above it (#1616, tested on Archicad 29).
    // So the requested story is made the active one for the merge, the same way ChangeWindow
    // does it, and the previous story and window are restored afterwards.
    Int32 storyIndex = 0;
    const bool hasStoryIndex = parameters.Get ("storyIndex", storyIndex);
    API_WindowInfo previousWindow = {};
    bool windowSwitched = false;
    short previousStory = 0;
    bool storyChanged = false;
    const GS::OnExit restoreStoryAndWindow ([&] () {
        if (storyChanged) {
            API_StoryCmdType storyCmd = {};
            storyCmd.action = APIStory_GoTo;
            storyCmd.index  = previousStory;
            ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
        }
        if (windowSwitched) {
            ACAPI_Window_ChangeWindow (&previousWindow);
        }
    });
    if (hasStoryIndex) {
        if (ioParams.method != IO_MERGE) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "storyIndex is only valid with the merge method");
        }

        API_StoryInfo storyInfo = {};
        GSErrCode err = ACAPI_ProjectSetting_GetStorySettings (&storyInfo);
        BMKillHandle (reinterpret_cast<GSHandle*> (&storyInfo.data));
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Failed to retrieve stories info.");
        }
        if (storyIndex < storyInfo.firstStory || storyIndex > storyInfo.lastStory) {
            return CreateFailedExecutionResult (APIERR_BADINDEX, "storyIndex is out of range; see GetStories for the valid story indices.");
        }

        if (ACAPI_Window_GetCurrentWindow (&previousWindow) == NoError && previousWindow.typeID != APIWind_FloorPlanID) {
            API_WindowInfo floorPlanWindow = {};
            floorPlanWindow.typeID = APIWind_FloorPlanID;
            if (ACAPI_Window_GetDatabaseInfo (&floorPlanWindow) == NoError) {
                ACAPI_Database_ChangeCurrentDatabase (&floorPlanWindow);
            }
            err = ACAPI_Window_ChangeWindow (&floorPlanWindow);
            if (err != NoError) {
                return CreateFailedExecutionResult (err, "Failed to change the window to the floor plan.");
            }
            windowSwitched = true;
        }

        if (storyIndex != storyInfo.actStory) {
            API_StoryCmdType storyCmd = {};
            storyCmd.action = APIStory_GoTo;
            storyCmd.index  = static_cast<short> (storyIndex);
            err = ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
            if (err != NoError) {
                return CreateFailedExecutionResult (err, "Failed to change the active story to storyIndex.");
            }
            previousStory = storyInfo.actStory;
            storyChanged = true;
        }
    }

    ioParams.fileLoc = &ifcFileLocation;
    ioParams.saveFileIOName = &lastLocalName;
    ioParams.noDialog = true;
    ioParams.fromDragDrop = false;

    API_ModulID moduleID = { 1198731108, 138575850 };
    const GSErrCode err = ACAPI_AddOnAddOnCommunication_Call (&moduleID, 'IFCI', 1, reinterpret_cast<GSHandle>(&ioParams), nullptr, ioParams.noDialog);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to execute the IFC operation");
    }

    return CreateSuccessfulExecutionResult ();
}

PrintViewCommand::PrintViewCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String PrintViewCommand::GetName () const
{
    return "PrintView";
}

GS::Optional<GS::UniString> PrintViewCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "grid": {
                "type": "boolean",
                "description": "Print the grid. The default is false."
            },
            "fixText": {
                "type": "boolean",
                "description": "Use fixed text size. The default is false."
            },
            "scale": {
                "type": "integer",
                "description": "Print scale. The default is 100."
            },
            "printArea": {
                "type": "string",
                "description": "The area to print. The default is 'currentView'.",
                "enum": ["currentView", "entireDrawing", "marquee"]
            }
        },
        "additionalProperties": false,
        "required": [
        ]
    })";
}

GS::Optional<GS::UniString> PrintViewCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState PrintViewCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    API_PrintPars pi = {};

    GS::UniString printAreaStr;
    if (!parameters.Get ("printArea", printAreaStr) || printAreaStr == "currentView") {
        pi.printArea = PrintArea_CurrentView;
    } else if (printAreaStr == "entireDrawing") {
        pi.printArea = PrintArea_EntireDrawing;
    } else if (printAreaStr == "marquee") {
        pi.printArea = PrintArea_Marquee;
    } else {
        return CreateFailedExecutionResult (APIERR_BADPARS, "printArea parameter is invalid");
    }

    if (!parameters.Get ("grid", pi.grid)) {
        pi.grid = false;
    }
    if (!parameters.Get ("fixText", pi.fixText)) {
        pi.fixText = false;
    }
    if (!parameters.Get ("scale", pi.scale)) {
        pi.scale = 100;
    }

    const GSErrCode err = ACAPI_ProjectOperation_Print (&pi);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to print the current view.");
    }

    return CreateSuccessfulExecutionResult ();
}

RebuildViewCommand::RebuildViewCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String RebuildViewCommand::GetName () const
{
    return "RebuildView";
}

GS::Optional<GS::UniString> RebuildViewCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "regenerate": {
                "type": "boolean",
                "description": "Regenerate the view. The default is false, meaning the view will not be regenerated, but rebuilt."
            }
        },
        "additionalProperties": false,
        "required": [
        ]
    })";
}

GS::Optional<GS::UniString> RebuildViewCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState RebuildViewCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    bool regenerate = false;
    parameters.Get ("regenerate", regenerate);

    GSErrCode err = ACAPI_View_Rebuild (&regenerate);

    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to rebuild the view.");
    }

    return CreateSuccessfulExecutionResult ();
}


// ---------------------------------------------------------------------------
// Auto-Intersection (Options > Auto-Intersection).
//
// It is a setting of the running Archicad, not of the project, and it changes
// what the wall and beam creation commands produce: with it on, the new
// elements are cleaned up and joined at their intersections. A script that
// needs a known result reads the state, sets the one it needs and restores
// the previous one afterwards.
// ---------------------------------------------------------------------------

GetAutoIntersectCommand::GetAutoIntersectCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAutoIntersectCommand::GetName () const
{
    return "GetAutoIntersect";
}

GS::Optional<GS::UniString> GetAutoIntersectCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "isOn": {
                "type": "boolean",
                "description": "True if Auto-Intersection is currently on."
            }
        },
        "additionalProperties": false,
        "required": [
            "isOn"
        ]
    })";
}

GS::ObjectState GetAutoIntersectCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    bool isOn = false;
    GSErrCode err = ACAPI_View_IsAutoIntersectOn (&isOn);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the Auto-Intersection state.");
    }

    return GS::ObjectState ("isOn", isOn);
}

SetAutoIntersectCommand::SetAutoIntersectCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetAutoIntersectCommand::GetName () const
{
    return "SetAutoIntersect";
}

GS::Optional<GS::UniString> SetAutoIntersectCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "isOn": {
                "type": "boolean",
                "description": "Turn Auto-Intersection on or off."
            }
        },
        "additionalProperties": false,
        "required": [
            "isOn"
        ]
    })";
}

GS::Optional<GS::UniString> SetAutoIntersectCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState SetAutoIntersectCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    bool isOn = false;
    if (!parameters.Get ("isOn", isOn)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "Invalid parameter: isOn.");
    }

    // The state is changed only when it differs from the requested one and is
    // read back afterwards, so the result is right even if the API toggles.
    bool currentState = false;
    GSErrCode err = ACAPI_View_IsAutoIntersectOn (&currentState);
    if (err == NoError && currentState != isOn) {
        err = ACAPI_View_ChangeAutoIntersect (&isOn);
        if (err == NoError) {
            err = ACAPI_View_IsAutoIntersectOn (&currentState);
        }
    }
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to set the Auto-Intersection state.");
    }
    if (currentState != isOn) {
        return CreateFailedExecutionResult (APIERR_GENERAL, "The Auto-Intersection state did not change.");
    }

    return CreateSuccessfulExecutionResult ();
}


// ---------------------------------------------------------------------------
// Hotlink nodes and instances.
//
// A hotlink module is two things in Archicad: a NODE (the reference to the
// source file, with its cache) and any number of INSTANCES (elements of type
// API_HotlinkID, each placed by a transformation). GetHotlinks lists the
// nodes; these commands create nodes, place instances, move them, re-read
// the nodes' source files and repoint nodes at other files.
// Instances are ordinary elements otherwise: DeleteElements removes one,
// GetDetailsOfElements reads its placement, and the elements inside a
// placed instance report it as their hotlinkId.
//
// MoveElements and RotateElements do NOT work on an instance - the edit
// returns NoError and moves the instance's origin but not the hotlinked
// elements (#3504), so they refuse it - which is why ChangeHotlinkInstances
// exists: an instance moves by changing its transformation.
// ---------------------------------------------------------------------------

static GS::Optional<API_Guid> FindHotlinkNodeBySource (const IO::Location& sourceLocation)
{
    // A node that has been created and not placed yet is "unplaced": the node
    // reads skip it unless asked (AC26 and later; AC25's database calls have no
    // such flag). Without this a second CreateHotlinkNodes for the same file could
    // not see the first, and CreateHotlinkInstances could not read the node it was
    // given (measured on AC28).
    bool enableUnplaced = true;
    API_HotlinkTypeID type = APIHotlink_Module;
    GS::Array<API_Guid> nodes;
    if (ACAPI_Hotlink_GetHotlinkNodes (&type, &nodes, &enableUnplaced) != NoError) {
        return GS::NoValue;
    }
    for (const API_Guid& nodeGuid : nodes) {
        API_HotlinkNode node = {};
        node.guid = nodeGuid;
        if (ACAPI_Hotlink_GetHotlinkNode (&node, &enableUnplaced) == NoError && node.sourceLocation != nullptr) {
            // Case-insensitive: on Windows a differently cased path is the same file.
            if (node.sourceLocation->ToDisplayText ().Compare (sourceLocation.ToDisplayText (), CaseInsensitive) == GS::UniString::Equal) {
                return nodeGuid;
            }
        }
    }
    return GS::NoValue;
}

CreateHotlinkNodesCommand::CreateHotlinkNodesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateHotlinkNodesCommand::GetName () const
{
    return "CreateHotlinkNodes";
}

GS::Optional<GS::UniString> CreateHotlinkNodesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "hotlinkNodes": {
                "type": "array",
                "description": "The hotlink module nodes to create. A node that already points at the same source file (compared case-insensitively) is returned as it is, with existing: true, and the name and story settings asked for are ignored. On Archicad 25 a node that has not been placed yet cannot be found, so a repeated request there creates a second node.",
                "items": {
                    "type": "object",
                    "properties": {
                        "sourceLocation": {
                            "type": "string",
                            "description": "Absolute path of the module source file (.mod or .pln)."
                        },
                        "name": {
                            "type": "string",
                            "description": "Optional display name of the node, as GetHotlinks returns it. Defaults to the file name. When Archicad gives the new node another name, the node is deleted again and an error is returned. Ignored when a node for the same file already exists."
                        },
                        "storyRangeType": {
                            "type": "string",
                            "description": "Optional. Which stories of the source are placed: all of them, or the single reference story. Ignored when a node for the same file already exists.",
                            "enum": ["AllStories", "SingleStory"]
                        },
                        "refFloorIndex": {
                            "type": "integer",
                            "description": "Optional index of the reference story in the source file. Defaults to 0. Ignored when a node for the same file already exists."
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "sourceLocation"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "hotlinkNodes"
        ]
    })";
}

GS::Optional<GS::UniString> CreateHotlinkNodesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "hotlinkNodes": {
                "type": "array",
                "description": "One item per requested node, in order: the node guid with its existing flag, or an error.",
                "items": {
                    "$ref": "#/HotlinkNodeCreatedOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "hotlinkNodes"
        ]
    })";
}

GS::ObjectState CreateHotlinkNodesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> hotlinkNodes;
    parameters.Get ("hotlinkNodes", hotlinkNodes);

    GS::ObjectState response;
    const auto& results = response.AddList<GS::ObjectState> ("hotlinkNodes");

    // One undo step for the whole call, as the repo's other creating commands do.
    ACAPI_CallUndoableCommand ("Create Hotlink Nodes", [&] () -> GSErrCode {
        for (const GS::ObjectState& nodeData : hotlinkNodes) {
            GS::UniString sourcePath;
            if (!nodeData.Get ("sourceLocation", sourcePath) || sourcePath.IsEmpty ()) {
                results (CreateErrorResponse (APIERR_BADPARS, "sourceLocation is missing"));
                continue;
            }
            IO::Location sourceLocation (sourcePath);
            IO::Name lastLocalName;
            if (sourceLocation.GetLastLocalName (&lastLocalName) != NoError) {
                results (CreateErrorResponse (APIERR_BADPARS, "sourceLocation is not a valid path"));
                continue;
            }

            const GS::Optional<API_Guid> existing = FindHotlinkNodeBySource (sourceLocation);
            if (existing.HasValue ()) {
                GS::ObjectState item;
                item.Add ("hotlinkNodeId", CreateGuidObjectState (existing.Get ()));
                item.Add ("existing", true);
                results (item);
                continue;
            }

            API_HotlinkNode hotlinkNode = {};
            hotlinkNode.type = APIHotlink_Module;
            hotlinkNode.storyRangeType = APIHotlink_AllStories;
            GS::UniString storyRangeType;
            if (nodeData.Get ("storyRangeType", storyRangeType) && storyRangeType == "SingleStory") {
                hotlinkNode.storyRangeType = APIHotlink_SingleStory;
            }
            Int32 refFloorIndex = 0;
            nodeData.Get ("refFloorIndex", refFloorIndex);
            hotlinkNode.refFloorInd = static_cast<short> (refFloorIndex);
            GS::UniString name;
            const bool nameGiven = nodeData.Get ("name", name) && !name.IsEmpty ();
            if (!nameGiven) {
                name = lastLocalName.ToString ();
            }
            // API_HotlinkNode's destructor frees sourceLocation itself ("make sure
            // those point to memory on heap" - APIdefs_Database.h, AC25 to AC29),
            // which is also why the node reads elsewhere in this file do not leak.
            // On failure the location is freed here and nulled so the destructor
            // does not free it twice.
            IO::Location* ownedLocation = new IO::Location (sourceLocation);
            hotlinkNode.sourceLocation = ownedLocation;

    #ifdef ServerMainVers_2800
            // Fills the story info from the source so the node is created with
            // the right story settings. Not available before 28; creation works
            // without it.
            ACAPI_Hotlink_GetHotlinkStoryInfo (&hotlinkNode);
    #endif
            // The name is set after the story info is read, which fills the node
            // from the source file and may replace a name set before it (#3501).
            GS::ucsncpy (hotlinkNode.name, name.ToUStr (), API_UniLongNameLen - 1);
            hotlinkNode.name[API_UniLongNameLen - 1] = 0;
            const GS::UniString requestedName (hotlinkNode.name);

            const GSErrCode err = ACAPI_Hotlink_CreateHotlinkNode (&hotlinkNode);
            if (err != NoError) {
                delete ownedLocation;
                hotlinkNode.sourceLocation = nullptr;
                results (CreateErrorResponse (err, "Failed to create the hotlink node from " + sourcePath));
                continue;
            }

            // A given name is read back: when Archicad named the node otherwise,
            // the node is deleted again and an error is returned rather than a
            // node under another name than the one asked for. A node that cannot
            // be read back (AC25 cannot read an unplaced node) is kept.
            if (nameGiven) {
                bool enableUnplaced = true;
                API_HotlinkNode createdNode = {};
                createdNode.guid = hotlinkNode.guid;
                if (ACAPI_Hotlink_GetHotlinkNode (&createdNode, &enableUnplaced) == NoError) {
                    GS::UniString createdName (createdNode.name);
                    if (createdName != requestedName) {
                        // Archicad names a new node after its source file (measured in 28 to 30); the name is set
                        // once more on the node it created, and read back again.
                        GS::ucsncpy (createdNode.name, requestedName.ToUStr (), API_UniLongNameLen - 1);
                        createdNode.name[API_UniLongNameLen - 1] = 0;
                        if (ACAPI_Hotlink_ModifyHotlinkNode (&createdNode) == NoError) {
                            API_HotlinkNode renamedNode = {};
                            renamedNode.guid = hotlinkNode.guid;
                            if (ACAPI_Hotlink_GetHotlinkNode (&renamedNode, &enableUnplaced) == NoError) {
                                createdName = GS::UniString (renamedNode.name);
                            }
                        }
                    }
                    if (createdName != requestedName) {
                        ACAPI_Hotlink_DeleteHotlinkNode (&hotlinkNode.guid);
                        API_HotlinkNode keptNode = {};
                        keptNode.guid = hotlinkNode.guid;
                        const bool deleted = ACAPI_Hotlink_GetHotlinkNode (&keptNode, &enableUnplaced) != NoError;
                        results (CreateErrorResponse (APIERR_GENERAL,
                            "Archicad did not apply the name \"" + requestedName + "\" to the hotlink node of " + sourcePath +
                            " (it named it \"" + createdName + "\"), " +
                            (deleted ? GS::UniString ("so the node was not created.") : GS::UniString ("and refused to delete the node again, so it stays as " + APIGuidToString (hotlinkNode.guid) + ".")) +
                            " Leave out name to create it under the file name."));
                        continue;
                    }
                }
            }

            GS::ObjectState item;
            item.Add ("hotlinkNodeId", CreateGuidObjectState (hotlinkNode.guid));
            item.Add ("existing", false);
            results (item);
        }
        return NoError;
    });

    return response;
}

CreateHotlinkInstancesCommand::CreateHotlinkInstancesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String CreateHotlinkInstancesCommand::GetName () const
{
    return "CreateHotlinkInstances";
}

GS::Optional<GS::UniString> CreateHotlinkInstancesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "hotlinkInstances": {
                "type": "array",
                "description": "The hotlink instances to place.",
                "items": {
                    "$ref": "#/HotlinkInstanceCreation"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "hotlinkInstances"
        ]
    })";
}

GS::Optional<GS::UniString> CreateHotlinkInstancesCommand::GetRawResponseSchema () const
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

// Whether the project has a layer with this index. A tool default can still name a layer that
// has been deleted since; Archicad then refuses the new element with APIERR_BADINDEX.
static bool LayerExists (const API_AttributeIndex& layer)
{
    API_Attribute attribute = {};
    attribute.header.typeID = API_LayerID;
    attribute.header.index = layer;
    return ACAPI_Attribute_Get (&attribute) == NoError;
}

static GS::UniString NotALayerMessage (Int32 layerIndex)
{
    return GS::UniString::Printf ("layerIndex %d is not a layer of the project.", layerIndex);
}

GS::ObjectState CreateHotlinkInstancesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> hotlinkInstances;
    parameters.Get ("hotlinkInstances", hotlinkInstances);

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

    API_StoryInfo storyInfo = {};
    const bool haveStoryInfo = ACAPI_ProjectSetting_GetStorySettings (&storyInfo) == NoError;
    if (haveStoryInfo) {
        BMKillHandle ((GSHandle*) &storyInfo.data);
    }

    ACAPI_CallUndoableCommand ("Create Hotlink Instances", [&] () -> GSErrCode {
        for (const GS::ObjectState& instanceData : hotlinkInstances) {
            const GS::ObjectState* hotlinkNodeId = instanceData.Get ("hotlinkNodeId");
            const GS::ObjectState* origin = instanceData.Get ("origin");
            if (hotlinkNodeId == nullptr || origin == nullptr) {
                elements (CreateErrorResponse (APIERR_BADPARS, "hotlinkNodeId or origin is missing"));
                continue;
            }

            API_Element element = {};
#ifdef ServerMainVers_2600
            element.header.type   = API_HotlinkID;
#else
            element.header.typeID = API_HotlinkID;
#endif
            const GSErrCode defaultsErr = ACAPI_Element_GetDefaults (&element, nullptr);
            if (defaultsErr != NoError) {
                elements (CreateErrorResponse (defaultsErr, "Failed to get the hotlink instance defaults"));
                continue;
            }
            Int32 layerIndex = 0;
            if (instanceData.Get ("layerIndex", layerIndex) && layerIndex > 0) {
                element.header.layer = ACAPI_CreateAttributeIndex (layerIndex);
                if (!LayerExists (element.header.layer)) {
                    elements (CreateErrorResponse (APIERR_BADINDEX, NotALayerMessage (layerIndex)));
                    continue;
                }
            } else {
                // The hotlink tool's default layer can be deleted, and Archicad refuses the placement
                // with APIERR_BADINDEX: name that layer instead of placing the instance on another one.
                const GS::Optional<GS::ObjectState> missingLayer = GetMissingDefaultLayerError (element.header, &instanceData, true);
                if (missingLayer.HasValue ()) {
                    elements (*missingLayer);
                    continue;
                }
            }
            Int32 floorIndex;
            if (instanceData.Get ("floorIndex", floorIndex)) {
                element.header.floorInd = static_cast<short> (floorIndex);
            } else if (haveStoryInfo) {
                element.header.floorInd = storyInfo.actStory;
            }

            // The instance takes the node's own type: GetHotlinks hands out XRef
            // node ids as well as module ones, and a module instance of an XRef
            // node is a mismatch.
            API_HotlinkNode node = {};
            node.guid = GetGuidFromObjectState (*hotlinkNodeId);
            bool enableUnplaced = true;     // the node may have been created and not placed yet
            if (ACAPI_Hotlink_GetHotlinkNode (&node, &enableUnplaced) != NoError) {
                elements (CreateErrorResponse (APIERR_BADID, "hotlinkNodeId is not a hotlink node"));
                continue;
            }
            element.hotlink.type = node.type;
            element.hotlink.hotlinkNodeGuid = node.guid;

            double rotationAngle = 0.0;
            instanceData.Get ("rotationAngle", rotationAngle);
            bool mirrored = false;
            instanceData.Get ("mirrored", mirrored);
            element.hotlink.transformation = CreateHotlinkTransformation (Get3DCoordinateFromObjectState (*origin), rotationAngle, mirrored);

            // The placement options keep the tool defaults unless the caller sets them.
            Int32 floorDifference;
            if (instanceData.Get ("floorDifference", floorDifference)) {
                element.hotlink.floorDifference = static_cast<short> (floorDifference);
            }
            instanceData.Get ("skipNested", element.hotlink.skipNested);
            instanceData.Get ("suspendFixAngle", element.hotlink.suspendFixAngle);
            instanceData.Get ("ignoreTopFloorLinks", element.hotlink.ignoreTopFloorLinks);
            instanceData.Get ("relinkWallOpenings", element.hotlink.relinkWallOpenings);
            instanceData.Get ("adjustLevelDiffs", element.hotlink.adjustLevelDiffs);

            const GSErrCode err = ACAPI_Element_Create (&element, nullptr);
            if (err != NoError) {
                elements (CreateErrorResponse (err, "Failed to place the hotlink instance"));
                continue;
            }
            elements (CreateElementIdObjectState (element.header.guid));
        }
        return NoError;
    });

    return response;
}

ChangeHotlinkInstancesCommand::ChangeHotlinkInstancesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ChangeHotlinkInstancesCommand::GetName () const
{
    return "ChangeHotlinkInstances";
}

GS::Optional<GS::UniString> ChangeHotlinkInstancesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "hotlinkInstances": {
                "type": "array",
                "description": "The placed hotlink instances to change. Every field but elementId is optional; a field that is omitted keeps its current value.",
                "items": {
                    "$ref": "#/HotlinkInstanceChange"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "hotlinkInstances"
        ]
    })";
}

GS::Optional<GS::UniString> ChangeHotlinkInstancesCommand::GetRawResponseSchema () const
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

GS::ObjectState ChangeHotlinkInstancesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> hotlinkInstances;
    parameters.Get ("hotlinkInstances", hotlinkInstances);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ACAPI_CallUndoableCommand ("Change Hotlink Instances", [&] () -> GSErrCode {
        for (const GS::ObjectState& instanceData : hotlinkInstances) {
            const GS::ObjectState* elementId = instanceData.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            API_Element element = {};
            element.header.guid = GetGuidFromObjectState (*elementId);
            GSErrCode err = ACAPI_Element_Get (&element);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to get the element"));
                continue;
            }
            if (GetElemTypeId (element.header) != API_HotlinkID) {
                executionResults (CreateFailedExecutionResult (APIERR_BADELEMENTTYPE, "The element is not a hotlink instance"));
                continue;
            }

            API_Element mask;
            ACAPI_ELEMENT_MASK_CLEAR (mask);

            const GS::ObjectState* newOrigin = instanceData.Get ("origin");
            const bool hasRotation = instanceData.Contains ("rotationAngle");
            const bool hasMirrored = instanceData.Contains ("mirrored");
            if (newOrigin != nullptr && !hasRotation && !hasMirrored) {
                // A move keeps the matrix as it is - scale, skew and all - and
                // replaces only the translation.
                const API_Coord3D given = Get3DCoordinateFromObjectState (*newOrigin);
                element.hotlink.transformation.tmx[3] = given.x;
                element.hotlink.transformation.tmx[7] = given.y;
                if (newOrigin->Contains ("z")) {
                    element.hotlink.transformation.tmx[11] = given.z;
                }
                ACAPI_ELEMENT_MASK_SET (mask, API_HotlinkType, transformation);
            } else if (newOrigin != nullptr || hasRotation || hasMirrored) {
                // A rotation or a mirror rebuilds the planar matrix from its
                // decomposition; a scaled or non-planar placement loses that
                // part, which is what asking for a new angle means.
                API_Coord3D origin;
                double rotationAngle;
                bool mirrored;
                DecomposeHotlinkTransformation (element.hotlink.transformation, origin, rotationAngle, mirrored);
                if (newOrigin != nullptr) {
                    const API_Coord3D given = Get3DCoordinateFromObjectState (*newOrigin);
                    origin.x = given.x;
                    origin.y = given.y;
                    if (newOrigin->Contains ("z")) {
                        origin.z = given.z;
                    }
                }
                instanceData.Get ("rotationAngle", rotationAngle);
                instanceData.Get ("mirrored", mirrored);
                element.hotlink.transformation = CreateHotlinkTransformation (origin, rotationAngle, mirrored);
                ACAPI_ELEMENT_MASK_SET (mask, API_HotlinkType, transformation);
            }

            Int32 floorDifference;
            if (instanceData.Get ("floorDifference", floorDifference)) {
                element.hotlink.floorDifference = static_cast<short> (floorDifference);
                ACAPI_ELEMENT_MASK_SET (mask, API_HotlinkType, floorDifference);
            }
            if (instanceData.Get ("skipNested", element.hotlink.skipNested)) {
                ACAPI_ELEMENT_MASK_SET (mask, API_HotlinkType, skipNested);
            }
            if (instanceData.Get ("suspendFixAngle", element.hotlink.suspendFixAngle)) {
                ACAPI_ELEMENT_MASK_SET (mask, API_HotlinkType, suspendFixAngle);
            }
            if (instanceData.Get ("ignoreTopFloorLinks", element.hotlink.ignoreTopFloorLinks)) {
                ACAPI_ELEMENT_MASK_SET (mask, API_HotlinkType, ignoreTopFloorLinks);
            }
            if (instanceData.Get ("relinkWallOpenings", element.hotlink.relinkWallOpenings)) {
                ACAPI_ELEMENT_MASK_SET (mask, API_HotlinkType, relinkWallOpenings);
            }
            if (instanceData.Get ("adjustLevelDiffs", element.hotlink.adjustLevelDiffs)) {
                ACAPI_ELEMENT_MASK_SET (mask, API_HotlinkType, adjustLevelDiffs);
            }
            Int32 layerIndex = 0;
            if (instanceData.Get ("layerIndex", layerIndex) && layerIndex > 0) {
                element.header.layer = ACAPI_CreateAttributeIndex (layerIndex);
                if (!LayerExists (element.header.layer)) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADINDEX, NotALayerMessage (layerIndex)));
                    continue;
                }
                ACAPI_ELEMENT_MASK_SET (mask, API_Elem_Head, layer);
            }

            err = ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to change the hotlink instance"));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
}

// The node keeps a cache of its source file's content, and Archicad re-reads
// the file only when asked - the Hotlink Manager's Update button, which is
// UpdateHotlinks. ChangeHotlinkNodes is the Relink button: it repoints a
// node at another file. Neither is wrapped in ACAPI_CallUndoableCommand: the
// DevKit lists the hotlink node functions among the non-undoable data
// structure modifiers.
//
// After a relink and update Archicad may list the node under a new guid, with
// the placed instances moved to it, while the old guid stays readable without
// them (measured on AC29, #3503). So both commands return the id the node has
// afterwards: the node the instances read before the call point at now.

static GS::Array<API_Guid> GetInstancesOfHotlinkNode (const API_Guid& nodeGuid)
{
    GS::Array<API_Guid> instances;
    if (ACAPI_Hotlink_GetHotlinkInstances (&nodeGuid, &instances) != NoError) {
        instances.Clear ();
    }
    return instances;
}

static bool IsHotlinkNodeReadable (const API_Guid& nodeGuid)
{
    API_HotlinkNode node = {};
    node.guid = nodeGuid;
    bool enableUnplaced = true;
    return ACAPI_Hotlink_GetHotlinkNode (&node, &enableUnplaced) == NoError;
}

static bool AnyElementExists (const GS::Array<API_Guid>& elementGuids)
{
    for (const API_Guid& elementGuid : elementGuids) {
        API_Elem_Head head = {};
        if (LoadElementHeaderByGuid (elementGuid, head)) {
            return true;
        }
    }
    return false;
}

// The id of the node after a relink or update: the node the first instance
// that still exists points at; for a node without instances its own id while
// it can be read, else the node that has the given source, if any.
static API_Guid GetHotlinkNodeIdAfterwards (const API_Guid& nodeGuid, const GS::Array<API_Guid>& instancesBefore, const IO::Location* sourceLocation)
{
    for (const API_Guid& instanceGuid : instancesBefore) {
        API_Element element = {};
        element.header.guid = instanceGuid;
        if (ACAPI_Element_Get (&element) == NoError && GetElemTypeId (element.header) == API_HotlinkID && element.hotlink.hotlinkNodeGuid != APINULLGuid) {
            return element.hotlink.hotlinkNodeGuid;
        }
    }
    if (!IsHotlinkNodeReadable (nodeGuid) && sourceLocation != nullptr) {
        const GS::Optional<API_Guid> bySource = FindHotlinkNodeBySource (*sourceLocation);
        if (bySource.HasValue ()) {
            return bySource.Get ();
        }
    }
    return nodeGuid;
}

static GS::ObjectState CreateHotlinkNodeChangedResult (const API_Guid& nodeGuidAfterwards)
{
    GS::ObjectState result = CreateSuccessfulExecutionResult ();
    result.Add ("hotlinkNodeId", CreateGuidObjectState (nodeGuidAfterwards));
    return result;
}

UpdateHotlinksCommand::UpdateHotlinksCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String UpdateHotlinksCommand::GetName () const
{
    return "UpdateHotlinks";
}

GS::Optional<GS::UniString> UpdateHotlinksCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "hotlinkNodes": {
                "type": "array",
                "description": "The hotlink nodes to update, from GetHotlinks or CreateHotlinkNodes. Each node's cached content is re-read from its source file, as the Hotlink Manager's Update button does. Each result gives the id the node has afterwards, which after a relink may be a new one.",
                "items": {
                    "$ref": "#/HotlinkNodeReference"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "hotlinkNodes"
        ]
    })";
}

GS::Optional<GS::UniString> UpdateHotlinksCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/HotlinkNodeChangeResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState UpdateHotlinksCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> hotlinkNodes;
    parameters.Get ("hotlinkNodes", hotlinkNodes);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    for (const GS::ObjectState& nodeData : hotlinkNodes) {
        const GS::ObjectState* hotlinkNodeId = nodeData.Get ("hotlinkNodeId");
        if (hotlinkNodeId == nullptr) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "hotlinkNodeId is missing"));
            continue;
        }

        // Reading the node first tells a wrong id apart from a failed update
        // and gives the source path for the message.
        API_HotlinkNode node = {};
        node.guid = GetGuidFromObjectState (*hotlinkNodeId);
        bool enableUnplaced = true;     // the node may have been created and not placed yet
        if (ACAPI_Hotlink_GetHotlinkNode (&node, &enableUnplaced) != NoError) {
            executionResults (CreateFailedExecutionResult (APIERR_BADID, "hotlinkNodeId is not a hotlink node"));
            continue;
        }
        const GS::UniString sourcePath = node.sourceLocation != nullptr ? node.sourceLocation->ToDisplayText () : GS::UniString ();
        const GS::Array<API_Guid> instancesBefore = GetInstancesOfHotlinkNode (node.guid);

        const GSErrCode err = ACAPI_Hotlink_UpdateHotlinkCache (&node.guid);
        if (err != NoError) {
            executionResults (CreateFailedExecutionResult (err, "Failed to update the hotlink from " + sourcePath));
            continue;
        }
        executionResults (CreateHotlinkNodeChangedResult (GetHotlinkNodeIdAfterwards (node.guid, instancesBefore, node.sourceLocation)));
    }

    return response;
}

ChangeHotlinkNodesCommand::ChangeHotlinkNodesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ChangeHotlinkNodesCommand::GetName () const
{
    return "ChangeHotlinkNodes";
}

GS::Optional<GS::UniString> ChangeHotlinkNodesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "hotlinkNodes": {
                "type": "array",
                "description": "The hotlink nodes to repoint at another source file, as the Hotlink Manager's Relink button does. The placed instances stay where they are. Follow it with UpdateHotlinks to re-read the content from the new file, giving it the hotlinkNodeId each result returns: Archicad may give a relinked node a new id, and the id given then no longer has the placed instances.",
                "items": {
                    "$ref": "#/HotlinkNodeChange"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "hotlinkNodes"
        ]
    })";
}

GS::Optional<GS::UniString> ChangeHotlinkNodesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/HotlinkNodeChangeResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

GS::ObjectState ChangeHotlinkNodesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> hotlinkNodes;
    parameters.Get ("hotlinkNodes", hotlinkNodes);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    for (const GS::ObjectState& nodeData : hotlinkNodes) {
        const GS::ObjectState* hotlinkNodeId = nodeData.Get ("hotlinkNodeId");
        GS::UniString sourcePath;
        if (hotlinkNodeId == nullptr || !nodeData.Get ("sourceLocation", sourcePath) || sourcePath.IsEmpty ()) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "hotlinkNodeId or sourceLocation is missing"));
            continue;
        }
        IO::Location sourceLocation (sourcePath);
        IO::Name lastLocalName;
        if (sourceLocation.GetLastLocalName (&lastLocalName) != NoError) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "sourceLocation is not a valid path"));
            continue;
        }

        // The modify call takes the whole node, so it is read first; only the
        // source location is changed, the rest goes back as it came.
        API_HotlinkNode node = {};
        node.guid = GetGuidFromObjectState (*hotlinkNodeId);
        bool enableUnplaced = true;     // the node may have been created and not placed yet
        if (ACAPI_Hotlink_GetHotlinkNode (&node, &enableUnplaced) != NoError) {
            executionResults (CreateFailedExecutionResult (APIERR_BADID, "hotlinkNodeId is not a hotlink node"));
            continue;
        }
        // The read allocates sourceLocation on the heap and the node's
        // destructor frees it (see CreateHotlinkNodes), so the old location
        // is freed here and the new one handed over the same way.
        delete node.sourceLocation;
        node.sourceLocation = new IO::Location (sourceLocation);
        const GS::Array<API_Guid> instancesBefore = GetInstancesOfHotlinkNode (node.guid);

        const GSErrCode err = ACAPI_Hotlink_ModifyHotlinkNode (&node);
        if (err != NoError) {
            executionResults (CreateFailedExecutionResult (err, "Failed to change the hotlink node's source to " + sourcePath));
            continue;
        }
        executionResults (CreateHotlinkNodeChangedResult (GetHotlinkNodeIdAfterwards (node.guid, instancesBefore, &sourceLocation)));
    }

    return response;
}

// Breaking a node turns the elements of its placed instances into ordinary
// elements of the project (the Hotlink Manager's Break Hotlink); deleting a
// node removes it together with its placed instances (the Hotlink Manager's
// Delete). Both take the same input and differ only in the call, so one
// function runs both. Unlike Update and Change above they change elements,
// so they run in one undo step for the whole call, as DeleteElements does.
enum class HotlinkNodeRemoval {
    Break,
    Delete
};



static GS::ObjectState RemoveHotlinkNodes (const GS::ObjectState& parameters, HotlinkNodeRemoval removal)
{
    GS::Array<GS::ObjectState> hotlinkNodes;
    parameters.Get ("hotlinkNodes", hotlinkNodes);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    const bool isDelete = removal == HotlinkNodeRemoval::Delete;
    ACAPI_CallUndoableCommand (isDelete ? "Delete Hotlink Nodes" : "Break Hotlink Nodes", [&] () -> GSErrCode {
        for (const GS::ObjectState& nodeData : hotlinkNodes) {
            const GS::ObjectState* hotlinkNodeId = nodeData.Get ("hotlinkNodeId");
            if (hotlinkNodeId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "hotlinkNodeId is missing"));
                continue;
            }

            // Reading the node first tells a wrong id (or a node already gone
            // with its parent earlier in the same call) apart from a failed
            // removal, and gives the name for the message.
            API_HotlinkNode node = {};
            node.guid = GetGuidFromObjectState (*hotlinkNodeId);
            bool enableUnplaced = true;     // the node may have been created and not placed yet
            if (ACAPI_Hotlink_GetHotlinkNode (&node, &enableUnplaced) != NoError) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "hotlinkNodeId is not a hotlink node"));
                continue;
            }
            const GS::UniString name (node.name);
            const GS::Array<API_Guid> instancesBefore = GetInstancesOfHotlinkNode (node.guid);

            const GSErrCode err = isDelete
                ? ACAPI_Hotlink_DeleteHotlinkNode (&node.guid)
                : ACAPI_Hotlink_BreakHotlinkNode (&node.guid);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, (isDelete ? "Failed to delete the hotlink node " : "Failed to break the hotlink node ") + name));
                continue;
            }

            // Archicad answers NoError for a node it leaves as it was, e.g. the
            // old id of a relinked node (#3503), so the result is read back.
            if (AnyElementExists (instancesBefore)) {
                executionResults (CreateFailedExecutionResult (APIERR_GENERAL, "Archicad kept the placed instances of the hotlink node " + name +
                    (isDelete ? ": nothing was deleted." : ": nothing was broken.")));
                continue;
            }
            // Archicad keeps the node of a file in its hotlink cache after its placed instances are
            // deleted or broken: it is then only readable as an unplaced node (measured on AC30,
            // #3502). The hotlink is gone from the model, so that counts as removed; a node still
            // read among the placed ones, or one that had no instance to remove, was kept.
            API_HotlinkNode placedNode = {};
            placedNode.guid = node.guid;
            const bool keptPlaced = ACAPI_Hotlink_GetHotlinkNode (&placedNode) == NoError;
            if (keptPlaced || (instancesBefore.IsEmpty () && IsHotlinkNodeReadable (node.guid))) {
                executionResults (CreateFailedExecutionResult (APIERR_GENERAL, "Archicad kept the hotlink node " + name +
                    (instancesBefore.IsEmpty ()
                        // A node with no placed instance (made by CreateHotlinkNodes and never placed) is kept
                        // by Archicad: the call returns NoError and the node stays (#3502, AC29).
                        ? GS::UniString (": it has no placed instance, and Archicad does not ") + (isDelete ? "delete" : "break") +
                          " such a node. MergeFile of its file still works, it uses this node. If it was relinked, its instances moved to the node whose id ChangeHotlinkNodes or UpdateHotlinks returned; GetHotlinks lists it."
                        : GS::UniString (" after removing its placed instances."))));
                continue;
            }
            // Deleting asks for the node to go, and Archicad keeps it (unplaced) after it deleted its placed
            // instances: that is reported, as for a node that had no placed instance (#3520). Breaking keeps
            // the node by design (its elements stay), so a break with no placed instance left is a success.
            if (isDelete && IsHotlinkNodeReadable (node.guid)) {
                executionResults (CreateFailedExecutionResult (APIERR_GENERAL, GS::UniString::Printf ("Deleted: the %u placed instance(s) of the hotlink node ", static_cast<unsigned> (instancesBefore.GetSize ())) + name +
                    " and their elements. Kept: the node itself, which Archicad keeps with no placed instance and does not delete; MergeFile of its file uses it and GetHotlinks lists it."));
                continue;
            }
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    return response;
}

BreakHotlinkNodesCommand::BreakHotlinkNodesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String BreakHotlinkNodesCommand::GetName () const
{
    return "BreakHotlinkNodes";
}

GS::Optional<GS::UniString> BreakHotlinkNodesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "hotlinkNodes": {
                "type": "array",
                "description": "The hotlink nodes to break, from GetHotlinks or CreateHotlinkNodes. The elements of each node's placed instances stay in the project as ordinary elements, no longer tied to the source file, as the Hotlink Manager's Break Hotlink does. Archicad keeps the node afterwards with no placed instance, and a node that had no placed instance to break is an error item. In Teamwork the Hotlink and XRef management has to be reserved first (ReserveHotlinkCacheManagement).",
                "items": {
                    "$ref": "#/HotlinkNodeReference"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "hotlinkNodes"
        ]
    })";
}

GS::Optional<GS::UniString> BreakHotlinkNodesCommand::GetRawResponseSchema () const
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

GS::ObjectState BreakHotlinkNodesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    return RemoveHotlinkNodes (parameters, HotlinkNodeRemoval::Break);
}

DeleteHotlinkNodesCommand::DeleteHotlinkNodesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String DeleteHotlinkNodesCommand::GetName () const
{
    return "DeleteHotlinkNodes";
}

GS::Optional<GS::UniString> DeleteHotlinkNodesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "hotlinkNodes": {
                "type": "array",
                "description": "The hotlink nodes to delete, from GetHotlinks or CreateHotlinkNodes. Each node's placed instances are deleted with their elements, as the Hotlink Manager's Delete does. Archicad keeps the node itself afterwards, with no placed instance, so the item is an error that says the instances were deleted and the node kept; a node that had no placed instance to delete is an error item too; use BreakHotlinkNodes instead to keep the elements. In Teamwork the Hotlink and XRef management has to be reserved first (ReserveHotlinkCacheManagement).",
                "items": {
                    "$ref": "#/HotlinkNodeReference"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "hotlinkNodes"
        ]
    })";
}

GS::Optional<GS::UniString> DeleteHotlinkNodesCommand::GetRawResponseSchema () const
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

GS::ObjectState DeleteHotlinkNodesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    return RemoveHotlinkNodes (parameters, HotlinkNodeRemoval::Delete);
}

MergeFileCommand::MergeFileCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String MergeFileCommand::GetName () const
{
    return "MergeFile";
}

GS::Optional<GS::UniString> MergeFileCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "sourceLocation": {
                "type": "string",
                "description": "Absolute path of the file to merge: an Archicad project (.pln, .pla) or module (.mod). It cannot be a file the project already hotlinks with placed instances: breaking that hotlink would turn them into ordinary elements too. A node of the file with no placed instance (from CreateHotlinkNodes, or left by an earlier merge) is used for the merge, and Archicad keeps it afterwards with no placed instance; one that takes a single story, or whose reference story is not story 0 of the file, is refused."
            },
            "origin": {
                "$ref": "#/HotlinkOrigin",
                "description": "Optional. Where the origin of the file lands in the project. Defaults to the project origin; if z is omitted, it is 0."
            },
            "rotationAngle": {
                "type": "number",
                "description": "Optional rotation about the origin, counter-clockwise, in radians. Defaults to 0."
            },
            "mirrored": {
                "type": "boolean",
                "description": "Optional. Reflects the file's local X axis before the rotation. Defaults to false."
            },
            "floorIndex": {
                "type": "integer",
                "description": "Optional story of the project that the story with index 0 of the file goes to; the other stories of the file follow it. Defaults to 0, so each story of the file goes to the story with the same index."
            }
        },
        "additionalProperties": false,
        "required": [
            "sourceLocation"
        ]
    })";
}

GS::Optional<GS::UniString> MergeFileCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements",
                "description": "The elements the merge added to the model, every element of the file's model. Archicad leaves them grouped together, as it leaves the elements of a broken hotlink; UngroupElements dissolves the group."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

// The guids of every element of the current database.
static GS::HashSet<API_Guid> GetElementGuidSetOfCurrentDatabase ()
{
    GS::Array<API_Guid> guids;
    ACAPI_Element_GetElemList (API_ZombieElemID, &guids);
    GS::HashSet<API_Guid> guidSet;
    for (const API_Guid& guid : guids) {
        guidSet.Add (guid);
    }
    return guidSet;
}

GS::ObjectState MergeFileCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString sourcePath;
    if (!parameters.Get ("sourceLocation", sourcePath) || sourcePath.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "sourceLocation is missing.");
    }
    IO::Location sourceLocation (sourcePath);
    IO::Name lastLocalName;
    if (sourceLocation.GetLastLocalName (&lastLocalName) != NoError) {
        return CreateErrorResponse (APIERR_BADPARS, "sourceLocation is not a valid path.");
    }
    bool exists = false;
    if (IO::fileSystem.Contains (sourceLocation, &exists) != NoError || !exists) {
        return CreateErrorResponse (APIERR_BADPARS, "There is no file at sourceLocation '" + sourcePath + "'. Nothing was changed.");
    }
    // Breaking a hotlink node breaks every instance placed from it, so a file the project already
    // hotlinks would lose its hotlinks as well.
    // A node of the file with no placed instance (CreateHotlinkNodes without CreateHotlinkInstances)
    // breaks nothing, and Archicad neither deletes nor breaks it while it is unplaced (#3502), so the
    // merge places its instance from that node. Archicad keeps the node in its cache after the
    // break, unplaced (measured on AC30), so the next merge of the file goes through it again.
    const GS::Optional<API_Guid> existingNode = FindHotlinkNodeBySource (sourceLocation);
    API_Guid unplacedNodeGuid = APINULLGuid;
    if (existingNode.HasValue ()) {
        GS::Array<API_Guid> existingInstances;
        API_HotlinkNode existing = {};
        existing.guid = existingNode.Get ();
        bool enableUnplaced = true;
        // As in RemoveHotlinkNodes, a node whose instances cannot be read has none placed.
        const GSErrCode instancesErr = ACAPI_Hotlink_GetHotlinkInstances (&existing.guid, &existingInstances);
        const bool isUnplaced = (instancesErr != NoError || existingInstances.IsEmpty ()) &&
            ACAPI_Hotlink_GetHotlinkNode (&existing, &enableUnplaced) == NoError;
        if (!isUnplaced) {
            return CreateErrorResponse (APIERR_BADPARS, "The file is already hotlinked in the project (hotlinkNodeId " + APIGuidToString (existingNode.Get ()) +
                "): merging it would break that hotlink too. Nothing was changed.");
        }
        if (existing.storyRangeType != APIHotlink_AllStories) {
            return CreateErrorResponse (APIERR_BADPARS, "The project has a hotlink node of the file with no placed instance (hotlinkNodeId " + APIGuidToString (existingNode.Get ()) +
                ") that takes a single story of it, so a merge through it would leave out the other stories. Nothing was changed.");
        }
        // The merge puts story 0 of the file on floorIndex; a node with another reference story
        // (CreateHotlinkNodes' refFloorIndex) could shift the file's stories.
        if (existing.refFloorInd != 0) {
            return CreateErrorResponse (APIERR_BADPARS, "The project has a hotlink node of the file with no placed instance (hotlinkNodeId " + APIGuidToString (existingNode.Get ()) +
                ") whose reference story is not story 0 of the file, so a merge through it could put the file's stories on other stories. Nothing was changed.");
        }
        unplacedNodeGuid = existingNode.Get ();
    }

    API_Coord3D origin = {};
    const GS::ObjectState* originOS = parameters.Get ("origin");
    if (originOS != nullptr) {
        origin = Get3DCoordinateFromObjectState (*originOS);
    }
    double rotationAngle = 0.0;
    parameters.Get ("rotationAngle", rotationAngle);
    bool mirrored = false;
    parameters.Get ("mirrored", mirrored);
    Int32 floorIndex = 0;
    parameters.Get ("floorIndex", floorIndex);

    // The model elements are in the floor plan database, whatever window is in front.
    API_DatabaseInfo previousDatabase = {};
    bool switchedDatabase = false;
    GSErrCode err = SwitchCurrentDatabaseToFloorPlan (previousDatabase, switchedDatabase);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to make the floor plan the current database. Nothing was changed.");
    }
    const GS::OnExit restoreDatabase ([&] () {
        if (switchedDatabase) {
            ACAPI_Database_ChangeCurrentDatabase (&previousDatabase);
        }
    });

    // The merged elements are the ones that are new after the break.
    const GS::HashSet<API_Guid> elementsBefore = GetElementGuidSetOfCurrentDatabase ();

    // The Archicad API has no merge (the ACAPI_ProjectOperation functions open, save, close,
    // print and publish), so the file is placed as a hotlink, as CreateHotlinkNodes and
    // CreateHotlinkInstances do, and the hotlink is broken, as BreakHotlinkNodes does, which leaves
    // the placed elements as ordinary elements. One undo step; a step that fails returns its error
    // from the command, which undoes the steps before it.
    GS::Array<API_Guid> mergedElements;
    API_Guid instanceGuid = APINULLGuid;
    GSErrCode stepErr = NoError;
    GS::UniString failure;
    const GSErrCode undoErr = ACAPI_CallUndoableCommand ("Merge File", [&] () -> GSErrCode {
        const auto fail = [&] (GSErrCode failErr, const GS::UniString& message) -> GSErrCode {
            stepErr = failErr != NoError ? failErr : APIERR_GENERAL;
            failure = message;
            return stepErr;
        };

        // 1. The node, every story of the file, its story 0 as the reference story; or the file's
        // node that has no placed instance (see above).
        API_Guid nodeGuid = unplacedNodeGuid;
        GSErrCode apiErr = NoError;
        if (nodeGuid == APINULLGuid) {
            API_HotlinkNode hotlinkNode = {};
            hotlinkNode.type = APIHotlink_Module;
            hotlinkNode.storyRangeType = APIHotlink_AllStories;
            hotlinkNode.refFloorInd = 0;
            const GS::UniString nodeName = lastLocalName.ToString ();
            GS::ucsncpy (hotlinkNode.name, nodeName.ToUStr (), API_UniLongNameLen - 1);
            hotlinkNode.name[API_UniLongNameLen - 1] = 0;
            // API_HotlinkNode's destructor frees sourceLocation (see CreateHotlinkNodes); on failure it is
            // freed here and nulled.
            IO::Location* ownedLocation = new IO::Location (sourceLocation);
            hotlinkNode.sourceLocation = ownedLocation;
#ifdef ServerMainVers_2800
            ACAPI_Hotlink_GetHotlinkStoryInfo (&hotlinkNode);
#endif
            apiErr = ACAPI_Hotlink_CreateHotlinkNode (&hotlinkNode);
            if (apiErr != NoError) {
                delete ownedLocation;
                hotlinkNode.sourceLocation = nullptr;
                return fail (apiErr, "Failed to read the file as a hotlink module: it must be an Archicad project or module file that can be read, and not the open project.");
            }
            nodeGuid = hotlinkNode.guid;
        }

        // 2. One instance of it. The instance is gone after the break, so it goes on the ARCHICAD
        // Layer, which cannot be deleted, rather than on a default layer that may be hidden or gone.
        API_Element instance = {};
#ifdef ServerMainVers_2600
        instance.header.type = API_HotlinkID;
#else
        instance.header.typeID = API_HotlinkID;
#endif
        apiErr = ACAPI_Element_GetDefaults (&instance, nullptr);
        if (apiErr != NoError) {
            return fail (apiErr, "Failed to get the hotlink instance defaults.");
        }
        instance.header.layer = ACAPI_CreateAttributeIndex (1);
        instance.header.floorInd = static_cast<short> (floorIndex);
        instance.hotlink.type = APIHotlink_Module;
        instance.hotlink.hotlinkNodeGuid = nodeGuid;
        instance.hotlink.transformation = CreateHotlinkTransformation (origin, rotationAngle, mirrored);
        apiErr = ACAPI_Element_Create (&instance, nullptr);
        if (apiErr != NoError) {
            return fail (apiErr, "Failed to place the file as a hotlink instance (is floorIndex a story of the project?).");
        }
        instanceGuid = instance.header.guid;

        // 3. The break: the placed elements become ordinary elements and the node goes.
        apiErr = ACAPI_Hotlink_BreakHotlinkNode (&nodeGuid);
        if (apiErr != NoError) {
            return fail (apiErr, "Failed to break the hotlink, which turns the placed file into ordinary elements.");
        }

        // 4. Read back: the instance is gone, and the elements that are new are the merged ones.
        API_Elem_Head instanceHead = {};
        if (LoadElementHeaderByGuid (instanceGuid, instanceHead)) {
            return fail (APIERR_GENERAL, "Archicad kept the hotlink instance after breaking the hotlink.");
        }
        GS::Array<API_Guid> elementsAfter;
        ACAPI_Element_GetElemList (API_ZombieElemID, &elementsAfter);
        for (const API_Guid& guid : elementsAfter) {
            if (!elementsBefore.Contains (guid)) {
                mergedElements.Push (guid);
            }
        }
        return NoError;
    });

    if (stepErr != NoError || undoErr != NoError) {
        GS::UniString message = stepErr != NoError ? failure : GS::UniString ("Failed to open an undoable command.");
        // The command was undone; the instance is named when Archicad kept it all the same.
        API_Elem_Head instanceHead = {};
        if (instanceGuid != APINULLGuid && LoadElementHeaderByGuid (instanceGuid, instanceHead)) {
            message += " The hotlink instance was left in the project, with elementId " + APIGuidToString (instanceGuid) + "; delete its node with DeleteHotlinkNodes.";
        } else {
            message += " Nothing was merged.";
        }
        return CreateErrorResponse (stepErr != NoError ? stepErr : undoErr, message);
    }

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");
    for (const API_Guid& guid : mergedElements) {
        elements (CreateElementIdObjectState (guid));
    }
    return response;
}

GetHotlinkOwnersOfElementsCommand::GetHotlinkOwnersOfElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetHotlinkOwnersOfElementsCommand::GetName () const
{
    return "GetHotlinkOwnersOfElements";
}

GS::Optional<GS::UniString> GetHotlinkOwnersOfElementsCommand::GetInputParametersSchema () const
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

GS::Optional<GS::UniString> GetHotlinkOwnersOfElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "hotlinkOwners": {
                "type": "array",
                "description": "The hotlink each element comes from, aligned with the input.",
                "items": {
                    "$ref": "#/HotlinkOwnersOfElementOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "hotlinkOwners"
        ]
    })";
}

GS::ObjectState GetHotlinkOwnersOfElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& hotlinkOwners = response.AddList<GS::ObjectState> ("hotlinkOwners");

    for (const GS::ObjectState& elementOS : elements) {
        const GS::ObjectState* elementId = elementOS.Get ("elementId");
        if (elementId == nullptr) {
            hotlinkOwners (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        // Reading the header first tells a wrong id apart from an element
        // that is simply not in a hotlink.
        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        if (ACAPI_Element_GetHeader (&elemHead) != NoError) {
            hotlinkOwners (CreateErrorResponse (APIERR_BADID, "Failed to find the element."));
            continue;
        }

        // An element outside every hotlink gets no guid back (or an error),
        // so either case leaves the id out.
        GS::ObjectState ownersOS;
        API_Guid hotlinkElemGuid = APINULLGuid;
        const bool hasHotlinkElement = ACAPI_Hotlink_GetContainingHotlinkGuid (&elemHead.guid, &hotlinkElemGuid) == NoError && hotlinkElemGuid != APINULLGuid;
        if (hasHotlinkElement) {
            ownersOS.Add ("hotlinkElementId", CreateGuidObjectState (hotlinkElemGuid));
        }
        API_Guid hotlinkInstanceGuid = APINULLGuid;
        const bool hasHotlinkInstance = ACAPI_Hotlink_GetHotLinkOwner (&elemHead.guid, &hotlinkInstanceGuid) == NoError && hotlinkInstanceGuid != APINULLGuid;
        if (hasHotlinkInstance) {
            ownersOS.Add ("hotlinkInstanceId", CreateGuidObjectState (hotlinkInstanceGuid));
        }
        ownersOS.Add ("isInHotlink", hasHotlinkElement || hasHotlinkInstance);
        hotlinkOwners (ownersOS);
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "GetHotlinkOwnersOfElements requires Archicad 27 or newer.");
#endif
}

// The elements inside a placed instance are proxies: copies made in this
// project with guids of their own. Archicad keeps, per instance, which element
// of the source file each proxy was made from.

GetHotlinkProxyElementTableCommand::GetHotlinkProxyElementTableCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetHotlinkProxyElementTableCommand::GetName () const
{
    return "GetHotlinkProxyElementTable";
}

GS::Optional<GS::UniString> GetHotlinkProxyElementTableCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "hotlinkInstances": {
                "type": "array",
                "description": "The placed hotlink instances: elements of type Hotlink, for example the hotlinkId of an element inside one. Not the nodes GetHotlinks returns.",
                "items": {
                    "$ref": "#/ElementIdArrayItem"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "hotlinkInstances"
        ]
    })";
}

GS::Optional<GS::UniString> GetHotlinkProxyElementTableCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "proxyElementTables": {
                "type": "array",
                "description": "One item per requested instance, in order: its proxy elements with the source elements they were made from, or an error.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/HotlinkProxyElementTable"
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
            "proxyElementTables"
        ]
    })";
}

GS::ObjectState GetHotlinkProxyElementTableCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> hotlinkInstances;
    parameters.Get ("hotlinkInstances", hotlinkInstances);

    GS::ObjectState response;
    const auto& proxyElementTables = response.AddList<GS::ObjectState> ("proxyElementTables");

    for (const GS::ObjectState& instanceData : hotlinkInstances) {
        const GS::ObjectState* elementId = instanceData.Get ("elementId");
        if (elementId == nullptr) {
            proxyElementTables (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        // Checked here so a node id or another element gets a clear message
        // rather than a bare error code from the table call.
        API_Elem_Head header = {};
        header.guid = GetGuidFromObjectState (*elementId);
        GSErrCode err = ACAPI_Element_GetHeader (&header);
        if (err != NoError) {
            proxyElementTables (CreateErrorResponse (err, "Failed to get the element"));
            continue;
        }
        if (GetElemTypeId (header) != API_HotlinkID) {
            proxyElementTables (CreateErrorResponse (APIERR_BADELEMENTTYPE, "The element is not a hotlink instance"));
            continue;
        }

        GS::HashTable<API_Guid, API_Guid> proxyElementTable;
        err = ACAPI_Hotlink_GetHotlinkProxyElementTable (&header.guid, &proxyElementTable);
        if (err != NoError) {
            proxyElementTables (CreateErrorResponse (err, "Failed to get the proxy element table of the hotlink instance"));
            continue;
        }

        GS::ObjectState item;
        const auto& proxyElements = item.AddList<GS::ObjectState> ("proxyElements");
        for (const auto& kv : proxyElementTable) {
            GS::ObjectState proxyElement;
#ifdef ServerMainVers_2800
            proxyElement.Add ("proxyElementId", CreateGuidObjectState (kv.key));
            proxyElement.Add ("sourceElementId", CreateGuidObjectState (kv.value));
#else
            proxyElement.Add ("proxyElementId", CreateGuidObjectState (*kv.key));
            proxyElement.Add ("sourceElementId", CreateGuidObjectState (*kv.value));
#endif
            proxyElements (proxyElement);
        }
        proxyElementTables (item);
    }

    return response;
}

GetHotlinkSourceStatusCommand::GetHotlinkSourceStatusCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetHotlinkSourceStatusCommand::GetName () const
{
    return "GetHotlinkSourceStatus";
}

GS::Optional<GS::UniString> GetHotlinkSourceStatusCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "hotlinks": {
                "type": "array",
                "description": "The source files of hotlinks of the project: the location of each node GetHotlinks returns. Archicad tells the status only of these; any other path, an existing file or not, gets an error item saying it is not the source of a hotlink of this project.",
                "items": {
                    "$ref": "#/HotlinkSourceReference"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "hotlinks"
        ]
    })";
}

GS::Optional<GS::UniString> GetHotlinkSourceStatusCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "hotlinkSourceStatuses": {
                "type": "array",
                "description": "One item per requested hotlink, in order: the availability of its source file, or an error.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/HotlinkSourceStatusResult"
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
            "hotlinkSourceStatuses"
        ]
    })";
}

#ifdef ServerMainVers_2700
static const char* GetHotlinkSourceStatusName (API_HotlinkSourceStatus status)
{
    switch (status) {
        case API_HotlinkSource_AuthCanceld:         return "AuthCanceld";
        case API_HotlinkSource_SourceMissing:       return "SourceMissing";
        case API_HotlinkSource_SourceAvailable:     return "SourceAvailable";
        case API_HotlinkSource_SourceNotAccessible: return "SourceNotAccessible";
        case API_HotlinkSource_SourceIncompatible:  return "SourceIncompatible";
        case API_HotlinkSource_SourceOffline:       return "SourceOffline";
        default:                                    return nullptr;
    }
}
#endif

GS::ObjectState GetHotlinkSourceStatusCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> hotlinks;
    parameters.Get ("hotlinks", hotlinks);

    GS::ObjectState response;
    const auto& hotlinkSourceStatuses = response.AddList<GS::ObjectState> ("hotlinkSourceStatuses");

    for (const GS::ObjectState& hotlinkData : hotlinks) {
        GS::UniString sourcePath;
        if (!hotlinkData.Get ("location", sourcePath) || sourcePath.IsEmpty ()) {
            hotlinkSourceStatuses (CreateErrorResponse (APIERR_BADPARS, "location is missing"));
            continue;
        }
        const IO::Location sourceLocation (sourcePath);

        API_HotlinkSourceStatus status = API_HotlinkSource_SourceMissing;
        const GSErrCode err = ACAPI_Hotlink_GetHotlinkSourceStatus (&sourceLocation, &status);
        if (err != NoError) {
            // Archicad only knows the status of the sources of the hotlink nodes of this project:
            // any other path is refused (APIERR_REFUSEDPAR), whether the file exists or not.
            if (err == APIERR_NOPLAN) {
                hotlinkSourceStatuses (CreateErrorResponse (err, "Failed to get the status of the hotlink source " + sourcePath + ": there is no open project."));
                continue;
            }
            bool exists = false;
            const bool fileExists = IO::fileSystem.Contains (sourceLocation, &exists) == NoError && exists;
            hotlinkSourceStatuses (CreateErrorResponse (err, (fileExists ? "The file '" : "There is no file at '") + sourcePath +
                (fileExists ? "' exists but" : "', and it") +
                " is not the source of a hotlink of this project: Archicad only tells the status of the source files of the project's hotlinks (the locations GetHotlinks returns)."));
            continue;
        }
        const char* statusName = GetHotlinkSourceStatusName (status);
        if (statusName == nullptr) {
            hotlinkSourceStatuses (CreateErrorResponse (APIERR_GENERAL, "Unknown hotlink source status of " + sourcePath));
            continue;
        }

        GS::ObjectState item;
        item.Add ("status", GS::UniString (statusName));
        hotlinkSourceStatuses (item);
    }

    return response;
#else
    UNUSED_PARAMETER (parameters);
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

#ifdef ServerMainVers_2700
// The API_UnitConversionPrefID enumerators by their names without the APIUnitConv_ prefix.
struct UnitConversionPreferenceName {
    const char*                 name;
    API_UnitConversionPrefID    preference;
};

static const UnitConversionPreferenceName UnitConversionPreferences[] = {
    { "WorkModel",       APIUnitConv_WorkModel },
    { "WorkLayout",      APIUnitConv_WorkLayout },
    { "WorkAngle",       APIUnitConv_WorkAngle },
    { "DimLinear",       APIUnitConv_DimLinear },
    { "DimAngle",        APIUnitConv_DimAngle },
    { "DimRadial",       APIUnitConv_DimRadial },
    { "DimLevel",        APIUnitConv_DimLevel },
    { "DimElevation",    APIUnitConv_DimElevation },
    { "DimDoorWindow",   APIUnitConv_DimDoorWindow },
    { "DimParapet",      APIUnitConv_DimParapet },
    { "DimArea",         APIUnitConv_DimArea },
    { "CalcLength",      APIUnitConv_CalcLength },
    { "CalcArea",        APIUnitConv_CalcArea },
    { "CalcVolume",      APIUnitConv_CalcVolume },
    { "CalcAngle",       APIUnitConv_CalcAngle }
};

static bool ParseUnitConversionPreference (const GS::UniString& name, API_UnitConversionPrefID& preference)
{
    for (const auto& entry : UnitConversionPreferences) {
        if (name == entry.name) {
            preference = entry.preference;
            return true;
        }
    }
    return false;
}
#endif

ConvertUnitValuesCommand::ConvertUnitValuesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ConvertUnitValuesCommand::GetName () const
{
    return "ConvertUnitValues";
}

GS::Optional<GS::UniString> ConvertUnitValuesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "values": {
                "type": "array",
                "description": "The values to convert.",
                "items": {
                    "$ref": "#/UnitValueConversionData"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "values"
        ]
    })";
}

GS::Optional<GS::UniString> ConvertUnitValuesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "convertedValues": {
                "type": "array",
                "description": "The converted values, in the order of the input. A value that cannot be converted is an error item.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/ConvertedUnitValue"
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
            "convertedValues"
        ]
    })";
}

GS::ObjectState ConvertUnitValuesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> values;
    parameters.Get ("values", values);

    GS::ObjectState response;
    const auto& convertedValues = response.AddList<GS::ObjectState> ("convertedValues");

    for (const GS::ObjectState& value : values) {
        API_UnitConversionData unitConversionData = {};
        if (!value.Get ("value", unitConversionData.value)) {
            convertedValues (CreateErrorResponse (APIERR_BADPARS, "value is missing"));
            continue;
        }

        GS::UniString preference;
        value.Get ("preference", preference);
        if (!ParseUnitConversionPreference (preference, unitConversionData.unitConvPref)) {
            convertedValues (CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("Invalid preference '%T'.", preference.ToPrintf ())));
            continue;
        }

        const GSErrCode err = ACAPI_Conversion_GetConvertedUnitValue (&unitConversionData);
        if (err != NoError) {
            convertedValues (CreateErrorResponse (err, "Failed to convert the value."));
            continue;
        }

        convertedValues (GS::ObjectState (
            "convertedValue", GS::UniString (unitConversionData.convertedValue),
            "extraAccuracy", GS::UniString (unitConversionData.extraAccuracy),
            "unit", GS::UniString (unitConversionData.unit)));
    }

    return response;
#else
    (void) parameters;
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}

GetRenovationStatusNamesCommand::GetRenovationStatusNamesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetRenovationStatusNamesCommand::GetName () const
{
    return "GetRenovationStatusNames";
}

GS::Optional<GS::UniString> GetRenovationStatusNamesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "renovationStatuses": {
                "type": "array",
                "description": "The renovation statuses an element can have, in the order Existing, New, Demolished.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/RenovationStatusName"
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
            "renovationStatuses"
        ]
    })";
}

GS::ObjectState GetRenovationStatusNamesCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    // API_UndefinedStatus and API_DefaultStatus (input only) are not statuses an element has.
    struct RenovationStatusName {
        const char*                 name;
        API_RenovationStatusType    status;
    };
    static const RenovationStatusName Statuses[] = {
        { "Existing",   API_ExistingStatus },
        { "New",        API_NewStatus },
        { "Demolished", API_DemolishedStatus }
    };

    GS::ObjectState response;
    const auto& renovationStatuses = response.AddList<GS::ObjectState> ("renovationStatuses");

    for (const auto& status : Statuses) {
        GS::UniString name;
        const GSErrCode err = ACAPI_Renovation_GetRenovationStatusName (status.status, &name);
        if (err != NoError) {
            renovationStatuses (CreateErrorResponse (err, GS::UniString ("Failed to get the name of the renovation status '") + status.name + "'."));
            continue;
        }

        renovationStatuses (GS::ObjectState (
            "status", GS::UniString (status.name),
            "name", name));
    }

    return response;
#else
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "This command requires Archicad 27 or newer.");
#endif
}
