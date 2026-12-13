using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ProjectComponents
{
    // Written by tools/new_gh_component.py from the schemas of MergeFile.
    public class MergeFileComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "MergeFile";

        private static readonly SchemaCommand Command = new SchemaCommand(
            null,
            new[]
            {
                SchemaParameter.Value(
                    "sourceLocation",
                    "SourceLocation",
                    SchemaKind.Text,
                    "Absolute path of the file to merge: an Archicad project (.pln, .pla) or module (.mod). It " +
                        "cannot be a file the project already hotlinks: breaking that hotlink would turn its placed " +
                        "instances into ordinary elements too."),
                SchemaParameter.Value(
                    "origin",
                    "Origin",
                    SchemaKind.Point3D,
                    "Optional. Where the origin of the file lands in the project. Defaults to the project origin; if " +
                        "z is omitted, it is 0.",
                    optional: true),
                SchemaParameter.Value(
                    "rotationAngle",
                    "RotationAngle",
                    SchemaKind.Number,
                    "Optional rotation about the origin, counter-clockwise, in radians. Defaults to 0.",
                    optional: true),
                SchemaParameter.Value(
                    "mirrored",
                    "Mirrored",
                    SchemaKind.Boolean,
                    "Optional. Reflects the file's local X axis before the rotation. Defaults to false.",
                    optional: true),
                SchemaParameter.Value(
                    "floorIndex",
                    "FloorIndex",
                    SchemaKind.Integer,
                    "Optional story of the project that the story with index 0 of the file goes to; the other " +
                        "stories of the file follow it. Defaults to 0, so each story of the file goes to the story with " +
                        "the same index.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "elements",
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The identifier of an element.")
            });

        public MergeFileComponent()
            : base(
                "MergeFile",
                "Merges an Archicad project or module file into the model, as File > Interoperability > Merge " +
                "does, at an origin, rotation and mirroring, each story of the file on the story with the same " +
                "index (or from floorIndex on). The Archicad API has no merge, so the file is placed as a " +
                "hotlink and the hotlink is broken, in one undo step, and the elements that are new afterwards " +
                "are returned; Archicad leaves them grouped together. A file the project already hotlinks is " +
                "refused, because breaking would break that hotlink too.",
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
            Properties.Resources.MergeFile;

        public override Guid ComponentGuid =>
            new Guid("db9ef9ed-7f8c-43ab-80d6-496bda698e8c");
    }
}
