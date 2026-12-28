#pragma once

#include "CommandBase.hpp"

// The unique ID of the built-in Wall End subtype, the ancestor of every wall end library part.
GS::UniString GetWallEndSubtypeUnID ();

#ifdef ServerMainVers_2800
// Declared in GDLParamInterface.hpp, included only where the parameters are used, as the
// order of the GDL headers and ACAPinc.h matters (see ExtendedElementCommands.cpp).
namespace GDL { class Parameters; }
#endif

// The marker a new window, door or skylight (only the type of `opening` counts) is created with to get
// the marker library part with this name: the tool's marker settings with the library part's own default
// parameters. On an error `errMessage` says why. `marker.memo` is the caller's to dispose.
GSErrCode PrepareNewMarkerWithLibraryPart (const API_Element& opening, const GS::UniString& libName, API_SubElement& marker, GS::UniString& errMessage);

// Changes the marker of an opening (or a Change Marker) to `marker` and nothing else of the element;
// the marker of a skylight is changed itself, as ACAPI_Element_ChangeExt refuses a skylight.
GSErrCode ChangeMarkerOfElement (API_Element& element, API_ElementMemo& memo, API_SubElement& marker);

class GetGDLParametersOfElementsCommand : public CommandBase
{
public:
    GetGDLParametersOfElementsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class SetGDLParametersOfElementsCommand : public CommandBase
{
public:
    SetGDLParametersOfElementsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;

    // A whole array value given for a parameter. Also holds a simple value given (dim1 = dim2 = 0,
    // one item), to check after the change that the element kept the given value
    // (CheckWrittenParametersKept in the .cpp, #2396).
    struct ArrayParameterChange {
        GS::String name;
        API_AddParID typeID = APIParT_Integer;
        Int32 dim1 = 0;
        Int32 dim2 = 0;
        GS::Array<double> numberValues;
        GS::Array<GS::UniString> stringValues;
    };

    // Reads the given list of a parameter of this type; false when it is not one.
    static bool ParseArrayParameterValue (
        const GS::ObjectState& parameter,
        API_AddParID typeID,
        ArrayParameterChange& change);

private:
    static GSErrCode SetOneGDLParameter (
        const GS::ObjectState& parameter,
        const API_Guid& elemGuid,
        API_ElemTypeID elemTypeId,
        const API_GetParamsType& getParams,
        const GS::HashTable<GS::String, API_AddParID>& gdlParametersTypeDictionary,
        const GS::HashTable<short, GS::String>& gdlParametersIndexNameDictionary,
        const GS::Optional<double>& xRatioPerA,
        const GS::Optional<double>& yRatioPerB,
        GS::Array<ArrayParameterChange>& pendingArrayChanges,
        GS::Array<ArrayParameterChange>& givenValues,
        GS::UniString& errMessage);

    static GSErrCode ApplyArrayParameterChanges (
        API_GetParamsType& getParams,
        const GS::Array<ArrayParameterChange>& changes,
        const API_Guid& elemGuid,
        GS::UniString& errMessage);
};

// The marker (the stamp drawn next to a window or a door on the floor plan) is a Main
// Marker sub-element with a library part and GDL parameters of its own, separate from
// the opening's. Get/SetGDLParametersOfElements reach the opening only, so these two
// commands read and write the marker's parameters. The marker head of a Change Marker
// (revision cloud) is such a marker object too, and these commands reach it as well (#2930).
class GetMarkerParametersOfElementsCommand : public CommandBase
{
public:
    GetMarkerParametersOfElementsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

// Adds "libPart" (when the library part can be read) and "parameters" to `os` from a GDL
// parameter list held in a memo, without a parameter interface: how
// GetMarkerParametersOfElements reports a marker and GetFavoriteSettings a Favorite.
void AddLibPartAndGDLParameters (GS::ObjectState& os, Int32 libInd, API_AddParType** params);

// The type name these commands report for a parameter ("Integer", "Length", ...).
GS::UniString GetParameterTypeName (const API_AddParType& param);

// Writes the "value" given in `parameter`, in the format AddLibPartAndGDLParameters reports it, into a
// parameter of a list held without a parameter interface: a simple value or a whole array of the
// same size. Returns false, with the reason in `problem` and the parameter unchanged, when it does not fit.
bool SetStoredParameterValue (API_AddParType& param, const GS::ObjectState& parameter, GS::UniString& problem);

// Whether two parameters have the same type, shape and value. Separators, titles and dictionaries,
// which have no value to write, count as the same.
bool IsSameParameterValue (const API_AddParType& param1, const API_AddParType& param2);

class SetMarkerParametersOfElementsCommand : public CommandBase
{
public:
    SetMarkerParametersOfElementsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class GetStairSymbolParametersOfDefaultsCommand : public CommandBase
{
public:
    GetStairSymbolParametersOfDefaultsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class SetStairSymbolParametersOfDefaultsCommand : public CommandBase
{
public:
    SetStairSymbolParametersOfDefaultsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

// The default GDL parameters of a library part, read from the part itself, so they can be
// inspected (array dimensions included) before the part is placed.
class GetGDLParametersOfLibraryPartsCommand : public CommandBase
{
public:
    GetGDLParametersOfLibraryPartsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

// Switches placed library part based elements (e.g. ones whose library part is missing) to
// another library part, keeping the elements themselves.
class ChangeLibraryPartOfElementsCommand : public CommandBase
{
public:
    ChangeLibraryPartOfElementsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

// The zone stamp (library part) and the zone category of the Zone tool defaults, which every new
// Zone starts from: whether the stamp is in the loaded libraries, and the category's own stamp.
class GetZoneStampOfDefaultsCommand : public CommandBase
{
public:
    GetZoneStampOfDefaultsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

// Changes the zone stamp and/or the zone category of the Zone tool defaults, e.g. when the
// template's default stamp is missing from the loaded libraries and CreateZones fails (#2780).
class SetZoneStampOfDefaultsCommand : public CommandBase
{
public:
    SetZoneStampOfDefaultsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

// The parameters of a curtain wall frame, panel, junction or accessory as Archicad calculated
// them for its place in the curtain wall (ACAPI_CurtainWall_GetCWSubElemParams), which
// GetGDLParametersOfElements, reading the parameters the sub-element was set up with, does not give.
class GetCalculatedParametersOfCurtainWallSubElementsCommand : public CommandBase
{
public:
    GetCalculatedParametersOfCurtainWallSubElementsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class GetHotspotsOfElementsCommand : public CommandBase
{
public:
    GetHotspotsOfElementsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

// Replaces the library part of the marker itself (which stamp is drawn), where
// SetMarkerParametersOfElements only changes values within the one already assigned.
class SetMarkerLibraryPartOfElementsCommand : public CommandBase
{
public:
    SetMarkerLibraryPartOfElementsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

class RunParameterScriptOfElementsCommand : public CommandBase
{
public:
    RunParameterScriptOfElementsCommand ();
    virtual GS::String GetName () const override;
    virtual GS::Optional<GS::UniString> GetInputParametersSchema () const override;
    virtual GS::Optional<GS::UniString> GetRawResponseSchema () const override;
    virtual GS::ObjectState Execute (const GS::ObjectState& parameters, GS::ProcessControl& processControl) const override;
};

// The JSON schemas of a parameter list GDLParametersToObjectStates gives and of the changes
// SetGDLParametersFromObjectStates takes.
extern const char* const GDLParameterValuesSchema;
extern const char* const SetGDLParameterValuesSchema;

#ifdef ServerMainVers_2800
// The parameters of a GDL::Parameters list (such as an opening symbol's), in the format
// GetGDLParametersOfElements gives them: name, type, value and, for an array, dimension1 and
// dimension2. Separators, titles and dictionaries have no value read this way, so they are
// left out.
GS::Array<GS::ObjectState> GDLParametersToObjectStates (const GDL::Parameters& gdlParameters);

// Changes the parameters named in `parameters`, given in the format SetGDLParametersOfElements
// takes (name, value, index1, index2), in `gdlParameters`. Returns the error of the first one
// that cannot be set, with the ones before it already changed, so the caller works on a copy
// and only writes it back when this succeeds.
GSErrCode SetGDLParametersFromObjectStates (GDL::Parameters& gdlParameters, const GS::Array<GS::ObjectState>& parameters, GS::UniString& errMessage);
#endif
