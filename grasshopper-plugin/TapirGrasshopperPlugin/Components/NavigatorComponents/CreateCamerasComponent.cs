using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.NavigatorComponents
{
    // Written by tools/new_gh_component.py from the schemas of CreateCameras.
    public class CreateCamerasComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "CreateCameras";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "cameras",
            new[]
            {
                SchemaParameter.Field(
                    "cameraSetElementId",
                    "CameraSetElementGuids",
                    SchemaKind.Guid,
                    "The Camera Set (camera path) the camera is added to, as GetCameras or CreateCameraSets returns " +
                        "it."),
                SchemaParameter.Field(
                    "cameraPosition",
                    "CameraPositions",
                    SchemaKind.Point3D,
                    "The position of the camera; z is its height."),
                SchemaParameter.Field(
                    "targetPosition",
                    "TargetPositions",
                    SchemaKind.Point3D,
                    "The position of the target point the camera looks at; z is its height. Archicad works out the " +
                        "distance and the azimuth of the camera from the two positions."),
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
                        "given change; the others come from the Camera tool defaults. As JSON, e.g. " +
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

        public CreateCamerasComponent()
            : base(
                "CreateCameras",
                "Creates perspective cameras, each added at the end of the path of the given Camera Set, from " +
                "the camera and target positions (with their heights) and optionally the view cone, roll angle, " +
                "two-point perspective, sun (by angles or by date and time) and pen; the rest comes from the " +
                "Camera tool defaults. Returns their element ids, which GetCameras lists. Delete them with " +
                "DeleteElements.",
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
            Properties.Resources.CreateCameras;

        public override Guid ComponentGuid =>
            new Guid("5027064b-041a-4226-a9d6-b2c40c50cc13");
    }
}
