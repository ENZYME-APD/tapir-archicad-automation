using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of CreatePictures.
    public class CreatePicturesComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "CreatePictures";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "picturesData",
            new[]
            {
                SchemaParameter.Field(
                    "path",
                    "Paths",
                    SchemaKind.Text,
                    "The full path of a PNG, JPEG, GIF, TIFF or BMP image file. The image is copied into the " +
                        "project: the picture does not change when the file changes or is deleted later.",
                    optional: true),
                SchemaParameter.Field(
                    "imageData",
                    "ImageDatas",
                    SchemaKind.Text,
                    "The PNG, JPEG, GIF, TIFF or BMP image file as base64 text, instead of path.",
                    optional: true),
                SchemaParameter.Field(
                    "name",
                    "Names",
                    SchemaKind.Text,
                    "Optional name of the picture. By default the file name of path, or empty for imageData.",
                    optional: true),
                SchemaParameter.Field(
                    "position",
                    "Positions",
                    SchemaKind.Point2D,
                    "Where the anchor point of the picture is placed, in model units (on a layout in layout units)."),
                SchemaParameter.Field(
                    "anchorPoint",
                    "AnchorPoints",
                    SchemaKind.Text,
                    "The point of the picture's box that is placed at position and that the picture is rotated " +
                        "around. BottomLeft by default. One of: TopLeft, TopCenter, TopRight, MiddleLeft, Center, " +
                        "MiddleRight, BottomLeft, BottomCenter, BottomRight.",
                    optional: true),
                SchemaParameter.Field(
                    "width",
                    "Widths",
                    SchemaKind.Number,
                    "The width of the picture in model units. When only height is given, the width keeps the " +
                        "proportions of the image.",
                    optional: true),
                SchemaParameter.Field(
                    "height",
                    "Heights",
                    SchemaKind.Number,
                    "The height of the picture in model units. When only width is given, the height keeps the " +
                        "proportions of the image.",
                    optional: true),
                SchemaParameter.Field(
                    "angle",
                    "Angles",
                    SchemaKind.Number,
                    "The rotation angle of the picture in radians, around its anchor point. 0 by default.",
                    optional: true),
                SchemaParameter.Field(
                    "mirrored",
                    "Mirrored",
                    SchemaKind.Boolean,
                    "Mirror the picture to its local vertical axis. false by default.",
                    optional: true),
                SchemaParameter.Field(
                    "transparent",
                    "Transparent",
                    SchemaKind.Boolean,
                    "Draw the white pixels of the picture transparent. false by default.",
                    optional: true),
                SchemaParameter.Field(
                    "floorInd",
                    "FloorInds",
                    SchemaKind.Number,
                    "The identifier of the floor. Optional parameter, by default the current floor is used.",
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
                    "Layer attribute index to place the picture on. Optional parameter, by default the layer of the " +
                        "Picture tool defaults is used.",
                    optional: true),
                SchemaParameter.Value(
                    "databaseId",
                    "DatabaseGuid",
                    SchemaKind.Guid,
                    "Optional database to create the pictures in, e.g. a worksheet, a detail or a layout (see " +
                        "GetDatabases, or the databaseId CreateWorksheets and CreateDetails return). The front window " +
                        "stays as it is: a worksheet or detail whose window was never opened is opened once on Archicad " +
                        "27 and later, and the front window is brought back. Without it the pictures are created in the " +
                        "current database. If Archicad cannot switch to it, nothing is created and the call fails.",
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

        public CreatePicturesComponent()
            : base(
                "CreatePictures",
                "Creates Picture elements from PNG, JPEG, GIF, TIFF or BMP images, given as a file path or as " +
                "base64 text, at an exact size in model units: give the width, the height or both (one of them " +
                "keeps the image's proportions). The image is placed by its anchor point at position, and can be " +
                "rotated, mirrored and drawn with transparent white pixels. With databaseId the pictures are " +
                "placed in that database, e.g. a worksheet, a detail or a layout, instead of the current one. " +
                "GetDetailsOfElements reads the settings of a placed picture.",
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
            Properties.Resources.CreatePictures;

        public override Guid ComponentGuid =>
            new Guid("e6d043f4-bf9c-4172-a8d5-e77a3dd248ac");
    }
}
