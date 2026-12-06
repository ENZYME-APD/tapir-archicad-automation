using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of ModifyCurtainWallPanels.
    public class ModifyCurtainWallPanelsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "ModifyCurtainWallPanels";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "panelsWithDetails",
            new[]
            {
                SchemaParameter.Field(
                    "panelId",
                    "PanelGuids",
                    SchemaKind.Guid,
                    "The identifier of an element."),
                SchemaParameter.Field(
                    "classIndex",
                    "ClassIndexes",
                    SchemaKind.Integer,
                    "The panel class to assign, numbered as Archicad numbers them (as in the cells of " +
                        "CreateCurtainWalls): 1 is the first panel class of the owner curtain wall (as listed in its " +
                        "Curtain Wall Settings), 2 the second and so on. The panel takes the settings of the class: its " +
                        "thickness, surfaces, building material, cut line and panel type (generic or GDL object). " +
                        "GetDetailsOfElements returns the classIndex and className of a panel.",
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

        public ModifyCurtainWallPanelsComponent()
            : base(
                "ModifyCurtainWallPanels",
                "Assigns a panel class to single Curtain Wall Panels by their GUID; the panel takes the settings " +
                "of the class (thickness, surfaces, building material, cut line, panel type). " +
                "ACAPI_Element_Change does not take a panel on its own, so the change is written through the " +
                "memo of the owner curtain wall, and read back to check that Archicad applied it.",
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
            Properties.Resources.ModifyCurtainWallPanels;

        public override Guid ComponentGuid =>
            new Guid("84fadefe-1375-4d72-b9c5-b542a1220730");
    }
}
