#pragma once

#include "CommandBase.hpp"

// Whether the project has the attribute of this type and index.
bool AttributeIndexExists (API_AttrTypeID attributeType, Int32 index);

// Archicad refuses a new element with an error code alone, e.g. APIERR_BADINDEX ("the passed index is
// out of range") for nearly every element type in a project whose tool defaults name an attribute or a
// library part the project does not hold (#3727). Called after a refused create, this names each index
// of the refused element the project lacks, with the field it is in and whether it came from the tool
// defaults (or the favorite the item named) or from the request:
// - the layer of the header;
// - from Archicad 29, every attribute index of the element's struct the element field table lists
//   (line types, fills, building materials, surfaces, composites, profiles, zone categories, pen
//   tables); a composite, building material or profile only when the structure type uses it, and
//   nothing inside a union;
// - the library part (libInd) of an object, a lamp, a window, a door, a skylight and a symbol label,
//   of the marker sub-element given, and the frames, panels, junction and accessory of a curtain wall
//   with the frame and panel classes of its memo.
// Pens are not checked: every project has pens 1 to 255. Each part of the text starts with a space.
// When nothing is missing, it says so for APIERR_BADINDEX and is empty for any other error.
GS::UniString GetMissingIndicesOfNewElement (GSErrCode err,
                                             const API_Element& element,
                                             const API_ElementMemo* memo,
                                             const API_SubElement* marker,
                                             const GS::ObjectState* item);
