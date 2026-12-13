#pragma once

#include "CommandBase.hpp"

// Archicad's own menu commands (Undo, Redo, Close and the others in its command table), listed and
// run by their command id, the way a click on the menu item runs them.

class GetAppCommandsCommand : public CommandBase
{
public:
    GetAppCommandsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ExecuteAppCommandCommand : public CommandBase
{
public:
    ExecuteAppCommandCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};
