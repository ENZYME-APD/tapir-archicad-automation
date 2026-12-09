#pragma once

#include "CommandBase.hpp"

// Version-independent wrappers of the library part creation calls, for a library part under creation.
GSErrCode NewLibPartSection (const API_LibPartSection* section);
GSErrCode WriteLibPartSection (Int32 nByte, GSConstPtr data);
GSErrCode EndLibPartSection ();
GSErrCode SetLibPartDetails (const API_LibPart* libPart, GSHandle paramHdl, const API_LibPartDetails* details);

// The error response when the resolved parent subtype (parentUnID) cannot be the parent of a
// new library part, before the part is created; used by CreateLibraryParts too.
GS::Optional<GS::ObjectState> CheckParentSubtypeCanBeInherited (const char* parentUnID);

// Reads the library part ACAPI_LibraryPart_Save has just saved, for its unique ID: by the index
// Save reported, else by its name (and file name, when given). Returns an error response when
// Archicad has not registered it as a loaded library part with a unique ID (#3920); savedPath
// names the file in that message. Used by CreateLibraryParts and CreateLibraryPartFromElements.
GS::Optional<GS::ObjectState> GetSavedLibraryPart (Int32                savedIndex,
                                                   const GS::UniString& name,
                                                   const GS::UniString& fileName,
                                                   const GS::UniString& savedPath,
                                                   API_LibPart&         savedLibPart);

class CreateLibraryPartFromElementsCommand : public CommandBase
{
public:
    CreateLibraryPartFromElementsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class InterpretGDLScript3DCommand : public CommandBase
{
public:
    InterpretGDLScript3DCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class GetGDLUserGlobalsCommand : public CommandBase
{
public:
    GetGDLUserGlobalsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};
