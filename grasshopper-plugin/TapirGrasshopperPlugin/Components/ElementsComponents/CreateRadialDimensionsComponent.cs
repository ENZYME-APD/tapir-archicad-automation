using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of CreateRadialDimensions.
    public class CreateRadialDimensionsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "CreateRadialDimensions";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "radialDimensionsData",
            new[]
            {
                SchemaParameter.Field(
                    "favoriteName",
                    "FavoriteNames",
                    SchemaKind.Text,
                    "Optional name of a Radial Dimension favorite to base the new element on. Its settings are " +
                        "applied first, then the explicitly given fields override them.",
                    optional: true),
                SchemaParameter.Field(
                    "id",
                    "Ids",
                    SchemaKind.Text,
                    "Optional Element ID of the new element (the ID field of the Settings dialog, shown in schedules " +
                        "and labels; the same string GetDetailsOfElements returns as id). When omitted the element gets " +
                        "the next automatic ID of its tool.",
                    optional: true),
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The measured element: an arc or a circle (not an elliptic one), or a curved wall. The dimension " +
                        "is placed on its story. Archicad stores the link to a circle with the type Arc, so " +
                        "GetDetailsOfElements returns ownerElementType Arc for it."),
                SchemaParameter.Field(
                    "dimensionLineEnd",
                    "DimensionLineEnds",
                    SchemaKind.Point2D,
                    "The end of the dimension line (API_RadialDimensionType endC), as GetDetailsOfElements returns " +
                        "it. It must not be the centre of the arc. Archicad may lengthen the line along the same " +
                        "direction so that its text fits (Archicad 29 made a 0.5 m line 0.966 m long); " +
                        "GetDetailsOfElements returns the end it kept."),
                SchemaParameter.Field(
                    "basePoint",
                    "BasePoints",
                    SchemaKind.Point2D,
                    "Optional. The point of the arc the dimension starts from (base.loc), as GetDetailsOfElements " +
                        "returns it. By default the point of the arc (of its full circle) towards dimensionLineEnd, seen " +
                        "from the centre.",
                    optional: true),
                SchemaParameter.Field(
                    "ownerElementInIndex",
                    "OwnerElementInIndexes",
                    SchemaKind.Integer,
                    "Optional. The index of the measured part of the element (base.base.inIndex), as " +
                        "GetDetailsOfElements returns it for a radial dimension placed by hand. The Archicad API does " +
                        "not document it for radial dimensions. When not given: -1 for a curved wall (what Archicad 29 " +
                        "stores for a dimension placed by hand on one, and the only value it takes), 1 for an arc or a " +
                        "circle.",
                    optional: true),
                SchemaParameter.Field(
                    "ownerElementLine",
                    "OwnerElementLine",
                    SchemaKind.Boolean,
                    "Optional. Whether the dimension is linked to the line of the element (base.base.line: the arc " +
                        "or the circle itself, the wall's line) rather than to a node, as GetDetailsOfElements returns " +
                        "it. true when not given.",
                    optional: true),
                SchemaParameter.Field(
                    "drawIndex",
                    "DrawIndexes",
                    SchemaKind.Integer,
                    "Optional Display Order level (1 to 14) of the new element, the drawIndex GetDetailsOfElements " +
                        "returns and SetDetailsOfElements sets. The element is moved to it right after it is created, in " +
                        "the same undo step. When omitted the new element stays where Archicad puts it: on the default " +
                        "level of its type, on top of the elements already there. When Archicad does not keep the level, " +
                        "the new element is deleted again and the item fails, naming the level it got.",
                    optional: true),
                SchemaParameter.Field(
                    "layerIndex",
                    "LayerIndexes",
                    SchemaKind.Integer,
                    "Optional. Layer attribute index to place the dimension on. By default the layer of the favorite " +
                        "or the Radial Dimension tool default is used.",
                    optional: true),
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
                    optional: true),
                SchemaParameter.Value(
                    "databaseId",
                    "DatabaseGuid",
                    SchemaKind.Guid,
                    "Optional database to create the elements in, e.g. a worksheet or a detail (see GetDatabases), " +
                        "which must hold the measured elements. The front window stays as it is: a worksheet or detail " +
                        "whose window was never opened is opened once on Archicad 27 and later, and the front window is " +
                        "brought back. Without it the elements are created in the current database. If Archicad cannot " +
                        "switch to it, nothing is created and the call fails.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "elements",
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The identifier of an element."),
                SchemaParameter.ItemField(
                    "elements",
                    "error",
                    "ErrorMessages",
                    SchemaKind.Error,
                    "Error message of each item (empty when it succeeded).")
            });

        public CreateRadialDimensionsComponent()
            : base(
                "CreateRadialDimensions",
                "Creates Radial Dimension elements (the Radial Dimension tool) measuring the radius of an arc, a " +
                "circle or a curved wall, linked to that element, with the dimension line ending at " +
                "dimensionLineEnd, optionally based on a Radial Dimension favorite, with the settings " +
                "ModifyRadialDimensions takes: the line pen, marker, text height, pen, position and direction, " +
                "measured or custom text, the centre mark, onlyDimensionText, the prefix and the text box of the " +
                "dimension text (DimensionNote). The Archicad API does not document how a radial dimension " +
                "stores the measured element, so the link is written as GetDetailsOfElements reads it from " +
                "dimensions placed by hand (ownerElementInIndex and ownerElementLine can be given), and each new " +
                "dimension is read back: one Archicad did not link to the element, whose radius is not the " +
                "element's, whose dimension line Archicad moved off the given direction (it may lengthen the " +
                "line so that the text fits) or that did not keep a given setting fails with the values Archicad " +
                "stored and is deleted again. Archicad stores the link to a circle with the type Arc, and to a " +
                "curved wall with ownerElementInIndex -1, as for a dimension placed by hand. Tested on Archicad " +
                "29 with circles, arcs and curved walls. The dimensions are created in the current database or " +
                "in the one given by databaseId; GetDetailsOfElements returns their radius, base point, owner " +
                "element and settings.",
                GroupNames.ElementCreation)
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
            Properties.Resources.CreateRadialDimensions;

        public override Guid ComponentGuid =>
            new Guid("1b2f3a28-f6f9-43d2-8137-fe6a211b9899");
    }
}
