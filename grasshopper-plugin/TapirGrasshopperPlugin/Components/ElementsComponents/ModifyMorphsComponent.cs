using Grasshopper.Kernel;
using System;
using System.Collections.Generic;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Replaced by the Morphs tool component, which covers all of its inputs
    // (tools/gh_inventory.py parity); hidden for one release so that saved
    // definitions keep working, then removed.
    public class ModifyMorphsComponent : ModifyElementsComponentBase
    {
        public override string CommandName => "ModifyMorphs";

        public ModifyMorphsComponent()
            : base(
                "ModifyMorphs",
                "Replaced by the Morphs component. " +
                "Modify Morph elements. Only the connected optional inputs are changed on the elements. " +
                "The body geometry, floor plan display and texture settings can be modified through the " +
                "AdditionalSettings input (body, showContour, displayOption, coverFillType, etc.).",
                GroupNames.ElementModification)
        {
        }

        public override GH_Exposure Exposure => GH_Exposure.hidden;

        protected override string ArrayKey => "morphsWithDetails";

        private static readonly List<Field> FieldDefinitions = new List<Field>
        {
            new Field("Translations", "translation", FieldKind.Point3D, "Translation vector applied to the morph."),
            new Field("RotationDegreesZ", "rotationDegreesZ", FieldKind.Number, "Rotation around the vertical axis through the morph's origin in degrees, counterclockwise seen from above."),
            new Field("Levels", "level", FieldKind.Number, "Base level of the morph relative to the home story."),
            new Field("BuildingMaterialGuids", "buildingMaterialId", FieldKind.AttributeGuid, "Building material attribute of the morph body."),
            new Field("SurfaceGuids", "surfaceId", FieldKind.AttributeGuid, "Surface attribute override of the morph body."),
            new Field("CastShadows", "castShadow", FieldKind.Boolean, "The morph casts shadow in 3D."),
            new Field("ReceiveShadows", "receiveShadow", FieldKind.Boolean, "The morph receives shadow in 3D.")
        };

        protected override IReadOnlyList<Field> Fields => FieldDefinitions;

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.ModifyMorphs;

        public override Guid ComponentGuid =>
            new Guid("a4f78db1-8069-463d-a287-ae9a64b7e1a1");
    }
}
