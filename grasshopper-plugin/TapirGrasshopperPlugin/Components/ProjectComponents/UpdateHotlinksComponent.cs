using Grasshopper.Kernel;
using Grasshopper.Kernel.Types;
using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using TapirGrasshopperPlugin.Helps;
using TapirGrasshopperPlugin.Types.GuidObjects;
using TapirGrasshopperPlugin.Types.Project;

namespace TapirGrasshopperPlugin.Components.ProjectComponents
{
    public class UpdateHotlinksComponent : ArchicadExecutorComponent
    {
        public override string CommandName => "UpdateHotlinks";

        public UpdateHotlinksComponent()
            : base(
                "UpdateHotlinks",
                "Re-read the source files of hotlink module nodes and refresh their " +
                "cached content in the project, as the Hotlink Manager's Update button " +
                "does. The nodes come from Hotlinks or CreateHotlinkNodes.",
                GroupNames.Project)
        {
        }

        protected override void AddInputs()
        {
            InGenerics(
                "HotlinkNodeIds",
                "Identifiers of the hotlink nodes to update.");
        }

        protected override void AddOutputs()
        {
            OutErrorMessages(
                "Error message of each node (empty when it was updated successfully).");

            // After ErrorMessages, so saved definitions keep their wires.
            OutGenerics(
                "HotlinkNodeIds",
                "Identifier each node has afterwards (null for failed items). Archicad may " +
                "give a relinked node a new identifier; pass this one to the next command.");
        }

        protected override void Solve(
            IGH_DataAccess da)
        {
            if (!da.TryGetList(
                    0,
                    out List<GH_ObjectWrapper> nodeIdWrappers))
            {
                return;
            }

            var nodes = new JArray();
            foreach (var wrapper in nodeIdWrappers)
            {
                var nodeId = GuidObject<HotlinkNodeGuid>.CreateFromWrapper(wrapper);
                if (nodeId == null)
                {
                    this.AddError(
                        "Invalid hotlink node identifier in the HotlinkNodeIds input.");
                    return;
                }
                nodes.Add(
                    new JObject
                    {
                        ["hotlinkNodeId"] = new JObject { ["guid"] = nodeId.Guid }
                    });
            }

            if (!TryGetCadResponse(
                    CommandName,
                    new JObject { ["hotlinkNodes"] = nodes },
                    ToAddOn,
                    out JObject response))
            {
                return;
            }

            SetErrorMessagesAndNodeIds(
                da,
                response);
        }

        // UpdateHotlinks and ChangeHotlinkNodes answer with one result per node:
        // the id the node has afterwards, or an error. ErrorMessages is output 0,
        // HotlinkNodeIds output 1.
        internal static void SetErrorMessagesAndNodeIds(
            IGH_DataAccess da,
            JObject response)
        {
            var ids = new List<HotlinkNodeGuid>();
            var errorMessages = new List<string>();

            foreach (var item in JsonOutputHelp.Items(response, "executionResults"))
            {
                if (JsonOutputHelp.IsError(item))
                {
                    ids.Add(null);
                    errorMessages.Add(JsonOutputHelp.ErrorMessage(item));
                    continue;
                }

                ids.Add(
                    HotlinkNodeGuid.FromString(
                        JsonOutputHelp.GuidOf(item["hotlinkNodeId"])));
                errorMessages.Add("");
            }

            da.SetDataList(0, errorMessages);
            da.SetDataList(1, ids);
        }

        // Shares the Hotlinks icon until a badged one is drawn for it.
        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.UpdateHotlinks;

        public override Guid ComponentGuid =>
            new Guid("7d3a6f1e-2b84-4c5a-9e07-3f61b2c8d495");
    }
}
