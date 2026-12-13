using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of ModifyPolylines.
    public class ModifyPolylinesComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "ModifyPolylines";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "polylinesWithDetails",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The identifier of an element."),
                SchemaParameter.Field(
                    "linePenIndex",
                    "LinePenIndexes",
                    SchemaKind.Integer,
                    "Pen index of the polyline contour. Optional parameter.",
                    optional: true),
                SchemaParameter.Field(
                    "lineTypeIndex",
                    "LineTypeIndexes",
                    SchemaKind.Integer,
                    "Line type attribute index of the polyline contour. Optional parameter, ignored when lineTypeId " +
                        "is given.",
                    optional: true),
                SchemaParameter.Field(
                    "lineTypeId",
                    "LineTypeGuids",
                    SchemaKind.Guid,
                    "Optional line type attribute of the polyline contour, as CreateLineElements and " +
                        "SetDetailsOfElements take it and GetDetailsOfElements returns it. Takes precedence over " +
                        "lineTypeIndex.",
                    optional: true),
                SchemaParameter.Field(
                    "roomSeparator",
                    "RoomSeparator",
                    SchemaKind.Boolean,
                    "Is this a zone boundary line? Optional parameter.",
                    optional: true),
                SchemaParameter.Field(
                    "drawSegmentMode",
                    "DrawSegmentModes",
                    SchemaKind.Text,
                    "How the dashes of the polyline's line type are drawn: SegmentBySegment restarts the pattern on " +
                        "every segment, Continuous runs it over the whole polyline. One of: SegmentBySegment, Continuous.",
                    optional: true),
                SchemaParameter.Field(
                    "startArrow",
                    "StartArrow_JSON",
                    SchemaKind.Json,
                    "Optional new arrowhead at the start. Given, it is shown unless its visible is false; the type, " +
                        "size and pen left out are kept. As JSON.",
                    optional: true),
                SchemaParameter.Field(
                    "endArrow",
                    "EndArrow_JSON",
                    SchemaKind.Json,
                    "Optional new arrowhead at the end. Given, it is shown unless its visible is false; the type, " +
                        "size and pen left out are kept. As JSON.",
                    optional: true),
                SchemaParameter.Field(
                    "coordinates",
                    "Coordinates_JSON",
                    SchemaKind.Json,
                    "The new points of the polyline, replacing all of its points, as CreatePolylines takes them and " +
                        "GetDetailsOfElements returns them; two consecutive points must not be the same point. Optional " +
                        "parameter. As JSON.",
                    optional: true),
                SchemaParameter.Field(
                    "arcs",
                    "Arcs_JSON",
                    SchemaKind.Json,
                    "The arcs of the new polygon, with indices into coordinates (endIndex is begIndex + 1). Only " +
                        "taken with coordinates; without it the new polygon has straight segments only. As JSON.",
                    optional: true),
                SchemaParameter.Value(
                    "databaseId",
                    "DatabaseGuid",
                    SchemaKind.Guid,
                    "Optional database the polylines are in, e.g. a worksheet, a detail or a layout (see " +
                        "GetDatabases, or the databaseId CreateWorksheets and CreateDetails return), as CreatePolylines " +
                        "takes it. The front window stays as it is: a worksheet or detail whose window was never opened " +
                        "is opened once on Archicad 27 and later, and the front window is brought back. Without it the " +
                        "polylines are looked for in the current database. If Archicad cannot switch to it, nothing is " +
                        "changed and the call fails.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.Value(
                    "executionResults",
                    "ErrorMessages",
                    SchemaKind.ErrorMessages,
                    "Error message of each item (empty when the operation succeeded on it).")
            });

        public ModifyPolylinesComponent()
            : base(
                "ModifyPolylines",
                "Changes existing Polyline elements with the keys CreatePolylines takes and GetDetailsOfElements " +
                "returns: the pen, the line type, zone boundary (roomSeparator), the dash mode " +
                "(drawSegmentMode), the arrowheads at both ends, and the polygon (coordinates with its arcs, " +
                "replaced as a whole; the polyline keeps its GUID). Only the given settings are changed. With " +
                "databaseId the polylines are looked for in that database, e.g. a worksheet, a detail or a " +
                "layout. The polyline is read back, so a value Archicad did not keep is reported as a failure.",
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
            Properties.Resources.ModifyPolylines;

        public override Guid ComponentGuid =>
            new Guid("e67f51cc-cdb8-4ac3-8a48-354621c59c4e");
    }
}
