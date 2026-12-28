#include "DialogCommands.hpp"
#include "ElementGDLParameterCommands.hpp"
#include "MigrationHelper.hpp"
#include "Folder.hpp"
#include "ResourceIds.hpp"

#include "DGModule.hpp"
#include "DGLowLevelKeyboardHandling.hpp"
#include "HashTable.hpp"

namespace {

API_ToolBoxItem CreateToolBoxItem (API_ElemTypeID typeID)
{
    API_ToolBoxItem toolBoxItem = {};
#ifdef ServerMainVers_2600
    toolBoxItem.type = API_ElemType (typeID);
#else
    toolBoxItem.typeID = typeID;
    toolBoxItem.variationID = APIVarId_Generic;
#endif
    return toolBoxItem;
}

GSErrCode OpenToolSettingsDialog (API_ToolBoxItem& toolBoxItem)
{
#ifdef ServerMainVers_2700
    return ACAPI_Dialog_SettingsDialog (&toolBoxItem);
#else
    return ACAPI_Interface (APIIo_SettingsDialogID, &toolBoxItem, nullptr);
#endif
}

#ifndef ServerMainVers_2800
// Before Archicad 28 the settings dialog of the selection cannot be opened, only the one of a tool.
API_ElemTypeID GetToolBoxItemTypeID (const API_ToolBoxItem& toolBoxItem)
{
#ifdef ServerMainVers_2600
    return toolBoxItem.type.typeID;
#else
    return toolBoxItem.typeID;
#endif
}

GSErrCode GetCurrentToolBoxItem (API_ToolBoxItem& toolBoxItem)
{
#ifdef ServerMainVers_2700
    return ACAPI_Toolbox_GetToolBoxMode (&toolBoxItem);
#else
    return ACAPI_Environment (APIEnv_GetToolBoxModeID, &toolBoxItem);
#endif
}
#endif

#ifdef ServerMainVers_2600

// The attribute types PickAttribute and PickAttributeFolder offer, with the picker Archicad shows for each.
// Only pickers that list one attribute type are used, so the chosen index always belongs to attrTypeID.
struct AttributePickerType {
    const char*         name;           // the AttributeType name in the schema
    const char*         label;          // the label in front of the picker
    API_UserControlType controlType;
    API_AttrTypeID      attrTypeID;
    bool                needsArchicad27; // the DevKit lists the fill and line pickers from Archicad 27
};

const AttributePickerType AttributePickerTypes[] = {
    { "Layer",            "Layer:",             APIUserControlType_Layer,             API_LayerID,            false },
    { "BuildingMaterial", "Building Material:", APIUserControlType_BuildingMaterial,  API_BuildingMaterialID, false },
    { "Composite",        "Composite:",         APIUserControlType_OnlyCompFill,      API_CompWallID,         false },
    { "Profile",          "Profile:",           APIUserControlType_AllProfile,        API_ProfileID,          false },
    { "Surface",          "Surface:",           APIUserControlType_Material,          API_MaterialID,         false },
    { "Fill",             "Fill:",              APIUserControlType_AllFillGradNoComp, API_FilltypeID,         true },
    { "Line",             "Line Type:",         APIUserControlType_SymbolLine,        API_LinetypeID,         true }
};

const AttributePickerType* FindAttributePickerType (const GS::UniString& name)
{
    for (const AttributePickerType& pickerType : AttributePickerTypes) {
        if (name == pickerType.name) {
            return &pickerType;
        }
    }
    return nullptr;
}

// Reads attributeType; returns the error response for an unknown or (in Archicad 26) unsupported one.
GS::Optional<GS::ObjectState> GetAttributePickerType (const GS::ObjectState& parameters, const AttributePickerType*& pickerType)
{
    GS::UniString typeStr;
    parameters.Get ("attributeType", typeStr);
    pickerType = FindAttributePickerType (typeStr);
    if (pickerType == nullptr) {
        return CreateErrorResponse (APIERR_BADPARS, "Unknown attributeType: " + typeStr + ".");
    }
#ifndef ServerMainVers_2700
    if (pickerType->needsArchicad27) {
        return CreateErrorResponse (APIERR_NOTSUPPORTED, "The " + typeStr + " picker requires Archicad 27 or newer.");
    }
#endif
    return GS::NoValue;
}

bool IsPositiveIndex (const API_AttributeIndex& index)
{
#ifdef ServerMainVers_2700
    return index.IsPositive ();
#else
    return index > 0;
#endif
}

// A small dialog around Archicad's attribute picker or attribute folder picker: the picker opens when the
// push check is clicked, and the dialog's OK or Cancel ends the command. The pickers are members, so they are
// destroyed before the dialog they are attached to.
class AttributePickerDialog :
    public DG::ModalDialog,
    public DG::ButtonItemObserver,
    public DG::CheckItemObserver,
    public DG::CompoundItemObserver
{
public:
    AttributePickerDialog (const GS::UniString& title, const GS::UniString& label) :
        DG::ModalDialog (ACAPI_GetOwnResModule (), ID_ATTRIBUTE_PICKER_DIALOG, ACAPI_GetOwnResModule ()),
        okButton (GetReference (), ID_ATTRIBUTE_PICKER_DIALOG_OK_BUTTON),
        cancelButton (GetReference (), ID_ATTRIBUTE_PICKER_DIALOG_CANCEL_BUTTON),
        pickerLabel (GetReference (), ID_ATTRIBUTE_PICKER_DIALOG_LABEL),
        pickerPushCheck (GetReference (), ID_ATTRIBUTE_PICKER_DIALOG_PICKER)
    {
        SetTitle (title);
        pickerLabel.SetText (label);
        AttachToAllItems (*this);
    }

    GSErrCode CreateAttributePicker (API_UserControlType controlType)
    {
        API_AttributePickerParams params;
        params.type = controlType;
        params.dialogID = ID_ATTRIBUTE_PICKER_DIALOG;
        params.itemID = ID_ATTRIBUTE_PICKER_DIALOG_PICKER;
        params.pushCheckAppearance = API_AttributePickerParams::PushCheckAppearance::ArrowIconAndText;
        params.emptySelectionBehaviour = API_AttributePickerParams::EmptySelectionBehaviour::SelectFirst;
#ifdef ServerMainVers_2700
        return ACAPI_Dialog_CreateAttributePicker (params, attributePicker);
#else
        return ACAPI_Interface_CreateAttributePicker (params, attributePicker);
#endif
    }

    GSErrCode CreateAttributeFolderPicker (API_UserControlType controlType)
    {
        API_AttributeFolderPickerParams params;
        params.type = controlType;
        params.dialogID = ID_ATTRIBUTE_PICKER_DIALOG;
        params.itemID = ID_ATTRIBUTE_PICKER_DIALOG_PICKER;
        params.pushCheckAppearance = API_AttributeFolderPickerParams::PushCheckAppearance::ArrowIconAndText;
        return ACAPI_Attribute_CreateAttributeFolderPicker (params, attributeFolderPicker);
    }

    // OK is only enabled while the attribute picker holds an attribute; the folder picker always holds a folder.
    void UpdateOkButton ()
    {
        if (attributePicker != nullptr && !IsPositiveIndex (attributePicker->GetSelectedAttributeIndex ())) {
            okButton.Disable ();
        } else {
            okButton.Enable ();
        }
    }

    GS::Owner<API_AttributePicker>       attributePicker;
    GS::Owner<API_AttributeFolderPicker> attributeFolderPicker;

private:
    virtual void ButtonClicked (const DG::ButtonClickEvent& ev) override
    {
        if (ev.GetSource () == &okButton) {
            PostCloseRequest (DG::ModalDialog::Accept);
        } else if (ev.GetSource () == &cancelButton) {
            PostCloseRequest (DG::ModalDialog::Cancel);
        }
    }

    virtual void CheckItemChanged (const DG::CheckItemChangeEvent& ev) override
    {
        if (ev.GetSource () != &pickerPushCheck) {
            return;
        }
        if (attributePicker != nullptr) {
            attributePicker->Invoke ();
        } else if (attributeFolderPicker != nullptr) {
            attributeFolderPicker->Invoke ();
        }
        UpdateOkButton ();
    }

    DG::Button    okButton;
    DG::Button    cancelButton;
    DG::LeftText  pickerLabel;
    DG::PushCheck pickerPushCheck;
};

GS::UniString GetDialogTitle (const GS::ObjectState& parameters, const GS::UniString& defaultTitle)
{
    GS::UniString title;
    if (parameters.Get ("title", title) && !title.IsEmpty ()) {
        return title;
    }
    return defaultTitle;
}

// The path of a folder from its root folder, the root folder left out, as in the AttributeFolder schema.
// Archicad puts the localized name of the root folder ("Layers", "Ebenen") in front of the path it returns,
// so the folder is read again by its guid, which gives its full path, and that first name is dropped.
GS::Optional<GS::Array<GS::UniString>> GetPathFromRootFolder (const API_AttributeFolder& selectedFolder)
{
    API_AttributeFolder rootFolder;
    rootFolder.typeID = selectedFolder.typeID;
    rootFolder.guid = GS::NULLGuid;
    if (ACAPI_Attribute_GetFolder (rootFolder) != NoError) {
        return GS::NoValue;
    }
    if (selectedFolder.guid.IsNull () || selectedFolder.guid == rootFolder.guid) {
        return GS::Array<GS::UniString> ();
    }

    API_AttributeFolder folder;
    folder.typeID = selectedFolder.typeID;
    folder.guid = selectedFolder.guid;
    if (ACAPI_Attribute_GetFolder (folder) != NoError) {
        return GS::NoValue;
    }
    GS::Array<GS::UniString> path = folder.path;
    if (!path.IsEmpty () && rootFolder.path.GetSize () == 1 && path[0] == rootFolder.path[0]) {
        path.Delete (0);
    }
    return path;
}

#endif

GSErrCode OpenObjectSettingsDialog (API_ObjectSettingsPars& objectSettingsPars)
{
#ifdef ServerMainVers_2700
    return ACAPI_Dialog_ObjectSettings (&objectSettingsPars);
#else
    return ACAPI_Interface (APIIo_ObjectSettingsID, &objectSettingsPars, nullptr);
#endif
}

Int32 GetLibIndOfLibPartElement (const API_Element& element, API_ElemTypeID typeID)
{
    switch (typeID) {
        case API_ObjectID:  return element.object.libInd;
        case API_LampID:    return element.lamp.libInd;
        case API_WindowID:  return element.window.openingBase.libInd;
        case API_DoorID:    return element.door.openingBase.libInd;
        default:            return 0;
    }
}

}

OpenSettingsDialogCommand::OpenSettingsDialogCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String OpenSettingsDialogCommand::GetName () const
{
    return "OpenSettingsDialog";
}

GS::Optional<GS::UniString> OpenSettingsDialogCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementType": {
                "$ref": "#/ElementType",
                "description": "Opens the default settings dialog of this tool. Without it, Archicad 28 and later open the settings of the selected elements, or of the current tool when nothing is selected; Archicad 25 to 27 open the default settings of the current tool."
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> OpenSettingsDialogCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "cancelled": {
                "type": "boolean",
                "description": "True when the user closed the dialog with Cancel, false when with OK."
            }
        },
        "additionalProperties": false,
        "required": ["cancelled"]
    })";
}

GS::ObjectState OpenSettingsDialogCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GSErrCode err = NoError;

    GS::UniString elementTypeStr;
    if (parameters.Get ("elementType", elementTypeStr)) {
        const API_ElemTypeID typeID = GetElementTypeFromNonLocalizedName (elementTypeStr);
        if (typeID == API_ZombieElemID) {
            return CreateErrorResponse (APIERR_BADPARS, "Unknown elementType: " + elementTypeStr + ".");
        }
        API_ToolBoxItem toolBoxItem = CreateToolBoxItem (typeID);
        err = OpenToolSettingsDialog (toolBoxItem);
        if (err == APIERR_BADID) {
            return CreateErrorResponse (err, "Archicad has no settings dialog for elementType " + elementTypeStr + ".");
        }
    } else {
#ifdef ServerMainVers_2800
        err = ACAPI_Dialog_SettingsDialog ();
#else
        API_ToolBoxItem toolBoxItem = {};
        err = GetCurrentToolBoxItem (toolBoxItem);
        if (err != NoError) {
            return CreateErrorResponse (err, "Failed to get the current tool.");
        }
        if (GetToolBoxItemTypeID (toolBoxItem) == API_ZombieElemID) {
            return CreateErrorResponse (APIERR_BADPARS, "No tool is active (e.g. the Arrow tool); give an elementType.");
        }
        err = OpenToolSettingsDialog (toolBoxItem);
#endif
    }

    if (err == APIERR_CANCEL) {
        return GS::ObjectState ("cancelled", true);
    }
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to open the settings dialog.");
    }
    return GS::ObjectState ("cancelled", false);
}

PickLibraryPartCommand::PickLibraryPartCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String PickLibraryPartCommand::GetName () const
{
    return "PickLibraryPart";
}

GS::Optional<GS::UniString> PickLibraryPartCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "elementType": {
                "$ref": "#/LibraryPartPickerElementType",
                "description": "Without a subtypeUnID the dialog lists the library parts of that tool. Object by default."
            },
            "subtypeUnID": {
                "type": "string",
                "description": "Limits the dialog to the library parts of this subtype: the unique ID of the subtype library part, its main and revision GUID in the form {main}-{revision}."
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> PickLibraryPartCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "cancelled": {
                "type": "boolean",
                "description": "True when the user closed the dialog with Cancel; then nothing else is returned."
            },
            "libPart": {
                "$ref": "#/LibPartDetails",
                "description": "The library part the user chose. Absent when it could not be read."
            },
            "subtypeUnID": {
                "type": "string",
                "description": "The unique ID of the chosen library part's subtype, as Archicad returned it."
            },
            "parameters": {
                "type": "array",
                "description": "The GDL parameters of the chosen library part, with the values set in the dialog. Present when the user pressed OK.",
                "items": {
                    "$ref": "#/StoredGDLParameter"
                }
            }
        },
        "additionalProperties": false,
        "required": ["cancelled"]
    })";
}

GS::ObjectState PickLibraryPartCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    API_ElemTypeID typeID = API_ObjectID;
    GS::UniString elementTypeStr;
    if (parameters.Get ("elementType", elementTypeStr)) {
        typeID = GetElementTypeFromNonLocalizedName (elementTypeStr);
        if (typeID != API_ObjectID && typeID != API_LampID && typeID != API_WindowID && typeID != API_DoorID) {
            return CreateErrorResponse (APIERR_BADPARS, "Unsupported elementType: " + elementTypeStr + ". Use Object, Lamp, Window or Door.");
        }
    }

    API_ObjectSettingsPars objectSettingsPars = {};
#ifdef ServerMainVers_2600
    objectSettingsPars.elemDef.header.type = API_ElemType (typeID);
#else
    objectSettingsPars.elemDef.header.typeID = typeID;
#endif

    GS::UniString subtypeUnIDStr;
    if (parameters.Get ("subtypeUnID", subtypeUnIDStr)) {
        if (subtypeUnIDStr.GetLength () >= sizeof (objectSettingsPars.subtypeID)) {
            return CreateErrorResponse (APIERR_BADPARS, "subtypeUnID is too long: " + subtypeUnIDStr + ".");
        }
        CHTruncate (subtypeUnIDStr.ToCStr ().Get (), objectSettingsPars.subtypeID, sizeof (objectSettingsPars.subtypeID));
    }

    const GSErrCode err = OpenObjectSettingsDialog (objectSettingsPars);
    if (err != NoError) {
        if (objectSettingsPars.addPars != nullptr) {
            ACAPI_DisposeAddParHdl (&objectSettingsPars.addPars);
        }
        if (err == APIERR_CANCEL) {
            return GS::ObjectState ("cancelled", true);
        }
        if (err == APIERR_BADID) {
            return CreateErrorResponse (err, "Archicad could not open the settings dialog with these parameters (e.g. an unknown subtypeUnID).");
        }
        return CreateErrorResponse (err, "Failed to open the library part settings dialog.");
    }

    GS::ObjectState response ("cancelled", false);
    if (objectSettingsPars.subtypeID[0] != '\0') {
        response.Add ("subtypeUnID", GS::UniString (objectSettingsPars.subtypeID));
    }
    AddLibPartAndGDLParameters (response, GetLibIndOfLibPartElement (objectSettingsPars.elemDef, typeID), objectSettingsPars.addPars);
    if (objectSettingsPars.addPars != nullptr) {
        ACAPI_DisposeAddParHdl (&objectSettingsPars.addPars);
    }
    return response;
}

namespace {

// Archicad 25 and 26 open these dialogs through ACAPI_Interface with an APIIo_ ID.

GSErrCode OpenLibPartFileDialog (bool& chosen, IO::Location& location, bool& isGSM, bool& wasExternalEditorInvoked)
{
#if defined (ServerMainVers_2700)
    return ACAPI_Dialog_OpenLibPartFileDialog (&chosen, &location, &isGSM, &wasExternalEditorInvoked);
#elif defined (ServerMainVers_2600)
    return ACAPI_Interface (APIIo_OpenLibPartFileDialogID, &chosen, &location, &isGSM, &wasExternalEditorInvoked);
#else
    wasExternalEditorInvoked = false;
    return ACAPI_Interface (APIIo_OpenLibPartFileDialogID, &chosen, &location, &isGSM);
#endif
}

GSErrCode OpenPictureDialog (bool& chosen, IO::Location& location)
{
#ifdef ServerMainVers_2700
    return ACAPI_Dialog_OpenPictureDialog (&chosen, &location);
#else
    return ACAPI_Interface (APIIo_OpenPictureDialogID, &chosen, &location);
#endif
}

GSErrCode OpenOtherObjectDialog (bool& chosen, IO::Location& location, bool& isZoneStamp)
{
#ifdef ServerMainVers_2700
    return ACAPI_Dialog_OpenOtherObjectDialog (&chosen, &location, &isZoneStamp);
#else
    return ACAPI_Interface (APIIo_OpenOtherObjectDialogID, &chosen, &location, &isZoneStamp);
#endif
}

GSErrCode SaveLibPartFileDialog (bool& chosen, IO::Location& location, bool& browseForFolder, GS::UniString* dialogTitle, GS::UniString& dialogType)
{
#ifdef ServerMainVers_2700
    return ACAPI_Dialog_SaveLibPartFileDialog (&chosen, &location, &browseForFolder, dialogTitle, &dialogType);
#else
    return ACAPI_Interface (APIIo_SaveLibPartFileDialogID, &chosen, &location, &browseForFolder, dialogTitle, &dialogType);
#endif
}

// The dialogs report Cancel through their bool, not through the error code. An APIERR_CANCEL is a
// Cancel too.
GS::ObjectState CreatePickedFileResponse (GSErrCode err, bool chosen, const IO::Location& location, const GS::UniString& errorMessage)
{
    if (err == APIERR_CANCEL || (err == NoError && !chosen)) {
        return GS::ObjectState ("cancelled", true);
    }
    if (err != NoError) {
        return CreateErrorResponse (err, errorMessage);
    }
    return GS::ObjectState ("cancelled", false, "path", location.ToDisplayText ());
}

}

PickLibraryPartFileCommand::PickLibraryPartFileCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String PickLibraryPartFileCommand::GetName () const
{
    return "PickLibraryPartFile";
}

GS::Optional<GS::UniString> PickLibraryPartFileCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "generalGDLObjectsOnly": {
                "type": "boolean",
                "description": "Sets the dialog's file filter to General GDL Objects. Default: false."
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> PickLibraryPartFileCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "cancelled": {
                "type": "boolean",
                "description": "True when the user cancelled the dialog or chose no valid library part."
            },
            "path": {
                "type": "string",
                "description": "The location of the chosen library part. Only when cancelled is false."
            },
            "openedInExternalEditor": {
                "type": "boolean",
                "description": "True when Archicad opened the chosen file in an external editor (Archicad 26 and later; always false in Archicad 25). Only when cancelled is false."
            }
        },
        "additionalProperties": false,
        "required": ["cancelled"]
    })";
}

GS::ObjectState PickLibraryPartFileCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    bool isGSM = false;
    parameters.Get ("generalGDLObjectsOnly", isGSM);

    bool chosen = false;
    bool wasExternalEditorInvoked = false;
    IO::Location location;
    const GSErrCode err = OpenLibPartFileDialog (chosen, location, isGSM, wasExternalEditorInvoked);

    GS::ObjectState response = CreatePickedFileResponse (err, chosen, location, "Failed to open the Open Library Part dialog.");
    if (err == NoError && chosen) {
        response.Add ("openedInExternalEditor", wasExternalEditorInvoked);
    }
    return response;
}

PickPictureFileCommand::PickPictureFileCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String PickPictureFileCommand::GetName () const
{
    return "PickPictureFile";
}

GS::Optional<GS::UniString> PickPictureFileCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "cancelled": {
                "type": "boolean",
                "description": "True when the user cancelled the dialog or chose no valid picture."
            },
            "path": {
                "type": "string",
                "description": "The location of the chosen picture. Archicad adds the picture to the embedded library when it is not in it yet. Only when cancelled is false."
            }
        },
        "additionalProperties": false,
        "required": ["cancelled"]
    })";
}

GS::ObjectState PickPictureFileCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    bool chosen = false;
    IO::Location location;
    const GSErrCode err = OpenPictureDialog (chosen, location);
    return CreatePickedFileResponse (err, chosen, location, "Failed to open the Open Picture dialog.");
}

PickZoneStampOrLabelFileCommand::PickZoneStampOrLabelFileCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String PickZoneStampOrLabelFileCommand::GetName () const
{
    return "PickZoneStampOrLabelFile";
}

GS::Optional<GS::UniString> PickZoneStampOrLabelFileCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "objectType": {
                "type": "string",
                "enum": ["Label", "ZoneStamp"],
                "description": "The type of library part the dialog lets the user open. Default: Label."
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> PickZoneStampOrLabelFileCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "cancelled": {
                "type": "boolean",
                "description": "True when the user cancelled the dialog or chose no valid zone stamp or label."
            },
            "path": {
                "type": "string",
                "description": "The location of the chosen zone stamp or label. Only when cancelled is false."
            }
        },
        "additionalProperties": false,
        "required": ["cancelled"]
    })";
}

GS::ObjectState PickZoneStampOrLabelFileCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString objectType = "Label";
    parameters.Get ("objectType", objectType);
    if (objectType != "Label" && objectType != "ZoneStamp") {
        return CreateErrorResponse (APIERR_BADPARS, "Unknown objectType: " + objectType + ". Use Label or ZoneStamp.");
    }
    bool isZoneStamp = (objectType == "ZoneStamp");

    bool chosen = false;
    IO::Location location;
    const GSErrCode err = OpenOtherObjectDialog (chosen, location, isZoneStamp);
    return CreatePickedFileResponse (err, chosen, location, "Failed to open the Open Library dialog.");
}

PickLibraryPartSaveLocationCommand::PickLibraryPartSaveLocationCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String PickLibraryPartSaveLocationCommand::GetName () const
{
    return "PickLibraryPartSaveLocation";
}

GS::Optional<GS::UniString> PickLibraryPartSaveLocationCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "defaultPath": {
                "type": "string",
                "description": "The location (library folder and file name) the dialog starts from. Default: <libraryPartType>.gsm in the embedded library of the project."
            },
            "libraryPartType": {
                "$ref": "#/LibraryPartSaveLocationType",
                "description": "Default: Object."
            },
            "browseForFolder": {
                "type": "boolean",
                "description": "Lets the user save outside the embedded library. Default: false."
            },
            "title": {
                "type": "string",
                "description": "The title of the dialog. Default: Archicad's own title."
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> PickLibraryPartSaveLocationCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "cancelled": {
                "type": "boolean",
                "description": "True when the user cancelled the dialog."
            },
            "path": {
                "type": "string",
                "description": "The location the user chose to save the library part to. Nothing is saved there. Only when cancelled is false."
            }
        },
        "additionalProperties": false,
        "required": ["cancelled"]
    })";
}

GS::ObjectState PickLibraryPartSaveLocationCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString libraryPartType = "Object";
    parameters.Get ("libraryPartType", libraryPartType);
    GS::UniString dialogType;
    if (libraryPartType == "Object") {
        dialogType = "ExportObjectDialog";
    } else if (libraryPartType == "Door") {
        dialogType = "ExportDoorDialog";
    } else if (libraryPartType == "Window") {
        dialogType = "ExportWindowDialog";
    } else {
        return CreateErrorResponse (APIERR_BADPARS, "Unknown libraryPartType: " + libraryPartType + ". Use Object, Door or Window.");
    }

    IO::Location location;
    GS::UniString defaultPath;
    if (parameters.Get ("defaultPath", defaultPath)) {
        if (defaultPath.IsEmpty ()) {
            return CreateErrorResponse (APIERR_BADPARS, "defaultPath is empty.");
        }
        location = IO::Location (defaultPath);
    } else {
        API_SpecFolderID folderId = API_SpecFolderID::API_EmbeddedProjectLibraryFolderID;
        if (ACAPI_ProjectSettings_GetSpecFolder (&folderId, &location) != NoError || IO::Folder (location).GetStatus () != NoError) {
            return CreateErrorResponse (APIERR_GENERAL, "Failed to get the embedded library folder; give a defaultPath.");
        }
        location.AppendToLocal (IO::Name (libraryPartType + ".gsm"));
    }

    bool browseForFolder = false;
    parameters.Get ("browseForFolder", browseForFolder);

    GS::UniString title;
    const bool hasTitle = parameters.Get ("title", title);

    bool chosen = false;
    const GSErrCode err = SaveLibPartFileDialog (chosen, location, browseForFolder, hasTitle ? &title : nullptr, dialogType);
    return CreatePickedFileResponse (err, chosen, location, "Failed to open the Save Library Part dialog.");
}

PickLibraryFolderCommand::PickLibraryFolderCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String PickLibraryFolderCommand::GetName () const
{
    return "PickLibraryFolder";
}

GS::Optional<GS::UniString> PickLibraryFolderCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "defaultName": {
                "type": "string",
                "description": "The default name the dialog offers for a new library folder. Default: New Library."
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> PickLibraryFolderCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "cancelled": {
                "type": "boolean",
                "description": "True when the user cancelled the dialog."
            },
            "path": {
                "type": "string",
                "description": "The location of the chosen or created folder. It is not added to the libraries of the project; use AddLibraries for that. Only when cancelled is false."
            }
        },
        "additionalProperties": false,
        "required": ["cancelled"]
    })";
}

GS::ObjectState PickLibraryFolderCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString defaultName = "New Library";
    parameters.Get ("defaultName", defaultName);

    // The API takes the name as a modifiable C string.
    char defName[256] = {};
    CHTruncate (defaultName.ToCStr ().Get (), defName, sizeof (defName));

    IO::Location location;
#ifdef ServerMainVers_2700
    const GSErrCode err = ACAPI_LibraryManagement_NewLibDial (defName, &location);
#else
    const GSErrCode err = ACAPI_Environment (APIEnv_NewLibDialID, defName, &location);
#endif

    if (err == APIERR_CANCEL) {
        return GS::ObjectState ("cancelled", true);
    }
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to open the library folder dialog.");
    }
    return GS::ObjectState ("cancelled", false, "path", location.ToDisplayText ());
}

ShowIFCExportSettingsCommand::ShowIFCExportSettingsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ShowIFCExportSettingsCommand::GetName () const
{
    return "ShowIFCExportSettings";
}

GS::Optional<GS::UniString> ShowIFCExportSettingsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "navigatorItemId": {
                "$ref": "#/NavigatorItemId",
                "description": "Optional: the view (an item of the View Map) the dialog starts with."
            },
            "translatorName": {
                "type": "string",
                "description": "Optional: the name of the IFC export translator the dialog starts with, as GetIFCExportTranslators lists them."
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> ShowIFCExportSettingsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "cancelled": {
                "type": "boolean",
                "description": "True when the user closed the dialog with Cancel; then no other field is given."
            },
            "navigatorItemId": {
                "$ref": "#/NavigatorItemId",
                "description": "The view the user chose."
            },
            "viewName": {
                "type": "string",
                "description": "The name of the chosen view, when Archicad finds it in the navigator."
            },
            "translatorName": {
                "type": "string",
                "description": "The name of the IFC export translator the user chose, as IFCFileOperation's translatorName takes it."
            }
        },
        "additionalProperties": false,
        "required": ["cancelled"]
    })";
}

GS::ObjectState ShowIFCExportSettingsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2800
    API_Guid viewGuid = APINULLGuid;
    GS::ObjectState navigatorItemId;
    if (parameters.Get ("navigatorItemId", navigatorItemId)) {
        viewGuid = GetGuidFromObjectState (navigatorItemId);
        API_NavigatorItem navItem = {};
        if (viewGuid == APINULLGuid || GetNavigatorItemOfGuid (viewGuid, navItem) != NoError) {
            return CreateErrorResponse (APIERR_BADPARS, "navigatorItemId is not a navigator item of the project.");
        }
    }

    API_IFCTranslatorIdentifier translator;
    GS::UniString translatorName;
    if (parameters.Get ("translatorName", translatorName) && !translatorName.IsEmpty ()) {
        GS::Array<API_IFCTranslatorIdentifier> translators;
        const GSErrCode listErr = ACAPI_IFC_GetIFCExportTranslatorsList (translators);
        if (listErr != NoError) {
            return CreateErrorResponse (listErr, "Failed to list the IFC export translators of the project.");
        }
        bool found = false;
        for (const API_IFCTranslatorIdentifier& candidate : translators) {
            if (candidate.name == translatorName) {
                translator = candidate;
                found = true;
                break;
            }
        }
        if (!found) {
            return CreateErrorResponse (APIERR_BADPARS, "No IFC export translator is named " + translatorName + "; GetIFCExportTranslators lists them.");
        }
    }

    const GSErrCode err = ACAPI_IFC_InvokeIFCExportSettingsDlg (viewGuid, translator);
    // The DevKit documents Cancel (GSRoot) as the answer to a cancelled dialog; APIERR_CANCEL is taken too.
    if (err == Cancel || err == APIERR_CANCEL) {
        return GS::ObjectState ("cancelled", true);
    }
    if (err != NoError) {
        return CreateErrorResponse (err, "Failed to open the IFC export settings dialog.");
    }

    GS::ObjectState response ("cancelled", false);
    response.Add ("navigatorItemId", CreateGuidObjectState (viewGuid));
    API_NavigatorItem chosenView = {};
    if (GetNavigatorItemOfGuid (viewGuid, chosenView) == NoError) {
        response.Add ("viewName", GS::UniString (chosenView.uName));
    }
    response.Add ("translatorName", translator.name);
    return response;
#else
    (void) parameters;
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "ShowIFCExportSettings requires Archicad 28 or newer.");
#endif
}

PickAttributeCommand::PickAttributeCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String PickAttributeCommand::GetName () const
{
    return "PickAttribute";
}

GS::Optional<GS::UniString> PickAttributeCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "attributeType": {
                "$ref": "#/PickableAttributeType",
                "description": "The type of the attribute to pick. Fill and Line need Archicad 27 or newer. Composite lists the composites only."
            },
            "attributeId": {
                "$ref": "#/AttributeId",
                "description": "The attribute selected when the dialog opens. Without it the picker starts empty and OK is enabled once the user has picked an attribute."
            },
            "title": {
                "type": "string",
                "description": "The title of the dialog. Default: Pick Attribute."
            }
        },
        "additionalProperties": false,
        "required": ["attributeType"]
    })";
}

GS::Optional<GS::UniString> PickAttributeCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "cancelled": {
                "type": "boolean",
                "description": "True when the user closed the dialog with Cancel, false when with OK."
            },
            "attributeType": {
                "$ref": "#/AttributeType",
                "description": "The type of the chosen attribute, the attributeType of the input. Only when not cancelled."
            },
            "attributeId": {
                "$ref": "#/AttributeId",
                "description": "The chosen attribute. Only when not cancelled."
            }
        },
        "additionalProperties": false,
        "required": ["cancelled"]
    })";
}

GS::ObjectState PickAttributeCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2600
    const AttributePickerType* pickerType = nullptr;
    const GS::Optional<GS::ObjectState> invalidType = GetAttributePickerType (parameters, pickerType);
    if (invalidType.HasValue ()) {
        return *invalidType;
    }

    API_AttributeIndex initialIndex = {};
    GS::ObjectState attributeId;
    const bool hasInitialAttribute = parameters.Get ("attributeId", attributeId);
    if (hasInitialAttribute) {
        initialIndex = GetAttributeIndexFromGuid (pickerType->attrTypeID, GetGuidFromObjectState (attributeId));
        if (!IsPositiveIndex (initialIndex)) {
            return CreateErrorResponse (APIERR_BADPARS, "attributeId is not a " + GS::UniString (pickerType->name) + " of the project.");
        }
    }

    AttributePickerDialog dialog (GetDialogTitle (parameters, "Pick Attribute"), pickerType->label);
    const GSErrCode err = dialog.CreateAttributePicker (pickerType->controlType);
    if (err != NoError || dialog.attributePicker == nullptr) {
        return CreateErrorResponse (err != NoError ? err : APIERR_GENERAL, "Failed to create the attribute picker.");
    }
    if (hasInitialAttribute) {
        dialog.attributePicker->SetSelectedAttributeIndex (initialIndex);
        dialog.attributePicker->Refresh ();
    }
    dialog.UpdateOkButton ();

    if (!dialog.Invoke ()) {
        return GS::ObjectState ("cancelled", true);
    }

    const API_Guid guid = GetAttributeGuidFromIndex (pickerType->attrTypeID, dialog.attributePicker->GetSelectedAttributeIndex ());
    if (guid == APINULLGuid) {
        return CreateErrorResponse (APIERR_GENERAL, "Failed to read the chosen attribute.");
    }

    GS::ObjectState response ("cancelled", false);
    response.Add ("attributeType", GS::UniString (pickerType->name));
    response.Add ("attributeId", CreateGuidObjectState (guid));
    return response;
#else
    (void) parameters;
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "PickAttribute requires Archicad 26 or newer.");
#endif
}

PickAttributeFolderCommand::PickAttributeFolderCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String PickAttributeFolderCommand::GetName () const
{
    return "PickAttributeFolder";
}

GS::Optional<GS::UniString> PickAttributeFolderCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "attributeType": {
                "$ref": "#/PickableAttributeType"
            },
            "title": {
                "type": "string",
                "description": "The title of the dialog. Default: Pick Attribute Folder."
            }
        },
        "additionalProperties": false,
        "required": ["attributeType"]
    })";
}

GS::Optional<GS::UniString> PickAttributeFolderCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "cancelled": {
                "type": "boolean",
                "description": "True when the user closed the dialog with Cancel, false when with OK."
            },
            "attributeFolder": {
                "$ref": "#/AttributeFolder",
                "description": "The chosen folder; its path works as the targetFolder of MoveAttributesAndFolders. Only when not cancelled."
            }
        },
        "additionalProperties": false,
        "required": ["cancelled"]
    })";
}

GS::ObjectState PickAttributeFolderCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
#ifdef ServerMainVers_2600
    const AttributePickerType* pickerType = nullptr;
    const GS::Optional<GS::ObjectState> invalidType = GetAttributePickerType (parameters, pickerType);
    if (invalidType.HasValue ()) {
        return *invalidType;
    }

    AttributePickerDialog dialog (GetDialogTitle (parameters, "Pick Attribute Folder"), "Folder:");
    const GSErrCode err = dialog.CreateAttributeFolderPicker (pickerType->controlType);
    if (err != NoError || dialog.attributeFolderPicker == nullptr) {
        return CreateErrorResponse (err != NoError ? err : APIERR_GENERAL, "Failed to create the attribute folder picker.");
    }

    // The picker starts on the root folder, so OK always returns a folder.
    API_AttributeFolder rootFolder;
    rootFolder.typeID = pickerType->attrTypeID;
    rootFolder.guid = GS::NULLGuid;
    if (ACAPI_Attribute_GetFolder (rootFolder) == NoError) {
        dialog.attributeFolderPicker->SetSelectedAttributeFolder (rootFolder);
    }
    dialog.UpdateOkButton ();

    if (!dialog.Invoke ()) {
        return GS::ObjectState ("cancelled", true);
    }

    API_AttributeFolder selectedFolder = dialog.attributeFolderPicker->GetSelectedAttributeFolder ();
    selectedFolder.typeID = pickerType->attrTypeID;
    const GS::Optional<GS::Array<GS::UniString>> path = GetPathFromRootFolder (selectedFolder);
    if (!path.HasValue ()) {
        return CreateErrorResponse (APIERR_GENERAL, "Failed to read the chosen attribute folder.");
    }

    GS::ObjectState attributeFolder ("attributeType", GS::UniString (pickerType->name));
    attributeFolder.Add ("path", *path);

    GS::ObjectState response ("cancelled", false);
    response.Add ("attributeFolder", attributeFolder);
    return response;
#else
    (void) parameters;
    return CreateErrorResponse (APIERR_NOTSUPPORTED, "PickAttributeFolder requires Archicad 26 or newer.");
#endif
}

namespace {

// An item of ShowQuickPick, with the lower case text the filter searches.
struct QuickPickItem {
    GS::UniString id;
    GS::UniString label;
    GS::UniString detail;
    GS::UniString searchText;   // label and detail in lower case
};

// The rows a list box can hold: its row numbers are shorts.
const USize MaxQuickPickItems = 30000;

// The dialog of ShowQuickPick: a search field over the list of the script's items. Typing filters the list (every
// word typed must be in the label or the detail, in any case), Up and Down move the selection from the search field,
// Enter (the default button) chooses, Esc (the cancel button) cancels, a double click chooses. With multiSelect the
// list takes several rows (Ctrl, Command on a Mac, or Shift click), and the rows chosen stay chosen while the filter
// hides them. The list is filled before the dialog opens and the answer is read after it closed, so it is the same
// when Archicad's dialog auto close presses OK at once.
class QuickPickDialog :
    public DG::ModalDialog,
    public DG::PanelObserver,
    public DG::ButtonItemObserver,
    public DG::TextEditBaseObserver,
    public DG::ListBoxObserver,
    public DG::LowLevelKeyboardHandler
{
public:
    QuickPickDialog (const GS::UniString& title, const GS::UniString& prompt, const GS::Array<QuickPickItem>& quickPickItems,
                     bool isMultiSelect, bool isCustomTextAllowed, const GS::UniString& value, const GS::Array<bool>& preselected) :
        DG::ModalDialog (ACAPI_GetOwnResModule (), ID_QUICK_PICK_DIALOG, ACAPI_GetOwnResModule ()),
        okButton (GetReference (), ID_QUICK_PICK_DIALOG_OK_BUTTON),
        cancelButton (GetReference (), ID_QUICK_PICK_DIALOG_CANCEL_BUTTON),
        promptText (GetReference (), ID_QUICK_PICK_DIALOG_PROMPT),
        searchEdit (GetReference (), ID_QUICK_PICK_DIALOG_SEARCH),
        singleList (GetReference (), ID_QUICK_PICK_DIALOG_SINGLE_LIST),
        multiList (GetReference (), ID_QUICK_PICK_DIALOG_MULTI_LIST),
        countText (GetReference (), ID_QUICK_PICK_DIALOG_COUNT),
        items (quickPickItems),
        multiSelect (isMultiSelect),
        allowCustomText (isCustomTextAllowed),
        chosen (preselected)
    {
        SetTitle (title);
        promptText.SetText (prompt);
        searchEdit.SetText (value);
        if (multiSelect) {
            singleList.Hide ();
        } else {
            multiList.Hide ();
        }
        DG::ListBox& list = GetList ();
        const short width = list.GetItemWidth ();
        const short labelEnd = static_cast<short> (width * 3 / 5);
        list.SetTabFieldCount (2);
        list.SetTabFieldProperties (1, 0, labelEnd, DG::ListBox::Left, DG::ListBox::EndTruncate, false);
        list.SetTabFieldProperties (2, labelEnd, width, DG::ListBox::Left, DG::ListBox::EndTruncate, false);

        Refilter ();

        DG::LowLevelKeyboardHandler::InstallHandler (*this);
        Attach (*this);
        okButton.Attach (*this);
        cancelButton.Attach (*this);
        searchEdit.Attach (*this);
        list.Attach (*this);
    }

    virtual ~QuickPickDialog ()
    {
        DG::LowLevelKeyboardHandler::RemoveHandler (*this);
        Detach (*this);
        okButton.Detach (*this);
        cancelButton.Detach (*this);
        searchEdit.Detach (*this);
        GetList ().Detach (*this);
    }

    // The items chosen, in the order of the items given.
    GS::Array<UIndex> GetChosenItems () const
    {
        GS::Array<UIndex> result;
        for (UIndex index = 0; index < chosen.GetSize (); ++index) {
            if (chosen[index]) {
                result.Push (index);
            }
        }
        return result;
    }

    // The text typed, trimmed, when allowCustomText and no item is chosen; otherwise empty.
    GS::UniString GetCustomText () const
    {
        if (!allowCustomText || !GetChosenItems ().IsEmpty ()) {
            return GS::EmptyUniString;
        }
        GS::UniString text = searchEdit.GetText ();
        text.Trim ();
        return text;
    }

private:
    DG::ListBox& GetList ()
    {
        if (multiSelect) {
            return multiList;
        }
        return singleList;
    }

    static bool Matches (const QuickPickItem& item, const GS::Array<GS::UniString>& words)
    {
        for (const GS::UniString& word : words) {
            if (!item.searchText.Contains (word)) {
                return false;
            }
        }
        return true;
    }

    void ClearChosen ()
    {
        for (UIndex index = 0; index < chosen.GetSize (); ++index) {
            chosen[index] = false;
        }
    }

    // Lists the items the search text matches. In a single selection list the item chosen before stays chosen when
    // it is still listed, else the first row is; a multiple selection list shows the items chosen as selected.
    void Refilter ()
    {
        filteredText = searchEdit.GetText ();
        const GS::UniString filter = GetLowerCasedString (filteredText);
        GS::Array<GS::UniString> words;
        filter.Split (" \t", GS::UniString::SkipEmptyParts, &words);

        DG::ListBox& list = GetList ();
        list.DisableDraw ();
        if (list.GetItemCount () > 0) {
            list.DeleteItem (DG::ListBox::AllItems);
        }
        shownItems.Clear ();
        const Gfx::Color grey (128, 128, 128);
        short rowToSelect = 0;
        for (UIndex index = 0; index < items.GetSize (); ++index) {
            if (!Matches (items[index], words)) {
                continue;
            }
            shownItems.Push (index);
            const short row = static_cast<short> (shownItems.GetSize ());
            list.AppendItem ();
            list.SetTabItemText (row, 1, items[index].label);
            list.SetTabItemText (row, 2, items[index].detail);
            list.SetTabItemColor (row, 2, grey);
            if (chosen[index]) {
                if (multiSelect) {
                    list.SelectItem (row);
                } else if (rowToSelect == 0) {
                    rowToSelect = row;
                }
            }
        }
        if (!multiSelect) {
            ClearChosen ();
            if (rowToSelect == 0 && !shownItems.IsEmpty ()) {
                rowToSelect = 1;
            }
            if (rowToSelect > 0) {
                list.SelectItem (rowToSelect);
                chosen[shownItems[rowToSelect - 1]] = true;
            }
        }
        list.EnableDraw ();
        list.Redraw ();

        countText.SetText (GS::UniString::Printf ("%u of %u", shownItems.GetSize (), items.GetSize ()));
        UpdateOkButton ();
    }

    // Archicad reports a typed text only about a second later (TextEditChanged, seen in 30), so a key or OK pressed
    // right after typing would still act on the list of the text before.
    void RefilterIfTyped ()
    {
        if (searchEdit.GetText () != filteredText) {
            Refilter ();
        }
    }

    // Reads the rows selected in the list into chosen; in a multiple selection list the items the filter hides keep
    // their state.
    void ReadSelection ()
    {
        if (multiSelect) {
            for (UIndex index : shownItems) {
                chosen[index] = false;
            }
        } else {
            ClearChosen ();
        }
        for (short row : GetList ().GetSelectedItems ()) {
            if (row >= 1 && static_cast<UIndex> (row) <= shownItems.GetSize ()) {
                chosen[shownItems[row - 1]] = true;
            }
        }
        UpdateOkButton ();
    }

    void UpdateOkButton ()
    {
        okButton.SetStatus (!GetChosenItems ().IsEmpty () || !GetCustomText ().IsEmpty ());
    }

    // Up and Down from the search field: the row above or below the selected one becomes the only one selected, and
    // the list scrolls to it.
    void MoveSelection (short step)
    {
        DG::ListBox& list = GetList ();
        const short count = list.GetItemCount ();
        if (count == 0) {
            return;
        }
        short row = list.GetSelectedItem ();
        if (row <= 0) {
            row = step > 0 ? 1 : count;
        } else {
            row = static_cast<short> (row + step);
            if (row < 1) {
                row = 1;
            } else if (row > count) {
                row = count;
            }
        }
        if (multiSelect) {
            list.DeselectItem (DG::ListBox::AllItems);
        }
        list.SelectItem (row);

        const short itemHeight = list.GetItemHeight ();
        const short visibleRows = itemHeight > 0 ? static_cast<short> (list.GetHeight () / itemHeight) : 1;
        const short top = list.GetScrollPosition ();
        if (row < top) {
            list.SetScrollPosition (row);
        } else if (visibleRows > 0 && row >= top + visibleRows) {
            list.SetScrollPosition (static_cast<short> (row - visibleRows + 1));
        }
        ReadSelection ();
    }

    // Up and Down while the search field has the focus. The field takes these keys before a hot key of the dialog
    // sees them (tried in Archicad 30), so they are taken before the field, as Archicad's own searchable lists do. In
    // the list itself they work as in every list.
    using DG::LowLevelKeyboardHandler::KeyPressed;
    virtual DG::EventHandlerResultType KeyPressed (const DG::Key::Code& code, DG::Item** /*item*/) override
    {
        short focusDialog = 0;
        short focusItem = 0;
        DGGetFocus (GetId (), &focusDialog, &focusItem);
        if (!code.IsSpecial () || focusDialog != GetId () || focusItem != ID_QUICK_PICK_DIALOG_SEARCH) {
            return DG::NotProcessedEvent;
        }
        RefilterIfTyped ();
        if (code.GetSpecialKey () == DG::Key::Up) {
            MoveSelection (-1);
        } else if (code.GetSpecialKey () == DG::Key::Down) {
            MoveSelection (1);
        } else {
            return DG::NotProcessedEvent;
        }
        return DG::ProcessedEvent;
    }

    virtual void PanelOpened (const DG::PanelOpenEvent&) override
    {
        searchEdit.SetFocus ();
    }

    virtual void ButtonClicked (const DG::ButtonClickEvent& ev) override
    {
        if (ev.GetSource () == &okButton) {
            RefilterIfTyped ();
            if (okButton.IsEnabled ()) {
                PostCloseRequest (DG::ModalDialog::Accept);
            }
        } else if (ev.GetSource () == &cancelButton) {
            PostCloseRequest (DG::ModalDialog::Cancel);
        }
    }

    virtual void TextEditChanged (const DG::TextEditChangeEvent&) override
    {
        RefilterIfTyped ();
    }

    virtual void ListBoxSelectionChanged (const DG::ListBoxSelectionEvent&) override
    {
        ReadSelection ();
    }

    virtual void ListBoxDoubleClicked (const DG::ListBoxDoubleClickEvent&) override
    {
        ReadSelection ();
        if (!GetChosenItems ().IsEmpty ()) {
            PostCloseRequest (DG::ModalDialog::Accept);
        }
    }

    DG::Button           okButton;
    DG::Button           cancelButton;
    DG::LeftText         promptText;
    DG::TextEdit         searchEdit;
    DG::SingleSelListBox singleList;
    DG::MultiSelListBox  multiList;
    DG::LeftText         countText;

    const GS::Array<QuickPickItem>& items;
    const bool                      multiSelect;
    const bool                      allowCustomText;
    GS::Array<bool>                 chosen;       // per item
    GS::Array<UIndex>               shownItems;   // the item of each row
    GS::UniString                   filteredText; // the text the list was filtered by last
};

}

ShowQuickPickCommand::ShowQuickPickCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String ShowQuickPickCommand::GetName () const
{
    return "ShowQuickPick";
}

GS::Optional<GS::UniString> ShowQuickPickCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "items": {
                "type": "array",
                "description": "The items to choose from, listed in this order.",
                "items": {
                    "type": "object",
                    "properties": {
                        "id": {
                            "type": "string",
                            "description": "What the answer gives for this item, e.g. the guid of a view or the name of an option. Unique among the items."
                        },
                        "label": {
                            "type": "string",
                            "description": "The text listed for the item."
                        },
                        "detail": {
                            "type": "string",
                            "description": "A second, grey column after the label, e.g. the kind of item. The filter searches it too."
                        }
                    },
                    "additionalProperties": false,
                    "required": ["id", "label"]
                },
                "minItems": 1,
                "maxItems": 30000
            },
            "title": {
                "type": "string",
                "description": "The title of the dialog. Quick Pick by default."
            },
            "placeholder": {
                "type": "string",
                "description": "The text above the search field, e.g. what to choose. Type to filter: by default."
            },
            "value": {
                "type": "string",
                "description": "The text the search field starts with, which filters the list at once."
            },
            "selectedIds": {
                "type": "array",
                "description": "The ids of the items selected when the dialog opens. Without multiSelect the first of them the filter lists is selected; without any, the first item listed is.",
                "items": {
                    "type": "string"
                }
            },
            "multiSelect": {
                "type": "boolean",
                "description": "Lets the user choose several items (Ctrl, Command on a Mac, or Shift click); the answer gives their ids. False by default."
            },
            "allowCustomText": {
                "type": "boolean",
                "description": "Lets the user choose the text typed in the search field when no item is chosen, e.g. when the filter lists none; the answer gives the text. False by default."
            }
        },
        "additionalProperties": false,
        "required": ["items"]
    })";
}

GS::Optional<GS::UniString> ShowQuickPickCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "cancelled": {
                "type": "boolean",
                "description": "True when the user closed the dialog with Cancel or Esc; then nothing else is returned."
            },
            "id": {
                "type": "string",
                "description": "Without multiSelect, the id of the item chosen."
            },
            "ids": {
                "type": "array",
                "description": "With multiSelect, the ids of the items chosen, in the order of the items given, also those the filter hid when the user pressed OK.",
                "items": {
                    "type": "string"
                }
            },
            "text": {
                "type": "string",
                "description": "With allowCustomText, the text typed in the search field when the user chose no item."
            }
        },
        "additionalProperties": false,
        "required": ["cancelled"]
    })";
}

GS::ObjectState ShowQuickPickCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::Array<GS::ObjectState> itemObjects;
    parameters.Get ("items", itemObjects);
    if (itemObjects.IsEmpty ()) {
        return CreateErrorResponse (APIERR_BADPARS, "items is empty: give at least one item to choose from.");
    }
    if (itemObjects.GetSize () > MaxQuickPickItems) {
        return CreateErrorResponse (APIERR_BADPARS, GS::UniString::Printf ("items has %u items; at most %u can be listed.", itemObjects.GetSize (), MaxQuickPickItems));
    }

    GS::Array<QuickPickItem> items;
    GS::HashTable<GS::UniString, UIndex> indexOfId;
    for (const GS::ObjectState& itemObject : itemObjects) {
        QuickPickItem item;
        itemObject.Get ("id", item.id);
        itemObject.Get ("label", item.label);
        itemObject.Get ("detail", item.detail);
        if (indexOfId.ContainsKey (item.id)) {
            return CreateErrorResponse (APIERR_BADPARS, "Two items have the id " + item.id + "; the ids must be unique.");
        }
        item.searchText = GetLowerCasedString (item.label + " " + item.detail);
        indexOfId.Add (item.id, items.GetSize ());
        items.Push (item);
    }

    GS::Array<bool> preselected;
    for (UIndex index = 0; index < items.GetSize (); ++index) {
        preselected.Push (false);
    }
    GS::Array<GS::UniString> selectedIds;
    parameters.Get ("selectedIds", selectedIds);
    for (const GS::UniString& selectedId : selectedIds) {
        if (!indexOfId.ContainsKey (selectedId)) {
            return CreateErrorResponse (APIERR_BADPARS, "selectedIds names " + selectedId + ", which is not the id of an item.");
        }
        preselected[indexOfId[selectedId]] = true;
    }

    bool multiSelect = false;
    parameters.Get ("multiSelect", multiSelect);
    bool allowCustomText = false;
    parameters.Get ("allowCustomText", allowCustomText);
    GS::UniString title;
    if (!parameters.Get ("title", title) || title.IsEmpty ()) {
        title = "Quick Pick";
    }
    GS::UniString prompt;
    if (!parameters.Get ("placeholder", prompt) || prompt.IsEmpty ()) {
        prompt = "Type to filter:";
    }
    GS::UniString value;
    parameters.Get ("value", value);

    QuickPickDialog dialog (title, prompt, items, multiSelect, allowCustomText, value, preselected);
    if (!dialog.Invoke ()) {
        return GS::ObjectState ("cancelled", true);
    }

    const GS::Array<UIndex> chosenItems = dialog.GetChosenItems ();
    GS::ObjectState response ("cancelled", false);
    if (!chosenItems.IsEmpty ()) {
        if (multiSelect) {
            GS::Array<GS::UniString> ids;
            for (UIndex index : chosenItems) {
                ids.Push (items[index].id);
            }
            response.Add ("ids", ids);
        } else {
            response.Add ("id", items[chosenItems[0]].id);
        }
        return response;
    }
    const GS::UniString text = dialog.GetCustomText ();
    if (!text.IsEmpty ()) {
        response.Add ("text", text);
        return response;
    }
    // OK is disabled without a choice; should a dialog close with OK all the same, no choice is claimed.
    return GS::ObjectState ("cancelled", true);
}
