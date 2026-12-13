using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of ModifyHatches.
    public class ModifyHatchesComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "ModifyHatches";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "hatchesWithDetails",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The identifier of an element."),
                SchemaParameter.Field(
                    "coordinates",
                    "Coordinates_JSON",
                    SchemaKind.Json,
                    "The new outline of the hatch, replacing the whole polygon, as CreateHatches takes it. The first " +
                        "point may be repeated at the end, as in the closed outline GetDetailsOfElements returns; that " +
                        "last point is then ignored. Optional parameter. As JSON.",
                    optional: true),
                SchemaParameter.Field(
                    "arcs",
                    "Arcs_JSON",
                    SchemaKind.Json,
                    "The arcs of the new outline, with indices into coordinates. Only taken with coordinates; " +
                        "without it the new outline has straight edges only. As JSON.",
                    optional: true),
                SchemaParameter.Field(
                    "holes",
                    "Holes_JSON",
                    SchemaKind.Json,
                    "The holes of the new polygon, each with its polygonOutline and optional polygonArcs (arc " +
                        "indices are relative to the hole's own outline), in the format GetDetailsOfElements returns. " +
                        "Only taken with coordinates; without it the new polygon has no holes. As JSON.",
                    optional: true),
                SchemaParameter.Field(
                    "contourPenIndex",
                    "ContourPenIndexes",
                    SchemaKind.Integer,
                    "Optional pen index for the contour; 0 switches the contour off.",
                    optional: true),
                SchemaParameter.Field(
                    "contourLineTypeId",
                    "ContourLineTypeGuids",
                    SchemaKind.Guid,
                    "Optional line type of the contour.",
                    optional: true),
                SchemaParameter.Field(
                    "fillPenIndex",
                    "FillPenIndexes",
                    SchemaKind.Integer,
                    "Optional pen index for the fill. It switches off the RGB color of the fill foreground " +
                        "(foregroundColor), unless that is given too.",
                    optional: true),
                SchemaParameter.Field(
                    "fillBackgroundPenIndex",
                    "FillBackgroundPenIndexes",
                    SchemaKind.Integer,
                    "Optional pen index for the fill background; 0 makes the background transparent and -1 gives it " +
                        "the window background color. It switches off the RGB color of the fill background " +
                        "(backgroundColor), unless that is given too.",
                    optional: true),
                SchemaParameter.Field(
                    "foregroundColor",
                    "ForegroundColor_JSON",
                    SchemaKind.Json,
                    "Optional RGB color (components between 0.0 and 1.0) of the fill foreground, used instead of " +
                        "fillPenIndex. Takes precedence over fillPenIndex when both are given. The same format as the " +
                        "colors returned by GetZoneCategories and GetPenTables. As JSON.",
                    optional: true),
                SchemaParameter.Field(
                    "backgroundColor",
                    "BackgroundColor_JSON",
                    SchemaKind.Json,
                    "Optional RGB color (components between 0.0 and 1.0) of the fill background, used instead of " +
                        "fillBackgroundPenIndex. Takes precedence over fillBackgroundPenIndex when both are given. As " +
                        "JSON.",
                    optional: true),
                SchemaParameter.Field(
                    "fillId",
                    "FillGuids",
                    SchemaKind.Guid,
                    "Optional fill attribute. Given without buildingMaterialId, it makes the hatch a fill hatch; " +
                        "given with it, the hatch keeps its type (fill or building material) and both are written.",
                    optional: true),
                SchemaParameter.Field(
                    "buildingMaterialId",
                    "BuildingMaterialGuids",
                    SchemaKind.Guid,
                    "Optional building material attribute, whose cut fill the hatch shows. Given without fillId, it " +
                        "makes the hatch a building material hatch.",
                    optional: true),
                SchemaParameter.Field(
                    "roomSpecial",
                    "RoomSpecials",
                    SchemaKind.Integer,
                    "The percentage (1 to 100) of the hatch's area subtracted from the area of the zone it lies in " +
                        "(Subtract from zone area); a negative value switches it off.",
                    optional: true),
                SchemaParameter.Field(
                    "showArea",
                    "ShowArea",
                    SchemaKind.Boolean,
                    "Optional: show the area text of the hatch.",
                    optional: true),
                SchemaParameter.Field(
                    "fillOrientation",
                    "FillOrientation_JSON",
                    SchemaKind.Json,
                    "Optional orientation, origin and distortion of the fill pattern, as SetDetailsOfElements writes " +
                        "it. Omitted properties keep the current ones (the tool defaults for a new hatch). A given " +
                        "origin detaches the fill from the project origin, and a Global fill becomes Rotated unless a " +
                        "type is given as well. Archicad ignores the orientation of Solid fills. As JSON.",
                    optional: true),
                SchemaParameter.Field(
                    "fillCategory",
                    "FillCategories",
                    SchemaKind.Text,
                    "Optional fill category: Drafting, Cut or Cover. One of: Drafting, Cut, Cover.",
                    optional: true),
                SchemaParameter.Value(
                    "databaseId",
                    "DatabaseGuid",
                    SchemaKind.Guid,
                    "Optional database the hatches are in, e.g. a worksheet, a detail or a layout (see GetDatabases, " +
                        "or the databaseId CreateWorksheets and CreateDetails return), as CreateHatches takes it. The " +
                        "front window stays as it is: a worksheet or detail whose window was never opened is opened once " +
                        "on Archicad 27 and later, and the front window is brought back. Without it the hatches are " +
                        "looked for in the current database. If Archicad cannot switch to it, nothing is changed and the " +
                        "call fails.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.Value(
                    "executionResults",
                    "ErrorMessages",
                    SchemaKind.ErrorMessages,
                    "Error message of each item (empty when the operation succeeded on it).")
            });

        public ModifyHatchesComponent()
            : base(
                "ModifyHatches",
                "Changes existing Hatch (Fill) elements with the keys CreateHatches takes and " +
                "GetDetailsOfElements returns: the contour pen and line type, the fill pen and background pen or " +
                "their RGB colors, the fill or building material, the fill category, the fill orientation, the " +
                "area text and the percentage subtracted from the zone area, and the polygon (coordinates with " +
                "its arcs and holes, replaced as a whole; the hatch keeps its GUID). Only the given settings are " +
                "changed. With databaseId the hatches are looked for in that database, e.g. a worksheet, a " +
                "detail or a layout. The hatch is read back, so a value Archicad did not keep is reported as a " +
                "failure.",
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
            Properties.Resources.ModifyHatches;

        public override Guid ComponentGuid =>
            new Guid("7471ee55-1770-4a2f-8147-838da3c7b73e");
    }
}
