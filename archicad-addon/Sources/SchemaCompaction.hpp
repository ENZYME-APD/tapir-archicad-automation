#pragma once

// Standard C++ only, no Archicad header: tools/tests/test_schema_compaction.py compiles this file on its own and
// checks it against every schema of the add-on.

#include <string>

// The schema text Archicad gets for a command, from the one the command declares (UTF-8 JSON in, UTF-8 JSON out):
// - without whitespace, and without the annotations that do not take part in validation: "description", "title"
//   and "$comment" with a string value and "examples" with an array value, except inside "const", "enum",
//   "default" and "examples", whose values are data;
// - with each "$ref": "#/<Name>" written as "#/definitions/<Name>": Archicad puts the definitions
//   GetSchemaDefinitions hands it under "definitions" of the schema it validates with, so a "#/<Name>" there
//   points nowhere and Archicad accepts any value for it.
// Archicad parses the schemas of every command while Tapir registers them in Initialize, so the descriptions,
// most of the text, cost every Archicad start. What a command accepts does not change.
// Returns false, leaving out as it was, when text is not JSON this can read.
bool CompactSchemaForArchicad (const std::string& text, std::string& out);
