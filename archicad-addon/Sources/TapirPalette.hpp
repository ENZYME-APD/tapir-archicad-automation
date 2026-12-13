#pragma once

#include "APIEnvir.h"
#include "ACAPinc.h"
#include "DGModule.hpp"
#include "UCPopup.hpp"
#include "ThreadedExecutor.hpp"
#include "Process.hpp"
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
    // script; an update installed when Archicad closes, or none, returns false.
    bool UpdateAddOn ();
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
    // At Archicad's start (Initialize): looks up the latest release on its own thread when the onlineChecks setting
    // says so (OnlineChecks), else shows what the last lookup found. Needs no palette.
    static void StartUpdateCheckAtStart ();
    // Looks up the latest release on its own thread; once it is done, the palette and the menu show the result, it
    // is saved for the next starts, and with showResult CheckForUpdates runs again to tell it.
    static void StartUpdateLookup (bool showResult);

    // CommandProgress (#2193), on the main thread while a command runs. ShowCommandProgress draws the ring over the
    // Run button (fraction < 0: spinning; stopped: red), the text over the script pop-up and the Stop button over
    // the star, and repaints them at once; it returns false and shows nothing when the palette is not open.
    // EndCommandProgress puts the buttons back. GetStopButtonScreenRect: false while the Stop button is not shown.
    static bool ShowCommandProgress (const GS::UniString& text, double fraction, bool stopped);
    static void EndCommandProgress ();
    static bool GetStopButtonScreenRect (double& left, double& top, double& right, double& bottom);
    // ShowScriptProgress (the command): a script's own progress between its commands, in the same ring. A command's
    // CommandProgress covers it while that command runs and gives it back. Returns false and shows nothing when the
    // palette is not open; stopRequested tells whether the Stop button was clicked since the progress began.
    // EndScriptProgress puts the buttons back (also when the palette's own script that showed it ends).
    static bool ShowScriptProgress (const GS::UniString& text, double fraction, bool& stopRequested);
    static void EndScriptProgress ();

    static constexpr short ScriptShortcutSlotCount = 6;
    void RunShortcutSlot (short slotIndex);   // 0-based, 0..ScriptShortcutSlotCount-1

    void GetAvailableScripts (GS::Array<std::pair<GS::UniString, IO::Location>>& outScripts);
    IO::Location GetShortcutSlot (short slotIndex) const;   // 0-based; empty location = unassigned
    void SetShortcutSlot (short slotIndex, const IO::Location& location);   // empty location clears it
    GS::UniString GetShortcutLabel (short slotIndex) const;   // 0-based; empty = using the default "Run Script Shortcut N" text
    void SetShortcutLabel (short slotIndex, const GS::UniString& label);   // empty resets to the default text
    short FindShortcutSlot (const IO::Location& location) const;   // 0-based; -1 = the script is in no slot
    // The keys assigned to the slot's menu item in Work Environment, e.g. "Ctrl+Alt+H"; empty = none, or
    // before Archicad 29, whose API cannot read them.
    GS::UniString GetShortcutKeys (short slotIndex) const;
    static bool CanReadShortcutKeys ();   // false before Archicad 29
    void OpenShortcutsDialog ();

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
    // written) and the next (only the pack's id compared with what is on disk). It sends no request.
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
    DG::IconButton editButton;            // opens the selected script in an editor; only for the user's own scripts
    // CommandProgress (#2193): hidden unless a command shows its progress. The text item covers the script pop-up,
    // the ring item the Run button (left half, the ring) and the star (right half, the Stop button).
    DG::UserItem   progressTextItem;
    DG::UserItem   progressRingItem;
    class ProgressDrawer;
    ProgressDrawer* progressDrawer = nullptr;   // owned; deleted by DetachProgressDrawer, where its type is complete
    struct CommandProgressState {
        bool          shown = false;
        GS::UniString text;
        double        fraction = 0.0;   // < 0: spinning
        bool          stopped = false;
        UInt32        spinStep = 0;     // advances on each repaint of a spinning ring
    };
    CommandProgressState commandProgress;
    CommandProgressState scriptProgress;   // ShowScriptProgress; stopped is set by a click on the Stop button
    std::chrono::steady_clock::time_point scriptProgressUpdated;
    void ShowProgressItems ();     // the ring and the text in place of the pop-up, Run and the star
    void RestoreProgressItems ();  // the pop-up, Run and the star back
    std::chrono::steady_clock::time_point commandProgressEnded;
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
        enum class Kind { Script, Separator, Reload, Heading };
        Kind kind = Kind::Separator;
        GS::Ref<PopUpItemData> script;   // set for Kind::Script only
        GS::UniString headingText;       // Kind::Heading only; empty: the "Marketplace" heading

        VisibleItem () = default;
        VisibleItem (Kind _kind, const GS::Ref<PopUpItemData>& _script = GS::Ref<PopUpItemData> ())
            : kind (_kind), script (_script) {}
    };
    using VisibleItemList = GS::Array<VisibleItem>;
    VisibleItemList visibleItems;   // what scriptSelectionPopUp shows now
    UvManager uvManager;
    IO::Location scriptShortcutSlots[ScriptShortcutSlotCount];    // empty = unassigned
    GS::UniString scriptShortcutLabels[ScriptShortcutSlotCount];  // empty = using the default menu text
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
    GS::UniString GetScriptLabel (const PopUpItemData& popUpData) const;   // the label with the "[Shortcut N]" suffix
    bool IsPopUpContainsFile (const IO::Location& fileLocation) const;
    void SaveScriptsToPreferences ();   // also writes the selection to palette.json
    bool IsValidLocation (const IO::Location& location);
    short AddScriptsFromPreferences ();
    // The script to select once the list is loaded: the script saved in palette.json while it is still listed,
    // otherwise the script at savedItem, the item index saved in the preferences; nullptr when neither is.
    GS::Ref<PopUpItemData> GetSavedSelection (short savedItem) const;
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
    static GS::UniString GetScriptWebUrl (const PopUpItemData& popUpItemData);   // its page on GitHub; empty for a local file
    bool IsSelectedScriptFromGitHub () const;
    void RefreshScriptListShortcutLabels ();   // appends "  [Shortcut N]" to scripts assigned to a slot
    void ApplyShortcutMenuItemText (short slotIndex);   // pushes scriptShortcutLabels[slotIndex] to the real Archicad menu item
    void ApplyAllShortcutMenuItemTexts ();

    template<typename... Args>
    void WriteReport (short type, const GS::UniString& format, Args&&... args);

    virtual void PanelCloseRequested (const DG::PanelCloseRequestEvent& ev, bool* accepted) override;
    virtual void PanelOpened (const DG::PanelOpenEvent& ev) override;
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