using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of RecreateSkylights.
    public class RecreateSkylightsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "RecreateSkylights";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "skylights",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The skylight to recreate."),
                SchemaParameter.Field(
                    "ownerId",
                    "OwnerGuids",
                    SchemaKind.Guid,
                    "The roof (single- or multi-plane) or shell to place the new skylight in, as CreateSkylights " +
                        "takes it. It may also be the skylight's own roof or shell."),
                SchemaParameter.Field(
                    "anchorPosition",
                    "AnchorPositions",
                    SchemaKind.Point2D,
                    "Optional global XY coordinates of the new skylight's anchor point, as CreateSkylights and " +
                        "ModifySkylights take them and GetDetailsOfElements returns them. Archicad places the skylight " +
                        "on its owner at this point, so it has to lie on the new owner. When omitted, the old skylight's " +
                        "anchorPosition is kept.",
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

        public RecreateSkylightsComponent()
            : base(
                "RecreateSkylights",
                "Recreates Skylight elements on another roof or shell (ownerId, optionally at a new " +
                "anchorPosition on it), because Archicad does not move a skylight onto another roof or shell " +
                "through ACAPI_Element_Change: it keeps its owner (seen in Archicad 29). The new skylight is " +
                "created as CreateSkylights creates one, from the Skylight tool defaults, with the old " +
                "skylight's settings (size, anchor point, fix mode, azimuth, pens, line types, surfaces and the " +
                "rest of API_SkylightType), library part and GDL parameters, layer and renovation status; " +
                "Archicad sets its plane, level and elevation angle from the new owner. It also gets the old " +
                "skylight's Element ID, classifications, element categories and property values, and the old " +
                "skylight is then deleted. Each skylight is recreated in its own undo step, and when any step " +
                "fails nothing is changed for that skylight. The new skylight has a new GUID: the result maps " +
                "the old GUID to the new one and lists what could not be carried over (labels, dimensions of the " +
                "current database that measured the old skylight, group).",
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
            Properties.Resources.RecreateSkylights;

        public override Guid ComponentGuid =>
            new Guid("1a560006-39b7-4a7c-b0c4-e8842bccbb00");
    }
}
