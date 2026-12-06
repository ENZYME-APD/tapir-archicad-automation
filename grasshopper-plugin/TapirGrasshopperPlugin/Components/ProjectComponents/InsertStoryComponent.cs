using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ProjectComponents
{
    // Written by tools/new_gh_component.py from the schemas of InsertStory.
    public class InsertStoryComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "InsertStory";

        private static readonly SchemaCommand Command = new SchemaCommand(
            null,
            new[]
            {
                SchemaParameter.Value(
                    "storyIndex",
                    "StoryIndex",
                    SchemaKind.Integer,
                    "The index of an existing story (see GetStories) next to which the new story is inserted."),
                SchemaParameter.Value(
                    "position",
                    "Position",
                    SchemaKind.Text,
                    "Whether the new story is inserted directly above or directly below the story of storyIndex. One " +
                        "of: Above, Below."),
                SchemaParameter.Value(
                    "name",
                    "Name",
                    SchemaKind.Text,
                    "The name of the new story. Default is an empty name.",
                    optional: true),
                SchemaParameter.Value(
                    "height",
                    "Height",
                    SchemaKind.Number,
                    "The height of the new story, greater than zero. Default is the height of the story of " +
                        "storyIndex.",
                    optional: true),
                SchemaParameter.Value(
                    "dispOnSections",
                    "DispOnSections",
                    SchemaKind.Boolean,
                    "Whether the level line of the new story appears on sections and elevations. Default is what " +
                        "Archicad gives a new story.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.Value(
                    "story",
                    "Story_JSON",
                    SchemaKind.Json,
                    "The new story, as GetStories reports it after the insertion. As JSON.")
            });

        public InsertStoryComponent()
            : base(
                "InsertStory",
                "Inserts one new story directly above or below an existing story, with its name, height and " +
                "level line display, and returns the new story as GetStories reports it. Other stories are never " +
                "deleted; their indices and levels can change with the insertion as in Archicad's Story Settings " +
                "dialog, so read them again with GetStories.",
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
            Properties.Resources.InsertStory;

        public override Guid ComponentGuid =>
            new Guid("f7987f88-872b-4daa-abd8-bb2a59398c28");
    }
}
