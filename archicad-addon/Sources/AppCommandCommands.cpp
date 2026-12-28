#include "AppCommandCommands.hpp"
#include "ObjectState.hpp"
#include "MigrationHelper.hpp"

#include "DG.h"
#include "DGApplication.hpp"
#include "DGCommandDescriptor.hpp"

#include <algorithm>
#include <vector>

namespace {

// The menu text without the "&" marks of the mnemonic letters, in the language of Archicad.
const GS::UniString& GetMenuText (const DG::CommandDescriptor& descriptor)
{
#ifdef ServerMainVers_3000
    return descriptor.GetDisplayText ();
#else
    return descriptor.GetCleanText ();
#endif
}

// A menu item that opens a dialog mostly ends its text with an ellipsis, on Windows and on macOS. Some add-ons put
// a space after it ("New PARAM-O Object\u2026 ").
bool EndsWithEllipsis (const GS::UniString& menuText)
{
    static const GS::UniString ellipsis ("\xE2\x80\xA6", CC_UTF8);
    GS::UniString text = menuText;
    text.TrimRight ();
    return text.EndsWith (GS::UniString ("...")) || text.EndsWith (ellipsis);
}

// Archicad's own menu commands that open a modal dialog or alert although their text has no ellipsis, in
// Archicad's menus too. The command table has no flag for a dialog, so these are the ones found by running them
// (Archicad 29.2 and 30.1, macOS). Edit > Element Settings > Tool Settings is "<Tool> Default Settings" or
// "<Tool> Selection Settings" while a tool or a selection is current; Check for inverted elements always ends in
// an alert with its result.
bool OpensDialogWithoutEllipsis (const DG::Command& command)
{
    enum : ULong { NewMasterLayout = 530, ToolSettings = 797, CheckForInvertedElements = 855, ProjectPreviewInBIMx = 2828 };
    if (command.GetDeveloperId () != 0 || command.GetProductId () != 0) {
        return false;
    }
    const ULong commandId = command.GetCommandId ();
    return commandId == NewMasterLayout || commandId == ToolSettings || commandId == CheckForInvertedElements ||
        commandId == ProjectPreviewInBIMx;
}

bool OpensDialog (const DG::CommandDescriptor& descriptor)
{
    return EndsWithEllipsis (GetMenuText (descriptor)) || OpensDialogWithoutEllipsis (descriptor.GetCommand ());
}

// Archicad's own File menu commands that ask whether to save the project's changes, or open the Save dialog for an
// untitled project, without an ellipsis in their text. SaveProject, OpenProject and QuitArchicad do these instead.
bool AsksToSave (const DG::Command& command)
{
    enum : ULong { NewAndResetAll = 514, Save = 518, Quit = 528, CloseProject = 537 };
    if (command.GetDeveloperId () != 0 || command.GetProductId () != 0) {
        return false;
    }
    const ULong commandId = command.GetCommandId ();
    return commandId == NewAndResetAll || commandId == Save || commandId == Quit || commandId == CloseProject;
}

// Window > Close Tab and the tab bar's context menu Close Tab. The Floor Plan's tab is the project window itself:
// closing it closes the project, which asks whether to save ("Close Tab Project", Archicad 30).
bool ClosesProjectTab (const DG::Command& command)
{
    enum : ULong { CloseTab = 2582, CloseTabOfContextMenu = 10047 };
    if (command.GetDeveloperId () != 0 || command.GetProductId () != 0) {
        return false;
    }
    if (command.GetCommandId () != CloseTab && command.GetCommandId () != CloseTabOfContextMenu) {
        return false;
    }
    API_WindowInfo windowInfo = {};
    return ACAPI_Window_GetCurrentWindow (&windowInfo) != NoError || windowInfo.typeID == APIWind_FloorPlanID;
}

GS::ObjectState CreateAppCommandIdObjectState (const DG::Command& command)
{
    GS::ObjectState appCommandId;
    appCommandId.Add ("commandId", static_cast<UInt32> (command.GetCommandId ()));
    appCommandId.Add ("developerId", static_cast<UInt32> (command.GetDeveloperId ()));
    appCommandId.Add ("productId", static_cast<UInt32> (command.GetProductId ()));
    return appCommandId;
}

bool GetAppCommandFromObjectState (const GS::ObjectState& appCommandId, DG::Command& command)
{
    UInt32 commandId = 0;
    UInt32 developerId = 0;
    UInt32 productId = 0;
    if (!appCommandId.Get ("commandId", commandId) || !appCommandId.Get ("developerId", developerId) || !appCommandId.Get ("productId", productId)) {
        return false;
    }
    command = DG::Command (commandId, developerId, productId);
    return true;
}

}

// ---------------------------------------------------------------------------
// GetAppCommands
// ---------------------------------------------------------------------------

GetAppCommandsCommand::GetAppCommandsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetAppCommandsCommand::GetName () const
{
    return "GetAppCommands";
}

GS::Optional<GS::UniString> GetAppCommandsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "text": {
                "type": "string",
                "description": "Only the commands whose menu text contains this text, ignoring case, e.g. 'Undo' or 'Close'. The texts are in the language of Archicad. Default: every command."
            }
        },
        "additionalProperties": false,
        "required": []
    })";
}

GS::Optional<GS::UniString> GetAppCommandsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "appCommands": {
                "type": "array",
                "description": "The commands of Archicad's command table (the menu items, the commands of add-ons included) that have a menu text, sorted by their text.",
                "items": {
                    "type": "object",
                    "properties": {
                        "appCommandId": {
                            "$ref": "#/AppCommandId"
                        },
                        "text": {
                            "type": "string",
                            "description": "The menu text as Archicad shows it now, in its language. Some commands change it with the project's state, e.g. 'Undo Create Morph'."
                        },
                        "category": {
                            "type": "string",
                            "description": "The command's category in the Work Environment's shortcut and menu lists, e.g. 'Edit'."
                        },
                        "isEnabled": {
                            "type": "boolean",
                            "description": "Whether the menu item can be chosen now. ExecuteAppCommand refuses a command that is not enabled."
                        },
                        "isChecked": {
                            "type": "boolean",
                            "description": "Whether the menu item shows a tick, for the commands that switch something on and off."
                        },
                        "opensDialog": {
                            "type": "boolean",
                            "description": "The command opens a dialog: its menu text ends with an ellipsis, or it is one of Archicad's own commands that open one without, Edit > Element Settings > Tool Settings ('Wall Selection Settings' while a wall is selected), Edit > Check for inverted elements (an alert with its result), Document > Layout Book > New Master Layout and File > Info > Project Preview & Architect Credits in BIMx. An add-on's command without an ellipsis may open one too. ExecuteAppCommand refuses it, as a modal dialog stops Archicad answering any call until someone closes it. It also refuses File > New & Reset All, Save, Quit and Close Project, which can ask whether to save, and Close Tab while the Floor Plan is current, as its tab is the project window."
                        }
                    },
                    "additionalProperties": false,
                    "required": [
                        "appCommandId",
                        "text",
                        "category",
                        "isEnabled",
                        "isChecked",
                        "opensDialog"
                    ]
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "appCommands"
        ]
    })";
}

GS::ObjectState GetAppCommandsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString textFilter;
    parameters.Get ("text", textFilter);
    textFilter.SetToLowerCase ();

    std::vector<const DG::CommandDescriptor*> descriptors;
    const DG::CommandTable& commandTable = DG::CommandDescriptor::GetCommandTable ();
    for (auto it = commandTable.EnumerateValues (); it != nullptr; ++it) {
        const DG::CommandDescriptor* descriptor = *it;
        if (descriptor == nullptr) {
            continue;
        }
        const GS::UniString& text = GetMenuText (*descriptor);
        if (text.IsEmpty ()) {
            continue;
        }
        if (!textFilter.IsEmpty ()) {
            GS::UniString lowerText = text;
            lowerText.SetToLowerCase ();
            if (!lowerText.Contains (textFilter)) {
                continue;
            }
        }
        descriptors.push_back (descriptor);
    }
    std::sort (descriptors.begin (), descriptors.end (), [] (const DG::CommandDescriptor* a, const DG::CommandDescriptor* b) {
        return GetMenuText (*a).IsLess (GetMenuText (*b), CaseInsensitive);
    });

    GS::ObjectState response;
    const auto& appCommands = response.AddList<GS::ObjectState> ("appCommands");
    for (const DG::CommandDescriptor* descriptor : descriptors) {
        const GS::UniString& text = GetMenuText (*descriptor);
        GS::ObjectState appCommand;
        appCommand.Add ("appCommandId", CreateAppCommandIdObjectState (descriptor->GetCommand ()));
        appCommand.Add ("text", text);
        appCommand.Add ("category", descriptor->GetCategory ());
        appCommand.Add ("isEnabled", descriptor->IsEnabled ());
        appCommand.Add ("isChecked", descriptor->IsChecked ());
        appCommand.Add ("opensDialog", OpensDialog (*descriptor));
        appCommands (appCommand);
    }
    return response;
}

// ---------------------------------------------------------------------------
// ExecuteAppCommand
// ---------------------------------------------------------------------------

ExecuteAppCommandCommand::ExecuteAppCommandCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String ExecuteAppCommandCommand::GetName () const
{
    return "ExecuteAppCommand";
}

GS::Optional<GS::UniString> ExecuteAppCommandCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "appCommandId": {
                "$ref": "#/AppCommandId"
            },
            "text": {
                "type": "string",
                "description": "Run the command only if its menu text is exactly this now, as GetAppCommands returned it, e.g. 'Undo Create Morph'. An Undo given the text of the step it should take back is refused when another script or the user has made a step since. Default: any text."
            }
        },
        "additionalProperties": false,
        "required": [
            "appCommandId"
        ]
    })";
}

GS::Optional<GS::UniString> ExecuteAppCommandCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState ExecuteAppCommandCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState appCommandId;
    DG::Command command;
    if (!parameters.Get ("appCommandId", appCommandId) || !GetAppCommandFromObjectState (appCommandId, command)) {
        return CreateFailedExecutionResult (APIERR_BADPARS, "appCommandId needs its commandId, developerId and productId.");
    }

    DG::CommandDescriptor* const* descriptor = DG::CommandDescriptor::GetCommandTable ().GetPtr (command);
    if (descriptor == nullptr || *descriptor == nullptr) {
        return CreateFailedExecutionResult (APIERR_BADID, "Archicad has no command with this appCommandId. GetAppCommands lists them.");
    }
    const GS::UniString& text = GetMenuText (**descriptor);
    GS::UniString expectedText;
    if (parameters.Get ("text", expectedText) && expectedText != text) {
        return CreateFailedExecutionResult (APIERR_REFUSEDCMD, "The command's menu text is '" + text + "' now, not '" + expectedText + "'.");
    }
    if (OpensDialog (**descriptor)) {
        return CreateFailedExecutionResult (APIERR_REFUSEDCMD, "'" + text + "' opens a dialog, which would stop Archicad answering until someone closes it.");
    }
    if (ClosesProjectTab (command)) {
        return CreateFailedExecutionResult (APIERR_REFUSEDCMD, "The Floor Plan's tab is the project window: closing it closes the project, which can ask whether to save. Use ChangeWindow to make another tab current first.");
    }
    if (AsksToSave (command)) {
        return CreateFailedExecutionResult (APIERR_REFUSEDCMD, "'" + text + "' can ask whether to save the project, which would stop Archicad answering until someone answers. Use SaveProject, OpenProject or QuitArchicad.");
    }
    if (!(*descriptor)->IsEnabled ()) {
        return CreateFailedExecutionResult (APIERR_REFUSEDCMD, "'" + text + "' is not enabled now.");
    }

    if (DGIsInModalState ()) {
        return CreateFailedExecutionResult (APIERR_REFUSEDCMD, "A dialog is open in Archicad; it would run '" + text + "' only after someone closes it.");
    }

    DG::Application* application = DG::Application::GetInstance ();
    if (application == nullptr || !application->PostCommandMessage (command)) {
        return CreateFailedExecutionResult (APIERR_GENERAL, "Archicad did not take the command '" + text + "'.");
    }
    return CreateSuccessfulExecutionResult ();
}
