using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of SetElementFields.
    public class SetElementFieldsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "SetElementFields";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "elementsWithFields",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The identifier of an element."),
                SchemaParameter.Field(
                    "fields",
                    "Fields_JSON",
                    SchemaKind.Json,
                    "The new value of each field, by its path (see GetElementFieldDefinitions), e.g. " +
                        "{\"note.noteFont\": 3, \"note.frame\": true, \"note.contentUStr\": \"A\"}, or {\"refMat\": " +
                        "{\"hasValue\": true, \"value\": 12}} for a wall. Only these fields change: they are written " +
                        "with ACAPI_Element_Change and a mask of exactly their bytes, then read back. As JSON."),
                SchemaParameter.Value(
                    "dryRun",
                    "DryRun",
                    SchemaKind.Boolean,
                    "If true, the command makes all the checks of a real run and resolves the same targets, with the " +
                        "same errors, but changes nothing in the project and creates no undo step. The response is that " +
                        "of a real run with \"dryRun\": true added, and says for each target what the real run would do. " +
                        "Default is false.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.Value(
                    "executionResults",
                    "ErrorMessages",
                    SchemaKind.ErrorMessages,
                    "Error message of each item (empty when the operation succeeded on it)."),
                SchemaParameter.Value(
                    "dryRun",
                    "DryRun",
                    SchemaKind.Boolean,
                    "Present, and true, only in the response of a dry run (the dryRun input was true): nothing was " +
                        "changed in the project.")
            });

        public SetElementFieldsComponent()
            : base(
                "SetElementFields",
                "Writes fields of elements by their path in the element's struct in the Archicad API (see " +
                "GetElementFieldDefinitions), with ACAPI_Element_Change and a mask of exactly the given fields, " +
                "in one undoable command. Each value is read back afterwards: one Archicad did not keep is " +
                "reported as a failure that names the field and the value Archicad kept. A refusal or a value " +
                "not kept also names the known condition behind it: the automatic story visibility " +
                "(isAutoOnStoryVisibility), an arrowhead size or pen Archicad does not take, linked arrowheads, " +
                "or a railing component Archicad generates from its node or segment.",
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
            Properties.Resources.SetElementFields;

        public override Guid ComponentGuid =>
            new Guid("8dc660e0-f8ab-4da7-9309-33606d96c0ca");
    }
}
