#pragma once

#include "CommandBase.hpp"

// Makes a Drawing clipped by the polygon coords (without a repeated first point): sets isCutWithFrame
// and poly of drawing and the coords and pends of memo, which the caller frees. False without memory.
bool FillDrawingClipPolygon (API_DrawingType& drawing, API_ElementMemo& memo, const GS::Array<API_Coord>& coords);

// Sets the anchor of a placed Drawing. ACAPI_Element_Change resets anchorPoint to BottomLeft when it
// is changed with useOwnOrigoAsAnchor false (confirmed by Graphisoft support), so anchorPoint is
// written with useOwnOrigoAsAnchor true, and that is set back to false, when asked, by a change of
// its own. Call it inside an undo step, and KeepDrawingAnchor after that step.
GSErrCode SetDrawingAnchor (const API_Guid& guid, API_AnchorID anchorPoint, bool useOwnOrigoAsAnchor);
// Reads the anchor back after the undo step of SetDrawingAnchor. On a clipped Drawing Archicad 29
// reset it to BottomLeft when both changes were in one undo step, and kept it when each had its own
// (#2970), so an anchor that was dropped is set again that way, with pos as it was. Returns
// APIERR_REFUSEDPAR when the Drawing still does not have it, and inside a batch, whose one undo
// step leaves no room for others. Call it outside an undo step.
GSErrCode KeepDrawingAnchor (const API_Guid& guid, API_AnchorID anchorPoint, bool useOwnOrigoAsAnchor);

class CreateDetailsCommand : public CommandBase
{
public:
    CreateDetailsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateWorksheetsCommand : public CommandBase
{
public:
    CreateWorksheetsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class Create3DDocumentsCommand : public CommandBase
{
public:
    Create3DDocumentsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateLayoutCommand : public CommandBase
{
public:
    CreateLayoutCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateMasterLayoutsCommand : public CommandBase
{
public:
    CreateMasterLayoutsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateLayoutSubsetCommand : public CommandBase
{
public:
    CreateLayoutSubsetCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class GetLayoutSubsetSettingsCommand : public CommandBase
{
public:
    GetLayoutSubsetSettingsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ChangeLayoutSubsetSettingsCommand : public CommandBase
{
public:
    ChangeLayoutSubsetSettingsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class CreateDrawingsCommand : public CommandBase
{
public:
    CreateDrawingsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class ChangeDrawingLinkCommand : public CommandBase
{
public:
    ChangeDrawingLinkCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class GetLayoutSettingsCommand : public CommandBase
{
public:
    GetLayoutSettingsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class SetLayoutSettingsCommand : public CommandBase
{
public:
    SetLayoutSettingsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class GetLayoutCustomSchemeCommand : public CommandBase
{
public:
    GetLayoutCustomSchemeCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class GetDrawingNumberingGridLinesCommand : public CommandBase
{
public:
    GetDrawingNumberingGridLinesCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};
