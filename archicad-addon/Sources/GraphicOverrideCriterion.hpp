#pragma once

#include "CommandBase.hpp"

#ifdef ServerMainVers_2700

// Builds the criterion XML of a graphic override rule from the structured "criterion" object
// (schema: GraphicOverrideCriterion). Returns false with outError set on an invalid criterion.
bool GraphicOverrideCriterionToXML (const GS::ObjectState& criterionOS, GS::UniString& outXML, GS::UniString& outError);

// Reads the criterion XML of a graphic override rule back into the structured "criterion" object
// that GraphicOverrideCriterionToXML takes. A condition it does not decode comes back as a raw
// {"criterionXML": "..."} leaf, which GraphicOverrideCriterionToXML writes back unchanged. Returns
// false when the XML is not in the format Archicad keeps rules in.
bool GraphicOverrideCriterionFromXML (const GS::UniString& criterionXML, GS::ObjectState& outCriterion);

// Rewrites, in the criterion XML of a graphic override rule, every condition value that is the index fromIndex of
// an attribute of attributeType to toIndex: the conditions on built-in properties that store an attribute's index
// (Layer, Zone Category, Building Material, Surface, Fill, Line Type, ...). ReindexLayers and ReindexAttributes
// use it, since Archicad does not follow an attribute that moves to another index. Returns the number of values
// rewritten.
Int32 RewriteCriterionAttributeIndex (GS::UniString& criterionXML, API_AttrTypeID attributeType, Int32 fromIndex, Int32 toIndex);

#endif
