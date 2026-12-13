using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of ModifyPictures.
    public class ModifyPicturesComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "ModifyPictures";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "picturesWithDetails",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The identifier of an element."),
                SchemaParameter.Field(
                    "position",
                    "Positions",
                    SchemaKind.Point2D,
                    "Where the anchor point of the picture is moved to, in model units (on a layout in layout " +
                        "units). When omitted, the anchor point stays where it is. GetDetailsOfElements reads it back " +
                        "with the same key, so the position read can be sent back.",
                    optional: true),
                SchemaParameter.Field(
                    "anchorPoint",
                    "AnchorPoints",
                    SchemaKind.Text,
                    "The new anchor point: the point of the picture's box that is placed at position, that stays in " +
                        "place when the size changes, and that the picture is rotated around. When given without " +
                        "position, the picture's box stays where it is and only the anchor point changes; on a rotated " +
                        "picture the rotation is then around the new anchor point, which can move the picture. When " +
                        "omitted, the anchor point is kept. One of: TopLeft, TopCenter, TopRight, MiddleLeft, Center, " +
                        "MiddleRight, BottomLeft, BottomCenter, BottomRight.",
                    optional: true),
                SchemaParameter.Field(
                    "width",
                    "Widths",
                    SchemaKind.Number,
                    "The new width of the picture in model units. When only width is given, the height changes in " +
                        "proportion, so the picture keeps its current proportions.",
                    optional: true),
                SchemaParameter.Field(
                    "height",
                    "Heights",
                    SchemaKind.Number,
                    "The new height of the picture in model units. When only height is given, the width changes in " +
                        "proportion, so the picture keeps its current proportions.",
                    optional: true),
                SchemaParameter.Field(
                    "angle",
                    "Angles",
                    SchemaKind.Number,
                    "The new rotation angle of the picture in radians, around its anchor point.",
                    optional: true),
                SchemaParameter.Field(
                    "mirrored",
                    "Mirrored",
                    SchemaKind.Boolean,
                    "Mirror the picture to its local vertical axis. The picture's box stays where it is drawn.",
                    optional: true),
                SchemaParameter.Field(
                    "transparent",
                    "Transparent",
                    SchemaKind.Boolean,
                    "Draw the white pixels of the picture transparent.",
                    optional: true),
                SchemaParameter.Field(
                    "name",
                    "Names",
                    SchemaKind.Text,
                    "The new name of the picture.",
                    optional: true),
                SchemaParameter.Value(
                    "databaseId",
                    "DatabaseGuid",
                    SchemaKind.Guid,
                    "Optional database the pictures are in, e.g. a worksheet, a detail or a layout (see " +
                        "GetDatabases). The front window stays as it is: a worksheet or detail whose window was never " +
                        "opened is opened once on Archicad 27 and later, and the front window is brought back. Without " +
                        "it the pictures are looked for in the current database. If Archicad cannot switch to it, " +
                        "nothing is changed and the call fails.",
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

        public ModifyPicturesComponent()
            : base(
                "ModifyPictures",
                "Modifies Picture elements: moves them to a new position, resizes them to a width and height in " +
                "model units (one of them keeps the picture's proportions), changes the anchor point, the angle, " +
                "mirrored, transparent and the name. Only the given settings are changed and the image stays as " +
                "it is. Archicad cannot change a picture in place, so a changed picture is replaced by a new one " +
                "with the same image, layer, story and ID, and the new elementId is returned; labels, " +
                "dimensions, properties and classifications of the original are not carried over. With " +
                "databaseId the pictures are looked for in that database, e.g. a worksheet, a detail or a " +
                "layout. GetDetailsOfElements reads the settings back.",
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
            Properties.Resources.ModifyPictures;

        public override Guid ComponentGuid =>
            new Guid("f9e1442f-caf8-4a35-a49a-9e85bbf9d3d1");
    }
}
