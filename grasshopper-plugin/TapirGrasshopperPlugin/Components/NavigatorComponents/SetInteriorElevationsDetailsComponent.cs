using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.NavigatorComponents
{
    // Written by tools/new_gh_component.py from the schemas of SetInteriorElevationsDetails.
    public class SetInteriorElevationsDetailsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "SetInteriorElevationsDetails";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "interiorElevationsWithDetails",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The Interior Elevation element to change, as GetElementsByType or CreateInteriorElevations " +
                        "returns it."),
                SchemaParameter.Field(
                    "details",
                    "Details_JSON",
                    SchemaKind.Json,
                    "The settings of an Interior Elevation element and of its segments that " +
                        "SetInteriorElevationsDetails changes, with the keys of InteriorElevationDetails. Only the " +
                        "fields given are changed. As JSON.")
            },
            new[]
            {
                SchemaParameter.Value(
                    "executionResults",
                    "ErrorMessages",
                    SchemaKind.ErrorMessages,
                    "Error message of each item (empty when the operation succeeded on it).")
            });

        public SetInteriorElevationsDetailsComponent()
            : base(
                "SetInteriorElevationsDetails",
                "Sets settings of the given Interior Elevation elements: the stories they are shown on, the " +
                "common marker's visibility, pen, font and sizes, and for each segment, chosen by its index in " +
                "GetDetailsOfElements' segments, its name, reference ID and the segment settings of " +
                "SetSectionsAndElevationsDetails. The element keeps its GUID and its segments keep their " +
                "viewpoints. A bad segment entry changes nothing on that element, a change Archicad refuses " +
                "fails the item with the fields that were asked for, and a change Archicad does not keep (read " +
                "back after the change) fails the item with the fields it did not apply.",
                GroupNames.Navigator)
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
            Properties.Resources.SetInteriorElevationsDetails;

        public override Guid ComponentGuid =>
            new Guid("fbb438ac-ad1e-43f9-918a-643edb81b4cf");
    }
}
