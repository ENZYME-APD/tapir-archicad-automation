#include "CommandPhrase.hpp"

#include <cctype>
#include <vector>

constexpr std::chrono::milliseconds CommandTextPacer::HoldTime;
constexpr std::chrono::milliseconds CommandTextPacer::LongCommand;
constexpr std::chrono::milliseconds CommandTextPacer::BusyCommand;

namespace {

// A batch is named after the command it runs (BatchCommands.cpp), so its own words give way at once.
const char* const BatchCommandName = "ExecuteCommands";

struct Phrase {
    const char* name;
    const char* phrase;
};

// Where the words made from the name would read badly. What waits for the user tells them what to do.
const Phrase Phrases[] = {
    { "ApplyFavoriteToToolDefault", "Applying favorite to tool" },
    { "CanMoveElementsToDesignOptions", "Checking design options" },
    { "CaptureElementState", "Noting how elements are" },
    { "ChangeLibraryPartOfElements", "Changing library parts" },
    { "ChangeSelectionOfElements", "Selecting elements" },
    { "ChangeWindow", "Switching window" },
    { "CompareLibraryPartUnIds", "Comparing library part IDs" },
    { "ConvertAnalyticalLinksToNonShortest", "Converting analytical links" },
    { "CreateDoors", "Placing doors" },
    { "CreateLamps", "Placing lamps" },
    { "CreateObjects", "Placing objects" },
    { "CreateWallEnds", "Placing wall ends" },
    { "CreateWindows", "Placing windows" },
    { "DeleteAndReplaceAttributes", "Replacing attributes" },
    { "DeleteFavoritesWithManager", "Deleting favorites" },
    { "DeselectAll", "Clearing the selection" },
    { "EditHierarchicalElement", "Opening element for editing" },
    { "ExecuteAppCommand", "Running an Archicad command" },
    { "ExecuteCommands", "Running several commands" },
    { "FinishHierarchicalEditing", "Finishing element editing" },
    { "FitInWindow", "Zooming to fit" },
    { "GetAddOnVersion", "Checking Tapir version" },
    { "GetArcFromUser", "Draw an arc in Archicad" },
    { "GetCurrentViewImage", "Taking a picture of the view" },
    { "GetDatabaseIdFromNavigatorItemId", "Finding a view" },
    { "GetDetailsOfElements", "Reading element details" },
    { "GetElementAtCoordinate", "Finding an element" },
    { "GetElementChangesSince", "Looking for changed elements" },
    { "GetElementFromUser", "Click an element in Archicad" },
    { "GetElementsByCriteria", "Finding elements" },
    { "GetElementsByIFCIds", "Finding elements" },
    { "GetElementsByType", "Reading elements" },
    { "GetElementTable", "Reading elements" },
    { "GetLineFromUser", "Draw a line in Archicad" },
    { "GetModelSummary", "Summing up the model" },
    { "GetPointFromUser", "Click a point in Archicad" },
    { "GetPolygonFromUser", "Draw a polygon in Archicad" },
    { "GetRoomImage", "Taking a picture of a room" },
    { "GetSelectedElements", "Reading the selection" },
    { "GetTypedPropertyValuesOfElements", "Reading property values" },
    { "IFCFileOperation", "Working with an IFC file" },
    { "InterpretGDLScript3D", "Running a GDL script" },
    { "IsLibraryPartSubtypeOf", "Checking library part type" },
    { "IsUsableGDLString", "Checking GDL text" },
    { "MakePropertyAvailableForElements", "Making property available" },
    { "MakePropertyUnavailableForElements", "Making property unavailable" },
    { "ModelToScreen", "Finding a place on screen" },
    { "ModifyChangeMarkers", "Updating change markers" },
    { "ModifyPropertyValueOfElements", "Changing property values" },
    { "NewProject", "Starting a new project" },
    { "OpenSettingsDialog", "Opening a settings dialog" },
    { "PhotoRender", "Rendering" },
    { "PickAttribute", "Choose an attribute" },
    { "PickAttributeFolder", "Choose an attribute folder" },
    { "PickLibraryFolder", "Choose a library folder" },
    { "PickLibraryPart", "Choose a library part" },
    { "PickLibraryPartFile", "Choose a library part file" },
    { "PickLibraryPartSaveLocation", "Choose where to save" },
    { "PickPictureFile", "Choose a picture" },
    { "PickZoneStampOrLabelFile", "Choose a zone stamp or label" },
    { "PublishPublisherSet", "Publishing" },
    { "QuitArchicad", "Closing Archicad" },
    { "RotateCopyElements", "Copying and rotating elements" },
    { "RunActionCenterChecks", "Running Action Center checks" },
    { "RunParameterScriptOfElements", "Updating element parameters" },
    { "SaveCurrentWindowAsImage", "Saving the window as an image" },
    { "ScreenToModel", "Finding a place in the model" },
    { "SetAnalyticalGenerationSettingsToNoRule", "Changing analytical settings" },
    { "SetArchicadVisibility", "Showing or hiding Archicad" },
    { "SetCurrentTool", "Switching tool" },
    { "SetDetailsOfElements", "Changing elements" },
    { "SetSuspendGroupsMode", "Switching Suspend Groups" },
    { "SetViewRotation", "Rotating the view" },
    { "SetZoom", "Zooming" },
    { "ShowAlert", "Answer the message in Archicad" },
    { "ShowElementsIn3D", "Showing elements in 3D" },
    { "ShowNotificationBubble", "Showing a notification" },
    { "SolveStairBaseline", "Working out a stair" },
    { "TeamworkReceive", "Receiving Teamwork changes" },
    { "TeamworkSend", "Sending Teamwork changes" },
    { "TestProgressRing", "Testing the progress ring" },
    { "ZoomToElements", "Zooming to elements" },
};

// The first word of a command's name, what the palette calls it, and whether such a command only reads.
struct Verb {
    const char* name;
    const char* phrase;
    bool        reads;
};

const Verb Verbs[] = {
    { "Activate", "Activating", false },
    { "Add", "Adding", false },
    { "Align", "Aligning", false },
    { "Apply", "Applying", false },
    { "Attach", "Attaching", false },
    { "Break", "Breaking", false },
    { "Calculate", "Calculating", true },
    { "Can", "Checking", true },
    { "Capture", "Capturing", true },
    { "Change", "Changing", false },
    { "Check", "Checking", true },
    { "Clone", "Copying", false },
    { "Close", "Closing", false },
    { "Compare", "Comparing", true },
    { "Connect", "Connecting", false },
    { "Consolidate", "Tidying up", false },
    { "Convert", "Converting", false },
    { "Copy", "Copying", false },
    { "Create", "Creating", false },
    { "Deactivate", "Deactivating", false },
    { "Delete", "Deleting", false },
    { "Detach", "Detaching", false },
    { "Distribute", "Distributing", false },
    { "Duplicate", "Duplicating", false },
    { "Edit", "Editing", false },
    { "Elevate", "Elevating", false },
    { "Export", "Exporting", false },
    { "Filter", "Filtering", true },
    { "Find", "Finding", true },
    { "Finish", "Finishing", false },
    { "Generate", "Generating", false },
    { "Get", "Reading", true },
    { "Grant", "Granting", false },
    { "Highlight", "Highlighting", false },
    { "Import", "Importing", false },
    { "Insert", "Inserting", false },
    { "Interpret", "Interpreting", true },
    { "Is", "Checking", true },
    { "Link", "Linking", false },
    { "Lock", "Locking", false },
    { "Measure", "Measuring", true },
    { "Merge", "Merging", false },
    { "Mirror", "Mirroring", false },
    { "Model", "Finding", true },
    { "Modify", "Changing", false },
    { "Move", "Moving", false },
    { "Open", "Opening", false },
    { "Place", "Placing", false },
    { "Print", "Printing", false },
    { "Publish", "Publishing", false },
    { "Read", "Reading", true },
    { "Rebuild", "Rebuilding", false },
    { "Recreate", "Recreating", false },
    { "Redraw", "Redrawing", true },
    { "Refresh", "Refreshing", true },
    { "Regularize", "Tidying up", false },
    { "Reindex", "Renumbering", false },
    { "Release", "Releasing", false },
    { "Reload", "Reloading", false },
    { "Remove", "Removing", false },
    { "Rename", "Renaming", false },
    { "Reorder", "Reordering", false },
    { "Request", "Requesting", false },
    { "Reserve", "Reserving", false },
    { "Reset", "Resetting", false },
    { "Resolve", "Looking up", true },
    { "Rotate", "Rotating", false },
    { "Run", "Running", false },
    { "Save", "Saving", false },
    { "Scale", "Scaling", false },
    { "Screen", "Finding", true },
    { "Search", "Searching", true },
    { "Set", "Changing", false },
    { "Show", "Showing", false },
    { "Split", "Splitting", false },
    { "Store", "Storing", false },
    { "Stretch", "Stretching", false },
    { "Transfer", "Transferring", false },
    { "Triangulate", "Triangulating", true },
    { "Trim", "Trimming", false },
    { "Ungroup", "Ungrouping", false },
    { "Unlink", "Unlinking", false },
    { "Unlock", "Unlocking", false },
    { "Unmerge", "Unmerging", false },
    { "Update", "Updating", false },
    { "Upload", "Uploading", false },
};

// Words of the names that read otherwise in a sentence; any other is written in small letters.
const Phrase Words[] = {
    { "Action", "Action" },
    { "Addon", "add-on" },
    { "Archicad", "Archicad" },
    { "Autotexts", "autotexts" },
    { "BIMcloud", "BIMcloud" },
    { "Defaults", "defaults" },
    { "Ids", "IDs" },
    { "Id", "ID" },
    { "Lib", "library" },
    { "Subelements", "sub-elements" },
    { "Teamwork", "Teamwork" },
    { "Xml", "XML" },
};

bool IsUpper (char c) { return c >= 'A' && c <= 'Z'; }
bool IsDigit (char c) { return c >= '0' && c <= '9'; }

// "Get3DCutPlanes" is Get, 3D, Cut, Planes; "GetIFCIdsOfElements" is Get, IFC, Ids, Of, Elements.
std::vector<std::string> SplitName (const std::string& name)
{
    std::vector<std::string> words;
    const size_t size = name.size ();
    size_t i = 0;
    while (i < size) {
        size_t end = i + 1;
        if (name.compare (i, 8, "BIMcloud") == 0) {
            end = i + 8;
        } else if (name.compare (i, 5, "AddOn") == 0) {
            words.push_back (i == 0 ? "Add" : "Addon");
            i += i == 0 ? 3 : 5;
            continue;
        } else if (IsDigit (name[i])) {
            while (end < size && IsDigit (name[end])) {
                ++end;
            }
            if (end < size && name[end] == 'D') {
                ++end;
            }
        } else if (IsUpper (name[i]) && end < size && IsUpper (name[end])) {
            while (end < size && IsUpper (name[end])) {
                ++end;
            }
            if (end < size && !IsDigit (name[end])) {
                --end;   // the last capital begins the next word
            }
        } else {
            while (end < size && !IsUpper (name[end]) && !IsDigit (name[end])) {
                ++end;
            }
        }
        words.push_back (name.substr (i, end - i));
        i = end;
    }
    return words;
}

std::string WordInSentence (const std::string& word)
{
    for (const Phrase& known : Words) {
        if (word == known.name) {
            return known.phrase;
        }
    }
    if (word.size () > 1 && (IsUpper (word[1]) || IsDigit (word[0]))) {
        return word;   // IFC, GDL, 3D
    }
    std::string small = word;
    small[0] = static_cast<char> (std::tolower (static_cast<unsigned char> (small[0])));
    return small;
}

const Verb* FindVerb (const std::string& word)
{
    for (const Verb& verb : Verbs) {
        if (word == verb.name) {
            return &verb;
        }
    }
    return nullptr;
}

}

std::string CommandPhrase (const std::string& commandName)
{
    for (const Phrase& phrase : Phrases) {
        if (commandName == phrase.name) {
            return phrase.phrase;
        }
    }
    std::vector<std::string> words = SplitName (commandName);
    if (words.empty ()) {
        return "Running a command";
    }
    // Almost every command is about elements: "Reading IFC properties" says enough.
    if (words.size () > 3 && words[words.size () - 2] == "Of" && words.back () == "Elements") {
        words.resize (words.size () - 2);
    }
    const Verb* verb = FindVerb (words[0]);
    std::string text = verb != nullptr ? verb->phrase : "Running";
    for (size_t i = verb != nullptr ? 1 : 0; i < words.size (); ++i) {
        text += " " + WordInSentence (words[i]);
    }
    return text;
}

bool CommandChangesSomething (const std::string& commandName)
{
    const std::vector<std::string> words = SplitName (commandName);
    if (words.empty ()) {
        return false;
    }
    const Verb* verb = FindVerb (words[0]);
    return verb == nullptr || !verb->reads;
}

bool CommandTextPacer::Show (const Entry& entry, TimePoint now)
{
    const bool changed = entry.phrase != shown.phrase;
    shown = entry;
    if (changed) {
        shownSince = now;
    }
    waiting = Entry ();   // it ran before this one: shown later, it would seem to run now
    return changed;
}

bool CommandTextPacer::MayReplace (TimePoint now) const
{
    return shown.name.empty () || shown.name == BatchCommandName || now - shownSince >= HoldTime;
}

bool CommandTextPacer::Begin (const std::string& commandName, TimePoint now)
{
    running.name = commandName;
    running.phrase = CommandPhrase (commandName);
    running.changes = CommandChangesSomething (commandName);
    began = now;

    const std::map<std::string, std::chrono::milliseconds>::const_iterator last = took.find (commandName);
    const bool likelyLong = last != took.end () ? last->second >= LongCommand : running.changes;
    if (running.phrase == shown.phrase || MayReplace (now) || likelyLong) {
        return Show (running, now);
    }
    if (waiting.name.empty () || running.changes || !waiting.changes) {
        waiting = running;
    }
    return false;
}

bool CommandTextPacer::End (TimePoint now)
{
    if (running.name.empty ()) {
        return false;
    }
    took[running.name] = std::chrono::duration_cast<std::chrono::milliseconds> (now - began);
    running = Entry ();
    return false;
}

std::chrono::milliseconds CommandTextPacer::BusyFor () const
{
    const std::map<std::string, std::chrono::milliseconds>::const_iterator last = took.find (running.name);
    return last != took.end () && last->second >= BusyCommand ? last->second : std::chrono::milliseconds::zero ();
}

bool CommandTextPacer::Tick (TimePoint now)
{
    if (!MayReplace (now)) {
        return false;
    }
    if (!running.name.empty ()) {
        return running.phrase != shown.phrase && Show (running, now);
    }
    if (waiting.name.empty ()) {
        return false;
    }
    const Entry next = waiting;
    return Show (next, now);
}

void CommandTextPacer::Reset ()
{
    shown = Entry ();
    waiting = Entry ();
}
