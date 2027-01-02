using Grasshopper.Kernel;
using System;
using System.Collections.Generic;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Replaced by the Texts tool component, which covers all of its inputs
    // (tools/gh_inventory.py parity); hidden for one release so that saved
    // definitions keep working, then removed.
    public class ModifyTextsComponent : ModifyElementsComponentBase
    {
        public override string CommandName => "ModifyTexts";

        public ModifyTextsComponent()
            : base(
                "ModifyTexts",
                "Replaced by the Texts component. " +
                "Modify standalone Text elements. Only the connected optional inputs are changed on the " +
                "elements. A change of the text, or of the pen, font, face or height, rebuilds the content as " +
                "one paragraph, which makes the element auto-width unless a width is given; the other inputs leave the content as it is. Multi-run content (runs), effects, the text frame, " +
                "the anchor and a box width that turns word wrap on can be changed through the AdditionalSettings input (runs, style.effectStrikeout, " +
                "style.textFrameShape, style.anchor, width, etc.).",
                GroupNames.ElementModification)
        {
        }

        public override GH_Exposure Exposure => GH_Exposure.hidden;

        protected override string ArrayKey => "textsWithDetails";

        private static readonly List<Field> FieldDefinitions = new List<Field>
        {
            new Field("Positions", "coordinate", FieldKind.Point3D, "New position of the text; its Z selects the floor when FloorIndices is not given."),
            new Field("FloorIndices", "floorIndex", FieldKind.Integer, "Home story index of the text."),
            new Field("Texts", "text", FieldKind.Text, "New content of the text. Newlines create multiple lines."),
            new Field("Heights", "style.height", FieldKind.Number, "Text height in millimeters."),
            new Field("Angles", "style.angle", FieldKind.Number, "Rotation angle in radians."),
            new Field("Justifications", "style.justification", FieldKind.Text, "Justification: Left, Center, Right or Full.", valueList: () => new TextJustificationValueList ()),
            new Field("Pens", "style.penIndex", FieldKind.Integer, "Pen index of the text."),
            new Field("Fonts", "style.fontIndex", FieldKind.Integer, "Font attribute index of the text."),
            new Field("Bold", "style.bold", FieldKind.Boolean, "Bold face."),
            new Field("Italic", "style.italic", FieldKind.Boolean, "Italic face."),
            new Field("Underline", "style.underline", FieldKind.Boolean, "Underlined face.")
        };

        protected override IReadOnlyList<Field> Fields => FieldDefinitions;

        private static readonly List<Field> TrailingFieldDefinitions = new List<Field>
        {
            new Field("FontNames", "style.fontName", FieldKind.Text, "Font of the text, by name (e.g. Arial), as the Font attributes carry it. An element whose font name no loaded font has fails. Takes precedence over Fonts.")
        };

        protected override IReadOnlyList<Field> TrailingFields => TrailingFieldDefinitions;

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.ModifyTexts;

        public override Guid ComponentGuid =>
            new Guid("dfd9c59f-7089-4f6a-805d-15c974243de9");
    }
}
