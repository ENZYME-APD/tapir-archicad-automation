using Grasshopper.Kernel;
using Grasshopper.Kernel.Parameters;
using Newtonsoft.Json;
using Newtonsoft.Json.Linq;
using System;
using System.Collections.Generic;
using TapirGrasshopperPlugin.Helps;
using TapirGrasshopperPlugin.Types.ToolSettings;

namespace TapirGrasshopperPlugin.Components.DesignToolsComponents
{
    // The twin of Settings: the JSON a tool component gives for one panel of
    // its settings dialog (Walls' GeometryAndPositioning_JSON after Refresh),
    // split into plain outputs, one per setting, named as in the dialog.
    public class ReadSettingsComponent : ToolSettingsComponentBase
    {
        public ReadSettingsComponent()
            : base(
                "Read Settings",
                "The settings of one panel of an Archicad tool's settings dialog, split into plain outputs " +
                "named as in the dialog. Connect the tool component's output of the same name (Walls' " +
                "GeometryAndPositioning_JSON after Refresh). Pick the tool and the panel in the component's " +
                "menu. Each output holds one value per element; a setting the JSON lacks is null.")
        {
        }

        protected override bool WritableOnly => false;

        private SchemaKind KindOf(
            ToolSettingsField field) =>
            InputOptions.SettingKind(Tool, field.Get ?? field.Set);

        protected override IEnumerable<SettingParam> InputParams()
        {
            yield return new SettingParam
            {
                Param = new Param_String(),
                Name = JsonName,
                Description = $"The {Tool} tool component's {JsonName} output: one JSON object per element."
                    .WithTypeName("textList"),
                Access = GH_ParamAccess.list,
                Optional = false
            };
        }

        protected override IEnumerable<SettingParam> OutputParams()
        {
            foreach (var field in PanelFields)
            {
                var kind = KindOf(field);
                yield return new SettingParam
                {
                    Param = SchemaCommand.CreateParam(kind, false),
                    Name = NameOf(field),
                    Description = SettingDescription(
                            field,
                            field.Set == null ? "Archicad only reads it." : "One value per element.")
                        .WithTypeName(SchemaCommand.TypeName(kind, true, false)),
                    Access = GH_ParamAccess.list
                };
            }
        }

        protected override void SolveInstance(
            IGH_DataAccess da)
        {
            if (!CheckTable())
            {
                return;
            }

            var texts = new List<string>();
            da.GetDataList(0, texts);
            var items = new List<JObject>();
            foreach (var text in texts)
            {
                try
                {
                    items.Add(string.IsNullOrWhiteSpace(text) ? new JObject() : JObject.Parse(text));
                }
                catch (JsonException)
                {
                    this.AddError($"The {JsonName} input holds text that is not a JSON object.");
                    return;
                }
            }

            for (var i = 0; i < Params.Output.Count; i++)
            {
                var field = Table.Find(Params.Output[i].Name);
                if (field == null)
                {
                    continue;
                }

                var kind = KindOf(field);
                var values = new List<object>();
                foreach (var item in items)
                {
                    // The tool components write labels; JSON written by hand
                    // or by the _API twins may use either Add-On name.
                    var token = item[NameOf(field)] ??
                                (field.Set != null ? item[field.Set] : null) ??
                                (field.Get != null ? item[field.Get] : null);
                    values.Add(SchemaCommand.ToValue(token, kind));
                }
                da.SetDataList(i, values);
            }
        }

        protected override System.Drawing.Bitmap Icon =>
            Properties.Resources.ReadToolSettings;

        public override Guid ComponentGuid =>
            new Guid("2c9a7e41-6b38-4f15-a8d2-91e5c0b7d3a6");
    }
}
