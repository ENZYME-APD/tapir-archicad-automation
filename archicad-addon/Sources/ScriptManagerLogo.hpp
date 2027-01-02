#pragma once

#include "DGModule.hpp"

#include <functional>

// The Script Manager minimised: Tapir's logo in a small window of its own, without a title bar. A click on it brings the
// Script Manager back, a drag moves it. (On the Mac it has a title bar to move it by.)
class ScriptManagerLogo : public DG::Palette,
                          public DG::PanelObserver,
                          public DG::ImageObserver
{
public:
    explicit ScriptManagerLogo (const std::function<void ()>& restore);
    ~ScriptManagerLogo ();

    // Where the minimise button was clicked, under the mouse; else at the top right corner of the window it stands for
    void ShowFor (const DG::Palette& window);

    // Called by the window's procedure on Windows: a press that moved nothing is a click
    void Click ();

private:
    void ImageClicked (const DG::ImageClickEvent& ev) override;
    void ItemToolTipRequested (const DG::ItemHelpEvent& ev, GS::UniString* toolTipText) override;

    DG::IconItem           logo;
    std::function<void ()> restore;
};

// Windows: the window's own title bar gets minimise and maximise beside the x. Minimise calls minimise in place of what
// Windows does; maximise is Windows' own, as is the double click on the title.
// False where there is none (the Mac), so the window shows a button of its own.
bool UseTitleBarMinimise (void* window, const std::function<void ()>* minimise);

// Whether the window fills the screen: its size is then not the user's own
bool IsWindowMaximised (void* window);
void RestoreMaximisedWindow (void* window);

// Windows: while it lives the window is made, laid out and drawn without being seen, then it appears finished, in one
// go. Elsewhere it does nothing.
class WindowCloak
{
public:
    explicit WindowCloak (void* window);
    ~WindowCloak ();
    WindowCloak (const WindowCloak&) = delete;
    WindowCloak& operator= (const WindowCloak&) = delete;

private:
    void* window;
};
