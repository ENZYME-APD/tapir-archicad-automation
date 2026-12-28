#include "NavigatorCommands.hpp"
#include "ElementGDLParameterCommands.hpp"
#include "MigrationHelper.hpp"
#include "Base64Converter.hpp"
#include "Transformation2D.hpp"
#include "Matrix2.hpp"
#include "TM.h"
#include "Folder.hpp"
#include "File.hpp"
#include <memory>
#include <vector>
#include <algorithm>
#include <cmath>

static GS::HashTable<GS::UniString, API_Guid> GetPublisherSetNameGuidTable()
{
    GS::HashTable<GS::UniString, API_Guid> table;

    Int32 numberOfPublisherSets = 0;
    ACAPI_Navigator_GetNavigatorSetNum(&numberOfPublisherSets);

    API_NavigatorSet set = {};
    for (Int32 ii = 0; ii < numberOfPublisherSets; ++ii) {
        set.mapId = API_PublisherSets;
        GSErrCode err = ACAPI_Navigator_GetNavigatorSet(&set, &ii);
        if (err == NoError) {
            table.Add(set.name, set.rootGuid);
        }
    }

    return table;
}

// The saved local or LAN output folder of a publisher set, empty when it publishes elsewhere.
static IO::Location GetPublisherSetPath (const API_Guid& rootGuid)
{
    Int32 numberOfPublisherSets = 0;
    ACAPI_Navigator_GetNavigatorSetNum (&numberOfPublisherSets);

    for (Int32 ii = 0; ii < numberOfPublisherSets; ++ii) {
        API_NavigatorSet set = {};
        set.mapId = API_PublisherSets;
        set.wantsExtraInfo = true;
        const GSErrCode err = ACAPI_Navigator_GetNavigatorSet (&set, &ii);

        // The publishing parameters are allocated by Archicad and owned by the caller.
        std::unique_ptr<IO::Location> path (set.path);
        std::unique_ptr<IO::Location> twFileServerPath (set.twFileServerPath);
        std::unique_ptr<GS::UniString> host (set.host);
        std::unique_ptr<GS::UniString> dirName (set.dirName);

        if (err == NoError && set.rootGuid == rootGuid) {
            // For a set published to a BIMcloud/Teamwork file server, path is only the
            // temporary local folder Archicad uploads from, so no folder is reported.
            if (path == nullptr || twFileServerPath != nullptr) {
                return {};
            }
            return *path;
        }
    }

    return {};
}

static const UInt32 MaxScannedOutputEntries = 20000;

// Collects the files under the folder with their modification times. Returns false when the
// folder holds more than MaxScannedOutputEntries entries, so a huge folder is not listed.
static bool CollectFileTimes (const IO::Location& folderLoc, GS::HashTable<GS::UniString, GSTime>& fileTimes, UInt32& entryCount)
{
    IO::Folder folder (folderLoc);
    if (folder.GetStatus () != NoError) {
        return true;
    }

    bool withinLimit = true;
    GS::Array<IO::Location> subFolders;
    folder.Enumerate ([&] (const IO::Name& name, bool isFolder) {
        if (!withinLimit || ++entryCount > MaxScannedOutputEntries) {
            withinLimit = false;
            return;
        }

        const IO::Location entryLoc (folderLoc, name);
        if (isFolder) {
            subFolders.Push (entryLoc);
            return;
        }

        GSTime modificationTime = 0;
        IO::File (entryLoc).GetModificationTime (&modificationTime);
        fileTimes.Put (entryLoc.ToDisplayText (), modificationTime);
    });

    for (const IO::Location& subFolder : subFolders) {
        if (!withinLimit || !CollectFileTimes (subFolder, fileTimes, entryCount)) {
            return false;
        }
    }

    return withinLimit;
}

static bool CollectFileTimes (const IO::Location& folderLoc, GS::HashTable<GS::UniString, GSTime>& fileTimes)
{
    UInt32 entryCount = 0;
    return CollectFileTimes (folderLoc, fileTimes, entryCount);
}

PublishPublisherSetCommand::PublishPublisherSetCommand() :
    CommandBase(CommonSchema::Used)
{
}

GS::String PublishPublisherSetCommand::GetName() const
{
    return "PublishPublisherSet";
}

GS::Optional<GS::UniString> PublishPublisherSetCommand::GetInputParametersSchema() const
{
    return R"({
        "type": "object",
        "properties": {
            "publisherSetName": {
                "type": "string",
                "description": "The name of the publisher set.",
                "minLength": 1
            },
            "outputPath": {
                "type": "string",
                "description": "Full local or LAN path for publishing. Optional, by default the path set in the settings of the publisher set will be used.",
                "minLength": 1
            },
            "selectedNavigatorItemIds": {
                "$ref": "#/NavigatorItemIds",
                "description": "Optional publisher-tree navigator items to publish instead of the whole publisher set. Each item wraps its id in navigatorItemId, as the items of GetNavigatorItemTree do: [{\"navigatorItemId\": {\"guid\": \"6E1C3A9B-0F2D-4B8E-9C7A-1D2E3F405162\"}}], not [{\"guid\": \"...\"}]."
            }
        },
        "additionalProperties": false,
        "required": [
            "publisherSetName"
        ]
    })";
}

GS::Optional<GS::UniString> PublishPublisherSetCommand::GetRawResponseSchema() const
{
    return R"({
        "type": "object",
        "properties": {
            "outputFolder": {
                "type": "string",
                "description": "The local or LAN folder the set was published to: outputPath, else the path saved in the publisher set. Absent when the set publishes elsewhere (to the Internet or a BIMcloud/Teamwork file server)."
            },
            "writtenFiles": {
                "type": "array",
                "description": "Full paths of the files in outputFolder and its subfolders that were created or changed while the command ran, as found when Archicad reported the publishing finished. Absent when outputFolder is absent or holds more than 20000 files and folders.",
                "items": {
                    "type": "string"
                }
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::ObjectState PublishPublisherSetCommand::Execute(const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString publisherSetName;
    parameters.Get("publisherSetName", publisherSetName);

    // Archicad does not refuse items of the wrong shape by the input schema, so they are checked
    // here, before the name, and the error says what is wrong with them.
    GS::Array<API_Guid> selectedLinks;
    const GS::Array<API_Guid>* selectedLinksPtr = nullptr;
    if (parameters.Contains("selectedNavigatorItemIds")) {
        GS::Array<GS::ObjectState> selectedNavigatorItemIds;
        parameters.Get("selectedNavigatorItemIds", selectedNavigatorItemIds);

        for (const GS::ObjectState& navigatorItemIdArrayItem : selectedNavigatorItemIds) {
            const API_Guid selectedGuid = GetGuidFromNavigatorItemIdArrayItem(navigatorItemIdArrayItem);
            if (selectedGuid == APINULLGuid) {
                return CreateErrorResponse(APIERR_BADPARS, "selectedNavigatorItemId is corrupt or missing. Each item must be {\"navigatorItemId\": {\"guid\": \"...\"}}.");
            }
            selectedLinks.Push(selectedGuid);
        }

        if (!selectedLinks.IsEmpty()) {
            selectedLinksPtr = &selectedLinks;
        }
    }

    const auto publisherSetNameGuidTable = GetPublisherSetNameGuidTable();
    if (!publisherSetNameGuidTable.ContainsKey(publisherSetName)) {
        return CreateErrorResponse(Error, GS::UniString("Not valid publisher set name: no publisher set is named \"") + publisherSetName + "\". GetPublisherSets lists the names.");
    }

    API_PublishPars publishPars = {};
    publishPars.guid = publisherSetNameGuidTable.Get(publisherSetName);

    IO::Location outputFolder;
    if (parameters.Contains("outputPath")) {
        GS::UniString outputPath;
        parameters.Get("outputPath", outputPath);
        publishPars.path = new IO::Location(outputPath);
        outputFolder = *publishPars.path;
    } else {
        outputFolder = GetPublisherSetPath(publishPars.guid);
    }

    // The API reports neither the files it writes nor a later end of publishing, so the files
    // are found by comparing the output folder before and after the call.
    GS::HashTable<GS::UniString, GSTime> filesBefore;
    bool canListFiles = !outputFolder.IsEmpty() && CollectFileTimes(outputFolder, filesBefore);

    GSErrCode err = ACAPI_ProjectOperation_Publish(&publishPars, selectedLinksPtr);
    delete publishPars.path;

    if (err != NoError) {
        return CreateErrorResponse(err, "Publishing failed. Check output path!");
    }

    GS::ObjectState response;
    if (outputFolder.IsEmpty()) {
        return response;
    }

    response.Add("outputFolder", outputFolder.ToDisplayText());

    GS::HashTable<GS::UniString, GSTime> filesAfter;
    canListFiles = canListFiles && CollectFileTimes(outputFolder, filesAfter);
    if (canListFiles) {
        std::vector<GS::UniString> writtenFiles;
        filesAfter.Enumerate([&](const GS::UniString& path, const GSTime& modificationTime) {
            if (!filesBefore.ContainsKey(path) || filesBefore.Get(path) != modificationTime) {
                writtenFiles.push_back(path);
            }
        });
        std::sort(writtenFiles.begin(), writtenFiles.end());

        const auto& writtenFilesList = response.AddList<GS::UniString>("writtenFiles");
        for (const GS::UniString& path : writtenFiles) {
            writtenFilesList(path);
        }
    }

    return response;
}

GetPublisherSetsCommand::GetPublisherSetsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetPublisherSetsCommand::GetName () const
{
    return "GetPublisherSets";
}

GS::Optional<GS::UniString> GetPublisherSetsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "publisherSets": {
                "type": "array",
                "description": "The publisher sets of the project, in the order of the Publisher Sets map.",
                "items": {
                    "type": "object",
                    "properties": {
                        "name": {
                            "type": "string",
                            "description": "The name of the publisher set."
                        },
                        "rootNavigatorItemId": {
                            "$ref": "#/NavigatorItemId",
                            "description": "The navigator item ID of the root of the publisher set."
                        },
                        "path": {
                            "type": "string",
                            "description": "The saved local or LAN output path, when the set is published to files. When it is also uploaded to a Teamwork file server, this is the temporary local path."
                        },
                        "twFileServerPath": {
                            "type": "string",
                            "description": "The saved output path on the Teamwork file server, when the set is published to files onto a file server."
                        },
                        "host": {
                            "type": "string",
                            "description": "The saved host name, when the set is published to the Internet."
                        },
                        "dirName": {
                            "type": "string",
                            "description": "The saved directory name on the host, when the set is published to the Internet."
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "name",
                        "rootNavigatorItemId"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "publisherSets"
        ]
    })";
}

GS::ObjectState GetPublisherSetsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    Int32 numberOfPublisherSets = 0;
    GSErrCode err = ACAPI_Navigator_GetNavigatorSetNum (&numberOfPublisherSets);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the number of publisher sets.");
    }

    GS::ObjectState response;
    const auto& publisherSets = response.AddList<GS::ObjectState> ("publisherSets");

    for (Int32 ii = 0; ii < numberOfPublisherSets; ++ii) {
        API_NavigatorSet set = {};
        set.mapId = API_PublisherSets;
        set.wantsExtraInfo = true;
        err = ACAPI_Navigator_GetNavigatorSet (&set, &ii);

        // The publishing parameters are allocated by Archicad and owned by the caller.
        std::unique_ptr<IO::Location> path (set.path);
        std::unique_ptr<IO::Location> twFileServerPath (set.twFileServerPath);
        std::unique_ptr<GS::UniString> host (set.host);
        std::unique_ptr<GS::UniString> dirName (set.dirName);

        if (err != NoError) {
            continue;
        }

        GS::ObjectState setOS;
        // Converted as GetPublisherSetNameGuidTable does, so the name can be passed to PublishPublisherSet.
        setOS.Add ("name", GS::UniString (set.name));
        setOS.Add ("rootNavigatorItemId", CreateGuidObjectState (set.rootGuid));
        if (path != nullptr) {
            setOS.Add ("path", path->ToDisplayText ());
        }
        if (twFileServerPath != nullptr) {
            setOS.Add ("twFileServerPath", twFileServerPath->ToDisplayText ());
        }
        if (host != nullptr) {
            setOS.Add ("host", *host);
        }
        if (dirName != nullptr) {
            setOS.Add ("dirName", *dirName);
        }
        publisherSets (setOS);
    }

    return response;
}

UpdateDrawingsCommand::UpdateDrawingsCommand() :
    CommandBase(CommonSchema::Used)
{
}

GS::String UpdateDrawingsCommand::GetName() const
{
    return "UpdateDrawings";
}

GS::Optional<GS::UniString> UpdateDrawingsCommand::GetInputParametersSchema() const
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

GS::Optional<GS::UniString> UpdateDrawingsCommand::GetRawResponseSchema() const
{
    return R"({
        "type": "object",
        "description": "success is true only when every given Drawing was updated; otherwise error says how many were not, and executionResults which.",
        "properties": {
            "success": {
                "type": "boolean"
            },
            "error": {
                "$ref": "#/Error"
            },
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": [
            "success"
        ]
    })";
}

#ifdef ServerMainVers_2700
// The status of a Drawing (see DrawingStatusToString), read in the database of its layout: the function finds a
// Drawing only in the current one. The starting database is put back.
static GSErrCode GetDrawingStatus (const API_Guid& drawingGuid, Int32& status)
{
    API_Guid guid = drawingGuid;
    GSErrCode err = ACAPI_Drawing_CheckDrawingStatus (&guid, &status);
    if (err == NoError) {
        return NoError;
    }
    API_DatabaseInfo startingDatabase = {};
    API_DatabaseInfo layoutDatabase = {};
    if (ACAPI_Database_GetCurrentDatabase (&startingDatabase) != NoError ||
        ACAPI_Database_GetContainingDatabase (&drawingGuid, &layoutDatabase) != NoError ||
        ACAPI_Window_GetDatabaseInfo (&layoutDatabase) != NoError ||
        ACAPI_Database_ChangeCurrentDatabase (&layoutDatabase) != NoError) {
        return err;
    }
    err = ACAPI_Drawing_CheckDrawingStatus (&guid, &status);
    ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
    return err;
}
#endif

GS::ObjectState UpdateDrawingsCommand::Execute(const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> elements;
    parameters.Get("elements", elements);

    GS::Array<GS::ObjectState> results;
    GS::Array<API_Guid> drawings;
    GS::Array<UIndex> resultIndices;
    for (const GS::ObjectState& element : elements) {
        const API_Guid guid = GetGuidFromElementsArrayItem (element);
        API_Element drawing = {};
        GSErrCode err = ACAPI_Element_GetElementFromAnywhere (&guid, &drawing);
        if (err != NoError) {
            results.Push (CreateFailedExecutionResult (err, "Failed to find the element."));
        } else if (GetElemTypeId (drawing.header) != API_DrawingID) {
            results.Push (CreateFailedExecutionResult (APIERR_BADPARS, "The element is not a Drawing."));
        } else {
            drawings.Push (guid);
            resultIndices.Push (results.GetSize ());
            results.PushNew ();
        }
    }

    const GSErrCode updateErr = drawings.IsEmpty () ? NoError : ACAPI_Drawing_Update_Drawings (drawings);
    for (UIndex i = 0; i < drawings.GetSize (); ++i) {
        // Archicad answers NoError for a Drawing it did not update as well, e.g. when it cannot reach the source,
        // so the status is read afterwards. A Drawing without one (on a master layout) cannot be checked.
        Int32 status = 1;
        if (updateErr != NoError) {
            results[resultIndices[i]] = CreateFailedExecutionResult (updateErr, "Failed to update the drawing.");
        } else if (GetDrawingStatus (drawings[i], status) == NoError && status != 1) {
            results[resultIndices[i]] = CreateFailedExecutionResult (APIERR_GENERAL, status == 0
                ? "Archicad did not update the drawing: its status is still Modified."
                : "Archicad did not confirm the update: the status of the drawing is Unknown (not checked), which it also is when Archicad cannot reach the source.");
        } else {
            results[resultIndices[i]] = CreateSuccessfulExecutionResult ();
        }
    }

    GS::ObjectState response;
    UInt32 failed = 0;
    const GS::ObjectState* firstError = nullptr;
    for (const GS::ObjectState& result : results) {
        const GS::ObjectState* resultError = result.Get ("error");
        if (resultError != nullptr) {
            failed++;
            firstError = firstError != nullptr ? firstError : resultError;
        }
    }
    if (failed == 0) {
        response = CreateSuccessfulExecutionResult ();
    } else {
        GS::Int32 code = APIERR_GENERAL;
        GS::UniString message;
        firstError->Get ("code", code);
        firstError->Get ("message", message);
        response = CreateFailedExecutionResult (code, results.GetSize () == 1
            ? message
            : GS::UniString::Printf ("%u of %u drawings were not updated. The first: ", failed, results.GetSize ()) + message);
    }
    response.Add ("executionResults", results);
    return response;
#else
    (void) parameters;
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "DrawingUpdateCommand is not supported in Archicad versions earlier than 27.");
#endif
}

GetDrawingContentBoxesCommand::GetDrawingContentBoxesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetDrawingContentBoxesCommand::GetName () const
{
    return "GetDrawingContentBoxes";
}

GS::Optional<GS::UniString> GetDrawingContentBoxesCommand::GetInputParametersSchema () const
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

GS::Optional<GS::UniString> GetDrawingContentBoxesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "contentBoxes": {
                "type": "array",
                "description": "One item per input element, in the same order: the full content box of the Drawing, or an error.",
                "items": {
                    "oneOf": [
                        {
                            "$ref": "#/DrawingContentBox"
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
            "contentBoxes"
        ]
    })";
}

GS::ObjectState GetDrawingContentBoxesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);

    GS::ObjectState response;
    const auto& contentBoxes = response.AddList<GS::ObjectState> ("contentBoxes");

    for (const GS::ObjectState& element : elements) {
        const GS::ObjectState* elementId = element.Get ("elementId");
        if (elementId == nullptr) {
            contentBoxes (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
            continue;
        }

        API_Elem_Head elemHead = {};
        elemHead.guid = GetGuidFromObjectState (*elementId);
        GSErrCode err = ACAPI_Element_GetHeader (&elemHead);
        if (err != NoError) {
            contentBoxes (CreateErrorResponse (err, "Failed to find element in Archicad"));
            continue;
        }
        if (GetElemTypeId (elemHead) != API_DrawingID) {
            contentBoxes (CreateErrorResponse (APIERR_BADID, "The given element is not a Drawing."));
            continue;
        }

        API_Box contentBox = {};
        err = ACAPI_Drawing_GetFullDrawingContentBox (&contentBox, &elemHead.guid);
        if (err != NoError) {
            contentBoxes (CreateErrorResponse (err, "Failed to get the content box of the Drawing."));
            continue;
        }

        contentBoxes (GS::ObjectState ("contentBox", GS::ObjectState (
            "xMin", contentBox.xMin,
            "yMin", contentBox.yMin,
            "xMax", contentBox.xMax,
            "yMax", contentBox.yMax)));
    }

    return response;
#else
    (void) parameters;
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "GetDrawingContentBoxes is not supported in Archicad versions earlier than 27.");
#endif
}

GetDatabaseIdFromNavigatorItemIdCommand::GetDatabaseIdFromNavigatorItemIdCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetDatabaseIdFromNavigatorItemIdCommand::GetName () const
{
    return "GetDatabaseIdFromNavigatorItemId";
}

GS::Optional<GS::UniString> GetDatabaseIdFromNavigatorItemIdCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "navigatorItemIds": {
            "$ref": "#/NavigatorItemIds"
        }
    },
    "additionalProperties": false,
    "required": [
        "navigatorItemIds"
    ]
})";
}

GS::Optional<GS::UniString> GetDatabaseIdFromNavigatorItemIdCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "databases": {
            "$ref": "#/DatabaseIdsOrErrors",
            "description": "The database of each navigator item of the input, in the same order; an error for an item that is not found or has no database."
        }
    },
    "additionalProperties": false,
    "required": [
        "databases"
    ]
})";
}

GS::ObjectState GetDatabaseIdFromNavigatorItemIdCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> navigatorItemIds;
    parameters.Get ("navigatorItemIds", navigatorItemIds);

    GS::ObjectState response;
    const auto& databases = response.AddList<GS::ObjectState> ("databases");

    for (const GS::ObjectState& navigatorItemIdArrayItem : navigatorItemIds) {
        API_Guid navGuid = GetGuidFromNavigatorItemIdArrayItem (navigatorItemIdArrayItem);
        if (navGuid == APINULLGuid) {
            databases (CreateErrorResponse (APIERR_BADPARS, "navigatorItemId is corrupt or missing"));
            continue;
        }

        API_NavigatorItem navigatorItem = {};
        GSErrCode err = GetNavigatorItemOfGuid (navGuid, navigatorItem);

        if (err != NoError) {
            databases (CreateErrorResponse (err, "Failed to get navigator item from guid"));
            continue;
        }

        const API_Guid databaseGuid = DatabaseIdResolver::Instance ().GetIdOfDatabase (navigatorItem.db);

        if (databaseGuid == APINULLGuid) {
            databases (CreateErrorResponse (APIERR_BADPARS, "Navigator item {navigatorItem.itemType} has no associated database"));
            continue;
        }

        databases (CreateDatabaseIdObjectState (databaseGuid));
    }
    return response;
}

struct DatabaseTypeData {
    const char*      name;
    API_WindowTypeID typeID;
};

static const DatabaseTypeData databaseTypes[] = {
    { "Section",           APIWind_SectionID },
    { "Elevation",         APIWind_ElevationID },
    { "InteriorElevation", APIWind_InteriorElevationID },
    { "Detail",            APIWind_DetailID },
    { "Worksheet",         APIWind_WorksheetID },
    { "DocumentFrom3D",    APIWind_DocumentFrom3DID },
    { "Layout",            APIWind_LayoutID },
    { "MasterLayout",      APIWind_MasterLayoutID }
};

static GSErrCode GetDatabaseUnIdsOfType (API_WindowTypeID typeID, GS::Array<API_DatabaseUnId>& databaseUnIds)
{
    switch (typeID) {
        case APIWind_SectionID:           return ACAPI_Database_GetSectionDatabases (nullptr, &databaseUnIds);
        case APIWind_ElevationID:         return ACAPI_Database_GetElevationDatabases (nullptr, &databaseUnIds);
        case APIWind_InteriorElevationID: return ACAPI_Database_GetInteriorElevationDatabases (nullptr, &databaseUnIds);
        case APIWind_DetailID:            return ACAPI_Database_GetDetailDatabases (nullptr, &databaseUnIds);
        case APIWind_WorksheetID:         return ACAPI_Database_GetWorksheetDatabases (nullptr, &databaseUnIds);
        case APIWind_DocumentFrom3DID:    return ACAPI_Database_GetDocumentFrom3DDatabases (nullptr, &databaseUnIds);
        case APIWind_LayoutID:            return ACAPI_Database_GetLayoutDatabases (nullptr, &databaseUnIds);
        case APIWind_MasterLayoutID:      return ACAPI_Database_GetMasterLayoutDatabases (nullptr, &databaseUnIds);
        default:                          return APIERR_BADPARS;
    }
}

GetDatabasesCommand::GetDatabasesCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetDatabasesCommand::GetName () const
{
    return "GetDatabases";
}

GS::Optional<GS::UniString> GetDatabasesCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "types": {
            "type": "array",
            "description": "The types of the databases to list. Optional, by default the databases of every type are listed.",
            "items": {
                "$ref": "#/DatabaseType"
            }
        }
    },
    "additionalProperties": false,
    "required": []
})";
}

GS::Optional<GS::UniString> GetDatabasesCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "databases": {
            "type": "array",
            "items": {
                "$ref": "#/DatabaseDetails"
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "databases"
    ]
})";
}

GS::ObjectState GetDatabasesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<const DatabaseTypeData*> requestedTypes;
    GS::Array<GS::UniString> typeNames;
    if (parameters.Get ("types", typeNames)) {
        for (const GS::UniString& typeName : typeNames) {
            const DatabaseTypeData* found = nullptr;
            for (const DatabaseTypeData& databaseType : databaseTypes) {
                if (typeName == databaseType.name) {
                    found = &databaseType;
                    break;
                }
            }
            if (found == nullptr) {
                return CreateErrorResponse (APIERR_BADPARS, "Unknown database type: " + typeName);
            }
            if (!requestedTypes.Contains (found)) {
                requestedTypes.Push (found);
            }
        }
    } else {
        for (const DatabaseTypeData& databaseType : databaseTypes) {
            requestedTypes.Push (&databaseType);
        }
    }

    GS::ObjectState response;
    const auto& databases = response.AddList<GS::ObjectState> ("databases");

    for (const DatabaseTypeData* databaseType : requestedTypes) {
        GS::Array<API_DatabaseUnId> databaseUnIds;
        // As with the layout lookups in DocumentCreationCommands, a type whose list
        // cannot be read is treated as having no databases, so one failing type does
        // not hide the others.
        if (GetDatabaseUnIdsOfType (databaseType->typeID, databaseUnIds) != NoError) {
            continue;
        }

        for (const API_DatabaseUnId& databaseUnId : databaseUnIds) {
            API_DatabaseInfo databaseInfo = {};
            databaseInfo.typeID = databaseType->typeID;
            databaseInfo.databaseUnId = databaseUnId;

            GS::ObjectState database (
                "type", GS::UniString (databaseType->name),
                "databaseId", CreateGuidObjectState (DatabaseIdResolver::Instance ().GetIdOfDatabase (databaseInfo)));

            if (ACAPI_Window_GetDatabaseInfo (&databaseInfo) == NoError) {
                database.Add ("name", GS::UniString (databaseInfo.name));
                database.Add ("referenceId", GS::UniString (databaseInfo.ref));
            }

            databases (database);
        }
    }

    return response;
}

GetModelViewOptionsCommand::GetModelViewOptionsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetModelViewOptionsCommand::GetName () const
{
    return "GetModelViewOptions";
}

GS::Optional<GS::UniString> GetModelViewOptionsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "modelViewOptions": {
            "type": "array",
            "items": {
                "type": "object",
                "description": "Represents the model view options.",
                "properties": {
                    "name": {
                        "type": "string"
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
        "modelViewOptions"
    ]
})";
}

GS::ObjectState GetModelViewOptionsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    const auto& modelViewOptions = response.AddList<GS::ObjectState> ("modelViewOptions");

#ifdef ServerMainVers_2700
    UInt32 count = 0;
    ACAPI_Navigator_ModelViewOptions_GetNum (count);

    for (UInt32 i = 1; i <= count; ++i) {
        GS::UniString name;
        API_ModelViewOptionsType modelViewOption = {};
        modelViewOption.head.index = i;
        modelViewOption.head.uniStringNamePtr = &name;

        if (ACAPI_Navigator_ModelViewOptions_Get (&modelViewOption) == NoError) {
            modelViewOptions (GS::ObjectState ("name", name));
            // The Get allocates the GDL options (as the DevKit's Environment_Control example frees them).
            ACAPI_FreeGDLModelViewOptionsPtr (&modelViewOption.modelViewOpt.gdlOptions);
        }
    }
#else
    API_AttributeIndex count = 0;
    ACAPI_Attribute_GetNum (API_ModelViewOptionsID, &count);

    for (API_AttributeIndex i = 1; i <= count; ++i) {
        GS::UniString name;
        API_Attribute attr = {};
        attr.header.typeID = API_ModelViewOptionsID;
        attr.header.index = i;
        attr.header.uniStringNamePtr = &name;

        if (ACAPI_Attribute_Get (&attr) == NoError) {
            modelViewOptions (GS::ObjectState ("name", name));
            ACAPI_FreeGDLModelViewOptionsPtr (&attr.modelViewOpt.modelViewOpt.gdlOptions);
        }
    }
#endif

    return response;
}

FindModelViewOptionCommand::FindModelViewOptionCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String FindModelViewOptionCommand::GetName () const
{
    return "FindModelViewOption";
}

GS::Optional<GS::UniString> FindModelViewOptionCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "description": "The model view option combination to find, given by id or by name.",
        "properties": {
            "modelViewOptionId": {
                "$ref": "#/ModelViewOptionId",
                "description": "The id an earlier answer gave, when Archicad gives the combination one; give the name otherwise."
            },
            "name": {
                "type": "string",
                "description": "The name of the model view option combination, as shown in Document > Model View > Model View Options."
            }
        },
        "additionalProperties": false,
        "oneOf": [
            {
                "required": [
                    "modelViewOptionId"
                ]
            },
            {
                "required": [
                    "name"
                ]
            }
        ]
    })";
}

GS::Optional<GS::UniString> FindModelViewOptionCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "description": "The model view option combination found.",
        "properties": {
            "index": {
                "type": "integer",
                "description": "The index of the model view option combination."
            },
            "modelViewOptionId": {
                "$ref": "#/ModelViewOptionId",
                "description": "The identifier of the model view option combination. Missing when Archicad gives the combination no guid; find it by name or index then."
            },
            "name": {
                "type": "string",
                "description": "The name of the model view option combination."
            },
            "flags": {
                "type": "integer",
                "description": "The flags of the model view option combination, as Archicad returns them."
            }
        },
        "additionalProperties": false,
        "required": [
            "index",
            "name",
            "flags"
        ]
    })";
}

GS::ObjectState FindModelViewOptionCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    API_ModelViewOptions_Head searchHead = {};
    API_Guid guidToSearch = APINULLGuid;
    GS::UniString nameToSearch;

    const GS::ObjectState* modelViewOptionIdOS = parameters.Get ("modelViewOptionId");
    if (modelViewOptionIdOS != nullptr) {
        guidToSearch = GetGuidFromObjectState (*modelViewOptionIdOS);
        if (guidToSearch == APINULLGuid) {
            return CreateErrorResponse (APIERR_BADPARS, "modelViewOptionId is corrupt or missing.");
        }
        searchHead.guid = guidToSearch;
    } else if (!parameters.Get ("name", nameToSearch)) {
        return CreateErrorResponse (APIERR_BADPARS, "Either modelViewOptionId or name is required.");
    }

    // A name is looked up by walking the combinations the way GetModelViewOptions reads them.
    // ACAPI_Navigator_ModelViewOptions_Search does not compare the name given in
    // uniStringNamePtr: on Archicad 29 it fails for every name, or, once the project has a
    // combination with an empty name, returns that one for any name. The guid search is not
    // documented, so a guid it does not find is looked up by walking as well.
    GSErrCode err = APIERR_BADNAME;
    if (guidToSearch != APINULLGuid) {
        err = ACAPI_Navigator_ModelViewOptions_Search (&searchHead);
    }

    if (guidToSearch == APINULLGuid || err != NoError || searchHead.guid != guidToSearch) {
        err = (guidToSearch != APINULLGuid) ? APIERR_BADID : APIERR_BADNAME;

        UInt32 count = 0;
        ACAPI_Navigator_ModelViewOptions_GetNum (count);

        for (UInt32 i = 1; i <= count; ++i) {
            GS::UniString name;
            API_ModelViewOptionsType modelViewOption = {};
            modelViewOption.head.index = i;
            modelViewOption.head.uniStringNamePtr = &name;

            if (ACAPI_Navigator_ModelViewOptions_Get (&modelViewOption) != NoError) {
                continue;
            }
            ACAPI_FreeGDLModelViewOptionsPtr (&modelViewOption.modelViewOpt.gdlOptions);
            const bool matches = (guidToSearch != APINULLGuid)
                ? GetModelViewOptionGuid (modelViewOption.head, name) == guidToSearch
                : name.Compare (nameToSearch, CaseInsensitive) == GS::UniString::Equal;
            if (matches) {
                searchHead.index = modelViewOption.head.index;
                err = NoError;
                break;
            }
        }
    }

    if (err != NoError) {
        if (modelViewOptionIdOS != nullptr) {
            return CreateErrorResponse (err, "No model view option combination has the given modelViewOptionId. Archicad gives a combination no id of its own: give its name instead.");
        }
        return CreateErrorResponse (err, "No model view option combination is named '" + nameToSearch + "'.");
    }

    // The combination is read back by its index, so the name is returned as Archicad carries it.
    GS::UniString name;
    API_ModelViewOptionsType modelViewOption = {};
    modelViewOption.head.index = searchHead.index;
    modelViewOption.head.uniStringNamePtr = &name;

    err = ACAPI_Navigator_ModelViewOptions_Get (&modelViewOption);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to read the model view option combination found.");
    }
    ACAPI_FreeGDLModelViewOptionsPtr (&modelViewOption.modelViewOpt.gdlOptions);
    const API_Guid foundGuid = GetModelViewOptionGuid (modelViewOption.head, name);
    if (guidToSearch != APINULLGuid && foundGuid != guidToSearch) {
        return CreateErrorResponse (APIERR_BADID, "No model view option combination has the given modelViewOptionId. Archicad gives a combination no id of its own: give its name instead.");
    }

    GS::ObjectState response;
    response.Add ("index", static_cast<Int32> (modelViewOption.head.index));
    AddModelViewOptionId (response, foundGuid);
    response.Add ("name", name);
    response.Add ("flags", static_cast<Int32> (modelViewOption.head.flags));
    return response;
#else
    (void) parameters;
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "Available from Archicad 27.");
#endif
}

namespace {

// Writes every field of an API_ViewOptions into a JSON object.
struct ViewOptionsWriter {
    GS::ObjectState* current;

    template<class F>
    void Group (const char* name, F fill)
    {
        GS::ObjectState child;
        GS::ObjectState* parent = current;
        current = &child;
        fill ();
        current = parent;
        current->Add (name, child);
    }
    void Number (const char* name, char& value) { current->Add (name, (Int32) value); }
    void Number (const char* name, short& value) { current->Add (name, (Int32) value); }
    void Flag (const char* name, bool& value) { current->Add (name, value); }
    void Attribute (const char* name, API_AttributeIndex& value) { current->Add (name, (Int32) GetAttributeIndex (value)); }
};

// Reads the given fields of a JSON object into an API_ViewOptions, leaving the others as they are.
struct ViewOptionsReader {
    const GS::ObjectState* current;

    template<class F>
    void Group (const char* name, F apply)
    {
        const GS::ObjectState* child = current->Get (name);
        if (child == nullptr) {
            return;
        }
        const GS::ObjectState* parent = current;
        current = child;
        apply ();
        current = parent;
    }
    void Number (const char* name, char& value)
    {
        Int32 number = 0;
        if (current->Get (name, number)) {
            value = (char) number;
        }
    }
    void Number (const char* name, short& value)
    {
        Int32 number = 0;
        if (current->Get (name, number)) {
            value = (short) number;
        }
    }
    void Flag (const char* name, bool& value)
    {
        bool flag = false;
        if (current->Get (name, flag)) {
            value = flag;
        }
    }
    void Attribute (const char* name, API_AttributeIndex& value)
    {
        Int32 number = 0;
        if (current->Get (name, number)) {
            value = ACAPI_CreateAttributeIndex (number);
        }
    }
};

// Compares the given fields of a JSON object with an API_ViewOptions read back after the change, and
// names each one that differs ("modelViewOptions.railing.railing2DDisplayCompPosts is true.").
struct ViewOptionsChecker {
    const GS::ObjectState* current;
    GS::UniString path;
    GS::UniString notKept;

    template<class F>
    void Group (const char* name, F check)
    {
        const GS::ObjectState* child = current->Get (name);
        if (child == nullptr) {
            return;
        }
        const GS::ObjectState* parent = current;
        const GS::UniString parentPath = path;
        current = child;
        path = parentPath + name + ".";
        check ();
        current = parent;
        path = parentPath;
    }
    void Number (const char* name, char& value) { CompareNumber (name, (Int32) value); }
    void Number (const char* name, short& value) { CompareNumber (name, (Int32) value); }
    void Flag (const char* name, bool& value)
    {
        bool wanted = false;
        if (current->Get (name, wanted) && wanted != value) {
            notKept += " " + path + name + (value ? " is true." : " is false.");
        }
    }
    void Attribute (const char* name, API_AttributeIndex& value) { CompareNumber (name, (Int32) GetAttributeIndex (value)); }
    void CompareNumber (const char* name, Int32 value)
    {
        Int32 wanted = 0;
        if (current->Get (name, wanted) && wanted != value) {
            notKept += " " + path + name + GS::UniString::Printf (" is %d.", (int) value);
        }
    }
};

// The one list of the model view option fields shared by reading and writing, used for the current
// window (VisitViewOptions) and for the stored combinations (GetModelViewOptionDetails). The
// gdlOptions pointer and the fillers are left out.
template<class Visitor>
void VisitModelViewOptions (Visitor& v, API_ModelViewOptions& model)
{
    v.Number ("doorMode", model.doorMode);
    v.Number ("windowMode", model.windowMode);
    v.Number ("skylightMode", model.skylightMode);
    v.Number ("sectionMarker", model.sectionMarker);
    v.Number ("beamMethod", model.beamMethod);
    v.Number ("roofShellMode", model.roofShellMode);
    v.Number ("showColumnSymbol", model.showColumnSymbol);
    v.Number ("slabMethod", model.slabMethod);
    v.Flag ("coluHiddenlineUnderSlabs", model.coluHiddenlineUnderSlabs);
    v.Flag ("beamHiddenlineUnderSlabs", model.beamHiddenlineUnderSlabs);
    v.Flag ("zoneHideZoneStamp", model.zoneHideZoneStamp);
    v.Group ("curtainWall", [&] () {
        API_CurtainWallModelViewOptions& cw = model.curtainWallModelViewOptions;
        v.Number ("cwFrameDetailLevel", cw.cwFrameDetailLevel);
        v.Number ("cwPanelDetailLevel", cw.cwPanelDetailLevel);
        v.Number ("cwJunctionDetailLevel", cw.cwJunctionDetailLevel);
        v.Number ("cwAccessoryDetailLevel", cw.cwAccessoryDetailLevel);
    });
    v.Group ("stair", [&] () {
        API_StairModelViewOptions& stair = model.stairModelViewOptions;
        v.Number ("stair3DDetailLevel", stair.stair3DDetailLevel);
        v.Number ("stairFloorPlanVisualization", stair.stairFloorPlanVisualization);
        v.Flag ("showStairHeadroom", stair.showStairHeadroom);
        v.Flag ("stairFloorPlanCompWalkingLine", stair.stairFloorPlanCompWalkingLine);
        v.Flag ("stairFloorPlanCompNumbering", stair.stairFloorPlanCompNumbering);
        v.Flag ("stairFloorPlanCompUPDOWNText", stair.stairFloorPlanCompUPDOWNText);
        v.Flag ("stairFloorPlanCompDescription", stair.stairFloorPlanCompDescription);
        v.Flag ("stairFloorPlanCompTreadAccessories", stair.stairFloorPlanCompTreadAccessories);
        v.Flag ("stairFloorPlanCompStructureBeamSupport", stair.stairFloorPlanCompStructureBeamSupport);
        v.Flag ("stairFloorPlanCompStructureStringers", stair.stairFloorPlanCompStructureStringers);
        v.Flag ("stairFloorPlanCompStructureCantilevered", stair.stairFloorPlanCompStructureCantilevered);
        v.Flag ("stairReflectedCompWalkingLine", stair.stairReflectedCompWalkingLine);
        v.Flag ("stairReflectedCompDescription", stair.stairReflectedCompDescription);
        v.Flag ("stairReflectedCompStructureBeamSupport", stair.stairReflectedCompStructureBeamSupport);
        v.Flag ("stairReflectedCompStructureStringers", stair.stairReflectedCompStructureStringers);
        v.Flag ("stairReflectedCompStructureCantilevered", stair.stairReflectedCompStructureCantilevered);
        v.Attribute ("stairSchemeSurfaceIndex", stair.stairSchemeSurfaceIndex);
        v.Attribute ("stairSchemeCutLineIndex", stair.stairSchemeCutLineIndex);
        v.Number ("stairSchemeCutLinePenIndex", stair.stairSchemeCutLinePenIndex);
        v.Attribute ("stairSchemeUncutLineIndex", stair.stairSchemeUncutLineIndex);
        v.Number ("stairSchemeUncutLinePenIndex", stair.stairSchemeUncutLinePenIndex);
    });
    v.Group ("railing", [&] () {
        API_RailingModelViewOptions& railing = model.railingModelViewOptions;
        v.Number ("railing3DDetailLevel", railing.railing3DDetailLevel);
        v.Flag ("railing2DDisplayCompPosts", railing.railing2DDisplayCompPosts);
        v.Flag ("railing2DDisplayCompTopRail", railing.railing2DDisplayCompTopRail);
        v.Flag ("railing2DDisplayCompHandrails", railing.railing2DDisplayCompHandrails);
        v.Flag ("railing2DDisplayCompRails", railing.railing2DDisplayCompRails);
        v.Flag ("railing2DDisplayCompInnerPosts", railing.railing2DDisplayCompInnerPosts);
        v.Flag ("railing2DDisplayCompBalusters", railing.railing2DDisplayCompBalusters);
        v.Flag ("railing2DDisplayCompPanels", railing.railing2DDisplayCompPanels);
        v.Attribute ("railingSchemeSurfaceIndex", railing.railingSchemeSurfaceIndex);
        v.Attribute ("railingSchemeCutLineIndex", railing.railingSchemeCutLineIndex);
        v.Number ("railingSchemeCutLinePenIndex", railing.railingSchemeCutLinePenIndex);
        v.Attribute ("railingSchemeUncutLineIndex", railing.railingSchemeUncutLineIndex);
        v.Number ("railingSchemeUncutLinePenIndex", railing.railingSchemeUncutLinePenIndex);
    });
}

// The one list of fields shared by reading and writing. The gdlOptions pointer and the fillers are left out.
template<class Visitor>
void VisitViewOptions (Visitor& v, API_ViewOptions& viewOptions)
{
    v.Group ("modelViewOptions", [&] () {
        VisitModelViewOptions (v, viewOptions.modelViewOpt);
    });

    API_OnScreenViewOptions& screen = viewOptions.onScreenViewOpt;
    v.Group ("onScreenViewOptions", [&] () {
        v.Number ("wallMode", screen.wallMode);
        v.Flag ("showRoofPivLine", screen.showRoofPivLine);
        v.Flag ("showFillHandles", screen.showFillHandles);
        v.Number ("lineWeight", screen.lineWeight);
        v.Number ("textMode", screen.textMode);
        v.Number ("figureMode", screen.figureMode);
        v.Flag ("showExtrudedBodies", screen.showExtrudedBodies);
        v.Number ("camPathViewMode", screen.camPathViewMode);
        v.Number ("wallMethod", screen.wallMethod);
        v.Flag ("showMarkerRange", screen.showMarkerRange);
        v.Number ("filldrawingMode", screen.filldrawingMode);
        v.Flag ("splineMode", screen.splineMode);
        v.Flag ("showDrawingFrames", screen.showDrawingFrames);
        v.Flag ("showMasterItems", screen.showMasterItems);
        v.Flag ("boldCutLines", screen.boldCutLines);
        v.Flag ("showSourceMarkerBound", screen.showSourceMarkerBound);
        v.Flag ("showDimensionAllLines", screen.showDimensionAllLines);
        v.Flag ("showOpeningCuttingBodies", screen.showOpeningCuttingBodies);
        v.Flag ("showOpeningReferences", screen.showOpeningReferences);
    });
}

// The GDL model view options pointer filled by ACAPI_Navigator_GetViewOptions belongs to the caller.
void DisposeViewOptions (API_ViewOptions& viewOptions)
{
    if (viewOptions.modelViewOpt.gdlOptions != nullptr) {
        ACAPI_FreeGDLModelViewOptionsPtr (&viewOptions.modelViewOpt.gdlOptions);
        viewOptions.modelViewOpt.gdlOptions = nullptr;
    }
}

// The number of GDL option sets: gdlOptions is a GSPtr, sized as the DevKit's Environment_Control example sizes it.
GSSize GetGDLOptionCount (const API_ModelViewOptions& model)
{
    return model.gdlOptions != nullptr ? BMGetPtrSize (reinterpret_cast<GSConstPtr> (model.gdlOptions)) / sizeof (API_GDLModelViewOptions) : 0;
}

// Adds "gdlOptions", the library part settings of the model view options, with their parameter values.
void AddGDLOptions (GS::ObjectState& os, const API_ModelViewOptions& model)
{
    const auto& gdlOptionsAdder = os.AddList<GS::ObjectState> ("gdlOptions");
    const GSSize nGdlOptions = GetGDLOptionCount (model);
    for (GSSize i = 0; i < nGdlOptions; ++i) {
        const API_GDLModelViewOptions& gdlOption = model.gdlOptions[i];
        GS::ObjectState gdlOptionOS;
        gdlOptionOS.Add ("name", GS::UniString (gdlOption.name));
        gdlOptionOS.Add ("guid", CreateGuidObjectState (gdlOption.guid));
        if (gdlOption.supersetGuid != APINULLGuid) {
            gdlOptionOS.Add ("supersetGuid", CreateGuidObjectState (gdlOption.supersetGuid));
        }
        // Without a library part index only "parameters" is added, as for the parameters of a Favorite.
        AddLibPartAndGDLParameters (gdlOptionOS, 0, gdlOption.params);
        gdlOptionsAdder (gdlOptionOS);
    }
}

// Writes the given GDL option sets into model view options in place, and compares them with the options
// read back after the change. Sets are found by guid, else by name, and parameters by name, never by
// position, as both differ between library versions. What can't be written (a set or a parameter the
// project does not have, a value that does not fit) is collected in `problems`; the rest is written.
class GDLOptionsUpdate {
public:
    GS::Array<GS::UniString> problems;

    void Apply (const GS::Array<GS::ObjectState>& givenSets, API_ModelViewOptions& model)
    {
        for (const GS::ObjectState& givenSet : givenSets) {
            GS::UniString name;
            givenSet.Get ("name", name);
            API_Guid guid = APINULLGuid;
            const GS::ObjectState* guidOS = givenSet.Get ("guid");
            if (guidOS != nullptr) {
                guid = GetGuidFromObjectState (*guidOS);
            }

            bool ambiguous = false;
            const API_GDLModelViewOptions* optionSet = FindSet (model, guid, name, ambiguous);
            if (optionSet == nullptr) {
                const GS::UniString label = name.IsEmpty () ? APIGuidToString (guid) : name;
                problems.Push (ambiguous
                    ? "the project has more than one option set \"" + label + "\", give its guid"
                    : "the project has no option set \"" + label + "\"");
                continue;
            }

            GS::Array<GS::ObjectState> givenParameters;
            givenSet.Get ("parameters", givenParameters);
            for (const GS::ObjectState& givenParameter : givenParameters) {
                ApplyParameter (givenParameter, *optionSet);
            }
        }
    }

    // `written` are the options Apply changed, `kept` the ones read back.
    void CheckKept (const API_ModelViewOptions& written, const API_ModelViewOptions& kept)
    {
        for (const WrittenParameter& item : writtenParameters) {
            const GS::UniString label = GS::UniString (item.name.ToCStr ()) + " of \"" + item.setName + "\"";
            bool ambiguous = false;
            const API_GDLModelViewOptions* writtenSet = FindSet (written, item.setGuid, item.setName, ambiguous);
            const API_GDLModelViewOptions* keptSet = FindSet (kept, item.setGuid, item.setName, ambiguous);
            const API_AddParType* writtenParameter = writtenSet != nullptr ? FindParameter (*writtenSet, item.name) : nullptr;
            const API_AddParType* keptParameter = keptSet != nullptr ? FindParameter (*keptSet, item.name) : nullptr;
            if (writtenParameter == nullptr || keptParameter == nullptr) {
                problems.Push (label + " could not be read back");
            } else if (!IsSameParameterValue (*writtenParameter, *keptParameter)) {
                problems.Push (label + " was not kept by Archicad");
            }
        }
    }

private:
    struct WrittenParameter {
        API_Guid setGuid;
        GS::UniString setName;
        GS::String name;
    };
    GS::Array<WrittenParameter> writtenParameters;

    static const API_GDLModelViewOptions* FindSet (const API_ModelViewOptions& model, const API_Guid& guid, const GS::UniString& name, bool& ambiguous)
    {
        const GSSize count = GetGDLOptionCount (model);
        if (guid != APINULLGuid) {
            for (GSSize i = 0; i < count; ++i) {
                if (model.gdlOptions[i].guid == guid) {
                    return &model.gdlOptions[i];
                }
            }
        }
        if (name.IsEmpty ()) {
            return nullptr;
        }
        // Two library versions loaded together give sets of the same name: the one the Model View
        // Options dialog shows is the one that no other set supersedes.
        const API_GDLModelViewOptions* shown = nullptr;
        const API_GDLModelViewOptions* superseded = nullptr;
        UInt32 nShown = 0;
        UInt32 nSuperseded = 0;
        for (GSSize i = 0; i < count; ++i) {
            const API_GDLModelViewOptions& candidate = model.gdlOptions[i];
            if (GS::UniString (candidate.name) != name) {
                continue;
            }
            if (candidate.supersetGuid == APINULLGuid) {
                shown = &candidate;
                ++nShown;
            } else {
                superseded = &candidate;
                ++nSuperseded;
            }
        }
        ambiguous = nShown > 1 || (nShown == 0 && nSuperseded > 1);
        if (ambiguous) {
            return nullptr;
        }
        return shown != nullptr ? shown : superseded;
    }

    static API_AddParType* FindParameter (const API_GDLModelViewOptions& optionSet, const GS::String& name)
    {
        const GSSize count = optionSet.params != nullptr ? BMGetHandleSize ((GSHandle) optionSet.params) / sizeof (API_AddParType) : 0;
        for (GSSize i = 0; i < count; ++i) {
            API_AddParType& param = (*optionSet.params)[i];
            // GDL parameter names are matched without case, as GDL does.
            if (param.typeID != APIParT_Separator && CHEqualCStringsInsensitive (param.name, name.ToCStr ())) {
                return &param;
            }
        }
        return nullptr;
    }

    void ApplyParameter (const GS::ObjectState& given, const API_GDLModelViewOptions& optionSet)
    {
        GS::String name;
        GS::UniString givenType;
        given.Get ("name", name);
        given.Get ("type", givenType);
        // Titles and dictionaries hold no setting; they come along when a whole set is given back.
        if (givenType == "Title" || givenType == "Dictionary") {
            return;
        }

        const GS::UniString setName (optionSet.name);
        const GS::UniString label = GS::UniString (name.ToCStr ()) + " of \"" + setName + "\"";
        API_AddParType* param = FindParameter (optionSet, name);
        if (param == nullptr) {
            problems.Push ("the project has no parameter " + label);
            return;
        }
        const GS::UniString type = GetParameterTypeName (*param);
        if (!givenType.IsEmpty () && givenType != type) {
            problems.Push (label + " is of type " + type + " in the project, not " + givenType);
            return;
        }
        GS::UniString problem;
        if (!SetStoredParameterValue (*param, given, problem)) {
            problems.Push (label + " was not written: " + problem);
            return;
        }
        writtenParameters.Push ({ optionSet.guid, setName, name });
    }
};

// " gdlOptions: <problem>; <problem>." or nothing.
GS::UniString JoinGDLOptionProblems (const GS::Array<GS::UniString>& problems)
{
    GS::UniString joined;
    for (const GS::UniString& problem : problems) {
        joined += (joined.IsEmpty () ? " gdlOptions: " : "; ") + problem;
    }
    return joined.IsEmpty () ? joined : joined + ".";
}

}

GetModelViewOptionDetailsCommand::GetModelViewOptionDetailsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetModelViewOptionDetailsCommand::GetName () const
{
    return "GetModelViewOptionDetails";
}

GS::Optional<GS::UniString> GetModelViewOptionDetailsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "modelViewOptions": {
            "type": "array",
            "description": "The model view option combinations to read, each given by id or by name. When omitted, every combination of the project is returned.",
            "items": {
                "type": "object",
                "properties": {
                    "modelViewOptionId": {
                        "$ref": "#/ModelViewOptionId",
                        "description": "The identifier of the model view option combination (see FindModelViewOption), when Archicad gives it one; give the name otherwise."
                    },
                    "name": {
                        "type": "string",
                        "description": "The name of the model view option combination, as shown in Document > Model View > Model View Options."
                    }
                },
                "additionalProperties": false,
                "oneOf": [
                    {
                        "required": [
                            "modelViewOptionId"
                        ]
                    },
                    {
                        "required": [
                            "name"
                        ]
                    }
                ]
            }
        }
    },
    "additionalProperties": false
})";
}

GS::Optional<GS::UniString> GetModelViewOptionDetailsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "modelViewOptionDetails": {
            "type": "array",
            "description": "The settings of each model view option combination, in the order of the input, or in the order of the project when no input is given.",
            "items": {
                "oneOf": [
                    {
                        "$ref": "#/ModelViewOptionDetails"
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
        "modelViewOptionDetails"
    ]
})";
}

#ifdef ServerMainVers_2700

namespace {

struct StoredModelViewOption {
    API_Guid        guid = APINULLGuid;
    GS::UniString   name;
    GS::ObjectState details;
};

// Serializes a combination read with ACAPI_Navigator_ModelViewOptions_Get. The gdlOptions array
// and the parameter handles in it stay owned by the caller, who frees them with ACAPI_FreeGDLModelViewOptionsPtr.
GS::ObjectState CreateModelViewOptionDetails (API_ModelViewOptionsType& modelViewOption, const GS::UniString& name, const API_Guid& guid)
{
    GS::ObjectState details;
    details.Add ("index", static_cast<Int32> (modelViewOption.head.index));
    AddModelViewOptionId (details, guid);
    details.Add ("name", name);

    GS::ObjectState modelViewOptionsOS;
    ViewOptionsWriter writer { &modelViewOptionsOS };
    VisitModelViewOptions (writer, modelViewOption.modelViewOpt);
    details.Add ("modelViewOptions", modelViewOptionsOS);

    AddGDLOptions (details, modelViewOption.modelViewOpt);
    return details;
}

}

#endif

GS::ObjectState GetModelViewOptionDetailsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    // Every combination is read once by its index, the way GetModelViewOptions reads them.
    GS::Array<StoredModelViewOption> storedOptions;
    UInt32 count = 0;
    ACAPI_Navigator_ModelViewOptions_GetNum (count);
    for (UInt32 i = 1; i <= count; ++i) {
        GS::UniString name;
        API_ModelViewOptionsType modelViewOption = {};
        modelViewOption.head.index = i;
        modelViewOption.head.uniStringNamePtr = &name;

        if (ACAPI_Navigator_ModelViewOptions_Get (&modelViewOption) != NoError) {
            continue;
        }
        StoredModelViewOption storedOption;
        storedOption.guid = GetModelViewOptionGuid (modelViewOption.head, name);
        storedOption.name = name;
        storedOption.details = CreateModelViewOptionDetails (modelViewOption, name, storedOption.guid);
        ACAPI_FreeGDLModelViewOptionsPtr (&modelViewOption.modelViewOpt.gdlOptions);
        storedOptions.Push (storedOption);
    }

    GS::ObjectState response;
    const auto& detailsAdder = response.AddList<GS::ObjectState> ("modelViewOptionDetails");

    GS::Array<GS::ObjectState> requested;
    if (!parameters.Get ("modelViewOptions", requested)) {
        for (const StoredModelViewOption& storedOption : storedOptions) {
            detailsAdder (storedOption.details);
        }
        return response;
    }

    for (const GS::ObjectState& item : requested) {
        API_Guid guidToFind = APINULLGuid;
        GS::UniString nameToFind;
        const GS::ObjectState* modelViewOptionIdOS = item.Get ("modelViewOptionId");
        if (modelViewOptionIdOS != nullptr) {
            guidToFind = GetGuidFromObjectState (*modelViewOptionIdOS);
            if (guidToFind == APINULLGuid) {
                detailsAdder (CreateErrorResponse (APIERR_BADPARS, "modelViewOptionId is corrupt or missing."));
                continue;
            }
        } else if (!item.Get ("name", nameToFind)) {
            detailsAdder (CreateErrorResponse (APIERR_BADPARS, "Either modelViewOptionId or name is required."));
            continue;
        }

        const StoredModelViewOption* found = nullptr;
        for (const StoredModelViewOption& storedOption : storedOptions) {
            const bool matches = (guidToFind != APINULLGuid)
                ? storedOption.guid == guidToFind
                : storedOption.name.Compare (nameToFind, CaseInsensitive) == GS::UniString::Equal;
            if (matches) {
                found = &storedOption;
                break;
            }
        }

        if (found == nullptr) {
            if (guidToFind != APINULLGuid) {
                detailsAdder (CreateErrorResponse (APIERR_BADID, "No model view option combination has the given modelViewOptionId. Archicad gives a combination no id of its own: give its name instead."));
            } else {
                detailsAdder (CreateErrorResponse (APIERR_BADNAME, "No model view option combination is named '" + nameToFind + "'."));
            }
            continue;
        }
        detailsAdder (found->details);
    }

    return response;
#else
    (void) parameters;
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "Available from Archicad 27.");
#endif
}

struct RenovationFilter {
    API_Guid      guid;
    GS::UniString name;
};

// Every renovation filter of the project with its name. A filter whose name cannot be
// read is still listed, with an empty name, so its guid stays usable.
static GSErrCode GetRenovationFilters (GS::Array<RenovationFilter>& renovationFilters)
{
    GS::Array<API_Guid> renovationFilterGuids;
    GSErrCode err = ACAPI_Renovation_GetRenovationFilters (&renovationFilterGuids);
    if (err != NoError) {
        return err;
    }

    for (const API_Guid& guid : renovationFilterGuids) {
        GS::UniString name;
        if (ACAPI_Renovation_GetRenovationFilterName (&guid, &name) != NoError) {
            name.Clear ();
        }
        renovationFilters.Push ({ guid, name });
    }

    return NoError;
}

// The guid of the renovation filter with this name: an exact match first, else the first
// case-insensitive one. APINULLGuid when there is none; availableNames then lists the
// names of the project's filters for the error message.
static API_Guid FindRenovationFilterByName (const GS::Array<RenovationFilter>& renovationFilters, const GS::UniString& name, GS::UniString& availableNames)
{
    API_Guid caseInsensitiveMatch = APINULLGuid;
    for (const RenovationFilter& renovationFilter : renovationFilters) {
        if (renovationFilter.name == name) {
            return renovationFilter.guid;
        }
        if (caseInsensitiveMatch == APINULLGuid && renovationFilter.name.Compare (name, CaseInsensitive) == GS::UniString::Equal) {
            caseInsensitiveMatch = renovationFilter.guid;
        }
    }
    if (caseInsensitiveMatch != APINULLGuid) {
        return caseInsensitiveMatch;
    }

    availableNames.Clear ();
    for (const RenovationFilter& renovationFilter : renovationFilters) {
        if (!availableNames.IsEmpty ()) {
            availableNames += ", ";
        }
        availableNames += "\"" + renovationFilter.name + "\"";
    }
    return APINULLGuid;
}

GetViewOptionsCommand::GetViewOptionsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetViewOptionsCommand::GetName () const
{
    return "GetViewOptions";
}

GS::Optional<GS::UniString> GetViewOptionsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "includeGDLOptions": {
            "type": "boolean",
            "description": "Optional. Whether viewOptions also holds gdlOptions, the library part settings the window uses (the library pages of the Model View Options dialog), with every parameter. It is a long list. Default false."
        }
    },
    "additionalProperties": false
})";
}

GS::Optional<GS::UniString> GetViewOptionsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "modelViewOptionIndex": {
            "type": "integer",
            "description": "The index of the model view option combination the window applies, 0 when its options are not a stored combination (Custom). It is the index FindModelViewOption and GetModelViewOptionDetails return, which is not always the position in the list of GetModelViewOptions."
        },
        "modelViewOptionName": {
            "type": "string",
            "description": "The name of that combination, empty when there is none. Archicad may renumber the combinations when the view options of a window change, so look the index up by this name (FindModelViewOption) before switching back to it with SetViewOptions."
        },
        "viewOptions": {
            "$ref": "#/ViewOptions"
        }
    },
    "additionalProperties": false,
    "required": [
        "modelViewOptionIndex",
        "modelViewOptionName",
        "viewOptions"
    ]
})";
}

namespace {

// The name of the model view option combination with the given index, read the way
// GetModelViewOptions reads them; empty when there is no such combination.
GS::UniString GetModelViewOptionName (short index)
{
    GS::UniString name;
    if (index <= 0) {
        return name;
    }
#ifdef ServerMainVers_2700
    API_ModelViewOptionsType modelViewOption = {};
    modelViewOption.head.index = index;
    modelViewOption.head.uniStringNamePtr = &name;
    if (ACAPI_Navigator_ModelViewOptions_Get (&modelViewOption) != NoError) {
        return GS::UniString ();
    }
    ACAPI_FreeGDLModelViewOptionsPtr (&modelViewOption.modelViewOpt.gdlOptions);
#else
    API_Attribute attr = {};
    attr.header.typeID = API_ModelViewOptionsID;
    attr.header.index = index;
    attr.header.uniStringNamePtr = &name;
    if (ACAPI_Attribute_Get (&attr) != NoError) {
        return GS::UniString ();
    }
    ACAPI_FreeGDLModelViewOptionsPtr (&attr.modelViewOpt.modelViewOpt.gdlOptions);
#endif
    return name;
}

}

GS::ObjectState GetViewOptionsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    API_ViewOptions viewOptions = {};
    short modelViewOptionIndex = 0;
    const GSErrCode err = ACAPI_Navigator_GetViewOptions (&viewOptions, &modelViewOptionIndex);
    if (err != NoError) {
        DisposeViewOptions (viewOptions);
        return CreateErrorResponse (err, "Failed to get the view options. Is a plan window open?");
    }

    GS::ObjectState viewOptionsOS;
    ViewOptionsWriter writer { &viewOptionsOS };
    VisitViewOptions (writer, viewOptions);
    bool includeGDLOptions = false;
    if (parameters.Get ("includeGDLOptions", includeGDLOptions) && includeGDLOptions) {
        AddGDLOptions (viewOptionsOS, viewOptions.modelViewOpt);
    }
    DisposeViewOptions (viewOptions);

    GS::ObjectState response;
    response.Add ("modelViewOptionIndex", (Int32) modelViewOptionIndex);
    response.Add ("modelViewOptionName", GetModelViewOptionName (modelViewOptionIndex));
    response.Add ("viewOptions", viewOptionsOS);
    return response;
}

SetViewOptionsCommand::SetViewOptionsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String SetViewOptionsCommand::GetName () const
{
    return "SetViewOptions";
}

GS::Optional<GS::UniString> SetViewOptionsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "modelViewOptionIndex": {
            "type": "integer",
            "description": "Switches the window to the model view option combination with this index, as GetViewOptions, FindModelViewOption and GetModelViewOptionDetails return it. Archicad then applies the model view options stored in the combination: viewOptions.modelViewOptions are not applied together with an index, viewOptions.onScreenViewOptions are, and viewOptions.gdlOptions fail the call. Archicad may renumber the combinations when the view options of a window change, so look the index up by name with FindModelViewOption right before switching.",
            "minimum": 1
        },
        "viewOptions": {
            "$ref": "#/ViewOptionsUpdate"
        }
    },
    "additionalProperties": false
})";
}

GS::ObjectState SetViewOptionsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    Int32 requestedIndex = 0;
    const bool switchCombination = parameters.Get ("modelViewOptionIndex", requestedIndex);
    const GS::ObjectState* viewOptionsOS = parameters.Get ("viewOptions");

    if (!switchCombination && viewOptionsOS == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "Give modelViewOptionIndex, viewOptions or both.");
    }

    GS::Array<GS::ObjectState> gdlOptions;
    const bool gdlOptionsGiven = viewOptionsOS != nullptr && viewOptionsOS->Get ("gdlOptions", gdlOptions);
    if (switchCombination && gdlOptionsGiven) {
        return CreateErrorResponse (APIERR_BADPARS, "With modelViewOptionIndex the window gets the GDL options stored in the combination, so viewOptions.gdlOptions can't be given with it. Nothing was changed.");
    }

    short modelViewOptionIndex = (short) requestedIndex;

    // ACAPI_Navigator_ChangeViewOptions needs the options also when only the combination is
    // switched: up to Archicad 29 a null pointer fails with APIERR_BADPARS. So the current
    // options are passed, with the given fields changed. With an index, Archicad applies the
    // model view options stored in the combination and takes the on-screen options passed.
    API_ViewOptions viewOptions = {};
    short currentIndex = 0;
    GSErrCode err = ACAPI_Navigator_GetViewOptions (&viewOptions, &currentIndex);
    if (err != NoError) {
        DisposeViewOptions (viewOptions);
        return CreateErrorResponse (err, "Failed to get the view options. Is a plan window open?");
    }

    if (viewOptionsOS != nullptr) {
        ViewOptionsReader reader { viewOptionsOS };
        VisitViewOptions (reader, viewOptions);
    }
    GDLOptionsUpdate gdlUpdate;
    gdlUpdate.Apply (gdlOptions, viewOptions.modelViewOpt);

    // The written options are kept until they are compared with the ones read back.
    const GS::OnExit disposeWritten ([&viewOptions] () { DisposeViewOptions (viewOptions); });
    err = ACAPI_Navigator_ChangeViewOptions (&viewOptions, switchCombination ? &modelViewOptionIndex : nullptr);

    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to change the view options. Check the model view option index and that a plan window is open.");
    }

    // The options are read back, so a given field Archicad did not keep is reported instead of a
    // success. With an index the combination's model view options apply, not the given ones, so
    // only the on-screen view options are compared then.
    if (viewOptionsOS != nullptr) {
        API_ViewOptions changed = {};
        short changedIndex = 0;
        err = ACAPI_Navigator_GetViewOptions (&changed, &changedIndex);
        if (err != NoError) {
            DisposeViewOptions (changed);
            return CreateErrorResponse (err, "Failed to read the view options back after the change.");
        }
        GS::ObjectState onScreenOnly;
        const GS::ObjectState* onScreenOS = viewOptionsOS->Get ("onScreenViewOptions");
        if (onScreenOS != nullptr) {
            onScreenOnly.Add ("onScreenViewOptions", *onScreenOS);
        }
        ViewOptionsChecker checker { switchCombination ? &onScreenOnly : viewOptionsOS, GS::UniString (), GS::UniString () };
        VisitViewOptions (checker, changed);
        gdlUpdate.CheckKept (viewOptions.modelViewOpt, changed.modelViewOpt);
        DisposeViewOptions (changed);
        const GS::UniString notKept = checker.notKept + JoinGDLOptionProblems (gdlUpdate.problems);
        if (!notKept.IsEmpty ()) {
            return CreateErrorResponse (APIERR_GENERAL, "Archicad did not keep every given view option:" + notKept);
        }
    }

    return {};
}

#ifdef ServerMainVers_2700

// A view's own (Custom) layer settings: the layer states Archicad stores in the view when it stores
// its layers (saveLaySet) under no layer combination name, as the View Settings dialog's "Get Current
// Window's Settings" does. ACAPI_Navigator_GetNavigatorView allocates the table (FreeNavigatorView
// deletes it). ACAPI_Navigator_ChangeNavigatorView keeps the stored table whatever it is given
// (Archicad 29), so SetViewSettings only accepts the states the view already stores.
using LayerStatTable = GS::HashTable<API_AttributeIndex, API_LayerStat>;

static bool HasCustomLayers (const API_NavigatorView& navigatorView)
{
    return navigatorView.saveLaySet && navigatorView.layerCombination[0] == '\0' && navigatorView.layerStats != nullptr;
}

// The layer states ordered by layer index, so that the response does not depend on the order of
// the hash table.
static std::vector<std::pair<API_AttributeIndex, API_LayerStat>> SortedLayerStats (const LayerStatTable& stats)
{
    std::vector<std::pair<API_AttributeIndex, API_LayerStat>> sorted;
    for (const auto& kv : stats) {
#ifdef ServerMainVers_2800
        sorted.emplace_back (kv.key, kv.value);
#else
        sorted.emplace_back (*kv.key, *kv.value);
#endif
    }
    std::sort (sorted.begin (), sorted.end (), [] (const auto& a, const auto& b) {
        return GetAttributeIndex (a.first) < GetAttributeIndex (b.first);
    });
    return sorted;
}

static GS::ObjectState CreateViewLayerStateObjectState (const API_AttributeIndex& layerIndex, const API_LayerStat& layerStat)
{
    return GS::ObjectState (
        "attributeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LayerID, layerIndex)),
        "isHidden", (layerStat.lFlags & APILay_Hidden) != 0,
        "isLocked", (layerStat.lFlags & APILay_Locked) != 0,
        "isWireframe", (layerStat.lFlags & APILay_ForceToWire) != 0,
        "intersectionGroupNr", layerStat.conClassId);
}

static bool LayerFlagDiffers (const GS::ObjectState& layerState, const char* field, short flag, const API_LayerStat& stored)
{
    bool value = false;
    return layerState.Get (field, value) && value != ((stored.lFlags & flag) != 0);
}

// What is wrong with customLayers given to SetViewSettings, if anything: each field given must be the
// state the view already stores, because Archicad's API can't change them.
static GS::Optional<GS::UniString> CheckCustomLayersUnchanged (const GS::Array<GS::ObjectState>& customLayers, const API_NavigatorView& navigatorView)
{
    const GS::UniString cantChange =
        " Archicad's API can't change a view's own (custom) layer states, so customLayers must give the states the view stores, as GetViewSettings returns them."
        " To change the layers a view shows, give it a layerCombination instead. Nothing was written.";
    if (!HasCustomLayers (navigatorView)) {
        return GS::UniString ("The view stores no custom layers.") + cantChange;
    }
    for (UIndex i = 0; i < customLayers.GetSize (); ++i) {
        const GS::ObjectState& layerState = customLayers[i];
        const GS::ObjectState* attributeIdOS = layerState.Get ("attributeId");
        const API_Guid layerGuid = attributeIdOS != nullptr ? GetGuidFromObjectState (*attributeIdOS) : APINULLGuid;
        const API_AttributeIndex layerIndex = GetAttributeIndexFromGuid (API_LayerID, layerGuid);
        if (layerGuid == APINULLGuid || !navigatorView.layerStats->ContainsKey (layerIndex)) {
            return GS::UniString::Printf ("customLayers[%u]: the attributeId names no layer the view stores.", i) + cantChange;
        }
        const API_LayerStat& stored = (*navigatorView.layerStats)[layerIndex];
        Int32 intersectionGroupNr = 0;
        if (LayerFlagDiffers (layerState, "isHidden", APILay_Hidden, stored) ||
            LayerFlagDiffers (layerState, "isLocked", APILay_Locked, stored) ||
            LayerFlagDiffers (layerState, "isWireframe", APILay_ForceToWire, stored) ||
            (layerState.Get ("intersectionGroupNr", intersectionGroupNr) && intersectionGroupNr != stored.conClassId)) {
            return GS::UniString::Printf ("customLayers[%u] differs from the state the view stores.", i) + cantChange;
        }
    }
    return GS::NoValue;
}

#endif

GetViewSettingsCommand::GetViewSettingsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetViewSettingsCommand::GetName () const
{
    return "GetViewSettings";
}

GS::Optional<GS::UniString> GetViewSettingsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "navigatorItemIds": {
                "$ref": "#/NavigatorItemIds"
            }
        },
        "additionalProperties": false,
        "required": [
            "navigatorItemIds"
        ]
    })";
}

GS::Optional<GS::UniString> GetViewSettingsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "viewSettings": {
            "type": "array",
            "items": {
                "$ref": "#/ViewSettingsOrError"
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "viewSettings"
    ]
})";
}

// The orientation in radian of a 2D window or view transformation (ACAPI_View_GetZoom's tranmat,
// API_NavigatorView::tr).
static double GetRotationOfTranmat (const API_Tranmat& tranmat)
{
    Vector2D vec2D1 (tranmat.tmx[0], tranmat.tmx[4]);
    Vector2D vec2D2 (tranmat.tmx[1], tranmat.tmx[5]);
    Vector2D offset (tranmat.tmx[3], tranmat.tmx[7]);
    Geometry::Matrix22 matrix;
    Geometry::Matrix22::ColVectorsMatrix (vec2D1, vec2D2, matrix);
    Geometry::Transformation2D trafo;
    trafo.SetMatrix (matrix);
    trafo.SetOffset (offset);
    double rotAngle = 0.0;
    Geometry::TranAngle (trafo, &rotAngle);
    return rotAngle;
}

static GS::UniString StructureDisplayToString (API_StructureDisplay structureDisplay)
{
    switch (structureDisplay) {
        case API_CoreOnly:        return "CoreOnly";
        case API_WithoutFinishes: return "WithoutFinishes";
        case API_StructureOnly:   return "StructureOnly";
        default:                  return "EntireStructure";
    }
}

GS::ObjectState GetViewSettingsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> navigatorItemIds;
    parameters.Get ("navigatorItemIds", navigatorItemIds);

    GS::ObjectState response;
    const auto& viewSettings = response.AddList<GS::ObjectState> ("viewSettings");

    for (const GS::ObjectState& navigatorItemIdArrayItem : navigatorItemIds) {
        API_NavigatorItem navigatorItem = {};
        navigatorItem.guid = GetGuidFromNavigatorItemIdArrayItem (navigatorItemIdArrayItem);
        if (navigatorItem.guid == APINULLGuid) {
            viewSettings (CreateErrorResponse (APIERR_BADPARS, "navigatorItemId is corrupt or missing"));
            continue;
        }

        navigatorItem.mapId = API_PublicViewMap;

        API_NavigatorView navigatorView = {};
        GSErrCode err = ACAPI_Navigator_GetNavigatorView (&navigatorItem, &navigatorView);
        if (err != NoError) {
            viewSettings (CreateErrorResponse (err, "Failed to get view settings from the navigator item, probably it's not a view"));
            continue;
        }
        const GS::OnExit freeView ([&navigatorView] () { FreeNavigatorView (navigatorView); });

        GS::UniString graphicOverrideCombinationName (navigatorView.overrideCombination);
        GS::ObjectState viewSetting (
            "modelViewOptions", navigatorView.modelViewOptName,
            "layerCombination", navigatorView.layerCombination,
            "dimensionStyle", navigatorView.dimName,
            "penSetName", navigatorView.penSetName,
            "graphicOverrideCombination", graphicOverrideCombinationName,
            "drawingScale", navigatorView.drawingScale,
            "saveZoom", navigatorView.saveZoom,
            "ignoreSavedZoom", navigatorView.ignoreSavedZoom);

        // The "stored in this view" checkboxes of the View Settings dialog. A stored setting
        // with an empty name is a custom one; a setting that is not stored is not part of the
        // view at all, so the name fields above cannot tell the two apart on their own.
        viewSetting.Add ("saveFlags", GS::ObjectState (
            "zoom", navigatorView.saveZoom,
            "displayOptions", navigatorView.saveDispOpt,
            "layers", navigatorView.saveLaySet,
            "drawingScale", navigatorView.saveDScale,
            "dimensions", navigatorView.saveDim,
            "penSet", navigatorView.savePenSet,
            "structureDisplay", navigatorView.saveStructureDisplay));

#ifdef ServerMainVers_2700
        if (HasCustomLayers (navigatorView)) {
            const auto& customLayers = viewSetting.AddList<GS::ObjectState> ("customLayers");
            for (const auto& item : SortedLayerStats (*navigatorView.layerStats)) {
                customLayers (CreateViewLayerStateObjectState (item.first, item.second));
            }
        }
#endif

        if (navigatorView.saveZoom) {
            viewSetting.Add ("zoom", GS::ObjectState (
                "xMin", navigatorView.zoom.xMin,
                "yMin", navigatorView.zoom.yMin,
                "xMax", navigatorView.zoom.xMax,
                "yMax", navigatorView.zoom.yMax));
        }

        {
            viewSetting.Add ("rotation", GetRotationOfTranmat (navigatorView.tr));

            // The full 2D transformation the rotation above is derived from, in the same
            // row-by-row layout Get3DProjectionSettings uses for its transformationMatrix.
            const auto& transformationMatrix = viewSetting.AddList<double> ("transformationMatrix");
            for (double value : navigatorView.tr.tmx) {
                transformationMatrix (value);
            }
        }

        viewSetting.Add ("structureDisplay", StructureDisplayToString (navigatorView.structureDisplay));

        if (navigatorView.renovationFilterGuid != APINULLGuid) {
            viewSetting.Add ("renovationFilterGuid", CreateGuidObjectState (navigatorView.renovationFilterGuid));
            GS::UniString renovationFilterName;
            if (ACAPI_Renovation_GetRenovationFilterName (&navigatorView.renovationFilterGuid, &renovationFilterName) == NoError) {
                viewSetting.Add ("renovationFilterName", renovationFilterName);
            }
        }

        GS::UniString d3styleName (navigatorView.d3styleName);
        viewSetting.Add ("d3styleName", d3styleName);

        GS::UniString renderingSceneName (navigatorView.renderingSceneName);
        viewSetting.Add ("renderingSceneName", renderingSceneName);

        viewSetting.Add ("usePhotoRendering", navigatorView.usePhotoRendering);

        viewSettings (viewSetting);
    }

    return response;
}

SetViewSettingsCommand::SetViewSettingsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String SetViewSettingsCommand::GetName () const
{
    return "SetViewSettings";
}

GS::Optional<GS::UniString> SetViewSettingsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "navigatorItemIdsWithViewSettings": {
                "type": "array",
                "items": {
                    "type": "object",
                    "properties": {
                        "navigatorItemId": {
                            "$ref": "#/NavigatorItemId"
                        },
                        "viewSettings": {
                            "$ref": "#/ViewSettings"
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "navigatorItemId",
                        "viewSettings"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "navigatorItemIdsWithViewSettings"
        ]
    })";
}

GS::Optional<GS::UniString> SetViewSettingsCommand::GetRawResponseSchema () const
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

// Archicad keeps a view's rotation (its transformation tr) only together with a stored zoom
// (saveZoom), and only applies it when the view is opened with its stored zoom (#3581). A view
// that stores no zoom gets the axis-aligned extent of all elements of its database as zoom box,
// read without changing the database's live zoom:
// - ACAPI_Element_GetExtent returns the fit-in-window bounding box of all elements, always
//   axis-aligned (independent of the current rotation).
// - SetZoom/GetZoom are never called, so the zoom the database shows is not touched.
// Returns whether the view stores a zoom afterwards; false when it stored none and the database
// has no elements to take the extent of.
static bool StoreZoomForTransformation (const API_NavigatorItem& navigatorItem, API_NavigatorView& navigatorView)
{
    if (navigatorView.saveZoom) {
        return true;
    }

    API_DatabaseInfo startDb  = {};
    API_DatabaseInfo targetDb = navigatorItem.db;
    if (ACAPI_Database_GetCurrentDatabase (&startDb) == NoError &&
        ACAPI_Window_GetDatabaseInfo      (&targetDb) == NoError &&
        ACAPI_Database_ChangeCurrentDatabase (&targetDb) == NoError)
    {
        API_Box extent = {};
        if (ACAPI_Element_GetExtent (&extent) == NoError &&
            extent.xMax > extent.xMin)
        {
            navigatorView.zoom     = extent;
            navigatorView.saveZoom = true;
        }
        ACAPI_Database_ChangeCurrentDatabase (&startDb);
    }
    return navigatorView.saveZoom;
}

// The settings given to SetViewSettings that the view does not have after the change, each with the
// value the view has instead; empty when Archicad kept them all. written is the view as it was passed
// to Archicad, kept the view read back.
static GS::UniString GetViewSettingsNotKept (const GS::ObjectState& given, const API_NavigatorView& written, const API_NavigatorView& kept, bool transformationGiven)
{
    const double tolerance = 1e-6;
    GS::UniString notKept;
    bool emptyNameIgnored = false;
    bool saveFlagIgnored = false;

    const auto checkName = [&] (const char* field, const GS::UniString& writtenName, const GS::UniString& keptName) {
        if (given.Contains (field) && keptName.Compare (writtenName, CaseInsensitive) != GS::UniString::Equal) {
            notKept += GS::UniString (" ") + field + " '" + keptName + "'.";
            emptyNameIgnored |= writtenName.IsEmpty ();
        }
    };
    const auto checkBool = [&] (const char* field, bool isGiven, bool writtenValue, bool keptValue) {
        if (isGiven && writtenValue != keptValue) {
            notKept += GS::UniString (" ") + field + (keptValue ? " true." : " false.");
        }
    };

    checkName ("modelViewOptions", written.modelViewOptName, kept.modelViewOptName);
    checkName ("layerCombination", written.layerCombination, kept.layerCombination);
    checkName ("dimensionStyle", written.dimName, kept.dimName);
    checkName ("penSetName", written.penSetName, kept.penSetName);
    checkName ("graphicOverrideCombination", written.overrideCombination, kept.overrideCombination);
    checkName ("d3styleName", written.d3styleName, kept.d3styleName);
    checkName ("renderingSceneName", written.renderingSceneName, kept.renderingSceneName);
    checkBool ("usePhotoRendering", given.Contains ("usePhotoRendering"), written.usePhotoRendering, kept.usePhotoRendering);
    checkBool ("ignoreSavedZoom", given.Contains ("ignoreSavedZoom"), written.ignoreSavedZoom, kept.ignoreSavedZoom);

    if (given.Contains ("drawingScale") && written.drawingScale != kept.drawingScale) {
        notKept += GS::UniString::Printf (" drawingScale %d.", (int) kept.drawingScale);
    }
    if (given.Contains ("structureDisplay") && written.structureDisplay != kept.structureDisplay) {
        notKept += GS::UniString (" structureDisplay ") + StructureDisplayToString (kept.structureDisplay) + ".";
    }
    if ((given.Contains ("renovationFilterGuid") || given.Contains ("renovationFilterName")) &&
        written.renovationFilterGuid != kept.renovationFilterGuid) {
        notKept += " renovationFilterGuid " + APIGuidToString (kept.renovationFilterGuid) + ".";
    }

    // A zoom box given together with a saveFlags.zoom of false is not meant to be stored.
    if (given.Contains ("zoom") && written.saveZoom && kept.saveZoom &&
        (fabs (written.zoom.xMin - kept.zoom.xMin) > tolerance || fabs (written.zoom.yMin - kept.zoom.yMin) > tolerance ||
         fabs (written.zoom.xMax - kept.zoom.xMax) > tolerance || fabs (written.zoom.yMax - kept.zoom.yMax) > tolerance)) {
        notKept += GS::UniString::Printf (" zoom xMin %f, yMin %f, xMax %f, yMax %f.", kept.zoom.xMin, kept.zoom.yMin, kept.zoom.xMax, kept.zoom.yMax);
    }
    if (transformationGiven) {
        for (const UInt32 i : { 0, 1, 3, 4, 5, 7 }) {
            if (fabs (written.tr.tmx[i] - kept.tr.tmx[i]) > tolerance) {
                notKept += GS::UniString::Printf (" rotation %f, translation x %f, y %f.", GetRotationOfTranmat (kept.tr), kept.tr.tmx[3], kept.tr.tmx[7]);
                break;
            }
        }
    }

#ifdef ServerMainVers_2700
    if (given.Contains ("customLayers") && !HasCustomLayers (kept)) {
        notKept += GS::UniString (" layerCombination '") + GS::UniString (kept.layerCombination) + "' instead of customLayers.";
    }
#endif

    // The flags given, and the ones another setting given turns on.
    const GS::ObjectState* saveFlags = given.Get ("saveFlags");
    const auto isFlagGiven = [&] (const char* flag) { return saveFlags != nullptr && saveFlags->Contains (flag); };
    // A flag Archicad's API does not change. A name given for a setting the view does not store has no
    // effect, so it needs the flag on, unless the flag is given too (as in GetViewSettings' answer).
    const auto checkFixedFlag = [&] (const char* flag, const char* nameField, bool writtenValue, bool keptValue) {
        GS::UniString name;
        const bool isNameGiven = nameField != nullptr && given.Get (nameField, name) && !name.IsEmpty ();
        const bool wantedValue = isFlagGiven (flag) ? writtenValue : true;
        if ((isFlagGiven (flag) || isNameGiven) && wantedValue != keptValue) {
            notKept += GS::UniString (" saveFlags.") + flag + (keptValue ? " true." : " false.");
            saveFlagIgnored = true;
        }
    };
    checkBool ("saveFlags.zoom", isFlagGiven ("zoom") || given.Contains ("saveZoom") || given.Contains ("zoom") || transformationGiven, written.saveZoom, kept.saveZoom);
    checkFixedFlag ("displayOptions", "modelViewOptions", written.saveDispOpt, kept.saveDispOpt);
    checkFixedFlag ("layers", "layerCombination", written.saveLaySet, kept.saveLaySet);
    checkFixedFlag ("drawingScale", nullptr, written.saveDScale, kept.saveDScale);
    checkFixedFlag ("dimensions", "dimensionStyle", written.saveDim, kept.saveDim);
    checkFixedFlag ("penSet", "penSetName", written.savePenSet, kept.savePenSet);
    checkFixedFlag ("structureDisplay", nullptr, written.saveStructureDisplay, kept.saveStructureDisplay);
    checkBool ("saveFlags.drawingScale", !isFlagGiven ("drawingScale") && given.Contains ("drawingScale"), written.saveDScale, kept.saveDScale);
    checkBool ("saveFlags.structureDisplay", !isFlagGiven ("structureDisplay") && given.Contains ("structureDisplay"), written.saveStructureDisplay, kept.saveStructureDisplay);

    if (emptyNameIgnored) {
        notKept += " Archicad's API ignores an empty name: it can't give a view a custom setting.";
    }
    if (saveFlagIgnored) {
        notKept += " Of the saveFlags, Archicad's API changes only zoom.";
    }
    return notKept;
}

GS::ObjectState SetViewSettingsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> navigatorItemIdsWithViewSettings;
    parameters.Get ("navigatorItemIdsWithViewSettings", navigatorItemIdsWithViewSettings);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    // Read once, when the first renovationFilterName is given.
    GS::Array<RenovationFilter> renovationFilters;
    bool renovationFiltersRead = false;
    GSErrCode renovationFiltersErr = NoError;

    for (const GS::ObjectState& navigatorItemIdWithViewSetting : navigatorItemIdsWithViewSettings) {
        const GS::ObjectState* viewSettingsOS = navigatorItemIdWithViewSetting.Get ("viewSettings");
        if (viewSettingsOS == nullptr) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "viewSettings input is missing"));
            continue;
        }
    
        API_Guid guid = GetGuidFromNavigatorItemIdArrayItem (navigatorItemIdWithViewSetting);
        if (guid == APINULLGuid) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "navigatorItemId is corrupt or missing"));
            continue;
        }

        API_NavigatorItem navigatorItem = {};
        navigatorItem.mapId = API_PublicViewMap;
        GSErrCode err = GetNavigatorItemOfGuid (guid, navigatorItem);
        if (err != NoError) {
            executionResults (CreateFailedExecutionResult (err, "Failed to get navigator item from guid"));
            continue;
        }


        API_NavigatorView navigatorView = {};
        err = ACAPI_Navigator_GetNavigatorView (&navigatorItem, &navigatorView);
        if (err != NoError) {
            executionResults (CreateFailedExecutionResult (err, "Failed to get navigator view settings from the navigator item"));
            continue;
        }
        const GS::OnExit freeView ([&navigatorView] () { FreeNavigatorView (navigatorView); });

        GS::Array<GS::ObjectState> customLayers;
        if (viewSettingsOS->Get ("customLayers", customLayers)) {
#ifdef ServerMainVers_2700
            const GS::Optional<GS::UniString> customLayersError = CheckCustomLayersUnchanged (customLayers, navigatorView);
            if (customLayersError.HasValue ()) {
                executionResults (CreateFailedExecutionResult (APIERR_NOTSUPPORTED, *customLayersError));
                continue;
            }
#else
            executionResults (CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "customLayers needs Archicad 27 or later. Nothing was written."));
            continue;
#endif
        }

        SetCharProperty (viewSettingsOS, "modelViewOptions", navigatorView.modelViewOptName);
        SetCharProperty (viewSettingsOS, "layerCombination", navigatorView.layerCombination);
        SetCharProperty (viewSettingsOS, "dimensionStyle", navigatorView.dimName);
        SetCharProperty (viewSettingsOS, "penSetName", navigatorView.penSetName);
        SetUCharProperty (viewSettingsOS, "graphicOverrideCombination", navigatorView.overrideCombination);
        if (viewSettingsOS->Get ("drawingScale", navigatorView.drawingScale)) {
            navigatorView.saveDScale = true;
        }
        viewSettingsOS->Get ("saveZoom", navigatorView.saveZoom);
        viewSettingsOS->Get ("ignoreSavedZoom", navigatorView.ignoreSavedZoom);
        const GS::ObjectState* zoomOS = viewSettingsOS->Get ("zoom");
        if (zoomOS != nullptr &&
            zoomOS->Get ("xMin", navigatorView.zoom.xMin) &&
            zoomOS->Get ("yMin", navigatorView.zoom.yMin) &&
            zoomOS->Get ("xMax", navigatorView.zoom.xMax) &&
            zoomOS->Get ("yMax", navigatorView.zoom.yMax)) {
            navigatorView.saveZoom = true;
        }

        bool transformationGiven = false;
        double rotation = 0.0;
        if (viewSettingsOS->Get ("rotation", rotation)) {
            transformationGiven = true;
            const double c = cos (rotation);
            const double s = sin (rotation);
            navigatorView.tr.tmx[0]  = c;   navigatorView.tr.tmx[1]  = -s;  navigatorView.tr.tmx[2]  = 0.0;
            navigatorView.tr.tmx[4]  = s;   navigatorView.tr.tmx[5]  = c;   navigatorView.tr.tmx[6]  = 0.0;
            navigatorView.tr.tmx[8]  = 0.0; navigatorView.tr.tmx[9]  = 0.0; navigatorView.tr.tmx[10] = 1.0;
            navigatorView.tr.tmx[11] = 0.0;
        }

        // Optional: the translation part of the view transformation (tmx[3], tmx[7]), which
        // "rotation" above leaves as it is. A view oriented by hand (or created from a story
        // oriented by hand) carries a translation, and the Drawings placed from it are shifted
        // by it; writing it lets a caller give a view exactly the transformation of another one
        // (read through transformationMatrix), or clear it with {x: 0, y: 0}.
        const GS::ObjectState* translationOS = viewSettingsOS->Get ("translation");
        if (translationOS != nullptr) {
            double tx = 0.0;
            double ty = 0.0;
            if (translationOS->Get ("x", tx) && translationOS->Get ("y", ty)) {
                navigatorView.tr.tmx[3] = tx;
                navigatorView.tr.tmx[7] = ty;
                transformationGiven = true;
            }
        }

        // A caller that turns the stored zoom off (saveFlags.zoom false, or the legacy saveZoom
        // false without a zoom box) gets no stored zoom (#3581): the identity transformation is
        // what a view without a stored zoom shows anyway, so rotation 0 without a translation
        // needs nothing kept; any other transformation cannot be kept, and nothing is written.
        if (transformationGiven) {
            bool zoomOff = false;
            bool zoomFlag = true;
            if (zoomOS == nullptr && viewSettingsOS->Get ("saveZoom", zoomFlag)) {
                zoomOff = !zoomFlag;
            }
            const GS::ObjectState* zoomFlagsOS = viewSettingsOS->Get ("saveFlags");
            if (zoomFlagsOS != nullptr && zoomFlagsOS->Get ("zoom", zoomFlag)) {
                zoomOff = !zoomFlag;
            }
            if (zoomOff) {
                const double* tmx = navigatorView.tr.tmx;
                const bool identity = fabs (tmx[0] - 1.0) < 1e-12 && fabs (tmx[1]) < 1e-12 && fabs (tmx[4]) < 1e-12 &&
                                      fabs (tmx[5] - 1.0) < 1e-12 && fabs (tmx[3]) < 1e-12 && fabs (tmx[7]) < 1e-12;
                if (!identity) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS,
                        "Archicad keeps the rotation and translation of a view only together with a stored zoom, so they cannot be given with saveFlags.zoom (or saveZoom) false. Nothing was written."));
                    continue;
                }
                transformationGiven = false;
            }
        }

        // Archicad keeps the transformation only together with a stored zoom, and answers
        // success while dropping it otherwise (#3581). So, as SetViewRotation does, giving
        // rotation or translation turns the stored zoom on, with the extent of the view's
        // elements as zoom box unless the view stores one or zoom is given above.
        if (transformationGiven && !StoreZoomForTransformation (navigatorItem, navigatorView)) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS,
                "Archicad keeps the rotation and translation of a view only together with a stored zoom, and this view stores none and has no elements to zoom to. "
                "Give a zoom box (zoom) with them. Nothing was written."));
            continue;
        }

        GS::UniString structureDisplayStr;
        if (viewSettingsOS->Get ("structureDisplay", structureDisplayStr)) {
            if      (structureDisplayStr == "CoreOnly")         navigatorView.structureDisplay = API_CoreOnly;
            else if (structureDisplayStr == "WithoutFinishes")  navigatorView.structureDisplay = API_WithoutFinishes;
            else if (structureDisplayStr == "StructureOnly")    navigatorView.structureDisplay = API_StructureOnly;
            else                                                navigatorView.structureDisplay = API_EntireStructure;
            navigatorView.saveStructureDisplay = true;
        }

        API_Guid renovationFilterGuid = APINULLGuid;
        const GS::ObjectState* renovFilterOS = viewSettingsOS->Get ("renovationFilterGuid");
        if (renovFilterOS != nullptr) {
            renovationFilterGuid = GetGuidFromObjectState (*renovFilterOS);
        }

        // A renovation filter given by name is looked up among the project's filters. An
        // unknown name fails the item before anything is written: Archicad has no name field
        // for the filter in the view, so the name alone would otherwise be ignored silently.
        GS::UniString renovationFilterName;
        const bool renovationFilterNameGiven = viewSettingsOS->Get ("renovationFilterName", renovationFilterName);
        if (renovationFilterNameGiven) {
            if (!renovationFiltersRead) {
                renovationFiltersErr = GetRenovationFilters (renovationFilters);
                renovationFiltersRead = true;
            }
            if (renovationFiltersErr != NoError) {
                executionResults (CreateFailedExecutionResult (renovationFiltersErr, "Failed to get the renovation filters of the project to look up the renovationFilterName. Nothing was written."));
                continue;
            }
            GS::UniString availableNames;
            const API_Guid guidOfName = FindRenovationFilterByName (renovationFilters, renovationFilterName, availableNames);
            if (guidOfName == APINULLGuid) {
                executionResults (CreateFailedExecutionResult (APIERR_BADNAME,
                    "The project has no renovation filter named \"" + renovationFilterName + "\". Its renovation filters: " + availableNames +
                    ". Nothing was written."));
                continue;
            }
            if (renovFilterOS != nullptr && renovationFilterGuid != guidOfName) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS,
                    "renovationFilterGuid and renovationFilterName name different renovation filters. Give only one of them. Nothing was written."));
                continue;
            }
            renovationFilterGuid = guidOfName;
        }

        if (renovFilterOS != nullptr || renovationFilterNameGiven) {
            navigatorView.renovationFilterGuid = renovationFilterGuid;
        }

        SetUCharProperty (viewSettingsOS, "d3styleName", navigatorView.d3styleName);
        SetUCharProperty (viewSettingsOS, "renderingSceneName", navigatorView.renderingSceneName);
        viewSettingsOS->Get ("usePhotoRendering", navigatorView.usePhotoRendering);

        // Explicit "stored in this view" flags come last, so they override the ones implied
        // above by drawingScale, zoom, structureDisplay and the legacy saveZoom field.
        // A flag that is not given keeps the value the view already has.
        const GS::ObjectState* saveFlagsOS = viewSettingsOS->Get ("saveFlags");
        if (saveFlagsOS != nullptr) {
            saveFlagsOS->Get ("zoom", navigatorView.saveZoom);
            saveFlagsOS->Get ("displayOptions", navigatorView.saveDispOpt);
            saveFlagsOS->Get ("layers", navigatorView.saveLaySet);
            saveFlagsOS->Get ("drawingScale", navigatorView.saveDScale);
            saveFlagsOS->Get ("dimensions", navigatorView.saveDim);
            saveFlagsOS->Get ("penSet", navigatorView.savePenSet);
            saveFlagsOS->Get ("structureDisplay", navigatorView.saveStructureDisplay);
        }

        if (transformationGiven && !navigatorView.saveZoom) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS,
                "Archicad keeps the rotation and translation of a view only together with a stored zoom, so they cannot be given with saveFlags.zoom false. Nothing was written."));
            continue;
        }

        err = ACAPI_Navigator_ChangeNavigatorView (&navigatorItem, &navigatorView);
        if (err != NoError) {
            executionResults (CreateFailedExecutionResult (err, "Failed to set navigator item view settings"));
            continue;
        }

        // ACAPI_Navigator_ChangeNavigatorView answers NoError for settings it ignores, so the view is
        // read back and each setting given is compared with what the view has now.
        API_NavigatorView keptView = {};
        err = ACAPI_Navigator_GetNavigatorView (&navigatorItem, &keptView);
        if (err != NoError) {
            executionResults (CreateFailedExecutionResult (err, "The view settings were written, but the view could not be read back to check them."));
            continue;
        }
        const GS::OnExit freeKeptView ([&keptView] () { FreeNavigatorView (keptView); });

        const GS::UniString notKept = GetViewSettingsNotKept (*viewSettingsOS, navigatorView, keptView, transformationGiven);
        if (!notKept.IsEmpty ()) {
            executionResults (CreateFailedExecutionResult (APIERR_GENERAL,
                "Archicad did not keep every given view setting. The view still has:" + notKept + " The other view settings given were written."));
            continue;
        }

        executionResults (CreateSuccessfulExecutionResult ());
    }

    return response;
}

// The graphic override combination applied to the current (front) window, as
// opposed to the one stored in a saved view (SetViewSettings). The two API
// functions below are new in Archicad 30; the combinations themselves are
// reached through the ACAPI_GraphicalOverride_* functions of Archicad 27+.

GetActiveGraphicalOverrideCombinationCommand::GetActiveGraphicalOverrideCombinationCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetActiveGraphicalOverrideCombinationCommand::GetName () const
{
    return "GetActiveGraphicalOverrideCombination";
}

GS::Optional<GS::UniString> GetActiveGraphicalOverrideCombinationCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "description": "The graphic override combination applied to the current window. Empty when the current window has no combination applied.",
        "properties": {
            "combinationId": {
                "$ref": "#/GraphicOverrideCombinationId",
                "description": "The identifier of the graphic override combination."
            },
            "name": {
                "type": "string",
                "description": "The name of the graphic override combination. Missing when the combination cannot be read, e.g. it was deleted."
            }
        },
        "additionalProperties": false
    })";
}

GS::ObjectState GetActiveGraphicalOverrideCombinationCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    API_Guid combinationGuid = APINULLGuid;
    GSErrCode err = ACAPI_GraphicalOverride_GetActualOverrideCombination (combinationGuid);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the graphic override combination of the current window. The current window must be a model window (floor plan, section, elevation, 3D, ...).");
    }

    GS::ObjectState response;
    if (combinationGuid == APINULLGuid) {
        return response;
    }

    response.Add ("combinationId", CreateGuidObjectState (combinationGuid));

    API_OverrideCombination combination = {};
    combination.guid = combinationGuid;
    if (ACAPI_GraphicalOverride_GetOverrideCombination (combination) == NoError) {
        response.Add ("name", combination.name);
    }

    return response;
#else
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "Available from Archicad 30.");
#endif
}

SetActiveGraphicalOverrideCombinationCommand::SetActiveGraphicalOverrideCombinationCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String SetActiveGraphicalOverrideCombinationCommand::GetName () const
{
    return "SetActiveGraphicalOverrideCombination";
}

GS::Optional<GS::UniString> SetActiveGraphicalOverrideCombinationCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "description": "The graphic override combination to apply, given by id or by name.",
        "properties": {
            "combinationId": {
                "$ref": "#/GraphicOverrideCombinationId",
                "description": "The identifier of the graphic override combination, as returned by GetActiveGraphicalOverrideCombination."
            },
            "name": {
                "type": "string",
                "description": "The name of the graphic override combination, as shown in Document > Graphic Overrides > Graphic Override Combinations."
            }
        },
        "additionalProperties": false,
        "oneOf": [
            {
                "required": [
                    "combinationId"
                ]
            },
            {
                "required": [
                    "name"
                ]
            }
        ]
    })";
}

GS::Optional<GS::UniString> SetActiveGraphicalOverrideCombinationCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState SetActiveGraphicalOverrideCombinationCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_3000
    API_Guid combinationGuid = APINULLGuid;

    const GS::ObjectState* combinationIdOS = parameters.Get ("combinationId");
    GS::UniString name;
    if (combinationIdOS != nullptr) {
        combinationGuid = GetGuidFromObjectState (*combinationIdOS);
        if (combinationGuid == APINULLGuid) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "combinationId is corrupt or missing.");
        }
    } else if (parameters.Get ("name", name)) {
        GS::Array<API_Guid> combinationGuids;
        GSErrCode err = ACAPI_GraphicalOverride_GetOverrideCombinationList (combinationGuids);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Failed to get the list of graphic override combinations.");
        }

        for (const API_Guid& guid : combinationGuids) {
            API_OverrideCombination combination = {};
            combination.guid = guid;
            if (ACAPI_GraphicalOverride_GetOverrideCombination (combination) == NoError && combination.name == name) {
                combinationGuid = guid;
                break;
            }
        }

        if (combinationGuid == APINULLGuid) {
            return CreateFailedExecutionResult (APIERR_BADNAME, "No graphic override combination is named '" + name + "'.");
        }
    } else {
        return CreateFailedExecutionResult (APIERR_BADPARS, "Either combinationId or name is required.");
    }

    // Applying the combination the window already has changes nothing and opens no dialog.
    API_Guid actualGuid = APINULLGuid;
    if (ACAPI_GraphicalOverride_GetActualOverrideCombination (actualGuid) == NoError && actualGuid == combinationGuid) {
        return CreateSuccessfulExecutionResult ();
    }

    // On a Layout, and on a viewpoint that is not Auto-rebuild Model, Archicad asks in a modal
    // warning ("You are changing the Graphic Override Combination of a non Auto-rebuild viewpoint")
    // that a JSON client cannot answer: the command waits until someone closes it by hand (#4038),
    // as SetActiveRenovationFilter did (#3107). Such a window is refused instead.
    API_WindowInfo windowInfo = {};
    if (ACAPI_Window_GetCurrentWindow (&windowInfo) == NoError && (windowInfo.typeID == APIWind_LayoutID || windowInfo.typeID == APIWind_MasterLayoutID)) {
        return CreateFailedExecutionResult (APIERR_REFUSEDCMD,
            "The current window is a layout. Archicad would open a modal warning that a JSON command cannot answer, and wait for it. "
            "Bring a floor plan, a 3D window or an auto-rebuild viewpoint to the front first (see ChangeWindow).");
    }
    const GS::Optional<GS::UniString> nonAutoRebuildViewpoint = GetNonAutoRebuildViewpointOfCurrentWindow ();
    if (nonAutoRebuildViewpoint.HasValue ()) {
        return CreateFailedExecutionResult (APIERR_REFUSEDCMD,
            "The current window is a " + *nonAutoRebuildViewpoint + " that is not set to Auto-rebuild Model (it rebuilds manually or is a Drawing). "
            "Archicad would open a modal warning that a JSON command cannot answer, and wait for it. "
            "Bring a floor plan, a 3D window or an auto-rebuild viewpoint to the front first, or set the combination of this viewpoint in Archicad.");
    }

    GSErrCode err = ACAPI_GraphicalOverride_SetActualOverrideCombination (combinationGuid);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to apply the graphic override combination to the current window. The current window must be a model window (floor plan, section, elevation, 3D, ...) and the combination must exist.");
    }

    // Archicad answers NoError also when it did not apply the combination (a warning that was
    // cancelled), so the window is read back.
    actualGuid = APINULLGuid;
    err = ACAPI_GraphicalOverride_GetActualOverrideCombination (actualGuid);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "The graphic override combination was applied, but the current window could not be read back to check it.");
    }
    if (actualGuid != combinationGuid) {
        return CreateFailedExecutionResult (APIERR_GENERAL, "Archicad did not apply the graphic override combination to the current window; it keeps its previous combination.");
    }

    return CreateSuccessfulExecutionResult ();
#else
    (void) parameters;
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "Available from Archicad 30.");
#endif
}

GetRenovationFiltersCommand::GetRenovationFiltersCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetRenovationFiltersCommand::GetName () const
{
    return "GetRenovationFilters";
}

GS::Optional<GS::UniString> GetRenovationFiltersCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "renovationFilters": {
            "type": "array",
            "description": "Every renovation filter of the project.",
            "items": {
                "$ref": "#/RenovationFilterDetails"
            }
        },
        "activeRenovationFilterId": {
            "$ref": "#/GuidId",
            "description": "Identifier of the renovation filter of the current window. Absent when the current window has none or it could not be read."
        }
    },
    "additionalProperties": false,
    "required": [
        "renovationFilters"
    ]
})";
}

GS::ObjectState GetRenovationFiltersCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<RenovationFilter> renovationFilters;
    GSErrCode err = GetRenovationFilters (renovationFilters);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the renovation filters of the project.");
    }

    GS::ObjectState response;
    const auto& renovationFilterList = response.AddList<GS::ObjectState> ("renovationFilters");
    for (const RenovationFilter& renovationFilter : renovationFilters) {
        renovationFilterList (GS::ObjectState (
            "renovationFilterId", CreateGuidObjectState (renovationFilter.guid),
            "name", renovationFilter.name));
    }

    API_Guid activeRenovationFilterGuid = APINULLGuid;
    if (ACAPI_Renovation_GetActualRenovationFilter (&activeRenovationFilterGuid) == NoError && activeRenovationFilterGuid != APINULLGuid) {
        response.Add ("activeRenovationFilterId", CreateGuidObjectState (activeRenovationFilterGuid));
    }

    return response;
}

static bool IsAutoRebuild (API_CutPlanePlanConn currPlanConn, API_CutPlanePlanConn intPlanConn)
{
    return currPlanConn == APICutPl_Online && intPlanConn == APICutPl_Online;
}

// Changing the renovation filter of a section, elevation, interior elevation or 3D document
// whose status is not Auto-rebuild Model (Rebuild Model manually, or Drawing) makes Archicad
// open a modal warning ("You are changing the Renovation Filter of a non Auto-rebuild
// viewpoint"), which a JSON client cannot answer: the command never returns and every later
// command waits until someone closes the dialog by hand (#3107). The API has no way to answer
// or suppress it, so such a window is refused up front, as CreateZones (#822) and
// DeleteElements (#901) refuse their dialogs. Returns the kind of the window when it is such a
// viewpoint, nothing otherwise (also when its status cannot be read).
GS::Optional<GS::UniString> GetNonAutoRebuildViewpointOfCurrentWindow ()
{
    API_DatabaseInfo dbInfo = {};
    if (ACAPI_Database_GetCurrentDatabase (&dbInfo) != NoError) {
        return GS::NoValue;
    }
    // Fills in the type and the linked element of the database from its id.
    if (ACAPI_Window_GetDatabaseInfo (&dbInfo) != NoError) {
        return GS::NoValue;
    }

    if (dbInfo.typeID == APIWind_DocumentFrom3DID) {
        API_DocumentFrom3DType settings = {};
        if (ACAPI_View_GetDocumentFrom3DSettings (&dbInfo.databaseUnId, &settings) != NoError) {
            return GS::NoValue;
        }
        const bool autoRebuild = IsAutoRebuild (settings.currPlanConn, settings.intPlanConn);
        if (settings.cutSetting.shapes != nullptr) {
            BMKillHandle ((GSHandle*) &(settings.cutSetting.shapes));
        }
        return autoRebuild ? GS::Optional<GS::UniString> () : GS::Optional<GS::UniString> (GS::UniString ("3D document"));
    }

    if (dbInfo.typeID != APIWind_SectionID && dbInfo.typeID != APIWind_ElevationID && dbInfo.typeID != APIWind_InteriorElevationID) {
        return GS::NoValue;
    }
    if (dbInfo.linkedElement == APINULLGuid) {
        return GS::NoValue;
    }

    API_Element element = {};
    element.header.guid = dbInfo.linkedElement;
    if (ACAPI_Element_Get (&element) != NoError) {
        return GS::NoValue;
    }

    switch (GetElemTypeId (element.header)) {
        case API_CutPlaneID:
            if (IsAutoRebuild (element.cutPlane.segment.currPlanConn, element.cutPlane.segment.intPlanConn)) {
                return GS::NoValue;
            }
            return GS::UniString ("section");
        case API_ElevationID:
            if (IsAutoRebuild (element.elevation.segment.currPlanConn, element.elevation.segment.intPlanConn)) {
                return GS::NoValue;
            }
            return GS::UniString ("elevation");
        case API_InteriorElevationID: {
            // The segments of an interior elevation are in its memo; each has its own window.
            API_ElementMemo memo = {};
            const GS::OnExit memoGuard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
            if (ACAPI_Element_GetMemo (element.header.guid, &memo, APIMemoMask_All) != NoError || memo.intElevSegments == nullptr) {
                return GS::NoValue;
            }
            const GSSize nSegments = BMGetPtrSize (reinterpret_cast<GSPtr> (memo.intElevSegments)) / sizeof (API_SectionSegment);
            const Int32 segmentIndex = dbInfo.linkedSegmentMemoIndex;
            if (segmentIndex < 0 || segmentIndex >= nSegments) {
                return GS::NoValue;
            }
            const API_SectionSegment& segment = memo.intElevSegments[segmentIndex];
            if (IsAutoRebuild (segment.currPlanConn, segment.intPlanConn)) {
                return GS::NoValue;
            }
            return GS::UniString ("interior elevation");
        }
        default:
            return GS::NoValue;
    }
}

SetActiveRenovationFilterCommand::SetActiveRenovationFilterCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String SetActiveRenovationFilterCommand::GetName () const
{
    return "SetActiveRenovationFilter";
}

GS::Optional<GS::UniString> SetActiveRenovationFilterCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "renovationFilterId": {
                "$ref": "#/GuidId",
                "description": "Identifier of the renovation filter, as listed by GetRenovationFilters. Takes precedence over name when both are given."
            },
            "name": {
                "type": "string",
                "description": "Name of the renovation filter. An exact match wins over a case-insensitive one.",
                "minLength": 1
            }
        },
        "additionalProperties": false,
        "anyOf": [
            { "required": ["renovationFilterId"] },
            { "required": ["name"] }
        ]
    })";
}

GS::Optional<GS::UniString> SetActiveRenovationFilterCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState SetActiveRenovationFilterCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<RenovationFilter> renovationFilters;
    GSErrCode err = GetRenovationFilters (renovationFilters);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the renovation filters of the project.");
    }

    API_Guid renovationFilterGuid = APINULLGuid;
    const GS::ObjectState* renovationFilterIdOS = parameters.Get ("renovationFilterId");
    if (renovationFilterIdOS != nullptr) {
        renovationFilterGuid = GetGuidFromObjectState (*renovationFilterIdOS);
        if (renovationFilterGuid == APINULLGuid) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "renovationFilterId is corrupt or missing.");
        }
        bool found = false;
        for (const RenovationFilter& renovationFilter : renovationFilters) {
            if (renovationFilter.guid == renovationFilterGuid) {
                found = true;
                break;
            }
        }
        if (!found) {
            return CreateFailedExecutionResult (APIERR_BADID, "The project has no renovation filter with this renovationFilterId. List them with GetRenovationFilters.");
        }
    } else {
        GS::UniString name;
        if (!parameters.Get ("name", name)) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "Either renovationFilterId or name is required.");
        }

        GS::UniString availableNames;
        renovationFilterGuid = FindRenovationFilterByName (renovationFilters, name, availableNames);
        if (renovationFilterGuid == APINULLGuid) {
            return CreateFailedExecutionResult (APIERR_BADNAME, "The project has no renovation filter named \"" + name + "\". Its renovation filters: " + availableNames);
        }
    }

    // Setting the filter the window already has changes nothing, so it needs no check.
    API_Guid activeRenovationFilterGuid = APINULLGuid;
    if (ACAPI_Renovation_GetActualRenovationFilter (&activeRenovationFilterGuid) == NoError && activeRenovationFilterGuid == renovationFilterGuid) {
        return CreateSuccessfulExecutionResult ();
    }

    const GS::Optional<GS::UniString> nonAutoRebuildViewpoint = GetNonAutoRebuildViewpointOfCurrentWindow ();
    if (nonAutoRebuildViewpoint.HasValue ()) {
        return CreateFailedExecutionResult (APIERR_REFUSEDCMD,
            "The current window is a " + *nonAutoRebuildViewpoint + " that is not set to Auto-rebuild Model (it rebuilds manually or is a Drawing). "
            "Archicad would open a modal warning that a JSON command cannot answer, and wait for it. "
            "Bring a floor plan, a 3D window or an auto-rebuild viewpoint to the front first, or set the renovation filter of this viewpoint in Archicad.");
    }

    err = ACAPI_Renovation_SetActualRenovationFilter (&renovationFilterGuid);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to set the renovation filter of the current window.");
    }

    return CreateSuccessfulExecutionResult ();
}

// Trace & Reference of the floor plan. API_GhostStoryType (ACAPI_View_GetGhostStorySettings)
// is the read-only view of it: on, one story / the one above / the one below, which story,
// the color and the element type filter. The API has no setter for that struct: the ghost
// story is the ghost record of the floor plan database (API_GhostRecord), which
// ACAPI_View_ChangeGhostRecord changes and ACAPI_View_CreateGhostRecord creates when the
// floor plan has none yet. Both commands work on the floor plan database, whatever window
// is in front, and put the previous current database back afterwards.

static GS::ObjectState CreateGhostStorySettingsObjectState (const API_GhostStoryType& settings)
{
    GS::ObjectState os (
        "on", settings.on,
        "showOne", settings.showOne,
        "showAbove", settings.showAbove,
        "showBelow", settings.showBelow,
        "storyIndex", static_cast<Int32> (settings.storyInd),
        "ghostColor", GS::ObjectState (
            "red", settings.ghostColor.f_red,
            "green", settings.ghostColor.f_green,
            "blue", settings.ghostColor.f_blue));

    // API_ElemFilter is one flag per element type, indexed by API_ElemTypeID.
    const auto& filter = os.AddList<GS::UniString> ("filter");
    for (Int32 typeId = API_ZombieElemID + 1; typeId <= API_LastElemType; ++typeId) {
        if (!settings.filter[typeId]) {
            continue;
        }
        const GS::UniString typeName = GetElementTypeNonLocalizedName (static_cast<API_ElemTypeID> (typeId));
        if (typeName != "Unknown") {
            filter (typeName);
        }
    }

    return os;
}

GetGhostStorySettingsCommand::GetGhostStorySettingsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetGhostStorySettingsCommand::GetName () const
{
    return "GetGhostStorySettings";
}

GS::Optional<GS::UniString> GetGhostStorySettingsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "on": {
            "type": "boolean",
            "description": "Whether the ghost story (Trace & Reference) is shown on the floor plan."
        },
        "showOne": {
            "type": "boolean",
            "description": "Whether the story at storyIndex is the ghost story."
        },
        "showAbove": {
            "type": "boolean",
            "description": "Whether the story above the current one is the ghost story."
        },
        "showBelow": {
            "type": "boolean",
            "description": "Whether the story below the current one is the ghost story."
        },
        "storyIndex": {
            "type": "integer",
            "description": "The index of the ghost story, as GetStories reports it. Meaningful when showOne is true."
        },
        "ghostColor": {
            "$ref": "#/ColorRGB",
            "description": "The color the ghost story is drawn in."
        },
        "filter": {
            "type": "array",
            "description": "The element types shown in the ghost story. Types without a Tapir element type name (for example MEP or external ones) are left out, so passing this list to SetGhostStorySettings hides them.",
            "items": {
                "$ref": "#/ElementType"
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "on",
        "showOne",
        "showAbove",
        "showBelow",
        "storyIndex",
        "ghostColor",
        "filter"
    ]
})";
}

GS::ObjectState GetGhostStorySettingsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    API_DatabaseInfo previousDatabase = {};
    bool databaseSwitched = false;
    const GSErrCode databaseErr = SwitchCurrentDatabaseToFloorPlan (previousDatabase, databaseSwitched);
    const GS::OnExit restoreDatabase ([&]() {
        if (databaseSwitched) {
            ACAPI_Database_ChangeCurrentDatabase (&previousDatabase);
        }
    });
    if (databaseErr != NoError) {
        return CreateErrorResponse (databaseErr, "Failed to activate the floor plan database, which holds the ghost story settings.");
    }

    API_GhostStoryType settings = {};
    const GSErrCode err = ACAPI_View_GetGhostStorySettings (&settings);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the ghost story settings.");
    }

    return CreateGhostStorySettingsObjectState (settings);
}

SetGhostStorySettingsCommand::SetGhostStorySettingsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String SetGhostStorySettingsCommand::GetName () const
{
    return "SetGhostStorySettings";
}

GS::Optional<GS::UniString> SetGhostStorySettingsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "description": "Every field is optional; the ones left out keep their current value. A story choice (showOne, showAbove or showBelow true) replaces the current reference, whatever it is; without one the reference is kept, also when it is another view (a section, an elevation, a worksheet).",
    "properties": {
        "on": {
            "type": "boolean",
            "description": "Show (true) or hide (false) the ghost story on the floor plan."
        },
        "showOne": {
            "type": "boolean",
            "description": "Show the story at storyIndex as the ghost story."
        },
        "showAbove": {
            "type": "boolean",
            "description": "Show the story above the current one as the ghost story."
        },
        "showBelow": {
            "type": "boolean",
            "description": "Show the story below the current one as the ghost story."
        },
        "storyIndex": {
            "type": "integer",
            "description": "The index of the story to show when showOne is true, as GetStories reports it."
        },
        "ghostColor": {
            "$ref": "#/ColorRGB",
            "description": "The color to draw the ghost story in."
        },
        "filter": {
            "type": "array",
            "description": "The element types to show in the ghost story; the others are hidden.",
            "items": {
                "$ref": "#/ElementType"
            }
        }
    },
    "additionalProperties": false
})";
}

GS::Optional<GS::UniString> SetGhostStorySettingsCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState SetGhostStorySettingsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    API_DatabaseInfo previousDatabase = {};
    bool databaseSwitched = false;
    const GSErrCode databaseErr = SwitchCurrentDatabaseToFloorPlan (previousDatabase, databaseSwitched);
    const GS::OnExit restoreDatabase ([&]() {
        if (databaseSwitched) {
            ACAPI_Database_ChangeCurrentDatabase (&previousDatabase);
        }
    });
    if (databaseErr != NoError) {
        return CreateFailedExecutionResult (databaseErr, "Failed to activate the floor plan database, which holds the ghost story settings.");
    }

    // The fields left out keep their value: the current settings are the baseline.
    API_GhostStoryType current = {};
    GSErrCode err = ACAPI_View_GetGhostStorySettings (&current);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the current ghost story settings.");
    }

    bool on = current.on;
    parameters.Get ("on", on);

    // A story choice in the input replaces the current one: the two flags not given are
    // cleared, so {"showBelow": true} alone switches from the story above to the one below.
    // Without a true flag in the input the flags not given keep their value.
    bool showOne = false;
    bool showAbove = false;
    bool showBelow = false;
    const bool hasShowOne = parameters.Get ("showOne", showOne);
    const bool hasShowAbove = parameters.Get ("showAbove", showAbove);
    const bool hasShowBelow = parameters.Get ("showBelow", showBelow);
    if (!showOne && !showAbove && !showBelow) {
        if (!hasShowOne) {
            showOne = current.showOne;
        }
        if (!hasShowAbove) {
            showAbove = current.showAbove;
        }
        if (!hasShowBelow) {
            showBelow = current.showBelow;
        }
    }
    if ((showOne ? 1 : 0) + (showAbove ? 1 : 0) + (showBelow ? 1 : 0) > 1) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "Only one of showOne, showAbove and showBelow can be true.");
    }

    Int32 storyIndex = current.storyInd;
    if (parameters.Get ("storyIndex", storyIndex)) {
        const Stories stories = GetStories ();
        if (stories.find (static_cast<short> (storyIndex)) == stories.end ()) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "storyIndex is not the index of a story of the project.");
        }
    }

    API_RGBColor ghostColor = current.ghostColor;
    GetColor (parameters, "ghostColor", ghostColor);

    GS::Array<GS::UniString> filterNames;
    const bool hasFilter = parameters.Get ("filter", filterNames);
    GS::Array<API_ElemTypeID> filterTypes;
    for (const GS::UniString& typeName : filterNames) {
        const API_ElemTypeID typeId = GetElementTypeFromNonLocalizedName (typeName);
        if (typeId == API_ZombieElemID) {
            return CreateFailedExecutionResult (APIERR_BADPARS, GS::UniString ("Unknown element type in filter: ") + typeName);
        }
        filterTypes.Push (typeId);
    }

    API_DatabaseInfo floorPlanDatabase = {};
    err = ACAPI_Database_GetCurrentDatabase (&floorPlanDatabase);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the floor plan database.");
    }

    API_GhostRecord ghostRecord = {};
    const bool hasRecord = ACAPI_View_GetGhostRecord (&floorPlanDatabase.databaseUnId, &ghostRecord) == NoError;
    if (!hasRecord) {
        // The floor plan has no ghost record yet (Trace & Reference was never used in it).
        // A new one: the active view is drawn in its own colors, fills are kept in both,
        // and the element filter starts from what the floor plan reports now. The reference
        // is drawn in place: no offset, no rotation, and scale 1 (the value-initialised 0
        // would draw it degenerate).
        ghostRecord = {};
        ghostRecord.parentDatabase = floorPlanDatabase.databaseUnId;
        ghostRecord.viewOriginalColor = true;
        ghostRecord.viewBackgroundFill = true;
        ghostRecord.ghostBackgroundFill = true;
        ghostRecord.ghostColor.f_alpha = 1.0;
        ghostRecord.scale = 1.0;
        for (Int32 typeId = 0; typeId <= API_LastElemType; ++typeId) {
            ghostRecord.filter[typeId] = current.filter[typeId];
        }
    }

    ghostRecord.activated = on;
    ghostRecord.show = on;
    // A story choice makes a story of the floor plan the reference, whatever the record
    // referred to before. Without one an existing record keeps its reference, which may be
    // another view (a section, an elevation, a worksheet): a color-only or on/off call must
    // not replace it. A new record has nothing to keep.
    if (!hasRecord || showOne || showAbove || showBelow) {
        ghostRecord.ghostDatabase = floorPlanDatabase.databaseUnId;
        ghostRecord.ghostDBType = floorPlanDatabase.typeID;
        if (showOne) {
            ghostRecord.ghostType = APIGhost_ShowOneFloor;
        } else if (showAbove) {
            ghostRecord.ghostType = APIGhost_ShowAboveFloor;
        } else if (showBelow) {
            ghostRecord.ghostType = APIGhost_ShowBelowFloor;
        } else {
            ghostRecord.ghostType = APIGhost_NoFloor;
        }
        ghostRecord.floor = static_cast<short> (storyIndex);
    }
    // The record's color is an API_RGBAColor: its alpha (the ghost's intensity) is kept,
    // since the settings only carry the RGB part.
    ghostRecord.ghostColor.f_red = ghostColor.f_red;
    ghostRecord.ghostColor.f_green = ghostColor.f_green;
    ghostRecord.ghostColor.f_blue = ghostColor.f_blue;
    if (hasFilter) {
        for (Int32 typeId = 0; typeId <= API_LastElemType; ++typeId) {
            ghostRecord.filter[typeId] = false;
        }
        for (const API_ElemTypeID typeId : filterTypes) {
            ghostRecord.filter[typeId] = true;
        }
    }

    err = ACAPI_CallUndoableCommand ("SetGhostStorySettingsCommand", [&]() -> GSErrCode {
        return hasRecord
            ? ACAPI_View_ChangeGhostRecord (&ghostRecord)
            : ACAPI_View_CreateGhostRecord (&ghostRecord);
    });
    if (err != NoError) {
        return CreateFailedExecutionResult (err, hasRecord
            ? "Failed to change the ghost record of the floor plan."
            : "Failed to create the ghost record of the floor plan.");
    }

    return CreateSuccessfulExecutionResult ();
}

// The Partial Structure Display of the current (front) window, as opposed to
// the one stored in a saved view (Get/SetViewSettings "structureDisplay").

#ifdef ServerMainVers_2700
static bool StringToStructureDisplay (const GS::UniString& str, API_StructureDisplay& structureDisplay)
{
    if      (str == "EntireStructure")  structureDisplay = API_EntireStructure;
    else if (str == "CoreOnly")         structureDisplay = API_CoreOnly;
    else if (str == "WithoutFinishes")  structureDisplay = API_WithoutFinishes;
    else if (str == "StructureOnly")    structureDisplay = API_StructureOnly;
    else                                return false;
    return true;
}
#endif

GetStructureDisplayCommand::GetStructureDisplayCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetStructureDisplayCommand::GetName () const
{
    return "GetStructureDisplay";
}

GS::Optional<GS::UniString> GetStructureDisplayCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "description": "The Partial Structure Display of the current window.",
        "properties": {
            "structureDisplay": {
                "$ref": "#/PartialStructureDisplay"
            },
            "is3D": {
                "type": "boolean",
                "description": "True when the setting belongs to the 3D window."
            }
        },
        "additionalProperties": false,
        "required": [
            "structureDisplay",
            "is3D"
        ]
    })";
}

GS::ObjectState GetStructureDisplayCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    API_UIStructureDisplay uiStructureDisplay = {};
    GSErrCode err = ACAPI_Navigator_GetStructureDisplay (&uiStructureDisplay);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the Partial Structure Display of the current window. The current window must be a floor plan, section, elevation, interior elevation, worksheet, detail or 3D window.");
    }

    return GS::ObjectState (
        "structureDisplay", StructureDisplayToString (uiStructureDisplay.structureDisplay),
        "is3D", uiStructureDisplay.is3D);
#else
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "Available from Archicad 27.");
#endif
}

SetStructureDisplayCommand::SetStructureDisplayCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String SetStructureDisplayCommand::GetName () const
{
    return "SetStructureDisplay";
}

GS::Optional<GS::UniString> SetStructureDisplayCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "structureDisplay": {
                "$ref": "#/PartialStructureDisplay"
            }
        },
        "additionalProperties": false,
        "required": [
            "structureDisplay"
        ]
    })";
}

GS::Optional<GS::UniString> SetStructureDisplayCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState SetStructureDisplayCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::UniString structureDisplayStr;
    API_StructureDisplay structureDisplay = API_EntireStructure;
    if (!parameters.Get ("structureDisplay", structureDisplayStr) || !StringToStructureDisplay (structureDisplayStr, structureDisplay)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "structureDisplay must be one of EntireStructure, CoreOnly, WithoutFinishes, StructureOnly.");
    }

    // Read the current setting first, so the owner database stays the one of the current window.
    API_UIStructureDisplay uiStructureDisplay = {};
    GSErrCode err = ACAPI_Navigator_GetStructureDisplay (&uiStructureDisplay);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the Partial Structure Display of the current window. The current window must be a floor plan, section, elevation, interior elevation, worksheet, detail or 3D window.");
    }

    uiStructureDisplay.structureDisplay = structureDisplay;
    err = ACAPI_Navigator_ChangeStructureDisplay (&uiStructureDisplay);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to change the Partial Structure Display of the current window.");
    }

    return CreateSuccessfulExecutionResult ();
#else
    (void) parameters;
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "Available from Archicad 27.");
#endif
}

GetView2DTransformationsCommand::GetView2DTransformationsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetView2DTransformationsCommand::GetName () const
{
    return "GetView2DTransformations";
}

GS::Optional<GS::UniString> GetView2DTransformationsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "navigatorItemIds": {
                "$ref": "#/NavigatorItemIds"
            },
            "databases": {
                 "$ref": "#/Databases"
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetView2DTransformationsCommand::GetRawResponseSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "transformations": {
            "type": "array",
            "items": {
                "$ref": "#/ViewTransformationsOrError"
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "transformations"
    ]
})";
}

static GS::ObjectState CreateViewTransformations (const API_Box& zoomBox, const API_Tranmat& tranmat)
{
    return GS::ObjectState (
        "zoom", GS::ObjectState (
            "xMin", zoomBox.xMin,
            "yMin", zoomBox.yMin,
            "xMax", zoomBox.xMax,
            "yMax", zoomBox.yMax),
        "rotation", GetRotationOfTranmat (tranmat));
}

template <typename ListProxyType>
static GSErrCode GetTransformationFromCurrentDatabase (ListProxyType& transformationsListProxy)
{
    API_Box     zoomBox = {};
    API_Tranmat tranmat = {};
    GSErrCode err = ACAPI_View_GetZoom (&zoomBox, &tranmat);
    if (err != NoError) {
        return err;
    }

    transformationsListProxy (CreateViewTransformations (zoomBox, tranmat));
    return err;
}

// The zoom and rotation a View Map view is saved with (#3487): what Archicad shows when the
// view is opened, which can differ from the current zoom of the view's database. Returns
// false when the item is not a view or the view does not save its zoom (then Archicad opens
// it with the database's current zoom and rotation).
static bool GetSavedTransformationOfView (const API_NavigatorItem& item, GS::ObjectState& transformation)
{
    API_NavigatorItem viewItem = item;
    viewItem.mapId = API_PublicViewMap;
    API_NavigatorView navigatorView = {};
    if (ACAPI_Navigator_GetNavigatorView (&viewItem, &navigatorView) != NoError) {
        return false;
    }
    const GS::OnExit freeView ([&navigatorView] () { FreeNavigatorView (navigatorView); });
    if (!navigatorView.saveZoom) {
        return false;
    }
    transformation = CreateViewTransformations (navigatorView.zoom, navigatorView.tr);
    return true;
}

GS::ObjectState GetView2DTransformationsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    const auto& transformations = response.AddList<GS::ObjectState> ("transformations");

    auto runForDatabaseIds = [&](const GS::Array<API_Guid>& databaseIds) -> GSErrCode {
        auto action = [&]() -> GSErrCode {
            return GetTransformationFromCurrentDatabase (transformations);
        };
        auto actionSuccess = [&]() -> void {};
        auto actionFailure = [&](GSErrCode err, const GS::UniString& errMsg) -> void {
            transformations (CreateErrorResponse (err, errMsg));
        };
        return ExecuteActionForEachDatabase (databaseIds, action, actionSuccess, actionFailure);
    };

    GS::Array<GS::ObjectState> navigatorItemIds;
    GS::Array<GS::ObjectState> databases;

    if (parameters.Get ("navigatorItemIds", navigatorItemIds)) {
        for (const GS::ObjectState& navItemOS : navigatorItemIds) {
            API_Guid navGuid = GetGuidFromNavigatorItemIdArrayItem (navItemOS);
            if (navGuid == APINULLGuid) {
                transformations (CreateErrorResponse (APIERR_BADPARS, "navigatorItemId is corrupt or missing"));
                continue;
            }
            API_NavigatorItem navigatorItem = {};
            if (GetNavigatorItemOfGuid (navGuid, navigatorItem) != NoError) {
                transformations (CreateErrorResponse (APIERR_BADPARS, "Failed to get navigator item"));
                continue;
            }
            GS::ObjectState savedTransformation;
            if (GetSavedTransformationOfView (navigatorItem, savedTransformation)) {
                transformations (savedTransformation);
                continue;
            }
            API_DatabaseInfo navDb = navigatorItem.db;
            GSErrCode dbErr = ACAPI_Window_GetDatabaseInfo (&navDb);
            if (dbErr != NoError) {
                transformations (CreateErrorResponse (dbErr, "Navigator item has no associated database"));
                continue;
            }
            const API_Guid dbGuid = DatabaseIdResolver::Instance ().GetIdOfDatabase (navDb);
            if (dbGuid == APINULLGuid) {
                transformations (CreateErrorResponse (APIERR_BADPARS, "Could not resolve database id for navigator item"));
                continue;
            }
            // One database at a time, so the answers stay in the order of the items.
            GSErrCode err = runForDatabaseIds (GS::Array<API_Guid> { dbGuid });
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to switch database.");
            }
        }
    } else if (parameters.Get ("databases", databases)) {
        const GS::Array<API_Guid> databaseIds = databases.Transform<API_Guid> (GetGuidFromDatabaseArrayItem);
        GSErrCode err = runForDatabaseIds (databaseIds);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to retrieve the starting database or to switch back to it after execution.");
        }
    } else {
        GetTransformationFromCurrentDatabase (transformations);
    }

    return response;
}

SetViewRotationCommand::SetViewRotationCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String SetViewRotationCommand::GetName () const
{
    return "SetViewRotation";
}

GS::Optional<GS::UniString> SetViewRotationCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "navigatorItemIdsWithRotation": {
                "type": "array",
                "items": {
                    "type": "object",
                    "properties": {
                        "navigatorItemId": {
                            "$ref": "#/NavigatorItemId"
                        },
                        "rotation": {
                            "type": "number",
                            "description": "View rotation angle in radians."
                        }
                    },
                    "additionalProperties": false,
                    "required": ["navigatorItemId", "rotation"]
                }
            }
        },
        "additionalProperties": false,
        "required": ["navigatorItemIdsWithRotation"]
    })";
}

GS::Optional<GS::UniString> SetViewRotationCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": ["executionResults"]
    })";
}

GS::ObjectState SetViewRotationCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> itemsWithRotation;
    parameters.Get ("navigatorItemIdsWithRotation", itemsWithRotation);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    for (const GS::ObjectState& item : itemsWithRotation) {
        double rotation = 0.0;
        if (!item.Get ("rotation", rotation)) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "rotation is missing"));
            continue;
        }

        API_Guid navGuid = GetGuidFromNavigatorItemIdArrayItem (item);
        if (navGuid == APINULLGuid) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "navigatorItemId is corrupt or missing"));
            continue;
        }

        API_NavigatorItem navigatorItem = {};
        GSErrCode err = GetNavigatorItemOfGuid (navGuid, navigatorItem);
        if (err != NoError) {
            executionResults (CreateFailedExecutionResult (err, "Failed to get navigator item"));
            continue;
        }
        navigatorItem.mapId = API_PublicViewMap;

        API_NavigatorView navigatorView = {};
        err = ACAPI_Navigator_GetNavigatorView (&navigatorItem, &navigatorView);
        if (err != NoError) {
            executionResults (CreateFailedExecutionResult (err, "Failed to get navigator view"));
            continue;
        }
        const GS::OnExit freeView ([&navigatorView] () { FreeNavigatorView (navigatorView); });

        // Archicad only keeps and applies tr (rotation) when the view stores its zoom.
        StoreZoomForTransformation (navigatorItem, navigatorView);

        const double c = cos (rotation);
        const double s = sin (rotation);
        navigatorView.tr.tmx[0]  = c;   navigatorView.tr.tmx[1]  = -s;  navigatorView.tr.tmx[2]  = 0.0;
        navigatorView.tr.tmx[4]  = s;   navigatorView.tr.tmx[5]  =  c;  navigatorView.tr.tmx[6]  = 0.0;
        navigatorView.tr.tmx[8]  = 0.0; navigatorView.tr.tmx[9]  = 0.0; navigatorView.tr.tmx[10] = 1.0;
        navigatorView.tr.tmx[11] = 0.0;

        err = ACAPI_Navigator_ChangeNavigatorView (&navigatorItem, &navigatorView);
        if (err != NoError) {
            executionResults (CreateFailedExecutionResult (err, "Failed to change navigator view rotation"));
            continue;
        }

        executionResults (CreateSuccessfulExecutionResult ());
    }

    return response;
}

FitInWindowCommand::FitInWindowCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String FitInWindowCommand::GetName () const
{
    return "FitInWindow";
}

GS::Optional<GS::UniString> FitInWindowCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> FitInWindowCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState FitInWindowCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    GSErrCode err = NoError;

    if (parameters.Get ("elements", elements) && !elements.IsEmpty ()) {
        const GS::Array<API_Guid> elemIds = elements.Transform<API_Guid> (GetGuidFromElementsArrayItem);
        err = ACAPI_View_ZoomToElements (&elemIds);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Failed to zoom to elements.");
        }
    } else {
        err = ACAPI_View_Zoom ();
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Failed to fit in window. There might be no project open.");
        }
    }

    return CreateSuccessfulExecutionResult ();
}

ZoomToElementsCommand::ZoomToElementsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ZoomToElementsCommand::GetName () const
{
    return "ZoomToElements";
}

GS::Optional<GS::UniString> ZoomToElementsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "$ref": "#/Elements"
            },
            "keepSelection": {
                "type": "boolean",
                "description": "Restore the selection the window had before the command (default). With false the given elements stay selected."
            }
        },
        "additionalProperties": false,
        "required": [
            "elements"
        ]
    })";
}

GS::Optional<GS::UniString> ZoomToElementsCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

// The selection of the current window as neigs; an empty array when nothing is selected.
static GSErrCode GetSelectedNeigs (GS::Array<API_Neig>& selectedNeigs)
{
    selectedNeigs.Clear ();

    API_SelectionInfo selectionInfo = {};
    GSErrCode err = ACAPI_Selection_Get (&selectionInfo, &selectedNeigs, false);
    BMKillHandle ((GSHandle*) &selectionInfo.marquee.coords);

    if (err == APIERR_NOSEL || selectionInfo.typeID == API_SelEmpty) {
        selectedNeigs.Clear ();
        return NoError;
    }

    return err;
}

GS::ObjectState ZoomToElementsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> elements;
    parameters.Get ("elements", elements);
    if (elements.IsEmpty ()) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "No elements were given.");
    }

    bool keepSelection = true;
    parameters.Get ("keepSelection", keepSelection);

    // APIDo_ZoomToSelectedID is documented to zoom to the selection "even in 3D", unlike
    // the element list of ACAPI_View_ZoomToElements (FitInWindow): the given elements are
    // selected, the window zooms to the selection, then the previous selection is restored.
    GS::Array<API_Neig> previousSelection;
    GSErrCode err = GetSelectedNeigs (previousSelection);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to retrieve the current selection.");
    }

    if (!previousSelection.IsEmpty ()) {
        err = ACAPI_Selection_Select (previousSelection, false);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Failed to clear the current selection.");
        }
    }

    const auto restorePreviousSelection = [&] (const GS::Array<API_Neig>& selectionToRemove) -> GSErrCode {
        if (!selectionToRemove.IsEmpty ()) {
            const GSErrCode removeErr = ACAPI_Selection_Select (selectionToRemove, false);
            if (removeErr != NoError) {
                return removeErr;
            }
        }
        if (previousSelection.IsEmpty ()) {
            return NoError;
        }
        return ACAPI_Selection_Select (previousSelection, true);
    };

    // Elements that cannot be selected in the current window (on another story, on a
    // hidden layer, ...) are skipped; the selection is read back to see what is left.
    for (const GS::ObjectState& element : elements) {
        ACAPI_Selection_Select ({ API_Neig (GetGuidFromElementsArrayItem (element)) }, true);
    }

    GS::Array<API_Neig> zoomSelection;
    err = GetSelectedNeigs (zoomSelection);
    if (err == NoError && zoomSelection.IsEmpty ()) {
        err = APIERR_NOSEL;
    }
    if (err != NoError) {
        restorePreviousSelection (zoomSelection);
        return CreateFailedExecutionResult (err, "None of the given elements could be selected in the current window. They may be on another story, on a hidden layer or not shown in this window.");
    }

    err = ACAPI_View_ZoomToSelected ();
    if (err != NoError) {
        if (keepSelection) {
            restorePreviousSelection (zoomSelection);
        }
        return CreateFailedExecutionResult (err, "Failed to zoom to the elements.");
    }

    if (keepSelection) {
        err = restorePreviousSelection (zoomSelection);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Zoomed to the elements, but failed to restore the previous selection.");
        }
    }

    return CreateSuccessfulExecutionResult ();
}

SetZoomCommand::SetZoomCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String SetZoomCommand::GetName () const
{
    return "SetZoom";
}

GS::Optional<GS::UniString> SetZoomCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "zoomBox": {
                "$ref": "#/Zoom",
                "description": "The area to zoom the current 2D window to, in model coordinates (meters). The window keeps its aspect ratio, so the shown area may be larger than the box. The rotation of the window is kept as it is; in a rotated window the whole box is shown, so the shown area is larger than the box."
            }
        },
        "additionalProperties": false,
        "required": [
            "zoomBox"
        ]
    })";
}

GS::Optional<GS::UniString> SetZoomCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

static bool IsUnrotatedWindowTransformation (const API_Tranmat& tranmat)
{
    const double eps = 1e-9;
    return std::abs (tranmat.tmx[0] - 1.0) < eps && std::abs (tranmat.tmx[1]) < eps &&
           std::abs (tranmat.tmx[4]) < eps && std::abs (tranmat.tmx[5] - 1.0) < eps;
}

static API_Box GetZoomBoxInWindowFrame (const API_Box& modelBox, const API_Tranmat& tranmat)
{
    if (IsUnrotatedWindowTransformation (tranmat)) {
        return modelBox;
    }

    const double cornerX[4] = { modelBox.xMin, modelBox.xMax, modelBox.xMax, modelBox.xMin };
    const double cornerY[4] = { modelBox.yMin, modelBox.yMin, modelBox.yMax, modelBox.yMax };

    API_Box frameBox = {};
    for (UInt32 i = 0; i < 4; ++i) {
        const double x = tranmat.tmx[0] * cornerX[i] + tranmat.tmx[1] * cornerY[i] + tranmat.tmx[3];
        const double y = tranmat.tmx[4] * cornerX[i] + tranmat.tmx[5] * cornerY[i] + tranmat.tmx[7];
        if (i == 0) {
            frameBox.xMin = frameBox.xMax = x;
            frameBox.yMin = frameBox.yMax = y;
        } else {
            frameBox.xMin = GS::Min (frameBox.xMin, x);
            frameBox.xMax = GS::Max (frameBox.xMax, x);
            frameBox.yMin = GS::Min (frameBox.yMin, y);
            frameBox.yMax = GS::Max (frameBox.yMax, y);
        }
    }
    return frameBox;
}

GS::ObjectState SetZoomCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    API_Box zoomBox = {};
    const GS::ObjectState* zoomBoxOS = parameters.Get ("zoomBox");
    if (zoomBoxOS == nullptr ||
        !zoomBoxOS->Get ("xMin", zoomBox.xMin) ||
        !zoomBoxOS->Get ("yMin", zoomBox.yMin) ||
        !zoomBoxOS->Get ("xMax", zoomBox.xMax) ||
        !zoomBoxOS->Get ("yMax", zoomBox.yMax)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "Invalid zoomBox parameter.");
    }
    if (zoomBox.xMin >= zoomBox.xMax || zoomBox.yMin >= zoomBox.yMax) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "The zoomBox must have xMin < xMax and yMin < yMax.");
    }

    API_WindowInfo currentWindow = {};
    GSErrCode err = ACAPI_Window_GetCurrentWindow (&currentWindow);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the current window.");
    }
    if (currentWindow.typeID == APIWind_3DModelID) {
        return CreateFailedExecutionResult (APIERR_BADDATABASE, "The current window is the 3D window; SetZoom works only in 2D windows.");
    }

    // Without a transformation matrix ACAPI_View_SetZoom resets the rotation of the
    // window (for example of a rotated floor plan) to zero, so the current one is
    // read and passed back to keep the rotation as it is (issue #1692).
    API_Box     currentZoomBox = {};
    API_Tranmat currentTranmat = {};
    err = ACAPI_View_GetZoom (&currentZoomBox, &currentTranmat);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the current zoom and rotation of the current window.");
    }

    // ACAPI_View_SetZoom takes the box in the window's own frame, which on a rotated
    // window is the model rotated by the window's transformation (the same frame
    // ACAPI_View_GetZoom reports the box in), not in model coordinates (issue #2846).
    // So the four corners of the model box are transformed into that frame and
    // their bounding box is set, which shows the whole model box. An unrotated
    // window is left as before, its frame is the model's.
    API_Box windowFrameBox = GetZoomBoxInWindowFrame (zoomBox, currentTranmat);
    err = ACAPI_View_SetZoom (&windowFrameBox, &currentTranmat);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to set the zoom of the current window.");
    }

    return CreateSuccessfulExecutionResult ();
}

ResetZoomCommand::ResetZoomCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ResetZoomCommand::GetName () const
{
    return "ResetZoom";
}

GS::Optional<GS::UniString> ResetZoomCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "numberOfStepsBack": {
                "type": "integer",
                "description": "The number of steps to go back in the zoom history of the current window, like Archicad's Zoom Back. The default is 1.",
                "minimum": 1,
                "maximum": 32767
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> ResetZoomCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState ResetZoomCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    Int32 numberOfStepsBack = 1;
    parameters.Get ("numberOfStepsBack", numberOfStepsBack);
    if (numberOfStepsBack < 1 || numberOfStepsBack > 32767) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "numberOfStepsBack must be between 1 and 32767.");
    }

    short numOfStepsBack = static_cast<short> (numberOfStepsBack);
    const GSErrCode err = ACAPI_View_ResetZoom (&numOfStepsBack);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to step back in the zoom history of the current window. The history might be shorter than the requested number of steps, or the current window has no zoom history.");
    }

    return CreateSuccessfulExecutionResult ();
}

CloneProjectMapItemToViewMapCommand::CloneProjectMapItemToViewMapCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String CloneProjectMapItemToViewMapCommand::GetName () const
{
    return "CloneProjectMapItemToViewMap";
}

GS::Optional<GS::UniString> CloneProjectMapItemToViewMapCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "viewsData": {
                "type": "array",
                "description": "Array of Project Map items to clone to the View Map: viewpoints, which give views, or folders, which give clone folders.",
                "items": { "$ref": "#/ViewCloneData" }
            }
        },
        "additionalProperties": false,
        "required": ["viewsData"]
    })";
}

GS::Optional<GS::UniString> CloneProjectMapItemToViewMapCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "navigatorItems": {
                "type": "array",
                "items": {
                    "$ref": "#/NavigatorItemIdOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": ["navigatorItems"]
    })";
}

// Shared by CloneProjectMapItemToViewMapCommand and CreateViewsInViewMapCommand: a caller
// can also reach the undeletable-orphan state (#658) by passing the View Map root's own
// guid as parentNavigatorItemId explicitly - e.g. one read back from GetNavigatorItemTree,
// whose root item IS the View Map root. Requiring the field non-empty only closes the
// omission path; this closes the explicit one too.
static bool IsViewMapRootGuid (const API_Guid& guid)
{
    API_NavigatorSet viewMapSet = {};
    viewMapSet.mapId = API_PublicViewMap;
    Int32 idx = 0;
    return ACAPI_Navigator_GetNavigatorSet (&viewMapSet, &idx) == NoError && guid == viewMapSet.rootGuid;
}

// The hidden root of the Project Map (the rootGuid of its API_NavigatorSet, an
// API_FolderNavItem above the project item) is no viewpoint and no group:
// ACAPI_Navigator_CloneProjectMapItemToViewMap clones it into the View Map as one item
// holding the whole Project Map, and Archicad 30 (build 3001) quit after such a clone.
// Shared by CloneProjectMapItemToViewMapCommand and CreateViewsInViewMapCommand.
static bool IsProjectMapRootGuid (const API_Guid& guid)
{
    API_NavigatorSet projectMapSet = {};
    projectMapSet.mapId = API_ProjectMap;
    Int32 idx = 0;
    return ACAPI_Navigator_GetNavigatorSet (&projectMapSet, &idx) == NoError && guid == projectMapSet.rootGuid;
}

GS::ObjectState CloneProjectMapItemToViewMapCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> viewsData;
    parameters.Get ("viewsData", viewsData);

    GS::ObjectState response;
    const auto& navigatorItems = response.AddList<GS::ObjectState> ("navigatorItems");

    for (const GS::ObjectState& item : viewsData) {
        const GS::ObjectState* navigatorItemIdOS = item.Get ("navigatorItemId");
        if (navigatorItemIdOS == nullptr) {
            navigatorItems (CreateErrorResponse (APIERR_BADPARS, "navigatorItemId is missing."));
            continue;
        }

        API_Guid sourceGuid = GetGuidFromObjectState (*navigatorItemIdOS);
        if (sourceGuid == APINULLGuid) {
            navigatorItems (CreateErrorResponse (APIERR_BADPARS, "navigatorItemId is corrupt or missing."));
            continue;
        }

        const GS::ObjectState* parentOS = item.Get ("parentNavigatorItemId");
        if (parentOS == nullptr) {
            navigatorItems (CreateErrorResponse (APIERR_BADPARS, "parentNavigatorItemId is missing. Cloning to the View Map root is refused because Archicad's API leaves such a clone impossible to delete or move afterwards - target a real View Map folder instead."));
            continue;
        }

        API_Guid parentGuid = GetGuidFromObjectState (*parentOS);
        if (parentGuid == APINULLGuid) {
            navigatorItems (CreateErrorResponse (APIERR_BADPARS, "parentNavigatorItemId is corrupt or missing."));
            continue;
        }
        if (IsViewMapRootGuid (parentGuid)) {
            navigatorItems (CreateErrorResponse (APIERR_BADPARS, "parentNavigatorItemId is the View Map root itself. Cloning directly onto it is refused because Archicad's API leaves such a clone impossible to delete or move afterwards - target a real folder instead."));
            continue;
        }

        if (IsProjectMapRootGuid (sourceGuid)) {
            navigatorItems (CreateErrorResponse (APIERR_BADPARS, "navigatorItemId is the hidden root of the Project Map. Cloning it is refused: it would put the whole Project Map into the View Map as one item, which has no use, and Archicad 30 quit after such a clone. Clone a group of the Project Map (stories, sections, ...), a folder or a viewpoint instead."));
            continue;
        }

        API_Guid createdGuid = APINULLGuid;
        const GSErrCode err = ACAPI_Navigator_CloneProjectMapItemToViewMap (&sourceGuid, &parentGuid, &createdGuid);
        if (err != NoError) {
            navigatorItems (CreateErrorResponse (err, "Failed to clone navigator item to view map."));
            continue;
        }

        navigatorItems (CreateIdObjectState ("navigatorItemId", createdGuid));
    }

    return response;
}

CreateViewsInViewMapCommand::CreateViewsInViewMapCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String CreateViewsInViewMapCommand::GetName () const
{
    return "CreateViewsInViewMap";
}

GS::Optional<GS::UniString> CreateViewsInViewMapCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "viewsData": {
                "type": "array",
                "description": "Array of views to create as independent (non-clone) items in the View Map.",
                "items": { "$ref": "#/ViewCreationData" }
            }
        },
        "additionalProperties": false,
        "required": ["viewsData"]
    })";
}

GS::Optional<GS::UniString> CreateViewsInViewMapCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "navigatorItems": {
                "type": "array",
                "items": {
                    "$ref": "#/NavigatorItemIdOrError"
                }
            }
        },
        "additionalProperties": false,
        "required": ["navigatorItems"]
    })";
}

GS::ObjectState CreateViewsInViewMapCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> viewsData;
    parameters.Get ("viewsData", viewsData);

    GS::ObjectState response;
    const auto& navigatorItems = response.AddList<GS::ObjectState> ("navigatorItems");

    for (const GS::ObjectState& item : viewsData) {
        const GS::ObjectState* navigatorItemIdOS = item.Get ("navigatorItemId");
        if (navigatorItemIdOS == nullptr) {
            navigatorItems (CreateErrorResponse (APIERR_BADPARS, "navigatorItemId is missing."));
            continue;
        }

        API_Guid sourceGuid = GetGuidFromObjectState (*navigatorItemIdOS);
        if (sourceGuid == APINULLGuid) {
            navigatorItems (CreateErrorResponse (APIERR_BADPARS, "navigatorItemId is corrupt or missing."));
            continue;
        }

        const GS::ObjectState* parentOS = item.Get ("parentNavigatorItemId");
        if (parentOS == nullptr) {
            navigatorItems (CreateErrorResponse (APIERR_BADPARS, "parentNavigatorItemId is missing. Creating the view directly at the View Map root is refused because it becomes impossible to delete or move afterwards - target a real View Map folder instead."));
            continue;
        }

        API_Guid parentGuid = GetGuidFromObjectState (*parentOS);
        if (parentGuid == APINULLGuid) {
            navigatorItems (CreateErrorResponse (APIERR_BADPARS, "parentNavigatorItemId is corrupt or missing."));
            continue;
        }
        if (IsViewMapRootGuid (parentGuid)) {
            navigatorItems (CreateErrorResponse (APIERR_BADPARS, "parentNavigatorItemId is the View Map root itself. Creating a view directly at it is refused because it becomes impossible to delete or move afterwards - target a real folder instead."));
            continue;
        }

        // A View Map view cannot be cloned to the View Map (#1656): clone the
        // Project Map item behind it instead, and copy the view's own settings
        // onto the new view afterwards. Project Map items have no source.
        API_NavigatorItem sourceView = {};
        bool sourceIsView = false;
        if (GetNavigatorItemOfGuid (sourceGuid, sourceView) == NoError &&
            sourceView.sourceGuid != APINULLGuid) {
            sourceIsView = true;
            sourceGuid   = sourceView.sourceGuid;
        }

        if (IsProjectMapRootGuid (sourceGuid)) {
            navigatorItems (CreateErrorResponse (APIERR_BADPARS, "navigatorItemId is the hidden root of the Project Map. Cloning it is refused: it would put the whole Project Map into the View Map as one item, which has no use, and Archicad 30 quit after such a clone. Clone a group of the Project Map (stories, sections, ...), a folder or a viewpoint instead."));
            continue;
        }

        // Step 1: clone from Project Map (only reliable way to create a
        // floor-plan View Map item)
        API_Guid createdGuid = APINULLGuid;
        GSErrCode err = ACAPI_Navigator_CloneProjectMapItemToViewMap (&sourceGuid, &parentGuid, &createdGuid);
        if (err != NoError) {
            navigatorItems (CreateErrorResponse (err, sourceIsView
                ? "Failed to clone the Project Map item behind the source view to view map."
                : "Failed to clone navigator item to view map."));
            continue;
        }

        // Step 2: read the newly created navigator item
        API_NavigatorItem createdItem = {};
        err = ACAPI_Navigator_GetNavigatorItem (&createdGuid, &createdItem);
        if (err != NoError) {
            navigatorItems (CreateErrorResponse (err, "Failed to read created navigator item."));
            continue;
        }

        // Step 3: make it independent (break the link to the Project Map) and
        // apply optional custom name
        createdItem.mapId         = API_PublicViewMap;
        createdItem.isIndependent = true;

        // A source view's name and ID default to the view's, not to those of
        // the Project Map item it was created from.
        if (sourceIsView) {
            GS::ucscpy (createdItem.uName, sourceView.uName);
            createdItem.customName = sourceView.customName;
            CHTruncate (sourceView.uiId, createdItem.uiId, GS::ArraySize (createdItem.uiId));
            createdItem.customUiId = sourceView.customUiId;
        }

        GS::UniString newName;
        if (item.Get ("name", newName) && !newName.IsEmpty ()) {
            GS::ucscpy (createdItem.uName, newName.ToUStr ());
            createdItem.customName = true;
        }

        ACAPI_Navigator_ChangeNavigatorItem (&createdItem);

        // Step 4: give a view copied from a View Map view that view's settings
        // (layer combination, scale, model view options, zoom, ...) instead of
        // the Project Map item's defaults.
        if (sourceIsView) {
            sourceView.mapId = API_PublicViewMap;
            API_NavigatorView sourceViewSettings = {};
            err = ACAPI_Navigator_GetNavigatorView (&sourceView, &sourceViewSettings);
            if (err == NoError) {
                err = ACAPI_Navigator_ChangeNavigatorView (&createdItem, &sourceViewSettings);
            }
            FreeNavigatorView (sourceViewSettings);
            if (err != NoError) {
                // Do not leave a view with the wrong settings behind that the
                // caller never gets the id of.
                bool silentMode = true;
                ACAPI_Navigator_DeleteNavigatorView (&createdGuid, &silentMode);
                navigatorItems (CreateErrorResponse (err, "Failed to copy the view settings of the source view onto the new view."));
                continue;
            }
        }

        navigatorItems (CreateIdObjectState ("navigatorItemId", createdGuid));
    }

    return response;
}

CreateViewMapFolderCommand::CreateViewMapFolderCommand () :
    CommandBase (CommonSchema::NotUsed)
{}

GS::String CreateViewMapFolderCommand::GetName () const
{
    return "CreateViewMapFolder";
}

GS::Optional<GS::UniString> CreateViewMapFolderCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "folderName": {
                "type": "string",
                "description": "Name of the new folder to create in the View Map."
            },
            "parentNavigatorItemId": {
                "$ref": "#/NavigatorItemId",
                "description": "Navigator item ID of the parent View Map folder. Optional; defaults to the View Map root."
            }
        },
        "additionalProperties": false,
        "required": ["folderName"]
    })";
}

GS::Optional<GS::UniString> CreateViewMapFolderCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "navigatorItemId": {
                "$ref": "#/NavigatorItemId"
            }
        },
        "additionalProperties": false,
        "required": ["navigatorItemId"]
    })";
}

GS::ObjectState CreateViewMapFolderCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString folderName;
    if (!parameters.Get ("folderName", folderName) || folderName.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "folderName is required and must not be empty.");
    }

    GS::Guid  parentGuidStorage;
    GS::Guid* parentGuidPtr = nullptr;

    const GS::ObjectState* parentOS = parameters.Get ("parentNavigatorItemId");
    if (parentOS != nullptr) {
        parentGuidStorage = APIGuid2GSGuid (GetGuidFromObjectState (*parentOS));
        parentGuidPtr     = &parentGuidStorage;
    }
    // If no parent specified, pass nullptr → folder is created at the View Map root.

    API_NavigatorItem folderItem = {};
    folderItem.itemType   = API_FolderNavItem;
    folderItem.mapId      = API_PublicViewMap;
    folderItem.customName = true;
    GS::ucscpy (folderItem.uName, folderName.ToUStr ());

    const GSErrCode err = ACAPI_Navigator_NewNavigatorView (&folderItem, nullptr, parentGuidPtr, nullptr);
    if (err != NoError) {
        return CreateErrorResponse (err, GS::UniString::Printf ("Failed to create View Map folder (code %d).", (int) err));
    }

    GS::ObjectState response;
    response.Add ("navigatorItemId", CreateGuidObjectState (folderItem.guid));
    return response;
}

// ACAPI_Navigator_GetNavigatorItem does not tell which navigator map an item is in, and
// ACAPI_Navigator_GetNavigatorChildrenItems needs it, so the children of parentGuid are
// looked up in every map and the map whose children contain childGuid is returned.
static bool GetChildrenContaining (const API_Guid& parentGuid, const API_Guid& childGuid, API_NavigatorMapID& mapId, GS::Array<API_Guid>& childGuids)
{
    API_NavigatorItem parentItem = {};
    if (GetNavigatorItemOfGuid (parentGuid, parentItem) != NoError) {
        return false;
    }

    for (const API_NavigatorMapID candidateMapId : { API_PublicViewMap, API_LayoutMap, API_PublisherSets, API_ProjectMap }) {
        parentItem.mapId = candidateMapId;
        GS::Array<API_NavigatorItem> children;
        if (ACAPI_Navigator_GetNavigatorChildrenItems (&parentItem, &children) != NoError) {
            continue;
        }
        GS::Array<API_Guid> guids;
        for (const API_NavigatorItem& child : children) {
            guids.Push (child.guid);
        }
        if (guids.Contains (childGuid)) {
            mapId      = candidateMapId;
            childGuids = guids;
            return true;
        }
    }
    return false;
}

static bool FindNavigatorItemParent (API_NavigatorItem item, API_NavigatorMapID mapId, const API_Guid& targetGuid, API_Guid& parentGuid)
{
    item.mapId = mapId;
    GS::Array<API_NavigatorItem> children;
    if (ACAPI_Navigator_GetNavigatorChildrenItems (&item, &children) != NoError) {
        return false;
    }
    for (const API_NavigatorItem& child : children) {
        if (child.guid == targetGuid) {
            parentGuid = item.guid;
            return true;
        }
        if (FindNavigatorItemParent (child, mapId, targetGuid, parentGuid)) {
            return true;
        }
    }
    return false;
}

// Archicad leaves an item in place when it is moved to the parent it is already in, but
// an item moved in from another parent is placed where asked. So a folder to park the
// item in for a moment is needed: the parent of parentGuid, or when parentGuid is the
// root of its map, a folder in it other than the item itself.
static bool FindTemporaryParent (const API_Guid& parentGuid, const API_Guid& itemGuid, API_NavigatorMapID mapId, API_Guid& temporaryParentGuid)
{
    // A project has one set of each map, except the publisher sets
    Int32 numberOfSets = 1;
    if (mapId == API_PublisherSets) {
        ACAPI_Navigator_GetNavigatorSetNum (&numberOfSets);
    }
    GS::Array<API_Guid> rootGuids;
    for (Int32 ii = 0; ii < numberOfSets; ++ii) {
        API_NavigatorSet navSet = {};
        navSet.mapId = mapId;
        if (ACAPI_Navigator_GetNavigatorSet (&navSet, &ii) == NoError) {
            rootGuids.Push (navSet.rootGuid);
        }
    }

    for (const API_Guid& rootGuid : rootGuids) {
        API_NavigatorItem rootItem = {};
        if (ACAPI_Navigator_GetNavigatorItem (&rootGuid, &rootItem) != NoError) {
            continue;
        }
        if (rootGuid != parentGuid) {
            if (FindNavigatorItemParent (rootItem, mapId, parentGuid, temporaryParentGuid)) {
                return true;
            }
            continue;
        }
        rootItem.mapId = mapId;
        GS::Array<API_NavigatorItem> children;
        if (ACAPI_Navigator_GetNavigatorChildrenItems (&rootItem, &children) != NoError) {
            return false;
        }
        for (const API_NavigatorItem& child : children) {
            if (child.guid != itemGuid && (child.itemType == API_FolderNavItem || child.itemType == API_SubSetNavItem)) {
                temporaryParentGuid = child.guid;
                return true;
            }
        }
        return false;
    }
    return false;
}

static bool IsAtRequestedPosition (const GS::Array<API_Guid>& childGuids, const API_Guid& itemGuid, const API_Guid* previousGuid)
{
    const UIndex itemIndex = childGuids.FindFirst (itemGuid);
    if (itemIndex == MaxUIndex) {
        return false;
    }
    if (previousGuid == nullptr) {
        return true;
    }
    const UIndex previousIndex = childGuids.FindFirst (*previousGuid);
    return previousIndex != MaxUIndex && previousIndex + 1 == itemIndex;
}

MoveNavigatorItemCommand::MoveNavigatorItemCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String MoveNavigatorItemCommand::GetName () const
{
    return "MoveNavigatorItem";
}

GS::Optional<GS::UniString> MoveNavigatorItemCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "navigatorItemIdToMove": { "$ref": "#/NavigatorItemId" },
            "parentNavigatorItemId": {
                "$ref": "#/NavigatorItemId",
                "description": "The new parent of the item. It can be the item's current parent, to change the order of the items in it. The View Map root (navigatorItemTree.navigatorItemId of GetNavigatorItemTree, the hidden item above the project folder at the top of the View Map) is refused for an item that is in a folder, because Archicad leaves an item moved from a folder onto it (a view, a clone folder or a folder) impossible to move or delete afterwards. Move items into the project folder or another folder instead."
            },
            "previousNavigatorItemId": {
                "$ref": "#/NavigatorItemId",
                "description": "Optional child of parentNavigatorItemId that the item is placed right after. Without it an item moved within its own parent goes to the end of it."
            }
        },
        "additionalProperties": false,
        "required": ["navigatorItemIdToMove", "parentNavigatorItemId"]
    })";
}

GS::Optional<GS::UniString> MoveNavigatorItemCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState MoveNavigatorItemCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    const GS::ObjectState* itemToMoveOS = parameters.Get ("navigatorItemIdToMove");
    const GS::ObjectState* parentOS     = parameters.Get ("parentNavigatorItemId");

    if (itemToMoveOS == nullptr || parentOS == nullptr) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "navigatorItemIdToMove and parentNavigatorItemId are required.");
    }

    const API_Guid sourceApiGuid = GetGuidFromObjectState (*itemToMoveOS);
    const API_Guid parentApiGuid = GetGuidFromObjectState (*parentOS);
    const GS::Guid sourceGuid    = APIGuid2GSGuid (sourceApiGuid);
    const GS::Guid parentGuid    = APIGuid2GSGuid (parentApiGuid);

    const GS::ObjectState* prevOS = parameters.Get ("previousNavigatorItemId");
    API_Guid  prevApiGuid = APINULLGuid;
    GS::Guid  prevGuidStorage;
    GS::Guid* prevGuidPtr = nullptr;
    if (prevOS != nullptr) {
        prevApiGuid     = GetGuidFromObjectState (*prevOS);
        prevGuidStorage = APIGuid2GSGuid (prevApiGuid);
        prevGuidPtr     = &prevGuidStorage;
        if (prevApiGuid == sourceApiGuid) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "previousNavigatorItemId cannot be the item to move.");
        }
    }
    const API_Guid* prevApiGuidPtr = prevOS != nullptr ? &prevApiGuid : nullptr;

    API_NavigatorMapID  mapId = API_PublicViewMap;
    GS::Array<API_Guid> childGuidsBefore;
    const bool alreadyInParent = GetChildrenContaining (parentApiGuid, sourceApiGuid, mapId, childGuidsBefore);

    // The View Map root (the rootGuid of the View Map set, the hidden item above the
    // project folder the Navigator shows at the top) holds only that project folder.
    // Archicad moves an item from a folder onto it and answers NoError, but the item is
    // then stuck there: ACAPI_Navigator_SetNavigatorItemPosition fails for it and
    // ACAPI_Navigator_DeleteNavigatorView refuses it, by API and by hand. Checked on
    // Archicad 27 and 30 with a clone folder of the stories group and a folder, and on
    // Archicad 27 with a view too. It is the state of #658, reached by a move instead of a
    // creation. An item already on the root can still be reordered there.
    if (!alreadyInParent && IsViewMapRootGuid (parentApiGuid)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "parentNavigatorItemId is the View Map root, the hidden item above the project folder. Archicad leaves an item moved from a folder onto it impossible to move or delete afterwards, so it is not moved. Move it into the project folder or another View Map folder instead.");
    }

    // Without previousNavigatorItemId an item moved within its own parent goes to the end of
    // it. Archicad leaves it in place, and the move out to a temporary parent and back in
    // puts it first, not last (checked on Archicad 27 and 30), so the end is asked for as
    // "after the current last child". The read-back then checks that position too, instead
    // of only that the item is in the parent. An item that is already last is left alone:
    // moving it anyway took it off the end.
    if (prevOS == nullptr && alreadyInParent && !childGuidsBefore.IsEmpty ()) {
        if (childGuidsBefore.GetLast () == sourceApiGuid) {
            return CreateSuccessfulExecutionResult ();
        }
        prevApiGuid     = childGuidsBefore.GetLast ();
        prevGuidStorage = APIGuid2GSGuid (prevApiGuid);
        prevGuidPtr     = &prevGuidStorage;
        prevApiGuidPtr  = &prevApiGuid;
    }

    // Checked before anything is moved, so that a wrong previousNavigatorItemId does not
    // leave the item in another folder
    if (prevApiGuidPtr != nullptr) {
        API_NavigatorMapID  prevMapId = API_PublicViewMap;
        GS::Array<API_Guid> prevSiblingGuids;
        const bool prevInParent = alreadyInParent ?
            childGuidsBefore.Contains (prevApiGuid) :
            GetChildrenContaining (parentApiGuid, prevApiGuid, prevMapId, prevSiblingGuids);
        if (!prevInParent) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "previousNavigatorItemId must be a child of parentNavigatorItemId.");
        }
    }

    GSErrCode     err = NoError;
    GS::UniString errorMessage;
    ACAPI_CallUndoableCommand ("MoveNavigatorItemCommand", [&]() -> GSErrCode {
        err = ACAPI_Navigator_SetNavigatorItemPosition (&sourceGuid, &parentGuid, prevGuidPtr);
        if (err != NoError) {
            errorMessage = "Failed to move navigator item.";
            return err;
        }

        // ACAPI_Navigator_SetNavigatorItemPosition returns NoError also when it leaves the
        // item where it was, so read the parent back. Without previousNavigatorItemId an
        // item that already is in the parent goes to the end of it.
        GS::Array<API_Guid> childGuids;
        bool moved = GetChildrenContaining (parentApiGuid, sourceApiGuid, mapId, childGuids) &&
                     IsAtRequestedPosition (childGuids, sourceApiGuid, prevApiGuidPtr) &&
                     (!alreadyInParent || prevApiGuidPtr != nullptr || childGuids.GetLast () == sourceApiGuid);

        // An item moved within its own parent stays in place, so move it out and back in
        if (!moved && alreadyInParent) {
            API_Guid temporaryParentApiGuid = APINULLGuid;
            if (!FindTemporaryParent (parentApiGuid, sourceApiGuid, mapId, temporaryParentApiGuid)) {
                err          = APIERR_GENERAL;
                errorMessage = "Archicad did not move the navigator item within its parent, and there is no other folder to move it through.";
                return err;
            }
            const GS::Guid temporaryParentGuid = APIGuid2GSGuid (temporaryParentApiGuid);
            err = ACAPI_Navigator_SetNavigatorItemPosition (&sourceGuid, &temporaryParentGuid, nullptr);
            if (err != NoError) {
                errorMessage = "Failed to move navigator item within its parent.";
                return err;
            }
            err = ACAPI_Navigator_SetNavigatorItemPosition (&sourceGuid, &parentGuid, prevGuidPtr);
            const bool backInParent = GetChildrenContaining (parentApiGuid, sourceApiGuid, mapId, childGuids);
            if (!backInParent) {
                // Put the item back where it was, after its previous sibling, instead of
                // leaving it in the temporary folder
                const UIndex originalIndex = childGuidsBefore.FindFirst (sourceApiGuid);
                GS::Guid  originalPrevGuid;
                GS::Guid* originalPrevGuidPtr = nullptr;
                if (originalIndex != MaxUIndex && originalIndex > 0) {
                    originalPrevGuid    = APIGuid2GSGuid (childGuidsBefore[originalIndex - 1]);
                    originalPrevGuidPtr = &originalPrevGuid;
                }
                ACAPI_Navigator_SetNavigatorItemPosition (&sourceGuid, &parentGuid, originalPrevGuidPtr);
            }
            if (err != NoError || !backInParent) {
                if (err == NoError) {
                    err = APIERR_REFUSEDPAR;
                }
                errorMessage = "Failed to move navigator item within its parent.";
                return err;
            }
            moved = IsAtRequestedPosition (childGuids, sourceApiGuid, prevApiGuidPtr);
        }

        if (!moved) {
            err          = APIERR_REFUSEDPAR;
            errorMessage = prevApiGuidPtr != nullptr ?
                "Archicad did not move the navigator item to the requested position." :
                "Archicad did not move the navigator item to the requested parent.";
            return err;
        }
        return NoError;
    });

    if (err != NoError) {
        return CreateFailedExecutionResult (err, errorMessage);
    }

    return CreateSuccessfulExecutionResult ();
}

RenameNavigatorItemCommand::RenameNavigatorItemCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String RenameNavigatorItemCommand::GetName () const
{
    return "RenameNavigatorItem";
}

GS::Optional<GS::UniString> RenameNavigatorItemCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "navigatorItemId": { "$ref": "#/NavigatorItemId" },
            "newName": {
                "type": "string",
                "description": "The new name of the item. On the Layout Book item of a placed Drawing it is also set as the custom name of the Drawing (nameType CustomName)."
            },
            "newId": {
                "type": "string",
                "description": "The new ID of the item. On a layout it is the custom layout number (customLayoutNumbering is switched on); on a Project Map section, elevation, interior elevation, detail or worksheet it is the reference ID of the element behind the item (of its database, for an independent detail or worksheet); on any other item, a Project Map folder (Archicad 30) included, it is the custom ID of the navigator item (customUiId becomes true)."
            },
            "customName": {
                "type": "boolean",
                "description": "Set to false to drop the custom name of the item, so that it follows the name of its Project Map source again. Cannot be combined with newName."
            }
        },
        "additionalProperties": false,
        "required": ["navigatorItemId"]
    })";
}

GS::Optional<GS::UniString> RenameNavigatorItemCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

template <USize N>
static void CopyToFixedLengthString (GS::uchar_t (&target)[N], const GS::UniString& source)
{
    GS::ucsncpy (target, source.ToUStr (), N);
    target[N - 1] = 0;
}

static void SetSectionSegmentNameAndId (API_SectionSegment& segment, const GS::UniString* newName, const GS::UniString* newId)
{
    if (newName != nullptr) {
        CopyToFixedLengthString (segment.cutPlName, *newName);
    }
    if (newId != nullptr) {
        CopyToFixedLengthString (segment.cutPlIdStr, *newId);
    }
}

static GSSize CountSectionSegments (const API_ElementMemo& memo)
{
    return memo.intElevSegments != nullptr
        ? BMGetPtrSize (reinterpret_cast<GSPtr> (memo.intElevSegments)) / sizeof (API_SectionSegment)
        : 0;
}

// A Project Map interior elevation item is one segment of the element: the
// viewpoint's database links to the element and names the segment by its index in
// the memo (intElevSegments), and the segment carries its own name and ID there.
// ACAPI_Element_Change with the changed memo answers NoError, but keeps neither the name
// nor the ID and shifts the IDs of the other Project Map items of the interior elevation
// (Archicad 30). ACAPI_Element_ChangeParameters with the segment fields of the element
// keeps them, as in SetInteriorElevationsDetails, but Archicad writes them onto every
// segment. So all segments are read back, and a change that also reached another one is
// answered as refused, which makes the caller's undoable command take it back.
static GSErrCode RenameInteriorElevationSegment (API_Element& element, Int32 segmentMemoIndex, const GS::UniString* newName, const GS::UniString* newId, GS::UniString& failureMessage)
{
    API_ElementMemo before = {};
    const GS::OnExit beforeGuard ([&before] () { ACAPI_DisposeElemMemoHdls (&before); });
    GSErrCode err = ACAPI_Element_GetMemo (element.header.guid, &before, APIMemoMask_SectionSegments);
    if (err != NoError) {
        failureMessage = "Failed to read the segments of the interior elevation behind the navigator item.";
        return err;
    }

    const GSSize nSegments = CountSectionSegments (before);
    if (segmentMemoIndex < 0 || segmentMemoIndex >= nSegments) {
        failureMessage = "The interior elevation segment behind the navigator item was not found.";
        return APIERR_NOTSUPPORTED;
    }

    API_SectionSegment wanted = before.intElevSegments[segmentMemoIndex];
    SetSectionSegmentNameAndId (wanted, newName, newId);
    element.interiorElevation.segment = wanted;

    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    if (newName != nullptr) {
        ACAPI_ELEMENT_MASK_SET (mask, API_InteriorElevationType, segment.cutPlName);
    }
    if (newId != nullptr) {
        ACAPI_ELEMENT_MASK_SET (mask, API_InteriorElevationType, segment.cutPlIdStr);
    }
    err = ACAPI_Element_ChangeParameters ({element.header.guid}, &element, nullptr, &mask);
    if (err != NoError) {
        // The way before, for a version that refuses the call above; the read-back below decides.
        API_ElementMemo memo = {};
        const GS::OnExit memoGuard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
        if (ACAPI_Element_GetMemo (element.header.guid, &memo, APIMemoMask_All) == NoError && segmentMemoIndex < CountSectionSegments (memo)) {
            memo.intElevSegments[segmentMemoIndex] = wanted;
            ACAPI_ELEMENT_MASK_CLEAR (mask);
            err = ACAPI_Element_Change (&element, &mask, &memo, APIMemoMask_All, true);
        }
    }
    if (err != NoError) {
        failureMessage = "Failed to rename the interior elevation segment behind the navigator item.";
        return err;
    }

    API_ElementMemo after = {};
    const GS::OnExit afterGuard ([&after] () { ACAPI_DisposeElemMemoHdls (&after); });
    err = ACAPI_Element_GetMemo (element.header.guid, &after, APIMemoMask_SectionSegments);
    if (err != NoError || CountSectionSegments (after) != nSegments) {
        failureMessage = "Failed to read back the segments of the interior elevation after the change, so the change was undone.";
        return err != NoError ? err : APIERR_GENERAL;
    }
    for (GSSize i = 0; i < nSegments; ++i) {
        const API_SectionSegment& expected = i == segmentMemoIndex ? wanted : before.intElevSegments[i];
        const API_SectionSegment& got = after.intElevSegments[i];
        if (GS::UniString (got.cutPlName) == GS::UniString (expected.cutPlName) && GS::UniString (got.cutPlIdStr) == GS::UniString (expected.cutPlIdStr)) {
            continue;
        }
        failureMessage = i == segmentMemoIndex
            ? "Archicad did not apply the new name or ID to the interior elevation, so the change was undone."
            : "Archicad gives every view of an interior elevation the same new name or ID, so one of several cannot be renamed on its own; the change was undone.";
        return APIERR_REFUSEDPAR;
    }
    return NoError;
}

// Sections, elevations, interior elevations, details and worksheets are elements
// first: their Project Map viewpoint only mirrors the name and ID stored on the
// element. ACAPI_Navigator_ChangeNavigatorItem is a View Map call - it accepts such
// an item and returns NoError without changing anything (#466, #755) - so the
// element behind the viewpoint is what has to be changed. The element is found
// through the viewpoint's database, which links back to it.
static GSErrCode RenameViewpointElement (const API_DatabaseInfo& dbInfo, const GS::UniString* newName, const GS::UniString* newId, GS::UniString& failureMessage)
{
    API_Element element = {};
    element.header.guid = dbInfo.linkedElement;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        failureMessage = "Failed to read the element behind the navigator item.";
        return err;
    }

    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    switch (GetElemTypeId (element.header)) {
        case API_CutPlaneID:
            if (newName != nullptr) {
                CopyToFixedLengthString (element.cutPlane.segment.cutPlName, *newName);
                ACAPI_ELEMENT_MASK_SET (mask, API_CutPlaneType, segment.cutPlName);
            }
            if (newId != nullptr) {
                CopyToFixedLengthString (element.cutPlane.segment.cutPlIdStr, *newId);
                ACAPI_ELEMENT_MASK_SET (mask, API_CutPlaneType, segment.cutPlIdStr);
            }
            break;
        case API_ElevationID:
            if (newName != nullptr) {
                CopyToFixedLengthString (element.elevation.segment.cutPlName, *newName);
                ACAPI_ELEMENT_MASK_SET (mask, API_ElevationType, segment.cutPlName);
            }
            if (newId != nullptr) {
                CopyToFixedLengthString (element.elevation.segment.cutPlIdStr, *newId);
                ACAPI_ELEMENT_MASK_SET (mask, API_ElevationType, segment.cutPlIdStr);
            }
            break;
        case API_InteriorElevationID:
            return RenameInteriorElevationSegment (element, dbInfo.linkedSegmentMemoIndex, newName, newId, failureMessage);
        case API_DetailID:
            if (newName != nullptr) {
                CopyToFixedLengthString (element.detail.detailName, *newName);
                ACAPI_ELEMENT_MASK_SET (mask, API_DetailType, detailName);
            }
            if (newId != nullptr) {
                CopyToFixedLengthString (element.detail.detailIdStr, *newId);
                ACAPI_ELEMENT_MASK_SET (mask, API_DetailType, detailIdStr);
            }
            break;
        case API_WorksheetID:
            if (newName != nullptr) {
                CopyToFixedLengthString (element.worksheet.detailName, *newName);
                ACAPI_ELEMENT_MASK_SET (mask, API_WorksheetType, detailName);
            }
            if (newId != nullptr) {
                CopyToFixedLengthString (element.worksheet.detailIdStr, *newId);
                ACAPI_ELEMENT_MASK_SET (mask, API_WorksheetType, detailIdStr);
            }
            break;
        default:
            failureMessage = "Renaming this kind of Project Map item is not supported.";
            return APIERR_NOTSUPPORTED;
    }

    // ACAPI_Element_Change returns NoError for the name and the ID of a Section, an
    // Elevation, a Detail or a Worksheet but leaves them as they were (Archicad 29), which
    // the read-back in RenameNavigatorItemCommand then reported as a refused rename.
    // ACAPI_Element_ChangeParameters applies them, as the DevKit's Element_Test does.
    const API_ElemTypeID typeId = GetElemTypeId (element.header);
    if (typeId == API_CutPlaneID || typeId == API_ElevationID || typeId == API_DetailID || typeId == API_WorksheetID) {
        err = ACAPI_Element_ChangeParameters ({element.header.guid}, &element, nullptr, &mask);
    } else {
        err = ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
    }
    if (err != NoError) {
        failureMessage = "Failed to rename the element behind the navigator item.";
    }
    return err;
}

// An independent detail or worksheet (made with CreateDetails / CreateWorksheets, or in
// the Project Map) has no marker element behind its viewpoint: its name and ID are the
// name and the reference ID of its own database, which ACAPI_Database_ModifyDatabase
// renames (see the remarks of API_DatabaseInfo in the DevKit) (#3481). The database is
// read back, so a rename Archicad ignores is reported as an error.
static GSErrCode RenameIndependentViewpointDatabase (const API_DatabaseInfo& dbInfo, const GS::UniString* newName, const GS::UniString* newId, GS::UniString& failureMessage)
{
    API_DatabaseInfo requested = dbInfo;
    if (newName != nullptr) {
        CopyToFixedLengthString (requested.name, *newName);
    }
    if (newId != nullptr) {
        CopyToFixedLengthString (requested.ref, *newId);
    }
    GSErrCode err = ACAPI_Database_ModifyDatabase (&requested);
    if (err != NoError) {
        failureMessage = "Failed to rename the database of the detail or worksheet behind the navigator item.";
        return err;
    }

    API_DatabaseInfo changed = {};
    changed.typeID = dbInfo.typeID;
    changed.databaseUnId = dbInfo.databaseUnId;
    err = ACAPI_Window_GetDatabaseInfo (&changed);
    if (err != NoError) {
        failureMessage = "Failed to read back the database of the detail or worksheet after the change.";
        return err;
    }
    if ((newName != nullptr && GS::UniString (changed.name) != GS::UniString (requested.name)) ||
        (newId != nullptr && GS::UniString (changed.ref) != GS::UniString (requested.ref))) {
        failureMessage = "Archicad did not apply the new name or ID to the database of the detail or worksheet, so the change was undone.";
        return APIERR_REFUSEDPAR;
    }
    return NoError;
}

static bool ContainsNavigatorItem (API_NavigatorItem item, API_NavigatorMapID mapId, const API_Guid& guid)
{
    if (item.guid == guid) {
        return true;
    }
    item.mapId = mapId;
    GS::Array<API_NavigatorItem> children;
    if (ACAPI_Navigator_GetNavigatorChildrenItems (&item, &children) != NoError) {
        return false;
    }
    for (const API_NavigatorItem& child : children) {
        if (ContainsNavigatorItem (child, mapId, guid)) {
            return true;
        }
    }
    return false;
}

static bool IsProjectMapItem (const API_Guid& guid)
{
    API_NavigatorSet projectMapSet = {};
    projectMapSet.mapId = API_ProjectMap;
    Int32 idx = 0;
    if (ACAPI_Navigator_GetNavigatorSet (&projectMapSet, &idx) != NoError) {
        return false;
    }
    API_NavigatorItem rootItem = {};
    if (ACAPI_Navigator_GetNavigatorItem (&projectMapSet.rootGuid, &rootItem) != NoError) {
        return false;
    }
    return ContainsNavigatorItem (rootItem, API_ProjectMap, guid);
}

// True when guid is the hidden root item of the Project Map (the rootGuid of its
// API_NavigatorSet), an API_FolderNavItem above the project item.
static bool IsProjectMapRoot (const API_Guid& guid)
{
    API_NavigatorSet projectMapSet = {};
    projectMapSet.mapId = API_ProjectMap;
    Int32 idx = 0;
    return ACAPI_Navigator_GetNavigatorSet (&projectMapSet, &idx) == NoError && projectMapSet.rootGuid == guid;
}

// True when guid is the root item of a publisher set (the rootGuid of its API_NavigatorSet).
static bool IsPublisherSetRoot (const API_Guid& guid)
{
    Int32 numberOfPublisherSets = 0;
    if (ACAPI_Navigator_GetNavigatorSetNum (&numberOfPublisherSets) != NoError) {
        return false;
    }
    for (Int32 ii = 0; ii < numberOfPublisherSets; ++ii) {
        API_NavigatorSet set = {};
        set.mapId = API_PublisherSets;
        if (ACAPI_Navigator_GetNavigatorSet (&set, &ii) == NoError && set.rootGuid == guid) {
            return true;
        }
    }
    return false;
}

// Finds the Drawing element of a placed Drawing's Layout Book item in the current database, which is the database
// of the item's layout. Neither the element's guid nor its drawingGuid is the item's guid; what links them is the
// view the Drawing shows: the item's sourceGuid is the Drawing's linkGuid (ACAPI_Drawing_GetDrawingLink, tested on
// Archicad 29). When the layout holds more than one Drawing of that view, the one whose custom name is the item's
// current name is taken; ambiguous is set when that still leaves no single Drawing.
static bool FindDrawingOfNavigatorItemInCurrentDatabase (const API_NavigatorItem& navItem, API_Element& drawing, bool& ambiguous)
{
    ambiguous = false;
    if (navItem.sourceGuid == APINULLGuid) {
        return false;
    }
    GS::Array<API_Guid> drawings;
    if (ACAPI_Element_GetElemList (API_DrawingID, &drawings) != NoError) {
        return false;
    }
    GS::Array<API_Element> candidates;
    for (const API_Guid& guid : drawings) {
        API_DrawingLinkInfo link = {};
        API_Guid drawingGuid = guid;
        if (ACAPI_Drawing_GetDrawingLink (&drawingGuid, &link) != NoError) {
            continue;
        }
        if (link.viewPath != nullptr) {
            BMpFree (link.viewPath);
        }
        delete link.linkPath;
        if (link.linkGuid != navItem.sourceGuid) {
            continue;
        }
        API_Element candidate = {};
        candidate.header.guid = guid;
        if (ACAPI_Element_Get (&candidate) == NoError) {
            candidates.Push (candidate);
        }
    }
    if (candidates.GetSize () > 1) {
        const GS::UniString itemName (navItem.uName);
        GS::Array<API_Element> sameName;
        for (const API_Element& candidate : candidates) {
            if (candidate.drawing.nameType == APIName_CustomName && GS::UniString (candidate.drawing.name) == itemName) {
                sameName.Push (candidate);
            }
        }
        candidates = sameName;
        ambiguous = candidates.GetSize () != 1;
    }
    if (candidates.GetSize () != 1) {
        return false;
    }
    drawing = candidates[0];
    return true;
}

// Gives the Drawing element of the current database the new name as its custom name and checks that it stuck.
static GSErrCode SetCustomNameOfDrawing (API_Element& drawing, const char* drawingName)
{
    CHTruncate (drawingName, drawing.drawing.name, GS::ArraySize (drawing.drawing.name));
    drawing.drawing.nameType = APIName_CustomName;
    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, name);
    ACAPI_ELEMENT_MASK_SET (mask, API_DrawingType, nameType);
    GSErrCode err = ACAPI_Element_Change (&drawing, &mask, nullptr, 0, true);
    if (err != NoError) {
        return err;
    }

    API_Element changedDrawing = {};
    changedDrawing.header.guid = drawing.header.guid;
    err = ACAPI_Element_Get (&changedDrawing);
    if (err != NoError) {
        return err;
    }
    if (changedDrawing.drawing.nameType != APIName_CustomName || strcmp (changedDrawing.drawing.name, drawing.drawing.name) != 0) {
        return APIERR_REFUSEDPAR;
    }
    return NoError;
}

// A Drawing placed on a layout has its own name (API_DrawingType::name and nameType), which
// GetDetailsOfElements, the Drawing Settings and the Drawing's title read, while
// ACAPI_Navigator_ChangeNavigatorItem only renames its Layout Book item (#1479). So the new name
// is written to the Drawing too, as a custom name, as renaming it in the Navigator does in Archicad.
// The Drawing item's own db is empty; the Drawing is in the database of its parent item, the layout.
// navItem is the item as read before the rename, so its name is the old one.
static GSErrCode RenameDrawingOfNavigatorItem (const API_NavigatorItem& navItem, const GS::UniString& newName, bool& found, bool& ambiguous)
{
    const auto drawingName = newName.ToCStr ();
    found = false;
    ambiguous = false;
    API_NavigatorItem layoutItem = {};
    API_DatabaseInfo startDb = {};
    GSErrCode err = ACAPI_Navigator_GetNavigatorParentItem (&navItem.guid, &layoutItem);
    if (err == NoError) {
        err = ACAPI_Database_GetCurrentDatabase (&startDb);
    }
    API_DatabaseInfo layoutDb = layoutItem.db;
    if (err == NoError) {
        err = ACAPI_Window_GetDatabaseInfo (&layoutDb);
    }
    if (err == NoError) {
        err = ACAPI_Database_ChangeCurrentDatabase (&layoutDb);
    }
    if (err != NoError) {
        return err;
    }
    const GSErrCode undoErr = ACAPI_CallUndoableCommand ("RenameNavigatorItemCommand", [&]() -> GSErrCode {
        API_Element drawing = {};
        found = FindDrawingOfNavigatorItemInCurrentDatabase (navItem, drawing, ambiguous);
        err = found ? SetCustomNameOfDrawing (drawing, drawingName.Get ()) : NoError;
        return err;
    });
    ACAPI_Database_ChangeCurrentDatabase (&startDb);
    return undoErr != NoError ? undoErr : err;
}

GS::ObjectState RenameNavigatorItemCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    const GS::ObjectState* navIdOS = parameters.Get ("navigatorItemId");
    if (navIdOS == nullptr) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "navigatorItemId is required.");
    }

    const API_Guid guid = GetGuidFromObjectState (*navIdOS);

    API_NavigatorItem navItem = {};
    GSErrCode err = GetNavigatorItemOfGuid (guid, navItem);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get navigator item.");
    }
    const API_NavigatorItem navItemBefore = navItem;

    GS::UniString newName;
    const bool hasNewName = parameters.Get ("newName", newName) && !newName.IsEmpty ();

    bool customName = true;
    const bool resetCustomName = parameters.Get ("customName", customName) && !customName;
    if (hasNewName && resetCustomName) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "newName cannot be combined with customName false.");
    }

    GS::UniString newId;
    const bool hasNewId = parameters.Get ("newId", newId) && !newId.IsEmpty ();

    // The ID of a layout is its layout number, which lives in the layout settings
    // (API_LayoutInfo::customLayoutNumber) and not on the navigator item, so it is
    // changed through ACAPI_Navigator_ChangeLayoutSets below. The ID of every other
    // item is the uiId of the navigator item, changed the same way as its name.
    const bool isLayout = navItem.itemType == API_LayoutNavItem || navItem.itemType == API_MasterLayoutNavItem;
    const bool hasNewItemId = hasNewId && !isLayout;

    // Archicad does not let the name or the ID of a Project Map item (story, section,
    // elevation, schedule, ...) be changed through the navigator item:
    // ACAPI_Navigator_ChangeNavigatorItem returns NoError for them and
    // ACAPI_Navigator_GetNavigatorItem then reads back the value that was passed in,
    // so the read-back below cannot catch it. Sections, elevations, interior
    // elevations, details and worksheets are elements first, and their Project Map
    // viewpoint only mirrors the name and ID stored on the element, so for them the
    // element behind the viewpoint is renamed instead (#466, #755). It is found
    // through the viewpoint's database, which links back to it. A folder of the Project
    // Map (Archicad 30 lets users make folders for sections, elevations, interior
    // elevations, worksheets, details and 3D documents) is an API_FolderNavItem without
    // an element behind it, and ACAPI_Navigator_ChangeNavigatorItem does rename it: the
    // Navigator shows the new name and so do its clone folders in the View Map (checked
    // on Archicad 30 build 3001). An independent detail or worksheet has no element
    // behind it; its name and ID are those of its database, which is renamed instead
    // (#3481). Every other Project Map item is refused here.
    // A publisher set is named by its API_NavigatorSet, which the API only reads
    // (ACAPI_Navigator_GetNavigatorSet; there is no function that changes a set).
    // ACAPI_Navigator_ChangeNavigatorItem on the set's root item returns NoError and the
    // read-back below gets the new name, but only that hidden root item is renamed: the set
    // keeps its name in the Navigator, the Organizer and GetPublisherSets (tested on
    // Archicad 30 build 3001). So a new name or ID is refused there; dropping a custom name
    // stays allowed, to clean up a root item renamed before this check.
    if ((hasNewName || hasNewId) && IsPublisherSetRoot (guid)) {
        return CreateFailedExecutionResult (APIERR_REFUSEDPAR,
            "This is the root item of a publisher set. Archicad's API cannot rename a publisher set: renaming its root item only changes a hidden item, not the name of the set. Rename the set in Archicad's Organizer.");
    }

    const bool isProjectMapItem = (hasNewName || resetCustomName || hasNewId) && IsProjectMapItem (guid);
    API_DatabaseInfo dbInfo = navItem.db;
    const bool isDetailOrWorksheet = navItem.itemType == API_DetailDrawingNavItem || navItem.itemType == API_WorksheetDrawingNavItem;
    if (isDetailOrWorksheet) {
        dbInfo.typeID = navItem.itemType == API_DetailDrawingNavItem ? APIWind_DetailID : APIWind_WorksheetID;
    }
    const bool hasDatabaseInfo = isProjectMapItem &&
                                 !resetCustomName &&
                                 ACAPI_Window_GetDatabaseInfo (&dbInfo) == NoError;
    const bool renameLinkedElement = hasDatabaseInfo && dbInfo.linkedElement != APINULLGuid;
    // An independent detail or worksheet has no element behind it; its database is renamed instead (#3481).
    const bool renameIndependentDatabase = hasDatabaseInfo && !renameLinkedElement && isDetailOrWorksheet;
    const bool isProjectMapFolder = isProjectMapItem && navItem.itemType == API_FolderNavItem && !IsProjectMapRoot (guid);
    if (isProjectMapItem && !renameLinkedElement && !renameIndependentDatabase && !isProjectMapFolder) {
        return CreateFailedExecutionResult (APIERR_REFUSEDPAR,
            "The name and the ID of this Project Map item cannot be changed (only those of sections, elevations, interior elevations, details, worksheets and folders can). Rename its view in the View Map instead.");
    }

    if (hasNewName) {
        GS::ucsncpy (navItem.uName, newName.ToUStr (), GS::ArraySize (navItem.uName));
        navItem.uName[GS::ArraySize (navItem.uName) - 1] = 0;
        navItem.customName = true;
    } else if (resetCustomName) {
        navItem.customName = false;
    }

    if (renameLinkedElement) {
        // The read-back runs inside the undoable command: when the navigator item
        // does not show the new name, the error rolls the element change back, so a
        // failed rename never leaves the element renamed. navItem.uName holds the
        // name truncated the way the item stores it, so a long name is not reported
        // as a failed rename. The item is not passed to ChangeNavigatorItem on this
        // path, so the read-back shows what the item really carries.
        GS::UniString failureMessage;
        const GSErrCode undoErr = ACAPI_CallUndoableCommand ("RenameNavigatorItemCommand", [&]() -> GSErrCode {
            err = RenameViewpointElement (dbInfo,
                                          hasNewName ? &newName : nullptr,
                                          hasNewId ? &newId : nullptr,
                                          failureMessage);
            if (err != NoError) {
                return err;
            }
            if (hasNewName) {
                API_NavigatorItem changedItem = {};
                err = ACAPI_Navigator_GetNavigatorItem (&guid, &changedItem);
                if (err != NoError) {
                    failureMessage = "Failed to read back the navigator item after the change.";
                    return err;
                }
                if (GS::UniString (changedItem.uName) != GS::UniString (navItem.uName) &&
                    GS::UniString (changedItem.uAutoTextedName) != GS::UniString (navItem.uName)) {
                    failureMessage = "Archicad did not apply the new name. The Project Map item kept its old name after the element behind it was renamed, so the change was undone.";
                    err = APIERR_REFUSEDPAR;
                    return err;
                }
            }
            return NoError;
        });
        if (err == NoError && undoErr != NoError) {
            // The undo scope did not open (nested undoable command, teamwork state): the lambda never ran.
            err = undoErr;
            failureMessage = "Failed to rename the element behind the navigator item.";
        }
        if (err != NoError) {
            return CreateFailedExecutionResult (err, failureMessage);
        }
        return CreateSuccessfulExecutionResult ();
    }

    if (renameIndependentDatabase) {
        // As above, an error inside the undoable command rolls the change back.
        GS::UniString failureMessage;
        const GSErrCode undoErr = ACAPI_CallUndoableCommand ("RenameNavigatorItemCommand", [&]() -> GSErrCode {
            err = RenameIndependentViewpointDatabase (dbInfo,
                                                      hasNewName ? &newName : nullptr,
                                                      hasNewId ? &newId : nullptr,
                                                      failureMessage);
            return err;
        });
        if (err == NoError && undoErr != NoError) {
            err = undoErr;
            failureMessage = "Failed to rename the database of the detail or worksheet behind the navigator item.";
        }
        if (err != NoError) {
            return CreateFailedExecutionResult (err, failureMessage);
        }
        return CreateSuccessfulExecutionResult ();
    }

    if (hasNewItemId) {
        // uiId is a char array (unlike uName), so it is copied like customLayoutNumber below.
        CHTruncate (newId.ToCStr ().Get (), navItem.uiId, GS::ArraySize (navItem.uiId));
        navItem.customUiId = true;
    }

    if (hasNewName || resetCustomName || hasNewItemId) {
        err = ACAPI_Navigator_ChangeNavigatorItem (&navItem);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Failed to rename navigator item.");
        }

        // ACAPI_Navigator_ChangeNavigatorItem returns NoError even when it leaves the name
        // or the ID untouched (e.g. Project Map schedule items, which are named by their
        // scheme), so read the item back and report a value that was not applied as an error.
        API_NavigatorItem changedItem = {};
        err = ACAPI_Navigator_GetNavigatorItem (&guid, &changedItem);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Failed to read back the navigator item after the change.");
        }
        // A name with autotext tokens (<PROJECTNUMBER>, <SourceID>, ...) is stored as it was given in
        // uAutoTextedName, while uName holds it with the tokens resolved (#2499), so it is applied
        // when either of the two reads back as the requested name.
        if (hasNewName &&
            GS::UniString (changedItem.uName) != GS::UniString (navItem.uName) &&
            GS::UniString (changedItem.uAutoTextedName) != GS::UniString (navItem.uName)) {
            return CreateFailedExecutionResult (APIERR_REFUSEDPAR,
                "Archicad did not apply the new name. The name of this navigator item cannot be changed by this command (e.g. Project Map schedule items are named by their scheme).");
        }
        if (resetCustomName && changedItem.customName) {
            return CreateFailedExecutionResult (APIERR_REFUSEDPAR,
                "Archicad did not drop the custom name of this navigator item.");
        }
        if (hasNewItemId && GS::UniString (changedItem.uiId) != GS::UniString (navItem.uiId)) {
            return CreateFailedExecutionResult (APIERR_REFUSEDPAR,
                "Archicad did not apply the new ID. The ID of this navigator item cannot be changed by this command.");
        }
    }

    // A Drawing that is not found (it shows no view, e.g. an image or a PDF) keeps its old name, and the rename
    // of the Layout Book item still succeeds, as it did before the Drawing was renamed too.
    if (hasNewName && navItem.itemType == API_DrawingNavItem) {
        bool drawingFound = false;
        bool drawingAmbiguous = false;
        err = RenameDrawingOfNavigatorItem (navItemBefore, newName, drawingFound, drawingAmbiguous);
        if (drawingAmbiguous) {
            return CreateFailedExecutionResult (APIERR_GENERAL,
                "The Layout Book item was renamed, but its layout holds more than one Drawing of the same view with that name, so no Drawing was renamed. Set the Drawing's customName with SetDetailsOfElements.");
        }
        if (drawingFound && err != NoError) {
            return CreateFailedExecutionResult (err,
                "The Layout Book item was renamed, but Archicad did not apply the new name to its Drawing. Set the Drawing's customName with SetDetailsOfElements.");
        }
    }

    if (hasNewId && isLayout) {
        API_LayoutInfo layoutInfo = {};
        err = ACAPI_Navigator_GetLayoutSets (&layoutInfo, &navItem.db.databaseUnId);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Failed to read the layout settings of the layout.");
        }
        CHTruncate (newId.ToCStr ().Get (), layoutInfo.customLayoutNumber,
                    GS::ArraySize (layoutInfo.customLayoutNumber));
        layoutInfo.customLayoutNumbering = true;
        err = ACAPI_Navigator_ChangeLayoutSets (&layoutInfo, &navItem.db.databaseUnId);
        delete layoutInfo.customData;
        layoutInfo.customData = nullptr;
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Failed to change the ID of the layout.");
        }

        API_LayoutInfo changedLayoutInfo = {};
        err = ACAPI_Navigator_GetLayoutSets (&changedLayoutInfo, &navItem.db.databaseUnId);
        if (err != NoError) {
            return CreateFailedExecutionResult (err, "Failed to read back the layout settings after the change.");
        }
        const bool layoutIdApplied = changedLayoutInfo.customLayoutNumbering &&
                                     GS::UniString (changedLayoutInfo.customLayoutNumber) == GS::UniString (layoutInfo.customLayoutNumber);
        delete changedLayoutInfo.customData;
        changedLayoutInfo.customData = nullptr;
        if (!layoutIdApplied) {
            return CreateFailedExecutionResult (APIERR_REFUSEDPAR,
                "Archicad did not apply the new ID of the layout.");
        }
    }

    // Best-effort flush of the navigator state just changed above; see the same call in
    // DeleteNavigatorItemsCommand::Execute for why (issue #1428). Error intentionally ignored.
    // ACAPI_Database_RedrawCurrentDatabase only exists from AC27 on.
#ifdef ServerMainVers_2700
    ACAPI_Database_RedrawCurrentDatabase ();
#endif

    return CreateSuccessfulExecutionResult ();
}

DeleteNavigatorItemsCommand::DeleteNavigatorItemsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String DeleteNavigatorItemsCommand::GetName () const
{
    return "DeleteNavigatorItems";
}

GS::Optional<GS::UniString> DeleteNavigatorItemsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "navigatorItemIds": { "$ref": "#/NavigatorItemIds" },
            "deleteSubsetContents": {
                "type": "boolean",
                "description": "If true, a Layout Book subset that is not empty is deleted together with all the layouts and subsets in it. If false, only an empty subset is deleted, and one that is not empty gives a failed result that says how many layouts and subsets it holds. Items of other types ignore it. Default is false."
            },
            "dryRun": {
                "$ref": "#/DryRun",
                "description": "The checks are the ones made before deleting (corrupt id, item not found, layout subset that is not empty while deleteSubsetContents is false, View Map folder that is not empty). Archicad can still refuse an item that passes them: a Project Map item other than an independent worksheet, detail or viewpoint created by the Tapir Add-On, a marker-linked worksheet or detail, or in a Teamwork project an item that is not reserved."
            }
        },
        "additionalProperties": false,
        "required": ["navigatorItemIds"]
    })";
}

GS::Optional<GS::UniString> DeleteNavigatorItemsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "dryRun": {
                "$ref": "#/DryRunFlag"
            },
            "executionResults": {
                "$ref": "#/DeletionExecutionResults",
                "description": "One result for each input navigator item, in the order of the input. On a dry run an item that passes the checks made before deleting gets wouldDelete."
            }
        },
        "additionalProperties": false,
        "required": [
            "executionResults"
        ]
    })";
}

// A worksheet or detail of the Project Map is a database, like a layout, and
// ACAPI_Navigator_DeleteNavigatorView deletes View Map views only. The item is
// looked up in the Project Map by its database instead of trusting the mapId
// returned with it, so a View Map view of the same worksheet - another item on
// the same database - is not matched and still deletes only the view.
static bool IsProjectMapWorksheetOrDetail (const API_Guid& guid, const API_NavigatorItem& navItem)
{
    if (navItem.db.typeID != APIWind_WorksheetID && navItem.db.typeID != APIWind_DetailID) {
        return false;
    }

    API_NavigatorItem filterItem = {};
    filterItem.mapId           = API_ProjectMap;
    filterItem.itemType        = navItem.itemType;
    filterItem.db.databaseUnId = navItem.db.databaseUnId;

    GS::Array<API_NavigatorItem> results;
    if (ACAPI_Navigator_SearchNavigatorItem (&filterItem, &results) != NoError) {
        return false;
    }

    for (const API_NavigatorItem& result : results) {
        if (result.guid == guid) {
            return true;
        }
    }
    return false;
}

static GS::UniString NavigatorItemTypeToString (API_NavigatorItemTypeID t);
static bool GetNavigatorChildren (const API_Guid& parentGuid, GS::Array<API_NavigatorItem>& children);

#ifdef ServerMainVers_2700
static bool IsAddOnViewpoint (const API_Guid& guid)
{
    // The struct owns its data handle and disposes of it.
    API_NavigatorAddOnViewPointData viewPointData;
    viewPointData.guid = guid;
    return ACAPI_Navigator_GetNavigatorVPItem (&viewPointData) == NoError;
}
#endif

// Whether the database is the one of the front window or the current database.
static bool IsDatabaseInUse (const API_DatabaseUnId& databaseUnId)
{
    API_WindowInfo window = {};
    if (ACAPI_Window_GetCurrentWindow (&window) == NoError && window.databaseUnId.elemSetId == databaseUnId.elemSetId) {
        return true;
    }
    API_DatabaseInfo database = {};
    return ACAPI_Database_GetCurrentDatabase (&database) == NoError && database.databaseUnId.elemSetId == databaseUnId.elemSetId;
}

// Makes sure that a layout about to be deleted is neither in the front window nor the current
// database: Archicad 30 crashed once in the redraw right after such a layout was deleted. The
// floor plan is opened instead, as it always exists. Any other window stays as it is.
static GSErrCode LeaveDatabaseBeforeDelete (const API_DatabaseUnId& databaseUnId)
{
    if (!IsDatabaseInUse (databaseUnId)) {
        return NoError;
    }
    API_WindowInfo floorPlan = {};
    floorPlan.typeID = APIWind_FloorPlanID;
    GSErrCode err = ACAPI_Window_GetDatabaseInfo (&floorPlan);
    if (err != NoError) {
        return err;
    }
    err = ACAPI_Window_ChangeWindow (&floorPlan);
    if (err != NoError) {
        return err;
    }
    // The window can already be the floor plan with the layout as the current database only.
    err = ACAPI_Database_ChangeCurrentDatabase (&floorPlan);
    if (err != NoError) {
        return err;
    }
    return IsDatabaseInUse (databaseUnId) ? APIERR_BADWINDOW : NoError;
}

#ifdef ServerMainVers_2900

struct LayoutSubsetContent {
    GS::Array<API_Guid> items;      // the layouts and subsets, those in a subset always before the subset itself
    GS::Array<bool>     isSubset;   // for each of items
    UInt32              layoutCount = 0;
    UInt32              subsetCount = 0;
};

static GSErrCode CollectLayoutSubsetContent (const API_Guid& subsetGuid, LayoutSubsetContent& content)
{
    API_NavigatorItem subsetItem = {};
    subsetItem.guid = subsetGuid;
    subsetItem.mapId = API_LayoutMap;
    GS::Array<API_NavigatorItem> children;
    GSErrCode err = ACAPI_Navigator_GetNavigatorChildrenItems (&subsetItem, &children);
    if (err != NoError) {
        return err;
    }
    for (const API_NavigatorItem& child : children) {
        const bool isSubset = child.itemType == API_SubSetNavItem;
        if (isSubset) {
            err = CollectLayoutSubsetContent (child.guid, content);
            if (err != NoError) {
                return err;
            }
            ++content.subsetCount;
        } else {
            ++content.layoutCount;
        }
        content.items.Push (child.guid);
        content.isSubset.Push (isSubset);
    }
    return NoError;
}

// Deletes an empty subset with Archicad's own JSON command: ACAPI_Navigator_DeleteNavigatorView
// deletes View Map items only, and no other function of the API deletes a subset. An add-on can call
// the JSON commands from Archicad 29 on. message is what Archicad says when it refuses.
static GSErrCode DeleteEmptyLayoutSubset (const API_Guid& guid, GS::UniString& message)
{
    GS::ObjectState commandParameters;
    const auto& items = commandParameters.AddList<GS::ObjectState> ("navigatorItemIds");
    items (GS::ObjectState ("navigatorItemId", CreateGuidObjectState (guid)));

    GS::ObjectState answer;
    GSErrCode err = ACAPI_Command_ExecuteJSONRequest (GS::ObjectState ("command", "API.DeleteNavigatorItems", "parameters", commandParameters), answer);
    const GS::ObjectState* error = answer.Get ("error");
    GS::Array<GS::ObjectState> results;
    const GS::ObjectState* result = answer.Get ("result");
    if (error == nullptr && result != nullptr && result->Get ("executionResults", results) && !results.IsEmpty ()) {
        error = results[0].Get ("error");
    }
    if (error != nullptr) {
        error->Get ("message", message);
        if (err == NoError) {
            err = APIERR_GENERAL;
        }
    }
    return err;
}

#endif

// Deletes a Layout Book subset, with deleteContents also the layouts and subsets in it, or on a dry run
// only makes the checks. The content is deleted one by one, from the inside out, so Archicad only ever
// deletes an empty subset. Every item is read back, because the calls can answer NoError and keep it.
static GS::ObjectState DeleteLayoutSubset (const API_Guid& guid, bool deleteContents, bool dryRun, bool isTeamwork)
{
#ifdef ServerMainVers_2900
    LayoutSubsetContent content;
    GSErrCode err = CollectLayoutSubsetContent (guid, content);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to read the content of the layout subset. Nothing was deleted.");
    }
    if (!content.items.IsEmpty () && !deleteContents) {
        return CreateFailedExecutionResult (APIERR_REFUSEDPAR, GS::UniString::Printf (
            "The layout subset is not empty: it holds %u layout(s) and %u subset(s). Nothing was deleted. Set deleteSubsetContents to true to delete them with it, or move them out first.",
            content.layoutCount, content.subsetCount));
    }
    if (dryRun) {
        return CreateDryRunExecutionResult ("wouldDelete");
    }

    content.items.Push (guid);
    content.isSubset.Push (true);
    for (UIndex i = 0; i < content.items.GetSize (); ++i) {
        const API_Guid& itemGuid = content.items[i];
        GS::UniString message;
        if (content.isSubset[i]) {
            err = DeleteEmptyLayoutSubset (itemGuid, message);
        } else {
            API_NavigatorItem layoutItem = {};
            err = ACAPI_Navigator_GetNavigatorItem (&itemGuid, &layoutItem);
            if (err == NoError) {
                err = LeaveDatabaseBeforeDelete (layoutItem.db.databaseUnId);
            }
            if (err == NoError) {
                err = ACAPI_Database_DeleteDatabase (&layoutItem.db);
            }
        }
        API_NavigatorItem remainingItem = {};
        if (err == NoError && ACAPI_Navigator_GetNavigatorItem (&itemGuid, &remainingItem) == NoError) {
            err = isTeamwork ? APIERR_NOACCESSRIGHT : APIERR_GENERAL;
        }
        if (err != NoError) {
            GS::UniString text = content.isSubset[i] ? GS::UniString ("Archicad did not delete the layout subset") : GS::UniString ("Archicad did not delete a layout of the subset");
            text += " (navigatorItemId " + APIGuidToString (itemGuid) + ").";
            if (!message.IsEmpty ()) {
                text += " " + message;
            }
            if (isTeamwork) {
                text += " In a Teamwork project it must be reserved and the user needs the right to delete it.";
            }
            text += GS::UniString::Printf (" %u of the %u layout(s) and subset(s) in the subset were deleted before.", i, content.items.GetSize () - 1);
            return CreateFailedExecutionResult (err, text);
        }
    }
    return CreateSuccessfulExecutionResult ();
#else
    (void) guid;
    (void) deleteContents;
    (void) dryRun;
    (void) isTeamwork;
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "Deleting a layout subset requires Archicad 29 or newer. Nothing was deleted.");
#endif
}

GS::ObjectState DeleteNavigatorItemsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    // Flush any pending navigator state from a preceding Create/Rename before walking the
    // tree below: a database create or rename followed immediately by a delete has been seen
    // to crash ArchiCAD internally (ProjectManager::FindGroup type-compatibility violation,
    // see issue #1428); this is a best-effort mitigation, its error is intentionally ignored.
    // ACAPI_Database_RedrawCurrentDatabase only exists from AC27 on.
#ifdef ServerMainVers_2700
    ACAPI_Database_RedrawCurrentDatabase ();
#endif

    GS::Array<GS::ObjectState> navigatorItemIds;
    parameters.Get ("navigatorItemIds", navigatorItemIds);
    const bool dryRun = IsDryRun (parameters);
    bool deleteSubsetContents = false;
    parameters.Get ("deleteSubsetContents", deleteSubsetContents);

    API_ProjectInfo projectInfo = {};
    const bool isTeamwork = ACAPI_ProjectOperation_Project (&projectInfo) == NoError && projectInfo.teamwork;

    GS::ObjectState response;
    AddDryRunField (response, dryRun);
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    for (const GS::ObjectState& navItemIdOS : navigatorItemIds) {
        const API_Guid guid = GetGuidFromNavigatorItemIdArrayItem (navItemIdOS);
        if (guid == APINULLGuid) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "navigatorItemId is corrupt or missing."));
            continue;
        }

#ifdef ServerMainVers_2700
        // The viewpoints of CreateAddOnViewpoints are not in the navigator trees that
        // GetNavigatorItemOfGuid searches, so they are recognised and deleted here (#3926).
        if (IsAddOnViewpoint (guid)) {
            if (dryRun) {
                executionResults (CreateDryRunExecutionResult ("wouldDelete"));
                continue;
            }
            const GSErrCode vpErr = ACAPI_Navigator_DeleteNavigatorVPItem (&guid);
            if (vpErr == APIERR_NOACCESSRIGHT) {
                executionResults (CreateFailedExecutionResult (vpErr, "Roots and groups of add-on viewpoints can't be deleted in a Teamwork project."));
            } else if (vpErr != NoError) {
                executionResults (CreateFailedExecutionResult (vpErr, "Failed to delete the add-on viewpoint."));
            } else if (IsAddOnViewpoint (guid)) {
                executionResults (CreateFailedExecutionResult (APIERR_GENERAL, "The add-on viewpoint was not deleted, because Archicad refused to delete it."));
            } else {
                executionResults (CreateSuccessfulExecutionResult ());
            }
            continue;
        }
#endif

        API_NavigatorItem navItem = {};
        const GSErrCode getErr = GetNavigatorItemOfGuid (guid, navItem);
        if (getErr != NoError) {
            executionResults (CreateFailedExecutionResult (getErr, "Failed to get navigator item."));
            continue;
        }

        if (navItem.itemType == API_SubSetNavItem) {
            executionResults (DeleteLayoutSubset (guid, deleteSubsetContents, dryRun, isTeamwork));
            continue;
        }

        GSErrCode err = NoError;
        GS::UniString failureMessage = "Failed to delete navigator item.";
        // With dryRun only the checks made before the delete calls are run; the
        // calls themselves are skipped.
        if (navItem.itemType == API_LayoutNavItem || navItem.itemType == API_MasterLayoutNavItem) {
            if (!dryRun) {
                err = LeaveDatabaseBeforeDelete (navItem.db.databaseUnId);
                if (err != NoError) {
                    executionResults (CreateFailedExecutionResult (err, "The layout was not deleted: it is open, and Archicad did not switch to the floor plan first."));
                    continue;
                }
                API_DatabaseInfo dbInfo = navItem.db;
                err = ACAPI_Database_DeleteDatabase (&dbInfo);
            }
        } else if (IsProjectMapWorksheetOrDetail (guid, navItem)) {
            // Only independent worksheets and details are databases of their
            // own; one placed by a marker belongs to its marker and cannot be
            // deleted this way.
            if (!dryRun) {
                API_DatabaseInfo dbInfo = navItem.db;
                err = ACAPI_Database_DeleteDatabase (&dbInfo);
            }
            failureMessage = "Failed to delete the worksheet or detail. Only independent worksheets and details can be deleted; delete a marker-linked one by deleting its marker.";
        } else if (navItem.mapId == API_ProjectMap) {
            // ACAPI_Navigator_DeleteNavigatorVPItem deletes only the viewpoints of this
            // add-on (CreateAddOnViewpoints) and answers APIERR_BADID for any other one;
            // the API cannot delete Archicad's own Project Map viewpoints.
            if (!dryRun) {
                err = ACAPI_Navigator_DeleteNavigatorVPItem (&guid);
            }
            failureMessage = "Failed to delete the Project Map viewpoint. Only the viewpoints the Tapir Add-On created (CreateAddOnViewpoints) can be deleted; Archicad's own Project Map items, such as schedules, cannot be deleted through the API.";
        } else if (dryRun) {
            // ACAPI_Navigator_DeleteNavigatorView refuses a View Map folder that
            // still holds items with APIERR_NOTSUPPORTED (see below).
            GS::Array<API_NavigatorItem> children;
            if (navItem.itemType == API_FolderNavItem && GetNavigatorChildren (guid, children) && !children.IsEmpty ()) {
                err = APIERR_NOTSUPPORTED;
            }
        } else {
            bool silentMode = true;
            err = ACAPI_Navigator_DeleteNavigatorView (&guid, &silentMode);
        }

        // ACAPI_Navigator_DeleteNavigatorView returns APIERR_NOTSUPPORTED for a View Map folder
        // that still holds items (#1418), while it deletes an empty one, and the
        // Project Map items other than independent worksheets and details fail with another error (tested
        // on Archicad 29). So the message says what was refused and why.
        if (err == APIERR_NOTSUPPORTED && navItem.itemType == API_FolderNavItem) {
            executionResults (CreateFailedExecutionResult (err, "Archicad deletes a View Map folder only when it is empty: delete or move the views and folders in it first."));
            continue;
        }
        if (err == APIERR_NOTSUPPORTED) {
            executionResults (CreateFailedExecutionResult (err, GS::UniString::Printf (
                "Archicad does not support deleting this type of navigator item (%T) through its API.",
                NavigatorItemTypeToString (navItem.itemType).ToPrintf ())));
            continue;
        }
        if (err != NoError && IsProjectMapItem (guid) && !IsProjectMapWorksheetOrDetail (guid, navItem)) {
            executionResults (CreateFailedExecutionResult (err, GS::UniString::Printf (
                "Project Map items cannot be deleted (%T); only independent worksheets and details can.",
                NavigatorItemTypeToString (navItem.itemType).ToPrintf ())));
            continue;
        }
        if (err != NoError) {
            executionResults (CreateFailedExecutionResult (err, failureMessage));
            continue;
        }
        if (dryRun) {
            executionResults (CreateDryRunExecutionResult ("wouldDelete"));
            continue;
        }

        // The delete call reports NoError in silent mode even when Archicad refuses
        // the delete (in Teamwork: the item is not reserved or the user has no right
        // to delete it), so success is decided by whether the item is really gone
        // afterwards, as DeleteElements does.
        API_NavigatorItem remainingItem = {};
        if (ACAPI_Navigator_GetNavigatorItem (&guid, &remainingItem) != NoError) {
            executionResults (CreateSuccessfulExecutionResult ());
        } else if (isTeamwork) {
            executionResults (CreateFailedExecutionResult (APIERR_NOACCESSRIGHT, "The navigator item was not deleted. In a Teamwork project it must be reserved and the user needs the right to delete it."));
        } else {
            executionResults (CreateFailedExecutionResult (APIERR_GENERAL, "The navigator item was not deleted, because Archicad refused to delete it."));
        }
    }

    return response;
}

// ─── ReorderNavigatorItems ────────────────────────────────────────────────────

// ACAPI_Navigator_SetNavigatorItemPosition refuses (or silently no-ops, see #1419) a call
// that only repositions an item within its CURRENT parent. It works reliably, respecting
// previousNavigatorItemId exactly, for a genuine re-parent (moving to a DIFFERENT parent).
// So an item that is already under the right parent, just in the wrong slot, is first
// bounced out to a sibling and back in - two genuine re-parents, no same-parent no-op in
// between.
static bool GetNavigatorChildren (const API_Guid& parentGuid, GS::Array<API_NavigatorItem>& children)
{
    API_NavigatorItem parentItem = {};
    parentItem.guid = parentGuid;
    if (GetNavigatorItemOfGuid (parentGuid, parentItem) != NoError) {
        return false;
    }
    for (API_NavigatorMapID mapId : { API_PublicViewMap, API_LayoutMap, API_ProjectMap }) {
        parentItem.mapId = mapId;
        if (ACAPI_Navigator_GetNavigatorChildrenItems (&parentItem, &children) == NoError) {
            return true;
        }
    }
    return false;
}

static bool IsDirectlyAfter (const GS::Array<API_NavigatorItem>& siblings, const API_Guid& itemGuid, const API_Guid* previousGuid)
{
    for (UIndex i = 0; i < siblings.GetSize (); ++i) {
        if (siblings[i].guid != itemGuid) {
            continue;
        }
        if (previousGuid == nullptr) {
            return i == 0;
        }
        return i > 0 && siblings[i - 1].guid == *previousGuid;
    }
    return false;
}

// Only a few item types can themselves host other navigator items - everything else
// (layouts, master layouts, drawings, views, schedules, ...) is a leaf. The bounce target
// must be one of these: re-parenting an item under a leaf sibling is not a real move and
// is refused by ACAPI_Navigator_SetNavigatorItemPosition, which is exactly the "bounce
// target can be a leaf" defect this was reworked to fix.
static bool IsContainerNavItemType (API_NavigatorItemTypeID t)
{
    switch (t) {
        case API_FolderNavItem:
        case API_SubSetNavItem:
        case API_BookNavItem:
        case API_MasterFolderNavItem:
        case API_ProjectNavItem:
            return true;
        default:
            return false;
    }
}

ReorderNavigatorItemsCommand::ReorderNavigatorItemsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String ReorderNavigatorItemsCommand::GetName () const
{
    return "ReorderNavigatorItems";
}

GS::Optional<GS::UniString> ReorderNavigatorItemsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "parentNavigatorItemId": {
                "$ref": "#/NavigatorItemId",
                "description": "The folder whose children should be reordered."
            },
            "orderedNavigatorItemIds": {
                "type": "array",
                "description": "The complete, desired order of every child of parentNavigatorItemId. Every current child must be listed.",
                "items": {
                    "$ref": "#/NavigatorItemIdArrayItem"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "parentNavigatorItemId",
            "orderedNavigatorItemIds"
        ]
    })";
}

GS::Optional<GS::UniString> ReorderNavigatorItemsCommand::GetRawResponseSchema () const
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

GS::ObjectState ReorderNavigatorItemsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    const GS::ObjectState* parentOS = parameters.Get ("parentNavigatorItemId");
    GS::Array<GS::ObjectState> orderedItemsOS;
    parameters.Get ("orderedNavigatorItemIds", orderedItemsOS);

    if (parentOS == nullptr || orderedItemsOS.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "parentNavigatorItemId and a non-empty orderedNavigatorItemIds are required.");
    }

    const API_Guid parentGuid = GetGuidFromObjectState (*parentOS);

    GS::Array<API_NavigatorItem> currentChildren;
    if (!GetNavigatorChildren (parentGuid, currentChildren)) {
        return CreateErrorResponse (APIERR_BADPARS, "Failed to get the children of parentNavigatorItemId.");
    }

    GS::Array<API_Guid> orderedGuids;
    for (const GS::ObjectState& itemOS : orderedItemsOS) {
        orderedGuids.Push (GetGuidFromNavigatorItemIdArrayItem (itemOS));
    }

    // orderedNavigatorItemIds must be exactly the current children, no more, no fewer, each
    // once: any item left unlisted would otherwise end up moved to an arbitrary position by
    // the bounce below, and any id that isn't actually a current child can't be placed at
    // all. Reject the whole call up front instead of reordering a partial or wrong list.
    GS::HashSet<API_Guid> currentChildSet;
    for (const API_NavigatorItem& child : currentChildren) {
        currentChildSet.Add (child.guid);
    }
    GS::HashSet<API_Guid> orderedGuidSet;
    for (const API_Guid& guid : orderedGuids) {
        if (!currentChildSet.Contains (guid)) {
            return CreateErrorResponse (APIERR_BADPARS, "orderedNavigatorItemIds contains an id that is not a current child of parentNavigatorItemId.");
        }
        if (!orderedGuidSet.Add (guid)) {
            return CreateErrorResponse (APIERR_BADPARS, "orderedNavigatorItemIds lists the same id more than once.");
        }
    }
    if (orderedGuidSet.GetSize () != currentChildSet.GetSize ()) {
        return CreateErrorResponse (APIERR_BADPARS, "orderedNavigatorItemIds must list every current child of parentNavigatorItemId exactly once.");
    }

    // Items are bounced through a different parent to work around the same-parent no-op
    // (#1418): moving an item OUT then back IN, both genuine re-parents, reliably respects
    // previousNavigatorItemId even when a same-parent reposition would not. The bounce
    // target must itself be able to host children - re-parenting under a leaf sibling
    // (a layout, master layout, drawing, view, ...) is not a real move and is refused - so
    // every container sibling is collected once up front; if the current children are all
    // leaves there is none at all, and the whole call fails rather than reordering only some
    // of them. A container being reordered can't bounce through itself
    // (SetNavigatorItemPosition(x, x, ...) is nonsensical), so a second container is kept as
    // the fallback bounce target for that one item.
    // When no other sibling can host the item - a folder holding only views and clone
    // folders (#2701), whose clone folders Archicad reports as API_UndefinedNavItem and
    // which can't take a view - the item is bounced through the parent's own parent
    // instead: out to the grandparent and back in are genuine re-parents too. Only a
    // direct child of a map's root, which has no parent, is then left without a target.
    GS::Array<API_Guid> containerGuids;
    for (const API_NavigatorItem& child : currentChildren) {
        if (IsContainerNavItemType (child.itemType)) {
            containerGuids.Push (child.guid);
        }
    }
    API_Guid grandparentGuid = APINULLGuid;
    {
        API_NavigatorItem grandparentItem = {};
        if (ACAPI_Navigator_GetNavigatorParentItem (&parentGuid, &grandparentItem) == NoError) {
            grandparentGuid = grandparentItem.guid;
        }
    }
    if (containerGuids.IsEmpty () && grandparentGuid == APINULLGuid) {
        return CreateErrorResponse (APIERR_BADPARS,
            "None of the current children of parentNavigatorItemId can host another item (all are leaves), and parentNavigatorItemId has no parent of its own, so there is nothing to bounce items through.");
    }
    const GS::Guid parentGsGuid = APIGuid2GSGuid (parentGuid);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    const API_Guid* previousGuidPtr = nullptr;
    API_Guid previousGuidStorage = APINULLGuid;

    ACAPI_CallUndoableCommand ("Reorder Navigator Items", [&]() -> GSErrCode {
        for (const API_Guid& itemGuid : orderedGuids) {
            GS::Array<API_NavigatorItem> siblings;
            const bool gotSiblings = GetNavigatorChildren (parentGuid, siblings);
            const bool alreadyPlaced = gotSiblings && IsDirectlyAfter (siblings, itemGuid, previousGuidPtr);

            GSErrCode err = NoError;
            bool strandedInBounce = false;
            if (!alreadyPlaced) {
                // A container can't bounce through itself; use another container instead, else
                // the parent's parent, or fail just this one item when there is neither.
                const API_Guid* bounceGuidPtr = nullptr;
                for (const API_Guid& candidate : containerGuids) {
                    if (candidate != itemGuid) {
                        bounceGuidPtr = &candidate;
                        break;
                    }
                }
                if (bounceGuidPtr == nullptr && grandparentGuid != APINULLGuid) {
                    bounceGuidPtr = &grandparentGuid;
                }
                if (bounceGuidPtr == nullptr) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS,
                        "This item is the only sibling that can host another item and parentNavigatorItemId has no parent of its own, so it cannot be bounced through anything else to reposition it."));
                    continue;
                }
                const GS::Guid sourceGsGuid = APIGuid2GSGuid (itemGuid);
                const GS::Guid bounceGsGuid = APIGuid2GSGuid (*bounceGuidPtr);
                err = ACAPI_Navigator_SetNavigatorItemPosition (&sourceGsGuid, &bounceGsGuid, nullptr);
                if (err == NoError) {
                    GS::Guid previousGsGuidStorage;
                    GS::Guid* previousGsGuidPtr = nullptr;
                    if (previousGuidPtr != nullptr) {
                        previousGsGuidStorage = APIGuid2GSGuid (*previousGuidPtr);
                        previousGsGuidPtr = &previousGsGuidStorage;
                    }
                    err = ACAPI_Navigator_SetNavigatorItemPosition (&sourceGsGuid, &parentGsGuid, previousGsGuidPtr);
                    if (err != NoError) {
                        // Left inside the bounce sibling by the failed move back - recover it
                        // under the right parent (position unspecified) rather than leaving it
                        // stranded; this second attempt ignores previousNavigatorItemId, so the
                        // caller may still need to re-run the reorder once this is fixed.
                        strandedInBounce = ACAPI_Navigator_SetNavigatorItemPosition (&sourceGsGuid, &parentGsGuid, nullptr) != NoError;
                    }
                }
            }

            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, strandedInBounce
                    ? "Failed to move the navigator item to its requested position, and the recovery move back to its parent also failed; the item may still be nested inside a sibling or in the parent's own parent."
                    : "Failed to move the navigator item to its requested position."));
                // Leave previousGuidPtr as the last correctly placed item: chaining the next
                // item after one that is not actually in position would only compound the error.
            } else {
                executionResults (CreateSuccessfulExecutionResult ());
                previousGuidStorage = itemGuid;
                previousGuidPtr = &previousGuidStorage;
            }
        }
        return NoError;
    });

    return response;
}

// ─── GetNavigatorItemTree ─────────────────────────────────────────────────────

static GS::UniString NavigatorItemTypeToString (API_NavigatorItemTypeID t)
{
    switch (t) {
        case API_UndefinedNavItem:           return "UndefinedItem";
        case API_ProjectNavItem:             return "ProjectItem";
        case API_StoryNavItem:               return "StoryItem";
        case API_SectionNavItem:             return "SectionItem";
        case API_DetailDrawingNavItem:       return "DetailDrawingItem";
        case API_PerspectiveNavItem:         return "PerspectiveItem";
        case API_AxonometryNavItem:          return "AxonometryItem";
        case API_ListNavItem:                return "ListItem";
        case API_ScheduleNavItem:            return "ScheduleItem";
        case API_TocNavItem:                 return "TocItem";
        case API_CameraNavItem:              return "CameraItem";
        case API_CameraSetNavItem:           return "CameraSetItem";
        case API_InfoNavItem:                return "InfoItem";
        case API_HelpNavItem:                return "HelpItem";
        case API_LayoutNavItem:              return "LayoutItem";
        case API_MasterLayoutNavItem:        return "MasterLayoutItem";
        case API_BookNavItem:                return "BookItem";
        case API_MasterFolderNavItem:        return "MasterFolderItem";
        case API_SubSetNavItem:              return "SubSetItem";
        case API_TextListNavItem:            return "TextListItem";
        case API_ElevationNavItem:           return "ElevationItem";
        case API_InteriorElevationNavItem:   return "InteriorElevationItem";
        case API_WorksheetDrawingNavItem:    return "WorksheetDrawingItem";
        case API_DocumentFrom3DNavItem:      return "DocumentFrom3DItem";
        case API_FolderNavItem:              return "FolderItem";
        case API_DrawingNavItem:             return "DrawingItem";
        default:                             return "UnknownItem";
    }
}

static GS::ObjectState NavigatorItemToObjectState (API_NavigatorItem item, API_NavigatorMapID mapId, bool includeChildCount)
{
    GS::ObjectState itemOS;
    itemOS.Add ("type",            NavigatorItemTypeToString (item.itemType));
    itemOS.Add ("name",            GS::UniString (item.uName));
    itemOS.Add ("navigatorItemId", CreateGuidObjectState (item.guid));

    // The name as it was typed, with its autotext tokens (<PROJECTNUMBER>, <SourceID>, ...),
    // which name only shows resolved (#2499). Only added when the two differ, so items
    // without autotext look as they did.
    const GS::UniString autoTextedName (item.uAutoTextedName);
    if (!autoTextedName.IsEmpty () && autoTextedName != GS::UniString (item.uName)) {
        itemOS.Add ("autoTextedName", autoTextedName);
    }

    GS::UniString prefix;
    if (item.itemType == API_StoryNavItem) {
        prefix = GS::UniString::Printf ("%d", (int) item.floorNum);
    }
    itemOS.Add ("prefix", prefix);

    // The ID shown next to the name on the navigator, and the two flags telling
    // whether the item's ID and name are hand-written or inherited from the
    // Project Map source - the View Settings "Custom" vs "By Project Map"
    // radio buttons. Only the flags can tell the two apart: a custom ID typed
    // identical to the source's is indistinguishable by comparing the strings.
    itemOS.Add ("uiId",          GS::UniString (item.uiId));
    itemOS.Add ("customUiId",    item.customUiId);
    itemOS.Add ("customName",    item.customName);
    itemOS.Add ("isIndependent", item.isIndependent);

    // The navigator item this one was created from: the Project Map item
    // behind a view, or the source view behind a placed Drawing's Layout Book
    // entry. Only present when the item has such a source; Project Map items
    // never do.
    if (item.sourceGuid != APINULLGuid) {
        itemOS.Add ("sourceNavigatorItemId", CreateGuidObjectState (item.sourceGuid));
    }

    item.mapId = mapId;

    // The number of direct children as Archicad counts them, without fetching
    // the children themselves. Missing when Archicad cannot count them.
    if (includeChildCount) {
        Int32 childCount = 0;
        if (ACAPI_Navigator_GetNavigatorChildNum (&item, &childCount) == NoError) {
            itemOS.Add ("childCount", childCount);
        }
    }

    GS::Array<API_NavigatorItem> children;
    if (ACAPI_Navigator_GetNavigatorChildrenItems (&item, &children) == NoError && !children.IsEmpty ()) {
        const auto& childList = itemOS.AddList<GS::ObjectState> ("children");
        for (const API_NavigatorItem& child : children) {
            GS::ObjectState wrapper;
            wrapper.Add ("navigatorItem", NavigatorItemToObjectState (child, mapId, includeChildCount));
            childList (wrapper);
        }
    }

    return itemOS;
}

GetNavigatorItemTreeCommand::GetNavigatorItemTreeCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetNavigatorItemTreeCommand::GetName () const
{
    return "GetNavigatorItemTree";
}

GS::Optional<GS::UniString> GetNavigatorItemTreeCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "navigatorMapId": {
                "type": "string",
                "enum": ["PublicViewMap", "ProjectMap", "LayoutBook", "PublisherSets"],
                "description": "The navigator map to retrieve."
            },
            "publisherSetName": {
                "type": "string",
                "minLength": 1,
                "description": "The name of the publisher set to retrieve. Used only when navigatorMapId is PublisherSets. Without it the first publisher set is returned."
            },
            "includeChildCount": {
                "type": "boolean",
                "description": "Set to true to add childCount, the number of direct children Archicad reports, to every item. Defaults to false."
            }
        },
        "additionalProperties": false,
        "required": ["navigatorMapId"]
    })";
}

// NavigatorItem refers back to itself through NavigatorItemArrayItem, which is
// what the children recursion needs. Only the documentation reads this schema -
// see the comment on CommandBase::GetResponseSchema - and its renderer stops at
// a reference it is already resolving, so the cycle is safe here.
GS::Optional<GS::UniString> GetNavigatorItemTreeCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "navigatorItemTree": {
                "$ref": "#/NavigatorItem"
            }
        },
        "additionalProperties": false,
        "required": ["navigatorItemTree"]
    })";
}

GS::ObjectState GetNavigatorItemTreeCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString navigatorMapIdStr;
    parameters.Get ("navigatorMapId", navigatorMapIdStr);

    API_NavigatorMapID mapId = API_PublicViewMap;
    if (navigatorMapIdStr == "ProjectMap")         mapId = API_ProjectMap;
    else if (navigatorMapIdStr == "LayoutBook")    mapId = API_LayoutMap;
    else if (navigatorMapIdStr == "PublisherSets") mapId = API_PublisherSets;

    API_Guid rootGuid = APINULLGuid;
    if (mapId == API_PublisherSets && parameters.Contains ("publisherSetName")) {
        // A project can hold several publisher sets, and the index passed to
        // ACAPI_Navigator_GetNavigatorSet selects between them. Looking the
        // set up by name lets the caller reach any of them, not just the first.
        GS::UniString publisherSetName;
        parameters.Get ("publisherSetName", publisherSetName);

        const auto publisherSetNameGuidTable = GetPublisherSetNameGuidTable ();
        if (!publisherSetNameGuidTable.ContainsKey (publisherSetName)) {
            return CreateErrorResponse (Error, "Not valid publisher set name.");
        }
        rootGuid = publisherSetNameGuidTable.Get (publisherSetName);
    } else {
        API_NavigatorSet navSet = {};
        navSet.mapId = mapId;
        Int32 idx = 0;
        GSErrCode err = ACAPI_Navigator_GetNavigatorSet (&navSet, &idx);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to get navigator set.");
        }
        rootGuid = navSet.rootGuid;
    }

    API_NavigatorItem rootItem = {};
    GSErrCode err = ACAPI_Navigator_GetNavigatorItem (&rootGuid, &rootItem);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get root navigator item.");
    }

    bool includeChildCount = false;
    parameters.Get ("includeChildCount", includeChildCount);

    GS::ObjectState response;
    response.Add ("navigatorItemTree", NavigatorItemToObjectState (rootItem, mapId, includeChildCount));
    return response;
}

// ─── GetSchedules ─────────────────────────────────────────────────────────────

// Collects the Interactive Schedules (API_ScheduleNavItem) below the given
// Project Map item, depth first in navigator order. folderPath holds the names
// of the items between the Project Map root and the schedule. The API does not
// tell an element, component or surface schedule apart, so the folder path is
// the only hint of the kind.
static void CollectSchedules (API_NavigatorItem item, const GS::Array<GS::UniString>& folderPath, GS::Array<GS::ObjectState>& schedules)
{
    item.mapId = API_ProjectMap;

    GS::Array<API_NavigatorItem> children;
    if (ACAPI_Navigator_GetNavigatorChildrenItems (&item, &children) != NoError) {
        return;
    }

    for (const API_NavigatorItem& child : children) {
        if (child.itemType == API_ScheduleNavItem) {
            GS::ObjectState scheduleOS;
            scheduleOS.Add ("navigatorItemId", CreateGuidObjectState (child.guid));
            scheduleOS.Add ("name", GS::UniString (child.uName));
            scheduleOS.Add ("uiId", GS::UniString (child.uiId));
            const auto& folderPathList = scheduleOS.AddList<GS::UniString> ("folderPath");
            for (const GS::UniString& folderName : folderPath) {
                folderPathList (folderName);
            }
            schedules.Push (scheduleOS);
            continue;
        }

        GS::Array<GS::UniString> childFolderPath = folderPath;
        childFolderPath.Push (GS::UniString (child.uName));
        CollectSchedules (child, childFolderPath, schedules);
    }
}

GetSchedulesCommand::GetSchedulesCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetSchedulesCommand::GetName () const
{
    return "GetSchedules";
}

GS::Optional<GS::UniString> GetSchedulesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "schedules": {
                "type": "array",
                "description": "The Interactive Schedules of the Project Map, in navigator order.",
                "items": {
                    "$ref": "#/ScheduleSummary"
                }
            }
        },
        "additionalProperties": false,
        "required": ["schedules"]
    })";
}

GS::ObjectState GetSchedulesCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    API_NavigatorSet navSet = {};
    navSet.mapId = API_ProjectMap;
    Int32 idx = 0;
    GSErrCode err = ACAPI_Navigator_GetNavigatorSet (&navSet, &idx);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the Project Map.");
    }

    API_NavigatorItem rootItem = {};
    err = ACAPI_Navigator_GetNavigatorItem (&navSet.rootGuid, &rootItem);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the root of the Project Map.");
    }

    GS::Array<GS::ObjectState> schedules;
    CollectSchedules (rootItem, GS::Array<GS::UniString> (), schedules);

    GS::ObjectState response;
    const auto& scheduleList = response.AddList<GS::ObjectState> ("schedules");
    for (const GS::ObjectState& scheduleOS : schedules) {
        scheduleList (scheduleOS);
    }
    return response;
}

// ─── GetNavigatorParentItems ──────────────────────────────────────────────────

GetNavigatorParentItemsCommand::GetNavigatorParentItemsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetNavigatorParentItemsCommand::GetName () const
{
    return "GetNavigatorParentItems";
}

GS::Optional<GS::UniString> GetNavigatorParentItemsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "navigatorItemIds": { "$ref": "#/NavigatorItemIds" }
        },
        "additionalProperties": false,
        "required": ["navigatorItemIds"]
    })";
}

GS::Optional<GS::UniString> GetNavigatorParentItemsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "parentItems": {
                "type": "array",
                "description": "The parent of each requested navigator item, in the order of the input, or an error for an item whose parent cannot be read.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/NavigatorParentItem"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": ["parentItems"]
    })";
}

GS::ObjectState GetNavigatorParentItemsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> navigatorItemIds;
    parameters.Get ("navigatorItemIds", navigatorItemIds);

    GS::ObjectState response;
    const auto& parentItems = response.AddList<GS::ObjectState> ("parentItems");

    for (const GS::ObjectState& navItemIdOS : navigatorItemIds) {
        const API_Guid guid = GetGuidFromNavigatorItemIdArrayItem (navItemIdOS);
        if (guid == APINULLGuid) {
            parentItems (CreateErrorResponse (APIERR_BADPARS, "navigatorItemId is corrupt or missing."));
            continue;
        }

        API_NavigatorItem parent = {};
        const GSErrCode err = ACAPI_Navigator_GetNavigatorParentItem (&guid, &parent);
        if (err != NoError) {
            parentItems (CreateErrorResponse (err, "Failed to get the parent of the navigator item."));
            continue;
        }

        // The root of a map has no parent. Report it as an error rather than
        // an item with a null id, whichever way Archicad signals it.
        if (parent.guid == APINULLGuid) {
            parentItems (CreateErrorResponse (APIERR_BADPARS, "The navigator item has no parent."));
            continue;
        }

        GS::ObjectState parentOS;
        parentOS.Add ("navigatorItemId", CreateGuidObjectState (parent.guid));
        parentOS.Add ("type",            NavigatorItemTypeToString (parent.itemType));
        parentOS.Add ("name",            GS::UniString (parent.uName));
        parentItems (parentOS);
    }

    return response;
}

// ─── SetMasterLayoutContext ───────────────────────────────────────────────────

SetMasterLayoutContextCommand::SetMasterLayoutContextCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String SetMasterLayoutContextCommand::GetName () const
{
    return "SetMasterLayoutContext";
}

GS::Optional<GS::UniString> SetMasterLayoutContextCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "layoutDatabaseId": {
                "$ref": "#/DatabaseId"
            }
        },
        "additionalProperties": false,
        "required": ["layoutDatabaseId"]
    })";
}

GS::Optional<GS::UniString> SetMasterLayoutContextCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

void ReleaseMasterLayoutContext ()
{
#ifdef ServerMainVers_2700
    // Without a database it drops the context a previous call set (as the DevKit's
    // Element_Test SetMasterLayoutOnLayoutGuard does); with none set it does nothing.
    ACAPI_Navigator_SetMasterLayoutOnLayout (nullptr);
#endif
}

// ACAPI_Navigator_SetMasterLayoutOnLayout does not assign a master layout to a
// layout. Its DevKit remark: when the current database is a master layout, it
// sets the layout whose values (autotexts, etc.) the master layout shows.
GS::ObjectState SetMasterLayoutContextCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    const API_Guid layoutDatabaseGuid = GetGuidFromArrayItem ("layoutDatabaseId", parameters);
    if (layoutDatabaseGuid == APINULLGuid) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "layoutDatabaseId is corrupt or missing.");
    }

    API_DatabaseInfo currentDb = {};
    GSErrCode err = ACAPI_Database_GetCurrentDatabase (&currentDb);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the current database.");
    }
    if (currentDb.typeID != APIWind_MasterLayoutID) {
        return CreateFailedExecutionResult (APIERR_BADDATABASE, "The current window must be a master layout.");
    }

    API_DatabaseInfo layoutDb = DatabaseIdResolver::Instance ().GetDatabaseWithId (layoutDatabaseGuid);
    err = ACAPI_Window_GetDatabaseInfo (&layoutDb);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to get the database of layoutDatabaseId.");
    }
    if (layoutDb.typeID != APIWind_LayoutID) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "layoutDatabaseId is not the database of a layout.");
    }

    // While a context is set, Archicad answers NoError to another one but keeps the first: drop it first.
    ReleaseMasterLayoutContext ();
    API_DatabaseUnId layoutDatabaseUnId = layoutDb.databaseUnId;
    err = ACAPI_Navigator_SetMasterLayoutOnLayout (&layoutDatabaseUnId);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to set the layout context of the master layout.");
    }

    return CreateSuccessfulExecutionResult ();
#else
    (void) parameters;
    return CreateFailedExecutionResult (APIERR_NOTSUPPORTED, "Available from Archicad 27.");
#endif
}

// ─── Add-on viewpoints ────────────────────────────────────────────────────────

// The Project Map items an add-on creates through the API (roots, groups and
// leaf nodes), read with ACAPI_Navigator_GetNavigatorVP*. They are identified
// by their guid, given as {"viewpointId": {"guid": ...}}.



#ifdef ServerMainVers_2700
static GS::ObjectState CreateViewpointIdArrayItem (const API_Guid& guid)
{
    return GS::ObjectState ("viewpointId", CreateGuidObjectState (guid));
}

static GS::UniString AddOnViewpointTypeToString (API_NavigatorAddOnViewPointTypeID itemType)
{
    switch (itemType) {
        case API_NavigatorAddOnViewPointRootID:  return "Root";
        case API_NavigatorAddOnViewPointGroupID: return "Group";
        case API_NavigatorAddOnViewPointNodeID:  return "Leaf";
        default:                                 return "Undefined";
    }
}
#endif

GetAddOnViewpointRootsCommand::GetAddOnViewpointRootsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetAddOnViewpointRootsCommand::GetName () const
{
    return "GetAddOnViewpointRoots";
}

GS::Optional<GS::UniString> GetAddOnViewpointRootsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "viewpointIds": {
                "type": "array",
                "items": {
                    "$ref": "#/AddOnViewpointIdArrayItem"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "viewpointIds"
        ]
    })";
}

GS::ObjectState GetAddOnViewpointRootsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<API_Guid> rootGuids;
    const GSErrCode err = ACAPI_Navigator_GetNavigatorVPRootGroups (&rootGuids);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the add-on viewpoint roots.");
    }

    GS::ObjectState response;
    const auto& viewpointIds = response.AddList<GS::ObjectState> ("viewpointIds");
    for (const API_Guid& rootGuid : rootGuids) {
        viewpointIds (CreateViewpointIdArrayItem (rootGuid));
    }
    return response;
#else
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "Available from Archicad 27.");
#endif
}

GetAddOnViewpointChildrenCommand::GetAddOnViewpointChildrenCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetAddOnViewpointChildrenCommand::GetName () const
{
    return "GetAddOnViewpointChildren";
}

GS::Optional<GS::UniString> GetAddOnViewpointChildrenCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "viewpointId": {
                "$ref": "#/AddOnViewpointId",
                "description": "The add-on viewpoint root or group to list the children of."
            }
        },
        "additionalProperties": false,
        "required": ["viewpointId"]
    })";
}

GS::Optional<GS::UniString> GetAddOnViewpointChildrenCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "viewpointIds": {
                "type": "array",
                "items": {
                    "$ref": "#/AddOnViewpointIdArrayItem"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "viewpointIds"
        ]
    })";
}

GS::ObjectState GetAddOnViewpointChildrenCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    const API_Guid guid = GetGuidFromArrayItem ("viewpointId", parameters);
    if (guid == APINULLGuid) {
        return CreateErrorResponse (APIERR_BADPARS, "viewpointId is corrupt or missing.");
    }

    GS::Array<API_Guid> childrenGuids;
    const GSErrCode err = ACAPI_Navigator_GetNavigatorVPItemChildren (&guid, &childrenGuids);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to get the children of the add-on viewpoint.");
    }

    GS::ObjectState response;
    const auto& viewpointIds = response.AddList<GS::ObjectState> ("viewpointIds");
    for (const API_Guid& childGuid : childrenGuids) {
        viewpointIds (CreateViewpointIdArrayItem (childGuid));
    }
    return response;
#else
    (void) parameters;
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "Available from Archicad 27.");
#endif
}

GetAddOnViewpointsCommand::GetAddOnViewpointsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String GetAddOnViewpointsCommand::GetName () const
{
    return "GetAddOnViewpoints";
}

GS::Optional<GS::UniString> GetAddOnViewpointsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "viewpointIds": {
                "type": "array",
                "items": {
                    "$ref": "#/AddOnViewpointIdArrayItem"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "viewpointIds"
        ]
    })";
}

GS::Optional<GS::UniString> GetAddOnViewpointsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "viewpoints": {
                "type": "array",
                "description": "The details of each given add-on viewpoint item, in the order of the input, or an error for an item that cannot be read.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AddOnViewpointDetails"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": ["viewpoints"]
    })";
}

GS::ObjectState GetAddOnViewpointsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> viewpointIds;
    parameters.Get ("viewpointIds", viewpointIds);

    GS::ObjectState response;
    const auto& viewpoints = response.AddList<GS::ObjectState> ("viewpoints");

    for (const GS::ObjectState& viewpointIdOS : viewpointIds) {
        const API_Guid guid = GetGuidFromArrayItem ("viewpointId", viewpointIdOS);
        if (guid == APINULLGuid) {
            viewpoints (CreateErrorResponse (APIERR_BADPARS, "viewpointId is corrupt or missing."));
            continue;
        }

        // The struct owns its data handle and disposes of it.
        API_NavigatorAddOnViewPointData viewPointData;
        viewPointData.guid = guid;
        const GSErrCode err = ACAPI_Navigator_GetNavigatorVPItem (&viewPointData);
        if (err != NoError) {
            viewpoints (CreateErrorResponse (err, "Failed to get the add-on viewpoint."));
            continue;
        }

        GS::UniString data;
        if (viewPointData.data != nullptr) {
            data = Base64Converter::Encode (*viewPointData.data, BMGetHandleSize (viewPointData.data));
            data.DeleteAll (GS::UniChar (char ('\n')));
        }

        GS::ObjectState viewpointOS;
        viewpointOS.Add ("viewpointId", CreateGuidObjectState (guid));
        if (viewPointData.parentGuid != APINULLGuid) {
            viewpointOS.Add ("parentViewpointId", CreateGuidObjectState (viewPointData.parentGuid));
        }
        viewpointOS.Add ("itemType",          AddOnViewpointTypeToString (viewPointData.itemType));
        viewpointOS.Add ("displayId",         viewPointData.displayId);
        viewpointOS.Add ("displayName",       viewPointData.displayName);
        viewpointOS.Add ("viewSettingsFlags", static_cast<Int64> (viewPointData.viewSettingsFlags));
        viewpointOS.Add ("data",              data);
        viewpoints (viewpointOS);
    }

    return response;
#else
    (void) parameters;
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "Available from Archicad 27.");
#endif
}

// ─── Creating and changing add-on viewpoints ──────────────────────────────────

#ifdef ServerMainVers_2700
static bool AddOnViewpointTypeFromString (const GS::UniString& itemTypeStr, API_NavigatorAddOnViewPointTypeID& itemType)
{
    if (itemTypeStr == "Root") {
        itemType = API_NavigatorAddOnViewPointRootID;
    } else if (itemTypeStr == "Group") {
        itemType = API_NavigatorAddOnViewPointGroupID;
    } else if (itemTypeStr == "Leaf") {
        itemType = API_NavigatorAddOnViewPointNodeID;
    } else {
        return false;
    }
    return true;
}

// Decodes standard base64 (padding optional, whitespace ignored) into a new
// handle; an empty string gives nullptr. The caller owns the handle.
static bool CreateHandleFromBase64 (const GS::UniString& base64, GSHandle& handle)
{
    handle = nullptr;

    const auto base64CStr = base64.ToCStr (CC_UTF8);
    const char* text = base64CStr.Get ();

    GS::Array<char> bytes;
    UInt32 buffer = 0;
    Int32 bitCount = 0;
    bool paddingReached = false;
    for (const char* c = text; *c != '\0'; ++c) {
        const char ch = *c;
        if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n') {
            continue;
        }
        if (ch == '=') {
            paddingReached = true;
            continue;
        }
        if (paddingReached) {
            return false;
        }

        UInt32 value = 0;
        if (ch >= 'A' && ch <= 'Z') {
            value = static_cast<UInt32> (ch - 'A');
        } else if (ch >= 'a' && ch <= 'z') {
            value = static_cast<UInt32> (ch - 'a' + 26);
        } else if (ch >= '0' && ch <= '9') {
            value = static_cast<UInt32> (ch - '0' + 52);
        } else if (ch == '+') {
            value = 62;
        } else if (ch == '/') {
            value = 63;
        } else {
            return false;
        }

        buffer = ((buffer << 6) | value) & 0xFFFFFF;
        bitCount += 6;
        if (bitCount >= 8) {
            bitCount -= 8;
            bytes.Push (static_cast<char> ((buffer >> bitCount) & 0xFF));
        }
    }
    // A single leftover character carries fewer than 8 bits: not valid base64.
    if (bitCount >= 6) {
        return false;
    }

    if (bytes.IsEmpty ()) {
        return true;
    }

    handle = BMAllocateHandle (static_cast<GSSize> (bytes.GetSize ()), ALLOCATE_CLEAR, 0);
    if (handle == nullptr) {
        return false;
    }
    for (UIndex i = 0; i < bytes.GetSize (); ++i) {
        (*handle)[i] = bytes[i];
    }
    return true;
}

// Sets the fields given in the item (displayId, displayName, viewSettingsFlags,
// data) on viewPointData and leaves the others. Returns an error message for an
// invalid value, an empty string otherwise.
static GS::UniString ApplyAddOnViewpointFields (const GS::ObjectState& item, API_NavigatorAddOnViewPointData& viewPointData)
{
    GS::UniString displayId;
    if (item.Get ("displayId", displayId)) {
        viewPointData.displayId = displayId;
    }

    GS::UniString displayName;
    if (item.Get ("displayName", displayName)) {
        viewPointData.displayName = displayName;
    }

    Int64 viewSettingsFlags = 0;
    if (item.Get ("viewSettingsFlags", viewSettingsFlags)) {
        if (viewSettingsFlags < 0 || viewSettingsFlags > static_cast<Int64> (0xFFFFFFFFu)) {
            return "viewSettingsFlags must be between 0 and 4294967295.";
        }
        viewPointData.viewSettingsFlags = static_cast<UInt32> (viewSettingsFlags);
    }

    GS::UniString data;
    if (item.Get ("data", data)) {
        GSHandle dataHandle = nullptr;
        if (!CreateHandleFromBase64 (data, dataHandle)) {
            return "data is not valid base64.";
        }
        // The struct owns its data handle and disposes of it.
        BMKillHandle (&viewPointData.data);
        viewPointData.data = dataHandle;
    }

    return GS::UniString ();
}
#endif

CreateAddOnViewpointsCommand::CreateAddOnViewpointsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String CreateAddOnViewpointsCommand::GetName () const
{
    return "CreateAddOnViewpoints";
}

GS::Optional<GS::UniString> CreateAddOnViewpointsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "viewpoints": {
                "type": "array",
                "description": "The add-on viewpoint items to create. The identifier of a new root or group is only known from the response, so create the parents in an earlier call.",
                "items": { "$ref": "#/AddOnViewpointCreationData" }
            }
        },
        "additionalProperties": false,
        "required": ["viewpoints"]
    })";
}

GS::Optional<GS::UniString> CreateAddOnViewpointsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "viewpoints": {
                "type": "array",
                "description": "The identifier of each created item, in the order of the input, or an error for an item that could not be created.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/AddOnViewpointIdArrayItem"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": ["viewpoints"]
    })";
}

GS::ObjectState CreateAddOnViewpointsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> items;
    parameters.Get ("viewpoints", items);

    GS::ObjectState response;
    const auto& viewpoints = response.AddList<GS::ObjectState> ("viewpoints");

    for (const GS::ObjectState& item : items) {
        GS::UniString itemTypeStr;
        item.Get ("itemType", itemTypeStr);

        // The struct owns its data handle and disposes of it. Its guid stays
        // APINULLGuid, so Archicad generates the guid of the new item.
        API_NavigatorAddOnViewPointData viewPointData;
        if (!AddOnViewpointTypeFromString (itemTypeStr, viewPointData.itemType)) {
            viewpoints (CreateErrorResponse (APIERR_BADPARS, "itemType must be Root, Group or Leaf."));
            continue;
        }

        if (viewPointData.itemType != API_NavigatorAddOnViewPointRootID) {
            viewPointData.parentGuid = GetGuidFromArrayItem ("parentViewpointId", item);
            if (viewPointData.parentGuid == APINULLGuid) {
                viewpoints (CreateErrorResponse (APIERR_BADPARS, "parentViewpointId is corrupt or missing; a group or a leaf node needs it."));
                continue;
            }
        }

        const GS::UniString fieldError = ApplyAddOnViewpointFields (item, viewPointData);
        if (!fieldError.IsEmpty ()) {
            viewpoints (CreateErrorResponse (APIERR_BADPARS, fieldError));
            continue;
        }

        const GSErrCode err = ACAPI_Navigator_CreateNavigatorVPItem (&viewPointData);
        if (err == APIERR_NOACCESSRIGHT) {
            viewpoints (CreateErrorResponse (err, "Roots and groups can't be created in a Teamwork project."));
            continue;
        }
        if (err != NoError) {
            viewpoints (CreateErrorResponse (err, "Failed to create the add-on viewpoint."));
            continue;
        }
        // Archicad answers NoError and creates nothing for a parent that is
        // not an add-on viewpoint; the guid of the new item then stays null.
        if (viewPointData.guid == APINULLGuid) {
            viewpoints (CreateErrorResponse (APIERR_BADPARS, "Archicad did not create the add-on viewpoint; check that parentViewpointId is an existing add-on viewpoint."));
            continue;
        }

        viewpoints (CreateViewpointIdArrayItem (viewPointData.guid));
    }

    return response;
#else
    (void) parameters;
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "Available from Archicad 27.");
#endif
}

ChangeAddOnViewpointsCommand::ChangeAddOnViewpointsCommand () :
    CommandBase (CommonSchema::Used)
{}

GS::String ChangeAddOnViewpointsCommand::GetName () const
{
    return "ChangeAddOnViewpoints";
}

GS::Optional<GS::UniString> ChangeAddOnViewpointsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "viewpoints": {
                "type": "array",
                "description": "The add-on viewpoint items to change. Only the given fields are changed.",
                "items": {
                    "$ref": "#/AddOnViewpointModificationData"
                }
            }
        },
        "additionalProperties": false,
        "required": ["viewpoints"]
    })";
}

GS::Optional<GS::UniString> ChangeAddOnViewpointsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": {
                "$ref": "#/ExecutionResults"
            }
        },
        "additionalProperties": false,
        "required": ["executionResults"]
    })";
}

GS::ObjectState ChangeAddOnViewpointsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2700
    GS::Array<GS::ObjectState> items;
    parameters.Get ("viewpoints", items);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    for (const GS::ObjectState& item : items) {
        const API_Guid guid = GetGuidFromArrayItem ("viewpointId", item);
        if (guid == APINULLGuid) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "viewpointId is corrupt or missing."));
            continue;
        }

        // Read the item first, so the fields that are not given keep their
        // values. The struct owns its data handle and disposes of it.
        API_NavigatorAddOnViewPointData viewPointData;
        viewPointData.guid = guid;
        GSErrCode err = ACAPI_Navigator_GetNavigatorVPItem (&viewPointData);
        if (err != NoError) {
            executionResults (CreateFailedExecutionResult (err, "Failed to get the add-on viewpoint."));
            continue;
        }

        const GS::UniString fieldError = ApplyAddOnViewpointFields (item, viewPointData);
        if (!fieldError.IsEmpty ()) {
            executionResults (CreateFailedExecutionResult (APIERR_BADPARS, fieldError));
            continue;
        }

        err = ACAPI_Navigator_ChangeNavigatorVPItem (&viewPointData);
        if (err == APIERR_NOACCESSRIGHT) {
            executionResults (CreateFailedExecutionResult (err, "Roots and groups can't be changed in a Teamwork project."));
            continue;
        }
        if (err != NoError) {
            executionResults (CreateFailedExecutionResult (err, "Failed to change the add-on viewpoint."));
            continue;
        }

        executionResults (CreateSuccessfulExecutionResult ());
    }

    return response;
#else
    (void) parameters;
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "Available from Archicad 27.");
#endif
}
