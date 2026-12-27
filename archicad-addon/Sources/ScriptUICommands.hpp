#pragma once

#include "CommandBase.hpp"

class ShowScriptUICommand : public CommandBase
{
public:
    ShowScriptUICommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
    virtual bool ShowsSpinner () const override { return false; }
};

class GetScriptUIResultCommand : public CommandBase
{
public:
    GetScriptUIResultCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
    virtual bool ShowsSpinner () const override { return false; }
};

class ShowScriptProgressCommand : public CommandBase
{
public:
    ShowScriptProgressCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
    virtual bool ShowsSpinner () const override { return false; }
};
