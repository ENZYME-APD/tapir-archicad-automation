using Grasshopper.Kernel;
using Grasshopper.Kernel.Types;
using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using TapirGrasshopperPlugin.Helps;

namespace TapirGrasshopperPlugin.Components.ElementsComponents
{
    // Sets the Display Order (drawIndex of SetDetailsOfElements) of elements
    // of any type, which the tool components (Walls, Lines, Fills, ...) only
    // do for their own type. Sends one request for every branch of the
    // inputs, so a tree input makes one undo step in Archicad (#203).
    public class SetDrawOrderComponent
        : BatchedExecutorComponent<JObject>
    {
        private const int MaxDrawOrder = 14;

        public override string CommandName => "SetDetailsOfElements";

        public SetDrawOrderComponent()
            : base(
                "SetDrawOrder",
                "Sets the Display Order (Edit > Display Order in Archicad) of the given elements, of any " +
                "type: 1 is the back, 14 the front, 0 resets an element to its type's default. Doors, " +
                "windows and skylights cannot go below 7 or below their wall or roof, and the Opening " +
                "tool's elements cannot be moved; Archicad keeps such an element where it can. " +
                "GetDetailsOfElements reads the result (DrawOrders).",
                GroupNames.ElementModification)
        {
        }

        protected override void AddInputs()
        {
            InGenerics(
                "ElementGuids",
                "Identifiers of the elements to set the Display Order of, of any type.");

            InIntegers(
                "DrawOrders",
                "The Display Order level: 1 (back) to 14 (front), or 0 to reset to the element type's " +
                "default (input only 1 to use the same level for all).");
        }

        protected override void AddOutputs()
        {
            OutErrorMessages(
                "Error message of each element (empty when its Display Order was set).");
        }

        protected override bool TryGetBatchItems(
            IGH_DataAccess da,
            out List<JObject> items)
        {
            items = null;

            if (!da.TryGetList(
                    0,
                    out List<GH_ObjectWrapper> elementWrappers) ||
                !this.TryGetElementIds(
                    elementWrappers,
                    "ElementGuids",
                    out var elementIds))
            {
                return false;
            }

            if (!da.TryGetList(
                    1,
                    out List<int> drawOrders) ||
                !ElementInputHelp.CheckOneOrMany(
                    this,
                    drawOrders,
                    elementIds.Count,
                    "DrawOrders"))
            {
                return false;
            }

            foreach (var drawOrder in drawOrders)
            {
                if (drawOrder < 0 || drawOrder > MaxDrawOrder)
                {
                    this.AddError(
                        $"DrawOrders must be 0 (reset) or 1 to {MaxDrawOrder}; {drawOrder} is not.");
                    return false;
                }
            }

            items = new List<JObject>();
            for (var i = 0; i < elementIds.Count; i++)
            {
                items.Add(
                    new JObject
                    {
                        ["elementId"] = elementIds[i],
                        ["details"] = new JObject { ["drawIndex"] = drawOrders.At(i) }
                    });
            }

            return true;
        }

        // An element given in several branches gets the level of the last one.
        // Archicad raises a door or window but does not lower it again, so an
        // earlier, higher level must not be sent.
        protected override string GetBatchItemKey(
            JObject item)
        {
            return item["elementId"]?["guid"]?.ToString();
        }

        protected override object CreateBatchParameters(
            List<JObject> items)
        {
            return new JObject { ["elementsWithDetails"] = new JArray(items) };
        }

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.SetDrawOrder;

        public override Guid ComponentGuid =>
            new Guid("5f7de06e-2eed-4ec2-9eba-40711d915fd0");
    }
}
