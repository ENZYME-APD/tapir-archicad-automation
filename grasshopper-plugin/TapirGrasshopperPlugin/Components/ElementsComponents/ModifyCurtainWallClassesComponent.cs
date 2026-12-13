using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of ModifyCurtainWallClasses.
    public class ModifyCurtainWallClassesComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "ModifyCurtainWallClasses";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "curtainWallsWithClasses",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The identifier of an element."),
                SchemaParameter.Field(
                    "frameClasses",
                    "FrameClasses_JSON",
                    SchemaKind.Json,
                    "Custom frame classes to change, each picked by classIndex or className (when both are given " +
                        "they must name the same class). As JSON.",
                    optional: true),
                SchemaParameter.Field(
                    "panelClasses",
                    "PanelClasses_JSON",
                    SchemaKind.Json,
                    "Panel classes to change, each picked by classIndex or className (when both are given they must " +
                        "name the same class). As JSON.",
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

        public ModifyCurtainWallClassesComponent()
            : base(
                "ModifyCurtainWallClasses",
                "Edits the frame and panel class defaults of Curtain Walls, picked by classIndex or className: " +
                "the frame contour of a custom frame class (a 60 mm frame is a1 and a2 of 0.03), and the " +
                "thickness and the outer, inner and edge surfaces of a panel class. The frames and panels of the " +
                "class take the new values. Written through the class memo of the curtain wall, as the DevKit's " +
                "Element_Test does, and read back; GetDetailsOfElements lists the classes of a curtain wall.",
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
            Properties.Resources.ModifyCurtainWallClasses;

        public override Guid ComponentGuid =>
            new Guid("06c3695a-2e79-421c-8f08-3d475b25a2a2");
    }
}
