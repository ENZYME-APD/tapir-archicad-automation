#pragma once

#include "APIEnvir.h"
#include "ACAPinc.h"
#include "DGModule.hpp"
#include "UCPopup.hpp"
#include "ThreadedExecutor.hpp"
#include "Process.hpp"
#include "CommandPhrase.hpp"
#include "Config.hpp"
#include "UvManager.hpp"
#include "ScriptInfo.hpp"
#include "PaletteState.hpp"
#include "ResourceIds.hpp"
#include "LocalScripts.hpp"
#include "RepositoryDownloadState.hpp"

#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

class TapirPalette final : public DG::Palette,
    public DG::PanelObserver,
    public DG::ButtonItemObserver,
    public DG::UserControlObserver,
    public DG::CompoundItemObserver
{
public:
    virtual ~TapirPalette ();

    static bool          HasInstance ();
    static TapirPalette& Instance ();

    void Show ();
    void Hide ();
    // What the Script Manager asks of the palette: the script list and the run and stop functions.
    LocalScriptActions GetLocalScriptActions ();

    // Returns true when the update quits Archicad ("Update and Restart Archicad"), so the caller must not run a
    // script; an update installed when Archicad closes, or none, returns false. reason: why the update is offered
    // ("<script> needs Tapir 3.2.0 or newer..."), shown first in its dialog; empty for the menu item.
    bool UpdateAddOn (const GS::UniString& reason = GS::EmptyUniString);
    // What a script that needs a newer Tapir (its min-tapir-version) can be offered (#4426), from what the latest
    // lookup found and an update waiting for Archicad to close. version: the latest (or the waiting) Tapir.
    //  Update: a newer Tapir with an Add-On for this Archicad is known and is enough;
    //  NotEnough: the latest Tapir known (or the one waiting) is older than the script needs;
    //  NotForThisArchicad: the latest Tapir is enough but has no Add-On for this Archicad yet;
    //  Pending: an update that is enough waits for Archicad to close;
    //  Unknown: the latest Tapir is not known (no lookup yet, the onlineChecks setting, or it failed).
    enum class ScriptUpdateOffer { Update, NotEnough, NotForThisArchicad, Pending, Unknown };
    static ScriptUpdateOffer GetScriptUpdateOffer (const GS::UniString& minTapirVersion, GS::UniString& version);
    // A script that needs a newer Tapir was run: the update dialog with the reason when the update is known and
    // enough, else what stands in the way, or Check for Updates when the latest Tapir is not known.
    void OfferUpdateForScript (const GS::UniString& minTapirVersion, const GS::UniString& reason);
    // True, with the version to install, while an update of this Add-On file waits for Archicad to close.
    static bool GetPendingAddOnUpdate (GS::UniString& version);
    // Adds this Archicad to an update of the same Add-On file that another Archicad arranged, so that the installer
    // waits for it too. Called when the Add-On starts.
    static void JoinPendingAddOnUpdate ();
    void SetRunButtonIcon ();   // also called once the VersionChecker's lookup completes
    // The "Check for Updates..." menu item and the palette's update button: tells about an update that waits for
    // Archicad to close, else updates when a newer version exists, otherwise tells why there is nothing to update to.
    // Also offered when a script needs a newer Tapir.
    void CheckForUpdates ();
    // Shows "Update Tapir to <version>..." on the update menu item when a newer version exists, and keeps the item
    // enabled. Needs no palette, so it is static.
    static void ApplyUpdateMenuItemState ();
    // Greys out Tapir > Share a Script... while the office policy's "authoring": {"allowShare": false} is in force
    // (#4420); its handler does nothing then too. Needs no palette.
    static void ApplyShareMenuItemState ();
    // At Archicad's start (Initialize): looks up the latest release on its own thread when the onlineChecks setting
    // says so (OnlineChecks), else shows what the last lookup found. Needs no palette.
    static void StartUpdateCheckAtStart ();
    // "Update Tapir Automatically" in the Tapir menu (AutomaticUpdateRules.hpp): when a newer release is known and Tapir
    // may update itself, downloads the installer on its own thread and starts it without a window; it installs the
    // release when Archicad closes. Returns true when that is under way, so nothing need be offered.
    static bool StartAutomaticUpdate ();
    static void StopAutomaticUpdateOnQuit ();
    // The menu item's click: turns it on or off, or tells why Tapir cannot update itself.
    static void ToggleAutomaticUpdates ();
    static void ApplyAutomaticUpdateMenuItemState ();
    // Looks up the latest release on its own thread; once it is done, the palette and the menu show the result, it
    // is saved for the next starts, and with showResult CheckForUpdates runs again to tell it.
    static void StartUpdateLookup (bool showResult);

    // The spinner (#2193): shows in the palette whenever Archicad works through Tapir, on the main thread. The text
    // over the script pop-up says what runs, with a spinning ring at its right end; the Stop button takes the Run
    // button's place while what runs can be stopped (a command that calls CommandProgress::Step and has run for a
    // second, or a script that shows its progress), else Run stays, disabled. Nothing moves, and the star is disabled meanwhile.
    // BeginCommandSpinner and EndCommandSpinner: ArchicadSchemaCommand::Execute, around every outermost command.
    // After the last command the spinner keeps turning for a moment (a timer animates it), so the many short
    // commands of an MCP client or a script show one spinner, not a flicker. Which command the text names, and for
    // how long, is the CommandTextPacer's (CommandPhrase.hpp).
    static void BeginCommandSpinner (const GS::UniString& commandName);
    static void EndCommandSpinner ();
    // ExecuteCommands, before each command of its batch: the text names that command.
    static void NameBatchCommand (const GS::UniString& commandName);
    // CommandProgress: the running command can be stopped (Esc, or the Stop button); stopped: it was. Repaints at
    // once, as the command keeps the main thread. what: the text when no command began the spinner. Returns false
    // and shows nothing when the palette is not open. EndCommandProgress: the command can no longer be stopped.
    // WasStopButtonClicked: whether the Stop button of a command was clicked since the last Reset of SystemInput or
    // call; false while it is not shown.
    static bool ShowCommandProgress (const GS::UniString& what, bool stopped);
    static void EndCommandProgress ();
    static bool WasStopButtonClicked ();
    // ShowScriptProgress (the command): a script's progress between its commands, with its text and its Stop button,
    // until EndScriptProgress (also called when the palette's own script that showed it ends). Returns false and
    // shows nothing when the palette is not open; stopRequested tells whether the Stop button was clicked since the
    // progress began.
    static bool ShowScriptProgress (const GS::UniString& text, bool& stopRequested);
    static void EndScriptProgress ();
    // The timer's: turns the ring between commands, and ends the spinner a moment after the last.
    static void TickProgress ();

    // What Tapir did in the model (ModelActivity.hpp). ShowsModelActivity: the palette is open and its setting lets
    // changes light up in the model. ModelActivityChanged: the count in the text is another.
    // StartModelActivityTimer: lights are on, the timer puts them out.
    static bool ShowsModelActivity ();
    static void ModelActivityChanged ();
    static void StartModelActivityTimer ();

    // Archicad gave the palette another frame (docked elsewhere, floating): makes it fit what is in it again.
    static bool FitToFrame ();   // whether nothing of it is cut off then

    static constexpr short ScriptShortcutSlotCount = 6;
    // The folder that takes every script placed in no folder, made when one needs it
    static constexpr const char* DefaultScriptFolderName = "Scripts";
    void RunShortcutSlot (short slotIndex);   // 0-based, 0..ScriptShortcutSlotCount-1

    void GetAvailableScripts (GS::Array<std::pair<GS::UniString, IO::Location>>& outScripts);
    // A slot the office policy sets ("shortcuts", #4422) holds the policy's script, or nothing when it is not offered;
    // Set... leave such a slot alone, and the person's own script of it comes back once the policy no longer sets it.
    IO::Location GetShortcutSlot (short slotIndex) const;   // 0-based; empty location = unassigned
    void SetShortcutSlot (short slotIndex, const IO::Location& location);   // empty location clears it
    GS::UniString GetShortcutLabel (short slotIndex) const;   // 0-based; empty = using the default "Run Script Shortcut N" text
    void SetShortcutLabel (short slotIndex, const GS::UniString& label);   // empty resets to the default text
    short FindShortcutSlot (const IO::Location& location) const;   // 0-based; -1 = the script is in no slot; the policy's slots first
    bool IsShortcutSetByPolicy (short slotIndex) const;   // 0-based
    // The keys assigned to the slot's menu item in Work Environment, e.g. "Ctrl+Alt+H"; empty = none, or
    // before Archicad 29, whose API cannot read them.
    GS::UniString GetShortcutKeys (short slotIndex) const;

    // Lists the enabled scripts of Documents/Tapir/marketplace/installed.json again in the Marketplace section of the
    // script list, keeping the selected script. The Script Manager calls it after a catalogue fetch, Install, Update,
    // Remove and a change to Enabled (#2408).
    void ReloadMarketplaceScripts ();

    static GSErrCode RegisterPaletteControlCallBack ();

    // For GetAddOnStartupStatistics (#3393). The last repository download the palette made (at start-up, when the
    // palette was opened after a failed one, or by "Reload scripts..."): false when none has finished yet. finished:
    // how many have finished since Archicad started; running: one runs now. hadEarlierDownload: it started from what an
    // earlier one left on disk, so it asked only for what changed; filesWritten: the files it wrote;
    // archicadWaitedMilliseconds: the time it took on the main thread, before its thread started and while it wrote the
    // files, which Archicad waited for (the download itself runs on its own thread).
    struct LastRepositoryDownload
    {
        UInt32                   finished = 0;
        bool                     running = false;
        bool                     hadEarlierDownload = false;
        UInt32                   filesWritten = 0;
        double                   archicadWaitedMilliseconds = 0;
        RepositoryDownloadCounts counts;
    };
    static bool GetLastRepositoryDownload (LastRepositoryDownload& last);
    // One way of downloading the repositories, measured by MeasureRepositoryDownload: what it sent and got, how long
    // it wrote the files, and how long Archicad waited for it on the main thread.
    struct RepositoryDownloadMeasurement
    {
        RepositoryDownloadCounts counts;
        double                   writeMilliseconds = 0;
        double                   archicadWaitedMilliseconds = 0;
    };
    // Downloads the configured repositories twice on the calling (main) thread, into a scratch folder that is deleted
    // afterwards; the real downloads are not touched. before3390: as the palette did before #3390, on the main thread
    // while Archicad started, every folder listed and every file downloaded and written: Archicad waited for all of
    // it. after3395: as it does now, at the next start after that one with nothing changed on GitHub: the state read
    // and the files written on the main thread, the download (only what changed) on its own thread, which Archicad
    // does not wait for.
    // The built-in scripts, written out from the add-on (UnpackBuiltInScripts) instead of downloaded from GitHub:
    // the last time the palette listed them. checks: how often they were listed since Archicad started.
    struct LastBuiltInScriptsUnpack
    {
        UInt32 checks = 0;
        bool   packFound = false;     // the add-on carries the pack and it could be read
        bool   unpacked = false;      // the files were written out at the last check (else they were current)
        bool   failed = false;        // a file could not be written: the next listing tries again
        UInt32 files = 0;             // the files of the pack
        UInt32 filesWritten = 0;
        double milliseconds = 0;      // the whole check on Archicad's main thread
    };
    static bool GetLastBuiltInScriptsUnpack (LastBuiltInScriptsUnpack& last);
    // Writing the built-in scripts out from the add-on, measured in a scratch folder: the first time (every file
    // written) and the next (only the pack's id and its files' sizes compared with what is on disk). It sends no request.
    struct BuiltInScriptsMeasurement
    {
        bool   packFound = false;
        UInt32 files = 0;
        UInt64 bytes = 0;
        double firstMilliseconds = 0;
        double laterMilliseconds = 0;
        bool   laterWroteNothing = false;
    };
    static void MeasureRepositoryDownload (RepositoryDownloadMeasurement& before3390, RepositoryDownloadMeasurement& after3395, BuiltInScriptsMeasurement& builtIn);

    // Called from FreeData: kills every script that is still running, with the processes it started, and waits for
    // their output reader threads, so that no thread outlives the add-on (Archicad crashed on quit while a palette
    // script was running).
    static void StopRunningScriptOnQuit ();
    // Called from FreeData after StopRunningScriptOnQuit: destroys the palette while Archicad's user interface still
    // exists, not in the destructor of the static instance when the add-on is unloaded (as ScriptUIPalette::Release).
    static void Release ();

private:
    struct PopUpItemData : public GS::Object
    {
        IO::Location fileLocation;
        const GS::UniString repoRelLoc;
        // The repository the script was listed from, a copy: Config::Instance () rebuilds its list when config.json
        // changes, so a pointer into it pointed at another repository, or at freed memory, afterwards. Null for a script
        // that is not from a repository. Run reads the token again (CurrentRepositoryToken).
        std::shared_ptr<const Config::Repository> repo;
        GS::UniString sourceName;        // shown after the file name for scripts from a configured local folder; empty for repository and user-added scripts
        GS::UniString baseDisplayText;   // label as computed by PrepareScript, before any shortcut-slot suffix
        GS::UniString uvProjectPath;     // the folder of the uv project (uvProject in the config) the script runs in; empty: run it with --script
        GS::UniString customFolderName;  // the subfolder of the custom-scripts folder the script is in, shown as its heading; empty: directly in it
        ScriptInfo info;                 // the script's docstring summary and `# /// tapir` header, read by PrepareScript
        // A built-in script the user keeps a copy of (Keep this version, #3047): not listed, the copy is listed in the
        // Marketplace section instead. Set by AddScriptsFromMarketplace.
        bool hiddenByKeptCopy = false;
        GS::UniString localFolderPath;   // the localFolders entry's path of a local folder's script
        GS::UniString marketplaceSlug;   // a marketplace script's slug in installed.json
        bool marketplaceHidden = false;  // a marketplace script not "enabled" in installed.json: not in the dropdown
        GS::UniString keptBuiltInEntry;  // a kept copy of a built-in script (#3047): the built-in script's file name
        GS::UniString marketplaceVersion;   // a marketplace script's installed version
        // Not allowed by the office policy (#3040, OfficePolicy.hpp): neither listed nor run. Set by ApplyOfficePolicy;
        // the script stays in its list, so a script added with Add scripts is still saved in the preferences.
        bool heldByPolicy = false;

        explicit PopUpItemData (
            const IO::Location& _fileLocation,
            const GS::UniString& _repoRelLoc = GS::EmptyUniString,
            const std::shared_ptr<const Config::Repository>& _repo = nullptr)
            : fileLocation(_fileLocation), repoRelLoc(_repoRelLoc), repo(_repo) {}
    };

    DG::IconButton tapirButton;
    // The script list: Archicad's own pop-up control (UC263), as in its Info Box, not the system's combo box.
    UC::PopupControl scriptSelectionPopUp;
    short            scriptPopUpSelection = 0;   // the item selected before the latest change, for Reload scripts
    DG::IconButton runScriptButton;
    DG::IconButton favouriteButton;   // the star: adds the selected script to the favourites or removes it
    DG::IconButton scriptManagerButton;   // opens the Script Manager (#2408)
    DG::IconButton moreButton;            // the three dots: what Tapir did, and the setting of its lights
    DG::IconButton editButton;            // opens the selected script in an editor; only for the user's own scripts
    // The spinner (#2193): hidden unless Archicad works through Tapir. The text item covers the script pop-up and
    // draws the ring at its right end; the Stop item covers the Run button.
    DG::UserItem   progressTextItem;
    DG::UserItem   progressStopItem;
    DG::UserItem   resizeHandleItem;    // the grip at the right end, dragged to make the palette wider or narrower
    class ResizeHandle;
    ResizeHandle*  resizeHandle = nullptr;   // owned; deleted by DetachResizeHandle, where its type is complete
    // Archicad gives the palette its kept size after PanelOpened (#4417), so the window is fitted to its items again
    // on every idle event until then, and on every resize Archicad makes.
    std::chrono::steady_clock::time_point fitUntil;
    bool           changingWidth = false;    // while SetPaletteWidth or FitPaletteToItems resizes the window
    class ProgressDrawer;
    ProgressDrawer* progressDrawer = nullptr;   // owned; deleted by DetachProgressDrawer, where its type is complete
    struct ProgressState {
        bool          commandRunning = false;    // between BeginCommandSpinner and EndCommandSpinner
        std::chrono::steady_clock::time_point commandBegan;
        CommandTextPacer pacer;                  // which command the text names
        GS::UniString commandText;               // that command in plain words (CommandPhrase)
        GS::UniString commandName;               // and its own name, in the text's tooltip
        bool          commandStoppable = false;  // a CommandProgress shows
        bool          commandStopped = false;
        std::chrono::milliseconds busyFor { 0 };  // the running command paints nothing for about this long (CommandTextPacer::BusyFor)
        bool          scriptShown = false;       // between ShowScriptProgress and EndScriptProgress
        GS::UniString scriptText;
        bool          scriptStopped = false;     // set by a click on the Stop button
        std::chrono::steady_clock::time_point scriptStopRequested;   // when Stop or Esc asked the script to stop
        std::chrono::steady_clock::time_point graceUntil;    // the spinner keeps turning until then
        bool          displayed = false;         // the text item is shown in place of the pop-up
        bool          stopDisplayed = false;     // the Stop item shows the Stop button: what runs can be stopped
        bool          stopItemShown = false;     // the Stop item is shown in place of Run (on the Mac with the text)
        std::chrono::steady_clock::time_point spinStart;     // the ring's angle comes from the time since then
        std::chrono::steady_clock::time_point lastPaint;
        std::chrono::steady_clock::time_point commandProgressEnded;
        bool          summaryShown = false;      // the work is done: the text says what it did, with no ring
        bool          summaryCanShow = false;    // a click on it brings the elements into view
        GS::UniString summaryText;
        std::chrono::steady_clock::time_point summaryUntil;
    };
    ProgressState progress;
    const GS::UniString& ProgressText () const;
    GS::UniString ProgressToolTip () const;
    bool ProgressStopped () const;
    // Swaps the items to what progress asks for: covering items are shown before the ones under them are hidden,
    // so no gap flashes. paintNow: repaints at once (a command keeps the main thread).
    void UpdateProgressDisplay (bool paintNow);
    void EndSpinnerWait ();      // no next command is expected: the spinner ends now, unless something runs
    void TakeCommandText ();     // commandText and commandName from the pacer
    void EndSummary ();          // the script list comes back
    void ShowMoreMenu ();        // the three dots': what Tapir did
    void RequestScriptStop ();   // Stop or Esc for a script: asks it, and ends it a second later (ForceScriptStop)
    void ForceScriptStop ();
    void StartProgressTimer ();
    void StopProgressTimer ();
    bool IsJustAfterCommandProgress () const;   // a click queued while the ring showed may still arrive

    // A script started by the palette, until it ended or was stopped. Any number of scripts run at the same time,
    // but a script at most once: Run, and its shortcut slot, stop it while it runs (issue #1819).
    struct RunningScript
    {
        IO::Location fileLocation;   // the script, as in the script list
        GS::UniString scriptName;    // its file name, which starts each of its lines in the Report window
        GS::UniString scriptId;      // its TAPIR_SCRIPT_ID
        GS::Process process;
        // The process this Archicad started for the script, found among its child processes just after the start
        // (the palette gives no process id). Stop ends it together with its descendants.
        bool startedProcessFound = false;
        GS::UInt64 startedProcessId = 0;
        GS::UInt64 startedProcessStartTime = 0;
        std::atomic<bool> ended { false };   // set by the output reader once the process ended and its output is read
        GS::ThreadedExecutor executor;       // runs the output reader of this script
    };

    std::vector<std::unique_ptr<RunningScript>> runningScripts;   // touched on the main thread only
    GS::UInt32 startedScriptCount = 0;   // numbers the TAPIR_SCRIPT_ID of each started script
    // The script list. scriptSelectionPopUp only shows it (RebuildScriptPopUp), in this order: the favourites and a
    // separator when there is one, the scripts the user added, a separator when hasAddedScript, the scripts of the
    // custom-scripts folder (with a heading before each subfolder's), a separator when hasCustomScript, the scripts of the local folders and repositories, then,
    // when marketplaceScripts is not empty, a separator, the disabled "Marketplace" heading and the marketplace scripts,
    // and last a separator and "Reload scripts...".
    using ScriptList = GS::Array<GS::Ref<PopUpItemData>>;
    ScriptList addedScripts;    // added with the Add button, saved in the preferences; the newest first
    // Documents/Tapir/custom-scripts: its files first, then the .py files of each subfolder, by folder and file name,
    // each subfolder's under a heading with its name (#2963)
    ScriptList customScripts;
    ScriptList listedScripts;   // localFolders and repositories of the config
    ScriptList marketplaceScripts;   // the scripts installed with the Script Manager, by name (#2408); the dropdown leaves out the hidden ones
    bool hasCustomScript = false;   // the custom-scripts section and its separator are shown
    bool hasAddedScript = false;    // the added section and its separator are shown
    // A configured repository could not be listed by the last repository download (StartRepositoryDownload). The
    // palette is created while Archicad starts, maybe before the network is up, so the download is tried once more
    // when the palette is first opened (#2731).
    bool repositoryListingFailed = false;
    bool repositoryListingRetried = false;

    // One item of scriptSelectionPopUp. Every reader of the dropdown goes through visibleItems: item i of the
    // dropdown is visibleItems[i - 1], so nothing counts sections and separators to find a script.
    struct VisibleItem
    {
        // Heading: a disabled heading, the "Marketplace" one (#2408) or the name of a subfolder of the
        // custom-scripts folder (#2963)
        // NoScript: the dropdown's first item, "Tapir", shown until the user chooses a script
        enum class Kind { Script, Separator, Reload, Customize, Heading, NoScript };
        Kind kind = Kind::Separator;
        GS::Ref<PopUpItemData> script;   // set for Kind::Script only
        GS::UniString headingText;       // Kind::Heading only; empty: the "Marketplace" heading
        GS::UniString sectionKey;        // a heading that folds its section on a click; empty: not foldable
        GS::UniString indent;            // spaces before a script's name in the dropdown, under its heading

        VisibleItem () = default;
        VisibleItem (Kind _kind, const GS::Ref<PopUpItemData>& _script = GS::Ref<PopUpItemData> ())
            : kind (_kind), script (_script) {}
    };
    using VisibleItemList = GS::Array<VisibleItem>;
    VisibleItemList visibleItems;   // what scriptSelectionPopUp shows now
    UvManager uvManager;
    IO::Location scriptShortcutSlots[ScriptShortcutSlotCount];    // empty = unassigned
    GS::UniString scriptShortcutLabels[ScriptShortcutSlotCount];  // empty = using the default menu text
    // The slots the office policy sets ("shortcuts", #4422), over the person's above, which stay in the preferences.
    struct PolicyShortcut
    {
        bool          isSet = false;
        IO::Location  location;   // the policy's script, as listed; empty: it is not offered, and the slot runs nothing
        GS::UniString label;      // its menu name
        GS::UniString problem;    // why the slot is empty, for the Report window
    };
    PolicyShortcut policyShortcuts[ScriptShortcutSlotCount];
    GS::UniString  reportedPolicyShortcutProblems[ScriptShortcutSlotCount];   // said once each time the policy is read
    // Puts the policy's scripts on their slots, from the scripts listed now; called by RebuildScriptPopUp.
    void ApplyPolicyShortcuts ();
    PaletteState paletteState;   // Documents/Tapir/palette.json: the favourites, the recent scripts and the selection

    void SetMenuItemCheckedState (bool);
    void ExecuteScript (const PopUpItemData& popUpItemData);   // every path that starts a script calls this
    bool ConfirmScriptRequirements (const PopUpItemData& popUpItemData);   // min-tapir-version and archicad-versions; false: do not run
    // Ends the script's process together with the processes it started; reportNotFound: warn when they cannot
    // be found.
    void KillScript (RunningScript& script, bool reportNotFound);
    RunningScript* FindRunningScript (const IO::Location& fileLocation) const;   // nullptr: the script does not run
    bool IsScriptRunning (const IO::Location& fileLocation) const {
        return FindRunningScript (fileLocation) != nullptr;
    }
    // Run, the Run button and the shortcut slots: stops the script when it runs, otherwise starts it.
    void RunOrStopScript (const PopUpItemData& popUpItemData);
    // Called on the main thread once the output reader of the script finished.
    void RemoveEndedScript (const GS::UniString& scriptId);
    bool PrepareScript (PopUpItemData& popUpData);   // sets its label and reads its info; false: the file cannot be listed
    void AddScriptsFromRepositories ();   // from the files on disk; never waits for the network
    // Downloads the configured repositories on a background thread; once it is done, their files are written and
    // the scripts are listed again (RepositoryDownloadCompleted). Asked for while one runs, one more follows it.
    // automatic: Tapir starts it by itself (at start, when the palette is opened after one that failed), which the
    // onlineChecks setting may leave out (OnlineChecks); "Reload scripts..." always downloads.
    void StartRepositoryDownload (bool automatic);
    void RepositoryDownloadCompleted (bool allListed);   // on the main thread; allListed: every repository was listed
    static void StopRepositoryDownloadOnQuit ();          // from StopRunningScriptOnQuit
    void AddScriptsFromLocalFolders ();
    void AddScriptsFromCustomScriptsFolder ();
    // Fills marketplaceScripts from installed.json, and hides the built-in scripts it keeps a copy of
    void AddScriptsFromMarketplace ();
    void LoadScriptsToPopUp ();
    // The dropdown's items for the script list. forDropdown: the favourites first. Otherwise the layout every Tapir
    // version builds, without favourites, which the item index in the preferences counts in.
    VisibleItemList BuildVisibleItems (bool forDropdown) const;
    // The dropdown's scripts by its sections, unfolded and with the favourites in their section, in
    // palette.json's arrangement format (PaletteState::Arrangement): where the Script Manager's Palette tab starts.
    GS::Array<GS::UniString> GetDefaultArrangement () const;
    // Fills scriptSelectionPopUp and visibleItems from the script list and selects scriptToSelect (SelectScript).
    void RebuildScriptPopUp (const GS::Ref<PopUpItemData>& scriptToSelect);
    // Selects the item of the script with the same file, else the first script, else the first item that is no
    // separator.
    void SelectScript (const GS::Ref<PopUpItemData>& script);
    // Marks each running script in scriptSelectionPopUp; called when a script starts or ends and on each rebuild.
    void RefreshRunningMarks ();
    const VisibleItem* GetVisibleItem (short item) const;   // nullptr outside the dropdown
    GS::Ref<PopUpItemData> GetScriptOfPopUpItem (short item) const;   // nullptr for a separator and "Reload scripts..."
    GS::Ref<PopUpItemData> GetSelectedScript () const;
    void SelectedScriptChanged ();   // saves the selection and updates the buttons that depend on it
    void ToggleFavourite ();         // the star
    // The favourites of palette.json (PaletteState): a marketplace script by its slug, any other by its path.
    static GS::UniString GetFavouriteKey (const PopUpItemData& popUpItemData);
    bool IsFavouriteScript (const PopUpItemData& popUpItemData) const;
    // Adds the script to the favourites or takes it out, saves them and lists the dropdown again (the star, and the
    // Script Manager's star column).
    void SetFavourite (const PopUpItemData& popUpItemData, bool isFavourite);
    void SetFavouriteButtonIcon ();  // StarFilled when the selected script is a favourite, else Star
    void SetEditButtonState ();      // enabled for a script of the user's own, not one from a repository
    ScriptList GetAllScripts () const;   // in the order of the dropdown
    // The Script Manager's accessor of the script list: every script of the dropdown, in its order, with what the
    // Scripts tab shows of it.
    GS::Array<LocalScript> GetLocalScripts () const;
    // The Script Manager's Run: starts the script of the list with this file, as the bar's Run button does, unless it runs.
    void RunListedScript (const IO::Location& fileLocation);
    // The Script Manager's Stop: stops the script with the processes it started, as the bar's Run button does while it runs.
    void StopScript (const IO::Location& fileLocation);
    GS::UniString GetDropdownLabel (const PopUpItemData& popUpData) const;   // the short name in the dropdown
    GS::UniString ShortcutSuffix (const PopUpItemData& popUpData) const;     // "   [Shortcut N]" or empty
    GS::UniString GetScriptLabel (const PopUpItemData& popUpData) const;   // the label with the "[Shortcut N]" suffix
    bool IsPopUpContainsFile (const IO::Location& fileLocation) const;
    void SaveScriptsToPreferences ();   // also writes the selection to palette.json
    bool IsValidLocation (const IO::Location& location);
    short AddScriptsFromPreferences ();
    // The script to select once the list is loaded: the one chosen since Archicad started, while it is still
    // listed; else nullptr, "Tapir".
    GS::Ref<PopUpItemData> GetSavedSelection () const;
    // The item index of the script in the dropdown as every Tapir version builds it (BuildVisibleItems), which the
    // preferences keep so that an older Tapir reads them unchanged; the first item when the script is not there.
    short GetPreferencesItemIndex (const GS::Ref<PopUpItemData>& script) const;
    static GS::UniString GetScriptPath (const PopUpItemData& popUpData);   // how palette.json names the script
    bool AddNewScript ();
    // Adds the files to the scripts the user added, as the Add button does; files already listed are skipped.
    bool AddScriptFiles (const GS::Array<IO::Location>& files);
    // The Script Manager's Remove: removes the script from the scripts the user added.
    void RemoveAddedScript (const IO::Location& fileLocation);
    void SetScriptHidden (const LocalScript& script, bool isHidden);
    void ReloadAllScripts (bool download);
    bool IsHiddenInDropdown (const PopUpItemData& popUpItemData) const;
    // The office policy (#3040): sets heldByPolicy of every listed script; IsAllowedByOfficePolicy is its rule for one
    // script of the list it is in. heldByPolicyCount: how many it held back, for the dropdown's note.
    void ApplyOfficePolicy ();
    bool IsAllowedByOfficePolicy (const PopUpItemData& popUpItemData, const ScriptList& list) const;
    UInt32 heldByPolicyCount = 0;
    // The slugs of the office policy's marketplace catalogue (ScriptManager::KnownCatalogueSlugs); readAgain reads a
    // catalogue on a file server, or the cached copy, again. officeCatalogueKnown: false while it is not known, when
    // the installed marketplace scripts are held back.
    void ReadOfficeCatalogue (bool readAgain);
    std::vector<GS::UniString> officeCatalogueSlugs;
    bool officeCatalogueKnown = false;
    static GS::UniString GetScriptWebUrl (const PopUpItemData& popUpItemData);   // its page on GitHub; empty for a local file
    bool IsSelectedScriptFromGitHub () const;
    void RefreshScriptListShortcutLabels ();   // appends "  [Shortcut N]" to scripts assigned to a slot
    void ApplyShortcutMenuItemText (short slotIndex);   // pushes scriptShortcutLabels[slotIndex] to the real Archicad menu item
    void ApplyAllShortcutMenuItemTexts ();

    template<typename... Args>
    void WriteReport (short type, const GS::UniString& format, Args&&... args);

    virtual void PanelCloseRequested (const DG::PanelCloseRequestEvent& ev, bool* accepted) override;
    virtual void PanelOpened (const DG::PanelOpenEvent& ev) override;
    virtual void PanelMoved (const DG::PanelMoveEvent& ev) override;       // in TapirPaletteResize.cpp
    virtual void PanelResized (const DG::PanelResizeEvent& ev) override;   // in TapirPaletteResize.cpp
    virtual void PanelIdle (const DG::PanelIdleEvent& ev) override;        // in TapirPaletteResize.cpp
    virtual void ButtonClicked (const DG::ButtonClickEvent& ev) override;
    virtual void UserControlChanged (const DG::UserControlChangeEvent& ev) override;
    // These override the ItemObserver functions of the button and pop-up observer bases.
    virtual void ItemToolTipRequested (const DG::ItemHelpEvent& ev, GS::UniString* toolTipText) override;

    static GS::UniString GetScriptDescription (const ScriptInfo& info);   // the summary, the badge and the requirements, one per line

    static GSErrCode PaletteControlCallBack (Int32 paletteId, API_PaletteMessageID messageID, GS::IntPtr param);

    static const GS::Guid        paletteGuid;
    static GS::Ref<TapirPalette> instance;
    static std::atomic<bool>     quitting;   // set by StopRunningScriptOnQuit; the output reader then stops at once

    // The output reader's tasks posted to the message loop. A task still queued when the add-on is unloaded must
    // not be destroyed afterwards (its destructor is in this add-on), so the palette keeps a reference to each one
    // until it has run (StopRunningScriptOnQuit).
    static std::mutex                    postedTasksMutex;
    static std::vector<GS::RunnableTask> postedTasks;    // posted, not run yet
    static std::vector<GS::RunnableTask> finishedTasks;  // run; released on the next post, not inside their own Run
    static void KeepPostedTask (const GS::RunnableTask& task);
    static void ForgetPostedTask (const GS::Runnable* task);

    void AttachProgressDrawer ();   // in TapirPaletteProgress.cpp, with the rest of CommandProgress's display
    void DetachProgressDrawer ();

    // The palette's width, in TapirPaletteResize.cpp: the script list takes what is gained, the buttons move. Not the
    // palette's own grow flag: with it Archicad blanks the script list and undocks the palette.
    void AttachResizeHandle ();
    void DetachResizeHandle ();
    void SetPaletteWidth (short width);
    void FitPaletteToItems ();
    void FitPaletteToItemsForAWhile ();   // now, and on the idle events of the next seconds
    short GetPaletteWidth () const;
    short GetWidestPalette () const;

    TapirPalette ();
};

template<typename... Args>
void TapirPalette::WriteReport (short type, const GS::UniString& format, Args&&... args)
{
    GS::UniString typeStr;
    switch (type) {
        case DG_ERROR: {
                typeStr = RSGetIndString (ID_REPORT_STRINGS, ID_REPORT_STRINGS_ERROR_PREFIX, ACAPI_GetOwnResModule ()) + " ";
                DGAlert (DG_ERROR,
                    RSGetIndString (ID_PALETTE_STRINGS, ID_PALETTE_STRINGS_EXECUTION_ERROR_TITLE, ACAPI_GetOwnResModule ()),
                    RSGetIndString (ID_PALETTE_STRINGS, ID_PALETTE_STRINGS_EXECUTION_ERROR_TEXT, ACAPI_GetOwnResModule ()),
                    GS::UniString::Printf (format, std::forward<Args> (args)...),
                    RSGetIndString (ID_PALETTE_STRINGS, ID_PALETTE_STRINGS_OK, ACAPI_GetOwnResModule ()));
            } break;
        case DG_WARNING:
            typeStr = RSGetIndString (ID_REPORT_STRINGS, ID_REPORT_STRINGS_WARNING_PREFIX, ACAPI_GetOwnResModule ()) + " ";
            break;
        default:
            break;
    }

    constexpr bool withDial = false;
    ACAPI_WriteReport (RSGetIndString (ID_REPORT_STRINGS, ID_REPORT_STRINGS_SCRIPT_REPORT_HEADER, ACAPI_GetOwnResModule ()) + "\n" + typeStr + format,
        withDial, std::forward<Args> (args)...);
}