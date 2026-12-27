using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.NavigatorComponents
{
    // Written by tools/new_gh_component.py from the schemas of ModifyCameraSets.
    public class ModifyCameraSetsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "ModifyCameraSets";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "cameraSets",
            new[]
            {
                SchemaParameter.Field(
                    "cameraSetElementId",
                    "CameraSetElementGuids",
                    SchemaKind.Guid,
                    "The Camera Set, as GetCameras or CreateCameraSets returns it."),
                SchemaParameter.Field(
                    "name",
                    "Names",
                    SchemaKind.Text,
                    "The new name of the Camera Set, as the navigator shows it.",
                    optional: true),
                SchemaParameter.Field(
                    "isActive",
                    "IsActive",
                    SchemaKind.Boolean,
                    "true makes the set the active Camera Set, and the one active before is no longer active. When " +
                        "Archicad does not take the set's active flag, the set is made active through the 3D projection " +
                        "settings, so a perspective 3D window then shows the view of the set's active camera (or its " +
                        "first one). false is refused: one set is always the active one, so make another set active " +
                        "instead.",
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

        public ModifyCameraSetsComponent()
            : base(
                "ModifyCameraSets",
                "Renames Camera Sets (camera paths) and makes one of them the active Camera Set (isActive true); " +
                "the set active before is then no longer active. Values not given are kept.",
                GroupNames.Navigator)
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
            Properties.Resources.ModifyCameraSets;

        public override Guid ComponentGuid =>
            new Guid("7f0b47d5-be2f-4788-8195-9ff3b41b7d7c");
    }
}
