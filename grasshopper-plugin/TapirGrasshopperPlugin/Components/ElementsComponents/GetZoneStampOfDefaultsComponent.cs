using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of GetZoneStampOfDefaults.
    public class GetZoneStampOfDefaultsComponent : ArchicadAccessorComponent
    {
        public override string CommandName => "GetZoneStampOfDefaults";

        private static readonly SchemaCommand Command = new SchemaCommand(
            null,
            null,
            new[]
            {
                SchemaParameter.Value(
                    "stamp",
                    "Stamp_JSON",
                    SchemaKind.Json,
                    "The zone stamp of the Zone tool defaults. As JSON."),
                SchemaParameter.Value(
                    "category",
                    "Category_JSON",
                    SchemaKind.Json,
                    "The Zone Category of the Zone tool defaults. Absent when the defaults refer to no existing Zone " +
                        "Category. As JSON.")
            });

        public GetZoneStampOfDefaultsComponent()
            : base(
                "GetZoneStampOfDefaults",
                "Returns the zone stamp of the Zone tool defaults, which every new Zone starts from: its library " +
                "part index, name and main guid, and whether it is missing from the loaded libraries, together " +
                "with the Zone Category of the defaults and that category's own zone stamp. A project from a " +
                "template of an older Archicad can carry a default zone stamp that is not loaded; Archicad then " +
                "refuses every CreateZones call, which SetZoneStampOfDefaults fixes.",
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
            Properties.Resources.GetZoneStampOfDefaults;

        public override Guid ComponentGuid =>
            new Guid("b7fd7440-4ce2-4a47-b83c-c0970d41e188");
    }
}
