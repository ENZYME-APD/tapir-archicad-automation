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

// The check #2193 waits for: whether a process window that the add-on opens from inside a JSON command appears in
// Archicad, and whether its Cancel button (or Esc) reaches the command. Counts to a number of steps with a pause
// between them in a process window, and reports what it saw. TestProgressWindowWithArchicadWindow does the same
// with Archicad's own process window allowed (IsProcessWindowVisible true), which every other command hides.
class TestProgressWindowCommand : public CommandBase
{
public:
    TestProgressWindowCommand ();

    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class TestProgressWindowWithArchicadWindowCommand : public TestProgressWindowCommand
{
public:
    virtual GS::String GetName () const override;

protected:
    virtual bool ShowsArchicadProcessWindow () const override;
};

void AddCommandGroup (const CommandGroup& commandGroup);

// The registered command of this name (ExecuteCommands runs commands through it, #1820), or nullptr.
const CommandBase* FindRegisteredCommand (const GS::UniString& name);

// Measured while Archicad loads the add-on, for GetAddOnStartupStatistics: the time each command's registration
// took (Archicad reads its schemas then) and the time Initialize took as a whole.
void AddCommandRegistrationTime (std::chrono::steady_clock::duration duration);
void SetInitializeTime (std::chrono::steady_clock::duration duration);
