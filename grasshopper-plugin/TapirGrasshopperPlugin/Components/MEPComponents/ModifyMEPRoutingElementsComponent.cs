using Grasshopper.Kernel;
using Grasshopper.Kernel.Data;
using Grasshopper.Kernel.Types;
using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using TapirGrasshopperPlugin.Helps;
using TapirGrasshopperPlugin.Types.Attributes;
using TapirGrasshopperPlugin.Types.Element;
using TapirGrasshopperPlugin.Types.GuidObjects;

namespace TapirGrasshopperPlugin.Components.MEPComponents
{
    public class ModifyMEPRoutingElementsComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "ModifyMEPRoutingElements";

        public ModifyMEPRoutingElementsComponent()
            : base(
                "ModifyMEPRoutingElements",
                "Modify the given MEP routing elements: MEP system, branch preference table, floor plan display settings " +
                "(cut plane position, floor plan display option, show projection and on-story visibility, from Archicad 29), " +
                "cross section data (shape, size, preference table and reference id), anchor, reference line offsets, " +
                "wall thickness, flange size and connection style of all segments, preferred transition placement of all " +
                "nodes, insulation thickness, node positions, and the home story keeping the nodes in place. " +
                "Only provided fields are changed. Available from Archicad 28.",
                GroupNames.MEP)
        {
        }

        protected override void AddInputs()
        {
            InGenerics(
                "ElementGuids",
                "Identifiers of the MEP routing elements to modify.");

            InGenerics(
                "MEPSystemGuids",
                "New MEP system attribute of each route (input only 1 to use the same system for all). Optional.");

            InNumbers(
                "CrossSectionWidths",
                "New cross section width applied to all segments of each route (input only 1 to use the same width for all). Optional.");

            InNumbers(
                "CrossSectionHeights",
                "New cross section height applied to all segments of each route (input only 1 to use the same height for all). Optional.");

            InTexts(
                "CrossSectionShapes",
                "New cross section shape applied to all segments of each route: Rectangular, Circular, Oval or UShape " +
                "(input only 1 to use the same shape for all). Optional.");

            inManager.AddPointParameter(
                "NodePositions",
                "NodePositions",
                "New positions of the routing nodes of each route (one branch per route; " +
                "the branch size must match the node count of the route; empty branch = no change). Optional.",
                GH_ParamAccess.tree);

            InIntegers(
                "CrossSectionReferenceIds",
                "New cross section reference id of the segment preference table row applied to all segments of each route " +
                "(used for circular cross sections; see GetMEPPreferenceTables). Resolved against the PreferenceTableGuids " +
                "table if given, otherwise against the table the segments already use " +
                "(input only 1 to use the same id for all). Optional.");

            InTexts(
                "PreferenceTableGuids",
                "Identifier of the new segment preference table applied to all segments of each route " +
                "(see GetMEPPreferenceTables; not applicable to the CableCarrier domain; " +
                "input only 1 to use the same table for all). Optional.");

            InTexts(
                "BranchPreferenceTableGuids",
                "Identifier of the new branch preference table of each route (see GetMEPPreferenceTables with " +
                "IncludeFittingTables; input only 1 to use the same table for all). Optional.");

            InTexts(
                "Anchors",
                "New anchor point of the cross section of each route, on a 3x3 grid, applied to all segments: " +
                "TopLeft, TopCenter, TopRight, MiddleLeft, Center, MiddleRight, BottomLeft, BottomCenter or BottomRight " +
                "(input only 1 to use the same anchor for all). Optional.");

            InNumbers(
                "ReferenceLineOffsetsX",
                "New horizontal offset of the reference line from the anchor point, applied to all segments of each route " +
                "(input only 1 to use the same offset for all). Optional.");

            InNumbers(
                "ReferenceLineOffsetsY",
                "New vertical offset of the reference line from the anchor point, applied to all segments of each route " +
                "(input only 1 to use the same offset for all). Optional.");

            InNumbers(
                "WallThicknesses",
                "New wall thickness applied to all segments of each route (input only 1 to use the same value for all). Optional.");

            InNumbers(
                "FlangeSizes",
                "New flange size applied to all segments of each route (input only 1 to use the same value for all). Optional.");

            InTexts(
                "ConnectionStyles",
                "New connection style applied to all segments of each route: SimpleBody, Flanged or Welded " +
                "(input only 1 to use the same style for all). Optional.");

            InTexts(
                "PreferredTransitionPlacements",
                "New preferred transition placement applied to all nodes of each route: SmallToLarge or LargeToSmall " +
                "(input only 1 to use the same value for all). Optional.");

            InTexts(
                "CutPlanePositions",
                "New cut plane position of each route: AtUpperDisplayLimit or ByViewSettings " +
                "(input only 1 to use the same value for all; Archicad 29 or newer). Optional.");

            InTexts(
                "FloorPlanDisplayOptions",
                "New floor plan display option of each route: Projected, ProjectedWithOverhead, Symbolic or ByMVO " +
                "(input only 1 to use the same value for all; Archicad 29 or newer). Optional.");

            InTexts(
                "ShowProjections",
                "New show projection setting of each route: ToFloorPlanRange, ToAbsoluteDisplayLimit or EntireElement " +
                "(input only 1 to use the same value for all; Archicad 29 or newer). Optional.");

            InTexts(
                "OnStoryVisibilities",
                "New on-story visibility of each route: AllRelevantStories or HomeStoryOnly " +
                "(input only 1 to use the same value for all; Archicad 29 or newer). Optional.");

            InNumbers(
                "InsulationThicknesses",
                "New insulation thickness of each route, as Insulation in its settings: applied to the rigid " +
                "segments of all segments and to the elbows (bends in Archicad 28) and transitions at all nodes; " +
                "0 removes the insulation. Not applicable to the CableCarrier domain " +
                "(input only 1 to use the same value for all). Optional.");

            InIntegers(
                "FloorIndices",
                "New home story index of each route and all its parts (see GetStories). The nodes stay where " +
                "they are, after NodePositions when both are given; a story that does not exist gives an error " +
                "for the route and changes nothing (input only 1 to use the same story for all). Optional.");

            SetOptionality(new[] { 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21 });
        }

        protected override void AddOutputs()
        {
            OutErrorMessages(
                "Error message of each routing element (empty when it succeeded).");
        }

        protected override void Solve(
            IGH_DataAccess da)
        {
            if (!da.TryGetList(
                    0,
                    out List<GH_ObjectWrapper> elementWrappers))
            {
                return;
            }

            da.TryGetList(1, out List<GH_ObjectWrapper> mepSystemWrappers);
            mepSystemWrappers = mepSystemWrappers ?? new List<GH_ObjectWrapper>();
            da.TryGetList(2, out List<double> widths);
            widths = widths ?? new List<double>();
            da.TryGetList(3, out List<double> heights);
            heights = heights ?? new List<double>();
            da.TryGetList(4, out List<string> shapes);
            shapes = shapes ?? new List<string>();
            da.TryGetTree(5, out GH_Structure<GH_Point> nodePositions);
            da.TryGetList(6, out List<int> referenceIds);
            referenceIds = referenceIds ?? new List<int>();
            da.TryGetList(7, out List<string> preferenceTableGuids);
            preferenceTableGuids = preferenceTableGuids ?? new List<string>();
            da.TryGetList(8, out List<string> branchPreferenceTableGuids);
            branchPreferenceTableGuids = branchPreferenceTableGuids ?? new List<string>();

            // The settings added later, each written as it is given.
            var fields = new ElectricalItemFields(this, 0, elementWrappers.Count);
            if (!fields.AddTexts(da, 9, "anchor") ||
                !fields.AddNumbers(da, 10, "referenceLineOffsetX") ||
                !fields.AddNumbers(da, 11, "referenceLineOffsetY") ||
                !fields.AddNumbers(da, 12, "wallThickness") ||
                !fields.AddNumbers(da, 13, "flangeSize") ||
                !fields.AddTexts(da, 14, "connectionStyle") ||
                !fields.AddTexts(da, 15, "preferredTransitionPlacement") ||
                !fields.AddTexts(da, 16, "cutPlanePosition") ||
                !fields.AddTexts(da, 17, "floorPlanDisplayOption") ||
                !fields.AddTexts(da, 18, "showProjection") ||
                !fields.AddTexts(da, 19, "onStoryVisibility") ||
                !fields.AddNumbers(da, 20, "insulationThickness") ||
                !fields.AddIntegers(da, 21, "floorIndex"))
            {
                return;
            }

            foreach (var pair in new (string Name, int Count)[]
                     {
                         ("MEPSystemGuids", mepSystemWrappers.Count),
                         ("CrossSectionWidths", widths.Count),
                         ("CrossSectionHeights", heights.Count),
                         ("CrossSectionShapes", shapes.Count),
                         ("CrossSectionReferenceIds", referenceIds.Count),
                         ("PreferenceTableGuids", preferenceTableGuids.Count),
                         ("BranchPreferenceTableGuids", branchPreferenceTableGuids.Count)
                     })
            {
                if (pair.Count > 1 &&
                    pair.Count != elementWrappers.Count)
                {
                    this.AddError(
                        $"The size of the input {pair.Name} must be 0, 1 or equal to the size of the input ElementGuids.");
                    return;
                }
            }

            // The add-on accepts only the hyphenated form of a guid.
            for (var i = 0; i < preferenceTableGuids.Count; i++)
            {
                if (!Guid.TryParse(preferenceTableGuids[i], out var tableGuid))
                {
                    this.AddError("Invalid identifier in the PreferenceTableGuids input.");
                    return;
                }
                preferenceTableGuids[i] = tableGuid.ToString("D");
            }
            for (var i = 0; i < branchPreferenceTableGuids.Count; i++)
            {
                if (!Guid.TryParse(branchPreferenceTableGuids[i], out var tableGuid))
                {
                    this.AddError("Invalid identifier in the BranchPreferenceTableGuids input.");
                    return;
                }
                branchPreferenceTableGuids[i] = tableGuid.ToString("D");
            }

            var mepSystemIds = new List<AttributeGuidObject>();
            foreach (var wrapper in mepSystemWrappers)
            {
                var id = GuidObject<AttributeGuidObject>.CreateFromWrapper(wrapper);
                if (id == null)
                {
                    this.AddError("Invalid attribute identifier in the MEPSystemGuids input.");
                    return;
                }
                mepSystemIds.Add(id);
            }

            var items = new JArray();
            for (var i = 0; i < elementWrappers.Count; i++)
            {
                var id = GuidObject<ElementGuid>.CreateFromWrapper(elementWrappers[i]);
                if (id == null)
                {
                    this.AddError("Invalid element identifier in the ElementGuids input.");
                    return;
                }

                var item = new JObject
                {
                    ["elementId"] = new JObject { ["guid"] = id.Guid }
                };
                if (mepSystemIds.Count > 0)
                {
                    item["mepSystemId"] = new JObject
                    {
                        ["guid"] = mepSystemIds[mepSystemIds.Count == 1 ? 0 : i].Guid
                    };
                }
                if (widths.Count > 0)
                {
                    item["crossSectionWidth"] = widths[widths.Count == 1 ? 0 : i];
                }
                if (heights.Count > 0)
                {
                    item["crossSectionHeight"] = heights[heights.Count == 1 ? 0 : i];
                }
                if (shapes.Count > 0)
                {
                    item["crossSectionShape"] = shapes[shapes.Count == 1 ? 0 : i];
                }
                if (referenceIds.Count > 0)
                {
                    item["crossSectionReferenceId"] = referenceIds[referenceIds.Count == 1 ? 0 : i];
                }
                if (preferenceTableGuids.Count > 0)
                {
                    item["preferenceTableId"] = preferenceTableGuids[preferenceTableGuids.Count == 1 ? 0 : i];
                }
                if (branchPreferenceTableGuids.Count > 0)
                {
                    item["branchPreferenceTableId"] =
                        branchPreferenceTableGuids[branchPreferenceTableGuids.Count == 1 ? 0 : i];
                }
                fields.ApplyTo(item, i);

                if (nodePositions != null &&
                    i < nodePositions.Branches.Count &&
                    nodePositions.Branches[i].Count > 0)
                {
                    var positions = new JArray();
                    foreach (var ghPoint in nodePositions.Branches[i])
                    {
                        positions.Add(
                            new JObject
                            {
                                ["x"] = ghPoint.Value.X,
                                ["y"] = ghPoint.Value.Y,
                                ["z"] = ghPoint.Value.Z
                            });
                    }
                    item["nodePositions"] = positions;
                }

                items.Add(item);
            }

            var parameters = new JObject { ["routingElementsData"] = items };

            SetCadValuesWithErrorMessages(
                CommandName,
                parameters,
                ToAddOn,
                da);
        }

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.ModifyMEPRoutingElements;

        public override Guid ComponentGuid =>
            new Guid("355d61d1-7ad2-46d0-a07c-d1b9dbeda140");
    }
}
