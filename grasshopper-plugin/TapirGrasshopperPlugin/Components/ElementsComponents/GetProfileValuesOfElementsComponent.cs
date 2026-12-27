using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of GetProfileValuesOfElements.
    public class GetProfileValuesOfElementsComponent : ArchicadAccessorComponent
    {
        public override string CommandName => "GetProfileValuesOfElements";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "elements",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The identifier of an element.")
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "profileValuesOfElements",
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The identifier of an element."),
                SchemaParameter.ItemField(
                    "profileValuesOfElements",
                    "profiles",
                    "Profiles_JSON",
                    SchemaKind.Json,
                    "One item per custom profile of the element: one for a Profile wall, one per Profile segment of " +
                        "a beam or column. Empty when the element uses no custom profile. As JSON."),
                SchemaParameter.ItemField(
                    "profileValuesOfElements",
                    "error",
                    "ErrorMessages",
                    SchemaKind.Error,
                    "Error message of each item (empty when it succeeded).")
            });

        public GetProfileValuesOfElementsComponent()
            : base(
                "GetProfileValuesOfElements",
                "Returns the custom profiles walls, beams and columns use, with the values the element gives " +
                "them: the width and height of the stretched profile and the value of each profile modifier, " +
                "measured on the stretched profile of the element, or on its original profile when Archicad " +
                "returns the stretched one without modifiers, or on the profile attribute when Archicad returns " +
                "no profile of a beam or column segment, or one without its profile attribute and modifiers (one " +
                "per Profile wall, one per Profile segment of a beam or column). Read only: the Archicad API has " +
                "no function that writes an element's modifier values or stretch.",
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
            Properties.Resources.GetProfileValuesOfElements;

        public override Guid ComponentGuid =>
            new Guid("c473795e-5b8a-42ad-9492-14cd69ad3fef");
    }
}
