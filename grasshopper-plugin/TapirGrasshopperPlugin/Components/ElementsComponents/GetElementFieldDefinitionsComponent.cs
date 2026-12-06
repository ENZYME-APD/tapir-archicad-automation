using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of GetElementFieldDefinitions.
    public class GetElementFieldDefinitionsComponent : ArchicadAccessorComponent
    {
        public override string CommandName => "GetElementFieldDefinitions";

        private static readonly SchemaCommand Command = new SchemaCommand(
            null,
            new[]
            {
                SchemaParameter.Value(
                    "elementType",
                    "ElementType",
                    SchemaKind.Text,
                    "The element type whose fields are listed.")
            },
            new[]
            {
                SchemaParameter.Value(
                    "structName",
                    "StructName",
                    SchemaKind.Text,
                    "The C++ struct of the element type in the Archicad API, e.g. API_AngleDimensionType."),
                SchemaParameter.ItemField(
                    "fields",
                    "path",
                    "Paths",
                    SchemaKind.Text,
                    "The field's path in the struct, as in C++: e.g. note.noteFont, u.planeRoof.angle or " +
                        "defHandrailEnd[0].x."),
                SchemaParameter.ItemField(
                    "fields",
                    "type",
                    "Types",
                    SchemaKind.Text,
                    "The JSON type of the field's value: object for an OverriddenPen or OverriddenAttribute (see " +
                        "ElementFieldOptionalValue). One of: number, boolean, integer, string, object."),
                SchemaParameter.ItemField(
                    "fields",
                    "kind",
                    "Kinds",
                    SchemaKind.Text,
                    "The C++ kind of the field: an enum is a SignedInt, an AttributeIndex is the index of an " +
                        "attribute (pen tables excepted, pens are plain integers). OverriddenPen and OverriddenAttribute " +
                        "are the optional pens and attributes of the API (API_OverriddenPen, API_OverriddenAttribute, " +
                        "e.g. cutFillPen and refMat of a wall), read and written as an object with hasValue and value. A " +
                        "UniStringPointer is a GS::UniString* through which Archicad passes a text (e.g. " +
                        "note.contentUStr, the text of a dimension note): it is read and written as a string, the " +
                        "commands pointing it to a string of their own. One of: Real, Bool, SignedInt, UnsignedInt, " +
                        "CString, UString, AttributeIndex, Guid, OverriddenPen, OverriddenAttribute, UniStringPointer."),
                SchemaParameter.ItemField(
                    "fields",
                    "size",
                    "Sizes",
                    SchemaKind.Integer,
                    "The size of the field in bytes (for a string, the room in bytes including the closing zero; for " +
                        "a UniStringPointer, the size of the pointer)."),
                SchemaParameter.ItemField(
                    "fields",
                    "readOnly",
                    "ReadOnly",
                    SchemaKind.Boolean,
                    "True for the owners and counts that Archicad computes, and for the fields that choose the shape " +
                        "of an element (a roof's roofClass, a shell's shellClass, a label's labelClass, a stair " +
                        "structure's structType, also in the default structures of a stair such as " +
                        "structure[0][0].structType, a wall's type: changing one without the data of the other shape " +
                        "made Archicad 29 quit), and for the fields of placed elements Archicad refuses whatever their " +
                        "value: the library part (libInd) of Objects, Lamps, Windows, Doors, Skylights, Zones and symbol " +
                        "Labels, which ChangeLibraryPartOfElements changes, and the leader line fields of the notes of a " +
                        "Level Dimension (note1/note2 useLeaderLine, anchorAtTextEnd, begC, midC, endC). " +
                        "SetElementFields refuses them, giving readOnlyReason; SetFieldsOfElementDefaults refuses only " +
                        "the first group (owners, counts and shape selectors)."),
                SchemaParameter.ItemField(
                    "fields",
                    "readOnlyReason",
                    "ReadOnlyReasons",
                    SchemaKind.Text,
                    "Why the field is read-only; only given for a read-only field."),
                SchemaParameter.ItemField(
                    "fields",
                    "variant",
                    "Variants",
                    SchemaKind.Text,
                    "For a field in a union, the member it is in, e.g. u.revolvedShell, u.planeRoof or " +
                        "structure[0][1].data.monolith. Only the member the element uses holds values (a roof's " +
                        "roofClass, a shell's shellClass, a label's labelClass, a stair structure's structType, the " +
                        "structType of that default structure of a stair): GetElementFields leaves the others out and " +
                        "SetElementFields refuses them.")
            });

        public GetElementFieldDefinitionsComponent()
            : base(
                "GetElementFieldDefinitions",
                "Lists every field of an element type's struct in the Archicad API (e.g. API_AngleDimensionType) " +
                "that GetElementFields reads and SetElementFields writes (and GetFieldsOfElementDefaults and " +
                "SetFieldsOfElementDefaults in the tool defaults): its path, JSON type, C++ kind, size and " +
                "whether it is read-only, with the reason. The list is generated from the Archicad 29 and 30 " +
                "DevKit headers; other Archicad versions answer that it is not available.",
                GroupNames.ElementDetails)
        {
        }

        protected override void AddInputs() => Command.AddInputs(this);

        protected override void AddOutputs() => Command.AddOutputs(this);

        protected override void Solve(
            IGH_DataAccess da) =>
            Command.Solve(
                this,
                da,
                parameters => TryGetCadResponse(CommandName, parameters, ToAddOn, out var response)
                    ? response
                    : null);

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.GetElementFieldDefinitions;

        public override Guid ComponentGuid =>
            new Guid("d5abe3ed-b62b-4b3c-9ac0-29257197ba41");
    }
}
