using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of ModifyAngleDimensions.
    public class ModifyAngleDimensionsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "ModifyAngleDimensions";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "angleDimensionsWithDetails",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The identifier of an element."),
                SchemaParameter.Field(
                    "smallArc",
                    "SmallArc",
                    SchemaKind.Boolean,
                    "Measure the smaller angle between the lines (inner dimension) rather than the larger one (outer " +
                        "dimension). Optional parameter.",
                    optional: true),
                SchemaParameter.Field(
                    "pen",
                    "Pens",
                    SchemaKind.Integer,
                    "Pen index of the dimension and witness lines. Optional parameter.",
                    optional: true),
                SchemaParameter.Field(
                    "textHeight",
                    "TextHeights",
                    SchemaKind.Number,
                    "Height of the dimension text in millimeters (paper size). Optional parameter.",
                    optional: true),
                SchemaParameter.Field(
                    "textPen",
                    "TextPens",
                    SchemaKind.Integer,
                    "Pen index of the dimension text. Optional parameter.",
                    optional: true),
                SchemaParameter.Field(
                    "onlyDimensionText",
                    "OnlyDimensionText",
                    SchemaKind.Boolean,
                    "Show only the dimension text, without the dimension arc and the witness lines (API " +
                        "onlyDimensionText). Optional parameter.",
                    optional: true),
                SchemaParameter.Field(
                    "textPosition",
                    "TextPositions",
                    SchemaKind.Text,
                    "Where the dimension text is: above, in or below the dimension arc (API textPos). Optional " +
                        "parameter. One of: Above, In, Below.",
                    optional: true),
                SchemaParameter.Field(
                    "textDirection",
                    "TextDirections",
                    SchemaKind.Text,
                    "The direction of the dimension text: parallel or perpendicular to the dimension arc, or " +
                        "horizontal (API textWay). Optional parameter. One of: Parallel, Horizontal, Perpendicular.",
                    optional: true),
                SchemaParameter.Field(
                    "witnessForm",
                    "WitnessForms",
                    SchemaKind.Text,
                    "The witness line form: none, small, large (witnessValue is their length) or fixed gap " +
                        "(witnessValue is the gap) (API witnessForm). Optional parameter. One of: None, Small, Large, " +
                        "Fix.",
                    optional: true),
                SchemaParameter.Field(
                    "witnessValue",
                    "WitnessValues",
                    SchemaKind.Number,
                    "The gap (witnessForm Fix) or the length (witnessForm Large) of the witness lines, as " +
                        "GetDetailsOfElements returns it (API witnessVal). Optional parameter.",
                    optional: true),
                SchemaParameter.Field(
                    "marker",
                    "Marker_JSON",
                    SchemaKind.Json,
                    "The marker at the ends of the dimension arc. Only the fields given change. Optional parameter. " +
                        "As JSON.",
                    optional: true),
                SchemaParameter.Field(
                    "textBox",
                    "TextBox_JSON",
                    SchemaKind.Json,
                    "The text box of the dimension text: angle, background, frame, alignment and the leader line " +
                        "style. Only the fields given change. Optional parameter. As JSON.",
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

        public ModifyAngleDimensionsComponent()
            : base(
                "ModifyAngleDimensions",
                "Changes the settings of existing Angle Dimension elements with the keys CreateAngleDimensions " +
                "takes and GetDetailsOfElements returns: smallArc, the pen, the text height and pen, " +
                "onlyDimensionText, the text position and direction, the witness line form and value, the marker " +
                "(DimensionMarker) and the text box of the dimension text with the style of its leader line " +
                "(DimensionNote). Only the given settings are changed, also inside marker and textBox. The lines " +
                "and the arc position cannot be changed, as Archicad keeps them: delete the dimension and create " +
                "it again with CreateAngleDimensions. The element is read back, so a value Archicad did not take " +
                "is reported as a failure.",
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
            Properties.Resources.ModifyAngleDimensions;

        public override Guid ComponentGuid =>
            new Guid("7be99773-81a6-4fb7-82db-355896b9092a");
    }
}
