#include "ModelActivity.hpp"
#include "AddOnLanguage.hpp"
#include "AddOnIds.hpp"
#include "ChangeWords.hpp"
#include "CommandBase.hpp"
#include "CommandPhrase.hpp"
#include "MigrationHelper.hpp"
#include "ResourceIds.hpp"
#include "RS.hpp"
#include "TapirPalette.hpp"

#include <algorithm>
#include <cstring>
#include <deque>
#include <iterator>
#include <map>

namespace {

using Clock = std::chrono::steady_clock;

constexpr std::chrono::milliseconds LitTime (4000);         // how long an element stays lit after its change
constexpr std::chrono::milliseconds PutOutInterval (500);   // lights that end one after the other go out together
constexpr std::chrono::seconds      SessionGap (60);        // work after a longer pause is summed up on its own
constexpr std::chrono::seconds      LineGap (60);           // the same command again within this adds to its line
constexpr size_t MaxLines = 20;
constexpr size_t MaxWatched = 5000;       // of the elements a command is given; beyond it the rest is not looked at
constexpr size_t MaxRemembered = 20000;   // elements in all lines

enum class Change { Made, Changed, Deleted };

struct GuidLess {
    bool operator() (const API_Guid& a, const API_Guid& b) const { return std::memcmp (&a, &b, sizeof (API_Guid)) < 0; }
};

struct ElementChange {
    Change      change = Change::Changed;
    std::string type;
    short       story = 0;
};

using ElementChanges = std::map<API_Guid, ElementChange, GuidLess>;

// One command, or the same one several times in a row.
struct Line {
    std::time_t              at = 0;
    Clock::time_point        last;
    std::string              commandName;
    ElementChanges           elements;
    std::string              done;      // what a command without elements did: "Created layers"
    std::vector<std::string> read;      // what commands that only read looked at
};

struct Light {
    Change            change;
    Clock::time_point since;
};

std::deque<Line> lines;             // the newest last
std::vector<Line> batchLines;       // of the open batch
int batchDepth = 0;
Clock::time_point lastWork;
std::deque<Line>::size_type sessionLines = 0;   // the last lines that belong to the work going on

std::map<API_Guid, Light, GuidLess> lights;
bool lightsShown = false;           // Archicad's highlight is ours
bool lightsWait = false;            // lights were added that are not shown yet
Clock::time_point lightsChanged;
Clock::duration lightsCost = Clock::duration::zero ();
bool otherHighlight = false;        // the HighlightElements command highlights: Archicad has one highlight, it is kept

constexpr GSType EventLoopCommand = 'TACT';
constexpr Int32  EventLoopCommandVersion = 1;
bool applyRequested = false;
ElementChanges showRequested;

// The green of the palette's ring for what is new, the orange of Archicad's dark mode table for what was changed.
API_RGBAColor ColorOf (Change change)
{
    constexpr double Alpha = 0.75;
    return change == Change::Made ?
        API_RGBAColor { 0x06 / 255.0, 0xA6 / 255.0, 0x47 / 255.0, Alpha } :
        API_RGBAColor { 0xFD / 255.0, 0x80 / 255.0, 0x14 / 255.0, Alpha };
}

bool IsInModel (const API_Guid& guid)
{
    API_Elem_Head header = {};
    return LoadElementHeaderByGuid (guid, header);
}

void ApplyLights ()
{
    const Clock::time_point begin = Clock::now ();
    // An element may be gone by now, deleted or undone by the user: Archicad is never given one that does not exist.
    for (auto it = lights.begin (); it != lights.end ();) {
        it = begin - it->second.since >= LitTime || !IsInModel (it->first) ? lights.erase (it) : std::next (it);
    }
    lightsWait = false;
    lightsChanged = begin;
    if (otherHighlight || (lights.empty () && !lightsShown)) {
        return;
    }
    if (lights.empty ()) {
        ACAPI_UserInput_ClearElementHighlight ();
        lightsShown = false;
    } else {
        GS::HashTable<API_Guid, API_RGBAColor> colors;
        for (const auto& light : lights) {
            colors.Add (light.first, ColorOf (light.second.change));
        }
        ACAPI_UserInput_SetElementHighlight (colors, GS::Optional<bool> (), GS::Optional<API_RGBAColor> ());
        lightsShown = true;
    }
    ACAPI_View_Redraw ();
    lightsCost = Clock::now () - begin;
}

void RequestFromEventLoop ()
{
    API_ModulID self = {};
    self.developerID = TapirDeveloperId;
    self.localID = TapirLocalId;
    ACAPI_AddOnAddOnCommunication_CallFromEventLoop (&self, EventLoopCommand, EventLoopCommandVersion, nullptr, true, nullptr);
}

bool ShowsLights ()
{
    return TapirPalette::ShowsModelActivity ();
}

void LightUp (const ElementChanges& elements)
{
    if (!ShowsLights ()) {
        return;
    }
    const Clock::time_point now = Clock::now ();
    for (const auto& element : elements) {
        if (element.second.change == Change::Deleted) {
            lightsWait = lights.erase (element.first) > 0 || lightsWait;
        } else {
            lights[element.first] = { element.second.change, now };
            lightsWait = true;
        }
    }
    if (!lightsWait) {
        return;
    }
    // In a large model a redraw may take long: the work never waits for lights more than a tenth of its time.
    if (now - lightsChanged >= lightsCost * 10) {
        ApplyLights ();
    }
    TapirPalette::StartModelActivityTimer ();
}

void AddElementIds (const GS::ObjectState& os, int depth, std::vector<API_Guid>& ids)
{
    if (ids.size () >= MaxWatched) {
        return;
    }
    const GS::ObjectState* elementId = os.Get ("elementId");
    if (elementId != nullptr) {
        ids.push_back (GetGuidFromObjectState (*elementId));
    }
    if (depth == 0) {
        return;
    }
    for (const GS::String& field : os.GetFieldNames ()) {
        if (!os.IsList (field)) {
            continue;
        }
        GS::Array<GS::ObjectState> items;
        if (!os.Get (field, items)) {
            continue;
        }
        for (const GS::ObjectState& item : items) {
            AddElementIds (item, depth - 1, ids);
        }
    }
}

void AddSelectedElements (std::vector<API_Guid>& ids)
{
    API_SelectionInfo selectionInfo = {};
    GS::Array<API_Neig> selectedNeigs;
    const GSErrCode err = ACAPI_Selection_Get (&selectionInfo, &selectedNeigs, false);
    BMKillHandle (reinterpret_cast<GSHandle*> (&selectionInfo.marquee.coords));
    if (err != NoError) {
        return;
    }
    for (const API_Neig& neig : selectedNeigs) {
        ids.push_back (neig.guid);
    }
}

bool Contains (const std::string& text, const char* part)
{
    return text.find (part) != std::string::npos;
}

// A command that makes a picture, a file or a publication of what the window shows: the lights must not be in it.
bool TakesPicture (const std::string& commandName)
{
    for (const char* part : { "Image", "Picture", "Publish", "Print", "Render", "Export", "Save", "ExecuteCommands" }) {
        if (Contains (commandName, part)) {
            return true;
        }
    }
    return false;
}

bool Succeeded (const GS::ObjectState& response)
{
    bool success = true;
    if (response.Contains ("error") || (response.Get ("success", success) && !success)) {
        return false;
    }
    GS::Array<GS::ObjectState> results;
    if (!response.Get ("executionResults", results) || results.IsEmpty ()) {
        return true;
    }
    for (const GS::ObjectState& result : results) {
        if (result.Get ("success", success) && success) {
            return true;
        }
    }
    return false;
}

std::string TypeOf (const API_Elem_Head& header)
{
    return GetElementTypeNonLocalizedName (header, GetElemTypeId (header)).ToCStr (0, MaxUSize, CC_UTF8).Get ();
}

// What was made and then changed is new; what was made and then deleted never was; what was changed and deleted is gone.
void Merge (ElementChanges& into, const ElementChanges& changes)
{
    for (const auto& item : changes) {
        const ElementChanges::iterator known = into.find (item.first);
        if (known == into.end ()) {
            into.insert (item);
        } else if (item.second.change == Change::Deleted && known->second.change == Change::Made) {
            into.erase (known);
        } else if (known->second.change != Change::Made) {
            known->second = item.second;
        }
    }
}

void CountByChange (const ElementChanges& elements, ElementCounts& made, ElementCounts& changed, ElementCounts& deleted)
{
    for (const auto& item : elements) {
        ElementCounts& counts = item.second.change == Change::Made ? made : item.second.change == Change::Changed ? changed : deleted;
        ++counts[item.second.type];
    }
}

std::string TextOf (const ElementChanges& elements)
{
    ElementCounts made, changed, deleted;
    CountByChange (elements, made, changed, deleted);
    return ChangesSentence (made, changed, deleted);
}

std::string TextOf (const Line& line)
{
    if (!line.elements.empty ()) {
        return TextOf (line.elements);
    }
    return line.done.empty () ? ReadSentence (line.read) : line.done;
}

GS::UniString FromUtf8 (const std::string& text)
{
    return GS::UniString (text.c_str (), CC_UTF8);
}

GS::UniString ActivityText (Int32 index)
{
    return GetLocalizedString (ID_ACTIVITY_STRINGS, index);
}

// The line that line adds to, as an assistant makes one wall after the other and looks at the model in between: the
// last change when it was the same command, whatever was read since, or the last reading of this work.
std::deque<Line>::iterator FindLineToContinue (const Line& line)
{
    size_t left = sessionLines;
    for (auto known = lines.end (); left > 0; --left) {
        --known;
        const bool sameKind = known->read.empty () == line.read.empty ();
        if (!sameKind) {
            continue;
        }
        const bool continues = line.last - known->last <= LineGap &&
            (!line.read.empty () || (known->commandName == line.commandName && known->elements.empty () == line.elements.empty ()));
        return continues ? known : lines.end ();
    }
    return lines.end ();
}

void AddLine (const Line& line)
{
    if (line.last - lastWork > SessionGap) {
        sessionLines = 0;
    }
    lastWork = line.last;

    const std::deque<Line>::iterator known = FindLineToContinue (line);
    if (known != lines.end ()) {
        Line merged = *known;
        merged.at = line.at;
        merged.last = line.last;
        Merge (merged.elements, line.elements);
        for (const std::string& thing : line.read) {
            if (std::find (merged.read.begin (), merged.read.end (), thing) == merged.read.end ()) {
                merged.read.push_back (thing);
            }
        }
        lines.erase (known);
        lines.push_back (merged);   // the newest again
    } else {
        lines.push_back (line);
        ++sessionLines;
    }

    size_t remembered = 0;
    for (const Line& known : lines) {
        remembered += known.elements.size ();
    }
    while (lines.size () > MaxLines || (remembered > MaxRemembered && lines.size () > 1)) {
        remembered -= lines.front ().elements.size ();
        lines.pop_front ();
    }
    sessionLines = std::min (sessionLines, lines.size ());
}

// The elements of the work going on, each with what became of it in the end.
ElementChanges SessionElements ()
{
    ElementChanges elements;
    for (size_t i = lines.size () - sessionLines; i < lines.size (); ++i) {
        Merge (elements, lines[i].elements);
    }
    return elements;
}

bool AnyInModel (const ElementChanges& elements)
{
    for (const auto& element : elements) {
        if (element.second.change != Change::Deleted && IsInModel (element.first)) {
            return true;
        }
    }
    return false;
}

// The story most of the elements are on.
short StoryOf (const ElementChanges& elements)
{
    std::map<short, size_t> counts;
    for (const auto& element : elements) {
        ++counts[element.second.story];
    }
    short story = 0;
    size_t most = 0;
    for (const auto& count : counts) {
        if (count.second > most) {
            story = count.first;
            most = count.second;
        }
    }
    return story;
}

void BringIntoView (const ElementChanges& elements)
{
    API_WindowInfo window = {};
    if (ACAPI_Window_GetCurrentWindow (&window) != NoError) {
        return;
    }
    if (window.typeID != APIWind_3DModelID) {
        if (window.typeID != APIWind_FloorPlanID) {
            API_WindowInfo floorPlan = {};
            floorPlan.typeID = APIWind_FloorPlanID;
            if (ACAPI_Window_GetDatabaseInfo (&floorPlan) == NoError) {
                ACAPI_Database_ChangeCurrentDatabase (&floorPlan);
            }
            if (ACAPI_Window_ChangeWindow (&floorPlan) != NoError) {
                return;
            }
        }
        const short story = StoryOf (elements);
        API_StoryInfo storyInfo = {};
        const GSErrCode err = ACAPI_ProjectSetting_GetStorySettings (&storyInfo);
        BMKillHandle (reinterpret_cast<GSHandle*> (&storyInfo.data));
        if (err == NoError && storyInfo.actStory != story && story >= storyInfo.firstStory && story <= storyInfo.lastStory) {
            API_StoryCmdType storyCommand = {};
            storyCommand.action = APIStory_GoTo;
            storyCommand.index = story;
            ACAPI_ProjectSetting_ChangeStorySettings (&storyCommand);
        }
    }
    GS::Array<API_Guid> guids;
    for (const auto& element : elements) {
        guids.Push (element.first);
    }
    ACAPI_View_ZoomToElements (&guids);
}

void RequestShow (const ElementChanges& elements)
{
    showRequested.clear ();
    for (const auto& element : elements) {
        if (element.second.change != Change::Deleted && IsInModel (element.first)) {
            showRequested.insert (element);
        }
    }
    if (!showRequested.empty ()) {
        RequestFromEventLoop ();
    }
}

GSErrCode EventLoopHandler (GSHandle /*parameters*/, GSPtr /*resultData*/, bool /*silentMode*/)
{
    if (!showRequested.empty ()) {
        ElementChanges elements;
        elements.swap (showRequested);
        BringIntoView (elements);
        lights.clear ();      // only these, so that they stand out
        lightsCost = Clock::duration::zero ();
        LightUp (elements);
    }
    if (applyRequested) {
        applyRequested = false;
        ApplyLights ();
    }
    return NoError;
}

}

ModelActivity::CommandWatch::CommandWatch (const GS::String& commandName, const GS::ObjectState& parameters) :
    name (commandName.ToCStr ()),
    changes (CommandChangesSomething (name))
{
    if (lightsShown && TakesPicture (name)) {
        PutOut ();
    }
    if (name == "HighlightElements") {
        GS::Array<GS::ObjectState> elements;
        highlights = parameters.Get ("elements", elements) && !elements.IsEmpty ();
    }
    parameters.Get ("dryRun", dryRun);
    if (!changes || dryRun) {
        return;
    }
    std::vector<API_Guid> ids;
    AddElementIds (parameters, 1, ids);
    if (Contains (name, "Selected")) {
        AddSelectedElements (ids);
    }
    before.reserve (ids.size ());
    for (const API_Guid& id : ids) {
        API_Elem_Head header = {};
        if (LoadElementHeaderByGuid (id, header)) {
            before.push_back (header);
        }
    }
}

void ModelActivity::CommandWatch::Finish (const GS::ObjectState& response)
{
    if (name == "HighlightElements") {
        // The command's own highlight replaced the lights, or took every highlight away.
        lights.clear ();
        lightsShown = false;
        lightsWait = false;
        otherHighlight = highlights;
        return;
    }
    if (dryRun) {
        return;
    }

    Line line;
    line.at = std::time (nullptr);
    line.last = Clock::now ();
    line.commandName = name;

    if (!changes) {
        const std::string read = ReadWords (name);
        if (!read.empty ()) {
            line.read.push_back (read);
        }
    } else {
        // A property or a classification may change and leave the modification stamp as it was: the command's own
        // result tells, as for the notification clients (ElementChangeReporter::MarkChangedIfSucceeded).
        GS::Array<GS::ObjectState> results;
        const bool byResult = (Contains (name, "Propert") || Contains (name, "Classification")) &&
            response.Get ("executionResults", results) && results.GetSize () == before.size ();
        std::map<API_Guid, bool, GuidLess> known;
        UIndex index = 0;
        for (const API_Elem_Head& header : before) {
            known[header.guid] = true;
            API_Elem_Head now = {};
            const bool exists = LoadElementHeaderByGuid (header.guid, now);
            bool success = false;
            const bool saysChanged = byResult && results[index].Get ("success", success) && success;
            ++index;
            if (!exists || now.modiStamp != header.modiStamp || saysChanged) {
                line.elements[header.guid] = { exists ? Change::Changed : Change::Deleted, TypeOf (header), exists ? now.floorInd : header.floorInd };
            }
        }
        if (CommandMakesElements (name)) {
            std::vector<API_Guid> ids;
            AddElementIds (response, 2, ids);
            for (const API_Guid& id : ids) {
                API_Elem_Head header = {};
                if (known.count (id) == 0 && LoadElementHeaderByGuid (id, header)) {
                    line.elements[id] = { Change::Made, TypeOf (header), header.floorInd };
                }
            }
        }
        if (line.elements.empty () && Succeeded (response)) {
            line.done = DoneWords (name);
            // Not "Changed walls" when Archicad changed none of the walls it was given.
            if (!before.empty () && line.done.compare (0, 7, "Changed") == 0) {
                line.done.clear ();
            }
        }
    }
    if (line.elements.empty () && line.done.empty () && line.read.empty ()) {
        return;
    }
    if (batchDepth > 0) {
        batchLines.push_back (line);
        return;
    }
    AddLine (line);
    LightUp (line.elements);
    TapirPalette::ModelActivityChanged ();
}

ModelActivity::BatchScope::BatchScope ()
{
    if (batchDepth++ == 0) {
        batchLines.clear ();
    }
}

ModelActivity::BatchScope::~BatchScope ()
{
    if (--batchDepth > 0) {
        return;
    }
    std::vector<Line> done;
    done.swap (batchLines);
    if (!succeeded) {
        return;
    }
    ElementChanges elements;
    for (const Line& line : done) {
        AddLine (line);
        Merge (elements, line.elements);
    }
    LightUp (elements);
    TapirPalette::ModelActivityChanged ();
}

GS::UniString ModelActivity::TallyOf (const GS::UniString& commandName)
{
    size_t left = sessionLines;
    auto line = lines.rbegin ();
    while (left > 0 && FromUtf8 (line->commandName) != commandName) {
        ++line;
        --left;
    }
    if (left == 0) {
        return GS::EmptyUniString;
    }
    ElementCounts made, changed, deleted;
    CountByChange (line->elements, made, changed, deleted);
    size_t count = 0;
    for (const auto& item : !made.empty () ? made : !changed.empty () ? changed : deleted) {
        count += item.second;
    }
    if (count == 0) {
        return GS::EmptyUniString;
    }
    const Int32 text = !made.empty () ? ID_ACTIVITY_STRINGS_MADE : !changed.empty () ? ID_ACTIVITY_STRINGS_CHANGED : ID_ACTIVITY_STRINGS_DELETED;
    return GS::UniString::Printf (ActivityText (text), static_cast<int> (count));
}

GS::UniString ModelActivity::Summary ()
{
    if (sessionLines == 0 || Clock::now () - lastWork > SessionGap) {
        return GS::EmptyUniString;
    }
    const std::string elementsText = TextOf (SessionElements ());
    if (!elementsText.empty ()) {
        return FromUtf8 (elementsText);
    }
    std::vector<std::string> read;
    for (size_t i = lines.size (); i > lines.size () - sessionLines; --i) {
        const Line& line = lines[i - 1];
        if (!line.done.empty ()) {
            return FromUtf8 (line.done);   // the latest thing done
        }
        for (const std::string& thing : line.read) {
            if (std::find (read.begin (), read.end (), thing) == read.end ()) {
                read.push_back (thing);
            }
        }
    }
    return read.empty () ? GS::UniString () : FromUtf8 (ReadSentence (read)) + ActivityText (ID_ACTIVITY_STRINGS_CHANGED_NOTHING);
}

bool ModelActivity::HasElementsToShow ()
{
    return AnyInModel (SessionElements ());
}

std::vector<ModelActivity::ListLine> ModelActivity::List ()
{
    std::vector<ListLine> list;
    for (auto line = lines.rbegin (); line != lines.rend (); ++line) {
        char time[16] = {};
        const std::tm* local = std::localtime (&line->at);
        if (local != nullptr) {
            std::strftime (time, sizeof (time), "%H:%M", local);
        }
        GS::UniString text = FromUtf8 (std::string (time) + "   " + TextOf (*line));
        const bool canShow = AnyInModel (line->elements);
        ElementCounts made, changed, deleted;
        CountByChange (line->elements, made, changed, deleted);
        if (!canShow && (!made.empty () || !changed.empty ())) {
            text += ActivityText (ID_ACTIVITY_STRINGS_NO_LONGER_THERE);
        }
        list.push_back ({ text, canShow });
    }
    return list;
}

void ModelActivity::ShowLatest ()
{
    RequestShow (SessionElements ());
}

void ModelActivity::ShowLine (size_t index)
{
    if (index < lines.size ()) {
        RequestShow (lines[lines.size () - 1 - index].elements);
    }
}

bool ModelActivity::IsLighting ()
{
    return lightsShown || lightsWait;
}

void ModelActivity::Tick ()
{
    if (!IsLighting () || applyRequested) {
        return;
    }
    const Clock::time_point now = Clock::now ();
    const Clock::duration sinceChange = now - lightsChanged;
    if (sinceChange < PutOutInterval || sinceChange < lightsCost * 10) {
        return;
    }
    bool ended = lightsWait || lights.empty ();
    for (auto light = lights.begin (); !ended && light != lights.end (); ++light) {
        ended = now - light->second.since >= LitTime;
    }
    if (ended) {
        // Not from the timer itself, which also fires in the middle of the user's drawing.
        applyRequested = true;
        RequestFromEventLoop ();
    }
}

void ModelActivity::PutOut ()
{
    lights.clear ();
    ApplyLights ();
}

void ModelActivity::ProjectChanged ()
{
    lines.clear ();
    batchLines.clear ();
    sessionLines = 0;
    lights.clear ();
    showRequested.clear ();
    lightsShown = false;
    lightsWait = false;
    otherHighlight = false;
}

GSErrCode ModelActivity::Register ()
{
    return ACAPI_AddOnAddOnCommunication_RegisterSupportedService (EventLoopCommand, EventLoopCommandVersion);
}

GSErrCode ModelActivity::Install ()
{
    return ACAPI_AddOnIntegration_InstallModulCommandHandler (EventLoopCommand, EventLoopCommandVersion, EventLoopHandler);
}
