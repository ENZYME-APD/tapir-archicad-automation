using Grasshopper.Kernel;
using System;
using System.Collections.Generic;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Replaced by the Texts tool component, which covers all of its inputs
    // (tools/gh_inventory.py parity); hidden for one release so that saved
    // definitions keep working, then removed.
    public class CreateTextsComponent : CreateElementsComponentBase
    {
        public override string CommandName => "CreateTexts";

        public CreateTextsComponent()
            : base(
                "CreateTexts",
                "Replaced by the Texts component. " +
                "Create Text elements based on the given parameters. " +
                "Multi-run content, the further style settings (effects, frame, anchor, etc.) and a box width " +
                "that turns word wrap on can be given through the AdditionalSettings input (runs, style, width); " +
                "runs take precedence over Texts.",
                GroupNames.ElementCreation)
        {
        }

        public override GH_Exposure Exposure => GH_Exposure.hidden;

        protected override string ArrayKey => "textsData";

        protected override bool HasAdditionalSettingsInput => false;

        private static readonly List<Field> FieldDefinitions = new List<Field>
        {
            new Field("Positions", "coordinate", FieldKind.Point3D, "Position of each text element.", required: true),
            new Field("Texts", "text", FieldKind.Text, "Content of the text element.", required: true),
            new Field("Heights", "height", FieldKind.Number, "Text height in millimeters."),
            new Field("Angles", "angle", FieldKind.Number, "Rotation angle in radians."),
            new Field("Justifications", "justification", FieldKind.Text, "Justification: Left, Center, Right or Full.", valueList: () => new TextJustificationValueList ()),
            new Field("Pens", "pen", FieldKind.Integer, "Pen index of the text."),
            new Field("FloorIndices", "floorIndex", FieldKind.Integer, "Home story index of the text."),
            new Field("FavoriteNames", "favoriteName", FieldKind.Text, "Name of a favorite to base the new element on. Its settings are applied first, then the other inputs override them.")
        };

        protected override IReadOnlyList<Field> Fields => FieldDefinitions;

        private static readonly List<Field> TrailingFieldDefinitions = new List<Field>
        {
            new Field("FontNames", "style.fontName", FieldKind.Text, "Font of the text, by name (e.g. Arial), as the Font attributes carry it. An element whose font name no loaded font has fails."),
            TrailingAdditionalSettingsField
        };

        protected override IReadOnlyList<Field> TrailingFields => TrailingFieldDefinitions;

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.CreateTexts;

        public override Guid ComponentGuid =>
            new Guid("ea685cf3-04f6-42c4-a363-4bdbba034ba4");
    }
}
