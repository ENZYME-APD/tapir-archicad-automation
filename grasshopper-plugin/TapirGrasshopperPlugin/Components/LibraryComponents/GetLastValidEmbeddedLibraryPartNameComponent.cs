using Grasshopper.Kernel;
using Newtonsoft.Json.Linq;
using System;
using TapirGrasshopperPlugin.Helps;

namespace TapirGrasshopperPlugin.Components.LibraryComponents
{
    public class GetLastValidEmbeddedLibraryPartNameComponent : ArchicadAccessorComponent
    {
        public override string CommandName => "GetLastValidEmbeddedLibraryPartName";

        public GetLastValidEmbeddedLibraryPartNameComponent()
            : base(
                "GetLastValidEmbeddedLibraryPartName",
                "Gets the file path of the last valid library part of the embedded library with the given name, " +
                "or an error when the embedded library has none of that name.",
                GroupNames.Library)
        {
        }

        protected override void AddInputs()
        {
            InText(
                "Name",
                "The name of the library part to look up in the embedded library, for example 'Chair 01'.");
        }

        protected override void AddOutputs()
        {
            OutText(
                "Name",
                "The library part name that was looked up.");

            OutText(
                "Path",
                "The path of the last valid embedded library part of that name.");
        }

        protected override void Solve(
            IGH_DataAccess da)
        {
            if (!da.TryGet(0, out string name))
            {
                return;
            }

            if (!TryGetCadResponse(
                    CommandName,
                    new JObject { ["name"] = name },
                    ToAddOn,
                    out JObject response))
            {
                return;
            }

            da.SetData(0, response["name"]?.ToString());
            da.SetData(1, response["path"]?.ToString());
        }

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.GetLastValidEmbeddedLibraryPartName;

        public override Guid ComponentGuid =>
            new Guid("2fed952a-e74c-4e09-b139-5f39a3400a6f");
    }
}
