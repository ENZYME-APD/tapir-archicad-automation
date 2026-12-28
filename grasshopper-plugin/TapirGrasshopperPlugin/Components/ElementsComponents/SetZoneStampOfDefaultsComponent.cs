using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of SetZoneStampOfDefaults.
    public class SetZoneStampOfDefaultsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "SetZoneStampOfDefaults";

        private static readonly SchemaCommand Command = new SchemaCommand(
            null,
            new[]
            {
                SchemaParameter.Value(
                    "libraryPart",
                    "LibraryPart_JSON",
                    SchemaKind.Json,
                    "The new zone stamp of the Zone tool defaults, given by one of name, index or guid. It has to be " +
                        "a zone stamp library part in the loaded libraries. Do not combine with useStampOfCategory. As " +
                        "JSON.",
                    optional: true),
                SchemaParameter.Value(
                    "useStampOfCategory",
                    "UseStampOfCategory",
                    SchemaKind.Boolean,
                    "When true, the Zone tool defaults get the zone stamp of their Zone Category (the one given in " +
                        "categoryAttributeId, else the current one), as Archicad does when a category is picked in the " +
                        "Zone Settings. Fails when that stamp is not in the loaded libraries. Do not combine with " +
                        "libraryPart.",
                    optional: true),
                SchemaParameter.Value(
                    "categoryAttributeId",
                    "CategoryAttributeGuid",
                    SchemaKind.Guid,
                    "The new Zone Category of the Zone tool defaults. Without libraryPart or useStampOfCategory the " +
                        "zone stamp is kept.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.Value(
                    "executionResult",
                    "ExecutionResult_JSON",
                    SchemaKind.Json,
                    "The result of the execution. As JSON."),
                SchemaParameter.Value(
                    "stamp",
                    "Stamp_JSON",
                    SchemaKind.Json,
                    "The zone stamp of the Zone tool defaults, read back after the change. Present when the change " +
                        "succeeded. As JSON.")
            });

        public SetZoneStampOfDefaultsComponent()
            : base(
                "SetZoneStampOfDefaults",
                "Changes the zone stamp and/or the Zone Category of the Zone tool defaults. The zone stamp is " +
                "given by name, index or guid (libraryPart), or taken from the Zone Category " +
                "(useStampOfCategory); the defaults get the new stamp's own parameters. Returns the zone stamp " +
                "read back. Use it when CreateZones fails because the default zone stamp is missing (see " +
                "GetZoneStampOfDefaults); like a change in the Zone Settings dialog, it is saved with the " +
                "project.",
                GroupNames.ElementModification)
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
            Properties.Resources.SetZoneStampOfDefaults;

        public override Guid ComponentGuid =>
            new Guid("3eba2ece-a8c4-4134-a287-b091f9db95ba");
    }
}
