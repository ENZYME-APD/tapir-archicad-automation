#pragma once

#include "APIEnvir.h"
#include "ACAPinc.h"
#include "ObjectState.hpp"
#include "UniString.hpp"

#include <chrono>
#include <ctime>
#include <string>
#include <vector>

// What Tapir did in the model, shown to the person in front of it while an AI assistant or a script works: the
// elements a command made or changed light up for a moment, the palette counts them and sums them up when the work
// is done, and the Tapir logo's menu lists what was done, each line showing its elements again.
//
// Every command goes through ArchicadSchemaCommand::Execute (or the batch of ExecuteCommands), which puts a
// CommandWatch around it, so no command does anything for this. What changed is read from Archicad, not taken from
// the command's word: an element was changed when its modification stamp is another, deleted when it is gone.
class ModelActivity
{
public:
    // Around one command: reads the elements its parameters name before it runs, and what became of them in Finish.
    class CommandWatch
    {
    public:
        CommandWatch (const GS::String& commandName, const GS::ObjectState& parameters);
        // After the command, with its answer. Not called when it threw.
        void Finish (const GS::ObjectState& response);

    private:
        std::string                name;
        bool                       changes = false;    // it may change something
        bool                       dryRun = false;
        bool                       highlights = false; // HighlightElements with elements
        std::vector<API_Elem_Head> before;
    };

    // Around the commands of a batch: what they did counts once the batch succeeded, as Archicad rolls it back otherwise.
    class BatchScope
    {
    public:
        BatchScope ();
        ~BatchScope ();
        void Succeeded () { succeeded = true; }

    private:
        bool succeeded = false;
    };

    // "9 made" for the palette's text while commandName runs again and again; empty when it has made nothing yet.
    static GS::UniString TallyOf (const GS::UniString& commandName);
    // "Made 12 walls, changed 3 slabs": the work since Tapir was last idle for a minute. When nothing was changed,
    // what was read, and that nothing was changed. Empty when there is nothing to tell.
    static GS::UniString Summary ();
    static bool HasElementsToShow ();

    // The list of the logo's menu, the newest first.
    struct ListLine {
        GS::UniString text;        // "12:44  Made 12 walls"
        bool          canShow;     // it has elements that are still in the model (the menu ends the line with an arrow)
    };
    static std::vector<ListLine> List ();

    // Each brings the elements into view (the floor plan and their story when neither the floor plan nor the 3D
    // window is in front) and lights them up. Done from Archicad's event loop, as they change the window.
    static void ShowLatest ();               // what Summary tells
    static void ShowLine (size_t index);     // a line of List

    static bool IsLighting ();               // elements are lit, or wait to be: the palette's timer goes on
    static void Tick ();                     // the palette's timer: puts the lights out when their time is over
    static void PutOut ();                   // at once, e.g. when the palette closes or the setting is turned off
    static void ProjectChanged ();           // another project: forgets everything

    static GSErrCode Register ();            // RegisterInterface
    static GSErrCode Install ();             // Initialize
};
