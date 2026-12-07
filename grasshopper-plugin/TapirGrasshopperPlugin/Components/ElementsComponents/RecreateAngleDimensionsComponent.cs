using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of RecreateAngleDimensions.
    public class RecreateAngleDimensionsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "RecreateAngleDimensions";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "angleDimensions",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The angle dimension to recreate. It has to be in the current database (the floor plan, or the " +
                        "section, elevation, interior elevation, worksheet or detail whose window is active), where the " +
                        "new one is created."),
                SchemaParameter.Field(
                    "firstLine",
                    "FirstLine_JSON",
                    SchemaKind.Json,
                    "The new first measured line, as CreateAngleDimensions takes it. As JSON: " +
                        "{\"begCoordinate\": {\"x\": 0, \"y\": 0}, \"endCoordinate\": {\"x\": 1, \"y\": 0}}."),
                SchemaParameter.Field(
                    "secondLine",
                    "SecondLine_JSON",
                    SchemaKind.Json,
                    "The new second measured line, as CreateAngleDimensions takes it. It must not be parallel to the " +
                        "first one. As JSON: " +
                        "{\"begCoordinate\": {\"x\": 0, \"y\": 0}, \"endCoordinate\": {\"x\": 0, \"y\": 1}}."),
                SchemaParameter.Field(
                    "arcPosition",
                    "ArcPositions",
                    SchemaKind.Point2D,
                    "A point the new dimension arc passes through, as CreateAngleDimensions takes it: its distance " +
                        "from the intersection of the two lines is the radius of the arc, and the side it lies on " +
                        "chooses which of the angles between the lines is measured.")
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

        public RecreateAngleDimensionsComponent()
            : base(
                "RecreateAngleDimensions",
                "Recreates Angle Dimension elements on new lines with a new arc position (firstLine, secondLine " +
                "and arcPosition, as CreateAngleDimensions takes them), because Archicad does not move the lines " +
                "or the arc of an angle dimension through ACAPI_Element_Change (seen in Archicad 29). The new " +
                "angle dimension is static, as CreateAngleDimensions creates it, and is created in the current " +
                "database, where the old one has to be. It gets the old one's settings (pen, inner or outer arc, " +
                "markers, witness lines, text pen, size, font, style, position and direction, custom text and " +
                "the rest of API_AngleDimensionType), layer, story and renovation status, and its " +
                "classifications, element categories and property values, and its Element ID where Archicad " +
                "gives angle dimensions one (Archicad 29 refuses an Element ID on them, so there is none to " +
                "carry); the text goes back to its automatic place on the new arc. The old angle dimension is " +
                "then deleted. Each angle dimension is recreated in its own undo step, and when any step fails " +
                "nothing is changed for it. The new angle dimension has a new GUID: the result maps the old GUID " +
                "to the new one and lists what could not be carried over (the group it was in).",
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
            Properties.Resources.RecreateAngleDimensions;

        public override Guid ComponentGuid =>
            new Guid("f5eb228d-706a-4d69-9ecf-7a6ea8f898b7");
    }
}
