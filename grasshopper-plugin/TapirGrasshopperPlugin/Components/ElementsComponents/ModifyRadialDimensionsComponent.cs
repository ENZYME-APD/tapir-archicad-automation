using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of ModifyRadialDimensions.
    public class ModifyRadialDimensionsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "ModifyRadialDimensions";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "radialDimensionsWithDetails",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The Radial Dimension to change."),
                SchemaParameter.Field(
                    "linePen",
                    "LinePens",
                    SchemaKind.Integer,
                    "Optional. The pen of the dimension line.",
                    optional: true),
                SchemaParameter.Field(
                    "marker",
                    "Marker_JSON",
                    SchemaKind.Json,
                    "Optional. The marker at the end of the dimension line: any of its type, pen and size. As JSON.",
                    optional: true),
                SchemaParameter.Field(
                    "textHeight",
                    "TextHeights",
                    SchemaKind.Number,
                    "Optional. The height of the dimension text in millimeters (paper size).",
                    optional: true),
                SchemaParameter.Field(
                    "textPen",
                    "TextPens",
                    SchemaKind.Integer,
                    "Optional. The pen of the dimension text.",
                    optional: true),
                SchemaParameter.Field(
                    "textPosition",
                    "TextPositions",
                    SchemaKind.Text,
                    "Optional. Where the text is, relative to the dimension line (textPos). One of: Above, In, Below.",
                    optional: true),
                SchemaParameter.Field(
                    "textDirection",
                    "TextDirections",
                    SchemaKind.Text,
                    "Optional. The direction of the text (textWay). One of: Horizontal, Vertical, Radial.",
                    optional: true),
                SchemaParameter.Field(
                    "textContent",
                    "TextContents",
                    SchemaKind.Text,
                    "Optional. Whether the text shows the measured radius or a custom text (note.contentType), as " +
                        "GetDetailsOfElements returns it. Custom without customText keeps the custom text the dimension " +
                        "has; Measured cannot be given with customText. One of: Measured, Custom.",
                    optional: true),
                SchemaParameter.Field(
                    "customText",
                    "CustomTexts",
                    SchemaKind.Text,
                    "Optional. A custom text shown instead of the measured radius (textContent Custom in " +
                        "GetDetailsOfElements).",
                    optional: true),
                SchemaParameter.Field(
                    "showOrigin",
                    "ShowOrigin",
                    SchemaKind.Boolean,
                    "Optional. Whether the centre of the arc is marked (showOrigo).",
                    optional: true),
                SchemaParameter.Field(
                    "onlyDimensionText",
                    "OnlyDimensionText",
                    SchemaKind.Boolean,
                    "Optional. Whether only the dimension text is shown, without the dimension line " +
                        "(onlyDimensionText).",
                    optional: true),
                SchemaParameter.Field(
                    "prefix",
                    "Prefixes",
                    SchemaKind.Text,
                    "Optional. The text shown before the measured radius, e.g. R in R 7.55 (prefix, prefixUStr); an " +
                        "empty string removes it. GetDetailsOfElements returns it as prefix.",
                    optional: true),
                SchemaParameter.Field(
                    "textBox",
                    "TextBox_JSON",
                    SchemaKind.Json,
                    "Optional. The text box of the dimension text: angle, background, frame, alignment and the " +
                        "leader line style. Only the fields given change. The dimension is read back, and the item " +
                        "fails, naming the field, when Archicad did not keep one. As JSON.",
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

        public ModifyRadialDimensionsComponent()
            : base(
                "ModifyRadialDimensions",
                "Changes the settings of existing Radial Dimension elements with the keys CreateRadialDimensions " +
                "takes and GetDetailsOfElements returns, written by the same code: the line pen, the marker " +
                "(DimensionMarker), the text height, pen, position and direction, measured or custom text, the " +
                "centre mark, onlyDimensionText, the prefix (the R of R 7.55) and the text box of the dimension " +
                "text (DimensionNote). Only the given settings are changed, also inside marker and textBox. The " +
                "measured element and the dimension line are not changed: delete the dimension and create it " +
                "again with CreateRadialDimensions. The element is read back, so a value Archicad did not take " +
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
            Properties.Resources.ModifyRadialDimensions;

        public override Guid ComponentGuid =>
            new Guid("d2f0632e-f6dc-427d-8ea4-6706785346b1");
    }
}
