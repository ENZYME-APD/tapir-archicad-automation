using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.PropertiesComponents
{
    // Written by tools/new_gh_component.py from the schemas of GetTypedPropertyValuesOfElements.
    public class GetTypedPropertyValuesOfElementsComponent : ArchicadAccessorComponent
    {
        public override string CommandName => "GetTypedPropertyValuesOfElements";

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
                    "properties",
                    "Properties_JSON",
                    SchemaKind.Json,
                    "A list of property identifiers, the same for every element, as JSON, e.g. " +
                        "[{\"propertyId\": {\"guid\": \"<property guid>\"}}]. GetAllProperties gives the property " +
                        "guids.")
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "propertyValuesForElements",
                    "propertyValues",
                    "PropertyValues_JSON",
                    SchemaKind.Json,
                    "One item per given property, in their order: the typed value, or an error for a property that " +
                        "was not found, could not be evaluated for the element or has no typed form. As JSON."),
                SchemaParameter.ItemField(
                    "propertyValuesForElements",
                    "error",
                    "ErrorMessages",
                    SchemaKind.Error,
                    "Error message of each item (empty when it succeeded).")
            });

        public GetTypedPropertyValuesOfElementsComponent()
            : base(
                "GetTypedPropertyValuesOfElements",
                "Returns the property values of the elements in JSON's own types instead of display text: " +
                "numbers, integers, booleans, strings, lists of them, and the chosen options of an option set as " +
                "their identifiers (a list for a multiple choice). Each value comes with its type (number, " +
                "length, area, volume, angle, integer, string, boolean, their lists, singleEnum, multiEnum), its " +
                "status (normal, userUndefined or notAvailable) and isDefault, in the PropertyValueDetails shape " +
                "of Graphisoft's API. Measured values are in SI units (meters, square meters, cubic meters, " +
                "radians) whatever the project's working units and language, and an option is named by its " +
                "nonLocalizedValue when it has one. A property that is not found, cannot be evaluated for the " +
                "element or has a Guid value gets an error item.",
                GroupNames.Properties)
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
            Properties.Resources.GetTypedPropertyValuesOfElements;

        public override Guid ComponentGuid =>
            new Guid("1d987ae9-a1cb-4453-9238-d4c9d45ed9a6");
    }
}
