using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.NavigatorComponents
{
    // Written by tools/new_gh_component.py from the schemas of ModifyCameras.
    public class ModifyCamerasComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "ModifyCameras";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "cameras",
            new[]
            {
                SchemaParameter.Field(
                    "cameraElementId",
                    "CameraElementGuids",
                    SchemaKind.Guid,
                    "The camera, as GetCameras or CreateCameras returns it."),
                SchemaParameter.Field(
                    "cameraPosition",
                    "CameraPositions",
                    SchemaKind.Point3D,
                    "The new position of the camera; z is its height.",
                    optional: true),
                SchemaParameter.Field(
                    "targetPosition",
                    "TargetPositions",
                    SchemaKind.Point3D,
                    "The new position of the target point the camera looks at; z is its height. Archicad works out " +
                        "the distance and the azimuth of the camera from the two positions.",
                    optional: true),
                SchemaParameter.Field(
                    "viewCone",
                    "ViewCones",
                    SchemaKind.Number,
                    "The view cone angle of the camera, in the units GetCameras returns it.",
                    optional: true),
                SchemaParameter.Field(
                    "rollAngle",
                    "RollAngles",
                    SchemaKind.Number,
                    "The roll angle of the camera, in the units GetCameras returns it.",
                    optional: true),
                SchemaParameter.Field(
                    "isTwoPointPersp",
                    "IsTwoPointPersp",
                    SchemaKind.Boolean,
                    "True for a two-point perspective (vertical edges stay vertical).",
                    optional: true),
                SchemaParameter.Field(
                    "sun",
                    "Sun_JSON",
                    SchemaKind.Json,
                    "The sun position of the camera's perspective, by angles or by date and time. Only the values " +
                        "given change; the others are kept. As JSON, e.g. " +
                        "{\"sunPositionOption\": \"DateAndTime\", \"year\": 2026, \"month\": 6, \"day\": 21, \"hour\": 14} " +
                        "or {\"sunPositionOption\": \"Angles\", \"sunAzimuth\": ..., \"sunAltitude\": ...}, the format " +
                        "Get3DProjectionSettings returns as sun.",
                    optional: true),
                SchemaParameter.Field(
                    "pen",
                    "Pens",
                    SchemaKind.Integer,
                    "The pen index of the camera's symbol on the floor plan.",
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

        public ModifyCamerasComponent()
            : base(
                "ModifyCameras",
                "Changes perspective cameras: the camera and target positions (with their heights), view cone, " +
                "roll angle, two-point perspective, sun (by angles or by date and time) and pen. Values not " +
                "given are kept; each camera keeps its element id, its Camera Set and its place in the path. " +
                "View cone and roll angle are in the units GetCameras returns them.",
                GroupNames.Navigator)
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
            Properties.Resources.ModifyCameras;

        public override Guid ComponentGuid =>
            new Guid("49746b5c-8857-4111-af47-fc2ca580be40");
    }
}
