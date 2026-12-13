using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of RecreateWindows.
    public class RecreateWindowsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "RecreateWindows";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "windows",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The window to recreate."),
                SchemaParameter.Field(
                    "ownerWallId",
                    "OwnerWallGuids",
                    SchemaKind.Guid,
                    "The wall to place the new window in, as CreateWindows takes it: a wall that is not polygonal. " +
                        "It may also be the window's own wall."),
                SchemaParameter.Field(
                    "centerOffset",
                    "CenterOffsets",
                    SchemaKind.Number,
                    "Optional position of the center of the new window along the wall, from the wall's beginning " +
                        "(API_WindowType::objLoc), as CreateWindows and ModifyWindows take it and GetDetailsOfElements " +
                        "returns it. When omitted, the old window's centerOffset is kept.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "results",
                    "oldElementId",
                    "OldElementGuids",
                    SchemaKind.Guid,
                    "The old element, which was deleted."),
                SchemaParameter.ItemField(
                    "results",
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The new element."),
                SchemaParameter.ItemField(
                    "results",
                    "notCarriedOver",
                    "NotCarriedOver_JSON",
                    SchemaKind.Json,
                    "What was linked to the old element and could not be moved to the new one. Only the dimensions " +
                        "of the current database (the active window) are listed. As JSON."),
                SchemaParameter.ItemField(
                    "results",
                    "error",
                    "ErrorMessages",
                    SchemaKind.Error,
                    "Error message of each item (empty when it succeeded).")
            });

        public RecreateWindowsComponent()
            : base(
                "RecreateWindows",
                "Recreates Window elements in another wall (ownerWallId, optionally at a new centerOffset along " +
                "it), because Archicad does not move a window into another wall through ACAPI_Element_Change: it " +
                "keeps its owner (seen in Archicad 29). The new window is created as CreateWindows creates one, " +
                "from the Window tool defaults with the tool's marker, with the old window's settings (size, " +
                "sill, anchor, reveal, sides, pens, line types, surfaces and the rest of API_WindowType), " +
                "library part and GDL parameters, layer and renovation status; its marker gets the old marker's " +
                "parameters when both are of the same marker library part. It also gets the old window's Element " +
                "ID, classifications, element categories and property values, and the old window is then " +
                "deleted. Each window is recreated in its own undo step, and when any step fails nothing is " +
                "changed for that window. The new window has a new GUID: the result maps the old GUID to the new " +
                "one and lists what could not be carried over (labels, dimensions of the current database that " +
                "measured the old window, group).",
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
            Properties.Resources.RecreateWindows;

        public override Guid ComponentGuid =>
            new Guid("fbfee010-7486-4906-9139-f50117894ebc");
    }
}
