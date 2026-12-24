#pragma once

#include "DGModule.hpp"
#include "OnlineCheckRules.hpp"

// Tapir > Settings...: the settings of Documents/Tapir/config.json a user sets by hand, the onlineChecks setting
// (OnlineCheckRules.hpp), the update channel (updateChannel: Stable or Beta), when to ask about an update an online check found (askUpdatingAddOnAtStart,
// askUpdatingAddOnBeforeEachExecution), uvLocation and pythonLocation. It shows what the file holds, also when it was
// edited by hand, and OK writes only the members whose value changed, keeping every other key and the rest of the
// file's text as they are (Config::EditFile).
class SettingsDialog :
    public DG::ModalDialog,
    public DG::ButtonItemObserver,
    public DG::PopUpObserver
{
public:
    SettingsDialog ();
    ~SettingsDialog ();

    static void Open ();

private:
    virtual void ButtonClicked (const DG::ButtonClickEvent& ev) override;
    virtual void PopUpChanged (const DG::PopUpChangeEvent& ev) override;

    void Browse (DG::TextEdit& edit, short titleIndex);
    bool Save ();
    OnlineChecksSetting SelectedOnlineChecksSetting () const;
    // The update questions are disabled while Tapir looks for updates only when asked.
    void EnableUpdateQuestions ();

    DG::Button   okButton;
    DG::Button   cancelButton;
    DG::PopUp    onlineChecksPopUp;
    DG::PopUp    updateChannelPopUp;   // Stable, Beta
    DG::CheckBox askUpdateAtStartCheckBox;
    DG::CheckBox askUpdateCheckBox;
    DG::TextEdit uvLocationEdit;
    DG::Button   uvBrowseButton;
    DG::TextEdit pythonLocationEdit;
    DG::Button   pythonBrowseButton;
};
