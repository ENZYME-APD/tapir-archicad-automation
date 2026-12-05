using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of RecreateDoors.
    public class RecreateDoorsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "RecreateDoors";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "doors",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The door to recreate."),
                SchemaParameter.Field(
                    "ownerWallId",
                    "OwnerWallGuids",
                    SchemaKind.Guid,
                    "The wall to place the new door in, as CreateDoors takes it: a wall that is not polygonal. It " +
                        "may also be the door's own wall."),
                SchemaParameter.Field(
                    "centerOffset",
                    "CenterOffsets",
                    SchemaKind.Number,
                    "Optional position of the center of the new door along the wall, from the wall's beginning " +
                        "(API_WindowType::objLoc), as CreateDoors and ModifyDoors take it and GetDetailsOfElements " +
                        "returns it. When omitted, the old door's centerOffset is kept.",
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

        public RecreateDoorsComponent()
            : base(
                "RecreateDoors",
                "Recreates Door elements in another wall (ownerWallId, optionally at a new centerOffset along " +
                "it), because Archicad does not move a door into another wall through ACAPI_Element_Change: it " +
                "keeps its owner (seen in Archicad 29). The new door is created as CreateDoors creates one, from " +
                "the Door tool defaults with the tool's marker, with the old door's settings (size, sill, " +
                "anchor, reveal, sides, pens, line types, surfaces and the rest of API_DoorType), library part " +
                "and GDL parameters, layer and renovation status; its marker gets the old marker's parameters " +
                "when both are of the same marker library part. It also gets the old door's Element ID, " +
                "classifications, element categories and property values, and the old door is then deleted. Each " +
                "door is recreated in its own undo step, and when any step fails nothing is changed for that " +
                "door. The new door has a new GUID: the result maps the old GUID to the new one and lists what " +
                "could not be carried over (labels, dimensions of the current database that measured the old " +
                "door, group).",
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
            Properties.Resources.RecreateDoors;

        public override Guid ComponentGuid =>
            new Guid("49c0b20f-6246-4be9-a081-842c41126220");
    }
}
