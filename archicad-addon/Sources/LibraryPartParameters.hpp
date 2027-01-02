#pragma once

#include "CommandBase.hpp"

// GDL parameter and library part helpers shared by the commands that place library parts
// (CreateObjects, CreateLamps, CreateWindows, CreateDoors, CreateLabels, CreateGridElements). Free of version guards: CreateObjects
// builds for every supported Archicad, the grid commands only from Archicad 26.

bool IsNumericParam (API_AddParID t);

// GDL parameter names are matched without case, as GDL does: a part's own list may spell
// ZZYZX as zzyzx (Bed Double 01 does), while a tool's list spells it ZZYZX.

// The parameter of that name that holds a single number, or nullptr.
API_AddParType* FindParameter (API_AddParType** params, const char* name);
bool GetNumericParameter (API_AddParType** params, const char* name, double& value);
bool SetNumericParameter (API_AddParType** params, const char* name, double value);

// Some standard library window parts (the Hungarian "ablak" family, and the default window of
// the German library, #4638) are dual-use GDL parts that both the Window tool and the Corner
// Window tool place. For those, the element's header reports the corner window variation
// (APIVarId_CornerWindow, "CRWD") even when it was placed as an ordinary window. Their own
// AC_CW_Function parameter stays 0 while the part does not act as a corner window: then this
// is true. False for a part without the parameter.
bool IsDualUseWindowNotActingAsCornerWindow (API_AddParType** params);

// The library part's own A and B; a and b stay as they are when it has none to divide by.
GSErrCode GetLibraryPartOwnSize (Int32 libInd, double& a, double& b);

// Sets one GDL parameter by name. Returns false (and a warning) when the name is unknown
// or the value has the wrong JSON type for the parameter.
bool ApplyParameter (API_AddParType** params, const GS::ObjectState& p, GS::Array<GS::UniString>& warnings);

// Sets every given parameter (the items of "parameters") and returns what is wrong when one of them
// cannot be set: a creation command fails the item then, as its response has no room for warnings.
GS::Optional<GS::UniString> ApplyGivenParameters (API_AddParType** params, const GS::Array<GS::ObjectState>& given);

// True when A or B, the size of the library part, is among the given parameters.
bool HasSizeParameter (const GS::Array<GS::ObjectState>& given);

// The names of the given parameters whose value the new element does not hold, read back from its
// memo; empty when it holds them all.
GS::UniString GetGivenParametersNotKept (const API_Guid& elemGuid, const GS::Array<GS::ObjectState>& given);

// Replaces memo.params with the default parameters of the library part element.object.libInd
// names, and sizes the element by the part's own A and B, as the Object Settings dialog does
// when another part is picked.
GSErrCode LoadLibraryPartDefaults (API_Element& element, API_ElementMemo& memo);
