using Grasshopper.Kernel;
using System;
using System.Collections.Generic;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Replaced by the Walls tool component, which covers all of its inputs
    // (tools/gh_inventory.py parity); hidden for one release so that saved
    // definitions keep working, then removed.
    public class CreateWallsComponent : CreateElementsComponentBase
    {
        public override string CommandName => "CreateWalls";

        public CreateWallsComponent()
            : base(
                "CreateWalls",
                "Replaced by the Walls component. " +
                "Create Wall elements based on the given parameters. " +
                "The Z coordinate of each line's start point is used as the wall's Z coordinate. " +
                "Pens, line types, the floor plan display, the view depth limitation and the other " +
                "settings without an input can be given through the AdditionalSettings input " +
                "(contourPen, displayOption, viewDepthLimitation, linkToSettings, etc.).",
                GroupNames.ElementCreation)
        {
        }

        public override GH_Exposure Exposure => GH_Exposure.hidden;

        protected override string ArrayKey => "wallsData";

        protected override bool HasAdditionalSettingsInput => false;

        private static readonly List<Field> FieldDefinitions = new List<Field>
        {
            new Field("Lines", null, FieldKind.Line, "Reference lines of the walls (start and end point; the start point's Z is used as the wall's Z coordinate).", required: true),
            new Field("Heights", "height", FieldKind.Number, "Height of the wall. When not given, the height and top link of the favorite (or of the Wall tool default) are kept."),
            new Field("Thicknesses", "thickness", FieldKind.Number, "Thickness of the wall. When not given, the thickness of the favorite (or of the Wall tool default) is kept. Only effective for a Basic wall."),
            new Field("Offsets", "offset", FieldKind.Number, "Offset of the wall from its reference line."),
            new Field("ArcAngles", "arcAngle", FieldKind.Number, "Arc angle in radians; a non-zero value makes the wall curved."),
            new Field("ReferenceLineLocations", "referenceLineLocation", FieldKind.Text, "Reference line location: Outside, Center, Inside, CoreOutside, CoreCenter or CoreInside.", valueList: () => new ReferenceLineLocationValueList ()),
            new Field("StructureTypes", "structureType", FieldKind.Text, "Structure type: Basic, Composite or Profile.", valueList: () => new StructureTypeValueList ()),
            new Field("BuildingMaterialGuids", "buildingMaterialId", FieldKind.AttributeGuid, "Building material attribute for Basic structure."),
            new Field("CompositeGuids", "compositeId", FieldKind.AttributeGuid, "Composite attribute for Composite structure."),
            new Field("ProfileGuids", "profileId", FieldKind.AttributeGuid, "Profile attribute for Profile structure."),
            new Field("FloorIndices", "floorIndex", FieldKind.Integer, "Home story index of the wall."),
            new Field("FavoriteNames", "favoriteName", FieldKind.Text, "Name of a favorite to base the new element on. Its settings are applied first, then the other inputs override them.")
        };

        protected override IReadOnlyList<Field> Fields => FieldDefinitions;

        private static readonly List<Field> TrailingFieldDefinitions = new List<Field>
        {
            TrailingAdditionalSettingsField
        };

        protected override IReadOnlyList<Field> TrailingFields => TrailingFieldDefinitions;

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.CreateWalls;

        public override Guid ComponentGuid =>
            new Guid("2dd6d5d2-a759-40fb-b3b2-6469ea675b67");
    }
}
