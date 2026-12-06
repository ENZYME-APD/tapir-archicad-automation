using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.GeneralComponents
{
    // Written by tools/new_gh_component.py from the schemas of ExecuteCommands.
    public class ExecuteCommandsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "ExecuteCommands";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "commands",
            new[]
            {
                SchemaParameter.Field(
                    "command",
                    "Commands",
                    SchemaKind.Text,
                    "The name of the Tapir command. Only these commands can run in a batch for now; others are " +
                        "refused before anything runs."),
                SchemaParameter.Field(
                    "parameters",
                    "Parameters_JSON",
                    SchemaKind.Json,
                    "The parameters of the command, as it takes them on its own. They are checked against the " +
                        "command's input schema before anything runs. A top-level databaseId is not accepted in a batch. " +
                        "As JSON.",
                    optional: true),
                SchemaParameter.Value(
                    "undoName",
                    "UndoName",
                    SchemaKind.Text,
                    "The name of the undo step in Archicad's Edit menu. Default: Execute Commands.",
                    optional: true),
                SchemaParameter.Value(
                    "dryRun",
                    "DryRun",
                    SchemaKind.Boolean,
                    "If true, the batch runs every command as a real run does, returns their answers, and then " +
                        "Archicad rolls back everything it did, as after a failed command, and puts the tool defaults " +
                        "back: the answers show what the batch would do, and the project is left unchanged, with no undo " +
                        "step. The elements and attributes the answers name no longer exist afterwards. Default is false.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.Value(
                    "success",
                    "Success",
                    SchemaKind.Boolean,
                    "True when every command ran without an error: their changes are kept, as one undo step (on a " +
                        "dry run: every command would succeed, and the changes were rolled back). False when the batch " +
                        "was refused before anything ran, or a command failed and Archicad rolled back everything the " +
                        "batch did."),
                SchemaParameter.ItemField(
                    "results",
                    "command",
                    "Commands",
                    SchemaKind.Text,
                    "The name of the command."),
                SchemaParameter.ItemField(
                    "results",
                    "response",
                    "Response_JSON",
                    SchemaKind.Json,
                    "The command's answer, as it gives it on its own. As JSON."),
                SchemaParameter.Value(
                    "failure",
                    "Failure_JSON",
                    SchemaKind.Json,
                    "Only when success is false: which command failed or was refused, and why. As JSON."),
                SchemaParameter.Value(
                    "rolledBack",
                    "RolledBack",
                    SchemaKind.Boolean,
                    "When success is false, or on a dry run: true when commands had run and Archicad rolled back " +
                        "everything they did (and the tool defaults were put back), false when nothing ran."),
                SchemaParameter.Value(
                    "dryRun",
                    "DryRun",
                    SchemaKind.Boolean,
                    "Present, and true, only in the response of a dry run (the dryRun input was true): nothing was " +
                        "changed in the project.")
            });

        public ExecuteCommandsComponent()
            : base(
                "ExecuteCommands",
                "Runs several Tapir commands, in order, as one undo step: one Undo in Archicad takes them all " +
                "back. When one of them fails (an error, an item that was not created, or an execution result " +
                "with success false), the batch stops and Archicad rolls back everything it did, so a failure " +
                "never leaves a half-done result; the tool defaults a command changed (for a favoriteName) are " +
                "put back too. Every command's parameters are checked against its own input schema before " +
                "anything runs. With dryRun the batch runs and answers as a real run does and is then rolled " +
                "back the same way, so a script or an AI assistant can show what it would change before it " +
                "changes anything. Only the element create, modify, move and delete commands, the layer commands " +
                "and the property and classification commands listed in its schema can run in a batch for now, " +
                "without a databaseId. Rollback was tested in Archicad 27 and 29 for elements, layers, property " +
                "groups and values, classifications and navigator items; the classification, property and " +
                "category defaults a favorite sets are not put back, as when the command runs on its own. " +
                "Element change notifications may also report elements a rolled-back batch created.",
                GroupNames.General)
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
            Properties.Resources.ExecuteCommands;

        public override Guid ComponentGuid =>
            new Guid("ce7bca3e-eb56-4e32-86d4-7710911e6f72");
    }
}
