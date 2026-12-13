using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of GetElementFields.
    public class GetElementFieldsComponent : ArchicadAccessorComponent
    {
        public override string CommandName => "GetElementFields";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "elements",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The identifier of an element."),
                SchemaParameter.Value(
                    "fields",
                    "Fields",
                    SchemaKind.Text,
                    "The paths of the fields to read (see GetElementFieldDefinitions), e.g. [\"note.noteFont\", " +
                        "\"note.frame\"]. Every field of the element is read when it is left out. A path the element " +
                        "type does not have is listed in the element's missingFields.",
                    optional: true,
                    list: true)
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "elementFields",
                    "elementType",
                    "ElementTypes",
                    SchemaKind.Text,
                    "The type of an element."),
                SchemaParameter.ItemField(
                    "elementFields",
                    "structName",
                    "StructNames",
                    SchemaKind.Text,
                    "The C++ struct of the element in the Archicad API."),
                SchemaParameter.ItemField(
                    "elementFields",
                    "fields",
                    "Fields_JSON",
                    SchemaKind.Json,
                    "The value of each field, by its path. As JSON."),
                SchemaParameter.ItemField(
                    "elementFields",
                    "missingFields",
                    "MissingFields_JSON",
                    SchemaKind.Json,
                    "The asked paths this element type does not have. As JSON."),
                SchemaParameter.ItemField(
                    "elementFields",
                    "inactiveFields",
                    "InactiveFields_JSON",
                    SchemaKind.Json,
                    "The asked paths in a member of a union this element does not use (see variant in " +
                        "GetElementFieldDefinitions), e.g. u.revolvedShell fields of an extruded shell: their bytes hold " +
                        "another member's values, so they are not read. Without the fields input, these are simply left " +
                        "out. As JSON."),
                SchemaParameter.ItemField(
                    "elementFields",
                    "error",
                    "ErrorMessages",
                    SchemaKind.Error,
                    "Error message of each item (empty when it succeeded).")
            });

        public GetElementFieldsComponent()
            : base(
                "GetElementFields",
                "Reads fields of elements by their path in the element's struct in the Archicad API (e.g. " +
                "note.noteFont of an angle dimension, u.planeRoof.angle of a roof): every field, or only the " +
                "given ones. Reaches the settings the other commands do not return.",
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
            Properties.Resources.GetElementFields;

        public override Guid ComponentGuid =>
            new Guid("c133369f-e7ab-4183-b614-2b7efcafcc12");
    }
}
