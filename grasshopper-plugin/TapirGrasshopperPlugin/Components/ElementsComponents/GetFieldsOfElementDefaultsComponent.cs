using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of GetFieldsOfElementDefaults.
    public class GetFieldsOfElementDefaultsComponent : ArchicadAccessorComponent
    {
        public override string CommandName => "GetFieldsOfElementDefaults";

        private static readonly SchemaCommand Command = new SchemaCommand(
            null,
            new[]
            {
                SchemaParameter.Value(
                    "elementTypes",
                    "ElementTypes",
                    SchemaKind.Text,
                    "The element types whose tool defaults are read.",
                    list: true),
                SchemaParameter.Value(
                    "fields",
                    "Fields",
                    SchemaKind.Text,
                    "The paths of the fields to read (see GetElementFieldDefinitions), e.g. [\"thickness\", " +
                        "\"height\"]. Every field of the defaults is read when it is left out. A path the element type " +
                        "does not have is listed in missingFields.",
                    optional: true,
                    list: true)
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "fieldsOfElementDefaults",
                    "elementType",
                    "ElementTypes",
                    SchemaKind.Text,
                    "The type of an element."),
                SchemaParameter.ItemField(
                    "fieldsOfElementDefaults",
                    "structName",
                    "StructNames",
                    SchemaKind.Text,
                    "The C++ struct of the element type in the Archicad API."),
                SchemaParameter.ItemField(
                    "fieldsOfElementDefaults",
                    "fields",
                    "Fields_JSON",
                    SchemaKind.Json,
                    "The value of each field of the tool defaults, by its path. As JSON."),
                SchemaParameter.ItemField(
                    "fieldsOfElementDefaults",
                    "missingFields",
                    "MissingFields_JSON",
                    SchemaKind.Json,
                    "The asked paths this element type does not have. As JSON."),
                SchemaParameter.ItemField(
                    "fieldsOfElementDefaults",
                    "inactiveFields",
                    "InactiveFields_JSON",
                    SchemaKind.Json,
                    "The asked paths in a member of a union the defaults do not use (see variant in " +
                        "GetElementFieldDefinitions). Without the fields input, these are simply left out. As JSON."),
                SchemaParameter.ItemField(
                    "fieldsOfElementDefaults",
                    "error",
                    "ErrorMessages",
                    SchemaKind.Error,
                    "Error message of each item (empty when it succeeded).")
            });

        public GetFieldsOfElementDefaultsComponent()
            : base(
                "GetFieldsOfElementDefaults",
                "Reads fields of the tool defaults of element types, the settings new elements of the type get, " +
                "by their path in the element's struct in the Archicad API (see GetElementFieldDefinitions), " +
                "e.g. thickness of the wall defaults: every field, or only the given ones. Reaches the default " +
                "settings the other commands do not return. The list is generated from the Archicad 29 and 30 " +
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
            Properties.Resources.GetFieldsOfElementDefaults;

        public override Guid ComponentGuid =>
            new Guid("dcea72b5-434b-4eab-bae5-99cdc4aa345f");
    }
}
