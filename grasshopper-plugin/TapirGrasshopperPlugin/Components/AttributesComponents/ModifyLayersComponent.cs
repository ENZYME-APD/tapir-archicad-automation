using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.AttributesComponents
{
    // Written by tools/new_gh_component.py from the schemas of ModifyLayers.
    public class ModifyLayersComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "ModifyLayers";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "layers",
            new[]
            {
                SchemaParameter.Field(
                    "attributeId",
                    "AttributeGuids",
                    SchemaKind.Guid,
                    "Identifier of the existing Layer to change."),
                SchemaParameter.Field(
                    "name",
                    "Names",
                    SchemaKind.Text,
                    "New name. It must not be empty, and no other Layer may have it.",
                    optional: true),
                SchemaParameter.Field(
                    "isHidden",
                    "IsHidden",
                    SchemaKind.Boolean,
                    "Hide/Show.",
                    optional: true),
                SchemaParameter.Field(
                    "isLocked",
                    "IsLocked",
                    SchemaKind.Boolean,
                    "Lock/Unlock.",
                    optional: true),
                SchemaParameter.Field(
                    "isWireframe",
                    "IsWireframe",
                    SchemaKind.Boolean,
                    "Force the model to wireframe.",
                    optional: true),
                SchemaParameter.Field(
                    "intersectionGroupNr",
                    "IntersectionGroupNrs",
                    SchemaKind.Integer,
                    "Intersection group. Elements on layers having the same group will be intersected.",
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

        public ModifyLayersComponent()
            : base(
                "ModifyLayers",
                "Changes the given settings of existing layers: shown or hidden, locked, wireframe, the " +
                "intersection group and the name. Only the given fields of a layer are changed; every other " +
                "setting is kept, so unlike CreateLayers with overwriteExisting the whole layer need not be " +
                "given. Archicad keeps the shown, locked and wireframe state of a layer per open window; like " +
                "CreateLayers, this changes it in the current window. A name must not be empty or used by " +
                "another layer, and the built-in Archicad Layer cannot be renamed. Each layer gets its own " +
                "execution result. In a Teamwork project the LayerSettingsDialog lockable object set must be " +
                "reserved first (see ReserveLockableObjectSet).",
                GroupNames.Attributes)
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
            Properties.Resources.ModifyLayers;

        public override Guid ComponentGuid =>
            new Guid("cd20e9a3-e8e6-47f4-920b-2849d6263fa0");
    }
}
