using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of GetRailingSegmentPatterns.
    public class GetRailingSegmentPatternsComponent : ArchicadAccessorComponent
    {
        public override string CommandName => "GetRailingSegmentPatterns";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "elements",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The identifier of an element.")
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "railings",
                    "segments",
                    "Segments_JSON",
                    SchemaKind.Json,
                    "The segments of the railing, in the order of GetDetailsOfElements' segments. As JSON."),
                SchemaParameter.ItemField(
                    "railings",
                    "error",
                    "ErrorMessages",
                    SchemaKind.Error,
                    "Error message of each item (empty when it succeeded).")
            });

        public GetRailingSegmentPatternsComponent()
            : base(
                "GetRailingSegmentPatterns",
                "Gets the pattern of each segment of the given railings, telling the entry apart from its " +
                "instances: the entry is the segment's pattern settings (distribution, panel, baluster set with " +
                "its spacing, baluster and inner post) that Archicad generates the pattern from, the instances " +
                "are the RailingPattern, RailingPanel, RailingBalusterSet and RailingInnerPost subelements it " +
                "generated for the segment, whose own settings GetDetailsOfElements reads. Read only.",
                GroupNames.ElementDetails)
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
            Properties.Resources.GetRailingSegmentPatterns;

        public override Guid ComponentGuid =>
            new Guid("0dbfa91f-d7f7-4e61-80f0-f0d7bbe5e4ff");
    }
}
