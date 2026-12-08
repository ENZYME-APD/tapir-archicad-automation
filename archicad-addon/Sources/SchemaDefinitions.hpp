#pragma once

#include "UniString.hpp"
#include "Array.hpp"
#include "Optional.hpp"

const GS::UniString& GetCommonSchemaDefinitions ();

// The part of the common schema definitions the given schemas need: every definition they reference
// with "$ref": "#/<Name>", and every definition those reference, and so on. No value when they
// reference none. Whenever the references cannot be followed with certainty (a reference that is not
// in the file, one of another form, a schema that cannot be read), it gives the whole file, so a
// command never loses a definition it needs.
GS::Optional<GS::UniString> GetCommonSchemaDefinitionsFor (const GS::Array<GS::UniString>& schemas);

// The schema as Archicad gets it (see CompactSchemaForArchicad in SchemaCompaction.hpp): without whitespace and
// annotations, so that Archicad parses far less text while Tapir registers its commands, and with each
// "$ref": "#/<Name>" written as "#/definitions/<Name>", the way Archicad resolves it. The sources, the docs and
// GetCommands keep the schemas as they are. A schema that cannot be read only gets its references rewritten.
// Both write every character outside ASCII as a \uXXXX escape: Archicad's JSON module does not read a schema
// with such a character in it (#3832).
GS::UniString ToArchicadSchema (const GS::UniString& schema);

// The schema with each "$ref": "#/<Name>" written as "#/definitions/<Name>" in the text as it is, whitespace and
// annotations included: what Archicad got before ToArchicadSchema, ToArchicadSchema's fallback for a schema
// CompactSchemaForArchicad cannot read, and what GetAddOnStartupStatistics compares the compact text with.
GS::UniString ToArchicadSchemaReferences (const GS::UniString& schema);
