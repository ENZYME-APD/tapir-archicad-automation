using Grasshopper.Kernel;
using System;

namespace TapirGrasshopperPlugin.Components.MEPComponents
{
    // Written by tools/new_gh_component.py from the schemas of RebuildMEPRoutingElements.
    public class RebuildMEPRoutingElementsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "RebuildMEPRoutingElements";

        private static readonly SchemaCommand Command = new SchemaCommand(
            "routingElements",
            new[]
            {
                SchemaParameter.Field(
                    "routingElementId",
                    "RoutingElementGuids",
                    SchemaKind.Guid,
                    "The routing element (duct, pipe or cable carrier route) to rebuild."),
                SchemaParameter.Field(
                    "nodeCoordinates",
                    "NodeCoordinates_JSON",
                    SchemaKind.Json,
                    "The new corner points of the route, at least 2, absolute like the polyline " +
                        "GetMEPRoutingElements returns. Fewer or more points than the route has nodes remove or add " +
                        "nodes. Omitted: the route's current polyline. As JSON: one list of points per route, e.g. " +
                        "[{\"x\": 0, \"y\": 0, \"z\": 3}, {\"x\": 5, \"y\": 0, \"z\": 3}, {\"x\": 5, \"y\": 4, \"z\": 3}].",
                    optional: true),
                SchemaParameter.Field(
                    "removeCollinearNodes",
                    "RemoveCollinearNodes",
                    SchemaKind.Boolean,
                    "Leaves out every inner node that lies on the straight line between its neighbours (within 1 " +
                        "mm), as Purge Unused MEP Nodes does, and every node on top of the previous one. Default false.",
                    optional: true),
                SchemaParameter.Field(
                    "resetCustomSegments",
                    "ResetCustomSegments",
                    SchemaKind.Boolean,
                    "True gives every segment and node the route's uncustomized settings, as Reset Custom Segments " +
                        "does. False (default) gives each new segment the size and settings of the old segment it lies " +
                        "along most (within 1 mm), and each new node those of the old node at its position; a segment " +
                        "along no old segment takes the settings of its nearest neighbour along the route (the one " +
                        "before it first), and nodes without an old counterpart take the route's uncustomized settings.",
                    optional: true)
            },
            new[]
            {
                SchemaParameter.ItemField(
                    "elements",
                    "elementId",
                    "ElementGuids",
                    SchemaKind.Guid,
                    "The rebuilt route: its old guid when Archicad let it keep it, else a new one."),
                SchemaParameter.ItemField(
                    "elements",
                    "guidMap",
                    "GuidMap_JSON",
                    SchemaKind.Json,
                    "The parts of the old route paired with those of the rebuilt one, which all have new guids: a " +
                        "segment with the old segment it lies along most (its rigid segments by order when both segments " +
                        "have the same ends), a node with the old node at its position (its elbows and transitions by " +
                        "order). Every old and every new part is listed once or more; an old segment that two new " +
                        "segments lie along is listed with each. As JSON."),
                SchemaParameter.ItemField(
                    "elements",
                    "warnings",
                    "Warnings_JSON",
                    SchemaKind.Json,
                    "What was not carried over: a setting of a segment or node, the layer, home story, renovation " +
                        "status, element ID, a classification, the property values or a connection of the route, and the " +
                        "new segments that lie along old segments of different sizes. Left out when everything was " +
                        "carried over. As JSON."),
                SchemaParameter.ItemField(
                    "elements",
                    "error",
                    "ErrorMessages",
                    SchemaKind.Error,
                    "Error message of each item (empty when it succeeded).")
            });

        public RebuildMEPRoutingElementsComponent()
            : base(
                "RebuildMEPRoutingElements",
                "Rebuilds the given MEP routing elements along new node coordinates or along their current " +
                "polyline: this adds or removes nodes (bend points), leaves out with removeCollinearNodes the " +
                "nodes where the route goes straight on (as Purge Unused MEP Nodes does), and with " +
                "resetCustomSegments resets customized segments and nodes (as Reset Custom Segments does). Each " +
                "route is deleted and placed again from its own settings, under its own guid when Archicad " +
                "allows it and else under a new one, which the response gives. Every segment, node and fitting " +
                "gets a new guid (see guidMap); labels, dimensions and other things attached to them are not " +
                "carried over (their Solid Element Operation links are). Use ModifyMEPRoutingElements " +
                "nodePositions instead when the node count stays the same: it keeps every guid. Kept: each new " +
                "segment gets the size (shape, width, height, reference id) and the preference table, anchor, " +
                "reference line offsets, wall thickness, connection style, flange size and rigid segment " +
                "settings (insulation) of the old segment it lies along most, and each new node the transition " +
                "placement and elbow and transition settings of the old node at its position (a new segment " +
                "along old segments of different sizes gets those of the one it overlaps most, with a warning; a " +
                "segment along no old segment, such as a new end, those of its nearest neighbour along the " +
                "route); the route's layer, home story, renovation status (given to every part), element ID, " +
                "classifications and the property values set on it; its connections at both ends; and the Solid " +
                "Element Operation links of the route and of each rigid segment, elbow and transition the " +
                "guidMap pairs with an old one, as target and as operator. Not kept: the guids of the segments, " +
                "rigid segments, nodes, elbows and transitions; the element IDs, classifications, property " +
                "values and own renovation status of single parts; and the route's design option, which is not " +
                "set. Refused, with nothing changed: a route that ends at a tee (Branch) or has a take-off on a " +
                "segment, which Archicad deletes with the route. What could not be carried over is listed in the " +
                "item's warnings. Nothing is changed when the nodes make a segment without length or the route " +
                "cannot be deleted. Available from Archicad 28.",
                GroupNames.MEP)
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
            Properties.Resources.RebuildMEPRoutingElements;

        public override Guid ComponentGuid =>
            new Guid("09471264-f6bc-4e89-8d6c-f401087c1dab");
    }
}
