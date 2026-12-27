using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ProjectComponents
{
    // Written by tools/new_gh_component.py from the schemas of DeleteStory.
    public class DeleteStoryComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "DeleteStory";

        private static readonly SchemaCommand Command = new SchemaCommand(
            null,
            new[]
            {
                SchemaParameter.Value(
                    "storyIndex",
                    "StoryIndex",
                    SchemaKind.Integer,
                    "The index of the story to delete (see GetStories)."),
                SchemaParameter.Value(
                    "deleteElements",
                    "DeleteElements",
                    SchemaKind.Boolean,
                    "Archicad deletes every element whose home story is the deleted story. Without true here, a " +
                        "story that is the home story of any element is not deleted, and the response says how many " +
                        "elements it has. Default is false.",
                    optional: true),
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
                    "success",
                    "Success",
                    SchemaKind.Boolean,
                    "Whether the story was deleted, or on a dry run, whether a real run would delete it."),
                SchemaParameter.Value(
                    "error",
                    "Error",
                    SchemaKind.Error,
                    "The error message, when the command failed."),
                SchemaParameter.Value(
                    "wouldDelete",
                    "WouldDelete",
                    SchemaKind.Boolean,
                    "Present, and true, on a dry run that a real run would delete the story."),
                SchemaParameter.Value(
                    "elementCount",
                    "ElementCount",
                    SchemaKind.Integer,
                    "The number of elements whose home story is the story (in the floor plan database): the elements " +
                        "deleted with it, or that kept it from being deleted. Absent when the story was not found."),
                SchemaParameter.Value(
                    "dryRun",
                    "DryRun",
                    SchemaKind.Boolean,
                    "Present, and true, only in the response of a dry run (the dryRun input was true): nothing was " +
                        "changed in the project.")
            });

        public DeleteStoryComponent()
            : base(
                "DeleteStory",
                "Deletes one story. Archicad deletes every element whose home story it is together with it, so a " +
                "story that is the home story of any element is only deleted with deleteElements: true; " +
                "otherwise it fails and gives the number of those elements. dryRun reports, without changing " +
                "anything, whether the story would be deleted and how many elements with it.",
                GroupNames.Project)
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
            Properties.Resources.DeleteStory;

        public override Guid ComponentGuid =>
            new Guid("421f1a9b-1040-4963-b943-ac40712acecf");
    }
}
