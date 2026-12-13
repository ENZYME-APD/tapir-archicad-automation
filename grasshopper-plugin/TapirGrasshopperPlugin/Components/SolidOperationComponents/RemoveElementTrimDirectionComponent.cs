using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.SolidOperationComponents
{
    // Written by tools/new_gh_component.py from the schemas of RemoveElementTrimDirection.
    public class RemoveElementTrimDirectionComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "RemoveElementTrimDirection";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "elementPairs",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The trimmed element, whose trim by the trimming element is removed."),
                SchemaParameter.Field(
                    "trimmingElementId",
                    "TrimmingElementGuids",
                    SchemaKind.Guid,
                    "The roof or shell that trims the element. When the element trims it too, that direction is " +
                        "kept.")
            },
            new[]
            {
                SchemaParameter.Value(
                    "executionResults",
                    "ErrorMessages",
                    SchemaKind.ErrorMessages,
                    "Error message of each item (empty when the operation succeeded on it).")
            });

        public RemoveElementTrimDirectionComponent()
            : base(
                "RemoveElementTrimDirection",
                "Removes one direction of a trim: the trim of an element by a roof or shell, keeping the other " +
                "direction when the two trim each other (two roofs or shells). The Archicad API can only remove " +
                "both directions at once, so the command reads the other direction and its trim type, removes " +
                "the trim and trims the other direction again, in one undo step, and reads the result back. A " +
                "pair whose element is not trimmed by its trimming element fails without changing anything; when " +
                "Archicad fails to remove or trim again, the whole call is undone.",
                GroupNames.ElementSolidOperations)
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
            Properties.Resources.RemoveElementTrimDirection;

        public override Guid ComponentGuid =>
            new Guid("bdf8318b-1bc3-4f97-96d1-c88a21ed60a5");
    }
}
