#pragma once

#include "MigrationHelper.hpp"
#include "CommandBase.hpp"

#include "UniString.hpp"
#include "Location.hpp"

#include <chrono>
#include <vector>
#include <string>

// A registered command, for GetCommands and GenerateDocumentation. Its schemas are read from the command only
// when GenerateDocumentation runs, not copied for every command while Archicad starts.
class CommandInfo
{
public:
    CommandInfo (const GS::UniString& name, const GS::UniString& description, const GS::UniString& version, const CommandBase& command);

    GS::UniString name;
    GS::UniString description;
    GS::UniString version;
    // Owned by Archicad once installed (InstallArchicadSchemaCommand), which keeps it while the add-on is loaded
    const CommandBase* command;
};

class CommandGroup
{
public:
    CommandGroup (const GS::UniString& name);

    GS::UniString name;
    std::vector<CommandInfo> commands;
};

class GenerateDocumentationCommand : public CommandBase
{
public:
    GenerateDocumentationCommand ();

    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class GetCommandsCommand : public CommandBase
{
public:
    GetCommandsCommand ();

    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class GetAddOnStartupStatisticsCommand : public CommandBase
{
public:
    GetAddOnStartupStatisticsCommand ();

    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

// Counts for a few seconds with CommandProgress, so that a tester sees whether the Tapir Palette shows the ring
// while a command keeps Archicad's main thread, and whether Esc and the Stop button stop it (#2193).
class TestProgressRingCommand : public CommandBase
{
public:
    TestProgressRingCommand ();

    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

void AddCommandGroup (const CommandGroup& commandGroup);

// The registered command of this name (ExecuteCommands runs commands through it, #1820), or nullptr.
const CommandBase* FindRegisteredCommand (const GS::UniString& name);

// Measured while Archicad loads the add-on, for GetAddOnStartupStatistics: the time each command's registration
// took (Archicad reads its schemas then) and the time Initialize took as a whole.
void AddCommandRegistrationTime (std::chrono::steady_clock::duration duration);
void SetInitializeTime (std::chrono::steady_clock::duration duration);
