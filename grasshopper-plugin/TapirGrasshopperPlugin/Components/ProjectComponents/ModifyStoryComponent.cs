using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ProjectComponents
{
    // Written by tools/new_gh_component.py from the schemas of ModifyStory.
    public class ModifyStoryComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "ModifyStory";

        private static readonly SchemaCommand Command = new SchemaCommand(
            null,
            new[]
            {
                SchemaParameter.Value(
                    "storyIndex",
                    "StoryIndex",
                    SchemaKind.Integer,
                    "The index of the story to modify (see GetStories)."),
                SchemaParameter.Value(
                    "name",
                    "Name",
                    SchemaKind.Text,
                    "The new name of the story.",
                    optional: true),
                SchemaParameter.Value(
                    "level",
                    "Level",
                    SchemaKind.Number,
                    "The new level of the story. Only this story moves: the story below gets taller or shorter, and " +
                        "the stories above stay where they are unless height is given too. It must stay above the level " +
                        "of the story below, and, without height, below the level of the story above. On the top story " +
                        "without height its top stays where it is: moving it up makes it shorter by as much, and moving " +
                        "it down taller.",
                    optional: true),
                SchemaParameter.Value(
                    "height",
                    "Height",
                    SchemaKind.Number,
                    "The new height of the story, greater than zero. As in Archicad's Story Settings dialog, every " +
                        "story above moves up or down with the top of this story and keeps its height.",
                    optional: true),
                SchemaParameter.Value(
                    "dispOnSections",
                    "DispOnSections",
                    SchemaKind.Boolean,
                    "Whether the level line of the story appears on sections and elevations.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.Value(
                    "story",
                    "Story_JSON",
                    SchemaKind.Json,
                    "The modified story, as GetStories reports it after the change. As JSON.")
            });

        public ModifyStoryComponent()
            : base(
                "ModifyStory",
                "Changes the name, level, height or level line display of one story, and returns the story as " +
                "GetStories reports it. It never adds or deletes a story. level moves only this story; height " +
                "moves every story above with the top of this one, as in Archicad's Story Settings dialog. The " +
                "elements of a moved story move with it. It works from any window: Archicad changes stories only " +
                "in the floor plan, so the floor plan is brought to the front for the change and the window that " +
                "was in front is put back afterwards.",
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
            Properties.Resources.ModifyStory;

        public override Guid ComponentGuid =>
            new Guid("6f3b12aa-dc00-4028-9204-98cc4578eb03");
    }
}
