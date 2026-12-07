#include "DeveloperTools.hpp"

#include "SchemaDefinitions.hpp"
#include "TapirPalette.hpp"
#include "OnlineChecks.hpp"

#include "File.hpp"
#include "JSON/SchemaDocument.hpp"
#include "GSProcessControl.hpp"
#if defined (WINDOWS)
#include "Win32Interface.hpp"
#endif

#include <algorithm>
#include <thread>
#include <utility>

static std::vector<CommandGroup> gCommandGroups;
static std::chrono::steady_clock::duration gCommandRegistrationTime {};
static std::chrono::steady_clock::duration gInitializeTime {};

static bool WriteStringToFile (const IO::Location& location, const GS::UniString& content)
{
    IO::File file (location, IO::File::OnNotFound::Create);
    if (file.Open (IO::File::OpenMode::WriteEmptyMode) != NoError) {
        return false;
    }

    std::string contentString (content.ToCStr (CC_UTF8).Get ());
    if (file.WriteBin ((char*) contentString.c_str (), (GS::USize) contentString.size ()) != NoError) {
        return false;
    }

    file.Close ();
    return true;
}

static bool GenerateDocumentation (const IO::Location& folder, const std::vector<CommandGroup>& commandGroups)
{
    static const GS::UniString NullString ("null");
    IO::Location commonSchemaLocation = folder;
    commonSchemaLocation.AppendToLocal (IO::Name ("common_schema_definitions.js"));
    GS::UniString commonSchemaContent = "var gSchemaDefinitions = " + GetCommonSchemaDefinitions () + ";";
    if (!WriteStringToFile (commonSchemaLocation, commonSchemaContent)) {
        return false;
    }

    IO::Location commandDefinitionLocation = folder;
    commandDefinitionLocation.AppendToLocal (IO::Name ("command_definitions.js"));
    GS::UniString commandDefinitionContent = "var gCommands = [";
    for (size_t groupIndex = 0; groupIndex < commandGroups.size (); groupIndex++) {
        const CommandGroup& group = commandGroups[groupIndex];
        GS::UniString groupCommandsContent;
        for (size_t commandIndex = 0; commandIndex < group.commands.size (); commandIndex++) {
            const CommandInfo& command = group.commands[commandIndex];
            const GS::Optional<GS::UniString> inputScheme = command.command->GetInputParametersSchema ();
            const GS::Optional<GS::UniString> outputScheme = command.command->GetRawResponseSchema ();
            groupCommandsContent += GS::UniString::Printf (R"({
                "name": "%T",
                "version": "%T",
                "description": "%T",
                "inputScheme": %T,
                "outputScheme": %T
            })",
                command.name.ToPrintf (),
                command.version.ToPrintf (),
                command.description.ToPrintf (),
                inputScheme.HasValue () ? inputScheme.Get ().ToPrintf () : NullString.ToPrintf (),
                outputScheme.HasValue () ? outputScheme.Get ().ToPrintf () : NullString.ToPrintf ()
            );
            if (commandIndex < group.commands.size () - 1) {
                groupCommandsContent += ",";
            }
        }
        commandDefinitionContent += GS::UniString::Printf (R"({
            "name": "%T",
            "commands": [%T]
        })",
            group.name.ToPrintf (),
            groupCommandsContent.ToPrintf ()
        );
        if (groupIndex < commandGroups.size () - 1) {
            commandDefinitionContent += ",";
        }
    }
    commandDefinitionContent += "];";
    if (!WriteStringToFile (commandDefinitionLocation, commandDefinitionContent)) {
        return false;
    }

    return true;
}

CommandInfo::CommandInfo (const GS::UniString& name, const GS::UniString& description, const GS::UniString& version, const CommandBase& command) :
    name (name),
    description (description),
    version (version),
    command (&command)
{
}

CommandGroup::CommandGroup (const GS::UniString& name) :
    name (name),
    commands ()
{
}

void AddCommandGroup (const CommandGroup& commandGroup)
{
    gCommandGroups.push_back (commandGroup);
}

void AddCommandRegistrationTime (std::chrono::steady_clock::duration duration)
{
    gCommandRegistrationTime += duration;
}

void SetInitializeTime (std::chrono::steady_clock::duration duration)
{
    gInitializeTime = duration;
}

GenerateDocumentationCommand::GenerateDocumentationCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GenerateDocumentationCommand::GetName () const
{
    return "GenerateDocumentation";
}

GS::Optional<GS::UniString> GenerateDocumentationCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "destinationFolder": {
                "type": "string",
                "description": "Destination folder for the generated documentation files.",
                "minLength": 1
            }
        },
        "additionalProperties": false,
        "required": [
            "destinationFolder"
        ]
    })";
}

GS::Optional<GS::UniString> GenerateDocumentationCommand::GetRawResponseSchema () const
{
    return R"({
        "$ref": "#/ExecutionResult"
    })";
}

GS::ObjectState GenerateDocumentationCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    GS::UniString destinationFolder;
    parameters.Get ("destinationFolder", destinationFolder);

    IO::Location destinationFolderLoc (destinationFolder);
    if (!GenerateDocumentation (destinationFolderLoc, gCommandGroups)) {
        return CreateFailedExecutionResult (APIERR_GENERAL, "Failed to generate documentation.");
    }
    return CreateSuccessfulExecutionResult ();
}

GetCommandsCommand::GetCommandsCommand () :
    CommandBase (CommonSchema::Used)
{
}

GS::String GetCommandsCommand::GetName () const
{
    return "GetCommands";
}

GS::Optional<GS::UniString> GetCommandsCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "commands": {
                "type": "array",
                "description": "Every command of the Tapir Add-On, in the order of the command reference.",
                "items": {
                    "$ref": "#/TapirCommandDescription"
                }
            }
        },
        "additionalProperties": false,
        "required": [
            "commands"
        ]
    })";
}

GS::ObjectState GetCommandsCommand::Execute (const GS::ObjectState& /*parameters*/, GS::ProcessControl& /*processControl*/) const
{
    GS::ObjectState response;
    const auto& commands = response.AddList<GS::ObjectState> ("commands");
    for (const CommandGroup& group : gCommandGroups) {
        for (const CommandInfo& command : group.commands) {
            GS::ObjectState commandInfo;
            commandInfo.Add ("name", command.name);
            commandInfo.Add ("group", group.name);
            commandInfo.Add ("version", command.version);
            commandInfo.Add ("description", command.description);
            commands (commandInfo);
        }
    }
    return response;
}

namespace {

using SchemaClock = std::chrono::steady_clock;

// A command's input schema and the common definitions it uses, as the command declares them.
struct DeclaredSchema
{
    GS::UniString schema;
    GS::Optional<GS::UniString> definitions;
};

// One way of writing the schemas for Archicad: the text before the compact schemas (ToArchicadSchemaReferences) or
// the compact text (ToArchicadSchema). The times are the fastest of the runs.
struct SchemaVariant
{
    GS::UniString (*convert) (const GS::UniString&);
    std::vector<GS::UniString> documents;
    Int64 bytes = 0;
    SchemaClock::duration preparation = SchemaClock::duration::max ();
    SchemaClock::duration load = SchemaClock::duration::max ();
    Int32 failed = 0;
};

}

static double ToMilliseconds (SchemaClock::duration duration)
{
    return std::chrono::duration<double, std::milli> (duration).count ();
}

static std::string ToUtf8 (const GS::UniString& text)
{
    return std::string (text.ToCStr (0, MaxUSize, CC_UTF8).Get ());
}

// The schema Archicad validates a command's input with: the definitions GetSchemaDefinitions hands it go under
// "definitions" of the input schema (see SchemaCompaction.hpp).
static GS::UniString SchemaWithDefinitions (const std::string& schema, const std::string* definitions)
{
    std::string result = schema;
    const size_t brace = result.find ('{');
    if (definitions != nullptr && brace != std::string::npos) {
        const size_t next = result.find_first_not_of (" \t\r\n", brace + 1);
        const bool isEmpty = next != std::string::npos && result[next] == '}';
        result.insert (brace + 1, "\"definitions\":" + *definitions + (isEmpty ? "" : ","));
    }
    return GS::UniString (result.c_str (), CC_UTF8);
}

// Writes the schemas the way of this variant, as the add-on does for each command while Archicad loads it, and
// keeps the time it took when it is the fastest so far. The first run also keeps the schemas Archicad would get.
static void PrepareSchemas (const std::vector<DeclaredSchema>& declared, SchemaVariant& variant)
{
    std::vector<std::pair<GS::UniString, GS::Optional<GS::UniString>>> converted;
    converted.reserve (declared.size ());
    const SchemaClock::time_point start = SchemaClock::now ();
    for (const DeclaredSchema& item : declared) {
        GS::Optional<GS::UniString> definitions;
        if (item.definitions.HasValue ()) {
            definitions = variant.convert (item.definitions.Get ());
        }
        converted.emplace_back (variant.convert (item.schema), definitions);
    }
    variant.preparation = std::min (variant.preparation, SchemaClock::now () - start);

    if (!variant.documents.empty ()) {
        return;
    }
    for (const auto& item : converted) {
        const std::string schema = ToUtf8 (item.first);
        if (item.second.HasValue ()) {
            const std::string definitions = ToUtf8 (item.second.Get ());
            variant.bytes += static_cast<Int64> (schema.size () + definitions.size ());
            variant.documents.push_back (SchemaWithDefinitions (schema, &definitions));
        } else {
            variant.bytes += static_cast<Int64> (schema.size ());
            variant.documents.push_back (SchemaWithDefinitions (schema, nullptr));
        }
    }
}

// Builds Archicad's schema document (the JSON module's SchemaDocument, which reads the text and the schema in it)
// of every schema of this variant, and keeps the time it took when it is the fastest so far.
static void LoadSchemas (SchemaVariant& variant)
{
    Int32 failed = 0;
    const SchemaClock::time_point start = SchemaClock::now ();
    for (const GS::UniString& schema : variant.documents) {
        try {
            JSON::SchemaDocument document (schema);
        } catch (...) {
            ++failed;
        }
    }
    variant.load = std::min (variant.load, SchemaClock::now () - start);
    variant.failed = failed;
}

static GS::ObjectState SchemaVariantResult (const SchemaVariant& variant)
{
    GS::ObjectState result;
    result.Add ("bytes", variant.bytes);
    result.Add ("preparationMilliseconds", ToMilliseconds (variant.preparation));
    result.Add ("loadMilliseconds", ToMilliseconds (variant.load));
    result.Add ("failed", variant.failed);
    return result;
}

static GS::ObjectState RepositoryDownloadCountsResult (const RepositoryDownloadCounts& counts)
{
    GS::ObjectState result;
    result.Add ("repositories", static_cast<Int32> (counts.repositories));
    result.Add ("requests", static_cast<Int32> (counts.listRequests + counts.fileRequests));
    result.Add ("listRequests", static_cast<Int32> (counts.listRequests));
    result.Add ("notModified", static_cast<Int32> (counts.notModified));
    result.Add ("fileRequests", static_cast<Int32> (counts.fileRequests));
    result.Add ("filesDownloaded", static_cast<Int32> (counts.filesDownloaded));
    result.Add ("bytes", static_cast<Int64> (counts.bytes));
    result.Add ("milliseconds", counts.milliseconds);
    result.Add ("allListed", counts.allListed);
    return result;
}

static GS::ObjectState RepositoryDownloadMeasurementResult (const TapirPalette::RepositoryDownloadMeasurement& measurement)
{
    GS::ObjectState result = RepositoryDownloadCountsResult (measurement.counts);
    result.Add ("writeMilliseconds", measurement.writeMilliseconds);
    result.Add ("archicadWaitedMilliseconds", measurement.archicadWaitedMilliseconds);
    return result;
}

// The properties of a RepositoryDownloadCountsResult, for the response schema.
static GS::UniString RepositoryDownloadCountsProperties ()
{
    return R"(
                    "repositories": {
                        "type": "integer",
                        "description": "The configured script repositories it went through."
                    },
                    "requests": {
                        "type": "integer",
                        "description": "Every request it sent to GitHub: listRequests and fileRequests."
                    },
                    "listRequests": {
                        "type": "integer",
                        "description": "Requests to GitHub's API, one listing of a folder each. Unauthenticated, GitHub allows 60 an hour."
                    },
                    "notModified": {
                        "type": "integer",
                        "description": "Of the listRequests, those GitHub answered 304 Not Modified: nothing changed below the folder since the last download."
                    },
                    "fileRequests": {
                        "type": "integer",
                        "description": "Downloads of a file."
                    },
                    "filesDownloaded": {
                        "type": "integer",
                        "description": "Of the fileRequests, those answered with the file."
                    },
                    "bytes": {
                        "type": "integer",
                        "description": "The size of every answer's body."
                    },
                    "milliseconds": {
                        "type": "number",
                        "description": "How long the requests took, from the first to the end of the last."
                    },
                    "allListed": {
                        "type": "boolean",
                        "description": "Every repository could be listed. When one could not (no network, a timeout, GitHub's limit of requests), its scripts stay as they were downloaded before."
                    })";
}

static const char* const RepositoryDownloadCountsRequired = R"("repositories", "requests", "listRequests", "notModified", "fileRequests", "filesDownloaded", "bytes", "milliseconds", "allListed")";

GetAddOnStartupStatisticsCommand::GetAddOnStartupStatisticsCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String GetAddOnStartupStatisticsCommand::GetName () const
{
    return "GetAddOnStartupStatistics";
}

GS::Optional<GS::UniString> GetAddOnStartupStatisticsCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "measureSchemaLoading": {
                "type": "boolean",
                "description": "Also measures how long Archicad takes to read the input schemas of every command, written as builds before the compact schemas gave them to Archicad and as the compact text it gets now. Takes a few seconds. Default: false."
            },
            "runs": {
                "type": "integer",
                "description": "How many times each measurement of measureSchemaLoading is repeated; the fastest run is returned. Default: 3.",
                "minimum": 1,
                "maximum": 10
            },
            "measureScriptDownload": {
                "type": "boolean",
                "description": "Also downloads the palette's script repositories twice, into a scratch folder that is deleted afterwards, and returns as scriptDownloadComparison what each sent and got and how long Archicad waited for it: as builds before #3390 downloaded them, on Archicad's main thread at every start and Reload, every file; and as builds since #3395 do at the next start, on a thread of their own, only what changed; then writes the built-in scripts out from the add-on as it does now, with no request. Needs GitHub and takes as long as the downloads; Archicad waits for the command. Default: false."
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> GetAddOnStartupStatisticsCommand::GetRawResponseSchema () const
{
    const GS::UniString countsProperties = RepositoryDownloadCountsProperties ();
    const GS::UniString countsRequired = RepositoryDownloadCountsRequired;
    return GS::UniString (R"({
        "type": "object",
        "properties": {
            "builtInScripts": {
                "type": "object",
                "description": "The built-in scripts (the configured repository ENZYME-APD/tapir-archicad-automation, builtin-scripts), which the add-on carries and writes out to the Tapir temporary folder when they are listed, instead of downloading them from GitHub. Absent while they have not been listed, or when they are not in Documents/Tapir/config.json.",
                "properties": {
                    "checks": {
                        "type": "integer",
                        "description": "How often they were listed since Archicad started (at every start, on Reload scripts and after a download)."
                    },
                    "packFound": {
                        "type": "boolean",
                        "description": "The add-on carries the scripts and they could be read."
                    },
                    "unpacked": {
                        "type": "boolean",
                        "description": "The last check wrote the files out: the first start, a Tapir update, or a temporary folder the system emptied. False: they were current, and only the add-on's id of them was compared with the one on disk."
                    },
                    "failed": {
                        "type": "boolean",
                        "description": "The last check could not write a file, or found no scripts in the add-on; the next listing tries again."
                    },
                    "files": {
                        "type": "integer",
                        "description": "The files the add-on carries; 0 when the last check wrote nothing."
                    },
                    "filesWritten": {
                        "type": "integer",
                        "description": "The files the last check wrote."
                    },
                    "milliseconds": {
                        "type": "number",
                        "description": "How long the last check took on Archicad's main thread. It sends no request."
                    }
                },
                "additionalProperties": false,
                "required": ["checks", "packFound", "unpacked", "failed", "files", "filesWritten", "milliseconds"]
            },
            "onlineChecks": {
                "type": "object",
                "description": "When Tapir goes online by itself: the onlineChecks setting of Documents/Tapir/config.json (also in the Tapir menu), what this start did, and when each check last succeeded (Documents/Tapir/online-checks.json).",
                "properties": {
                    "setting": {
                        "type": "string",
                        "enum": ["everyStart", "daily", "onRequest"],
                        "description": "everyStart: at every start. daily (the default, also for an unknown or missing value): at the first start of a day, when the last check is 20 hours old. onRequest: only when asked (Check for Updates, Reload scripts, the Script Manager)."
                    },
                    "updateCheckWentOnline": {
                        "type": "boolean",
                        "description": "This start looked up the latest release on GitHub."
                    },
                    "updateCheckShowsEarlierResult": {
                        "type": "boolean",
                        "description": "This start did not look it up and shows what the last lookup found."
                    },
                    "scriptDownloadWentOnline": {
                        "type": "boolean",
                        "description": "This start downloaded the script repositories a user added and the marketplace catalogue (when there is anything to download). The built-in scripts are never downloaded."
                    },
                    "lastUpdateCheck": {
                        "type": "number",
                        "description": "When the update check last succeeded in this Archicad version, in seconds since 1970; 0: never."
                    },
                    "lastScriptDownload": {
                        "type": "number",
                        "description": "When the script download last succeeded, in seconds since 1970; 0: never."
                    }
                },
                "additionalProperties": false,
                "required": ["setting", "updateCheckWentOnline", "updateCheckShowsEarlierResult", "scriptDownloadWentOnline", "lastUpdateCheck", "lastScriptDownload"]
            },
            "scriptDownload": {
                "type": "object",
                "description": "The palette's download of its script repositories from GitHub, which runs in the background at every start, when the palette is opened after one that failed, and on Reload scripts. The built-in scripts are not downloaded (builtInScripts): with no other repository and no marketplace script installed, nothing is.",
                "properties": {
                    "finished": {
                        "type": "integer",
                        "description": "How many downloads have finished since Archicad started."
                    },
                    "running": {
                        "type": "boolean",
                        "description": "A download runs now."
                    },
                    "last": {
                        "type": "object",
                        "description": "The last download that finished; absent while none has.",
                        "properties": {)") + countsProperties + R"(,
                            "hadEarlierDownload": {
                                "type": "boolean",
                                "description": "It started from what an earlier download left on disk, so it asked GitHub only for what changed since. False on the first start on this computer, after the temporary folder was emptied, or when the repositories were configured differently."
                            },
                            "filesWritten": {
                                "type": "integer",
                                "description": "The files it wrote to disk."
                            },
                            "archicadWaitedMilliseconds": {
                                "type": "number",
                                "description": "What Archicad waited for: the time the download took on Archicad's main thread, before its own thread started (reading what the last download left on disk) and while it wrote the files and marked the marketplace scripts with an update. The requests run on that thread, which Archicad does not wait for."
                            }
                        },
                        "additionalProperties": false,
                        "required": [)" + countsRequired + R"(, "hadEarlierDownload", "filesWritten", "archicadWaitedMilliseconds"]
                    }
                },
                "additionalProperties": false,
                "required": [
                    "finished",
                    "running"
                ]
            },
            "scriptDownloadComparison": {
                "type": "object",
                "description": "Only with measureScriptDownload. The configured script repositories downloaded twice now, on Archicad's main thread, into a scratch folder that is deleted afterwards, then the built-in scripts written out from the add-on as they are now.",
                "properties": {
                    "before3390": {
                        "type": "object",
                        "description": "As builds before #3390 downloaded them, at every start (in the add-on's Initialize) and on Reload scripts: on Archicad's main thread, every folder listed, then the repository's folder deleted and every file downloaded and written. Archicad waited for all of it.",
                        "properties": {)" + countsProperties + R"(,
                            "writeMilliseconds": {
                                "type": "number",
                                "description": "How long deleting the folder and writing the files took."
                            },
                            "archicadWaitedMilliseconds": {
                                "type": "number",
                                "description": "What Archicad waited for: the requests and the writing, milliseconds + writeMilliseconds."
                            }
                        },
                        "additionalProperties": false,
                        "required": [)" + countsRequired + R"(, "writeMilliseconds", "archicadWaitedMilliseconds"]
                    },
                    "after3395": {
                        "type": "object",
                        "description": "As builds since #3395 download them at the next start, or on Reload scripts, when nothing changed on GitHub since before3390: on the main thread, what the last download left is read and the files on disk checked; on a thread of its own, one listing asks whether anything changed (304 Not Modified when nothing did), and only changed folders are listed and changed files downloaded; then, on the main thread, the changed files and the record of the download are written. Archicad waits only for the two parts on the main thread.",
                        "properties": {)" + countsProperties + R"(,
                            "writeMilliseconds": {
                                "type": "number",
                                "description": "How long writing the changed files and the record of the download took, on the main thread."
                            },
                            "archicadWaitedMilliseconds": {
                                "type": "number",
                                "description": "What Archicad waited for: reading what the last download left and writeMilliseconds. The requests (milliseconds) run on their own thread and are not part of it."
                            }
                        },
                        "additionalProperties": false,
                        "required": [)" + countsRequired + R"(, "writeMilliseconds", "archicadWaitedMilliseconds"]
                    },
                    "builtInScripts": {
                        "type": "object",
                        "description": "Now: the built-in scripts are not downloaded. The add-on carries them and writes them out, on Archicad's main thread and with no request to GitHub, into an empty folder (the first start, and after each Tapir update), then again with nothing changed (every later start and Reload scripts), when only their id is compared with the one on disk.",
                        "properties": {
                            "packFound": {
                                "type": "boolean",
                                "description": "The add-on carries the scripts and they could be read."
                            },
                            "files": {
                                "type": "integer",
                                "description": "The files written out the first time."
                            },
                            "bytes": {
                                "type": "integer",
                                "description": "Their size."
                            },
                            "requests": {
                                "type": "integer",
                                "description": "Requests to GitHub: always 0."
                            },
                            "firstMilliseconds": {
                                "type": "number",
                                "description": "What Archicad waited for the first time: reading the scripts from the add-on and writing every file."
                            },
                            "laterMilliseconds": {
                                "type": "number",
                                "description": "What Archicad waits for at every later start and Reload scripts: comparing the id."
                            },
                            "laterWroteNothing": {
                                "type": "boolean",
                                "description": "The later check found the files current and wrote none."
                            }
                        },
                        "additionalProperties": false,
                        "required": ["packFound", "files", "bytes", "requests", "firstMilliseconds", "laterMilliseconds", "laterWroteNothing"]
                    }
                },
                "additionalProperties": false,
                "required": [
                    "before3390",
                    "after3395",
                    "builtInScripts"
                ]
            },
            "commandCount": {
                "type": "integer",
                "description": "The number of commands Tapir registered."
            },
            "initializeMilliseconds": {
                "type": "number",
                "description": "How long the add-on's Initialize took while Archicad started: the registration of the commands, the menus and the palette."
            },
            "commandRegistrationMilliseconds": {
                "type": "number",
                "description": "The part of initializeMilliseconds spent registering the commands, during which Archicad reads the schemas of each."
            },
            "schemaLoading": {
                "type": "object",
                "description": "Only with measureSchemaLoading. The input schemas of every command with the common definitions each uses, written for Archicad in two ways, and the time Archicad's JSON module takes to read them as schemas (JSON::SchemaDocument), measured now in this Archicad.",
                "properties": {
                    "runs": {
                        "type": "integer",
                        "description": "How many times each measurement was repeated; the times are the fastest run."
                    },
                    "schemas": {
                        "type": "integer",
                        "description": "The number of commands with an input schema."
                    },
                    "full": {
                        "type": "object",
                        "description": "The schemas as builds before the compact schemas gave them to Archicad: the text as declared, with the references rewritten.",
                        "properties": {
                            "bytes": {
                                "type": "integer",
                                "description": "The size of the schemas and their definitions, in UTF-8 bytes."
                            },
                            "preparationMilliseconds": {
                                "type": "number",
                                "description": "How long the add-on takes to write them for Archicad."
                            },
                            "loadMilliseconds": {
                                "type": "number",
                                "description": "How long Archicad's JSON module takes to read them as schemas."
                            },
                            "failed": {
                                "type": "integer",
                                "description": "The number of schemas it could not read."
                            }
                        },
                        "additionalProperties": false,
                        "required": [
                            "bytes",
                            "preparationMilliseconds",
                            "loadMilliseconds",
                            "failed"
                        ]
                    },
                    "compact": {
                        "type": "object",
                        "description": "The compact schemas Archicad gets now, without whitespace and annotations.",
                        "properties": {
                            "bytes": {
                                "type": "integer",
                                "description": "The size of the schemas and their definitions, in UTF-8 bytes."
                            },
                            "preparationMilliseconds": {
                                "type": "number",
                                "description": "How long the add-on takes to write them for Archicad."
                            },
                            "loadMilliseconds": {
                                "type": "number",
                                "description": "How long Archicad's JSON module takes to read them as schemas."
                            },
                            "failed": {
                                "type": "integer",
                                "description": "The number of schemas it could not read."
                            }
                        },
                        "additionalProperties": false,
                        "required": [
                            "bytes",
                            "preparationMilliseconds",
                            "loadMilliseconds",
                            "failed"
                        ]
                    }
                },
                "additionalProperties": false,
                "required": [
                    "runs",
                    "schemas",
                    "full",
                    "compact"
                ]
            }
        },
        "additionalProperties": false,
        "required": [
            "commandCount",
            "initializeMilliseconds",
            "commandRegistrationMilliseconds",
            "onlineChecks",
            "scriptDownload"
        ]
    })";
}

GS::ObjectState GetAddOnStartupStatisticsCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& /*processControl*/) const
{
    Int32 commandCount = 0;
    for (const CommandGroup& group : gCommandGroups) {
        commandCount += static_cast<Int32> (group.commands.size ());
    }

    GS::ObjectState response;
    response.Add ("commandCount", commandCount);
    response.Add ("initializeMilliseconds", ToMilliseconds (gInitializeTime));
    response.Add ("commandRegistrationMilliseconds", ToMilliseconds (gCommandRegistrationTime));

    TapirPalette::LastRepositoryDownload lastDownload;
    const bool hasLastDownload = TapirPalette::GetLastRepositoryDownload (lastDownload);
    GS::ObjectState scriptDownload;
    scriptDownload.Add ("finished", static_cast<Int32> (lastDownload.finished));
    scriptDownload.Add ("running", lastDownload.running);
    if (hasLastDownload) {
        GS::ObjectState last = RepositoryDownloadCountsResult (lastDownload.counts);
        last.Add ("hadEarlierDownload", lastDownload.hadEarlierDownload);
        last.Add ("filesWritten", static_cast<Int32> (lastDownload.filesWritten));
        last.Add ("archicadWaitedMilliseconds", lastDownload.archicadWaitedMilliseconds);
        scriptDownload.Add ("last", last);
    }
    response.Add ("scriptDownload", scriptDownload);

    const OnlineChecks::StartDecisions& atStart = OnlineChecks::AtStart ();
    GS::ObjectState onlineChecks;
    onlineChecks.Add ("setting", GS::UniString (OnlineChecksSettingName (OnlineChecks::Setting ())));
    onlineChecks.Add ("updateCheckWentOnline", atStart.updateCheckOnline);
    onlineChecks.Add ("updateCheckShowsEarlierResult", atStart.updateCheckUsedEarlierResult);
    onlineChecks.Add ("scriptDownloadWentOnline", atStart.scriptDownloadOnline);
    onlineChecks.Add ("lastUpdateCheck", OnlineChecks::LastSucceeded (OnlineChecks::Check::UpdateCheck));
    onlineChecks.Add ("lastScriptDownload", OnlineChecks::LastSucceeded (OnlineChecks::Check::ScriptDownload));
    response.Add ("onlineChecks", onlineChecks);

    TapirPalette::LastBuiltInScriptsUnpack builtInScripts;
    if (TapirPalette::GetLastBuiltInScriptsUnpack (builtInScripts)) {
        GS::ObjectState builtInResult;
        builtInResult.Add ("checks", static_cast<Int32> (builtInScripts.checks));
        builtInResult.Add ("packFound", builtInScripts.packFound);
        builtInResult.Add ("unpacked", builtInScripts.unpacked);
        builtInResult.Add ("failed", builtInScripts.failed);
        builtInResult.Add ("files", static_cast<Int32> (builtInScripts.files));
        builtInResult.Add ("filesWritten", static_cast<Int32> (builtInScripts.filesWritten));
        builtInResult.Add ("milliseconds", builtInScripts.milliseconds);
        response.Add ("builtInScripts", builtInResult);
    }

    bool measureScriptDownload = false;
    parameters.Get ("measureScriptDownload", measureScriptDownload);
    if (measureScriptDownload) {
        TapirPalette::RepositoryDownloadMeasurement before3390;
        TapirPalette::RepositoryDownloadMeasurement after3395;
        TapirPalette::BuiltInScriptsMeasurement builtIn;
        TapirPalette::MeasureRepositoryDownload (before3390, after3395, builtIn);
        GS::ObjectState comparison;
        comparison.Add ("before3390", RepositoryDownloadMeasurementResult (before3390));
        comparison.Add ("after3395", RepositoryDownloadMeasurementResult (after3395));
        GS::ObjectState builtInResult;
        builtInResult.Add ("packFound", builtIn.packFound);
        builtInResult.Add ("files", static_cast<Int32> (builtIn.files));
        builtInResult.Add ("bytes", static_cast<Int64> (builtIn.bytes));
        builtInResult.Add ("requests", static_cast<Int32> (0));
        builtInResult.Add ("firstMilliseconds", builtIn.firstMilliseconds);
        builtInResult.Add ("laterMilliseconds", builtIn.laterMilliseconds);
        builtInResult.Add ("laterWroteNothing", builtIn.laterWroteNothing);
        comparison.Add ("builtInScripts", builtInResult);
        response.Add ("scriptDownloadComparison", comparison);
    }

    bool measureSchemaLoading = false;
    parameters.Get ("measureSchemaLoading", measureSchemaLoading);
    if (!measureSchemaLoading) {
        return response;
    }
    Int32 runs = 3;
    parameters.Get ("runs", runs);

    // The same schemas CommandBase::GetSchemaDefinitions and ArchicadSchemaCommand::GetInputParametersSchema hand
    // Archicad, before they are written for it.
    std::vector<DeclaredSchema> declared;
    for (const CommandGroup& group : gCommandGroups) {
        for (const CommandInfo& command : group.commands) {
            const GS::Optional<GS::UniString> schema = command.command->GetInputParametersSchema ();
            if (!schema.HasValue ()) {
                continue;
            }
            DeclaredSchema item;
            item.schema = schema.Get ();
            if (command.command->GetSchemaDefinitions ().HasValue ()) {
                GS::Array<GS::UniString> schemas;
                schemas.Push (schema.Get ());
                item.definitions = GetCommonSchemaDefinitionsFor (schemas);
            }
            declared.push_back (item);
        }
    }

    SchemaVariant full;
    full.convert = ToArchicadSchemaReferences;
    SchemaVariant compact;
    compact.convert = ToArchicadSchema;
    // In turns, so that neither gets an advantage from what the other left in the caches.
    for (Int32 run = 0; run < runs; ++run) {
        PrepareSchemas (declared, full);
        PrepareSchemas (declared, compact);
        LoadSchemas (full);
        LoadSchemas (compact);
    }

    GS::ObjectState schemaLoading;
    schemaLoading.Add ("runs", runs);
    schemaLoading.Add ("schemas", static_cast<Int32> (declared.size ()));
    schemaLoading.Add ("full", SchemaVariantResult (full));
    schemaLoading.Add ("compact", SchemaVariantResult (compact));
    response.Add ("schemaLoading", schemaLoading);
    return response;
}

#if defined (WINDOWS)
namespace {

// What TestProgressWindow sees of the process window on Windows: a window of this Archicad process that is visible,
// found while the command counts. The command runs on Archicad's main thread, as a person's Cancel click would be
// handled there, so the window and its Cancel button are looked for and pressed from here.
struct VisibleWindows {
    DWORD               processId;
    std::vector<HWND>   windows;
};

static BOOL CALLBACK CollectVisibleWindow (HWND window, LPARAM data)
{
    VisibleWindows* collected = reinterpret_cast<VisibleWindows*> (data);
    DWORD processId = 0;
    GetWindowThreadProcessId (window, &processId);
    if (processId == collected->processId && IsWindowVisible (window)) {
        collected->windows.push_back (window);
    }
    return TRUE;
}

// The visible top-level windows of this process (owned pop-ups included).
static std::vector<HWND> VisibleTopLevelWindows ()
{
    VisibleWindows collected { GetCurrentProcessId (), {} };
    EnumWindows (CollectVisibleWindow, reinterpret_cast<LPARAM> (&collected));
    return collected.windows;
}

static GS::UniString WindowText (HWND window)
{
    wchar_t text[256] = {};
    GetWindowTextW (window, text, 255);
    return GS::UniString (reinterpret_cast<const GS::UniChar::Layout*> (text));
}

static GS::UniString WindowClass (HWND window)
{
    wchar_t name[128] = {};
    GetClassNameW (window, name, 127);
    return GS::UniString (reinterpret_cast<const GS::UniChar::Layout*> (name));
}

struct WindowWithText {
    GS::UniString   text;
    HWND            found;
};

static BOOL CALLBACK FindVisibleWindowWithText (HWND window, LPARAM data)
{
    WindowWithText* search = reinterpret_cast<WindowWithText*> (data);
    if (IsWindowVisible (window) && WindowText (window) == search->text) {
        search->found = window;
        return FALSE;
    }
    return TRUE;
}

// The visible controls of a window, every level down.
static BOOL CALLBACK CollectVisibleChild (HWND window, LPARAM data)
{
    if (IsWindowVisible (window)) {
        reinterpret_cast<std::vector<HWND>*> (data)->push_back (window);
    }
    return TRUE;
}

static std::vector<HWND> VisibleControls (HWND window)
{
    std::vector<HWND> controls;
    EnumChildWindows (window, CollectVisibleChild, reinterpret_cast<LPARAM> (&controls));
    return controls;
}

static bool IsButton (HWND control)
{
    GS::UniString className = WindowClass (control);
    className.SetToLowerCase ();
    return className.Contains ("button");
}

}
#endif

TestProgressWindowCommand::TestProgressWindowCommand () :
    CommandBase (CommonSchema::NotUsed)
{
}

GS::String TestProgressWindowCommand::GetName () const
{
    return "TestProgressWindow";
}

GS::Optional<GS::UniString> TestProgressWindowCommand::GetInputParametersSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "steps": {
                "type": "integer",
                "description": "How many steps to count in the process window. Default: 100.",
                "minimum": 1,
                "maximum": 10000
            },
            "stepMilliseconds": {
                "type": "integer",
                "description": "The pause after each step, in milliseconds, so that a person can see the window and press Cancel. Default: 50 (5 seconds for 100 steps).",
                "minimum": 0,
                "maximum": 1000
            },
            "pressCancelAfterSteps": {
                "type": "integer",
                "description": "After this many steps the command presses the Cancel button of the window it found itself, as a person's click would (Windows: a mouse button down and up posted to the button, which Archicad handles only if it processes the window's messages while the command runs), and counts on, to see whether the cancel reaches it. Without it nothing is pressed. On macOS nothing is pressed (cancelPress NotTried).",
                "minimum": 1,
                "maximum": 10000
            }
        },
        "additionalProperties": false
    })";
}

GS::Optional<GS::UniString> TestProgressWindowCommand::GetRawResponseSchema () const
{
    return R"({
        "type": "object",
        "properties": {
            "archicadProcessWindowAllowed": {
                "type": "boolean",
                "description": "Whether the command asked Archicad to show its own process window (IsProcessWindowVisible): false for TestProgressWindow, as for every other command, true for TestProgressWindowWithArchicadWindow."
            },
            "openError": {
                "type": "integer",
                "description": "What opening the process window (ACAPI_ProcessWindow_InitProcessWindow) returned: 0 when Archicad accepted it. Whether the window could be seen is windowCheck."
            },
            "phaseError": {
                "type": "integer",
                "description": "What starting its progress bar (ACAPI_ProcessWindow_SetNextProcessPhase) returned: 0 when Archicad accepted it; the open error when the window did not open."
            },
            "steps": {
                "type": "integer",
                "description": "The steps asked for."
            },
            "stepsCompleted": {
                "type": "integer",
                "description": "The steps counted before the end or the cancel."
            },
            "cancelledByProcessWindow": {
                "type": "boolean",
                "description": "ACAPI_ProcessWindow_IsProcessCanceled answered APIERR_CANCEL: the Cancel button of the window or Esc reached the command."
            },
            "cancelledByProcessControl": {
                "type": "boolean",
                "description": "The process control Archicad passes to the command (GS::ProcessControl::TestBreak) reported a break."
            },
            "elapsedMilliseconds": {
                "type": "integer",
                "description": "How long the count took."
            },
            "windowCheck": {
                "type": "string",
                "enum": ["Seen", "NotSeen", "NotChecked"],
                "description": "Whether a window of Archicad became visible while the command counted (looked for after every step): a top-level window that was not there before the process window was opened, or any window titled as the process window. Seen or NotSeen on Windows; NotChecked on macOS, where the command does not look. A visible window is one Windows shows; whether Archicad also drew its content only a person can tell."
            },
            "windowSeenAfterMilliseconds": {
                "type": "integer",
                "description": "When windowCheck is Seen: how long after the start of the command the window was first found."
            },
            "windowTitle": {
                "type": "string",
                "description": "When windowCheck is Seen: the title of the window found, to tell the add-on's process window from one Archicad shows itself."
            },
            "windowKind": {
                "type": "string",
                "enum": ["TopLevel", "Child"],
                "description": "When windowCheck is Seen: whether the window found is a top-level window, or a window inside another one, found by its title."
            },
            "windowControls": {
                "type": "array",
                "description": "When windowCheck is Seen: the visible controls of the window found, at most 20, each as its window class and text, e.g. 'Button: Cancel'.",
                "items": {
                    "type": "string"
                }
            },
            "cancelPress": {
                "type": "string",
                "enum": ["Reached", "NotReached", "NoWindow", "NoCancelButton", "NotTried"],
                "description": "What came of pressCancelAfterSteps. Reached: the Cancel button was pressed and the command saw a cancel (cancelledByProcessWindow or cancelledByProcessControl) before the end. NotReached: it was pressed, and the count still ran to the end. NoWindow: no window was seen by then. NoCancelButton: the window has no single button to press (windowControls lists what it has). NotTried: pressCancelAfterSteps was not given, the count ended first, or macOS."
            },
            "cancelButtonText": {
                "type": "string",
                "description": "The text of the button pressed."
            }
        },
        "additionalProperties": false,
        "required": [
            "archicadProcessWindowAllowed",
            "openError",
            "phaseError",
            "steps",
            "stepsCompleted",
            "cancelledByProcessWindow",
            "cancelledByProcessControl",
            "elapsedMilliseconds",
            "windowCheck",
            "cancelPress"
        ]
    })";
}

GS::ObjectState TestProgressWindowCommand::Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const
{
    Int32 steps = 100;
    parameters.Get ("steps", steps);
    Int32 stepMilliseconds = 50;
    parameters.Get ("stepMilliseconds", stepMilliseconds);
    Int32 pressCancelAfterSteps = 0;
    parameters.Get ("pressCancelAfterSteps", pressCancelAfterSteps);

    const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now ();
    const auto millisecondsSinceStart = [&start] () {
        return static_cast<Int32> (std::chrono::duration_cast<std::chrono::milliseconds> (std::chrono::steady_clock::now () - start).count ());
    };

    const GS::UniString title ("Tapir: progress window test (#2193)");
    GS::UniString windowCheck = "NotChecked";
    GS::UniString cancelPress = "NotTried";
    Int32 windowSeenAfterMilliseconds = -1;
    GS::UniString windowTitle;
    GS::UniString windowKind;
    GS::Array<GS::UniString> windowControls;
    GS::UniString cancelButtonText;
    bool cancelPressed = false;
#if defined (WINDOWS)
    windowCheck = "NotSeen";
    const std::vector<HWND> windowsBefore = VisibleTopLevelWindows ();
    HWND windowSeen = nullptr;
    // Looks for the window: a top-level window that was not there before, else any window titled as the process window.
    const auto lookForWindow = [&] () {
        if (windowSeen != nullptr) {
            return;
        }
        for (HWND window : VisibleTopLevelWindows ()) {
            if (std::find (windowsBefore.begin (), windowsBefore.end (), window) == windowsBefore.end ()) {
                windowSeen = window;
                windowKind = "TopLevel";
                break;
            }
        }
        if (windowSeen == nullptr) {
            for (HWND window : VisibleTopLevelWindows ()) {
                WindowWithText search { title, nullptr };
                EnumChildWindows (window, FindVisibleWindowWithText, reinterpret_cast<LPARAM> (&search));
                if (search.found != nullptr) {
                    windowSeen = search.found;
                    windowKind = "Child";
                    break;
                }
            }
        }
        if (windowSeen != nullptr) {
            windowCheck = "Seen";
            windowSeenAfterMilliseconds = millisecondsSinceStart ();
            windowTitle = WindowText (windowSeen);
            for (HWND control : VisibleControls (windowSeen)) {
                if (windowControls.GetSize () >= 20) {
                    break;
                }
                windowControls.Push (WindowClass (control) + ": " + WindowText (control));
            }
        }
    };
    // Presses the window's Cancel button as a click would: the button down and up posted to it, handled when Archicad
    // processes the window's messages. The button is the window's only one, or the one with the IDCANCEL id.
    const auto pressCancel = [&] () {
        if (windowSeen == nullptr) {
            cancelPress = "NoWindow";
            return;
        }
        std::vector<HWND> buttons;
        for (HWND control : VisibleControls (windowSeen)) {
            if (IsButton (control)) {
                buttons.push_back (control);
            }
        }
        HWND button = buttons.size () == 1 ? buttons[0] : nullptr;
        for (HWND candidate : buttons) {
            if (GetDlgCtrlID (candidate) == IDCANCEL) {
                button = candidate;
            }
        }
        if (button == nullptr) {
            cancelPress = "NoCancelButton";
            return;
        }
        cancelButtonText = WindowText (button);
        RECT rect = {};
        GetClientRect (button, &rect);
        const LPARAM middle = MAKELPARAM ((rect.right - rect.left) / 2, (rect.bottom - rect.top) / 2);
        PostMessageW (button, WM_LBUTTONDOWN, MK_LBUTTON, middle);
        PostMessageW (button, WM_LBUTTONUP, 0, middle);
        cancelPressed = true;
        cancelPress = "NotReached";
    };
#endif

    Int32 phaseCount = 1;
    API_ProcessControlTypeID controlType = API_MenuCommandDisabled;
    const GSErrCode openError = ACAPI_ProcessWindow_InitProcessWindow (&title, &phaseCount, &controlType);
    GSErrCode phaseError = openError;
    if (openError == NoError) {
        const GS::UniString subtitle = GS::UniString::Printf ("Counting to %d. Press Cancel or Esc to stop.", static_cast<int> (steps));
        Int32 maxValue = steps;
        // Archicad passes maxValue on to the progress bar only with showPercent (as in DownloadProcessWindow)
        bool showPercent = true;
        phaseError = ACAPI_ProcessWindow_SetNextProcessPhase (&subtitle, &maxValue, &showPercent);
    }

    Int32 stepsCompleted = 0;
    bool cancelledByProcessWindow = false;
    bool cancelledByProcessControl = false;
    while (stepsCompleted < steps) {
        if (stepMilliseconds > 0) {
            std::this_thread::sleep_for (std::chrono::milliseconds (stepMilliseconds));
        }
        ++stepsCompleted;
        if (openError == NoError) {
            Int32 value = stepsCompleted;
            ACAPI_ProcessWindow_SetProcessValue (&value);
        }
#if defined (WINDOWS)
        lookForWindow ();
        if (stepsCompleted == pressCancelAfterSteps) {
            pressCancel ();
        }
#endif
        cancelledByProcessWindow = ACAPI_ProcessWindow_IsProcessCanceled () == APIERR_CANCEL;
        cancelledByProcessControl = processControl.TestBreak ();
        if (cancelledByProcessWindow || cancelledByProcessControl) {
            break;
        }
    }
    if (cancelPressed && (cancelledByProcessWindow || cancelledByProcessControl)) {
        cancelPress = "Reached";
    }

    if (openError == NoError) {
        ACAPI_ProcessWindow_CloseProcessWindow ();
    }

    GS::ObjectState response;
    // Archicad 25 has no IsProcessWindowVisible: its own window is never asked for there
    bool archicadProcessWindowAllowed = false;
#ifdef ServerMainVers_2600
    archicadProcessWindowAllowed = ShowsArchicadProcessWindow ();
#endif
    response.Add ("archicadProcessWindowAllowed", archicadProcessWindowAllowed);
    response.Add ("openError", static_cast<Int32> (openError));
    response.Add ("phaseError", static_cast<Int32> (phaseError));
    response.Add ("steps", steps);
    response.Add ("stepsCompleted", stepsCompleted);
    response.Add ("cancelledByProcessWindow", cancelledByProcessWindow);
    response.Add ("cancelledByProcessControl", cancelledByProcessControl);
    response.Add ("elapsedMilliseconds", millisecondsSinceStart ());
    response.Add ("windowCheck", windowCheck);
    if (windowSeenAfterMilliseconds >= 0) {
        response.Add ("windowSeenAfterMilliseconds", windowSeenAfterMilliseconds);
        response.Add ("windowTitle", windowTitle);
        response.Add ("windowKind", windowKind);
        response.Add ("windowControls", windowControls);
    }
    response.Add ("cancelPress", cancelPress);
    if (!cancelButtonText.IsEmpty ()) {
        response.Add ("cancelButtonText", cancelButtonText);
    }
    return response;
}

GS::String TestProgressWindowWithArchicadWindowCommand::GetName () const
{
    return "TestProgressWindowWithArchicadWindow";
}

bool TestProgressWindowWithArchicadWindowCommand::ShowsArchicadProcessWindow () const
{
    return true;
}
