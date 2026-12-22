#pragma once

#include "DGModule.hpp"

// Tapir > Settings...: the settings of Documents/Tapir/config.json a user sets by hand, the onlineChecks setting
// (OnlineCheckRules.hpp), askUpdatingAddOnBeforeEachExecution, uvLocation and pythonLocation. It shows what the file
// holds, also when it was edited by hand, and OK writes only the members whose value changed, keeping every other
// key and the rest of the file's text as they are (Config::EditFile).
class SettingsDialog :
    public DG::ModalDialog,
    public DG::ButtonItemObserver
{
public:
    SettingsDialog ();
    ~SettingsDialog ();

    static void Open ();

private:
    virtual void ButtonClicked (const DG::ButtonClickEvent& ev) override;

    void Browse (DG::TextEdit& edit, short titleIndex);
    bool Save ();

    DG::Button   okButton;
    DG::Button   cancelButton;
    DG::PopUp    onlineChecksPopUp;
    DG::CheckBox askUpdateCheckBox;
    DG::TextEdit uvLocationEdit;
    DG::Button   uvBrowseButton;
    DG::TextEdit pythonLocationEdit;
    DG::Button   pythonBrowseButton;
};
