using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.RevisionComponents
{
    // Written by tools/new_gh_component.py from the schemas of ModifyChangeMarkers.
    public class ModifyChangeMarkersComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "ModifyChangeMarkers";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "changeMarkersWithDetails",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The Change Marker to change, as CreateChangeMarkers or GetElementsByType returns it."),
                SchemaParameter.Field(
                    "markerComponent",
                    "MarkerComponents",
                    SchemaKind.Text,
                    "Which parts the marker shows. A new marker gets HeadAndCloud when it is left out. One of: " +
                        "HeadOnly, CloudOnly, HeadAndCloud.",
                    optional: true),
                SchemaParameter.Field(
                    "changeId",
                    "ChangeIds",
                    SchemaKind.Text,
                    "The ID of the Change the marker is linked to. Without createChange it must be the ID of an " +
                        "existing Change (GetRevisionChanges). A new marker created without it is not linked to any " +
                        "Change.",
                    optional: true),
                SchemaParameter.Field(
                    "createChange",
                    "CreateChange",
                    SchemaKind.Boolean,
                    "True: Archicad creates a new Change with changeId and changeDescription, and links the marker " +
                        "to it. A Change with the same ID must not exist yet. Default: false.",
                    optional: true),
                SchemaParameter.Field(
                    "changeDescription",
                    "ChangeDescriptions",
                    SchemaKind.Text,
                    "The description (short name) of the new Change. Only with createChange: the description of an " +
                        "existing Change cannot be changed.",
                    optional: true),
                SchemaParameter.Field(
                    "angle",
                    "Angles",
                    SchemaKind.Number,
                    "The rotation angle of the marker head in radians (API_ChangeMarkerType::angle), as " +
                        "GetDetailsOfElements returns it. A new marker gets the angle of the Change Marker tool defaults " +
                        "when it is left out.",
                    optional: true),
                SchemaParameter.Field(
                    "horizontalMarker",
                    "HorizontalMarker",
                    SchemaKind.Boolean,
                    "Whether the marker head is always horizontal (API_ChangeMarkerType::horizontalMarker), as " +
                        "GetDetailsOfElements returns it. A new marker gets the setting of the Change Marker tool " +
                        "defaults when it is left out.",
                    optional: true),
                SchemaParameter.Field(
                    "linkType",
                    "LinkTypes",
                    SchemaKind.Text,
                    "Unlinked removes the link of the marker to its Change (the Change stays in the project); it " +
                        "cannot be given with changeId or createChange. Linked links the marker to the Change of " +
                        "changeId, which it needs; changeId alone does the same. One of: Linked, Unlinked.",
                    optional: true),
                SchemaParameter.Field(
                    "position",
                    "Positions",
                    SchemaKind.Point2D,
                    "The new point the Change Marker points to. Only for a marker without a cloud polygon, the only " +
                        "case in which Archicad takes it (ACAPI_Element_Change); every marker CreateChangeMarkers makes " +
                        "has a polygon, so it is refused for those.",
                    optional: true),
                SchemaParameter.Field(
                    "markerPosition",
                    "MarkerPositions",
                    SchemaKind.Point2D,
                    "The new position of the marker head, as CreateChangeMarkers takes it. Refused for a marker " +
                        "without a head (markerComponent CloudOnly).",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.Value(
                    "executionResults",
                    "ErrorMessages",
                    SchemaKind.ErrorMessages,
                    "Error message of each item (empty when the operation succeeded on it).")
            });

        public ModifyChangeMarkersComponent()
            : base(
                "ModifyChangeMarkers",
                "Changes existing Change Markers (revision clouds) with the keys CreateChangeMarkers takes and " +
                "GetDetailsOfElements returns: the Change the marker is linked to (an existing Change by its ID, " +
                "a new Change made with createChange, or no Change with linkType Unlinked), the marker " +
                "components, the angle and always-horizontal setting of the marker head, the position of the " +
                "marker head (markerPosition), and the point a marker without a cloud polygon points to " +
                "(position). Only the given settings are changed. The cloud polygon cannot be changed, as " +
                "Archicad keeps it: delete the marker and create it again. The marker is read back, so a value " +
                "Archicad did not keep is reported as a failure.",
                GroupNames.Revision)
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
            Properties.Resources.ModifyChangeMarkers;

        public override Guid ComponentGuid =>
            new Guid("db364dff-b65b-4771-83d0-6a128891c128");
    }
}
