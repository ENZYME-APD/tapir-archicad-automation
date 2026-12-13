using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of SetFieldsOfElementDefaults.
    public class SetFieldsOfElementDefaultsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "SetFieldsOfElementDefaults";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "fieldsOfElementDefaults",
            new[]
            {
                SchemaParameter.Field(
                    "elementType",
                    "ElementTypes",
                    SchemaKind.Text,
                    "The type of an element."),
                SchemaParameter.Field(
                    "fields",
                    "Fields_JSON",
                    SchemaKind.Json,
                    "The new value of each field, by its path (see GetElementFieldDefinitions), e.g. {\"thickness\": " +
                        "0.25, \"height\": 2.7, \"cutFillPen\": {\"hasValue\": true, \"value\": 5}}. Only these fields " +
                        "change: they are written with ACAPI_Element_ChangeDefaults and a mask of exactly their bytes, " +
                        "then read back. As JSON."),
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

        public SetFieldsOfElementDefaultsComponent()
            : base(
                "SetFieldsOfElementDefaults",
                "Writes fields of the tool defaults of element types by their path in the element's struct in " +
                "the Archicad API (see GetElementFieldDefinitions), with ACAPI_Element_ChangeDefaults and a mask " +
                "of exactly the given fields: the elements created afterwards get them. Like the settings " +
                "dialogs of the tools, it is not undoable. Each value is read back afterwards: one Archicad did " +
                "not keep is reported as a failure that names the field and the value Archicad kept. A change " +
                "Archicad refuses can still have written some of the given fields (seen with libInd, the library " +
                "part, which Archicad refuses in the tool defaults): the failure names them.",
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
            Properties.Resources.SetFieldsOfElementDefaults;

        public override Guid ComponentGuid =>
            new Guid("1ebea2c3-4c8a-4365-bc54-6b9cfc048765");
    }
}
