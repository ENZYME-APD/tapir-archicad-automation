#include "ElementCreationCommands.hpp"
#include "ExtendedElementCommands.hpp"
#include "LibraryPartParameters.hpp"
#include "ObjectState.hpp"
#include "MigrationHelper.hpp"
#include "NotificationCommands.hpp"
#include "Base64Converter.hpp"
#include "File.hpp"
#include "Location.hpp"
#include "MissingIndices.hpp"
#include "PolygonGeometry.hpp"
#ifdef ServerMainVers_2900
#include "ACAPI/Favorite.hpp"
#include "FileSystem.hpp"
#include "Folder.hpp"
#endif

#include <memory>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

CreateElementsCommandBase::CreateElementsCommandBase (const GS::String& commandNameIn, API_ElemTypeID elemTypeIDIn, const GS::String& arrayFieldNameIn)
    : CommandBase (CommonSchema::Used)
    , commandName (commandNameIn)
    , elemTypeID (elemTypeIDIn)
    , arrayFieldName (arrayFieldNameIn)
{
}

GS::String CreateElementsCommandBase::GetName () const
{
    return commandName;
}

GS::Optional<GS::UniString> CreateElementsCommandBase::GetRawResponseSchema () const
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

GS::Optional<GS::ObjectState> CreateElementsCommandBase::CreateElement (API_Element& element, API_ElementMemo& memo, const GS::ObjectState& parameters) const
{
    const API_Element requestedElement = element;
    const GSErrCode err = ACAPI_Element_Create (&element, &memo);
    if (err != NoError) {
        return CreateFailureResponse (err, requestedElement, memo, parameters);
    }
    return {};
}

GS::ObjectState CreateElementsCommandBase::CreateFailureResponse (GSErrCode err, const API_Element& requestedElement, const API_ElementMemo& memo, const GS::ObjectState& parameters) const
{
    const GS::UniString context = GetCreateFailureContext (requestedElement, memo, parameters) + GetMissingIndicesOfNewElement (err, requestedElement, &memo, nullptr, &parameters);
    return CreateErrorResponse (err, "Failed to create new " + GetElementTypeNonLocalizedName (elemTypeID) + (context.IsEmpty () ? GS::UniString () : GS::UniString (".") + context));
}

// The element types of these Create* commands that exist only in the model (floor plan and 3D),
// never in a worksheet, detail, layout, section or 3D Document. Objects and lamps are left out:
// they can also be placed in a 2D database (their databaseId).
static bool IsFloorPlanOnlyModelElementType (API_ElemTypeID elemTypeID)
{
    switch (elemTypeID) {
        case API_WallID:
        case API_BeamID:
        case API_StairID:
        case API_ShellID:
        case API_SkylightID:
        case API_ColumnID:
        case API_SlabID:
        case API_ZoneID:
        case API_MeshID:
        case API_RailingID:
        case API_CurtainWallID:
            return true;
        default:
            return false;
    }
}

// Objects and lamps are placed in the floor plan, or as 2D symbols in a worksheet, a detail or a
// layout (#2018), but not in a model view's own database. Created without a databaseId while an
// elevation was the current database, a chair asked for on story 1 at z 3.5 came out on story 0 at
// z 0 with a success, and stayed there for MoveElements and ModifyObjects (#4365). So from a
// section, an elevation, an interior elevation or a 3D Document they are created on the floor plan,
// as the model elements above are.
static bool IsObjectCreatedOnFloorPlanFrom (API_ElemTypeID elemTypeID, API_WindowTypeID databaseTypeID)
{
    if (elemTypeID != API_ObjectID && elemTypeID != API_LampID) {
        return false;
    }
    switch (databaseTypeID) {
        case APIWind_SectionID:
        case APIWind_ElevationID:
        case APIWind_InteriorElevationID:
        case APIWind_DocumentFrom3DID:
            return true;
        default:
            return false;
    }
}

#ifdef ServerMainVers_2900

// A Railing favorite through the Archicad 29 favorite API. ACAPI_Favorite_Get gives out a railing favorite without
// its parts: no subelements and no GDL parameters of its posts, rails, panels and balusters, so applied through
// ACAPI_Element_ChangeDefaults a glass railing favorite became a post-and-rail railing without panels, and the
// railings created from the metal railing favorites were gone after the command (confirmed live on Archicad 29).
// ElementDefault::SetAsArchicadDefault makes the whole favorite the Railing tool default, as choosing it in the
// Favorites palette does. The classifications, categories and properties of the favorite are applied as for the
// other element types.
static GSErrCode ApplyRailingFavoriteToDefaults (const GS::UniString& favoriteName)
{
    const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
    const auto favorite = manager.GetFavoriteByName (favoriteName);
    if (favorite.IsErr ()) {
        return favorite.UnwrapErr ().kind;
    }
    const auto elementType = favorite.Unwrap ().GetElementType ();
    if (elementType.IsErr () || GetElemTypeId (elementType.Unwrap ()) != API_RailingID) {
        return APIERR_REFUSEDPAR;
    }
    const auto elementDefault = favorite.Unwrap ().GetElementDefault ();
    if (elementDefault.IsErr ()) {
        return elementDefault.UnwrapErr ().kind;
    }
    const auto setResult = elementDefault.Unwrap ().SetAsArchicadDefault ();
    if (setResult.IsErr ()) {
        return setResult.UnwrapErr ().kind;
    }

    API_Favorite oldFavorite (favoriteName);
    oldFavorite.properties.New ();
    oldFavorite.classifications.New ();
    oldFavorite.elemCategoryValues.New ();
    if (ACAPI_Favorite_Get (&oldFavorite) == NoError) {
        for (const GS::Pair<API_Guid, API_Guid>& pair : *oldFavorite.classifications) {
            TAPIR_Element_AddClassificationItemDefault (oldFavorite.element.header, pair.second);
        }
        for (const API_ElemCategoryValue& categoryValue : *oldFavorite.elemCategoryValues) {
            TAPIR_Element_SetCategoryValueDefault (oldFavorite.element.header, categoryValue);
        }
        TAPIR_Element_SetPropertiesOfDefaultElem (oldFavorite.element.header, *oldFavorite.properties);
    }
    return NoError;
}

// The Railing tool defaults, kept in a temporary favorite while a railing favorite is the tool default, so they can
// be put back the way choosing a favorite in the Favorites palette sets them. ACAPI_Element_ChangeDefaults with
// the defaults read before did not undo ApplyRailingFavoriteToDefaults: after one CreateRailings with favoriteName,
// railings from the tool defaults came without baluster sets and a railing made from them could not be read back
// once it was made a favorite (confirmed live on Archicad 30 INT, build 3001). Save makes the favorite from the
// defaults read by ACAPI_Element_GetDefaults, as CreateFavoritesFromElements makes one from a railing; the
// favorite is deleted again when the keeper goes out of scope.
class RailingDefaultsKeeper {
public:
    RailingDefaultsKeeper () = default;
    RailingDefaultsKeeper (const RailingDefaultsKeeper&) = delete;
    RailingDefaultsKeeper& operator= (const RailingDefaultsKeeper&) = delete;

    ~RailingDefaultsKeeper ()
    {
        if (saved) {
            ACAPI_Favorite_Delete (name);
        }
    }

    bool Save (const API_Element& defaults, const API_ElementMemo& defaultsMemo)
    {
        GS::Guid guid;
        guid.Generate ();
        name = "Tapir temporary Railing defaults " + guid.ToUniString ();
        API_Favorite favorite (name);
        favorite.element = defaults;
        favorite.memo = defaultsMemo;   // the handles stay the caller's: ACAPI_Favorite_Create copies them
        saved = ACAPI_Favorite_Create (favorite) == NoError;
        return saved;
    }

    bool IsSaved () const { return saved; }

    GSErrCode Restore () const
    {
        const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
        const auto favorite = manager.GetFavoriteByName (name);
        if (favorite.IsErr ()) {
            return favorite.UnwrapErr ().kind;
        }
        const auto elementDefault = favorite.Unwrap ().GetElementDefault ();
        if (elementDefault.IsErr ()) {
            return elementDefault.UnwrapErr ().kind;
        }
        const auto setResult = elementDefault.Unwrap ().SetAsArchicadDefault ();
        return setResult.IsErr () ? setResult.UnwrapErr ().kind : NoError;
    }

private:
    GS::UniString name;
    bool saved = false;
};

// The numbers of rails and handrails of a railing favorite. The Archicad API gives them out nowhere: the favorite
// is exported as XML into a temporary folder and its XMLTag_NRails and XMLTag_NHandrails are read.
static bool GetRailingFavoriteRailCounts (const GS::UniString& favoriteName, int& nRails, int& nHandrails)
{
    nRails = -1;
    nHandrails = -1;
    const ACAPI::Favorite::FavoriteManager manager = ACAPI::Favorite::GetFavoriteManager ();
    const auto favorite = manager.GetFavoriteByName (favoriteName);
    if (favorite.IsErr ()) {
        return false;
    }
    IO::Location folder;
    if (IO::fileSystem.GetSpecialLocation (IO::FileSystem::TemporaryFolder, &folder) != NoError) {
        return false;
    }
    folder.AppendToLocal (IO::Name ("Tapir"));
    folder.AppendToLocal (IO::Name ("RailingFavorite"));
    // IO::Location, IO::Folder and IO::File throughout, so a temporary folder with non-ASCII characters works on
    // every platform (a UTF-8 std::filesystem::path is read in the ANSI code page on Windows).
    IO::fileSystem.Delete (folder);
    if (IO::fileSystem.CreateFolderTree (folder) != NoError) {
        return false;
    }
    if (!manager.ExportFavorites ({ favorite.Unwrap () }, folder).IsErr ()) {
        const IO::Folder exportFolder (folder);
        exportFolder.Enumerate ([&] (const IO::Name& name, bool isFolder) {
            if (isFolder || !name.GetExtension ().IsEqual ("xml", CaseInsensitive)) {
                return;
            }
            IO::File file (IO::Location (folder, name), IO::File::OnNotFound::Fail);
            USize length = 0;
            if (file.GetStatus () != NoError || file.Open (IO::File::OpenMode::ReadMode) != NoError) {
                return;
            }
            std::string text;
            if (file.GetDataLength (&length) == NoError && length > 0) {
                text.resize (length);
                if (file.ReadBin (&text[0], length) != NoError) {
                    text.clear ();
                }
            }
            file.Close ();
            const auto readCount = [&text] (const char* tag) {
                const std::string open = std::string ("<") + tag + ">";
                const size_t pos = text.find (open);
                return pos == std::string::npos ? -1 : std::atoi (text.c_str () + pos + open.size ());
            };
            nRails = readCount ("XMLTag_NRails");
            nHandrails = readCount ("XMLTag_NHandrails");
        });
    }
    IO::fileSystem.Delete (folder);
    return nRails >= 0 && nHandrails >= 0;
}

template <typename T>
static GSSize GetRailingMemoArraySize (const T* ptr)
{
    return ptr == nullptr ? 0 : BMGetPtrSize (reinterpret_cast<GSConstPtr> (ptr)) / static_cast<GSSize> (sizeof (T));
}

// The GDL parameters of the parts of the Railing tool default, for ACAPI_Element_CreateExt. ACAPI_Element_Create
// takes only the structure of the parts from the tool default and gives every part the parameters of its library
// part (confirmed live: the glass panels of a favorite came with the fixings of Railing Panel.gsm). Archicad gives
// the parameters of each kind of part through ACAPI_Element_GetDefaultsExt, but it crashes when it is asked for a
// kind the default has none of (confirmed live: an inner post of a glass railing, a handrail of a metal one), so
// only the kinds the favorite has are asked for: posts when the default post has a library part, the top rail when
// it is visible, rails and handrails by the numbers of the favorite, and inner posts, panels and balusters by the
// subelement arrays of the defaults memo. A part kind that answers no parameters is left out. The caller disposes
// the memos of the returned subelements.
static GS::Array<API_SubElement> GetRailingPartDefaults (const API_Element& element, const API_ElementMemo& memo, int nRails, int nHandrails)
{
    const API_RailingType& railing = element.railing;
    struct PartKind { API_SubElementType subType; API_ElemTypeID typeId; GSSize count; };
    const PartKind kinds[] = {
        { APISubElement_RailingPost,      API_RailingPostID,      railing.defNode.defPost.symbID != APINULLGuid ? 1 : 0 },
        { APISubElement_RailingToprail,   API_RailingToprailID,   railing.defSegment.defToprail.visible ? 1 : 0 },
        { APISubElement_RailingHandrail,  API_RailingHandrailID,  nHandrails > 0 ? 1 : 0 },
        { APISubElement_RailingRail,      API_RailingRailID,      nRails > 0 ? 1 : 0 },
        { APISubElement_RailingInnerPost, API_RailingInnerPostID, GetRailingMemoArraySize (memo.railingInnerPosts) },
        { APISubElement_RailingPanel,     API_RailingPanelID,     GetRailingMemoArraySize (memo.railingPanels) },
        { APISubElement_RailingBaluster,  API_RailingBalusterID,  GetRailingMemoArraySize (memo.railingBalusters) },
    };
    GS::Array<API_SubElement> partDefaults;
    for (const PartKind& kind : kinds) {
        for (GSSize i = 0; i < kind.count; ++i) {
            API_Element defaults = {};
            defaults.header.type = API_RailingID;
            API_ElementMemo defaultsMemo = {};
            API_SubElement part = {};
            part.subType = kind.subType;
            part.subIndex = static_cast<Int32> (i);
            part.subElem.header.type = kind.typeId;
            const GSErrCode err = ACAPI_Element_GetDefaultsExt (&defaults, &defaultsMemo, 1, &part);
            ACAPI_DisposeElemMemoHdls (&defaultsMemo);
            if (err == NoError && part.memo.params != nullptr) {
                ACAPI_ELEMENT_MASK_SETFULL (part.mask);
                partDefaults.Push (part);
            } else {
                ACAPI_DisposeElemMemoHdls (&part.memo);
            }
        }
    }
    return partDefaults;
}

// Creates a railing from the Railing tool default that favoriteName was made (ApplyRailingFavoriteToDefaults), with
// the GDL parameters of its parts. Without the numbers of rails and handrails of the favorite, or when Archicad
// refuses the parameters, it is created as ACAPI_Element_Create creates it.
static GSErrCode CreateRailingFromFavoriteDefaults (const GS::UniString& favoriteName, API_Element& element, API_ElementMemo& memo)
{
    int nRails = 0;
    int nHandrails = 0;
    if (!GetRailingFavoriteRailCounts (favoriteName, nRails, nHandrails)) {
        return ACAPI_Element_Create (&element, &memo);
    }
    GS::Array<API_SubElement> partDefaults = GetRailingPartDefaults (element, memo, nRails, nHandrails);
    const GS::OnExit disposePartDefaults ([&partDefaults] () {
        for (API_SubElement& part : partDefaults) {
            ACAPI_DisposeElemMemoHdls (&part.memo);
        }
    });
    if (partDefaults.IsEmpty ()) {
        return ACAPI_Element_Create (&element, &memo);
    }
    const API_Element requested = element;
    const GSErrCode err = ACAPI_Element_CreateExt (&element, &memo, partDefaults.GetSize (), partDefaults.GetContent ());
    if (err == NoError) {
        return NoError;
    }
    element = requested;
    return ACAPI_Element_Create (&element, &memo);
}

#endif

GS::ObjectState	CreateElementsCommandBase::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> dataArray;
    parameters.Get (arrayFieldName, dataArray);

    GS::ObjectState response;
    // The answers of the items, added to the response at the end, so a new element whose settings
    // Archicad dropped when the undoable command ended can still fail its item (#3693).
    GS::Array<GS::ObjectState> elementResults;
    const auto elements = [&elementResults] (const GS::ObjectState& result) { elementResults.Push (result); };
    struct AfterCommandCheck {
        UIndex                  resultIndex;
        API_Guid                guid;
        const GS::ObjectState*  data;
    };
    GS::Array<AfterCommandCheck> afterCommandChecks;

    const GS::UniString elemTypeName = GetElementTypeNonLocalizedName (elemTypeID);
    const Stories stories = GetStories ();
    // Whether the items of this command take a layerIndex, so the error for a missing default layer
    // can tell to pass one (CreateRailings and CreateCurtainWalls have none).
    const GS::Optional<GS::UniString> inputSchema = GetInputParametersSchema ();
    const bool takesLayerIndex = inputSchema.HasValue () && inputSchema.Get ().Contains ("\"layerIndex\"");

    // Optional top-level "databaseId" of the 2D Create* commands (#1602) and of CreateObjects
    // and CreateLamps (#2018, e.g. a legend of symbols in a worksheet): the elements are
    // created in that database (a worksheet, a detail, a layout, ...) instead of the current
    // one, and the current database is switched back afterwards, so the front window stays.
    // Only the commands whose schema names it receive it. The switch happens inside the
    // undoable command, as CopyElementsToDatabase does it.
    const GS::ObjectState* databaseIdOs = parameters.Get ("databaseId");
    API_DatabaseInfo startingDatabase = {};
    if (databaseIdOs != nullptr) {
        API_WindowInfo startingWindow = {};
        const bool hasStartingWindow = ACAPI_Window_GetCurrentWindow (&startingWindow) == NoError;
        if (OpenDatabaseIfNeverOpened (GetGuidFromObjectState (*databaseIdOs)) && hasStartingWindow) {
            ACAPI_Database_ChangeCurrentDatabase (&startingWindow);
            ACAPI_Window_ChangeWindow (&startingWindow);
        }
        const GSErrCode currentErr = ACAPI_Database_GetCurrentDatabase (&startingDatabase);
        if (currentErr != NoError) {
            return CreateErrorResponse (currentErr, "Failed to get the current database.");
        }
    }
    GSErrCode databaseErr = NoError;
    GS::UniString databaseRefusal;

    // Model elements that only live on the floor plan (and in the 3D window) cannot be created
    // while a 2D database is current: from a 3D Document, ACAPI_Element_Create refused
    // CreateMeshes, while the identical request worked once the floor plan was active (#2956).
    // So, as CreateWindows and CreateDoors do (#532, SwitchCurrentDatabaseToFloorPlan), the
    // CURRENT DATABASE - not the visible window - is switched to the floor plan around the
    // create and put back on every exit path. From the floor plan and the 3D window nothing is
    // touched, so the path that worked stays exactly as it was.
    API_DatabaseInfo modelPreviousDatabase = {};
    bool modelDatabaseSwitched = false;
    const GS::OnExit restoreModelDatabase ([&] () {
        if (modelDatabaseSwitched) {
            ACAPI_Database_ChangeCurrentDatabase (&modelPreviousDatabase);
        }
    });
    if (databaseIdOs == nullptr) {
        API_DatabaseInfo currentDatabase = {};
        if (ACAPI_Database_GetCurrentDatabase (&currentDatabase) == NoError &&
            ((IsFloorPlanOnlyModelElementType (elemTypeID) &&
              currentDatabase.typeID != APIWind_FloorPlanID &&
              currentDatabase.typeID != APIWind_3DModelID) ||
             IsObjectCreatedOnFloorPlanFrom (elemTypeID, currentDatabase.typeID)))
        {
            const GSErrCode switchErr = SwitchCurrentDatabaseToFloorPlan (modelPreviousDatabase, modelDatabaseSwitched);
            if (switchErr != NoError) {
                return CreateErrorResponse (switchErr, "Failed to activate the floor plan database, which is needed to create a " +
                    elemTypeName + ", so nothing was created. Activate the floor plan in Archicad and run the command again.");
            }
        }
    }

    API_NotifyElementType notification = {};
    notification.notifID = APINotifyElement_BeginEvents;
    AddElementNotificationClientCommand::ElementEventHandlerProc (&notification);
    // Also when the body throws inside a batch's undo step (CallUndoableCommand passes the
    // exception on there, to the batch).
    const GS::OnExit endEvents ([] () {
        API_NotifyElementType endNotification = {};
        endNotification.notifID = APINotifyElement_EndEvents;
        AddElementNotificationClientCommand::ElementEventHandlerProc (&endNotification);
    });

    // Whether Archicad ran the body: a refused undoable command (APIERR_REFUSEDCMD, e.g. one opened
    // inside another of this add-on) does not, and the command answered an empty "elements" list
    // as if nothing had been asked (#1820).
    bool bodyRan = false;
    const GSErrCode undoErr = CallUndoableCommand ("Create " + elemTypeName, [&] () -> GSErrCode {
        bodyRan = true;
        if (databaseIdOs != nullptr) {
            databaseErr = ChangeCurrentDatabaseTo (GetGuidFromObjectState (*databaseIdOs));
            if (databaseErr != NoError) {
                ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
                return NoError;
            }
        }
        const GS::OnExit databaseGuard ([&] () {
            if (databaseIdOs != nullptr) {
                ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
            }
        });

        // A type that cannot be placed in the target database is refused here, before anything is
        // created: Archicad put a level dimension asked for in a section or 3D Document on the floor
        // plan and answered success (#3250).
        API_DatabaseInfo targetDatabase = {};
        if (ACAPI_Database_GetCurrentDatabase (&targetDatabase) == NoError) {
            databaseRefusal = GetDatabaseRefusal (targetDatabase);
            if (!databaseRefusal.IsEmpty ()) {
                return NoError;
            }
        }

        API_Element element = {};
        API_ElementMemo memo = {};
        const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });

#ifdef ServerMainVers_2600
        element.header.type   = elemTypeID;
#else
        element.header.typeID = elemTypeID;
#endif
        GSErrCode err = NoError;

        bool savedAutoTextFlag = false;
        const bool autoTextFlagRead = ACAPI_AutoText_GetAutoTextFlag (&savedAutoTextFlag) == NoError;
        bool setAutoTextFlag = false;
        if (autoTextFlagRead) {
            ACAPI_AutoText_ChangeAutoTextFlag (&setAutoTextFlag);
        }

        // Per-item "favoriteName" support. Favorites can only be applied through the
        // tool defaults, which are global and outlive the command, so the defaults are
        // snapshotted here and restored at the end - and also before any item that does
        // NOT name a favorite, otherwise it would silently inherit the favorite of the
        // item before it. Untouched (no allocation, no API traffic) when no item names
        // a favorite, which keeps the common path exactly as it was.
        const bool anyFavoriteName = [&] () {
            for (const GS::ObjectState& data : dataArray) {
                GS::UniString name;
                if (data.Get ("favoriteName", name) && !name.IsEmpty ()) {
                    return true;
                }
            }
            return false;
        } ();

        API_Element defaultsSnapshot = element;
        API_ElementMemo defaultsSnapshotMemo = {};
        const GS::OnExit snapshotGuard ([&] () {
            if (anyFavoriteName) {
                ACAPI_DisposeElemMemoHdls (&defaultsSnapshotMemo);
            }
        });
        if (anyFavoriteName) {
            ACAPI_Element_GetDefaults (&defaultsSnapshot, &defaultsSnapshotMemo);
        }
#ifdef ServerMainVers_2900
        // Railing defaults are put back through a temporary favorite (see RailingDefaultsKeeper).
        RailingDefaultsKeeper railingDefaults;
        if (anyFavoriteName && elemTypeID == API_RailingID) {
            railingDefaults.Save (defaultsSnapshot, defaultsSnapshotMemo);
        }
#endif
        const auto restoreDefaults = [&] () {
#ifdef ServerMainVers_2900
            if (railingDefaults.IsSaved () && railingDefaults.Restore () == NoError) {
                return;
            }
#endif
            API_Element restoreMask;
            ACAPI_ELEMENT_MASK_SETFULL (restoreMask);
            ACAPI_Element_ChangeDefaults (&defaultsSnapshot, &defaultsSnapshotMemo, &restoreMask);
        };
        bool favoriteApplied = false;

        for (const GS::ObjectState& data : dataArray) {
            // The layer of the item's favorite when the project does not have it (#4108).
            Int32 favoriteMissingLayer = 0;
            if (anyFavoriteName) {
                GS::UniString favoriteName;
                const bool hasFavoriteName = data.Get ("favoriteName", favoriteName) && !favoriteName.IsEmpty ();
                if (hasFavoriteName) {
#ifdef ServerMainVers_2900
                    const GSErrCode favoriteErr = elemTypeID == API_RailingID
                        ? ApplyRailingFavoriteToDefaults (favoriteName)
                        : ApplyFavoriteToElementDefaults (favoriteName, elemTypeID, &favoriteMissingLayer);
#else
                    const GSErrCode favoriteErr = ApplyFavoriteToElementDefaults (favoriteName, elemTypeID, &favoriteMissingLayer);
#endif
                    if (favoriteErr != NoError) {
                        elements (CreateErrorResponse (favoriteErr,
                            "Failed to apply favoriteName '" + favoriteName + "' to the " + elemTypeName + " defaults: " +
                            GetApplyFavoriteFailureReason (favoriteErr, elemTypeName) + "."));
                        continue;
                    }
                    favoriteApplied = true;
                } else if (favoriteApplied) {
                    restoreDefaults ();
                    favoriteApplied = false;
                }
            }

            // Every item starts from the (favorite-applied or restored) tool defaults.
            // SetTypeSpecificParameters only writes the fields the item actually names,
            // so without this the previous item's values survive into this one: confirmed
            // live that CreateBeams with [{slantAngle: 0.3}, {}] slants BOTH beams, and
            // CreateWalls with [{arcAngle: 0.5}, {}] curves both walls.
            ACAPI_DisposeElemMemoHdls (&memo);
            memo = {};
            element = {};
#ifdef ServerMainVers_2600
            element.header.type   = elemTypeID;
#else
            element.header.typeID = elemTypeID;
#endif
            err = ACAPI_Element_GetDefaults (&element, &memo);
            if (err != NoError) {
                elements (CreateErrorResponse (err, "Failed to read the " + elemTypeName + " defaults."));
                continue;
            }
            if (favoriteMissingLayer != 0) {
                // The favorite was applied on the Archicad Layer only because its own layer is gone:
                // put that layer back, so the item's layerIndex replaces it, or the check below
                // refuses the item naming the favorite and its layer.
                element.header.layer = ACAPI_CreateAttributeIndex (favoriteMissingLayer);
            }
            auto os = SetTypeSpecificParameters (element, memo, stories, data);
            if (os.HasValue ()) {
                elements (*os);
                continue;
            }
            // A template can keep tool defaults (or a favorite) on a layer the project does not
            // have, and Archicad then refuses the new element with APIERR_BADINDEX (#3738): name
            // that layer and where it came from, and create nothing.
            const GS::Optional<GS::ObjectState> missingLayer = GetMissingDefaultLayerError (element.header, &data, takesLayerIndex);
            if (missingLayer.HasValue ()) {
                elements (*missingLayer);
                continue;
            }

            // Archicad creates an element on a hidden layer (the layer of the tool defaults, a
            // favorite or layerIndex), but then refuses to write its id and to delete it again,
            // so the element would stay with an automatic id while the item answers that it was
            // not created (#2632). Refuse such an item before anything is created.
            // Moving it to a requested drawIndex is refused there the same way (#3496).
            GS::UniString id;
            const bool hasId = data.Get ("id", id);
            Int32 drawIndex = 0;
            double drawIndexValue = 0.0;
            bool hasDrawIndex = data.Get ("drawIndex", drawIndex);
            if (!hasDrawIndex && data.Get ("drawIndex", drawIndexValue)) {
                drawIndex = static_cast<Int32> (std::floor (drawIndexValue));
                hasDrawIndex = true;
            }
            if (hasDrawIndex && elemTypeID == API_SkylightID) {
                // Openings stay at level 7 or above, and reach a level above 7 only by moving their
                // host (SetDetailsOfElements does that); a new skylight is not moved here.
                elements (CreateErrorResponse (APIERR_BADPARS, "The " + elemTypeName + " was not created: drawIndex is not supported for skylights. Set it afterwards with SetDetailsOfElements."));
                continue;
            }
            if (hasId || hasDrawIndex) {
                GS::UniString layerReason;
                err = GetLayerChangeError (element.header.layer, layerReason);
                if (err != NoError) {
                    const GS::UniString notSettable = hasId && hasDrawIndex ? GS::UniString ("its id and drawIndex cannot be set")
                        : (hasId ? GS::UniString ("its id cannot be set") : GS::UniString ("its drawIndex cannot be set"));
                    elements (CreateErrorResponse (err, "The " + elemTypeName + " was not created, because " + layerReason +
                        ", so " + notSettable + ". Show or unlock the layer, or give the layerIndex of a visible, unlocked layer."));
                    continue;
                }
            }

            const API_Element requestedElement = element;
            const GS::Optional<GS::ObjectState> createError = CreateElement (element, memo, data);
            if (createError.HasValue ()) {
                elements (*createError);
                continue;
            }

            // As for the id below, a new element that could not be finished is deleted again.
            GS::UniString failureReason;
            err = AfterCreateWithReason (requestedElement, element.header.guid, data, failureReason);
            if (err != NoError) {
                const GS::UniString reasonText = failureReason.IsEmpty () ? GS::UniString () : " (" + failureReason + ")";
                elements (CreateErrorResponse (err, "Failed to finish the new " + elemTypeName + reasonText + ", " + DeleteUnfinishedElement (element.header.guid)));
                continue;
            }
            const GS::UniString notKept = GetSettingsNotKept (requestedElement, element.header.guid, data);
            if (!notKept.IsEmpty ()) {
                elements (CreateErrorResponse (APIERR_GENERAL, "Archicad did not keep every setting of the new " + elemTypeName + ":" + notKept + " The " + elemTypeName + " was not finished, " + DeleteUnfinishedElement (element.header.guid) + "."));
                continue;
            }

            // Per-item "drawIndex" (#3496): a new element lands on the default Display Order level
            // of its type, on top of it; it is moved to the requested level in this undo step, as
            // SetDetailsOfElements moves it, and read back, so a level Archicad does not keep
            // fails the item instead of leaving the element on the wrong level.
            if (hasDrawIndex) {
                API_Elem_Head newHead = {};
                newHead.guid = element.header.guid;
                err = ACAPI_Element_GetHeader (&newHead);
                if (err == NoError) {
                    if (drawIndex >= 1 && drawIndex <= 14 && static_cast<Int32> (newHead.drwIndex) != drawIndex) {
                        MoveElementToDrawIndex (newHead, drawIndex);
                        err = ACAPI_Element_GetHeader (&newHead);
                    }
                }
                if (err != NoError) {
                    elements (CreateErrorResponse (err, "Failed to read the Display Order of the new " + elemTypeName + ", " + DeleteUnfinishedElement (element.header.guid)));
                    continue;
                }
                if (static_cast<Int32> (newHead.drwIndex) != drawIndex) {
                    elements (CreateErrorResponse (APIERR_GENERAL, GS::UniString::Printf ("Archicad did not keep drawIndex %d of the new ", static_cast<int> (drawIndex)) +
                        elemTypeName + GS::UniString::Printf (" (it got %d), ", static_cast<int> (newHead.drwIndex)) + DeleteUnfinishedElement (element.header.guid)));
                    continue;
                }
            }

            // Per-item "id" support: the Element ID is written right after the creation, in
            // the same undoable command, so the create call itself stays as it was. Without
            // an id the element keeps the next automatic ID of its tool. An id that cannot be
            // written leaves no half-done element behind: the new element is deleted again
            // and the item answers with the error, so the response never names an element
            // whose id is not the requested one.
            if (hasId) {
                err = ChangeElementId (element.header.guid, id);
                if (err != NoError) {
                    elements (CreateErrorResponse (err, "Failed to set the id of the new " + elemTypeName + ", " + DeleteUnfinishedElement (element.header.guid)));
                    continue;
                }
            }

            notification = {};
            notification.notifID = APINotifyElement_New;
            notification.elemHead = element.header;
            AddElementNotificationClientCommand::ElementEventHandlerProc (&notification);

            if (HasSettingsToCheckAfterCommand (data)) {
                afterCommandChecks.Push ({ elementResults.GetSize (), element.header.guid, &data });
            }
            elements (CreateElementIdObjectState (element.header.guid));
        }

        // Leave the tool defaults as they were found: applying a favorite is a global
        // side effect that would otherwise change what the user's next manual placement
        // (or a later command) starts from.
        if (favoriteApplied) {
            restoreDefaults ();
        }

        if (autoTextFlagRead) {
            ACAPI_AutoText_ChangeAutoTextFlag (&savedAutoTextFlag);
        }

        return NoError;
    });

    if (undoErr != NoError) {
        // The body itself always returns NoError, so this is Archicad's: it refused the undoable
        // command, or the body threw and Archicad rolled back what it had created.
        return CreateErrorResponse (undoErr, bodyRan
            ? GS::UniString ("Creating the " + elemTypeName + " elements failed, and Archicad undid what was created, so nothing was created.")
            : GS::UniString ("Archicad did not start the undoable command, so nothing was created."));
    }
    if (databaseErr != NoError) {
        return CreateErrorResponse (databaseErr, "Failed to switch to the database given by databaseId, so nothing was created. A worksheet or detail whose window was never opened can be opened once with ChangeWindow by its databaseId.");
    }
    if (!databaseRefusal.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADDATABASE, databaseRefusal);
    }
    // Read back once the undoable command has ended: Archicad may drop a setting it still held
    // inside the command (#3693). Such a new element is deleted again and its item fails.
    for (const AfterCommandCheck& check : afterCommandChecks) {
        const GS::UniString notKept = GetSettingsNotKeptAfterCommand (check.guid, *check.data);
        if (notKept.IsEmpty ()) {
            continue;
        }
        GS::UniString deleted;
        ACAPI_CallUndoableCommand ("Delete unfinished " + elemTypeName, [&] () -> GSErrCode {
            deleted = DeleteUnfinishedElement (check.guid);
            return NoError;
        });
        elementResults[check.resultIndex] = CreateErrorResponse (APIERR_REFUSEDPAR, "Archicad did not keep every setting of the new " + elemTypeName + " once it was created:" + notKept + " The " + elemTypeName + " was not finished, " + (deleted.IsEmpty () ? GS::UniString ("and it could not be deleted again") : deleted) + ".");
    }
    response.Add ("elements", elementResults);
    return response;
}

CreateColumnsCommand::CreateColumnsCommand () :
    CreateElementsCommandBase ("CreateColumns", API_ColumnID, "columnsData")
{
}

GS::Optional<GS::ObjectState> ApplyLayerIndexFromParameters (const GS::ObjectState& parameters, API_Element& element)
{
    Int32 layerIndex = 0;
    if (!parameters.Get ("layerIndex", layerIndex)) {
        return GS::NoValue;
    }
    API_Attribute layerAttr = {};
    layerAttr.header.typeID = API_LayerID;
    layerAttr.header.index = ACAPI_CreateAttributeIndex (layerIndex);
    if (layerIndex <= 0 || ACAPI_Attribute_Get (&layerAttr) != NoError) {
        return CreateErrorResponse (APIERR_BADINDEX, "The 'layerIndex' parameter does not refer to an existing layer.");
    }
    if ((layerAttr.header.flags & APILay_Locked) != 0) {
        return CreateErrorResponse (APIERR_LOCKEDLAY, "The layer given by the 'layerIndex' parameter is locked.");
    }
    element.header.layer = layerAttr.header.index;
    return GS::NoValue;
}

GS::Optional<GS::UniString> CreateColumnsCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
        "type": "object",
        "properties": {
            "columnsData": {
                "type": "array",
                "description": "Array of data to create Columns.",
                "items": {
                    "type": "object",
                    "description": "The parameters of the new Column.",
                    "properties": {
                        "favoriteName": {
                            "type": "string",
                            "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                        },
                        "id": {
                            "type": "string",
                            "description": "Optional Element ID of the new element (the ID field of the Settings dialog, shown in schedules and labels; the same string GetDetailsOfElements returns as id). When omitted the element gets the next automatic ID of its tool."
                        },
                        "drawIndex": {
                            "$ref": "#/NewElementDrawIndex"
                        },
                        "layerIndex": {
                            "type": "integer",
                            "minimum": 1,
                            "description": "Optional layer attribute index to place the new element on. It must be an existing, unlocked layer. When omitted the element gets the layer of the favorite or of the tool defaults."
                        },
                        "coordinates": {
                            "type": "object",
                            "description" : "3D coordinate.",
                            "properties" : {
                                "x": {
                                    "type": "number",
                                    "description" : "X value of the coordinate."
                                },
                                "y" : {
                                    "type": "number",
                                    "description" : "Y value of the coordinate."
                                },
                                "z" : {
                                    "type": "number",
                                    "description" : "Z value of the coordinate."
                                }
                            },
                            "additionalProperties": false,
                            "required" : [
                                "x",
                                "y",
                                "z"
                            ]
                        },
                        "height": {
                            "type": "number",
                            "description": "Optional explicit column height. Sets relativeTopStory to 0, so it replaces the top link of the favorite or of the tool defaults. Cannot be combined with a non-zero relativeTopStory.",
                            "minimum": 0.0, "not": {"enum": [0.0]}
                        },
                        "relativeTopStory": {
                            "type": "integer",
                            "description": "Optional link of the column's top to another story, relative to its home story (1 is the story above); 0 means an explicit height. With a non-zero value Archicad computes the height from the story levels and topOffset. The linked story must exist. Cannot be combined with height. When omitted, the top link of the favorite or of the tool defaults is kept."
                        },
                        "topOffset": {
                            "type": "number",
                            "description": "Optional offset of the column's top from the level of the linked top story (negative is below it). Only has an effect when the top is linked (relativeTopStory non-zero, given here or kept from the favorite or the tool defaults)."
                        },
                        "axisRotationAngle": {
                            "type": "number",
                            "description": "Optional column rotation angle in radians."
                        },
                        "slantAngle": {
                            "type": "number",
                            "description": "Optional slant angle in radians. A non-zero value also makes the column slanted, unless isSlanted is given explicitly."
                        },
                        "isSlanted": {
                            "type": "boolean",
                            "description": "Optional explicit slanted state. By default it is derived from slantAngle."
                        },
                        "slantDirectionAngle": {
                            "type": "number",
                            "description": "Optional rotation angle of the slanted column on the horizontal plane in radians."
                        },
                        "width": {
                            "type": "number",
                            "description": "Cross section width of the column, the diameter of a round one. Applied to all segments. A custom profile (profileId, or a tool default or favorite that uses one) sets the size itself and Archicad ignores the width; give buildingMaterialId to make a basic cross section of this size.",
                            "minimum": 0.0, "not": {"enum": [0.0]}
                        },
                        "depth": {
                            "type": "number",
                            "description": "Cross section depth (height) of the column. Applied to all segments. Only effective for rectangular columns. A custom profile (profileId, or a tool default or favorite that uses one) sets the size itself and Archicad ignores the depth; give buildingMaterialId to make a basic cross section of this size.",
                            "minimum": 0.0, "not": {"enum": [0.0]}
                        },
                        "coreAnchor": {
                            "$ref": "#/ColumnCoreAnchor"
                        },
                        "circleBased": {
                            "type": "boolean",
                            "description": "True for a round column cross section, false for rectangular. A round cross section has one size, its diameter: the width, or else the depth, sets both. Ignored if profileId is also given. Applied to all segments."
                        },
                        "isWidthAndHeightLinked": {
                            "type": "boolean",
                            "description": "When true, width and depth are kept equal (a round cross section too): a width, or else a depth, given alone sets both. A width and a depth given together with different values make them independent, unless this is given too. When omitted, the tool default (or favoriteName) is used. Applied to all segments."
                        },
                        "buildingMaterialId": {
                            "$ref": "#/AttributeId",
                            "description": "Cross section building material (round or rectangular, per circleBased). Applied to all segments."
                        },
                        "profileId": {
                            "$ref": "#/AttributeId",
                            "description": "Switches the cross section to this custom extruded profile (circleBased becomes false). Applied to all segments."
                        },
                        "veneer": {
                            "$ref": "#/ColumnVeneer",
                            "description": "Veneer of the column (type, thickness, building material); the fields not given come from the tool defaults or favoriteName, thickness 0 creates the column without veneer. Applied to all segments."
                        },
                        "begCut": { "$ref": "#/BeamEndCut", "description": "Optional cut at the bottom of the new column. When omitted, the column has the bottom cut of the Column tool defaults or the favorite. Written right after the column is created and read back; a cut Archicad does not keep deletes the column again and fails the item." },
                        "endCut": { "$ref": "#/BeamEndCut", "description": "Optional cut at the top of the new column, for example a Custom cut under a sloped beam. When omitted, the column has the top cut of the Column tool defaults or the favorite. Written right after the column is created and read back; a cut Archicad does not keep deletes the column again and fails the item." },
                        "floorIndex": {
                            "type": "integer",
                            "description": "Optional floor index. If omitted, derived from the coordinate's z value."
                        },)") + ColumnSurfaceAndFillSchemaProperties + R"(
                    },
                    "additionalProperties": false,
                    "required" : [
                        "coordinates"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "columnsData"
        ]
    })";
}

GS::Optional<GS::ObjectState> CreateColumnsCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const
{
    const GS::Optional<GS::ObjectState> layerError = ApplyLayerIndexFromParameters (parameters, element);
    if (layerError.HasValue ()) {
        return layerError;
    }

    GS::ObjectState coordinates;
    parameters.Get ("coordinates", coordinates);
    API_Coord3D apiCoordinate = Get3DCoordinateFromObjectState (coordinates);

    const auto floorIndexAndOffset = ResolveFloorIndexAndOffset (parameters, "floorIndex", apiCoordinate.z, stories);
    element.header.floorInd = floorIndexAndOffset.first;
    element.column.bottomOffset = floorIndexAndOffset.second;
    element.column.origoPos.x = apiCoordinate.x;
    element.column.origoPos.y = apiCoordinate.y;

    // The top of the column: an explicit height (relativeTopStory 0), or a link to a story
    // relative to the home story with an offset from that story's level, as ModifyColumns
    // writes them (#2552). A non-zero link and a height in one item are refused, because
    // Archicad computes the height from the story levels once the top is linked.
    double height = 0.0;
    const bool hasHeight = parameters.Get ("height", height);
    double relativeTopStory = 0.0;
    const bool hasRelativeTopStory = parameters.Get ("relativeTopStory", relativeTopStory);
    const short topStoryLink = static_cast<short> (relativeTopStory);
    if (hasHeight && hasRelativeTopStory && topStoryLink != 0) {
        return CreateErrorResponse (APIERR_BADPARS, "Do not give 'height' together with a non-zero 'relativeTopStory': a column linked to a story gets its height from the story levels and 'topOffset'.");
    }
    if (hasRelativeTopStory && topStoryLink != 0 && stories.find (static_cast<short> (element.header.floorInd + topStoryLink)) == stories.end ()) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("'relativeTopStory' %d links the column to story %d, which does not exist.", static_cast<int> (topStoryLink), static_cast<int> (element.header.floorInd + topStoryLink)));
    }
    if (hasHeight) {
        element.column.height = height;
        element.column.relativeTopStory = 0;
    }
    if (hasRelativeTopStory) {
        element.column.relativeTopStory = topStoryLink;
    }
    parameters.Get ("topOffset", element.column.topOffset);
    parameters.Get ("axisRotationAngle", element.column.axisRotationAngle);

    GS::UniString coreAnchor;
    if (parameters.Get ("coreAnchor", coreAnchor)) {
        element.column.coreAnchor = ParseAnchorPointString (coreAnchor);
    }

    // Same rule as CreateBeams and SetDetailsOfElements: without isSlanted the column is created
    // vertical and the angle is discarded.
    double slantAngle = 0.0;
    if (parameters.Get ("slantAngle", slantAngle)) {
        element.column.slantAngle = slantAngle;
        element.column.isSlanted = (slantAngle != 0.0);
    }
    bool isSlanted = false;
    if (parameters.Get ("isSlanted", isSlanted)) {
        element.column.isSlanted = isSlanted;
    }
    double slantDirectionAngle = 0.0;
    if (parameters.Get ("slantDirectionAngle", slantDirectionAngle)) {
        element.column.slantDirectionAngle = slantDirectionAngle;
    }

    // The cut fill pens and the cover fill, written as ModifyColumns writes them (#2220);
    // ACAPI_Element_Create does not use the mask.
    API_Element unusedMask = {};
    ACAPI_ELEMENT_MASK_CLEAR (unusedMask);
    bool settingsChanged = false;
    const GS::Optional<GS::UniString> settingsError = ApplyColumnSurfaceAndFillSettings (element, unusedMask, parameters, settingsChanged);
    if (settingsError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, settingsError.Get ());
    }

    // The end cuts are written on the new column by AfterCreateWithReason (#3299); a wrong one is
    // refused here, before the column is created.
    EndCuts endCuts;
    const GS::Optional<GS::UniString> endCutsError = GetEndCuts (parameters, endCuts);
    if (endCutsError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, endCutsError.Get ());
    }

    double width = 0.0;
    double depth = 0.0;
    bool hasWidth = parameters.Get ("width", width);
    bool hasDepth = parameters.Get ("depth", depth);

    bool circleBased = false;
    const bool hasCircleBased = parameters.Get ("circleBased", circleBased);
    bool isWidthAndHeightLinked = false;
    const bool hasIsWidthAndHeightLinked = parameters.Get ("isWidthAndHeightLinked", isWidthAndHeightLinked);
    const GS::ObjectState* buildingMaterialIdOs = parameters.Get ("buildingMaterialId");
    const GS::ObjectState* profileIdOs = parameters.Get ("profileId");

    const GS::ObjectState* veneerOs = parameters.Get ("veneer");

    if ((hasWidth || hasDepth || hasCircleBased || hasIsWidthAndHeightLinked || buildingMaterialIdOs != nullptr || profileIdOs != nullptr || veneerOs != nullptr) && memo.columnSegments != nullptr) {
        GSSize nSegments = BMGetPtrSize (reinterpret_cast<GSPtr>(memo.columnSegments)) / sizeof (API_ColumnSegmentType);
        for (GSSize i = 0; i < nSegments; ++i) {
            if (veneerOs != nullptr) {
                const GS::Optional<GS::UniString> veneerError = ApplyColumnVeneer (*veneerOs, memo.columnSegments[i]);
                if (veneerError.HasValue ()) {
                    return CreateErrorResponse (APIERR_BADPARS, veneerError.Get ());
                }
            }
            API_AssemblySegmentData& segment = memo.columnSegments[i].assemblySegmentData;
            if (hasCircleBased) {
                segment.circleBased = circleBased;
            }
            ApplySectionSize (segment, hasWidth ? GS::Optional<double> (width) : GS::Optional<double> (), hasDepth ? GS::Optional<double> (depth) : GS::Optional<double> (), hasIsWidthAndHeightLinked, isWidthAndHeightLinked);
            if (profileIdOs != nullptr) {
                segment.modelElemStructureType = API_ProfileStructure;
                segment.profileAttr = GetAttributeIndexFromGuid (API_ProfileID, GetGuidFromObjectState (*profileIdOs));
                segment.circleBased = false;
            } else if (buildingMaterialIdOs != nullptr) {
                segment.modelElemStructureType = API_BasicStructure;
                segment.buildingMaterial = GetAttributeIndexFromGuid (API_BuildingMaterialID, GetGuidFromObjectState (*buildingMaterialIdOs));
            }
        }
    }

    return {};
}

// A given zoneRel Archicad did not keep fails the item (#3693).
GS::UniString CreateColumnsCommand::GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const
{
    if (!parameters.Contains ("zoneRel")) {
        return {};
    }
    API_Element created = {};
    created.header.guid = newElementGuid;
    if (ACAPI_Element_Get (&created) != NoError) {
        return " The new column could not be read back to check zoneRel.";
    }
    return GetColumnZoneRelNotKept (requestedElement.column, created.column, parameters);
}

// The begCut and endCut of the item (#3299), written on the new column as ModifyColumns writes
// them, so the create itself stays as it was. A cut Archicad did not keep deletes the new column
// again, and the item's error names it.
GSErrCode CreateColumnsCommand::AfterCreateWithReason (const API_Element& /*requestedElement*/, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const
{
    EndCuts endCuts;
    if (GetEndCuts (parameters, endCuts).HasValue () || !endCuts.HasAny ()) {
        // A wrong cut was refused by SetTypeSpecificParameters already.
        return NoError;
    }
    return ApplyEndCuts (newElementGuid, endCuts, failureReason);
}

CreateSlabsCommand::CreateSlabsCommand () :
    CreateElementsCommandBase ("CreateSlabs", API_SlabID, "slabsData")
{
}

GS::Optional<GS::UniString> CreateSlabsCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
    "type": "object",
    "properties": {
        "slabsData": {
            "type": "array",
            "description": "Array of data to create Slabs.",
            "items": {
                "type": "object",
                "description" : "The parameters of the new Slab.",
                "properties" : {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new element (the ID field of the Settings dialog, shown in schedules and labels; the same string GetDetailsOfElements returns as id). When omitted the element gets the next automatic ID of its tool."
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "layerIndex": {
                        "type": "integer",
                        "minimum": 1,
                        "description": "Optional layer attribute index to place the new element on. It must be an existing, unlocked layer. When omitted the element gets the layer of the favorite or of the tool defaults."
                    },
                    "level": {
                        "type": "number",
                        "description" : "The Z coordinate value of the reference line of the slab."	
                    },
                    "thickness": {
                        "type": "number",
                        "description": "Optional slab thickness. Only takes effect on a Basic (homogeneous) slab - a Composite slab takes its thickness from the composite attribute. Without structureType, buildingMaterialId or compositeId the new slab keeps the structure of the slab tool default (or the favorite), which may be a composite; send structureType 'Basic' for the thickness to apply.",
                        "minimum": 0.0, "not": {"enum": [0.0]}
                    },
                    "structureType": {
                        "$ref": "#/SlabStructureType",
                        "description": "Optional structure of the slab. If omitted, derived from buildingMaterialId or compositeId when one is given, otherwise the slab tool default (or the favorite) is kept."
                    },
                    "buildingMaterialId": {
                        "$ref": "#/AttributeId",
                        "description": "Building material of a Basic slab. Cannot be combined with compositeId."
                    },
                    "compositeId": {
                        "$ref": "#/AttributeId",
                        "description": "Composite attribute of a Composite slab. Cannot be combined with buildingMaterialId."
                    },
                    "referencePlaneLocation": {
                        "$ref": "#/SlabReferencePlaneLocation",
                        "description": "For a basic (homogeneous) slab only 'Top' or 'Bottom' are valid."
                    },
                    "polygonCoordinates": { 
                        "type": "array",
                        "description": "The 2D coordinates of the edge of the slab.",
                        "items": {
                            "$ref": "#/Coordinate2D"
                        },
                        "minItems": 3
                    },
                    "polygonArcs": {
                        "type": "array",
                        "description": "Polygon outline arcs of the slab.",
                        "items": {
                            "$ref": "#/PolyArc"
                        }
                    },
                    "holes" : {
                        "$ref": "#/Holes2D"
                    },
                    "floorIndex": {
                        "type": "integer",
                        "description": "Optional floor index. If omitted, derived from level."
                    },)") + SlabSurfaceAndFillSchemaProperties + R"(
                },
                "additionalProperties": false,
                "required" : [
                    "level",
                    "polygonCoordinates"
                ]
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "slabsData"
    ]
})";
}

GS::Array<API_PolyArc> GetPolyArcs (const GS::Array<GS::ObjectState>& arcs, Int32 iStart)
{
    GS::Array<API_PolyArc> polyArcs;
    for (const GS::ObjectState& arc : arcs) {
        API_PolyArc polyArc = {};
        if (arc.Get ("begIndex", polyArc.begIndex) &&
            arc.Get ("endIndex", polyArc.endIndex) &&
            arc.Get ("arcAngle", polyArc.arcAngle)) {
            polyArc.begIndex += iStart;
            polyArc.endIndex += iStart;
            polyArcs.Push (polyArc);
        }
    }
    return polyArcs;
}

void AddPolyToMemo (const GS::Array<GS::ObjectState>& coords,
                           const GS::Array<GS::ObjectState>& arcs,
                           Int32&                            iCoord,
                           Int32&                            iArc,
                           Int32&                            iPends,
                           API_ElementMemo&                  memo,
                           const API_EdgeTrimID*             edgeTrimSideType,
                           const API_OverriddenAttribute*    sideMat,
                           bool                              processVertexIDs)
{
    Int32 iStart = iCoord;
    for (const GS::ObjectState& coord : coords) {
        (*memo.coords)[iCoord] = Get2DCoordinateFromObjectState (coord);
        if (edgeTrimSideType != nullptr) {
            (*memo.edgeTrims)[iCoord].sideType = *edgeTrimSideType;
        }
        if (sideMat != nullptr) {
            memo.sideMaterials[iCoord] = *sideMat;
        }
        if (memo.meshPolyZ != nullptr) {
            coord.Get ("z", (*memo.meshPolyZ)[iCoord]);
        }
        if (processVertexIDs && memo.vertexIDs != nullptr) {
            (*memo.vertexIDs)[iCoord] = (UInt32)iCoord;
        }
        ++iCoord;
    }
    (*memo.coords)[iCoord] = (*memo.coords)[iStart];
    if (memo.meshPolyZ != nullptr) {
        (*memo.meshPolyZ)[iCoord] = (*memo.meshPolyZ)[iStart];
    }
    if (processVertexIDs && memo.vertexIDs != nullptr) {
        (*memo.vertexIDs)[iCoord] = (*memo.vertexIDs)[iStart];
    }
    (*memo.pends)[iPends++] = iCoord;
    if (edgeTrimSideType != nullptr) {
        (*memo.edgeTrims)[iCoord].sideType = (*memo.edgeTrims)[iStart].sideType;
        (*memo.edgeTrims)[iCoord].sideAngle = (*memo.edgeTrims)[iStart].sideAngle;
    }
    if (sideMat != nullptr) {
        memo.sideMaterials[iCoord] = memo.sideMaterials[iStart];
    }
    ++iCoord;

    const GS::Array<API_PolyArc> polyArcs = GetPolyArcs (arcs, iStart);
    for (const API_PolyArc& a : polyArcs) {
        (*memo.parcs)[iArc++] = a;
    }
}

GS::Optional<GS::ObjectState> CreateSlabsCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const
{
    const GS::Optional<GS::ObjectState> layerError = ApplyLayerIndexFromParameters (parameters, element);
    if (layerError.HasValue ()) {
        return layerError;
    }

    double inputLevel = 0.0;
    parameters.Get ("level", inputLevel);
    const auto floorIndexAndOffset = ResolveFloorIndexAndOffset (parameters, "floorIndex", inputLevel, stories);
    element.header.floorInd = floorIndexAndOffset.first;
    element.slab.level = floorIndexAndOffset.second;
    parameters.Get ("thickness", element.slab.thickness);

    bool structureChanged = false;
    auto structureError = ApplySlabStructure (element, nullptr, parameters, structureChanged);
    if (structureError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, structureError.Get ());
    }

    GS::UniString referencePlaneLocation;
    if (parameters.Get ("referencePlaneLocation", referencePlaneLocation)) {
        if (referencePlaneLocation == "Top") {
            element.slab.referencePlaneLocation = APISlabRefPlane_Top;
        } else if (referencePlaneLocation == "CoreTop") {
            element.slab.referencePlaneLocation = APISlabRefPlane_CoreTop;
        } else if (referencePlaneLocation == "CoreBottom") {
            element.slab.referencePlaneLocation = APISlabRefPlane_CoreBottom;
        } else if (referencePlaneLocation == "Bottom") {
            element.slab.referencePlaneLocation = APISlabRefPlane_Bottom;
        }
    }

    // The surfaces, cut fill pens and floor fill, written as ModifySlabs writes them (#2220);
    // ACAPI_Element_Create does not use the mask. Before the polygon memo is built, because
    // BuildSlabMemoFromGeometry gives every edge the slab's side surface.
    API_Element unusedMask = {};
    ACAPI_ELEMENT_MASK_CLEAR (unusedMask);
    bool settingsChanged = false;
    const GS::Optional<GS::UniString> settingsError = ApplySlabSurfaceAndFillSettings (element, unusedMask, parameters, settingsChanged);
    if (settingsError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, settingsError.Get ());
    }

    GS::Array<GS::ObjectState> polygonCoordinates;
    GS::Array<GS::ObjectState> polygonArcs;
    GS::Array<GS::ObjectState> holes;
    parameters.Get ("polygonCoordinates", polygonCoordinates);
    parameters.Get ("polygonArcs", polygonArcs);
    parameters.Get ("holes", holes);

    auto slabMemoError = BuildSlabMemoFromGeometry (element, memo, polygonCoordinates, polygonArcs, holes);
    if (slabMemoError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid slab geometry: " + slabMemoError.Get ());
    }

    return {};
}

void AddZoneContourAndCoverFill (const API_ZoneType& zone, GS::ObjectState& details)
{
    GS::ObjectState contourLine;
    contourLine.Add ("use", zone.useContourLine);
    contourLine.Add ("pen", static_cast<Int32> (zone.floorContLPen));
    contourLine.Add ("lineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, zone.floorContLType)));
    details.Add ("contourLine", contourLine);

    GS::ObjectState coverFill;
    coverFill.Add ("use", zone.useFloorFill);
    coverFill.Add ("fillId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_FilltypeID, zone.floorFillInd)));
    coverFill.Add ("foregroundPen", static_cast<Int32> (zone.floorFillPen));
    coverFill.Add ("backgroundPen", static_cast<Int32> (zone.floorFillBGPen));
    coverFill.Add ("use3DHatching", zone.use3DHatching);
    coverFill.Add ("useLocalOrigo", zone.useLocalOrigo);
    coverFill.Add ("locOrigo", Create2DCoordinateObjectState (zone.locOrigo));
    coverFill.Add ("fillAngle", zone.fillAngle);
    details.Add ("coverFill", coverFill);
}

GS::Optional<GS::UniString> ApplyZoneContourAndCoverFill (const GS::ObjectState& details, API_ZoneType& zone, API_Element* mask)
{
    // The attribute ids and the pens are all checked before anything is changed.
    GS::ObjectState contourLine;
    const bool hasContourLine = details.Get ("contourLine", contourLine);
    GS::ObjectState coverFill;
    const bool hasCoverFill = details.Get ("coverFill", coverFill);

    GS::Optional<API_AttributeIndex> lineTypeIndex;
    GS::ObjectState lineTypeId;
    if (hasContourLine && contourLine.Get ("lineTypeId", lineTypeId)) {
        lineTypeIndex = GetAttributeIndexFromGuid (API_LinetypeID, GetGuidFromObjectState (lineTypeId));
        if (*lineTypeIndex == ACAPI_CreateAttributeIndex (-1)) {
            return GS::UniString ("No Line type attribute was found for contourLine.lineTypeId.");
        }
    }
    GS::Optional<API_AttributeIndex> fillIndex;
    GS::ObjectState fillId;
    if (hasCoverFill && coverFill.Get ("fillId", fillId)) {
        fillIndex = GetAttributeIndexFromGuid (API_FilltypeID, GetGuidFromObjectState (fillId));
        if (*fillIndex == ACAPI_CreateAttributeIndex (-1)) {
            return GS::UniString ("No Fill attribute was found for coverFill.fillId.");
        }
    }

    // SetDetailsOfElements does not hold typeSpecificDetails to the pen ranges of the schema.
    const auto isPenInRange = [] (const GS::ObjectState& os, const char* field, Int32 minimum) {
        Int32 pen = 0;
        return !os.Get (field, pen) || (pen >= minimum && pen <= 255);
    };
    if (hasContourLine && !isPenInRange (contourLine, "pen", 1)) {
        return GS::UniString ("contourLine.pen must be between 1 and 255.");
    }
    if (hasCoverFill && !isPenInRange (coverFill, "foregroundPen", 1)) {
        return GS::UniString ("coverFill.foregroundPen must be between 1 and 255.");
    }
    if (hasCoverFill && !isPenInRange (coverFill, "backgroundPen", -1)) {
        return GS::UniString ("coverFill.backgroundPen must be between -1 and 255.");
    }

    if (hasContourLine) {
        if (contourLine.Get ("use", zone.useContourLine) && mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, useContourLine);
        }
        Int32 pen = 0;
        if (contourLine.Get ("pen", pen)) {
            zone.floorContLPen = static_cast<short> (pen);
            if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, floorContLPen);
        }
        if (lineTypeIndex.HasValue ()) {
            zone.floorContLType = *lineTypeIndex;
            if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, floorContLType);
        }
    }

    if (hasCoverFill) {
        if (coverFill.Get ("use", zone.useFloorFill) && mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, useFloorFill);
        }
        if (fillIndex.HasValue ()) {
            zone.floorFillInd = *fillIndex;
            if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, floorFillInd);
        }
        Int32 foregroundPen = 0;
        if (coverFill.Get ("foregroundPen", foregroundPen)) {
            zone.floorFillPen = static_cast<short> (foregroundPen);
            if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, floorFillPen);
        }
        Int32 backgroundPen = 0;
        if (coverFill.Get ("backgroundPen", backgroundPen)) {
            zone.floorFillBGPen = static_cast<short> (backgroundPen);
            if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, floorFillBGPen);
        }
        if (coverFill.Get ("use3DHatching", zone.use3DHatching) && mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, use3DHatching);
        }
        if (coverFill.Get ("useLocalOrigo", zone.useLocalOrigo) && mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, useLocalOrigo);
        }
        GS::ObjectState locOrigo;
        if (coverFill.Get ("locOrigo", locOrigo)) {
            // SetDetailsOfElements does not check typeSpecificDetails against the schema, so a
            // coordinate that is left out keeps its value instead of becoming 0.
            locOrigo.Get ("x", zone.locOrigo.x);
            locOrigo.Get ("y", zone.locOrigo.y);
            // ACAPI_ELEMENT_MASK_SET marks only the first byte of a field, so masking the whole
            // API_Coord would let only its x through: each coordinate is masked on its own (#3409).
            if (mask != nullptr) {
                ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, locOrigo.x);
                ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, locOrigo.y);
            }
        }
        if (coverFill.Get ("fillAngle", zone.fillAngle) && mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, fillAngle);
        }
    }

    return {};
}

API_ElemTypeID GetElemTypeIdOfElement (const API_Element& element)
{
    const API_ElemTypeID typeId = GetElemTypeId (element.header);
    if (typeId == API_ArcID && element.arc.whole) {
        return API_CircleID;
    }
    return typeId;
}

GS::UniString GetDegenerateArcSweepReason (double begAngle, double endAngle)
{
    constexpr double FullTurn = 2.0 * 3.14159265358979323846;
    constexpr double AngleTolerance = 1e-9;
    const double sweep = std::fmod (std::fabs (endAngle - begAngle), FullTurn);
    if (sweep >= AngleTolerance && FullTurn - sweep >= AngleTolerance) {
        return {};
    }
    if (std::fabs (endAngle - begAngle) < AngleTolerance) {
        return "begAngle and endAngle are the same angle, which makes an arc of zero length.";
    }
    return "endAngle is a whole turn from begAngle, which Archicad keeps as an arc of zero length. Use CreateCircles for a whole circle.";
}

GS::UniString ComparePolygonMemo (const API_ElementMemo& before, const API_ElementMemo& after, bool withMeshParts)
{
    const auto count = [] (GSConstHandle handle, size_t itemSize) -> Int32 {
        return handle == nullptr ? 0 : static_cast<Int32> (BMGetHandleSize (handle) / itemSize);
    };
    const auto isNear = [] (double a, double b) { return std::fabs (a - b) <= 1e-6; };
    const Int32 nEnds = count (reinterpret_cast<GSConstHandle> (before.pends), sizeof (Int32));
    if (nEnds != count (reinterpret_cast<GSConstHandle> (after.pends), sizeof (Int32)) ||
        count (reinterpret_cast<GSConstHandle> (before.parcs), sizeof (API_PolyArc)) != count (reinterpret_cast<GSConstHandle> (after.parcs), sizeof (API_PolyArc))) {
        return "its polygon";
    }
    const Int32 nCoordsBefore = count (reinterpret_cast<GSConstHandle> (before.coords), sizeof (API_Coord));
    const Int32 nCoordsAfter = count (reinterpret_cast<GSConstHandle> (after.coords), sizeof (API_Coord));
    const bool withZ = withMeshParts && before.meshPolyZ != nullptr;
    if (withZ && after.meshPolyZ == nullptr) {
        return "the heights of its corners";
    }
    for (Int32 j = 1; j < nEnds; ++j) {
        const Int32 first = (*before.pends)[j - 1] + 1;
        const Int32 last = (*before.pends)[j];
        if ((*after.pends)[j - 1] + 1 != first || (*after.pends)[j] != last || last >= nCoordsBefore || last >= nCoordsAfter) {
            return "its polygon";
        }
        const Int32 n = last - first; // corners without the closing point
        bool same = n <= 0;
        for (Int32 k = 0; !same && k < n; ++k) {
            same = true;
            for (Int32 i = 0; same && i < n; ++i) {
                const API_Coord& b = (*before.coords)[first + i];
                const API_Coord& a = (*after.coords)[first + (i + k) % n];
                same = isNear (b.x, a.x) && isNear (b.y, a.y) &&
                    (!withZ || isNear ((*before.meshPolyZ)[first + i], (*after.meshPolyZ)[first + (i + k) % n]));
            }
        }
        if (!same) {
            return withZ ? "its polygon or the heights of its corners" : "its polygon";
        }
    }
    if (withMeshParts) {
        const Int32 nLevel = count (reinterpret_cast<GSConstHandle> (before.meshLevelCoords), sizeof (API_MeshLevelCoord));
        const Int32 nLevelEnds = count (reinterpret_cast<GSConstHandle> (before.meshLevelEnds), sizeof (Int32));
        bool same = nLevel == count (reinterpret_cast<GSConstHandle> (after.meshLevelCoords), sizeof (API_MeshLevelCoord)) &&
            nLevelEnds == count (reinterpret_cast<GSConstHandle> (after.meshLevelEnds), sizeof (Int32));
        for (Int32 i = 0; same && i < nLevelEnds; ++i) {
            same = (*before.meshLevelEnds)[i] == (*after.meshLevelEnds)[i];
        }
        for (Int32 i = 0; same && i < nLevel; ++i) {
            const API_Coord3D& b = (*before.meshLevelCoords)[i].c;
            const API_Coord3D& a = (*after.meshLevelCoords)[i].c;
            same = isNear (b.x, a.x) && isNear (b.y, a.y) && isNear (b.z, a.z);
        }
        if (!same) {
            return "its level lines";
        }
    }
    return {};
}

GS::Optional<GS::UniString> GetUnappliedZoneSettings (const API_Guid& guid, const GS::ObjectState& details, bool withBoundaryMethod)
{
    GS::ObjectState coverFill;
    details.Get ("coverFill", coverFill);
    GS::ObjectState locOrigo;
    const bool hasLocOrigo = coverFill.Get ("locOrigo", locOrigo);
    double fillAngle = 0.0;
    const bool hasFillAngle = coverFill.Get ("fillAngle", fillAngle);
    bool useLocalOrigo = false;
    const bool hasUseLocalOrigo = coverFill.Get ("useLocalOrigo", useLocalOrigo);
    // The home story link (#3773).
    GS::ObjectState linkToSettings;
    details.Get ("linkToSettings", linkToSettings);
    Int32 homeStoryDifference = 0;
    const bool hasHomeStoryDifference = linkToSettings.Get ("homeStoryDifference", homeStoryDifference);
    bool newCreationMode = false;
    const bool hasNewCreationMode = linkToSettings.Get ("newCreationMode", newCreationMode);
    GS::UniString boundaryMethod;
    const bool hasBoundaryMethod = withBoundaryMethod && details.Get ("boundaryMethod", boundaryMethod);
    if (!hasLocOrigo && !hasFillAngle && !hasUseLocalOrigo && !hasHomeStoryDifference && !hasNewCreationMode && !hasBoundaryMethod) {
        return {};
    }

    API_Element readBack = {};
    readBack.header.guid = guid;
    if (ACAPI_Element_Get (&readBack) != NoError) {
        return GS::UniString ("The zone was changed, but it could not be read back to check its cover fill origin and angle and its home story link.");
    }
    const API_ZoneType& zone = readBack.zone;

    GS::UniString list;
    const auto add = [&list] (const GS::UniString& text) {
        list += (list.IsEmpty () ? "" : ", ") + text;
    };
    if (hasUseLocalOrigo && zone.useLocalOrigo != useLocalOrigo) {
        add (GS::UniString ("coverFill.useLocalOrigo (it stayed ") + (zone.useLocalOrigo ? "true" : "false") + ")");
    }
    if (hasLocOrigo) {
        double x = zone.locOrigo.x;
        double y = zone.locOrigo.y;
        locOrigo.Get ("x", x);
        locOrigo.Get ("y", y);
        if (GS::Abs (x - zone.locOrigo.x) > 1e-6 || GS::Abs (y - zone.locOrigo.y) > 1e-6) {
            add (GS::UniString::Printf ("coverFill.locOrigo (it stayed %g, %g)", zone.locOrigo.x, zone.locOrigo.y));
        }
    }
    if (hasFillAngle && !IsSameDirection (fillAngle, zone.fillAngle)) {
        add (GS::UniString::Printf ("coverFill.fillAngle (it stayed %g)", zone.fillAngle));
    }
    if (hasHomeStoryDifference && zone.linkToSettings.homeStoryDifference != homeStoryDifference) {
        add (GS::UniString::Printf ("linkToSettings.homeStoryDifference (it stayed %d)", static_cast<int> (zone.linkToSettings.homeStoryDifference)));
    }
    if (hasNewCreationMode && zone.linkToSettings.newCreationMode != newCreationMode) {
        add (GS::UniString ("linkToSettings.newCreationMode (it stayed ") + (zone.linkToSettings.newCreationMode ? "true" : "false") + ")");
    }
    if (hasBoundaryMethod && zone.refLineFlag != (boundaryMethod == "ReferenceLine")) {
        add (GS::UniString ("boundaryMethod (it stayed ") + (zone.refLineFlag ? "ReferenceLine" : "InnerEdge") + ")");
    }
    if (list.IsEmpty ()) {
        return {};
    }
    return "Archicad did not apply " + list + " to the zone.";
}

void AddZoneSurface (const API_ZoneType& zone, GS::ObjectState& details)
{
    GS::ObjectState surface;
    surface.Add ("surfaceId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_MaterialID, zone.material)));
    surface.Add ("useOnAllSides", zone.oneMat);
    details.Add ("surface", surface);
}

GS::Optional<GS::UniString> ApplyZoneSurface (const GS::ObjectState& details, API_ZoneType& zone, API_Element* mask)
{
    GS::ObjectState surface;
    if (!details.Get ("surface", surface)) {
        return {};
    }

    // The attribute id is checked before anything is changed.
    GS::Optional<API_AttributeIndex> surfaceIndex;
    GS::ObjectState surfaceId;
    if (surface.Get ("surfaceId", surfaceId)) {
        surfaceIndex = GetAttributeIndexFromGuid (API_MaterialID, GetGuidFromObjectState (surfaceId));
        if (*surfaceIndex == ACAPI_CreateAttributeIndex (-1)) {
            return GS::UniString ("No Surface attribute was found for surface.surfaceId.");
        }
    }

    if (surfaceIndex.HasValue ()) {
        zone.material = *surfaceIndex;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, material);
    }
    if (surface.Get ("useOnAllSides", zone.oneMat) && mask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, oneMat);
    }

    return {};
}

// The zone polygon display (gross or net, show_found_poly), the uniform stamp pen
// (useStampPens and pen) and the area reduction (reducePercent) of a zone (#2631).
// show_found_poly true uses the reference line of the bounding walls (gross), false
// their inner edges (net); Archicad only uses it for zones whose boundary is the walls'
// reference line (refLineFlag).
void AddZoneDisplayStampPenAndReduction (const API_ZoneType& zone, GS::ObjectState& details)
{
    details.Add ("polygonDisplay", GS::UniString (zone.show_found_poly ? "Gross" : "Net"));

    GS::ObjectState stampPen;
    stampPen.Add ("uniform", !zone.useStampPens);
    stampPen.Add ("pen", static_cast<Int32> (zone.pen));
    details.Add ("stampPen", stampPen);

    details.Add ("reducePercent", zone.reducePercent);
}

GS::Optional<GS::UniString> ApplyZoneDisplayStampPenAndReduction (const GS::ObjectState& details, API_ZoneType& zone, API_Element* mask)
{
    // Everything is checked before anything is changed; SetDetailsOfElements does not hold
    // typeSpecificDetails to the ranges and enums of the schema.
    GS::UniString polygonDisplay;
    const bool hasPolygonDisplay = details.Get ("polygonDisplay", polygonDisplay);
    if (hasPolygonDisplay && polygonDisplay != "Gross" && polygonDisplay != "Net") {
        return GS::UniString ("polygonDisplay must be \"Gross\" or \"Net\".");
    }

    GS::ObjectState stampPen;
    const bool hasStampPen = details.Get ("stampPen", stampPen);
    Int32 pen = 0;
    const bool hasPen = hasStampPen && stampPen.Get ("pen", pen);
    if (hasPen && (pen < 1 || pen > 255)) {
        return GS::UniString ("stampPen.pen must be between 1 and 255.");
    }

    double reducePercent = 0.0;
    const bool hasReducePercent = details.Get ("reducePercent", reducePercent);
    if (hasReducePercent && (reducePercent < 0.0 || reducePercent > 100.0)) {
        return GS::UniString ("reducePercent must be between 0 and 100.");
    }

    if (hasPolygonDisplay) {
        zone.show_found_poly = (polygonDisplay == "Gross");
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, show_found_poly);
    }

    if (hasStampPen) {
        bool uniform = false;
        if (stampPen.Get ("uniform", uniform)) {
            zone.useStampPens = !uniform;
            if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, useStampPens);
        }
        if (hasPen) {
            zone.pen = static_cast<short> (pen);
            if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, pen);
        }
    }

    if (hasReducePercent) {
        zone.reducePercent = reducePercent;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, reducePercent);
    }

    return {};
}

// --- Zone overlap pre-check (#822) -------------------------------------------------
//
// Archicad answers ACAPI_Element_Create of a Zone whose area overlaps another Zone on
// the same story with a modal "overlapping zone areas" warning. A JSON command runs on
// the main thread, so the command does not return until someone clicks that dialog and
// every other API call is blocked meanwhile. The overlap is therefore looked for here,
// before the element is created, and the item fails with an error naming the other
// Zone instead; the per-item "allowOverlap" flag skips the check for callers who
// accept the dialog.
//
// The check uses the polygons as stored in the memo, so a curved edge is taken as its
// chord. Two Zones overlap when they share area: an edge of one properly crosses an
// edge of the other, or a point just inside an edge of one lies strictly inside the
// other. Zones that only touch (a shared edge or corner, the normal case for the rooms
// of a floor plan) do not overlap. For an automatic Zone only its reference point is
// known before creation, so it counts as overlapping when that point is inside an
// existing Zone.

namespace {

struct ZoneArea {
    std::vector<API_Coord>              outline;
    std::vector<std::vector<API_Coord>> holes;
};

// How far inside an edge its probe point is taken; above the tolerance so that the
// probe of a shared edge lands clearly outside the neighbouring Zone. Together the two
// mean that a sliver overlap narrower than about 3 mm (with no crossing edges) is
// taken as touching, not overlapping.
constexpr double ZoneProbeOffset = 0.002;

// Strictly inside the Zone's area: inside its outline and neither in nor on a hole.
static bool IsStrictlyInsideZone (const ZoneArea& zone, const API_Coord& p)
{
    if (GetRingPosition (zone.outline, p) != RingPosition::Inside) {
        return false;
    }
    for (const std::vector<API_Coord>& hole : zone.holes) {
        if (GetRingPosition (hole, p) != RingPosition::Outside) {
            return false;
        }
    }
    return true;
}

// Signed distance of p from the line through a and b, positive on the left of a->b.
static double SignedDistanceFromLine (const API_Coord& a, const API_Coord& b, const API_Coord& p)
{
    const double length = std::sqrt (SquaredDistance (a, b));
    if (length <= 0.0) {
        return 0.0;
    }
    return ((b.x - a.x) * (p.y - a.y) - (b.y - a.y) * (p.x - a.x)) / length;
}

static bool SegmentsProperlyCross (const API_Coord& p1, const API_Coord& p2, const API_Coord& q1, const API_Coord& q2)
{
    // Only a proper crossing counts: an endpoint on the other segment (a shared corner
    // or a T-junction) is how neighbouring Zones touch, and that is not an overlap.
    const auto onOppositeSides = [] (double d1, double d2) {
        return (d1 > ZoneBoundaryTolerance && d2 < -ZoneBoundaryTolerance) ||
               (d1 < -ZoneBoundaryTolerance && d2 > ZoneBoundaryTolerance);
    };
    return onOppositeSides (SignedDistanceFromLine (q1, q2, p1), SignedDistanceFromLine (q1, q2, p2)) &&
           onOppositeSides (SignedDistanceFromLine (p1, p2, q1), SignedDistanceFromLine (p1, p2, q2));
}

static bool RingsProperlyCross (const std::vector<API_Coord>& ringA, const std::vector<API_Coord>& ringB)
{
    const size_t nA = ringA.size ();
    const size_t nB = ringB.size ();
    if (nA < 2 || nB < 2) {
        return false;
    }
    for (size_t i = 0, j = nA - 1; i < nA; j = i++) {
        for (size_t k = 0, l = nB - 1; k < nB; l = k++) {
            if (SegmentsProperlyCross (ringA[j], ringA[i], ringB[l], ringB[k])) {
                return true;
            }
        }
    }
    return false;
}

static double SignedArea (const std::vector<API_Coord>& ring)
{
    double area = 0.0;
    const size_t n = ring.size ();
    for (size_t i = 0, j = n - 1; i < n; j = i++) {
        area += ring[j].x * ring[i].y - ring[i].x * ring[j].y;
    }
    return area / 2.0;
}

// Takes a point ZoneProbeOffset inside the midpoint of each edge of the ring - on the
// ring's interior side for an outline, on its exterior side for a hole, so that the
// probe is always within the Zone's own area - and tells whether any of them lies
// strictly inside the other Zone. Catches identical and nested Zones, which have no
// properly crossing edges.
static bool HasProbePointInside (const std::vector<API_Coord>& ring, bool probeTowardsRingInterior, const ZoneArea& other)
{
    const size_t n = ring.size ();
    if (n < 3) {
        return false;
    }
    const bool leftIsInterior = SignedArea (ring) >= 0.0;
    const double sign = (leftIsInterior == probeTowardsRingInterior) ? 1.0 : -1.0;
    for (size_t i = 0, j = n - 1; i < n; j = i++) {
        const API_Coord& a = ring[j];
        const API_Coord& b = ring[i];
        const double length = std::sqrt (SquaredDistance (a, b));
        if (length <= ZoneBoundaryTolerance) {
            continue;
        }
        // The left normal of a->b is (-(b.y - a.y), b.x - a.x).
        const API_Coord probe = {
            (a.x + b.x) / 2.0 - sign * (b.y - a.y) / length * ZoneProbeOffset,
            (a.y + b.y) / 2.0 + sign * (b.x - a.x) / length * ZoneProbeOffset
        };
        if (IsStrictlyInsideZone (other, probe)) {
            return true;
        }
    }
    return false;
}

static bool DoZonesOverlap (const ZoneArea& a, const ZoneArea& b)
{
    std::vector<const std::vector<API_Coord>*> ringsA { &a.outline };
    for (const std::vector<API_Coord>& hole : a.holes) {
        ringsA.push_back (&hole);
    }
    std::vector<const std::vector<API_Coord>*> ringsB { &b.outline };
    for (const std::vector<API_Coord>& hole : b.holes) {
        ringsB.push_back (&hole);
    }
    for (const std::vector<API_Coord>* ringA : ringsA) {
        for (const std::vector<API_Coord>* ringB : ringsB) {
            if (RingsProperlyCross (*ringA, *ringB)) {
                return true;
            }
        }
    }
    if (HasProbePointInside (a.outline, true, b) || HasProbePointInside (b.outline, true, a)) {
        return true;
    }
    for (const std::vector<API_Coord>& hole : a.holes) {
        if (HasProbePointInside (hole, false, b)) {
            return true;
        }
    }
    for (const std::vector<API_Coord>& hole : b.holes) {
        if (HasProbePointInside (hole, false, a)) {
            return true;
        }
    }
    return false;
}

static std::vector<API_Coord> GetRingFromObjectStates (const GS::Array<GS::ObjectState>& coords)
{
    std::vector<API_Coord> ring;
    ring.reserve (coords.GetSize ());
    for (const GS::ObjectState& coord : coords) {
        ring.push_back (Get2DCoordinateFromObjectState (coord));
    }
    return ring;
}

struct ExistingZone {
    API_Guid      guid;
    short         floorInd;
    GS::UniString name;
    GS::UniString numberStr;
    ZoneArea      area;
};

// The project's Zones, read once per CreateZones call rather than once per item: a
// batch of hundreds of Zones into a project with hundreds of Zones would otherwise
// read every Zone's memo for every item. Refresh picks up the Zones the earlier items
// of the same call created, which the later items must not overlap either. Commands
// run one at a time on the main thread, so a file-scope cache that CreateZones::Execute
// sets up and tears down is safe; it never outlives the call, so it cannot go stale.
struct ZoneOverlapCache {
    GS::HashSet<API_Guid>     knownGuids;
    std::vector<ExistingZone> zones;
};

ZoneOverlapCache zoneOverlapCache;

// Adds every Zone of the project not seen before, with its polygons as stored in the
// memo (the first sub-polygon is the outline, the others are holes; arcs as chords).
static void RefreshZoneOverlapCache ()
{
    GS::Array<API_Guid> zoneGuids;
    if (ACAPI_Element_GetElemList (API_ZoneID, &zoneGuids) != NoError) {
        return;
    }
    for (const API_Guid& guid : zoneGuids) {
        if (zoneOverlapCache.knownGuids.Contains (guid)) {
            continue;
        }
        zoneOverlapCache.knownGuids.Add (guid);
        API_Element zone = {};
        zone.header.guid = guid;
        if (ACAPI_Element_Get (&zone) != NoError) {
            continue;
        }
        std::vector<PolygonData> polygons = GetPolygonsFromMemoCoords (guid);
        if (polygons.empty () || polygons[0].coords.size () < 3) {
            continue;
        }
        ExistingZone existing;
        existing.guid = guid;
        existing.floorInd = zone.header.floorInd;
        existing.name = GS::UniString (zone.zone.roomName);
        existing.numberStr = GS::UniString (zone.zone.roomNoStr);
        existing.area.outline = std::move (polygons[0].coords);
        for (size_t i = 1; i < polygons.size (); ++i) {
            existing.area.holes.push_back (std::move (polygons[i].coords));
        }
        zoneOverlapCache.zones.push_back (std::move (existing));
    }
}

// The first existing Zone of the new Zone's story that it would share area with.
// For a manual Zone the polygon is compared; for an automatic one only its reference
// point is known before creation, so it counts when that point is inside a Zone.
// ModifyZones passes the Zone it changes as excludedGuid, which is not compared with itself.
static const ExistingZone* FindOverlappingZone (const API_ZoneType& newZone, short floorInd, const ZoneArea& newZoneArea, const API_Guid& excludedGuid = APINULLGuid)
{
    RefreshZoneOverlapCache ();
    for (const ExistingZone& existing : zoneOverlapCache.zones) {
        if (existing.floorInd != floorInd || existing.guid == excludedGuid) {
            continue;
        }
        const bool overlaps = newZone.manual
            ? DoZonesOverlap (newZoneArea, existing.area)
            : IsStrictlyInsideZone (existing.area, newZone.refPos);
        if (overlaps) {
            return &existing;
        }
    }
    return nullptr;
}

// After ModifyZones has changed the polygon of a Zone, the later items of the same call
// are compared with its new polygon, not with the one cached before the change.
static void UpdateZoneOverlapCacheArea (const API_Guid& guid, const ZoneArea& area)
{
    for (ExistingZone& existing : zoneOverlapCache.zones) {
        if (existing.guid == guid) {
            existing.area = area;
            return;
        }
    }
}

static GS::ObjectState CreateZoneOverlapErrorResponse (const ExistingZone& existing, bool changedPolygon = false)
{
    const GS::UniString subject = changedPolygon ? "The new polygon of the zone" : "The new zone";
    const GS::UniString action = changedPolygon ? "change the polygon" : "create the new zone";
    return CreateErrorResponse (APIERR_BADPARS,
        subject + " would overlap the existing zone '" + existing.numberStr + " " + existing.name + "' (" + APIGuidToString (existing.guid) +
        ") on the same story, which Archicad answers with a modal warning dialog that blocks the API. "
        "Move or delete that zone first, or set allowOverlap to true to " + action + " anyway. "
        "Curved edges are compared by their chords, so a zone that only follows the curved edge of that zone may be refused although nothing overlaps; allowOverlap allows it too.");
}

} // namespace

// The overlap pre-check of CreateZones (#822) for the manual zone RecreateZones makes from the
// polygon of an existing zone: the existing zone itself is left out, as RecreateZones deletes it
// before it creates the new one. The project's zones are read for this call only.
GS::Optional<GS::ObjectState> FindOverlapOfZonePolygon (const API_Guid& zoneGuid, short floorInd)
{
    std::vector<PolygonData> polygons = GetPolygonsFromMemoCoords (zoneGuid);
    if (polygons.empty () || polygons[0].coords.size () < 3) {
        return CreateErrorResponse (APIERR_GENERAL, "The polygon of the zone could not be read.");
    }
    ZoneArea area;
    area.outline = std::move (polygons[0].coords);
    for (size_t i = 1; i < polygons.size (); ++i) {
        area.holes.push_back (std::move (polygons[i].coords));
    }
    API_ZoneType manualZone = {};
    manualZone.manual = true;

    zoneOverlapCache = ZoneOverlapCache {};
    const GS::OnExit cacheGuard ([] () { zoneOverlapCache = ZoneOverlapCache {}; });
    const ExistingZone* overlapped = FindOverlappingZone (manualZone, floorInd, area, zoneGuid);
    if (overlapped != nullptr) {
        return CreateZoneOverlapErrorResponse (*overlapped);
    }
    return {};
}

// The levels of a zone: its height, base offset, top link and floor (finish) thickness.
// Applied by CreateZones (no mask) and, through ApplyZoneSettings, by ModifyZones and
// SetDetailsOfElements. Same rule as for walls and columns: an explicit height unlinks
// the top (relativeTopStory 0), and with a non-zero relativeTopStory Archicad computes
// the height from the story levels and topOffset. When both are given, relativeTopStory
// is applied last and wins. A topOffset given together with a new top link is written
// once more after the change, by ReapplyZoneTopOffset (#1869).
static GS::Optional<GS::ObjectState> ApplyZoneLevels (const GS::ObjectState& details, API_ZoneType& zone, API_Element* mask)
{
    double height = 0.0;
    if (details.Get ("height", height)) {
        if (height <= 0.0) {
            return CreateErrorResponse (APIERR_BADPARS, "height must be greater than 0.");
        }
        zone.roomHeight = height;
        zone.relativeTopStory = 0;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET ((*mask), API_ZoneType, roomHeight);
            ACAPI_ELEMENT_MASK_SET ((*mask), API_ZoneType, relativeTopStory);
        }
    }

    double bottomOffset = 0.0;
    if (details.Get ("bottomOffset", bottomOffset)) {
        zone.roomBaseLev = bottomOffset;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET ((*mask), API_ZoneType, roomBaseLev);
        }
    }

    double topOffset = 0.0;
    if (details.Get ("topOffset", topOffset)) {
        zone.roomTopOffset = topOffset;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET ((*mask), API_ZoneType, roomTopOffset);
        }
    }

    double relativeTopStory = 0.0;
    if (details.Get ("relativeTopStory", relativeTopStory)) {
        zone.relativeTopStory = static_cast<short> (relativeTopStory);
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET ((*mask), API_ZoneType, relativeTopStory);
        }
    }

    double floorThickness = 0.0;
    if (details.Get ("floorThickness", floorThickness)) {
        if (floorThickness < 0.0) {
            return CreateErrorResponse (APIERR_BADPARS, "floorThickness must not be negative.");
        }
        zone.roomFlThick = floorThickness;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET ((*mask), API_ZoneType, roomFlThick);
        }
    }

    return {};
}

// Reported live (#1869): when one ACAPI_Element_Change links the top of a zone with an
// explicit height to a story (relativeTopStory 0 -> non-zero) and also sets roomTopOffset,
// Archicad keeps the zone's top where it was and computes roomTopOffset from it, so the
// given topOffset is lost. The same topOffset in a change of its own is applied, so it is
// written again once the link is in place.
GSErrCode ReapplyZoneTopOffset (const GS::ObjectState& details, const API_Guid& zoneGuid)
{
    double topOffset = 0.0;
    if (!details.Contains ("relativeTopStory") || !details.Get ("topOffset", topOffset)) {
        return NoError;
    }

    API_Element element = {};
    element.header.guid = zoneGuid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return err;
    }
    if (element.zone.relativeTopStory == 0 || std::fabs (element.zone.roomTopOffset - topOffset) < 1e-9) {
        return NoError;
    }

    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    element.zone.roomTopOffset = topOffset;
    ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, roomTopOffset);
    return ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
}

// The letter size of the zone (roomLSize, #2867), in millimetres as Archicad stores it, not in
// metres like the other lengths. Applied by CreateZones (no mask) and, through ApplyZoneSettings,
// by ModifyZones and SetDetailsOfElements.
static GS::Optional<GS::ObjectState> ApplyZoneLetterSize (const GS::ObjectState& details, API_ZoneType& zone, API_Element* mask)
{
    double roomLSize = 0.0;
    if (details.Get ("roomLSize", roomLSize)) {
        if (roomLSize <= 0.0) {
            return CreateErrorResponse (APIERR_BADPARS, "roomLSize must be greater than 0.");
        }
        zone.roomLSize = roomLSize;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET ((*mask), API_ZoneType, roomLSize);
        }
    }
    return {};
}

// The link of the zone to its home story (linkToSettings, #3773). Applied by CreateZones (no
// mask) and, through ApplyZoneSettings, by ModifyZones and SetDetailsOfElements, which read it back
// (GetUnappliedZoneSettings): a value Archicad does not keep fails the item, and the zone is put back.
static GS::Optional<GS::ObjectState> ApplyZoneLinkToSettings (const GS::ObjectState& details, API_ZoneType& zone, API_Element* mask)
{
    const GS::ObjectState* linkOS = details.Get ("linkToSettings");
    if (linkOS == nullptr) {
        return {};
    }
    Int32 homeStoryDifference = zone.linkToSettings.homeStoryDifference;
    if (linkOS->Get ("homeStoryDifference", homeStoryDifference)) {
        zone.linkToSettings.homeStoryDifference = static_cast<short> (homeStoryDifference);
    }
    bool newCreationMode = false;
    if (linkOS->Get ("newCreationMode", newCreationMode)) {
        zone.linkToSettings.newCreationMode = newCreationMode;
    }
    if (mask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, linkToSettings);
        ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, linkToSettings.homeStoryDifference);
        ACAPI_ELEMENT_MASK_SET (*mask, API_ZoneType, linkToSettings.newCreationMode);
    }
    return {};
}

GS::Optional<GS::ObjectState> ApplyZoneSettings (const GS::ObjectState& details, API_Element& element, API_Element& mask)
{
    if (details.Contains ("name")) {
        if (!SetUCharProperty (&details, "name", element.zone.roomName)) {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid name parameter.");
        }
        ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, roomName);
    }

    if (details.Contains ("numberStr")) {
        if (!SetUCharProperty (&details, "numberStr", element.zone.roomNoStr)) {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid numberStr parameter.");
        }
        ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, roomNoStr);
    }

    const GS::ObjectState* categoryAttributeId = details.Get ("categoryAttributeId");
    if (categoryAttributeId != nullptr) {
        // Refused instead of silently setting an invalid category, as CreateZones would.
        API_Attribute category = {};
        category.header.typeID = API_ZoneCatID;
        category.header.guid = GetGuidFromObjectState (*categoryAttributeId);
        if (category.header.guid == APINULLGuid || ACAPI_Attribute_Get (&category) != NoError) {
            return CreateErrorResponse (APIERR_BADPARS, "No Zone Category attribute was found for categoryAttributeId.");
        }
        element.zone.catInd = category.header.index;
        ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, catInd);
    }

    const GS::ObjectState* stampPosition = details.Get ("stampPosition");
    if (stampPosition != nullptr) {
        element.zone.pos = Get2DCoordinateFromObjectState (*stampPosition);
        ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, pos);
    }
    if (details.Get ("stampAngle", element.zone.stampAngle)) {
        ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, stampAngle);
    }
    if (details.Get ("fixedStampAngle", element.zone.fixedAngle)) {
        ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, fixedAngle);
    }

    // The same helper and key names as CreateZones.
    const GS::Optional<GS::UniString> contourAndFillError = ApplyZoneContourAndCoverFill (details, element.zone, &mask);
    if (contourAndFillError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, *contourAndFillError);
    }
    const GS::Optional<GS::UniString> surfaceError = ApplyZoneSurface (details, element.zone, &mask);
    if (surfaceError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, *surfaceError);
    }

    const GS::Optional<GS::UniString> displayError = ApplyZoneDisplayStampPenAndReduction (details, element.zone, &mask);
    if (displayError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, *displayError);
    }

    const GS::Optional<GS::ObjectState> letterSizeError = ApplyZoneLetterSize (details, element.zone, &mask);
    if (letterSizeError.HasValue ()) {
        return letterSizeError;
    }

    const GS::Optional<GS::ObjectState> linkError = ApplyZoneLinkToSettings (details, element.zone, &mask);
    if (linkError.HasValue ()) {
        return linkError;
    }

    // How an automatic zone finds its boundary: the walls' reference lines or their inner edges
    // (refLineFlag), as GetDetailsOfElements returns it; read back by GetUnappliedZoneSettings.
    GS::UniString boundaryMethod;
    if (details.Get ("boundaryMethod", boundaryMethod)) {
        if (boundaryMethod != "ReferenceLine" && boundaryMethod != "InnerEdge") {
            return CreateErrorResponse (APIERR_BADPARS, "boundaryMethod must be ReferenceLine or InnerEdge.");
        }
        element.zone.refLineFlag = boundaryMethod == "ReferenceLine";
        ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, refLineFlag);
    }

    return ApplyZoneLevels (details, element.zone, &mask);
}

CreateZonesCommand::CreateZonesCommand () :
    CreateElementsCommandBase ("CreateZones", API_ZoneID, "zonesData")
{
}

// An automatic zone - one placed by geometry.referencePosition - is found around its
// reference point on the story that is ACTIVE in the floor plan, not on the story its
// floorIndex names: with any other story active ACAPI_Element_Create answers APIERR_GENERAL
// ("Failed to create new Zone"), and the very same call succeeds once that story is
// activated with ChangeWindow (#853). A manual zone is created on its floorIndex from
// any story.
//
// So the items whose automatic zone names a story other than the active one are created
// with that story made active (APIStory_GoTo, which is what ChangeWindow and SetStories
// use), and the previously active story is put back afterwards. The story is switched
// outside the undoable command, as those two commands do, so the items are created in
// groups of one story each - one undoable command per group - and the responses are put
// back in the order of the request. A call with no such item runs exactly as before.
GS::ObjectState CreateZonesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const
{
    // The overlap pre-check (see SetTypeSpecificParameters) caches the project's Zones
    // for the duration of this call only, across all the story groups below: the Zones
    // created by an earlier group are picked up by the next refresh.
    zoneOverlapCache = ZoneOverlapCache {};
    const GS::OnExit cacheGuard ([] () { zoneOverlapCache = ZoneOverlapCache {}; });

    GS::Array<GS::ObjectState> zonesData;
    parameters.Get (arrayFieldName, zonesData);

    API_StoryInfo storyInfo = {};
    const GSErrCode storyErr = ACAPI_ProjectSetting_GetStorySettings (&storyInfo);
    BMKillHandle (reinterpret_cast<GSHandle*> (&storyInfo.data));
    if (storyErr != NoError) {
        return CreateElementsCommandBase::Execute (parameters, processControl);
    }
    const short originalActStory = storyInfo.actStory;

    // The story each item needs active: its floorIndex for an automatic zone, the active
    // story for everything else (a manual zone, or an automatic one without floorIndex,
    // which stays on the story of the Zone tool defaults).
    std::vector<short> itemStories;
    std::vector<short> storiesInOrder;
    itemStories.reserve (zonesData.GetSize ());
    for (const GS::ObjectState& data : zonesData) {
        short story = originalActStory;
        const GS::ObjectState* geometry = data.Get ("geometry");
        if (geometry != nullptr && geometry->Get ("referencePosition") != nullptr) {
            data.Get ("floorIndex", story);
        }
        itemStories.push_back (story);
        if (std::find (storiesInOrder.begin (), storiesInOrder.end (), story) == storiesInOrder.end ()) {
            storiesInOrder.push_back (story);
        }
    }

    const bool needsStorySwitch = std::any_of (itemStories.begin (), itemStories.end (),
        [&] (short story) { return story != originalActStory; });
    if (!needsStorySwitch) {
        return CreateElementsCommandBase::Execute (parameters, processControl);
    }

    short activeStory = originalActStory;
    const GS::OnExit restoreActiveStory ([&] () {
        if (activeStory != originalActStory) {
            API_StoryCmdType storyCmd = {};
            storyCmd.action = APIStory_GoTo;
            storyCmd.index  = originalActStory;
            ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
        }
    });

    std::vector<GS::ObjectState> results (zonesData.GetSize ());
    for (const short story : storiesInOrder) {
        GS::ObjectState groupParameters;
        const auto& groupItems = groupParameters.AddList<GS::ObjectState> ("zonesData");
        std::vector<size_t> groupIndices;
        for (size_t i = 0; i < itemStories.size (); ++i) {
            if (itemStories[i] == story) {
                groupItems (zonesData[static_cast<GS::UIndex> (i)]);
                groupIndices.push_back (i);
            }
        }

        if (story != activeStory) {
            API_StoryCmdType storyCmd = {};
            storyCmd.action = APIStory_GoTo;
            storyCmd.index  = story;
            const GSErrCode err = ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
            if (err != NoError) {
                // Archicad would answer the create with the bare "Failed to create new Zone"
                // of the issue; say what it actually needs instead.
                const GS::UniString message = GS::UniString::Printf (
                    "Failed to activate story %d in the floor plan, where an automatic zone is found around its referencePosition; "
                    "see GetStories for the valid story indices, or activate the story with ChangeWindow first.",
                    static_cast<int> (story));
                for (const size_t i : groupIndices) {
                    results[i] = CreateErrorResponse (err, message);
                }
                continue;
            }
            activeStory = story;
        }

        const GS::ObjectState groupResponse = CreateElementsCommandBase::Execute (groupParameters, processControl);
        GS::Array<GS::ObjectState> groupElements;
        groupResponse.Get ("elements", groupElements);
        for (size_t k = 0; k < groupIndices.size (); ++k) {
            results[groupIndices[k]] = k < groupElements.GetSize ()
                ? groupElements[static_cast<GS::UIndex> (k)]
                : CreateErrorResponse (APIERR_GENERAL, "Failed to create new Zone");
        }
    }

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");
    for (const GS::ObjectState& result : results) {
        elements (result);
    }
    return response;
}

GS::Optional<GS::UniString> CreateZonesCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "zonesData": {
            "type": "array",
            "description": "Array of data to create Zones.",
            "items": {
                "type": "object",
                "description" : "The parameters of the new Zone.",
                "properties" : {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new element (the ID field of the Settings dialog, shown in schedules and labels; the same string GetDetailsOfElements returns as id). When omitted the element gets the next automatic ID of its tool."
                    },
                    "floorIndex": {
                        "type": "number",
                        "description" : "Optional story index of the new zone. An automatic zone (geometry.referencePosition) is found around its reference point on this story, which is made active in the floor plan while the zone is created; the previously active story is restored afterwards."
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "layerIndex": {
                        "type": "integer",
                        "minimum": 1,
                        "description": "Optional layer attribute index to place the new element on. It must be an existing, unlocked layer. When omitted the element gets the layer of the favorite or of the tool defaults."
                    },
                    "name": {
                        "type": "string",
                        "description" : "Name of the zone."
                    },
                    "numberStr": {
                        "type": "string",
                        "description" : "Zone number."	
                    },
                    "categoryAttributeId": {
                        "$ref": "#/AttributeId",
                        "description" : "The identifier of the zone category attribute."	
                    },
                    "stampPosition": {
                        "$ref": "#/Coordinate2D",
                        "description" : "Position of the origin of the zone stamp."
                    },
                    "stampAngle": {
                        "type": "number",
                        "description" : "Optional zone stamp rotation angle in radians."
                    },
                    "fixedStampAngle": {
                        "type": "boolean",
                        "description" : "If true, the zone stamp angle remains fixed when the element is rotated."
                    },
                    "contourLine": {
                        "$ref": "#/ZoneContourLine",
                        "description": "Optional contour line of the zone. Fields that are left out keep the value of the favorite or of the Zone tool defaults."
                    },
                    "coverFill": {
                        "$ref": "#/ZoneCoverFill",
                        "description": "Optional cover fill of the zone. Fields that are left out keep the value of the favorite or of the Zone tool defaults."
                    },
                    "surface": {
                        "$ref": "#/ZoneSurface",
                        "description": "Optional 3D surface of the zone (the Model panel). Fields that are left out keep the value of the favorite or of the Zone tool defaults."
                    },
                    "polygonDisplay": {
                        "$ref": "#/ZonePolygonDisplay",
                        "description": "Optional zone polygon display: Gross uses the reference line of the bounding walls, Net their inner edges. Only has an effect for a zone whose boundary is the reference line of the walls. When omitted, the value of the favorite or of the Zone tool defaults is kept."
                    },
                    "stampPen": {
                        "$ref": "#/ZoneStampPen",
                        "description": "Optional pen of the zone stamp. Fields that are left out keep the value of the favorite or of the Zone tool defaults."
                    },
                    "reducePercent": {
                        "$ref": "#/ZoneReducePercent",
                        "description": "Optional percentage the calculated area of the zone is reduced by; 0 means no reduction. When omitted, the value of the favorite or of the Zone tool defaults is kept."
                    },
                    "allowOverlap": {
                        "type": "boolean",
                        "description" : "Optional, defaults to false. Archicad answers a new zone whose area overlaps an existing zone on the same story with a modal warning dialog that blocks the API until it is dismissed, so by default such an item fails with an error naming the overlapping zone and no element is created for it. Set it to true to skip this check and create the zone anyway; the dialog may then appear. Zones that only touch (a shared edge or corner) do not overlap; curved edges are checked by their chords, and an automatic zone counts as overlapping when its referencePosition lies inside an existing zone."
                    },

                    "height": {
                        "type": "number",
                        "minimum": 0.0, "not": {"enum": [0.0]},
                        "description" : "Optional height of the zone from its bottom. Sets relativeTopStory to 0 (explicit height); when omitted, the height and top link of the favorite or of the Zone tool defaults are kept. Do not combine with relativeTopStory."
                    },
                    "bottomOffset": {
                        "type": "number",
                        "description" : "Optional base level of the zone relative to its home story level."
                    },
                    "topOffset": {
                        "type": "number",
                        "description" : "Optional offset of the top of the zone from the linked top story level. Only has an effect when relativeTopStory is non-zero."
                    },
                    "relativeTopStory": {
                        "type": "number",
                        "description" : "Optional top link: non-zero links the top of the zone to another story, relative to its home story (1 is the story above), instead of an explicit height. Do not combine with height."
                    },
                    "floorThickness": {
                        "type": "number",
                        "minimum": 0.0,
                        "description" : "Optional thickness of the floor finish (subfloor thickness) of the zone."
                    },
                    "roomLSize": {
                        "type": "number",
                        "minimum": 0.0, "not": {"enum": [0.0]},
                        "description" : "Optional letter size of the zone (roomLSize of the Archicad API) in millimetres, not in metres like the other lengths. The zone stamps of the current Archicad libraries size their texts with their own parameters (GetGDLParametersOfElements, SetGDLParametersOfElements), so this value may not change how the stamp looks."
                    },
                    "linkToSettings": {
                        "$ref": "#/LinkToSettings",
                        "description": "Optional link of the zone to its home story. With newCreationMode true, homeStoryDifference (a number of stories) selects the home story relative to the story active in the floor plan, and floorIndex is not used for it; otherwise Archicad fills homeStoryDifference from the home story."
                    },
                    "geometry": {
                        "$ref": "#/ZoneCreationGeometry"
                    }
                },
                "additionalProperties": false,
                "required": [
                    "name",
                    "numberStr",
                    "geometry"
                ]
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "zonesData"
    ]
})";
}

GS::Optional<GS::ObjectState> CreateZonesCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& /*stories*/, const GS::ObjectState& parameters) const
{
    parameters.Get ("floorIndex", element.header.floorInd);

    const GS::Optional<GS::ObjectState> layerError = ApplyLayerIndexFromParameters (parameters, element);
    if (layerError.HasValue ()) {
        return layerError;
    }

    const API_Guid categoryAttrGuid = GetGuidFromArrayItem ("categoryAttributeId", parameters);
    if (categoryAttrGuid != APINULLGuid) {
        element.zone.catInd = GetAttributeIndexFromGuid (API_ZoneCatID, categoryAttrGuid);
    }

    if (!SetUCharProperty (&parameters, "name", element.zone.roomName)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing name parameter.");
    }

    if (!SetUCharProperty (&parameters, "numberStr", element.zone.roomNoStr)) {
        return CreateErrorResponse (APIERR_BADPARS, "Invalid or missing numberStr parameter.");
    }

    GS::ObjectState geometry;
    if (!parameters.Get ("geometry", geometry)) {
        return CreateErrorResponse (APIERR_BADPARS, "geometry parameter is missing.");
    }

    GS::ObjectState stampPosition;
    parameters.Get ("stampPosition", stampPosition);
    parameters.Get ("stampAngle", element.zone.stampAngle);

    bool fixedAngle = false;
    parameters.Get ("fixedStampAngle", fixedAngle);
    element.zone.fixedAngle = fixedAngle;

    const GS::Optional<GS::UniString> contourAndFillError = ApplyZoneContourAndCoverFill (parameters, element.zone, nullptr);
    if (contourAndFillError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, *contourAndFillError);
    }
    const GS::Optional<GS::UniString> surfaceError = ApplyZoneSurface (parameters, element.zone, nullptr);
    if (surfaceError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, *surfaceError);
    }

    const GS::Optional<GS::UniString> displayError = ApplyZoneDisplayStampPenAndReduction (parameters, element.zone, nullptr);
    if (displayError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, *displayError);
    }

    // Filled for a manual zone; the overlap pre-check at the end compares it with the
    // zones already on the story (see the comment above the ZoneArea helpers).
    ZoneArea newZoneArea;

    auto levelsError = ApplyZoneLevels (parameters, element.zone, nullptr);
    if (levelsError.HasValue ()) {
        return levelsError;
    }

    auto letterSizeError = ApplyZoneLetterSize (parameters, element.zone, nullptr);
    if (letterSizeError.HasValue ()) {
        return letterSizeError;
    }

    auto linkError = ApplyZoneLinkToSettings (parameters, element.zone, nullptr);
    if (linkError.HasValue ()) {
        return linkError;
    }

    GS::ObjectState referencePosition;
    if (geometry.Get ("referencePosition", referencePosition)) {
        element.zone.manual = false;

        element.zone.refPos = Get2DCoordinateFromObjectState (referencePosition);

        element.zone.pos = stampPosition.IsEmpty() ? element.zone.refPos : Get2DCoordinateFromObjectState (stampPosition);
    } else {
        element.zone.manual = true;

        GS::Array<GS::ObjectState> polygonCoordinates;
        GS::Array<GS::ObjectState> polygonArcs;
        GS::Array<GS::ObjectState> holes;
        if (!geometry.Get ("polygonCoordinates", polygonCoordinates)) {
            return CreateErrorResponse (APIERR_BADPARS, "polygonCoordinates parameter is missing in geometry.");
        }

        geometry.Get ("polygonArcs", polygonArcs);
        geometry.Get ("holes", holes);
        if (polygonCoordinates.GetSize () < 3) {
            return CreateErrorResponse (APIERR_BADPARS, "'polygonCoordinates' must contain at least 3 coordinates.");
        }
        if (IsSame2DCoordinate (polygonCoordinates.GetFirst (), polygonCoordinates.GetLast ())) {
            polygonCoordinates.Pop ();
        }
        auto holesError = ValidateHoles (holes);
        if (holesError.HasValue ()) {
            return CreateErrorResponse (APIERR_BADPARS, holesError.Get ());
        }
        element.zone.poly.nCoords	= polygonCoordinates.GetSize() + 1;
        element.zone.poly.nSubPolys	= 1;
        element.zone.poly.nArcs		= polygonArcs.GetSize ();
        newZoneArea.outline = GetRingFromObjectStates (polygonCoordinates);

        for (const GS::ObjectState& hole : holes) {
            GS::Array<GS::ObjectState> holePolygonOutline;
            GS::Array<GS::ObjectState> holePolygonArcs;
            if (GetHoleGeometry (hole, holePolygonOutline, holePolygonArcs)) {
                element.zone.poly.nCoords += holePolygonOutline.GetSize () + 1;
                ++element.zone.poly.nSubPolys;
                element.zone.poly.nArcs += holePolygonArcs.GetSize ();
                newZoneArea.holes.push_back (GetRingFromObjectStates (holePolygonOutline));
            }
        }

        memo.coords = reinterpret_cast<API_Coord**> (BMAllocateHandle ((element.zone.poly.nCoords + 1) * sizeof (API_Coord), ALLOCATE_CLEAR, 0));
        memo.pends = reinterpret_cast<Int32**> (BMAllocateHandle ((element.zone.poly.nSubPolys + 1) * sizeof (Int32), ALLOCATE_CLEAR, 0));
        memo.parcs = reinterpret_cast<API_PolyArc**> (BMAllocateHandle (element.zone.poly.nArcs * sizeof (API_PolyArc), ALLOCATE_CLEAR, 0));
        if (memo.coords == nullptr || memo.pends == nullptr || (memo.parcs == nullptr && element.zone.poly.nArcs > 0)) {
            return CreateErrorResponse (APIERR_MEMFULL, "Failed to allocate the polygon of the zone.");
        }

        Int32 iCoord = 1;
        Int32 iArc = 0;
        Int32 iPends = 1;
        AddPolyToMemo(polygonCoordinates,
                      polygonArcs,
                      iCoord,
                      iArc,
                      iPends,
                      memo);

        for (const GS::ObjectState& hole : holes) {
            GS::Array<GS::ObjectState> holePolygonOutline;
            GS::Array<GS::ObjectState> holePolygonArcs;
            if (GetHoleGeometry (hole, holePolygonOutline, holePolygonArcs)) {
                AddPolyToMemo (holePolygonOutline,
                              holePolygonArcs,
                              iCoord,
                              iArc,
                              iPends,
                              memo);
            }
        }

        element.zone.pos = stampPosition.IsEmpty() ? (*memo.coords)[1] : Get2DCoordinateFromObjectState (stampPosition);
    }

    // Fail an item that would overlap a zone of the same story before ACAPI_Element_Create
    // opens Archicad's modal overlap warning, which blocks the API until someone clicks it
    // (#822). The zones created by the earlier items of the same call are already in the
    // project, so they are compared too.
    bool allowOverlap = false;
    parameters.Get ("allowOverlap", allowOverlap);
    if (!allowOverlap) {
        const ExistingZone* overlapped = FindOverlappingZone (element.zone, element.header.floorInd, newZoneArea);
        if (overlapped != nullptr) {
            return CreateZoneOverlapErrorResponse (*overlapped);
        }
    }

    return {};
}

// The new polygon of a manual zone for ModifyZones: the same geometry (polygonCoordinates,
// polygonArcs, holes) and the same checks as a manual zone of CreateZones. The memo is built
// as for a Hatch, also a closed polygon with holes whose memo is changed in place
// (BuildHatchPolygonMemo); the arcs are indexed the same way as in CreateZones.
static GS::Optional<GS::UniString> BuildZonePolygonMemo (const GS::ObjectState& geometry, API_ZoneType& zone, API_ElementMemo& memo, ZoneArea& area)
{
    if (geometry.Get ("referencePosition") != nullptr) {
        return GS::UniString ("geometry.referencePosition cannot be changed: an automatic zone is placed around its reference point when it is created. "
            "Give the polygon of a manual zone (polygonCoordinates, polygonArcs, holes), or recreate the zone with CreateZones.");
    }

    GS::Array<GS::ObjectState> polygonCoordinates;
    GS::Array<GS::ObjectState> polygonArcs;
    GS::Array<GS::ObjectState> holes;
    if (!geometry.Get ("polygonCoordinates", polygonCoordinates)) {
        return GS::UniString ("polygonCoordinates parameter is missing in geometry.");
    }
    geometry.Get ("polygonArcs", polygonArcs);
    geometry.Get ("holes", holes);

    if (polygonCoordinates.GetSize () >= 2 && IsSame2DCoordinate (polygonCoordinates.GetFirst (), polygonCoordinates.GetLast ())) {
        polygonCoordinates.Pop ();
    }
    if (polygonCoordinates.GetSize () < 3) {
        return GS::UniString ("'polygonCoordinates' must contain at least 3 different coordinates.");
    }
    const GS::Optional<GS::UniString> holesError = ValidateHoles (holes);
    if (holesError.HasValue ()) {
        return holesError;
    }

    area.outline = GetRingFromObjectStates (polygonCoordinates);
    area.holes.clear ();
    for (const GS::ObjectState& hole : holes) {
        GS::Array<GS::ObjectState> holePolygonOutline;
        GS::Array<GS::ObjectState> holePolygonArcs;
        if (GetHoleGeometry (hole, holePolygonOutline, holePolygonArcs)) {
            area.holes.push_back (GetRingFromObjectStates (holePolygonOutline));
        }
    }

    if (!BuildHatchPolygonMemo (polygonCoordinates, polygonArcs, holes, zone.poly, memo)) {
        return GS::UniString ("Out of memory while building the polygon of the zone.");
    }
    return {};
}

ModifyZonesCommand::ModifyZonesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyZonesCommand::GetName () const
{
    return "ModifyZones";
}

GS::Optional<GS::UniString> ModifyZonesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "zonesWithDetails": {
                "type": "array",
                "description": "Array of Zone elements to modify, with the fields to change. Only the given fields are changed and the omitted fields are kept; the polygon is kept unless geometry is given. The same fields as the ZoneSettings of SetDetailsOfElements, plus geometry and allowOverlap.",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": { "$ref": "#/ElementId" },
                        "name": { "type": "string", "description": "Name of the zone." },
                        "numberStr": { "type": "string", "description": "Zone number." },
                        "categoryAttributeId": { "$ref": "#/AttributeId", "description": "The identifier of the zone category attribute." },
                        "stampPosition": { "$ref": "#/Coordinate2D", "description": "Position of the origin of the zone stamp." },
                        "stampAngle": { "type": "number", "description": "Rotation angle of the zone stamp in radians." },
                        "fixedStampAngle": { "type": "boolean", "description": "If true, the zone stamp angle remains fixed when the element is rotated." },
                        "height": { "type": "number", "minimum": 0.0, "not": {"enum": [0.0]}, "description": "Height of the zone from its bottom. Sets relativeTopStory to 0 (explicit height), so do not combine it with relativeTopStory in the same call: whichever is applied last wins." },
                        "bottomOffset": { "type": "number", "description": "Base level of the zone relative to its home story level." },
                        "topOffset": { "type": "number", "description": "Offset of the top of the zone from the linked top story level. Only has an effect when relativeTopStory is non-zero." },
                        "relativeTopStory": { "type": "number", "description": "Non-zero links the top of the zone to another story, relative to its home story (1 is the story above), instead of an explicit height. Do not set together with height in the same call, see the note on height." },
                        "floorThickness": { "type": "number", "minimum": 0.0, "description": "Thickness of the floor finish (subfloor thickness) of the zone." },
                        "roomLSize": { "type": "number", "minimum": 0.0, "not": {"enum": [0.0]}, "description": "Letter size of the zone (roomLSize of the Archicad API) in millimetres, not in metres like the other lengths. The zone stamps of the current Archicad libraries size their texts with their own parameters (GetGDLParametersOfElements, SetGDLParametersOfElements), so this value may not change how the stamp looks." },
                        "linkToSettings": { "$ref": "#/LinkToSettings", "description": "The link of the zone to its home story: homeStoryDifference, a number of stories, is written and read back, and the item fails when Archicad does not keep it. newCreationMode, an instruction for creating an element, is written and read back too: Archicad does not keep it on an existing zone, so the item fails and the zone is put back as it was." },
                        "boundaryMethod": { "type": "string", "enum": [ "ReferenceLine", "InnerEdge" ], "description": "How an automatic zone finds its boundary: the reference lines of the walls around it or their inner edges, as GetDetailsOfElements returns it. Written on its own, last, with every write path of the API, and read back: Archicad keeps it on an automatic zone; on a manual zone it keeps none, and the item fails, naming it, and the zone is put back as it was." },
                        "contourLine": { "$ref": "#/ZoneContourLine", "description": "Contour line of the zone. Only the given fields are changed." },
                        "coverFill": { "$ref": "#/ZoneCoverFill", "description": "Cover fill of the zone. Only the given fields are changed." },
                        "surface": { "$ref": "#/ZoneSurface", "description": "3D surface of the zone (the Model panel). Only the given fields are changed." },
                        "polygonDisplay": { "$ref": "#/ZonePolygonDisplay" },
                        "stampPen": { "$ref": "#/ZoneStampPen", "description": "Pen of the zone stamp. Only the given fields are changed." },
                        "reducePercent": { "$ref": "#/ZoneReducePercent" },
                        "geometry": { "$ref": "#/ManualZoneGeometry", "description": "Optional new polygon of a manual zone (isManual true in GetDetailsOfElements): its outline, arcs and holes, the same geometry as a manual zone of CreateZones. The whole polygon is replaced and the zone keeps its GUID, properties and other settings; the stamp stays where it is unless stampPosition is given too. Refused for an automatic zone, whose polygon Archicad computes from its boundaries (see UpdateZones)." },
                        "allowOverlap": { "type": "boolean", "description": "Optional, defaults to false, only used with geometry. As in CreateZones: a new polygon that would overlap another zone on the same story fails with an error naming that zone instead of risking Archicad's modal overlap warning, which blocks the API. Set it to true to change the polygon anyway." }
                    },
                    "additionalProperties": false,
                    "required": ["elementId"]
                }
            }
        },
        "additionalProperties": false,
        "required": ["zonesWithDetails"]
    })";
}

GS::Optional<GS::UniString> ModifyZonesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": { "$ref": "#/ExecutionResults" }
        },
        "additionalProperties": false,
        "required": ["executionResults"]
    })";
}

// boundaryMethod of ModifyZones (refLineFlag), written on its own, after the other keys, and read back
// with every write path (WriteFieldsFirstAndReadBack).
static bool ApplyZoneFieldsWrittenLast (const GS::ObjectState& item, API_Element& wanted, API_Element& mask)
{
    GS::UniString boundaryMethod;
    if (!item.Get ("boundaryMethod", boundaryMethod) || (boundaryMethod != "ReferenceLine" && boundaryMethod != "InnerEdge")) {
        return false;
    }
    wanted.zone.refLineFlag = boundaryMethod == "ReferenceLine";
    ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, refLineFlag);
    return true;
}

static GS::UniString ZoneFieldsWrittenLastNotKept (const GS::ObjectState& item, const API_Element& wanted, const API_Element& got)
{
    if (!item.Contains ("boundaryMethod") || wanted.zone.refLineFlag == got.zone.refLineFlag) {
        return {};
    }
    return GS::UniString ("boundaryMethod (it stayed ") + (got.zone.refLineFlag ? "ReferenceLine" : "InnerEdge") + ")";
}

GS::ObjectState ModifyZonesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> zonesWithDetails;
    parameters.Get ("zonesWithDetails", zonesWithDetails);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ElementChangeReporter changeReporter;
    changeReporter.AddElementIdsOf (zonesWithDetails);

    // The overlap check of a new polygon (geometry) reads the project's Zones once per call,
    // as CreateZones does; see ZoneOverlapCache.
    zoneOverlapCache = ZoneOverlapCache {};
    const GS::OnExit cacheGuard ([] () { zoneOverlapCache = ZoneOverlapCache {}; });

    CallUndoableCommand ("ModifyZones",[&] () -> GSErrCode {
        for (const GS::ObjectState& item : zonesWithDetails) {
            const GS::ObjectState* elementId = item.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            API_Element element = {};
            element.header.guid = GetGuidFromObjectState (*elementId);
            GSErrCode err = ACAPI_Element_Get (&element);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to find the element"));
                continue;
            }
            if (GetElemTypeId (element.header) != API_ZoneID) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "Element is not a Zone."));
                continue;
            }

            // The zone as it was before the first write, put back with one mask for every write when the item fails.
            ElementWrites writes (element, "zone");
            API_Element mask = {};
            ACAPI_ELEMENT_MASK_CLEAR (mask);
            auto settingsError = ApplyZoneSettings (item, element, mask);
            if (settingsError.HasValue ()) {
                executionResults (CreateFailedExecutionResult (*settingsError));
                continue;
            }

            // The boundary method is written last: in the command that changed it, Archicad 30 refuses any
            // further change of an automatic zone, so it could not be put back when another setting is refused.
            element.zone.refLineFlag = writes.Original ().zone.refLineFlag;
            ACAPI_ELEMENT_MASK_CLEAR1 (mask, API_ZoneType, refLineFlag);

            // Without geometry no memo is passed, so the polygon is kept as it is.
            API_ElementMemo memo = {};
            const GS::OnExit memoGuard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
            UInt64 memoMask = 0;
            ZoneArea newZoneArea;
            const GS::ObjectState* geometry = item.Get ("geometry");
            if (geometry != nullptr) {
                if (!element.zone.manual) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS,
                        "The polygon of an automatic zone cannot be given: Archicad computes it from the zone's boundaries (see UpdateZones). Only a manual zone (isManual true in GetDetailsOfElements) takes geometry."));
                    continue;
                }
                const GS::Optional<GS::UniString> geometryError = BuildZonePolygonMemo (*geometry, element.zone, memo, newZoneArea);
                if (geometryError.HasValue ()) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS, *geometryError));
                    continue;
                }

                // As in CreateZones (#822): fail before Archicad can open its modal overlap warning.
                bool allowOverlap = false;
                item.Get ("allowOverlap", allowOverlap);
                if (!allowOverlap) {
                    const ExistingZone* overlapped = FindOverlappingZone (element.zone, element.header.floorInd, newZoneArea, element.header.guid);
                    if (overlapped != nullptr) {
                        executionResults (CreateFailedExecutionResult (CreateZoneOverlapErrorResponse (*overlapped, true)));
                        continue;
                    }
                }

                ACAPI_ELEMENT_MASK_SET (mask, API_ZoneType, poly);
                memoMask = APIMemoMask_Polygon;
            }

            if (memoMask != 0 && writes.KeepMemo (memoMask) != NoError) {
                executionResults (CreateFailedExecutionResult (APIERR_GENERAL, "Failed to read the polygon of the zone before the change, so nothing was changed."));
                continue;
            }

            err = ACAPI_Element_Change (&element, &mask, memoMask != 0 ? &memo : nullptr, memoMask, true);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, geometry != nullptr ? "Failed to modify the zone or to change its polygon." : "Failed to modify the zone."));
                continue;
            }
            if (geometry != nullptr) {
                UpdateZoneOverlapCacheArea (element.header.guid, newZoneArea);
            }

            err = ReapplyZoneTopOffset (item, element.header.guid);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "The zone was modified, but Archicad did not apply topOffset."));
                continue;
            }
            if (item.GetFieldCount () > 2 || !item.Contains ("boundaryMethod")) {
                writes.Add (writes.Original (), element, mask, memoMask != 0);
            }
            const GS::Optional<GS::UniString> unappliedError = GetUnappliedZoneSettings (element.header.guid, item, false);
            if (unappliedError.HasValue ()) {
                const GS::UniString notPutBack = PutWholeElementBack (writes.Original (), writes.Mask (), sizeof (API_ZoneType), memoMask != 0 ? &writes.OriginalMemo () : nullptr, memoMask, &writes.MaskAsWritten ());
                executionResults (CreateFailedExecutionResult (APIERR_GENERAL, *unappliedError + (notPutBack.IsEmpty () ? GS::UniString (" The zone was put back as it was.") : " The zone was not put back as it was: " + notPutBack + ".")));
                continue;
            }

            {
                API_Element stored = {};
                stored.header.guid = element.header.guid;
                err = ACAPI_Element_Get (&stored);
                if (err != NoError) {
                    executionResults (writes.PutBackIfFailed (CreateFailedExecutionResult (err, "Failed to read the zone back after the change.")));
                    continue;
                }
                const GS::Optional<GS::ObjectState> fieldsError = WriteFieldsFirstAndReadBack (stored, "zone", { API_ZoneID },
                    [&] (API_Element& wanted, API_Element& fieldMask) { return ApplyZoneFieldsWrittenLast (item, wanted, fieldMask); },
                    [&] (const API_Element& wanted, const API_Element& got, const API_Element&) { return ZoneFieldsWrittenLastNotKept (item, wanted, got); },
                    writes);
                if (fieldsError.HasValue ()) {
                    executionResults (writes.PutBackIfFailed (fieldsError.Get ()));
                    continue;
                }
            }

            changeReporter.MarkChanged (element.header.guid);
            executionResults (CreateSuccessfulExecutionResult ());
        }
        return NoError;
    });

    changeReporter.Report ();

    return response;
}

// Shared "line-family settings" properties for Line/PolyLine/Arc/Circle/Spline creation
// (API_LineType/API_PolyLineType/API_ArcType/API_SplineType all share this exact shape).
// NOTE: no penWeight field here - confirmed live that a raw penWeight override does not
// reliably take visible effect in Archicad; assign a linePenIndex whose pen already has the
// desired weight in the project's pen table instead.
static const char* LineFamilySettingsSchemaProperties = R"(
                    "roomSeparator": {
                        "type": "boolean",
                        "description": "Is this a zone boundary line (the Zone Boundary setting of the tool)? Optional; when omitted, the setting of the favorite given by favoriteName, or else of the tool defaults, is kept, so the new element may be a zone boundary. Give false to make sure it is not."
                    },
                    "linePenIndex": {
                        "type": "integer",
                        "description": "Optional pen index. By default the pen of the favorite given by favoriteName, or else of the tool defaults, is used."
                    },
                    "lineTypeId": {
                        "$ref": "#/AttributeId",
                        "description": "Optional line type attribute. By default the line type of the favorite given by favoriteName, or else of the tool defaults, is used."
                    },
                    "lineCategory": {
                        "$ref": "#/LineCategory",
                        "description": "Optional Line Category. By default the category of the favorite given by favoriteName, or else of the tool defaults, is used. It is read back, and the item fails when Archicad did not keep it."
                    })";

// The arrowheads of Line/PolyLine/Arc/Spline creation (not Circle, which has no ends).
static const char* LineArrowsSchemaProperties = R"(
                    "startArrow": {
                        "$ref": "#/LineArrowhead",
                        "description": "Optional arrowhead at the start. Given, it is shown unless its visible is false; by default the tool's (or the favorite's) arrowhead is kept."
                    },
                    "endArrow": {
                        "$ref": "#/LineArrowhead",
                        "description": "Optional arrowhead at the end. Given, it is shown unless its visible is false; by default the tool's (or the favorite's) arrowhead is kept."
                    },
                    "linkedArrowAttributes": {
                        "$ref": "#/LinkedArrowAttributes",
                        "description": "Optional: link (true) or unlink (false) the size and pen of the two arrowheads. By default the tool's (or the favorite's) setting is kept, and ends given a different size or pen are unlinked."
                    },)";

static GS::Optional<GS::ObjectState> SetLineArrowsParameters (const GS::ObjectState& parameters, const LineArrows& arrows)
{
    bool changed = false;
    const GS::Optional<GS::UniString> error = ApplyLineArrows (parameters, arrows, changed);
    if (error.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, error.Get ());
    }
    return {};
}

// Writes the lineCategory of a Line, PolyLine, Arc, Circle or Spline to create into determination:
// the error response of an unknown one. Lines, polylines and splines take it before the create;
// arcs and circles pass a copy, as ACAPI_Element_Create refused an arc with it (#3671).
// ApplyLineCategoryAfterCreate writes it after the create when the new element did not keep it.
static GS::Optional<GS::ObjectState> SetLineCategoryParameter (const GS::ObjectState& parameters, short& determination)
{
    GS::UniString lineCategory;
    if (parameters.Get ("lineCategory", lineCategory) && !LineCategoryFromString (lineCategory, determination)) {
        return CreateErrorResponse (APIERR_BADPARS, "lineCategory must be Drafting, Cut or SkinSeparator.");
    }
    return {};
}

// The AfterCreate of the line family: when the new element did not keep the given lineCategory,
// writes it with ACAPI_Element_Change and reads it back, so a category Archicad refuses or does not
// keep, or a Circle the change turned into an Arc, fails the item (which deletes the element) with the reason.
static GSErrCode ApplyLineCategoryAfterCreate (const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason)
{
    GS::UniString lineCategory;
    short determination = APILine_DetOrigin;
    if (!parameters.Get ("lineCategory", lineCategory) || !LineCategoryFromString (lineCategory, determination)) {
        return NoError;
    }
    API_Element element = {};
    element.header.guid = newElementGuid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        failureReason = "its lineCategory could not be written, as it could not be read";
        return err;
    }
    if (GetLineFamilyDetermination (element) == determination) {
        return NoError;
    }
    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    switch (GetElemTypeId (element.header)) {
        case API_LineID:
            element.line.determination = determination;
            ACAPI_ELEMENT_MASK_SET (mask, API_LineType, determination);
            break;
        case API_PolyLineID:
            element.polyLine.determination = determination;
            ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, determination);
            break;
        case API_ArcID:
        case API_CircleID:
            element.arc.determination = determination;
            ACAPI_ELEMENT_MASK_SET (mask, API_ArcType, determination);
            break;
        case API_SplineID:
            element.spline.determination = determination;
            ACAPI_ELEMENT_MASK_SET (mask, API_SplineType, determination);
            break;
        default:
            return NoError;
    }
    err = ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
    if (err != NoError) {
        failureReason = "Archicad refused lineCategory " + lineCategory;
        return err;
    }
    API_Element changed = {};
    changed.header.guid = newElementGuid;
    if (ACAPI_Element_Get (&changed) == NoError) {
        if (GetElemTypeId (changed.header) != GetElemTypeId (element.header)) {
            failureReason = "writing lineCategory " + lineCategory + " turned the " + GetElementTypeNonLocalizedName (GetElemTypeId (element.header)) +
                " into " + GetElementTypeNonLocalizedName (GetElemTypeId (changed.header));
            return APIERR_GENERAL;
        }
        if (GetLineFamilyDetermination (changed) != determination) {
            failureReason = "Archicad did not keep lineCategory " + lineCategory + ", it stayed " + LineCategoryToString (GetLineFamilyDetermination (changed));
            return APIERR_GENERAL;
        }
    }
    return NoError;
}

// Returns the error response of an unknown lineCategory.
static GS::Optional<GS::ObjectState> SetLineFamilySettingsParameters (const GS::ObjectState& parameters, API_ExtendedPenType& linePen, API_AttributeIndex& ltypeInd, bool& roomSeparator, short& determination)
{
    const GS::Optional<GS::ObjectState> lineCategoryError = SetLineCategoryParameter (parameters, determination);
    if (lineCategoryError.HasValue ()) {
        return lineCategoryError;
    }
    short penIndex = 0;
    if (parameters.Get ("linePenIndex", penIndex)) {
        linePen.penIndex = penIndex;
        linePen.colorOverridePenIndex = 0;
    }
    const GS::ObjectState* lineTypeId = parameters.Get ("lineTypeId");
    if (lineTypeId != nullptr) {
        ltypeInd = GetAttributeIndexFromGuid (API_LinetypeID, GetGuidFromObjectState (*lineTypeId));
    }
    parameters.Get ("roomSeparator", roomSeparator);
    return {};
}

// The settings CreatePolylines and ModifyPolylines both take beside the polygon and the
// arrowheads, written by ApplyPolylineSettings with the keys GetDetailsOfElements returns.
// penWeightMm, which ApplyPolylineSettings writes too, is only in the schema of CreatePolylines:
// Archicad 29 (29.0.0 5101) did not keep a pen weight written with ACAPI_Element_Change, so
// ModifyPolylines does not offer it.
static const char* PolylineSettingsSchemaProperties = R"(
                    "linePenIndex": {
                        "type": "integer",
                        "minimum": 1,
                        "maximum": 255,
                        "description": "Pen index of the polyline contour. Optional parameter."
                    },
                    "lineTypeIndex": {
                        "type": "integer",
                        "minimum": 1,
                        "description": "Line type attribute index of the polyline contour. Optional parameter, ignored when lineTypeId is given."
                    },
                    "lineTypeId": {
                        "$ref": "#/AttributeId",
                        "description": "Optional line type attribute of the polyline contour, as CreateLineElements and SetDetailsOfElements take it and GetDetailsOfElements returns it. Takes precedence over lineTypeIndex."
                    },
                    "roomSeparator": {
                        "type": "boolean",
                        "description": "Is this a zone boundary line? Optional parameter."
                    },
                    "lineCategory": {
                        "$ref": "#/LineCategory",
                        "description": "Optional Line Category of the polyline."
                    },
                    "drawSegmentMode": {
                        "$ref": "#/PolylineDrawSegmentMode"
                    },)";

CreatePolylinesCommand::CreatePolylinesCommand () :
    CreateElementsCommandBase ("CreatePolylines", API_PolyLineID, "polylinesData")
{
}

GS::Optional<GS::UniString> CreatePolylinesCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
    "type": "object",
    "properties": {
        "polylinesData": {
            "type": "array",
            "description": "Array of data to create Polylines. The settings left out come from the Polyline tool defaults, or from the favorite given by favoriteName.",
            "items": {
                "type": "object",
                "description" : "The parameters of the new Polyline.",
                "properties" : {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new polyline. Polylines have no Element ID in Archicad 29: Archicad refuses it with error -2130313103 (APIERR_BADELEMENTTYPE, element has no info string), and the item then answers with that error and creates no polyline. Leave it out unless your Archicad version keeps it (GetDetailsOfElements returns it as id)."
                    },
                    "floorInd": {
                        "type": "number",
                        "description" : "The identifier of the floor. Optional parameter, by default the current floor is used."	
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "layerIndex": {
                        "type": "integer",
                        "description" : "Layer attribute index to place the polyline on. Optional parameter, by default the current layer is used."
                    },
)") + PolylineSettingsSchemaProperties + LineArrowsSchemaProperties + R"(
                    "penWeightMm": {
                        "type": "number",
                        "description": "Optional pen weight override in mm, greater than 0; -1 uses the weight of the pen. The new polyline is read back, and a pen weight Archicad did not keep fails the item (the polyline is not made): Archicad keeps no pen weight override written through the API."
                    },
                    "coordinates": {
                        "type": "array",
                        "description": "The 2D coordinates of the polyline. Two consecutive points must not be the same point: such a polyline is refused with an error naming them (RegularizePolylines removes them).",
                        "items": {
                            "$ref": "#/Coordinate2D"
                        },
                        "minItems": 2
                    },
                    "arcs": { 
                        "type": "array",
                        "description": "The arcs of the polyline.",
                        "items": {
                            "$ref": "#/PolyArc"
                        }
                    }
                },
                "additionalProperties": false,
                "required" : [
                    "coordinates"
                ]
            }
        },
        "databaseId": {
            "$ref": "#/DatabaseId",
            "description": "Optional database to create the elements in, e.g. a worksheet, a detail or a layout (see GetDatabases, or the databaseId CreateWorksheets and CreateDetails return). The front window stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad 27 and later, and the front window is brought back. Without it the elements are created in the current database. If Archicad cannot switch to it, nothing is created and the call fails."
        }
    },
    "additionalProperties": false,
    "required": [
        "polylinesData"
    ]
})";
}

// Returns false when the memo handles could not be allocated.
static bool AddPolyToMemo (const GS::Array<GS::ObjectState>& coordinates,
                           const GS::Array<GS::ObjectState>& arcs,
                           API_Polygon&                      poly,
                           API_ElementMemo& 				 memo)
{
    const GS::Array<API_PolyArc> polyArcs = GetPolyArcs (arcs, 1);
    poly.nCoords	= coordinates.GetSize();
    poly.nSubPolys	= 1;
    poly.nArcs		= polyArcs.GetSize ();

    memo.coords = reinterpret_cast<API_Coord**> (BMAllocateHandle ((poly.nCoords + 1) * sizeof (API_Coord), ALLOCATE_CLEAR, 0));
    memo.pends = reinterpret_cast<Int32**> (BMAllocateHandle ((poly.nSubPolys + 1) * sizeof (Int32), ALLOCATE_CLEAR, 0));
    memo.parcs = reinterpret_cast<API_PolyArc**> (BMAllocateHandle (poly.nArcs * sizeof (API_PolyArc), ALLOCATE_CLEAR, 0));
    if (memo.coords == nullptr || memo.pends == nullptr || (memo.parcs == nullptr && poly.nArcs > 0)) {
        return false;
    }

    Int32 iCoord = 0;
    for (const GS::ObjectState& c : coordinates) {
        (*memo.coords)[++iCoord] = Get2DCoordinateFromObjectState (c);
    }
    (*memo.pends)[1] = iCoord;

    Int32 iArc = 0;
    for (const API_PolyArc& a : polyArcs) {
        (*memo.parcs)[iArc++] = a;
    }
    return true;
}

// Archicad refuses a polyline with two consecutive points at the same place without saying why
// (#3574), so it is named here first. Returns the message for the first such pair.
static GS::Optional<GS::UniString> CheckPolylineRepeatedPoints (const GS::Array<GS::ObjectState>& coordinates)
{
    for (UIndex i = 1; i < coordinates.GetSize (); ++i) {
        if (IsSame2DCoordinate (coordinates[i - 1], coordinates[i])) {
            return GS::UniString::Printf ("Zero-length segment: coordinates[%u] and coordinates[%u] (points %u and %u) are the same point. Remove one of them, e.g. with RegularizePolylines.", i - 1, i, i, i + 1);
        }
    }
    return {};
}

// Defined with the object commands below.
static bool ResolveAttributeIndex (const GS::ObjectState& attributeId, API_AttrTypeID attributeType, API_AttributeIndex& attributeIndex);

// ACAPI_ELEMENT_MASK_SET marks a member by its first byte, so both members of an
// API_ExtendedPenType are marked, the color override too.
#define TAPIR_MASK_SET_EXTENDED_PEN(mask, typ, varnam)                   \
    do {                                                                 \
        ACAPI_ELEMENT_MASK_SET (mask, typ, varnam.penIndex);             \
        ACAPI_ELEMENT_MASK_SET (mask, typ, varnam.colorOverridePenIndex); \
    } while (false)

// Writes the settings of PolylineSettingsSchemaProperties and the arrowheads (startArrow, endArrow)
// given in parameters to element.polyLine: for CreatePolylines on the tool defaults (mask nullptr),
// and for ModifyPolylines on the element read from the project, with the given fields marked in mask.
// A given pen clears the color override of the pen, so the pen shows. Returns the error response of
// an invalid value; element is then partly written and must not be used.
static GS::Optional<GS::ObjectState> ApplyPolylineSettings (const GS::ObjectState& parameters, API_Element& element, API_Element* mask)
{
    API_PolyLineType& polyLine = element.polyLine;

    Int32 linePenIndex = 0;
    if (parameters.Get ("linePenIndex", linePenIndex)) {
        if (linePenIndex < 1 || linePenIndex > 255) {
            return CreateErrorResponse (APIERR_BADPARS, "'linePenIndex' must be between 1 and 255.");
        }
        polyLine.linePen.penIndex = static_cast<short> (linePenIndex);
        polyLine.linePen.colorOverridePenIndex = 0;
        if (mask != nullptr) {
            TAPIR_MASK_SET_EXTENDED_PEN (*mask, API_PolyLineType, linePen);
        }
    }

    const GS::ObjectState* lineTypeId = parameters.Get ("lineTypeId");
    Int32 lineTypeIndex = 0;
    const bool hasLineTypeIndex = parameters.Get ("lineTypeIndex", lineTypeIndex);
    if (lineTypeId != nullptr) {
        if (!ResolveAttributeIndex (*lineTypeId, API_LinetypeID, polyLine.ltypeInd)) {
            return CreateErrorResponse (APIERR_BADPARS, "'lineTypeId' is not a line type of the project.");
        }
    } else if (hasLineTypeIndex) {
        if (lineTypeIndex < 1 || !AttributeIndexExists (API_LinetypeID, lineTypeIndex)) {
            return CreateErrorResponse (APIERR_BADPARS, "'lineTypeIndex' is not the index of a line type of the project.");
        }
        polyLine.ltypeInd = ACAPI_CreateAttributeIndex (lineTypeIndex);
    }
    if ((lineTypeId != nullptr || hasLineTypeIndex) && mask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_PolyLineType, ltypeInd);
    }

    double penWeightMm = 0.0;
    if (parameters.Get ("penWeightMm", penWeightMm)) {
        if (penWeightMm <= 0.0 && std::abs (penWeightMm - API_DefPenWeigth) > 1e-9) {
            return CreateErrorResponse (APIERR_BADPARS, "'penWeightMm' must be greater than 0, or -1 for the weight of the pen.");
        }
        polyLine.penWeight = penWeightMm;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_PolyLineType, penWeight);
        }
    }

    if (parameters.Get ("roomSeparator", polyLine.roomSeparator) && mask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_PolyLineType, roomSeparator);
    }

    // On create CreatePolylines writes it again after the create when the create did not keep it.
    if (parameters.Contains ("lineCategory")) {
        const GS::Optional<GS::ObjectState> lineCategoryError = SetLineCategoryParameter (parameters, polyLine.determination);
        if (lineCategoryError.HasValue ()) {
            return lineCategoryError;
        }
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_PolyLineType, determination);
        }
    }

    GS::UniString drawSegmentMode;
    if (parameters.Get ("drawSegmentMode", drawSegmentMode)) {
        if (!PolylineDrawSegmentModeFromString (drawSegmentMode, polyLine.drawSegmentMode)) {
            return CreateErrorResponse (APIERR_BADPARS, "drawSegmentMode must be SegmentBySegment or Continuous.");
        }
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_PolyLineType, drawSegmentMode);
        }
    }

    bool arrowsChanged = false;
    const GS::Optional<GS::UniString> arrowsError = ApplyLineArrows (parameters, GetLineArrows (polyLine), arrowsChanged);
    if (arrowsError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, arrowsError.Get ());
    }
    if (arrowsChanged && mask != nullptr) {
        SetLineArrowsMask (mask->polyLine);
    }

    return {};
}

GS::Optional<GS::ObjectState> CreatePolylinesCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories&, const GS::ObjectState& parameters) const
{
    parameters.Get ("floorInd", element.header.floorInd);

    Int32 layerIndex = 0;
    if (parameters.Get ("layerIndex", layerIndex) && layerIndex > 0) {
        element.header.layer = ACAPI_CreateAttributeIndex (layerIndex);
    }

    const GS::Optional<GS::ObjectState> settingsError = ApplyPolylineSettings (parameters, element, nullptr);
    if (settingsError.HasValue ()) {
        return settingsError;
    }

    GS::Array<GS::ObjectState> coordinates;
    GS::Array<GS::ObjectState> arcs;
    parameters.Get ("coordinates", coordinates);
    parameters.Get ("arcs", arcs);

    const GS::Optional<GS::UniString> repeatedPointError = CheckPolylineRepeatedPoints (coordinates);
    if (repeatedPointError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, repeatedPointError.Get ());
    }

    if (!AddPolyToMemo (coordinates, arcs, element.polyLine.poly, memo)) {
        return CreateErrorResponse (APIERR_MEMFULL, "Failed to allocate the polygon of the polyline.");
    }

    return {};
}

// The arrowheads (and for CreatePolylines the pen weight) given to a new Line, PolyLine, Arc or
// Spline that Archicad did not keep, read back from the new element, each with both values.
static GS::UniString GetLineSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters)
{
    const bool arrowsGiven = parameters.Contains ("startArrow") || parameters.Contains ("endArrow") || parameters.Contains ("linkedArrowAttributes");
    const bool penWeightGiven = parameters.Contains ("penWeightMm");
    if (!arrowsGiven && !penWeightGiven) {
        return {};
    }
    API_Element kept = {};
    kept.header.guid = newElementGuid;
    if (ACAPI_Element_Get (&kept) != NoError) {
        return " it could not be read back.";
    }
    GS::UniString notKept;
    if (arrowsGiven) {
        const GS::UniString arrows = CompareLineArrows (parameters, requestedElement, kept);
        if (!arrows.IsEmpty ()) {
            notKept += " the arrowheads (" + arrows + ").";
        }
    }
    // -1 (API_DefPenWeigth) asks for the weight of the pen, which the polyline then has whatever it reads back.
    if (penWeightGiven && GetElemTypeId (kept.header) == API_PolyLineID && std::abs (requestedElement.polyLine.penWeight - API_DefPenWeigth) > 1e-9 &&
        std::abs (kept.polyLine.penWeight - requestedElement.polyLine.penWeight) > 1e-6) {
        notKept += GS::UniString::Printf (" penWeightMm (it is %g, not %g).", kept.polyLine.penWeight, requestedElement.polyLine.penWeight);
    }
    return notKept;
}

GSErrCode CreatePolylinesCommand::AfterCreateWithReason (const API_Element& /*requestedElement*/, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const
{
    return ApplyLineCategoryAfterCreate (newElementGuid, parameters, failureReason);
}

GS::UniString CreatePolylinesCommand::GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const
{
    return GetLineSettingsNotKept (requestedElement, newElementGuid, parameters);
}

// The optional databaseId of ModifyPolylines, ModifyHatches and ModifyPictures, handled as
// CreateElementsCommandBase::Execute handles it: the database is switched inside the undoable command and switched back
// afterwards, so the front window stays as it is; modify runs in the undoable command, in that database.
// Returns the error response when Archicad cannot switch to it; nothing is changed then.
static GS::Optional<GS::ObjectState> CallUndoableModifyInDatabase (const GS::ObjectState& parameters, const GS::UniString& undoName, const std::function<void ()>& modify)
{
    const GS::ObjectState* databaseIdOs = parameters.Get ("databaseId");
    API_DatabaseInfo startingDatabase = {};
    if (databaseIdOs != nullptr) {
        API_WindowInfo startingWindow = {};
        const bool hasStartingWindow = ACAPI_Window_GetCurrentWindow (&startingWindow) == NoError;
        if (OpenDatabaseIfNeverOpened (GetGuidFromObjectState (*databaseIdOs)) && hasStartingWindow) {
            ACAPI_Database_ChangeCurrentDatabase (&startingWindow);
            ACAPI_Window_ChangeWindow (&startingWindow);
        }
        const GSErrCode currentErr = ACAPI_Database_GetCurrentDatabase (&startingDatabase);
        if (currentErr != NoError) {
            return CreateErrorResponse (currentErr, "Failed to get the current database.");
        }
    }
    GSErrCode databaseErr = NoError;

    CallUndoableCommand (undoName, [&] () -> GSErrCode {
        if (databaseIdOs != nullptr) {
            databaseErr = ChangeCurrentDatabaseTo (GetGuidFromObjectState (*databaseIdOs));
            if (databaseErr != NoError) {
                ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
                return NoError;
            }
        }
        const GS::OnExit databaseGuard ([&] () {
            if (databaseIdOs != nullptr) {
                ACAPI_Database_ChangeCurrentDatabase (&startingDatabase);
            }
        });
        modify ();
        return NoError;
    });

    if (databaseErr != NoError) {
        return CreateErrorResponse (databaseErr, "Failed to switch to the database given by databaseId, so nothing was changed. A worksheet or detail whose window was never opened can be opened once with ChangeWindow by its databaseId.");
    }
    return {};
}

// The memo layout of a new polyline polygon for ACAPI_Element_Change, the one SetDetailsOfElements
// writes: the open-polyline dummy coords[0] (-1, 0), one subpolygon, and vertexIDs numbered from 1
// with vertexIDs[0] the largest of them, without which the change fails with APIERR_BADPOLY.
// Returns false when the memo handles could not be allocated.
static bool BuildPolylineChangeMemo (const GS::Array<GS::ObjectState>& coordinates, const GS::Array<GS::ObjectState>& arcs, API_Polygon& poly, API_ElementMemo& memo)
{
    const GS::Array<API_PolyArc> polyArcs = GetPolyArcs (arcs, 1);
    const Int32 nCoords = static_cast<Int32> (coordinates.GetSize ());

    memo.coords    = reinterpret_cast<API_Coord**>   (BMAllocateHandle ((nCoords + 1) * sizeof (API_Coord), ALLOCATE_CLEAR, 0));
    memo.pends     = reinterpret_cast<Int32**>       (BMAllocateHandle (2 * sizeof (Int32), ALLOCATE_CLEAR, 0));
    memo.parcs     = reinterpret_cast<API_PolyArc**> (BMAllocateHandle (polyArcs.GetSize () * sizeof (API_PolyArc), ALLOCATE_CLEAR, 0));
    memo.vertexIDs = reinterpret_cast<UInt32**>      (BMAllocateHandle ((nCoords + 1) * sizeof (UInt32), ALLOCATE_CLEAR, 0));
    if (memo.coords == nullptr || memo.pends == nullptr || memo.vertexIDs == nullptr || (memo.parcs == nullptr && !polyArcs.IsEmpty ())) {
        return false;
    }

    (*memo.coords)[0] = { -1.0, 0.0 };
    (*memo.vertexIDs)[0] = static_cast<UInt32> (nCoords);
    for (Int32 i = 0; i < nCoords; ++i) {
        (*memo.coords)[i + 1] = Get2DCoordinateFromObjectState (coordinates[i]);
        (*memo.vertexIDs)[i + 1] = static_cast<UInt32> (i + 1);
    }
    (*memo.pends)[0] = 0;
    (*memo.pends)[1] = nCoords;
    Int32 iArc = 0;
    for (const API_PolyArc& arc : polyArcs) {
        (*memo.parcs)[iArc++] = arc;
    }

    poly.nCoords   = nCoords;
    poly.nSubPolys = 1;
    poly.nArcs     = static_cast<Int32> (polyArcs.GetSize ());
    return true;
}

// The arcs of a polygon outline of nCoords points join two neighbouring points: endIndex is begIndex + 1,
// both between 0 and lastIndex (the last point of a polyline; for a closed outline the closing point, nCoords).
static GS::Optional<GS::UniString> CheckOutlineArcs (const GS::Array<GS::ObjectState>& arcs, Int32 lastIndex)
{
    for (const GS::ObjectState& arc : arcs) {
        Int32 begIndex = -1;
        Int32 endIndex = -1;
        arc.Get ("begIndex", begIndex);
        arc.Get ("endIndex", endIndex);
        if (begIndex < 0 || endIndex != begIndex + 1 || endIndex > lastIndex) {
            return GS::UniString::Printf ("The arc from %d to %d does not join two neighbouring points of the coordinates: endIndex must be begIndex + 1, and both between 0 and %d.", begIndex, endIndex, lastIndex);
        }
    }
    return {};
}

// Whether a pen read back is the pen written: the same pen index, and no color override of another
// pen. Only a colorOverridePenIndex above 0 is an override (API_ExtendedPenType::IsOverriden), and
// Archicad 29 (29.0.0 5101) reads back another value than the 0 written to clear it, so the raw field
// is not compared: a polyline whose pen alone was changed was reported as not changed.
static bool IsSamePenWithoutOverride (const API_ExtendedPenType& kept, const API_ExtendedPenType& given)
{
    const short keptColorIndex = kept.colorOverridePenIndex > 0 ? kept.colorOverridePenIndex : kept.penIndex;
    return kept.penIndex == given.penIndex && keptColorIndex == given.penIndex;
}

// Points closer than this (in meters) are taken as the same when a new polygon is read back.
static constexpr double PolygonReadBackTolerance = 1e-5;

ModifyPolylinesCommand::ModifyPolylinesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyPolylinesCommand::GetName () const
{
    return "ModifyPolylines";
}

GS::Optional<GS::UniString> ModifyPolylinesCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
    "type": "object",
    "properties": {
        "polylinesWithDetails": {
            "type": "array",
            "description": "The Polylines to change, each with the settings to change. Only the given settings are changed; the keys are those CreatePolylines takes and GetDetailsOfElements returns. coordinates replaces the whole polygon, with its arcs. The pen weight override (penWeightMm of CreatePolylines) is not taken: Archicad did not keep a pen weight changed on an existing polyline.",
            "items": {
                "type": "object",
                "properties": {
                    "elementId": {
                        "$ref": "#/ElementId"
                    },)") + PolylineSettingsSchemaProperties + R"(
                    "startArrow": {
                        "$ref": "#/LineArrowhead",
                        "description": "Optional new arrowhead at the start. Given, it is shown unless its visible is false; the type, size and pen left out are kept."
                    },
                    "endArrow": {
                        "$ref": "#/LineArrowhead",
                        "description": "Optional new arrowhead at the end. Given, it is shown unless its visible is false; the type, size and pen left out are kept."
                    },
                    "coordinates": {
                        "type": "array",
                        "description": "The new points of the polyline, replacing all of its points, as CreatePolylines takes them and GetDetailsOfElements returns them; two consecutive points must not be the same point. Optional parameter.",
                        "items": {
                            "$ref": "#/Coordinate2D"
                        },
                        "minItems": 2
                    },
                    "arcs": {
                        "type": "array",
                        "description": "The arcs of the new polygon, with indices into coordinates (endIndex is begIndex + 1). Only taken with coordinates; without it the new polygon has straight segments only.",
                        "items": {
                            "$ref": "#/PolyArc"
                        }
                    }
                },
                "additionalProperties": false,
                "required": [
                    "elementId"
                ]
            }
        },
        "databaseId": {
            "$ref": "#/DatabaseId",
            "description": "Optional database the polylines are in, e.g. a worksheet, a detail or a layout (see GetDatabases, or the databaseId CreateWorksheets and CreateDetails return), as CreatePolylines takes it. The front window stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad 27 and later, and the front window is brought back. Without it the polylines are looked for in the current database. If Archicad cannot switch to it, nothing is changed and the call fails."
        }
    },
    "additionalProperties": false,
    "required": [
        "polylinesWithDetails"
    ]
})";
}

GS::Optional<GS::UniString> ModifyPolylinesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": { "$ref": "#/ExecutionResults" }
        },
        "additionalProperties": false,
        "required": ["executionResults"]
    })";
}

// Changes one polyline: the settings through ApplyPolylineSettings, as in CreatePolylines, and the
// polygon through the memo (ACAPI_Element_Change edits the polygon data of a polyline, ACAPinc.h),
// in one ACAPI_Element_Change. The polyline is read back, so a value Archicad did not keep is
// reported as a failure.
static GS::ObjectState ModifyOnePolyline (const GS::ObjectState& item)
{
    const GS::ObjectState* elementId = item.Get ("elementId");
    if (elementId == nullptr) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing");
    }

    API_Element element = {};
    element.header.guid = GetGuidFromObjectState (*elementId);
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to find the element");
    }
    if (GetElemTypeId (element.header) != API_PolyLineID) {
        return CreateFailedExecutionResult (APIERR_BADID, "Element is not a Polyline.");
    }
    if (item.GetFieldCount () <= 1) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "No polyline settings to modify.");
    }

    GS::Array<GS::ObjectState> coordinates;
    const bool hasCoordinates = item.Get ("coordinates", coordinates);
    GS::Array<GS::ObjectState> arcs;
    const bool hasArcs = item.Get ("arcs", arcs);
    if (hasArcs && !hasCoordinates) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "'arcs' is only taken with 'coordinates': the polygon is replaced as a whole.");
    }
    if (hasCoordinates) {
        if (coordinates.GetSize () < 2) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "'coordinates' needs at least 2 points.");
        }
        const GS::Optional<GS::UniString> repeatedPointError = CheckPolylineRepeatedPoints (coordinates);
        if (repeatedPointError.HasValue ()) {
            return CreateFailedExecutionResult (APIERR_BADPARS, repeatedPointError.Get ());
        }
        const GS::Optional<GS::UniString> arcsError = CheckOutlineArcs (arcs, static_cast<Int32> (coordinates.GetSize ()) - 1);
        if (arcsError.HasValue ()) {
            return CreateFailedExecutionResult (APIERR_BADPARS, arcsError.Get ());
        }
    }

    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    const GS::Optional<GS::ObjectState> settingsError = ApplyPolylineSettings (item, element, &mask);
    if (settingsError.HasValue ()) {
        return CreateFailedExecutionResult (settingsError.Get ());
    }

    // ACAPI_Element_Change may answer NoError on a hidden or locked layer and change nothing.
    GS::UniString layerReason;
    err = GetLayerChangeError (element.header.layer, layerReason);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "The polyline was not changed, because " + layerReason + ".");
    }

    API_ElementMemo memo = {};
    const GS::OnExit memoGuard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    UInt64 memoMask = 0;
    if (hasCoordinates) {
        if (!BuildPolylineChangeMemo (coordinates, arcs, element.polyLine.poly, memo)) {
            return CreateFailedExecutionResult (APIERR_MEMFULL, "Failed to allocate the polygon of the polyline.");
        }
        ACAPI_ELEMENT_MASK_SET (mask, API_PolyLineType, poly);
        memoMask = APIMemoMask_Polygon;
    }

    err = ACAPI_Element_Change (&element, &mask, memoMask != 0 ? &memo : nullptr, memoMask, true);
    if (err != NoError) {
        const GS::UniString refusal = DescribeElementEditRefusal (err, element.header);
        return CreateFailedExecutionResult (err, refusal.IsEmpty () ? GS::UniString ("Failed to modify the polyline.") : "Failed to modify the polyline, because " + refusal + ".");
    }

    // Read back, so a value Archicad did not take is reported instead of a success.
    API_Element changed = {};
    changed.header.guid = element.header.guid;
    err = ACAPI_Element_Get (&changed);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to read the polyline back after the change.");
    }
    const API_PolyLineType& given = element.polyLine;
    const API_PolyLineType& kept = changed.polyLine;
    GS::UniString notApplied;
    if (item.Contains ("linePenIndex") && !IsSamePenWithoutOverride (kept.linePen, given.linePen)) {
        notApplied += " linePenIndex";
    }
    if ((item.Contains ("lineTypeId") || item.Contains ("lineTypeIndex")) && GetAttributeIndex (kept.ltypeInd) != GetAttributeIndex (given.ltypeInd)) {
        notApplied += item.Contains ("lineTypeId") ? " lineTypeId" : " lineTypeIndex";
    }
    if (item.Contains ("roomSeparator") && kept.roomSeparator != given.roomSeparator) {
        notApplied += " roomSeparator";
    }
    if (item.Contains ("lineCategory") && kept.determination != given.determination) {
        notApplied += " lineCategory";
    }
    if (item.Contains ("drawSegmentMode") && kept.drawSegmentMode != given.drawSegmentMode) {
        notApplied += " drawSegmentMode";
    }
    if ((item.Contains ("startArrow") || item.Contains ("endArrow") || item.Contains ("linkedArrowAttributes")) && !CompareLineArrows (item, element, changed).IsEmpty ()) {
        notApplied += " arrowheads";
    }
    if (hasCoordinates) {
        bool polygonKept = kept.poly.nCoords == given.poly.nCoords && kept.poly.nArcs == given.poly.nArcs;
        if (polygonKept) {
            const std::vector<PolygonData> polygons = GetPolygonsFromMemoCoords (changed.header.guid);
            polygonKept = !polygons.empty () && polygons[0].coords.size () == coordinates.GetSize ();
            for (UIndex i = 0; polygonKept && i < coordinates.GetSize (); ++i) {
                const API_Coord point = Get2DCoordinateFromObjectState (coordinates[i]);
                polygonKept = std::abs (polygons[0].coords[i].x - point.x) < PolygonReadBackTolerance &&
                              std::abs (polygons[0].coords[i].y - point.y) < PolygonReadBackTolerance;
            }
        }
        if (!polygonKept) {
            notApplied += hasArcs ? " coordinates arcs" : " coordinates";
        }
    }
    if (!notApplied.IsEmpty ()) {
        return CreateFailedExecutionResult (APIERR_REFUSEDPAR, "Archicad did not apply:" + notApplied + ".");
    }

    return CreateSuccessfulExecutionResult ();
}

GS::ObjectState ModifyPolylinesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> itemsWithDetails;
    parameters.Get ("polylinesWithDetails", itemsWithDetails);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ElementChangeReporter changeReporter;
    changeReporter.AddElementIdsOf (itemsWithDetails);

    const GS::Optional<GS::ObjectState> databaseError = CallUndoableModifyInDatabase (parameters, "ModifyPolylines", [&] () {
        for (const GS::ObjectState& item : itemsWithDetails) {
            const GS::ObjectState result = ModifyOnePolyline (item);
            changeReporter.MarkChangedIfSucceeded (item, result);
            executionResults (result);
        }
    });
    if (databaseError.HasValue ()) {
        return databaseError.Get ();
    }

    changeReporter.Report ();

    return response;
}

// Shorter than this a line, or smaller a radius, is no element (CreateLineElements, CreateArcs, CreateCircles).
static constexpr double DegenerateLengthTolerance = 1e-6;

CreateLineElementsCommand::CreateLineElementsCommand () :
    CreateElementsCommandBase ("CreateLineElements", API_LineID, "linesData")
{
}

GS::Optional<GS::UniString> CreateLineElementsCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
    "type": "object",
    "properties": {
        "linesData": {
            "type": "array",
            "description": "Array of data to create Lines.",
            "items": {
                "type": "object",
                "description": "The parameters of the new Line. A line whose begCoordinate and endCoordinate are the same point is refused.",
                "properties": {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new line. Lines have no Element ID in Archicad 29: Archicad refuses it with error -2130313103 (APIERR_BADELEMENTTYPE, element has no info string), and the item then answers with that error and creates no line. Leave it out unless your Archicad version keeps it (GetDetailsOfElements returns it as id)."
                    },
                    "floorInd": {
                        "type": "number",
                        "description": "The identifier of the floor. Optional parameter, by default the current floor is used."
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "layerIndex": {
                        "type": "integer",
                        "description": "Layer attribute index to place the line on. Optional parameter, by default the current layer is used."
                    },
                    "begCoordinate": {
                        "$ref": "#/Coordinate2D"
                    },
                    "endCoordinate": {
                        "$ref": "#/Coordinate2D"
                    },)") + LineArrowsSchemaProperties + LineFamilySettingsSchemaProperties + R"(
                },
                "additionalProperties": false,
                "required": [
                    "begCoordinate",
                    "endCoordinate"
                ]
            }
        },
        "databaseId": {
            "$ref": "#/DatabaseId",
            "description": "Optional database to create the elements in, e.g. a worksheet, a detail or a layout (see GetDatabases, or the databaseId CreateWorksheets and CreateDetails return). The front window stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad 27 and later, and the front window is brought back. Without it the elements are created in the current database. If Archicad cannot switch to it, nothing is created and the call fails."
        }
    },
    "additionalProperties": false,
    "required": [
        "linesData"
    ]
})";
}

GS::Optional<GS::ObjectState> CreateLineElementsCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& /*memo*/, const Stories& /*stories*/, const GS::ObjectState& parameters) const
{
    parameters.Get ("floorInd", element.header.floorInd);

    Int32 layerIndex = 0;
    if (parameters.Get ("layerIndex", layerIndex) && layerIndex > 0) {
        element.header.layer = ACAPI_CreateAttributeIndex (layerIndex);
    }

    GS::ObjectState begCoordinate;
    parameters.Get ("begCoordinate", begCoordinate);
    element.line.begC = Get2DCoordinateFromObjectState (begCoordinate);

    GS::ObjectState endCoordinate;
    parameters.Get ("endCoordinate", endCoordinate);
    element.line.endC = Get2DCoordinateFromObjectState (endCoordinate);
    // Archicad (26 and 30, at least) creates a line whose ends coincide: it is refused here.
    if (std::hypot (element.line.endC.x - element.line.begC.x, element.line.endC.y - element.line.begC.y) < DegenerateLengthTolerance) {
        return CreateErrorResponse (APIERR_BADPARS, "The line was not created: begCoordinate and endCoordinate are the same point.");
    }

    const GS::Optional<GS::ObjectState> settingsError = SetLineFamilySettingsParameters (parameters, element.line.linePen, element.line.ltypeInd, element.line.roomSeparator, element.line.determination);
    if (settingsError.HasValue ()) {
        return settingsError;
    }

    return SetLineArrowsParameters (parameters, GetLineArrows (element.line));
}

GSErrCode CreateLineElementsCommand::AfterCreateWithReason (const API_Element& /*requestedElement*/, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const
{
    return ApplyLineCategoryAfterCreate (newElementGuid, parameters, failureReason);
}

GS::UniString CreateLineElementsCommand::GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const
{
    return GetLineSettingsNotKept (requestedElement, newElementGuid, parameters);
}

CreateArcsCommand::CreateArcsCommand () :
    CreateElementsCommandBase ("CreateArcs", API_ArcID, "arcsData")
{
}

GS::Optional<GS::UniString> CreateArcsCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
    "type": "object",
    "properties": {
        "arcsData": {
            "type": "array",
            "description": "Array of data to create Arcs.",
            "items": {
                "type": "object",
                "description": "The parameters of the new Arc.",
                "properties": {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new arc. Arcs have no Element ID in Archicad 29: Archicad refuses it with error -2130313103 (APIERR_BADELEMENTTYPE, element has no info string), and the item then answers with that error and creates no arc. Leave it out unless your Archicad version keeps it (GetDetailsOfElements returns it as id)."
                    },
                    "floorInd": {
                        "type": "number",
                        "description": "The identifier of the floor. Optional parameter, by default the current floor is used."
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "layerIndex": {
                        "type": "integer",
                        "description": "Layer attribute index to place the arc on. Optional parameter, by default the current layer is used."
                    },
                    "origin": {
                        "$ref": "#/Coordinate2D"
                    },
                    "radius": {
                        "type": "number",
                        "description": "Radius of the arc; an arc of radius 0 or less is refused."
                    },
                    "begAngle": {
                        "type": "number",
                        "description": "Beginning angle of the arc in radians."
                    },
                    "endAngle": {
                        "type": "number",
                        "description": "End angle of the arc in radians. An end angle equal to begAngle, or a whole turn (2*pi, or a multiple of it) away from it, would make an arc of zero length and is refused; use CreateCircles for a whole circle."
                    },
                    "angle": {
                        "type": "number",
                        "description": "Optional angle of the ellipse's 'a' axis in radians. Defaults to 0.0."
                    },
                    "ratio": {
                        "type": "number",
                        "minimum": 0, "not": {"enum": [0]},
                        "description": "Optional 'a/b' ratio of the ellipse, as GetDetailsOfElements returns it. Defaults to 1.0, a circular arc."
                    },
                    "reflected": {
                        "type": "boolean",
                        "description": "Optional: is the ellipse reflected onto its smaller axis? By default the tool's (or the favorite's) setting is kept."
                    },)") + LineArrowsSchemaProperties + LineFamilySettingsSchemaProperties +R"(
                },
                "additionalProperties": false,
                "required": [
                    "origin",
                    "radius",
                    "begAngle",
                    "endAngle"
                ]
            }
        },
        "databaseId": {
            "$ref": "#/DatabaseId",
            "description": "Optional database to create the elements in, e.g. a worksheet, a detail or a layout (see GetDatabases, or the databaseId CreateWorksheets and CreateDetails return). The front window stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad 27 and later, and the front window is brought back. Without it the elements are created in the current database. If Archicad cannot switch to it, nothing is created and the call fails."
        }
    },
    "additionalProperties": false,
    "required": [
        "arcsData"
    ]
})";
}

GS::Optional<GS::ObjectState> CreateArcsCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& /*memo*/, const Stories& /*stories*/, const GS::ObjectState& parameters) const
{
    parameters.Get ("floorInd", element.header.floorInd);

    Int32 layerIndex = 0;
    if (parameters.Get ("layerIndex", layerIndex) && layerIndex > 0) {
        element.header.layer = ACAPI_CreateAttributeIndex (layerIndex);
    }

    GS::ObjectState origin;
    parameters.Get ("origin", origin);
    element.arc.origC = Get2DCoordinateFromObjectState (origin);

    parameters.Get ("radius", element.arc.r);
    // Archicad (26 and 30, at least) creates an arc of radius 0 or less: it is refused here.
    if (element.arc.r < DegenerateLengthTolerance) {
        return CreateErrorResponse (APIERR_BADPARS, "The arc was not created: radius must be greater than 0.");
    }
    element.arc.angle = 0.0;
    element.arc.ratio = 1.0;
    parameters.Get ("angle", element.arc.angle);
    parameters.Get ("ratio", element.arc.ratio);
    parameters.Get ("reflected", element.arc.reflected);
    parameters.Get ("begAngle", element.arc.begAng);
    parameters.Get ("endAngle", element.arc.endAng);
    const GS::UniString sweepError = GetDegenerateArcSweepReason (element.arc.begAng, element.arc.endAng);
    if (!sweepError.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "The arc was not created: " + sweepError);
    }

    // The lineCategory of an Arc is only checked here and written by ApplyLineCategoryAfterCreate:
    // ACAPI_Element_Create refused a new arc whose determination was set (APIERR_BADINDEX in Archicad 30, #3671).
    short checkedDetermination = element.arc.determination;
    const GS::Optional<GS::ObjectState> settingsError = SetLineFamilySettingsParameters (parameters, element.arc.linePen, element.arc.ltypeInd, element.arc.roomSeparator, checkedDetermination);
    if (settingsError.HasValue ()) {
        return settingsError;
    }

    return SetLineArrowsParameters (parameters, GetLineArrows (element.arc));
}

GSErrCode CreateArcsCommand::AfterCreateWithReason (const API_Element& /*requestedElement*/, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const
{
    return ApplyLineCategoryAfterCreate (newElementGuid, parameters, failureReason);
}

GS::UniString CreateArcsCommand::GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const
{
    return GetLineSettingsNotKept (requestedElement, newElementGuid, parameters);
}

CreateCirclesCommand::CreateCirclesCommand () :
    CreateElementsCommandBase ("CreateCircles", API_CircleID, "circlesData")
{
}

GS::Optional<GS::UniString> CreateCirclesCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
    "type": "object",
    "properties": {
        "circlesData": {
            "type": "array",
            "description": "Array of data to create Circles.",
            "items": {
                "type": "object",
                "description": "The parameters of the new Circle.",
                "properties": {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new circle. Circles have no Element ID in Archicad 29: Archicad refuses it with error -2130313103 (APIERR_BADELEMENTTYPE, element has no info string), and the item then answers with that error and creates no circle. Leave it out unless your Archicad version keeps it (GetDetailsOfElements returns it as id)."
                    },
                    "floorInd": {
                        "type": "number",
                        "description": "The identifier of the floor. Optional parameter, by default the current floor is used."
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "layerIndex": {
                        "type": "integer",
                        "description": "Layer attribute index to place the circle on. Optional parameter, by default the current layer is used."
                    },
                    "origin": {
                        "$ref": "#/Coordinate2D"
                    },
                    "radius": {
                        "type": "number",
                        "description": "Radius of the circle; a circle of radius 0 or less is refused."
                    },)") + LineFamilySettingsSchemaProperties +R"(
                },
                "additionalProperties": false,
                "required": [
                    "origin",
                    "radius"
                ]
            }
        },
        "databaseId": {
            "$ref": "#/DatabaseId",
            "description": "Optional database to create the elements in, e.g. a worksheet, a detail or a layout (see GetDatabases, or the databaseId CreateWorksheets and CreateDetails return). The front window stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad 27 and later, and the front window is brought back. Without it the elements are created in the current database. If Archicad cannot switch to it, nothing is created and the call fails."
        }
    },
    "additionalProperties": false,
    "required": [
        "circlesData"
    ]
})";
}

GS::Optional<GS::ObjectState> CreateCirclesCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& /*memo*/, const Stories& /*stories*/, const GS::ObjectState& parameters) const
{
    parameters.Get ("floorInd", element.header.floorInd);

    Int32 layerIndex = 0;
    if (parameters.Get ("layerIndex", layerIndex) && layerIndex > 0) {
        element.header.layer = ACAPI_CreateAttributeIndex (layerIndex);
    }

    GS::ObjectState origin;
    parameters.Get ("origin", origin);
    element.circle.origC = Get2DCoordinateFromObjectState (origin);

    parameters.Get ("radius", element.circle.r);
    // Archicad (26 and 30, at least) creates a circle of radius 0 or less: it is refused here.
    if (element.circle.r < DegenerateLengthTolerance) {
        return CreateErrorResponse (APIERR_BADPARS, "The circle was not created: radius must be greater than 0.");
    }
    element.circle.angle = 0.0;
    element.circle.ratio = 1.0;

    // Checked here and written by ApplyLineCategoryAfterCreate, as for an Arc (#3671).
    short checkedDetermination = element.circle.determination;
    return SetLineFamilySettingsParameters (parameters, element.circle.linePen, element.circle.ltypeInd, element.circle.roomSeparator, checkedDetermination);
}

GSErrCode CreateCirclesCommand::AfterCreateWithReason (const API_Element& /*requestedElement*/, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const
{
    return ApplyLineCategoryAfterCreate (newElementGuid, parameters, failureReason);
}

CreateHotspotsCommand::CreateHotspotsCommand () :
    CreateElementsCommandBase ("CreateHotspots", API_HotspotID, "hotspotsData")
{
}

GS::Optional<GS::UniString> CreateHotspotsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "hotspotsData": {
            "type": "array",
            "description": "Array of data to create Hotspots.",
            "items": {
                "type": "object",
                "description": "The parameters of the new Hotspot.",
                "properties": {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new hotspot. Hotspots have no Element ID in Archicad 29: Archicad refuses it with error -2130313103 (APIERR_BADELEMENTTYPE, element has no info string), and the item then answers with that error and creates no hotspot. Leave it out unless your Archicad version keeps it (GetDetailsOfElements returns it as id)."
                    },
                    "floorInd": {
                        "type": "number",
                        "description": "The identifier of the floor. Optional parameter, by default the current floor is used."
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "layerIndex": {
                        "type": "integer",
                        "description": "Layer attribute index to place the hotspot on. Optional parameter, by default the current layer is used."
                    },
                    "position": {
                        "$ref": "#/Coordinate2D"
                    },
                    "height": {
                        "type": "number"
                    },
                    "penIndex": {
                        "type": "integer",
                        "description": "Optional pen index. By default the current pen is used."
                    }
                },
                "additionalProperties": false,
                "required": [
                    "position"
                ]
            }
        },
        "databaseId": {
            "$ref": "#/DatabaseId",
            "description": "Optional database to create the elements in, e.g. a worksheet, a detail or a layout (see GetDatabases, or the databaseId CreateWorksheets and CreateDetails return). The front window stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad 27 and later, and the front window is brought back. Without it the elements are created in the current database. If Archicad cannot switch to it, nothing is created and the call fails."
        }
    },
    "additionalProperties": false,
    "required": [
        "hotspotsData"
    ]
})";
}

GS::Optional<GS::ObjectState> CreateHotspotsCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& /*memo*/, const Stories& /*stories*/, const GS::ObjectState& parameters) const
{
    parameters.Get ("floorInd", element.header.floorInd);

    Int32 layerIndex = 0;
    if (parameters.Get ("layerIndex", layerIndex) && layerIndex > 0) {
        element.header.layer = ACAPI_CreateAttributeIndex (layerIndex);
    }

    GS::ObjectState position;
    parameters.Get ("position", position);
    element.hotspot.pos = Get2DCoordinateFromObjectState (position);

    parameters.Get ("height", element.hotspot.height);

    short penIndex = 0;
    if (parameters.Get ("penIndex", penIndex)) {
        element.hotspot.pen = penIndex;
    }

    return {};
}

static UInt32 ReadPictureUInt16 (const unsigned char* p, bool bigEndian)
{
    return bigEndian ? ((UInt32) p[0] << 8) | p[1] : ((UInt32) p[1] << 8) | p[0];
}

static UInt32 ReadPictureUInt32 (const unsigned char* p, bool bigEndian)
{
    return bigEndian
        ? ((UInt32) p[0] << 24) | ((UInt32) p[1] << 16) | ((UInt32) p[2] << 8) | p[3]
        : ((UInt32) p[3] << 24) | ((UInt32) p[2] << 16) | ((UInt32) p[1] << 8) | p[0];
}

bool GetPictureFileInfo (const unsigned char* data, UInt64 size, PictureFileFormat& format, UInt32& width, UInt32& height)
{
    format = PictureFileFormat::Unknown;
    width = 0;
    height = 0;

    static const unsigned char pngSignature[8] = { 0x89, 'P', 'N', 'G', 0x0D, 0x0A, 0x1A, 0x0A };
    if (size >= 24 && memcmp (data, pngSignature, 8) == 0) {
        // The IHDR chunk comes first: its width and height follow the chunk length and type.
        format = PictureFileFormat::PNG;
        width = ReadPictureUInt32 (data + 16, true);
        height = ReadPictureUInt32 (data + 20, true);
    } else if (size >= 10 && (memcmp (data, "GIF87a", 6) == 0 || memcmp (data, "GIF89a", 6) == 0)) {
        format = PictureFileFormat::GIF;
        width = ReadPictureUInt16 (data + 6, false);
        height = ReadPictureUInt16 (data + 8, false);
    } else if (size >= 26 && data[0] == 'B' && data[1] == 'M') {
        format = PictureFileFormat::Bitmap;
        const UInt32 headerSize = ReadPictureUInt32 (data + 14, false);
        if (headerSize == 12) {
            // BITMAPCOREHEADER: 16-bit sizes.
            width = ReadPictureUInt16 (data + 18, false);
            height = ReadPictureUInt16 (data + 20, false);
        } else {
            // BITMAPINFOHEADER and later: signed 32-bit sizes, a negative height is a top-down bitmap.
            const Int32 signedWidth = (Int32) ReadPictureUInt32 (data + 18, false);
            const Int32 signedHeight = (Int32) ReadPictureUInt32 (data + 22, false);
            width = signedWidth < 0 ? 0 : (UInt32) signedWidth;
            height = signedHeight < 0 ? (UInt32) (-(Int64) signedHeight) : (UInt32) signedHeight;
        }
    } else if (size >= 4 && data[0] == 0xFF && data[1] == 0xD8) {
        format = PictureFileFormat::JPEG;
        // The size is in the first start-of-frame segment (SOF0-SOF15 but DHT, JPG and DAC).
        UInt64 pos = 2;
        while (pos + 4 <= size) {
            if (data[pos] != 0xFF) {
                return false;
            }
            const unsigned char marker = data[pos + 1];
            if (marker == 0xFF) {
                // Fill byte before a marker.
                ++pos;
                continue;
            }
            if (marker == 0x01 || (marker >= 0xD0 && marker <= 0xD7)) {
                // Markers without a length.
                pos += 2;
                continue;
            }
            if (marker == 0xD9 || marker == 0xDA) {
                // End of image or start of scan before any frame header.
                return false;
            }
            const UInt32 length = ReadPictureUInt16 (data + pos + 2, true);
            if (length < 2) {
                return false;
            }
            if (marker >= 0xC0 && marker <= 0xCF && marker != 0xC4 && marker != 0xC8 && marker != 0xCC) {
                if (pos + 9 > size) {
                    return false;
                }
                height = ReadPictureUInt16 (data + pos + 5, true);
                width = ReadPictureUInt16 (data + pos + 7, true);
                break;
            }
            pos += 2 + length;
        }
    } else if (size >= 8 && ((data[0] == 'I' && data[1] == 'I' && data[2] == 42 && data[3] == 0) ||
                             (data[0] == 'M' && data[1] == 'M' && data[2] == 0 && data[3] == 42))) {
        format = PictureFileFormat::TIFF;
        const bool bigEndian = data[0] == 'M';
        // ImageWidth (256) and ImageLength (257) of the first image file directory.
        const UInt64 ifdOffset = ReadPictureUInt32 (data + 4, bigEndian);
        if (ifdOffset + 2 > size) {
            return false;
        }
        const UInt32 entryCount = ReadPictureUInt16 (data + ifdOffset, bigEndian);
        for (UInt32 i = 0; i < entryCount; ++i) {
            const UInt64 entry = ifdOffset + 2 + (UInt64) i * 12;
            if (entry + 12 > size) {
                return false;
            }
            const UInt32 tag = ReadPictureUInt16 (data + entry, bigEndian);
            if (tag != 256 && tag != 257) {
                continue;
            }
            const UInt32 type = ReadPictureUInt16 (data + entry + 2, bigEndian);
            UInt32 value = 0;
            if (type == 3) {
                value = ReadPictureUInt16 (data + entry + 8, bigEndian);
            } else if (type == 4) {
                value = ReadPictureUInt32 (data + entry + 8, bigEndian);
            } else {
                return false;
            }
            if (tag == 256) {
                width = value;
            } else {
                height = value;
            }
        }
    } else {
        return false;
    }

    return width > 0 && height > 0;
}

static API_PictureFormat ToApiPictureFormat (PictureFileFormat format)
{
    switch (format) {
        case PictureFileFormat::Bitmap: return APIPictForm_Bitmap;
        case PictureFileFormat::GIF:    return APIPictForm_GIF;
        case PictureFileFormat::TIFF:   return APIPictForm_TIFF;
        case PictureFileFormat::JPEG:   return APIPictForm_JPEG;
        case PictureFileFormat::PNG:    return APIPictForm_PNG;
        default:                        return APIPictForm_Default;
    }
}

// Where the anchor point of a picture box of this size is, relative to the box's bottom left corner.
static API_Coord GetPictureAnchorOffset (API_AnchorID anchorPoint, double width, double height)
{
    API_Coord offset = { 0.0, 0.0 };
    if (anchorPoint == APIAnc_MT || anchorPoint == APIAnc_MM || anchorPoint == APIAnc_MB) {
        offset.x = width / 2.0;
    } else if (anchorPoint == APIAnc_RT || anchorPoint == APIAnc_RM || anchorPoint == APIAnc_RB) {
        offset.x = width;
    }
    if (anchorPoint == APIAnc_LM || anchorPoint == APIAnc_MM || anchorPoint == APIAnc_RM) {
        offset.y = height / 2.0;
    } else if (anchorPoint == APIAnc_LT || anchorPoint == APIAnc_MT || anchorPoint == APIAnc_RT) {
        offset.y = height;
    }
    return offset;
}

API_Coord GetPicturePosition (const API_PictureType& picture)
{
    // The inverse of ModifyPictures' placement: the anchor point on the drawn box, which for a
    // mirrored picture is one width left of the stored destBox (see ModifyPicturesCommand::Execute).
    const double width = picture.destBox.xMax - picture.destBox.xMin;
    const double height = picture.destBox.yMax - picture.destBox.yMin;
    const API_Coord anchorOffset = GetPictureAnchorOffset (picture.anchorPoint, width, height);
    API_Coord position;
    position.x = picture.destBox.xMin - (picture.mirrored ? width : 0.0) + anchorOffset.x;
    position.y = picture.destBox.yMin + anchorOffset.y;
    return position;
}

CreatePicturesCommand::CreatePicturesCommand () :
    CreateElementsCommandBase ("CreatePictures", API_PictureID, "picturesData")
{
}

GS::Optional<GS::UniString> CreatePicturesCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "picturesData": {
            "type": "array",
            "description": "Array of data to create Pictures.",
            "items": {
                "type": "object",
                "description": "The parameters of the new Picture. Give the image either as a file (path) or as its bytes (imageData), not both.",
                "properties": {
                    "path": {
                        "type": "string",
                        "description": "The full path of a PNG, JPEG, GIF, TIFF or BMP image file. The image is copied into the project: the picture does not change when the file changes or is deleted later."
                    },
                    "imageData": {
                        "type": "string",
                        "description": "The PNG, JPEG, GIF, TIFF or BMP image file as base64 text, instead of path."
                    },
                    "name": {
                        "type": "string",
                        "description": "Optional name of the picture. By default the file name of path, or empty for imageData."
                    },
                    "position": {
                        "$ref": "#/Coordinate2D",
                        "description": "Where the anchor point of the picture is placed, in model units (on a layout in layout units)."
                    },
                    "anchorPoint": {
                        "$ref": "#/PictureAnchorPoint",
                        "description": "The point of the picture's box that is placed at position and that the picture is rotated around. BottomLeft by default."
                    },
                    "width": {
                        "type": "number",
                        "minimum": 0, "not": {"enum": [0]},
                        "description": "The width of the picture in model units. When only height is given, the width keeps the proportions of the image."
                    },
                    "height": {
                        "type": "number",
                        "minimum": 0, "not": {"enum": [0]},
                        "description": "The height of the picture in model units. When only width is given, the height keeps the proportions of the image."
                    },
                    "angle": {
                        "type": "number",
                        "description": "The rotation angle of the picture in radians, around its anchor point. 0 by default."
                    },
                    "mirrored": {
                        "type": "boolean",
                        "description": "Mirror the picture to its local vertical axis. false by default."
                    },
                    "transparent": {
                        "type": "boolean",
                        "description": "Draw the white pixels of the picture transparent. false by default."
                    },
                    "floorInd": {
                        "type": "number",
                        "description": "The identifier of the floor. Optional parameter, by default the current floor is used."
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "layerIndex": {
                        "type": "integer",
                        "minimum": 1,
                        "description": "Layer attribute index to place the picture on. Optional parameter, by default the layer of the Picture tool defaults is used."
                    }
                },
                "additionalProperties": false,
                "required": [
                    "position"
                ]
            }
        },
        "databaseId": {
            "$ref": "#/DatabaseId",
            "description": "Optional database to create the pictures in, e.g. a worksheet, a detail or a layout (see GetDatabases, or the databaseId CreateWorksheets and CreateDetails return). The front window stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad 27 and later, and the front window is brought back. Without it the pictures are created in the current database. If Archicad cannot switch to it, nothing is created and the call fails."
        }
    },
    "additionalProperties": false,
    "required": [
        "picturesData"
    ]
})";
}

GS::Optional<GS::ObjectState> CreatePicturesCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& /*stories*/, const GS::ObjectState& parameters) const
{
    parameters.Get ("floorInd", element.header.floorInd);

    const GS::Optional<GS::ObjectState> layerError = ApplyLayerIndexFromParameters (parameters, element);
    if (layerError.HasValue ()) {
        return layerError;
    }

    GS::UniString path;
    GS::UniString imageData;
    const bool hasPath = parameters.Get ("path", path) && !path.IsEmpty ();
    const bool hasImageData = parameters.Get ("imageData", imageData) && !imageData.IsEmpty ();
    if (hasPath == hasImageData) {
        return CreateErrorResponse (APIERR_BADPARS, "Give the image either as path or as imageData.");
    }

    // The picture is created from the bytes of the image file, as Graphisoft's Element_Test
    // example does it: the file content goes to memo.pictHdl and its format to storageFormat.
    GS::Array<char> bytes;
    GS::UniString name;
    if (hasPath) {
        IO::File file (IO::Location (path), IO::File::OnNotFound::Fail);
        if (file.GetStatus () != NoError || file.Open (IO::File::ReadMode) != NoError) {
            return CreateErrorResponse (APIERR_BADPARS, "Failed to open the image file '" + path + "'.");
        }
        UInt64 length = 0;
        GSErrCode err = file.GetDataLength (&length);
        if (err == NoError && (length == 0 || length > 0x7FFFFFFF)) {
            err = APIERR_BADPARS;
        }
        if (err == NoError) {
            bytes.SetSize ((USize) length);
            USize read = 0;
            err = file.ReadBin (bytes.GetContent (), (USize) length, &read);
            if (err == NoError && read != (USize) length) {
                err = APIERR_GENERAL;
            }
        }
        file.Close ();
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to read the image file '" + path + "'.");
        }

        // The file name without its folder.
        UIndex nameStart = 0;
        for (UIndex i = 0; i < path.GetLength (); ++i) {
            if (path[i] == GS::UniChar ('/') || path[i] == GS::UniChar ('\\')) {
                nameStart = i + 1;
            }
        }
        name = path.GetSubstring (nameStart, path.GetLength () - nameStart);
    } else {
        bytes = Base64Converter::Decode (imageData);
        if (bytes.IsEmpty ()) {
            return CreateErrorResponse (APIERR_BADPARS, "imageData is not valid base64 text.");
        }
    }
    parameters.Get ("name", name);

    PictureFileFormat format = PictureFileFormat::Unknown;
    UInt32 pixelWidth = 0;
    UInt32 pixelHeight = 0;
    if (!GetPictureFileInfo (reinterpret_cast<const unsigned char*> (bytes.GetContent ()), bytes.GetSize (), format, pixelWidth, pixelHeight)) {
        return CreateErrorResponse (APIERR_BADPARS, "The image is not a PNG, JPEG, GIF, TIFF or BMP file, or its size cannot be read.");
    }

    double width = 0.0;
    double height = 0.0;
    const bool hasWidth = parameters.Get ("width", width);
    const bool hasHeight = parameters.Get ("height", height);
    if (!hasWidth && !hasHeight) {
        return CreateErrorResponse (APIERR_BADPARS, "Give the width, the height or both of the picture.");
    }
    if ((hasWidth && !(width > 0.0)) || (hasHeight && !(height > 0.0))) {
        return CreateErrorResponse (APIERR_BADPARS, "The width and the height of the picture must be greater than 0.");
    }
    if (!hasWidth) {
        width = height * pixelWidth / pixelHeight;
    } else if (!hasHeight) {
        height = width * pixelHeight / pixelWidth;
    }

    GS::ObjectState positionOS;
    parameters.Get ("position", positionOS);
    const API_Coord position = Get2DCoordinateFromObjectState (positionOS);

    GS::UniString anchorPointString ("BottomLeft");
    parameters.Get ("anchorPoint", anchorPointString);
    const API_AnchorID anchorPoint = AnchorIdFromString (anchorPointString, APIAnc_LB);

    // The box the picture fills, with its anchor point at position.
    const API_Coord anchorOffset = GetPictureAnchorOffset (anchorPoint, width, height);
    const double xMin = position.x - anchorOffset.x;
    const double yMin = position.y - anchorOffset.y;

    API_PictureType& picture = element.picture;
    // With usePixelSize false Archicad takes the size from the whole destBox; the pixel sizes are
    // ignored then, so they are only filled in (clamped to the short they are stored in).
    picture.usePixelSize = false;
    picture.directCreate = false;
    picture.destBox.xMin = xMin;
    picture.destBox.yMin = yMin;
    picture.destBox.xMax = xMin + width;
    picture.destBox.yMax = yMin + height;
    picture.pixelSizeX = static_cast<short> (GS::Min<UInt32> (pixelWidth, 32767));
    picture.pixelSizeY = static_cast<short> (GS::Min<UInt32> (pixelHeight, 32767));
    picture.anchorPoint = anchorPoint;
    picture.storageFormat = ToApiPictureFormat (format);
    picture.rotAngle = 0.0;
    parameters.Get ("angle", picture.rotAngle);
    picture.mirrored = false;
    parameters.Get ("mirrored", picture.mirrored);
    picture.transparent = false;
    parameters.Get ("transparent", picture.transparent);
    // The name, cut to what pictName holds and ended with 0 (the Figure's name, which ModifyPictures
    // keeps or changes through this function too).
    const USize nameLength = GS::Min (name.GetLength (), (USize) API_UniLongNameLen - 1);
    const auto nameChars = name.ToUStr (0, nameLength);
    for (USize i = 0; i < nameLength; ++i) {
        picture.pictName[i] = nameChars.Get ()[i];
    }
    picture.pictName[nameLength] = 0;

    if (memo.pictHdl != nullptr) {
        BMKillHandle ((GSHandle*) &memo.pictHdl);
    }
    memo.pictHdl = BMAllocateHandle ((GSSize) bytes.GetSize (), ALLOCATE_CLEAR, 0);
    if (memo.pictHdl == nullptr) {
        return CreateErrorResponse (APIERR_MEMFULL, "Not enough memory for the image.");
    }
    memcpy (*memo.pictHdl, bytes.GetContent (), bytes.GetSize ());

    return {};
}

// The settings CreateHatches and ModifyHatches both take beside the polygon, written by
// ApplyHatchSettings with the keys GetDetailsOfElements returns.
static const char* HatchSettingsSchemaProperties = R"(
                    "contourPenIndex": {
                        "type": "integer",
                        "minimum": 0,
                        "maximum": 255,
                        "description": "Optional pen index for the contour; 0 switches the contour off."
                    },
                    "contourPenWeight": {
                        "type": "number",
                        "description": "Optional line weight of the contour, in millimeters, overriding the weight of the contour's pen; -1 uses the weight of the pen. Read back: the item fails, naming it, when Archicad does not keep it (CreateHatches then deletes the new hatch, ModifyHatches puts the hatch back as it was). Archicad keeps it neither on a new nor on an existing element (see the limits page)."
                    },
                    "contourLineTypeId": {
                        "$ref": "#/AttributeId",
                        "description": "Optional line type of the contour."
                    },
                    "fillPenIndex": {
                        "type": "integer",
                        "minimum": 1,
                        "maximum": 255,
                        "description": "Optional pen index for the fill. It switches off the RGB color of the fill foreground (foregroundColor), unless that is given too."
                    },
                    "fillBackgroundPenIndex": {
                        "type": "integer",
                        "minimum": -1,
                        "maximum": 255,
                        "description": "Optional pen index for the fill background; 0 makes the background transparent and -1 gives it the window background color. It switches off the RGB color of the fill background (backgroundColor), unless that is given too."
                    },
                    "foregroundColor": {
                        "$ref": "#/ColorRGB",
                        "description": "Optional RGB color (components between 0.0 and 1.0) of the fill foreground, used instead of fillPenIndex. Takes precedence over fillPenIndex when both are given. The same format as the colors returned by GetZoneCategories and GetPenTables."
                    },
                    "backgroundColor": {
                        "$ref": "#/ColorRGB",
                        "description": "Optional RGB color (components between 0.0 and 1.0) of the fill background, used instead of fillBackgroundPenIndex. Takes precedence over fillBackgroundPenIndex when both are given."
                    },
                    "fillId": {
                        "$ref": "#/AttributeId",
                        "description": "Optional fill attribute. Given without buildingMaterialId, it makes the hatch a fill hatch; given with it, the hatch keeps its type (fill or building material) and both are written."
                    },
                    "buildingMaterialId": {
                        "$ref": "#/AttributeId",
                        "description": "Optional building material attribute, whose cut fill the hatch shows. Given without fillId, it makes the hatch a building material hatch. The zero id (00000000-0000-0000-0000-000000000000), which GetDetailsOfElements gives for a hatch without a building material, means no building material: a fill hatch stays as it is, and a building material hatch needs a fillId with it to become a fill hatch."
                    },
                    "roomSpecial": {
                        "type": "integer",
                        "minimum": -128,
                        "maximum": 100,
                        "description": "The percentage (1 to 100) of the hatch's area subtracted from the area of the zone it lies in (Subtract from zone area); a negative value switches it off."
                    },
                    "showArea": {
                        "type": "boolean",
                        "description": "Optional: show the area text of the hatch."
                    },
                    "areaTextPen": {
                        "type": "integer",
                        "minimum": 1,
                        "maximum": 255,
                        "description": "Optional pen index of the area text (the Fill Settings' area text pen)."
                    },
                    "areaTextSize": {
                        "type": "number",
                        "exclusiveMinimum": 0,
                        "description": "Optional height of the area text's characters, in millimeters on paper."
                    },
                    "areaTextLeaderLine": {
                        "type": "boolean",
                        "description": "Optional: whether the area text is drawn with a leader line. The leader line keeps the points Archicad stored for it (note.begC, note.midC, note.endC, which GetElementFields reads and SetElementFields writes)."
                    },
                    "fillOrientation": {
                        "$ref": "#/HatchOrientation",
                        "description": "Optional orientation, origin and distortion of the fill pattern, as SetDetailsOfElements writes it. Omitted properties keep the current ones (the tool defaults for a new hatch). A given origin detaches the fill from the project origin, and a Global fill becomes Rotated unless a type is given as well. Archicad ignores the orientation of Solid fills."
                    },
                    "fillCategory": {
                        "$ref": "#/HatchFillCategory",
                        "description": "Optional fill category: Drafting, Cut or Cover."
                    })";

CreateHatchesCommand::CreateHatchesCommand () :
    CreateElementsCommandBase ("CreateHatches", API_HatchID, "hatchesData")
{
}

GS::Optional<GS::UniString> CreateHatchesCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
    "type": "object",
    "properties": {
        "hatchesData": {
            "type": "array",
            "description": "Array of data to create Hatches. The settings left out come from the Fill tool defaults, or from the favorite given by favoriteName.",
            "items": {
                "type": "object",
                "description": "The parameters of the new Hatch.",
                "properties": {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new element (the ID field of the Settings dialog, shown in schedules and labels; the same string GetDetailsOfElements returns as id). When omitted the element gets the next automatic ID of its tool."
                    },
                    "floorInd": {
                        "type": "number",
                        "description": "The identifier of the floor. Optional parameter, by default the current floor is used."
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "layerIndex": {
                        "type": "integer",
                        "description": "Layer attribute index to place the hatch on. Optional parameter, by default the current layer is used."
                    },
                    "coordinates": {
                        "type": "array",
                        "description": "The 2D coordinates of the hatch outline. The first point may be repeated at the end, as in the closed outline GetDetailsOfElements returns; that last point is then ignored.",
                        "items": {
                            "$ref": "#/Coordinate2D"
                        },
                        "minItems": 3
                    },
                    "arcs": {
                        "type": "array",
                        "description": "The arcs of the hatch outline.",
                        "items": {
                            "$ref": "#/PolyArc"
                        }
                    },
                    "holes": {
                        "$ref": "#/Holes2D",
                        "description": "Optional holes of the hatch, each with its polygonOutline and optional polygonArcs (arc indices are relative to the hole's own outline). The same format SetDetailsOfElements accepts and GetDetailsOfElements returns for hatches."
                    },)") + HatchSettingsSchemaProperties + R"(
                },
                "additionalProperties": false,
                "required": [
                    "coordinates"
                ]
            }
        },
        "databaseId": {
            "$ref": "#/DatabaseId",
            "description": "Optional database to create the elements in, e.g. a worksheet, a detail or a layout (see GetDatabases, or the databaseId CreateWorksheets and CreateDetails return). The front window stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad 27 and later, and the front window is brought back. Without it the elements are created in the current database. If Archicad cannot switch to it, nothing is created and the call fails."
        }
    },
    "additionalProperties": false,
    "required": [
        "hatchesData"
    ]
})";
}

// Writes the settings of HatchSettingsSchemaProperties given in parameters to element.hatch: for
// CreateHatches on the tool defaults (mask nullptr), and for ModifyHatches on the element read from the
// project, with the given fields marked in mask. A given pen index clears the matching RGB override,
// which the element or the tool defaults may carry, so the pen actually shows; a given color sets the
// override and wins over the pen. The hatch type decides which of fillInd and buildingMaterial Archicad
// uses, so a given attribute alone also switches the type; when both are given the type is kept, as
// SetDetailsOfElements does, so the details read can be written back unchanged. Returns the error
// response of an invalid value; element is then partly written and must not be used.
// The contour's line weight of a hatch (API_HatchType::penWeight, #3693), written on its own and read
// back: given is set when the item has it.
static void ApplyHatchContourPenWeight (const GS::ObjectState& parameters, API_Element& element, API_Element& mask, bool& given)
{
    given = parameters.Get ("contourPenWeight", element.hatch.penWeight);
    if (given) {
        ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, penWeight);
    }
}

static GS::UniString HatchContourPenWeightNotKept (const API_Element& wanted, const API_Element& got)
{
    return std::fabs (got.hatch.penWeight - wanted.hatch.penWeight) > 1e-6 ?
        GS::UniString::Printf ("contourPenWeight (read back %g)", got.hatch.penWeight) : GS::UniString ();
}

static GS::Optional<GS::ObjectState> ApplyHatchSettings (const GS::ObjectState& parameters, API_Element& element, API_Element* mask)
{
    API_HatchType& hatch = element.hatch;

    Int32 contourPenIndex = 0;
    if (parameters.Get ("contourPenIndex", contourPenIndex)) {
        if (contourPenIndex < 0 || contourPenIndex > 255) {
            return CreateErrorResponse (APIERR_BADPARS, "'contourPenIndex' must be between 0 (no contour) and 255.");
        }
        hatch.contPen.penIndex = static_cast<short> (contourPenIndex);
        hatch.contPen.colorOverridePenIndex = 0;
        if (mask != nullptr) {
            TAPIR_MASK_SET_EXTENDED_PEN (*mask, API_HatchType, contPen);
        }
    }
    const GS::ObjectState* contourLineTypeId = parameters.Get ("contourLineTypeId");
    if (contourLineTypeId != nullptr) {
        if (!ResolveAttributeIndex (*contourLineTypeId, API_LinetypeID, hatch.ltypeInd)) {
            return CreateErrorResponse (APIERR_BADPARS, "'contourLineTypeId' is not a line type of the project.");
        }
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, ltypeInd);
        }
    }

    Int32 fillPenIndex = 0;
    if (parameters.Get ("fillPenIndex", fillPenIndex)) {
        if (fillPenIndex < 1 || fillPenIndex > 255) {
            return CreateErrorResponse (APIERR_BADPARS, "'fillPenIndex' must be between 1 and 255.");
        }
        hatch.fillPen.penIndex = static_cast<short> (fillPenIndex);
        hatch.fillPen.colorOverridePenIndex = 0;
        hatch.hatchFlags &= ~APIHatch_HasFgRGBColor;
        if (mask != nullptr) {
            TAPIR_MASK_SET_EXTENDED_PEN (*mask, API_HatchType, fillPen);
            ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, hatchFlags);
        }
    }
    Int32 fillBackgroundPenIndex = 0;
    if (parameters.Get ("fillBackgroundPenIndex", fillBackgroundPenIndex)) {
        if (fillBackgroundPenIndex < -1 || fillBackgroundPenIndex > 255) {
            return CreateErrorResponse (APIERR_BADPARS, "'fillBackgroundPenIndex' must be between -1 (window background) and 255; 0 is transparent.");
        }
        hatch.fillBGPen = static_cast<short> (fillBackgroundPenIndex);
        hatch.hatchFlags &= ~APIHatch_HasBkgRGBColor;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, fillBGPen);
            ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, hatchFlags);
        }
    }
    if (GetColor (parameters, "foregroundColor", hatch.foregroundRGB)) {
        hatch.hatchFlags |= APIHatch_HasFgRGBColor;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, foregroundRGB);
            ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, hatchFlags);
        }
    }
    if (GetColor (parameters, "backgroundColor", hatch.backgroundRGB)) {
        hatch.hatchFlags |= APIHatch_HasBkgRGBColor;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, backgroundRGB);
            ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, hatchFlags);
        }
    }

    const GS::ObjectState* fillId = parameters.Get ("fillId");
    const GS::ObjectState* buildingMaterialId = parameters.Get ("buildingMaterialId");
    // GetDetailsOfElements gives the zero id for a hatch without a building material, so writing
    // its details back gives it too: that is "no building material", which leaves a fill hatch as it is.
    if (buildingMaterialId != nullptr && GetGuidFromObjectState (*buildingMaterialId) == APINULLGuid) {
        if (hatch.hatchType == API_BuildingMaterialHatch && fillId == nullptr) {
            return CreateErrorResponse (APIERR_BADPARS, "'buildingMaterialId' is the zero id, which would leave this building material hatch without one; give a 'fillId' to make it a fill hatch.");
        }
        buildingMaterialId = nullptr;
    }
    if (fillId != nullptr) {
        if (!ResolveAttributeIndex (*fillId, API_FilltypeID, hatch.fillInd)) {
            return CreateErrorResponse (APIERR_BADPARS, "'fillId' is not a fill of the project.");
        }
        if (buildingMaterialId == nullptr) {
            hatch.hatchType = API_FillHatch;
        }
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, fillInd);
            ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, hatchType);
        }
    }
    if (buildingMaterialId != nullptr) {
        if (!ResolveAttributeIndex (*buildingMaterialId, API_BuildingMaterialID, hatch.buildingMaterial)) {
            return CreateErrorResponse (APIERR_BADPARS, "'buildingMaterialId' is not a building material of the project.");
        }
        if (fillId == nullptr) {
            hatch.hatchType = API_BuildingMaterialHatch;
        }
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, buildingMaterial);
            ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, hatchType);
        }
    }

    Int32 roomSpecial = 0;
    if (parameters.Get ("roomSpecial", roomSpecial)) {
        if (roomSpecial < -128 || roomSpecial > 100) {
            return CreateErrorResponse (APIERR_BADPARS, "'roomSpecial' must be a percentage between 1 and 100, or negative to switch it off.");
        }
        hatch.roomSpecial = static_cast<char> (roomSpecial);
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, roomSpecial);
        }
    }
    if (parameters.Get ("showArea", hatch.showArea) && mask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, showArea);
    }
    Int32 areaTextPen = 0;
    if (parameters.Get ("areaTextPen", areaTextPen)) {
        if (areaTextPen < 1 || areaTextPen > 255) {
            return CreateErrorResponse (APIERR_BADPARS, "'areaTextPen' must be between 1 and 255.");
        }
        hatch.note.notePen = static_cast<short> (areaTextPen);
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, note.notePen);
        }
    }
    double areaTextSize = 0.0;
    if (parameters.Get ("areaTextSize", areaTextSize)) {
        if (areaTextSize <= 0.0) {
            return CreateErrorResponse (APIERR_BADPARS, "'areaTextSize' must be greater than 0.");
        }
        hatch.note.noteSize = areaTextSize;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, note.noteSize);
        }
    }
    if (parameters.Get ("areaTextLeaderLine", hatch.note.useLeaderLine) && mask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, note.useLeaderLine);
    }

    GS::ObjectState fillOrientationOs;
    if (parameters.Get ("fillOrientation", fillOrientationOs)) {
        ApplyHatchFillOrientation (fillOrientationOs, hatch.hatchOrientation);
        if (mask != nullptr) {
            TAPIR_MASK_SET_HATCH_ORIENTATION (*mask, API_HatchType, hatchOrientation);
        }
    }
    GS::UniString fillCategory;
    if (parameters.Get ("fillCategory", fillCategory)) {
        if (!HatchFillCategoryFromString (fillCategory, hatch.determination)) {
            return CreateErrorResponse (APIERR_BADPARS, "fillCategory must be Drafting, Cut or Cover.");
        }
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_HatchType, determination);
        }
    }

    return {};
}

GS::Optional<GS::ObjectState> CreateHatchesCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& /*stories*/, const GS::ObjectState& parameters) const
{
    parameters.Get ("floorInd", element.header.floorInd);

    Int32 layerIndex = 0;
    if (parameters.Get ("layerIndex", layerIndex) && layerIndex > 0) {
        element.header.layer = ACAPI_CreateAttributeIndex (layerIndex);
    }

    GS::Array<GS::ObjectState> coordinates;
    GS::Array<GS::ObjectState> arcs;
    GS::Array<GS::ObjectState> holes;
    parameters.Get ("coordinates", coordinates);
    parameters.Get ("arcs", arcs);
    parameters.Get ("holes", holes);
    if (GetOpenHatchOutline (coordinates).GetSize () < 3) {
        return CreateErrorResponse (APIERR_BADPARS, "The hatch outline must contain at least 3 coordinates, not counting a last one that repeats the first.");
    }
    auto holesError = ValidateHoles (holes);
    if (holesError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, holesError.Get ());
    }

    // The same memo layout SetDetailsOfElements writes for a hatch with holes.
    if (!BuildHatchPolygonMemo (coordinates, arcs, holes, element.hatch.poly, memo)) {
        return CreateErrorResponse (APIERR_MEMFULL, "Failed to allocate the polygon of the hatch.");
    }

    API_Element unusedMask = {};
    ACAPI_ELEMENT_MASK_CLEAR (unusedMask);
    bool penWeightGiven = false;
    ApplyHatchContourPenWeight (parameters, element, unusedMask, penWeightGiven);
    return ApplyHatchSettings (parameters, element, nullptr);
}

bool CreateHatchesCommand::HasSettingsToCheckAfterCommand (const GS::ObjectState& parameters) const
{
    return parameters.Contains ("contourPenWeight");
}

// Archicad still held the contour's line weight of a new hatch at the end of the create and
// dropped it when the undoable command ended (#3693), so it is read back once more then.
GS::UniString CreateHatchesCommand::GetSettingsNotKeptAfterCommand (const API_Guid& newElementGuid, const GS::ObjectState& parameters) const
{
    return FieldsNotKeptOnElement (newElementGuid,
        [&parameters] (API_Element& wanted, API_Element& mask) { bool given = false; ApplyHatchContourPenWeight (parameters, wanted, mask, given); },
        [] (const API_Element& wanted, const API_Element& got, const API_Element& /*mask*/) { return HatchContourPenWeightNotKept (wanted, got); });
}

// The contour's line weight given to CreateHatches (#3693): written once more on the new hatch
// (ACAPI_Element_Change, then ACAPI_Element_ChangeParameters) when the create did not keep it, and
// the item fails (the new hatch is deleted) when Archicad still does not keep it.
GS::UniString CreateHatchesCommand::GetSettingsNotKept (const API_Element& /*requestedElement*/, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const
{
    return KeepFieldsOfNewElement (newElementGuid,
        [&parameters] (API_Element& wanted, API_Element& mask) { bool given = false; ApplyHatchContourPenWeight (parameters, wanted, mask, given); },
        [] (const API_Element& wanted, const API_Element& got, const API_Element& /*mask*/) { return HatchContourPenWeightNotKept (wanted, got); });
}

ModifyHatchesCommand::ModifyHatchesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyHatchesCommand::GetName () const
{
    return "ModifyHatches";
}

GS::Optional<GS::UniString> ModifyHatchesCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
    "type": "object",
    "properties": {
        "hatchesWithDetails": {
            "type": "array",
            "description": "The Hatches (Fills) to change, each with the settings to change. Only the given settings are changed; the keys are those CreateHatches takes and GetDetailsOfElements returns. coordinates replaces the whole polygon, with its arcs and holes.",
            "items": {
                "type": "object",
                "properties": {
                    "elementId": {
                        "$ref": "#/ElementId"
                    },
                    "coordinates": {
                        "type": "array",
                        "description": "The new outline of the hatch, replacing the whole polygon, as CreateHatches takes it. The first point may be repeated at the end, as in the closed outline GetDetailsOfElements returns; that last point is then ignored. Optional parameter.",
                        "items": {
                            "$ref": "#/Coordinate2D"
                        },
                        "minItems": 3
                    },
                    "arcs": {
                        "type": "array",
                        "description": "The arcs of the new outline, with indices into coordinates. Only taken with coordinates; without it the new outline has straight edges only.",
                        "items": {
                            "$ref": "#/PolyArc"
                        }
                    },
                    "holes": {
                        "$ref": "#/Holes2D",
                        "description": "The holes of the new polygon, each with its polygonOutline and optional polygonArcs (arc indices are relative to the hole's own outline), in the format GetDetailsOfElements returns. Only taken with coordinates; without it the new polygon has no holes."
                    },
                    "areaTextLeaderPoints": {
                        "type": "object",
                        "description": "The points of the leader line of the area text (note.begC, midC and endC of the Archicad API), as GetElementFields reads them. Written on their own, first, with every write path of the API, and read back: Archicad keeps none of them, so the item fails, naming them, and the hatch is put back as it was (see the limits page).",
                        "properties": {
                            "begin": { "$ref": "#/Coordinate2D" },
                            "middle": { "$ref": "#/Coordinate2D" },
                            "end": { "$ref": "#/Coordinate2D" }
                        },
                        "additionalProperties": false
                    },
                    "areaTextContent": {
                        "type": "string",
                        "description": "The text of the area text (note.content), at most 63 bytes. Written and read back as areaTextLeaderPoints: Archicad keeps none (it writes the area itself)."
                    },
                    "areaTextLayerId": {
                        "$ref": "#/AttributeId",
                        "description": "The layer of the area text (note.noteLayer). Written and read back as areaTextLeaderPoints: Archicad keeps none."
                    },)") + HatchSettingsSchemaProperties + R"(
                },
                "additionalProperties": false,
                "required": [
                    "elementId"
                ]
            }
        },
        "databaseId": {
            "$ref": "#/DatabaseId",
            "description": "Optional database the hatches are in, e.g. a worksheet, a detail or a layout (see GetDatabases, or the databaseId CreateWorksheets and CreateDetails return), as CreateHatches takes it. The front window stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad 27 and later, and the front window is brought back. Without it the hatches are looked for in the current database. If Archicad cannot switch to it, nothing is changed and the call fails."
        }
    },
    "additionalProperties": false,
    "required": [
        "hatchesWithDetails"
    ]
})";
}

GS::Optional<GS::UniString> ModifyHatchesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": { "$ref": "#/ExecutionResults" }
        },
        "additionalProperties": false,
        "required": ["executionResults"]
    })";
}

// Whether a hatch shows the orientation of its fill pattern: a fill hatch whose fill is not Solid
// (Archicad ignores the orientation of Solid fills). The orientation of a building material hatch
// depends on the building material's cut fill, so it is not compared either.
static bool HatchKeepsFillOrientation (const API_HatchType& hatch)
{
    if (hatch.hatchType != API_FillHatch) {
        return false;
    }
    API_Attribute fill = {};
    fill.header.typeID = API_FilltypeID;
    fill.header.index = hatch.fillInd;
    if (ACAPI_Attribute_Get (&fill) != NoError) {
        return false;
    }
    const bool isSolid = fill.filltype.subType == APIFill_Solid;
    DisposeAttribute (fill);
    return !isSolid;
}

static bool IsSameColor (const API_RGBColor& color1, const API_RGBColor& color2)
{
    const double tolerance = 1e-4;
    return std::abs (color1.f_red - color2.f_red) < tolerance &&
           std::abs (color1.f_green - color2.f_green) < tolerance &&
           std::abs (color1.f_blue - color2.f_blue) < tolerance;
}

// The keys of ModifyHatches written on their own, first, and read back (WriteFieldsFirstAndReadBack):
// the distortion and the origin of the fill orientation of a hatch that shows it, and the leader line
// points, the text and the layer of the area text (note.begC, midC, endC, content, noteLayer).
static bool HatchOrientationWrittenFirst (const GS::ObjectState& item, const API_HatchType& hatch, GS::ObjectState& orientationOs)
{
    if (!item.Get ("fillOrientation", orientationOs) || !HatchKeepsFillOrientation (hatch)) {
        return false;
    }
    return orientationOs.Contains ("origin") || orientationOs.Contains ("matrix00") || orientationOs.Contains ("matrix10") ||
           orientationOs.Contains ("matrix01") || orientationOs.Contains ("matrix11") || orientationOs.Contains ("innerRadius");
}

static bool ApplyHatchFieldsWrittenFirst (const GS::ObjectState& item, API_Element& wanted, API_Element& mask)
{
    bool given = false;
    GS::ObjectState orientationOs;
    if (HatchOrientationWrittenFirst (item, wanted.hatch, orientationOs)) {
        API_HatchOrientation orientation = wanted.hatch.hatchOrientation;
        ApplyHatchFillOrientation (orientationOs, orientation);
        wanted.hatch.hatchOrientation.type = orientation.type;
        wanted.hatch.hatchOrientation.flags = orientation.flags;
        wanted.hatch.hatchOrientation.origo.x = orientation.origo.x;
        wanted.hatch.hatchOrientation.origo.y = orientation.origo.y;
        wanted.hatch.hatchOrientation.matrix00 = orientation.matrix00;
        wanted.hatch.hatchOrientation.matrix10 = orientation.matrix10;
        wanted.hatch.hatchOrientation.matrix01 = orientation.matrix01;
        wanted.hatch.hatchOrientation.matrix11 = orientation.matrix11;
        wanted.hatch.hatchOrientation.innerRadius = orientation.innerRadius;
        TAPIR_MASK_SET_HATCH_ORIENTATION (mask, API_HatchType, hatchOrientation);
        given = true;
    }
    const GS::ObjectState* leader = item.Get ("areaTextLeaderPoints");
    if (leader != nullptr) {
        const GS::ObjectState* begin = leader->Get ("begin");
        const GS::ObjectState* middle = leader->Get ("middle");
        const GS::ObjectState* end = leader->Get ("end");
        if (begin != nullptr) {
            const API_Coord c = Get2DCoordinateFromObjectState (*begin);
            wanted.hatch.note.begC.x = c.x;
            wanted.hatch.note.begC.y = c.y;
            ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, note.begC);
        }
        if (middle != nullptr) {
            const API_Coord c = Get2DCoordinateFromObjectState (*middle);
            wanted.hatch.note.midC.x = c.x;
            wanted.hatch.note.midC.y = c.y;
            ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, note.midC);
        }
        if (end != nullptr) {
            const API_Coord c = Get2DCoordinateFromObjectState (*end);
            wanted.hatch.note.endC.x = c.x;
            wanted.hatch.note.endC.y = c.y;
            ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, note.endC);
        }
        ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, note);
        given = true;
    }
    GS::UniString content;
    if (item.Get ("areaTextContent", content)) {
        wanted.hatch.note.contentUStr = nullptr;
        std::strncpy (wanted.hatch.note.content, content.ToCStr (0, MaxUSize, CC_UTF8).Get (), sizeof (wanted.hatch.note.content) - 1);
        wanted.hatch.note.content[sizeof (wanted.hatch.note.content) - 1] = '\0';
        ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, note.content);
        ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, note);
        given = true;
    }
    const GS::ObjectState* layerId = item.Get ("areaTextLayerId");
    if (layerId != nullptr) {
        wanted.hatch.note.noteLayer = GetAttributeIndexFromGuid (API_LayerID, GetGuidFromObjectState (*layerId));
        ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, note.noteLayer);
        ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, note);
        given = true;
    }
    return given;
}

static GS::UniString HatchFieldsWrittenFirstNotKept (const GS::ObjectState& item, const API_Element& wanted, const API_Element& got)
{
    GS::UniString list;
    const auto add = [&list] (const GS::UniString& text) {
        list += (list.IsEmpty () ? "" : ", ") + text;
    };
    const auto same = [] (double a, double b) { return std::abs (a - b) <= 1e-6; };
    GS::ObjectState orientationOs;
    if (item.Get ("fillOrientation", orientationOs)) {
        const API_HatchOrientation& w = wanted.hatch.hatchOrientation;
        const API_HatchOrientation& g = got.hatch.hatchOrientation;
        // A fill given as Global follows the project origin and axes: Archicad does not use an origin or
        // a matrix given with it and may reset them, so they are not compared (as after the main change).
        const bool isGlobal = orientationOs.Contains ("type") && w.type == API_HatchGlobal;
        if (!isGlobal && orientationOs.Contains ("origin") && (!same (w.origo.x, g.origo.x) || !same (w.origo.y, g.origo.y))) {
            add (GS::UniString::Printf ("fillOrientation.origin (it stayed %g, %g)", g.origo.x, g.origo.y));
        }
        const std::pair<const char*, std::pair<double, double>> values[] = {
            { "matrix00", { w.matrix00, g.matrix00 } }, { "matrix10", { w.matrix10, g.matrix10 } },
            { "matrix01", { w.matrix01, g.matrix01 } }, { "matrix11", { w.matrix11, g.matrix11 } },
            { "innerRadius", { w.innerRadius, g.innerRadius } }
        };
        for (const auto& value : values) {
            if (isGlobal && std::strcmp (value.first, "innerRadius") != 0) {
                continue;
            }
            if (orientationOs.Contains (value.first) && !same (value.second.first, value.second.second)) {
                add (GS::UniString::Printf ("fillOrientation.%s (it stayed %g)", value.first, value.second.second));
            }
        }
    }
    const GS::ObjectState* leader = item.Get ("areaTextLeaderPoints");
    if (leader != nullptr) {
        const std::pair<const char*, std::pair<API_Coord, API_Coord>> points[] = {
            { "begin", { wanted.hatch.note.begC, got.hatch.note.begC } },
            { "middle", { wanted.hatch.note.midC, got.hatch.note.midC } },
            { "end", { wanted.hatch.note.endC, got.hatch.note.endC } }
        };
        for (const auto& point : points) {
            if (leader->Contains (point.first) && (!same (point.second.first.x, point.second.second.x) || !same (point.second.first.y, point.second.second.y))) {
                add (GS::UniString::Printf ("areaTextLeaderPoints.%s (it stayed %g, %g)", point.first, point.second.second.x, point.second.second.y));
            }
        }
    }
    if (item.Contains ("areaTextContent") && std::strncmp (wanted.hatch.note.content, got.hatch.note.content, sizeof (wanted.hatch.note.content)) != 0) {
        add (GS::UniString ("areaTextContent (it stayed \"") + GS::UniString (got.hatch.note.content, CC_UTF8) + "\")");
    }
    if (item.Contains ("areaTextLayerId") && !(wanted.hatch.note.noteLayer == got.hatch.note.noteLayer)) {
        add (GS::UniString::Printf ("areaTextLayerId (it stayed layer %d)", static_cast<int> (GetAttributeIndex (got.hatch.note.noteLayer))));
    }
    return list;
}

// Changes one hatch: the settings through ApplyHatchSettings, as in CreateHatches, and the polygon
// through the memo in the layout BuildHatchPolygonMemo writes for CreateHatches and SetDetailsOfElements
// (ACAPI_Element_Change edits the polygon of a hatch, ACAPinc.h), in one ACAPI_Element_Change. The hatch
// is read back, so a value Archicad did not keep is reported as a failure. Archicad may store a new
// outline from another point or in the other direction, so the polygon is compared by its bounding box,
// its number of contours (the outline and the holes) and its number of arcs.
static GS::ObjectState ModifyOneHatch (const GS::ObjectState& item, std::unique_ptr<ElementWrites>& writes)
{
    const GS::ObjectState* elementId = item.Get ("elementId");
    if (elementId == nullptr) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing");
    }

    API_Element element = {};
    element.header.guid = GetGuidFromObjectState (*elementId);
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to find the element");
    }
    if (GetElemTypeId (element.header) != API_HatchID) {
        return CreateFailedExecutionResult (APIERR_BADID, "Element is not a Hatch.");
    }
    if (item.GetFieldCount () <= 1) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "No hatch settings to modify.");
    }

    GS::Array<GS::ObjectState> coordinates;
    const bool hasCoordinates = item.Get ("coordinates", coordinates);
    GS::Array<GS::ObjectState> arcs;
    const bool hasArcs = item.Get ("arcs", arcs);
    GS::Array<GS::ObjectState> holes;
    const bool hasHoles = item.Get ("holes", holes);
    if ((hasArcs || hasHoles) && !hasCoordinates) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "'arcs' and 'holes' are only taken with 'coordinates': the polygon is replaced as a whole.");
    }
    GS::Array<GS::ObjectState> outline;
    if (hasCoordinates) {
        outline = GetOpenHatchOutline (coordinates);
        if (outline.GetSize () < 3) {
            return CreateFailedExecutionResult (APIERR_BADPARS, "The hatch outline must contain at least 3 coordinates, not counting a last one that repeats the first.");
        }
        const GS::Optional<GS::UniString> arcsError = CheckOutlineArcs (arcs, static_cast<Int32> (outline.GetSize ()));
        if (arcsError.HasValue ()) {
            return CreateFailedExecutionResult (APIERR_BADPARS, arcsError.Get ());
        }
        const GS::Optional<GS::UniString> holesError = ValidateHoles (holes);
        if (holesError.HasValue ()) {
            return CreateFailedExecutionResult (APIERR_BADPARS, holesError.Get ());
        }
    }

    writes.reset (new ElementWrites (element, "hatch"));
    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    const GS::Optional<GS::ObjectState> settingsError = ApplyHatchSettings (item, element, &mask);
    if (settingsError.HasValue ()) {
        return CreateFailedExecutionResult (settingsError.Get ());
    }

    // ACAPI_Element_Change may answer NoError on a hidden or locked layer and change nothing.
    GS::UniString layerReason;
    err = GetLayerChangeError (element.header.layer, layerReason);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "The hatch was not changed, because " + layerReason + ".");
    }

    API_ElementMemo memo = {};
    const GS::OnExit memoGuard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    UInt64 memoMask = 0;
    if (hasCoordinates) {
        if (!BuildHatchPolygonMemo (coordinates, arcs, holes, element.hatch.poly, memo)) {
            return CreateFailedExecutionResult (APIERR_MEMFULL, "Failed to allocate the polygon of the hatch.");
        }
        ACAPI_ELEMENT_MASK_SET (mask, API_HatchType, poly);
        memoMask = APIMemoMask_Polygon;
    }

    API_Element stored = writes->Original ();
    // The contour's line weight (#3693) is written first, on its own, and read back: when Archicad
    // does not keep it the item fails, naming it, and the hatch is put back as it was before anything
    // else of the item is written.
    {
        API_Element wanted = stored;
        API_Element fieldMask = {};
        ACAPI_ELEMENT_MASK_CLEAR (fieldMask);
        bool given = false;
        ApplyHatchContourPenWeight (item, wanted, fieldMask, given);
        if (given) {
            GSErrCode fieldErr = NoError;
            const GS::UniString notKept = ChangeFieldsAndReadBack (stored, wanted, fieldMask, HatchContourPenWeightNotKept, fieldErr);
            if (!notKept.IsEmpty ()) {
                return CreateFailedExecutionResult (fieldErr, "The hatch was not changed: " + notKept);
            }
            writes->Add (stored, wanted, fieldMask);
            err = ACAPI_Element_Get (&stored);
            if (err != NoError) {
                return CreateFailedExecutionResult (err, "Failed to read the hatch back after its contourPenWeight was changed.");
            }
            if (item.GetFieldCount () <= 2) {
                return CreateSuccessfulExecutionResult ();
            }
        }
    }

    // The keys written on their own, first, and read back (WriteFieldsFirstAndReadBack).
    {
        const GS::Optional<GS::ObjectState> fieldsError = WriteFieldsFirstAndReadBack (stored, "hatch", { API_HatchID },
            [&] (API_Element& wanted, API_Element& fieldMask) { return ApplyHatchFieldsWrittenFirst (item, wanted, fieldMask); },
            [&] (const API_Element& wanted, const API_Element& got, const API_Element&) { return HatchFieldsWrittenFirstNotKept (item, wanted, got); },
            *writes);
        if (fieldsError.HasValue ()) {
            return fieldsError.Get ();
        }
        const bool onlyFieldsWrittenFirst = writes->Any () && !item.Contains ("coordinates") &&
            static_cast<Int32> (item.GetFieldCount ()) <= 1 + (item.Contains ("areaTextLeaderPoints") ? 1 : 0) + (item.Contains ("areaTextContent") ? 1 : 0) + (item.Contains ("areaTextLayerId") ? 1 : 0);
        if (onlyFieldsWrittenFirst) {
            return CreateSuccessfulExecutionResult ();
        }
    }

    writes->TakeWrittenFields (element);
    writes->AddOther ();
    err = ACAPI_Element_Change (&element, &mask, memoMask != 0 ? &memo : nullptr, memoMask, true);
    if (err != NoError) {
        const GS::UniString refusal = DescribeElementEditRefusal (err, element.header);
        return CreateFailedExecutionResult (err, refusal.IsEmpty () ? GS::UniString ("Failed to modify the hatch.") : "Failed to modify the hatch, because " + refusal + ".");
    }

    // Read back, so a value Archicad did not take is reported instead of a success.
    API_Element changed = {};
    changed.header.guid = element.header.guid;
    err = ACAPI_Element_Get (&changed);
    if (err != NoError) {
        return CreateFailedExecutionResult (err, "Failed to read the hatch back after the change.");
    }
    const API_HatchType& given = element.hatch;
    const API_HatchType& kept = changed.hatch;
    GS::UniString notApplied;
    if (item.Contains ("contourPenIndex") && !IsSamePenWithoutOverride (kept.contPen, given.contPen)) {
        notApplied += " contourPenIndex";
    }
    if (item.Contains ("contourLineTypeId") && GetAttributeIndex (kept.ltypeInd) != GetAttributeIndex (given.ltypeInd)) {
        notApplied += " contourLineTypeId";
    }
    if (item.Contains ("fillPenIndex") &&
        (!IsSamePenWithoutOverride (kept.fillPen, given.fillPen) ||
         (!item.Contains ("foregroundColor") && (kept.hatchFlags & APIHatch_HasFgRGBColor) != 0))) {
        notApplied += " fillPenIndex";
    }
    if (item.Contains ("fillBackgroundPenIndex") &&
        (kept.fillBGPen != given.fillBGPen || (!item.Contains ("backgroundColor") && (kept.hatchFlags & APIHatch_HasBkgRGBColor) != 0))) {
        notApplied += " fillBackgroundPenIndex";
    }
    if (item.Contains ("foregroundColor") && ((kept.hatchFlags & APIHatch_HasFgRGBColor) == 0 || !IsSameColor (kept.foregroundRGB, given.foregroundRGB))) {
        notApplied += " foregroundColor";
    }
    if (item.Contains ("backgroundColor") && ((kept.hatchFlags & APIHatch_HasBkgRGBColor) == 0 || !IsSameColor (kept.backgroundRGB, given.backgroundRGB))) {
        notApplied += " backgroundColor";
    }
    if (item.Contains ("fillId") && (GetAttributeIndex (kept.fillInd) != GetAttributeIndex (given.fillInd) || kept.hatchType != given.hatchType)) {
        notApplied += " fillId";
    }
    if (item.Contains ("buildingMaterialId") && (GetAttributeIndex (kept.buildingMaterial) != GetAttributeIndex (given.buildingMaterial) || kept.hatchType != given.hatchType)) {
        notApplied += " buildingMaterialId";
    }
    // Archicad may store another negative value for "off" than the one given.
    if (item.Contains ("roomSpecial") && (given.roomSpecial < 0 ? kept.roomSpecial >= 0 : kept.roomSpecial != given.roomSpecial)) {
        notApplied += " roomSpecial";
    }
    if (item.Contains ("showArea") && kept.showArea != given.showArea) {
        notApplied += " showArea";
    }
    if (item.Contains ("areaTextPen") && kept.note.notePen != given.note.notePen) {
        notApplied += " areaTextPen";
    }
    if (item.Contains ("areaTextSize") && std::abs (kept.note.noteSize - given.note.noteSize) > 1e-6) {
        notApplied += " areaTextSize";
    }
    if (item.Contains ("areaTextLeaderLine") && kept.note.useLeaderLine != given.note.useLeaderLine) {
        notApplied += " areaTextLeaderLine";
    }
    if (item.Contains ("fillCategory") && kept.determination != given.determination) {
        notApplied += " fillCategory";
    }
    if (item.Contains ("fillOrientation") && HatchKeepsFillOrientation (kept)) {
        const API_HatchOrientation& givenOrientation = given.hatchOrientation;
        const API_HatchOrientation& keptOrientation = kept.hatchOrientation;
        const double tolerance = 1e-6;
        // A Global fill follows the project origin and axes, so only its type is compared; the origin
        // of a fill snapped to the project origin (GlobalOrigo) is not used, so it is not compared.
        const bool compareOrigin = (givenOrientation.flags & APIHatchOrinFlag_GlobalOrigo) == 0;
        if (keptOrientation.type != givenOrientation.type ||
            (givenOrientation.type != API_HatchGlobal && (
            (compareOrigin && std::abs (keptOrientation.origo.x - givenOrientation.origo.x) > tolerance) ||
            (compareOrigin && std::abs (keptOrientation.origo.y - givenOrientation.origo.y) > tolerance) ||
            std::abs (keptOrientation.matrix00 - givenOrientation.matrix00) > tolerance ||
            std::abs (keptOrientation.matrix10 - givenOrientation.matrix10) > tolerance ||
            std::abs (keptOrientation.matrix01 - givenOrientation.matrix01) > tolerance ||
            std::abs (keptOrientation.matrix11 - givenOrientation.matrix11) > tolerance))) {
            notApplied += " fillOrientation";
        }
    }
    if (hasCoordinates) {
        bool polygonKept = kept.poly.nSubPolys == given.poly.nSubPolys && kept.poly.nArcs == given.poly.nArcs;
        if (polygonKept) {
            const std::vector<PolygonData> polygons = GetPolygonsFromMemoCoords (changed.header.guid);
            polygonKept = !polygons.empty () && !polygons[0].coords.empty ();
            if (polygonKept) {
                API_Coord givenMin = Get2DCoordinateFromObjectState (outline[0]);
                API_Coord givenMax = givenMin;
                for (const GS::ObjectState& point : outline) {
                    const API_Coord c = Get2DCoordinateFromObjectState (point);
                    givenMin.x = GS::Min (givenMin.x, c.x);
                    givenMin.y = GS::Min (givenMin.y, c.y);
                    givenMax.x = GS::Max (givenMax.x, c.x);
                    givenMax.y = GS::Max (givenMax.y, c.y);
                }
                API_Coord keptMin = polygons[0].coords[0];
                API_Coord keptMax = keptMin;
                for (const API_Coord& c : polygons[0].coords) {
                    keptMin.x = GS::Min (keptMin.x, c.x);
                    keptMin.y = GS::Min (keptMin.y, c.y);
                    keptMax.x = GS::Max (keptMax.x, c.x);
                    keptMax.y = GS::Max (keptMax.y, c.y);
                }
                polygonKept = std::abs (keptMin.x - givenMin.x) < PolygonReadBackTolerance && std::abs (keptMin.y - givenMin.y) < PolygonReadBackTolerance &&
                              std::abs (keptMax.x - givenMax.x) < PolygonReadBackTolerance && std::abs (keptMax.y - givenMax.y) < PolygonReadBackTolerance;
            }
        }
        if (!polygonKept) {
            notApplied += " coordinates";
            if (hasArcs) {
                notApplied += " arcs";
            }
            if (hasHoles) {
                notApplied += " holes";
            }
        }
    }
    if (!notApplied.IsEmpty ()) {
        return CreateFailedExecutionResult (APIERR_REFUSEDPAR, "Archicad did not apply:" + notApplied + ".");
    }

    return CreateSuccessfulExecutionResult ();
}

GS::ObjectState ModifyHatchesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> itemsWithDetails;
    parameters.Get ("hatchesWithDetails", itemsWithDetails);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ElementChangeReporter changeReporter;
    changeReporter.AddElementIdsOf (itemsWithDetails);

    const GS::Optional<GS::ObjectState> databaseError = CallUndoableModifyInDatabase (parameters, "ModifyHatches", [&] () {
        for (const GS::ObjectState& item : itemsWithDetails) {
            // What the item wrote first is put back when it fails later (ElementWrites).
            std::unique_ptr<ElementWrites> writes;   // not std::optional: Archicad 25 and 26 build as C++14
            GS::ObjectState result = ModifyOneHatch (item, writes);
            if (writes != nullptr) {
                result = writes->PutBackIfFailed (result);
            }
            changeReporter.MarkChangedIfSucceeded (item, result);
            executionResults (result);
        }
    });
    if (databaseError.HasValue ()) {
        return databaseError.Get ();
    }

    changeReporter.Report ();

    return response;
}

CreateSplinesCommand::CreateSplinesCommand () :
    CreateElementsCommandBase ("CreateSplines", API_SplineID, "splinesData")
{
}

GS::Optional<GS::UniString> CreateSplinesCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
    "type": "object",
    "properties": {
        "splinesData": {
            "type": "array",
            "description": "Array of data to create Splines. Only auto-smoothed curves are supported (bezier handle positions are calculated automatically by Archicad from the point positions).",
            "items": {
                "type": "object",
                "description": "The parameters of the new Spline.",
                "properties": {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new spline. Splines have no Element ID in Archicad 29: Archicad refuses it with error -2130313103 (APIERR_BADELEMENTTYPE, element has no info string), and the item then answers with that error and creates no spline. Leave it out unless your Archicad version keeps it (GetDetailsOfElements returns it as id)."
                    },
                    "floorInd": {
                        "type": "number",
                        "description": "The identifier of the floor. Optional parameter, by default the current floor is used."
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "layerIndex": {
                        "type": "integer",
                        "description": "Layer attribute index to place the spline on. Optional parameter, by default the current layer is used."
                    },
                    "coordinates": {
                        "type": "array",
                        "description": "The 2D coordinates of the spline points. Do not repeat the first point at the end even for a closed spline.",
                        "items": {
                            "$ref": "#/Coordinate2D"
                        },
                        "minItems": 3
                    },
                    "closed": {
                        "type": "boolean",
                        "description": "Is this a closed curve? Optional, defaults to false."
                    },)") + LineArrowsSchemaProperties + LineFamilySettingsSchemaProperties + R"(
                },
                "additionalProperties": false,
                "required": [
                    "coordinates"
                ]
            }
        },
        "databaseId": {
            "$ref": "#/DatabaseId",
            "description": "Optional database to create the elements in, e.g. a worksheet, a detail or a layout (see GetDatabases, or the databaseId CreateWorksheets and CreateDetails return). The front window stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad 27 and later, and the front window is brought back. Without it the elements are created in the current database. If Archicad cannot switch to it, nothing is created and the call fails."
        }
    },
    "additionalProperties": false,
    "required": [
        "splinesData"
    ]
})";
}

GS::Optional<GS::ObjectState> CreateSplinesCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& /*stories*/, const GS::ObjectState& parameters) const
{
    parameters.Get ("floorInd", element.header.floorInd);

    Int32 layerIndex = 0;
    if (parameters.Get ("layerIndex", layerIndex) && layerIndex > 0) {
        element.header.layer = ACAPI_CreateAttributeIndex (layerIndex);
    }

    GS::Array<GS::ObjectState> coordinates;
    parameters.Get ("coordinates", coordinates);
    bool closed = false;
    if (parameters.Get ("closed", closed)) {
        element.spline.closed = closed;
    }
    element.spline.autoSmooth = true; // bezierDirs handle-editing not supported by this command

    const Int32 nPoints = (Int32) coordinates.GetSize ();
    memo.coords = reinterpret_cast<API_Coord**> (BMAllocateHandle (nPoints * sizeof (API_Coord), ALLOCATE_CLEAR, 0));
    if (memo.coords == nullptr) {
        return CreateErrorResponse (APIERR_MEMFULL, "Failed to allocate the points of the spline.");
    }
    for (Int32 i = 0; i < nPoints; ++i) {
        (*memo.coords)[i] = Get2DCoordinateFromObjectState (coordinates[i]);
    }

    const GS::Optional<GS::ObjectState> settingsError = SetLineFamilySettingsParameters (parameters, element.spline.linePen, element.spline.ltypeInd, element.spline.roomSeparator, element.spline.determination);
    if (settingsError.HasValue ()) {
        return settingsError;
    }

    return SetLineArrowsParameters (parameters, GetLineArrows (element.spline));
}

GSErrCode CreateSplinesCommand::AfterCreateWithReason (const API_Element& /*requestedElement*/, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const
{
    return ApplyLineCategoryAfterCreate (newElementGuid, parameters, failureReason);
}

GS::UniString CreateSplinesCommand::GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const
{
    return GetLineSettingsNotKept (requestedElement, newElementGuid, parameters);
}

// Shared schema builder for CreateObjects and CreateLamps.
//
// API_LampType is a typedef alias of API_ObjectType in APIdefs_Elements.h
// (verified across AC25..29), so the two commands differ only in name,
// elemTypeID, JSON array field name, and the singular noun / description
// used in the schema.
// The properties shared by CreateObjects/CreateLamps (on top of libraryPartName/coordinates) and
// ModifyObjects/ModifyLamps (all of these, nothing else) - kept as one string so the two schemas
// can't drift apart. lightColor/lightIsOn are only meaningful for Lamps, gated by `isLamp`.
static GS::UniString BuildObjectLampDetailFields (bool isLamp)
{
    GS::UniString fields = R"(
        "angle": { "type": "number" },
        "pen": { "type": "integer" },
        "lineTypeId": { "$ref": "#/AttributeId" },
        "surfaceId": { "$ref": "#/AttributeId", "description": "Material/Surface override (API_ObjectType.mat)." },
        "sectionFillId": { "$ref": "#/AttributeId" },
        "sectionFillPen": { "type": "integer", "minimum": 1, "maximum": 255, "description": "Foreground pen of the section fill." },
        "sectionFillBackgroundPen": { "type": "integer" },
        "sectionContourPen": { "type": "integer" },
        "useObjectPens": { "type": "boolean" },
        "useObjectLineTypes": { "type": "boolean" },
        "useObjectMaterials": { "type": "boolean" },
        "useObjectSectionAttributes": { "type": "boolean" },
        "reflected": { "type": "boolean" },
        "useFixSize": { "type": "boolean" },
        "fixPoint": { "type": "integer", "description": "0-based index of the hotspot to keep fixed (raw API_ObjectType.fixPoint value, not 1-based)." },
        "offset": { "$ref": "#/Coordinate2D", "description": "Offset of the symbol's origin from the insertion point. Reported accurately on Get, but confirmed live that Archicad silently discards this value through both Create and Modify (Get always reports the library part's own default hotspot offset regardless of what is sent) - same class of read-only-in-practice field as Morph's bodyType/edgeType." },
        "useFixedAngle": { "type": "boolean", "description": "Use a fixed rotation angle. Reported accurately on Get, but confirmed live that Archicad silently discards this value through both Create and Modify." },
        "isAutoOnStoryVisibility": { "type": "boolean" },
        "visibility": {
            "$ref": "#/StoryVisibility"
        },
        "linkToSettings": {
            "$ref": "#/LinkToSettings"
        })";
    if (isLamp) {
        fields += R"(,
        "lightColor": { "$ref": "#/ColorRGB", "description": "Reported accurately on Get, but confirmed live that Archicad silently discards this value through both Create and Modify (Get always reports the library part's own default light color). lightIsOn (the on/off state, as opposed to the color) does not have this problem." },
        "lightIsOn": { "type": "boolean" })";
    }
    return fields;
}

// API_LampType is a typedef alias of API_ObjectType in APIdefs_Elements.h (verified across
// AC25..29), so Object and Lamp share one schema shape beyond the element-type-specific
// description strings.
//
// Built via plain GS::UniString concatenation rather than a single GS::UniString::Printf call -
// confirmed live (crash dumps in APICommandBridge.dll, ACCESS_VIOLATION) that feeding the large
// BuildObjectLampDetailFields blob through Printf's %s reliably crashed Archicad at add-on
// registration time (RegisterCommand<T> calls GetInputParametersSchema() at startup); isolated by
// bisection to the SIZE of that single %s argument, not its content (a 1-line stand-in placeholder
// through the same Printf call never crashed). Root cause not confirmed further (suspected fixed-size
// internal buffer in GS::UniString::Printf/PrintfFwd's va_arg handling) - concatenating instead
// avoids the vararg path entirely for the large piece.


static GS::UniString BuildLibraryPartBasedSchema (const char* arrayFieldName,
                                                  const char* elementSingularName,
                                                  const char* libraryPartNameDescription,
                                                  bool isLamp)
{
    GS::UniString schema = GS::UniString::Printf (R"({
        "type": "object",
        "properties": {
            "%s": {
                "type": "array",
                "description": "Array of data to create %ss.",
                "items": {
                    "type": "object",
                    "description": "The parameters of the new %s.",
                    "properties": {
                        "libraryPartName": {
                            "type": "string",
                            "description" : "%s"
                        },
                        "coordinates": {
                            "$ref": "#/Coordinate3D",
                            "description": "The placement point, z absolute (the home story level plus the elevation). An elevation Archicad does not keep fails the item."
                        },
                        "dimensions": {
                            "$ref": "#/Dimensions3D"
                        },
                        )",
        arrayFieldName, elementSingularName, elementSingularName, libraryPartNameDescription);

    schema += BuildObjectLampDetailFields (isLamp);

    schema += GS::UniString::Printf (R"(,
                        "floorIndex": {
                            "type": "integer",
                            "description": "Optional floor index. If omitted, derived from the coordinate's z value."
                        },
                        "favoriteName": {
                            "type": "string",
                            "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                        },
                        "id": {
                            "type": "string",
                            "description": "Optional Element ID of the new element (the ID field of the Settings dialog, shown in schedules and labels; the same string GetDetailsOfElements returns as id). When omitted the element gets the next automatic ID of its tool."
                        },
                        "parameters": {
                            "type": "array",
                            "description": "Optional GDL parameters to set by name, after dimensions. The value is a number, a boolean or a string; array parameters are not supported. A or B also set the size. An unknown name or a value of the wrong type fails the item, and nothing is created for it.",
                            "items": {"$ref": "#/ElementGDLParameterData"}
                        },
                        "drawIndex": {
                            "$ref": "#/NewElementDrawIndex"
                        },
                        "layerIndex": {
                            "type": "integer",
                            "minimum": 1,
                            "description": "Optional layer attribute index to place the new element on. It must be an existing, unlocked layer. When omitted the element gets the layer of the favorite or of the tool defaults."
                        }
                    },
                    "additionalProperties": false,
                    "required" : [
                        "libraryPartName",
                        "coordinates"
                    ]
                }
            },
            "databaseId": {
                "$ref": "#/DatabaseId",
                "description": "Optional database to place the elements in, e.g. a worksheet or a detail (see GetDatabases, or the databaseId CreateWorksheets and CreateDetails return), for a legend of symbols. The front window stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad 27 and later, and the front window is brought back. Without it the elements are placed in the current database, or on the floor plan when the current database is a section, an elevation, an interior elevation or a 3D Document. If Archicad cannot switch to it, nothing is created and the call fails."
            }
        },
        "additionalProperties": false,
        "required": [
            "%s"
        ]
    })", arrayFieldName);

    return schema;
}

CreateObjectsCommand::CreateObjectsCommand () :
    CreateElementsCommandBase ("CreateObjects", API_ObjectID, "objectsData")
{
}

GS::Optional<GS::UniString> CreateObjectsCommand::GetInputParametersSchema () const
{
    return BuildLibraryPartBasedSchema ("objectsData", "Object",
                                        "The name of the library part to use.", false);
}

constexpr const char* ParameterValueFieldName = "value";

static void SetParamValueInteger (API_AddParType&        addPar,
					              const GS::ObjectState& parameterDetails)
{
	Int32 value = 0;
	parameterDetails.Get (ParameterValueFieldName, value);
	addPar.value.real = value;
}

static void SetParamValueDouble (API_AddParType&        addPar,
					             const GS::ObjectState&	parameterDetails)
{
	double value = 0.0;
	parameterDetails.Get (ParameterValueFieldName, value);
	addPar.value.real = value;
}

static void SetParamValueOnOff (API_AddParType&         addPar,
				                const GS::ObjectState&	parameterDetails)
{
	GS::String value;
	parameterDetails.Get (ParameterValueFieldName, value);
	addPar.value.real = (value == "Off" ? 0 : 1);
}

static void SetParamValueBool (API_AddParType&        addPar,
				               const GS::ObjectState& parameterDetails)
{
	bool value = false;
	parameterDetails.Get (ParameterValueFieldName, value);
	addPar.value.real = (value ? 0 : 1);
}

static void SetParamValueString (API_AddParType&        addPar,
					             const GS::ObjectState&	parameterDetails)
{
	GS::UniString value;
	parameterDetails.Get (ParameterValueFieldName, value);

	GS::ucscpy (addPar.value.uStr, value.ToUStr (0, GS::Min(value.GetLength (), (USize)API_UAddParStrLen - 1)).Get ());
}

static void ChangeParams (API_AddParType**& params, const GS::HashTable<GS::String, GS::ObjectState>& changeParamsDictionary)
{
	const GSSize nParams = BMGetHandleSize ((GSHandle) params) / sizeof (API_AddParType);
	for (GSIndex ii = 0; ii < nParams; ++ii) {
		API_AddParType& actParam = (*params)[ii];

		// Keys in upper case: GDL matches names without case, and a part's own parameter list
		// may spell them in lower case (Bed Double 01 has zzyzx). Parameter names are ASCII; the
		// standard library is used because GS::UniString renamed its case functions in Archicad 30.
		std::string upperName (actParam.name);
		std::transform (upperName.begin (), upperName.end (), upperName.begin (),
						[] (unsigned char c) { return static_cast<char> (std::toupper (c)); });
		const auto* value = changeParamsDictionary.GetPtr (GS::String (upperName.c_str ()));
		if (value == nullptr)
			continue;

		switch (actParam.typeID) {
			case APIParT_Integer:
			case APIParT_PenCol:			SetParamValueInteger (actParam, *value); break;
			case APIParT_ColRGB:
			case APIParT_Intens:
			case APIParT_Length:
			case APIParT_RealNum:
			case APIParT_Angle:				SetParamValueDouble (actParam, *value);	 break;
			case APIParT_LightSw:			SetParamValueOnOff (actParam, *value); 	 break;
			case APIParT_Boolean: 			SetParamValueBool (actParam, *value);	 break;
			case APIParT_LineTyp:
			case APIParT_Mater:
			case APIParT_FillPat:
			case APIParT_BuildingMaterial:
			case APIParT_Profile: 			SetParamValueInteger (actParam, *value); break;
			case APIParT_CString:
			case APIParT_Title: 			SetParamValueString (actParam, *value);	 break;
			default:
			case APIParT_Dictionary:
				// Not supported by the Archicad API yet
				break;
		}
	}
}

// Resolves 'libraryPartName' to element.object.libInd - Create only. Modify doesn't support
// swapping an existing instance's library part, only patching its placement/attribute fields.
static GS::Optional<GS::ObjectState> ResolveLibraryPartName (API_Element& element, const GS::ObjectState& parameters)
{
    GS::UniString uName;
    parameters.Get ("libraryPartName", uName);

    API_LibPart libPart = {};
    const USize maxNameLength = sizeof (libPart.docu_UName) / sizeof (libPart.docu_UName[0]) - 1;
    GS::ucscpy (libPart.docu_UName, uName.ToUStr (0, GS::Min (uName.GetLength (), maxNameLength)).Get ());

    GSErrCode err = ACAPI_LibraryPart_Search (&libPart, false, true);
    delete libPart.location;

    if (err != NoError) {
        return CreateErrorResponse (err, GS::UniString::Printf ("Not found library part with name '%T'", uName.ToPrintf ()));
    }

    element.object.libInd = libPart.index;
    return {};
}

static bool ResolveAttributeIndex (const GS::ObjectState& attributeId, API_AttrTypeID attributeType, API_AttributeIndex& attributeIndex)
{
    API_Attribute attribute = {};
    attribute.header.typeID = attributeType;
    attribute.header.guid = GetGuidFromObjectState (attributeId);
    if (attribute.header.guid == APINULLGuid) {
        return false;
    }

    if (ACAPI_Attribute_Get (&attribute) != NoError) {
        return false;
    }
    DisposeAttribute (attribute);

    attributeIndex = attribute.header.index;
    return true;
}

// Applies every optional API_ObjectType field beyond the library part itself - coordinates,
// dimensions, angle, pen/line type/surface/section attributes, fixed-size/angle behavior,
// per-story visibility, link-to-story, and (Lamp only) light color/on-off - shared by
// CreateObjects/CreateLamps (mask == nullptr, a freshly-defaulted element needs no mask) and
// ModifyObjects/ModifyLamps (mask != nullptr, every touched field also needs its
// ACAPI_ELEMENT_MASK_SET bit). element.object/.lamp alias the same union storage (API_LampType is
// a typedef of API_ObjectType across the AC25..29 SDKs we target), so writing through
// element.object.* is correct for both API_ObjectID and API_LampID.
static GS::Optional<GS::ObjectState> ApplyObjectLampDetails (
    API_Element& element, API_ElementMemo& memo, API_Element* mask,
    const Stories& stories, const GS::ObjectState& parameters)
{
    // origin is the placement as GetDetailsOfElements reads it (only in ModifyObjects and ModifyLamps),
    // so an element read can be sent back; coordinates wins when both are given.
    GS::ObjectState coordinates;
    if (parameters.Get ("coordinates", coordinates) || parameters.Get ("origin", coordinates)) {
        const API_Coord3D apiCoordinate = Get3DCoordinateFromObjectState (coordinates);

        element.object.pos.x = apiCoordinate.x;
        element.object.pos.y = apiCoordinate.y;

        const auto floorIndexAndOffset = ResolveFloorIndexAndOffset (parameters, "floorIndex", apiCoordinate.z, stories);
        element.header.floorInd = floorIndexAndOffset.first;
        element.object.level = floorIndexAndOffset.second;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_Elem_Head, floorInd);
            ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, pos);
            ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, level);
        }
    }

    GS::ObjectState dimensions;
    if (parameters.Get ("dimensions", dimensions)) {
        const API_Coord3D dims = Get3DCoordinateFromObjectState (dimensions);

        // xRatio/yRatio hold the size itself only with useXYFixSize on; otherwise they hold the size
        // divided by the library part's own A/B (as documented), so convert for the flag the element
        // ends up with.
        bool useFixSize = element.object.useXYFixSize;
        parameters.Get ("useFixSize", useFixSize);
        double libraryPartA = 1.0;
        double libraryPartB = 1.0;
        if (!useFixSize) {
            const GSErrCode err = GetLibraryPartOwnSize (element.object.libInd, libraryPartA, libraryPartB);
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to read the library part's own A and B, which 'dimensions' are converted with.");
            }
        }
        element.object.xRatio = dims.x / libraryPartA;
        element.object.yRatio = dims.y / libraryPartB;
        // A and B in the parameter memo have to agree with xRatio/yRatio: Archicad reconciles the two
        // on a change, and after CreateObjects the memo would keep the Object tool default's A and B,
        // which a later ModifyObjects (even one changing only the angle) then applied.
        ChangeParams (memo.params, {
            {"A", GS::ObjectState (ParameterValueFieldName, dims.x)},
            {"B", GS::ObjectState (ParameterValueFieldName, dims.y)},
            {"ZZYZX", GS::ObjectState (ParameterValueFieldName, dims.z)}
        });
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, xRatio);
            ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, yRatio);
        }
    }

    double angle = 0.0;
    if (parameters.Get ("angle", angle)) {
        element.object.angle = angle;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, angle);
    }

    Int32 penValue = 0;
    if (parameters.Get ("pen", penValue)) {
        element.object.pen = (short) penValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, pen);
    }

    const GS::ObjectState* lineTypeIdOS = parameters.Get ("lineTypeId");
    if (lineTypeIdOS != nullptr) {
        API_AttributeIndex idx = APIInvalidAttributeIndex;
        if (!ResolveAttributeIndex (*lineTypeIdOS, API_LinetypeID, idx)) {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid 'lineTypeId' line type reference.");
        }
        element.object.ltypeInd = idx;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, ltypeInd);
    }

    const GS::ObjectState* surfaceIdOS = parameters.Get ("surfaceId");
    if (surfaceIdOS != nullptr) {
        API_AttributeIndex idx = APIInvalidAttributeIndex;
        if (!ResolveAttributeIndex (*surfaceIdOS, API_MaterialID, idx)) {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid 'surfaceId' surface reference.");
        }
        element.object.mat = idx;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, mat);
    }

    const GS::ObjectState* sectionFillIdOS = parameters.Get ("sectionFillId");
    if (sectionFillIdOS != nullptr) {
        API_AttributeIndex idx = APIInvalidAttributeIndex;
        if (!ResolveAttributeIndex (*sectionFillIdOS, API_FilltypeID, idx)) {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid 'sectionFillId' fill reference.");
        }
        element.object.sectFill = idx;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, sectFill);
    }

    Int32 shortValue = 0;
    if (parameters.Get ("sectionFillPen", shortValue)) {
        element.object.sectFillPen = (short) shortValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, sectFillPen);
    }
    if (parameters.Get ("sectionFillBackgroundPen", shortValue)) {
        element.object.sectBGPen = (short) shortValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, sectBGPen);
    }
    if (parameters.Get ("sectionContourPen", shortValue)) {
        element.object.sectContPen = (short) shortValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, sectContPen);
    }

    bool boolValue = false;
    if (parameters.Get ("useObjectPens", boolValue)) {
        element.object.useObjPens = boolValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, useObjPens);
    }
    if (parameters.Get ("useObjectLineTypes", boolValue)) {
        element.object.useObjLtypes = boolValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, useObjLtypes);
    }
    if (parameters.Get ("useObjectMaterials", boolValue)) {
        element.object.useObjMaterials = boolValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, useObjMaterials);
    }
    if (parameters.Get ("useObjectSectionAttributes", boolValue)) {
        element.object.useObjSectAttrs = boolValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, useObjSectAttrs);
    }
    if (parameters.Get ("reflected", boolValue)) {
        element.object.reflected = boolValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, reflected);
    }
    if (parameters.Get ("useFixSize", boolValue)) {
        element.object.useXYFixSize = boolValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, useXYFixSize);
    }

    Int32 fixPointValue = 0;
    if (parameters.Get ("fixPoint", fixPointValue)) {
        element.object.fixPoint = (short) fixPointValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, fixPoint);
    }

    const GS::ObjectState* offsetOS = parameters.Get ("offset");
    if (offsetOS != nullptr) {
        element.object.offset = Get2DCoordinateFromObjectState (*offsetOS);
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, offset);
    }

    if (parameters.Get ("useFixedAngle", boolValue)) {
        element.object.fixedAngle = boolValue ? 1 : 0;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, fixedAngle);
    }
    if (parameters.Get ("isAutoOnStoryVisibility", boolValue)) {
        element.object.isAutoOnStoryVisibility = boolValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, isAutoOnStoryVisibility);
    }

    GS::ObjectState colorOS;
    if (parameters.Get ("lightColor", colorOS)) {
        element.object.lightColor = GetColorFromObjectState (colorOS);
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, lightColor);
    }
    if (parameters.Get ("lightIsOn", boolValue)) {
        element.object.lightIsOn = boolValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, lightIsOn);
    }

    const GS::ObjectState* visibilityOS = parameters.Get ("visibility");
    if (visibilityOS != nullptr) {
        API_StoryVisibility vis = element.object.visibility;
        visibilityOS->Get ("showOnHome", vis.showOnHome);
        visibilityOS->Get ("showAllAbove", vis.showAllAbove);
        visibilityOS->Get ("showAllBelow", vis.showAllBelow);
        Int32 relAbove = vis.showRelAbove;
        Int32 relBelow = vis.showRelBelow;
        if (visibilityOS->Get ("showRelAbove", relAbove)) {
            vis.showRelAbove = (short) relAbove;
        }
        if (visibilityOS->Get ("showRelBelow", relBelow)) {
            vis.showRelBelow = (short) relBelow;
        }
        element.object.visibility = vis;
        if (mask != nullptr) {
            // ACAPI_ELEMENT_MASK_SET marks only the first byte of the member it names, so masking
            // 'visibility' as a whole marked only showOnHome, and ModifyObjects/ModifyLamps reported
            // success while Archicad kept the other fields (#2821). Mark each field, as the shell and
            // mesh paths do.
            ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, visibility.showOnHome);
            ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, visibility.showAllAbove);
            ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, visibility.showAllBelow);
            ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, visibility.showRelAbove);
            ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, visibility.showRelBelow);
        }
    }

    const GS::ObjectState* linkOS = parameters.Get ("linkToSettings");
    if (linkOS != nullptr) {
        API_LinkToSettings link = element.object.linkToSettings;
        Int32 homeDiff = link.homeStoryDifference;
        if (linkOS->Get ("homeStoryDifference", homeDiff)) {
            link.homeStoryDifference = (short) homeDiff;
        }
        linkOS->Get ("newCreationMode", link.newCreationMode);
        element.object.linkToSettings = link;
        if (mask != nullptr) {
            // Each field, for the same reason as visibility above.
            ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, linkToSettings.homeStoryDifference);
            ACAPI_ELEMENT_MASK_SET (*mask, API_ObjectType, linkToSettings.newCreationMode);
        }
    }

    return {};
}

// The elevation of an object or lamp, z absolute as 'coordinates' and 'origin' give it. Archicad 29
// (AUT 3200, library part Regal) kept 'level' at 0 through ACAPI_Element_Create and ACAPI_Element_Change
// alike, while answering NoError, and a move with a z (MoveElements) did change it (#3415). So after the
// create or change the element is read back, a wrong elevation is corrected by dragging the element
// vertically by the difference, as MoveElements does, and read back again: an elevation Archicad still
// did not keep fails the item instead of answering success. Elements outside the floor plan database
// (a legend of symbols on a worksheet) have no story to stand on and are left as they are.
static GSErrCode KeepObjectLampElevation (const API_Guid& elemGuid, const GS::ObjectState& parameters, GS::UniString& failureReason)
{
    GS::ObjectState coordinates;
    if (!parameters.Get ("coordinates", coordinates) && !parameters.Get ("origin", coordinates)) {
        return NoError;
    }
    const double requestedZ = Get3DCoordinateFromObjectState (coordinates).z;

    if (!IsElementInFloorPlanDatabase (elemGuid)) {
        return NoError;
    }

    const Stories stories = GetStories ();
    const auto readElevation = [&] (double& z) -> GSErrCode {
        API_Element element = {};
        element.header.guid = elemGuid;
        const GSErrCode err = ACAPI_Element_Get (&element);
        if (err == NoError) {
            z = GetZPos (element.header.floorInd, element.object.level, stories);
        }
        return err;
    };
    const double tolerance = 0.0001;

    double actualZ = 0.0;
    GSErrCode err = readElevation (actualZ);
    if (err != NoError) {
        failureReason = "the element could not be read back to check its elevation";
        return err;
    }
    if (std::abs (actualZ - requestedZ) < tolerance) {
        return NoError;
    }

    API_Vector3D moveVector = {};
    moveVector.z = requestedZ - actualZ;
    err = MoveElement (elemGuid, moveVector, false);
    if (err == NoError) {
        err = readElevation (actualZ);
    }
    if (err != NoError || std::abs (actualZ - requestedZ) >= tolerance) {
        failureReason = GS::UniString::Printf ("Archicad did not keep the elevation: z is %.4f instead of the %.4f given", actualZ, requestedZ);
        return err != NoError ? err : APIERR_GENERAL;
    }
    return NoError;
}

// parameters and layerIndex, which only creation takes. A parameter that cannot be set fails the
// item: the response has no room for warnings, and a value quietly left out is worse than an error.
static GS::Optional<GS::ObjectState> ApplyCreationOnlyFields (API_Element& element, API_ElementMemo& memo, const GS::ObjectState& parameters)
{
    GS::Array<GS::ObjectState> gdlParameters;
    if (parameters.Get ("parameters", gdlParameters)) {
        GS::Array<GS::UniString> warnings;
        bool sizeChanged = false;
        for (const GS::ObjectState& p : gdlParameters) {
            GS::UniString name;
            p.Get ("name", name);
            if (ApplyParameter (memo.params, p, warnings) &&
                (CHEqualCStringsInsensitive (name.ToCStr (), "A") || CHEqualCStringsInsensitive (name.ToCStr (), "B"))) {
                sizeChanged = true;
            }
        }
        if (!warnings.IsEmpty ()) {
            GS::UniString message ("Failed to set the GDL parameters: ");
            for (UIndex ii = 0; ii < warnings.GetSize (); ++ii) {
                message += (ii > 0 ? "; " : "") + warnings[ii];
            }
            return CreateErrorResponse (APIERR_BADPARS, message + ".");
        }
        // As for dimensions: xRatio/yRatio have to agree with A and B in the memo.
        if (sizeChanged) {
            double libraryPartA = 1.0;
            double libraryPartB = 1.0;
            if (!element.object.useXYFixSize) {
                const GSErrCode err = GetLibraryPartOwnSize (element.object.libInd, libraryPartA, libraryPartB);
                if (err != NoError) {
                    return CreateErrorResponse (err, "Failed to read the library part's own A and B, which A and B in 'parameters' are converted with.");
                }
            }
            double a = 0.0;
            double b = 0.0;
            if (GetNumericParameter (memo.params, "A", a)) {
                element.object.xRatio = a / libraryPartA;
            }
            if (GetNumericParameter (memo.params, "B", b)) {
                element.object.yRatio = b / libraryPartB;
            }
        }
    }

    return ApplyLayerIndexFromParameters (parameters, element);
}

// The create path shared by CreateObjects and CreateLamps. The element and memo arrive as the tool
// defaults (or a favorite applied to them), so when libraryPartName names another part they still
// hold the size and parameter values of the part the defaults hold, which Archicad keeps on create
// wherever the names agree (live 21.10.2026: a Bed Double 01 came out 5.4 m wide and 0.2 m high,
// the Object tool's leftovers). The part's own defaults are loaded then, as the Object Settings
// dialog does when another part is picked; the same part keeps the settings it has.
static GS::Optional<GS::ObjectState> PrepareLibraryPartElement (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters)
{
    const Int32 defaultsLibInd = element.object.libInd;
    auto err = ResolveLibraryPartName (element, parameters);
    if (err.HasValue ()) {
        return err;
    }
    if (element.object.libInd != defaultsLibInd) {
        // The part's own size goes into xRatio/yRatio as the size itself or as a ratio of 1,
        // depending on useXYFixSize, so take the flag the element ends up with.
        bool useFixSize = element.object.useXYFixSize;
        parameters.Get ("useFixSize", useFixSize);
        element.object.useXYFixSize = useFixSize;
        const GSErrCode loadErr = LoadLibraryPartDefaults (element, memo);
        if (loadErr != NoError) {
            return CreateErrorResponse (loadErr, "Failed to read the default parameters of the library part.");
        }
    }
    auto detailsErr = ApplyObjectLampDetails (element, memo, nullptr, stories, parameters);
    if (detailsErr.HasValue ()) {
        return detailsErr;
    }
    return ApplyCreationOnlyFields (element, memo, parameters);
}

GS::Optional<GS::ObjectState> CreateObjectsCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const
{
    return PrepareLibraryPartElement (element, memo, stories, parameters);
}

GSErrCode CreateObjectsCommand::AfterCreateWithReason (const API_Element& /*requestedElement*/, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const
{
    return KeepObjectLampElevation (newElementGuid, parameters, failureReason);
}

// CreateLamps — parallel to CreateObjects but for AC subtype Lamp.
// Without this command, lamp libparts cannot be placed via Tapir —
// CreateObjects rejects them with APIERR_NOTSUPPORTED. The schema and
// placement logic are shared via BuildLibraryPartBasedSchema and
// ApplyObjectLampDetails above.
CreateLampsCommand::CreateLampsCommand () :
    CreateElementsCommandBase ("CreateLamps", API_LampID, "lampsData")
{
}

GS::Optional<GS::UniString> CreateLampsCommand::GetInputParametersSchema () const
{
    return BuildLibraryPartBasedSchema ("lampsData", "Lamp",
                                        "The name of the lamp library part to use.", true);
}

GS::Optional<GS::ObjectState> CreateLampsCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const
{
    return PrepareLibraryPartElement (element, memo, stories, parameters);
}

GSErrCode CreateLampsCommand::AfterCreateWithReason (const API_Element& /*requestedElement*/, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const
{
    return KeepObjectLampElevation (newElementGuid, parameters, failureReason);
}

// Shared Modify schema builder for ModifyObjects/ModifyLamps, mirroring
// BuildLibraryPartBasedSchema's Create-side counterpart - same field list via
// BuildObjectLampDetailFields, minus libraryPartName/coordinates being required (Modify only
// patches the fields actually given).
// Built via concatenation, not a single Printf %s - see BuildLibraryPartBasedSchema's comment for
// why (confirmed live crash feeding the large BuildObjectLampDetailFields blob through Printf).
static GS::UniString BuildLibraryPartBasedModifySchema (const char* arrayFieldName, bool isLamp)
{
    GS::UniString schema = GS::UniString::Printf (R"({
        "type": "object",
        "properties": {
            "%s": {
                "type": "array",
                "description": "Array of elements to modify, with the fields to change. Only provided fields are changed; omitted fields are left as-is. The element is read back: a field of 'visibility' or 'isAutoOnStoryVisibility' given that Archicad did not keep makes the item's result fail and is named in it with the value read back (e.g. 'showAllBelow' true with 'showAllAbove' false, #3417); the other details given are applied.",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": {
                            "$ref": "#/ElementId"
                        },
                        "coordinates": {
                            "$ref": "#/Coordinate3D",
                            "description": "The new placement point, z absolute (the home story level plus the elevation). An elevation Archicad does not keep fails the item."
                        },
                        "origin": {
                            "$ref": "#/Coordinate3D",
                            "description": "The new placement as GetDetailsOfElements reads it (origin, z absolute), the same as coordinates, so an element read can be sent back. Ignored when coordinates is given."
                        },
                        "dimensions": {
                            "$ref": "#/Dimensions3D"
                        },
                        )",
        arrayFieldName);

    schema += BuildObjectLampDetailFields (isLamp);

    schema += GS::UniString::Printf (R"(
                    },
                    "additionalProperties": false,
                    "required" : [
                        "elementId"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "%s"
        ]
    })", arrayFieldName);

    return schema;
}

// Reads an Object or Lamp back after ModifyObjects or ModifyLamps changed it, and names each field
// of 'visibility' (and 'isAutoOnStoryVisibility') given in item that Archicad did not keep, with the
// value read back. Archicad 29 answered NoError to showAllBelow true with showAllAbove false and
// stored showAllAbove true (#3417), so the item reported success for a state it does not have.
// before is the visibility the element had, for the fields of 'visibility' item leaves out.
static GS::Optional<GS::UniString> GetUnappliedObjectLampVisibility (const API_Guid& guid, const GS::ObjectState& item, const API_StoryVisibility& before)
{
    const GS::ObjectState* visibilityOS = item.Get ("visibility");
    if (visibilityOS == nullptr && !item.Contains ("isAutoOnStoryVisibility")) {
        return {};
    }

    API_Element readBack = {};
    readBack.header.guid = guid;
    if (ACAPI_Element_Get (&readBack) != NoError) {
        return GS::UniString ("Modified the element, but failed to read it back to check 'visibility'.");
    }

    GS::UniString list;
    const auto add = [&list] (const GS::UniString& field, bool value) {
        list += (list.IsEmpty () ? "" : ", ") + field + " (read back " + (value ? "true" : "false") + ")";
    };
    const auto addNumber = [&list] (const GS::UniString& field, short value) {
        list += (list.IsEmpty () ? "" : ", ") + field + GS::UniString::Printf (" (read back %d)", (int) value);
    };

    bool isAutoOnStoryVisibility = false;
    if (item.Get ("isAutoOnStoryVisibility", isAutoOnStoryVisibility) && readBack.object.isAutoOnStoryVisibility != isAutoOnStoryVisibility) {
        add ("isAutoOnStoryVisibility", readBack.object.isAutoOnStoryVisibility);
    }
    if (visibilityOS != nullptr) {
        const API_StoryVisibility& actual = readBack.object.visibility;
        struct Flag { const char* name; bool value; };
        const Flag flags[] = {
            { "showOnHome", actual.showOnHome },
            { "showAllAbove", actual.showAllAbove },
            { "showAllBelow", actual.showAllBelow }
        };
        for (const Flag& flag : flags) {
            bool requested = false;
            if (visibilityOS->Get (flag.name, requested) && requested != flag.value) {
                add (GS::UniString ("visibility.") + flag.name, flag.value);
            }
        }
        struct Count { const char* name; short value; };
        const Count counts[] = {
            { "showRelAbove", actual.showRelAbove },
            { "showRelBelow", actual.showRelBelow }
        };
        for (const Count& count : counts) {
            Int32 requested = 0;
            if (visibilityOS->Get (count.name, requested) && (short) requested != count.value) {
                addNumber (GS::UniString ("visibility.") + count.name, count.value);
            }
        }
    }
    if (list.IsEmpty ()) {
        return {};
    }

    GS::UniString message = GS::UniString ("Archicad did not apply ") + list + ".";
    if (visibilityOS != nullptr) {
        // Archicad refuses all stories below without all stories above in two ways: Archicad 30 INT
        // read back both false, Archicad 28 GER and 29 AUT both true (#3417, #4403), so the list above names
        // showAllBelow in some versions and showAllAbove in others. Name the combination asked for.
        bool requestedAbove = before.showAllAbove;
        bool requestedBelow = before.showAllBelow;
        visibilityOS->Get ("showAllAbove", requestedAbove);
        visibilityOS->Get ("showAllBelow", requestedBelow);
        const API_StoryVisibility& actual = readBack.object.visibility;
        if (requestedBelow && !requestedAbove && !(actual.showAllBelow && !actual.showAllAbove)) {
            message += " Archicad does not keep visibility.showAllBelow true with visibility.showAllAbove false on an Object or Lamp: show it on all stories above and below, or on a number of stories below (showRelBelow).";
        }
    }
    if (readBack.object.isAutoOnStoryVisibility) {
        message += " The automatic story visibility (isAutoOnStoryVisibility) is on, so Archicad computes the visibility from the element's vertical extent.";
    }
    return message + " The other details given were applied.";
}

// The story visibility once more, in a change of its own without the parameter memo: written together
// with the memo (APIMemoMask_AddPars), Archicad 30 kept no relative stories (showRelAbove/showRelBelow)
// on an Object or Lamp, while the same fields written alone were kept (SetElementFields, #2821).
// The visibility given in item over the one the element has, or, without item, the visibility given.
static GSErrCode WriteObjectLampVisibilityWithoutMemo (const API_Guid& guid, const GS::ObjectState* item, const API_StoryVisibility* exact = nullptr)
{
    const GS::ObjectState* visibilityOS = item != nullptr ? item->Get ("visibility") : nullptr;
    if (visibilityOS == nullptr && exact == nullptr) {
        return APIERR_BADPARS;
    }
    API_Element element = {};
    element.header.guid = guid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return err;
    }
    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    API_StoryVisibility& vis = element.object.visibility;
    if (exact != nullptr) {
        vis = *exact;
    } else {
        visibilityOS->Get ("showOnHome", vis.showOnHome);
        visibilityOS->Get ("showAllAbove", vis.showAllAbove);
        visibilityOS->Get ("showAllBelow", vis.showAllBelow);
        Int32 relative = 0;
        if (visibilityOS->Get ("showRelAbove", relative)) {
            vis.showRelAbove = (short) relative;
        }
        if (visibilityOS->Get ("showRelBelow", relative)) {
            vis.showRelBelow = (short) relative;
        }
    }
    ACAPI_ELEMENT_MASK_SET (mask, API_ObjectType, visibility.showOnHome);
    ACAPI_ELEMENT_MASK_SET (mask, API_ObjectType, visibility.showAllAbove);
    ACAPI_ELEMENT_MASK_SET (mask, API_ObjectType, visibility.showAllBelow);
    ACAPI_ELEMENT_MASK_SET (mask, API_ObjectType, visibility.showRelAbove);
    ACAPI_ELEMENT_MASK_SET (mask, API_ObjectType, visibility.showRelBelow);
    return ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
}

static GS::ObjectState ExecuteModifyObjectOrLamp (const GS::ObjectState& parameters, const char* arrayFieldName, API_ElemTypeID elemTypeID, const char* undoableCommandName)
{
    GS::Array<GS::ObjectState> itemsWithDetails;
    parameters.Get (arrayFieldName, itemsWithDetails);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    const Stories stories = GetStories ();

    ElementChangeReporter changeReporter;
    changeReporter.AddElementIdsOf (itemsWithDetails);

    CallUndoableCommand (undoableCommandName,[&] () -> GSErrCode {
        for (const GS::ObjectState& item : itemsWithDetails) {
            const GS::ObjectState* elementId = item.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            API_Element element = {};
            element.header.guid = GetGuidFromObjectState (*elementId);
            GSErrCode err = ACAPI_Element_Get (&element);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to find the element"));
                continue;
            }

            if (GetElemTypeId (element.header) != elemTypeID) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "Element is not of the expected type."));
                continue;
            }
            const API_StoryVisibility oldVisibility = element.object.visibility;

            API_Element mask = {};
            ACAPI_ELEMENT_MASK_CLEAR (mask);

            API_ElementMemo memo = {};
            const GS::OnExit memoGuard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
            // The change below writes the parameter memo back (APIMemoMask_AddPars), so a memo that
            // could not be read must not be written.
            err = ACAPI_Element_GetMemo (element.header.guid, &memo, APIMemoMask_AddPars);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to read the parameters of the element."));
                continue;
            }

            auto applyErr = ApplyObjectLampDetails (element, memo, &mask, stories, item);
            if (applyErr.HasValue ()) {
                executionResults (CreateFailedExecutionResult (*applyErr));
                continue;
            }

            err = ACAPI_Element_Change (&element, &mask, &memo, APIMemoMask_AddPars, true);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, AddElementEditRefusal ("Failed to modify element.", err, element.header)));
                continue;
            }
            changeReporter.MarkChanged (element.header.guid);

            GS::UniString elevationFailure;
            err = KeepObjectLampElevation (element.header.guid, item, elevationFailure);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, elevationFailure + ". The other given fields were changed."));
                continue;
            }
            GS::Optional<GS::UniString> unappliedVisibility = GetUnappliedObjectLampVisibility (element.header.guid, item, oldVisibility);
            const GS::Optional<GS::UniString> firstUnapplied = unappliedVisibility;
            if (unappliedVisibility.HasValue () && WriteObjectLampVisibilityWithoutMemo (element.header.guid, &item) == NoError) {
                unappliedVisibility = GetUnappliedObjectLampVisibility (element.header.guid, item, oldVisibility);
            }
            if (unappliedVisibility.HasValue ()) {
                // What the first write left, as the second one may have changed other fields Archicad couples
                // (showAllBelow alone sets showAllAbove too).
                unappliedVisibility = firstUnapplied;
                // A refused visibility leaves the element as it was: the visibility it had is written back
                // and read back before the answer says so.
                API_Element after = {};
                after.header.guid = element.header.guid;
                const bool putBack = WriteObjectLampVisibilityWithoutMemo (element.header.guid, nullptr, &oldVisibility) == NoError &&
                    ACAPI_Element_Get (&after) == NoError &&
                    after.object.visibility.showOnHome == oldVisibility.showOnHome &&
                    after.object.visibility.showAllAbove == oldVisibility.showAllAbove &&
                    after.object.visibility.showAllBelow == oldVisibility.showAllBelow &&
                    after.object.visibility.showRelAbove == oldVisibility.showRelAbove &&
                    after.object.visibility.showRelBelow == oldVisibility.showRelBelow;
                *unappliedVisibility += putBack ? " The story visibility was put back as it was." : " The story visibility could not be put back as it was.";
            }
            executionResults (unappliedVisibility.HasValue () ? CreateFailedExecutionResult (APIERR_GENERAL, *unappliedVisibility) : CreateSuccessfulExecutionResult ());
        }

        return NoError;
    });

    changeReporter.Report ();

    return response;
}

ModifyObjectsCommand::ModifyObjectsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyObjectsCommand::GetName () const
{
    return "ModifyObjects";
}

GS::Optional<GS::UniString> ModifyObjectsCommand::GetInputParametersSchema () const
{
    return BuildLibraryPartBasedModifySchema ("objectsWithDetails", false);
}

GS::Optional<GS::UniString> ModifyObjectsCommand::GetRawResponseSchema () const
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

GS::ObjectState ModifyObjectsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    return ExecuteModifyObjectOrLamp (parameters, "objectsWithDetails", API_ObjectID, "ModifyObjects");
}

ModifyLampsCommand::ModifyLampsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyLampsCommand::GetName () const
{
    return "ModifyLamps";
}

GS::Optional<GS::UniString> ModifyLampsCommand::GetInputParametersSchema () const
{
    return BuildLibraryPartBasedModifySchema ("lampsWithDetails", true);
}

GS::Optional<GS::UniString> ModifyLampsCommand::GetRawResponseSchema () const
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

GS::ObjectState ModifyLampsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    return ExecuteModifyObjectOrLamp (parameters, "lampsWithDetails", API_LampID, "ModifyLamps");
}

ModifyTextsCommand::ModifyTextsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyTextsCommand::GetName () const
{
    return "ModifyTexts";
}

GS::Optional<GS::UniString> ModifyTextsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "textsWithDetails": {
                "type": "array",
                "description": "Array of Text elements to modify, with the fields to change. Only provided fields are changed; omitted fields are left as-is. A change of the text, the runs, a run-level style field (pen, font, faces, height, effects), or the justification or spacing, which Archicad reads from the paragraphs, rebuilds the content (one paragraph per line, as SetDetailsOfElements does), and on a multi-run text applies that style to every run and paragraph; a text that wraps keeps its wrap width through the rebuild unless the same item gives a width. The other style fields and a width leave the content as it is. A style field Archicad does not apply (it reads back unchanged, e.g. a text frame field) fails the item, naming the field; a spacing outside -10.0 to -1.0 and a textFrameShape other than Rectangle are refused.",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": { "$ref": "#/ElementId" },
                        "coordinate": {
                            "$ref": "#/Coordinate3D",
                            "description": "The new placement position. As in CreateTexts, the z value selects the floor when floorIndex is omitted."
                        },
                        "position": {
                            "$ref": "#/Coordinate2D",
                            "description": "The new placement position as GetDetailsOfElements reads it (position), so a text read can be sent back: the same as coordinate without z, so the text stays on its floor (floorIndex still moves it). Ignored when coordinate is given."
                        },
                        "floorIndex": {
                            "type": "integer",
                            "description": "Optional. Moves the text to this floor; when omitted and a coordinate is given, the floor is derived from its z value."
                        },
                        "text": { "type": "string", "description": "The new text content. Newlines create multiple lines; Windows-style CRLF (and bare CR) line endings are normalized to LF." },
                        "runs": {
                            "type": "array",
                            "items": { "$ref": "#/TextRunDetails" },
                            "minItems": 1
                        },
                        "style": { "$ref": "#/TextStyleSettableDetails" },
                        "width": {
                            "type": "number",
                            "minimum": 0.0,
                            "description": "Optional box width in mm (paper size, like height). Greater than 0 turns word wrap on: the text wraps within this width ('Wrap Text' in the Text settings, nonBreaking false). 0 turns word wrap off: the text is auto-width and grows with its content; on a wrapped text this rebuilds the content, so like a pen change it is refused for content with an autotext run. Given alone it leaves the content and its runs (and any autotext in them) as they are. When the content is rebuilt in the same item, the width is applied after the rebuild. When omitted, the current wrap setting is kept, also through a rebuild of the content. Read back by GetDetailsOfElements with the same key (width, 0 when word wrap is off), and as style.boxWidth with style.nonBreaking false."
                        }
                    },
                    "additionalProperties": false,
                    "required": ["elementId"]
                }
            }
        },
        "additionalProperties": false,
        "required": ["textsWithDetails"]
    })";
}

GS::Optional<GS::UniString> ModifyTextsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": { "$ref": "#/ExecutionResults" }
        },
        "additionalProperties": false,
        "required": ["executionResults"]
    })";
}

GS::ObjectState ModifyTextsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> itemsWithDetails;
    parameters.Get ("textsWithDetails", itemsWithDetails);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");
    const Stories stories = GetStories ();

    ElementChangeReporter changeReporter;
    changeReporter.AddElementIdsOf (itemsWithDetails);

    CallUndoableCommand ("ModifyTexts",[&] () -> GSErrCode {
        // Same autotext flag handling as CreateTexts (CreateElementsCommandBase::Execute): with the
        // flag on, a content starting with a Project Info autotext key followed by a line break
        // failed to change or lost its later lines, while CreateTexts wrote it correctly (#1096).
        bool savedAutoTextFlag = false;
        const bool autoTextFlagRead = ACAPI_AutoText_GetAutoTextFlag (&savedAutoTextFlag) == NoError;
        bool setAutoTextFlag = false;
        if (autoTextFlagRead) {
            ACAPI_AutoText_ChangeAutoTextFlag (&setAutoTextFlag);
        }
        const GS::OnExit autoTextGuard ([&] () {
            if (autoTextFlagRead) {
                ACAPI_AutoText_ChangeAutoTextFlag (&savedAutoTextFlag);
            }
        });

        for (const GS::ObjectState& item : itemsWithDetails) {
            const GS::ObjectState* elementId = item.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            API_Element element = {};
            element.header.guid = GetGuidFromObjectState (*elementId);
            GSErrCode err = ACAPI_Element_Get (&element);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to find the element"));
                continue;
            }
            if (GetElemTypeId (element.header) != API_TextID) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "Element is not a Text."));
                continue;
            }

            double wrapWidth = 0.0;
            const bool hasWrapWidth = item.Get ("width", wrapWidth);
            if (hasWrapWidth && wrapWidth < 0.0) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "width must be 0 (word wrap off) or greater (the box width of the wrapped text in mm). Omit it to keep the current wrap setting."));
                continue;
            }
            // The wrap the text has now, kept through a content rebuild when the item gives no width.
            const bool wasWrapped = !element.text.nonBreaking && element.text.width > 0.0;
            const double currentWrapWidth = element.text.width;

            API_Element mask = {};
            ACAPI_ELEMENT_MASK_CLEAR (mask);

            const GS::ObjectState* coordinateOS = item.Get ("coordinate");
            if (coordinateOS != nullptr) {
                const API_Coord3D apiCoordinate = Get3DCoordinateFromObjectState (*coordinateOS);
                element.text.loc.x = apiCoordinate.x;
                element.text.loc.y = apiCoordinate.y;
                ACAPI_ELEMENT_MASK_SET (mask, API_TextType, loc);
                // Same floor resolution as CreateTexts: an explicit floorIndex wins, otherwise z picks the floor.
                element.header.floorInd = ResolveFloorIndexAndOffset (item, "floorIndex", apiCoordinate.z, stories).first;
                ACAPI_ELEMENT_MASK_SET (mask, API_Elem_Head, floorInd);
            } else {
                // The placement as GetDetailsOfElements reads it (x and y), so a text read can be sent
                // back; it keeps the floor. coordinate wins when both are given.
                const GS::ObjectState* positionOS = item.Get ("position");
                if (positionOS != nullptr) {
                    element.text.loc = Get2DCoordinateFromObjectState (*positionOS);
                    ACAPI_ELEMENT_MASK_SET (mask, API_TextType, loc);
                }
                if (item.Get ("floorIndex", element.header.floorInd)) {
                    ACAPI_ELEMENT_MASK_SET (mask, API_Elem_Head, floorInd);
                }
            }

            const GS::ObjectState* styleOS = item.Get ("style");
            if (styleOS != nullptr) {
                // Apply BEFORE touching content: for a multistyle element (paragraphs/runs -
                // which every Tapir-created/modified Text has), Archicad honours the per-run
                // pen/faceBits/font/size stored in the memo over these top-level fields, so a
                // change of those is written into the runs by the content rebuild below. The
                // element-level fields apply through their own masks without a rebuild, which
                // keeps the content, and any autotext reference in it, as it is.
                auto styleErr = TextLabelDetails::ApplyTextStyleSettableDetails (*styleOS, element.text, &mask, false);
                if (styleErr.HasValue ()) {
                    executionResults (CreateFailedExecutionResult (*styleErr));
                    continue;
                }
            }
            // The style as written, compared with the read-back after the change (#3407).
            const API_TextType wantedText = element.text;
            // Justification and spacing are read from the paragraphs of a multistyle text, so they
            // are written into them by the rebuild too; alone through their masks they were kept as
            // they were, with success (#3407).
            const bool styleChanged = (styleOS != nullptr) &&
                (TextLabelDetails::StyleNeedsContentRebuild (*styleOS) || TextLabelDetails::StyleNeedsParagraphRebuild (*styleOS));

            API_ElementMemo memo = {};
            const GS::OnExit memoGuard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
            bool contentChanged = false;
            // item.Get ("text") != nullptr (the pointer-returning overload) never detects a plain
            // scalar/string field - only nested objects - so it always evaluated to nullptr here and
            // silently skipped every content edit. Use the value-returning overloads instead, exactly
            // like the check they gate against below.
            GS::UniString explicitContentTextCheck;
            GS::Array<GS::ObjectState> explicitContentRunsCheck;
            const bool explicitContent = item.Get ("text", explicitContentTextCheck) || item.Get ("runs", explicitContentRunsCheck);
            // Width 0 on a wrapped text: the line ends Archicad wrapped stay in the content when only
            // nonBreaking changes, so the content is rebuilt from its read-back, as for a style change.
            const bool unwrap = hasWrapWidth && wrapWidth <= 0.0 && wasWrapped;
            if (explicitContent || styleChanged || unwrap) {
                // Start from a BLANK memo, not one fetched via ACAPI_Element_GetMemo first: confirmed
                // live on Archicad 28 (by cross-checking against Archicad's own official fix, commit
                // a2a111b/54cbd36 upstream) that ACAPI_Element_Change only persists memo-based text
                // content when fed a from-scratch API_ElementMemo{} - fetching the existing memo first
                // silently failed to persist despite ApplyTextContent replacing textContent/paragraphs
                // correctly. The memo mask is version dependent, see TextContentMemoMask.
                GS::ObjectState contentParams = item;
                if (!explicitContent) {
                    // Style-only change (or width 0) on an existing multistyle element: re-fetch the current
                    // content (every run of it, so multi-run content is not collapsed) with the
                    // given style merged into the runs, and rebuild from that so the new style
                    // actually applies. A failed read must not turn into an empty rebuild.
                    auto readErr = TextLabelDetails::ReadContentForStyleOnlyModify (element.header.guid, styleOS != nullptr ? *styleOS : GS::ObjectState (), contentParams);
                    if (readErr.HasValue ()) {
                        executionResults (CreateFailedExecutionResult (*readErr));
                        continue;
                    }
                }
                auto applyErr = TextLabelDetails::ApplyTextContent (memo, element.text, contentParams);
                if (applyErr.HasValue ()) {
                    executionResults (CreateFailedExecutionResult (*applyErr));
                    continue;
                }
                contentChanged = true;
                ACAPI_ELEMENT_MASK_SET (mask, API_TextType, nLine);
                ACAPI_ELEMENT_MASK_SET (mask, API_TextType, width);
                ACAPI_ELEMENT_MASK_SET (mask, API_TextType, height);
                ACAPI_ELEMENT_MASK_SET (mask, API_TextType, nonBreaking);
                ACAPI_ELEMENT_MASK_SET (mask, API_TextType, useEolPos);
#ifndef ServerMainVers_2800
                ACAPI_ELEMENT_MASK_SET (mask, API_TextType, charCode); // the content is UTF-16 (see ApplyTextContent)
#endif
            }

            // The factors as read, or as the style sets them: a content write resets them, see KeepTextFactors.
            const double widthFactor = element.text.widthFactor;
            const double charSpaceFactor = element.text.charSpaceFactor;

            // Without a content rebuild the width goes into this change, which carries no memo,
            // so the content is kept. A rebuild makes the text auto-width (see ApplyTextContent),
            // so then the wrap width is written after it, by SetTextWrapWidth: the given one, or
            // the one the text had, so that changing a pen or the content does not undo the wrap.
            // Width 0 on a text that is auto-width already (GetDetailsOfElements reads it so) changes
            // nothing, so nonBreaking is not written: a text read and written back keeps its layout (#4130).
            if (hasWrapWidth && !contentChanged && (wrapWidth > 0.0 || !element.text.nonBreaking)) {
                element.text.nonBreaking = wrapWidth <= 0.0;
                ACAPI_ELEMENT_MASK_SET (mask, API_TextType, nonBreaking);
                if (wrapWidth > 0.0) {
                    element.text.width = wrapWidth;
                    ACAPI_ELEMENT_MASK_SET (mask, API_TextType, width);
                }
            }
            const double widthAfterRebuild = hasWrapWidth ? wrapWidth : (wasWrapped ? currentWrapWidth : 0.0);

            // An item that changes nothing (only the width 0 of an auto-width text) leaves the
            // element alone instead of writing it again.
            API_Element emptyMask = {};
            ACAPI_ELEMENT_MASK_CLEAR (emptyMask);
            const bool anyChange = contentChanged || std::memcmp (&mask, &emptyMask, sizeof (API_Element)) != 0;

            // withdel=false was tried and made things WORSE (even the style fields stopped
            // applying) - confirmed live. withdel=true is required here.
            err = anyChange ? ACAPI_Element_Change (&element, &mask, contentChanged ? &memo : nullptr, contentChanged ? TextContentMemoMask : 0, true) : NoError;
            if (err == NoError && contentChanged) {
                err = TextLabelDetails::KeepTextFactors (element.header.guid, widthFactor, charSpaceFactor);
                if (err == NoError && widthAfterRebuild > 0.0) {
                    err = TextLabelDetails::SetTextWrapWidth (element.header.guid, widthAfterRebuild);
                }
            }
            if (err == NoError && anyChange) {
                changeReporter.MarkChanged (element.header.guid);
            }
            if (err == NoError && styleOS != nullptr) {
                // No success when Archicad kept a given element-level style field as it was: the
                // text frame fields of a Text were never applied, yet answered success (#3407).
                API_Element readBack = {};
                readBack.header.guid = element.header.guid;
                if (ACAPI_Element_Get (&readBack) == NoError) {
                    const GS::UniString notApplied = TextLabelDetails::TextStyleFieldsNotApplied (*styleOS, wantedText, readBack.text);
                    if (!notApplied.IsEmpty ()) {
                        executionResults (CreateFailedExecutionResult (APIERR_REFUSEDPAR, "Archicad did not apply these style fields of the Text, they read back unchanged or different: " + notApplied + ". The other given fields were applied."));
                        continue;
                    }
                }
            }
            executionResults (err == NoError ? CreateSuccessfulExecutionResult () : CreateFailedExecutionResult (err, AddElementEditRefusal ("Failed to modify the Text.", err, element.header)));
        }
        return NoError;
    });

    changeReporter.Report ();

    return response;
}

ModifyPicturesCommand::ModifyPicturesCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyPicturesCommand::GetName () const
{
    return "ModifyPictures";
}

GS::Optional<GS::UniString> ModifyPicturesCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "picturesWithDetails": {
                "type": "array",
                "description": "Array of Picture elements to modify, with the settings to change. Only the given settings are changed; the others are left as they are. The image itself is not changed. Archicad cannot change a picture in place, so a picture with a change is replaced by a new picture with the same image, layer, story and ID, and the original is deleted: the new picture has a new elementId (returned in elements), and labels, dimensions, properties and classifications of the original are not carried over.",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": { "$ref": "#/ElementId" },
                        "position": {
                            "$ref": "#/Coordinate2D",
                            "description": "Where the anchor point of the picture is moved to, in model units (on a layout in layout units). When omitted, the anchor point stays where it is. GetDetailsOfElements reads it back with the same key, so the position read can be sent back."
                        },
                        "anchorPoint": {
                            "$ref": "#/PictureAnchorPoint",
                            "description": "The new anchor point: the point of the picture's box that is placed at position, that stays in place when the size changes, and that the picture is rotated around. When given without position, the picture's box stays where it is and only the anchor point changes; on a rotated picture the rotation is then around the new anchor point, which can move the picture. When omitted, the anchor point is kept."
                        },
                        "width": {
                            "type": "number",
                            "minimum": 0, "not": {"enum": [0]},
                            "description": "The new width of the picture in model units. When only width is given, the height changes in proportion, so the picture keeps its current proportions."
                        },
                        "height": {
                            "type": "number",
                            "minimum": 0, "not": {"enum": [0]},
                            "description": "The new height of the picture in model units. When only height is given, the width changes in proportion, so the picture keeps its current proportions."
                        },
                        "angle": {
                            "type": "number",
                            "description": "The new rotation angle of the picture in radians, around its anchor point."
                        },
                        "mirrored": {
                            "type": "boolean",
                            "description": "Mirror the picture to its local vertical axis. The picture's box stays where it is drawn."
                        },
                        "transparent": {
                            "type": "boolean",
                            "description": "Draw the white pixels of the picture transparent."
                        },
                        "name": {
                            "type": "string",
                            "description": "The new name of the picture."
                        }
                    },
                    "additionalProperties": false,
                    "required": ["elementId"]
                }
            },
            "databaseId": {
                "$ref": "#/DatabaseId",
                "description": "Optional database the pictures are in, e.g. a worksheet, a detail or a layout (see GetDatabases). The front window stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad 27 and later, and the front window is brought back. Without it the pictures are looked for in the current database. If Archicad cannot switch to it, nothing is changed and the call fails."
            }
        },
        "additionalProperties": false,
        "required": ["picturesWithDetails"]
    })";
}

GS::Optional<GS::UniString> ModifyPicturesCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elements": {
                "type": "array",
                "description": "One result per item of picturesWithDetails, in the same order. On success elementId is the picture's identifier after the change: a new one when a setting was changed (the picture is replaced), the given one when nothing was to change.",
                "items": { "$ref": "#/ElementIdOrError" }
            }
        },
        "additionalProperties": false,
        "required": ["elements"]
    })";
}

GS::ObjectState ModifyPicturesCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> itemsWithDetails;
    parameters.Get ("picturesWithDetails", itemsWithDetails);

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");

    // The optional databaseId is handled as for ModifyPolylines and ModifyHatches (CallUndoableModifyInDatabase).
    // ACAPI_Element_Change does not support pictures (API_PictureID is not in its list of element
    // types in ACAPinc.h, and Archicad answers APIERR_BADID), so a changed picture is replaced: a
    // copy with the new settings and the original's image (pictHdl memo) is created, then the
    // original is deleted, as ChangeDrawingLink replaces a Drawing.
    const GS::Optional<GS::ObjectState> databaseError = CallUndoableModifyInDatabase (parameters, "ModifyPictures", [&] () {
        for (const GS::ObjectState& item : itemsWithDetails) {
            const GS::ObjectState* elementId = item.Get ("elementId");
            if (elementId == nullptr) {
                elements (CreateErrorResponse (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            const API_Guid originalGuid = GetGuidFromObjectState (*elementId);
            API_Element element = {};
            element.header.guid = originalGuid;
            GSErrCode err = ACAPI_Element_Get (&element);
            if (err != NoError) {
                elements (CreateErrorResponse (err, "Failed to find the element"));
                continue;
            }
            if (GetElemTypeId (element.header) != API_PictureID) {
                elements (CreateErrorResponse (APIERR_BADID, "Element is not a Picture."));
                continue;
            }

            API_PictureType& picture = element.picture;
            bool anyChange = false;

            GS::UniString anchorPointString;
            const bool hasAnchorPoint = item.Get ("anchorPoint", anchorPointString);
            const GS::ObjectState* positionOS = item.Get ("position");
            double width = 0.0;
            double height = 0.0;
            const bool hasWidth = item.Get ("width", width);
            const bool hasHeight = item.Get ("height", height);
            bool mirrored = picture.mirrored;
            item.Get ("mirrored", mirrored);
            if (hasAnchorPoint || positionOS != nullptr || hasWidth || hasHeight || mirrored != picture.mirrored) {
                if ((hasWidth && !(width > 0.0)) || (hasHeight && !(height > 0.0))) {
                    elements (CreateErrorResponse (APIERR_BADPARS, "The width and the height of the picture must be greater than 0."));
                    continue;
                }
                const double currentWidth = picture.destBox.xMax - picture.destBox.xMin;
                const double currentHeight = picture.destBox.yMax - picture.destBox.yMin;
                if ((hasWidth != hasHeight) && !(currentWidth > 0.0 && currentHeight > 0.0)) {
                    elements (CreateErrorResponse (APIERR_GENERAL, "The picture has no size to keep the proportions of: give both width and height."));
                    continue;
                }
                if (!hasWidth && !hasHeight) {
                    width = currentWidth;
                    height = currentHeight;
                } else if (!hasWidth) {
                    width = height * currentWidth / currentHeight;
                } else if (!hasHeight) {
                    height = width * currentHeight / currentWidth;
                }

                // The stored destBox of a mirrored picture is one width to the right of where the
                // picture is drawn (seen in Archicad 29, reported on #2667), so the maths is done on
                // the drawn box and the stored box is shifted back for a mirrored result.
                const double currentDrawnXMin = picture.destBox.xMin - (picture.mirrored ? currentWidth : 0.0);

                // The box: its anchor point is placed at position (the current anchor point when no
                // position is given) and it gets the new size, as CreatePictures computes it.
                const API_AnchorID anchorPoint = hasAnchorPoint ? AnchorIdFromString (anchorPointString, picture.anchorPoint) : picture.anchorPoint;
                API_Coord position;
                if (positionOS != nullptr) {
                    position = Get2DCoordinateFromObjectState (*positionOS);
                } else {
                    // The (new) anchor point on the current box.
                    const API_Coord currentOffset = GetPictureAnchorOffset (anchorPoint, currentWidth, currentHeight);
                    position.x = currentDrawnXMin + currentOffset.x;
                    position.y = picture.destBox.yMin + currentOffset.y;
                }

                const API_Coord anchorOffset = GetPictureAnchorOffset (anchorPoint, width, height);
                picture.destBox.xMin = position.x - anchorOffset.x + (mirrored ? width : 0.0);
                picture.destBox.yMin = position.y - anchorOffset.y;
                picture.destBox.xMax = picture.destBox.xMin + width;
                picture.destBox.yMax = picture.destBox.yMin + height;
                picture.anchorPoint = anchorPoint;
                picture.mirrored = mirrored;
                anyChange = true;
            }

            double angle = 0.0;
            if (item.Get ("angle", angle)) {
                anyChange = anyChange || angle != picture.rotAngle;
                picture.rotAngle = angle;
            }
            bool transparent = false;
            if (item.Get ("transparent", transparent)) {
                anyChange = anyChange || transparent != picture.transparent;
                picture.transparent = transparent;
            }
            GS::UniString name;
            if (item.Get ("name", name)) {
                anyChange = anyChange || name != GS::UniString (picture.pictName);
                // The name, cut to what pictName holds and ended with 0 (the Figure's name, which ModifyPictures
    // keeps or changes through this function too).
    const USize nameLength = GS::Min (name.GetLength (), (USize) API_UniLongNameLen - 1);
    const auto nameChars = name.ToUStr (0, nameLength);
    for (USize i = 0; i < nameLength; ++i) {
        picture.pictName[i] = nameChars.Get ()[i];
    }
    picture.pictName[nameLength] = 0;
            }

            if (!anyChange) {
                elements (CreateElementIdObjectState (originalGuid));
                continue;
            }

            // The image of the original, so the new picture shows the same one.
            API_ElementMemo originalMemo = {};
            const GS::OnExit memoGuard ([&originalMemo] () { ACAPI_DisposeElemMemoHdls (&originalMemo); });
            err = ACAPI_Element_GetMemo (originalGuid, &originalMemo, APIMemoMask_All);
            if (err != NoError || originalMemo.pictHdl == nullptr) {
                elements (CreateErrorResponse (err != NoError ? err : APIERR_GENERAL, "Failed to read the image of the Picture."));
                continue;
            }
            GS::UniString originalId;
            const bool hasOriginalId = GetElementId (originalGuid, originalId) == NoError && !originalId.IsEmpty ();

            // As CreatePictures creates a picture: the size is taken from the whole destBox. The
            // new memo only lends the image; originalMemo owns it and disposes of it.
            picture.usePixelSize = false;
            picture.directCreate = false;
            element.header.guid = APINULLGuid;
            API_ElementMemo newMemo = {};
            newMemo.pictHdl = originalMemo.pictHdl;
            err = ACAPI_Element_Create (&element, &newMemo);
            if (err != NoError) {
                elements (CreateErrorResponse (err, "Failed to create the changed Picture, so the original is kept as it was."));
                continue;
            }
            const API_Guid newGuid = element.header.guid;

            err = ACAPI_Element_Delete ({ originalGuid });
            if (err != NoError) {
                ACAPI_Element_Delete ({ newGuid });
                elements (CreateErrorResponse (err, "Failed to replace the Picture: the original could not be deleted, so it is kept as it was."));
                continue;
            }
            if (hasOriginalId) {
                ChangeElementId (newGuid, originalId);
            }
            elements (CreateElementIdObjectState (newGuid));
        }
    });
    if (databaseError.HasValue ()) {
        return databaseError.Get ();
    }

    return response;
}

ModifyLabelsCommand::ModifyLabelsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyLabelsCommand::GetName () const
{
    return "ModifyLabels";
}

GS::Optional<GS::UniString> ModifyLabelsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "labelsWithDetails": {
                "type": "array",
                "description": "Array of Label elements to modify, with the fields to change. Only provided fields are changed; omitted fields are left as-is. The label's class (Text/Symbol) cannot be changed after creation. A change of the text, the runs, or a run-level style field (pen, font, faces, height, effects) rebuilds the content (one paragraph per line), which makes the label's text auto-width (word wrap off), as SetDetailsOfElements does, and on a multi-run label applies that style to every run; the other style fields leave the content as it is.",
                "items": {
                    "type": "object",
                    "properties": {
                        "elementId": { "$ref": "#/ElementId" },
                        "text": { "type": "string", "description": "The new text content. Newlines create multiple lines; Windows-style CRLF (and bare CR) line endings are normalized to LF." },
                        "runs": {
                            "type": "array",
                            "items": { "$ref": "#/TextRunDetails" },
                            "minItems": 1
                        },
                        "style": { "$ref": "#/TextStyleSettableDetails" },
                        "symbolStyle": { "$ref": "#/LabelSymbolStyleSettableDetails" },
                        "leaderLine": { "$ref": "#/LabelLeaderLineSettableDetails" },
                        "textWay": {
                            "$ref": "#/LabelTextDirection",
                            "description": "The new text direction, for a Text or a Symbol label. Refused together with symbolStyle.textWay."
                        },
                        "begCoordinate": {
                            "$ref": "#/Coordinate2D",
                            "description": "The new begin coordinate of the leader line: the point the label points at (where the arrow is). A label without a leader line sits at this point, so the whole label moves to it. On a label with a leader line, given alone (or not moved by the offset of endCoordinate) it re-points the leader line and the text or symbol stays where it is. When Archicad does not put a given coordinate where it was asked for, the label is put back where it was and the item fails with the points Archicad read back."
                        },
                        "midCoordinate": {
                            "$ref": "#/Coordinate2D",
                            "description": "The new mid coordinate of the leader line (its break point). Given without endCoordinate, only the break point moves. A label without a leader line has its mid and end points laid out by Archicad: it moves by as much as begCoordinate moves (or endCoordinate, when begCoordinate is not given), and its mid point is not set on its own; an item that gives such a label only midCoordinate fails."
                        },
                        "endCoordinate": {
                            "$ref": "#/Coordinate2D",
                            "description": "The new end coordinate of the leader line, where the label's text or symbol sits: the text or symbol moves by as much as this point moves, and on a label with a leader line the begin and mid points not given stay where they are. To move the whole label, give all three coordinates moved by the same offset (or use MoveElements); to move only the leader line's break point, give midCoordinate alone. GetDetailsOfElements returns the current ones."
                        }
                    },
                    "additionalProperties": false,
                    "required": ["elementId"]
                }
            }
        },
        "additionalProperties": false,
        "required": ["labelsWithDetails"]
    })";
}

GS::Optional<GS::UniString> ModifyLabelsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": { "$ref": "#/ExecutionResults" }
        },
        "additionalProperties": false,
        "required": ["executionResults"]
    })";
}

static bool IsSameLabelPoint (const API_Coord& c1, const API_Coord& c2)
{
    return std::fabs (c1.x - c2.x) <= 1e-5 && std::fabs (c1.y - c2.y) <= 1e-5;
}

// Sets the begin and mid points of a label with a leader line, nothing else.
static GSErrCode ChangeLabelBegAndMidC (const API_Guid& labelGuid, const API_Coord& begC, const API_Coord& midC)
{
    API_Element element = {};
    element.header.guid = labelGuid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return err;
    }
    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    bool changed = false;
    if (!IsSameLabelPoint (element.label.begC, begC)) {
        element.label.begC = begC;
        ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, begC);
        changed = true;
    }
    if (!IsSameLabelPoint (element.label.midC, midC)) {
        element.label.midC = midC;
        ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, midC);
        changed = true;
    }
    if (!changed) {
        return NoError;
    }
    return ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
}

// Whether the given points of a label with a leader line move it as a whole: all three moved by the
// offset of endCoordinate (where the text or symbol sits), or only midCoordinate given. Such a move is
// a drag, as MoveElements does (see MoveLabelToCoordinates); any other combination re-points the
// leader line (begCoordinate alone, endCoordinate alone moving the text, points moved by different
// offsets), the points not given staying where they are, and is written as given (RepointLeaderLabel).
static bool IsWholeLeaderLabelMove (const API_LabelType& label, const GS::ObjectState* begCOS, const GS::ObjectState* midCOS, const GS::ObjectState* endCOS)
{
    double dx = 0.0;
    double dy = 0.0;
    if (endCOS != nullptr) {
        const API_Coord wantedEndC = Get2DCoordinateFromObjectState (*endCOS);
        dx = wantedEndC.x - label.endC.x;
        dy = wantedEndC.y - label.endC.y;
    }
    const bool dragged = std::fabs (dx) > 1e-9 || std::fabs (dy) > 1e-9;
    API_Coord draggedBegC = label.begC;
    draggedBegC.x += dx;
    draggedBegC.y += dy;
    API_Coord draggedMidC = label.midC;
    draggedMidC.x += dx;
    draggedMidC.y += dy;
    const API_Coord wantedBegC = begCOS != nullptr ? Get2DCoordinateFromObjectState (*begCOS) : label.begC;
    const API_Coord wantedMidC = midCOS != nullptr ? Get2DCoordinateFromObjectState (*midCOS) : label.midC;
    return IsSameLabelPoint (wantedBegC, draggedBegC) && (!dragged || IsSameLabelPoint (wantedMidC, draggedMidC));
}

// Re-points a label with a leader line as it was done before #3593: the given begC, midC and endC are
// written with one ACAPI_Element_Change, and Archicad puts the text or symbol at the new endC. The text
// or symbol position (u.text.loc, u.symbol.pos) is not written with it: moving it by the move of endC too,
// as the DevKit's Element_Test does (UpdateOneLabel in Element_Tools.cpp), moved the whole label by
// about twice the offset on Archicad 30 INT (endCoordinate alone 2, 1 read back 4, 3 with the mid point
// moved as well), while endC alone was kept with the begin and mid points in place. The label is
// read back; when a point is not where it was asked for (the ones not given where they were), the
// label is written back as it was and the error is returned. moved tells whether the label is in
// another place afterwards.
static GS::Optional<GS::UniString> RepointLeaderLabel (const API_Element& original, const GS::ObjectState* begCOS, const GS::ObjectState* midCOS, const GS::ObjectState* endCOS, bool& moved)
{
    moved = false;
    const API_LabelType& label = original.label;
    const auto writePoints = [&] (const API_Coord& begC, const API_Coord& midC, const API_Coord& endC) -> GSErrCode {
        API_Element element = {};
        element.header.guid = original.header.guid;
        GSErrCode err = ACAPI_Element_Get (&element);
        if (err != NoError) {
            return err;
        }
        API_Element mask = {};
        ACAPI_ELEMENT_MASK_CLEAR (mask);
        element.label.begC = begC;
        element.label.midC = midC;
        element.label.endC = endC;
        ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, begC);
        ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, midC);
        ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, endC);
        return ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
    };
    const auto readPoints = [&] (API_Coord& begC, API_Coord& midC, API_Coord& endC) -> bool {
        API_Element result = {};
        result.header.guid = original.header.guid;
        if (ACAPI_Element_Get (&result) != NoError) {
            return false;
        }
        begC = result.label.begC;
        midC = result.label.midC;
        endC = result.label.endC;
        return true;
    };

    const API_Coord wantedBegC = begCOS != nullptr ? Get2DCoordinateFromObjectState (*begCOS) : label.begC;
    const API_Coord wantedMidC = midCOS != nullptr ? Get2DCoordinateFromObjectState (*midCOS) : label.midC;
    const API_Coord wantedEndC = endCOS != nullptr ? Get2DCoordinateFromObjectState (*endCOS) : label.endC;
    GSErrCode err = writePoints (wantedBegC, wantedMidC, wantedEndC);
    API_Coord begC = {};
    API_Coord midC = {};
    API_Coord endC = {};
    if (err == NoError && readPoints (begC, midC, endC) &&
        IsSameLabelPoint (begC, wantedBegC) && IsSameLabelPoint (midC, wantedMidC) && IsSameLabelPoint (endC, wantedEndC)) {
        moved = true;
        return GS::NoValue;
    }
    if (err != NoError) {
        return GS::UniString ("Archicad did not change the points of the label's leader line.");
    }

    GS::UniString readBack = GS::UniString::Printf ("Archicad did not keep the leader line's points as given: it read back begCoordinate (%.4f, %.4f), midCoordinate (%.4f, %.4f), endCoordinate (%.4f, %.4f)",
        begC.x, begC.y, midC.x, midC.y, endC.x, endC.y);
    bool putBack = writePoints (label.begC, label.midC, label.endC) == NoError &&
        readPoints (begC, midC, endC) &&
        IsSameLabelPoint (begC, label.begC) && IsSameLabelPoint (midC, label.midC) && IsSameLabelPoint (endC, label.endC);
    moved = !putBack;
    return readBack + (putBack ? GS::UniString (", so the label was put back where it was.") : GS::UniString (", and the label could not be put back where it was."));
}

// Moves or re-points a label to the given begCoordinate, midCoordinate and endCoordinate (#2666).
// Writing begC, midC, endC and the text or symbol position with ACAPI_Element_Change moved a
// label by an extra offset of its own end - begin vector, with or without a leader line (#3234),
// so the label is dragged as MoveElements does, which moves all its points by one vector: by the
// move of endCoordinate (where the text or symbol sits) or, for a label without a leader line,
// which sits at its begin point, by the move of begCoordinate. Then only the mid point of a leader
// line is set on its own where it must differ from the dragged one (midCoordinate alone); a begin
// point that is not moved with the drag is written by RepointLeaderLabel instead.
// The label is read back, and when a
// given point is not where it was asked for, the label is put back where it was and the error is returned. moved tells whether
// the label is in another place afterwards.
static GS::Optional<GS::UniString> MoveLabelToCoordinates (const API_Guid& labelGuid, const GS::ObjectState* begCOS, const GS::ObjectState* midCOS, const GS::ObjectState* endCOS, bool& moved)
{
    moved = false;
    API_Element original = {};
    original.header.guid = labelGuid;
    if (ACAPI_Element_Get (&original) != NoError) {
        return GS::UniString ("The label could not be read before moving it.");
    }
    const API_LabelType& label = original.label;
    if (label.hasLeaderLine && !IsWholeLeaderLabelMove (label, begCOS, midCOS, endCOS)) {
        return RepointLeaderLabel (original, begCOS, midCOS, endCOS, moved);
    }

    API_Vector3D moveVector = {};
    if (!label.hasLeaderLine && begCOS != nullptr) {
        const API_Coord wantedBegC = Get2DCoordinateFromObjectState (*begCOS);
        moveVector.x = wantedBegC.x - label.begC.x;
        moveVector.y = wantedBegC.y - label.begC.y;
    } else if (endCOS != nullptr) {
        const API_Coord wantedEndC = Get2DCoordinateFromObjectState (*endCOS);
        moveVector.x = wantedEndC.x - label.endC.x;
        moveVector.y = wantedEndC.y - label.endC.y;
    }
    const bool dragged = std::fabs (moveVector.x) > 1e-9 || std::fabs (moveVector.y) > 1e-9;
    if (dragged && MoveElement (labelGuid, moveVector, false) != NoError) {
        return GS::UniString ("Archicad did not move the label.");
    }

    API_Coord draggedBegC = label.begC;
    API_Coord draggedMidC = label.midC;
    bool pointsChanged = false;
    GSErrCode err = NoError;
    if (label.hasLeaderLine) {
        API_Element draggedLabel = {};
        draggedLabel.header.guid = labelGuid;
        err = ACAPI_Element_Get (&draggedLabel);
        if (err == NoError) {
            draggedBegC = draggedLabel.label.begC;
            draggedMidC = draggedLabel.label.midC;
            const API_Coord wantedBegC = begCOS != nullptr ? Get2DCoordinateFromObjectState (*begCOS) : label.begC;
            const API_Coord wantedMidC = midCOS != nullptr ? Get2DCoordinateFromObjectState (*midCOS) : label.midC;
            pointsChanged = !IsSameLabelPoint (draggedBegC, wantedBegC) || !IsSameLabelPoint (draggedMidC, wantedMidC);
            if (pointsChanged) {
                err = ChangeLabelBegAndMidC (labelGuid, wantedBegC, wantedMidC);
            }
        }
    }

    // On a label with a leader line all three points are checked, the ones not given against where
    // they must have stayed: writing begC alone moved the whole label in Archicad 27 and 30 (#3234).
    // Archicad lays out the hidden leader line of a label without one itself, so there only the
    // point the label was moved by is checked.
    bool placed = false;
    if (err == NoError) {
        API_Element result = {};
        result.header.guid = labelGuid;
        if (ACAPI_Element_Get (&result) == NoError) {
            if (label.hasLeaderLine) {
                API_Coord expectedEndC = label.endC;
                expectedEndC.x += moveVector.x;
                expectedEndC.y += moveVector.y;
                const API_Coord expectedBegC = begCOS != nullptr ? Get2DCoordinateFromObjectState (*begCOS) : label.begC;
                const API_Coord expectedMidC = midCOS != nullptr ? Get2DCoordinateFromObjectState (*midCOS) : label.midC;
                placed = IsSameLabelPoint (result.label.begC, expectedBegC) &&
                    IsSameLabelPoint (result.label.midC, expectedMidC) &&
                    IsSameLabelPoint (result.label.endC, expectedEndC);
            } else {
                placed = (begCOS == nullptr || IsSameLabelPoint (result.label.begC, Get2DCoordinateFromObjectState (*begCOS))) &&
                    (endCOS == nullptr || begCOS != nullptr || IsSameLabelPoint (result.label.endC, Get2DCoordinateFromObjectState (*endCOS)));
            }
        }
    }
    if (placed) {
        moved = dragged || pointsChanged;
        return GS::NoValue;
    }

    // Put the label back: the points set on their own first, then the drag undone.
    bool putBack = true;
    if (pointsChanged && ChangeLabelBegAndMidC (labelGuid, draggedBegC, draggedMidC) != NoError) {
        putBack = false;
    }
    if (dragged) {
        API_Vector3D backVector = {};
        backVector.x = -moveVector.x;
        backVector.y = -moveVector.y;
        if (MoveElement (labelGuid, backVector, false) != NoError) {
            putBack = false;
        }
    }
    // The put-back is read back too: a drag Archicad applied only in part is not reported as undone.
    if (putBack) {
        API_Element restored = {};
        restored.header.guid = labelGuid;
        putBack = ACAPI_Element_Get (&restored) == NoError &&
            IsSameLabelPoint (restored.label.begC, label.begC) &&
            (!label.hasLeaderLine || (IsSameLabelPoint (restored.label.midC, label.midC) && IsSameLabelPoint (restored.label.endC, label.endC)));
    }
    moved = !putBack;
    return putBack ?
        GS::UniString ("Archicad did not place the label at the given coordinates, so it was left where it was. To move the whole label, MoveElements moves it by a vector.") :
        GS::UniString ("Archicad did not place the label at the given coordinates, and the label could not be put back where it was.");
}

// Whether the label's arrowhead is shown: arrowVisibility from Archicad 29; before it the arrowhead
// sits at the leader line's beginning, begArrow (the DevKit's own label example, Element_Test,
// Do_CreateLabel_FixedFrame, sets begArrow and leaves endArrow alone).
static bool GetLabelArrowVisible (const API_LabelType& label)
{
#ifdef ServerMainVers_2900
    return label.arrowData.arrowVisibility;
#else
    return label.arrowData.begArrow;
#endif
}

// Archicad 29 (29.0.0 3200) answers a change of arrowData.arrowVisibility alone with NoError and keeps
// the arrowhead as it was, though every arrowData field is masked (#3416). Reads the label back and
// returns the error of a leaderLine.arrowVisible that did not take effect.
static GS::Optional<GS::UniString> CheckLabelArrowVisibleKept (const API_Guid& labelGuid, const GS::ObjectState* leaderLineOS)
{
    bool wanted = false;
    if (leaderLineOS == nullptr || !leaderLineOS->Get ("arrowVisible", wanted)) {
        return GS::NoValue;
    }
    API_Element changed = {};
    changed.header.guid = labelGuid;
    if (ACAPI_Element_Get (&changed) != NoError) {
        return GS::UniString ("The label could not be read back after the change.");
    }
    if (GetLabelArrowVisible (changed.label) == wanted) {
        return GS::NoValue;
    }
    return GS::UniString (wanted ?
        "Archicad did not show the arrowhead: leaderLine.arrowVisible true was not applied (the label's other changes were made)." :
        "Archicad did not hide the arrowhead: leaderLine.arrowVisible false was not applied (the label's other changes were made).");
}

static const char* AnchorToString (API_AnchorID anchor);

GS::ObjectState ModifyLabelsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> itemsWithDetails;
    parameters.Get ("labelsWithDetails", itemsWithDetails);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ElementChangeReporter changeReporter;
    changeReporter.AddElementIdsOf (itemsWithDetails);

    CallUndoableCommand ("ModifyLabels",[&] () -> GSErrCode {
        // Same autotext flag handling as CreateLabels, see ModifyTexts.
        bool savedAutoTextFlag;
        ACAPI_AutoText_GetAutoTextFlag (&savedAutoTextFlag);
        bool setAutoTextFlag = false;
        ACAPI_AutoText_ChangeAutoTextFlag (&setAutoTextFlag);
        const GS::OnExit autoTextGuard ([&savedAutoTextFlag] () { ACAPI_AutoText_ChangeAutoTextFlag (&savedAutoTextFlag); });

        for (const GS::ObjectState& item : itemsWithDetails) {
            const GS::ObjectState* elementId = item.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            API_Element element = {};
            element.header.guid = GetGuidFromObjectState (*elementId);
            GSErrCode err = ACAPI_Element_Get (&element);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to find the element"));
                continue;
            }
            if (GetElemTypeId (element.header) != API_LabelID) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "Element is not a Label."));
                continue;
            }
            // The label as it was, put back when Archicad does not keep a style field (see the read-back below).
            const API_Element labelAsRead = element;

            // The fields of the other label class are refused, not silently ignored.
            {
                GS::UniString classCheckText;
                GS::Array<GS::ObjectState> classCheckRuns;
                const bool hasTextFields = item.Get ("text", classCheckText) || item.Get ("runs", classCheckRuns) || item.Get ("style") != nullptr;
                const bool hasSymbolFields = item.Get ("symbolStyle") != nullptr;
                if (element.label.labelClass == APILblClass_Text && hasSymbolFields) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "symbolStyle applies to a Symbol label only; this is a Text label."));
                    continue;
                }
                if (element.label.labelClass != APILblClass_Text && hasTextFields) {
                    executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "text, runs and style apply to a Text label only; this is a Symbol label."));
                    continue;
                }
            }

            API_Element mask = {};
            ACAPI_ELEMENT_MASK_CLEAR (mask);

            const GS::ObjectState* leaderLineOS = item.Get ("leaderLine");
            if (leaderLineOS != nullptr) {
                auto leaderLineErr = TextLabelDetails::ApplyLabelLeaderLineSettableDetails (*leaderLineOS, element.label, &mask);
                if (leaderLineErr.HasValue ()) {
                    executionResults (CreateFailedExecutionResult (*leaderLineErr));
                    continue;
                }
            }

            auto textWayErr = TextLabelDetails::ApplyLabelTextWay (item, element.label, &mask);
            if (textWayErr.HasValue ()) {
                executionResults (CreateFailedExecutionResult (*textWayErr));
                continue;
            }

            // Moving or re-pointing the label (#2666) is done after the other changes, see
            // MoveLabelToCoordinates.
            const GS::ObjectState* begCOS = item.Get ("begCoordinate");
            const GS::ObjectState* midCOS = item.Get ("midCoordinate");
            const GS::ObjectState* endCOS = item.Get ("endCoordinate");
            const bool coordinatesGiven = begCOS != nullptr || midCOS != nullptr || endCOS != nullptr;

            // Archicad lays out the mid point of a label without a leader line itself, so a
            // midCoordinate alone would move nothing: refused, not answered with success.
            if (!element.label.hasLeaderLine && midCOS != nullptr && begCOS == nullptr && endCOS == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "A label without a leader line has no mid point of its own: move it with begCoordinate or endCoordinate."));
                continue;
            }

            API_ElementMemo memo = {};
            const GS::OnExit memoGuard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
            bool contentChanged = false;
            const GS::ObjectState* symbolStyleOS = nullptr;

            if (element.label.labelClass == APILblClass_Text) {
                const GS::ObjectState* styleOS = item.Get ("style");
                auto penAndAnchorErr = TextLabelDetails::ApplyTextLabelPenAndAnchorFromStyle (styleOS, leaderLineOS, element.label, &mask);
                if (penAndAnchorErr.HasValue ()) {
                    executionResults (CreateFailedExecutionResult (*penAndAnchorErr));
                    continue;
                }
                if (styleOS != nullptr) {
                    // Same as ModifyTexts: applied before the content rebuild, which only the
                    // run-level fields need.
                    auto styleErr = TextLabelDetails::ApplyTextStyleSettableDetails (*styleOS, element.label.u.text, &mask, true);
                    if (styleErr.HasValue ()) {
                        executionResults (CreateFailedExecutionResult (*styleErr));
                        continue;
                    }
                }
                const bool styleChanged = (styleOS != nullptr) && TextLabelDetails::StyleNeedsContentRebuild (*styleOS);
                // See ModifyTexts for why the value-returning overloads are required here (the
                // pointer-returning Get never detects a plain scalar/array field).
                GS::UniString explicitContentTextCheck;
                GS::Array<GS::ObjectState> explicitContentRunsCheck;
                const bool explicitContent = item.Get ("text", explicitContentTextCheck) || item.Get ("runs", explicitContentRunsCheck);
                if (explicitContent || styleChanged) {
                    // See ModifyTexts for why: blank memo + non-Uni memomask, not a memo fetched
                    // via GetMemo first with the *Uni masks.
                    GS::ObjectState contentParams = item;
                    if (!explicitContent) {
                        // See ModifyTexts: the content read back with the style merged into its runs.
                        auto readErr = TextLabelDetails::ReadContentForStyleOnlyModify (element.header.guid, *styleOS, contentParams);
                        if (readErr.HasValue ()) {
                            executionResults (CreateFailedExecutionResult (*readErr));
                            continue;
                        }
                    }
                    auto applyErr = TextLabelDetails::ApplyTextContent (memo, element.label.u.text, contentParams);
                    if (applyErr.HasValue ()) {
                        executionResults (CreateFailedExecutionResult (*applyErr));
                        continue;
                    }
                    contentChanged = true;
                    ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.text.nLine);
                    ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.text.width);
                    ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.text.height);
                    ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.text.nonBreaking);
                    ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.text.useEolPos);
#ifndef ServerMainVers_2800
                    ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.text.charCode); // the content is UTF-16 (see ApplyTextContent)
#endif
                }
            } else {
                symbolStyleOS = item.Get ("symbolStyle");
                if (symbolStyleOS != nullptr) {
                    auto symbolStyleErr = TextLabelDetails::ApplyLabelSymbolStyleSettableDetails (*symbolStyleOS, element.label, &mask);
                    if (symbolStyleErr.HasValue ()) {
                        executionResults (CreateFailedExecutionResult (*symbolStyleErr));
                        continue;
                    }
                }
            }

            // The factors as read, or as the style sets them: a content write resets them, see KeepTextFactors.
            const double widthFactor = element.label.u.text.widthFactor;
            const double charSpaceFactor = element.label.u.text.charSpaceFactor;

            // An item that only moves the label changes nothing else.
            API_Element emptyMask = {};
            ACAPI_ELEMENT_MASK_CLEAR (emptyMask);
            const bool otherChanges = contentChanged || std::memcmp (&mask, &emptyMask, sizeof (API_Element)) != 0 || !coordinatesGiven;

            // The label as written, for the read-back below: ACAPI_Element_Change may write into element.
            const API_LabelType wantedLabel = element.label;
            // The content as it was, in the form ApplyTextContent takes, to put it back with a blank memo
            // as every content write here does (see ModifyTexts).
            GS::ObjectState contentAsReadParams;
            const bool contentWasRead = otherChanges && contentChanged && item.Get ("style") != nullptr &&
                !TextLabelDetails::ReadContentForStyleOnlyModify (element.header.guid, GS::ObjectState (), contentAsReadParams).HasValue ();
            if (otherChanges) {
                // withdel=true required - see ModifyTexts.
                err = ACAPI_Element_Change (&element, &mask, contentChanged ? &memo : nullptr, contentChanged ? TextContentMemoMask : 0, true);
                if (err == NoError && contentChanged) {
                    err = TextLabelDetails::KeepTextFactors (element.header.guid, widthFactor, charSpaceFactor);
                }
                if (err == NoError) {
                    changeReporter.MarkChanged (element.header.guid);
                }
            }
            if (err == NoError) {
                const GS::Optional<GS::UniString> arrowErr = CheckLabelArrowVisibleKept (element.header.guid, leaderLineOS);
                if (arrowErr.HasValue ()) {
                    executionResults (CreateFailedExecutionResult (APIERR_GENERAL, *arrowErr));
                    continue;
                }
            }
            const GS::ObjectState* labelStyleOS = item.Get ("style");
            if (err == NoError && otherChanges && labelStyleOS != nullptr && element.label.labelClass == APILblClass_Text) {
                // Read back: a Text label's anchor follows its leader line (ApplyTextLabelPenAndAnchorFromStyle).
                // When a field did not stick the item fails, and the label is put back as it was: the
                // fields written (the whole label is compared after it, PutElementBack), and the content
                // when it was written and could be read before (compared with how it read before).
                const auto putBack = [&] () -> GS::UniString {
                    if (contentChanged && !contentWasRead) {
                        return "its content could not be read before the change, so it could not be put back";
                    }
                    // The content goes back as every content write here does: a blank memo built from what
                    // was read before (see ModifyTexts), never an empty one.
                    API_ElementMemo restoreMemo = {};
                    const GS::OnExit restoreMemoGuard ([&restoreMemo] () { ACAPI_DisposeElemMemoHdls (&restoreMemo); });
                    if (contentChanged) {
                        API_Element scratch = labelAsRead;
                        if (TextLabelDetails::ApplyTextContent (restoreMemo, scratch.label.u.text, contentAsReadParams).HasValue ()) {
                            return "its content could not be rebuilt from what was read before the change, so it could not be put back";
                        }
                    }
                    // A content write resets the factors (KeepTextFactors), so they are written and checked after it.
                    GS::UniString why = PutElementBack (labelAsRead, mask, contentChanged ? &restoreMemo : nullptr, TextContentMemoMask,
                        [&mask, contentChanged] (const API_Element& before, const API_Element& after) { return TextLabelDetails::TextLabelPutBackDifferences (mask, before, after, contentChanged); },
                        [] (const API_ElementMemo& before, const API_ElementMemo& after) { return TextLabelDetails::TextContentDifferences (before, after); });
                    // Written and read back whatever PutElementBack answered, so the factors are back too
                    // when another field is not.
                    if (contentChanged) {
                        API_Element factors = {};
                        factors.header.guid = element.header.guid;
                        if (TextLabelDetails::KeepTextFactors (element.header.guid, labelAsRead.label.u.text.widthFactor, labelAsRead.label.u.text.charSpaceFactor) != NoError ||
                            ACAPI_Element_Get (&factors) != NoError ||
                            std::abs (factors.label.u.text.widthFactor - labelAsRead.label.u.text.widthFactor) > 1e-6 ||
                            std::abs (factors.label.u.text.charSpaceFactor - labelAsRead.label.u.text.charSpaceFactor) > 1e-6) {
                            why += (why.IsEmpty () ? GS::UniString () : GS::UniString ("; ")) + "its width and character spacing factors were not put back";
                        }
                    }
                    return why;
                };
                const auto refuse = [&] (const GS::UniString& notKept, const API_Element& kept) {
                    const GS::UniString notPutBack = putBack ();
                    executionResults (CreateFailedExecutionResult (APIERR_REFUSEDPAR, "Archicad did not keep:" + notKept +
                        ". A Text label anchors its text on the side its leader line comes from (it held " + GS::UniString (AnchorToString (kept.label.u.text.anchor)) +
                        "), on the line of leaderLine.anchorPoint, and draws its frame with the leader line's pen. " +
                        (notPutBack.IsEmpty () ? GS::UniString ("The label was put back as it was.") : "The label was not put back as it was: " + notPutBack + ".")));
                };
                API_Element changed = {};
                changed.header.guid = element.header.guid;
                if (ACAPI_Element_Get (&changed) != NoError) {
                    const GS::UniString notPutBack = putBack ();
                    executionResults (CreateFailedExecutionResult (APIERR_GENERAL, "The label could not be read back to check that Archicad kept its style. " +
                        (notPutBack.IsEmpty () ? GS::UniString ("The label was put back as it was.") : "The label was not put back as it was: " + notPutBack + ".")));
                    continue;
                }
                GS::UniString notKept = TextLabelDetails::TextLabelStyleFieldsNotKept (*labelStyleOS, wantedLabel, changed.label);
                if (!notKept.IsEmpty () && contentChanged) {
                    // The change with the content memo may leave these as they were, or not as
                    // given (contourOffset 0.5 read back as 5 together with a height, Archicad 30):
                    // written once more without the memo, as KeepTextFactors does for the factors.
                    API_Element againMask = {};
                    ACAPI_ELEMENT_MASK_CLEAR (againMask);
                    const auto keep = [&] (const char* key) { return labelStyleOS->Contains (GS::String (key)); };
                    if (keep ("angle")) { changed.label.u.text.angle = wantedLabel.u.text.angle; ACAPI_ELEMENT_MASK_SET (againMask, API_LabelType, u.text.angle); }
                    if (keep ("anchor")) { changed.label.u.text.anchor = wantedLabel.u.text.anchor; ACAPI_ELEMENT_MASK_SET (againMask, API_LabelType, u.text.anchor); }
                    if (keep ("contourOffset")) { changed.label.contourOffset = wantedLabel.u.text.contourOffset; ACAPI_ELEMENT_MASK_SET (againMask, API_LabelType, contourOffset); }
                    if (keep ("contourPenIndex")) { changed.label.pen = wantedLabel.pen; ACAPI_ELEMENT_MASK_SET (againMask, API_LabelType, pen); }
                    if (keep ("usedContour")) { changed.label.framed = wantedLabel.framed; ACAPI_ELEMENT_MASK_SET (againMask, API_LabelType, framed); }
                    API_Element reread = {};
                    reread.header.guid = element.header.guid;
                    if (ACAPI_Element_Change (&changed, &againMask, nullptr, 0, true) != NoError || ACAPI_Element_Get (&reread) != NoError) {
                        refuse (notKept + ", and writing them once more or reading the label back failed", changed);
                        continue;
                    }
                    notKept = TextLabelDetails::TextLabelStyleFieldsNotKept (*labelStyleOS, wantedLabel, reread.label);
                    changed = reread;
                }
                if (!notKept.IsEmpty ()) {
                    refuse (notKept, changed);
                    continue;
                }
            }
            if (err == NoError && symbolStyleOS != nullptr) {
                // Read back: no success when Archicad did not keep a given symbolStyle field. A field
                // the change did not keep is written once more with ACAPI_Element_ChangeParameters, the
                // other write path; one that still reads back different fails the item, and the label
                // is put back as it was and read back (every field written, PutElementBack).
                const auto putBack = [&] () -> GS::UniString {
                    return PutElementBack (labelAsRead, mask, nullptr, 0,
                        [symbolStyleOS] (const API_Element& before, const API_Element& after) { return TextLabelDetails::LabelSymbolStylePutBackDifferences (*symbolStyleOS, before.label, after.label); });
                };
                const auto putBackText = [] (const GS::UniString& notPutBack) {
                    return notPutBack.IsEmpty () ? GS::UniString ("The label was put back as it was.") : "The label was not put back as it was: " + notPutBack + ".";
                };
                API_Element changed = {};
                changed.header.guid = element.header.guid;
                if (ACAPI_Element_Get (&changed) != NoError) {
                    executionResults (CreateFailedExecutionResult (APIERR_GENERAL, "The label could not be read back to check that Archicad kept its symbolStyle. " + putBackText (putBack ())));
                    continue;
                }
                GS::UniString notKept = TextLabelDetails::LabelSymbolStyleFieldsNotApplied (*symbolStyleOS, wantedLabel, changed.label);
                if (!notKept.IsEmpty ()) {
                    API_Element again = changed;
                    again.label.u.symbol = wantedLabel.u.symbol;
                    again.label.u.head = changed.label.u.head;
                    API_Element reread = {};
                    reread.header.guid = element.header.guid;
                    if (ACAPI_Element_ChangeParameters ({ element.header.guid }, &again, nullptr, &mask) == NoError && ACAPI_Element_Get (&reread) == NoError) {
                        notKept = TextLabelDetails::LabelSymbolStyleFieldsNotApplied (*symbolStyleOS, wantedLabel, reread.label);
                    }
                }
                if (!notKept.IsEmpty ()) {
                    executionResults (CreateFailedExecutionResult (APIERR_REFUSEDPAR, "Archicad did not keep these symbolStyle fields of the Label: " + notKept + ". " + putBackText (putBack ())));
                    continue;
                }
            }
            if (err == NoError && coordinatesGiven) {
                bool moved = false;
                const GS::Optional<GS::UniString> moveErr = MoveLabelToCoordinates (element.header.guid, begCOS, midCOS, endCOS, moved);
                if (moved) {
                    changeReporter.MarkChanged (element.header.guid);
                }
                if (moveErr.HasValue ()) {
                    GS::UniString message = *moveErr;
                    if (otherChanges) {
                        message.Append (" The other given changes were made.");
                    }
                    executionResults (CreateFailedExecutionResult (APIERR_GENERAL, message));
                    continue;
                }
            }
            executionResults (err == NoError ? CreateSuccessfulExecutionResult () : CreateFailedExecutionResult (err, AddElementEditRefusal ("Failed to modify the Label.", err, element.header)));
        }
        return NoError;
    });

    changeReporter.Report ();

    return response;
}

ChangeTextContentCommand::ChangeTextContentCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ChangeTextContentCommand::GetName () const
{
    return "ChangeTextContent";
}

GS::Optional<GS::UniString> ChangeTextContentCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "contentChanges": {
                "type": "array",
                "description": "The content changes, applied in order (several changes of one element see the content as the previous one left it). Unlike ModifyTexts/ModifyLabels, the rest of the content is not rebuilt: the other runs, their styles and any autotext in them stay as they are, and the inserted piece takes the style of the character at 'from'.",
                "items": {
                    "$ref": "#/TextContentChange"
                }
            }
        },
        "additionalProperties": false,
        "required": ["contentChanges"]
    })";
}

GS::Optional<GS::UniString> ChangeTextContentCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": { "$ref": "#/ExecutionResults" }
        },
        "additionalProperties": false,
        "required": ["executionResults"]
    })";
}

namespace TextLabelDetails {
static GSErrCode GetTextContentMemo (const API_Guid& elemGuid, API_ElementMemo& memo);
static GS::UniString GetTextContentFromMemo (const API_ElementMemo& memo);
static GS::Optional<GS::UniString> GetRawTextContent (const API_Guid& elemGuid, const GS::UniString& contentAsRead);
} // namespace TextLabelDetails

GS::ObjectState ChangeTextContentCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> contentChanges;
    parameters.Get ("contentChanges", contentChanges);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    // ACAPI_Element_ChangeContent modifies the database, so it runs in an undo scope.
    ElementChangeReporter changeReporter;
    changeReporter.AddElementIdsOf (contentChanges);

    CallUndoableCommand ("ChangeTextContent",[&] () -> GSErrCode {
        for (const GS::ObjectState& change : contentChanges) {
            const GS::ObjectState* elementId = change.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            API_Element element = {};
            element.header.guid = GetGuidFromObjectState (*elementId);
            GSErrCode err = ACAPI_Element_Get (&element);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to find the element"));
                continue;
            }
            const API_ElemTypeID typeId = GetElemTypeId (element.header);
            if (typeId != API_TextID && !(typeId == API_LabelID && element.label.labelClass == APILblClass_Text)) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "Element is not a Text or a Label of the Text class."));
                continue;
            }

            Int32 from = 0;
            Int32 range = 0;
            GS::UniString content;
            change.Get ("from", from);
            change.Get ("range", range);
            change.Get ("content", content);
            if (from < 0 || range < 0) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "from and range must not be negative."));
                continue;
            }
            if (content.FindFirst (GS::UniChar (char ('\n'))) != MaxUIndex || content.FindFirst (GS::UniChar (char ('\r'))) != MaxUIndex) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "The content must not contain line ends."));
                continue;
            }

            // Archicad refuses an insertion at the end of the content (from = its length, range 0: -50 on AC26,
            // AC29, #3108), so an append replaces the last character with that character and the content. A
            // last character that is a line end is left as it is: it cannot go into the content, and Archicad
            // answers that call as it does.
            if (range == 0 && from > 0 && !content.IsEmpty ()) {
                API_ElementMemo memo = {};
                const GS::OnExit memoGuard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
                if (TextLabelDetails::GetTextContentMemo (element.header.guid, memo) == NoError) {
                    const GS::UniString contentAsRead = TextLabelDetails::GetTextContentFromMemo (memo);
                    const GS::Optional<GS::UniString> rawContent = TextLabelDetails::GetRawTextContent (element.header.guid, contentAsRead);
                    const GS::UniString current = rawContent.HasValue () ? *rawContent : contentAsRead;
                    if (static_cast<UIndex> (from) == current.GetLength ()) {
                        // A character outside the BMP is two UTF-16 units (a low surrogate last), as Archicad counts the positions.
                        const GS::uchar_t lastUnit = static_cast<GS::uchar_t> (current[static_cast<UIndex> (from - 1)]);
                        const UIndex lastLength = (from > 1 && lastUnit >= 0xDC00 && lastUnit <= 0xDFFF) ? 2 : 1;
                        const GS::UniString last = current.GetSubstring (static_cast<UIndex> (from) - lastLength, lastLength);
                        if (last.FindFirst (GS::UniChar (char ('\n'))) == MaxUIndex && last.FindFirst (GS::UniChar (char ('\r'))) == MaxUIndex) {
                            from -= static_cast<Int32> (lastLength);
                            range = static_cast<Int32> (lastLength);
                            content = last + content;
                        }
                    }
                }
            }

            // API_ContentPars has no count member: Archicad takes the number of pieces to change from the sizes
            // of the from, range, content and separator blocks, which the DevKit marks as GSPtr (the struct's
            // comments in the AC25 header), so they must be memory manager blocks from BMpAll. Stack and
            // std::vector memory made Archicad refuse every change, even an insertion at 0 (#1860). The content
            // is passed as UTF-8, terminated, but Archicad counts the positions, separator too, in characters
            // (UTF-16 units, as GetLength counts them): separator holds the end position of each piece in the
            // concatenated content, with one piece the content's length. A UTF-8 byte length there made every
            // accented or other non-ASCII content fail with APIERR_BADPARS (#3108).
            const auto contentCStr = content.ToCStr (CC_UTF8);
            const Int32 contentLength = Strlen32 (contentCStr.Get ());
            Int32* fromBlock = reinterpret_cast<Int32*> (BMpAll (sizeof (Int32)));
            Int32* rangeBlock = reinterpret_cast<Int32*> (BMpAll (sizeof (Int32)));
            Int32* separatorBlock = reinterpret_cast<Int32*> (BMpAll (sizeof (Int32)));
            char* contentBlock = reinterpret_cast<char*> (BMpAll (contentLength + 1));
            const GS::OnExit blocksGuard ([&] () {
                for (GSPtr block : { reinterpret_cast<GSPtr> (fromBlock), reinterpret_cast<GSPtr> (rangeBlock), reinterpret_cast<GSPtr> (separatorBlock), reinterpret_cast<GSPtr> (contentBlock) }) {
                    if (block != nullptr) {
                        BMpFree (block);
                    }
                }
            });
            if (fromBlock == nullptr || rangeBlock == nullptr || separatorBlock == nullptr || contentBlock == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_MEMFULL, "Failed to allocate the content change."));
                continue;
            }
            *fromBlock = from;
            *rangeBlock = range;
            *separatorBlock = static_cast<Int32> (content.GetLength ());
            std::copy (contentCStr.Get (), contentCStr.Get () + contentLength + 1, contentBlock);

            API_ContentPars contentPars = {};
            contentPars.head = element.header;
            contentPars.from = fromBlock;
            contentPars.range = rangeBlock;
            contentPars.content = contentBlock;
            contentPars.separator = separatorBlock;

            err = ACAPI_Element_ChangeContent (&contentPars);
            if (err == NoError) {
                changeReporter.MarkChanged (element.header.guid);
                executionResults (CreateSuccessfulExecutionResult ());
            } else if (err == APIERR_PAROVERLAP) {
                executionResults (CreateFailedExecutionResult (err, "The range reaches over a line end into another paragraph."));
            } else if (err == APIERR_PAROVERFLOW) {
                executionResults (CreateFailedExecutionResult (err, "from is past the end of the content."));
            } else {
                executionResults (CreateFailedExecutionResult (err, AddElementEditRefusal ("Failed to change the content.", err, element.header)));
            }
        }
        return NoError;
    });

    changeReporter.Report ();

    return response;
}

CreateMeshesCommand::CreateMeshesCommand () :
    CreateElementsCommandBase ("CreateMeshes", API_MeshID, "meshesData")
{}

GS::Optional<GS::UniString> CreateMeshesCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "meshesData": {
            "type": "array",
            "description": "Array of data to create Meshes.",
            "items": {
                "type": "object",
                "description" : "The parameters of the new Mesh.",
                "properties" : {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new element (the ID field of the Settings dialog, shown in schedules and labels; the same string GetDetailsOfElements returns as id). When omitted the element gets the next automatic ID of its tool."
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "layerIndex": {
                        "type": "integer",
                        "minimum": 1,
                        "description": "Optional layer attribute index to place the new element on. It must be an existing, unlocked layer. When omitted the element gets the layer of the favorite or of the tool defaults."
                    },
                    "floorIndex": {
                        "type": "integer"
                    },
                    "level": {
                        "type": "number",
                        "description": "The Z reference level of coordinates."
                    },
                    "skirtType": {
                        "$ref": "#/MeshSkirtType"
                    },
                    "skirtLevel": {
                        "type": "number",
                        "description": "The height of the skirt."
                    },
                    "buildingMaterialId": {
                        "$ref": "#/AttributeId",
                        "description": "Optional building material of the mesh. Its top, side and bottom surface overrides are cleared, also one from the Mesh tool defaults, so the mesh shows the building material's own surface; topMaterial, sideMaterial and bottomMaterial given in the same item are applied after that."
                    },
                    "topMaterial": {
                        "$ref": "#/OverriddenMaterial",
                        "description": "Optional override of the surface of the top of the mesh; overridden false clears the override."
                    },
                    "sideMaterial": {
                        "$ref": "#/OverriddenMaterial",
                        "description": "Optional override of the surface of the sides (skirt) of the mesh; overridden false clears the override."
                    },
                    "bottomMaterial": {
                        "$ref": "#/OverriddenMaterial",
                        "description": "Optional override of the surface of the bottom of the mesh; overridden false clears the override."
                    },
                    "materialsChained": {
                        "type": "boolean",
                        "description": "Optional: whether the surface overrides are chained (the chain button of the Model panel)."
                    },
                    "visibility": {
                        "$ref": "#/StoryVisibility",
                        "description": "Optional: the stories the contour of the mesh is shown on. Only the given fields change."
                    },
                    "fillVisibility": {
                        "$ref": "#/StoryVisibility",
                        "description": "Optional: the stories the cover fill of the mesh is shown on. Only the given fields change."
                    },
                    "cutFillPen": {
                        "$ref": "#/OverriddenPen",
                        "description": "Optional override of the pen of the cut fill (shown on solid meshes); overridden false clears the override."
                    },
                    "cutFillBackgroundPen": {
                        "$ref": "#/OverriddenPen",
                        "description": "Optional override of the background pen of the cut fill (shown on solid meshes); overridden false clears the override."
                    },
                    "sectionContourPen": {
                        "type": "integer",
                        "description": "Optional pen of the contour of the mesh where it is cut in sections."
                    },
                    "floorFill": {
                        "$ref": "#/MeshFloorFill",
                        "description": "Optional cover fill of the mesh in the floor plan. Only the given fields change."
                    },
                    "ridges": {
                        "$ref": "#/MeshRidges"
                    },
                    "showLines": {
                        "type": "boolean",
                        "description": "Whether to show secondary mesh lines (level lines other than the user-defined ones) on plan."
                    },
                    "contourPen": {
                        "type": "integer",
                        "description": "Optional pen attribute index for the mesh's contour line."
                    },
                    "levelPen": {
                        "type": "integer",
                        "description": "Optional pen attribute index for the mesh's level lines."
                    },
                    "lineTypeIndex": {
                        "type": "integer",
                        "description": "Optional line type attribute index for the mesh's contour."
                    },
                    "polygonCoordinates": {
                        "type": "array",
                        "description": "The 3D coordinates of the outline polygon of the mesh.",
                        "items": {
                            "$ref": "#/Coordinate3D"
                        },
                        "minItems": 3
                    },
                    "polygonArcs": {
                        "type": "array",
                        "description": "Polygon outline arcs of the mesh.",
                        "items": {
                            "$ref": "#/PolyArc"
                        }
                    },
                    "holes" : {
                        "$ref": "#/Holes3D"
                    },
                    "sublines": {
                        "type": "array",
                        "description": "The leveling sublines inside the polygon of the mesh.",
                        "items": {
                            "$ref": "#/MeshSubline"
                        },
                        "minItems": 1
                    }
                },
                "additionalProperties": false,
                "required": [
                    "polygonCoordinates"
                ]
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "meshesData"
    ]
})";
}

GS::Optional<GS::ObjectState> CreateMeshesCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& /*stories*/, const GS::ObjectState& parameters) const
{
    const GS::Optional<GS::ObjectState> layerError = ApplyLayerIndexFromParameters (parameters, element);
    if (layerError.HasValue ()) {
        return layerError;
    }

    parameters.Get ("floorIndex", element.header.floorInd);
    parameters.Get ("level", element.mesh.level);
    parameters.Get ("skirtLevel", element.mesh.skirtLevel);
    GS::UniString skirtType;
    parameters.Get ("skirtType", skirtType);
    GS::UniString ridges;
    if (parameters.Get ("ridges", ridges)) {
        if (ridges == "AllSharp") {
            element.mesh.smoothRidges = APIRidge_AllSharp;
        } else if (ridges == "AllSmooth") {
            element.mesh.smoothRidges = APIRidge_AllSmooth;
        } else if (ridges == "UserDefined") {
            element.mesh.smoothRidges = APIRidge_UserSharp;
        }
    }

    bool showLines = false;
    if (parameters.Get ("showLines", showLines)) {
        element.mesh.showLines = showLines ? 1 : 0;
    }

    short contourPen = 0;
    if (parameters.Get ("contourPen", contourPen) && contourPen > 0) {
        element.mesh.contPen = contourPen;
    }

    short levelPen = 0;
    if (parameters.Get ("levelPen", levelPen) && levelPen > 0) {
        element.mesh.levelPen = levelPen;
    }

    Int32 lineTypeIndex = 0;
    if (parameters.Get ("lineTypeIndex", lineTypeIndex) && lineTypeIndex > 0) {
        // Archicad 30 creates the mesh with a line type the project does not have (#3727), so it is
        // refused here, in the words Archicad's refusals get (GetMissingIndicesOfNewElement).
        if (!AttributeIndexExists (API_LinetypeID, lineTypeIndex)) {
            return CreateErrorResponse (APIERR_BADINDEX, GS::UniString::Printf (
                "Failed to create new Mesh. These indices of the new Mesh are not in this project: line type %d (mesh.ltypeInd, from the request).",
                static_cast<int> (lineTypeIndex)));
        }
        element.mesh.ltypeInd = ACAPI_CreateAttributeIndex (lineTypeIndex);
    }

    if (skirtType == "SurfaceOnlyWithoutSkirt") {
        element.mesh.skirt = 3;
    } else if (skirtType == "WithSkirt") {
        element.mesh.skirt = 2;
    } else if (skirtType == "SolidBodyWithSkirt") {
        element.mesh.skirt = 1;
    }

    GS::Array<GS::ObjectState> polygonCoordinates;
    GS::Array<GS::ObjectState> polygonArcs;
    GS::Array<GS::ObjectState> holes;
    parameters.Get ("polygonCoordinates", polygonCoordinates);
    parameters.Get ("polygonArcs", polygonArcs);
    parameters.Get ("holes", holes);

    auto geoErr = BuildMeshPolyMemoFromGeometry (element, memo, polygonCoordinates, polygonArcs, holes);
    if (geoErr.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, geoErr.Get ());
    }

    GS::Array<GS::ObjectState> sublines;
    parameters.Get ("sublines", sublines);
    BuildMeshSublinesMemoFromGeometry (element, memo, sublines);

    // Building material and surfaces of the mesh, written as ModifyMeshes writes them (#2630);
    // ACAPI_Element_Create does not use the mask. A given building material clears the top, side
    // and bottom surface overrides of the tool defaults first, so the mesh shows the building
    // material's own surface unless the item gives its own overrides.
    API_Element unusedMask = {};
    ACAPI_ELEMENT_MASK_CLEAR (unusedMask);
    bool surfacesChanged = false;
    const GS::Optional<GS::UniString> surfacesError = ApplyMeshStructureAndSurfaces (element, unusedMask, parameters, true, surfacesChanged);
    if (surfacesError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, surfacesError.Get ());
    }

    // Floor plan and section settings, written as ModifyMeshes writes them (#2630).
    bool floorPlanChanged = false;
    const GS::Optional<GS::UniString> floorPlanError = ApplyMeshFloorPlanAndSection (element, unusedMask, parameters, floorPlanChanged);
    if (floorPlanError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, floorPlanError.Get ());
    }

    return {};
}

CreateRailingsCommand::CreateRailingsCommand () :
    CreateElementsCommandBase ("CreateRailings", API_RailingID, "railingsData")
{
}

// ACAPI_Element_Create puts a new railing on the story that is active in the floor plan, whatever
// header.floorInd says (confirmed live: with the basement active, floorIndex 0 and 1 both gave a railing
// homed on the basement, with bottomOffset recomputed from the vertex elevations). As CreateZones does for
// automatic zones (#853), the items are created in groups of one story each, with that story made active
// (APIStory_GoTo), and the previously active story is put back afterwards. The responses keep the order
// of the request. A call whose items all stay on the active story runs exactly as before.
GS::ObjectState CreateRailingsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const
{
    const GS::ObjectState response = CreateOnTheirStories (parameters, processControl);

    // No success when nothing was created (#3206): ACAPI_Element_Create answered NoError for a
    // railing of a favorite whose posts, rails and panels were not loaded, and the project then
    // had no such railing. So every railing the response names is read back once the undoable
    // commands are over, and an item whose railing cannot be read answers an error instead.
    GS::Array<GS::ObjectState> elements;
    if (!response.Get ("elements", elements)) {
        return response;
    }
    GS::ObjectState checkedResponse;
    const auto& checkedElements = checkedResponse.AddList<GS::ObjectState> ("elements");
    for (const GS::ObjectState& item : elements) {
        const GS::ObjectState* elementId = item.Get ("elementId");
        if (elementId == nullptr) {
            checkedElements (item);
            continue;
        }
        const API_Guid railingGuid = GetGuidFromObjectState (*elementId);
        if (IsRailingInProject (railingGuid)) {
            checkedElements (item);
            continue;
        }

        // A railing whose header can still be read but whose element cannot is deleted, so the
        // error never leaves an unreadable railing behind that the response does not name.
        GS::UniString outcome = "so it was not created";
        API_Elem_Head header = {};
        if (LoadElementHeaderByGuid (railingGuid, header)) {
            ACAPI_CallUndoableCommand ("Create Railing", [&] () -> GSErrCode {
                outcome = DeleteUnfinishedElement (railingGuid);
                return NoError;
            });
        }
        checkedElements (CreateErrorResponse (APIERR_GENERAL,
            "Archicad answered that it created the Railing, but the new Railing cannot be read back from the project, " + outcome +
            ". A usual cause is a favorite or template whose posts, rails, handrails or panels are library parts that are not loaded in the project: load them, or use another favorite."));
    }
    return checkedResponse;
}

bool IsRailingInProject (const API_Guid& railingGuid)
{
    if (railingGuid == APINULLGuid || !DoesElementExist (railingGuid, API_RailingID)) {
        return false;
    }
    API_Element element = {};
    element.header.guid = railingGuid;
    return ACAPI_Element_Get (&element) == NoError;
}

GS::ObjectState CreateRailingsCommand::CreateOnTheirStories (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const
{
    GS::Array<GS::ObjectState> railingsData;
    parameters.Get (arrayFieldName, railingsData);

    API_StoryInfo storyInfo = {};
    const GSErrCode storyErr = ACAPI_ProjectSetting_GetStorySettings (&storyInfo);
    BMKillHandle (reinterpret_cast<GSHandle*> (&storyInfo.data));
    if (storyErr != NoError) {
        return CreateElementsCommandBase::Execute (parameters, processControl);
    }
    const short originalActStory = storyInfo.actStory;

    std::vector<short> itemStories;
    std::vector<short> storiesInOrder;
    itemStories.reserve (railingsData.GetSize ());
    for (const GS::ObjectState& data : railingsData) {
        short story = originalActStory;
        // Without floorIndex, a railing made from templateElementId goes to the template's home story.
        const GS::ObjectState* templateId = data.Get ("templateElementId");
        if (!data.Get ("floorIndex", story) && templateId != nullptr) {
            API_Elem_Head templateHead = {};
            templateHead.guid = GetGuidFromObjectState (*templateId);
            if (ACAPI_Element_GetHeader (&templateHead) == NoError) {
                story = templateHead.floorInd;
            }
        }
        itemStories.push_back (story);
        if (std::find (storiesInOrder.begin (), storiesInOrder.end (), story) == storiesInOrder.end ()) {
            storiesInOrder.push_back (story);
        }
    }

    const bool needsStorySwitch = std::any_of (itemStories.begin (), itemStories.end (),
        [&] (short story) { return story != originalActStory; });
    if (!needsStorySwitch) {
        return CreateElementsCommandBase::Execute (parameters, processControl);
    }

    short activeStory = originalActStory;
    const GS::OnExit restoreActiveStory ([&] () {
        if (activeStory != originalActStory) {
            API_StoryCmdType storyCmd = {};
            storyCmd.action = APIStory_GoTo;
            storyCmd.index  = originalActStory;
            ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
        }
    });

    std::vector<GS::ObjectState> results (railingsData.GetSize ());
    for (const short story : storiesInOrder) {
        GS::ObjectState groupParameters;
        const auto& groupItems = groupParameters.AddList<GS::ObjectState> (arrayFieldName);
        std::vector<size_t> groupIndices;
        for (size_t i = 0; i < itemStories.size (); ++i) {
            if (itemStories[i] == story) {
                groupItems (railingsData[static_cast<GS::UIndex> (i)]);
                groupIndices.push_back (i);
            }
        }

        if (story != activeStory) {
            API_StoryCmdType storyCmd = {};
            storyCmd.action = APIStory_GoTo;
            storyCmd.index  = story;
            const GSErrCode err = ACAPI_ProjectSetting_ChangeStorySettings (&storyCmd);
            if (err != NoError) {
                const GS::UniString message = GS::UniString::Printf (
                    "Failed to activate story %d in the floor plan, where the railing is created; see GetStories for the valid story indices.",
                    static_cast<int> (story));
                for (const size_t i : groupIndices) {
                    results[i] = CreateErrorResponse (err, message);
                }
                continue;
            }
            activeStory = story;
        }

        const GS::ObjectState groupResponse = CreateElementsCommandBase::Execute (groupParameters, processControl);
        GS::Array<GS::ObjectState> groupElements;
        groupResponse.Get ("elements", groupElements);
        for (size_t k = 0; k < groupIndices.size (); ++k) {
            results[groupIndices[k]] = k < groupElements.GetSize ()
                ? groupElements[static_cast<GS::UIndex> (k)]
                : CreateErrorResponse (APIERR_GENERAL, "Failed to create the Railing.");
        }
    }

    GS::ObjectState response;
    const auto& elements = response.AddList<GS::ObjectState> ("elements");
    for (const GS::ObjectState& result : results) {
        elements (result);
    }
    return response;
}

GS::Optional<GS::UniString> CreateRailingsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "railingsData": {
            "type": "array",
            "description": "Array of data to create Railings.",
            "items": {
                "type": "object",
                "description": "The parameters of the new Railing. Everything not given here - the posts, rails, handrails, toprails, panels and balusters - comes from the favorite or from the Railing tool defaults of the open project. Archicad generates one node per vertex and one segment per pair of consecutive vertices from them.",
                "properties": {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new element (the ID field of the Settings dialog, shown in schedules and labels; the same string GetDetailsOfElements returns as id). When omitted the element gets the next automatic ID of its tool."
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "templateElementId": {
                        "$ref": "#/ElementId",
                        "description": "Optional existing Railing whose settings the new railing takes instead of the tool defaults (or the favorite): its node and segment settings, from which the posts, rails, handrails, toprails, panels and balusters are generated, its story visibility, pens, bottom offset, layer, home story and renovation status. floorIndex, bottomOffset and height given here override them. The reference line of a railing cannot be changed through the Archicad API, so a railing is given a new reference line by creating it again with itself as templateElementId and deleting the old one."
                    },
                    "coordinates": {
                        "type": "array",
                        "description": "The 2D coordinates of the reference line of the railing on the floor plan. Each pair of consecutive coordinates becomes one straight segment.",
                        "items": {
                            "$ref": "#/Coordinate2D"
                        },
                        "minItems": 2
                    },
                    "floorIndex": {
                        "type": "integer",
                        "description": "Optional floor index (home story) of the railing. The story is made active in the floor plan while the railing is created and the previously active story is restored afterwards. When omitted, the current story."
                    },
                    "bottomOffset": {
                        "type": "number",
                        "description": "Optional base height of the railing relative to the floor level. When omitted, the value of the favorite (or of the Railing tool defaults) is kept."
                    },
                    "height": {
                        "type": "number",
                        "description": "Optional height of the railing segments. When omitted, the segment height of the favorite (or of the Railing tool defaults) is kept.",
                        "minimum": 0.0, "not": {"enum": [0.0]}
                    }
                },
                "additionalProperties": false,
                "required": [
                    "coordinates"
                ]
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "railingsData"
    ]
})";
}

// templateElementId of CreateRailings and CreateRailingsFromPolyline (see the comment inside). Returns the
// error response of a template that is not a railing or whose settings could not be taken over.
static GS::Optional<GS::ObjectState> ApplyRailingTemplate (const GS::ObjectState& parameters, API_Element& element, API_ElementMemo& memo)
{
    // templateElementId: the settings of an existing railing replace the tool defaults. Part of them is held by
    // API_RailingType (defNode, defSegment, the pens, the story visibility), but Archicad generates the posts,
    // rails, handrails, toprails, panels and balusters from the subelement defaults in the memo as well, so copying
    // the element alone gave a railing in between the template and the tool defaults (confirmed live). The template
    // is therefore made the Railing tool default for a moment, as picking up its parameters does in Archicad, the
    // defaults are read back as the new element, and the previous tool defaults are put back.
    const GS::ObjectState* templateId = parameters.Get ("templateElementId");
    if (templateId != nullptr) {
        API_Element templ = {};
        templ.header.guid = GetGuidFromObjectState (*templateId);
        if (ACAPI_Element_Get (&templ) != NoError) {
            return CreateErrorResponse (APIERR_BADID, "templateElementId: the element was not found.");
        }
        if (GetElemTypeId (templ.header) != API_RailingID) {
            return CreateErrorResponse (APIERR_BADPARS, "templateElementId: the element is not a Railing.");
        }
        API_ElementMemo templMemo = {};
        const GS::OnExit templMemoGuard ([&templMemo] () { ACAPI_DisposeElemMemoHdls (&templMemo); });
        GSErrCode err = ACAPI_Element_GetMemo (templ.header.guid, &templMemo);
        if (err != NoError) {
            return CreateErrorResponse (err, "templateElementId: the settings of the railing could not be read.");
        }

        API_Element previousDefaults = {};
        API_ElementMemo previousDefaultsMemo = {};
        const GS::OnExit previousDefaultsGuard ([&previousDefaultsMemo] () { ACAPI_DisposeElemMemoHdls (&previousDefaultsMemo); });
#ifdef ServerMainVers_2600
        previousDefaults.header.type = API_RailingID;
#else
        previousDefaults.header.typeID = API_RailingID;
#endif
        err = ACAPI_Element_GetDefaults (&previousDefaults, &previousDefaultsMemo);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to read the Railing tool defaults.");
        }

        // The previous tool defaults are put back through a temporary favorite where it can be made (see
        // RailingDefaultsKeeper): ACAPI_Element_ChangeDefaults with them left the next RecreateRailings of
        // another check unable to make its railing (confirmed live on Archicad 30 INT, build 3001).
#ifdef ServerMainVers_2900
        RailingDefaultsKeeper keptDefaults;
        keptDefaults.Save (previousDefaults, previousDefaultsMemo);
#endif
        API_Element fullMask;
        ACAPI_ELEMENT_MASK_SETFULL (fullMask);
        err = ACAPI_Element_ChangeDefaults (&templ, &templMemo, &fullMask);
        if (err == NoError) {
            ACAPI_DisposeElemMemoHdls (&memo);
            memo = {};
            const API_Elem_Head head = element.header;
            element = {};
            element.header = head;
            err = ACAPI_Element_GetDefaults (&element, &memo);
        }
#ifdef ServerMainVers_2900
        if (!keptDefaults.IsSaved () || keptDefaults.Restore () != NoError)
#endif
        {
            ACAPI_Element_ChangeDefaults (&previousDefaults, &previousDefaultsMemo, &fullMask);
        }
        if (err != NoError) {
            return CreateErrorResponse (err, "templateElementId: the settings of the railing could not be taken over.");
        }

        // The new railing keeps the story link of the tool defaults (the template's would place it relative to the
        // story it was created from), and takes the template's layer, bottom offset and home story. The renovation
        // status is in the element header, which the tool defaults do not take over, so it is copied as well; but
        // ACAPI_Element_Create still gives a railing the tool defaults' status, so AfterCreateWithReason sets the
        // template's on the new railing (#3146).
        element.railing.linkToSettings = previousDefaults.railing.linkToSettings;
        element.railing.bottomOffset = templ.railing.bottomOffset;
        element.header.layer = templ.header.layer;
        element.header.floorInd = templ.header.floorInd;
        element.header.renovationStatus = templ.header.renovationStatus;
        element.header.renovationFilterGuid = templ.header.renovationFilterGuid;
    }
    return {};
}

// A railing made from a favorite on Archicad 29 and later is created with the GDL parameters of its
// posts, rails, panels and balusters (CreateRailingFromFavoriteDefaults); every other railing as the
// other Create commands make their elements.
GS::Optional<GS::ObjectState> CreateRailingsCommand::CreateElement (API_Element& element, API_ElementMemo& memo, const GS::ObjectState& parameters) const
{
#ifdef ServerMainVers_2900
    GS::UniString railingFavoriteName;
    if (parameters.Get ("favoriteName", railingFavoriteName) && !railingFavoriteName.IsEmpty () && parameters.Get ("templateElementId") == nullptr) {
        const API_Element requestedElement = element;
        const GSErrCode err = CreateRailingFromFavoriteDefaults (railingFavoriteName, element, memo);
        if (err != NoError) {
            return CreateFailureResponse (err, requestedElement, memo, parameters);
        }
        return {};
    }
#endif
    return CreateElementsCommandBase::CreateElement (element, memo, parameters);
}

// ApplyRailingTemplate copies the template's renovation status into the header, but ACAPI_Element_Create
// gives a railing the renovation status of the Railing tool defaults whatever the header says (confirmed live
// in AC29 after #3150, while the same copy works for curtain walls). So, as RecreateRailings carries the
// element categories over, the template's Renovation Status and Renovation Filter category values are set on
// the new railing after it was created and read back; a value Archicad did not keep fails the item, and the
// base class deletes the new railing again.
GSErrCode CreateRailingsCommand::AfterCreateWithReason (const API_Element& /*requestedElement*/, const API_Guid& newElementGuid, const GS::ObjectState& parameters, GS::UniString& failureReason) const
{
    const GS::ObjectState* templateId = parameters.Get ("templateElementId");
    if (templateId == nullptr) {
        return NoError;
    }
    const API_Guid templateGuid = GetGuidFromObjectState (*templateId);

    GS::Array<API_ElemCategory> categories;
    GSErrCode err = TAPIR_GetElementCategories (categories);
    if (err != NoError) {
        failureReason = "the element categories could not be read, so the renovation status of templateElementId could not be taken over";
        return err;
    }
    for (const API_ElemCategory& category : categories) {
        if (category.categoryID != API_ElemCategory_RenovationStatus && category.categoryID != API_ElemCategory_RenovationFilter) {
            continue;
        }
        const char* categoryName = category.categoryID == API_ElemCategory_RenovationStatus ? "renovation status" : "renovation filter";

        // A category the template has no value in is left as the tool defaults gave it.
        API_ElemCategoryValue templateValue = {};
        if (TAPIR_Element_GetCategoryValue (templateGuid, category, templateValue) != NoError || templateValue.guid == APINULLGuid) {
            continue;
        }
        API_ElemCategoryValue newValue = {};
        if (TAPIR_Element_GetCategoryValue (newElementGuid, category, newValue) == NoError && newValue.guid == templateValue.guid) {
            continue;
        }

        templateValue.category = category;
        err = TAPIR_Element_SetCategoryValue (newElementGuid, templateValue);
        if (err != NoError) {
            failureReason = "the " + GS::UniString (categoryName) + " of templateElementId could not be set on the new railing";
            return err;
        }
        newValue = {};
        err = TAPIR_Element_GetCategoryValue (newElementGuid, category, newValue);
        if (err != NoError || newValue.guid != templateValue.guid) {
            failureReason = "Archicad did not keep the " + GS::UniString (categoryName) + " of templateElementId on the new railing";
            return err != NoError ? err : APIERR_GENERAL;
        }
    }
    return NoError;
}

GS::Optional<GS::ObjectState> CreateRailingsCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const
{
    GS::Array<GS::ObjectState> coordinates;
    parameters.Get ("coordinates", coordinates);
    if (coordinates.GetSize () < 2) {
        return CreateErrorResponse (APIERR_BADPARS, "coordinates must have at least 2 points.");
    }
    for (UIndex i = 1; i < coordinates.GetSize (); ++i) {
        if (IsSame2DCoordinate (coordinates[i - 1], coordinates[i])) {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("Zero-length segment: coordinates[%u] and coordinates[%u] are identical.", i - 1, i));
        }
    }

    {
        const GS::Optional<GS::ObjectState> templateError = ApplyRailingTemplate (parameters, element, memo);
        if (templateError.HasValue ()) {
            return templateError;
        }
    }

    short floorIndex = 0;
    if (parameters.Get ("floorIndex", floorIndex)) {
        element.header.floorInd = floorIndex;
    }
    parameters.Get ("bottomOffset", element.railing.bottomOffset);
    // The height is a segment setting; defSegment is the segment every generated segment is made from.
    parameters.Get ("height", element.railing.defSegment.height);

    // Only the reference line is written, as in the DevKit's Element_Test (Do_CreateRailing): memo.coords
    // from index 1 (index 0 is unused) and one relative z per vertex. ACAPI_Element_Create generates the
    // nodes, segments, posts and rails from defNode/defSegment and the subelement defaults in the memo.
    const UInt32 nCoords = coordinates.GetSize ();
    if (memo.coords != nullptr) {
        BMKillHandle (reinterpret_cast<GSHandle*> (&memo.coords));
    }
    if (memo.parcs != nullptr) {
        BMKillHandle (reinterpret_cast<GSHandle*> (&memo.parcs));
    }
    if (memo.polyZCoords != nullptr) {
        BMKillHandle (reinterpret_cast<GSHandle*> (&memo.polyZCoords));
    }
    memo.coords = reinterpret_cast<API_Coord**> (BMAllocateHandle ((nCoords + 1) * sizeof (API_Coord), ALLOCATE_CLEAR, 0));
    for (UIndex i = 0; i < nCoords; ++i) {
        (*memo.coords)[i + 1] = Get2DCoordinateFromObjectState (coordinates[i]);
    }
    // polyZCoords is the elevation of each vertex: Archicad takes the base of the railing from it and
    // derives bottomOffset from it, so every vertex gets the level of the home story plus bottomOffset.
    const double baseZ = GetZPos (element.header.floorInd, element.railing.bottomOffset, stories);
    memo.polyZCoords = reinterpret_cast<double**> (BMAllocateHandle ((nCoords + 1) * sizeof (double), ALLOCATE_CLEAR, 0));
    for (UIndex i = 1; i <= nCoords; ++i) {
        (*memo.polyZCoords)[i] = baseZ;
    }
    element.railing.nVertices = nCoords;

    return {};
}

GS::String CreateRailingsFromPolylineCommand::GetName () const
{
    return "CreateRailingsFromPolyline";
}

GS::Optional<GS::UniString> CreateRailingsFromPolylineCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "railingsData": {
            "type": "array",
            "description": "Array of data to create Railings.",
            "items": {
                "type": "object",
                "description": "The parameters of the new Railing. Everything not given here - the posts, rails, handrails, toprails, panels and balusters - comes from the favorite or from the Railing tool defaults of the open project. Archicad generates one node per vertex and one segment per pair of consecutive vertices from them.",
                "properties": {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new element (the ID field of the Settings dialog, shown in schedules and labels; the same string GetDetailsOfElements returns as id). When omitted the element gets the next automatic ID of its tool."
                    },
                    "floorIndex": {
                        "type": "integer",
                        "description": "Optional floor index (home story) of the railing. The story is made active in the floor plan while the railing is created and the previously active story is restored afterwards. When omitted, the current story."
                    },
                    "polylineCoordinates": {
                        "type": "array",
                        "description": "The nodes of the reference line of the railing. z is the elevation of the node relative to the floor level of the home story, so the railing can climb or descend along its segments.",
                        "items": {
                            "$ref": "#/Coordinate3D"
                        },
                        "minItems": 2
                    },
                    "polylineArcs": {
                        "type": "array",
                        "description": "Optional arc segments of the reference line. begIndex and endIndex are indices into polylineCoordinates and must be consecutive (endIndex = begIndex + 1).",
                        "items": {
                            "$ref": "#/PolyArc"
                        }
                    },
                    "height": {
                        "type": "number",
                        "description": "Optional height of the railing segments. When omitted, the segment height of the favorite (or of the Railing tool defaults) is kept.",
                        "minimum": 0.0, "not": {"enum": [0.0]}
                    },
                    "templateElementId": {
                        "$ref": "#/ElementId",
                        "description": "Optional existing Railing whose settings the new railing takes instead of the tool defaults (or the favorite), as in CreateRailings: its node and segment settings, from which the posts, rails, handrails, toprails, panels and balusters are generated, its story visibility, pens, layer, home story and renovation status. floorIndex and height given here override them. With itself as template, a railing is given a new 3D reference line by creating it again and deleting the old one."
                    }
                },
                "additionalProperties": false,
                "required": [
                    "polylineCoordinates"
                ]
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "railingsData"
    ]
})";
}

GS::Optional<GS::ObjectState> CreateRailingsFromPolylineCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const
{
    GS::Array<GS::ObjectState> coordinates;
    GS::Array<GS::ObjectState> arcs;
    parameters.Get ("polylineCoordinates", coordinates);
    parameters.Get ("polylineArcs", arcs);
    const Int32 nCoords = (Int32) coordinates.GetSize ();
    if (nCoords < 2) {
        return CreateErrorResponse (APIERR_BADPARS, "polylineCoordinates must have at least 2 points.");
    }
    for (UIndex i = 1; i < coordinates.GetSize (); ++i) {
        if (IsSame2DCoordinate (coordinates[i - 1], coordinates[i])) {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("Zero-length segment: polylineCoordinates[%u] and polylineCoordinates[%u] have the same x and y.", i - 1, i));
        }
    }
    // The memo indices start at 1 (index 0 is unused), so the arcs are shifted by one.
    const GS::Array<API_PolyArc> polyArcs = GetPolyArcs (arcs, 1);
    for (const API_PolyArc& arc : polyArcs) {
        if (arc.begIndex < 1 || arc.endIndex > nCoords || arc.endIndex != arc.begIndex + 1) {
            return CreateErrorResponse (APIERR_BADPARS, "Each item of polylineArcs must connect two consecutive points of polylineCoordinates.");
        }
    }

    {
        const GS::Optional<GS::ObjectState> templateError = ApplyRailingTemplate (parameters, element, memo);
        if (templateError.HasValue ()) {
            return templateError;
        }
    }

    short floorIndex = 0;
    if (parameters.Get ("floorIndex", floorIndex)) {
        element.header.floorInd = floorIndex;
    }
    parameters.Get ("height", element.railing.defSegment.height);

    // As in CreateRailings, only the reference line is written; the segment, post, rail and panel
    // definitions in the memo of the defaults are kept. polyZCoords holds the elevation of each vertex,
    // from which Archicad derives bottomOffset, so the z of the request is taken from the home story.
    if (memo.coords != nullptr) {
        BMKillHandle (reinterpret_cast<GSHandle*> (&memo.coords));
    }
    if (memo.parcs != nullptr) {
        BMKillHandle (reinterpret_cast<GSHandle*> (&memo.parcs));
    }
    if (memo.polyZCoords != nullptr) {
        BMKillHandle (reinterpret_cast<GSHandle*> (&memo.polyZCoords));
    }
    memo.coords = reinterpret_cast<API_Coord**> (BMAllocateHandle ((nCoords + 1) * sizeof (API_Coord), ALLOCATE_CLEAR, 0));
    memo.polyZCoords = reinterpret_cast<double**> (BMAllocateHandle ((nCoords + 1) * sizeof (double), ALLOCATE_CLEAR, 0));
    for (Int32 i = 0; i < nCoords; ++i) {
        const API_Coord3D coord = Get3DCoordinateFromObjectState (coordinates[i]);
        (*memo.coords)[i + 1] = { coord.x, coord.y };
        (*memo.polyZCoords)[i + 1] = GetZPos (element.header.floorInd, coord.z, stories);
    }
    if (!polyArcs.IsEmpty ()) {
        memo.parcs = reinterpret_cast<API_PolyArc**> (BMAllocateHandle (polyArcs.GetSize () * sizeof (API_PolyArc), ALLOCATE_CLEAR, 0));
        for (UIndex i = 0; i < polyArcs.GetSize (); ++i) {
            (*memo.parcs)[i] = polyArcs[i];
        }
    }
    element.railing.nVertices = nCoords;

    return {};
}

CreateCurtainWallsCommand::CreateCurtainWallsCommand () :
    CreateElementsCommandBase ("CreateCurtainWalls", API_CurtainWallID, "curtainWallsData")
{
}

GS::Optional<GS::UniString> CreateCurtainWallsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "curtainWallsData": {
            "type": "array",
            "description": "Array of data to create Curtain Walls.",
            "items": {
                "type": "object",
                "description": "The parameters of the new Curtain Wall. Everything not given here - the frame and panel classes, the surfaces, the boundary and corner frames, the pattern - comes from the favorite or from the Curtain Wall tool defaults of the open project.",
                "properties": {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                    },
                    "templateElementId": {
                        "$ref": "#/ElementId",
                        "description": "Optional existing Curtain Wall whose settings the new curtain wall takes instead of the tool defaults (or the favorite): its frame and panel classes, pattern, surfaces, boundary and corner frames, height, home story and base, layer, renovation status and slant angle. The fields given here override them. With itself as template, a curtain wall is given a reference line with more or fewer segments by creating it again and deleting the old one (see RecreateCurtainWalls)."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new element (the ID field of the Settings dialog, shown in schedules and labels; the same string GetDetailsOfElements returns as id). When omitted the element gets the next automatic ID of its tool."
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "coordinates": {
                        "type": "array",
                        "description": "The 2D coordinates of the reference line of the curtain wall on the floor plan. Each pair of consecutive coordinates becomes one straight segment, so two coordinates give a single-segment curtain wall.",
                        "items": {
                            "$ref": "#/Coordinate2D"
                        },
                        "minItems": 2
                    },
                    "zCoordinate": {
                        "type": "number",
                        "description": "Optional Z coordinate (absolute elevation) of the bottom of the curtain wall. When omitted, the base level of the favorite (or of the Curtain Wall tool defaults) relative to the floor is kept."
                    },
                    "floorIndex": {
                        "type": "integer",
                        "description": "Optional floor index. When omitted, derived from zCoordinate if that is given, otherwise the current story."
                    },
                    "height": {
                        "type": "number",
                        "description": "Optional height of the curtain wall. When omitted, the height of the favorite (or of the Curtain Wall tool defaults) is kept.",
                        "minimum": 0.0, "not": {"enum": [0.0]}
                    },
                    "flipped": {
                        "type": "boolean",
                        "description": "Optional side of the reference line the curtain wall is on (API_CurtainWallType::flipped), as ModifyCurtainWalls takes it and GetDetailsOfElements returns it. When omitted, the side of the favorite (or of the Curtain Wall tool defaults) is kept."
                    },
                    "offset": {
                        "type": "number",
                        "description": "Optional offset of the panels from the reference line in meters (API_CurtainWallType::offset), as ModifyCurtainWalls takes it and GetDetailsOfElements returns it. The segments lie at this distance from the given coordinates, so their lengths, and the number of panels a pattern gives, depend on it. When omitted, the offset of the favorite (or of the Curtain Wall tool defaults) is kept; give 0 to place the segments on the coordinates whatever the template's default."
                    },
                    "angle": {
                        "type": "number",
                        "description": "Optional slant angle of the curtain wall plane in degrees, measured from the horizontal: 90 is vertical, less than 90 leans to the left of the reference line (seen from its first coordinate), more than 90 to the right. It is the value GetDetailsOfElements returns as angle. A slanted curtain wall needs a straight reference line (exactly 2 coordinates); height stays its vertical height, and zCoordinate the elevation of its reference line (Archicad raises the bottom of the panels by offset times the cosine of the angle). Give it even with a slanted favorite: Archicad does not take the slant of a favorite or of the tool defaults on creation, so without angle the curtain wall comes out vertical (seen in Archicad 29).",
                        "minimum": 0.0,
                        "maximum": 180.0, "not": {"enum": [0.0, 180.0]}
                    },
                    "primaryPattern": {
                        "$ref": "#/CurtainWallPattern",
                        "description": "Optional column pattern: the sizes of the columns along the segment (the primary grid). When omitted, the pattern of the favorite (or of the tool defaults) is kept."
                    },
                    "secondaryPattern": {
                        "$ref": "#/CurtainWallPattern",
                        "description": "Optional row pattern: the sizes of the rows from the bottom up (the secondary grid). When omitted, the pattern of the favorite (or of the tool defaults) is kept."
                    },
                    "cells": {
                        "type": "array",
                        "description": "Optional assignment of panel and frame classes to the cells of the pattern unit. The unit repeats along and up the segment, so an assignment applies to every repetition of that cell. A cell not listed here keeps the assignment of the favorite (or of the tool defaults) when the pattern is unchanged, otherwise the assignment of the first default cell.",
                        "items": {
                            "$ref": "#/CurtainWallPatternCell"
                        }
                    }
                },
                "additionalProperties": false,
                "required": [
                    "coordinates"
                ]
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "curtainWallsData"
    ]
})";
}

template <typename T>
static bool ReplaceCWPatternArray (T*& array, const GS::Array<T>& values)
{
    if (array != nullptr) {
        BMpKill (reinterpret_cast<GSPtr*> (&array));
    }
    array = reinterpret_cast<T*> (BMpAllClear (values.GetSize () * sizeof (T)));
    if (array == nullptr) {
        return false;
    }
    for (UIndex i = 0; i < values.GetSize (); ++i) {
        array[i] = values[i];
    }
    return true;
}

// Archicad 25 and 26 give the memo.coords of a flipped vertical curtain wall back with y negated
// (measured by curtain_walls_modify_flip_offset.json, #3791: a reference line at y 940 read -940,
// drawn at y 940, and coordinates written at y 942 were drawn at y 942 but read -942; after flipping
// back it read 942). They take written coordinates on the floor plan, so only reading is mapped.
// A slanted curtain wall and Archicad 27 and later give them as they are.
API_Coord CurtainWallMemoToFloorPlan (const API_CurtainWallType& curtainWall, const API_Coord& coord)
{
#ifdef ServerMainVers_2700
    (void) curtainWall;
    return coord;
#else
    if (!curtainWall.flipped || std::fabs (curtainWall.angle - 90.0) > 1e-6) {
        return coord;
    }
    return API_Coord { coord.x, -coord.y };
#endif
}

// Rewrites the column (primary) or row (secondary) pattern of the segment from the "sizes",
// "logic", "origin" and "flexibleIndices" fields. Returns the reason when the fields are invalid.
// Shared with ModifyCurtainWallsCommand (ExtendedElementCommands.cpp).
GS::Optional<GS::UniString> ApplyCurtainWallPattern (const GS::ObjectState& patternOS, const char* fieldName, API_CWSegmentPatternData& pattern)
{
    GS::Array<double> sizes;
    if (!GetDoubleList (patternOS, "sizes", sizes) || sizes.IsEmpty ()) {
        return GS::UniString (fieldName) + ".sizes must be a non-empty list of numbers.";
    }
    for (double size : sizes) {
        if (size <= 0.0) {
            return GS::UniString (fieldName) + ".sizes must only contain positive numbers.";
        }
    }

    GS::UniString logic;
    if (patternOS.Get ("logic", logic)) {
        if (logic == "FixedSizes") {
            pattern.logic = APICWSePL_FixedSizes;
        } else if (logic == "BestDivision") {
            pattern.logic = APICWSePL_BestDivision;
        } else {
            return GS::UniString (fieldName) + ".logic must be 'FixedSizes' or 'BestDivision'.";
        }
    } else if (pattern.logic == APICWSePL_NumberOfDivisions) {
        // The number-of-divisions logic of the favorite or the tool defaults has no meaning
        // for an explicitly given list of sizes.
        pattern.logic = APICWSePL_FixedSizes;
    }

    GS::UniString origin;
    if (patternOS.Get ("origin", origin)) {
        if (origin == "StartWithPattern") {
            pattern.gridOriginType = APICWSeGridOrigin_StartWithPattern;
        } else if (origin == "StartFromCenter") {
            pattern.gridOriginType = APICWSeGridOrigin_StartFromCenter;
        } else if (origin == "AlignToCenter") {
            pattern.gridOriginType = APICWSeGridOrigin_AlignToCenter;
        } else if (origin == "EndWithPattern") {
            pattern.gridOriginType = APICWSeGridOrigin_EndWithPattern;
        } else {
            return GS::UniString (fieldName) + ".origin must be 'StartWithPattern', 'StartFromCenter', 'AlignToCenter' or 'EndWithPattern'.";
        }
    }

    const UInt32 nPattern = sizes.GetSize ();

    // Which columns/rows may be stretched by the best-division logic: the given ones, or all of
    // them. Always rewritten, because the flexible indices of the defaults belong to the default
    // pattern and may be out of range for the new one.
    GS::Array<UInt32> flexibleIDs;
    if (patternOS.Contains ("flexibleIndices")) {
        GS::Array<double> flexibleIndices;
        if (!GetDoubleList (patternOS, "flexibleIndices", flexibleIndices)) {
            return GS::UniString (fieldName) + ".flexibleIndices must be a list of integers.";
        }
        for (double flexibleIndex : flexibleIndices) {
            if (flexibleIndex < 0.0 || flexibleIndex >= static_cast<double> (nPattern) || flexibleIndex != static_cast<double> (static_cast<Int64> (flexibleIndex))) {
                return GS::UniString (fieldName) + GS::UniString::Printf (".flexibleIndices must only contain indices from 0 to %u.", nPattern - 1);
            }
            const UInt32 id = static_cast<UInt32> (flexibleIndex);
            if (!flexibleIDs.Contains (id)) {
                flexibleIDs.Push (id);
            }
        }
    } else {
        for (UInt32 i = 0; i < nPattern; ++i) {
            flexibleIDs.Push (i);
        }
    }

    if (!ReplaceCWPatternArray (pattern.pattern, sizes)) {
        pattern.nPattern = 0;
        return GS::UniString (fieldName) + ": failed to allocate the pattern.";
    }
    pattern.nPattern = nPattern;
    pattern.endWithID = nPattern - 1;
    if (!ReplaceCWPatternArray (pattern.flexibleIDs, flexibleIDs)) {
        pattern.nFlexibleIDs = 0;
        return GS::UniString (fieldName) + ": failed to allocate the pattern.";
    }
    pattern.nFlexibleIDs = flexibleIDs.GetSize ();
    pattern.nDivisions = 1;

    return {};
}

// Rewrites memo.cWSegPatternCells for the pattern in memo (nColumns x nRows cells) from the
// "cells" assignments. element is the curtain wall, whose panel and frame class counts bound the
// class indices (from the memo's class defaults when loaded, else from the element).
// Shared with ModifyCurtainWallsCommand (ExtendedElementCommands.cpp).
GS::Optional<GS::UniString> ApplyCurtainWallPatternCells (const GS::Array<GS::ObjectState>& cells, const API_Element& element, API_ElementMemo& memo, bool patternChanged)
{
    const UInt32 nColumns = memo.cWSegPrimaryPattern.nPattern;
    const UInt32 nRows = memo.cWSegSecondaryPattern.nPattern;
    const UInt32 nCells = nColumns * nRows;
    if (nCells == 0) {
        return GS::UniString ("The curtain wall has no pattern cells.");
    }
    if (cells.IsEmpty () && !patternChanged) {
        return {};
    }

    const UInt32 nDefaultCells = memo.cWSegPatternCells != nullptr
        ? static_cast<UInt32> (BMpGetSize (reinterpret_cast<GSPtr> (memo.cWSegPatternCells)) / sizeof (API_CWSegmentPatternCellData))
        : 0;
    const UInt32 nPanelClasses = memo.cWallPanelDefaults != nullptr
        ? static_cast<UInt32> (BMpGetSize (reinterpret_cast<GSPtr> (memo.cWallPanelDefaults)) / sizeof (API_CWPanelType))
        : element.curtainWall.nPanelDefaults;
    const UInt32 nFrameClasses = memo.cWallFrameDefaults != nullptr
        ? static_cast<UInt32> (BMpGetSize (reinterpret_cast<GSPtr> (memo.cWallFrameDefaults)) / sizeof (API_CWFrameType))
        : element.curtainWall.nFrameDefaults;

    // Every cell starts from the matching default cell when the pattern is the default one,
    // otherwise from the first default cell (or a plain cell when there is none).
    API_CWSegmentPatternCellData templateCell = {};
    templateCell.crossingFrameType = APICWCFT_NoCrossingFrame;
    templateCell.leftPanelID = APICWPanelClass_FirstCustomClass;
    templateCell.rightPanelID = APICWPanelClass_FirstCustomClass;
    templateCell.leftFrameID = APICWFrameClass_Division;
    templateCell.bottomFrameID = APICWFrameClass_Division;
    templateCell.crossingFrameID = APICWFrameClass_Division;
    if (nDefaultCells > 0) {
        templateCell = memo.cWSegPatternCells[0];
    }

    auto newCells = reinterpret_cast<API_CWSegmentPatternCellData*> (BMpAllClear (nCells * sizeof (API_CWSegmentPatternCellData)));
    if (newCells == nullptr) {
        return GS::UniString ("Failed to allocate the pattern cells.");
    }
    for (UInt32 i = 0; i < nCells; ++i) {
        newCells[i] = (nDefaultCells == nCells) ? memo.cWSegPatternCells[i] : templateCell;
    }
    const GS::OnExit newCellsGuard ([&newCells] () {
        if (newCells != nullptr) {
            BMpKill (reinterpret_cast<GSPtr*> (&newCells));
        }
    });

    const auto isValidPanelClass = [&] (Int32 index) {
        return index == APICWPanelClass_Deleted ||
               (index >= APICWPanelClass_FirstCustomClass && static_cast<UInt32> (index - APICWPanelClass_FirstCustomClass) < nPanelClasses);
    };
    const auto isValidFrameClass = [&] (Int32 index) {
        return index == APICWFrameClass_Merged || index == APICWFrameClass_Division || index == APICWFrameClass_Corner || index == APICWFrameClass_Boundary ||
               (index >= APICWFrameClass_FirstCustomClass && static_cast<UInt32> (index - APICWFrameClass_FirstCustomClass) < nFrameClasses);
    };

    for (UIndex i = 0; i < cells.GetSize (); ++i) {
        const GS::ObjectState& cellOS = cells[i];
        Int32 columnIndex = -1;
        Int32 rowIndex = -1;
        cellOS.Get ("columnIndex", columnIndex);
        cellOS.Get ("rowIndex", rowIndex);
        if (columnIndex < 0 || static_cast<UInt32> (columnIndex) >= nColumns) {
            return GS::UniString::Printf ("cells[%u].columnIndex must be between 0 and %u (the pattern has %u columns).", i, nColumns - 1, nColumns);
        }
        if (rowIndex < 0 || static_cast<UInt32> (rowIndex) >= nRows) {
            return GS::UniString::Printf ("cells[%u].rowIndex must be between 0 and %u (the pattern has %u rows).", i, nRows - 1, nRows);
        }
        // Cells are stored row by row from the bottom row, each row from the start of the segment.
        API_CWSegmentPatternCellData& cell = newCells[static_cast<UInt32> (rowIndex) * nColumns + static_cast<UInt32> (columnIndex)];

        Int32 classIndex = 0;
        if (cellOS.Get ("panelClassIndex", classIndex)) {
            if (!isValidPanelClass (classIndex)) {
                return GS::UniString::Printf ("cells[%u].panelClassIndex %d is not a panel class of the curtain wall (0 or 1 to %u).", i, classIndex, nPanelClasses);
            }
            cell.leftPanelID = static_cast<UInt32> (classIndex);
            cell.rightPanelID = static_cast<UInt32> (classIndex);
        }
        if (cellOS.Get ("rightPanelClassIndex", classIndex)) {
            if (!isValidPanelClass (classIndex)) {
                return GS::UniString::Printf ("cells[%u].rightPanelClassIndex %d is not a panel class of the curtain wall (0 or 1 to %u).", i, classIndex, nPanelClasses);
            }
            cell.rightPanelID = static_cast<UInt32> (classIndex);
        }
        if (cellOS.Get ("leftFrameClassIndex", classIndex)) {
            if (!isValidFrameClass (classIndex)) {
                return GS::UniString::Printf ("cells[%u].leftFrameClassIndex %d is not a frame class of the curtain wall (0 to 3, or 4 to %u).", i, classIndex, APICWFrameClass_FirstCustomClass + nFrameClasses - 1);
            }
            cell.leftFrameID = static_cast<UInt32> (classIndex);
        }
        if (cellOS.Get ("bottomFrameClassIndex", classIndex)) {
            if (!isValidFrameClass (classIndex)) {
                return GS::UniString::Printf ("cells[%u].bottomFrameClassIndex %d is not a frame class of the curtain wall (0 to 3, or 4 to %u).", i, classIndex, APICWFrameClass_FirstCustomClass + nFrameClasses - 1);
            }
            cell.bottomFrameID = static_cast<UInt32> (classIndex);
        }
        if (cellOS.Get ("crossingFrameClassIndex", classIndex)) {
            if (!isValidFrameClass (classIndex)) {
                return GS::UniString::Printf ("cells[%u].crossingFrameClassIndex %d is not a frame class of the curtain wall (0 to 3, or 4 to %u).", i, classIndex, APICWFrameClass_FirstCustomClass + nFrameClasses - 1);
            }
            cell.crossingFrameID = static_cast<UInt32> (classIndex);
        }
        GS::UniString crossingFrameType;
        if (cellOS.Get ("crossingFrameType", crossingFrameType)) {
            if (crossingFrameType == "None") {
                cell.crossingFrameType = APICWCFT_NoCrossingFrame;
            } else if (crossingFrameType == "FromBottomLeftToTopRight") {
                cell.crossingFrameType = APICWCFT_FromBottomLeftToTopRight;
            } else if (crossingFrameType == "FromTopLeftToBottomRight") {
                cell.crossingFrameType = APICWCFT_FromTopLeftToBottomRight;
            } else {
                return GS::UniString::Printf ("cells[%u].crossingFrameType must be 'None', 'FromBottomLeftToTopRight' or 'FromTopLeftToBottomRight'.", i);
            }
        }
    }

    if (memo.cWSegPatternCells != nullptr) {
        BMpKill (reinterpret_cast<GSPtr*> (&memo.cWSegPatternCells));
    }
    memo.cWSegPatternCells = newCells;
    newCells = nullptr;

    return {};
}

// templateElementId of CreateCurtainWalls, as ApplyRailingTemplate does it for railings: the template
// is made the Curtain Wall tool default for a moment, the defaults are read back as the new element
// (so its memo - frame and panel classes, pattern, cells - comes along), and the previous defaults
// are put back. The base is set to the template's (its reference line elevation, see the zCoordinate
// of GetDetailsOfElements), the plane matrix to the identity (the new reference line is given on
// the floor plan; a slant is set again from slantAngle by the caller), and the template's slant
// angle is handed back.
static GS::Optional<GS::ObjectState> ApplyCurtainWallTemplate (const API_Guid& templateGuid, API_Element& element, API_ElementMemo& memo, double& slantAngle)
{
    API_Element templ = {};
    templ.header.guid = templateGuid;
    if (ACAPI_Element_Get (&templ) != NoError) {
        return CreateErrorResponse (APIERR_BADID, "templateElementId: the element was not found.");
    }
    if (GetElemTypeId (templ.header) != API_CurtainWallID) {
        return CreateErrorResponse (APIERR_BADPARS, "templateElementId: the element is not a Curtain Wall.");
    }
    API_ElementMemo templMemo = {};
    const GS::OnExit templMemoGuard ([&templMemo] () { ACAPI_DisposeElemMemoHdls (&templMemo); });
    GSErrCode err = ACAPI_Element_GetMemo (templ.header.guid, &templMemo);
    if (err != NoError) {
        return CreateErrorResponse (err, "templateElementId: the settings of the curtain wall could not be read.");
    }

    API_Element previousDefaults = {};
    API_ElementMemo previousDefaultsMemo = {};
    const GS::OnExit previousDefaultsGuard ([&previousDefaultsMemo] () { ACAPI_DisposeElemMemoHdls (&previousDefaultsMemo); });
#ifdef ServerMainVers_2600
    previousDefaults.header.type = API_CurtainWallID;
#else
    previousDefaults.header.typeID = API_CurtainWallID;
#endif
    err = ACAPI_Element_GetDefaults (&previousDefaults, &previousDefaultsMemo);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to read the Curtain Wall tool defaults.");
    }

    API_Element fullMask;
    ACAPI_ELEMENT_MASK_SETFULL (fullMask);
    err = ACAPI_Element_ChangeDefaults (&templ, &templMemo, &fullMask);
    if (err == NoError) {
        ACAPI_DisposeElemMemoHdls (&memo);
        memo = {};
        const API_Elem_Head head = element.header;
        element = {};
        element.header = head;
        err = ACAPI_Element_GetDefaults (&element, &memo);
    }
    ACAPI_Element_ChangeDefaults (&previousDefaults, &previousDefaultsMemo, &fullMask);
    if (err != NoError) {
        return CreateErrorResponse (err, "templateElementId: the settings of the curtain wall could not be taken over.");
    }

    // The base of the template's reference line: storyRelLevel less the rise of the panel offset on a
    // slanted curtain wall, as GetDetailsOfElements reads zCoordinate.
    const double templateAngle = templ.curtainWall.angle;
    const double cosAngle = std::fabs (templateAngle - 90.0) > 1e-9 ? std::cos (templateAngle * std::acos (-1.0) / 180.0) : 0.0;
    const double panelRise = (templ.curtainWall.flipped ? -1.0 : 1.0) * templ.curtainWall.offset * cosAngle;
    element.curtainWall.planeOffset = templ.curtainWall.storyRelLevel - panelRise;
    element.curtainWall.storyRelLevel = element.curtainWall.planeOffset;
    element.curtainWall.height = templ.curtainWall.height;
    element.header.layer = templ.header.layer;
    element.header.floorInd = templ.header.floorInd;
    // The renovation status is in the element header, which the tool defaults do not take over (#3146).
    element.header.renovationStatus = templ.header.renovationStatus;
    element.header.renovationFilterGuid = templ.header.renovationFilterGuid;
    element.curtainWall.planeMatrix = {};
    element.curtainWall.planeMatrix.tmx[0] = 1.0;
    element.curtainWall.planeMatrix.tmx[5] = 1.0;
    element.curtainWall.planeMatrix.tmx[10] = 1.0;
    element.curtainWall.angle = 90.0;
    slantAngle = templateAngle;
    return {};
}

GS::Optional<GS::ObjectState> CreateCurtainWallsCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const
{
    GS::Array<GS::ObjectState> coordinates;
    parameters.Get ("coordinates", coordinates);
    if (coordinates.GetSize () < 2) {
        return CreateErrorResponse (APIERR_BADPARS, "coordinates must have at least 2 points.");
    }
    for (UIndex i = 1; i < coordinates.GetSize (); ++i) {
        if (IsSame2DCoordinate (coordinates[i - 1], coordinates[i])) {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("Zero-length segment: coordinates[%u] and coordinates[%u] are identical.", i - 1, i));
        }
    }

    GS::Optional<double> templateAngle;
    const GS::ObjectState* templateId = parameters.Get ("templateElementId");
    if (templateId != nullptr) {
        double angleOfTemplate = 90.0;
        const GS::Optional<GS::ObjectState> templateError = ApplyCurtainWallTemplate (GetGuidFromObjectState (*templateId), element, memo, angleOfTemplate);
        if (templateError.HasValue ()) {
            return templateError;
        }
        templateAngle = angleOfTemplate;
    }

    // The bottom of the curtain wall. planeOffset is what ACAPI_Element_Create places the base
    // surface by (storyRelLevel is read back, but not applied on creation - confirmed live).
    // Without zCoordinate the base level of the favorite (or of the tool defaults) is kept,
    // on the given floorIndex or on the current story.
    double zCoordinate = 0.0;
    short floorIndex = 0;
    if (parameters.Get ("zCoordinate", zCoordinate)) {
        const auto floorIndexAndOffset = ResolveFloorIndexAndOffset (parameters, "floorIndex", zCoordinate, stories);
        element.header.floorInd = floorIndexAndOffset.first;
        element.curtainWall.planeOffset = floorIndexAndOffset.second;
        element.curtainWall.storyRelLevel = floorIndexAndOffset.second;
    } else if (parameters.Get ("floorIndex", floorIndex)) {
        element.header.floorInd = floorIndex;
    }

    // The element arrives filled from the Curtain Wall tool defaults, with the item's favorite
    // (favoriteName) already applied to them by CreateElementsCommandBase: the frame and panel
    // classes, surfaces, boundary and corner frames and the pattern all come from there. Only
    // the fields the item names are written here.
    double height = 0.0;
    if (parameters.Get ("height", height)) {
        element.curtainWall.height = height;
    }

    // The side of the reference line and the offset of the panels from it, as ModifyCurtainWalls
    // takes them. A template's default offset moves every segment off the given coordinates and
    // changes their lengths, and so the number of panels (#3782).
    bool flipped = false;
    if (parameters.Get ("flipped", flipped)) {
        element.curtainWall.flipped = flipped;
    }
    double offset = 0.0;
    if (parameters.Get ("offset", offset)) {
        element.curtainWall.offset = offset;
    }

    // The slant. ACAPI_Element_Create ignores API_CurtainWallType::angle (and so the angle of a
    // slanted favorite or of the tool defaults), and a later ACAPI_Element_Change ignores the
    // angle, the segments' extrusion and their contours alike - all confirmed in Archicad 29. It
    // does take planeMatrix: the plane of the curtain wall, in which memo.coords are local
    // coordinates and height is measured along the plane. A curtain wall drawn slanted in
    // Archicad has its x axis along the reference line, its z axis (up the plane) leaning by
    // 90 - angle degrees towards the left of the reference line, and its origin on the first
    // point of the reference line. A vertical curtain wall has the identity matrix, which an
    // angle of 90 writes; without angle the element is left as the defaults made it.
    double angle = 90.0;
    bool hasAngle = parameters.Get ("angle", angle);
    if (!hasAngle && templateAngle.HasValue ()) {
        // A curtain wall made from a template takes its slant, unless angle is given.
        angle = templateAngle.Get ();
        hasAngle = true;
    }
    const bool slanted = hasAngle && std::fabs (angle - 90.0) > 1e-9;
    if (slanted && coordinates.GetSize () != 2) {
        return CreateErrorResponse (APIERR_BADPARS, "A slanted curtain wall (angle other than 90) lies in one plane, so its coordinates must be the 2 points of a straight reference line.");
    }
    const API_Coord begC = Get2DCoordinateFromObjectState (coordinates[0]);
    double sinA = 1.0;
    double cosA = 0.0;
    double dirX = 1.0;
    double dirY = 0.0;
    if (slanted) {
        const API_Coord endC = Get2DCoordinateFromObjectState (coordinates[1]);
        const double length = std::hypot (endC.x - begC.x, endC.y - begC.y);
        dirX = (endC.x - begC.x) / length;
        dirY = (endC.y - begC.y) / length;
        const double angleRad = angle * std::acos (-1.0) / 180.0;
        sinA = std::sin (angleRad);
        cosA = std::cos (angleRad);
        // A horizontal plane (angle 0 or 180, e.g. the slant of a template drawn flat on the floor
        // plan) has no vertical height, and the base offset below would be divided by zero (#3011).
        if (std::fabs (sinA) < 1e-6) {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("A horizontal curtain wall (angle %.4f degrees) cannot be created: height and zCoordinate are measured vertically, and a horizontal plane has no vertical extent. With a horizontal templateElementId, give an angle above 0 and below 180 to override its slant.", angle));
        }
    }
    API_Tranmat& planeMatrix = element.curtainWall.planeMatrix;
    if (hasAngle) {
        element.curtainWall.angle = angle;
        planeMatrix = {};
    }
    if (slanted) {
        // Columns: x along the reference line, y across the plane, z up the plane; the left
        // normal of the reference line is (-dirY, dirX).
        const double normalX = -dirY;
        const double normalY = dirX;
        // Archicad moves the plane by planeOffset along its own z axis, so on a slanted plane the
        // offset of the base from the home story would also shift it sideways and come out
        // planeOffset * sin (angle) high (zCoordinate 1.5 gave a base at 1.299 m, 0.75 m to the
        // left, in Archicad 29). The offset is stretched along the plane and the origin is moved
        // back by its sideways part, so the reference line stays where it was given, at the
        // given elevation.
        const double baseOffset = element.curtainWall.planeOffset;
        const double sideways = baseOffset * cosA / sinA;
        element.curtainWall.planeOffset = baseOffset / sinA;
        planeMatrix.tmx[0] = dirX;  planeMatrix.tmx[1] = normalX * sinA; planeMatrix.tmx[2] = normalX * cosA;  planeMatrix.tmx[3] = begC.x - normalX * sideways;
        planeMatrix.tmx[4] = dirY;  planeMatrix.tmx[5] = normalY * sinA; planeMatrix.tmx[6] = normalY * cosA;  planeMatrix.tmx[7] = begC.y - normalY * sideways;
        planeMatrix.tmx[8] = 0.0;   planeMatrix.tmx[9] = -cosA;          planeMatrix.tmx[10] = sinA;           planeMatrix.tmx[11] = 0.0;
        // height is the vertical height; Archicad measures it along the plane.
        element.curtainWall.height /= sinA;
    } else if (hasAngle) {
        planeMatrix.tmx[0] = 1.0;
        planeMatrix.tmx[5] = 1.0;
        planeMatrix.tmx[10] = 1.0;
    }

    // The reference polyline: memo.coords holds the vertices from index 1 (index 0 is unused,
    // as in every polygon memo), and every pair of consecutive vertices is one segment. They are
    // in the coordinates of the plane: the floor plan itself for a vertical curtain wall, the
    // distance along the reference line for a slanted one.
    const UInt32 nCoords = coordinates.GetSize ();
    if (memo.coords != nullptr) {
        BMKillHandle (reinterpret_cast<GSHandle*> (&memo.coords));
    }
    if (memo.parcs != nullptr) {
        BMKillHandle (reinterpret_cast<GSHandle*> (&memo.parcs));
    }
    memo.coords = reinterpret_cast<API_Coord**> (BMAllocateHandle ((nCoords + 1) * sizeof (API_Coord), ALLOCATE_CLEAR, 0));
    if (memo.coords == nullptr) {
        return CreateErrorResponse (APIERR_MEMFULL, "Failed to allocate the reference line of the curtain wall.");
    }
    for (UIndex i = 0; i < nCoords; ++i) {
        const API_Coord c = Get2DCoordinateFromObjectState (coordinates[i]);
        (*memo.coords)[i + 1] = slanted ? API_Coord { (c.x - begC.x) * dirX + (c.y - begC.y) * dirY, 0.0 } : c;
    }
    element.curtainWall.nSegments = nCoords - 1;

    bool patternChanged = false;
    const GS::ObjectState* primaryPattern = parameters.Get ("primaryPattern");
    if (primaryPattern != nullptr) {
        const auto error = ApplyCurtainWallPattern (*primaryPattern, "primaryPattern", memo.cWSegPrimaryPattern);
        if (error.HasValue ()) {
            return CreateErrorResponse (APIERR_BADPARS, error.Get ());
        }
        patternChanged = true;
    }
    const GS::ObjectState* secondaryPattern = parameters.Get ("secondaryPattern");
    if (secondaryPattern != nullptr) {
        const auto error = ApplyCurtainWallPattern (*secondaryPattern, "secondaryPattern", memo.cWSegSecondaryPattern);
        if (error.HasValue ()) {
            return CreateErrorResponse (APIERR_BADPARS, error.Get ());
        }
        patternChanged = true;
    }

    GS::Array<GS::ObjectState> cells;
    parameters.Get ("cells", cells);
    const auto cellsError = ApplyCurtainWallPatternCells (cells, element, memo, patternChanged);
    if (cellsError.HasValue ()) {
        return CreateErrorResponse (APIERR_BADPARS, cellsError.Get ());
    }

    return {};
}

// The frames, panels, junctions and accessories of a curtain wall are library parts, named by index in
// the element and the memo the tool defaults fill. Archicad refuses the create with nothing but an error
// code, e.g. APIERR_BADINDEX in an empty project of an Archicad 30 German template (#3709); so the
// error names each library part of the new curtain wall that is not in the loaded libraries, and how
// many library parts are loaded.
static GS::UniString GetCurtainWallLibraryPartsContext (const API_Element& element, const API_ElementMemo& memo)
{
    GS::UniString missing;
    const auto checkPart = [&missing] (const GS::UniString& role, bool hasSymbol, Int32 libInd) {
        if (!hasSymbol && libInd == 0) {
            return;
        }
        bool found = false;
        if (libInd > 0) {
            API_LibPart libPart = {};
            libPart.index = libInd;
            found = ACAPI_LibraryPart_Get (&libPart) == NoError;
            delete libPart.location;
        }
        if (!found) {
            missing += GS::UniString (missing.IsEmpty () ? "" : ", ") + role + GS::UniString::Printf (" (library part index %d)", static_cast<int> (libInd));
        }
    };

    checkPart ("corner frame", element.curtainWall.cornerFrameData.hasSymbol, element.curtainWall.cornerFrameData.libInd);
    checkPart ("boundary frame", element.curtainWall.boundaryFrameData.hasSymbol, element.curtainWall.boundaryFrameData.libInd);
    checkPart ("junction", element.curtainWall.junctionData.hasSymbol, element.curtainWall.junctionData.libInd);
    checkPart ("accessory", element.curtainWall.accessoryData.hasSymbol, element.curtainWall.accessoryData.libInd);
    if (memo.cWallFrameDefaults != nullptr) {
        const UInt32 nFrameClasses = static_cast<UInt32> (BMpGetSize (reinterpret_cast<GSPtr> (memo.cWallFrameDefaults)) / sizeof (API_CWFrameType));
        for (UInt32 i = 0; i < nFrameClasses; ++i) {
            const API_CWFrameType& frameClass = memo.cWallFrameDefaults[i];
            checkPart (GS::UniString::Printf ("frame class %u", i), frameClass.hasSymbol, frameClass.libInd);
        }
    }
    if (memo.cWallPanelDefaults != nullptr) {
        const UInt32 nPanelClasses = static_cast<UInt32> (BMpGetSize (reinterpret_cast<GSPtr> (memo.cWallPanelDefaults)) / sizeof (API_CWPanelType));
        for (UInt32 i = 0; i < nPanelClasses; ++i) {
            const API_CWPanelType& panelClass = memo.cWallPanelDefaults[i];
            checkPart (GS::UniString::Printf ("panel class %u", i), panelClass.hasSymbol, panelClass.libInd);
        }
    }

    Int32 partCount = 0;
    const GS::UniString loaded = ACAPI_LibraryPart_GetNum (&partCount) == NoError
        ? GS::UniString::Printf (" %d library parts are loaded.", static_cast<int> (partCount))
        : GS::UniString (" The number of loaded library parts could not be read.");
    if (missing.IsEmpty ()) {
        return " Every library part of its frames, panels, junction and accessory is loaded." + loaded;
    }
    return " These library parts of the Curtain Wall tool defaults (or of the favorite or template) are not in the loaded libraries: " + missing + "." + loaded;
}

GS::UniString CreateCurtainWallsCommand::GetCreateFailureContext (const API_Element& requestedElement, const API_ElementMemo& memo, const GS::ObjectState& /*parameters*/) const
{
    return GetCurtainWallLibraryPartsContext (requestedElement, memo);
}

CreateLabelsCommand::CreateLabelsCommand () :
    CreateElementsCommandBase ("CreateLabels", API_LabelID, "labelsData")
{
}

GS::Optional<GS::UniString> CreateLabelsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "labelsData": {
            "type": "array",
            "description": "Array of data to create Labels.",
            "items": {
                "type": "object",
                "description": "The parameters of the new Label.",
                "properties": {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new element (the ID field of the Settings dialog, shown in schedules and labels; the same string GetDetailsOfElements returns as id). When omitted the element gets the next automatic ID of its tool."
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "layerIndex": {
                        "type": "integer",
                        "minimum": 1,
                        "description": "Optional layer attribute index to place the new element on. It must be an existing, unlocked layer. When omitted the element gets the layer of the favorite or of the tool defaults."
                    },
                    "parentElementId": {
                        "$ref": "#/ElementId",
                        "description" : "The parent element if the label is an associative label. In a section, elevation, interior elevation or 3D document (the current window, or databaseId) give the model element: the label is attached to the section element that shows it there, which GetDetailsOfElements reports as the model element in ownerElementId. A section element of GetSectionElements is taken as it is. There, the label is placed at its default position unless begCoordinate, midCoordinate and endCoordinate are all given."
                    },
                    "labelClass": {
                        "$ref": "#/LabelClass",
                        "description": "Optional; if omitted, inherits the current Label tool default (which may silently resolve to either class - explicitly setting this avoids ambiguity), or is 'Symbol' when libraryPartName is given. 'Symbol' starts from the Symbol label settings of the Label tool default or of the favorite given in favoriteName; when those are a Text label, it needs libraryPartName, and the symbol then starts from the Object tool's pens and attributes at the part's own size (without libraryPartName the item fails instead of placing a label without content)."
                    },
                    "libraryPartName": {
                        "type": "string",
                        "description": "Optional name of the label library part of a Symbol label, as shown in the library (e.g. 'Flexi_Zone_Label'); without it the part of the Label tool default or of the favorite is used. The label gets the part's own default GDL parameters. It makes a Symbol label, so labelClass must be omitted or 'Symbol'. When the Label tool default or the favorite is a Symbol label its other settings are kept; when it is a Text label, the label's own settings (leader line, text direction, the font of symbolStyle) are taken from it and the symbol starts from the Object tool's pens and attributes at the part's own size, so a script can place a Symbol label in a project whose Label tool is set to Text labels. To switch the part of an existing label, use ChangeLibraryPartOfElements."
                    },
                    "text": {
                        "type": "string",
                        "description": "The text content if the label is a text label. Newlines create multiple lines; Windows-style CRLF (and bare CR) line endings are normalized to LF. Ignored if 'runs' is also given. Without 'text' and 'runs' the label keeps the text content of the favorite given in favoriteName, or else of the Label tool's current settings, autotext included, with the fields of 'style' applied to it, as Document > Label Selected Items does; the item fails when that content is empty."
                    },
                    "runs": {
                        "type": "array",
                        "description": "Multi-style text content for a text label: an array of styled runs, concatenated in order. Takes precedence over 'text' if both are given. Like 'text', it replaces the content of the favorite given in favoriteName or of the Label tool's current settings.",
                        "items": { "$ref": "#/TextRunDetails" },
                        "minItems": 1
                    },
                    "style": {
                        "$ref": "#/TextStyleSettableDetails",
                        "description": "Ignored for symbol labels."
                    },
                    "symbolStyle": {
                        "$ref": "#/LabelSymbolStyleSettableDetails",
                        "description": "Ignored for text labels."
                    },
                    "leaderLine": {
                        "$ref": "#/LabelLeaderLineSettableDetails"
                    },
                    "textWay": {
                        "$ref": "#/LabelTextDirection",
                        "description": "Optional text direction, for a Text or a Symbol label; when omitted the Label tool default (or the favorite) is kept. Refused together with symbolStyle.textWay."
                    },
                    "begCoordinate": {
                        "$ref": "#/Coordinate2D",
                        "description": "The begin coordinate of leader line. Optional parameter, but either begCoordinate or parentElementId must be provided. Unless midCoordinate and endCoordinate are both given too, the label is created at its default position relative to the parent element (Archicad's 'createAtDefaultPosition'), so the label may not end up at begCoordinate - read it back with GetDetailsOfElements after creation."
                    },
                    "midCoordinate": {
                        "$ref": "#/Coordinate2D",
                        "description": "The mid coordinate of leader line. Optional parameter; give it together with endCoordinate to place the label exactly where the coordinates say."
                    },
                    "endCoordinate": {
                        "$ref": "#/Coordinate2D",
                        "description": "The end coordinate of leader line. Optional parameter; give it together with midCoordinate to place the label exactly where the coordinates say."
                    },

                    "floorInd": {
                        "type": "number",
                        "description" : "The identifier of the floor. Optional parameter, by default the current floor or the floor of the parent element is used."	
                    }
                },
                "additionalProperties": false,
                "required": [
                ]
            }
        },
        "databaseId": {
            "$ref": "#/DatabaseId",
            "description": "Optional database to create the elements in, e.g. a worksheet, a detail or a layout (see GetDatabases, or the databaseId CreateWorksheets and CreateDetails return). The front window stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad 27 and later, and the front window is brought back. Without it the elements are created in the current database. If Archicad cannot switch to it, nothing is created and the call fails."
        }
    },
    "additionalProperties": false,
    "required": [
        "labelsData"
    ]
})";
}

static GSErrCode SetParagraph (API_ParagraphType** paragraph, UInt32 parNum, Int32 from, Int32 range, Int32 numOfTabs, Int32 numOfRuns,
							   Int32 numOfeolPos)
{
	if (paragraph == nullptr || parNum >= (BMhGetSize (reinterpret_cast<GSHandle> (paragraph)) / sizeof (API_ParagraphType)))
		return APIERR_BADPARS;

	if (numOfTabs < 1 || numOfRuns < 1 || numOfeolPos < 0)
		return APIERR_BADPARS;

	(*paragraph)[parNum].from = from;
	(*paragraph)[parNum].range = range;

	(*paragraph)[parNum].tab = reinterpret_cast<API_TabType*> (BMpAllClear (numOfTabs * sizeof (API_TabType)));
	(*paragraph)[parNum].run = reinterpret_cast<API_RunType*> (BMpAllClear (numOfRuns * sizeof (API_RunType)));

	if (numOfeolPos > 0) {
		(*paragraph)[parNum].eolPos = reinterpret_cast<Int32*> (BMpAllClear (numOfeolPos * sizeof (Int32)));
	}

	if ((*paragraph)[parNum].tab == nullptr || (*paragraph)[parNum].run == nullptr || (numOfeolPos > 0 && (*paragraph)[parNum].eolPos == nullptr))
		return APIERR_MEMFULL;

	return NoError;
}

static GSErrCode SetRun (API_ParagraphType** paragraph, UInt32 parNum, UInt32 runNum, Int32 from, Int32 range, short pen, unsigned short faceBits,
						 short font, Int32 effectBits, double size)
{
	if (paragraph == nullptr || parNum >= (BMhGetSize (reinterpret_cast<GSHandle> (paragraph)) / sizeof (API_ParagraphType)))
		return APIERR_BADPARS;

	if (runNum >= BMGetPtrSize (reinterpret_cast<GSPtr> ((*paragraph)[parNum].run)) / sizeof (API_RunType))
		return APIERR_BADPARS;

	(*paragraph)[parNum].run[runNum].from	    = from;
	(*paragraph)[parNum].run[runNum].range	    = range;
	(*paragraph)[parNum].run[runNum].pen	    = pen;
	(*paragraph)[parNum].run[runNum].faceBits   = faceBits;
	(*paragraph)[parNum].run[runNum].font	    = font;
	(*paragraph)[parNum].run[runNum].effectBits = (unsigned short)effectBits;
	(*paragraph)[parNum].run[runNum].size	    = size;

	return NoError;
}

static GSErrCode SetEOL (API_ParagraphType** paragraph, UInt32 parNum, UInt32 eolNum, Int32 offset)
{
	if (paragraph == nullptr || parNum >= (BMhGetSize (reinterpret_cast<GSHandle> (paragraph)) / sizeof (API_ParagraphType)))
		return APIERR_BADPARS;

	if (eolNum >= BMGetPtrSize (reinterpret_cast<GSPtr> ((*paragraph)[parNum].eolPos)) / sizeof (Int32))
		return APIERR_BADPARS;

	if (offset < 0)
		return APIERR_BADPARS;

	(*paragraph)[parNum].eolPos[eolNum] = offset;

	return NoError;
}

namespace {

// The style of one run of the content, and how many characters of the content it covers.
struct TextRunStyle {
    Int32           length;
    short           pen;
    unsigned short  faceBits;
    short           font;
    Int32           effectBits;
    double          size;
};

}

// Builds memo.paragraphs for 'text' (line breaks already normalized to '\n') the way the DevKit's
// Element_Test example (CreateMultiTextElement) and a text typed in Archicad are built: one paragraph
// per line, the '\n' between two lines belonging to neither (paragraph 1 of the example starts at 16,
// after the 15 characters of paragraph 0 and its line break). Each paragraph holds the parts of the
// runs that fall in it, with a run's `from` relative to the paragraph, and one eolPos entry: the
// position within the paragraph of its last character (the example writes 14 for "This multistyle";
// an empty paragraph ends at 0). Tapir used to put the whole content, line breaks included, into a
// single paragraph whose eolPos listed every line; Archicad then drew every line after the first
// below the text box until the text was edited (#2874).
//
// The handle is cleared, and every paragraph gets the element's justification, no indents and the
// element's line spacing (a factor between -10.0 and -1.0, APIdefs_Elements.h; -1.0, the value of
// the example, when the element's is outside that range). These were left uninitialized before.
// textData.nLine is set to the number of paragraphs: the content is written with automatic width
// (nonBreaking), so every paragraph is one line.
static void BuildTextParagraphs (API_ElementMemo& memo, API_TextType& textData, const GS::UniString& text, const GS::Array<TextRunStyle>& runs)
{
    struct ParagraphRange { Int32 from; Int32 range; };
    GS::Array<ParagraphRange> paragraphRanges;
    const GS::UniChar newlineChar = GS::UniChar (char ('\n'));
    const Int32 textLength = static_cast<Int32> (text.GetLength ());
    Int32 paragraphStart = 0;
    for (Int32 i = 0; i <= textLength; ++i) {
        if (i == textLength || text[static_cast<UIndex> (i)] == newlineChar) {
            paragraphRanges.Push (ParagraphRange { paragraphStart, i - paragraphStart });
            paragraphStart = i + 1;
        }
    }

    const double spacing = (textData.spacing <= -1.0 && textData.spacing >= -10.0) ? textData.spacing : -1.0;
    const UInt32 numOfParagraphs = paragraphRanges.GetSize ();
    textData.nLine = static_cast<Int32> (numOfParagraphs);
    memo.paragraphs = reinterpret_cast<API_ParagraphType**> (BMhAllClear (numOfParagraphs * sizeof (API_ParagraphType)));
    if (memo.paragraphs == nullptr) {
        return;
    }

    for (UInt32 p = 0; p < numOfParagraphs; ++p) {
        const Int32 paragraphFrom = paragraphRanges[p].from;
        const Int32 paragraphEnd = paragraphFrom + paragraphRanges[p].range;

        // The parts of the runs inside this paragraph, as (run index, from, range) with `from`
        // relative to the paragraph.
        struct RunPart { UIndex runIndex; Int32 from; Int32 range; };
        GS::Array<RunPart> parts;
        // The run an empty paragraph takes its style from: the last one starting at or before it.
        UIndex styleRunIndex = 0;
        Int32 runFrom = 0;
        for (UIndex r = 0; r < runs.GetSize (); ++r) {
            const Int32 runEnd = runFrom + runs[r].length;
            if (runFrom <= paragraphFrom) {
                styleRunIndex = r;
            }
            const Int32 partFrom = GS::Max (runFrom, paragraphFrom);
            const Int32 partEnd = GS::Min (runEnd, paragraphEnd);
            if (partEnd > partFrom) {
                parts.Push (RunPart { r, partFrom - paragraphFrom, partEnd - partFrom });
            }
            runFrom = runEnd;
        }
        if (parts.IsEmpty () && !runs.IsEmpty ()) {
            parts.Push (RunPart { styleRunIndex, 0, 0 });
        }
        if (parts.IsEmpty ()) {
            continue;
        }

        if (SetParagraph (memo.paragraphs, p, paragraphFrom, paragraphRanges[p].range, 1, static_cast<Int32> (parts.GetSize ()), 1) != NoError) {
            continue;
        }
        API_ParagraphType& paragraph = (*memo.paragraphs)[p];
        paragraph.just = textData.just;
        paragraph.firstIndent = 0.0;
        paragraph.indent = 0.0;
        paragraph.rightIndent = 0.0;
        paragraph.spacing = spacing;

        for (UIndex i = 0; i < parts.GetSize (); ++i) {
            const TextRunStyle& style = runs[parts[i].runIndex];
            SetRun (memo.paragraphs, p, static_cast<UInt32> (i), parts[i].from, parts[i].range, style.pen, style.faceBits, style.font, style.effectBits, style.size);
        }
        SetEOL (memo.paragraphs, p, 0, GS::Max (paragraphRanges[p].range - 1, static_cast<Int32> (0)));
    }
}

API_JustID ParseJustificationString (const GS::UniString& justification)
{
    if (justification == "Center") {
        return APIJust_Center;
    } else if (justification == "Right") {
        return APIJust_Right;
    } else if (justification == "Full") {
        return APIJust_Full;
    }
    return APIJust_Left;
}

// The content writers below treat '\n' as the only line separator when counting nLine and
// filling eolPos, so a Windows-style "\r\n" (or a bare '\r') arriving through the JSON
// interface would leave stray CR characters inside memo.textContent while the line
// bookkeeping only accounts for the LFs - an inconsistent memo. Every write path normalizes
// the incoming content to '\n' separators first. (The "only the first character appears"
// report on Archicad 25-27 was the missing charCode = CC_UniCode, see ApplyTextContent.)
static GS::UniString NormalizeLineBreaks (const GS::UniString& text)
{
    GS::UniString normalized = text;
    normalized.ReplaceAll ("\r\n", "\n");
    normalized.ReplaceAll ("\r", "\n");
    return normalized;
}

// Used by SetDetailsOfElementsCommand's generic Text/Label write case (upstream official fix);
// TextLabelDetails::ApplyTextContent below is Tapir's own, richer equivalent used by
// CreateTexts/CreateLabels/ModifyTexts/ModifyLabels - both build memo.textContent/paragraphs but
// only ApplyTextContent supports multi-run content.
void SetTextContentAndParagraphs (API_ElementMemo& memo, API_TextType& textData, const GS::UniString& rawText)
{
    const GS::UniString text = NormalizeLineBreaks (rawText);
#ifdef ServerMainVers_2800
    delete memo.textContent;
    memo.textContent = new GS::UniString { text };
#else
    memo.textContent = BMhAllClear ((text.GetLength () + 1) * sizeof (GS::uchar_t));
    GS::ucscpy (reinterpret_cast<GS::uchar_t*> (*memo.textContent), text.ToUStr ());
    // See ApplyTextContent: the content above is UTF-16, which Archicad only reads as such with charCode CC_UniCode.
    textData.charCode = CC_UniCode;
#endif

    GS::Array<TextRunStyle> runs;
    runs.Push (TextRunStyle { static_cast<Int32> (text.GetLength ()), textData.pen, textData.faceBits, textData.font, textData.effectsBits, textData.size });
    BuildTextParagraphs (memo, textData, text, runs);

    textData.width = 0;
    textData.height = 0;
    textData.nonBreaking = true;
    textData.multiStyle = true; // see ApplyTextContent
    textData.useEolPos = true;
}

const char* JustificationToString (API_JustID just)
{
    switch (just) {
        case APIJust_Center: return "Center";
        case APIJust_Right:  return "Right";
        case APIJust_Full:   return "Full";
        default:             return "Left";
    }
}

static const char* AnchorToString (API_AnchorID anchor)
{
    switch (anchor) {
        case APIAnc_MT: return "MiddleTop";
        case APIAnc_RT: return "RightTop";
        case APIAnc_LM: return "LeftMiddle";
        case APIAnc_MM: return "MiddleMiddle";
        case APIAnc_RM: return "RightMiddle";
        case APIAnc_LB: return "LeftBottom";
        case APIAnc_MB: return "MiddleBottom";
        case APIAnc_RB: return "RightBottom";
        default:        return "LeftTop";
    }
}

static API_AnchorID StringToAnchor (const GS::UniString& s)
{
    if (s == "MiddleTop")    return APIAnc_MT;
    if (s == "RightTop")     return APIAnc_RT;
    if (s == "LeftMiddle")   return APIAnc_LM;
    if (s == "MiddleMiddle") return APIAnc_MM;
    if (s == "RightMiddle")  return APIAnc_RM;
    if (s == "LeftBottom")   return APIAnc_LB;
    if (s == "MiddleBottom") return APIAnc_MB;
    if (s == "RightBottom")  return APIAnc_RB;
    return APIAnc_LT;
}

#ifdef ServerMainVers_2800
static const char* TextFrameShapeToString (API_TextFrameShapeTypeID shape)
{
    switch (shape) {
        case API_TextFrameShapeType_Circle:          return "Circle";
        case API_TextFrameShapeType_RoundedRectangle: return "RoundedRectangle";
        case API_TextFrameShapeType_Pill:             return "Pill";
        default:                                      return "Rectangle";
    }
}

static API_TextFrameShapeTypeID StringToTextFrameShape (const GS::UniString& s)
{
    if (s == "Circle")           return API_TextFrameShapeType_Circle;
    if (s == "RoundedRectangle") return API_TextFrameShapeType_RoundedRectangle;
    if (s == "Pill")             return API_TextFrameShapeType_Pill;
    return API_TextFrameShapeType_Rectangle;
}
#endif

static const char* LabelAnchorPointToString (API_LblAnchorID a)
{
    switch (a) {
        case APILbl_TopAnchor:    return "Top";
        case APILbl_BottomAnchor: return "Bottom";
        case APILbl_Underlined:   return "Underlined";
        default:                  return "Middle";
    }
}

static API_LblAnchorID StringToLabelAnchorPoint (const GS::UniString& s)
{
    if (s == "Top")        return APILbl_TopAnchor;
    if (s == "Bottom")     return APILbl_BottomAnchor;
    if (s == "Underlined") return APILbl_Underlined;
    return APILbl_MiddleAnchor;
}

static const char* LeaderShapeToString (API_LeaderLineShapeID s)
{
    switch (s) {
        case API_Splinear:   return "Splinear";
        case API_SquareRoot: return "SquareRoot";
        default:             return "Segmented";
    }
}

static API_LeaderLineShapeID StringToLeaderShape (const GS::UniString& s)
{
    if (s == "Splinear")   return API_Splinear;
    if (s == "SquareRoot") return API_SquareRoot;
    return API_Segmented;
}

static const char* LabelTextWayToString (API_DirID d)
{
    switch (d) {
        case APIDir_Horizontal: return "Horizontal";
        case APIDir_Vertical:   return "Vertical";
        case APIDir_General:    return "General";
        default:                return "Parallel";
    }
}

static API_DirID StringToLabelTextWay (const GS::UniString& s)
{
    if (s == "Horizontal") return APIDir_Horizontal;
    if (s == "Vertical")   return APIDir_Vertical;
    if (s == "General")    return APIDir_General;
    return APIDir_Parallel;
}

// API_ArrowID has 31 sequential values starting at APIArr_EmptyCirc (= 0, no explicit
// initialisers); this array is index-parallel to it. Checked against APIdefs_Elements.h of every
// supported DevKit (AC25 to AC29): the order is the same in all of them, and APIArr_SlashLine75
// is the LAST value, not adjacent to APIArr_SlashLine90, despite the two looking like they should
// pair up by name. #/LabelArrowType's enum in CommonSchemaDefinitions.json is documentation only
// (JSON Schema enum membership doesn't care about order) but is kept in this same order.
static const char* const kArrowTypeNames[] = {
    "EmptyCircle", "CrossCircle", "FullCircle",
    "SlashLine15", "OpenArrow15", "ClosedArrow15", "FullArrow15",
    "SlashLine30", "OpenArrow30", "ClosedArrow30", "FullArrow30",
    "SlashLine45", "OpenArrow45", "ClosedArrow45", "FullArrow45",
    "SlashLine60", "OpenArrow60", "ClosedArrow60", "FullArrow60",
    "SlashLine90",
    "PepitaCircle", "BandArrow",
    "HalfArrowCcw15", "HalfArrowCw15", "HalfArrowCcw30", "HalfArrowCw30",
    "HalfArrowCcw45", "HalfArrowCw45", "HalfArrowCcw60", "HalfArrowCw60",
    "SlashLine75"
};
constexpr int kArrowTypeCount = sizeof (kArrowTypeNames) / sizeof (kArrowTypeNames[0]);

static const char* ArrowTypeToString (API_ArrowID arrowType)
{
    const int idx = static_cast<int> (arrowType);
    return (idx >= 0 && idx < kArrowTypeCount) ? kArrowTypeNames[idx] : kArrowTypeNames[0];
}

static API_ArrowID StringToArrowType (const GS::UniString& s)
{
    for (int i = 0; i < kArrowTypeCount; ++i) {
        if (s == kArrowTypeNames[i]) {
            return static_cast<API_ArrowID> (i);
        }
    }
    return APIArr_EmptyCirc;
}

namespace TextLabelDetails {

// The font a style or a run gives: fontName resolved to the index of the loaded font of that name,
// otherwise fontIndex as given; fontName wins when both are present. A fontName no loaded font has
// is an error rather than a silently kept default (issue #844). NoValue when neither is given.
static GS::Optional<GS::ObjectState> GetFontIndexFromDetails (const GS::ObjectState& details, GS::Optional<short>& fontIndex)
{
    GS::UniString fontName;
    if (details.Get ("fontName", fontName)) {
        fontIndex = GetFontIndexFromName (fontName);
        if (!fontIndex.HasValue ()) {
            return CreateErrorResponse (APIERR_BADNAME, GS::UniString::Printf ("No loaded font is named '%T'. fontName takes the name of a Font attribute, as GetDetailsOfElements reports it in fontName; use fontIndex to give the font by its index instead.", fontName.ToPrintf ()));
        }
        return {};
    }

    short index = 0;
    if (details.Get ("fontIndex", index)) {
        fontIndex = index;
    }
    return {};
}

static void AddFontName (GS::ObjectState& os, short fontIndex)
{
    const GS::Optional<GS::UniString> fontName = GetFontNameFromIndex (fontIndex);
    if (fontName.HasValue ()) {
        os.Add ("fontName", *fontName);
    }
}

void AddTextStyleDetails (GS::ObjectState& os, const API_TextType& text, bool includeReadOnly)
{
    os.Add ("penIndex", text.pen);
    os.Add ("fontIndex", text.font);
    AddFontName (os, text.font);
    os.Add ("bold", (text.faceBits & APIFace_Bold) != 0);
    os.Add ("italic", (text.faceBits & APIFace_Italic) != 0);
    os.Add ("underline", (text.faceBits & APIFace_Underline) != 0);
    os.Add ("justification", JustificationToString (text.just));
    os.Add ("height", text.size);
    os.Add ("spacing", text.spacing);
    os.Add ("angle", text.angle);
    os.Add ("effectStrikeout", (text.effectsBits & APIEffect_StrikeOut) != 0);
    os.Add ("effectSuperscript", (text.effectsBits & APIEffect_SuperScript) != 0);
    os.Add ("effectSubscript", (text.effectsBits & APIEffect_SubScript) != 0);
    os.Add ("effectProtected", (text.effectsBits & APIEffect_Protected) != 0);
    os.Add ("widthFactor", text.widthFactor);
    os.Add ("charSpaceFactor", text.charSpaceFactor);
    os.Add ("fixedSize", text.fixedSize);
    os.Add ("usedContour", text.usedContour);
    os.Add ("usedFill", text.usedFill);
    os.Add ("contourPenIndex", text.contourPen);
    os.Add ("fillPenIndex", text.fillPen);
    os.Add ("anchor", AnchorToString (text.anchor));
    os.Add ("fixedAngle", text.fixedAngle);
    os.Add ("contourOffset", text.contourOffset);
    os.Add ("flipEnabled", text.flipEnabled);
#ifdef ServerMainVers_2800
    os.Add ("textFrameShape", TextFrameShapeToString (text.textFrame.shapeType));
    os.Add ("textFrameSizeFixed", text.textFrame.isSizeFixed);
    os.Add ("textFrameFixedWidth", text.textFrame.fixedWidth);
    os.Add ("textFrameFixedHeight", text.textFrame.fixedHeight);
#else
    os.Add ("textFrameShape", "Rectangle");
    os.Add ("textFrameSizeFixed", false);
    os.Add ("textFrameFixedWidth", 0.0);
    os.Add ("textFrameFixedHeight", 0.0);
#endif

    if (includeReadOnly) {
        os.Add ("lineCount", text.nLine);
        os.Add ("boxWidth", text.width);
        os.Add ("boxHeight", text.height);
    }
}

GS::Optional<GS::ObjectState> ApplyTextStyleSettableDetails (const GS::ObjectState& details, API_TextType& text, API_Element* mask, bool isLabelUnion)
{
    // Mask bits must target the real top-level union member (API_TextType for a standalone
    // Text element, API_LabelType::u.text for a text-class Label) - both share byte layout for
    // 'text' vs 'u.text' (the union starts at offset 0 of API_LabelType), but the macro needs
    // the exact type name, hence the isLabelUnion branch on every mask line.
#define TEXT_MASK_SET(fieldPath) \
    if (mask != nullptr) { \
        if (isLabelUnion) { ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.text.fieldPath); } \
        else { ACAPI_ELEMENT_MASK_SET (*mask, API_TextType, fieldPath); } \
    }

    if (details.Get ("penIndex", text.pen)) { TEXT_MASK_SET (pen) }
    {
        GS::Optional<short> fontIndex;
        const auto fontErr = GetFontIndexFromDetails (details, fontIndex);
        if (fontErr.HasValue ()) {
            return fontErr;
        }
        if (fontIndex.HasValue ()) {
            text.font = *fontIndex;
            TEXT_MASK_SET (font)
        }
    }

    bool bold = (text.faceBits & APIFace_Bold) != 0;
    bool italic = (text.faceBits & APIFace_Italic) != 0;
    bool underline = (text.faceBits & APIFace_Underline) != 0;
    bool faceChanged = false;
    faceChanged |= details.Get ("bold", bold);
    faceChanged |= details.Get ("italic", italic);
    faceChanged |= details.Get ("underline", underline);
    if (faceChanged) {
        text.faceBits = static_cast<unsigned short> ((bold ? APIFace_Bold : 0) | (italic ? APIFace_Italic : 0) | (underline ? APIFace_Underline : 0));
        TEXT_MASK_SET (faceBits)
    }

    GS::UniString strVal;
    if (details.Get ("justification", strVal)) {
        text.just = ParseJustificationString (strVal);
        TEXT_MASK_SET (just)
    }
    if (details.Get ("height", text.size)) { TEXT_MASK_SET (size) }
    double spacing = 0.0;
    if (details.Get ("spacing", spacing)) {
        // APIdefs_Elements.h: "it should be between -10.0 and -1.0"; Archicad kept -1 for -0.95 and
        // answered success (#3407). The current value is accepted as it is, so a read-back can be
        // sent back whatever it holds.
        if ((spacing < -10.0 || spacing > -1.0) && spacing != text.spacing) {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("'spacing' must be between -10.0 and -1.0 (the line spacing factor); %g was given.", spacing));
        }
        text.spacing = spacing;
        TEXT_MASK_SET (spacing)
    }
    if (details.Get ("angle", text.angle)) { TEXT_MASK_SET (angle) }

    bool strikeout = (text.effectsBits & APIEffect_StrikeOut) != 0;
    bool superscript = (text.effectsBits & APIEffect_SuperScript) != 0;
    bool subscript = (text.effectsBits & APIEffect_SubScript) != 0;
    bool protectedFlag = (text.effectsBits & APIEffect_Protected) != 0;
    bool effectsChanged = false;
    effectsChanged |= details.Get ("effectStrikeout", strikeout);
    effectsChanged |= details.Get ("effectSuperscript", superscript);
    effectsChanged |= details.Get ("effectSubscript", subscript);
    effectsChanged |= details.Get ("effectProtected", protectedFlag);
    if (effectsChanged) {
        text.effectsBits = (strikeout ? APIEffect_StrikeOut : 0) | (superscript ? APIEffect_SuperScript : 0) | (subscript ? APIEffect_SubScript : 0) | (protectedFlag ? APIEffect_Protected : 0);
        TEXT_MASK_SET (effectsBits)
    }

    if (details.Get ("widthFactor", text.widthFactor)) { TEXT_MASK_SET (widthFactor) }
    if (details.Get ("charSpaceFactor", text.charSpaceFactor)) { TEXT_MASK_SET (charSpaceFactor) }
    if (details.Get ("fixedSize", text.fixedSize)) { TEXT_MASK_SET (fixedSize) }
    if (details.Get ("usedContour", text.usedContour)) { TEXT_MASK_SET (usedContour) }
    if (details.Get ("usedFill", text.usedFill)) { TEXT_MASK_SET (usedFill) }
    if (details.Get ("contourPenIndex", text.contourPen)) { TEXT_MASK_SET (contourPen) }
    if (details.Get ("fillPenIndex", text.fillPen)) { TEXT_MASK_SET (fillPen) }
    if (details.Get ("anchor", strVal)) {
        text.anchor = StringToAnchor (strVal);
        TEXT_MASK_SET (anchor)
    }
    if (details.Get ("fixedAngle", text.fixedAngle)) { TEXT_MASK_SET (fixedAngle) }
    if (details.Get ("contourOffset", text.contourOffset)) { TEXT_MASK_SET (contourOffset) }
    if (details.Get ("flipEnabled", text.flipEnabled)) { TEXT_MASK_SET (flipEnabled) }

#ifdef ServerMainVers_2800
    // ACAPI_ELEMENT_MASK_SET flags one byte at the field's own address, so masking the whole
    // textFrame struct would flag its first member only (see arrowData below); every touched
    // sub-field is masked on its own.
    if (details.Get ("textFrameShape", strVal)) {
        const API_TextFrameShapeTypeID shape = StringToTextFrameShape (strVal);
        // APIdefs_Elements.h, API_TextType::textFrame: "The text frame shapes are available only for
        // label elements. Standalone Text elements may have rectangle shaped frame only."
        if (!isLabelUnion && shape != API_TextFrameShapeType_Rectangle && shape != text.textFrame.shapeType) {
            return CreateErrorResponse (APIERR_BADPARS, "'textFrameShape' " + strVal + " is not available for a Text element: Archicad gives standalone Texts a Rectangle frame only (the other shapes are for Labels).");
        }
        text.textFrame.shapeType = shape;
        TEXT_MASK_SET (textFrame.shapeType)
    }
    if (details.Get ("textFrameSizeFixed", text.textFrame.isSizeFixed)) { TEXT_MASK_SET (textFrame.isSizeFixed) }
    if (details.Get ("textFrameFixedWidth", text.textFrame.fixedWidth)) { TEXT_MASK_SET (textFrame.fixedWidth) }
    if (details.Get ("textFrameFixedHeight", text.textFrame.fixedHeight)) { TEXT_MASK_SET (textFrame.fixedHeight) }
#endif

#undef TEXT_MASK_SET

    return {};
}

GS::Optional<GS::ObjectState> ApplyTextContent (API_ElementMemo& memo, API_TextType& textData, const GS::ObjectState& parameters)
{
    GS::Array<GS::ObjectState> runsData;
    const bool hasRuns = parameters.Get ("runs", runsData) && !runsData.IsEmpty ();

    GS::UniString text;
    GS::Array<GS::UniString> runTexts;
    GS::Array<short> runPens;
    GS::Array<short> runFonts;
    GS::Array<unsigned short> runFaceBits;
    GS::Array<Int32> runEffects;
    GS::Array<double> runSizes;

    if (hasRuns) {
        for (const GS::ObjectState& runOS : runsData) {
            GS::UniString runText;
            if (!runOS.Get ("text", runText)) {
                return CreateErrorResponse (APIERR_BADPARS, "Each entry in 'runs' requires a 'text' field.");
            }
            // Normalized per run, before the run lengths are taken, so the run ranges set
            // below stay consistent with the concatenated content.
            runText = NormalizeLineBreaks (runText);
            short pen = textData.pen;
            runOS.Get ("penIndex", pen);
            GS::Optional<short> runFont;
            const auto fontErr = GetFontIndexFromDetails (runOS, runFont);
            if (fontErr.HasValue ()) {
                return fontErr;
            }
            const short font = runFont.HasValue () ? *runFont : textData.font;
            bool bold = (textData.faceBits & APIFace_Bold) != 0;
            bool italic = (textData.faceBits & APIFace_Italic) != 0;
            bool underline = (textData.faceBits & APIFace_Underline) != 0;
            runOS.Get ("bold", bold);
            runOS.Get ("italic", italic);
            runOS.Get ("underline", underline);
            double size = textData.size;
            runOS.Get ("heightOverride", size);
            bool strikeout = (textData.effectsBits & APIEffect_StrikeOut) != 0;
            bool superscript = (textData.effectsBits & APIEffect_SuperScript) != 0;
            bool subscript = (textData.effectsBits & APIEffect_SubScript) != 0;
            bool protectedFlag = (textData.effectsBits & APIEffect_Protected) != 0;
            runOS.Get ("effectStrikeout", strikeout);
            runOS.Get ("effectSuperscript", superscript);
            runOS.Get ("effectSubscript", subscript);
            runOS.Get ("effectProtected", protectedFlag);

            runTexts.Push (runText);
            runPens.Push (pen);
            runFonts.Push (font);
            runFaceBits.Push (static_cast<unsigned short> ((bold ? APIFace_Bold : 0) | (italic ? APIFace_Italic : 0) | (underline ? APIFace_Underline : 0)));
            runEffects.Push ((strikeout ? APIEffect_StrikeOut : 0) | (superscript ? APIEffect_SuperScript : 0) | (subscript ? APIEffect_SubScript : 0) | (protectedFlag ? APIEffect_Protected : 0));
            runSizes.Push (size);
            text += runText;
        }
    } else if (!parameters.Get ("text", text)) {
        return CreateErrorResponse (APIERR_BADPARS, "Missing 'text' (or 'runs') parameter");
    } else {
        text = NormalizeLineBreaks (text);
    }

    // 'memo' may already carry content: the Create path gets its memo from ACAPI_Element_GetDefaults,
    // and a modify may pass one fetched via ACAPI_Element_GetMemo. Replace, never leak.
#ifdef ServerMainVers_2800
    delete memo.textContent;
    memo.textContent = new GS::UniString { text };
#else
    if (memo.textContent != nullptr) {
        BMKillHandle (reinterpret_cast<GSHandle*> (&memo.textContent));
    }
    memo.textContent = BMhAllClear ((text.GetLength () + 1) * sizeof (GS::uchar_t));
    GS::ucscpy (reinterpret_cast<GS::uchar_t*> (*memo.textContent), text.ToUStr ());
    // Before Archicad 28 textContent is a char handle that Archicad reads as an 8-bit string
    // unless the element's charCode is CC_UniCode (APIdefs_Elements.h of the AC25-AC27 DevKits,
    // and their Element_Test example's CreateMultiTextElement, which writes UTF-16 the same way).
    // Without it the UTF-16 content above ends at the first character's high zero byte, so only
    // the first character of every text appeared. CC_UniCode also makes the paragraph/run/eolPos
    // offsets below character offsets, as they are computed.
    textData.charCode = CC_UniCode;
#endif

    // Existing paragraphs (sized for the old content) and textLineStarts - a separate short** array
    // of line-start indices into textContent, distinct from each paragraph's own eolPos - must go
    // before the new content is set: leaving textLineStarts stale while textContent/paragraphs get
    // replaced produces an inconsistent memo that ACAPI_Element_Change silently refuses to persist
    // (confirmed live). Archicad rebuilds textLineStarts from the new paragraphs, as it does on a
    // brand new element. The paragraphs handle owns each paragraph's separately allocated run/tab/
    // eolPos arrays, so it is disposed with ACAPI_DisposeParagraphsHdl (the DevKit's own way, see
    // the Element_Test example), not with a plain BMKillHandle that would leak those inner arrays.
    if (memo.paragraphs != nullptr) {
        ACAPI_DisposeParagraphsHdl (&memo.paragraphs);
        memo.paragraphs = nullptr;
    }
    if (memo.textLineStarts != nullptr) {
        BMKillHandle (reinterpret_cast<GSHandle*> (&memo.textLineStarts));
    }

    // Each run carries its own pen/face/font/size/effects; a field a run does not give defaults to
    // the element-level style, as for a single-run content. A paragraph carries its own
    // justification (API_ParagraphType::just), which BuildTextParagraphs keeps in step with the
    // element-level setting. A run that reaches over a line break is split at it, one part in
    // each paragraph.
    GS::Array<TextRunStyle> runs;
    if (hasRuns) {
        for (UIndex i = 0; i < runTexts.GetSize (); ++i) {
            runs.Push (TextRunStyle { static_cast<Int32> (runTexts[i].GetLength ()), runPens[i], runFaceBits[i], runFonts[i], runEffects[i], runSizes[i] });
        }
    } else {
        runs.Push (TextRunStyle { static_cast<Int32> (text.GetLength ()), textData.pen, textData.faceBits, textData.font, textData.effectsBits, textData.size });
    }
    BuildTextParagraphs (memo, textData, text, runs);

    // Auto-width: the line ends are the ones set above. A wrap width of CreateTexts/ModifyTexts
    // is written after the content, without a memo (TextLabelDetails::SetTextWrapWidth).
    textData.width = 0;
    textData.height = 0;
    textData.nonBreaking = true;
    // Archicad reads the runs of memo.paragraphs, and the eolPos array, only for a multistyle text
    // (APIdefs_Elements.h: useEolPos is "only available for multistyle text"; the DevKit's Element_Test
    // example sets multiStyle with useEolPos). Without it ACAPI_Element_Create made one run in the
    // element-level style, so the bold, italic, pen or size of a run was lost.
    textData.multiStyle = true;
    textData.useEolPos = true;

    return {};
}

static GSErrCode GetTextContentMemo (const API_Guid& elemGuid, API_ElementMemo& memo)
{
#ifdef ServerMainVers_2800
    return ACAPI_Element_GetMemo (elemGuid, &memo, APIMemoMask_TextContent | APIMemoMask_Paragraph);
#else
    // Before Archicad 28 the plain masks may return the content as an 8-bit string with byte
    // offsets; the *Uni masks return it as UTF-16 with character offsets, as it is read below.
    return ACAPI_Element_GetMemo (elemGuid, &memo, APIMemoMask_TextContentUni | APIMemoMask_ParagraphUni);
#endif
}

// Archicad separates the paragraphs of a text's content with a bare '\r' (the testers' AC26 and
// AC28 runs of #2874 read "first\rsecond" back for a content written as "first\nsecond", one
// paragraph per line). The content is read with '\n' instead, as the commands take it (they turn
// "\r\n" and '\r' into '\n'), so a text reads back as it was written and a text typed in Archicad
// reads the same way. Each '\r' becomes one '\n', so the length and the run positions stay as they are.
static GS::UniString WithNewlineLineBreaks (GS::UniString content)
{
    content.ReplaceAll ("\r", "\n");
    return content;
}

static GS::UniString GetTextContentFromMemo (const API_ElementMemo& memo)
{
#ifdef ServerMainVers_2800
    return (memo.textContent != nullptr) ? WithNewlineLineBreaks (*memo.textContent) : GS::EmptyUniString;
#else
    GS::UniString content;
    if (memo.textContent != nullptr) {
        // The handle holds the characters and a terminator (the inverse of ApplyTextContent's
        // write). Its size bounds the read, so an unterminated handle cannot be over-read, and the
        // first terminator inside it ends the content, so any slack Archicad may allocate past the
        // terminator is not taken as text.
        const GSSize byteSize = BMGetHandleSize (reinterpret_cast<GSHandle> (memo.textContent));
        const USize charCount = static_cast<USize> (byteSize / sizeof (GS::uchar_t));
        const GS::uchar_t* chars = reinterpret_cast<const GS::uchar_t*> (*memo.textContent);
        USize contentCharCount = 0;
        while (contentCharCount < charCount && chars[contentCharCount] != 0) {
            ++contentCharCount;
        }
        content = GS::UniString (reinterpret_cast<const GS::UniChar::Layout*> (chars), contentCharCount);
    }
    return WithNewlineLineBreaks (content);
#endif
}

// The content read with the autotext flag off, in which an autotext reads as its "<KEY>" instead
// of its value (the flag CreateElementsCommandBase also turns off, so a key given in the content
// of CreateTexts/CreateLabels is placed as an autotext). The flag is restored right after the
// read. Nothing is returned when the flag cannot be read or switched. contentAsRead is the content
// the caller read with the current flag: when the flag is already off, that is the raw content.
static GS::Optional<GS::UniString> GetRawTextContent (const API_Guid& elemGuid, const GS::UniString& contentAsRead)
{
    bool savedAutoTextFlag = false;
    if (ACAPI_AutoText_GetAutoTextFlag (&savedAutoTextFlag) != NoError) {
        return {};
    }
    if (!savedAutoTextFlag) {
        return contentAsRead;
    }
    bool keysAutoTextFlag = false;
    if (ACAPI_AutoText_ChangeAutoTextFlag (&keysAutoTextFlag) != NoError) {
        return {};
    }
    const GS::OnExit flagGuard ([&savedAutoTextFlag] () { ACAPI_AutoText_ChangeAutoTextFlag (&savedAutoTextFlag); });

    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    if (GetTextContentMemo (elemGuid, memo) != NoError) {
        return {};
    }
    return GetTextContentFromMemo (memo);
}

// The lines as Archicad lays them out (#2804): memo.textLineStarts holds the offset of each line's
// first character in the content, the breaks of a wrapped text included (APIdefs_Elements.h: "Text
// line starts array (indices into the text content)"; ACAPinc.h, ACAPI_Element_GetMemo: "the line
// starts (offsets into textContent)"). They are read as offsets into the same content the paragraphs
// index, which is read as characters. The starts are only reported when they are usable: ascending
// and inside the content; a start at the very end of the content (a closing entry) adds no line.
// Each line is its slice of the content without the line-end characters that end it. The start
// of a line that follows a line end points at that line end ("First\nSecond" gives the starts 0
// and 5 on Archicad 26 and 28, #2809), so the line end is skipped at the start of a line too and
// the reported start is that of its first character.
static void AddTextLines (GS::ObjectState& os, const API_ElementMemo& memo, const GS::UniString& content)
{
    if (memo.textLineStarts == nullptr) {
        return;
    }
    const USize nStarts = static_cast<USize> (BMhGetSize (reinterpret_cast<GSHandle> (memo.textLineStarts)) / sizeof (short));
    if (nStarts == 0) {
        return;
    }

    const USize contentLength = content.GetLength ();
    GS::Array<UIndex> starts;
    for (UIndex i = 0; i < nStarts; ++i) {
        const short start = (*memo.textLineStarts)[i];
        if (start < 0 || static_cast<USize> (start) > contentLength) {
            return;
        }
        if (!starts.IsEmpty () && static_cast<UIndex> (start) <= starts.GetLast ()) {
            return;
        }
        if (static_cast<USize> (start) == contentLength && contentLength > 0) {
            break;
        }
        starts.Push (static_cast<UIndex> (start));
    }
    if (starts.IsEmpty ()) {
        return;
    }

    const auto& startList = os.AddList<Int32> ("lineStarts");
    const auto& lineList = os.AddList<GS::UniString> ("lines");
    for (UIndex i = 0; i < starts.GetSize (); ++i) {
        UIndex start = starts[i];
        UIndex end = (i + 1 < starts.GetSize ()) ? starts[i + 1] : contentLength;
        // content comes from GetTextContentFromMemo, which has turned every '\r' into '\n'.
        if (i > 0 && start < end && content[start] == '\n') {
            ++start;
        }
        while (end > start && content[end - 1] == '\n') {
            --end;
        }
        startList (static_cast<Int32> (start));
        lineList (GS::UniString (content.GetSubstring (start, end - start)));
    }
}

GSErrCode AddTextContent (GS::ObjectState& os, const API_Guid& elemGuid)
{
    API_ElementMemo memo = {};
    const GS::OnExit guard ([&memo] () { ACAPI_DisposeElemMemoHdls (&memo); });
    const GSErrCode err = GetTextContentMemo (elemGuid, memo);
    if (err != NoError) {
        return err;
    }

    const GS::UniString content = GetTextContentFromMemo (memo);
    os.Add ("text", content);
    const GS::Optional<GS::UniString> rawContent = GetRawTextContent (elemGuid, content);
    if (rawContent.HasValue ()) {
        os.Add ("rawText", *rawContent);
    }

    AddTextLines (os, memo, content);

    const UInt32 nParagraphs = (memo.paragraphs != nullptr) ? static_cast<UInt32> (BMhGetSize (reinterpret_cast<GSHandle> (memo.paragraphs)) / sizeof (API_ParagraphType)) : 0;
    os.Add ("paragraphCount", static_cast<int> (nParagraphs));
    if (nParagraphs == 0) {
        return NoError;
    }

    // Every paragraph is read, not only the first: a text placed from the UI may carry one paragraph
    // per line, and a style-only ModifyTexts/ModifyLabels rebuilds the content from what is returned
    // here, so anything skipped would be lost. A run's `from` is relative to its paragraph (DevKit
    // Element_Test example: paragraph 1 starts at 16, its runs at 0 and 9), and neither the runs nor
    // the paragraph ranges cover the line-end characters between them, so each run's text extends
    // to the start of the next run - concatenating the runs gives back the whole content.
    struct RunSpan { UIndex start; UInt32 paragraph; const API_RunType* run; };
    GS::Array<RunSpan> spans;
    for (UInt32 p = 0; p < nParagraphs; ++p) {
        const API_ParagraphType& paragraph = (*memo.paragraphs)[p];
        const UInt32 nRuns = (paragraph.run != nullptr) ? static_cast<UInt32> (BMGetPtrSize (reinterpret_cast<GSPtr> (paragraph.run)) / sizeof (API_RunType)) : 0;
        for (UInt32 i = 0; i < nRuns; ++i) {
            spans.Push (RunSpan { static_cast<UIndex> (paragraph.from + paragraph.run[i].from), p, &paragraph.run[i] });
        }
    }
    // Every run is reported, a single one too: a run created with its own pen/font/face/size keeps
    // that only in the run, so leaving it out would hide the override and a style-only modify,
    // which rebuilds from this read-back, would revert it to the element-level fields.
    if (spans.IsEmpty ()) {
        return NoError;
    }

    // ACAPI_Element_ChangeContent (ChangeTextContent) can leave a run split around the place it
    // changed, with an empty run between the parts ("Say", "", " " for one run "Say ", Archicad 30):
    // within a paragraph, an empty run next to another is left out and neighbouring runs of the same
    // style are read as one, so the runs are the ones the text shows.
    const auto sameStyle = [] (const API_RunType& a, const API_RunType& b) {
        // An autotext (a protected run) stays a run of its own.
        return (a.effectBits & APIEffect_Protected) == 0 &&
            a.pen == b.pen && a.font == b.font && a.faceBits == b.faceBits && a.size == b.size && a.effectBits == b.effectBits;
    };
    struct RunText { UInt32 paragraph; const API_RunType* run; GS::UniString text; };
    GS::Array<RunText> runTexts;
    const USize contentLength = content.GetLength ();
    for (UIndex i = 0; i < spans.GetSize (); ++i) {
        const UIndex start = (i == 0) ? 0 : GS::Min (spans[i].start, contentLength);
        const UIndex end = (i + 1 < spans.GetSize ()) ? GS::Min (spans[i + 1].start, contentLength) : contentLength;
        const GS::UniString text (content.GetSubstring (start, end > start ? end - start : 0));
        const bool samePara = !runTexts.IsEmpty () && runTexts.GetLast ().paragraph == spans[i].paragraph;
        const bool nextSamePara = i + 1 < spans.GetSize () && spans[i + 1].paragraph == spans[i].paragraph;
        if (text.IsEmpty () && (samePara || nextSamePara)) {
            continue;
        }
        if (samePara && sameStyle (*runTexts.GetLast ().run, *spans[i].run)) {
            runTexts.GetLast ().text += text;
            continue;
        }
        runTexts.Push (RunText { spans[i].paragraph, spans[i].run, text });
    }

    const auto& runList = os.AddList<GS::ObjectState> ("runs");
    for (const RunText& runText : runTexts) {
        const API_RunType& run = *runText.run;
        GS::ObjectState runOS;
        runOS.Add ("text", runText.text);
        runOS.Add ("penIndex", run.pen);
        runOS.Add ("fontIndex", run.font);
        AddFontName (runOS, run.font);
        runOS.Add ("bold", (run.faceBits & APIFace_Bold) != 0);
        runOS.Add ("italic", (run.faceBits & APIFace_Italic) != 0);
        runOS.Add ("underline", (run.faceBits & APIFace_Underline) != 0);
        runOS.Add ("heightOverride", run.size);
        runOS.Add ("effectStrikeout", (run.effectBits & APIEffect_StrikeOut) != 0);
        runOS.Add ("effectSuperscript", (run.effectBits & APIEffect_SuperScript) != 0);
        runOS.Add ("effectSubscript", (run.effectBits & APIEffect_SubScript) != 0);
        runOS.Add ("effectProtected", (run.effectBits & APIEffect_Protected) != 0);
        runList (runOS);
    }

    return NoError;
}

bool StyleNeedsContentRebuild (const GS::ObjectState& style)
{
    static const char* const runLevelFields[] = { "penIndex", "fontIndex", "fontName", "bold", "italic", "underline", "height",
                                                  "effectStrikeout", "effectSuperscript", "effectSubscript", "effectProtected" };
    for (const char* field : runLevelFields) {
        if (style.Contains (GS::String (field))) {
            return true;
        }
    }
    return false;
}

bool StyleNeedsParagraphRebuild (const GS::ObjectState& style)
{
    return style.Contains (GS::String ("justification")) || style.Contains (GS::String ("spacing"));
}

GS::UniString TextStyleFieldsNotApplied (const GS::ObjectState& style, const API_TextType& wanted, const API_TextType& got)
{
    // Archicad keeps the values it stores in single precision or rounds, so lengths and factors are
    // compared with a tolerance.
    const double tolerance = 1e-4;
    GS::UniString notApplied;
    const auto check = [&] (const char* key, bool differs) {
        if (style.Contains (GS::String (key)) && differs) {
            if (!notApplied.IsEmpty ()) {
                notApplied += " ";
            }
            notApplied += GS::UniString (key);
        }
    };
    check ("justification", got.just != wanted.just);
    // An out-of-range spacing is only accepted as the current value, and the rebuild writes -1.0
    // into the paragraphs then (BuildTextParagraphs), so that is what reads back.
    const double wantedSpacing = (wanted.spacing <= -1.0 && wanted.spacing >= -10.0) ? wanted.spacing : -1.0;
    check ("spacing", std::abs (got.spacing - wantedSpacing) > tolerance);
#ifdef ServerMainVers_2800
    check ("textFrameShape", got.textFrame.shapeType != wanted.textFrame.shapeType);
    check ("textFrameSizeFixed", got.textFrame.isSizeFixed != wanted.textFrame.isSizeFixed);
    check ("textFrameFixedWidth", std::abs (got.textFrame.fixedWidth - wanted.textFrame.fixedWidth) > tolerance);
    check ("textFrameFixedHeight", std::abs (got.textFrame.fixedHeight - wanted.textFrame.fixedHeight) > tolerance);
#endif
    return notApplied;
}

GS::Optional<GS::ObjectState> ReadContentForStyleOnlyModify (const API_Guid& elemGuid, const GS::ObjectState& style, GS::ObjectState& contentParams)
{
    GS::ObjectState readBack;
    const GSErrCode err = AddTextContent (readBack, elemGuid);
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to read the content of the element.");
    }

    GS::UniString text;
    readBack.Get ("text", text);
    contentParams.Add ("text", text);

    GS::Array<GS::ObjectState> runs;
    if (!readBack.Get ("runs", runs) || runs.IsEmpty ()) {
        // No run information at all (a memo without paragraphs): the content is rebuilt as one
        // run from the element-level fields, which already carry the style. A single styled run
        // is reported by AddTextContent and merged below like any other.
        return {};
    }

    // A protected run is an autotext reference. Whether the memo reads such a run back as its
    // key or as its resolved value is not established, so the rebuild is refused rather than
    // risk turning the reference into static text.
    for (const GS::ObjectState& run : runs) {
        bool protectedRun = false;
        if (run.Get ("effectProtected", protectedRun) && protectedRun) {
            return CreateErrorResponse (APIERR_REFUSEDCMD, "The content has an autotext run; a change of pen, font, faces, height or effects (on a Text also of justification or spacing) would rebuild it from its read-back. Give the content explicitly (text or runs), or change only the element-level style fields.");
        }
    }

    // Every run keeps its own values except the ones the style names: those are set on all runs,
    // otherwise a style-only "bold": true would be overridden by the runs' read-back faces.
    // The style's font comes as fontName or fontIndex; the runs get it as the index either way.
    GS::Optional<short> styleFontIndex;
    const auto fontErr = GetFontIndexFromDetails (style, styleFontIndex);
    if (fontErr.HasValue ()) {
        return fontErr;
    }
    static const char* const boolFields[] = { "bold", "italic", "underline",
                                              "effectStrikeout", "effectSuperscript", "effectSubscript", "effectProtected" };
    const auto& runList = contentParams.AddList<GS::ObjectState> ("runs");
    for (const GS::ObjectState& run : runs) {
        GS::ObjectState mergedRun;
        GS::UniString runText;
        run.Get ("text", runText);
        mergedRun.Add ("text", runText);
        short penIndex = 0;
        if (style.Get ("penIndex", penIndex) || run.Get ("penIndex", penIndex)) {
            mergedRun.Add ("penIndex", penIndex);
        }
        short fontIndex = 0;
        if (styleFontIndex.HasValue ()) {
            mergedRun.Add ("fontIndex", *styleFontIndex);
        } else if (run.Get ("fontIndex", fontIndex)) {
            mergedRun.Add ("fontIndex", fontIndex);
        }
        for (const char* field : boolFields) {
            bool value = false;
            if (style.Get (field, value) || run.Get (field, value)) {
                mergedRun.Add (field, value);
            }
        }
        double height = 0.0;
        if (style.Get ("height", height) || run.Get ("heightOverride", height)) {
            mergedRun.Add ("heightOverride", height);
        }
        runList (mergedRun);
    }
    return {};
}

GSErrCode KeepTextFactors (const API_Guid& elemGuid, double widthFactor, double charSpaceFactor)
{
    API_Element element = {};
    element.header.guid = elemGuid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return err;
    }

    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    API_TextType* text = nullptr;
    if (GetElemTypeId (element.header) == API_TextID) {
        text = &element.text;
        ACAPI_ELEMENT_MASK_SET (mask, API_TextType, widthFactor);
        ACAPI_ELEMENT_MASK_SET (mask, API_TextType, charSpaceFactor);
    } else if (GetElemTypeId (element.header) == API_LabelID && element.label.labelClass == APILblClass_Text) {
        text = &element.label.u.text;
        ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.text.widthFactor);
        ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.text.charSpaceFactor);
    } else {
        return NoError;
    }

    if (text->widthFactor == widthFactor && text->charSpaceFactor == charSpaceFactor) {
        return NoError;
    }
    text->widthFactor = widthFactor;
    text->charSpaceFactor = charSpaceFactor;
    // No memo: a change of these two fields alone is kept (#1585), see the declaration.
    return ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
}

GSErrCode SetTextWrapWidth (const API_Guid& elemGuid, double width)
{
    API_Element element = {};
    element.header.guid = elemGuid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return err;
    }
    if (GetElemTypeId (element.header) != API_TextID) {
        return APIERR_BADID;
    }

    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    element.text.nonBreaking = false;
    element.text.width = width;
    ACAPI_ELEMENT_MASK_SET (mask, API_TextType, nonBreaking);
    ACAPI_ELEMENT_MASK_SET (mask, API_TextType, width);
    // No memo, as in KeepTextFactors: the content and its runs (and any autotext in them) are kept.
    return ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
}

GS::Optional<GS::ObjectState> ApplyTextLabelPenAndAnchorFromStyle (const GS::ObjectState* styleOS, const GS::ObjectState* leaderLineOS, API_LabelType& label, API_Element* mask)
{
    if (styleOS == nullptr) {
        return {};
    }

    Int32 contourPen = 0;
    if (styleOS->Get ("contourPenIndex", contourPen)) {
        Int32 leaderPen = 0;
        if (leaderLineOS != nullptr && leaderLineOS->Get ("penIndex", leaderPen) && leaderPen != contourPen) {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("A Text label draws its frame with the pen of its leader line, so style.contourPenIndex %d and leaderLine.penIndex %d contradict each other: give one of them, or the same pen in both.", (int) contourPen, (int) leaderPen));
        }
        label.pen = static_cast<short> (contourPen);
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, pen);
    }

    bool usedContour = false;
    if (styleOS->Get ("usedContour", usedContour)) {
        bool framed = false;
        if (leaderLineOS != nullptr && leaderLineOS->Get ("framed", framed) && framed != usedContour) {
            return CreateErrorResponse (APIERR_BADPARS, "A Text label's frame is the label's own (leaderLine.framed), so style.usedContour and leaderLine.framed contradict each other: give one of them, or the same value in both.");
        }
        label.framed = usedContour;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, framed);
    }

    double contourOffset = 0.0;
    if (styleOS->Get ("contourOffset", contourOffset)) {
        double leaderOffset = 0.0;
        if (leaderLineOS != nullptr && leaderLineOS->Get ("contourOffset", leaderOffset) && std::abs (leaderOffset - contourOffset) > 1e-6) {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("A Text label's frame offset is the label's own (leaderLine.contourOffset), so style.contourOffset %g and leaderLine.contourOffset %g contradict each other: give one of them, or the same value in both.", contourOffset, leaderOffset));
        }
        label.contourOffset = contourOffset;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, contourOffset);
    }

    GS::UniString anchor;
    if (styleOS->Get ("anchor", anchor)) {
        API_LblAnchorID anchorPoint = APILbl_MiddleAnchor;
        if (anchor.EndsWith ("Top")) {
            anchorPoint = APILbl_TopAnchor;
        } else if (anchor.EndsWith ("Bottom")) {
            // An underlined label also puts its text on the bottom line.
            anchorPoint = (label.anchorPoint == APILbl_Underlined) ? APILbl_Underlined : APILbl_BottomAnchor;
        }
        GS::UniString leaderAnchorPoint;
        if (leaderLineOS != nullptr && leaderLineOS->Get ("anchorPoint", leaderAnchorPoint)) {
            const API_LblAnchorID given = StringToLabelAnchorPoint (leaderAnchorPoint);
            const bool sameLine = (given == APILbl_BottomAnchor || given == APILbl_Underlined) ? anchor.EndsWith ("Bottom") : given == anchorPoint;
            if (!sameLine) {
                return CreateErrorResponse (APIERR_BADPARS, "A Text label anchors its text on the line of its leader line's anchorPoint, so style.anchor '" + anchor + "' and leaderLine.anchorPoint '" + leaderAnchorPoint + "' contradict each other: give one of them, or matching values.");
            }
        } else {
            label.anchorPoint = anchorPoint;
            if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, anchorPoint);
        }
    }
    return {};
}

void AddTextLabelStyleDetails (GS::ObjectState& os, const API_LabelType& label, bool includeReadOnly)
{
    // A Text label's frame offset is the label's own contourOffset (leaderLine.contourOffset), which
    // style.contourOffset writes too. u.text.contourOffset holds it only while the text size is fixed:
    // with fixedSize false Archicad reads it back ten times as large (0.5 as 5, Archicad 30, #3887).
    // The frame pen likewise is the label's pen (leaderLine.penIndex).
    API_TextType text = label.u.text;
    text.contourOffset = label.contourOffset;
    text.contourPen = label.pen;
    text.usedContour = label.framed;
    AddTextStyleDetails (os, text, includeReadOnly);
}

GS::UniString TextLabelStyleFieldsNotKept (const GS::ObjectState& style, const API_LabelType& wantedLabel, const API_LabelType& gotLabel)
{
    const API_TextType& wanted = wantedLabel.u.text;
    const API_TextType& got = gotLabel.u.text;
    const double tolerance = 1e-4;
    GS::UniString notKept;
    const auto check = [&] (const char* key, bool differs) {
        if (style.Contains (GS::String (key)) && differs) {
            notKept += GS::UniString (" style.") + key;
        }
    };
    check ("angle", std::abs (got.angle - wanted.angle) > tolerance);
    check ("anchor", got.anchor != wanted.anchor);
    // The frame pen is the leader line's pen, which Archicad copies to u.text.contourPen only after the
    // command (a read-back inside it still found the pen written to u.text, Archicad 30).
    check ("contourPenIndex", gotLabel.pen != wanted.contourPen);
    // The frame offset is the label's own (see AddTextLabelStyleDetails).
    check ("contourOffset", std::abs (gotLabel.contourOffset - wanted.contourOffset) > tolerance);
    // The frame is the label's own 'framed', which Archicad reads u.text.usedContour back from (#3887, #3888).
    check ("usedContour", gotLabel.framed != wanted.usedContour);
    return notKept;
}

void AddLabelLeaderLineDetails (GS::ObjectState& os, const API_LabelType& label)
{
    os.Add ("penIndex", label.pen);
    os.Add ("lineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, label.ltypeInd)));
    os.Add ("contourOffset", label.contourOffset);
    os.Add ("framed", label.framed);
    os.Add ("hasLeaderLine", label.hasLeaderLine);
    os.Add ("anchorPoint", LabelAnchorPointToString (label.anchorPoint));
    os.Add ("leaderShape", LeaderShapeToString (label.leaderShape));
    os.Add ("squareRootAngle", label.squareRootAngle);
    os.Add ("arrowType", ArrowTypeToString (label.arrowData.arrowType));
    os.Add ("arrowVisible", GetLabelArrowVisible (label));
    os.Add ("arrowPenIndex", label.arrowData.arrowPen);
    os.Add ("arrowSize", label.arrowData.arrowSize);
    os.Add ("hideWithBaseElem", label.hideWithBaseElem);
    os.Add ("begCoordinate", Create2DCoordinateObjectState (label.begC));
    os.Add ("midCoordinate", Create2DCoordinateObjectState (label.midC));
    os.Add ("endCoordinate", Create2DCoordinateObjectState (label.endC));
}

GS::Optional<GS::ObjectState> ApplyLabelLeaderLineSettableDetails (const GS::ObjectState& details, API_LabelType& label, API_Element* mask)
{
    if (details.Get ("penIndex", label.pen)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, pen);
    }
    {
        const GS::ObjectState* attrId = details.Get ("lineTypeId");
        if (attrId != nullptr) {
            if (!ResolveAttributeIndex (*attrId, API_LinetypeID, label.ltypeInd)) {
                return CreateErrorResponse (APIERR_BADPARS, "Invalid 'lineTypeId' line type reference.");
            }
            if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, ltypeInd);
        }
    }
    if (details.Get ("contourOffset", label.contourOffset)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, contourOffset);
    }
    if (details.Get ("framed", label.framed)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, framed);
    }
    if (details.Get ("hasLeaderLine", label.hasLeaderLine)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, hasLeaderLine);
    }
    GS::UniString strVal;
    if (details.Get ("anchorPoint", strVal)) {
        label.anchorPoint = StringToLabelAnchorPoint (strVal);
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, anchorPoint);
    }
    if (details.Get ("leaderShape", strVal)) {
        label.leaderShape = StringToLeaderShape (strVal);
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, leaderShape);
    }
    if (details.Get ("squareRootAngle", label.squareRootAngle)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, squareRootAngle);
    }
    // NOTE: mask each arrowData sub-field individually - ACAPI_ELEMENT_MASK_SET only marks a
    // single byte at the given field's own address, so masking the whole 'arrowData' struct only
    // ever flags its first member (arrowType) as changed; arrowVisibility/arrowPen/arrowSize
    // further into the struct were silently ignored by ACAPI_Element_Change without their own
    // mask entries. That alone was NOT enough either though: confirmed live that even with its own
    // individual mask entry, arrowVisibility changes were still dropped on ModifyLabels unless
    // EVERY other arrowData sub-field is ALSO masked (and reasserted with its current value) in the
    // same call - Archicad's internal validation for this nested struct seems to require the whole
    // unit asserted together, not just the one field actually changing. So: once any arrowData
    // sub-field is touched, mask all of them, re-populating the untouched ones from the element as
    // already fetched via ACAPI_Element_Get (so their value doesn't actually change).
    bool arrowDataTouched = false;
    if (details.Get ("arrowType", strVal)) {
        label.arrowData.arrowType = StringToArrowType (strVal);
        arrowDataTouched = true;
    }
#ifdef ServerMainVers_2900
    if (details.Get ("arrowVisible", label.arrowData.arrowVisibility)) {
        arrowDataTouched = true;
    }
#else
    // begArrow is the label's arrow head (see AddLabelLeaderLineDetails); endArrow is left as it is.
    if (details.Get ("arrowVisible", label.arrowData.begArrow)) {
        arrowDataTouched = true;
    }
#endif
    if (details.Get ("arrowPenIndex", label.arrowData.arrowPen)) {
        arrowDataTouched = true;
    }
    if (details.Get ("arrowSize", label.arrowData.arrowSize)) {
        arrowDataTouched = true;
    }
    if (arrowDataTouched && mask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, arrowData.arrowType);
        ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, arrowData.arrowPen);
        ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, arrowData.arrowSize);
#ifdef ServerMainVers_2900
        ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, arrowData.arrowVisibility);
#else
        ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, arrowData.begArrow);
        ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, arrowData.endArrow);
#endif
    }
    if (details.Get ("hideWithBaseElem", label.hideWithBaseElem)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, hideWithBaseElem);
    }

    return {};
}

void AddLabelSymbolStyleDetails (GS::ObjectState& os, const API_LabelType& label)
{
    os.Add ("textWay", LabelTextWayToString (label.textWay));
    os.Add ("fontIndex", label.font);
    AddFontName (os, label.font);
    os.Add ("bold", (label.faceBits & APIFace_Bold) != 0);
    os.Add ("italic", (label.faceBits & APIFace_Italic) != 0);
    os.Add ("underline", (label.faceBits & APIFace_Underline) != 0);
    os.Add ("flipEnabled", label.flipEnabled);
    os.Add ("nonBreaking", label.nonBreaking);
    os.Add ("textSize", label.textSize);
    os.Add ("useBackgroundFill", label.useBgFill);
    os.Add ("backgroundFillPenIndex", label.fillBgPen);
    os.Add ("effectStrikeout", (label.effectsBits & APIEffect_StrikeOut) != 0);
    os.Add ("effectSuperscript", (label.effectsBits & APIEffect_SuperScript) != 0);
    os.Add ("effectSubscript", (label.effectsBits & APIEffect_SubScript) != 0);
    os.Add ("effectProtected", (label.effectsBits & APIEffect_Protected) != 0);

    // The symbol's own pens and attributes (API_ObjectType, "a symbol label" in its DevKit comment),
    // with the keys an Object has for the same fields.
    const API_ObjectType& symbol = label.u.symbol;
    os.Add ("pen", (Int32) symbol.pen);
    if (symbol.ltypeInd != APIInvalidAttributeIndex) {
        os.Add ("lineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, symbol.ltypeInd)));
    }
    if (symbol.mat != APIInvalidAttributeIndex) {
        os.Add ("surfaceId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_MaterialID, symbol.mat)));
    }
    if (symbol.sectFill != APIInvalidAttributeIndex) {
        os.Add ("sectionFillId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_FilltypeID, symbol.sectFill)));
    }
    os.Add ("sectionFillPen", (Int32) symbol.sectFillPen);
    os.Add ("sectionFillBackgroundPen", (Int32) symbol.sectBGPen);
    os.Add ("sectionContourPen", (Int32) symbol.sectContPen);
    os.Add ("useObjectPens", symbol.useObjPens);
    os.Add ("useObjectLineTypes", symbol.useObjLtypes);
    os.Add ("useObjectMaterials", symbol.useObjMaterials);
    os.Add ("useObjectSectionAttributes", symbol.useObjSectAttrs);

    // The placement and size of the symbol itself, with the keys an Object has for the same fields.
    os.Add ("reflected", symbol.reflected);
    os.Add ("useFixSize", symbol.useXYFixSize);
    os.Add ("fixPoint", (Int32) symbol.fixPoint);
    os.Add ("angle", symbol.angle);
    os.Add ("level", symbol.level);
    os.Add ("xRatio", symbol.xRatio);
    os.Add ("yRatio", symbol.yRatio);
    os.Add ("offset", Create2DCoordinateObjectState (symbol.offset));
    os.Add ("useFixedAngle", symbol.fixedAngle != 0);

    // The symbol's story settings, with the keys an Object has for them.
    os.Add ("visibility", CreateStoryVisibilityObjectState (symbol.visibility));
    os.Add ("isAutoOnStoryVisibility", symbol.isAutoOnStoryVisibility);
    os.Add ("linkToSettings", GS::ObjectState ("homeStoryDifference", (Int32) symbol.linkToSettings.homeStoryDifference, "newCreationMode", symbol.linkToSettings.newCreationMode));
    os.Add ("lightIsOn", symbol.lightIsOn);
}

GS::Optional<GS::ObjectState> ApplyLabelSymbolStyleSettableDetails (const GS::ObjectState& details, API_LabelType& label, API_Element* mask)
{
    GS::UniString strVal;
    if (details.Get ("textWay", strVal)) {
        label.textWay = StringToLabelTextWay (strVal);
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, textWay);
    }
    {
        GS::Optional<short> fontIndex;
        const auto fontErr = GetFontIndexFromDetails (details, fontIndex);
        if (fontErr.HasValue ()) {
            return fontErr;
        }
        if (fontIndex.HasValue ()) {
            label.font = *fontIndex;
            if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, font);
        }
    }
    bool bold = (label.faceBits & APIFace_Bold) != 0;
    bool italic = (label.faceBits & APIFace_Italic) != 0;
    bool underline = (label.faceBits & APIFace_Underline) != 0;
    bool faceChanged = false;
    faceChanged |= details.Get ("bold", bold);
    faceChanged |= details.Get ("italic", italic);
    faceChanged |= details.Get ("underline", underline);
    if (faceChanged) {
        label.faceBits = static_cast<unsigned short> ((bold ? APIFace_Bold : 0) | (italic ? APIFace_Italic : 0) | (underline ? APIFace_Underline : 0));
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, faceBits);
    }
    if (details.Get ("flipEnabled", label.flipEnabled)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, flipEnabled);
    }
    if (details.Get ("nonBreaking", label.nonBreaking)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, nonBreaking);
    }
    if (details.Get ("textSize", label.textSize)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, textSize);
    }
    if (details.Get ("useBackgroundFill", label.useBgFill)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, useBgFill);
    }
    if (details.Get ("backgroundFillPenIndex", label.fillBgPen)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, fillBgPen);
    }
    bool strikeout = (label.effectsBits & APIEffect_StrikeOut) != 0;
    bool superscript = (label.effectsBits & APIEffect_SuperScript) != 0;
    bool subscript = (label.effectsBits & APIEffect_SubScript) != 0;
    bool protectedFlag = (label.effectsBits & APIEffect_Protected) != 0;
    bool effectsChanged = false;
    effectsChanged |= details.Get ("effectStrikeout", strikeout);
    effectsChanged |= details.Get ("effectSuperscript", superscript);
    effectsChanged |= details.Get ("effectSubscript", subscript);
    effectsChanged |= details.Get ("effectProtected", protectedFlag);
    if (effectsChanged) {
        label.effectsBits = (strikeout ? APIEffect_StrikeOut : 0) | (superscript ? APIEffect_SuperScript : 0) | (subscript ? APIEffect_SubScript : 0) | (protectedFlag ? APIEffect_Protected : 0);
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, effectsBits);
    }

    // The symbol's own pens and attributes, as CreateObjects / ModifyObjects write them on an Object.
    API_ObjectType& symbol = label.u.symbol;
    Int32 penValue = 0;
    if (details.Get ("pen", penValue)) {
        symbol.pen = (short) penValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.pen);
    }
    const GS::ObjectState* lineTypeIdOS = details.Get ("lineTypeId");
    if (lineTypeIdOS != nullptr) {
        if (!ResolveAttributeIndex (*lineTypeIdOS, API_LinetypeID, symbol.ltypeInd)) {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid 'lineTypeId' line type reference.");
        }
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.ltypeInd);
    }
    const GS::ObjectState* surfaceIdOS = details.Get ("surfaceId");
    if (surfaceIdOS != nullptr) {
        if (!ResolveAttributeIndex (*surfaceIdOS, API_MaterialID, symbol.mat)) {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid 'surfaceId' surface reference.");
        }
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.mat);
    }
    const GS::ObjectState* sectionFillIdOS = details.Get ("sectionFillId");
    if (sectionFillIdOS != nullptr) {
        if (!ResolveAttributeIndex (*sectionFillIdOS, API_FilltypeID, symbol.sectFill)) {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid 'sectionFillId' fill reference.");
        }
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.sectFill);
    }
    if (details.Get ("sectionFillPen", penValue)) {
        symbol.sectFillPen = (short) penValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.sectFillPen);
    }
    if (details.Get ("sectionFillBackgroundPen", penValue)) {
        symbol.sectBGPen = (short) penValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.sectBGPen);
    }
    if (details.Get ("sectionContourPen", penValue)) {
        symbol.sectContPen = (short) penValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.sectContPen);
    }
    if (details.Get ("useObjectPens", symbol.useObjPens)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.useObjPens);
    }
    if (details.Get ("useObjectLineTypes", symbol.useObjLtypes)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.useObjLtypes);
    }
    if (details.Get ("useObjectMaterials", symbol.useObjMaterials)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.useObjMaterials);
    }
    if (details.Get ("useObjectSectionAttributes", symbol.useObjSectAttrs)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.useObjSectAttrs);
    }

    // The placement and size of the symbol, as CreateObjects / ModifyObjects write them on an Object.
    if (details.Get ("reflected", symbol.reflected)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.reflected);
    }
    if (details.Get ("useFixSize", symbol.useXYFixSize)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.useXYFixSize);
    }
    Int32 fixPointValue = 0;
    if (details.Get ("fixPoint", fixPointValue)) {
        symbol.fixPoint = (short) fixPointValue;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.fixPoint);
    }
    if (details.Get ("angle", symbol.angle)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.angle);
    }
    if (details.Get ("level", symbol.level)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.level);
    }
    if (details.Get ("xRatio", symbol.xRatio)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.xRatio);
    }
    if (details.Get ("yRatio", symbol.yRatio)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.yRatio);
    }
    const GS::ObjectState* offsetOS = details.Get ("offset");
    if (offsetOS != nullptr) {
        symbol.offset = Get2DCoordinateFromObjectState (*offsetOS);
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.offset);
    }
    bool useFixedAngle = false;
    if (details.Get ("useFixedAngle", useFixedAngle)) {
        symbol.fixedAngle = useFixedAngle ? 1 : 0;
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.fixedAngle);
    }

    // The symbol's story settings, as CreateObjects / ModifyObjects write them on an Object: each
    // field masked on its own (ACAPI_ELEMENT_MASK_SET marks the first byte of what it names, #2821).
    const GS::ObjectState* visibilityOS = details.Get ("visibility");
    if (visibilityOS != nullptr) {
        visibilityOS->Get ("showOnHome", symbol.visibility.showOnHome);
        visibilityOS->Get ("showAllAbove", symbol.visibility.showAllAbove);
        visibilityOS->Get ("showAllBelow", symbol.visibility.showAllBelow);
        Int32 relValue = 0;
        if (visibilityOS->Get ("showRelAbove", relValue)) {
            symbol.visibility.showRelAbove = (short) relValue;
        }
        if (visibilityOS->Get ("showRelBelow", relValue)) {
            symbol.visibility.showRelBelow = (short) relValue;
        }
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.visibility.showOnHome);
            ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.visibility.showAllAbove);
            ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.visibility.showAllBelow);
            ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.visibility.showRelAbove);
            ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.visibility.showRelBelow);
        }
    }
    if (details.Get ("isAutoOnStoryVisibility", symbol.isAutoOnStoryVisibility)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.isAutoOnStoryVisibility);
    }
    const GS::ObjectState* linkOS = details.Get ("linkToSettings");
    if (linkOS != nullptr) {
        Int32 homeDiff = 0;
        if (linkOS->Get ("homeStoryDifference", homeDiff)) {
            symbol.linkToSettings.homeStoryDifference = (short) homeDiff;
        }
        linkOS->Get ("newCreationMode", symbol.linkToSettings.newCreationMode);
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.linkToSettings.homeStoryDifference);
            ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.linkToSettings.newCreationMode);
        }
    }
    if (details.Get ("lightIsOn", symbol.lightIsOn)) {
        if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, u.symbol.lightIsOn);
    }

    return {};
}

GS::UniString LabelSymbolStyleFieldsNotApplied (const GS::ObjectState& symbolStyle, const API_LabelType& wanted, const API_LabelType& got)
{
    GS::UniString notApplied;
    const auto check = [&] (const char* key, bool differs) {
        if (symbolStyle.Contains (GS::String (key)) && differs) {
            if (!notApplied.IsEmpty ()) {
                notApplied += " ";
            }
            notApplied += GS::UniString (key);
        }
    };
    check ("pen", got.u.symbol.pen != wanted.u.symbol.pen);
    check ("lineTypeId", got.u.symbol.ltypeInd != wanted.u.symbol.ltypeInd);
    check ("surfaceId", got.u.symbol.mat != wanted.u.symbol.mat);
    check ("sectionFillId", got.u.symbol.sectFill != wanted.u.symbol.sectFill);
    check ("sectionFillPen", got.u.symbol.sectFillPen != wanted.u.symbol.sectFillPen);
    check ("sectionFillBackgroundPen", got.u.symbol.sectBGPen != wanted.u.symbol.sectBGPen);
    check ("sectionContourPen", got.u.symbol.sectContPen != wanted.u.symbol.sectContPen);
    check ("useObjectPens", got.u.symbol.useObjPens != wanted.u.symbol.useObjPens);
    check ("useObjectLineTypes", got.u.symbol.useObjLtypes != wanted.u.symbol.useObjLtypes);
    check ("useObjectMaterials", got.u.symbol.useObjMaterials != wanted.u.symbol.useObjMaterials);
    check ("useObjectSectionAttributes", got.u.symbol.useObjSectAttrs != wanted.u.symbol.useObjSectAttrs);
    const auto differ = [] (double a, double b) { return std::abs (a - b) > 1e-6; };
    check ("reflected", got.u.symbol.reflected != wanted.u.symbol.reflected);
    check ("useFixSize", got.u.symbol.useXYFixSize != wanted.u.symbol.useXYFixSize);
    check ("fixPoint", got.u.symbol.fixPoint != wanted.u.symbol.fixPoint);
    check ("angle", differ (got.u.symbol.angle, wanted.u.symbol.angle));
    check ("level", differ (got.u.symbol.level, wanted.u.symbol.level));
    check ("xRatio", differ (got.u.symbol.xRatio, wanted.u.symbol.xRatio));
    check ("yRatio", differ (got.u.symbol.yRatio, wanted.u.symbol.yRatio));
    check ("offset", differ (got.u.symbol.offset.x, wanted.u.symbol.offset.x) || differ (got.u.symbol.offset.y, wanted.u.symbol.offset.y));
    check ("useFixedAngle", (got.u.symbol.fixedAngle != 0) != (wanted.u.symbol.fixedAngle != 0));
    const API_StoryVisibility& wv = wanted.u.symbol.visibility;
    const API_StoryVisibility& gv = got.u.symbol.visibility;
    check ("visibility", gv.showOnHome != wv.showOnHome || gv.showAllAbove != wv.showAllAbove || gv.showAllBelow != wv.showAllBelow ||
        gv.showRelAbove != wv.showRelAbove || gv.showRelBelow != wv.showRelBelow);
    check ("isAutoOnStoryVisibility", got.u.symbol.isAutoOnStoryVisibility != wanted.u.symbol.isAutoOnStoryVisibility);
    check ("linkToSettings", got.u.symbol.linkToSettings.homeStoryDifference != wanted.u.symbol.linkToSettings.homeStoryDifference ||
        got.u.symbol.linkToSettings.newCreationMode != wanted.u.symbol.linkToSettings.newCreationMode);
    check ("lightIsOn", got.u.symbol.lightIsOn != wanted.u.symbol.lightIsOn);
    return notApplied;
}

GS::UniString LabelSymbolStylePutBackDifferences (const GS::ObjectState& symbolStyle, const API_LabelType& before, const API_LabelType& after)
{
    GS::UniString differs = LabelSymbolStyleFieldsNotApplied (symbolStyle, before, after);
    const auto check = [&] (const char* key, bool differ) {
        if (symbolStyle.Contains (GS::String (key)) && differ) {
            differs += (differs.IsEmpty () ? GS::UniString () : GS::UniString (" ")) + GS::UniString (key);
        }
    };
    check ("textWay", after.textWay != before.textWay);
    check ("fontIndex", after.font != before.font);
    check ("fontName", after.font != before.font);
    check ("bold", after.faceBits != before.faceBits);
    check ("italic", after.faceBits != before.faceBits);
    check ("underline", after.faceBits != before.faceBits);
    check ("flipEnabled", after.flipEnabled != before.flipEnabled);
    check ("nonBreaking", after.nonBreaking != before.nonBreaking);
    check ("textSize", std::abs (after.textSize - before.textSize) > 1e-6);
    check ("useBackgroundFill", after.useBgFill != before.useBgFill);
    check ("backgroundFillPenIndex", after.fillBgPen != before.fillBgPen);
    for (const char* effect : { "effectStrikeout", "effectSuperscript", "effectSubscript", "effectProtected" }) {
        check (effect, after.effectsBits != before.effectsBits);
    }
    return differs;
}

// API_LabelType::textWay is one field of the label, documented "for textual labels", and the
// Symbol label settings have the same direction choice, which symbolStyle.textWay has always
// written. The label-level "textWay" writes it for either class (#2666). Of API_DirID, labels take
// only Parallel, Horizontal, Vertical and General (APIdefs_Elements.h, AC25 to AC30); General is the
// custom angle, which a Text label takes from style.angle.
void AddLabelTextWay (GS::ObjectState& os, const API_LabelType& label)
{
    os.Add ("textWay", LabelTextWayToString (label.textWay));
}

GS::Optional<GS::ObjectState> ApplyLabelTextWay (const GS::ObjectState& item, API_LabelType& label, API_Element* mask)
{
    GS::UniString textWay;
    if (!item.Get ("textWay", textWay)) {
        return {};
    }
    const GS::ObjectState* symbolStyleOS = item.Get ("symbolStyle");
    GS::UniString symbolTextWay;
    if (symbolStyleOS != nullptr && symbolStyleOS->Get ("textWay", symbolTextWay)) {
        return CreateErrorResponse (APIERR_BADPARS, "Give textWay either on the label or in symbolStyle, not in both.");
    }
    label.textWay = StringToLabelTextWay (textWay);
    if (mask != nullptr) ACAPI_ELEMENT_MASK_SET (*mask, API_LabelType, textWay);
    return {};
}

GS::UniString TextLabelPutBackDifferences (const API_Element& mask, const API_Element& before, const API_Element& after, bool skipFactors)
{
    GS::UniString differs;
    const auto add = [&differs] (const char* name, bool differ) {
        if (differ) {
            differs += (differs.IsEmpty () ? GS::UniString () : GS::UniString (", ")) + name;
        }
    };
    const auto coordDiffers = [] (const API_Coord& a, const API_Coord& b) { return std::abs (a.x - b.x) > 1e-6 || std::abs (a.y - b.y) > 1e-6; };
#define LBL_EQ(f) if (ACAPI_ELEMENT_MASK_CHECK (mask, API_LabelType, f)) { add (#f, !(after.label.f == before.label.f)); }
#define LBL_APPROX(f) if (ACAPI_ELEMENT_MASK_CHECK (mask, API_LabelType, f)) { add (#f, std::abs (after.label.f - before.label.f) > 1e-6); }
#define LBL_COORD(f) if (ACAPI_ELEMENT_MASK_CHECK (mask, API_LabelType, f)) { add (#f, coordDiffers (after.label.f, before.label.f)); }
    LBL_EQ (u.text.pen) LBL_EQ (u.text.faceBits) LBL_EQ (u.text.font) LBL_EQ (u.text.fixedAngle) LBL_EQ (u.text.anchor) LBL_EQ (u.text.just)
    LBL_APPROX (u.text.size) LBL_APPROX (u.text.spacing) LBL_APPROX (u.text.angle) LBL_EQ (u.text.effectsBits)
    LBL_EQ (u.text.fixedSize) LBL_EQ (u.text.usedContour) LBL_EQ (u.text.usedFill) LBL_EQ (u.text.contourPen) LBL_EQ (u.text.fillPen)
    LBL_APPROX (u.text.contourOffset) LBL_EQ (u.text.flipEnabled) LBL_EQ (u.text.nonBreaking) LBL_EQ (u.text.useEolPos)
    LBL_EQ (u.text.nLine) LBL_APPROX (u.text.width) LBL_APPROX (u.text.height)
    if (!skipFactors) {
        LBL_APPROX (u.text.widthFactor) LBL_APPROX (u.text.charSpaceFactor)
    }
#ifdef ServerMainVers_2800
    LBL_EQ (u.text.textFrame.shapeType) LBL_EQ (u.text.textFrame.isSizeFixed) LBL_APPROX (u.text.textFrame.fixedWidth) LBL_APPROX (u.text.textFrame.fixedHeight)
#endif
    LBL_EQ (textWay) LBL_EQ (font) LBL_EQ (faceBits) LBL_EQ (flipEnabled) LBL_EQ (nonBreaking) LBL_APPROX (textSize) LBL_EQ (useBgFill)
    LBL_EQ (fillBgPen) LBL_EQ (effectsBits) LBL_EQ (pen) LBL_EQ (ltypeInd) LBL_APPROX (contourOffset) LBL_EQ (framed) LBL_EQ (hasLeaderLine)
    LBL_EQ (anchorPoint) LBL_EQ (leaderShape) LBL_APPROX (squareRootAngle) LBL_EQ (hideWithBaseElem)
    LBL_EQ (arrowData.arrowType) LBL_EQ (arrowData.arrowPen) LBL_APPROX (arrowData.arrowSize)
#ifdef ServerMainVers_2900
    LBL_EQ (arrowData.arrowVisibility)
#else
    LBL_EQ (arrowData.begArrow) LBL_EQ (arrowData.endArrow)
#endif
    LBL_COORD (begC) LBL_COORD (midC) LBL_COORD (endC)
#undef LBL_EQ
#undef LBL_APPROX
#undef LBL_COORD
    return differs;
}

GS::UniString TextContentDifferences (const API_ElementMemo& before, const API_ElementMemo& after)
{
    if (GetTextContentFromMemo (before) != GetTextContentFromMemo (after)) {
        return "content";
    }
    const UInt32 nBefore = (before.paragraphs != nullptr) ? static_cast<UInt32> (BMhGetSize (reinterpret_cast<GSHandle> (before.paragraphs)) / sizeof (API_ParagraphType)) : 0;
    const UInt32 nAfter = (after.paragraphs != nullptr) ? static_cast<UInt32> (BMhGetSize (reinterpret_cast<GSHandle> (after.paragraphs)) / sizeof (API_ParagraphType)) : 0;
    if (nBefore != nAfter) {
        return "content paragraphs";
    }
    for (UInt32 p = 0; p < nBefore; ++p) {
        const API_ParagraphType& a = (*before.paragraphs)[p];
        const API_ParagraphType& b = (*after.paragraphs)[p];
        const UInt32 runsA = (a.run != nullptr) ? static_cast<UInt32> (BMGetPtrSize (reinterpret_cast<GSPtr> (a.run)) / sizeof (API_RunType)) : 0;
        const UInt32 runsB = (b.run != nullptr) ? static_cast<UInt32> (BMGetPtrSize (reinterpret_cast<GSPtr> (b.run)) / sizeof (API_RunType)) : 0;
        if (runsA != runsB) {
            return "content runs";
        }
        for (UInt32 r = 0; r < runsA; ++r) {
            const API_RunType& x = a.run[r];
            const API_RunType& y = b.run[r];
            if (x.from != y.from || x.range != y.range || x.pen != y.pen || x.font != y.font || x.faceBits != y.faceBits ||
                x.effectBits != y.effectBits || std::abs (x.size - y.size) > 1e-6) {
                return "content run styles";
            }
        }
    }
    return {};
}

} // namespace TextLabelDetails

// For a Slab, ACAPI_Element_CalcBounds goes through Archicad's 2D bound calculation, which
// dereferences the current window's draw environment - null when the slab is not drawn in
// that window (another story is displayed, its layer is hidden, or a non-floor-plan window
// is active), so Archicad dies with a SIGSEGV instead of returning an error (#686). A Slab's
// 2D extent is the extent of its polygon, so take it from the element memo instead - that is
// available no matter what the current window shows. Curved slab edges bulge slightly beyond
// the polygon vertices, but for a default label position the vertex extent is close enough.
static void CalcLabelParentBounds (const API_Elem_Head& parentElemHead, API_Box3D& box)
{
    if (GetElemTypeId (parentElemHead) != API_SlabID) {
        // const_cast: before AC27 ACAPI_Element_CalcBounds maps to ACAPI_Database, which takes void*
        ACAPI_Element_CalcBounds (const_cast<API_Elem_Head*> (&parentElemHead), &box);
        return;
    }

    bool isFirstCoord = true;
    for (const PolygonData& polygon : GetPolygonsFromMemoCoords (parentElemHead.guid)) {
        for (const API_Coord& coord : polygon.coords) {
            if (isFirstCoord || coord.x < box.xMin) box.xMin = coord.x;
            if (isFirstCoord || coord.x > box.xMax) box.xMax = coord.x;
            if (isFirstCoord || coord.y < box.yMin) box.yMin = coord.y;
            if (isFirstCoord || coord.y > box.yMax) box.yMax = coord.y;
            isFirstCoord = false;
        }
    }
}

// API_AddParType cannot carry Dictionary parameter values ("Dictionary parameters are currently
// inaccessible with this structure", APIdefs_LibraryParts.h): the Label tool defaults list them, but
// with an empty value. Passed on to ACAPI_Element_Create, the label is placed with an empty
// dictionary, and a library part that reads one (Flexi_Zone_Label's hidden "dict_words") fails -
// it is drawn as its hotspot only, and ACAPI_LibraryPart_OpenParameters on it answers
// APIERR_GENERAL, so Get/SetGDLParametersOfElements refuse it (#742, found and tested on AC29 by
// the reporter). Left out of memo.params, Archicad fills them in from the library part.
static void RemoveDictionaryParameters (API_AddParType**& params)
{
    if (params == nullptr) {
        return;
    }
    const GSSize count = BMGetHandleSize ((GSHandle) params) / sizeof (API_AddParType);
    GSSize kept = 0;
    for (GSSize ii = 0; ii < count; ++ii) {
        if ((*params)[ii].typeID != APIParT_Dictionary) {
            ++kept;
        }
    }
    if (kept == count) {
        return;
    }
    // A fresh handle instead of resizing in place: a handle from the API is not safe to hand to
    // BMReallocHandle (#452). The kept entries move over as they are, with the handles of their
    // array values, so only the outer block is freed here.
    API_AddParType** filtered = reinterpret_cast<API_AddParType**> (BMAllocateHandle (kept * sizeof (API_AddParType), ALLOCATE_CLEAR, 0));
    if (filtered == nullptr) {
        return;
    }
    GSSize target = 0;
    for (GSSize ii = 0; ii < count; ++ii) {
        if ((*params)[ii].typeID != APIParT_Dictionary) {
            (*filtered)[target++] = (*params)[ii];
        }
    }
    BMKillHandle (reinterpret_cast<GSHandle*> (&params));
    params = filtered;
}

// In a section, elevation, interior elevation or 3D document a model element is drawn by a section
// element (API_SectElemID) of that database, and an associative label there belongs to that section
// element: the DevKit's Element_Test (Do_CreateLabel_Associative) creates one with the clicked section
// element as parent and API_SectElemID as parentType. Given the model element itself as parent there,
// the label was placed as an independent one (#2876). Returns the section element of the model element
// in the current database, or APINULLGuid when the current database is no such view or does not show it.
static API_Guid FindSectionElementOfModelElement (const API_Guid& modelElemGuid)
{
    API_DatabaseInfo currentDatabase = {};
    if (ACAPI_Database_GetCurrentDatabase (&currentDatabase) != NoError) {
        return APINULLGuid;
    }
    if (currentDatabase.typeID != APIWind_SectionID &&
        currentDatabase.typeID != APIWind_ElevationID &&
        currentDatabase.typeID != APIWind_InteriorElevationID &&
        currentDatabase.typeID != APIWind_DocumentFrom3DID) {
        return APINULLGuid;
    }

    GS::Array<API_Guid> sectionElements;
    if (ACAPI_Element_GetElemList (API_SectElemID, &sectionElements) != NoError) {
        return APINULLGuid;
    }
    for (const API_Guid& sectionElementGuid : sectionElements) {
        API_Element sectionElement = {};
        sectionElement.header.guid = sectionElementGuid;
        if (ACAPI_Element_Get (&sectionElement) == NoError && sectionElement.sectElem.parentGuid == modelElemGuid) {
            return sectionElementGuid;
        }
    }
    return APINULLGuid;
}

// Whether the memo of the Label tool defaults holds any text content. Before Archicad 28 the
// content is a char handle, 8-bit or UTF-16 by the defaults' charCode, so it is not empty when
// either of its first two bytes is set (an empty content is a terminator only).
static bool HasTextContent (const API_ElementMemo& memo)
{
#ifdef ServerMainVers_2800
    return memo.textContent != nullptr && !memo.textContent->IsEmpty ();
#else
    if (memo.textContent == nullptr || *memo.textContent == nullptr) {
        return false;
    }
    const GSSize byteSize = BMGetHandleSize (reinterpret_cast<GSHandle> (memo.textContent));
    const char* bytes = *memo.textContent;
    return (byteSize > 0 && bytes[0] != 0) || (byteSize > 1 && bytes[1] != 0);
#endif
}

// Keeps the content of the defaults' memo (a favorite's content) and applies to it the style
// fields that 'style' changed: Archicad reads the pen, font, face, effects and size of a
// multistyle label from its runs and the justification and spacing from its paragraphs, not from
// API_TextType, so a changed field is written to every run or paragraph. The rest of the runs,
// their ranges and the content, stay as the favorite has them.
static void KeepTextContentWithStyle (API_ElementMemo& memo, const API_TextType& before, const API_TextType& after)
{
    if (memo.paragraphs == nullptr || *memo.paragraphs == nullptr) {
        return;
    }
    const GSSize paragraphCount = BMGetHandleSize (reinterpret_cast<GSHandle> (memo.paragraphs)) / sizeof (API_ParagraphType);
    for (GSSize p = 0; p < paragraphCount; ++p) {
        API_ParagraphType& paragraph = (*memo.paragraphs)[p];
        if (after.just != before.just) {
            paragraph.just = after.just;
        }
        if (after.spacing != before.spacing) {
            paragraph.spacing = after.spacing;
        }
        if (paragraph.run == nullptr) {
            continue;
        }
        const GSSize runCount = BMGetPtrSize (reinterpret_cast<GSPtr> (paragraph.run)) / sizeof (API_RunType);
        for (GSSize r = 0; r < runCount; ++r) {
            API_RunType& run = paragraph.run[r];
            if (after.pen != before.pen) {
                run.pen = after.pen;
            }
            if (after.font != before.font) {
                run.font = after.font;
            }
            if (after.faceBits != before.faceBits) {
                run.faceBits = after.faceBits;
            }
            if (after.effectsBits != before.effectsBits) {
                run.effectBits = static_cast<unsigned short> (after.effectsBits);
            }
            if (after.size != before.size) {
                run.size = after.size;
            }
        }
    }
}

GS::Optional<GS::ObjectState> CreateLabelsCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories&, const GS::ObjectState& parameters) const
{
    const GS::Optional<GS::ObjectState> layerError = ApplyLayerIndexFromParameters (parameters, element);
    if (layerError.HasValue ()) {
        return layerError;
    }
    parameters.Get ("floorInd", element.header.floorInd);

    const GS::ObjectState* begCOS = parameters.Get ("begCoordinate");
    const GS::ObjectState* midCOS = parameters.Get ("midCoordinate");
    const GS::ObjectState* endCOS = parameters.Get ("endCoordinate");

    element.label.parent = GetGuidFromArrayItem ("parentElementId", parameters);
    API_Elem_Head parentElemHead = {};
    bool parentIsSectionElement = false;
    if (element.label.parent != APINULLGuid) {
        parentElemHead.guid = element.label.parent;
        if (ACAPI_Element_GetHeader (&parentElemHead) != NoError) {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid parent element GUID");
        }

        // In a section, elevation, interior elevation or 3D document the label belongs to the
        // section element that draws the model element there, see FindSectionElementOfModelElement.
        if (GetElemTypeId (parentElemHead) != API_SectElemID) {
            const API_Guid sectionElementGuid = FindSectionElementOfModelElement (parentElemHead.guid);
            if (sectionElementGuid != APINULLGuid) {
                parentElemHead = {};
                parentElemHead.guid = sectionElementGuid;
                if (ACAPI_Element_GetHeader (&parentElemHead) != NoError) {
                    return CreateErrorResponse (APIERR_BADPARS, "Failed to read the section element that shows the parent element in this window.");
                }
                element.label.parent = sectionElementGuid;
            }
        }
        parentIsSectionElement = GetElemTypeId (parentElemHead) == API_SectElemID;

#ifdef ServerMainVers_2600
        element.label.parentType = parentElemHead.type;
#else
        element.label.parentType = parentElemHead.typeID;
#endif
        element.header.floorInd = parentElemHead.floorInd;
    }

    if (begCOS != nullptr) {
        element.label.begC = Get2DCoordinateFromObjectState (*begCOS);
    } else if (parentIsSectionElement) {
        // The bounds of a section element are not read: ACAPI_Element_CalcBounds goes through the
        // window's 2D drawing (see CalcLabelParentBounds). At the default position begC is not used.
        if (midCOS != nullptr && endCOS != nullptr) {
            return CreateErrorResponse (APIERR_BADPARS, "Give 'begCoordinate' together with 'midCoordinate' and 'endCoordinate' for a label of an element in a section, elevation, interior elevation or 3D document.");
        }
    } else if (parentElemHead.guid != APINULLGuid) {
        API_Box3D box = {};
        CalcLabelParentBounds (parentElemHead, box);
        element.label.begC.x = (box.xMin + box.xMax) / 2.0;
        element.label.begC.y = (box.yMin + box.yMax) / 2.0;
    } else {
        return CreateErrorResponse (APIERR_BADPARS, "Missing 'begCoordinate' parameter");
    }


    if (midCOS != nullptr && endCOS != nullptr) {
        element.label.midC = Get2DCoordinateFromObjectState (*midCOS);
        element.label.endC = Get2DCoordinateFromObjectState (*endCOS);
        element.label.createAtDefaultPosition = false;
    } else {
        element.label.createAtDefaultPosition = true;
    }

    // The class the Label tool defaults (or the favorite applied to them) came with: only a Symbol
    // default names a symbol library part in u.symbol, see the Symbol branch below.
    const API_LblClassID defaultLabelClass = element.label.labelClass;
    GS::UniString labelClassStr;
    const bool hasLabelClass = parameters.Get ("labelClass", labelClassStr);
    if (hasLabelClass) {
        element.label.labelClass = (labelClassStr == "Symbol") ? APILblClass_Symbol : APILblClass_Text;
    }

    // libraryPartName names the symbol label's library part, so it makes a Symbol label when
    // labelClass is omitted, and contradicts an explicit 'Text'.
    GS::UniString libraryPartName;
    const bool hasLibraryPartName = parameters.Get ("libraryPartName", libraryPartName) && !libraryPartName.IsEmpty ();
    if (hasLibraryPartName) {
        if (hasLabelClass && element.label.labelClass != APILblClass_Symbol) {
            return CreateErrorResponse (APIERR_BADPARS, "libraryPartName names the library part of a Symbol label, but labelClass is 'Text'. Omit labelClass or set it to 'Symbol'.");
        }
        element.label.labelClass = APILblClass_Symbol;
    }

    const GS::ObjectState* leaderLineOS = parameters.Get ("leaderLine");
    if (leaderLineOS != nullptr) {
        auto leaderLineErr = TextLabelDetails::ApplyLabelLeaderLineSettableDetails (*leaderLineOS, element.label, nullptr);
        if (leaderLineErr.HasValue ()) {
            return leaderLineErr;
        }
    }

    auto textWayErr = TextLabelDetails::ApplyLabelTextWay (parameters, element.label, nullptr);
    if (textWayErr.HasValue ()) {
        return textWayErr;
    }

    if (element.label.labelClass == APILblClass_Text) {
        auto penAndAnchorErr = TextLabelDetails::ApplyTextLabelPenAndAnchorFromStyle (parameters.Get ("style"), leaderLineOS, element.label, nullptr);
        if (penAndAnchorErr.HasValue ()) {
            return penAndAnchorErr;
        }
        // Style MUST be applied before content: CreateExt builds paragraphs/runs from
        // element.label.u.text.pen/faceBits/font/size at the time ApplyTextContent runs, and
        // Archicad ignores those top-level fields afterwards for a multistyle (paragraph-based)
        // element - only the run's own copies matter once paragraphs exist.
        const API_TextType textBeforeStyle = element.label.u.text;
        const GS::ObjectState* styleOS = parameters.Get ("style");
        if (styleOS != nullptr) {
            auto styleErr = TextLabelDetails::ApplyTextStyleSettableDetails (*styleOS, element.label.u.text, nullptr, true);
            if (styleErr.HasValue ()) {
                return styleErr;
            }
        }

        // The Label tool defaults, or a favorite applied to them, carry the content of their label,
        // autotext included, in the memo read with the autotext flag off (CreateElementsCommandBase;
        // the DevKit's Element_Test example creates its labels from that memo too, and PlaceLabelOn
        // of its MEP_Test example labels elements from the defaults the same way, as Document >
        // Label Selected Items does). Without 'text' and 'runs' that content is kept as it is
        // (#2946, #2877).
        GS::UniString favoriteName;
        const bool fromFavorite = parameters.Get ("favoriteName", favoriteName) && !favoriteName.IsEmpty ();
        if (!parameters.Contains ("text") && !parameters.Contains ("runs")) {
            if (!HasTextContent (memo)) {
                return CreateErrorResponse (APIERR_BADPARS, GS::UniString ("Missing 'text' (or 'runs') parameter: ") +
                    (fromFavorite ? "the favorite '" + favoriteName + "'" : GS::UniString ("the Label tool default")) + " has no text content to keep.");
            }
            KeepTextContentWithStyle (memo, textBeforeStyle, element.label.u.text);
            return {};
        }

        auto err = TextLabelDetails::ApplyTextContent (memo, element.label.u.text, parameters);
        if (err.HasValue ()) {
            return err;
        }
    } else {
        // u.symbol shares its storage with u.text: when the defaults are a Text label, every u.symbol
        // field (libInd, but also its pens, line type, surface and fill indices) holds bytes of the
        // text settings, which may by chance be valid indices of something unrelated. Without a
        // libraryPartName there is no symbol to place, so that is refused; with one, the symbol starts
        // from the Object tool's settings (an API_ObjectType, as u.symbol is: "an object or a lamp, or a
        // symbol label" in its DevKit comment) at the part's own size, never from those bytes (#3690).
        if (defaultLabelClass != APILblClass_Symbol) {
            if (!hasLibraryPartName) {
                GS::UniString favoriteName;
                const bool fromFavorite = parameters.Get ("favoriteName", favoriteName) && !favoriteName.IsEmpty ();
                return CreateErrorResponse (APIERR_BADPARS, GS::UniString ("A Symbol label needs a library part, but the ") + (fromFavorite ? "favorite '" + favoriteName + "'" : GS::UniString ("Label tool default")) + " is a Text label: give libraryPartName, or apply a Symbol label favorite (favoriteName).");
            }
            API_Element objectDefaults = {};
#ifdef ServerMainVers_2600
            objectDefaults.header.type = API_ObjectID;
#else
            objectDefaults.header.typeID = API_ObjectID;
#endif
            const GSErrCode defaultsErr = ACAPI_Element_GetDefaults (&objectDefaults, nullptr);
            if (defaultsErr != NoError) {
                return CreateErrorResponse (defaultsErr, "Failed to read the Object tool settings a Symbol label's symbol starts from when the Label tool default is a Text label.");
            }
            const API_Elem_Head labelHead = element.label.u.head;
            element.label.u.symbol = objectDefaults.object;
            element.label.u.head = labelHead;
            element.label.u.symbol.reflected = false;
            element.label.u.symbol.useXYFixSize = false;
            element.label.u.symbol.xRatio = 1.0;
            element.label.u.symbol.yRatio = 1.0;
            element.label.u.symbol.angle = 0.0;
            element.label.u.symbol.level = 0.0;
            element.label.u.symbol.offset = {};
            element.label.u.symbol.fixPoint = 0;
            element.label.u.symbol.fixedAngle = 0;
        }

        const GS::ObjectState* symbolStyleOS = parameters.Get ("symbolStyle");
        if (symbolStyleOS != nullptr) {
            auto symbolStyleErr = TextLabelDetails::ApplyLabelSymbolStyleSettableDetails (*symbolStyleOS, element.label, nullptr);
            if (symbolStyleErr.HasValue ()) {
                return symbolStyleErr;
            }
        }

        if (hasLibraryPartName) {
            // The named part replaces the one of the defaults, with its own parameter list: the
            // defaults' list belongs to their part. Only label library parts are searched.
            API_LibPart libPart = {};
            libPart.typeID = APILib_LabelID;
            const USize maxNameLength = sizeof (libPart.docu_UName) / sizeof (libPart.docu_UName[0]) - 1;
            GS::ucscpy (libPart.docu_UName, libraryPartName.ToUStr (0, GS::Min (libraryPartName.GetLength (), maxNameLength)).Get ());
            GSErrCode err = ACAPI_LibraryPart_Search (&libPart, false, true);
            delete libPart.location;
            if (err != NoError) {
                return CreateErrorResponse (err, "Failed to resolve 'libraryPartName': no label library part with the name '" + libraryPartName + "' in the loaded libraries.");
            }
            double a = 0.0;
            double b = 0.0;
            Int32 addParNum = 0;
            API_AddParType** addPars = nullptr;
            err = ACAPI_LibraryPart_GetParams (libPart.index, &a, &b, &addParNum, &addPars);
            if (err != NoError || addPars == nullptr) {
                if (addPars != nullptr) {
                    ACAPI_DisposeAddParHdl (&addPars);
                }
                return CreateErrorResponse (err != NoError ? err : APIERR_BADINDEX, "Failed to read the parameters of the 'libraryPartName' library part.");
            }
            if (memo.params != nullptr) {
                ACAPI_DisposeAddParHdl (&memo.params);
            }
            memo.params = addPars;
            element.label.u.symbol.libInd = libPart.index;
        }

        // A Symbol label is a library part instance, so ACAPI_Element_Create needs the library
        // part's parameter list in memo.params. The Label tool defaults (or the favorite applied
        // to them) normally carry it - for Flexi_Zone_Label all 140 parameters, checked on AC29
        // (#742) - and those values are kept. Only defaults that carry none get the library
        // part's own list, the way Window/Door markers (PrepareWindowOrDoorDefaults) and
        // interior elevation markers get theirs.
        const GSSize paramNum = memo.params != nullptr ? BMGetHandleSize ((GSHandle) memo.params) / sizeof (API_AddParType) : 0;
        if (paramNum == 0) {
            double a = 0.0;
            double b = 0.0;
            Int32 addParNum = 0;
            API_AddParType** libPartPars = nullptr;
            const GSErrCode paramsErr = ACAPI_LibraryPart_GetParams (element.label.u.symbol.libInd, &a, &b, &addParNum, &libPartPars);
            if (paramsErr != NoError || libPartPars == nullptr) {
                if (libPartPars != nullptr) {
                    ACAPI_DisposeAddParHdl (&libPartPars);
                }
                return CreateErrorResponse (paramsErr != NoError ? paramsErr : APIERR_BADINDEX, "Failed to read the parameters of the symbol label's library part. The Label tool defaults do not name a valid symbol library part - apply a Symbol label favorite (favoriteName) or set the Label tool to a symbol label first.");
            }
            if (memo.params != nullptr) {
                ACAPI_DisposeAddParHdl (&memo.params);
            }
            memo.params = libPartPars;
        }

        // Whichever list it is, it holds the Dictionary parameters with no value: see
        // RemoveDictionaryParameters for why the label is broken when they are passed on.
        RemoveDictionaryParameters (memo.params);
    }

    return {};
}

// The text anchor and angle given in style, written once more after the create: a new text label was
// reported to keep the anchor of the Label tool default instead (#2876), and Archicad (26, 29 and 30) creates a
// Text label at angle 0 whatever u.text.angle says, while a change keeps it (#3887). Written the way
// ModifyLabels writes them, without a memo, and only when the new label holds other values.
static GSErrCode KeepLabelTextAnchorAndAngle (const API_Guid& labelGuid, const GS::ObjectState& style, const API_TextType& wanted)
{
    API_Element element = {};
    element.header.guid = labelGuid;
    GSErrCode err = ACAPI_Element_Get (&element);
    if (err != NoError) {
        return err;
    }
    if (element.label.labelClass != APILblClass_Text) {
        return NoError;
    }

    API_Element mask = {};
    ACAPI_ELEMENT_MASK_CLEAR (mask);
    bool changed = false;
    if (style.Contains (GS::String ("anchor")) && element.label.u.text.anchor != wanted.anchor) {
        ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.text.anchor);
        element.label.u.text.anchor = wanted.anchor;
        changed = true;
    }
    if (style.Contains (GS::String ("angle")) && std::abs (element.label.u.text.angle - wanted.angle) > 1e-6) {
        ACAPI_ELEMENT_MASK_SET (mask, API_LabelType, u.text.angle);
        element.label.u.text.angle = wanted.angle;
        changed = true;
    }
    return changed ? ACAPI_Element_Change (&element, &mask, nullptr, 0, true) : NoError;
}

GSErrCode CreateLabelsCommand::AfterCreate (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const
{
    if (requestedElement.label.labelClass != APILblClass_Text) {
        // A symbolStyle field the create did not keep is written once more, with the mask of the
        // given fields, as ModifyLabels does; GetSettingsNotKept then reads the label back.
        const GS::ObjectState* symbolStyleOS = parameters.Get ("symbolStyle");
        if (symbolStyleOS == nullptr) {
            return NoError;
        }
        API_Element created = {};
        created.header.guid = newElementGuid;
        GSErrCode err = ACAPI_Element_Get (&created);
        if (err != NoError || TextLabelDetails::LabelSymbolStyleFieldsNotApplied (*symbolStyleOS, requestedElement.label, created.label).IsEmpty ()) {
            return err;
        }
        API_Element mask = {};
        ACAPI_ELEMENT_MASK_CLEAR (mask);
        API_Element again = created;
        if (TextLabelDetails::ApplyLabelSymbolStyleSettableDetails (*symbolStyleOS, again.label, &mask).HasValue ()) {
            return NoError;
        }
        // ACAPI_Element_Create left several of them (the section pens, reflected, level, fixPoint) as the
        // defaults had them while ACAPI_Element_Change keeps them; ChangeParameters
        // after it for what still reads back different.
        err = ACAPI_Element_Change (&again, &mask, nullptr, 0, true);
        if (err != NoError) {
            return err;
        }
        API_Element reread = {};
        reread.header.guid = newElementGuid;
        err = ACAPI_Element_Get (&reread);
        if (err != NoError || TextLabelDetails::LabelSymbolStyleFieldsNotApplied (*symbolStyleOS, requestedElement.label, reread.label).IsEmpty ()) {
            return err;
        }
        again.label.u.head = reread.label.u.head;
        return ACAPI_Element_ChangeParameters ({ newElementGuid }, &again, nullptr, &mask);
    }
    // The factors of the style, the favorite or the tool defaults: the create with the content memo leaves them at 1.
    GSErrCode err = TextLabelDetails::KeepTextFactors (newElementGuid, requestedElement.label.u.text.widthFactor, requestedElement.label.u.text.charSpaceFactor);
    if (err != NoError) {
        return err;
    }

    const GS::ObjectState* styleOS = parameters.Get ("style");
    if (styleOS != nullptr) {
        err = KeepLabelTextAnchorAndAngle (newElementGuid, *styleOS, requestedElement.label.u.text);
    }
    return err;
}

// The style fields of a new Text label that Archicad did not keep (see TextLabelStyleFieldsNotKept):
// the label is deleted again and the item fails, naming them.
GS::UniString CreateLabelsCommand::GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const
{
    if (requestedElement.label.labelClass != APILblClass_Text) {
        const GS::ObjectState* symbolStyleOS = parameters.Get ("symbolStyle");
        if (symbolStyleOS == nullptr) {
            return {};
        }
        API_Element created = {};
        created.header.guid = newElementGuid;
        if (ACAPI_Element_Get (&created) != NoError) {
            return " symbolStyle (the new label could not be read back to check it).";
        }
        const GS::UniString notKept = TextLabelDetails::LabelSymbolStyleFieldsNotApplied (*symbolStyleOS, requestedElement.label, created.label);
        return notKept.IsEmpty () ? GS::UniString () : " symbolStyle " + notKept + ".";
    }
    const GS::ObjectState* styleOS = parameters.Get ("style");
    if (styleOS == nullptr) {
        return {};
    }
    API_Element element = {};
    element.header.guid = newElementGuid;
    if (ACAPI_Element_Get (&element) != NoError) {
        return " style (the new label could not be read back to check it).";
    }
    const GS::UniString notKept = TextLabelDetails::TextLabelStyleFieldsNotKept (*styleOS, requestedElement.label, element.label);
    if (notKept.IsEmpty ()) {
        return {};
    }
    return notKept + ". A Text label anchors its text on the side its leader line comes from (the label holds " +
        GS::UniString (AnchorToString (element.label.u.text.anchor)) + "), on the line of leaderLine.anchorPoint.";
}

// Archicad refuses a label with nothing but an error code: APIERR_BADINDEX in an empty project of an
// Archicad 30 German template (#3719) for a Text label without layerIndex, while the same label with
// a layerIndex was created. Without layerIndex the label is on the layer of the Label tool defaults
// (or the favorite), so the error says whether that layer exists, and names it.
GS::UniString CreateLabelsCommand::GetCreateFailureContext (const API_Element& requestedElement, const API_ElementMemo& /*memo*/, const GS::ObjectState& parameters) const
{
    const GS::UniString source = parameters.Contains ("layerIndex") ? GS::UniString (" The layer of layerIndex") : GS::UniString (" The layer of the Label tool defaults");
    const Int32 layerIndex = GetAttributeIndex (requestedElement.header.layer);
    GS::UniString layerName;
    API_Attribute layer = {};
    layer.header.typeID = API_LayerID;
    layer.header.index = requestedElement.header.layer;
    layer.header.uniStringNamePtr = &layerName;
    if (layerIndex <= 0 || ACAPI_Attribute_Get (&layer) != NoError) {
        return source + GS::UniString::Printf (" (index %d) is not a layer of the project: give an existing layerIndex.", static_cast<int> (layerIndex));
    }
    return source + " '" + layerName + GS::UniString::Printf ("' (index %d) exists.", static_cast<int> (layerIndex));
}

CreateTextsCommand::CreateTextsCommand () :
    CreateElementsCommandBase ("CreateTexts", API_TextID, "textsData")
{
}

GS::Optional<GS::UniString> CreateTextsCommand::GetInputParametersSchema () const
{
    return R"({
    "type": "object",
    "properties": {
        "textsData": {
            "type": "array",
            "description": "Array of data to create Texts.",
            "items": {
                "type": "object",
                "description": "The parameters of the new Text element.",
                "properties": {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of a favorite to base the new element on. Its settings are applied first, then the explicitly given fields override them."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new element (the ID field of the Settings dialog, shown in schedules and labels; the same string GetDetailsOfElements returns as id). When omitted the element gets the next automatic ID of its tool."
                    },
                    "coordinate": {
                        "$ref": "#/Coordinate3D",
                        "description": "The placement position of the text. The z value is used to determine the floor when floorIndex is omitted."
                    },
                    "text": {
                        "type": "string",
                        "description": "The text content. Newlines create multiple lines; Windows-style CRLF (and bare CR) line endings are normalized to LF. Ignored if 'runs' is also given."
                    },
                    "runs": {
                        "type": "array",
                        "description": "Multi-style text content: an array of styled runs, concatenated in order. Takes precedence over 'text' if both are given.",
                        "items": { "$ref": "#/TextRunDetails" },
                        "minItems": 1
                    },
                    "height": {
                        "type": "number",
                        "description": "The character height in millimeters. Optional; defaults to the Text tool default. Equivalent to style.height."
                    },
                    "pen": {
                        "type": "integer",
                        "description": "Optional pen attribute index. Equivalent to style.penIndex."
                    },
                    "angle": {
                        "type": "number",
                        "description": "Optional rotation angle in radians. Equivalent to style.angle."
                    },
                    "justification": {
                        "$ref": "#/Justification",
                        "description": "Optional; equivalent to style.justification."
                    },
                    "style": {
                        "$ref": "#/TextStyleSettableDetails",
                        "description": "height/pen/angle/justification above take precedence over the same fields here if both are given."
                    },
                    "width": {
                        "type": "number",
                        "minimum": 0.0, "not": {"enum": [0.0]},
                        "description": "Optional box width in mm (paper size, like height). Turns word wrap on: the text wraps within this width ('Wrap Text' in the Text settings, nonBreaking false). When omitted the text is auto-width (word wrap off) and grows with its content. Read back by GetDetailsOfElements with the same key (width), and as style.boxWidth with style.nonBreaking false."
                    },
                    "floorIndex": {
                        "type": "integer",
                        "description": "Optional floor index. If omitted, derived from the coordinate's z value."
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "layerIndex": {
                        "type": "integer",
                        "description": "Optional layer attribute index. If omitted, the Text tool default layer is used."
                    }
                },
                "additionalProperties": false,
                "required": [
                    "coordinate"
                ],
                "anyOf": [
                    { "required": ["text"] },
                    { "required": ["runs"] }
                ]
            }
        },
        "databaseId": {
            "$ref": "#/DatabaseId",
            "description": "Optional database to create the elements in, e.g. a worksheet, a detail or a layout (see GetDatabases, or the databaseId CreateWorksheets and CreateDetails return). The front window stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad 27 and later, and the front window is brought back. Without it the elements are created in the current database. If Archicad cannot switch to it, nothing is created and the call fails."
        }
    },
    "additionalProperties": false,
    "required": [
        "textsData"
    ]
})";
}

GS::Optional<GS::ObjectState> CreateTextsCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& memo, const Stories& stories, const GS::ObjectState& parameters) const
{
    const GS::ObjectState* coordinateOS = parameters.Get ("coordinate");
    if (coordinateOS == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "Missing 'coordinate' parameter");
    }
    API_Coord3D apiCoordinate = Get3DCoordinateFromObjectState (*coordinateOS);

    short floorIndex = 0;
    if (parameters.Get ("floorIndex", floorIndex)) {
        element.header.floorInd = floorIndex;
    } else {
        const auto floorIndexAndOffset = GetFloorIndexAndOffset (apiCoordinate.z, stories);
        element.header.floorInd = floorIndexAndOffset.first;
    }

    Int32 layerIndex = 0;
    if (parameters.Get ("layerIndex", layerIndex) && layerIndex > 0) {
        element.header.layer = ACAPI_CreateAttributeIndex (layerIndex);
    }

    element.text.loc.x = apiCoordinate.x;
    element.text.loc.y = apiCoordinate.y;

    const GS::ObjectState* styleOS = parameters.Get ("style");
    if (styleOS != nullptr) {
        auto styleErr = TextLabelDetails::ApplyTextStyleSettableDetails (*styleOS, element.text, nullptr, false);
        if (styleErr.HasValue ()) {
            return styleErr;
        }
    }

    // Top-level height/pen/angle/justification take precedence over 'style' for backward
    // compatibility with the original CreateTexts shape.
    parameters.Get ("height", element.text.size);
    parameters.Get ("pen", element.text.pen);
    parameters.Get ("angle", element.text.angle);
    GS::UniString justification;
    if (parameters.Get ("justification", justification)) {
        element.text.just = ParseJustificationString (justification);
    }

    // Checked before the create; AfterCreate applies it to the new text.
    double width = 0.0;
    if (parameters.Get ("width", width) && width <= 0.0) {
        return CreateErrorResponse (APIERR_BADPARS, "width must be greater than 0 (the box width of the wrapped text in mm). Omit it for an auto-width text.");
    }

    auto err = TextLabelDetails::ApplyTextContent (memo, element.text, parameters);
    if (err.HasValue ()) {
        return err;
    }

    return {};
}

GSErrCode CreateTextsCommand::AfterCreate (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const
{
    // See CreateLabelsCommand::AfterCreate.
    GSErrCode err = TextLabelDetails::KeepTextFactors (newElementGuid, requestedElement.text.widthFactor, requestedElement.text.charSpaceFactor);
    double width = 0.0;
    if (err == NoError && parameters.Get ("width", width)) {
        // The text is created auto-width, as without a width (see ApplyTextContent); word wrap
        // is turned on afterwards, the same way ModifyTexts does it for a width alone.
        err = TextLabelDetails::SetTextWrapWidth (newElementGuid, width);
    }
    return err;
}

const char* DimensionOriginToString (API_DimOriginID origin)
{
    switch (origin) {
        case APIDimOrigin_RefLevel1:    return "ReferenceLevel1";
        case APIDimOrigin_RefLevel2:    return "ReferenceLevel2";
        case APIDimOrigin_StoredOrigin: return "StoredOrigin";
        case APIDimOrigin_Altitude:     return "Altitude";
        case APIDimOrigin_ProjectZero:
        default:                        return "ProjectZero";
    }
}

bool ParseDimensionOriginString (const GS::UniString& origin, API_DimOriginID& result)
{
    if (origin == "ProjectZero") {
        result = APIDimOrigin_ProjectZero;
    } else if (origin == "ReferenceLevel1") {
        result = APIDimOrigin_RefLevel1;
    } else if (origin == "ReferenceLevel2") {
        result = APIDimOrigin_RefLevel2;
    } else if (origin == "StoredOrigin") {
        result = APIDimOrigin_StoredOrigin;
    } else if (origin == "Altitude") {
        result = APIDimOrigin_Altitude;
    } else {
        return false;
    }
    return true;
}

// The settings of a Level Dimension that CreateLevelDimensions and ModifyLevelDimensions both take,
// written by ApplyLevelDimensionSettings (#2220).
static const char* LevelDimensionSettingsSchemaProperties = R"(
                    "pen": {
                        "type": "integer",
                        "minimum": 1,
                        "maximum": 255,
                        "description": "Pen index of the marker. Optional parameter."
                    },
                    "textHeight": {
                        "type": "number",
                        "minimum": 0, "not": {"enum": [0]},
                        "description": "Height of the dimension text in millimeters (paper size), applied to both texts of the marker. Optional parameter."
                    },
                    "textPen": {
                        "type": "integer",
                        "minimum": 1,
                        "maximum": 255,
                        "description": "Pen index of the dimension text, applied to both texts of the marker. Optional parameter."
                    },
                    "dimForm": {
                        "type": "integer",
                        "minimum": 0,
                        "maximum": 19,
                        "description": "Marker type of the Level Dimension tool, 0-19 as Archicad stores it (read it back with GetDetailsOfElements from an existing level dimension or one placed with a favorite). Optional parameter."
                    },
                    "needPlus": {
                        "type": "boolean",
                        "description": "Show a plus sign for positive values. Optional parameter."
                    },
                    "markerSize": {
                        "type": "number",
                        "minimum": 0, "not": {"enum": [0]},
                        "description": "Size of the marker in millimeters (paper size). Optional parameter."
                    },
                    "angle": {
                        "type": "number",
                        "description": "Rotation angle of the marker in radians. Optional parameter."
                    },
                    "origin": {
                        "$ref": "#/DimensionOrigin",
                        "description": "The origin the level is measured from. Optional parameter."
                    },
                    "fontName": {
                        "type": "string",
                        "description": "Font of the dimension text (Text Style of the Level Dimension settings), applied to both texts of the marker: the name of a Font attribute, as GetDetailsOfElements reports it in fontName, e.g. 'Arial'. The command fails when no loaded font has the name. Takes precedence over fontIndex if both are given. Optional parameter."
                    },
                    "fontIndex": {
                        "type": "integer",
                        "description": "Font of the dimension text given by its Font attribute index, applied to both texts of the marker. Optional parameter."
                    },
                    "bold": {
                        "type": "boolean",
                        "description": "Bold dimension text. Optional parameter, the other styles are kept."
                    },
                    "italic": {
                        "type": "boolean",
                        "description": "Italic dimension text. Optional parameter, the other styles are kept."
                    },
                    "underline": {
                        "type": "boolean",
                        "description": "Underlined dimension text. Optional parameter, the other styles are kept."
                    },
                    "hideWithBaseElem": {
                        "type": "boolean",
                        "description": "Hide the dimension together with its associated element (the 'Hide with associated element' setting). Available from Archicad 29; on earlier versions the command fails when it is given. Optional parameter."
                    },
                    "textContent": {
                        "$ref": "#/LevelDimensionTextContent",
                        "description": "Optional. Giving customText alone also switches to Custom."
                    },
                    "customText": {
                        "type": "string",
                        "description": "The custom content of the dimension text, own text and Autotext keys, e.g. 'FBOK <MEASUREDVALUE>'. Write the Autotext keys as GetDetailsOfElements returns them in customText for a level dimension set up in Archicad with the wanted Autotext (they are read with the autotext flag off). Sets textContent to 'Custom'; fails together with textContent 'Measured'. Optional parameter."
                    },
                    "secondTextContent": {
                        "$ref": "#/LevelDimensionTextContent",
                        "description": "Content of the second text, shown by the marker types with two texts: 'Measured' or 'Custom' (secondCustomText). Optional parameter; giving secondCustomText alone also switches to 'Custom'."
                    },
                    "secondCustomText": {
                        "type": "string",
                        "description": "The custom content of the second text, own text and Autotext keys as for customText. Sets secondTextContent to 'Custom'; fails together with secondTextContent 'Measured'. Optional parameter."
                    },
                    "textBox": {
                        "$ref": "#/DimensionNote",
                        "description": "The text box of the dimension text: its angle, background and frame (textAngle, opaque, frame, backgroundPen, framePen). Only the fields given change. A level dimension text has no leader line and no multiline alignment, so any other DimensionNote field is refused (#3059). The level dimension is read back, and an item fails, naming the field, when Archicad did not keep one. Optional parameter."
                    },
                    "secondTextBox": {
                        "$ref": "#/DimensionNote",
                        "description": "The text box of the second text, shown by the marker types with two texts, with the fields textBox takes. Optional parameter."
                    })";

GS::UniString LevelDimensionContentTypeToString (API_NoteContentType contentType)
{
    return contentType == API_NoteContent_Custom ? "Custom" : "Measured";
}

// Applies textContent/customText (or the second text's keys) to one note. The custom text is
// passed through contentUStr, as the DevKit's Element_Test does in Do_LevelDimension_Edit.
static GS::Optional<GS::ObjectState> ApplyLevelDimensionNoteContent (
    const GS::ObjectState& parameters,
    const char* contentTypeKey,
    const char* customTextKey,
    API_NoteType& note,
    GS::UniString& textStorage,
    bool& contentTypeChanged,
    bool& textChanged)
{
    contentTypeChanged = false;
    textChanged = false;

    const GS::UniString contentTypeName (contentTypeKey);
    const GS::UniString customTextName (customTextKey);

    GS::UniString contentTypeStr;
    const bool hasContentType = parameters.Get (contentTypeKey, contentTypeStr);
    const bool isMeasured = hasContentType && contentTypeStr == "Measured";
    const bool isCustom = hasContentType && contentTypeStr == "Custom";
    if (hasContentType && !isMeasured && !isCustom) {
        return CreateErrorResponse (APIERR_BADPARS, "'" + contentTypeName + "' must be 'Measured' or 'Custom', not '" + contentTypeStr + "'.");
    }
    const bool hasCustomText = parameters.Get (customTextKey, textStorage);
    if (hasCustomText && isMeasured) {
        return CreateErrorResponse (APIERR_BADPARS, "'" + customTextName + "' cannot be given with '" + contentTypeName + "' 'Measured'.");
    }

    if (hasContentType || hasCustomText) {
        note.contentType = (hasCustomText || isCustom) ? API_NoteContent_Custom : API_NoteContent_Measured;
        contentTypeChanged = true;
    }
    if (hasCustomText) {
        note.contentUStr = &textStorage;
        textChanged = true;
    }
    return {};
}

// The text box of a dimension text (#/DimensionNote), defined with the angle dimension commands below.
static GS::ObjectState CreateDimensionTextBoxObjectState (const API_NoteType& note);
GS::Optional<GS::ObjectState> ApplyDimensionNote (const GS::ObjectState& noteOS, const GS::UniString& path, API_NoteType& note, API_NoteType* noteMask);
GS::UniString GetDimensionNoteNotKept (const GS::ObjectState& noteOS, const API_NoteType& wanted, const API_NoteType& got, const GS::UniString& path);

// The #/DimensionNote fields the #/DimensionNote of a level dimension text does not take (#3133):
// the alignment of a multiline text and the leader line, which the DevKit gives only to angle
// dimensions, floor plan dimensions and hatches (API_NoteType) and Archicad refuses on level
// dimensions (#3059). A level dimension text takes textAngle, opaque, frame, backgroundPen and framePen.
static const char* const LevelDimensionTextBoxRefusedKeys[] = {
    "layerId", "justification", "anchorRow", "anchorPoint", "useLeaderLine", "anchorAtTextEnd", "leaderPen", "leaderLineTypeId",
    "leaderShape", "arrowType", "arrowVisible", "arrowPen", "arrowSize"
};

// Writes the text box given under key (textBox for the main text, note1; secondTextBox for the
// second text, note2) to note, and marks it in noteMask when it is not nullptr.
static GS::Optional<GS::ObjectState> ApplyLevelDimensionTextBox (const GS::ObjectState& parameters, const char* key, API_NoteType& note, API_NoteType* noteMask)
{
    const GS::ObjectState* textBox = parameters.Get (key);
    if (textBox == nullptr) {
        return {};
    }
    for (const char* refusedKey : LevelDimensionTextBoxRefusedKeys) {
        if (textBox->Contains (refusedKey)) {
            return CreateErrorResponse (APIERR_BADPARS, GS::UniString ("'") + key + "." + refusedKey +
                "' cannot be set on a level dimension: its texts take only textAngle, opaque, frame, backgroundPen and framePen (no leader line, #3059).");
        }
    }
    return ApplyDimensionNote (*textBox, key, note, noteMask);
}

void AddLevelDimensionTextBoxDetails (const API_LevelDimensionType& levelDimension, GS::ObjectState& details)
{
    details.Add ("textBox", CreateDimensionTextBoxObjectState (levelDimension.note1));
    details.Add ("secondTextBox", CreateDimensionTextBoxObjectState (levelDimension.note2));
}

// Names (each with a leading space) the fields of textBox and secondTextBox in parameters that
// Archicad did not keep: got is the level dimension read back, wanted the one written.
static GS::UniString GetLevelDimensionTextBoxesNotKept (const GS::ObjectState& parameters, const API_LevelDimensionType& wanted, const API_LevelDimensionType& got)
{
    GS::UniString notKept;
    const GS::ObjectState* textBox = parameters.Get ("textBox");
    if (textBox != nullptr) {
        notKept += GetDimensionNoteNotKept (*textBox, wanted.note1, got.note1, "textBox");
    }
    const GS::ObjectState* secondTextBox = parameters.Get ("secondTextBox");
    if (secondTextBox != nullptr) {
        notKept += GetDimensionNoteNotKept (*secondTextBox, wanted.note2, got.note2, "secondTextBox");
    }
    return notKept;
}

GS::Optional<GS::ObjectState> ApplyLevelDimensionSettings (const GS::ObjectState& parameters, API_Element& element, API_Element* mask, LevelDimensionTexts& texts)
{
    Int32 pen = 0;
    if (parameters.Get ("pen", pen)) {
        if (pen < 1 || pen > 255) {
            return CreateErrorResponse (APIERR_BADPARS, "'pen' must be between 1 and 255");
        }
        element.levelDimension.pen = static_cast<short> (pen);
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, pen);
        }
    }

    double textHeight = 0.0;
    if (parameters.Get ("textHeight", textHeight)) {
        if (textHeight <= 0.0) {
            return CreateErrorResponse (APIERR_BADPARS, "'textHeight' must be greater than 0");
        }
        element.levelDimension.note1.noteSize = textHeight;
        element.levelDimension.note2.noteSize = textHeight;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, note1.noteSize);
            ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, note2.noteSize);
        }
    }

    Int32 textPen = 0;
    if (parameters.Get ("textPen", textPen)) {
        if (textPen < 1 || textPen > 255) {
            return CreateErrorResponse (APIERR_BADPARS, "'textPen' must be between 1 and 255");
        }
        element.levelDimension.note1.notePen = static_cast<short> (textPen);
        element.levelDimension.note2.notePen = static_cast<short> (textPen);
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, note1.notePen);
            ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, note2.notePen);
        }
    }

    Int32 dimForm = 0;
    if (parameters.Get ("dimForm", dimForm)) {
        // Archicad 29 knows the marker types 0-19 and silently replaces any other value by 0.
        if (dimForm < 0 || dimForm > 19) {
            return CreateErrorResponse (APIERR_BADPARS, "'dimForm' must be between 0 and 19");
        }
        element.levelDimension.dimForm = static_cast<short> (dimForm);
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, dimForm);
        }
    }

    if (parameters.Get ("needPlus", element.levelDimension.needPlus) && mask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, needPlus);
    }

    double markerSize = 0.0;
    if (parameters.Get ("markerSize", markerSize)) {
        if (markerSize <= 0.0) {
            return CreateErrorResponse (APIERR_BADPARS, "'markerSize' must be greater than 0");
        }
        element.levelDimension.markerSize = markerSize;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, markerSize);
        }
    }

    if (parameters.Get ("angle", element.levelDimension.angle) && mask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, angle);
    }

    GS::UniString originStr;
    if (parameters.Get ("origin", originStr)) {
        // The schema can't reject an unknown value behind "$ref": "#/DimensionOrigin".
        API_DimOriginID origin = APIDimOrigin_ProjectZero;
        if (!ParseDimensionOriginString (originStr, origin)) {
            return CreateErrorResponse (APIERR_BADPARS, "Unknown 'origin' value: " + originStr);
        }
        element.levelDimension.origin = origin;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, origin);
        }
    }

    // The Text Style of the settings dialog: one font and style for both texts of the marker,
    // as textHeight and textPen (#2656).
    GS::Optional<short> fontIndex;
    const auto fontErr = TextLabelDetails::GetFontIndexFromDetails (parameters, fontIndex);
    if (fontErr.HasValue ()) {
        return fontErr;
    }
    if (fontIndex.HasValue ()) {
        element.levelDimension.note1.noteFont = *fontIndex;
        element.levelDimension.note2.noteFont = *fontIndex;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, note1.noteFont);
            ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, note2.noteFont);
        }
    }

    const unsigned short faceBits = element.levelDimension.note1.faceBits;
    bool bold = (faceBits & APIFace_Bold) != 0;
    bool italic = (faceBits & APIFace_Italic) != 0;
    bool underline = (faceBits & APIFace_Underline) != 0;
    bool faceChanged = false;
    faceChanged |= parameters.Get ("bold", bold);
    faceChanged |= parameters.Get ("italic", italic);
    faceChanged |= parameters.Get ("underline", underline);
    if (faceChanged) {
        // Only the three styles of the dialog are set; any other bit Archicad keeps there stays.
        const unsigned short styleBits = static_cast<unsigned short> (APIFace_Bold | APIFace_Italic | APIFace_Underline);
        const unsigned short newBits = static_cast<unsigned short> ((bold ? APIFace_Bold : 0) | (italic ? APIFace_Italic : 0) | (underline ? APIFace_Underline : 0));
        element.levelDimension.note1.faceBits = static_cast<unsigned short> ((element.levelDimension.note1.faceBits & ~styleBits) | newBits);
        element.levelDimension.note2.faceBits = static_cast<unsigned short> ((element.levelDimension.note2.faceBits & ~styleBits) | newBits);
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, note1.faceBits);
            ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, note2.faceBits);
        }
    }

    if (parameters.Contains ("hideWithBaseElem")) {
#ifdef ServerMainVers_2900
        parameters.Get ("hideWithBaseElem", element.levelDimension.hideWithBaseElem);
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, hideWithBaseElem);
        }
#else
        // The Level Dimension of the Archicad 25-28 API has no hideWithBaseElem field.
        return CreateErrorResponse (APIERR_NOTSUPPORTED, "'hideWithBaseElem' of a level dimension is available from Archicad 29.");
#endif
    }

    // The Text content of the settings dialog, for the main and the second text (#2656).
    bool contentTypeChanged = false;
    bool textChanged = false;
    auto contentErr = ApplyLevelDimensionNoteContent (parameters, "textContent", "customText", element.levelDimension.note1, texts.text1, contentTypeChanged, textChanged);
    if (contentErr.HasValue ()) {
        return contentErr;
    }
    if (mask != nullptr && contentTypeChanged) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, note1.contentType);
    }
    if (mask != nullptr && textChanged) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, note1.content);
        ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, note1.contentUStr);
    }

    contentErr = ApplyLevelDimensionNoteContent (parameters, "secondTextContent", "secondCustomText", element.levelDimension.note2, texts.text2, contentTypeChanged, textChanged);
    if (contentErr.HasValue ()) {
        return contentErr;
    }
    if (mask != nullptr && contentTypeChanged) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, note2.contentType);
    }
    if (mask != nullptr && textChanged) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, note2.content);
        ACAPI_ELEMENT_MASK_SET (*mask, API_LevelDimensionType, note2.contentUStr);
    }

    // The text box (angle, background and frame) of each text (#3133).
    auto textBoxErr = ApplyLevelDimensionTextBox (parameters, "textBox", element.levelDimension.note1, mask != nullptr ? &mask->levelDimension.note1 : nullptr);
    if (textBoxErr.HasValue ()) {
        return textBoxErr;
    }
    textBoxErr = ApplyLevelDimensionTextBox (parameters, "secondTextBox", element.levelDimension.note2, mask != nullptr ? &mask->levelDimension.note2 : nullptr);
    if (textBoxErr.HasValue ()) {
        return textBoxErr;
    }

    return {};
}

// The note's content: the string Archicad filled through contentUStr when it did, else its char
// content (at most 64 bytes, not always terminated).
static GS::UniString GetLevelDimensionNoteContent (const API_NoteType& note, const GS::UniString& ownString)
{
    if (note.contentUStr == &ownString && !ownString.IsEmpty ()) {
        return ownString;
    }
    if (note.contentUStr != nullptr && note.contentUStr != &ownString) {
        return *note.contentUStr;
    }
    USize length = 0;
    while (length < sizeof (note.content) && note.content[length] != '\0') {
        ++length;
    }
    return GS::UniString (note.content, length, CC_UTF8);
}

LevelDimensionTexts GetLevelDimensionTexts (const API_Element& element)
{
    LevelDimensionTexts texts;
    texts.text1 = GetLevelDimensionNoteContent (element.levelDimension.note1, texts.text1);
    texts.text2 = GetLevelDimensionNoteContent (element.levelDimension.note2, texts.text2);

    // Read again with the autotext flag off, in which an autotext reads as its key (as
    // GetRawTextContent does for texts), asking for the content as UniString through contentUStr.
    bool savedAutoTextFlag = false;
    if (ACAPI_AutoText_GetAutoTextFlag (&savedAutoTextFlag) != NoError) {
        return texts;
    }
    if (savedAutoTextFlag) {
        bool keysAutoTextFlag = false;
        if (ACAPI_AutoText_ChangeAutoTextFlag (&keysAutoTextFlag) != NoError) {
            return texts;
        }
    }
    const GS::OnExit flagGuard ([&savedAutoTextFlag] () {
        if (savedAutoTextFlag) {
            ACAPI_AutoText_ChangeAutoTextFlag (&savedAutoTextFlag);
        }
    });

    GS::UniString content1;
    GS::UniString content2;
    API_Element reread = {};
    reread.header.guid = element.header.guid;
    reread.levelDimension.note1.contentUStr = &content1;
    reread.levelDimension.note2.contentUStr = &content2;
    if (ACAPI_Element_Get (&reread) != NoError) {
        return texts;
    }
    texts.text1 = GetLevelDimensionNoteContent (reread.levelDimension.note1, content1);
    texts.text2 = GetLevelDimensionNoteContent (reread.levelDimension.note2, content2);
    return texts;
}

CreateLevelDimensionsCommand::CreateLevelDimensionsCommand () :
    CreateElementsCommandBase ("CreateLevelDimensions", API_LevelDimensionID, "levelDimensionsData")
{
}

GS::Optional<GS::UniString> CreateLevelDimensionsCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
    "type": "object",
    "properties": {
        "levelDimensionsData": {
            "type": "array",
            "description": "Array of data to create Level Dimensions (the Level Dimension tool). They are created in the current database (the floor plan, or the worksheet or detail whose window is active; from the 3D window on the floor plan), or in the one given by databaseId. Archicad has no Level Dimensions in sections, elevations, interior elevations, 3D Documents and layouts: with one of those current or given, nothing is created and the call fails.",
            "items": {
                "type": "object",
                "description": "The parameters of the new Level Dimension.",
                "properties": {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of a Level Dimension favorite to base the new element on. Its settings (marker, format, text style, layer, pen) are applied first, then the explicitly given fields override them."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new element (the ID field of the Settings dialog, shown in schedules and labels; the same string GetDetailsOfElements returns as id). When omitted the element gets the next automatic ID of its tool."
                    },
                    "position": {
                        "$ref": "#/Coordinate2D",
                        "description": "The location of the marker on the floor plan. With a parentElementId it must lie on that element, the measured level is the parent's height at this point. Outside the parent's outline Archicad still creates the dimension, but without a height (GetDetailsOfElements reads a level of -110000000)."
                    },
                    "parentElementId": {
                        "$ref": "#/ElementId",
                        "description": "Optional element the level dimension is associated with (Mesh, Slab, Roof, Shell, Morph, Beam, Column, Wall, Object, Stair ...). The dimension then shows the element's height at the position and follows the element when it changes. Without it the dimension measures the floor level, or the given static level."
                    },
                    "level": {
                        "type": "number",
                        "description": "Optional fixed level value in meters (absolute, from the project zero). Only used without parentElementId; the dimension then shows this value instead of the floor level."
                    },
                    "floorIndex": {
                        "type": "integer",
                        "description": "The index of the floor to place the dimension on. Optional parameter, by default the floor of the parent element, otherwise the current floor is used."
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "layerIndex": {
                        "type": "integer",
                        "description": "Layer attribute index to place the dimension on. Optional parameter, by default the layer of the favorite or the Level Dimension tool default is used."
                    },)") + LevelDimensionSettingsSchemaProperties + R"(
                },
                "additionalProperties": false,
                "required": [
                    "position"
                ]
            }
        },
        "databaseId": {
            "$ref": "#/DatabaseId",
            "description": "Optional database to create the elements in: the floor plan, a worksheet or a detail (see GetDatabases, or the databaseId CreateWorksheets and CreateDetails return). The front window stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad 27 and later, and the front window is brought back. Without it the elements are created in the current database. If Archicad cannot switch to it, or it is a database without Level Dimensions (a section, an elevation, a 3D Document, a layout), nothing is created and the call fails."
        }
    },
    "additionalProperties": false,
    "required": [
        "levelDimensionsData"
    ]
})";
}

GS::Optional<GS::ObjectState> CreateLevelDimensionsCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& /*memo*/, const Stories&, const GS::ObjectState& parameters) const
{
    const GS::ObjectState* positionOS = parameters.Get ("position");
    if (positionOS == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "Missing 'position' parameter");
    }
    element.levelDimension.loc = Get2DCoordinateFromObjectState (*positionOS);

    // An associative level dimension refers to its parent by type and GUID; Archicad then
    // measures the parent's height at loc itself and keeps the value up to date (the same
    // way the Level Dimension tool does when clicked on a mesh or slab). Without a parent
    // the dimension refers to the floor (API_ZombieElemID), or holds a static level.
    const API_Guid parentGuid = GetGuidFromArrayItem ("parentElementId", parameters);
    if (parentGuid != APINULLGuid) {
        API_Elem_Head parentElemHead = {};
        parentElemHead.guid = parentGuid;
        if (ACAPI_Element_GetHeader (&parentElemHead) != NoError) {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid parent element GUID");
        }
#ifdef ServerMainVers_2600
        element.levelDimension.parentType = parentElemHead.type;
#else
        element.levelDimension.parentType = parentElemHead.typeID;
#endif
        element.levelDimension.parentGuid = parentGuid;
        element.levelDimension.staticLevel = false;
        element.header.floorInd = parentElemHead.floorInd;
    } else {
        element.levelDimension.parentType = API_ZombieElemID;
        element.levelDimension.parentGuid = APINULLGuid;
        double level = 0.0;
        if (parameters.Get ("level", level)) {
            element.levelDimension.staticLevel = true;
            element.levelDimension.level = level;
        }
    }

    Int32 floorIndex = 0;
    if (parameters.Get ("floorIndex", floorIndex)) {
        element.header.floorInd = static_cast<short> (floorIndex);
    }

    Int32 layerIndex = 0;
    if (parameters.Get ("layerIndex", layerIndex) && layerIndex > 0) {
        element.header.layer = ACAPI_CreateAttributeIndex (layerIndex);
    }

    // ACAPI_Element_Create reads the custom texts after this returns, so they are kept in the command.
    customTexts = {};
    return ApplyLevelDimensionSettings (parameters, element, nullptr, customTexts);
}

// The new level dimension is read back, so a text box setting Archicad did not keep fails the item
// (#3133).
GS::UniString CreateLevelDimensionsCommand::GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const
{
    if (!parameters.Contains ("textBox") && !parameters.Contains ("secondTextBox")) {
        return {};
    }
    API_Element created = {};
    created.header.guid = newElementGuid;
    if (ACAPI_Element_Get (&created) != NoError) {
        return " (the new level dimension could not be read back)";
    }
    return GetLevelDimensionTextBoxesNotKept (parameters, requestedElement.levelDimension, created.levelDimension);
}

// The Level Dimension tool works in the floor plan, worksheets and details only (Archicad Help). In a
// section or a 3D Document Archicad created the dimension on the floor plan and answered success
// (#3250), so those databases are refused. From the 3D window it is created on the floor plan, as
// the other model elements are.
GS::UniString CreateLevelDimensionsCommand::GetDatabaseRefusal (const API_DatabaseInfo& database) const
{
    switch (database.typeID) {
        case APIWind_FloorPlanID:
        case APIWind_3DModelID:
        case APIWind_WorksheetID:
        case APIWind_DetailID:
            return {};
        default:
            return "Level Dimensions can only be placed in the floor plan, a worksheet or a detail, not in the database given by databaseId or the active window (e.g. a section, an elevation, a 3D Document or a layout), so nothing was created. Give the databaseId of the floor plan, a worksheet or a detail (see GetDatabases), or activate one of them.";
    }
}

CreateAngleDimensionsCommand::CreateAngleDimensionsCommand () :
    CreateElementsCommandBase ("CreateAngleDimensions", API_AngleDimensionID, "angleDimensionsData")
{
}

// The settings of the Angle Dimension Settings that CreateAngleDimensions and ModifyAngleDimensions
// both take with the same keys and GetDetailsOfElements returns (#3133), written by
// ApplyAngleDimensionSettings.
static const char* AngleDimensionSettingsSchemaProperties = R"(
                    "textContent": {
                        "$ref": "#/LevelDimensionTextContent",
                        "description": "Content of the dimension text: 'Measured' (the measured angle) or 'Custom' (customText), as GetDetailsOfElements returns it (API note.contentType). Optional parameter; giving customText alone also switches to Custom."
                    },
                    "customText": {
                        "type": "string",
                        "description": "The custom content of the dimension text, own text and Autotext keys, e.g. 'ANGLE <MEASUREDVALUE>', written with the autotext flag off and read back. Cannot be given with textContent 'Measured'. Optional parameter."
                    },
                    "onlyDimensionText": {
                        "type": "boolean",
                        "description": "Show only the dimension text, without the dimension arc and the witness lines (API onlyDimensionText). Optional parameter."
                    },
                    "textPosition": {
                        "$ref": "#/AngleDimensionTextPosition",
                        "description": "Where the dimension text is: above, in or below the dimension arc (API textPos). Optional parameter."
                    },
                    "textDirection": {
                        "$ref": "#/AngleDimensionTextDirection",
                        "description": "Optional."
                    },
                    "witnessForm": {
                        "$ref": "#/DimensionWitnessForm",
                        "description": "The witness line form: none, small, large (witnessValue is their length) or fixed gap (witnessValue is the gap) (API witnessForm). Optional parameter."
                    },
                    "witnessValue": {
                        "type": "number",
                        "minimum": 0,
                        "description": "The gap (witnessForm Fix) or the length (witnessForm Large) of the witness lines, as GetDetailsOfElements returns it (API witnessVal). Optional parameter."
                    },
                    "marker": {
                        "$ref": "#/DimensionMarker",
                        "description": "The marker at the ends of the dimension arc. Only the fields given change. Optional parameter."
                    },
                    "textBox": {
                        "$ref": "#/DimensionNote",
                        "description": "The text box of the dimension text: angle, background, frame, alignment and the leader line style. Only the fields given change. useLeaderLine gives the text a leader line; anchorAtTextEnd takes effect only on a text with one (API_NoteType useLeaderLine): on Archicad 28 and 30 an angle dimension text without a leader line kept no anchorAtTextEnd (#3852). The dimension is read back, and a field Archicad did not keep fails the item, naming it. Optional parameter."
                    })";

GS::Optional<GS::UniString> CreateAngleDimensionsCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
    "type": "object",
    "properties": {
        "angleDimensionsData": {
            "type": "array",
            "description": "Array of data to create Angle Dimensions (the Angle Dimension tool). They are created in the current database (the floor plan, or the section, elevation, interior elevation, worksheet or detail whose window is active), or in the one given by databaseId.",
            "items": {
                "type": "object",
                "description": "The parameters of the new Angle Dimension: the angle between two lines, each given by two points. The dimension is static: it is not associated with the elements the points lie on.",
                "properties": {
                    "favoriteName": {
                        "type": "string",
                        "description": "Optional name of an Angle Dimension favorite to base the new element on. Its settings (layer, pens, markers, text style) are applied first, then the explicitly given fields override them."
                    },
                    "id": {
                        "type": "string",
                        "description": "Optional Element ID of the new element (the ID field of the Settings dialog, shown in schedules and labels; the same string GetDetailsOfElements returns as id). When omitted the element gets the next automatic ID of its tool."
                    },
                    "firstLine": {
                        "$ref": "#/AngleDimensionLine",
                        "description": "The first measured line."
                    },
                    "secondLine": {
                        "$ref": "#/AngleDimensionLine",
                        "description": "The second measured line. It must not be parallel to the first one."
                    },
                    "arcPosition": {
                        "$ref": "#/Coordinate2D",
                        "description": "A point the dimension arc passes through. Its distance from the intersection of the two lines is the radius of the arc, and the side it lies on chooses which of the angles between the lines is measured, as clicking the arc's position does with the Angle Dimension tool."
                    },
                    "smallArc": {
                        "type": "boolean",
                        "description": "Measure the smaller angle between the lines (inner dimension) rather than the larger one (outer dimension). Optional parameter, by default the favorite's or the tool default's setting."
                    },
                    "floorIndex": {
                        "type": "integer",
                        "description": "The index of the floor to place the dimension on, when it is created on the floor plan. Optional parameter, by default the current floor is used."
                    },
                    "drawIndex": {
                        "$ref": "#/NewElementDrawIndex"
                    },
                    "layerIndex": {
                        "type": "integer",
                        "description": "Layer attribute index to place the dimension on. Optional parameter, by default the layer of the favorite or the Angle Dimension tool default is used."
                    },
                    "pen": {
                        "type": "integer",
                        "minimum": 1,
                        "maximum": 255,
                        "description": "Pen index of the dimension and witness lines. Optional parameter."
                    },
                    "textHeight": {
                        "type": "number",
                        "minimum": 0, "not": {"enum": [0]},
                        "description": "Height of the dimension text in millimeters (paper size). Optional parameter."
                    },
                    "textPen": {
                        "type": "integer",
                        "minimum": 1,
                        "maximum": 255,
                        "description": "Pen index of the dimension text. Optional parameter."
                    },)") + AngleDimensionSettingsSchemaProperties + R"(
                },
                "additionalProperties": false,
                "required": [
                    "firstLine",
                    "secondLine",
                    "arcPosition"
                ]
            }
        },
        "databaseId": {
            "$ref": "#/DatabaseId",
            "description": "Optional database to create the elements in, e.g. a section, an elevation, a worksheet or a detail (see GetDatabases). The front window stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad 27 and later, and the front window is brought back. Without it the elements are created in the current database. If Archicad cannot switch to it, nothing is created and the call fails."
        }
    },
    "additionalProperties": false,
    "required": [
        "angleDimensionsData"
    ]
})";
}

static GS::Optional<GS::ObjectState> GetAngleDimensionLine (const GS::ObjectState& parameters, const char* name, API_Coord& beg, API_Coord& end)
{
    const GS::ObjectState* lineOS = parameters.Get (name);
    const GS::ObjectState* begOS = lineOS != nullptr ? lineOS->Get ("begCoordinate") : nullptr;
    const GS::ObjectState* endOS = lineOS != nullptr ? lineOS->Get ("endCoordinate") : nullptr;
    if (begOS == nullptr || endOS == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString ("Missing '") + name + "' with 'begCoordinate' and 'endCoordinate'.");
    }
    beg = Get2DCoordinateFromObjectState (*begOS);
    end = Get2DCoordinateFromObjectState (*endOS);
    if (std::hypot (end.x - beg.x, end.y - beg.y) < 1e-9) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString ("Zero-length '") + name + "': 'begCoordinate' and 'endCoordinate' are identical.");
    }
    return {};
}

// The keys of the 3D locations of the points of a #/AngleDimensionLine, in the order of the four
// reference points (API base[].loc3D): firstLine's two, then secondLine's.
static const char* const AngleDimensionLineKeys[] = { "firstLine", "secondLine" };
static const char* const AngleDimensionPoint3DKeys[] = { "begCoordinate3D", "endCoordinate3D" };

// The 3D locations of the points (begCoordinate3D, endCoordinate3D) are only read: Archicad refused
// to create a floor plan angle dimension with base[].loc3D set, even with z 0 and x and y those of
// the plan points (community test of #3686). An item that gives one is refused, naming it.
static GS::Optional<GS::ObjectState> RefuseAngleDimensionPoints3D (const GS::ObjectState& parameters)
{
    for (UInt32 line = 0; line < 2; ++line) {
        const GS::ObjectState* lineOS = parameters.Get (AngleDimensionLineKeys[line]);
        if (lineOS == nullptr) {
            continue;
        }
        for (UInt32 point = 0; point < 2; ++point) {
            if (lineOS->Contains (AngleDimensionPoint3DKeys[point])) {
                return CreateErrorResponse (APIERR_BADPARS, GS::UniString ("'") + AngleDimensionLineKeys[line] + "." + AngleDimensionPoint3DKeys[point] +
                    "' cannot be written: Archicad refuses to create an angle dimension with the 3D location of a point. Leave it out; GetDetailsOfElements returns it.");
            }
        }
    }
    return {};
}

// The two measured lines of an angle dimension as #/AngleDimensionLine returns them, with the
// 3D locations of their points. Used by GetDetailsOfElements (ElementCommands.cpp).
void AddAngleDimensionLinesDetails (const API_AngleDimensionType& angleDimension, GS::ObjectState& details)
{
    for (UInt32 line = 0; line < 2; ++line) {
        GS::ObjectState lineOS;
        lineOS.Add ("begCoordinate", Create2DCoordinateObjectState (angleDimension.base[line * 2].loc));
        lineOS.Add ("endCoordinate", Create2DCoordinateObjectState (angleDimension.base[line * 2 + 1].loc));
        lineOS.Add ("begCoordinate3D", Create3DCoordinateObjectState (angleDimension.base[line * 2].loc3D));
        lineOS.Add ("endCoordinate3D", Create3DCoordinateObjectState (angleDimension.base[line * 2 + 1].loc3D));
        details.Add (AngleDimensionLineKeys[line], lineOS);
    }
}

// Writes the two measured lines and the arc position of a static angle dimension, as
// Do_CreateStaticAngleDimension of the DevKit's Element_Test example creates it: the four
// reference points, the arc position and its center, the intersection of the two (infinite)
// lines, as the Angle Dimension tool puts it. Shared by CreateAngleDimensions and
// ModifyAngleDimensions. Returns the error response of a geometry that has no angle.
static GS::Optional<GS::ObjectState> SetAngleDimensionGeometry (API_Element& element, const API_Coord& a1, const API_Coord& a2, const API_Coord& b1, const API_Coord& b2, const API_Coord& arcPosition)
{
    const double d1x = a2.x - a1.x, d1y = a2.y - a1.y;
    const double d2x = b2.x - b1.x, d2y = b2.y - b1.y;
    const double cross = d1x * d2y - d1y * d2x;
    if (std::fabs (cross) < 1e-9 * std::hypot (d1x, d1y) * std::hypot (d2x, d2y)) {
        return CreateErrorResponse (APIERR_BADPARS, "'firstLine' and 'secondLine' are parallel, so they have no angle to dimension.");
    }
    const double t = ((b1.x - a1.x) * d2y - (b1.y - a1.y) * d2x) / cross;
    API_Coord origo = {};
    origo.x = a1.x + t * d1x;
    origo.y = a1.y + t * d1y;
    if (std::hypot (arcPosition.x - origo.x, arcPosition.y - origo.y) < 1e-9) {
        return CreateErrorResponse (APIERR_BADPARS, "'arcPosition' is the intersection of the two lines; it must be away from it, on the dimension arc.");
    }

    element.angleDimension.base[0].loc = a1;
    element.angleDimension.base[1].loc = a2;
    element.angleDimension.base[2].loc = b1;
    element.angleDimension.base[3].loc = b2;
    element.angleDimension.pos = arcPosition;
    element.angleDimension.origo = origo;
    return {};
}

// The names of the text positions (API_TextPosID) and text directions (API_DirID, of which the
// DevKit gives angle dimensions APIDir_Parallel, APIDir_Horizontal and APIDir_Perpendicular) of an
// angle dimension, as #/AngleDimensionTextPosition and textDirection name them.
static const char* AngleDimensionTextPositionToString (API_TextPosID textPos)
{
    switch (textPos) {
        case APIPos_In:    return "In";
        case APIPos_Below: return "Below";
        default:           return "Above";
    }
}

static bool ParseAngleDimensionTextPosition (const GS::UniString& name, API_TextPosID& result)
{
    const API_TextPosID positions[] = { APIPos_Above, APIPos_In, APIPos_Below };
    for (API_TextPosID position : positions) {
        if (name == AngleDimensionTextPositionToString (position)) {
            result = position;
            return true;
        }
    }
    return false;
}

static const char* AngleDimensionTextDirectionToString (API_DirID textWay)
{
    switch (textWay) {
        case APIDir_Parallel:      return "Parallel";
        case APIDir_Horizontal:    return "Horizontal";
        case APIDir_Perpendicular: return "Perpendicular";
        default:                   return "Unknown";
    }
}

static bool ParseAngleDimensionTextDirection (const GS::UniString& name, API_DirID& result)
{
    const API_DirID directions[] = { APIDir_Parallel, APIDir_Horizontal, APIDir_Perpendicular };
    for (API_DirID direction : directions) {
        if (name == AngleDimensionTextDirectionToString (direction)) {
            result = direction;
            return true;
        }
    }
    return false;
}

static bool ParseNoteJustification (const GS::UniString& name, API_JustID& result)
{
    const API_JustID justifications[] = { APIJust_Left, APIJust_Center, APIJust_Right, APIJust_Full };
    for (API_JustID just : justifications) {
        if (name == JustificationToString (just)) {
            result = just;
            return true;
        }
    }
    return false;
}

static bool ParseNoteAnchorPoint (const GS::UniString& name, API_LblAnchorID& result)
{
    const API_LblAnchorID anchors[] = { APILbl_MiddleAnchor, APILbl_TopAnchor, APILbl_BottomAnchor, APILbl_Underlined };
    for (API_LblAnchorID anchor : anchors) {
        if (name == LabelAnchorPointToString (anchor)) {
            result = anchor;
            return true;
        }
    }
    return false;
}

static bool ParseArrowTypeName (const GS::UniString& name, API_ArrowID& result)
{
    for (int i = 0; i < kArrowTypeCount; ++i) {
        if (name == kArrowTypeNames[i]) {
            result = static_cast<API_ArrowID> (i);
            return true;
        }
    }
    return false;
}

static bool GetNoteArrowVisible (const API_NoteType& note)
{
#ifdef ServerMainVers_2900
    return note.arrowData.arrowVisibility;
#else
    // As for a label's leader line (AddLabelLeaderLineDetails): the arrowhead sits at the
    // leader line's beginning.
    return note.arrowData.begArrow;
#endif
}

// A pen of a dimension text that the commands take only from 1 to 255. Archicad stores 0 for one
// that was never set (the frame pen of a level dimension's second text): it is left out, so the
// answer can be written back as it is (#4125).
static void AddDimensionNotePen (GS::ObjectState& os, const char* name, short pen)
{
    if (pen >= 1 && pen <= 255) {
        os.Add (name, static_cast<Int32> (pen));
    }
}

// The fields of a #/DimensionNote every dimension text has, also the texts of a level dimension:
// its angle, background and frame (LevelDimensionTextBoxKeys).
static GS::ObjectState CreateDimensionTextBoxObjectState (const API_NoteType& note)
{
    GS::ObjectState os;
    os.Add ("textAngle", note.noteAngle);
    os.Add ("opaque", note.opaque);
    os.Add ("frame", note.frame);
    os.Add ("backgroundPen", static_cast<Int32> (note.backgroundPen));
    AddDimensionNotePen (os, "framePen", note.framePen);
    return os;
}

// The text box of a dimension text as #/DimensionNote returns it, with all of its fields. Also used
// by the radial dimension commands (ExtendedElementCommands.cpp).
GS::ObjectState CreateDimensionNoteObjectState (const API_NoteType& note)
{
    GS::ObjectState os = CreateDimensionTextBoxObjectState (note);
    os.Add ("layerId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LayerID, note.noteLayer)));
    os.Add ("justification", JustificationToString (note.just));
    os.Add ("anchorRow", note.rowAnchor == 1 ? "Last" : "First");
    os.Add ("anchorPoint", LabelAnchorPointToString (note.anchorPoint));
    os.Add ("useLeaderLine", note.useLeaderLine);
    os.Add ("anchorAtTextEnd", note.anchorAtTextEnd);
    AddDimensionNotePen (os, "leaderPen", note.leaderPen);
    os.Add ("leaderLineTypeId", CreateGuidObjectState (GetAttributeGuidFromIndex (API_LinetypeID, note.leaderLineType)));
    os.Add ("leaderShape", LeaderShapeToString (note.leaderShape));
    os.Add ("arrowType", ArrowTypeToString (note.arrowData.arrowType));
    os.Add ("arrowVisible", GetNoteArrowVisible (note));
    AddDimensionNotePen (os, "arrowPen", note.arrowData.arrowPen);
    if (note.arrowData.arrowSize > 0.0) {
        os.Add ("arrowSize", note.arrowData.arrowSize);
    }
    return os;
}

static GS::Optional<GS::ObjectState> GetPenOfObjectState (const GS::ObjectState& os, const char* name, const GS::UniString& path, Int32 minimum, short& pen, bool& given)
{
    Int32 value = 0;
    given = os.Get (name, value);
    if (!given) {
        return {};
    }
    if (value < minimum || value > 255) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString ("'") + path + GS::UniString::Printf ("' must be between %d and 255.", minimum));
    }
    pen = static_cast<short> (value);
    return {};
}

// Writes the fields of a #/DimensionNote given in noteOS to note (a dimension's API_NoteType), and
// marks them in noteMask, the same note in the element mask, when it is not nullptr. path is the key
// of noteOS (textBox, secondTextBox), named in the error messages. The arrowhead is written as a
// whole, as ApplyLabelLeaderLineSettableDetails does: Archicad drops a change of one arrowData field
// unless all of them are masked. Returns the error response of an invalid value. Also used by the
// radial dimension commands (ExtendedElementCommands.cpp).
GS::Optional<GS::ObjectState> ApplyDimensionNote (const GS::ObjectState& noteOS, const GS::UniString& path, API_NoteType& note, API_NoteType* noteMask)
{
    if (noteOS.Get ("textAngle", note.noteAngle) && noteMask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, noteAngle);
    }
    if (noteOS.Get ("opaque", note.opaque) && noteMask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, opaque);
    }
    if (noteOS.Get ("frame", note.frame) && noteMask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, frame);
    }

    bool given = false;
    auto penError = GetPenOfObjectState (noteOS, "backgroundPen", path + ".backgroundPen", -1, note.backgroundPen, given);
    if (penError.HasValue ()) {
        return penError;
    }
    if (given && noteMask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, backgroundPen);
    }
    penError = GetPenOfObjectState (noteOS, "framePen", path + ".framePen", 1, note.framePen, given);
    if (penError.HasValue ()) {
        return penError;
    }
    if (given && noteMask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, framePen);
    }
    // The layer of the text (noteLayer) is written, and the caller reads it back: Archicad kept the
    // old one when an angle dimension was created or modified with another (community test of
    // #3686, AC27), so the item then fails naming layerId and the dimension is put back.
    const GS::ObjectState* layerIdOS = noteOS.Get ("layerId");
    if (layerIdOS != nullptr) {
        const API_AttributeIndex layer = GetAttributeIndexFromGuid (API_LayerID, GetGuidFromObjectState (*layerIdOS));
        if (layer == ACAPI_CreateAttributeIndex (-1)) {
            return CreateErrorResponse (APIERR_BADPARS, "'" + path + ".layerId' is not a layer of the project.");
        }
        note.noteLayer = layer;
        if (noteMask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, noteLayer);
        }
    }

    GS::UniString name;
    if (noteOS.Get ("justification", name)) {
        if (!ParseNoteJustification (name, note.just)) {
            return CreateErrorResponse (APIERR_BADPARS, "Unknown '" + path + ".justification' value: " + name);
        }
        if (noteMask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, just);
        }
    }
    if (noteOS.Get ("anchorRow", name)) {
        if (name == "First") {
            note.rowAnchor = 0;
        } else if (name == "Last") {
            note.rowAnchor = 1;
        } else {
            return CreateErrorResponse (APIERR_BADPARS, "Unknown '" + path + ".anchorRow' value: " + name);
        }
        if (noteMask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, rowAnchor);
        }
    }
    if (noteOS.Get ("anchorPoint", name)) {
        if (!ParseNoteAnchorPoint (name, note.anchorPoint)) {
            return CreateErrorResponse (APIERR_BADPARS, "Unknown '" + path + ".anchorPoint' value: " + name);
        }
        if (noteMask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, anchorPoint);
        }
    }
    if (noteOS.Get ("useLeaderLine", note.useLeaderLine) && noteMask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, useLeaderLine);
    }
    if (noteOS.Get ("anchorAtTextEnd", note.anchorAtTextEnd) && noteMask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, anchorAtTextEnd);
    }

    penError = GetPenOfObjectState (noteOS, "leaderPen", path + ".leaderPen", 1, note.leaderPen, given);
    if (penError.HasValue ()) {
        return penError;
    }
    if (given && noteMask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, leaderPen);
    }
    const GS::ObjectState* lineTypeId = noteOS.Get ("leaderLineTypeId");
    if (lineTypeId != nullptr) {
        if (!ResolveAttributeIndex (*lineTypeId, API_LinetypeID, note.leaderLineType)) {
            return CreateErrorResponse (APIERR_BADPARS, "'" + path + ".leaderLineTypeId' is not an existing line type.");
        }
        if (noteMask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, leaderLineType);
        }
    }
    if (noteOS.Get ("leaderShape", name)) {
        if (name == "Segmented") {
            note.leaderShape = API_Segmented;
        } else if (name == "Splinear") {
            note.leaderShape = API_Splinear;
        } else {
            return CreateErrorResponse (APIERR_BADPARS, "Unknown '" + path + ".leaderShape' value: " + name + " (a dimension text takes Segmented or Splinear).");
        }
        if (noteMask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, leaderShape);
        }
    }

    bool arrowTouched = false;
    if (noteOS.Get ("arrowType", name)) {
        if (!ParseArrowTypeName (name, note.arrowData.arrowType)) {
            return CreateErrorResponse (APIERR_BADPARS, "Unknown '" + path + ".arrowType' value: " + name);
        }
        arrowTouched = true;
    }
    bool arrowVisible = false;
    if (noteOS.Get ("arrowVisible", arrowVisible)) {
#ifdef ServerMainVers_2900
        note.arrowData.arrowVisibility = arrowVisible;
#else
        note.arrowData.begArrow = arrowVisible;
#endif
        arrowTouched = true;
    }
    penError = GetPenOfObjectState (noteOS, "arrowPen", path + ".arrowPen", 1, note.arrowData.arrowPen, given);
    if (penError.HasValue ()) {
        return penError;
    }
    arrowTouched |= given;
    double arrowSize = 0.0;
    if (noteOS.Get ("arrowSize", arrowSize)) {
        if (arrowSize <= 0.0) {
            return CreateErrorResponse (APIERR_BADPARS, "'" + path + ".arrowSize' must be greater than 0.");
        }
        note.arrowData.arrowSize = arrowSize;
        arrowTouched = true;
    }
    if (arrowTouched && noteMask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, arrowData.arrowType);
#ifdef ServerMainVers_2900
        ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, arrowData.arrowVisibility);
#else
        ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, arrowData.begArrow);
        ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, arrowData.endArrow);
#endif
        ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, arrowData.arrowPen);
        ACAPI_ELEMENT_MASK_SET (*noteMask, API_NoteType, arrowData.arrowSize);
    }

    return {};
}

// Names (each with a leading space, prefixed with path) the fields of a #/DimensionNote given in
// noteOS that Archicad did not keep: got is the note read back, wanted the note as written. Also
// used by the radial dimension commands (ExtendedElementCommands.cpp).
GS::UniString GetDimensionNoteNotKept (const GS::ObjectState& noteOS, const API_NoteType& wanted, const API_NoteType& got, const GS::UniString& path)
{
    const double tolerance = 1e-6;
    GS::UniString notKept;
    auto check = [&] (const char* name, bool differs) {
        if (noteOS.Contains (name) && differs) {
            notKept += " " + path + "." + name;
        }
    };
    check ("textAngle", std::abs (got.noteAngle - wanted.noteAngle) > tolerance);
    check ("layerId", got.noteLayer != wanted.noteLayer);
    check ("opaque", got.opaque != wanted.opaque);
    check ("frame", got.frame != wanted.frame);
    check ("backgroundPen", got.backgroundPen != wanted.backgroundPen);
    check ("framePen", got.framePen != wanted.framePen);
    check ("justification", got.just != wanted.just);
    check ("anchorRow", got.rowAnchor != wanted.rowAnchor);
    check ("anchorPoint", got.anchorPoint != wanted.anchorPoint);
    check ("useLeaderLine", got.useLeaderLine != wanted.useLeaderLine);
    check ("anchorAtTextEnd", got.anchorAtTextEnd != wanted.anchorAtTextEnd);
    check ("leaderPen", got.leaderPen != wanted.leaderPen);
    check ("leaderLineTypeId", got.leaderLineType != wanted.leaderLineType);
    check ("leaderShape", got.leaderShape != wanted.leaderShape);
    check ("arrowType", got.arrowData.arrowType != wanted.arrowData.arrowType);
    check ("arrowVisible", GetNoteArrowVisible (got) != GetNoteArrowVisible (wanted));
    check ("arrowPen", got.arrowData.arrowPen != wanted.arrowData.arrowPen);
    check ("arrowSize", std::abs (got.arrowData.arrowSize - wanted.arrowData.arrowSize) > tolerance);
    return notKept;
}

GS::UniString CompareWrittenDimensionNoteFields (const API_NoteType& noteMask, const API_NoteType& before, const API_NoteType& after, const GS::UniString& path)
{
    GS::UniString differs;
    const auto add = [&] (const char* name, bool written, bool differ) {
        if (written && differ) {
            differs += (differs.IsEmpty () ? GS::UniString () : GS::UniString (", ")) + path + "." + name;
        }
    };
    const auto apart = [] (double a, double b) { return std::abs (a - b) > 1e-6; };
    add ("noteAngle", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, noteAngle), apart (before.noteAngle, after.noteAngle));
    add ("noteLayer", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, noteLayer), before.noteLayer != after.noteLayer);
    add ("noteSize", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, noteSize), apart (before.noteSize, after.noteSize));
    add ("notePen", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, notePen), before.notePen != after.notePen);
    add ("opaque", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, opaque), before.opaque != after.opaque);
    add ("frame", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, frame), before.frame != after.frame);
    add ("backgroundPen", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, backgroundPen), before.backgroundPen != after.backgroundPen);
    add ("framePen", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, framePen), before.framePen != after.framePen);
    add ("just", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, just), before.just != after.just);
    add ("rowAnchor", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, rowAnchor), before.rowAnchor != after.rowAnchor);
    add ("anchorPoint", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, anchorPoint), before.anchorPoint != after.anchorPoint);
    add ("useLeaderLine", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, useLeaderLine), before.useLeaderLine != after.useLeaderLine);
    add ("anchorAtTextEnd", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, anchorAtTextEnd), before.anchorAtTextEnd != after.anchorAtTextEnd);
    add ("leaderPen", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, leaderPen), before.leaderPen != after.leaderPen);
    add ("leaderLineType", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, leaderLineType), before.leaderLineType != after.leaderLineType);
    add ("leaderShape", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, leaderShape), before.leaderShape != after.leaderShape);
    add ("arrowData.arrowType", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, arrowData.arrowType), before.arrowData.arrowType != after.arrowData.arrowType);
    add ("arrowData.arrowPen", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, arrowData.arrowPen), before.arrowData.arrowPen != after.arrowData.arrowPen);
    add ("arrowData.arrowSize", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, arrowData.arrowSize), apart (before.arrowData.arrowSize, after.arrowData.arrowSize));
    add ("arrowVisible", ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, arrowData.arrowPen) || ACAPI_ELEMENT_MASK_CHECK (noteMask, API_NoteType, arrowData.arrowType),
        GetNoteArrowVisible (before) != GetNoteArrowVisible (after));
    return differs;
}

void AddAngleDimensionSettingsDetails (const API_AngleDimensionType& angleDimension, GS::ObjectState& details)
{
    details.Add ("onlyDimensionText", angleDimension.onlyDimensionText);
    details.Add ("textPosition", AngleDimensionTextPositionToString (angleDimension.textPos));
    details.Add ("textDirection", AngleDimensionTextDirectionToString (angleDimension.textWay));
    details.Add ("witnessForm", WitnessFormToString (angleDimension.witnessForm));
    details.Add ("witnessValue", angleDimension.witnessVal);
    details.Add ("marker", GS::ObjectState (
        "type", DimensionMarkerName (angleDimension.markerData.markerType),
        "pen", static_cast<Int32> (angleDimension.markerData.markerPen),
        "size", angleDimension.markerData.markerSize));
    details.Add ("textBox", CreateDimensionNoteObjectState (angleDimension.note));
}

// Names (each with a leading space) the settings of parameters, as ApplyAngleDimensionSettings
// takes them, that Archicad did not keep: got is the angle dimension read back, wanted the one
// written. smallArc is only checked when checkSmallArc is true (ModifyAngleDimensions), as a new
// dimension may measure the other angle at its arc position.
static GS::UniString GetAngleDimensionSettingsNotKept (const GS::ObjectState& parameters, const API_AngleDimensionType& wanted, const API_AngleDimensionType& got, bool checkSmallArc)
{
    const double tolerance = 1e-6;
    GS::UniString notKept;
    auto check = [&] (const char* name, bool differs) {
        if (parameters.Contains (name) && differs) {
            notKept += GS::UniString (" ") + name;
        }
    };
    if (checkSmallArc) {
        check ("smallArc", got.smallArc != wanted.smallArc);
    }
    check ("pen", got.linPen != wanted.linPen);
    check ("textHeight", std::abs (got.note.noteSize - wanted.note.noteSize) > tolerance);
    check ("textPen", got.note.notePen != wanted.note.notePen);
    check ("onlyDimensionText", got.onlyDimensionText != wanted.onlyDimensionText);
    check ("textPosition", got.textPos != wanted.textPos);
    check ("textDirection", got.textWay != wanted.textWay);
    check ("witnessForm", got.witnessForm != wanted.witnessForm);
    check ("witnessValue", std::abs (got.witnessVal - wanted.witnessVal) > tolerance);

    const GS::ObjectState* marker = parameters.Get ("marker");
    if (marker != nullptr) {
        if (marker->Contains ("type") && got.markerData.markerType != wanted.markerData.markerType) {
            notKept += " marker.type";
        }
        if (marker->Contains ("pen") && got.markerData.markerPen != wanted.markerData.markerPen) {
            notKept += " marker.pen";
        }
        if (marker->Contains ("size") && std::abs (got.markerData.markerSize - wanted.markerData.markerSize) > tolerance) {
            notKept += " marker.size";
        }
    }

    const GS::ObjectState* textBox = parameters.Get ("textBox");
    if (textBox != nullptr) {
        notKept += GetDimensionNoteNotKept (*textBox, wanted.note, got.note, "textBox");
    }
    check ("textContent", got.note.contentType != wanted.note.contentType);
    if (parameters.Contains ("customText") && !parameters.Contains ("textContent") && got.note.contentType != wanted.note.contentType) {
        notKept += " customText";
    }
    return notKept;
}

GS::UniString ReadAngleDimensionCustomText (const API_Guid& guid)
{
    bool savedAutoTextFlag = true;
    if (ACAPI_AutoText_GetAutoTextFlag (&savedAutoTextFlag) != NoError) {
        return {};
    }
    bool offAutoTextFlag = false;
    ACAPI_AutoText_ChangeAutoTextFlag (&offAutoTextFlag);
    const GS::OnExit flagGuard ([&savedAutoTextFlag] () { ACAPI_AutoText_ChangeAutoTextFlag (&savedAutoTextFlag); });
    GS::UniString content;
    API_Element reread = {};
    reread.header.guid = guid;
    reread.angleDimension.note.contentUStr = &content;
    if (ACAPI_Element_Get (&reread) != NoError) {
        return {};
    }
    return GetLevelDimensionNoteContent (reread.angleDimension.note, content);
}

// The custom text given (customText) when Archicad keeps another one; empty when it kept it.
static GS::UniString GetAngleDimensionCustomTextNotKept (const GS::ObjectState& parameters, const API_Guid& guid)
{
    GS::UniString given;
    if (!parameters.Get ("customText", given)) {
        return {};
    }
    return ReadAngleDimensionCustomText (guid) == given ? GS::UniString () : GS::UniString (" customText");
}

// The settings CreateAngleDimensions and ModifyAngleDimensions both take beside the geometry:
// smallArc, pen, textHeight and textPen, and those of AngleDimensionSettingsSchemaProperties (#3133).
// Sets their bits in mask when it is not nullptr.
static GS::Optional<GS::ObjectState> ApplyAngleDimensionSettings (const GS::ObjectState& parameters, API_Element& element, API_Element* mask, GS::UniString& customTextStorage)
{
    // The text content and custom text (note.contentType, contentUStr), as level dimensions take them.
    bool contentTypeChanged = false;
    bool textChanged = false;
    const auto contentError = ApplyLevelDimensionNoteContent (parameters, "textContent", "customText", element.angleDimension.note, customTextStorage, contentTypeChanged, textChanged);
    if (contentError.HasValue ()) {
        return contentError;
    }
    if (mask != nullptr && contentTypeChanged) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_AngleDimensionType, note.contentType);
    }
    if (mask != nullptr && textChanged) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_AngleDimensionType, note.content);
        ACAPI_ELEMENT_MASK_SET (*mask, API_AngleDimensionType, note.contentUStr);
    }

    if (parameters.Get ("smallArc", element.angleDimension.smallArc) && mask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_AngleDimensionType, smallArc);
    }

    Int32 pen = 0;
    if (parameters.Get ("pen", pen)) {
        if (pen < 1 || pen > 255) {
            return CreateErrorResponse (APIERR_BADPARS, "'pen' must be between 1 and 255");
        }
        element.angleDimension.linPen = static_cast<short> (pen);
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_AngleDimensionType, linPen);
        }
    }

    double textHeight = 0.0;
    if (parameters.Get ("textHeight", textHeight)) {
        if (textHeight <= 0.0) {
            return CreateErrorResponse (APIERR_BADPARS, "'textHeight' must be greater than 0");
        }
        element.angleDimension.note.noteSize = textHeight;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_AngleDimensionType, note.noteSize);
        }
    }

    Int32 textPen = 0;
    if (parameters.Get ("textPen", textPen)) {
        if (textPen < 1 || textPen > 255) {
            return CreateErrorResponse (APIERR_BADPARS, "'textPen' must be between 1 and 255");
        }
        element.angleDimension.note.notePen = static_cast<short> (textPen);
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_AngleDimensionType, note.notePen);
        }
    }

    API_AngleDimensionType& angleDimension = element.angleDimension;
    if (parameters.Get ("onlyDimensionText", angleDimension.onlyDimensionText) && mask != nullptr) {
        ACAPI_ELEMENT_MASK_SET (*mask, API_AngleDimensionType, onlyDimensionText);
    }

    GS::UniString name;
    if (parameters.Get ("textPosition", name)) {
        if (!ParseAngleDimensionTextPosition (name, angleDimension.textPos)) {
            return CreateErrorResponse (APIERR_BADPARS, "Unknown 'textPosition' value: " + name);
        }
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_AngleDimensionType, textPos);
        }
    }
    if (parameters.Get ("textDirection", name)) {
        if (!ParseAngleDimensionTextDirection (name, angleDimension.textWay)) {
            return CreateErrorResponse (APIERR_BADPARS, "Unknown 'textDirection' value: " + name);
        }
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_AngleDimensionType, textWay);
        }
    }
    if (parameters.Get ("witnessForm", name)) {
        if (!ParseWitnessFormString (name, angleDimension.witnessForm)) {
            return CreateErrorResponse (APIERR_BADPARS, "Unknown 'witnessForm' value: " + name);
        }
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_AngleDimensionType, witnessForm);
        }
    }
    double witnessValue = 0.0;
    if (parameters.Get ("witnessValue", witnessValue)) {
        if (witnessValue < 0.0) {
            return CreateErrorResponse (APIERR_BADPARS, "'witnessValue' must not be negative.");
        }
        angleDimension.witnessVal = witnessValue;
        if (mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_AngleDimensionType, witnessVal);
        }
    }

    const GS::ObjectState* marker = parameters.Get ("marker");
    if (marker != nullptr) {
        if (marker->Get ("type", name)) {
            if (!ParseDimensionMarkerName (name, angleDimension.markerData.markerType)) {
                return CreateErrorResponse (APIERR_BADPARS, "Unknown 'marker.type' value: " + name);
            }
            if (mask != nullptr) {
                ACAPI_ELEMENT_MASK_SET (*mask, API_AngleDimensionType, markerData.markerType);
            }
        }
        bool given = false;
        auto penError = GetPenOfObjectState (*marker, "pen", "marker.pen", 1, angleDimension.markerData.markerPen, given);
        if (penError.HasValue ()) {
            return penError;
        }
        if (given && mask != nullptr) {
            ACAPI_ELEMENT_MASK_SET (*mask, API_AngleDimensionType, markerData.markerPen);
        }
        double markerSize = 0.0;
        if (marker->Get ("size", markerSize)) {
            if (markerSize <= 0.0) {
                return CreateErrorResponse (APIERR_BADPARS, "'marker.size' must be greater than 0.");
            }
            angleDimension.markerData.markerSize = markerSize;
            if (mask != nullptr) {
                ACAPI_ELEMENT_MASK_SET (*mask, API_AngleDimensionType, markerData.markerSize);
            }
        }
    }

    const GS::ObjectState* textBox = parameters.Get ("textBox");
    if (textBox != nullptr) {
        auto noteError = ApplyDimensionNote (*textBox, "textBox", angleDimension.note, mask != nullptr ? &mask->angleDimension.note : nullptr);
        if (noteError.HasValue ()) {
            return noteError;
        }
    }

    return {};
}

GS::Optional<GS::ObjectState> CreateAngleDimensionsCommand::SetTypeSpecificParameters (API_Element& element, API_ElementMemo& /*memo*/, const Stories&, const GS::ObjectState& parameters) const
{
    API_Coord a1 = {}, a2 = {}, b1 = {}, b2 = {};
    {
        auto error = GetAngleDimensionLine (parameters, "firstLine", a1, a2);
        if (error.HasValue ()) {
            return error;
        }
    }
    {
        auto error = GetAngleDimensionLine (parameters, "secondLine", b1, b2);
        if (error.HasValue ()) {
            return error;
        }
    }

    const GS::ObjectState* arcPositionOS = parameters.Get ("arcPosition");
    if (arcPositionOS == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "Missing 'arcPosition' parameter.");
    }
    const API_Coord arcPosition = Get2DCoordinateFromObjectState (*arcPositionOS);

    const auto geometryError = SetAngleDimensionGeometry (element, a1, a2, b1, b2, arcPosition);
    if (geometryError.HasValue ()) {
        return geometryError;
    }
    const auto points3DError = RefuseAngleDimensionPoints3D (parameters);
    if (points3DError.HasValue ()) {
        return points3DError;
    }

    Int32 floorIndex = 0;
    if (parameters.Get ("floorIndex", floorIndex)) {
        element.header.floorInd = static_cast<short> (floorIndex);
    }

    const GS::Optional<GS::ObjectState> layerError = ApplyLayerIndexFromParameters (parameters, element);
    if (layerError.HasValue ()) {
        return layerError;
    }

    customText.Clear ();
    return ApplyAngleDimensionSettings (parameters, element, nullptr, customText);
}

// With a section or elevation window active, ACAPI_Element_Create of a dimension can report
// success and hand back a GUID although no element was created (#510): the new element is
// read back, so the caller gets an error instead of an id that resolves to nothing.
GSErrCode CreateAngleDimensionsCommand::AfterCreate (const API_Element& /*requestedElement*/, const API_Guid& newElementGuid, const GS::ObjectState& /*parameters*/) const
{
    API_Element created = {};
    created.header.guid = newElementGuid;
    return ACAPI_Element_Get (&created) == NoError ? NoError : APIERR_GENERAL;
}

// The new angle dimension is read back, so a setting Archicad did not keep fails the item (#3133).
GS::UniString CreateAngleDimensionsCommand::GetSettingsNotKept (const API_Element& requestedElement, const API_Guid& newElementGuid, const GS::ObjectState& parameters) const
{
    API_Element created = {};
    created.header.guid = newElementGuid;
    if (ACAPI_Element_Get (&created) != NoError) {
        return " (the new angle dimension could not be read back)";
    }
    return GetAngleDimensionSettingsNotKept (parameters, requestedElement.angleDimension, created.angleDimension, false) +
        GetAngleDimensionCustomTextNotKept (parameters, newElementGuid);
}

ModifyAngleDimensionsCommand::ModifyAngleDimensionsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyAngleDimensionsCommand::GetName () const
{
    return "ModifyAngleDimensions";
}

GS::Optional<GS::UniString> ModifyAngleDimensionsCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
    "type": "object",
    "properties": {
        "angleDimensionsWithDetails": {
            "type": "array",
            "description": "The Angle Dimensions to change, each with the settings to change. Only the given settings are changed; the keys are those CreateAngleDimensions takes and GetDetailsOfElements returns. The lines and the arc position cannot be changed: Archicad keeps them as they are, so delete the dimension and create it again with CreateAngleDimensions.",
            "items": {
                "type": "object",
                "properties": {
                    "elementId": {
                        "$ref": "#/ElementId"
                    },
                    "smallArc": {
                        "type": "boolean",
                        "description": "Measure the smaller angle between the lines (inner dimension) rather than the larger one (outer dimension). Optional parameter."
                    },
                    "pen": {
                        "type": "integer",
                        "minimum": 1,
                        "maximum": 255,
                        "description": "Pen index of the dimension and witness lines. Optional parameter."
                    },
                    "textHeight": {
                        "type": "number",
                        "minimum": 0, "not": {"enum": [0]},
                        "description": "Height of the dimension text in millimeters (paper size). Optional parameter."
                    },
                    "textPen": {
                        "type": "integer",
                        "minimum": 1,
                        "maximum": 255,
                        "description": "Pen index of the dimension text. Optional parameter."
                    },)") + AngleDimensionSettingsSchemaProperties + R"(
                },
                "additionalProperties": false,
                "required": [
                    "elementId"
                ]
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "angleDimensionsWithDetails"
    ]
})";
}

GS::Optional<GS::UniString> ModifyAngleDimensionsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": { "$ref": "#/ExecutionResults" }
        },
        "additionalProperties": false,
        "required": ["executionResults"]
    })";
}

// The settings go through ApplyAngleDimensionSettings, as in CreateAngleDimensions. The geometry is
// not taken: Archicad 29 (29.0.0 5101) keeps the points (base[].loc), the arc position (pos) and the
// radius of an angle dimension as they were through ACAPI_Element_Change, also with every point
// marked in the mask, so a new geometry means deleting the dimension and creating it again. The
// element is read back, so a value Archicad did not take is reported as a failure.
GS::ObjectState ModifyAngleDimensionsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> itemsWithDetails;
    parameters.Get ("angleDimensionsWithDetails", itemsWithDetails);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ElementChangeReporter changeReporter;
    changeReporter.AddElementIdsOf (itemsWithDetails);

    CallUndoableCommand ("ModifyAngleDimensions",[&] () -> GSErrCode {
        for (const GS::ObjectState& item : itemsWithDetails) {
            const GS::ObjectState* elementId = item.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            API_Element element = {};
            element.header.guid = GetGuidFromObjectState (*elementId);
            GSErrCode err = ACAPI_Element_Get (&element);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to find the element"));
                continue;
            }
            if (GetElemTypeId (element.header) != API_AngleDimensionID) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "Element is not an Angle Dimension."));
                continue;
            }
            // The dimension as it was, put back when an item fails after it was changed.
            const API_Element original = element;
            if (item.GetFieldCount () <= 1) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "No angle dimension settings to modify."));
                continue;
            }

            API_Element mask = {};
            ACAPI_ELEMENT_MASK_CLEAR (mask);

            GS::UniString customText;
            const auto settingsError = ApplyAngleDimensionSettings (item, element, &mask, customText);
            if (settingsError.HasValue ()) {
                executionResults (CreateFailedExecutionResult (settingsError.Get ()));
                continue;
            }

            // The custom text is written with the autotext flag off, as CreateAngleDimensions
            // creates it, so its Autotext keys stay keys; the text as it was is kept for the put-back.
            const bool textGiven = ACAPI_ELEMENT_MASK_CHECK (mask, API_AngleDimensionType, note.contentUStr);
            // A custom text is kept, put back and compared also when only textContent was given: Archicad
            // drops it when the dimension goes back to the measured value.
            const bool hadCustomText = original.angleDimension.note.contentType == API_NoteContent_Custom;
            GS::UniString originalText;
            if (textGiven || hadCustomText) {
                originalText = ReadAngleDimensionCustomText (element.header.guid);
            }
            bool savedAutoTextFlag = true;
            const bool flagRead = ACAPI_AutoText_GetAutoTextFlag (&savedAutoTextFlag) == NoError;
            if (flagRead && textGiven) {
                bool offAutoTextFlag = false;
                ACAPI_AutoText_ChangeAutoTextFlag (&offAutoTextFlag);
            }
            err = ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
            if (flagRead && textGiven) {
                ACAPI_AutoText_ChangeAutoTextFlag (&savedAutoTextFlag);
            }
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, AddElementEditRefusal ("Failed to modify the angle dimension.", err, element.header)));
                continue;
            }

            // Read back, so a value Archicad did not take is reported instead of a success.
            API_Element changed = {};
            changed.header.guid = element.header.guid;
            err = ACAPI_Element_Get (&changed);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to read the angle dimension back after the change."));
                continue;
            }
            const GS::UniString notApplied = GetAngleDimensionSettingsNotKept (item, element.angleDimension, changed.angleDimension, true) +
                GetAngleDimensionCustomTextNotKept (item, element.header.guid);
            if (!notApplied.IsEmpty ()) {
                API_Element putBack = original;
                putBack.angleDimension.note.contentUStr = textGiven || hadCustomText ? &originalText : nullptr;
                API_Element putBackMask = mask;
                if (hadCustomText) {
                    ACAPI_ELEMENT_MASK_SET (putBackMask, API_AngleDimensionType, note.contentType);
                    ACAPI_ELEMENT_MASK_SET (putBackMask, API_AngleDimensionType, note.contentUStr);
                }
                if (flagRead && (textGiven || hadCustomText)) {
                    bool offAutoTextFlag = false;
                    ACAPI_AutoText_ChangeAutoTextFlag (&offAutoTextFlag);
                }
                const GS::UniString notPutBack = PutElementBack (putBack, putBackMask, nullptr, 0,
                    [&mask, textGiven, hadCustomText, &originalText] (const API_Element& before, const API_Element& after) -> GS::UniString {
                        const API_AngleDimensionType& b = before.angleDimension;
                        const API_AngleDimensionType& a = after.angleDimension;
                        GS::UniString differs;
                        const auto add = [&] (const char* name, bool written, bool differ) {
                            if (written && differ) {
                                differs += (differs.IsEmpty () ? GS::UniString () : GS::UniString (", ")) + name;
                            }
                        };
                        add ("smallArc", ACAPI_ELEMENT_MASK_CHECK (mask, API_AngleDimensionType, smallArc), b.smallArc != a.smallArc);
                        add ("pen", ACAPI_ELEMENT_MASK_CHECK (mask, API_AngleDimensionType, linPen), b.linPen != a.linPen);
                        add ("onlyDimensionText", ACAPI_ELEMENT_MASK_CHECK (mask, API_AngleDimensionType, onlyDimensionText), b.onlyDimensionText != a.onlyDimensionText);
                        add ("textPosition", ACAPI_ELEMENT_MASK_CHECK (mask, API_AngleDimensionType, textPos), b.textPos != a.textPos);
                        add ("textDirection", ACAPI_ELEMENT_MASK_CHECK (mask, API_AngleDimensionType, textWay), b.textWay != a.textWay);
                        add ("witnessForm", ACAPI_ELEMENT_MASK_CHECK (mask, API_AngleDimensionType, witnessForm), b.witnessForm != a.witnessForm);
                        add ("witnessValue", ACAPI_ELEMENT_MASK_CHECK (mask, API_AngleDimensionType, witnessVal), std::abs (b.witnessVal - a.witnessVal) > 1e-6);
                        add ("marker.type", ACAPI_ELEMENT_MASK_CHECK (mask, API_AngleDimensionType, markerData.markerType), b.markerData.markerType != a.markerData.markerType);
                        add ("marker.pen", ACAPI_ELEMENT_MASK_CHECK (mask, API_AngleDimensionType, markerData.markerPen), b.markerData.markerPen != a.markerData.markerPen);
                        add ("marker.size", ACAPI_ELEMENT_MASK_CHECK (mask, API_AngleDimensionType, markerData.markerSize), std::abs (b.markerData.markerSize - a.markerData.markerSize) > 1e-6);
                        add ("textContent", hadCustomText || ACAPI_ELEMENT_MASK_CHECK (mask, API_AngleDimensionType, note.contentType), b.note.contentType != a.note.contentType);
                        add ("customText", textGiven || hadCustomText, ReadAngleDimensionCustomText (after.header.guid) != originalText);
                        const GS::UniString note = CompareWrittenDimensionNoteFields (mask.angleDimension.note, b.note, a.note, "textBox");
                        if (!note.IsEmpty ()) {
                            differs += (differs.IsEmpty () ? GS::UniString () : GS::UniString (", ")) + note;
                        }
                        return differs;
                    });
                if (flagRead && (textGiven || hadCustomText)) {
                    ACAPI_AutoText_ChangeAutoTextFlag (&savedAutoTextFlag);
                }
                executionResults (CreateFailedExecutionResult (APIERR_GENERAL, "Archicad did not apply:" + notApplied + "." +
                    (notPutBack.IsEmpty () ? GS::UniString (" The angle dimension was put back as it was.") : " The angle dimension was not put back as it was: " + notPutBack + ".")));
                continue;
            }

            executionResults (CreateSuccessfulExecutionResult ());
            changeReporter.MarkChanged (element.header.guid);
        }
        return NoError;
    });

    changeReporter.Report ();

    return response;
}

ModifyLevelDimensionsCommand::ModifyLevelDimensionsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ModifyLevelDimensionsCommand::GetName () const
{
    return "ModifyLevelDimensions";
}

GS::Optional<GS::UniString> ModifyLevelDimensionsCommand::GetInputParametersSchema () const
{
    return GS::UniString (R"({
    "type": "object",
    "properties": {
        "levelDimensionsWithDetails": {
            "type": "array",
            "description": "The Level Dimensions to change, each with the settings to change. Only the given settings are changed.",
            "items": {
                "type": "object",
                "properties": {
                    "elementId": {
                        "$ref": "#/ElementId"
                    },
                    "position": {
                        "$ref": "#/Coordinate2D",
                        "description": "The new location of the marker on the floor plan. An associative level dimension then shows the height of its element at the new position. Optional parameter."
                    },
                    "level": {
                        "type": "number",
                        "description": "New fixed level value in meters (absolute, from the project zero), as CreateLevelDimensions takes it. The dimension becomes static (the Static checkbox on) and shows this value. Only for a level dimension without an owner element, or one that is already static: Archicad does not make an associative level dimension static through the API, so the item then fails and nothing is changed; to show a fixed value on an associative one, give textContent Custom with the value in customText. Cannot be given with parentElementId or with staticLevel false. Optional parameter."
                    },
                    "staticLevel": {
                        "type": "boolean",
                        "description": "The Static checkbox. true fixes the value the dimension shows now, for a level dimension without an owner element (Archicad does not make an associative level dimension static through the API, so the item then fails and nothing is changed); false makes it associative again, so it shows the height of its owner element at the position, or the floor level when it has none. Optional parameter."
                    },
                    "parentElementId": {
                        "$ref": "#/ElementId",
                        "description": "The new owner element (Mesh, Slab, Roof, Shell, Morph, Beam, Column, Wall, Object, Stair ...), for example after the old one was replaced. The dimension becomes associative and shows the new owner's height at the position, so the position must lie on it (give position too when it does not). Cannot be given with level or with staticLevel true. Optional parameter."
                    },
                    "ownerElementId": {
                        "$ref": "#/ElementId",
                        "description": "The owner element as GetDetailsOfElements reads it (ownerElementId, the same Archicad field parentElementId writes), so a level dimension read can be sent back. Sets the owner like parentElementId, but does not change the Static checkbox (staticLevel) itself, so it can be sent back together with the staticLevel read with it. staticLevel true with an owner is refused for a level dimension that is not static yet, so the round trip is for associative level dimensions and ones already static. Cannot name another element than a parentElementId given with it. Optional parameter."
                    },)") + LevelDimensionSettingsSchemaProperties + R"(
                },
                "additionalProperties": false,
                "required": [
                    "elementId"
                ]
            }
        }
    },
    "additionalProperties": false,
    "required": [
        "levelDimensionsWithDetails"
    ]
})";
}

GS::Optional<GS::UniString> ModifyLevelDimensionsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "executionResults": { "$ref": "#/ExecutionResults" }
        },
        "additionalProperties": false,
        "required": ["executionResults"]
    })";
}

// The static level, the Static checkbox and the owner element of an existing level dimension (#2656):
// level makes it static with that value (the owner is kept), staticLevel switches the checkbox, and
// parentElementId sets a new owner the way CreateLevelDimensions does and makes it associative.
// ownerElementId is the owner as GetDetailsOfElements reads it (the same parentGuid), so a level
// dimension read can be sent back: it sets the owner and does not change the Static checkbox itself,
// so it can be sent back with the staticLevel read with it. Archicad 26, 28 and 29 did not make an
// associative level dimension (one with an owner element) static: staticLevel true and level failed
// the read-back and left the element reading the "no static level" value (#2690's test results,
// #3410). So that request is refused before anything is changed.
static GS::Optional<GS::ObjectState> ApplyLevelDimensionLevelAndOwner (const GS::ObjectState& item, API_Element& element, API_Element& mask)
{
    double level = 0.0;
    const bool hasLevel = item.Get ("level", level);
    bool staticLevel = false;
    const bool hasStaticLevel = item.Get ("staticLevel", staticLevel);
    const bool hasParent = item.Contains ("parentElementId");
    const bool hasOwner = item.Contains ("ownerElementId");

    if (hasLevel && hasStaticLevel && !staticLevel) {
        return CreateErrorResponse (APIERR_BADPARS, "level makes the level dimension static, it cannot be given with staticLevel false.");
    }
    if (hasParent && (hasLevel || (hasStaticLevel && staticLevel))) {
        return CreateErrorResponse (APIERR_BADPARS, "parentElementId makes the level dimension associative, it cannot be given with level or with staticLevel true.");
    }
    if (hasParent && hasOwner && GetGuidFromArrayItem ("parentElementId", item) != GetGuidFromArrayItem ("ownerElementId", item)) {
        return CreateErrorResponse (APIERR_BADPARS, "parentElementId and ownerElementId name different elements; give one of them.");
    }

    const bool hasCurrentOwner = GetElemTypeId (element.levelDimension.parentType) != API_ZombieElemID && element.levelDimension.parentGuid != APINULLGuid;
    const bool makesStatic = hasLevel || (hasStaticLevel && staticLevel);
    if (makesStatic && !element.levelDimension.staticLevel && (hasCurrentOwner || hasOwner)) {
        return CreateErrorResponse (APIERR_REFUSEDPAR,
            "Archicad does not make an associative level dimension (one with an owner element) static through the API, so level and staticLevel true are refused for it and nothing was changed. "
            "To show a fixed value on it, give textContent Custom with that value in customText.");
    }

    if (hasParent || hasOwner) {
        const API_Guid parentGuid = GetGuidFromArrayItem (hasParent ? "parentElementId" : "ownerElementId", item);
        API_Elem_Head parentElemHead = {};
        parentElemHead.guid = parentGuid;
        if (parentGuid == APINULLGuid || parentGuid == element.header.guid || ACAPI_Element_GetHeader (&parentElemHead) != NoError) {
            return CreateErrorResponse (APIERR_BADPARS, "Invalid parent element GUID");
        }
#ifdef ServerMainVers_2600
        element.levelDimension.parentType = parentElemHead.type;
#else
        element.levelDimension.parentType = parentElemHead.typeID;
#endif
        element.levelDimension.parentGuid = parentGuid;
        ACAPI_ELEMENT_MASK_SET (mask, API_LevelDimensionType, parentType);
        ACAPI_ELEMENT_MASK_SET (mask, API_LevelDimensionType, parentGuid);
        if (hasParent) {
            element.levelDimension.staticLevel = false;
            ACAPI_ELEMENT_MASK_SET (mask, API_LevelDimensionType, staticLevel);
        }
    }

    if (hasLevel) {
        element.levelDimension.level = level;
        element.levelDimension.staticLevel = true;
        ACAPI_ELEMENT_MASK_SET (mask, API_LevelDimensionType, level);
        ACAPI_ELEMENT_MASK_SET (mask, API_LevelDimensionType, staticLevel);
    } else if (hasStaticLevel) {
        element.levelDimension.staticLevel = staticLevel;
        ACAPI_ELEMENT_MASK_SET (mask, API_LevelDimensionType, staticLevel);
    }

    return {};
}

// The settings go through ApplyLevelDimensionSettings, as in CreateLevelDimensions; the position
// through loc, which ACAPI_Element_Change accepts for level dimensions (as the DevKit's Element_Test
// does in Do_LevelDimension_Edit). The font and style go to both texts, like the text height and pen.
// The texts' content is written with the autotext flag off, as CreateElementsCommandBase does, so an
// Autotext key is kept as a key. The static level, the Static checkbox and the owner element go through
// ApplyLevelDimensionLevelAndOwner. The element is read back, so a value Archicad did not take is
// reported as a failure.
GS::ObjectState ModifyLevelDimensionsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> itemsWithDetails;
    parameters.Get ("levelDimensionsWithDetails", itemsWithDetails);

    GS::ObjectState response;
    const auto& executionResults = response.AddList<GS::ObjectState> ("executionResults");

    ElementChangeReporter changeReporter;
    changeReporter.AddElementIdsOf (itemsWithDetails);

    CallUndoableCommand ("ModifyLevelDimensions",[&] () -> GSErrCode {
        bool savedAutoTextFlag = false;
        ACAPI_AutoText_GetAutoTextFlag (&savedAutoTextFlag);
        bool setAutoTextFlag = false;
        ACAPI_AutoText_ChangeAutoTextFlag (&setAutoTextFlag);
        const GS::OnExit autoTextGuard ([&savedAutoTextFlag] () { ACAPI_AutoText_ChangeAutoTextFlag (&savedAutoTextFlag); });

        for (const GS::ObjectState& item : itemsWithDetails) {
            const GS::ObjectState* elementId = item.Get ("elementId");
            if (elementId == nullptr) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "elementId is missing"));
                continue;
            }

            API_Element element = {};
            element.header.guid = GetGuidFromObjectState (*elementId);
            GSErrCode err = ACAPI_Element_Get (&element);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to find the element"));
                continue;
            }
            if (GetElemTypeId (element.header) != API_LevelDimensionID) {
                executionResults (CreateFailedExecutionResult (APIERR_BADID, "Element is not a Level Dimension."));
                continue;
            }

            API_Element mask = {};
            ACAPI_ELEMENT_MASK_CLEAR (mask);

            const double readAngle1 = element.levelDimension.note1.noteAngle;
            const double readAngle2 = element.levelDimension.note2.noteAngle;

            const GS::ObjectState* positionOS = item.Get ("position");
            if (positionOS != nullptr) {
                element.levelDimension.loc = Get2DCoordinateFromObjectState (*positionOS);
                ACAPI_ELEMENT_MASK_SET (mask, API_LevelDimensionType, loc);
            }

            auto levelError = ApplyLevelDimensionLevelAndOwner (item, element, mask);
            if (levelError.HasValue ()) {
                executionResults (CreateFailedExecutionResult (levelError.Get ()));
                continue;
            }

            LevelDimensionTexts customTexts;
            auto settingsError = ApplyLevelDimensionSettings (item, element, &mask, customTexts);
            if (settingsError.HasValue ()) {
                executionResults (CreateFailedExecutionResult (settingsError.Get ()));
                continue;
            }
            if (item.GetFieldCount () <= 1) {
                executionResults (CreateFailedExecutionResult (APIERR_BADPARS, "No level dimension settings to modify."));
                continue;
            }

            // No parameter moves a text, but Archicad fixed the position of a text whose text box
            // was written (note1.fixPos turned true by a textAngle written back as read, #4122). An
            // angle given as it was read is not written at all, and the fixPos of each text whose
            // angle does not change is written as it was read and put back below if Archicad turned
            // it. A text that is really rotated is left to Archicad, which may fix it to turn it.
            const double angleTolerance = 1e-6;
            const bool rotate1 = std::abs (element.levelDimension.note1.noteAngle - readAngle1) > angleTolerance;
            const bool rotate2 = std::abs (element.levelDimension.note2.noteAngle - readAngle2) > angleTolerance;
            if (!rotate1) {
                element.levelDimension.note1.noteAngle = readAngle1;
                ACAPI_ELEMENT_MASK_CLEAR1 (mask, API_LevelDimensionType, note1.noteAngle);
            }
            if (!rotate2) {
                element.levelDimension.note2.noteAngle = readAngle2;
                ACAPI_ELEMENT_MASK_CLEAR1 (mask, API_LevelDimensionType, note2.noteAngle);
            }
            const bool fixPos1 = element.levelDimension.note1.fixPos;
            const bool fixPos2 = element.levelDimension.note2.fixPos;
            if (!rotate1) {
                ACAPI_ELEMENT_MASK_SET (mask, API_LevelDimensionType, note1.fixPos);
            }
            if (!rotate2) {
                ACAPI_ELEMENT_MASK_SET (mask, API_LevelDimensionType, note2.fixPos);
            }

            err = ACAPI_Element_Change (&element, &mask, nullptr, 0, true);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, AddElementEditRefusal ("Failed to modify the level dimension.", err, element.header)));
                continue;
            }

            // Read back, so a value Archicad did not take is reported instead of a success.
            API_Element changed = {};
            changed.header.guid = element.header.guid;
            err = ACAPI_Element_Get (&changed);
            if (err != NoError) {
                executionResults (CreateFailedExecutionResult (err, "Failed to read the level dimension back after the change."));
                continue;
            }
            const bool fixPos1Turned = !rotate1 && changed.levelDimension.note1.fixPos != fixPos1;
            const bool fixPos2Turned = !rotate2 && changed.levelDimension.note2.fixPos != fixPos2;
            if (fixPos1Turned || fixPos2Turned) {
                API_Element fixPosMask = {};
                ACAPI_ELEMENT_MASK_CLEAR (fixPosMask);
                if (fixPos1Turned) {
                    ACAPI_ELEMENT_MASK_SET (fixPosMask, API_LevelDimensionType, note1.fixPos);
                    changed.levelDimension.note1.fixPos = fixPos1;
                }
                if (fixPos2Turned) {
                    ACAPI_ELEMENT_MASK_SET (fixPosMask, API_LevelDimensionType, note2.fixPos);
                    changed.levelDimension.note2.fixPos = fixPos2;
                }
                // An error here is reported by the read-back below, which finds fixPos still turned.
                ACAPI_Element_Change (&changed, &fixPosMask, nullptr, 0, true);
                changed = {};
                changed.header.guid = element.header.guid;
                err = ACAPI_Element_Get (&changed);
                if (err != NoError) {
                    executionResults (CreateFailedExecutionResult (err, "Failed to read the level dimension back after the change."));
                    continue;
                }
            }
            const double tolerance = 1e-6;
            GS::UniString notApplied;
            if (positionOS != nullptr &&
                (std::abs (changed.levelDimension.loc.x - element.levelDimension.loc.x) > tolerance ||
                 std::abs (changed.levelDimension.loc.y - element.levelDimension.loc.y) > tolerance)) {
                notApplied += " position";
            }
            if (item.Contains ("level") && std::abs (changed.levelDimension.level - element.levelDimension.level) > tolerance) {
                notApplied += " level";
            }
            if (item.Contains ("staticLevel") && changed.levelDimension.staticLevel != element.levelDimension.staticLevel) {
                notApplied += " staticLevel";
            }
            if (item.Contains ("parentElementId") && changed.levelDimension.parentGuid != element.levelDimension.parentGuid) {
                notApplied += " parentElementId";
            }
            if (item.Contains ("ownerElementId") && changed.levelDimension.parentGuid != element.levelDimension.parentGuid) {
                notApplied += " ownerElementId";
            }
            if (item.Contains ("pen") && changed.levelDimension.pen != element.levelDimension.pen) {
                notApplied += " pen";
            }
            if (item.Contains ("dimForm") && changed.levelDimension.dimForm != element.levelDimension.dimForm) {
                notApplied += " dimForm";
            }
            if (item.Contains ("textPen") && changed.levelDimension.note1.notePen != element.levelDimension.note1.notePen) {
                notApplied += " textPen";
            }
            if (item.Contains ("textHeight") && std::abs (changed.levelDimension.note1.noteSize - element.levelDimension.note1.noteSize) > tolerance) {
                notApplied += " textHeight";
            }
            if (item.Contains ("markerSize") && std::abs (changed.levelDimension.markerSize - element.levelDimension.markerSize) > tolerance) {
                notApplied += " markerSize";
            }
            if (item.Contains ("origin") && changed.levelDimension.origin != element.levelDimension.origin) {
                notApplied += " origin";
            }
            if ((item.Contains ("fontName") || item.Contains ("fontIndex")) && changed.levelDimension.note1.noteFont != element.levelDimension.note1.noteFont) {
                notApplied += " font";
            }
            const unsigned short styleBits = static_cast<unsigned short> (APIFace_Bold | APIFace_Italic | APIFace_Underline);
            if ((item.Contains ("bold") || item.Contains ("italic") || item.Contains ("underline")) &&
                (changed.levelDimension.note1.faceBits & styleBits) != (element.levelDimension.note1.faceBits & styleBits)) {
                notApplied += " text style";
            }
#ifdef ServerMainVers_2900
            if (item.Contains ("hideWithBaseElem") && changed.levelDimension.hideWithBaseElem != element.levelDimension.hideWithBaseElem) {
                notApplied += " hideWithBaseElem";
            }
#endif
            if ((item.Contains ("textContent") || item.Contains ("customText")) && changed.levelDimension.note1.contentType != element.levelDimension.note1.contentType) {
                notApplied += " textContent";
            }
            if ((item.Contains ("secondTextContent") || item.Contains ("secondCustomText")) && changed.levelDimension.note2.contentType != element.levelDimension.note2.contentType) {
                notApplied += " secondTextContent";
            }
            notApplied += GetLevelDimensionTextBoxesNotKept (item, element.levelDimension, changed.levelDimension);
            if (!rotate1 && changed.levelDimension.note1.fixPos != fixPos1) {
                notApplied += " the main text's position (Archicad changed whether it is fixed)";
            }
            if (!rotate2 && changed.levelDimension.note2.fixPos != fixPos2) {
                notApplied += " the second text's position (Archicad changed whether it is fixed)";
            }
            // The custom text itself is not compared: Archicad may write an Autotext key differently
            // from how it was given. GetDetailsOfElements reads it back in customText.
            if (!notApplied.IsEmpty ()) {
                executionResults (CreateFailedExecutionResult (APIERR_REFUSEDPAR, "Archicad did not apply:" + notApplied + "."));
                continue;
            }

            executionResults (CreateSuccessfulExecutionResult ());
            changeReporter.MarkChanged (element.header.guid);
        }
        return NoError;
    });

    changeReporter.Report ();

    return response;
}

MeasureTextsCommand::MeasureTextsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String MeasureTextsCommand::GetName () const
{
    return "MeasureTexts";
}

GS::Optional<GS::UniString> MeasureTextsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "texts": {
                "type": "array",
                "description": "The texts to measure, each with the font, style and height it would be placed with. Nothing is created.",
                "items": {
                    "$ref": "#/TextMeasurementData"
                }
            }
        },
        "additionalProperties": false,
        "required": ["texts"]
    })";
}

GS::Optional<GS::UniString> MeasureTextsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "measurements": {
                "type": "array",
                "description": "One item per input text, in the same order. The measurement takes no width factor or character spacing into account.",
                "items": {
                    "type": "object",
                    "oneOf": [
                        {
                            "$ref": "#/TextMeasurement"
                        },
                        {
                            "$ref": "#/ErrorItem"
                        }
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": ["measurements"]
    })";
}

GS::ObjectState MeasureTextsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> texts;
    parameters.Get ("texts", texts);

    GS::ObjectState response;
    const auto& measurements = response.AddList<GS::ObjectState> ("measurements");

    for (const GS::ObjectState& item : texts) {
        GS::UniString text;
        double height = 0.0;
        if (!item.Get ("text", text) || !item.Get ("height", height)) {
            measurements (CreateErrorResponse (APIERR_BADPARS, "Each text requires 'text' and 'height'."));
            continue;
        }
        if (height <= 0.0) {
            measurements (CreateErrorResponse (APIERR_BADPARS, "'height' must be greater than zero."));
            continue;
        }

        GS::Optional<short> fontIndex;
        const auto fontErr = TextLabelDetails::GetFontIndexFromDetails (item, fontIndex);
        if (fontErr.HasValue ()) {
            measurements (*fontErr);
            continue;
        }
        if (!fontIndex.HasValue ()) {
            measurements (CreateErrorResponse (APIERR_BADPARS, "Each text requires 'fontName' or 'fontIndex'."));
            continue;
        }

        bool bold = false;
        bool italic = false;
        bool underline = false;
        item.Get ("bold", bold);
        item.Get ("italic", italic);
        item.Get ("underline", underline);
        double slant = 1.5707963267948966;
        item.Get ("slant", slant);
        bool inModelUnits = false;
        item.Get ("inModelUnits", inModelUnits);

        // Every line is measured on its own as a string without a line terminator (index -1),
        // so the result does not depend on how the API picks or reports the longest line.
        const GS::UniString normalized = NormalizeLineBreaks (text);
        GS::Array<GS::UniString> lines;
        UIndex lineStart = 0;
        for (UIndex i = 0; i < normalized.GetLength (); ++i) {
            if (normalized[i] == GS::UniChar ('\n')) {
                lines.Push (GS::UniString (normalized.GetSubstring (lineStart, i - lineStart)));
                lineStart = i + 1;
            }
        }
        lines.Push (GS::UniString (normalized.GetSubstring (lineStart, normalized.GetLength () - lineStart)));

        GS::Array<double> lineLengths;
        GSErrCode err = NoError;
        for (GS::UniString& line : lines) {
            double lineLength = 0.0;
            if (!line.IsEmpty ()) {
                API_TextLinePars textLinePars = {};
                textLinePars.index = -1;
                textLinePars.drvScaleCorr = inModelUnits;
                textLinePars.wantsLongestIndex = false;
                textLinePars.wFont = *fontIndex;
                textLinePars.wFace = static_cast<short> ((bold ? APIFace_Bold : 0) | (italic ? APIFace_Italic : 0) | (underline ? APIFace_Underline : 0));
                textLinePars.wSlant = slant;
                textLinePars.wSize = height;
                textLinePars.lineStr = nullptr;
                textLinePars.lineUniStr = &line;
                err = ACAPI_Element_GetTextLineLength (&textLinePars, &lineLength);
                if (err != NoError) {
                    break;
                }
            }
            lineLengths.Push (lineLength);
        }
        if (err != NoError) {
            measurements (CreateErrorResponse (err, "Failed to measure the text."));
            continue;
        }

        double longest = 0.0;
        UIndex longestLineIndex = 0;
        for (UIndex i = 0; i < lineLengths.GetSize (); ++i) {
            if (lineLengths[i] > longest) {
                longest = lineLengths[i];
                longestLineIndex = i;
            }
        }

        GS::ObjectState measurement;
        measurement.Add ("length", longest);
        measurement.Add ("longestLineIndex", static_cast<Int32> (longestLineIndex));
        const auto& lineLengthList = measurement.AddList<double> ("lineLengths");
        for (double lineLength : lineLengths) {
            lineLengthList (lineLength);
        }

        short sizeFactorFont = *fontIndex;
        double capitalSizeFactor = 0.0;
        if (ACAPI_Element_GetTextSizeFactor (&sizeFactorFont, &capitalSizeFactor) == NoError) {
            measurement.Add ("capitalSizeFactor", capitalSizeFactor);
        }

        measurements (measurement);
    }

    return response;
}
