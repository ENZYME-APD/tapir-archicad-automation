using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of RecreateZones.
    public class RecreateZonesComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "RecreateZones";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "zones",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The automatic zone to recreate."),
                SchemaParameter.Field(
                    "makeManual",
                    "MakeManual",
                    SchemaKind.Boolean,
                    "Must be true: the new zone is a manual zone (isManual in GetDetailsOfElements) with the polygon " +
                        "the old zone has now (its polygonOutline, polygonArcs and holes), so it no longer follows its " +
                        "boundaries when the zones are updated. Archicad does not turn an automatic zone into a manual " +
                        "one through ACAPI_Element_Change (seen in Archicad 29). A zone that is manual already is " +
                        "refused, as there is nothing to change."),
                SchemaParameter.Field(
                    "allowOverlap",
                    "AllowOverlap",
                    SchemaKind.Boolean,
                    "Optional, defaults to false. As in CreateZones: a new zone that would overlap another zone of " +
                        "the same story (not the old zone, which is deleted first) fails with an error naming that zone, " +
                        "instead of risking Archicad's modal overlap warning, which blocks the API. Set it to true to " +
                        "create the zone anyway; the dialog may then appear.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "results",
                    "oldElementId",
                    "OldElementGuids",
                    SchemaKind.Guid,
                    "The old element, which was deleted."),
                SchemaParameter.ItemField(
                    "results",
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The new element."),
                SchemaParameter.ItemField(
                    "results",
                    "notCarriedOver",
                    "NotCarriedOver_JSON",
                    SchemaKind.Json,
                    "What was linked to the old element and could not be moved to the new one. Only the dimensions " +
                        "of the current database (the active window) are listed. As JSON."),
                SchemaParameter.ItemField(
                    "results",
                    "error",
                    "ErrorMessages",
                    SchemaKind.Error,
                    "Error message of each item (empty when it succeeded).")
            });

        public RecreateZonesComponent()
            : base(
                "RecreateZones",
                "Recreates automatic Zone elements as manual zones (makeManual), because Archicad does not turn " +
                "an automatic zone into a manual one through ACAPI_Element_Change (seen in Archicad 29). The new " +
                "manual zone has the polygon the old zone has now (with its arcs and holes, as " +
                "GetDetailsOfElements returns it), so it no longer follows its boundaries when the zones are " +
                "updated; it gets the old zone's category, name, number, stamp library part, stamp position and " +
                "stamp parameters, levels, contour, cover fill, surface and the rest of API_ZoneType, layer and " +
                "renovation status, and its Element ID, classifications, element categories and property values. " +
                "The old zone is deleted first, since a new zone with its polygon would overlap it; a new zone " +
                "that would overlap another zone of the story is refused, as CreateZones refuses it, unless " +
                "allowOverlap is true. Each zone is recreated in its own undo step, and when any step fails " +
                "nothing is changed for that zone. The new zone has a new GUID: the result maps the old GUID to " +
                "the new one and lists what could not be carried over (labels, dimensions of the current " +
                "database that measured the old zone, group).",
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
            Properties.Resources.RecreateZones;

        public override Guid ComponentGuid =>
            new Guid("d9ecc61c-fb7f-4838-a035-0c7afba19529");
    }
}
