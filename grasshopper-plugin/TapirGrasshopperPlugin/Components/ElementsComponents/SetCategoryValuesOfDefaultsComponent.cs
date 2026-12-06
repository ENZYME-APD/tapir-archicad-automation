using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of SetCategoryValuesOfDefaults.
    public class SetCategoryValuesOfDefaultsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "SetCategoryValuesOfDefaults";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "categoryValues",
            new[]
            {
                SchemaParameter.Value(
                    "elementTypes",
                    "ElementTypes",
                    SchemaKind.Text,
                    "The element types whose tool defaults (the settings new elements get) are set.",
                    list: true),
                SchemaParameter.Field(
                    "type",
                    "Types",
                    SchemaKind.Text,
                    "The type of an element category. The names of the categories and of their values are localized, " +
                        "so scripts should select a category by this type and a value by its categoryValueId, never by " +
                        "name. BRI is available only in the German localized version of Archicad. One of: " +
                        "StructuralFunction, Position, RenovationStatus, RenovationFilter, BRI."),
                SchemaParameter.Field(
                    "categoryValueId",
                    "CategoryValueGuids",
                    SchemaKind.Guid,
                    "A value of the category given by type, as GetElementCategories lists them."),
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
                    "dryRun",
                    "DryRun",
                    SchemaKind.Boolean,
                    "Present, and true, only in the response of a dry run (the dryRun input was true): nothing was " +
                        "changed in the project."),
                SchemaParameter.Value(
                    "executionResults",
                    "ErrorMessages",
                    SchemaKind.ErrorMessages,
                    "Error message of each item (empty when the operation succeeded on it).")
            });

        public SetCategoryValuesOfDefaultsComponent()
            : base(
                "SetCategoryValuesOfDefaults",
                "Sets the category values (Structural Function, Position, Renovation Status ...) of the tool " +
                "defaults of the given element types: the values new elements of the type get, as the Renovation " +
                "palette does for the Renovation Status. Every given category value is set for every given " +
                "element type, in a single undoable step, and read back. The value must belong to the given " +
                "category, as GetElementCategories lists them. The executionResults have one item per element " +
                "type and category value: for each element type, in the order of the input, one per item of " +
                "categoryValues, in their order. An element type without that category, or a value Archicad did " +
                "not keep, gets a failed execution result. The names are localized: use the type and the " +
                "categoryValueId in scripts. With dryRun true nothing is changed and no undo step is created: " +
                "the response has dryRun set to true, and each item that passes the checks made before writing " +
                "gets wouldChange, with the default's value in the category now (oldValue) and the value a real " +
                "run would set (newValue).",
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
            Properties.Resources.SetCategoryValuesOfDefaults;

        public override Guid ComponentGuid =>
            new Guid("f5150b54-6ad1-4482-a0d6-dd9453371c83");
    }
}
