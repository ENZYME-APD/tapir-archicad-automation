using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of RecreateCurtainWalls.
    public class RecreateCurtainWallsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "RecreateCurtainWalls";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "curtainWalls",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The curtain wall to recreate."),
                SchemaParameter.Field(
                    "coordinates",
                    "Coordinates_JSON",
                    SchemaKind.Json,
                    "Optional new reference line on the floor plan, as CreateCurtainWalls takes it: one segment per " +
                        "pair of consecutive points, so more or fewer points than the old curtain wall has add or remove " +
                        "segments. A slanted curtain wall needs exactly 2 points. When omitted, the old curtain wall's " +
                        "reference line is kept, the points GetDetailsOfElements returns as its referenceLine. As JSON: [{\"x\": 0, \"y\": 0}, {\"x\": 5, \"y\": 0}, {\"x\": 5, \"y\": 3}].",
                    optional: true),
                SchemaParameter.Field(
                    "height",
                    "Heights",
                    SchemaKind.Number,
                    "Optional new height, as CreateCurtainWalls takes it: the vertical height, also of a slanted " +
                        "curtain wall. When omitted, the old curtain wall's height is kept. Archicad does not apply a " +
                        "new height to a slanted curtain wall through ACAPI_Element_Change (seen in Archicad 29), so it " +
                        "is given here.",
                    optional: true),
                SchemaParameter.Field(
                    "angle",
                    "Angles",
                    SchemaKind.Number,
                    "Optional new slant angle in degrees, as CreateCurtainWalls takes it and GetDetailsOfElements " +
                        "returns it: 90 is vertical, less than 90 leans to the left of the reference line (seen from its " +
                        "first point), more than 90 to the right. The vertical height and the elevation of the reference " +
                        "line are kept. A slanted curtain wall needs a reference line of exactly 2 points. When omitted, " +
                        "the old curtain wall's slant is kept. Archicad does not change the slant of an existing curtain " +
                        "wall through ACAPI_Element_Change, so it is given here.",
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

        public RecreateCurtainWallsComponent()
            : base(
                "RecreateCurtainWalls",
                "Recreates Curtain Wall elements on a new reference line with more or fewer segments, as " +
                "CreateCurtainWalls takes it, because ModifyCurtainWalls can only keep the number of segments; " +
                "or with a new height or slant angle, which Archicad does not apply to an existing slanted " +
                "curtain wall through ACAPI_Element_Change (seen in Archicad 29). Without coordinates the old " +
                "reference line is kept. The new curtain wall is created with the old one as templateElementId, " +
                "so it gets its frame and panel classes, pattern, surfaces, boundary and corner frames, height, " +
                "home story and base, layer and slant angle, unless height or angle is given; it also gets its " +
                "Element ID, renovation status, classifications, element categories, property values, solid " +
                "element operations and trims, and the old curtain wall is then deleted. Each curtain wall is " +
                "recreated in its own undo step, and when any step fails nothing is changed for that curtain " +
                "wall. The result lists what could not be carried over (labels, dimensions, group). Frames and " +
                "panels changed one by one on the old curtain wall are generated again from its classes and " +
                "pattern, as when it is drawn again in Archicad.",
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
            Properties.Resources.RecreateCurtainWalls;

        public override Guid ComponentGuid =>
            new Guid("a46ff23e-54e2-4e76-ac46-1f9ca59471ac");
    }
}
