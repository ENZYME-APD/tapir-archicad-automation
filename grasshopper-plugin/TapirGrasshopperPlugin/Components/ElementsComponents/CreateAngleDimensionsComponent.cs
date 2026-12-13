using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of CreateAngleDimensions.
    public class CreateAngleDimensionsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "CreateAngleDimensions";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "angleDimensionsData",
            new[]
            {
                SchemaParameter.Field(
                    "favoriteName",
                    "FavoriteNames",
                    SchemaKind.Text,
                    "Optional name of an Angle Dimension favorite to base the new element on. Its settings (layer, " +
                        "pens, markers, text style) are applied first, then the explicitly given fields override them.",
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
                    "firstLine",
                    "FirstLine_JSON",
                    SchemaKind.Json,
                    "The first measured line, by two of its points, as JSON: " +
                        "{\"begCoordinate\": {\"x\": 0, \"y\": 0}, \"endCoordinate\": {\"x\": 1, \"y\": 0}}."),
                SchemaParameter.Field(
                    "secondLine",
                    "SecondLine_JSON",
                    SchemaKind.Json,
                    "The second measured line, as JSON in the format of FirstLine_JSON. It must not be parallel " +
                        "to the first one."),
                SchemaParameter.Field(
                    "arcPosition",
                    "ArcPositions",
                    SchemaKind.Point2D,
                    "A point the dimension arc passes through. Its distance from the intersection of the two lines " +
                        "is the radius of the arc, and the side it lies on chooses which of the angles between the lines " +
                        "is measured, as clicking the arc's position does with the Angle Dimension tool."),
                SchemaParameter.Field(
                    "smallArc",
                    "SmallArc",
                    SchemaKind.Boolean,
                    "Measure the smaller angle between the lines (inner dimension) rather than the larger one (outer " +
                        "dimension). Optional parameter, by default the favorite's or the tool default's setting.",
                    optional: true),
                SchemaParameter.Field(
                    "floorIndex",
                    "FloorIndexes",
                    SchemaKind.Integer,
                    "The index of the floor to place the dimension on, when it is created on the floor plan. " +
                        "Optional parameter, by default the current floor is used.",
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
                    "Layer attribute index to place the dimension on. Optional parameter, by default the layer of " +
                        "the favorite or the Angle Dimension tool default is used.",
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
                    optional: true),
                SchemaParameter.Value(
                    "databaseId",
                    "DatabaseGuid",
                    SchemaKind.Guid,
                    "Optional database to create the elements in, e.g. a section, an elevation, a worksheet or a " +
                        "detail (see GetDatabases). The front window stays as it is: a worksheet or detail whose window " +
                        "was never opened is opened once on Archicad 27 and later, and the front window is brought back. " +
                        "Without it the elements are created in the current database. If Archicad cannot switch to it, " +
                        "nothing is created and the call fails.",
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

        public CreateAngleDimensionsComponent()
            : base(
                "CreateAngleDimensions",
                "Creates Angle Dimension elements (the Angle Dimension tool) measuring the angle between two " +
                "lines, each given by two points, with the dimension arc through the given arcPosition, " +
                "optionally based on an Angle Dimension favorite. The dimensions are static (not associated with " +
                "elements) and are created in the current database - the floor plan, or the section, elevation, " +
                "interior elevation, worksheet or detail whose window is active - or in the one given by " +
                "databaseId. The settings are those ModifyAngleDimensions takes (pens, text height, text " +
                "position and direction, witness lines, marker and the text box with its leader line style); " +
                "each new dimension is read back, and one that did not keep a given setting fails with the " +
                "settings named and is deleted again. GetDetailsOfElements returns their lines, arc, measured " +
                "angle and settings.",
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
            Properties.Resources.CreateAngleDimensions;

        public override Guid ComponentGuid =>
            new Guid("338c0a55-6a6b-43a7-a430-3d76f22b911d");
    }
}
