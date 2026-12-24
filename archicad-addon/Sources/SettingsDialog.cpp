#include "SettingsDialog.hpp"

#include "Config.hpp"
#include "OfficePolicy.hpp"
#include "OnlineCheckRules.hpp"
#include "ResourceIds.hpp"
#include "TapirPalette.hpp"

#include "APIEnvir.h"
#include "ACAPinc.h"

#include "FileSystem.hpp"

#include <string>

namespace {

GS::UniString SettingsText (short index)
{
    return RSGetIndString (ID_SETTINGS_STRINGS, index, ACAPI_GetOwnResModule ());
}

std::string Utf8Of (const GS::UniString& text)
{
    return std::string (text.ToCStr (CC_UTF8).Get ());
}

// The items of the Online checks pop-up, in their order (1-based).
const OnlineChecksSetting OnlineChecksItems[] = {
    OnlineChecksSetting::EveryStart,
    OnlineChecksSetting::Daily,
    OnlineChecksSetting::OnRequest
};
const short OnlineChecksItemTexts[] = {
    ID_SETTINGS_STRINGS_ONLINE_EVERY_START,
    ID_SETTINGS_STRINGS_ONLINE_DAILY,
    ID_SETTINGS_STRINGS_ONLINE_ON_REQUEST
};
constexpr short OnlineChecksItemCount = 3;

OnlineChecksSetting CurrentOnlineChecksSetting ()
{
    return ReadOnlineChecksSetting (Utf8Of (Config::Instance ().OnlineChecksValue ()));
}

// The items of the Updates pop-up: Stable, then Beta.
constexpr short StableChannelItem = 1;
constexpr short BetaChannelItem = 2;

bool IsBetaChannelSet ()
{
    return IsBetaUpdateChannel (Utf8Of (Config::Instance ().UpdateChannelValue ()));
}

GS::UniString Trimmed (const GS::UniString& text)
{
    GS::UniString trimmed = text;
    trimmed.Trim ();
    return trimmed;
}

}

SettingsDialog::SettingsDialog () :
    DG::ModalDialog (ACAPI_GetOwnResModule (), ID_SETTINGS_DIALOG, ACAPI_GetOwnResModule ()),
    okButton (GetReference (), ID_SETTINGS_DIALOG_OK_BUTTON),
    cancelButton (GetReference (), ID_SETTINGS_DIALOG_CANCEL_BUTTON),
    onlineChecksPopUp (GetReference (), ID_SETTINGS_DIALOG_ONLINE_POPUP),
    updateChannelPopUp (GetReference (), ID_SETTINGS_DIALOG_CHANNEL_POPUP),
    askUpdateAtStartCheckBox (GetReference (), ID_SETTINGS_DIALOG_ASK_UPDATE_START_CHECK),
    askUpdateCheckBox (GetReference (), ID_SETTINGS_DIALOG_ASK_UPDATE_CHECK),
    uvLocationEdit (GetReference (), ID_SETTINGS_DIALOG_UV_EDIT),
    uvBrowseButton (GetReference (), ID_SETTINGS_DIALOG_UV_BROWSE_BUTTON),
    pythonLocationEdit (GetReference (), ID_SETTINGS_DIALOG_PYTHON_EDIT),
    pythonBrowseButton (GetReference (), ID_SETTINGS_DIALOG_PYTHON_BROWSE_BUTTON)
{
    okButton.Attach (*this);
    cancelButton.Attach (*this);
    uvBrowseButton.Attach (*this);
    pythonBrowseButton.Attach (*this);
    onlineChecksPopUp.Attach (*this);

    // What config.json holds now (Config::Instance reads it again when it was edited by hand since).
    const Config& config = Config::Instance ();
    const OnlineChecksSetting setting = CurrentOnlineChecksSetting ();
    for (short i = 0; i < OnlineChecksItemCount; ++i) {
        onlineChecksPopUp.AppendItem ();
        onlineChecksPopUp.SetItemText (DG::PopUp::BottomItem, SettingsText (OnlineChecksItemTexts[i]));
        if (OnlineChecksItems[i] == setting) {
            onlineChecksPopUp.SelectItem (static_cast<short> (i + 1));
        }
    }
    for (const int textIndex : { ID_SETTINGS_STRINGS_CHANNEL_STABLE, ID_SETTINGS_STRINGS_CHANNEL_BETA }) {
        updateChannelPopUp.AppendItem ();
        updateChannelPopUp.SetItemText (DG::PopUp::BottomItem, SettingsText (static_cast<short> (textIndex)));
    }
    updateChannelPopUp.SelectItem (IsBetaChannelSet () ? BetaChannelItem : StableChannelItem);
    // Where the office installs Tapir (OfficePolicy.hpp), Tapir offers no update of either channel.
    updateChannelPopUp.SetStatus (OfficePolicy::Current ().addOnUpdates != OfficePolicy::AddOnUpdates::Office);
    askUpdateAtStartCheckBox.SetState (config.AskUpdatingAddOnAtStart ());
    askUpdateCheckBox.SetState (config.AskUpdatingAddOnBeforeEachExecution ());
    EnableUpdateQuestions ();
    uvLocationEdit.SetText (config.uvLocation ());
    pythonLocationEdit.SetText (config.pythonLocation ());
}

SettingsDialog::~SettingsDialog ()
{
    okButton.Detach (*this);
    cancelButton.Detach (*this);
    uvBrowseButton.Detach (*this);
    pythonBrowseButton.Detach (*this);
    onlineChecksPopUp.Detach (*this);
}

OnlineChecksSetting SettingsDialog::SelectedOnlineChecksSetting () const
{
    const short selected = onlineChecksPopUp.GetSelectedItem ();
    return (selected >= 1 && selected <= OnlineChecksItemCount) ?
        OnlineChecksItems[selected - 1] : CurrentOnlineChecksSetting ();
}

void SettingsDialog::EnableUpdateQuestions ()
{
    // With "Only when I ask" Tapir does not look for a new version by itself, so there is nothing to ask about. The
    // boxes keep their state, which is saved as it is.
    // An office policy's addOn.updates other than "offer" turns the start's lookup off whatever is chosen here, and
    // this window never turns it back on (#4398).
    const bool looksByItself = SelectedOnlineChecksSetting () != OnlineChecksSetting::OnRequest &&
        OfficePolicy::Current ().LooksForAddOnUpdateByItself ();
    askUpdateAtStartCheckBox.SetStatus (looksByItself);
    askUpdateCheckBox.SetStatus (looksByItself);
}

void SettingsDialog::PopUpChanged (const DG::PopUpChangeEvent& ev)
{
    if (ev.GetSource () == &onlineChecksPopUp) {
        EnableUpdateQuestions ();
    }
}

void SettingsDialog::Open ()
{
    SettingsDialog dialog;
    dialog.Invoke ();
}

void SettingsDialog::ButtonClicked (const DG::ButtonClickEvent& ev)
{
    if (ev.GetSource () == &okButton) {
        // A file that cannot be written keeps the dialog open, so what was entered is not lost.
        if (Save ()) {
            PostCloseRequest (DG::ModalDialog::Accept);
        }
    } else if (ev.GetSource () == &cancelButton) {
        PostCloseRequest (DG::ModalDialog::Cancel);
    } else if (ev.GetSource () == &uvBrowseButton) {
        Browse (uvLocationEdit, ID_SETTINGS_STRINGS_SELECT_UV_TITLE);
    } else if (ev.GetSource () == &pythonBrowseButton) {
        Browse (pythonLocationEdit, ID_SETTINGS_STRINGS_SELECT_PYTHON_TITLE);
    }
}

void SettingsDialog::Browse (DG::TextEdit& edit, short titleIndex)
{
    DG::FileDialog dialog (DG::FileDialog::OpenFile);
    dialog.SetHeader (SettingsText (titleIndex));
    dialog.SetOKButtonText (SettingsText (ID_SETTINGS_STRINGS_SELECT_BUTTON));

    // Opens in the folder of the file the field names, when there is one.
    const GS::UniString current = Trimmed (edit.GetText ());
    if (current.Contains ("/") || current.Contains ("\\")) {
        IO::Location folder (current);
        folder.DeleteLastLocalName ();
        bool exists = false;
        if (IO::fileSystem.Contains (folder, &exists) == NoError && exists) {
            dialog.SetFolder (folder);
        }
    }

    if (!dialog.Invoke () || dialog.GetSelectionCount () == 0) {
        return;
    }
    GS::UniString path;
    dialog.GetSelectedFile (0).ToPath (&path);
    edit.SetText (path);
}

bool SettingsDialog::Save ()
{
    Config& config = Config::Instance ();

    const OnlineChecksSetting setting = SelectedOnlineChecksSetting ();
    const bool useBetaChannel = updateChannelPopUp.GetSelectedItem () == BetaChannelItem;
    const bool askUpdateAtStart = askUpdateAtStartCheckBox.IsChecked ();
    const bool askUpdate = askUpdateCheckBox.IsChecked ();
    const GS::UniString uvLocation = Trimmed (uvLocationEdit.GetText ());
    const GS::UniString pythonLocation = Trimmed (pythonLocationEdit.GetText ());

    // Only the members whose value changed are written: a file without a key keeps going without it.
    const bool onlineChanged = setting != CurrentOnlineChecksSetting ();
    const bool channelChanged = useBetaChannel != IsBetaChannelSet ();
    const bool askAtStartChanged = askUpdateAtStart != config.AskUpdatingAddOnAtStart ();
    const bool askChanged = askUpdate != config.AskUpdatingAddOnBeforeEachExecution ();
    const bool uvChanged = uvLocation != config.uvLocation ();
    const bool pythonChanged = pythonLocation != config.pythonLocation ();
    if (!onlineChanged && !channelChanged && !askAtStartChanged && !askChanged && !uvChanged && !pythonChanged) {
        return true;
    }

    const bool saved = config.EditFile ([&] (std::string& text) {
        std::string result;
        if (onlineChanged) {
            if (!SetTopLevelJsonString (text, "onlineChecks", OnlineChecksSettingName (setting), result)) {
                return false;
            }
            text = result;
        }
        if (channelChanged) {
            if (!SetTopLevelJsonString (text, "updateChannel", UpdateChannelName (useBetaChannel), result)) {
                return false;
            }
            text = result;
        }
        if (askAtStartChanged) {
            if (!SetTopLevelJsonBool (text, "askUpdatingAddOnAtStart", askUpdateAtStart, result)) {
                return false;
            }
            text = result;
        }
        if (askChanged) {
            if (!SetTopLevelJsonBool (text, "askUpdatingAddOnBeforeEachExecution", askUpdate, result)) {
                return false;
            }
            text = result;
        }
        if (uvChanged) {
            if (!SetTopLevelJsonString (text, "uvLocation", Utf8Of (uvLocation), result)) {
                return false;
            }
            text = result;
        }
        if (pythonChanged) {
            if (!SetTopLevelJsonString (text, "pythonLocation", Utf8Of (pythonLocation), result)) {
                return false;
            }
            text = result;
        }
        return true;
    });

    if (!saved) {
        DGAlert (DG_ERROR, SettingsText (ID_SETTINGS_STRINGS_SAVE_FAILED_TITLE),
            GS::UniString::Printf (SettingsText (ID_SETTINGS_STRINGS_SAVE_FAILED_TEXT),
                Config::GetConfigFileLocation ().ToDisplayText ().ToPrintf ()),
            "", SettingsText (ID_SETTINGS_STRINGS_OK));
    } else if (channelChanged) {
        TapirPalette::UpdateChannelChanged ();
    }
    return saved;
}
