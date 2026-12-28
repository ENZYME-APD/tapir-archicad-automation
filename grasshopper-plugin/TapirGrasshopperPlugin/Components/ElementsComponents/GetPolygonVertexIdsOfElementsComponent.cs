using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Written by tools/new_gh_component.py from the schemas of GetPolygonVertexIdsOfElements.
    public class GetPolygonVertexIdsOfElementsComponent : ArchicadAccessorComponent
    {
        public override string CommandName => "GetPolygonVertexIdsOfElements";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "elements",
            new[]
            {
                SchemaParameter.Field(
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The identifier of an element.")
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "polygonVertexIdsOfElements",
                    "contours",
                    "Contours_JSON",
                    SchemaKind.Json,
                    "The contours of the element's polygon in the order of its memo: the first is the outline " +
                        "(polygonOutline of GetDetailsOfElements), the others are the holes in the order of holes. As " +
                        "JSON."),
                SchemaParameter.ItemField(
                    "polygonVertexIdsOfElements",
                    "error",
                    "ErrorMessages",
                    SchemaKind.Error,
                    "Error message of each item (empty when it succeeded).")
            });

        public GetPolygonVertexIdsOfElementsComponent()
            : base(
                "GetPolygonVertexIdsOfElements",
                "Gets the polygon vertices of the given elements that have a polygon with vertex IDs (Slabs, " +
                "Zones, Roofs, Meshes, Fills and others): for each point of the outline and of each hole, in the " +
                "order GetDetailsOfElements returns them, its coordinate, its index in the element's polygon " +
                "(inIndex), the vertex ID Archicad stores for it and the edge ID of the edge that starts at it. " +
                "These are the inIndex and nodeId a witness point of CreateAssociativeDimensions needs to attach " +
                "to a vertex of the polygon, or with line true to the edge that starts at it (both by the " +
                "vertexId); the IDs are kept when vertices are inserted or deleted, so they cannot be worked out " +
                "from the order of the points. The output is aligned with the input array of elements.",
                GroupNames.ElementDetails)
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
            Properties.Resources.GetPolygonVertexIdsOfElements;

        public override Guid ComponentGuid =>
            new Guid("d5d06477-e39f-4147-9a19-e2daa23987fd");
    }
}
