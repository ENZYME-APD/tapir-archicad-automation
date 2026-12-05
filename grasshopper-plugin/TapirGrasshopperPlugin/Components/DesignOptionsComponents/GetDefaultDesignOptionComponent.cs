using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.DesignOptionsComponents
{
    // Written by tools/new_gh_component.py from the schemas of GetDefaultDesignOption.
    public class GetDefaultDesignOptionComponent : ArchicadAccessorComponent
    {
        public override string CommandName => "GetDefaultDesignOption";

        private static readonly SchemaCommand Command = new SchemaCommand(
            null,
            null,
            new[]
            {
                SchemaParameter.Value(
                    "isMainModel",
                    "IsMainModel",
                    SchemaKind.Boolean,
                    "True when new elements go to the Main Model, false when they go to designOption."),
                SchemaParameter.Value(
                    "designOption",
                    "DesignOption_JSON",
                    SchemaKind.Json,
                    "The default design option, which new elements go to. Only present when isMainModel is false. As " +
                        "JSON.")
            });

        public GetDefaultDesignOptionComponent()
            : base(
                "GetDefaultDesignOption",
                "Retrieves which design option, or the Main Model, is the default that new elements go to. The " +
                "Archicad API has no function for it, so in a project with design options the command creates a " +
                "temporary slab in the floor plan, reads its design option, moves it to the Main Model and " +
                "deletes it (without design options the answer is the Main Model and nothing is created). " +
                "Archicad puts a new element into the default design option only when the undo step that created " +
                "it ends, so this takes two undo steps, creating and removing the slab, which together leave the " +
                "project as it was. Needs a window where design options can be edited. Available from Archicad " +
                "29.",
                GroupNames.DesignOptions)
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
            Properties.Resources.GetDefaultDesignOption;

        public override Guid ComponentGuid =>
            new Guid("1ff96827-4268-40ee-b18e-dee7116e3667");
    }
}
