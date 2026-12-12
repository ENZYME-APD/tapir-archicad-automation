using Grasshopper.Kernel;
using System;
using System.Collections.Generic;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Replaced by the Meshes tool component, which covers all of its inputs
    // (tools/gh_inventory.py parity); hidden for one release so that saved
    // definitions keep working, then removed.
    public class ModifyMeshesComponent : ModifyElementsComponentBase
    {
        public override string CommandName => "ModifyMeshes";

        public ModifyMeshesComponent()
            : base(
                "ModifyMeshes",
                "Replaced by the Meshes component. " +
                "Modify Mesh elements. Only the connected optional inputs are changed on the elements. " +
                "The boundary polygon, holes and sublines can be modified through the AdditionalSettings " +
                "input (polygonCoordinates, polygonArcs, holes, sublines).",
                GroupNames.ElementModification)
        {
        }

        public override GH_Exposure Exposure => GH_Exposure.hidden;

        protected override string ArrayKey => "meshesData";

        protected override string ItemWrapKey => "meshData";

        private static readonly List<Field> FieldDefinitions = new List<Field>
        {
            new Field("Levels", "level", FieldKind.Number, "Z reference level of the mesh coordinates."),
            new Field("SkirtTypes", "skirtType", FieldKind.Text, "Skirt type: SurfaceOnlyWithoutSkirt, WithSkirt or SolidBodyWithSkirt.", valueList: () => new MeshSkirtTypeValueList ()),
            new Field("SkirtLevels", "skirtLevel", FieldKind.Number, "Height of the mesh skirt."),
            new Field("Ridges", "ridges", FieldKind.Text, "Ridge type: AllSharp, AllSmooth or UserDefined.", valueList: () => new MeshRidgeTypeValueList ()),
            new Field("ShowLines", "showLines", FieldKind.Boolean, "Show the secondary mesh lines on the floor plan."),
            new Field("FloorIndices", "floorIndex", FieldKind.Integer, "Home story index of the mesh."),
            new Field("ContourPens", "contourPen", FieldKind.Integer, "Pen index of the mesh contour."),
            new Field("LevelPens", "levelPen", FieldKind.Integer, "Pen index of the mesh level lines.")
        };

        protected override IReadOnlyList<Field> Fields => FieldDefinitions;

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.ModifyMeshes;

        public override Guid ComponentGuid =>
            new Guid("f1808d03-c95c-4b54-b96a-cfc1b30a1562");
    }
}
