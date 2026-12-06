using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.RevisionComponents
{
    // Written by tools/new_gh_component.py from the schemas of CreateChangeMarkers.
    public class CreateChangeMarkersComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "CreateChangeMarkers";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "changeMarkersData",
            new[]
            {
                SchemaParameter.Field(
                    "polygon",
                    "Polygon_JSON",
                    SchemaKind.Json,
                    "The outline of the cloud: at least 3 points, straight edges only. A closing point that repeats " +
                        "the first one may be given. Needed for every marker component: a head-only marker keeps it as " +
                        "the area it marks, as Archicad's own example does. As JSON: one list of points per marker, " +
                        "e.g. [{\"x\": 20, \"y\": 20}, {\"x\": 24, \"y\": 20}, {\"x\": 24, \"y\": 23}]."),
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
                    "position",
                    "Positions",
                    SchemaKind.Point2D,
                    "The point the Change Marker points to. Default: the centre of the polygon's bounding box.",
                    optional: true),
                SchemaParameter.Field(
                    "markerPosition",
                    "MarkerPositions",
                    SchemaKind.Point2D,
                    "The position of the marker head. Default: position.",
                    optional: true),
                SchemaParameter.Field(
                    "layerIndex",
                    "LayerIndexes",
                    SchemaKind.Integer,
                    "Optional layer attribute index to place the marker on. It must be an existing, unlocked layer. " +
                        "When omitted the marker gets the layer of the Change Marker tool defaults.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "elements",
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The identifier of an element."),
                SchemaParameter.ItemField(
                    "elements",
                    "error",
                    "ErrorMessages",
                    SchemaKind.Error,
                    "Error message of each item (empty when it succeeded).")
            });

        public CreateChangeMarkersComponent()
            : base(
                "CreateChangeMarkers",
                "Creates Change Markers (revision clouds) in the database of the active window, each with a " +
                "cloud polygon, its marker components, the position it points to and the position of its marker " +
                "head. A marker can be linked to an existing Change by its ID, or create a new Change with an ID " +
                "and a description (createChange): the Archicad API creates Changes only this way. The marker " +
                "head uses the Change Marker tool defaults, with the angle and always-horizontal setting given " +
                "(angle, horizontalMarker). ModifyChangeMarkers takes the same settings. GetDetailsOfElements " +
                "reads the markers back.",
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
            Properties.Resources.CreateChangeMarkers;

        public override Guid ComponentGuid =>
            new Guid("78610950-8a85-41fb-9a8f-88d1fd87da5b");
    }
}
