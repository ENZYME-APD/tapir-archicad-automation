using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of RecreateRailings.
    public class RecreateRailingsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "RecreateRailings";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "railings",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The railing to recreate."),
                SchemaParameter.Field(
                    "coordinates",
                    "Coordinates_JSON",
                    SchemaKind.Json,
                    "The new reference line on the floor plan, as CreateRailings takes it: one node per point, one " +
                        "segment per pair of consecutive points. The railing keeps its bottom offset. Give this or " +
                        "polylineCoordinates. As JSON: [{\"x\": 0, \"y\": 0}, {\"x\": 5, \"y\": 0}].",
                    optional: true),
                SchemaParameter.Field(
                    "polylineCoordinates",
                    "PolylineCoordinates_JSON",
                    SchemaKind.Json,
                    "The new reference line with an elevation per node, as CreateRailingsFromPolyline takes it (z " +
                        "relative to the railing's home story). Give this or coordinates. As JSON: " +
                        "[{\"x\": 0, \"y\": 0, \"z\": 0}, {\"x\": 5, \"y\": 0, \"z\": 1}].",
                    optional: true),
                SchemaParameter.Field(
                    "polylineArcs",
                    "PolylineArcs_JSON",
                    SchemaKind.Json,
                    "Optional arc segments of polylineCoordinates, as CreateRailingsFromPolyline takes them. As JSON: " +
                        "[{\"begIndex\": 0, \"endIndex\": 1, \"arcAngle\": 1.5708}], the indices of consecutive nodes.",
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

        public RecreateRailingsComponent()
            : base(
                "RecreateRailings",
                "Recreates Railing elements on a new reference line - with more or fewer nodes and segments, in " +
                "2D as CreateRailings takes it or with an elevation per node and arcs as " +
                "CreateRailingsFromPolyline takes it - because the Archicad API cannot change the reference line " +
                "of an existing railing. The new railing is created with the old one as templateElementId, so it " +
                "gets its node and segment settings, posts, rails, handrails, toprails, panels and balusters, " +
                "story visibility, pens, layer, home story and bottom offset; it also gets its Element ID, " +
                "renovation status, classifications, element categories, property values, solid element " +
                "operations and trims, and the old railing is deleted only once the new one is confirmed to be " +
                "in the project. Each railing is recreated in two undo steps (create, then delete the old one), " +
                "and when any step fails the old railing is kept as it was and no new railing is left behind. " +
                "The result lists what could not be carried over (labels, dimensions, group). Settings given to " +
                "single segments, nodes or posts of the old railing are not carried over: the new ones are " +
                "generated from the railing's defaults, as when it is drawn again in Archicad.",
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
            Properties.Resources.RecreateRailings;

        public override Guid ComponentGuid =>
            new Guid("dbe1f1d8-b56f-42a2-ac0c-bc1db54b90cf");
    }
}
