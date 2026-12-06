using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.NavigatorComponents
{
    // Written by tools/new_gh_component.py from the schemas of CreateCameraSets.
    public class CreateCameraSetsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "CreateCameraSets";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "cameraSets",
            new[]
            {
                SchemaParameter.Field(
                    "name",
                    "Names",
                    SchemaKind.Text,
                    "The name of the new Camera Set, as the navigator shows it."),
                SchemaParameter.Field(
                    "isActive",
                    "IsActive",
                    SchemaKind.Boolean,
                    "If true, the new set becomes the active Camera Set, and the one active before is no longer " +
                        "active. Default is false.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "elements",
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The identifier of an element."),
                SchemaParameter.ItemField(
                    "elements",
                    "error",
                    "ErrorMessages",
                    SchemaKind.Error,
                    "Error message of each item (empty when it succeeded).")
            });

        public CreateCameraSetsComponent()
            : base(
                "CreateCameraSets",
                "Creates empty Camera Sets (camera paths) with the given names, and makes one the active Camera " +
                "Set when isActive is true. Returns their element ids, which GetCameras lists as " +
                "cameraSetElementId. Delete them with DeleteElements.",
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
            Properties.Resources.CreateCameraSets;

        public override Guid ComponentGuid =>
            new Guid("862d6aa4-d7c5-4568-b547-aee19676abc3");
    }
}
