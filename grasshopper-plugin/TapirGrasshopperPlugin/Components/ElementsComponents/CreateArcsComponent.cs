using Grasshopper.Kernel;
using System;
using System.Collections.Generic;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Replaced by the Arcs tool component, which covers all of its inputs
    // (tools/gh_inventory.py parity); hidden for one release so that saved
    // definitions keep working, then removed.
    public class CreateArcsComponent : CreateElementsComponentBase
    {
        public override string CommandName => "CreateArcs";

        public CreateArcsComponent()
            : base(
                "CreateArcs",
                "Replaced by the Arcs component. " +
                "Create 2D Arc elements based on the given parameters.",
                GroupNames.ElementCreation)
        {
        }

        public override GH_Exposure Exposure => GH_Exposure.hidden;

        protected override string ArrayKey => "arcsData";

        protected override bool HasAdditionalSettingsInput => false;

        private static readonly List<Field> FieldDefinitions = new List<Field>
        {
            new Field("Origins", "origin", FieldKind.Point2D, "Center point of the arc (only X and Y are used).", required: true),
            new Field("Radii", "radius", FieldKind.Number, "Radius of the arc.", required: true),
            new Field("BegAngles", "begAngle", FieldKind.Number, "Beginning angle of the arc in radians.", required: true),
            new Field("EndAngles", "endAngle", FieldKind.Number, "End angle of the arc in radians.", required: true),
            new Field("LinePenIndices", "linePenIndex", FieldKind.Integer, "Pen index of the arc."),
            new Field("LineTypeGuids", "lineTypeId", FieldKind.AttributeGuid, "Line type attribute of the arc."),
            new Field("RoomSeparators", "roomSeparator", FieldKind.Boolean, "The arc acts as a zone boundary."),
            new Field("LayerIndices", "layerIndex", FieldKind.Integer, "Layer attribute index to place the arc on."),
            new Field("FloorIndices", "floorInd", FieldKind.Number, "Home story index of the arc."),
            new Field("FavoriteNames", "favoriteName", FieldKind.Text, "Name of a favorite to base the new element on. Its settings are applied first, then the other inputs override them.")
        };

        protected override IReadOnlyList<Field> Fields => FieldDefinitions;

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.CreateArcs;

        public override Guid ComponentGuid =>
            new Guid("8ee9327e-6cf9-4c9e-8951-428dae0a4030");
    }
}
