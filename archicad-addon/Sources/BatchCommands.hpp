#pragma once

#include "CommandBase.hpp"

// Runs several Tapir commands in one undo step (#1820): one Undo in Archicad takes all of them
// back, and when one of them fails, Archicad rolls back everything the batch did.
class ExecuteCommandsCommand : public CommandBase
{
public:
    ExecuteCommandsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};
