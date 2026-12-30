#pragma once

#include "ACAPinc.h"

#ifdef ServerMainVers_2800
#define CaseInsensitive GS::CaseInsensitive
#else
#define CaseInsensitive GS::UniString::CaseInsensitive
#endif

// Archicad 30 renamed UniString::ToLowerCase to GetLowerCased.
inline GS::UniString GetLowerCasedString (const GS::UniString& str)
{
#ifdef ServerMainVers_3000
    return str.GetLowerCased ();
#else
    return str.ToLowerCase ();
#endif
}

#ifndef ServerMainVers_2700

#define ACAPI_MenuItem_RegisterMenu ACAPI_Register_Menu
#define ACAPI_MenuItem_InstallMenuHandler ACAPI_Install_MenuHandler
#define ACAPI_MenuItem_GetMenuItemFlags(par1, par2) ACAPI_Interface (APIIo_GetMenuItemFlagsID, par1, par2);
#define ACAPI_MenuItem_SetMenuItemFlags(par1, par2) ACAPI_Interface (APIIo_SetMenuItemFlagsID, par1, par2);
#define ACAPI_MenuItem_SetMenuItemText(par1, par2, par3) ACAPI_Interface (APIIo_SetMenuItemTextID, par1, par2, par3);

#define ACAPI_Markup_Create ACAPI_MarkUp_Create
#define ACAPI_Markup_Delete ACAPI_MarkUp_Delete
#define ACAPI_Markup_GetList ACAPI_MarkUp_GetList
#define ACAPI_Markup_AttachElements ACAPI_MarkUp_AttachElements
#define ACAPI_Markup_DetachElements ACAPI_MarkUp_DetachElements
#define ACAPI_Markup_GetAttachedElements ACAPI_MarkUp_GetAttachedElements
#define ACAPI_Markup_AddComment ACAPI_MarkUp_AddComment
#define ACAPI_Markup_GetComments ACAPI_MarkUp_GetComments
#define ACAPI_Markup_ExportToBCF ACAPI_MarkUp_ExportToBCF
#define ACAPI_Markup_ImportFromBCF ACAPI_MarkUp_ImportFromBCF

#define ACAPI_AddOnAddOnCommunication_InstallAddOnCommandHandler ACAPI_Install_AddOnCommandHandler

#define ACAPI_Element_NeigIDToElemType ACAPI_Goodies_NeigIDToElemType

// Archicad 26 only, before that there is no such function.
#define ACAPI_AutoText_GetNoteAutotexts ACAPI_Element_GetNoteAutotexts

#define ACAPI_Command_GetHttpConnectionPort(par1) ACAPI_Goodies (APIAny_GetHttpConnectionPortID, par1)

#define ACAPI_Teamwork_ReceiveChanges ACAPI_TeamworkControl_ReceiveChanges
#define ACAPI_Teamwork_SendChanges ACAPI_TeamworkControl_SendChanges
#define ACAPI_Teamwork_ReserveElements ACAPI_TeamworkControl_ReserveElements
#define ACAPI_Teamwork_ReleaseElements ACAPI_TeamworkControl_ReleaseElements
#define ACAPI_Teamwork_GetUsernameFromId ACAPI_TeamworkControl_GetUsernameFromId
#define ACAPI_Teamwork_FindLockableObjectSet ACAPI_TeamworkControl_FindLockableObjectSet
#define ACAPI_Teamwork_ReserveLockable ACAPI_TeamworkControl_ReserveLockable
#define ACAPI_Teamwork_ReleaseLockable ACAPI_TeamworkControl_ReleaseLockable
#define ACAPI_Teamwork_GetLockableStatus ACAPI_TeamworkControl_GetLockableStatus
#define ACAPI_Teamwork_GetTWOwner(par1, par2) ACAPI_Database (APIDb_GetTWOwnerID, par1, par2)
#define ACAPI_Teamwork_ReserveHotlinkCacheManagement ACAPI_TeamworkControl_ReserveHotlinkCacheManagement
#define ACAPI_Teamwork_ReleaseHotlinkCacheManagement ACAPI_TeamworkControl_ReleaseHotlinkCacheManagement
#define ACAPI_Teamwork_GetTeamworkProjectDetails ACAPI_TeamworkControl_GetTeamworkProjectDetails
#define ACAPI_Teamwork_GetHotlinkCacheManagementOwner ACAPI_TeamworkControl_GetHotlinkCacheManagementOwner
#define ACAPI_Teamwork_HasConnection ACAPI_TeamworkControl_HasConnection
#define ACAPI_Teamwork_IsOnline ACAPI_TeamworkControl_IsOnline
#define ACAPI_Teamwork_HasCreateRight ACAPI_TeamworkControl_HasCreateRight
#define ACAPI_Teamwork_HasDeleteModifyRight ACAPI_TeamworkControl_HasDeleteModifyRight
#define ACAPI_Teamwork_ProjectSharing(par1) ACAPI_Environment (APIEnv_ProjectSharingID, par1)
// The old call takes the right itself in par1 (as in the AC27 ACAPI_MigrationHeader.hpp), cast to a pointer.
#define ACAPI_Teamwork_GetTWAccessRight(par1, par2) ACAPI_Environment (APIEnv_GetTWAccessRightID, reinterpret_cast<void*> (static_cast<GS::IntPtr> (par1)), par2)

#ifdef ServerMainVers_2600
#define ACAPI_UserInput_SetElementHighlight ACAPI_Interface_SetElementHighlight
#define ACAPI_UserInput_ClearElementHighlight ACAPI_Interface_ClearElementHighlight
#else
// AC25 (APIdefs_Interface.h): APIIo_HighlightElementsID takes the guid -> color table as par1
// and the 3D wireframe switch as par2 (bool*); it has no color for the non highlighted elements.
inline GSErrCode ACAPI_UserInput_SetElementHighlight (const GS::HashTable<API_Guid, API_RGBAColor>& elems, const GS::Optional<bool>& wireframe3D, const GS::Optional<API_RGBAColor>& /*nonHighlightedColor*/)
{
    bool wireframe = wireframe3D.HasValue () ? wireframe3D.Get () : false;
    return ACAPI_Interface (APIIo_HighlightElementsID, const_cast<GS::HashTable<API_Guid, API_RGBAColor>*> (&elems), &wireframe);
}

// AC25 has no separate clear call: highlighting an empty table removes the highlight.
inline GSErrCode ACAPI_UserInput_ClearElementHighlight ()
{
    GS::HashTable<API_Guid, API_RGBAColor> noElems;
    bool wireframe = false;
    return ACAPI_Interface (APIIo_HighlightElementsID, &noElems, &wireframe);
}
#endif

// APIEnv_DeleteGhostRecordID: par1 the ghost record (ACAPI_View_GetGhostRecord is defined below).
inline GSErrCode ACAPI_View_DeleteGhostRecord (const API_GhostRecord* ghostRecord)
{
    return ACAPI_Environment (APIEnv_DeleteGhostRecordID, const_cast<API_GhostRecord*> (ghostRecord));
}

#define ACAPI_Selection_Select ACAPI_Element_Select
#define ACAPI_Selection_DeselectAll ACAPI_Element_DeselectAll
#define ACAPI_Grouping_GetConnectedElements ACAPI_Element_GetConnectedElements

#define ACAPI_ElementLink_Link ACAPI_Element_Link
#define ACAPI_ElementLink_Unlink ACAPI_Element_Unlink
#define ACAPI_ElementLink_GetLinks ACAPI_Element_GetLinks
#define ACAPI_ElementLink_GetLinkFlags ACAPI_Element_GetLinkFlags

#define ACAPI_GeoLocation_GetGeoLocation(par1) ACAPI_Environment (APIEnv_GetGeoLocationID, par1)
#define ACAPI_GeoLocation_SetGeoLocation(par1) ACAPI_Environment (APIEnv_SetGeoLocationID, par1)
// The place settings (API_PlaceInfo: date, time, location and the sun angles) and the
// sun light settings (API_SunInfo) of the project; the sun position is calculated from
// the date, time and location of an API_PlaceInfo by APIAny_CalcSunOnPlaceID.
#define ACAPI_GeoLocation_GetPlaceSets(par1) ACAPI_Environment (APIEnv_GetPlaceSetsID, par1)
#define ACAPI_GeoLocation_GetSunSets(par1) ACAPI_Environment (APIEnv_GetSunSetsID, par1)
#define ACAPI_GeoLocation_CalcSunOnPlace(par1) ACAPI_Goodies (APIAny_CalcSunOnPlaceID, par1)
#define ACAPI_SurveyPoint_IsSurveyPointVisible(par1) ACAPI_Environment (APIEnv_IsSurveyPointVisibleID, par1)
#define ACAPI_SurveyPoint_SetSurveyPointVisibility(par1) ACAPI_Environment (APIEnv_SetSurveyPointVisibilityID, par1)
#ifdef ServerMainVers_2600
#define ACAPI_SurveyPoint_IsSurveyPointLocked(par1) ACAPI_Environment (APIEnv_IsSurveyPointLockedID, par1)
#define ACAPI_SurveyPoint_SetSurveyPointLocked(par1) ACAPI_Environment (APIEnv_SetSurveyPointLockedID, par1)
#endif
#define ACAPI_ProjectSetting_GetProjectNotes(par1) ACAPI_Environment (APIEnv_GetProjectNotesID, par1)
#define ACAPI_ProjectSetting_ChangeProjectNotes(par1) ACAPI_Environment (APIEnv_ChangeProjectNotesID, par1)
#define ACAPI_ProjectSettings_GetSpecFolder(par1, par2) ACAPI_Environment (APIEnv_GetSpecFolderID, par1, par2)
#define ACAPI_Attribute_GetCurrPenSet(par1) ACAPI_Environment (APIEnv_GetCurrPenSetID, par1)

#define ACAPI_Element_CalcBounds(par1,par2) ACAPI_Database (APIDb_CalcBoundsID, par1, par2)
#define ACAPI_View_GetZoom(par1, par2) ACAPI_Database (APIDb_GetZoomID, par1, par2)
#define ACAPI_Element_GetElementURLRef(par1, par2) ACAPI_Database (APIDb_GetElementURLRefID, (void*) par1, (void*) par2)
#define ACAPI_Element_SetElementURLRef(par1, par2) ACAPI_Database (APIDb_SetElementURLRefID, (void*) par1, (void*) par2)
#define ACAPI_Element_RefreshElement(par1, par2) ACAPI_Database (APIDb_RefreshElementID, par1, par2)
#define ACAPI_View_CoordToPoint(par1, par2) ACAPI_Database (APIDb_CoordToPointID, par1, par2)
#define ACAPI_View_PointToCoord(par1, par2) ACAPI_Database (APIDb_PointToCoordID, par1, par2)
#define ACAPI_Element_RoomReductions(par1, par2) ACAPI_Database (APIDb_RoomReductionsID, (void*) par1, (void*) par2)
#define ACAPI_Element_GetElementFromAnywhere(par1, par2) ACAPI_Database (APIDb_GetElementFromAnywhereID, (void*) par1, par2)
// APIDb_DrawStoryControlID: par1 API_DatabaseUnId*, par2 ShapePrimsProc*.
#define ACAPI_DrawingPrimitive_DrawStoryControl(par1, par2) ACAPI_Database (APIDb_DrawStoryControlID, (void*) par1, (void*) par2)

#define ACAPI_DrawOrder_InitCreationOrderTable(par1) ACAPI_Database (APIDb_InitCreationOrderTableID, (void*) par1)
#define ACAPI_DrawOrder_CreationOrderGetNext(par1) ACAPI_Database (APIDb_CreationOrderGetNextID, par1)
#define ACAPI_DrawOrder_DisposeCreationOrderTable() ACAPI_Database (APIDb_DisposeCreationOrderTableID)

#define ACAPI_Revision_GetRVMIssues(par1) ACAPI_Database (APIDb_GetRVMIssuesID, par1)
#define ACAPI_Revision_GetRVMChanges(par1) ACAPI_Database (APIDb_GetRVMChangesID, par1)
#define ACAPI_Revision_GetRVMDocumentRevisions(par1) ACAPI_Database (APIDb_GetRVMDocumentRevisionsID, par1)
#define ACAPI_Revision_GetRVMIssueDocumentRevisions(par1, par2) ACAPI_Database (APIDb_GetRVMIssueDocumentRevisionsID, (void*)par1, par2)
#define ACAPI_Revision_GetRVMDocumentRevisionChanges(par1, par2) ACAPI_Database (APIDb_GetRVMDocumentRevisionChangesID, (void*)par1, par2)
#define ACAPI_Revision_GetRVMChangeFirstIssue(par1, par2) ACAPI_Database (APIDb_GetRVMChangeFirstIssueID, (void*)par1, par2)
#define ACAPI_Revision_GetRVMLayoutCurrentRevisionChanges(par1, par2) ACAPI_Database (APIDb_GetRVMLayoutCurrentRevisionChangesID, (void*)par1, par2)
#define ACAPI_Revision_GetRVMElemChangeIds(par1, par2) ACAPI_Database (APIDb_GetRVMElemChangeIdsID, (void*)par1, par2)
#define ACAPI_Revision_GetRVMChangesFromChangeIds(par1, par2) ACAPI_Database (APIDb_GetRVMChangesFromChangeIdsID, (void*)par1, par2)
#define ACAPI_Revision_GetRVMIssueCustomScheme(par1) ACAPI_Database (APIDb_GetRVMIssueCustomSchemeID, par1)
#define ACAPI_Revision_ChangeRVMIssue(par1) ACAPI_Database (APIDb_ChangeRVMIssueID, par1)
#define ACAPI_Revision_GetRVMChangeCustomScheme(par1) ACAPI_Database (APIDb_GetRVMChangeCustomSchemeID, par1)

#define ACAPI_LibraryPart_Register(par1) ACAPI_LibPart_Register(par1)
#define ACAPI_LibraryPart_GetNum(par1) ACAPI_LibPart_GetNum(par1)
#define ACAPI_LibraryPart_GetParams ACAPI_LibPart_GetParams
#define ACAPI_LibraryPart_GetHotspots ACAPI_LibPart_GetHotspots
#define ACAPI_LibraryPart_GetParamValues(par1) ACAPI_Goodies(APIAny_GetParamValuesID,par1)
#define ACAPI_LibraryPart_Create(par1) ACAPI_LibPart_Create(par1)
#define ACAPI_LibraryPart_AddSection ACAPI_LibPart_AddSection
#define ACAPI_LibraryPart_GetSect_ParamDef ACAPI_LibPart_GetSect_ParamDef
#define ACAPI_LibraryPart_Save(par1) ACAPI_LibPart_Save(par1)

#define ACAPI_AutoText_GetAutoTextFlag(par1) ACAPI_Goodies(APIAny_GetAutoTextFlagID,par1)
#define ACAPI_AutoText_ChangeAutoTextFlag(par1) ACAPI_Goodies(APIAny_ChangeAutoTextFlagID,par1)
#define ACAPI_Element_GetRoomImage(par1) ACAPI_Goodies(APIAny_GetRoomImageID,par1)
#define ACAPI_Element_ChangeContent(par1) ACAPI_Goodies(APIAny_ChangeContentID,par1)
#define ACAPI_Element_SearchElementByCoord(par1, par2) ACAPI_Goodies (APIAny_SearchElementByCoordID, (void*) par1, par2)

inline GSErrCode ACAPI_HierarchicalEditing_GetHierarchicalElementOwner (const API_Guid* elemApiGuid, const API_HierarchicalOwnerType* hierarchicalOwnerType, API_HierarchicalElemType* hierarchicalElemType, API_Guid* ownerElemApiGuid)
{
    return ACAPI_Goodies (APIAny_GetHierarchicalElementOwnerID, const_cast<API_Guid*> (elemApiGuid), const_cast<API_HierarchicalOwnerType*> (hierarchicalOwnerType), hierarchicalElemType, ownerElemApiGuid);
}

#define ACAPI_AddOnAddOnCommunication_Call ACAPI_Command_Call
#define ACAPI_AddOnAddOnCommunication_CallFromEventLoop ACAPI_Command_CallFromEventLoop
#define ACAPI_AddOnAddOnCommunication_RegisterSupportedService ACAPI_Register_SupportedService
#define ACAPI_AddOnIntegration_InstallModulCommandHandler ACAPI_Install_ModulCommandHandler

#define ACAPI_GraphicalOverride_GetVisualOverriddenImage ACAPI_Element_GetVisualOverriddenImage
// The override functions that kept their parameters; CreateOverrideRule did not (rule groups).
#define ACAPI_GraphicalOverride_GetOverrideRuleList ACAPI_Override_GetOverrideRuleList
#define ACAPI_GraphicalOverride_GetOverrideRuleById ACAPI_Override_GetOverrideRule
#define ACAPI_GraphicalOverride_ChangeOverrideRule ACAPI_Override_ChangeOverrideRule
#define ACAPI_GraphicalOverride_DeleteOverrideRule ACAPI_Override_DeleteOverrideRule
#define ACAPI_GraphicalOverride_GetOverrideCombinationList ACAPI_Override_GetOverrideCombinationList
#define ACAPI_GraphicalOverride_GetOverrideCombination ACAPI_Override_GetOverrideCombination
#define ACAPI_GraphicalOverride_CreateOverrideCombination ACAPI_Override_CreateOverrideCombination
#define ACAPI_GraphicalOverride_ChangeOverrideCombination ACAPI_Override_ChangeOverrideCombination
#define ACAPI_GraphicalOverride_DeleteOverrideCombination ACAPI_Override_DeleteOverrideCombination
#define ACAPI_Element_InstallElementObserver ACAPI_Notify_InstallElementObserver
#define ACAPI_Element_CatchNewElement ACAPI_Notify_CatchNewElement
#define ACAPI_Notification_GetParentElement ACAPI_Notify_GetParentElement
#define ACAPI_Notification_GetTranParams ACAPI_Notify_GetTranParams
#define ACAPI_Notification_CatchElementReservationChange ACAPI_Notify_CatchElementReservationChange
#define ACAPI_Notification_CatchSelectionChange ACAPI_Notify_CatchSelectionChange
// Archicad 26 only, Archicad 25 has no attribute replacement notification.
#define ACAPI_Notification_CatchAttributeReplacement ACAPI_Notify_CatchAttributeReplacement
#define ACAPI_Notification_CatchToolChange ACAPI_Notify_CatchToolChange
#define ACAPI_Notification_CatchViewEvent ACAPI_Notify_CatchViewEvent
#define ACAPI_Notification_CatchLockableReservationChange ACAPI_Notify_CatchLockableReservationChange
#define ACAPI_Element_CatchChangeDefaults ACAPI_Notify_CatchChangeDefaults
// Archicad 26 only, Archicad 25 has no event handlers.
#define ACAPI_Notification_RegisterEventHandler ACAPI_Notify_RegisterEventHandler
#define ACAPI_Notification_UnregisterEventHandler ACAPI_Notify_UnregisterEventHandler

#define ACAPI_ModelAccess_Get3DInfo ACAPI_Element_Get3DInfo
#define ACAPI_ModelAccess_GetComponent ACAPI_3D_GetComponent
#define ACAPI_ModelAccess_DecomposePgon ACAPI_3D_DecomposePgon

// APIAny_GetTextureCoordID: par1 the API_TexCoordPars, par2 the API_UVCoord result.
inline GSErrCode ACAPI_ModelAccess_GetTextureCoord (API_TexCoordPars* texCoordPars, API_UVCoord* uvCoord)
{
    return ACAPI_Goodies (APIAny_GetTextureCoordID, texCoordPars, uvCoord);
}

#define ACAPI_ProjectOperation_CatchProjectEvent ACAPI_Notify_CatchProjectEvent

// The element difference generator (APIdefs_ElementDifferenceGenerator.h) is called
// ACAPI_ElemDifferenceGenerator_* before AC27. AC25 takes the API_ElemDifference result by
// pointer, AC26 and later by reference.
#define ACAPI_DifferenceGenerator_GetState ACAPI_ElemDifferenceGenerator_GetState
#ifdef ServerMainVers_2600
#define ACAPI_DifferenceGenerator_GenerateDifference ACAPI_ElemDifferenceGenerator_GenerateDifference
#else
#define ACAPI_DifferenceGenerator_GenerateDifference(par1, par2, par3, par4) ACAPI_ElemDifferenceGenerator_GenerateDifference (par1, par2, par3, &(par4))
#endif

#define ACAPI_View_Get3DCuttingPlanes(par1) ACAPI_Environment (APIEnv_Get3DCuttingPlanesID, par1)
#define ACAPI_View_Change3DCuttingPlanes(par1) ACAPI_Environment (APIEnv_Change3DCuttingPlanesID, par1)
#define ACAPI_View_Get3DProjectionSets(par1) ACAPI_Environment (APIEnv_Get3DProjectionSetsID, par1)
#define ACAPI_View_Change3DProjectionSets(par1, par2) ACAPI_Environment (APIEnv_Change3DProjectionSetsID, (void*) par1, (void*) par2)
#define ACAPI_View_GetDocumentFrom3DDefaults(par1) ACAPI_Environment (APIEnv_GetDocumentFrom3DDefaultsID, par1)
#define ACAPI_View_ChangeDocumentFrom3DDefaults(par1) ACAPI_Environment (APIEnv_ChangeDocumentFrom3DDefaultsID, par1)
#define ACAPI_View_Get3DImageSets(par1) ACAPI_Environment (APIEnv_Get3DImageSetsID, par1)
#define ACAPI_View_Get3DWindowSets(par1) ACAPI_Environment (APIEnv_Get3DWindowSetsID, par1)
#define ACAPI_View_Change3DWindowSets(par1) ACAPI_Environment (APIEnv_Change3DWindowSetsID, par1)
#define ACAPI_View_GetDocumentFrom3DSettings(par1, par2) ACAPI_Environment (APIEnv_GetDocumentFrom3DSettingsID, par1, par2)
#define ACAPI_View_ChangeDocumentFrom3DSettings(par1, par2) ACAPI_Environment (APIEnv_ChangeDocumentFrom3DSettingsID, par1, par2)
#define ACAPI_Window_GetCurrentWindow(par1) ACAPI_Database (APIDb_GetCurrentWindowID, par1)
// APIDo_ChangeWindowID brings the window to the front; APIDb_ChangeCurrentDatabaseID only
// switches the database the API works on and leaves the front window as it is, which is
// what ACAPI_Database_ChangeCurrentDatabase below is for.
#define ACAPI_Window_ChangeWindow(par1) ACAPI_Automate (APIDo_ChangeWindowID, (void*) par1)
// APIDo_GoToViewID is what Archicad 27 renamed to ACAPI_View_GoToView (its ACAPI_MigrationHeader.hpp
// maps the one to the other): it opens a Navigator item, here the Project Map item of a worksheet or
// detail whose window was never opened, which cannot be made the current database before (#4376).
#define ACAPI_View_GoToView(par1) ACAPI_Automate (APIDo_GoToViewID, (void*) par1)
#define ACAPI_Database_GetLayoutDatabases(par1, par2) ACAPI_Database (APIDb_GetLayoutDatabasesID, par1, par2)
#define ACAPI_Database_GetMasterLayoutDatabases(par1, par2) ACAPI_Database (APIDb_GetMasterLayoutDatabasesID, par1, par2)
#define ACAPI_Database_GetSectionDatabases(par1, par2) ACAPI_Database (APIDb_GetSectionDatabasesID, par1, par2)
#define ACAPI_Database_GetElevationDatabases(par1, par2) ACAPI_Database (APIDb_GetElevationDatabasesID, par1, par2)
#define ACAPI_Database_GetInteriorElevationDatabases(par1, par2) ACAPI_Database (APIDb_GetInteriorElevationDatabasesID, par1, par2)
#define ACAPI_Database_GetDetailDatabases(par1, par2) ACAPI_Database (APIDb_GetDetailDatabasesID, par1, par2)
#define ACAPI_Database_GetWorksheetDatabases(par1, par2) ACAPI_Database (APIDb_GetWorksheetDatabasesID, par1, par2)
#define ACAPI_Database_GetDocumentFrom3DDatabases(par1, par2) ACAPI_Database (APIDb_GetDocumentFrom3DDatabasesID, par1, par2)
#define ACAPI_Navigator_GetLayoutSets(par1, par2) ACAPI_Environment (APIEnv_GetLayoutSetsID, par1, par2)
#define ACAPI_Navigator_GetCurrLayerComb(par1) ACAPI_Environment (APIEnv_GetCurrLayerCombID, par1)
#define ACAPI_Drawing_GetNumberingGridLines(par1) ACAPI_Environment (APIEnv_GetNumberingGridLinesID, reinterpret_cast<void*> (par1))
// The current window's layer combination (APIdefs_Environment.h): par1 is the
// API_AttributeIndex of the layer combination to apply.
#define ACAPI_Navigator_ChangeCurrLayerComb(par1) ACAPI_Environment (APIEnv_ChangeCurrLayerCombID, par1)

#define ACAPI_Navigator_GetViewOptions(par1, par2) ACAPI_Environment (APIEnv_GetViewOptionsID, par1, par2)
#define ACAPI_Navigator_ChangeViewOptions(par1, par2) ACAPI_Environment (APIEnv_ChangeViewOptionsID, par1, par2)
#define ACAPI_Database_NewDatabase(par1) ACAPI_Database (APIDb_NewDatabaseID, par1)
#define ACAPI_Database_ModifyDatabase(par1) ACAPI_Database (APIDb_ModifyDatabaseID, par1)

inline GSErrCode ACAPI_DrawOrder_DrawOrderInit ()
{
    return ACAPI_Database (APIDb_DrawOrderInitID, nullptr, nullptr);
}

// par1 is the filter value itself, passed as a pointer-sized value (see the DevKit's Element_Test example).
inline GSErrCode ACAPI_DrawOrder_DrawOrderGetNext (API_ElemFilterFlags filterBits, API_Elem_Head* elemHead)
{
    return ACAPI_Database (APIDb_DrawOrderGetNextID, (void*) (GS::IntPtr) filterBits, elemHead);
}

inline GSErrCode ACAPI_DrawOrder_DrawOrderTerm ()
{
    return ACAPI_Database (APIDb_DrawOrderTermID, nullptr, nullptr);
}

inline GSErrCode ACAPI_Navigator_ChangeLayoutSets (const API_LayoutInfo* layoutInfo, API_DatabaseUnId* databaseUnId)
{
    return ACAPI_Environment (APIEnv_ChangeLayoutSetsID, const_cast<API_LayoutInfo*> (layoutInfo), databaseUnId);
}
#define ACAPI_Navigator_CreateLayout(par1, par2) ACAPI_Environment (APIEnv_CreateLayoutID, par1, par2)
#define ACAPI_Navigator_GetSubSetDefault(par1) ACAPI_Database (APIDb_GetSubSetDefaultID, par1)
#define ACAPI_Navigator_CreateSubSet(par1, par2) ACAPI_Database (APIDb_CreateSubSetID, par1, (void*)par2)
#define ACAPI_Navigator_GetSubSet(par1, par2) ACAPI_Database (APIDb_GetSubSetID, (void*)par1, par2)

#define ACAPI_View_IsSuspendGroupOn(par1)   ACAPI_Environment (APIEnv_IsSuspendGroupOnID, par1)
#define ACAPI_View_IsAutoGroupOn(par1)      ACAPI_Environment (APIEnv_IsAutoGroupOnID, par1)
#define ACAPI_View_IsAutoIntersectOn(par1)  ACAPI_Environment (APIEnv_IsAutoIntersectOnID, par1)
#define ACAPI_View_ChangeAutoIntersect(par1) ACAPI_Environment (APIEnv_ChangeAutoIntersectID, par1)
#define ACAPI_Grouping_CreateGroup          ACAPI_ElementGroup_Create
#define ACAPI_Grouping_GetGroup             ACAPI_ElementGroup_GetGroup
#define ACAPI_Grouping_GetRootGroup         ACAPI_ElementGroup_GetRootGroup
#define ACAPI_Grouping_GetGroupedElems      ACAPI_ElementGroup_GetGroupedElems
#define ACAPI_Grouping_GetAllGroupedElems   ACAPI_ElementGroup_GetAllGroupedElems
#define ACAPI_Grouping_GetUserData          ACAPI_ElementGroup_GetUserData
#define ACAPI_Grouping_SetUserData          ACAPI_ElementGroup_SetUserData
#define ACAPI_UserData_GetUserData          ACAPI_Attribute_GetUserData
#define ACAPI_UserData_SetUserData          ACAPI_Attribute_SetUserData
#define ACAPI_Grouping_Tool                 ACAPI_Element_Tool

#define ACAPI_ProjectSetting_GetPreferences(par1, par2) ACAPI_Environment (APIEnv_GetPreferencesID, par1, (void*)par2)
#define ACAPI_ProjectSetting_GetOffset(par1) ACAPI_Database (APIDb_GetOffsetID, par1)
#define ACAPI_Database_GetLocOrigo(par1) ACAPI_Database (APIDb_GetLocOrigoID, par1)

#define ACAPI_ProjectSetting_GetExportTolerance(par1) ACAPI_Environment (APIEnv_GetExportToleranceID, par1)
#define ACAPI_View_Rebuild(par1) ACAPI_Automate (APIDo_RebuildID, (void*) par1)

// The drawing scale of the current database (APIdefs_Database.h: APIDb_GetDrawingScaleID 'GSCL',
// APIDb_ChangeDrawingScaleID 'CDRS'). AC25/26 take the rebuild flag of the change as par2 (bool*),
// AC27+ take it as a bool with a false default.
inline GSErrCode ACAPI_Drawing_GetDrawingScale (double* scale)
{
    return ACAPI_Database (APIDb_GetDrawingScaleID, (void*) scale);
}

inline GSErrCode ACAPI_Drawing_ChangeDrawingScale (double* scale, bool zoom = false)
{
    return ACAPI_Database (APIDb_ChangeDrawingScaleID, (void*) scale, (void*) &zoom);
}

inline API_AttributeIndex ACAPI_CreateAttributeIndex (Int32 index)
{
    return index;
}

inline GSErrCode ACAPI_ProjectOperation_Quit (Int32 magicCode)
{
    Int64 magicCode64 = magicCode;
    return ACAPI_Automate (APIDo_QuitID, reinterpret_cast<void*> (magicCode64));
}

inline GSErrCode ACAPI_ProjectOperation_Project (API_ProjectInfo* projectInfo)
{
    return ACAPI_Environment (APIEnv_ProjectID, projectInfo);
}

inline GSErrCode ACAPI_ProjectOperation_ReloadLibraries ()
{
    return ACAPI_Automate (APIDo_ReloadLibrariesID);
}

inline GSErrCode ACAPI_ProjectOperation_Publish (const API_PublishPars* publishPars, const GS::Array<API_Guid>* selectedLinks = nullptr)
{
    return ACAPI_Automate (APIDo_PublishID, (void*) publishPars, (void*) selectedLinks);
}

inline GSErrCode ACAPI_ProjectOperation_Open (const API_FileOpenPars* fileOpenPars)
{
    return ACAPI_Automate (APIDo_OpenID, (void*) fileOpenPars);
}

inline GSErrCode ACAPI_ProjectOperation_NewProject (const API_NewProjectPars* newProjectPars)
{
    return ACAPI_Automate (APIDo_NewProjectID, (void*) newProjectPars);
}

inline GSErrCode ACAPI_ProjectOperation_Close ()
{
    return ACAPI_Automate (APIDo_CloseID);
}

inline GSErrCode ACAPI_ProjectOperation_Save ()
{
    return ACAPI_Automate (APIDo_SaveID);
}

inline GSErrCode ACAPI_ProjectOperation_Save (const API_FileSavePars* fileSavePars, const API_SavePars_Ifc* formatPars)
{
    return ACAPI_Automate (APIDo_SaveID, (void*) fileSavePars, (void*) formatPars);
}

inline GSErrCode ACAPI_ProjectOperation_Save (const API_FileSavePars* fileSavePars, const API_SavePars_Archive* formatPars)
{
    return ACAPI_Automate (APIDo_SaveID, (void*) fileSavePars, (void*) formatPars);
}

inline GSErrCode ACAPI_ProjectOperation_Save (const API_FileSavePars* fileSavePars, const API_SavePars_Picture* formatPars)
{
    return ACAPI_Automate (APIDo_SaveID, (void*) fileSavePars, (void*) formatPars);
}

// Pre-27 Save-As: APIDo_SaveID takes the target file as par1 (API_FileSavePars*).
inline GSErrCode ACAPI_ProjectOperation_Save (const API_FileSavePars* fileSavePars)
{
    return ACAPI_Automate (APIDo_SaveID, (void*) fileSavePars);
}

inline GSErrCode ACAPI_ProjectOperation_Print (const API_PrintPars* printPars)
{
    return ACAPI_Automate (APIDo_PrintID, (void*) printPars);
}

inline GSErrCode ACAPI_ProjectOperation_GetPrinterPars (API_PrintPars* printPars)
{
    return ACAPI_Environment (APIEnv_GetPrinterParsID, printPars);
}

inline GSErrCode ACAPI_ProjectOperation_GetMiscAppInfo (API_MiscAppInfo* miscAppInfo)
{
    return ACAPI_Environment (APIEnv_GetMiscAppInfoID, miscAppInfo);
}

inline GSErrCode ACAPI_ProjectOperation_GetMiscPrinterInfo (API_MiscPrinterInfo* miscPrinterInfo)
{
    return ACAPI_Environment (APIEnv_GetMiscPrinterInfoID, miscPrinterInfo);
}

inline GSErrCode ACAPI_ProjectOperation_GetMiscPlotterInfo (API_MiscPlotterInfo* miscPlotterInfo)
{
    return ACAPI_Environment (APIEnv_GetMiscPlotterInfoID, miscPlotterInfo);
}

inline GSErrCode ACAPI_View_Zoom (API_Box* zoomBox = nullptr, API_Rect* zoomRect = nullptr, API_Tranmat* tranmat = nullptr)
{
    return ACAPI_Automate (APIDo_ZoomID, (void*) zoomBox, (void*) zoomRect, (void*) tranmat);
}

// The rendering scene calls of AC27+ (ACAPI_Rendering.h), on the pre-27 dispatchers:
// APIEnv_GetRenderingSceneNamesID and APIEnv_SetCurrentRenderingSceneID of
// APIdefs_Environment.h, APIDo_PhotoRenderID of APIdefs_Automate.h (par2, the
// print parameters, is optional there too).
inline GSErrCode ACAPI_Rendering_GetRenderingSceneNames (GS::Array<GS::UniString>* sceneNames)
{
    return ACAPI_Environment (APIEnv_GetRenderingSceneNamesID, (void*) sceneNames);
}

inline GSErrCode ACAPI_Rendering_SetCurrentRenderingScene (const GS::UniString* sceneName)
{
    return ACAPI_Environment (APIEnv_SetCurrentRenderingSceneID, (void*) sceneName);
}

inline GSErrCode ACAPI_Rendering_PhotoRender (const API_PhotoRenderPars* photoRenderPars, const API_PrintPars* printPars = nullptr)
{
    return ACAPI_Automate (APIDo_PhotoRenderID, (void*) photoRenderPars, (void*) printPars);
}

// The rendering settings calls of AC27+ (ACAPI_Rendering.h), on the pre-27 dispatcher:
// APIEnv_GetRenderingSetsID and APIEnv_ChangeRenderingSetsID of APIdefs_Environment.h
// take the settings structure (API_RendImage for APIRendSet_ImageID, API_RendEffects for
// APIRendSet_EffectsID) as par1 and the settings type as par2, by value cast to a pointer
// (as the AC27 ACAPI_MigrationHeader.hpp reads it back); the get form takes the scene
// name as par3, nullptr being the current scene.
inline GSErrCode ACAPI_Rendering_GetRenderingSets (void* rendInfo, API_RendSetTypeID rendSetType, const GS::UniString* sceneName = nullptr)
{
    return ACAPI_Environment (APIEnv_GetRenderingSetsID, rendInfo, (void*) (GS::IntPtr) rendSetType, (void*) sceneName);
}

inline GSErrCode ACAPI_Rendering_ChangeRenderingSets (const void* rendInfo, API_RendSetTypeID rendSetType)
{
    return ACAPI_Environment (APIEnv_ChangeRenderingSetsID, (void*) rendInfo, (void*) (GS::IntPtr) rendSetType);
}

inline GSErrCode ACAPI_View_ZoomToElements (const GS::Array<API_Guid>* elemIds)
{
    return ACAPI_Automate (APIDo_ZoomToElementsID, (void*) elemIds);
}

// Show Selection in 3D / Show All in 3D (APIdefs_Automate.h) take no parameters.
inline GSErrCode ACAPI_View_ShowSelectionIn3D ()
{
    return ACAPI_Automate (APIDo_ShowSelectionIn3DID);
}

inline GSErrCode ACAPI_View_ShowAllIn3D ()
{
    return ACAPI_Automate (APIDo_ShowAllIn3DID);
}

// 3D styles (APIdefs_Environment.h): par1 the style names, par2 the current one.
inline GSErrCode ACAPI_View_Get3DStyleList (GS::Array<GS::UniString>* styles, GS::UniString* current)
{
    return ACAPI_Environment (APIEnv_Get3DStyleListID, (void*) styles, (void*) current);
}

// APIDo_ZoomToSelectedID takes no parameters (APIdefs_Automate.h: "par1: --- par2: ---").
inline GSErrCode ACAPI_View_ZoomToSelected ()
{
    return ACAPI_Automate (APIDo_ZoomToSelectedID);
}

inline GSErrCode ACAPI_View_SetZoom (API_Box* zoomBox = nullptr, API_Tranmat* tranmat = nullptr)
{
    return ACAPI_Database (APIDb_SetZoomID, (void*) zoomBox, (void*) tranmat);
}

inline GSErrCode ACAPI_View_ResetZoom (short* numOfStepsBack)
{
    return ACAPI_Database (APIDb_ReSetZoomID, (void*) numOfStepsBack);
}

inline GSErrCode ACAPI_AutoText_GetAutoTexts (GS::Array<GS::ArrayFB<GS::UniString, 3>>* autotexts, API_AutotextType autotextType)
{
    return ACAPI_Goodies (APIAny_GetAutoTextsID, autotexts, (void*) (GS::IntPtr) autotextType);
}

inline GSErrCode ACAPI_AutoText_SetAnAutoText (const GS::UniString* autotextDbKey = nullptr, const GS::UniString* autotextValue = nullptr)
{
    return ACAPI_Goodies (APIAny_SetAnAutoTextID, (void*) autotextDbKey, (void*) autotextValue);
}

inline GSErrCode ACAPI_AutoText_CreateAnAutoText (const API_Guid* autotextDbKey, const char* autotextKey)
{
    return ACAPI_Goodies (APIAny_CreateAnAutoTextID, (void*) autotextDbKey, (void*) autotextKey);
}

inline GSErrCode ACAPI_AutoText_DeleteAnAutoText (const char* dbKey)
{
    return ACAPI_Goodies (APIAny_DeleteAnAutoTextID, (void*) dbKey);
}

// Before Archicad 27 the text measuring functions are Goodies: par1 the input, par2 the result.
inline GSErrCode ACAPI_Element_GetTextLineLength (API_TextLinePars* textLinePars, double* length)
{
    return ACAPI_Goodies (APIAny_GetTextLineLengthID, textLinePars, length);
}

inline GSErrCode ACAPI_Element_GetTextSizeFactor (short* fontIndex, double* textSizeFactor)
{
    return ACAPI_Goodies (APIAny_GetTextSizeFactorID, fontIndex, textSizeFactor);
}

// APIAny_GetPropertyAutoTextKeyTableID exists in APIdefs_Goodies.h from AC25 on: par1 is the
// element guid (APINULLGuid for the keys common to every element), par2 the name -> key table.
inline GSErrCode ACAPI_AutoText_GetPropertyAutoTextKeyTable (API_Guid* guid, GS::HashTable<GS::UniString, GS::UniString>* keyGuidTable)
{
    return ACAPI_Goodies (APIAny_GetPropertyAutoTextKeyTableID, (void*) guid, (void*) keyGuidTable);
}

inline GSErrCode ACAPI_AutoText_GetAutoTextKeys (char*** keys, char*** values)
{
    return ACAPI_Goodies (APIAny_GetAutoTextKeysID, (void*) keys, (void*) values);
}

inline GSErrCode ACAPI_AutoText_InterpretAutoText (const GS::UniString* autotext, const API_Guid* guid, GS::UniString* value)
{
    return ACAPI_Goodies (APIAny_InterpretAutoTextID, (void*) autotext, (void*) guid, (void*) value);
}

// The unplaced-node flag (APIdefs_Database.h): AC26 takes it as par2 of
// APIDb_GetHotlinkNodeID and par3 of APIDb_GetHotlinkNodesID; AC25 has neither
// (par2 is "---" and the node list respectively), so on 25 the flag is accepted
// for the callers' sake and dropped, and an unplaced node cannot be read.
inline GSErrCode ACAPI_Hotlink_GetHotlinkNode (API_HotlinkNode* hotlinkNode, bool* enableUnplaced = nullptr)
{
#ifdef ServerMainVers_2600
    return ACAPI_Database (APIDb_GetHotlinkNodeID, hotlinkNode, enableUnplaced);
#else
    (void) enableUnplaced;
    return ACAPI_Database (APIDb_GetHotlinkNodeID, hotlinkNode);
#endif
}

inline GSErrCode ACAPI_Hotlink_GetHotlinkRootNodeGuid (const API_HotlinkTypeID* type, API_Guid* rootNodeGuid)
{
    return ACAPI_Database (APIDb_GetHotlinkRootNodeGuidID, (void*) type, (void*) rootNodeGuid);
}

inline GSErrCode ACAPI_Hotlink_GetHotlinkNodeTree (const API_Guid* hotlinkNodeGuid, GS::HashTable<API_Guid, GS::Array<API_Guid>>* hotlinkNodeTree)
{
    return ACAPI_Database (APIDb_GetHotlinkNodeTreeID, (void*) hotlinkNodeGuid, (void*) hotlinkNodeTree);
}

// APIDb_GetHotlinkProxyElementTableID: par1 the instance guid, par2 the
// proxy -> source element table, as AC27's ACAPI_Hotlink_GetHotlinkProxyElementTable.
inline GSErrCode ACAPI_Hotlink_GetHotlinkProxyElementTable (const API_Guid* hotlinkGuid, GS::HashTable<API_Guid, API_Guid>* proxyElementTable)
{
    return ACAPI_Database (APIDb_GetHotlinkProxyElementTableID, (void*) hotlinkGuid, (void*) proxyElementTable);
}

inline GSErrCode ACAPI_Hotlink_CreateHotlinkNode (API_HotlinkNode* hotlinkNode)
{
    return ACAPI_Database (APIDb_CreateHotlinkNodeID, hotlinkNode);
}

inline GSErrCode ACAPI_Hotlink_GetHotlinkNodes (const API_HotlinkTypeID* type, GS::Array<API_Guid>* nodeRefList, bool* enableUnplaced = nullptr)
{
#ifdef ServerMainVers_2600
    return ACAPI_Database (APIDb_GetHotlinkNodesID, (void*) type, (void*) nodeRefList, (void*) enableUnplaced);
#else
    (void) enableUnplaced;
    return ACAPI_Database (APIDb_GetHotlinkNodesID, (void*) type, (void*) nodeRefList);
#endif
}

inline GSErrCode ACAPI_Hotlink_ModifyHotlinkNode (API_HotlinkNode* hotlinkNode)
{
    return ACAPI_Database (APIDb_ModifyHotlinkNodeID, hotlinkNode);
}

// APIDb_UpdateHotlinkCacheID takes the node guid as par1 and an optional
// API_HotlinkCacheGenerator as par2 (APIdefs_Database.h). The add-on never
// generates content, so par2 is left out here and the cache is re-read from
// the source file; AC27's ACAPI_Hotlink_UpdateHotlinkCache defaults it the same way.
inline GSErrCode ACAPI_Hotlink_UpdateHotlinkCache (const API_Guid* hotlinkNodeGuid)
{
    return ACAPI_Database (APIDb_UpdateHotlinkCacheID, (void*) hotlinkNodeGuid);
}

// APIDb_BreakHotlinkNodeID and APIDb_DeleteHotlinkNodeID take the node guid as
// par1 (APIdefs_Database.h), the same argument as AC27's
// ACAPI_Hotlink_BreakHotlinkNode and ACAPI_Hotlink_DeleteHotlinkNode.
inline GSErrCode ACAPI_Hotlink_BreakHotlinkNode (const API_Guid* hotlinkNodeGuid)
{
    return ACAPI_Database (APIDb_BreakHotlinkNodeID, (void*) hotlinkNodeGuid);
}

inline GSErrCode ACAPI_Hotlink_DeleteHotlinkNode (const API_Guid* hotlinkNodeGuid)
{
    return ACAPI_Database (APIDb_DeleteHotlinkNodeID, (void*) hotlinkNodeGuid);
}

// APIDb_GetHotlinkInstancesID (APIdefs_Database.h): par1 is the node guid,
// par2 receives the API_HotlinkType elements placed from that node.
inline GSErrCode ACAPI_Hotlink_GetHotlinkInstances (const API_Guid* hotlinkNodeGuid, GS::Array<API_Guid>* elementRefList)
{
    return ACAPI_Database (APIDb_GetHotlinkInstancesID, (void*) hotlinkNodeGuid, (void*) elementRefList);
}

inline GSErrCode ACAPI_Navigator_GetNavigatorSetNum (Int32* setNum)
{
    return ACAPI_Navigator (APINavigator_GetNavigatorSetNumID, setNum);
}

inline GSErrCode ACAPI_Navigator_GetNavigatorSet (API_NavigatorSet* navigatorSet, Int32* index = nullptr)
{
    return ACAPI_Navigator (APINavigator_GetNavigatorSetID, navigatorSet, index);
}

inline GSErrCode ACAPI_Navigator_GetNavigatorView (API_NavigatorItem* navigatorItem, API_NavigatorView* navigatorView)
{
    return ACAPI_Navigator (APINavigator_GetNavigatorViewID, navigatorItem, navigatorView);
}

inline GSErrCode ACAPI_Navigator_ChangeNavigatorView (API_NavigatorItem* navigatorItem, API_NavigatorView* navigatorView)
{
    return ACAPI_Navigator (APINavigator_ChangeNavigatorViewID, navigatorItem, navigatorView);
}

inline GSErrCode ACAPI_Navigator_NewNavigatorView (API_NavigatorItem* navigatorItem, API_NavigatorView* navigatorView, const GS::Guid* parent = nullptr, const GS::Guid* /*previousSibling*/ = nullptr)
{
    return ACAPI_Navigator (APINavigator_NewNavigatorViewID, navigatorItem, navigatorView, const_cast<GS::Guid*> (parent));
}

inline GSErrCode ACAPI_Navigator_GetNavigatorChildrenItems (API_NavigatorItem* item, GS::Array<API_NavigatorItem>* items)
{
    return ACAPI_Navigator (APINavigator_GetNavigatorChildrenItemsID, item, nullptr, items);
}

inline GSErrCode ACAPI_Navigator_GetNavigatorParentItem (const API_Guid* guid, API_NavigatorItem* parent)
{
    return ACAPI_Navigator (APINavigator_GetNavigatorParentItemID, (void*) guid, parent);
}

inline GSErrCode ACAPI_Navigator_GetNavigatorChildNum (API_NavigatorItem* parent, Int32* num)
{
    return ACAPI_Navigator (APINavigator_GetNavigatorChildNumID, parent, num);
}

inline GSErrCode ACAPI_View_Redraw ()
{
    return ACAPI_Automate (APIDo_RedrawID);
}

inline GSErrCode ACAPI_Element_UI2ElemPriority (GS::Int32* uiPriority, GS::Int32* elemPriority)
{
    return ACAPI_Goodies (APIAny_UI2ElemPriorityID, uiPriority, elemPriority);
}

inline GSErrCode ACAPI_Element_Elem2UIPriority (GS::Int32* elemPriority, GS::Int32* uiPriority)
{
    return ACAPI_Goodies (APIAny_Elem2UIPriorityID, elemPriority, uiPriority);
}

inline GSErrCode ACAPI_Element_ElemHasVisibleSkin (const API_Guid* elemGuid, const API_StructureDisplay* structure, bool* result)
{
    return ACAPI_Goodies (APIAny_ElemHasVisibleSkinID, (void*) elemGuid, (void*) structure, result);
}

// The goodie behind ACAPI_CurtainWall_GetCWAbsoluteBottom before AC27: par1 is the guid of
// the curtain wall or its subelement, par2 the bottom.
inline GSErrCode ACAPI_CurtainWall_GetCWAbsoluteBottom (const API_Guid* guid, double* bottom)
{
    return ACAPI_Goodies (APIAny_GetCWAbsoluteBottomID, (void*) guid, bottom);
}

inline GSErrCode ACAPI_CurtainWall_GetCWHeight (const API_Guid* guid, double* height)
{
    return ACAPI_Goodies (APIAny_GetCWHeightID, (void*) guid, height);
}

inline GSErrCode ACAPI_LibraryManagement_GetLibraries (GS::Array<API_LibraryInfo>* activeLibs, Int32* embeddedLibraryIndex = nullptr)
{
    return ACAPI_Environment (APIEnv_GetLibrariesID, activeLibs, embeddedLibraryIndex);
}

inline GSErrCode ACAPI_LibraryManagement_SetLibraries (const GS::Array<API_LibraryInfo>* activeLibs)
{
    return ACAPI_Environment (APIEnv_SetLibrariesID, (void*) activeLibs);
}

inline GSErrCode ACAPI_LibraryManagement_GetGDLDate (Int32* date)
{
    return ACAPI_Environment (APIEnv_GetGDLDateID, date);
}

inline GSErrCode ACAPI_LibraryManagement_ChangeGDLDate (Int32* date)
{
    return ACAPI_Environment (APIEnv_ChangeGDLDateID, date);
}

inline GSErrCode ACAPI_LibraryManagement_CheckLibraries ()
{
    return ACAPI_Environment (APIEnv_CheckLibrariesID, nullptr);
}

inline GSErrCode ACAPI_LibraryManagement_ResetLibraries ()
{
    return ACAPI_Environment (APIEnv_ResetLibrariesID, nullptr);
}

inline GSErrCode ACAPI_LibraryManagement_CreateFolderInLibrary (const IO::Location* newFolderLocationInLibrary)
{
    return ACAPI_Environment (APIEnv_CreateFolderInLibraryID, (void*) newFolderLocationInLibrary);
}

inline GSErrCode ACAPI_LibraryManagement_CopyFilesIntoLibrary (const IO::Location* targetFolderLocationInLibrary, const GS::Array<IO::Location>* filesToCopy, const bool* overwriteIfExists)
{
    return ACAPI_Environment (APIEnv_CopyFilesIntoLibraryID, (void*) targetFolderLocationInLibrary, (void*) filesToCopy, (void*) overwriteIfExists);
}

inline GSErrCode ACAPI_ProjectOperation_SaveAsModuleFile (const IO::Location* location, GS::Array<API_Elem_Head>* elemHead = nullptr)
{
    // AC25/26 take the element list as a handle (APIDo_SaveAsModuleFileID par2:
    // API_Elem_Head**); the selection form is what this shim supports.
    if (elemHead != nullptr && !elemHead->IsEmpty ()) {
        return APIERR_BADPARS;
    }
    return ACAPI_Automate (APIDo_SaveAsModuleFileID, (void*) location);
}

// The AC25/26 forms of the AC27 ACAPI_UserInput_* neig filter functions (APIdefs_Interface.h):
// APIIo_InitNeigFilterID  par1: API_NeigFilter*  par2: API_InitNeigFilterID
// APIIo_SetNeigFilterID   par1: API_NeigFilter*  par2: API_NeigID
// APIIo_ClearNeigFilterID par1: API_NeigFilter*  par2: API_NeigID
// The second parameter is passed by value, cast to a pointer, like the other by-value parameters here.
inline GSErrCode ACAPI_UserInput_InitNeigFilter (API_NeigFilter* neigFilter, API_InitNeigFilterID initNeigFilterID)
{
    return ACAPI_Interface (APIIo_InitNeigFilterID, neigFilter, (void*) (GS::IntPtr) initNeigFilterID);
}

inline GSErrCode ACAPI_UserInput_SetNeigFilter (API_NeigFilter* neigFilter, API_NeigID neigID)
{
    return ACAPI_Interface (APIIo_SetNeigFilterID, neigFilter, (void*) (GS::IntPtr) neigID);
}

inline GSErrCode ACAPI_UserInput_ClearNeigFilter (API_NeigFilter* neigFilter, API_NeigID neigID)
{
    return ACAPI_Interface (APIIo_ClearNeigFilterID, neigFilter, (void*) (GS::IntPtr) neigID);
}

// The AC25/26 forms of the AC27 ACAPI_UserInput_* drawing constraint functions (APIdefs_Interface.h):
// APIIo_SetConstraintID   par1: API_ConstraintPars*
// APIIo_ResetConstraintID par1: ---
inline GSErrCode ACAPI_UserInput_SetConstraint (API_ConstraintPars* constraintPars)
{
    return ACAPI_Interface (APIIo_SetConstraintID, constraintPars);
}

inline GSErrCode ACAPI_UserInput_ResetConstraint ()
{
    return ACAPI_Interface (APIIo_ResetConstraintID);
}

// The AC25/26 forms of the AC27 ACAPI_UserInput_* input functions (APIdefs_Interface.h):
// APIIo_GetPointID       par1: API_GetPointType*   par2: [RubberLineInfoProc*]   par3: [Get3DComponentProc*]
// APIIo_GetLineID        par1: API_GetLineType*    par2: [RubberLineInfoProc*]
// APIIo_GetPolyID        par1: API_GetPolyType*    par2: [API_RubberPolyCallbacks*]
// APIIo_DrawRubberLineID par1: API_RubberLineType*
inline GSErrCode ACAPI_UserInput_GetPoint (API_GetPointType* pointInfo, RubberLineInfoProc* rubberLineInfoProc = nullptr, Get3DComponentProc* get3DComponentProc = nullptr)
{
    return ACAPI_Interface (APIIo_GetPointID, pointInfo, (void*) rubberLineInfoProc, (void*) get3DComponentProc);
}

inline GSErrCode ACAPI_UserInput_GetLine (API_GetLineType* lineInfo, RubberLineInfoProc* rubberLineInfoProc = nullptr)
{
    return ACAPI_Interface (APIIo_GetLineID, lineInfo, (void*) rubberLineInfoProc);
}

inline GSErrCode ACAPI_UserInput_GetPoly (API_GetPolyType* polyInfo, API_RubberPolyCallbacks* rubberPolyCallbacks = nullptr)
{
    return ACAPI_Interface (APIIo_GetPolyID, polyInfo, (void*) rubberPolyCallbacks);
}

inline GSErrCode ACAPI_UserInput_DrawRubberLine (API_RubberLineType* rubberLine)
{
    return ACAPI_Interface (APIIo_DrawRubberLineID, rubberLine);
}

// APIIo_GetArcID         par1: API_GetArcType*     par2: [RubberLineInfoProc*]
// APIIo_DrawRubberArcID  par1: API_RubberArcType*
inline GSErrCode ACAPI_UserInput_GetArc (API_GetArcType* arcInfo, RubberLineInfoProc* rubberLineInfoProc = nullptr)
{
    return ACAPI_Interface (APIIo_GetArcID, arcInfo, (void*) rubberLineInfoProc);
}

inline GSErrCode ACAPI_UserInput_DrawRubberArc (API_RubberArcType* rubberArc)
{
    return ACAPI_Interface (APIIo_DrawRubberArcID, rubberArc);
}

// APIEnv_GetMagicWandSetsID par1: API_MagicWandInfo* (APIdefs_Environment.h)
inline GSErrCode ACAPI_UserInput_GetMagicWandSets (API_MagicWandInfo* magicWandInfo)
{
    return ACAPI_Environment (APIEnv_GetMagicWandSetsID, magicWandInfo);
}

inline GSErrCode ACAPI_Selection_GetSelectedElement (const API_Neig* apiNeig, API_Guid* apiGuid)
{
    return ACAPI_Goodies (APIAny_GetSelectedElementID, (void*) apiNeig, apiGuid);
}

inline GSErrCode ACAPI_Element_NeigToCoord (API_Neig* neig, API_Coord3D* coord3D, API_Coord3D* coord3DDocument = nullptr)
{
    return ACAPI_Goodies (APIAny_NeigToCoordID, neig, coord3D, coord3DDocument);
}

// APIIo_InitProcessWindowID takes the phase count as short*, AC27+ take an Int32*.
inline GSErrCode ACAPI_ProcessWindow_InitProcessWindow (const GS::UniString* title = nullptr, Int32* nPhase = nullptr, API_ProcessControlTypeID* processControlType = nullptr)
{
    short phaseCount = nPhase != nullptr ? static_cast<short> (*nPhase) : 0;
    return ACAPI_Interface (APIIo_InitProcessWindowID, const_cast<GS::UniString*> (title), nPhase != nullptr ? &phaseCount : nullptr, processControlType);
}

inline GSErrCode ACAPI_ProcessWindow_CloseProcessWindow ()
{
    return ACAPI_Interface (APIIo_CloseProcessWindowID);
}

inline GSErrCode ACAPI_ProcessWindow_SetNextProcessPhase (const GS::UniString* subtitle, Int32* maxval, bool* showPercent = nullptr)
{
    return ACAPI_Interface (APIIo_SetNextProcessPhaseID, const_cast<GS::UniString*> (subtitle), maxval, showPercent);
}

inline GSErrCode ACAPI_ProcessWindow_SetProcessValue (Int32* newval)
{
    return ACAPI_Interface (APIIo_SetProcessValueID, newval);
}

inline GSErrCode ACAPI_ProcessWindow_IsProcessCanceled ()
{
    return ACAPI_Interface (APIIo_IsProcessCanceledID);
}

// The AC25/26 forms of the AC27 ACAPI_CuttingPlane_* functions: par1 is the bool* (APIdefs_Interface.h).
inline GSErrCode ACAPI_CuttingPlane_Is3DCutawayEnabled (bool* param)
{
    return ACAPI_Interface (APIIo_Is3DCutawayEnabledID, param);
}

inline GSErrCode ACAPI_CuttingPlane_Set3DCutawayStatus (bool* param)
{
    return ACAPI_Interface (APIIo_Set3DCutawayStatusID, param);
}

inline GSErrCode ACAPI_CuttingPlane_IsCuttingPlanesVisible (bool* param)
{
    return ACAPI_Interface (APIIo_IsCuttingPlanesVisibleID, param);
}

inline GSErrCode ACAPI_CuttingPlane_SetCuttingPlanesVisibility (bool* param)
{
    return ACAPI_Interface (APIIo_SetCuttingPlanesVisibilityID, param);
}

inline GSErrCode ACAPI_ProjectSetting_GetStorySettings (API_StoryInfo* storyInfo)
{
    return ACAPI_Environment (APIEnv_GetStorySettingsID, storyInfo, nullptr);
}

inline GSErrCode ACAPI_ProjectSetting_ChangeStorySettings (API_StoryCmdType* storyCmd)
{
    return ACAPI_Environment (APIEnv_ChangeStorySettingsID, storyCmd, nullptr);
}

inline GSErrCode ACAPI_LibraryPart_Get (API_LibPart* libpart)
{
    return ACAPI_LibPart_Get (libpart);
}

inline GSErrCode ACAPI_LibraryPart_Search (API_LibPart* ancestor, bool createIfMissing, bool onlyPlaceable = false)
{
    return ACAPI_LibPart_Search (ancestor, createIfMissing, onlyPlaceable);
}

inline GSErrCode ACAPI_LibraryPart_PatternSearch (const API_LibPart* ancestor, const GS::UniString& pattern, API_LibPart result[50], Int32* numFound)
{
    return ACAPI_LibPart_PatternSearch (ancestor, pattern, result, numFound);
}

inline GSErrCode ACAPI_LibraryPart_OpenParameters (API_ParamOwnerType* paramOwner)
{
    return ACAPI_Goodies (APIAny_OpenParametersID, paramOwner);
}

inline GSErrCode ACAPI_LibraryPart_GetActParameters (API_GetParamsType* theParams)
{
    return ACAPI_Goodies (APIAny_GetActParametersID, theParams);
}

inline GSErrCode ACAPI_LibraryManagement_UsableGDLString (const char* str)
{
    return ACAPI_Goodies (APIAny_UsableGDLStringID, (void*) str);
}

inline GSErrCode ACAPI_LibraryPart_ChangeAParameter (API_ChangeParamType* changeParamType)
{
    return ACAPI_Goodies (APIAny_ChangeAParameterID, changeParamType);
}

inline GSErrCode ACAPI_LibraryPart_CloseParameters ()
{
    return ACAPI_Goodies (APIAny_CloseParametersID);
}

inline GSErrCode ACAPI_LibraryPart_GetBuiltInLibpartUnId (short resId, char* unId)
{
    return ACAPI_Goodies (APIAny_GetBuiltInLibpartUnIdID, (void*)(Int64)resId, unId);
}

inline GSErrCode ACAPI_LibraryPart_GetDetails (Int32 libInd, API_LibPartDetails* details)
{
    return ACAPI_LibPart_GetDetails (libInd, details);
}

inline GSErrCode ACAPI_LibraryPart_CheckLibPartSubtypeOf (const char* successorUnIDStr, const char* predecessorUnIDStr)
{
    return ACAPI_Goodies (APIAny_CheckLibPartSubtypeOfID, const_cast<char*> (successorUnIDStr), const_cast<char*> (predecessorUnIDStr));
}

inline GSErrCode ACAPI_LibraryPart_CheckLibPartSubtypeOfbyMain (const char* successorUnIDStr, const char* predecessorUnIDStr)
{
    return ACAPI_Goodies (APIAny_CheckLibPartSubtypeOfbyMainID, const_cast<char*> (successorUnIDStr), const_cast<char*> (predecessorUnIDStr));
}

inline GSErrCode ACAPI_LibraryPart_GetLibPartToolVariation (API_LibPart* libPart, API_ToolBoxItem* toolboxItem)
{
    return ACAPI_Goodies (APIAny_GetLibPartToolVariationID, libPart, toolboxItem);
}

inline GSErrCode ACAPI_LibraryPart_GetElemLibPartUnId (API_Elem_Head* elemHead, char* lpfUnId)
{
    return ACAPI_Goodies (APIAny_GetElemLibPartUnIdID, elemHead, lpfUnId);
}

inline GSErrCode ACAPI_Element_GetElemCreatorToolUnId (API_Elem_Head* elemHead, char* unIDStr)
{
    return ACAPI_Goodies (APIAny_GetElemCreatorToolUnIdID, elemHead, unIDStr);
}

inline GSErrCode ACAPI_Element_GetElementInfoString (const API_Guid* elementGuid, GS::UniString* infoString)
{
    return ACAPI_Database (APIDb_GetElementInfoStringID, (void*) elementGuid, infoString);
}

inline GSErrCode ACAPI_Element_ChangeElementInfoString (const API_Guid* elementGuid, const GS::UniString* infoString)
{
    return ACAPI_Database (APIDb_ChangeElementInfoStringID, (void*) elementGuid, (void*) infoString);
}

inline GSErrCode ACAPI_Element_GetCompoundInfoString (const API_Guid* elementGuid, GS::UniString* infoString)
{
    return ACAPI_Database (APIDb_GetCompoundInfoStringID, (void*) elementGuid, infoString);
}

inline GSErrCode ACAPI_LibraryPart_GetUnloadedLibpartName (const API_Guid* guid, GS::UniString* name)
{
    return ACAPI_Goodies (APIAny_GetUnloadedLibpartNameID, (void*) guid, name);
}

inline GSErrCode ACAPI_LibraryPart_GetLibPartUnIDStr (const IO::Location* location, char* libPartUnId)
{
    return ACAPI_Environment (APIEnv_GetLibPartUnIDStrID, (void*) location, libPartUnId);
}

inline GSErrCode ACAPI_LibraryPart_GetLibPartRefGuid (const IO::Location* location, API_Guid* guid)
{
    return ACAPI_Environment (APIEnv_GetLibPartRefGuidID, (void*) location, guid);
}

inline GSErrCode ACAPI_LibraryPart_GetLibPartLockStatus (const IO::Location* location, API_LockableStatus* status, IO::Location* userCacheLibPartLocation = nullptr)
{
    return ACAPI_Environment (APIEnv_GetLibPartLockStatusID, (void*) location, status, userCacheLibPartLocation);
}

inline GSErrCode ACAPI_LibraryPart_CompareLibPartUnIds (const char* unIDStr1, const char* unIDStr2)
{
    return ACAPI_Goodies (APIAny_CompareLibPartUnIdsID, (void*) unIDStr1, (void*) unIDStr2);
}

inline bool ACAPI_Teamwork_IsServerLibPart (const IO::Location& location)
{
    return ACAPI_TeamworkControl_IsServerLibPart (location);
}

inline GSErrCode ACAPI_LibraryPart_GetSectionList (Int32 libInd, Int32* nSection, API_LibPartSection*** sections)
{
    return ACAPI_LibPart_GetSectionList (libInd, nSection, sections);
}

inline GSErrCode ACAPI_LibraryPart_GetSection (Int32 libInd, API_LibPartSection* section, GSHandle* sectionHdl, GS::UniString* sectionStr, GS::UniString* password = nullptr)
{
    return ACAPI_LibPart_GetSection (libInd, section, sectionHdl, sectionStr, password);
}

inline GSErrCode ACAPI_LibraryPart_GetLastValidEmbeddedLPName (GS::UniString* name, IO::Location* location)
{
    return ACAPI_Interface (APIIo_GetLastValidEmbeddedLPNameID, name, location);
}

inline GSErrCode ACAPI_LibraryManagement_RunGDLParScript (const API_Elem_Head* elemHead, UInt32 mask = 0)
{
    return ACAPI_Goodies (APIAny_RunGDLParScriptID, (void*) elemHead, (void*) (GS::IntPtr) mask);
}

inline GSErrCode ACAPI_Navigator_GetNavigatorItem (const API_Guid* par1, API_NavigatorItem* par2)
{
    return ACAPI_Navigator (APINavigator_GetNavigatorItemID, (void*) par1, (void*) par2);
}

inline GSErrCode ACAPI_Navigator_CloneProjectMapItemToViewMap (const API_Guid* sourceItemId, const API_Guid* parentItemId, API_Guid* createdItemId)
{
    return ACAPI_Navigator (APINavigator_CloneProjectMapItemToViewMapID,
                            const_cast<API_Guid*> (sourceItemId),
                            const_cast<API_Guid*> (parentItemId),
                            createdItemId);
}

inline GSErrCode ACAPI_Database_ChangeCurrentDatabase (API_DatabaseInfo* par1)
{
    return ACAPI_Database (APIDb_ChangeCurrentDatabaseID, (void*) par1);
}

inline GSErrCode ACAPI_Database_GetCurrentDatabase (API_DatabaseInfo* par1)
{
    return ACAPI_Database (APIDb_GetCurrentDatabaseID, (void*) par1);
}

inline GSErrCode ACAPI_Window_GetDatabaseInfo (API_DatabaseInfo* par1)
{
    return ACAPI_Database (APIDb_GetDatabaseInfoID, (void*) par1, nullptr);
}

inline GSErrCode ACAPI_Database_GetContainingDatabase (const API_Guid* elemGuid, API_DatabaseInfo* dbInfo)
{
    return ACAPI_Database (APIDb_GetContainingDatabaseID, const_cast<API_Guid*> (elemGuid), dbInfo);
}

inline GSErrCode ACAPI_Navigator_SearchNavigatorItem (API_NavigatorItem* item, GS::Array<API_NavigatorItem>* items)
{
    return ACAPI_Navigator (APINavigator_SearchNavigatorItemID, item, nullptr, items);
}

inline GSErrCode ACAPI_Navigator_ChangeNavigatorItem (API_NavigatorItem* item)
{
    return ACAPI_Navigator (APINavigator_ChangeNavigatorItemID, item);
}

inline GSErrCode ACAPI_Navigator_SetNavigatorItemPosition (const GS::Guid* source, const GS::Guid* parent, const GS::Guid* child)
{
    return ACAPI_Navigator (APINavigator_SetNavigatorItemPositionID,
                            const_cast<GS::Guid*> (source),
                            const_cast<GS::Guid*> (parent),
                            const_cast<GS::Guid*> (child));
}

inline GSErrCode ACAPI_Navigator_DeleteNavigatorView (const API_Guid* viewGuid, const bool* silentMode)
{
    return ACAPI_Navigator (APINavigator_DeleteNavigatorViewID,
                            const_cast<API_Guid*> (viewGuid),
                            const_cast<bool*> (silentMode));
}

inline GSErrCode ACAPI_Navigator_DeleteNavigatorVPItem (const API_Guid* viewPointId)
{
    return ACAPI_Navigator (APINavigator_DeleteNavigatorVPItemID,
                            const_cast<API_Guid*> (viewPointId));
}

inline GSErrCode ACAPI_Database_DeleteDatabase (API_DatabaseInfo* databaseInfo)
{
    return ACAPI_Database (APIDb_DeleteDatabaseID, databaseInfo);
}

inline GSErrCode ACAPI_Element_GetExtent (API_Box* extent, API_DatabaseUnId* databaseUnId = nullptr)
{
    return ACAPI_Database (APIDb_GetExtentID, extent, databaseUnId);
}

inline GSErrCode ACAPI_Element_GetExtent3D (API_Box3D* extent3D)
{
    return ACAPI_Database (APIDb_GetExtent3DID, extent3D);
}

inline GSErrCode ACAPI_Navigator_GetLayoutBook (API_LayoutBook* book)
{
    return ACAPI_Database (APIDb_GetLayoutBookID, book);
}

// Drawing Manager data (APIdefs_Database.h): APIDb_CheckDrawingStatusID takes the drawing
// guid as par1 and the status as par2; APIDb_GetDrawingLinkID takes the drawing guid as par1
// and the API_DrawingLinkInfo to fill as par2.
inline GSErrCode ACAPI_Drawing_CheckDrawingStatus (API_Guid* drawingGuid, Int32* status)
{
    return ACAPI_Database (APIDb_CheckDrawingStatusID, drawingGuid, status);
}

inline GSErrCode ACAPI_Drawing_GetDrawingLink (const API_Guid* drawingGuid, API_DrawingLinkInfo* drawingLinkInfo)
{
    return ACAPI_Database (APIDb_GetDrawingLinkID, (void*) drawingGuid, drawingLinkInfo);
}

// The renovation filter functions of ACAPI_Renovation.h (AC27+) are the
// APIDb_*RenovationFilter* database functions (APIdefs_Database.h) and the
// APIAny_GetRenovationFilterNameID goodie before that; the parameters are the same.
inline GSErrCode ACAPI_Renovation_GetRenovationFilters (GS::Array<API_Guid>* renovationFilters)
{
    return ACAPI_Database (APIDb_GetRenovationFiltersID, (void*) renovationFilters);
}

inline GSErrCode ACAPI_Renovation_GetRenovationFilterName (const API_Guid* renovationFilterGuid, GS::UniString* name)
{
    return ACAPI_Goodies (APIAny_GetRenovationFilterNameID, (void*) renovationFilterGuid, (void*) name);
}

inline GSErrCode ACAPI_Renovation_GetActualRenovationFilter (API_Guid* renovationFilterGuid)
{
    return ACAPI_Database (APIDb_GetActualRenovationFilterID, (void*) renovationFilterGuid);
}

inline GSErrCode ACAPI_Renovation_SetActualRenovationFilter (const API_Guid* renovationFilterGuid)
{
    return ACAPI_Database (APIDb_SetActualRenovationFilterID, (void*) renovationFilterGuid);
}

// The ghost story settings of the floor plan (APIEnv_GetGhostStorySettingsID) and the
// ghost record of a database: before AC27 all four are ACAPI_Environment functions
// (APIEnv_GetGhostRecordID and its change/create pair).
inline GSErrCode ACAPI_View_GetGhostStorySettings (API_GhostStoryType* ghostStorySettings)
{
    return ACAPI_Environment (APIEnv_GetGhostStorySettingsID, ghostStorySettings);
}

inline GSErrCode ACAPI_View_GetGhostRecord (const API_DatabaseUnId* databaseUnId, API_GhostRecord* ghostRecord)
{
    return ACAPI_Environment (APIEnv_GetGhostRecordID, (void*) databaseUnId, ghostRecord);
}

inline GSErrCode ACAPI_View_ChangeGhostRecord (const API_GhostRecord* ghostRecord)
{
    return ACAPI_Environment (APIEnv_ChangeGhostRecordID, (void*) ghostRecord);
}

inline GSErrCode ACAPI_View_CreateGhostRecord (const API_GhostRecord* ghostRecord)
{
    return ACAPI_Environment (APIEnv_CreateGhostRecordID, (void*) ghostRecord);
}

// APIAny_GetPropertyExprReferenceStringID: par1 is the definition, par2 the reference string.
inline GSErrCode ACAPI_Property_GetPropertyExprReferenceString (const API_PropertyDefinition* propertyDefinition, GS::UniString* propertyReferenceString)
{
    return ACAPI_Goodies (APIAny_GetPropertyExprReferenceStringID, (void*) propertyDefinition, propertyReferenceString);
}

// APIAny_GetCWSubElemParamsID is the AC25/26 name of ACAPI_CurtainWall_GetCWSubElemParams:
// par1 is the guid of the curtain wall sub-element, par2 receives the parameter handle.
inline GSErrCode ACAPI_CurtainWall_GetCWSubElemParams (const API_Guid* guid, API_AddParType*** params)
{
    return ACAPI_Goodies (APIAny_GetCWSubElemParamsID, (void*) guid, params);
}

inline GSErrCode ACAPI_CurtainWall_IsCWPanelDegenerate (const API_Guid* guid, bool* isDegenerate)
{
    return ACAPI_Database (APIDb_IsCWPanelDegenerateID, const_cast<API_Guid*> (guid), isDegenerate);
}

// The AC25/26 forms of these calls, as the AC27 ACAPI_MigrationHeader.hpp maps them: the bools of
// APIEnv_ChangeMarkerDrawingEnabledID and APIDb_StoreViewSettingsID are passed by value in par1.
inline GSErrCode ACAPI_View_SetCurrent3DStyle (const GS::UniString* name)
{
    return ACAPI_Environment (APIEnv_SetCurrent3DStyleID, (void*) name);
}

inline GSErrCode ACAPI_Drawing_IsMarkerDrawingEnabled (bool* enabled)
{
    return ACAPI_Environment (APIEnv_IsMarkerDrawingEnabledID, enabled);
}

inline GSErrCode ACAPI_Drawing_ChangeMarkerDrawingEnabled (bool enabled)
{
    return ACAPI_Environment (APIEnv_ChangeMarkerDrawingEnabledID, reinterpret_cast<void*> (static_cast<GS::IntPtr> (enabled)));
}

inline GSErrCode ACAPI_View_StoreViewSettings (bool store)
{
    return ACAPI_Database (APIDb_StoreViewSettingsID, reinterpret_cast<void*> (static_cast<GS::IntPtr> (store)));
}

inline GSErrCode ACAPI_Conversion_ConvertPicture (API_PictureHandle* oldPict, API_PictureHandle* newPict)
{
    return ACAPI_Goodies (APIAny_ConvertPictureID, oldPict, newPict);
}

inline GSErrCode ACAPI_Conversion_ConvertMimePicture (API_MimePicture* mimePicture)
{
    return ACAPI_Goodies (APIAny_ConvertMimePictureID, mimePicture);
}

inline GSErrCode ACAPI_ProjectSetting_GetSplineMaxDist (API_TestSplineFit* splinePars, double* distance)
{
    return ACAPI_Goodies (APIAny_GetSplineMaxDistID, splinePars, distance);
}

#define ACAPI_DrawingPrimitive_ShapePrims ACAPI_Element_ShapePrims
#define ACAPI_CuttingPlane_GetCutPolygonInfo ACAPI_3D_GetCutPolygonInfo

#endif

#if defined(ServerMainVers_2600) && !defined(ServerMainVers_2700)
// Named ACAPI_Element_GetNoteKeywordForAutotextID in AC26; AC25 does not have it.
#define ACAPI_AutoText_GetNoteKeywordForAutotextID ACAPI_Element_GetNoteKeywordForAutotextID
#endif

#ifndef ServerMainVers_2600

inline GSErrCode ACAPI_IFC_GetIFCRelationshipData (API_IFCTranslatorIdentifier ifcTranslator, API_IFCRelationshipData ifcRelationshipData)
{
    return ACAPI_Goodies (APIAny_GetIFCRelationshipDataID, &ifcTranslator, &ifcRelationshipData);
}

inline GSErrCode ACAPI_IFC_GetIFCExportTranslatorsList (GS::Array<API_IFCTranslatorIdentifier>& ifcExportTranslators)
{
    return ACAPI_Goodies (APIAny_GetIFCExportTranslatorsListID, &ifcExportTranslators);
}

// Before AC26 the IFC GlobalId conversions are the APIAny_APIGuidToIFCGuidID and
// APIAny_IFCGuidToAPIGuidID goodies (APIdefs_Goodies.h): par1 is the input, par2 the output.
inline GSErrCode ACAPI_IFC_APIGuidToIFCGuid (const API_Guid& apiGuid, GS::UniString& ifcGuid)
{
    return ACAPI_Goodies (APIAny_APIGuidToIFCGuidID, (void*) &apiGuid, &ifcGuid);
}

inline GSErrCode ACAPI_IFC_IFCGuidToAPIGuid (const GS::UniString& ifcGuid, API_Guid& apiGuid)
{
    return ACAPI_Goodies (APIAny_IFCGuidToAPIGuidID, (void*) &ifcGuid, &apiGuid);
}

inline GSErrCode ACAPI_MarkUp_ExportToBCF (const IO::Location& bcfFileLoc, const GS::Array<API_Guid>& issueIds, const bool useExternalId, const bool alignBySurveyPoint)
{
    (void) alignBySurveyPoint;
    return ACAPI_MarkUp_ExportToBCF (bcfFileLoc, issueIds, useExternalId);
}

inline GSErrCode ACAPI_MarkUp_ImportFromBCF (const IO::Location& bcfFileLoc, const bool silentMode, APIIFCRelationshipDataProc* ifcRelationshipDataProc, const void* par1, const bool openMarkUpPalette, const bool alignBySurveyPoint)
{
    (void) alignBySurveyPoint;
    return ACAPI_MarkUp_ImportFromBCF (bcfFileLoc, silentMode, ifcRelationshipDataProc, par1, openMarkUpPalette);
}

#endif

/*
    Proposed workaround for functions that aren't normally compatible between versions,
    it'provides an unified approach and function output for different versions.
    TAPIR_ index should distinguish the overriden ones from GS vanilla's API.
*/

#ifndef ServerMainVers_2600
typedef enum
{
    APIMarkUpComponent_Creation = 0,
    APIMarkUpComponent_Highlight,
    APIMarkUpComponent_Deletion,
    APIMarkUpComponent_Modification
} API_MarkUpComponentTypeID;

static bool IsMarkUpComponentShowsAsCorrected (API_MarkUpComponentTypeID type)
{
    bool asCorrected = false;
    switch (type) {
        case APIMarkUpComponent_Creation:
        case APIMarkUpComponent_Highlight:
        case APIMarkUpComponent_Deletion:
            asCorrected = false;
            break;
        case APIMarkUpComponent_Modification:
            asCorrected = true;
            break;
    }
    return asCorrected;
}
#endif

inline GSErrCode TAPIR_MarkUp_AttachElements (const API_Guid& issueId, const GS::Array<API_Guid>& elemIds, API_MarkUpComponentTypeID type)
{
#ifdef ServerMainVers_2600
    return ACAPI_Markup_AttachElements (issueId, elemIds, type);
#else
    return ACAPI_Markup_AttachElements (issueId, elemIds, IsMarkUpComponentShowsAsCorrected (type));
#endif
}

inline GSErrCode TAPIR_MarkUp_GetAttachedElements (API_Guid issueId, API_MarkUpComponentTypeID attachType, GS::Array<API_Guid>& elemIds)
{
    GSErrCode err;
#ifdef ServerMainVers_2600
    err = ACAPI_Markup_GetAttachedElements (issueId, attachType, elemIds);
#else
    GS::Array<API_Guid> correctedElements;
    GS::Array<API_Guid> highlightedElements;
    err = ACAPI_Markup_GetAttachedElements (issueId, &correctedElements, &highlightedElements);
    elemIds = IsMarkUpComponentShowsAsCorrected (attachType) ? correctedElements : highlightedElements;
#endif
    return err;
}

#ifdef ServerMainVers_2600
inline API_ElemTypeID GetElemTypeId (const API_ElemType& elemType)
{
    return elemType.typeID;
}
#endif

inline API_ElemTypeID GetElemTypeId (const API_ElemTypeID& elemType)
{
    return elemType;
}

inline API_ElemTypeID GetElemTypeId (const API_Elem_Head& elemHead)
{
#ifdef ServerMainVers_2600
    return elemHead.type.typeID;
#else
    return elemHead.typeID;
#endif
}

inline void SetElemVariationId (API_Elem_Head& elemHead, API_ElemVariationID variationID)
{
#ifdef ServerMainVers_2600
    elemHead.type.variationID = variationID;
#else
    elemHead.variationID = variationID;
#endif
}

inline GSErrCode TAPIR_Element_AddClassificationItemDefault (const API_Elem_Head& elemHead, const API_Guid& itemGuid)
{
#ifdef ServerMainVers_2600
    return ACAPI_Element_AddClassificationItemDefault (elemHead.type, itemGuid);
#else
    return ACAPI_Element_AddClassificationItemDefault (elemHead.typeID, elemHead.variationID, itemGuid);
#endif
}

inline bool TAPIR_Element_IsClassificationItemVisibleDefault (const API_Elem_Head& elemHead, const API_Guid& itemGuid)
{
#ifdef ServerMainVers_2600
    return ACAPI_Element_IsClassificationItemVisibleDefault (elemHead.type, itemGuid);
#else
    return ACAPI_Element_IsClassificationItemVisibleDefault (elemHead.typeID, elemHead.variationID, itemGuid);
#endif
}

// The classification of the tool defaults of a plain element type (generic variation):
// since AC26 the API takes an API_ElemType, which an API_ElemTypeID converts to; before
// that the typeID and the variationID are separate arguments.
inline GSErrCode TAPIR_Element_GetClassificationInSystemDefault (API_ElemTypeID typeID, const API_Guid& systemGuid, API_ClassificationItem& item)
{
#ifdef ServerMainVers_2600
    return ACAPI_Element_GetClassificationInSystemDefault (typeID, systemGuid, item);
#else
    return ACAPI_Element_GetClassificationInSystemDefault (typeID, APIVarId_Generic, systemGuid, item);
#endif
}

inline GSErrCode TAPIR_Element_AddClassificationItemDefault (API_ElemTypeID typeID, const API_Guid& itemGuid)
{
#ifdef ServerMainVers_2600
    return ACAPI_Element_AddClassificationItemDefault (typeID, itemGuid);
#else
    return ACAPI_Element_AddClassificationItemDefault (typeID, APIVarId_Generic, itemGuid);
#endif
}

inline GSErrCode TAPIR_Element_RemoveClassificationItemDefault (API_ElemTypeID typeID, const API_Guid& itemGuid)
{
#ifdef ServerMainVers_2600
    return ACAPI_Element_RemoveClassificationItemDefault (typeID, itemGuid);
#else
    return ACAPI_Element_RemoveClassificationItemDefault (typeID, APIVarId_Generic, itemGuid);
#endif
}

// Every classification of the tool defaults of a plain element type, as (system, item) pairs.
inline GSErrCode TAPIR_Element_GetClassificationItemsDefault (API_ElemTypeID typeID, GS::Array<GS::Pair<API_Guid, API_Guid>>& systemItemPairs)
{
#ifdef ServerMainVers_2600
    return ACAPI_Element_GetClassificationItemsDefault (typeID, systemItemPairs);
#else
    return ACAPI_Element_GetClassificationItemsDefault (typeID, APIVarId_Generic, systemItemPairs);
#endif
}

// The property definitions and values of the tool defaults of a plain element type.
inline GSErrCode TAPIR_Element_GetPropertyDefinitionsOfDefaultElem (API_ElemTypeID typeID, API_PropertyDefinitionFilter filter, GS::Array<API_PropertyDefinition>& definitions)
{
#ifdef ServerMainVers_2600
    return ACAPI_Element_GetPropertyDefinitionsOfDefaultElem (typeID, filter, definitions);
#else
    return ACAPI_Element_GetPropertyDefinitionsOfDefaultElem (typeID, APIVarId_Generic, filter, definitions);
#endif
}

inline GSErrCode TAPIR_Element_GetPropertyValueOfDefaultElem (API_ElemTypeID typeID, const API_Guid& propertyDefinitionGuid, API_Property& property)
{
#ifdef ServerMainVers_2600
    return ACAPI_Element_GetPropertyValueOfDefaultElem (typeID, propertyDefinitionGuid, property);
#else
    return ACAPI_Element_GetPropertyValueOfDefaultElem (typeID, APIVarId_Generic, propertyDefinitionGuid, property);
#endif
}

inline GSErrCode TAPIR_Element_SetCategoryValueDefault (const API_Elem_Head& elemHead, const API_ElemCategoryValue& categoryValue)
{
#ifdef ServerMainVers_2700
    return ACAPI_Category_SetCategoryValueDefault (elemHead.type, categoryValue.category, categoryValue);
#else
#if defined ServerMainVers_2600
    return ACAPI_Element_SetCategoryValueDefault (elemHead.type, categoryValue.category, categoryValue);
#else
    return ACAPI_Element_SetCategoryValueDefault (elemHead.typeID, elemHead.variationID, categoryValue.category, categoryValue);
#endif
#endif
}

// The value of one element category in the tool defaults of an element type.
inline GSErrCode TAPIR_Element_GetCategoryValueDefault (API_ElemTypeID typeID, const API_ElemCategory& category, API_ElemCategoryValue& categoryValue)
{
#ifdef ServerMainVers_2700
    return ACAPI_Category_GetCategoryValueDefault (typeID, category, &categoryValue);
#else
#if defined ServerMainVers_2600
    return ACAPI_Element_GetCategoryValueDefault (typeID, category, &categoryValue);
#else
    return ACAPI_Element_GetCategoryValueDefault (typeID, APIVarId_Generic, category, &categoryValue);
#endif
#endif
}

// Sets the value of one element category in the tool defaults of an element type.
inline GSErrCode TAPIR_Element_SetCategoryValueDefault (API_ElemTypeID typeID, const API_ElemCategory& category, const API_ElemCategoryValue& categoryValue)
{
#ifdef ServerMainVers_2700
    return ACAPI_Category_SetCategoryValueDefault (typeID, category, categoryValue);
#else
#if defined ServerMainVers_2600
    return ACAPI_Element_SetCategoryValueDefault (typeID, category, categoryValue);
#else
    return ACAPI_Element_SetCategoryValueDefault (typeID, APIVarId_Generic, category, categoryValue);
#endif
#endif
}

inline GSErrCode TAPIR_Element_SetCategoryValue (const API_Guid& elemGuid, const API_ElemCategoryValue& categoryValue)
{
#ifdef ServerMainVers_2700
    return ACAPI_Category_SetCategoryValue (elemGuid, categoryValue.category, categoryValue);
#else
    return ACAPI_Element_SetCategoryValue (elemGuid, categoryValue.category, categoryValue);
#endif
}

// The category of an element (Structural Function, Position, Renovation Status ...) and its
// current value. The category is identified by its guid or its categoryID.
inline GSErrCode TAPIR_Element_GetCategoryValue (const API_Guid& elemGuid, const API_ElemCategory& category, API_ElemCategoryValue& categoryValue)
{
#ifdef ServerMainVers_2700
    return ACAPI_Category_GetCategoryValue (elemGuid, category, &categoryValue);
#else
    return ACAPI_Element_GetCategoryValue (elemGuid, category, &categoryValue);
#endif
}

// All element categories of the project, with their localized names.
inline GSErrCode TAPIR_GetElementCategories (GS::Array<API_ElemCategory>& categories)
{
#ifdef ServerMainVers_2700
    return ACAPI_Category_GetElementCategories (&categories);
#else
    return ACAPI_Database (APIDb_GetElementCategoriesID, &categories);
#endif
}

// The possible values of one element category, with their localized names.
inline GSErrCode TAPIR_GetElementCategoryValues (const API_ElemCategory& category, GS::Array<API_ElemCategoryValue>& categoryValues)
{
#ifdef ServerMainVers_2700
    return ACAPI_Category_GetElementCategoryValues (&category, &categoryValues);
#else
    return ACAPI_Database (APIDb_GetElementCategoryValuesID, (void*) &category, &categoryValues);
#endif
}

inline GSErrCode TAPIR_Element_SetPropertiesOfDefaultElem (const API_Elem_Head& elemHead, const GS::Array<API_Property>& properties)
{
#ifdef ServerMainVers_2600
    return ACAPI_Element_SetPropertiesOfDefaultElem (elemHead.type, properties);
#else
    return ACAPI_Element_SetPropertiesOfDefaultElem (elemHead.typeID, elemHead.variationID, properties);
#endif
}

// The property functions of element components (API_ElemComponentID) are overloads of
// ACAPI_Element_GetPropertyDefinitions / ACAPI_Element_GetPropertyValuesByGuid since AC27;
// in AC25 and AC26 they are ACAPI_ElemComponent_GetPropertyDefinitions /
// ACAPI_ElemComponent_GetPropertyValuesByGuid with the same parameters.
inline GSErrCode TAPIR_ElemComponent_GetPropertyDefinitions (const API_ElemComponentID& elemComponent, API_PropertyDefinitionFilter filter, GS::Array<API_PropertyDefinition>& propertyDefinitions)
{
#ifdef ServerMainVers_2700
    return ACAPI_Element_GetPropertyDefinitions (elemComponent, filter, propertyDefinitions);
#else
    return ACAPI_ElemComponent_GetPropertyDefinitions (elemComponent, filter, propertyDefinitions);
#endif
}

inline GSErrCode TAPIR_ElemComponent_GetPropertyValuesByGuid (const API_ElemComponentID& elemComponent, const GS::Array<API_Guid>& propertyDefinitions, GS::Array<API_Property>& properties)
{
#ifdef ServerMainVers_2700
    return ACAPI_Element_GetPropertyValuesByGuid (elemComponent, propertyDefinitions, properties);
#else
    return ACAPI_ElemComponent_GetPropertyValuesByGuid (elemComponent, propertyDefinitions, properties);
#endif
}

// The tool defaults of a plain element type (generic variation): since AC26 the API takes
// an API_ElemType, which an API_ElemTypeID converts to; before that the typeID and the
// variationID are separate arguments.
inline GSErrCode TAPIR_Element_GetPropertyValuesOfDefaultElem (API_ElemTypeID typeID, const GS::Array<API_PropertyDefinition>& propertyDefinitions, GS::Array<API_Property>& properties)
{
#ifdef ServerMainVers_2600
    return ACAPI_Element_GetPropertyValuesOfDefaultElem (typeID, propertyDefinitions, properties);
#else
    return ACAPI_Element_GetPropertyValuesOfDefaultElem (typeID, APIVarId_Generic, propertyDefinitions, properties);
#endif
}

inline GSErrCode TAPIR_Element_SetPropertyOfDefaultElem (API_ElemTypeID typeID, const API_Property& property)
{
#ifdef ServerMainVers_2600
    return ACAPI_Element_SetPropertyOfDefaultElem (typeID, property);
#else
    return ACAPI_Element_SetPropertyOfDefaultElem (typeID, APIVarId_Generic, property);
#endif
}

// The tool default of the generic variation of the element type.
inline GSErrCode TAPIR_Element_GetPropertyValuesOfDefaultElemByGuid (API_ElemTypeID typeID, const GS::Array<API_Guid>& propertyGuids, GS::Array<API_Property>& properties)
{
#ifdef ServerMainVers_2600
    return ACAPI_Element_GetPropertyValuesOfDefaultElemByGuid (API_ElemType (typeID), propertyGuids, properties);
#else
    return ACAPI_Element_GetPropertyValuesOfDefaultElemByGuid (typeID, APIVarId_Generic, propertyGuids, properties);
#endif
}

// Runs one check of the Action Center: ACAPI_Window_Check from AC27,
// ACAPI_ActionCenter_Check before. Both only return an error code.
inline GSErrCode TAPIR_Window_ActionCenterCheck (API_ActionCenterItemID item)
{
#ifdef ServerMainVers_2700
    return ACAPI_Window_Check (item);
#else
    return ACAPI_ActionCenter_Check (item);
#endif
}

inline GSErrCode TAPIR_Database_RedrawCurrentDatabase ()
{
#ifdef ServerMainVers_2700
    return ACAPI_Database_RedrawCurrentDatabase ();
#else
    return ACAPI_Database (APIDb_RedrawCurrentDatabaseID);
#endif
}

// AC25/26: APIDb_RebuildCurrentDatabaseID 'RBDB' of APIdefs_Database.h, which AC27's
// ACAPI_MigrationHeader.hpp maps to ACAPI_Database_RebuildCurrentDatabase.
inline GSErrCode TAPIR_Database_RebuildCurrentDatabase ()
{
#ifdef ServerMainVers_2700
    return ACAPI_Database_RebuildCurrentDatabase ();
#else
    return ACAPI_Database (APIDb_RebuildCurrentDatabaseID);
#endif
}

// The visibility of the Archicad application; supported on Windows only.
inline GSErrCode TAPIR_View_GetShowHideState (bool* isShown)
{
#ifdef ServerMainVers_2700
    return ACAPI_View_GetShowHideState (isShown);
#else
    return ACAPI_Environment (APIEnv_GetShowHideStateID, isShown);
#endif
}

// Takes bool* (not bool) on every version.
inline GSErrCode TAPIR_View_ChangeShowHideState (bool* toShow)
{
#ifdef ServerMainVers_2700
    return ACAPI_View_ChangeShowHideState (toShow);
#else
    return ACAPI_Environment (APIEnv_ChangeShowHideStateID, toShow);
#endif
}

// API_OverriddenAttribute accepts an API_AttributeIndex directly since AC27;
// before that it is a plain struct { attributeIndex, overridden }.
inline void SetOverriddenAttribute (API_OverriddenAttribute& target, const API_AttributeIndex& index)
{
#ifdef ServerMainVers_2700
    target = index;
#else
    target.attributeIndex = index;
    target.overridden = true;
#endif
}

// The attribute of an API_OverriddenAttribute, when it is overridden (the reverse of SetOverriddenAttribute).
inline bool GetOverriddenAttribute (const API_OverriddenAttribute& source, API_AttributeIndex& index)
{
#ifdef ServerMainVers_2700
    if (!source.hasValue) {
        return false;
    }
    index = source.value;
#else
    if (!source.overridden) {
        return false;
    }
    index = source.attributeIndex;
#endif
    return true;
}

inline Int32 GetAttributeIndex (const API_AttributeIndex& index)
{
#ifdef ServerMainVers_2700
    return index.ToInt32_Deprecated ();
#else
    return index;
#endif
}

#ifndef ServerMainVers_2700
inline GSErrCode ACAPI_Attribute_GetAttributesByType (API_AttrTypeID typeID, GS::Array<API_Attribute>& attributes)
{
    API_AttributeIndex count;
    GSErrCode err = ACAPI_Attribute_GetNum (typeID, &count);

    for (API_AttributeIndex i = 1; i <= count; ++i) {
        API_Attribute attr = {};
        attr.header.typeID = typeID;
        attr.header.index = i;

        if (ACAPI_Attribute_Get (&attr) == NoError) {
            attributes.Push (attr);
        }
    }

    return err;
}
#endif

#if defined(ServerMainVers_2700) && !defined(ServerMainVers_2800)
// ACAPI_Element_SolidLink_GetFlags is declared in ACAPinc.h for AC27 but absent
// from ACAP_STAT.lib on both Windows and Mac. The symbol is present in AC25/26
// and returns in AC28+. This shim covers AC27 on all platforms.
inline GSErrCode ACAPI_Element_SolidLink_GetFlags (API_Guid /*guid_Target*/, API_Guid /*guid_Operator*/, GSFlags* linkFlags)
{
    if (linkFlags != nullptr) {
        *linkFlags = 0;
    }
    return NoError;
}
#endif

// AC30 deprecates ACAPI_GeoLocation_CalcSunOnPlace (API_PlaceInfo*) for an overload that
// takes a reference, and the deprecation warning is an error on Windows (C4996). AC27-29
// have the pointer form only, and before 27 the macro above maps it onto
// APIAny_CalcSunOnPlaceID, which takes the pointer too.
inline GSErrCode TAPIR_GeoLocation_CalcSunOnPlace (API_PlaceInfo& placeInfo)
{
#ifdef ServerMainVers_3000
    return ACAPI_GeoLocation_CalcSunOnPlace (placeInfo);
#else
    return ACAPI_GeoLocation_CalcSunOnPlace (&placeInfo);
#endif
}

inline void DisposeAttribute (API_Attribute& attr)
{
    if (attr.header.typeID == API_MaterialID) {
        delete attr.material.texture.fileLoc;
    }
}

// Reads the property objects linked to an element, or to the defaults of its type when
// head.guid is APINULLGuid. ACAPI_Element_GetLinkedPropertyObjects before Archicad 27; from
// Archicad 30 the pointer overload is deprecated, so the std::vector overload is used there.
inline GSErrCode TAPIR_ElementLink_GetLinkedPropertyObjects (const API_Elem_Head& head, bool& criteria, Int32& individuallyLibInd, GS::Array<Int32>& critLibInds)
{
    criteria = false;
    individuallyLibInd = 0;
    critLibInds.Clear ();
#ifdef ServerMainVers_3000
    std::vector<Int32> critLibIndVector;
    const GSErrCode err = ACAPI_ElementLink_GetLinkedPropertyObjects (head, criteria, individuallyLibInd, critLibIndVector);
    if (err == NoError) {
        for (Int32 critLibInd : critLibIndVector) {
            critLibInds.Push (critLibInd);
        }
    }
    return err;
#else
    API_Elem_Head headCopy = head;
    Int32* critLibIndPtr = nullptr;
    Int32 nCrits = 0;
#ifdef ServerMainVers_2700
    const GSErrCode err = ACAPI_ElementLink_GetLinkedPropertyObjects (&headCopy, &criteria, &individuallyLibInd, &critLibIndPtr, &nCrits);
#else
    const GSErrCode err = ACAPI_Element_GetLinkedPropertyObjects (&headCopy, &criteria, &individuallyLibInd, &critLibIndPtr, &nCrits);
#endif
    if (err == NoError && critLibIndPtr != nullptr) {
        for (Int32 i = 0; i < nCrits; ++i) {
            critLibInds.Push (critLibIndPtr[i]);
        }
    }
    if (critLibIndPtr != nullptr) {
        BMKillPtr (reinterpret_cast<GSPtr*> (&critLibIndPtr));
    }
    return err;
#endif
}

// Links property objects to an element, or to the defaults of head's type when head.guid is
// APINULLGuid. ACAPI_Element_SetLinkedPropertyObjects before Archicad 27.
inline GSErrCode TAPIR_ElementLink_SetLinkedPropertyObjects (API_Elem_Head& head, bool criteria, Int32 individuallyLibInd)
{
#ifdef ServerMainVers_2700
    return ACAPI_ElementLink_SetLinkedPropertyObjects (&head, criteria, individuallyLibInd);
#else
    return ACAPI_Element_SetLinkedPropertyObjects (&head, criteria, individuallyLibInd);
#endif
}

// The last-used 3D levels of element defaults. AC25 reaches them through
// APIDb_GetLast3DDefLevelsID / APIDb_SetLast3DDefLevelsID (par1 the element types, par2
// the levels), AC26 through ACAPI_Database_*Last3DDefLevels and AC27 and later through
// ACAPI_ProjectSetting_*Last3DDefLevels.

#ifdef ServerMainVers_2600
inline GS::Array<API_ElemType> TAPIR_GetLast3DDefLevelsElemTypes (const GS::Array<API_ElemTypeID>& typeIDs)
{
    GS::Array<API_ElemType> elemTypes;
    for (const API_ElemTypeID typeID : typeIDs) {
        elemTypes.Push (API_ElemType (typeID));
    }
    return elemTypes;
}
#else
inline GS::Array<API_ElemTypeID> TAPIR_GetLast3DDefLevelsElemTypes (const GS::Array<API_ElemTypeID>& typeIDs)
{
    return typeIDs;
}
#endif

inline GSErrCode TAPIR_ProjectSetting_GetLast3DDefLevels (const GS::Array<API_ElemTypeID>& typeIDs, GS::Array<double>& levels)
{
    auto elemTypes = TAPIR_GetLast3DDefLevelsElemTypes (typeIDs);
#ifdef ServerMainVers_2700
    return ACAPI_ProjectSetting_GetLast3DDefLevels (elemTypes, levels);
#elif defined (ServerMainVers_2600)
    return ACAPI_Database_GetLast3DDefLevels (elemTypes, levels);
#else
    return ACAPI_Database (APIDb_GetLast3DDefLevelsID, &elemTypes, &levels);
#endif
}

inline GSErrCode TAPIR_ProjectSetting_SetLast3DDefLevels (const GS::Array<API_ElemTypeID>& typeIDs, const GS::Array<double>& levels)
{
    auto elemTypes = TAPIR_GetLast3DDefLevelsElemTypes (typeIDs);
    GS::Array<double> levelsToSet = levels;
#ifdef ServerMainVers_2700
    return ACAPI_ProjectSetting_SetLast3DDefLevels (elemTypes, levelsToSet);
#elif defined (ServerMainVers_2600)
    return ACAPI_Database_SetLast3DDefLevels (elemTypes, levelsToSet);
#else
    return ACAPI_Database (APIDb_SetLast3DDefLevelsID, &elemTypes, &levelsToSet);
#endif
}